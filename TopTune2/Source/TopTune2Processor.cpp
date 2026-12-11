#include "TopTune2Processor.h"
#include "TopTune2Editor.h"

//==============================================================================
const juce::StringArray& TopTune2Processor::keyNames()
{
    static const juce::StringArray k { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return k;
}
const juce::StringArray& TopTune2Processor::scaleNames()
{
    static const juce::StringArray s { "Mayor", "Menor", juce::String::fromUTF8 ("Crom\xc3\xa1tica"), "Personalizada" };
    return s;
}
const juce::StringArray& TopTune2Processor::stabNames()
{
    static const juce::StringArray s { "Apagado", "Corto", "Medio", "Largo" };
    return s;
}

static inline float safetyClip (float x) noexcept
{
    const float a = std::abs (x);
    if (a <= 0.95f) return x;
    return std::copysign (0.95f + 0.05f * std::tanh ((a - 0.95f) * 20.0f), x);
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout TopTune2Processor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto addF = [&ps] (const char* id, const char* name, NormalisableRange<float> r, float def, String unit, int decimals)
    {
        auto toText = [unit, decimals] (float v, int) { return String (v, decimals) + (unit.isNotEmpty() ? " " + unit : String()); };
        auto fromText = [] (const String& t) { return t.retainCharacters ("-0123456789.").getFloatValue(); };
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), r, def,
                          AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction (toText)
                                                         .withValueFromStringFunction (fromText)));
    };
    auto addC = [&ps] (const char* id, const char* name, const StringArray& items, int def)
    { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, String::fromUTF8 (name), items, def)); };
    auto addB = [&ps] (const char* id, const char* name, bool def)
    { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, String::fromUTF8 (name), def)); };

    // Velocidad: -3 .. 200 ms (por debajo de 0 cambia de nota antes de tiempo)
    NormalisableRange<float> speed (-3.0f, 200.0f, 0.1f); speed.setSkewForCentre (25.0f);
    addF ("speed", "Velocidad", speed, 20.0f, "ms", 1);
    addF ("amount", "Cantidad", { 0.0f, 100.0f, 0.1f }, 100.0f, "%", 0);
    addF ("sustain", "Sost\xc3\xa9n", { -100.0f, 100.0f, 1.0f }, 0.0f, "", 0);
    addC ("stab", "Estabilizador", stabNames(), 0);
    addC ("key", "Tonalidad", keyNames(), 0);
    addC ("scale", "Escala", scaleNames(), scaleChromatic);
    addF ("ref", "Referencia", { 430.0f, 450.0f, 0.1f }, 440.0f, "Hz", 1);
    addB ("direct", "Directo", false);
    addF ("dbl_mix", "Doble", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0);
    addF ("dbl_width", "Ancho", { 0.0f, 100.0f, 0.1f }, 100.0f, "%", 0);
    addB ("power", "Encendido", true);
    addF ("out", "Salida", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB", 1);
    return { ps.begin(), ps.end() };
}

//==============================================================================
TopTune2Processor::TopTune2Processor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "TopTune2", createLayout())
{
}

bool TopTune2Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet(), in = layouts.getMainInputChannelSet();
    const bool okOut = out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
    const bool okIn  = in  == juce::AudioChannelSet::mono() || in  == juce::AudioChannelSet::stereo();
    return okOut && okIn;
}

void TopTune2Processor::rebuildEngine()
{
    engineDirect = p ("direct") > 0.5f;
    engineStab = ! engineDirect && (int) p ("stab") > 0;
    engine.prepare (sr, engineDirect, engineStab);
    setLatencySamples (engine.getLatency());
}

void TopTune2Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate; blockSize = samplesPerBlock;
    rebuildEngine();
    outGain.reset (sr, 0.05);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p ("out")));
}

int TopTune2Processor::getActiveMask() const
{
    const int scale = (int) p ("scale");
    if (scale == scaleCustom) return customMask.load() & 0xFFF;
    if (scale == scaleChromatic) return 0xFFF;
    const int key = (int) p ("key");
    const int m = scale == scaleMajor ? 0xAB5 : 0x5AD;    // mayor: C D E F G A B ; menor natural: C D Eb F G Ab Bb
    return ((m << key) | (m >> (12 - key))) & 0xFFF;
}

