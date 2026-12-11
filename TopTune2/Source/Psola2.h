#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

namespace tt2
{
//==============================================================================
// TD-PSOLA de Top Tune 2: igual al de Top Tune pero con el alineado de marcas fraccionario
// (el tono de salida queda exacto: error < 0.1 cent).
class Psola2
{
public:
    static constexpr double minFreq = 80.0;      // voz mas grave por defecto (configure() puede cambiarla)
    // minFreq: voz mas grave soportada; maxFormant: rango de formantes; refine: alinear marcas por correlacion
    void configure (double minF, double maxForm, bool refineMarks) noexcept { minF_ = minF; maxFormant = maxForm; refine = refineMarks; }

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        G = std::ceil (sr / minF_);
        // el alineado de marcas necesita 1/8 de periodo extra de anticipacion
        L = std::ceil (G * maxFormant + G * (refine ? 0.65 : 0.5) + 4.0);
        int size = 1;
        while (size < (int) (L + 3 * G + 16)) size <<= 1;
        inL.assign ((size_t) size, 0.0f); inR.assign ((size_t) size, 0.0f);
        outL.assign ((size_t) size, 0.0f); outR.assign ((size_t) size, 0.0f);
        weight.assign ((size_t) size, 0.0f);
        mask = size - 1;
        scores.reserve ((size_t) (2 * (int) (G * 0.125) + 8));
        envCoef = (float) (1.0 - std::exp (-1.0 / (0.025 * sr)));
        gainCoef = (float) (1.0 - std::exp (-1.0 / (0.03 * sr)));
        reset();
    }

    void reset()
    {
        std::fill (inL.begin(), inL.end(), 0.0f);  std::fill (inR.begin(), inR.end(), 0.0f);
        std::fill (outL.begin(), outL.end(), 0.0f); std::fill (outR.begin(), outR.end(), 0.0f);
        std::fill (weight.begin(), weight.end(), 0.0f);
        t = 0; nextSynth = 0.0; mark = 0.0; havePrev = false; haveMeas = false; measT = 0.0;
        pIn = pOut = 0.0f; lvl = 1.0f;
    }

    int getLatency() const noexcept { return (int) (L + G); }
    int getLookahead() const noexcept { return (int) L; }
    // Resync: con el tono sin cambios, las marcas vuelven a caer exactamente sobre la senal original
    // (la salida pasa a ser identica a la entrada retrasada -> se puede empalmar con el original sin peine)
    void setResync (bool r) noexcept { resync = r; }
    // Mantener el volumen: compara la energia de salida con la de la entrada en el mismo instante
    void setLevelKeeper (bool k) noexcept { keepLevel = k; }

    // period: periodo detectado en muestras (<= 0 si no hay voz)
    inline void process (float& l, float& r, bool stereo, double period, double ratio, double formant) noexcept
    {
        inL[(size_t) (t & mask)] = l;
        if (stereo) inR[(size_t) (t & mask)] = r;

        if ((double) t >= nextSynth)
        {
            double T = period > 0.0 ? period : sr * 0.006;
            T = std::clamp (T, sr / 1100.0, G);
            ratio = std::clamp (ratio, 0.25, 4.0);
            formant = std::clamp (formant, 1.0 / maxFormant, maxFormant);

            const double target = (double) t - L;

            if (std::abs (target - mark) > 2.0 * T || period <= 0.0) { if (std::abs (target - mark) > 2.0 * T) mark = target; havePrev = false; }
            // primera marca con voz: se centra en el pulso del ciclo (donde hay mas energia). Asi cada grano
            // queda centrado en un pulso y los granos se suman sin cancelarse.
            if (period > 0.0 && ! havePrev && target - mark <= 0.5 * T) { mark = snapToPulse (mark, T); havePrev = true; }
            while (target - mark > 0.5 * T)
            {
                const double prev = mark;
                mark += T;
                if (period > 0.0 && ! havePrev) mark = snapToPulse (mark, T);
                // marcas sincronizadas con el ciclo real de la voz: evita la aspereza cuando el periodo estimado se desvia
                if (refine && period > 0.0 && havePrev)
                {
                    mark = refineMark (prev, mark, T);
                    // periodo real alrededor de la marca: promedio del ciclo anterior y del siguiente (centrado,
                    // sin atraso). Con el se espacian los granos de salida: el tono de salida es exactamente el de
                    // entrada por la relacion pedida (el vibrato natural no se achica).
                    const double nxt = refineMark (mark, mark + T, T);
                    const double adv = 0.5 * (nxt - prev);
                    if (adv > 0.8 * T && adv < 1.25 * T) { measT = adv; haveMeas = true; }
                }
                havePrev = period > 0.0;
            }
            if (period <= 0.0 || ! havePrev) haveMeas = false;
            const double Ts = (haveMeas && std::abs (measT - T) < 0.2 * T) ? measT : T;
            const double H = Ts / ratio;
            // Con voz: grano de 2 periodos (PSOLA clasico). Sin voz: grano mas largo para no "picar".
            const double half = period > 0.0 ? T : std::min (G, std::max (T, H));
            if (resync)
            {
                if (period <= 0.0) mark = target;
                else mark -= std::clamp (mark - target, -T * 0.125, T * 0.125);
            }

            // ganancia de la superposicion: ventanas Hann de semiancho 'half' cada H muestras suman half/H.
            // Los granos se suman en parte en fase y en parte no; el resto lo corrige el control de volumen (keepLevel).
            const double scale = period > 0.0 ? std::pow (std::min (1.0, H / half), 0.6) : std::min (1.0, std::sqrt (H / half));
            const long long c = t + (long long) G;
            const int hl = (int) half;
            // coseno por recurrencia (rotacion) en vez de std::cos en cada muestra
            const double dth = 3.14159265358979 / half;
            double cr = std::cos (-dth * hl), ci = std::sin (-dth * hl);
            const double rr = std::cos (dth), ri = std::sin (dth);
            for (int k = -hl; k <= hl; ++k)
            {
                const float w = (float) (scale * (0.5 + 0.5 * cr));
                const double tmp = cr * rr - ci * ri; ci = cr * ri + ci * rr; cr = tmp;
                const double src = mark + (double) k * formant;
                const size_t o = (size_t) ((c + k) & mask);
                weight[o] += w;
                outL[o] += w * read (inL, src);
                if (stereo) outR[o] += w * read (inR, src);
            }
            nextSynth += std::max (8.0, H);
        }

        const size_t idx = (size_t) (t & mask);
        // At a note change, adjacent Hann grains have different lengths and
        // spacings. Normalize their actual overlap on the synthesis timeline.
        const float norm = 1.0f / std::max (0.35f, weight[idx]);
        weight[idx] = 0.0f;
        float ol = outL[idx] * norm, orr = stereo ? outR[idx] * norm : 0.0f;
        outL[idx] = 0.0f; if (stereo) outR[idx] = 0.0f;
        if (keepLevel)
        {
            // energia de la entrada en el mismo instante de la salida (t - latencia)
            const size_t ri2 = (size_t) ((t - (long long) (L + G)) & mask);
            const float xi = stereo ? 0.5f * (inL[ri2] + inR[ri2]) : inL[ri2];
            const float xo = stereo ? 0.5f * (ol + orr) : ol;
            pIn += (xi * xi - pIn) * envCoef;
            pOut += (xo * xo - pOut) * envCoef;
            float tg = 1.0f;
            if (pIn > 1.0e-8f && pOut > 1.0e-8f && ! resync) tg = std::clamp (std::sqrt (pIn / pOut), 0.75f, 1.33f);
            lvl += (tg - lvl) * gainCoef;
            ol *= lvl; orr *= lvl;
        }
        l = ol; if (stereo) r = orr;
        ++t;
    }

private:
    // posicion (entera) de mas energia de la senal dentro de medio periodo alrededor de 'pos'
    double snapToPulse (double pos, double T) const noexcept
    {
        const int hw = std::max (1, (int) (T * 0.5)), sw = std::max (1, (int) (T * 0.06));
        const long long c = (long long) std::llround (pos);
        double best = -1.0; long long bp = c;
        for (long long n = c - hw; n <= c + hw; ++n)
        {
            double e = 0.0;
            for (int j = -sw; j <= sw; ++j) { const float v = inL[(size_t) ((n + j) & mask)]; e += (double) v * v; }
            if (e > best) { best = e; bp = n; }
        }
        return (double) bp;
    }

