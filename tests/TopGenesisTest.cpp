// Prueba offline de Top Genesis: la IA entiende las frases, cada sonido de fábrica suena limpio,
// el arpegio cae en el tiempo, la afinación es correcta y el consumo de CPU es razonable.
//   TopGenesisTest                     -> pruebas
//   TopGenesisTest --snapshot a.png [n] -> foto de la interfaz (sonido de fábrica n)
#include <juce_audio_processors/juce_audio_processors.h>
#include "TopGenesisProcessor.h"
#include "TopGenesisEditor.h"
#include "GenesisListen.h"
#include "TopGenesisOido.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <functional>

static int fails = 0;
static void report (bool ok, const juce::String& what)
{
    std::printf ("%s  %s\n", ok ? "OK   " : "FALLO", what.toRawUTF8());
    if (! ok) ++fails;
}

struct FakeHead : juce::AudioPlayHead
{
    double bpm = 120.0, ppq = 0.0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing);
        p.setTimeSignature (TimeSignature { 4, 4 });
        return p;
    }
};

static constexpr double kSr = 48000.0;
static constexpr int kBlock = 512;

static void setP (TopGenesisProcessor& p, const char* id, float v)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

// toca notas y devuelve el audio (mono = L+R)/2
static std::vector<float> render (TopGenesisProcessor& p, FakeHead& head, const std::vector<int>& notes, double seconds, double holdSeconds, int vel = 100, bool energy = false)
{
    p.setPlayHead (&head);
    p.prepareToPlay (kSr, kBlock);
    juce::AudioBuffer<float> buf (2, kBlock);
    std::vector<float> out;
    const int total = (int) (seconds * kSr), hold = (int) (holdSeconds * kSr);
    head.ppq = 0.0;
    for (int pos = 0; pos < total; pos += kBlock)
    {
        juce::MidiBuffer m;
        if (pos == 0) for (int n : notes) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) vel), 0);
        if (pos <= hold && hold < pos + kBlock) for (int n : notes) m.addEvent (juce::MidiMessage::noteOff (1, n), hold - pos);
        buf.clear();
        p.processBlock (buf, m);
        for (int i = 0; i < kBlock; ++i)
        {
            const float l = buf.getSample (0, i), r = buf.getSample (1, i);
            // energy: la energia estereo (lo que se oye en los dos altavoces), sin perder lo que esta abierto a los lados
            out.push_back (energy ? std::sqrt (0.5f * (l * l + r * r)) * (l + r >= 0 ? 1.0f : -1.0f) : 0.5f * (l + r));
        }
        head.ppq += kBlock / kSr * head.bpm / 60.0;
    }
    return out;
}

static float peakOf (const std::vector<float>& x) { float m = 0; for (float v : x) m = std::max (m, std::abs (v)); return m; }
static float rmsDb (const std::vector<float>& x, size_t a, size_t b)
{
    double s = 0; b = std::min (b, x.size()); if (b <= a) return -200.0f;
    for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i];
    return (float) (10.0 * std::log10 (s / (double) (b - a) + 1e-20));
}
// energia de los golpes: promedio del 25 % de ventanas de 100 ms mas fuertes (justo para arpegios y pads)
static float punchDb (const std::vector<float>& x, size_t n)
{
    std::vector<double> e; n = std::min (n, x.size());
    for (size_t a = 0; a + 4800 <= n; a += 4800) { double s = 0; for (size_t i = a; i < a + 4800; ++i) s += (double) x[i] * x[i]; e.push_back (s / 4800.0); }
    std::sort (e.begin(), e.end(), std::greater<double>());
    // ventanas mas fuertes (un cuarto), sin contar las que estan 20 dB por debajo de la mas fuerte (silencio tras un golpe)
    size_t top = std::max<size_t> (1, e.size() / 4); while (top > 1 && e[top - 1] < e[0] * 0.01) --top;
    double s = 0; for (size_t i = 0; i < top; ++i) s += e[i];
    return (float) (10.0 * std::log10 (s / (double) top + 1e-20));
}
static bool finite (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }

