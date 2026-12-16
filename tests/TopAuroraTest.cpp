// Pruebas de Top Aurora (realzador dinamico multibanda de AnalogHM, calibrado con mediciones de una referencia)
#include "TopAuroraProcessor.h"
#include "TopAuroraEditor.h"
#include <cstdio>
#include <functional>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-62s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static double SR = 48000.0;
static const double TWO_PI = 6.283185307179586;
static const int BS = 256;
static void setP (TopAuroraProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static float dbAmp (double d) { return (float) std::pow (10.0, d / 20.0); }

struct Run
{
    TopAuroraProcessor& p; std::vector<float> L, R; std::vector<float> gr;
    explicit Run (TopAuroraProcessor& pp, int chans = 2) : p (pp) { p.setPlayConfigDetails (chans, chans, SR, BS); p.prepareToPlay (SR, BS); }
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
};
static std::function<float (int, int)> sine (double hz, float amp) { return [=] (int i, int) { return amp * (float) std::sin (TWO_PI * hz * i / SR); }; }
static double level (const std::vector<float>& x, double hz, double t0, double t1)
{
    double re = 0, im = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i) { const double w = 0.5 - 0.5 * std::cos (TWO_PI * (i - a) / (b - a)); re += x[(size_t) i] * w * std::cos (TWO_PI * hz * i / SR); im += x[(size_t) i] * w * std::sin (TWO_PI * hz * i / SR); }
    return 20 * std::log10 (std::sqrt (re * re + im * im) / (b - a) * 4 + 1e-15);
}
static double rmsDb (const std::vector<float>& x, double t0, double t1)
{
    double s = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i) s += (double) x[(size_t) i] * x[(size_t) i];
    return 10 * std::log10 (s / (b - a) + 1e-30);
}
static double thdPct (const std::vector<float>& x, double hz, double t0, double t1)
{
    double s = 0; const double f = level (x, hz, t0, t1);
    for (int k = 2; k <= 6 && k * hz < 20000; ++k) s += std::pow (10.0, (level (x, k * hz, t0, t1) - f) / 10.0);
    return std::sqrt (s) * 100.0;
}
// "musica" de prueba: ruido rosa aproximado (filtro de Kellet) con un poco de dinamica, nivel ~-18 dBFS RMS
struct Pink
{
    juce::Random r { 77 }; double b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;
    float next()
    {
        const double w = r.nextFloat() * 2.0 - 1.0;
        b0 = 0.99886 * b0 + w * 0.0555179; b1 = 0.99332 * b1 + w * 0.0750759; b2 = 0.96900 * b2 + w * 0.1538520;
        b3 = 0.86650 * b3 + w * 0.3104856; b4 = 0.55000 * b4 + w * 0.5329522; b5 = -0.7616 * b5 - w * 0.0168980;
        const double y = b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362; b6 = w * 0.115926;
        return (float) (y * 0.11 * 0.5);
    }
};
static std::vector<float> music (double secs, double dynDb)
{
    Pink pk; std::vector<float> v ((size_t) (secs * SR));
    for (size_t i = 0; i < v.size(); ++i)
    {
        const double env = std::pow (10.0, dynDb / 20.0 * std::sin (TWO_PI * 0.7 * (double) i / SR));
        v[i] = (float) (pk.next() * env);
    }
    return v;
}
using Setup = std::function<void (TopAuroraProcessor&)>;
static Setup cfg (int mode, float amount, float mix, int sc = 0)
{
    return [=] (TopAuroraProcessor& p) { setP (p, "mode", (float) mode); setP (p, "amount", amount); setP (p, "mix", mix); setP (p, "sc", (float) sc); };
}
static double toneOut (const Setup& s, double hz, double inDb, double secs = 1.2)
{
    TopAuroraProcessor p; s (p); Run r (p); r.go (secs, sine (hz, dbAmp (inDb)));
    return level (r.L, hz, secs - 0.5, secs - 0.02) - inDb;     // ganancia en dB
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopAuroraProcessor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 4);
        auto m = music (1.5, 8.0);
        { Run r (p); r.go (1.5, [&] (int i, int) { return m[(size_t) i]; }); }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        const int w = argc > 4 ? juce::String (argv[4]).getIntValue() : TopAuroraEditor::W;
        ed->setSize (w, w * TopAuroraEditor::H / TopAuroraEditor::W);
        ed->setVisible (true);
        if (auto* te = dynamic_cast<TopAuroraEditor*> (ed.get())) for (int i = 0; i < 40; ++i) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }

    // 1. con MEZCLA en 0 no cambia nada
    {
        double worst = 0;
        for (double hz : { 60.0, 120.0, 1000.0, 3000.0, 6000.0, 9000.0, 14000.0 })
            worst = std::max (worst, std::abs (toneOut (cfg (0, 10, 0), hz, -20)));
        report ("1. REALCE con MEZCLA 0: respuesta plana (60 Hz a 14 kHz)", worst < 0.05, juce::String (worst, 3) + " dB max");
    }
    // 2. REALCE al centro igual a la referencia medida (seno de 1 kHz, valores de la referencia entre parentesis)
    {
        const double q = toneOut (cfg (0, 5, 100), 1000, -70), m = toneOut (cfg (0, 5, 100), 1000, -22), l = toneOut (cfg (0, 5, 100), 1000, -10);
        report ("2. REALCE centro: -70 / -22 / -10 dBFS (8.6 / 1.4 / -14.9 dB)", std::abs (q - 8.6) < 1.0 && std::abs (m - 1.4) < 1.5 && std::abs (l + 14.9) < 1.5,
                juce::String (q, 1) + " / " + juce::String (m, 1) + " / " + juce::String (l, 1) + " dB");
        const double h = toneOut (cfg (0, 5, 100), 12000, -70);
        report ("   REALCE centro: 12 kHz bajito (13.0 dB)", std::abs (h - 13.0) < 1.0, juce::String (h, 1) + " dB");
        { TopAuroraProcessor p; cfg (0, 5, 100) (p); Run r (p); r.go (1.0, sine (1000, dbAmp (-60)));
          report ("   medidor marca el realce (8 a 13 dB con lo bajito)", r.gr.back() > 8.0f && r.gr.back() < 13.0f, "+" + juce::String (r.gr.back(), 1) + " dB"); }
        auto gap = [] (float a) { return toneOut (cfg (0, a, 100), 1000, -50) - toneOut (cfg (0, a, 100), 1000, -10); };
        const double g2 = gap (2.5f), g10 = gap (10);
        report ("   mas CANTIDAD = mas diferencia entre -50 y -10 dBFS", g10 - g2 > 6.0, juce::String (g2, 1) + " -> " + juce::String (g10, 1) + " dB");
    }
    // 3. REALCE: casi sin distorsion
    {
        TopAuroraProcessor p; cfg (0, 5, 100) (p); Run r (p); r.go (1.2, sine (1000, dbAmp (-30)));
        const double t = thdPct (r.L, 1000, 0.6, 1.18);
        report ("3. REALCE: distorsion con seno de 1 kHz a -30 dBFS < 1 %", t < 1.0, juce::String (t, 3) + " %");
    }
    // 4. LIMPIA: lo bajito baja, lo fuerte pasa
    {
        const double q = toneOut (cfg (1, 5, 100), 1000, -60), l = toneOut (cfg (1, 5, 100), 1000, -4);
        report ("4. LIMPIA centro: -60 / -4 dBFS (-9.6 / +1.3 dB)", std::abs (q + 9.6) < 1.0 && std::abs (l - 1.3) < 1.0, juce::String (q, 1) + " / " + juce::String (l, 1) + " dB");
        const double z = toneOut (cfg (1, 5, 0), 1000, -60);
        report ("   LIMPIA con MEZCLA 0: no procesa", std::abs (z) < 0.05, juce::String (z, 3) + " dB");
    }
    // 5. AIRE: solo la parte lateral de medios altos y agudos
    {
        const double lo = toneOut (cfg (2, 5, 100), 80, -50), hi = toneOut (cfg (2, 5, 100), 5000, -50);
        report ("5. AIRE al 100 %: 80 Hz casi nada, 5 kHz bajito +15.7 dB", lo < -40.0 && std::abs (hi - 15.7) < 1.0, juce::String (lo, 1) + " / " + juce::String (hi, 1) + " dB");
        const double m20 = toneOut (cfg (2, 5, 20), 80, -50);
        report ("   AIRE al 20 %: los graves pasan (-1.9 dB)", std::abs (m20 + 1.9) < 0.3, juce::String (m20, 2) + " dB");
    }
    // 6. APLASTA: 4:1 con su ganancia automatica, y variable mas fuerte
    {
        const double q = toneOut (cfg (3, 5, 100), 1000, -60), l = toneOut (cfg (3, 5, 100), 1000, -4);
        report ("6. APLASTA centro: -60 / -4 dBFS (+6.7 / -8.7 dB)", std::abs (q - 6.7) < 1.0 && std::abs (l + 8.7) < 1.0, juce::String (q, 1) + " / " + juce::String (l, 1) + " dB");
        const double v = toneOut ([] (TopAuroraProcessor& p) { cfg (3, 5, 100) (p); setP (p, "ratio", 2); }, 1000, -4);
        report ("   APLASTA variable: baja mas que 4:1", v < l - 0.8, juce::String (v, 1) + " dB");
        TopAuroraProcessor p; cfg (3, 8, 100) (p); Run r (p); r.go (1.0, sine (1000, dbAmp (-6)));
        report ("   medidor marca la reduccion", r.gr.back() > 6.0f, juce::String (r.gr.back(), 1) + " dB");
    }
    // 7. COMPUERTA: cierra debajo de su umbral; con MEZCLA 0 no comprime
    {
        const double closed = toneOut (cfg (4, 5, 0), 1000, -34), open = toneOut (cfg (4, 5, 0), 1000, -16);
        report ("7. COMPUERTA centro: -34 dBFS cerrada, -16 abierta", closed < -80.0 && std::abs (open) < 0.1, juce::String (closed, 0) + " / " + juce::String (open, 2) + " dB");
        TopAuroraProcessor p; cfg (4, 5, 70) (p); Run r (p);
        r.go (2.0, [] (int i, int) { const double t = i / SR; return (float) std::sin (TWO_PI * 200 * t) * (t < 0.6 ? dbAmp (-10) : dbAmp (-75)); });
        const double tail = rmsDb (r.L, 1.4, 1.95), in = 20 * std::log10 (dbAmp (-75) / std::sqrt (2.0));
        report ("   COMPUERTA: la cola de -75 dBFS queda cortada (> 40 dB menos)", in - tail > 40, juce::String (in - tail, 1) + " dB");
    }
    // 8. filtro del detector
    {
        const double off = toneOut (cfg (0, 5, 100, 0), 80, -16), cut = toneOut (cfg (0, 5, 100, 1), 80, -16);
        report ("8. 150 Hz: un bajo de 80 Hz a -16 dBFS casi no se frena (-2.6 -> 7.0 dB)", std::abs (off + 2.6) < 1.5 && std::abs (cut - 7.0) < 1.5, juce::String (off, 1) + " -> " + juce::String (cut, 1) + " dB");
        aurora::ScFilter f; f.mode = 2; f.prepare (48000);
        const double s1 = 20 * std::log10 (f.response (48000, 3000) / f.response (48000, 300));
        report ("   INCLINA: +10 dB por decada (+3 dB/oct) de 300 Hz a 3 kHz", std::abs (s1 - 10) < 1.5, juce::String (s1, 1) + " dB");
        report ("   INCLINA: 0 dB en el pivote medido", std::abs (20 * std::log10 (f.response (48000, aurora::cal::tiltPivot))) < 0.05, "");
    }
    // 9. la CANTIDAD mueve el punto de trabajo como la referencia (bajito: 0 / 4.3 / 8.6 / 17.4 dB)
    {
        const double want[] { -0.1, 4.3, 8.6, 17.4 }; const float am[] { 0.0f, 2.5f, 5.0f, 10.0f };
        double worst = 0; juce::String info;
        for (int i = 0; i < 4; ++i) { const double g = toneOut (cfg (0, am[i], 100), 1000, -70); worst = std::max (worst, std::abs (g - want[i])); info << juce::String (g, 1) << " "; }
        report ("9. CANTIDAD 0 / 2.5 / 5 / 10: realce de lo bajito", worst < 1.0, info + "dB");
    }
    // 10. enlace estereo
    {
        auto right = [] (bool link) { TopAuroraProcessor p; cfg (3, 8, 100) (p); setP (p, "link", link ? 1.0f : 0.0f); Run r (p);
            r.go (1.0, [] (int i, int c) { return c == 0 ? dbAmp (-3) * (float) std::sin (TWO_PI * 300 * i / SR) : dbAmp (-50) * (float) std::sin (TWO_PI * 700 * i / SR); });
            return level (r.R, 700, 0.5, 0.98); };
        const double on = right (true), off = right (false);
        report ("10. ENLACE L/R: el lado quieto baja junto con el fuerte", off - on > 6.0, juce::String (off - on, 1) + " dB");
    }
    // 11. POWER apagado = senal intacta
    {
        TopAuroraProcessor p; cfg (0, 10, 100) (p); setP (p, "power", 0); Run r (p);
        r.go (0.5, sine (1000, dbAmp (-40)));
        double e = 0; for (size_t i = 0; i < r.L.size(); ++i) e = std::max (e, std::abs ((double) r.L[i] - dbAmp (-40) * std::sin (TWO_PI * 1000 * (double) i / SR)));
        report ("11. POWER apagado: la senal sale igual", e < 1e-6, juce::String (e, 9));
    }
    // 12. mono, otras frecuencias de muestreo, silencio y senal a tope sin NaN
    {
        bool ok = true;
        for (double sr : { 44100.0, 96000.0 })
            for (int mode = 0; mode < 5; ++mode)
                for (int chans : { 1, 2 })
                {
                    SR = sr;
                    TopAuroraProcessor p; cfg (mode, 9, 100, mode % 3) (p); setP (p, "ratio", (float) (mode % 3)); Run r (p, chans);
                    r.go (0.4, [] (int i, int) { return i < 6000 ? 0.0f : (i < 12000 ? 1.0f * (float) std::sin (i * 0.3) : 1e-30f); });
                    float mx = 0; bool fin = true; for (auto v : r.L) { if (! std::isfinite (v)) fin = false; else mx = std::max (mx, std::abs (v)); }
                    if (! fin || mx > 8.0f) { ok = false; std::printf ("   sr %.0f modo %d canales %d: max %.2f %s\n", sr, mode, chans, mx, fin ? "" : "NaN"); }
                }
        SR = 48000.0;
        report ("12. 44.1/96 kHz, mono y estereo, silencio y 0 dBFS: sin NaN ni saltos", ok, "");
    }
    // 13. guardar y cargar estado, presets
    {
        TopAuroraProcessor a; cfg (2, 3.3f, 44) (a); setP (a, "release", 333); juce::MemoryBlock mb; a.getStateInformation (mb);
        TopAuroraProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool ok = std::lround (b.apvts.getRawParameterValue ("mode")->load()) == 2 && std::abs (b.apvts.getRawParameterValue ("amount")->load() - 3.3f) < 0.02f
                        && std::abs (b.apvts.getRawParameterValue ("release")->load() - 333) < 1.5f;
        report ("13. Guarda y recupera el estado", ok, "");
        TopAuroraProcessor c; bool pok = c.getNumPrograms() >= 10;
        for (int i = 0; i < c.getNumPrograms(); ++i) { c.setCurrentProgram (i); pok = pok && c.getProgramName (i).isNotEmpty(); }
        report ("   Presets cargan", pok, juce::String (c.getNumPrograms()) + " presets");
    }
    // 14. editor abre, se dibuja, cambia de tamano y lo recuerda
    {
        TopAuroraProcessor p; std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); ed->setSize (TopAuroraEditor::W, TopAuroraEditor::H);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        ed->setSize (TopAuroraEditor::W * 2, TopAuroraEditor::H * 2); const float big = ed->getChildComponent (0)->getTransform().mat00;
        ed->setSize (TopAuroraEditor::W * 2 / 5, TopAuroraEditor::H * 2 / 5); const float small = ed->getChildComponent (0)->getTransform().mat00;
        ed->setSize (TopAuroraEditor::W * 3 / 2, TopAuroraEditor::H * 3 / 2);
        std::unique_ptr<juce::AudioProcessorEditor> ed2 (p.createEditor());
        report ("14. La ventana abre, se dibuja y cambia de tamano (lo recuerda)", img.getWidth() == TopAuroraEditor::W && ed->isResizable() && std::abs (big - 2.0f) < 0.01f
                && std::abs (small - 0.4f) < 0.01f && ed2->getWidth() == TopAuroraEditor::W * 3 / 2, juce::String (small, 2) + "x a " + juce::String (big, 2) + "x");
    }
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODAS OK" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
