#pragma once
#include <cmath>
#include <algorithm>

// TOP EXPANSION: realzador de volumen (AnalogHM / Dj Pava Hm Music).
// Una curva sin memoria sube el nivel de la parte media de la senal y redondea los picos, asi suena mas fuerte
// sin que el pico pase de 0 dBFS. Expansion mezcla la senal original con la curva; Curva cambia su forma;
// Techo 0 dB recorta la entrada en 0 dBFS antes de la curva (apagado deja hasta +6 dB de margen);
// Tres bandas procesa graves, medios y agudos por separado.
// Primera version: forma propia. Se calibra con las mediciones de la referencia que eligio el usuario.
namespace tx
{
struct Settings
{
    double inDb = 0.0, effect = 1.0, curve = 0.0, outDb = 0.0;   // effect 0..1, curve -1..+1
    bool clip = true, bands = false;
};

// forma de la curva para u = |x| entre 0 y 1 (sale entre 0 y 1, con g(1) = 1)
//  curva 0  : 1.5u - 0.5u^3            (sube 3.5 dB la senal baja y llega plana al pico)
//  curva +1 : 2u - u^2                 (mas cuerpo: +6 dB en senal baja)
//  curva -1 : 1.25u - 0.25u^5          (mas transparente: +1.9 dB y el redondeo solo arriba)
inline double shape01 (double u, double c) noexcept
{
    const double a = u * (1.5 - 0.5 * u * u);
    if (c >= 0.0) { const double b = u * (2.0 - u); return a + c * (b - a); }
    const double u2 = u * u, f = u * (1.25 - 0.25 * u2 * u2);
    return a - c * (f - a);
}

// curva completa con signo; sin techo la entrada puede llegar a +6 dB (2.0) antes de recortarse
inline double shape (double x, const Settings& s) noexcept
{
    const double lim = s.clip ? 1.0 : 2.0;
    const double xc = std::clamp (x, -lim, lim);
    const double u = std::abs (xc) / lim;
    const double y = lim * shape01 (u, s.curve) * (xc < 0.0 ? -1.0 : 1.0);
    return xc + s.effect * (y - xc);
}

// filtro de 2o orden (Butterworth) para el cruce de bandas
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void lowPass (double sr, double f) { set (sr, f, true); }
    void highPass (double sr, double f) { set (sr, f, false); }
    void set (double sr, double f, bool low)
    {
        const double w = 2.0 * 3.14159265358979323846 * f / sr, cs = std::cos (w), al = std::sin (w) / (2.0 * 0.70710678118654752);
        const double a0 = 1.0 + al;
        if (low) { b0 = (1.0 - cs) * 0.5 / a0; b1 = (1.0 - cs) / a0; b2 = b0; }
        else     { b0 = (1.0 + cs) * 0.5 / a0; b1 = -(1.0 + cs) / a0; b2 = b0; }
        a1 = -2.0 * cs / a0; a2 = (1.0 - al) / a0;
    }
    void reset() { z1 = z2 = 0; }
    double process (double x) noexcept { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

// cruce Linkwitz-Riley de 4o orden (dos Butterworth en serie): las bandas suman plano
struct LR4
{
    Biquad lp[2], hp[2];
    void prepare (double sr, double f) { for (auto& b : lp) { b.lowPass (sr, f); b.reset(); } for (auto& b : hp) { b.highPass (sr, f); b.reset(); } }
    void split (double x, double& lo, double& hi) noexcept { lo = lp[1].process (lp[0].process (x)); hi = hp[1].process (hp[0].process (x)); }
};

// tres bandas con la fase alineada: los graves pasan tambien por el cruce alto (pasa-todo) para sumar plano
struct ThreeBands
{
    static constexpr double lowHz = 240.0, highHz = 2400.0;
    LR4 x1, x2, allpass;
    void prepare (double sr) { x1.prepare (sr, lowHz); x2.prepare (sr, highHz); allpass.prepare (sr, highHz); }
    void split (double x, double& lo, double& mid, double& hi) noexcept
    {
        double rest;
        x1.split (x, lo, rest);
        x2.split (rest, mid, hi);
        double a, b; allpass.split (lo, a, b); lo = a + b;
    }
};

// un canal: curva directa o por bandas (corre a la frecuencia sobremuestreada)
struct Channel
{
    ThreeBands bands;
    void prepare (double osr) { bands.prepare (osr); }
    double process (double x, const Settings& s) noexcept
    {
        if (! s.bands) return shape (x, s);
        double lo, mid, hi;
        bands.split (x, lo, mid, hi);
        return shape (lo, s) + shape (mid, s) + shape (hi, s);
    }
};
} // namespace tx
