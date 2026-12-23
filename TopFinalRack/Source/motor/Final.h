#pragma once
// La salida final: recortador CL-1, limitador LM-4, guardia de true peak y dither. Esta etapa es digital a proposito:
// es la que protege el archivo y no puede dejar pasar ni un pico.
#include "Vec2.h"

namespace tfr
{
namespace clip
{
struct Params { double shareDb = 2.0, knee = 0.35; };
inline double soft (double x, double thr, double kneeDb)
{
    const double a = std::abs (x);
    if (kneeDb < 0.05) return a > thr ? std::copysign (thr, x) : x;
    const double kn = thr * dbToGain (-kneeDb);
    if (a <= kn) return x;
    const double r = thr - kn;
    return std::copysign (kn + r * std::tanh ((a - kn) / r), x);
}
class Stage
{
public:
    void prepare (double) {}
    void reset() { shaved = 0; }
    void set (const Params& n, double ceilingGain) { p = n; thr = ceilingGain * dbToGain (clampd (p.shareDb, 0, 6)); kneeDb = 6.0 * clampd (p.knee, 0, 1); kn = thr * dbToGain (-kneeDb); }
    inline void process (double* v)
    {
        for (int i = 0; i < 2; ++i)
        {
            const double a = std::abs (v[i]);
            if (a <= kn) continue;
            const double y = soft (v[i], thr, kneeDb);
            shaved = std::max (shaved, a / std::max (1.0e-9, std::abs (y)));
            v[i] = y;
        }
    }
    double takeShavedDb() { const double d = gainToDb (std::max (1.0, shaved)); shaved = 0; return d; }
private:
    Params p; double thr = 1, kneeDb = 2, kn = 0.5, shaved = 0;
};
} // namespace clip

// ============================================================================================================
// Motor de limitador de pared (sirve al LM-4 y a la guardia de true peak).
//  1. ganancia necesaria por muestra: g = min (1, techo / |x|) (enlace estereo ajustable)
//  2. minimo deslizante en una ventana de N muestras (mira N-1 hacia adelante)
//  3. soltado en dB de dos etapas: rapida (los golpes sueltan enseguida) y lenta (lo sostenido no bombea)
//  4. promedio en cascada (2 cajas, largo total N): la bajada empieza antes del pico como una curva suave
//  Como cada promedio solo mezcla valores menores o iguales que la ganancia necesaria de la muestra que se
//  esta tocando, la salida nunca pasa del techo (no hay "overshoot").
// ============================================================================================================
class SlidingMin
{
public:
    void prepare (int maxN) { cap = std::max (2, maxN + 2); val.assign ((size_t) cap, 1.0); idx.assign ((size_t) cap, 0); clear(); }
    void clear() { head = tail = 0; t = 0; }
    inline double push (double x, int N)
    {
        // cola monotona (indices crecientes, valores crecientes): el frente es el minimo de la ventana
        while (size() > 0 && val[(size_t) back()] >= x) tail = (tail - 1 + cap) % cap;
        val[(size_t) tail] = x; idx[(size_t) tail] = t; tail = (tail + 1) % cap;
        while (idx[(size_t) head] <= t - N) head = (head + 1) % cap;
        ++t;
        return val[(size_t) head];
    }
private:
    int size() const { return (tail - head + cap) % cap; }
    int back() const { return (tail - 1 + cap) % cap; }
    std::vector<double> val; std::vector<int64_t> idx;
    int cap = 2, head = 0, tail = 0; int64_t t = 0;
};
class BoxAvg
{
public:
    void prepare (int maxN) { buf.assign ((size_t) std::max (1, maxN), 1.0); N = 1; clear(); }
    void clear() { std::fill (buf.begin(), buf.end(), 1.0); sum = (double) N; pos = 0; cnt = 0; }
    void setLength (int n)
    {
        n = std::clamp (n, 1, (int) buf.size());
        if (n == N) return;
        double m = 1.0; for (int i = 0; i < N; ++i) m = std::min (m, buf[(size_t) i]);   // conservador: nunca sube la ganancia
        N = n; std::fill (buf.begin(), buf.end(), m); sum = m * (double) N; pos = 0; cnt = 0;
    }
    inline double push (double x)
    {
        sum += x - buf[(size_t) pos]; buf[(size_t) pos] = x; if (++pos >= N) pos = 0;
        if (++cnt >= 4096) { cnt = 0; sum = 0; for (int i = 0; i < N; ++i) sum += buf[(size_t) i]; }   // sin deriva
        return sum / (double) N;
    }
private:
    std::vector<double> buf; double sum = 1; int N = 1, pos = 0, cnt = 0;
};

class Brickwall
{
public:
    // maxN: ventana maxima (la latencia fija es maxN-1 muestras)
    void prepare (double sr, int maxN)
    {
        fs = sr; maxWin = std::max (2, maxN); delay = maxWin - 1;
        for (int c = 0; c < 2; ++c)
        {
            mins[(size_t) c].prepare (maxWin); a1[(size_t) c].prepare (maxWin); a2[(size_t) c].prepare (maxWin);
            audio[(size_t) c].assign ((size_t) std::max (1, delay + 1), 0.0);
            gdl[(size_t) c].assign ((size_t) std::max (1, maxWin + 1), 1.0);
        }
        setWindow (maxWin); setRelease (0.15, 0.010, 0.6); reset();
    }
    void reset()
    {
        for (int c = 0; c < 2; ++c) { mins[(size_t) c].clear(); a1[(size_t) c].clear(); a2[(size_t) c].clear(); std::fill (audio[(size_t) c].begin(), audio[(size_t) c].end(), 0.0); std::fill (gdl[(size_t) c].begin(), gdl[(size_t) c].end(), 1.0); fast[(size_t) c] = slow[(size_t) c] = 0; }
        apos = 0; gpos = 0; gLow = 1;
    }
    int latency() const { return delay; }
    void setWindow (int n)
    {
        n = std::clamp (n, 2, maxWin);
        if (n == N) return;
        N = n; n1 = (N + 1) / 2 + 1; n2 = N + 1 - n1; if (n2 < 1) { n2 = 1; n1 = N; }
        for (int c = 0; c < 2; ++c) { a1[(size_t) c].setLength (n1); a2[(size_t) c].setLength (n2); }
        gextra = delay - (N - 1);
    }
    // slowSec: soltado de la etapa lenta; fastSec: de la rapida; slowAttackSec: cuanto tarda la lenta en cargarse
    void setRelease (double slowSec, double fastSec, double slowAttackSec)
    {
        auto co = [this] (double s) { return 1.0 - std::exp (-1.0 / (std::max (1.0e-5, s) * fs)); };
        aFast = co (fastSec); aSlowR = co (slowSec); aSlowA = co (slowAttackSec);
    }
    void setCeiling (double g) { ceil = g; }
    void setLink (double l) { link = clampd (l, 0, 1); }
    // need: ganancia necesaria ya calculada por canal (para la guardia, que mide true peak); x: audio a demorar
    inline void processNeed (double* x, const double* need)
    {
        const double lk = std::min (need[0], need[1]);
        double gmin = 1.0;
        for (int c = 0; c < 2; ++c)
        {
            const double nd = link * lk + (1.0 - link) * need[c];
            const double h = mins[(size_t) c].push (nd, N);
            const double hd = h >= 1.0 ? 0.0 : -fgdb (h);                 // dB de reduccion necesaria (>= 0)
            double& f = fast[(size_t) c]; double& s = slow[(size_t) c];
            f = hd > f ? hd : f + (hd - f) * aFast;
            s += (hd - s) * (hd > s ? aSlowA : aSlowR);
            const double rd = std::max (f, std::min (s, f + 24.0));
            const double r = rd > 1.0e-7 ? fdb (-rd - 1.0e-6) : 1.0;
            double gsm = a2[(size_t) c].push (a1[(size_t) c].push (r));
            // demora extra de la ganancia cuando la ventana es mas corta que la maxima
            auto& gd = gdl[(size_t) c];
            if (gextra > 0) { const double o = gd[(size_t) gpos]; gd[(size_t) gpos] = gsm; gsm = o; }
            auto& ab = audio[(size_t) c];
            const double old = ab[(size_t) apos]; ab[(size_t) apos] = x[c];
            x[c] = old * gsm;
            gmin = std::min (gmin, gsm);
        }
        if (delay > 0 && ++apos >= delay) apos = 0;
        if (delay == 0) apos = 0;
        if (gextra > 0 && ++gpos >= gextra) gpos = 0;
        gLow = std::min (gLow, gmin);
    }
    inline void process (double* x)
    {
        const double need[2] { std::min (1.0, ceil / std::max (1.0e-12, std::abs (x[0]))), std::min (1.0, ceil / std::max (1.0e-12, std::abs (x[1]))) };
        processNeed (x, need);
    }
    double takeGrDb() { const double g = -gainToDb (gLow); gLow = 1; return g; }
private:
    double fs = 192000, ceil = 1, link = 1, aFast = 0, aSlowA = 0, aSlowR = 0, gLow = 1;
    int maxWin = 2, delay = 1, N = 0, n1 = 1, n2 = 1, gextra = 0, apos = 0, gpos = 0;
    std::array<SlidingMin, 2> mins; std::array<BoxAvg, 2> a1, a2;
    std::array<std::vector<double>, 2> audio, gdl;
    std::array<double, 2> fast {}, slow {};
};

// ============================================================================================================
// 06  LM-4: limitador final. EMPUJE (lo que sube el volumen), TECHO, ATAQUE (largo de la anticipacion), SOLTADO,
// ENLACE estereo y ESTILO:
//   TRANSPARENTE: la etapa rapida casi igual que la lenta, enlace total -> sin distorsion en graves
//   GOLPE: suelta los golpes rapido (6 ms) y deja la etapa lenta para lo sostenido -> mas pegada
//   DENSO: soltado muy rapido (2.5 ms) y lenta corta -> mas volumen, mas densidad (y algo de distorsion)
// ============================================================================================================
namespace lim
{
struct Params { double pushDb = 0, ceilDb = -1.0, attMs = 1.5, relMs = 150, link = 1.0; int style = 1; };
class Stage
{
public:
    static constexpr double maxAttMs = 5.0;
    void prepare (double sr, int baseDivisor)
    {
        fs = sr;
        // ventana maxima con latencia multiplo del factor de sobremuestreo (latencia entera a la frecuencia base)
        int d = (int) std::ceil (maxAttMs * 0.001 * fs);
        d = ((d + baseDivisor - 1) / baseDivisor) * baseDivisor;
        bw.prepare (fs, d + 1);
        aPush = 1.0 - std::exp (-1.0 / (0.02 * fs));
        set (p, true); bw.reset();
    }
    int latency() const { return bw.latency(); }
    void reset() { bw.reset(); }
    void set (const Params& n, bool force = false)
    {
        const bool rch = force || n.relMs != p.relMs || n.style != p.style || n.attMs != p.attMs;
        p = n;
        push = dbToGain (clampd (p.pushDb, 0, 24));
        ceil = dbToGain (clampd (p.ceilDb, -6, 0)) * dbToGain (-0.10);    // la guardia final cubre los ultimos 0.1 dB
        bw.setCeiling (off ? 1.0e6 : ceil);
        bw.setLink (p.style == 0 ? 1.0 : p.link);
        bw.setWindow ((int) std::round (clampd (p.attMs, 0.3, maxAttMs) * 0.001 * fs) + 1);
        if (rch)
        {
            const double rel = clampd (p.relMs, 10, 1000) * 0.001;
            if (p.style == 0)      bw.setRelease (rel, rel * 0.6, 0.080);
            else if (p.style == 1) bw.setRelease (rel, 0.006, 0.060);
            else                   bw.setRelease (rel * 0.5, 0.0025, 0.040);
        }
    }
    // apagado: misma demora (la latencia no cambia), sin empuje ni limite
    void bypass (bool b) { off = b; bw.setCeiling (off ? 1.0e6 : ceil); }
    void snapPush() { pushCur = off ? 1.0 : push; }
    // el EMPUJE va antes del recortador (el recortador afeita lo que el empuje lleva sobre el techo)
    inline void applyPush (double* v)
    {
        const double tgt = off ? 1.0 : push;
        pushCur += (tgt - pushCur) * aPush;
        v[0] *= pushCur; v[1] *= pushCur;
    }
    inline void process (double* v) { bw.process (v); }
    double takeGrDb() { return bw.takeGrDb(); }
    double ceilingGain() const { return ceil; }
private:
    double fs = 192000, push = 1, pushCur = 1, aPush = 0.0002, ceil = 1;
    bool off = false;
    Params p; Brickwall bw;
};
} // namespace lim

// ============================================================================================================
// Guardia de true peak (a la frecuencia original, despues del filtro de bajada): interpola x4 cada muestra con
// un FIR polifasico (el metodo de BS.1770) y baja la ganancia con el mismo motor de pared, ventana corta.
// ============================================================================================================
class TruePeakGuard
{
public:
    static constexpr int taps = 28, phases = 4, center = 14;   // el FIR mira 'center' muestras hacia atras
    void prepare (double sr)
    {
        fs = sr;
        const int N = taps * phases;
        std::array<double, taps * phases> c {};
        for (int n = 0; n < N; ++n)
        {
            const double t = ((double) n - (N - 1) * 0.5) / phases;
            const double sinc = std::abs (t) < 1e-9 ? 1.0 : std::sin (kPi * t) / (kPi * t);
            const double q = 2.0 * n / (N - 1) - 1.0; auto i0 = [] (double z) { double s_ = 1, t_ = 1; for (int k = 1; k < 24; ++k) { t_ *= z * z / (4.0 * k * k); s_ += t_; } return s_; }; const double w = i0 (4.6 * std::sqrt (std::max (0.0, 1.0 - q * q))) / i0 (4.6);      // Kaiser
            c[(size_t) n] = sinc * w;
        }
        for (int p = 0; p < phases; ++p)
        {
            double s = 0;
            for (int k = 0; k < taps; ++k) s += c[(size_t) (p + k * phases)];
            for (int k = 0; k < taps; ++k) h[(size_t) p][(size_t) k] = c[(size_t) (p + k * phases)] / s;
        }
        win = std::max (8, (int) std::round (0.00035 * fs));
        bw.prepare (fs, win + 4);
        bw.setRelease (0.050, 0.004, 0.020); bw.setLink (1.0);
        for (auto& d : pre) d.assign ((size_t) (center + 1), 0.0);
        reset();
    }
    int latency() const { return bw.latency() + center + 1; }
    void reset() { for (auto& b : buf) b.fill (0); pos = 0; bw.reset(); for (auto& d : pre) std::fill (d.begin(), d.end(), 0.0); ppos = 0; for (auto& q : last) q.fill (0); }
    void setCeiling (double g) { ceil = g * 0.9886; }      // 0.1 dB de margen: entre los cuatro puntos interpolados aun cabe un pelo
    inline double tpOf (int c, double x)
    {
        auto& b = buf[(size_t) c];
        b[(size_t) pos] = b[(size_t) (pos + taps)] = x;
        double pk = 0;
        for (int p = 0; p < phases; ++p)
        {
            double y = 0;
            for (int k = 0; k < taps; ++k) y += h[(size_t) p][(size_t) k] * b[(size_t) (pos + taps - k)];
            pk = std::max (pk, std::abs (y));
        }
        // la muestra misma (t - center): los 4 puntos interpolados caen entre muestras, no encima
        return std::max (pk, std::abs (b[(size_t) (pos + taps - center)]));
    }
    inline void process (double* v)
    {
        double need[2];
        for (int c = 0; c < 2; ++c)
        {
            // pico verdadero alrededor de la muestra que sale de la demora 'center' (y sus vecinas)
            auto& L = last[(size_t) c];
            L[2] = L[1]; L[1] = L[0]; L[0] = tpOf (c, v[c]);
            const double pk = std::max ({ L[0], L[1], L[2] });
            need[c] = std::min (1.0, ceil / std::max (1.0e-12, pk));
            auto& d = pre[(size_t) c];
            const double o = d[(size_t) ppos]; d[(size_t) ppos] = v[c]; v[c] = o;
        }
        if (++ppos >= center + 1) ppos = 0;
        if (++pos >= taps) pos = 0;
        bw.processNeed (v, need);
        // red de seguridad final (nunca deberia actuar): recorte a +0.05 dB sobre el techo
        const double lim = ceil * 1.00577;
        for (int c = 0; c < 2; ++c) v[c] = clampd (v[c], -lim, lim);
    }
    double takeGrDb() { return bw.takeGrDb(); }
private:
    double fs = 48000, ceil = 1;
    int win = 16, pos = 0, ppos = 0;
    std::array<std::array<double, taps>, phases> h {};
    std::array<std::array<double, taps * 2 + 1>, 2> buf {};
    std::array<std::vector<double>, 2> pre;
    std::array<std::array<double, 3>, 2> last {};
    Brickwall bw;
};

// ---------------------------------------------------------------- dither TPDF (opcional, al final)
struct Dither
{
    uint32_t s = 0x12345678u;
    inline double rnd() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (double) s / 4294967296.0; }
    inline double process (double x, int bits)
    {
        if (bits <= 0) return x;
        const double q = 1.0 / (double) (1 << (bits - 1));
        return x + (rnd() - rnd()) * q;
    }
};
} // namespace tfr
