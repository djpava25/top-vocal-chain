#pragma once
#include "BiquadFilter.h"
#include <cmath>
#include <algorithm>

namespace tvx {

// Dinamica: compuerta + compresor de dos etapas (7 modos) + color + de-esser con FOCO
class DynamicsModule {
public:
    enum Mode { OptoFET = 0, VcaFET, TubeFET, Smooth, VoxBus, FET, DualStage };

    struct Params {
        bool enabled = true;
        int mode = OptoFET;
        float gateAmount = 0.0f;      // 0..100 %
        float compAmount = 35.0f;     // 0..100 %
        float compColor = 100.0f;     // 0..200 % (100 % = color normal del modo)
        float deEssAmount = 25.0f;    // 0..100 %
        float deEssFocusHz = 6500.0f; // 2500..11000 Hz
    };

    void prepare(double sr) {
        sampleRate = std::max(8000.0, sr);
        gateEnv = 0.0f;
        gateGain = 1.0f;
        compEnv1 = compEnv2 = 0.0f;
        dsEnv = 0.0f;
        lastGrDb = lastDsDb = 0.0f;
        dsSidechain.reset();
        currentFocusHz = 6500.0f;
        dsSidechain.setParameters(BiquadFilter::Type::BandPass, sampleRate, currentFocusHz, 1.8);
        // tiempos propios de la compuerta y del de-esser (antes usaba los del compresor)
        gateDetAtk = coef(0.0005); gateDetRel = coef(0.050);
        gateAtk = coef(0.003); gateRel = coef(0.140);
        dsAtk = coef(0.0005); dsRel = coef(0.060);
    }

