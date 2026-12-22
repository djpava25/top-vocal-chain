#include "ChoirEngine.h"
#include "ChoirMath.h"
#include <cstring>
#include <limits>
#include <map>
#include <thread>

namespace choir
{
using ear::dot;
using ear::ease;
using ear::hzOf;
using ear::lim;
using ear::pi;

//==============================================================================
// ESTILOS
const PartInfo& partInfo (int p)
{
    static const PartInfo info[numParts]{ { "Unísono", "unisono" },
                                          { "Octava arriba", "octava_arriba" },
                                          { "Octava abajo", "octava_abajo" },
                                          { "Tercera arriba", "tercera_arriba" },
                                          { "Tercera abajo", "tercera_abajo" },
                                          { "Quinta arriba", "quinta_arriba" },
                                          { "Quinta abajo", "quinta_abajo" } };
    return info[lim (p, 0, (int) numParts - 1)];
}

// clang-format off
const std::vector<Style>& styles()
{
    static const std::vector<Style> s = []
    {
        std::vector<Style> v (8);
        // el orden es el de siempre (los proyectos guardados lo usan); Himno es el nuevo
        auto& gospel = v[0];
        gospel = { "Gospel", 18, 0.5f, 0.62f, 0.60f, 0.15f, 0.30f, 0.0f, 0.90f, 1, 13, 13, 6, 8, 7, 0.55f, 150, 0.15f, 110, 0.75f, 34, 0.10f, 0.35f, -7, 0.35f, 0.15f, 0.75f, 1.0f,
                   { { -22, -9, -4.5f, -4.5f, -8.5f, -13, -19, -25 } }, 0.42f, 0.30f };
        auto& pop = v[1];
        pop = { "Pop", 8, 0.35f, 0.25f, 0.42f, 0.0f, 0.18f, 0.2f, 1.0f, 0, 6, 7, 4, 5, 5, 0.2f, 80, 0.05f, 60, 0.3f, 16, 0.22f, 0.10f, -10, 0.0f, 0.05f, 0.35f, 0.75f,
                { { -24, -10, -5.5f, -5, -7.5f, -11, -15.5f, -20 } }, 0.50f, 0.18f };
        auto& clasico = v[2];
        clasico = { "Clasico", 24, 0.45f, 0.85f, 0.38f, 0.05f, 0.42f, -0.1f, 0.95f, 2, 14, 12, 5, 7, 6, 0.25f, 90, 0.0f, 0, 0.95f, 42, 0.12f, 0.08f, -6, 0.6f, 0.3f, 1.0f, 1.1f,
                    { { -19, -8, -4, -5, -10, -15, -23, -30 } }, 0.18f, 0.08f };
        auto& urbano = v[3];
        urbano = { "Urbano", 6, 0.35f, 0.10f, 0.62f, -0.35f, 0.12f, 0.25f, 1.0f, 0, 7, 8, 5, 6, 5, 0.3f, 110, 0.25f, 140, 0.15f, 14, 0.12f, 0.45f, -9, 0.0f, 0.0f, 0.3f, 0.8f,
                   { { -22, -9, -5, -5, -7.5f, -10.5f, -15.5f, -20 } }, 0.62f, 0.45f };
        auto& etereo = v[4];
        etereo = { "Etereo", 20, 0.6f, 0.4f, 0.08f, 0.6f, 0.60f, 0.15f, 0.95f, 3, 26, 22, 6, 8, 9, 0.15f, 70, 0.0f, 0, 0.55f, 22, 0.60f, 0.0f, -11, 0.4f, 0.4f, 1.0f, 1.15f,
                   { { -24, -11, -5, -5, -9, -12.5f, -15.5f, -19 } }, 0.25f, 0.05f };
        auto& iglesia = v[5];
        iglesia = { "Iglesia", 24, 0.5f, 0.6f, 0.40f, 0.1f, 0.52f, -0.15f, 0.9f, 3, 18, 15, 7, 9, 7, 0.3f, 100, 0.05f, 60, 0.7f, 30, 0.15f, 0.12f, -6, 0.6f, 0.35f, 1.0f, 1.1f,
                    { { -18, -7.5f, -4, -5, -10, -15.5f, -24, -32 } }, 0.20f, 0.10f };
        auto& concierto = v[6];
        concierto = { "Concierto", 40, 0.75f, 0.2f, 0.85f, 0.05f, 0.50f, -0.1f, 0.5f, 4, 38, 30, 16, 20, 14, 0.6f, 240, 0.5f, 260, 0.25f, 26, 0.18f, 0.55f, -8, 0.7f, 0.45f, 1.0f, 1.25f,
                      { { -26, -11, -5.5f, -4, -8, -13.5f, -22, -30 } }, 0.45f, 0.40f };
        auto& himno = v[7];
        himno = { "Himno", 26, 0.5f, 0.35f, 0.75f, -0.2f, 0.26f, 0.0f, 0.6f, 1, 20, 23, 18, 28, 21, 0.65f, 210, 0.55f, 230, 0.4f, 26, 0.14f, 0.45f, -6, 0.0f, 0.1f, 0.85f, 1.15f,
                  { { -30, -9.5f, -4.5f, -4.5f, -9.5f, -13.5f, -19.5f, -24 } }, 0.52f, 0.42f };
        return v;
    }();
    return s;
}
// clang-format on

const std::vector<HallInfo>& halls()
{
    static const std::vector<HallInfo> h{ { "Estudio", 0.45f, 0.9f, 0.75f, 6, 4, 9500, 5, 0, 0 },
                                          { "Salon", 1.45f, 1.05f, 0.6f, 14, 12, 8500, 14, 0, 0 },
                                          { "Teatro", 2.1f, 1.15f, 0.5f, 22, 22, 7500, 22, 0, 0 },
                                          { "Templo", 4.2f, 1.2f, 0.38f, 32, 45, 6200, 30, 0, 0 },
                                          { "Estadio", 2.6f, 1.0f, 0.42f, 45, 30, 5600, 48, 0.42f, 165 } };
    return h;
}
const std::vector<const char*>& micNames()
{
    static const std::vector<const char*> m{ "Tubo Clasico", "Condensador Estudio", "Ribbon", "Dinamico Broadcast", "Valvula Vintage" };
    return m;
}

Settings::Settings()
{
    const float n = std::numeric_limits<float>::quiet_NaN();
    spot.fill ({ n, n });
}
bool Settings::operator== (const Settings& o) const
{
    if (style != o.style || key != o.key || scale != o.scale || part != o.part || singers != o.singers || hall != o.hall || people != o.people ||
        ! same (loose, o.loose) || ! same (vibrato, o.vibrato) || ! same (effort, o.effort) || ! same (gender, o.gender) || ! same (tune, o.tune))
        return false;
    for (int i = 0; i < maxSingers; ++i)
    {
        const auto &a = spot[(size_t) i], &b = o.spot[(size_t) i];
        if (std::isnan (a.first) != std::isnan (b.first) || (! std::isnan (a.first) && ! (same (a.first, b.first) && same (a.second, b.second))))
            return false;
    }
    return true;
}

namespace
{
//==============================================================================
template <typename F> void inParallel (int jobs, int threads, F&& work)
{
    threads = lim (threads, 1, std::max (1, jobs));
    std::atomic<int> next{ 0 };
    auto loop = [&]
    {
        for (int i; (i = next++) < jobs;) work (i);
    };
    std::vector<std::thread> t;
    for (int k = 1; k < threads; ++k) t.emplace_back (loop);
    loop();
    for (auto& q : t) q.join();
}

bool levinson (const double* r, int P, std::vector<double>& A, std::vector<double>& t, double& e)
{
    std::fill (A.begin(), A.end(), 0.0);
    A[0] = 1;
    e = r[0];
    if (e <= 0) return false;
    for (int i = 1; i <= P; ++i)
    {
        double k = r[i];
        for (int j = 1; j < i; ++j) k += A[(size_t) j] * r[i - j];
        k = -k / e;
        if (! (std::abs (k) < 0.99999)) return false;
        t = A;
        for (int j = 1; j < i; ++j) A[(size_t) j] = t[(size_t) j] + k * t[(size_t) (i - j)];
        A[(size_t) i] = k;
        e *= 1 - k * k;
    }
    return true;
}
} // namespace

//==============================================================================
// OIR
namespace
{
// separacion media entre las resonancias de la voz guia: dice que tan larga es su garganta
float leadScale (const Lead& L)
{
    const int P = L.P, F = L.frames(), K = 220;
    std::vector<float> co, si;
    const double top = 5600.0;
    co.resize ((size_t) (K * (P + 1)));
    si.resize ((size_t) (K * (P + 1)));
    for (int k = 0; k < K; ++k)
        for (int l = 0; l <= P; ++l)
        {
            const double w = 2 * pi * (k + 1) * top / K / L.sr * l;
            co[(size_t) (k * (P + 1) + l)] = (float) std::cos (w);
            si[(size_t) (k * (P + 1) + l)] = (float) std::sin (w);
        }
    std::vector<float> est, e ((size_t) K);
    const int step = std::max (4, F / 900);
    for (int f = 0; f < F; f += step)
    {
        if (L.curve.midi[(size_t) f] <= 0 || L.curve.clear[(size_t) f] < 0.85f || L.curve.db[(size_t) f] < L.curve.top - 18) continue;
        const float* a = &L.lpc[(size_t) f * (size_t) (P + 1)];
        for (int k = 0; k < K; ++k)
        {
            const float u = dot (a, &co[(size_t) (k * (P + 1))], P + 1), v = dot (a, &si[(size_t) (k * (P + 1))], P + 1);
            e[(size_t) k] = -std::log (u * u + v * v + 1e-9f);
        }
        double num = 0, den = 0;
        int c = 0;
        for (int k = 2; k + 2 < K && c < 5; ++k)
            if (e[(size_t) k] > e[(size_t) k - 1] && e[(size_t) k] >= e[(size_t) k + 1] && (k + 1) * top / K > 230)
            {
                const double hz = (k + 1) * top / K, w = c + 0.5;
                // los dos primeros cambian con la vocal: pesan poco
                const double p = c < 2 ? 0.25 : 1.0;
                num += p * hz * w;
                den += p * w * w;
                ++c;
            }
        if (c >= 4) est.push_back ((float) (num / den));
    }
    if (est.size() < 8) return 1.0f;
    std::nth_element (est.begin(), est.begin() + (long) est.size() / 2, est.end());
    return lim (est[est.size() / 2] / 1040.0f, 0.90f, 1.18f);
}
}

std::shared_ptr<const Lead> listen (const float* x, int n, double sr, std::atomic<float>* progress, const std::atomic<bool>* cancel)
{
    auto L = std::make_shared<Lead>();
    L->sr = sr;
    L->n = n;
    L->x.assign (x, x + n);
    L->curve = ear::analyse (x, n, sr, nullptr, cancel);
    if (cancel != nullptr && cancel->load()) return nullptr;
    if (progress != nullptr) progress->store (0.4f);
    auto& c = L->curve;
    L->hop = c.hop;
    const int H = c.hop, F = c.frames();
    L->notes = ear::segment (c);
    // en los soplos el oido a veces cree oir notas cortas y muy flojas: el coro no las canta, las sopla
    for (int i = 0; i < F;)
    {
        if (c.midi[(size_t) i] <= 0)
        {
            ++i;
            continue;
        }
        int j = i;
        float peak = c.db[(size_t) i];
        while (j + 1 < F && c.midi[(size_t) j + 1] > 0) peak = std::max (peak, c.db[(size_t) ++j]);
        const double ms = 1000.0 * (j - i + 1) * H / sr;
        if ((ms < 150 && peak < c.top - 26) || (ms < 45 && peak < c.top - 15))
        {
            std::fill (c.midi.begin() + i, c.midi.begin() + j + 1, 0.0f);
            for (auto& w : L->notes)
                if (w.pitched && w.f0 <= j && w.f1 >= i)
                {
                    w.pitched = false;
                    w.fc = w.f0;
                }
        }
        i = j + 1;
    }
    {
        double sum = 0, count = 0;
        for (int f = 0; f < F; ++f)
            if (c.midi[(size_t) f] > 0 && c.db[(size_t) f] > c.top - 25)
            {
                sum += c.clear[(size_t) f];
                count += 1;
            }
        L->alone = count > 40 ? (float) (sum / count) : 1.0f;
    }
    L->key = ear::guessKey (L->notes);
    {
        std::vector<float> m;
        for (auto& q : L->notes)
            if (q.pitched)
                for (int k = 0; k < std::min (40, q.len() / 6 + 1); ++k) m.push_back (q.center);
        if (! m.empty())
        {
            std::nth_element (m.begin(), m.begin() + (long) m.size() / 2, m.end());
            L->median = m[m.size() / 2];
        }
    }
    const float floorDb = std::max (c.top - 62.0f, -84.0f);
    L->live.assign ((size_t) F, 0);
    for (int f = 0; f < F; ++f)
        if (c.db[(size_t) f] > floorDb)
            for (int k = std::max (0, f - 2); k <= std::min (F - 1, f + 2); ++k) L->live[(size_t) k] = 1;

    // --- la boca en cada cuadro: prediccion lineal con ventana segun el tono
    const int P = L->P = (int) std::lround (sr / 1000.0) + 4, Q = P + 1;
    const double mu = L->mu = std::exp (-2 * pi * 232.0 / sr);
    L->lpc.assign ((size_t) F * (size_t) (P + 1), 0.0f);
    std::vector<double> r ((size_t) P + 1), A ((size_t) P + 1), t;
    std::vector<float> y;
    for (int f = 0; f < F; ++f)
    {
        float* a = &L->lpc[(size_t) f * (size_t) (P + 1)];
        a[0] = 1;
        if (! L->live[(size_t) f]) continue;
        const float p = c.midi[(size_t) f];
        const double f0 = p > 0 ? hzOf (p) : 150.0, T = sr / f0;
        const int hw = (int) std::lround (std::max (p > 0 ? 1.5 * T : 0.0, 0.011 * sr)), W = 2 * hw + 1, cen = f * H;
        y.resize ((size_t) W);
        for (int i = 0; i < W; ++i)
        {
            const int k = cen - hw + i;
            const float u = k >= 0 && k < n ? x[k] : 0.0f, v = k >= 1 && k <= n ? x[k - 1] : 0.0f;
            y[(size_t) i] = (float) ((u - mu * v) * (0.5 - 0.5 * std::cos (2 * pi * (i + 1) / (W + 1))));
        }
        const double sf = p > 0 ? std::max (55.0, f0 * lim (0.3 + (f0 - 180.0) / 150.0 * 0.25, 0.3, 0.55)) : 90.0;
        for (int l = 0; l <= P; ++l)
        {
            const double g = 2 * pi * sf * l / sr;
            r[(size_t) l] = dot (y.data(), y.data() + l, W - l) * std::exp (-0.5 * g * g);
        }
        r[0] = r[0] * (1 + 2e-5) + 1e-9;
        double e;
        if (levinson (r.data(), P, A, t, e))
            for (int k = 0; k <= P; ++k) a[k] = (float) A[(size_t) k];
    }
    if (progress != nullptr) progress->store (0.7f);

    // --- la excitacion: la voz sin la boca, con el filtro pasando poco a poco de un cuadro al siguiente
    std::vector<float> ex ((size_t) n, 0.0f), rev ((size_t) Q + 1), pad ((size_t) (n + Q), 0.0f);
    std::copy (x, x + n, pad.begin() + Q);
    for (int f = 0; f < F; ++f)
    {
        if (! L->live[(size_t) f]) continue;
        const float* a = &L->lpc[(size_t) f * (size_t) (P + 1)];
        for (int k = 0; k <= Q; ++k) rev[(size_t) (Q - k)] = (float) ((k <= P ? a[k] : 0.0) - (k > 0 ? mu * a[k - 1] : 0.0));
        for (int i = std::max (0, (f - 1) * H + 1); i < std::min (n, (f + 1) * H); ++i)
            ex[(size_t) i] += (1.0f - (float) std::abs (i - f * H) / (float) H) * dot (rev.data(), pad.data() + i, Q + 1);
    }
    // graves y aire por separado
    {
        const int R = 40;
        const auto h = lowpassTaps (4200.0 / sr, R);
        std::vector<float> e ((size_t) (n + 2 * R), 0.0f);
        std::copy (ex.begin(), ex.end(), e.begin() + R);
        L->lo.resize ((size_t) n);
        L->hi.resize ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            L->lo[(size_t) i] = dot (h.data(), e.data() + i, 2 * R + 1);
            L->hi[(size_t) i] = ex[(size_t) i] - L->lo[(size_t) i];
        }
    }
    auto follow = [&] (const std::vector<float>& v, double ms)
    {
        const int R = std::max (2, (int) std::lround (ms * 0.0005 * sr));
        std::vector<double> s ((size_t) n + 1, 0.0);
        for (int i = 0; i < n; ++i) s[(size_t) i + 1] = s[(size_t) i] + (double) v[(size_t) i] * v[(size_t) i];
        std::vector<float> o ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            const int a = std::max (0, i - R), b = std::min (n, i + R + 1);
            o[(size_t) i] = (float) std::sqrt (std::max (0.0, s[(size_t) b] - s[(size_t) a]) / (b - a));
        }
        return o;
    };
    L->hiEnv = follow (L->hi, 0.8);
    L->env = follow (ex, 2.2);
    if (progress != nullptr) progress->store (0.85f);

    // --- los ciclos de la voz en cada tramo con tono
    for (int i = 0; i < F;)
    {
        if (c.midi[(size_t) i] <= 0)
        {
            ++i;
            continue;
        }
        int j = i;
        while (j + 1 < F && c.midi[(size_t) j + 1] > 0) ++j;
        int l = i - 1, q = j + 1;
        while (l >= 0 && c.midi[(size_t) l] <= 0) --l;
        while (q < F && c.midi[(size_t) q] <= 0) ++q;
        Lead::Run run{ i, j, ear::epochs (x, n, c, i, j, l < 0 ? 0.0 : (l + i) * 0.5 * H, q >= F ? (double) n : (q + j) * 0.5 * H) };
        if (run.marks.size() >= 4) L->runs.push_back (std::move (run));
        i = j + 1;
    }

    // --- tramos separados por silencio: se calculan y se cambian por separado
    {
        const int quiet = (int) std::lround (0.28 * sr / H);
        int start = -1, last = -1;
        auto close = [&]
        {
            if (start < 0) return;
            const Lead::Piece p{ start, last, 0, 0, false, false };
            L->pieces.push_back (p);
            start = -1;
        };
        for (int f = 0; f < F; ++f)
            if (L->live[(size_t) f])
            {
                if (start >= 0 && f - last > quiet) close();
                if (start < 0) start = f;
                last = f;
            }
        close();
        // un tramo muy largo se parte donde no hay tono y la voz casi no suena, para que los cambios se oigan antes
        const int least = (int) (4.5 * sr / H), most = (int) (9.0 * sr / H);
        for (size_t j = 0; j < L->pieces.size(); ++j)
        {
            const auto p = L->pieces[j];
            if (p.b - p.a < most) continue;
            int best = -1;
            float low = 1e9f;
            for (int f = p.a + least; f < p.b - least / 3; ++f)
            {
                bool rest = true;
                for (int q = -3; q <= 3 && rest; ++q) rest = c.midi[(size_t) (f + q)] <= 0;
                if (rest && c.db[(size_t) f] < low)
                {
                    low = c.db[(size_t) f];
                    best = f;
                }
                if (f - p.a > most && best > 0) break;
            }
            if (best < 0) continue;
            L->pieces[j].b = best - 1;
            L->pieces[j].after = true;
            L->pieces.insert (L->pieces.begin() + (long) j + 1, { best, p.b, 0, 0, true, p.after });
        }
        size_t k = 0;
        for (auto& p : L->pieces)
        {
            while (k < L->notes.size() && L->notes[k].f0 < p.a) ++k;
            p.n0 = (int) k;
            while (k < L->notes.size() && L->notes[k].f0 <= p.b) ++k;
            p.n1 = (int) k;
        }
    }
    L->throat = leadScale (*L);
    if (progress != nullptr) progress->store (1.0f);
    return L;
}

