// Pruebas de Top Mastering Rack: rack apagado = senal original (solo el retraso informado), cada equipo hace lo suyo
// (compresion de bus, EQ de valvulas, vari-mu, transformador, EQ M/S), los presets no rompen nada, el techo A/D
// se respeta y el estado se guarda y se recupera.
#include "TopMasteringRackProcessor.h"
#include "TopMasteringRackEditor.h"
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-60s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 48000.0, TWO_PI = 6.283185307179586;
static const int BS = 256;
static void setP (TopMasteringRackProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); jassert (q != nullptr); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static float dbAmp (double d) { return (float) std::pow (10.0, d / 20.0); }
using Setup = std::function<void (TopMasteringRackProcessor&)>;
static Setup with (std::initializer_list<std::pair<const char*, float>> v)
{
    std::vector<std::pair<const char*, float>> vv (v);
    return [vv] (TopMasteringRackProcessor& p) { for (auto& [id, x] : vv) setP (p, id, x); };
}
static const std::initializer_list<std::pair<const char*, float>> allOff { { "s1_in", 0 }, { "s2_in", 0 }, { "s3_in", 0 }, { "s4_in", 0 }, { "s5_in", 0 } };
static Setup only (int stage, std::initializer_list<std::pair<const char*, float>> extra = {})
{
    std::vector<std::pair<const char*, float>> vv (allOff); vv.insert (vv.end(), extra);
    const juce::String id = "s" + juce::String (stage) + "_in";
    return [vv, id] (TopMasteringRackProcessor& p) { for (auto& [k, x] : vv) setP (p, k, x); setP (p, id, 1); };
}

struct Run
{
    TopMasteringRackProcessor& p; std::vector<float> L, R, inL, inR;
    explicit Run (TopMasteringRackProcessor& pp) : p (pp) { p.setPlayConfigDetails (2, 2, SR, BS); p.prepareToPlay (SR, BS); }
    template <typename G> void go (double secs, G gen)
    {
        juce::AudioBuffer<float> b (2, BS);
        const int nb = (int) (secs * SR / BS);
        for (int k = 0; k < nb; ++k)
        {
            const int i0 = (int) L.size();
            for (int i = 0; i < BS; ++i) for (int c = 0; c < 2; ++c) { const float v = gen (i0 + i, c); b.setSample (c, i, v); (c ? inR : inL).push_back (v); }
            juce::MidiBuffer m; p.processBlock (b, m);
            for (int i = 0; i < BS; ++i) { L.push_back (b.getSample (0, i)); R.push_back (b.getSample (1, i)); }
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
static double gainAt (Setup s, double hz, double inDb, bool right = false, std::function<float (int, int)> gen = {})
{
    TopMasteringRackProcessor p; if (s) s (p); Run r (p);
    r.go (1.2, gen ? gen : std::function<float (int, int)> (sine (hz, dbAmp (inDb))));
    return level (right ? r.R : r.L, hz, 0.75, 1.15) - inDb;
}
static bool finite (const std::vector<float>& x, float& peak) { peak = 0; for (float v : x) { if (! std::isfinite (v)) return false; peak = std::max (peak, std::abs (v)); } return true; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopMasteringRackProcessor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 2);
        { Run r (p); r.go (1.5, [] (int i, int c) { return 0.45f * (float) std::sin (TWO_PI * (c ? 112.0 : 110.0) * i / SR) * (float) (0.6 + 0.4 * std::sin (TWO_PI * 1.3 * i / SR))
                                                         + 0.12f * (float) std::sin (TWO_PI * 2400.0 * i / SR); }); }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);
        if (argc > 4 && juce::String (argv[4]) == "full") if (auto* te = dynamic_cast<TopMasteringRackEditor*> (ed.get())) te->setScale (1.0f);
        if (auto* te = dynamic_cast<TopMasteringRackEditor*> (ed.get())) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s (%d x %d)\n", f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
        return 0;
    }

