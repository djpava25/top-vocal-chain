// Pruebas de Top Andromeda: paso limpio, apagado y mezcla alineados con la latencia, bloques grandes,
// afinacion, EQ, presets (sin tocar la tonalidad), estado, escalas, asistente e interfaz.
#include "Processor.h"
#include "Editor.h"
#include <cstdio>
#include <complex>

using namespace andro;
static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-48s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static void setP (Processor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static const double SR = 48000.0;
using Vec = std::vector<float>;
using Init = std::initializer_list<std::pair<const char*, float>>;

// Todo neutro salvo lo que se pida: sin afinacion, compresion, magia ni espacio
static const Init neutral { { "tune_on", 0 }, { "comp_on", 0 }, { "magic_on", 0 }, { "rev_on", 0 }, { "dly_on", 0 }, { "eq_on", 0 } };

static std::unique_ptr<Processor> make (Init base, Init v = {}, int block = 512)
{
    auto p = std::make_unique<Processor>();
    for (auto& [id, val] : base) setP (*p, id, val);
    for (auto& [id, val] : v) setP (*p, id, val);
    p->setPlayConfigDetails (2, 2, SR, block);
    p->prepareToPlay (SR, block);
    return p;
}
static Vec run (Processor& p, const Vec& x, int block = 512)
{
    Vec y (x.size());
    juce::AudioBuffer<float> b (2, block);
    for (size_t pos = 0; pos < x.size(); pos += (size_t) block)
    {
        const int n = (int) std::min<size_t> ((size_t) block, x.size() - pos);
        b.setSize (2, n, false, false, true);
        for (int i = 0; i < n; ++i) { b.setSample (0, i, x[pos + (size_t) i]); b.setSample (1, i, x[pos + (size_t) i]); }
        juce::MidiBuffer m; p.processBlock (b, m);
        for (int i = 0; i < n; ++i) y[pos + (size_t) i] = b.getSample (0, i);
    }
    return y;
}
static Vec sine (double f, double db, double sec)
{
    Vec x ((size_t) (sec * SR)); const double a = std::pow (10.0, db / 20.0);
    for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (a * std::sin (2 * juce::MathConstants<double>::pi * f * (double) i / SR));
    return x;
}
// "Voz" de prueba: tono con armonicos, vibrato y pausas
static Vec voice (double f0, double db, double sec)
{
    Vec x ((size_t) (sec * SR)); const double a = std::pow (10.0, db / 20.0);
    double ph = 0.0;
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double t = (double) i / SR;
        const double f = f0 * (1.0 + 0.012 * std::sin (2 * juce::MathConstants<double>::pi * 5.5 * t));
        ph += 2 * juce::MathConstants<double>::pi * f / SR;
        double s = 0.0;
        for (int h = 1; h <= 12; ++h) s += std::sin (ph * h) / (double) h * (h == 3 ? 1.6 : 1.0);
        const double env = std::fmod (t, 2.0) < 1.6 ? 1.0 : 0.0;
        x[i] = (float) (a * 0.5 * s * env);
    }
    return x;
}
static double ampDb (const Vec& y, double f)
{
    std::complex<double> s; const size_t a = y.size() / 2;
    for (size_t i = a; i < y.size(); ++i) s += (double) y[i] * std::polar (1.0, -2 * juce::MathConstants<double>::pi * f * (double) i / SR);
    return 20.0 * std::log10 (2.0 * std::abs (s) / (double) (y.size() - a) + 1e-15);
}
static bool finite (const Vec& y) { for (auto v : y) if (! std::isfinite (v)) return false; return true; }
static double maxErrAligned (const Vec& x, const Vec& y, int lat)
{
    double e = 0.0;
    for (size_t i = (size_t) lat + 2000; i < y.size(); ++i) e = std::max (e, (double) std::abs (y[i] - x[i - (size_t) lat]));
    return e;
}
// frecuencia por cruces por cero (segunda mitad)
static double zcFreq (const Vec& y)
{
    const size_t a = y.size() / 2; int n = 0; double first = -1, last = -1;
    for (size_t i = a + 1; i < y.size(); ++i)
        if (y[i - 1] <= 0.0f && y[i] > 0.0f)
        {
            const double t = (double) (i - 1) + y[i - 1] / (double) (y[i - 1] - y[i]);
            if (first < 0) first = t; last = t; ++n;
        }
    return n > 1 ? SR * (n - 1) / (last - first) : 0.0;
}

