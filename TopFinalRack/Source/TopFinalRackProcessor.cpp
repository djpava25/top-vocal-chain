#include "TopFinalRackProcessor.h"
#include "TopFinalRackEditor.h"

namespace
{
    using juce::String;
    String U (const char* s) { return String::fromUTF8 (s); }
    String hzText (float v)
    {
        if (v >= 1000.0f) return String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz";
        return String (v, 0) + " Hz";
    }
    String dbText (float v) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; }

    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    // valores en unidades reales (Hz, dB, %, indices de las opciones)
    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> p {
            { "Inicio (neutral)", {} },
            { "Reggaeton / Dembow fuerte", {
                { "p_mono", 110 },
                { "e_lf", 2 }, { "e_lb", 3 }, { "e_la", 2 }, { "e_mf", 3 }, { "e_mg", 1.0f }, { "e_hf", 4 }, { "e_hbw", 7 }, { "e_hb", 2 }, { "e_tube", 3 },
                { "c_thr", -14 }, { "c_ratio", 1 }, { "c_att", 4 }, { "c_rel", 4 }, { "c_sc", 100 },
                { "t_lvl", 2 }, { "t_spd", 0 },
                { "k_rep", 1.5f }, { "k_knee", 30 },
                { "l_push", 8 }, { "l_att", 1.5f }, { "l_rel", 100 }, { "l_style", 1 }, { "l_link", 80 }, { "o_target", 3 } } },
            { "Trap 808 (graves al frente)", {
                { "p_mono", 120 },
                { "e_lf", 1 }, { "e_lb", 3 }, { "e_la", 1 }, { "e_haf", 2 }, { "e_ha", 1 }, { "e_tube", 4 },
                { "c_thr", -12 }, { "c_att", 5 }, { "c_rel", 4 }, { "c_sc", 150 },
                { "t_lvl", 1 }, { "t_spd", 0 },
                { "k_rep", 1.0f }, { "k_knee", 60 },
                { "l_push", 7 }, { "l_att", 3.0f }, { "l_rel", 200 }, { "l_style", 1 }, { "o_target", 2 } } },
            { "Streaming limpio (-1 dBTP)", {
                { "c_thr", -8 }, { "t_lvl", -3 }, { "k_rep", 3 }, { "l_push", 3 }, { "l_style", 0 }, { "l_rel", 200 }, { "o_target", 0 } } },
            { "Club (muy fuerte)", {
                { "p_mono", 120 }, { "e_lb", 2 }, { "e_la", 1 },
                { "c_thr", -16 }, { "c_att", 4 }, { "c_sc", 120 },
                { "t_lvl", 4 }, { "t_spd", 0 },
                { "k_rep", 1.0f }, { "k_knee", 20 },
                { "l_push", 11 }, { "l_style", 2 }, { "l_rel", 80 }, { "l_ceil", -0.5f }, { "o_target", 4 } } },
            { "Pop / balada brillante", {
                { "e_hf", 6 }, { "e_hb", 3 }, { "e_hbw", 8 }, { "e_mf", 2 }, { "e_mg", 0.5f },
                { "c_thr", -10 }, { "t_spd", 1 }, { "k_rep", 3 }, { "l_push", 5 }, { "l_style", 0 }, { "o_target", 1 } } },
            { "Salsa / merengue (calido)", {
                { "e_lf", 3 }, { "e_lb", 2 }, { "e_mf", 1 }, { "e_mg", 0.5f }, { "e_tube", 4 },
                { "c_thr", -10 }, { "c_att", 5 },
                { "t_lvl", 3 }, { "t_spd", 0 }, { "t_bias", 20 },
                { "l_push", 6 }, { "l_style", 1 }, { "o_target", 2 } } },
            { "Solo limitador transparente", {
                { "p_in", 0 }, { "e_in", 0 }, { "c_in", 0 }, { "t_in", 0 }, { "k_in", 0 }, { "l_style", 0 }, { "l_rel", 250 } } } };
        return p;
    }
}

float TopFinalRackProcessor::targetLufs (int k) { static const float t[5] { -14, -11, -9, -8, -6 }; return t[juce::jlimit (0, 4, k)]; }
const juce::StringArray& TopFinalRackProcessor::targetNames()
{
    static const juce::StringArray n { "-14 Streaming", "-11 Pop", "-9 Urbano", "-8 Urbano fuerte", "-6 Club" };
    return n;
}