// frecuencia por autocorrelación normalizada (busca el primer pico fuerte)
static double pitchOf (const std::vector<float>& x, size_t start, size_t len, double fmin, double fmax)
{
    const int lo = (int) (kSr / fmax), hi = (int) (kSr / fmin);
    std::vector<double> r ((size_t) hi + 2, 0.0);
    for (int lag = lo - 1; lag <= hi + 1; ++lag)
    {
        double s = 0, e1 = 0, e2 = 0;
        for (size_t i = 0; i < len; ++i) { const double a = x[start + i], b = x[start + i + (size_t) lag]; s += a * b; e1 += a * a; e2 += b * b; }
        r[(size_t) lag] = s / std::sqrt (e1 * e2 + 1e-20);
    }
    int best = lo; double bv = -2;
    for (int lag = lo; lag <= hi; ++lag) if (r[(size_t) lag] > bv) { bv = r[(size_t) lag]; best = lag; }
    // el primer pico que llega al 90 % del mejor (evita el doble periodo)
    for (int lag = lo; lag <= hi; ++lag)
        if (r[(size_t) lag] >= 0.9 * bv && r[(size_t) lag] >= r[(size_t) lag - 1] && r[(size_t) lag] >= r[(size_t) lag + 1]) { best = lag; break; }
    const double a = r[(size_t) best - 1], b = r[(size_t) best], c = r[(size_t) best + 1];
    const double d = 0.5 * (a - c) / (a - 2 * b + c + 1e-20);
    return kSr / ((double) best + d);
}

static double cents (double f, double ref) { return 1200.0 * std::log2 (f / ref); }

static void cleanSound (TopGenesisProcessor& p)
{
    p.setCurrentProgram (0);
    setP (p, "reverb", 0); setP (p, "delay", 0); setP (p, "chorus", 0); setP (p, "drive", 0);
    setP (p, "lfoDepth", 0); setP (p, "pitchAmt", 0); setP (p, "unison", 1); setP (p, "detune", 0); setP (p, "sub", 0); setP (p, "noise", 0);
    setP (p, "arpOn", 0); setP (p, "chord", 0); setP (p, "octave", 0); setP (p, "mix2", 0);
}

//==============================================================================
static void testAi()
{
    using namespace gen::ai;
    struct Case { const char* text; int genre, role, engine, arpOn, pattern; };
    const Case cases[] {
        // estilos de trap y primos (investigados para el banco)
        { "piano oscuro de detroit",            gDetroit,   rPiano, gen::kPiano, 1, gen::pDetroit },
        { "flauta triste de trap de atlanta",   gAtlanta,   rFlute, -1,          0, -1 },
        { "campana de atlanta",                 gAtlanta,   rBell,  gen::kFM,    1, gen::pTrap },
        { "808 deslizado de detroit",           gDetroit,   rBass808, -1,        0, -1 },
        { "cencerro de phonk",                  gPhonk,     rCowbell, -1,        0, -1 },
        { "sitar de drill uk",                  gDrill,     rSitar, gen::kString, 1, gen::pDrill },
        { "vocal chop jersey club",             gJersey,    rVox,   -1,          1, gen::pJersey },
        { "xilofono plugg",                     gPlugg,     rMarimba, gen::kFM,  1, gen::pPlugg },
        { "pluggnb piano electrico",            gPluggnb,   rEPiano, gen::kFM,   0, -1 },
        { "lead rage euforico",                 gRage,      rLead,  -1,          0, -1 },
        { "arpa soñadora",                      -1,         rHarp,  gen::kString, 1, -1 },
        // las frases de juan, tal cual las escribió
        { "arpegios para reggeaton",            gReggaeton, rArp,   -1,          1, gen::pDembow },
        { "uno arpegios para trap",             gTrap,      rArp,   -1,          1, gen::pTrap },
        { "un piano para salsa",                gSalsa,     rPiano, gen::kPiano, 1, gen::pMontuno },
        { "piano para merengue",                gMerengue,  rPiano, gen::kPiano, 1, gen::pMerengue },
        { "piano para regge",                   gReggae,    rPiano, gen::kPiano, 1, gen::pSkank },
        { "organo para reggae",                 gReggae,    rOrgan, -1,          1, gen::pSkank },
        { "808 con slides para trap",           gTrap,      rBass808, -1,        0, -1 },
        { "campana oscura para trap",           gTrap,      rBell,  gen::kFM,    -1, -1 },
        { "requinto de bachata",                gBachata,   rGuitar, gen::kString, 1, gen::pBachata },
        { "rhodes de rnb calido",               gRnb,       rEPiano, gen::kFM,   -1, -1 },
        { "Arpegio OSCURO para Reguetón!!",     gReggaeton, rArp,   -1,          1, gen::pDembow },
        { "pad cosmico sonador muy ancho",      -1,         rPad,   gen::kAnalog, 0, -1 },
        { "marimba afrobeat",                   gAfro,      rMarimba, gen::kFM,  -1, -1 },
        { "acordeon de merengue tipico",        gMerengue,  rAccordion, -1,      -1, -1 },
        { "pinao para slasa",                   gSalsa,     rPiano, gen::kPiano, 1, gen::pMontuno },  // con faltas
    };
    for (auto& c : cases)
    {
        const auto r = interpret (c.text);
        bool ok = r.gotSomething;
        if (c.genre >= 0) ok = ok && r.genre == c.genre;
        if (c.role >= 0) ok = ok && r.role == c.role;
        if (c.engine >= 0) ok = ok && (int) r.patch.get ("engine") == c.engine;
        if (c.arpOn >= 0) ok = ok && (r.patch.get ("arpOn") > 0.5f) == (c.arpOn == 1);
        if (c.pattern >= 0) ok = ok && (int) r.patch.get ("arpPattern") == c.pattern;
        report (ok, juce::String ("IA: \"") + juce::String::fromUTF8 (c.text) + "\" -> genero " + juce::String (r.genre) + ", rol " + juce::String (r.role)
                    + ", motor " + juce::String ((int) r.patch.get ("engine")) + ", arp " + juce::String ((int) r.patch.get ("arpOn")) + "/" + juce::String ((int) r.patch.get ("arpPattern"))
                    + "  | " + juce::String::fromUTF8 (r.made.c_str()));
    }
    {
        const auto r = interpret ("xqzw blorf");
        report (! r.gotSomething && r.understood.size() > 0, "IA: texto sin sentido no rompe nada y lo dice");
    }
    {
        const auto a = interpret ("arpegio oscuro para reggaeton", 0), b = interpret ("arpegio oscuro para reggaeton", 1);
        int diff = 0; for (auto& kv : a.patch.v) if (std::abs (kv.second - b.patch.get (kv.first)) > 1e-4f) ++diff;
        report (diff > 0 && (int) b.patch.get ("arpPattern") == (int) a.patch.get ("arpPattern"), "IA: OTRA VERSION cambia detalles (" + juce::String (diff) + " parametros) y mantiene el genero");
    }
    {
        const auto a = interpret ("piano para salsa"), b = interpret ("piano oscuro para salsa"), c = interpret ("piano brillante para salsa");
        report (b.patch.get ("cutoff") < a.patch.get ("cutoff") && (c.patch.get ("cutoff") > a.patch.get ("cutoff") || c.patch.get ("timbre") > a.patch.get ("timbre")), "IA: oscuro baja el brillo y brillante lo sube");
        const auto d = interpret ("piano para salsa sin arpegio");
        report (d.patch.get ("arpOn") < 0.5f, "IA: 'sin arpegio' apaga el arpegio");
    }
}

