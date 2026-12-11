// Pruebas de Top Eclipse: reconstruccion exacta (latencia informada), corte solo donde la voz choca y solo
// mientras se canta, "solo lo necesario", rango Desde/Hasta, Lados, Delta, limite de Profundidad, indice de
// claridad, Copiloto IA (zonas en palabras y ajustes), respuesta de Claude, presets, estado e interfaz.
// Modo --snapshot <png>: dibuja la interfaz con un beat y una voz de prueba.
#include "TopEclipseProcessor.h"
#include "TopEclipseEditor.h"
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-58s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static void setP (TopEclipseProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static double SR = 48000.0;
using Vec = std::vector<float>;
static constexpr double twoPi = juce::MathConstants<double>::twoPi;

struct Sig { Vec l, r, v; };

static std::unique_ptr<TopEclipseProcessor> make (std::initializer_list<std::pair<const char*, float>> vals, double sr = 48000.0)
{
    auto p = std::make_unique<TopEclipseProcessor>();
    for (auto& [id, val] : vals) setP (*p, id, val);
    juce::AudioProcessor::BusesLayout l;
    l.inputBuses.add (juce::AudioChannelSet::stereo()); l.inputBuses.add (juce::AudioChannelSet::stereo());
    l.outputBuses.add (juce::AudioChannelSet::stereo());
    p->setBusesLayout (l);
    p->setRateAndBufferSizeDetails (sr, 512);
    p->prepareToPlay (sr, 512);
    return p;
}
// buffer de 4 canales: 0-1 beat, 2-3 voz (sidechain)
static Sig run (TopEclipseProcessor& p, const Sig& x, bool bypass = false)
{
    Sig y { Vec (x.l.size()), Vec (x.l.size()), {} };
    juce::AudioBuffer<float> b (4, 512);
    for (size_t pos = 0; pos < x.l.size(); pos += 512)
    {
        const int n = (int) std::min<size_t> (512, x.l.size() - pos);
        b.setSize (4, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            const size_t k = pos + (size_t) i;
            b.setSample (0, i, x.l[k]); b.setSample (1, i, x.r[k]);
            const float v = x.v.empty() ? 0.0f : x.v[k];
            b.setSample (2, i, v); b.setSample (3, i, v);
        }
        juce::MidiBuffer m;
        if (bypass) p.processBlockBypassed (b, m); else p.processBlock (b, m);
        for (int i = 0; i < n; ++i) { y.l[pos + (size_t) i] = b.getSample (0, i); y.r[pos + (size_t) i] = b.getSample (1, i); }
    }
    return y;
}
static Vec noise (double db, double sec, int seed)
{
    juce::Random r (seed); Vec x ((size_t) (sec * SR)); const double a = std::pow (10.0, db / 20.0);
    for (auto& v : x) v = (float) (a * (r.nextFloat() * 2.0f - 1.0f));
    return x;
}
static Vec tones (std::initializer_list<double> fs, double db, double sec, double phase = 0.0)
{
    Vec x ((size_t) (sec * SR)); const double a = std::pow (10.0, db / 20.0);
    for (size_t i = 0; i < x.size(); ++i)
    {
        double s = 0; int k = 0;
        for (double f : fs) s += std::sin (twoPi * f * (double) i / SR + phase * ++k);
        x[i] = (float) (a * s);
    }
    return x;
}
static Vec add (Vec a, const Vec& b, float g = 1.0f) { for (size_t i = 0; i < a.size() && i < b.size(); ++i) a[i] += g * b[i]; return a; }
static double tone (const Vec& x, double f, double from, double len = 0.4)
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
static int bandOf (TopEclipseProcessor& p, float hz)
{
    int b = 0; while (b < ecl::numBands - 1 && p.engine.centre[(size_t) b + 1] < hz) ++b;
    return std::abs (p.engine.centre[(size_t) b + 1 < ecl::numBands ? (size_t) b + 1 : (size_t) b] - hz) < std::abs (p.engine.centre[(size_t) b] - hz) ? b + 1 : b;
}
// voz de prueba: fundamental 220 Hz con armonicos y formantes, silabas de 180 ms
static Vec voice (double db_, double sec, bool syllables = true)
{
    Vec x ((size_t) (sec * SR)); const double a = std::pow (10.0, db_ / 20.0);
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double t = (double) i / SR;
        double s = 0;
        for (int h = 1; h <= 18; ++h)
        {
            const double f = 220.0 * h;
            const double form = 1.0 / (1.0 + std::pow ((f - 700.0) / 400.0, 2.0)) + 0.6 / (1.0 + std::pow ((f - 1200.0) / 500.0, 2.0)) + 0.35 / (1.0 + std::pow ((f - 2800.0) / 700.0, 2.0));
            s += form * std::sin (twoPi * f * t + h * 0.7);
        }
        double env = 1.0;
        if (syllables) { const double ph = std::fmod (t, 0.25) / 0.25; env = ph < 0.72 ? std::sin (juce::MathConstants<double>::pi * ph / 0.72) : 0.0; env = std::sqrt (env); }
        x[i] = (float) (a * s * env);
    }
    return x;
}

