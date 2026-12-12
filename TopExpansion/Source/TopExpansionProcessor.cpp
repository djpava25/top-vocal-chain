#include "TopExpansionProcessor.h"
#include "TopExpansionEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout TopExpansionProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto addF = [&ps] (const char* id, const char* name, NormalisableRange<float> r, float def, String unit, int dec)
    {
        auto toText = [unit, dec] (float v, int) { return String (v, dec) + (unit.isNotEmpty() ? " " + unit : String()); };
        auto fromText = [] (const String& t) { return t.retainCharacters ("-0123456789.").getFloatValue(); };
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), r, def,
                          AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction (toText).withValueFromStringFunction (fromText)));
    };
    auto addB = [&ps] (const char* id, const char* name, bool def) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, String::fromUTF8 (name), def)); };

    addF ("input", "Entrada", { -6.0f, 12.0f, 0.1f }, 0.0f, "dB", 1);
    addF ("effect", "Expansi\xc3\xb3n", { 0.0f, 100.0f, 0.1f }, 100.0f, "%", 1);
    addF ("curve", "Curva", { -50.0f, 50.0f, 0.1f }, 0.0f, "", 1);
    addB ("clip", "Techo 0 dB", true);
    addB ("bands", "Tres bandas", false);
    addF ("output", "Salida", { -12.0f, 0.0f, 0.1f }, 0.0f, "dB", 1);
    addB ("power", "Encendido", true);
    return { ps.begin(), ps.end() };
}

TopExpansionProcessor::TopExpansionProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "TopExpansion", createLayout())
{
    using OS = juce::dsp::Oversampling<float>;
    os.clearOversamplingStages();
    os.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.06f, -100.0f, 0.06f, -100.0f);
    os.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.12f, -90.0f, 0.12f, -90.0f);
    os.setUsingIntegerLatency (true);
}

bool TopExpansionProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) && l.getMainInputChannelSet() == out;
}

tx::Settings TopExpansionProcessor::settings() const
{
    tx::Settings s;
    s.inDb = p ("input");
    s.effect = p ("effect") * 0.01;
    s.curve = p ("curve") / 50.0;
    s.clip = p ("clip") > 0.5f;
    s.bands = p ("bands") > 0.5f;
    s.outDb = p ("output");
    return s;
}

void TopExpansionProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate > 1000.0 ? sampleRate : 44100.0;
    maxBlock = std::max (1, samplesPerBlock);
    os.reset(); os.initProcessing ((size_t) maxBlock);
    ceil.prepare (sr);
    latency = (int) std::round (os.getLatencyInSamples()) + ceil.latency();
    setLatencySamples (latency);
    const double osr = sr * (double) os.getOversamplingFactor();
    for (int c = 0; c < 2; ++c) { ch[c].prepare (osr); delayLine[c].assign ((size_t) std::max (1, latency), 0.0f); }
    delayPos = 0;
    dry.setSize (2, maxBlock);
    const auto s = settings();
    inSm.reset (sr, 0.03);  inSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain ((float) s.inDb));
    outSm.reset (sr, 0.03); outSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain ((float) s.outDb));
    powerSm.reset (sr, 0.03); powerSm.setCurrentAndTargetValue (p ("power") > 0.5f ? 1.0f : 0.0f);
    effectSm.reset (osr, 0.03); effectSm.setCurrentAndTargetValue ((float) s.effect);
    curveSm.reset (osr, 0.03);  curveSm.setCurrentAndTargetValue ((float) s.curve);
    inPk = outPk = msIn = msOut = 0.0;
    prepared = true;
}

void TopExpansionProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int chs = std::min ({ 2, getTotalNumInputChannels(), buffer.getNumChannels() });
    for (int c = chs; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (! prepared || n == 0 || chs == 0) return;
    if (n > maxBlock) { maxBlock = n; os.initProcessing ((size_t) n); dry.setSize (2, n, false, false, true); }

    auto s = settings();

    // copia seca alineada con la latencia del sobremuestreo (Encendido sin desfase)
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

    // entrada
    inSm.setTargetValue (juce::Decibels::decibelsToGain ((float) s.inDb));
    const double pkDecay = std::exp (-1.0 / (0.25 * sr));
    double ip = inPk;
    for (int i = 0; i < n; ++i)
    {
        const float g = inSm.getNextValue();
        double e = 0.0;
        for (int c = 0; c < chs; ++c) { float* x = buffer.getWritePointer (c); x[i] *= g; e = std::max (e, (double) std::abs (x[i])); }
        ip = std::max (e, ip * pkDecay);
    }
    inPk = ip;
    inDb.store ((float) juce::Decibels::gainToDecibels (ip, -90.0));

    // curva sobremuestreada 4x
    {
        juce::dsp::AudioBlock<float> blk (buffer.getArrayOfWritePointers(), (size_t) chs, (size_t) n);
        auto up = os.processSamplesUp (blk);
        const size_t un = up.getNumSamples();
        const double osr = sr * (double) os.getOversamplingFactor(), k = 1.0 - std::exp (-1.0 / (0.3 * osr));
        effectSm.setTargetValue ((float) s.effect);
        curveSm.setTargetValue ((float) s.curve);
        float* q0 = up.getChannelPointer (0);
        float* q1 = chs > 1 ? up.getChannelPointer (1) : nullptr;
        double mi = msIn, mo = msOut;
        for (size_t i = 0; i < un; ++i)
        {
            s.effect = effectSm.getNextValue(); s.curve = curveSm.getNextValue();
            const double a = q0[i], ya = ch[0].process (a, s);
            q0[i] = (float) ya;
            double ei = a * a, eo = ya * ya;
            if (q1 != nullptr) { const double b = q1[i], yb = ch[1].process (b, s); q1[i] = (float) yb; ei += b * b; eo += yb * yb; }
            mi += k * (ei - mi); mo += k * (eo - mo);
        }
        msIn = mi; msOut = mo;
        liftDb.store (mi > 1.0e-9 ? (float) (10.0 * std::log10 (mo / mi)) : 0.0f);
        os.processSamplesDown (blk);
    }

    // sin Tres bandas la curva nunca pasa de 0 dBFS (como la referencia); el filtro de vuelta a 48 kHz puede dejar
    // un sobrepico corto en golpes fuertes: el techo con 1 ms de anticipacion lo baja sin recortar
    {
        const bool limit = ! s.bands;
        float* q0 = buffer.getWritePointer (0);
        float* q1 = chs > 1 ? buffer.getWritePointer (1) : nullptr;
        for (int i = 0; i < n; ++i)
        {
            float a = q0[i], b = q1 != nullptr ? q1[i] : 0.0f;
            ceil.process (a, b, limit);
            q0[i] = a; if (q1 != nullptr) q1[i] = b;
        }
    }
    // salida y encendido
    outSm.setTargetValue (juce::Decibels::decibelsToGain ((float) s.outDb));
    powerSm.setTargetValue (p ("power") > 0.5f ? 1.0f : 0.0f);
    double op = outPk;
    for (int i = 0; i < n; ++i)
    {
        const float og = outSm.getNextValue(), pw = powerSm.getNextValue();
        double e = 0.0;
        for (int c = 0; c < chs; ++c)
        {
            float* x = buffer.getWritePointer (c);
            const float d = dry.getSample (c, i);
            x[i] = d + pw * (x[i] * og - d);
            e = std::max (e, (double) std::abs (x[i]));
        }
        op = std::max (e, op * pkDecay);
    }
    outPk = op;
    outDb.store ((float) juce::Decibels::gainToDecibels (op, -90.0));
    if (chs == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
}

//==============================================================================
struct TXPreset { const char* name; std::vector<std::pair<const char*, float>> v; };
static const std::vector<TXPreset>& presets()
{
    static const std::vector<TXPreset> list {
        { "Inicial",                 { } },
        { "M\xc3\xa1s fuerte, suave",       { { "input", 1.5f }, { "effect", 100 }, { "curve", 0 } } },
        { "Brillo de mezcla",        { { "effect", 70 }, { "curve", 25 } } },
        { "Master pegado",           { { "input", 3.0f }, { "curve", -20 }, { "output", -0.3f } } },
        { "Bombo y bajo",            { { "bands", 1 }, { "curve", 40 }, { "effect", 80 } } },
        { "Voz al frente",           { { "effect", 60 }, { "curve", 15 } } },
        { "Sin techo",               { { "clip", 0 }, { "input", 2.0f }, { "output", -3.0f } } },
    };
    return list;
}
int TopExpansionProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopExpansionProcessor::getProgramName (int i)
{ return juce::isPositiveAndBelow (i, (int) presets().size()) ? juce::String::fromUTF8 (presets()[(size_t) i].name) : juce::String(); }
void TopExpansionProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size())) return;
    currentProgram = index;
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (rp->getParameterID() != "power") rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& [id, val] : presets()[(size_t) index].v)
        if (auto* rp = apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (val));
}

void TopExpansionProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}
void TopExpansionProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* TopExpansionProcessor::createEditor() { return new TopExpansionEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopExpansionProcessor(); }
