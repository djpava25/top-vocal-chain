#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include "MeterDsp.h"   // sonoridad ITU-R BS.1770-4 / EBU R128 y true peak (del Top Meter, verificado con EBU Tech 3341/3342)

// ============================================================================================================
// TOP MIX CHECK (AnalogHM): todo lo que hay que mirar para saber si una mezcla esta bien.
//  - Sonoridad: Short-Term, Integrated, Momentary, LRA, PSR, PLR, maximos, historia (del motor del Top Meter)
//  - Picos: pico de muestra, true peak (4x), clips (cada vez que se toca 0 dBFS)
//  - Estereo: correlacion, balance, anchura, y anchura + correlacion por banda
//  - Balance tonal: 4 bandas (graves 20-120, medios 120-2k, medios altos 2-7.5k, brillo 7.5-20k) medidas como nivel
//    relativo al total y comparadas con un perfil de referencia (por genero o capturado de una cancion)
//  - Avisos con la hora de la cancion donde pasaron
// El audio pasa sin ningun cambio: es solo medicion.
// ============================================================================================================
namespace tmc
{
constexpr int numBands = 4;
inline const double* bandEdges() { static const double e[] { 20, 120, 2000, 7500, 20000 }; return e; }

// ------------------------------------------------------------------------------------------------------------
// perfiles de referencia: modelo de espectro (potencia por octava) que se integra en cada banda.
//  pendiente desde 150 Hz hacia arriba (dB por octava), refuerzo de graves (dB) y su centro, caida abajo y arriba,
//  y un poco de presencia en 2.5 kHz. Los valores salen de promedios tipicos de mezclas comerciales de cada estilo.
struct Model { float slope, bassBoost, bassF, lowCut, airCut, mid; };
struct Profile { const char* es; const char* en; Model m; std::array<float, numBands> tol; };
inline const std::vector<Profile>& profiles()
{
    static const std::vector<Profile> p {
        { "Urbano / reggaetón", "Urban / reggaeton", { 4.0f, 4.0f, 55.0f, 35.0f, 16000.0f, 0.0f }, { 3.0f, 2.5f, 3.0f, 4.0f } },
        { "Trap / hip-hop", "Trap / hip-hop", { 4.2f, 6.0f, 45.0f, 28.0f, 16000.0f, 0.0f }, { 3.0f, 2.5f, 3.0f, 4.0f } },
        { "Pop", "Pop", { 3.6f, 1.5f, 60.0f, 35.0f, 16000.0f, 0.0f }, { 3.0f, 2.5f, 3.0f, 4.0f } },
        { "Rock", "Rock", { 3.2f, 0.0f, 60.0f, 35.0f, 16000.0f, 1.5f }, { 3.0f, 2.5f, 3.0f, 4.0f } },
        { "Electrónica / club", "Electronic / club", { 3.8f, 4.0f, 55.0f, 35.0f, 16000.0f, 0.0f }, { 3.0f, 2.5f, 3.0f, 4.0f } },
        { "Acústico / balada", "Acoustic / ballad", { 3.4f, -2.0f, 60.0f, 50.0f, 16000.0f, 0.0f }, { 3.0f, 2.5f, 3.0f, 4.0f } },
        { "Voz / podcast", "Voice / podcast", { 2.5f, -6.0f, 60.0f, 80.0f, 16000.0f, 2.0f }, { 4.0f, 2.5f, 3.0f, 4.0f } } };
    return p;
}
constexpr int numProfiles = 7;           // + 1 = "mi referencia" (capturada)
// nivel del modelo (potencia por octava, dB) en la frecuencia f
inline double modelDb (const Model& m, double f)
{
    const double o = std::log2 (f / 1000.0);
    double l = -m.slope * std::max (o, std::log2 (150.0 / 1000.0));
    l += m.bassBoost * std::exp (-0.5 * std::pow (std::log2 (f / m.bassF) / 0.9, 2.0));
    l += m.mid * std::exp (-0.5 * std::pow (std::log2 (f / 2500.0), 2.0));
    l -= 12.0 * std::max (0.0, std::log2 (m.lowCut / f));
    l -= 12.0 * std::max (0.0, std::log2 (f / m.airCut));
    return l;
}
// nivel de cada banda contra el resto de la mezcla (dB) segun el modelo. Se compara contra "el resto" (y no contra el
// total) para que la banda mas fuerte tambien pueda marcar de mas: subir 3 dB una banda la mueve ~3 dB.
inline std::array<float, numBands> modelBands (const Model& m)
{
    std::array<double, numBands> P {};
    const int N = 4000;
    const double l0 = std::log2 (20.0), l1 = std::log2 (20000.0);
    for (int i = 0; i < N; ++i)
    {
        const double f = std::pow (2.0, l0 + (l1 - l0) * (i + 0.5) / N), dOct = (l1 - l0) / N;
        const double p = std::pow (10.0, modelDb (m, f) / 10.0) * dOct;          // potencia por octava x ancho en octavas
        for (int b = 0; b < numBands; ++b) if (f >= bandEdges()[b] && f < bandEdges()[b + 1]) P[(size_t) b] += p;
    }
    double t = 0; for (double v : P) t += v;
    std::array<float, numBands> r {};
    for (int b = 0; b < numBands; ++b) r[(size_t) b] = (float) (10.0 * std::log10 (P[(size_t) b] / (t - P[(size_t) b])));
    return r;
}

// ------------------------------------------------------------------------------------------------------------
// division en 4 bandas (120 Hz, 2 kHz, 7.5 kHz) con Butterworth de 4to orden: |LP|^2 + |HP|^2 = 1, asi la potencia de
// las bandas suma exactamente la del total (con Linkwitz-Riley se perderia energia en los cruces). Ademas se quita lo de
// abajo de 20 Hz y lo de arriba de 20 kHz, como dicen los rangos.
struct Bq
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set (double fs, double f, bool hp, double q = 0.70710678118)
    {
        const double w = 2.0 * 3.141592653589793 * std::min (f, 0.45 * fs) / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        const double a0 = 1.0 + al;
        if (hp) { b0 = (1 + c) * 0.5 / a0; b1 = -(1 + c) / a0; b2 = b0; }
        else { b0 = (1 - c) * 0.5 / a0; b1 = (1 - c) / a0; b2 = b0; }
        a1 = -2.0 * c / a0; a2 = (1.0 - al) / a0;
    }
    inline double process (double x) noexcept { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
};
struct Split
{
    Bq l1, l2, h1, h2;
    void set (double fs, double f) { l1.set (fs, f, false, 0.54119610); l2.set (fs, f, false, 1.30656296); h1.set (fs, f, true, 0.54119610); h2.set (fs, f, true, 1.30656296); }
    void reset() { l1.reset(); l2.reset(); h1.reset(); h2.reset(); }
    inline void process (double x, double& lo, double& hi) noexcept { lo = l2.process (l1.process (x)); hi = h2.process (h1.process (x)); }
};

class Bands
{
public:
    void prepare (double rate)
    {
        fs = rate;
        for (auto& c : sp) { c[0].set (fs, bandEdges()[1]); c[1].set (fs, bandEdges()[2]); c[2].set (fs, bandEdges()[3]); }
        for (auto& c : edge) { c[0].set (fs, 20.0, true, 0.54119610); c[1].set (fs, 20.0, true, 1.30656296); c[2].set (fs, 20000.0, false, 0.54119610); c[3].set (fs, 20000.0, false, 1.30656296); }
        lpTop = fs > 44000.0;
        aS = 1.0 - std::exp (-1.0 / (1.5 * fs));        // promedio "corto" (~3 s de memoria, como LUFS S)
        reset();
    }
    void reset()
    {
        for (auto& c : sp) for (auto& s : c) s.reset();
        for (auto& c : edge) for (auto& q : c) q.reset();
        for (auto& b : st) b = {};
        for (auto& b : lt) b = {};
        for (auto& b : cap) b = {};
        ltN = 0; capN = 0;
    }
    // analiza un bloque; 'measure' = sumar a los promedios largos; 'capture' = sumar a la captura de referencia
    void process (const float* L, const float* R, int n, bool measure, bool capture)
    {
        for (int i = 0; i < n; ++i)
        {
            double x[2] { L[i], R != nullptr ? R[i] : L[i] };
            double band[2][numBands];
            for (int c = 0; c < 2; ++c)
            {
                double lo, hi, lo2, hi2, lo3, hi3;
                auto& e = edge[(size_t) c];
                double v = e[1].process (e[0].process (x[c]));
                if (lpTop) v = e[3].process (e[2].process (v));
                sp[(size_t) c][0].process (v, lo, hi);
                sp[(size_t) c][1].process (hi, lo2, hi2);
                sp[(size_t) c][2].process (hi2, lo3, hi3);
                band[c][0] = lo; band[c][1] = lo2; band[c][2] = lo3; band[c][3] = hi3;
            }
            for (int b = 0; b < numBands; ++b)
            {
                const double l = band[0][b], r = band[1][b];
                Acc s { l * l, r * r, l * r };
                auto& a = st[(size_t) b];
                a.ll += (s.ll - a.ll) * aS; a.rr += (s.rr - a.rr) * aS; a.lr += (s.lr - a.lr) * aS;
                if (measure) { auto& t = lt[(size_t) b]; t.ll += s.ll; t.rr += s.rr; t.lr += s.lr; }
                if (capture) { auto& t = cap[(size_t) b]; t.ll += s.ll; t.rr += s.rr; t.lr += s.lr; }
            }
            if (measure) ++ltN;
            if (capture) ++capN;
        }
    }
    struct Acc { double ll = 0, rr = 0, lr = 0; };
    // nivel de cada banda contra el resto (dB)
    static std::array<float, numBands> relative (const std::array<Acc, numBands>& a)
    {
        double t = 0; for (auto& b : a) t += b.ll + b.rr;
        std::array<float, numBands> r {};
        for (int b = 0; b < numBands; ++b)
        {
            const double p = a[(size_t) b].ll + a[(size_t) b].rr, rest = t - p;
            r[(size_t) b] = t > 1e-20 ? (float) juce_clampDb (10.0 * std::log10 ((p + 1e-24) / (rest + 1e-24))) : -100.0f;
        }
        return r;
    }
    static double juce_clampDb (double d) { return std::clamp (d, -100.0, 100.0); }
    // anchura (lado/medio, % de amplitud: mono = 0, sin relacion = 100) y correlacion de una banda
    static float width (const Acc& a) { const double m = a.ll + a.rr + 2 * a.lr, s = a.ll + a.rr - 2 * a.lr; return m > 1e-20 ? (float) (100.0 * std::sqrt (std::max (0.0, s) / m)) : (s > 1e-20 ? 400.0f : 0.0f); }
    static float corr (const Acc& a) { const double d = std::sqrt (a.ll * a.rr); return d > 1e-20 ? (float) std::clamp (a.lr / d, -1.0, 1.0) : 0.0f; }
    static double power (const Acc& a) { return a.ll + a.rr; }
    const std::array<Acc, numBands>& shortTerm() const { return st; }
    const std::array<Acc, numBands>& longTerm() const { return lt; }
    const std::array<Acc, numBands>& captured() const { return cap; }
    long long measuredSamples() const { return ltN; }
    long long capturedSamples() const { return capN; }
    void clearCapture() { for (auto& b : cap) b = {}; capN = 0; }
private:
    double fs = 48000, aS = 1e-5;
    std::array<std::array<Split, 3>, 2> sp;
    std::array<std::array<Bq, 4>, 2> edge;
    bool lpTop = true;
    std::array<Acc, numBands> st {}, lt {}, cap {};
    long long ltN = 0, capN = 0;
};

// ------------------------------------------------------------------------------------------------------------
// avisos (con la hora de la cancion)
enum EventType { evTruePeak = 0, evClip, evLoudHigh, evLoudLow, evPhase, evBassWide, evBalance, evBandHigh, evBandLow, evPsrLow, numEventTypes };
struct Event { int type = 0, band = 0; float time = 0, value = 0; };
class EventLog
{
public:
    static constexpr int size = 512;
    void push (int type, float t, float v, int band = 0)
    {
        const int w = wr.load (std::memory_order_relaxed);
        ev[(size_t) (w % size)] = { type, band, t, v };
        wr.store (w + 1, std::memory_order_release);
    }
    int written() const { return wr.load (std::memory_order_acquire); }
    Event at (int i) const { return ev[(size_t) (i % size)]; }
    void clear() { wr.store (0); }
private:
    std::array<Event, size> ev {};
    std::atomic<int> wr { 0 };
};
} // namespace tmc
