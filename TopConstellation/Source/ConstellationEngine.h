#pragma once
#include <complex>

// TOP CONSTELLATION: motor de reparto de frecuencias entre pistas (AnalogHM / Dj Pava Hm Music).
//
// Idea propia: la misma copia del plugin va en cada pista (voz, bajo, bombo, guitarra, piano...). Cada copia
// mide su espectro en 40 bandas (escala del oido) y lo publica en el enlace compartido (ConstellationLink.h).
// Luego cada copia se pregunta, banda por banda: "¿estoy tapando a alguna pista MAS IMPORTANTE que yo?".
//  - Mas importante = mayor Prioridad. Con la misma prioridad, cede la que suena mas fuerte en esa banda (a medias).
//  - Solo cuenta si la otra pista tiene algo en esa banda Y esa banda es parte de su "zona" (cada Rol tiene la
//    suya: la voz vive en 1-4 kHz, el bombo en 50-100 Hz y su golpe en 3 kHz, etc.).
//  - Se quita solo lo necesario para que la otra quede por encima la cantidad elegida (Claridad), con
//    enmascaramiento entre bandas vecinas, y solo mientras chocan (Ataque / Liberacion).
//  - Las decisiones se toman con el nivel de ENTRADA de cada pista, asi nunca se forma un ciclo entre copias.
//
// RELLENO ARMONICO: lo que se quita no se tira. Se separa en tres zonas (graves, medios, brillo) y de cada una
// se crean armonicos 2o y 3o exactos (polinomios de Chebyshev sobre la señal normalizada por su envolvente).
// El oido reconstruye la nota con sus armonicos (efecto de la fundamental ausente), asi la pista no queda hueca
// aunque haya dejado espacio. Color elige entre armonicos pares (calidos) e impares (brillantes).
//
// STFT de 2048 puntos (44.1/48 kHz), 75 % de solapamiento, ventanas raiz-Hann: sin choques la salida es la
// entrada exacta, retrasada 'latency()' muestras (se informa al DAW para que todo quede alineado).
#include <juce_dsp/juce_dsp.h>
#include "ConstellationLink.h"
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace cst
{
constexpr float bandLoHz = 40.0f, bandHiHz = 18000.0f;
constexpr int numRoles = 12;
constexpr int numRegions = 3;     // zonas del relleno armonico: graves, medios, brillo

inline float erbNumber (float f) { return 21.4f * std::log10 (1.0f + 0.00437f * f); }
inline float erbToHz (float e)    { return (std::pow (10.0f, e / 21.4f) - 1.0f) / 0.00437f; }
inline float toDb (double p)      { return (float) (10.0 * std::log10 (std::max (p, 1.0e-14))); }
inline float smoothstep (float a, float b, float x)
{
    const float t = juce::jlimit (0.0f, 1.0f, (x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}
inline float sigm (float x) { return 0.5f * (1.0f + std::tanh (x)); }

//==============================================================================
// ROLES: que instrumento es cada pista, que prioridad trae por defecto y donde esta su "zona" (lo que la define)
struct Bump { float hz, octaves, weight; };
struct Role { const char* name; int priority; std::array<Bump, 3> bumps; };

inline const std::array<Role, numRoles>& roles()
{
    static const std::array<Role, numRoles> r { {
        { "Voz principal",          10, { { { 2200.0f, 1.3f, 1.0f }, { 280.0f, 1.0f, 0.55f }, { 6000.0f, 0.8f, 0.5f } } } },
        { "Coros / ad-libs",         6, { { { 2000.0f, 1.3f, 1.0f }, { 350.0f, 1.0f, 0.4f },  { 0.0f, 0.0f, 0.0f } } } },
        { "Bajo / 808",              8, { { { 80.0f, 1.2f, 1.0f },   { 900.0f, 0.8f, 0.45f }, { 0.0f, 0.0f, 0.0f } } } },
        { "Bombo",                   9, { { { 62.0f, 0.8f, 1.0f },   { 3200.0f, 0.9f, 0.6f }, { 0.0f, 0.0f, 0.0f } } } },
        { "Bater\xc3\xad" "a / caja", 7, { { { 220.0f, 0.8f, 0.7f },  { 5500.0f, 1.3f, 1.0f }, { 0.0f, 0.0f, 0.0f } } } },
        { "Percusi\xc3\xb3n / g\xc3\xbc" "ira", 6, { { { 7000.0f, 1.0f, 1.0f }, { 350.0f, 1.1f, 0.6f }, { 0.0f, 0.0f, 0.0f } } } },
        { "Guitarra",                5, { { { 1300.0f, 1.4f, 1.0f },  { 250.0f, 0.8f, 0.45f }, { 0.0f, 0.0f, 0.0f } } } },
        { "Piano / teclas",          5, { { { 700.0f, 1.6f, 1.0f },   { 3000.0f, 1.0f, 0.4f }, { 0.0f, 0.0f, 0.0f } } } },
        { "Sintetizador / lead",     6, { { { 1500.0f, 1.8f, 1.0f },  { 0.0f, 0.0f, 0.0f },    { 0.0f, 0.0f, 0.0f } } } },
        { "Metales / vientos",       5, { { { 1100.0f, 1.2f, 1.0f },  { 3500.0f, 0.9f, 0.5f }, { 0.0f, 0.0f, 0.0f } } } },
        { "Pad / ambiente",          2, { { { 600.0f, 2.4f, 0.8f },   { 0.0f, 0.0f, 0.0f },    { 0.0f, 0.0f, 0.0f } } } },
        { "Otro",                    5, { { { 1000.0f, 6.0f, 0.9f },  { 0.0f, 0.0f, 0.0f },    { 0.0f, 0.0f, 0.0f } } } },
    } };
    return r;
}
inline juce::StringArray roleNames()
{
    juce::StringArray s;
    for (auto& r : roles()) s.add (juce::String::fromUTF8 (r.name));
    return s;
}
inline int defaultPriority (int role) { return roles()[(size_t) juce::jlimit (0, numRoles - 1, role)].priority; }
// Peso 0.15..1 de lo importante que es esa frecuencia para reconocer al instrumento
inline float zoneWeight (int role, float hz)
{
    const auto& r = roles()[(size_t) juce::jlimit (0, numRoles - 1, role)];
    float w = 0.15f;
    for (auto& b : r.bumps)
        if (b.weight > 0.0f)
        {
            const float o = std::log2 (std::max (1.0f, hz) / b.hz) / b.octaves;
            w = std::max (w, b.weight * std::exp (-0.5f * o * o));
        }
    return w;
}
inline juce::StringArray groupNames()
{
    juce::StringArray s;
    for (const char* g : { "Andr\xc3\xb3meda", "Orion", "Pegaso", "Lyra", "Draco", "Casiopea", "Centauro", "Aquila" })
        s.add (juce::String::fromUTF8 (g));
    return s;
}

struct Params
{
    int role = 11, priority = 5, group = 0;
    float give = 0.9f;          // 0..1  cuanto cede esta pista (Ceder)
    float target = 4.0f;        // dB    cuanto por encima queremos a la pista mas importante (Claridad)
    float depth = 8.0f;         // dB    corte maximo
    float attackMs = 10.0f, releaseMs = 180.0f;
    float harm = 0.4f;          // 0..1  relleno armonico
    float colour = 0.35f;       // 0 = pares (calido) .. 1 = impares (brillante)
    int listen = 0;             // 0 normal, 1 lo que se quita, 2 solo armonicos
    bool power = true;
};

//==============================================================================
// Generador de armonicos exactos: normaliza por la envolvente de pico (u en -1..1) y aplica T2 y T3 de Chebyshev.
// Para un seno de amplitud A da -A cos 2wt (2o armonico) y A cos 3wt (3o), sin la fundamental.
struct HarmGen
{
    float env = 0.0f, rel = 0.999f, hpA = 0.99f, x1 = 0.0f, y1 = 0.0f, lp = 0.0f, lpA = 0.5f;
    void prepare (double sr, float releaseMs, float hpHz, float lpHz)
    {
        rel = std::exp (-1.0f / (float) (sr * releaseMs * 0.001));
        hpA = std::exp (-juce::MathConstants<float>::twoPi * hpHz / (float) sr);
        lpA = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * lpHz / (float) sr);
        env = x1 = y1 = lp = 0.0f;
    }
    float process (float x, float even, float odd)
    {
        const float a = std::abs (x);
        env = a > env ? a : env * rel;
        float h = 0.0f;
        if (env > 1.0e-6f)
        {
            const float u = juce::jlimit (-1.0f, 1.0f, x / env), u2 = u * u;
            h = env * (even * (2.0f * u2 - 1.0f) + odd * u * (4.0f * u2 - 3.0f));
        }
        // quita la parte lenta (la envolvente) y suaviza lo mas agudo
        const float y = hpA * (y1 + h - x1);
        x1 = h; y1 = y;
        lp += (y - lp) * lpA;
        return lp;
    }
};

//==============================================================================
class Engine
{
public:
    // --- lecturas en vivo para la interfaz ---
    std::array<std::atomic<float>, numBands> liveBand, liveCut;
    std::array<std::atomic<float>, numRegions> liveHarm;          // dB de armonicos por zona
    std::atomic<float> liveCutAvg { 0.0f }, liveHarmDb { -100.0f };
    std::array<float, numBands> centre {};

    Engine()
    {
        for (int b = 0; b < numBands; ++b) { liveBand[(size_t) b] = -100.0f; liveCut[(size_t) b] = 0.0f; }
        for (auto& h : liveHarm) h = -100.0f;
    }

    static int fftOrderFor (double sr) { return sr <= 50000.0 ? 11 : sr <= 100000.0 ? 12 : 13; }

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        order = fftOrderFor (sr);
        N = 1 << order; hop = N / 4;
        fft = std::make_unique<juce::dsp::FFT> (order);
        win.assign ((size_t) N, 0.0f);
        for (int i = 0; i < N; ++i)
            win[(size_t) i] = std::sqrt (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) N));
        olaScale = 0.5f;          // 4 ventanas Hann solapadas suman 2
        w2.assign ((size_t) N, 0.0f);
        for (int i = 0; i < N; ++i) w2[(size_t) i] = win[(size_t) i] * olaScale;     // ventana de sintesis ya escalada
        inL.assign ((size_t) N, 0.0f); inR.assign ((size_t) N, 0.0f);
        outL.assign ((size_t) N, 0.0f); outR.assign ((size_t) N, 0.0f);
        fL.assign ((size_t) N + 2, 0.0f); fR.assign ((size_t) N + 2, 0.0f);
        for (auto& x : fX) x.assign ((size_t) N + 2, 0.0f);
        tL.assign ((size_t) N, 0.0f); tR.assign ((size_t) N, 0.0f);
        cIn.assign ((size_t) N, {}); cOut.assign ((size_t) N, {});
        for (auto& r : outRem) r.assign ((size_t) N, 0.0f);
        wp = 0; rp = 0; cnt = 0;
        buildBands();
        gain.assign ((size_t) (N / 2 + 1), 1.0f);
        myPow.fill (0.0); cut.fill (0.0f);
        for (auto& y : yieldSm) y = 0.0f;
        harmGen[0].prepare (sr, 80.0f, 55.0f, 1600.0f);
        harmGen[1].prepare (sr, 25.0f, 260.0f, 9000.0f);
        harmGen[2].prepare (sr, 8.0f, 1800.0f, (float) std::min (20000.0, sr * 0.42));
        for (auto& h : harmAcc) h = 0.0;
        harmCount = 0;
        frameCounter = 0;
    }

    int latency() const { return N; }
    int fftSize() const { return N; }
    double sampleRate() const { return sr; }

    // Para las pruebas: corte actual (dB) por banda
    float cutDb (int b) const { return cut[(size_t) b]; }

    // L/R: la pista (R puede ser nullptr = mono). me: puesto en el enlace (-1 = sola).
    void process (float* L, float* R, int n, const Params& p, int me)
    {
        const float even0 = 1.0f - 0.7f * p.colour, odd0 = 0.3f + 0.7f * p.colour;
        const float nrm = 1.0f / std::sqrt (even0 * even0 + odd0 * odd0);
        const float even = even0 * nrm, odd = odd0 * nrm;
        const float hGain = p.power ? p.harm : 0.0f;          // 100 % = tanto armonico como lo que se quito
        for (int i = 0; i < n; ++i)
        {
            const float l = L[i], r = R != nullptr ? R[i] : l;
            inL[(size_t) wp] = l; inR[(size_t) wp] = r;
            wp = (wp + 1) % N;

            float ol = outL[(size_t) rp], orr = outR[(size_t) rp];
            outL[(size_t) rp] = 0.0f; outR[(size_t) rp] = 0.0f;
            float h = 0.0f;
            if (hGain > 0.0f || p.listen == 2)
            {
                for (int z = 0; z < numRegions; ++z)
                {
                    const float x = outRem[(size_t) z][(size_t) rp];
                    outRem[(size_t) z][(size_t) rp] = 0.0f;
                    const float hz = harmGen[(size_t) z].process (x, even, odd) * hGain;
                    harmAcc[(size_t) z] += (double) hz * hz;
                    h += hz;
                }
            }
            else
                for (auto& o : outRem) o[(size_t) rp] = 0.0f;
            ++harmCount;
            rp = (rp + 1) % N;
            if (p.listen == 2) { ol = h; orr = h; }
            else if (p.listen == 0) { ol += h; orr += h; }
            L[i] = ol;
            if (R != nullptr) R[i] = orr;

            if (++cnt >= hop) { cnt = 0; processFrame (p, me); }
        }
    }

