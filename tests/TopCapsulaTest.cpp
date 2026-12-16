// Pruebas de Top Capsula: la curva que suena es la que se diseno (cada microfono, tu microfono, proximidad,
// corte), cantidad 0 transparente, latencia, nivelado, cambio sin clicks, encendido, frecuencias de muestreo,
// estado, presets e interfaz. Modo --snapshot <png> [ancho].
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
    std::printf ("%-55s %s  %s\n", name, ok ? "OK   " : "FALLO", info.toRawUTF8());
    if (! ok) ++fails;
}
static std::unique_ptr<TopCapsulaProcessor> make (std::initializer_list<std::pair<const char*, float>> v, double sr = 48000.0)
{
    auto p = std::make_unique<TopCapsulaProcessor>();
    { auto* q = p->apvts.getParameter ("sat"); q->setValueNotifyingHost (q->convertTo0to1 (0.0f)); }   // las pruebas de curva van sin saturacion
    for (auto& kv : v) { auto* q = p->apvts.getParameter (kv.first); q->setValueNotifyingHost (q->convertTo0to1 (kv.second)); }
    p->setPlayConfigDetails (2, 2, sr, 512);
    p->prepareToPlay (sr, 512);
    return p;
}
static Vec run (TopCapsulaProcessor& p, const Vec& x, int block = 512)
{
    Vec y (x.size());
    juce::AudioBuffer<float> b (2, block); juce::MidiBuffer m;
    for (size_t i = 0; i < x.size(); i += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, x.size() - i);
        b.setSize (2, n, false, false, true);
        for (int c = 0; c < 2; ++c) std::memcpy (b.getWritePointer (c), x.data() + i, sizeof (float) * (size_t) n);
        p.processBlock (b, m);
        std::memcpy (y.data() + i, b.getReadPointer (0), sizeof (float) * (size_t) n);
    }
    return y;
}
// respuesta en frecuencia real del plugin (impulso -> FFT)
static std::vector<float> response (TopCapsulaProcessor& p, double sr)
{
    const int lat = p.getLatencySamples();
    Vec x ((size_t) (8192 + lat), 0.0f); x[0] = 1.0f;
    run (p, Vec (4096, 0.0f));                   // que entre la curva
    auto y = run (p, x);
    juce::dsp::FFT fft (13);
    std::vector<float> d (2 * 8192, 0.0f);
    for (int i = 0; i < 8192; ++i) d[(size_t) i] = y[(size_t) (i + lat)];
    fft.performFrequencyOnlyForwardTransform (d.data(), true);
    (void) sr;
    return std::vector<float> (d.begin(), d.begin() + 4097);
}
static float dbAt (const std::vector<float>& mag, double sr, float f)
{
    const float bin = f / (float) sr * 8192.0f; const int i = (int) bin; const float t = bin - (float) i;
    return juce::Decibels::gainToDecibels (mag[(size_t) i] * (1 - t) + mag[(size_t) i + 1] * t, -200.0f);
}
static float worstError (TopCapsulaProcessor& p, double sr, float fLo = 40.0f, float fHi = 16000.0f, float* where = nullptr)
{
    const auto mag = response (p, sr);
    const auto s = p.settings();
    float worst = 0.0f;
    for (int i = 0; i < 60; ++i)
    {
        const float f = fLo * std::pow (fHi / fLo, (float) i / 59.0f);
        const float e = std::abs (dbAt (mag, sr, f) - cap::totalDb (s, f));
        if (e > worst) { worst = e; if (where != nullptr) *where = f; }
    }
    return worst;
}
static Vec sine (float f, float db, double secs, double sr = 48000.0)
{
    Vec v ((size_t) (secs * sr));
    for (size_t i = 0; i < v.size(); ++i) v[i] = juce::Decibels::decibelsToGain (db) * std::sin (juce::MathConstants<double>::twoPi * f * (double) i / sr);
    return v;
}

static int snapshot (const char* path, int width)
{
    auto p = make ({ { "src", 3 }, { "mic", 3 }, { "amt", 120 }, { "prox", 25 }, { "cut", 2 }, { "sat", 100 } });
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    auto* e = dynamic_cast<TopCapsulaEditor*> (ed.get());
    auto x = sine (220, -10, 0.5);
    run (*p, x);
    for (int i = 0; i < 4; ++i) e->tickNow();
    const int w = width > 0 ? width : TopCapsulaEditor::W;
    ed->setSize (w, w * TopCapsulaEditor::H / TopCapsulaEditor::W);
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    const double t1 = juce::Time::getMillisecondCounterHiRes();
    ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    std::printf ("primer cuadro %.0f ms (con la placa), siguientes %.1f ms\n", t1 - t0, juce::Time::getMillisecondCounterHiRes() - t1);
    juce::File f (path); f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat png; png.writeImageToStream (img, os);
    return 0;
}

