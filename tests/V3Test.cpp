// Prueba de Top Vocal Chain V3: DYNAMICS y TONE contra la referencia medida, gate, SFX, SPC POST / FLT POST y captura
#include "PluginProcessor.h"
#include "V3/EditorV3.h"
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-46s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }

static void set (TopVocalChainProcessor& p, const char* id, float v) { auto* x = p.apvts.getParameter (id); x->setValueNotifyingHost (x->convertTo0to1 (v)); }

// Procesa una senal y devuelve la salida (canal izquierdo)
static std::vector<float> run (std::vector<std::pair<const char*, float>> prm, std::function<float (int)> gen, int blocks = 120)
{
    TopVocalChainProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512);
    for (auto* id : { "tune_on", "pre_on", "eq_on", "comp_on", "rev_on", "dly_on", "wide_on", "air_on", "limit_on" }) set (p, id, 0);
    for (auto& [id, v] : prm) set (p, id, v);
    p.prepareToPlay (48000, 512);
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; std::vector<float> out;
    for (int k = 0; k < blocks; ++k)
    {
        for (int i = 0; i < 512; ++i) { const float v = gen (k * 512 + i); b.setSample (0, i, v); b.setSample (1, i, v); }
        p.processBlock (b, m);
        for (int i = 0; i < 512; ++i) out.push_back (b.getSample (0, i));
    }
    out.erase (out.begin(), out.begin() + std::min ((int) out.size(), p.getLatencySamples()));   // quitar la latencia
    out.resize ((size_t) blocks * 512, 0.0f);
    return out;
}
static double rmsDb (const std::vector<float>& v, size_t from, size_t to) { double s = 0; for (size_t i = from; i < to; ++i) s += v[i] * v[i]; return 10 * std::log10 (s / (double) (to - from) + 1e-20); }
static double toneDb (const std::vector<float>& v, double hz, size_t from, size_t to)
{
    double re = 0, im = 0; for (size_t i = from; i < to; ++i) { const double ph = 6.283185307 * hz * i / 48000.0; re += v[i] * std::cos (ph); im += v[i] * std::sin (ph); }
    return 20 * std::log10 (2.0 * std::sqrt (re * re + im * im) / (double) (to - from) + 1e-12);
}

