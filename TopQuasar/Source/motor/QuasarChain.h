// TOP QUASAR (AnalogHM): la cadena de voz completa.
//   Afinacion + coros -> puerta -> previo (2x) -> tono (EQ) -> control (compresor, de-esser, cinta)
//   -> aire -> efectos (3 espacios) -> espacio (eco y reverb) -> salida
// Sin JUCE: se compila y se prueba fuera del plugin. Sin reservas de memoria en process().
#pragma once
#include "QuasarTune.h"
#include "DSP/Effects.h"      // tvc::PreampStage, tvc::StereoDelay
#include "V3/V3Engine.h"      // v3x::Gate, Dynamics, DeEsser
#include "V3/V3Fx.h"          // v3x::Reverb, SatEngine
#include <memory>

namespace qz
{
constexpr int maxChunk = 512;
constexpr int numFxSlots = 3;
constexpr int numColours = 6;
constexpr int numComps = 4;
constexpr int numRooms = 6;
constexpr int numDivs = 8;
constexpr int numEqPoints = 5;
// la perilla COMPRESION al 100 % llega al 75 % de la curva medida: de ahi para arriba solo aplasta
constexpr float compRange = 75.0f;

enum FxType { fxNone = 0, fxPhone, fxOldRadio, fxMegaphone, fxLoFi, fxChorus, fxPhaser, fxFlanger, fxTremolo, fxWide, fxDrive, fxSweep, fxRobot, fxSubOctave, numFx };

// color de previo -> modelo de saturacion
inline int colourType (int c) noexcept { static const int t[numColours] { 0, 1, 5, 4, 6, 7 }; return t[std::clamp (c, 0, numColours - 1)]; }
// caracter del compresor -> curva medida
inline int compMode (int c) noexcept { static const int m[numComps] { 1, 5, 3, 6 }; return m[std::clamp (c, 0, numComps - 1)]; }
// sala -> reverb medida
inline int roomMode (int c) noexcept { static const int m[numRooms] { 7, 5, 6, 0, 8, 10 }; return m[std::clamp (c, 0, numRooms - 1)]; }
inline double divBeats (int d) noexcept { static const double b[numDivs] { 0.25, 1.0 / 3.0, 0.5, 0.75, 1.0, 1.5, 2.0, 4.0 }; return b[std::clamp (d, 0, numDivs - 1)]; }

struct EqBand { float f = 1000.0f, g = 0.0f, q = 0.9f; };

struct Params
{
    float inGain = 0.0f, outGain = 0.0f, mix = 1.0f;
    bool bypass = false, direct = false, safety = true;

    bool tuneOn = true;
    TuneSettings tune;

    bool preOn = true; int colour = 1; float drive = 0.25f, body = 0.0f, bright = 0.0f;

    bool eqOn = true; float hp = 80.0f, lp = 20000.0f;
    std::array<EqBand, numEqPoints> eq { { { 110.0f, 0.0f, 0.7f }, { 320.0f, 0.0f, 1.0f }, { 1200.0f, 0.0f, 0.9f }, { 4200.0f, 0.0f, 0.9f }, { 10500.0f, 0.0f, 0.7f } } };

    float gate = -80.0f;
    bool compOn = true; int comp = 0; float compAmt = 0.5f, compColour = 0.5f;
    float deess = 0.0f, deessFreq = 8000.0f;
    float tape = 0.0f;

    bool airOn = true; float silk = 0.0f, shine = 0.0f, airFreq = 11000.0f;

    struct Fx { int type = fxNone; float amt = 0.5f; };
    std::array<Fx, numFxSlots> fx {};
    bool fxOn = true; float fxMix = 1.0f;

    bool spaceOn = true;
    int room = 0; float revAmt = 0.0f, revLen = 0.5f, revTone = 0.5f;
    float dlyAmt = 0.0f, dlyFb = 0.3f; int dlyDiv = 4; bool dlyPing = false;
    float duck = 0.3f, width = 1.0f;

