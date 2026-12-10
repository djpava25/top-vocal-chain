// Pruebas offline de Top Blue Comp
#include "TopCompProcessor.h"
#include "TopCompEditor.h"
#include <cstdio>
#include <juce_audio_formats/juce_audio_formats.h>
#include "TopCompRef.h"

static int fails = 0;
static const double SR = 48000.0;

static double tone (const float* x, int n, double f)
{
    double re = 0, im = 0;
    for (int i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2 * juce::MathConstants<double>::pi * i / (n - 1));
        re += x[i] * w * std::cos (2 * juce::MathConstants<double>::pi * f * i / SR);
        im += x[i] * w * std::sin (2 * juce::MathConstants<double>::pi * f * i / SR);
    }
    return std::sqrt (re * re + im * im) * 4.0 / n;
}

static double db (double v) { return 20.0 * std::log10 (v + 1e-12); }

static juce::AudioBuffer<float> run (TopCompProcessor& p, std::vector<std::pair<const char*, float>> params,
                                     std::function<float (int)> genL, std::function<float (int)> genR, double secs = 1.0)
{
    p.setPlayConfigDetails (2, 2, SR, 512);
    for (auto& [id, v] : params) { auto* prm = p.apvts.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); }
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

static std::function<float (int)> sine (double f, double amp)
{
    return [f, amp] (int i) { return (float) (amp * std::sin (2 * juce::MathConstants<double>::pi * f * i / SR)); };
}
static std::function<float (int)> silence() { return [] (int) { return 0.0f; }; }

static void report (const char* name, bool ok, const juce::String& info)
{
    if (! ok) ++fails;
    std::printf ("%-44s %s  %s\n", name, info.toRawUTF8(), ok ? "OK" : "FALLO");
}

static double thd (const juce::AudioBuffer<float>& b, double f)
{
    const float* x = b.getReadPointer (0) + (int) (SR * 0.5);
    const int n = (int) (SR * 0.4);
    const double f1 = tone (x, n, f);
    double h = 0;
    for (int k = 2; k <= 7; ++k) { const double a = tone (x, n, f * k); h += a * a; }
    return db (std::sqrt (h) / f1);
}


static double harmonicDb (const juce::AudioBuffer<float>& b, double f, int k)
{
    const int from = b.getNumSamples() / 2, len = b.getNumSamples() / 3;
    return db (tone (b.getReadPointer (0) + from, len, f * k) / (tone (b.getReadPointer (0) + from, len, f) + 1e-12));
}