//==============================================================================
static void testPassAndBypass()
{
    {
        auto p = make (neutral);
        const auto x = sine (1000.0, -18.0, 0.6);
        const auto y = run (*p, x);
        const double g = ampDb (y, 1000.0) + 18.0;
        report ("Neutro: 1 kHz pasa sin cambio de nivel", std::abs (g) < 0.5 && finite (y), juce::String (g, 2) + " dB");
    }
    {
        auto p = make ({}, { { "bypass", 1 } });
        const auto x = sine (440.0, -12.0, 0.6);
        const auto y = run (*p, x);
        const double e = maxErrAligned (x, y, p->getLatencySamples());
        report ("Apagado: sale el original alineado", e < 1.0e-5, "latencia " + juce::String (p->getLatencySamples()) + ", error " + juce::String (e, 7));
    }
    {
        auto p = make ({}, { { "mix", 0 } });
        const auto x = sine (330.0, -12.0, 0.6);
        const auto y = run (*p, x);
        const double e = maxErrAligned (x, y, p->getLatencySamples());
        report ("Mezcla 0 %: sale el original alineado", e < 1.0e-5, "error " + juce::String (e, 7));
    }
}

static void testBigBlocks()
{
    // El DAW prepara con 512 y despues manda 4096: se procesa en trozos, igual que con bloques de 512
    const auto x = voice (220.0, -14.0, 1.5);
    auto a = make ({}, { { "rev_amt", 20 }, { "dly_amt", 15 } }, 512);
    auto b = make ({}, { { "rev_amt", 20 }, { "dly_amt", 15 } }, 512);
    const auto ya = run (*a, x, 512);
    const auto yb = run (*b, x, 4096);
    double e = 0.0;
    for (size_t i = 0; i < ya.size(); ++i) e = std::max (e, (double) std::abs (ya[i] - yb[i]));
    report ("Bloques de 4096 tras preparar con 512", e < 1.0e-6 && finite (yb), "diferencia " + juce::String (e, 8));

    // cambiar a En vivo en plena reproduccion no rompe el audio
    auto c = make ({});
    auto y1 = run (*c, voice (200.0, -14.0, 0.5));
    setP (*c, "mode", 1);
    auto y2 = run (*c, voice (200.0, -14.0, 0.5));
    report ("Cambio Estudio -> En vivo sin cortes raros", finite (y1) && finite (y2), "ok");
}

static void testTune()
{
    // 30 cents alto (447.7 Hz) con escala cromatica -> La 440, en Estudio y En vivo
    const double in = 440.0 * std::exp2 (0.30 / 12.0);
    for (int mode = 0; mode < 2; ++mode)
    {
        auto p = make (neutral, { { "mode", (float) mode }, { "tune_on", 1 }, { "tune_scale", 2 }, { "tune_mask", 4095 }, { "tune_speed", 10 }, { "tune_amount", 100 } });
        const double f = zcFreq (run (*p, sine (in, -12.0, 1.6)));
        const double cents = 1200.0 * std::log2 (f / 440.0);
        report (mode == 0 ? "Afinacion Estudio: 30 ct alto -> La 440" : "Afinacion En vivo: 30 ct alto -> La 440", std::abs (cents) < 4.0, juce::String (cents, 1) + " ct");
    }
    auto q = make (neutral, { { "tune_on", 0 } });
    const double f2 = zcFreq (run (*q, sine (in, -12.0, 1.0)));
    report ("Afinacion apagada: queda igual", std::abs (f2 - in) < 1.5, juce::String (f2, 1) + " Hz");
}

