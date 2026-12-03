#include "TopVoxPrimeProcessor.h"
#include "TopVoxPrimeEditor.h"

namespace
{
    using Pairs = std::vector<std::pair<const char*, float>>;
    struct Preset { const char* name; Pairs v; };
    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> p {
            { "Cadena clásica", {} },
            { "Rap al frente", { { "hpf", 100 }, { "boxF", 380 }, { "boxG", -5 }, { "boxQ", 2 }, { "g4", -1.5f }, { "g6", 1 }, { "g7", 2.5f }, { "g8", 1.5f }, { "g9", 1 },
                                 { "pre", 3 }, { "dsThr", -28 }, { "dsRatio", 5 }, { "pLowF", 3 }, { "pLowB", 2 }, { "pLowA", 2 }, { "pHiF", 4 }, { "pHiB", 3 }, { "pBw", 4 },
                                 { "opPeak", 55 }, { "opGain", 5 } } },
            { "Reggaetón brillante", { { "hpf", 110 }, { "boxF", 450 }, { "boxG", -4 }, { "g7", 2 }, { "g8", 2 }, { "g9", 2.5f }, { "g10", 2 }, { "pre", 2 },
                                       { "dsThr", -30 }, { "dsRatio", 6 }, { "dsRange", 12 }, { "dsLo", 5000 }, { "pHiF", 5 }, { "pHiB", 4 }, { "pBw", 3 },
                                       { "opPeak", 50 }, { "opGain", 4 } } },
            { "Pop con aire", { { "hpf", 90 }, { "hpfSlope", 2 }, { "boxF", 350 }, { "boxG", -3 }, { "boxQ", 1.6f }, { "g6", 0.5f }, { "g7", 1 }, { "g8", 1.5f }, { "g10", 3 },
                                { "char", 1 }, { "pre", 2 }, { "dsThr", -28 }, { "pHiF", 6 }, { "pHiB", 5 }, { "pBw", 2 }, { "opPeak", 45 }, { "opGain", 3 } } },
            { "Trap oscuro con cuerpo", { { "hpf", 70 }, { "boxF", 500 }, { "boxG", -3 }, { "g3", 1.5f }, { "g4", 0.5f }, { "g7", 1 }, { "g9", -1 }, { "g10", -1 },
                                          { "char", 1 }, { "pre", 5 }, { "dsThr", -30 }, { "pLowF", 2 }, { "pLowB", 3 }, { "pLowA", 1 }, { "pHiF", 2 }, { "pHiB", 2 }, { "pBw", 6 },
                                          { "opPeak", 55 }, { "opGain", 4 } } },
            { "Balada cálida", { { "hpf", 75 }, { "hpfSlope", 2 }, { "boxF", 400 }, { "boxG", -2.5f }, { "boxQ", 1.4f }, { "g3", 1 }, { "g6", 1 }, { "g7", 1 }, { "g10", 1.5f },
                                 { "char", 1 }, { "pre", 3 }, { "dsThr", -28 }, { "dsRatio", 3 }, { "pLowF", 3 }, { "pLowB", 2 }, { "pHiF", 4 }, { "pHiB", 3 }, { "pBw", 5 },
                                 { "opPeak", 40 }, { "opGain", 2.5f }, { "opEmph", 2 } } },
            { "R&B suave", { { "hpf", 85 }, { "boxF", 420 }, { "boxG", -3.5f }, { "g7", 1.5f }, { "g9", 1 }, { "g10", 2 }, { "char", 1 }, { "pre", 2 },
                             { "dsThr", -30 }, { "pHiF", 5 }, { "pHiB", 3 }, { "pBw", 3 }, { "opPeak", 50 }, { "opGain", 3.5f }, { "opMix", 80 } } },
            { "Coros estéreo", { { "on7", 1 }, { "hpf", 160 }, { "hpfSlope", 4 }, { "boxF", 400 }, { "boxG", -5 }, { "g4", -2 }, { "g7", 1 }, { "g9", 2 }, { "g10", 2 },
                                 { "dsThr", -32 }, { "dsRatio", 6 }, { "dsRange", 14 }, { "pHiF", 5 }, { "pHiB", 4 }, { "opPeak", 60 }, { "opGain", 5 }, { "opMode", 1 },
                                 { "dbTime", 22 }, { "dbVar", 40 }, { "dbWidth", 95 }, { "dbMix", 60 }, { "dbTone", 60 } } },
            { "Ad-libs anchos", { { "on7", 1 }, { "hpf", 200 }, { "hpfSlope", 4 }, { "boxF", 500 }, { "boxG", -4 }, { "g5", -1 }, { "g7", 2 }, { "g8", 2 }, { "pre", 4 },
                                  { "dsThr", -30 }, { "opPeak", 65 }, { "opGain", 6 }, { "opMode", 1 }, { "dbTime", 35 }, { "dbVar", 55 }, { "dbWidth", 100 }, { "dbMix", 70 }, { "dbTone", 55 } } },
            { "Locución / podcast", { { "hpf", 70 }, { "hpfSlope", 2 }, { "boxF", 300 }, { "boxG", -3 }, { "boxQ", 1.2f }, { "g7", 1 }, { "g8", 1 },
                                      { "dsThr", -32 }, { "pLowF", 3 }, { "pLowB", 2 }, { "opPeak", 50 }, { "opGain", 4 } } },
            { "Voz grave (hombre)", { { "hpf", 75 }, { "boxF", 300 }, { "boxG", -4 }, { "boxQ", 1.8f }, { "g3", -1 }, { "g4", -1.5f }, { "g7", 2 }, { "g8", 1.5f },
                                      { "dsThr", -28 }, { "pHiF", 3 }, { "pHiB", 3 }, { "pBw", 4 }, { "opPeak", 50 }, { "opGain", 4 } } },
            { "Voz aguda (menos eses)", { { "hpf", 120 }, { "boxF", 600 }, { "boxG", -3 }, { "boxQ", 2 }, { "g7", 0.5f }, { "g8", -1 }, { "g9", -0.5f },
                                          { "dsThr", -34 }, { "dsRatio", 8 }, { "dsRange", 14 }, { "dsLo", 5500 }, { "dsHi", 13000 }, { "pHiF", 6 }, { "pHiB", 3 }, { "pBw", 2 },
                                          { "opPeak", 45 }, { "opGain", 3 }, { "opEmph", 4 } } },
            { "Solo limpiar", { { "on3", 0 }, { "on5", 0 }, { "on6", 0 }, { "on7", 0 }, { "hpf", 90 }, { "boxG", -4 }, { "limiter", 0 } } },
            { "Todo apagado", { { "on1", 0 }, { "on2", 0 }, { "on3", 0 }, { "on4", 0 }, { "on5", 0 }, { "on6", 0 }, { "on7", 0 }, { "on8", 0 } } } };
        return p;
    }
    juce::String dbText (float v) { return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB"; }
    juce::String msText (float v) { return v < 10.0f ? juce::String (v, 1) + " ms" : juce::String (juce::roundToInt (v)) + " ms"; }
    juce::String hzText (float v) { return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz" : juce::String (v / 1000.0f, v < 10000.0f ? 2 : 1) + " kHz"; }
    juce::String pctText (float v) { return juce::String (juce::roundToInt (v)) + " %"; }
    juce::NormalisableRange<float> skewed (float lo, float hi, float centre) { juce::NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; }
}

juce::AudioProcessorValueTreeState::ParameterLayout TopVoxPrimeProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&ps] (const String& id, const String& name, NormalisableRange<float> r, float d, std::function<String (float, int)> txt)
    { ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, d, AudioParameterFloatAttributes().withStringFromValueFunction (txt))); };
    auto C = [&ps] (const String& id, const String& name, StringArray items, int d) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, d)); };
    auto Bo = [&ps] (const String& id, const String& name, bool d) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, d)); };
    auto U = [] (const char* s) { return String::fromUTF8 (s); };
    const StringArray mods { "Entrada", "Limpieza", U ("Gráfica"), "De-esser", "Pasiva", U ("Óptico"), "Doblador", "Salida" };
    for (int m = 0; m < tvp::numModules; ++m) Bo (onId (m), mods[m] + " encendido", m != tvp::mDouble);
    // 1 ENTRADA
    F ("inGain", "Ganancia de entrada", { -24.0f, 24.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    Bo ("phase", "Fase invertida", false);
    // 2 LIMPIEZA
    F ("hpf", "Paso alto", skewed (20.0f, 500.0f, 100.0f), 80.0f, [] (float v, int) { return hzText (v); });
    C ("hpfSlope", "Pendiente", { "12 dB/oct", "18 dB/oct", "24 dB/oct", "30 dB/oct", "36 dB/oct", "48 dB/oct" }, 3);
    F ("boxF", "Caja frecuencia", skewed (100.0f, 2000.0f, 450.0f), 425.0f, [] (float v, int) { return hzText (v); });
    F ("boxG", "Caja ganancia", { -15.0f, 6.0f, 0.1f }, -4.5f, [] (float v, int) { return dbText (v); });
    F ("boxQ", "Caja Q", skewed (0.3f, 8.0f, 1.8f), 2.2f, [] (float v, int) { return String (v, 2); });
    // 3 GRAFICA + PRE
    static const char* bandName[] { "31 Hz", "63 Hz", "125 Hz", "250 Hz", "500 Hz", "1 kHz", "2 kHz", "4 kHz", "8 kHz", "16 kHz" };
    for (int b = 0; b < tvp::graphBands; ++b)
        F (gId (b), U ("Gráfica ") + bandName[b], { -12.0f, 12.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    C ("char", U ("Carácter"), { U ("SÓLIDO"), U ("VÁLVULA") }, 0);
    F ("pre", "Pre (color)", { 0.0f, 10.0f, 0.01f }, 0.0f, [] (float v, int) { return String (v, 1); });
    // 4 DE-ESSER
    F ("dsThr", "De-esser umbral", { -50.0f, 0.0f, 0.1f }, -26.0f, [] (float v, int) { return String (v, 1) + " dB"; });
    F ("dsRatio", U ("De-esser relación"), skewed (1.0f, 10.0f, 3.0f), 4.0f, [] (float v, int) { return String (v, 1) + ":1"; });
    F ("dsLo", "De-esser desde", skewed (2000.0f, 10000.0f, 4500.0f), 4500.0f, [] (float v, int) { return hzText (v); });
    F ("dsHi", "De-esser hasta", skewed (5000.0f, 20000.0f, 11000.0f), 12000.0f, [] (float v, int) { return hzText (v); });
    F ("dsRange", "De-esser rango", { 0.0f, 24.0f, 0.1f }, 10.0f, [] (float v, int) { return String (v, 1) + " dB"; });
    F ("dsAtt", "De-esser ataque", skewed (0.1f, 20.0f, 2.0f), 1.5f, [] (float v, int) { return msText (v); });
    F ("dsRel", "De-esser soltado", skewed (10.0f, 300.0f, 60.0f), 60.0f, [] (float v, int) { return msText (v); });
    F ("dsMix", "De-esser mezcla", { 0.0f, 100.0f, 0.1f }, 100.0f, [] (float v, int) { return pctText (v); });
    Bo ("dsListen", "De-esser escuchar", false);
    // 5 PASIVA
    C ("pLowF", "Pasiva graves frecuencia", { "20", "30", "60", "100" }, 2);
    F ("pLowB", "Pasiva graves subir", { 0.0f, 10.0f, 0.01f }, 0.0f, [] (float v, int) { return String (v, 1); });
    F ("pLowA", "Pasiva graves bajar", { 0.0f, 10.0f, 0.01f }, 0.0f, [] (float v, int) { return String (v, 1); });
    C ("pHiF", "Pasiva agudos frecuencia", { "3K", "4K", "5K", "8K", "10K", "12K", "16K" }, 4);
    F ("pBw", "Pasiva ancho", { 0.0f, 10.0f, 0.01f }, 5.0f, [] (float v, int) { return String (v, 1); });
    F ("pHiB", "Pasiva agudos subir", { 0.0f, 10.0f, 0.01f }, 0.0f, [] (float v, int) { return String (v, 1); });
    C ("pAttF", "Pasiva agudos bajar frecuencia", { "5K", "10K", "20K" }, 1);
    F ("pHiA", "Pasiva agudos bajar", { 0.0f, 10.0f, 0.01f }, 0.0f, [] (float v, int) { return String (v, 1); });
    F ("pDrive", U ("Pasiva válvula"), { -6.0f, 12.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    // 6 OPTICO
    F ("opPeak", U ("Óptico reducción"), { 0.0f, 100.0f, 0.1f }, 45.0f, [] (float v, int) { return String (v, 0); });
    F ("opGain", U ("Óptico ganancia"), { -10.0f, 30.0f, 0.1f }, 3.0f, [] (float v, int) { return dbText (v); });
    F ("opEmph", U ("Óptico agudos"), { 0.0f, 10.0f, 0.01f }, 0.0f, [] (float v, int) { return String (v, 1); });
    C ("opMode", U ("Óptico modo"), { "COMP", "LIMIT" }, 0);
    F ("opMix", U ("Óptico mezcla"), { 0.0f, 100.0f, 0.1f }, 100.0f, [] (float v, int) { return pctText (v); });
    // 7 DOBLADOR
    F ("dbTime", "Doblador tiempo", { 5.0f, 60.0f, 0.1f }, 22.0f, [] (float v, int) { return msText (v); });
    F ("dbVar", U ("Doblador variación"), { 0.0f, 100.0f, 0.1f }, 35.0f, [] (float v, int) { return pctText (v); });
    F ("dbWidth", "Doblador ancho", { 0.0f, 100.0f, 0.1f }, 85.0f, [] (float v, int) { return pctText (v); });
    F ("dbMix", "Doblador mezcla", { 0.0f, 100.0f, 0.1f }, 45.0f, [] (float v, int) { return pctText (v); });
    F ("dbTone", "Doblador tono", { 0.0f, 100.0f, 0.1f }, 70.0f, [] (float v, int) { return pctText (v); });
    // 8 SALIDA
    F ("outGain", "Ganancia de salida", { -24.0f, 24.0f, 0.1f }, 0.0f, [] (float v, int) { return dbText (v); });
    F ("ceiling", "Techo", { -12.0f, 0.0f, 0.1f }, -1.0f, [] (float v, int) { return String (v, 1) + " dBFS"; });
    Bo ("limiter", "Limitador", true);
    return { ps.begin(), ps.end() };
}

TopVoxPrimeProcessor::TopVoxPrimeProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopVoxPrime", createLayout())
{
    using OS = juce::dsp::Oversampling<float>;
    os2.clearOversamplingStages();
    os2.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.06f, -100.0f, 0.06f, -100.0f);
    os2.setUsingIntegerLatency (true);
    os4.clearOversamplingStages();
    os4.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.06f, -100.0f, 0.06f, -100.0f);
    os4.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.12f, -90.0f, 0.12f, -90.0f);
    os4.setUsingIntegerLatency (true);
}

bool TopVoxPrimeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return in == out || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());
}

