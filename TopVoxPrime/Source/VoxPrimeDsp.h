#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <vector>
#include "L3aDsp.h"     // celda optica T4 (fisica), etapas con ADAA, trafos y biquads analogicos (Top 3A)
#include "EqDsp.h"      // red pasiva completa por analisis nodal (Top EQ-1A)

// ============================================================================================================
// TOP VOX PRIME (AnalogHM): cadena vocal completa en un solo plugin, en el orden clasico de mezcla de voz:
//   1 ENTRADA     ganancia (+-24 dB) y fase
//   2 LIMPIEZA    paso alto Butterworth de 12 a 48 dB/oct + corte de "caja" (campana con Q)
//   3 GRAFICA     10 bandas por octava (31 Hz-16 kHz) con caracter SOLIDO (Q proporcional) o VALVULA (Q ancho)
//                 + PRE: etapa de preamplificador que colorea (volumen compensado)
//   4 DE-ESSER    de banda partida: solo baja la banda DESDE-HASTA (cruces Linkwitz-Riley con suma plana)
//   5 PASIVA      EQ pasiva a valvulas: el circuito completo del Top EQ-1A (el truco de subir y bajar graves sale solo)
//   6 OPTICO      compresor optico a valvulas: celda T4 simulada por fisica (ataque segun nivel, liberacion en dos
//                 etapas, memoria), COMP/LIMIT, enfasis de agudos y MEZCLA en paralelo
//   7 DOBLADOR    doble de cinta estereo para coros (dos copias con velocidad variable, ancho y tono)
//   8 SALIDA      ganancia y limitador con anticipo (techo exacto)
// Todo corre sobremuestreado (4x hasta 96 kHz, 2x arriba) y en doble precision. Las perillas se mueven sin clics
// (valores suavizados) y cada modulo se enciende y apaga con fundido.
// ============================================================================================================
namespace tvp
{
constexpr double PI = 3.14159265358979323846;
constexpr int graphBands = 10;
inline const double* graphFreqs() { static const double f[] { 31.25, 62.5, 125, 250, 500, 1000, 2000, 4000, 8000, 16000 }; return f; }
inline const int* hpfSlopes() { static const int s[] { 12, 18, 24, 30, 36, 48 }; return s; }
constexpr int numSlopes = 6;
enum Module { mIn = 0, mClean, mGraph, mDeess, mPassive, mOpto, mDouble, mOut, numModules };

struct Settings
{
    std::array<bool, numModules> on { true, true, true, true, true, true, false, true };
    // 1
    double inDb = 0; bool polarity = false;
    // 2
    double hpfHz = 80; int hpfSlope = 3; double boxHz = 425, boxDb = -4.5, boxQ = 2.2;
    // 3
    std::array<double, graphBands> graph {}; int character = 0; double pre = 0;
    // 4
    double dsThr = -26, dsRatio = 4, dsLo = 4500, dsHi = 12000, dsRange = 10, dsAtt = 1.5, dsRel = 60, dsMix = 100; bool dsListen = false;
    // 5
    teq::Settings pas; double pasDrive = 0;
    // 6
    double opPeak = 45, opGain = 3, opEmph = 0, opMix = 100; bool opLimit = false;
    // 7
    double dbTime = 22, dbVar = 35, dbWidth = 85, dbMix = 45, dbTone = 70;
    // 8
    double outDb = 0, ceilDb = -1.0; bool limiter = true;
};

// ------------------------------------------------------------------------------------------------------------
// respuestas analogicas (para la pantalla y las pruebas)
inline std::complex<double> peakS (double f, double fc, double db, double q)
{
    const std::complex<double> s (0.0, f / fc);
    const double A = std::pow (10.0, db / 40.0);
    return (s * s + s * (A / q) + 1.0) / (s * s + s / (A * q) + 1.0);
}
inline double graphQ (int character, double db) { return character == 0 ? 0.75 + 0.085 * std::abs (db) : 1.05; }
inline double hpfMagDb (double f, double fc, int slopeIdx)
{
    const int n = hpfSlopes()[std::clamp (slopeIdx, 0, numSlopes - 1)] / 6;
    const double r = f / fc;
    return -10.0 * std::log10 (1.0 + std::pow (1.0 / std::max (r, 1e-9), 2.0 * n));
}
inline double cleanDb (const Settings& s, double f)
{
    return hpfMagDb (f, s.hpfHz, s.hpfSlope) + 20.0 * std::log10 (std::abs (peakS (f, s.boxHz, s.boxDb, s.boxQ)));
}
inline double graphDb (const Settings& s, double f)
{
    double d = 0;
    for (int b = 0; b < graphBands; ++b)
        if (std::abs (s.graph[(size_t) b]) > 1e-4) d += 20.0 * std::log10 (std::abs (peakS (f, graphFreqs()[b], s.graph[(size_t) b], graphQ (s.character, s.graph[(size_t) b]))));
    return d;
}
// curva total de los modulos de EQ encendidos (sin dinamica)
inline double eqDb (const Settings& s, double f)
{
    double d = 0;
    if (s.on[mIn]) d += s.inDb;
    if (s.on[mClean]) d += cleanDb (s, f);
    if (s.on[mGraph]) d += graphDb (s, f);
    if (s.on[mPassive]) d += teq::responseDb (s.pas, f);
    if (s.on[mOut]) d += s.outDb;
    return d;
}

// ------------------------------------------------------------------------------------------------------------
// biquad con prototipo analogico (pre-warp en la frecuencia de interes)
using Bq = l3a::Bq;
inline void setPeak (Bq& q, double fs, double f, double db, double Q)
{
    f = std::min (f, 0.45 * fs);
    const double A = std::pow (10.0, db / 40.0), w = 2 * PI * f;
    q.setAnalog (1, A / Q * w, w * w, 1, w / (A * Q), w * w, fs, f);
}
inline void keepState (Bq& q, const Bq& old) { q.z1 = old.z1; q.z2 = old.z2; }

// ------------------------------------------------------------------------------------------------------------
// 2 LIMPIEZA
class Clean
{
public:
    void prepare (double rate) { fs = rate; reset(); f = -1; s = -1; bf = -1; }
    void reset() { for (auto& c : ch) { for (auto& q : c.hp) q.reset(); c.bell.reset(); } }
    void set (double hz, int slope, double bHz, double bDb, double bQ)
    {
        if (hz != f || slope != s)
        {
            f = hz; s = slope;
            const int n = hpfSlopes()[std::clamp (slope, 0, numSlopes - 1)] / 6;
            nq = n / 2; odd = (n % 2) == 1;
            for (auto& c : ch)
            {
                for (int k = 0; k < nq; ++k)
                {
                    const double ang = odd ? (k + 1) * PI / n : (2.0 * (k + 1) - 1.0) * PI / (2.0 * n);
                    const double q = 1.0 / (2.0 * std::cos (ang));
                    Bq nb; nb.setHP2 (fs, std::min (hz, 0.45 * fs), q); keepState (nb, c.hp[(size_t) k]); c.hp[(size_t) k] = nb;
                }
                if (odd) { Bq nb; nb.setHP1 (fs, std::min (hz, 0.45 * fs)); keepState (nb, c.hp[(size_t) nq]); c.hp[(size_t) nq] = nb; }
            }
        }
        if (bHz != bf || bDb != bd || bQ != bq)
        {
            bf = bHz; bd = bDb; bq = bQ;
            for (auto& c : ch) { Bq nb; setPeak (nb, fs, bHz, bDb, bQ); keepState (nb, c.bell); c.bell = nb; }
        }
    }
    inline double process (int c, double x) noexcept
    {
        auto& k = ch[(size_t) c];
        for (int i = 0; i < nq + (odd ? 1 : 0); ++i) x = k.hp[(size_t) i].process (x);
        return k.bell.process (x);
    }
private:
    struct Ch { std::array<Bq, 4> hp; Bq bell; };
    std::array<Ch, 2> ch;
    double fs = 176400, f = -1, bf = -1, bd = 1e9, bq = -1; int s = -1, nq = 1; bool odd = false;
};

// ------------------------------------------------------------------------------------------------------------
// 3 GRAFICA + PRE
class Graphic
{
public:
    void prepare (double rate)
    {
        fs = rate; last.fill (1e9); lastChar = -1;
        for (auto& c : ch) c.dc.setHP1 (fs, 4.0);
        reset();
    }
    void reset() { for (auto& c : ch) { for (auto& q : c.b) q.reset(); c.dc.reset(); } }
    void set (const std::array<double, graphBands>& g, int character, double pre)
    {
        for (int b = 0; b < graphBands; ++b)
        {
            active[(size_t) b] = std::abs (g[(size_t) b]) > 1e-3;
            if (g[(size_t) b] != last[(size_t) b] || character != lastChar)
                for (auto& c : ch)
                {
                    Bq nb; setPeak (nb, fs, graphFreqs()[b], g[(size_t) b], graphQ (character, g[(size_t) b]));
                    if (active[(size_t) b]) keepState (nb, c.b[(size_t) b]);
                    c.b[(size_t) b] = nb;
                }
        }
        last = g; lastChar = character;
        drive = std::pow (10.0, (1.2 * std::clamp (pre, 0.0, 10.0)) / 20.0);     // hasta +12 dB hacia el preamplificador
        preAmt = std::clamp (pre, 0.0, 10.0) / 10.0;
    }
    inline double process (int c, double x) noexcept
    {
        auto& k = ch[(size_t) c];
        for (int b = 0; b < graphBands; ++b) if (active[(size_t) b]) x = k.b[(size_t) b].process (x);
        if (preAmt <= 0.0) return x;
        // PRE: el nivel entra al preamplificador (0 dBFS = 0.25: hay margen) y se compensa a la salida
        const double u = x * 0.25 * drive;
        double y;
        if (lastChar == 1) y = (std::tanh (u + 0.5) - tanhB) * invSech2;                                  // triodo polarizado: 2do armonico
        else { const double a = std::abs (u); y = u / std::pow (1.0 + std::pow (a, 2.6), 1.0 / 2.6); }   // estado solido: impar, suave
        y = k.dc.process (y);
        const double wet = y / (0.25 * drive);
        return x + (wet - x) * std::min (1.0, preAmt * 3.0);
    }
private:
    struct Ch { std::array<Bq, graphBands> b; Bq dc; };
    std::array<Ch, 2> ch;
    std::array<double, graphBands> last {};
    std::array<bool, graphBands> active {};
    const double tanhB = std::tanh (0.5), invSech2 = 1.0 / (1.0 - std::tanh (0.5) * std::tanh (0.5));
    double fs = 176400, drive = 1, preAmt = 0; int lastChar = -1;
};

// ------------------------------------------------------------------------------------------------------------
// 4 DE-ESSER de banda partida. x = L + M + H con cruces LR4 en DESDE y HASTA (la parte baja pasa por el pasatodo de
// HASTA para quedar en fase): con la banda sin tocar la suma es plana. Solo la banda M se baja.
// Linkwitz-Riley de 8vo orden (Butterworth de 4to al cuadrado): la banda queda mas "cuadrada" y el pasatodo que
// compensa la parte baja tiene los mismos polos (Q 0.5412 y 1.3066).
constexpr double bw4q[2] { 0.54119610, 1.30656296 };
struct Lr8
{
    std::array<Bq, 4> l, h;
    void set (double fs, double f)
    {
        f = std::min (f, 0.42 * fs);
        for (int i = 0; i < 4; ++i) { Bq a, b; a.setLP2 (fs, f, bw4q[i & 1]); b.setHP2 (fs, f, bw4q[i & 1]); keepState (a, l[(size_t) i]); keepState (b, h[(size_t) i]); l[(size_t) i] = a; h[(size_t) i] = b; }
    }
    void reset() { for (auto& q : l) q.reset(); for (auto& q : h) q.reset(); }
    inline void split (double x, double& lo, double& hi) noexcept
    {
        lo = x; hi = x;
        for (auto& q : l) lo = q.process (lo);
        for (auto& q : h) hi = q.process (hi);
    }
};
struct Ap4
{
    std::array<Bq, 2> a;
    void set (double fs, double f)
    {
        f = std::min (f, 0.42 * fs); const double w = 2 * PI * f;
        for (int i = 0; i < 2; ++i) { Bq nb; nb.setAnalog (1, -w / bw4q[i], w * w, 1, w / bw4q[i], w * w, fs, f); keepState (nb, a[(size_t) i]); a[(size_t) i] = nb; }
    }
    void reset() { for (auto& q : a) q.reset(); }
    inline double process (double x) noexcept { return a[1].process (a[0].process (x)); }
};
class DeEsser
{
public:
    void prepare (double rate) { fs = rate; lo = hi = -1; reset(); }
    void reset() { for (auto& c : ch) { c.x1.reset(); c.x2.reset(); c.ap.reset(); } env = 0; grDb = 0; }
    void set (double from, double to, double thr, double ratio, double range, double attMs, double relMs, double mix, bool listen)
    {
        to = std::max (to, from * 1.25);
        if (std::abs (from - lo) > 0.5 || std::abs (to - hi) > 0.5)
        {
            lo = from; hi = to;
            for (auto& c : ch) { c.x1.set (fs, lo); c.x2.set (fs, hi); c.ap.set (fs, hi); }
        }
        th = thr; rt = std::max (1.0, ratio); rg = std::max (0.0, range); mx = std::clamp (mix, 0.0, 1.0); ls = listen;
        aA = 1.0 - std::exp (-1.0 / (std::max (0.05, attMs) * 0.001 * fs));
        aR = 1.0 - std::exp (-1.0 / (std::max (5.0, relMs) * 0.001 * fs));
    }
    // un cuadro estereo
    inline void process (double* x, int chs) noexcept
    {
        double L[2] {}, M[2] {}, H[2] {}, pk = 0;
        for (int c = 0; c < chs; ++c)
        {
            auto& k = ch[(size_t) c];
            double l, h; k.x1.split (x[c], l, h);
            k.x2.split (h, M[c], H[c]);
            L[c] = k.ap.process (l);
            pk = std::max (pk, std::abs (M[c]));
        }
        // detector de picos de la banda (enlazado) con ataque y soltado
        env += (pk - env) * (pk > env ? aA : aR);
        const double lvl = 20.0 * std::log10 (env + 1e-12), over = lvl - th;
        const double knee = 6.0, sl = 1.0 - 1.0 / rt;
        double gr = 0;
        if (2 * over >= knee) gr = sl * over;
        else if (2 * over > -knee) gr = sl * (over + 0.5 * knee) * (over + 0.5 * knee) / (2 * knee);
        gr = std::min (gr, rg) * mx;
        grDb = gr;
        const double g = std::pow (10.0, -gr / 20.0);
        for (int c = 0; c < chs; ++c) x[c] = ls ? M[c] : L[c] + g * M[c] + H[c];
    }
    double grDb = 0;
private:
    struct Ch { Lr8 x1, x2; Ap4 ap; };
    std::array<Ch, 2> ch;
    double fs = 176400, lo = -1, hi = -1, th = -26, rt = 4, rg = 10, mx = 1, aA = 0.01, aR = 0.001, env = 0;
    bool ls = false;
};

// ------------------------------------------------------------------------------------------------------------
// 6 OPTICO A VALVULAS: misma celda T4 del Top 3A (panel EL + fotorresistencia con trampas), con etapas de valvula
// (menos realimentacion: mas 2do armonico) y la cadena lateral tomada despues del amplificador de entrada.
inline l3a::StageChar tubeInChar() { l3a::StageChar k; k.T = 160; k.c = 2.4; k.s = 1.5; k.p = 1.7; return k; }
inline l3a::StageChar tubeOutChar() { l3a::StageChar k; k.T = 38; k.c = 1.9; k.s = 1.15; k.p = 2.0; return k; }
inline const l3a::CurveTable& tubeInTable() { static const l3a::CurveTable t = [] { l3a::CurveTable c; c.build (tubeInChar()); return c; }(); return t; }
inline const l3a::CurveTable& tubeOutTable() { static const l3a::CurveTable t = [] { l3a::CurveTable c; c.build (tubeOutChar()); return c; }(); return t; }

class TubeOpto
{
public:
    static constexpr double inScale = 0.7943282347242815;   // 0 dBFS = +24 dBu (v = 1 -> +26 dBu)
    static constexpr double vEl = 0.0340;
    void prepare (double rate, int numCh)
    {
        fs = rate; chs = std::clamp (numCh, 1, 2);
        l3a::CellSpec sp; sp.beta = 7.0; sp.tauR = 3.2; sp.Nt = 4.0;            // T4 un poco mas lenta en la cola (valvula)
        cell.prepare (fs, sp);
        smA = 1.0 - std::exp (-1.0 / (0.020 * fs));
        for (auto& c : ch)
        {
            c.inT.prepare (fs, 5.0, 0.20, 5.5, 0.03);
            c.outT.prepare (fs, 4.0, 0.24, 6.0, 0.08);
            c.cap1.setHP1 (fs, 3.0); c.cap2.setHP2 (fs, 1.5, 0.5);
            c.outHf.setLP2 (fs, std::min (40000.0, 0.45 * fs), 0.72);
            c.amp1.set (&tubeInTable()); c.amp2.set (&tubeOutTable());
            c.q.prepare (fs);
        }
        emphNow = -1; setEmph (0.0);
        reset();
    }
    void reset()
    {
        cell.reset();
        for (auto& c : ch) { c.inT.reset(); c.outT.reset(); c.cap1.reset(); c.cap2.reset(); c.outHf.reset(); c.amp1.reset(); c.amp2.reset(); c.eq.reset(); c.sc.reset(); c.q.reset(); }
        pr = prT; gp = gpT; lam = lamT; mix = mixT;
    }
    // peak 0..100, gain dB, emph 0..10, mix 0..1
    void set (double peak, double gainDb, double emph, bool limit, double mixAmt, bool snap = false)
    {
        prT = l3a::peakLin (std::clamp (peak, 0.0, 100.0) / 10.0);
        gpT = std::pow (10.0, gainDb / 20.0);
        lamT = limit ? 0.12 : 0.0; mixT = std::clamp (mixAmt, 0.0, 1.0);
        if (std::abs (emph - emphNow) > 1e-6) setEmph (emph);
        if (snap) { pr = prT; gp = gpT; lam = lamT; mix = mixT; }
    }
    inline void process (double* x) noexcept
    {
        pr += (prT - pr) * smA; gp += (gpT - gp) * smA; lam += (lamT - lam) * smA; mix += (mixT - mix) * smA;
        const double att = 1.0 / (1.0 + cell.conductance());
        double L = 0.0;
        for (int c = 0; c < chs; ++c)
        {
            auto& k = ch[(size_t) c];
            const double dry = x[c];
            const double u = k.inT.process (x[c] * inScale);
            const double s1 = k.cap1.process (k.amp1.process (u * att));
            double a1, b1;
            k.q.process (k.sc.process (s1 + lam * u) * pr, a1, b1);
            const double E2 = a1 * a1 + b1 * b1, cos2 = E2 > 1e-30 ? (a1 * a1 - b1 * b1) / E2 : 0.0;
            const double q = E2 * invVel2;
            L = std::max (L, q * q * (1.0 + cell.sp.flicker * cos2));
            double o = k.cap2.process (k.amp2.process (s1 * gp * 0.9));
            o = k.outHf.process (k.outT.process (k.eq.process (o, 0.25))) / (inScale * 0.9);
            x[c] = dry + (o - dry) * mix;
        }
        cell.step (L);
    }
    double grDb() const { return 20.0 * std::log10 (1.0 + cell.conductance()); }
private:
    void setEmph (double e)
    {
        emphNow = e;
        for (auto& c : ch) { const double z1 = c.sc.z1, z2 = c.sc.z2; c.sc.setHighShelf (fs, 5500.0, 0.62, -5.0 + 1.9 * std::clamp (e, 0.0, 10.0)); c.sc.z1 = z1; c.sc.z2 = z2; }
    }
    struct Chan { Bq cap1, cap2, outHf, sc; l3a::Transformer inT, outT; l3a::AdaaStage amp1, amp2; l3a::AdaaEq eq; l3a::Quad q; };
    static constexpr double invVel2 = 1.0 / (vEl * vEl);
    double fs = 176400, smA = 0.001, emphNow = -1;
    double pr = 0.3, prT = 0.3, gp = 1, gpT = 1, lam = 0, lamT = 0, mix = 1, mixT = 1;
    int chs = 2;
    l3a::OptoCell cell;
    std::array<Chan, 2> ch;
};

// ------------------------------------------------------------------------------------------------------------
// 7 DOBLADOR: dos copias de cinta con velocidad que varia (lenta + un poco de vibracion) a izquierda y derecha
class Doubler
{
public:
    void prepare (double rate)
    {
        fs = rate;
        size = 1; while (size < (int) (0.12 * fs) + 8) size <<= 1;
        buf.assign ((size_t) size, 0.0); pos = 0;
        for (auto& t : tone) t.reset();
        ph = { 0.0, 0.37, 0.71, 0.13 };
        tm = tmT; vr = vrT; wd = wdT; mx = mxT;
        sm = 1.0 - std::exp (-1.0 / (0.05 * fs));
        toneSet = -1;
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0); for (auto& t : tone) t.reset(); }
    void set (double ms, double var, double width, double mix, double toneAmt)
    {
        tmT = std::clamp (ms, 5.0, 60.0) * 0.001 * fs; vrT = std::clamp (var, 0.0, 100.0) / 100.0;
        wdT = std::clamp (width, 0.0, 100.0) / 100.0; mxT = std::clamp (mix, 0.0, 100.0) / 100.0;
        const double tf = 2500.0 * std::pow (18000.0 / 2500.0, std::clamp (toneAmt, 0.0, 100.0) / 100.0);
        if (std::abs (tf - toneSet) > 1.0) { toneSet = tf; for (auto& t : tone) { Bq nb; nb.setLP2 (fs, std::min (tf, 0.45 * fs), 0.6); keepState (nb, t); t = nb; } }
    }
    inline void process (double* x, int chs) noexcept
    {
        tm += (tmT - tm) * sm; vr += (vrT - vr) * sm; wd += (wdT - wd) * sm; mx += (mxT - mx) * sm;
        const double m = chs > 1 ? 0.5 * (x[0] + x[1]) : x[0];
        buf[(size_t) pos] = m;
        static const double rate[4] { 0.31, 0.47, 4.3, 5.9 };
        for (int i = 0; i < 4; ++i) { ph[(size_t) i] += rate[i] / fs; if (ph[(size_t) i] >= 1.0) ph[(size_t) i] -= 1.0; }
        const double dev = vr * 0.0028 * fs;                       // hasta +-2.8 ms de "velocidad de cinta"
        const double d1 = tm + dev * (std::sin (2 * PI * ph[0]) + 0.12 * std::sin (2 * PI * ph[2]));
        const double d2 = tm * 1.37 + dev * (std::sin (2 * PI * ph[1] + 1.3) + 0.12 * std::sin (2 * PI * ph[3]));
        const double w1 = tone[0].process (read (d1)), w2 = tone[1].process (read (d2));
        const double a = 0.5 + 0.5 * wd, b = 0.5 - 0.75 * wd, norm = 1.0 / (1.0 + 0.35 * mx);
        if (chs > 1) { x[0] = (x[0] + mx * (a * w1 + b * w2)) * norm; x[1] = (x[1] + mx * (b * w1 + a * w2)) * norm; }
        else x[0] = (x[0] + mx * 0.5 * (w1 + w2)) * norm;
        pos = (pos + 1) & (size - 1);
    }
private:
    inline double read (double d) const noexcept
    {
        const double rp = (double) pos - std::clamp (d, 2.0, (double) size - 4.0);
        double fl = std::floor (rp); const double t = rp - fl;
        const int i = (int) fl;
        auto at = [this] (int k) { return buf[(size_t) (k & (size - 1))]; };
        const double y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);
        const double c1 = 0.5 * (y2 - y0), c2 = y0 - 2.5 * y1 + 2 * y2 - 0.5 * y3, c3 = 0.5 * (y3 - y0) + 1.5 * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + y1;
    }
    std::vector<double> buf;
    int size = 1, pos = 0;
    std::array<double, 4> ph {};
    std::array<Bq, 2> tone;
    double fs = 176400, tm = 0, tmT = 1000, vr = 0, vrT = 0, wd = 0, wdT = 0, mx = 0, mxT = 0, sm = 0.001, toneSet = -1;
};

