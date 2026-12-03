#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// ============================================================================================================
// TOP MULTIBANDA (AnalogHM): compresor de 2, 3 o 4 bandas con los controles del clasico multibanda de estudio
// (por banda: GANANCIA +-24, UMBRAL 0..-45, RELACION 1..10:1, RODILLA -10..+15, MORDIDA 1..50, ATAQUE 0.03..250 ms,
// SOLTADO 5 ms..2.5 s, SOLTADO 2 5 ms..5 s, circuito TIPO 1 / TIPO 2 / AUTO; cruces de 24 dB/oct) y mejoras propias:
//  - cruces Linkwitz-Riley de 4to orden con compensacion de fase: con todo en 0 la suma de las bandas es plana (+-0.01 dB)
//  - motor a 2x en doble precision (menos aliasing cuando el ataque es muy rapido)
//  - ANTICIPO (lookahead) 0..5 ms para agarrar los picos sin distorsion
//  - estereo ENLAZADO / SEPARADO / MEDIO-LADOS (M/S)
//  - MEZCLA en paralelo, TECHO (limitador final) y DELTA (escuchar solo lo que quita)
// Todo el diseno es propio: curvas, deteccion, MORDIDA y circuitos de tiempo.
// ============================================================================================================
namespace tmb
{
constexpr double PI = 3.14159265358979323846;
constexpr int maxBands = 4;
enum Tc { tcPeak = 0, tcAdaptive, tcAuto };
enum Stereo { stLinked = 0, stDual, stMidSide };

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    void lowpass (double fs, double f) { const double w = 2 * PI * f / fs, c = std::cos (w), al = std::sin (w) / std::sqrt (2.0), a0 = 1 + al; b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0; }
    void highpass (double fs, double f) { const double w = 2 * PI * f / fs, c = std::cos (w), al = std::sin (w) / std::sqrt (2.0), a0 = 1 + al; b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0; }
    void allpass (double fs, double f) { const double w = 2 * PI * f / fs, c = std::cos (w), al = std::sin (w) / std::sqrt (2.0), a0 = 1 + al; b0 = (1 - al) / a0; b1 = -2 * c / a0; b2 = (1 + al) / a0; a1 = -2 * c / a0; a2 = (1 - al) / a0; }
};
struct BqState { double z1 = 0, z2 = 0; void reset() { z1 = z2 = 0; } };
inline double run (const Biquad& q, BqState& s, double x) { const double y = q.b0 * x + s.z1; s.z1 = q.b1 * x - q.a1 * y + s.z2; s.z2 = q.b2 * x - q.a2 * y; return y; }

// filtro Linkwitz-Riley de 4to orden (dos Butterworth de 2do orden en serie): LP y HP suman un pasa todo
struct LR4
{
    Biquad lp, hp, ap;
    void set (double fs, double f) { lp.lowpass (fs, f); hp.highpass (fs, f); ap.allpass (fs, f); }
};
struct LR4State { BqState l1, l2, h1, h2; void reset() { l1.reset(); l2.reset(); h1.reset(); h2.reset(); } };
inline void split (const LR4& f, LR4State& s, double x, double& lo, double& hi)
{
    lo = run (f.lp, s.l2, run (f.lp, s.l1, x));
    hi = run (f.hp, s.h2, run (f.hp, s.h1, x));
}

struct BandSettings
{
    double gainDb = 0, thrDb = -20, ratio = 3, knee = 0, bite = 1, attackMs = 10, releaseMs = 150, release2Ms = 800;
    int tc = tcPeak;
    bool in = true, solo = false, mute = false;
};
struct Settings
{
    int bands = 4;
    double x[3] { 100.0, 1000.0, 8000.0 };
    double inputDb = 0, outputDb = 0, mix = 1.0, lookaheadMs = 1.0, ceilingDb = -0.3;
    int stereo = stLinked;
    bool limiter = true, delta = false;
    std::array<BandSettings, maxBands> band;
};

