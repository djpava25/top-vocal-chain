// Top Vocal Chain V3: SFX (11 modos + ENHANCER) y SPACE (14 reverbs + delay + ducking) ajustados a la
// referencia medida. Solo se compila en el V3.
#pragma once
#include "V3Engine.h"
#include "V3FxTables.h"

namespace v3x
{
//==============================================================================
// Linea de retardo con lectura fraccionaria
struct DelayLine
{
    std::vector<float> buf; int mask = 0, w = 0;
    void prepare (int maxSamples)
    {
        int n = 1; while (n < maxSamples + 4) n <<= 1;
        buf.assign ((size_t) n, 0.0f); mask = n - 1; w = 0;
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); }
    inline void push (float x) noexcept { buf[(size_t) w] = x; w = (w + 1) & mask; }
    inline float read (double d) const noexcept   // d >= 1 muestras hacia atras
    {
        const double rp = (double) w - d;
        const int i0 = (int) std::floor (rp); const float f = (float) (rp - i0);
        const float a = buf[(size_t) (i0 & mask)], b = buf[(size_t) ((i0 + 1) & mask)];
        return a + f * (b - a);
    }
    inline float readInt (int d) const noexcept { return buf[(size_t) ((w - d) & mask)]; }
};

// Cambio de tono por dos cabezas con fundido (para detune de pocos cents)
struct Shifter
{
    DelayLine dl; double ph = 0, step = 0, win = 1440, base = 480;
    void prepare (double sr, double winSec, double delaySec)
    {
        win = winSec * sr; base = delaySec * sr; dl.prepare ((int) (base + win + 8)); ph = 0;
    }
    void setCents (double c, double sr) { (void) sr; step = (1.0 - std::pow (2.0, c / 1200.0)) / win; }
    void reset() { dl.reset(); ph = 0; }
    inline float process (float x) noexcept
    {
        dl.push (x);
        ph += step; ph -= std::floor (ph);
        double p2 = ph + 0.5; p2 -= std::floor (p2);
        const float a = dl.read (base + ph * win + 1.0), b = dl.read (base + p2 * win + 1.0);
        const float wa = (float) std::sin (kPi * ph), wb = (float) std::sin (kPi * p2);
        return a * wa * wa + b * wb * wb;
    }
};

// Fase de 6 etapas pasa-todo
struct PhaserCh
{
    float z[6] { 0, 0, 0, 0, 0, 0 }, fb = 0;
    void reset() { for (auto& v : z) v = 0; fb = 0; }
    inline float process (float x, float a, float feedback) noexcept
    {
        float y = x + feedback * fb;
        for (auto& s : z) { const float o = a * y + s; s = y - a * o; y = o; }
        fb = y; return y;
    }
};

