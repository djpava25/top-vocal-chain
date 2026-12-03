// Pruebas de Top Taller (preamp de valvula + FET + EQ con piezas que se cambian).
// Se mide lo que promete el panel: DRIVE de 10 pasos sin cambio de volumen a 0 VU, BIAS frio/caliente, cada valvula,
// trafo, transistor y resistencia con su caracter, PESO/FOCO en sus frecuencias, el FET (relacion, umbral, tiempos,
// AUTO), MEZCLA sin desfase, robustez, presets, estado y ventana (frente y por dentro).
#include "TopTallerProcessor.h"
#include "TopTallerEditor.h"
#include <cstdio>
#include <cstring>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-64s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 48000.0, TWO_PI = 6.283185307179586;
static const int BS = 256;
static const float VU0 = 0.17782794f;     // pico de un seno a 0 VU (-18 dBFS RMS)
static void setP (TopTallerProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static float dbAmp (double d) { return (float) std::pow (10.0, d / 20.0); }

struct Run
{
    TopTallerProcessor& p; std::vector<float> L, R; std::vector<float> gr;
    explicit Run (TopTallerProcessor& pp, int chans = 2, double sr = SR) : p (pp) { p.setPlayConfigDetails (chans, chans, sr, BS); p.prepareToPlay (sr, BS); }
    template <typename G> void go (double secs, G gen)
    {
        const int chs = p.getTotalNumInputChannels();
        juce::AudioBuffer<float> b (chs, BS);
        const int nb = (int) (secs * SR / BS);
        for (int k = 0; k < nb; ++k)
        {
            const size_t i0 = L.size();
            for (int i = 0; i < BS; ++i) for (int c = 0; c < chs; ++c) b.setSample (c, i, gen ((int) i0 + i, c));
            juce::MidiBuffer m; p.processBlock (b, m);
            for (int i = 0; i < BS; ++i) { L.push_back (b.getSample (0, i)); R.push_back (b.getSample (chs > 1 ? 1 : 0, i)); }
            gr.push_back (p.engine().grDb());
        }
    }
};
static auto sine (double hz, float amp) { return [=] (int i, int) { return amp * (float) std::sin (TWO_PI * hz * i / SR); }; }
static double comp (const std::vector<float>& x, double hz, double t0, double t1)
{
    double re = 0, im = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i) { const double w = 0.5 - 0.5 * std::cos (TWO_PI * (i - a) / (b - a)); re += x[(size_t) i] * w * std::cos (TWO_PI * hz * i / SR); im += x[(size_t) i] * w * std::sin (TWO_PI * hz * i / SR); }
    return std::sqrt (re * re + im * im) / (b - a) * 4;
}
static double level (const std::vector<float>& x, double hz, double t0, double t1) { return 20 * std::log10 (comp (x, hz, t0, t1) + 1e-15); }
static double thdPct (const std::vector<float>& x, double hz, double t0, double t1)
{
    const double f = comp (x, hz, t0, t1); double s = 0;
    for (int k = 2; k <= 9 && k * hz < 20000; ++k) { const double h = comp (x, k * hz, t0, t1) / f; s += h * h; }
    return std::sqrt (s) * 100.0;
}
static double harmDb (const std::vector<float>& x, double hz, int k, double t0, double t1) { return 20 * std::log10 (comp (x, k * hz, t0, t1) / comp (x, hz, t0, t1) + 1e-15); }

