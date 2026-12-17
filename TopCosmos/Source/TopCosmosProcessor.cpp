#include "TopCosmosProcessor.h"
#include "TopCosmosEditor.h"

namespace
{
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    const std::vector<Preset>& presets()
    {
        // cmode: 0 RUIDO, 1 SALA. speed: 0 lenta, 1 media, 2 rapida
        static const std::vector<Preset> p {
            { "Inicio", {} },
            { "Voz grabada en casa (ruido de PC y aire)", { { "reduce", 60.0f }, { "ambience", 25.0f }, { "target", -18.0f }, { "range", 9.0f }, { "breath", 6.0f }, { "deess", 4.0f }, { "plosive", 8.0f } } },
            { "Cuarto sin tratar (SALA)", { { "cmode", 1.0f }, { "reduce", 55.0f }, { "ambience", 20.0f }, { "range", 9.0f }, { "breath", 6.0f }, { "deess", 3.0f } } },
            { "Reggaetón / trap rápido", { { "reduce", 45.0f }, { "speed", 2.0f }, { "range", 8.0f }, { "target", -16.0f }, { "breath", 9.0f }, { "deess", 5.0f }, { "plosive", 8.0f } } },
            { "Balada / bachata suave", { { "reduce", 40.0f }, { "ambience", 40.0f }, { "speed", 0.0f }, { "range", 10.0f }, { "target", -19.0f }, { "breath", 4.0f }, { "deess", 3.0f } } },
            { "Coros y dobles", { { "reduce", 50.0f }, { "range", 6.0f }, { "strength", 80.0f }, { "target", -20.0f }, { "breath", 12.0f }, { "deess", 6.0f } } },
            { "Podcast / voz hablada", { { "reduce", 65.0f }, { "ambience", 15.0f }, { "range", 12.0f }, { "target", -18.0f }, { "breath", 8.0f }, { "deess", 4.0f }, { "plosive", 10.0f } } },
            { "Voz muy brillante (muchas s)", { { "reduce", 45.0f }, { "deess", 8.0f }, { "deessHz", 5500.0f }, { "breath", 6.0f } } },
            { "Limpieza fuerte (mucho ruido)", { { "reduce", 85.0f }, { "ambience", 10.0f } } },
            { "Solo nivelar", { { "clean_on", 0.0f } } },
            { "Solo limpiar", { { "level_on", 0.0f } } } };
        return p;
    }
    float dbToGain (double d) { return (float) std::pow (10.0, d / 20.0); }
    float toDb (double e) { return (float) (10.0 * std::log10 (e + 1e-12)); }
}

juce::AudioProcessorValueTreeState::ParameterLayout TopCosmosProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&ps] (const char* id, const char* name, NormalisableRange<float> r, float d, const char* unit)
    { ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), r, d, AudioParameterFloatAttributes().withLabel (unit))); };
    auto C = [&ps] (const char* id, const char* name, StringArray items, int d) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, String::fromUTF8 (name), items, d)); };
    auto B = [&ps] (const char* id, const char* name, bool d) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, String::fromUTF8 (name), d)); };
    B ("power", "Encendido", true);
    B ("clean_on", "Limpieza", true);
    F ("reduce", "Reducción", { 0.0f, 100.0f, 1.0f }, 50.0f, "%");
    F ("ambience", "Ambiente", { 0.0f, 100.0f, 1.0f }, 30.0f, "%");
    C ("cmode", "Modo limpieza", { "Ruido", "Sala" }, 0);
    B ("level_on", "Nivelador", true);
    F ("target", "Objetivo", { -30.0f, -8.0f, 0.1f }, -18.0f, "dB");
    F ("range", "Rango", { 0.0f, 18.0f, 0.1f }, 9.0f, "dB");
    F ("strength", "Fuerza", { 0.0f, 100.0f, 1.0f }, 100.0f, "%");
    C ("speed", "Velocidad", { "Lenta", "Media", String::fromUTF8 ("Rápida") }, 1);
    F ("sens", "Sensibilidad", { -75.0f, -30.0f, 0.5f }, -55.0f, "dB");
    F ("plosive", "Plosivas", { 0.0f, 18.0f, 0.1f }, 0.0f, "dB");
    F ("deess", "Sibilancia", { 0.0f, 12.0f, 0.1f }, 0.0f, "dB");
    F ("deessHz", "Frecuencia S", { 2000.0f, 12000.0f, 1.0f, 0.5f }, 6000.0f, "Hz");
    F ("breath", "Respiraciones", { 0.0f, 24.0f, 0.1f }, 0.0f, "dB");
    F ("out", "Salida", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB");
    return { ps.begin(), ps.end() };
}

