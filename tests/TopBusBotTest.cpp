// Pruebas de Top Bus Bot contra el comportamiento publicado del compresor de bus de consola de los 80
// (clones documentados y descripcion del plugin oficial): detector unico con L+R sumados, realimentado, rectificador
// de pico, ataques 0.1-30 ms, soltados 0.1-1.6 s y AUTO de dos constantes (golpes sueltos rapido, compresion
// sostenida lenta), rodilla suave que se cierra con relaciones altas, filtro del detector 30-185 Hz.
#include "TopBusBotProcessor.h"
#include "TopBusBotEditor.h"
#include <cstdio>
#include <cstring>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-66s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 48000.0, TWO_PI = 6.283185307179586;
static const int BS = 256;
static void setP (TopBusBotProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static float dbAmp (double d) { return (float) std::pow (10.0, d / 20.0); }

struct Run
{
    TopBusBotProcessor& p; std::vector<float> L, R; std::vector<float> gr;
    explicit Run (TopBusBotProcessor& pp, int chans = 2, double sr = SR) : p (pp) { p.setPlayConfigDetails (chans, chans, sr, BS); p.prepareToPlay (sr, BS); }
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
            gr.push_back ((float) p.engine().grDb());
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
using Setup = std::function<void (TopBusBotProcessor&)>;
static Setup with (std::initializer_list<std::pair<const char*, float>> v)
{
    std::vector<std::pair<const char*, float>> vv (v);
    return [vv] (TopBusBotProcessor& p) { for (auto& [id, x] : vv) setP (p, id, x); };
}
// salida (dBFS de la fundamental) y reduccion con un seno estable
static double steady (Setup s, double hz, double inDb, double secs = 1.5, double* gr = nullptr, double* thd = nullptr)
{
    TopBusBotProcessor p; if (s) s (p); Run r (p); r.go (secs, sine (hz, dbAmp (inDb)));
    if (gr) *gr = r.gr.back();
    if (thd) *thd = thdPct (r.L, hz, secs - 0.42, secs - 0.02);
    return level (r.L, hz, secs - 0.42, secs - 0.02);
}
// motor a nivel de muestra (96 kHz) para medir tiempos
struct Eng
{
    tbb::Engine e; double fs = 96000.0;
    explicit Eng (tbb::Settings s) { e.prepare (fs, 2); e.set (s, true); }
    void tone (double amp, double secs, double hz = 1000.0) { const int n = (int) (secs * fs); for (int i = 0; i < n; ++i) { double v[2]; v[0] = v[1] = amp * std::sin (TWO_PI * hz * i / fs); e.process (v); } }
    double releaseTo (double frac, double maxSecs = 15.0)
    {
        const double g0 = e.grDb();
        for (int j = 0; j < (int) (maxSecs * fs); ++j) { double v[2] = { 0, 0 }; e.process (v); if (e.grDb() < g0 * frac) return j / fs; }
        return 99.0;
    }
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopBusBotProcessor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 1);
        { Run r (p); r.go (1.2, [] (int i, int) { return 0.55f * (float) std::sin (TWO_PI * 110.0 * i / SR) * (float) (0.6 + 0.4 * std::sin (TWO_PI * 1.3 * i / SR)); }); }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true); if (argc > 4 && juce::String (argv[4]) == "full") ed->setSize (TopBusBotEditor::W, TopBusBotEditor::H);
        if (auto* te = dynamic_cast<TopBusBotEditor*> (ed.get())) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }

    // ---------------------------------------------------------------- 1. ganancia y respuesta
    {
        const double o = steady ({}, 1000, -40);
        report ("Ganancia unidad debajo del umbral (-40 dBFS)", std::abs (o + 40) < 0.1, juce::String (o + 40, 3) + " dB");
        double lo = 1e9, hi = -1e9;
        for (double hz : { 20.0, 40.0, 100.0, 1000.0, 5000.0, 10000.0, 16000.0, 20000.0 }) { const double q = steady ({}, hz, -40, 0.8); lo = std::min (lo, q + 40); hi = std::max (hi, q + 40); }
        report ("Respuesta 20 Hz - 20 kHz (plana)", lo > -0.3 && hi < 0.2, juce::String (lo, 2) + " .. " + juce::String (hi, 2) + " dB");
        double thd; steady ({}, 1000, -20, 1.0, nullptr, &thd);
        report ("Sin comprimir casi no colorea (THD)", thd < 0.01, juce::String (thd, 4) + " %");
    }
    // ---------------------------------------------------------------- 2. curva estatica
    {
        // umbral 0 = -10 dBFS; ataque 0.1 ms, soltado 1.6 s (la reduccion sigue a los picos)
        juce::String info; bool ok = true;
        for (int r : { 0, 1, 3, 5 })
        {
            const Setup s = with ({ { "ratio", (float) r }, { "attack", 0 }, { "release", 4 } });
            const double o1 = steady (s, 1000, -4), o2 = steady (s, 1000, 6);
            const double eff = 10.0 / (o2 - o1), nom = tbb::ratioValue (r);
            if (eff < 0.75 * nom || eff > 1.1 * nom) ok = false;
            info << juce::String (nom, 1) << ":" << juce::String (eff, 2) << "  ";
        }
        report ("RELACION: pendiente medida 6-16 dB sobre el umbral (nominal:medida)", ok, info);
        auto firstGr = [] (int r)
        {
            for (double in = -30; in < 0; in += 0.25) { double g; steady (with ({ { "ratio", (float) r }, { "attack", 0 }, { "release", 4 } }), 1000, in, 0.8, &g); if (g > 0.1) return in; }
            return 0.0;
        };
        const double k2 = firstGr (1), k10 = firstGr (5);
        report ("Rodilla suave: 2:1 empieza antes que 10:1 (rodilla mas ancha)", k2 < k10 - 1.5, juce::String (k2, 1) + " / " + juce::String (k10, 1) + " dBFS");
        double g0, g10; steady (with ({ { "attack", 0 }, { "release", 4 } }), 1000, -6, 1.0, &g0); steady (with ({ { "attack", 0 }, { "release", 4 }, { "threshold", 10 } }), 1000, 4, 1.0, &g10);
        report ("UMBRAL +10 corre la curva 10 dB", std::abs (g0 - g10) < 0.4, juce::String (g0, 2) + " / " + juce::String (g10, 2) + " dB");
        const Setup lim = with ({ { "ratio", 5 }, { "attack", 0 }, { "release", 4 } });
        const double l1 = steady (lim, 1000, -2), l2 = steady (lim, 1000, 8);
        report ("10:1 casi limita (+10 dB entran, sale poco mas)", l2 - l1 < 1.6, "+" + juce::String (l2 - l1, 2) + " dB");
        const double m0 = steady ({}, 1000, -40), m10 = steady (with ({ { "makeup", 10 } }), 1000, -40);
        report ("GANANCIA +10 dB", std::abs (m10 - m0 - 10.0) < 0.05, juce::String (m10 - m0, 3) + " dB");
    }
    // ---------------------------------------------------------------- 3. tiempos
    {
        auto burst = [] (int att)
        {
            tbb::Settings s; s.ratio = 3; s.attack = att; s.release = 4; s.threshold = -10;
            Eng e (s); double mx = 0;
            for (int i = 0; i < (int) (0.002 * e.fs); ++i) { double v[2]; v[0] = v[1] = 0.9 * std::sin (TWO_PI * 2000.0 * i / e.fs); e.e.process (v); mx = std::max (mx, e.e.grDb()); }
            return mx;
        };
        double prev = 1e9; bool mono = true; juce::String info;
        for (int a = 0; a < tbb::numAttacks; ++a) { const double g = burst (a); if (g > prev + 0.05) mono = false; prev = g; info << juce::String (g, 1) << " "; }
        report ("ATAQUE: un golpe de 2 ms (0.1 ... 30 ms) se agarra cada vez menos", mono && burst (0) > 6.0 && burst (5) < 3.0, info + "dB");
        // golpe de bateria: con 30 ms el transitorio pasa (mas pico) que con 0.1 ms
        auto crest = [] (int att)
        {
            TopBusBotProcessor p; with ({ { "ratio", 3 }, { "attack", (float) att }, { "release", 0 }, { "threshold", -12 } }) (p); Run r (p);
            r.go (2.0, [] (int i, int) { const int ph = i % 24000; return (float) (0.9 * std::exp (-ph / 2400.0) * std::sin (TWO_PI * 80.0 * ph / SR)); });
            float pk = 0; double rms = 0; for (size_t i = 24000; i < r.L.size(); ++i) { pk = std::max (pk, std::abs (r.L[i])); rms += r.L[i] * r.L[i]; }
            return 20 * std::log10 (pk / std::sqrt (rms / (double) (r.L.size() - 24000)));
        };
        const double c01 = crest (0), c30 = crest (5);
        report ("Ataque lento deja pasar el golpe (factor de cresta)", c30 > c01 + 2.0, juce::String (c01, 1) + " -> " + juce::String (c30, 1) + " dB");
        juce::String rinfo; bool rok = true;
        for (int r : { 0, 2, 4 })
        {
            tbb::Settings s; s.ratio = 3; s.attack = 0; s.release = r; s.threshold = -10;
            Eng e (s); e.tone (1.0, 1.0);
            const double t = e.releaseTo (0.3679), nom = tbb::releaseSec (r);
            if (t < 0.8 * nom || t > 1.2 * nom) rok = false;
            rinfo << juce::String (nom, 1) << "s:" << juce::String (t, 3) << " ";
        }
        report ("SOLTADO fijo: constante de tiempo (nominal:medida)", rok, rinfo);
        auto autoRel = [] (int rel, double hold)
        {
            tbb::Settings s; s.ratio = 3; s.attack = 0; s.release = rel; s.threshold = -10;
            Eng e (s); e.tone (1.0, hold);
            return e.releaseTo (0.3679);
        };
        const double aShort = autoRel (tbb::relAuto, 0.03), aLong = autoRel (tbb::relAuto, 4.0);
        report ("AUTO: golpe suelto suelta rapido, compresion sostenida lento", aShort < 0.2 && aLong > 1.2, juce::String (aShort * 1000, 0) + " ms / " + juce::String (aLong, 2) + " s");
        const double bShort = autoRel (tbb::relAuto2, 0.03), bLong = autoRel (tbb::relAuto2, 4.0);
        report ("AUTO 2 es el doble de rapido", std::abs (bShort / aShort - 0.5) < 0.12 && std::abs (bLong / aLong - 0.5) < 0.12, juce::String (bShort * 1000, 0) + " ms / " + juce::String (bLong, 2) + " s");
    }
    // ---------------------------------------------------------------- 4. detector
    {
        auto grOf = [] (bool both)
        {
            TopBusBotProcessor p; with ({ { "attack", 0 }, { "release", 4 } }) (p); Run r (p);
            r.go (1.2, [both] (int i, int c) { return (c == 0 || both) ? 0.7f * (float) std::sin (TWO_PI * 1000.0 * i / SR) : 0.0f; });
            return (double) r.gr.back();
        };
        const double gBoth = grOf (true), gLeft = grOf (false);
        report ("L+R sumados: lo paneado a un lado comprime menos", gBoth > gLeft + 2.0, juce::String (gBoth, 1) + " / " + juce::String (gLeft, 1) + " dB");
        {
            TopBusBotProcessor p; with ({ { "attack", 0 }, { "release", 4 } }) (p); Run r (p);
            r.go (1.2, [] (int i, int c) { return c == 0 ? 0.8f * (float) std::sin (TWO_PI * 1000.0 * i / SR) : 0.01f * (float) std::sin (TWO_PI * 3000.0 * i / SR); });
            const double dl = level (r.L, 1000, 0.8, 1.18) - 20 * std::log10 (0.8), dr = level (r.R, 3000, 0.8, 1.18) - 20 * std::log10 (0.01);
            report ("Los dos lados bajan igual (la imagen estereo no se mueve)", std::abs (dl - dr) < 0.3, juce::String (dl, 2) + " / " + juce::String (dr, 2) + " dB");
        }
        double gOff, gHp, g1k, g1kHp;
        steady (with ({ { "attack", 0 }, { "release", 4 } }), 40, -2, 1.5, &gOff);
        steady (with ({ { "attack", 0 }, { "release", 4 }, { "hpf", 5 } }), 40, -2, 1.5, &gHp);
        steady (with ({ { "attack", 0 }, { "release", 4 } }), 1000, -2, 1.2, &g1k);
        steady (with ({ { "attack", 0 }, { "release", 4 }, { "hpf", 5 } }), 1000, -2, 1.2, &g1kHp);
        report ("FILTRO 185 Hz: el subgrave casi no comprime; 1 kHz igual", gHp < gOff - 4.0 && std::abs (g1k - g1kHp) < 0.5,
                "40 Hz " + juce::String (gOff, 1) + " -> " + juce::String (gHp, 1) + " / 1 kHz " + juce::String (g1k, 1) + " -> " + juce::String (g1kHp, 1) + " dB");
        // realimentado: a 10:1 con un escalon de +20 dB la reduccion no se pasa de largo (no se "traga" el golpe)
        tbb::Settings s; s.ratio = 5; s.attack = 0; s.release = 4; s.threshold = -10;
        Eng e (s); e.tone (0.1, 0.5); double mx = 0;
        for (int i = 0; i < (int) (0.3 * e.fs); ++i) { double v[2]; v[0] = v[1] = 1.0 * std::sin (TWO_PI * 1000.0 * i / e.fs); e.e.process (v); mx = std::max (mx, e.e.grDb()); }
        report ("Realimentado: el escalon no hace pasarse a la reduccion", mx < e.e.grDb() + 1.0, juce::String (mx, 2) + " / " + juce::String (e.e.grDb(), 2) + " dB");
    }
    // ---------------------------------------------------------------- 5. VCA
    {
        double tm, tv;
        steady (with ({ { "ratio", 3 }, { "attack", 4 }, { "release", 4 } }), 1000, -2, 1.5, nullptr, &tm);
        steady (with ({ { "ratio", 3 }, { "attack", 4 }, { "release", 4 }, { "vca", 1 } }), 1000, -2, 1.5, nullptr, &tv);
        report ("VCA MODERNA limpia (< 0.08%) y VINTAGE mas color (x3)", tm < 0.08 && tv > 3.0 * tm, juce::String (tm, 3) + " / " + juce::String (tv, 3) + " %");
        double tf; steady (with ({ { "ratio", 3 }, { "attack", 0 }, { "release", 0 } }), 50, -2, 1.5, nullptr, &tf);
        double ts; steady (with ({ { "ratio", 3 }, { "attack", 0 }, { "release", 4 } }), 50, -2, 1.5, nullptr, &ts);
        report ("Soltado rapido ensucia los graves (como el equipo)", tf > 2.0 * ts, juce::String (ts, 2) + " -> " + juce::String (tf, 2) + " % a 50 Hz");
    }
    // ---------------------------------------------------------------- 6. EN LINEA, mezcla, robustez, presets, estado, ventana
    {
        for (const char* what : { "mix", "in" })
        {
            TopBusBotProcessor p; with ({ { "threshold", -20 }, { "ratio", 5 }, { "makeup", 8 } }) (p); setP (p, what, 0.0f); Run r (p);
            r.go (0.5, [] (int i, int) { return 0.5f * (float) std::sin (TWO_PI * 330.0 * i / SR); });
            const int lat = p.getLatencySamples(); double mx = 0;
            for (size_t i = 12000; i < r.L.size(); ++i) mx = std::max (mx, (double) std::abs (r.L[i] - 0.5f * (float) std::sin (TWO_PI * 330.0 * ((double) i - lat) / SR)));
            report (std::strcmp (what, "mix") == 0 ? "MEZCLA 0 = senal seca exacta (sin desfase)" : "EN LINEA apagado = senal seca exacta", mx < 1.0e-5, juce::String (mx, 7));
        }
        { TopBusBotProcessor p; juce::AudioBuffer<float> b (2, 512); b.clear(); juce::MidiBuffer m; p.processBlock (b, m); report ("Procesar antes de preparar no se cae", true, ""); }
        bool finite = true; juce::Random rnd (17);
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (int chans : { 1, 2 })
            {
                TopBusBotProcessor p; p.setPlayConfigDetails (chans, chans, sr, 512); p.prepareToPlay (sr, 512);
                for (int blk = 0; blk < 240; ++blk)
                {
                    if (blk % 7 == 0) for (auto* prm : p.getParameters()) prm->setValueNotifyingHost (rnd.nextFloat());
                    if (blk % 11 == 0) for (auto* prm : p.getParameters()) prm->setValueNotifyingHost (rnd.nextBool() ? 0.0f : 1.0f);
                    const int n = blk % 50 == 0 ? 4096 : 1 + rnd.nextInt (700);
                    juce::AudioBuffer<float> b (chans, n);
                    for (int c = 0; c < chans; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, (rnd.nextFloat() - 0.5f) * (blk % 13 == 0 ? 8.0f : 1.0f));
                    juce::MidiBuffer m; p.processBlock (b, m);
                    for (int c = 0; c < chans; ++c) for (int i = 0; i < n; ++i)
                        if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 12.0f)
                        { if (finite) std::printf ("   (sr %.0f ch %d bloque %d: %g)\n", sr, chans, blk, (double) b.getSample (c, i)); finite = false; }
                }
            }
        report ("Ruido, parametros al azar y extremos, todas las frecuencias y bloques", finite, "");
        bool presOk = true; juce::String bad;
        TopBusBotProcessor pp;
        for (int i = 0; i < pp.getNumPrograms(); ++i)
        {
            TopBusBotProcessor p; p.setCurrentProgram (i); Run r (p);
            r.go (1.0, [] (int k, int) { return 0.3f * (float) std::sin (TWO_PI * 200.0 * k / SR) * (float) (0.5 + 0.5 * std::sin (TWO_PI * 2.0 * k / SR)); });
            float pk = 0; for (float v : r.L) pk = std::max (pk, std::abs (v));
            if (! std::isfinite (pk) || pk > 1.6f || pk < 0.05f) { presOk = false; bad << p.getProgramName (i) << " (" << juce::String (pk, 2) << ") "; }
        }
        report (("Los " + juce::String (pp.getNumPrograms()) + " presets suenan con nivel sano").toRawUTF8(), presOk, bad);
        TopBusBotProcessor a; with ({ { "threshold", -7.5f }, { "ratio", 4 }, { "attack", 2 }, { "release", 6 }, { "hpf", 3 }, { "vca", 1 }, { "mix", 63 }, { "makeup", 4.5f } }) (a);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        TopBusBotProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = true; for (int i = 0; i < a.getParameters().size(); ++i) if (std::abs (a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()) > 1e-4f) same = false;
        report ("Guardar y abrir el proyecto deja todo igual", same, "");
        { TopBusBotProcessor p; Run r (p); std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); if (auto* te = dynamic_cast<TopBusBotEditor*> (ed.get())) te->tickNow(); report ("La ventana se abre", ed != nullptr, ""); }
    }
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODO OK" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
