// Pruebas de Top 73 V2 (ajustado a la referencia medida)
#include "Top73Processor.h"
#include "Top73Editor.h"
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-48s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 48000.0, TWO_PI = 6.283185307179586;
static void setP (Top73Processor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static std::vector<float> run (Top73Processor& p, double hz, float amp = 0.01f, double secs = 0.8)
{
    p.setPlayConfigDetails (2, 2, SR, 512); p.prepareToPlay (SR, 512);
    juce::AudioBuffer<float> b (2, 512); std::vector<float> out; double ph = 0;
    for (int blk = 0; blk < (int) (SR * secs / 512); ++blk)
    {
        for (int i = 0; i < 512; ++i) { const float v = amp * (float) std::sin (ph); ph += TWO_PI * hz / SR; b.setSample (0, i, v); b.setSample (1, i, v); }
        juce::MidiBuffer m; p.processBlock (b, m);
        for (int i = 0; i < 512; ++i) out.push_back (b.getSample (0, i));
    }
    return out;
}
static float level (const std::vector<float>& x, double hz, double t0 = 0.4, double t1 = 0.78)
{
    double re = 0, im = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i) { const double w = 0.5 - 0.5 * std::cos (TWO_PI * (i - a) / (b - a)); re += x[(size_t) i] * w * std::cos (TWO_PI * hz * i / SR); im += x[(size_t) i] * w * std::sin (TWO_PI * hz * i / SR); }
    return (float) (20 * std::log10 (std::sqrt (re * re + im * im) / (b - a) * 4 + 1e-12));
}
template <typename F> static float with (F setup, double hz, float amp = 0.01f) { Top73Processor p; setup (p); return level (run (p, hz, amp), hz) - 20.0f * std::log10 (amp); }
static int micIdx (int db) { return (db - 20) / 5; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 3 && juce::String (argv[1]) == "--renderp")         // --renderp entrada.f32 salida.f32 [id=valor ...] (estereo float crudo, 48 kHz)
    {
        juce::File fin (argv[2]), fout (argv[3]); fout.deleteFile();
        juce::MemoryBlock mb; fin.loadFileAsData (mb);
        const int frames = (int) (mb.getSize() / (2 * sizeof (float)));
        const float* src = static_cast<const float*> (mb.getData());
        Top73Processor p;
        for (int a = 4; a < argc; ++a) { auto kv = juce::StringArray::fromTokens (argv[a], "=", ""); if (kv.size() == 2) setP (p, kv[0], kv[1].getFloatValue()); }
        p.setPlayConfigDetails (2, 2, SR, 512); p.prepareToPlay (SR, 512);
        juce::AudioBuffer<float> b (2, 512); std::vector<float> out ((size_t) frames * 2);
        const int lat = p.getLatencySamples();
        for (int pos = 0; pos < frames + lat; pos += 512)
        {
            for (int i = 0; i < 512; ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, pos + i < frames ? src[(size_t) (pos + i) * 2 + (size_t) c] : 0.0f);
            juce::MidiBuffer m; p.processBlock (b, m);
            for (int i = 0; i < 512; ++i) { const int o = pos + i - lat; if (o >= 0 && o < frames) for (int c = 0; c < 2; ++c) out[(size_t) o * 2 + (size_t) c] = b.getSample (c, i); }
        }
        fout.replaceWithData (out.data(), out.size() * sizeof (float));
        return 0;
    }
    if (argc > 5 && juce::String (argv[1]) == "--render")          // --render entrada.f32 salida.f32 gainIdx sat3d (estereo float crudo, 48 kHz)
    {
        juce::File fin (argv[2]), fout (argv[3]); fout.deleteFile();
        juce::MemoryBlock mb; fin.loadFileAsData (mb);
        const int frames = (int) (mb.getSize() / (2 * sizeof (float)));
        const float* src = static_cast<const float*> (mb.getData());
        Top73Processor p; setP (p, "gain", (float) juce::String (argv[4]).getIntValue()); setP (p, "sat3d", (float) juce::String (argv[5]).getIntValue());
        p.setPlayConfigDetails (2, 2, SR, 512); p.prepareToPlay (SR, 512);
        juce::AudioBuffer<float> b (2, 512); std::vector<float> out ((size_t) frames * 2);
        const int lat = p.getLatencySamples();
        for (int pos = 0; pos < frames + lat; pos += 512)
        {
            for (int i = 0; i < 512; ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, pos + i < frames ? src[(size_t) (pos + i) * 2 + (size_t) c] : 0.0f);
            juce::MidiBuffer m; p.processBlock (b, m);
            for (int i = 0; i < 512; ++i) { const int o = pos + i - lat; if (o >= 0 && o < frames) for (int c = 0; c < 2; ++c) out[(size_t) o * 2 + (size_t) c] = b.getSample (c, i); }
        }
        fout.replaceWithData (out.data(), out.size() * sizeof (float));
        return 0;
    }
    if (argc > 1 && juce::String (argv[1]) == "--satmap")          // armonicos por posicion de la perilla roja (con AUTO)
    {
        for (int g = 0; g < 20; ++g)
        {
            juce::String row = n73::gainNames()[g].paddedRight (' ', 10);
            for (float inDb : { -24.0f, -18.0f, -12.0f })
            {
                Top73Processor p; setP (p, "gain", (float) g); setP (p, "sat3d", argc > 2 ? 0.0f : 1.0f);
                const float amp = std::pow (10.0f, inDb / 20.0f);
                auto o = run (p, 1000, amp, 1.0);
                const float f = level (o, 1000);
                double h = 0; for (int k = 2; k <= 9; ++k) h += std::pow (10.0, (level (o, 1000.0 * k) - f) / 10.0);
                row << juce::String::formatted ("| %+3.0f dBFS: THD %6.1f H2 %6.1f H3 %6.1f H5 %6.1f ", inDb, 10 * std::log10 (h + 1e-30), level (o, 2000) - f, level (o, 3000) - f, level (o, 5000) - f);
            }
            std::printf ("%s\n", row.toRawUTF8());
        }
        return 0;
    }
    if (argc > 2 && juce::String (argv[1]) == "--curves")          // curvas del EQ (CSV) para graficar
    {
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2])); f.deleteFile();
        juce::FileOutputStream os (f);
        auto row = [&os] (const juce::String& name, n73::Settings s)
        {
            n73::Settings flat; flat.gain = s.gain; flat.eq = s.eq;
            os << name;
            for (int i = 0; i <= 200; ++i) { const double hz = 20.0 * std::pow (1000.0, i / 200.0); os << "," << juce::String (n73::responseDb (s, hz) - n73::responseDb (flat, hz), 3); }
            os << "\n";
        };
        for (int lf = 1; lf <= 4; ++lf) for (float g : { 16.0f, -16.0f }) { n73::Settings s; s.lowFreq = lf; s.lowGain = g; row ("low" + juce::String (lf) + "_" + juce::String ((int) g), s); }
        for (int mf = 1; mf <= 6; ++mf) for (float g : { 18.0f, 9.0f, -18.0f }) { n73::Settings s; s.midFreq = mf; s.midGain = g; row ("mid" + juce::String (mf) + "_" + juce::String ((int) g), s); }
        for (float g : { 16.0f, 6.0f, -16.0f }) { n73::Settings s; s.hf = g; row ("hf_" + juce::String ((int) g), s); }
        for (int h = 1; h <= 4; ++h) { n73::Settings s; s.hpf = h; row ("hpf" + juce::String (h), s); }
        return 0;
    }
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        Top73Processor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 1);
        run (p, 300, 0.3f, 0.3);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true); if (argc > 4) ed->setSize (Top73Editor::W, Top73Editor::H);
        if (auto* te = dynamic_cast<Top73Editor*> (ed.get())) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }
    auto gi = [] (const char* name) { return (float) n73::gainNames().indexOf (name); };
    auto harm = [] (const std::vector<float>& o, double hz, int k) { return level (o, hz * k) - level (o, hz); };
    // 1. ganancia y respuesta del preamp contra la referencia medida
    {
        const float a = with ([&] (Top73Processor& p) { setP (p, "gain", gi ("LINE -10")); setP (p, "eq", 0); }, 1000, 0.0158f);
        const float b = with ([&] (Top73Processor& p) { setP (p, "gain", gi ("LINE +10")); setP (p, "eq", 0); }, 1000, 0.0158f);
        const float c = with ([&] (Top73Processor& p) { setP (p, "gain", gi ("MIC 30")); setP (p, "eq", 0); }, 1000, 0.0158f);
        report ("Ganancia: LINE -10 / LINE +10 / MIC 30 (ref)", std::abs (a - 9.88f) < 0.15f && std::abs (b + 10.21f) < 0.15f && std::abs (c - 26.85f) < 0.15f,
                juce::String::formatted ("%+.2f / %+.2f / %+.2f dB (ref +9.88 / -10.21 / +26.85)", a, b, c));
        auto rel = [] (int g, double hz) { n73::Settings s; s.gain = g; s.eq = false; return n73::responseDb (s, hz) - n73::responseDb (s, 1000.0); };
        const float l20 = rel ((int) gi ("LINE -10"), 20), m20 = rel ((int) gi ("MIC 30"), 20), m18 = rel ((int) gi ("MIC 30"), 18000);
        report ("Respuesta LINE / MIC (ref)", std::abs (l20 + 1.35f) < 0.3f && std::abs (m20 + 1.68f) < 0.3f && std::abs (m18 - 0.89f) < 0.3f,
                juce::String::formatted ("LINE 20 Hz %+.2f (-1.35), MIC 20 Hz %+.2f (-1.68), MIC 18 kHz %+.2f (+0.89)", l20, m20, m18));
    }
    // 2. distorsion: limpio hasta el recorte, piso de impares, trafos y recorte (contra la referencia)
    {
        auto runG = [&] (const char* g, double hz, float dbfs) { Top73Processor p; setP (p, "gain", gi (g)); setP (p, "eq", 0); return run (p, hz, std::pow (10.0f, dbfs / 20.0f)); };
        const auto o1 = runG ("LINE -10", 1000, -12), o2 = runG ("LINE -10", 1000, -36);
        report ("Limpio + piso de impares (ref H3 -79.2 / -58.5)", std::abs (harm (o1, 1000, 3) + 79.2f) < 1.5f && std::abs (harm (o2, 1000, 3) + 58.5f) < 2.0f && harm (o1, 1000, 2) < -90,
                juce::String::formatted ("-12 dBFS: H3 %.1f, H2 %.1f | -36 dBFS: H3 %.1f dB", harm (o1, 1000, 3), harm (o1, 1000, 2), harm (o2, 1000, 3)));
        const auto t1 = runG ("LINE +10", 100, 0), t2 = runG ("LINE -10", 100, -6);
        report ("Trafos en graves (ref 100 Hz: -58.8 / -69.6)", std::abs (harm (t1, 100, 3) + 58.8f) < 1.5f && std::abs (harm (t2, 100, 3) + 69.6f) < 1.5f,
                juce::String::formatted ("LINE +10 a 0 dBFS: H3 %.1f | LINE -10 a -6 dBFS: H3 %.1f dB", harm (t1, 100, 3), harm (t2, 100, 3)));
        const auto c1 = runG ("MIC 30", 1000, -12);
        const float f1 = level (c1, 1000);
        report ("Recorte (ref MIC 30 a -12: +11.39 dBFS, H2 -12.6)", std::abs (f1 - 11.39f) < 0.5f && std::abs (harm (c1, 1000, 2) + 12.6f) < 2.5f,
                juce::String::formatted ("%+.2f dBFS, H2 %.1f, H3 %.1f dB", f1, harm (c1, 1000, 2), harm (c1, 1000, 3)));
        const auto al = runG ("MIC 30", 7000, -6); const float fa = level (al, 7000); float alias = -200;
        for (double f = 300; f < 20000; f += 100) { bool h = false; for (int k = 1; k < 4; ++k) if (std::abs (f - 7000.0 * k) < 250) h = true; if (! h) alias = std::max (alias, level (al, f) - fa); }
        report ("Recorte 11 dB por encima sin aliasing", alias < -75, juce::String::formatted ("peor componente fuera de armonicos %.1f dB", alias));
    }
    // 3. EQ contra la referencia (relativo a EQ dentro y plano, perilla roja en LINE 0)
    {
        static const double fq[13] { 30, 60, 100, 200, 300, 500, 1000, 2000, 3000, 5000, 8000, 10000, 15000 };
        struct Ref { const char* name; float hf, mg; int mf; float lg; int lf, hp; float tol; float db[13]; };
        static const Ref refs[] {
            { "HIGH +12",          12.1f, 0, 0, 0, 0, 0, 0.3f, { -0.03f, -0.07f, -0.21f, -0.70f, -1.04f, -0.75f, 1.91f, 5.98f, 8.12f, 10.05f, 11.06f, 11.34f, 11.66f } },
            { "HIGH -12",         -12.1f, 0, 0, 0, 0, 0, 0.3f, { -0.02f, 0.05f, 0.17f, 0.60f, 0.91f, 0.76f, -1.36f, -5.11f, -7.31f, -9.55f, -10.88f, -11.30f, -11.78f } },
            { "MID 1.6k +12",      0, 12.1f, 3, 0, 0, 0, 1.5f, { 0.04f, 0.16f, 0.44f, 1.50f, 2.82f, 5.41f, 10.02f, 11.28f, 8.61f, 4.39f, 1.17f, 0.24f, 0.17f } },
            { "MID 4.8k -12",      0, -12, 5, 0, 0, 0, 1.5f, { 0.03f, 0.01f, -0.03f, -0.22f, -0.47f, -1.06f, -2.59f, -5.94f, -9.01f, -12.01f, -8.64f, -5.88f, -0.91f } },
            { "LOW 60 +12",        0, 0, 0, 12.1f, 2, 0, 1.0f, { 11.97f, 12.32f, 10.50f, 5.23f, 2.14f, -0.54f, -0.87f, -0.31f, -0.15f, -0.07f, -0.03f, -0.02f, -0.01f } },
            { "LOW 220 -12",       0, 0, 0, -12.1f, 4, 0, 1.0f, { -12.60f, -12.52f, -12.22f, -10.47f, -7.91f, -3.89f, -0.43f, 0.39f, 0.36f, 0.22f, 0.10f, 0.07f, 0.02f } },
            { "HPF 80",            0, 0, 0, 0, 0, 2, 0.5f, { -25.10f, -5.43f, -1.19f, -0.71f, -0.38f, -0.16f, -0.04f, -0.01f, -0.01f, -0.00f, -0.00f, -0.00f, -0.00f } },
            { "HPF 300",           0, 0, 0, 0, 0, 4, 0.5f, { -59.67f, -44.52f, -31.95f, -12.82f, -2.19f, -0.30f, -0.26f, -0.09f, -0.04f, -0.02f, -0.01f, -0.00f, -0.00f } } };
        n73::Settings flat; flat.gain = (int) gi ("LINE 0"); flat.midFreq = 0; flat.lowFreq = 0;
        for (auto& r : refs)
        {
            n73::Settings s = flat; s.hf = r.hf; s.midGain = r.mg; s.midFreq = r.mf; s.lowGain = r.lg; s.lowFreq = r.lf; s.hpf = r.hp;
            float worst = 0; double at = 0;
            for (int i = 0; i < 13; ++i) { const float e = std::abs (n73::responseDb (s, fq[i]) - n73::responseDb (flat, fq[i]) - r.db[i]); if (e > worst) { worst = e; at = fq[i]; } }
            report ((juce::String ("EQ = referencia: ") + r.name).toRawUTF8(), worst < r.tol, juce::String::formatted ("error max %.2f dB (en %d Hz)", worst, (int) at));
        }
        n73::Settings off = flat; off.eq = false;
        const float c1k = n73::responseDb (flat, 1000) - n73::responseDb (off, 1000), c20k = n73::responseDb (flat, 20000) - n73::responseDb (off, 20000) - c1k;
        report ("EQ dentro y plano colorea como la referencia", std::abs (c1k - 0.67f) < 0.1f && std::abs (c20k + 3.3f) < 0.3f, juce::String::formatted ("1 kHz %+.2f (+0.67), 20 kHz %+.2f dB (-3.3)", c1k, c20k));
        // el audio procesado sigue al analisis
        float worst = 0; juce::String at;
        for (auto [hf, lg, hz] : { std::tuple<float, float, double> { 12.0f, 0.0f, 10000.0 }, { 0.0f, 12.0f, 60.0 }, { -12.0f, 0.0f, 3000.0 } })
        {
            const float got = with ([&] (Top73Processor& p) { setP (p, "gain", gi ("LINE 0")); setP (p, "hf", hf); setP (p, "lowGain", lg); setP (p, "lowFreq", lg != 0 ? 2.0f : 0.0f); setP (p, "midFreq", 0); }, hz, 0.01f);
            n73::Settings s = flat; s.hf = hf; s.lowGain = lg; s.lowFreq = lg != 0 ? 2 : 0;
            const float e = std::abs (got - n73::responseDb (s, hz)); if (e > worst) { worst = e; at = juce::String (hz, 0) + " Hz"; }
        }
        report ("Audio procesado = analisis", worst < 0.3f, "error max " + juce::String (worst, 2) + " dB (" + at + ")");
    }
    // 4. AUTO y 3D (extras)
    {
        const float a = with ([&] (Top73Processor& p) { setP (p, "gain", gi ("MIC 30")); setP (p, "auto", 1); setP (p, "eq", 0); }, 1000, 0.0158f);
        const float b = with ([&] (Top73Processor& p) { setP (p, "gain", gi ("LINE 0")); setP (p, "auto", 1); setP (p, "eq", 0); }, 1000, 0.0158f);
        report ("AUTO: la perilla roja no cambia el volumen", std::abs (a - b) < 0.2f, juce::String::formatted ("MIC 30 %+.2f, LINE 0 %+.2f dB", a, b));
        Top73Processor p; setP (p, "gain", gi ("LINE -10")); setP (p, "eq", 0); setP (p, "sat3d", 1); setP (p, "auto", 1);
        const auto o = run (p, 1000, 0.25f);
        report ("3D (opcional) agrega armonicos", harm (o, 1000, 2) > -70, juce::String::formatted ("LINE -10 a -12 dBFS: H2 %.1f dB", harm (o, 1000, 2)));
    }
    // 5. power, fase, presets, estado, editor
    {
        Top73Processor p; setP (p, "power", 0); setP (p, "gain", 2); auto o = run (p, 440, 0.3f);
        const int L = p.getLatencySamples(); double err = 0;
        for (int i = 20000; i < 30000; ++i) err = std::max (err, std::abs ((double) o[(size_t) i] - 0.3 * std::sin (TWO_PI * 440 * (i - L) / SR)));
        report ("POWER apagado = senal original", err < 1e-4, "error " + juce::String (err, 6));
        bool ok = true; juce::String info;
        for (int i = 0; i < p.getNumPrograms(); ++i)
        {
            Top73Processor q; q.setCurrentProgram (i); auto r = run (q, 200, 0.2f, 0.3);
            float mx = 0; for (float v : r) { if (! std::isfinite (v)) ok = false; mx = std::max (mx, std::abs (v)); }
            if (mx > 1.5f || mx < 0.02f) { ok = false; std::printf ("   preset %d (%s): pico %.3f\n", i, q.getProgramName (i).toRawUTF8(), mx); }
        }
        report ("Presets estables", ok, juce::String (p.getNumPrograms()) + " presets");
        Top73Processor a; setP (a, "gain", 10); setP (a, "midGain", 5);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        Top73Processor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        report ("Guardar/cargar estado", (int) b.apvts.getRawParameterValue ("gain")->load() == 10 && std::abs (b.apvts.getRawParameterValue ("midGain")->load() - 5) < 0.01f, "");
        std::unique_ptr<juce::AudioProcessorEditor> ed (a.createEditor()); ed->setSize (Top73Editor::W / 2, Top73Editor::H / 2);
        report ("Editor escalable", ed->getWidth() == Top73Editor::W / 2, juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
    }
    // 6. carga de CPU: 10 s de audio estereo a 48 kHz con todo el EQ puesto (8x, doble precision)
    {
        Top73Processor p; setP (p, "lowFreq", 2); setP (p, "lowGain", 6); setP (p, "midFreq", 4); setP (p, "midGain", 5); setP (p, "hf", 4); setP (p, "hpf", 2); setP (p, "gain", 9);
        p.setPlayConfigDetails (2, 2, SR, 256); p.prepareToPlay (SR, 256);
        juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer m; juce::Random rnd (3);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int k = 0; k < (int) (SR * 10 / 256); ++k)
        {
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) b.setSample (c, i, 0.2f * (rnd.nextFloat() - 0.5f));
            p.processBlock (b, m);
        }
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        report ("Carga de CPU (1 nucleo)", ms < 4000.0, juce::String::formatted ("%.1f%% del tiempo real, latencia %d muestras", ms / 100.0, p.getLatencySamples()));
    }
    std::printf (fails == 0 ? "TODAS LAS PRUEBAS OK\n" : "FALLARON %d\n", fails);
    return fails == 0 ? 0 : 1;
}