juce::AudioProcessorValueTreeState::ParameterLayout TopFinalRackProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&] (const char* id, const char* name, NormalisableRange<float> r, float def, std::function<String (float, int)> txt)
    { ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, U (name), r, def, AudioParameterFloatAttributes().withStringFromValueFunction (txt))); };
    auto Fs = [&] (const char* id, const char* name, float lo, float hi, float centre, float def, std::function<String (float, int)> txt)
    { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); F (id, name, r, def, txt); };
    auto C = [&] (const char* id, const char* name, StringArray items, int def)
    { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, U (name), items, def)); };
    auto B = [&] (const char* id, const char* name, bool def)
    { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, U (name), def)); };
    auto dB = [] (float v, int) { return dbText (v); };
    auto steps = [] (float v, int) { return String (v, 1); };
    auto pct = [] (float v, int) { return String (v, 0) + " %"; };

    B ("rackIn", "Rack encendido", true);
    // 01 PREP-1
    B ("p_in", "PREP-1 encendido", true);
    F ("p_trim", "Entrada", { -12.0f, 12.0f, 0.1f }, 0.0f, dB);
    Fs ("p_mono", "Graves en mono", 20.0f, 300.0f, 100.0f, 20.0f, [] (float v, int) { return v <= 20.5f ? U ("Apagado") : U ("debajo de ") + hzText (v); });
    F ("p_width", "Ancho", { 0.0f, 200.0f, 1.0f }, 100.0f, pct);
    // 02 PEQ-2
    B ("e_in", "PEQ-2 encendido", true);
    C ("e_lf", "Graves frecuencia", { "20 Hz", "30 Hz", "60 Hz", "100 Hz" }, 2);
    F ("e_lb", "Graves boost", { 0.0f, 10.0f, 0.1f }, 0.0f, steps);
    F ("e_la", "Graves atten", { 0.0f, 10.0f, 0.1f }, 0.0f, steps);
    C ("e_mf", "Medios frecuencia", { "300 Hz", "700 Hz", "1.5 kHz", "3 kHz", "5 kHz" }, 2);
    F ("e_mg", "Medios", { -6.0f, 6.0f, 0.1f }, 0.0f, dB);
    C ("e_hf", "Agudos frecuencia", { "3 kHz", "4 kHz", "5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz" }, 4);
    F ("e_hbw", "Agudos ancho", { 1.0f, 10.0f, 0.1f }, 5.0f, steps);
    F ("e_hb", "Agudos boost", { 0.0f, 10.0f, 0.1f }, 0.0f, steps);
    C ("e_haf", "Atten frecuencia", { "5 kHz", "10 kHz", "20 kHz" }, 2);
    F ("e_ha", "Agudos atten", { 0.0f, 10.0f, 0.1f }, 0.0f, steps);
    F ("e_tube", "Tubo", { 0.0f, 10.0f, 0.1f }, 3.0f, steps);
    // 03 BC-2
    B ("c_in", "BC-2 encendido", true);
    F ("c_thr", "Umbral", { -30.0f, 0.0f, 0.1f }, -10.0f, [] (float v, int) { return String (v, 1) + " dB"; });
    C ("c_ratio", "Relacion", { "1.5:1", "2:1", "4:1", "10:1" }, 1);
    C ("c_att", "Ataque", { "0.1 ms", "0.3 ms", "1 ms", "3 ms", "10 ms", "30 ms" }, 4);
    C ("c_rel", "Soltado", { "0.1 s", "0.3 s", "0.6 s", "1.2 s", "Auto" }, 4);
    Fs ("c_sc", "Filtro de cadena lateral", 20.0f, 300.0f, 90.0f, 90.0f, [] (float v, int) { return v <= 20.5f ? U ("Apagado") : hzText (v); });
    F ("c_mk", "Make-up", { 0.0f, 12.0f, 0.1f }, 0.0f, dB);
    F ("c_mix", "Mezcla", { 0.0f, 100.0f, 1.0f }, 100.0f, pct);
    // 04 TM-30
    B ("t_in", "TM-30 encendido", true);
    F ("t_lvl", "Nivel de cinta", { -6.0f, 12.0f, 0.1f }, 0.0f, dB);
    C ("t_spd", "Velocidad", { "15 ips", "30 ips" }, 1);
    F ("t_bias", "Bias", { -100.0f, 100.0f, 1.0f }, 0.0f, [] (float v, int) { return (v > 0.5f ? "+" : "") + String (v, 0) + " %"; });
    // 05 CL-1
    B ("k_in", "CL-1 encendido", true);
    F ("k_rep", "Reparto", { 0.0f, 6.0f, 0.1f }, 2.0f, [] (float v, int) { return String (v, 1) + U (" dB al limitador"); });
    F ("k_knee", "Rodilla", { 0.0f, 100.0f, 1.0f }, 40.0f, pct);
    // 06 LM-4
    B ("l_in", "LM-4 encendido", true);
    F ("l_push", "Empuje", { 0.0f, 24.0f, 0.1f }, 0.0f, dB);
    F ("l_ceil", "Techo", { -3.0f, -0.1f, 0.1f }, -1.0f, [] (float v, int) { return String (v, 1) + " dBTP"; });
    F ("l_att", "Ataque", { 0.5f, 5.0f, 0.1f }, 1.5f, [] (float v, int) { return String (v, 1) + " ms"; });
    Fs ("l_rel", "Soltado", 10.0f, 1000.0f, 150.0f, 120.0f, [] (float v, int) { return String (v, 0) + " ms"; });
    F ("l_link", "Enlace", { 0.0f, 100.0f, 1.0f }, 80.0f, pct);
    C ("l_style", "Estilo", { "Transparente", "Golpe", "Denso" }, 1);
    // salida
    B ("o_match", "Igualar volumen", false);
    C ("o_dither", "Dither", { "Apagado", "24 bits", "16 bits" }, 0);
    C ("o_target", "Objetivo", targetNames(), 2);
    return { ps.begin(), ps.end() };
}