// ------------------------------------------------------------------------------------------------------------
// 8 LIMITADOR con anticipo fijo (la latencia no cambia al apagarlo)
class Limiter
{
public:
    void prepare (double rate)
    {
        fs = rate; la = std::max (4, 4 * (int) std::lround (0.0012 * fs / 4.0));
        for (auto& d : dl) d.assign ((size_t) la + 1, 0.0);
        W = la + 2;
        qv.assign ((size_t) W + 1, 1.0); qi.assign ((size_t) W + 1, 0);
        aAtt = 1.0 - std::exp (-4.0 / (double) la); aRel = 1.0 - std::exp (-1.0 / (0.08 * fs));
        reset();
    }
    void reset() { for (auto& d : dl) std::fill (d.begin(), d.end(), 0.0); qh = qt = 0; t = 0; dp = 0; gs = 1; }
    int latency() const { return la; }
    void set (double ceilingDb, bool enabled) { ceil = std::pow (10.0, std::clamp (ceilingDb, -24.0, 0.0) / 20.0); on = enabled; }
    inline void process (double* x, int chs) noexcept
    {
        double pk = 0;
        for (int c = 0; c < chs; ++c) pk = std::max (pk, std::abs (x[c]));
        const double req = on && pk > ceil ? ceil / pk : 1.0;
        // minimo de las ultimas W muestras (cola monotona: O(1) por muestra)
        const int Q = W + 1;
        while (qt != qh && qv[(size_t) ((qt - 1 + Q) % Q)] >= req) qt = (qt - 1 + Q) % Q;
        qv[(size_t) qt] = req; qi[(size_t) qt] = t; qt = (qt + 1) % Q;
        while (qi[(size_t) qh] <= t - W) qh = (qh + 1) % Q;
        ++t;
        const double g = qv[(size_t) qh];
        gs += (g - gs) * (g < gs ? aAtt : aRel);
        const int rp = (dp + 1) % (la + 1);
        for (int c = 0; c < chs; ++c)
        {
            auto& d = dl[(size_t) c];
            d[(size_t) dp] = x[c];
            double y = d[(size_t) rp];
            if (on) y = std::clamp (y * gs, -ceil, ceil);
            x[c] = y;
        }
        dp = rp;
        grDb = -20.0 * std::log10 (std::max (gs, 1e-6));
    }
    double grDb = 0;
private:
    std::array<std::vector<double>, 2> dl;
    std::vector<double> qv; std::vector<long long> qi;
    long long t = 0;
    int la = 4, W = 6, qh = 0, qt = 0, dp = 0;
    double fs = 176400, ceil = 1, gs = 1, aAtt = 0.1, aRel = 0.001;
    bool on = true;
};

