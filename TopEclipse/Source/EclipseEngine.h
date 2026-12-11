#pragma once

// TOP ECLIPSE: motor de "espacio para la voz" (AnalogHM / Dj Pava Hm Music).
//
// Idea propia: no basta con bajar el beat cada vez que suena la voz. El motor mide, banda por banda,
// cuanto TAPA el beat a la voz (enmascaramiento: el beat de una banda tambien tapa las bandas vecinas)
// y baja el beat solo lo NECESARIO para que la voz quede por encima la cantidad elegida (Claridad).
// Si la voz ya se entiende en una banda, ahi no se toca nada.
//
//  - STFT de 2048 puntos (a 44.1/48 kHz) con 87.5 % de solapamiento y ventanas raiz-Hann:
//    con ganancia 0 dB la salida es la entrada exacta, retrasada 'latency()' muestras (se informa al DAW).
//  - 40 bandas en escala ERB (como el oido) de 40 Hz a 18 kHz.
//  - El corte se aplica al CENTRO del beat (Medio). Los Lados reciben solo una parte (control Lados):
//    la voz vive en el centro, asi el beat conserva su anchura.
//  - Indice de claridad (0-100) inspirado en el indice de inteligibilidad del habla: compara voz y beat
//    en cada banda, pesado por lo importante que es cada zona para entender las palabras.
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace ecl
{
constexpr int numBands = 40;
constexpr float bandLoHz = 40.0f, bandHiHz = 18000.0f;

inline float erbNumber (float f) { return 21.4f * std::log10 (1.0f + 0.00437f * f); }
inline float erbToHz (float e)    { return (std::pow (10.0f, e / 21.4f) - 1.0f) / 0.00437f; }
inline float toDb (double p)      { return (float) (10.0 * std::log10 (std::max (p, 1.0e-14))); }
inline float smoothstep (float a, float b, float x)
{
    const float t = juce::jlimit (0.0f, 1.0f, (x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}

// Importancia de cada zona para entender las palabras (curva suave tipo SII: maximo cerca de 2 kHz)
inline float speechImportance (float hz)
{
    if (hz < 90.0f || hz > 11000.0f) return 0.0f;
    const float o = std::log2 (hz / 1900.0f) / 1.45f;
    return std::exp (-0.5f * o * o);
}

struct Params
{
    float amount = 0.8f;       // 0..1  Espacio
    float depth = 9.0f;        // dB    corte maximo
    float target = 4.0f;       // dB    cuanto por encima del beat queremos la voz
    float sensDb = -50.0f;     // dBFS  por debajo de esto la voz se considera silencio
    float attackMs = 8.0f, releaseMs = 150.0f;
    float lowHz = 90.0f, highHz = 10000.0f;
    float sides = 0.35f;       // 0..1  cuanto del corte reciben los Lados
    float smooth = 0.5f;       // 0..1  suavidad entre bandas
    bool power = true, delta = false;
};

// Estadisticas para el Copiloto IA: las escribe el audio (un solo escritor), las lee la interfaz.
struct Stats
{
    std::atomic<float> voiceSec { 0.0f }, onsets { 0.0f };
    std::atomic<float> clarBefore { 0.0f }, clarAfter { 0.0f };    // sumas (dividir por frames)
    std::atomic<float> frames { 0.0f };
    std::array<std::atomic<float>, numBands> maskedFrames, deficitSum, cutSum, voiceDbSum, beatDbSum, snrSum;
    Stats() { reset(); }
    void reset()
    {
        voiceSec = 0; onsets = 0; clarBefore = 0; clarAfter = 0; frames = 0;
        for (int b = 0; b < numBands; ++b)
        {
            maskedFrames[(size_t) b] = 0; deficitSum[(size_t) b] = 0; cutSum[(size_t) b] = 0;
            voiceDbSum[(size_t) b] = 0; beatDbSum[(size_t) b] = 0; snrSum[(size_t) b] = 0;
        }
    }
    static void add (std::atomic<float>& a, float v) { a.store (a.load (std::memory_order_relaxed) + v, std::memory_order_relaxed); }
};

class Engine
{
public:
    // --- lecturas en vivo para la interfaz ---
    std::array<std::atomic<float>, numBands> liveVoice, liveBeat, liveMask, liveCut;
    std::atomic<float> liveClarBefore { 0.0f }, liveClarAfter { 0.0f }, liveVoiceDb { -100.0f }, liveCutAvg { 0.0f };
    std::atomic<bool> liveVoiceOn { false };
    Stats stats;
    std::array<float, numBands> centre {};

    Engine()
    {
        for (int b = 0; b < numBands; ++b) { liveVoice[(size_t) b] = -100; liveBeat[(size_t) b] = -100; liveMask[(size_t) b] = -100; liveCut[(size_t) b] = 0; }
    }

    static int fftOrderFor (double sr) { return sr <= 50000.0 ? 11 : sr <= 100000.0 ? 12 : 13; }

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        order = fftOrderFor (sr);
        N = 1 << order; hop = N / 8;
        fft = std::make_unique<juce::dsp::FFT> (order);
        win.assign ((size_t) N, 0.0f);
        for (int i = 0; i < N; ++i)
            win[(size_t) i] = std::sqrt (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) N));
        // 8 ventanas Hann solapadas suman 4 -> escala 1/4 (verificado en las pruebas)
        olaScale = 1.0f / 4.0f;
        inM.assign ((size_t) N, 0.0f); inS.assign ((size_t) N, 0.0f); inV.assign ((size_t) N, 0.0f);
        outM.assign ((size_t) N, 0.0f); outS.assign ((size_t) N, 0.0f);
        fM.assign ((size_t) N * 2, 0.0f); fS.assign ((size_t) N * 2, 0.0f); fV.assign ((size_t) N * 2, 0.0f);
        wp = 0; rp = 0; cnt = 0;
        buildBands();
        gainM.assign ((size_t) (N / 2 + 1), 1.0f); gainS.assign ((size_t) (N / 2 + 1), 1.0f);
        voicePow.fill (0.0); beatPow.fill (0.0); cut.fill (0.0f);
        voiceEnv = 0.0; prevVoiceDb = -100.0f; onsetHold = 0;
        clarB = clarA = 0.0f;
    }

    int latency() const { return N; }
    int fftSize() const { return N; }
    double sampleRate() const { return sr; }
    std::atomic<bool> resetStats { false };

    // L/R: beat (R puede ser nullptr = mono). scL/scR: voz por sidechain (nullptr = sin voz).
    void process (float* L, float* R, const float* scL, const float* scR, int n, const Params& p)
    {
        if (resetStats.exchange (false)) stats.reset();
        for (int i = 0; i < n; ++i)
        {
            const float l = L[i], r = R != nullptr ? R[i] : l;
            inM[(size_t) wp] = 0.5f * (l + r);
            inS[(size_t) wp] = 0.5f * (l - r);
            float v = 0.0f;
            if (scL != nullptr) v = scR != nullptr ? 0.5f * (scL[i] + scR[i]) : scL[i];
            inV[(size_t) wp] = v;
            wp = (wp + 1) % N;

            const float m = outM[(size_t) rp], s = outS[(size_t) rp];
            outM[(size_t) rp] = 0.0f; outS[(size_t) rp] = 0.0f;
            rp = (rp + 1) % N;
            L[i] = m + s;
            if (R != nullptr) R[i] = m - s;

            if (++cnt >= hop) { cnt = 0; processFrame (p); }
        }
    }

    // Para las pruebas: la ganancia (dB) aplicada al Medio en cada banda
    float cutDb (int b) const { return cut[(size_t) b]; }

private:
    double sr = 48000.0;
    int order = 11, N = 2048, hop = 256, wp = 0, rp = 0, cnt = 0;
    float olaScale = 0.25f;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> win, inM, inS, inV, outM, outS, fM, fS, fV, gainM, gainS;
    std::array<int, numBands> b0 {}, b1 {};
    std::array<float, numBands> importance {};
    std::vector<int> binLo;  std::vector<float> binFrac;    // interpolacion de ganancias banda -> bin
    std::array<double, numBands> voicePow {}, beatPow {};
    std::array<float, numBands> cut {};
    std::array<std::array<float, numBands>, numBands> spread {};
    double voiceEnv = 0.0;
    float prevVoiceDb = -100.0f, clarB = 0.0f, clarA = 0.0f;
    int onsetHold = 0;

    void buildBands()
    {
        const float hi = std::min (bandHiHz, (float) sr * 0.45f);
        const float e0 = erbNumber (bandLoHz), e1 = erbNumber (hi);
        const float binHz = (float) sr / (float) N;
        float impSum = 0.0f;
        for (int b = 0; b < numBands; ++b)
        {
            const float lo = erbToHz (e0 + (e1 - e0) * (float) b / numBands), up = erbToHz (e0 + (e1 - e0) * (float) (b + 1) / numBands);
            centre[(size_t) b] = erbToHz (e0 + (e1 - e0) * ((float) b + 0.5f) / numBands);
            int k0 = (int) std::ceil (lo / binHz), k1 = (int) std::floor (up / binHz);
            if (b == 0) k0 = 1;
            if (k1 < k0) { k0 = k1 = juce::jlimit (1, N / 2 - 1, juce::roundToInt (centre[(size_t) b] / binHz)); }
            b0[(size_t) b] = juce::jlimit (1, N / 2 - 1, k0); b1[(size_t) b] = juce::jlimit (1, N / 2 - 1, k1);
            importance[(size_t) b] = speechImportance (centre[(size_t) b]);
            impSum += importance[(size_t) b];
        }
        for (auto& w : importance) w /= std::max (impSum, 1.0e-6f);
        // enmascaramiento: un sonido tapa mas hacia arriba (agudos) que hacia abajo
        const float stepErb = (e1 - e0) / numBands;
        for (int b = 0; b < numBands; ++b)
            for (int j = 0; j < numBands; ++j)
            {
                const float d = (float) (b - j) * stepErb;                           // distancia en ERB
                const float att = d >= 0.0f ? 10.0f * d : 24.0f * -d;               // dB
                spread[(size_t) b][(size_t) j] = std::pow (10.0f, -att / 10.0f);
            }
        binLo.assign ((size_t) (N / 2 + 1), 0); binFrac.assign ((size_t) (N / 2 + 1), 0.0f);
        for (int k = 0; k <= N / 2; ++k)
        {
            const float f = std::max (1.0f, (float) k * binHz);
            if (f <= centre[0]) { binLo[(size_t) k] = 0; binFrac[(size_t) k] = 0.0f; continue; }
            if (f >= centre[numBands - 1]) { binLo[(size_t) k] = numBands - 2; binFrac[(size_t) k] = 1.0f; continue; }
            int b = 0; while (b < numBands - 2 && centre[(size_t) b + 1] < f) ++b;
            binLo[(size_t) k] = b;
            binFrac[(size_t) k] = std::log (f / centre[(size_t) b]) / std::log (centre[(size_t) b + 1] / centre[(size_t) b]);
        }
    }

    static float coef (float ms, float dt) { return 1.0f - std::exp (-dt / std::max (0.0001f, ms * 0.001f)); }

    void processFrame (const Params& p)
    {
        // 1) ventana + FFT del beat (Medio y Lados) y de la voz
        for (int i = 0; i < N; ++i)
        {
            const int k = (wp + i) % N;          // muestra mas vieja primero
            const float w = win[(size_t) i];
            fM[(size_t) i] = inM[(size_t) k] * w; fS[(size_t) i] = inS[(size_t) k] * w; fV[(size_t) i] = inV[(size_t) k] * w;
        }
        std::fill (fM.begin() + N, fM.end(), 0.0f); std::fill (fS.begin() + N, fS.end(), 0.0f); std::fill (fV.begin() + N, fV.end(), 0.0f);
        fft->performRealOnlyForwardTransform (fM.data(), true);
        fft->performRealOnlyForwardTransform (fS.data(), true);
        fft->performRealOnlyForwardTransform (fV.data(), true);

        const float dt = (float) hop / (float) sr;
        const double norm = 4.0 / ((double) N * (double) N);   // potencia de un seno de amplitud 1 ~ 0.5 -> -3 dBFS
        // 2) energia por banda (beat = M + S, voz)
        std::array<double, numBands> bP {}, vP {};
        double vTot = 0.0;
        for (int b = 0; b < numBands; ++b)
        {
            double eb = 0.0, ev = 0.0;
            for (int k = b0[(size_t) b]; k <= b1[(size_t) b]; ++k)
            {
                const float mr = fM[(size_t) (2 * k)], mi = fM[(size_t) (2 * k + 1)], sr_ = fS[(size_t) (2 * k)], si = fS[(size_t) (2 * k + 1)];
                const float vr = fV[(size_t) (2 * k)], vi = fV[(size_t) (2 * k + 1)];
                eb += (double) mr * mr + (double) mi * mi + (double) sr_ * sr_ + (double) si * si;
                ev += (double) vr * vr + (double) vi * vi;
            }
            bP[(size_t) b] = eb * norm; vP[(size_t) b] = ev * norm; vTot += ev * norm;
        }
        // 3) suavizado en el tiempo de los niveles (sube rapido, baja algo mas lento)
        const float aUp = coef (6.0f, dt), aDn = coef (70.0f, dt);
        float vPeak = -100.0f;
        std::array<float, numBands> V {}, B {}, M {}, Ma {};
        for (int b = 0; b < numBands; ++b)
        {
            auto& vp = voicePow[(size_t) b]; vp += (vP[(size_t) b] - vp) * (vP[(size_t) b] > vp ? aUp : aDn);
            auto& bp = beatPow[(size_t) b];  bp += (bP[(size_t) b] - bp) * (bP[(size_t) b] > bp ? aUp : aDn);
            V[(size_t) b] = toDb (vp); B[(size_t) b] = toDb (bp);
            vPeak = std::max (vPeak, V[(size_t) b]);
        }
        voiceEnv += (vTot - voiceEnv) * (vTot > voiceEnv ? coef (5.0f, dt) : coef (120.0f, dt));
        const float vDb = toDb (voiceEnv);
        const float gate = 0.5f * (1.0f + std::tanh ((vDb - p.sensDb) / 3.0f));
        const bool voiceOn = gate > 0.5f;

        // 4) umbral de enmascaramiento del beat (con dispersion entre bandas)
        for (int b = 0; b < numBands; ++b)
        {
            double m = 0.0;
            for (int j = 0; j < numBands; ++j) m += beatPow[(size_t) j] * spread[(size_t) b][(size_t) j];
            M[(size_t) b] = toDb (m);
        }

        // 5) corte necesario por banda
        std::array<float, numBands> raw {};
        const float depth = std::max (0.01f, p.depth);
        for (int b = 0; b < numBands; ++b)
        {
            const float f = centre[(size_t) b];
            const float rel = 0.5f * (1.0f + std::tanh ((V[(size_t) b] - (vPeak - 30.0f)) / 4.0f));   // la voz tiene algo aqui
            const float range = smoothstep (p.lowHz / 1.26f, p.lowHz * 1.26f, f) * (1.0f - smoothstep (p.highHz / 1.26f, p.highHz * 1.26f, f));
            const float deficit = M[(size_t) b] + p.target - V[(size_t) b];
            const float need = deficit > 0.0f ? depth * std::tanh (deficit / depth) : 0.0f;
            raw[(size_t) b] = p.power ? need * rel * gate * range * p.amount : 0.0f;
        }
        // suavidad entre bandas (manteniendo el pico de cada zona)
        const int passes = juce::roundToInt (p.smooth * 5.0f);
        for (int s = 0; s < passes; ++s)
        {
            auto t = raw;
            for (int b = 0; b < numBands; ++b)
            {
                const float l = t[(size_t) std::max (0, b - 1)], r = t[(size_t) std::min (numBands - 1, b + 1)];
                raw[(size_t) b] = std::max (0.25f * l + 0.5f * t[(size_t) b] + 0.25f * r, t[(size_t) b] * (1.0f - 0.18f * p.smooth));
            }
        }
        const float aAtt = coef (p.attackMs, dt), aRel = coef (p.releaseMs, dt);
        float cutAvg = 0.0f;
        for (int b = 0; b < numBands; ++b)
        {
            auto& c = cut[(size_t) b];
            if (! p.power) c = 0.0f;
            else c += (raw[(size_t) b] - c) * (raw[(size_t) b] > c ? aAtt : aRel);
            cutAvg += c * importance[(size_t) b];
        }

        // 6) ganancias por bin (interpolacion log en frecuencia) y reconstruccion
        for (int k = 0; k <= N / 2; ++k)
        {
            const int b = binLo[(size_t) k]; const float fr = binFrac[(size_t) k];
            const float cdb = cut[(size_t) b] + (cut[(size_t) b + 1] - cut[(size_t) b]) * fr;
            const float gm = std::pow (10.0f, -cdb / 20.0f), gs = std::pow (10.0f, -cdb * p.sides / 20.0f);
            gainM[(size_t) k] = p.delta ? 1.0f - gm : gm;
            gainS[(size_t) k] = p.delta ? 1.0f - gs : gs;
        }
        applyAndOverlap (fM, gainM, outM);
        applyAndOverlap (fS, gainS, outS);

        // 7) claridad antes / despues e informacion para la interfaz y el Copiloto
        std::array<double, numBands> after {};
        for (int b = 0; b < numBands; ++b) after[(size_t) b] = beatPow[(size_t) b] * std::pow (10.0, -cut[(size_t) b] / 10.0);
        float cb = 0.0f, ca = 0.0f;
        for (int b = 0; b < numBands; ++b)
        {
            double m = 0.0;
            for (int j = 0; j < numBands; ++j) m += after[(size_t) j] * spread[(size_t) b][(size_t) j];
            Ma[(size_t) b] = toDb (m);
            const float w = importance[(size_t) b];
            cb += w * juce::jlimit (0.0f, 1.0f, (V[(size_t) b] - M[(size_t) b] + 15.0f) / 30.0f);
            ca += w * juce::jlimit (0.0f, 1.0f, (V[(size_t) b] - Ma[(size_t) b] + 15.0f) / 30.0f);
        }
        const float aC = coef (600.0f, dt);
        if (voiceOn) { clarB += (cb * 100.0f - clarB) * aC; clarA += (ca * 100.0f - clarA) * aC; }

        for (int b = 0; b < numBands; ++b)
        {
            liveVoice[(size_t) b].store (V[(size_t) b], std::memory_order_relaxed);
            liveBeat[(size_t) b].store (B[(size_t) b], std::memory_order_relaxed);
            liveMask[(size_t) b].store (M[(size_t) b], std::memory_order_relaxed);
            liveCut[(size_t) b].store (cut[(size_t) b], std::memory_order_relaxed);
        }
        liveClarBefore.store (clarB); liveClarAfter.store (clarA); liveVoiceDb.store (vDb); liveVoiceOn.store (voiceOn);
        liveCutAvg.store (cutAvg);

        if (voiceOn)
        {
            Stats::add (stats.voiceSec, dt); Stats::add (stats.frames, 1.0f);
            Stats::add (stats.clarBefore, cb * 100.0f); Stats::add (stats.clarAfter, ca * 100.0f);
            for (int b = 0; b < numBands; ++b)
            {
                const float rel = 0.5f * (1.0f + std::tanh ((V[(size_t) b] - (vPeak - 30.0f)) / 4.0f));
                const float deficit = M[(size_t) b] + p.target - V[(size_t) b];
                if (deficit > 0.0f && rel > 0.5f) { Stats::add (stats.maskedFrames[(size_t) b], 1.0f); Stats::add (stats.deficitSum[(size_t) b], deficit); }
                Stats::add (stats.cutSum[(size_t) b], cut[(size_t) b]);
                Stats::add (stats.voiceDbSum[(size_t) b], V[(size_t) b]);
                Stats::add (stats.beatDbSum[(size_t) b], B[(size_t) b]);
                Stats::add (stats.snrSum[(size_t) b], V[(size_t) b] - M[(size_t) b]);
            }
            // silabas: subidas rapidas del nivel de la voz (para saber si el flow es rapido)
            const float vNow = toDb (vTot);
            if (onsetHold > 0) --onsetHold;
            else if (vNow - prevVoiceDb > 7.0f && vNow > p.sensDb) { Stats::add (stats.onsets, 1.0f); onsetHold = (int) (0.09f / dt); }
        }
        prevVoiceDb = 0.7f * prevVoiceDb + 0.3f * toDb (vTot);
    }

    void applyAndOverlap (std::vector<float>& spec, const std::vector<float>& g, std::vector<float>& out)
    {
        for (int k = 0; k <= N / 2; ++k) { spec[(size_t) (2 * k)] *= g[(size_t) k]; spec[(size_t) (2 * k + 1)] *= g[(size_t) k]; }
        for (int k = N / 2 + 1; k < N; ++k)     // espejo conjugado
        {
            spec[(size_t) (2 * k)] = spec[(size_t) (2 * (N - k))];
            spec[(size_t) (2 * k + 1)] = -spec[(size_t) (2 * (N - k) + 1)];
        }
        fft->performRealOnlyInverseTransform (spec.data());
        for (int i = 0; i < N; ++i)
        {
            const int k = (rp + i) % N;
            out[(size_t) k] += spec[(size_t) i] * win[(size_t) i] * olaScale;
        }
    }
};
} // namespace ecl