tvp::Settings TopVoxPrimeProcessor::settings() const
{
    auto f = [this] (const juce::String& id) { return (double) apvts.getRawParameterValue (id)->load(); };
    auto i = [&f] (const juce::String& id) { return (int) std::lround (f (id)); };
    tvp::Settings s;
    for (int m = 0; m < tvp::numModules; ++m) s.on[(size_t) m] = f (onId (m)) > 0.5;
    s.inDb = f ("inGain"); s.polarity = f ("phase") > 0.5;
    s.hpfHz = f ("hpf"); s.hpfSlope = juce::jlimit (0, tvp::numSlopes - 1, i ("hpfSlope")); s.boxHz = f ("boxF"); s.boxDb = f ("boxG"); s.boxQ = f ("boxQ");
    for (int b = 0; b < tvp::graphBands; ++b) s.graph[(size_t) b] = f (gId (b));
    s.character = juce::jlimit (0, 1, i ("char")); s.pre = f ("pre");
    s.dsThr = f ("dsThr"); s.dsRatio = f ("dsRatio"); s.dsLo = f ("dsLo"); s.dsHi = f ("dsHi"); s.dsRange = f ("dsRange");
    s.dsAtt = f ("dsAtt"); s.dsRel = f ("dsRel"); s.dsMix = f ("dsMix"); s.dsListen = f ("dsListen") > 0.5;
    s.pas.lowFreq = juce::jlimit (0, 3, i ("pLowF")); s.pas.lowBoost = (float) f ("pLowB"); s.pas.lowAtten = (float) f ("pLowA");
    s.pas.highFreq = juce::jlimit (0, 6, i ("pHiF")); s.pas.bandwidth = (float) f ("pBw"); s.pas.highBoost = (float) f ("pHiB");
    s.pas.attFreq = juce::jlimit (0, 2, i ("pAttF")); s.pas.highAtten = (float) f ("pHiA"); s.pasDrive = f ("pDrive");
    s.opPeak = f ("opPeak"); s.opGain = f ("opGain"); s.opEmph = f ("opEmph"); s.opLimit = i ("opMode") == 1; s.opMix = f ("opMix");
    s.dbTime = f ("dbTime"); s.dbVar = f ("dbVar"); s.dbWidth = f ("dbWidth"); s.dbMix = f ("dbMix"); s.dbTone = f ("dbTone");
    s.outDb = f ("outGain"); s.ceilDb = f ("ceiling"); s.limiter = f ("limiter") > 0.5;
    return s;
}

