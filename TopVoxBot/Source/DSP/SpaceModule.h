#pragma once
#include "BiquadFilter.h"
#include <vector>
#include <cmath>
#include <algorithm>

namespace tvx {

// Espacio: 14 modos de reverb + delay sincronizado al BPM + ducking independiente + TONO del espacio
class SpaceModule {
public:
    enum Mode {
        DarkHall = 0, Plate, Digital, Room, ShortPlate, Infinite, BrightHall,
        Chamber, Crystal, Vibrant, Ambiance, Retro, LargeRoom, Massive
    };

    struct Params {
        bool enabled = true;
        int mode = Plate;
        float reverbAmount = 25.0f;   // 0..100 %
        float reverbTimeSec = 1.8f;   // 0.3..8.0 s (ahora es el tiempo real de caida RT60)
        float reverbDuck = 20.0f;     // 0..100 %
        float delayAmount = 15.0f;    // 0..100 %
        int delayRateIndex = 2;       // 0:1/16, 1:1/8d, 2:1/8, 3:1/4d, 4:1/4, 5:1/2, 6:1/1
        bool delayPingPong = true;
        float delayDuck = 25.0f;      // 0..100 %
        float spaceTone = 50.0f;      // 0..100 % (0 = oscuro, 100 = brillante)
        double bpm = 120.0;
    };

    void prepare(double sr) {
        sampleRate = std::max(8000.0, sr);
        static constexpr int combBaseSamples[4] = { 1557, 1617, 1491, 1422 };
        static constexpr int apBaseSamples[2] = { 225, 556 };
        const double scale = sampleRate / 44100.0;
        for (int c = 0; c < 4; ++c) {
            const int lenL = std::max(64, static_cast<int>(combBaseSamples[c] * scale));
            const int lenR = lenL + static_cast<int>(23 * scale);
            combL[c].assign(static_cast<size_t>(lenL), 0.0f);
            combR[c].assign(static_cast<size_t>(lenR), 0.0f);
            combIdxL[c] = combIdxR[c] = 0;
            combLpL[c] = combLpR[c] = 0.0f;
        }
        for (int a = 0; a < 2; ++a) {
            const int len = std::max(32, static_cast<int>(apBaseSamples[a] * scale));
            apL[a].assign(static_cast<size_t>(len), 0.0f);
            apR[a].assign(static_cast<size_t>(len + static_cast<int>(11 * scale)), 0.0f);
            apIdxL[a] = apIdxR[a] = 0;
        }
        // 1/1 a 40 BPM = 6 s: el buffer alcanza para todas las divisiones
        const int maxDelay = static_cast<int>(sampleRate * 6.2);
        delayBufL.assign(static_cast<size_t>(maxDelay), 0.0f);
        delayBufR.assign(static_cast<size_t>(maxDelay), 0.0f);
        delayWriteIdx = 0;
        delayCur = -1.0;
        duckEnv = 0.0f;
        toneFilter.reset();
        lastTone = -1.0f;
        lastTime = -1.0f; lastMode = -1;
    }

