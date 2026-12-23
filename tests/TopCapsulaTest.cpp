// Pruebas de Top Capsula 2: lo que suena es la curva que se diseno (cada microfono, patron, distancia, angulo y tu microfono),
// una voz grabada con un microfono sale con la respuesta oficial del otro, sin latencia, la distorsion es la publicada,
// el nivelado iguala el volumen, los cambios no hacen clic, los proyectos de la version 1 suenan igual, y la ventana.
//   --snapshot <png> [ancho] [id=valor ...]     --render <entrada.wav> <salida.wav> [id=valor ...]     --pelicula <carpeta>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "TopCapsulaProcessor.h"
#include "TopCapsulaEditor.h"
#include <cstdio>

using Vec = std::vector<float>;
static int fails = 0;
static void report (const char* name, bool ok, const juce::String& info)
{
    std::printf ("%-62s %s  %s\n", name, ok ? "OK   " : "FALLO", info.toRawUTF8()); std::fflush (stdout);
    if (! ok) ++fails;
}
static juce::String txt (const char* f, double a = 0, double b = 0, double c = 0, double d = 0) { return juce::String::formatted (f, a, b, c, d); }
static void put (TopCapsulaProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
using Set = std::initializer_list<std::pair<const char*, float>>;
static std::unique_ptr<TopCapsulaProcessor> make (Set v, double sr = 48000.0, int block = 512)
{
    auto p = std::make_unique<TopCapsulaProcessor>();
    put (*p, "sat", 0);                             // las pruebas de curva van sin electronica
    for (auto& kv : v) put (*p, kv.first, kv.second);
    p->setPlayConfigDetails (2, 2, sr, block); p->prepareToPlay (sr, block);
    return p;
}
static Vec run (TopCapsulaProcessor& p, const Vec& x, int block = 512)
{
    Vec y (x.size()); juce::AudioBuffer<float> b (2, block); juce::MidiBuffer m;
    for (size_t i = 0; i < x.size(); i += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, x.size() - i); b.setSize (2, n, false, false, true);
        for (int c = 0; c < 2; ++c) std::memcpy (b.getWritePointer (c), x.data() + i, sizeof (float) * (size_t) n);
        p.processBlock (b, m); std::memcpy (y.data() + i, b.getReadPointer (0), sizeof (float) * (size_t) n);
    }
    return y;
}
static std::vector<float> espectro (const Vec& y, int ord)
{
    juce::dsp::FFT f (ord); const int N = 1 << ord; std::vector<float> d ((size_t) (2 * N), 0.0f); std::copy (y.begin(), y.begin() + std::min ((int) y.size(), N), d.begin());
    f.performFrequencyOnlyForwardTransform (d.data(), true); d.resize ((size_t) (N / 2 + 1)); return d;
}
static std::vector<float> response (TopCapsulaProcessor& p, double sr)
{
    const int ord = sr > 100000 ? 17 : sr > 50000 ? 16 : 15; Vec x ((size_t) 1 << ord, 0.0f); x[0] = 1.0f; run (p, Vec (16384, 0.0f)); return espectro (run (p, x), ord);
}
static float dbAt (const std::vector<float>& m, double sr, float f)
{
    const float b = f / (float) sr * (float) (2 * (m.size() - 1)); const int i = (int) b; const float t = b - (float) i;
    return juce::Decibels::gainToDecibels (m[(size_t) i] * (1 - t) + m[(size_t) i + 1] * t, -200.0f);
}
static float worstError (TopCapsulaProcessor& p, double sr, float fLo = 35.0f, float fHi = 18000.0f, float* where = nullptr)
{
    const auto m = response (p, sr); const auto s = p.settings(); float w = 0;
    for (int i = 0; i < 90; ++i) { const float f = fLo * std::pow (fHi / fLo, (float) i / 89.0f), e = std::abs (dbAt (m, sr, f) - cap::totalDb (s, f)); if (e > w) { w = e; if (where != nullptr) *where = f; } }
    return w;
}
static Vec sine (double f, float db, double secs, double sr = 48000.0) { Vec v ((size_t) (secs * sr)); for (size_t i = 0; i < v.size(); ++i) v[i] = juce::Decibels::decibelsToGain (db) * (float) std::sin (juce::MathConstants<double>::twoPi * f * (double) i / sr); return v; }
static double rms (const Vec& v, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; ++i) s += (double) v[i] * v[i]; return std::sqrt (s / (double) (b - a)); }
// distorsion total en % con un seno; nivel en dB SPL (0 dBFS = 120)
static double thd (int mic, float knob, double hz, double spl)
{
    auto p = make ({ { "mic", (float) mic }, { "amt", 0 }, { "sat", knob }, { "auto", 0 } }); const int N = 32768; const double f0 = std::round (hz / 48000.0 * N) * 48000.0 / N;
    const auto y = run (*p, sine (f0, (float) (spl - 120.0), 3.0 * N / 48000.0)); double h[8] {};
    for (int k = 1; k < 8; ++k) { double a = 0, b = 0; for (int i = 0; i < N; ++i) { const double w = juce::MathConstants<double>::twoPi * f0 * k * i / 48000.0; a += y[(size_t) (2 * N - 1 + i)] * std::cos (w); b += y[(size_t) (2 * N - 1 + i)] * std::sin (w); } h[k] = a * a + b * b; }
    double s = 0; for (int k = 2; k < 8; ++k) s += h[k]; return 100.0 * std::sqrt (s / h[1]);
}
// ruido con la forma de una voz cantada, para comparar volumen
static Vec vozDeRuido (double secs)
{
    juce::Random r (11); Vec v ((size_t) (secs * 48000)); float a = 0, b = 0, c = 0, d = 0;
    for (auto& x : v) { const float n = r.nextFloat() * 2 - 1; a += 0.085f * (n - a); b += 0.085f * (a - b); c += 0.018f * (b - c); d += 0.018f * (c - d); x = 1.6f * (b - d) + 0.018f * n; }
    return v;
}

