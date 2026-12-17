#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <vector>
#include <deque>
#include <functional>
#include <complex>
#include "SingCal.h"

// TOP SINGULARIDAD (AnalogHM): procesador para el bus de mezcla y el master. Doble precision.
//
// Cadena: ENTRADA -> EQ de tres perillas (graves, cuerpo, aire) -> MASA (0 a 200 %: tres bandas con su curva
// de ganancia segun el nivel -sube lo bajito y frena lo fuerte-, saturacion suave de armonicos impares y lados
// mas abiertos en los agudos) -> LIMITE (ganancia hacia un limitador con anticipacion de 1.5 ms, techo -0.1 dBFS)
// -> SALIDA. La latencia (1.5 ms) es fija y se informa al DAW. Con la MASA en 0 la parte de caracter no hace nada.
// Las curvas de las bandas, los cortes y el EQ estan medidos de una referencia (SingCal.h).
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
    void shelf (double sr, double f, double db, bool high, double S = 1.0)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * f / sr, c = std::cos (w), s = std::sin (w);
        const double al = s / 2 * std::sqrt ((A + 1 / A) * (1 / S - 1) + 2), sa = 2 * std::sqrt (A) * al;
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

// FFT compleja radix 2 (sin dependencias)
inline void fftInPlace (std::vector<std::complex<double>>& a, bool inverse)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = 2 * kPi / (double) len * (inverse ? 1 : -1);
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v; a[i + k + len / 2] = u - v; w *= wl;
            }
        }
    }
    if (inverse) for (auto& v : a) v /= (double) n;
}

// filtro de fase lineal con convolucion por particiones (bloques de 256). Retraso = 256 + taps/2.
// Un mismo espectro de entrada alimenta dos filtros (graves y agudos de la division en tres bandas).
class LinPhase2
{
public:
    static constexpr int B = 256, N = 2 * B;
    // tau: fraccion de muestra de retraso extra (la referencia la tiene por su sobremuestreo)
    void design (int taps, const std::function<double (double)>& magLo, const std::function<double (double)>& magHi, double sr, double tau = 0.0)
    {
        T = taps; P = T / B;
        auto make = [&] (const std::function<double (double)>& mag, std::vector<std::complex<double>>& Hp)
        {
            std::vector<std::complex<double>> h ((size_t) T);
            for (int k = 0; k < T; ++k)
            {
                const int kk = k <= T / 2 ? k : k - T;
                const double f = std::abs (kk) * sr / T, w = 2 * kPi * kk / T;
                h[(size_t) k] = mag (f) * std::polar (1.0, -w * tau);
            }
            fftInPlace (h, true);                                 // respuesta de fase cero (real y simetrica)
            std::vector<double> ir ((size_t) T);
            for (int i = 0; i < T; ++i)
            {
                const int j = (i + T / 2) % T;                       // centrada en T/2
                const double w = 0.42 - 0.5 * std::cos (2 * kPi * i / (T - 1)) + 0.08 * std::cos (4 * kPi * i / (T - 1));   // Blackman
                ir[(size_t) i] = h[(size_t) j].real() * w;
            }
            Hp.assign ((size_t) (P * N), {});
            for (int p = 0; p < P; ++p)
            {
                std::vector<std::complex<double>> blk ((size_t) N);
                for (int i = 0; i < B; ++i) blk[(size_t) i] = ir[(size_t) (p * B + i)];
                fftInPlace (blk, false);
                for (int k = 0; k < N; ++k) Hp[(size_t) (p * N + k)] = blk[(size_t) k];
            }
        };
        make (magLo, Hlo); make (magHi, Hhi); make ([] (double) { return 1.0; }, Hall);
        reset();
    }
    void reset()
    {
        fdl.assign ((size_t) (P * N), {}); prevIn.assign ((size_t) B, 0.0); curIn.assign ((size_t) B, 0.0);
        outLo.assign ((size_t) B, 0.0); outHi.assign ((size_t) B, 0.0); outAll.assign ((size_t) B, 0.0); pos = 0; slot = 0;
    }
    int latency() const { return B + T / 2; }
    double lastLo = 0, lastHi = 0, lastAll = 0;
    inline void process (double x, double& lo, double& hi) noexcept
    {
        curIn[(size_t) pos] = x;
        lo = lastLo = outLo[(size_t) pos]; hi = lastHi = outHi[(size_t) pos]; lastAll = outAll[(size_t) pos];
        if (++pos == B) { compute(); pos = 0; }
    }
private:
    void compute()
    {
        std::vector<std::complex<double>>& X = work;
        X.assign ((size_t) N, {});
        for (int i = 0; i < B; ++i) { X[(size_t) i] = prevIn[(size_t) i]; X[(size_t) (B + i)] = curIn[(size_t) i]; }
        fftInPlace (X, false);
        std::copy (X.begin(), X.end(), fdl.begin() + (std::ptrdiff_t) (slot * N));
        accLo.assign ((size_t) N, {}); accHi.assign ((size_t) N, {}); accAll.assign ((size_t) N, {});
        for (int p = 0; p < P; ++p)
        {
            const auto* xx = fdl.data() + (size_t) (((slot - p + P) % P) * N);
            const auto* hl = Hlo.data() + (size_t) (p * N);
            const auto* hh = Hhi.data() + (size_t) (p * N);
            const auto* ha = Hall.data() + (size_t) (p * N);
            for (int k = 0; k < N; ++k) { accLo[(size_t) k] += xx[k] * hl[k]; accHi[(size_t) k] += xx[k] * hh[k]; accAll[(size_t) k] += xx[k] * ha[k]; }
        }
        fftInPlace (accLo, true); fftInPlace (accHi, true); fftInPlace (accAll, true);
        for (int i = 0; i < B; ++i) { outLo[(size_t) i] = accLo[(size_t) (B + i)].real(); outHi[(size_t) i] = accHi[(size_t) (B + i)].real(); outAll[(size_t) i] = accAll[(size_t) (B + i)].real(); }
        std::swap (prevIn, curIn);
        slot = (slot + 1) % P;
    }
    int T = 4096, P = 16, pos = 0, slot = 0;
    std::vector<std::complex<double>> Hlo, Hhi, Hall, fdl, work, accLo, accHi, accAll;
    std::vector<double> prevIn, curIn, outLo, outHi, outAll;
};