//==============================================================================
// Motor de saturacion por mediciones: ganancia segun nivel + armonicos exactos (Chebyshev sobre la senal
// normalizada por su envolvente) + EQ de salida. Las tablas son las medidas al 50 % (y al 100 % si existen).
struct SatEngine
{
    double sr = 48000; float env = 0, envRel = 0, ms = 0, msK = 0, dcx[2] { 0, 0 }, dcy[2] { 0, 0 }, dcR = 0.999f;
    std::array<Biquad, 6> eq; int neq = 0; const SatData* cur = nullptr;
    void prepare (double s) { sr = s; envRel = std::exp (-1.0f / (0.05f * (float) sr)); msK = std::exp (-1.0f / (0.03f * (float) sr)); dcR = 1.0f - (float) (2 * kPi * 8.0 / sr); reset(); cur = nullptr; }
    void reset() { env = 0; ms = 0; dcx[0] = dcx[1] = dcy[0] = dcy[1] = 0; for (auto& b : eq) b.reset(); }
    void setData (const SatData& d)
    {
        if (cur == &d) return;
        cur = &d; neq = 0;
        for (const auto& b : d.eq) if (neq < 6) eq[(size_t) neq++].set (b.kind, b.f, b.g, b.q, sr);
        for (int i = neq; i < 6; ++i) eq[(size_t) i].flat();
    }
    static float tableDb (const float* t, float lvl) noexcept   // t: -40..0 dBFS cada 2 dB
    {
        const float x = std::clamp ((lvl + 40.0f) * 0.5f, 0.0f, 20.0f);
        const int i = std::min ((int) x, 19); const float f = x - (float) i;
        return t[i] + f * (t[i + 1] - t[i]);
    }
    static float harmDb (const float h[3][4], int k, float lvl) noexcept   // k = 0..3 (H2..H5); puntos en -20, -10, 0
    {
        const float a = h[0][k], b = h[1][k], c = h[2][k];
        float v;
        if (lvl <= -20.0f) v = a + (lvl + 20.0f) * std::max (0.0f, (b - a) / 10.0f);
        else if (lvl <= -10.0f) v = a + (lvl + 20.0f) * 0.1f * (b - a);
        else v = b + std::min (lvl + 10.0f, 10.0f) * 0.1f * (c - b);
        return std::max (v, -140.0f);
    }
    // t: 0 = tabla del 50 %, 1 = tabla del 100 %
    void process (float* L, float* R, int n, float t)
    {
        const auto& d = *cur;
        for (int i = 0; i < n; ++i)
        {
            const float xl = L[i], xr = R ? R[i] : xl;
            const float a = std::max (std::abs (xl), std::abs (xr));
            env = a > env ? a : envRel * env;
            ms = msK * ms + (1 - msK) * 0.5f * (xl * xl + xr * xr);
            const float lvl = 10.0f * std::log10 (2.0f * ms + 1.0e-18f);   // nivel RMS como pico de seno equivalente
            const float gdb = tableDb (d.g50, lvl) + t * (tableDb (d.g100, lvl) - tableDb (d.g50, lvl));
            float c[4];
            for (int k = 0; k < 4; ++k)
            {
                const float hdb = harmDb (d.h50, k, lvl) + t * (harmDb (d.h100, k, lvl) - harmDb (d.h50, k, lvl));
                c[k] = db2g (hdb);
            }
            const float g = db2g (gdb), inv = 1.0f / (env + 1.0e-9f);
            float out[2];
            for (int ch = 0; ch < 2; ++ch)
            {
                const float x = ch == 0 ? xl : xr;
                const float u = std::clamp (x * inv, -1.0f, 1.0f), u2 = u * u;
                const float t2 = 2 * u2 - 1, t3 = u * (4 * u2 - 3), t4 = 8 * u2 * u2 - 8 * u2 + 1, t5 = u * (16 * u2 * u2 - 20 * u2 + 5);
                float y = u + c[0] * t2 - c[1] * t3 + c[2] * t4 + c[3] * t5;
                y *= env * g;
                const float yo = y - dcx[ch] + dcR * dcy[ch]; dcx[ch] = y; dcy[ch] = yo;   // sin DC de los armonicos pares
                out[ch] = yo;
            }
            float l = out[0], r = out[1];
            for (int k = 0; k < neq; ++k) { l = eq[(size_t) k].process (l, 0); r = eq[(size_t) k].process (r, 1); }
            L[i] = l; if (R) R[i] = r;
        }
    }
};

// solo para calibrar desde las pruebas (si >= 0 reemplaza dry / wet / wet2 del modo actual)
inline float gSfxOverride[3] { -1.0f, -1.0f, -1.0f };

//==============================================================================
struct Sfx
{
    double sr = 48000; double lfo = 0;
    Shifter shL, shR, shU1, shU2;
    DelayLine chL, chR;
    PhaserCh phL, phR;
    SatEngine sat, enh;
    std::vector<float> dryL, dryR;
    int curMode = -1;

    void prepare (double s, int maxBlock)
    {
        sr = s;
        shL.prepare (sr, 0.030, 0.0103); shR.prepare (sr, 0.030, 0.0085);
        shU1.prepare (sr, 0.030, 0.0050); shU2.prepare (sr, 0.030, 0.0060);
        chL.prepare ((int) (0.04 * sr)); chR.prepare ((int) (0.04 * sr));
        sat.prepare (sr); enh.prepare (sr);
        dryL.assign ((size_t) maxBlock, 0.0f); dryR.assign ((size_t) maxBlock, 0.0f);
        reset();
    }
    void reset()
    {
        shL.reset(); shR.reset(); shU1.reset(); shU2.reset(); chL.reset(); chR.reset();
        phL.reset(); phR.reset(); sat.reset(); enh.reset(); lfo = 0; curMode = -1;
    }