static void testEq()
{
    auto p = make (neutral, { { "eq_on", 1 }, { "eq1_on", 0 }, { "eq4_on", 1 }, { "eq4_type", (float) eqBell }, { "eq4_freq", 1000 }, { "eq4_gain", 9 }, { "eq4_q", 1 } });
    const double g = ampDb (run (*p, sine (1000.0, -30.0, 0.6)), 1000.0) + 30.0;
    report ("EQ: campana +9 dB en 1 kHz", std::abs (g - 9.0) < 0.6, juce::String (g, 2) + " dB");
    const double m = p->eqMagnitudeDb (1000.0);
    report ("EQ: la grafica muestra lo mismo", std::abs (m - 9.0) < 0.2, juce::String (m, 2) + " dB");
    auto h = make (neutral, { { "eq_on", 1 }, { "eq1_on", 1 }, { "eq1_freq", 120 } });
    const double lo = ampDb (run (*h, sine (40.0, -20.0, 0.8)), 40.0) + 20.0;
    report ("EQ: pasa altos 120 Hz baja 40 Hz", lo < -12.0, juce::String (lo, 1) + " dB");
}

static void testTone()
{
    auto p = make (neutral, { { "tone_profile", 3 } });
    const double hi = ampDb (run (*p, sine (14000.0, -30.0, 0.5)), 14000.0) + 30.0;
    report ("Tono Aireado sube los agudos", hi > 2.0 && hi < 4.5, juce::String (hi, 2) + " dB");
}

static void testDynamicsAndSpace()
{
    auto p = make (neutral, { { "comp_on", 1 }, { "comp_amt", 80 }, { "deess_amt", 0 }, { "color", 0 } });
    const auto y = run (*p, sine (300.0, -6.0, 0.8));
    const float gr = p->meters.grDb.load();
    report ("Compresor reduce con voz fuerte", gr < -3.0f && finite (y), juce::String (gr, 1) + " dB");
    auto r = make (neutral, { { "rev_on", 1 }, { "rev_amt", 40 } });
    Vec x = sine (500.0, -12.0, 0.3); x.resize ((size_t) (SR * 1.3), 0.0f);
    const auto yr = run (*r, x);
    double tail = 0.0; for (size_t i = (size_t) (SR * 0.6); i < (size_t) (SR * 0.9); ++i) tail = std::max (tail, (double) std::abs (yr[i]));
    report ("Reverb deja cola despues de la nota", tail > 1.0e-3, juce::String (juce::Decibels::gainToDecibels (tail), 1) + " dBFS");
}

static void testPresetsAndState()
{
    auto p = make ({});
    setP (*p, "tune_key", 7); setP (*p, "tune_scale", 1); setP (*p, "tune_mask", (float) maskFor (7, 1));
    bool keyKept = true;
    for (int i = 0; i < Processor::numFactoryPresets(); ++i)
    {
        p->applyFactoryPreset (i);
        keyKept = keyKept && (int) p->get (pTuneKey) == 7 && (int) p->get (pTuneScale) == 1;
    }
    report ("Presets: la tonalidad de la cancion se queda", keyKept, juce::String (Processor::numFactoryPresets()) + " presets");
    report ("El DAW ve un solo programa", p->getNumPrograms() == 1, "cambiar de programa no borra ajustes");

    p->applyFactoryPreset (4);
    setP (*p, "eq3_gain", -4.5f);
    juce::MemoryBlock mb; p->getStateInformation (mb);
    auto q = std::make_unique<Processor>();
    q->setStateInformation (mb.getData(), (int) mb.getSize());
    bool same = true;
    for (int i = 0; i < numPids; ++i) same = same && std::abs (p->get ((Pid) i) - q->get ((Pid) i)) < 1.0e-4f;
    same = same && std::abs (q->eqGet (2, efGain) + 4.5f) < 1.0e-3f;
    report ("Estado: se guarda y se carga igual", same && q->currentPresetName == p->currentPresetName, q->currentPresetName);
}