using Setup = std::function<void (TopTallerProcessor&)>;
static Setup with (std::initializer_list<std::pair<const char*, float>> v)
{
    std::vector<std::pair<const char*, float>> vv (v);
    return [vv] (TopTallerProcessor& p) { for (auto& [id, x] : vv) setP (p, id, x); };
}
struct Meas { double out = 0, thd = 0, h2 = 0, h3 = 0, gr = 0; std::vector<float> L; };
static Meas measure (Setup s, double hz, float amp, double secs = 1.0)
{
    TopTallerProcessor p; if (s) s (p); Run r (p); r.go (secs, sine (hz, amp));
    Meas m; const double t0 = secs - 0.42, t1 = secs - 0.02;
    m.out = level (r.L, hz, t0, t1); m.thd = thdPct (r.L, hz, t0, t1); m.h2 = harmDb (r.L, hz, 2, t0, t1); m.h3 = harmDb (r.L, hz, 3, t0, t1);
    m.gr = r.gr.back(); m.L = r.L;
    return m;
}
static double ampDb (float a) { return 20 * std::log10 ((double) a); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopTallerProcessor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 2);
        const bool inside = argc > 5 && juce::String (argv[5]) == "dentro";
        p.insideView.store (inside);
        { Run r (p); r.go (1.2, [] (int i, int) { return 0.40f * (float) std::sin (TWO_PI * 220.0 * i / SR) * (float) (0.6 + 0.4 * std::sin (TWO_PI * 1.3 * i / SR)); }); }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true); if (argc > 4 && juce::String (argv[4]) == "full") ed->setSize (TopTallerEditor::W, TopTallerEditor::H);
        if (auto* te = dynamic_cast<TopTallerEditor*> (ed.get())) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }
    const Setup noComp = with ({ { "comp", 0 } });

    // ---------------------------------------------------------------- 1. ganancia y respuesta
    {
        auto m = measure ({}, 1000, dbAmp (-30));
        report ("Ganancia unidad con todo en su lugar (-30 dBFS, debajo del umbral)", std::abs (m.out + 30) < 0.3, juce::String (m.out + 30, 2) + " dB");
        double lo = 1e9, hi = -1e9;
        for (double hz : { 20.0, 40.0, 100.0, 1000.0, 5000.0, 10000.0, 16000.0, 20000.0 })
        { auto q = measure (with ({ { "comp", 0 }, { "core", 0 } }), hz, dbAmp (-30), 0.8); lo = std::min (lo, q.out + 30); hi = std::max (hi, q.out + 30); }
        report ("Respuesta 20 Hz - 20 kHz (trafo NIQUEL, DRIVE 4)", lo > -1.0 && hi < 0.8, juce::String (lo, 2) + " .. " + juce::String (hi, 2) + " dB");
    }
    // ---------------------------------------------------------------- 2. DRIVE de 10 pasos
    {
        double prev = 0; bool mono = true, flat = true; juce::String info;
        double t1 = 0, t10 = 0, worst = 0;
        for (int d = 1; d <= 10; ++d)
        {
            auto m = measure (with ({ { "comp", 0 }, { "drive", (float) d } }), 1000, VU0);
            if (d > 1 && m.thd <= prev) mono = false;
            worst = std::max (worst, std::abs (m.out - ampDb (VU0)));
            if (d == 1) t1 = m.thd; if (d == 10) t10 = m.thd;
            prev = m.thd;
            info << juce::String (m.thd, d < 5 ? 3 : 1) << (d < 10 ? " " : "");
        }
        report ("DRIVE: el color sube en cada paso (THD % a 0 VU)", mono, info);
        report ("DRIVE 1 casi limpio (< 0.1%) y DRIVE 10 saturado (> 10%)", t1 < 0.1 && t10 > 10.0, juce::String (t1, 3) + "% / " + juce::String (t10, 1) + "%");
        flat = worst < 1.0;
        report ("DRIVE no cambia el volumen a 0 VU (todos los pasos)", flat, "max " + juce::String (worst, 2) + " dB");
        auto hot = measure (with ({ { "comp", 0 }, { "drive", 8 } }), 1000, VU0 * 4.0f);
        report ("Con DRIVE alto los picos se aplastan (+12 dB entran, salen menos)", hot.out - ampDb (VU0 * 4.0f) < -1.0, juce::String (hot.out - ampDb (VU0 * 4.0f), 2) + " dB");
    }
    // ---------------------------------------------------------------- 3. BIAS, valvulas, trafos, nivel de operacion
    {
        auto c = measure (with ({ { "comp", 0 }, { "drive", 5 }, { "bias", -10 } }), 1000, VU0);
        auto m = measure (with ({ { "comp", 0 }, { "drive", 5 } }), 1000, VU0);
        auto h = measure (with ({ { "comp", 0 }, { "drive", 5 }, { "bias", 10 } }), 1000, VU0);
        report ("BIAS FRIO: el 2do armonico baja mucho", c.h2 < m.h2 - 15.0, juce::String (m.h2, 1) + " -> " + juce::String (c.h2, 1) + " dB");
        report ("BIAS CALIENTE: el 2do armonico sube", h.h2 > m.h2 + 4.0, juce::String (m.h2, 1) + " -> " + juce::String (h.h2, 1) + " dB");
        double lo, hi; { auto a = measure (with ({ { "comp", 0 }, { "bias", -10 } }), 60, dbAmp (-30)), b = measure (with ({ { "comp", 0 }, { "bias", 10 } }), 60, dbAmp (-30)); lo = a.out - b.out; }
        { auto a = measure (with ({ { "comp", 0 }, { "bias", -10 } }), 10000, dbAmp (-30)), b = measure (with ({ { "comp", 0 }, { "bias", 10 } }), 10000, dbAmp (-30)); hi = b.out - a.out; }
        report ("BIAS: FRIO da mas graves, CALIENTE mas punta", lo > 1.5 && hi > 1.2, "graves +" + juce::String (lo, 1) + " / punta +" + juce::String (hi, 1) + " dB");
        double th[3];
        for (int t = 0; t < 3; ++t) th[t] = measure (with ({ { "comp", 0 }, { "drive", 6 }, { "tube", (float) t } }), 1000, VU0).h2;
        report ("Valvulas: ECC83 mas 2do que 12AX7; 5751 la mas limpia", th[1] > th[0] + 0.5 && th[2] < th[0] - 3.0,
                "12AX7 " + juce::String (th[0], 1) + " / ECC83 " + juce::String (th[1], 1) + " / 5751 " + juce::String (th[2], 1) + " dB");
        double cr[3], cr1k[3];
        for (int t = 0; t < 3; ++t)
        {
            cr[t] = measure (with ({ { "comp", 0 }, { "drive", 1 }, { "core", (float) t } }), 40, dbAmp (-3)).h3;
            cr1k[t] = measure (with ({ { "comp", 0 }, { "drive", 1 }, { "core", (float) t } }), 2000, dbAmp (-3)).thd;
        }
        report ("Trafos: en graves NIQUEL < ACERO < HIERRO (3ro a 40 Hz)", cr[0] < cr[1] - 3.0 && cr[1] < cr[2] - 3.0,
                juce::String (cr[0], 1) + " / " + juce::String (cr[1], 1) + " / " + juce::String (cr[2], 1) + " dB");
        report ("Trafos: en agudos casi no cambian el color (HIERRO - NIQUEL a 2 kHz)", std::abs (cr1k[2] - cr1k[0]) < 0.03, juce::String (cr1k[0], 3) + " / " + juce::String (cr1k[2], 3) + "%");
        auto o0 = measure (with ({ { "comp", 0 }, { "drive", 4 } }), 100, VU0), o12 = measure (with ({ { "comp", 0 }, { "drive", 4 }, { "oplevel", 12 } }), 100, VU0);
        report ("NIVEL DE OPERACION +12: mas color", o12.thd > 3.0 * o0.thd, juce::String (o0.thd, 2) + "% -> " + juce::String (o12.thd, 2) + "%");
        report ("NIVEL DE OPERACION: devuelve el volumen (+-1.5 dB)", std::abs (o12.out - o0.out) < 1.5, juce::String (o12.out - o0.out, 2) + " dB");
    }
    // ---------------------------------------------------------------- 4. EQ PESO / FOCO
    {
        auto g = [] (Setup s, double hz) { return measure (s, hz, dbAmp (-30), 0.8).out + 30; };
        const double b63 = g (with ({ { "comp", 0 }, { "core", 0 }, { "weight", 9 } }), 25) - g (with ({ { "comp", 0 }, { "core", 0 } }), 25);
        const double b171lo = g (with ({ { "comp", 0 }, { "core", 0 }, { "weight", 9 }, { "weight_hz", 1 } }), 171) - g (with ({ { "comp", 0 }, { "core", 0 } }), 171);
        const double b63at171 = g (with ({ { "comp", 0 }, { "core", 0 }, { "weight", 9 } }), 171) - g (with ({ { "comp", 0 }, { "core", 0 } }), 171);
        report ("PESO +9 en 63 Hz: +8 dB abajo del todo", b63 > 7.5 && b63 < 9.5, juce::String (b63, 2) + " dB a 25 Hz");
        report ("PESO en 171 Hz llega mas arriba que en 63 Hz", b171lo > b63at171 + 2.5, juce::String (b63at171, 1) + " -> " + juce::String (b171lo, 1) + " dB a 171 Hz");
        const double f16 = g (with ({ { "comp", 0 }, { "core", 0 }, { "focus", 9 } }), 1600) - g (with ({ { "comp", 0 }, { "core", 0 } }), 1600);
        const double f24 = g (with ({ { "comp", 0 }, { "core", 0 }, { "focus", -9 }, { "focus_hz", 1 } }), 2400) - g (with ({ { "comp", 0 }, { "core", 0 } }), 2400);
        report ("FOCO +9 en 1.6 kHz / -9 en 2.4 kHz", std::abs (f16 - 9.0) < 0.6 && std::abs (f24 + 9.0) < 0.6, juce::String (f16, 2) + " / " + juce::String (f24, 2) + " dB");
    }
    // ---------------------------------------------------------------- 5. compresor FET
    {
        const Setup base = with ({ { "drive", 1 }, { "auto", 0 }, { "threshold", -20 }, { "attack", 1 }, { "release", 300 } });
        juce::String info; bool ok = true;
        for (float r : { 2.0f, 4.0f, 8.0f, 20.0f })
        {
            auto m = measure ([&] (TopTallerProcessor& p) { base (p); setP (p, "ratio", r); setP (p, "fet", 2); }, 1000, dbAmp (-5));
            const double expect = 15.0 * (1.0 - 1.0 / r) + 3.0;      // el pico esta 3 dB sobre el valor medido por el detector
            const double got = -(m.out + 5.0);
            if (got < expect - 5.0 || got > expect + 2.0) ok = false;
            info << juce::String (r, 0) << ":1 " << juce::String (got, 1) << "  ";
        }
        report ("RELACION: la reduccion sigue a 2:1 ... 20:1 (pico 15 dB sobre el umbral)", ok, info);
        auto below = measure (base, 1000, dbAmp (-30));
        report ("Debajo del umbral no comprime", below.gr < 0.3, juce::String (below.gr, 2) + " dB");
        auto off = measure ([&] (TopTallerProcessor& p) { base (p); setP (p, "comp", 0); }, 1000, dbAmp (-5));
        report ("COMPRESOR apagado: sin reduccion (la valvula sigue)", off.gr < 0.01 && std::abs (off.out + 5.0) < 0.8, juce::String (off.out + 5.0, 2) + " dB");
        auto au = measure ([&] (TopTallerProcessor& p) { base (p); setP (p, "auto", 1); }, 1000, dbAmp (-5), 2.0);
        report ("AUTO recupera el volumen (+-3 dB)", std::abs (au.out + 5.0) < 3.0, juce::String (au.out + 5.0, 2) + " dB");
        auto mk = measure ([&] (TopTallerProcessor& p) { base (p); setP (p, "makeup", 6); }, 1000, dbAmp (-5));
        auto mk0 = measure (base, 1000, dbAmp (-5));
        report ("GANANCIA +6 dB", std::abs (mk.out - mk0.out - 6.0) < 0.3, juce::String (mk.out - mk0.out, 2) + " dB");
        // tiempos: golpe de 5 ms, ATAQUE rapido lo agarra, lento lo deja pasar
        auto attackGr = [&] (float att)
        {
            TopTallerProcessor p; base (p); setP (p, "attack", att); setP (p, "ratio", 8);
            ttl::Engine e; e.prepare (192000.0, 1); e.set (p.settings(), true);
            double mx = 0;
            for (int i = 0; i < (int) (0.005 * 192000.0); ++i) { double v[2] = { 0.5 * std::sin (TWO_PI * 1000.0 * i / 192000.0), 0 }; e.process (v); mx = std::max (mx, e.grDb()); }
            return mx;
        };
        const double fast = attackGr (0.1f), slow = attackGr (100.0f);
        report ("ATAQUE 0.1 ms agarra un golpe de 5 ms; 100 ms casi no", fast > 10.0 && slow < 2.0, juce::String (fast, 1) + " / " + juce::String (slow, 1) + " dB");
        auto releaseTime = [&] (float rel, double holdSecs, int res)
        {
            TopTallerProcessor p; base (p); setP (p, "release", rel); setP (p, "ratio", 8); setP (p, "res", (float) res);
            ttl::Engine e; const double fs = 192000.0; e.prepare (fs, 1); e.set (p.settings(), true);
            int i = 0;
            for (; i < (int) (holdSecs * fs); ++i) { double v[2] = { 0.5 * std::sin (TWO_PI * 1000.0 * i / fs), 0 }; e.process (v); }
            const double g0 = e.grDb();
            for (int j = 0; j < (int) (3.0 * fs); ++j) { double v[2] = { 0.0, 0 }; e.process (v); if (e.grDb() < g0 * 0.3679) return j / fs; }
            return 9.0;
        };
        const double r50 = releaseTime (50, 2.0, 0), r500 = releaseTime (500, 2.0, 0);
        report ("SOLTADO 50 ms vs 500 ms (constante de tiempo)", r50 > 0.02 && r50 < 0.12 && r500 > 0.25 && r500 < 1.0, juce::String (r50 * 1000, 0) + " / " + juce::String (r500 * 1000, 0) + " ms");
        const double shortHit = releaseTime (300, 0.05, 0), longHold = releaseTime (300, 3.0, 0);
        report ("SOLTADO depende del programa (golpe suelto mas rapido)", shortHit < longHold * 0.8, juce::String (shortHit * 1000, 0) + " / " + juce::String (longHold * 1000, 0) + " ms");
        const double rMet = releaseTime (300, 2.0, 0), rComp = releaseTime (300, 2.0, 2);
        report ("CARBON COMPRIMIDO suelta mas lento que METALICA", rComp > rMet * 1.12, juce::String (rMet * 1000, 0) + " / " + juce::String (rComp * 1000, 0) + " ms");
        // caracter del transistor y las resistencias con ~10 dB de reduccion
        double ft[3];
        for (int f = 0; f < 3; ++f) ft[f] = measure ([&] (TopTallerProcessor& p) { base (p); setP (p, "ratio", 6); setP (p, "fet", (float) f); setP (p, "release", 400); }, 1000, dbAmp (-6)).thd;
        report ("Transistor: SUAVE < CLASICO < DURO (THD comprimiendo)", ft[0] < ft[1] && ft[1] < ft[2], juce::String (ft[0], 3) + " / " + juce::String (ft[1], 3) + " / " + juce::String (ft[2], 3) + "%");
        double rt[3];
        for (int r = 0; r < 3; ++r) rt[r] = measure ([&] (TopTallerProcessor& p) { base (p); setP (p, "ratio", 6); setP (p, "res", (float) r); setP (p, "release", 400); }, 1000, dbAmp (-6)).thd;
        report ("Resistencias: METALICA < CARBON < COMPRIMIDO (THD)", rt[0] < rt[1] && rt[1] < rt[2], juce::String (rt[0], 3) + " / " + juce::String (rt[1], 3) + " / " + juce::String (rt[2], 3) + "%");
        auto kneeGr = [&] (int f) { return measure ([&] (TopTallerProcessor& p) { base (p); setP (p, "ratio", 8); setP (p, "fet", (float) f); }, 1000, dbAmp (-22)).gr; };
        const double kS = kneeGr (0), kH = kneeGr (2);
        report ("SUAVE empieza antes (rodilla ancha) que DURO", kS > kH + 0.5, juce::String (kS, 2) + " / " + juce::String (kH, 2) + " dB");
    }
    // ---------------------------------------------------------------- 6. mezcla, robustez, presets, estado y ventana
    {
        TopTallerProcessor p; with ({ { "drive", 9 }, { "threshold", -30 }, { "ratio", 20 }, { "mix", 0 } }) (p); Run r (p);
        r.go (0.5, [] (int i, int) { return 0.5f * (float) std::sin (TWO_PI * 330.0 * i / SR); });
        const int lat = p.getLatencySamples(); double mx = 0;
        for (size_t i = 12000; i < r.L.size(); ++i) mx = std::max (mx, (double) std::abs (r.L[i] - 0.5f * (float) std::sin (TWO_PI * 330.0 * ((double) i - lat) / SR)));
        report ("MEZCLA 0 = senal seca exacta (sin desfase)", mx < 1.0e-5, juce::String (mx, 7) + "  (latencia " + juce::String (lat) + ")");
    }
    {
        { TopTallerProcessor p; juce::AudioBuffer<float> b (2, 512); b.clear(); juce::MidiBuffer m; p.processBlock (b, m); report ("Procesar antes de preparar no se cae", true, ""); }
        bool finite = true; juce::Random rnd (11);
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (int chans : { 1, 2 })
            {
                TopTallerProcessor p; p.setPlayConfigDetails (chans, chans, sr, 512); p.prepareToPlay (sr, 512);
                for (int blk = 0; blk < 240; ++blk)
                {
                    if (blk % 7 == 0) for (auto* prm : p.getParameters()) prm->setValueNotifyingHost (rnd.nextFloat());
                    if (blk % 11 == 0) for (auto* prm : p.getParameters()) prm->setValueNotifyingHost (rnd.nextBool() ? 0.0f : 1.0f);
                    const int n = blk % 50 == 0 ? 4096 : 1 + rnd.nextInt (700);
                    juce::AudioBuffer<float> b (chans, n);
                    for (int c = 0; c < chans; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, (rnd.nextFloat() - 0.5f) * (blk % 13 == 0 ? 8.0f : 1.0f));
                    juce::MidiBuffer m; p.processBlock (b, m);
                    for (int c = 0; c < chans; ++c) for (int i = 0; i < n; ++i)
                        if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 10.0f)
                        { if (finite) std::printf ("   (sr %.0f ch %d bloque %d: %g)\n", sr, chans, blk, (double) b.getSample (c, i)); finite = false; }
                }
            }
        report ("Ruido, parametros al azar y extremos, todas las frecuencias y bloques", finite, "");
        bool presOk = true; juce::String bad;
        TopTallerProcessor pp;
        for (int i = 0; i < pp.getNumPrograms(); ++i)
        {
            TopTallerProcessor p; p.setCurrentProgram (i); Run r (p);
            r.go (1.0, [] (int k, int) { return 0.3f * (float) std::sin (TWO_PI * 200.0 * k / SR) * (float) (0.5 + 0.5 * std::sin (TWO_PI * 2.0 * k / SR)); });
            float pk = 0; for (float v : r.L) pk = std::max (pk, std::abs (v));
            if (! std::isfinite (pk) || pk > 1.6f || pk < 0.05f) { presOk = false; bad << p.getProgramName (i) << " (" << juce::String (pk, 2) << ") "; }
        }
        report (("Los " + juce::String (pp.getNumPrograms()) + " presets suenan con nivel sano").toRawUTF8(), presOk, bad);
        TopTallerProcessor a; with ({ { "drive", 7 }, { "bias", -3.5f }, { "tube", 2 }, { "core", 2 }, { "fet", 0 }, { "res", 2 }, { "weight_hz", 1 }, { "oplevel", 5 }, { "mix", 37 } }) (a);
        a.insideView.store (true);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        TopTallerProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = true; for (int i = 0; i < a.getParameters().size(); ++i) if (std::abs (a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()) > 1e-4f) same = false;
        report ("Guardar y abrir el proyecto deja todo igual (piezas y vista incluidas)", same && b.insideView.load(), "");
        for (bool in : { false, true })
        {
            TopTallerProcessor p; p.insideView.store (in); Run r (p);
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            if (auto* te = dynamic_cast<TopTallerEditor*> (ed.get())) { te->tickNow(); te->getContent().setInside (! in); te->tickNow(); }
            report (in ? "La ventana se abre por dentro y se cierra la tapa" : "La ventana se abre de frente y se abre la tapa", ed != nullptr && p.insideView.load() == ! in, "");
        }
    }
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODO OK" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