//==============================================================================
static void testPresets()
{
    TopGenesisProcessor p; FakeHead head;
    float lo = 1000, hi = -1000;
    for (int i = 1; i < p.getNumPrograms(); ++i)
    {
        p.setCurrentProgram (i);
        const bool arp = p.apvts.getRawParameterValue ("arpOn")->load() > 0.5f;
        const bool mono = p.apvts.getRawParameterValue ("mono")->load() > 0.5f;
        // se toca como lo mide la IA al nivelar: arpegio con una nota, mono con una nota grave, lo demas con un acorde
        const auto x = arp ? render (p, head, { 57 }, 3.0, 2.0, 100, true) : mono ? render (p, head, { 45 }, 3.0, 1.2, 100, true) : render (p, head, { 48, 60, 64, 67 }, 3.0, 1.2, 100, true);
        const float pk = peakOf (x), r = punchDb (x, (size_t) (1.6 * kSr));
        const float tail = rmsDb (x, x.size() - 4800, x.size());
        lo = std::min (lo, r); hi = std::max (hi, r);
        report (finite (x) && pk > 0.03f && pk <= 1.0f && r > -40.0f, "Sonido " + juce::String (i) + " " + p.getProgramName (i) + ": pico " + juce::String (pk, 2)
                + ", nivel " + juce::String (r, 1) + " dB, nivel IA " + juce::String (p.apvts.getRawParameterValue ("trim")->load(), 1) + " dB, cola " + juce::String (tail, 0) + " dB");
    }
    report (hi - lo < 8.0f, "Sonidos de fabrica parejos de volumen (diferencia " + juce::String (hi - lo, 1) + " dB)");
}

