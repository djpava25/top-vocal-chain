#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cstring>
#include "CapsulaCurves.h"

// Motor de Top Capsula
//   1. Se arma una curva en dB: color del microfono elegido (x Cantidad) - color de tu microfono (x Correccion)
//      + proximidad (graves por cercania) + corte de graves (paso alto de 12 dB/oct).
//   2. Esa curva se convierte en un filtro FIR de fase minima de 4096 puntos (metodo del cepstrum): suena como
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
    float d = measuredDb (s.mic, s.amt, f);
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
    static constexpr int order = 14, N = 1 << order, irLen = 4096, fadeLen = 512;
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
//==============================================================================
// Saturacion propia de cada microfono (la referencia es solo EQ; esto es un agregado de Top Capsula).
//  - Valvula/electronica: tanh con un poco de polarizacion (armonicos pares, calidos), sin latencia.
//    Pendiente 1 para senales chicas: el volumen no cambia.
//  - Transformador de salida: los graves (debajo de ~150 Hz) se saturan un poco mas (armonicos impares).
//  - Depende del nivel, como un microfono de verdad: casi nada bajito, mas cuando se canta fuerte.
//  - Solo se satura lo que esta por debajo de ~6 kHz (los agudos se suman intactos, la suma es exacta):
//    asi casi no hay aliasing y con la perilla en 0 sale exactamente igual.
struct SatSpec { float g, bias, trafo; };
inline SatSpec satSpec (int mic)
{
    static const SatSpec s[] {
        { 1.6f, 0.12f, 0.5f },   // Terciopelo: valvula, pares suaves
        { 1.0f, 0.03f, 1.4f },   // Estudio: transistor con transformador
        { 1.8f, 0.15f, 0.8f },   // Calido: valvula y transformador
        { 2.2f, 0.18f, 1.0f },   // Gigante: la valvula mas cargada
        { 1.4f, 0.06f, 1.6f },   // Golpe: transistor, transformador que empuja los graves
        { 1.5f, 0.10f, 0.4f },   // Seda: valvula fina
        { 0.6f, 0.00f, 0.0f },   // Brillo: moderno sin transformador, el mas limpio
        { 1.3f, 0.08f, 0.3f },   // Aire: valvula moderna
    };
    return s[std::clamp (mic, 0, numProfiles - 1)];
}
class Saturator
{
public:
    void prepare (double sr)
    {
        hpR = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * 5.0 / sr);
        lpA = (float) (1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi * 150.0 / sr));
        // paso bajo Butterworth de 2.o orden en 6 kHz (bilineal) para separar la parte que se satura
        const double w = std::tan (juce::MathConstants<double>::pi * std::min (6000.0, 0.4 * sr) / sr), k2 = w * w, q = std::sqrt (2.0);
        const double a0 = 1.0 + q * w + k2;
        b0 = (float) (k2 / a0); b1 = 2.0f * b0; b2 = b0;
        a1 = (float) (2.0 * (k2 - 1.0) / a0); a2 = (float) ((1.0 - q * w + k2) / a0);
        smoothK = (float) (1.0 - std::exp (-16.0 / (0.025 * sr)));    // ~25 ms, se actualiza cada 16 muestras
        reset();
    }
    void reset() { xp = 0; low = 0; hx = 0; hy = 0; z1 = z2 = 0; cg = tg; cb = tb; ct = tt; count = 0; update(); }
    // amount: 0 = nada, 1 = como es el microfono, 2 = el doble.
    // Los cambios (de microfono o de perilla) se deslizan en ~25 ms: sin clicks.
    void set (int mic, float amount)
    {
        const auto sp = satSpec (mic);
        tg = sp.g * 0.35f * amount; tb = amount > 1.0e-4f ? sp.bias : cb; tt = sp.trafo * 0.5f * amount;
    }
    void snap() { cg = tg; cb = tb; ct = tt; update(); }    // salta directo (al preparar o al renderizar)
    float process (float x)
    {
        if (--count <= 0)
        {
            count = 16;
            cg += smoothK * (tg - cg); cb += smoothK * (tb - cb); ct += smoothK * (tt - ct);
            if (std::abs (tg - cg) < 1.0e-6f) cg = tg;
            if (std::abs (tt - ct) < 1.0e-6f) ct = tt;
            update();
        }
        // parte de abajo de 6 kHz (la de arriba pasa intacta)
        const float lo = b0 * x + z1;
        z1 = b1 * x - a1 * lo + z2; z2 = b2 * x - a2 * lo;
        const float hi = x - lo;
        if (! on) { xp = lo; low += lpA * (lo - low); hx = hy = x; return x; }   // estado listo para encender sin clic
        // transformador: solo la parte de graves, simetrica
        low += lpA * (lo - low);
        float y = lo;
        if (t > 1.0e-4f) y += std::tanh (t * low) / t - low;
        // valvula (los armonicos de la parte de abajo de 6 kHz caen casi todos por debajo de Nyquist)
        float v = (std::tanh (g * (y + b)) - off) * norm + hi;
        xp = y;
        // sin continua
        const float o = v - hx + hpR * hy; hx = v; hy = o;
        return o;
    }

private:
    void update()
    {
        g = std::max (1.0e-4f, cg); b = cb; t = ct;
        const float th = std::tanh (g * b);
        off = th; norm = 1.0f / (g * (1.0f - th * th));
        on = cg > 1.0e-5f;
    }
    float tg = 0, tb = 0, tt = 0, cg = 0, cb = 0, ct = 0, smoothK = 0.5f; int count = 0;
    float g = 1.0f, b = 0.0f, t = 0.0f, off = 0.0f, norm = 1.0f, hpR = 0.9995f, lpA = 0.02f;
    float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float xp = 0, low = 0, hx = 0, hy = 0;
    bool on = false;
};
} // namespace cap
