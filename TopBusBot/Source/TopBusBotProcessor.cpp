#include "TopBusBotProcessor.h"
#include "TopBusBotEditor.h"

namespace
{
    // relacion 0..5 = 1.5 2 3 4 5 10 / ataque 0..5 = 0.1 0.3 1 3 10 30 ms / soltado 0..6 = 0.1 0.2 0.4 0.8 1.6 s AUTO AUTO2
    // hpf 0..5 = OFF 30 60 105 125 185 Hz / vca 0 = MODERNA, 1 = VINTAGE
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> p {
            { "Inicio", {} },
            { "Pegamento clasico (4:1)", { { "threshold", -4 }, { "ratio", 3 }, { "attack", 5 }, { "release", 5 }, { "makeup", 2 } } },
            { "Master suave (2:1)", { { "threshold", -2 }, { "ratio", 1 }, { "attack", 5 }, { "release", 5 }, { "hpf", 2 }, { "makeup", 1 } } },
            { "Master transparente (1.5:1)", { { "threshold", -6 }, { "ratio", 0 }, { "attack", 5 }, { "release", 5 }, { "hpf", 1 }, { "makeup", 1.5f } } },
            { "Mezcla pop brillante", { { "threshold", -6 }, { "ratio", 3 }, { "attack", 4 }, { "release", 5 }, { "hpf", 2 }, { "makeup", 3 } } },
            { "Rap / reggaeton (bombo manda)", { { "threshold", -6 }, { "ratio", 3 }, { "attack", 5 }, { "release", 1 }, { "hpf", 3 }, { "makeup", 3 } } },
            { "Bus de bateria con golpe", { { "threshold", -10 }, { "ratio", 3 }, { "attack", 5 }, { "release", 0 }, { "makeup", 4 } } },
            { "Bateria aplastada (paralelo)", { { "threshold", -20 }, { "ratio", 5 }, { "attack", 0 }, { "release", 0 }, { "mix", 40 }, { "makeup", 6 } } },
            { "Bus de voces", { { "threshold", -6 }, { "ratio", 1 }, { "attack", 3 }, { "release", 5 }, { "hpf", 4 }, { "makeup", 2 } } },
            { "Bus de guitarras", { { "threshold", -6 }, { "ratio", 3 }, { "attack", 4 }, { "release", 2 }, { "hpf", 3 }, { "makeup", 2.5f } } },
            { "Bus de sintes", { { "threshold", -5 }, { "ratio", 2 }, { "attack", 4 }, { "release", 5 }, { "makeup", 2 } } },
            { "Bombeo EDM", { { "threshold", -16 }, { "ratio", 5 }, { "attack", 2 }, { "release", 6 }, { "makeup", 5 } } },
            { "Vintage caliente", { { "threshold", -8 }, { "ratio", 3 }, { "attack", 5 }, { "release", 5 }, { "vca", 1 }, { "makeup", 3 } } },
            { "Acustico / jazz", { { "threshold", -4 }, { "ratio", 0 }, { "attack", 5 }, { "release", 4 }, { "makeup", 1 } } },
            { "Limitador de picos", { { "threshold", 6 }, { "ratio", 5 }, { "attack", 0 }, { "release", 0 } } } };
        return p;
    }
    juce::String dbText (float v) { return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB"; }
}

juce::AudioProcessorValueTreeState::ParameterLayout TopBusBotProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&ps] (const char* id, const char* name, NormalisableRange<float> r, float d, std::function<String (float, int)> txt)
    { ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), r, d, AudioParameterFloatAttributes().withStringFromValueFunction (txt))); };
    auto C = [&ps] (const char* id, const char* name, StringArray items, int d) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, String::fromUTF8 (name), items, d)); };
    F ("threshold", "Umbral", { -20.0f, 20.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v) + "  (" + String (tbb::thresholdDbfs (v), 1) + " dBFS)"; });
    F ("makeup", "Ganancia", { -5.0f, 15.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    StringArray rn; for (auto& r : ratioNames()) rn.add (r + ":1");
    C ("ratio", "Relacion", rn, 3);
    C ("attack", "Ataque", attackNames(), 4);
    C ("release", "Soltado", releaseNames(), tbb::relAuto);
    C ("hpf", "Filtro del detector", hpfNames(), 0);
    C ("vca", "VCA", { "MODERNA", "VINTAGE" }, 0);
    F ("mix", "Mezcla", { 0.0f, 100.0f, 0.1f }, 100.0f, [] (float v, int) { return String (v, 0) + " %"; });
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "in", 1 }, "Encendido", true));
    return { ps.begin(), ps.end() };
}

TopBusBotProcessor::TopBusBotProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopBusBot", createLayout())
{
    using OS = juce::dsp::Oversampling<float>;
    os.clearOversamplingStages();
    os.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.06f, -100.0f, 0.06f, -100.0f);
    os.setUsingIntegerLatency (true);
}

bool TopBusBotProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