//==============================================================================
static void aplica (TopCapsulaProcessor& p, const juce::StringArray& a) { for (auto& s : a) if (s.containsChar ('=')) put (p, s.upToFirstOccurrenceOf ("=", false, false), s.fromFirstOccurrenceOf ("=", false, false).getFloatValue()); }
static bool png (const juce::Image& im, const juce::File& f) { f.deleteFile(); juce::FileOutputStream os (f); return os.openedOk() && juce::PNGImageFormat().writeImageToStream (im, os); }
static int snapshot (const char* path, int width, const juce::StringArray& a)
{
    auto p = make ({ { "src", 1 }, { "mic", 3 }, { "sat", 100 } }); aplica (*p, a); if (width > 0) p->viewW = width;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor()); auto* e = dynamic_cast<TopCapsulaEditor*> (ed.get());
    const float nivel = a.joinIntoString (" ").contains ("voz") ? -4.0f : -60.0f;
    double t0 = juce::Time::getMillisecondCounterHiRes(); auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); const double t1 = juce::Time::getMillisecondCounterHiRes() - t0;
    const auto x = sine (220, nivel, 0.05); for (int i = 0; i < 24; ++i) { run (*p, x); e->tickNow(); }
    t0 = juce::Time::getMillisecondCounterHiRes(); img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    std::printf ("primer cuadro %.0f ms, siguientes %.1f ms, %d x %d\n", t1, juce::Time::getMillisecondCounterHiRes() - t0, img.getWidth(), img.getHeight());
    return png (img, juce::File::getCurrentWorkingDirectory().getChildFile (path)) ? 0 : 1;
}
static int renderFile (const char* in, const char* out, const juce::StringArray& a)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File::getCurrentWorkingDirectory().getChildFile (in))); if (r == nullptr) return 2;
    const int n = (int) r->lengthInSamples; juce::AudioBuffer<float> b (2, n); r->read (&b, 0, n, 0, true, true); juce::MidiBuffer m;
    TopCapsulaProcessor p; aplica (p, a); p.setPlayConfigDetails (2, 2, r->sampleRate, 512); p.setNonRealtime (true); p.prepareToPlay (r->sampleRate, 512);
    for (int i = 0; i < n; i += 512) { juce::AudioBuffer<float> v (b.getArrayOfWritePointers(), 2, i, std::min (512, n - i)); p.processBlock (v, m); }
    const auto f = juce::File::getCurrentWorkingDirectory().getChildFile (out); f.deleteFile(); std::unique_ptr<juce::OutputStream> os (new juce::FileOutputStream (f));
    std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (os.get(), r->sampleRate, 2, 24, {}, 0)); if (w == nullptr) return 3;
    os.release(); return w->writeFromAudioSampleBuffer (b, 0, n) ? 0 : 4;
}

