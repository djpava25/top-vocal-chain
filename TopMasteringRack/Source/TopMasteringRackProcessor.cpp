#include "TopMasteringRackProcessor.h"
#include "TopMasteringRackEditor.h"

namespace
{
    using juce::String;
    String hzText (float v)
    {
        if (v >= 1000.0f) return String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz";
        return String (v, v < 100.0f ? 1 : 0) + " Hz";
    }
    String dbText (float v) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; }
    String pctText (float v) { return String (v, 0) + " %"; }

    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    // valores en unidades reales (Hz, dB, %, indices de las opciones)
    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> p {
            { "Inicio (cadena suave)", {} },
            { "Transparente (sin color)", { { "s1_in", 0 }, { "s2_tube", 0 }, { "s2a_thd", 0 }, { "s3_in", 0 }, { "s4_harm", 0 } } },
            { "Reggaeton / Dembow con pegada", {
                { "s1_thr", 2 }, { "s1_ratio", 2 }, { "s1_att", 5 }, { "s1_rel", 5 }, { "s1_hpf", 3 }, { "s1_makeup", 1.5f }, { "s1_lfF", 1 }, { "s1_lfDyn", -3 }, { "s1_hfDyn", 2 },
                { "s2a_g1", 1.5f }, { "s2a_f1", 55 }, { "s2a_g3", -1.0f }, { "s2a_f3", 450 }, { "s2a_q3", 1.2f }, { "s2a_g4", 1.5f }, { "s2a_f4", 11000 }, { "s2a_thd", 18 },
                { "s3a_thr", -10 }, { "s3a_att", 30 }, { "s3a_rel", 0.4f }, { "s3a_mix", 70 }, { "s3a_sat", 25 },
                { "s4_cmpOn", 1 }, { "s4_thr", -8 }, { "s4_blend", 60 }, { "s4_scf", 90 }, { "s4_wOn", 1 }, { "s4_width", 25 }, { "s4_wHpf", 250 }, { "s4_blue", 25 }, { "s4_harm", 30 },
                { "s5_ms", 1 }, { "s5a_lB", 1.0f }, { "s5a_lF", 2 }, { "s5b_hB", 2.0f }, { "s5b_hF", 5 }, { "s5b_hS", 1 }, { "s5_hpf", 1 } } },
            { "Trap oscuro y ancho", {
                { "s1_thr", 4 }, { "s1_ratio", 1 }, { "s1_att", 5 }, { "s1_rel", 5 }, { "s1_hpf", 3 }, { "s1_lfDyn", -2 },
                { "s2a_g1", 2.0f }, { "s2a_f1", 45 }, { "s2a_g2", -1.5f }, { "s2a_f2", 300 }, { "s2a_thd", 22 },
                { "s3a_thr", -12 }, { "s3a_mix", 60 }, { "s3a_sat", 35 }, { "s3a_scf", 100 },
                { "s4_wOn", 1 }, { "s4_width", 40 }, { "s4_wHpf", 300 }, { "s4_blue", 35 }, { "s4_harm", 35 },
                { "s5_ms", 1 }, { "s5b_lC", 4 }, { "s5b_lF", 4 }, { "s5b_hB", 1.5f }, { "s5b_hF", 6 } } },
            { "Pop brillante", {
                { "s1_thr", 3 }, { "s1_ratio", 1 }, { "s1_att", 4 }, { "s1_rel", 5 }, { "s1_hpf", 2 }, { "s1_hfDyn", -2 },
                { "s2a_g4", 2.5f }, { "s2a_f4", 14000 }, { "s2a_g3", 1.0f }, { "s2a_f3", 3500 }, { "s2a_q3", 0.7f }, { "s2a_thd", 12 },
                { "s3a_thr", -8 }, { "s3a_mix", 80 },
                { "s4_eqOn", 1 }, { "s4_hsG", 1.5f }, { "s4_hsF", 16000 }, { "s4_red", 30 }, { "s4_harm", 25 },
                { "s5a_hB", 1.5f }, { "s5a_hF", 6 }, { "s5a_hS", 1 }, { "s5a_mC", 1.0f }, { "s5a_mF", 2 } } },
            { "Salsa / merengue (calido y abierto)", {
                { "s1_thr", 5 }, { "s1_ratio", 0 }, { "s1_att", 5 }, { "s1_rel", 5 },
                { "s2a_g2", 1.0f }, { "s2a_f2", 200 }, { "s2a_g4", 1.5f }, { "s2a_f4", 10000 }, { "s2a_thd", 20 },
                { "s3a_thr", -8 }, { "s3a_rel", 0.8f }, { "s3a_sat", 30 },
                { "s4_wOn", 1 }, { "s4_width", 20 }, { "s4_blue", 20 }, { "s4_red", 15 }, { "s4_harm", 30 },
                { "s5a_mB", 1.0f }, { "s5a_mF", 6 }, { "s5a_mS", 1 } } },
            { "Bachata / balada suave", {
                { "s1_thr", 6 }, { "s1_ratio", 0 }, { "s1_att", 5 }, { "s1_rel", 5 },
                { "s2a_g4", 1.0f }, { "s2a_f4", 12000 }, { "s2a_thd", 10 },
                { "s3a_thr", -6 }, { "s3a_att", 50 }, { "s3a_rel", 1.2f }, { "s3a_sat", 20 },
                { "s4_harm", 20 }, { "s4_blue", 15 } } },
            { "Loud (fuerte con recorte A/D)", {
                { "s1_thr", 0 }, { "s1_ratio", 2 }, { "s1_att", 5 }, { "s1_rel", 5 }, { "s1_hpf", 3 }, { "s1_makeup", 3 },
                { "s2a_thd", 20 }, { "s3a_thr", -12 }, { "s3a_mix", 70 },
                { "s4_cmpOn", 1 }, { "s4_thr", -10 }, { "s4_ratio", 1 }, { "s4_blend", 50 }, { "s4_harm", 30 }, { "s4_clip", 1 },
                { "outGain", 3 }, { "adClip", 1 }, { "ceiling", -0.3f } } } };
        return p;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout TopMasteringRackProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&ps] (String id, String name, NormalisableRange<float> r, float d, std::function<String (float, int)> txt)
    { ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, d, AudioParameterFloatAttributes().withStringFromValueFunction (txt))); };
    auto Fz = [&F] (String id, String name, float lo, float hi, float d, float centre, std::function<String (float, int)> txt)
    { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); F (id, name, r, d, txt); };
    auto C = [&ps] (String id, String name, StringArray items, int d) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, d)); };
    auto B = [&ps] (String id, String name, bool d) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, d)); };
    auto dB = [] (float v, int) { return dbText (v); };
    auto hz = [] (float v, int) { return hzText (v); };
    auto pc = [] (float v, int) { return pctText (v); };

    // D/A y A/D
    B ("rackIn", "Rack encendido", true);
    F ("inGain", "Entrada", { -12.0f, 12.0f, 0.1f }, 0.0f, dB);
    F ("outGain", "Salida", { -12.0f, 12.0f, 0.1f }, 0.0f, dB);
    B ("adClip", "Recorte A/D", false);
    F ("ceiling", "Techo", { -3.0f, 0.0f, 0.1f }, -0.3f, [] (float v, int) { return String (v, 1) + " dBFS"; });

    // 01 Bus Comp
    B ("s1_in", "01 Encendido", true);
    F ("s1_thr", "01 Umbral", { -20.0f, 20.0f, 0.1f }, 4.0f, [] (float v, int) { return dbText (v) + " (" + String (tbb::thresholdDbfs (v), 1) + " dBFS)"; });
    C ("s1_ratio", "01 Relacion", { "1.5:1", "2:1", "3:1", "4:1", "5:1", "10:1" }, 1);
    C ("s1_att", "01 Ataque", { "0.1 ms", "0.3 ms", "1 ms", "3 ms", "10 ms", "30 ms" }, 5);
    C ("s1_rel", "01 Soltado", { "0.1 s", "0.2 s", "0.4 s", "0.8 s", "1.6 s", "AUTO", "AUTO 2" }, 5);
    F ("s1_makeup", "01 Ganancia", { -5.0f, 15.0f, 0.1f }, 0.0f, dB);
    C ("s1_hpf", "01 Filtro S/C", { "OFF", "30 Hz", "60 Hz", "105 Hz", "125 Hz", "185 Hz" }, 2);
    B ("s1_harm", "01 Armonicos (VCA vintage)", false);
    F ("s1_mix", "01 Mezcla", { 0.0f, 100.0f, 0.1f }, 100.0f, pc);
    C ("s1_lfF", "01 Frec. graves dinamicos", { "60 Hz", "90 Hz", "150 Hz", "250 Hz" }, 1);
    F ("s1_lfDyn", "01 Graves dinamicos", { -12.0f, 12.0f, 0.1f }, 0.0f, dB);
    C ("s1_hfF", "01 Frec. agudos dinamicos", { "3 kHz", "5 kHz", "8 kHz", "12 kHz" }, 2);
    F ("s1_hfDyn", "01 Agudos dinamicos", { -12.0f, 12.0f, 0.1f }, 0.0f, dB);

    // 02 Tube EQ
    B ("s2_in", "02 Encendido", true);
    B ("s2_ms", "02 Modo M/S", false);
    B ("s2_tube", "02 Salida de valvulas", true);
    for (auto sd : { "a", "b" })
    {
        const String p = String ("s2") + sd + "_", nm = String ("02 ") + (String (sd) == "a" ? "L/M " : "R/S ");
        Fz (p + "hpf", nm + "Pasa altos", 10.0f, 300.0f, 10.0f, 50.0f, [] (float v, int) { return v <= 12.0f ? String ("OFF") : hzText (v); });
        Fz (p + "lpf", nm + "Pasa bajos", 6000.0f, 30000.0f, 30000.0f, 15000.0f, [] (float v, int) { return v >= 29900.0f ? String ("OFF") : hzText (v); });
        Fz (p + "f1", nm + "LF frec", 22.0f, 1000.0f, 60.0f, 120.0f, hz);
        Fz (p + "f2", nm + "LMF frec", 90.0f, 4800.0f, 300.0f, 600.0f, hz);
        Fz (p + "f3", nm + "HMF frec", 260.0f, 11000.0f, 2500.0f, 1800.0f, hz);
        Fz (p + "f4", nm + "HF frec", 600.0f, 28000.0f, 12000.0f, 5000.0f, hz);
        for (int k = 1; k <= 4; ++k)
        {
            F (p + "g" + String (k), nm + "Ganancia " + String (k), { -15.0f, 15.0f, 0.05f }, 0.0f, dB);
            Fz (p + "q" + String (k), nm + "Q " + String (k), 0.5f, 4.0f, (k == 1 || k == 4) ? 0.7f : 1.0f, 1.3f, [] (float v, int) { return String (v, 2); });
        }
        B (p + "sh1", nm + "LF estante", true);
        B (p + "sh4", nm + "HF estante", true);
        F (p + "thd", nm + "THD", { 0.0f, 100.0f, 0.1f }, String (sd) == "a" ? 10.0f : 0.0f, pc);
        F (p + "drive", nm + "Drive valvulas", { -12.0f, 12.0f, 0.1f }, 0.0f, dB);
        F (p + "level", nm + "Nivel", { -12.0f, 12.0f, 0.1f }, 0.0f, dB);
    }

    // 03 Tube Comp
    B ("s3_in", "03 Encendido", true);
    B ("s3_ms", "03 Modo M/S", false);
    for (auto sd : { "a", "b" })
    {
        const String p = String ("s3") + sd + "_", nm = String ("03 ") + (String (sd) == "a" ? "L/M " : "R/S ");
        F (p + "thr", nm + "Umbral", { -40.0f, 0.0f, 0.1f }, -6.0f, [] (float v, int) { return String (v, 1) + " dBFS"; });
        Fz (p + "att", nm + "Ataque", 0.5f, 100.0f, 30.0f, 15.0f, [] (float v, int) { return String (v, 1) + " ms"; });
        Fz (p + "rel", nm + "Soltado", 0.1f, 3.0f, 0.6f, 0.6f, [] (float v, int) { return String (v, 2) + " s"; });
        F (p + "mix", nm + "Mezcla", { 0.0f, 100.0f, 0.1f }, 100.0f, pc);
        F (p + "sat", nm + "Saturacion", { 0.0f, 100.0f, 0.1f }, 20.0f, pc);
        Fz (p + "scf", nm + "Filtro S/C", 20.0f, 500.0f, 20.0f, 90.0f, [] (float v, int) { return v <= 21.0f ? String ("OFF") : hzText (v); });
        F (p + "inp", nm + "Entrada", { -15.0f, 15.0f, 0.25f }, 0.0f, dB);
        F (p + "out", nm + "Salida", { -15.0f, 15.0f, 0.25f }, 0.0f, dB);
    }

    // 04 Master Transformer
    B ("s4_in", "04 Encendido", true);
    F ("s4_trim", "04 Trim entrada", { -12.0f, 12.0f, 0.1f }, 0.0f, dB);
    B ("s4_hpfOn", "04 Pasa altos IN", false);
    Fz ("s4_hpf", "04 Pasa altos", 15.0f, 100.0f, 25.0f, 35.0f, hz);
    B ("s4_eqOn", "04 EQ IN", false);
    Fz ("s4_lsF", "04 Graves frec", 30.0f, 240.0f, 60.0f, 80.0f, hz);
    F ("s4_lsG", "04 Graves", { -9.0f, 9.0f, 0.1f }, 0.0f, dB);
    Fz ("s4_hsF", "04 Agudos frec", 3000.0f, 24000.0f, 12000.0f, 9000.0f, hz);
    F ("s4_hsG", "04 Agudos", { -9.0f, 9.0f, 0.1f }, 0.0f, dB);
    B ("s4_cmpOn", "04 Comp color IN", false);
    Fz ("s4_scf", "04 Filtro S/C", 20.0f, 350.0f, 20.0f, 80.0f, [] (float v, int) { return v <= 21.0f ? String ("OFF") : hzText (v); });
    F ("s4_thr", "04 Umbral", { -24.0f, 0.0f, 0.1f }, -6.0f, [] (float v, int) { return String (v, 1) + " dBFS"; });
    B ("s4_ratio", "04 Relacion 5:1", false);
    Fz ("s4_rel", "04 Soltado", 0.1f, 1.5f, 0.4f, 0.4f, [] (float v, int) { return String (v, 2) + " s"; });
    F ("s4_blend", "04 Mezcla", { 0.0f, 100.0f, 0.1f }, 100.0f, pc);
    F ("s4_gain", "04 Ganancia comp", { 0.0f, 20.0f, 0.1f }, 0.0f, dB);
    B ("s4_wOn", "04 Ancho IN", false);
    F ("s4_width", "04 Ancho", { 0.0f, 100.0f, 0.1f }, 0.0f, pc);
    Fz ("s4_wHpf", "04 Filtro ancho", 50.0f, 800.0f, 200.0f, 200.0f, hz);
    F ("s4_red", "04 Seda roja", { 0.0f, 100.0f, 0.1f }, 0.0f, pc);
    F ("s4_blue", "04 Seda azul", { 0.0f, 100.0f, 0.1f }, 0.0f, pc);
    F ("s4_harm", "04 Armonicos", { 0.0f, 100.0f, 0.1f }, 20.0f, pc);
    B ("s4_clip", "04 Recorte suave", false);
    F ("s4_out", "04 Salida", { -12.0f, 12.0f, 0.1f }, 0.0f, dB);

    // 05 M/S EQ
    B ("s5_in", "05 Encendido", true);
    B ("s5_ms", "05 Modo M/S", false);
    C ("s5_hpf", "05 Pasa altos", { "OFF", "20 Hz", "35 Hz", "40 Hz", "100 Hz" }, 0);
    C ("s5_att", "05 Atenuador", { "0 dB", "-1 dB", "-2 dB", "-3 dB", "-4 dB" }, 0);
    B ("s5_x2", "05 Rango x2", false);
    B ("s5_soloM", "05 Solo Mid", false);
    B ("s5_soloS", "05 Solo Side", false);
    const StringArray lowN { "30", "50", "70", "100", "140", "200", "280", "400" };
    const StringArray midN { "220", "330", "460", "650", "900", "1.2k", "1.8k", "2.5k" };
    const StringArray highN { "2k", "3.5k", "5k", "6.5k", "8k", "10k", "12k", "15k" };
    for (auto sd : { "a", "b" })
    {
        const String p = String ("s5") + sd + "_", nm = String ("05 ") + (String (sd) == "a" ? "L/M " : "R/S ");
        const char* bands[] { "l", "m", "h" };
        const char* bandN[] { "Graves", "Medios", "Agudos" };
        for (int k = 0; k < 3; ++k)
        {
            const String q = p + bands[k], n = nm + bandN[k];
            C (q + "F", n + " frec", k == 0 ? lowN : (k == 1 ? midN : highN), k == 0 ? 3 : 4);
            F (q + "B", n + " boost", { 0.0f, 8.0f, 0.05f }, 0.0f, dB);
            F (q + "C", n + " cut", { 0.0f, 8.0f, 0.05f }, 0.0f, [] (float v, int) { return dbText (-v); });
            Fz (q + "Q", n + " Q", 0.3f, 6.0f, 1.0f, 1.2f, [] (float v, int) { return String (v, 2); });
            B (q + "S", n + " SAT", false);
        }
    }
    return { ps.begin(), ps.end() };
}