//==============================================================================
static void testBank()
{
    int n = 0; const auto* b = gen::bank (n);
    report (n >= 200, "Banco de fabrica: " + juce::String (n) + " sonidos");
    juce::StringArray names, cats; int notUnderstood = 0, dup = 0;
    std::vector<gen::ai::Patch> patches;
    for (int i = 1; i < n; ++i)
    {
        const auto r = gen::ai::interpret (b[i].text, (uint32_t) b[i].var);
        if (! r.gotSomething) { ++notUnderstood; std::printf ("   la IA no entiende: %s\n", b[i].text); }
        if (names.contains (juce::String::fromUTF8 (b[i].name))) { ++dup; std::printf ("   nombre repetido: %s\n", b[i].name); }
        names.add (juce::String::fromUTF8 (b[i].name)); cats.addIfNotAlreadyThere (juce::String::fromUTF8 (b[i].cat));
        for (size_t k = 0; k < patches.size(); ++k)
        {
            bool same = true; for (auto& kv : r.patch.v) if (std::abs (kv.second - patches[k].get (kv.first)) > 1e-5f) { same = false; break; }
            if (same) { ++dup; std::printf ("   sonido igual a otro: %s = %s\n", b[i].name, b[k + 1].name); }
        }
        patches.push_back (r.patch);
        if (std::getenv ("TG_VERBOSE")) std::printf ("   %-34s | %s | %s\n", b[i].name, r.understood.c_str(), r.made.c_str());
    }
    report (notUnderstood == 0, "La IA entiende todas las descripciones del banco");
    report (dup == 0, "Ningun sonido ni nombre repetido (" + juce::String (cats.size()) + " categorias)");
}

//==============================================================================
static std::vector<int> onsets (const std::vector<float>& x)
{
    // envolvente rápida y detección de subidas
    std::vector<int> on; float env = 0, slow = 0; int last = -100000;
    for (int i = 0; i < (int) x.size(); ++i)
    {
        const float a = std::abs (x[(size_t) i]);
        env = std::max (a, env * 0.995f); slow += (env - slow) * 0.002f;
        if (env > 0.02f && env > slow * 2.0f && i - last > 1200) { on.push_back (i); last = i; }
    }
    return on;
}

static void testArp()
{
    TopGenesisProcessor p; FakeHead head;
    cleanSound (p);
    setP (p, "engine", gen::kAnalog); setP (p, "wave1", gen::kSaw);
    setP (p, "aA", 0.001f); setP (p, "aD", 0.04f); setP (p, "aS", 0.0f); setP (p, "aR", 0.01f);
    setP (p, "arpOn", 1); setP (p, "arpPattern", gen::pFree); setP (p, "arpRate", 3); setP (p, "arpSwing", 0); setP (p, "arpGate", 0.3f);
    setP (p, "chord", 2);
    {
        head.bpm = 120;
        const auto x = render (p, head, { 60 }, 2.0, 2.0);
        const auto on = onsets (x);
        // 1/16 a 120 bpm = 6000 muestras: 16 golpes en 2 s, alineados a la rejilla
        double err = 0; for (size_t i = 0; i < on.size(); ++i) err = std::max (err, std::abs ((double) on[i] - 6000.0 * std::round (on[i] / 6000.0)));
        report (on.size() >= 15 && on.size() <= 17 && err < 200, "Arpegio 1/16 a 120 bpm: " + juce::String ((int) on.size()) + " golpes en 2 s, desvio max " + juce::String (err / kSr * 1000.0, 1) + " ms");
    }
    {
        head.bpm = 90; setP (p, "arpRate", 1);
        const auto x = render (p, head, { 60 }, 2.0, 2.0);
        const auto on = onsets (x);
        // 1/8 a 90 bpm = 16000 muestras: 6 golpes en 2 s
        report (on.size() >= 6 && on.size() <= 7, "Arpegio 1/8 a 90 bpm sigue el tempo: " + juce::String ((int) on.size()) + " golpes en 2 s");
    }
    {
        head.bpm = 100; setP (p, "arpRate", 3); setP (p, "arpPattern", gen::pDembow);
        const auto x = render (p, head, { 60 }, 2.4, 2.4);
        const auto on = onsets (x);
        // dembow: golpes en 0, 3, 6, 8, 11, 14, 15 de cada 16 semicorcheas (a 100 bpm una semicorchea = 7200)
        const int expect[] { 0, 3, 6, 8, 11, 14, 15 };
        int hits = 0;
        for (int e : expect) for (int o : on) if (std::abs (o - e * 7200) < 400) { ++hits; break; }
        report (hits >= 6, "Patron dembow 3+3+2 en su sitio: " + juce::String (hits) + " de 7 golpes del compas");
    }
    {
        // sin tempo del host (FL parado): sigue sonando con su propio reloj
        head.bpm = 120; head.playing = false; setP (p, "arpPattern", gen::pFree);
        const auto x = render (p, head, { 60 }, 1.0, 1.0);
        report (onsets (x).size() >= 6, "Arpegio funciona con el transporte parado");
        head.playing = true;
    }
}