void TopVoxPrimeProcessor::prepareToPlay (double sr, int block)
{
    if (! (sr > 1000.0)) sr = 44100.0;
    maxBlock = std::max (1, block);
    os = sr > 100000.0 ? &os2 : &os4;
    osFactor = (int) os->getOversamplingFactor();
    os->reset(); os->initProcessing ((size_t) maxBlock);
    eng.set (settings());
    eng.prepare (sr * osFactor, 2);
    setLatencySamples ((int) std::round (os->getLatencyInSamples() + eng.latencySamples() / (double) osFactor));
    prepared = true;
}

void TopVoxPrimeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), inChs = getTotalNumInputChannels(), outChs = std::min (2, buffer.getNumChannels());
    if (! prepared || n == 0 || outChs == 0) return;
    // mono -> estereo: la entrada mono se copia a los dos lados (el doblador abre la imagen)
    if (inChs == 1 && outChs == 2) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    for (int c = outChs; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    const int chs = outChs;
    if (n > maxBlock) { maxBlock = n; os->initProcessing ((size_t) n); }
    eng.set (settings());
    bool bad = false;
    {
        juce::dsp::AudioBlock<float> blk (buffer.getArrayOfWritePointers(), (size_t) chs, (size_t) n);
        auto up = os->processSamplesUp (blk);
        float* p0 = up.getChannelPointer (0);
        float* p1 = chs > 1 ? up.getChannelPointer (1) : nullptr;
        double v[2];
        const int N = (int) up.getNumSamples();
        constexpr int chunk = 32;
        for (int i0 = 0; i0 < N; i0 += chunk)
        {
            const int i1 = std::min (N, i0 + chunk);
            eng.advance (i1 - i0);
            for (int i = i0; i < i1; ++i)
            {
                v[0] = (double) p0[i]; v[1] = p1 != nullptr ? (double) p1[i] : v[0];
                eng.process (v);
                if (! std::isfinite (v[0]) || ! std::isfinite (v[1])) { v[0] = v[1] = 0.0; bad = true; }
                p0[i] = (float) v[0]; if (p1 != nullptr) p1[i] = (float) v[1];
            }
        }
        os->processSamplesDown (blk);
    }
    if (bad) eng.reset();
    {
        // el filtro de bajada puede pasarse un poco del techo: se vuelve a asegurar aqui (sin limitador, seguro de +12 dBFS)
        const bool lim = apvts.getRawParameterValue ("limiter")->load() > 0.5f && apvts.getRawParameterValue ("on8")->load() > 0.5f;
        const float ceil = std::pow (10.0f, juce::jlimit (-12.0f, 0.0f, apvts.getRawParameterValue ("ceiling")->load()) / 20.0f);
        for (int c = 0; c < chs; ++c)
        {
            auto* d = buffer.getWritePointer (c);
            for (int i = 0; i < n; ++i) d[i] = lim ? juce::jlimit (-ceil, ceil, d[i]) : juce::jlimit (-4.0f, 4.0f, d[i]);
        }
    }
    // analizador
    {
        int w = scopePos.load (std::memory_order_relaxed);
        const float* l = buffer.getReadPointer (0);
        const float* r = buffer.getReadPointer (chs > 1 ? 1 : 0);
        for (int i = 0; i < n; ++i) { scope[(size_t) w] = 0.5f * (l[i] + r[i]); w = (w + 1) & (scopeSize - 1); }
        scopePos.store (w, std::memory_order_release);
    }
    const float decay = std::exp (-(float) n / (0.25f * (float) getSampleRate() + 1.0f));
    auto hold = [decay] (float& h, float v, std::atomic<float>& a) { h = std::max (v, h * decay); a.store (h); };
    hold (inHold, (float) eng.takeIn(), inLv);
    hold (lHold, buffer.getMagnitude (0, 0, n), outL);
    hold (rHold, buffer.getMagnitude (chs > 1 ? 1 : 0, 0, n), outR);
    hold (dsHold, (float) eng.takeDs(), dsGr);
    hold (opHold, (float) eng.takeOpto(), opGr);
    hold (limHold, (float) eng.takeLim(), limGr);
}

