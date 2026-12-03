#pragma once
#include "BiquadFilter.h"
#include <vector>
#include <cmath>
#include <algorithm>

namespace tvx {

// Efectos: 11 modos + REALCE + ruteo creativo
class SfxModule {
public:
    enum Mode { Widener = 0, Chorus, Phaser, Amp, Telephone, Unison, TapeSat, MegaMod, AnalogPlus, TubePlus, TapePlus };

    struct Params {
        bool enabled = true;
        int mode = Widener;
        float sfxAmount = 20.0f;    // 0..100 %
        float enhancer = 25.0f;     // 0..100 %
    };

    void prepare(double sr) {
        sampleRate = std::max(8000.0, sr);
        const int modLen = static_cast<int>(sampleRate * 0.1);
        modBufL.assign(static_cast<size_t>(modLen), 0.0f);
        modBufR.assign(static_cast<size_t>(modLen), 0.0f);
        writeIdx = 0;
        lfoPhase = 0.0;
        for (auto& a : apStateL) a = 0.0f;
        for (auto& a : apStateR) a = 0.0f;
        phFbL = phFbR = 0.0f;
        telFilter.reset();
        telFilter.setParameters(BiquadFilter::Type::BandPass, sampleRate, 1450.0, 1.4);
        enhHp.reset();
        enhHp.setParameters(BiquadFilter::Type::HighPass, sampleRate, 3000.0, 0.707);
    }

    void processStereo(float* left, float* right, int numSamples, const Params& p) {
        if (!p.enabled) return;

        const float mix = std::clamp(p.sfxAmount / 100.0f, 0.0f, 1.0f);
        const float enh = std::clamp(p.enhancer / 100.0f, 0.0f, 1.0f);
        const int bufLen = static_cast<int>(modBufL.size());
        const double lfoInc = (p.mode == MegaMod ? 3.2 : (p.mode == Phaser ? 0.45 : 1.1)) / sampleRate;

        for (int i = 0; i < numSamples; ++i) {
            const float dryL = left[i];
            const float dryR = right[i];
            modBufL[static_cast<size_t>(writeIdx)] = dryL;
            modBufR[static_cast<size_t>(writeIdx)] = dryR;

            const float lfo = static_cast<float>(std::sin(2.0 * kPi * lfoPhase));
            lfoPhase += lfoInc;
            if (lfoPhase >= 1.0) lfoPhase -= 1.0;

            float fxL = dryL, fxR = dryR;
            switch (p.mode) {
                case Widener:
                case Unison: {
                    // retardos que se mueven: se leen con interpolacion (antes eran muestras enteras y sonaba con "chasquidos")
                    fxL = 0.6f * dryL + 0.55f * readMod(modBufL, sampleRate * (0.011 + 0.002 * lfo), bufLen);
                    fxR = 0.6f * dryR + 0.55f * readMod(modBufR, sampleRate * (0.017 - 0.002 * lfo), bufLen);
                    break;
                }
                case Chorus:
                case MegaMod: {
                    const double depth = (p.mode == MegaMod) ? 0.008 : 0.0035;
                    fxL = 0.5f * dryL + 0.5f * readMod(modBufL, sampleRate * (0.014 + depth * lfo), bufLen);
                    fxR = 0.5f * dryR + 0.5f * readMod(modBufR, sampleRate * (0.016 - depth * lfo), bufLen);
                    break;
                }
                case Phaser: {
                    // phaser de verdad: 4 pasa todo de 1er orden que barren entre ~200 Hz y ~3 kHz (antes era un flanger)
                    const double fc = 200.0 * std::pow(15.0, 0.5 + 0.5 * lfo), fcR = 200.0 * std::pow(15.0, 0.5 - 0.5 * lfo);
                    fxL = 0.5f * (dryL + allpassChain(dryL + 0.4f * phFbL, apStateL, apCoef(fc), phFbL));
                    fxR = 0.5f * (dryR + allpassChain(dryR + 0.4f * phFbR, apStateR, apCoef(fcR), phFbR));
                    break;
                }
                case Amp: {
                    fxL = std::tanh(dryL * 4.5f) / 4.5f * 1.6f;
                    fxR = std::tanh(dryR * 4.5f) / 4.5f * 1.6f;
                    break;
                }
                case Telephone: {
                    fxL = telFilter.processLeft(std::tanh(dryL * 2.5f) / 2.5f) * 2.0f;
                    fxR = telFilter.processRight(std::tanh(dryR * 2.5f) / 2.5f) * 2.0f;
                    break;
                }
                case TapeSat:
                case AnalogPlus:
                case TubePlus:
                case TapePlus: {
                    // saturaciones con el mismo volumen a nivel bajo (antes subian hasta +10 dB)
                    const float drive = (p.mode == TapeSat) ? 2.1f : 3.2f;
                    if (p.mode == TubePlus) {
                        const float a = 0.25f;   // valvula: un lado se aplana antes (2do armonico)
                        fxL = std::tanh(dryL * drive + a * dryL * dryL * drive) / drive;
                        fxR = std::tanh(dryR * drive + a * dryR * dryR * drive) / drive;
                    } else {
                        fxL = std::tanh(dryL * drive) / drive;
                        fxR = std::tanh(dryR * drive) / drive;
                    }
                    break;
                }
                default: break;
            }

            float outL = dryL * (1.0f - mix) + fxL * mix;
            float outR = dryR * (1.0f - mix) + fxR * mix;

            if (enh > 0.01f) {
                // REALCE: solo los agudos se saturan un poco y se suman (brillo sin subir el volumen general)
                float hl = outL, hr = outR;
                enhHp.processStereo(hl, hr);
                outL += enh * 0.6f * (std::tanh(hl * 3.0f) / 3.0f);
                outR += enh * 0.6f * (std::tanh(hr * 3.0f) / 3.0f);
            }

            left[i] = outL;
            right[i] = outR;
            if (++writeIdx >= bufLen) writeIdx = 0;
        }
    }

private:
    // lectura fraccional con interpolacion lineal
    inline float readMod(const std::vector<float>& buf, double delaySamples, int bufLen) const {
        const double d = std::clamp(delaySamples, 1.0, static_cast<double>(bufLen - 2));
        const double rp = static_cast<double>(writeIdx) - d + bufLen;
        const int i0 = static_cast<int>(rp) % bufLen, i1 = (i0 + 1) % bufLen;
        const float fr = static_cast<float>(rp - std::floor(rp));
        return buf[static_cast<size_t>(i0)] + fr * (buf[static_cast<size_t>(i1)] - buf[static_cast<size_t>(i0)]);
    }
    float apCoef(double fc) const { const double t = std::tan(kPi * std::min(fc, 0.45 * sampleRate) / sampleRate); return static_cast<float>((t - 1.0) / (t + 1.0)); }
    static float allpassChain(float x, float* st, float a, float& fbOut) {
        for (int k = 0; k < 4; ++k) { const float y = a * x + st[k]; st[k] = x - a * y; x = y; }
        fbOut = x;
        return x;
    }

    double sampleRate = 44100.0;
    double lfoPhase = 0.0;
    std::vector<float> modBufL, modBufR;
    int writeIdx = 0;
    float apStateL[4]{}, apStateR[4]{}, phFbL = 0.0f, phFbR = 0.0f;
    BiquadFilter telFilter, enhHp;
};

} // namespace tvx