//==============================================================================
static void testTuning()
{
    TopGenesisProcessor p; FakeHead head; head.playing = false;
    struct E { int engine; const char* name; };
    const E es[] { { gen::kAnalog, "analogico" }, { gen::kFM, "FM" }, { gen::kPiano, "piano" }, { gen::kString, "cuerda" } };
    for (auto& e : es)
        for (int note : { 45, 57, 69, 81 })
        {
            cleanSound (p);
            setP (p, "engine", e.engine); setP (p, "wave1", gen::kTri); setP (p, "fmRatio", 1);
            setP (p, "cutoff", 20000); setP (p, "fenv", 0); setP (p, "aA", 0.001f); setP (p, "aS", 1.0f); setP (p, "aD", 1.0f);
            setP (p, "body", 0.6f); setP (p, "timbre", 0.3f);
            const auto x = render (p, head, { note }, 0.6, 0.6);
            const double ref = 440.0 * std::pow (2.0, (note - 69) / 12.0);
            const double f = pitchOf (x, (size_t) (0.15 * kSr), 4096, ref * 0.7, ref * 1.4);
            const double c = cents (f, ref);
            // el piano real está un poco estirado arriba por la inarmonía: se acepta más margen
            const double tol = e.engine == gen::kPiano ? 12.0 : 6.0;
            report (std::abs (c) < tol, juce::String ("Afinacion ") + e.name + " nota " + juce::String (note) + ": " + juce::String (f, 2) + " Hz (" + juce::String (c, 1) + " cents)");
        }
}

//==============================================================================
static void testCpu()
{
    TopGenesisProcessor p; FakeHead head; head.playing = false;
    auto find = [&p] (const char* name) { for (int i = 0; i < p.getNumPrograms(); ++i) if (p.getProgramName (i) == juce::String::fromUTF8 (name)) return i; return 1; };
    for (int prog : { find ("Salsa · piano montuno"), find ("R&B · piano eléctrico cálido"), find ("Galaxia · pad cósmico"), find ("Coro épico"), find ("Riser épico") })
    {
        p.setCurrentProgram (prog);
        setP (p, "arpOn", 0);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        const auto x = render (p, head, { 48, 52, 55, 60, 64, 67, 71, 74 }, 10.0, 8.0);
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        const double load = ms / 10000.0 * 100.0;
        report (finite (x) && load < 25.0, "CPU " + p.getProgramName (prog) + " con 8 notas: " + juce::String (load, 1) + " % de un nucleo");
    }
}

//==============================================================================
static void testState()
{
    TopGenesisProcessor a;
    a.create ("piano para merengue", false);
    juce::MemoryBlock mb; a.getStateInformation (mb);
    TopGenesisProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
    report (b.lastAi().text == "piano para merengue" && b.isCustom() && (int) b.apvts.getRawParameterValue ("arpPattern")->load() == gen::pMerengue,
            "Guarda y recupera el sonido creado y lo que dijo la IA");
}