    // amt01: perilla SFX (0..1); 0.5 = lo medido
    void process (float* L, float* R, int n, int mode, float amt01)
    {
        mode = std::clamp (mode, 0, kNumSfx - 1);
        if (mode != curMode) { curMode = mode; }
        if (amt01 <= 0.0005f || n <= 0) return;
        if ((int) dryL.size() < n) { dryL.resize ((size_t) n); dryR.resize ((size_t) n); }
        for (int i = 0; i < n; ++i) { dryL[(size_t) i] = L[i]; dryR[(size_t) i] = R ? R[i] : L[i]; }
        SfxMode m = kSfx[mode];
        if (gSfxOverride[0] >= 0) { m.dry = gSfxOverride[0]; m.wet = gSfxOverride[1]; m.wet2 = gSfxOverride[2]; }
        if (m.sat >= 0)
        {
            sat.setData (kSat[m.sat]);
            const float t = std::clamp ((amt01 - 0.5f) * 2.0f, 0.0f, 1.0f);
            sat.process (L, R, n, t);
            if (amt01 < 0.5f)
            {
                const float k = amt01 * 2.0f;
                for (int i = 0; i < n; ++i) { L[i] = dryL[(size_t) i] + k * (L[i] - dryL[(size_t) i]); if (R) R[i] = dryR[(size_t) i] + k * (R[i] - dryR[(size_t) i]); }
            }
            return;
        }
        // efectos de modulacion: 50 % = mezcla medida; 100 % = mas efecto
        const float wk = std::min (amt01 * 2.0f, 1.0f) * (1.0f + 0.5f * std::max (0.0f, amt01 * 2.0f - 1.0f));
        const float dk = 1.0f - 0.3f * std::max (0.0f, amt01 * 2.0f - 1.0f);
        const double dl = 1.0 / sr;
        switch (mode)
        {
            case kWidener: case kMegaMod:
            {
                shL.setCents (-m.cents, sr); shR.setCents (m.cents, sr);
                for (int i = 0; i < n; ++i)
                {
                    const float x = 0.5f * (dryL[(size_t) i] + dryR[(size_t) i]);
                    float wl = shL.process (x), wr = shR.process (x);
                    float cl = 0, cr = 0;
                    if (mode == kMegaMod)
                    {
                        lfo += m.rate * dl; if (lfo >= 1) lfo -= 1;
                        chL.push (x); chR.push (x);
                        cl = chL.read ((m.delayMs + m.depthMs * std::sin (2 * kPi * lfo)) * 0.001 * sr);
                        cr = chR.read ((m.delayMs * 1.12 + m.depthMs * std::cos (2 * kPi * lfo)) * 0.001 * sr);
                    }
                    L[i] = dk * m.dry * dryL[(size_t) i] + wk * (m.wet * wl + m.wet2 * cl);
                    if (R) R[i] = dk * m.dry * dryR[(size_t) i] + wk * (m.wet * wr + m.wet2 * cr);
                }
                break;
            }
            case kUnison:
            {
                shU1.setCents (-m.cents, sr); shU2.setCents (m.cents, sr);
                for (int i = 0; i < n; ++i)
                {
                    const float x = 0.5f * (dryL[(size_t) i] + dryR[(size_t) i]);
                    const float y = dk * m.dry * x + wk * m.wet * (shU1.process (x) + shU2.process (x));
                    L[i] = y; if (R) R[i] = y;
                }
                break;
            }
            case kChorus:
            {
                for (int i = 0; i < n; ++i)
                {
                    lfo += m.rate * dl; if (lfo >= 1) lfo -= 1;
                    { const float mx = 0.5f * (dryL[(size_t) i] + dryR[(size_t) i]); chL.push (mx); chR.push (mx); }
                    const float v1 = chL.read ((m.delayMs + m.depthMs * std::sin (2 * kPi * lfo)) * 0.001 * sr);
                    const float v2 = chR.read ((m.delayMs * 1.4 + m.depthMs * std::sin (2 * kPi * lfo + kPi * 0.6)) * 0.001 * sr);
                    L[i] = dk * m.dry * dryL[(size_t) i] + wk * m.wet * (v1 + 0.6f * v2);
                    if (R) R[i] = dk * m.dry * dryR[(size_t) i] + wk * m.wet * (0.6f * v1 + v2);
                }
                break;
            }
            case kPhaser:
            {
                for (int i = 0; i < n; ++i)
                {
                    lfo += m.rate * dl; if (lfo >= 1) lfo -= 1;
                    auto coef = [this] (double ph)
                    {
                        const double f = 200.0 * std::pow (20.0, 0.5 - 0.5 * std::cos (2 * kPi * ph));   // 200 Hz .. 4 kHz
                        const double t = std::tan (kPi * std::min (f, 0.45 * sr) / sr);
                        return (float) ((t - 1) / (t + 1));
                    };
                    const float a = phL.process (dryL[(size_t) i], coef (lfo), m.depthMs);
                    const float b = phR.process (dryR[(size_t) i], coef (lfo + 0.2), m.depthMs);
                    L[i] = dk * m.dry * dryL[(size_t) i] + wk * m.wet * a;
                    if (R) R[i] = dk * m.dry * dryR[(size_t) i] + wk * m.wet * b;
                }
                break;
            }
            default: break;
        }
    }
    void processEnhancer (float* L, float* R, int n, float amt01)
    {
        if (amt01 <= 0.0005f || n <= 0) return;
        if ((int) dryL.size() < n) { dryL.resize ((size_t) n); dryR.resize ((size_t) n); }
        for (int i = 0; i < n; ++i) { dryL[(size_t) i] = L[i]; dryR[(size_t) i] = R ? R[i] : L[i]; }
        enh.setData (kEnhancer);
        enh.process (L, R, n, std::clamp ((amt01 - 0.5f) * 2.0f, 0.0f, 1.0f));
        if (amt01 < 0.5f)
        {
            const float k = amt01 * 2.0f;
            for (int i = 0; i < n; ++i) { L[i] = dryL[(size_t) i] + k * (L[i] - dryL[(size_t) i]); if (R) R[i] = dryR[(size_t) i] + k * (R[i] - dryR[(size_t) i]); }
        }
    }
};

