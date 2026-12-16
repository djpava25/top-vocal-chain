#include "TopCapsulaProcessor.h"
#include "TopCapsulaEditor.h"

using namespace juce;

TopCapsulaProcessor::TopCapsulaProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopCapsula", createLayout()),
      ir ((size_t) cap::Designer::irLen, 0.0f)
{
}

AudioProcessorValueTreeState::ParameterLayout TopCapsulaProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    StringArray srcNames, micNames;
    for (int i = 0; i < cap::numSources; ++i) srcNames.add (String::fromUTF8 (cap::sourceName (i)));
    for (int i = 0; i < cap::numProfiles; ++i) micNames.add (String::fromUTF8 (cap::profileName (i)));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "src", 1 }, String::fromUTF8 ("Tu micr\xc3\xb3" "fono"), srcNames, 0));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "corr", 1 }, String::fromUTF8 ("Correcci\xc3\xb3n"), NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f,
                                                         AudioParameterFloatAttributes().withLabel ("%")));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "mic", 1 }, String::fromUTF8 ("Micr\xc3\xb3" "fono"), micNames, 1));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "amt", 1 }, "Cantidad", NormalisableRange<float> (0.0f, 200.0f, 1.0f), 100.0f,
                                                         AudioParameterFloatAttributes().withLabel ("%")));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "prox", 1 }, "Proximidad", NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f,
                                                         AudioParameterFloatAttributes().withLabel ("%")));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "cut", 1 }, "Corte de graves", StringArray { "Apagado", "40 Hz", "80 Hz", "120 Hz" }, 0));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Salida", NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
                                                         AudioParameterFloatAttributes().withLabel ("dB")));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "auto", 1 }, "Nivelar", true));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "sat", 1 }, String::fromUTF8 ("Saturaci\xc3\xb3n"), NormalisableRange<float> (0.0f, 200.0f, 1.0f), 100.0f,
                                                         AudioParameterFloatAttributes().withLabel ("%")));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "power", 1 }, "Encendido", true));
    return { ps.begin(), ps.end() };
}

cap::Settings TopCapsulaProcessor::settings() const
{
    auto p = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    cap::Settings s;
    s.src = (int) p ("src"); s.corr = p ("corr"); s.mic = (int) p ("mic"); s.amt = p ("amt");
    s.prox = p ("prox"); s.cut = (int) p ("cut"); s.outDb = p ("out"); s.autoLevel = p ("auto") > 0.5f;
    return s;
}

bool TopCapsulaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    if (o != AudioChannelSet::mono() && o != AudioChannelSet::stereo()) return false;
    return l.getMainInputChannelSet() == o;
}

void TopCapsulaProcessor::prepareToPlay (double sr, int)
{
    sampleRate.store (sr);
    applied = settings();
    designer.design (applied, sr, ir.data());
    for (auto& c : conv) { c.reset(); c.setIR (ir.data(), true); }
    pending = false;
    for (auto& d : dry) d.assign ((size_t) cap::PartConv::B, 0.0f);
    dryPos = 0;
    power = apvts.getRawParameterValue ("power")->load() > 0.5f ? 1.0f : 0.0f;
    powerStep = (float) (1.0 / (0.02 * sr));
    decay = (float) std::exp (-1.0 / (0.3 * sr));
    lvOut = lvIn = 0.0f;
    for (auto& s2 : sat) s2.prepare (sr);
    satMic = -1; satAmt = -1.0f;
    setLatencySamples (cap::PartConv::B);
}

