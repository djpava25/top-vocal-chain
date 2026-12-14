#pragma once
// TOP GENESIS: el oido. Escucha una cancion (un archivo que arrastras al plugin, o el master en vivo con
// Top Genesis Oido) y saca su tono, su tempo, su energia y que zonas del espectro estan vacias.
// Con eso propone sonidos que encajen con la cancion: no al azar, sino donde hay espacio y con el estilo que suena.
// Lo usan el sintetizador y el plugin Top Genesis Oido (sin internet, todo aqui).
#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <memory>
#include <cstring>
#include "GenesisAI.h"

namespace gen::listen
{
// Lo que se oyo (sumas con olvido). Es un bloque fijo de numeros: asi Top Genesis Oido se lo pasa al sintetizador
// por un archivo pequeno, aunque esten en procesos distintos.
struct Summary
{
    static constexpr juce::uint32 kMagic = 0x31474f54u;   // "TOG1"
    juce::uint32 magic = kMagic, version = 1;
    double chroma[12] {};       // notas que suenan (medios)
    double bass[12] {};         // notas del grave
    double band[6] {};          // energia: sub, grave, medio-grave, medio, presencia, aire
    double frames = 0;          // cuadros con sonido
    double onsets = 0;          // golpes
    double seconds = 0;         // segundos con sonido
    double centroid = 0;        // suma del centro de brillo (Hz)
    double loud = 0;            // suma de energia de los cuadros
    double bpm = 0;             // tempo (0 = no se sabe)
    double bpmFromHost = 0;     // 1 = lo dijo FL Studio
    double heard = 0;           // segundos escuchados en total (sin olvido)
    juce::int64 stampMs = 0;    // cuando se escribio
    juce::uint32 seq = 0, spare = 0;
    bool valid() const { return magic == kMagic && version == 1 && frames > 4; }
};

inline const char* noteName (int pc)
{
    static const char* n[] { "Do", "Do#", "Re", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si" };
    return n[((pc % 12) + 12) % 12];
}
inline bool inScale (int pc, int root, bool minor)
{
    static const int maj[] { 1,0,1,0,1,1,0,1,0,1,0,1 }, mnr[] { 1,0,1,1,0,1,0,1,1,0,1,0 };
    const int d = (((pc - root) % 12) + 12) % 12;
    return (minor ? mnr : maj)[d] != 0;
}
// nota que esta fuera de la escala -> la de abajo (asi los acordes salen de la escala: tercera mayor sobre un grado menor baja a menor)
inline int snapToScale (int note, int root, bool minor)
{
    for (int k = 0; k < 3; ++k) if (inScale (note - k, root, minor)) return note - k;
    return note;
}

//==============================================================================
class Analyzer
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate > 1000 ? sampleRate : 48000.0;
        order = sr > 60000 ? 13 : 12; N = 1 << order; hop = N / 2;
        fft = std::make_unique<juce::dsp::FFT> (order);
        win.resize ((size_t) N); for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) N);
        in.assign ((size_t) N, 0.0f); work.assign ((size_t) N * 2, 0.0f);
        decim = std::max (1, (int) std::lround (sr / 6000.0)); bsr = sr / decim;
        bfft = std::make_unique<juce::dsp::FFT> (12); bN = 4096; bHop = 2048;
        bwin.resize ((size_t) bN); for (int i = 0; i < bN; ++i) bwin[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) bN);
        bin.assign ((size_t) bN, 0.0f); bwork.assign ((size_t) bN * 2, 0.0f);
        oHop = std::max (64, (int) std::lround (sr * 0.01));
        aLo = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 150.0f / (float) sr);
        aHi = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 3000.0f / (float) sr);
        env.assign (kEnv, 0.0f);
        reset();
    }
    void reset()
    {
        s = Summary();
        std::fill (in.begin(), in.end(), 0.0f); pos = 0;
        std::fill (bin.begin(), bin.end(), 0.0f); bpos = 0; dacc = 0; dcount = 0;
        lpLo = lpHi = 0; eL = eM = eH = 0; oCount = 0; sL = sM = sH = -10; for (int i = 0; i < 4; ++i) hL[i] = hM[i] = hH[i] = -10; hist = 0; envPos = 0; envFill = 0; sinceOnset = 1000;
        std::fill (env.begin(), env.end(), 0.0f);
    }
    // olvido: lo de hace "seconds" pesa la mitad (0 = nunca olvida, para un archivo)
    void setHalfLife (double seconds) { halfLife = seconds; }

    void push (const float* x, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float v = x[i];
            in[(size_t) pos++] = v;
            if (pos == N) { mainFrame(); std::memmove (in.data(), in.data() + hop, sizeof (float) * (size_t) (N - hop)); pos = N - hop; }
            dacc += v;
            if (++dcount == decim)
            {
                bin[(size_t) bpos++] = dacc / (float) decim; dacc = 0; dcount = 0;
                if (bpos == bN) { bassFrame(); std::memmove (bin.data(), bin.data() + bHop, sizeof (float) * (size_t) (bN - bHop)); bpos = bN - bHop; }
            }
            // envolvente de golpes: energia en tres bandas
            lpLo += aLo * (v - lpLo); lpHi += aHi * (v - lpHi);
            const float lo = lpLo, hi = v - lpHi, mid = lpHi - lpLo;
            eL += lo * lo; eM += mid * mid; eH += hi * hi;
            if (++oCount == oHop) onsetFrame();
        }
        s.heard += (double) n / sr;
    }

    const Summary& summary() const { return s; }
    Summary& summary() { return s; }

    // tempo por autocorrelacion de los golpes (0 si no hay suficiente)
    double estimateTempo() const
    {
        const int len = std::min (envFill, kEnv);
        const double hopSec = (double) oHop / sr;
        if ((double) len * hopSec < 4.0) return 0.0;
        std::vector<float> e ((size_t) len);
        for (int i = 0; i < len; ++i) e[(size_t) i] = env[(size_t) ((envPos - len + i + kEnv * 2) % kEnv)];
        double mean = 0; for (float v : e) mean += v; mean /= len;
        for (auto& v : e) v = (float) (v - mean);
        const int lagMin = (int) std::floor (60.0 / (200.0 * hopSec)), lagMax = (int) std::ceil (60.0 / (55.0 * hopSec));
        auto ac = [&] (int lag) { if (lag <= 0 || lag >= len) return 0.0; double a = 0; for (int i = lag; i < len; ++i) a += (double) e[(size_t) i] * e[(size_t) (i - lag)]; return a / (len - lag); };
        std::vector<double> A ((size_t) (lagMax * 2 + 2), 0.0);
        for (int l = 1; l < (int) A.size(); ++l) A[(size_t) l] = ac (l);
        double best = -1e30; int bl = 0;
        for (int l = lagMin; l <= lagMax; ++l)
        {
            const double bpm = 60.0 / (l * hopSec);
            const double prior = std::exp (-0.5 * std::pow (std::log2 (bpm / 115.0) / 0.9, 2.0));
            const double sc = (A[(size_t) l] + 0.5 * A[(size_t) std::min ((int) A.size() - 1, l * 2)] + 0.25 * (l / 2 > 0 ? A[(size_t) (l / 2)] : 0.0)) * (0.6 + 0.4 * prior);
            if (sc > best) { best = sc; bl = l; }
        }
        if (bl <= 0) return 0.0;
        double d = 0;
        if (bl > 1 && bl + 1 < (int) A.size())
        {
            const double y0 = A[(size_t) bl - 1], y1 = A[(size_t) bl], y2 = A[(size_t) bl + 1];
            const double den = y0 - 2 * y1 + y2;
            if (std::abs (den) > 1e-12) d = juce::jlimit (-0.5, 0.5, 0.5 * (y0 - y2) / den);
        }
        return 60.0 / ((bl + d) * hopSec);
    }