//==============================================================================
// Reverb FDN de 8 lineas con decaimiento por 3 bandas (como la referencia: distinto en graves, medios y agudos)
struct Shelf1   // filtro de 1er orden: ganancia gDC en DC y gNy en Nyquist con transicion en fc
{
    float b0 = 1, b1 = 0, a1 = 0, z = 0;
    void set (float gLow, float gHigh, float fc, double sr)
    {
        const float k = std::tan ((float) kPi * fc / (float) sr);
        // H(s) = (gHigh * s + gLow * w) / (s + w)  ->  bilineal
        b0 = (gHigh + gLow * k) / (1 + k); b1 = (gLow * k - gHigh) / (1 + k); a1 = (k - 1) / (1 + k);
    }
    inline float process (float x) noexcept { const float y = b0 * x + z; z = b1 * x - a1 * y; return y; }
};

struct Reverb
{
    static constexpr int N = 8;
    double sr = 48000;
    DelayLine line[N], ap[4];
    Shelf1 lo[N], hi[N];
    float apg = 0.6f; int apLen[4] { 1, 1, 1, 1 };
    double len[N] {}; double modPh = 0;
    std::array<Biquad, 8> weq; int curMode = -1; float curRt = -1, curTone = -1;
    Biquad toneF;

    void prepare (double s)
    {
        sr = s;
        for (auto& l : line) l.prepare ((int) (0.25 * sr));
        for (auto& a : ap) a.prepare ((int) (0.05 * sr));
        curMode = -1; curRt = -1; curTone = -1; reset();
    }
    void reset()
    {
        for (auto& l : line) l.reset(); for (auto& a : ap) a.reset();
        for (int i = 0; i < N; ++i) { lo[i].z = 0; hi[i].z = 0; }
        for (auto& b : weq) b.reset(); toneF.reset(); modPh = 0;
    }
    void configure (int mode, float timeScale, float tone01)
    {
        const auto& m = kRev[mode];
        if (mode != curMode || std::abs (timeScale - curRt) > 1.0e-4f)
        {
            static const double base[N] { 29.7, 37.1, 41.1, 43.7, 47.9, 53.3, 59.9, 67.1 };
            for (int i = 0; i < N; ++i)
            {
                len[i] = base[i] * m.size * 0.001 * sr;
                const double L = len[i];
                auto g = [&] (float rt) { return (float) std::pow (10.0, -3.0 * L / (std::max (0.05f, rt * timeScale) * sr)); };
                const float gl = g (m.rt[0]), gm = g (m.rt[1]), gh = g (m.rt[2]);
                lo[i].set (gl / gm, 1.0f, 300.0f, sr);
                hi[i].set (gm, gh, 3500.0f, sr);
            }
            static const double apb[4] { 4.77, 3.59, 12.73, 9.31 };
            for (int i = 0; i < 4; ++i) apLen[i] = std::max (1, (int) (apb[i] * m.size * 0.001 * sr));
            apg = m.diff;
            if (mode != curMode)
            {
                static const float fc[8] { 125, 250, 500, 1000, 2000, 4000, 8000, 16000 };
                for (int i = 0; i < 8; ++i) weq[(size_t) i].set (kPeak, fc[i], m.eq[i], 1.41, sr);
            }
            curMode = mode; curRt = timeScale;
        }
        if (std::abs (tone01 - curTone) > 1.0e-4f)
        {
            curTone = tone01;
            if (tone01 < 0.5f) toneF.set (kHighShelf, kSpaceTone[0][0], kSpaceTone[0][1] * (0.5f - tone01) * 2.0f, kSpaceTone[0][2], sr);
            else toneF.set (kHighShelf, kSpaceTone[1][0], kSpaceTone[1][1] * (tone01 - 0.5f) * 2.0f, kSpaceTone[1][2], sr);
        }
    }
    // entrada mono (x), salida estereo humeda (wl, wr)
    inline void process (float x, float& wl, float& wr) noexcept
    {
        // difusion de entrada
        float v = x;
        for (int k = 0; k < 4; ++k)
        {
            const float d = ap[k].readInt (apLen[k]);
            const float o = -apg * v + d;
            ap[k].push (v + apg * o);
            v = o;
        }
        modPh += 0.7 / sr; if (modPh >= 1) modPh -= 1;
        const double md = 0.0004 * sr * std::sin (2 * kPi * modPh);
        float o[N];
        for (int i = 0; i < N; ++i)
        {
            const double d = len[i] + (i == 0 ? md : (i == 4 ? -md : 0.0));
            o[i] = hi[i].process (lo[i].process (line[i].read (d)));
        }
        // Hadamard 8x8 normalizada
        float h[N];
        for (int i = 0; i < N; ++i) h[i] = o[i];
        for (int s = 1; s < N; s <<= 1)
            for (int i = 0; i < N; i += 2 * s)
                for (int j = i; j < i + s; ++j) { const float a = h[j], b = h[j + s]; h[j] = a + b; h[j + s] = a - b; }
        const float nrm = 0.35355339f;
        for (int i = 0; i < N; ++i) line[i].push (h[i] * nrm + v * 0.5f);
        wl = (o[0] - o[2] + o[4] - o[6]) * 0.5f;
        wr = (o[1] + o[3] - o[5] - o[7]) * 0.5f;
    }
    inline void post (float& wl, float& wr) noexcept
    {
        for (auto& b : weq) { wl = b.process (wl, 0); wr = b.process (wr, 1); }
        wl = toneF.process (wl, 0); wr = toneF.process (wr, 1);
    }
};

