// Pruebas de Top Supernova: orden de etapas y valores del manual publico de la referencia (Punish = +20 dB,
// Corte alto 6 dB/oct o 30 dB/oct), filtros, caracter de cada estilo, Auto, Mezcla, latencia, estado e interfaz.
#include "TopSupernovaProcessor.h"
#include "TopSupernovaEditor.h"
#include <cstdio>
#include <complex>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-44s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static void setP (TopSupernovaProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static const double SR = 48000.0;
using Vec = std::vector<float>;

static std::unique_ptr<TopSupernovaProcessor> make (std::initializer_list<std::pair<const char*, float>> v)
{
    auto p = std::make_unique<TopSupernovaProcessor>();
    for (auto& [id, val] : v) setP (*p, id, val);
    p->setPlayConfigDetails (2, 2, SR, 512);
    p->prepareToPlay (SR, 512);
    return p;
}
static Vec run (TopSupernovaProcessor& p, const Vec& x, Vec* right = nullptr)
{
    Vec y (x.size());
    if (right) right->assign (x.size(), 0.0f);
    juce::AudioBuffer<float> b (2, 512);
    for (size_t pos = 0; pos < x.size(); pos += 512)
    {
        const int n = (int) std::min<size_t> (512, x.size() - pos);
        b.setSize (2, n, false, false, true);
        for (int i = 0; i < n; ++i) { b.setSample (0, i, x[pos + (size_t) i]); b.setSample (1, i, x[pos + (size_t) i]); }
        juce::MidiBuffer m; p.processBlock (b, m);
        for (int i = 0; i < n; ++i) { y[pos + (size_t) i] = b.getSample (0, i); if (right) (*right)[pos + (size_t) i] = b.getSample (1, i); }
    }
    return y;
}
static Vec sine (double f, double db, double sec)
{
    Vec x ((size_t) (sec * SR)); const double a = std::pow (10.0, db / 20.0);
    for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (a * std::sin (2 * juce::MathConstants<double>::pi * f * (double) i / SR));
    return x;
}
// amplitud (dB) de la componente f en la segunda mitad
static double ampDb (const Vec& y, double f)
{
    std::complex<double> s; const size_t a = y.size() / 2;
    for (size_t i = a; i < y.size(); ++i) s += (double) y[i] * std::polar (1.0, -2 * juce::MathConstants<double>::pi * f * (double) i / SR);
    return 20.0 * std::log10 (2.0 * std::abs (s) / (double) (y.size() - a) + 1e-15);
}
static double gainDb (std::initializer_list<std::pair<const char*, float>> v, double f, double lvl = -40.0)
{
    auto p = make (v); const auto y = run (*p, sine (f, lvl, 0.6)); return ampDb (y, f) - lvl;
}
static Vec pink (double rmsDb, double sec)
{
    Vec x ((size_t) (sec * SR)); juce::Random r (7);
    double b0 = 0, b1 = 0, b2 = 0, s = 0;
    for (auto& v : x) { const double w = r.nextFloat() * 2.0 - 1.0; b0 = 0.99765 * b0 + w * 0.0990460; b1 = 0.96300 * b1 + w * 0.2965164; b2 = 0.57000 * b2 + w * 1.0526913; v = (float) (b0 + b1 + b2 + w * 0.1848); s += (double) v * v; }
    const double g = std::pow (10.0, rmsDb / 20.0) / std::sqrt (s / (double) x.size());
    for (auto& v : x) v = (float) (v * g);
    return x;
}
static double rmsDb (const Vec& y, size_t from) { double s = 0; for (size_t i = from; i < y.size(); ++i) s += (double) y[i] * y[i]; return 10.0 * std::log10 (s / (double) (y.size() - from) + 1e-30); }

