// Prueba del sonido de Top Quasar sin JUCE:  g++ -O2 -std=c++17 -I Source -I TopTune2/Source -I TopQuasar/Source/motor
#include "QuasarChain.h"
#include <chrono>
#include <cstdio>
#include <random>

using namespace qz;
static constexpr double SR = 48000.0, PI = 3.14159265358979;
static int fails = 0;
static void check (bool ok, const char* what, double v)
{
    std::printf ("%s  %-58s %.3f\n", ok ? "OK   " : "FALLA", what, v);
    if (! ok) ++fails;
}

// "voz" sintetica: armonicos 1/k con vocal (formantes en 700 y 1200 Hz)
static std::vector<float> sing (double hz, double secs)
{
    std::vector<float> x ((size_t) (secs * SR));
    double ph = 0.0;
    for (size_t i = 0; i < x.size(); ++i)
    {
        ph += hz / SR;
        double v = 0.0;
        for (int k = 1; k <= 20 && k * hz < 0.45 * SR; ++k)
        {
            const double f = k * hz;
            const double form = 1.0 + 3.0 * std::exp (-std::pow ((f - 700.0) / 180.0, 2)) + 2.0 * std::exp (-std::pow ((f - 1200.0) / 220.0, 2));
            v += std::sin (2.0 * PI * k * ph) * form / k;
        }
        const double t = i / SR, env = std::min (1.0, t / 0.03);
        x[i] = (float) (0.12 * v * env);
    }
    return x;
}

static double detectHz (const std::vector<float>& x, size_t from, size_t to)
{
    tt2::PitchDetector2 d; d.setHopDivision (8); d.prepare (SR);
    std::vector<double> v;
    for (size_t i = from; i < to; ++i) if (d.push (x[i]) && d.isVoiced()) v.push_back (d.getFrequency());
    if (v.empty()) return 0.0;
    std::sort (v.begin(), v.end());
    return v[v.size() / 2];
}
static double cents (double a, double b) { return 1200.0 * std::log2 (a / b); }
static double goertzelDb (const std::vector<float>& x, size_t from, size_t to, double hz)
{
    double re = 0, im = 0, wsum = 0;
    for (size_t i = from; i < to; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2.0 * PI * (double) (i - from) / (double) (to - from));
        re += w * x[i] * std::cos (2.0 * PI * hz * i / SR); im += w * x[i] * std::sin (2.0 * PI * hz * i / SR); wsum += w;
    }
    return 20.0 * std::log10 (2.0 * std::sqrt (re * re + im * im) / wsum + 1.0e-9);
}

static void run (Chain& c, const Params& p, std::vector<float>& L, std::vector<float>& R, int block = 512)
{
    for (size_t o = 0; o < L.size(); o += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, L.size() - o);
        c.process (L.data() + o, R.data() + o, n, p);
    }
}
static bool finiteAll (const std::vector<float>& x, float& pk)
{
    pk = 0; for (float v : x) { if (! std::isfinite (v)) return false; pk = std::max (pk, std::abs (v)); } return true;
}
static Params flat()
{
    Params p;
    p.tuneOn = false; p.preOn = false; p.eqOn = false; p.compOn = false; p.airOn = false; p.fxOn = false; p.spaceOn = false; p.safety = false;
    return p;
}