//==============================================================================
// ARMONIAS
namespace
{
const bool* scaleMask (int scale)
{
    static const bool major[12]{ true, false, true, false, true, true, false, true, false, true, false, true },
        minor[12]{ true, false, true, true, false, true, false, true, true, false, true, false };
    return scale == 2 ? minor : major;
}
int nearestIn (float m, int key, int scale)
{
    if (scale == 0) return (int) std::lround (m);
    const bool* s = scaleMask (scale);
    int best = (int) std::lround (m);
    float d = 99;
    for (int q = (int) std::floor (m) - 3; q <= (int) std::floor (m) + 4; ++q)
        if (s[((q - key) % 12 + 12) % 12] && std::abs ((float) q - m) < d)
        {
            d = std::abs ((float) q - m);
            best = q;
        }
    return best;
}
}

float interval (int part, float center, int key, int scale)
{
    switch (part)
    {
        case OctUp: return 12;
        case OctDown: return -12;
        case Unison: return 0;
        default: break;
    }
    const int steps = part == ThirdUp ? 2 : part == ThirdDown ? -2 : part == FifthUp ? 4 : -4;
    const int from = nearestIn (center, key, std::max (1, scale));
    const bool* s = scaleMask (std::max (1, scale));
    int to = from, moved = 0;
    const int dir = steps > 0 ? 1 : -1;
    while (moved < std::abs (steps))
    {
        to += dir;
        if (s[((to - key) % 12 + 12) % 12]) ++moved;
    }
    return (float) (to - from);
}