//==============================================================================
// El oido: canciones de prueba hechas aqui (acordes de piano, un beat de trap) y lo que entiende de ellas
static double midiHz (double n) { return 440.0 * std::pow (2.0, (n - 69.0) / 12.0); }
static void addTone (std::vector<float>& x, double t0, double dur, double hz, float amp, int harm, float decay)
{
    const int a = (int) (t0 * kSr), n = (int) (dur * kSr);
    for (int i = 0; i < n && a + i < (int) x.size(); ++i)
    {
        const double t = i / kSr; float v = 0;
        for (int h = 1; h <= harm; ++h) v += (float) (std::sin (juce::MathConstants<double>::twoPi * hz * h * t) / h);
        const float env = std::exp (-decay * (float) t) * std::min (1.0f, (float) i / 96.0f) * std::min (1.0f, (float) (n - i) / 480.0f);
        x[(size_t) (a + i)] += amp * env * v;
    }
}
static std::vector<float> songChords (bool roots, double seconds = 16.0)
{
    std::vector<float> x ((size_t) (seconds * kSr), 0.0f);
    const int ch[4][3] { { 57, 60, 64 }, { 57, 62, 65 }, { 56, 59, 64 }, { 57, 60, 64 } };   // Am Dm E Am
    const int rt[4] { 45, 38, 40, 45 };
    for (double t = 0; t + 2.0 <= seconds + 1e-9; t += 2.0)
    {
        const int k = ((int) std::lround (t / 2.0)) % 4;
        for (int b = 0; b < 4; ++b) for (int n : ch[k]) addTone (x, t + b * 0.5, 0.5, midiHz (n), 0.08f, 6, 2.5f);
        if (roots) addTone (x, t, 2.0, midiHz (rt[k]), 0.12f, 4, 0.8f);
    }
    return x;
}
static std::vector<float> songBeat (double bpm, double seconds = 16.0)
{
    std::vector<float> x ((size_t) (seconds * kSr), 0.0f);
    juce::Random rnd (99);
    const double beat = 60.0 / bpm;
    const int bass[4] { 33, 38, 40, 33 };   // La, Re, Mi, La (808)
    for (int b = 0; b * beat < seconds; ++b)
    {
        const double t = b * beat;
        if (b % 4 == 0) addTone (x, t, beat * 4 * 0.95, midiHz (bass[(b / 4) % 4]), 0.35f, 2, 0.4f);
        if (b % 2 == 0) { const int a = (int) (t * kSr); for (int i = 0; i < 6000 && a + i < (int) x.size(); ++i) { const double tt = i / kSr; const double f = 50 + 100 * std::exp (-tt * 40); x[(size_t) (a + i)] += 0.5f * (float) (std::exp (-tt * 12) * std::sin (juce::MathConstants<double>::twoPi * f * tt)); } }
        if (b % 2 == 1) { const int a = (int) (t * kSr); float prev = 0; for (int i = 0; i < 7000 && a + i < (int) x.size(); ++i) { const float nz = rnd.nextFloat() * 2 - 1; x[(size_t) (a + i)] += 0.25f * std::exp (-(float) i / 2500.0f) * (nz - prev); prev = nz; } }
        for (int h = 0; h < 2; ++h) { const int a = (int) ((t + h * beat * 0.5) * kSr); float prev = 0; for (int i = 0; i < 1500 && a + i < (int) x.size(); ++i) { const float nz = rnd.nextFloat() * 2 - 1; x[(size_t) (a + i)] += 0.12f * std::exp (-(float) i / 300.0f) * (nz - prev); prev = nz; } }
    }
    return x;
}
static gen::listen::Reading hear (const std::vector<float>& x, bool estimateTempo = true)
{
    gen::listen::Analyzer a; a.prepare (kSr);
    for (size_t i = 0; i < x.size(); i += 4096) a.push (x.data() + i, (int) std::min<size_t> (4096, x.size() - i));
    auto s = a.summary();
    if (estimateTempo) s.bpm = a.estimateTempo();
    return gen::listen::read (s);
}
static juce::String describe (const gen::listen::Reading& r)
{
    using namespace gen::listen;
    juce::String g; for (int i = 0; i < 3 && i < (int) r.genres.size(); ++i) g << juce::String::fromUTF8 (gen::ai::genreName (r.genres[(size_t) i].first)) << " ";
    return juce::String::fromUTF8 (keyName (r).c_str()) + " conf " + juce::String (r.keyConf, 2) + ", " + juce::String (r.bpm, 1) + " bpm, zonas " + juce::String (r.groupDiff[0], 1) + "/" + juce::String (r.groupDiff[1], 1) + "/" + juce::String (r.groupDiff[2], 1)
         + " dB, vacios " + (r.lowGap ? "G" : "-") + (r.midGap ? "M" : "-") + (r.highGap ? "A" : "-") + ", brillo " + juce::String (juce::roundToInt (r.centroid)) + " Hz, golpes/s " + juce::String (r.onsetRate, 1) + ", estilo: " + g;
}
static void testListen()
{
    using namespace gen::listen;
    const bool verbose = std::getenv ("TG_VERBOSE") != nullptr;
    {
        const auto r = hear (songChords (true));
        if (verbose) std::printf ("   acordes con bajo: %s\n", describe (r).toRawUTF8());
        report (r.root == 9 && r.minor, "Oye el tono de La menor en unos acordes de piano (" + juce::String::fromUTF8 (keyName (r).c_str()) + ")");
    }
    {
        const auto r = hear (songChords (false));
        if (verbose) std::printf ("   acordes solos: %s\n", describe (r).toRawUTF8());
        report (r.lowGap && ! r.midGap, "Unos acordes sin bajo: nota que faltan graves y que los medios estan llenos");
        const auto id = ideas (r, gen::ai::gTrap);
        report (! id.empty() && (id[0].role == gen::ai::rBass808 || id[0].role == gen::ai::rBass), "Primera idea para acordes sin bajo: un 808 o un bajo (" + juce::String::fromUTF8 (id.empty() ? "" : id[0].text.c_str()) + ")");
    }
    {
        const auto r = hear (songBeat (140.0));
        if (verbose) std::printf ("   beat de trap: %s\n", describe (r).toRawUTF8());
        const bool tempoOk = std::abs (r.bpm - 140.0f) < 2.0f || std::abs (r.bpm - 70.0f) < 1.0f;
        report (tempoOk, "Saca el tempo de un beat a 140 (" + juce::String (r.bpm, 1) + ")");
        report (r.midGap && ! r.lowGap, "Un beat de 808 y bateria: nota que los medios estan vacios");
        bool trapLike = false;
        for (int i = 0; i < 4 && i < (int) r.genres.size(); ++i) { const int g = r.genres[(size_t) i].first; trapLike |= g == gen::ai::gTrap || g == gen::ai::gAtlanta || g == gen::ai::gDrill || g == gen::ai::gPhonk || g == gen::ai::gDetroit; }
        report (trapLike, "El beat a 140 suena a trap (entre los estilos probables)");
        const auto id = ideas (r, gen::ai::gAtlanta);
        bool midIdea = false; for (auto& i : id) midIdea |= i.role == gen::ai::rChoir || i.role == gen::ai::rPiano || i.role == gen::ai::rPad;
        report (midIdea, "Para el beat propone algo que llene los medios (" + juce::String::fromUTF8 (id.empty() ? "" : id[0].text.c_str()) + ")");
    }
    {
        // mezcla completa: no deberia ver huecos
        auto a = songBeat (140.0); const auto b = songChords (true);
        for (size_t i = 0; i < a.size() && i < b.size(); ++i) a[i] += b[i] * 1.6f;
        const auto r = hear (a);
        if (verbose) std::printf ("   todo junto: %s\n", describe (r).toRawUTF8());
        report (! r.lowGap && ! r.midGap, "Con beat y acordes juntos no ve huecos en graves ni medios");
        report (r.root == 9 && r.minor, "Con el beat encima sigue oyendo La menor (" + juce::String::fromUTF8 (keyName (r).c_str()) + ")");
    }
    // todas las ideas de todos los estilos las entiende la IA, con su estilo
    {
        int bad = 0; juce::String first;
        Reading fake; fake.ok = true; fake.minor = true;
        for (int g = 0; g < gen::ai::kNumGenres; ++g)
            for (int v = 0; v < 8; ++v)
            {
                fake.lowGap = v & 1; fake.midGap = v & 2; fake.highGap = v & 4; fake.dark = v & 1; fake.busy = v == 3; fake.sparse = v == 5; fake.energetic = v == 6; fake.minor = v < 5;
                for (int seed = 0; seed < 3; ++seed)
                    for (auto& i : ideas (fake, g, seed))
                    {
                        const auto res = gen::ai::interpret (i.text, 0);
                        if (res.role < 0 || res.genre != g) { ++bad; if (first.isEmpty()) first = juce::String::fromUTF8 (i.text.c_str()) + " -> estilo " + juce::String (res.genre) + " de " + juce::String (g) + ", rol " + juce::String (res.role); }
                    }
            }
        report (bad == 0, "La IA entiende todas las ideas del oido con su estilo" + (bad ? " (" + juce::String (bad) + " mal, ej. " + first + ")" : juce::String()));
    }
    // el puente con Top Genesis Oido
    {
        Summary s; Analyzer a; a.prepare (kSr); const auto x = songChords (true, 8.0); a.push (x.data(), (int) x.size());
        s = a.summary(); s.bpm = 128; s.bpmFromHost = 1; s.stampMs = juce::Time::currentTimeMillis();
        Summary back;
        report (writeBridge (s) && readBridge (back) && back.valid() && back.bpm == 128 && back.stampMs == s.stampMs, "Top Genesis Oido le pasa lo que oye al sintetizador");
    }
    // Top Genesis Oido en el master: deja el audio igual y le pasa al sintetizador lo que oye (con el tempo de FL)
    {
        TopGenesisOido o; FakeHead head; head.bpm = 140.0; o.setPlayHead (&head);
        o.prepareToPlay (kSr, kBlock);
        const auto x = songBeat (140.0, 12.0);
        juce::AudioBuffer<float> b (2, kBlock); juce::MidiBuffer mb; bool same = true;
        for (size_t pos = 0; pos + kBlock <= x.size(); pos += kBlock)
        {
            for (int i = 0; i < kBlock; ++i) { b.setSample (0, i, x[pos + (size_t) i]); b.setSample (1, i, x[pos + (size_t) i]); }
            o.processBlock (b, mb);
            for (int i = 0; i < kBlock; ++i) same &= b.getSample (0, i) == x[pos + (size_t) i];
        }
        report (same, "Top Genesis Oido no cambia el audio que pasa por el");
        bridgeFile().deleteFile();
        o.publishNow();
        Summary back; const bool got = readBridge (back);
        const auto r = read (back);
        report (got && back.bpmFromHost > 0.5 && std::abs (back.bpm - 140.0) < 0.01 && r.midGap && r.root == 9,
                "Top Genesis Oido oye el beat en vivo (tempo de FL, La, medios vacios) y se lo pasa al sintetizador");
    }
    // tocar solo notas de la cancion
    {
        TopGenesisProcessor p; cleanSound (p); FakeHead head;
        setP (p, "keyLock", 1); setP (p, "keyRoot", 9); setP (p, "keyMinor", 1);
        const auto x = render (p, head, { 61 }, 0.6, 0.5);      // Do# no esta en La menor -> suena Do
        const double f = pitchOf (x, 4800, 9600, 150, 600);
        report (std::abs (cents (f, midiHz (60))) < 20, "Con la escala de la cancion, una nota fuera (Do#) suena dentro (Do): " + juce::String (f, 1) + " Hz");
    }
}

