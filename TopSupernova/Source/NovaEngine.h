#pragma once
#include <cmath>
#include <algorithm>
#include <array>
#include <vector>

// TOP SUPERNOVA: saturador de 5 estilos (diseño y nombres propios). Orden de las etapas segun el manual
// publico de la referencia que eligio el usuario: Corte bajo (con Gravedad) y Tono ANTES de la saturacion;
// Drive (+20 dB con Big Bang) empuja la etapa de saturacion; Corte alto (6 dB/oct, o 30 dB/oct con
// Horizonte) DESPUES; Salida (o Auto) y Mezcla al final.
namespace sn
{
constexpr double kPi = 3.14159265358979323846;

namespace k
{
    constexpr double driveDbPerStep = 3.6;    // Drive 0..10 -> 0..36 dB
    constexpr double bigBangDb      = 20.0;   // "un extra de 20 dB" antes de la saturacion
    constexpr double tiltDb         = 5.0;    // Tono: +-5 dB en cada extremo (inclinacion suave)
    constexpr double tiltPivot      = 700.0;
    constexpr double gravityQ       = 1.5;    // Gravedad: joroba de ~+3.5 dB en la frecuencia de corte
    constexpr double dcHz           = 7.0;
    constexpr double refRmsDb       = -18.0;  // Auto: iguala el nivel de un programa a -18 dBFS RMS
}

enum Style { Luna = 0, Cometa, Saturno, Pulsar, Quasar, numStyles };

struct Settings
{
    double drive = 3.0;      // 0..10
    bool   bigBang = false;
    int    style = Luna;
    double lowCut = 20.0;    // Hz
    bool   gravity = false;
    double tone = 0.0;       // -1 (oscuro) .. +1 (brillante)
    double highCut = 20000.0;
    bool   horizon = false;  // 30 dB/oct
    double outDb = 0.0;
    bool   autoGain = false;
    double mix = 1.0;
};

//==============================================================================
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline double process (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() noexcept { z1 = z2 = 0; }
    void identity() noexcept { b0 = 1; b1 = b2 = a1 = a2 = 0; }
    void set (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
    { b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0; }

    void highPass (double f, double q, double sr) noexcept
    {
        const double w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void lowPass (double f, double q, double sr) noexcept
    {
        const double w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void peak (double f, double q, double db, double sr) noexcept
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    // estantes de primer orden (pendiente suave), exactos en ganancia DC / Nyquist
    void lowShelf1 (double f, double db, double sr) noexcept
    {
        const double G = std::pow (10.0, db / 20.0), t = std::tan (kPi * f / sr), sg = std::sqrt (G);
        // H(s) = (s + w*sqrt(G)) / (s + w/sqrt(G)) * ... normalizado: ganancia G en DC, 1 arriba
        const double n0 = t * sg + 1, n1 = t * sg - 1, d0 = t / sg + 1, d1 = t / sg - 1;
        set (n0, n1, 0, d0, d1, 0);
    }
    void highShelf1 (double f, double db, double sr) noexcept
    {
        const double G = std::pow (10.0, db / 20.0), t = std::tan (kPi * f / sr), sg = std::sqrt (G);
        // ganancia 1 en DC y G arriba
        const double n0 = sg * (t + sg), n1 = sg * (t - sg), d0 = t * sg + 1, d1 = t * sg - 1;
        set (n0, n1, 0, d0 * 1.0, d1, 0);
        // normalizar a ganancia 1 en DC
        const double dc = (b0 + b1) / (1 + a1);
        b0 /= dc; b1 /= dc;
    }
    void lowPass1 (double f, double sr) noexcept
    {
        const double t = std::tan (kPi * std::min (f, 0.49 * sr) / sr);
        set (t, t, 0, 1 + t, t - 1, 0);
    }
    void highPass1 (double f, double sr) noexcept
    {
        const double t = std::tan (kPi * f / sr);
        set (1, -1, 0, 1 + t, t - 1, 0);
    }
};

//==============================================================================
// Curvas de saturacion. x = 1 es el punto donde empieza a saturar.
inline double softClip (double x, double knee) noexcept { return x / std::pow (1.0 + std::pow (std::abs (x), knee), 1.0 / knee); }

struct StyleDef
{
    const char* name;
    // ecualizacion antes de saturar (lo que mas se "rompe") y despues (devuelve el balance)
    double preLowDb, preLowHz, preMidDb, preMidHz, preMidQ;
    double postLowDb, postLowHz, postMidDb, postHighDb, postHighHz;
};
// Luna: valvula de preamp de cinta, ultra suave. Cometa: canal de consola: graves gruesos y brillo aireado.
// Saturno: transistores de germanio: graves pesados y medios enfocados. Pulsar: triodo: muchos armonicos pares,
// calido y con golpe. Quasar: pentodo: armonicos impares, agresivo.
inline const StyleDef& styleDef (int s) noexcept
{
    static const StyleDef d[numStyles] {
        { "Luna",    0.0, 100.0,  0.0, 1000.0, 0.7,   0.0, 100.0,  0.0,  -0.6, 9000.0 },
        { "Cometa",  3.0, 110.0,  0.0, 1000.0, 0.7,  -2.0, 110.0,  0.0,   1.5, 12000.0 },
        { "Saturno", 1.5,  90.0,  3.0, 1000.0, 0.7,  -0.5,  90.0, -2.5,   0.0, 9000.0 },
        { "Pulsar",  0.0, 100.0,  1.0,  600.0, 0.6,   0.0, 100.0, -0.8,   0.0, 9000.0 },
        { "Quasar",  0.0, 100.0,  2.5, 2200.0, 0.8,   0.0, 100.0, -2.0,   0.0, 9000.0 },
    };
    return d[std::clamp (s, 0, (int) numStyles - 1)];
}

class Shaper
{
public:
    void prepare (double osRate) noexcept
    {
        sr = osRate;
        envA = 1.0 - std::exp (-1.0 / (0.002 * sr));
        envR = 1.0 - std::exp (-1.0 / (0.080 * sr));
        reset();
        for (int s = 0; s < numStyles; ++s)
        {
            style = s;
            const double h = 1.0e-4;
            norm[(size_t) s] = 1.0;
            const double d = (curve (h, 0.0) - curve (-h, 0.0)) / (2 * h);
            norm[(size_t) s] = d > 1e-9 ? 1.0 / d : 1.0;
            offset[(size_t) s] = curve (0.0, 0.0);
        }
        style = Luna;
    }
    void reset() noexcept { env = 0.0; }
    void setStyle (int s) noexcept { style = std::clamp (s, 0, (int) numStyles - 1); }

    inline double process (double x) noexcept
    {
        if (style == Pulsar)
        {
            // el triodo reacciona a la dinamica: con mas nivel se corre la polarizacion (mas pares) y "cede" un poco
            const double a = std::abs (x);
            env += (a > env ? envA : envR) * (a - env);
            const double e = std::min (env, 2.0);
            const double y = curve (x, 0.22 * e) * norm[(size_t) Pulsar];
            return y / (1.0 + 0.10 * e);
        }
        return (curve (x, 0.0) - offset[(size_t) style]) * norm[(size_t) style];
    }

    double curve (double x, double extraBias) const noexcept
    {
        switch (style)
        {
            case Luna:
            {   // rodilla muy suave con polarizacion (2o armonico suave, como un preamp de valvula)
                const double b = 0.20;
                return softClip (x + b, 2.0) - softClip (b, 2.0);
            }
            case Cometa:
            {
                const double b = 0.04;
                return softClip (x + b, 3.0) - softClip (b, 3.0);
            }
            case Saturno:
            {   // asimetrico: el lado positivo satura antes y mas suave; el negativo despues y mas duro
                return x >= 0.0 ? softClip (x, 2.2) : softClip (1.3 * x, 3.5) / 1.3;
            }
            case Pulsar:
            {   // triodo: el lado positivo se comprime desde temprano (conduccion de reja); el negativo
                // sigue casi lineal hasta el corte. Muchos armonicos pares.
                const double b = 0.12 + extraBias;
                auto f = [] (double u) { return u >= 0.0 ? (1.0 - std::exp (-1.4 * u)) / 1.4 : softClip (u / 1.7, 5.0) * 1.7; };
                return f (x + b) - f (b);
            }
            case Quasar: default:
            {   // pentodo: simetrico y de rodilla dura (impares), con una pizca de asimetria
                const double b = 0.02;
                return softClip (x + b, 7.0) - softClip (b, 7.0);
            }
        }
    }

private:
    double sr = 192000.0, env = 0.0, envA = 0.1, envR = 0.001;
    int style = Luna;
    std::array<double, numStyles> norm {}, offset {};
};

//==============================================================================
// Etapas a la frecuencia normal (antes y despues de la saturacion sobremuestreada), por canal
class Channel
{
public:
    void prepare (double sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept
    {
        for (auto* b : { &lowCut, &tiltLo, &tiltHi, &preLow, &preMid, &postLow, &postMid, &postHigh, &dc, &hc1, &hc2, &hc3 }) b->reset();
    }

    void configure (const Settings& s) noexcept
    {
        lowCut.highPass (std::clamp (s.lowCut, 10.0, 0.45 * sr), s.gravity ? k::gravityQ : 0.7071, sr);
        const double t = std::clamp (s.tone, -1.0, 1.0) * k::tiltDb;
        tiltLo.lowShelf1 (k::tiltPivot, -t, sr);
        tiltHi.highShelf1 (k::tiltPivot, t, sr);
        const auto& d = styleDef (s.style);
        preLow.lowShelf1 (d.preLowHz, d.preLowDb, sr);
        if (std::abs (d.preMidDb) > 1e-6) preMid.peak (d.preMidHz, d.preMidQ, d.preMidDb, sr); else preMid.identity();
        postLow.lowShelf1 (d.postLowHz, d.postLowDb, sr);
        if (std::abs (d.postMidDb) > 1e-6) postMid.peak (d.preMidHz, d.preMidQ, d.postMidDb, sr); else postMid.identity();
        postHigh.highShelf1 (d.postHighHz, d.postHighDb, sr);
        dc.highPass1 (k::dcHz, sr);
        hcOn = s.highCut < 19900.0;
        steep = s.horizon;
        if (hcOn)
        {
            const double f = std::clamp (s.highCut, 200.0, 0.45 * sr);
            if (steep)
            {   // Butterworth de 5o orden: 30 dB/oct
                hc1.lowPass (f, 1.0 / (2.0 * std::sin (kPi / 10.0)), sr);        // Q 1.618
                hc2.lowPass (f, 1.0 / (2.0 * std::sin (3.0 * kPi / 10.0)), sr);  // Q 0.618
                hc3.lowPass1 (f, sr);
            }
            else hc1.lowPass1 (f, sr);
        }
    }

    // antes de saturar: corte bajo, tono, color del estilo
    inline double pre (double x) noexcept
    {
        x = lowCut.process (x);
        x = tiltHi.process (tiltLo.process (x));
        return preMid.process (preLow.process (x));
    }
    // despues de saturar: devuelve el balance del estilo, quita DC, corte alto
    inline double post (double y) noexcept
    {
        y = postHigh.process (postMid.process (postLow.process (y)));
        y = dc.process (y);
        if (hcOn)
        {
            y = hc1.process (y);
            if (steep) y = hc3.process (hc2.process (y));
        }
        return y;
    }

private:
    double sr = 48000.0;
    Biquad lowCut, tiltLo, tiltHi, preLow, preMid, postLow, postMid, postHigh, dc, hc1, hc2, hc3;
    bool hcOn = false, steep = false;
};

// Ganancia de Drive en veces
inline double driveGain (const Settings& s) noexcept
{
    return std::pow (10.0, (std::clamp (s.drive, 0.0, 10.0) * k::driveDbPerStep + (s.bigBang ? k::bigBangDb : 0.0)) / 20.0);
}

// Auto: cuanto bajar la salida para que un programa de -18 dBFS RMS salga al mismo nivel. Se calcula con un ruido
// rosa fijo que pasa por el Drive y la curva del estilo; queda en una tabla (estilo x Big Bang x Drive en pasos de 0.1).
inline double autoGainDbExact (const Settings& s, const std::vector<double>& noise) noexcept
{
    Shaper sh; sh.prepare (48000.0); sh.setStyle (s.style);
    const double g = driveGain (s);
    double si = 0, so = 0, mean = 0;
    std::vector<double> y (noise.size());
    for (size_t i = 0; i < noise.size(); ++i) { y[i] = sh.process (noise[i] * g); mean += y[i]; }
    mean /= (double) y.size();
    for (size_t i = 0; i < noise.size(); ++i) { si += noise[i] * noise[i]; so += (y[i] - mean) * (y[i] - mean); }
    return 10.0 * std::log10 (si / std::max (so, 1e-30));
}

struct AutoTable
{
    static constexpr int steps = 101;
    std::array<std::array<std::array<float, steps>, 2>, numStyles> db {};
    AutoTable()
    {
        std::vector<double> v (3072);
        unsigned int r = 12345u;
        double b0 = 0, b1 = 0, b2 = 0, sum = 0;
        for (auto& x : v)
        {
            r = r * 1664525u + 1013904223u;
            const double w = ((double) (r >> 8) / 8388608.0) - 1.0;
            b0 = 0.99765 * b0 + w * 0.0990460; b1 = 0.96300 * b1 + w * 0.2965164; b2 = 0.57000 * b2 + w * 1.0526913;
            x = b0 + b1 + b2 + w * 0.1848; sum += x * x;
        }
        const double g = std::pow (10.0, k::refRmsDb / 20.0) / std::sqrt (sum / (double) v.size());
        for (auto& x : v) x *= g;
        Settings s;
        for (int st = 0; st < numStyles; ++st)
            for (int bb = 0; bb < 2; ++bb)
                for (int i = 0; i < steps; ++i)
                {
                    s.style = st; s.bigBang = bb == 1; s.drive = 0.1 * i;
                    db[(size_t) st][(size_t) bb][(size_t) i] = (float) autoGainDbExact (s, v);
                }
    }
    static const AutoTable& get() { static const AutoTable t; return t; }
    float lookup (const Settings& s) const noexcept
    {
        const double p = std::clamp (s.drive, 0.0, 10.0) * 10.0;
        const int i = std::min (steps - 2, (int) p);
        const double f = p - i;
        const auto& row = db[(size_t) std::clamp (s.style, 0, (int) numStyles - 1)][s.bigBang ? 1 : 0];
        return (float) (row[(size_t) i] + f * (row[(size_t) i + 1] - row[(size_t) i]));
    }
};
} // namespace sn
