#pragma once
#include "DSP/Biquad.h"
#include <vector>
#include <cmath>
#include <algorithm>

namespace tt2
{
using tvc::Biquad;
//==============================================================================
// Detector YIN de Top Tune 2: el de Top Tune con proteccion contra el 2o y 3er armonico
// (en la vocal "a" el 3er armonico cae en el formante y a veces pasaba primero por debajo del umbral).
class PitchDetector2
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        decim = std::max (1, (int) std::round (sr / 11025.0));
        dsr = sr / decim;
        aa1.setLowPass (sr, dsr * 0.42, 0.707);
        aa2.setLowPass (sr, dsr * 0.42, 0.707);

        frameSize = (int) std::round (dsr * 0.046);           // ~46 ms
        tauMax    = (int) std::ceil (dsr / 70.0);
        tauMin    = std::max (2, (int) std::floor (dsr / 1000.0));
        hop       = std::max (8, frameSize / hopDiv);

        ring.assign ((size_t) frameSize, 0.0f);
        frame.assign ((size_t) frameSize, 0.0f);
        diff.assign ((size_t) tauMax + 2, 0.0f);
        rawd.assign ((size_t) tauMax + 2, 0.0f);
        reset();
    }

    void reset()
    {
        std::fill (ring.begin(), ring.end(), 0.0f);
        writePos = decimCounter = hopCounter = 0;
        aa1.reset(); aa2.reset();
        frequency = 0.0f; confidence = 0.0f; voiced = false;
    }

    // Devuelve true cuando hay una nueva estimacion disponible
    inline bool push (float x) noexcept
    {
        const float y = aa2.process (aa1.process (x));
        if (++decimCounter < decim) return false;
        decimCounter = 0;

        ring[(size_t) writePos] = y;
        writePos = (writePos + 1) % frameSize;

        if (++hopCounter >= hop)
        {
            hopCounter = 0;
            analyse();
            return true;
        }
        return false;
    }

    // Tracking: umbral YIN (0.05 = estricto, 0.25 = relajado)
    void setThreshold (float t) noexcept { yinThreshold = t; }
    // estimaciones mas frecuentes (llamar antes de prepare): 4 = normal, 8 = el doble de seguido
    void setHopDivision (int d) noexcept { hopDiv = std::max (1, d); }
    float getFrequency()  const noexcept { return frequency; }
    int getFrameDec() const noexcept { return frameSize; }
    int getTauMaxDec() const noexcept { return tauMax; }
    int getDecimation() const noexcept { return decim; }
    double getDecimatedRate() const noexcept { return dsr; }
    float getConfidence() const noexcept { return confidence; }
    bool  isVoiced()      const noexcept { return voiced; }

private:
    // valor minimo de la parabola que pasa por tau-1, tau, tau+1
    float interpMin (int tau) const noexcept
    {
        if (tau <= 1 || tau + 1 >= (int) diff.size()) return diff[(size_t) std::clamp (tau, 0, (int) diff.size() - 1)];
        const float s0 = diff[(size_t) tau - 1], s1 = diff[(size_t) tau], s2 = diff[(size_t) tau + 1];
        const float den = s0 - 2.0f * s1 + s2;
        if (den <= 1.0e-9f) return s1;
        return std::max (0.0f, s1 - (s2 - s0) * (s2 - s0) / (8.0f * den));
    }

    void analyse() noexcept
    {
        double energy = 0.0;
        for (int i = 0; i < frameSize; ++i)
        {
            frame[(size_t) i] = ring[(size_t) ((writePos + i) % frameSize)];
            energy += frame[(size_t) i] * frame[(size_t) i];
        }

        const float rms = (float) std::sqrt (energy / frameSize);
        if (rms < 0.00063f) { voiced = false; confidence = 0.0f; return; }   // ~ -64 dBFS

        // Quiet vowels may fall below the normal tracking floor. Demand a
        // stronger periodic match there to avoid latching onto breath noise.
        const float threshold = rms < 0.003f ? std::min (yinThreshold, 0.075f) : yinThreshold;
        const int W = frameSize - tauMax;
        diff[0] = 1.0f;
        float running = 0.0f;
        int bestTau = -1;

        for (int tau = 1; tau <= tauMax; ++tau)
        {
            float d = 0.0f;
            for (int j = 0; j < W; ++j)
            {
                const float delta = frame[(size_t) j] - frame[(size_t) (j + tau)];
                d += delta * delta;
            }
            running += d;
            rawd[(size_t) tau] = d;
            diff[(size_t) tau] = running > 0.0f ? d * (float) tau / running : 1.0f;
        }

        for (int tau = tauMin; tau < tauMax; ++tau)
        {
            if (diff[(size_t) tau] < threshold)
            {
                while (tau + 1 < tauMax && diff[(size_t) tau + 1] < diff[(size_t) tau]) ++tau;
                bestTau = tau;
                break;
            }
        }
        // Proteccion contra armonicos: con vocales de formante fuerte, el 2o o 3er armonico puede bajar del umbral
        // antes que el periodo real. Se comparan los minimos interpolados (con fraccion de muestra): en el periodo
        // real casi llega a 0; en un armonico falso queda claramente arriba.
        if (bestTau > 0)
        {
            const float d1 = interpMin (bestTau);
            if (d1 > 0.02f)
                for (int mult = 2; mult <= 3; ++mult)
                {
                    const int c = bestTau * mult;
                    if (c + 2 >= tauMax) break;
                    int m = c;
                    for (int d = -2; d <= 2; ++d) if (diff[(size_t) (c + d)] < diff[(size_t) m]) m = c + d;
                    if (interpMin (m) < 0.25f * d1)
                    {
                        while (m + 1 < tauMax && diff[(size_t) m + 1] < diff[(size_t) m]) ++m;
                        while (m - 1 > tauMin && diff[(size_t) m - 1] < diff[(size_t) m]) --m;
                        bestTau = m;
                        break;
                    }
                }
        }

        if (bestTau < 0) { voiced = false; confidence = 0.0f; return; }

        // Interpolacion parabolica para precision sub-muestra
        float betterTau = (float) bestTau;
        if (bestTau > 1 && bestTau < tauMax)
        {
            const float s0 = diff[(size_t) bestTau - 1], s1 = diff[(size_t) bestTau], s2 = diff[(size_t) bestTau + 1];
            const float denom = 2.0f * (2.0f * s1 - s2 - s0);
            if (std::abs (denom) > 1.0e-9f) betterTau += (s2 - s0) / denom;
        }

        frequency  = (float) (dsr / betterTau);
        confidence = 1.0f - diff[(size_t) bestTau];
        voiced     = frequency > 65.0f && frequency < 1100.0f;
    }

    double sr = 44100.0, dsr = 11025.0;
    int decim = 4, frameSize = 512, tauMax = 160, tauMin = 11, hop = 128;
    int writePos = 0, decimCounter = 0, hopCounter = 0;
    Biquad aa1, aa2;
    std::vector<float> ring, frame, diff, rawd;
    float frequency = 0.0f, confidence = 0.0f;
    float yinThreshold = 0.15f;
    int hopDiv = 4;
    bool voiced = false;
};

} // namespace tt2