namespace tune
{
    // tiempos de las tres bandas (ms)
    inline double att[3] { 400.0, 80.0, 1.0 }, rel[3] { 8.0, 160.0, 30.0 };
    // saturacion: impares (tanh) en cada banda; fuerza al 100 % de MASA
    inline double satG[3] { 1.11, 1.21, 1.57 }, satCurve = 0.47;
    // lados: ganancia extra de los lados en cada banda (dB) para MASA 0/50/100/150/200 %
    inline double wideDb[5][3] { { 0, 0, 0 }, { -0.08, 0.34, 1.70 }, { -0.19, 0.55, 3.16 }, { -0.25, 1.01, 3.77 }, { -0.30, 2.02, 4.01 } };
    inline double fracDelay = 0.293;
    inline bool truePeak = true;
    inline bool rmsDet[3] { false, false, true };   // detector de picos o eficaz (RMS x raiz de 2: en un seno da la amplitud)      // retraso fraccional de la referencia (muestras)
    // limitador
    inline double ceilingDb = -0.1, lookMs = 0.3, relFastMs = 0.3, relSlowMs = 80.0;
}

inline double tab (const float* t, double u) noexcept
{
    const double x = (u - cal::k0) / cal::kStep;
    if (x <= 0.0) return t[0];
    if (x >= cal::nk - 1) return t[cal::nk - 1];
    const int i = (int) x; const double f = x - i;
    return t[i] + (t[i + 1] - t[i]) * f;
}

struct Settings
{
    double inputDb = 0, lowDb = 0, midDb = 0, highDb = 0;
    double masa = 1.0;            // 0..2
    bool dyn = true, extSc = false, limiter = true, power = true;
    double limInDb = 0, outDb = 0;
};

