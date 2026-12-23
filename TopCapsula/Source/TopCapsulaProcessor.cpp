#include "TopCapsulaProcessor.h"
#include "TopCapsulaEditor.h"

using namespace juce;
static String u8 (const char* t) { return String::fromUTF8 (t); }

TopCapsulaProcessor::TopCapsulaProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopCapsula", createLayout())
{
    auto p = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    raw = { p ("src"), p ("corr"), p ("mic"), p ("amt"), p ("pat"), p ("dist"), p ("ang"), p ("prox"), p ("cut"), p ("out"), p ("auto"), p ("sat"), p ("power"), p ("motor") };
}

AudioProcessorValueTreeState::ParameterLayout TopCapsulaProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    StringArray srcNames, micNames;
    for (int i = 0; i < cap::numSources; ++i) srcNames.add (u8 (cap::sourceName (i)));
    for (int i = 0; i < cap::numProfiles; ++i) micNames.add (u8 (cap::profileName (i)));
    auto num = [&ps] (const char* id, const char* name, NormalisableRange<float> r, float def, const char* unit)
    {
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, u8 (name), r, def, AudioParameterFloatAttributes().withLabel (u8 (unit))));
    };
    auto pick = [&ps] (const char* id, const char* name, const StringArray& c, int def)
    {
        ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, u8 (name), c, def));
    };
    pick ("src", "Tu micr\xc3\xb3" "fono", srcNames, 0);
    num ("corr", "Correcci\xc3\xb3n", { 0.0f, 100.0f, 1.0f }, 100.0f, "%");
    pick ("mic", "Micr\xc3\xb3" "fono", micNames, 1);
    num ("amt", "Cantidad", { 0.0f, 200.0f, 1.0f }, 100.0f, "%");
    num ("prox", "Proximidad (versi\xc3\xb3n 1)", { 0.0f, 100.0f, 1.0f }, 0.0f, "%");
    pick ("cut", "Corte de graves", { "Apagado", "40 Hz", "80 Hz", "120 Hz" }, 0);
    num ("out", "Salida", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB");
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "auto", 1 }, "Nivelar", true));
    num ("sat", "Electr\xc3\xb3nica", { 0.0f, 200.0f, 1.0f }, 100.0f, "%");
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "power", 1 }, "Encendido", true));
    // nuevos de la version 2
    pick ("pat", "Patr\xc3\xb3n", { "Cardioide", "Omni", "Ocho" }, 0);
    NormalisableRange<float> cm (3.0f, 100.0f, 0.5f); cm.setSkewForCentre (cap::distRef);
    num ("dist", "Distancia", cm, cap::distRef, "cm");
    num ("ang", "\xc3\x81ngulo", { 0.0f, 90.0f, 1.0f }, 0.0f, "\xc2\xb0");
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "motor", 1 }, "Sonido", StringArray { u8 ("Versi\xc3\xb3n 2"), u8 ("Versi\xc3\xb3n 1") }, 0,
                                                          AudioParameterChoiceAttributes().withAutomatable (false)));
    return { ps.begin(), ps.end() };
}

cap::Settings TopCapsulaProcessor::settings() const
{
    cap::Settings s;
    s.src = (int) raw.src->load(); s.corr = raw.corr->load(); s.mic = (int) raw.mic->load(); s.amt = raw.amt->load();
    s.pat = (int) raw.pat->load(); s.dist = raw.dist->load(); s.ang = raw.ang->load(); s.prox = raw.prox->load();
    s.cut = (int) raw.cut->load(); s.outDb = raw.out->load(); s.autoLevel = raw.level->load() > 0.5f;
    s.engine = raw.engine->load() > 0.5f && s.mic < cap::profilesV1 ? 1 : 2;      // el noveno no existia en la version 1
    return s;
}

bool TopCapsulaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    if (o != AudioChannelSet::mono() && o != AudioChannelSet::stereo()) return false;
    return l.getMainInputChannelSet() == o;
}