TopFinalRackProcessor::TopFinalRackProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopFinalRack", createLayout())
{
}

bool TopFinalRackProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void TopFinalRackProcessor::setParam (const char* id, float v)
{
    if (auto* r = apvts.getParameter (id)) { r->beginChangeGesture(); r->setValueNotifyingHost (r->convertTo0to1 (v)); r->endChangeGesture(); }
}

void TopFinalRackProcessor::readParams()
{
    { tfr::prep::Params p; p.trimDb = f ("p_trim"); p.monoHz = f ("p_mono"); p.width = f ("p_width") * 0.01; s1.set (p); }
    {
        tfr::peq::Params p;
        p.lf = i ("e_lf"); p.lb = f ("e_lb"); p.la = f ("e_la"); p.mf = i ("e_mf"); p.mg = f ("e_mg");
        p.hf = i ("e_hf"); p.hbw = f ("e_hbw"); p.hb = f ("e_hb"); p.haf = i ("e_haf"); p.ha = f ("e_ha"); p.tube = f ("e_tube");
        s2.set (p);
    }
    {
        tfr::bc::Params p;
        p.thrDb = f ("c_thr"); p.ratio = i ("c_ratio"); p.att = i ("c_att"); p.rel = i ("c_rel"); p.scHz = f ("c_sc");
        p.makeupDb = f ("c_mk"); p.mix = f ("c_mix") * 0.01;
        s3.set (p);
    }
    { tfr::tape::Params p; p.levelDb = f ("t_lvl"); p.speed = i ("t_spd"); p.bias = f ("t_bias") * 0.01; s4.set (p); }
    const bool limOn = b ("l_in");
    {
        tfr::lim::Params p;
        p.pushDb = limOn ? f ("l_push") : 0.0; p.ceilDb = f ("l_ceil"); p.attMs = f ("l_att"); p.relMs = f ("l_rel");
        p.link = f ("l_link") * 0.01; p.style = i ("l_style");
        if (! limOn) p.ceilDb = 0.0;
        s6.set (p);
        if (! limOn) s6.bypass (true); else s6.bypass (false);
    }
    { tfr::clip::Params p; p.shareDb = f ("k_rep"); p.knee = f ("k_knee") * 0.01; s5.set (p, s6.ceilingGain()); }
    guard.setCeiling (limOn ? tfr::dbToGain (f ("l_ceil")) : 1.0e6);
    const char* ins[] { "p_in", "e_in", "c_in", "t_in", "k_in" };
    for (int k = 0; k < 5; ++k) ramp[(size_t) k].set (b (ins[k]));
    rackRamp.set (b ("rackIn"));
    match = b ("o_match"); matchRamp.set (match);
    ditherBits = i ("o_dither") == 1 ? 24 : (i ("o_dither") == 2 ? 16 : 0);
}