    double bpm = 120.0;
};

struct Meters
{
    std::atomic<float> inPk { 0.0f }, outPk { 0.0f };
    std::atomic<float> gr { 0.0f }, deess { 0.0f }, gate { 0.0f };
    std::atomic<float> act[8] {};   // actividad de cada etapa (para las luces)
};

//==============================================================================
// Sobremuestreo 2x con filtro de media banda (FIR, fase lineal). Latencia total: (N-1)/2 muestras.
class Over2
{
public:
    static constexpr int N = 47, latency = (N - 1) / 2;
    void prepare()
    {
        double sum = 0.0;
        const int M = (N - 1) / 2;
        for (int i = 0; i < N; ++i)
        {
            const int k = i - M;
            const double s = k == 0 ? 0.5 : std::sin (3.14159265358979 * k * 0.5) / (3.14159265358979 * k);
            const double w = 0.42 - 0.5 * std::cos (2.0 * 3.14159265358979 * i / (N - 1)) + 0.08 * std::cos (4.0 * 3.14159265358979 * i / (N - 1));
            h[(size_t) i] = (float) (s * w);
            sum += s * w;
        }
        for (auto& v : h) v = (float) (v / sum);
        reset();
    }
    void reset() { up.fill (0.0f); dn.fill (0.0f); upPos = dnPos = 0; }
    // una muestra -> dos muestras
    inline void upsample (float x, float& a, float& b) noexcept
    {
        a = push (up, upPos, 2.0f * x);
        b = push (up, upPos, 0.0f);
    }
    // dos muestras -> una
    inline float downsample (float a, float b) noexcept
    {
        const float y = push (dn, dnPos, a);
        push (dn, dnPos, b);
        return y;
    }
private:
    inline float push (std::array<float, 64>& z, int& pos, float x) noexcept
    {
        z[(size_t) pos] = x;
        float y = 0.0f;
        for (int i = 0; i < N; ++i) y += h[(size_t) i] * z[(size_t) ((pos - i + 64) & 63)];
        pos = (pos + 1) & 63;
        return y;
    }
    std::array<float, N> h {};
    std::array<float, 64> up {}, dn {};
    int upPos = 0, dnPos = 0;
};

//==============================================================================
// Un espacio de efectos
class FxUnit
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        int size = 1;
        while (size < (int) (sr * 0.06)) size <<= 1;
        for (auto& d : dl) d.assign ((size_t) size, 0.0f);
        for (auto& s : shift) s.prepare (sr, 0.03);
        type = -1;
        reset();
    }
    void reset()
    {
        for (auto& d : dl) std::fill (d.begin(), d.end(), 0.0f);
        for (auto& s : shift) s.reset();
        for (auto& c : f) for (auto& b : c) b.reset();
        for (auto& c : ap) for (auto& z : c) z = 0.0f;
        fb[0] = fb[1] = 0.0f; hold[0] = hold[1] = 0.0f; holdPh = 0.0; w = 0; lfo = 0.0; lastSweep = -1.0;
    }

    void process (float* L, float* R, int n, int newType, float amt, double bpm) noexcept
    {
        if (newType != type) { type = newType; reset(); setup(); }
        if (type <= fxNone || type >= numFx || amt <= 0.001f) return;
        const float a = std::clamp (amt, 0.0f, 1.0f);
        const double beat = 60.0 / std::max (40.0, bpm);
        const int mask = (int) dl[0].size() - 1;

        for (int i = 0; i < n; ++i)
        {
            const float dryL = L[i], dryR = R ? R[i] : L[i];
            float x[2] { dryL, dryR };
            float y[2] { dryL, dryR };
            float wet = a;
            switch (type)
            {
                case fxPhone:
                case fxOldRadio:
                case fxMegaphone:
                {
                    const float drv = type == fxMegaphone ? 8.0f : type == fxPhone ? 2.0f : 1.6f;
                    for (int c = 0; c < 2; ++c)
                    {
                        float v = f[c][1].process (f[c][0].process (x[c]));
                        v = std::tanh (v * drv) / std::sqrt (drv);
                        y[c] = f[c][3].process (f[c][2].process (v)) * (type == fxMegaphone ? 0.9f : 1.25f);
                    }
                    wet = std::min (1.0f, a * 1.3f);
                    break;
                }
                case fxLoFi:
                {
                    const double rate = 22000.0 - 16000.0 * a;
                    holdPh += rate / sr;
                    if (holdPh >= 1.0)
                    {
                        holdPh -= std::floor (holdPh);
                        const float q = std::pow (2.0f, 11.0f - 5.0f * a);
                        for (int c = 0; c < 2; ++c) hold[c] = std::round (x[c] * q) / q;
                    }
                    for (int c = 0; c < 2; ++c) y[c] = f[c][0].process (hold[c]);
                    wet = std::min (1.0f, a * 1.5f);
                    break;
                }
                case fxChorus:
                case fxFlanger:
                {
                    const bool fl = type == fxFlanger;
                    lfo += (fl ? 0.22 : 0.62) / sr; lfo -= std::floor (lfo);
                    for (int c = 0; c < 2; ++c)
                    {
                        dl[c][(size_t) (w & mask)] = x[c] + (fl ? 0.62f * fb[c] : 0.0f);
                        const double ph = 6.283185307 * (lfo + 0.25 * c);
                        const double ms = fl ? 1.2 + 2.6 * (0.5 + 0.5 * std::sin (ph)) : 13.0 + 3.5 * std::sin (ph);
                        const double d = ms * 0.001 * sr;
                        const int di = (int) d; const float fr = (float) (d - di);
                        const float s0 = dl[c][(size_t) ((w - di) & mask)], s1 = dl[c][(size_t) ((w - di - 1) & mask)];
                        const float v = s0 + fr * (s1 - s0);
                        fb[c] = v;
                        y[c] = 0.75f * (x[c] + v);
                    }
                    ++w;
                    break;
                }
                case fxPhaser:
                {
                    lfo += 0.3 / sr; lfo -= std::floor (lfo);
                    for (int c = 0; c < 2; ++c)
                    {
                        const double fq = 220.0 * std::pow (16.0, 0.5 - 0.5 * std::cos (6.283185307 * (lfo + 0.2 * c)));
                        const double t = std::tan (3.14159265 * std::min (fq, 0.45 * sr) / sr);
                        const float k = (float) ((t - 1.0) / (t + 1.0));
                        float v = x[c] + 0.45f * fb[c];
                        for (int s = 0; s < 6; ++s) { const float o = k * v + ap[c][s]; ap[c][s] = v - k * o; v = o; }
                        fb[c] = v;
                        y[c] = 0.65f * (x[c] + v);
                    }
                    break;
                }
                case fxTremolo:
                {
                    lfo += 1.0 / (beat * 0.5 * sr); lfo -= std::floor (lfo);
                    const float g = (float) (0.5 + 0.5 * std::cos (6.283185307 * lfo));
                    for (int c = 0; c < 2; ++c) y[c] = x[c] * g * 1.3f;
                    break;
                }
                case fxWide:
                {
                    const float m = 0.5f * (x[0] + x[1]);
                    const float up = shift[0].process (m, 1.0052f), dn = shift[1].process (m, 0.9948f);
                    y[0] = 0.8f * x[0] + 0.7f * up;
                    y[1] = 0.8f * x[1] + 0.7f * dn;
                    break;
                }
                case fxDrive:
                {
                    const float drv = 2.0f + 14.0f * a;
                    for (int c = 0; c < 2; ++c)
                        y[c] = f[c][0].process (std::tanh (x[c] * drv + 0.15f) - 0.149f) * (0.9f / std::sqrt (drv)) * 1.6f;
                    wet = std::min (1.0f, a * 1.6f);
                    break;
                }
                case fxSweep:
                {
                    lfo += 1.0 / (beat * 8.0 * sr); lfo -= std::floor (lfo);
                    if ((i & 15) == 0)
                    {
                        const double fq = 300.0 * std::pow (30.0, 0.5 - 0.5 * std::cos (6.283185307 * lfo));
                        for (int c = 0; c < 2; ++c) f[c][0].setLowPass (sr, std::min (fq, 0.45 * sr), 2.2);
                    }
                    for (int c = 0; c < 2; ++c) y[c] = f[c][0].process (x[c]);
                    break;
                }
                case fxRobot:
                {
                    lfo += 72.0 / sr; lfo -= std::floor (lfo);
                    const float m = (float) std::sin (6.283185307 * lfo);
                    for (int c = 0; c < 2; ++c) y[c] = 0.35f * x[c] + 1.1f * x[c] * m;
                    break;
                }
                case fxSubOctave:
                {
                    const float m = 0.5f * (x[0] + x[1]);
                    const float o = f[0][0].process (shift[0].process (m, 0.5f));
                    for (int c = 0; c < 2; ++c) y[c] = x[c] + 0.9f * a * o;
                    wet = 1.0f;
                    break;
                }
                default: break;
            }
            L[i] = dryL + wet * (y[0] - dryL);
            if (R) R[i] = dryR + wet * (y[1] - dryR);
        }
    }

