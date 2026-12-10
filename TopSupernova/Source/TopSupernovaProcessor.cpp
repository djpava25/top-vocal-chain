#include "TopSupernovaProcessor.h"
#include "TopSupernovaEditor.h"

const juce::StringArray& TopSupernovaProcessor::styleNames()
{
    static const juce::StringArray s { "Luna", "Cometa", "Saturno", juce::String::fromUTF8 ("P\xc3\xbalsar"), juce::String::fromUTF8 ("Qu\xc3\xa1sar") };
    return s;
}

juce::AudioProcessorValueTreeState::ParameterLayout TopSupernovaProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto addF = [&ps] (const char* id, const char* name, NormalisableRange<float> r, float def, String unit, int decimals)
    {
        auto toText = [unit, decimals] (float v, int) { return String (v, decimals) + (unit.isNotEmpty() ? " " + unit : String()); };
        auto fromText = [] (const String& t) { return t.retainCharacters ("-0123456789.").getFloatValue(); };
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), r, def,
                          AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction (toText).withValueFromStringFunction (fromText)));
    };
    auto addB = [&ps] (const char* id, const char* name, bool def)
    { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, String::fromUTF8 (name), def)); };

    addF ("drive", "Drive", { 0.0f, 10.0f, 0.01f }, 3.0f, "", 1);
    addB ("bigbang", "Big Bang", false);
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "style", 1 }, "Estilo", styleNames(), 0));
    NormalisableRange<float> lc (20.0f, 1000.0f, 0.1f); lc.setSkewForCentre (140.0f);
    addF ("lowcut", "Corte bajo", lc, 20.0f, "Hz", 0);
    addB ("gravity", "Gravedad", false);
    addF ("tone", "Tono", { -100.0f, 100.0f, 0.1f }, 0.0f, "", 0);
    NormalisableRange<float> hc (1000.0f, 20000.0f, 1.0f); hc.setSkewForCentre (4500.0f);
    addF ("highcut", "Corte alto", hc, 20000.0f, "Hz", 0);
    addB ("horizon", "Horizonte", false);
    addF ("out", "Salida", { -24.0f, 6.0f, 0.1f }, 0.0f, "dB", 1);
    addB ("auto", "Auto", false);
    addF ("mix", "Mezcla", { 0.0f, 100.0f, 0.1f }, 100.0f, "%", 0);
    addB ("power", "Encendido", true);
    return { ps.begin(), ps.end() };
}

TopSupernovaProcessor::TopSupernovaProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "TopSupernova", createLayout())
{
    using OS = juce::dsp::Oversampling<float>;
    os.clearOversamplingStages();
    os.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.06f, -100.0f, 0.06f, -100.0f);
    os.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.12f, -90.0f, 0.12f, -90.0f);
    os.setUsingIntegerLatency (true);
    sn::AutoTable::get();   // tabla de Auto lista desde el principio
}

bool TopSupernovaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

sn::Settings TopSupernovaProcessor::settings() const
{
    sn::Settings s;
    s.drive = p ("drive");
    s.bigBang = p ("bigbang") > 0.5f;
    s.style = juce::jlimit (0, (int) sn::numStyles - 1, (int) p ("style"));
    s.lowCut = p ("lowcut");
    s.gravity = p ("gravity") > 0.5f;
    s.tone = p ("tone") * 0.01;
    s.highCut = p ("highcut");
    s.horizon = p ("horizon") > 0.5f;
    s.outDb = p ("out");
    s.autoGain = p ("auto") > 0.5f;
    s.mix = p ("mix") * 0.01;
    return s;
}

void TopSupernovaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate > 1000.0 ? sampleRate : 44100.0;
    maxBlock = std::max (1, samplesPerBlock);
    os.reset(); os.initProcessing ((size_t) maxBlock);
    latency = (int) std::round (os.getLatencyInSamples());
    setLatencySamples (latency);
    for (int c = 0; c < 2; ++c)
    {
        ch[c].prepare (sr); shaper[c].prepare (sr * (double) os.getOversamplingFactor());
        delayLine[c].assign ((size_t) std::max (1, latency), 0.0f);
    }
    delayPos = 0;
    dry.setSize (2, maxBlock);
    haveLast = false;
    const auto s = settings();
    driveSm.reset (sr, 0.03); driveSm.setCurrentAndTargetValue ((float) sn::driveGain (s));
    outSm.reset (sr, 0.05); outSm.setCurrentAndTargetValue (1.0f);
    mixSm.reset (sr, 0.05); mixSm.setCurrentAndTargetValue ((float) s.mix);
    powerSm.reset (sr, 0.03); powerSm.setCurrentAndTargetValue (p ("power") > 0.5f ? 1.0f : 0.0f);
    meterAcc = outAcc = 0.0;
    prepared = true;
}

void TopSupernovaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int chs = std::min ({ 2, getTotalNumInputChannels(), buffer.getNumChannels() });
    for (int c = chs; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (! prepared || n == 0 || chs == 0) return;
    if (n > maxBlock) { maxBlock = n; os.initProcessing ((size_t) n); dry.setSize (2, n, false, false, true); }

    const auto s = settings();
    auto moved = [] (double a, double b) { return std::abs (a - b) > 1.0e-9; };
    const bool filtChanged = ! haveLast || moved (s.lowCut, last.lowCut) || s.gravity != last.gravity || moved (s.tone, last.tone)
                             || moved (s.highCut, last.highCut) || s.horizon != last.horizon || s.style != last.style;
    if (filtChanged) for (int c = 0; c < chs; ++c) ch[c].configure (s);
    if (! haveLast || s.style != last.style) for (int c = 0; c < chs; ++c) shaper[c].setStyle (s.style);
    last = s; haveLast = true;

    // copia seca alineada con la latencia del sobremuestreo (Mezcla y Encendido sin desfase)
    for (int c = 0; c < chs; ++c)
    {
        auto* x = buffer.getReadPointer (c); auto* d = dry.getWritePointer (c); auto& dl = delayLine[c];
        int pos = delayPos;
        for (int i = 0; i < n; ++i)
        {
            if (latency > 0) { d[i] = dl[(size_t) pos]; dl[(size_t) pos] = x[i]; if (++pos >= latency) pos = 0; }
            else d[i] = x[i];
        }
    }
    if (latency > 0) delayPos = (delayPos + n) % latency;

    // antes de saturar: filtros, tono, color del estilo y Drive (+ medidor del nucleo)
    driveSm.setTargetValue ((float) sn::driveGain (s));
    const double mA = 1.0 - std::exp (-1.0 / (0.3 * sr));
    double acc = meterAcc;
    for (int i = 0; i < n; ++i)
    {
        const double g = driveSm.getNextValue();
        double e = 0.0;
        for (int c = 0; c < chs; ++c)
        {
            float* x = buffer.getWritePointer (c);
            const double v = ch[c].pre ((double) x[i]) * g;
            x[i] = (float) v; e = std::max (e, v * v);
        }
        acc += mA * (e - acc);
    }
    meterAcc = acc;
    coreDb.store ((float) (10.0 * std::log10 (std::max (2.0 * acc, 1e-12))));   // nivel de seno equivalente (pico)

    // saturacion sobremuestreada 4x
    {
        juce::dsp::AudioBlock<float> blk (buffer.getArrayOfWritePointers(), (size_t) chs, (size_t) n);
        auto up = os.processSamplesUp (blk);
        for (int c = 0; c < chs; ++c)
        {
            float* q = up.getChannelPointer ((size_t) c);
            for (size_t i = 0; i < up.getNumSamples(); ++i) q[i] = (float) shaper[c].process ((double) q[i]);
        }
        os.processSamplesDown (blk);
    }

    // despues: balance del estilo, DC, corte alto, salida (o Auto), mezcla y encendido
    const float aDb = s.autoGain ? sn::AutoTable::get().lookup (s) : 0.0f;
    autoDb.store (aDb);
    outSm.setTargetValue (juce::Decibels::decibelsToGain ((float) s.outDb + aDb));
    mixSm.setTargetValue ((float) s.mix);
    powerSm.setTargetValue (p ("power") > 0.5f ? 1.0f : 0.0f);
    const double oA = 1.0 - std::exp (-1.0 / (0.3 * sr));
    double oacc = outAcc;
    for (int i = 0; i < n; ++i)
    {
        const float og = outSm.getNextValue(), m = mixSm.getNextValue(), pw = powerSm.getNextValue();
        double e = 0.0;
        for (int c = 0; c < chs; ++c)
        {
            float* x = buffer.getWritePointer (c);
            const float d = dry.getSample (c, i);
            const float wet = (float) ch[c].post ((double) x[i]) * og;
            const float y = d + m * (wet - d);
            x[i] = d + pw * (y - d);
            e = std::max (e, (double) x[i] * x[i]);
        }
        oacc += oA * (e - oacc);
    }
    outAcc = oacc;
    outDb.store ((float) (10.0 * std::log10 (std::max (2.0 * oacc, 1e-12))));
    if (chs == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
}

//==============================================================================
struct SNPreset { const char* name; std::vector<std::pair<const char*, float>> v; };
static const std::vector<SNPreset>& presets()
{
    static const std::vector<SNPreset> list {
        { "Inicial",                 { } },
        { "Calor en la voz",         { { "style", 0 }, { "drive", 3.5f }, { "auto", 1 }, { "mix", 70 } } },
        { "Bombo con peso",          { { "style", 2 }, { "drive", 5.0f }, { "lowcut", 30 }, { "gravity", 1 }, { "auto", 1 } } },
        { "Caja agresiva",           { { "style", 4 }, { "drive", 6.5f }, { "tone", 25 }, { "auto", 1 }, { "mix", 60 } } },
        { "Bajo gordo",              { { "style", 1 }, { "drive", 5.5f }, { "lowcut", 35 }, { "gravity", 1 }, { "highcut", 7000 }, { "auto", 1 } } },
        { "Triodo con golpe",        { { "style", 3 }, { "drive", 6.0f }, { "auto", 1 } } },
        { "Guitarra con horizonte",  { { "style", 4 }, { "drive", 8.0f }, { "highcut", 4500 }, { "horizon", 1 }, { "auto", 1 } } },
        { "Radio vieja",             { { "style", 2 }, { "drive", 6.0f }, { "lowcut", 900 }, { "highcut", 2600 }, { "horizon", 1 }, { "auto", 1 } } },
        { "Paralelo en bateria",     { { "style", 3 }, { "drive", 7.5f }, { "mix", 35 }, { "auto", 1 } } },
        { "Brillo de cinta",         { { "style", 0 }, { "drive", 2.5f }, { "tone", 30 }, { "auto", 1 } } },
        { "Big Bang total",          { { "style", 4 }, { "drive", 7.0f }, { "bigbang", 1 }, { "highcut", 9000 }, { "auto", 1 } } },
    };
    return list;
}
int TopSupernovaProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopSupernovaProcessor::getProgramName (int i)
{ return juce::isPositiveAndBelow (i, (int) presets().size()) ? juce::String::fromUTF8 (presets()[(size_t) i].name) : juce::String(); }
void TopSupernovaProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size())) return;
    currentProgram = index;
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (rp->getParameterID() != "power") rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& [id, val] : presets()[(size_t) index].v)
        if (auto* rp = apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (val));
}

void TopSupernovaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}
void TopSupernovaProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* TopSupernovaProcessor::createEditor() { return new TopSupernovaEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopSupernovaProcessor(); }