//==============================================================================
static int snapshot (const juce::String& path, int program, const juce::String& prompt)
{
    juce::ScopedJuceInitialiser_GUI gui;
    TopGenesisProcessor p;
    const bool ear = prompt == "oido";
    if (ear)
    {
        // el oido abierto con un beat de trap ya escuchado
        gen::listen::Analyzer a; a.prepare (kSr); const auto x = songBeat (140.0); a.push (x.data(), (int) x.size());
        auto s = a.summary(); s.bpm = a.estimateTempo();
        p.setHeard (s, "beat atlanta.wav");
        p.setCurrentProgram (program);
    }
    else if (prompt.isNotEmpty()) p.create (prompt, false); else p.setCurrentProgram (program);
    FakeHead head;
    // que la galaxia y el arpegio tengan vida en la foto
    const auto x = render (p, head, { 57 }, 1.3, 3.0);
    p.keyboard.noteOn (1, 57, 0.8f);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    ed->setSize (TopGenesisEditor::W, TopGenesisEditor::H);
    auto* ge = dynamic_cast<TopGenesisEditor*> (ed.get());
    if (ear) ge->openListen();
    for (int i = 0; i < 20; ++i) ge->tickNow();
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File f (path); f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat png;
    const bool ok = os.openedOk() && png.writeImageToStream (img, os);
    std::printf ("%s %s\n", ok ? "foto guardada:" : "no se pudo guardar:", path.toRawUTF8());
    ed.reset();
    return ok ? 0 : 1;
}