    void processStereo(float* left, float* right, int numSamples, const Params& p) {
        if (!p.enabled) {
            lastGrDb = 0.0f;
            lastDsDb = 0.0f;
            return;
        }

        if (std::abs(p.deEssFocusHz - currentFocusHz) > 5.0f) {
            currentFocusHz = p.deEssFocusHz;
            dsSidechain.setParameters(BiquadFilter::Type::BandPass, sampleRate, currentFocusHz, 1.8);
        }

        // curvas de las dos etapas segun el modo
        float thresh1 = -24.0f, ratio1 = 3.0f, atk1Ms = 15.0f, rel1Ms = 180.0f;
        float thresh2 = -14.0f, ratio2 = 6.0f, atk2Ms = 2.0f,  rel2Ms = 60.0f;
        float satDrive = 0.15f;

        switch (p.mode) {
            case OptoFET:  thresh1 = -24.0f; ratio1 = 3.0f; atk1Ms = 18.0f; rel1Ms = 240.0f; thresh2 = -15.0f; ratio2 = 6.5f; atk2Ms = 1.5f; rel2Ms = 55.0f;  satDrive = 0.18f; break;
            case VcaFET:   thresh1 = -22.0f; ratio1 = 4.0f; atk1Ms = 6.0f;  rel1Ms = 110.0f; thresh2 = -13.0f; ratio2 = 8.0f; atk2Ms = 0.8f; rel2Ms = 45.0f;  satDrive = 0.12f; break;
            case TubeFET:  thresh1 = -26.0f; ratio1 = 2.8f; atk1Ms = 22.0f; rel1Ms = 260.0f; thresh2 = -16.0f; ratio2 = 5.5f; atk2Ms = 2.0f; rel2Ms = 70.0f;  satDrive = 0.30f; break;
            case Smooth:   thresh1 = -28.0f; ratio1 = 2.5f; atk1Ms = 12.0f; rel1Ms = 190.0f; thresh2 = -18.0f; ratio2 = 3.5f; atk2Ms = 5.0f; rel2Ms = 120.0f; satDrive = 0.08f; break;
            case VoxBus:   thresh1 = -20.0f; ratio1 = 2.2f; atk1Ms = 20.0f; rel1Ms = 150.0f; thresh2 = -12.0f; ratio2 = 3.0f; atk2Ms = 8.0f; rel2Ms = 90.0f;  satDrive = 0.14f; break;
            case FET:      thresh1 = -20.0f; ratio1 = 6.0f; atk1Ms = 0.5f;  rel1Ms = 50.0f;  thresh2 = -12.0f; ratio2 = 10.0f; atk2Ms = 0.3f; rel2Ms = 35.0f; satDrive = 0.28f; break;
            case DualStage:thresh1 = -25.0f; ratio1 = 4.5f; atk1Ms = 4.0f;  rel1Ms = 140.0f; thresh2 = -14.0f; ratio2 = 7.0f; atk2Ms = 1.0f; rel2Ms = 50.0f;  satDrive = 0.24f; break;
            default: break;
        }

        const float compNorm = std::clamp(p.compAmount / 100.0f, 0.0f, 1.0f);
        const float colorNorm = std::clamp(p.compColor / 100.0f, 0.0f, 2.0f);
        const float gateThreshDb = -70.0f + (std::clamp(p.gateAmount, 0.0f, 100.0f) / 100.0f) * 38.0f; // -70 a -32 dB
        const float dsNorm = std::clamp(p.deEssAmount / 100.0f, 0.0f, 1.0f);

        const float atk1 = coef(atk1Ms * 0.001), rel1 = coef(rel1Ms * 0.001);
        const float atk2 = coef(atk2Ms * 0.001), rel2 = coef(rel2Ms * 0.001);
        const float effThresh1 = thresh1 - compNorm * 14.0f, effThresh2 = thresh2 - compNorm * 10.0f;
        const float makeup = std::pow(10.0f, (compNorm * 6.5f) / 20.0f);
        const float drive = 1.0f + satDrive * colorNorm * (0.5f + compNorm);

        float peakGr = 0.0f, peakDs = 0.0f;

        for (int i = 0; i < numSamples; ++i) {
            float l = left[i];
            float r = right[i];

            // 1. Compuerta: el detector sigue la envolvente (antes miraba cada muestra y "tartamudeaba" en los cruces por cero)
            if (p.gateAmount > 0.5f) {
                const float lvl = std::max(std::abs(l), std::abs(r));
                const float gc = (lvl > gateEnv) ? gateDetAtk : gateDetRel;
                gateEnv = gc * gateEnv + (1.0f - gc) * lvl;
                const float levelDb = 20.0f * std::log10(gateEnv + 1e-9f);
                const float targetGate = (levelDb >= gateThreshDb)
                    ? 1.0f
                    : std::pow(10.0f, std::max(-48.0f, (levelDb - gateThreshDb) * 1.5f) / 20.0f);
                const float coeff = (targetGate > gateGain) ? gateAtk : gateRel;
                gateGain = coeff * gateGain + (1.0f - coeff) * targetGate;
                l *= gateGain;
                r *= gateGain;
            } else {
                gateGain = 1.0f;
            }

            // 2. Compresor de dos etapas
            if (compNorm > 0.001f) {
                const float inLevel = 0.5f * (std::abs(l) + std::abs(r)) + 1e-9f;
                const float c1 = (inLevel > compEnv1) ? atk1 : rel1;
                compEnv1 = c1 * compEnv1 + (1.0f - c1) * inLevel;
                const float db1 = 20.0f * std::log10(compEnv1 + 1e-9f);
                const float gr1Db = db1 > effThresh1 ? (db1 - effThresh1) * (1.0f - 1.0f / ratio1) : 0.0f;
                const float g1 = std::pow(10.0f, -gr1Db / 20.0f);
                l *= g1;
                r *= g1;

                const float post1 = 0.5f * (std::abs(l) + std::abs(r)) + 1e-9f;
                const float c2 = (post1 > compEnv2) ? atk2 : rel2;
                compEnv2 = c2 * compEnv2 + (1.0f - c2) * post1;
                const float db2 = 20.0f * std::log10(compEnv2 + 1e-9f);
                const float gr2Db = db2 > effThresh2 ? (db2 - effThresh2) * (1.0f - 1.0f / ratio2) : 0.0f;
                const float g2 = std::pow(10.0f, -gr2Db / 20.0f) * makeup;
                l *= g2;
                r *= g2;

                peakGr = std::max(peakGr, gr1Db + gr2Db);

                // COLOR: saturacion suave. Se divide por el drive (no por tanh(drive)) para que a nivel bajo no
                // suba el volumen: antes el COLOR y cada modo cambiaban el volumen hasta +3 dB.
                if (drive > 1.02f) {
                    l = std::tanh(l * drive) / drive;
                    r = std::tanh(r * drive) / drive;
                }
            }

            // 3. De-esser con FOCO (banda separada, tiempos propios)
            if (dsNorm > 0.001f) {
                const float scL = dsSidechain.processLeft(l);
                const float scR = dsSidechain.processRight(r);
                const float scLvl = 0.5f * (std::abs(scL) + std::abs(scR)) + 1e-9f;
                const float dsCoeff = (scLvl > dsEnv) ? dsAtk : dsRel;
                dsEnv = dsCoeff * dsEnv + (1.0f - dsCoeff) * scLvl;
                const float dsDb = 20.0f * std::log10(dsEnv + 1e-9f);
                const float dsThresh = -14.0f - dsNorm * 24.0f;
                const float dsRedDb = dsDb > dsThresh ? std::min(16.0f, (dsDb - dsThresh) * 0.75f) : 0.0f;
                peakDs = std::max(peakDs, dsRedDb);
                if (dsRedDb > 0.05f) {
                    const float atten = std::pow(10.0f, -dsRedDb / 20.0f);
                    l = (l - scL) + scL * atten;
                    r = (r - scR) + scR * atten;
                }
            }

            left[i] = l;
            right[i] = r;
        }

        lastGrDb = peakGr;
        lastDsDb = peakDs;
    }

    float getGainReductionDb() const { return lastGrDb; }
    float getDeEsserReductionDb() const { return lastDsDb; }

private:
    float coef(double seconds) const { return std::exp(-1.0f / static_cast<float>(sampleRate * std::max(1.0e-5, seconds))); }

    double sampleRate = 44100.0;
    float currentFocusHz = 6500.0f;
    float gateEnv = 0.0f, gateGain = 1.0f;
    float compEnv1 = 0.0f, compEnv2 = 0.0f;
    float dsEnv = 0.0f;
    float lastGrDb = 0.0f, lastDsDb = 0.0f;
    float gateDetAtk = 0.0f, gateDetRel = 0.0f, gateAtk = 0.0f, gateRel = 0.0f, dsAtk = 0.0f, dsRel = 0.0f;
    BiquadFilter dsSidechain;
};

} // namespace tvx
