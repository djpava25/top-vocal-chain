// Pruebas de Top Expansion: transparencia, cuanto sube el volumen, forma de la curva, techo 0 dB, tres bandas,
// sobremuestreo, salida, encendido, presets, estado e interfaz. Modos --render y --snapshot.
#include "TopExpansionProcessor.h"
#include "TopExpansionEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-46s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static void setP (TopExpansionProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static const double SR = 48000.0;
using Vec = std::vector<float>;
static constexpr double twoPi = juce::MathConstants<double>::twoPi;

static std::unique_ptr<TopExpansionProcessor> make (std::initializer_list<std::pair<const char*, float>> v)
{
    auto p = std::make_unique<TopExpansionProcessor>();
    for (auto& [id, val] : v) setP (*p, id, val);
    p->setPlayConfigDetails (2, 2, SR, 512);
    p->prepareToPlay (SR, 512);
    return p;
}
static Vec run (TopExpansionProcessor& p, const Vec& x)
{
    Vec y (x.size());
    juce::AudioBuffer<float> b (2, 512);
    for (size_t pos = 0; pos < x.size(); pos += 512)
    {
        const int n = (int) std::min<size_t> (512, x.size() - pos);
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
    for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (a * std::sin (twoPi * f * (double) i / SR));
    return x;
}
static double tone (const Vec& x, double f, double from = 0.5, double len = 0.4)
{
    const int i0 = (int) (from * SR), n = (int) (len * SR); double re = 0, im = 0, ws = 0;
    for (int i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (twoPi * i / (n - 1)); ws += w;
        re += x[(size_t) (i0 + i)] * w * std::cos (twoPi * f * (i0 + i) / SR); im += x[(size_t) (i0 + i)] * w * std::sin (twoPi * f * (i0 + i) / SR);
    }
    return 2.0 * std::sqrt (re * re + im * im) / ws;
}
static double db (double v) { return 20.0 * std::log10 (v + 1e-15); }
static double peak (const Vec& x, double from = 0.3) { double m = 0; for (size_t i = (size_t) (from * SR); i < x.size(); ++i) m = std::max (m, (double) std::abs (x[i])); return m; }
static double rms (const Vec& x, double from = 0.3) { double s = 0; size_t n = 0; for (size_t i = (size_t) (from * SR); i < x.size(); ++i, ++n) s += (double) x[i] * x[i]; return std::sqrt (s / (double) n); }

static int render (int argc, char** argv)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (juce::File (argv[2])));
    if (rd == nullptr) { std::printf ("no puedo leer %s\n", argv[2]); return 1; }
    const int total = (int) rd->lengthInSamples;
    juce::AudioBuffer<float> in (2, total); rd->read (&in, 0, total, 0, true, true);
    TopExpansionProcessor p; p.setPlayConfigDetails (2, 2, rd->sampleRate, 512);
    for (int a = 4; a < argc; ++a)
    {
        const juce::String kv (argv[a]);
        if (p.apvts.getParameter (kv.upToFirstOccurrenceOf ("=", false, false)) == nullptr) { std::printf ("parametro desconocido %s\n", argv[a]); return 1; }
        setP (p, kv.upToFirstOccurrenceOf ("=", false, false), kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
    }
    p.prepareToPlay (rd->sampleRate, 512);
    const int lat = p.getLatencySamples();
    juce::AudioBuffer<float> b (2, total + lat); b.clear();
    for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, in, c, 0, total);
    juce::MidiBuffer m;
    for (int pos = 0; pos < b.getNumSamples(); pos += 512)
    { juce::AudioBuffer<float> sub (b.getArrayOfWritePointers(), 2, pos, std::min (512, b.getNumSamples() - pos)); p.processBlock (sub, m); }
    juce::AudioBuffer<float> out (2, total);
    for (int c = 0; c < 2; ++c) out.copyFrom (c, 0, b, c, lat, total);
    juce::File f (argv[3]); f.deleteFile();
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream());
    std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (os.get(), rd->sampleRate, 2, 32, {}, 0));
    if (w == nullptr) return 1;
    os.release(); w->writeFromAudioSampleBuffer (out, 0, total);
    return 0;
}