//==============================================================================
// LA GENTE
Cast cast (const Settings& s, const Lead& L)
{
    const auto& S = styles()[(size_t) lim (s.style, 0, (int) styles().size() - 1)];
    Cast C;
    static const float weight[numParts]{ 1.3f, 0.85f, 0.9f, 1.0f, 1.0f, 0.9f, 0.9f };
    float total = 0;
    for (int p = 0; p < numParts; ++p) total += s.part[(size_t) p] ? weight[p] : 0.0f;
    if (total <= 0) return C;
    const int n = lim (s.singers, 1, maxSingers);
    const float own = L.throat;
    // las perillas van de "casi nada" a "mucho"; a la mitad, lo del estilo
    auto knob = [] (float v, float lo, float hi) { return v < 0.5f ? lo + (1 - lo) * v * 2 : 1 + (hi - 1) * (v - 0.5f) * 2; };
    const float loose = knob (s.loose, 0.12f, 2.3f), vib = knob (s.vibrato, 0.0f, 2.2f);
    std::array<float, numParts> count{ {} };
    std::map<int, int> throatOf;
    for (int i = 0; i < n; ++i)
    {
        int part = 0;
        float want = -1e9f;
        for (int p = 0; p < numParts; ++p)
            if (s.part[(size_t) p])
            {
                const float d = weight[p] * (float) (i + 1) / total - count[(size_t) p];
                if (d > want + 1e-5f)
                {
                    want = d;
                    part = p;
                }
            }
        const int nth = (int) count[(size_t) part];
        count[(size_t) part] += 1;

        Singer q;
        q.part = part;
        q.seed = mix (s.people * 131u + (uint32_t) (i + 1), 90001u);
        Dice d (q.seed);
        const float sings = L.median + interval (part, L.median, s.key, s.scale == 0 ? (L.key.minor ? 2 : 1) : s.scale);
        // hombre o mujer: segun la altura que le toca y la perilla
        float pw = 1.0f / (1.0f + std::exp (-(sings - 61.5f) / 3.4f));
        pw = s.gender > 0 ? pw + (1 - pw) * s.gender : pw * (1 + s.gender);
        const float gold = std::fmod (0.31f + 0.618034f * (float) nth + 0.37f * (float) part + 0.05f * (float) (s.people % 17), 1.0f);
        q.woman = gold < pw;
        // en el unisono de los coros mixtos, cada quien canta en su octava comoda
        if (part == Unison && S.octMix > 0 && nth > 0)
        {
            const bool low = sings < 54.5f, high = sings > 63.5f;
            if (q.woman && low && d.u() < S.octMix) q.octave = 12;
            if (! q.woman && high && d.u() < S.octMix) q.octave = -12;
        }
        const float at = sings + q.octave;
        q.kind = q.woman ? (at < 62 ? 3 : at < 68 ? 4 : 5) : (at < 51 ? 0 : at < 58 ? 1 : 2);
        // su garganta frente a la de la voz guia
        const float base = q.woman ? 1.135f : 0.985f, spread = (q.woman ? 0.045f : 0.055f) * S.throat,
                    reg = lim ((at - (q.woman ? 66.0f : 55.0f)) * 0.0035f, -0.04f, 0.05f);
        float scale = (base + reg + spread * d.g() * 0.75f) / own;
        // que la primera persona del unisono se parezca a la voz guia
        if (part == Unison && nth == 0 && same (s.gender, 0.0f)) scale = 1.0f;
        const int bin = (int) std::lround (lim (scale, 0.78f, 1.30f) * 45.0f);
        auto it = throatOf.find (bin);
        if (it == throatOf.end())
        {
            Throat t;
            t.scale = (float) bin / 45.0f;
            if (bin == 45) t.scale = 1.0f;
            Dice h (mix (s.people, (uint32_t) bin + 777u));
            for (size_t k = 0; k < t.bend.size(); ++k) t.bend[k] = 1.0f + 0.030f * S.throat * h.g() * (k == 0 ? 0.8f : 1.0f);
            if (part == Unison && nth == 0) t.bend.fill (1.0f);
            t.width = 1.0f + 0.10f * h.u();
            C.throats.push_back (t);
            it = throatOf.emplace (bin, (int) C.throats.size() - 1).first;
        }
        q.throat = it->second;

        q.bias = S.biasCents * loose * d.g();
        q.noteCents = S.noteCents * loose * d.in (0.6f, 1.4f);
        q.driftCents = S.driftCents * loose * d.in (0.6f, 1.4f);
        q.scoop = S.scoop;
        q.scoopCents = S.scoopCents * std::min (1.5f, 0.4f + 0.6f * loose) * d.in (0.5f, 1.3f);
        q.fall = S.fall;
        q.fallCents = S.fallCents * std::min (1.5f, 0.4f + 0.6f * loose) * d.in (0.5f, 1.3f);
        const bool shakes = d.u() < S.vibShare;
        q.vibCents = S.vibCents * vib * (shakes ? d.in (0.7f, 1.35f) : d.in (0.05f, 0.25f));
        q.vibRate = d.in (4.6f, 6.1f) + (q.woman ? 0.3f : 0.0f);
        q.vibDelay = d.in (0.12f, 0.42f);
        q.lateMs = S.lateMs * loose * (0.75f * d.g() + 0.35f);
        q.noteMs = S.noteMs * loose * d.in (0.7f, 1.3f);
        q.smooth = d.in (0.0f, 5.0f) * std::min (1.6f, loose);
        const bool speaks = nth % 4 == 0; // los que llevan la letra
        q.hushDb = speaks ? d.in (-1.5f, 0.0f) : S.hush * d.in (0.7f, 1.4f);
        q.breathDb = nth % 5 == 0 ? -4.0f : -16.0f - 10.0f * d.u();
        q.own = speaks ? 0.55f : 0.85f;
        q.rough = S.rough * d.in (0.3f, 1.5f) * (0.5f + s.effort);
        q.tiltDb = 2.2f * S.throat * d.g() * 0.7f;
        q.eqHz[0] = d.in (450, 1250);
        q.eqDb[0] = 2.6f * S.throat * d.g() * 0.75f;
        q.eqHz[1] = d.in (1700, 3900);
        q.eqDb[1] = 3.0f * S.throat * d.g() * 0.75f;
        q.gainDb = 1.8f * d.g() * std::min (1.4f, loose) - (same (q.octave, 0.0f) ? 0.0f : 3.0f);
        q.swing = 1.2f * std::min (1.8f, loose);
        C.singers.push_back (q);
    }
    const auto spots = places (s, C);
    for (size_t i = 0; i < C.singers.size(); ++i)
    {
        C.singers[i].x = spots[i].first;
        C.singers[i].z = spots[i].second;
        if (! std::isnan (s.spot[i].first))
        {
            C.singers[i].x = lim (s.spot[i].first, -1.0f, 1.0f);
            C.singers[i].z = lim (s.spot[i].second, 0.0f, 1.0f);
        }
    }
    return C;
}