static void testScales()
{
    report ("11 escalas", scaleNames().size() == numScales && numScales == 11, juce::String (scaleNames().size()));
    const bool major = maskFor (0, 0) == 0b101010110101;      // C D E F G A B
    const bool dorianD = maskFor (2, 8) == maskFor (0, 0);    // D dorica = notas de C mayor
    const bool phrygE = maskFor (4, 10) == maskFor (0, 0);    // E frigia = notas de C mayor
    const bool mixoG = maskFor (7, 9) == maskFor (0, 0);      // G mixolidia = notas de C mayor
    report ("Escalas: mayor, dorica, frigia y mixolidia", major && dorianD && phrygE && mixoG, "ok");
}

static void testAssist()
{
    auto p = make ({});
    p->startListening();
    const auto x = voice (196.0, -16.0, 16.0);
    run (*p, x);
    const bool ready = p->getAssistState() == Processor::AssistState::ready;
    const bool ok = ready && p->applyAssist();
    const auto& r = p->getReport();
    report ("Asistente: escucha hasta 15 s y aplica", ok, ok ? "tonalidad " + keyNames()[r.keyRoot] + (r.minor ? " menor" : " mayor") : juce::String ("sin resultado"));
    if (ok)
    {
        p->showOriginal (true);
        const bool orig = p->isShowingOriginal();
        p->showOriginal (false);
        report ("Asistente: Original / Asistida", orig && ! p->isShowingOriginal(), "ok");
    }
}

//==============================================================================
static int snapshot (const char* dirPath)
{
    juce::File dir (dirPath); dir.createDirectory();
    auto p = make ({}, { { "rev_amt", 16 }, { "dly_amt", 9 }, { "magic_amt", 28 } });
    p->startListening();
    run (*p, voice (196.0, -16.0, 16.0));
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    auto* e = dynamic_cast<Editor*> (ed.get());
    auto& panel = e->getPanel();
    const auto x = voice (196.0, -14.0, 1.0);
    juce::AudioBuffer<float> b (2, 512);
    auto feed = [&]
    {
        for (size_t pos = 0; pos + 512 <= x.size(); pos += 512)
        {
            for (int i = 0; i < 512; ++i) { b.setSample (0, i, x[pos + (size_t) i]); b.setSample (1, i, x[pos + (size_t) i]); }
            juce::MidiBuffer m; p->processBlock (b, m);
            if ((pos / 512) % 3 == 0) panel.tick();
        }
    };
    auto shot = [&] (const juce::String& name)
    {
        feed();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f = dir.getChildFile (name); f.deleteFile();
        juce::FileOutputStream fo (f); juce::PNGImageFormat png; png.writeImageToStream (img, fo);
        std::printf ("captura %s\n", f.getFullPathName().toRawUTF8());
    };
    panel.setView (0); shot ("1-asistente.png");
    panel.setView (1); shot ("2-simple.png");
    const char* tabs[] { "3-eq.png", "4-afinacion.png", "5-dinamica.png", "6-tono.png", "7-espacio.png", "8-magia.png" };
    panel.setView (2);
    for (int t = 0; t < 6; ++t) { panel.setTab (t); shot (tabs[t]); }
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc >= 3 && juce::String (argv[1]) == "--snapshot") return snapshot (argv[2]);
    testPassAndBypass();
    testBigBlocks();
    testTune();
    testEq();
    testTone();
    testDynamicsAndSpace();
    testPresetsAndState();
    testScales();
    testAssist();
    {
        auto p = make ({});
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        auto& panel = dynamic_cast<Editor*> (ed.get())->getPanel();
        for (int v = 0; v < 3; ++v) { panel.setView (v); panel.tick(); }
        for (int t = 0; t < 6; ++t) { panel.setTab (t); panel.tick(); }
        ed->setSize (MainPanel::W * 3 / 2, MainPanel::H * 3 / 2);
        report ("Interfaz: vistas, pestanas y tamano", std::abs (p->uiScale.load() - 1.5f) < 0.01f, "escala " + juce::String (p->uiScale.load(), 2));
    }
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODO OK" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