TopMasteringRackProcessor::TopMasteringRackProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopMasteringRack", createLayout())
{
    using OS = juce::dsp::Oversampling<float>;
    os.clearOversamplingStages();
    os.addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.06f, -100.0f, 0.06f, -100.0f);
    os.setUsingIntegerLatency (true);
    cacheParams();
}

void TopMasteringRackProcessor::cacheParams()
{
    const char* k2[] { "hpf", "lpf", "f1", "f2", "f3", "f4", "g1", "g2", "g3", "g4", "q1", "q2", "q3", "q4", "sh1", "sh4", "thd", "drive", "level" };
    const char* k3[] { "thr", "att", "rel", "mix", "sat", "scf", "inp", "out" };
    const char* k5[] { "lF", "lB", "lC", "lQ", "lS", "mF", "mB", "mC", "mQ", "mS", "hF", "hB", "hC", "hQ", "hS" };
    for (int s = 0; s < 2; ++s)
    {
        const juce::String sd = s == 0 ? "a_" : "b_";
        for (int k = 0; k < 19; ++k) p2[(size_t) s][(size_t) k] = apvts.getRawParameterValue ("s2" + sd + k2[k]);
        for (int k = 0; k < 8; ++k) p3[(size_t) s][(size_t) k] = apvts.getRawParameterValue ("s3" + sd + k3[k]);
        for (int k = 0; k < 15; ++k) p5[(size_t) s][(size_t) k] = apvts.getRawParameterValue ("s5" + sd + k5[k]);
    }
    for (auto& a : p2) for (auto* q : a) jassert (q != nullptr);
    for (auto& a : p3) for (auto* q : a) jassert (q != nullptr);
    for (auto& a : p5) for (auto* q : a) jassert (q != nullptr);
}

