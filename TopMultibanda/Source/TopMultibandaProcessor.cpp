#include "TopMultibandaProcessor.h"
#include "TopMultibandaEditor.h"

namespace
{
    // valores por banda: g=ganancia t=umbral r=relacion k=rodilla b=mordida a=ataque l=soltado s=soltado2 c=circuito (0 T1, 1 T2, 2 AUTO)
    struct B { float g, t, r, k, b, a, l, s, c; };
    struct Preset { const char* name; int bands; float x1, x2, x3; std::array<B, 4> band; std::vector<std::pair<const char*, float>> extra; };
    const B flat { 0, -18, 2, -5, 1, 10, 150, 800, 0 };
    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> p {
            { "Inicio", 4, 100, 1000, 8000, { flat, flat, flat, flat }, {} },
            { "Master suave", 4, 90, 900, 7000, { B { 0, -20, 1.8f, -6, 8, 30, 220, 900, 1 }, B { 0, -18, 1.6f, -8, 5, 25, 200, 900, 1 }, B { 0, -18, 1.6f, -8, 5, 15, 180, 800, 1 }, B { 0.5f, -20, 1.8f, -6, 8, 8, 150, 700, 1 } }, { { "lookahead", 2 }, { "ceiling", -0.3f } } },
            { "Master pop brillante", 4, 110, 1200, 9000, { B { 0, -20, 2.2f, -4, 10, 25, 200, 900, 1 }, B { 0, -18, 1.8f, -6, 6, 20, 180, 800, 1 }, B { 1, -20, 2.0f, -4, 8, 10, 150, 700, 1 }, B { 2, -22, 2.0f, -4, 12, 5, 120, 600, 1 } }, { { "lookahead", 2 }, { "output", 1 } } },
            { "Master urbano (bajo parejo)", 4, 80, 700, 6500, { B { 0, -24, 4, 2, 12, 20, 120, 600, 1 }, B { 0, -20, 2.5f, -3, 8, 15, 150, 700, 1 }, B { 0.5f, -18, 2, -5, 6, 10, 150, 700, 1 }, B { 1, -20, 2, -4, 10, 5, 120, 600, 1 } }, { { "lookahead", 2 } } },
            { "Voz principal", 4, 180, 1200, 6500, { B { -1, -26, 3, -4, 1, 10, 120, 500, 0 }, B { 0, -20, 2.5f, -4, 6, 8, 150, 600, 1 }, B { 1, -18, 2.5f, -4, 4, 5, 120, 500, 0 }, B { 0, -32, 5, 0, 1, 1, 60, 300, 0 } }, {} },
            { "Voz rap al frente", 4, 160, 1500, 7000, { B { -1, -24, 4, 2, 6, 5, 100, 400, 0 }, B { 1, -22, 3.5f, 2, 10, 4, 100, 400, 0 }, B { 2, -20, 3, 0, 8, 3, 90, 400, 0 }, B { 0, -30, 5, 0, 1, 1, 50, 300, 0 } }, {} },
            { "De-esser multibanda", 4, 100, 1000, 5500, { B { 0, 0, 1, 0, 1, 10, 150, 800, 0 }, B { 0, 0, 1, 0, 1, 10, 150, 800, 0 }, B { 0, 0, 1, 0, 1, 10, 150, 800, 0 }, B { 0, -34, 6, -2, 1, 0.5f, 60, 300, 0 } }, {} },
            { "Bus de bateria con golpe", 3, 120, 2500, 8000, { B { 1, -22, 4, 5, 25, 25, 120, 500, 1 }, B { 0, -20, 3, 5, 20, 15, 100, 500, 1 }, B { 1, -22, 3, 3, 15, 8, 90, 400, 1 }, flat }, {} },
            { "Bajo / 808 parejo", 2, 120, 1000, 8000, { B { 0, -24, 5, 3, 6, 20, 150, 600, 2 }, B { 0, -20, 2, -4, 1, 10, 150, 600, 0 }, flat, flat }, {} },
            { "Guitarra acustica", 3, 200, 2500, 8000, { B { -1, -24, 3, -4, 6, 15, 150, 600, 1 }, B { 0, -20, 2, -6, 6, 10, 150, 600, 1 }, B { 1, -22, 2.5f, -4, 10, 5, 120, 500, 1 }, flat }, {} },
            { "Piano", 3, 250, 2500, 8000, { B { 0, -22, 2.5f, -6, 8, 20, 200, 800, 1 }, B { 0, -20, 2, -8, 6, 15, 200, 800, 1 }, B { 0.5f, -22, 2, -6, 8, 10, 150, 700, 1 }, flat }, {} },
            { "Locucion / podcast", 4, 120, 900, 6000, { B { -2, -26, 3, -4, 1, 10, 150, 600, 2 }, B { 0, -22, 3, -4, 1, 8, 150, 600, 2 }, B { 1, -22, 3, -4, 1, 6, 150, 600, 2 }, B { 0, -30, 4, 0, 1, 1, 60, 300, 0 } }, {} },
            { "Solo controlar graves", 2, 160, 1000, 8000, { B { 0, -22, 4, -2, 8, 20, 150, 700, 1 }, B { 0, 0, 1, 0, 1, 10, 150, 800, 0 }, flat, flat }, {} },
            { "Aire y brillo", 4, 100, 1000, 9000, { B { 0, 0, 1, 0, 1, 10, 150, 800, 0 }, B { 0, 0, 1, 0, 1, 10, 150, 800, 0 }, B { 0, 0, 1, 0, 1, 10, 150, 800, 0 }, B { 3, -26, 3, -4, 10, 3, 120, 500, 1 } }, {} },
            { "Aplastar en paralelo", 4, 100, 1000, 8000, { B { 4, -36, 8, 12, 1, 1, 60, 300, 0 }, B { 4, -34, 8, 12, 1, 1, 60, 300, 0 }, B { 4, -34, 8, 12, 1, 1, 60, 300, 0 }, B { 4, -36, 8, 12, 1, 1, 60, 300, 0 } }, { { "mix", 35 } } } };
        return p;
    }
    juce::String dbText (float v) { return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB"; }
    juce::String msText (float v) { return v < 1.0f ? juce::String (v, 2) + " ms" : v < 1000.0f ? juce::String (v, v < 10.0f ? 1 : 0) + " ms" : juce::String (v / 1000.0f, 2) + " s"; }
    juce::String hzText (float v) { return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz" : juce::String (v / 1000.0f, 2) + " kHz"; }
    juce::NormalisableRange<float> skewed (float lo, float hi, float centre) { juce::NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; }
}

juce::AudioProcessorValueTreeState::ParameterLayout TopMultibandaProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&ps] (const String& id, const String& name, NormalisableRange<float> r, float d, std::function<String (float, int)> txt)
    { ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, d, AudioParameterFloatAttributes().withStringFromValueFunction (txt))); };
    auto C = [&ps] (const String& id, const String& name, StringArray items, int d) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, d)); };
    auto Bo = [&ps] (const String& id, const String& name, bool d) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, d)); };
    C ("bands", "Bandas", { "2", "3", "4" }, 2);
    F ("x1", "Cruce 1", skewed (20.0f, 1000.0f, 150.0f), 100.0f, [] (float v, int) { return hzText (v); });
    F ("x2", "Cruce 2", skewed (150.0f, 8000.0f, 1000.0f), 1000.0f, [] (float v, int) { return hzText (v); });
    F ("x3", "Cruce 3", skewed (1000.0f, 18000.0f, 6000.0f), 8000.0f, [] (float v, int) { return hzText (v); });
    F ("input", "Entrada", { -24.0f, 24.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    F ("output", "Salida", { -24.0f, 24.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    F ("mix", "Mezcla", { 0.0f, 100.0f, 0.1f }, 100.0f, [] (float v, int) { return String (v, 0) + " %"; });
    F ("lookahead", "Anticipo", { 0.0f, 5.0f, 0.01f }, 1.0f, [] (float v, int) { return String (v, 2) + " ms"; });
    F ("ceiling", "Techo", { -12.0f, 0.0f, 0.1f }, -0.3f, [] (float v, int) { return String (v, 1) + " dBFS"; });
    Bo ("limiter", "Limitador", true);
    C ("stereo", "Estereo", { "ENLAZADO", "SEPARADO", "MEDIO-LADOS" }, 0);
    Bo ("delta", "Delta", false);
    for (int k = 0; k < tmb::maxBands; ++k)
    {
        const String n = " " + String (k + 1);
        F (bid ("g", k), "Ganancia" + n, { -24.0f, 24.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
        F (bid ("t", k), "Umbral" + n, { -45.0f, 0.0f, 0.1f }, -18.0f, [] (float v, int) { return String (v, 1) + " dB"; });
        F (bid ("r", k), String::fromUTF8 ("Relación") + n, skewed (1.0f, 10.0f, 3.0f), 2.0f, [] (float v, int) { return String (v, 1) + ":1"; });
        F (bid ("k", k), "Rodilla" + n, { -10.0f, 15.0f, 0.1f }, -5.0f, [] (float v, int)
           { return String (v, 1) + (v < -0.05f ? " (suave)" : v < 0.05f ? " (dura)" : v <= 10.0f ? " (sube)" : " (cola)"); });
        F (bid ("b", k), "Mordida" + n, { 1.0f, 50.0f, 0.1f }, 1.0f, [] (float v, int) { return String (v, 1); });
        F (bid ("a", k), "Ataque" + n, skewed (0.03f, 250.0f, 10.0f), 10.0f, [] (float v, int) { return msText (v); });
        F (bid ("l", k), "Soltado" + n, skewed (5.0f, 2500.0f, 200.0f), 150.0f, [] (float v, int) { return msText (v); });
        F (bid ("s", k), "Soltado 2" + n, skewed (5.0f, 5000.0f, 600.0f), 800.0f, [] (float v, int) { return msText (v); });
        C (bid ("c", k), "Circuito" + n, { "TIPO 1", "TIPO 2", "AUTO" }, 0);
        Bo (bid ("in", k), "Banda encendida" + n, true);
        Bo (bid ("so", k), "Solo" + n, false);
        Bo (bid ("mu", k), "Silencio" + n, false);
    }
    return { ps.begin(), ps.end() };
}

TopMultibandaProcessor::TopMultibandaProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopMultibanda", createLayout())
{
    using OS = juce::dsp::Oversampling<float>;
    os.clearOversamplingStages();
    os.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.06f, -100.0f, 0.06f, -100.0f);
    os.setUsingIntegerLatency (true);
}

bool TopMultibandaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

tmb::Settings TopMultibandaProcessor::settings() const
{
    auto f = [this] (const juce::String& id) { return (double) apvts.getRawParameterValue (id)->load(); };
    tmb::Settings s;
    s.bands = 2 + juce::jlimit (0, 2, (int) std::lround (f ("bands")));
    s.x[0] = f ("x1"); s.x[1] = f ("x2"); s.x[2] = f ("x3");
    s.inputDb = f ("input"); s.outputDb = f ("output"); s.mix = f ("mix") * 0.01;
    s.lookaheadMs = f ("lookahead"); s.ceilingDb = f ("ceiling"); s.limiter = f ("limiter") > 0.5;
    s.stereo = juce::jlimit (0, 2, (int) std::lround (f ("stereo"))); s.delta = f ("delta") > 0.5;
    for (int k = 0; k < tmb::maxBands; ++k)
    {
        auto& b = s.band[(size_t) k];
        b.gainDb = f (bid ("g", k)); b.thrDb = f (bid ("t", k)); b.ratio = f (bid ("r", k)); b.knee = f (bid ("k", k)); b.bite = f (bid ("b", k));
        b.attackMs = f (bid ("a", k)); b.releaseMs = f (bid ("l", k)); b.release2Ms = f (bid ("s", k));
        b.tc = juce::jlimit (0, 2, (int) std::lround (f (bid ("c", k))));
        b.in = f (bid ("in", k)) > 0.5; b.solo = f (bid ("so", k)) > 0.5; b.mute = f (bid ("mu", k)) > 0.5;
    }
    return s;
}

void TopMultibandaProcessor::prepareToPlay (double sr, int block)
{
    if (! (sr > 1000.0)) sr = 44100.0;
    maxBlock = std::max (1, block);
    os.reset(); os.initProcessing ((size_t) maxBlock);
    eng.prepare (sr * (double) os.getOversamplingFactor(), std::min (2, std::max (1, getTotalNumInputChannels())));
    eng.set (settings());
    eng.reset();
    setLatencySamples ((int) std::round (os.getLatencyInSamples() + eng.latencySamples() / (double) os.getOversamplingFactor()));
    prepared = true;
}

void TopMultibandaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), chs = std::min ({ 2, getTotalNumInputChannels(), buffer.getNumChannels() });
    for (int c = chs; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (! prepared || n == 0 || chs == 0) return;
    if (n > maxBlock) { maxBlock = n; os.initProcessing ((size_t) n); }
    float inPk = 0;
    for (int c = 0; c < chs; ++c) inPk = std::max (inPk, buffer.getMagnitude (c, 0, n));
    eng.set (settings());
    std::array<float, tmb::maxBands> grMax {};
    float limMax = 0;
    bool bad = false;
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
            if (! std::isfinite (v[0]) || ! std::isfinite (v[1])) { v[0] = v[1] = 0.0; bad = true; }
            p0[i] = (float) v[0]; if (p1 != nullptr) p1[i] = (float) v[1];
            if ((i & 7) == 0)
            {
                for (int k = 0; k < tmb::maxBands; ++k) grMax[(size_t) k] = std::max (grMax[(size_t) k], (float) eng.bandGr (k));
                limMax = std::max (limMax, (float) eng.limiterGr());
            }
        }
        os.processSamplesDown (blk);
    }
    if (bad) eng.reset();
    {
        // el filtro de bajada del sobremuestreo puede pasarse un poco: el TECHO se vuelve a asegurar a la frecuencia
        // del programa (y sin limitador, el seguro de +12 dBFS)
        const bool lim = apvts.getRawParameterValue ("limiter")->load() > 0.5f;
        const float ceil = std::pow (10.0f, juce::jlimit (-12.0f, 0.0f, apvts.getRawParameterValue ("ceiling")->load()) / 20.0f);
        for (int c = 0; c < chs; ++c)
        {
            auto* d = buffer.getWritePointer (c);
            for (int i = 0; i < n; ++i)
            {
                if (lim) d[i] = juce::jlimit (-ceil, ceil, d[i]);
                else d[i] = juce::jlimit (-4.0f, 4.0f, d[i]);
            }
        }
    }
    float outPk = 0;
    for (int c = 0; c < chs; ++c) outPk = std::max (outPk, buffer.getMagnitude (c, 0, n));
    const float decay = std::exp (-(float) n / (0.25f * (float) getSampleRate() + 1.0f));
    for (int k = 0; k < tmb::maxBands; ++k) { lvHold[(size_t) k] = std::max ((float) eng.takeBandPeak (k), lvHold[(size_t) k] * decay); bandLv[(size_t) k].store (lvHold[(size_t) k]); }
    lHold = std::max (buffer.getMagnitude (0, 0, n), lHold * decay); outL.store (lHold);
    rHold = std::max (buffer.getMagnitude (chs > 1 ? 1 : 0, 0, n), rHold * decay); outR.store (rHold);
    for (int k = 0; k < tmb::maxBands; ++k) { grHold[(size_t) k] = std::max (grMax[(size_t) k], grHold[(size_t) k] * decay); bandGr[(size_t) k].store (grHold[(size_t) k]); }
    limHold = std::max (limMax, limHold * decay); limGr.store (limHold);
    inHold = std::max (inPk, inHold * decay); inPeak.store (inHold);
    outHold = std::max (outPk, outHold * decay); outPeak.store (outHold);
}

int TopMultibandaProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopMultibandaProcessor::getProgramName (int i) { return juce::isPositiveAndBelow (i, getNumPrograms()) ? juce::String::fromUTF8 (presets()[(size_t) i].name) : juce::String(); }
void TopMultibandaProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    currentProgram = i;
    auto set = [this] (const juce::String& id, float v) { if (auto* r = apvts.getParameter (id)) r->setValueNotifyingHost (r->convertTo0to1 (v)); };
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm)) r->setValueNotifyingHost (r->getDefaultValue());
    const auto& p = presets()[(size_t) i];
    set ("bands", (float) (p.bands - 2)); set ("x1", p.x1); set ("x2", p.x2); set ("x3", p.x3);
    for (int k = 0; k < tmb::maxBands; ++k)
    {
        const auto& b = p.band[(size_t) k];
        set (bid ("g", k), b.g); set (bid ("t", k), b.t); set (bid ("r", k), b.r); set (bid ("k", k), b.k); set (bid ("b", k), b.b);
        set (bid ("a", k), b.a); set (bid ("l", k), b.l); set (bid ("s", k), b.s); set (bid ("c", k), b.c);
    }
    for (auto& [id, v] : p.extra) set (id, v);
}
void TopMultibandaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("program", currentProgram, nullptr);
    st.setProperty ("selected", selectedBand.load(), nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopMultibandaProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (t.isValid() && t.hasType (apvts.state.getType()))
        {
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) t.getProperty ("program", 0));
            selectedBand.store (juce::jlimit (0, tmb::maxBands - 1, (int) t.getProperty ("selected", 0)));
            apvts.replaceState (t);
        }
    }
}
juce::AudioProcessorEditor* TopMultibandaProcessor::createEditor() { return new TopMultibandaEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopMultibandaProcessor(); }
