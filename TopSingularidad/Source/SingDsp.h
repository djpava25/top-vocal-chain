#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <vector>
#include <deque>

// TOP SINGULARIDAD (AnalogHM): procesador para el bus de mezcla y el master. Doble precision.
//
// Cadena: ENTRADA -> EQ de tres perillas (graves, cuerpo, aire) -> MASA (0 a 200 %: dinamica de tres bandas,
// saturacion suave, color de graves y agudos, y ancho estereo con graves en mono) -> LIMITE (limitador con
// anticipacion de 1.5 ms y liberacion que se adapta) -> SALIDA. La latencia (1.5 ms) es fija y se informa al DAW.
// Con la MASA en 0 la parte de caracter no hace nada; el centro (100 %) es el punto pensado para mezclar.
// Los valores de cada etapa quedan listos para calibrarse con mediciones (namespace tune).
namespace sing
{
static constexpr double kPi = 3.14159265358979323846;
inline double dbToLin (double d) noexcept { return std::pow (10.0, d / 20.0); }
inline double linToDb (double x) noexcept { return 20.0 * std::log10 (std::max (x, 1e-12)); }

struct Bq
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline double process (double x) noexcept { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
    void set (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    void lowpass (double sr, double f, double q) { const double w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q); set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
    void highpass (double sr, double f, double q) { const double w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q); set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
    void peak (double sr, double f, double q, double db)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void shelf (double sr, double f, double db, bool high)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * f / sr, c = std::cos (w), s = std::sin (w), al = s / 2 * std::sqrt (2.0), sa = 2 * std::sqrt (A) * al;
        if (high) set (A * ((A + 1) + (A - 1) * c + sa), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sa), (A + 1) - (A - 1) * c + sa, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sa);
        else      set (A * ((A + 1) - (A - 1) * c + sa), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sa), (A + 1) + (A - 1) * c + sa, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sa);
    }
    double magAt (double sr, double f) const
    {
        const double w = 2 * kPi * f / sr;
        const double nr = b0 + b1 * std::cos (w) + b2 * std::cos (2 * w), ni = -(b1 * std::sin (w) + b2 * std::sin (2 * w));
        const double dr = 1 + a1 * std::cos (w) + a2 * std::cos (2 * w), di = -(a1 * std::sin (w) + a2 * std::sin (2 * w));
        return std::sqrt ((nr * nr + ni * ni) / (dr * dr + di * di));
    }
};

// Linkwitz-Riley de 24 dB/oct
struct LR4
{
    Bq l1, l2, h1, h2;
    void prepare (double sr, double f) { const double q = 0.7071067811865476; l1.lowpass (sr, f, q); l2 = l1; h1.highpass (sr, f, q); h2 = h1; reset(); }
    void reset() { l1.reset(); l2.reset(); h1.reset(); h2.reset(); }
    inline void process (double x, double& lo, double& hi) noexcept { lo = l2.process (l1.process (x)); hi = h2.process (h1.process (x)); }
};
// pasa-todo de 4.o orden (= suma de LP4 y HP4) para alinear la fase de la banda grave
struct AP4
{
    LR4 x;
    void prepare (double sr, double f) { x.prepare (sr, f); }
    void reset() { x.reset(); }
    inline double process (double v) noexcept { double a, b; x.process (v, a, b); return a + b; }
};

namespace tune
{
    // EQ de entrada
    inline double lowHz = 80.0, midHz = 1000.0, midQ = 0.7, highHz = 10000.0;
    // dinamica de tres bandas (cortes en 150 Hz y 3 kHz)
    inline double x1 = 150.0, x2 = 3000.0;
    inline double th[3] { -20.0, -18.0, -24.0 }, ratio[3] { 2.0, 2.0, 2.2 }, knee[3] { 10.0, 10.0, 10.0 };
    inline double att[3] { 25.0, 15.0, 8.0 }, rel[3] { 180.0, 120.0, 80.0 };
    // saturacion, color y ancho (al 100 %)
    inline double drive = 0.55, bias = 0.08, lowColorDb = 1.2, lowColorHz = 60.0, highColorDb = 1.5, highColorHz = 12000.0, mudDb = -0.6, mudHz = 350.0;
    inline double sideHi = 0.12, monoBelowHz = 120.0;
    // limitador
    inline double ceilingDb = -0.1, lookMs = 1.5, relFastMs = 60.0, relSlowMs = 600.0;
}

