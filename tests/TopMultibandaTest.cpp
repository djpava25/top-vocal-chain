// Pruebas de Top Multibanda: suma plana de los cruces, curvas (relacion, rodilla -10..+15), MORDIDA, circuitos TIPO 1/2/AUTO,
// ANTICIPO con latencia fija, bandas separadas, M/S, SOLO/MUDO, DELTA, TECHO, robustez, presets, estado y ventana.
#include "TopMultibandaProcessor.h"
#include "TopMultibandaEditor.h"
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-66s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 48000.0, TWO_PI = 6.283185307179586;
static const int BS = 256;
static void setP (TopMultibandaProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static float dbAmp (double d) { return (float) std::pow (10.0, d / 20.0); }
static juce::String B (const char* b, int k) { return TopMultibandaProcessor::bid (b, k); }

struct Run
{
    TopMultibandaProcessor& p; std::vector<float> L, R;
    explicit Run (TopMultibandaProcessor& pp, double sr = SR) : p (pp) { p.setPlayConfigDetails (2, 2, sr, BS); p.prepareToPlay (sr, BS); }
    template <typename G> void go (double secs, G gen)
    {
        juce::AudioBuffer<float> b (2, BS);
        const int nb = (int) (secs * SR / BS);
        for (int k = 0; k < nb; ++k)
        {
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
using Setup = std::function<void (TopMultibandaProcessor&)>;
static Setup with (std::initializer_list<std::pair<juce::String, float>> v)
{
    std::vector<std::pair<juce::String, float>> vv (v);
    return [vv] (TopMultibandaProcessor& p) { for (auto& [id, x] : vv) setP (p, id, x); };
}
// salida de un seno estable (dB respecto de la entrada)
static double gainOf (Setup s, double hz, double inDb, double secs = 1.0)
{
    TopMultibandaProcessor p; if (s) s (p); Run r (p);
    r.go (secs, [=] (int i, int) { return dbAmp (inDb) * (float) std::sin (TWO_PI * hz * i / SR); });
    return lvl (r.L, hz, secs - 0.4, secs - 0.02) - inDb;
}
static void noComp (TopMultibandaProcessor& p) { for (int k = 0; k < 4; ++k) setP (p, B ("t", k), 0.0f); setP (p, "limiter", 0.0f); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopMultibandaProcessor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 3);
        { Run r (p); r.go (1.2, [] (int i, int) { return 0.30f * (float) (std::sin (TWO_PI * 70.0 * i / SR) + 0.5 * std::sin (TWO_PI * 900.0 * i / SR) + 0.3 * std::sin (TWO_PI * 5200.0 * i / SR)); }); }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true); if (argc > 4 && juce::String (argv[4]) == "full") ed->setSize (TopMultibandaEditor::W, TopMultibandaEditor::H);
        if (auto* te = dynamic_cast<TopMultibandaEditor*> (ed.get())) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }
    // ---------------------------------------------------------------- 1. cruces: suma plana y mezcla en fase
    for (int nb : { 2, 3, 4 })
    {
        double lo = 1e9, hi = -1e9;
        for (double hz : { 20.0, 40.0, 80.0, 100.0, 130.0, 300.0, 700.0, 1000.0, 1400.0, 3000.0, 8000.0, 11000.0, 16000.0, 20000.0 })
        { const double g = gainOf ([nb] (TopMultibandaProcessor& p) { noComp (p); setP (p, "bands", (float) (nb - 2)); }, hz, -30.0, 0.6); lo = std::min (lo, g); hi = std::max (hi, g); }
        report ((juce::String (nb) + " bandas sin comprimir: la suma es plana (20 Hz - 20 kHz)").toRawUTF8(), lo > -0.05 && hi < 0.05, juce::String (lo, 3) + " .. " + juce::String (hi, 3) + " dB");
    }
    {
        double lo = 1e9;
        for (double hz : { 90.0, 100.0, 110.0, 900.0, 1000.0, 1100.0, 7500.0, 8000.0, 8500.0 })
            lo = std::min (lo, gainOf ([] (TopMultibandaProcessor& p) { noComp (p); setP (p, "mix", 50); for (int k = 0; k < 4; ++k) setP (p, B ("g", k), 6.0f); }, hz, -30.0, 0.6));
        report ("MEZCLA 50% con +6 dB: sin cancelaciones en los cruces (esperado +3.5)", lo > 3.3, juce::String (lo, 2) + " dB");
    }
    // ---------------------------------------------------------------- 2. curvas
    {
        // cruces lejos (200 Hz y 16 kHz) para que la banda 3 tenga el tono entero
        const Setup s = with ({ { "bands", 2 }, { "x2", 200 }, { "x3", 16000 }, { B ("t", 2), -20 }, { B ("r", 2), 4 }, { B ("k", 2), 0 }, { B ("a", 2), 0.03f }, { B ("l", 2), 2500 } });
        const double g1 = gainOf (s, 2000, -15), g2 = gainOf (s, 2000, -5);
        const double ratio = 10.0 / (10.0 + g2 - g1);
        report ("RELACION 4:1 (banda 3, rodilla dura)", ratio > 3.0 && ratio < 4.6, juce::String (ratio, 2) + ":1");
        auto grAt = [] (float knee, double inDb)
        {
            return -gainOf (with ({ { "bands", 2 }, { "x2", 200 }, { "x3", 16000 }, { B ("t", 2), -20 }, { B ("r", 2), 4 }, { B ("k", 2), knee }, { B ("a", 2), 0.03f }, { B ("l", 2), 2500 } }), 2000, inDb);
        };
        const double kSoftBelow = grAt (-10, -24), kHardBelow = grAt (0, -24);
        report ("RODILLA -10: comprime antes del umbral (suave)", kSoftBelow > 0.5 && kHardBelow < 0.1, juce::String (kSoftBelow, 2) + " / " + juce::String (kHardBelow, 2) + " dB");
        const double kOver = grAt (10, -14), kHard = grAt (0, -14);
        report ("RODILLA +10: justo arriba del umbral aprieta menos (mas golpe)", kOver < kHard - 1.5, juce::String (kOver, 2) + " / " + juce::String (kHard, 2) + " dB");
        const double kTail = grAt (15, 0), kTen = grAt (10, 0);
        report ("RODILLA +15: muy arriba del umbral aprieta mas (cola)", kTail > kTen + 1.5, juce::String (kTail, 2) + " / " + juce::String (kTen, 2) + " dB");
    }
    // ---------------------------------------------------------------- 3. bandas separadas, M/S, SOLO/MUDO, DELTA, TECHO
    {
        TopMultibandaProcessor p; with ({ { B ("t", 0), -40 }, { B ("r", 0), 10 }, { B ("a", 0), 1 } }) (p); setP (p, "limiter", 0);
        for (int k = 1; k < 4; ++k) setP (p, B ("t", k), 0.0f);
        Run r (p);
        r.go (1.2, [] (int i, int) { return 0.5f * (float) std::sin (TWO_PI * 50.0 * i / SR) + 0.01f * (float) std::sin (TWO_PI * 4000.0 * i / SR); });
        const double hiLvl = lvl (r.L, 4000, 0.8, 1.18) - 20 * std::log10 (0.01);
        report ("Bandas separadas: aplastar los graves no mueve los agudos", std::abs (hiLvl) < 0.15, juce::String (hiLvl, 3) + " dB a 4 kHz");
    }
    {
        auto sideLevel = [] (int stereoMode)
        {
            TopMultibandaProcessor p; with ({ { "bands", 0 }, { "x1", 20 }, { B ("t", 1), -30 }, { B ("r", 1), 6 }, { B ("a", 1), 1 }, { "stereo", (float) stereoMode }, { "limiter", 0 } }) (p); setP (p, B ("t", 0), 0.0f);
            Run r (p);
            r.go (1.2, [] (int i, int c) { const float m = 0.5f * (float) std::sin (TWO_PI * 500.0 * i / SR), s = 0.02f * (float) std::sin (TWO_PI * 3000.0 * i / SR); return c == 0 ? m + s : m - s; });
            std::vector<float> side (r.L.size()); for (size_t i = 0; i < side.size(); ++i) side[i] = 0.5f * (r.L[i] - r.R[i]);
            return lvl (side, 3000, 0.8, 1.18) - 20 * std::log10 (0.02);
        };
        const double linked = sideLevel (0), ms = sideLevel (2);
        report ("M/S: el centro fuerte no aplasta los lados", ms > linked + 6.0 && ms > -1.0, "lados " + juce::String (linked, 1) + " -> " + juce::String (ms, 1) + " dB");
    }
    {
        TopMultibandaProcessor p; noComp (p); setP (p, B ("so", 1), 1.0f); Run r (p);
        r.go (1.0, [] (int i, int) { return 0.1f * (float) (std::sin (TWO_PI * 30.0 * i / SR) + std::sin (TWO_PI * 400.0 * i / SR)); });
        const double lo = lvl (r.L, 30, 0.6, 0.98), mid = lvl (r.L, 400, 0.6, 0.98);
        report ("SOLO banda 2: solo se escucha esa banda (30 Hz fuera)", lo < -55.0 && std::abs (mid + 20.0) < 0.5, juce::String (lo, 1) + " / " + juce::String (mid, 1) + " dBFS");
    }
    {
        auto deltaOut = [] (bool compress)
        {
            TopMultibandaProcessor p; noComp (p); setP (p, "delta", 1.0f);
            if (compress) for (int k = 0; k < 4; ++k) { setP (p, B ("t", k), -30.0f); setP (p, B ("r", k), 6.0f); }
            Run r (p); r.go (1.0, [] (int i, int) { return 0.3f * (float) std::sin (TWO_PI * 700.0 * i / SR); });
            return lvl (r.L, 700, 0.6, 0.98);
        };
        const double d0 = deltaOut (false), d1 = deltaOut (true);
        report ("DELTA: sin compresion silencio; comprimiendo se oye lo que quita", d0 < -80.0 && d1 > -25.0, juce::String (d0, 1) + " / " + juce::String (d1, 1) + " dBFS");
    }
    {
        TopMultibandaProcessor p; noComp (p); setP (p, "limiter", 1.0f); setP (p, "ceiling", -6.0f); setP (p, "input", 12.0f); Run r (p);
        r.go (1.0, [] (int i, int) { juce::Random rnd (i * 3 + 7); return 0.6f * (rnd.nextFloat() - 0.5f) + 0.4f * (float) std::sin (TWO_PI * 80.0 * i / SR); });
        float pk = 0; for (size_t i = 4800; i < r.L.size(); ++i) pk = std::max ({ pk, std::abs (r.L[i]), std::abs (r.R[i]) });
        report ("TECHO -6 dBFS: nada pasa por arriba", pk <= dbAmp (-6.0) * 1.0001f, juce::String (20 * std::log10 (pk), 2) + " dBFS");
    }
    // ---------------------------------------------------------------- 4. tiempos: MORDIDA, TIPO 2, AUTO, ANTICIPO y latencia
    {
        auto crest = [] (float bite, int tc)
        {
            TopMultibandaProcessor p; with ({ { "bands", 0 }, { "x1", 20 }, { "limiter", 0 }, { B ("t", 1), -30 }, { B ("r", 1), 6 }, { B ("a", 1), 0.03f }, { B ("l", 1), 80 }, { B ("b", 1), bite }, { B ("c", 1), (float) tc } }) (p);
            setP (p, B ("t", 0), 0.0f);
            Run r (p);
            r.go (2.0, [] (int i, int) { const int ph = i % 12000; return (float) (0.7 * std::exp (-ph / 1500.0) * std::sin (TWO_PI * 180.0 * ph / SR)); });
            float pk = 0; double rms = 0; for (size_t i = 24000; i < r.L.size(); ++i) { pk = std::max (pk, std::abs (r.L[i])); rms += r.L[i] * r.L[i]; }
            return 20 * std::log10 (pk / std::sqrt (rms / (double) (r.L.size() - 24000)));
        };
        const double b1 = crest (1, 0), b50 = crest (50, 0), au = crest (1, 2);
        report ("MORDIDA 50: el golpe pasa aunque el ataque sea 0.03 ms", b50 > b1 + 2.0, juce::String (b1, 1) + " -> " + juce::String (b50, 1) + " dB de cresta");
        report ("AUTO: deja pasar el golpe sin tocar nada", au > b1 + 1.0, juce::String (au, 1) + " dB de cresta");
        auto relTime = [] (int tc, double hold)
        {
            tmb::Engine e; e.prepare (96000.0, 2);
            tmb::Settings s; s.bands = 2; s.x[0] = 20; s.limiter = false; s.band[0].thrDb = 0;
            auto& b = s.band[1]; b.thrDb = -30; b.ratio = 6; b.attackMs = 0.1; b.releaseMs = 80; b.release2Ms = 1500; b.tc = tc;
            e.set (s); e.reset();
            for (int i = 0; i < (int) (hold * 96000.0); ++i) { double v[2]; v[0] = v[1] = 0.5 * std::sin (TWO_PI * 1000.0 * i / 96000.0); e.process (v); }
            const double g0 = e.bandGr (1);
            for (int j = 0; j < 96000 * 6; ++j) { double v[2] = { 0, 0 }; e.process (v); if (e.bandGr (1) < g0 * 0.3679) return j / 96000.0; }
            return 99.0;
        };
        const double t1 = relTime (0, 2.0), t2s = relTime (1, 0.05), t2l = relTime (1, 2.5);
        report ("TIPO 1: soltado fijo (80 ms)", t1 > 0.06 && t1 < 0.10, juce::String (t1 * 1000, 0) + " ms");
        report ("TIPO 2: golpe suelto rapido, compresion sostenida lenta", t2s < 0.3 && t2l > 0.9, juce::String (t2s * 1000, 0) + " ms / " + juce::String (t2l * 1000, 0) + " ms");
        auto overshoot = [] (float laMs)
        {
            TopMultibandaProcessor p; with ({ { "bands", 0 }, { "x1", 20 }, { "limiter", 0 }, { B ("t", 1), -20 }, { B ("r", 1), 10 }, { B ("a", 1), 0.03f }, { B ("l", 1), 500 }, { "lookahead", laMs } }) (p);
            setP (p, B ("t", 0), 0.0f);
            Run r (p);
            r.go (1.0, [] (int i, int) { return i < 24000 ? 0.0f : 0.9f * (float) std::sin (TWO_PI * 2000.0 * i / SR); });
            float pk = 0; for (size_t i = 24000; i < 26000 + 2000; ++i) pk = std::max (pk, std::abs (r.L[i]));
            float st = 0; for (size_t i = 40000; i < 47000; ++i) st = std::max (st, std::abs (r.L[i]));
            return 20 * std::log10 (pk / st);
        };
        const double o0 = overshoot (0.0f), o5 = overshoot (5.0f);
        report ("ANTICIPO 5 ms: el golpe inicial casi no se pasa", o5 < 0.6 && o5 < o0 - 0.5, juce::String (o0, 2) + " -> " + juce::String (o5, 2) + " dB");
        int l0, l5;
        { TopMultibandaProcessor p; setP (p, "lookahead", 0.0f); Run r (p); l0 = p.getLatencySamples(); }
        { TopMultibandaProcessor p; setP (p, "lookahead", 5.0f); Run r (p); l5 = p.getLatencySamples(); }
        TopMultibandaProcessor p; with ({ { "bands", 0 }, { "x1", 20 }, { "limiter", 0 } }) (p); noComp (p); Run r (p);
        r.go (0.5, [] (int i, int) { return i == 4800 ? 1.0f : 0.0f; });
        size_t at = 0; float mx = 0; for (size_t i = 0; i < r.L.size(); ++i) if (std::abs (r.L[i]) > mx) { mx = std::abs (r.L[i]); at = i; }
        const int measured = (int) at - 4800;
        report ("Latencia fija y bien informada al programa", l0 == l5 && std::abs (measured - l0) <= 2, juce::String (l0) + " / " + juce::String (l5) + " / medida " + juce::String (measured));
    }
    // ---------------------------------------------------------------- 5. robustez, presets, estado, ventana
    {
        { TopMultibandaProcessor p; juce::AudioBuffer<float> b (2, 512); b.clear(); juce::MidiBuffer m; p.processBlock (b, m); report ("Procesar antes de preparar no se cae", true, ""); }
        bool finite = true; juce::Random rnd (31);
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (int chans : { 1, 2 })
            {
                TopMultibandaProcessor p; p.setPlayConfigDetails (chans, chans, sr, 512); p.prepareToPlay (sr, 512);
                for (int blk = 0; blk < 180; ++blk)
                {
                    if (blk % 7 == 0) for (auto* prm : p.getParameters()) prm->setValueNotifyingHost (rnd.nextFloat());
                    if (blk % 11 == 0) for (auto* prm : p.getParameters()) prm->setValueNotifyingHost (rnd.nextBool() ? 0.0f : 1.0f);
                    const int n = blk % 50 == 0 ? 4096 : 1 + rnd.nextInt (700);
                    juce::AudioBuffer<float> b (chans, n);
                    for (int c = 0; c < chans; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, (rnd.nextFloat() - 0.5f) * (blk % 13 == 0 ? 8.0f : 1.0f));
                    juce::MidiBuffer m; p.processBlock (b, m);
                    for (int c = 0; c < chans; ++c) for (int i = 0; i < n; ++i)
                        if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 4.0f) { if (finite) std::printf ("   (sr %.0f ch %d bloque %d: %g)\n", sr, chans, blk, (double) b.getSample (c, i)); finite = false; }
                }
            }
        report ("Ruido, parametros al azar y extremos, todas las frecuencias y bloques", finite, "");
        bool presOk = true; juce::String bad;
        TopMultibandaProcessor pp;
        for (int i = 0; i < pp.getNumPrograms(); ++i)
        {
            TopMultibandaProcessor p; p.setCurrentProgram (i); Run r (p);
            r.go (1.2, [] (int k, int) { return 0.25f * (float) (std::sin (TWO_PI * 60.0 * k / SR) + 0.6 * std::sin (TWO_PI * 800.0 * k / SR) + 0.3 * std::sin (TWO_PI * 6000.0 * k / SR)) * (float) (0.6 + 0.4 * std::sin (TWO_PI * 2.0 * k / SR)); });
            float pk = 0; for (float v : r.L) pk = std::max (pk, std::abs (v));
            if (! std::isfinite (pk) || pk > 1.0f || pk < 0.05f) { presOk = false; bad << p.getProgramName (i) << " (" << juce::String (pk, 2) << ") "; }
        }
        report (("Los " + juce::String (pp.getNumPrograms()) + " presets suenan con nivel sano").toRawUTF8(), presOk, bad);
        TopMultibandaProcessor a; a.setCurrentProgram (4); setP (a, "x2", 1730.0f); setP (a, B ("k", 2), 12.5f); setP (a, B ("c", 3), 2.0f); setP (a, "stereo", 2.0f); a.selectedBand.store (2);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        TopMultibandaProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = b.selectedBand.load() == 2 && b.getCurrentProgram() == 4;
        for (int i = 0; i < a.getParameters().size(); ++i) if (std::abs (a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()) > 1e-4f) same = false;
        report ("Guardar y abrir el proyecto deja todo igual", same, "");
        { TopMultibandaProcessor p; Run r (p); std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); if (auto* te = dynamic_cast<TopMultibandaEditor*> (ed.get())) te->tickNow(); report ("La ventana se abre", ed != nullptr, ""); }
    }
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODO OK" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
