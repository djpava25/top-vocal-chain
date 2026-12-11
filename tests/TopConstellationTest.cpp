// Pruebas de Top Constellation: varias copias en el mismo proceso se encuentran solas; la pista menos importante
// cede solo donde tapa a una mas importante (y solo en la zona de esa otra); la mas importante no se toca;
// misma prioridad = cede la mas fuerte, a medias; constelaciones separadas no se ven; una copia que se cierra deja
// de contar; relleno armonico (2o y 3o) donde se quita; modos Escuchar; bypass sigue publicando; estado e interfaz.
// Modo --snapshot <png>: dibuja la interfaz con cinco pistas de prueba (voz, bajo, bombo, guitarra, piano).
#include "TopConstellationProcessor.h"
#include "TopConstellationEditor.h"
#include <cstdio>
#include <thread>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-62s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static void setP (TopConstellationProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static double SR = 48000.0;
using Vec = std::vector<float>;
static constexpr double twoPi = juce::MathConstants<double>::twoPi;
static constexpr int BS = 512;

using Proc = std::unique_ptr<TopConstellationProcessor>;
static Proc make (int role, int prio, std::initializer_list<std::pair<const char*, float>> vals = {}, bool mono = false)
{
    auto p = std::make_unique<TopConstellationProcessor>();
    setP (*p, "role", (float) role); setP (*p, "priority", (float) prio);
    for (auto& [id, val] : vals) setP (*p, id, val);
    juce::AudioProcessor::BusesLayout l;
    const auto set = mono ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
    l.inputBuses.add (set); l.outputBuses.add (set);
    p->setBusesLayout (l);
    p->setRateAndBufferSizeDetails (SR, BS);
    p->prepareToPlay (SR, BS);
    return p;
}

// Procesa todas las pistas por bloques, una detras de otra, como hace un DAW
static std::vector<Vec> runAll (const std::vector<TopConstellationProcessor*>& ps, const std::vector<Vec>& in, std::vector<bool> bypass = {})
{
    const size_t len = in[0].size();
    std::vector<Vec> out (ps.size(), Vec (len));
    if (bypass.empty()) bypass.assign (ps.size(), false);
    for (size_t pos = 0; pos < len; pos += BS)
    {
        const int n = (int) std::min<size_t> (BS, len - pos);
        for (size_t t = 0; t < ps.size(); ++t)
        {
            const int ch = ps[t]->getTotalNumInputChannels();
            juce::AudioBuffer<float> b (ch, n);
            for (int c = 0; c < ch; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, in[t][pos + (size_t) i]);
            juce::MidiBuffer m;
            if (bypass[t]) ps[t]->processBlockBypassed (b, m); else ps[t]->processBlock (b, m);
            for (int i = 0; i < n; ++i) out[t][pos + (size_t) i] = b.getSample (0, i);
        }
    }
    return out;
}
static Vec tones (std::initializer_list<double> fs, double db, double sec, double phase = 0.0)
{
    Vec x ((size_t) (sec * SR)); const double a = std::pow (10.0, db / 20.0);
    for (size_t i = 0; i < x.size(); ++i)
    {
        double v = 0.0; int j = 0;
        for (double f : fs) v += std::sin (twoPi * f * (double) i / SR + phase + 0.7 * j++);
        x[i] = (float) (a * v);
    }
    return x;
}
static Vec add (const Vec& a, const Vec& b) { Vec y (a); for (size_t i = 0; i < y.size(); ++i) y[i] += b[i]; return y; }
static Vec noise (double db, double sec, int seed)
{
    juce::Random r (seed); Vec x ((size_t) (sec * SR)); const double a = std::pow (10.0, db / 20.0);
    for (auto& v : x) v = (float) (a * (r.nextFloat() * 2.0f - 1.0f));
    return x;
}
// nivel (dB) de una frecuencia en el ultimo tramo de la señal (Goertzel con ventana Hann)
static double levelAt (const Vec& x, double f, double fromSec = 1.5)
{
    const size_t s = (size_t) (fromSec * SR), n = x.size() - s;
    double re = 0, im = 0, wsum = 0;
    for (size_t i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (twoPi * (double) i / (double) n);
        re += w * x[s + i] * std::cos (twoPi * f * (double) i / SR);
        im -= w * x[s + i] * std::sin (twoPi * f * (double) i / SR);
        wsum += w;
    }
    return 20.0 * std::log10 (std::max (1.0e-12, 2.0 * std::sqrt (re * re + im * im) / wsum));
}
static float maxCutNear (const TopConstellationProcessor& p, float lo, float hi)
{
    float m = 0.0f;
    for (int b = 0; b < cst::numBands; ++b)
        if (p.engine.centre[(size_t) b] >= lo && p.engine.centre[(size_t) b] <= hi) m = std::max (m, p.engine.cutDb (b));
    return m;
}
static float maxCutAll (const TopConstellationProcessor& p) { return maxCutNear (p, 0.0f, 30000.0f); }
static juce::String dB (double v) { return juce::String (v, 2) + " dB"; }

