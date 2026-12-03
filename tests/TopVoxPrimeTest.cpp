// Pruebas de Top Vox Prime: cada modulo por separado (ENTRADA, LIMPIEZA, GRAFICA + PRE, DE-ESSER, PASIVA, OPTICO,
// DOBLADOR, SALIDA), latencia, fundidos sin clic, robustez, presets, estado, A/B, ventana y costo de CPU.
#include "TopVoxPrimeProcessor.h"
#include "TopVoxPrimeEditor.h"
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-70s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 48000.0, TWO_PI = 6.283185307179586;
static const int BS = 256;
static void setP (TopVoxPrimeProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static float getP (TopVoxPrimeProcessor& p, const juce::String& id) { return p.apvts.getRawParameterValue (id)->load(); }
static float dbAmp (double d) { return (float) std::pow (10.0, d / 20.0); }

struct Run
{
    TopVoxPrimeProcessor& p; std::vector<float> L, R;
    explicit Run (TopVoxPrimeProcessor& pp, double sr = SR) : p (pp) { p.setPlayConfigDetails (2, 2, sr, BS); p.prepareToPlay (sr, BS); }
    template <typename G> void go (double secs, G gen, std::function<void (int)> each = {})
    {
        juce::AudioBuffer<float> b (2, BS);
        const int nb = (int) (secs * SR / BS);
        for (int k = 0; k < nb; ++k)
        {
            if (each) each (k);
            const size_t i0 = L.size();
            for (int i = 0; i < BS; ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, gen ((int) i0 + i, c));
            juce::MidiBuffer m; p.processBlock (b, m);
            for (int i = 0; i < BS; ++i) { L.push_back (b.getSample (0, i)); R.push_back (b.getSample (1, i)); }
        }
    }
};
static double comp (const std::vector<float>& x, double hz, double t0, double t1)
{
    double re = 0, im = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i) { const double w = 0.5 - 0.5 * std::cos (TWO_PI * (i - a) / (b - a)); re += x[(size_t) i] * w * std::cos (TWO_PI * hz * i / SR); im += x[(size_t) i] * w * std::sin (TWO_PI * hz * i / SR); }
    return std::sqrt (re * re + im * im) / (b - a) * 4;
}
static double lvl (const std::vector<float>& x, double hz, double t0, double t1) { return 20 * std::log10 (comp (x, hz, t0, t1) + 1e-15); }
using Setup = std::function<void (TopVoxPrimeProcessor&)>;
static void allOff (TopVoxPrimeProcessor& p) { for (int m = 0; m < tvp::numModules; ++m) setP (p, TopVoxPrimeProcessor::onId (m), 0.0f); }
static Setup only (int module, std::initializer_list<std::pair<juce::String, float>> v)
{
    std::vector<std::pair<juce::String, float>> vv (v);
    return [module, vv] (TopVoxPrimeProcessor& p) { allOff (p); if (module >= 0) setP (p, TopVoxPrimeProcessor::onId (module), 1.0f); for (auto& [id, x] : vv) setP (p, id, x); };
}
static double gainOf (Setup s, double hz, double inDb, double secs = 0.8)
{
    TopVoxPrimeProcessor p; if (s) s (p); Run r (p);
    r.go (secs, [=] (int i, int) { return dbAmp (inDb) * (float) std::sin (TWO_PI * hz * i / SR); });
    return lvl (r.L, hz, secs - 0.35, secs - 0.02) - inDb;
}
static double peakDb (const std::vector<float>& x, double t0)
{
    float m = 0; for (size_t i = (size_t) (t0 * SR); i < x.size(); ++i) m = std::max (m, std::abs (x[i]));
    return 20 * std::log10 (m + 1e-12);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopVoxPrimeProcessor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 0);
        {
            Run r (p);
            juce::Random rnd (7);
            double b0 = 0, b1 = 0;
            r.go (1.5, [&] (int i, int c)
            {
                if (c == 1) return (float) b1;
                const double w = rnd.nextFloat() * 2.0 - 1.0;
                b0 = 0.97 * b0 + 0.03 * w; b1 = 0.6 * b0 + 0.08 * w;          // ruido rosado aproximado + voz
                b1 += 0.25 * std::sin (TWO_PI * 220.0 * i / SR) * (0.6 + 0.4 * std::sin (TWO_PI * 3.0 * i / SR)) + 0.05 * std::sin (TWO_PI * 6500.0 * i / SR);
                return (float) b1;
            });
        }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true); if (argc > 4 && juce::String (argv[4]) == "full") ed->setSize (TopVoxPrimeEditor::W, TopVoxPrimeEditor::H);
        if (auto* te = dynamic_cast<TopVoxPrimeEditor*> (ed.get())) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }

    // ---------------------------------------------------------------- 0. todo apagado = transparente, latencia exacta
    {
        double lo = 1e9, hi = -1e9;
        for (double hz : { 20.0, 50.0, 200.0, 1000.0, 5000.0, 12000.0, 18000.0 }) { const double g = gainOf (only (-1, {}), hz, -12.0); lo = std::min (lo, g); hi = std::max (hi, g); }
        report ("todo apagado: plano 20 Hz - 18 kHz", lo > -0.1 && hi < 0.1, juce::String (lo, 3) + " .. " + juce::String (hi, 3) + " dB");
        TopVoxPrimeProcessor p; allOff (p); Run r (p);
        r.go (0.3, [] (int i, int) { return i == 2000 ? 0.5f : 0.0f; });
        int at = 0; float m = 0; for (size_t i = 0; i < r.L.size(); ++i) if (std::abs (r.L[i]) > m) { m = std::abs (r.L[i]); at = (int) i; }
        report ("latencia informada = retraso real", std::abs ((at - 2000) - p.getLatencySamples()) <= 1, "informada " + juce::String (p.getLatencySamples()) + ", real " + juce::String (at - 2000) + " muestras");
    }
    // ---------------------------------------------------------------- 1. ENTRADA
    report ("ENTRADA +6 dB", std::abs (gainOf (only (tvp::mIn, { { "inGain", 6 } }), 1000, -18) - 6.0) < 0.05, juce::String (gainOf (only (tvp::mIn, { { "inGain", 6 } }), 1000, -18), 3) + " dB");
    {
        TopVoxPrimeProcessor p; only (tvp::mIn, { { "phase", 1 } }) (p); Run r (p);
        r.go (0.5, [] (int i, int) { return 0.3f * (float) std::sin (TWO_PI * 440.0 * i / SR); });
        const int lat = p.getLatencySamples(); double e = 0, s = 0;
        for (int i = 12000; i < 22000; ++i) { const double x = 0.3 * std::sin (TWO_PI * 440.0 * (i - lat) / SR); e += (r.L[(size_t) i] + x) * (r.L[(size_t) i] + x); s += x * x; }
        report ("FASE invertida: la salida cancela la entrada", 10 * std::log10 (e / s) < -60, juce::String (10 * std::log10 (e / s), 1) + " dB");
    }
    // ---------------------------------------------------------------- 2. LIMPIEZA
    {
        const auto s30 = only (tvp::mClean, { { "hpf", 80 }, { "hpfSlope", 3 }, { "boxG", 0 } });
        const double a = gainOf (s30, 80, -12, 1.2), b = gainOf (s30, 40, -12, 1.2), c = gainOf (s30, 1000, -12);
        report ("paso alto 80 Hz 30 dB/oct: -3 dB en 80, -30 dB en 40, 0 en 1 kHz", std::abs (a + 3.01) < 0.4 && std::abs (b + 30.1) < 1.5 && std::abs (c) < 0.05,
                juce::String (a, 2) + " / " + juce::String (b, 1) + " / " + juce::String (c, 3) + " dB");
        const double d12 = gainOf (only (tvp::mClean, { { "hpf", 200 }, { "hpfSlope", 0 }, { "boxG", 0 } }), 100, -12, 1.0);
        const double d48 = gainOf (only (tvp::mClean, { { "hpf", 200 }, { "hpfSlope", 5 }, { "boxG", 0 } }), 100, -12, 1.0);
        report ("pendientes 12 y 48 dB/oct una octava abajo (esperado -12.3 / -48.2)", std::abs (d12 + 12.3) < 0.6 && std::abs (d48 + 48.2) < 2.0, juce::String (d12, 1) + " / " + juce::String (d48, 1) + " dB");
        const double bx = gainOf (only (tvp::mClean, { { "hpf", 20 }, { "boxF", 425 }, { "boxG", -6 }, { "boxQ", 2.2f } }), 425, -12);
        const double bo = gainOf (only (tvp::mClean, { { "hpf", 20 }, { "boxF", 425 }, { "boxG", -6 }, { "boxQ", 2.2f } }), 2000, -12);
        report ("corte de caja -6 dB en 425 Hz (y 2 kHz casi intacto)", std::abs (bx + 6.0) < 0.25 && bo > -0.4, juce::String (bx, 2) + " / " + juce::String (bo, 2) + " dB");
    }
    // ---------------------------------------------------------------- 3. GRAFICA + PRE
    {
        const double g2k = gainOf (only (tvp::mGraph, { { "g7", 6 } }), 2000, -18);
        const double g16 = gainOf (only (tvp::mGraph, { { "g10", 6 } }), 16000, -18);
        const double g31 = gainOf (only (tvp::mGraph, { { "g1", -6 } }), 31.25, -18, 1.2);
        report ("GRAFICA: +6 en 2 kHz, +6 en 16 kHz, -6 en 31 Hz", std::abs (g2k - 6) < 0.3 && std::abs (g16 - 6) < 0.5 && std::abs (g31 + 6) < 0.4,
                juce::String (g2k, 2) + " / " + juce::String (g16, 2) + " / " + juce::String (g31, 2) + " dB");
        // Q proporcional: con +12 la campana es mas angosta que con +3 (relativo a su pico)
        const double n12 = gainOf (only (tvp::mGraph, { { "g7", 12 } }), 1000, -18) / 12.0, n3 = gainOf (only (tvp::mGraph, { { "g7", 3 } }), 1000, -18) / 3.0;
        report ("SOLIDO: Q proporcional (mas angosta al subir mas)", n12 < n3 - 0.05, "una octava abajo: " + juce::String (n12 * 100, 0) + "% vs " + juce::String (n3 * 100, 0) + "% del pico");
        auto harm = [] (int character)
        {
            TopVoxPrimeProcessor p; only (tvp::mGraph, { { "pre", 10 }, { "char", (float) character } }) (p); Run r (p);
            r.go (0.8, [] (int i, int) { return dbAmp (-6) * (float) std::sin (TWO_PI * 500.0 * i / SR); });
            return std::array<double, 3> { lvl (r.L, 500, 0.4, 0.78), lvl (r.L, 1000, 0.4, 0.78), lvl (r.L, 1500, 0.4, 0.78) };
        };
        const auto hv = harm (1), hs = harm (0);
        report ("PRE VALVULA: domina el 2do armonico", hv[1] > hv[2] && hv[1] - hv[0] > -50, "H2 " + juce::String (hv[1] - hv[0], 1) + " dB, H3 " + juce::String (hv[2] - hv[0], 1) + " dB");
        report ("PRE SOLIDO: domina el 3er armonico", hs[2] > hs[1] && hs[2] - hs[0] > -60, "H2 " + juce::String (hs[1] - hs[0], 1) + " dB, H3 " + juce::String (hs[2] - hs[0], 1) + " dB");
        const double lv = gainOf (only (tvp::mGraph, { { "pre", 10 }, { "char", 1 } }), 1000, -24);
        report ("PRE al maximo: volumen compensado (nivel bajo)", std::abs (lv) < 1.0, juce::String (lv, 2) + " dB");
    }
    // ---------------------------------------------------------------- 4. DE-ESSER
    {
        double lo = 1e9, hi = -1e9;
        for (double hz : { 50.0, 1000.0, 3000.0, 4500.0, 6000.0, 9000.0, 12000.0, 16000.0, 20000.0 })
        { const double g = gainOf (only (tvp::mDeess, { { "dsThr", 0 } }), hz, -30.0, 0.6); lo = std::min (lo, g); hi = std::max (hi, g); }
        report ("DE-ESSER sin actuar: suma plana (cruces LR4)", lo > -0.05 && hi < 0.05, juce::String (lo, 3) + " .. " + juce::String (hi, 3) + " dB");
        const auto act = only (tvp::mDeess, { { "dsThr", -40 }, { "dsRatio", 10 }, { "dsRange", 10 } });
        const double s7 = gainOf (act, 7000, -12), s1 = gainOf (act, 1000, -12);
        report ("DE-ESSER: baja la banda de eses (tope RANGO 10 dB) y no toca 1 kHz", s7 < -8.0 && s7 > -10.5 && std::abs (s1) < 0.2, juce::String (s7, 2) + " / " + juce::String (s1, 2) + " dB");
        const double l1 = gainOf (only (tvp::mDeess, { { "dsListen", 1 } }), 1000, -12), l7 = gainOf (only (tvp::mDeess, { { "dsListen", 1 } }), 7000, -12);
        report ("ESCUCHAR: solo se oye la banda de eses", l1 < -24 && std::abs (l7) < 1.0, juce::String (l1, 1) + " / " + juce::String (l7, 2) + " dB");
    }
    // ---------------------------------------------------------------- 5. PASIVA
    {
        double lo = 1e9, hi = -1e9;
        for (double hz : { 40.0, 100.0, 1000.0, 5000.0, 12000.0, 16000.0 }) { const double g = gainOf (only (tvp::mPassive, {}), hz, -18, 1.0); lo = std::min (lo, g); hi = std::max (hi, g); }
        report ("PASIVA en cero: casi plana (como el equipo)", lo > -0.8 && hi < 0.4, juce::String (lo, 2) + " .. " + juce::String (hi, 2) + " dB");
        teq::Settings s; s.lowFreq = 2; s.lowBoost = 10;
        const double lb = gainOf (only (tvp::mPassive, { { "pLowF", 2 }, { "pLowB", 10 } }), 40, -24, 1.2), lbP = teq::responseDb (s, 40);
        teq::Settings h; h.highFreq = 5; h.highBoost = 10; h.bandwidth = 5;
        const double hb = gainOf (only (tvp::mPassive, { { "pHiF", 5 }, { "pHiB", 10 }, { "pBw", 5 } }), 12000, -24), hbP = teq::responseDb (h, 12000);
        report ("PASIVA: subir graves y agudos igual que el circuito del Top EQ-1A", std::abs (lb - lbP) < 1.0 && std::abs (hb - hbP) < 1.5,
                juce::String (lb, 1) + " (circuito " + juce::String (lbP, 1) + ") / " + juce::String (hb, 1) + " (" + juce::String (hbP, 1) + ") dB");
        teq::Settings t; t.lowFreq = 2; t.lowBoost = 10; t.lowAtten = 10;
        const double tr = gainOf (only (tvp::mPassive, { { "pLowF", 2 }, { "pLowB", 10 }, { "pLowA", 10 } }), 550, -24), trP = teq::responseDb (t, 550);
        report ("PASIVA: el truco subir+bajar graves deja el hueco en medios-graves", tr < -2.5 && std::abs (tr - trP) < 1.0, juce::String (tr, 2) + " dB (circuito " + juce::String (trP, 2) + ")");
    }
    // ---------------------------------------------------------------- 6. OPTICO
    {
        const double u = gainOf (only (tvp::mOpto, { { "opPeak", 0 }, { "opGain", 0 } }), 1000, -18, 1.0);
        report ("OPTICO sin reduccion y ganancia 0: unidad", std::abs (u) < 0.3, juce::String (u, 2) + " dB");
        TopVoxPrimeProcessor p; only (tvp::mOpto, { { "opPeak", 70 }, { "opGain", 0 } }) (p); Run r (p);
        std::vector<float> gr;
        r.go (6.0, [] (int i, int) { return i < (int) (2.0 * SR) ? dbAmp (-8) * (float) std::sin (TWO_PI * 1000.0 * i / SR) : dbAmp (-60) * (float) std::sin (TWO_PI * 1000.0 * i / SR); },
              [&] (int) { gr.push_back (p.opGr.load()); });
        const double g0 = gr[(size_t) (1.9 * SR / BS)];
        report ("OPTICO reduccion 70 con -8 dBFS: compresion de voz", g0 > 3 && g0 < 16, juce::String (g0, 1) + " dB");
        // liberacion en dos etapas (se mide con el estado del motor, sin el retenedor del medidor)
        TopVoxPrimeProcessor q; only (tvp::mOpto, { { "opPeak", 70 }, { "opGain", 0 } }) (q); Run rr (q);
        rr.go (2.0, [] (int i, int) { return dbAmp (-8) * (float) std::sin (TWO_PI * 1000.0 * i / SR); });
        const double before = lvl (rr.L, 1000, 1.6, 1.98) + 8.0;
        rr.go (3.0, [] (int i, int) { return dbAmp (-40) * (float) std::sin (TWO_PI * 1000.0 * i / SR); });
        const double at150 = lvl (rr.L, 1000, 2.10, 2.20) + 40.0, at2s = lvl (rr.L, 1000, 4.3, 4.6) + 40.0;
        report ("OPTICO liberacion en dos etapas (rapido al principio, cola lenta)", at150 > 0.5 * before && at2s > at150 && at2s < -0.2 && at2s > -2.5,
                "con -8: " + juce::String (before, 1) + ", 150 ms: " + juce::String (at150, 1) + ", 2.5 s: " + juce::String (at2s, 1) + " dB");
        const double m0 = gainOf (only (tvp::mOpto, { { "opPeak", 90 }, { "opMix", 0 } }), 1000, -8);
        report ("OPTICO MEZCLA 0%: sale la senal sin comprimir", std::abs (m0) < 0.1, juce::String (m0, 3) + " dB");
    }
    // ---------------------------------------------------------------- 7. DOBLADOR
    {
        TopVoxPrimeProcessor p; only (tvp::mDouble, { { "dbWidth", 100 }, { "dbMix", 60 } }) (p); Run r (p);
        juce::Random rnd (3);
        r.go (2.0, [&] (int, int) { static float last = 0; static int cnt = 0; if ((cnt++ & 1) == 0) last = 0.2f * (rnd.nextFloat() * 2 - 1); return last; });
        double sl = 0, sr = 0, slr = 0;
        for (size_t i = (size_t) SR; i < r.L.size(); ++i) { sl += r.L[i] * r.L[i]; sr += r.R[i] * r.R[i]; slr += r.L[i] * r.R[i]; }
        const double corr = slr / std::sqrt (sl * sr);
        report ("DOBLADOR: abre la voz en estereo (L y R distintos)", corr < 0.85 && corr > 0.1, "correlacion " + juce::String (corr, 2));
        const double m0 = gainOf (only (tvp::mDouble, { { "dbMix", 0 } }), 1000, -18);
        report ("DOBLADOR MEZCLA 0: unidad", std::abs (m0) < 0.05, juce::String (m0, 3) + " dB");
    }
    // ---------------------------------------------------------------- 8. SALIDA
    {
        TopVoxPrimeProcessor p; only (tvp::mOut, { { "ceiling", -6 }, { "outGain", 12 } }) (p); Run r (p);
        juce::Random rnd (5);
        r.go (1.0, [&] (int i, int) { return 0.4f * (float) std::sin (TWO_PI * 300.0 * i / SR) + 0.2f * (rnd.nextFloat() * 2 - 1); });
        const double pk = peakDb (r.L, 0.1);
        report ("LIMITADOR: techo exacto (-6 dBFS con +12 dB de empuje)", pk <= -5.999 && pk > -6.6, juce::String (pk, 3) + " dBFS");
        const double g = gainOf (only (tvp::mOut, { { "outGain", 6 }, { "limiter", 0 } }), 1000, -24);
        report ("SALIDA +6 dB sin limitador", std::abs (g - 6.0) < 0.05, juce::String (g, 3) + " dB");
    }
    // ---------------------------------------------------------------- 9. fundidos sin clic
    {
        TopVoxPrimeProcessor p; only (tvp::mIn, { { "inGain", 12 } }) (p); Run r (p);
        r.go (1.0, [] (int i, int) { return 0.2f * (float) std::sin (TWO_PI * 100.0 * i / SR); },
              [&p] (int k) { if (k == 60) setP (p, "on1", 0.0f); if (k == 120) setP (p, "on1", 1.0f); });
        double mx = 0; for (size_t i = 1; i < r.L.size(); ++i) mx = std::max (mx, (double) std::abs (r.L[i] - r.L[i - 1]));
        const double sine = 0.2 * dbAmp (12) * TWO_PI * 100.0 / SR;
        report ("apagar y prender un modulo: sin clic (fundido)", mx < sine * 1.3, "salto max " + juce::String (mx, 4) + " (seno " + juce::String (sine, 4) + ")");
    }
    // ---------------------------------------------------------------- 10. robustez
    {
        TopVoxPrimeProcessor p;
        for (auto& [id, v] : std::vector<std::pair<juce::String, float>> { { "on7", 1 }, { "inGain", 24 }, { "hpf", 500 }, { "boxG", 6 }, { "boxQ", 8 }, { "pre", 10 }, { "char", 1 },
                                                                         { "g1", 12 }, { "g5", 12 }, { "g10", 12 }, { "dsThr", -50 }, { "dsRatio", 10 }, { "pLowB", 10 }, { "pHiB", 10 }, { "pBw", 0 },
                                                                         { "pDrive", 12 }, { "opPeak", 100 }, { "opGain", 30 }, { "opMode", 1 }, { "outGain", 24 }, { "limiter", 0 } })
            setP (p, id, v);
        Run r (p); juce::Random rnd (9);
        r.go (2.0, [&] (int, int) { return rnd.nextFloat() * 2 - 1; });
        bool fin = true; float m = 0; for (auto v : r.L) { fin &= std::isfinite (v); m = std::max (m, std::abs (v)); } for (auto v : r.R) fin &= std::isfinite (v);
        report ("todo al maximo con ruido a 0 dBFS: estable", fin && m <= 4.0f, "pico " + juce::String (m, 2));
    }
    // ---------------------------------------------------------------- 11. presets, estado y A/B
    {
        TopVoxPrimeProcessor p;
        bool ok = p.getNumPrograms() == 14;
        juce::String bad;
        for (int k = 0; k < p.getNumPrograms(); ++k)
        {
            p.setCurrentProgram (k); Run r (p); juce::Random rnd (k + 1); double b0 = 0;
            r.go (0.6, [&] (int i, int) { b0 = 0.95 * b0 + 0.05 * (rnd.nextFloat() * 2 - 1); return (float) (0.4 * b0 + 0.1 * std::sin (TWO_PI * 200.0 * i / SR)); });
            double e = 0; bool fin = true; for (auto v : r.L) { fin &= std::isfinite (v); e += v * v; }
            const double rms = 10 * std::log10 (e / r.L.size() + 1e-20);
            if (! fin || rms < -45 || rms > -3) { ok = false; bad << p.getProgramName (k) << " (" << juce::String (rms, 1) << ") "; }
        }
        report ("14 presets: todos suenan y estables", ok, bad.isEmpty() ? juce::String ("ok") : bad);
        TopVoxPrimeProcessor a; setP (a, "boxF", 610); setP (a, "g8", 4.5f); setP (a, "opMode", 1); setP (a, "on7", 1);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        TopVoxPrimeProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        report ("estado guardado y recuperado", std::abs (getP (b, "boxF") - 610) < 0.5 && std::abs (getP (b, "g8") - 4.5f) < 0.01 && getP (b, "opMode") > 0.5f && getP (b, "on7") > 0.5f, "ok");
        TopVoxPrimeProcessor c; setP (c, "g7", 3); c.switchAB(); setP (c, "g7", -5); const float onB = getP (c, "g7"); c.switchAB(); const float backA = getP (c, "g7"); c.switchAB(); const float backB = getP (c, "g7");
        report ("A/B: cada lado guarda sus ajustes", std::abs (onB + 5) < 0.01 && std::abs (backA - 3) < 0.01 && std::abs (backB + 5) < 0.01,
                "A " + juce::String (backA, 1) + ", B " + juce::String (backB, 1));
    }
    // ---------------------------------------------------------------- 12. CPU y ventana
    {
        TopVoxPrimeProcessor p; p.setCurrentProgram (7); Run r (p);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        r.go (10.0, [] (int i, int c) { return 0.2f * (float) std::sin (TWO_PI * (c ? 330.0 : 220.0) * i / SR); });
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        report ("CPU: 10 s de audio estereo con todo encendido (4x)", ms < 4000.0, juce::String (10000.0 / ms, 1) + "x tiempo real");
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        report ("la ventana abre", ed != nullptr && ed->getWidth() > 0, juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight()));
    }
    std::printf (fails == 0 ? "TODO OK (0 fallos)\n" : "FALLOS: %d\n", fails);
    return fails == 0 ? 0 : 1;
}
