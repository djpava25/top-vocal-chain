#pragma once
#include "VoiceEar.h"
#include <map>
#include <mutex>

// Piezas comunes del coro: azar repetible, ruido y transformada
namespace choir
{
using ear::dot;
using ear::lim;
using ear::pi;

//==============================================================================
// azar repetible: siempre sale lo mismo con la misma semilla
inline uint32_t mix (uint32_t h)
{
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    h ^= h >> 16;
    return h;
}
inline uint32_t mix (uint32_t a, uint32_t b) { return mix (a * 0x9e3779b1u + mix (b + 0x51ed270bu)); }
struct Dice
{
    uint32_t s;
    explicit Dice (uint32_t seed) : s (mix (seed + 0x6d2b79f5u)) {}
    float u() // 0..1
    {
        s += 0x9e3779b9u;
        return (float) (mix (s) >> 8) / 16777216.0f;
    }
    float in (float a, float b) { return a + (b - a) * u(); }
    float g() // campana, cortada a 2.6
    {
        float v = 0;
        for (int i = 0; i < 4; ++i) v += u();
        return lim ((v - 2.0f) * 1.7320508f, -2.6f, 2.6f);
    }
};
// paseo suave en el tiempo (valor tipico 1): mismo numero para el mismo instante, sin guardar nada
inline float wave (uint32_t seed, double t)
{
    const double f = std::floor (t);
    const float x = (float) (t - f);
    const int i = (int) f;
    auto k = [&] (int j) { return Dice (mix (seed, (uint32_t) j)).g(); };
    const float a = k (i - 1), b = k (i), c = k (i + 1), d = k (i + 2);
    return b + 0.5f * x * (c - a + x * (2 * a - 5 * b + 4 * c - d + x * (3 * (b - c) + d - a)));
}

// ruido blanco y ruido de aire (por encima de 4.2 kHz), volumen 1
struct Hiss
{
    static constexpr int size = 1 << 17, mask = size - 1;
    std::vector<float> full, high;
};
inline std::vector<float> lowpassTaps (double cut, int R)
{
    std::vector<float> h ((size_t) (2 * R + 1));
    double s = 0;
    for (int i = -R; i <= R; ++i)
    {
        const double w = 0.42 + 0.5 * std::cos (pi * i / (R + 1)) + 0.08 * std::cos (2 * pi * i / (R + 1)),
                     v = (i == 0 ? 2 * cut : std::sin (2 * pi * cut * i) / (pi * i)) * w;
        h[(size_t) (i + R)] = (float) v;
        s += v;
    }
    for (auto& v : h) v = (float) (v / s);
    return h;
}
inline std::shared_ptr<const Hiss> hiss (double sr)
{
    static std::mutex m;
    static std::map<int, std::weak_ptr<const Hiss>> known;
    const std::lock_guard<std::mutex> l (m);
    auto& slot = known[(int) sr];
    if (auto h = slot.lock()) return h;
    auto h = std::make_shared<Hiss>();
    h->full.resize ((size_t) Hiss::size);
    h->high.resize ((size_t) Hiss::size);
    Dice d (4711);
    for (auto& v : h->full) v = d.g();
    const int R = 40;
    const auto t = lowpassTaps (4200.0 / sr, R);
    std::vector<float> x ((size_t) (Hiss::size + 2 * R));
    for (int i = 0; i < (int) x.size(); ++i) x[(size_t) i] = h->full[(size_t) ((i - R) & Hiss::mask)];
    double e = 0, f = 0;
    for (int i = 0; i < Hiss::size; ++i)
    {
        h->high[(size_t) i] = h->full[(size_t) i] - dot (t.data(), x.data() + i, 2 * R + 1);
        e += (double) h->high[(size_t) i] * h->high[(size_t) i];
        f += (double) h->full[(size_t) i] * h->full[(size_t) i];
    }
    const float ge = (float) (1 / std::sqrt (e / Hiss::size)), gf = (float) (1 / std::sqrt (f / Hiss::size));
    for (auto& v : h->high) v *= ge;
    for (auto& v : h->full) v *= gf;
    slot = h;
    return h;
}

//==============================================================================
// transformada rapida (compleja, potencia de dos)
struct Fft
{
    int n = 0;
    std::vector<float> c, s;
    std::vector<int> rev;
    explicit Fft (int size) : n (size), c ((size_t) size / 2), s ((size_t) size / 2), rev ((size_t) size)
    {
        for (int i = 0; i < n / 2; ++i)
        {
            c[(size_t) i] = (float) std::cos (2 * pi * i / n);
            s[(size_t) i] = (float) std::sin (2 * pi * i / n);
        }
        int bits = 0;
        while ((1 << bits) < n) ++bits;
        for (int i = 0; i < n; ++i)
        {
            int r = 0;
            for (int b = 0; b < bits; ++b)
                if (i & (1 << b)) r |= 1 << (bits - 1 - b);
            rev[(size_t) i] = r;
        }
    }
    void run (float* re, float* im, bool back) const
    {
        for (int i = 0; i < n; ++i)
            if (const int j = rev[(size_t) i]; j > i)
            {
                std::swap (re[i], re[j]);
                std::swap (im[i], im[j]);
            }
        for (int h = 1; h < n; h <<= 1)
        {
            const int step = n / (2 * h);
            for (int k = 0; k < h; ++k)
            {
                const float wr = c[(size_t) (k * step)], wi = back ? s[(size_t) (k * step)] : -s[(size_t) (k * step)];
                for (int i = k; i < n; i += 2 * h)
                {
                    const int j = i + h;
                    const float a = re[j] * wr - im[j] * wi, b = re[j] * wi + im[j] * wr;
                    re[j] = re[i] - a;
                    im[j] = im[i] - b;
                    re[i] += a;
                    im[i] += b;
                }
            }
        }
        if (back)
            for (int i = 0; i < n; ++i)
            {
                re[i] /= (float) n;
                im[i] /= (float) n;
            }
    }
};
} // namespace choir