private:
    double sr = 48000.0;
    int order = 11, N = 2048, hop = 512, wp = 0, rp = 0, cnt = 0;
    float olaScale = 0.5f;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> win, w2, inL, inR, outL, outR, tL, tR, fL, fR, gain;
    std::array<std::vector<float>, numRegions> fX;
    std::vector<std::complex<float>> cIn, cOut;
    std::array<std::vector<float>, numRegions> outRem;
    std::array<std::vector<float>, numRegions> regionW;           // peso de cada bin en cada zona armonica
    std::array<int, numBands> b0 {}, b1 {};
    std::vector<int> binLo; std::vector<float> binFrac;
    std::array<double, numBands> myPow {};
    std::array<float, numBands> cut {};
    std::array<std::array<float, numBands>, numBands> spread {};
    std::array<std::array<float, numBands>, numRoles> zone {};
    std::array<float, maxStars> yieldSm {};
    std::array<HarmGen, numRegions> harmGen;
    std::array<double, numRegions> harmAcc {};
    int harmCount = 0;
    juce::uint32 frameCounter = 0;

    void buildBands()
    {
        const float hi = std::min (bandHiHz, (float) sr * 0.45f);
        const float e0 = erbNumber (bandLoHz), e1 = erbNumber (hi);
        const float binHz = (float) sr / (float) N;
        for (int b = 0; b < numBands; ++b)
        {
            const float lo = erbToHz (e0 + (e1 - e0) * (float) b / numBands), up = erbToHz (e0 + (e1 - e0) * (float) (b + 1) / numBands);
            centre[(size_t) b] = erbToHz (e0 + (e1 - e0) * ((float) b + 0.5f) / numBands);
            int k0 = (int) std::ceil (lo / binHz), k1 = (int) std::floor (up / binHz);
            if (b == 0) k0 = 1;
            if (k1 < k0) { k0 = k1 = juce::jlimit (1, N / 2 - 1, juce::roundToInt (centre[(size_t) b] / binHz)); }
            b0[(size_t) b] = juce::jlimit (1, N / 2 - 1, k0); b1[(size_t) b] = juce::jlimit (1, N / 2 - 1, k1);
        }
        const float stepErb = (e1 - e0) / numBands;
        for (int b = 0; b < numBands; ++b)
            for (int j = 0; j < numBands; ++j)
            {
                const float d = (float) (b - j) * stepErb;                // un sonido tapa mas hacia los agudos
                const float att = d >= 0.0f ? 10.0f * d : 24.0f * -d;
                spread[(size_t) b][(size_t) j] = std::pow (10.0f, -att / 10.0f);
            }
        for (int r = 0; r < numRoles; ++r)
            for (int b = 0; b < numBands; ++b) zone[(size_t) r][(size_t) b] = zoneWeight (r, centre[(size_t) b]);
        binLo.assign ((size_t) (N / 2 + 1), 0); binFrac.assign ((size_t) (N / 2 + 1), 0.0f);
        for (auto& w : regionW) w.assign ((size_t) (N / 2 + 1), 0.0f);
        for (int k = 0; k <= N / 2; ++k)
        {
            const float f = std::max (1.0f, (float) k * binHz);
            const float a = smoothstep (220.0f, 380.0f, f), b = smoothstep (2000.0f, 3000.0f, f), c = smoothstep (6000.0f, 8000.0f, f);
            regionW[0][(size_t) k] = 1.0f - a;              // graves
            regionW[1][(size_t) k] = a * (1.0f - b);        // medios
            regionW[2][(size_t) k] = b * (1.0f - c);        // brillo (por encima de 8 kHz no se crean armonicos)
            if (f <= centre[0]) { binLo[(size_t) k] = 0; binFrac[(size_t) k] = 0.0f; continue; }
            if (f >= centre[numBands - 1]) { binLo[(size_t) k] = numBands - 2; binFrac[(size_t) k] = 1.0f; continue; }
            int q = 0; while (q < numBands - 2 && centre[(size_t) q + 1] < f) ++q;
            binLo[(size_t) k] = q;
            binFrac[(size_t) k] = std::log (f / centre[(size_t) q]) / std::log (centre[(size_t) q + 1] / centre[(size_t) q]);
        }
    }

    static float coef (float ms, float dt) { return 1.0f - std::exp (-dt / std::max (0.0001f, ms * 0.001f)); }

    void processFrame (const Params& p, int me)
    {
        // 1) ventana + una sola FFT compleja para L y R juntos (L = parte real, R = imaginaria)
        for (int i = 0; i < N; ++i)
        {
            const int k = (wp + i) % N;
            const float w = win[(size_t) i];
            tL[(size_t) i] = inL[(size_t) k] * w; tR[(size_t) i] = inR[(size_t) k] * w;
            cIn[(size_t) i] = { tL[(size_t) i], tR[(size_t) i] };
        }
        fft->perform (cIn.data(), cOut.data(), false);
        for (int k = 0; k <= N / 2; ++k)
        {
            const auto z = cOut[(size_t) k], zc = std::conj (cOut[(size_t) ((N - k) & (N - 1))]);
            const auto a = (z + zc) * 0.5f, b = (z - zc) * std::complex<float> (0.0f, -0.5f);
            fL[(size_t) (2 * k)] = a.real(); fL[(size_t) (2 * k + 1)] = a.imag();
            fR[(size_t) (2 * k)] = b.real(); fR[(size_t) (2 * k + 1)] = b.imag();
        }

        const float dt = (float) hop / (float) sr;
        const double norm = 4.0 / ((double) N * (double) N);
        // 2) mi energia por banda, suavizada (sube rapido, baja algo mas lento)
        const float aUp = coef (5.0f, dt), aDn = coef (80.0f, dt);
        std::array<float, numBands> me_ {};
        double tot = 0.0;
        float myPeak = -100.0f;
        for (int b = 0; b < numBands; ++b)
        {
            double e = 0.0;
            for (int k = b0[(size_t) b]; k <= b1[(size_t) b]; ++k)
            {
                const float lr = fL[(size_t) (2 * k)], li = fL[(size_t) (2 * k + 1)], rr = fR[(size_t) (2 * k)], ri = fR[(size_t) (2 * k + 1)];
                e += 0.5 * ((double) lr * lr + (double) li * li + (double) rr * rr + (double) ri * ri);
            }
            e *= norm; tot += e;
            auto& mp = myPow[(size_t) b]; mp += (e - mp) * (e > mp ? aUp : aDn);
            me_[(size_t) b] = toDb (mp);
            myPeak = std::max (myPeak, me_[(size_t) b]);
        }
        // 3) publicar en la constelacion (nivel de entrada: nunca se crea un ciclo entre copias)
        auto& link = Link::get();
        const auto now = juce::Time::getMillisecondCounter();
        if (me >= 0)
        {
            auto& s = link.star (me);
            for (int b = 0; b < numBands; ++b) s.bandDb[(size_t) b].store (me_[(size_t) b], std::memory_order_relaxed);
            s.levelDb.store (toDb (tot), std::memory_order_relaxed);
            s.group.store (p.group, std::memory_order_relaxed);
            s.role.store (p.role, std::memory_order_relaxed);
            s.priority.store (p.priority, std::memory_order_relaxed);
            s.lastMs.store (now, std::memory_order_relaxed);
        }
        const float myLevel = toDb (tot);
        // 4) mi umbral de enmascaramiento (lo que tapo en cada banda, contando las vecinas)
        std::array<float, numBands> myMask {}, myRel {};
        for (int b = 0; b < numBands; ++b)
        {
            double m = 0.0;
            for (int j = 0; j < numBands; ++j) m += myPow[(size_t) j] * spread[(size_t) b][(size_t) j];
            myMask[(size_t) b] = toDb (m);
            myRel[(size_t) b] = sigm ((me_[(size_t) b] - (myPeak - 32.0f)) / 4.0f) * sigm ((me_[(size_t) b] + 78.0f) / 3.0f);
        }
        // 5) ¿a quien tapo? -> cuanto necesito ceder en cada banda
        std::array<float, numBands> need {};
        const float depth = std::max (0.01f, p.depth);
        const auto& myZone = zone[(size_t) juce::jlimit (0, numRoles - 1, p.role)];
        if (me >= 0 && p.power)
        {
            for (int j = 0; j < maxStars; ++j)
            {
                float yMax = 0.0f; int yBand = -1;
                const auto& o = link.star (j);
                if (j != me && o.alive (now) && o.group.load (std::memory_order_relaxed) == p.group)
                {
                    const int op = o.priority.load (std::memory_order_relaxed);
                    const auto& oz = zone[(size_t) juce::jlimit (0, numRoles - 1, o.role.load (std::memory_order_relaxed))];
                    // si la otra pista se calla (o suena muchisimo mas baja que esta), ceder no sirve: se suelta enseguida
                    const float useful = smoothstep (myLevel - 45.0f, myLevel - 33.0f, o.levelDb.load (std::memory_order_relaxed));
                    if (op >= p.priority && useful > 0.0f)
                    {
                        std::array<float, numBands> od {};
                        float oPeak = -100.0f;
                        for (int b = 0; b < numBands; ++b) { od[(size_t) b] = o.bandDb[(size_t) b].load (std::memory_order_relaxed); oPeak = std::max (oPeak, od[(size_t) b]); }
                        for (int b = 0; b < numBands; ++b)
                        {
                            const float L_o = od[(size_t) b];
                            const float rel = sigm ((L_o - (oPeak - 30.0f)) / 4.0f) * sigm ((L_o + 75.0f) / 3.0f);
                            if (rel < 0.02f) continue;
                            const float w = op > p.priority ? 1.0f : 0.5f * smoothstep (-3.0f, 3.0f, me_[(size_t) b] - L_o);
                            const float deficit = myMask[(size_t) b] + p.target - L_o;
                            if (deficit <= 0.0f || w <= 0.0f) continue;
                            const float c = w * useful * oz[(size_t) b] * rel * myRel[(size_t) b] * (1.0f - 0.25f * myZone[(size_t) b])
                                          * depth * std::tanh (deficit / depth);
                            need[(size_t) b] = std::max (need[(size_t) b], c);
                            if (c > yMax) { yMax = c; yBand = b; }
                        }
                    }
                }
                // cuanto cedo por culpa de esta estrella (para dibujar la linea en el mapa)
                auto& ys = yieldSm[(size_t) j];
                const float target = yMax * p.give;
                ys += (target - ys) * (target > ys ? coef (30.0f, dt) : coef (300.0f, dt));
                if (me >= 0)
                {
                    auto& s = link.star (me);
                    s.yieldTo[(size_t) j].store (ys, std::memory_order_relaxed);
                    if (yBand >= 0) s.yieldHz[(size_t) j].store (centre[(size_t) yBand], std::memory_order_relaxed);
                }
            }
        }
        else
        {
            for (int j = 0; j < maxStars; ++j)
            {
                yieldSm[(size_t) j] *= 0.9f;
                if (me >= 0) link.star (me).yieldTo[(size_t) j].store (yieldSm[(size_t) j], std::memory_order_relaxed);
            }
        }
        // suavidad entre bandas (sin perder el pico de cada zona)
        std::array<float, numBands> raw {};
        for (int b = 0; b < numBands; ++b) raw[(size_t) b] = need[(size_t) b] * p.give;
        for (int s = 0; s < 2; ++s)
        {
            auto t = raw;
            for (int b = 0; b < numBands; ++b)
            {
                const float l = t[(size_t) std::max (0, b - 1)], r = t[(size_t) std::min (numBands - 1, b + 1)];
                raw[(size_t) b] = std::max (0.25f * l + 0.5f * t[(size_t) b] + 0.25f * r, t[(size_t) b] * 0.97f);
            }
        }
        const float aAtt = coef (p.attackMs, dt), aRel = coef (p.releaseMs, dt);
        float cutAvg = 0.0f, cutMax = 0.0f;
        for (int b = 0; b < numBands; ++b)
        {
            auto& c = cut[(size_t) b];
            if (! p.power) c = 0.0f;
            else c += (raw[(size_t) b] - c) * (raw[(size_t) b] > c ? aAtt : aRel);
            if (c < 1.0e-4f) c = 0.0f;
            cutAvg += c / (float) numBands; cutMax = std::max (cutMax, c);
        }

        // 6) ganancias por bin, aplicadas igual a L y R (la imagen estereo no se mueve)
        for (int k = 0; k <= N / 2 && cutMax > 0.0f; ++k)
        {
            const int b = binLo[(size_t) k]; const float fr = binFrac[(size_t) k];
            const float cdb = cut[(size_t) b] + (cut[(size_t) b + 1] - cut[(size_t) b]) * fr;
            gain[(size_t) k] = std::pow (10.0f, -cdb / 20.0f);
        }
        // 7) lo que se quita (en el centro) -> tres zonas para el relleno armonico
        const bool needRem = cutMax > 0.01f && p.power && (p.harm > 0.0f || p.listen == 2);
        if (needRem)
        {
            for (int z = 0; z < numRegions; ++z)
            {
                const auto& rw = regionW[(size_t) z];
                auto& x = fX[(size_t) z];
                for (int k = 0; k <= N / 2; ++k)
                {
                    const float q = 0.5f * (1.0f - gain[(size_t) k]) * rw[(size_t) k];
                    x[(size_t) (2 * k)] = (fL[(size_t) (2 * k)] + fR[(size_t) (2 * k)]) * q;
                    x[(size_t) (2 * k + 1)] = (fL[(size_t) (2 * k + 1)] + fR[(size_t) (2 * k + 1)]) * q;
                }
            }
            inverse2AndOverlap (fX[0], &fX[1], outRem[0], outRem[1]);      // dos zonas en una sola FFT
            inverse2AndOverlap (fX[2], nullptr, outRem[2], outRem[2]);
        }
        // 8) aplicar y reconstruir
        const bool delta = p.listen == 1, silence = p.listen == 2;
        if (silence || (delta && cutMax <= 0.0f))
        {
            // nada que sumar: la salida de esta ventana es silencio
        }
        else if (cutMax <= 0.0f)
        {
            // sin cortes: la ventana pasa tal cual, sin FFT inversa (ahorra la mayor parte de la CPU)
            for (int i = 0; i < N; ++i)
            {
                const int k = (rp + i) & (N - 1);
                outL[(size_t) k] += tL[(size_t) i] * w2[(size_t) i];
                outR[(size_t) k] += tR[(size_t) i] * w2[(size_t) i];
            }
        }
        else
        {
            for (int k = 0; k <= N / 2; ++k)
            {
                const float g = delta ? 1.0f - gain[(size_t) k] : gain[(size_t) k];
                fL[(size_t) (2 * k)] *= g; fL[(size_t) (2 * k + 1)] *= g;
                fR[(size_t) (2 * k)] *= g; fR[(size_t) (2 * k + 1)] *= g;
            }
            inverse2AndOverlap (fL, &fR, outL, outR);                  // L y R en una sola FFT
        }

        // 9) lecturas para la interfaz
        float hTot = 0.0f;
        for (int z = 0; z < numRegions; ++z)
        {
            const double ms = harmCount > 0 ? harmAcc[(size_t) z] / harmCount : 0.0;
            liveHarm[(size_t) z].store (toDb (ms), std::memory_order_relaxed);
            hTot += (float) ms;
            harmAcc[(size_t) z] = 0.0;
        }
        harmCount = 0;
        for (int b = 0; b < numBands; ++b)
        {
            liveBand[(size_t) b].store (me_[(size_t) b], std::memory_order_relaxed);
            liveCut[(size_t) b].store (cut[(size_t) b], std::memory_order_relaxed);
        }
        liveCutAvg.store (cutAvg); liveHarmDb.store (toDb (hTot));
        if (me >= 0)
        {
            auto& s = link.star (me);
            for (int b = 0; b < numBands; ++b) s.cutDb[(size_t) b].store (cut[(size_t) b], std::memory_order_relaxed);
            s.cutAvg.store (cutAvg, std::memory_order_relaxed);
            s.harmDb.store (toDb (hTot), std::memory_order_relaxed);
        }
        ++frameCounter;
    }

    // Dos espectros de senales reales (a y b) se reconstruyen con una sola FFT compleja: y = a + i*b
    void inverse2AndOverlap (const std::vector<float>& a, const std::vector<float>* b, std::vector<float>& outA, std::vector<float>& outB)
    {
        for (int k = 0; k <= N / 2; ++k)
        {
            const std::complex<float> A (a[(size_t) (2 * k)], a[(size_t) (2 * k + 1)]);
            const std::complex<float> B = b != nullptr ? std::complex<float> ((*b)[(size_t) (2 * k)], (*b)[(size_t) (2 * k + 1)]) : std::complex<float>();
            const std::complex<float> I (0.0f, 1.0f);
            cIn[(size_t) k] = A + I * B;
            if (k > 0 && k < N / 2) cIn[(size_t) (N - k)] = std::conj (A) + I * std::conj (B);
        }
        fft->perform (cIn.data(), cOut.data(), true);
        for (int i = 0; i < N; ++i)
        {
            const int k = (rp + i) & (N - 1);
            const float w = win[(size_t) i] * olaScale;
            outA[(size_t) k] += cOut[(size_t) i].real() * w;
            if (b != nullptr) outB[(size_t) k] += cOut[(size_t) i].imag() * w;
        }
    }
};
} // namespace cst
