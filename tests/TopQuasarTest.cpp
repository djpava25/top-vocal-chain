// Prueba del plugin Top Quasar (procesador, presets, estado y ventana).
//   TopQuasarTest                  -> pruebas
//   TopQuasarTest --foto a.png     -> captura de la ventana
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "QuasarEditor.h"
#include <cstdio>

namespace
{
constexpr double SR = 48000.0;
int fails = 0;
void check (bool ok, const juce::String& what)
{
    std::printf ("%s  %s\n", ok ? "OK   " : "FALLA", what.toRawUTF8());
    std::fflush (stdout);
    if (! ok) ++fails;
}

// "voz" con melodia: cambia de nota cada 0.45 s, un poco desafinada y con vibrato
struct Singer
{
    double phase = 0.0;
    juce::int64 pos = 0;
    void fill (juce::AudioBuffer<float>& b)
    {
        static const int notes[] { 57, 60, 62, 64, 62, 60, 59, 57 };
        for (int i = 0; i < b.getNumSamples(); ++i, ++pos)
        {
            const double t = (double) pos / SR;
            const int k = (int) (t / 0.45) % 8;
            const double cents = -32.0 + 22.0 * std::sin (6.2831853 * 5.2 * t) + 18.0 * std::sin (6.2831853 * 0.7 * t);
            const double hz = 440.0 * std::pow (2.0, (notes[k] - 69 + cents / 100.0) / 12.0);
            phase += hz / SR; phase -= std::floor (phase);
            double v = 0.0;
            for (int h = 1; h <= 18; ++h)
            {
                const double f = h * hz;
                const double form = 1.0 + 3.0 * std::exp (-std::pow ((f - 700.0) / 180.0, 2)) + 2.0 * std::exp (-std::pow ((f - 2600.0) / 500.0, 2));
                v += std::sin (6.2831853 * h * phase) * form / h;
            }
            const double local = std::fmod (t, 0.45);
            const double env = juce::jmin (1.0, local / 0.03) * juce::jmin (1.0, (0.45 - local) / 0.05 + 0.15);
            const float s = (float) (0.13 * v * env);
            for (int c = 0; c < b.getNumChannels(); ++c) b.setSample (c, i, s);
        }
    }
};

bool finite (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 4.0f) return false;
    return true;
}

bool run (qz::Processor& p, Singer& s, int blocks, float* rmsOut = nullptr)
{
    juce::AudioBuffer<float> b (2, 512);
    juce::MidiBuffer midi;
    double sum = 0.0;
    bool ok = true;
    for (int i = 0; i < blocks; ++i)
    {
        s.fill (b);
        p.processBlock (b, midi);
        ok = ok && finite (b);
        sum += b.getRMSLevel (0, 0, 512);
    }
    if (rmsOut != nullptr) *rmsOut = (float) (sum / blocks);
    return ok;
}