bool TopMasteringRackProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void TopMasteringRackProcessor::setParam (const char* id, float v)
{
    if (auto* r = apvts.getParameter (id)) r->setValueNotifyingHost (r->convertTo0to1 (v));
}

void TopMasteringRackProcessor::readParams()
{
    {
        tmr::s1::Params p;
        p.comp.threshold = f ("s1_thr"); p.comp.makeupDb = f ("s1_makeup");
        p.comp.ratio = i ("s1_ratio"); p.comp.attack = i ("s1_att"); p.comp.release = i ("s1_rel"); p.comp.hpf = i ("s1_hpf");
        p.comp.vintage = b ("s1_harm");
        p.mix = f ("s1_mix") * 0.01; p.lfF = i ("s1_lfF"); p.hfF = i ("s1_hfF"); p.lfDyn = f ("s1_lfDyn"); p.hfDyn = f ("s1_hfDyn");
        st1.set (p);
    }
    {
        tmr::s2::Params p {};
        p.ms = b ("s2_ms"); p.tube = b ("s2_tube");
        for (int s = 0; s < 2; ++s)
        {
            auto& d = s == 0 ? p.a : p.b;
            auto g = [&] (int k) { return (double) p2[(size_t) s][(size_t) k]->load(); };
            d.hpf = g (0); d.lpf = g (1);
            for (int k = 0; k < 4; ++k) { d.f[k] = g (2 + k); d.g[k] = g (6 + k); d.q[k] = g (10 + k); }
            d.shelfLf = g (14) > 0.5; d.shelfHf = g (15) > 0.5;
            d.thd = g (16) * 0.01; d.driveDb = g (17); d.levelDb = g (18);
        }
        st2.set (p);
    }
    {
        tmr::s3::Params p;
        p.ms = b ("s3_ms");
        for (int s = 0; s < 2; ++s)
        {
            auto& d = s == 0 ? p.a : p.b;
            auto g = [&] (int k) { return (double) p3[(size_t) s][(size_t) k]->load(); };
            d.thrDb = g (0); d.attMs = g (1); d.relS = g (2); d.mix = g (3) * 0.01; d.sat = g (4) * 0.01;
            d.scHz = g (5); d.inDb = g (6); d.outDb = g (7);
        }
        st3.set (p);
    }
    {
        tmr::s4::Params p;
        p.trimDb = f ("s4_trim"); p.hpfOn = b ("s4_hpfOn"); p.hpf = f ("s4_hpf");
        p.eqOn = b ("s4_eqOn"); p.lsF = f ("s4_lsF"); p.lsG = f ("s4_lsG"); p.hsF = f ("s4_hsF"); p.hsG = f ("s4_hsG");
        p.compOn = b ("s4_cmpOn"); p.scHz = f ("s4_scf"); p.thrDb = f ("s4_thr"); p.ratio5 = b ("s4_ratio"); p.relS = f ("s4_rel");
        p.blend = f ("s4_blend") * 0.01; p.gainDb = f ("s4_gain");
        p.widthOn = b ("s4_wOn"); p.width = f ("s4_width") * 0.01; p.wHpf = f ("s4_wHpf");
        p.red = f ("s4_red") * 0.01; p.blue = f ("s4_blue") * 0.01; p.harm = f ("s4_harm") * 0.01; p.clip = b ("s4_clip"); p.outDb = f ("s4_out");
        st4.set (p);
    }
    {
        tmr::s5::Params p {};
        p.ms = b ("s5_ms"); p.x2 = b ("s5_x2"); p.soloM = b ("s5_soloM"); p.soloS = b ("s5_soloS");
        p.hpf = i ("s5_hpf"); p.attDb = (double) i ("s5_att");
        for (int s = 0; s < 2; ++s)
        {
            auto& d = s == 0 ? p.a : p.b;
            auto g = [&] (int k) { return p5[(size_t) s][(size_t) k]->load(); };
            for (int k = 0; k < 3; ++k)
            {
                d.b[k].f = (int) std::lround (g (k * 5)); d.b[k].boost = g (k * 5 + 1); d.b[k].cut = g (k * 5 + 2);
                d.b[k].q = g (k * 5 + 3); d.b[k].sat = g (k * 5 + 4) > 0.5f;
            }
        }
        st5.set (p);
    }
    const char* ins[] { "s1_in", "s2_in", "s3_in", "s4_in", "s5_in" };
    for (int k = 0; k < 5; ++k) ramp[(size_t) k].set (b (ins[k]));
    rackRamp.set (b ("rackIn"));
    inSm.setTargetValue (tmr::dbToGain (f ("inGain")));
    outSm.setTargetValue (tmr::dbToGain (f ("outGain")));
    clip = b ("adClip"); ceil = tmr::dbToGain (f ("ceiling"));
}

