#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <complex>
#include "DSP/Biquad.h"

// Motor de TOP CONSOLE E (diseno propio de Dj Pava Hm Music).
// Ajustado con 32 exportaciones del archivo prueba_VOX_AnalogHM.wav pasadas por una referencia de software que eligio el usuario:
//  - Preamp: entrada de linea (+-20.5 dB) o de microfono (-20 a +70 dB; equivale a la de linea menos 11 dB), PAD de -20 dB,
//    transformador opcional (MIC +20 = +8.96 dB). 2o armonico que crece 1 dB por dB (-57.9 dB a 0 dBFS) y recorte casi duro a +4 dBFS.
//    Acople de entrada de 2o orden a 18 Hz (Q 0.66) y caida minima arriba (-0.1 dB a 20 kHz)
//  - Filtros: pasa altos de 3er orden (Q 0.88) en NEGRO y de 2o orden (Q 0.76) en MARRON, pasa bajos de 2o orden (Q 0.715).
//    El pasa altos negro sube la banda de paso +0.7 dB (+0.2 dB al tope) y el marron la baja 0.18 dB, como en la referencia
//  - EQ NEGRO: medios de Q proporcional (se ensanchan al subir la ganancia), shelf de graves de 1er orden con un pequeno valle
//    encima, shelf de agudos de 2o orden suave, campanas anchas. MARRON: medios de Q constante, shelf de agudos con joroba
//    Todas las curvas se calculan "a la medida" (no se aplastan cerca de 20 kHz)
//  - Compresor: detector de pico rapido, rodilla muy suave (16 a 26 dB), ratio, umbral y make-up medidos;
//    ataque rapido 1.4 ms o automatico 50 ms; release doble (rapido y lento) que crece con la perilla
//  - Expansor 1:2.1, Gate 1 (histeresis corta) y Gate 2 (histeresis de 10 dB), cierre exponencial
namespace tce
{
inline float dB2g (float d) { return std::pow (10.0f, d * 0.05f); }
inline float g2dB (float g) { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }
inline float coefT (double sr, double sec) { return (float) std::exp (-1.0 / (std::max (1.0e-5, sec) * sr)); }
inline float interp (float x, std::initializer_list<std::pair<float, float>> pts)
{
    auto it = pts.begin(); auto prev = *it;
    if (x <= prev.first) return prev.second;
    for (++it; it != pts.end(); ++it)
    {
        if (x <= it->first) { const float t = (x - prev.first) / (it->first - prev.first); return prev.second + t * (it->second - prev.second); }
        prev = *it;
    }
    return prev.second;
}
constexpr float dBuRef = 7.943282f;      // 0 dBu = -18 dBFS
enum EqType { EqBrown = 0, EqBlack = 1 };
enum GateMode { GExpand = 0, GGate1 = 1, GGate2 = 2 };

struct Params
{
    float lineGain = 0, micGain = 30; bool mic = false, xfmr = false, pad = false, phase = false, preIn = true;
    float hpf = 16, lpf = 22000; bool filtIn = true, filtSc = false;
    float lfG = 0, lfF = 100, lmfG = 0, lmfF = 600, lmfQ = 1, hmfG = 0, hmfF = 2500, hmfQ = 1, hfG = 0, hfF = 8000;
    bool lfBell = false, hfBell = false, eqIn = true, eqSc = false;
    int eqType = EqBlack;
    float ratio = 4, thr = 0, rel = 0.3f; bool fast = false;
    float gRange = 0, gThr = -10, gRel = 0.25f, gHold = 0; bool gFast = false; int gMode = GExpand;
    bool dynIn = true, dynPre = false, extSc = false;
    float fader = 0, outTrim = 0; bool cut = false;
    bool mono = false, listen = false; float width = 1, pan = 0, mix = 1;
    bool noise = false, tol = false;
};

//==============================================================================
// Filtros "a la medida" (Vicanek, Matched Second Order Digital Filters): la curva del circuito analogico hasta Nyquist
namespace mt
{
inline void poles (double w0, double zeta, double& a1, double& a2)
{
    a2 = std::exp (-2.0 * zeta * w0);
    a1 = zeta <= 1.0 ? -2.0 * std::exp (-zeta * w0) * std::cos (std::sqrt (1.0 - zeta * zeta) * w0)
                     : -2.0 * std::exp (-zeta * w0) * std::cosh (std::sqrt (zeta * zeta - 1.0) * w0);
}
// H(s) = (n2 s^2 + n1 w s + n0 w^2) / (s^2 + (w/Q) s + w^2): coincide con el analogico en 0 Hz, en f0 y en Nyquist
inline void analog (tvc::Biquad& b, double fs, double n2, double n1, double n0, double f0, double Q)
{
    const double pi = juce::MathConstants<double>::pi;
    f0 = juce::jlimit (1.0, fs * 0.47, f0);
    const double w = 2.0 * pi * f0 / fs;
    double a1, a2; poles (w, 1.0 / (2.0 * Q), a1, a2);
    auto H2 = [&] (double om)
    {
        const double nr = n0 * w * w - n2 * om * om, ni = n1 * w * om, dr = w * w - om * om, di = w * om / Q;
        return (nr * nr + ni * ni) / (dr * dr + di * di);
    };
    const double A0 = (1 + a1 + a2) * (1 + a1 + a2), A1 = (1 - a1 + a2) * (1 - a1 + a2), A2 = -4.0 * a2;
    const double B0 = A0 * H2 (0.0), B1 = A1 * H2 (pi);
    const double p1 = std::sin (w * 0.5) * std::sin (w * 0.5), p0 = 1.0 - p1, p2 = 4.0 * p0 * p1;
    const double B2 = (H2 (w) * (A0 * p0 + A1 * p1 + A2 * p2) - B0 * p0 - B1 * p1) / p2;
    const double sB0 = std::sqrt (std::max (0.0, B0)), sB1 = std::sqrt (std::max (0.0, B1)), W = 0.5 * (sB0 + sB1);
    const double b0 = 0.5 * (W + std::sqrt (std::max (0.0, W * W + B2))), b1 = 0.5 * (sB0 - sB1), b2 = -B2 / (4.0 * b0);
    b.setNormalised (b0, b1, b2, 1.0, a1, a2);
}
// campana: (s^2 + s A/Q + 1) / (s^2 + s/(A Q) + 1), A = raiz de la ganancia
inline void peak (tvc::Biquad& b, double fs, double f0, double Q, double dB)
{
    const double A = std::pow (10.0, dB / 40.0);
    analog (b, fs, 1.0, A / Q, 1.0, f0, A * Q);
}
// shelf de agudos de 2o orden: A (A s^2 + raiz(A)/Q s + 1) / (s^2 + raiz(A)/Q s + A)
inline void highShelf2 (tvc::Biquad& b, double fs, double f0, double Q, double dB)
{
    const double A = std::pow (10.0, dB / 40.0);
    analog (b, fs, A * A, A / Q, 1.0, f0 * std::sqrt (A), Q);
}
inline void highPass2 (tvc::Biquad& b, double fs, double f0, double Q) { analog (b, fs, 1.0, 0.0, 0.0, f0, Q); }
inline void lowPass2 (tvc::Biquad& b, double fs, double f0, double Q) { analog (b, fs, 0.0, 0.0, 1.0, f0, Q); }
// pasa altos de 1er orden (polo del circuito, ganancia 1 en Nyquist)
inline void highPass1 (tvc::Biquad& b, double fs, double f)
{
    const double p = std::exp (-2.0 * juce::MathConstants<double>::pi * f / fs), g = 0.5 * (1.0 + p);
    b.setNormalised (g, -g, 0.0, 1.0, -p, 0.0);
}
// shelf de 1er orden reciproco: bajo H(s) = (s + w r)/(s + w/r) (DC = G); alto H(s) = (r s + w)/(s/r + w) (arriba = G)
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
} // namespace mt

inline float magDb (const tvc::Biquad& q, double f, double fs)
{
    const std::complex<double> z = std::polar (1.0, -2.0 * juce::MathConstants<double>::pi * f / fs);
    const auto h = ((double) q.b0 + (double) q.b1 * z + (double) q.b2 * z * z) / (1.0 + (double) q.a1 * z + (double) q.a2 * z * z);
    return (float) (20.0 * std::log10 (std::max (1.0e-12, std::abs (h))));
}

//==============================================================================
// Constantes medidas
namespace k
{
    constexpr double couplingF = 18.32, couplingQ = 0.6623;          // acople de entrada
    constexpr float h2Coef = 0.00255f;                               // 2o armonico: -57.9 dB a 0 dBFS
    constexpr float clipC = 1.5793f, clipN = 60.0f, clipBias = 0.0841f, clipCMic = 1.58f, clipNMic = 30.0f, clipBiasMic = 0.0025f;
    constexpr float micOffset = -11.04f;                             // MIC +20 da +8.96 dB de ganancia (medido)
    constexpr double hpBlackRatio = 1.109, hpBrownRatio = 0.847, hpBlackQ = 0.8755, hpBrownQ = 0.7588, lpRatio = 1.1895, lpQ = 0.715;
}

//==============================================================================
// Preamp: ganancia de linea o de microfono, 2o armonico y recorte (frecuencia-independiente, como en la medicion)
struct Preamp
{
    std::array<tvc::Biquad, 2> coupling, dc, xfLow, xfSplit;
    float fir1[2] { 0, 0 };
    float b0 = 0.99325f, b1 = 0.00675f;
    float tolC[2] { 1, 1 };
    double sr = 44100;
    void prepare (double r)
    {
        sr = r;
        for (int c = 0; c < 2; ++c)
        {
            mt::highPass2 (coupling[(size_t) c], sr, k::couplingF, k::couplingQ); coupling[(size_t) c].reset();
            mt::highPass1 (dc[(size_t) c], sr, 3.0); dc[(size_t) c].reset();
            mt::shelf1 (xfLow[(size_t) c], sr, 80.0, -0.2, false); xfLow[(size_t) c].reset();
            xfSplit[(size_t) c].setLowPass1 (sr, 200.0); xfSplit[(size_t) c].reset();
            fir1[c] = 0;
        }
        // caida minima arriba: -0.11 dB a 20 kHz (filtro de 2 coeficientes que suman 1)
        const double fm = std::min (20000.0, 0.45 * sr), w = 2.0 * juce::MathConstants<double>::pi * fm / sr;
        const double target = std::pow (10.0, -0.11 * (fm / 20000.0) * (fm / 20000.0) / 10.0);
        const double prod = (1.0 - target) / (2.0 * (1.0 - std::cos (w)));
        const double bb1 = 0.5 * (1.0 - std::sqrt (std::max (0.0, 1.0 - 4.0 * prod)));
        b1 = (float) bb1; b0 = (float) (1.0 - bb1);
    }
    static float softClip (float v, float c, float n)
    {
        const float r = std::abs (v) / c;
        if (r < 0.55f) return v;
        if (r <= 1.0f) return v / std::pow (1.0f + std::pow (r, n), 1.0f / n);
        return std::copysign (c / std::pow (1.0f + std::pow (1.0f / r, n), 1.0f / n), v);     // sin desbordes con r grande
    }
    // gainDb: ganancia del preamp; la salida queda con esa ganancia (como en la referencia, el nivel lo corrige el OUTPUT)
    float process (int c, float x, float gainDb, bool mic, bool xfmr)
    {
        x = coupling[(size_t) c].process (x);
        const float y0 = b0 * x + b1 * fir1[c]; fir1[c] = x; x = y0;
        const float u = x * dB2g (gainDb);
        float v = u + k::h2Coef * u * u;
        const float cc = (mic ? k::clipCMic : k::clipC) * tolC[c], nn = mic ? k::clipNMic : k::clipN, bb = mic ? k::clipBiasMic : k::clipBias;
        float y = softClip (v + bb * cc / k::clipC, cc, nn) - softClip (bb * cc / k::clipC, cc, nn);
        if (mic && xfmr)
        {
            const float lo = xfSplit[(size_t) c].process (y);
            y += 5.2e-5f * lo * lo * lo;                 // el nucleo del transformador: un poco de 3o en los graves
            y = xfLow[(size_t) c].process (y);
        }
        return dc[(size_t) c].process (y);
    }
};

//==============================================================================
struct Filters
{
    std::array<tvc::Biquad, 2> hp2, hp1, lp;
    float lastH = -1, lastL = -1, tolF[2] { 1, 1 }, offset = 1.0f; int lastT = -1;
    double sr = 44100;
    void prepare (double r) { sr = r; lastH = lastL = -1; lastT = -1; for (auto* a : { &hp2, &hp1, &lp }) for (auto& b : *a) b.reset(); }
    static bool hpOn (const Params& p) { return p.hpf > 17.0f; }
    static bool lpOn (const Params& p) { return p.lpf < 21500.0f; }
    void update (const Params& p)
    {
        if (p.hpf != lastH || p.eqType != lastT)
            for (int c = 0; c < 2; ++c)
            {
                if (p.eqType == EqBlack)
                {
                    const double f = p.hpf * k::hpBlackRatio * tolF[c];
                    mt::highPass1 (hp1[(size_t) c], sr, f); mt::highPass2 (hp2[(size_t) c], sr, f, k::hpBlackQ);
                }
                else { mt::highPass2 (hp2[(size_t) c], sr, p.hpf * k::hpBrownRatio * tolF[c], k::hpBrownQ); hp1[(size_t) c].setIdentity(); }
            }
        if (p.lpf != lastL)
            for (int c = 0; c < 2; ++c) mt::lowPass2 (lp[(size_t) c], sr, p.lpf * k::lpRatio * tolF[c], k::lpQ);
        // el pasa altos negro sube la banda de paso (+0.71 dB con la perilla en 49 Hz, +0.19 dB en 350 Hz); el marron la baja 0.18 dB
        if (p.eqType == EqBlack)
        {
            const float t = juce::jlimit (0.0f, 1.0f, std::log (std::max (17.0f, p.hpf) / 48.9f) / std::log (350.0f / 48.9f));
            offset = dB2g (0.71f + (0.19f - 0.71f) * (p.hpf < 48.9f ? 0.0f : t));
        }
        else offset = dB2g (-0.18f);
        lastH = p.hpf; lastL = p.lpf; lastT = p.eqType;
    }
    float process (int c, float x, const Params& p)
    {
        if (hpOn (p)) x = hp1[(size_t) c].process (hp2[(size_t) c].process (x)) * offset;
        if (lpOn (p)) x = lp[(size_t) c].process (x);
        return x;
    }
};

//==============================================================================
// EQ de 4 bandas (cada banda puede usar 2 biquads)
struct Eq
{
    std::array<std::array<tvc::Biquad, 6>, 2> b;
    std::array<bool, 6> on {};
    std::array<float, 14> last {};
    float tolF[2] { 1, 1 }, tolG[2] { 0, 0 };
    double sr = 44100;
    void prepare (double r) { sr = r; last.fill (-999.0f); for (auto& c : b) for (auto& x : c) x.reset(); }
    // ganancia real de las campanas medias: knob +5 -> 3.67 dB, +15 -> 15.6 dB (negro); el marron es casi 1:1
    static float midGain (float g, int type, float qk)
    {
        if (type == EqBrown) return g * 1.055f;
        const float a = std::abs (g);
        return std::copysign (15.6f * std::pow (a / 15.0f, 1.3245f), g) * std::pow (qk, 0.1466f);
    }
    // Q del analogico: el negro se ensancha al subir la ganancia; el marron no cambia
    static float midQ (float gEff, int type, float qk, bool high)
    {
        if (type == EqBrown) return qk * (high ? 0.439f : 0.47f);
        const float q = qk * 0.682f * std::exp (-0.02858f * (std::abs (gEff) - 3.67f));
        return high ? q * (0.456f / 0.483f) : q;
    }
    void design (int c, const Params& p)
    {
        auto& v = b[(size_t) c];
        const float tf = tolF[c], tg = tolG[c];
        const float maxG = p.eqType == EqBlack ? 18.0f : 15.0f;
        auto G = [&] (float g) { return std::abs (g) < 0.02f ? 0.0f : juce::jlimit (-maxG, maxG, g) + tg; };
        for (auto& x : v) x.setIdentity();
        on.fill (false);
        // LF
        if (const float g = G (p.lfG); g != 0.0f)
        {
            const double F = p.lfF * tf;
            if (p.lfBell) { mt::peak (v[0], sr, F * 0.995, 0.872, g * 20.03f / 15.0f); on[0] = true; }
            else
            {
                const float ge = g * 16.0f / 15.0f;
                mt::shelf1 (v[0], sr, 2.165 * F * std::sqrt (std::pow (10.0, std::abs (ge) / 20.0)), ge, false); on[0] = true;
                if (p.eqType == EqBlack) { mt::peak (v[1], sr, 4.369 * F, 0.303, -2.88 * ge / 16.0); on[1] = true; }
            }
        }
        // LMF y HMF
        if (const float g = G (p.lmfG); g != 0.0f)
        {
            const float qk = juce::jlimit (0.3f, 4.0f, p.lmfQ), ge = midGain (g, p.eqType, qk);
            mt::peak (v[2], sr, p.lmfF * tf, midQ (ge, p.eqType, qk, false), ge); on[2] = true;
        }
        if (const float g = G (p.hmfG); g != 0.0f)
        {
            const float qk = juce::jlimit (0.3f, 4.0f, p.hmfQ), ge = midGain (g, p.eqType, qk);
            mt::peak (v[3], sr, p.hmfF * 0.909 * tf, midQ (ge, p.eqType, qk, true), ge); on[3] = true;
        }
        // HF
        if (const float g = G (p.hfG); g != 0.0f)
        {
            const double F = p.hfF * tf;
            if (p.hfBell) { mt::peak (v[4], sr, F * 0.83, 0.322, g * 18.24f / 15.0f); on[4] = true; }
            else if (p.eqType == EqBlack) { mt::highShelf2 (v[4], sr, 0.2399 * F, 0.49, g * 14.48f / 15.0f); on[4] = true; }
            else
            {
                mt::highShelf2 (v[4], sr, 0.2545 * F, 0.591, g * 1.37f / 15.0f);
                mt::peak (v[5], sr, 0.692 * F, 0.235, g * 15.1f / 15.0f); on[4] = on[5] = true;
            }
        }
    }
    bool update (const Params& p)
    {
        const std::array<float, 14> cur { p.lfG, p.lfF, (float) p.lfBell, p.lmfG, p.lmfF, p.lmfQ, p.hmfG, p.hmfF, p.hmfQ, p.hfG, p.hfF, (float) p.hfBell,
                                          (float) p.eqType, tolF[0] + tolG[0] };
        if (cur == last) return false;
        last = cur;
        design (0, p); design (1, p);
        return true;
    }
    float process (int c, float x)
    {
        auto& v = b[(size_t) c];
        for (size_t i = 0; i < 6; ++i) if (on[i]) x = v[i].process (x);
        return x;
    }
    // curva total (para la pantalla y las pruebas)
    float magnitudeDb (double f) const
    {
        float m = 0;
        for (size_t i = 0; i < 6; ++i) if (on[i]) m += magDb (b[0][i], f, sr);
        return m;
    }
};

//==============================================================================
// Compresor medido: detector de pico (1.5 ms) -> rodilla suave -> suavizado de la reduccion en dB
struct Compressor
{
    float pk = 0, s1 = 0, s2 = 0, gr = 0;
    float cd = 0, ca = 0, c1 = 0, c2 = 0, w = 1, thrM = 0, slM = 0, knee = 20, mk = 0;
    float lastR = -1, lastT = -999, lastRel = -1; int lastFast = -1;
    double sr = 44100;
    void prepare (double r) { sr = r; pk = s1 = s2 = gr = 0; lastR = -1; lastFast = -1; }
    void configure (const Params& p)
    {
        if (p.ratio == lastR && p.thr == lastT && p.rel == lastRel && (int) p.fast == lastFast) return;
        lastR = p.ratio; lastT = p.thr; lastRel = p.rel; lastFast = (int) p.fast;
        const float slk = p.ratio >= 99.0f ? 1.0f : juce::jlimit (0.0f, 1.0f, 1.0f - 1.0f / std::max (1.0f, p.ratio));
        slM = interp (slk, { { 0.0f, 0.0f }, { 0.5f, 0.363f }, { 0.75f, 0.667f }, { 1.0f, 0.929f } });
        knee = interp (slk, { { 0.0f, 26.0f }, { 0.5f, 26.1f }, { 0.75f, 23.6f }, { 1.0f, 16.1f } });
        const float d = slk - 0.75f;
        thrM = 1.09f * p.thr - 11.2f - 13.8f * d - 7.2f * d * d;
        const float bSl = 0.345f * slM / 0.667f;
        const float mRef = interp (slk, { { 0.0f, 0.0f }, { 0.5f, 1.89f }, { 0.75f, 3.18f }, { 1.0f, 7.31f } });
        mk = std::max (0.0f, mRef + bSl * (-10.0f - p.thr));
        const float R = juce::jlimit (0.1f, 4.0f, p.rel);
        const float t1 = 0.011f * std::pow (R / 0.1f, 0.662f) * (p.fast ? 1.0f : 2.0f);
        const float t2 = 0.874f * std::pow (R / 1.2f, 0.9f);
        w = 1.0f - 0.49f * juce::jlimit (0.0f, 1.3f, std::log (R / 0.1f) / std::log (12.0f));
        // ataque automatico: detector mas corto y la curva un poco mas arriba (medido aparte)
        if (! p.fast) { thrM += 0.78f; slM = std::min (0.98f, slM * 1.029f); }
        cd = coefT (sr, p.fast ? 0.0015 : 0.0006); ca = coefT (sr, p.fast ? 0.0014 : 0.050); c1 = coefT (sr, t1); c2 = coefT (sr, t2);
    }
    float gc (float L) const
    {
        const float o = L - thrM, W = std::max (knee, 1.0e-3f);
        if (2.0f * o < -W) return 0.0f;
        if (2.0f * o > W) return slM * o;
        return slM * (o + W * 0.5f) * (o + W * 0.5f) / (2.0f * W);
    }
    // devuelve la ganancia lineal (con el make-up); a = pico de la entrada del detector (L y R enlazados)
    float step (float a)
    {
        pk = a > pk ? a : pk * cd;
        const float t = slM > 0.0f ? gc (g2dB (pk + 1.0e-9f)) : 0.0f;
        s1 = t > s1 ? t + (s1 - t) * ca : t + (s1 - t) * c1;
        s2 = t > s2 ? t + (s2 - t) * ca : t + (s2 - t) * c2;
        gr = w * s1 + (1.0f - w) * s2;
        return dB2g (mk - gr);
    }
};

//==============================================================================
// Expansor / gate medidos
struct Gate
{
    float pk = 0, gDb = 0, gLin = 1; bool open = true; int hold = 0;
    double sr = 44100;
    void prepare (double r) { sr = r; pk = 0; gDb = 0; gLin = 1; open = true; hold = 0; }
    float step (float a, const Params& p)
    {
        if (p.gRange < 0.05f) { gDb = 0; gLin = 1; open = true; return 1.0f; }
        const float floorDb = -1.35f * p.gRange;
        const float R = juce::jlimit (0.1f, 4.0f, p.gRel);
        if (p.gMode == GExpand)
        {
            pk = a > pk ? a : pk * coefT (sr, 0.005);
            const float L = g2dB (pk + 1.0e-9f), T = p.gThr - 21.0f;
            const float target = L < T ? std::max (floorDb, -1.112f * (T - L)) : 0.0f;
            const float c = target < gDb ? coefT (sr, 0.065 * R) : coefT (sr, p.gFast ? 0.0001 : 0.0005);
            gDb = target + (gDb - target) * c;
            gLin = dB2g (gDb);
            return gLin;
        }
        pk = a > pk ? a : pk * coefT (sr, 0.040);
        const float L = g2dB (pk + 1.0e-9f), To = p.gThr - 18.0f, Tc = To - (p.gMode == GGate2 ? 10.0f : 1.5f);
        if (L >= To) { open = true; hold = (int) (p.gHold * sr); }
        else if (L < Tc) { if (hold > 0) --hold; else open = false; }
        const float target = open ? 1.0f : dB2g (floorDb);
        const float c = target > gLin ? coefT (sr, p.gFast ? 0.00015 : 0.0006) : coefT (sr, 0.3 * R);
        gLin = target + (gLin - target) * c;
        gDb = g2dB (gLin);
        return gLin;
    }
};

//==============================================================================
struct Strip
{
    Preamp pre; Filters filt, filtSc; Eq eq, eqSc; Compressor comp; Gate gate;
    float inSm = 1, outSm = 1, faderSm = 1, gainSm = 0;
    double sr = 44100;
    std::atomic<float> compGr { 0 }, gateGr { 0 };
    uint32_t noiseSeed = 0x2545F491u;
    bool tolApplied = false; int lastType = -1;
    void prepare (double r)
    {
        sr = r;
        pre.prepare (sr); filt.prepare (sr); filtSc.prepare (sr); eq.prepare (sr); eqSc.prepare (sr); comp.prepare (sr); gate.prepare (sr);
        tolApplied = false; gainSm = 0; lastType = -1;
    }
    void setTolerance (bool on)
    {
        if (on == tolApplied) return;
        tolApplied = on;
        const float f[2] { on ? 1.012f : 1.0f, on ? 0.991f : 1.0f }, g[2] { on ? 0.12f : 0.0f, on ? -0.09f : 0.0f }, cl[2] { on ? 1.02f : 1.0f, on ? 0.98f : 1.0f };
        for (int c = 0; c < 2; ++c)
        {
            filt.tolF[c] = filtSc.tolF[c] = eq.tolF[c] = eqSc.tolF[c] = f[c];
            eq.tolG[c] = eqSc.tolG[c] = g[c];
            pre.tolC[c] = cl[c];
        }
        filt.lastH = filt.lastL = filtSc.lastH = filtSc.lastL = -1;
        eq.last.fill (-999.0f); eqSc.last.fill (-999.0f);
    }
    inline float noiseSample()
    {
        noiseSeed ^= noiseSeed << 13; noiseSeed ^= noiseSeed >> 17; noiseSeed ^= noiseSeed << 5;
        return (float) (int32_t) noiseSeed * (1.0f / 2147483648.0f);
    }
    static float preGainDb (const Params& p) { return (p.mic ? p.micGain + k::micOffset : p.lineGain) - (p.pad ? 20.0f : 0.0f); }
    void process (float* L, float* R, int n, const float* scL, const float* scR, const Params& p)
    {
        setTolerance (p.tol);
        filt.update (p); filtSc.update (p); eq.update (p); eqSc.update (p);
        comp.configure (p);
        const float inT = p.phase ? -1.0f : 1.0f;
        const float gainT = preGainDb (p);
        const float faderG = p.fader <= -59.9f ? 0.0f : dB2g (p.fader);
        const float outT = dB2g (p.outTrim) * (p.cut ? 0.0f : 1.0f);
        const float noiseAmp = p.noise ? dB2g (-94.0f) / dBuRef * 1.7f : 0.0f;
        const bool compOn = p.dynIn && p.ratio > 1.001f;
        float cmax = 0, gmin = 1;
        for (int i = 0; i < n; ++i)
        {
            inSm += (inT - inSm) * 0.002f;
            gainSm += (gainT - gainSm) * 0.002f;
            float x[2] { L[i] * inSm, R[i] * inSm };
            if (p.noise) for (int c = 0; c < 2; ++c) x[c] += noiseAmp * noiseSample();
            if (p.preIn) for (int c = 0; c < 2; ++c) x[c] = pre.process (c, x[c], gainSm, p.mic, p.xfmr);
            else { const float g = dB2g (gainSm); x[0] *= g; x[1] *= g; }
            bool listened = false;
            auto eqStage = [&] (float* v)
            {
                for (int c = 0; c < 2; ++c) if (p.filtIn && ! p.filtSc) v[c] = filt.process (c, v[c], p);
                if (p.eqIn && ! p.eqSc) for (int c = 0; c < 2; ++c) v[c] = eq.process (c, v[c]);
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
                const float a = std::max (std::abs (s[0]), std::abs (s[1]));
                const float gc = compOn ? comp.step (a) : 1.0f;
                const float gg = gate.step (a, p);
                if (compOn) cmax = std::max (cmax, comp.gr);
                gmin = std::min (gmin, gg);
                if (p.listen) { listened = true; v[0] = s[0]; v[1] = s[1]; return; }
                const float gcm = p.mix * gc + (1.0f - p.mix);
                for (int c = 0; c < 2; ++c) v[c] *= gcm * gg;
            };
            if (p.dynPre) { dynStage (x); eqStage (x); }
            else { eqStage (x); dynStage (x); }
            faderSm += (faderG - faderSm) * 0.002f;
            outSm += (outT - outSm) * 0.002f;
            if (listened) { L[i] = x[0]; R[i] = x[1]; continue; }
            for (int c = 0; c < 2; ++c) x[c] *= faderSm * outSm;
            if (p.width != 1.0f || p.mono)
            {
                const float m = 0.5f * (x[0] + x[1]), sd = 0.5f * (x[0] - x[1]) * (p.mono ? 0.0f : p.width);
                x[0] = m + sd; x[1] = m - sd;
            }
            if (p.pan != 0.0f) { x[0] *= std::min (1.0f, 1.0f - p.pan); x[1] *= std::min (1.0f, 1.0f + p.pan); }
            L[i] = x[0]; R[i] = x[1];
        }
        compGr.store (compOn ? cmax : 0.0f);
        gateGr.store (p.dynIn ? -g2dB (gmin) : 0.0f);
    }
};
} // namespace tce