// ---- curva estatica: reduccion (dB) para un exceso sobre el umbral 'over' (dB)
// RODILLA < 0: rodilla suave (hasta 24 dB de ancho, la curva queda por debajo de la recta: "undershoot")
// RODILLA 0: dura / 0..10: la curva sube por encima de la recta justo despues del umbral y despues la alcanza ("overshoot")
// 10..15: ademas una "cola": muy arriba del umbral aprieta cada vez mas (la salida llega a bajar)
inline double staticGr (double over, double ratio, double knee)
{
    const double sl = 1.0 - 1.0 / std::max (1.0, ratio);
    double gr = 0;
    if (knee < 0)
    {
        const double w = -knee * 2.4;
        if (2 * over >= w) gr = sl * over;
        else if (2 * over > -w) gr = sl * (over + 0.5 * w) * (over + 0.5 * w) / (2 * w);
    }
    else
    {
        gr = over > 0 ? sl * over : 0.0;
        const double k = std::min (knee, 10.0);
        if (k > 0 && over > 0)
        {
            // joroba suave de hasta k * 0.35 dB entre 0 y ~14 dB sobre el umbral
            const double t = over / 14.0;
            const double hump = t < 1.0 ? std::sin (PI * t) * std::sin (PI * t) * std::sqrt (std::sin (PI * t)) : 0.0;
            gr -= k * 0.35 * hump * std::min (1.0, sl * 4.0);
        }
        if (knee > 10 && over > 12) gr += (knee - 10) / 5.0 * 0.45 * (over - 12);
    }
    return std::max (0.0, gr);
}

class Band
{
public:
    void prepare (double fs_) { fs = fs_; reset(); }
    void reset() { gr[0] = gr[1] = 0; pass[0] = pass[1] = 0; mem = 0; fastEnv[0] = fastEnv[1] = slowEnv[0] = slowEnv[1] = -120; grNow = 0; }
    void set (const BandSettings& b)
    {
        s = b;
        aA = 1.0 - std::exp (-1.0 / (std::clamp (b.attackMs, 0.03, 250.0) * 0.001 * fs));
        r1 = std::clamp (b.releaseMs, 5.0, 2500.0) * 0.001;
        r2 = std::clamp (b.release2Ms, 5.0, 5000.0) * 0.001;
        g = std::pow (10.0, std::clamp (b.gainDb, -24.0, 24.0) / 20.0);
        biteK = (std::clamp (b.bite, 1.0, 50.0) - 1.0) / 49.0;
    }
    // detector de la banda: lv = nivel de pico (lineal) de cada lado; devuelve la ganancia a aplicar a cada lado
    inline void detect (const double* lv, int n, bool linked, double* gainOut)
    {
        double lvl[2] = { lv[0], n > 1 ? lv[1] : lv[0] };
        if (linked && n > 1) lvl[0] = lvl[1] = std::max (lvl[0], lvl[1]);
        double worst = 0, tgtMax = 0;
        for (int c = 0; c < n; ++c)
        {
            const double db = 20.0 * std::log10 (lvl[c] + 1.0e-12);
            // envolventes rapida y lenta para la MORDIDA y el modo AUTO (deteccion de transitorios)
            fastEnv[c] += (db - fastEnv[c]) * (db > fastEnv[c] ? kF : kFr);
            slowEnv[c] += (db - slowEnv[c]) * (db > slowEnv[c] ? kS : kSr);
            const double trans = std::clamp ((fastEnv[c] - slowEnv[c] - 2.0) / 7.0, 0.0, 1.0);    // golpe que sube
            const double fall = std::clamp ((slowEnv[c] - fastEnv[c] - 3.0) / 9.0, 0.0, 1.0);     // senal que cae de golpe
            const double target = s.in ? staticGr (db - s.thrDb, s.ratio, s.knee) : 0.0;
            tgtMax = std::max (tgtMax, target);
            double att = aA, relSec = r1;
            if (s.tc == tcAdaptive) relSec = r1 + (r2 - r1) * mem;                                  // TIPO 2: suelta mas lento si viene comprimiendo
            else if (s.tc == tcAuto)
            {
                // AUTO: golpes -> ataque lento (deja pasar el golpe) y soltado rapido; senal pareja -> ataque rapido y soltado lento
                att = 1.0 - std::exp (-1.0 / ((0.5 + 25.0 * trans) * 0.001 * fs));
                relSec = 0.06 + 0.9 * mem * (1.0 - 0.7 * trans);
            }
            // MORDIDA (en las dos direcciones): mientras dura el golpe el detector casi no agarra (sin importar el ATAQUE)
            // y cuando la senal cae de golpe suelta mas rapido
            const double biteHold = std::min (1.0, biteK * trans * 1.15);
            relSec /= (1.0 + 3.0 * biteK * fall);
            const double ar = 1.0 - std::exp (-1.0 / (relSec * fs));
            if (target > gr[c]) gr[c] += (target - gr[c]) * att * (1.0 - biteHold) * (1.0 - biteHold);
            else gr[c] += (target - gr[c]) * ar;
            pass[c] = 0.75 * biteHold;                                                            // y el golpe sale con menos reduccion
            worst = std::max (worst, gr[c]);
        }
        // cuanto tiempo viene comprimiendo: sube en ~0.8 s mientras la senal esta arriba y se olvida en ~2.5 s
        mem += ((tgtMax > 1.0 ? 1.0 : 0.0) - mem) * (tgtMax > 1.0 ? kMem : kMemFall);
        grNow = worst;
        for (int c = 0; c < n; ++c) gainOut[c] = s.in ? std::pow (10.0, -gr[c] * (1.0 - pass[c]) / 20.0) * g : 1.0;   // banda apagada: pasa tal cual
    }
    double grDb() const { return grNow; }
    const BandSettings& settings() const { return s; }
    void setFs (double f)
    {
        fs = f;
        kF = 1.0 - std::exp (-1.0 / (0.0005 * fs)); kFr = 1.0 - std::exp (-1.0 / (0.030 * fs));
        kS = 1.0 - std::exp (-1.0 / (0.045 * fs)); kSr = 1.0 - std::exp (-1.0 / (0.120 * fs));
        kMem = 1.0 - std::exp (-1.0 / (0.8 * fs));
        kMemFall = 1.0 - std::exp (-1.0 / (2.5 * fs));
    }
private:
    double fs = 96000, aA = 0.01, r1 = 0.15, r2 = 0.8, g = 1, biteK = 0, mem = 0, grNow = 0;
    double kF = 0, kFr = 0, kS = 0, kSr = 0, kMem = 0, kMemFall = 0;
    double pass[2] { 0, 0 };
    double gr[2] { 0, 0 }, fastEnv[2] { -120, -120 }, slowEnv[2] { -120, -120 };
    BandSettings s;
};

