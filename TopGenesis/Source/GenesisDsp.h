#pragma once
// TOP GENESIS (AnalogHM): motor de sintesis. Cuatro motores por voz (Analogico, FM, Piano, Cuerda), filtro,
// envolventes, LFO y efectos globales. Todo propio, sin dependencias fuera de la libreria estandar.
#include <array>
#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace gen
{
constexpr double kPi = 3.14159265358979323846, kTwoPi = 6.28318530717958647692;
inline float clampf (float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline double mtof (double n) { return 440.0 * std::pow (2.0, (n - 69.0) / 12.0); }

struct Rng
{
    uint32_t s = 0x9e3779b9u;
    explicit Rng (uint32_t seed = 0x9e3779b9u) : s (seed ? seed : 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float) (next() & 0xffffffu) / 16777215.0f; }        // 0..1
    float bi() { return uni() * 2.0f - 1.0f; }                                 // -1..1
};

// ---------------------------------------------------------------------------------------------------------------
// Parametros de una voz: una foto por bloque, sacada de los parametros del plugin
enum Engine { kAnalog = 0, kFM, kPiano, kString };
enum Wave { kSaw = 0, kSquare, kTri, kSine };
enum FType { kLP = 0, kBP, kHP };
enum LfoDest { kToFilter = 0, kToPitch, kToAmp };

struct VoiceParams
{
    int engine = kAnalog, wave1 = kSaw, wave2 = kSaw, unison = 1, ftype = kLP, lfoDest = kToFilter;
    float mix2 = 0.5f, semi2 = 0, detune = 0.15f, sub = 0, noise = 0, pw = 0.5f;
    float timbre = 0.5f, body = 0.5f, fmRatio = 1.0f;
    float cutoff = 8000, reso = 0.1f, fenv = 0.3f, fkey = 0.5f;
    float fA = 0.001f, fD = 0.3f, fS = 0.3f, fR = 0.3f;
    float aA = 0.002f, aD = 0.5f, aS = 0.8f, aR = 0.25f;
    float lfoDepth = 0, pitchAmt = 0, pitchDec = 0.05f, glide = 0, velSens = 0.6f, width = 0.5f;
    float bend = 0;               // semitonos (rueda de pitch)
    float lfoValue = 0;           // valor actual del LFO global (-1..1), lo pone el procesador
};

// ---------------------------------------------------------------------------------------------------------------
// Envolvente ADSR: ataque lineal, caida y relajo exponenciales
struct Adsr
{
    enum Stage { Idle, Att, Dec, Sus, Rel } stage = Idle;
    float v = 0, sr = 48000;
    float aInc = 1, dCoef = 0, rCoef = 0, sus = 1;
    void set (float a, float d, float s, float r)
    {
        aInc = 1.0f / std::max (1.0f, a * sr);
        dCoef = std::exp (-4.6f / std::max (1.0f, d * sr));            // -40 dB en el tiempo dado
        rCoef = std::exp (-4.6f / std::max (1.0f, r * sr));
        sus = s;
    }
    void on (bool legato) { if (! legato || stage == Idle || stage == Rel) stage = Att; }
    void off() { if (stage != Idle) stage = Rel; }
    bool active() const { return stage != Idle; }
    float next()
    {
        switch (stage)
        {
            case Att: v += aInc; if (v >= 1.0f) { v = 1.0f; stage = Dec; } break;
            case Dec: v = sus + (v - sus) * dCoef; if (std::abs (v - sus) < 1e-4f) { v = sus; stage = Sus; } break;
            case Sus: v = sus; break;
            case Rel: v *= rCoef; if (v < 1e-5f) { v = 0; stage = Idle; } break;
            default: v = 0; break;
        }
        return v;
    }
};

// ---------------------------------------------------------------------------------------------------------------
// Filtro de estado variable (topologia sin retardo, estable con modulacion rapida)
struct Svf
{
    float ic1 = 0, ic2 = 0, g = 0.1f, k = 1.4f, a1 = 0, a2 = 0, a3 = 0;
    void reset() { ic1 = ic2 = 0; }
    void set (float fc, float res, float sr)
    {
        fc = clampf (fc, 16.0f, sr * 0.45f);
        g = (float) std::tan (kPi * fc / sr);
        k = 2.0f - 1.94f * clampf (res, 0.0f, 1.0f);
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    float process (float v0, int type)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        if (type == kBP) return v1 * k;
        if (type == kHP) return v0 - k * v1 - v2;
        return v2;
    }
};

inline float polyBlep (double t, double dt)
{
    if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
    return 0.0f;
}
inline float oscWave (int w, double ph, double dt, float pw)
{
    switch (w)
    {
        case kSaw: return (float) (2.0 * ph - 1.0) - polyBlep (ph, dt);
        case kSquare:
        {
            float v = ph < pw ? 1.0f : -1.0f;
            v += polyBlep (ph, dt);
            double p2 = ph - pw; if (p2 < 0) p2 += 1.0;
            v -= polyBlep (p2, dt);
            return v;
        }
        case kTri: return (float) (ph < 0.5 ? 4.0 * ph - 1.0 : 3.0 - 4.0 * ph);
        default: return (float) std::sin (kTwoPi * ph);
    }
}

// ---------------------------------------------------------------------------------------------------------------
// Piano modal: suma de parciales con inarmonicidad de cuerda, dos cuerdas por nota (batido), decaimiento en dos
// etapas (golpe + sonido que queda), espectro del martillo segun la fuerza y el punto de golpe (1/8 de la cuerda).
struct PianoModal
{
    static constexpr int kMax = 28;
    int n = 0;
    std::array<float, kMax> re {}, im {}, c {}, s {}, re2 {}, im2 {}, c2 {}, s2 {}, aF {}, aS {}, dF {}, dS {};
    int renorm = 0;
    void start (double f0, float vel, float hard, float body, float sr, Rng& rng)
    {
        const double note = 69.0 + 12.0 * std::log2 (f0 / 440.0);
        const double B = 0.00008 * std::pow (2.0, (note - 40.0) / 14.0);          // inarmonicidad: crece hacia agudos
        const double t60 = clampf ((float) (9.0 * std::pow (2.0, -(note - 36.0) / 15.0)), 0.6f, 14.0f) * (0.6 + 0.8 * body);
        const float p = 2.1f - 1.3f * clampf (hard * (0.45f + 0.75f * vel), 0.0f, 1.2f);   // pendiente del martillo
        const float detC = (0.25f + 1.6f * body) * (note < 40 ? 0.6f : 1.0f);         // desafinacion entre cuerdas (cents)
        n = 0;
        float norm = 0;
        for (int k = 1; k <= kMax; ++k)
        {
            const double fk = k * f0 * std::sqrt (1.0 + B * k * k);
            if (fk > sr * 0.45) break;
            float a = 1.0f / std::pow ((float) k, p);
            a *= 0.25f + 0.75f * std::abs ((float) std::sin (kPi * k / 8.3));        // punto de golpe
            if (fk > 4000) a *= (float) std::exp (-(fk - 4000) / (2500 + 6000 * hard)); // fieltro
            const double w1 = kTwoPi * fk / sr, w2 = kTwoPi * fk * std::pow (2.0, detC * (0.6 + 0.4 * rng.uni()) / 1200.0) / sr;
            const float ph1 = rng.uni() * (float) kTwoPi * 0.05f, ph2 = rng.uni() * (float) kTwoPi * 0.05f;
            re[n] = std::cos (ph1); im[n] = std::sin (ph1); c[n] = (float) std::cos (w1); s[n] = (float) std::sin (w1);
            re2[n] = std::cos (ph2); im2[n] = std::sin (ph2); c2[n] = (float) std::cos (w2); s2[n] = (float) std::sin (w2);
            const double tk = t60 / (1.0 + 0.0028 * k * k * (1.0 + 2.0 * hard)) ;     // agudos se apagan antes
            const double tFast = std::max (0.08, tk * 0.18), tSlow = tk;
            dF[n] = (float) std::exp (-6.9 / (tFast * sr)); dS[n] = (float) std::exp (-6.9 / (tSlow * sr));
            aF[n] = a * 0.72f; aS[n] = a * 0.28f;
            norm += a;
            ++n;
        }
        const float g = norm > 0 ? 0.9f / norm : 0.0f;
        for (int i = 0; i < n; ++i) { aF[i] *= g; aS[i] *= g; }
        renorm = 0;
    }
    float next()
    {
        float out = 0;
        for (int i = 0; i < n; ++i)
        {
            const float r = re[i] * c[i] - im[i] * s[i]; im[i] = re[i] * s[i] + im[i] * c[i]; re[i] = r;
            const float r2 = re2[i] * c2[i] - im2[i] * s2[i]; im2[i] = re2[i] * s2[i] + im2[i] * c2[i]; re2[i] = r2;
            aF[i] *= dF[i]; aS[i] *= dS[i];
            out += (im[i] + im2[i]) * (aF[i] + aS[i]);
        }
        if (++renorm >= 512)
        {
            renorm = 0;
            for (int i = 0; i < n; ++i)
            {
                const float m = 1.0f / std::sqrt (re[i] * re[i] + im[i] * im[i]); re[i] *= m; im[i] *= m;
                const float m2 = 1.0f / std::sqrt (re2[i] * re2[i] + im2[i] * im2[i]); re2[i] *= m2; im2[i] *= m2;
            }
        }
        return out * 0.5f;
    }
    // el apagador: al soltar la tecla las cuerdas se apagan rapido
    void damp (float sr, float rel)
    {
        const float d = std::exp (-6.9f / (std::max (0.04f, rel) * sr));
        for (int i = 0; i < n; ++i) { dF[i] = std::min (dF[i], d); dS[i] = std::min (dS[i], d); }
    }
};

// ---------------------------------------------------------------------------------------------------------------
// Cuerda pulsada (Karplus-Strong): linea de retardo con interpolacion pasa-todo y filtro de perdida
struct PluckString
{
    std::vector<float> buf;
    int w = 0, len = 2;
    float frac = 0, apC = 0, apZ = 0, lp = 0, damp = 0.5f, loss = 0.999f;
    void prepare (float sr) { buf.assign ((size_t) (sr / 20.0f) + 8, 0.0f); }
    void start (double f0, float vel, float bright, float body, float sr, Rng& rng)
    {
        if (buf.empty()) prepare (sr);
        damp = 0.08f + 0.6f * (1.0f - bright);                              // mas brillo = menos perdida de agudos
        // periodo del lazo = len + retardo del pasa-todo (frac) + retardo del filtro de perdida (d/(1-d))
        const float dl = (float) (sr / f0) - damp / (1.0f - damp);
        len = std::max (2, (int) dl);
        frac = dl - (float) len;
        if (frac < 0.1f && len > 2) { --len; frac += 1.0f; }
        apC = (1.0f - frac) / (1.0f + frac);
        const double t60 = (0.4 + 5.0 * body) * std::pow (2.0, -(69.0 + 12.0 * std::log2 (f0 / 440.0) - 52.0) / 24.0);
        loss = (float) std::pow (10.0, -3.0 / (t60 * f0));
        std::fill (buf.begin(), buf.end(), 0.0f);
        // excitacion: ruido filtrado (pua) con brillo segun la fuerza
        float y = 0; const float a = 0.25f + 0.7f * bright * (0.5f + 0.5f * vel);
        for (int i = 0; i < len; ++i) { y += a * (rng.bi() - y); buf[(size_t) i] = y; }
        // posicion de la pua: peine que quita armonicos (como pulsar a 1/6 del puente)
        const int pp = std::max (1, len / 6);
        for (int i = len - 1; i >= pp; --i) buf[(size_t) i] -= 0.6f * buf[(size_t) (i - pp)];
        float m = 0; for (int i = 0; i < len; ++i) m += buf[(size_t) i]; m /= (float) len;
        float pk = 1e-6f; for (int i = 0; i < len; ++i) { buf[(size_t) i] -= m; pk = std::max (pk, std::abs (buf[(size_t) i])); }
        for (int i = 0; i < len; ++i) buf[(size_t) i] *= 0.8f / pk;
        w = 0; apZ = 0; lp = 0;
    }
    float next()
    {
        // lectura del final de la linea (len muestras atras), pasa-todo fraccional, filtro de perdida
        const int N = len + 1;
        int r = w - len; if (r < 0) r += N;
        int r1 = r - 1; if (r1 < 0) r1 += N;
        const float x0 = buf[(size_t) r], x1 = buf[(size_t) r1];
        const float ap = apC * (x0 - apZ) + x1; apZ = ap;
        lp = (1.0f - damp) * ap + damp * lp;
        const float out = lp * loss;
        buf[(size_t) w] = out;
        if (++w >= N) w = 0;
        return out;
    }
    void dampen (float sr, float rel) { loss = std::min (loss, (float) std::pow (10.0, -3.0 / (std::max (0.03f, rel) * sr / std::max (2, len)))); }
};

// ---------------------------------------------------------------------------------------------------------------
// Una voz del sintetizador
struct Voice
{
    float sr = 48000;
    int note = -1, key = -1;                 // nota que suena y tecla que la dispara
    float vel = 1;
    bool held = false, sustained = false;
    uint64_t age = 0;
    double curNote = 60, targetNote = 60;
    double ph[7] {}, ph2[7] {}, phSub = 0;
    double fmC = 0, fmM = 0, fmT = 0; float fmPrev = 0;
    Adsr amp, fenv;
    Svf fl, fr, hn;
    PianoModal piano;
    PluckString pluck;
    Rng rng;
    float t = 0, hamm = 0, lfoDelay = 0;
    int ctl = 0;
    float panL[7] {}, panR[7] {}, detF[7] {};
    double dR1[7] {}, dR2[7] {}; float lastSpread = -1.0f, lastDet = -1.0f;
    float lastCut = -1, lastRes = -1;

    void prepare (float sampleRate, uint32_t seed) { sr = sampleRate; amp.sr = fenv.sr = sr; rng = Rng (seed); pluck.prepare (sr); }
    bool active() const { return amp.active(); }
    void kill() { amp.stage = Adsr::Idle; amp.v = 0; note = -1; key = -1; held = sustained = false; }

    void start (int n, int k, float velocity, const VoiceParams& p, bool legato, uint64_t stamp)
    {
        note = n; key = k; vel = velocity; held = true; sustained = false; age = stamp;
        targetNote = n;
        if (! legato || p.glide <= 0.0001f || ! amp.active()) curNote = n;
        amp.set (p.aA, p.aD, p.aS, p.aR); fenv.set (p.fA, p.fD, p.fS, p.fR);
        amp.on (legato && amp.active()); fenv.on (legato && fenv.active());
        if (legato && amp.active()) return;          // ligado: solo cambia la nota (glide), sin volver a atacar
        t = 0; ctl = 0; hamm = 1.0f; lastCut = -1; lfoDelay = 0; lastSpread = -1.0f;
        fl.reset(); fr.reset(); hn.reset();
        const int U = std::max (1, std::min (7, p.unison));
        for (int i = 0; i < U; ++i)
        {
            const float pos = U == 1 ? 0.0f : (float) i / (float) (U - 1) * 2.0f - 1.0f;     // -1..1
            detF[i] = pos;
            const float pan = 0.5f + 0.5f * pos * std::min (1.0f, p.width * 1.6f);
            panL[i] = std::cos (pan * (float) kPi * 0.5f); panR[i] = std::sin (pan * (float) kPi * 0.5f);
            ph[i] = U == 1 ? 0.0 : rng.uni(); ph2[i] = U == 1 ? 0.25 : rng.uni();
        }
        phSub = 0; fmC = fmM = fmT = 0; fmPrev = 0;
        const double f0 = mtof (n);
        if (p.engine == kPiano) piano.start (f0, vel, p.timbre, p.body, sr, rng);
        if (p.engine == kString) pluck.start (f0, vel, p.timbre, p.body, sr, rng);
    }
    void release (const VoiceParams& p)
    {
        held = false;
        amp.set (p.aA, p.aD, p.aS, p.aR); fenv.set (p.fA, p.fD, p.fS, p.fR);
        amp.off(); fenv.off();
        if (p.engine == kPiano) piano.damp (sr, std::max (0.08f, p.aR));
        if (p.engine == kString) pluck.dampen (sr, std::max (0.08f, p.aR));
    }

    // suma la voz en L y R
    void render (float* L, float* R, int ns, const VoiceParams& p)
    {
        if (! amp.active()) return;
        const int U = p.engine == kAnalog ? std::max (1, std::min (7, p.unison)) : 1;
        const float velGain = 1.0f - p.velSens + p.velSens * vel;
        const float uniNorm = 1.0f / std::sqrt ((float) U);
        const float glideCoef = p.glide > 0.0001f ? std::exp (-1.0f / (p.glide * sr * 0.35f)) : 0.0f;
        const float keyOff = (float) (curNote - 60.0);
        for (int i = 0; i < ns; ++i)
        {
            curNote = targetNote + (curNote - targetNote) * glideCoef;
            const float e = fenv.next();
            const float a = amp.next();
            t += 1.0f / sr;
            // control a 1/16 de la frecuencia de muestreo: filtro y tono
            float pitchMod = p.bend + (p.pitchAmt != 0.0f && t < 12.0f * std::max (0.003f, p.pitchDec) ? (float) (p.pitchAmt * std::exp (-t / std::max (0.003f, p.pitchDec))) : 0.0f);
            if (p.lfoDest == kToPitch) { lfoDelay = std::min (1.0f, lfoDelay + 1.0f / (0.35f * sr)); pitchMod += p.lfoDepth * 0.6f * lfoDelay * p.lfoValue; }
            if ((ctl++ & 15) == 0)
            {
                float cut = p.cutoff * std::pow (2.0f, p.fenv * 7.0f * e + p.fkey * keyOff / 12.0f);
                if (p.lfoDest == kToFilter) cut *= std::pow (2.0f, p.lfoDepth * 3.0f * p.lfoValue);
                cut *= std::pow (2.0f, 0.8f * p.velSens * (vel - 0.7f));
                if (std::abs (cut - lastCut) > 0.5f || p.reso != lastRes) { fl.set (cut, p.reso, sr); fr.g = fl.g; fr.k = fl.k; fr.a1 = fl.a1; fr.a2 = fl.a2; fr.a3 = fl.a3; lastCut = cut; lastRes = p.reso; }
            }
            const double nn = curNote + pitchMod;
            const double f = mtof (nn);
            float sl = 0, sr_ = 0;
            switch (p.engine)
            {
                case kAnalog:
                {
                    const double f2 = f * std::exp2 (p.semi2 / 12.0);
                    const float spread = p.detune * p.detune * 0.9f;                  // hasta ~0.9 semitono de abertura
                    if (spread != lastSpread || p.detune != lastDet)
                    {
                        const double off2 = std::pow (2.0, p.detune * 0.08 / 12.0);
                        for (int u = 0; u < 7; ++u) { dR1[u] = std::pow (2.0, (detF[u] * spread) / 12.0); dR2[u] = off2 / dR1[u]; }
                        lastSpread = spread; lastDet = p.detune;
                    }
                    const double inv = 1.0 / sr;
                    for (int u = 0; u < U; ++u)
                    {
                        const double dt1 = f * dR1[u] * inv, dt2 = f2 * dR2[u] * inv;
                        ph[u] += dt1; if (ph[u] >= 1.0) ph[u] -= 1.0;
                        ph2[u] += dt2; if (ph2[u] >= 1.0) ph2[u] -= 1.0;
                        const float o = oscWave (p.wave1, ph[u], dt1, p.pw) * (1.0f - 0.5f * p.mix2) + oscWave (p.wave2, ph2[u], dt2, p.pw) * p.mix2;
                        sl += o * panL[u]; sr_ += o * panR[u];
                    }
                    sl *= uniNorm; sr_ *= uniNorm;
                    phSub += f * 0.5 / sr; if (phSub >= 1.0) phSub -= 1.0;
                    const float sub = (float) std::sin (kTwoPi * phSub) * p.sub;
                    const float nz = rng.bi() * p.noise * 0.5f;
                    sl += (sub + nz) * 0.7071f; sr_ += (sub + nz) * 0.7071f;
                    break;
                }
                case kFM:
                {
                    // 3 operadores: portadora, modulador (razon) con retroalimentacion, y "pua" (x14) que se apaga rapido
                    const float idx = p.timbre * p.timbre * 9.0f * (0.25f + 0.75f * e) * (0.5f + 0.5f * vel);
                    const float tine = p.body * 2.2f * std::exp (-t * (18.0f + 30.0f * (1.0f - p.body))) * (0.4f + 0.6f * vel);
                    fmM += f * p.fmRatio / sr; if (fmM >= 1.0) fmM -= 1.0;
                    fmT += f * 14.0 / sr; if (fmT >= 1.0) fmT -= 1.0;
                    fmC += f / sr; if (fmC >= 1.0) fmC -= 1.0;
                    const float m = std::sin ((float) (kTwoPi * fmM) + fmPrev * p.body * 0.6f); fmPrev = m;
                    const float tn = std::sin ((float) (kTwoPi * fmT));
                    const float o = std::sin ((float) (kTwoPi * fmC) + idx * m + tine * tn);
                    const float sub = p.sub * (float) std::sin (kTwoPi * fmC * 0.5);
                    sl = sr_ = (o + sub) * 0.7071f;
                    break;
                }
                case kPiano:
                {
                    float o = piano.next() * 1.35f;
                    if (hamm > 1e-4f)                   // golpe del martillo: ruido corto con color
                    {
                        hamm *= std::exp (-1.0f / (0.004f * sr));
                        hn.set ((float) std::min (9000.0, f * 6.0), 0.3f, sr);
                        o += hn.process (rng.bi(), kBP) * hamm * 0.20f * vel * (0.3f + p.timbre);
                    }
                    const float pan = clampf (0.5f + (float) (curNote - 64.0) / 70.0f * p.width * 1.4f, 0.05f, 0.95f);
                    sl = o * std::cos (pan * (float) kPi * 0.5f) * 1.41f; sr_ = o * std::sin (pan * (float) kPi * 0.5f) * 1.41f;
                    break;
                }
                default:
                {
                    const float o = pluck.next() * 1.3f;
                    const float pan = clampf (0.5f + (float) (curNote - 60.0) / 80.0f * p.width, 0.1f, 0.9f);
                    sl = o * std::cos (pan * (float) kPi * 0.5f) * 1.41f; sr_ = o * std::sin (pan * (float) kPi * 0.5f) * 1.41f;
                    break;
                }
            }
            sl = fl.process (sl, p.ftype); sr_ = fr.process (sr_, p.ftype);
            float g = a * velGain * 0.35f;
            if (p.lfoDest == kToAmp) g *= 1.0f - 0.5f * p.lfoDepth * (1.0f + p.lfoValue);
            L[i] += sl * g; R[i] += sr_ * g;
            if (! amp.active()) { note = -1; key = -1; break; }
        }
        if (p.engine == kPiano && amp.active() && piano.n > 0 && t > 0.05f)
        {
            // si la cuerda ya no suena, la voz se libera sola
            float e = 0; for (int i = 0; i < piano.n; ++i) e += piano.aF[(size_t) i] + piano.aS[(size_t) i];
            if (e < 2e-5f) kill();
        }
    }
};

// ---------------------------------------------------------------------------------------------------------------
// Efectos globales
struct DelayLine
{
    std::vector<float> b; int w = 0;
    void prepare (int n) { b.assign ((size_t) std::max (4, n), 0.0f); w = 0; }
    void push (float v) { b[(size_t) w] = v; if (++w >= (int) b.size()) w = 0; }
    float readFrac (float d) const          // d muestras atras (>=1)
    {
        const int N = (int) b.size();
        d = clampf (d, 1.0f, (float) N - 2);
        const int di = (int) d; const float fr = d - (float) di;
        int i0 = w - di; if (i0 < 0) i0 += N;
        int i1 = i0 - 1; if (i1 < 0) i1 += N;
        return b[(size_t) i0] + fr * (b[(size_t) i1] - b[(size_t) i0]);
    }
    float readInt (int d) const { const int N = (int) b.size(); int i = w - d; while (i < 0) i += N; return b[(size_t) i]; }
};

struct Chorus
{
    DelayLine l, r; double ph = 0; float sr = 48000;
    void prepare (float s) { sr = s; l.prepare ((int) (0.05f * s)); r.prepare ((int) (0.05f * s)); }
    void process (float* L, float* R, int n, float mix)
    {
        if (mix <= 0.001f) { for (int i = 0; i < n; ++i) { l.push (L[i]); r.push (R[i]); } return; }
        for (int i = 0; i < n; ++i)
        {
            ph += 0.55 / sr; if (ph >= 1) ph -= 1;
            const float m1 = (float) std::sin (kTwoPi * ph), m2 = (float) std::sin (kTwoPi * (ph + 0.25));
            l.push (L[i]); r.push (R[i]);
            const float dl = l.readFrac ((0.012f + 0.0035f * m1) * sr), dr = r.readFrac ((0.013f + 0.0035f * m2) * sr);
            L[i] = L[i] * (1.0f - 0.45f * mix) + dl * 0.9f * mix;
            R[i] = R[i] * (1.0f - 0.45f * mix) + dr * 0.9f * mix;
        }
    }
};

struct TempoDelay
{
    DelayLine l, r; float sr = 48000, lpL = 0, lpR = 0, cur = -1;
    void prepare (float s) { sr = s; l.prepare ((int) (2.6f * s)); r.prepare ((int) (2.6f * s)); cur = -1; lpL = lpR = 0; }
    void process (float* L, float* R, int n, float mix, float timeSec, float fb)
    {
        const float target = clampf (timeSec * sr, 8.0f, 2.5f * sr);
        if (cur < 0) cur = target;
        if (mix <= 0.001f) { for (int i = 0; i < n; ++i) { l.push (0); r.push (0); } lpL = lpR = 0; return; }
        const float lpc = std::exp (-kTwoPi * 4200.0f / sr);
        for (int i = 0; i < n; ++i)
        {
            cur += (target - cur) * 0.0005f;
            const float dl = l.readFrac (cur), dr = r.readFrac (cur);
            lpL = dl + (lpL - dl) * lpc; lpR = dr + (lpR - dr) * lpc;
            // rebote cruzado (ping-pong suave)
            l.push (std::tanh ((L[i] + R[i]) * 0.5f * 0.9f + lpR * fb));
            r.push (std::tanh (lpL * fb));
            L[i] += dl * mix * 0.8f; R[i] += dr * mix * 0.8f;
        }
    }
};

// Reverb de 8 lineas con matriz de Householder. Longitudes ENTERAS (sin interpolacion: no se comen los agudos).
struct Reverb
{
    std::array<DelayLine, 8> d; std::array<int, 8> len {}; std::array<float, 8> lp {}; DelayLine pre;
    float sr = 48000, g = 0.8f, damp = 0.3f; float lastSize = -1;
    void prepare (float s) { sr = s; for (auto& x : d) x.prepare ((int) (0.25f * s)); pre.prepare ((int) (0.1f * s)); lastSize = -1; lp.fill (0); }
    void set (float size)
    {
        if (std::abs (size - lastSize) < 1e-4f) return;
        lastSize = size;
        static const int base[8] { 1031, 1187, 1307, 1447, 1567, 1723, 1873, 2039 };      // a 48 kHz
        const float sc = (0.45f + 1.2f * size) * sr / 48000.0f;
        for (int i = 0; i < 8; ++i) len[(size_t) i] = std::max (16, std::min ((int) (base[i] * sc), (int) d[(size_t) i].b.size() - 2));
        const float rt = 0.6f + 5.4f * size * size;                                       // segundos
        const float meanLen = (float) (len[0] + len[7]) * 0.5f / sr;
        g = std::pow (10.0f, -3.0f * meanLen / rt);
        damp = 0.18f + 0.25f * (1.0f - size);
    }
    void process (float* L, float* R, int n, float mix, float size)
    {
        set (size);
        if (mix <= 0.001f) return;
        const int preD = (int) (0.012f * sr + 0.02f * size * sr);
        for (int i = 0; i < n; ++i)
        {
            pre.push ((L[i] + R[i]) * 0.5f);
            const float in = pre.readInt (preD);
            float x[8];
            for (int k = 0; k < 8; ++k)
            {
                const float v = d[(size_t) k].readInt (len[(size_t) k]);
                lp[(size_t) k] = v + (lp[(size_t) k] - v) * damp;
                x[k] = lp[(size_t) k];
            }
            float sum = 0; for (float v : x) sum += v; sum *= 0.25f;              // Householder: x - 2/N * suma
            for (int k = 0; k < 8; ++k) d[(size_t) k].push ((x[k] - sum) * g + (k & 1 ? in : -in) * 0.35f);
            const float wl = x[0] + x[2] + x[4] + x[6], wr = x[1] + x[3] + x[5] + x[7];
            L[i] = L[i] * (1.0f - 0.35f * mix) + wl * 0.42f * mix;
            R[i] = R[i] * (1.0f - 0.35f * mix) + wr * 0.42f * mix;
        }
    }
};
} // namespace gen