// Delay sincronizado con filtro de banda en la realimentacion; ping pong opcional
struct EchoDelay
{
    double sr = 48000; DelayLine dl[2]; Biquad hp, lp; float last[2] { 0, 0 };
    void prepare (double s) { sr = s; dl[0].prepare ((int) (4.5 * sr)); dl[1].prepare ((int) (4.5 * sr)); hp.set (kHighPass, kDly.hpF, 0, 0.707, sr); lp.set (kLowPass, kDly.lpF, 0, 0.707, sr); reset(); }
    void reset() { dl[0].reset(); dl[1].reset(); hp.reset(); lp.reset(); last[0] = last[1] = 0; }
    inline void process (float x, double dSamples, bool ping, float& yl, float& yr) noexcept
    {
        const float a = dl[0].read (dSamples), b = dl[1].read (dSamples);
        if (! ping)
        {
            const float f = lp.process (hp.process (a, 0), 0);
            dl[0].push (x + kDly.fb * f); dl[1].push (0.0f);
            yl = yr = f;
        }
        else
        {
            const float fa = lp.process (hp.process (a, 0), 0), fb = lp.process (hp.process (b, 1), 1);
            dl[0].push (x + kDly.pingRL * fb);
            dl[1].push (kDly.pingLR * fa);
            yl = fa * kDly.pingGain; yr = fb * kDly.pingGain;
        }
    }
};

