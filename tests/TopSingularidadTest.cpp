// Pruebas de Top Singularidad (procesador de bus de mezcla y master de AnalogHM)
#include "TopSingularidadProcessor.h"
#include "TopSingularidadEditor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <cstdio>
#include <functional>
#include <random>

namespace
{
constexpr double SR = 48000.0, TWO_PI = 6.283185307179586;
int fails = 0;
void report (const juce::String& name, bool ok, const juce::String& info)
{
    std::printf ("%-72s %s  %s\n", name.toRawUTF8(), info.toRawUTF8(), ok ? "OK" : "FALLO");
    if (! ok) ++fails;
}
using Vec = std::vector<float>;
using Gen = std::function<float (int, int)>;
void setP (TopSingularidadProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
using Cfg = std::function<void (TopSingularidadProcessor&)>;
Cfg cfg (std::vector<std::pair<const char*, float>> v) { return [v] (TopSingularidadProcessor& p) { for (auto& kv : v) setP (p, kv.first, kv.second); }; }
struct Out { Vec L, R; };
Out run (const Cfg& c, double sec, const Gen& gen, double sr = SR, int chans = 2, const Gen* sc = nullptr)
{
    TopSingularidadProcessor p; c (p);
    if (sc != nullptr)
    {
        juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add (juce::AudioChannelSet::stereo()); l.inputBuses.add (juce::AudioChannelSet::stereo()); l.outputBuses.add (juce::AudioChannelSet::stereo());
        p.setBusesLayout (l); p.setRateAndBufferSizeDetails (sr, 256);
    }
    else p.setPlayConfigDetails (chans, chans, sr, 256);
    p.prepareToPlay (sr, 256);
    const int n = (int) (sec * sr), tot = chans + (sc ? 2 : 0);
    juce::AudioBuffer<float> b (tot, 256); juce::MidiBuffer mb; Out o;
    for (int pos = 0; pos < n; pos += 256)
    {
        const int m = std::min (256, n - pos);
        b.setSize (tot, m, false, false, true);
        for (int ch = 0; ch < chans; ++ch) for (int i = 0; i < m; ++i) b.setSample (ch, i, gen (pos + i, ch));
        if (sc) for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < m; ++i) b.setSample (chans + ch, i, (*sc) (pos + i, ch));
        p.processBlock (b, mb);
        for (int i = 0; i < m; ++i) { o.L.push_back (b.getSample (0, i)); o.R.push_back (b.getSample (chans > 1 ? 1 : 0, i)); }
    }
    return o;
}
float dbAmp (double d) { return (float) std::pow (10.0, d / 20.0); }
Gen sine (double hz, double db) { const float a = dbAmp (db); return [=] (int i, int) { return a * (float) std::sin (TWO_PI * hz * i / SR); }; }
double level (const Vec& x, double hz, double t0, double t1, double sr = SR)
{
    const int a = (int) (t0 * sr), b = (int) (t1 * sr); double c = 0, s = 0, w = 0;
    for (int i = a; i < b; ++i) { const double h = 0.5 - 0.5 * std::cos (TWO_PI * (i - a) / (b - a - 1)); c += x[(size_t) i] * h * std::cos (TWO_PI * hz * i / sr); s += x[(size_t) i] * h * std::sin (TWO_PI * hz * i / sr); w += h; }
    return 20 * std::log10 (2 * std::sqrt (c * c + s * s) / w + 1e-12);
}
double rmsDb (const Vec& x, double t0, double t1) { double s = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR); for (int i = a; i < b; ++i) s += (double) x[(size_t) i] * x[(size_t) i]; return 10 * std::log10 (s / (b - a) + 1e-24); }
double thd (const Vec& x, double f0, double t0, double t1) { const double a1 = level (x, f0, t0, t1); double h = 0; for (int k = 2; k <= 6; ++k) h += std::pow (10.0, (level (x, f0 * k, t0, t1) - a1) / 10.0); return 100.0 * std::sqrt (h); }
Gen pinkish (double db, int seed)
{
    auto st = std::make_shared<std::array<double, 4>>(); auto rng = std::make_shared<std::mt19937> (seed);
    const float g = dbAmp (db);
    return [=] (int, int ch) mutable
    {
        if (ch != 0) return (float) ((*st)[3]);
        std::normal_distribution<double> nd; const double w = nd (*rng);
        (*st)[0] = 0.997 * (*st)[0] + 0.029591 * w; (*st)[1] = 0.985 * (*st)[1] + 0.032534 * w; (*st)[2] = 0.950 * (*st)[2] + 0.048056 * w;
        (*st)[3] = g * 3.0 * ((*st)[0] + (*st)[1] + (*st)[2] + 0.05 * w);
        return (float) (*st)[3];
    };
}
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopSingularidadProcessor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 1);
        p.setPlayConfigDetails (2, 2, SR, 256); p.prepareToPlay (SR, 256);
        juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer mb; auto gen = pinkish (-14, 3); int t = 0;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        const int w = argc > 4 ? juce::String (argv[4]).getIntValue() : TopSingularidadEditor::W;
        ed->setSize (w, w * TopSingularidadEditor::H / TopSingularidadEditor::W);
        auto* e = dynamic_cast<TopSingularidadEditor*> (ed.get());
        for (int k = 0; k < 120; ++k)
        {
            for (int i = 0; i < 256; ++i) { const float v = gen (t++, 0); b.setSample (0, i, v); b.setSample (1, i, gen (t, 1) * 0.9f); }
            p.processBlock (b, mb);
            if (k % 4 == 0) e->tickNow();
        }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (argv[2]); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", argv[2]); return 0;
    }
    int lat = 0;
    { TopSingularidadProcessor p; p.setPlayConfigDetails (2, 2, SR, 256); p.prepareToPlay (SR, 256); lat = p.getLatencySamples(); }
    // 1. MASA 0 y sin limitador: plano y con la latencia que se informa al DAW
    {
        double worst = 0;
        for (double hz : { 30.0, 100.0, 400.0, 1000.0, 3000.0, 8000.0, 15000.0 })
        {
            auto o = run (cfg ({ { "masa", 0 }, { "lim", 0 } }), 0.8, sine (hz, -20));
            worst = std::max (worst, std::abs (level (o.L, hz, 0.3, 0.78) + 20));
        }
        auto imp = run (cfg ({ { "masa", 0 }, { "lim", 0 } }), 0.2, [] (int i, int) { return i == 100 ? 0.5f : 0.0f; });
        int pk = 0; for (size_t i = 0; i < imp.L.size(); ++i) if (std::abs (imp.L[i]) > std::abs (imp.L[(size_t) pk])) pk = (int) i;
        report ("1. MASA 0 y sin limitador: plano de 30 Hz a 15 kHz", worst < 0.05, juce::String (worst, 3) + " dB");
        report ("   la latencia informada al DAW coincide con el sonido", std::abs ((pk - 100) - lat) <= 1, juce::String (lat) + " muestras (" + juce::String (lat / 48.0, 1) + " ms)");
    }
    // 2. EQ: graves (180 Hz), cuerpo (637 Hz) y aire (10 kHz), +/-6 dB como la referencia
    {
        auto gain = [] (const char* id, float db, double hz) { auto o = run (cfg ({ { "masa", 0 }, { "lim", 0 }, { id, db } }), 0.8, sine (hz, -30)); return level (o.L, hz, 0.3, 0.78) + 30; };
        const double lo = gain ("low", 6, 30), mi = gain ("mid", 6, 637), hi = gain ("high", 6, 18000), loC = gain ("low", -6, 30), mi2 = gain ("mid", 6, 300);
        report ("2. EQ: graves +6/-6 en 30 Hz, cuerpo +6 en 637 Hz, aire +6 en 18 kHz", std::abs (lo - 6) < 0.3 && std::abs (loC + 6) < 0.3 && std::abs (mi - 6) < 0.2 && std::abs (hi - 5.9) < 0.4,
                juce::String (lo, 1) + " / " + juce::String (loC, 1) + " / " + juce::String (mi, 1) + " / " + juce::String (hi, 1) + " dB");
        report ("   cuerpo ancho como la referencia: en 300 Hz da +3.55 dB", std::abs (mi2 - 3.55) < 0.3, juce::String (mi2, 2) + " dB");
    }
    // 3. limitador: el pico nunca pasa de -0.1 dBFS aunque se empuje +12 dB
    {
        std::mt19937 rng (5); std::normal_distribution<double> nd;
        Vec drums ((size_t) (2.0 * SR)); for (size_t i = 0; i < drums.size(); ++i) { const double t = std::fmod ((double) i / SR, 0.5); drums[i] = (float) (0.9 * std::exp (-t / 0.05) * (std::sin (TWO_PI * 60 * t) + 0.4 * nd (rng))); }
        auto o = run (cfg ({ { "limIn", 12 } }), 2.0, [&] (int i, int) { return drums[(size_t) i]; });
        float pk = 0; for (size_t i = 0; i < o.L.size(); ++i) pk = std::max ({ pk, std::abs (o.L[i]), std::abs (o.R[i]) });
        report ("3. LIMITE +12 dB con bateria fuerte: pico <= -0.1 dBFS", juce::Decibels::gainToDecibels (pk) <= -0.099f, juce::String (juce::Decibels::gainToDecibels (pk), 3) + " dBFS");
        auto off = run (cfg ({ { "limIn", 12 }, { "lim", 0 } }), 2.0, [&] (int i, int) { return drums[(size_t) i]; });
        auto off0 = run (cfg ({ { "limIn", 0 }, { "lim", 0 } }), 2.0, [&] (int i, int) { return drums[(size_t) i]; });
        double e = 0; for (size_t i = 0; i < off.L.size(); ++i) e = std::max (e, (double) std::abs (off.L[i] - off0.L[i]));
        report ("   con el limitador apagado el empuje no actua", e < 1e-7, juce::String (e, 9));
    }
    // 4. MASA igual a la referencia medida (seno de 400 Hz, MASA 100 % y LIMITE como viene; valores medidos entre parentesis)
    {
        auto g = [] (float masa, double db) { auto o = run (cfg ({ { "masa", masa } }), 1.0, sine (400, db)); return level (o.L, 400, 0.5, 0.98) - db; };
        const double a = g (100, -48), b = g (100, -24), c = g (100, -12), d = g (0, -24), e = g (200, -36);
        report ("4. MASA 100 %: -48 / -24 / -12 dBFS (8.5 / 7.4 / 5.1 dB)", std::abs (a - 8.5) < 0.6 && std::abs (b - 7.4) < 0.6 && std::abs (c - 5.1) < 0.8,
                juce::String (a, 1) + " / " + juce::String (b, 1) + " / " + juce::String (c, 1) + " dB");
        report ("   MASA 0 % (4.9 dB) y 200 % (11.0 dB a -36 dBFS)", std::abs (d - 4.9) < 0.3 && std::abs (e - 11.0) < 0.8, juce::String (d, 1) + " / " + juce::String (e, 1) + " dB");
        TopSingularidadProcessor p; setP (p, "masa", 100); p.setPlayConfigDetails (2, 2, SR, 256); p.prepareToPlay (SR, 256);
        juce::AudioBuffer<float> bb (2, 256); juce::MidiBuffer mb; auto gg = pinkish (-10, 2); float mx = 0;
        for (int k = 0; k < 200; ++k) { for (int i = 0; i < 256; ++i) { const float v = gg (k * 256 + i, 0); bb.setSample (0, i, v); bb.setSample (1, i, gg (0, 1)); } p.processBlock (bb, mb); if (k > 100) mx = std::max ({ mx, p.gr[0].load(), p.gr[1].load(), p.gr[2].load() }); }
        report ("   con musica fuerte las bandas frenan (medidores)", mx > 1.0f && mx < 15.0f, juce::String (mx, 1) + " dB");
    }
    // 5. saturacion: armonicos impares como la referencia (3.o armonico de 400 Hz a -6 dBFS: -32 dB)
    {
        auto h3 = [] (float m) { auto o = run (cfg ({ { "masa", m } }), 1.0, sine (400, -6)); return level (o.L, 1200, 0.5, 0.98) - level (o.L, 400, 0.5, 0.98); };
        auto h2 = [] (float m) { auto o = run (cfg ({ { "masa", m } }), 1.0, sine (400, -6)); return level (o.L, 800, 0.5, 0.98) - level (o.L, 400, 0.5, 0.98); };
        const double z = h3 (0), a = h3 (100), e = h2 (100);
        report ("5. 3.er armonico con 400 Hz a -6 dBFS: MASA 0 / 100 % (ref -32 dB), sin pares", z < -80 && std::abs (a + 32) < 3 && e < -80,
                juce::String (z, 0) + " / " + juce::String (a, 1) + " dB, 2.o " + juce::String (e, 0) + " dB");
    }
    // 6. estereo: los lados de los agudos se abren como en la referencia, los graves casi no cambian
    {
        auto gain = [] (double hz, bool side) { auto o = run (cfg ({ { "masa", 100 }, { "lim", 0 }, { "dyn", 0 } }), 0.8, [=] (int i, int c) { const float v = dbAmp (-40) * (float) std::sin (TWO_PI * hz * i / SR); return (side && c == 1) ? -v : v; });
            Vec s (o.L.size()); for (size_t i = 0; i < s.size(); ++i) s[i] = 0.5f * (side ? o.L[i] - o.R[i] : o.L[i] + o.R[i]); return level (s, hz, 0.3, 0.78); };
        const double hi = gain (10000, true) - gain (10000, false), lo = gain (60, true) - gain (60, false);
        report ("6. MASA 100 %: lados de 10 kHz +3.2 dB sobre el centro, 60 Hz casi igual", std::abs (hi - 3.16) < 0.5 && std::abs (lo) < 0.5, juce::String (hi, 2) + " / " + juce::String (lo, 2) + " dB");
    }
    // 7. encendido: apagado sale igual (con la misma latencia)
    {
        auto g = pinkish (-12, 4); Vec in; auto o = run (cfg ({ { "power", 0 }, { "masa", 200 }, { "limIn", 12 } }), 1.5, [&] (int i, int c) { const float v = g (i, c); if (c == 0) in.push_back (v); return v; });
        double e = 0; for (size_t i = (size_t) lat; i < o.L.size(); ++i) e = std::max (e, (double) std::abs (o.L[i] - in[i - (size_t) lat]));
        report ("7. ENCENDIDO apagado: sale igual con la misma latencia", e < 1e-6, juce::String (e, 9));
    }
    // 8. sidechain externo: una senal fuerte en el sidechain hace trabajar la dinamica de un tono bajito
    {
        Gen loud = [] (int i, int) { return 0.7f * (float) std::sin (TWO_PI * 1000 * i / SR); };
        auto withSc = run (cfg ({ { "masa", 100 }, { "sc", 1 }, { "lim", 0 } }), 1.5, sine (1000, -40), SR, 2, &loud);
        auto noSc = run (cfg ({ { "masa", 100 }, { "sc", 0 }, { "lim", 0 } }), 1.5, sine (1000, -40));
        const double d = level (noSc.L, 1000, 0.9, 1.45) - level (withSc.L, 1000, 0.9, 1.45);
        report ("8. SC EXT: la senal de sidechain controla la dinamica", d > 3.0, juce::String (d, 1) + " dB menos");
    }
    // 9. 44.1/96 kHz, mono y estereo, silencio y 0 dBFS
    {
        bool ok = true;
        for (double sr : { 44100.0, 96000.0 }) for (int ch : { 1, 2 }) for (float a : { 0.0f, 1.0f })
        {
            auto o = run (cfg ({ { "masa", 200 }, { "limIn", 12 }, { "low", 6 }, { "high", 6 } }), 0.5, [=] (int i, int) { return a * (float) std::sin (TWO_PI * 300 * i / sr); }, sr, ch);
            for (auto v : o.L) if (! std::isfinite (v) || std::abs (v) > 1.0f) ok = false;
        }
        report ("9. 44.1/96 kHz, mono y estereo, silencio y 0 dBFS: sin NaN ni picos", ok, "");
    }
    // 10. estado, presets y ventana
    {
        TopSingularidadProcessor a; setP (a, "masa", 137); setP (a, "high", 2.5f); juce::MemoryBlock mb; a.getStateInformation (mb);
        TopSingularidadProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        report ("10. Guarda y recupera el estado", std::abs (b.apvts.getRawParameterValue ("masa")->load() - 137) < 0.2f && std::abs (b.apvts.getRawParameterValue ("high")->load() - 2.5f) < 0.02f, "");
        bool ok = true; for (int i = 0; i < a.getNumPrograms(); ++i) { a.setCurrentProgram (i); ok = ok && a.getProgramName (i).isNotEmpty(); }
        report ("   Presets cargan", ok, juce::String (a.getNumPrograms()) + " presets");
        TopSingularidadProcessor p; std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); ed->setSize (TopSingularidadEditor::W, TopSingularidadEditor::H);
        dynamic_cast<TopSingularidadEditor*> (ed.get())->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        ed->setSize (TopSingularidadEditor::W * 2, TopSingularidadEditor::H * 2); const float big = ed->getChildComponent (0)->getTransform().mat00;
        ed->setSize (TopSingularidadEditor::W * 2 / 5, TopSingularidadEditor::H * 2 / 5); const float small = ed->getChildComponent (0)->getTransform().mat00;
        ed->setSize (TopSingularidadEditor::W * 3 / 2, TopSingularidadEditor::H * 3 / 2);
        std::unique_ptr<juce::AudioProcessorEditor> ed2 (p.createEditor());
        report ("   La ventana abre, se dibuja y cambia de tamano (lo recuerda)", img.getWidth() == TopSingularidadEditor::W && ed->isResizable() && std::abs (big - 2.0f) < 0.01f
                && std::abs (small - 0.4f) < 0.01f && ed2->getWidth() == TopSingularidadEditor::W * 3 / 2, juce::String (small, 2) + "x a " + juce::String (big, 2) + "x");
    }
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODAS OK" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