// ------------------------------------------------------------------------------------------------------------
// el motor completo
class Engine
{
public:
    void prepare (double rate, int numCh)
    {
        fs = rate; chs = std::clamp (numCh, 1, 2);
        clean.prepare (fs); graph.prepare (fs); ds.prepare (fs);
        for (auto& p : pas) p.prepare (fs);
        opto.prepare (fs, chs); dbl.prepare (fs); lim.prepare (fs);
        aFade = 1.0 - std::exp (-1.0 / (0.012 * fs));
        aGain = 1.0 - std::exp (-1.0 / (0.020 * fs));
        cur = tgt; first = true;
        apply (true);
        reset();
    }
    void reset()
    {
        clean.reset(); graph.reset(); ds.reset(); opto.reset(); dbl.reset(); lim.reset();
        for (auto& p : pas) p.prepare (fs);
        lastPas = teq::Settings(); lastPas.lowBoost = -1; applyPassive();
        for (int m = 0; m < numModules; ++m) fade[(size_t) m] = cur.on[(size_t) m] ? 1.0 : 0.0;
        inG = inT = std::pow (10.0, cur.inDb / 20.0) * (cur.polarity ? -1.0 : 1.0); outG = outT = cur.on[mOut] ? std::pow (10.0, cur.outDb / 20.0) : 1.0;
    }
    void set (const Settings& s) { tgt = s; }
    int latencySamples() const { return lim.latency(); }