struct Space
{
    double sr = 48000; Reverb rv; EchoDelay ec;
    float env = 0, envRel = 0, duckR = 0, duckD = 0, relK = 0, attK = 0;
    void prepare (double s) { sr = s; rv.prepare (sr); ec.prepare (sr); envRel = std::exp (-1.0f / (0.05f * (float) sr)); relK = std::exp (-1.0f / (kDuckRel * (float) sr)); attK = std::exp (-1.0f / (0.005f * (float) sr)); reset(); }
    void reset() { rv.reset(); ec.reset(); env = 0; duckR = duckD = 0; }
    // revAmt/dlyAmt 0..1 (0.5 = medido), timeSec (0.5..3.5), delay en muestras, ping pong, ducks 0..1, tono 0..1, ancho 0..1
    void process (float* L, float* R, int n, int mode, float revAmt, float dlyAmt, float timeSec, double dlySamples, bool ping,
                  float vduck, float dduck, float tone01, float width01)
    {
        mode = std::clamp (mode, 0, kNumRev - 1);
        const float ts = std::pow (std::clamp (timeSec, 0.5f, 3.5f) / 3.0f, kTimeExp);
        rv.configure (mode, ts, tone01);
        const float rg = revAmt * 2.0f * kRev[mode].gain, dg = dlyAmt * 2.0f * kDly.gain;
        const bool doRev = revAmt > 0.0005f, doDly = dlyAmt > 0.0005f;
        if (! doRev && ! doDly) { env = 0; return; }
        dlySamples = std::clamp (dlySamples, 1.0, 4.4 * sr);
        for (int i = 0; i < n; ++i)
        {
            const float xl = L[i], xr = R ? R[i] : xl, x = 0.5f * (xl + xr);
            const float a = std::max (std::abs (xl), std::abs (xr));
            env = a > env ? a : envRel * env;
            const float t = std::clamp (g2db (env + 1.0e-9f) + kDuckFloor, 0.0f, kDuckMax);
            auto duck = [&] (float& g, float amt) { const float tg = amt * t; g = tg > g ? attK * g + (1 - attK) * tg : relK * g + (1 - relK) * tg; return db2g (-g); };
            float wl = 0, wr = 0;
            if (doRev)
            {
                float rl, rr; rv.process (x, rl, rr); rv.post (rl, rr);
                const float g = duck (duckR, vduck) * rg;
                const float m = 0.5f * (rl + rr), s = 0.5f * (rl - rr) * width01;   // 100 % = estereo natural
                wl += g * (m + s); wr += g * (m - s);
            }
            if (doDly)
            {
                float el, er; ec.process (x, dlySamples, ping, el, er);
                const float g = duck (duckD, dduck) * dg;
                wl += g * el; wr += g * er;
            }
            L[i] = xl + wl; if (R) R[i] = xr + wr;
        }
    }
};
} // namespace v3x