void TopCapsulaProcessor::processBlock (AudioBuffer<float>& buf, MidiBuffer&)
{
    ScopedNoDenormals nd;
    const int nch = std::min (buf.getNumChannels(), 2), n = buf.getNumSamples();
    for (int c = nch; c < buf.getNumChannels(); ++c) buf.clear (c, 0, n);
    if (nch == 0) return;

    // curva nueva: se disena aqui (unos 2 ms, sin reservar memoria) y entra con un fundido de un bloque
    const auto s = settings();
    if (s != applied) { applied = s; pending = true; }
    sinceDesign += n;
    const bool canDesign = isNonRealtime() || sinceDesign >= (int) (0.03 * sampleRate.load());   // en vivo, como mucho cada 30 ms
    if (pending && canDesign && ! conv[0].busy() && ! conv[1].busy())
    {
        sinceDesign = 0;
        designer.design (applied, sampleRate.load(), ir.data());
        for (auto& c : conv) c.setIR (ir.data(), false);
        pending = false;
    }

    // saturacion del microfono elegido (se aplica despues de la curva, como en un microfono: capsula y luego electronica)
    const float satNow = apvts.getRawParameterValue ("sat")->load() * 0.01f;
    if (s.mic != satMic || satNow != satAmt)
    {
        const bool first = satMic < 0;          // al empezar entra directo; despues se desliza (sin clicks)
        satMic = s.mic; satAmt = satNow;
        for (auto& s2 : sat) { s2.set (s.mic, satNow); if (first) s2.snap(); }
    }

    const float target = apvts.getRawParameterValue ("power")->load() > 0.5f ? 1.0f : 0.0f;
    float pkIn = 0.0f, pkOut = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        power += std::clamp (target - power, -powerStep, powerStep);
        for (int c = 0; c < nch; ++c)
        {
            float* d = buf.getWritePointer (c);
            const float x = d[i];
            const float wet = sat[(size_t) c].process (conv[(size_t) c].process (x));
            const float dl = dry[(size_t) c][(size_t) dryPos];   // seco retrasado lo mismo que la latencia
            dry[(size_t) c][(size_t) dryPos] = x;
            d[i] = dl + (wet - dl) * power;
            pkIn = std::max (pkIn, std::abs (x)); pkOut = std::max (pkOut, std::abs (d[i]));
        }
        dryPos = (dryPos + 1) % cap::PartConv::B;
    }
    const float k = std::pow (decay, (float) n);
    lvIn = std::max (pkIn, lvIn * k); lvOut = std::max (pkOut, lvOut * k);
    inLevel.store (Decibels::gainToDecibels (lvIn, -90.0f));
    outLevel.store (Decibels::gainToDecibels (lvOut, -90.0f));
}

//==============================================================================
namespace
{
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> p {
            { "Inicial",                              {} },
            { "Voz principal con cuerpo",            { { "mic", 3 }, { "amt", 100 }, { "prox", 20 }, { "cut", 2 } } },
            { "Voz de rap brillante",                 { { "mic", 7 }, { "amt", 120 }, { "cut", 2 } } },
            { "Voz suave y cercana",                  { { "mic", 0 }, { "amt", 100 }, { "prox", 35 }, { "cut", 1 } } },
            { "Voz de estudio limpia",                { { "mic", 1 }, { "amt", 100 }, { "cut", 2 } } },
            { "Coros con aire",                       { { "mic", 5 }, { "amt", 120 }, { "cut", 3 } } },
            { "Guitarra ac\xc3\xbastica",                    { { "mic", 6 }, { "amt", 80 }, { "cut", 2 } } },
            { "Bombo con golpe",                      { { "mic", 4 }, { "amt", 140 } } },
            { "Locuci\xc3\xb3n de radio",                    { { "mic", 3 }, { "amt", 110 }, { "prox", 60 }, { "cut", 1 } } },
        };
        return p;
    }
}
int TopCapsulaProcessor::getNumPrograms() { return (int) presets().size(); }
const String TopCapsulaProcessor::getProgramName (int i) { return String::fromUTF8 (presets()[(size_t) jlimit (0, getNumPrograms() - 1, i)].name); }
void TopCapsulaProcessor::setCurrentProgram (int i)
{
    program = jlimit (0, getNumPrograms() - 1, i);
    const int keepSrc = (int) apvts.getRawParameterValue ("src")->load();     // tu microfono no cambia con los presets
    const float keepCorr = apvts.getRawParameterValue ("corr")->load();
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (p))
            if (r->getParameterID() != "power") r->setValueNotifyingHost (r->getDefaultValue());
    auto set = [this] (const char* id, float v) { auto* r = apvts.getParameter (id); r->setValueNotifyingHost (r->convertTo0to1 (v)); };
    set ("src", (float) keepSrc); set ("corr", keepCorr);
    for (const auto& kv : presets()[(size_t) program].v) set (kv.first, kv.second);
}

void TopCapsulaProcessor::getStateInformation (MemoryBlock& d)
{
    auto st = apvts.copyState();
    st.setProperty ("program", program, nullptr);
    if (auto x = st.createXml()) copyXmlToBinary (*x, d);
}
void TopCapsulaProcessor::setStateInformation (const void* data, int size)
{
    if (auto x = getXmlFromBinary (data, size))
        if (x->hasTagName (apvts.state.getType()))
        {
            auto st = ValueTree::fromXml (*x);
            program = (int) st.getProperty ("program", 0);
            apvts.replaceState (st);
        }
}

AudioProcessorEditor* TopCapsulaProcessor::createEditor() { return new TopCapsulaEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopCapsulaProcessor(); }
