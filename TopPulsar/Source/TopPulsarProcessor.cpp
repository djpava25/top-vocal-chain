#include "TopPulsarProcessor.h"
#include "TopPulsarEditor.h"

namespace
{
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> p {
            { "Inicio", {} },
            { "Voz: nivelador clasico", { { "peak", 52.0f }, { "gain", 50.0f } } },
            { "Voz al frente (reggaeton)", { { "peak", 62.0f }, { "gain", 56.0f } } },
            { "Voz suave (balada, bachata)", { { "peak", 45.0f }, { "gain", 46.0f } } },
            { "Voz con picos (LIMIT)", { { "peak", 58.0f }, { "gain", 52.0f }, { "mode", 1.0f } } },
            { "Voz brillante sin eses duras", { { "peak", 54.0f }, { "gain", 51.0f }, { "emph", 45.0f } } },
            { "Coros pegados", { { "peak", 60.0f }, { "gain", 53.0f } } },
            { "Bajo / 808 parejo", { { "peak", 58.0f }, { "gain", 52.0f } } },
            { "Guitarra", { { "peak", 50.0f }, { "gain", 48.0f } } },
            { "Bateria en paralelo", { { "peak", 78.0f }, { "gain", 60.0f }, { "mode", 1.0f }, { "mix", 45.0f } } },
            { "Piano", { { "peak", 44.0f }, { "gain", 45.0f } } },
            { "Bus suave", { { "peak", 35.0f }, { "gain", 42.0f } } },
            { "Color oscuro (unidad vieja)", { { "peak", 50.0f }, { "gain", 49.0f }, { "unit", 2.0f } } } };
        return p;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout TopPulsarProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&ps] (const char* id, const char* name, float lo, float hi, float d, float st, const char* unit)
    { ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, st), d, AudioParameterFloatAttributes().withLabel (unit))); };
    auto C = [&ps] (const char* id, const char* name, StringArray items, int d) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, d)); };
    auto B = [&ps] (const char* id, const char* name, bool d) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, d)); };
    F ("gain", "Gain", 0, 100, 40.0f, 0.1f, "");
    F ("peak", "Peak Reduction", 0, 100, 0.0f, 0.1f, "");
    C ("mode", "Compress / Limit", { "COMPRESS", "LIMIT" }, 0);
    F ("emph", "HF Emphasis (R37)", 0, 100, 0.0f, 0.1f, "");
    C ("unit", "Unidad", { "Clasica", "Limpia", "Oscura" }, 0);
    F ("mix", "Mix", 0, 100, 100.0f, 0.1f, "%");
    C ("meter", "Meter", { "GR", "+4", "+10" }, 0);
    B ("power", "Power", true);
    return { ps.begin(), ps.end() };
}

TopPulsarProcessor::TopPulsarProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopPulsar", createLayout())
{
    using OS = juce::dsp::Oversampling<float>;
    os.clearOversamplingStages();
    os.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.06f, -110.0f, 0.06f, -110.0f);
    os.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.20f, -100.0f, 0.20f, -100.0f);
    os.setUsingIntegerLatency (true);
   #if defined (PULSAR_TUNE)
    auto env = [] (const char* k, double& v) { if (auto* e = std::getenv (k)) v = std::atof (e); };
    env ("P_VEL", lv.vEl); env ("P_LAW", lv.lightLaw); env ("P_LAM", lv.lambdaLimit); env ("P_FF", lv.ffMax); env ("P_FLK", lv.flicker);
    env ("P_BETA", lv.spec.beta); env ("P_KAPPA", lv.spec.kappa); env ("P_TAUR", lv.spec.tauR); env ("P_LSAT", lv.spec.Lsat);
    env ("P_A2", lv.spec.a2); env ("P_C2", lv.spec.c2); env ("P_D2", lv.spec.d2); env ("P_A3", lv.spec.a3); env ("P_C3", lv.spec.c3); env ("P_D3", lv.spec.d3);
    env ("P_RISE", lv.riseMs); env ("P_FALL", lv.fallMs);
   #endif
}

bool TopPulsarProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

pulsar::Settings TopPulsarProcessor::settings() const
{
    auto f = [this] (const char* id) { return (double) apvts.getRawParameterValue (id)->load(); };
    pulsar::Settings s;
    s.gain = f ("gain"); s.peak = f ("peak"); s.emph = f ("emph"); s.limit = f ("mode") > 0.5; s.unit = (int) std::lround (f ("unit"));
    return s;
}