struct Settings
{
    double inputDb = 0, lowDb = 0, midDb = 0, highDb = 0;
    double masa = 1.0;            // 0..2
    bool dyn = true, extSc = false, limiter = true, power = true;
    double limInDb = 0, outDb = 0;
};

// saturacion suave: tanh con un poco de polarizacion (pares), pendiente 1 con senal chica, antialias ADAA1
struct Sat
{
    double g = 0.5, b = 0, off = 0, norm = 1, xp = 0, hx = 0, hy = 0, hpR = 0.9995;
    void prepare (double sr) { hpR = std::exp (-2 * kPi * 5.0 / sr); xp = hx = hy = 0; }
    void set (double drive, double bias)
    {
        g = std::max (1e-4, drive); b = bias;
        const double th = std::tanh (g * b); off = th; norm = 1.0 / (g * (1 - th * th));
    }
    static inline double lc (double z) noexcept { const double a = std::abs (z); return a + std::log1p (std::exp (-2 * a)) - 0.6931471805599453; }
    inline double process (double x) noexcept
    {
        const double d = x - xp;
        double v;
        if (std::abs (d) > 1e-7) v = (lc (g * (x + b)) - lc (g * (xp + b))) / (g * d);
        else v = std::tanh (g * (0.5 * (x + xp) + b));
        xp = x;
        v = (v - off) * norm;
        const double o = v - hx + hpR * hy; hx = v; hy = o;
        return o;
    }
};