class Engine
{
public:
    void prepare (double sampleRate, int channels)
    {
        fs = sampleRate; nch = std::clamp (channels, 1, 2);
        for (auto& b : bands) { b.setFs (fs); b.prepare (fs); }
        laMax = (int) std::ceil (0.0055 * fs) + 2;
        limLa = (int) std::ceil (0.0015 * fs);
        for (auto& d : laBuf) d.assign ((size_t) (laMax + 1), 0.0);
        for (auto& d : limBuf) d.assign ((size_t) (limLa + 1), 0.0);
        kSm = 1.0 - std::exp (-1.0 / (0.02 * fs));
        limRel = 1.0 - std::exp (-1.0 / (0.08 * fs));
        limSm = 1.0 - std::exp (-1.0 / (0.0003 * fs));
        for (int i = 0; i < 3; ++i) xCur[i] = s.x[i];
        updateXo (true);
        set (s);
        reset();
    }
    void reset()
    {
        for (auto& ch : st) for (auto& f : ch.lr) f.reset();
        for (auto& ch : st) for (auto& a : ch.ap) a.reset();
        for (auto& b : bands) b.reset();
        for (auto& d : laBuf) std::fill (d.begin(), d.end(), 0.0);
        for (auto& d : limBuf) std::fill (d.begin(), d.end(), 0.0);
        laPos = limPos = 0; limG = limGs = 1.0; inG = tgtIn; outG = tgtOut;
    }
    void set (const Settings& n)
    {
        s = n;
        s.bands = std::clamp (s.bands, 2, 4);
        for (int i = 0; i < maxBands; ++i) bands[(size_t) i].set (s.band[(size_t) i]);
        tgtIn = std::pow (10.0, std::clamp (s.inputDb, -24.0, 24.0) / 20.0);
        tgtOut = std::pow (10.0, std::clamp (s.outputDb, -24.0, 24.0) / 20.0);
        la = std::clamp ((int) std::lround (std::clamp (s.lookaheadMs, 0.0, 5.0) * 0.001 * fs), 0, laMax - 1);
        ceil = std::pow (10.0, std::clamp (s.ceilingDb, -12.0, 0.0) / 20.0);
        anySolo = false;
        for (int i = 0; i < s.bands; ++i) anySolo = anySolo || s.band[(size_t) i].solo;
    }
    // latencia fija = ANTICIPO maximo + la del limitador (asi cambiar el ANTICIPO no mueve la latencia del programa)
    int latencySamples() const { return laMax - 1 + limLa; }
    const Settings& settings() const { return s; }