// saturacion suave simetrica (solo armonicos impares): tanh con pendiente 1 en senal chica.
// Antialias ADAA1 solo sobre la parte que agrega la saturacion: la senal limpia pasa sin el promedio del ADAA
// (asi los agudos no pierden nada).
struct Sat
{
    double g = 1.0, xp = 0;
    void prepare (double) { xp = 0; }
    void set (double drive) { g = drive; }
    static inline double lc (double z) noexcept { const double a = std::abs (z); return a + std::log1p (std::exp (-2 * a)) - 0.6931471805599453; }
    inline double process (double x) noexcept
    {
        if (g < 1e-3) { xp = x; return x; }
        const double d = x - xp;
        double v;
        if (std::abs (d) > 1e-6) v = (lc (g * x) - lc (g * xp)) / (g * g * d);
        else v = std::tanh (g * 0.5 * (x + xp)) / g;
        const double r = v - 0.5 * (x + xp);          // solo lo que agrega la saturacion
        xp = x;
        return x + r;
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
            // division en tres bandas de fase lineal (como la referencia): graves y agudos por FIR, medios = el resto
            const int taps = sr <= 50000.0 ? 4096 : sr <= 100000.0 ? 8192 : 16384;
            const double f1 = cal::x1, f2 = cal::x2;
            lin[c].design (taps, [f1] (double f) { return 1.0 / (1.0 + std::pow (f / f1, 4.0)); },
                                 [f2] (double f) { const double q = std::pow (f / f2, 4.0); return q / (1.0 + q); }, sr, tune::fracDelay);
            ss1[c].prepare (sr, cal::x1); ss2[c].prepare (sr, cal::x2);
            for (auto& q : bsat[c]) q.prepare (sr);
            delay[c].assign ((size_t) look + 1, 0.0);
        }
        dly = lin[0].latency() + 8;      // + 8 del detector de pico real
        for (int c = 0; c < 2; ++c) std::fill (std::begin (hist[c]), std::end (hist[c]), 0.0);
        hpos = 0;
        for (int fi = 0; fi < 3; ++fi)
        {
            const double fr = 0.25 * (fi + 1);
            double sum = 0;
            for (int k = 0; k < 16; ++k)
            {
                const double t = (double) (k - 7) - fr, w = 0.5 + 0.5 * std::cos (kPi * t / 8.5);
                tpH[fi][k] = (std::abs (t) < 1e-9 ? 1.0 : std::sin (kPi * t) / (kPi * t)) * w; sum += tpH[fi][k];
            }
            for (int k = 0; k < 16; ++k) tpH[fi][k] /= sum;
        }
        for (int c = 0; c < 2; ++c) { xd[c].assign ((size_t) dly + 1, 0.0); scd[c].assign ((size_t) dly + 1, 0.0); byp[c].assign ((size_t) (dly + look) + 1, 0.0); }
        xpos = 0; bpos = 0;

