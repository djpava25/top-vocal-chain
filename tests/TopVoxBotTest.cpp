// Pruebas de Top Vox Bot (proyecto del usuario corregido): que no se rompa, que los arreglos funcionen
// (volumen de las saturaciones, tiempo real de la reverb, chorus sin chasquidos, phaser de verdad, presets que se
// limpian, APAGADO limpio), robustez, estado y ventana.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-64s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 48000.0, TWO_PI = 6.283185307179586;
static const int BS = 512;
static void setP (TopVoxBotProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }

struct Run
{
    TopVoxBotProcessor& p; std::vector<float> L, R;
    explicit Run (TopVoxBotProcessor& pp, double sr = SR) : p (pp) { p.setPlayConfigDetails (2, 2, sr, BS); p.prepareToPlay (sr, BS); }
    template <typename G> void go (double secs, G gen)
    {
        juce::AudioBuffer<float> b (2, BS);
        const int nb = (int) (secs * SR / BS);
        for (int k = 0; k < nb; ++k)
        {
            const size_t i0 = L.size();
            for (int i = 0; i < BS; ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, gen ((int) i0 + i, c));
            juce::MidiBuffer m; p.processBlock (b, m);
            for (int i = 0; i < BS; ++i) { L.push_back (b.getSample (0, i)); R.push_back (b.getSample (1, i)); }
        }
    }
};
static double comp (const std::vector<float>& x, double hz, double t0, double t1)
{
    double re = 0, im = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i) { const double w = 0.5 - 0.5 * std::cos (TWO_PI * (i - a) / (b - a)); re += x[(size_t) i] * w * std::cos (TWO_PI * hz * i / SR); im += x[(size_t) i] * w * std::sin (TWO_PI * hz * i / SR); }
    return std::sqrt (re * re + im * im) / (b - a) * 4;
}
static double dbv (double v) { return 20 * std::log10 (v + 1e-15); }
// todos los modulos apagados menos el que se prueba
static void only (TopVoxBotProcessor& p, const char* on)
{
    for (const char* id : { "dynOn", "toneOn", "spaceOn", "sfxOn" }) setP (p, id, juce::String (id) == on ? 1.0f : 0.0f);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopVoxBotProcessor p; p.setCurrentProgram (0);
        { Run r (p); r.go (1.0, [] (int i, int) { return 0.3f * (float) std::sin (TWO_PI * 220.0 * i / SR); }); }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }
    // ---------------------------------------------------------------- 1. todo apagado = sin cambios
    {
        TopVoxBotProcessor p; only (p, "none"); Run r (p);
        r.go (0.5, [] (int i, int) { return 0.3f * (float) std::sin (TWO_PI * 440.0 * i / SR); });
        double mx = 0; for (size_t i = 0; i < r.L.size(); ++i) mx = std::max (mx, (double) std::abs (r.L[i] - 0.3f * (float) std::sin (TWO_PI * 440.0 * i / SR)));
        report ("Modulos apagados: la senal pasa igual", mx < 1e-5, juce::String (mx, 7));
    }
    // ---------------------------------------------------------------- 2. saturaciones sin salto de volumen a nivel bajo
    {
        auto gainOf = [] (std::function<void (TopVoxBotProcessor&)> s)
        {
            TopVoxBotProcessor p; s (p); Run r (p);
            r.go (0.6, [] (int i, int) { return 0.01f * (float) std::sin (TWO_PI * 1000.0 * i / SR); });
            return dbv (comp (r.L, 1000, 0.3, 0.58) / 0.01);
        };
        juce::String info; bool ok = true;
        for (int m : { 3, 6, 8, 9, 10 })
        {
            const double g = gainOf ([m] (TopVoxBotProcessor& p) { only (p, "sfxOn"); setP (p, "sfxMode", (float) m); setP (p, "sfxAmount", 100); setP (p, "enhancer", 0); });
            if (std::abs (g) > (m == 3 ? 4.5 : 1.0)) ok = false;
            info << juce::String (g, 1) << " ";
        }
        report ("Efectos de saturacion: volumen parejo a nivel bajo (dB)", ok, info);
        const double t0 = gainOf ([] (TopVoxBotProcessor& p) { only (p, "toneOn"); setP (p, "toneMode", 0); setP (p, "midTone", 0); setP (p, "highTone", 0); setP (p, "airPlus", 0); setP (p, "hpf", 20); });
        const double t6 = gainOf ([] (TopVoxBotProcessor& p) { only (p, "toneOn"); setP (p, "toneMode", 6); setP (p, "midTone", 0); setP (p, "highTone", 0); setP (p, "airPlus", 0); setP (p, "hpf", 20); });
        report ("Modo de tono Valvula vintage no sube el volumen", std::abs (t6 - t0) < 1.5, juce::String (t6 - t0, 2) + " dB");
        const double c0 = gainOf ([] (TopVoxBotProcessor& p) { only (p, "dynOn"); setP (p, "gate", 0); setP (p, "deEss", 0); setP (p, "compColor", 0); });
        const double c2 = gainOf ([] (TopVoxBotProcessor& p) { only (p, "dynOn"); setP (p, "gate", 0); setP (p, "deEss", 0); setP (p, "compColor", 200); });
        report ("COLOR al maximo no sube el volumen", std::abs (c2 - c0) < 0.5, juce::String (c2 - c0, 2) + " dB");
    }
    // ---------------------------------------------------------------- 3. reverb: tiempo real y nivel razonable
    {
        auto rt60 = [] (float secs)
        {
            TopVoxBotProcessor p; only (p, "spaceOn"); setP (p, "delay", 0); setP (p, "revDuck", 0); setP (p, "reverb", 100); setP (p, "spaceMode", 2); setP (p, "revTime", secs); Run r (p);
            r.go (0.3, [] (int i, int) { juce::Random rnd (i); return i < (int) (0.2 * SR) ? 0.3f * (rnd.nextFloat() - 0.5f) : 0.0f; });
            r.go (secs * 1.6 + 0.5, [] (int, int) { return 0.0f; });
            // energia en ventanas de 20 ms: tiempo entre -5 y -25 dB, por 3
            std::vector<double> e; const int w = (int) (0.02 * SR);
            for (size_t i = (size_t) (0.2 * SR); i + (size_t) w < r.L.size(); i += (size_t) w) { double s = 0; for (int k = 0; k < w; ++k) s += r.L[i + (size_t) k] * r.L[i + (size_t) k]; e.push_back (10 * std::log10 (s / w + 1e-20)); }
            const double top = *std::max_element (e.begin(), e.end());
            double t5 = -1, t25 = -1;
            for (size_t k = 0; k < e.size(); ++k) { if (t5 < 0 && e[k] < top - 5) t5 = (double) k * 0.02; if (t25 < 0 && e[k] < top - 25) { t25 = (double) k * 0.02; break; } }
            return (t25 - t5) * 3.0;
        };
        const double a = rt60 (1.0f), b = rt60 (3.0f);
        report ("TIEMPO de reverb en segundos reales (1 s y 3 s)", a > 0.6 && a < 1.5 && b > 2.0 && b < 4.2, juce::String (a, 2) + " / " + juce::String (b, 2) + " s");
        TopVoxBotProcessor p; only (p, "spaceOn"); setP (p, "delay", 0); setP (p, "revDuck", 0); setP (p, "reverb", 100); setP (p, "revTime", 3.0f); Run r (p);
        r.go (2.0, [] (int i, int) { return 0.25f * (float) std::sin (TWO_PI * 300.0 * i / SR); });
        float pk = 0; for (float v : r.L) pk = std::max (pk, std::abs (v));
        report ("Reverb al 100%: no se dispara (pico)", pk < 0.9f, juce::String (pk, 2));
    }
    // ---------------------------------------------------------------- 4. chorus sin chasquidos y phaser
    {
        auto hfNoise = [] (int mode)
        {
            TopVoxBotProcessor p; only (p, "sfxOn"); setP (p, "sfxMode", (float) mode); setP (p, "sfxAmount", 100); setP (p, "enhancer", 0); Run r (p);
            r.go (1.5, [] (int i, int) { return 0.3f * (float) std::sin (TWO_PI * 200.0 * i / SR); });
            // energia por encima de 6 kHz (un seno de 200 Hz modulado bien no deberia tener nada ahi)
            // 4 pasa altos de 1er orden en cascada (24 dB/oct) para que el seno de 200 Hz no se cuele en la medicion
            double e = 0, t = 0; double y1[4] = { 0, 0, 0, 0 }, x1[4] = { 0, 0, 0, 0 };
            const double a = std::exp (-TWO_PI * 6000.0 / SR);
            for (size_t i = 0; i < r.L.size(); ++i)
            {
                double x = r.L[i];
                for (int k = 0; k < 4; ++k) { const double y = a * (y1[k] + x - x1[k]); x1[k] = x; y1[k] = y; x = y; }
                if (i >= 24000) { e += x * x; t += r.L[i] * r.L[i]; }
            }
            return 10 * std::log10 (e / t);
        };
        const double ch = hfNoise (1), mm = hfNoise (7);
        report ("Chorus y modulacion extrema sin chasquidos (agudos < -60 dB)", ch < -60 && mm < -60, juce::String (ch, 1) + " / " + juce::String (mm, 1) + " dB");
        TopVoxBotProcessor p; only (p, "sfxOn"); setP (p, "sfxMode", 2); setP (p, "sfxAmount", 100); setP (p, "enhancer", 0); Run r (p);
        r.go (2.5, [] (int i, int) { juce::Random rnd (i * 7 + 1); return 0.2f * (rnd.nextFloat() - 0.5f); });
        double lo = 1e9, hi = -1e9;
        for (int k = 0; k < 10; ++k) { const double v = dbv (comp (r.L, 900, 0.3 + 0.2 * k, 0.5 + 0.2 * k)); lo = std::min (lo, v); hi = std::max (hi, v); }
        report ("Phaser: la muesca barre (900 Hz sube y baja con el tiempo)", hi - lo > 6.0, juce::String (hi - lo, 1) + " dB");
    }
    // ---------------------------------------------------------------- 5. presets, apagado, robustez, estado, ventana
    {
        TopVoxBotProcessor p; p.setCurrentProgram (4); p.setCurrentProgram (0);
        report ("Cambiar de preset limpia lo anterior (LPF del telefono)", p.apvts.getRawParameterValue ("lpf")->load() > 19000.0f, juce::String (p.apvts.getRawParameterValue ("lpf")->load(), 0) + " Hz");
    }
    {
        TopVoxBotProcessor p; setP (p, "inputGain", 12); setP (p, "bypass", 1); Run r (p);
        r.go (0.5, [] (int i, int) { return 0.3f * (float) std::sin (TWO_PI * 440.0 * i / SR); });
        double mx = 0; for (size_t i = 0; i < r.L.size(); ++i) mx = std::max (mx, (double) std::abs (r.L[i] - 0.3f * (float) std::sin (TWO_PI * 440.0 * i / SR)));
        report ("APAGADO: senal original exacta (sin la ENTRADA)", mx < 1e-6, juce::String (mx, 7));
        report ("APAGADO es el bypass del programa", p.getBypassParameter() == p.apvts.getParameter ("bypass"), "");
    }
    {
        bool finite = true; juce::Random rnd (21);
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            TopVoxBotProcessor p; p.setPlayConfigDetails (2, 2, sr, 512); p.prepareToPlay (sr, 512);
            for (int blk = 0; blk < 200; ++blk)
            {
                if (blk % 7 == 0) for (auto* prm : p.getParameters()) prm->setValueNotifyingHost (rnd.nextFloat());
                if (blk % 11 == 0) for (auto* prm : p.getParameters()) prm->setValueNotifyingHost (rnd.nextBool() ? 0.0f : 1.0f);
                const int n = blk % 50 == 0 ? 4096 : 1 + rnd.nextInt (700);
                juce::AudioBuffer<float> b (2, n);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, (rnd.nextFloat() - 0.5f) * (blk % 13 == 0 ? 6.0f : 1.0f));
                juce::MidiBuffer m; p.processBlock (b, m);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i)
                    if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 4.5f) { if (finite) std::printf ("   (sr %.0f bloque %d: %g)\n", sr, blk, (double) b.getSample (c, i)); finite = false; }
            }
        }
        report ("Ruido, parametros al azar y extremos, frecuencias y bloques", finite, "");
        {
            bool stable = true; juce::String worst;
            juce::Random r2 (5);
            for (int trial = 0; trial < 30; ++trial)
            {
                TopVoxBotProcessor p; p.setPlayConfigDetails (2, 2, SR, 512); p.prepareToPlay (SR, 512);
                for (auto* prm : p.getParameters()) prm->setValueNotifyingHost (r2.nextFloat());
                setP (p, "bypass", 0); setP (p, "spaceMode", 2); setP (p, "revTime", 2.0f);
                juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
                for (int blk = 0; blk < 40; ++blk) { for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, 0.5f * (r2.nextFloat() - 0.5f)); p.processBlock (b, m); }
                float lastPk = 0;
                for (int blk = 0; blk < 600; ++blk) { b.clear(); p.processBlock (b, m); if (blk >= 560) for (int i = 0; i < 512; ++i) lastPk = std::max (lastPk, std::abs (b.getSample (0, i))); }
                if (! (lastPk < 0.05f)) { stable = false; worst << trial << ":" << juce::String (lastPk, 3) << " "; }
            }
            report ("Con ajustes al azar y despues silencio, se apaga solo (estable)", stable, worst);
        }
        bool presOk = true; juce::String bad;
        TopVoxBotProcessor pp;
        for (int i = 0; i < pp.getNumPrograms(); ++i)
        {
            TopVoxBotProcessor p; p.setCurrentProgram (i); Run r (p);
            r.go (1.5, [] (int k, int) { return 0.25f * (float) std::sin (TWO_PI * 220.0 * k / SR) * (float) (0.5 + 0.5 * std::sin (TWO_PI * 2.0 * k / SR)); });
            float pk = 0; for (float v : r.L) pk = std::max (pk, std::abs (v));
            if (! std::isfinite (pk) || pk > 1.5f || pk < 0.03f) { presOk = false; bad << p.getProgramName (i) << " (" << juce::String (pk, 2) << ") "; }
        }
        report (("Los " + juce::String (pp.getNumPrograms()) + " presets suenan con nivel sano").toRawUTF8(), presOk, bad);
        TopVoxBotProcessor a; setP (a, "dynMode", 4); setP (a, "comp", 61); setP (a, "spaceMode", 9); setP (a, "revTime", 3.3f); setP (a, "sfxMode", 7); setP (a, "lpf", 9000); a.setCurrentProgram (2); setP (a, "delay", 44);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        TopVoxBotProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = b.getCurrentProgram() == 2; for (int i = 0; i < a.getParameters().size(); ++i) if (std::abs (a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()) > 1e-4f) same = false;
        report ("Guardar y abrir el proyecto deja todo igual (con el preset)", same, "");
        { TopVoxBotProcessor p; Run r (p); std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); report ("La ventana se abre", ed != nullptr, ""); }
    }
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODO OK" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