int tests()
{
    {
        qz::Processor p;
        p.prepareToPlay (SR, 512);
        Singer s;
        float rms = 0.0f;
        const bool first = run (p, s, 200, &rms);
        check (first && rms > 0.02f, "valores de fabrica: suena y sin valores rotos (rms " + juce::String (rms, 3) + ")");
        check (p.getLatencySamples() == p.chain.latency (false), "latencia avisada al DAW: " + juce::String (p.getLatencySamples()) + " muestras");

        for (int i = 0; i < (int) p.presets().size(); ++i)
        {
            p.applyPreset (i);
            float r = 0.0f;
            bool ok = run (p, s, 90, &r);
            check (ok && r > 0.005f, "preset " + juce::String::fromUTF8 (p.presets()[(size_t) i].name) + " (rms " + juce::String (r, 3) + ")");
        }
        for (int i = 0; i < (int) qz::fxCombos().size(); ++i)
        {
            p.applyFxCombo (i);
            float r = 0.0f;
            const bool ok = run (p, s, 60, &r);
            check (ok && r > 0.001f, "efectos " + juce::String::fromUTF8 (qz::fxCombos()[(size_t) i].name) + " (rms " + juce::String (r, 3) + ")");
        }
        p.setValue ("direct", 1.0f);
        check (run (p, s, 100), "modo directo: sin valores rotos");
        p.setValue ("direct", 0.0f);

        // bloques raros y mono
        juce::AudioBuffer<float> odd (2, 4096), tiny (2, 1);
        juce::MidiBuffer midi;
        s.fill (odd); p.processBlock (odd, midi);
        s.fill (tiny); p.processBlock (tiny, midi);
        check (finite (odd) && finite (tiny), "bloques de 4096 y de 1 muestra");

        // guardar y abrir proyecto
        p.applyPreset (1);
        p.setValue ("har_on", 1.0f); p.setValue ("eq4_g", 4.5f); p.setValue ("fx2_type", 5.0f);
        juce::MemoryBlock state;
        p.getStateInformation (state);
        qz::Processor q;
        q.setStateInformation (state.getData(), (int) state.getSize());
        bool same = true;
        for (const char* id : { "har_on", "eq4_g", "fx2_type", "tune_speed", "comp_amt", "rev_amt" })
            same = same && std::abs (p.value (id) - q.value (id)) < 0.01f;
        check (same && q.presetName == p.presetName, "guardar y abrir el proyecto conserva los ajustes");

        // preset propio en un archivo
        auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("quasar-prueba.tqp");
        const bool saved = p.saveUserPreset (file);
        qz::Processor u;
        check (saved && u.loadUserPreset (file) && std::abs (u.value ("eq4_g") - 4.5f) < 0.01f, "preset propio: guardar y abrir");
        file.deleteFile();

        // A / B
        p.setValue ("comp_amt", 20.0f); p.switchSlot (1); p.setValue ("comp_amt", 90.0f); p.switchSlot (0);
        check (std::abs (p.value ("comp_amt") - 20.0f) < 0.2f, "comparar A y B");
    }
    // ventana: abrir, recorrer las 8 etapas, cambiar de tamano y cerrar varias veces
    {
        qz::Processor p;
        p.prepareToPlay (SR, 512);
        Singer s;
        for (int round = 0; round < 3; ++round)
        {
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            auto* e = dynamic_cast<qz::Editor*> (ed.get());
            bool ok = e != nullptr;
            for (int k = 0; k < 8 && ok; ++k)
            {
                e->selectStage (k);
                run (p, s, 4);
                e->refresh();
                const auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 0.5f);
                ok = img.isValid();
            }
            if (ok) { e->setSize (900, 570); e->refresh(); }
            check (ok, "ventana: las 8 etapas se dibujan (vuelta " + juce::String (round + 1) + ")");
        }
    }
    std::printf (fails == 0 ? "\nTODO BIEN\n" : "\n%d FALLAS\n", fails);
    return fails == 0 ? 0 : 1;
}

int photo (const juce::String& path)
{
    qz::Processor p;
    p.prepareToPlay (SR, 512);
    p.applyPreset (1);
    p.setValue ("har_on", 1.0f); p.setValue ("eq2_g", -3.0f); p.setValue ("eq4_g", 3.5f);
    Singer s;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto* e = dynamic_cast<qz::Editor*> (ed.get());
    if (e == nullptr) return 1;
    e->setSize (qz::uiW, qz::uiH);
    for (int i = 0; i < 200; ++i) { run (p, s, 3); e->refresh(); }

    // la vista principal grande y debajo las otras siete etapas a media medida
    const int hw = qz::uiW / 2, hh = qz::uiH / 2;
    juce::Image sheet (juce::Image::RGB, qz::uiW, qz::uiH + hh * 4 + 40, true, juce::SoftwareImageType());
    {
        juce::Graphics g (sheet);
        g.fillAll (juce::Colours::black);
        e->selectStage (0); e->refresh();
        g.drawImageAt (e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f), 0, 0);
        p.setValue ("fx1_type", 1.0f); p.setValue ("fx2_type", 5.0f); p.setValue ("dly_amt", 25.0f); p.setValue ("rev_amt", 30.0f);
        for (int k = 1; k < 8; ++k)
        {
            e->selectStage (k);
            for (int i = 0; i < 60; ++i) { run (p, s, 3); e->refresh(); }
            const auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 0.5f);
            g.drawImageAt (img, ((k - 1) % 2) * hw, qz::uiH + 8 + ((k - 1) / 2) * (hh + 8));
        }
    }
    juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (path));
    out.deleteFile();
    juce::FileOutputStream os (out);
    juce::PNGImageFormat png;
    return os.openedOk() && png.writeImageToStream (sheet, os) ? 0 : 1;
}
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--foto") return photo (argv[2]);
    return tests();
}