tbb::Settings TopBusBotProcessor::settings() const
{
    auto f = [this] (const char* id) { return (double) apvts.getRawParameterValue (id)->load(); };
    auto i = [&f] (const char* id, int hi) { return juce::jlimit (0, hi, (int) std::lround (f (id))); };
    tbb::Settings s;
    s.threshold = f ("threshold"); s.makeupDb = f ("makeup");
    s.ratio = i ("ratio", tbb::numRatios - 1); s.attack = i ("attack", tbb::numAttacks - 1); s.release = i ("release", tbb::numReleases - 1);
    s.hpf = i ("hpf", tbb::numHpf - 1); s.vintage = f ("vca") > 0.5;
    return s;
}

void TopBusBotProcessor::prepareToPlay (double sr, int block)
{
    if (! (sr > 1000.0)) sr = 44100.0;
    maxBlock = std::max (1, block);
    os.reset(); os.initProcessing ((size_t) maxBlock);
    latency = (int) std::round (os.getLatencyInSamples()); setLatencySamples (latency);
    eng.prepare (sr * (double) os.getOversamplingFactor(), std::min (2, std::max (1, getTotalNumInputChannels())));
    eng.set (settings(), true);
    eng.reset();
    dry.setSize (2, maxBlock);
    for (auto& d : delay) d.assign ((size_t) std::max (1, latency), 0.0f);
    delayPos = 0;
    mixSm.reset (sr, 0.05); inSm.reset (sr, 0.03);
    mixSm.setCurrentAndTargetValue (apvts.getRawParameterValue ("mix")->load() * 0.01f);
    inSm.setCurrentAndTargetValue (isIn() ? 1.0f : 0.0f);
    prepared = true;
}

void TopBusBotProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), chs = std::min ({ 2, getTotalNumInputChannels(), buffer.getNumChannels() });
    for (int c = chs; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (! prepared || n == 0 || chs == 0) return;
    if (n > maxBlock)
    {
        // el programa mando un bloque mas grande del que anuncio: se agranda sin cambiar la latencia
        maxBlock = n; os.initProcessing ((size_t) n); dry.setSize (2, n, false, false, true);
    }
    // copia seca alineada con la latencia del sobremuestreo (MEZCLA y APAGADO sin desfase)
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

    eng.set (settings());
    float grMax = 0;
    {
        juce::dsp::AudioBlock<float> blk (buffer.getArrayOfWritePointers(), (size_t) chs, (size_t) n);
        auto up = os.processSamplesUp (blk);
        float* p0 = up.getChannelPointer (0);
        float* p1 = chs > 1 ? up.getChannelPointer (1) : nullptr;
        double v[2];
        for (size_t i = 0; i < up.getNumSamples(); ++i)
        {
            v[0] = (double) p0[i]; v[1] = p1 != nullptr ? (double) p1[i] : 0.0;
            eng.process (v);
            p0[i] = (float) v[0]; if (p1 != nullptr) p1[i] = (float) v[1];
            grMax = std::max (grMax, (float) eng.grDb());
        }
        os.processSamplesDown (blk);
    }
    mixSm.setTargetValue (apvts.getRawParameterValue ("mix")->load() * 0.01f);
    inSm.setTargetValue (isIn() ? 1.0f : 0.0f);
    float peak = 0;
    bool bad = false;
    for (int i = 0; i < n; ++i)
    {
        const float mix = mixSm.getNextValue() * inSm.getNextValue();
        for (int c = 0; c < chs; ++c)
        {
            auto* d = buffer.getWritePointer (c);
            const float dr = dry.getSample (c, i);
            float y = d[i];
            if (! std::isfinite (y)) { y = 0.0f; bad = true; }
            d[i] = dr * (1.0f - mix) + y * mix;
            peak = std::max (peak, std::abs (d[i]));
        }
    }
    if (bad || ! std::isfinite (grMax)) { eng.reset(); grMax = 0; }
    // el medidor sigue marcando aunque este apagado (como el equipo: el detector sigue trabajando)
    const float decay = std::exp (-(float) n / (0.25f * (float) getSampleRate() + 1.0f));
    grHold = std::max (grMax, grHold * decay);
    peakHold = std::max (peak, peakHold * decay);
    grDb.store (grHold); outPeak.store (peakHold);
}

int TopBusBotProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopBusBotProcessor::getProgramName (int i) { return juce::isPositiveAndBelow (i, getNumPrograms()) ? juce::String::fromUTF8 (presets()[(size_t) i].name) : juce::String(); }
void TopBusBotProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    currentProgram = i;
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (r->getParameterID() != "in") r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& [id, v] : presets()[(size_t) i].v)
        if (auto* r = apvts.getParameter (id)) r->setValueNotifyingHost (r->convertTo0to1 (v));
}
void TopBusBotProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("program", currentProgram, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopBusBotProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (t.isValid() && t.hasType (apvts.state.getType()))
        {
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) t.getProperty ("program", 0));
            apvts.replaceState (t);
        }
    }
}
juce::AudioProcessorEditor* TopBusBotProcessor::createEditor() { return new TopBusBotEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopBusBotProcessor(); }
