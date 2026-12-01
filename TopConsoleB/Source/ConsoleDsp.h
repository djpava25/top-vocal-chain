#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <complex>
#include "DSP/Biquad.h"

// Motor de TOP CONSOLE B 2.0: canal de consola de gran formato (diseno propio de Dj Pava Hm Music).
// Modelado con los datos publicados de las consolas de la serie 4000 y de sus reediciones:
//  - EQ de 4 bandas en tres versiones: "B" (la original), "marron" (la '02) y "negro" (la '242)
//      B:      +-15 dB, medios Q 0.5-2.5, shelves de 6 dB/oct, campana Q 0.8, filtros 12 dB/oct
//      marron: +-15 dB, medios Q 0.5-2.5, shelves de 6 dB/oct, campana Q 0.8, filtros 12 dB/oct, medios mas suaves
//      negro:  +-18 dB, medios Q 0.5-4, shelves de 12 dB/oct, campana Q 1.3, pasa altos 18 dB/oct
//    (en la serie E la Q no cambia con la ganancia: eso llego despues con la serie G)
//    HF 1.5-16 kHz, HMF 0.6-7 kHz, LMF 0.2-2.5 kHz, LF 30-450 Hz, pasa altos 16-350 Hz, pasa bajos 3-22 kHz
//    Las campanas se calculan "a la medida" (matched): la curva no se aplasta cerca de 20 kHz como en un EQ digital comun.
//  - Preamp con transformador: la distorsion sale sobre todo en los graves (nucleo del transformador) y se compensa el nivel
//  - Dinamica "B": deteccion de pico con el VCA dentro del lazo (realimentacion), ratios fijos y de-esser
//    Dinamica "E": deteccion RMS, rodilla suave (o dura), ratio continuo 1:1 a infinito, ataque segun el programa (3-30 ms)
//      o rapido (3 ms para 20 dB), release 0.1-4 s logaritmico o lineal (el lineal sube el umbral 6 dB)
//    Las dos tienen make-up automatico: al bajar el umbral sube la ganancia
//  - Gate 20:1 o expansor 2:1 con histeresis, hold y ataque de 1.5 ms (rapido 0.1 ms) por 40 dB
//  - Fader VCA: armonicos que dependen del nivel (2o a nivel normal; al empujarlo bajan los pares y suben los impares)
//    y recorte a +26 dBu (0 dBu = -18 dBFS)
//  - Opcionales: ruido de la consola (-94 dBu) y variacion analogica entre L y R
namespace tcb
{
inline float dB2g (float d) { return std::pow (10.0f, d * 0.05f); }
inline float g2dB (float g) { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }
inline float coefMs (double sr, float ms) { return 1.0f - std::exp (-1.0f / (float) (std::max (0.001f, ms) * 0.001 * sr)); }
constexpr float dBuRef = 7.943282f;      // 0 dBu = -18 dBFS  ->  multiplicar por esto pasa de "FS" a "dBu lineal"

// posiciones del selector de ratio "B" (la ultima es el modo de-esser)
inline const std::array<float, 10>& ratios() { static const std::array<float, 10> r { 1, 1.5f, 2, 3, 4, 6, 10, 20, 100, 4 }; return r; }
constexpr int dsPosition = 9;
enum EqType { EqB = 0, EqBrown = 1, EqBlack = 2 };
enum DynType { DynB = 0, DynE = 1 };

struct Params
{
    float inTrim = 0, drive = 0; bool phase = false;
    float hpf = 16, lpf = 22000; bool filtIn = true, filtSc = false;
    float lfG = 0, lfF = 100, hmfG = 0, hmfF = 2500, hmfQ = 1, lmfG = 0, lmfF = 600, lmfQ = 1, hfG = 0, hfF = 8000;
    bool lfBell = false, hfBell = false, eqIn = true, eqSc = false;
    int eqType = EqB, dynType = DynB;
    int ratio = 0; float ratioE = 4, thr = -20, rel = 0.3f; bool fast = false, hardKnee = false, linRel = false;
    float gRange = 0, gThr = -40, gRel = 0.25f, gHold = 0; bool gFast = false, gExp = false;
    bool dynIn = true, dynPre = false, extSc = false;
    float fader = 0, outTrim = 0; bool cut = false;
    bool preIn = true, mono = false, listen = false; float width = 1, pan = 0, mix = 1;
    bool noise = false, tol = false;
};

//==============================================================================
// Filtros "a la medida" (Vicanek, Matched Second Order Digital Filters): misma curva que el circuito analogico hasta Nyquist
struct Matched
{
    static void poles (double w0, double q, double& a1, double& a2)
    {
        a2 = std::exp (-2.0 * q * w0);
        a1 = q <= 1.0 ? -2.0 * std::exp (-q * w0) * std::cos (std::sqrt (1.0 - q * q) * w0)
                      : -2.0 * std::exp (-q * w0) * std::cosh (std::sqrt (q * q - 1.0) * w0);
    }
    // campana: H(s) = (s^2 + s*A/Q + 1) / (s^2 + s/(A*Q) + 1), A = raiz de la ganancia (reciproca: el corte es espejo del realce)
    static void peak (tvc::Biquad& b, double fs, double f0, double Q, double dB)
    {
        f0 = std::min (f0, fs * 0.49);
        const double G = std::pow (10.0, dB / 20.0), w0 = 2.0 * juce::MathConstants<double>::pi * f0 / fs;
        const double A = std::sqrt (G);
        double a1, a2; poles (w0, 1.0 / (2.0 * Q * A), a1, a2);
        const double A0 = (1 + a1 + a2) * (1 + a1 + a2), A1 = (1 - a1 + a2) * (1 - a1 + a2), A2 = -4 * a2;
        const double s = std::sin (w0 / 2), phi1 = s * s, phi0 = 1 - phi1, phi2 = 4 * phi0 * phi1;
        const double R1 = (A0 * phi0 + A1 * phi1 + A2 * phi2) * G * G;
        const double R2 = (-A0 + A1 + 4 * (phi0 - phi1) * A2) * G * G;
        const double B0 = A0, B2 = (R1 - R2 * phi1 - B0) / (4 * phi1 * phi1), B1 = R2 + B0 + 4 * (phi1 - phi0) * B2;
        const double sB1 = std::sqrt (std::max (0.0, B1)), W = 0.5 * (std::sqrt (B0) + sB1);
        const double b0 = 0.5 * (W + std::sqrt (std::max (0.0, W * W + B2))), b1 = 0.5 * (std::sqrt (B0) - sB1), b2 = -B2 / (4 * b0);
        b.setNormalised (b0, b1, b2, 1.0, a1, a2);
    }
    // pasa bajos de 2o orden
    static void lowPass (tvc::Biquad& b, double fs, double f0, double Q)
    {
        f0 = std::min (f0, fs * 0.49);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * f0 / fs;
        double a1, a2; poles (w0, 1.0 / (2.0 * Q), a1, a2);
        const double A0 = (1 + a1 + a2) * (1 + a1 + a2), A1 = (1 - a1 + a2) * (1 - a1 + a2), A2 = -4 * a2;
        const double s = std::sin (w0 / 2), phi1 = s * s, phi0 = 1 - phi1, phi2 = 4 * phi0 * phi1;
        const double R1 = (A0 * phi0 + A1 * phi1 + A2 * phi2) * Q * Q;
        const double B0 = A0, B1 = (R1 - B0 * phi0) / phi1;
        const double b0 = 0.5 * (std::sqrt (B0) + std::sqrt (std::max (0.0, B1))), b1 = std::sqrt (B0) - b0;
        b.setNormalised (b0, b1, 0.0, 1.0, a1, a2);
    }
};

// pasa altos de 1er orden para frecuencias muy bajas (el del Biquad no baja de 10 Hz)
inline void dcBlock (tvc::Biquad& b, double fs, double f)
{
    const double p = std::exp (-2.0 * juce::MathConstants<double>::pi * f / fs), g = 0.5 * (1.0 + p);
    b.setNormalised (g, -g, 0.0, 1.0, -p, 0.0);
}

// shelves de 1er orden (6 dB/oct): "freq" es donde la curva llega a la mitad de los dB.
// "A la medida": el polo es el del circuito y la magnitud coincide con la analogica en 0 Hz, en la frecuencia
// del control y en Nyquist (asi no se deforma cerca de 20 kHz como con la transformacion bilineal)
//   analogico: bajo  H(s) = (s + w*r) / (s + w/r)        (DC = G, arriba = 1)
//              alto  H(s) = (r*s + w) / (s/r + w)         (arriba = G, DC = 1)
inline void shelf1 (tvc::Biquad& b, double fs, double f, double dB, bool high)
{
    const double G = std::pow (10.0, dB / 20.0), r = std::sqrt (G), pi = juce::MathConstants<double>::pi;
    const double w = 2.0 * pi * f, wN = pi * fs;
    const double p = std::exp (-(high ? w * r : w / r) / fs);
    auto Ha2 = [&] (double om)
    {
        const std::complex<double> s (0.0, om);
        const auto h = high ? (r * s + w) / (s / r + w) : (s + w * r) / (s + w / r);
        return std::norm (h);
    };
    auto D2 = [p] (double wd) { return 1.0 + p * p - 2.0 * p * std::cos (wd); };
    const double B0 = Ha2 (0.0) * D2 (0.0), B1 = Ha2 (wN) * D2 (pi);
    const double fm = std::min (f, 0.45 * fs), wm = 2.0 * pi * fm / fs;
    const double ph1 = std::sin (wm / 2) * std::sin (wm / 2), ph0 = 1.0 - ph1, ph2 = 4.0 * ph0 * ph1;
    const double B2 = (Ha2 (2.0 * pi * fm) * D2 (wm) - B0 * ph0 - B1 * ph1) / ph2;
    const double sB0 = std::sqrt (B0), sB1 = std::sqrt (B1), W = 0.5 * (sB0 + sB1);
    const double b0 = 0.5 * (W + std::sqrt (std::max (0.0, W * W + B2))), b1 = 0.5 * (sB0 - sB1), b2 = -B2 / (4.0 * b0);
    b.setNormalised (b0, b1, b2, 1.0, -p, 0.0);
}

struct EqSpec { float maxDb, qMin, qMax, bellQ; bool shelf2; float midScale; };
inline EqSpec eqSpec (int t)
{
    if (t == EqBlack) return { 18.0f, 0.5f, 4.0f, 1.3f, true, 1.0f };
    if (t == EqBrown) return { 15.0f, 0.5f, 2.5f, 0.8f, false, 0.85f };   // el marron es mas ancho y suave en los medios
    return { 15.0f, 0.5f, 2.5f, 0.8f, false, 1.0f };
}

//==============================================================================
// Filtros: pasa altos 12 dB/oct (B y marron) o 18 dB/oct (negro), pasa bajos 12 dB/oct (siempre)
struct Filters
{
    std::array<tvc::Biquad, 2> hp2, hp1, lp;
    float lastH = -1, lastL = -1; int lastT = -1; float tolF[2] { 1, 1 };
    double sr = 44100;
    void prepare (double r) { sr = r; lastH = lastL = -1; lastT = -1; for (auto* a : { &hp2, &hp1, &lp }) for (auto& b : *a) b.reset(); }
    bool hpOn (const Params& p) const { return p.hpf > 17.0f; }
    bool lpOn (const Params& p) const { return p.lpf < 21500.0f; }
    void update (const Params& p)
    {
        if (p.hpf != lastH || p.eqType != lastT)
            for (int c = 0; c < 2; ++c)
            {
                const double f = p.hpf * tolF[c];
                if (p.eqType == EqBlack) { hp2[(size_t) c].setHighPass (sr, f, 1.0); hp1[(size_t) c].setHighPass1 (sr, f); }   // Butterworth de 3er orden
                else { hp2[(size_t) c].setHighPass (sr, f, 0.7071); hp1[(size_t) c].setIdentity(); }
            }
        if (p.lpf != lastL || p.eqType != lastT)
            for (int c = 0; c < 2; ++c) Matched::lowPass (lp[(size_t) c], sr, p.lpf * tolF[c], 0.7071);
        lastH = p.hpf; lastL = p.lpf; lastT = p.eqType;
    }
    float process (int c, float x, const Params& p)
    {
        if (hpOn (p)) x = hp1[(size_t) c].process (hp2[(size_t) c].process (x));
        if (lpOn (p)) x = lp[(size_t) c].process (x);
        return x;
    }
};

// EQ de 4 bandas segun el tipo
struct Eq
{
    std::array<std::array<tvc::Biquad, 4>, 2> b;
    std::array<float, 16> last {};
    std::array<bool, 4> on {};
    float tolF[2] { 1, 1 }, tolG[2] { 0, 0 };
    double sr = 44100;
    void prepare (double r) { sr = r; last.fill (-999.0f); for (auto& c : b) for (auto& x : c) x.reset(); }
    void design (int c, const Params& p)
    {
        auto& d = b[(size_t) c];
        const auto s = eqSpec (p.eqType);
        const float tf = tolF[c], tg = tolG[c];
        auto g = [&] (float v) { return std::abs (v) < 0.02f ? 0.0f : juce::jlimit (-s.maxDb, s.maxDb, v) + tg; };
        auto q = [&] (float v) { return (double) juce::jlimit (s.qMin, s.qMax, v); };
        // medios de Q constante: el ancho no cambia al subir o bajar la ganancia; el corte es espejo del realce
        auto mid = [&] (tvc::Biquad& bq, float f, float qq, float gg) { Matched::peak (bq, sr, f * tf, q (qq) * s.midScale, gg); };
        if (p.lfBell) Matched::peak (d[0], sr, p.lfF * tf, s.bellQ, g (p.lfG));
        else if (s.shelf2) d[0].setLowShelf (sr, p.lfF * tf, g (p.lfG));
        else shelf1 (d[0], sr, p.lfF * tf, g (p.lfG), false);
        mid (d[1], p.lmfF, p.lmfQ, g (p.lmfG));
        mid (d[2], p.hmfF, p.hmfQ, g (p.hmfG));
        if (p.hfBell) Matched::peak (d[3], sr, p.hfF * tf, s.bellQ, g (p.hfG));
        else if (s.shelf2) d[3].setHighShelf (sr, std::min ((double) p.hfF * tf, sr * 0.45), g (p.hfG));
        else shelf1 (d[3], sr, p.hfF * tf, g (p.hfG), true);
    }
    void update (const Params& p)
    {
        const std::array<float, 16> cur { p.lfG, p.lfF, (float) p.lfBell, p.lmfG, p.lmfF, p.lmfQ, p.hmfG, p.hmfF, p.hmfQ, p.hfG, p.hfF, (float) p.hfBell,
                                          (float) p.eqType, tolF[0], tolG[0], 0 };
        on = { std::abs (p.lfG) > 0.02f, std::abs (p.lmfG) > 0.02f, std::abs (p.hmfG) > 0.02f, std::abs (p.hfG) > 0.02f };
        if (cur == last) return;
        last = cur;
        design (0, p); design (1, p);
    }
    float process (int c, float x)
    {
        for (int i = 0; i < 4; ++i) if (on[(size_t) i]) x = b[(size_t) c][(size_t) i].process (x);
        return x;
    }
};

//==============================================================================
// Preamp con transformador: el nucleo satura con el flujo (graves), el amplificador agrega pares; nivel compensado.
// DRIVE 0 = entrada de linea (sin transformador, limpia). Al subirlo es como subir la ganancia de mic y bajar el fader.
struct Preamp
{
    std::array<tvc::Biquad, 2> lowSplit, dc, coupling, top;
    float tolD[2] { 1, 1 };
    double sr = 44100;
    void prepare (double r)
    {
        sr = r;
        for (auto& f : lowSplit) { f.setLowPass1 (sr, 180.0); f.reset(); }
        for (auto& f : dc) { dcBlock (f, sr, 5.0); f.reset(); }
        for (auto& f : coupling) { dcBlock (f, sr, 4.0); f.reset(); }                                    // acople del transformador
        for (auto& f : top) { f.setHighShelf (sr, std::min (19000.0, sr * 0.45), -0.35); f.reset(); }   // caida suave arriba
    }
    float process (int c, float x, float drive)
    {
        if (drive <= 0.001f) return x;
        const float d = juce::jlimit (0.0f, 1.0f, drive * tolD[c]);
        const float k = 0.6f + 2.8f * d;
        const float u = coupling[(size_t) c].process (x) * k;
        const float lo = lowSplit[(size_t) c].process (u), hi = u - lo;
        // nucleo: impares (3o) sobre todo en graves; amplificador: algo de 2o en toda la banda
        auto core = [] (float v) { return v / std::sqrt (1.0f + 0.6f * v * v); };
        auto amp = [] (float v) { return std::tanh (0.3f * v + 0.012f * v * v) / 0.3f; };
        float y = amp (core (lo) + hi);
        y = dc[(size_t) c].process (y) / k;
        return top[(size_t) c].process (y);
    }
};

//==============================================================================
// Compresor "B": realimentacion con deteccion de pico (VCA en el lazo) y modo de-esser
struct CompressorB
{
    float env = 0, gr = 0;
    std::array<tvc::Biquad, 2> dsHp;
    double sr = 44100;
    void prepare (double r) { sr = r; env = gr = 0; for (auto& f : dsHp) { f.setHighPass (sr, 4500.0, 0.707); f.reset(); } }
    float step (float detL, float detR, const Params& p)
    {
        const bool ds = p.ratio == dsPosition;
        float d;
        if (ds) d = std::max (std::abs (dsHp[0].process (detL)), std::abs (dsHp[1].process (detR))) * 4.0f;
        else d = std::max (std::abs (detL), std::abs (detR));
        const float fb = ds ? d : d * dB2g (-gr);
        const float a = coefMs (sr, ds ? 0.5f : (p.fast ? 0.3f : 3.0f));
        const float rl = coefMs (sr, ds ? 50.0f : p.rel * 1000.0f);
        env += (fb - env) * (fb > env ? coefMs (sr, 0.1f) : coefMs (sr, 30.0f));
        const float ratio = ratios()[(size_t) p.ratio];
        const float over = g2dB (env) - p.thr;
        float t = 0.0f;
        if (ratio > 1.0f && over > 0.0f) t = std::min (40.0f, over * (ratio - 1.0f) * (ds ? 0.25f : 1.0f));
        if (ds) t = std::min (t, 12.0f);
        gr += (t - gr) * (t > gr ? a : rl);
        return dB2g (-gr);
    }
    float makeup (const Params& p) const
    {
        if (p.ratio == dsPosition) return 0.0f;
        // make-up automatico (de la serie B en adelante): cuanto mas bajo el umbral, mas ganancia.
        // Devuelve el 60 % de lo que pierde una senal a 0 dBu (-18 dBFS)
        const float r = ratios()[(size_t) p.ratio];
        return r > 1.0f ? std::max (0.0f, -18.0f - p.thr) * (1.0f - 1.0f / r) * 0.6f : 0.0f;
    }
};

// Compresor "E": deteccion RMS, rodilla suave, ataque segun el programa, release log o lineal
struct CompressorE
{
    float ms = 0, gr = 0, atk = 13.0f;
    double sr = 44100;
    void prepare (double r) { sr = r; ms = 0; gr = 0; atk = 13.0f; }
    static float ratioOf (const Params& p) { return p.ratioE >= 99.0f ? 1000.0f : std::max (1.0f, p.ratioE); }
    float thrOf (const Params& p) const { return p.thr + (p.linRel ? 6.0f : 0.0f); }
    float curve (float lvl, const Params& p) const
    {
        const float r = ratioOf (p);
        if (r <= 1.001f) return 0.0f;
        const float slope = 1.0f - 1.0f / r, over = lvl - thrOf (p);
        const float knee = p.hardKnee ? 0.0f : 10.0f;
        if (knee > 0.0f && over > -knee * 0.5f && over < knee * 0.5f) { const float t = over + knee * 0.5f; return slope * t * t / (2.0f * knee); }
        return over > 0.0f ? slope * over : 0.0f;
    }
    float step (float detL, float detR, const Params& p)
    {
        const float x2 = std::max (detL * detL, detR * detR);
        ms += (x2 - ms) * coefMs (sr, 4.0f);                         // convertidor RMS
        const float lvl = 10.0f * std::log10 (std::max (2.0f * ms, 1.0e-12f));   // RMS de un seno = pico
        const float t = std::min (40.0f, curve (lvl, p));
        if (t > gr)
        {
            // normal: segun el programa, de 30 ms (cambios chicos) a 3 ms (golpes grandes); rapido: 3 ms para 20 dB.
            // El golpe que inicia el ataque fija la velocidad hasta que vuelve a soltar
            const float jump = t - gr;
            atk = std::min (atk, 13.0f * std::pow (0.1f, std::min (1.0f, jump / 12.0f)));
            gr += jump * coefMs (sr, p.fast ? 1.3f : atk);
            return dB2g (-gr);
        }
        atk = 13.0f;
        if (p.linRel) gr = std::max (t, gr - 20.0f / (float) (std::max (0.1f, p.rel) * sr));     // lineal: 20 dB en el tiempo de release
        else gr += (t - gr) * coefMs (sr, p.rel * 1000.0f / 3.0f);                                     // logaritmico
        return dB2g (-gr);
    }
    float makeup (const Params& p) const
    {
        // make-up automatico: el 60 % de lo que pierde una senal a 0 dBu (-18 dBFS), igual que en "B"
        return std::max (0.0f, curve (-18.0f, p) * 0.6f);
    }
};

// Gate 20:1 / expansor 2:1 con histeresis y hold
struct Gate
{
    float env = 0, gain = 1, gDb = 0; int hold = 0; bool open = true;
    double sr = 44100;
    void prepare (double r) { sr = r; env = 0; gain = 1; gDb = 0; hold = 0; open = true; }
    float step (float detL, float detR, const Params& p)
    {
        if (p.gRange <= 0.01f) { gain = 1; gDb = 0; return 1.0f; }
        const float d = std::max (std::abs (detL), std::abs (detR));
        env += (d - env) * (d > env ? 0.5f : coefMs (sr, 2.0f));
        const float lvl = g2dB (env);
        const float hyst = 2.0f + p.gRange * 0.1f;                      // la histeresis crece con el rango
        if (lvl > p.gThr) { open = true; hold = (int) (p.gHold * sr); }
        else if (lvl < p.gThr - hyst) { if (hold > 0) --hold; else open = false; }
        else if (hold > 0) --hold;
        float target = 0.0f;
        if (p.gExp) { if (lvl < p.gThr && hold <= 0) target = -std::min (p.gRange, p.gThr - lvl); }   // expansor 2:1 (sin salto)
        else if (! open) target = -std::min (p.gRange, (p.gThr - lvl) * 19.0f);                      // puerta 20:1
        // ataque: 1.5 ms (rapido 0.1 ms) por 40 dB; cierre en rampa en dB (RELEASE = tiempo de cerrar el rango)
        if (target > gDb) gDb = std::min (target, gDb + 40.0f / (float) ((p.gFast ? 0.1f : 1.5f) * 0.001 * sr));
        else gDb = std::max (target, gDb - p.gRange / (float) (std::max (0.01f, p.gRel) * sr));
        gain = dB2g (gDb);
        return gain;
    }
};

// Fader VCA (tipo dbx 202): armonicos que dependen del nivel y recorte a +26 dBu.
// A nivel de linea (0 dBu) el 2o armonico queda cerca de -60 dB; al empujar el fader bajan los pares y suben los impares.
struct VcaFader
{
    std::array<tvc::Biquad, 2> dc;
    float gSm = 1.0f, tolA[2] { 1, 1 };
    double sr = 44100;
    void prepare (double r) { sr = r; for (auto& f : dc) { dcBlock (f, sr, 5.0); f.reset(); } gSm = 1; }
    float process (int c, float x, float faderDb)
    {
        const float u = x * gSm * dBuRef;                   // en "dBu lineal": 1.0 = 0 dBu
        const float push = juce::jlimit (0.0f, 1.0f, faderDb / 12.0f);
        const float a2 = 2.0e-3f * tolA[c] * dB2g (-10.0f * push), a3 = 2.0e-4f * dB2g (10.0f * push);
        // impares: curva suave equivalente a -a3*u^3 a nivel normal; pares: a2*u^2 (sin su DC, para no mover la fase)
        const float L = 1.0f / std::sqrt (3.0f * a3);
        float y = L * std::tanh (u / L);
        y += dc[(size_t) c].process (a2 * y * y);
        // recorte suave de +23 a +26 dBu
        constexpr float lim = 19.95f, k0 = 14.0f;
        const float ay = std::abs (y);
        if (ay > k0) y = std::copysign (k0 + (lim - k0) * std::tanh ((ay - k0) / (lim - k0)), y);
        return y / dBuRef;
    }
};

//==============================================================================
struct Strip
{
    Filters filt, filtSc; Eq eq, eqSc; Preamp pre; CompressorB compB; CompressorE compE; Gate gate; VcaFader vca;
    float inSm = 1, outSm = 1, makeSm = 1;
    double sr = 44100;
    std::atomic<float> compGr { 0 }, gateGr { 0 };
    uint32_t noiseSeed = 0x2545F491u;
    bool tolApplied = false;
    void prepare (double r)
    {
        sr = r;
        filt.prepare (sr); filtSc.prepare (sr); eq.prepare (sr); eqSc.prepare (sr); pre.prepare (sr);
        compB.prepare (sr); compE.prepare (sr); gate.prepare (sr); vca.prepare (sr);
        tolApplied = false;
    }
    // variacion analogica: cada lado con su tolerancia (como dos canales reales de la consola)
    void setTolerance (bool on)
    {
        if (on == tolApplied) return;
        tolApplied = on;
        const float f[2] { on ? 1.012f : 1.0f, on ? 0.991f : 1.0f }, g[2] { on ? 0.12f : 0.0f, on ? -0.09f : 0.0f }, d[2] { on ? 1.04f : 1.0f, on ? 0.96f : 1.0f };
        for (int c = 0; c < 2; ++c)
        {
            filt.tolF[c] = filtSc.tolF[c] = eq.tolF[c] = eqSc.tolF[c] = f[c];
            eq.tolG[c] = eqSc.tolG[c] = g[c];
            pre.tolD[c] = d[c]; vca.tolA[c] = c == 0 ? 1.3f : 0.75f;
            if (! on) vca.tolA[c] = 1.0f;
        }
        filt.lastH = filt.lastL = filtSc.lastH = filtSc.lastL = -1;
        eq.last.fill (-999.0f); eqSc.last.fill (-999.0f);
    }
    inline float noiseSample()
    {
        noiseSeed ^= noiseSeed << 13; noiseSeed ^= noiseSeed >> 17; noiseSeed ^= noiseSeed << 5;
        return (float) (int32_t) noiseSeed * (1.0f / 2147483648.0f);
    }
    void process (float* L, float* R, int n, const float* scL, const float* scR, const Params& p)
    {
        setTolerance (p.tol);
        filt.update (p); filtSc.update (p); eq.update (p); eqSc.update (p);
        const float inT = dB2g (p.inTrim) * (p.phase ? -1.0f : 1.0f);
        const float faderG = p.fader <= -59.9f ? 0.0f : dB2g (p.fader);
        const float outT = dB2g (p.outTrim) * (p.cut ? 0.0f : 1.0f);
        const float drive = p.drive / 100.0f;
        const bool isE = p.dynType == DynE;
        const float makeT = p.dynIn ? dB2g (isE ? compE.makeup (p) : compB.makeup (p)) : 1.0f;
        const float noiseAmp = p.noise ? dB2g (-94.0f) / dBuRef * 1.7f : 0.0f;    // -94 dBu (ruido blanco, valor RMS)
        float cmax = 0, gmin = 1;
        for (int i = 0; i < n; ++i)
        {
            inSm += (inT - inSm) * 0.002f;
            float x[2] { L[i] * inSm, R[i] * inSm };
            if (p.noise) for (int c = 0; c < 2; ++c) x[c] += noiseAmp * noiseSample();
            if (p.preIn) for (int c = 0; c < 2; ++c) x[c] = pre.process (c, x[c], drive);
            bool listened = false;
            auto eqStage = [&] (float* v)
            {
                for (int c = 0; c < 2; ++c)
                {
                    if (p.filtIn && ! p.filtSc) v[c] = filt.process (c, v[c], p);
                    if (p.eqIn && ! p.eqSc) v[c] = eq.process (c, v[c]);
                }
            };
            auto dynStage = [&] (float* v)
            {
                if (! p.dynIn) return;
                float s[2] { v[0], v[1] };
                if (p.extSc && scL != nullptr) { s[0] = scL[i]; s[1] = scR != nullptr ? scR[i] : scL[i]; }
                for (int c = 0; c < 2; ++c)
                {
                    if (p.filtIn && p.filtSc) s[c] = filtSc.process (c, s[c], p);
                    if (p.eqIn && p.eqSc) s[c] = eqSc.process (c, s[c]);
                }
                const float gc = isE ? compE.step (s[0], s[1], p) : compB.step (s[0], s[1], p);
                const float gg = gate.step (s[0], s[1], p);
                cmax = std::max (cmax, isE ? compE.gr : compB.gr);
                gmin = std::min (gmin, gg);
                makeSm += (makeT - makeSm) * 0.001f;
                const float gcm = p.mix * gc * makeSm + (1.0f - p.mix);      // mezcla paralela del compresor
                if (p.listen) { listened = true; for (int c = 0; c < 2; ++c) v[c] = s[c]; return; }
                for (int c = 0; c < 2; ++c) v[c] *= gcm * gg;
            };
            if (p.dynPre) { dynStage (x); eqStage (x); }
            else { eqStage (x); dynStage (x); }
            vca.gSm += (faderG - vca.gSm) * 0.002f;
            outSm += (outT - outSm) * 0.002f;
            if (listened) { L[i] = x[0]; R[i] = x[1]; continue; }
            for (int c = 0; c < 2; ++c) x[c] = vca.process (c, x[c], p.fader) * outSm;
            if (p.width != 1.0f || p.mono)
            {
                const float m = 0.5f * (x[0] + x[1]), sd = 0.5f * (x[0] - x[1]) * (p.mono ? 0.0f : p.width);
                x[0] = m + sd; x[1] = m - sd;
            }
            if (p.pan != 0.0f) { x[0] *= std::min (1.0f, 1.0f - p.pan); x[1] *= std::min (1.0f, 1.0f + p.pan); }
            L[i] = x[0]; R[i] = x[1];
        }
        compGr.store (p.dynIn ? cmax : 0.0f);
        gateGr.store (p.dynIn ? -g2dB (gmin) : 0.0f);
    }
};
} // namespace tcb