// ------------------------------------------------------------------ A/B
void TopVoxPrimeProcessor::switchAB()
{
    abState[abSlot] = apvts.copyState();
    abSlot ^= 1;
    if (abState[abSlot].isValid()) apvts.replaceState (abState[abSlot].createCopy());
}
void TopVoxPrimeProcessor::copyToOther() { abState[abSlot ^ 1] = apvts.copyState(); }

int TopVoxPrimeProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopVoxPrimeProcessor::getProgramName (int i) { return juce::isPositiveAndBelow (i, getNumPrograms()) ? juce::String::fromUTF8 (presets()[(size_t) i].name) : juce::String(); }
void TopVoxPrimeProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    currentProgram = i;
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm)) r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& [id, v] : presets()[(size_t) i].v)
        if (auto* r = apvts.getParameter (id)) r->setValueNotifyingHost (r->convertTo0to1 (v));
}
void TopVoxPrimeProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("program", currentProgram, nullptr);
    st.setProperty ("ab", abSlot, nullptr);
    juce::ValueTree other ("OTHER");
    if (abState[abSlot ^ 1].isValid()) other.addChild (abState[abSlot ^ 1].createCopy(), -1, nullptr);
    st.addChild (other, -1, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopVoxPrimeProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (t.isValid() && t.hasType (apvts.state.getType()))
        {
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) t.getProperty ("program", 0));
            abSlot = juce::jlimit (0, 1, (int) t.getProperty ("ab", 0));
            auto other = t.getChildWithName ("OTHER");
            abState[abSlot ^ 1] = other.isValid() && other.getNumChildren() > 0 ? other.getChild (0).createCopy() : juce::ValueTree();
            if (other.isValid()) t.removeChild (other, nullptr);
            apvts.replaceState (t);
        }
    }
}
juce::AudioProcessorEditor* TopVoxPrimeProcessor::createEditor() { return new TopVoxPrimeEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopVoxPrimeProcessor(); }