// pasa un WAV por el plugin: --render entrada.wav salida.wav microfono cantidad (tu microfono plano, sin nivelar)
static int renderFile (const char* in, const char* out, int mic, float amt)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File (in)));
    if (r == nullptr) return 2;
    const int n = (int) r->lengthInSamples;
    juce::AudioBuffer<float> b (2, n); r->read (&b, 0, n, 0, true, true);
    auto p = make ({ { "mic", (float) mic }, { "amt", amt }, { "auto", 0 } }, r->sampleRate);
    const int lat = p->getLatencySamples();
    Vec x ((size_t) (n + lat), 0.0f); std::memcpy (x.data(), b.getReadPointer (0), sizeof (float) * (size_t) n);
    auto y = run (*p, x);
    juce::AudioBuffer<float> o (1, n); std::memcpy (o.getWritePointer (0), y.data() + lat, sizeof (float) * (size_t) n);
    juce::File f (out); f.deleteFile();
    std::unique_ptr<juce::OutputStream> os (new juce::FileOutputStream (f));
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), r->sampleRate, 1, 32, {}, 0));
    if (w == nullptr) return 3;
    os.release();
    w->writeFromAudioSampleBuffer (o, 0, n);
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 5 && juce::String (argv[1]) == "--render") return renderFile (argv[2], argv[3], juce::String (argv[4]).getIntValue(), juce::String (argv[5]).getFloatValue());
    if (argc > 2 && juce::String (argv[1]) == "--snapshot") return snapshot (argv[2], argc > 3 ? juce::String (argv[3]).getIntValue() : 0);

    // 1. latencia
    {
        auto p = make ({});
        report ("Latencia reportada", p->getLatencySamples() == 256, juce::String (p->getLatencySamples()) + " muestras");
    }
    // 2. las curvas medidas estan en su lugar (MIN, NORM y MAX de cada microfono)
    {
        float worst = 0;
        for (int m = 0; m < cap::numProfiles; ++m)
            for (int pos = 0; pos < 3; ++pos)
                for (int i = 0; i < cap::meas::points; ++i)
                {
                    const float f = 20.0f * std::pow (1000.0f, (float) i / (float) (cap::meas::points - 1));
                    worst = std::max (worst, std::abs (cap::measuredDb (m, 100.0f * (float) pos, f) - cap::meas::table[m][pos][i]));
                }
        report ("Curvas medidas: MIN, NORM y MAX de los 8", worst < 0.02f, juce::String::formatted ("dif %.3f dB", worst));
    }
    // 3. cada microfono: la curva medida es la disenada
    {
        float worst = 0; juce::String peor;
        for (int m = 0; m < cap::numProfiles; ++m)
            for (float amt : { 0.0f, 100.0f, 200.0f })
            {
                auto p = make ({ { "mic", (float) m }, { "amt", amt } });
                float at = 0; const float e = worstError (*p, 48000.0, 50.0f, 16000.0f, &at);
                if (e > worst) { worst = e; peor = juce::String::fromUTF8 (cap::profileName (m)) + " " + juce::String (amt, 0) + "% en " + juce::String (juce::roundToInt (at)) + " Hz"; }
            }
        report ("8 microfonos (MIN, NORM y MAX): curva exacta 50 Hz-16 kHz", worst < 0.5f, juce::String::formatted ("peor %.2f dB (", worst) + peor + ")");
    }
    // 4. tu microfono: se quita su color (y el limite de lo que se sube)
    {
        float worst = 0;
        for (int s = 1; s < cap::numSources; ++s)
        {
            auto p = make ({ { "src", (float) s }, { "amt", 0 } });
            worst = std::max (worst, worstError (*p, 48000.0));
        }
        auto base = make ({ { "auto", 0 } }); const auto mb = response (*base, 48000.0);
        auto rel = [&] (const std::vector<float>& m, float f) { return (dbAt (m, 48000.0, f) - dbAt (mb, 48000.0, f)) - (dbAt (m, 48000.0, 1000.0f) - dbAt (mb, 48000.0, 1000.0f)); };
        auto p = make ({ { "src", 3 }, { "auto", 0 } });
        const float at9k = rel (response (*p, 48000.0), 9000.0f);
        auto q = make ({ { "src", 10 }, { "auto", 0 } });
        const float sm58Lo = rel (response (*q, 48000.0), 60.0f);
        report ("12 microfonos de origen: correccion exacta", worst < 0.35f, juce::String::formatted ("peor %.2f dB", worst));
        report ("AT2020: baja su brillo; SM58: sube graves sin pasarse", std::abs (at9k + 3.0f) < 0.3f && sm58Lo > 4.0f && sm58Lo < 6.3f,
                juce::String::formatted ("AT2020 9 kHz %+.1f dB, SM58 60 Hz %+.1f dB", at9k, sm58Lo));
    }
    // 5. proximidad y corte de graves (diferencia contra el mismo ajuste sin ellos)
    {
        auto base = make ({ { "auto", 0 } }); const auto m0 = response (*base, 48000.0);
        auto p = make ({ { "prox", 100 }, { "auto", 0 } }); const auto m = response (*p, 48000.0);
        const float px = (dbAt (m, 48000.0, 50.0f) - dbAt (m0, 48000.0, 50.0f)) - (dbAt (m, 48000.0, 2000.0f) - dbAt (m0, 48000.0, 2000.0f));
        auto q = make ({ { "cut", 2 }, { "auto", 0 } }); const auto mc = response (*q, 48000.0);
        const float c80 = dbAt (mc, 48000.0, 80.0f) - dbAt (m0, 48000.0, 80.0f), c40 = dbAt (mc, 48000.0, 40.0f) - dbAt (m0, 48000.0, 40.0f);
        report ("Proximidad 100 %: graves +5.5 dB a 50 Hz", std::abs (px - 5.52f) < 0.3f, juce::String::formatted ("%+.2f dB", px));
        report ("Corte 80 Hz: -3 dB en 80, -12 dB en 40", std::abs (c80 + 3.0f) < 0.4f && std::abs (c40 + 12.3f) < 0.8f, juce::String::formatted ("%.1f / %.1f dB", c80, c40));
    }
    // 6. nivelado: con cualquier microfono la zona de la voz queda cerca de 0 dB
    {
        float worst = 0;
        for (int m = 0; m < cap::numProfiles; ++m)
        {
            auto p = make ({ { "mic", (float) m }, { "amt", 200 }, { "src", 8 } });
            const auto mag = response (*p, 48000.0);
            double acc = 0; for (int i = 0; i < 48; ++i) acc += dbAt (mag, 48000.0, 150.0f * std::pow (40.0f, (float) i / 47.0f));
            worst = std::max (worst, (float) std::abs (acc / 48));
        }
        report ("Nivelar: zona de la voz en 0 dB", worst < 0.2f, juce::String::formatted ("peor %.2f dB", worst));
    }
    // 7. cambiar de microfono con sonido: sin clicks
    {
        auto p = make ({ { "mic", 0 } });
        auto x = sine (440, -6, 2.0);
        Vec y (x.size());
        juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer mm;
        float jump = 0, prev = 0;
        for (size_t i = 0; i < x.size(); i += 256)
        {
            if (i % 9600 == 0) { auto* q = p->apvts.getParameter ("mic"); q->setValueNotifyingHost (q->convertTo0to1 ((float) ((i / 9600) % 8))); }
            for (int c = 0; c < 2; ++c) std::memcpy (b.getWritePointer (c), x.data() + i, sizeof (float) * 256);
            p->processBlock (b, mm);
            for (int k = 0; k < 256; ++k) { const float v = b.getSample (0, k); if (i + (size_t) k > 1000) jump = std::max (jump, std::abs (v - prev)); prev = v; }
        }
        // salto maximo normal de un seno de 440 Hz a -6 dB: 0.5 * 2 pi 440 / 48000 = 0.029 (con margen por la ganancia)
        report ("Cambio de microfono sin clicks", jump < 0.06f, juce::String::formatted ("salto maximo %.3f", jump));
    }
    // 8. apagado: sale el original (alineado con la latencia)
    {
        auto p = make ({ { "mic", 7 }, { "amt", 200 }, { "power", 0 } });
        auto x = sine (1000, -12, 0.5);
        auto y = run (*p, x);
        float d = 0; for (size_t i = 1000; i < x.size(); ++i) d = std::max (d, std::abs (y[i] - x[i - 256]));
        report ("Apagado: sonido original", d < 1.0e-6f, "");
    }
    // 9. otras frecuencias de muestreo
    {
        float worst = 0;
        for (double sr : { 44100.0, 96000.0, 192000.0 })
        {
            auto p = make ({ { "mic", 5 }, { "amt", 150 }, { "src", 4 } }, sr);
            worst = std::max (worst, worstError (*p, sr, 60.0f, 15000.0f));
        }
        report ("44.1, 96 y 192 kHz: misma curva", worst < 0.5f, juce::String::formatted ("peor %.2f dB", worst));
    }
    // 10. estado y presets
    {
        auto p = make ({ { "src", 4 }, { "mic", 6 }, { "amt", 140 }, { "prox", 30 } });
        juce::MemoryBlock mb; p->getStateInformation (mb);
        auto q = make ({});
        q->setStateInformation (mb.getData(), (int) mb.getSize());
        const auto a = p->settings(), b = q->settings();
        report ("Guardar y abrir el proyecto", a == b, "");
        q->setCurrentProgram (2);
        report ("Presets: no cambian tu microfono", q->settings().src == 4 && q->settings().mic == 7, juce::String (q->getNumPrograms()) + " presets");
    }
    // 12. saturacion de cada microfono
    {
        auto thd = [] (int mic, float sat, float dbIn, float f0 = 1000.0f, float* h2 = nullptr, float* h3 = nullptr)
        {
            auto p = make ({ { "mic", (float) mic }, { "amt", 0 }, { "sat", sat }, { "auto", 0 } });
            auto y = run (*p, sine (f0, dbIn, 1.0));
            Vec s (y.begin() + 24000, y.begin() + 48000);
            auto amp = [&] (float f)
            {
                double c = 0, q = 0; double wsum = 0;
                for (size_t i = 0; i < s.size(); ++i)
                {
                    const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * (double) i / (double) (s.size() - 1));
                    c += s[i] * w * std::cos (juce::MathConstants<double>::twoPi * f * (double) i / 48000.0);
                    q += s[i] * w * std::sin (juce::MathConstants<double>::twoPi * f * (double) i / 48000.0); wsum += w;
                }
                return 2.0 * std::sqrt (c * c + q * q) / wsum;
            };
            const double a1 = amp (f0), a2 = amp (2 * f0), a3 = amp (3 * f0), a4 = amp (4 * f0), a5 = amp (5 * f0);
            if (h2) *h2 = (float) juce::Decibels::gainToDecibels (a2 / a1, -200.0);
            if (h3) *h3 = (float) juce::Decibels::gainToDecibels (a3 / a1, -200.0);
            return (float) juce::Decibels::gainToDecibels (std::sqrt (a2 * a2 + a3 * a3 + a4 * a4 + a5 * a5) / a1, -200.0);
        };
        juce::String txt; float tMin = 0, tMax = -300; int iMin = 0, iMax = 0; bool parOk = true;
        for (int m = 0; m < cap::numProfiles; ++m)
        {
            float h2 = 0, h3 = 0; const float t = thd (m, 100, -12, 1000.0f, &h2, &h3);
            txt += juce::String::fromUTF8 (cap::profileName (m)).substring (0, 4) + juce::String::formatted (" %.0f  ", t);
            if (t < tMin || m == 0) { tMin = t; iMin = m; }
            if (t > tMax) { tMax = t; iMax = m; }
            if (m == 0 || m == 2 || m == 3 || m == 5) parOk = parOk && h2 > h3;     // valvulas: mas pares que impares
        }
        report ("Saturacion por microfono a -12 dBFS (THD dB)", tMax < -30 && tMin > -95 && iMax == 3 && iMin == 6 && parOk, txt);
        const float loud = thd (3, 100, -12), soft = thd (3, 100, -30), dbl = thd (3, 200, -12);
        report ("Depende del nivel y de la perilla", soft < loud - 12 && dbl > loud + 5, juce::String::formatted ("-30 dBFS %.0f, -12 dBFS %.0f, al 200 %% %.0f dB", soft, loud, dbl));
        // volumen de senales chicas igual con y sin saturacion
        auto a = make ({ { "mic", 3 }, { "sat", 0 }, { "auto", 0 } }), b = make ({ { "mic", 3 }, { "sat", 200 }, { "auto", 0 } });
        auto ya = run (*a, sine (1000, -40, 0.5)), yb = run (*b, sine (1000, -40, 0.5));
        double ea = 0, eb = 0; for (size_t i = 12000; i < ya.size(); ++i) { ea += ya[i] * ya[i]; eb += yb[i] * yb[i]; }
        const double dl = 10.0 * std::log10 (eb / ea);
        report ("Saturacion no cambia el volumen bajito", std::abs (dl) < 0.05, juce::String::formatted ("%+.3f dB", dl));
        // mover la perilla con sonido: sin clicks
        {
            auto p = make ({ { "mic", 3 }, { "amt", 0 }, { "sat", 0 }, { "auto", 0 } });
            auto x = sine (220, -12, 1.0); p->prepareToPlay (48000, 256);
            juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer mb; Vec y;
            for (size_t pos = 0; pos + 256 <= x.size(); pos += 256)
            {
                if (pos == 256 * 60) { auto* q = p->apvts.getParameter ("sat"); q->setValueNotifyingHost (q->convertTo0to1 (200.0f)); }
                if (pos == 256 * 120) { auto* q = p->apvts.getParameter ("sat"); q->setValueNotifyingHost (q->convertTo0to1 (0.0f)); }
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) buf.setSample (c, i, x[pos + (size_t) i]);
                p->processBlock (buf, mb);
                for (int i = 0; i < 256; ++i) y.push_back (buf.getSample (0, i));
            }
            float jump = 0; size_t at = 0; for (size_t i = 4000; i + 1 < y.size(); ++i) { const float d = std::abs (y[i + 1] - y[i]); if (d > jump) { jump = d; at = i; } }
            float normal = 0; for (size_t i = 4000; i < 15000; ++i) normal = std::max (normal, std::abs (y[i + 1] - y[i]));
            report ("Mover la saturacion con sonido: sin clicks", jump < normal * 1.6f, juce::String::formatted ("salto maximo %.4f (sin mover %.4f)", jump, normal)); juce::ignoreUnused (at);
        }
        // aliasing: 9 kHz fuerte al 200 %: lo que cae en 3 y 12 kHz (no armonicos) queda muy abajo
        {
            auto p = make ({ { "mic", 3 }, { "amt", 0 }, { "sat", 200 }, { "auto", 0 } });
            auto y = run (*p, sine (9000, -6, 1.0));
            Vec s (y.begin() + 24000, y.begin() + 48000);
            auto amp = [&] (float f) { double c = 0, q = 0, ws = 0; for (size_t i = 0; i < s.size(); ++i) { const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * (double) i / (double) (s.size() - 1)); c += s[i] * w * std::cos (juce::MathConstants<double>::twoPi * f * (double) i / 48000.0); q += s[i] * w * std::sin (juce::MathConstants<double>::twoPi * f * (double) i / 48000.0); ws += w; } return 2.0 * std::sqrt (c * c + q * q) / ws; };
            const double a1 = amp (9000), al = std::max (amp (3000), amp (12000));
            const float rel = (float) juce::Decibels::gainToDecibels (al / a1, -200.0);
            report ("Saturacion sin aliasing fuerte (9 kHz al 200 %)", rel < -70, juce::String::formatted ("%.0f dB", rel));
        }
    }
    // 11. interfaz: se dibuja, cambia de tamano y lo recuerda
    {
        auto p = make ({});
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        auto* e = dynamic_cast<TopCapsulaEditor*> (ed.get());
        e->tickNow();
        ed->setSize (TopCapsulaEditor::W, TopCapsulaEditor::H);
        ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        ed->setSize (TopCapsulaEditor::W * 2, TopCapsulaEditor::H * 2); const float big = ed->getChildComponent (0)->getTransform().mat00;
        ed->setSize (TopCapsulaEditor::W * 2 / 5, TopCapsulaEditor::H * 2 / 5); const float small = ed->getChildComponent (0)->getTransform().mat00;
        ed->setSize (TopCapsulaEditor::W * 3 / 2, TopCapsulaEditor::H * 3 / 2);
        std::unique_ptr<juce::AudioProcessorEditor> ed2 (p->createEditor());
        report ("Ventana de cualquier tamano (se escala y lo recuerda)", ed->isResizable() && std::abs (big - 2.0f) < 0.01f && std::abs (small - 0.4f) < 0.01f && ed2->getWidth() == TopCapsulaEditor::W * 3 / 2,
                juce::String::formatted ("x%.2f, x%.2f, reabre a %d px", big, small, ed2->getWidth()));
    }
    std::printf ("\n%s\n", fails == 0 ? "Todas las pruebas pasaron." : "Hay pruebas que fallan.");
    return fails == 0 ? 0 : 1;
}