// un paseo por el gabinete, cuadro a cuadro y con el sonido de verdad: --pelicula <carpeta> <frase.wav> [ancho]
// la frase se repite: apagado, los nueve microfonos, acercarse con uno y girar otro
static int pelicula (const char* dir, const char* voz, int ancho)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File::getCurrentWorkingDirectory().getChildFile (voz))); if (r == nullptr) return 2;
    const double sr = r->sampleRate; const int fps = 30, paso = juce::roundToInt (sr / fps), porFrase = (int) (r->lengthInSamples / paso), n = porFrase * paso; juce::AudioBuffer<float> in (2, n); r->read (&in, 0, n, 0, true, true);
    TopCapsulaProcessor p; p.setPlayConfigDetails (2, 2, sr, paso); put (p, "mic", 1); put (p, "power", 0); p.prepareToPlay (sr, paso); p.viewW = ancho > 0 ? ancho : 1240;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto* e = dynamic_cast<TopCapsulaEditor*> (ed.get()); const auto d = juce::File::getCurrentWorkingDirectory().getChildFile (dir); d.createDirectory();
    static constexpr int orden[] { 1, 1, 0, 2, 3, 4, 5, 6, 7, 8, 3, 5 }; const int frases = 12, cuadros = frases * porFrase;
    juce::AudioBuffer<float> out (2, cuadros * paso), b (2, paso); juce::MidiBuffer m; auto rampa = [] (float t, float a, float c) { const float x = juce::jlimit (0.0f, 1.0f, (t - a) / (c - a)); return x * x * (3 - 2 * x); };
    for (int k = 0; k < cuadros; ++k)
    {
        const int f = k / porFrase; const float t = (float) (k % porFrase) / (float) porFrase;      // en que frase va y por donde
        if (k % porFrase == 0) { put (p, "power", f > 0 ? 1.0f : 0.0f); put (p, "mic", (float) orden[f]); put (p, "dist", 20); put (p, "ang", 0); }
        if (f == 10) put (p, "dist", 20.0f - 15.0f * (rampa (t, 0.25f, 0.50f) - rampa (t, 0.80f, 0.98f)));
        if (f == 11) put (p, "ang", 84.0f * (rampa (t, 0.22f, 0.50f) - rampa (t, 0.68f, 0.96f)));
        for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, in, c, (k % porFrase) * paso, paso);
        p.processBlock (b, m); for (int c = 0; c < 2; ++c) out.copyFrom (c, k * paso, b, c, 0, paso);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (3); e->tickNow (1.0f / (float) fps);
        const auto fl = d.getChildFile (juce::String::formatted ("c_%05d.jpg", k)); fl.deleteFile(); juce::FileOutputStream os (fl); juce::JPEGImageFormat j; j.setQuality (0.94f); j.writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f), os);
    }
    const auto f = d.getChildFile ("audio.wav"); f.deleteFile(); std::unique_ptr<juce::OutputStream> os (new juce::FileOutputStream (f)); std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (os.get(), sr, 2, 24, {}, 0)); if (w == nullptr) return 3;
    os.release(); return w->writeFromAudioSampleBuffer (out, 0, out.getNumSamples()) ? 0 : 4;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; juce::StringArray args (argv + 1, argc - 1);
    if (argc > 3 && args[0] == "--render") return renderFile (argv[2], argv[3], args);
    if (argc > 2 && args[0] == "--snapshot") return snapshot (argv[2], args[2].getIntValue(), args);

    if (argc > 3 && args[0] == "--pelicula") return pelicula (argv[2], argv[3], args[3].getIntValue());

    // 1. sin latencia: el golpe sale en la misma muestra en que entra
    {
        auto p = make ({}); Vec x (4096, 0.0f); run (*p, x); x[100] = 1; const auto y = run (*p, x); size_t k = 0; for (size_t i = 0; i < y.size(); ++i) if (std::abs (y[i]) > std::abs (y[k])) k = i;
        double antes = 0; for (size_t i = 0; i < 100; ++i) antes = std::max (antes, (double) std::abs (y[i]));
        report ("Sin latencia y sin pre-eco", p->getLatencySamples() == 0 && k == 100 && antes < 1.0e-6, txt ("pico en la muestra %.0f, antes %.1e", (double) k, antes));
    }
    // 2. las curvas oficiales estan en su lugar (valores leidos de las graficas de los fabricantes, contra 1 kHz)
    {
        struct V { int m, p; float f, db; }; const V v[] { { 1, 0, 9000, 2.3f }, { 1, 0, 16000, -4.5f }, { 1, 1, 9000, 4.2f }, { 1, 2, 5000, 2.1f }, { 2, 0, 10000, 1.4f }, { 2, 0, 100, -2.2f }, { 0, 0, 4000, 2.2f }, { 0, 1, 10000, 5.2f },
            { 4, 0, 4000, 2.8f }, { 4, 0, 9000, 2.8f }, { 5, 0, 8000, 6.3f }, { 5, 0, 2000, -1.2f }, { 6, 0, 6000, 4.5f }, { 7, 0, 11000, 3.5f }, { 7, 0, 5000, 0.7f },
            { 3, 0, 50, -6.1f }, { 3, 0, 100, -3.9f }, { 3, 0, 200, -0.9f }, { 3, 0, 630, -2.1f }, { 3, 0, 1600, 0.7f }, { 3, 0, 3500, 2.1f }, { 3, 0, 6500, 0.2f }, { 3, 0, 10000, 0.4f }, { 3, 0, 16000, -2.8f },
            { 3, 1, 50, 0.4f }, { 3, 1, 500, -1.0f }, { 3, 1, 6000, -0.9f }, { 3, 1, 11500, 1.5f }, { 3, 1, 16000, -1.0f },
            { 8, 0, 50, 0.1f }, { 8, 0, 300, -0.4f }, { 8, 0, 4000, 0.9f }, { 8, 0, 10000, 5.3f }, { 8, 0, 13000, 7.5f }, { 8, 0, 20000, -0.4f } };
        float w = 0; for (const auto& q : v) w = std::max (w, std::abs (cap::micDb (q.m, q.p, q.f) - q.db)); float ref = 0; for (int m = 0; m < cap::numProfiles; ++m) for (int p = 0; p < 3; ++p) ref = std::max (ref, std::abs (cap::micDb (m, p, 1000.0f)));
        report ("Curvas publicadas de los 9 microfonos", w < 0.35f && ref < 0.15f, txt ("peor diferencia %.2f dB, en 1 kHz %.2f dB", w, ref));
    }
    // 3. lo que suena es lo que se diseno
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        float worst = 0, at = 0; int wm = 0;
        for (int m = 0; m < cap::numProfiles; ++m)
            for (int pt = 0; pt < 3; ++pt)
            {
                if (sr > 50000 && (m + pt) % 3 != 0) continue;
                auto p = make ({ { "mic", (float) m }, { "pat", (float) pt }, { "src", (float) ((m * 3 + pt) % 13) }, { "dist", pt == 1 ? 8.0f : pt == 2 ? 45.0f : 20.0f }, { "ang", pt == 2 ? 30.0f : 0.0f }, { "cut", (float) (m % 4) }, { "amt", pt == 0 ? 100.0f : 160.0f } }, sr);
                float f = 0; const float e = worstError (*p, sr, 35, 18000, &f); if (e > worst) { worst = e; at = f; wm = m; }
            }
        report ("Todos los microfonos y patrones: curva exacta 35 Hz-18 kHz", worst < 0.15f, txt ("%.0f Hz: peor %.3f dB (en %.0f Hz, mic %.0f)", sr, worst, at, wm));
    }
    // 4. la prueba de verdad: una voz "grabada" con un microfono sale con la respuesta oficial del otro
    {
        float worst = 0; juce::String peor; cap::Designer d; d.prepare (48000);
        for (int src : { 1, 2, 3, 5 })
            for (int m = 0; m < cap::numProfiles; ++m)
            {
                // el "microfono" con que se grabo: un filtro con su curva oficial (se obtiene del propio disenador, con la correccion al reves)
                cap::Settings s; s.src = 0; s.mic = m; s.autoLevel = false; auto p = make ({ { "src", (float) src }, { "mic", (float) m }, { "auto", 0 } }); const auto r = response (*p, 48000.0);
                for (int i = 0; i < 60; ++i)
                {
                    const float f = 60.0f * std::pow (15000.0f / 60.0f, (float) i / 59.0f), e = std::abs (cap::sourceDb (src, f) + dbAt (r, 48000.0, f) - cap::micDb (m, 0, f));
                    if (e > worst) { worst = e; peor = juce::String::fromUTF8 (cap::sourceName (src)) + " -> " + juce::String::fromUTF8 (cap::profileName (m)) + txt (" en %.0f Hz", f); }
                }
            }
        report ("De tu microfono a la curva oficial del otro (60 Hz-15 kHz)", worst < 0.35f, txt ("peor %.2f dB: ", worst) + peor);
    }
    // 5. distancia: 20 cm no cambia nada; el paso de lejos a 20 cm es el que publica el fabricante; el omni no engorda
    {
        auto dif = [] (float c, float f, int pat) { return cap::proximityDb (pat, c, 0, f); };
        const float a50 = dif (20, 50, 0) - dif (200, 50, 0), a100 = dif (20, 100, 0) - dif (200, 100, 0), a200 = dif (20, 200, 0) - dif (200, 200, 0), o100 = dif (20, 100, 2) - dif (200, 100, 2);
        cap::Settings s; s.mic = 0; s.dist = 20; const float neutro = std::abs (cap::curveDb (s, 60) - cap::micDb (0, 0, 60)); s.dist = 5; const float c5 = cap::curveDb (s, 100) - cap::micDb (0, 0, 100); s.dist = 60; const float c60 = cap::curveDb (s, 100) - cap::micDb (0, 0, 100);
        report ("Proximidad: de lejos a 20 cm, como la grafica oficial", std::abs (a50 - 6.8f) < 0.9f && std::abs (a100 - 4.6f) < 0.6f && std::abs (a200 - 2.5f) < 0.5f && std::abs (o100 - 8.4f) < 0.9f, txt ("50 Hz +%.1f (6.8), 100 Hz +%.1f (4.6), 200 Hz +%.1f (2.5), ocho 100 Hz +%.1f (8.4) dB", a50, a100, a200, o100));
        report ("Distancia: 20 cm neutro, cerca sube y lejos baja", neutro < 0.01f && c5 > 7.0f && c5 < 13.0f && c60 < -2.5f && dif (3, 100, 1) == 0.0f, txt ("a 5 cm %+.1f dB, a 60 cm %+.1f dB en 100 Hz", c5, c60));
    }
    // 6. angulo: de lado se cierran los agudos (diagramas polares) y de frente no cambia nada
    {
        const float a = cap::offAxisDb (1, 0, 45, 16000), b = cap::offAxisDb (1, 0, 45, 1000), c = cap::offAxisDb (1, 0, 0, 16000), n = cap::offAxisDb (1, 2, 90, 1000); float sube = 0;
        for (int m = 0; m < cap::numProfiles; ++m) for (float an = 0; an < 90; an += 5) sube = std::max (sube, cap::offAxisDb (m, 0, an + 5, 12000) - cap::offAxisDb (m, 0, an, 12000));
        report ("Angulo: a 45 grados caen los agudos y no la voz", std::abs (a + 9.2f) < 0.3f && std::abs (b + 1.7f) < 0.3f && c == 0.0f && n < -20.0f && sube < 0.05f, txt ("16 kHz %.1f dB, 1 kHz %.1f dB, ocho a 90 grados %.0f dB", a, b, n));
    }
    // 7. un patron que el microfono de verdad no tiene suena en cardioide
    {
        cap::Settings a, b; a.mic = b.mic = 4; a.pat = 2; b.pat = 0; float w = 0; for (float f = 30; f < 18000; f *= 1.3f) w = std::max (w, std::abs (cap::curveDb (a, f) - cap::curveDb (b, f)));
        report ("Patrones: solo los que tiene el microfono real", w == 0.0f && ! cap::hasPattern (4, 1) && ! cap::hasPattern (8, 1) && ! cap::hasPattern (3, 2) && cap::hasPattern (1, 2), "47 FET y Reference solo cardioide; U 47 sin ocho");
    }
    // 8. la distorsion es la que publica cada fabricante para su nivel maximo
    {
        const double u87 = thd (1, 100, 1000, 117), u67 = thd (2, 100, 1000, 114), u67b = thd (2, 100, 1000, 134), m49 = thd (0, 100, 1000, 125), fet = thd (4, 100, 1000, 137), sony = thd (7, 100, 1000, 131), c414 = thd (6, 100, 1000, 120);
        report ("Distorsion publicada: 0.5 % en el nivel maximo", std::abs (u87 - 0.5) < 0.12 && std::abs (u67 - 0.5) < 0.1 && std::abs (m49 - 0.5) < 0.1 && std::abs (fet - 0.5) < 0.15, txt ("U87 %.2f, U67 %.2f, M49 %.2f, 47FET %.2f %%", u87, u67, m49, fet));
        report ("Valvula: 5 % veinte dB mas arriba; C-800G 1 % a 131 dB", u67b > 4.0 && u67b < 7.5 && std::abs (sony - 1.0) < 0.25 && c414 < 0.002, txt ("U67 a 134 dB %.1f %%, C-800G %.2f %%, C414 %.4f %%", u67b, sony, c414));
        const double g = thd (3, 100, 45, 127), g1 = thd (3, 100, 1000, 127), g94 = thd (3, 100, 1000, 94), g2 = thd (3, 200, 1000, 110);
        report ("U 47: 1 % a 127 dB y menos de 0.3 % a 94 dB", std::abs (g1 - 1.0) < 0.12 && g94 < 0.3, txt ("%.2f %% y %.3f %%", g1, g94));
        const double r1 = thd (8, 100, 1000, 120), r50 = thd (8, 100, 50, 120), r1b = thd (8, 100, 1000, 89.4); report ("Reference Cardioid: 1 % arriba, limpio a nivel de voz", std::abs (r1 - 1.0) < 0.12 && std::abs (r50 / r1 - 5.3) < 1.0 && r1b < 0.05, txt ("%.2f %% a 120 dB, 50 Hz %.1f %%, a 89 dB %.3f %%", r1, r50, r1b));
        report ("Transformador: los graves se saturan antes", g > g1 * 1.15 && g2 > 1.0, txt ("Gigante 45 Hz %.2f %%, 1 kHz %.2f %%; perilla a 200 %%: %.1f %%", g, g1, g2));
        auto p = make ({ { "mic", 6 }, { "amt", 0 }, { "sat", 200 }, { "auto", 0 } }); const auto x = vozDeRuido (0.5), y = run (*p, x); float w = 0; for (size_t i = 0; i < x.size(); ++i) w = std::max (w, std::abs (y[i] - x[i]));
        report ("Todo plano: sale identico a la entrada", w < 2.0e-6f, txt ("diferencia %.1e", w));
    }
    // 9. nivelar: la misma voz suena igual de fuerte con cualquier microfono
    {
        const auto x = vozDeRuido (3); auto k = [] (const Vec& v)
        {   // volumen con la curva K
            juce::dsp::IIR::Filter<float> a, b; a.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighShelf (48000, 1500, 0.71f, 1.585f); b.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (48000, 38, 0.5f);
            double s = 0; for (size_t i = 0; i < v.size(); ++i) { const float q = b.processSample (a.processSample (v[i])); if (i > 24000) s += (double) q * q; } return 10.0 * std::log10 (s / (double) (v.size() - 24000));
        };
        const double base = k (x); double mn = 99, mx = -99; for (int m = 0; m < cap::numProfiles; ++m) for (int pt = 0; pt < 3; ++pt) if (cap::hasPattern (m, pt)) for (float d : { 7.0f, 20.0f, 60.0f }) { auto p = make ({ { "mic", (float) m }, { "pat", (float) pt }, { "src", 1 }, { "dist", d } }); const double v = k (run (*p, x)) - base; mn = std::min (mn, v); mx = std::max (mx, v); }
        report ("Nivelar: mismo volumen con todos los microfonos", mx - mn < 2.0 && std::abs (mx + mn) < 2.0, txt ("de %+.2f a %+.2f dB", mn, mx));
    }
    // 10. cambiar de microfono, girar y alejar mientras suena: sin clics
    {
        auto p = make ({ { "sat", 100 }, { "src", 1 } }); const double f = 220; const auto x = sine (f, -12, 6.0); Vec y; y.reserve (x.size()); juce::Random r (5); const int B = 256; double quieto = 0, cambio = 0;
        auto dureza = [] (const Vec& v, size_t a, size_t b) { double m = 0; for (size_t i = std::max (a, (size_t) 4); i < b; ++i) m = std::max (m, (double) std::abs (v[i] - 4 * v[i - 1] + 6 * v[i - 2] - 4 * v[i - 3] + v[i - 4])); return m; };
        for (size_t i = 0; i + (size_t) B <= x.size(); i += (size_t) B)
        {
            const size_t k = i / (size_t) B; if (i > 96000 && k % 14 == 0) { switch ((k / 14) % 5) { case 0: put (*p, "mic", (float) r.nextInt (cap::numProfiles)); break; case 1: put (*p, "dist", 4.0f + 80.0f * r.nextFloat()); break; case 2: put (*p, "ang", 90.0f * r.nextFloat()); break; case 3: put (*p, "sat", (float) (r.nextInt (3) * 100)); break; default: put (*p, "power", r.nextBool() ? 1.0f : 0.0f); } }
            const auto o = run (*p, Vec (x.begin() + (long) i, x.begin() + (long) i + B), B); y.insert (y.end(), o.begin(), o.end());
        }
        quieto = dureza (y, 48000, 90000); cambio = dureza (y, 100000, y.size()); report ("Cambiar todo mientras suena: sin clics", cambio < quieto * 6.0 + 2.0e-5, txt ("aspereza quieta %.1e, cambiando %.1e", quieto, cambio));
    }
    // 11. el tamano de bloque no cambia el sonido, y exportar tampoco
    {
        const auto x = vozDeRuido (1); Vec ref; float w = 0; for (int bs : { 512, 1, 17, 64, 333, 4096 }) { auto p = make ({ { "mic", 5 }, { "src", 2 }, { "sat", 150 }, { "ang", 20 } }, 48000, bs); const auto y = run (*p, x, bs); if (ref.empty()) ref = y; else for (size_t i = 0; i < y.size(); ++i) w = std::max (w, std::abs (y[i] - ref[i])); }
        report ("Cualquier tamano de bloque: mismo sonido", w < 1.0e-6f, txt ("diferencia %.1e", w));
        auto p = make ({ { "mic", 1 } }); p->setNonRealtime (true); run (*p, Vec (2048, 0.0f)); put (*p, "mic", 5); put (*p, "src", 1); run (*p, Vec (2048, 0.0f)); report ("Exportar: el cambio entra de una vez", worstError (*p, 48000.0) < 0.1f, txt ("%.3f dB", worstError (*p, 48000.0)));
        auto q = make ({ { "mic", 7 } }); run (*q, vozDeRuido (0.2)); q->prepareToPlay (96000, 256); report ("Cambiar la frecuencia del proyecto", worstError (*q, 96000.0) < 0.1f, txt ("%.3f dB a 96 kHz", worstError (*q, 96000.0)));
    }
    // 12. mono y estereo
    {
        TopCapsulaProcessor p; p.setPlayConfigDetails (1, 1, 48000, 256); p.prepareToPlay (48000, 256); juce::AudioBuffer<float> b (1, 256); b.clear(); b.setSample (0, 0, 0.5f); juce::MidiBuffer m; p.processBlock (b, m);
        report ("Mono", std::abs (b.getSample (0, 0)) > 0.1f && p.checkBusesLayoutSupported (p.getBusesLayout()), "");
    }
    // 13. proyectos: guardar y abrir; los de la version 1 siguen sonando igual
    {
        auto a = make ({ { "mic", 5 }, { "dist", 9 }, { "ang", 33 }, { "pat", 2 }, { "src", 2 } }); a->viewW = 1500; juce::MemoryBlock d; a->getStateInformation (d); auto b = make ({}); b->setStateInformation (d.getData(), (int) d.getSize());
        report ("Guardar y abrir el proyecto", a->settings() == b->settings() && b->viewW == 1500 && b->settings().engine == 2, "");
        // un programa que automatiza puede dejar un interruptor a medias: al abrir el proyecto todo vuelve a su valor exacto
        float peor = 0; for (float m : { 0.2f, 0.45f, 0.63f, 0.8f }) { for (auto* q : b->getParameters()) q->setValue (m); b->setStateInformation (d.getData(), (int) d.getSize()); for (int i = 0; i < a->getParameters().size(); ++i) peor = std::max (peor, std::abs (a->getParameters()[i]->getValue() - b->getParameters()[i]->getValue())); }
        report ("Abrir encima de otros valores: todo vuelve exacto", peor < 1.0e-3f, txt ("diferencia %.1e", peor));
        // un proyecto de la version 1, tal como lo guardaba
        juce::ValueTree st ("TopCapsula"); st.setProperty ("program", 1, nullptr); const std::pair<const char*, float> v[] { { "src", 3 }, { "corr", 80 }, { "mic", 3 }, { "amt", 130 }, { "prox", 25 }, { "cut", 2 }, { "out", 0 }, { "auto", 1 }, { "sat", 0 }, { "power", 1 } };
        for (auto& kv : v) { juce::ValueTree c ("PARAM"); c.setProperty ("id", kv.first, nullptr); c.setProperty ("value", kv.second, nullptr); st.appendChild (c, nullptr); }
        juce::MemoryBlock o; juce::AudioProcessor::copyXmlToBinary (*st.createXml(), o); auto c = make ({ { "dist", 70 }, { "ang", 60 } }); c->setStateInformation (o.getData(), (int) o.getSize()); c->prepareToPlay (48000, 512); const auto s = c->settings(); const auto r = response (*c, 48000.0);
        // la formula de la version 1, escrita aparte
        auto v1 = [] (float f) { const float r80 = 80.0f / f; return cap::v1::measuredDb (3, 130, f) + 0.8f * cap::v1::correction (3, f) + 0.25f * 6.0f / (1.0f + (f / 180.0f) * (f / 180.0f)) - 10.0f * std::log10 (1.0f + r80 * r80 * r80 * r80); };
        double media = 0; for (int i = 0; i < 48; ++i) media += v1 (150.0f * std::pow (40.0f, (float) i / 47.0f)); float w = 0; for (int i = 0; i < 60; ++i) { const float f = 50.0f * std::pow (320.0f, (float) i / 59.0f); w = std::max (w, std::abs (dbAt (r, 48000.0, f) - (v1 (f) - (float) (media / 48)))); }
        report ("Un proyecto de la version 1 suena igual que antes", s.engine == 1 && std::abs (s.dist - 20) < 0.01f && s.ang == 0.0f && w < 0.4f, txt ("peor %.2f dB", w));
        auto n = make ({}); report ("Uno nuevo usa las curvas reales", n->settings().engine == 2, "");
    }
    // 14. presets
    {
        auto p = make ({ { "src", 2 }, { "corr", 70 } }); bool ok = p->getNumPrograms() >= 10; juce::StringArray nombres;
        for (int i = 0; i < p->getNumPrograms(); ++i) { p->setCurrentProgram (i); const auto s = p->settings(); ok = ok && s.src == 2 && std::abs (s.corr - 70) < 0.01f && s.engine == 2 && p->getProgramName (i).isNotEmpty() && std::abs (cap::autoGainDb (s)) < 12.0f; nombres.addIfNotAlreadyThere (p->getProgramName (i)); }
        report ("Presets: tu microfono no cambia", ok && nombres.size() == p->getNumPrograms(), juce::String (p->getNumPrograms()));
    }
    // 15. consumo
    {
        auto p = make ({ { "src", 1 }, { "sat", 100 }, { "mic", 3 } }, 48000, 256); const auto x = vozDeRuido (10); const double t0 = juce::Time::getMillisecondCounterHiRes(); run (*p, x, 256); const double pc = (juce::Time::getMillisecondCounterHiRes() - t0) / 100.0;
        cap::Designer d; d.prepare (48000); double mx = 0; for (int k = 0; k < 8; ++k) { d.begin (p->settings()); for (;;) { const double a = juce::Time::getMillisecondCounterHiRes(); const bool fin = d.step(); if (k > 1) mx = std::max (mx, juce::Time::getMillisecondCounterHiRes() - a); if (fin) break; } }
        report ("Consumo", pc < 12.0, txt ("%.1f %% de un nucleo en estereo a 48 kHz; el paso mas largo al cambiar la curva, %.2f ms", pc, mx));
    }
    // 16. la ventana
    {
        auto p = make ({ { "mic", 0 } }); std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor()); auto* e = dynamic_cast<TopCapsulaEditor*> (ed.get()); auto foto = [&] { return ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); }; auto a = foto();
        auto distinto = [] (const juce::Image& x, const juce::Image& y, juce::Rectangle<int> r) { int n = 0; for (int j = r.getY(); j < r.getBottom(); j += 3) for (int i = r.getX(); i < r.getRight(); i += 3) { const auto u = x.getPixelAt (i, j), v = y.getPixelAt (i, j); if (std::abs (u.getRed() - v.getRed()) + std::abs (u.getGreen() - v.getGreen()) + std::abs (u.getBlue() - v.getBlue()) > 40) ++n; } return n; };
        const juce::Rectangle<int> nicho (28, 64, 380, 420); put (*p, "mic", 5); juce::MessageManager::getInstance()->runDispatchLoopUntil (60); for (int i = 0; i < 30; ++i) e->tickNow(); auto b = foto(); put (*p, "ang", 60); juce::MessageManager::getInstance()->runDispatchLoopUntil (60); for (int i = 0; i < 4; ++i) e->tickNow(); auto c = foto();
        report ("Ventana: el nicho cambia de microfono y gira", distinto (a, b, nicho) > 900 && distinto (b, c, nicho) > 250, txt ("cambio %.0f, giro %.0f puntos", distinto (a, b, nicho), distinto (b, c, nicho)));
        run (*p, sine (220, -3, 0.3)); for (int i = 0; i < 10; ++i) e->tickNow(); auto d = foto(); report ("Ventana: la capsula se enciende con la voz", distinto (c, d, nicho) > 60, txt ("%.0f puntos", distinto (c, d, nicho)));
        ed->setSize (1860, 1140); foto(); ed->setSize (800, 490); foto(); const double t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 5; ++i) foto(); report ("Ventana: otros tamanos y tiempo de dibujo", ed->getWidth() == 800, txt ("%.1f ms por cuadro completo", (juce::Time::getMillisecondCounterHiRes() - t0) / 5));
    }
    std::printf ("\n%s\n", fails == 0 ? "TODO OK" : juce::String (juce::String (fails) + " FALLOS").toRawUTF8());
    return fails == 0 ? 0 : 1;
}