static int snapshot (const char* path)
{
    auto p = make ({ { "input", 2.0f }, { "curve", 15.0f } });
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    auto* e = dynamic_cast<TopExpansionEditor*> (ed.get());
    auto x = sine (220, -4, 1.5);
    juce::AudioBuffer<float> b (2, 512);
    for (size_t pos = 0; pos + 512 <= x.size(); pos += 512)
    {
        for (int i = 0; i < 512; ++i) { b.setSample (0, i, x[pos + (size_t) i]); b.setSample (1, i, x[pos + (size_t) i]); }
        juce::MidiBuffer m; p->processBlock (b, m); e->tickNow();
    }
    ed->setSize (TopExpansionEditor::baseW, TopExpansionEditor::baseH);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File f (path); f.deleteFile(); juce::FileOutputStream fo (f); juce::PNGImageFormat().writeImageToStream (img, fo);
    std::printf ("captura %s\n", path);
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc >= 4 && juce::String (argv[1]) == "--render") return render (argc, argv);
    if (argc >= 3 && juce::String (argv[1]) == "--snapshot") return snapshot (argv[2]);

    // 1. Expansion 0 = transparente
    {
        auto p = make ({ { "effect", 0 } }); auto y = run (*p, sine (1000, -12, 1.0));
        const double g = db (tone (y, 1000)) + 12.0, h3 = db (tone (y, 3000) / tone (y, 1000));
        report ("Expansion 0 = transparente", std::abs (g) < 0.05 && h3 < -90, juce::String::formatted ("%+.3f dB, H3 %.0f dB", g, h3));
    }
    // 2. Sube el volumen de lo suave sin pasar de 0 dBFS
    {
        auto p = make ({}); auto y = run (*p, sine (1000, -12, 1.0));
        const double g = db (tone (y, 1000)) + 12.0;
        report ("Senal de -12 dBFS sube (curva 0)", g > 2.5 && g < 4.0, juce::String::formatted ("%+.2f dB", g));
        auto q = make ({}); auto z = run (*q, sine (1000, 0, 1.0));
        report ("Seno a 0 dBFS: pico no pasa de 0, suena mas fuerte", db (peak (z)) < 0.05 && db (rms (z)) > db (std::sqrt (0.5)) + 0.5,
                juce::String::formatted ("pico %+.2f dBFS, RMS %+.2f dB", db (peak (z)), db (rms (z)) - db (std::sqrt (0.5))));
    }
    // 3. La Curva cambia la forma: +50 mas cuerpo que -50
    {
        auto a = make ({ { "curve", -50 } }), b = make ({ { "curve", 50 } });
        const double ga = db (tone (run (*a, sine (1000, -12, 1.0)), 1000)) + 12.0, gb = db (tone (run (*b, sine (1000, -12, 1.0)), 1000)) + 12.0;
        report ("Curva +50 da mas cuerpo que -50", gb > ga + 2.0, juce::String::formatted ("-50: %+.2f dB, +50: %+.2f dB", ga, gb));
        // valores de la referencia medidos con sus renders (seno de 1 kHz a -12 dBFS): -50 +1.09, 0 +3.34, +50 +5.04 dB
        auto z = make ({ { "curve", 0 } });
        const double g0 = db (tone (run (*z, sine (1000, -12, 1.0)), 1000)) + 12.0;
        report ("Curvas iguales a la referencia (-50/0/+50)", std::abs (ga - 1.089) < 0.05 && std::abs (g0 - 3.336) < 0.05 && std::abs (gb - 5.041) < 0.05,
                juce::String::formatted ("%+.2f / %+.2f / %+.2f dB", ga, g0, gb));
    }
    // 4. Simetrica: solo armonicos impares en modo directo
    {
        auto p = make ({}); auto y = run (*p, sine (1000, -3, 1.0));
        const double h2 = db (tone (y, 2000) / tone (y, 1000)), h3 = db (tone (y, 3000) / tone (y, 1000));
        report ("Armonicos impares (H2 casi nada)", h2 < -80 && h3 > -40, juce::String::formatted ("H2 %.0f dB, H3 %.1f dB", h2, h3));
    }
    // 5. Sobremuestreo: poco aliasing con agudos fuertes
    {
        auto p = make ({ { "curve", 50 } }); auto y = run (*p, sine (7000, 0, 1.0));
        double worst = -200; for (double f : { 13000.0, 1000.0, 9000.0, 5000.0 }) worst = std::max (worst, db (tone (y, f) / tone (y, 7000)));
        report ("Aliasing bajo (7 kHz a 0 dBFS)", worst < -60, juce::String::formatted ("peor %.0f dB", worst));
    }
    // 6. Techo 0 dB y margen sin techo
    {
        auto a = make ({ { "input", 12 } }); auto ya = run (*a, sine (1000, 0, 1.0));
        // como la referencia: sin Tres bandas el pico de salida nunca pasa de 0 dBFS
        report ("Techo 0 dB: +12 de entrada sin pasar 0 dBFS", db (peak (ya)) <= 0.001, juce::String::formatted ("pico %+.3f dBFS", db (peak (ya))));
        // sin techo lo que pasa de 0 dBFS vuelve a bajar por la curva (como la referencia): el pico no sube y suena distinto al recorte
        auto b = make ({ { "clip", 0 }, { "input", 6 } }); auto yb = run (*b, sine (1000, 0, 1.0));
        auto c = make ({ { "clip", 1 }, { "input", 6 } }); auto yc = run (*c, sine (1000, 0, 1.0));
        report ("Sin techo: lo que pasa de 0 dBFS baja otra vez", db (peak (yb)) <= 0.001 && db (rms (yb)) < db (rms (yc)) - 1.0,
                juce::String::formatted ("pico %+.2f dBFS, RMS %.1f dB menos que con techo", db (peak (yb)), db (rms (yc)) - db (rms (yb))));
    }
    // 7. Tres bandas con Expansion 0 suman plano
    {
        double worst = 0; juce::String info;
        for (double f : { 60.0, 240.0, 1000.0, 2400.0, 8000.0 })
        {
            auto p = make ({ { "bands", 1 }, { "effect", 0 } });
            const double g = db (tone (run (*p, sine (f, -12, 1.2)), f, 0.6, 0.5)) + 12.0;
            worst = std::max (worst, std::abs (g)); info << juce::String (g, 2) << " ";
        }
        report ("Tres bandas suman plano", worst < 0.1, info);
        // con la curva, cerca de cada cruce el seno se reparte en dos bandas y sube un poco (referencia: +0.55 en 250 Hz, +0.59 en 2.2 kHz)
        juce::String bump; bool okb = true;
        for (auto [f, want] : { std::pair<double, double> { 250.0, 0.55 }, { 800.0, 0.32 }, { 2200.0, 0.59 } })
        {
            auto a = make ({ { "bands", 1 } }), d = make ({});
            const double g = db (rms (run (*a, sine (f, -3, 1.2)), 0.6) / rms (run (*d, sine (f, -3, 1.2)), 0.6));
            okb = okb && std::abs (g - want) < 0.12; bump << juce::String (g, 2) << " ";
        }
        report ("Tres bandas como la referencia (cruces 250 Hz y 2.2 kHz)", okb, bump);
    }
    // 8. Salida exacta y encendido = senal original
    {
        auto p = make ({ { "effect", 0 }, { "output", -6 } });
        const double g = db (tone (run (*p, sine (1000, -12, 1.0)), 1000)) + 12.0;
        report ("Salida -6 dB", std::abs (g + 6.0) < 0.05, juce::String::formatted ("%+.3f dB", g));
        auto q = make ({ { "power", 0 }, { "input", 12 } }); auto x = sine (440, -6, 1.0); auto y = run (*q, x);
        const int lat = q->getLatencySamples(); double e = 0;
        for (size_t i = (size_t) lat + 2000; i < x.size(); ++i) e = std::max (e, (double) std::abs (y[i] - x[i - (size_t) lat]));
        report ("Apagado = original exacto", e < 1e-6, juce::String::formatted ("latencia %d, error %.1e", lat, e));
    }
    // 9. Presets y estado
    {
        bool ok = true; juce::String info;
        for (int i = 0; i < TopExpansionProcessor().getNumPrograms(); ++i)
        {
            auto p = make ({}); p->setCurrentProgram (i); p->prepareToPlay (SR, 512);
            const double pk = db (peak (run (*p, sine (220, -3, 0.8))));
            if (! std::isfinite (pk) || pk > 3.5 || pk < -20) ok = false;
            info << juce::String (pk, 1) << " ";
        }
        report ("Presets (pico dBFS)", ok, info);
        auto a = make ({ { "curve", 33 }, { "bands", 1 } }); juce::MemoryBlock mb; a->getStateInformation (mb);
        auto b = make ({}); b->setStateInformation (mb.getData(), (int) mb.getSize());
        report ("Guarda y recupera el estado", std::abs (b->settings().curve - 33.0 / 50.0) < 1e-3 && b->settings().bands, "");
    }
    // 10. Interfaz
    {
        auto p = make ({});
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        ed->setSize (TopExpansionEditor::baseW, TopExpansionEditor::baseH);
        if (auto* e = dynamic_cast<TopExpansionEditor*> (ed.get())) for (int i = 0; i < 5; ++i) e->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        report ("Interfaz se dibuja", img.getWidth() == TopExpansionEditor::baseW, juce::String (img.getWidth()) + "x" + juce::String (img.getHeight()));
    }
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODAS LAS PRUEBAS PASARON" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
