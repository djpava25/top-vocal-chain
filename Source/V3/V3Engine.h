// Motor del Top Vocal Chain V3: DYNAMICS y TONE ajustados a una referencia de software medida
// (archivos de prueba exportados por el usuario). Solo se compila en el V3; V1 y V2 no cambian.
#pragma once
#include <cmath>
#include <algorithm>
#include <array>
#include <vector>
#include "V3Tables.h"

namespace v3x
{
constexpr double kPi = 3.14159265358979323846;
inline float db2g (float d) noexcept { return std::pow (10.0f, d * 0.05f); }
inline float g2db (float g) noexcept { return 20.0f * std::log10 (std::max (g, 1.0e-12f)); }

//==============================================================================
// Biquad (forma directa transpuesta II) con coeficientes RBJ y filtros de 1er orden
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double s1[2] { 0, 0 }, s2[2] { 0, 0 };
    bool active = false;
    void reset() { s1[0] = s1[1] = s2[0] = s2[1] = 0; }
    void flat() { b0 = 1; b1 = b2 = a1 = a2 = 0; active = false; }
    void set (int kind, double f, double gDb, double q, double sr)
    {
        f = std::clamp (f, 5.0, 0.4999 * sr);
        if (kind == kPeak && std::abs (gDb) < 1.0e-4) { flat(); return; }
        const double A = std::pow (10.0, gDb / 40.0), w = 2.0 * kPi * f / sr, c = std::cos (w), s = std::sin (w), al = s / (2.0 * q);
        double B0 = 1, B1 = 0, B2 = 0, A0 = 1, A1 = 0, A2 = 0;
        switch (kind)
        {
            case kPeak: B0 = 1 + al * A; B1 = -2 * c; B2 = 1 - al * A; A0 = 1 + al / A; A1 = -2 * c; A2 = 1 - al / A; break;
            case kHighShelf:
            {
                const double sq = 2.0 * std::sqrt (A) * al;
                B0 = A * ((A + 1) + (A - 1) * c + sq); B1 = -2 * A * ((A - 1) + (A + 1) * c); B2 = A * ((A + 1) + (A - 1) * c - sq);
                A0 = (A + 1) - (A - 1) * c + sq; A1 = 2 * ((A - 1) - (A + 1) * c); A2 = (A + 1) - (A - 1) * c - sq; break;
            }
            case kHighPass: B0 = (1 + c) / 2; B1 = -(1 + c); B2 = (1 + c) / 2; A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
            case kLowPass:  B0 = (1 - c) / 2; B1 = 1 - c; B2 = (1 - c) / 2; A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
            case kHighPass1: { const double k = std::tan (kPi * f / sr); B0 = 1 / (1 + k); B1 = -B0; B2 = 0; A0 = 1; A1 = (k - 1) / (1 + k); A2 = 0; break; }
            case kLowPass1:  { const double k = std::tan (kPi * f / sr); B0 = k / (1 + k); B1 = B0; B2 = 0; A0 = 1; A1 = (k - 1) / (1 + k); A2 = 0; break; }
            default: flat(); return;
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; active = true;
    }
    inline float process (float x, int ch) noexcept
    {
        if (! active) return x;
        const double y = b0 * x + s1[ch];
        s1[ch] = b1 * x - a1 * y + s2[ch];
        s2[ch] = b2 * x - a2 * y;
        return (float) y;
    }
};

//==============================================================================
// GATE: expansor 1:2 por debajo del umbral (en el umbral maximo silencia casi todo, como la referencia)
struct Gate
{
    double sr = 48000; float env = 0, gDb = 0;
    void prepare (double s) { sr = s; env = 0; gDb = 0; }
    float process (float* L, float* R, int n, float thrDb)
    {
        if (thrDb <= -79.5f) { gDb = 0; env = 0; return 0.0f; }
        const float rel = std::exp (-1.0f / (0.05f * (float) sr)), ga = std::exp (-1.0f / (0.001f * (float) sr)), gr = std::exp (-1.0f / (0.08f * (float) sr));
        float minDb = 0;
        for (int i = 0; i < n; ++i)
        {
            const float a = std::max (std::abs (L[i]), R ? std::abs (R[i]) : 0.0f);
            env = a > env ? a : rel * env + (1 - rel) * a;
            const float t = std::max (-90.0f, std::min (0.0f, g2db (env) - thrDb));
            gDb = t > gDb ? ga * gDb + (1 - ga) * t : gr * gDb + (1 - gr) * t;
            const float g = db2g (gDb);
            L[i] *= g; if (R) R[i] *= g;
            minDb = std::min (minDb, gDb);
        }
        return minDb;
    }
};

//==============================================================================
// DYNAMICS: 2 etapas en serie (curva con knee + ataque/release en dB), filtro previo por modo,
// lookahead de ~4 ms (fijo para no cambiar la latencia), saturacion, makeup automatico con COMP y COLOR a la salida
struct Dynamics
{
    double sr = 48000; int la = 190, wp = 0;
    std::vector<float> dlL, dlR, detL, detR;   // retardo fijo (latencia constante) y copia sin retardo para el detector
    Biquad pre, preDet, eq[2], col[3];
    float gA = 0, gB = 0, eA = 0, eB = 0, satEnv = 0, lastGr = 0;
    int curMode = -1; float curColor = -1;

