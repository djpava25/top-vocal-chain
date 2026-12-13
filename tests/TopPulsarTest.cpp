// Pruebas de Top Pulsar contra las mediciones publicadas del nivelador optico a valvulas clasico
// (manual del fabricante + 6 unidades reales medidas: 3 originales y 3 reediciones)
#include "TopPulsarProcessor.h"
#include "TopPulsarEditor.h"
#include <cstdio>
#include <functional>

static int fails = 0;
static bool measureOnly = false;
static int only = -1;
static bool sel (int n) { return only < 0 || only == n; }
static void report (const char* n, bool ok, const juce::String& info) { if (! ok && ! measureOnly) ++fails; std::printf ("%-58s %s  %s\n", n, info.toRawUTF8(), measureOnly ? "" : (ok ? "OK" : "FALLO")); }
static const double SR = 48000.0, TWO_PI = 6.283185307179586;
static const int BS = 256;
static void setP (TopPulsarProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static float dbAmp (double d) { return (float) std::pow (10.0, d / 20.0); }

struct Run
{
    TopPulsarProcessor& p; std::vector<float> L, R; std::vector<float> gr;
    explicit Run (TopPulsarProcessor& pp, int chans = 2) : p (pp) { p.setPlayConfigDetails (chans, chans, SR, BS); p.prepareToPlay (SR, BS); }
    template <typename G> void go (double secs, G gen)
    {
        const int chs = p.getTotalNumInputChannels();
        juce::AudioBuffer<float> b (chs, BS);
        const int nb = (int) std::ceil (secs * SR / BS);
        for (int k = 0; k < nb; ++k)
        {
            const size_t i0 = L.size();
            for (int i = 0; i < BS; ++i) for (int c = 0; c < chs; ++c) b.setSample (c, i, gen ((int) i0 + i, c));
            juce::MidiBuffer m; p.processBlock (b, m);
            for (int i = 0; i < BS; ++i) { L.push_back (b.getSample (0, i)); R.push_back (b.getSample (chs > 1 ? 1 : 0, i)); }
            gr.push_back (p.grDb.load());
        }
    }
    double grAt (double t) const { return gr[(size_t) std::min ((int) gr.size() - 1, (int) (t * SR / BS))]; }
};
static std::function<float (int, int)> sine (double hz, float amp) { return [=] (int i, int) { return amp * (float) std::sin (TWO_PI * hz * i / SR); }; }
static double level (const std::vector<float>& x, double hz, double t0, double t1)
{
    double re = 0, im = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i) { const double w = 0.5 - 0.5 * std::cos (TWO_PI * (i - a) / (b - a)); re += x[(size_t) i] * w * std::cos (TWO_PI * hz * i / SR); im += x[(size_t) i] * w * std::sin (TWO_PI * hz * i / SR); }
    return 20 * std::log10 (std::sqrt (re * re + im * im) / (b - a) * 4 + 1e-15);
}
static double harm (const std::vector<float>& x, double hz, int k, double t0, double t1) { return level (x, k * hz, t0, t1) - level (x, hz, t0, t1); }
static double thdPct (const std::vector<float>& x, double hz, double t0, double t1)
{
    double s = 0;
    for (int k = 2; k <= 6 && k * hz < 20000; ++k) s += std::pow (10.0, harm (x, hz, k, t0, t1) / 10.0);
    return std::sqrt (s) * 100.0;
}
using Setup = std::function<void (TopPulsarProcessor&)>;
static Setup knobs (double peak, double gain = 40, bool limit = false, int unit = 0, double emph = 0)
{
    return [=] (TopPulsarProcessor& p) { setP (p, "peak", (float) peak); setP (p, "gain", (float) gain); setP (p, "mode", limit ? 1.0f : 0.0f); setP (p, "unit", (float) unit); setP (p, "emph", (float) emph); };
}
static double steadyGr (const Setup& s, double hz, double inDb, double secs = 3.0, double* outDb = nullptr)
{
    TopPulsarProcessor p; s (p); Run r (p); r.go (secs, sine (hz, dbAmp (inDb)));
    if (outDb) *outDb = level (r.L, hz, secs - 0.5, secs - 0.02);
    return r.grAt (secs - 0.05);
}
// PEAK REDUCTION que da 'target' dB de reduccion con un seno de 1 kHz a 'inDb'
static double peakFor (double target, double inDb, bool limit = false, int unit = 0)
{
    double lo = 0, hi = 100;
    for (int i = 0; i < 18; ++i) { const double m = 0.5 * (lo + hi); (steadyGr (knobs (m, 40, limit, unit), 1000, inDb, 2.5) < target ? lo : hi) = m; }
    return 0.5 * (lo + hi);
}
// metodo del estudio de las 6 unidades: envolvente = maximo movil de 2 ms; estable cuando la derivada queda
// por debajo de frac * (derivada maxima) durante 10 ms
static double settleMs (const std::vector<float>& y, double tStart, double tEnd, double frac)
{
    const int w = (int) (0.002 * SR), a = (int) (tStart * SR), b = (int) (tEnd * SR), step = (int) (0.001 * SR);
    std::vector<double> env;
    for (int i = a; i + w < b; i += step) { double m = 0; for (int j = 0; j < w; ++j) m = std::max (m, (double) std::abs (y[(size_t) (i + j)])); env.push_back (m); }
    double dmax = 0; for (size_t i = 1; i < env.size(); ++i) dmax = std::max (dmax, std::abs (env[i] - env[i - 1]));
    int run = 0;
    for (size_t i = 1; i < env.size(); ++i)
    {
        if (std::abs (env[i] - env[i - 1]) < frac * dmax) { if (++run >= 10) return (double) (i - 10); }
        else run = 0;
    }
    return -1;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopPulsarProcessor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 1);
        { Run r (p); r.go (1.2, [] (int i, int) { return 0.3f * (float) std::sin (TWO_PI * 220.0 * i / SR) * (float) (0.6 + 0.4 * std::sin (TWO_PI * 1.3 * i / SR)); }); }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);
        if (auto* te = dynamic_cast<TopPulsarEditor*> (ed.get())) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }
    measureOnly = argc > 1 && juce::String (argv[1]) == "--measure";
    if (argc > 2) only = juce::String (argv[2]).getIntValue();

    // ---------------------------------------------------------------- 1. ganancia y respuesta sin compresion
    if (sel (1))
    {
        double out; steadyGr (knobs (0), 1000, -18, 0.8, &out);
        report ("Ganancia unidad (GAIN 40, PEAK 0)", std::abs (out + 18.0) < 0.5, juce::String (out + 18.0, 2) + " dB");
        double o100; steadyGr (knobs (0, 100), 1000, -50, 0.8, &o100);
        report ("Ganancia maxima ~40 dB (GAIN 100)", std::abs (o100 + 50.0 - 40.0) < 1.5, juce::String (o100 + 50.0, 2) + " dB");
        auto resp = [] (int unit, double hz) { double o, r; steadyGr (knobs (0, 40, false, unit), 1000, -24, 0.8, &r); steadyGr (knobs (0, 40, false, unit), hz, -24, 1.2, &o); return o - r; };
        const double c30 = resp (0, 30), c20 = resp (0, 20), c15k = resp (0, 15000), c100 = resp (0, 100);
        report ("Clasica: 30 Hz (medido -0.5 dB)", std::abs (c30 + 0.5) < 0.35, juce::String (c30, 2) + " dB");
        report ("Clasica: 20 Hz (medido -2.2 a -2.5 dB)", c20 < -1.8 && c20 > -2.9, juce::String (c20, 2) + " dB");
        report ("Clasica: 100 Hz plano", std::abs (c100) < 0.25, juce::String (c100, 2) + " dB");
        report ("Clasica: 15 kHz plano", std::abs (c15k) < 0.3, juce::String (c15k, 2) + " dB");
        const double o15 = resp (2, 15000), o20 = resp (2, 19500), o30 = resp (2, 30);
        report ("Oscura: 15 kHz (medido -1.1 a -1.25 dB)", o15 < -0.8 && o15 > -1.6, juce::String (o15, 2) + " dB");
        report ("Oscura: 19.5 kHz (medido ~-5.2 a -5.5 dB)", o20 < -4.0 && o20 > -7.0, juce::String (o20, 2) + " dB");
        report ("Oscura: 30 Hz plano", std::abs (o30) < 0.35, juce::String (o30, 2) + " dB");
    }
    // ---------------------------------------------------------------- 2. distorsion sin compresion (manual)
    if (sel (2))
    {
        TopPulsarProcessor p; knobs (0) (p); Run r (p); r.go (1.0, sine (1000, dbAmp (-12)));
        const double t10 = thdPct (r.L, 1000, 0.5, 0.98);
        report ("THD sin GR a +10 dBu (manual < 0.35 %)", t10 < 0.35 && t10 > 0.05, juce::String (t10, 3) + " %");
        TopPulsarProcessor p2; knobs (0) (p2); Run r2 (p2); r2.go (1.0, sine (1000, dbAmp (-6)));
        const double t16 = thdPct (r2.L, 1000, 0.5, 0.98);
        report ("THD sin GR a +16 dBu (manual < 0.75 %)", t16 < 0.75 && t16 > t10, juce::String (t16, 3) + " %");
        report ("  2o armonico domina sin GR", harm (r.L, 1000, 2, 0.5, 0.98) > harm (r.L, 1000, 3, 0.5, 0.98),
                juce::String (harm (r.L, 1000, 2, 0.5, 0.98), 1) + " / " + juce::String (harm (r.L, 1000, 3, 0.5, 0.98), 1) + " dBc");
    }
    // ---------------------------------------------------------------- 3. distorsion con 6 dB de GR a +4 dBu (estudio de 6 unidades)
    struct Target { const char* name; int unit; double h3, tol; };
    if (sel (3))
    for (auto t : { Target { "Clasica", 0, -34.0, 3.0 }, Target { "Limpia", 1, -41.0, 3.0 }, Target { "Oscura", 2, -32.5, 3.0 } })
    {
        const double pk = peakFor (6.0, -18.0, false, t.unit);
        double h3min = 0, h3max = -200, h2max = -200, thdMax = 0;
        for (double hz : { 63.0, 125.0, 250.0, 500.0, 1000.0 })
        {
            TopPulsarProcessor p; knobs (pk, 40, false, t.unit) (p); Run r (p); r.go (3.0, sine (hz, dbAmp (-18)));
            const double h3 = harm (r.L, hz, 3, 2.0, 2.98), h2 = harm (r.L, hz, 2, 2.0, 2.98), th = thdPct (r.L, hz, 2.0, 2.98);
            h3min = std::min (h3min, h3); h3max = std::max (h3max, h3); h2max = std::max (h2max, h2); thdMax = std::max (thdMax, th);
            if (measureOnly) std::printf ("   %s %5.0f Hz: 2o %6.1f  3o %6.1f  THD %.2f %%  (GR %.1f)\n", t.name, hz, h2, h3, th, r.grAt (2.9));
        }
        const juce::String nm = juce::String (t.name) + ": 3er armonico con 6 dB GR";
        report (nm.toRawUTF8(), h3min > t.h3 - t.tol && h3max < t.h3 + t.tol, juce::String (h3min, 1) + " .. " + juce::String (h3max, 1) + " dBc (medido " + juce::String (t.h3, 1) + ")");
        const juce::String n2 = juce::String (t.name) + ": 2o armonico por debajo del 3o";
        report (n2.toRawUTF8(), h2max < h3min - 6.0, juce::String (h2max, 1) + " dBc");
        const juce::String n3 = juce::String (t.name) + ": THD con 6 dB GR (medido 0.8 a 4.2 %)";
        report (n3.toRawUTF8(), thdMax > 0.6 && thdMax < 4.5, juce::String (thdMax, 2) + " %");
    }
    // ---------------------------------------------------------------- 4. curva: relacion en COMPRESS y en LIMIT
    if (sel (4))
    for (int lim = 0; lim < 2; ++lim)
    {
        const double pk = peakFor (3.0, -18.0, lim == 1);
        if (lim == 0) report ("PEAK REDUCTION para 3 dB a -18 dBFS (mitad del recorrido)", pk > 38 && pk < 60, juce::String (pk, 1));
        double prevOut = 0, prevIn = 0; double slopeLo = 0, slopeHi = 0, grMax = 0;
        std::vector<std::pair<double, double>> pts;
        for (double in = -24; in <= 0.01; in += 3)
        {
            double out; const double g = steadyGr (knobs (pk, 40, lim == 1), 1000, in, 2.5, &out);
            pts.push_back ({ in, out }); grMax = std::max (grMax, g);
            if (measureOnly) std::printf ("   %s in %6.1f -> out %6.2f  GR %5.2f\n", lim ? "LIMIT" : "COMP", in, out, g);
            (void) prevOut; (void) prevIn;
        }
        auto slope = [&pts] (double a, double b) { double oa = 0, ob = 0; for (auto& q : pts) { if (std::abs (q.first - a) < 0.1) oa = q.second; if (std::abs (q.first - b) < 0.1) ob = q.second; } return (ob - oa) / (b - a); };
        slopeLo = slope (-15, -6); slopeHi = slope (-6, 0);
        if (lim == 0)
            report ("COMPRESS: relacion entre 3 y 12 dB GR (medido 3:1 a 4:1)", 1.0 / slopeLo > 2.6 && 1.0 / slopeLo < 4.6, juce::String (1.0 / slopeLo, 2) + ":1");
        else
            report ("LIMIT: relacion con compresion fuerte (> 7:1)", 1.0 / slopeHi > 7.0, juce::String (1.0 / slopeHi, 1) + ":1");
    }
    // ---------------------------------------------------------------- 5. tiempos: rafaga del estudio (-18 / -6 / -18 dBFS a 1 kHz)
    if (sel (5))
    {
        const double pk = peakFor (6.0, -18.0);
        TopPulsarProcessor p; knobs (pk) (p); Run r (p);
        r.go (7.0, [] (int i, int) { const double t = i / SR; const double a = (t >= 3.0 && t < 4.0) ? -6.0 : -18.0; return dbAmp (a) * (float) std::sin (TWO_PI * 1000.0 * i / SR); });
        const double att = settleMs (r.L, 3.0, 4.0, 0.01), rel = settleMs (r.L, 4.0, 7.0, 0.001);
        if (measureOnly)
        {
            std::printf ("   GR rafaga:");
            for (double t : { 2.9, 3.01, 3.02, 3.05, 3.1, 3.2, 3.5, 3.95, 4.02, 4.05, 4.1, 4.2, 4.4, 4.8, 5.2, 6.0, 6.9 }) std::printf (" %.2f:%.1f", t, r.grAt (t));
            std::printf ("\n");
        }
        report ("Ataque hasta estabilizar (6 unidades: 33 a 81 ms)", att >= 20 && att <= 85, juce::String (att, 0) + " ms");
        std::printf ("%-58s %s  (informativo: este criterio depende mucho del umbral)\n", "Release hasta estabilizar (6 unidades: 449 a 1670 ms)", (juce::String (rel, 0) + " ms").toRawUTF8());
        const double gEnd = r.grAt (6.9); double t1 = -1;
        for (double t = 4.0; t < 7.0; t += BS / SR) if (r.grAt (t) <= gEnd + 1.0) { t1 = (t - 4.0) * 1000.0; break; }
        report ("Release: a 1 dB del reposo tras la rafaga", t1 >= 120 && t1 <= 700, juce::String (t1, 0) + " ms");
        // ataque medio ~10 ms: el nivel de salida (maximo de 1 ms) recorre el 63 % de su bajada en dB
        const int lat = p.getLatencySamples();
        auto envDb = [&] (double t) { const int a = (int) (t * SR) + lat; double m = 0; for (int j = 0; j < (int) (0.001 * SR); ++j) m = std::max (m, (double) std::abs (r.L[(size_t) (a + j)])); return 20 * std::log10 (m + 1e-12); };
        const double e0 = envDb (3.0), e1 = envDb (3.95);
        double t63 = -1; for (double t = 3.0; t < 3.5; t += 0.0005) if (envDb (t) <= e0 + 0.63 * (e1 - e0)) { t63 = (t - 3.0) * 1000.0; break; }
        report ("Ataque medio (fabricante ~10 ms al 63 %)", t63 >= 6 && t63 <= 16, juce::String (t63, 1) + " ms");
    }
    // ---------------------------------------------------------------- 6. release en dos etapas y memoria
    if (sel (6))
    {
        auto relTimes = [] (double burst, double& half, double& full)
        {
            const double pk = 70.0;
            TopPulsarProcessor p; knobs (pk) (p); Run r (p);
            r.go (1.0 + burst + 8.0, [=] (int i, int) { const double t = i / SR; return (float) ((t >= 1.0 && t < 1.0 + burst) ? dbAmp (-8) : dbAmp (-60)) * (float) std::sin (TWO_PI * 1000.0 * i / SR); });
            const double g0 = r.grAt (1.0 + burst - 0.01);
            half = full = -1;
            for (double t = 1.0 + burst; t < 1.0 + burst + 8.0; t += BS / SR)
            {
                if (half < 0 && r.grAt (t) <= 0.5 * g0) half = (t - 1.0 - burst) * 1000.0;
                if (full < 0 && r.grAt (t) <= 0.5) { full = t - 1.0 - burst; break; }
            }
            if (measureOnly) std::printf ("   rafaga %.2f s: GR %.1f dB, 50%% en %.0f ms, completo en %.2f s\n", burst, g0, half, full);
        };
        double hS, fS, hL, fL; relTimes (0.3, hS, fS); relTimes (6.0, hL, fL);
        report ("Release al 50 % (fabricante ~60 ms)", hS >= 40 && hS <= 120, juce::String (hS, 0) + " ms");
        report ("Release completo tras golpe corto (0.5 a 5 s)", fS >= 0.5 && fS <= 2.6, juce::String (fS, 2) + " s");
        report ("Release completo tras compresion larga (mas lento, <= 5 s)", fL > fS * 1.3 && fL <= 5.0, juce::String (fL, 2) + " s");
    }
    // ---------------------------------------------------------------- 7. controles
    if (sel (7))
    {
        const double gMax = steadyGr (knobs (100), 1000, 0.0, 3.0);
        report ("Reduccion maxima con PEAK 100 y 0 dBFS (hasta 40 dB)", gMax > 25.0 && gMax < 42.0, juce::String (gMax, 1) + " dB");
        const double ga = steadyGr (knobs (60, 20), 1000, -12.0), gb = steadyGr (knobs (60, 80), 1000, -12.0);
        report ("GAIN no cambia la compresion", std::abs (ga - gb) < 0.05, juce::String (ga, 2) + " / " + juce::String (gb, 2) + " dB");
        const double pk = peakFor (4.0, -18.0);
        const double f0 = steadyGr (knobs (pk, 40, false, 0, 0), 10000, -18.0), f1 = steadyGr (knobs (pk, 40, false, 0, 100), 10000, -18.0);
        const double k0 = steadyGr (knobs (pk, 40, false, 0, 0), 1000, -18.0);
        report ("R37 plano: 10 kHz comprime como 1 kHz", std::abs (f0 - k0) < 1.0, juce::String (f0, 2) + " / " + juce::String (k0, 2) + " dB");
        report ("R37 al maximo: los agudos comprimen mas", f1 > f0 + 4.0, juce::String (f1, 2) + " dB");
        // MIX 0 y POWER apagado = senal seca exacta (alineada)
        TopPulsarProcessor p; knobs (70) (p); setP (p, "mix", 0.0f); Run r (p); r.go (0.5, sine (440, 0.5f));
        const int lat = p.getLatencySamples(); double err = 0;
        for (int i = lat + 2000; i < (int) r.L.size(); ++i) err = std::max (err, (double) std::abs (r.L[(size_t) i] - 0.5f * (float) std::sin (TWO_PI * 440 * (i - lat) / SR)));
        report ("MIX 0 = senal original", err < 1e-5, juce::String (err, 7));
        TopPulsarProcessor p2; knobs (70) (p2); setP (p2, "power", 0.0f); Run r2 (p2); r2.go (0.5, sine (440, 0.5f));
        double e2 = 0; for (int i = lat + 2000; i < (int) r2.L.size(); ++i) e2 = std::max (e2, (double) std::abs (r2.L[(size_t) i] - 0.5f * (float) std::sin (TWO_PI * 440 * (i - lat) / SR)));
        report ("POWER apagado = senal original", e2 < 1e-5, juce::String (e2, 7));
        // mono, ruido y valores raros
        TopPulsarProcessor pm; knobs (60) (pm); Run rm (pm, 1); juce::Random rnd (7);
        rm.go (1.0, [&] (int, int) { return rnd.nextFloat() * 2.0f - 1.0f; });
        bool finite = true; for (float v : rm.L) finite = finite && std::isfinite (v);
        report ("Mono con ruido a 0 dBFS: sin valores raros", finite, "");
        // todos los presets cargan y suenan
        bool okP = true;
        for (int i = 0; i < p.getNumPrograms(); ++i)
        {
            TopPulsarProcessor q; q.setCurrentProgram (i); Run rq (q); rq.go (0.4, sine (200, 0.3f));
            for (float v : rq.L) okP = okP && std::isfinite (v) && std::abs (v) < 4.0f;
        }
        report ("Presets cargan sin problemas", okP, juce::String (p.getNumPrograms()) + " presets");
    }
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODAS OK" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
