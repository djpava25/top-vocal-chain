// Pruebas de Top Capsula: la curva que suena es la que se diseno (cada microfono, tu microfono, proximidad,
// corte), cantidad 0 transparente, latencia, nivelado, cambio sin clicks, encendido, frecuencias de muestreo,
// estado, presets e interfaz. Modo --snapshot <png> [ancho].
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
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
static float worstError (TopCapsulaProcessor& p, double sr, float fLo = 40.0f, float fHi = 16000.0f)
{
    const auto mag = response (p, sr);
    const auto s = p.settings();
    float worst = 0.0f;
    for (int i = 0; i < 60; ++i)
    {
        const float f = fLo * std::pow (fHi / fLo, (float) i / 59.0f);
        worst = std::max (worst, std::abs (dbAt (mag, sr, f) - cap::totalDb (s, f)));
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
    auto p = make ({ { "src", 3 }, { "mic", 3 }, { "amt", 120 }, { "prox", 25 }, { "cut", 2 } });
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

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot") return snapshot (argv[2], argc > 3 ? juce::String (argv[3]).getIntValue() : 0);

    // 1. latencia
    {
        auto p = make ({});
        report ("Latencia reportada", p->getLatencySamples() == 256, juce::String (p->getLatencySamples()) + " muestras");
    }
    // 2. Cantidad 0, sin correccion: sale igual que entra (retrasado)
    {
        auto p = make ({ { "amt", 0 } });
        auto x = sine (997, -12, 1.0);
        auto y = run (*p, x);
        float d = 0; for (size_t i = 24000; i < x.size(); ++i) d = std::max (d, std::abs (y[i] - x[i - 256]));
        report ("Cantidad 0: transparente", d < 1.0e-4f, juce::String::formatted ("dif %.1f dB", juce::Decibels::gainToDecibels (d, -200.0f)));
    }
    // 3. cada microfono: la curva medida es la disenada
    {
        float worst = 0; juce::String peor;
        for (int m = 0; m < cap::numProfiles; ++m)
            for (float amt : { 100.0f, 200.0f })
            {
                auto p = make ({ { "mic", (float) m }, { "amt", amt } });
                const float e = worstError (*p, 48000.0);
                if (e > worst) { worst = e; peor = juce::String::fromUTF8 (cap::profileName (m)) + " " + juce::String (amt, 0) + "%"; }
            }
        report ("8 microfonos (100 y 200 %): curva exacta 40 Hz-16 kHz", worst < 0.35f, juce::String::formatted ("peor %.2f dB (", worst) + peor + ")");
    }
    // 4. tu microfono: se quita su color (y el limite de lo que se sube)
    {
        float worst = 0;
        for (int s = 1; s < cap::numSources; ++s)
        {
            auto p = make ({ { "src", (float) s }, { "amt", 0 } });
            worst = std::max (worst, worstError (*p, 48000.0));
        }
        auto p = make ({ { "src", 3 }, { "amt", 0 }, { "auto", 0 } });
        const auto mag = response (*p, 48000.0);
        const float at9k = dbAt (mag, 48000.0, 9000.0f) - dbAt (mag, 48000.0, 1000.0f);
        auto q = make ({ { "src", 10 }, { "amt", 0 }, { "auto", 0 } });
        const auto mq = response (*q, 48000.0);
        const float sm58Lo = dbAt (mq, 48000.0, 60.0f) - dbAt (mq, 48000.0, 1000.0f);
        report ("12 microfonos de origen: correccion exacta", worst < 0.35f, juce::String::formatted ("peor %.2f dB", worst));
        report ("AT2020: baja su brillo; SM58: sube graves sin pasarse", std::abs (at9k + 3.0f) < 0.3f && sm58Lo > 4.0f && sm58Lo < 6.3f,
                juce::String::formatted ("AT2020 9 kHz %+.1f dB, SM58 60 Hz %+.1f dB", at9k, sm58Lo));
    }
    // 5. proximidad y corte de graves
    {
        auto p = make ({ { "amt", 0 }, { "prox", 100 }, { "auto", 0 } });
        const auto m = response (*p, 48000.0);
        const float px = dbAt (m, 48000.0, 50.0f) - dbAt (m, 48000.0, 2000.0f);
        auto q = make ({ { "amt", 0 }, { "cut", 2 }, { "auto", 0 } });
        const auto mc = response (*q, 48000.0);
        const float c80 = dbAt (mc, 48000.0, 80.0f), c40 = dbAt (mc, 48000.0, 40.0f);
        report ("Proximidad 100 %: graves +5.5 dB a 50 Hz", std::abs (px - 5.57f) < 0.3f, juce::String::formatted ("%+.2f dB", px));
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