void TopPulsarProcessor::prepareToPlay (double sr, int block)
{
    os.reset(); os.initProcessing ((size_t) std::max (1, block));
    latency = (int) std::round (os.getLatencyInSamples()); setLatencySamples (latency);
    lv.prepare (sr * (double) os.getOversamplingFactor(), std::min (2, std::max (1, getTotalNumInputChannels())));
    lv.set (settings(), true);
    dry.setSize (2, block);
    for (auto& d : delay) d.assign ((size_t) std::max (1, latency), 0.0f);
    delayPos = 0;
    mixSm.reset (sr, 0.05); onSm.reset (sr, 0.03);
    mixSm.setCurrentAndTargetValue (apvts.getRawParameterValue ("mix")->load() * 0.01f);
    onSm.setCurrentAndTargetValue (apvts.getRawParameterValue ("power")->load() > 0.5f ? 1.0f : 0.0f);
    ms = 0; msA = 1.0 - std::exp (-1.0 / (0.065 * sr));     // integrador del VU (aguja de ~300 ms en el editor)
}

void TopPulsarProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), chs = std::min (2, getTotalNumInputChannels());
    for (int c = chs; c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);
    if (n == 0 || chs == 0) return;
    if (n > dry.getNumSamples()) dry.setSize (2, n, false, false, true);
    for (int c = 0; c < chs; ++c)
    {
        auto* x = buffer.getReadPointer (c); auto* d = dry.getWritePointer (c); auto& dl = delay[(size_t) c];
        int pos = delayPos;
        for (int i = 0; i < n; ++i)
        {
            if (latency > 0) { d[i] = dl[(size_t) pos]; dl[(size_t) pos] = x[i]; if (++pos >= latency) pos = 0; }
            else d[i] = x[i];
        }
    }
    if (latency > 0) delayPos = (delayPos + n) % latency;

    lv.set (settings());
    {
        juce::dsp::AudioBlock<float> blk (buffer.getArrayOfWritePointers(), (size_t) chs, (size_t) n);
        auto up = os.processSamplesUp (blk);
        float* p0 = up.getChannelPointer (0);
        float* p1 = chs > 1 ? up.getChannelPointer (1) : nullptr;
        double v[2];
        for (size_t i = 0; i < up.getNumSamples(); ++i)
        {
            v[0] = (double) p0[i]; v[1] = p1 != nullptr ? (double) p1[i] : v[0];
            lv.process (v);
            p0[i] = (float) v[0]; if (p1 != nullptr) p1[i] = (float) v[1];
        }
        os.processSamplesDown (blk);
    }
    mixSm.setTargetValue (apvts.getRawParameterValue ("mix")->load() * 0.01f);
    onSm.setTargetValue (apvts.getRawParameterValue ("power")->load() > 0.5f ? 1.0f : 0.0f);
    for (int i = 0; i < n; ++i)
    {
        const float mix = mixSm.getNextValue(), on = onSm.getNextValue();
        double sq = 0;
        for (int c = 0; c < chs; ++c)
        {
            auto* d = buffer.getWritePointer (c);
            const float dr = dry.getSample (c, i);
            d[i] = dr * (1.0f - on) + on * (dr * (1.0f - mix) + d[i] * mix);
            sq += (double) d[i] * d[i];
        }
        ms += (sq / chs - ms) * msA;
    }
    grDb.store ((float) lv.grDb());
    outRms.store ((float) std::sqrt (ms));
}

int TopPulsarProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopPulsarProcessor::getProgramName (int i) { return juce::isPositiveAndBelow (i, getNumPrograms()) ? presets()[(size_t) i].name : ""; }
void TopPulsarProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    currentProgram = i;
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (r->getParameterID() != "power" && r->getParameterID() != "meter") r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& [id, v] : presets()[(size_t) i].v)
        if (auto* r = apvts.getParameter (id)) r->setValueNotifyingHost (r->convertTo0to1 (v));
}
void TopPulsarProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState(); st.setProperty ("program", currentProgram, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopPulsarProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (t.isValid() && t.hasType (apvts.state.getType()))
        {
            currentProgram = (int) t.getProperty ("program", 0);
            apvts.replaceState (t);
        }
    }
}
juce::AudioProcessorEditor* TopPulsarProcessor::createEditor() { return new TopPulsarEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopPulsarProcessor(); }