private:
    void setup() noexcept
    {
        for (int c = 0; c < 2; ++c)
        {
            auto& b = f[c];
            for (auto& q : b) q.setIdentity();
            if (type == fxPhone)     { b[0].setHighPass (sr, 420.0, 0.8); b[1].setHighPass (sr, 420.0, 0.8); b[2].setLowPass (sr, 3200.0, 0.8); b[3].setLowPass (sr, 3200.0, 0.8); }
            if (type == fxOldRadio)  { b[0].setHighPass (sr, 220.0, 0.7); b[1].setPeak (sr, 1700.0, 1.0, 7.0); b[2].setLowPass (sr, 4800.0, 0.8); b[3].setLowPass (sr, 5200.0, 0.7); }
            if (type == fxMegaphone) { b[0].setHighPass (sr, 700.0, 1.1); b[1].setPeak (sr, 2300.0, 1.4, 9.0); b[2].setLowPass (sr, 3800.0, 1.1); b[3].setHighPass (sr, 500.0, 0.7); }
            if (type == fxLoFi)      b[0].setLowPass (sr, 9000.0, 0.7);
            if (type == fxDrive)     b[0].setLowPass (sr, 8500.0, 0.7);
            if (type == fxSubOctave) b[0].setLowPass (sr, 2500.0, 0.7);
        }
    }
    double sr = 48000.0, lfo = 0.0, holdPh = 0.0, lastSweep = -1.0;
    int type = -1, w = 0;
    std::array<std::vector<float>, 2> dl;
    std::array<tvc::PitchShifter, 2> shift;
    std::array<std::array<tvc::Biquad, 4>, 2> f;
    float ap[2][6] {}, fb[2] {}, hold[2] {};
};

