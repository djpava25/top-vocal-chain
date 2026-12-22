#include "VoiceEar.h"
#include <cstring>
#include <numeric>

namespace ear
{
namespace
{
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

std::vector<Note> segment (const Curve& c)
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
/* Marcas de periodo: una por ciclo de la voz y siempre en el mismo punto de la onda. Se siguen por parecido entre
   ciclos vecinos, desde el momento mas claro hacia los dos lados, y se alargan hasta donde la voz se apaga. */
std::vector<double> epochs (const float* x, int N, const Curve& c, int a, int b, double limA, double limB)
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
} // namespace ear