//==============================================================================
static void testLinear()
{
    double worst = 0; juce::String info;
    for (int st = 0; st < sn::numStyles; ++st)
    {
        const double g = gainDb ({ { "drive", 0.0f }, { "style", (float) st } }, 1000.0);
        worst = std::max (worst, std::abs (g)); info << juce::String (g, 2) << " ";
    }
    report ("Drive 0: nivel limpio a 1 kHz (5 estilos)", worst < 0.8, info + "dB");
    const double d5 = gainDb ({ { "drive", 5.0f } }, 1000.0, -60.0);
    report ("Drive 5: +18 dB de entrada a la saturacion", std::abs (d5 - 18.0) < 0.8, juce::String (d5, 2) + " dB (sin Auto)");
}

static void testFilters()
{
    const double c200 = gainDb ({ { "drive", 0.0f }, { "lowcut", 200.0f } }, 200.0);
    const double c100 = gainDb ({ { "drive", 0.0f }, { "lowcut", 200.0f } }, 100.0);
    report ("Corte bajo 200 Hz: -3 dB y 12 dB/oct", std::abs (c200 + 3.0) < 0.6 && std::abs (c100 + 12.3) < 1.0, juce::String (c200, 2) + " dB en 200, " + juce::String (c100, 1) + " dB en 100");
    double bump = -100;
    for (double f = 150; f <= 400; f *= 1.05) bump = std::max (bump, gainDb ({ { "drive", 0.0f }, { "lowcut", 200.0f }, { "gravity", 1.0f } }, f));
    report ("Gravedad: joroba de graves en el corte", bump > 2.5 && bump < 5.5, "+" + juce::String (bump, 2) + " dB");
    const double h5 = gainDb ({ { "drive", 0.0f }, { "highcut", 5000.0f } }, 5000.0);
    const double h10 = gainDb ({ { "drive", 0.0f }, { "highcut", 5000.0f } }, 10000.0);
    report ("Corte alto 5 kHz: -3 dB y 6 dB/oct", std::abs (h5 + 3.0) < 0.6 && h10 < -5.5 && h10 > -8.5, juce::String (h5, 2) + " dB en 5 k, " + juce::String (h10, 1) + " dB en 10 k");
    const double s5 = gainDb ({ { "drive", 0.0f }, { "highcut", 5000.0f }, { "horizon", 1.0f } }, 5000.0);
    const double s10 = gainDb ({ { "drive", 0.0f }, { "highcut", 5000.0f }, { "horizon", 1.0f } }, 10000.0);
    report ("Horizonte: 30 dB/oct", std::abs (s5 + 3.0) < 0.8 && s10 < -27.0, juce::String (s5, 2) + " dB en 5 k, " + juce::String (s10, 1) + " dB en 10 k");
    const double dL = gainDb ({ { "drive", 0.0f }, { "tone", -100.0f } }, 50.0), dH = gainDb ({ { "drive", 0.0f }, { "tone", -100.0f } }, 12000.0);
    const double bL = gainDb ({ { "drive", 0.0f }, { "tone", 100.0f } }, 50.0), bH = gainDb ({ { "drive", 0.0f }, { "tone", 100.0f } }, 12000.0);
    report ("Tono oscuro / brillante", dL > 3.5 && dH < -3.5 && bL < -3.5 && bH > 3.5,
            "oscuro " + juce::String (dL, 1) + "/" + juce::String (dH, 1) + "  brillante " + juce::String (bL, 1) + "/" + juce::String (bH, 1) + " dB (50 Hz / 12 kHz)");
}