//==============================================================================
class Chain
{
public:
    Meters meters;

    // los motores se crean una sola vez: la ventana puede leer sus medidores en cualquier momento
    Chain() : studio (std::make_unique<TuneEngine>()), live (std::make_unique<TuneEngine>()) {}

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        studio->prepare (sr, false);
        live->prepare (sr, true);
        for (auto& o : os) o.prepare();
        pre.prepare (sr * 2.0);
        gate.prepare (sr);
        dyn.prepare (sr, maxChunk);
        ds.prepare (sr);
        tape.prepare (sr);
        tape.setData (v3x::kSat[0]);
        for (auto& u : fx) u.prepare (sr);
        delay.prepare (sr);
        space.prepare (sr);
        const int maxLat = studio->getLatency() + Over2::latency + dyn.latency() + 8;
        int size = 1;
        while (size < maxLat + maxChunk + 8) size <<= 1;
        for (auto& d : dryRing) d.assign ((size_t) size, 0.0f);
        ringMask = size - 1;
        reset();
    }

    void reset()
    {
        studio->reset(); live->reset();
        for (auto& o : os) o.reset();
        pre.reset(); gate.prepare (sr); dyn.reset(); ds.prepare (sr); tape.reset();
        for (auto& u : fx) u.reset();
        delay.reset(); space.reset();
        for (auto& c : eqf) for (auto& q : c) q.reset();
        for (auto& c : tone) for (auto& q : c) q.reset();
        for (auto& c : airf) for (auto& q : c) q.reset();
        for (auto& d : dryRing) std::fill (d.begin(), d.end(), 0.0f);
        dryPos = 0; inG = outG = -1.0f; procMix = -1.0f; wetMix = -1.0f; compGain = tapeGain = -1.0f; duckEnv = 0.0f; duckNow = 1.0f;
        eqKey = airKey = toneKey = -1.0e30; spaceWasOn = delayWasOn = false;
    }

    int latency (bool direct) const noexcept
    {
        return (direct ? live->getLatency() : studio->getLatency()) + Over2::latency + dyn.latency();
    }
    const TuneMeters& tuneMeters (bool direct) const noexcept { return direct ? live->meters : studio->meters; }

    // Procesa en el sitio; n puede ser cualquiera. R puede ser nullptr (mono).
    void process (float* L, float* R, int n, const Params& p) noexcept
    {
        for (int off = 0; off < n; off += maxChunk)
            chunk (L + off, R != nullptr ? R + off : nullptr, std::min (maxChunk, n - off), p);
    }

    // respuesta del EQ (dB) para dibujar la curva
    static double eqResponseDb (const Params& p, double freq, double sampleRate) noexcept
    {
        std::array<tvc::Biquad, numEqPoints + 2> b;
        makeEq (b, p, sampleRate);
        const double w = 2.0 * 3.14159265358979 * freq / sampleRate;
        const double cr = std::cos (w), ci = -std::sin (w), c2r = std::cos (2.0 * w), c2i = -std::sin (2.0 * w);
        double db = 0.0;
        for (const auto& q : b)
        {
            const double nr = q.b0 + q.b1 * cr + q.b2 * c2r, ni = q.b1 * ci + q.b2 * c2i;
            const double dr = 1.0 + q.a1 * cr + q.a2 * c2r, di = q.a1 * ci + q.a2 * c2i;
            db += 10.0 * std::log10 ((nr * nr + ni * ni) / (dr * dr + di * di) + 1.0e-20);
        }
        return db;
    }