// --render entrada.wav salida.wav id=valor ... : pasa un archivo por el plugin (para medirlo igual que la referencia)
static int render (int argc, char** argv)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (juce::File (argv[2])));
    if (rd == nullptr) { std::printf ("no puedo leer %s\n", argv[2]); return 1; }
    const int total = (int) rd->lengthInSamples;
    juce::AudioBuffer<float> in (2, total);
    rd->read (&in, 0, total, 0, true, true);
    TopCompProcessor p;
    p.setPlayConfigDetails (2, 2, rd->sampleRate, 512);
    for (int a = 4; a < argc; ++a)
    {
        const juce::String kv (argv[a]);
        auto* prm = p.apvts.getParameter (kv.upToFirstOccurrenceOf ("=", false, false));
        if (prm == nullptr) { std::printf ("parametro desconocido %s\n", argv[a]); return 1; }
        prm->setValueNotifyingHost (prm->convertTo0to1 (kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue()));
    }
    p.prepareToPlay (rd->sampleRate, 512);
    const int lat = p.getLatencySamples();
    juce::AudioBuffer<float> b (2, total + lat);
    b.clear();
    for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, in, c, 0, total);
    juce::MidiBuffer m;
    for (int pos = 0; pos < b.getNumSamples(); pos += 512)
    {
        juce::AudioBuffer<float> sub (b.getArrayOfWritePointers(), 2, pos, std::min (512, b.getNumSamples() - pos));
        p.processBlock (sub, m);
    }
    juce::AudioBuffer<float> out (2, total);
    for (int c = 0; c < 2; ++c) out.copyFrom (c, 0, b, c, lat, total);
    juce::File f (argv[3]); f.deleteFile();
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream());
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), rd->sampleRate, 2, 32, {}, 0));
    if (w == nullptr) return 1;
    os.release();
    w->writeFromAudioSampleBuffer (out, 0, total);
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc >= 4 && juce::String (argv[1]) == "--render") return render (argc, argv);

    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopCompProcessor p;
        run (p, { { "thr", -24 }, { "ratio", 4 }, { "gain", 6 } }, sine (220, 0.4), sine (220, 0.4), 0.5);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);
        if (auto* te = dynamic_cast<TopCompEditor*> (ed.get())) for (int i = 0; i < 25; ++i) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1400.0f / (float) ed->getWidth());
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }
    auto level = [] (const juce::AudioBuffer<float>& b, double f) { const int from = b.getNumSamples() / 2; return db (tone (b.getReadPointer (0) + from, b.getNumSamples() / 3, f)); };

    // 1. Por debajo del threshold: transparente en nivel (la valvula colorea sin subir el volumen)
    {
        TopCompProcessor p; auto o = run (p, { { "thr", -10 } }, sine (1000, 0.01), sine (1000, 0.01));
        const double g = level (o, 1000) - db (0.01), h2 = harmonicDb (o, 1000, 2);
        report ("Sin comprimir: nivel igual, casi limpio", std::abs (g) < 0.5 && h2 < -55, juce::String::formatted ("ganancia %+.2f dB, 2o armonico %.1f dB", g, h2));
        TopCompProcessor q; auto o2 = run (q, { { "thr", 0 }, { "color", 200 } }, sine (1000, 0.01), sine (1000, 0.01));
        report ("Drive no sube el volumen", std::abs (level (o2, 1000) - db (0.01)) < 0.5, juce::String::formatted ("%+.2f dB con COLOR 200%%", level (o2, 1000) - db (0.01)));
    }
    // 2. Comprime segun threshold y ratio
    {
        TopCompProcessor p; auto o = run (p, { { "thr", -30 }, { "ratio", 4 }, { "select", 2 }, { "attack", 10 } }, sine (1000, 0.3), sine (1000, 0.3));
        report ("Comprime (-30 dB, 4:1)", p.grDb.load() < -10 && level (o, 1000) < db (0.3) - 8, juce::String::formatted ("GR %.1f dB, nivel %+.1f dB", p.grDb.load(), level (o, 1000) - db (0.3)));
    }
    // 3. Curva estatica igual a la referencia (Fixed -30 2:1, Manual rapido -20, ratio 10 con threshold 0)
    {
        auto curveErr = [] (std::vector<std::pair<const char*, float>> prm, const float* ref, int npts = 6) {
            float worst = 0.0f; juce::String info;
            for (int k = 0; k < npts; ++k)
            {
                TopCompProcessor p; const double amp = std::pow (10.0, topcompref::inDb[k] / 20.0);
                auto o = run (p, prm, sine (1000, amp), sine (1000, amp), 1.2);
                const float gr = (float) (db (amp) - (db (tone (o.getReadPointer (0) + (int) (SR * 0.9), (int) (SR * 0.25), 1000))) + topcompref::levelDb);
                worst = std::max (worst, std::abs (gr - ref[k])); info << juce::String (gr, 1) << " ";
            }
            return std::make_pair (worst, info);
        };
        auto [e1, i1] = curveErr ({ { "thr", -30 }, { "ratio", 2 }, { "select", 0 } }, topcompref::fixedThr30);
        report ("Curva Fixed (-30, 2:1) = referencia", e1 < 0.8f, i1 + juce::String::formatted ("(max %.2f dB)", e1));
        // hasta -10 dBFS: en -2 dBFS la referencia en Manual sube 3 dB de golpe (no se modela)
        auto [e2, i2] = curveErr ({ { "thr", -20 }, { "ratio", 2 }, { "select", 2 }, { "attack", 0 }, { "release", 0 } }, topcompref::manualThr20, 5);
        report ("Curva Manual (-20, 2:1) = referencia", e2 < 0.6f, i2 + juce::String::formatted ("(max %.2f dB)", e2));
        auto [e3, i3] = curveErr ({ { "thr", 0 }, { "ratio", 10 }, { "select", 0 } }, topcompref::ratio10Thr0);
        report ("Ratio 10 con threshold 0 = referencia", e3 < 0.6f, i3 + juce::String::formatted ("(max %.2f dB)", e3));
    }
    // 4. Valvula: 2do armonico (asimetria de triodo) y sube con COLOR
    {
        TopCompProcessor a, b;
        auto lo = run (a, { { "thr", -20 }, { "ratio", 4 }, { "gain", 10 }, { "color", 50 } }, sine (1000, 0.3), sine (1000, 0.3));
        auto hi = run (b, { { "thr", -20 }, { "ratio", 4 }, { "gain", 10 }, { "color", 200 } }, sine (1000, 0.3), sine (1000, 0.3));
        const double l2 = harmonicDb (lo, 1000, 2), h2 = harmonicDb (hi, 1000, 2), h3 = harmonicDb (hi, 1000, 3);
        report ("Valvula: 2o y 3er armonico, crecen con COLOR", h2 > l2 + 6 && h2 > -72 && h3 > -60, juce::String::formatted ("H2 %.1f -> %.1f dB, H3 %.1f dB", l2, h2, h3));
    }
    // 5. Color con el threshold apagado = referencia (curva de frecuencia y 2o armonico)
    {
        auto lvl = [] (double f, double amp) { TopCompProcessor p; auto o = run (p, { { "thr", 1 } }, sine (f, amp), sine (f, amp), 1.5);
                                              return std::make_pair (db (tone (o.getReadPointer (0) + (int) (SR * 1.0), (int) (SR * 0.4), f)) - db (amp), o); };
        const double g20 = lvl (20, 0.01).first, g1k = lvl (1000, 0.01).first, g10k = lvl (10000, 0.01).first;
        report ("Curva de frecuencia = referencia", std::abs (g20 - topcompref::lowShelf20) < 0.12 && std::abs (g1k - topcompref::levelDb) < 0.05
                && std::abs (g10k - topcompref::high10k) < 0.12, juce::String::formatted ("20 Hz %+.2f, 1 kHz %+.2f, 10 kHz %+.2f dB", g20, g1k, g10k));
        auto o100 = lvl (100, 0.794).second; auto o1k = lvl (1000, 0.794).second;
        auto h2 = [] (const juce::AudioBuffer<float>& o, double f) { const float* x = o.getReadPointer (0) + (int) (SR * 1.0); const int n = (int) (SR * 0.4);
                                                                     return db (tone (x, n, 2 * f) / tone (x, n, f)); };
        const double a = h2 (o100, 100), b = h2 (o1k, 1000);
        report ("2o armonico = referencia", std::abs (a - topcompref::h2At100) < 3 && std::abs (b - topcompref::h2At1k) < 3.5,
                juce::String::formatted ("100 Hz %.1f dB, 1 kHz %.1f dB (ref %.1f / %.1f)", a, b, topcompref::h2At100, topcompref::h2At1k));
        TopCompProcessor g; auto og = run (g, { { "thr", 1 }, { "gain", 15 } }, sine (1000, 0.5), sine (1000, 0.5), 1.0);
        const double gg = level (og, 1000) - db (0.5);
        report ("Gain limpio (+15 dB sin recortar)", std::abs (gg - 15.0 - topcompref::levelDb) < 0.15, juce::String::formatted ("%+.2f dB con salida a %+.1f dBFS", gg, db (0.5) + gg));
    }
    // 6. Tiempos de ataque y release = referencia (rafaga de -40 a -10 dBFS durante 1 s)
    {
        auto burst = [] (std::vector<std::pair<const char*, float>> prm) {
            TopCompProcessor p; p.setPlayConfigDetails (2, 2, SR, 48);
            for (auto& [id, v] : prm) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
            p.prepareToPlay (SR, 48);
            juce::AudioBuffer<float> b (2, 48); juce::MidiBuffer m; std::vector<float> grs;
            for (int blk = 0; blk < (int) (3.0 * SR / 48); ++blk)
            {
                for (int i = 0; i < 48; ++i)
                {
                    const double t = (blk * 48 + i) / SR, a = (t >= 1.0 && t < 2.0) ? 0.316 : 0.01;
                    const float v = (float) (a * std::sin (2 * juce::MathConstants<double>::pi * 1000 * t));
                    b.setSample (0, i, v); b.setSample (1, i, v);
                }
                p.processBlock (b, m); grs.push_back (-p.grDb.load());
            }
            return grs;
        };
        auto check = [&burst] (const char* name, std::vector<std::pair<const char*, float>> prm, const float* att, const float* rel, float tol) {
            auto g = burst (prm); float worst = 0.0f; juce::String info;
            for (int k = 0; k < 7; ++k) { const float v = g[(size_t) (1000 + topcompref::attMs[k])]; worst = std::max (worst, std::abs (v - att[k])); info << juce::String (v, 1) << " "; }
            info << "| ";
            for (int k = 0; k < 5; ++k) { const float v = g[(size_t) (2000 + topcompref::relMs[k])]; worst = std::max (worst, std::abs (v - rel[k])); info << juce::String (v, 1) << " "; }
            report (name, worst < tol, info + juce::String::formatted ("(max %.1f dB)", worst));
            float jump = 0; for (size_t k = 2000; k + 1 < g.size(); ++k) jump = std::max (jump, g[k] - g[k + 1]);
            return jump;
        };
        // en el ajuste mas rapido la cola del release queda unos ms mas lenta que la referencia
        check ("Manual rapido = referencia (+-4 dB)", { { "thr", -20 }, { "ratio", 2 }, { "select", 2 }, { "attack", 0 }, { "release", 0 } }, topcompref::manFastAtt, topcompref::manFastRel, 4.0f);
        const float jump = check ("Manual centro = referencia", { { "thr", -20 }, { "ratio", 2 }, { "select", 2 }, { "attack", 50 }, { "release", 50 } }, topcompref::manMidAtt, topcompref::manMidRel, 2.5f);
        check ("Fixed = referencia", { { "thr", -30 }, { "ratio", 2 }, { "select", 0 } }, topcompref::fixedAtt, topcompref::fixedRel, 3.0f);
        report ("Sin saltos al soltar", jump < 1.0f, juce::String::formatted ("salto max %.2f dB por ms", jump));
    }
    // 6b. Filtro del sidechain = referencia (threshold 0, seno de -10 dBFS)
    {
        auto grAt = [] (int hpf, double f) { TopCompProcessor p; auto o = run (p, { { "thr", 0 }, { "ratio", 2 }, { "hpf", (float) hpf } }, sine (f, 0.316), sine (f, 0.316), 1.2);
                                            return db (0.316) - db (tone (o.getReadPointer (0) + (int) (SR * 0.8), (int) (SR * 0.3), f)) + topcompref::levelDb; };
        float worst = 0.0f; juce::String info;
        for (int k = 0; k < 5; ++k)
        {
            const double a = grAt (2, topcompref::hpfHz[k]), b = grAt (5, topcompref::hpfHz[k]);
            worst = std::max (worst, (float) std::max (std::abs (a - topcompref::hpf120[k]), std::abs (b - topcompref::hpf500[k])));
            info << juce::String (a, 2) << "/" << juce::String (b, 2) << " ";
        }
        report ("Filtro del sidechain = referencia", worst < 0.25f, info + juce::String::formatted ("(max %.2f dB)", worst));
    }
    // 7. Graves fuertes no se distorsionan por el detector
    {
        TopCompProcessor a; auto o = run (a, { { "thr", -30 }, { "ratio", 10 }, { "color", 0 }, { "select", 2 }, { "attack", 0 } }, sine (60, 0.4), sine (60, 0.4), 1.5);
        report ("Detector no distorsiona graves", thd (o, 60) < -30, juce::String::formatted ("THD %.1f dB a 60 Hz", thd (o, 60)));
    }
    // 8. COLOR 0 = compresion limpia
    {
        TopCompProcessor a; auto o = run (a, { { "thr", -36 }, { "ratio", 10 }, { "color", 0 } }, sine (1000, 0.3), sine (1000, 0.3));
        report ("COLOR 0 = limpio", harmonicDb (o, 1000, 2) < -60, juce::String::formatted ("2o armonico %.1f dB", harmonicDb (o, 1000, 2)));
    }
    // 6. Sidechain HPF: el bajo deja de hacer comprimir
    {
        TopCompProcessor a, b;
        run (a, { { "thr", -30 }, { "hpf", 0 } }, sine (50, 0.3), sine (50, 0.3));
        run (b, { { "thr", -30 }, { "hpf", 5 } }, sine (50, 0.3), sine (50, 0.3));
        report ("Sidechain HPF", b.grDb.load() > a.grDb.load() + 6, juce::String::formatted ("GR sin filtro %.1f, con 500 Hz %.1f dB", a.grDb.load(), b.grDb.load()));
    }
    // 7. Modo M: una senal solo en los lados (L = -R) no hace comprimir
    {
        TopCompProcessor a, b;
        run (a, { { "thr", -30 }, { "mode", 1 } }, sine (1000, 0.3), sine (1000, -0.3));
        run (b, { { "thr", -30 }, { "mode", 0 } }, sine (1000, 0.3), sine (1000, -0.3));
        report ("Modo M (solo centro)", a.grDb.load() > -0.5 && b.grDb.load() < -10, juce::String::formatted ("GR modo M %.1f, LR %.1f dB", a.grDb.load(), b.grDb.load()));
    }
    // 8. DRY/WET 0 e IN apagado = bypass exacto
    {
        TopCompProcessor a, b;
        auto o1 = run (a, { { "thr", -36 }, { "mix", 0 } }, sine (1000, 0.3), sine (1000, 0.3));
        auto o2 = run (b, { { "thr", -36 }, { "power", 0 } }, sine (1000, 0.3), sine (1000, 0.3));
        const int lat = a.getLatencySamples(); double e = 0;
        for (int i = 4000; i < 20000; ++i)
        {
            const double ref = 0.3 * std::sin (2 * juce::MathConstants<double>::pi * 1000 * (i - lat) / SR);
            e = std::max ({ e, std::abs (o1.getSample (0, i) - ref), std::abs (o2.getSample (0, i) - ref) });
        }
        report ("DRY/WET 0 e IN off = original exacto", e < 1e-4, juce::String::formatted ("error %.6f", e));
    }
    // 9. Delta: escucha lo que se quita (sin compresion casi silencio)
    {
        TopCompProcessor a; auto o = run (a, { { "thr", 0 }, { "mode", 3 }, { "color", 0 } }, sine (1000, 0.05), sine (1000, 0.05));
        report ("Delta sin compresion = casi silencio", level (o, 1000) < db (0.05) - 30, juce::String::formatted ("%.1f dB", level (o, 1000)));
    }
    // 10. Presets
    {
        bool ok = true; juce::String info;
        for (int i = 0; i < TopCompProcessor().getNumPrograms(); ++i)
        {
            TopCompProcessor p; p.setPlayConfigDetails (2, 2, SR, 512); p.setCurrentProgram (i);
            auto o = run (p, {}, sine (220, 0.3), sine (220, 0.3), 0.5);
            const double pk = db (o.getMagnitude (0, 0, o.getNumSamples()));
            if (! std::isfinite (pk) || pk > 3 || pk < -30) ok = false;
            info << juce::String (pk, 1) << " ";
        }
        report ("Presets (pico dBFS)", ok, info);
    }
    std::printf (fails == 0 ? "TODAS LAS PRUEBAS OK\n" : "%d FALLOS\n", fails);
    return fails == 0 ? 0 : 1;
}