static void testCharacter()
{
    double thd[sn::numStyles] {};
    juce::String info;
    double h2p = 0, h3p = 0, h2q = 0, h3q = 0;
    for (int st = 0; st < sn::numStyles; ++st)
    {
        auto p = make ({ { "drive", 6.0f }, { "style", (float) st } });
        const auto y = run (*p, sine (1000.0, -12.0, 0.6));
        const double h1 = ampDb (y, 1000), h2 = ampDb (y, 2000) - h1, h3 = ampDb (y, 3000) - h1;
        double sum = 0; for (int h = 2; h <= 7; ++h) sum += std::pow (10.0, (ampDb (y, 1000.0 * h) - h1) / 10.0);
        thd[st] = 10.0 * std::log10 (sum);
        info << TopSupernovaProcessor::styleNames()[st] << " " << juce::String (thd[st], 1) << " ";
        if (st == sn::Pulsar) { h2p = h2; h3p = h3; }
        if (st == sn::Quasar) { h2q = h2; h3q = h3; }
    }
    report ("Pulsar (triodo): manda el 2o armonico", h2p > h3p + 2.0, "H2 " + juce::String (h2p, 1) + " H3 " + juce::String (h3p, 1) + " dB");
    report ("Quasar (pentodo): manda el 3er armonico", h3q > h2q + 15.0, "H2 " + juce::String (h2q, 1) + " H3 " + juce::String (h3q, 1) + " dB");
    report ("Luna es la mas suave, Quasar la mas dura", thd[sn::Luna] < thd[sn::Quasar] - 1.0, info + "(THD dB)");
}

static void testBigBangAndMeter()
{
    auto a = make ({ { "drive", 2.0f } }), b = make ({ { "drive", 2.0f }, { "bigbang", 1.0f } });
    run (*a, sine (1000.0, -40.0, 1.5)); run (*b, sine (1000.0, -40.0, 1.5));
    const double d = b->coreDb.load() - a->coreDb.load();
    report ("Big Bang: +20 dB antes de saturar", std::abs (d - 20.0) < 0.5, "+" + juce::String (d, 2) + " dB en el nucleo");
    report ("Nucleo: nivel que entra a la saturacion", std::abs (a->coreDb.load() - (-40.0 + 7.2)) < 0.6, juce::String (a->coreDb.load(), 2) + " dB (esperado -32.8)");
}

static void testAuto()
{
    const auto x = pink (-18.0, 2.0);
    double worst = 0; juce::String info;
    for (int st = 0; st < sn::numStyles; ++st)
        for (float d : { 0.0f, 3.0f, 6.0f, 10.0f })
        {
            auto p = make ({ { "drive", d }, { "style", (float) st }, { "auto", 1.0f } });
            const double r = rmsDb (run (*p, x), (size_t) SR) - rmsDb (x, (size_t) SR);
            worst = std::max (worst, std::abs (r));
            if (d == 10.0f) info << juce::String (r, 1) << " ";
        }
    report ("Auto: el volumen queda parecido (Drive 0 a 10)", worst < 1.8, "peor " + juce::String (worst, 2) + " dB; con Drive 10: " + info);
}

static void testMixPowerLatency()
{
    const auto x = pink (-14.0, 1.0);
    auto p = make ({ { "drive", 7.0f }, { "mix", 0.0f } });
    const auto y = run (*p, x);
    const int lat = p->getLatencySamples();
    double e = 0, s = 0;
    for (size_t i = (size_t) lat + 2000; i < x.size(); ++i) { e += std::pow ((double) y[i] - x[i - (size_t) lat], 2.0); s += (double) x[i] * x[i]; }
    report ("Mezcla 0 %: igual al original (alineado)", 10 * std::log10 (e / s + 1e-30) < -90.0, juce::String (10 * std::log10 (e / s + 1e-30), 1) + " dB de diferencia, latencia " + juce::String (lat));
    auto q = make ({ { "drive", 7.0f }, { "power", 0.0f } });
    const auto z = run (*q, x);
    e = 0; for (size_t i = (size_t) lat + 2000; i < x.size(); ++i) e += std::pow ((double) z[i] - x[i - (size_t) lat], 2.0);
    report ("Encendido apagado: pasa limpio", 10 * std::log10 (e / s + 1e-30) < -90.0, juce::String (10 * std::log10 (e / s + 1e-30), 1) + " dB");
    // latencia real del camino saturado (impulso pequeno con Drive 0)
    Vec imp ((size_t) SR / 2, 0.0f); imp[1000] = 0.01f;
    auto r = make ({ { "drive", 0.0f } });
    const auto yi = run (*r, imp);
    size_t pk = 0; for (size_t i = 0; i < yi.size(); ++i) if (std::abs (yi[i]) > std::abs (yi[pk])) pk = i;
    report ("latencia informada = latencia real", (int) pk - 1000 == lat, juce::String ((int) pk - 1000) + " vs " + juce::String (lat) + " muestras");
}

