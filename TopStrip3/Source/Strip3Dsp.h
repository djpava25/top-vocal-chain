#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <complex>
#include <algorithm>
#include <vector>
#include <functional>

// TOP STRIP 737: modelo del canal de valvulas clase A (preamp + compresor optico + EQ discreto)
// calibrado con las especificaciones publicadas del hardware (hoja de datos y manual de operacion):
//   - preamp: dos triodos 6922 en cascada con realimentacion minima, THD/IMD 0.5 % justo antes del recorte,
//     salida maxima +30 dBu, respuesta 10 Hz - 40 kHz.  0 VU = +4 dBu.
//   - INPUT: LINE / INSTRUMENT (Hi-Z) / MIC.  V3.2: ganancia, HIGH GAIN, PAD y color del preamp ajustados a la
//     referencia de software que eligio el usuario (ver preGainDb, preCurve y outShape).
//   - pasa altos variable 30-140 Hz, 6 dB/oct.
//   - compresor optico pasivo (LED + LDR) con triodo de ganancia: umbral -30..+20, ratio 1:1..20:1,
//     ataque 2-200 ms, release 100 ms - 5 s (dependiente del programa: la celda tiene memoria).
//   - EQ: BASS shelf pasivo 15/30/60/150 Hz +-24 dB, LOW MID 35-450 Hz (x10: 350 Hz-4.5 kHz) +-16 dB,
//     HIGH MID 220 Hz-2.8 kHz (x10: 2.2-28 kHz) +-16 dB, HI-Q: Q 0.2 -> 0.85, TREBLE shelf pasivo
//     10/15/20/32 kHz +-20 dB.  SC->MIDS: las bandas medias solo actuan en el sidechain. EQ->COMP: EQ antes.
// Todo el camino no lineal corre a 8x con filtros de -110 dB y en doble precision.
namespace s737c
{
constexpr double pi = 3.14159265358979323846;
constexpr double dbuRef = 22.0;                     // 0 dBFS = +22 dBu  (-18 dBFS = +4 dBu = 0 VU)
constexpr double inScale = 0.39810717055349720;    // 10^((22-30)/20): v = 1 en el modelo = +30 dBu (recorte)

// ---------------------------------------------------------------------------------------------
// filtros en doble precision a partir del prototipo analogico (bilineal con pre-warp)
struct OnePole
{
    double b0 = 1, b1 = 0, a1 = 0, s = 0;
    void reset() { s = 0; }
    inline double process (double x) noexcept { const double y = b0 * x + s; s = b1 * x - a1 * y; return y; }
    // H(s) = (B0 s + B1) / (A0 s + A1), pre-warp en fw
    void setAnalog (double B0, double B1, double A0, double A1, double fs, double fw)
    {
        const double w = 2 * pi * fw, c = w / std::tan (w / (2 * fs));
        const double n0 = B0 * c + B1, n1 = -B0 * c + B1, d0 = A0 * c + A1, d1 = -A0 * c + A1;
        b0 = n0 / d0; b1 = n1 / d0; a1 = d1 / d0;
    }
    void setIdentity() { b0 = 1; b1 = 0; a1 = 0; }
};

struct Bq
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    inline double process (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    // H(s) = (B0 s^2 + B1 s + B2) / (A0 s^2 + A1 s + A2), pre-warp en fw
    void setAnalog (double B0, double B1, double B2, double A0, double A1, double A2, double fs, double fw)
    {
        const double w = 2 * pi * fw, c = w / std::tan (w / (2 * fs)), c2 = c * c;
        const double n0 = B0 * c2 + B1 * c + B2, n1 = 2 * (B2 - B0 * c2), n2 = B0 * c2 - B1 * c + B2;
        const double d0 = A0 * c2 + A1 * c + A2, d1 = 2 * (A2 - A0 * c2), d2 = A0 * c2 - A1 * c + A2;
        b0 = n0 / d0; b1 = n1 / d0; b2 = n2 / d0; a1 = d1 / d0; a2 = d2 / d0;
    }
    void setIdentity() { b0 = 1; b1 = b2 = a1 = a2 = 0; }
};

// ---- prototipos analogicos (funciones de transferencia del circuito) ----
// V3.2: EQ ajustado a la referencia que eligio el usuario (9 renders, una perilla cada vez, medidos por funcion
// de transferencia). Se ajustaron la forma de cada banda y lo que da cada numero de la perilla:
//   BASS: shelf de 1er orden con el cero fijo cerca de 16.5 x la frecuencia del panel al subir (60 Hz +12: cero 992 Hz,
//         polo 181 Hz = +14.8 dB; al maximo +20.3 dB) y el polo fijo en 12.8 x al bajar (150 Hz -12: -11.35 dB).
//         Error contra la referencia < 0.2 dB.
//   TREBLE: shelf de 1er orden, cero en 0.115 x la frecuencia del panel (15 kHz +12: +14.9 dB arriba). Error < 0.45 dB.
//   LOW / HIGH MID: campana de Q constante, Q 0.245 (ancha) y 0.50 (HI-Q); +12 en la perilla = +13.3 dB, -12 = -12.1 dB.
// Subir y bajar los shelves no es simetrico (como en la referencia); la ganancia de los shelves al subir:
//   g = 1 + 0.3579 L + 0.001285 L^2  (L = numero de la perilla, +12 -> x5.48, +24 -> x10.33)
struct Shelf1 { double B0 = 1, B1 = 0, A0 = 1, A1 = 0; };        // H(s) = (B0 s + B1) / (A0 s + A1)
inline double shelfBoost (double L) { return 1.0 + 0.3579 * L + 0.001285 * L * L; }
inline Shelf1 bassShelf (double f, double L)
{
    if (L > 0) { const double wz = 2 * pi * f * (15.4 + 0.094 * L); return { 1.0, wz, 1.0, wz / shelfBoost (L) }; }
    const double wp = 2 * pi * 12.79 * f, gc = 1.0 / (1.0 + 0.2241 * -L);
    return { 1.0, wp * gc, 1.0, wp };
}
inline Shelf1 trebleShelf (double f, double L)
{
    const double g = shelfBoost (std::abs (L)), wp = 2 * pi * 0.115 * f * g;
    if (L >= 0) return { g, wp, 1.0, wp };                      // DC 1, arriba x g
    return { 1.0, wp, g, wp };                                 // bajar = el inverso de subir
}
inline double midQ (bool hiq) { return hiq ? 0.50 : 0.245; }
inline double midDb (double L) { return L * (L > 0 ? 1.11 : 1.008); }
inline std::complex<double> shelfS (const Shelf1& h, std::complex<double> s) { return (h.B0 * s + h.B1) / (h.A0 * s + h.A1); }
inline std::complex<double> bellS (std::complex<double> s, double f, double q, double db)
{
    const double a = std::pow (10.0, db / 40.0), w = 2 * pi * f;
    return (s * s + s * (a / q) * w + w * w) / (s * s + s * w / (a * q) + w * w);
}
inline std::complex<double> hpfS (std::complex<double> s, double f) { return s / (s + 2 * pi * f); }

inline void setShelf (OnePole& p, double fs, const Shelf1& h, double L, double fw)
{
    if (std::abs (L) < 1.0e-3) { p.setIdentity(); return; }
    p.setAnalog (h.B0, h.B1, h.A0, h.A1, fs, std::min (fw, fs * 0.2));
}
inline void setBell (Bq& b, double fs, double f, double q, double db)
{
    if (std::abs (db) < 1.0e-3) { b.setIdentity(); return; }
    const double a = std::pow (10.0, db / 40.0), w = 2 * pi * f;
    b.setAnalog (1.0, (a / q) * w, w * w, 1.0, w / (a * q), w * w, fs, std::min (f, fs * 0.2));
}
inline void setHpf (OnePole& p, double fs, double f) { p.setAnalog (1.0, 0.0, 1.0, 2 * pi * f, fs, f); }
inline void setLpf (OnePole& p, double fs, double f) { p.setAnalog (0.0, 2 * pi * f, 1.0, 2 * pi * f, fs, std::min (f, fs * 0.2)); }

// ---------------------------------------------------------------------------------------------
// Respuesta de cada entrada.
//   INSTRUMENT: medida con los impulsos del aparato (V2): paso alto 3.2 Hz; paso bajo 21.1 kHz con HIGH GAIN, 46 kHz sin el.
//   V3.2: MIC y LINE + HIGH GAIN ajustados a la referencia de software que eligio el usuario (renders del archivo
//   de prueba, medidos por funcion de transferencia): paso bajo de 1er orden en 31 kHz (-1.4 dB en 20 kHz) y paso
//   alto en 3.9 Hz (-0.17 dB en 20 Hz). LINE: plana.
// Las capturas del aparato confirman el pasa altos de 1er orden (6 dB/oct). (El EQ ahora sigue a la referencia, ver arriba.)
struct InputVoicing { double lp = 0, hp = 0; };
inline InputVoicing inputVoicing (int mode, bool highGain)
{
    if (mode == 2 || (mode == 0 && highGain)) return { 31000.0, 3.9 };
    if (mode == 1) return { highGain ? 21100.0 : 46000.0, 3.2 };
    return {};
}

// V3.2: ganancia del preamp igual a la referencia medida (dB digitales, 1 kHz):
//   LINE: la escala interior del panel (-28..+9); medido -12.89 en -13, -0.17 en 0, +8.51 en +9.
//   MIC: la escala exterior del panel (2..45) menos 15.5 dB; medido +13.48 en el centro (29) y +29.6 al maximo (45).
//   HIGH GAIN: +30.0 dB en LINE (medido). En MIC e INSTRUMENT se queda en +18 dB (manual del aparato) hasta medirlo.
//   PAD: -20 dB en la entrada de MIC.
inline double micLabel (double v)
{
    static const double lv[] { -28, -20, -14, -8, -4, 0, 2, 4, 6, 7.5, 9 };      // escala LINE (interior)
    static const double mv[] {   2,  10,  16, 22, 26, 29, 32, 35, 38, 42, 45 };   // escala MIC (exterior), mismos angulos
    if (v <= lv[0]) return mv[0];
    for (int i = 1; i < 11; ++i) if (v <= lv[i]) return mv[i - 1] + (mv[i] - mv[i - 1]) * (v - lv[i - 1]) / (lv[i] - lv[i - 1]);
    return mv[10];
}
inline double preGainDb (int mode, double knob, bool highGain, bool pad)
{
    if (mode == 2) return micLabel (knob) - 15.5 + (highGain ? 18.0 : 0.0) - (pad ? 20.0 : 0.0);
    if (mode == 1) return knob + (highGain ? 18.0 : 0.0);
    return knob * (knob <= 0.0 ? 12.72 / 13.0 : 8.68 / 9.0) - 0.17 + (highGain ? 30.0 : 0.0);
}

// ---------------------------------------------------------------------------------------------
// circuito no lineal
inline double softClip (double y, double t, double c) noexcept
{
    const double a = std::abs (y);
    if (a <= t) return y;
    const double w = c - t;
    return std::copysign (t + w * std::tanh ((a - t) / w), y);
}

// condensador de acople (paso alto de 1er orden, sin limite inferior)
class CapHP
{
public:
    void prepare (double fs, double fc) { const double k = std::tan (pi * fc / fs); n = 1.0 / (1.0 + k); a1 = (k - 1.0) / (1.0 + k); x1 = y1 = 0; }
    void reset() { x1 = y1 = 0; }
    inline double process (double x) noexcept { const double y = n * (x - x1) - a1 * y1; x1 = x; y1 = y; return y; }
private:
    double n = 1, a1 = 0, x1 = 0, y1 = 0;
};

// etapa de valvula clase A: y = u + a2 u^2 - a3 u^3 (2do armonico dominante) + recorte suave asimetrico
struct TubeChar { double a2 = 0.0075, a3 = 0.0080, tp = 0.93, tn = 0.89, cp = 1.12, cn = 1.07; };

inline TubeChar compChar() { TubeChar c; c.a2 = 0.0030; c.a3 = 0.0030; c.tp = 1.05; c.tn = 1.00; c.cp = 1.25; c.cn = 1.20; return c; }  // triodo de ganancia del opto

// curva estatica completa de la etapa: rejilla -> triodo (polinomio) -> recorte suave asimetrico
inline double tubeCurve (const TubeChar& ch, double u) noexcept
{
    u = softClip (u, 2.0, 3.0);                           // la rejilla deja de seguir mucho antes de que el polinomio se doble
    const double y = u + ch.a2 * u * u - ch.a3 * u * u * u;
    return y >= 0.0 ? softClip (y, ch.tp, ch.cp) : softClip (y, ch.tn, ch.cn);
}

// V3.2: el preamp y la salida, ajustados a la referencia medida (5 renders con tonos de -36 a 0 dBFS, 100 Hz y 1 kHz).
// La distorsion depende solo del nivel de SALIDA y es igual en graves y agudos: un polinomio despues de la ganancia,
// sin trafos que saturen ni fuente que ceda (las rafagas no bajan). En dBFS (1.0 = 0 dBFS):
//   LINE:                  y = u - 0.0024 u^2 + 0.000088 u^3 + 0.0000043 u^5   (H2 = salida - 58.4 dB, casi sin 3ro)
//   MIC / LINE+HIGH GAIN:  y = u + 0.0068 u^2 - 0.000562 u^3   (H2 = salida - 49.2 dB, H3 crece 2 dB por dB)
//   salida: recorte asimetrico, duro arriba en +3.96 (+11.9 dBFS) y suave abajo (3.48 -> 4.52)
// Error contra la referencia: fundamental <0.1 dB y H2/H3 <0.5 dB hasta el recorte; en el recorte fuerte 0.2 / 2 dB.
struct PreCurve { double b2 = -0.0024, b3 = 0.000088, b5 = 0.0000043; };
inline PreCurve preCurve (int mode, bool highGain)
{
    if (mode == 0 && ! highGain) return {};
    return { 0.0068, -0.000562, 0.0 };                  // MIC, LINE + HIGH GAIN e INSTRUMENT
}
inline double preShape (const PreCurve& c, double uModel) noexcept
{
    double u = uModel / inScale;
    u = softClip (u, 8.5, 9.5);                          // el polinomio es monotono hasta |9|: la rejilla deja de seguir antes
    const double u2 = u * u;
    return inScale * (u + c.b2 * u2 + c.b3 * u2 * u + c.b5 * u2 * u2 * u);
}
// etapa del compresor: casi limpia (con el compresor dentro y sin reduccion la referencia da 1 dB MENOS de 2do armonico
// que el preamp solo: esta etapa lo compensa un poco, con el signo contrario al de LINE)
inline double compShape (double uModel) noexcept
{
    const double u = softClip (uModel / inScale, 8.5, 9.5);
    return inScale * (u + 0.00026 * u * u);
}
inline double outShape (double yModel) noexcept
{
    const double y = yModel / inScale;
    return inScale * (y >= 0.0 ? softClip (y, 3.955, 3.967) : softClip (y, 3.478, 4.515));
}

// tabla de la antiderivada de la curva (para anti-aliasing por antiderivada, ADAA de 1er orden):
// el recorte se integra de forma continua entre muestras, asi la saturacion fuerte no genera aliasing
class CurveTable
{
public:
    static constexpr double X = 12.0, h = 1.0 / 256.0, invH = 256.0;
    void build (const TubeChar& c) { build ([c] (double u) { return tubeCurve (c, u); }); }
    void build (std::function<double (double)> fn)
    {
        fun = std::move (fn);
        n = (int) std::lround (2.0 * X / h);
        F.assign ((size_t) n + 1, 0.0); f.assign ((size_t) n + 1, 0.0);
        f[0] = fun (-X);
        double acc = 0.0;
        for (int i = 1; i <= n; ++i)
        {
            const double x0 = -X + (i - 1) * h;
            const double fm = fun (x0 + 0.5 * h), f1 = fun (x0 + h);
            acc += h / 6.0 * (f[(size_t) i - 1] + 4.0 * fm + f1);           // Simpson
            F[(size_t) i] = acc; f[(size_t) i] = f1;
        }
    }
    inline double integral (double x) const noexcept
    {
        if (x <= -X) return F[0] + f[0] * (x + X);
        if (x >= X) return F[(size_t) n] + f[(size_t) n] * (x - X);
        const double pos = (x + X) * invH;
        int i = (int) pos; if (i >= n) i = n - 1;
        const double t = pos - i, t2 = t * t, t3 = t2 * t;
        const size_t k = (size_t) i;
        return (2 * t3 - 3 * t2 + 1) * F[k] + (t3 - 2 * t2 + t) * h * f[k] + (-2 * t3 + 3 * t2) * F[k + 1] + (t3 - t2) * h * f[k + 1];
    }
    inline double curve (double x) const noexcept { return fun (x); }
private:
    std::function<double (double)> fun; int n = 0;
    std::vector<double> F, f;
};

class Tube
{
public:
    void prepare (double fs, double capHz = 1.0) { useCap = capHz > 0.0; cap.prepare (fs, useCap ? capHz : 1.0); reset(); }
    void reset() { cap.reset(); x1 = 0; F1 = tab != nullptr ? tab->integral (0.0) : 0.0; }
    void set (const CurveTable* t) { tab = t; F1 = tab->integral (x1); }
    inline double process (double u) noexcept
    {
        const double Fu = tab->integral (u), dx = u - x1;
        const double y = std::abs (dx) > 1.0e-3 ? (Fu - F1) / dx : tab->curve (0.5 * (u + x1));
        x1 = u; F1 = Fu;
        return useCap ? cap.process (y) : y;
    }
private:
    const CurveTable* tab = nullptr;
    double x1 = 0, F1 = 0; bool useCap = true;
    CapHP cap;
};

// el ADAA promedia media muestra por etapa (-0.12 dB a 20 kHz a 8x): este FIR de fase lineal lo devuelve a plano
class AdaaEq
{
public:
    void reset() { z1 = z2 = 0; }
    inline double process (double x, double a) noexcept { const double y = -a * x + (1 + 2 * a) * z1 - a * z2; z2 = z1; z1 = x; return y; }
private:
    double z1 = 0, z2 = 0;
};

// ---------------------------------------------------------------------------------------------
// V3.2: compresor optico ajustado a la referencia que eligio el usuario (renders con tonos en escalera de -40 a 0 dBFS,
// rafagas corta y larga y tonos de 60 Hz / 1 kHz / 8 kHz, una perilla cada vez). Modelo de la celda:
//   - el sidechain pasa por un paso alto de 1er orden (los graves comprimen menos) y enciende el LED;
//   - el LED tiene umbral (por debajo no da luz) y su brillo sigue a la senal con el ATTACK al subir;
//   - la LDR conduce mas con mas luz y se satura (la reduccion se queda en ~10 dB como maximo);
//   - la conduccion sube en escala logaritmica (por eso el ataque "espera" y luego cae rapido) y baja
//     segun RELEASE, sin memoria (una rafaga corta y una larga sueltan igual, como en la referencia).
// Las perillas se interpolan (en escala log) entre las tres posiciones medidas: minimo, centro y maximo.
struct OptoFit
{
    // valores ajustados a la referencia (7 renders medidos, ver tests/TopStrip3Test.cpp)
    static constexpr double fhp = 71.69, tlr = 0.00103, vled = -12.363, gam = 1.259, gmax = 1.839, tC = 0.00485;
    static constexpr double T0 = -10.99, Tslope = 1.0255;                                  // dB de luz por dB de perilla THRESHOLD
    // ATTACK (luz y celda) y RELEASE en las 3 posiciones medidas: minimo, centro, maximo (segundos)
    static constexpr double tla[3] { 0.00005, 0.00084, 0.00246 }, tA[3] { 0.00488, 0.05175, 0.09469 };
    static constexpr double tR[3] { 0.03149, 0.22762, 0.33135 };
    // RATIO: cuanta luz llega al LED (dB), cuanto pesa la celda, y cuanto mas rapido agarra / mas lento suelta.
    // Medido en 4 y al maximo (20); en 2 no comprime con THRESHOLD 0 (se pone +20 dB menos luz); en 1 no comprime.
    static constexpr double rR[4] { 1.0, 2.0, 4.0, 20.0 }, rS[4] { 30.0, 20.0, 0.0, -4.43 }, rM[4] { 0.0, 1.0, 1.0, 1.739 };
    static constexpr double rA[4] { 1.0, 1.0, 1.0, 3.505 }, rRel[4] { 1.0, 1.0, 1.0, 1.733 };
};
inline double knob3 (const double* v, double t)         // t 0..1 (min, centro 0.5, max), interpolacion log
{
    t = std::clamp (t, 0.0, 1.0);
    const double u = t < 0.5 ? t * 2.0 : (t - 0.5) * 2.0;
    const double a = t < 0.5 ? v[0] : v[1], b = t < 0.5 ? v[1] : v[2];
    return a * std::pow (b / a, u);
}
inline double ratioMap (const double* v, double r)
{
    using F = OptoFit;
    r = std::clamp (r, 1.0, 20.0);
    for (int i = 1; i < 4; ++i)
        if (r <= F::rR[i]) { const double t = std::log (r / F::rR[i - 1]) / std::log (F::rR[i] / F::rR[i - 1]); return v[i - 1] + (v[i] - v[i - 1]) * t; }
    return v[3];
}
class Opto
{
public:
    void prepare (double rate) { fs = rate; reset(); set (0, 4, 20, 500); }
    void reset() { x1 = y1 = e = gs = 0; G = 1e-12; lnG = std::log (G); }
    // thr: perilla (-30..+20), ratio 1..20, attMs 2..200 (perilla log), relMs 100..5000 (perilla log)
    void set (double thr, double ratio, double attMs, double relMs)
    {
        using F = OptoFit;
        auto k1 = [this] (double t) { return 1.0 - std::exp (-1.0 / (t * fs)); };
        const double k = std::tan (pi * F::fhp / fs); hn = 1.0 / (1.0 + k); ha = (k - 1.0) / (1.0 + k);
        const double ta = std::log (std::max (attMs, 2.0) / 2.0) / std::log (100.0), tr = std::log (std::max (relMs, 100.0) / 100.0) / std::log (50.0);
        kla = k1 (knob3 (F::tla, ta)); klr = k1 (F::tlr);
        kA = k1 (knob3 (F::tA, ta) / ratioMap (F::rA, ratio)); kR = k1 (knob3 (F::tR, tr) * ratioMap (F::rRel, ratio));
        kC = k1 (F::tC);
        const double T = std::pow (10.0, (F::T0 + F::Tslope * thr + ratioMap (F::rS, ratio)) / 20.0);
        invT = 1.0 / T; vt = T * std::pow (10.0, F::vled / 20.0);
        m = ratioMap (F::rM, ratio);
    }
    // sc en unidades del modelo; devuelve la reduccion en dB (positiva)
    inline double process (double scModel) noexcept
    {
        const double x = scModel / inScale;
        const double s = hn * (x - x1) - ha * y1; x1 = x; y1 = s;
        const double a = std::abs (s);
        e += (a - e) * (a > e ? kla : klr);
        const double L = e - vt;
        const double Gt = L > 0.0 ? [this, L] { const double u = std::exp (OptoFit::gam * std::log (L * invT)); return OptoFit::gmax * u / (1.0 + u); }() : 0.0;
        if (Gt > G) { lnG += (std::log (Gt) - lnG) * kA; G = std::exp (lnG); }
        else if (G > 1.0e-12) { G += (Gt - G) * kR; if (G < 1.0e-12) G = 1.0e-12; lnG = std::log (G); }
        gs += (20.0 * std::log10 (1.0 + G) * m - gs) * kC;
        return gs;
    }
    double reduction() const { return gs; }
private:
    double fs = 384000.0, hn = 1, ha = 0, kla = 1, klr = 1, kA = 1, kR = 1, kC = 1, invT = 1, vt = 0, m = 1;
    double x1 = 0, y1 = 0, e = 0, G = 1e-12, lnG = -27.6, gs = 0;
};
} // namespace s737c