void TopTune2Processor::toggleNote (int pc)
{
    pc = ((pc % 12) + 12) % 12;
    int m = getActiveMask();
    m ^= 1 << pc;
    if (m == 0) m = 1 << pc;          // al menos una nota
    customMask.store (m);
    if (auto* sp = apvts.getParameter ("scale"))
        sp->setValueNotifyingHost (sp->convertTo0to1 ((float) scaleCustom));
}

//==============================================================================
void TopTune2Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    for (int ch = numIn; ch < numOut; ++ch) buffer.clear (ch, 0, n);
    if (n == 0 || numIn == 0) return;
    if (numIn == 1 && numOut > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    // Directo y Estabilizador cambian la latencia: se rearma el motor
    const bool direct = p ("direct") > 0.5f;
    if (direct != engineDirect || (! direct && (int) p ("stab") > 0) != engineStab) rebuildEngine();

    tt2::Settings s;
    s.speedMs = p ("speed");
    s.amount = p ("amount") * 0.01;
    s.sustain = p ("sustain");
    s.stab = (int) p ("stab");
    s.mask = getActiveMask();
    s.refHz = p ("ref");
    s.dblMix = p ("dbl_mix") * 0.01;
    s.dblWidth = p ("dbl_width") * 0.01;
    s.power = p ("power") > 0.5f;

    float* L = buffer.getWritePointer (0);
    float* R = numOut > 1 ? buffer.getWritePointer (1) : nullptr;
    engine.process (L, R, n, s);

    outGain.setTargetValue (juce::Decibels::decibelsToGain (p ("out")));
    for (int i = 0; i < n; ++i)
    {
        const float g = outGain.getNextValue();
        L[i] = safetyClip (L[i] * g);
        if (R) R[i] = safetyClip (R[i] * g);
    }
}

//==============================================================================
struct TT2Preset { const char* name; std::vector<std::pair<const char*, float>> v; };

static const std::vector<TT2Preset>& presets()
{
    static const std::vector<TT2Preset> list {
        { "Inicial",                 { } },
        { "Base de medicion (C mayor, 25 ms)", { { "scale", 0 }, { "speed", 25 } } },
        { "Natural",                 { { "speed", 45 }, { "amount", 90 }, { "sustain", -35 } } },
        { "Pop brillante",           { { "speed", 12 }, { "sustain", 20 } } },
        { "Trap duro",               { { "speed", 0 }, { "scale", 1 }, { "key", 9 } } },
        { "Robot anticipado",        { { "speed", -3 } } },
        { "Balada que respira",      { { "speed", 60 }, { "sustain", -60 }, { "stab", 2 } } },
        { "Notas largas firmes",     { { "speed", 30 }, { "sustain", 60 }, { "stab", 3 } } },
        { "Doble ancho",             { { "speed", 20 }, { "dbl_mix", 50 }, { "dbl_width", 100 } } },
        { "Doble cerrado",           { { "speed", 20 }, { "dbl_mix", 35 }, { "dbl_width", 40 } } },
        { "Directo en vivo",         { { "direct", 1 }, { "speed", 20 } } },
    };
    return list;
}

int TopTune2Processor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopTune2Processor::getProgramName (int i)
{ return juce::isPositiveAndBelow (i, (int) presets().size()) ? juce::String::fromUTF8 (presets()[(size_t) i].name) : juce::String(); }

void TopTune2Processor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size())) return;
    currentProgram = index;
    // se respetan la tonalidad, la escala y la referencia del usuario salvo que el preset las defina
    const char* keep[] = { "key", "scale", "ref" };
    float kept[3];
    for (int i = 0; i < 3; ++i) kept[i] = apvts.getParameter (keep[i])->getValue();
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    for (int i = 0; i < 3; ++i) apvts.getParameter (keep[i])->setValueNotifyingHost (kept[i]);
    for (const auto& [id, val] : presets()[(size_t) index].v)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (val));
}

void TopTune2Processor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("customMask", customMask.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void TopTune2Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) tree.getProperty ("program", 0);
            customMask.store ((int) tree.getProperty ("customMask", 0xAB5));
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* TopTune2Processor::createEditor() { return new TopTune2Editor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopTune2Processor(); }