static void testExtreme()
{
    bool ok = true; double peak = 0;
    for (int st = 0; st < sn::numStyles; ++st)
    {
        auto p = make ({ { "drive", 10.0f }, { "bigbang", 1.0f }, { "style", (float) st } });
        Vec x ((size_t) SR); for (size_t i = 0; i < x.size(); ++i) x[i] = (i / 120) % 2 ? 1.0f : -1.0f;
        const auto y = run (*p, x);
        for (auto v : y) { if (! std::isfinite (v)) ok = false; peak = std::max (peak, (double) std::abs (v)); }
    }
    report ("Extremo (Drive 10 + Big Bang, cuadrada 0 dBFS)", ok && peak < 4.0, "pico " + juce::String (peak, 2));
}

static void testStateAndUi()
{
    TopSupernovaProcessor p;
    setP (p, "drive", 6.6f); setP (p, "style", 3.0f); setP (p, "horizon", 1.0f);
    juce::MemoryBlock mb; p.getStateInformation (mb);
    TopSupernovaProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    report ("estado", std::abs (q.apvts.getRawParameterValue ("drive")->load() - 6.6f) < 0.02f && (int) q.apvts.getRawParameterValue ("style")->load() == 3
                      && q.apvts.getRawParameterValue ("horizon")->load() > 0.5f, "ok");
    bool ok = p.getNumPrograms() >= 10;
    for (int i = 0; i < p.getNumPrograms(); ++i) { p.setCurrentProgram (i); ok = ok && p.getProgramName (i).isNotEmpty(); }
    report ("presets", ok, juce::String (p.getNumPrograms()) + " presets");
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    ed->setSize (TopSupernovaEditor::baseW, TopSupernovaEditor::baseH);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds());
    report ("ventana", img.getWidth() == TopSupernovaEditor::baseW, juce::String (img.getWidth()) + "x" + juce::String (img.getHeight()));
}

static int snapshot (const char* path)
{
    auto p = make ({ { "drive", 6.2f }, { "style", 2.0f }, { "auto", 1.0f }, { "lowcut", 45.0f }, { "gravity", 1.0f }, { "highcut", 9000.0f }, { "tone", 20.0f }, { "mix", 80.0f } });
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    auto* e = dynamic_cast<TopSupernovaEditor*> (ed.get());
    const auto x = sine (110.0, -10.0, 1.2);
    juce::AudioBuffer<float> b (2, 512);
    for (size_t pos = 0; pos + 512 <= x.size(); pos += 512)
    {
        for (int i = 0; i < 512; ++i) { b.setSample (0, i, x[pos + (size_t) i]); b.setSample (1, i, x[pos + (size_t) i]); }
        juce::MidiBuffer m; p->processBlock (b, m);
        if ((pos / 512) % 3 == 0) e->tickNow();
    }
    ed->setSize (TopSupernovaEditor::baseW, TopSupernovaEditor::baseH);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File f (path); f.deleteFile();
    juce::FileOutputStream fo (f); juce::PNGImageFormat png; png.writeImageToStream (img, fo);
    std::printf ("captura %s\n", path);
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc >= 3 && juce::String (argv[1]) == "--snapshot") return snapshot (argv[2]);
    testLinear();
    testFilters();
    testCharacter();
    testBigBangAndMeter();
    testAuto();
    testMixPowerLatency();
    testExtreme();
    testStateAndUi();
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODAS LAS PRUEBAS PASARON" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