    void prepare (double s, int maxBlock)
    {
        (void) maxBlock;
        sr = s; la = (int) std::lround (kLookaheadSec * sr);
        dlL.assign ((size_t) la + 1, 0.0f); dlR.assign ((size_t) la + 1, 0.0f); wp = 0;
        detL.assign ((size_t) std::max (1, maxBlock), 0.0f); detR.assign ((size_t) std::max (1, maxBlock), 0.0f);
        curMode = -1; curColor = -1; reset();
    }
    void reset()
    {
        gA = gB = eA = eB = satEnv = 0; lastGr = 0;
        pre.reset(); preDet.reset(); for (auto& e : eq) e.reset(); for (auto& c : col) c.reset();
    }
    int latency() const { return la; }

    // Siempre (modulo encendido o apagado): retrasa la senal 'la' muestras y guarda la copia sin retraso
    void delayStage (float* L, float* R, int n)
    {
        if ((int) detL.size() < n) { detL.resize ((size_t) n); detR.resize ((size_t) n); }
        const int sz = (int) dlL.size();
        for (int i = 0; i < n; ++i)
        {
            const float l = L[i], r = R ? R[i] : l;
            detL[(size_t) i] = l; detR[(size_t) i] = r;
            dlL[(size_t) wp] = l; dlR[(size_t) wp] = r;
            wp = (wp + 1) % sz;
            L[i] = dlL[(size_t) wp]; if (R) R[i] = dlR[(size_t) wp];
        }
    }

    static float gc (float l, float thr, float ratio, float knee) noexcept
    {
        const float o = l - thr, sl = 1.0f - 1.0f / ratio, w = std::max (knee, 1.0e-4f);
        if (2 * o < -w) return 0.0f;
        if (2 * o > w) return sl * o;
        return sl * (o + w * 0.5f) * (o + w * 0.5f) / (2 * w);
    }
    // COMP (0..100) -> desplazamiento de umbrales y makeup (medido en el modo 1 a 25/50/100 %)
    static float interp (const float* v, float pct) noexcept
    {
        static const float x[4] { 0, 25, 50, 100 };
        pct = std::clamp (pct, 0.0f, 100.0f);
        int i = pct < 25 ? 0 : (pct < 50 ? 1 : 2);
        const float t = (pct - x[i]) / (x[i + 1] - x[i]);
        return v[i] + t * (v[i + 1] - v[i]);
    }

