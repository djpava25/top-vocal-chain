#include "NoteEngine.h"
#include <cstring>
#include <limits>
#include <numeric>

#if defined(__SSE2__) || defined(_M_X64) || defined(_M_AMD64)
#include <emmintrin.h>
#define NED_SSE 1
#elif defined(__ARM_NEON) || defined(_M_ARM64)
#include <arm_neon.h>
#define NED_NEON 1
#endif

namespace ned
{
namespace
{
constexpr double pi = 3.14159265358979323846;
template <typename T> T lim (T v, T a, T b) { return v < a ? a : v > b ? b : v; }
double ease (double u)
{
    u = lim (u, 0.0, 1.0);
    return u * u * (3.0 - 2.0 * u);
}
double hzOf (double m) { return 440.0 * std::pow (2.0, (m - 69.0) / 12.0); }

// producto punto (es donde se va casi todo el trabajo)
inline float dot (const float* a, const float* b, int n) noexcept
{
    int i = 0;
    float s = 0.0f;
#if NED_SSE
    __m128 u = _mm_setzero_ps(), v = _mm_setzero_ps();
    for (; i + 8 <= n; i += 8)
    {
        u = _mm_add_ps (u, _mm_mul_ps (_mm_loadu_ps (a + i), _mm_loadu_ps (b + i)));
        v = _mm_add_ps (v, _mm_mul_ps (_mm_loadu_ps (a + i + 4), _mm_loadu_ps (b + i + 4)));
    }
    alignas (16) float t[4];
    _mm_store_ps (t, _mm_add_ps (u, v));
    s = t[0] + t[1] + t[2] + t[3];
#elif NED_NEON
    float32x4_t u = vdupq_n_f32 (0), v = vdupq_n_f32 (0);
    for (; i + 8 <= n; i += 8)
    {
        u = vmlaq_f32 (u, vld1q_f32 (a + i), vld1q_f32 (b + i));
        v = vmlaq_f32 (v, vld1q_f32 (a + i + 4), vld1q_f32 (b + i + 4));
    }
    u = vaddq_f32 (u, v);
    float t[4];
    vst1q_f32 (t, u);
    s = t[0] + t[1] + t[2] + t[3];
#endif
    for (; i < n; ++i) s += a[i] * b[i];
    return s;
}

// filtra y reduce la frecuencia de muestreo; la muestra j queda centrada en j*D
std::vector<float> decimate (const float* x, int N, int D)
{
    if (D <= 1) return { x, x + N };
    const int R = 8 * D, L = 2 * R + 1;
    const double fc = 0.45 / D;
    std::vector<float> h ((size_t) L);
    double s = 0;
    std::vector<double> hd ((size_t) L);
    for (int i = 0; i < L; ++i)
    {
        const double t = i - R, w = 0.42 + 0.5 * std::cos (pi * t / (R + 1)) + 0.08 * std::cos (2 * pi * t / (R + 1));
        hd[(size_t) i] = (i == R ? 2 * fc : std::sin (2 * pi * fc * t) / (pi * t)) * w;
        s += hd[(size_t) i];
    }
    for (int i = 0; i < L; ++i) h[(size_t) i] = (float) (hd[(size_t) i] / s);
    const int n = N / D;
    std::vector<float> o ((size_t) n), tmp ((size_t) L);
    for (int j = 0; j < n; ++j)
    {
        const int a = j * D - R;
        if (a >= 0 && a + L <= N)
        {
            o[(size_t) j] = dot (h.data(), x + a, L);
            continue;
        }
        for (int i = 0; i < L; ++i)
        {
            const int k = a + i;
            tmp[(size_t) i] = k >= 0 && k < N ? x[k] : 0.0f;
        }
        o[(size_t) j] = dot (h.data(), tmp.data(), L);
    }
    return o;
}

// energia (dB) por cuadro, despues de un pasa altos si 'cut' > 0
std::vector<float> energy (const float* x, int N, double sr, int H, int n, double cut, double ms)
{
    const double step = H / 4.0;
    std::vector<double> sum ((size_t) (N / H + 2) * 4 + 8, 0.0);
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    if (cut > 0)
    {
        const double w = 2 * pi * cut / sr, c = std::cos (w), al = std::sin (w) / 1.4142135, a0 = 1 + al;
        b0 = (1 + c) / 2 / a0;
        b1 = -(1 + c) / a0;
        b2 = b0;
        a1 = -2 * c / a0;
        a2 = (1 - al) / a0;
    }
    double z1 = 0, z2 = 0;
    for (int i = 0; i < N; ++i)
    {
        const double v = x[i] + 1e-20, y = b0 * v + z1;
        z1 = b1 * v - a1 * y + z2;
        z2 = b2 * v - a2 * y;
        sum[(size_t) (i / step)] += y * y;
    }
    const int r = std::max (1, (int) std::round (ms * 0.001 * sr / step / 2));
    std::vector<float> e ((size_t) n);
    for (int k = 0; k < n; ++k)
    {
        double s = 0, t = 0;
        for (int q = -r; q < r; ++q)
        {
            const double w = 0.5 + 0.5 * std::cos (pi * (q + 0.5) / r);
            const int j = k * 4 + q;
            t += w;
            if (j >= 0 && j < (int) sum.size()) s += w * sum[(size_t) j];
        }
        e[(size_t) k] = (float) (10 * std::log10 (s / (t * step) + 1e-12));
    }
    return e;
}

struct Hash
{
    uint64_t h = 1469598103934665603ull;
    void i (uint64_t v)
    {
        for (int k = 0; k < 8; ++k)
        {
            h ^= (v >> (k * 8)) & 255;
            h *= 1099511628211ull;
        }
    }
    void f (double x)
    {
        const float g = (float) x;
        uint32_t u;
        std::memcpy (&u, &g, 4);
        i (u);
    }
};

float weightedMedian (std::vector<std::pair<float, float>>& v)
{
    if (v.empty()) return 0.0f;
    std::sort (v.begin(), v.end());
    double t = 0, s = 0;
    for (auto& q : v) t += q.second;
    for (auto& q : v)
    {
        s += q.second;
        if (s >= t / 2) return q.first;
    }
    return v.back().first;
}
}

float Curve::midiAt (double s) const
{
    const double u = s / hop;
    const int i = (int) std::floor (u);
    const float f = (float) (u - i);
    if (i < 0 || i + 1 >= frames()) return 0.0f;
    const float a = midi[(size_t) i], b = midi[(size_t) i + 1];
    if (a <= 0.0f) return f > 0.5f ? b : 0.0f;
    if (b <= 0.0f) return f < 0.5f ? a : 0.0f;
    return a + f * (b - a);
}
float Curve::dbAt (double s) const
{
    if (db.empty()) return -120.0f;
    const double u = lim (s / hop, 0.0, (double) db.size() - 1.0);
    const int i = std::min ((int) db.size() - 1, (int) u), j = std::min ((int) db.size() - 1, i + 1);
    return db[(size_t) i] + (float) (u - i) * (db[(size_t) j] - db[(size_t) i]);
}

//==============================================================================
// ESCUCHAR: correlacion normalizada con ventana segun el periodo, el camino mas probable entre los candidatos
// (asi no salta de octava) y ajuste fino con la toma original.
Curve levels (const float* x, int N, double sr)
{
    Curve c;
    c.sr = sr;
    c.n = N;
    const int H = std::max (32, (int) std::lround (sr / 200.0)), n = N / H + 1;
    c.hop = H;
    c.midi.assign ((size_t) n, 0.0f);
    c.clear.assign ((size_t) n, 0.0f);
    if (N < H * 4)
    {
        c.db.assign ((size_t) n, -120.0f);
        c.hf = c.mid = c.db;
        return c;
    }
    c.db = energy (x, N, sr, H, n, 0, 16);
    c.hf = energy (x, N, sr, H, n, 5000, 12);
    c.mid = energy (x, N, sr, H, n, 350, 14);
    for (float d : c.db) c.top = std::max (c.top, d);
    return c;
}

Curve analyse (const float* x, int N, double sr, std::atomic<float>* progress, const std::atomic<bool>* cancel)
{
    auto c = levels (x, N, sr);
    const int H = c.hop, n = c.frames(), D = std::max (1, (int) std::lround (sr / 12000.0));
    const double sd = sr / D;
    if (c.top < -100.0f) return c;
    const auto xd = decimate (x, N, D);
    const int nd = (int) xd.size();
    std::vector<double> E ((size_t) nd + 1, 0.0);
    for (int i = 0; i < nd; ++i) E[(size_t) i + 1] = E[(size_t) i] + (double) xd[(size_t) i] * xd[(size_t) i];
    const int Lmin = std::max (4, (int) std::floor (sd / 1050)), Lmax = (int) std::ceil (sd / 62), wMin = (int) std::lround (0.006 * sd),
              wMax = (int) std::lround (0.020 * sd), K = 9, S = K + 1;
    std::vector<float> lag ((size_t) (n * K)), pun ((size_t) (n * K)), best ((size_t) n, 0.0f), phi ((size_t) Lmax + 3, 0.0f);
    std::vector<uint8_t> cnt ((size_t) n, 0);
    for (int i = 0; i < n; ++i)
    {
        if ((i & 255) == 0)
        {
            if (cancel != nullptr && cancel->load()) return c;
            if (progress != nullptr) progress->store (0.75f * (float) i / (float) n);
        }
        if (c.db[(size_t) i] < c.top - 58) continue;
        const int ce = (int) std::lround ((double) i * H / D);
        for (int l = Lmin - 1; l <= Lmax + 1; ++l)
        {
            const int w = lim ((int) std::lround (1.5 * l), wMin, wMax), a = ce - ((l + w) >> 1), b = a + l;
            if (a < 0 || b + w > nd)
            {
                phi[(size_t) l] = 0;
                continue;
            }
            const double m = E[(size_t) (a + w)] - E[(size_t) a] + E[(size_t) (b + w)] - E[(size_t) b];
            phi[(size_t) l] = m > 1e-9 ? (float) (2.0 * dot (&xd[(size_t) a], &xd[(size_t) b], w) / m) : 0.0f;
        }
        int q = 0;
        float* lg = &lag[(size_t) (i * K)];
        float* pu = &pun[(size_t) (i * K)];
        for (int l = Lmin; l <= Lmax; ++l)
        {
            const float v = phi[(size_t) l], p0 = phi[(size_t) l - 1], p1 = phi[(size_t) l + 1];
            if (v < 0.25f || v < p0 || v <= p1) continue;
            const float den = p0 - 2 * v + p1, d = den < 0 ? lim (0.5f * (p0 - p1) / den, -0.5f, 0.5f) : 0.0f,
                        peak = std::min (1.0f, v - 0.25f * (p0 - p1) * d);
            int at = q;
            if (q == K)
            {
                at = 0;
                for (int j = 1; j < K; ++j)
                    if (pu[j] < pu[at]) at = j;
                if (pu[at] >= peak) continue;
            }
            else
                ++q;
            lg[at] = (float) l + d;
            pu[at] = peak;
            best[(size_t) i] = std::max (best[(size_t) i], peak);
        }
        cnt[(size_t) i] = (uint8_t) q;
    }
    std::vector<uint8_t> from ((size_t) (n * S), 0);
    std::vector<double> prev ((size_t) S, 1e9), cur ((size_t) S, 1e9);
    prev[(size_t) K] = 0;
    for (int i = 0; i < n; ++i)
    {
        const int q = cnt[(size_t) i], q0 = i > 0 ? cnt[(size_t) i - 1] : 0;
        const float* lg = &lag[(size_t) (i * K)];
        const float* pu = &pun[(size_t) (i * K)];
        const float* l0 = i > 0 ? lg - K : lg;
        const double hiss = lim ((c.hf[(size_t) i] - c.db[(size_t) i] + 9) / 9.0, 0.0, 1.0),
                     faint = lim ((c.top - 40 - c.db[(size_t) i]) / 14.0, 0.0, 1.0);
        std::fill (cur.begin(), cur.end(), 1e9);
        for (int j = 0; j < q; ++j)
        {
            const double local = 1 - pu[j] * (1 - 0.07 * lg[j] / Lmax);
            double b = prev[(size_t) K] + 0.17;
            int w = K;
            for (int r = 0; r < q0; ++r)
            {
                const double v = prev[(size_t) r] + 1.6 * std::abs (std::log ((double) lg[j] / l0[r]));
                if (v < b)
                {
                    b = v;
                    w = r;
                }
            }
            cur[(size_t) j] = b + local;
            from[(size_t) (i * S + j)] = (uint8_t) w;
        }
        double b = prev[(size_t) K];
        int w = K;
        for (int r = 0; r < q0; ++r)
            if (prev[(size_t) r] + 0.17 < b)
            {
                b = prev[(size_t) r] + 0.17;
                w = r;
            }
        cur[(size_t) K] = b + std::max (0.02, best[(size_t) i] - 0.42 * hiss - 0.45 * faint + 0.03);
        from[(size_t) (i * S + K)] = (uint8_t) w;
        std::swap (prev, cur);
    }
    int e = 0;
    for (int j = 1; j < S; ++j)
        if (prev[(size_t) j] < prev[(size_t) e]) e = j;
    auto& p = c.midi;
    for (int i = n; --i >= 0;)
    {
        if (e < K)
        {
            p[(size_t) i] = lag[(size_t) (i * K + e)] * (float) D;
            c.clear[(size_t) i] = pun[(size_t) (i * K + e)];
        }
        e = from[(size_t) (i * S + e)];
    }

    // ajuste fino con la toma original (fraccion de muestra) y paso a semitonos
    const int rr = (int) std::ceil (D * 0.8) + 1;
    std::vector<double> val ((size_t) (2 * rr + 3));
    for (int i = 0; i < n; ++i)
    {
        if ((i & 511) == 0)
        {
            if (cancel != nullptr && cancel->load()) return c;
            if (progress != nullptr) progress->store (0.75f + 0.2f * (float) i / (float) n);
        }
        if (p[(size_t) i] <= 0) continue;
        const int L0 = (int) std::lround (p[(size_t) i]), w = (int) std::lround (lim (2.0 * p[(size_t) i], 0.009 * sr, 0.020 * sr)), ce = i * H,
                  nv = (int) val.size();
        int mj = 0;
        for (int q = 0; q < nv; ++q)
        {
            const int l = L0 + q - rr - 1, a = ce - ((l + w) >> 1), b = a + l;
            if (l < 2 || a < 0 || b + w > N)
            {
                val[(size_t) q] = -1;
                continue;
            }
            const double m = (double) dot (x + a, x + a, w) + dot (x + b, x + b, w);
            val[(size_t) q] = m > 1e-12 ? 2.0 * dot (x + a, x + b, w) / m : -1;
            if (val[(size_t) q] > val[(size_t) mj]) mj = q;
        }
        double L = p[(size_t) i];
        if (mj > 0 && mj < nv - 1)
        {
            const double a = val[(size_t) mj - 1], b = val[(size_t) mj], d = val[(size_t) mj + 1], den = a - 2 * b + d;
            L = L0 + mj - rr - 1 + (den < 0 ? lim (0.5 * (a - d) / den, -0.5, 0.5) : 0.0);
        }
        p[(size_t) i] = (float) (69.0 + 12.0 * std::log2 (sr / L / 440.0));
    }
    // huecos de un par de cuadros, motas sueltas y una mediana de tres
    for (int i = 1; i < n; ++i)
        if (p[(size_t) i] <= 0 && p[(size_t) i - 1] > 0)
        {
            int j = i;
            while (j < n && p[(size_t) j] <= 0 && j - i < 3) ++j;
            if (j < n && j - i < 3 && std::abs (p[(size_t) j] - p[(size_t) i - 1]) < 1.5f)
            {
                const float u = p[(size_t) i - 1], v = p[(size_t) j];
                for (int k = i; k < j; ++k)
                {
                    p[(size_t) k] = u + (v - u) * (float) (k - i + 1) / (float) (j - i + 1);
                    c.clear[(size_t) k] = 0.5f;
                }
            }
        }
    for (int i = 0; i < n;)
    {
        if (p[(size_t) i] <= 0)
        {
            ++i;
            continue;
        }
        int j = i;
        while (j < n && p[(size_t) j] > 0) ++j;
        if (j - i < 6)
            for (int k = i; k < j; ++k) p[(size_t) k] = 0;
        i = j;
    }
    // salto seco entre dos notas firmes sin que la voz se apague: siguen ligadas
    for (int i = 10; i < n - 10; ++i)
        if (p[(size_t) i] <= 0 && p[(size_t) i - 1] > 0)
        {
            int j = i;
            while (j < n - 10 && p[(size_t) j] <= 0 && j - i < 5) ++j;
            if (j - i > 4 || p[(size_t) j] <= 0) continue;
            const float u = p[(size_t) i - 1], v = p[(size_t) j];
            bool firm = std::abs (u - v) < 12.1f;
            for (int k = 1; k <= 10 && firm; ++k)
                firm = p[(size_t) (i - k)] > 0 && p[(size_t) (j + k - 1)] > 0 && std::abs (p[(size_t) (i - k)] - u) < 1.2f &&
                       std::abs (p[(size_t) (j + k - 1)] - v) < 1.2f;
            for (int k = i; k < j && firm; ++k) firm = c.db[(size_t) k] > std::min (c.db[(size_t) i - 1], c.db[(size_t) j]) - 9.0f;
            if (firm)
                for (int k = i, m = i + (j - i) / 2; k < j; ++k)
                {
                    p[(size_t) k] = k < m ? u : v;
                    c.clear[(size_t) k] = 0.4f;
                }
        }
    const auto o = p;
    for (int i = 1; i < n - 1; ++i)
    {
        const float a = o[(size_t) i - 1], b = o[(size_t) i], d = o[(size_t) i + 1];
        if (a > 0 && b > 0 && d > 0) p[(size_t) i] = std::max (std::min (a, b), std::min (std::max (a, b), d));
    }
    p.front() = p.back() = 0; // la toma empieza y termina sin tono: ninguna nota toca el borde
    if (progress != nullptr) progress->store (0.97f);
    return c;
}

//==============================================================================
bool linked (const Note& a, const Note& b) { return a.pitched && b.pitched && b.f0 == a.f1 + 1; }

void measure (Note& q, const Curve& c)
{
    const int L = q.len();
    if (L <= 0) return;
    double e = 0;
    for (int k = q.f0; k <= q.f1; ++k) e += std::pow (10.0, c.db[(size_t) k] / 10.0);
    q.level = (float) (10 * std::log10 (e / L + 1e-12));
    if (! q.pitched)
    {
        q.slow = nullptr;
        q.wobble = 0;
        return;
    }
    const int edge = std::min (12, (int) (L * 0.22));
    std::vector<std::pair<float, float>> v;
    for (int k = edge; k < L - edge; ++k)
        v.push_back ({ c.midi[(size_t) (q.f0 + k)], (float) std::pow (10.0, (c.db[(size_t) (q.f0 + k)] - c.top) / 20) + 1e-3f });
    q.center = weightedMedian (v);
    // Movimiento lento: un promedio de medio cuarto de segundo que no hace caso a los resbalones del principio y del final.
    // Si los contara, enderezar la nota la sacaria de su sitio.
    auto slow = std::make_shared<std::vector<float>> ((size_t) L);
    const int r = std::min (22, std::max (4, L));
    std::vector<double> w ((size_t) r + 1), trust ((size_t) L);
    for (int k = 0; k <= r; ++k) w[(size_t) k] = 0.5 + 0.5 * std::cos (pi * k / (r + 1));
    for (int k = 0; k < L; ++k)
    {
        const double d = (c.midi[(size_t) (q.f0 + k)] - q.center) / 0.55;
        trust[(size_t) k] = 1.0 / (1.0 + d * d * d * d);
    }
    double vib = 0;
    for (int k = 0; k < L; ++k)
    {
        double s = 0.02 * q.center, t = 0.02;
        for (int j = std::max (0, k - r); j <= std::min (L - 1, k + r); ++j)
        {
            const double u = w[(size_t) std::abs (j - k)] * trust[(size_t) j];
            s += u * c.midi[(size_t) (q.f0 + j)];
            t += u;
        }
        (*slow)[(size_t) k] = (float) (s / t);
        const double d = c.midi[(size_t) (q.f0 + k)] - s / t;
        vib += d * d * trust[(size_t) k];
    }
    q.wobble = (float) std::sqrt (vib / L);
    q.slow = std::move (slow);
}

std::vector<Note> segment (const Curve& c, int algorithm)
{
    const int n = c.frames();
    std::vector<Note> notes;
    if (n < 8 || c.top < -100.0f) return notes;
    const auto& p = c.midi;
    const auto& db = c.db;
    const auto& em = c.mid;
    auto add = [&] (int a, int b, bool pitched)
    {
        // ni el primer cuadro ni el ultimo: asi una nota nunca se sale de la toma
        Note q;
        q.f0 = q.fc = std::max (1, a);
        q.f1 = std::min (n - 2, b);
        if (q.f1 - q.f0 < 3) return;
        q.pitched = pitched;
        measure (q, c);
        q.t0 = q.s0 (c.hop);
        q.t1 = q.s1 (c.hop);
        notes.push_back (std::move (q));
    };

    if (algorithm == Percussive)
    {
        const float thr = std::max (c.top - 48.0f, -72.0f);
        std::vector<int> on;
        int last = -100;
        for (int f = 2; f < n; ++f)
        {
            const float mn = std::min (db[(size_t) f - 1], db[(size_t) f - 2]);
            if (db[(size_t) f] > thr && db[(size_t) f] - mn > 4.5f && f - last >= 10)
            {
                int s = f;
                while (s > 0 && s > f - 3 && db[(size_t) s - 1] < db[(size_t) s] - 1.0f) --s;
                on.push_back (s);
                last = f;
            }
        }
        for (size_t i = 0; i < on.size(); ++i)
        {
            const int a = on[i];
            int b = (i + 1 < on.size() ? on[i + 1] : n) - 1, quiet = 0;
            for (int f = a + 4; f <= b; ++f)
            {
                quiet = db[(size_t) f] < thr ? quiet + 1 : 0;
                if (quiet >= 6)
                {
                    b = f - 5;
                    break;
                }
            }
            if (b - a >= 3)
            {
                add (a, b, false);
                if (! notes.empty()) notes.back().center = 60.0f;
            }
        }
        return notes;
    }

    // cuanto baja la voz aqui frente a los lados (para reconocer silabas)
    auto dip = [&] (int i)
    {
        float a = -200, b = -200;
        for (int q = 1; q <= 18; ++q)
        {
            if (i - q >= 0) a = std::max (a, em[(size_t) (i - q)]);
            if (i + q < n) b = std::max (b, em[(size_t) (i + q)]);
        }
        return std::min (a, b) - em[(size_t) i];
    };
    struct Seg
    {
        int a, b;
        float m;
    };
    auto run = [&] (int a, int b)
    {
        const int T = b - a + 1;
        float lo = 200, hi = 0, mx = -200;
        for (int i = a; i <= b; ++i)
        {
            lo = std::min (lo, p[(size_t) i]);
            hi = std::max (hi, p[(size_t) i]);
            mx = std::max (mx, db[(size_t) i]);
        }
        lo = std::floor (lo) - 1;
        const int S = (int) std::ceil ((hi + 1 - lo) * 2) + 1;
        std::vector<uint8_t> jump ((size_t) (T * S));
        std::vector<int> best ((size_t) T);
        std::vector<double> prev ((size_t) S, 0.0), cur ((size_t) S, 0.0);
        int mj = 0;
        for (int t = 0; t < T; ++t)
        {
            const int i = a + t;
            const double w = lim (0.35 + 0.65 * std::pow (10.0, (db[(size_t) i] - mx + 8) / 20), 0.35, 1.0),
                         cost = 7.5 * (1 - 0.6 * lim (dip (i) / 9.0, 0.0, 1.0)), M = prev[(size_t) mj];
            best[(size_t) t] = mj;
            int nm = 0;
            for (int s = 0; s < S; ++s)
            {
                const double d = p[(size_t) i] - (lo + s * 0.5), e = std::min (4.0, d * d / 0.72) * w;
                const bool change = t > 0 && M + cost < prev[(size_t) s];
                cur[(size_t) s] = e + (t == 0 ? 0.0 : change ? M + cost : prev[(size_t) s]);
                jump[(size_t) (t * S + s)] = change ? 1 : 0;
                if (cur[(size_t) s] < cur[(size_t) nm]) nm = s;
            }
            mj = nm;
            std::swap (prev, cur);
        }
        std::vector<Seg> seg;
        int s = mj, end = T - 1;
        for (int t = T; --t >= 0;)
        {
            if (t == 0)
                seg.push_back ({ 0, end, 0 });
            else if (jump[(size_t) (t * S + s)])
            {
                seg.push_back ({ t, end, 0 });
                end = t - 1;
                s = best[(size_t) t];
            }
        }
        std::reverse (seg.begin(), seg.end());
        auto centre = [&] (Seg& g)
        {
            std::vector<std::pair<float, float>> v;
            const int L = g.b - g.a + 1, m = std::min (8, L / 4);
            for (int t = g.a + m; t <= g.b - m; ++t) v.push_back ({ p[(size_t) (a + t)], 1.0f });
            g.m = weightedMedian (v);
        };
        for (auto& g : seg) centre (g);
        // adornos de paso y pedazos de la misma nota
        for (int turn = 0; turn < 200 && seg.size() > 1; ++turn)
        {
            bool done = false;
            for (size_t k = 0; k < seg.size() && ! done; ++k)
            {
                const auto g = seg[k];
                const int L = g.b - g.a + 1;
                if (L >= 22) continue;
                // un paso corto: o es muy breve, o la voz va resbalando de una nota a otra sin pararse
                const bool between = k > 0 && k + 1 < seg.size() && (g.m - seg[k - 1].m) * (seg[k + 1].m - g.m) > 0;
                float still = 1e9f;
                if (L >= 11)
                {
                    if (! between) continue;
                    for (int t = g.a; t + 6 <= g.b; ++t) still = std::min (still, std::abs (p[(size_t) (a + t + 6)] - p[(size_t) (a + t)]));
                    if (still < 0.35f || std::abs (p[(size_t) (a + g.b)] - p[(size_t) (a + g.a)]) < 1.0f) continue;
                }
                Seg* u = k > 0 ? &seg[k - 1] : nullptr;
                Seg* v = k + 1 < seg.size() ? &seg[k + 1] : nullptr;
                if (u != nullptr && v != nullptr && (g.m - u->m) * (v->m - g.m) > 0)
                {
                    const int m = g.a + (L >> 1);
                    u->b = m - 1;
                    v->a = m;
                }
                else
                {
                    Seg* o = u == nullptr ? v : v == nullptr ? u : std::abs (u->m - g.m) < std::abs (v->m - g.m) ? u : v;
                    if (o == u)
                        u->b = g.b;
                    else
                        v->a = g.a;
                    centre (*o);
                }
                seg.erase (seg.begin() + (long) k);
                done = true;
            }
            for (size_t k = 1; k < seg.size() && ! done; ++k)
                if (std::abs (seg[k].m - seg[k - 1].m) < 0.55f && dip (a + seg[k].a) < 5)
                {
                    seg[k - 1].b = seg[k].b;
                    seg.erase (seg.begin() + (long) k);
                    centre (seg[k - 1]);
                    done = true;
                }
            if (! done) break;
        }
        // la misma nota cantada otra vez: se separa donde la voz baja y vuelve a subir
        for (const auto& g : seg)
        {
            int ini = g.a;
            for (int t = g.a + 14; t <= g.b - 14; ++t)
            {
                const int i = a + t;
                if (t - ini < 14 || dip (i) < 6.5f) continue;
                bool mn = true;
                for (int q = -8; q <= 8 && mn; ++q)
                    if (em[(size_t) (i + q)] < em[(size_t) i]) mn = false;
                if (mn)
                {
                    add (a + ini, a + t - 1, true);
                    ini = t;
                }
            }
            add (a + ini, a + g.b, true);
        }
    };
    for (int i = 0; i < n;)
    {
        if (p[(size_t) i] <= 0)
        {
            ++i;
            continue;
        }
        int j = i;
        while (j + 1 < n && p[(size_t) j + 1] > 0) ++j;
        run (i, j);
        i = j + 1;
    }

    // la consonante que va pegada delante de cada nota
    const float faint = std::max (c.top - 46.0f, -78.0f);
    for (size_t k = 0; k < notes.size(); ++k)
    {
        auto& q = notes[k];
        const int mn = k > 0 ? notes[k - 1].f1 + 1 : 0;
        int f = q.f0;
        if (mn >= q.f0) continue;
        while (f - 1 >= mn && q.f0 - f < 50 && db[(size_t) f - 1] > faint) --f;
        if (f == mn && k > 0)
        {
            int m = mn;
            for (int i = mn; i < q.f0; ++i)
                if (db[(size_t) i] < db[(size_t) m]) m = i;
            f = db[(size_t) m] < c.top - 26 ? m : (mn + q.f0) / 2;
        }
        q.fc = f;
    }
    // soplos y ruidos sueltos: lo que suena y no es de ninguna nota
    const size_t sung = notes.size();
    const float quiet = std::max (c.top - 48.0f, -72.0f);
    for (size_t k = 0; k <= sung; ++k)
    {
        const int a = k > 0 ? notes[k - 1].f1 + 1 : 0, b = (k < sung ? notes[k].fc : n) - 1;
        int i = a;
        if (k > 0)
            while (i < b && db[(size_t) i] > quiet && db[(size_t) i + 1] < db[(size_t) i] + 0.7f) ++i; // la cola de la nota anterior es suya
        while (i <= b)
        {
            if (db[(size_t) i] < quiet)
            {
                ++i;
                continue;
            }
            int j = i;
            float mx = -200;
            while (j <= b && (db[(size_t) j] >= quiet || (j + 1 <= b && db[(size_t) j + 1] >= quiet)))
            {
                mx = std::max (mx, db[(size_t) j]);
                ++j;
            }
            if (j - i >= 10 && mx > quiet + 4) add (i, j - 1, false);
            i = j + 1;
        }
    }
    std::sort (notes.begin(), notes.end(), [] (const Note& a, const Note& b) { return a.f0 < b.f0; });
    // los soplos se dibujan a la altura de la nota cantada mas cercana
    for (size_t i = 0; i < notes.size(); ++i)
        if (! notes[i].pitched)
        {
            float cen = 60.0f;
            bool ok = false;
            for (size_t d = 1; d < notes.size() && ! ok; ++d)
            {
                if (i + d < notes.size() && notes[i + d].pitched)
                {
                    cen = notes[i + d].center;
                    ok = true;
                }
                else if (i >= d && notes[i - d].pitched)
                {
                    cen = notes[i - d].center;
                    ok = true;
                }
            }
            notes[i].center = cen;
        }
    return notes;
}

//==============================================================================
KeyGuess guessKey (const std::vector<Note>& notes)
{
    static const double major[12]{ 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 },
        minor[12]{ 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
    KeyGuess g;
    double cs = 0, sn = 0, h[12]{};
    int cnt = 0;
    auto weight = [] (const Note& q) { return std::min (1.2, q.len() / 200.0); };
    for (const auto& q : notes)
        if (q.pitched)
        {
            const double w = weight (q), a = 2 * pi * q.center;
            cs += w * std::cos (a);
            sn += w * std::sin (a);
            ++cnt;
        }
    if (cnt < 3) return g;
    const double base = std::atan2 (sn, cs) / (2 * pi);
    for (const auto& q : notes)
        if (q.pitched)
        {
            const double d = q.center - base;
            const int r = (int) std::lround (d);
            h[((r % 12) + 12) % 12] += weight (q) * (1 - std::abs (d - r));
        }
    auto corr = [&] (const double* prof, int k)
    {
        double ma = 0, mb = 0, s = 0, a = 0, b = 0;
        for (int i = 0; i < 12; ++i)
        {
            ma += h[i] / 12;
            mb += prof[i] / 12;
        }
        for (int i = 0; i < 12; ++i)
        {
            const double u = h[(i + k) % 12] - ma, v = prof[i] - mb;
            s += u * v;
            a += u * u;
            b += v * v;
        }
        return s / std::sqrt (a * b + 1e-12);
    };
    double r1 = -2, r2 = -2;
    for (int k = 0; k < 24; ++k)
    {
        const double r = corr (k < 12 ? major : minor, k % 12);
        if (r > r1)
        {
            r2 = r1;
            r1 = r;
            g.key = k % 12;
            g.minor = k >= 12;
        }
        else if (r > r2)
            r2 = r;
    }
    g.sure = (float) (lim ((r1 - r2) * 6 + 0.35, 0.05, 0.99) * lim (r1 * 1.3, 0.0, 1.0));
    return g;
}

//==============================================================================
Path pathOf (const Curve& c, const Note* q, int count)
{
    Path r;
    if (count <= 0) return r;
    r.a = q[0].f0;
    const int T = q[count - 1].f1 - r.a + 1;
    r.move.assign ((size_t) T, 0.0f);
    r.form.assign ((size_t) T, 0.0f);
    auto width = [&] (int k)
    { return std::min ({ 0.6 + 9.5 * (double) q[k].glide, 0.45 * q[k].len(), 0.45 * q[k + 1].len() }); }; // del paso entre k y k+1
    for (int k = 0; k < count; ++k)
    {
        const auto& u = q[k];
        const int L = u.len();
        const bool in = k > 0, ou = k + 1 < count;
        const double wi = in ? width (k - 1) : 0, wo = ou ? width (k) : 0;
        for (int t = 0; t < L; ++t)
        {
            double d = u.shift, f = u.formant, z = 1;
            if (in)
            {
                if (t < wi)
                {
                    const double m = 0.5 + 0.5 * ease ((t + 0.5) / wi);
                    d = m * d + (1 - m) * q[k - 1].shift;
                    f = m * f + (1 - m) * q[k - 1].formant;
                }
                z = std::min (z, ease ((t + 0.5) / (wi * 1.25)));
            }
            if (ou)
            {
                const double x = L - 0.5 - t;
                if (x < wo)
                {
                    const double m = 0.5 + 0.5 * ease (x / wo);
                    d = m * u.shift + (1 - m) * q[k + 1].shift;
                    f = m * u.formant + (1 - m) * q[k + 1].formant;
                }
                z = std::min (z, ease (x / (wo * 1.25)));
            }
            const float p = c.midi[(size_t) (u.f0 + t)], s = u.slow != nullptr && t < (int) u.slow->size() ? (*u.slow)[(size_t) t] : p;
            r.move[(size_t) (u.f0 - r.a + t)] = (float) (d + z * ((u.drift - 1) * (s - u.center) + (u.mod - 1) * (p - s)));
            r.form[(size_t) (u.f0 - r.a + t)] = (float) f;
        }
    }
    return r;
}

//==============================================================================
namespace
{
constexpr int TAPS = 24, PH = 256;
std::vector<float> makeSinc (double cut)
{
    std::vector<float> t ((size_t) ((PH + 1) * TAPS));
    auto bes = [] (double z)
    {
        double s = 1, u = 1;
        for (int k = 1; k < 24; ++k)
        {
            u *= (z / (2 * k)) * (z / (2 * k));
            s += u;
        }
        return s;
    };
    const double be = 7.5, b0 = bes (be);
    for (int f = 0; f <= PH; ++f)
    {
        double row[TAPS], s = 0;
        for (int k = 0; k < TAPS; ++k)
        {
            const double d = k - (TAPS / 2 - 1) - (double) f / PH, r = d / (TAPS / 2),
                         w = std::abs (r) < 1 ? bes (be * std::sqrt (1 - r * r)) / b0 : 0.0;
            row[k] = (std::abs (d) < 1e-9 ? cut : std::sin (pi * d * cut) / (pi * d)) * w;
            s += row[k];
        }
        for (int k = 0; k < TAPS; ++k) t[(size_t) (f * TAPS + k)] = (float) (row[k] / s);
    }
    return t;
}
const std::vector<float>& unitSinc()
{
    static const std::vector<float> t = makeSinc (1.0);
    return t;
}
void coefs (double frac, float* o)
{
    const auto& t = unitSinc();
    const double u = lim (frac, 0.0, 1.0) * PH;
    const int i = std::min (PH - 1, (int) u);
    const float z = (float) (u - i);
    const float* a = &t[(size_t) (i * TAPS)];
    const float* b = a + TAPS;
    for (int k = 0; k < TAPS; ++k) o[k] = a[k] * (1 - z) + b[k] * z;
}
}

const std::vector<float>& Renderer::sincTable (double cut)
{
    const int k = (int) std::lround (lim (cut, 0.2, 1.0) * 100);
    auto it = tables.find (k);
    if (it == tables.end()) it = tables.emplace (k, makeSinc (k / 100.0)).first;
    return it->second;
}

/* Marcas de periodo: una por ciclo de la voz y siempre en el mismo punto de la onda. Se siguen por parecido entre
   ciclos vecinos, desde el momento mas claro hacia los dos lados, y se alargan hasta donde la voz se apaga. */
static std::vector<double> epochs (const float* x, int N, const Curve& c, int a, int b, double limA, double limB)
{
    const int H = c.hop;
    const double sr = c.sr;
    const auto& p = c.midi;
    auto per = [&] (double t)
    {
        const double u = lim (t / H, (double) a, (double) b);
        const int i = a == b ? a : std::min (b - 1, (int) std::floor (u));
        return sr / hzOf (a == b ? p[(size_t) a] : p[(size_t) i] * (1 - (u - i)) + p[(size_t) i + 1] * (u - i));
    };
    int k0 = a;
    double mj = -1e9;
    for (int k = a; k <= b; ++k)
    {
        const double v = c.db[(size_t) k] + 25 * c.clear[(size_t) k] + (k - a < 3 || b - k < 3 ? -6 : 0);
        if (v > mj)
        {
            mj = v;
            k0 = k;
        }
    }
    const double T0 = per ((double) k0 * H);
    double m0 = (double) k0 * H, high = -1;
    for (int i = std::max (1, (int) std::lround (k0 * (double) H - 0.55 * T0));
         i <= std::min (N - 2, (int) std::lround (k0 * (double) H + 0.55 * T0)); ++i)
    {
        const double v = std::abs (x[i - 1] + 2.0 * x[i] + x[i + 1]);
        if (v > high)
        {
            high = v;
            m0 = i;
        }
    }
    struct Hit
    {
        double pos, cor, en;
        bool ok;
    };
    std::vector<double> v;
    auto look = [&] (double m, double T, int dir) -> Hit
    {
        const int ce = (int) std::lround (m), base = (int) std::lround (m + dir * T), h = (int) std::lround (T * 0.5),
                  r = std::max (3, (int) std::lround (T * 0.17)), w = 2 * h + 1;
        if (base - r - h < 0 || base + r + h >= N || ce - h < 0 || ce + h >= N) return { 0, 0, 0, false };
        const double er = dot (x + ce - h, x + ce - h, w);
        v.assign ((size_t) (2 * r + 1), 0.0);
        int best = 0;
        double en = 0, e = dot (x + base - r - h, x + base - r - h, w);
        for (int l = 0; l <= 2 * r; ++l)
        {
            const int q = base + l - r;
            if (l > 0) e = std::max (0.0, e + (double) x[q + h] * x[q + h] - (double) x[q - h - 1] * x[q - h - 1]);
            v[(size_t) l] = dot (x + ce - h, x + q - h, w) / std::sqrt (er * e + 1e-18) - 0.03 * (double) (l - r) * (l - r) / (r * r);
            if (v[(size_t) l] > v[(size_t) best])
            {
                best = l;
                en = e;
            }
        }
        double d = 0;
        if (best > 0 && best < 2 * r)
        {
            const double A = v[(size_t) best - 1], B = v[(size_t) best], C = v[(size_t) best + 1], den = A - 2 * B + C;
            if (den < 0) d = lim (0.5 * (A - C) / den, -0.5, 0.5);
        }
        return { base + best - r + d + (m - ce), v[(size_t) best], en / (er + 1e-18), true };
    };
    auto side = [&] (int dir)
    {
        std::vector<double> o;
        const double end = dir > 0 ? (b + 0.5) * H : (a - 0.5) * H;
        double m = m0;
        int extra = 0;
        for (;;)
        {
            const double T = per (m + dir * 0.5 * per (m));
            const auto r = look (m, T, dir);
            if (! r.ok) break;
            const bool outside = dir > 0 ? r.pos > end : r.pos < end;
            if (outside && (++extra > 5 || r.cor < 0.6 || r.en < 0.02 || r.pos < limA || r.pos > limB)) break;
            m = r.cor < 0.25 ? m + dir * T : r.pos;
            o.push_back (m);
        }
        return o;
    };
    auto L = side (-1), R = side (1);
    std::reverse (L.begin(), L.end());
    L.push_back (m0);
    L.insert (L.end(), R.begin(), R.end());
    return L;
}

//==============================================================================
void Renderer::setSource (std::shared_ptr<const Channels> audio, std::shared_ptr<const Curve> curve)
{
    src = std::move (audio);
    c = std::move (curve);
    runs.clear();
    plan.clear();
    tables.clear();
    out.clear();
    N = total = 0;
    if (src == nullptr || src->empty() || c == nullptr) return;
    N = total = (int) src->front().size();
    sr = c->sr;
    out = *src;
    mono = src->front();
    for (size_t k = 1; k < src->size(); ++k)
        for (int i = 0; i < N; ++i) mono[(size_t) i] += (*src)[k][(size_t) i];
    if (src->size() > 1)
        for (auto& v : mono) v /= (float) src->size();
}

Renderer::Run& Renderer::runOf (int a, int b)
{
    auto& r = runs[{ a, b }];
    r.used = ++stamp;
    if (! r.marks.empty()) return r;
    const auto& p = c->midi;
    int l = a - 1, q = b + 1;
    while (l >= 0 && p[(size_t) l] <= 0) --l;
    while (q < c->frames() && p[(size_t) q] <= 0) ++q;
    r.marks = epochs (mono.data(), N, *c, a, b, l < 0 ? 0.0 : (l + a) * 0.5 * c->hop, q >= c->frames() ? (double) N : (q + b) * 0.5 * c->hop);
    r.clean.assign (r.marks.size(), nullptr);
    return r;
}

/* Un ciclo de voz listo para recolocarlo a otro tono. Se separa lo que vibra (cuerdas vocales) de la boca que le da forma:
   la ventana se aplica a lo primero y la boca vuelve a sonar entera despues, asi el timbre no depende del tono nuevo.
   formant != 0 agranda o achica la boca sin tocar el tono. */
std::shared_ptr<const Renderer::Grain> Renderer::cleanGrain (Run& run, int m, double formant)
{
    if (formant == 0.0 && run.clean[(size_t) m] != nullptr) return run.clean[(size_t) m];
    const auto& mk = run.marks;
    const int n = (int) mk.size();
    const double s = mk[(size_t) m], Pl = m > 0 ? s - mk[(size_t) m - 1] : mk[1] - mk[0],
                 Pr = m < n - 1 ? mk[(size_t) m + 1] - s : s - mk[(size_t) m - 1], T = 0.5 * (Pl + Pr);
    const int P = (int) std::lround (sr / 1000.0) + 4, Q = P + 1, cen = (int) std::lround (s);
    const double mu = std::exp (-2 * pi * 232.0 / sr);
    // la forma de la boca en este momento
    const int hw = (int) std::lround (std::max (1.5 * T, 0.011 * sr)), W = 2 * hw + 1;
    std::vector<float> y ((size_t) W);
    auto at = [&] (int i) { return i >= 0 && i < N ? mono[(size_t) i] : 0.0f; };
    for (int i = 0; i < W; ++i)
    {
        const int k = cen - hw + i;
        y[(size_t) i] = (float) ((at (k) - mu * at (k - 1)) * (0.5 - 0.5 * std::cos (2 * pi * (i + 1) / (W + 1))));
    }
    std::vector<double> r ((size_t) P + 1), A ((size_t) P + 1, 0.0), t;
    const double f0 = sr / T, sf = std::max (55.0, f0 * lim (0.3 + (f0 - 180.0) / 150.0 * 0.25, 0.3, 0.55));
    for (int l = 0; l <= P; ++l)
    {
        const double g = 2 * pi * sf * l / sr;
        r[(size_t) l] = dot (y.data(), y.data() + l, W - l) * std::exp (-0.5 * g * g);
    }
    r[0] = r[0] * (1 + 2e-5) + 1e-9;
    A[0] = 1;
    double e = r[0];
    for (int i = 1; i <= P; ++i)
    {
        double k = r[(size_t) i];
        for (int j = 1; j < i; ++j) k += A[(size_t) j] * r[(size_t) (i - j)];
        k = -k / e;
        t = A;
        for (int j = 1; j < i; ++j) A[(size_t) j] = t[(size_t) j] + k * t[(size_t) (i - j)];
        A[(size_t) i] = k;
        e *= 1 - k * k;
    }
    std::vector<float> rev ((size_t) Q + 1);
    for (int k = 0; k <= Q; ++k)
        rev[(size_t) (Q - k)] = (float) ((k <= P ? A[(size_t) k] : 0.0) - (k > 0 ? mu * A[(size_t) k - 1] : 0.0)); // con el realce incluido, al reves
    const int left = (int) std::ceil (Pl), right = (int) std::ceil (Pr), ring = (int) std::lround (0.012 * sr), len = left + right + 1 + ring;
    auto g = std::make_shared<Grain>();
    g->left = left;
    std::vector<float> h;
    const double fi = std::pow (2.0, formant / 12.0);
    if (formant != 0.0)
    {
        const int R = (int) std::ceil (ring * std::max (1.0, fi)) + TAPS;
        std::vector<float> raw ((size_t) (R + Q), 0.0f);
        for (int i = 0; i < R; ++i) raw[(size_t) (Q + i)] = (i == 0 ? 1.0f : 0.0f) - dot (rev.data(), raw.data() + i, Q);
        const auto& tb = sincTable (std::min (1.0, 1.0 / fi));
        h.assign ((size_t) ring, 0.0f);
        for (int i = 0; i < ring; ++i)
        {
            const double u = i * fi;
            const int k0 = (int) std::floor (u), ph = (int) std::lround ((u - k0) * PH) * TAPS;
            double v = 0;
            for (int k = 0; k < TAPS; ++k)
            {
                const int j = k0 - (TAPS / 2 - 1) + k;
                if (j >= 0 && j < R) v += tb[(size_t) (ph + k)] * raw[(size_t) (Q + j)];
            }
            h[(size_t) i] = (float) (v * fi);
        }
        for (int i = ring * 2 / 3; i < ring; ++i) h[(size_t) i] *= (float) (0.5 + 0.5 * std::cos (pi * (i - ring * 2.0 / 3) / (ring / 3.0)));
        std::reverse (h.begin(), h.end());
    }
    std::vector<float> in ((size_t) (left + right + 1 + Q)), ex ((size_t) len + (size_t) ring, 0.0f), o ((size_t) (len + Q), 0.0f);
    for (const auto& ch : *src)
    {
        for (int i = 0; i < (int) in.size(); ++i)
        {
            const int k = cen - left - Q + i;
            in[(size_t) i] = k >= 0 && k < N ? ch[(size_t) k] : 0.0f;
        }
        std::fill (ex.begin(), ex.end(), 0.0f);
        for (int i = 0; i <= left + right; ++i)
        {
            const double u = cen - left + i - s, d = u < 0 ? u / Pl : u / Pr;
            if (std::abs (d) < 1) ex[(size_t) (ring + i)] = dot (rev.data(), in.data() + i, Q + 1) * (float) (0.5 + 0.5 * std::cos (pi * d));
        }
        std::vector<float> gr ((size_t) len);
        if (formant != 0.0)
            for (int i = 0; i < len; ++i) gr[(size_t) i] = dot (h.data(), ex.data() + i + 1, ring);
        else
        {
            std::fill (o.begin(), o.end(), 0.0f);
            for (int i = 0; i < len; ++i) o[(size_t) (Q + i)] = ex[(size_t) (ring + i)] - dot (rev.data(), o.data() + i, Q);
            std::copy (o.begin() + Q, o.end(), gr.begin());
        }
        const int fade = ring / 3;
        for (int i = 0; i < fade; ++i) gr[(size_t) (len - fade + i)] *= (float) (0.5 + 0.5 * std::cos (pi * (i + 1) / (fade + 1)));
        g->g.push_back (std::move (gr));
    }
    if (formant == 0.0) run.clean[(size_t) m] = g;
    return g;
}

//==============================================================================
// Un tramo ligado de la voz: notas i..j (indices de la lista), cuadros a..b
Renderer::PiecePtr Renderer::voice (const std::vector<Note>& notes, int i0, int i1, int a, int b, uint64_t key)
{
    const int H = c->hop;
    auto pc = std::make_shared<Piece>();
    pc->key = key;
    const auto& first = notes[(size_t) i0];
    const auto& last = notes[(size_t) i1];
    pc->hardIn = first.f0 > a;
    pc->hardOut = last.f1 < b;
    pc->con = first.sc (H);
    auto lin = [] (const Note& q) { return q.mute ? 0.0f : (float) std::pow (10.0, q.gainDb / 20.0); };
    pc->gIn = lin (first);
    pc->gOut = lin (last);
    pc->gAir = (float) std::pow (10.0, first.airDb / 20.0);
    const int ga = first.f0, gb = last.f1, T = gb - ga + 1;
    bool loud = false;
    for (int k = i0; k <= i1; ++k) loud = loud || lin (notes[(size_t) k]) != 1.0f;
    if (loud)
    {
        pc->gainFrame = ga;
        std::vector<float> g ((size_t) T);
        for (int k = i0; k <= i1; ++k)
            for (int f = notes[(size_t) k].f0; f <= notes[(size_t) k].f1; ++f) g[(size_t) (f - ga)] = lin (notes[(size_t) k]);
        pc->gain = g;
        for (int f = 0; f < T; ++f)
        {
            float s = 0;
            int t = 0;
            for (int r = -2; r <= 2; ++r)
                if (f + r >= 0 && f + r < T)
                {
                    s += g[(size_t) (f + r)];
                    ++t;
                }
            pc->gain[(size_t) f] = s / (float) t;
        }
    }

    // el recorrido del tono y del tiempo
    const auto path = pathOf (*c, &first, i1 - i0 + 1);
    bool changes = false;
    for (int f = 0; f < T && ! changes; ++f) changes = std::abs (path.move[(size_t) f]) > 0.004f || std::abs (path.form[(size_t) f]) > 0.01f;
    std::vector<std::pair<double, double>> an; // anclas toma -> salida
    for (int k = i0; k <= i1; ++k)
    {
        const auto& q = notes[(size_t) k];
        const double s0 = q.s0 (H), s1 = q.s1 (H), ls = s1 - s0, lt = q.t1 - q.t0;
        an.push_back ({ s0, q.t0 });
        // al estirar, el ataque despues de la consonante se queda como fue cantado
        if (k == i0 && std::abs (lt - ls) > 2 && ! pc->hardIn)
        {
            const double at = std::min ({ 0.04 * sr, 0.3 * ls, 0.3 * lt });
            an.push_back ({ s0 + at, q.t0 + at });
        }
        if (k == i1) an.push_back ({ s1, q.t1 });
    }
    const double d0 = std::round (an.front().second - an.front().first);
    bool rigid = true;
    for (auto& q : an)
        if (std::abs (q.second - q.first - d0) > 1.5) rigid = false;
    auto& run = runOf (a, b);
    const auto& all = run.marks;
    int m0 = 0, m1 = (int) all.size() - 1;
    if (pc->hardIn)
        while (m0 < m1 && all[(size_t) m0] < first.s0 (H)) ++m0;
    if (pc->hardOut)
        while (m1 > m0 && all[(size_t) m1] > last.s1 (H)) --m1;
    const int n = m1 - m0 + 1;
    auto hard = [&]
    {
        if (pc->hardIn) pc->L = (int) std::lround (first.t0);
        if (pc->hardOut) pc->R = (int) std::lround (last.t1);
    };
    if (n < 4 || (! changes && rigid))
    {
        const double Pi = n > 1 ? all[(size_t) m0 + 1] - all[(size_t) m0] : 100, Pf = n > 1 ? all[(size_t) m1] - all[(size_t) m1 - 1] : 100;
        pc->L = (int) std::lround (all[(size_t) m0] - Pi) + (int) d0;
        pc->R = (int) std::lround (all[(size_t) m1] + Pf) + (int) d0;
        pc->dI = pc->dO = -d0;
        hard();
        return pc;
    }
    pc->copy = false;
    const double* mk = all.data() + m0;
    const double Pi = mk[1] - mk[0], Pf = mk[n - 1] - mk[n - 2];
    auto seg = [&] (double u, bool back)
    {
        size_t k = 0;
        auto X = [&] (size_t i) { return back ? an[i].second : an[i].first; };
        auto Y = [&] (size_t i) { return back ? an[i].first : an[i].second; };
        if (u <= X (0)) return u - X (0) + Y (0);
        const size_t z = an.size() - 1;
        if (u >= X (z)) return u - X (z) + Y (z);
        while (k + 2 < an.size() && u > X (k + 1)) ++k;
        const double w = X (k + 1) - X (k);
        return w < 1e-9 ? Y (k + 1) : Y (k) + (u - X (k)) * (Y (k + 1) - Y (k)) / w;
    };
    auto fwd = [&] (double t) { return rigid ? t + d0 : seg (t, false); };
    auto inv = [&] (double t) { return rigid ? t - d0 : seg (t, true); };
    auto along = [&] (const std::vector<float>& v, double t)
    {
        const double u = lim (t / H - ga, 0.0, (double) T - 1);
        const int i = (int) u, j = std::min (T - 1, i + 1);
        return v[(size_t) i] + (float) (u - i) * (v[(size_t) j] - v[(size_t) i]);
    };
    std::vector<double> q{ fwd (mk[0]) };
    std::vector<int> jj{ 0 };
    std::vector<signed char> mix{ 0 };
    int ix = 0, jk = 0;
    for (;;)
    {
        const double at = q.back(), tau = inv (at);
        if (tau >= mk[n - 1] - 0.02 * Pf) break;
        while (ix < n - 2 && tau >= mk[ix + 1]) ++ix;
        while (ix > 0 && tau < mk[ix]) --ix;
        const double P0 = mk[ix + 1] - mk[ix], P1 = ix + 2 < n ? mk[ix + 2] - mk[ix + 1] : P0,
                     P = P0 + (P1 - P0) * lim ((tau - mk[ix]) / P0, 0.0, 1.0), next = at + P / std::pow (2.0, along (path.move, tau) / 12.0),
                     t2 = inv (next);
        int m = std::min (n - 1, jk + 1);
        signed char z = 0;
        double e = (t2 - mk[m]) / P;
        while (e > 0.62 && m < n - 1)
        {
            ++m;
            e = (t2 - mk[m]) / P;
            z = -1;
        }
        while (e < -0.62 && m > 0)
        {
            --m;
            e = (t2 - mk[m]) / P;
            z = 1;
        }
        jk = m;
        q.push_back (next);
        jj.push_back (m);
        mix.push_back (z);
    }
    const int G = (int) q.size(), jm = jj.back();
    const double Pt = jm < n - 1 ? mk[jm + 1] - mk[jm] : Pf;
    const int n0 = (int) std::ceil (q[0] - Pi), n1 = (int) std::floor (q.back() + Pt) + 1, len = n1 - n0;
    if (len < 8)
    {
        pc->copy = true;
        pc->L = (int) std::lround (mk[0] + d0);
        pc->R = pc->L;
        pc->dI = pc->dO = -d0;
        return pc;
    }
    pc->data.assign (src->size(), std::vector<float> ((size_t) len, 0.0f));
    float ci[TAPS];
    std::vector<float> tmp, buf;

    // --- cada ciclo a su sitio nuevo
    for (int k = 0; k < G; ++k)
    {
        const int m = jj[(size_t) k];
        const double s = mk[m], Pl = m > 0 ? s - mk[m - 1] : Pi, Pr = m < n - 1 ? mk[m + 1] - s : Pf,
                     Ql = k > 0 ? q[(size_t) k] - q[(size_t) k - 1] : Pi, Qr = k < G - 1 ? q[(size_t) k + 1] - q[(size_t) k] : Pt,
                     nor = std::min (1.0, (Ql + Qr) / (Pl + Pr));
        const double fo = std::round (along (path.form, s) * 20) / 20, mv = std::abs (along (path.move, s)),
                     edge = lim (std::min (k, G - 1 - k) / 3.0, 0.0, 1.0);
        const float lam = envelope * (float) (std::max (ease ((mv - 0.05) / 0.45), std::min (1.0, std::abs (fo) / 0.3)) *
                                              (fo != 0.0 ? std::max (edge, 0.34) : edge));
        const int o = mix[(size_t) k] != 0 && k > 0 && k < G - 1 ? lim (m + mix[(size_t) k], 0, n - 1) : m;
        for (int pass = 0; pass < (o != m ? 2 : 1); ++pass)
        {
            const int mm = pass == 0 ? m : o;
            const double ss = mk[mm], pl = mm > 0 ? ss - mk[mm - 1] : Pi, pr = mm < n - 1 ? mk[mm + 1] - ss : Pf;
            const float w0 = (float) (nor * (o != m ? 0.5 : 1.0));
            const int cen = (int) std::lround (ss), left = (int) std::ceil (pl), right = (int) std::ceil (pr);
            std::shared_ptr<const Grain> gr;
            if (lam > 0.001f) gr = cleanGrain (run, m0 + mm, fo);
            const int size = gr != nullptr ? (int) gr->g[0].size() : left + right + 1;
            const double pos = q[(size_t) k] + (cen - ss);
            const int ip = (int) std::floor (pos);
            const double fr = pos - ip; // el ciclo cae entre dos muestras
            const bool exact = fr < 1e-4 || fr > 1 - 1e-4;
            const int sh = fr > 0.5 && exact ? 1 : 0;
            if (! exact) coefs (1.0 - fr, ci);
            for (size_t h = 0; h < src->size(); ++h)
            {
                const float* x = (*src)[h].data();
                buf.assign ((size_t) (size + 2 * TAPS), 0.0f);
                float* bb = buf.data() + TAPS;
                if (lam < 0.999f)
                    for (int i = 0; i <= left + right; ++i)
                    {
                        const int z = cen - left + i;
                        const double u = z - ss, d = u < 0 ? u / pl : u / pr;
                        if (std::abs (d) < 1 && z >= 0 && z < N) bb[i] = x[z] * (float) (0.5 + 0.5 * std::cos (pi * d)) * (1 - lam);
                    }
                if (gr != nullptr)
                    for (int i = 0; i < size; ++i) bb[i] += lam * gr->g[h][(size_t) i];
                float* y = pc->data[h].data();
                const int base = ip - left - n0;
                if (exact)
                {
                    for (int i = std::max (0, -(base + sh)); i < size && base + sh + i < len; ++i) y[base + sh + i] += w0 * bb[i];
                }
                else
                    for (int i = std::max (-TAPS / 2, -base); i < size + TAPS / 2 && base + i < len; ++i)
                        y[base + i] += w0 * dot (ci, bb + i - TAPS / 2, TAPS);
            }
        }
    }
    // --- que cada momento quede igual de fuerte que en la toma, y con el mismo aire arriba
    {
        const int step = H / 2, F = len / step + 2, R = 5;
        const size_t C = src->size();
        const float share = 1.0f / (float) C;
        bool formed = false;
        for (float v : path.form) formed = formed || std::abs (v) > 0.01f;
        const int ra = (int) std::floor (inv (n0)) - 6 * step, rn = (int) std::ceil (inv (n1)) + 6 * step - ra;
        std::vector<float> ref ((size_t) std::max (1, rn));
        for (int i = 0; i < rn; ++i) ref[(size_t) i] = ra + i >= 0 && ra + i < N ? mono[(size_t) (ra + i)] : 0.0f;
        const int from = (int) Pi, to = len - (int) Pt;
        // ganancia que iguala lo hecho con la toma, mirando 25 ms a cada lado
        auto match = [&] (const std::vector<float>& made, double lo, double hi)
        {
            std::vector<float> e1 ((size_t) F), e2 ((size_t) F), g ((size_t) F, 1.0f);
            for (int f = 0; f < F; ++f)
            {
                const int ce = f * step, s = (int) std::lround (inv (n0 + ce)) - ra;
                double u = 0, v = 0;
                for (int k = -2 * step; k < 2 * step; k += 2)
                {
                    const double w = 0.5 + 0.5 * std::cos (pi * (k + 0.5) / (2 * step));
                    const int r = s + k, i = ce + k;
                    if (i < from || i >= to || r < 0 || r >= rn) continue; // solo donde estan los dos
                    u += w * ref[(size_t) r] * ref[(size_t) r];
                    v += w * made[(size_t) i] * made[(size_t) i];
                }
                e1[(size_t) f] = (float) u;
                e2[(size_t) f] = (float) v;
            }
            for (int f = 0; f < F; ++f)
            {
                double u = 1e-10, v = 1e-10;
                for (int k = -R; k <= R; ++k)
                    if (f + k >= 0 && f + k < F)
                    {
                        const double w = R + 1 - std::abs (k);
                        u += w * e1[(size_t) (f + k)];
                        v += w * e2[(size_t) (f + k)];
                    }
                g[(size_t) f] = (float) lim (std::sqrt (u / v), lo, hi);
            }
            return g;
        };
        const double full = 1.5 * Pi;
        // cuanto vale la correccion en la muestra i (en las orillas no se corrige)
        auto amount = [&] (const std::vector<float>& g, int i)
        {
            const double bo = std::min (1.0, std::min (i - Pi, len - Pt - i) / full);
            if (bo <= 0) return 0.0f;
            const int f = i / step;
            const float z = (float) (i - f * step) / (float) step;
            return (g[(size_t) f] + (g[(size_t) f + 1] - g[(size_t) f]) * z - 1) * (float) bo;
        };
        tmp.assign ((size_t) len, 0.0f);
        for (size_t h = 0; h < C; ++h)
            for (int i = 0; i < len; ++i) tmp[(size_t) i] += pc->data[h][(size_t) i] * share;
        const auto all = match (tmp, formed ? 0.4 : 0.7, formed ? 2.5 : 1.6);
        for (auto& y : pc->data)
            for (int i = 0; i < len; ++i) y[(size_t) i] *= 1 + amount (all, i);
        if (! formed)
        {
            // al recolocar los ciclos, el soplo de la voz pierde un poco de brillo: aqui se le devuelve
            auto air = [this] (std::vector<float>& v)
            {
                const double w = 2 * pi * 4500.0 / sr, cw = std::cos (w), al = std::sin (w) / 1.4142135, a0 = 1 + al;
                const double b0 = (1 + cw) / 2 / a0, b1 = -2 * b0, a1 = -2 * cw / a0, a2 = (1 - al) / a0;
                double z1 = 0, z2 = 0;
                for (auto& q : v)
                {
                    const double x = q + 1e-20, y = b0 * x + z1;
                    z1 = b1 * x - a1 * y + z2;
                    z2 = b0 * x - a2 * y;
                    q = (float) y;
                }
            };
            tmp.assign ((size_t) len, 0.0f);
            for (size_t h = 0; h < C; ++h)
                for (int i = 0; i < len; ++i) tmp[(size_t) i] += pc->data[h][(size_t) i] * share;
            air (tmp);
            air (ref);
            const auto top = match (tmp, 0.8, 1.5);
            for (auto& y : pc->data)
            {
                tmp = y;
                air (tmp);
                for (int i = 0; i < len; ++i) y[(size_t) i] += tmp[(size_t) i] * amount (top, i);
            }
        }
    }
    // --- orillas: la onda original entra y sale en fase con el primer y el ultimo ciclo
    pc->dI = mk[0] - q[0];
    pc->dO = mk[jm] - q.back();
    auto shore = [&] (double d, int from, int to, double ce, double W)
    {
        from = std::max (from, n0);
        to = std::min (to, n1 - 1);
        const int cnt = to - from + 1;
        if (cnt <= 0) return;
        tmp.assign ((size_t) cnt, 0.0f);
        for (size_t h = 0; h < src->size(); ++h)
        {
            copyTo (tmp.data(), (*src)[h].data(), cnt, from + d);
            for (int i = 0; i < cnt; ++i)
                pc->data[h][(size_t) (from + i - n0)] +=
                    tmp[(size_t) i] * (float) (0.5 - 0.5 * std::cos (pi * std::min (1.0, std::abs (from + i - ce) / W)));
        }
    };
    if (! pc->hardIn) shore (pc->dI, n0, (int) std::floor (q[0]), q[0], Pi);
    if (! pc->hardOut) shore (pc->dO, (int) std::ceil (q.back()), n1 - 1, q.back(), Pt);
    if (loud)
        for (auto& y : pc->data)
            for (int i = 0; i < len; ++i) y[(size_t) i] *= along (pc->gain, inv (n0 + i));
    pc->L = n0;
    pc->R = n1;
    // corte a proposito: fundido corto en la orilla cortada
    auto trim = [&] (int from, int to)
    {
        for (auto& y : pc->data)
        {
            y.erase (y.begin() + std::min (len, to - n0), y.end());
            y.erase (y.begin(), y.begin() + std::max (0, from - n0));
        }
        pc->L = std::max (n0, from);
        pc->R = std::min (n1, to);
    };
    if (pc->hardIn || pc->hardOut)
    {
        trim (pc->hardIn ? (int) std::lround (first.t0) : n0, pc->hardOut ? (int) std::lround (last.t1) : n1);
        const int sz = pc->R - pc->L, fa = std::min (sz / 3, (int) (0.010 * sr));
        for (auto& y : pc->data)
            for (int i = 0; i < fa; ++i)
            {
                const float w = (float) ease ((i + 0.5) / fa);
                if (pc->hardIn) y[(size_t) i] *= w;
                if (pc->hardOut) y[(size_t) (sz - 1 - i)] *= w;
            }
        if (pc->hardIn) pc->dI = inv (pc->L) - pc->L;
        if (pc->hardOut) pc->dO = inv (pc->R) - pc->R;
    }
    return pc;
}

// Un soplo, una consonante suelta o un golpe: viaja entero; si cambia de largo se estira la cola y no el ataque
Renderer::PiecePtr Renderer::loose (const Note& q, uint64_t key)
{
    const int H = c->hop;
    auto pc = std::make_shared<Piece>();
    pc->key = key;
    const double s0 = std::max (0.0, std::round (q.s0 (H))), s1 = std::min ((double) N, std::round (q.s1 (H))), ls = s1 - s0,
                 lt = std::max (8.0, std::round (q.t1 - q.t0));
    const int X = std::min ((int) (0.0025 * sr), (int) (lt / 4)), L = (int) std::lround (q.t0), R = L + (int) lt;
    const float g = q.mute ? 0.0f : (float) std::pow (10.0, q.gainDb / 20.0);
    pc->gIn = pc->gOut = pc->gAir = 1.0f;
    pc->con = s0;
    pc->L = L - X;
    pc->R = R + X;
    pc->dI = s0 - L;
    pc->dO = s1 - R;
    const bool same = std::abs (lt - ls) < 2 && q.shift == 0.0f;
    if (same) pc->dO = pc->dI;
    if (same && g == 1.0f) return pc;
    pc->copy = false;
    const int len = pc->R - pc->L;
    for (const auto& ch : *src)
    {
        std::vector<float> y ((size_t) len, 0.0f);
        const float* x = ch.data();
        auto rd = [&] (int k) { return k >= 0 && k < N ? x[k] : 0.0f; };
        if (same)
            for (int i = 0; i < len; ++i) y[(size_t) i] = rd ((int) (pc->L + i + pc->dI));
        else
        {
            const double ratio = std::pow (2.0, q.shift / 12.0);
            const int body = (int) std::lround ((lt + 2 * X) * ratio);
            std::vector<float> w ((size_t) body);
            const int head = (int) std::min ({ 0.06 * sr * std::min (1.0, ratio), 0.4 * body, 0.4 * (ls + 2 * X) });
            for (int i = 0; i < head; ++i) w[(size_t) i] = rd ((int) s0 - X + i);
            stretch (w.data() + head, x, s0 - X + head, s1 + X, body - head);
            if (q.shift == 0.0f)
                std::copy (w.begin(), w.begin() + std::min (len, body), y.begin());
            else
            {
                const auto& tb = sincTable (std::min (1.0, 1.0 / ratio));
                for (int i = 0; i < len; ++i)
                {
                    const double u = i * ratio;
                    const int k0 = (int) std::floor (u), ph = (int) std::lround ((u - k0) * PH) * TAPS;
                    float v = 0;
                    for (int k = 0; k < TAPS; ++k)
                    {
                        const int j = k0 - (TAPS / 2 - 1) + k;
                        if (j >= 0 && j < body) v += tb[(size_t) (ph + k)] * w[(size_t) j];
                    }
                    y[(size_t) i] = v;
                }
            }
        }
        if (g != 1.0f)
        {
            const int fa = std::min (len / 4, (int) (0.005 * sr));
            for (int i = 0; i < len; ++i)
            {
                const float e = (float) ease (std::min (i, len - 1 - i) / (double) std::max (1, fa));
                y[(size_t) i] *= 1 + (g - 1) * e;
            }
        }
        pc->data.push_back (std::move (y));
    }
    return pc;
}

//==============================================================================
// dst[i] = x[from + i]; 'from' puede caer entre dos muestras
void Renderer::copyTo (float* dst, const float* x, int count, double from) const
{
    const int t = (int) std::floor (from + 1e-6);
    const double f = from - t;
    if (f < 1e-5)
    {
        for (int i = 0; i < count; ++i)
        {
            const int k = t + i;
            dst[i] = k >= 0 && k < N ? x[k] : 0.0f;
        }
        return;
    }
    float ci[TAPS];
    coefs (f, ci);
    for (int i = 0; i < count; ++i)
    {
        const int b = t + i - (TAPS / 2 - 1);
        if (b >= 0 && b + TAPS <= N)
            dst[i] = dot (ci, x + b, TAPS);
        else
        {
            float v = 0;
            for (int k = 0; k < TAPS; ++k)
                if (b + k >= 0 && b + k < N) v += ci[k] * x[b + k];
            dst[i] = v;
        }
    }
}

// ruido o silencio a otra duracion: solapa pedazos que se parecen
void Renderer::stretch (float* dst, const float* x, double sa, double sb, int Ld) const
{
    if (Ld <= 0) return;
    const double Ls = sb - sa;
    const int a = (int) std::lround (sa);
    auto rd = [&] (int k) { return k >= 0 && k < N ? x[k] : 0.0f; };
    if (Ls < 4)
    {
        std::fill (dst, dst + Ld, 0.0f);
        return;
    }
    const int W = std::min ((int) (0.024 * sr), (int) (std::min ((double) Ld, Ls) / 2));
    if (W < 32)
    {
        for (int i = 0; i < Ld; ++i) dst[i] = rd (a + (int) (i * Ls / Ld));
        return;
    }
    const int hop = W / 2, r = std::min ((int) (0.005 * sr), hop);
    int prev = a;
    for (int p = 0; p < Ld + hop; p += hop)
    {
        int o = a + (int) std::lround ((Ls - W) * std::min (1.0, p / (double) std::max (1, Ld - W)));
        if (p > 0 && p + W < Ld)
        {
            double mj = -1e30;
            int best = o;
            for (int l = -r; l <= r; l += 2)
            {
                double s = 0;
                for (int k = 0; k < hop; k += 4) s += (double) rd (prev + hop + k) * rd (o + l + k);
                if (s > mj)
                {
                    mj = s;
                    best = o + l;
                }
            }
            o = best;
        }
        else if (p + W >= Ld)
            o = (int) std::lround (sb) - (Ld - p);
        const bool lastOne = p + W >= Ld;
        for (int k = 0; k < W && p + k < Ld; ++k)
        {
            const float w = (p == 0 && k < hop) || (lastOne && k >= hop) ? 1.0f : (float) (0.5 - 0.5 * std::cos (pi * (k + 0.5) / hop));
            const float v = rd (o + k) * w;
            dst[p + k] = (k < hop && p > 0 ? dst[p + k] : 0.0f) + v;
        }
        prev = o;
        if (lastOne) break;
    }
}

// Donde pasar de una version a otra de lo mismo: el sitio donde menos se diferencian (o donde no suena nada)
struct Splice
{ int at = 0, len = 0; };
template <typename Diff> static Splice bestSplice (int n, double sr, Diff diff)
{
    const int st = std::max (1, (int) (0.0004 * sr)), m = n / st;
    Splice r{ 0, n };
    if (m < 3) return r;
    std::vector<double> acc ((size_t) m + 1, 0.0);
    for (int u = 0; u < m; ++u)
    {
        double s = 0;
        for (int i = u * st; i < (u + 1) * st; ++i)
        {
            const double e = diff (i);
            s += e * e;
        }
        acc[(size_t) u + 1] = acc[(size_t) u] + s;
    }
    double mj = 1e30;
    for (double ms : { 10.0, 5.0, 2.5 })
    {
        const int w = (int) (ms * 0.001 * sr / st);
        if (w < 2 || w > m) continue;
        for (int u = 0; u + w <= m; ++u)
        {
            const double e = (acc[(size_t) (u + w)] - acc[(size_t) u]) * (ms < 4 ? 1.25 : 1.0) + 1e-9 * w;
            if (e < mj)
            {
                mj = e;
                r = { u * st, w * st };
            }
        }
    }
    return r;
}

// Lo que hay entre dos pedazos (consonantes, aire, silencio): pasa del desfase d1 al d2 sin que se note
void Renderer::gap (int a, int b, double d1, double d2, const Piece* prev, const Piece* next)
{
    a = std::max (0, a);
    b = std::min (b, total);
    if (b <= a) return;
    const int H = c->hop, Ld = b - a;
    const double s1 = a + d1, s2 = b + d2, Ls = s2 - s1;
    const size_t C = src->size();
    const double con = next != nullptr ? lim (next->con, s1, std::max (s1, s2)) : s2;
    int quietOut = a + Ld / 2; // donde cambia de duenio el volumen
    // el momento mas callado antes de la consonante
    {
        const int fa = std::max (0, (int) std::ceil (s1 / H)), fb = std::min (c->frames() - 1, (int) std::floor (con / H));
        int m = -1;
        for (int k = fa; k <= fb; ++k)
            if (m < 0 || c->db[(size_t) k] < c->db[(size_t) m]) m = k;
        if (m >= 0) quietOut = lim ((int) (m * (double) H - (std::abs (Ls - Ld) < 1 ? d1 : d2)), a, b);
    }
    std::vector<float> t1, t2;
    if (std::abs (d1 - d2) < 1e-6)
    {
        for (size_t h = 0; h < C; ++h) copyTo (out[h].data() + a, (*src)[h].data(), Ld, s1);
    }
    else if (Ls < 4)
    {
        for (auto& o : out) std::fill (o.begin() + a, o.begin() + b, 0.0f); // hueco nuevo: silencio
    }
    else if (std::abs (Ld - Ls) <= 0.008 * sr)
    {
        // desfase de menos de un ciclo: se cambia donde los dos se parecen mas o donde no suena nada
        const float* x = mono.data();
        const int o1 = (int) std::lround (d1), o2 = (int) std::lround (d2);
        auto rd = [&] (int k) { return k >= 0 && k < N ? x[k] : 0.0f; };
        const auto sp = bestSplice (Ld, sr, [&] (int i) { return rd (a + i + o1) - rd (a + i + o2); });
        const int best = a + sp.at, cr = std::max (1, sp.len);
        t1.resize ((size_t) cr);
        t2.resize ((size_t) cr);
        for (size_t h = 0; h < C; ++h)
        {
            const float* s = (*src)[h].data();
            float* o = out[h].data();
            copyTo (o + a, s, best - a, s1);
            copyTo (o + best + cr, s, b - best - cr, best + cr + d2);
            copyTo (t1.data(), s, cr, best + d1);
            copyTo (t2.data(), s, cr, best + d2);
            for (int i = 0; i < cr; ++i)
            {
                const float w = (float) ease ((i + 0.5) / cr);
                o[best + i] = t1[(size_t) i] * (1 - w) + t2[(size_t) i] * w;
            }
        }
    }
    else
    {
        // la consonante viaja entera con su nota; lo demas se estira o se encoge
        const double tail = std::min (0.03 * sr, std::max (0.0, con - s1) * 0.4);
        int r1 = (int) tail, r2 = std::max (0, (int) std::lround (s2 - con));
        const int room = std::max (0, Ld - (int) std::min (0.01 * sr, Ls * 0.2));
        if (r1 + r2 > room)
        {
            const double k = room / (double) std::max (1, r1 + r2);
            r1 = (int) (r1 * k);
            r2 = (int) (r2 * k);
        }
        for (size_t h = 0; h < C; ++h)
        {
            const float* s = (*src)[h].data();
            float* o = out[h].data();
            copyTo (o + a, s, r1, s1);
            copyTo (o + b - r2, s, r2, s2 - r2);
            stretch (o + a + r1, s, s1 + r1, s2 - r2, Ld - r1 - r2);
        }
    }
    // volumen: la cola es de la nota anterior y la consonante de la siguiente
    const float g1 = prev != nullptr ? prev->gOut : 1.0f, g2 = next != nullptr ? next->gIn : 1.0f,
                ga = next != nullptr ? next->gIn * next->gAir : 1.0f;
    if (g1 != 1.0f || g2 != 1.0f || ga != 1.0f)
    {
        const int cs = lim ((int) std::lround (con - d2), a, b), r = std::max (1, (int) (0.006 * sr));
        quietOut = std::min (quietOut, cs);
        for (int i = a; i < b; ++i)
        {
            const float mid = 1.0f, wq = (float) ease ((i - quietOut + r) / (2.0 * r)), wc = (float) ease ((i - cs + r) / (2.0 * r)),
                        we = (float) ease ((i - (b - r)) / (double) r);
            float g = g1 + (mid - g1) * wq;
            g += (ga - g) * wc;
            g += (g2 - g) * we * (next != nullptr ? 1.0f : 0.0f);
            for (auto& o : out) o[(size_t) i] *= g;
        }
    }
}

Renderer::Change Renderer::assemble (const std::vector<PiecePtr>& now, bool first)
{
    const int n = (int) now.size(), v = (int) plan.size();
    int i = 0, j = 0;
    while (i < n && i < v && now[(size_t) i]->key == plan[(size_t) i]->key) ++i;
    while (j < n - i && j < v - i && now[(size_t) (n - 1 - j)]->key == plan[(size_t) (v - 1 - j)]->key) ++j;
    if (! first && i == n && n == v) return {};
    int size = N;
    if (n > 0)
    {
        const auto& u = *now.back();
        const int e = u.R + std::max (0, N - (int) std::lround (u.R + u.dO));
        if (e > N + (int) (0.01 * sr)) size = e;
    }
    bool resized = size != total;
    total = size;
    if (resized)
    {
        for (auto& o : out) o.resize ((size_t) total, 0.0f);
        j = 0;
    }
    const int A = i > 0 ? (now[(size_t) i - 1]->L + now[(size_t) i - 1]->R) / 2 : 0,
              B = j > 0 ? (now[(size_t) (n - j)]->L + now[(size_t) (n - j)]->R) / 2 : total;
    const int from = lim (A, 0, total), to = lim (B, from, total);
    const size_t C = src->size();
    int pos = i > 0 ? from : 0;
    double d = 0;
    const Piece* before = nullptr;
    Channels old (C);
    for (int k = std::max (0, i - 1); k <= n - j; ++k)
    {
        const Piece* g = k < n ? now[(size_t) k].get() : nullptr;
        const bool lead = i > 0 && k == i - 1;
        if (! lead)
        {
            const bool tail = g == nullptr;
            const int L = tail ? total : g->L;
            double d2 = tail ? 0.0 : g->dI;
            if (tail && (std::abs (d) > 0.01 * sr || total != N)) d2 = d;
            if (L > pos) gap (pos, tail ? L : std::min (L, total), d, d2, before, g);
        }
        if (g == nullptr) break;
        const int s0 = std::max (lead ? from : g->L, 0), s1 = std::min ({ g->R, total, j > 0 && k == n - j ? std::max (to, g->L) : total });
        if (s1 <= s0)
        {
            pos = std::max (pos, std::min (g->R, total));
            before = g;
            d = g->dO;
            continue;
        }
        const int ov = lead ? 0 : std::max (0, std::min (pos, s1) - s0);
        const bool twin = ov > 0 && g->copy && before != nullptr && before->copy && std::abs (before->dO - g->dI) < 1e-6;
        for (size_t h = 0; h < C; ++h)
        {
            float* o = out[h].data();
            if (ov > 0 && ! twin) old[h].assign (o + s0, o + s0 + ov);
            if (g->copy)
            {
                copyTo (o + s0, (*src)[h].data(), s1 - s0, s0 + g->dI);
                if (! g->gain.empty())
                {
                    const int H = c->hop, T = (int) g->gain.size();
                    for (int s = s0; s < s1; ++s)
                    {
                        const double u = lim ((s + g->dI) / H - g->gainFrame, 0.0, (double) T - 1);
                        const int f = (int) u;
                        o[s] *= g->gain[(size_t) f] + (float) (u - f) * (g->gain[(size_t) std::min (T - 1, f + 1)] - g->gain[(size_t) f]);
                    }
                }
                if (g->hardIn || g->hardOut)
                {
                    const int fa = std::min ((g->R - g->L) / 3, (int) (0.010 * sr));
                    for (int s = s0; s < s1; ++s)
                    {
                        if (g->hardIn && s - g->L < fa) o[s] *= (float) ease ((s - g->L + 0.5) / fa);
                        if (g->hardOut && g->R - 1 - s < fa) o[s] *= (float) ease ((g->R - s - 0.5) / fa);
                    }
                }
            }
            else
                std::copy (g->data[h].begin() + (s0 - g->L), g->data[h].begin() + (s1 - g->L), o + s0);
        }
        if (ov > 0 && ! twin)
        {
            const auto sp = bestSplice (ov, sr,
                                        [&] (int i)
                                        {
                                            float e = 0;
                                            for (size_t h = 0; h < C; ++h) e += old[h][(size_t) i] - out[h][(size_t) (s0 + i)];
                                            return e;
                                        });
            for (size_t h = 0; h < C; ++h)
                for (int s = 0; s < sp.at + sp.len; ++s)
                {
                    const float w = s < sp.at ? 0.0f : (float) ease ((s - sp.at + 0.5) / sp.len);
                    float& o = out[h][(size_t) (s0 + s)];
                    o = old[h][(size_t) s] * (1 - w) + o * w;
                }
        }
        pos = std::max (pos, std::min (g->R, total));
        d = g->dO;
        before = g;
    }
    plan = now;
    Change r;
    r.a = from;
    r.b = resized ? total : to;
    return r;
}

Renderer::Change Renderer::apply (const std::vector<Note>& notes, const std::atomic<bool>* cancel, std::atomic<float>* progress)
{
    if (src == nullptr || c == nullptr || N == 0) return {};
    const auto& p = c->midi;
    const int F = c->frames();
    std::vector<PiecePtr> now;
    std::map<uint64_t, PiecePtr> known;
    for (auto& q : plan) known[q->key] = q;
    const int n = (int) notes.size();
    for (int i = 0; i < n;)
    {
        if (cancel != nullptr && cancel->load())
        {
            Change r;
            r.cancelled = true;
            return r;
        }
        if (progress != nullptr) progress->store ((float) i / (float) std::max (1, n));
        const auto& q = notes[(size_t) i];
        Hash h;
        int j = i;
        auto put = [&] (const Note& u)
        {
            h.i ((uint64_t) u.f0);
            h.i ((uint64_t) u.f1);
            h.i ((uint64_t) u.fc);
            h.f (u.t0);
            h.f (u.t1);
            h.f (u.shift);
            h.f (u.mod);
            h.f (u.drift);
            h.f (u.glide);
            h.f (u.formant);
            h.f (u.gainDb);
            h.f (u.airDb);
            h.i (u.mute ? 1u : 0u);
            h.i ((uint64_t) std::llround (u.t0));
            h.i ((uint64_t) std::llround (u.t1));
        };
        if (! q.pitched || q.f0 < 0 || q.f1 >= F)
        {
            put (q);
            h.i (77);
            auto it = known.find (h.h);
            if (q.f0 >= 0 && q.f1 < F) now.push_back (it != known.end() ? it->second : loose (q, h.h));
            ++i;
            continue;
        }
        while (j + 1 < n && linked (notes[(size_t) j], notes[(size_t) j + 1]) &&
               ! (notes[(size_t) j].cut && notes[(size_t) j + 1].t0 > notes[(size_t) j].t1 + 1))
            ++j;
        int a = q.f0, b = notes[(size_t) j].f1;
        while (a > 0 && p[(size_t) a - 1] > 0) --a;
        while (b + 1 < F && p[(size_t) b + 1] > 0) ++b;
        for (int k = i; k <= j; ++k) put (notes[(size_t) k]);
        h.i ((uint64_t) a);
        h.i ((uint64_t) b);
        auto it = known.find (h.h);
        now.push_back (it != known.end() ? it->second : voice (notes, i, j, a, b, h.h));
        i = j + 1;
    }
    const auto r = assemble (now, plan.empty());
    // los granos guardados ocupan memoria: se quedan los de las frases que se tocaron hace poco
    size_t keep = 0;
    std::vector<std::pair<int, Run*>> order;
    for (auto& q : runs) order.push_back ({ q.second.used, &q.second });
    std::sort (order.begin(), order.end(), [] (auto& u, auto& w) { return u.first > w.first; });
    for (auto& q : order)
    {
        size_t s = 0;
        for (auto& g : q.second->clean)
            if (g != nullptr) s += g->g.size() * g->g[0].size() * sizeof (float);
        keep += s;
        if (keep > 64u * 1024u * 1024u && s > 0)
        {
            std::fill (q.second->clean.begin(), q.second->clean.end(), nullptr);
            keep -= s;
        }
    }
    if (progress != nullptr) progress->store (1.0f);
    return r;
}

//==============================================================================
double Timeline::shortest (const Note& q, const Curve& c) { return std::max (0.02 * c.sr, 0.25 * q.len() * c.hop); }

namespace
{
bool joined (const Note& a, const Note& b) { return linked (a, b) && ! a.cut; }
// hasta donde puede llegar por la izquierda el inicio de la nota i (y por la derecha el final), segun sus vecinas
double floorOf (const std::vector<Note>& v, int i, const Curve& c)
{
    const auto& q = v[(size_t) i];
    const double con = (q.f0 - q.fc) * (double) c.hop;
    if (i == 0) return std::min (con, q.t0);
    const auto& u = v[(size_t) i - 1];
    if (joined (u, q)) return u.t0 + Timeline::shortest (u, c);
    return std::min (q.t0, u.t1 + std::min (con, 0.05 * c.sr) + (q.pitched && u.pitched && ! linked (u, q) ? 0.004 * c.sr : 0.0));
}
double ceilOf (const std::vector<Note>& v, int i, const Curve& c)
{
    const auto& q = v[(size_t) i];
    if (i + 1 >= (int) v.size()) return std::max (q.t1, (double) c.n) + 60.0 * c.sr;
    const auto& u = v[(size_t) i + 1];
    if (joined (q, u)) return u.t1 - Timeline::shortest (u, c);
    const double con = (u.f0 - u.fc) * (double) c.hop;
    return std::max (q.t1, u.t0 - std::min (con, 0.05 * c.sr) - (q.pitched && u.pitched && ! linked (q, u) ? 0.004 * c.sr : 0.0));
}
}

std::vector<Note> Timeline::move (const std::vector<Note>& base, const std::vector<int>& sel, double delta, const Curve& c)
{
    auto v = base;
    std::vector<char> on (v.size(), 0);
    for (int i : sel)
        if (i >= 0 && i < (int) v.size()) on[(size_t) i] = 1;
    const int n = (int) v.size();
    double lo = -1e15, hi = 1e15;
    for (int i = 0; i < n; ++i)
        if (on[(size_t) i])
        {
            if (i == 0 || ! on[(size_t) i - 1]) lo = std::max (lo, floorOf (base, i, c) - base[(size_t) i].t0);
            if (i + 1 >= n || ! on[(size_t) i + 1]) hi = std::min (hi, ceilOf (base, i, c) - base[(size_t) i].t1);
        }
    delta = lim (delta, std::min (0.0, lo), std::max (0.0, hi));
    for (int i = 0; i < n; ++i)
        if (on[(size_t) i])
        {
            v[(size_t) i].t0 = base[(size_t) i].t0 + delta;
            v[(size_t) i].t1 = base[(size_t) i].t1 + delta;
            if (i > 0 && ! on[(size_t) i - 1] && joined (base[(size_t) i - 1], base[(size_t) i])) v[(size_t) i - 1].t1 = v[(size_t) i].t0;
            if (i + 1 < n && ! on[(size_t) i + 1] && joined (base[(size_t) i], base[(size_t) i + 1])) v[(size_t) i + 1].t0 = v[(size_t) i].t1;
        }
    return v;
}

std::vector<Note> Timeline::edge (const std::vector<Note>& base, int i, bool right, double pos, const Curve& c)
{
    auto v = base;
    const int n = (int) v.size();
    if (i < 0 || i >= n) return v;
    auto& q = v[(size_t) i];
    const double mn = shortest (q, c), mx = 4.0 * q.len() * c.hop;
    if (right)
    {
        q.t1 = lim (pos, q.t0 + mn, std::max (q.t0 + mn, std::min (q.t0 + mx, ceilOf (base, i, c))));
        if (i + 1 < n && joined (base[(size_t) i], base[(size_t) i + 1])) v[(size_t) i + 1].t0 = q.t1;
    }
    else
    {
        q.t0 = lim (pos, std::min (q.t1 - mn, std::max (q.t1 - mx, floorOf (base, i, c))), q.t1 - mn);
        if (i > 0 && joined (base[(size_t) i - 1], base[(size_t) i])) v[(size_t) i - 1].t1 = q.t0;
    }
    return v;
}

std::vector<Note> Timeline::quantize (const std::vector<Note>& base, const std::vector<int>& sel, double grid, double origin, float amount,
                                      const Curve& c)
{
    auto v = base;
    if (grid < 1) return v;
    std::vector<char> on (v.size(), 0);
    for (int i : sel)
        if (i >= 0 && i < (int) v.size()) on[(size_t) i] = 1;
    const int n = (int) v.size();
    for (int i = 0; i < n; ++i)
    {
        if (! on[(size_t) i]) continue;
        auto& q = v[(size_t) i];
        const double host = origin + base[(size_t) i].t0, want = base[(size_t) i].t0 + (std::round (host / grid) * grid - host) * amount,
                     len = base[(size_t) i].t1 - base[(size_t) i].t0;
        const bool tied = i > 0 && joined (v[(size_t) i - 1], q), next = i + 1 < n && joined (q, v[(size_t) i + 1]);
        double lo = i == 0 ? std::min (q.t0, (q.f0 - q.fc) * (double) c.hop)
                    : tied ? v[(size_t) i - 1].t0 + shortest (v[(size_t) i - 1], c)
                           : v[(size_t) i - 1].t1 + (q.pitched ? 0.004 * c.sr : 0.0);
        const double end =
            i + 1 < n ? (next ? v[(size_t) i + 1].t1 - shortest (v[(size_t) i + 1], c) : std::max (v[(size_t) i + 1].t0 - 0.004 * c.sr, q.t1)) : 1e15;
        q.t0 = lim (want, lo, std::max (lo, end - shortest (q, c)));
        if (tied) v[(size_t) i - 1].t1 = q.t0;
        if (next)
            q.t1 = v[(size_t) i + 1].t0 = lim (q.t0 + len, q.t0 + shortest (q, c), std::max (q.t0 + shortest (q, c), end));
        else
            q.t1 = lim (q.t0 + len, q.t0 + shortest (q, c), std::max (q.t0 + shortest (q, c), end));
    }
    return v;
}
} // namespace ned
