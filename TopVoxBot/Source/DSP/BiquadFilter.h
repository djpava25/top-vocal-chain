#pragma once
#include <cmath>
#include <algorithm>

namespace tvx {

constexpr double kPi = 3.14159265358979323846;

class BiquadFilter {
public:
    enum class Type {
        Bypass,
        LowPass,
        HighPass,
        BandPass,
        LowShelf,
        HighShelf,
        Peaking
    };

    void reset() {
        z1L = z2L = z1R = z2R = 0.0f;
    }

    void setParameters(Type type, double sampleRate, double freqHz, double q, double gainDb = 0.0) {
        if (type == Type::Bypass || sampleRate <= 0.0) {
            b0 = 1.0f; b1 = b2 = a1 = a2 = 0.0f;
            return;
        }
        freqHz = std::clamp(freqHz, 15.0, sampleRate * 0.48);
        q = std::max(0.1, q);

        const double w0 = 2.0 * kPi * freqHz / sampleRate;
        const double cosW0 = std::cos(w0);
        const double sinW0 = std::sin(w0);
        const double alpha = sinW0 / (2.0 * q);
        const double A = std::pow(10.0, gainDb / 40.0);

        double cb0 = 1.0, cb1 = 0.0, cb2 = 0.0;
        double ca0 = 1.0, ca1 = 0.0, ca2 = 0.0;

        switch (type) {
            case Type::LowPass:
                cb0 = (1.0 - cosW0) * 0.5;
                cb1 = 1.0 - cosW0;
                cb2 = (1.0 - cosW0) * 0.5;
                ca0 = 1.0 + alpha;
                ca1 = -2.0 * cosW0;
                ca2 = 1.0 - alpha;
                break;
            case Type::HighPass:
                cb0 = (1.0 + cosW0) * 0.5;
                cb1 = -(1.0 + cosW0);
                cb2 = (1.0 + cosW0) * 0.5;
                ca0 = 1.0 + alpha;
                ca1 = -2.0 * cosW0;
                ca2 = 1.0 - alpha;
                break;
            case Type::BandPass:
                cb0 = alpha;
                cb1 = 0.0;
                cb2 = -alpha;
                ca0 = 1.0 + alpha;
                ca1 = -2.0 * cosW0;
                ca2 = 1.0 - alpha;
                break;
            case Type::LowShelf: {
                const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
                cb0 = A * ((A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha);
                cb1 = 2.0 * A * ((A - 1.0) - (A + 1.0) * cosW0);
                cb2 = A * ((A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha);
                ca0 = (A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha;
                ca1 = -2.0 * ((A - 1.0) + (A + 1.0) * cosW0);
                ca2 = (A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha;
                break;
            }
            case Type::HighShelf: {
                const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
                cb0 = A * ((A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha);
                cb1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosW0);
                cb2 = A * ((A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha);
                ca0 = (A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha;
                ca1 = 2.0 * ((A - 1.0) - (A + 1.0) * cosW0);
                ca2 = (A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha;
                break;
            }
            case Type::Peaking:
                cb0 = 1.0 + alpha * A;
                cb1 = -2.0 * cosW0;
                cb2 = 1.0 - alpha * A;
                ca0 = 1.0 + alpha / A;
                ca1 = -2.0 * cosW0;
                ca2 = 1.0 - alpha / A;
                break;
            default:
                break;
        }

        b0 = static_cast<float>(cb0 / ca0);
        b1 = static_cast<float>(cb1 / ca0);
        b2 = static_cast<float>(cb2 / ca0);
        a1 = static_cast<float>(ca1 / ca0);
        a2 = static_cast<float>(ca2 / ca0);
    }

    inline float processLeft(float x) {
        const float y = b0 * x + z1L;
        z1L = b1 * x - a1 * y + z2L;
        z2L = b2 * x - a2 * y;
        return y;
    }

    inline float processRight(float x) {
        const float y = b0 * x + z1R;
        z1R = b1 * x - a1 * y + z2R;
        z2R = b2 * x - a2 * y;
        return y;
    }

    inline void processStereo(float& l, float& r) {
        l = processLeft(l);
        r = processRight(r);
    }

private:
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1L = 0.0f, z2L = 0.0f, z1R = 0.0f, z2R = 0.0f;
};

} // namespace tvx