int main()
{
    const double inHz = 220.0 * std::pow (2.0, -38.0 / 1200.0);     // La3 cantado 38 cents abajo

    // 1. afinacion (estudio y directo)
    for (int direct = 0; direct < 2; ++direct)
    {
        Chain c; c.prepare (SR);
        Params p = flat(); p.tuneOn = true; p.direct = direct != 0; p.tune.speedMs = 0.0; p.tune.mask = 0xAB5;
        auto L = sing (inHz, 2.0), R = L;
        run (c, p, L, R);
        const double hz = detectHz (L, (size_t) SR, L.size());
        check (std::abs (cents (hz, 220.0)) < 6.0, direct ? "afinacion directo: error en cents" : "afinacion estudio: error en cents", cents (hz, 220.0));
        std::printf ("      latencia %s: %.1f ms\n", direct ? "directo" : "estudio", c.latency (direct != 0) * 1000.0 / SR);
    }
    // todo apagado (afinacion incluida): la voz sale intacta, solo retrasada
    {
        Chain c; c.prepare (SR);
        Params p = flat();
        auto L = sing (330.0, 1.0), R = L; const auto in = L;
        run (c, p, L, R, 480);
        const int lat = c.latency (false);
        double err = 0; for (size_t i = (size_t) (lat + 100); i < L.size(); ++i) err = std::max (err, (double) std::abs (L[i] - in[i - (size_t) lat]));
        check (err < 0.003, "todo apagado: la voz sale intacta (error)", err);
    }
    // volumen: subir compresion, empuje o cinta no dispara el volumen (voz a -18 dBFS)
    {
        auto level = [] (const Params& p)
        {
            auto L = sing (196.0, 3.0); double s = 0; for (float v : L) s += v * v;
            const float g = (float) (std::pow (10.0, -18.0 / 20.0) / std::sqrt (s / L.size()));
            for (auto& v : L) v *= g;
            auto R = L; Chain c; c.prepare (SR); run (c, p, L, R);
            double o = 0; for (size_t i = (size_t) SR; i < L.size(); ++i) o += L[i] * L[i];
            return 10.0 * std::log10 (o / (L.size() - SR)) + 18.0;
        };
        double worst = 0;
        for (int m = 0; m < numComps; ++m)
            for (float a : { 0.25f, 0.6f, 1.0f }) { Params p = flat(); p.compOn = true; p.comp = m; p.compAmt = a; worst = std::max (worst, std::abs (level (p))); }
        for (int col = 0; col < numColours; ++col)
            for (float d : { 0.3f, 1.0f }) { Params p = flat(); p.preOn = true; p.colour = col; p.drive = d; worst = std::max (worst, std::abs (level (p))); }
        { Params p = flat(); p.tape = 1.0f; worst = std::max (worst, std::abs (level (p))); }
        check (worst < 4.0, "compresion, empuje y cinta: cambio maximo de volumen (dB)", worst);
        { Params p; const double d = level (p); check (std::abs (d) < 3.0, "valores de fabrica: cambio de volumen (dB)", d); }
    }
    // afinacion apagada: el tono no cambia
    {
        Chain c; c.prepare (SR);
        Params p = flat();
        auto L = sing (inHz, 2.0), R = L; run (c, p, L, R);
        const double e = cents (detectHz (L, (size_t) SR, L.size()), inHz);
        check (std::abs (e) < 4.0, "afinacion apagada: no cambia el tono (cents)", e);
    }
    // 2. coros: 3a arriba (Do4) y 5a abajo (Re3) sobre La3 en Do mayor
    {
        Chain c; c.prepare (SR);
        Params p = flat(); p.tuneOn = true; p.tune.speedMs = 10.0; p.tune.mask = 0xAB5; p.tune.harmonyMask = 0xAB5;
        auto dry = sing (inHz, 2.0), dryR = dry;
        { Chain c0; c0.prepare (SR); run (c0, p, dry, dryR); }
        p.tune.harmonyOn = true; p.tune.harmonyLevel = 1.0; p.tune.spread = 0.0;
        p.tune.voice[0] = { 1, 0.8, 0.0 }; p.tune.voice[1] = { 6, 0.8, 0.0 };
        auto L = sing (inHz, 2.0), R = L; run (c, p, L, R);
        const double c4 = 261.6256, d3 = 146.8324;
        const double g1 = goertzelDb (L, (size_t) SR, L.size(), c4) - goertzelDb (dry, (size_t) SR, dry.size(), c4);
        const double g2 = goertzelDb (L, (size_t) SR, L.size(), d3) - goertzelDb (dry, (size_t) SR, dry.size(), d3);
        check (g1 > 20.0, "coro 3a arriba (Do4) aparece: dB sobre la voz sola", g1);
        check (g2 > 20.0, "coro 5a abajo (Re3) aparece: dB sobre la voz sola", g2);
        check (intervalSemis (57, 1, 0xAB5) == 3, "3a arriba de La en Do mayor = 3 semitonos", intervalSemis (57, 1, 0xAB5));
        check (intervalSemis (57, 6, 0xAB5) == -7, "5a abajo de La en Do mayor = -7 semitonos", intervalSemis (57, 6, 0xAB5));
    }
    // 3. latencia: con todo apagado la salida es la entrada retrasada; el apagado general es exacto
    {
        Chain c; c.prepare (SR);
        Params p = flat(); p.bypass = true;
        auto L = sing (330.0, 1.0), R = L; const auto in = L;
        run (c, p, L, R, 333);
        const int lat = c.latency (false);
        double err = 0; for (size_t i = (size_t) lat; i < L.size(); ++i) err = std::max (err, (double) std::abs (L[i] - in[i - (size_t) lat]));
        check (err < 1.0e-6, "apagado: igual a la entrada retrasada (error)", err);
        Over2 o; o.prepare(); double e2 = 0; std::vector<float> a ((size_t) 4800), b ((size_t) 4800);
        for (size_t i = 0; i < a.size(); ++i) { a[i] = (float) std::sin (2 * PI * 1000.0 * i / SR); float u, v; o.upsample (a[i], u, v); b[i] = o.downsample (u, v); }
        for (size_t i = 200; i < a.size(); ++i) e2 = std::max (e2, (double) std::abs (b[i] - a[i - Over2::latency]));
        check (e2 < 0.002, "sobremuestreo 2x: transparente y latencia correcta", e2);
    }
    // 4. todos los modulos a la vez, cada color / compresor / sala / efecto
    {
        std::mt19937 rng (3); std::uniform_real_distribution<float> noise (-0.5f, 0.5f);
        Chain c; c.prepare (SR);
        Params p;
        p.tune.harmonyOn = true; p.tune.voice[0] = { 1, 0.7, -0.5 }; p.tune.voice[1] = { 9, 0.6, 0.5 }; p.tune.dblMix = 0.4; p.tune.vibrato = 0.5;
        p.tune.flex = 0.4; p.tune.human = 0.5; p.tune.formant = 3.0;
        p.body = 3; p.bright = 3; p.hp = 90; p.lp = 16000; p.eq[0].g = 2; p.eq[1].g = -3; p.eq[2].g = 2; p.eq[3].g = 3; p.eq[4].g = 2;
        p.gate = -55; p.compAmt = 0.8f; p.deess = 0.6f; p.tape = 0.7f; p.silk = 0.7f; p.shine = 4; p.revAmt = 0.5f; p.dlyAmt = 0.5f; p.dlyPing = true;
        bool ok = true; float worst = 0;
        for (int combo = 0; combo < numFx; ++combo)
        {
            p.colour = combo % numColours; p.comp = combo % numComps; p.room = combo % numRooms; p.dlyDiv = combo % numDivs;
            p.direct = (combo % 3) == 2;
            p.fx[0] = { combo, 0.9f }; p.fx[1] = { (combo + 3) % numFx, 0.6f }; p.fx[2] = { (combo + 7) % numFx, 0.5f };
            auto L = sing (196.0, 1.0), R = L;
            for (size_t i = 20000; i < 30000; ++i) { L[i] = noise (rng); R[i] = noise (rng); }
            run (c, p, L, R, combo % 2 ? 64 : 1024);
            float pk, pk2; ok = ok && finiteAll (L, pk) && finiteAll (R, pk2);
            worst = std::max ({ worst, pk, pk2 });
        }
        check (ok, "todo encendido: sin valores rotos", ok ? 0 : 1);
        check (worst <= 1.0f, "todo encendido: la proteccion no deja pasar de 0 dBFS (pico)", worst);
        // mono
        auto m = sing (196.0, 0.5); c.process (m.data(), nullptr, (int) m.size(), p); float pk; check (finiteAll (m, pk), "en mono: sin valores rotos", pk);
    }
    // 5. consumo con todo encendido
    {
        Chain c; c.prepare (SR);
        Params p;
        p.tune.harmonyOn = true; p.tune.dblMix = 0.3; p.gate = -60; p.deess = 0.5f; p.tape = 0.4f; p.silk = 0.5f; p.revAmt = 0.4f; p.dlyAmt = 0.3f;
        p.fx[0] = { fxChorus, 0.5f }; p.fx[1] = { fxPhaser, 0.5f }; p.fx[2] = { fxWide, 0.5f };
        auto L = sing (174.6, 10.0), R = L;
        const auto t0 = std::chrono::steady_clock::now();
        run (c, p, L, R, 256);
        const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        check (s < 4.0, "consumo con todo encendido (% de un nucleo)", s * 10.0);
    }
    std::printf (fails == 0 ? "\nTODO BIEN\n" : "\n%d FALLAS\n", fails);
    return fails == 0 ? 0 : 1;
}