    void processStereo(float* left, float* right, int numSamples, const Params& p) {
        if (!p.enabled) return;

        // caracter del modo: amortiguacion de agudos y cuanto alarga el tiempo
        float damp = 0.35f, timeMul = 1.0f;
        switch (p.mode) {
            case DarkHall:   damp = 0.60f; timeMul = 1.20f; break;
            case Plate:      damp = 0.22f; timeMul = 1.00f; break;
            case Digital:    damp = 0.28f; timeMul = 1.00f; break;
            case Room:       damp = 0.45f; timeMul = 0.45f; break;
            case ShortPlate: damp = 0.25f; timeMul = 0.40f; break;
            case Infinite:   damp = 0.20f; timeMul = 4.00f; break;
            case BrightHall: damp = 0.15f; timeMul = 1.20f; break;
            case Chamber:    damp = 0.40f; timeMul = 0.80f; break;
            case Crystal:    damp = 0.12f; timeMul = 1.30f; break;
            case Vibrant:    damp = 0.18f; timeMul = 1.10f; break;
            case Ambiance:   damp = 0.50f; timeMul = 0.30f; break;
            case Retro:      damp = 0.65f; timeMul = 1.00f; break;
            case LargeRoom:  damp = 0.38f; timeMul = 0.70f; break;
            case Massive:    damp = 0.30f; timeMul = 2.00f; break;
            default: break;
        }
        // realimentacion de cada peine calculada para que la cola caiga 60 dB en el TIEMPO pedido
        if (std::abs(p.reverbTimeSec - lastTime) > 0.005f || p.mode != lastMode) {
            lastTime = p.reverbTimeSec; lastMode = p.mode;
            const double rt60 = std::clamp(static_cast<double>(p.reverbTimeSec), 0.3, 8.0) * timeMul;
            for (int c = 0; c < 4; ++c) {
                fbL[c] = static_cast<float>(std::min(0.985, std::pow(10.0, -3.0 * static_cast<double>(combL[c].size()) / (sampleRate * rt60))));
                fbR[c] = static_cast<float>(std::min(0.985, std::pow(10.0, -3.0 * static_cast<double>(combR[c].size()) / (sampleRate * rt60))));
            }
        }
        const float revMix = std::clamp(p.reverbAmount / 100.0f, 0.0f, 1.0f) * 0.55f;
        const float delMix = std::clamp(p.delayAmount / 100.0f, 0.0f, 1.0f) * 0.50f;
        const float revDuckAmt = std::clamp(p.reverbDuck / 100.0f, 0.0f, 1.0f);
        const float delDuckAmt = std::clamp(p.delayDuck / 100.0f, 0.0f, 1.0f);

        if (std::abs(p.spaceTone - lastTone) > 0.5f) {
            lastTone = p.spaceTone;
            const double toneDb = ((p.spaceTone - 50.0) / 50.0) * 8.0;
            toneFilter.setParameters(BiquadFilter::Type::HighShelf, sampleRate, 3200.0, 0.707, toneDb);
        }

        static constexpr double rateMults[7] = { 0.25, 0.75, 0.5, 1.5, 1.0, 2.0, 4.0 };
        const double beatSec = 60.0 / std::clamp(p.bpm, 40.0, 300.0);
        const int bufSize = static_cast<int>(delayBufL.size());
        const double delayTarget = std::clamp(beatSec * rateMults[std::clamp(p.delayRateIndex, 0, 6)] * sampleRate, 64.0, static_cast<double>(bufSize - 2));
        if (delayCur < 0.0) delayCur = delayTarget;
        const double dSm = 1.0 - std::exp(-1.0 / (0.05 * sampleRate));    // el tiempo se desliza (sin clics al cambiar BPM o division)

        const float atk = std::exp(-1.0f / static_cast<float>(sampleRate * 0.008));
        const float rel = std::exp(-1.0f / static_cast<float>(sampleRate * 0.220));
        constexpr float revIn = 0.30f;   // las 4 lineas juntas suman mucho: se baja la entrada para que la reverb no tape la voz

        for (int i = 0; i < numSamples; ++i) {
            const float inL = left[i];
            const float inR = right[i];
            const float monoIn = 0.5f * (inL + inR);

            const float absIn = std::abs(monoIn);
            const float dc = (absIn > duckEnv) ? atk : rel;
            duckEnv = dc * duckEnv + (1.0f - dc) * absIn;
            const float duckFactor = std::clamp(duckEnv * 6.0f, 0.0f, 1.0f);

            // 1. reverb (4 peines amortiguados en paralelo + 2 pasa todo en serie)
            float revL = 0.0f, revR = 0.0f;
            if (revMix > 0.001f) {
                const float x = monoIn * revIn;
                for (int c = 0; c < 4; ++c) {
                    const float outL = combL[c][static_cast<size_t>(combIdxL[c])];
                    combLpL[c] = outL * (1.0f - damp) + combLpL[c] * damp;
                    combL[c][static_cast<size_t>(combIdxL[c])] = x + combLpL[c] * fbL[c];
                    if (++combIdxL[c] >= static_cast<int>(combL[c].size())) combIdxL[c] = 0;
                    revL += outL;

                    const float outR = combR[c][static_cast<size_t>(combIdxR[c])];
                    combLpR[c] = outR * (1.0f - damp) + combLpR[c] * damp;
                    combR[c][static_cast<size_t>(combIdxR[c])] = x + combLpR[c] * fbR[c];
                    if (++combIdxR[c] >= static_cast<int>(combR[c].size())) combIdxR[c] = 0;
                    revR += outR;
                }
                revL *= 0.25f;
                revR *= 0.25f;
                for (int a = 0; a < 2; ++a) {
                    const float bufOutL = apL[a][static_cast<size_t>(apIdxL[a])];
                    const float newL = revL + bufOutL * 0.5f;
                    apL[a][static_cast<size_t>(apIdxL[a])] = newL;
                    revL = bufOutL - newL * 0.5f;
                    if (++apIdxL[a] >= static_cast<int>(apL[a].size())) apIdxL[a] = 0;

                    const float bufOutR = apR[a][static_cast<size_t>(apIdxR[a])];
                    const float newR = revR + bufOutR * 0.5f;
                    apR[a][static_cast<size_t>(apIdxR[a])] = newR;
                    revR = bufOutR - newR * 0.5f;
                    if (++apIdxR[a] >= static_cast<int>(apR[a].size())) apIdxR[a] = 0;
                }
            }

            // 2. delay (ping-pong o mono) con lectura fraccional
            delayCur += (delayTarget - delayCur) * dSm;
            const double rp = static_cast<double>(delayWriteIdx) - delayCur + bufSize;
            const int i0 = static_cast<int>(rp) % bufSize, i1 = (i0 + 1) % bufSize;
            const float fr = static_cast<float>(rp - std::floor(rp));
            const float delL = delayBufL[static_cast<size_t>(i0)] + fr * (delayBufL[static_cast<size_t>(i1)] - delayBufL[static_cast<size_t>(i0)]);
            const float delR = delayBufR[static_cast<size_t>(i0)] + fr * (delayBufR[static_cast<size_t>(i1)] - delayBufR[static_cast<size_t>(i0)]);
            if (p.delayPingPong) {
                // entra la voz completa (antes solo el canal izquierdo) y rebota de un lado al otro
                delayBufL[static_cast<size_t>(delayWriteIdx)] = monoIn + delR * 0.42f;
                delayBufR[static_cast<size_t>(delayWriteIdx)] = delL * 0.42f;
            } else {
                delayBufL[static_cast<size_t>(delayWriteIdx)] = monoIn + delL * 0.38f;
                delayBufR[static_cast<size_t>(delayWriteIdx)] = monoIn + delR * 0.38f;
            }
            if (++delayWriteIdx >= bufSize) delayWriteIdx = 0;

            const float revGain = revMix * (1.0f - revDuckAmt * duckFactor * 0.85f);
            const float delGain = delMix * (1.0f - delDuckAmt * duckFactor * 0.85f);
            float wetL = revL * revGain + delL * delGain;
            float wetR = revR * revGain + delR * delGain;
            toneFilter.processStereo(wetL, wetR);
            left[i] = inL + wetL;
            right[i] = inR + wetR;
        }
    }

private:
    double sampleRate = 44100.0;
    float lastTone = -1.0f, lastTime = -1.0f;
    int lastMode = -1;
    float duckEnv = 0.0f;
    std::vector<float> combL[4], combR[4];
    int combIdxL[4]{}, combIdxR[4]{};
    float combLpL[4]{}, combLpR[4]{}, fbL[4]{}, fbR[4]{};
    std::vector<float> apL[2], apR[2];
    int apIdxL[2]{}, apIdxR[2]{};
    std::vector<float> delayBufL, delayBufR;
    int delayWriteIdx = 0;
    double delayCur = -1.0;
    BiquadFilter toneFilter;
};

} // namespace tvx