    void setMode (int m)
    {
        if (m == curMode) return;
        curMode = m; const auto& d = kDyn[m];
        if (d.hpF > 1) { pre.set (kHighPass, d.hpF, 0, d.hpQ, sr); preDet.set (kHighPass, d.hpF, 0, d.hpQ, sr); } else { pre.flat(); preDet.flat(); }
        for (int i = 0; i < 2; ++i) if (d.eq[i][1] != 0) eq[i].set (kPeak, d.eq[i][0], d.eq[i][1], d.eq[i][2], sr); else eq[i].flat();
    }
    void setColor (float c01)
    {
        if (std::abs (c01 - curColor) < 1.0e-4f) return;
        curColor = c01;
        const float amt = std::abs (c01 - 0.5f) * 2.0f;
        const auto& set = c01 < 0.5f ? kColorBright : kColorDark;
        for (int i = 0; i < 3; ++i) col[i].set (kPeak, set[i][0], set[i][1] * amt, set[i][2], sr);
    }

    // procesa en el lugar; devuelve la reduccion maxima (dB, >= 0)
    float process (float* L, float* R, int n, int mode, float comp, float color01)
    {
        setMode (std::clamp (mode, 0, kNumDyn - 1)); setColor (color01);
        const auto& d = kDyn[curMode];
        const float tA = d.a.thr + interp (kCompDA, comp), tB = d.b.thr + interp (kCompDB, comp);
        const float mk = d.mk * interp (kCompMk, comp), mkl = db2g (mk);
        auto k = [this] (float t) { return std::exp (-1.0f / (std::max (t, 1.0e-6f) * (float) sr)); };
        const float aA = k (d.a.att), rA = k (d.a.rel), aB = k (d.b.att), rB = k (d.b.rel);
        const float dA = d.a.det > 0 ? k (d.a.det) : 0.0f, dB = d.b.det > 0 ? k (d.b.det) : 0.0f, sRel = k (0.02f);
        float maxGr = 0;
        for (int i = 0; i < n; ++i)
        {
            float vl = pre.process (L[i], 0), vr = R ? pre.process (R[i], 1) : vl;
            float xl = vl, xr = vr;
            if (d.lookahead && i < (int) detL.size())   // el detector ve la senal ~4 ms antes
            { xl = preDet.process (detL[(size_t) i], 0); xr = preDet.process (detR[(size_t) i], 1); }
            // etapa A
            float pk = std::max (std::abs (xl), std::abs (xr));
            eA = d.a.det > 0 ? std::max (pk, dA * eA) : pk;
            const float ta = gc (g2db (eA), tA, d.a.ratio, d.a.knee);
            gA = ta > gA ? aA * gA + (1 - aA) * ta : rA * gA + (1 - rA) * ta;
            const float ga = db2g (-gA);
            // etapa B (ve la salida de A)
            pk *= ga;
            eB = d.b.det > 0 ? std::max (pk, dB * eB) : pk;
            const float tb = gc (g2db (eB), tB, d.b.ratio, d.b.knee);
            gB = tb > gB ? aB * gB + (1 - aB) * tb : rB * gB + (1 - rB) * tb;
            const float g = ga * db2g (-gB);
            vl *= g; vr *= g;
            const float gr = gA + gB;
            maxGr = std::max (maxGr, gr);
            // saturacion impar que crece con la compresion (normalizada por la envolvente)
            if (d.satBase > -200)
            {
                const float a = std::max (std::abs (vl), std::abs (vr));
                satEnv = a > satEnv ? a : sRel * satEnv;
                const float c = std::min (0.6f, 4.0f * db2g (d.satBase + d.satSlope * gr));
                const float inv = 1.0f / (satEnv * satEnv + 1.0e-9f);
                vl -= c * vl * vl * vl * inv; vr -= c * vr * vr * vr * inv;
            }
            vl *= mkl; vr *= mkl;
            for (auto& e : eq) { vl = e.process (vl, 0); vr = e.process (vr, 1); }
            for (auto& c : col) { vl = c.process (vl, 0); vr = c.process (vr, 1); }
            L[i] = vl; if (R) R[i] = vr;
        }
        lastGr = maxGr;
        return maxGr;
    }
};

// FOCUS mostrado (4..20 kHz) -> frecuencia real del detector (medida en minimo, centro y maximo)
inline float focusToDetector (float focusHz) noexcept
{
    const float x = std::log (std::clamp (focusHz, 4000.0f, 20000.0f));
    const float x0 = std::log (4000.0f), x1 = std::log (10000.0f), x2 = std::log (20000.0f);
    const float y0 = std::log (kDsFocusMin), y1 = std::log (kDsFocusMid), y2 = std::log (kDsFocusMax);
    return std::exp (x < x1 ? y0 + (x - x0) / (x1 - x0) * (y1 - y0) : y1 + (x - x1) / (x2 - x1) * (y2 - y1));
}

//==============================================================================
// DE-ESS: detector pasa-altos en FOCUS; baja la banda alta (division de 1er orden)
struct DeEsser
{
    double sr = 48000; Biquad sc, split; float env = 0, gr = 0; float curF = -1;
    void prepare (double s) { sr = s; env = gr = 0; curF = -1; sc.reset(); split.reset(); }
    float process (float* L, float* R, int n, float amt01, float focusHz)
    {
        if (amt01 <= 0.001f) { env = 0; gr = 0; return 0.0f; }
        const float f = std::min (focusHz, (float) (0.45 * sr));
        if (std::abs (f - curF) > 0.5f)
        {
            curF = f;
            sc.set (kHighPass, f, 0, kDsQ, sr);
            split.set (kLowPass1, std::min (kDsSplit * f, 0.45f * (float) sr), 0, 0.7, sr);
        }
        // umbral: 50 % y 100 % medidos; de 0 a 50 % baja desde 30 dB por encima
        const float thrUse = amt01 >= 0.5f ? kDsThr[0] + (amt01 - 0.5f) * 2.0f * (kDsThr[1] - kDsThr[0])
                                           : kDsThr[0] + (0.5f - amt01) * 2.0f * 30.0f;
        const float a = std::exp (-1.0f / (kDsAtt * (float) sr)), r = std::exp (-1.0f / (kDsRel * (float) sr));
        float maxGr = 0;
        for (int i = 0; i < n; ++i)
        {
            const float m = R ? 0.5f * (L[i] + R[i]) : L[i];
            const float h = std::abs (sc.process (m, 0));
            env = h > env ? a * env + (1 - a) * h : r * env + (1 - r) * h;
            const float lvl = g2db (env);
            gr = std::min (kDsRange, lvl > thrUse ? (lvl - thrUse) * (1.0f - 1.0f / kDsRatio) : 0.0f);
            maxGr = std::max (maxGr, gr);
            const float g = db2g (-gr) - 1.0f;
            const float lo = split.process (L[i], 0);
            L[i] += g * (L[i] - lo);
            if (R) { const float lo2 = split.process (R[i], 1); R[i] += g * (R[i] - lo2); }
        }
        return maxGr;
    }
};

//==============================================================================
// TONE: 7 modos con LOW / MID / HIGH (+-100 %), AIR+ (0..100 %) y filtros Low/High Cut de 18 dB/oct
struct Tone
{
    double sr = 48000;
    static constexpr int kMax = 16;
    std::array<Biquad, kMax> bands;
    Biquad lc1, lc2, hc1, hc2;
    int nb = 0; float cur[6] { -9, -9, -9, -9, -9, -9 }; float curLc = -1, curHc = -1;
    void prepare (double s) { sr = s; for (auto& c : cur) c = -9; curLc = curHc = -1; reset(); }
    void reset() { for (auto& b : bands) b.reset(); lc1.reset(); lc2.reset(); hc1.reset(); hc2.reset(); }
    void update (int mode, float low, float mid, float high, float air)
    {
        const float v[6] { (float) mode, low, mid, high, air, 0 };
        bool same = true; for (int i = 0; i < 5; ++i) same = same && std::abs (v[i] - cur[i]) < 1.0e-4f;
        if (same) return;
        for (int i = 0; i < 5; ++i) cur[i] = v[i];
        nb = 0;
        auto add = [this] (const ToneBand& b, float scale)
        {
            if (nb >= kMax || b.kind < 0) return;
            const float g = b.kind == kHighPass ? 0.0f : b.g * scale;
            if (b.kind != kHighPass && std::abs (g) < 1.0e-3f) return;
            bands[(size_t) nb++].set (b.kind, b.f, g, b.q, sr);
        };
        const auto& m = kTone[std::clamp (mode, 0, kNumTone - 1)];
        for (const auto& b : m.fixed) add (b, 1.0f);
        for (const auto& b : (low >= 0 ? m.lowPos : m.lowNeg)) add (b, std::abs (low));
        for (const auto& b : (mid >= 0 ? m.midPos : m.midNeg)) add (b, std::abs (mid));
        for (const auto& b : (high >= 0 ? m.highPos : m.highNeg)) add (b, std::abs (high));
        for (const auto& b : kAir) add (b, air);
        for (int i = nb; i < kMax; ++i) bands[(size_t) i].flat();
    }
    void setCuts (float lcHz, float hcHz)
    {
        if (std::abs (lcHz - curLc) > 0.01f)
        {
            curLc = lcHz;
            if (lcHz <= 20.5f) { lc1.flat(); lc2.flat(); }
            else { lc1.set (kHighPass1, lcHz, 0, 0.7, sr); lc2.set (kHighPass, lcHz, 0, 1.0, sr); }
        }
        if (std::abs (hcHz - curHc) > 0.01f)
        {
            curHc = hcHz;
            if (hcHz >= 19900.0f) { hc1.flat(); hc2.flat(); }
            else { hc1.set (kLowPass1, hcHz, 0, 0.7, sr); hc2.set (kLowPass, hcHz, 0, 1.0, sr); }
        }
    }
    // respuesta (dB) en f de las bandas y filtros actuales (para dibujar la curva)
    static double magDb (const Biquad& b, double f, double sr)
    {
        if (! b.active) return 0.0;
        const double w = 2.0 * kPi * f / sr;
        const double cr = std::cos (w), ci = -std::sin (w), c2r = std::cos (2 * w), c2i = -std::sin (2 * w);
        const double nr = b.b0 + b.b1 * cr + b.b2 * c2r, ni = b.b1 * ci + b.b2 * c2i;
        const double dr = 1.0 + b.a1 * cr + b.a2 * c2r, di = b.a1 * ci + b.a2 * c2i;
        return 10.0 * std::log10 ((nr * nr + ni * ni) / (dr * dr + di * di) + 1.0e-30);
    }
    double responseDb (double f) const
    {
        double d = 0; for (int k = 0; k < nb; ++k) d += magDb (bands[(size_t) k], f, sr);
        for (auto* b : { &lc1, &lc2, &hc1, &hc2 }) d += magDb (*b, f, sr);
        return d;
    }
    void processBands (float* L, float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R ? R[i] : 0.0f;
            for (int k = 0; k < nb; ++k) { l = bands[(size_t) k].process (l, 0); if (R) r = bands[(size_t) k].process (r, 1); }
            L[i] = l; if (R) R[i] = r;
        }
    }
    void processCuts (float* L, float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R ? R[i] : 0.0f;
            l = hc2.process (hc1.process (lc2.process (lc1.process (l, 0), 0), 0), 0);
            if (R) r = hc2.process (hc1.process (lc2.process (lc1.process (r, 1), 1), 1), 1);
            L[i] = l; if (R) R[i] = r;
        }
    }
};
} // namespace v3x
