#pragma once
#include <cmath>
#include <algorithm>
#include <vector>

// TOP EXPANSION: realzador de volumen (AnalogHM / Dj Pava Hm Music).
// Una curva sin memoria sube el nivel de la parte media de la senal y redondea los picos, asi suena mas fuerte
// sin que el pico pase de 0 dBFS. Expansion mezcla la senal original con la curva; Curva cambia su forma;
// Techo 0 dB recorta la entrada en 0 dBFS antes de la curva; Tres bandas procesa graves, medios y agudos por separado.
// Calibrado con las mediciones de la referencia que eligio el usuario (curvas, techo y bandas iguales a sus renders).
namespace tx
{
struct Settings
{
    double inDb = 0.0, effect = 1.0, curve = 0.0, outDb = 0.0;   // effect 0..1, curve -1..+1 (perilla -50..+50)
    bool clip = true, bands = false;
};

// familia de curvas medida, para u = |x| entre 0 y 1 (g(0) = 0, g(1) = 1 y llega plana al pico)
//  c = -50 : u + 0.75u^2 - 0.5u^3 - 0.25u^4   (la senal baja casi igual, solo redondea arriba)
//  c =   0 : sube 3.5 dB la senal baja
//  c = +50 : 2u - u^2                         (+6 dB en senal baja, mas cuerpo)
inline double shape01 (double u, double c) noexcept
{
    const double k = c * 50.0;                                   // valor de la perilla
    const double a = 1.5 + k / 100.0, b = -k / 50.0, cc = k / 100.0 - 0.5, d = 0.0625 - k / 400.0 + k * k / 40000.0;
    const double u2 = u * u, u3 = u2 * u;
    return a * u + b * u2 + cc * u3 - d * (u2 - 2.0 * u3 + u2 * u2);
}

// curva completa con signo. Con Techo la entrada se recorta en 0 dBFS; sin Techo, lo que pasa de 0 dBFS
// (hasta +6 dB) baja otra vez por la parabola 2u - u^2, como en la referencia: el pico de salida no sube.
inline double shape (double x, const Settings& s) noexcept
{
    const double xc = std::clamp (x, s.clip ? -1.0 : -2.0, s.clip ? 1.0 : 2.0);
    const double u = std::abs (xc);
    const double g = u <= 1.0 ? shape01 (u, s.curve) : u * (2.0 - u);
    const double y = xc < 0.0 ? -g : g;
    return xc + s.effect * (y - xc);
}

// filtro de 1er orden (transformada bilineal) para el cruce suave de bandas
struct OnePole
{
    double b = 0, a = 0, z = 0;
    void prepare (double sr, double f) { const double w = 2.0 * 3.14159265358979323846 * f, k = 2.0 * sr; b = w / (k + w); a = (w - k) / (k + w); z = 0; }
    double process (double x) noexcept { const double y = b * x + z; z = b * x - a * y; return y; }
};

// tres bandas complementarias (cruces suaves de 6 dB/oct): graves, y del resto medios y agudos.
// Se restan de la senal, asi que siempre suman exacto y sin cambio de fase.
struct ThreeBands
{
    static constexpr double lowHz = 248.0, highHz = 2200.0;
    OnePole low, mid;
    void prepare (double sr) { low.prepare (sr, lowHz); mid.prepare (sr, highHz); }
    void split (double x, double& lo, double& md, double& hi) noexcept
    {
        lo = low.process (x);
        const double rest = x - lo;
        md = mid.process (rest);
        hi = rest - md;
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
        // con Techo la entrada se recorta en 0 dBFS antes de repartir; cada banda sigue la curva
        Settings b = s; b.clip = false;
        const double xc = s.clip ? std::clamp (x, -1.0, 1.0) : x;
        double lo, mid, hi;
        bands.split (xc, lo, mid, hi);
        return shape (lo, b) + shape (mid, b) + shape (hi, b);
    }
};
// techo exacto de 0 dBFS despues del sobremuestreo: mira 1 ms adelante y baja la ganancia suavemente solo donde
// el filtro de vuelta a la frecuencia normal dejaria un sobrepico (casi nunca mas de 1 dB). No recorta la onda,
// asi que no crea aliasing. Los dos canales usan la misma ganancia para no mover la imagen estereo.
struct PeakCeiling
{
    int look = 48, window = 97;
    std::vector<double> minVal, box;
    std::vector<long long> minIdx;
    std::vector<float> delay[2];
    int head = 0, tail = 0, boxPos = 0, delayPos = 0;
    long long t = 0;
    double sum = 0.0;
    void prepare (double sr)
    {
        look = std::max (1, (int) std::lround (0.001 * sr)); window = 2 * look + 1;
        minVal.assign ((size_t) window + 1, 1.0); minIdx.assign ((size_t) window + 1, 0);
        box.assign ((size_t) look + 1, 1.0); sum = (double) (look + 1);
        for (auto& d : delay) d.assign ((size_t) look, 0.0f);
        head = tail = boxPos = delayPos = 0; t = 0;
    }
    int latency() const { return look; }
    // limit = false deja pasar la senal sin tocarla (con el mismo retardo)
    void process (float& l, float& r, bool limit) noexcept
    {
        const double pk = std::max (std::abs ((double) l), std::abs ((double) r));
        const double need = (limit && pk > 1.0) ? 1.0 / pk : 1.0;
        // minimo deslizante de las ultimas 2*look+1 ganancias necesarias
        const int cap = window + 1;
        while (head != tail && minVal[(size_t) ((tail + cap - 1) % cap)] >= need) tail = (tail + cap - 1) % cap;
        minVal[(size_t) tail] = need; minIdx[(size_t) tail] = t; tail = (tail + 1) % cap;
        while (minIdx[(size_t) head] <= t - window) head = (head + 1) % cap;
        const double gm = minVal[(size_t) head];
        // promedio de las ultimas look+1: la ganancia sube y baja en 1 ms, sin escalones
        sum += gm - box[(size_t) boxPos]; box[(size_t) boxPos] = gm; if (++boxPos > look) boxPos = 0;
        const double g = std::min (1.0, sum / (double) (look + 1));
        const float dl = delay[0][(size_t) delayPos], dr = delay[1][(size_t) delayPos];
        delay[0][(size_t) delayPos] = l; delay[1][(size_t) delayPos] = r; if (++delayPos >= look) delayPos = 0;
        ++t;
        l = (float) (dl * g); r = (float) (dr * g);
        if (limit) { l = std::clamp (l, -1.0f, 1.0f); r = std::clamp (r, -1.0f, 1.0f); }
    }
};
} // namespace tx