private:
    static constexpr int kEnv = 1800;    // 18 s de golpes
    double sr = 48000.0, halfLife = 0.0;
    int order = 12, N = 4096, hop = 2048;
    std::unique_ptr<juce::dsp::FFT> fft, bfft;
    std::vector<float> win, in, work, bwin, bin, bwork, env;
    int pos = 0, decim = 8, bN = 4096, bHop = 2048, bpos = 0, dcount = 0;
    double bsr = 6000.0;
    float dacc = 0;
    int oHop = 480, oCount = 0, envPos = 0, envFill = 0, sinceOnset = 1000;
    float aLo = 0, aHi = 0, lpLo = 0, lpHi = 0, eL = 0, eM = 0, eH = 0, sL = -10, sM = -10, sH = -10, hL[4] {}, hM[4] {}, hH[4] {};
    int hist = 0;
    Summary s;

    double forget (int samples) const { return halfLife > 0 ? std::pow (0.5, (double) samples / (sr * halfLife)) : 1.0; }

    void onsetFrame()
    {
        const float n = (float) oCount; oCount = 0;
        const float tot = (eL + eM + eH) / n;
        const float fl = tot * 0.003f + 1e-10f;        // una banda casi vacia no cuenta como golpe
        const float l = std::log10 (eL / n + fl), m = std::log10 (eM / n + fl), h = std::log10 (eH / n + fl);
        eL = eM = eH = 0;
        // energia suavizada y comparada con la de hace 30 ms: los batidos entre notas no cuentan como golpes
        sL += 0.5f * (l - sL); sM += 0.5f * (m - sM); sH += 0.5f * (h - sH);
        const int q = (hist + 1) % 4;      // hace 3 cuadros
        float o = 0;
        if (tot > 1e-8f) o = std::max (0.0f, sL - hL[q]) * 0.8f + std::max (0.0f, sM - hM[q]) + std::max (0.0f, sH - hH[q]) * 1.2f;
        hL[hist] = sL; hM[hist] = sM; hH[hist] = sH; hist = (hist + 1) % 4;
        const float lastO = env[(size_t) ((envPos - 1 + kEnv) % kEnv)];
        env[(size_t) envPos] = o; envPos = (envPos + 1) % kEnv; ++envFill;
        // golpe: pico claro sobre el promedio reciente
        ++sinceOnset;
        if (tot > 1e-8f && envFill > 50)
        {
            double mean = 0; for (int i = 1; i <= 50; ++i) mean += env[(size_t) ((envPos - 1 - i + kEnv) % kEnv)];
            mean /= 50.0;
            if (o > mean * 1.6 + 0.25 && o >= lastO && sinceOnset > 8) { s.onsets += 1.0; sinceOnset = 0; }
        }
    }

    void mainFrame()
    {
        double e = 0; for (int i = 0; i < N; ++i) e += (double) in[(size_t) i] * in[(size_t) i];
        e /= N;
        if (e < 1e-8) return;                       // silencio (-80 dB): no cuenta
        const double k = forget (hop);
        if (k < 1.0)
        {
            for (auto& v : s.chroma) v *= k; for (auto& v : s.band) v *= k;
            s.frames *= k; s.onsets *= k; s.seconds *= k; s.centroid *= k; s.loud *= k;
        }
        for (int i = 0; i < N; ++i) work[(size_t) i] = in[(size_t) i] * win[(size_t) i];
        std::fill (work.begin() + N, work.end(), 0.0f);
        fft->performFrequencyOnlyForwardTransform (work.data(), true);
        const double binHz = sr / N;
        static const double edges[] { 20, 60, 200, 800, 3000, 8000, 16000 };
        double cs = 0, cw = 0, mx = 0;
        for (int b = 1; b < N / 2; ++b)
        {
            const double f = b * binHz, m = work[(size_t) b];
            if (f < 20 || f > 16000) continue;
            const double p = m * m;
            for (int j = 0; j < 6; ++j) if (f >= edges[j] && f < edges[j + 1]) { s.band[j] += p; break; }
            cs += f * m; cw += m;
            if (f > 100 && f < 4000) mx = std::max (mx, m);
        }
        if (cw > 0) s.centroid += cs / cw;
        // notas: picos del espectro entre 100 Hz y 4 kHz
        double fr[12] {}; double tot = 0;
        for (int b = 2; b < N / 2 - 1; ++b)
        {
            const double f = b * binHz; if (f < 100 || f > 4000) continue;
            const double m = work[(size_t) b];
            if (m < mx * 0.06 || m <= work[(size_t) b - 1] || m < work[(size_t) b + 1]) continue;
            const double y0 = std::log (work[(size_t) b - 1] + 1e-9), y1 = std::log (m + 1e-9), y2 = std::log (work[(size_t) b + 1] + 1e-9);
            const double den = y0 - 2 * y1 + y2; const double d = std::abs (den) > 1e-12 ? juce::jlimit (-0.5, 0.5, 0.5 * (y0 - y2) / den) : 0.0;
            const double pitch = 69.0 + 12.0 * std::log2 ((b + d) * binHz / 440.0);
            const double rp = std::round (pitch), off = std::abs (pitch - rp);
            if (off > 0.4) continue;
            const int pc = (((int) rp % 12) + 12) % 12;
            const double w = std::sqrt (m) * (1.0 - off * 1.5);
            fr[pc] += w; tot += w;
        }
        if (tot > 0) for (int i = 0; i < 12; ++i) s.chroma[i] += fr[i] / tot;
        s.loud += e; s.frames += 1.0; s.seconds += (double) hop / sr;
    }

    void bassFrame()
    {
        double e = 0; for (int i = 0; i < bN; ++i) e += (double) bin[(size_t) i] * bin[(size_t) i];
        e /= bN;
        if (e < 1e-8) return;
        const double k = halfLife > 0 ? std::pow (0.5, (double) bHop / (bsr * halfLife)) : 1.0;
        if (k < 1.0) for (auto& v : s.bass) v *= k;
        for (int i = 0; i < bN; ++i) bwork[(size_t) i] = bin[(size_t) i] * bwin[(size_t) i];
        std::fill (bwork.begin() + bN, bwork.end(), 0.0f);
        bfft->performFrequencyOnlyForwardTransform (bwork.data(), true);
        const double binHz = bsr / bN;
        double mx = 0;
        for (int b = 2; b < bN / 2 - 1; ++b) { const double f = b * binHz; if (f >= 27 && f <= 260) mx = std::max (mx, (double) bwork[(size_t) b]); }
        if (mx <= 0) return;
        double fr[12] {}; double tot = 0;
        for (int b = 2; b < bN / 2 - 1; ++b)
        {
            const double f = b * binHz; if (f < 27 || f > 260) continue;
            const double m = bwork[(size_t) b];
            if (m < mx * 0.1 || m <= bwork[(size_t) b - 1] || m < bwork[(size_t) b + 1]) continue;
            const double y0 = std::log (bwork[(size_t) b - 1] + 1e-9), y1 = std::log (m + 1e-9), y2 = std::log (bwork[(size_t) b + 1] + 1e-9);
            const double den = y0 - 2 * y1 + y2; const double d = std::abs (den) > 1e-12 ? juce::jlimit (-0.5, 0.5, 0.5 * (y0 - y2) / den) : 0.0;
            const double pitch = 69.0 + 12.0 * std::log2 ((b + d) * binHz / 440.0);
            const double rp = std::round (pitch), off = std::abs (pitch - rp);
            if (off > 0.4) continue;
            const double w = m * (1.0 - off * 1.5);
            fr[(((int) rp % 12) + 12) % 12] += w; tot += w;
        }
        // cada cuadro de grave pesa segun cuanto grave hay frente a lo maximo oido: un grave flojo no decide el tono
        if (tot > 0) for (int i = 0; i < 12; ++i) s.bass[i] += fr[i] / tot;
    }
};