std::vector<std::pair<float, float>> places (const Settings& s, const Cast& C)
{
    const auto& S = styles()[(size_t) lim (s.style, 0, (int) styles().size() - 1)];
    const int n = (int) C.singers.size();
    std::vector<std::pair<float, float>> r ((size_t) n);
    if (n == 0) return r;
    // en filas: cada parte se abre de lado a lado, alternando izquierda y derecha para que quede equilibrado
    const int rows = n <= 5 ? 1 : n <= 14 ? 2 : n <= 28 ? 3 : 4;
    std::array<int, numParts> size{ {} }, seen{ {} };
    for (auto& q : C.singers) ++size[(size_t) q.part];
    std::vector<std::vector<int>> row ((size_t) rows);
    // los graves atras, los agudos delante; dentro de cada parte se reparten
    for (int i = 0; i < n; ++i)
    {
        const auto& q = C.singers[(size_t) i];
        const int k = seen[(size_t) q.part]++;
        int at = (k + (q.part == OctDown || q.part == FifthDown ? rows - 1 : q.part == OctUp || q.part == ThirdUp ? 0 : 1)) % rows;
        // si la fila ya esta llena, la que tenga menos gente
        const int cap = (n + rows - 1) / rows + 1;
        if ((int) row[(size_t) at].size() >= cap)
            for (int j = 0; j < rows; ++j)
                if (row[(size_t) j].size() < row[(size_t) at].size()) at = j;
        row[(size_t) at].push_back (i);
    }
    for (int j = 0; j < rows; ++j)
    {
        auto& w = row[(size_t) j];
        const int m = (int) w.size();
        // de la misma parte, uno a cada lado
        std::vector<int> order;
        std::vector<int> left, right;
        for (int k = 0; k < m; ++k) (k % 2 == 0 ? left : right).push_back (w[(size_t) k]);
        order.insert (order.end(), left.rbegin(), left.rend());
        order.insert (order.end(), right.begin(), right.end());
        for (int k = 0; k < m; ++k)
        {
            const int i = order[(size_t) k];
            Dice d (mix (C.singers[(size_t) i].seed, 5u));
            const float u = m == 1 ? 0.0f : -1.0f + 2.0f * (float) k / (float) (m - 1);
            const float open = n <= 2 ? 0.55f : n <= 5 ? 0.8f : 0.96f;
            r[(size_t) i] = { lim (u * open * (1 - 0.05f * (float) j) + 0.05f * d.g(), -1.0f, 1.0f),
                              lim (S.nearZ + (S.farZ - S.nearZ) * (rows == 1 ? 0.15f : (float) j / (float) (rows - 1)) + 0.03f * d.g(), 0.0f, 1.0f) };
        }
    }
    return r;
}

//==============================================================================
// CANTAR
namespace
{
constexpr int bins = 385;
// La boca de la voz guia vista a traves de otra garganta: se corre su espectro y se vuelve a sacar el filtro
struct Mouth
{
    int Q = 0;
    std::vector<float> rev, gain; // por cuadro: el filtro al reves y su volumen
};
struct Bender
{
    const Lead& L;
    int P;
    std::vector<float> ca, sa, cr; // cosenos y senos para ir y volver
    explicit Bender (const Lead& lead) : L (lead), P (lead.P)
    {
        const int w = P + 1;
        ca.resize ((size_t) (bins * w));
        sa.resize ((size_t) (bins * w));
        cr.resize ((size_t) (w * bins));
        for (int k = 0; k < bins; ++k)
            for (int l = 0; l < w; ++l)
            {
                const double a = pi * k / (bins - 1) * l;
                ca[(size_t) (k * w + l)] = (float) std::cos (a);
                sa[(size_t) (k * w + l)] = (float) std::sin (a);
                cr[(size_t) (l * bins + k)] = (float) (std::cos (a) * (k == 0 || k == bins - 1 ? 0.5 : 1.0) / (bins - 1));
            }
    }
    // espectro de la boca en un cuadro
    void look (int f, float* e) const
    {
        const float* a = &L.lpc[(size_t) f * (size_t) (P + 1)];
        for (int k = 0; k < bins; ++k)
        {
            const float u = dot (a, &ca[(size_t) (k * (P + 1))], P + 1), v = dot (a, &sa[(size_t) (k * (P + 1))], P + 1);
            e[k] = 1.0f / (u * u + v * v + 1e-9f);
        }
    }
    void bend (const float* e, const std::vector<std::pair<int, float>>& from, const Throat& t, float* rev, float& gain, std::vector<double>& r,
               std::vector<double>& A, std::vector<double>& tmp) const
    {
        const int Q = P + 1;
        float v[bins];
        for (int k = 0; k < bins; ++k)
        {
            const auto& q = from[(size_t) k];
            v[k] = e[q.first] + (e[q.first + 1] - e[q.first]) * q.second;
        }
        for (int l = 0; l <= P; ++l)
        {
            const double g = 2 * pi * 38.0 * t.width * l / L.sr;
            r[(size_t) l] = dot (v, &cr[(size_t) (l * bins)], bins) * std::exp (-0.5 * g * g);
        }
        r[0] *= 1 + 1e-6;
        double err = 1;
        const bool ok = levinson (r.data(), P, A, tmp, err);
        if (! ok)
        {
            std::fill (A.begin(), A.end(), 0.0);
            A[0] = 1;
            err = 0;
        }
        for (int k = 1; k <= Q; ++k) rev[Q - k] = (float) ((k <= P ? A[(size_t) k] : 0.0) - L.mu * A[(size_t) k - 1]);
        gain = (float) std::sqrt (std::max (0.0, err));
    }
};
std::vector<std::pair<int, float>> bendMap (const Throat& t, double sr)
{
    // hz de la nueva garganta -> hz de la voz guia
    const double nodes[5]{ 550, 1600, 2700, 3800, 5200 }, nyq = sr / 2;
    std::vector<std::pair<double, double>> m{ { 0, 0 } };
    for (int k = 0; k < 5; ++k) m.push_back ({ nodes[k] * t.scale * t.bend[(size_t) k], nodes[k] });
    const double end = std::min (nyq, 11000.0);
    if (end > m.back().first + 200) m.push_back ({ end, std::min (nyq * 0.98, end / std::pow ((double) t.scale, 0.5)) });
    m.push_back ({ std::max (nyq, m.back().first + 1), std::max (nyq, m.back().second + 1) });
    std::vector<std::pair<int, float>> o ((size_t) bins);
    size_t j = 0;
    for (int k = 0; k < bins; ++k)
    {
        const double hz = nyq * k / (bins - 1);
        while (j + 2 < m.size() && hz > m[j + 1].first) ++j;
        const double u = (hz - m[j].first) / std::max (1e-6, m[j + 1].first - m[j].first), src = m[j].second + u * (m[j + 1].second - m[j].second),
                     b = lim (src / nyq * (bins - 1), 0.0, (double) bins - 1.001);
        o[(size_t) k] = { (int) b, (float) (b - std::floor (b)) };
    }
    return o;
}

struct Filt
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float operator() (float x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
    static Filt peak (double sr, double hz, double q, double db)
    {
        Filt f;
        const double A = std::pow (10.0, db / 40), w = 2 * pi * std::min (hz, sr * 0.45) / sr, al = std::sin (w) / (2 * q), a0 = 1 + al / A;
        f.b0 = (1 + al * A) / a0;
        f.b1 = f.a1 = -2 * std::cos (w) / a0;
        f.b2 = (1 - al * A) / a0;
        f.a2 = (1 - al / A) / a0;
        return f;
    }
    static Filt shelf (double sr, double hz, double db, bool high)
    {
        Filt f;
        const double A = std::pow (10.0, db / 40), w = 2 * pi * std::min (hz, sr * 0.45) / sr, c = std::cos (w),
                     al = std::sin (w) / 2 * std::sqrt (2.0), t = 2 * std::sqrt (A) * al, k = high ? -1.0 : 1.0, a0 = (A + 1) + k * (A - 1) * c + t;
        f.b0 = A * ((A + 1) - k * (A - 1) * c + t) / a0;
        f.b1 = k * 2 * A * ((A - 1) - k * (A + 1) * c) / a0;
        f.b2 = A * ((A + 1) - k * (A - 1) * c - t) / a0;
        f.a1 = -k * 2 * ((A - 1) + k * (A + 1) * c) / a0;
        f.a2 = ((A + 1) + k * (A - 1) * c - t) / a0;
        return f;
    }
    static Filt high (double sr, double hz)
    {
        Filt f;
        const double w = 2 * pi * hz / sr, c = std::cos (w), al = std::sin (w) / std::sqrt (2.0), a0 = 1 + al;
        f.b0 = f.b2 = (1 + c) / 2 / a0;
        f.b1 = -(1 + c) / a0;
        f.a1 = -2 * c / a0;
        f.a2 = (1 - al) / a0;
        return f;
    }
};
inline float cubic (const float* x, int n, double pos)
{
    const int i = (int) std::floor (pos);
    if (i < 1 || i + 2 >= n) return i >= 0 && i < n ? x[i] : 0.0f;
    const float f = (float) (pos - i), a = x[i - 1], b = x[i], c = x[i + 1], d = x[i + 2];
    return b + 0.5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)));
}
}