    // se llama cada 'n' muestras (sobremuestreadas): suaviza perillas y recalcula filtros
    void advance (int n)
    {
        const double a = first ? 1.0 : 1.0 - std::exp (-(double) n / (0.030 * fs));
        first = false;
        auto lin = [a] (double& c, double t) { c += (t - c) * a; if (std::abs (t - c) < 1e-4) c = t; };
        auto linF = [a] (float& c, float t) { c += (t - c) * (float) a; if (std::abs (t - c) < 1e-4f) c = t; };
        auto lg = [a] (double& c, double t) { c = std::exp (std::log (c) + (std::log (t) - std::log (c)) * a); if (std::abs (t / c - 1.0) < 1e-5) c = t; };
        cur.on = tgt.on; cur.polarity = tgt.polarity;
        lin (cur.inDb, tgt.inDb); lin (cur.outDb, tgt.outDb);
        lg (cur.hpfHz, tgt.hpfHz); cur.hpfSlope = tgt.hpfSlope; lg (cur.boxHz, tgt.boxHz); lin (cur.boxDb, tgt.boxDb); lg (cur.boxQ, tgt.boxQ);
        for (int b = 0; b < graphBands; ++b) lin (cur.graph[(size_t) b], tgt.graph[(size_t) b]);
        cur.character = tgt.character; lin (cur.pre, tgt.pre);
        lin (cur.dsThr, tgt.dsThr); lin (cur.dsRatio, tgt.dsRatio); lg (cur.dsLo, tgt.dsLo); lg (cur.dsHi, tgt.dsHi); lin (cur.dsRange, tgt.dsRange);
        cur.dsAtt = tgt.dsAtt; cur.dsRel = tgt.dsRel; lin (cur.dsMix, tgt.dsMix); cur.dsListen = tgt.dsListen;
        linF (cur.pas.lowBoost, tgt.pas.lowBoost); linF (cur.pas.lowAtten, tgt.pas.lowAtten); linF (cur.pas.highBoost, tgt.pas.highBoost);
        linF (cur.pas.bandwidth, tgt.pas.bandwidth); linF (cur.pas.highAtten, tgt.pas.highAtten);
        cur.pas.lowFreq = tgt.pas.lowFreq; cur.pas.highFreq = tgt.pas.highFreq; cur.pas.attFreq = tgt.pas.attFreq; lin (cur.pasDrive, tgt.pasDrive);
        cur.opPeak = tgt.opPeak; cur.opGain = tgt.opGain; cur.opEmph = tgt.opEmph; cur.opMix = tgt.opMix; cur.opLimit = tgt.opLimit;
        cur.dbTime = tgt.dbTime; cur.dbVar = tgt.dbVar; cur.dbWidth = tgt.dbWidth; cur.dbMix = tgt.dbMix; cur.dbTone = tgt.dbTone;
        cur.ceilDb = tgt.ceilDb; cur.limiter = tgt.limiter;
        inT = std::pow (10.0, cur.inDb / 20.0) * (cur.polarity ? -1.0 : 1.0);
        outT = cur.on[mOut] ? std::pow (10.0, cur.outDb / 20.0) : 1.0;
        apply (false);
    }

