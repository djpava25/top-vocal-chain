#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cstring>
#include "CapsulaCurves.h"

// Motor de Top Capsula
//   1. Se arma una curva en dB: color del microfono elegido (x Cantidad) - color de tu microfono (x Correccion)
//      + proximidad (graves por cercania) + corte de graves (paso alto de 12 dB/oct).
//   2. Esa curva se convierte en un filtro FIR de fase minima de 2048 puntos (metodo del cepstrum): suena como
//      un microfono de verdad (sin pre-eco) y sigue la curva con precision de una fraccion de dB.
//   3. El FIR se aplica con convolucion por particiones (FFT de 512): 256 muestras de latencia, que el host
//      compensa. Al cambiar algo, la curva nueva entra con un fundido de 256 muestras (sin clicks).
namespace cap
{
struct Settings
{
    int src = 0; float corr = 100.0f; int mic = 1; float amt = 100.0f;
    float prox = 0.0f; int cut = 0; float outDb = 0.0f; bool autoLevel = true;
    bool operator== (const Settings& o) const
    {
        return src == o.src && corr == o.corr && mic == o.mic && amt == o.amt && prox == o.prox && cut == o.cut
               && outDb == o.outDb && autoLevel == o.autoLevel;
    }
    bool operator!= (const Settings& o) const { return ! (*this == o); }
};

inline float cutHz (int i) { static const float c[] { 0.0f, 40.0f, 80.0f, 120.0f }; return c[std::clamp (i, 0, 3)]; }

// curva total en dB (sin salida ni nivelado)
inline float curveDb (const Settings& s, float f)
{
    f = std::clamp (f, 10.0f, 24000.0f);
    float d = s.amt * 0.01f * at (profile (s.mic), f);
    d += s.corr * 0.01f * correction (s.src, f);
    d += s.prox * 0.01f * 6.0f / (1.0f + (f / 180.0f) * (f / 180.0f));
    if (s.cut > 0)
    {
        const float r = cutHz (s.cut) / f;
        d += -10.0f * std::log10 (1.0f + r * r * r * r);
    }
    return d;
}
// nivelado: el promedio de la curva en la zona de la voz (150 Hz a 6 kHz) queda en 0 dB
inline float autoGainDb (const Settings& s)
{
    double acc = 0.0; const int n = 48;
    for (int i = 0; i < n; ++i) acc += curveDb (s, 150.0f * std::pow (40.0f, (float) i / (float) (n - 1)));
    return (float) (-acc / n);
}
inline float totalDb (const Settings& s, float f) { return curveDb (s, f) + s.outDb + (s.autoLevel ? autoGainDb (s) : 0.0f); }

//==============================================================================
// Disena el FIR de fase minima. No reserva memoria al usarse (se puede llamar desde el hilo de audio).
class Designer
{
public:
    static constexpr int order = 12, N = 1 << order, irLen = 2048, fadeLen = 256;
    Designer() : fft (order), a ((size_t) N), b ((size_t) N) {}

    void design (const Settings& s, double sr, float* ir)
    {
        const float g = s.outDb + (s.autoLevel ? autoGainDb (s) : 0.0f);
        const float k = std::log (10.0f) / 20.0f;
        for (int i = 0; i <= N / 2; ++i)
        {
            const float f = std::max (5.0f, (float) (i * sr / N));
            const float lm = (curveDb (s, std::min (f, 20000.0f)) + g) * k;
            a[(size_t) i] = { lm, 0.0f };
            if (i > 0 && i < N / 2) a[(size_t) (N - i)] = { lm, 0.0f };
        }
        fft.perform (a.data(), b.data(), true);                       // cepstrum real
        a[0] = { b[0].real(), 0.0f };
        for (int i = 1; i < N / 2; ++i) a[(size_t) i] = { 2.0f * b[(size_t) i].real(), 0.0f };
        a[(size_t) (N / 2)] = { b[(size_t) (N / 2)].real(), 0.0f };
        for (int i = N / 2 + 1; i < N; ++i) a[(size_t) i] = { 0.0f, 0.0f };
        fft.perform (a.data(), b.data(), false);                      // log del espectro de fase minima
        for (int i = 0; i < N; ++i)
        {
            const float m = std::exp (b[(size_t) i].real()), ph = b[(size_t) i].imag();
            a[(size_t) i] = { m * std::cos (ph), m * std::sin (ph) };
        }
        fft.perform (a.data(), b.data(), true);                       // respuesta al impulso
        for (int i = 0; i < irLen; ++i)
        {
            float w = 1.0f;
            if (i >= irLen - fadeLen) w = 0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * (float) (i - (irLen - fadeLen)) / (float) fadeLen);
            ir[i] = b[(size_t) i].real() * w;
        }
    }

private:
    juce::dsp::FFT fft;
    std::vector<juce::dsp::Complex<float>> a, b;
};