int spill (double sr) { return (int) (0.32 * sr); }

namespace
{
// Una persona canta un tramo. Devuelve su voz sola en mono
void sings (const Lead& L, const Settings& s, const Singer& q, const Mouth& mouth, int mouthA, const Lead::Piece& pc, int at, int length,
            const Hiss& hs, std::vector<float>& out)
{
    const double sr = L.sr;
    const int H = L.hop, P = L.P, Q = P + 1, F = L.frames();
    const auto& c = L.curve;
    out.assign ((size_t) length, 0.0f);
    const int scale = s.scale == 0 ? (L.key.minor ? 2 : 1) : s.scale, key = s.scale == 0 ? L.key.key : s.key;

    // --- su partitura: las mismas notas, cantadas a su manera
    std::vector<ear::Note> notes (L.notes.begin() + pc.n0, L.notes.begin() + pc.n1);
    const int nn = (int) notes.size();
    std::vector<std::pair<double, double>> an; // toma -> salida
    double wander = 0;
    std::vector<float> scoop ((size_t) nn, 0.0f), fall ((size_t) nn, 0.0f), loud ((size_t) nn, 0.0f);
    std::vector<double> scoopT ((size_t) nn, 0.06), fallT ((size_t) nn, 0.12);
    for (int i = 0; i < nn; ++i)
    {
        auto& w = notes[(size_t) i];
        Dice d (mix (q.seed, (uint32_t) (pc.n0 + i) * 7u + 3u));
        const bool in = i > 0 && ear::linked (notes[(size_t) i - 1], w), ou = i + 1 < nn && ear::linked (w, notes[(size_t) i + 1]);
        const float g1 = d.g(), g2 = d.g(), g3 = d.g(), g4 = d.g();
        if (w.pitched)
        {
            const float to = (float) nearestIn (w.center, s.scale == 0 ? 0 : key, s.scale == 0 ? 0 : scale);
            // las notas muy cortas o de paso se afinan menos: se mueven con las de al lado
            const float firm = (float) lim ((w.len() * H / sr - 0.05) / 0.12, 0.25, 1.0);
            w.shift = s.tune * firm * (to - w.center) + interval (q.part, w.center, key, scale) + q.octave + 0.01f * (q.bias + q.noteCents * g1);
            w.drift = 0.35f + 0.3f * (1 - s.tune);
            w.mod = 0.18f; // el vibrato de la voz guia no se copia: cada uno trae el suyo
            w.glide = lim (0.45f + 0.28f * g2, 0.1f, 1.0f);
            if (! in && d.u() < q.scoop) scoop[(size_t) i] = 0.01f * q.scoopCents * d.in (0.4f, 1.2f);
            if (! in) scoopT[(size_t) i] = d.in (0.035f, 0.09f);
            if (! ou && d.u() < q.fall) fall[(size_t) i] = 0.01f * q.fallCents * d.in (0.3f, 1.2f);
            if (! ou) fallT[(size_t) i] = d.in (0.07f, 0.17f);
            loud[(size_t) i] = q.swing * g4;
        }
        // cuando entra
        wander = 0.35 * wander + 0.94 * g3 * q.noteMs;
        const double late = 0.001 * sr * lim ((double) q.lateMs + wander, -90.0, 170.0);
        an.push_back ({ w.s0 (H), late });
        if (! ou) an.push_back ({ w.s1 (H), late + 0.001 * sr * 1.3 * q.noteMs * d.g() });
    }
    // donde una frase larga se partio, cada quien llega a la union con su retraso de siempre: ni hueco ni silaba doble
    if (an.empty() || pc.before) an.insert (an.begin(), { (pc.a - 0.5) * H, 0.001 * sr * q.lateMs });
    if (pc.after) an.push_back ({ (pc.b + 0.5) * H, 0.001 * sr * q.lateMs });
    // nadie estira mas de lo que aguanta una silaba
    auto calm = [&an] (size_t i, size_t from)
    {
        const double m = 0.28 * std::max (1.0, std::abs (an[i].first - an[from].first));
        an[i].second = an[from].second + lim (an[i].second - an[from].second, -m, m);
    };
    const double close = an.back().second;
    for (size_t i = 1; i < an.size(); ++i) calm (i, i - 1);
    if (pc.after)
    {
        an.back().second = close;
        for (size_t i = an.size() - 1; i-- > (pc.before ? 1u : 0u);) calm (i, i + 1);
    }
    // y al principio de la toma nadie entra antes de que empiece el audio
    for (auto& w : an)
        if (w.first < 0.2 * sr) w.second = std::max (w.second, 0.002 * sr - w.first);
    an.insert (an.begin(), { std::min (an.front().first, (double) pc.a * H) - 0.5 * sr, an.front().second });
    an.push_back ({ std::max (an.back().first, (double) (pc.b + 1) * H) + 0.8 * sr, an.back().second });
    auto fwd = [&] (double t)
    {
        size_t k = 0;
        while (k + 2 < an.size() && t > an[k + 1].first) ++k;
        const double w = an[k + 1].first - an[k].first, u = w > 1e-9 ? lim ((t - an[k].first) / w, 0.0, 1.0) : 0.0;
        return t + an[k].second + u * (an[k + 1].second - an[k].second);
    };
    // salida -> toma, una cuenta cada 32 muestras
    std::vector<double> back ((size_t) (length / 32 + 3));
    {
        size_t k = 0;
        for (size_t j = 0; j < back.size(); ++j)
        {
            const double t = at + 32.0 * (double) j;
            while (k + 2 < an.size() && t > an[k + 1].first + an[k + 1].second) ++k;
            const double a = an[k].first + an[k].second, b = an[k + 1].first + an[k + 1].second, u = b - a > 1e-9 ? (t - a) / (b - a) : 0.0;
            back[j] = an[k].first + u * (an[k + 1].first - an[k].first);
        }
    }
    auto inv = [&] (double t)
    {
        const double u = lim ((t - at) / 32.0, 0.0, (double) back.size() - 1.001);
        const int i = (int) u;
        return back[(size_t) i] + (u - i) * (back[(size_t) i + 1] - back[(size_t) i]);
    };

    // --- el tono que canta, cuadro a cuadro de la voz guia
    const int fa = pc.a, T = pc.b - pc.a + 1;
    std::vector<float> pitch ((size_t) T, 0.0f), gain ((size_t) T, 0.0f), con ((size_t) T, 1.0f);
    std::vector<int> noteAt ((size_t) T, -1);
    for (int i = 0; i < nn;)
    {
        if (! notes[(size_t) i].pitched)
        {
            ++i;
            continue;
        }
        int j = i;
        while (j + 1 < nn && ear::linked (notes[(size_t) j], notes[(size_t) j + 1])) ++j;
        const auto path = ear::pathOf (c, &notes[(size_t) i], j - i + 1);
        const int a = path.a, len = (int) path.move.size();
        std::vector<float> v ((size_t) len);
        for (int k = 0; k < len; ++k) v[(size_t) k] = c.midi[(size_t) (a + k)] + path.move[(size_t) k];
        // los tirones de las consonantes en las orillas no se cantan
        for (int k = std::min (7, len - 2); k >= 0; --k) v[(size_t) k] = lim (v[(size_t) k], v[(size_t) k + 1] - 0.30f, v[(size_t) k + 1] + 0.30f);
        for (int k = std::max (1, len - 8); k < len; ++k) v[(size_t) k] = lim (v[(size_t) k], v[(size_t) k - 1] - 0.30f, v[(size_t) k - 1] + 0.30f);
        // unos pasan de nota rapido y otros despacio
        const int r = (int) std::lround (q.smooth);
        for (int k = 0; k < len; ++k)
        {
            double u = 0, w = 0;
            for (int z = -r; z <= r; ++z)
            {
                const double g = r + 1 - std::abs (z);
                u += g * v[(size_t) lim (k + z, 0, len - 1)];
                w += g;
            }
            const int f = a + k - fa;
            if (f >= 0 && f < T) pitch[(size_t) f] = (float) (u / w);
        }
        for (int k = i; k <= j; ++k)
            for (int f = std::max (fa, notes[(size_t) k].f0); f <= std::min (pc.b, notes[(size_t) k].f1); ++f)
            {
                noteAt[(size_t) (f - fa)] = k;
                gain[(size_t) (f - fa)] = loud[(size_t) k];
            }
        i = j + 1;
    }
    // volumen de las consonantes y de los soplos: entre una cosa y otra se pasa poco a poco, sin cortar
    const float hush = (float) std::pow (10.0, q.hushDb / 20), br = (float) std::pow (10.0, q.breathDb / 20);
    std::vector<float> sib ((size_t) T, 0.0f); // cuanta ese hay en cada cuadro
    for (int f = 0; f < T; ++f) sib[(size_t) f] = lim ((c.hf[(size_t) (fa + f)] - c.db[(size_t) (fa + f)] + 20.0f) / 14.0f, 0.0f, 1.0f);
    {
        // con lo que hay a los dos lados del tramo, para que al pegarse con el vecino no cambie de golpe
        const int pad = 24, W = T + 2 * pad, o = fa - pad;
        std::vector<float> lv ((size_t) W, -1.0f);
        for (int i = std::max (0, pc.n0 - 3); i < std::min ((int) L.notes.size(), pc.n1 + 3); ++i)
        {
            const auto& w = L.notes[(size_t) i];
            for (int f = std::max (o, w.pitched ? w.fc : w.f0 - 2), z = std::min (o + W - 1, w.pitched ? w.f1 : w.f1 + 2); f <= z; ++f)
                lv[(size_t) (f - o)] = ! w.pitched ? br : f < w.f0 ? hush : 1.0f;
        }
        for (int f = 0; f < W;)
        {
            if (lv[(size_t) f] >= 0)
            {
                ++f;
                continue;
            }
            int e = f;
            while (e < W && lv[(size_t) e] < 0) ++e;
            // la cola de lo que habia se va convirtiendo en lo que viene
            const float l0 = f > 0 ? lv[(size_t) f - 1] : e < W ? lv[(size_t) e] : 1.0f, l1 = e < W ? lv[(size_t) e] : l0;
            const int m = std::min (e - f, 16);
            for (int k = f; k < e; ++k)
                lv[(size_t) k] =
                    l0 * std::pow (std::max (l1, 1.0e-3f) / std::max (l0, 1.0e-3f), std::min (1.0f, (float) (k - f + 1) / (float) (m + 1)));
            f = e;
        }
        constexpr int R = 4;
        for (int f = 0; f < T; ++f)
        {
            float u = 0, w = 0;
            for (int z = -R; z <= R; ++z)
            {
                const float g = (float) (R + 1 - std::abs (z));
                u += g * lv[(size_t) (f + pad + z)];
                w += g;
            }
            con[(size_t) f] = u / w;
        }
    }

    const uint32_t noise = mix (q.seed, 11u); // cada quien, su propio ruido
    const float *nH = hs.high.data(), *nF = hs.full.data();
    const float *lo = L.lo.data(), *hi = L.hi.data(), *he = L.hiEnv.data(), *en = L.env.data();
    const int N = L.n, ring = (int) (0.014 * sr), fade = ring / 3;
    std::vector<float> mask ((size_t) length, 1.0f), ex, o;
    std::vector<float> tail ((size_t) fade);
    for (int i = 0; i < fade; ++i) tail[(size_t) i] = (float) (0.5 + 0.5 * std::cos (pi * (i + 1) / (fade + 1)));
    // pasa la excitacion ex[0..n) por la boca de ese momento y la suma en 'base'
    auto speak = [&] (int n, int f, float g, int base)
    {
        f = lim (f, mouthA, mouthA + (int) mouth.gain.size() - 1) - mouthA;
        const float mg = mouth.gain[(size_t) f];
        if (mg <= 0) return;
        const float* rv = &mouth.rev[(size_t) f * (size_t) Q];
        const int len = n + ring;
        o.assign ((size_t) (len + Q), 0.0f);
        float* y = o.data() + Q;
        for (int i = 0; i < n; ++i) y[i] = ex[(size_t) i] - dot (rv, y + i - Q, Q);
        for (int i = n; i < len; ++i) y[i] = -dot (rv, y + i - Q, Q);
        for (int i = 0; i < fade; ++i) y[len - fade + i] *= tail[(size_t) i];
        const float k = g * mg;
        for (int i = std::max (0, -base); i < std::min (len, length - base); ++i) out[(size_t) (base + i)] += k * y[i];
    };

    // --- las vocales: ciclo a ciclo, cada uno en su sitio nuevo
    const float air = 1.0f + 1.6f * styles()[(size_t) lim (s.style, 0, (int) styles().size() - 1)].breath * (1.25f - s.effort) *
                                 (0.6f + 0.8f * Dice (mix (q.seed, 21u)).u()),
                share = q.own, keep = 1 - share, mixN = std::sqrt (std::max (0.0f, 1 - keep * keep)) * air;
    double phase = 6.28 * Dice (mix (q.seed, 31u)).u();
    std::vector<float> low ((size_t) (length / 64 + 2), 0.0f); // la nota que da en cada momento (Hz)
    for (const auto& run : L.runs)
    {
        if (run.b < pc.a || run.a > pc.b) continue;
        const auto& mk = run.marks;
        const int n = (int) mk.size();
        const double Pi = mk[1] - mk[0], Pf = mk[(size_t) n - 1] - mk[(size_t) n - 2];
        const double q0 = fwd (mk[0]);
        double pos = q0, last = q0, prevStep = Pi;
        int ix = 0, k = 0;
        Dice jit (mix (q.seed, (uint32_t) run.a + 5000u));
        const double t0 = mk[0], t1 = mk[(size_t) n - 1];
        for (;;)
        {
            double tau = inv (pos);
            if (tau >= t1 - 0.02 * Pf) break;
            // se pasea un poco por la toma: asi no repite los mismos ciclos que su vecino
            const double edge = ease (std::min (tau - t0, t1 - tau) / (0.05 * sr)),
                         look = lim (tau + edge * 0.0042 * sr * wave (q.seed + 77u, pos / sr * 3.7), t0, t1);
            while (ix < n - 2 && look >= 0.5 * (mk[(size_t) ix] + mk[(size_t) ix + 1])) ++ix;
            while (ix > 0 && look < 0.5 * (mk[(size_t) ix - 1] + mk[(size_t) ix])) --ix;
            const int m = ix;
            const double sm = mk[(size_t) m], Pl = m > 0 ? sm - mk[(size_t) m - 1] : Pi, Pr = m < n - 1 ? mk[(size_t) m + 1] - sm : Pf;

            // que nota da ahora
            const double u = lim (tau / H - fa, 0.0, (double) T - 1);
            const int f0 = lim ((int) u, std::max (0, run.a - fa), std::min (T - 1, run.b - fa)), f1 = std::min ({ T - 1, run.b - fa, f0 + 1 });
            float pt = pitch[(size_t) f0];
            if (pitch[(size_t) f1] > 0 && pt > 0) pt += (float) (lim (u - f0, 0.0, 1.0)) * (pitch[(size_t) f1] - pt);
            if (pt <= 0) pt = (float) (69 + 12 * std::log2 (sr / (0.5 * (Pl + Pr)) / 440.0)) + interval (q.part, L.median, key, scale) + q.octave;
            const int nt = noteAt[(size_t) f0];
            const double sec = pos / sr;
            float cents = q.driftCents * (0.75f * wave (q.seed + 1u, sec * 0.8) + 0.5f * wave (q.seed + 2u, sec * 2.7)), db = 0;
            if (nt >= 0)
            {
                const auto& w = notes[(size_t) nt];
                const double into = (tau - w.s0 (H)) / sr, left = (w.s1 (H) - tau) / sr;
                // vibrato: entra despues de un rato y no en las notas cortas
                const double dep = ease ((into - q.vibDelay * 0.6) / 0.28) * ease ((into + left - 0.18) / 0.35);
                cents += (float) (q.vibCents * dep * std::sin (phase));
                db += (float) (0.022 * q.vibCents * dep * std::sin (phase + 0.6));
                if (scoop[(size_t) nt] > 0) cents -= 100.0f * scoop[(size_t) nt] * (float) std::exp (-std::max (0.0, into) / scoopT[(size_t) nt]);
                if (fall[(size_t) nt] > 0)
                {
                    const double z = 1 - left / fallT[(size_t) nt];
                    if (z > 0) cents -= 100.0f * fall[(size_t) nt] * (float) (z * z);
                }
                db += gain[(size_t) f0];
            }
            const double f = hzOf (pt + 0.01 * cents), step = sr / f * (1 + 0.0045 * q.rough * jit.g());
            phase += 2 * pi * (q.vibRate * (1 + 0.07 * wave (q.seed + 3u, sec * 0.9))) * step / sr;

            // el ciclo
            const int left = (int) std::ceil (Pl), right = (int) std::ceil (Pr), len = left + right + 1, ip = (int) std::floor (pos),
                      base = ip - left - at;
            ex.resize ((size_t) len);
            const double nor = std::min (1.0, (prevStep + step) / (Pl + Pr)), fr = pos - ip;
            const uint32_t no = noise + (uint32_t) (ip - left);
            for (int i = 0; i < len; ++i)
            {
                const double d = i - left - fr, z = d < 0 ? d / Pl : d / Pr;
                if (std::abs (z) >= 1)
                {
                    ex[(size_t) i] = 0;
                    continue;
                }
                const double sp = sm + d;
                const int si = lim ((int) (sp + 0.5), 0, N - 1);
                const float w = (float) (0.5 + 0.5 * std::cos (pi * z));
                ex[(size_t) i] = w * (cubic (lo, N, sp) + keep * hi[si] + mixN * he[si] * nH[(no + (uint32_t) i) & Hiss::mask]);
            }
            const float soft = 1 - sib[(size_t) f0] * (1 - hush); // si la ese ya empezo encima de la vocal, tambien aqui se calla
            speak (len, (int) std::lround (sm / H), (float) (soft * nor * std::pow (10.0, db / 20) * (1 + 0.05 * q.rough * jit.g())), base);
            for (int b = std::max (0, (ip - at) / 64); b <= std::min ((int) low.size() - 1, (ip + (int) step - at) / 64); ++b)
                low[(size_t) b] = (float) f;
            last = pos;
            prevStep = step;
            pos += step;
            ++k;
        }
        if (k == 0) continue;
        // donde hay vocal no suena la capa de consonantes
        const int m0 = (int) std::floor (q0 - Pi) - at, m1 = (int) std::ceil (last + Pf) - at;
        for (int i = std::max (0, m0); i <= std::min (length - 1, m1); ++i)
        {
            const double t = at + i, v = t < q0     ? 0.5 + 0.5 * std::cos (pi * lim ((q0 - t) / Pi, 0.0, 1.0))
                                         : t > last ? 0.5 + 0.5 * std::cos (pi * lim ((t - last) / Pf, 0.0, 1.0))
                                                    : 1.0;
            mask[(size_t) i] = std::min (mask[(size_t) i], (float) (1 - v));
        }
    }
    // --- por debajo de la nota no hay voz: lo que quede ahi es golpe o ruido
    {
        float hz = 0;
        for (auto& v : low) hz = v > 0 ? v : (v = hz);
        for (size_t b = low.size(); b-- > 0;) hz = low[b] > 0 ? low[b] : (low[b] = hz);
        double z[3][2]{}, cut = 0;
        static const double qs[3]{ 0.5176, 0.7071, 1.9319 };
        double k[3][3]{}; // b0, a1, a2 (b1 = -2 b0, b2 = b0)
        for (int b = 0; b * 64 < length; ++b)
        {
            const double want = lim (0.70 * low[(size_t) b], 45.0, 900.0);
            if (std::abs (want - cut) > 0.005 * want)
            {
                cut = cut <= 0 ? want : cut + 0.35 * (want - cut);
                const double w = 2 * pi * cut / sr, cw = std::cos (w), sw = std::sin (w);
                for (int j = 0; j < 3; ++j)
                {
                    const double al = sw / (2 * qs[j]), a0 = 1 + al;
                    k[j][0] = (1 + cw) / 2 / a0;
                    k[j][1] = -2 * cw / a0;
                    k[j][2] = (1 - al) / a0;
                }
            }
            for (int i = b * 64; i < std::min (length, (b + 1) * 64); ++i)
            {
                double x = out[(size_t) i] + 1e-20;
                for (int j = 0; j < 3; ++j)
                {
                    const double y = k[j][0] * x + z[j][0];
                    z[j][0] = -2 * k[j][0] * x - k[j][1] * y + z[j][1];
                    z[j][1] = k[j][0] * x - k[j][2] * y;
                    x = y;
                }
                out[(size_t) i] = (float) x;
            }
        }
    }
    // --- igual de fuerte que la voz guia en cada momento
    {
        const int step = H / 2, G = length / step + 2, R = 16; // despacio: que no levante la consonante que va delante
        std::vector<double> e ((size_t) G, 0.0);
        for (int g = 0; g < G; ++g)
            for (int i = std::max (0, g * step - step); i < std::min (length, g * step + step); ++i)
                e[(size_t) g] += (double) out[(size_t) i] * out[(size_t) i];
        std::vector<float> w ((size_t) G, -1.0f);
        for (int g = 0; g < G; ++g)
        {
            double a = 0, b = 0, sure = 0;
            for (int z = -R; z <= R; ++z)
            {
                const int j = g + z;
                if (j < 0 || j >= G) continue;
                const double t = at + (double) j * step;
                if (mask[(size_t) lim (j * step, 0, length - 1)] > 0.5f) continue;
                const double tau = inv (t);
                const int f = lim ((int) (tau / H) - fa, 0, T - 1);
                const double i = (R + 1 - std::abs (z)) * (1 - sib[(size_t) f]); // con una ese encima no se sabe cuanto mide la vocal
                a += i * std::pow (10.0, (c.dbAt (tau) + gain[(size_t) f]) / 10) * 2 * step;
                b += i * e[(size_t) j];
                sure += i;
            }
            if (sure > 1.5 && b > 1e-12) w[(size_t) g] = (float) lim (std::sqrt (a / b), 0.25, 4.0);
        }
        // donde no se pudo medir se sigue como venia
        for (int g = 0; g < G;)
        {
            if (w[(size_t) g] >= 0)
            {
                ++g;
                continue;
            }
            int e1 = g;
            while (e1 < G && w[(size_t) e1] < 0) ++e1;
            const float w0 = g > 0 ? w[(size_t) g - 1] : e1 < G ? w[(size_t) e1] : 1.0f, w1 = e1 < G ? w[(size_t) e1] : w0;
            for (int k = g; k < e1; ++k) w[(size_t) k] = w0 + (w1 - w0) * (float) (k - g + 1) / (float) (e1 - g + 1);
            g = e1;
        }
        for (int i = 0; i < length; ++i)
        {
            const int g = i / step;
            const float z = (float) (i - g * step) / (float) step;
            out[(size_t) i] *= w[(size_t) g] + z * (w[(size_t) g + 1] - w[(size_t) g]);
        }
    }
    // --- consonantes, soplos y colas: el mismo dibujo con ruido propio
    for (int j = 1; (j + 1) * H < length; ++j)
    {
        const int base = (j - 1) * H;
        if (mask[(size_t) (base + H)] < 0.02f && mask[(size_t) (base + H / 2)] < 0.02f && mask[(size_t) (base + H + H / 2)] < 0.02f) continue;
        const double tau = inv (at + j * H);
        const int f = (int) std::lround (tau / H);
        if (f < pc.a || f > pc.b || f >= F || ! L.live[(size_t) f]) continue; // lo de los tramos vecinos lo canta el suyo
        // si aqui casi no hay ese (cola de una vocal), se usa la voz y no el ruido
        const float faint = lim ((c.db[(size_t) f] - c.top + 56.0f) / 12.0f, 0.0f, 1.0f); // el ruido de fondo de la toma no se multiplica por veinte
        if (faint <= 0) continue;
        const float nz = share * sib[(size_t) (f - fa)], kp = 1 - nz, mx = std::sqrt (std::max (0.0f, 1 - kp * kp));
        const int src = (int) std::lround (tau) - H;
        ex.assign ((size_t) (2 * H), 0.0f);
        const uint32_t no = noise * 3u + (uint32_t) (at + base);
        for (int i = 0; i < 2 * H; ++i)
        {
            const int si = src + i;
            if (si < 0 || si >= N) continue;
            const float w = (float) (0.5 - 0.5 * std::cos (pi * (i + 0.5) / H)) * mask[(size_t) (base + i)];
            ex[(size_t) i] = w * (kp * (lo[si] + hi[si]) + mx * en[si] * nF[(no + (uint32_t) i) & Hiss::mask]);
        }
        speak (2 * H, f, faint * con[(size_t) lim (f - fa, 0, T - 1)], base);
    }
}
}