static void snapshot (const char* path)
{
    auto p = make ({ { "genre", 0.0f } });
    // beat: 808 en 55 Hz con armonicos, cuerpo en 110-220, teclados 330-990 Hz y hi-hats (ruido)
    Vec beat = tones ({ 55.0, 110.0, 165.0 }, -14.0, 14.0);
    beat = add (beat, tones ({ 196.0, 247.0, 294.0, 392.0, 494.0, 587.0, 784.0 }, -26.0, 14.0, 0.3));
    beat = add (beat, noise (-40.0, 14.0, 7));
    Sig s { beat, beat, voice (-17.0, 14.0) };
    for (size_t i = 0; i < s.r.size(); ++i) s.r[i] = 0.9f * s.l[i] + 0.1f * (i >= 90 ? s.l[i - 90] : 0.0f);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    auto* e = dynamic_cast<TopEclipseEditor*> (ed.get());
    run (*p, s);
    for (int i = 0; i < 40; ++i) e->tickNow();
    e->refreshAdviceNow();
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File f (path); f.deleteFile(); juce::FileOutputStream fo (f); juce::PNGImageFormat().writeImageToStream (img, fo);
    std::printf ("Imagen guardada en %s\n%s\n", path, e->adviceText().toRawUTF8());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc >= 3 && juce::String (argv[1]) == "--snapshot") { snapshot (argv[2]); return 0; }

    // 1) reconstruccion exacta: sin voz el beat sale identico, retrasado exactamente la latencia informada
    {
        auto p = make ({});
        const int L = p->getLatencySamples();
        auto nz = noise (-12.0, 1.5, 3), nz2 = noise (-12.0, 1.5, 4);
        Sig s { nz, nz2, {} };
        auto y = run (*p, s);
        double md = 0;
        for (size_t i = (size_t) L; i < y.l.size(); ++i) md = std::max ({ md, (double) std::abs (y.l[i] - s.l[i - (size_t) L]), (double) std::abs (y.r[i] - s.r[i - (size_t) L]) });
        report ("Sin voz: salida = entrada retrasada (latencia informada)", md < 1.0e-4 && L == 2048, "latencia " + juce::String (L) + ", dif max " + juce::String (md, 7));
    }
    // 2) latencia por frecuencia de muestreo
    {
        auto a = make ({}, 44100.0), b = make ({}, 96000.0), c = make ({}, 192000.0);
        report ("Latencia: 2048 / 4096 / 8192 (44.1 / 96 / 192 kHz)", a->getLatencySamples() == 2048 && b->getLatencySamples() == 4096 && c->getLatencySamples() == 8192,
                juce::String (a->getLatencySamples()) + " / " + juce::String (b->getLatencySamples()) + " / " + juce::String (c->getLatencySamples()));
    }
    // 3) el beat se baja donde choca con la voz (200-700 Hz) y NO donde la voz no tiene nada (8 kHz)
    const double secs = 9.0;
    Vec beat = add (tones ({ 220.0, 440.0, 660.0 }, -16.0, secs, 0.5), tones ({ 8000.0 }, -20.0, secs));
    Vec vox = voice (-22.0, secs, false);
    {
        auto p = make ({ { "sides", 0.0f } });
        Sig s { beat, beat, vox };
        auto y = run (*p, s);
        const int L = p->getLatencySamples();
        const double lat = (double) L / SR;
        const double g440 = db (tone (y.l, 440.0, 2.5) / tone (s.l, 440.0, 2.5 - lat));
        const double g8k = db (tone (y.l, 8000.0, 2.5) / tone (s.l, 8000.0, 2.5 - lat));
        report ("Choque en 440 Hz: el beat baja", g440 < -3.0, juce::String (g440, 2) + " dB");
        report ("Sin choque en 8 kHz: el beat queda igual", std::abs (g8k) < 0.5, juce::String (g8k, 2) + " dB");
        const auto& e = p->engine;
        report ("Claridad: con el plugin sube", e.liveClarAfter.load() > e.liveClarBefore.load() + 1.5f,
                juce::String (e.liveClarBefore.load(), 1) + " -> " + juce::String (e.liveClarAfter.load(), 1));
        // 4) Profundidad: nunca se baja mas de lo permitido
        float mx = 0; for (int b = 0; b < ecl::numBands; ++b) mx = std::max (mx, e.cutDb (b));
        report ("Profundidad 9 dB: ningun corte la pasa", mx <= 9.01f && mx > 2.0f, "corte max " + juce::String (mx, 2) + " dB");
        // 5) Copiloto: nombra el choque y propone ajustes validos
        setP (*p, "genre", 0.0f);
        auto adv = p->localAdvice();
        bool named = ! adv.zones.empty() && adv.zones[0].hz > 150.0f && adv.zones[0].hz < 1000.0f;
        bool valid = true;
        for (auto& [k, v] : adv.settings) valid = valid && std::abs (ecl::clampSetting (k, v) - v) < 1.0e-4f;
        report ("Copiloto: encuentra la zona de choque (150-1000 Hz)", named && adv.enoughData, adv.zones.empty() ? juce::String ("sin zonas") : adv.zones[0].who + " " + ecl::hzWords (adv.zones[0].hz));
        report ("Copiloto: ajustes propuestos dentro de rango", valid && adv.settings.size() >= 6, juce::String ((int) adv.settings.size()) + " ajustes");
        std::printf ("   Consejos:\n"); for (auto& t : adv.tips) std::printf ("   - %s\n", t.toRawUTF8());
        // aplicar sugerencias cambia los parametros
        p->applySettings (adv.settings);
        report ("Aplicar sugerencias: Claridad = la propuesta", std::abs (p->apvts.getRawParameterValue ("target")->load() - adv.settings["target"]) < 0.05f,
                juce::String (p->apvts.getRawParameterValue ("target")->load(), 1) + " dB");
    }
    // 6) solo lo necesario: si la voz ya esta muy por encima del beat, no se toca
    {
        auto p = make ({});
        Vec quiet = tones ({ 220.0, 440.0, 660.0 }, -50.0, secs, 0.5);
        Sig s { quiet, quiet, voice (-14.0, secs, false) };
        run (*p, s);
        float mx = 0; for (int b = 0; b < ecl::numBands; ++b) mx = std::max (mx, p->engine.cutDb (b));
        report ("Voz ya clara (beat 36 dB abajo): no se corta", mx < 0.3f, "corte max " + juce::String (mx, 2) + " dB");
    }
    // 7) solo mientras se canta: al callar la voz el beat vuelve
    {
        auto p = make ({ { "release", 100.0f } });
        Vec v2 = vox; for (size_t i = (size_t) (2.0 * SR); i < v2.size(); ++i) v2[i] = 0.0f;
        Sig s { beat, beat, v2 };
        auto y = run (*p, s);
        const double lat = (double) p->getLatencySamples() / SR;
        const double gOn = db (tone (y.l, 440.0, 1.4) / tone (s.l, 440.0, 1.4 - lat));
        const double gOff = db (tone (y.l, 440.0, 6.4) / tone (s.l, 440.0, 6.4 - lat));
        report ("Con voz baja / sin voz vuelve a 0 dB", gOn < -3.0 && std::abs (gOff) < 0.3, juce::String (gOn, 2) + " dB / " + juce::String (gOff, 2) + " dB");
    }
    // 8) Desde: por debajo del rango no se toca
    {
        auto p = make ({ { "low", 1000.0f } });
        Sig s { beat, beat, vox };
        auto y = run (*p, s);
        const double lat = (double) p->getLatencySamples() / SR;
        const double g440 = db (tone (y.l, 440.0, 2.5) / tone (s.l, 440.0, 2.5 - lat));
        report ("Desde 1 kHz: 440 Hz queda intacto", std::abs (g440) < 0.5, juce::String (g440, 2) + " dB");
    }
    // 9) Lados 0 %: la diferencia L-R del beat no cambia (la anchura queda intacta)
    {
        auto p = make ({ { "sides", 0.0f } });
        Vec r = add (tones ({ 220.0, 440.0, 660.0 }, -22.0, secs, 1.1), tones ({ 8000.0 }, -20.0, secs));
        Sig s { beat, r, vox };
        auto y = run (*p, s);
        const int L = p->getLatencySamples();
        double md = 0;
        for (size_t i = (size_t) (2.0 * SR); i < y.l.size(); ++i)
            md = std::max (md, (double) std::abs ((y.l[i] - y.r[i]) - (s.l[i - (size_t) L] - s.r[i - (size_t) L])));
        report ("Lados 0 %: los lados del beat quedan intactos", md < 1.0e-3, "dif max " + juce::String (md, 6));
    }
    // 10) Delta: normal + delta = original
    {
        auto p1 = make ({}), p2 = make ({ { "delta", 1.0f } });
        Sig s { beat, beat, vox };
        auto y1 = run (*p1, s), y2 = run (*p2, s);
        const int L = p1->getLatencySamples();
        double md = 0;
        for (size_t i = (size_t) L; i < y1.l.size(); ++i) md = std::max (md, (double) std::abs (y1.l[i] + y2.l[i] - s.l[i - (size_t) L]));
        report ("Escuchar lo que se quita: resultado + quitado = original", md < 1.0e-3, "dif max " + juce::String (md, 6));
    }
    // 11) Encendido apagado y bypass del DAW: original con la misma latencia
    {
        auto p = make ({ { "power", 0.0f } }), q = make ({});
        Sig s { beat, beat, vox };
        auto y = run (*p, s), yb = run (*q, s, true);
        const int L = p->getLatencySamples();
        double md = 0;
        for (size_t i = (size_t) L; i < y.l.size(); ++i) md = std::max ({ md, (double) std::abs (y.l[i] - s.l[i - (size_t) L]), (double) std::abs (yb.l[i] - s.l[i - (size_t) L]) });
        report ("Apagado / bypass: beat original con la latencia", md < 1.0e-4, "dif max " + juce::String (md, 7));
    }
    // 12) sin sidechain: el Copiloto pide conectar la voz
    {
        auto p = make ({});
        Sig s { beat, beat, {} };
        run (*p, s);
        auto adv = p->localAdvice();
        report ("Sin voz en el sidechain: el Copiloto lo avisa", ! p->sidechainActive() && adv.tips.size() == 1 && adv.tips[0].contains ("Sidechain to this track"), adv.summary);
    }
    // 13) respuesta de Claude
    {
        juce::String text; std::map<juce::String, float> st;
        const juce::String body = R"({"content":[{"type":"text","text":"```json\n{\"consejos\":[\"Baja el 808 2 dB\",\"Sube Claridad\"],\"ajustes\":{\"target\":6,\"depth\":40,\"release\":120}}\n```"}]})";
        const bool ok = TopEclipseProcessor::parseClaudeReply (body, text, st);
        report ("Claude: lee consejos y ajustes (con limites)", ok && text.contains ("808") && st["target"] == 6.0f && st["depth"] == 24.0f && st["release"] == 120.0f, juce::String ((int) st.size()) + " ajustes");
        juce::String t2; std::map<juce::String, float> s2;
        const bool bad = TopEclipseProcessor::parseClaudeReply (R"({"type":"error","error":{"message":"invalid x-api-key"}})", t2, s2);
        report ("Claude: error de la API se muestra", ! bad && t2.contains ("invalid"), t2);
        auto p = make ({});
        Sig s { beat, beat, vox }; run (*p, s);
        const auto req = juce::JSON::parse (p->buildClaudeRequest (p->localAdvice()));
        report ("Claude: pedido con modelo, sistema y mensaje", req.getProperty ("model", {}).toString().startsWith ("claude-") && req.getProperty ("messages", {}).size() == 1
                && req.getProperty ("messages", {})[0].getProperty ("content", {}).toString().contains ("Hz"), req.getProperty ("model", {}).toString());
    }
    // 14) presets y estado
    {
        auto p = make ({});
        bool ok = p->getNumPrograms() >= 12;
        for (int i = 0; i < p->getNumPrograms(); ++i) { p->setCurrentProgram (i); ok = ok && p->getProgramName (i).isNotEmpty(); }
        p->setCurrentProgram (2);
        const float rel = p->apvts.getRawParameterValue ("release")->load(), gen = p->apvts.getRawParameterValue ("genre")->load();
        juce::MemoryBlock mb; p->getStateInformation (mb);
        auto q = make ({}); q->setStateInformation (mb.getData(), (int) mb.getSize());
        ok = ok && std::abs (q->apvts.getRawParameterValue ("release")->load() - rel) < 0.01f && q->getCurrentProgram() == 2 && gen == 1.0f;
        report ("Presets (13) y guardar / cargar estado", ok, p->getProgramName (2));
    }
    // 15) beat mono
    {
        auto p = std::make_unique<TopEclipseProcessor>();
        juce::AudioProcessor::BusesLayout l; l.inputBuses.add (juce::AudioChannelSet::mono()); l.outputBuses.add (juce::AudioChannelSet::mono()); l.inputBuses.add (juce::AudioChannelSet::mono());
        const bool supp = p->checkBusesLayoutSupported (l);
        report ("Mono (beat y voz) admitido", supp, supp ? "si" : "no");
    }
    // 16) interfaz: se crea, se anima y se dibuja con voz
    {
        auto p = make ({});
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        auto* e = dynamic_cast<TopEclipseEditor*> (ed.get());
        Sig s { beat, beat, vox }; run (*p, s);
        for (int i = 0; i < 50; ++i) e->tickNow();
        e->refreshAdviceNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        ed->setSize (TopEclipseEditor::baseW * 3 / 2, TopEclipseEditor::baseH * 3 / 2);
        report ("Interfaz: se crea, anima y escala", img.getWidth() == TopEclipseEditor::baseW && e->adviceText().isNotEmpty(), juce::String (img.getWidth()) + "x" + juce::String (img.getHeight()));
    }
    std::printf (fails == 0 ? "\nTODAS LAS PRUEBAS OK\n" : "\n%d PRUEBAS FALLARON\n", fails);
    return fails == 0 ? 0 : 1;
}