// --render entrada.f32 salida.f32 [id=valor ...]: float32 estereo intercalado a 48 kHz (para comparar con la referencia)
static int renderFile (int argc, char** argv)
{
    juce::File in (argv[2]); juce::MemoryBlock mb; in.loadFileAsData (mb);
    const int frames = (int) (mb.getSize() / 8); const float* src = (const float*) mb.getData();
    TopVocalChainProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512);
    for (auto* id : { "tune_on", "pre_on", "eq_on", "comp_on", "rev_on", "dly_on", "wide_on", "air_on", "limit_on", "sfx_on" }) set (p, id, 0);
    for (int a = 4; a < argc; ++a) { juce::String kv (argv[a]); set (p, kv.upToFirstOccurrenceOf ("=", false, false).toRawUTF8(), kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue()); }
    p.prepareToPlay (48000, 512);
    const int lat = p.getLatencySamples();
    std::vector<float> out ((size_t) frames * 2, 0.0f);
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
    for (int pos = 0; pos < frames + lat; pos += 512)
    {
        for (int i = 0; i < 512; ++i) { const int k = pos + i; for (int c = 0; c < 2; ++c) b.setSample (c, i, k < frames ? src[2 * k + c] : 0.0f); }
        p.processBlock (b, m);
        for (int i = 0; i < 512; ++i) { const int k = pos + i - lat; if (k >= 0 && k < frames) for (int c = 0; c < 2; ++c) out[(size_t) (2 * k + c)] = b.getSample (c, i); }
    }
    juce::File o (argv[3]); o.deleteFile(); o.appendData (out.data(), out.size() * sizeof (float));
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 3 && juce::String (argv[1]) == "--render") return renderFile (argc, argv);
    auto sine = [] (double hz, double a) { return [=] (int i) { return (float) (a * std::sin (6.283185307 * hz * i / 48000.0)); }; };

    // GATE: expansor 1:2 como la referencia (GATE 50 % -> umbral -48 dB: un tono a -55 dBFS baja 7 dB; -70 dBFS baja 22 dB)
    {
        auto lvl = [&] (float thr, double db) { auto o = run ({ { "gate_thr", thr } }, sine (1000, std::pow (10.0, db / 20.0)), 60); return toneDb (o, 1000, 15000, 30000) - db; };
        const double a = lvl (-48, -55), b = lvl (-48, -70), c = lvl (-48, -30), d = lvl (0, -20);
        report ("GATE = referencia (expansor 1:2)", std::abs (a + 7) < 0.5 && std::abs (b + 22) < 0.5 && std::abs (c) < 0.2 && std::abs (d + 20) < 0.7,
                juce::String::formatted ("-55: %.1f (-7), -70: %.1f (-22), -30: %.1f (0), GATE max a -20: %.1f (-20) dB", a, b, c, d));
    }
    // DYNAMICS: curva estatica de los 7 modos (COMP 50 %) y COMP 25 / 100 % contra la referencia (ganancia en 1 kHz)
    {
        struct Ref { const char* name; int mode; float comp; float g[4]; float tol; };
        static const Ref refs[] {
            { "Opto + FET", 0, 50, { 17.65f, 11.46f, 4.01f, -4.64f }, 0.3f }, { "Smooth", 1, 50, { 18.07f, 10.63f, 3.13f, -5.04f }, 0.4f },
            { "VCA + FET", 2, 50, { 17.46f, 10.67f, 1.70f, -7.20f }, 0.4f }, { "Mobius", 3, 50, { 17.80f, 11.23f, 2.67f, -6.11f }, 0.4f },
            { "Vox Bus", 4, 50, { 13.35f, 9.73f, 5.29f, -1.00f }, 0.3f }, { "Tube + FET", 5, 50, { 17.25f, 8.14f, 3.54f, -4.14f }, 1.3f },
            { "FET", 6, 50, { 11.75f, 9.54f, 3.21f, -3.35f }, 1.0f }, { "COMP 25 %", 0, 25, { 7.93f, 6.64f, 3.57f, -3.10f }, 0.3f },
            { "COMP 100 %", 0, 100, { 36.25f, 19.38f, 10.72f, 2.07f }, 0.5f } };
        static const double lv[4] { -40, -20, -10, 0 };
        for (auto& r : refs)
        {
            float worst = 0; juce::String got;
            for (int i = 0; i < 4; ++i)
            {
                auto o = run ({ { "comp_on", 1 }, { "x_dyn_mode", (float) r.mode }, { "x_comp", r.comp } }, sine (1000, std::pow (10.0, lv[i] / 20.0)), 40);
                const float g = (float) (toneDb (o, 1000, 12000, 20000) - lv[i]);
                worst = std::max (worst, std::abs (g - r.g[i])); got << juce::String (g, 1) << (i < 3 ? " / " : "");
            }
            report ((juce::String ("DYNAMICS = ref: ") + r.name).toRawUTF8(), worst < r.tol, "ganancia -40/-20/-10/0 dBFS: " + got + juce::String::formatted ("  (error max %.2f dB)", worst));
        }
    }
    // DYNAMICS: ataque y release (salto -30 -> -10 dBFS durante 0.5 s) contra la referencia
    {
        auto step = [] (int i) { const double a = (i >= 96000 && i < 120000) ? 0.316228 : 0.0316228; return (float) (a * std::sin (6.283185307 * 1000.0 * i / 48000.0)); };
        auto gainAt = [] (const std::vector<float>& o, double t)
        {
            const int c = (int) (t * 48000), h = 24; double re = 0, im = 0;
            for (int i = c - h; i < c + h; ++i) { const double ph = 6.283185307 * 1000.0 * i / 48000.0; re += o[(size_t) i] * std::cos (ph); im += o[(size_t) i] * std::sin (ph); }
            const double amp = 2.0 * std::sqrt (re * re + im * im) / (2 * h), in = (c >= 96000 && c < 120000) ? 0.316228 : 0.0316228;
            return 20.0 * std::log10 (amp / in + 1e-12);
        };
        struct Ref { const char* name; int mode; float up3, up300, dn100; };
        static const Ref refs[] { { "Opto + FET", 0, 1.7f, 3.9f, 9.9f }, { "VCA + FET", 2, 0.3f, 1.7f, 15.2f }, { "Vox Bus", 4, 4.7f, 5.3f, 8.4f }, { "FET", 6, 6.4f, 3.2f, 11.7f } };
        for (auto& r : refs)
        {
            auto o = run ({ { "comp_on", 1 }, { "x_dyn_mode", (float) r.mode }, { "x_comp", 50 } }, step, 300);
            const double a = gainAt (o, 2.003), b = gainAt (o, 2.3), c = gainAt (o, 2.6);
            const double e = std::max ({ std::abs (a - r.up3), std::abs (b - r.up300), std::abs (c - r.dn100) });
            report ((juce::String ("Ataque/release = ref: ") + r.name).toRawUTF8(), e < 1.5,
                    juce::String::formatted ("+3 ms %.1f (%.1f), +300 ms %.1f (%.1f), release +100 ms %.1f (%.1f) dB", a, r.up3, b, r.up300, c, r.dn100));
        }
    }
    // COLOR: brillante en 0 %, oscuro en 100 % (diferencia contra 50 %, ref: 200 Hz -2.4 / +2.5, 12 kHz +3.0 / -20.2)
    {
        auto g = [&] (float col, double hz) { auto o = run ({ { "comp_on", 1 }, { "x_color", col } }, sine (hz, 0.001), 60); return toneDb (o, hz, 15000, 30000); };
        const double b2 = g (0, 200) - g (50, 200), d2 = g (100, 200) - g (50, 200), b12 = g (0, 12000) - g (50, 12000), d12 = g (100, 12000) - g (50, 12000);
        report ("COLOR = referencia", std::abs (b2 + 2.4) < 0.8 && std::abs (d2 - 2.5) < 1.0 && std::abs (b12 - 3.0) < 1.0 && std::abs (d12 + 20.2) < 2.0,
                juce::String::formatted ("200 Hz %+.1f / %+.1f, 12 kHz %+.1f / %+.1f dB", b2, d2, b12, d12));
    }
    // DE-ESS: tono de 8 kHz a -12 dBFS (ref: 50 % -> -9.6 dB, 100 % -> -14.9 dB, FOCUS maximo -> 0)
    {
        auto g = [&] (float amt, float focus) { auto o = run ({ { "comp_on", 1 }, { "x_comp", 0 }, { "x_deess", amt }, { "x_focus", focus } }, sine (8000, 0.251), 60); return toneDb (o, 8000, 15000, 30000) + 12.0; };
        const double a = g (50, 10000), b = g (100, 10000), c = g (50, 20000), d = g (0, 10000);
        report ("DE-ESS = referencia", std::abs (a + 9.6) < 1.0 && std::abs (b + 14.9) < 1.0 && std::abs (c) < 2.5 && std::abs (d) < 0.1,
                juce::String::formatted ("50 %%: %.1f (-9.6), 100 %%: %.1f (-14.9), FOCUS max: %.1f (0), apagado %.1f dB", a, b, c, d));
    }
    // TONE: curvas contra la referencia (dB en la frecuencia indicada)
    {
        struct Ref { const char* name; std::vector<std::pair<const char*, float>> prm; double hz; float db; };
        static const std::vector<Ref> refs {
            { "LOW +100 (200 Hz)", { { "x_low", 100 } }, 200, 16.1f }, { "MID +100 (6 kHz)", { { "x_mid", 100 } }, 6000, 11.7f },
            { "HIGH +100 (14 kHz)", { { "x_high", 100 } }, 14000, 16.0f }, { "AIR+ 100 (16 kHz)", { { "x_air", 100 } }, 16000, 23.5f },
            { "Low Cut 693 Hz (320 Hz)", { { "x_lc", 693 } }, 320, -20.2f }, { "High Cut 632 Hz (1.28 kHz)", { { "x_hc", 632 } }, 1280, -18.5f },
            { "CLEAR todo +100 (1 kHz)", { { "x_tone_mode", 1 }, { "x_low", 100 }, { "x_mid", 100 }, { "x_high", 100 } }, 1000, 11.6f },
            { "VINTAGE todo +100 (1.5 kHz)", { { "x_tone_mode", 2 }, { "x_low", 100 }, { "x_mid", 100 }, { "x_high", 100 } }, 1500, 17.1f },
            { "CITY todo +100 (1 kHz)", { { "x_tone_mode", 5 }, { "x_low", 100 }, { "x_mid", 100 }, { "x_high", 100 } }, 1000, 4.8f },
            { "SCULPT todo +100 (1 kHz)", { { "x_tone_mode", 6 }, { "x_low", 100 }, { "x_mid", 100 }, { "x_high", 100 } }, 1000, 5.6f } };
        float worst = 0; juce::String at;
        for (auto& r : refs)
        {
            auto prm = r.prm; prm.push_back ({ "eq_on", 1 });
            auto o = run (prm, sine (r.hz, 0.01), 60);
            const float e = std::abs ((float) (toneDb (o, r.hz, 15000, 30000) + 40.0) - r.db);
            if (e > worst) { worst = e; at = r.name; }
        }
        report ("TONE = referencia (10 puntos)", worst < 1.0f, juce::String::formatted ("error max %.2f dB", worst) + " (" + at + ")");
        auto flat = run ({ { "eq_on", 1 }, { "x_tone_mode", 2 } }, sine (1000, 0.1), 40);
        report ("TONE plano no cambia el sonido", std::abs (toneDb (flat, 1000, 12000, 20000) + 20.0) < 0.01, juce::String::formatted ("1 kHz %.3f dB", toneDb (flat, 1000, 12000, 20000) + 20.0));
    }
    // SFX: cada tipo cambia el sonido sin explotar el volumen
    {
        auto dry = run ({}, sine (440, 0.3));
        const double d3 = toneDb (dry, 1320, 20000, 60000);
        const char* names[] { "Tape Sat", "Tube", "Radio", "Lo-Fi", "Crush" };
        for (int t = 0; t < 5; ++t)
        {
            auto w = run ({ { "sfx_on", 1 }, { "sfx_type", (float) t }, { "sfx_amt", 70 } }, sine (440, 0.3));
            const double lvl = rmsDb (w, 20000, 60000) - rmsDb (dry, 20000, 60000);
            double diff = 0; for (size_t i = 20000; i < 60000; ++i) diff += std::abs (w[i] - dry[i]);
            bool finite = true; for (float v : w) finite &= std::isfinite (v);
            report ((juce::String ("SFX ") + names[t]).toRawUTF8(), finite && diff / 40000 > 0.005 && lvl > -15 && lvl < 6,
                    juce::String::formatted ("nivel %+.1f dB, 3er armonico %.1f -> %.1f dB", lvl, d3, toneDb (w, 1320, 20000, 60000)));
        }
    }
    // SPC POST: con el SFX despues del espacio, la cola de la reverb tambien se satura
    {
        auto burst = [] (int i) { return i < 4800 ? (float) (0.5 * std::sin (6.283185307 * 300.0 * i / 48000.0)) : 0.0f; };
        auto pre = run ({ { "rev_on", 1 }, { "rev_mix", 60 }, { "sfx_on", 1 }, { "sfx_type", 4 }, { "sfx_amt", 100 }, { "sfx_pre_space", 1 } }, burst, 60);
        auto post = run ({ { "rev_on", 1 }, { "rev_mix", 60 }, { "sfx_on", 1 }, { "sfx_type", 4 }, { "sfx_amt", 100 }, { "sfx_pre_space", 0 } }, burst, 60);
        const double tPre = rmsDb (pre, 12000, 30000), tPost = rmsDb (post, 12000, 30000);
        report ("SPC POST cambia el orden SFX / espacio", std::abs (tPre - tPost) > 1.0, juce::String::formatted ("cola: SFX antes %.1f dB, despues %.1f dB", tPre, tPost));
    }
    // FLT POST: los filtros se aplican despues del SFX (quitan los graves que crea la distorsion)
    {
        auto a = run ({ { "sfx_on", 1 }, { "sfx_type", 4 }, { "sfx_amt", 100 }, { "eq_on", 1 }, { "x_lc", 400 } }, sine (100, 0.3));
        auto b = run ({ { "sfx_on", 1 }, { "sfx_type", 4 }, { "sfx_amt", 100 }, { "eq_on", 1 }, { "x_lc", 400 }, { "flt_post", 1 } }, sine (100, 0.3));
        const double la = toneDb (a, 100, 20000, 60000), lb = toneDb (b, 100, 20000, 60000);
        report ("FLT POST filtra despues del SFX", lb < la - 6, juce::String::formatted ("100 Hz: %.1f -> %.1f dB", la, lb));
    }
    // Editor V3 y captura
    {
        TopVocalChainProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512);
        set (p, "comp_on", 1); set (p, "x_deess", 40); set (p, "eq_on", 1); set (p, "x_low", 30); set (p, "x_air", 40); set (p, "sfx_on", 1); set (p, "gate_thr", -50);
        set (p, "rev_on", 1); set (p, "dly_on", 1); set (p, "rev_duck", 32); set (p, "dly_duck", 17); set (p, "air_high", 45);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);
        report ("Editor V3 abre", dynamic_cast<tvc3::EditorV3*> (ed.get()) != nullptr, juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight()));
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; double ph = 0; juce::Random rnd (5);
        for (int k = 0; k < 300; ++k)
        {
            for (int i = 0; i < 512; ++i)
            {
                const double tt = (k * 512 + i) / 48000.0;
                ph += 440.0 * std::pow (2.0, (57.0 + 3.0 * std::floor (std::fmod (tt, 2.4) / 0.8) - 69.0) / 12.0) / 48000.0;
                float v = 0; for (int h = 1; h < 10; ++h) v += (float) std::sin (6.283185307 * h * ph) / (h * 1.3f);
                v = v * 0.25f + (std::fmod (tt, 1.3) < 0.08 ? (rnd.nextFloat() - 0.5f) * 0.3f : 0.0f);
                b.setSample (0, i, v); b.setSample (1, i, v);
            }
            p.processBlock (b, m);
            if (k % 3 == 0) if (auto* e = dynamic_cast<tvc3::EditorV3*> (ed.get())) e->tickNow();
        }
        if (argc > 2 && juce::String (argv[1]) == "--snapshot")
        {
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
            f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
            std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        }
    }
    std::printf (fails == 0 ? "TODAS LAS PRUEBAS OK\n" : "%d FALLOS\n", fails);
    return fails;
}