// Voz de prueba: tono con formantes que se mueven (no estacionaria)
static Vec voice (double db, double sec)
{
    Vec x ((size_t) (sec * SR)); const double a = std::pow (10.0, db / 20.0);
    double ph = 0.0;
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double t = (double) i / SR;
        const double f0 = 210.0 + 30.0 * std::sin (twoPi * 0.7 * t);
        ph += twoPi * f0 / SR;
        double v = 0.0;
        for (int h = 1; h <= 24; ++h)
        {
            const double fh = f0 * h;
            const double formant = std::exp (-std::pow (std::log2 (fh / 700.0), 2) * 3.0) + 0.8 * std::exp (-std::pow (std::log2 (fh / 2300.0), 2) * 4.0)
                                 + 0.3 * std::exp (-std::pow (std::log2 (fh / 3500.0), 2) * 5.0);
            v += formant * std::sin (ph * h) / std::sqrt ((double) h);
        }
        x[i] = (float) (a * v * (0.7 + 0.3 * std::sin (twoPi * 3.0 * t)));
    }
    return x;
}

static void snapshot (const char* path)
{
    auto vox = make (0, 10); vox->setUserName ("Voz Juan");
    auto bass = make (2, 8); bass->setUserName ("Bajo 808");
    auto kick = make (3, 9); kick->setUserName ("Bombo");
    auto gtr = make (6, 5); gtr->setUserName ("Guitarra");
    auto pno = make (7, 5); pno->setUserName ("Piano");
    const double sec = 6.0;
    Vec v = voice (-16.0, sec);
    Vec b = tones ({ 55.0, 110.0 }, -14.0, sec);
    Vec k = add (tones ({ 60.0, 72.0 }, -14.0, sec), noise (-42.0, sec, 3));
    Vec g = add (tones ({ 330.0, 494.0, 988.0, 1976.0, 2349.0 }, -24.0, sec, 0.2), noise (-52.0, sec, 9));
    Vec pi = tones ({ 220.0, 262.0, 330.0, 440.0, 660.0, 880.0, 1320.0 }, -26.0, sec, 0.5);
    std::vector<TopConstellationProcessor*> ps { vox.get(), bass.get(), kick.get(), gtr.get(), pno.get() };
    std::unique_ptr<juce::AudioProcessorEditor> ed (bass->createEditor());
    auto* e = dynamic_cast<TopConstellationEditor*> (ed.get());
    runAll (ps, { v, b, k, g, pi });
    for (int i = 0; i < 45; ++i) e->tickNow();
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File f (path); f.deleteFile(); juce::FileOutputStream fo (f); juce::PNGImageFormat().writeImageToStream (img, fo);
    std::printf ("Imagen guardada en %s\n", path);
}

