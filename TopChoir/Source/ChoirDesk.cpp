#include "ChoirEngine.h"
#include "ChoirMath.h"
#include <cstring>

// La sala, el color y el pegamento del coro
namespace choir
{
using ear::dot;
using ear::lim;
using ear::pi;

//==============================================================================
// SALA: ruido que se apaga, cada banda a su ritmo. Al no haber ecos que se repiten, no puede sonar a lata.
void Hall::prepare (double sr, int which, float width, uint32_t seed)
{
    const auto& h = halls()[(size_t) lim (which, 0, (int) halls().size() - 1)];
    D = sr > 60000 ? 4 : 2; // por encima de 11 kHz una sala ya no contesta
    const double fs = sr / D;
    const int pre = (int) (h.preMs * 0.001 * fs), body = (int) (h.seconds * std::max (1.0f, h.low) * 1.15 * fs),
              L = pre + body + (int) (2.4 * h.echoMs * 0.001 * fs);
    int size = 1;
    while (size < L) size <<= 1;
    const Fft big (size);
    // ruido en frecuencia: se le da color a cada banda y cada una se apaga a su ritmo
    static const double centre[8]{ 62, 125, 250, 500, 1000, 2000, 4000, 8000 };
    std::vector<float> ir[2]{ std::vector<float> ((size_t) size, 0.0f), std::vector<float> ((size_t) size, 0.0f) };
    std::vector<float> nr ((size_t) size), ni ((size_t) size), br ((size_t) size), bi ((size_t) size);
    Dice d (seed + (uint32_t) which * 97u);
    for (int i = 0; i < size; ++i)
    {
        nr[(size_t) i] = i < L ? d.g() : 0.0f;
        ni[(size_t) i] = i < L ? d.g() : 0.0f;
    }
    big.run (nr.data(), ni.data(), false);
    for (int b = 0; b < 8; ++b)
    {
        const double lo = b == 0 ? 0 : std::sqrt (centre[b - 1] * centre[b]), hi = b == 7 ? 1e9 : std::sqrt (centre[b] * centre[b + 1]);
        auto up = [] (double hz, double edge) { return edge <= 0 ? 1.0 : 1.0 / (1.0 + std::pow (edge / std::max (1e-3, hz), 8.0)); };
        for (int k = 0; k < size; ++k)
        {
            const double hz = (k <= size / 2 ? k : size - k) * fs / size;
            const float g = (float) (up (hz, lo) * (hi > 1e8 ? 1.0 : 1.0 - up (hz, hi)) * (hz < 130 ? std::pow (hz / 130, 2.0) : 1.0) /
                                     (1 + std::pow (hz / (double) h.bright, 4.0)));
            br[(size_t) k] = nr[(size_t) k] * g;
            bi[(size_t) k] = ni[(size_t) k] * g;
        }
        big.run (br.data(), bi.data(), true);
        const double c = centre[b],
                     t60 = h.seconds * (c <= 250    ? h.low
                                        : c >= 2000 ? 1 + (h.high - 1) * lim (std::log2 (c / 1000) / 3, 0.0, 1.0)
                                                    : 1.0),
                     k60 = 6.9078 / (t60 * fs);
        // los graves llegan casi iguales a los dos oidos
        const float same = (float) (c < 90    ? 0.95
                                    : c < 180 ? 0.80
                                    : c < 360 ? 0.50
                                    : c < 720 ? 0.20
                                              : 0.05) *
                           (1 - 0.0f * width),
                    other = std::sqrt (1 - same * same);
        for (int i = pre; i < L; ++i)
        {
            const double t = i - pre;
            const float e = (float) (std::exp (-k60 * t) * (1 - std::exp (-t / (h.bloomMs * 0.001 * fs))));
            const float a = br[(size_t) i], z = bi[(size_t) i];
            ir[0][(size_t) i] += e * a;
            ir[1][(size_t) i] += e * (same * a + other * z);
        }
    }
    if (h.echo > 0)
        for (auto& v : ir)
        {
            const int e = (int) (h.echoMs * 0.001 * fs);
            for (int i = L - 1; i >= 0; --i)
            {
                float x = v[(size_t) i];
                if (i >= e) x += h.echo * v[(size_t) (i - e)];
                if (i >= 2 * e) x += h.echo * h.echo * 0.8f * v[(size_t) (i - 2 * e)];
                v[(size_t) i] = x;
            }
        }
    double en = 0;
    for (auto& v : ir)
        for (int i = 0; i < L; ++i) en += (double) v[(size_t) i] * v[(size_t) i];
    const float norm = (float) std::sqrt (2.0 / std::max (1e-12, en));
    const int fade = L / 12;
    for (auto& v : ir)
        for (int i = 0; i < L; ++i) v[(size_t) i] *= norm * (i > L - fade ? 0.5f + 0.5f * (float) std::cos (pi * (i - L + fade) / fade) : 1.0f);

    // en pedazos, para pasar el coro entero de una vez
    block = 16384;
    N = 2 * block;
    slices = (L + block - 1) / block;
    length = L * D + 128;
    re.assign ((size_t) slices * 2, {});
    im.assign ((size_t) slices * 2, {});
    const Fft f (N);
    for (int c = 0; c < 2; ++c)
        for (int k = 0; k < slices; ++k)
        {
            auto &a = re[(size_t) (k * 2 + c)], &b = im[(size_t) (k * 2 + c)];
            a.assign ((size_t) N, 0.0f);
            b.assign ((size_t) N, 0.0f);
            for (int i = 0; i < block && k * block + i < L; ++i) a[(size_t) i] = ir[c][(size_t) (k * block + i)];
            f.run (a.data(), b.data(), false);
        }
}

void Hall::run (const float* l, const float* r, int n, float* outL, float* outR, const std::atomic<bool>* cancel) const
{
    if (N == 0 || n <= 0) return;
    const int R = 24 * D, m = (n + 2 * R) / D + 1;
    const auto taps = lowpassTaps (0.46 / D, R);
    std::vector<float> xl ((size_t) m), xr ((size_t) m), pad ((size_t) (n + 4 * R + D), 0.0f);
    for (int c = 0; c < 2; ++c)
    {
        std::copy (c ? r : l, (c ? r : l) + n, pad.begin() + 2 * R);
        std::fill (pad.begin() + 2 * R + n, pad.end(), 0.0f);
        auto& x = c ? xr : xl;
        for (int j = 0; j < m; ++j)
        {
            const int at = j * D; // centrada en at - R de la entrada
            x[(size_t) j] = at + 2 * R + 1 <= (int) pad.size() ? dot (taps.data(), pad.data() + at, 2 * R + 1) : 0.0f;
        }
    }
    const Fft f (N);
    const int blocks = (m + block - 1) / block, total = blocks + slices;
    // los dos lados viajan juntos en una sola transformada
    std::vector<std::vector<float>> hr ((size_t) slices, std::vector<float> ((size_t) N, 0.0f)), hi = hr;
    std::vector<float> yr ((size_t) N), yi ((size_t) N), ol ((size_t) ((total + 1) * block), 0.0f), orr = ol;
    for (int b = 0; b < total; ++b)
    {
        if (cancel != nullptr && cancel->load()) return;
        auto &a = hr[(size_t) (b % slices)], &z = hi[(size_t) (b % slices)];
        std::fill (a.begin(), a.end(), 0.0f);
        std::fill (z.begin(), z.end(), 0.0f);
        if (b < blocks)
        {
            for (int i = 0; i < block && b * block + i < m; ++i)
            {
                a[(size_t) i] = xl[(size_t) (b * block + i)];
                z[(size_t) i] = xr[(size_t) (b * block + i)];
            }
            f.run (a.data(), z.data(), false);
        }
        std::fill (yr.begin(), yr.end(), 0.0f);
        std::fill (yi.begin(), yi.end(), 0.0f);
        for (int k = 0; k < slices && k <= b; ++k)
        {
            if (b - k >= blocks) continue;
            const float *A = hr[(size_t) ((b - k) % slices)].data(), *Z = hi[(size_t) ((b - k) % slices)].data();
            const float *l0 = re[(size_t) (k * 2)].data(), *l1 = im[(size_t) (k * 2)].data(), *r0 = re[(size_t) (k * 2 + 1)].data(),
                        *r1 = im[(size_t) (k * 2 + 1)].data();
            for (int i = 0; i < N; ++i)
            {
                const int j = (N - i) & (N - 1);
                // se separan izquierda y derecha, cada una con su sala, y se vuelven a juntar
                const float Lr = 0.5f * (A[i] + A[j]), Li = 0.5f * (Z[i] - Z[j]), Rr = 0.5f * (Z[i] + Z[j]), Ri = 0.5f * (A[j] - A[i]);
                const float pr = Lr * l0[i] - Li * l1[i], pI = Lr * l1[i] + Li * l0[i], qr = Rr * r0[i] - Ri * r1[i], qi = Rr * r1[i] + Ri * r0[i];
                yr[(size_t) i] += pr - qi;
                yi[(size_t) i] += pI + qr;
            }
        }
        f.run (yr.data(), yi.data(), true);
        for (int i = 0; i < N; ++i)
        {
            const size_t at = (size_t) (b * block + i);
            if (at >= ol.size()) break;
            ol[at] += yr[(size_t) i];
            orr[at] += yi[(size_t) i];
        }
    }
    // de vuelta a la frecuencia de la voz
    const int T = n + length;
    std::vector<float> up ((size_t) (T + 4 * R + D), 0.0f);
    for (int c = 0; c < 2; ++c)
    {
        const auto& o = c ? orr : ol;
        float* out = c ? outR : outL;
        std::fill (up.begin(), up.end(), 0.0f);
        for (int j = 0; j < (int) o.size() && j * D < (int) up.size(); ++j) up[(size_t) (j * D)] = o[(size_t) j] * (float) D;
        for (int i = 0; i < T; ++i) out[i] += dot (taps.data(), up.data() + i, 2 * R + 1);
    }
}

//==============================================================================
Tone measure (const std::vector<const Take*>& takes, double sr, const std::array<float, numParts>& gain)
{
    Tone t;
    const int N = 4096;
    const Fft f (N);
    std::vector<float> a ((size_t) N), b ((size_t) N), w ((size_t) N);
    for (int i = 0; i < N; ++i) w[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * pi * (i + 0.5) / N));
    std::array<double, 8> e{ {} };
    for (const auto* k : takes)
        for (int at = 0; at + N <= k->length; at += N / 2)
        {
            std::fill (a.begin(), a.end(), 0.0f);
            std::fill (b.begin(), b.end(), 0.0f);
            for (int p = 0; p < numParts; ++p)
            {
                const auto& q = k->part[(size_t) p];
                if (q.l.empty() || gain[(size_t) p] <= 0) continue;
                for (int i = 0; i < N; ++i)
                {
                    a[(size_t) i] += gain[(size_t) p] * q.l[(size_t) (at + i)] * w[(size_t) i];
                    b[(size_t) i] += gain[(size_t) p] * q.r[(size_t) (at + i)] * w[(size_t) i];
                }
            }
            f.run (a.data(), b.data(), false);
            for (int i = 1; i < N / 2; ++i)
            {
                // las dos orejas juntas
                const double hz = i * sr / N, p = (double) a[(size_t) i] * a[(size_t) i] + (double) b[(size_t) i] * b[(size_t) i] +
                                                  (double) a[(size_t) (N - i)] * a[(size_t) (N - i)] +
                                                  (double) b[(size_t) (N - i)] * b[(size_t) (N - i)];
                const int o = (int) std::floor (std::log2 (hz / 125.0) + 0.5);
                if (o >= 0 && o < 8) e[(size_t) o] += p;
            }
        }
    double sum = 1e-12;
    for (double v : e) sum += v;
    for (int o = 0; o < 8; ++o) t.db[(size_t) o] = (float) (10 * std::log10 (e[(size_t) o] / sum + 1e-7));
    return t;
}