void TopCapsulaProcessor::prepareToPlay (double sr, int maxBlock)
{
    sampleRate.store (sr);
    applied = settings(); pending = false; stepWait = 0;
    designer.prepare (sr);
    designer.designNow (applied);
    conv.prepare (designer.length());
    conv.load (designer.ir(), true);
    wet.setSize (2, std::max (maxBlock, 512));
    power = raw.power->load() > 0.5f ? 1.0f : 0.0f;
    powerStep = (float) (1.0 / (0.02 * sr));
    decay = (float) std::exp (-1.0 / (0.3 * sr));
    lvOut = lvIn = 0.0f;
    for (auto& e : elec) e.prepare (sr);
    for (auto& s : sat1) s.prepare (sr);
    elMic = -1; elEngine = -1; elKnob = -1.0f;
    updateElectronics (applied.mic, raw.sat->load(), applied.engine);
    for (auto& e : elec) e.snap();
    for (auto& s : sat1) s.snap();
    setLatencySamples (0);
}

void TopCapsulaProcessor::reset()
{
    conv.reset();
    for (auto& e : elec) e.reset();
    for (auto& s : sat1) s.reset();
    lvOut = lvIn = 0.0f;
}

void TopCapsulaProcessor::updateElectronics (int mic, float knob, int engine)
{
    if (mic == elMic && juce::exactlyEqual (knob, elKnob) && engine == elEngine) return;
    elMic = mic; elKnob = knob; elEngine = engine;
    for (auto& e : elec) e.set (mic, engine == 2 ? knob : 0.0f);
    for (auto& s : sat1) s.set (mic, engine == 1 ? knob * 0.01f : 0.0f);
}

void TopCapsulaProcessor::processBlock (AudioBuffer<float>& buf, MidiBuffer&)
{
    ScopedNoDenormals nd;
    const int nch = std::min (buf.getNumChannels(), 2), total = buf.getNumSamples();
    for (int c = nch; c < buf.getNumChannels(); ++c) buf.clear (c, 0, total);
    if (nch == 0 || total == 0) return;

    const auto s = settings();
    if (s != applied) { applied = s; pending = true; }
    updateElectronics (s.mic, raw.sat->load(), s.engine);
    // al exportar se disena de una vez (que el archivo salga exacto); en vivo, un paso corto cada 128 muestras
    if (isNonRealtime() && (pending || designer.busy()) && conv.canLoad())
    {
        designer.designNow (applied); pending = false;
        conv.load (designer.ir(), false);
    }

    const float target = raw.power->load() > 0.5f ? 1.0f : 0.0f;
    float pkIn = 0.0f, pkOut = 0.0f;
    constexpr int chunk = 128;
    for (int i = 0; i < total;)
    {
        const int n = std::min (chunk, total - i);
        stepWait -= n;
        if (stepWait <= 0 && (designer.busy() || pending) && conv.canLoad())
        {
            stepWait = chunk;
            if (! designer.busy()) { designer.begin (applied); pending = false; }
            if (designer.step()) conv.load (designer.ir(), false);
        }
        float* w[2] { wet.getWritePointer (0), wet.getWritePointer (1) };
        for (int c = 0; c < nch; ++c)
        {
            const float* d = buf.getReadPointer (c, i);
            std::memcpy (w[c], d, sizeof (float) * (size_t) n);
            const auto r = FloatVectorOperations::findMinAndMax (d, n);
            pkIn = std::max (pkIn, std::max (-r.getStart(), r.getEnd()));
        }
        conv.process (w, nch, n);
        for (int c = 0; c < nch; ++c)
        {
            elec[(size_t) c].process (w[c], n);
            if (s.engine == 1) for (int j = 0; j < n; ++j) w[c][j] = sat1[(size_t) c].process (w[c][j]);
        }
        const float p0 = power;
        for (int c = 0; c < nch; ++c)
        {
            float* d = buf.getWritePointer (c, i); float p = p0;
            for (int j = 0; j < n; ++j)
            {
                p += std::clamp (target - p, -powerStep, powerStep);
                d[j] += (w[c][j] - d[j]) * p * p * (3.0f - 2.0f * p);
            }
            power = p;
            const auto r = FloatVectorOperations::findMinAndMax (d, n);
            pkOut = std::max (pkOut, std::max (-r.getStart(), r.getEnd()));
        }
        i += n;
    }
    const float k = std::pow (decay, (float) total);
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
            { "Voz principal con cuerpo",            { { "mic", 3 }, { "dist", 15 }, { "cut", 2 } } },
            { "Voz de rap brillante",                 { { "mic", 7 }, { "amt", 120 }, { "cut", 2 } } },
            { "Voz suave y cercana",                  { { "mic", 0 }, { "dist", 11 }, { "cut", 1 } } },
            { "Voz de estudio limpia",                { { "mic", 1 }, { "cut", 2 } } },
            { "Voz con mucha ese",                    { { "mic", 2 }, { "ang", 35 }, { "cut", 2 } } },
            { "Voz grabada muy pegada",              { { "mic", 1 }, { "dist", 50 }, { "cut", 2 } } },
            { "Coros con aire",                       { { "mic", 5 }, { "dist", 35 }, { "cut", 3 } } },
            { "Guitarra ac\xc3\xbastica",                    { { "mic", 6 }, { "ang", 20 }, { "cut", 2 } } },
            { "Bombo con golpe",                      { { "mic", 4 }, { "amt", 120 }, { "dist", 12 }, { "sat", 180 } } },
            { "Locuci\xc3\xb3n de radio",                    { { "mic", 3 }, { "dist", 7 }, { "sat", 130 }, { "cut", 1 } } },
            { "Voz urbana con filo",                  { { "mic", 8 }, { "dist", 14 }, { "cut", 2 } } },
        };
        return p;
    }
}
int TopCapsulaProcessor::getNumPrograms() { return (int) presets().size(); }
const String TopCapsulaProcessor::getProgramName (int i) { return u8 (presets()[(size_t) jlimit (0, getNumPrograms() - 1, i)].name); }
void TopCapsulaProcessor::setCurrentProgram (int i)
{
    program = jlimit (0, getNumPrograms() - 1, i);
    const float keepSrc = raw.src->load(), keepCorr = raw.corr->load();     // tu microfono no cambia con los presets
    auto set = [this] (const char* id, float v) { auto* r = apvts.getParameter (id); r->setValueNotifyingHost (r->convertTo0to1 (v)); };
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (p))
            if (r->getParameterID() != "power" && r->getParameterID() != "src" && r->getParameterID() != "corr") r->setValueNotifyingHost (r->getDefaultValue());
    set ("src", keepSrc); set ("corr", keepCorr);
    for (const auto& kv : presets()[(size_t) program].v) set (kv.first, kv.second);
}