void TopMasteringRackProcessor::prepareToPlay (double sr, int block)
{
    if (! (sr > 1000.0)) sr = 44100.0;
    maxBlock = std::max (1, block);
    os.reset(); os.initProcessing ((size_t) maxBlock);
    latency = (int) std::round (os.getLatencyInSamples()); setLatencySamples (latency);
    const double fs2 = sr * (double) os.getOversamplingFactor();
    st1.prepare (fs2); st2.prepare (fs2); st3.prepare (fs2); st4.prepare (fs2); st5.prepare (fs2);
    for (auto& r : ramp) r.prepare (fs2);
    rackRamp.prepare (sr);
    inSm.reset (fs2, 0.03); outSm.reset (fs2, 0.03);
    readParams();
    for (auto& r : ramp) r.v = r.tgt;
    rackRamp.v = rackRamp.tgt;
    inSm.setCurrentAndTargetValue (inSm.getTargetValue()); outSm.setCurrentAndTargetValue (outSm.getTargetValue());
    dry.setSize (2, maxBlock);
    for (auto& d : delay) d.assign ((size_t) std::max (1, latency), 0.0f);
    delayPos = 0;
    prepared = true;
}

void TopMasteringRackProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), chs = std::min ({ 2, getTotalNumInputChannels(), buffer.getNumChannels() });
    for (int c = chs; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (! prepared || n == 0 || chs == 0) return;
    if (n > maxBlock) { maxBlock = n; os.initProcessing ((size_t) n); dry.setSize (2, n, false, false, true); }

    // copia seca alineada con la latencia (para el APAGADO general sin desfase)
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
    float pin[2] { 0, 0 }, pout[2] { 0, 0 }, p4 = 0, g1 = 0, g3a = 0, g3b = 0, g4 = 0;
    double sIn = 0, sOut = 0;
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
            const double gi = inSm.getNextValue(), go = outSm.getNextValue();
            v[0] = (double) p0[k] * gi; v[1] = p1 != nullptr ? (double) p1[k] * gi : v[0];
            pin[0] = std::max (pin[0], (float) std::abs (v[0])); pin[1] = std::max (pin[1], (float) std::abs (v[1]));
            sIn += 0.5 * (v[0] * v[0] + v[1] * v[1]);
            run (0, st1); g1 = std::max (g1, (float) st1.grDb());
            run (1, st2);
            run (2, st3); g3a = std::max (g3a, (float) st3.grDb (0)); g3b = std::max (g3b, (float) st3.grDb (1));
            run (3, st4); g4 = std::max (g4, (float) st4.grDb()); p4 = std::max (p4, (float) std::max (std::abs (v[0]), std::abs (v[1])));
            run (4, st5);
            for (auto& x : v)
            {
                x *= go;
                if (clip) x = tmr::softClip (x, 0.85 * ceil, ceil);
                if (! std::isfinite (x)) { x = 0; bad = true; }
            }
            pout[0] = std::max (pout[0], (float) std::abs (v[0])); pout[1] = std::max (pout[1], (float) std::abs (v[1]));
            sOut += 0.5 * (v[0] * v[0] + v[1] * v[1]);
            p0[k] = (float) v[0]; if (p1 != nullptr) p1[k] = (float) v[1];
        }
        os.processSamplesDown (blk);
        if (N > 0) { sIn /= (double) N; sOut /= (double) N; }
    }
    if (bad) { st1.reset(); st2.reset(); st3.reset(); st4.reset(); st5.reset(); }

    // apagado general (con la copia seca alineada)
    for (int k = 0; k < n; ++k)
    {
        const float a = (float) rackRamp.next();
        if (a >= 1.0f) continue;
        for (int c = 0; c < chs; ++c) { auto* y = buffer.getWritePointer (c); y[k] = dry.getSample (c, k) + (y[k] - dry.getSample (c, k)) * a; }
    }
    if (chs == 1) { pin[1] = pin[0]; pout[1] = pout[0]; }

    // medidores: pico con caida, VU con balistica de ~300 ms
    const float sr = (float) getSampleRate();
    const float decay = std::exp (-(float) n / (0.30f * sr + 1.0f));
    float vals[] { pin[0], pin[1], pout[0], pout[1], g1, g3a, g3b, g4, p4 };
    for (int k = 0; k < 9; ++k) hold[k] = std::max (vals[k], hold[k] * decay);
    inPk[0] = hold[0]; inPk[1] = hold[1]; outPk[0] = hold[2]; outPk[1] = hold[3];
    gr1 = hold[4]; gr3a = hold[5]; gr3b = hold[6]; gr4 = hold[7]; s4Out = hold[8];
    const double vk = 1.0 - std::exp (-(double) n / (0.3 * (double) sr + 1.0));
    vuIn += (std::sqrt (std::max (0.0, sIn)) - vuIn) * vk; vuOut += (std::sqrt (std::max (0.0, sOut)) - vuOut) * vk;
    inVu = (float) vuIn; outVu = (float) vuOut;
    dynLf = (float) st1.dynLf(); dynHf = (float) st1.dynHf();
}

int TopMasteringRackProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopMasteringRackProcessor::getProgramName (int k) { return juce::isPositiveAndBelow (k, getNumPrograms()) ? juce::String::fromUTF8 (presets()[(size_t) k].name) : juce::String(); }
void TopMasteringRackProcessor::setCurrentProgram (int k)
{
    if (! juce::isPositiveAndBelow (k, getNumPrograms())) return;
    currentProgram = k;
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (r->getParameterID() != "rackIn") r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& [id, v] : presets()[(size_t) k].v) setParam (id, v);
}
void TopMasteringRackProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("program", currentProgram, nullptr);
    st.setProperty ("uiScale", (double) uiScale.load(), nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopMasteringRackProcessor::setStateInformation (const void* data, int size)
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
juce::AudioProcessorEditor* TopMasteringRackProcessor::createEditor() { return new TopMasteringRackEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopMasteringRackProcessor(); }