std::array<float, 8> toneFor (const Style& S, const Tone& t)
{
    std::array<float, 8> r{ {} };
    // lo que se compara es la forma, no el volumen: el centro (500 a 2 kHz) es la referencia
    float mean = 0;
    for (int o = 2; o < 5; ++o) mean += (S.tone[(size_t) o] - t.db[(size_t) o]) / 3;
    for (int o = 0; o < 8; ++o)
    {
        const float heard = lim ((t.db[(size_t) o] + 42.0f) / 10.0f, 0.0f, 1.0f); // donde no hay nada, no se sube nada
        const float d = 0.72f * (S.tone[(size_t) o] - t.db[(size_t) o] - mean);
        r[(size_t) o] = lim (d, -8.0f, 7.0f * heard);
    }
    r[0] = lim (r[0], -8.0f, 2.0f);
    return r;
}

float trimFor (const Lead& L)
{
    double e = 0;
    int n = 0;
    for (float d : L.curve.db)
        if (d > L.curve.top - 22)
        {
            e += std::pow (10.0, d / 10);
            ++n;
        }
    return n == 0 ? 1.0f : (float) lim (std::pow (10.0, (-20.0 - 10 * std::log10 (e / n + 1e-12)) / 20), 0.05, 60.0);
}

//==============================================================================
void Desk::Bq::peak (double fs, double hz, double q, double db)
{
    const double A = std::pow (10.0, db / 40), w = 2 * pi * std::min (hz, fs * 0.45) / fs, al = std::sin (w) / (2 * q), i = 1 / (1 + al / A);
    b0 = (1 + al * A) * i;
    b1 = a1 = -2 * std::cos (w) * i;
    b2 = (1 - al * A) * i;
    a2 = (1 - al / A) * i;
}
void Desk::Bq::shelf (double fs, double hz, double db, bool high)
{
    const double A = std::pow (10.0, db / 40), w = 2 * pi * std::min (hz, fs * 0.45) / fs, c = std::cos (w),
                 t = std::sin (w) * std::sqrt (2.0) * std::sqrt (A), k = high ? -1.0 : 1.0, i = 1 / ((A + 1) + k * (A - 1) * c + t);
    b0 = A * ((A + 1) - k * (A - 1) * c + t) * i;
    b1 = k * 2 * A * ((A - 1) - k * (A + 1) * c) * i;
    b2 = A * ((A + 1) - k * (A - 1) * c - t) * i;
    a1 = -k * 2 * ((A - 1) + k * (A + 1) * c) * i;
    a2 = ((A + 1) + k * (A - 1) * c - t) * i;
}
void Desk::Bq::hp (double fs, double hz)
{
    const double w = 2 * pi * hz / fs, c = std::cos (w), al = std::sin (w) / std::sqrt (2.0), i = 1 / (1 + al);
    b0 = b2 = (1 + c) / 2 * i;
    b1 = -(1 + c) * i;
    a1 = -2 * c * i;
    a2 = (1 - al) * i;
}