    // busca, cerca de la marca prevista, el desplazamiento (con fraccion de muestra) cuyo ciclo mas se parece
    // al ciclo anterior. Compara posiciones fraccionarias: asi las marcas avanzan exactamente un periodo real
    // y el tono de salida no se corre (la busqueda con posiciones enteras lo desviaba unos cents).
    double refineMark (double prev, double predicted, double T) const noexcept
    {
        const int range = std::max (1, (int) (T * 0.125));
        const int halfLen = std::max (4, (int) (T * 0.5));
        const int step = halfLen > 64 ? 2 : 1;
        // Every candidate must inspect real samples, including the fractional
        // read's right neighbour. Beyond t the ring still holds an older cycle.
        const int end = std::min (halfLen, (int) std::floor ((double) t - predicted) - range);
        if (end <= 0) return predicted;
        double sc[3] { -1.0e30, -1.0e30, -1.0e30 };
        double best = -1.0e30; int bestD = 0;
        std::vector<double>& s = scores; s.assign ((size_t) (2 * range + 1), -1.0e30);
        for (int d = -range; d <= range; ++d)
        {
            double num = 0.0, e = 1.0e-9;
            for (int j = -halfLen; j < end; j += step)
            {
                const float a = read (inL, prev + j), b = read (inL, predicted + d + j);
                num += (double) a * b; e += (double) b * b;
            }
            const double score = num / std::sqrt (e);
            s[(size_t) (d + range)] = score;
            if (score > best) { best = score; bestD = d; }
        }
        double frac = 0.0;
        if (bestD > -range && bestD < range)
        {
            sc[0] = s[(size_t) (bestD + range - 1)]; sc[1] = best; sc[2] = s[(size_t) (bestD + range + 1)];
            const double den = sc[0] - 2.0 * sc[1] + sc[2];
            if (den < -1.0e-12) frac = std::clamp (0.5 * (sc[0] - sc[2]) / den, -0.5, 0.5);
        }
        return predicted + (double) bestD + frac;
    }

    inline float read (const std::vector<float>& b, double pos) const noexcept
    {
        const double fl = std::floor (pos);
        const float f = (float) (pos - fl);
        const long long i = (long long) fl;
        const float a = b[(size_t) (i & mask)], c = b[(size_t) ((i + 1) & mask)];
        return a + f * (c - a);
    }

    double minF_ = minFreq, maxFormant = 1.336;
    bool refine = false, havePrev = false, resync = false, keepLevel = true, haveMeas = false;
    double measT = 0.0;
    float pIn = 0.0f, pOut = 0.0f, lvl = 1.0f, envCoef = 0.001f, gainCoef = 0.001f;
    double sr = 44100.0, G = 630.0, L = 1160.0;
    std::vector<float> inL, inR, outL, outR, weight;
    mutable std::vector<double> scores;
    long long t = 0, mask = 0;
    double nextSynth = 0.0, mark = 0.0;
};

} // namespace tt2
