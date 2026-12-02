#include "TopFuriaProcessor.h"
#include "TopFuriaEditor.h"

namespace
{
    // relacion: 0 = 1:1, 1 = 2:1, 2 = 3:1, 3 = 4:1, 4 = 6:1, 5 = 10:1 OPTO, 6 = 20:1, 7 = TOTAL
    // color: 0 = LIMPIO, 1 = 2do armonico (valvula), 2 = 3er armonico (cinta)
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> p {
            { "Inicio", {} },
            { "Voz al frente (6:1)", { { "input", 5.5f }, { "attack", 5.0f }, { "release", 4.0f }, { "ratio", 4 }, { "det_hp", 1 }, { "audio_hp", 1 }, { "output", 6.0f } } },
            { "Voz opto clasica (10:1)", { { "input", 5.5f }, { "attack", 10.0f }, { "release", 0.0f }, { "ratio", 5 }, { "det_hp", 1 }, { "output", 6.5f } } },
            { "Voz grabando (2:1 suave)", { { "input", 6.0f }, { "attack", 6.0f }, { "release", 2.0f }, { "ratio", 1 }, { "output", 5.8f } } },
            { "Voz rap / reggaeton (dura)", { { "input", 6.5f }, { "attack", 2.0f }, { "release", 4.0f }, { "ratio", 4 }, { "color", 1 }, { "det_hp", 1 }, { "output", 6.5f } } },
            { "Voz brillante sin sibilancia", { { "input", 5.5f }, { "attack", 3.0f }, { "release", 3.0f }, { "ratio", 2 }, { "det_band", 1 }, { "output", 5.8f } } },
            { "Bombo y caja con golpe", { { "input", 6.0f }, { "attack", 4.0f }, { "release", 0.0f }, { "ratio", 3 }, { "det_hp", 1 }, { "color", 2 }, { "output", 6.0f } } },
            { "Room de bateria TOTAL", { { "input", 6.5f }, { "attack", 4.0f }, { "release", 2.0f }, { "ratio", 7 }, { "output", 6.5f } } },
            { "Bateria en paralelo", { { "input", 7.0f }, { "attack", 3.0f }, { "release", 6.5f }, { "ratio", 7 }, { "color", 2 }, { "mix", 40.0f }, { "output", 6.0f } } },
            { "Bajo / 808 parejo", { { "input", 5.5f }, { "attack", 6.0f }, { "release", 3.0f }, { "ratio", 3 }, { "det_hp", 1 }, { "color", 1 }, { "output", 5.8f } } },
            { "Guitarra electrica", { { "input", 6.5f }, { "attack", 5.0f }, { "release", 3.0f }, { "ratio", 4 }, { "color", 2 }, { "output", 5.5f } } },
            { "Guitarra acustica", { { "input", 5.5f }, { "attack", 7.0f }, { "release", 1.0f }, { "ratio", 1 }, { "audio_hp", 1 }, { "output", 5.6f } } },
            { "Bus de mezcla (pegamento)", { { "input", 5.0f }, { "attack", 8.0f }, { "release", 5.0f }, { "ratio", 1 }, { "det_hp", 1 }, { "link", 1 }, { "output", 5.3f } } },
            { "Solo calor de valvula (1:1)", { { "input", 6.5f }, { "ratio", 0 }, { "color", 1 }, { "output", 3.5f } } },
            { "Solo cinta (1:1)", { { "input", 7.0f }, { "ratio", 0 }, { "color", 2 }, { "output", 3.0f } } },
            { "Bateria BRUTO", { { "input", 6.5f }, { "attack", 6.0f }, { "release", 2.0f }, { "ratio", 6 }, { "bruto", 1 }, { "mix", 55.0f }, { "output", 5.5f } } },
            { "Voz BRUTO (agresiva)", { { "input", 5.5f }, { "attack", 7.0f }, { "release", 3.5f }, { "ratio", 4 }, { "bruto", 1 }, { "det_hp", 1 }, { "output", 5.5f } } } };
        return p;
    }
    juce::String knobText (float v) { return juce::String (v, 1) + "  (" + (tfu::knobToDb (v) >= 0 ? "+" : "") + juce::String (tfu::knobToDb (v), 1) + " dB)"; }
    juce::String timeText (double t) { return t >= 1.0 ? juce::String (t, 2) + " s" : t >= 0.001 ? juce::String (t * 1000.0, t < 0.01 ? 1 : 0) + " ms" : juce::String (juce::roundToInt (t * 1.0e6)) + " us"; }
}

juce::StringArray TopFuriaProcessor::ratioNames() { return { "1:1", "2:1", "3:1", "4:1", "6:1", "10:1 OPTO", "20:1", "TOTAL" }; }