void TopFinalRackProcessor::prepareToPlay (double sr, int block)
{
    if (! (sr > 1000.0)) sr = 44100.0;
    maxBlock = std::max (1, block);
    os.reset(); os.initProcessing ((size_t) maxBlock);
    const double fsO = sr * osFactor;
    s1.prepare (fsO); s2.prepare (fsO); s3.prepare (fsO); s4.prepare (fsO); s5.prepare (fsO); s6.prepare (fsO, osFactor);
    guard.prepare (sr);
    latency = (int) std::lround (os.getLatencyInSamples()) + s6.latency() / osFactor + guard.latency();
    setLatencySamples (latency);
    for (auto& r : ramp) r.prepare (fsO);
    rackRamp.prepare (sr); matchRamp.prepare (sr);
    readParams();
    for (auto& r : ramp) r.v = r.tgt;
    rackRamp.v = rackRamp.tgt; matchRamp.v = matchRamp.tgt;
    s6.snapPush();
    dry.setSize (2, maxBlock);
    for (auto& d : delay) d.assign ((size_t) std::max (1, latency), 0.0f);
    delayPos = 0;
    inMeter.prepare (sr); outMeter.prepare (sr);
    matchGain = 1.0; matchCoef = 1.0 - std::exp (-1.0 / (0.6 * sr));
    tapeV[0] = tapeV[1] = 0;
    prepared = true;
}

float TopFinalRackProcessor::nudgeToTarget()
{
    const float I = outMeter.integrated.load();
    if (! (I > -70.0f)) return std::numeric_limits<float>::quiet_NaN();
    const float tgt = targetLufs ((int) std::lround (param ("o_target")));
    const float push = param ("l_push");
    const float np = juce::jlimit (0.0f, 24.0f, push + (tgt - I));
    setParam ("l_push", np);
    if (param ("l_in") < 0.5f) setParam ("l_in", 1.0f);
    resetMeters = true;
    return np - push;
}

void TopFinalRackProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), chs = std::min ({ 2, getTotalNumInputChannels(), buffer.getNumChannels() });
    for (int c = chs; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (! prepared || n == 0 || chs == 0) return;
    if (n > maxBlock) { maxBlock = n; os.initProcessing ((size_t) n); dry.setSize (2, n, false, false, true); }
    if (resetMeters.exchange (false)) { inMeter.reset(); outMeter.reset(); }

    // medidor de entrada (la mezcla tal cual llega)
    inMeter.process (buffer.getReadPointer (0), chs > 1 ? buffer.getReadPointer (1) : nullptr, n, true);
    float pin[2] { 0, 0 };
    for (int c = 0; c < chs; ++c) pin[c] = buffer.getMagnitude (c, 0, n);
    if (chs == 1) pin[1] = pin[0];

    // copia seca alineada con la latencia (APAGADO general sin desfase)
    for (int c = 0; c < chs; ++c)
    {
        auto* x = buffer.getReadPointer (c); auto* d = dry.getWritePointer (c); auto& dl = delay[(size_t) c];
        int pos = delayPos;
        for (int k = 0; k < n; ++k)
        {
            if (latency > 0) { d[k] = dl[(size_t) pos]; dl[(size_t) pos] = x[k]; if (++pos >= latency) pos = 0; }
            else d[k] = x[k];
        }
    }
    if (latency > 0) delayPos = (delayPos + n) % latency;

    readParams();
    float gComp = 0, gClip = 0;
    double tq[2] { 0, 0 };
    bool bad = false;
    {
        juce::dsp::AudioBlock<float> blk (buffer.getArrayOfWritePointers(), (size_t) chs, (size_t) n);
        auto up = os.processSamplesUp (blk);
        float* p0 = up.getChannelPointer (0);
        float* p1 = chs > 1 ? up.getChannelPointer (1) : nullptr;
        const size_t N = up.getNumSamples();
        double v[2], d[2];
        auto run = [&] (int k, auto& st)
        {
            auto& r = ramp[(size_t) k];
            const double a = r.next();
            if (a <= 0.0) return;
            d[0] = v[0]; d[1] = v[1];
            st.process (v);
            if (a < 1.0) { v[0] = d[0] + (v[0] - d[0]) * a; v[1] = d[1] + (v[1] - d[1]) * a; }
        };
        for (size_t k = 0; k < N; ++k)
        {
            v[0] = (double) p0[k]; v[1] = p1 != nullptr ? (double) p1[k] : v[0];
            run (0, s1);
            run (1, s2);
            run (2, s3); gComp = std::max (gComp, (float) s3.grDb());
            run (3, s4); tq[0] += v[0] * v[0]; tq[1] += v[1] * v[1];
            s6.applyPush (v);
            run (4, s5);
            s6.process (v);
            for (auto& x : v) if (! std::isfinite (x)) { x = 0; bad = true; }
            p0[k] = (float) v[0]; if (p1 != nullptr) p1[k] = (float) v[1];
        }
        if (N > 0) { tq[0] /= (double) N; tq[1] /= (double) N; }
        os.processSamplesDown (blk);
    }
    gClip = (float) s5.takeShavedDb();
    const float gLim = (float) s6.takeGrDb();
    if (bad) { s1.reset(); s2.reset(); s3.reset(); s4.reset(); s5.reset(); s6.reset(); guard.reset(); }

    // frecuencia original: guardia de true peak + dither
    {
        float* L = buffer.getWritePointer (0);
        float* R = chs > 1 ? buffer.getWritePointer (1) : nullptr;
        double v[2];
        for (int k = 0; k < n; ++k)
        {
            v[0] = L[k]; v[1] = R != nullptr ? R[k] : v[0];
            guard.process (v);
            if (ditherBits > 0) { v[0] = dither[0].process (v[0], ditherBits); v[1] = dither[1].process (v[1], ditherBits); }
            L[k] = (float) v[0]; if (R != nullptr) R[k] = (float) v[1];
        }
    }
    const float gGuard = (float) guard.takeGrDb();

    // medidor del master (antes de igualar volumen: es lo que se va a exportar)
    outMeter.process (buffer.getReadPointer (0), chs > 1 ? buffer.getReadPointer (1) : nullptr, n, true);
    float pout[2] { 0, 0 };
    for (int c = 0; c < chs; ++c) pout[c] = buffer.getMagnitude (c, 0, n);
    if (chs == 1) pout[1] = pout[0];

    // IGUALAR VOLUMEN: baja el master a la sonoridad de la mezcla original (para juzgar el sonido, no el volumen)
    {
        const float si = inMeter.shortTerm.load(), so = outMeter.shortTerm.load();
        const double want = (si > -70.0f && so > -70.0f) ? tfr::dbToGain (juce::jlimit (-30.0, 6.0, (double) (si - so))) : 1.0;
        for (int k = 0; k < n; ++k)
        {
            matchGain += (want - matchGain) * matchCoef;
            const double a = matchRamp.next();
            const float g = (float) (1.0 + (matchGain - 1.0) * a);
            for (int c = 0; c < chs; ++c) buffer.getWritePointer (c)[k] *= g;
        }
        matchDb = match ? (float) tfr::gainToDb (matchGain) : 0.0f;
    }

    // apagado general (con la copia seca alineada)
    for (int k = 0; k < n; ++k)
    {
        const float a = (float) rackRamp.next();
        if (a >= 1.0f) continue;
        for (int c = 0; c < chs; ++c) { auto* y = buffer.getWritePointer (c); y[k] = dry.getSample (c, k) + (y[k] - dry.getSample (c, k)) * a; }
    }

    // medidores con caida
    const float sr = (float) getSampleRate();
    const float decay = std::exp (-(float) n / (0.30f * sr + 1.0f));
    const float vals[] { pin[0], pin[1], pout[0], pout[1], gComp, gClip, gLim, gGuard };
    for (int k = 0; k < 8; ++k) hold[k] = std::max (vals[k], hold[k] * decay);
    inPk[0] = hold[0]; inPk[1] = hold[1]; outPk[0] = hold[2]; outPk[1] = hold[3];
    compGr = hold[4]; clipDb = hold[5]; limGr = hold[6]; guardGr = hold[7];
    const double vk = 1.0 - std::exp (-(double) n / (0.3 * (double) sr + 1.0));
    for (int c = 0; c < 2; ++c) { tapeV[c] += (std::sqrt (std::max (0.0, tq[chs > 1 ? c : 0])) - tapeV[c]) * vk; tapeVu[c] = (float) tapeV[c]; }
}

int TopFinalRackProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopFinalRackProcessor::getProgramName (int k) { return juce::isPositiveAndBelow (k, getNumPrograms()) ? U (presets()[(size_t) k].name) : juce::String(); }
void TopFinalRackProcessor::setCurrentProgram (int k)
{
    if (! juce::isPositiveAndBelow (k, getNumPrograms())) return;
    currentProgram = k;
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (r->getParameterID() != "rackIn" && r->getParameterID() != "o_match") r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& [id, v] : presets()[(size_t) k].v) setParam (id, v);
}
void TopFinalRackProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("program", currentProgram, nullptr);
    st.setProperty ("uiScale", (double) uiScale.load(), nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopFinalRackProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (t.isValid() && t.hasType (apvts.state.getType()))
        {
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) t.getProperty ("program", 0));
            uiScale = (float) (double) t.getProperty ("uiScale", 0.0);
            apvts.replaceState (t);
        }
    }
}
juce::AudioProcessorEditor* TopFinalRackProcessor::createEditor() { return new TopFinalRackEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopFinalRackProcessor(); }