    inline void process (double* v)
    {
        // cruces con frecuencia suavizada (sin clics al moverlos)
        bool xMoved = false;
        for (int i = 0; i < 3; ++i)
        {
            const double t = std::log (std::clamp (s.x[i], 20.0, 20000.0)), c = std::log (xCur[i]);
            if (std::abs (t - c) > 1.0e-4) { xCur[i] = std::exp (c + (t - c) * 0.002 * kSmScale()); xMoved = true; }
        }
        if (xMoved && ++xoCount >= 16) { xoCount = 0; updateXo (false); }
        inG += (tgtIn - inG) * kSm; outG += (tgtOut - outG) * kSm;

        double in[2] = { v[0] * inG, (nch > 1 ? v[1] : v[0]) * inG };
        const bool ms = s.stereo == stMidSide && nch > 1;
        if (ms) { const double m = 0.5 * (in[0] + in[1]), sd = 0.5 * (in[0] - in[1]); in[0] = m; in[1] = sd; }

        // 1. bandas (arbol de cruces con compensacion de fase)
        double b[maxBands][2] = {};
        for (int c = 0; c < nch; ++c)
        {
            auto& S = st[(size_t) c];
            const double x = in[c];
            if (s.bands == 4)
            {
                double lo, hi, l1, l2, h1, h2;
                split (xo[1], S.lr[1], x, lo, hi);
                split (xo[0], S.lr[0], lo, l1, l2);
                split (xo[2], S.lr[2], hi, h1, h2);
                // las bandas bajas llevan el pasa todo del cruce alto y las altas el del cruce bajo
                b[0][c] = run (xo[2].ap, S.ap[0], l1); b[1][c] = run (xo[2].ap, S.ap[1], l2);
                b[2][c] = run (xo[0].ap, S.ap[2], h1); b[3][c] = run (xo[0].ap, S.ap[3], h2);
            }
            else if (s.bands == 3)
            {
                double lo, hi, m1, m2;
                split (xo[0], S.lr[0], x, lo, hi);
                split (xo[1], S.lr[1], hi, m1, m2);
                b[0][c] = run (xo[1].ap, S.ap[0], lo); b[1][c] = m1; b[2][c] = m2;
            }
            else split (xo[0], S.lr[0], x, b[0][c], b[1][c]);
        }
        // 2. compresion de cada banda: el audio sale siempre con el mismo retardo (laMax - 1) y el detector mira
        //    la banda ANTICIPO muestras antes; asi la latencia que se le informa al programa nunca cambia
        double out[2] = { 0, 0 };
        const int w = laPos, r = (laPos + 1) % laMax, rd = (laPos + 1 + la) % laMax;
        for (int k = 0; k < s.bands; ++k)
        {
            for (int c = 0; c < nch; ++c) laBuf[(size_t) (k * 2 + c)][(size_t) w] = b[k][c];
            double lv[2] = { std::abs (laBuf[(size_t) (k * 2)][(size_t) rd]), nch > 1 ? std::abs (laBuf[(size_t) (k * 2 + 1)][(size_t) rd]) : 0.0 };
            double gk[2] = { 1, 1 };
            bands[(size_t) k].detect (lv, nch, s.stereo == stLinked, gk);
            const auto& bs = s.band[(size_t) k];
            const bool audible = ! bs.mute && (! anySolo || bs.solo);
            for (int c = 0; c < nch; ++c)
            {
                const double y = laBuf[(size_t) (k * 2 + c)][(size_t) r];
                bandPk[(size_t) k] = std::max (bandPk[(size_t) k], std::abs (y * gk[c]));
                if (audible) out[c] += y * gk[c];
            }
        }
        laPos = (laPos + 1) % laMax;
        if (ms) { const double l = out[0] + out[1], rr = out[0] - out[1]; out[0] = l; out[1] = rr; }
        // seco alineado en tiempo y en fase (pasa por los mismos pasa todo que la suma de las bandas), para que la
        // MEZCLA no haga cancelaciones cerca de los cruces y DELTA reste limpio
        double dry[2];
        for (int c = 0; c < nch; ++c)
        {
            auto& d = dryBuf[(size_t) c];
            if ((int) d.size() != laMax) d.assign ((size_t) laMax, 0.0);
            d[(size_t) w] = (c == 0 ? v[0] : (nch > 1 ? v[1] : v[0])) * inG;
            dry[c] = sumRef (c, d[(size_t) r]);
        }
        for (int c = 0; c < nch; ++c)
        {
            double y = out[c];
            if (s.delta) y = dry[c] - y;                                     // DELTA: solo lo que quita el compresor
            else y = dry[c] + (y - dry[c]) * std::clamp (s.mix, 0.0, 1.0);
            out[c] = y * outG;
        }
        // 3. TECHO: limitador con 1.5 ms de anticipo propio (no deja pasar nada arriba del techo)
        double need = 1.0;
        for (int c = 0; c < nch; ++c) need = std::min (need, s.limiter && std::abs (out[c]) > ceil ? ceil / std::abs (out[c]) : 1.0);
        limG = need < limG ? need : limG + (1.0 - limG) * limRel;
        limGs += (limG - limGs) * limSm;                                     // la bajada se reparte en el anticipo (sin clic)
        const double gl = limGs;
        for (int c = 0; c < nch; ++c)
        {
            auto& d = limBuf[(size_t) c];
            d[(size_t) limPos] = out[c];
            double y = d[(size_t) ((limPos + 1) % (limLa + 1))] * gl;
            if (s.limiter) y = std::clamp (y, -ceil, ceil);
            else { const double a = std::abs (y); if (a > 2.0) y = std::copysign (2.0 + 2.0 * std::tanh ((a - 2.0) * 0.5), y); }   // seguro: nunca mas de +12 dBFS
            v[c] = y;
        }
        limPos = (limPos + 1) % (limLa + 1);
        limGrNow = -20.0 * std::log10 (std::max (gl, 1.0e-6));
    }
    double bandGr (int k) const { return k < s.bands ? bands[(size_t) k].grDb() : 0.0; }
    double limiterGr() const { return limGrNow; }
    // pico de salida de cada banda desde la ultima lectura (para el medidor de nivel de la banda)
    double takeBandPeak (int k) { const double v = bandPk[(size_t) k]; bandPk[(size_t) k] = 0; return v; }

private:
    double kSmScale() const { return 1.0; }
    // para DELTA: el seco tiene la misma fase que la suma de las bandas (pasa todo de los cruces), asi la resta es limpia
    double sumRef (int c, double x)
    {
        auto& S = st[(size_t) c];
        double y = x;
        if (s.bands == 4) { y = run (xo[0].ap, S.dAp[0], y); y = run (xo[1].ap, S.dAp[1], y); y = run (xo[2].ap, S.dAp[2], y); }
        else if (s.bands == 3) { y = run (xo[0].ap, S.dAp[0], y); y = run (xo[1].ap, S.dAp[1], y); }
        else y = run (xo[0].ap, S.dAp[0], y);
        return y;
    }
    void updateXo (bool)
    {
        // los cruces nunca se cruzan entre si (cada uno queda al menos 1/3 de octava arriba del anterior)
        double f0 = std::clamp (xCur[0], 20.0, 0.4 * fs);
        double f1 = std::clamp (xCur[1], f0 * 1.26, 0.42 * fs);
        double f2 = std::clamp (xCur[2], f1 * 1.26, 0.45 * fs);
        xo[0].set (fs, f0); xo[1].set (fs, f1); xo[2].set (fs, f2);
    }
    struct ChState { std::array<LR4State, 3> lr; std::array<BqState, 4> ap; std::array<BqState, 3> dAp; };
    double fs = 96000, tgtIn = 1, tgtOut = 1, inG = 1, outG = 1, kSm = 0, ceil = 1, limG = 1, limGs = 1, limRel = 0, limSm = 0, limGrNow = 0;
    double xCur[3] { 100, 1000, 8000 };
    int nch = 2, la = 0, laMax = 8, laPos = 0, limLa = 8, limPos = 0, xoCount = 0;
    bool anySolo = false;
    Settings s;
    std::array<LR4, 3> xo;
    std::array<ChState, 2> st;
    std::array<Band, maxBands> bands;
    std::array<std::vector<double>, maxBands * 2> laBuf;
    std::array<std::vector<double>, 2> limBuf, dryBuf;
    std::array<double, maxBands> bandPk {};
};
} // namespace tmb