        gq.assign ((size_t) look + 1, 1.0);
        dpos = 0; limG = 1; grAvg = 0;
        for (auto& e : env) e = 0;
        for (auto& e : ms) e = 0;
        juceIgnore (maxBlock);
        set (cur, true);
    }
    int latency() const { return dly + look; }

    void set (const Settings& s, bool force = false)
    {
        const bool eq = force || s.lowDb != cur.lowDb || s.midDb != cur.midDb || s.highDb != cur.highDb;
        const bool col = force || s.masa != cur.masa;
        cur = s;
        if (eq) for (int c = 0; c < 2; ++c)
        {
            eqL[c].shelf (sr, cal::lowHz, s.lowDb, false, cal::shelfS);
            eqM[c].peak (sr, cal::midHz, cal::midQ, s.midDb);
            eqH[c].shelf (sr, std::min (cal::highHz, sr * 0.45), s.highDb, true, cal::shelfS);
        }
        if (col)
        {
            const double m = std::clamp (s.masa, 0.0, 2.0);
            for (int c = 0; c < 2; ++c) for (int b = 0; b < 3; ++b) bsat[c][b].set (tune::satG[b] * std::pow (std::min (1.0, m), tune::satCurve));
            satOn = m > 1e-4;
            // tabla de MASA: entre dos de las medidas (0, 50, 100, 150, 200 %)
            const double xi = m * 2.0; tIdx = std::min (3, (int) xi); tFrac = xi - tIdx;
            for (int b = 0; b < 3; ++b)
                wideG[b] = dbToLin (tune::wideDb[tIdx][b] + (tune::wideDb[tIdx + 1][b] - tune::wideDb[tIdx][b]) * tFrac);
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
            const int L = dly + look;
            for (int c = 0; c < 2; ++c) byp[c][(size_t) bpos] = v[c];
            bpos = (bpos + 1) % (L + 1);
            for (int c = 0; c < 2; ++c) v[c] = byp[c][(size_t) bpos];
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
        // division de fase lineal (siempre corre: la latencia no cambia con la MASA)
        double band[2][3], det[2][3];
        for (int c = 0; c < 2; ++c)
        {
            double lo, hi;
            lin[c].process (x[c], lo, hi);
            xd[c][(size_t) xpos] = x[c];
            scd[c][(size_t) xpos] = sc != nullptr ? sc[c] : 0.0;
        }
        xpos = (xpos + 1) % (dly + 1);
        for (int c = 0; c < 2; ++c) x[c] = lin[c].lastAll;      // la entrada con el mismo retraso que las bandas
        if (m > 1e-4)
        {
            // tres bandas con su curva de ganancia medida
            for (int c = 0; c < 2; ++c)
            {
                band[c][0] = lin[c].lastLo; band[c][2] = lin[c].lastHi; band[c][1] = x[c] - band[c][0] - band[c][2];
                if (cur.extSc && sc != nullptr)
                {
                    double l2, r2, m2, h2;
                    ss1[c].process (scd[c][(size_t) xpos], l2, r2); ss2[c].process (r2, m2, h2);
                    det[c][0] = l2; det[c][1] = m2; det[c][2] = h2;
                }
                else for (int b = 0; b < 3; ++b) det[c][b] = band[c][b];
            }
            for (int b = 0; b < 3; ++b)
            {
                double d = std::max (std::abs (det[0][b]), std::abs (det[1][b]));
                if (tune::rmsDet[b]) { d = 2.0 * d * d; ms[b] += (d - ms[b]) * (d > ms[b] ? aA[b] : aR[b]); env[b] = std::sqrt (ms[b]); }
                else env[b] += (d - env[b]) * (d > env[b] ? aA[b] : aR[b]);
                bandSq[b] += band[0][b] * band[0][b] + band[1][b] * band[1][b];
                const double u = cur.dyn ? linToDb (env[b]) : -200.0;
                const double g0 = tab (cal::gain[tIdx][b], u), g1 = tab (cal::gain[tIdx + 1][b], u);
                const double gdb = g0 + (g1 - g0) * tFrac;
                const double flat = tab (cal::gain[tIdx][b], -200.0) + (tab (cal::gain[tIdx + 1][b], -200.0) - tab (cal::gain[tIdx][b], -200.0)) * tFrac;
                grNow[b] = std::max (grNow[b], flat - gdb);                       // cuanto frena respecto de lo bajito
                const double gl = dbToLin (gdb);
                band[0][b] *= gl; band[1][b] *= gl;
                // lados de cada banda un poco mas abiertos (sigue siendo de fase lineal)
                {
                    const double M = 0.5 * (band[0][b] + band[1][b]), S = 0.5 * (band[0][b] - band[1][b]) * wideG[b];
                    band[0][b] = M + S; band[1][b] = M - S;
                }
                // saturacion suave de cada banda por separado (menos intermodulacion que saturar todo junto)
                if (satOn) { band[0][b] = bsat[0][b].process (band[0][b]); band[1][b] = bsat[1][b].process (band[1][b]); }
            }
            for (int c = 0; c < 2; ++c) x[c] = band[c][0] + band[c][1] + band[c][2];
        }
        else for (int b = 0; b < 3; ++b) grNow[b] = std::max (grNow[b], 0.0);

        // limitador con anticipacion (la senal se retrasa 'look' muestras; la ganancia ya llega preparada)
        // el detector mira el pico real entre muestras (4x interpolado), por eso todo va 8 muestras atrasado
        double need = 1.0;
        for (int c = 0; c < 2; ++c)
        {
            x[c] *= cur.limiter ? limInG : 1.0;
            hist[c][(size_t) hpos] = x[c];
            const int ci = (hpos + 16 - 8) & 15;
            const double s0 = hist[c][(size_t) ci];
            double a = std::abs (s0);
            if (tune::truePeak && cur.limiter)
                for (int fi = 0; fi < 3; ++fi)
                {
                    double v = 0;
                    for (int k = 0; k < 16; ++k) v += hist[c][(size_t) ((ci - 7 + k + 32) & 15)] * tpH[fi][k];
                    a = std::max (a, std::abs (v));
                }
            if (cur.limiter && a * outG > ceil) need = std::min (need, ceil / (a * outG));
            delay[c][(size_t) dpos] = s0;
        }
        hpos = (hpos + 1) & 15;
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
    Bq eqL[2], eqM[2], eqH[2];
    double wideG[3] { 1, 1, 1 };
    int tIdx = 2; double tFrac = 0; bool satOn = true;
    LR4 ss1[2], ss2[2];
    LinPhase2 lin[2];
    std::vector<double> xd[2], scd[2], byp[2];
    int dly = 0, xpos = 0, bpos = 0, hpos = 0;
    double hist[2][16] {}, tpH[3][16] {};
    Sat bsat[2][3];
    double env[3] {}, ms[3] {}, aA[3] {}, aR[3] {};
    std::vector<double> delay[2], gq;
    int look = 72, dpos = 0;
    double limG = 1, grAvg = 0, attL = 0.1, relF = 0.001, relS = 0.0001, avgK = 0.0001;
    double inG = 1, outG = 1, limInG = 1, ceil = 0.9886;
    double inPk = 0, outPk = 0, inSq = 0, outSq = 0, grNow[3] {}, bandSq[3] {}, limGrNow = 0;
    long count = 0;
};
} // namespace sing
