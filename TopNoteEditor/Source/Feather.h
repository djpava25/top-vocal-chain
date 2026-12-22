#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// Dibuja cada nota como una pluma de ave tropical, pixel a pixel y sin depender de JUCE.
//   la linea del centro es la afinacion, el ancho de las barbas es el volumen y el canon desnudo es la consonante.
//   El color dice como esta de afinada: turquesa y violeta = en su sitio, verde = casi, naranja y rojo = desafinada.
namespace feather
{
struct Rgb
{ float r = 0, g = 0, b = 0; };
struct Surface
{
    uint8_t* px = nullptr;
    int w = 0, h = 0, stride = 0;
}; // BGRA de 8 bits, opaco

struct Shape
{
    int col = 0;                         // primera columna de los vectores
    std::vector<float> y, w;             // centro y semiancho en pixeles, uno por columna (en el canon, el ancho es el de la consonante)
    float quill = 0, start = 0, end = 0; // donde empieza el canon, donde empiezan las barbas y donde termina la pluma
    float off = 0;                       // 0 = afinada, 1 = medio semitono fuera
    float px = 1;                        // pixeles por punto
    uint32_t seed = 1;
    bool selected = false, hot = false, mute = false, loose = false;
    bool shaft = true; // dibujar el raquis (en las notas lo dibuja la curva de tono real)
};

namespace detail
{
inline float clamp01 (float v) { return v < 0 ? 0.0f : v > 1 ? 1.0f : v; }
inline float ease (float v)
{
    v = clamp01 (v);
    return v * v * (3 - 2 * v);
}
inline uint32_t mixBits (uint32_t h)
{
    h ^= h >> 15;
    h *= 0x2c1b3c6du;
    h ^= h >> 12;
    h *= 0x297a2d39u;
    h ^= h >> 15;
    return h;
}
inline float rnd (uint32_t seed, int k) { return (float) (mixBits (seed + (uint32_t) k * 0x9e3779b9u) & 0xffff) / 65535.0f; }
inline Rgb lerp (Rgb a, Rgb b, float t) { return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }
inline Rgb hex (uint32_t c) { return { (float) ((c >> 16) & 255) / 255.0f, (float) ((c >> 8) & 255) / 255.0f, (float) (c & 255) / 255.0f }; }
// mezclar en OKLab: del azul al rojo sin pasar por marron
inline Rgb toLab (Rgb c)
{
    auto f = [] (float v) { return v <= 0.04045f ? v / 12.92f : std::pow ((v + 0.055f) / 1.055f, 2.4f); };
    const float r = f (c.r), g = f (c.g), b = f (c.b);
    const float l = std::cbrt (0.4122214708f * r + 0.5363325363f * g + 0.0514459929f * b),
                m = std::cbrt (0.2119034982f * r + 0.6806995451f * g + 0.1073969566f * b),
                s = std::cbrt (0.0883024619f * r + 0.2817188376f * g + 0.6299787005f * b);
    return { 0.2104542553f * l + 0.7936177850f * m - 0.0040720468f * s, 1.9779984951f * l - 2.4285922050f * m + 0.4505937099f * s,
             0.0259040371f * l + 0.7827717662f * m - 0.8086757660f * s };
}
inline Rgb fromLab (Rgb c)
{
    const float l0 = c.r + 0.3963377774f * c.g + 0.2158037573f * c.b, m0 = c.r - 0.1055613458f * c.g - 0.0638541728f * c.b,
                s0 = c.r - 0.0894841775f * c.g - 1.2914855480f * c.b, l = l0 * l0 * l0, m = m0 * m0 * m0, s = s0 * s0 * s0;
    auto f = [] (float v)
    {
        v = clamp01 (v);
        return v <= 0.0031308f ? 12.92f * v : 1.055f * std::pow (v, 1 / 2.4f) - 0.055f;
    };
    return { f (4.0767416621f * l - 3.3077115913f * m + 0.2309699292f * s), f (-1.2684380046f * l + 2.6097574011f * m - 0.3413193965f * s),
             f (-0.0041960863f * l - 0.7034186147f * m + 1.7076147010f * s) };
}
struct Stops
{ std::array<uint32_t, 5> c; };
inline Rgb along (const Stops& s, float t)
{
    t = clamp01 (t) * 4;
    const int i = std::min (3, (int) t);
    return lerp (toLab (hex (s.c[(size_t) i])), toLab (hex (s.c[(size_t) i + 1])), t - (float) i);
}

// cada tabla: del centro de la pluma a la punta de las barbas. Se calcula una vez para 33 grados de desafinacion
struct Palette
{
    static constexpr int N = 128, M = 33;
    std::vector<Rgb> t;
    Palette() : t ((size_t) (N * M))
    {
        const Stops in{ { 0x0b6f63, 0x17b7b6, 0x3fd3ea, 0x3f8df2, 0x7a4fe6 } }, near{ { 0xd9e84a, 0x6fd13c, 0x1fa85a, 0x12867a, 0x1c6f9a } },
            out{ { 0xffe04a, 0xffa51f, 0xff6a1a, 0xe8261f, 0x9c0f45 } };
        for (int m = 0; m < M; ++m)
            for (int i = 0; i < N; ++i)
            {
                const float d = (float) m / (M - 1), u = (float) i / (N - 1);
                const Rgb a = along (in, u), b = along (near, u), c = along (out, u);
                t[(size_t) (m * N + i)] = fromLab (d < 0.42f ? lerp (a, b, ease (d / 0.42f)) : lerp (b, c, ease ((d - 0.42f) / 0.42f)));
            }
    }
    const Rgb* row (float off) const { return &t[(size_t) (std::min (M - 1, (int) std::lround (clamp01 (off) * (M - 1))) * N)]; }
};
inline const Palette& palette()
{
    static const Palette p;
    return p;
}
}

inline Rgb colourOf (float off, float t) { return detail::palette().row (off)[(size_t) (detail::clamp01 (t) * 127.0f)]; }

inline void draw (Surface& s, const Shape& f, int clipA, int clipB)
{
    using namespace detail;
    const int n = (int) f.y.size();
    if (n < 2) return;
    const float P = f.px, pitch = 2.35f * P, len = std::max (2.0f * P, f.end - f.start);
    float mx = 0;
    for (float v : f.w) mx = std::max (mx, v);
    const float slant = f.loose ? 0.5f : std::min (1.05f, 0.34f * len / (mx + 1)), reach = mx * slant * 1.2f,
                glow = f.selected ? 7.0f * P
                       : f.hot    ? 4.0f * P
                                  : 0.0f;
    const int xa = std::max ({ clipA, 0, (int) std::floor (f.quill - 2 * P - glow) }),
              xb = std::min ({ clipB, s.w, (int) std::ceil (f.end + 1 * P + glow) });
    if (xa >= xb) return;
    auto at = [&] (const std::vector<float>& v, float x)
    {
        const float u = x - (float) f.col;
        if (u <= 0) return v.front();
        if (u >= (float) (n - 1)) return v.back();
        const int i = (int) u;
        return v[(size_t) i] + (u - (float) i) * (v[(size_t) i + 1] - v[(size_t) i]);
    };
    const Rgb* pal = palette().row (f.off);
    const Rgb ivory = f.selected ? hex (0xffe3a0) : hex (0xf6ecd6), down = hex (0xcfe0d2), gold = hex (0xffc65a);
    const float life = f.mute ? 0.20f : f.loose ? 0.62f : 1.0f;
    const float tip = std::max (1.0f, slant * mx * 1.10f), fine = f.loose ? tip : tip * 2.3f,
                last = f.end - fine; // las ultimas barbas se acortan: la punta de la pluma cae justo donde termina la nota
    for (int x = xa; x < xb; ++x)
    {
        // hasta donde puede haber pluma en esta columna
        float lo = 1e9f, hi = -1e9f, wide = 0;
        for (float q = (float) x - reach - 1; q <= (float) x + 1; q += std::max (1.0f, reach / 6))
        {
            const float Y = at (f.y, q), W = at (f.w, q);
            lo = std::min (lo, Y);
            hi = std::max (hi, Y);
            wide = std::max (wide, W);
        }
        const float yc = at (f.y, (float) x);
        lo = std::min (lo, yc) - wide * 1.08f - glow - 2 * P;
        hi = std::max (hi, yc) + wide * 1.08f + glow + 2 * P;
        const int ya = std::max (0, (int) lo), yb = std::min (s.h, (int) hi + 1);
        uint8_t* p = s.px + (size_t) ya * (size_t) s.stride + (size_t) x * 4;
        for (int y = ya; y < yb; ++y, p += s.stride)
        {
            const float fy = (float) y + 0.5f, d0 = fy - yc;
            float root = (float) x - slant * std::abs (d0);
            float dy = fy - at (f.y, root);
            root = (float) x - slant * std::abs (dy) * (1.0f + 0.10f * std::abs (dy) / (mx + 1));
            const float side = dy < 0 ? 0.0f : 1.0f, ad = std::abs (dy);
            float a = 0;
            Rgb c{ 0, 0, 0 };
            float W = at (f.w, root);
            const bool quill = root < f.start;
            if (root > last) W *= std::pow (std::max (0.0f, 1.0f - (root - last) / fine), 1.05f);
            if (! quill && ! f.loose) W *= 0.35f + 0.65f * ease ((root - f.start) / std::min (11.0f * P, len * 0.35f));
            if (f.loose || quill) W *= ease ((root - f.quill) / (4 * P));
            if (root < f.quill || root > f.end) W = 0;
            if (W > 0.4f)
            {
                const float bp = root / pitch;
                const int bi = (int) std::floor (bp);
                const float fr = bp - (float) bi, r1 = rnd (f.seed + (side > 0 ? 7919u : 0u), bi);
                const bool soft = f.loose || quill;
                const float L = W * (soft ? 0.55f + 0.5f * r1 : 0.90f + 0.10f * r1), u = ad / L;
                if (u < 1.0f + 1.0f / L)
                {
                    a = clamp01 ((1.0f - u) * L / P + 0.6f);
                    const float strand = 0.70f + 0.42f * (1 - std::abs (2 * fr - 1)) * (0.75f + 0.25f * r1);
                    if (soft)
                    {
                        c = lerp (down, ivory, r1 * 0.6f);
                        const float k = 0.62f + 0.38f * strand;
                        c = { c.r * k, c.g * k, c.b * k };
                        a *= (0.25f + 0.55f * r1) * (1 - 0.55f * u);
                    }
                    else
                    {
                        // cortes naturales de la pluma
                        const float cell = 44 * P;
                        const int ci = (int) std::floor (root / cell);
                        const uint32_t sd = f.seed * 31u + (side > 0 ? 1u : 0u);
                        if (u > 0.42f && rnd (sd, ci) < 0.42f)
                        {
                            const float cx = ((float) ci + 0.2f + 0.6f * rnd (sd + 5u, ci)) * cell, g = (u - 0.42f) * 3.0f * P;
                            a *= 1 - clamp01 (g - std::abs (root - cx) + 0.5f) * 0.92f;
                        }
                        const float s01 = (root - f.start) / len,
                                    wave = 0.5f + 0.5f * std::sin (root * 0.045f / P + u * 2.4f + (float) (f.seed & 63));
                        const float t = 0.10f + 0.42f * u + 0.30f * s01 + 0.20f * wave * (1 - 0.4f * u);
                        c = pal[(int) (clamp01 (t) * 127.0f)];
                        const float body = (0.50f + 0.50f * ease (u * 3.2f)) * (1 - 0.30f * u * u * u) * (side > 0 ? 0.80f : 1.08f) * strand;
                        const float sheen = (side > 0 ? 0.10f : 0.26f) * std::exp (-(u - 0.40f) * (u - 0.40f) * 26.0f) * (0.35f + 0.65f * wave);
                        c = { c.r * body + sheen, c.g * body + sheen, c.b * body + sheen };
                        const float fl = 1 - ease ((root - f.start) / (9 * P));
                        if (fl > 0)
                        {
                            c = lerp (c, { ivory.r * strand, ivory.g * strand, ivory.b * strand }, 0.55f * fl);
                            a *= 1 - 0.45f * fl * r1;
                        } // plumon junto al canon
                        if (f.selected) c = { c.r * 1.12f + 0.05f, c.g * 1.12f + 0.05f, c.b * 1.10f + 0.03f };
                    }
                    a *= life;
                }
                if (glow > 0 && ! soft && u > 0.96f)
                {
                    const float g = 1 - (u - 1) * L / glow;
                    if (g > 0)
                    {
                        const float ga = g * g * (f.selected ? 0.42f : 0.22f) * (1 - a);
                        c = lerp (gold, c, a / std::max (1e-3f, a + ga));
                        a = a + ga;
                    }
                }
            }
            // el raquis: grueso junto al canon y fino en la punta, con su sombra debajo
            if (! f.loose && (f.shaft || (float) x < f.start) && (float) x >= f.quill - 1 && (float) x <= f.end)
            {
                const float k = clamp01 (((float) x - f.start) / len),
                            th = ((float) x < f.start ? 1.25f * (0.55f + 0.45f * ease (((float) x - f.quill) / (6 * P))) : 1.25f - 0.75f * k) * P *
                                 (f.selected ? 1.25f : 1.0f),
                            sh = clamp01 (th + 0.9f * P - std::abs (d0 - 1.1f * P)), line = clamp01 (th - std::abs (d0) + 0.5f);
                if (sh > 0 && ! f.mute)
                {
                    const float q = 0.45f * sh * (1 - line);
                    c = { c.r * (1 - q), c.g * (1 - q), c.b * (1 - q) };
                    if (a < q) a = std::max (a, q * 0.6f);
                }
                if (line > 0)
                {
                    const float lit = 1.04f - 0.22f * clamp01 (d0 / th * 0.5f + 0.5f), l = line * (f.mute ? 0.45f : 0.97f);
                    c = lerp (c, { ivory.r * lit, ivory.g * lit, ivory.b * lit }, a > 0 ? l : 1.0f);
                    a = std::max (a, l);
                }
            }
            if (a <= 0.003f) continue;
            const float q = 1 - a;
            p[0] = (uint8_t) std::min (255.0f, (float) p[0] * q + clamp01 (c.b) * 255 * a + 0.5f);
            p[1] = (uint8_t) std::min (255.0f, (float) p[1] * q + clamp01 (c.g) * 255 * a + 0.5f);
            p[2] = (uint8_t) std::min (255.0f, (float) p[2] * q + clamp01 (c.r) * 255 * a + 0.5f);
        }
    }
}
} // namespace feather