//==============================================================================
// Lo que el oido entiende de la cancion
struct Reading
{
    bool ok = false;
    double seconds = 0;
    int root = -1; bool minor = false, modeSure = true; float keyConf = 0;   // tono (sin tercera no se sabe si es mayor o menor)
    float bpm = 0; bool bpmHost = false;
    float groupDiff[3] {};      // grave, medios, agudos: dB respecto a una mezcla tipica (0 = normal)
    float deficit[3] {};        // cuanto le falta a cada zona (dB, positivo = esta vacia)
    bool lowGap = false, midGap = false, highGap = false;
    float centroid = 0, onsetRate = 0, loudDb = -100;
    bool dark = false, bright = false, busy = false, sparse = false, energetic = false, calm = false;
    std::vector<std::pair<int, float>> genres;   // estilos posibles, el mas probable primero
};

namespace detail
{
inline double corr (const double* a, const double* b)
{
    double ma = 0, mb = 0; for (int i = 0; i < 12; ++i) { ma += a[i]; mb += b[i]; } ma /= 12; mb /= 12;
    double n = 0, da = 0, db = 0;
    for (int i = 0; i < 12; ++i) { n += (a[i] - ma) * (b[i] - mb); da += (a[i] - ma) * (a[i] - ma); db += (b[i] - mb) * (b[i] - mb); }
    return (da > 0 && db > 0) ? n / std::sqrt (da * db) : 0.0;
}
struct GProfile { int g; float lo, hi; float minor, low, dens, bright; };
inline const std::vector<GProfile>& gprofiles()
{
    using namespace gen::ai;
    static const std::vector<GProfile> p {
        { gTrap,      130, 170,  0.5f,  1.0f,  0.3f,  0.0f }, { gAtlanta,  135, 160,  0.6f,  1.0f,  0.3f,  0.2f },
        { gDetroit,    92, 112,  0.8f,  1.0f, -0.2f, -0.5f }, { gDrill,    138, 146,  1.0f,  1.0f,  0.4f, -0.6f },
        { gPlugg,     140, 170, -0.6f,  0.5f,  0.0f,  0.4f }, { gPluggnb,  140, 160,  0.0f,  0.3f, -0.2f,  0.2f },
        { gRage,      150, 175,  0.0f,  0.8f,  0.8f,  0.9f }, { gPhonk,    125, 150,  0.8f,  1.0f,  0.6f,  0.5f },
        { gMemphis,   125, 145,  0.8f,  0.6f,  0.2f, -0.6f }, { gJersey,   130, 145,  0.0f,  0.6f,  1.0f,  0.3f },
        { gBoomBap,    82,  96,  0.5f,  0.2f,  0.0f, -0.4f }, { gReggaeton, 88, 100,  0.5f,  0.6f,  0.5f,  0.0f },
        { gDembow,    112, 135,  0.0f,  0.5f,  0.8f,  0.3f }, { gDancehall, 95, 108,  0.0f,  0.6f,  0.3f,  0.0f },
        { gSalsa,     170, 215,  0.0f, -0.2f,  0.8f,  0.5f }, { gMerengue, 125, 165, -0.8f, -0.2f,  0.9f,  0.6f },
        { gBachata,   120, 140,  0.0f, -0.3f,  0.3f,  0.3f }, { gCumbia,    85, 110,  0.0f,  0.0f,  0.4f,  0.2f },
        { gReggae,     64,  80, -0.6f,  0.5f, -0.4f, -0.2f }, { gAfro,     100, 118,  0.0f,  0.4f,  0.3f,  0.2f },
        { gFunk,      125, 135,  0.0f,  0.8f,  0.6f,  0.4f }, { gRnb,       60,  80,  0.0f,  0.4f, -0.5f, -0.2f },
        { gLofi,       70,  90,  0.0f, -0.2f, -0.5f, -1.0f }, { gHouse,    118, 128,  0.0f,  0.6f,  0.4f,  0.3f },
        { gFutureBass, 140, 160, -0.8f,  0.3f,  0.3f,  0.8f }, { gSynthwave, 80, 118, -0.6f,  0.0f,  0.0f,  0.4f },
        { gPop,        95, 128, -0.8f,  0.0f,  0.0f,  0.4f },
    };
    return p;
}
inline float tempoFit (float t, float lo, float hi)
{
    auto one = [&] (float x) { if (x >= lo && x <= hi) return 1.0f; const float d = x < lo ? lo - x : x - hi; return std::max (0.0f, 1.0f - d / 12.0f); };
    return std::max ({ one (t), one (t * 2) * 0.9f, one (t * 0.5f) * 0.9f });
}
} // namespace detail