juce::AudioProcessorValueTreeState::ParameterLayout TopFuriaProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&ps] (const char* id, const char* name, NormalisableRange<float> r, float d, std::function<String (float, int)> txt)
    { ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, d, AudioParameterFloatAttributes().withStringFromValueFunction (txt))); };
    auto C = [&ps] (const char* id, const char* name, StringArray items, int d) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, d)); };
    auto B = [&ps] (const char* id, const char* name, bool d) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, d)); };
    F ("input", "Entrada", { 0.0f, 10.5f, 0.01f }, 5.0f, [] (float v, int) { return knobText (v); });
    F ("attack", "Ataque", { 0.0f, 10.5f, 0.01f }, 5.0f, [] (float v, int) { return String (v, 1) + "  (" + timeText (tfu::attackSec (v, tfu::r6)) + ")"; });
    F ("release", "Soltado", { 0.0f, 10.5f, 0.01f }, 5.0f, [] (float v, int) { return String (v, 1) + "  (" + timeText (tfu::releaseSec (v)) + ")"; });
    F ("output", "Salida", { 0.0f, 10.5f, 0.01f }, 5.0f, [] (float v, int) { return knobText (v); });
    C ("ratio", "Relacion", ratioNames(), 4);
    B ("det_hp", "Detector HP", false);
    B ("det_band", "Detector Banda 6k", false);
    B ("link", "Link estereo", true);
    B ("audio_hp", "Audio HP", false);
    C ("color", "Color", { "LIMPIO", "VALVULA (2do)", "CINTA (3ro)" }, 0);
    B ("bruto", "Modo BRUTO", false);
    F ("mix", "Mezcla", { 0.0f, 100.0f, 0.1f }, 100.0f, [] (float v, int) { return String (v, 0) + " %"; });
    B ("power", "Encendido", true);
    return { ps.begin(), ps.end() };
}

TopFuriaProcessor::TopFuriaProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopFuria", createLayout())
{
    using OS = juce::dsp::Oversampling<float>;
    os.clearOversamplingStages();
    os.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.06f, -100.0f, 0.06f, -100.0f);
    os.setUsingIntegerLatency (true);
}

bool TopFuriaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

tfu::Settings TopFuriaProcessor::settings() const
{
    auto f = [this] (const char* id) { return (double) apvts.getRawParameterValue (id)->load(); };
    tfu::Settings s;
    s.input = f ("input"); s.attack = f ("attack"); s.release = f ("release"); s.output = f ("output");
    s.ratio = juce::jlimit (0, (int) tfu::numRatios - 1, (int) std::lround (f ("ratio")));
    s.color = juce::jlimit (0, 2, (int) std::lround (f ("color")));
    s.detHp = f ("det_hp") > 0.5; s.detBand = f ("det_band") > 0.5; s.link = f ("link") > 0.5;
    s.audioHp = f ("audio_hp") > 0.5; s.bruto = f ("bruto") > 0.5;
    return s;
}

void TopFuriaProcessor::prepareToPlay (double sr, int block)
{
    if (! (sr > 1000.0)) sr = 44100.0;
    maxBlock = std::max (1, block);
    os.reset(); os.initProcessing ((size_t) maxBlock);
    latency = (int) std::round (os.getLatencyInSamples()); setLatencySamples (latency);
    eng.prepare (sr * (double) os.getOversamplingFactor(), std::min (2, std::max (1, getTotalNumInputChannels())));
    eng.set (settings(), true);
    dry.setSize (2, maxBlock);
    for (auto& d : delay) d.assign ((size_t) std::max (1, latency), 0.0f);
    delayPos = 0;
    mixSm.reset (sr, 0.05); onSm.reset (sr, 0.03);
    mixSm.setCurrentAndTargetValue (apvts.getRawParameterValue ("mix")->load() * 0.01f);
    onSm.setCurrentAndTargetValue (powered() ? 1.0f : 0.0f);
    prepared = true;
}

void TopFuriaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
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
    onSm.setTargetValue (powered() ? 1.0f : 0.0f);
    float peak = 0;
    for (int i = 0; i < n; ++i)
    {
        const float mix = mixSm.getNextValue(), on = onSm.getNextValue();
        for (int c = 0; c < chs; ++c)
        {
            auto* d = buffer.getWritePointer (c);
            const float dr = dry.getSample (c, i);
            float y = d[i];
            if (! std::isfinite (y)) y = 0.0f;
            d[i] = dr * (1.0f - on) + on * (dr * (1.0f - mix) + y * mix);
            peak = std::max (peak, std::abs (d[i]));
        }
    }
    if (! std::isfinite (grMax)) { eng.reset(); grMax = 0; }
    // el medidor sigue funcionando aunque este apagado (como el equipo)
    const float decay = std::exp (-(float) n / (0.25f * (float) getSampleRate() + 1.0f));
    grHold = std::max (grMax, grHold * decay);
    distHold = std::max ((float) eng.distRatio() * 100.0f, distHold * decay);
    peakHold = std::max (peak, peakHold * decay);
    grDb.store (grMax); distPct.store (distHold); outPeak.store (peakHold);
}

int TopFuriaProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopFuriaProcessor::getProgramName (int i) { return juce::isPositiveAndBelow (i, getNumPrograms()) ? juce::String (presets()[(size_t) i].name) : juce::String(); }
void TopFuriaProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    currentProgram = i;
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (r->getParameterID() != "power") r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& [id, v] : presets()[(size_t) i].v)
        if (auto* r = apvts.getParameter (id)) r->setValueNotifyingHost (r->convertTo0to1 (v));
}
void TopFuriaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState(); st.setProperty ("program", currentProgram, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopFuriaProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (t.isValid() && t.hasType (apvts.state.getType())) { currentProgram = (int) t.getProperty ("program", 0); apvts.replaceState (t); }
    }
}
juce::AudioProcessorEditor* TopFuriaProcessor::createEditor() { return new TopFuriaEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopFuriaProcessor(); }