    // un cuadro (L, R) a la frecuencia sobremuestreada
    inline void process (double* x) noexcept
    {
        for (int m = 0; m < numModules; ++m) fade[(size_t) m] += ((cur.on[(size_t) m] ? 1.0 : 0.0) - fade[(size_t) m]) * aFade;
        inG += (inT - inG) * aGain;
        double d[2];
        // 1 ENTRADA
        for (int c = 0; c < chs; ++c) x[c] = x[c] + (x[c] * inG - x[c]) * fade[mIn];
        for (int c = 0; c < chs; ++c) inPk = std::max (inPk, std::abs (x[c]));
        // 2 LIMPIEZA
        if (live (mClean)) for (int c = 0; c < chs; ++c) { const double y = clean.process (c, x[c]); x[c] += (y - x[c]) * fade[mClean]; }
        // 3 GRAFICA + PRE
        if (live (mGraph)) for (int c = 0; c < chs; ++c) { const double y = graph.process (c, x[c]); x[c] += (y - x[c]) * fade[mGraph]; }
        // 4 DE-ESSER
        if (live (mDeess))
        {
            d[0] = x[0]; d[1] = chs > 1 ? x[1] : 0.0;
            ds.process (d, chs);
            for (int c = 0; c < chs; ++c) x[c] += (d[c] - x[c]) * fade[mDeess];
            dsPk = std::max (dsPk, ds.grDb * fade[mDeess]);
        }
        // 5 PASIVA
        if (live (mPassive)) for (int c = 0; c < chs; ++c) { const double y = (double) pas[(size_t) c].process ((float) x[c], pasDrv); x[c] += (y - x[c]) * fade[mPassive]; }
        // 6 OPTICO
        if (live (mOpto))
        {
            d[0] = x[0]; d[1] = chs > 1 ? x[1] : 0.0;
            opto.process (d);
            for (int c = 0; c < chs; ++c) x[c] += (d[c] - x[c]) * fade[mOpto];
            opPk = std::max (opPk, opto.grDb() * fade[mOpto]);
        }
        // 7 DOBLADOR
        if (live (mDouble))
        {
            d[0] = x[0]; d[1] = chs > 1 ? x[1] : 0.0;
            dbl.process (d, chs);
            for (int c = 0; c < chs; ++c) x[c] += (d[c] - x[c]) * fade[mDouble];
        }
        // 8 SALIDA
        outG += (outT - outG) * aGain;
        for (int c = 0; c < chs; ++c) x[c] *= outG;
        lim.process (x, chs);
        limPk = std::max (limPk, lim.grDb);
    }
    // un modulo apagado (y ya sin fundido) no se calcula
    inline bool live (int m) const noexcept { return cur.on[(size_t) m] || fade[(size_t) m] > 1e-5; }
    // medidores (se leen y se ponen en cero)
    double takeIn() { const double v = inPk; inPk = 0; return v; }
    double takeDs() { const double v = dsPk; dsPk = 0; return v; }
    double takeOpto() { const double v = opPk; opPk = 0; return v; }
    double takeLim() { const double v = limPk; limPk = 0; return v; }
    const Settings& current() const { return cur; }
private:
    void applyPassive()
    {
        if (! (cur.pas == lastPas)) { for (auto& p : pas) p.set (cur.pas); lastPas = cur.pas; }
        pasDrv = std::pow (10.0f, (float) cur.pasDrive / 20.0f);
    }
    void apply (bool snap)
    {
        clean.set (cur.hpfHz, cur.hpfSlope, cur.boxHz, cur.boxDb, cur.boxQ);
        graph.set (cur.graph, cur.character, cur.pre);
        ds.set (cur.dsLo, cur.dsHi, cur.dsThr, cur.dsRatio, cur.dsRange, cur.dsAtt, cur.dsRel, cur.dsMix * 0.01, cur.dsListen);
        applyPassive();
        opto.set (cur.opPeak, cur.opGain, cur.opEmph, cur.opLimit, cur.opMix * 0.01, snap);
        dbl.set (cur.dbTime, cur.dbVar, cur.dbWidth, cur.dbMix, cur.dbTone);
        lim.set (cur.ceilDb, cur.limiter && cur.on[mOut]);
    }
    Settings tgt, cur;
    teq::Settings lastPas;
    Clean clean; Graphic graph; DeEsser ds; std::array<teq::Channel, 2> pas; TubeOpto opto; Doubler dbl; Limiter lim;
    std::array<double, numModules> fade {};
    double fs = 176400, aFade = 0.001, aGain = 0.001, inG = 1, outG = 1, inT = 1, outT = 1, inPk = 0, dsPk = 0, opPk = 0, limPk = 0;
    float pasDrv = 1.0f;
    int chs = 2;
    bool first = true;
};
} // namespace tvp