class Engine
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        look = std::max (1, (int) std::lround (tune::lookMs * 0.001 * sr));
        for (int c = 0; c < 2; ++c)
        {
            s1[c].prepare (sr, tune::x1); s2[c].prepare (sr, tune::x2); apLow[c].prepare (sr, tune::x2);
            ss1[c].prepare (sr, tune::x1); ss2[c].prepare (sr, tune::x2);
            sat[c].prepare (sr);
            delay[c].assign ((size_t) look + 1, 0.0);
        }
        sideSplit.prepare (sr, tune::monoBelowHz); midAp.prepare (sr, tune::monoBelowHz);
        sideHp.highpass (sr, 250.0, 0.7071067811865476);
        gq.assign ((size_t) look + 1, 1.0);
        dpos = 0; limG = 1; grAvg = 0;
        for (auto& e : env) e = 0;
        juceIgnore (maxBlock);
        set (cur, true);
    }
    int latency() const { return look; }

    void set (const Settings& s, bool force = false)
    {
        const bool eq = force || s.lowDb != cur.lowDb || s.midDb != cur.midDb || s.highDb != cur.highDb;
        const bool col = force || s.masa != cur.masa;
        cur = s;
        if (eq) for (int c = 0; c < 2; ++c)
        {
            eqL[c].shelf (sr, tune::lowHz, s.lowDb, false);
            eqM[c].peak (sr, tune::midHz, tune::midQ, s.midDb);
            eqH[c].shelf (sr, std::min (tune::highHz, sr * 0.45), s.highDb, true);
        }
        if (col)
        {
            const double m = s.masa;
            for (int c = 0; c < 2; ++c)
            {
                colL[c].shelf (sr, tune::lowColorHz, tune::lowColorDb * m, false);
                colH[c].shelf (sr, std::min (tune::highColorHz, sr * 0.45), tune::highColorDb * m, true);
                colM[c].peak (sr, tune::mudHz, 0.9, tune::mudDb * m);
                sat[c].set (tune::drive * m, tune::bias);
            }
        }
        for (int b = 0; b < 3; ++b)
        {
            aA[b] = 1.0 - std::exp (-1.0 / (tune::att[b] * 0.001 * sr));
            aR[b] = 1.0 - std::exp (-1.0 / (tune::rel[b] * 0.001 * sr));
        }
        inG = dbToLin (s.inputDb); outG = dbToLin (s.outDb); limInG = dbToLin (s.limInDb); ceil = dbToLin (tune::ceilingDb);
        attL = 1.0 - std::exp (-3.0 / (double) look);
        relF = 1.0 - std::exp (-1.0 / (tune::relFastMs * 0.001 * sr));
        relS = 1.0 - std::exp (-1.0 / (tune::relSlowMs * 0.001 * sr));
        avgK = 1.0 - std::exp (-1.0 / (0.4 * sr));
    }

    // procesa una muestra estereo en su lugar; sc = sidechain externo (o nullptr)
    inline void process (double* v, const double* sc) noexcept
    {
        if (! cur.power)
        {
            // apagado: sale igual, con la misma latencia
            for (int c = 0; c < 2; ++c) { delay[c][(size_t) dpos] = v[c]; }
            dpos = (dpos + 1) % (look + 1);
            for (int c = 0; c < 2; ++c) v[c] = delay[c][(size_t) dpos];
            return;
        }
        double x[2];
        for (int c = 0; c < 2; ++c)
        {
            x[c] = v[c] * inG;
            inPk = std::max (inPk, std::abs (x[c])); inSq += x[c] * x[c];
            x[c] = eqH[c].process (eqM[c].process (eqL[c].process (x[c])));
        }
        const double m = cur.masa;
        if (m > 1e-4)
        {
            // dinamica de tres bandas
            double band[2][3], det[2][3];
            for (int c = 0; c < 2; ++c)
            {
                double lo, rest, mid, hi;
                s1[c].process (x[c], lo, rest); s2[c].process (rest, mid, hi);
                band[c][0] = apLow[c].process (lo); band[c][1] = mid; band[c][2] = hi;
                if (cur.extSc && sc != nullptr)
                {
                    double l2, r2, m2, h2;
                    ss1[c].process (sc[c], l2, r2); ss2[c].process (r2, m2, h2);
                    det[c][0] = l2; det[c][1] = m2; det[c][2] = h2;
                }
                else for (int b = 0; b < 3; ++b) det[c][b] = band[c][b];
            }
            for (int b = 0; b < 3; ++b)
            {
                const double d = std::max (std::abs (det[0][b]), std::abs (det[1][b]));
                const double q = d * d * 2.0;                                   // seno: da la amplitud al cuadrado
                env[b] += (q - env[b]) * (q > env[b] ? aA[b] : aR[b]);
                bandSq[b] += band[0][b] * band[0][b] + band[1][b] * band[1][b];
                double gr = 0;
                if (cur.dyn)
                {
                    const double lv = 10.0 * std::log10 (std::max (env[b], 1e-24)), o = lv - tune::th[b], w = tune::knee[b], h = w * 0.5, sl = 1.0 - 1.0 / tune::ratio[b];
                    gr = o <= -h ? 0.0 : (o < h ? sl * (o + h) * (o + h) / (2 * w) : sl * o);
                    gr *= std::min (m, 2.0);
                }
                grNow[b] = std::max (grNow[b], gr);
                const double gl = dbToLin (-gr);
                band[0][b] *= gl; band[1][b] *= gl;
            }
            for (int c = 0; c < 2; ++c)
            {
                double y = band[c][0] + band[c][1] + band[c][2];
                y = colM[c].process (colH[c].process (colL[c].process (y)));
                x[c] = sat[c].process (y);
            }
            // ancho: lados de medios y agudos un poco mas abiertos, graves en mono
            // (el centro pasa por el mismo pasa-todo que los lados: la imagen no se mueve)
            const double M = midAp.process (0.5 * (x[0] + x[1]));
            double sLo, sHi; sideSplit.process (0.5 * (x[0] - x[1]), sLo, sHi);
            const double S2 = (1.0 - std::min (1.0, 0.5 * m)) * sLo + sHi + tune::sideHi * m * sideHp.process (sHi);
            x[0] = M + S2; x[1] = M - S2;
        }
        else for (int b = 0; b < 3; ++b) grNow[b] = std::max (grNow[b], 0.0);

        // limitador con anticipacion (la senal se retrasa 'look' muestras; la ganancia ya llega preparada)
        double need = 1.0;
        for (int c = 0; c < 2; ++c)
        {
            x[c] *= cur.limiter ? limInG : 1.0;
            const double a = std::abs (x[c]);
            if (cur.limiter && a * outG > ceil) need = std::min (need, ceil / (a * outG));
            delay[c][(size_t) dpos] = x[c];
        }
        gq[(size_t) dpos] = need;
        dpos = (dpos + 1) % (look + 1);
        double target = 1.0;
        for (double q : gq) target = std::min (target, q);        // minimo de la ventana (look es chico)
        if (target < limG) limG += (target - limG) * attL;
        else
        {
            const double r = relS + (relF - relS) * std::exp (-grAvg * 0.6);   // mucho tiempo limitando = vuelve mas lento
            limG += (target - limG) * r;
        }
        const double grDbNow = -linToDb (limG);
        grAvg += (grDbNow - grAvg) * avgK;
        limGrNow = std::max (limGrNow, grDbNow);
        for (int c = 0; c < 2; ++c)
        {
            double y = delay[c][(size_t) dpos] * limG * outG;
            if (cur.limiter) y = std::clamp (y, -ceil, ceil);          // seguridad: nunca pasa del techo
            outPk = std::max (outPk, std::abs (y)); outSq += y * y;
            v[c] = y;
        }
        ++count;
    }

    // medidores: se leen y se reinician una vez por bloque
    struct Meters { double inPk, inRms, outPk, outRms, gr[3], limGr, share[3]; };
    Meters take()
    {
        Meters mt {};
        const double n = std::max (1.0, (double) count);
        mt.inPk = linToDb (inPk); mt.inRms = 10.0 * std::log10 (std::max (inSq / (2 * n), 1e-24));
        mt.outPk = linToDb (outPk); mt.outRms = 10.0 * std::log10 (std::max (outSq / (2 * n), 1e-24));
        double tot = 0; for (double b : bandSq) tot += b;
        for (int b = 0; b < 3; ++b) { mt.gr[b] = grNow[b]; mt.share[b] = 10.0 * std::log10 (std::max (bandSq[b], 1e-24) / std::max (tot, 1e-24)); }
        mt.limGr = limGrNow;
        inPk = outPk = inSq = outSq = 0; count = 0; limGrNow = 0;
        for (int b = 0; b < 3; ++b) { grNow[b] = 0; bandSq[b] = 0; }
        return mt;
    }
    double eqResponseDb (double f) const
    {
        return linToDb (eqL[0].magAt (sr, f) * eqM[0].magAt (sr, f) * eqH[0].magAt (sr, f));
    }

private:
    static void juceIgnore (int) {}
    double sr = 48000;
    Settings cur;
    Bq eqL[2], eqM[2], eqH[2], colL[2], colH[2], colM[2];
    LR4 s1[2], s2[2], ss1[2], ss2[2];
    AP4 apLow[2];
    Sat sat[2];
    LR4 sideSplit; AP4 midAp; Bq sideHp;
    double env[3] {}, aA[3] {}, aR[3] {};
    std::vector<double> delay[2], gq;
    int look = 72, dpos = 0;
    double limG = 1, grAvg = 0, attL = 0.1, relF = 0.001, relS = 0.0001, avgK = 0.0001;
    double inG = 1, outG = 1, limInG = 1, ceil = 0.9886;
    double inPk = 0, outPk = 0, inSq = 0, outSq = 0, grNow[3] {}, bandSq[3] {}, limGrNow = 0;
    long count = 0;
};
} // namespace sing
