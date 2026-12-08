// Pruebas offline de Top Strip 737 V3: el modelo contra las especificaciones del hardware
#include "TopStrip3Processor.h"
#include "TopStrip3Editor.h"
#include <cstdio>

static int fails = 0;
static const double SR = 48000.0;
static const double TWO_PI = 2.0 * juce::MathConstants<double>::pi;

static double tone (const float* x, int n, double f)
{
    double re = 0, im = 0;
    for (int i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (TWO_PI * i / (n - 1));
        re += x[i] * w * std::cos (TWO_PI * f * i / SR);
        im += x[i] * w * std::sin (TWO_PI * f * i / SR);
    }
    return std::sqrt (re * re + im * im) * 4.0 / n;
}
static double db (double v) { return 20.0 * std::log10 (v + 1e-15); }

using Params = std::vector<std::pair<const char*, float>>;
static void setParams (TopStrip3Processor& p, const Params& params)
{
    for (auto& [id, v] : params) { auto* prm = p.apvts.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); }
}
static juce::AudioBuffer<float> run (TopStrip3Processor& p, const Params& params, std::function<float (int)> genL,
                                     std::function<float (int)> genR, double secs = 1.0)
{
    p.setPlayConfigDetails (2, 2, SR, 512);
    setParams (p, params);
    p.prepareToPlay (SR, 512);
    const int total = (int) (SR * secs);
    juce::AudioBuffer<float> b (2, total);
    for (int i = 0; i < total; ++i) { b.setSample (0, i, genL (i)); b.setSample (1, i, genR (i)); }
    juce::MidiBuffer m;
    for (int pos = 0; pos < total; pos += 512)
    {
        juce::AudioBuffer<float> sub (b.getArrayOfWritePointers(), 2, pos, std::min (512, total - pos));
        p.processBlock (sub, m);
    }
    return b;
}
static juce::AudioBuffer<float> run1 (const Params& params, std::function<float (int)> gen, double secs = 1.0)
{
    TopStrip3Processor p; return run (p, params, gen, gen, secs);
}
static std::function<float (int)> sine (double f, double amp)
{
    return [f, amp] (int i) { return (float) (amp * std::sin (TWO_PI * f * i / SR)); };
}
static void report (const char* name, bool ok, const juce::String& info)
{
    if (! ok) ++fails;
    std::printf ("%-46s %s  %s\n", name, info.toRawUTF8(), ok ? "OK" : "FALLO");
}
// nivel (dB) de la componente f entre t0 y t1 segundos
static double level (const juce::AudioBuffer<float>& b, double f, double t0 = 0.5, double t1 = 0.9, int chn = 0)
{
    const int a = (int) (SR * t0), n = (int) (SR * (t1 - t0));
    return db (tone (b.getReadPointer (chn) + a, n, f));
}
static double thdPct (const juce::AudioBuffer<float>& b, double f, double t0 = 0.5, double t1 = 0.9)
{
    const int a = (int) (SR * t0), n = (int) (SR * (t1 - t0));
    const float* x = b.getReadPointer (0) + a;
    const double f1 = tone (x, n, f);
    double h = 0;
    for (int k = 2; k <= 9 && f * k < SR * 0.45; ++k) { const double v = tone (x, n, f * k); h += v * v; }
    return 100.0 * std::sqrt (h) / f1;
}
static double dbuToAmp (double dbu) { return std::pow (10.0, (dbu - 22.0) / 20.0); }   // 0 dBFS = +22 dBu
static double gainAt (const Params& prm, double f, double amp, double secs = 1.0)
{
    const double t0 = secs * 0.5, t1 = secs * 0.9;
    return level (run1 (prm, sine (f, amp), secs), f, t0, t1) - db (amp);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;

    // --render entrada.f32 salida.f32 [id=valor ...]: estereo intercalado float32 a 48 kHz (para comparar con mediciones)
    if (argc > 3 && juce::String (argv[1]) == "--render")
    {
        juce::MemoryBlock mb; if (! juce::File (argv[2]).loadFileAsData (mb)) { std::printf ("no se pudo leer %s\n", argv[2]); return 1; }
        const int len = (int) (mb.getSize() / 8); auto* src = static_cast<const float*> (mb.getData());
        TopStrip3Processor p; Params prm; std::vector<std::string> keep;
        for (int a = 4; a < argc; ++a)
        {
            auto kv = juce::StringArray::fromTokens (argv[a], "=", "");
            if (kv.size() == 2) { keep.push_back (kv[0].toStdString()); prm.push_back ({ nullptr, kv[1].getFloatValue() }); }
        }
        for (size_t i = 0; i < prm.size(); ++i) prm[i].first = keep[i].c_str();
        p.setPlayConfigDetails (2, 2, SR, 512); setParams (p, prm); p.prepareToPlay (SR, 512);
        const int L = p.getLatencySamples();
        std::vector<float> out ((size_t) len * 2, 0.0f); juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        for (int pos = 0; pos < len + L; pos += 512)
        {
            b.clear();
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) if (pos + i < len) b.setSample (c, i, src[(size_t) (pos + i) * 2 + (size_t) c]);
            p.processBlock (b, m);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) { const int o = pos + i - L; if (o >= 0 && o < len) out[(size_t) o * 2 + (size_t) c] = b.getSample (c, i); }
        }
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[3])); f.deleteFile();
        f.replaceWithData (out.data(), out.size() * sizeof (float));
        std::printf ("render -> %s (latencia %d)\n", f.getFullPathName().toRawUTF8(), L);
        return 0;
    }

    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopStrip3Processor p;
        const int preset = argc > 3 ? juce::String (argv[3]).getIntValue() : 1;
        p.setCurrentProgram (preset);
        Params extra;
        if (argc > 5) extra = { { "high_gain", 1 }, { "phase", 1 }, { "p48", 1 }, { "hpf_on", 1 }, { "eq_pre", 1 }, { "comp_on", 1 },
                                { "lm_hiq", 1 }, { "lm_x10", 1 }, { "hm_hiq", 1 }, { "hm_x10", 1 }, { "sc_link", 1 }, { "eq_on", 1 }, { "pre_gain", -8 } };
        run (p, extra, sine (220, 0.06), sine (220, 0.06), 0.6);
        std::printf ("VU %.1f dBFS  GR %.1f dB\n", p.vuDb.load(), p.grDb.load());
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        if (argc > 4) ed->setSize (TopStrip3Editor::fullW, TopStrip3Editor::fullH);
        ed->setVisible (true);
        if (auto* te = dynamic_cast<TopStrip3Editor*> (ed.get())) for (int i = 0; i < 40; ++i) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s (%dx%d)\n", f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
        return 0;
    }

    if (argc > 2 && juce::String (argv[1]) == "--anim")
    {
        // cuadros de la animacion: cambio de preset (las perillas giran con inercia) y la aguja del VU con su fisica
        TopStrip3Processor p;
        p.setPlayConfigDetails (2, 2, SR, 512); p.prepareToPlay (SR, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (TopStrip3Editor::fullW, TopStrip3Editor::fullH); ed->setVisible (true);
        auto* te = dynamic_cast<TopStrip3Editor*> (ed.get());
        juce::MidiBuffer mb; double ph = 0;
        for (int fr = 0; fr < 48; ++fr)
        {
            if (fr == 6) p.setCurrentProgram (2);
            if (fr == 30) p.setCurrentProgram (0);
            const float amp = fr < 10 ? 0.02f : (fr < 28 ? 0.25f : 0.06f);
            juce::AudioBuffer<float> b (2, 1600);
            for (int i = 0; i < 1600; ++i) { const float v = amp * (float) std::sin (ph); ph += TWO_PI * 220.0 / SR; b.setSample (0, i, v); b.setSample (1, i, v); }
            for (int pos = 0; pos < 1600; pos += 400) { juce::AudioBuffer<float> sub (b.getArrayOfWritePointers(), 2, pos, 400); p.processBlock (sub, mb); }
            te->tickNow(); te->tickNow();
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::File f (juce::File (argv[2]).getChildFile (juce::String::formatted ("f%02d.png", fr)));
            f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        }
        return 0;
    }
    if (argc > 1 && juce::String (argv[1]) == "--alias")
    {
        for (double over : { 0.0, 4.0, 8.0, 13.0, 20.0 })
            for (double f0 : { 3100.0, 7000.0, 11000.0 })
            {
                const double amp = std::pow (10.0, (over + 8.0 - 27.0) / 20.0);     // dB por encima del recorte (+30 dBu)
                const auto o = run1 ({ { "input", 2 }, { "high_gain", 1 }, { "pre_gain", 9 }, { "out", -30 } }, sine (f0, amp));
                const double f1 = level (o, f0); double worst = -200;
                for (double f = 300; f < 20000; f += 50)
                {
                    bool harm = false; for (int k = 1; k < 7; ++k) if (std::abs (f - f0 * k) < 150) harm = true;
                    if (! harm) worst = std::max (worst, level (o, f) - f1);
                }
                std::printf ("+%4.1f dB sobre recorte  %5.0f Hz  aliasing %.1f dB  THD %.1f %%\n", over, f0, worst, thdPct (o, f0));
            }
        return 0;
    }

    std::printf ("== PREAMP V3.2: IGUAL A LA REFERENCIA MEDIDA ==\n");
    {
        // ganancia (1 kHz, -36 dBFS) medida en los renders de la referencia
        const double l13 = gainAt ({ { "pre_gain", -13 } }, 1000, 0.016), l0 = gainAt ({}, 1000, 0.016), l9 = gainAt ({ { "pre_gain", 9 } }, 1000, 0.016);
        report ("LINE -13 / 0 / +9 (ref -12.89 / -0.17 / +8.51)", std::abs (l13 + 12.89) < 0.1 && std::abs (l0 + 0.17) < 0.05 && std::abs (l9 - 8.51) < 0.05,
                juce::String::formatted ("%+.2f / %+.2f / %+.2f dB", l13, l0, l9));
        const double m0 = gainAt ({ { "input", 2 } }, 1000, 0.016), m9 = gainAt ({ { "input", 2 }, { "pre_gain", 9 } }, 1000, 0.003);
        report ("MIC centro / maximo (ref +13.48 / +29.6)", std::abs (m0 - 13.48) < 0.1 && std::abs (m9 - 29.6) < 0.3, juce::String::formatted ("%+.2f / %+.2f dB", m0, m9));
        const double h0 = gainAt ({ { "high_gain", 1 } }, 1000, 0.016);
        report ("LINE + HIGH GAIN en el centro (ref +29.85)", std::abs (h0 - 29.85) < 0.1, juce::String::formatted ("%+.2f dB", h0));
        const double pm = gainAt ({ { "input", 2 }, { "pad", 1 } }, 1000, 0.016) - m0, pl = gainAt ({ { "pad", 1 } }, 1000, 0.016) - l0;
        report ("PAD: -20 dB en MIC, nada en LINE", std::abs (pm + 20) < 0.05 && std::abs (pl) < 0.01, juce::String::formatted ("MIC %+.2f  LINE %+.2f dB", pm, pl));
    }
    {
        // armonicos contra la referencia: { input, high_gain, pre_gain, nivel de entrada dBFS, H2, H3 } (H3 solo si es medible)
        struct H { float in, hg, g, lv, h2, h3; };
        const H ref[] { { 0, 0, 0, -12, -70.6f, -117.1f }, { 0, 0, 0, 0, -58.6f, -92.9f }, { 0, 0, 9, -12, -61.9f, -99.8f }, { 0, 0, 9, 0, -49.9f, -73.0f },
                        { 2, 0, 0, -24, -59.7f, -97.4f }, { 2, 0, 0, -12, -47.7f, -73.7f }, { 2, 0, 0, -6, -41.8f, -61.7f },
                        { 0, 1, 0, -36, -55.4f, -88.6f }, { 0, 1, 0, -24, -43.4f, -65.0f }, { 0, 1, 0, -18, -37.5f, -53.0f } };
        double worst = 0; juce::String at;
        for (auto& r : ref)
        {
            const auto o = run1 ({ { "input", r.in }, { "high_gain", r.hg }, { "pre_gain", r.g } }, sine (1000, std::pow (10.0, r.lv / 20.0)));
            const double f1 = level (o, 1000), e2 = std::abs (level (o, 2000) - f1 - r.h2), e3 = r.h3 > -100 ? std::abs (level (o, 3000) - f1 - r.h3) : 0.0;
            if (std::max (e2, e3) > worst) { worst = std::max (e2, e3); at = juce::String::formatted ("(in %d hg %d g %+.0f, %+.0f dBFS)", (int) r.in, (int) r.hg, r.g, r.lv); }
        }
        report ("Armonicos = referencia (10 puntos, H2 y H3)", worst < 1.5, juce::String::formatted ("error max %.2f dB ", worst) + at);
        // igual en graves y agudos (sin trafos): MIC a -12 dBFS
        const auto a = run1 ({ { "input", 2 } }, sine (100, 0.25)), c = run1 ({ { "input", 2 } }, sine (1000, 0.25));
        const double d = (level (a, 200) - level (a, 100)) - (level (c, 2000) - level (c, 1000));
        report ("Mismo color en 100 Hz y 1 kHz (ref)", std::abs (d) < 0.5, juce::String::formatted ("H2 100 Hz - H2 1 kHz %+.2f dB", d));
        // recorte de salida: LINE + HIGH GAIN a -12 dBFS (ref: fundamental +14.11 dBFS, H3 -13.5 dB)
        const auto k = run1 ({ { "high_gain", 1 } }, sine (1000, 0.25));
        const double kf = level (k, 1000), k3 = level (k, 3000) - kf;
        report ("Recorte de salida (ref +14.11 dBFS, H3 -13.5)", std::abs (kf - 14.11) < 0.4 && std::abs (k3 + 13.5) < 2.0, juce::String::formatted ("%+.2f dBFS, H3 %.1f dB", kf, k3));
    }
    {
        // respuesta: LINE plana; MIC y LINE + HIGH GAIN con el paso bajo de la referencia (-0.45 en 10 kHz, -1.42 en 20 kHz)
        double worst = 0;
        for (double f : { 20.0, 100.0, 10000.0, 20000.0 }) worst = std::max (worst, std::abs (gainAt ({}, f, 0.016, f < 50 ? 2.0 : 1.0) - gainAt ({}, 1000, 0.016)));
        const double m1 = gainAt ({ { "input", 2 } }, 1000, 0.016), m10 = gainAt ({ { "input", 2 } }, 10000, 0.016) - m1, m20 = gainAt ({ { "input", 2 } }, 20000, 0.016) - m1;
        const double mlo = gainAt ({ { "input", 2 } }, 20, 0.016, 2.0) - m1;
        report ("Respuesta LINE plana / MIC como la referencia", worst < 0.06 && std::abs (m10 + 0.45) < 0.1 && std::abs (m20 + 1.42) < 0.15 && std::abs (mlo + 0.17) < 0.1,
                juce::String::formatted ("LINE +-%.2f | MIC 20 Hz %+.2f, 10k %+.2f, 20k %+.2f dB", worst, mlo, m10, m20));
    }

    std::printf ("== PASA ALTOS (6 dB/oct, 30-140 Hz) ==\n");
    {
        const double a = gainAt ({ { "hpf_on", 1 }, { "hpf", 140 } }, 140, 0.05), b = gainAt ({ { "hpf_on", 1 }, { "hpf", 140 } }, 35, 0.05, 2.0);
        const double c = gainAt ({ { "hpf_on", 1 }, { "hpf", 30 } }, 30, 0.05, 2.0);
        report ("HPF 140 Hz: -3 dB en el corte, 6 dB/oct", std::abs (a + 3.01) < 0.2 && std::abs (b + 12.3) < 0.4 && std::abs (c + 3.01) < 0.2,
                juce::String::formatted ("140 Hz %+.2f  35 Hz %+.2f  (30 Hz en 30: %+.2f) dB", a, b, c));
    }

    std::printf ("== EQ (shelves pasivos + medios activos) ==\n");
    {
        struct Case { const char* name; Params prm; double f; };
        const std::vector<Case> cases {
            { "BASS 15 Hz +24", { { "bass_gain", 24 }, { "bass_freq", 0 } }, 15 },
            { "BASS 15 Hz +24 (60 Hz)", { { "bass_gain", 24 }, { "bass_freq", 0 } }, 60 },
            { "BASS 150 Hz -24", { { "bass_gain", -24 }, { "bass_freq", 3 } }, 150 },
            { "BASS 60 Hz +12 (30 Hz)", { { "bass_gain", 12 }, { "bass_freq", 2 } }, 30 },
            { "LOW MID 100 Hz +16 Q0.2", { { "lm_gain", 16 }, { "lm_freq", 4 } }, 100 },
            { "LOW MID 100 Hz +16 Q0.2 (400 Hz)", { { "lm_gain", 16 }, { "lm_freq", 4 } }, 400 },
            { "LOW MID x10 1 kHz -16", { { "lm_gain", -16 }, { "lm_freq", 4 }, { "lm_x10", 1 } }, 1000 },
            { "HIGH MID 2 kHz +16 HI-Q", { { "hm_gain", 16 }, { "hm_freq", 8 }, { "hm_hiq", 1 } }, 2000 },
            { "HIGH MID 2 kHz +16 HI-Q (4 kHz)", { { "hm_gain", 16 }, { "hm_freq", 8 }, { "hm_hiq", 1 } }, 4000 },
            { "HIGH MID x10 12 kHz +10", { { "hm_gain", 10 }, { "hm_freq", 5 }, { "hm_x10", 1 } }, 12000 },
            { "TREBLE 10 kHz +20", { { "tr_gain", 20 }, { "tr_freq", 0 } }, 10000 },
            { "TREBLE 32 kHz +20 (16 kHz)", { { "tr_gain", 20 }, { "tr_freq", 3 } }, 16000 },
            { "TREBLE 15 kHz -20 (5 kHz)", { { "tr_gain", -20 }, { "tr_freq", 1 } }, 5000 },
        };
        for (auto& cs : cases)
        {
            TopStrip3Processor ref; auto prm = cs.prm; prm.push_back ({ "eq_on", 1 }); setParams (ref, prm);
            const double want = ref.eqResponseDb (cs.f);
            const double got = gainAt (prm, cs.f, dbuToAmp (-12), cs.f < 50 ? 2.4 : 1.0) - s737c::preGainDb (0, 0.0, false, false);   // V3.2: LINE en 0 = -0.17 dB
            report (cs.name, std::abs (got - want) < 0.25, juce::String::formatted ("medido %+.2f dB, circuito %+.2f dB", got, want));
        }
        TopStrip3Processor a; setParams (a, { { "eq_on", 1 }, { "hm_gain", 12 }, { "hm_freq", 8 } });
        TopStrip3Processor b; setParams (b, { { "eq_on", 1 }, { "hm_gain", 12 }, { "hm_freq", 8 }, { "hm_hiq", 1 } });
        report ("HI-Q estrecha la campana (Q 0.245 -> 0.50)", a.eqResponseDb (500) > b.eqResponseDb (500) + 3,
                juce::String::formatted ("a 500 Hz (centro 2 kHz): ancho %+.1f  HI-Q %+.1f dB", a.eqResponseDb (500), b.eqResponseDb (500)));
        const double off = gainAt ({ { "bass_gain", 12 }, { "tr_gain", 12 } }, 60, 0.05) - s737c::preGainDb (0, 0.0, false, false);
        report ("EQUALIZER fuera = sin efecto", std::abs (off) < 0.05, juce::String::formatted ("%+.3f dB", off));
    }

    std::printf ("== COMPRESOR OPTICO V3.2: IGUAL A LA REFERENCIA MEDIDA ==\n");
    {
        // reduccion estable (tono de 1 kHz, 2.5 s) contra la referencia: { thr, ratio, nivel dBFS, GR medida }
        struct S { float thr, ratio, lv, gr; };
        const S ref[] { { 0, 4, -20, 0.13f }, { 0, 4, -12, 2.95f }, { 0, 4, -4, 6.15f }, { 0, 4, 0, 7.23f },
                        { 0, 20, -20, 3.00f }, { 0, 20, -12, 8.52f }, { 0, 20, 0, 16.11f },
                        { -10, 4, -24, 2.33f }, { -10, 4, -12, 6.91f }, { -10, 4, 0, 8.72f } };
        double worst = 0; juce::String at;
        for (auto& r : ref)
        {
            const double g = -(gainAt ({ { "comp_on", 1 }, { "thr", r.thr }, { "ratio", r.ratio }, { "att", 20 }, { "rel", 707.1f } }, 1000, std::pow (10.0, r.lv / 20.0), 2.5)
                              - s737c::preGainDb (0, 0.0, false, false));
            if (std::abs (g - r.gr) > worst) { worst = std::abs (g - r.gr); at = juce::String::formatted ("(thr %+.0f ratio %.0f, %+.0f dBFS: %.2f vs %.2f)", r.thr, r.ratio, r.lv, g, r.gr); }
        }
        report ("Reduccion estable = referencia (10 puntos)", worst < 2.1, juce::String::formatted ("error max %.2f dB ", worst) + at);
        const double r2 = -(gainAt ({ { "comp_on", 1 }, { "ratio", 2 }, { "att", 20 }, { "rel", 707.1f } }, 1000, 1.0, 2.5) - s737c::preGainDb (0, 0.0, false, false));
        report ("RATIO 2 con THRESHOLD 0 no comprime (ref)", r2 < 0.3, juce::String::formatted ("GR %.2f dB a 0 dBFS", r2));
    }
    {
        // golpe de -30 a -6 dBFS y vuelta a -30: reduccion en el tiempo contra la referencia
        auto trace = [] (Params prm, std::vector<double> at, bool release)
        {
            TopStrip3Processor p; prm.insert (prm.begin(), { "ratio", 4 }); prm.push_back ({ "comp_on", 1 });   // RATIO 4 salvo que el caso diga otra cosa
            const int up = (int) (SR * 2.0), dn = (int) (SR * 7.0);
            // el archivo de prueba sube y baja en una rampa de 20 ms centrada en el cambio: igual aqui
            auto g = [up, dn] (int i) { const double lo = std::pow (10.0, -30.0 / 20.0), hi = std::pow (10.0, -6.0 / 20.0), w = SR * 0.020;
                                        const double r = std::clamp ((i - (up - w * 0.5)) / w, 0.0, 1.0) * (1.0 - std::clamp ((i - (dn - w * 0.5)) / w, 0.0, 1.0));
                                        return (float) ((lo + (hi - lo) * r) * std::sin (TWO_PI * 1000 * i / SR)); };
            auto o = run (p, prm, g, g, 9.5);
            const int L = p.getLatencySamples(); std::vector<double> gr;
            for (double t : at)
            {
                const int a = (release ? dn : up) + L + (int) (SR * t) - 96;
                const double lv = release ? -30.0 : -6.0;
                gr.push_back (-(db (tone (o.getReadPointer (0) + a, 192, 1000)) - lv - s737c::preGainDb (0, 0.0, false, false)));
            }
            return gr;
        };
        struct T { const char* name; Params prm; bool rel; std::vector<double> t, ref; };
        const std::vector<T> cases {
            { "ATTACK centro: espera y luego agarra", { { "att", 20 }, { "rel", 707.1f } }, false, { 0.08, 0.14, 0.20, 0.30, 0.50 }, { 0.02, 2.26, 3.86, 5.04, 5.44 } },
            { "ATTACK al minimo",                    { { "att", 2 }, { "rel", 707.1f } },  false, { 0.02, 0.03, 0.1 },               { 5.67, 7.05, 6.81 } },
            { "ATTACK al maximo",                    { { "att", 200 }, { "rel", 707.1f } }, false, { 0.15, 0.25, 0.4, 0.7 },          { 0.02, 1.56, 3.16, 4.18 } },
            { "RATIO al maximo: agarra mas rapido",  { { "ratio", 20 }, { "att", 20 }, { "rel", 707.1f } }, false, { 0.03, 0.05, 0.1, 0.3 }, { 2.40, 7.91, 11.48, 12.29 } },
            { "RELEASE centro",                      { { "att", 20 }, { "rel", 707.1f } }, true,  { 0.05, 0.1, 0.3, 0.7 },           { 4.64, 3.89, 1.69, 0.26 } },
            { "RELEASE al minimo",                   { { "att", 20 }, { "rel", 100 } },    true,  { 0.02, 0.05, 0.1 },               { 3.85, 1.38, 0.29 } },
            { "RELEASE al maximo",                   { { "att", 20 }, { "rel", 5000 } },   true,  { 0.1, 0.3, 0.7, 1.0 },            { 4.51, 2.97, 1.09, 0.49 } } };
        for (auto& c : cases)
        {
            const auto gr = trace (c.prm, c.t, c.rel); double worst = 0; juce::String info;
            for (size_t i = 0; i < gr.size(); ++i) { worst = std::max (worst, std::abs (gr[i] - c.ref[i])); info << juce::String (c.t[i] * 1000, 0) << " ms " << juce::String (gr[i], 1) << "/" << juce::String (c.ref[i], 1) << "  "; }
            report (c.name, worst < 2.0, info);
        }
    }
    {
        // sin memoria: un golpe corto y uno largo sueltan igual (como la referencia)
        auto residual = [] (double burst)
        {
            TopStrip3Processor p;
            const int e = (int) (SR * (1.0 + burst));
            auto g = [e] (int i) { return (float) ((i > (int) (SR * 1.0) && i < e ? 0.5 : 0.0316) * std::sin (TWO_PI * 1000 * i / SR)); };
            auto o = run (p, { { "comp_on", 1 }, { "ratio", 4 }, { "att", 20 }, { "rel", 707.1f } }, g, g, 1.0 + burst + 1.0);
            const int a = e + p.getLatencySamples() + (int) (SR * 0.2);
            return db (tone (o.getReadPointer (0) + a, (int) (SR * 0.02), 1000)) - db (0.0316);
        };
        const double sh = residual (0.5), lg = residual (5.0);
        report ("RELEASE igual tras golpe corto y largo (ref)", std::abs (sh - lg) < 0.5, juce::String::formatted ("200 ms despues: corto %+.2f, largo %+.2f dB", sh, lg));
        // el sidechain comprime menos los graves (ref a -12 dBFS: 60 Hz 1.46, 1 kHz 2.95 dB)
        const Params c { { "comp_on", 1 }, { "ratio", 4 }, { "att", 20 }, { "rel", 707.1f } };
        const double g60 = -gainAt (c, 60, 0.25, 2.5), g1k = -gainAt (c, 1000, 0.25, 2.5);
        report ("Graves comprimen menos (ref 60 Hz 1.5, 1 kHz 3.0)", std::abs (g60 - 1.46 - 0.17) < 0.8 && std::abs (g1k - 2.95 - 0.17) < 0.8,
                juce::String::formatted ("60 Hz %.2f  1 kHz %.2f dB", g60 - 0.17, g1k - 0.17));
    }
    {
        // SC > MIDS: los medios solo en el sidechain = de-esser
        const Params d { { "comp_on", 1 }, { "eq_on", 1 }, { "sc_link", 1 }, { "thr", -6 }, { "ratio", 6 }, { "att", 2 }, { "rel", 150 },
                         { "hm_gain", 12 }, { "hm_freq", 3 }, { "hm_x10", 1 }, { "hm_hiq", 1 } };
        const double s6k = gainAt (d, 5500, dbuToAmp (2)), s200 = gainAt (d, 200, dbuToAmp (2));
        auto lin = d; lin[0].second = 0;
        const double path = gainAt (lin, 5500, dbuToAmp (-20)) - s737c::preGainDb (0, 0.0, false, false);
        report ("SC > MIDS: de-esser, medios fuera del audio", s6k < s200 - 4 && std::abs (path) < 0.1,
                juce::String::formatted ("5.5 kHz %+.1f dB, 200 Hz %+.1f dB, camino de audio %+.2f dB", s6k, s200, path));
    }
    {
        // EQ > COMP: el EQ empuja al compresor
        const Params base { { "comp_on", 1 }, { "eq_on", 1 }, { "thr", 0 }, { "ratio", 4 }, { "bass_gain", 12 }, { "bass_freq", 3 } };
        auto pre = base; pre.push_back ({ "eq_pre", 1 });
        const double post = gainAt (base, 60, dbuToAmp (0)), prg = gainAt (pre, 60, dbuToAmp (0));
        report ("EQ > COMP: EQ antes del compresor", prg < post - 3, juce::String::formatted ("60 Hz: EQ despues %+.1f dB, EQ antes %+.1f dB", post, prg));
    }
    {
        // sidechain enlazado en estereo
        TopStrip3Processor p;
        auto o = run (p, { { "comp_on", 1 }, { "thr", 0 }, { "ratio", 4 } }, sine (1000, dbuToAmp (16)), sine (700, dbuToAmp (-14)), 1.2);
        const double r = level (o, 700, 0.6, 1.1, 1) - db (dbuToAmp (-14));
        report ("Enlace estereo (L fuerte baja tambien R)", r < -4, juce::String::formatted ("R %+.1f dB", r));
    }

    std::printf ("== V3.2: EQ IGUAL A LA REFERENCIA MEDIDA ==\n");
    {
        // renders de la referencia con una perilla movida (relativos a EQ IN plano), dB en estas frecuencias
        static const double fq[15] { 20, 40, 60, 100, 200, 300, 500, 1000, 2000, 3000, 5000, 8000, 10000, 15000, 20000 };
        struct Ref { const char* name; Params prm; double tol; double db[15]; };
        const std::vector<Ref> refs {
            { "BASS 60 Hz +12",        { { "bass_gain", 12 }, { "bass_freq", 2 } }, 0.3,
              { 14.78, 14.57, 14.34, 13.64, 11.47, 9.42, 6.41, 2.85, 0.92, 0.44, 0.16, 0.06, 0.04, 0.02, 0.01 } },
            { "BASS 150 Hz -12",       { { "bass_gain", -12 }, { "bass_freq", 3 } }, 0.3,
              { -11.35, -11.33, -11.30, -11.19, -10.78, -10.18, -8.77, -5.67, -2.56, -1.37, -0.55, -0.22, -0.14, -0.06, -0.03 } },
            { "BASS 60 Hz al maximo",  { { "bass_gain", 24 }, { "bass_freq", 2 } }, 0.3,
              { 20.32, 19.65, 18.95, 17.32, 13.60, 10.83, 7.26, 3.26, 1.08, 0.51, 0.19, 0.08, 0.05, 0.02, 0.01 } },
            // medios: la frecuencia de la referencia es continua y se puso a mano (centro medido 110 / 2285 / 8620 Hz)
            { "LOW MID 100 Hz +12 HI-Q", { { "lm_gain", 12.1f }, { "lm_freq", 4 }, { "lm_hiq", 1 } }, 1.5,
              { 1.96, 5.66, 9.13, 13.37, 9.13, 5.71, 2.79, 0.85, 0.23, 0.10, 0.04, 0.02, 0.01, 0.01, 0.00 } },
            { "HIGH MID 2 kHz +12",    { { "hm_gain", 12.1f }, { "hm_freq", 8 } }, 1.5,
              { -0.02, 0.06, 0.18, 0.57, 1.97, 3.59, 6.43, 10.69, 13.23, 13.02, 10.97, 8.12, 6.69, 4.28, 2.85 } },
            { "HIGH MID 10 kHz -12",   { { "hm_gain", -12.4f }, { "hm_freq", 4 }, { "hm_x10", 1 } }, 1.5,
              { -0.55, -0.66, -0.69, -0.72, -0.81, -0.96, -1.46, -3.23, -6.71, -9.17, -11.90, -13.13, -13.08, -11.89, -10.37 } },
            { "TREBLE 15 kHz +12",     { { "tr_gain", 12 }, { "tr_freq", 1 } }, 0.5,
              { 0.09, 0.23, 0.31, 0.39, 0.48, 0.56, 0.75, 1.48, 3.54, 5.55, 8.55, 11.14, 12.16, 13.52, 14.14 } } };
        for (auto& r : refs)
        {
            TopStrip3Processor p; auto prm = r.prm; prm.push_back ({ "eq_on", 1 }); setParams (p, prm);
            double worst = 0; double at = 0;
            for (int i = 0; i < 15; ++i) { const double e = std::abs (p.eqResponseDb (fq[i]) - r.db[i]); if (e > worst) { worst = e; at = fq[i]; } }
            report ((juce::String ("Referencia: ") + r.name).toRawUTF8(), worst < r.tol, juce::String::formatted ("error max %.2f dB (en %d Hz)", worst, (int) at));
        }
    }

    std::printf ("== V2: CALIBRACION CON LOS IMPULSOS DEL APARATO ==\n");
    {
        // valores derivados de las capturas (dB relativos a 1 kHz, promedio de 1/6 de octava, divididos por la captura LINE plana)
        const double F[] { 20, 30, 50, 100, 200, 500, 2000, 5000, 10000, 15000, 18000 };
        // (las capturas de MIC ya no aplican: en V3.2 MIC sigue a la referencia medida, ver arriba)
        const double ir8[] { -0.08, -0.02, -0.01, 0.02, 0.01, 0.01, -0.03, -0.23, -0.87, -1.77, -2.38 };   // INSTRUMENT HIGH GAIN
        // ajustes del panel encontrados por busqueda sobre las capturas
        struct Cap { const char* name; Params prm; const double* t; };
        const std::vector<Cap> caps {
            { "Impulso 8: INSTRUMENT HIGH GAIN", { { "input", 1 }, { "high_gain", 1 }, { "pre_gain", -18 } }, ir8 },
        };
        for (auto& cp : caps)
        {
            const double amp = 0.02;
            const double ref = gainAt (cp.prm, 1000, amp);
            double worst = 0, sq = 0; juce::String info;
            for (int i = 0; i < 11; ++i)
            {
                const double g = gainAt (cp.prm, F[i], amp, F[i] < 60 ? 2.0 : 1.0) - ref;
                const double e = g - cp.t[i];
                worst = std::max (worst, std::abs (e)); sq += e * e;
            }
            info << "error max " << juce::String (worst, 2) << " dB, rms " << juce::String (std::sqrt (sq / 11.0), 2) << " dB";
            report (cp.name, worst < 0.6, info);
        }
    }
    {
        // MIX: la senal directa va alineada con el circuito (sin filtro de peine) y MIX 0 = senal original
        const double a = gainAt ({ { "mix", 50 } }, 18000, 0.05) - gainAt ({ { "mix", 50 } }, 1000, 0.05);
        const Params c { { "comp_on", 1 }, { "thr", -10 }, { "ratio", 10 } };
        auto c0 = c; c0.push_back ({ "mix", 0 });
        auto c50 = c; c50.push_back ({ "mix", 50 });
        const double g0 = gainAt (c0, 1000, dbuToAmp (10), 1.5), g100 = gainAt (c, 1000, dbuToAmp (10), 1.5), g50 = gainAt (c50, 1000, dbuToAmp (10), 1.5);
        report ("MIX en paralelo sin peine / MIX 0 = original", std::abs (a) < 0.05 && std::abs (g0) < 0.05 && g50 > g100 + 3 && g50 < -0.5,
                juce::String::formatted ("50%%: 18 kHz %+.3f dB | comp 100%% %+.1f, 50%% %+.1f, 0%% %+.2f dB", a, g100, g50, g0));
    }

    std::printf ("== V3.1: PRESETS DEL USUARIO ==\n");
    {
        const juce::String name = "Prueba automatica 737";
        TopStrip3Processor a;
        auto setv = [] (TopStrip3Processor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        setv (a, "input", 2); setv (a, "pre_gain", 6.5f); setv (a, "comp_on", 1); setv (a, "ratio", 7); setv (a, "tr_gain", 9); setv (a, "mix", 64);
        const bool saved = a.saveUserPreset (name);
        const auto file = TopStrip3Processor::userPresetFolder().getChildFile (name + ".xml");
        bool listed = false; for (auto& f : TopStrip3Processor::userPresets()) if (f == file) listed = true;
        TopStrip3Processor b;
        const bool loaded = b.loadUserPreset (file);
        bool same = true;
        for (int i = 0; i < a.getParameters().size(); ++i) if (std::abs (a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()) > 1e-4f) same = false;
        const bool named = b.currentUserPreset() == name;
        juce::MemoryBlock mb; b.getStateInformation (mb);
        TopStrip3Processor c; c.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool kept = c.currentUserPreset() == name;
        b.setCurrentProgram (1);
        const bool factoryClears = b.currentUserPreset().isEmpty();
        const bool deleted = a.deleteUserPreset (file) && ! file.existsAsFile();
        report ("Guardar, ver en la lista, cargar y borrar un preset propio", saved && listed && loaded && same && named && kept && factoryClears && deleted,
                juce::String::formatted ("guardado %d  lista %d  cargado %d  igual %d  nombre %d  proyecto %d  borrado %d",
                                         (int) saved, (int) listed, (int) loaded, (int) same, (int) named, (int) kept, (int) deleted));
    }

    std::printf ("== V3: DESHACER, A/B, MEDIDORES ==\n");
    {
        TopStrip3Processor p;
        auto set = [&p] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); };
        auto get = [&p] (const char* id) { return p.apvts.getRawParameterValue (id)->load(); };
        p.apvts.copyState(); p.undoManager.clearUndoHistory();
        p.undoManager.beginNewTransaction ("thr"); set ("thr", -10.0f); p.apvts.copyState();
        p.undoManager.beginNewTransaction ("bass"); set ("bass_gain", 6.0f); p.apvts.copyState();
        const bool step1 = std::abs (get ("thr") + 10.0f) < 0.05f && std::abs (get ("bass_gain") - 6.0f) < 0.05f;
        p.undoManager.undo(); const bool u1 = std::abs (get ("bass_gain")) < 0.05f && std::abs (get ("thr") + 10.0f) < 0.05f;
        p.undoManager.undo(); const bool u2 = std::abs (get ("thr")) < 0.05f;
        p.undoManager.redo(); const bool r1 = std::abs (get ("thr") + 10.0f) < 0.05f;
        report ("Deshacer / rehacer por gesto", step1 && u1 && u2 && r1, juce::String::formatted ("%d %d %d %d", step1, u1, u2, r1));

        TopStrip3Processor q;
        auto setq = [&q] (const char* id, float v) { auto* r = q.apvts.getParameter (id); r->setValueNotifyingHost (r->convertTo0to1 (v)); };
        auto getq = [&q] (const char* id) { return q.apvts.getRawParameterValue (id)->load(); };
        setq ("thr", -10.0f); q.abSelect (1);
        const bool bCopied = std::abs (getq ("thr") + 10.0f) < 0.05f;
        setq ("thr", 5.0f); q.abSelect (0);
        const bool backA = std::abs (getq ("thr") + 10.0f) < 0.05f;
        q.abSelect (1);
        const bool backB = std::abs (getq ("thr") - 5.0f) < 0.05f;
        report ("Comparacion A/B", bCopied && backA && backB && q.abSlot() == 1, juce::String::formatted ("A %.1f / B %.1f", -10.0, 5.0));

        TopStrip3Processor m;
        run (m, {}, sine (1000, 0.1), sine (1000, 0.1), 0.5);
        const float load = m.dspLoad.load();
        report ("Medidor de carga DSP y sobremuestreo", load > 0.0f && load < 5.0f && m.oversamplingFactor() == 8,
                juce::String::formatted ("carga %.1f %%, %dx (%.0f kHz)", load * 100.0f, m.oversamplingFactor(), m.internalRate() / 1000.0));
    }

    std::printf ("== CALIDAD / SISTEMA ==\n");
    {
        // aliasing con recorte fuerte (MIC + HIGH GAIN + GAIN al maximo), de 4 a 20 dB por encima del recorte de salida (+11.95 dBFS)
        const double gMax = s737c::preGainDb (2, 9.0, true, false);
        double worst = -200;
        for (double over : { 4.0, 8.0, 13.0, 20.0 })
        {
            const auto o = run1 ({ { "input", 2 }, { "high_gain", 1 }, { "pre_gain", 9 }, { "out", -30 } }, sine (7000, std::pow (10.0, (over + 11.95 - gMax) / 20.0)));
            const double f1 = level (o, 7000);
            for (double f = 300; f < 20000; f += 100)
            {
                bool harm = false; for (int k = 1; k < 4; ++k) if (std::abs (f - 7000.0 * k) < 250) harm = true;
                if (! harm) worst = std::max (worst, level (o, f) - f1);
            }
        }
        report ("Saturacion 4-20 dB sin aliasing (8x + ADAA)", worst < -85, juce::String::formatted ("peor componente fuera de armonicos %.1f dB", worst));
    }
    {
        TopStrip3Processor p;
        auto o = run (p, { { "power", 0 }, { "pre_gain", 9 }, { "eq_on", 1 }, { "tr_gain", 10 } }, sine (440, 0.3), sine (440, 0.3), 0.7);
        const int L = p.getLatencySamples(); double err = 0;
        for (int i = 20000; i < 30000; ++i) err = std::max (err, std::abs ((double) o.getSample (0, i) - 0.3 * std::sin (TWO_PI * 440 * (i - L) / SR)));
        TopStrip3Processor q;
        auto ph = run (q, { { "phase", 1 } }, sine (440, 0.1), sine (440, 0.1), 0.7);
        double corr = 0; for (int i = 20000; i < 30000; ++i) corr += ph.getSample (0, i) * std::sin (TWO_PI * 440 * (i - L) / SR);
        report ("POWER apagado = original / PHASE REV invierte", err < 1e-4 && corr < 0, juce::String::formatted ("error %.6f, latencia %d", err, L));
    }
    {
        bool ok = true; juce::String info;
        TopStrip3Processor p;
        for (int i = 0; i < p.getNumPrograms(); ++i)
        {
            p.setCurrentProgram (i);
            auto o = run (p, {}, sine (220, 0.35), sine (220, 0.35), 1.0);         // V3.2: el opto espera antes de agarrar: se mide ya asentado
            const float pk = o.getMagnitude (0, (int) (SR * 0.6), (int) (SR * 0.3));
            const double pkDb = db (pk);
            if (! std::isfinite (pkDb) || pkDb > -2.0 || pkDb < -16.0) ok = false;
            info << juce::String (pkDb, 1) << " ";
        }
        report ("Presets (pico dBFS)", ok, info);
    }
    {
        TopStrip3Processor p; p.setCurrentProgram (2);
        juce::MemoryBlock mb; p.getStateInformation (mb);
        TopStrip3Processor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool ok = std::abs (q.apvts.getRawParameterValue ("thr")->load() - p.apvts.getRawParameterValue ("thr")->load()) < 1e-6;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        report ("Estado y editor", ok && ed != nullptr && ed->getWidth() > 0, juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight()));
    }

    std::printf (fails == 0 ? "\nTODAS LAS PRUEBAS OK\n" : "\n%d PRUEBAS FALLARON\n", fails);
    return fails == 0 ? 0 : 1;
}
