#include "TopTallerProcessor.h"
#include "TopTallerEditor.h"

namespace
{
    // valvula 0 = 12AX7, 1 = ECC83, 2 = 5751 / trafo 0 = NIQUEL, 1 = ACERO, 2 = HIERRO
    // transistor 0 = SUAVE, 1 = CLASICO, 2 = DURO / resistencias 0 = METALICA, 1 = CARBON, 2 = CARBON COMPRIMIDO
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> p {
            { "Inicio", {} },
            { "Voz pop brillante", { { "drive", 4 }, { "focus", 2.5f }, { "focus_hz", 1 }, { "weight", -1.5f }, { "weight_hz", 1 }, { "threshold", -20 }, { "ratio", 4 }, { "attack", 6 }, { "release", 90 }, { "tube", 2 }, { "core", 0 } } },
            { "Voz rap con cuerpo", { { "drive", 6 }, { "bias", 3 }, { "weight", 2.0f }, { "weight_hz", 1 }, { "focus", 2.0f }, { "threshold", -22 }, { "ratio", 6 }, { "attack", 3 }, { "release", 70 }, { "fet", 2 } } },
            { "Voz R&B calida", { { "drive", 5 }, { "bias", -3 }, { "tube", 1 }, { "core", 2 }, { "weight", 1.5f }, { "weight_hz", 1 }, { "threshold", -18 }, { "ratio", 3 }, { "attack", 15 }, { "release", 220 }, { "fet", 0 }, { "res", 1 } } },
            { "Voz grabando (suave)", { { "drive", 3 }, { "threshold", -12 }, { "ratio", 2.5f }, { "attack", 20 }, { "release", 250 }, { "fet", 0 } } },
            { "Bombo gordo", { { "drive", 6 }, { "core", 2 }, { "weight", 3.0f }, { "threshold", -16 }, { "ratio", 4 }, { "attack", 30 }, { "release", 80 }, { "oplevel", 3 } } },
            { "Caja con mordida", { { "drive", 7 }, { "bias", 4 }, { "focus", 3.5f }, { "focus_hz", 1 }, { "threshold", -20 }, { "ratio", 8 }, { "attack", 8 }, { "release", 60 }, { "fet", 2 } } },
            { "Bateria aplastada (paralelo)", { { "drive", 7 }, { "threshold", -32 }, { "ratio", 50 }, { "attack", 0.1f }, { "release", 40 }, { "fet", 2 }, { "res", 2 }, { "mix", 35 } } },
            { "Bajo / 808 con peso", { { "drive", 5 }, { "core", 2 }, { "weight", 2.5f }, { "threshold", -18 }, { "ratio", 4 }, { "attack", 25 }, { "release", 150 }, { "res", 1 } } },
            { "Guitarra acustica", { { "drive", 3 }, { "tube", 2 }, { "core", 0 }, { "weight", -2.0f }, { "weight_hz", 1 }, { "focus", 1.5f }, { "focus_hz", 1 }, { "threshold", -18 }, { "ratio", 3 }, { "attack", 12 }, { "release", 160 }, { "fet", 0 } } },
            { "Guitarra electrica sucia", { { "drive", 8 }, { "bias", 5 }, { "tube", 0 }, { "core", 1 }, { "focus", 2.0f }, { "threshold", -20 }, { "ratio", 6 }, { "attack", 10 }, { "release", 120 } } },
            { "Piano", { { "drive", 3 }, { "tube", 2 }, { "core", 0 }, { "threshold", -16 }, { "ratio", 2.5f }, { "attack", 25 }, { "release", 300 }, { "fet", 0 } } },
            { "Bus de mezcla (calor)", { { "drive", 4 }, { "tube", 1 }, { "core", 1 }, { "threshold", -10 }, { "ratio", 2 }, { "attack", 30 }, { "release", 300 }, { "fet", 0 }, { "res", 1 } } },
            { "Solo valvula (sin compresor)", { { "drive", 6 }, { "comp", 0 } } },
            { "Solo trafo de hierro", { { "drive", 2 }, { "core", 2 }, { "oplevel", 9 }, { "comp", 0 } } },
            { "Lo-fi del taller", { { "drive", 9 }, { "bias", 8 }, { "tube", 1 }, { "core", 2 }, { "weight", -4.0f }, { "weight_hz", 1 }, { "focus", 5.0f }, { "threshold", -26 }, { "ratio", 20 }, { "attack", 2 }, { "release", 30 }, { "fet", 2 }, { "res", 2 }, { "oplevel", 6 } } },
            { "Master suave", { { "drive", 2 }, { "tube", 2 }, { "core", 0 }, { "threshold", -8 }, { "ratio", 2 }, { "attack", 30 }, { "release", 400 }, { "fet", 0 }, { "mix", 70 } } } };
        return p;
    }
    juce::String dbText (float v) { return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB"; }
    juce::String msText (float v) { return v < 1.0f ? juce::String (v, 2) + " ms" : v < 10.0f ? juce::String (v, 1) + " ms" : juce::String (juce::roundToInt (v)) + " ms"; }
    juce::NormalisableRange<float> skewed (float lo, float hi, float centre)
    {
        juce::NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout TopTallerProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&ps] (const char* id, const char* name, NormalisableRange<float> r, float d, std::function<String (float, int)> txt)
    { ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), r, d, AudioParameterFloatAttributes().withStringFromValueFunction (txt))); };
    auto C = [&ps] (const char* id, const char* name, StringArray items, int d) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, String::fromUTF8 (name), items, d)); };
    auto B = [&ps] (const char* id, const char* name, bool d) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, String::fromUTF8 (name), d)); };
    F ("input", "Entrada", { -12.0f, 12.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { "drive", 1 }, "Drive", 1, 10, 4,
                  AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return String (v) + "  (" + String (ttl::driveDb (v - 1), 0) + " dB en la grilla)"; })));
    F ("bias", "Bias", { -10.0f, 10.0f, 0.1f }, 0.0f, [] (float v, int)
       { return std::abs (v) < 0.05f ? String ("Centro") : (v < 0 ? String::fromUTF8 ("Frío ") : String ("Caliente ")) + String (std::abs (v), 1); });
    C ("tube", "Valvula", tubeNames(), 0);
    C ("core", "Transformador", coreNames(), 1);
    F ("weight", "Peso", { -9.0f, 9.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    C ("weight_hz", "Peso frecuencia", { "63 Hz", "171 Hz" }, 0);
    F ("focus", "Foco", { -9.0f, 9.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    C ("focus_hz", "Foco frecuencia", { "1.6 kHz", "2.4 kHz" }, 0);
    F ("oplevel", "Nivel de operacion", { -12.0f, 12.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    B ("comp", "Compresor", true);
    F ("threshold", "Umbral", { -40.0f, 0.0f, 0.1f }, -15.0f, [] (float v, int) { return String (v, 1) + " dB"; });
    F ("ratio", "Relacion", skewed (2.0f, 50.0f, 8.0f), 4.0f, [] (float v, int) { return String (v, v < 10.0f ? 1 : 0) + ":1"; });
    F ("attack", "Ataque", skewed (0.1f, 200.0f, 10.0f), 10.0f, [] (float v, int) { return msText (v); });
    F ("release", "Soltado", skewed (8.0f, 1200.0f, 150.0f), 120.0f, [] (float v, int) { return msText (v); });
    B ("auto", "Ganancia automatica", true);
    F ("makeup", "Ganancia", { -6.0f, 18.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    C ("fet", "Transistor", fetNames(), 1);
    C ("res", "Resistencias", resNames(), 0);
    F ("output", "Salida", { -18.0f, 12.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    F ("mix", "Mezcla", { 0.0f, 100.0f, 0.1f }, 100.0f, [] (float v, int) { return String (v, 0) + " %"; });
    return { ps.begin(), ps.end() };
}

TopTallerProcessor::TopTallerProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopTaller", createLayout())
{
    using OS = juce::dsp::Oversampling<float>;
    os.clearOversamplingStages();
    os.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.06f, -90.0f, 0.06f, -90.0f);
    os.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.10f, -80.0f, 0.10f, -80.0f);
    os.setUsingIntegerLatency (true);
}

bool TopTallerProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

ttl::Settings TopTallerProcessor::settings() const
{
    auto f = [this] (const char* id) { return (double) apvts.getRawParameterValue (id)->load(); };
    auto i = [&f] (const char* id, int hi) { return juce::jlimit (0, hi, (int) std::lround (f (id))); };
    ttl::Settings s;
    s.inputDb = f ("input"); s.outputDb = f ("output");
    s.drive = juce::jlimit (0, ttl::numDrive - 1, (int) std::lround (f ("drive")) - 1);
    s.bias = f ("bias") / 10.0;
    s.tube = i ("tube", 2); s.core = i ("core", 2);
    s.weightDb = f ("weight"); s.weightHi = f ("weight_hz") > 0.5;
    s.focusDb = f ("focus"); s.focusHi = f ("focus_hz") > 0.5;
    s.opLevelDb = f ("oplevel");
    s.comp = f ("comp") > 0.5; s.thrDb = f ("threshold"); s.ratio = f ("ratio"); s.attackMs = f ("attack"); s.releaseMs = f ("release");
    s.autoMk = f ("auto") > 0.5; s.makeupDb = f ("makeup");
    s.fet = i ("fet", 2); s.res = i ("res", 2);
    return s;
}

void TopTallerProcessor::prepareToPlay (double sr, int block)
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
    mixSm.reset (sr, 0.05);
    mixSm.setCurrentAndTargetValue (apvts.getRawParameterValue ("mix")->load() * 0.01f);
    prepared = true;
}

void TopTallerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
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
    // copia seca alineada con la latencia del sobremuestreo (MEZCLA sin desfase)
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

    const auto st = settings();
    eng.set (st);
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
    float peak = 0;
    bool bad = false;
    for (int i = 0; i < n; ++i)
    {
        const float mix = mixSm.getNextValue();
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
    const float sec = (float) n / (float) getSampleRate();
    const float decay = std::exp (-sec / 0.25f);
    grHold = std::max (grMax, grHold * decay);
    // brillo de la valvula: el filamento siempre prendido, mas fuerte con DRIVE y con el color que esta poniendo
    const float tgtGlow = 0.30f + 0.045f * (float) st.drive + juce::jmin (0.30f, 2.0f * (float) eng.colorRatio());
    glowSm += (tgtGlow - glowSm) * (1.0f - std::exp (-sec / 0.08f));
    peakHold = std::max (peak, peakHold * decay);
    grDb.store (grHold); glow.store (juce::jlimit (0.0f, 1.0f, glowSm)); outPeak.store (peakHold);
}

int TopTallerProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopTallerProcessor::getProgramName (int i) { return juce::isPositiveAndBelow (i, getNumPrograms()) ? juce::String::fromUTF8 (presets()[(size_t) i].name) : juce::String(); }
void TopTallerProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    currentProgram = i;
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& [id, v] : presets()[(size_t) i].v)
        if (auto* r = apvts.getParameter (id)) r->setValueNotifyingHost (r->convertTo0to1 (v));
}
void TopTallerProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("program", currentProgram, nullptr);
    st.setProperty ("inside", insideView.load(), nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopTallerProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (t.isValid() && t.hasType (apvts.state.getType()))
        {
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) t.getProperty ("program", 0));
            insideView.store ((bool) t.getProperty ("inside", false));
            apvts.replaceState (t);
        }
    }
}
juce::AudioProcessorEditor* TopTallerProcessor::createEditor() { return new TopTallerEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopTallerProcessor(); }
