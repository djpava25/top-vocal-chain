// Pruebas de Top Console E contra las mediciones (tests/TopConsoleERef.h, generado de las 32 exportaciones de la referencia
// que eligio el usuario): respuesta base, preamp (ganancia, 2o y 3er armonico, recorte), filtros negro / marron,
// las bandas del EQ, curvas estaticas y tiempos del compresor, expansor y gates. Tambien estado, presets y la ventana.
#include "TopConsoleEProcessor.h"
#include "TopConsoleEEditor.h"
#include "TopConsoleERef.h"
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-46s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 48000.0;
using Mono = std::vector<float>;

static void setP (TopConsoleEProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static Mono run (TopConsoleEProcessor& p, const Mono& in)
{
    p.prepareToPlay (SR, 512);
    juce::AudioBuffer<float> b (std::max (2, p.getTotalNumInputChannels()), 512);
    Mono out; out.reserve (in.size());
    for (size_t pos = 0; pos < in.size(); pos += 512)
    {
        b.clear();
        const int n = (int) std::min<size_t> (512, in.size() - pos);
        for (int i = 0; i < n; ++i) { b.setSample (0, i, in[pos + (size_t) i]); b.setSample (1, i, in[pos + (size_t) i]); }
        juce::MidiBuffer m; p.processBlock (b, m);
        for (int i = 0; i < n; ++i) out.push_back (b.getSample (0, i));
    }
    return out;
}
static double dB (double v) { return 20.0 * std::log10 (std::max (v, 1e-15)); }
// respuesta en frecuencia con un impulso chico (el preamp queda lineal)
static std::vector<double> response (TopConsoleEProcessor& p)
{
    Mono x ((size_t) (SR * 2.0), 0.0f); x[100] = 0.01f;
    const auto y = run (p, x);
    std::vector<double> r;
    for (int k = 0; k < tceref::nPts; ++k)
    {
        const double w = 6.283185307179586 * tceref::freqs[k] / SR; double re = 0, im = 0;
        for (size_t i = 100; i < y.size(); ++i) { re += y[i] * std::cos (w * (double) (i - 100)); im -= y[i] * std::sin (w * (double) (i - 100)); }
        r.push_back (dB (std::hypot (re, im) / 0.01));
    }
    return r;
}
static void compare (const char* name, const std::vector<double>& got, const std::vector<double>& base, const double* ref, double tolMax, double tolRms)
{
    double mx = 0, e2 = 0; int worst = 0;
    for (int k = 0; k < tceref::nPts; ++k)
    {
        const double e = (got[(size_t) k] - base[(size_t) k]) - ref[k];
        e2 += e * e; if (std::abs (e) > mx) { mx = std::abs (e); worst = k; }
    }
    const double r = std::sqrt (e2 / tceref::nPts);
    report (name, mx <= tolMax && r <= tolRms, "rms " + juce::String (r, 2) + " dB, max " + juce::String (mx, 2) + " dB en " + juce::String ((int) tceref::freqs[worst]) + " Hz");
}
// fundamental y armonicos de un tono de 1 kHz (ventana de Hann)
static std::array<double, 4> harm (const Mono& x, double t0, double t1, double f0 = 1000.0)
{
    std::array<double, 4> h {};
    const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int k = 1; k <= 4; ++k)
    {
        double re = 0, im = 0; const double w = 6.283185307179586 * f0 * k / SR;
        for (int i = a; i < b; ++i) { const double hn = 0.5 - 0.5 * std::cos (6.283185307179586 * (i - a) / (b - a)); re += x[(size_t) i] * hn * std::cos (w * i); im += x[(size_t) i] * hn * std::sin (w * i); }
        h[(size_t) k - 1] = dB (std::hypot (re, im) / (b - a) * 4.0);
    }
    return h;
}
static double rmsDb (const Mono& x, double t0, double t1)
{
    double e = 0; int n = 0;
    for (int i = (int) (t0 * SR); i < (int) (t1 * SR) && i < (int) x.size(); ++i) { e += (double) x[(size_t) i] * x[(size_t) i]; ++n; }
    return 10.0 * std::log10 (e / std::max (1, n) + 1e-20);
}
static void addTone (Mono& x, double secs, double dbfs, double f0 = 1000.0)
{
    const double a = std::pow (10.0, dbfs / 20.0); const size_t s0 = x.size();
    for (int i = 0; i < (int) (secs * SR); ++i) x.push_back ((float) (a * std::sin (6.283185307179586 * f0 * (double) (s0 + (size_t) i) / SR)));
}
struct Fresh { std::unique_ptr<TopConsoleEProcessor> p = std::make_unique<TopConsoleEProcessor>(); TopConsoleEProcessor* operator->() { return p.get(); } };

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopConsoleEProcessor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 1);
        Mono x; for (int i = 0; i < 6; ++i) addTone (x, 0.25, -14.0 + (i % 2) * 6.0, 220.0);
        run (p, x);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);
        if (auto* te = dynamic_cast<TopConsoleEEditor*> (ed.get())) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }

    // ------------------------------------------------------------- 1. respuesta base y filtros
    std::vector<double> base;
    {
        Fresh p; base = response (*p.p);
        std::vector<double> zero ((size_t) tceref::nPts, 0.0);
        compare ("base: acople de entrada (C1)", base, zero, tceref::curve_base, 0.25, 0.1);
    }
    auto filt = [&] (const char* name, int type, float hpf, float lpf, const double* ref)
    {
        Fresh p; setP (*p.p, "eq_type", (float) type); setP (*p.p, "hpf", hpf); setP (*p.p, "lpf", lpf);
        compare (name, response (*p.p), base, ref, 0.5, 0.25);
    };
    filt ("pasa altos NEGRO en 49 Hz (C5)", 1, 48.9f, 22000, tceref::curve_C5);
    filt ("pasa altos NEGRO al tope (C6)", 1, 350.0f, 22000, tceref::curve_C6);
    filt ("pasa altos MARRON en 49 Hz (C8)", 0, 48.9f, 22000, tceref::curve_C8);
    filt ("pasa bajos en 7790 Hz (C7)", 1, 16.0f, 7790, tceref::curve_C7);

    // ------------------------------------------------------------- 2. EQ
    struct EqCase { const char* name; int type; std::vector<std::pair<const char*, float>> v; const double* ref; };
    const std::vector<EqCase> eqs {
        { "EQ NEGRO LF shelf +15 (C9)", 1, { { "lf_g", 15 }, { "lf_f", 100 } }, tceref::curve_C9 },
        { "EQ NEGRO LF campana +15 (C10)", 1, { { "lf_g", 15 }, { "lf_f", 100 }, { "lf_bell", 1 } }, tceref::curve_C10 },
        { "EQ NEGRO LMF +15 Q media (C11)", 1, { { "lmf_g", 15 }, { "lmf_f", 219.1f }, { "lmf_q", 1 } }, tceref::curve_C11 },
        { "EQ NEGRO LMF -15 Q media (C12)", 1, { { "lmf_g", -15 }, { "lmf_f", 219.2f }, { "lmf_q", 1 } }, tceref::curve_C12 },
        { "EQ NEGRO LMF +15 Q estrecha (C13)", 1, { { "lmf_g", 15 }, { "lmf_f", 221.5f }, { "lmf_q", 3.26f } }, tceref::curve_C13 },
        { "EQ NEGRO HMF +15 en 3 kHz (C14)", 1, { { "hmf_g", 15 }, { "hmf_f", 3000 }, { "hmf_q", 1 } }, tceref::curve_C14 },
        { "EQ NEGRO HF shelf +15 en 8 kHz (C15)", 1, { { "hf_g", 15 }, { "hf_f", 8000 } }, tceref::curve_C15 },
        { "EQ NEGRO HF campana +15 (C16)", 1, { { "hf_g", 15 }, { "hf_f", 8000 }, { "hf_bell", 1 } }, tceref::curve_C16 },
        { "EQ NEGRO LMF +5 Q media (C20)", 1, { { "lmf_g", 5 }, { "lmf_f", 214.7f }, { "lmf_q", 1 } }, tceref::curve_C20 },
        { "EQ MARRON HMF +15 en 3 kHz (C21)", 0, { { "hmf_g", 15 }, { "hmf_f", 3000 }, { "hmf_q", 1 } }, tceref::curve_C21 },
        { "EQ MARRON HF shelf +15 en 8 kHz (C22)", 0, { { "hf_g", 15 }, { "hf_f", 8000 } }, tceref::curve_C22 },
    };
    for (const auto& c : eqs)
    {
        Fresh p; setP (*p.p, "eq_type", (float) c.type);
        for (const auto& [id, v] : c.v) setP (*p.p, id, v);
        compare (c.name, response (*p.p), base, c.ref, 0.9, 0.35);
    }

    // ------------------------------------------------------------- 3. preamp: escalera de 1 kHz (-40 a 0 dBFS, 1 s por paso)
    Mono stair; for (int L = -40; L <= 0; L += 2) addTone (stair, 1.0, (double) L);
    struct PreCase { const char* name; std::vector<std::pair<const char*, float>> v; const tceref::PreRow* ref; };
    const std::vector<PreCase> pres {
        { "preamp LINE 0 (C1)", {}, tceref::pre_C1 },
        { "preamp LINE +10, salida -10 (C2)", { { "line_g", 10 }, { "out_trim", -10 } }, tceref::pre_C2 },
        { "preamp LINE +20.5, salida -20 (C3)", { { "line_g", 20.5f }, { "out_trim", -20 } }, tceref::pre_C3 },
        { "preamp MIC +20 XFMR, salida -20 (C4)", { { "mic", 1 }, { "mic_g", 20 }, { "xfmr", 1 }, { "out_trim", -20 } }, tceref::pre_C4 },
    };
    for (const auto& c : pres)
    {
        Fresh p; for (const auto& [id, v] : c.v) setP (*p.p, id, v);
        const auto y = run (*p.p, stair);
        double eg = 0, e2 = 0, e3 = 0;
        for (int i = 0; i < tceref::nStair; ++i)
        {
            const auto h = harm (y, i + 0.3, i + 0.9), hi = harm (stair, i + 0.3, i + 0.9);
            const auto& r = c.ref[i];
            eg = std::max (eg, std::abs ((h[0] - hi[0]) - r.gain));
            const bool clean = r.gain - c.ref[0].gain > -0.02;     // el 2o se compara antes del recorte (en el borde del recorte la medicion salta)
            if (clean && r.h2 > -85) e2 = std::max (e2, std::abs ((h[1] - h[0]) - r.h2));
            if (r.h3 > -60) e3 = std::max (e3, std::abs ((h[2] - h[0]) - r.h3));
            if (std::getenv ("TCE_DEBUG")) std::printf ("   %4.0f dB: gan %6.2f/%6.2f  H2 %6.1f/%6.1f  H3 %6.1f/%6.1f\n", r.level, h[0] - hi[0], r.gain, h[1] - h[0], r.h2, h[2] - h[0], r.h3);
        }
        report (c.name, eg <= 0.75 && e2 <= 6.0 && e3 <= 6.0,
                "ganancia max " + juce::String (eg, 2) + " dB, 2o max " + juce::String (e2, 1) + " dB, 3o max " + juce::String (e3, 1) + " dB");
    }

    // ------------------------------------------------------------- 4. compresor: curvas estaticas y rafagas
    struct CompCase { const char* name; float ratio, thr, rel; bool fast; const double* stair; const double* burst; };
    const std::vector<CompCase> comps {
        { "compresor 4:1 -10 auto (C23)", 4, -10, 0.1f, false, tceref::stair_C23, tceref::burst_C23 },
        { "compresor 4:1 -10 rapido (C24)", 4, -10, 0.1f, true, tceref::stair_C24, tceref::burst_C24 },
        { "compresor 2:1 -10 (C25)", 2, -10, 0.1f, true, tceref::stair_C25, nullptr },
        { "compresor infinito umbral 0 (C26)", 100, 0, 0.1f, true, tceref::stair_C26, nullptr },
        { "compresor 4:1 release 1.2 s (C27)", 4, -10, 1.2f, true, tceref::stair_C27, tceref::burst_C27 },
        { "compresor 4:1 umbral -20 (C28)", 4, -20, 0.1f, true, tceref::stair_C28, tceref::burst_C28 },
    };
    Mono burst; addTone (burst, 2.0, -30); addTone (burst, 0.5, -10); addTone (burst, 3.0, -30);
    for (const auto& c : comps)
    {
        Fresh p; setP (*p.p, "c_ratio", c.ratio); setP (*p.p, "c_thr", c.thr); setP (*p.p, "c_rel", c.rel); setP (*p.p, "c_fast", c.fast ? 1.0f : 0.0f);
        const auto y = run (*p.p, stair);
        double es = 0;
        for (int i = 0; i < tceref::nStair; ++i) es = std::max (es, std::abs ((rmsDb (y, i + 0.5, i + 0.95) - rmsDb (stair, i + 0.5, i + 0.95)) - c.stair[i]));
        juce::String info = "estatica max " + juce::String (es, 2) + " dB";
        bool ok = es <= 0.6;
        if (c.burst != nullptr)
        {
            Fresh q; setP (*q.p, "c_ratio", c.ratio); setP (*q.p, "c_thr", c.thr); setP (*q.p, "c_rel", c.rel); setP (*q.p, "c_fast", c.fast ? 1.0f : 0.0f);
            const auto z = run (*q.p, burst);
            double eb = 0;
            for (int k = 0; k < tceref::nBurst; ++k)
            {
                const double t = 2.0 + tceref::burstT[k];
                eb = std::max (eb, std::abs ((rmsDb (z, t - 0.001, t + 0.001) - rmsDb (burst, t - 0.001, t + 0.001)) - c.burst[k]));
            }
            info << ", rafaga max " << juce::String (eb, 2) << " dB";
            ok = ok && eb <= 1.6;
        }
        report (c.name, ok, info);
    }

    // ------------------------------------------------------------- 5. expansor y gates (1 kHz, pasos de 5 dB cada 0.6 s)
    {
        Mono g; for (int i = 0; i < tceref::nGate; ++i) addTone (g, 0.6, tceref::gateLv[i]);
        auto gateRun = [&] (int mode) { Fresh p; setP (*p.p, "g_mode", (float) mode); setP (*p.p, "g_range", 40); setP (*p.p, "g_thr", -20); setP (*p.p, "g_rel", 0.1f); return run (*p.p, g); };
        const auto ye = gateRun (0);
        double ee = 0;
        for (int i = 0; i < tceref::nGate; ++i)
            ee = std::max (ee, std::abs ((rmsDb (ye, i * 0.6 + 0.35, i * 0.6 + 0.58) - rmsDb (g, i * 0.6 + 0.35, i * 0.6 + 0.58)) - tceref::gate_C29[i]));
        report ("expansor 1:2 umbral -20 (C29)", ee <= 1.0, "max " + juce::String (ee, 2) + " dB");
        for (int mode = 1; mode <= 2; ++mode)
        {
            const auto y = gateRun (mode);
            const double* ref = mode == 1 ? tceref::gate_C30 : tceref::gate_C31;
            int bad = 0;
            for (int i = 0; i < tceref::nGate; ++i)
            {
                const double gdb = rmsDb (y, i * 0.6 + 0.35, i * 0.6 + 0.58) - rmsDb (g, i * 0.6 + 0.35, i * 0.6 + 0.58);
                const bool openRef = ref[i] > -1.0, openGot = gdb > -1.0, closedGot = gdb < -40.0;
                if (openRef != openGot || (! openRef && ! closedGot)) ++bad;
            }
            report (mode == 1 ? "gate 1: abre y cierra donde la referencia (C30)" : "gate 2: histeresis como la referencia (C31)", bad == 0,
                    juce::String (bad) + " pasos distintos de 22");
        }
    }

    // ------------------------------------------------------------- 6. estado, presets, HQ y ventana
    {
        TopConsoleEProcessor a; setP (a, "lmf_g", 7.5f); setP (a, "eq_type", 0); setP (a, "g_mode", 2);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        TopConsoleEProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        report ("estado guardado y recuperado", std::abs (b.apvts.getRawParameterValue ("lmf_g")->load() - 7.5f) < 0.01f
                && (int) b.apvts.getRawParameterValue ("eq_type")->load() == 0 && (int) b.apvts.getRawParameterValue ("g_mode")->load() == 2, "ok");
        report ("presets", a.getNumPrograms() >= 10, juce::String (a.getNumPrograms()));
        TopConsoleEProcessor h; setP (h, "hq", 1); setP (h, "line_g", 12); setP (h, "out_trim", -12);
        Mono t; addTone (t, 0.5, -6.0);
        const auto y = run (h, t);
        bool finite = true; for (auto v : y) finite = finite && std::isfinite (v);
        report ("HQ con preamp saturado", finite && h.getLatencySamples() > 0, "latencia " + juce::String (h.getLatencySamples()));
        std::unique_ptr<juce::AudioProcessorEditor> ed (a.createEditor());
        report ("la ventana abre", ed != nullptr && ed->getWidth() > 0, juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight()));
    }
    std::printf (fails == 0 ? "TODO OK (0 fallos)\n" : "FALLOS: %d\n", fails);
    return fails == 0 ? 0 : 1;
}