    // ---------------------------------------------------------------- 1. rack apagado y equipos apagados
    {
        TopMasteringRackProcessor p; setP (p, "rackIn", 0); Run r (p);
        r.go (1.0, [] (int i, int c) { return 0.3f * (float) std::sin (TWO_PI * (c ? 330.0 : 1000.0) * i / SR) + 0.05f * (float) std::sin (TWO_PI * 7000.0 * i / SR); });
        const int lat = p.getLatencySamples(); double err = 0;
        for (size_t i = (size_t) (0.5 * SR); i < r.L.size(); ++i) { err = std::max (err, (double) std::abs (r.L[i] - r.inL[i - (size_t) lat])); err = std::max (err, (double) std::abs (r.R[i] - r.inR[i - (size_t) lat])); }
        report ("Rack apagado = senal original retrasada", err < 1e-5, "lat " + juce::String (lat) + " muestras, err " + juce::String (err, 8));
    }
    {
        double lo = 1e9, hi = -1e9;
        for (double hz : { 30.0, 100.0, 1000.0, 5000.0, 12000.0, 18000.0 }) { const double g = gainAt (with (allOff), hz, -20); lo = std::min (lo, g); hi = std::max (hi, g); }
        report ("Los 5 equipos apagados: plano 30 Hz - 18 kHz", lo > -0.1 && hi < 0.1, juce::String (lo, 3) + " .. " + juce::String (hi, 3) + " dB");
    }
    // ---------------------------------------------------------------- 2. preset de inicio
    {
        TopMasteringRackProcessor p; p.setCurrentProgram (0); Run r (p); r.go (1.2, sine (1000, dbAmp (-24)));
        const double g = level (r.L, 1000, 0.75, 1.15) + 24; float pk;
        report ("Inicio: senal baja pasa casi igual (1 kHz -24 dBFS)", std::abs (g) < 2.0 && finite (r.L, pk), juce::String (g, 2) + " dB");
    }
    // ---------------------------------------------------------------- 3. 01 compresor de bus
    {
        TopMasteringRackProcessor p; only (1, { { "s1_thr", -6 }, { "s1_ratio", 3 } }) (p); Run r (p); r.go (1.2, sine (1000, dbAmp (-3)));
        const float gr = p.gr1.load(); const double g = level (r.L, 1000, 0.75, 1.15) + 3;
        report ("01 comprime cuando pasa el umbral", gr > 3.0f && g < -3.0, "GR " + juce::String (gr, 1) + " dB, ganancia " + juce::String (g, 1) + " dB");
        const double low = gainAt (only (1, { { "s1_lfDyn", 6 } }), 90, -40);
        report ("01 EQ dinamica quieta en senal suave", std::abs (low) < 0.5, juce::String (low, 2) + " dB");
    }
    // ---------------------------------------------------------------- 4. 02 EQ de valvulas
    {
        const Setup clean = only (2, { { "s2_tube", 0 }, { "s2a_thd", 0 }, { "s2a_g3", 8 }, { "s2a_f3", 2500 } });
        const double g = gainAt (clean, 2500, -24);
        report ("02 banda HMF +8 dB en 2.5 kHz", std::abs (g - 8.0) < 0.6, juce::String (g, 2) + " dB");
        // modo M/S: subir solo el side no toca una senal mono
        const Setup ms = only (2, { { "s2_tube", 0 }, { "s2a_thd", 0 }, { "s2_ms", 1 }, { "s2b_g3", 10 }, { "s2b_f3", 2500 } });
        const double m = gainAt (ms, 2500, -24);
        report ("02 M/S: el side no toca la senal mono", std::abs (m) < 0.2, juce::String (m, 3) + " dB");
        const double sideOnly = gainAt (ms, 2500, -24, false, [] (int i, int c) { return (c ? -1.0f : 1.0f) * dbAmp (-24) * (float) std::sin (TWO_PI * 2500.0 * i / SR); });
        report ("02 M/S: el side si sube con senal de lados", std::abs (sideOnly - 10.0) < 0.7, juce::String (sideOnly, 2) + " dB");
    }
    // ---------------------------------------------------------------- 5. 03 vari-mu
    {
        TopMasteringRackProcessor p; only (3, { { "s3a_thr", -20 } }) (p); Run r (p); r.go (1.2, sine (1000, dbAmp (-6)));
        const float gr = p.gr3a.load();
        report ("03 vari-mu comprime con suavidad", gr > 1.0f && gr < 14.0f, "GR " + juce::String (gr, 1) + " dB");
        const double quiet = gainAt (only (3, { { "s3a_thr", -6 }, { "s3a_sat", 0 } }), 1000, -40);
        report ("03 debajo del umbral no cambia el nivel", std::abs (quiet) < 0.3, juce::String (quiet, 3) + " dB");
    }
    // ---------------------------------------------------------------- 6. 04 transformador
    {
        const double lo = gainAt (only (4, { { "s4_eqOn", 1 }, { "s4_lsG", 6 }, { "s4_lsF", 60 }, { "s4_harm", 0 } }), 40, -24);
        report ("04 estante de graves sube los graves", lo > 3.5 && lo < 7.5, juce::String (lo, 2) + " dB");
        const double w = gainAt (only (4, { { "s4_wOn", 1 }, { "s4_width", 100 }, { "s4_harm", 0 } }), 1000, -24, false,
                                 [] (int i, int c) { return (c ? -1.0f : 1.0f) * dbAmp (-24) * (float) std::sin (TWO_PI * 1000.0 * i / SR); });
        report ("04 ancho sube los lados", w > 2.0, juce::String (w, 2) + " dB");
        const double mono = gainAt (only (4, { { "s4_wOn", 1 }, { "s4_width", 100 }, { "s4_harm", 0 } }), 1000, -24);
        report ("04 ancho no toca el centro", std::abs (mono) < 0.3, juce::String (mono, 3) + " dB");
    }
    // ---------------------------------------------------------------- 7. 05 EQ M/S
    {
        const double b = gainAt (only (5, { { "s5a_lB", 4 }, { "s5a_lF", 3 } }), 30, -24);
        const double b2 = gainAt (only (5, { { "s5a_lB", 4 }, { "s5a_lF", 3 }, { "s5_x2", 1 } }), 30, -24);
        report ("05 estante de graves +4 dB (30 Hz) y rango x2", b > 3.0 && b2 > b + 2.5, juce::String (b, 2) + " / " + juce::String (b2, 2) + " dB");
        const double att = gainAt (only (5, { { "s5_att", 4 } }), 1000, -24);
        report ("05 atenuador -4 dB", std::abs (att + 4.0) < 0.2, juce::String (att, 2) + " dB");
    }
    // ---------------------------------------------------------------- 8. techo A/D
    {
        TopMasteringRackProcessor p; with ({ { "outGain", 12 }, { "adClip", 1 }, { "ceiling", -1 } }) (p); Run r (p); r.go (1.0, sine (200, dbAmp (-2)));
        float pk = 0; std::vector<float> tail (r.L.begin() + (long) (0.3 * SR), r.L.end()); finite (tail, pk);
        report ("A/D: el recorte respeta el techo (-1 dBFS)", juce::Decibels::gainToDecibels (pk) <= -0.85, juce::String (juce::Decibels::gainToDecibels (pk), 2) + " dBFS");
    }
    // ---------------------------------------------------------------- 9. presets
    {
        bool ok = true; juce::String info;
        for (int pr = 0; pr < 8; ++pr)
        {
            TopMasteringRackProcessor p; p.setCurrentProgram (pr); Run r (p); juce::Random rnd (pr + 1);
            r.go (1.5, [&rnd] (int i, int c) { return 0.35f * (rnd.nextFloat() * 2 - 1) + 0.4f * (float) std::sin (TWO_PI * (c ? 61.0 : 60.0) * i / SR); });
            float pk; const bool f = finite (r.L, pk) && finite (r.R, pk);
            ok = ok && f && pk < 2.5f; info << juce::String (pk, 2) << " ";
        }
        report ("8 presets sin errores ni picos locos (pico lineal)", ok, info);
    }
    // ---------------------------------------------------------------- 10. estado
    {
        TopMasteringRackProcessor a; a.setCurrentProgram (3); setP (a, "s2a_g2", 4.5f); a.uiScale = 0.85f;
        juce::MemoryBlock mb; a.getStateInformation (mb);
        TopMasteringRackProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool ok = std::abs (b.param ("s2a_g2") - 4.5f) < 0.06f && b.getCurrentProgram() == 3 && std::abs (b.uiScale.load() - 0.85f) < 0.01f;
        report ("Guarda y recupera ajustes, preset y tamano", ok, juce::String (b.param ("s2a_g2"), 2) + " dB, preset " + juce::String (b.getCurrentProgram()));
    }
    // ---------------------------------------------------------------- 11. interfaz
    {
        TopMasteringRackProcessor p; std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        const bool ok = ed != nullptr && ed->getWidth() > 600 && ed->getHeight() > 600;
        report ("La interfaz abre", ok, juce::String (ed ? ed->getWidth() : 0) + " x " + juce::String (ed ? ed->getHeight() : 0));
    }
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODO BIEN" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