TopCosmosProcessor::TopCosmosProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopCosmos", createLayout())
{
    // Calibracion de la LIMPIEZA con renders del procesador de referencia que eligio el usuario (REDUCCION 25/50/75/100 %,
    // AMBIENTE 0/50/100 %, RUIDO y SALA, sobre ruido rosa a -70/-60/-50/-40, voz con ventilador, voz en sala, nota larga,
    // rafagas y la voz grabada del usuario). Error medio por tercio de octava: 7.1 dB con el ajuste anterior, 2.65 dB con este.
    auto& t = cleaner.tune;
    t.ceiling1k = -79.58f;  t.slopeLow = 5.01f;   t.slopeHigh = 2.17f;
    t.highCorner = 965.0f;  t.highOrder = 3.75f;  t.lowCorner = 53.1f;  t.roomLowCorner = 47.9f;
    t.depthNoise = 40.5f;   t.expNoise = 1.53f;   t.depthRoom = 44.6f;  t.expRoom = 0.772f;
    t.kneeLow = 1.29f;      t.kneeHigh = 19.74f;  t.roomHighDrop = -1.46f;
    t.nearVoice = 0.562f;   t.activitySeconds = 0.487f;
    // con una voz muy por encima del ruido, un piso mas alto tambien se trata como ruido
    t.liftStart = 30.2f;    t.liftPerDb = 1.45f;  t.liftMax = 19.5f;   t.liftHigh = 0.009f;
    // modo RUIDO en una grabacion limpia (voz 43 dB o mas sobre las pausas): las pausas se limpian mas a fondo y tambien
    // los agudos, como hace la referencia con la voz real del usuario
    t.ctxStart = 43.4f;     t.ctxRange = 4.0f;    t.ctxDepth = 0.157f; t.ctxHigh = 1.0f;
    t.ctxHighCorner = 2853.0f; t.ctxHighOrder = 3.05f; t.ctxWindowSeconds = 0.853f; t.ctxGlideSeconds = 0.069f;
}

bool TopCosmosProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void TopCosmosProcessor::prepareToPlay (double sr, int)
{
    const int chs = std::min (2, std::max (1, getTotalNumInputChannels()));
    auto f = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    cosmosrider::Settings rs;
    rs.targetDb = f ("target"); rs.rangeDb = f ("range"); rs.strength = f ("strength") * 0.01; rs.sensDb = f ("sens");
    rs.speed = (int) std::lround (f ("speed")); rs.on = f ("level_on") > 0.5f;
    rider.set (rs);
    cleaner.prepare (sr, chs);
    rider.prepare (sr, chs);
    tools.set (readTools());
    tools.prepare (sr, chs);
    latencyTotal = cleaner.latency() + rider.latency() + tools.latency();
    setLatencySamples (latencyTotal);
    for (auto& d : dryLine) d.assign ((size_t) latencyTotal, 0.0f);
    dryPos = 0;
    cleanWet.reset (sr, 0.03); outGain.reset (sr, 0.05); onSm.reset (sr, 0.03);
    cleanWet.setCurrentAndTargetValue (f ("clean_on") > 0.5f ? 1.0f : 0.0f);
    outGain.setCurrentAndTargetValue (dbToGain (f ("out")));
    onSm.setCurrentAndTargetValue (f ("power") > 0.5f ? 1.0f : 0.0f);
    histLen = std::max (1, (int) (sr / 30.0)); histCount = 0; histIn = histOut = 0; removedSm = 0;
}

void TopCosmosProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), chs = std::min (2, getTotalNumInputChannels());
    for (int c = chs; c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);
    if (n == 0 || chs == 0) return;
    auto f = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    const cosmosclean::Settings cs { f ("reduce") * 0.01f, f ("ambience") * 0.01f, f ("cmode") > 0.5f };
    cosmosrider::Settings rs;
    rs.targetDb = f ("target"); rs.rangeDb = f ("range"); rs.strength = f ("strength") * 0.01; rs.sensDb = f ("sens");
    rs.speed = (int) std::lround (f ("speed")); rs.on = f ("level_on") > 0.5f;
    rider.set (rs);
    tools.set (readTools());
    cleanWet.setTargetValue (f ("clean_on") > 0.5f ? 1.0f : 0.0f);
    outGain.setTargetValue (dbToGain (f ("out")));
    onSm.setTargetValue (f ("power") > 0.5f ? 1.0f : 0.0f);

    float* p0 = buffer.getWritePointer (0);
    float* p1 = chs > 1 ? buffer.getWritePointer (1) : nullptr;
    double inE = 0, outE = 0;
    const int dl = latencyTotal;
    for (int i = 0; i < n; ++i)
    {
        float l = p0[i], r = p1 != nullptr ? p1[i] : l;
        if (! std::isfinite (l)) l = 0; if (! std::isfinite (r)) r = 0;
        // linea seca con la misma latencia (para POWER sin saltos)
        const float dL = dryLine[0][(size_t) dryPos], dR = dryLine[1][(size_t) dryPos];
        dryLine[0][(size_t) dryPos] = l; dryLine[1][(size_t) dryPos] = r;
        dryPos = (dryPos + 1) % dl;
        const double e = chs > 1 ? 0.5 * ((double) l * l + (double) r * r) : (double) l * l;
        inE += e; histIn += e;
        cleaner.tick (l, r, cleanWet.getNextValue(), cs);
        rider.process (l, r);
        tools.process (l, r);
        const float og = outGain.getNextValue(), on = onSm.getNextValue();
        l = (l * og) * on + dL * (1.0f - on);
        r = (r * og) * on + dR * (1.0f - on);
        const double eo = chs > 1 ? 0.5 * ((double) l * l + (double) r * r) : (double) l * l;
        outE += eo; histOut += eo;
        p0[i] = l; if (p1 != nullptr) p1[i] = r;
        if (++histCount >= histLen)
        {
            const int w = historyWrite.load (std::memory_order_relaxed);
            auto& pt = history[(size_t) w];
            pt.in.store (toDb (histIn / histLen)); pt.out.store (toDb (histOut / histLen));
            pt.gain.store ((float) rider.gainDb()); pt.voice.store (rider.isVoice()); pt.breath.store (tools.breathNow());
            historyWrite.store ((w + 1) % historySize, std::memory_order_release);
            histCount = 0; histIn = histOut = 0;
        }
    }
    // medidores
    const float a = std::exp (-(float) n / (float) (0.3 * getSampleRate()));
    auto meter = [a] (std::atomic<float>& m, float v) { const float old = m.load(); m.store (v > old ? v : old * a + v * (1 - a)); };
    meter (inDb, toDb (inE / n)); meter (outDb, toDb (outE / n));
    double ci = 0, co = 0; cleaner.takeEnergy (ci, co);
    // lo que se quito: sube rapido y baja despacio (3 dB/s), asi se lee aunque la voz este sonando
    const double fallDb = 3.0 * n / getSampleRate();
    if (ci > 1e-9 * n) { const double now = std::clamp (10.0 * std::log10 ((ci + 1e-20) / (co + 1e-20)), 0.0, 60.0); removedSm = now > removedSm ? removedSm + (now - removedSm) * 0.3 : std::max (now, removedSm - fallDb); }
    else removedSm = std::max (0.0, removedSm - fallDb);
    removedDb.store ((float) (removedSm * onSm.getTargetValue() * cleanWet.getTargetValue()));
    rideDb.store ((float) rider.gainDb() * onSm.getTargetValue());
    {
        double br, si, po; tools.take (br, si, po);
        const float on = onSm.getTargetValue();
        meter (breathDb, (float) br * on); meter (sibDb, (float) si * on); meter (popDb, (float) po * on);
        breathNow.store (tools.breathNow() && on > 0.5f);
    }
    if (cleaner.frameDone)
    {
        cleaner.frameDone = false;
        const auto& d = cleaner.display;
        const float vis = cleanWet.getTargetValue() * onSm.getTargetValue();
        for (size_t k = 0; k < (size_t) bands; ++k)
        {
            spectrum[0][k].store (d.input[k], std::memory_order_relaxed);
            spectrum[1][k].store (d.noise[k], std::memory_order_relaxed);
            spectrum[2][k].store (vis * d.atten[k], std::memory_order_relaxed);
        }
    }
}

int TopCosmosProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopCosmosProcessor::getProgramName (int i) { return juce::isPositiveAndBelow (i, getNumPrograms()) ? juce::String::fromUTF8 (presets()[(size_t) i].name) : ""; }
void TopCosmosProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    currentProgram = i;
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (r->getParameterID() != "power") r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& [id, v] : presets()[(size_t) i].v)
        if (auto* r = apvts.getParameter (id)) r->setValueNotifyingHost (r->convertTo0to1 (v));
}
void TopCosmosProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState(); st.setProperty ("program", currentProgram, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopCosmosProcessor::setStateInformation (const void* data, int size)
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
cosmosvoice::Settings TopCosmosProcessor::readTools() const
{
    auto f = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    cosmosvoice::Settings t;
    t.breathDb = f ("breath"); t.deessDb = f ("deess"); t.deessHz = f ("deessHz"); t.plosiveDb = f ("plosive");
    return t;
}
juce::AudioProcessorEditor* TopCosmosProcessor::createEditor() { return new TopCosmosEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopCosmosProcessor(); }