inline Reading read (const Summary& s)
{
    Reading r;
    if (! s.valid()) return r;
    r.ok = true; r.seconds = s.seconds;
    // ---- tono: perfiles de Krumhansl, medios + grave
    static const double maj[] { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
    static const double mnr[] { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
    double c[12]; double sc = 0, sb = 0;
    for (int i = 0; i < 12; ++i) { sc += s.chroma[i]; sb += s.bass[i]; }
    for (int i = 0; i < 12; ++i) c[i] = (sc > 0 ? s.chroma[i] / sc : 0) + 0.6 * (sb > 0 ? s.bass[i] / sb : 0);
    double best = -2, second = -2;
    for (int k = 0; k < 24; ++k)
    {
        double prof[12]; const double* P = k < 12 ? maj : mnr; const int root = k % 12;
        for (int i = 0; i < 12; ++i) prof[(i + root) % 12] = P[i];
        const double v = detail::corr (c, prof);
        if (v > best) { second = best; best = v; r.root = root; r.minor = k >= 12; }
        else if (v > second) second = v;
    }
    r.keyConf = (float) juce::jlimit (0.0, 1.0, best);
    if (best < 0.3) r.root = -1;
    if (r.root >= 0)
    {
        // sin tercera (un 808 solo con la tonica, la cuarta y la quinta) el modo es una adivinanza
        const double t3 = c[(r.root + 3) % 12], t4 = c[(r.root + 4) % 12], c1 = c[r.root];
        r.modeSure = std::max (t3, t4) > 0.22 * c1;
        if (! r.modeSure) r.minor = true;      // sin tercera: en estos estilos lo mas comun es menor
    }
    // ---- tempo (el estimado se lleva a 80-170, como lo dicen los productores: un trap es 140, no 70)
    r.bpm = (float) s.bpm; r.bpmHost = s.bpmFromHost > 0.5;
    if (! r.bpmHost && r.bpm > 20) { while (r.bpm < 80) r.bpm *= 2; while (r.bpm >= 170) r.bpm *= 0.5f; }
    // ---- zonas: grave (20-200), medios (200-3k), agudos (3k-16k) contra una mezcla tipica
    const double tot = s.band[0] + s.band[1] + s.band[2] + s.band[3] + s.band[4] + s.band[5];
    const double grp[3] { s.band[0] + s.band[1], s.band[2] + s.band[3], s.band[4] + s.band[5] };
    static const float ref[3] { -2.0f, -5.0f, -13.0f };
    float mxd = -200;
    for (int i = 0; i < 3; ++i) { r.groupDiff[i] = (float) (10.0 * std::log10 (grp[i] / std::max (1e-20, tot) + 1e-12)) - ref[i]; mxd = std::max (mxd, r.groupDiff[i]); }
    for (int i = 0; i < 3; ++i) r.deficit[i] = (mxd - 4.0f) - r.groupDiff[i];
    r.lowGap = r.deficit[0] > 8; r.midGap = r.deficit[1] > 8; r.highGap = r.deficit[2] > 8;
    // ---- caracter
    r.centroid = (float) (s.centroid / std::max (1.0, s.frames));
    r.onsetRate = (float) (s.onsets / std::max (1.0, s.seconds));
    r.loudDb = (float) (10.0 * std::log10 (s.loud / std::max (1.0, s.frames) + 1e-12));
    r.dark = r.centroid < 1300; r.bright = r.centroid > 2800;
    r.busy = r.onsetRate > 4.5f; r.sparse = r.onsetRate < 1.8f;
    r.energetic = r.loudDb > -16 && ! r.sparse;
    r.calm = r.loudDb < -26 || (r.sparse && ! r.bright);
    // ---- estilo probable
    const float lowStr = juce::jlimit (-1.0f, 1.0f, (r.groupDiff[0] - r.groupDiff[1]) / 8.0f);
    const float busyness = juce::jlimit (-1.0f, 1.0f, (r.onsetRate - 3.2f) / 2.5f);
    const float brightness = juce::jlimit (-1.0f, 1.0f, std::log2 (std::max (100.0f, r.centroid) / 1800.0f));
    const float modeV = (r.root < 0 || ! r.modeSure) ? 0.0f : (r.minor ? 1.0f : -1.0f);
    for (auto& p : detail::gprofiles())
    {
        float sco = r.bpm > 30 ? 2.0f * detail::tempoFit (r.bpm, p.lo, p.hi) : 0.0f;
        sco += 0.6f * p.minor * modeV + 0.5f * p.low * lowStr + 0.4f * p.dens * busyness + 0.4f * p.bright * brightness;
        r.genres.push_back ({ p.g, sco });
    }
    std::stable_sort (r.genres.begin(), r.genres.end(), [] (auto& a, auto& b) { return a.second > b.second; });
    return r;
}

//==============================================================================
// Ideas de sonidos para la cancion
struct Idea { std::string text, why; int role = -1; };

namespace detail
{
enum Inst { i808, i808c, iBass, iPiano, iEPiano, iOrgan, iPad, iArp, iPluck, iLead, iBell, iFlute, iChoir, iStrings, iBrass, iGuitar, iMarimba, iXylo,
            iAccordion, iCowbell, iVox, iHarp, iSitar, kNumInst };
struct InstDef { const char* noun; bool fem, plural; const char* qual; };
inline const InstDef& inst (int i)
{
    static const InstDef d[] {
        { "808", false, false, " con slides" }, { "808", false, false, " corto" }, { "bajo", false, false, "" }, { "piano", false, false, "" },
        { "piano eléctrico", false, false, "" }, { "órgano", false, false, "" }, { "pad", false, false, "" }, { "arpegio", false, false, "" },
        { "pluck", false, false, "" }, { "lead", false, false, "" }, { "campana", true, false, "" }, { "flauta", true, false, "" },
        { "coro", false, false, "" }, { "cuerdas", true, true, "" }, { "metales", false, true, "" }, { "guitarra", true, false, "" },
        { "marimba", true, false, "" }, { "xilófono", false, false, "" }, { "acordeón", false, false, "" }, { "cencerro", false, false, "" },
        { "voz cortada", true, false, "" }, { "arpa", true, false, "" }, { "sitar", false, false, "" } };
    return d[juce::jlimit (0, (int) kNumInst - 1, i)];
}
// low, mid, high, firma del estilo, fondo (cancion llena), movimiento (cancion con huecos), extra
struct Kit { int g; const char* phrase; int low, mid, high, sig, texture, move, extra; };
inline const Kit& kit (int g)
{
    using namespace gen::ai;
    static const std::vector<Kit> k {
        { gReggaeton, "para reguetón",       iBass, iPiano,   iPluck,    iArp,      iPad,   iArp,   iVox },
        { gTrap,      "para trap",           i808,  iPiano,   iBell,     iFlute,    iPad,   iArp,   iChoir },
        { gSalsa,     "para salsa",          iBass, iPiano,   iBrass,    iPiano,    iStrings, iPiano, iFlute },
        { gMerengue,  "para merengue",       iBass, iPiano,   iAccordion,iAccordion,iPad,   iPiano, iBrass },
        { gReggae,    "para reggae",         iBass, iOrgan,   iGuitar,   iOrgan,    iPad,   iEPiano, iBrass },
        { gDembow,    "de dembow",           iBass, iPiano,   iArp,      iArp,      iPad,   iPluck, iVox },
        { gBachata,   "de bachata",          iBass, iGuitar,  iGuitar,   iGuitar,   iStrings, iArp, iPiano },
        { gDancehall, "de dancehall",        iBass, iOrgan,   iPluck,    iPluck,    iPad,   iArp,   iMarimba },
        { gAfro,      "afro",                iBass, iMarimba, iPluck,    iMarimba,  iPad,   iArp,   iFlute },
        { gDrill,     "de drill",            i808,  iStrings, iBell,     iSitar,    iChoir, iPiano, iFlute },
        { gRnb,       "de rnb",              iBass, iEPiano,  iPluck,    iEPiano,   iPad,   iArp,   iBell },
        { gHouse,     "de house",            iBass, iPiano,   iPluck,    iPiano,    iPad,   iArp,   iVox },
        { gLofi,      "lofi",                iBass, iEPiano,  iBell,     iPiano,    iPad,   iPluck, iGuitar },
        { gCumbia,    "de cumbia",           iBass, iAccordion, iFlute,  iAccordion,iPad,   iMarimba, iGuitar },
        { gSynthwave, "synthwave",           iBass, iPad,     iArp,      iLead,     iPad,   iArp,   iBell },
        { gPop,       "pop",                 iBass, iPiano,   iPluck,    iPluck,    iPad,   iArp,   iLead },
        { gAtlanta,   "de atlanta",          i808,  iChoir,   iBell,     iFlute,    iPad,   iArp,   iPiano },
        { gDetroit,   "de detroit",          i808,  iPiano,   iBell,     iPiano,    iPad,   iPluck, iStrings },
        { gPlugg,     "de plugg",            i808c, iEPiano,  iXylo,     iXylo,     iPad,   iArp,   iBell },
        { gPluggnb,   "pluggnb",             i808c, iEPiano,  iBell,     iEPiano,   iPad,   iPluck, iGuitar },
        { gRage,      "de rage",             i808,  iLead,    iArp,      iLead,     iPad,   iArp,   iBell },
        { gPhonk,     "de phonk",            i808,  iPiano,   iCowbell,  iCowbell,  iChoir, iBell,  iVox },
        { gMemphis,   "de memphis",          i808,  iPiano,   iCowbell,  iPiano,    iChoir, iBell,  iVox },
        { gJersey,    "de jersey club",      iBass, iVox,     iPluck,    iVox,      iPad,   iArp,   iBell },
        { gFunk,      "de funk brasileño",   i808,  iVox,     iCowbell,  iVox,      iPad,   iArp,   iBrass },
        { gBoomBap,   "de boom bap",         iBass, iPiano,   iBrass,    iPiano,    iStrings, iPluck, iFlute },
        { gFutureBass,"de future bass",      i808,  iPad,     iPluck,    iLead,     iPad,   iArp,   iVox },
    };
    for (auto& x : k) if (x.g == g) return x;
    return k[1];
}
// adjetivo con su genero (los plurales van sin adjetivo para no equivocar la concordancia)
inline std::string adj (int a, const InstDef& d)
{
    if (d.plural || a < 0) return "";
    static const char* m[] { "oscuro", "triste", "alegre", "suave", "brillante", "agresivo", "cálido", "frío", "épico" };
    static const char* f[] { "oscura", "triste", "alegre", "suave", "brillante", "agresiva", "cálida", "fría", "épica" };
    return std::string (" ") + (d.fem ? f[a] : m[a]);
}
enum Adj { aDark = 0, aSad, aHappy, aSoft, aBright, aAggro, aWarm, aCold, aEpic };
inline std::string make (int ins, int a, const Kit& k)
{
    const auto& d = inst (ins);
    return std::string (d.noun) + adj (a, d) + d.qual + " " + k.phrase;
}
} // namespace detail

// role: cada idea dice que hace en la cancion; seed cambia el adjetivo de relleno para "otras ideas"
inline std::vector<Idea> ideas (const Reading& r, int genre, int seed = 0, int maxIdeas = 5)
{
    using namespace detail;
    const auto& k = kit (genre);
    std::vector<Idea> out; std::vector<int> used;
    // animo de la cancion
    int mood = aSoft;
    if (r.ok)
    {
        if (r.root < 0) mood = r.dark ? aDark : r.bright ? aBright : aWarm;
        else if (! r.modeSure) mood = r.bright ? aBright : aDark;
        else if (r.minor && r.dark) mood = aDark;
        else if (r.minor) mood = aSad;
        else if (r.bright || r.busy) mood = aHappy;
        else mood = aWarm;
    }
    const int strong = r.energetic ? aAggro : mood;
    auto add = [&] (int ins, int a, const std::string& why)
    {
        if ((int) out.size() >= maxIdeas) return;
        if (std::find (used.begin(), used.end(), ins) != used.end()) return;
        used.push_back (ins);
        Idea i; i.text = make (ins, a, k); i.why = why;
        i.role = gen::ai::interpret (i.text, 0).role;
        out.push_back (i);
    };
    const std::string gname = gen::ai::genreName (genre);
    if (r.ok && r.lowGap)  add (k.low,  strong, "Casi no tiene graves: esto llena el fondo.");
    if (r.ok && r.midGap)  add (k.mid,  mood,   "Los medios están vacíos: aquí cabe la armonía.");
    if (r.ok && r.highGap) add (k.high, r.dark ? aCold : aBright, "Arriba hay espacio: algo brillante se va a escuchar claro.");
    add (k.sig, mood, "Es el sonido típico del " + gname + ".");
    if (r.ok && r.busy)        add (k.texture, aSoft, "Ya tiene mucho movimiento: un fondo largo la une sin estorbar.");
    else if (r.ok && r.sparse) add (k.move, mood, "Tiene huecos en el ritmo: esto le da movimiento.");
    // relleno: lo que falta del estilo, con el animo de la cancion
    static const int alt[] { aDark, aSad, aSoft, aBright, aWarm, aEpic, aCold };
    const int am = seed > 0 ? alt[(seed + 3) % 7] : mood;
    const int rest[] { k.mid, k.high, k.extra, k.move, k.texture, k.low };
    const int start = seed % 6;
    for (int i = 0; i < 6; ++i)
    {
        const int ins = rest[(start + i) % 6];
        const bool isLow = ins == k.low;
        add (ins, isLow ? strong : am, isLow ? "La base grave que sostiene el estilo." : "Otra capa que va con el ambiente de la canción.");
    }
    return out;
}

// texto corto para la pantalla: "La menor"
inline std::string keyName (const Reading& r)
{
    if (r.root < 0) return "";
    if (! r.modeSure) return std::string (noteName (r.root)) + " menor o mayor";
    return std::string (noteName (r.root)) + (r.minor ? " menor" : " mayor");
}
inline std::string scaleNotes (const Reading& r)
{
    if (r.root < 0) return "";
    std::string s;
    for (int i = 0; i < 12; ++i) { const int pc = (r.root + i) % 12; if (inScale (pc, r.root, r.minor)) { if (! s.empty()) s += " "; s += noteName (pc); } }
    return s;
}

//==============================================================================
// Puente entre Top Genesis Oido (en el master) y el sintetizador: un archivo pequeno en la carpeta de usuario.
inline juce::File bridgeFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("AnalogHM").getChildFile ("TopGenesis").getChildFile ("oido.bin");
}
inline bool writeBridge (const Summary& s)
{
    auto f = bridgeFile();
    if (! f.getParentDirectory().createDirectory()) return false;
    return f.replaceWithData (&s, sizeof (Summary));
}
inline bool readBridge (Summary& out)
{
    auto f = bridgeFile();
    if (! f.existsAsFile() || f.getSize() != (juce::int64) sizeof (Summary)) return false;
    juce::MemoryBlock mb;
    if (! f.loadFileAsData (mb) || mb.getSize() != sizeof (Summary)) return false;
    Summary s; std::memcpy (&s, mb.getData(), sizeof (Summary));
    if (s.magic != Summary::kMagic || s.version != 1) return false;
    out = s; return true;
}
} // namespace gen::listen