void TopCapsulaProcessor::getStateInformation (MemoryBlock& d)
{
    auto st = apvts.copyState();
    st.setProperty ("program", program, nullptr);
    st.setProperty ("version", 2, nullptr);
    st.setProperty ("ancho", viewW.load(), nullptr);
    if (auto x = st.createXml()) copyXmlToBinary (*x, d);
}
void TopCapsulaProcessor::setStateInformation (const void* data, int size)
{
    if (auto x = getXmlFromBinary (data, size))
        if (x->hasTagName (apvts.state.getType()))
        {
            auto st = ValueTree::fromXml (*x);
            program = (int) st.getProperty ("program", 0);
            viewW = (int) st.getProperty ("ancho", 1240);
            // los proyectos de la version 1 no traen estos parametros: se completan y siguen sonando igual que antes
            const bool old = ! st.hasProperty ("version");
            for (auto* p : getParameters())
                if (auto* r = dynamic_cast<RangedAudioParameter*> (p))
                {
                    const auto id = r->getParameterID();
                    if (! st.getChildWithProperty ("id", id).isValid())
                    {
                        ValueTree c ("PARAM");
                        c.setProperty ("id", id, nullptr);
                        c.setProperty ("value", id == "motor" && old ? 1.0f : r->convertFrom0to1 (r->getDefaultValue()), nullptr);
                        st.appendChild (c, nullptr);
                    }
                }
            apvts.replaceState (st);
            // un programa puede dejar un interruptor en 0.63: al abrir el proyecto vuelve a su valor exacto
            for (auto* p : getParameters())
                if (auto* r = dynamic_cast<RangedAudioParameter*> (p))
                {
                    const float v = r->convertTo0to1 ((float) st.getChildWithProperty ("id", r->getParameterID()).getProperty ("value"));
                    if (std::abs (r->getValue() - v) > 1.0e-4f) r->setValueNotifyingHost (v);
                }
        }
}

AudioProcessorEditor* TopCapsulaProcessor::createEditor() { return new TopCapsulaEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopCapsulaProcessor(); }