static int snapshotOido (const juce::String& path)
{
    juce::ScopedJuceInitialiser_GUI gui;
    TopGenesisOido o; FakeHead head; head.bpm = 140.0; o.setPlayHead (&head);
    o.prepareToPlay (kSr, kBlock);
    const auto x = songBeat (140.0, 12.0);
    juce::AudioBuffer<float> b (2, kBlock); juce::MidiBuffer mb;
    for (size_t pos = 0; pos + kBlock <= x.size(); pos += kBlock) { for (int i = 0; i < kBlock; ++i) { b.setSample (0, i, x[pos + (size_t) i]); b.setSample (1, i, x[pos + (size_t) i]); } o.processBlock (b, mb); }
    std::unique_ptr<juce::AudioProcessorEditor> ed (o.createEditor());
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
    juce::File f (path); f.deleteFile();
    juce::FileOutputStream os (f); juce::PNGImageFormat png;
    const bool ok = os.openedOk() && png.writeImageToStream (img, os);
    std::printf ("%s %s\n", ok ? "foto guardada:" : "no se pudo guardar:", path.toRawUTF8());
    ed.reset();
    return ok ? 0 : 1;
}

int main (int argc, char** argv)
{
    if (argc >= 3 && juce::String (argv[1]) == "--snapshot-oido") return snapshotOido (argv[2]);
    if (argc >= 3 && juce::String (argv[1]) == "--snapshot")
        return snapshot (argv[2], argc >= 4 ? juce::String (argv[3]).getIntValue() : 1, argc >= 5 ? juce::String::fromUTF8 (argv[4]) : juce::String());

    juce::ScopedJuceInitialiser_GUI gui;
    std::printf ("== IA ==\n");          testAi();
    std::printf ("== Banco ==\n");       testBank();
    std::printf ("== Sonidos ==\n");     testPresets();
    std::printf ("== Arpegio ==\n");     testArp();
    std::printf ("== Afinacion ==\n");   testTuning();
    std::printf ("== CPU ==\n");         testCpu();
    std::printf ("== Estado ==\n");      testState();
    std::printf ("== Oido ==\n");        testListen();
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODO BIEN" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
