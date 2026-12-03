#pragma once
#include "BiquadFilter.h"
#include <cmath>
#include <algorithm>

namespace tvx {

// Tono: HPF/LPF variables + 7 modos de color + GRAVES/MEDIOS/AGUDOS + AIRE
class ToneModule {
public:
    enum Mode {
        Modern = 0,
        Clear,
        Vintage,
        NYC,
        Shaper,
        BritClean,
        VintageTube
    };

    struct Params {
        bool enabled = true;
        int mode = Modern;
        float hpfHz = 20.0f;      // 20 Hz = bypassed
        float lpfHz = 20000.0f;   // 20000 Hz = bypassed
        float lowDb = 0.0f;       // -12 .. +12 dB
        float midDb = 0.0f;       // -12 .. +12 dB
        float highDb = 0.0f;      // -12 .. +12 dB
        float airPlus = 0.0f;     // 0 .. 100%
    };

    void prepare(double sr) {
        sampleRate = std::max(8000.0, sr);
        hpf1.reset(); hpf2.reset();
        lpf1.reset(); lpf2.reset();
        lowBand.reset();
        midBand.reset();
        highBand.reset();
        airShelf.reset();
        voicingDip.reset();
        dirty = true;
    }

    void processStereo(float* left, float* right, int numSamples, const Params& p) {
        if (!p.enabled) return;

        if (dirty || paramsChanged(p)) {
            updateFilters(p);
            lastParams = p;
            dirty = false;
        }

        const bool useHpf = p.hpfHz > 22.0f;
        const bool useLpf = p.lpfHz < 19500.0f;
        const float tubeSat = (p.mode == Vintage || p.mode == VintageTube) ? 0.16f :
                              (p.mode == NYC) ? 0.10f : 0.0f;

        for (int i = 0; i < numSamples; ++i) {
            float l = left[i];
            float r = right[i];

            if (useHpf) {
                hpf1.processStereo(l, r);
                hpf2.processStereo(l, r);
            }
            if (useLpf) {
                lpf1.processStereo(l, r);
                lpf2.processStereo(l, r);
            }

            voicingDip.processStereo(l, r);
            lowBand.processStereo(l, r);
            midBand.processStereo(l, r);
            highBand.processStereo(l, r);
            airShelf.processStereo(l, r);

            if (tubeSat > 0.0f) {
                // se divide por el drive para no subir el volumen a nivel bajo (antes Vintage sonaba ~3 dB mas fuerte)
                l = std::tanh(l * (1.0f + tubeSat)) / (1.0f + tubeSat);
                r = std::tanh(r * (1.0f + tubeSat)) / (1.0f + tubeSat);
            }

            left[i] = l;
            right[i] = r;
        }
    }

private:
    bool paramsChanged(const Params& p) const {
        return p.mode != lastParams.mode ||
               std::abs(p.hpfHz - lastParams.hpfHz) > 0.5f ||
               std::abs(p.lpfHz - lastParams.lpfHz) > 1.0f ||
               std::abs(p.lowDb - lastParams.lowDb) > 0.05f ||
               std::abs(p.midDb - lastParams.midDb) > 0.05f ||
               std::abs(p.highDb - lastParams.highDb) > 0.05f ||
               std::abs(p.airPlus - lastParams.airPlus) > 0.1f;
    }

    void updateFilters(const Params& p) {
        hpf1.setParameters(BiquadFilter::Type::HighPass, sampleRate, p.hpfHz, 0.707);
        hpf2.setParameters(BiquadFilter::Type::HighPass, sampleRate, p.hpfHz, 0.707);
        lpf1.setParameters(BiquadFilter::Type::LowPass, sampleRate, p.lpfHz, 0.707);
        lpf2.setParameters(BiquadFilter::Type::LowPass, sampleRate, p.lpfHz, 0.707);

        double lowF = 160.0, midF = 2400.0, highF = 7500.0;
        double dipF = 350.0, dipGain = 0.0;

        switch (p.mode) {
            case Modern:      lowF = 150.0; midF = 2800.0; highF = 8500.0;  dipF = 340.0; dipGain = -1.5; break;
            case Clear:       lowF = 140.0; midF = 3200.0; highF = 9500.0;  dipF = 400.0; dipGain = -2.0; break;
            case Vintage:     lowF = 180.0; midF = 1800.0; highF = 6000.0;  dipF = 500.0; dipGain = 0.5;  break;
            case NYC:         lowF = 170.0; midF = 2500.0; highF = 8000.0;  dipF = 300.0; dipGain = -1.2; break;
            case Shaper:      lowF = 130.0; midF = 2200.0; highF = 7200.0;  dipF = 450.0; dipGain = -2.5; break;
            case BritClean:   lowF = 120.0; midF = 3000.0; highF = 10000.0; dipF = 380.0; dipGain = -1.0; break;
            case VintageTube: lowF = 190.0; midF = 1600.0; highF = 5500.0;  dipF = 260.0; dipGain = 1.0;  break;
            default: break;
        }

        voicingDip.setParameters(BiquadFilter::Type::Peaking, sampleRate, dipF, 1.2, dipGain);
        lowBand.setParameters(BiquadFilter::Type::LowShelf, sampleRate, lowF, 0.707, p.lowDb);
        midBand.setParameters(BiquadFilter::Type::Peaking, sampleRate, midF, 0.9, p.midDb);
        highBand.setParameters(BiquadFilter::Type::HighShelf, sampleRate, highF, 0.707, p.highDb);

        const double airGainDb = (p.airPlus / 100.0) * 9.0;
        airShelf.setParameters(BiquadFilter::Type::HighShelf, sampleRate, 13500.0, 0.65, airGainDb);
    }

    double sampleRate = 44100.0;
    bool dirty = true;
    Params lastParams;
    BiquadFilter hpf1, hpf2, lpf1, lpf2;
    BiquadFilter voicingDip, lowBand, midBand, highBand, airShelf;
};

} // namespace tvx