void Desk::prepare (double fs)
{
    sr = fs;
    stemBanks.clear();
    reset();
}
void Desk::reset()
{
    at = aim;
    bank = {};
    tune (bank);
    for (auto& b : stemBanks)
    {
        b = {};
        tune (b);
    }
    env = 0;
    g = 1;
}
void Desk::set (const Set& s)
{
    for (size_t k = 0; k < 8; ++k) aim[k] = s.tone[k];
    // microfono: un toque de color
    static const float mic[5][3]{ { 1.2f, 1.6f, 1.4f }, { 0.0f, 0.8f, 1.2f }, { 1.8f, -1.0f, -5.0f }, { -2.0f, 3.2f, -2.5f }, { 1.6f, 0.8f, -1.8f } };
    const auto* m = mic[lim (s.mic, 0, 4)];
    aim[8] = m[0];
    aim[9] = m[1];
    aim[10] = m[2] + 7.0f * s.bright;
    aim[11] = s.glue;
    aim[12] = s.heat;
    aim[13] = s.width;
}
bool Desk::slide()
{
    bool moved = false;
    for (size_t k = 0; k < at.size(); ++k)
    {
        const float d = aim[k] - at[k];
        if (same (d, 0.0f)) continue;
        at[k] = std::abs (d) < 0.004f ? aim[k] : at[k] + 0.10f * d;
        moved = moved || k < 11;
    }
    return moved;
}
void Desk::tune (Bank& v) const
{
    static const double hz[8]{ 125, 250, 500, 1000, 2000, 4000, 8000, 14000 };
    v[0].hp (sr, 70);
    v[1].shelf (sr, 170, at[0], false);
    for (size_t k = 1; k < 7; ++k) v[k + 1].peak (sr, hz[k], 0.95, at[k]);
    v[8].shelf (sr, 10500, at[7], true);
    v[9].shelf (sr, 190, at[8], false);
    v[10].peak (sr, 4600, 0.8, at[9]);
    v[11].shelf (sr, 7500, at[10], true);
    v[12].shelf (sr, 330, -6.0, false); // va en el lado: los graves, mas al centro
}
void Desk::eq (float* l, float* r, int n, Bank& v)
{
    for (size_t k = 0; k + 1 < bands; ++k)
        for (int i = 0; i < n; ++i)
        {
            l[i] = v[k].run (0, l[i]);
            r[i] = v[k].run (1, r[i]);
        }
    auto& low = v[bands - 1];
    for (int i = 0; i < n; ++i)
    {
        const float m = 0.5f * (l[i] + r[i]), s = low.run (0, 0.5f * (l[i] - r[i]));
        l[i] = m + s;
        r[i] = m - s;
    }
}
// compresor lento y suave: junta a la gente sin aplastarla. El coro ya entra con el volumen parejo (-20 dB de media)
float Desk::gainFor (float l, float r)
{
    const float x = 0.5f * (l * l + r * r);
    const float up = (float) (1 - std::exp (-1 / (0.018 * sr))), down = (float) (1 - std::exp (-1 / (0.170 * sr)));
    env += (x > env ? up : down) * (x - env);
    const float db = 10.0f * std::log10 (env + 1e-9f), over = db + 23.0f, knee = 9.0f;
    const float o = over <= -knee ? 0.0f : over >= knee ? over : (over + knee) * (over + knee) / (4 * knee);
    const float want = (float) std::pow (10.0, -o * at[11] * 0.62f / 20.0);
    g += (float) (1 - std::exp (-1 / (0.004 * sr))) * (want - g);
    return g;
}
void Desk::process (float* l, float* r, int n)
{
    for (int from = 0; from < n; from += 64)
    {
        const int m = std::min (64, n - from);
        const float wide = at[13];
        if (slide()) tune (bank);
        float *a = l + from, *b = r + from;
        eq (a, b, m, bank);
        const float make = (float) std::pow (10.0, at[11] * 3.2 / 20), k = 4.4f * at[12];
        for (int i = 0; i < m; ++i)
        {
            const float c = gainFor (a[i], b[i]) * make, w = wide + (at[13] - wide) * (float) (i + 1) / 64.0f;
            const float mid = 0.5f * (a[i] + b[i]), s = 0.5f * (a[i] - b[i]) * w, x = (mid + s) * c, y = (mid - s) * c;
            // calor: redondea los picos con la misma mano para los dos lados
            const float p = std::max (std::abs (x), std::abs (y)), h = 1.0f / std::sqrt (1 + k * p * p);
            a[i] = x * h;
            b[i] = y * h;
        }
    }
}
void Desk::processStems (std::vector<std::pair<float*, float*>>& stems, int n)
{
    if (stemBanks.size() != stems.size())
    {
        stemBanks.assign (stems.size(), {});
        for (auto& b : stemBanks) tune (b);
    }
    for (int from = 0; from < n; from += 64)
    {
        const int m = std::min (64, n - from);
        const float wide = at[13];
        if (slide())
            for (auto& b : stemBanks) tune (b);
        for (size_t j = 0; j < stems.size(); ++j) eq (stems[j].first + from, stems[j].second + from, m, stemBanks[j]);
        const float make = (float) std::pow (10.0, at[11] * 3.2 / 20), k = 4.4f * at[12];
        for (int i = from; i < from + m; ++i)
        {
            float L = 0, R = 0;
            for (auto& q : stems)
            {
                L += q.first[i];
                R += q.second[i];
            }
            const float c = gainFor (L, R) * make, w = wide + (at[13] - wide) * (float) (i - from + 1) / 64.0f;
            const float mid = 0.5f * (L + R), s = 0.5f * (L - R) * w, p = std::max (std::abs (mid + s), std::abs (mid - s)) * c,
                        h = c / std::sqrt (1 + k * p * p);
            for (auto& q : stems)
            {
                const float mm = 0.5f * (q.first[i] + q.second[i]), ss = 0.5f * (q.first[i] - q.second[i]) * w;
                q.first[i] = (mm + ss) * h;
                q.second[i] = (mm - ss) * h;
            }
        }
    }
}
} // namespace choir