// Modo --bench: 15 copias en una mezcla, mide cuanto tiempo de CPU gasta cada una
static void bench()
{
    const double sec = juce::SystemStats::getEnvironmentVariable ("BENCH_SEC", "20").getDoubleValue();
    const int roles[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 6, 7, 1 };
    std::vector<Proc> ps; std::vector<TopConstellationProcessor*> raw; std::vector<Vec> in;
    for (int t = 0; t < 15; ++t)
    {
        ps.push_back (make (roles[t], cst::defaultPriority (roles[t])));
        raw.push_back (ps.back().get());
        const double f0 = 50.0 * std::pow (1.35, t);
        in.push_back (add (tones ({ f0, f0 * 2.01, f0 * 3.02 }, -18.0, sec, t * 0.3), noise (-40.0, sec, t + 1)));
    }
    for (int round = 0; round < 2; ++round)
    {
        // cuanto se aparta cada pista en esta mezcla: la mitad del tiempo con cortes
        const auto t0 = juce::Time::getHighResolutionTicks();
        runAll (raw, in);
        const double s = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0);
        std::printf ("15 copias, %.0f s de audio estereo a 48 kHz: %.3f s de CPU -> %.2f %% de un nucleo por copia\n", sec, s, 100.0 * s / sec / 15.0);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc >= 3 && juce::String (argv[1]) == "--snapshot") { snapshot (argv[2]); return 0; }
    if (argc >= 2 && juce::String (argv[1]) == "--bench") { bench(); return 0; }

    // 1) sola: la salida es la entrada exacta, retrasada la latencia informada
    {
        auto p = make (11, 5);
        const int L = p->getLatencySamples();
        Vec x = add (noise (-20.0, 2.0, 1), tones ({ 100.0, 1000.0 }, -20.0, 2.0));
        auto y = runAll ({ p.get() }, { x })[0];
        double err = 0.0;
        for (size_t i = (size_t) L + 4096; i < x.size(); ++i) err = std::max (err, (double) std::abs (y[i] - x[i - (size_t) L]));
        report ("1) Sola: salida = entrada exacta (con latencia)", err < 1.0e-4, "latencia " + juce::String (L) + ", error " + juce::String (err, 7));
    }
    // 1b) a 96 kHz la latencia informada al DAW sigue siendo exacta (para la compensacion de FL Studio)
    {
        SR = 96000.0;
        auto p = make (11, 5);
        const int L = p->getLatencySamples();
        Vec x = add (noise (-20.0, 1.0, 1), tones ({ 100.0, 1000.0 }, -20.0, 1.0));
        auto y = runAll ({ p.get() }, { x })[0];
        double err = 0.0;
        for (size_t i = (size_t) L + 8192; i < x.size(); ++i) err = std::max (err, (double) std::abs (y[i] - x[i - (size_t) L]));
        report ("1b) A 96 kHz la latencia informada tambien es exacta", err < 1.0e-4 && L == 4096, "latencia " + juce::String (L) + ", error " + juce::String (err, 7));
        SR = 48000.0;
    }
    // 2) las copias se encuentran solas
    {
        auto a = make (0, 10), b = make (2, 8), c = make (6, 5);
        runAll ({ a.get(), b.get(), c.get() }, { noise (-30, 0.3, 1), noise (-30, 0.3, 2), noise (-30, 0.3, 3) });
        const int n = cst::Link::get().countAlive (0);
        report ("2) Tres copias se ven entre ellas", n == 3 && a->starIndex() >= 0 && a->starIndex() != b->starIndex(), juce::String (n) + " estrellas vivas");
    }
    // 3) bajo (prioridad 8) contra bombo (9) en 60 Hz: cede el bajo, el bombo queda igual
    {
        auto kick = make (3, 9), bass = make (2, 8, { { "harm", 0.0f } });
        Vec k = tones ({ 60.0 }, -12.0, 3.0), b = add (tones ({ 62.0 }, -12.0, 3.0), tones ({ 900.0 }, -40.0, 3.0));
        auto y = runAll ({ kick.get(), bass.get() }, { k, b });
        const float cb = maxCutNear (*bass, 45.0f, 90.0f), ck = maxCutAll (*kick);
        const double dk = levelAt (y[0], 60.0) - levelAt (k, 60.0), db = levelAt (y[1], 62.0) - levelAt (b, 62.0);
        report ("3) Bajo cede en 60 Hz al bombo", cb > 2.0f && db < -2.0, "corte " + dB (cb) + ", nivel " + dB (db));
        report ("   El bombo (mas importante) no se toca", ck < 0.05f && std::abs (dk) < 0.1, "corte " + dB (ck) + ", nivel " + dB (dk));
        const float c900 = maxCutNear (*bass, 700.0f, 1200.0f);
        report ("   Donde no chocan (900 Hz) el bajo queda igual", c900 < 0.3f, "corte " + dB (c900));
    }
    // 4) voz (10) y guitarra (5): la guitarra cede en 2 kHz, no en 500 Hz donde la voz no tiene nada
    {
        auto vox = make (0, 10), gtr = make (6, 5, { { "harm", 0.0f } });
        Vec v = tones ({ 2200.0 }, -18.0, 3.0), g = tones ({ 2250.0, 500.0 }, -18.0, 3.0);
        auto y = runAll ({ vox.get(), gtr.get() }, { v, g });
        const float c2k = maxCutNear (*gtr, 1800.0f, 2700.0f), c500 = maxCutNear (*gtr, 420.0f, 600.0f);
        report ("4) Guitarra cede donde tapa a la voz (2 kHz)", c2k > 2.0f, "corte " + dB (c2k));
        report ("   ...y no donde la voz no esta (500 Hz)", c500 < 0.3f, "corte " + dB (c500));
        report ("   La voz no cede ante la guitarra", maxCutAll (*vox) < 0.05f, "corte " + dB (maxCutAll (*vox)));
        // Ceder = 0 -> no se quita nada
        setP (*gtr, "give", 0.0f);
        runAll ({ vox.get(), gtr.get() }, { v, g });
        report ("   Ceder 0 %: la guitarra no cede", maxCutAll (*gtr) < 0.05f, "corte " + dB (maxCutAll (*gtr)));
    }
    // 4b) Liberacion: cuando el choque termina, una liberacion larga devuelve la pista despacio
    {
        auto relAfter = [] (float releaseMs)
        {
            auto vox = make (0, 10), gtr = make (6, 5, { { "harm", 0.0f }, { "release", releaseMs } });
            Vec v = tones ({ 2200.0 }, -18.0, 2.0), g = tones ({ 2250.0 }, -18.0, 2.4);
            v.resize (g.size(), 0.0);                 // la voz se calla a los 2 s
            runAll ({ vox.get(), gtr.get() }, { v, g });
            return maxCutNear (*gtr, 1800.0f, 2700.0f);
        };
        const float fast = relAfter (60.0f), slow = relAfter (1500.0f);
        report ("4b) Liberacion corta suelta rapido; larga, despacio", fast < 0.3f && slow > 1.0f, "0,4 s despues: corta " + dB (fast) + ", larga " + dB (slow));
    }
    // 5) la zona del otro importa: el bajo no se aparta en 2 kHz para el bombo (su golpe esta en 3 kHz, no aqui)
    //    pero la guitarra si se aparta en 2 kHz para la voz (es el centro de la voz)
    {
        auto kick = make (3, 9), bass = make (2, 8, { { "harm", 0.0f } });
        Vec k = tones ({ 400.0 }, -20.0, 3.0), b = tones ({ 410.0 }, -20.0, 3.0);
        runAll ({ kick.get(), bass.get() }, { k, b });
        auto vox = make (0, 10), gtr = make (6, 5, { { "harm", 0.0f } });
        Vec v = tones ({ 400.0 }, -20.0, 3.0), g = tones ({ 410.0 }, -20.0, 3.0);
        runAll ({ vox.get(), gtr.get() }, { v, g });
        const float cb = maxCutNear (*bass, 330.0f, 500.0f), cg = maxCutNear (*gtr, 330.0f, 500.0f);
        report ("5) Fuera de la zona del otro se cede menos", cb < cg * 0.6f, "bajo->bombo " + dB (cb) + ", guitarra->voz " + dB (cg));
    }
    // 6) misma prioridad: cede la que suena mas fuerte en esa banda, y a medias
    {
        auto a = make (7, 5, { { "harm", 0.0f } }), b = make (6, 5, { { "harm", 0.0f } });
        Vec xa = tones ({ 1000.0 }, -14.0, 3.0), xb = tones ({ 1040.0 }, -22.0, 3.0);
        runAll ({ a.get(), b.get() }, { xa, xb });
        const float ca = maxCutNear (*a, 800.0f, 1300.0f), cbb = maxCutNear (*b, 800.0f, 1300.0f);
        report ("6) Misma prioridad: cede la mas fuerte", ca > 0.8f && cbb < 0.1f, "fuerte " + dB (ca) + ", suave " + dB (cbb));
        auto c = make (7, 4, { { "harm", 0.0f } });
        runAll ({ c.get(), b.get() }, { xa, xb });
        report ("   ...y menos que si fuera menos importante", ca < maxCutNear (*c, 800.0f, 1300.0f), "igual " + dB (ca) + ", menor " + dB (maxCutNear (*c, 800.0f, 1300.0f)));
    }
    // 7) constelaciones distintas no se ven
    {
        auto vox = make (0, 10, { { "group", 1.0f } }), gtr = make (6, 5, { { "group", 2.0f } });
        Vec v = tones ({ 2200.0 }, -18.0, 2.0), g = tones ({ 2250.0 }, -18.0, 2.0);
        runAll ({ vox.get(), gtr.get() }, { v, g });
        report ("7) Constelaciones distintas no interactuan", maxCutAll (*gtr) < 0.05f, "corte " + dB (maxCutAll (*gtr)));
        setP (*gtr, "group", 1.0f);
        runAll ({ vox.get(), gtr.get() }, { v, g });
        report ("   En la misma constelacion si", maxCutAll (*gtr) > 2.0f, "corte " + dB (maxCutAll (*gtr)));
    }
    // 8) si la otra copia se cierra, la pista recupera todo
    {
        auto gtr = make (6, 5, { { "harm", 0.0f }, { "release", 60.0f } });
        Vec g = tones ({ 2250.0 }, -18.0, 2.0);
        {
            auto vox = make (0, 10);
            runAll ({ vox.get(), gtr.get() }, { tones ({ 2200.0 }, -18.0, 2.0), g });
        }
        const float before = maxCutAll (*gtr);
        runAll ({ gtr.get() }, { g });
        report ("8) Al cerrar la voz, la guitarra vuelve a sonar completa", before > 2.0f && maxCutAll (*gtr) < 0.05f, dB (before) + " -> " + dB (maxCutAll (*gtr)));
        // una copia que deja de procesar (pista congelada) deja de contar al pasar el tiempo
        auto vox2 = make (0, 10);
        runAll ({ vox2.get(), gtr.get() }, { tones ({ 2200.0 }, -18.0, 2.0), g });
        std::this_thread::sleep_for (std::chrono::milliseconds (cst::staleMs + 150));
        runAll ({ gtr.get() }, { g });
        report ("   Una copia que deja de procesar deja de contar", maxCutAll (*gtr) < 0.05f, "corte " + dB (maxCutAll (*gtr)));
    }
    // 9) relleno armonico: donde el bajo cede en 70 Hz aparecen 140 y 210 Hz suaves; sin relleno no aparecen
    {
        auto run9 = [] (float harm, float colour)
        {
            auto kick = make (3, 9), bass = make (2, 8, { { "harm", harm }, { "colour", colour } });
            Vec k = tones ({ 70.0 }, -12.0, 3.0), b = tones ({ 70.0 }, -12.0, 3.0, 0.4);
            auto y = runAll ({ kick.get(), bass.get() }, { k, b });
            return std::array<double, 4> { levelAt (y[1], 70.0), levelAt (y[1], 140.0), levelAt (y[1], 210.0), levelAt (b, 70.0) };
        };
        const auto off = run9 (0.0f, 35.0f), on = run9 (40.0f, 35.0f), warm = run9 (100.0f, 0.0f), bright = run9 (100.0f, 100.0f), subtle = run9 (10.0f, 35.0f);
        report ("9) Sin relleno: no hay armonicos nuevos", off[1] < -70.0 && off[2] < -70.0, "140 Hz " + dB (off[1]) + ", 210 Hz " + dB (off[2]));
        report ("   Con relleno: aparecen 2o y 3o armonico", on[1] > -50.0 && on[2] > -55.0, "140 Hz " + dB (on[1]) + ", 210 Hz " + dB (on[2]));
        const double removed = on[3] - on[0];
        report ("   Son sutiles (mas bajos que la nota que se quito)", on[1] < on[3] - 12.0 && removed > 2.0, "quitado " + dB (removed) + ", 2o " + dB (on[1] - on[3]) + " de la nota");
        report ("   La fundamental no cambia por el relleno", std::abs (on[0] - off[0]) < 0.5, dB (on[0] - off[0]));
        report ("   Relleno al 10 %: muy sutil (unos 12 dB menos que al 40 %)", subtle[1] > -75.0 && on[1] - subtle[1] > 9.0 && on[1] - subtle[1] < 15.0,
                "2o " + dB (subtle[1] - subtle[3]) + " de la nota");
        report ("   Color calido = mas pares; brillante = mas impares", warm[1] - warm[2] > 3.0 && bright[2] - bright[1] > 3.0,
                "calido 2o-3o " + dB (warm[1] - warm[2]) + ", brillante 3o-2o " + dB (bright[2] - bright[1]));
    }
    // 10) Escuchar: lo que se quita / solo armonicos
    {
        auto kick = make (3, 9), bass = make (2, 8, { { "listen", 1.0f }, { "harm", 0.0f } });
        Vec k = tones ({ 70.0 }, -12.0, 3.0), b = add (tones ({ 70.0 }, -12.0, 3.0, 0.4), tones ({ 1500.0 }, -20.0, 3.0));
        auto y = runAll ({ kick.get(), bass.get() }, { k, b });
        report ("10) Escuchar lo que se quita: solo la zona del choque", levelAt (y[1], 70.0) > -30.0 && levelAt (y[1], 1500.0) < -60.0,
                "70 Hz " + dB (levelAt (y[1], 70.0)) + ", 1500 Hz " + dB (levelAt (y[1], 1500.0)));
        setP (*bass, "listen", 2.0f); setP (*bass, "harm", 100.0f);
        y = runAll ({ kick.get(), bass.get() }, { k, b });
        report ("    Solo armonicos: sin la pista, solo el relleno", levelAt (y[1], 70.0) < -45.0 && levelAt (y[1], 140.0) > -45.0 && levelAt (y[1], 1500.0) < -60.0,
                "70 Hz " + dB (levelAt (y[1], 70.0)) + ", 140 Hz " + dB (levelAt (y[1], 140.0)));
    }
    // 11) apagado / bypass: no cede, pero las demas lo siguen respetando
    {
        auto vox = make (0, 10), gtr = make (6, 5, { { "power", 0.0f } });
        Vec v = tones ({ 2200.0 }, -18.0, 2.0), g = tones ({ 2250.0 }, -18.0, 2.0);
        runAll ({ vox.get(), gtr.get() }, { v, g });
        report ("11) Apagado: no cede", maxCutAll (*gtr) < 0.01f, "corte " + dB (maxCutAll (*gtr)));
        setP (*gtr, "power", 1.0f);
        runAll ({ vox.get(), gtr.get() }, { v, g }, { true, false });
        report ("    Voz en bypass: la guitarra igual le abre espacio", maxCutAll (*gtr) > 2.0f, "corte " + dB (maxCutAll (*gtr)));
    }
    // 12) mono
    {
        auto vox = make (0, 10, {}, true), gtr = make (6, 5, { { "harm", 0.0f } }, true);
        Vec v = tones ({ 2200.0 }, -18.0, 2.0), g = tones ({ 2250.0, 500.0 }, -18.0, 2.0);
        auto y = runAll ({ vox.get(), gtr.get() }, { v, g });
        report ("12) Funciona en pistas mono", maxCutNear (*gtr, 1800.0f, 2700.0f) > 2.0f && std::isfinite (y[1][y[1].size() / 2]), "corte " + dB (maxCutNear (*gtr, 1800.0f, 2700.0f)));
    }
    // 13) rol, presets y estado
    {
        auto p = make (11, 5);
        p->setRoleWithPriority (3);
        report ("13) Elegir rol pone su prioridad tipica", p->role() == 3 && (int) p->apvts.getRawParameterValue ("priority")->load() == 9,
                "rol " + juce::String (p->role()) + ", prioridad " + juce::String ((int) p->apvts.getRawParameterValue ("priority")->load()));
        p->setCurrentProgram (3);
        report ("    Un preset no cambia rol ni prioridad", p->role() == 3 && (int) p->apvts.getRawParameterValue ("priority")->load() == 9
                && std::abs (p->apvts.getRawParameterValue ("give")->load() - 100.0f) < 0.01f, p->getProgramName (3));
        p->setUserName ("Bombo Pava");
        setP (*p, "group", 4.0f);
        juce::MemoryBlock mb; p->getStateInformation (mb);
        auto q = make (11, 5);
        q->setStateInformation (mb.getData(), (int) mb.getSize());
        report ("    Guarda y recupera nombre, rol y constelacion", q->displayName() == "Bombo Pava" && q->role() == 3
                && (int) q->apvts.getRawParameterValue ("group")->load() == 4 && cst::Link::get().star (q->starIndex()).getName() == "Bombo Pava", q->displayName());
        report ("    Sin nombre usa el del rol", make (2, 8)->displayName() == "Bajo / 808", make (2, 8)->displayName());
    }
    // 14) mas de 32 copias: las de sobra funcionan solas, sin fallar
    {
        std::vector<Proc> many;
        for (int i = 0; i < cst::maxStars + 3; ++i) many.push_back (std::make_unique<TopConstellationProcessor>());
        int lonely = 0;
        for (auto& m : many) if (m->starIndex() < 0) ++lonely;
        auto& last = *many.back();
        last.setRateAndBufferSizeDetails (SR, BS); last.prepareToPlay (SR, BS);
        Vec x = noise (-20.0, 0.5, 4);
        auto y = runAll ({ &last }, { x });
        report ("14) Copias de sobra funcionan solas", lonely >= 3 && std::isfinite (y[0][1000]), juce::String (lonely) + " sin puesto");
        many.clear();
        auto fresh = make (0, 10);
        report ("    Al cerrarse, los puestos se liberan", fresh->starIndex() >= 0, "puesto " + juce::String (fresh->starIndex()));
    }
    // 15) interfaz
    {
        auto vox = make (0, 10), gtr = make (6, 5);
        runAll ({ vox.get(), gtr.get() }, { tones ({ 2200.0 }, -18.0, 1.0), tones ({ 2250.0 }, -18.0, 1.0) });
        std::unique_ptr<juce::AudioProcessorEditor> ed (gtr->createEditor());
        auto* e = dynamic_cast<TopConstellationEditor*> (ed.get());
        for (int i = 0; i < 5; ++i) e->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        report ("15) La interfaz se dibuja", img.isValid() && ed->getWidth() > 600, juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight()));
    }

    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODO OK" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