private:
    static void makeEq (std::array<tvc::Biquad, numEqPoints + 2>& b, const Params& p, double s) noexcept
    {
        const double top = s * 0.45;
        if (p.hp > 21.0f) b[0].setHighPass (s, p.hp, 0.707); else b[0].setIdentity();
        if (std::abs (p.eq[0].g) > 0.01f) b[1].setLowShelf (s, p.eq[0].f, p.eq[0].g); else b[1].setIdentity();
        for (int i = 1; i <= 3; ++i)
        {
            if (std::abs (p.eq[(size_t) i].g) > 0.01f) b[(size_t) i + 1].setPeak (s, std::min ((double) p.eq[(size_t) i].f, top), p.eq[(size_t) i].q, p.eq[(size_t) i].g);
            else b[(size_t) i + 1].setIdentity();
        }
        if (std::abs (p.eq[4].g) > 0.01f) b[5].setHighShelf (s, std::min ((double) p.eq[4].f, top), p.eq[4].g); else b[5].setIdentity();
        if (p.lp < 19900.0f) b[6].setLowPass (s, std::min ((double) p.lp, top), 0.707); else b[6].setIdentity();
    }

    // compensacion del compresor, medida con una voz a -18 dBFS: que subir COMPRESION no suba el volumen
    static float compTrimDb (int character, float amt) noexcept
    {
        static const float t[numComps][9] { { 0.4f, 3.4f, 6.2f, 3.6f, 4.2f, 4.5f, 5.5f, 7.1f, 8.6f },
                                            { -0.2f, 2.8f, 4.5f, 2.2f, 3.3f, 4.2f, 5.8f, 7.5f, 8.9f },
                                            { 0.4f, 3.5f, 4.1f, 2.2f, 2.6f, 2.6f, 3.7f, 5.2f, 6.6f },
                                            { -0.1f, 1.8f, 3.7f, 4.7f, 5.3f, 5.4f, 5.9f, 6.8f, 7.5f } };
        const float x = std::clamp (amt, 0.0f, 1.0f) * 8.0f;
        const int i = std::min ((int) x, 7);
        const float* row = t[std::clamp (character, 0, numComps - 1)];
        return 0.5f - (row[i] + (x - (float) i) * (row[i + 1] - row[i]));
    }
    // ganancia con cambio suave
    static void glide (float* L, float* R, int n, float& now, float targetDb) noexcept
    {
        const float to = v3x::db2g (targetDb);
        if (now < 0.0f) now = to;
        for (int i = 0; i < n; ++i) { now += (to - now) * 0.002f; L[i] *= now; if (R) R[i] *= now; }
    }

    static float peakOf (const float* L, const float* R, int n) noexcept
    {
        float pk = 0.0f;
        for (int i = 0; i < n; ++i) pk = std::max (pk, std::max (std::abs (L[i]), R ? std::abs (R[i]) : 0.0f));
        return pk;
    }

    void chunk (float* L, float* R, int n, const Params& p) noexcept
    {
        const int lat = latency (p.direct);

        // original guardado para la mezcla y el apagado (alineado con la latencia)
        for (int i = 0; i < n; ++i)
        {
            dryRing[0][(size_t) ((dryPos + i) & ringMask)] = L[i];
            dryRing[1][(size_t) ((dryPos + i) & ringMask)] = R ? R[i] : L[i];
        }

        // entrada
        const float ig = v3x::db2g (p.inGain);
        if (inG < 0.0f) inG = ig;
        for (int i = 0; i < n; ++i) { inG += (ig - inG) * 0.002f; L[i] *= inG; if (R) R[i] *= inG; }
        meters.inPk.store (peakOf (L, R, n));

        // 1-2 afinacion y coros
        {
            TuneSettings t = p.tune;
            // al cambiar entre estudio y directo, el motor que entra empieza limpio (sin audio viejo)
            if (p.direct != wasDirect) { (p.direct ? *live : *studio).reset(); wasDirect = p.direct; }
            t.power = p.tuneOn;
            if (! p.tuneOn) { t.amount = 0.0; t.vibrato = 0.0; t.formant = 0.0; }
            (p.direct ? *live : *studio).process (L, R, n, t);
        }

        meters.gate.store (gate.process (L, R, n, p.gate));

        // 3 previo
        {
            const bool on = p.preOn;
            const int ct = colourType (p.colour);
            // volumen compensado: mas empuje da mas color, no mas volumen
            if (on) pre.set (ct, p.drive * 24.0f, 0.5f, -(10.0f * p.drive - 6.5f * p.drive * p.drive));
            for (int c = 0; c < (R ? 2 : 1); ++c)
            {
                float* x = c == 0 ? L : R;
                for (int i = 0; i < n; ++i)
                {
                    float a, b;
                    os[(size_t) c].upsample (x[i], a, b);
                    if (on) { a = pre.process (a, c); b = pre.process (b, c); }
                    x[i] = os[(size_t) c].downsample (a, b);
                }
            }
            const double key = on ? p.body * 1000.0 + p.bright : 0.0;
            if (key != toneKey)
            {
                toneKey = key;
                for (auto& ch : tone)
                {
                    if (on && std::abs (p.body) > 0.01f) ch[0].setLowShelf (sr, 210.0, p.body); else ch[0].setIdentity();
                    if (on && std::abs (p.bright) > 0.01f) ch[1].setHighShelf (sr, 7000.0, p.bright); else ch[1].setIdentity();
                }
            }
            for (int c = 0; c < (R ? 2 : 1); ++c)
            {
                float* x = c == 0 ? L : R;
                for (int i = 0; i < n; ++i) x[i] = tone[(size_t) c][1].process (tone[(size_t) c][0].process (x[i]));
            }
        }

        // 4 tono
        {
            double key = p.hp + 3.0 * p.lp + (p.eqOn ? 1.0e9 : 0.0);
            double m = 7.0;
            for (const auto& b : p.eq) { key += m * b.f + m * 1.37 * 1000.0 * b.g + m * 1.91 * 100.0 * b.q; m += 11.0; }
            if (key != eqKey)
            {
                eqKey = key;
                std::array<tvc::Biquad, numEqPoints + 2> nb;
                if (p.eqOn) makeEq (nb, p, sr);
                for (auto& ch : eqf)
                    for (size_t k = 0; k < nb.size(); ++k) { ch[k].b0 = nb[k].b0; ch[k].b1 = nb[k].b1; ch[k].b2 = nb[k].b2; ch[k].a1 = nb[k].a1; ch[k].a2 = nb[k].a2; }
            }
            if (p.eqOn)
                for (int c = 0; c < (R ? 2 : 1); ++c)
                {
                    float* x = c == 0 ? L : R;
                    for (int i = 0; i < n; ++i)
                        for (auto& q : eqf[(size_t) c]) x[i] = q.process (x[i]);
                }
        }

        // 5 control (el retraso del compresor es fijo, encendido o apagado)
        {
            dyn.delayStage (L, R, n);
            float gr = 0.0f, dsGr = 0.0f;
            if (p.compOn) gr = dyn.process (L, R, n, compMode (p.comp), p.compAmt * compRange, p.compColour);
            else dyn.reset();
            glide (L, R, n, compGain, p.compOn ? compTrimDb (p.comp, p.compAmt) : 0.0f);
            dsGr = ds.process (L, R, n, p.deess, v3x::focusToDetector (p.deessFreq));
            meters.gr.store (gr);
            meters.deess.store (dsGr);
            if (p.tape > 0.001f)
            {
                for (int i = 0; i < n; ++i) { tmpL[(size_t) i] = L[i]; tmpR[(size_t) i] = R ? R[i] : L[i]; }
                tape.process (L, R, n, std::clamp ((p.tape - 0.5f) * 2.0f, 0.0f, 1.0f));
                if (p.tape < 0.5f)
                {
                    const float k = p.tape * 2.0f;
                    for (int i = 0; i < n; ++i)
                    {
                        L[i] = tmpL[(size_t) i] + k * (L[i] - tmpL[(size_t) i]);
                        if (R) R[i] = tmpR[(size_t) i] + k * (R[i] - tmpR[(size_t) i]);
                    }
                }
            }
            glide (L, R, n, tapeGain, -4.5f * p.tape);
        }

        // 6 aire: brillo (estante) y seda (armonicos nuevos solo en lo alto)
        if (p.airOn && (p.silk > 0.001f || p.shine > 0.01f))
        {
            const double key = p.airFreq + 100000.0 * p.shine;
            if (key != airKey)
            {
                airKey = key;
                for (auto& ch : airf)
                {
                    ch[0].setHighShelf (sr, std::min ((double) p.airFreq, sr * 0.45), p.shine);
                    ch[1].setHighPass (sr, 4200.0, 0.707);
                    ch[2].setHighPass (sr, std::min (8000.0, sr * 0.4), 0.707);
                }
            }
            for (int c = 0; c < (R ? 2 : 1); ++c)
            {
                float* x = c == 0 ? L : R;
                auto& ch = airf[(size_t) c];
                for (int i = 0; i < n; ++i)
                {
                    const float h = ch[1].process (x[i]);
                    const float e = ch[2].process (std::tanh (h * 5.0f + 0.4f) - 0.3799f);
                    x[i] = ch[0].process (x[i] + p.silk * 0.32f * e);
                }
            }
        }

        // 8 efectos (antes del espacio: el eco y la reverb los acompanan)
        if (p.fxOn && p.fxMix > 0.001f)
        {
            for (int i = 0; i < n; ++i) { tmpL[(size_t) i] = L[i]; tmpR[(size_t) i] = R ? R[i] : L[i]; }
            for (int k = 0; k < numFxSlots; ++k) fx[(size_t) k].process (L, R, n, p.fx[(size_t) k].type, p.fx[(size_t) k].amt, p.bpm);
            if (p.fxMix < 0.999f)
                for (int i = 0; i < n; ++i)
                {
                    L[i] = tmpL[(size_t) i] + p.fxMix * (L[i] - tmpL[(size_t) i]);
                    if (R) R[i] = tmpR[(size_t) i] + p.fxMix * (R[i] - tmpR[(size_t) i]);
                }
        }
        else for (auto& u : fx) u.process (nullptr, nullptr, 0, fxNone, 0.0f, p.bpm);

        // 7 espacio
        {
            const bool doDly = p.spaceOn && p.dlyAmt > 0.001f;
            const bool doRev = p.spaceOn && p.revAmt > 0.001f;
            if (doDly)
            {
                if (! delayWasOn) delay.reset();
                const double ms = 60000.0 / std::max (40.0, p.bpm) * divBeats (p.dlyDiv);
                delay.set ((float) std::min (ms, 2200.0), p.dlyFb * 0.9f, 1.0f, 6500.0f, p.dlyPing && R != nullptr,
                           250.0f, 0.12f, 0.08f, p.duck, p.width, 0);
                for (int i = 0; i < n; ++i)
                {
                    float l = L[i], r = R ? R[i] : L[i];
                    delay.process (l, r);
                    echoL[(size_t) i] = (l - L[i]) * p.dlyAmt * 0.9f;
                    echoR[(size_t) i] = (r - (R ? R[i] : L[i])) * p.dlyAmt * 0.9f;
                }
            }
            delayWasOn = doDly;
            if (doRev)
            {
                if (! spaceWasOn) space.reset();
                space.configure (roomMode (p.room), (float) (0.3 * std::pow (6.7, std::clamp (p.revLen, 0.0f, 1.0f))), p.revTone);
                const float g = std::pow (p.revAmt, 1.5f) * 1.7f * v3x::kRev[roomMode (p.room)].gain;
                for (int i = 0; i < n; ++i)
                {
                    const float xl = L[i], xr = R ? R[i] : L[i];
                    const float a = std::max (std::abs (xl), std::abs (xr));
                    duckEnv = a > duckEnv ? a : duckEnv * 0.9995f;
                    float wl = 0.0f, wr = 0.0f;
                    space.process (0.5f * (xl + xr), wl, wr);
                    space.post (wl, wr);
                    const float over = std::clamp ((v3x::g2db (duckEnv) + 40.0f) / 30.0f, 0.0f, 1.0f);
                    duckNow += ((1.0f - p.duck * 0.75f * over) - duckNow) * 0.0008f;
                    const float m = 0.5f * (wl + wr), sd = 0.5f * (wl - wr) * p.width;
                    revL[(size_t) i] = g * duckNow * (m + sd);
                    revR[(size_t) i] = g * duckNow * (m - sd);
                }
            }
            spaceWasOn = doRev;
            if (doDly || doRev)
                for (int i = 0; i < n; ++i)
                {
                    const float wl = (doDly ? echoL[(size_t) i] : 0.0f) + (doRev ? revL[(size_t) i] : 0.0f);
                    const float wr = (doDly ? echoR[(size_t) i] : 0.0f) + (doRev ? revR[(size_t) i] : 0.0f);
                    if (R) { L[i] += wl; R[i] += wr; }
                    else L[i] += 0.5f * (wl + wr);
                }
        }

        // salida: volumen, proteccion, mezcla con el original y apagado
        const float og = v3x::db2g (p.outGain);
        if (outG < 0.0f) { outG = og; procMix = p.bypass ? 0.0f : 1.0f; wetMix = p.mix; }
        float pk = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            outG += (og - outG) * 0.002f;
            procMix += ((p.bypass ? 0.0f : 1.0f) - procMix) * 0.003f;
            wetMix += (p.mix - wetMix) * 0.002f;
            const size_t rd = (size_t) ((dryPos + i - lat) & ringMask);
            const float dl = dryRing[0][rd], dr = dryRing[1][rd];
            float l = L[i] * outG, r = (R ? R[i] : L[i]) * outG;
            if (p.safety) { l = soft (l); r = soft (r); }
            l = dl + wetMix * (l - dl); r = dr + wetMix * (r - dr);
            l = dl + procMix * (l - dl); r = dr + procMix * (r - dr);
            if (! std::isfinite (l)) l = 0.0f;
            if (! std::isfinite (r)) r = 0.0f;
            L[i] = R ? l : 0.5f * (l + r);
            if (R) R[i] = r;
            pk = std::max (pk, std::max (std::abs (l), std::abs (r)));
        }
        meters.outPk.store (pk);
        dryPos = (dryPos + n) & ringMask;

        // luces de actividad
        meters.act[0].store (p.tuneOn ? 1.0f : 0.0f);
        meters.act[1].store (p.tune.harmonyOn ? 1.0f : 0.0f);
    }

    // proteccion de salida: transparente hasta -2 dBFS, nunca pasa de -0.2 dBFS
    static float soft (float x) noexcept
    {
        constexpr float knee = 0.794f, ceil = 0.977f;
        const float a = std::abs (x);
        if (a <= knee) return x;
        return std::copysign (knee + (ceil - knee) * std::tanh ((a - knee) / (ceil - knee)), x);
    }

    double sr = 48000.0;
    std::unique_ptr<TuneEngine> studio, live;
    std::array<Over2, 2> os;
    tvc::PreampStage pre;
    std::array<std::array<tvc::Biquad, 2>, 2> tone;
    std::array<std::array<tvc::Biquad, numEqPoints + 2>, 2> eqf;
    v3x::Gate gate;
    v3x::Dynamics dyn;
    v3x::DeEsser ds;
    v3x::SatEngine tape;
    std::array<std::array<tvc::Biquad, 3>, 2> airf;
    std::array<FxUnit, numFxSlots> fx;
    tvc::StereoDelay delay;
    v3x::Reverb space;
    std::array<std::vector<float>, 2> dryRing;
    std::array<float, maxChunk> tmpL {}, tmpR {}, echoL {}, echoR {}, revL {}, revR {};
    int dryPos = 0, ringMask = 0;
    float inG = -1.0f, outG = -1.0f, procMix = -1.0f, wetMix = -1.0f, duckEnv = 0.0f, duckNow = 1.0f;
    float compGain = -1.0f, tapeGain = -1.0f;
    double eqKey = -1.0e30, airKey = -1.0e30, toneKey = -1.0e30;
    bool spaceWasOn = false, delayWasOn = false, wasDirect = false;
};
} // namespace qz