//==============================================================================
// Convolucion por particiones uniformes (superposicion y descarte). Latencia = B muestras.
class PartConv
{
public:
    static constexpr int B = 256, N = 2 * B, P = Designer::irLen / B, bins = N / 2 + 1;
    PartConv() : fft (9), work ((size_t) (2 * N)), acc ((size_t) (2 * N)), acc2 ((size_t) (2 * N)),
                 fdl ((size_t) (P * bins * 2)), prevIn ((size_t) B), curIn ((size_t) B), out ((size_t) B)
    {
        for (auto& h : H) h.assign ((size_t) (P * bins * 2), 0.0f);
    }
    void reset()
    {
        std::fill (fdl.begin(), fdl.end(), 0.0f); std::fill (prevIn.begin(), prevIn.end(), 0.0f);
        std::fill (curIn.begin(), curIn.end(), 0.0f); std::fill (out.begin(), out.end(), 0.0f);
        pos = 0; slot = 0; fading = false;
    }
    bool busy() const { return fading; }
    // carga un IR nuevo: entra en el proximo bloque con un fundido. Si es el primero, entra directo.
    void setIR (const float* ir, bool immediate)
    {
        const int dst = immediate ? active : 1 - active;
        auto& h = H[(size_t) dst];
        for (int p = 0; p < P; ++p)
        {
            std::fill (work.begin(), work.end(), 0.0f);
            std::memcpy (work.data(), ir + p * B, sizeof (float) * (size_t) B);
            fft.performRealOnlyForwardTransform (work.data(), true);
            std::memcpy (h.data() + (size_t) (p * bins * 2), work.data(), sizeof (float) * (size_t) (bins * 2));
        }
        fading = ! immediate;
    }
    float process (float x)
    {
        curIn[(size_t) pos] = x;
        const float y = out[(size_t) pos];
        if (++pos == B) { compute(); pos = 0; }
        return y;
    }

private:
    void convolve (const std::vector<float>& h, std::vector<float>& dst)
    {
        std::fill (dst.begin(), dst.end(), 0.0f);
        for (int p = 0; p < P; ++p)
        {
            const float* x = fdl.data() + (size_t) (((slot - p + P) % P) * bins * 2);
            const float* hh = h.data() + (size_t) (p * bins * 2);
            float* d = dst.data();
            for (int k = 0; k < bins; ++k)
            {
                const float xr = x[2 * k], xi = x[2 * k + 1], hr = hh[2 * k], hi = hh[2 * k + 1];
                d[2 * k] += xr * hr - xi * hi;
                d[2 * k + 1] += xr * hi + xi * hr;
            }
        }
        fft.performRealOnlyInverseTransform (dst.data());
    }
    void compute()
    {
        std::fill (work.begin(), work.end(), 0.0f);
        std::memcpy (work.data(), prevIn.data(), sizeof (float) * (size_t) B);
        std::memcpy (work.data() + B, curIn.data(), sizeof (float) * (size_t) B);
        fft.performRealOnlyForwardTransform (work.data(), true);
        std::memcpy (fdl.data() + (size_t) (slot * bins * 2), work.data(), sizeof (float) * (size_t) (bins * 2));
        convolve (H[(size_t) active], acc);
        if (fading)
        {
            convolve (H[(size_t) (1 - active)], acc2);
            for (int i = 0; i < B; ++i)
            {
                const float t = ((float) i + 0.5f) / (float) B, w = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * t);
                out[(size_t) i] = acc[(size_t) (B + i)] * (1.0f - w) + acc2[(size_t) (B + i)] * w;
            }
            active = 1 - active; fading = false;
        }
        else
            std::memcpy (out.data(), acc.data() + B, sizeof (float) * (size_t) B);
        std::swap (prevIn, curIn);
        slot = (slot + 1) % P;
    }

    juce::dsp::FFT fft;
    std::vector<float> work, acc, acc2, fdl, prevIn, curIn, out;
    std::array<std::vector<float>, 2> H;
    int pos = 0, slot = 0, active = 0;
    bool fading = false;
};
} // namespace cap