Take sing (const Lead& L, const Settings& s, const Cast& C, int piece, int threads, const std::atomic<bool>* cancel, const Each* each)
{
    Take t;
    if (piece < 0 || piece >= (int) L.pieces.size() || C.singers.empty()) return t;
    const auto& pc = L.pieces[(size_t) piece];
    const auto& S = styles()[(size_t) lim (s.style, 0, (int) styles().size() - 1)];
    const double sr = L.sr;
    const int H = L.hop, pre = L.early();
    t.at = pc.a * H - pre;
    t.length = (pc.b - pc.a + 1) * H + pre + spill (sr);
    const int n = (int) C.singers.size();
    const auto hs = hiss (sr);
    auto stop = [&] { return cancel != nullptr && cancel->load(); };

    // --- las gargantas de todos, una sola vez por tramo
    const int fa = std::max (0, pc.a - 1), fb = std::min (L.frames() - 1, pc.b + 1), T = fb - fa + 1, Q = L.P + 1;
    std::vector<Mouth> mouths (C.throats.size());
    for (auto& m : mouths)
    {
        m.Q = Q;
        m.rev.assign ((size_t) T * (size_t) Q, 0.0f);
        m.gain.assign ((size_t) T, 0.0f);
    }
    {
        const Bender bend (L);
        std::vector<std::vector<std::pair<int, float>>> maps;
        for (auto& q : C.throats) maps.push_back (bendMap (q, sr));
        const int chunk = 32;
        inParallel ((T + chunk - 1) / chunk, threads,
                    [&] (int j)
                    {
                        std::vector<float> e ((size_t) bins);
                        std::vector<double> r ((size_t) L.P + 1), A ((size_t) L.P + 1), tmp;
                        for (int f = j * chunk; f < std::min (T, (j + 1) * chunk); ++f)
                        {
                            if (stop() || ! L.live[(size_t) (fa + f)]) continue;
                            bend.look (fa + f, e.data());
                            for (size_t k = 0; k < mouths.size(); ++k)
                                bend.bend (e.data(), maps[k], C.throats[k], &mouths[k].rev[(size_t) f * (size_t) Q], mouths[k].gain[(size_t) f], r, A,
                                           tmp);
                        }
                    });
    }
    if (stop()) return {};
    for (const auto& q : C.singers)
        if (t.part[(size_t) q.part].l.empty())
        {
            t.part[(size_t) q.part].l.assign ((size_t) t.length, 0.0f);
            t.part[(size_t) q.part].r.assign ((size_t) t.length, 0.0f);
        }
    t.level.assign ((size_t) n, {});
    std::array<int, numParts> crowd{ {} };
    for (auto& q : C.singers) ++crowd[(size_t) q.part];
    std::mutex lock;
    const auto& hall = halls()[(size_t) lim (s.hall, 0, (int) halls().size() - 1)];
    const float topAmp = (float) std::pow (10.0, L.curve.top / 20);

    inParallel (n, threads,
                [&] (int i)
                {
                    if (stop()) return;
                    const auto& q = C.singers[(size_t) i];
                    std::vector<float> v;
                    sings (L, s, q, mouths[(size_t) q.throat], fa, pc, t.at, t.length, *hs, v);
                    if (stop()) return;
                    // --- su color, su fuerza y la distancia
                    const float push = s.effort - 0.45f;
                    Filt hp = Filt::high (sr, 100), a = Filt::peak (sr, q.eqHz[0], 1.1, q.eqDb[0]), b = Filt::peak (sr, q.eqHz[1], 1.3, q.eqDb[1]),
                         c = Filt::shelf (sr, 2400, q.tiltDb + push * 5.0f - 4.5f * q.z, true), d = Filt::peak (sr, 1700, 0.7, push * 5.0f),
                         e = Filt::shelf (sr, 260, -push * 4.0f - 2.0f * q.z, false);
                    const float drive = (0.5f + 2.2f * std::max (0.0f, s.effort) * (0.6f + 0.6f * q.rough)) / std::max (1e-4f, topAmp * 1.4f);
                    for (auto& y : v)
                    {
                        const float x = d (c (b (a (e (hp (y + 1e-18f))))));
                        // garganta apretada: aplasta los picos y saca armonicos
                        const float k = x * drive;
                        y = k / std::sqrt (1 + k * k) / drive;
                    }
                    if (each != nullptr && *each)
                    {
                        const std::lock_guard<std::mutex> g (lock);
                        (*each) (i, t.at, v);
                    }
                    auto& lv = t.level[(size_t) i];
                    lv.resize ((size_t) (t.length / H + 1), 0.0f);
                    for (int f = 0; f < (int) lv.size(); ++f)
                    {
                        double m = 0;
                        const int x0 = f * H, x1 = std::min (t.length, x0 + H);
                        for (int k = x0; k < x1; ++k) m += (double) v[(size_t) k] * v[(size_t) k];
                        lv[(size_t) f] = x1 > x0 ? (float) std::sqrt (m / (x1 - x0)) / topAmp : 0.0f;
                    }
                    // --- su sitio: un poco antes y mas claro en el oido de su lado, y los primeros rebotes de las paredes
                    const float back = same (q.octave, 0.0f) ? 1.0f : 0.85f, g = back * (float) std::pow (10.0, q.gainDb / 20) /
                                                                                 std::sqrt ((float) crowd[(size_t) q.part]) / (0.75f + 0.55f * q.z);
                    // el escenario se abre hacia los lados: en el centro solo quedan los que estan justo en el medio
                    const double pan = (q.x < 0 ? -0.95 : 0.95) * std::pow (std::abs (q.x), 0.48), th = (pan + 1) * pi / 4;
                    const float gl = g * (float) std::cos (th) * 1.4142f, gr = g * (float) std::sin (th) * 1.4142f;
                    const int itd = (int) std::lround (0.00032 * sr * pan);
                    const float shade = (float) (1 - std::exp (-2 * pi * (15000 - 9500 * std::abs (pan)) / sr));
                    std::vector<float> dull ((size_t) t.length), near ((size_t) t.length);
                    {
                        float z = 0, w = 0;
                        const float k = (float) (1 - std::exp (-2 * pi * 4800.0 / sr));
                        for (int j = 0; j < t.length; ++j)
                        {
                            z += shade * (v[(size_t) j] - z);
                            w += k * (v[(size_t) j] - w);
                            near[(size_t) j] = z;
                            dull[(size_t) j] = w;
                        }
                    }
                    struct Tap
                    {
                        int d;
                        float l, r;
                        const float* x;
                    };
                    std::vector<Tap> taps;
                    const bool rightSide = pan > 0;
                    taps.push_back ({ rightSide ? itd : 0, gl, 0, rightSide ? near.data() : v.data() });
                    taps.push_back ({ rightSide ? 0 : -itd, 0, gr, rightSide ? v.data() : near.data() });
                    {
                        Dice r (mix (q.seed, 401u));
                        const double X = 0.32 * hall.walls * q.x * 0.5, Y = 0.18 * hall.walls + 0.30 * hall.walls * q.z, W = 0.5 * hall.walls,
                                     B = 0.75 * hall.walls, d0 = std::sqrt (X * X + Y * Y);
                        const double im[5][2]{
                            { -2 * W - X, Y }, { 2 * W - X, Y }, { X, 2 * B - Y }, { X * 1.02, -0.4 * B - Y }, { X * 0.98 + 0.4, Y * 1.25 + 2.0 }
                        };
                        const float wet = 0.30f + 0.35f * q.z;
                        for (auto& p : im)
                        {
                            const double dist = std::sqrt (p[0] * p[0] + p[1] * p[1]) * (1 + 0.05 * r.g()),
                                         ang = lim (p[0] / (std::abs (p[1]) + 1.0), -1.0, 1.0), h = (ang + 1) * pi / 4;
                            const int dl = (int) lim ((dist - d0) / 343.0 * sr, 0.004 * sr, 0.150 * sr);
                            const float k = g * wet * (float) std::pow (d0 / dist, 0.8) * (r.u() < 0.5f ? -1.0f : 1.0f);
                            taps.push_back ({ dl, k * (float) std::cos (h) * 1.2f, k * (float) std::sin (h) * 1.2f, dull.data() });
                        }
                    }
                    const std::lock_guard<std::mutex> gd (lock);
                    float* ol = t.part[(size_t) q.part].l.data();
                    float* orr = t.part[(size_t) q.part].r.data();
                    for (auto& p : taps)
                    {
                        const int m = t.length - p.d;
                        if (! same (p.l, 0.0f))
                            for (int j = 0; j < m; ++j) ol[j + p.d] += p.l * p.x[j];
                        if (! same (p.r, 0.0f))
                            for (int j = 0; j < m; ++j) orr[j + p.d] += p.r * p.x[j];
                    }
                });
    if (stop()) return {};
    (void) S;
    return t;
}
} // namespace choir
