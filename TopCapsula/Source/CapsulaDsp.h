#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cstring>
#include "CapsulaCurves.h"

// Motor de Top Capsula 2
//   1. Se arma una curva en dB: microfono elegido (x Cantidad) - tu microfono (x Correccion) + distancia + angulo
//      + corte de graves. Todo en decibeles, con las curvas publicadas por los fabricantes.
//   2. Esa curva se convierte en un filtro FIR de fase minima (metodo del cepstrum): asi responde un microfono de
//      verdad, sin pre-eco. El calculo se reparte en pasos cortos entre bloque y bloque: sin hilos y sin tirones.
//   3. Se aplica con convolucion SIN LATENCIA: las primeras 128 muestras del filtro en directo y el resto por
//      particiones de FFT. Al cambiar algo, el filtro nuevo entra con un fundido (sin clicks).
//   4. Despues de la capsula viene la electronica: valvula o transistor y transformador, con la distorsion que
//      publica cada fabricante para su nivel maximo de presion.
namespace cap
{
struct Settings
{
    int src = 0; float corr = 100.0f; int mic = 1; float amt = 100.0f;
    int pat = 0; float dist = distRef, ang = 0.0f;
    float prox = 0.0f;                        // solo version 1
    int cut = 0; float outDb = 0.0f; bool autoLevel = true;
    int engine = 2;
    bool operator== (const Settings& o) const
    {
        auto eq = [] (float a, float b) { return juce::exactlyEqual (a, b); };
        return src == o.src && eq (corr, o.corr) && mic == o.mic && eq (amt, o.amt) && pat == o.pat && eq (dist, o.dist) && eq (ang, o.ang)
               && eq (prox, o.prox) && cut == o.cut && eq (outDb, o.outDb) && autoLevel == o.autoLevel && engine == o.engine;
    }
    bool operator!= (const Settings& o) const { return ! (*this == o); }
};

inline float cutHz (int i) { static const float c[] { 0.0f, 40.0f, 80.0f, 120.0f }; return c[std::clamp (i, 0, 3)]; }
inline float cutDb (int i, float f)
{
    if (i <= 0) return 0.0f;
    const float r = cutHz (i) / f;
    return -10.0f * std::log10 (1.0f + r * r * r * r);
}

// partes de la curva por separado (tambien las usa la ventana para dibujar)
inline float targetDb (const Settings& s, float f)     // el microfono elegido, tal como esta puesto (cantidad, patron, distancia y angulo)
{
    if (s.engine == 1) return v1::measuredDb (s.mic, s.amt, f);
    const int pat = usedPattern (s.mic, s.pat);
    return s.amt * 0.01f * micDb (s.mic, pat, f) + offAxisDb (s.mic, pat, s.ang, f)
           + proximityDb (pat, s.dist, s.ang, f) - proximityDb (real::cardioide, distRef, 0.0f, f);
}
// curva total en dB (sin salida ni nivelado)
inline float curveDb (const Settings& s, float f)
{
    f = std::clamp (f, 5.0f, 24000.0f);
    if (s.engine == 1)
        return targetDb (s, std::max (f, 10.0f)) + s.corr * 0.01f * v1::correction (s.src, std::max (f, 10.0f))
               + s.prox * 0.01f * 6.0f / (1.0f + (f / 180.0f) * (f / 180.0f)) + cutDb (s.cut, std::max (f, 10.0f));
    return detail::techo (targetDb (s, f) + s.corr * 0.01f * correctionDb (s.src, f), 12.0f, 4.0f) + cutDb (s.cut, f);
}

// nivelado: que la voz suene igual de fuerte con cualquier microfono. Se pesa cada zona segun lo que tiene una voz
// cantada (promedio largo) y lo que oye el oido (curva K), y se deja la suma en 0 dB.
inline float autoGainDb (const Settings& s)
{
    if (s.engine == 1)
    {
        double acc = 0.0; const int n = 48;
        for (int i = 0; i < n; ++i) acc += curveDb (s, 150.0f * std::pow (40.0f, (float) i / (float) (n - 1)));
        return (float) (-acc / n);
    }
    struct B { float f, db; };
    static constexpr B b[] { { 80, -19 }, { 100, -11 }, { 125, -5 }, { 160, -2.5f }, { 200, 0 }, { 250, 0 }, { 315, -1 }, { 400, -1 }, { 500, -1 },
                             { 630, -3 }, { 800, -6 }, { 1000, -7.5f }, { 1250, -8 }, { 1600, -9 }, { 2000, -10 }, { 2500, -10.5f }, { 3150, -11 },
                             { 4000, -13 }, { 5000, -15 }, { 6300, -17 }, { 8000, -18 }, { 10000, -21 }, { 12500, -25 } };
    double a = 0.0, t = 0.0;
    for (const auto& x : b) { const double w = std::pow (10.0, 0.1 * x.db); t += w; a += w * std::pow (10.0, 0.1 * (double) curveDb (s, x.f)); }
    return (float) std::clamp (-10.0 * std::log10 (a / t), -14.0, 14.0);
}
inline float totalDb (const Settings& s, float f) { return curveDb (s, f) + s.outDb + (s.autoLevel ? autoGainDb (s) : 0.0f); }

//==============================================================================
// Disena el FIR de fase minima en pasos cortos (cada paso(), una fraccion de milisegundo). No reserva memoria al usarse.
class Designer
{
public:
    static constexpr int gridN = 420;
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const int extra = sr <= 50000.0 ? 0 : sr <= 100000.0 ? 1 : 2;
        N = 1 << (14 + extra); irLen = 4096 << extra;
        fft = std::make_unique<juce::dsp::FFT> (14 + extra);
        a.assign ((size_t) N, {}); b.assign ((size_t) N, {}); out.assign ((size_t) irLen, 0.0f);
        pos.resize ((size_t) (N / 2 + 1));
        for (int i = 0; i <= N / 2; ++i)      // donde cae cada bin en la rejilla logaritmica
        {
            const double f = std::clamp ((double) i * sr / N, 5.0, 20000.0);
            pos[(size_t) i] = (float) (std::log (f / 5.0) / std::log (4000.0) * (gridN - 1));
        }
        state = idle;
    }
    int length() const { return irLen; }
    const float* ir() const { return out.data(); }
    bool busy() const { return state != idle; }
    void begin (const Settings& s) { set = s; state = 0; }
    // hace el siguiente paso; true cuando el filtro ya esta listo en ir()
    bool step()
    {
        using C = juce::dsp::Complex<float>;
        const int H = N / 2;
        switch (state)
        {
            case 0:
            {
                const float g = set.outDb + (set.autoLevel ? autoGainDb (set) : 0.0f), k = std::log (10.0f) / 20.0f;
                for (int i = 0; i < gridN; ++i) grid[(size_t) i] = (curveDb (set, 5.0f * std::pow (4000.0f, (float) i / (float) (gridN - 1))) + g) * k;
                break;
            }
            case 1:
                for (int i = 0; i <= H; ++i)
                {
                    const float p = pos[(size_t) i]; const int j = std::min ((int) p, gridN - 2);
                    const float v = grid[(size_t) j] + (grid[(size_t) j + 1] - grid[(size_t) j]) * (p - (float) j);
                    a[(size_t) i] = { v, 0.0f }; if (i > 0 && i < H) a[(size_t) (N - i)] = { v, 0.0f };
                }
                break;
            case 2: fft->perform (a.data(), b.data(), true); break;                   // cepstrum real
            case 3:
                a[0] = { b[0].real(), 0.0f };
                for (int i = 1; i < H; ++i) a[(size_t) i] = { 2.0f * b[(size_t) i].real(), 0.0f };
                a[(size_t) H] = { b[(size_t) H].real(), 0.0f };
                std::fill (a.begin() + H + 1, a.end(), C {});
                break;
            case 4: fft->perform (a.data(), b.data(), false); break;                  // logaritmo del espectro de fase minima
            case 5: polar (0, H / 2); break;
            case 6: polar (H / 2, H + 1); break;
            case 7: fft->perform (a.data(), b.data(), true); break;                   // respuesta al impulso
            default:
            {
                const int fade = irLen / 8;
                for (int i = 0; i < irLen; ++i)
                {
                    const float w = i < irLen - fade ? 1.0f : 0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * (float) (i - (irLen - fade)) / (float) fade);
                    out[(size_t) i] = b[(size_t) i].real() * w;
                }
                state = idle;
                return true;
            }
        }
        ++state;
        return false;
    }
    void designNow (const Settings& s) { begin (s); while (! step()) {} }

private:
    void polar (int from, int to)
    {
        for (int i = from; i < to; ++i)
        {
            const float m = std::exp (b[(size_t) i].real()), ph = b[(size_t) i].imag(), re = m * std::cos (ph), im = m * std::sin (ph);
            a[(size_t) i] = { re, im };
            if (i > 0 && i < N / 2) a[(size_t) (N - i)] = { re, -im };
        }
    }
    static constexpr int idle = -1;
    double sr = 48000.0; int N = 0, irLen = 0, state = idle;
    Settings set;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<juce::dsp::Complex<float>> a, b;
    std::vector<float> pos, out;
    std::array<float, gridN> grid {};
};

//==============================================================================
// Convolucion estereo sin latencia: cabeza de B muestras en el tiempo y cola por particiones uniformes.
class MicConv
{
public:
    static constexpr int B = 128, F = 2 * B, bins = B + 1, fadeBlocks = 4;
    MicConv() : fft (8), work ((size_t) (2 * F)), acc ((size_t) (2 * F)), y1 ((size_t) B), y2 ((size_t) B) {}

    void prepare (int irLength)
    {
        P = irLength / B;
        for (auto& s : sets) { s.head.assign ((size_t) B, 0.0f); s.spec.assign ((size_t) (P * bins * 2), 0.0f); }
        for (auto& c : ch) { c.hist.assign ((size_t) (2 * B), 0.0f); c.fdl.assign ((size_t) (P * bins * 2), 0.0f); for (auto& t : c.tail) t.assign ((size_t) B, 0.0f); }
        pos = slot = 0; fadeLeft = 0; ready = false; active = 0;
    }
    // vacia la historia (al empezar o al saltar en la linea de tiempo)
    void reset()
    {
        for (auto& c : ch) { zero (c.hist); zero (c.fdl); for (auto& t : c.tail) zero (t); }
        pos = slot = 0; if (fadeLeft > 0 || ready) { active = 1 - active; } fadeLeft = 0; ready = false;
    }
    bool canLoad() const { return ! ready && fadeLeft == 0; }
    void load (const float* ir, bool now)                 // now: entra directo; si no, con un fundido
    {
        auto& s = sets[(size_t) (now ? active : 1 - active)];
        std::memcpy (s.head.data(), ir, sizeof (float) * (size_t) B);
        for (int p = 1; p < P; ++p)
        {
            zero (work); std::memcpy (work.data(), ir + p * B, sizeof (float) * (size_t) B);
            fft.performRealOnlyForwardTransform (work.data(), true);
            std::memcpy (s.spec.data() + (size_t) (p * bins * 2), work.data(), sizeof (float) * (size_t) (bins * 2));
        }
        ready = ! now;
    }
    void process (float* const* data, int numCh, int n)
    {
        for (int i = 0; i < n;)
        {
            const int m = std::min (n - i, B - pos);
            for (int c = 0; c < numCh; ++c)
            {
                auto& k = ch[(size_t) c]; float* d = data[c] + i;
                std::memcpy (k.hist.data() + B + pos, d, sizeof (float) * (size_t) m);
                run (k, active, 0, y1.data(), m);
                if (fadeLeft > 0)
                {
                    run (k, 1 - active, 1, y2.data(), m);
                    const float t0 = (float) ((fadeBlocks - fadeLeft) * B + pos), inv = 1.0f / (float) (fadeBlocks * B);
                    for (int j = 0; j < m; ++j) { const float t = (t0 + (float) j + 0.5f) * inv, w = t * t * (3.0f - 2.0f * t); d[j] = y1[(size_t) j] + (y2[(size_t) j] - y1[(size_t) j]) * w; }
                }
                else std::memcpy (d, y1.data(), sizeof (float) * (size_t) m);
            }
            pos += m; i += m;
            if (pos == B) { boundary (numCh); pos = 0; }
        }
    }

private:
    struct Set { std::vector<float> head, spec; };
    struct Ch { std::vector<float> hist, fdl; std::array<std::vector<float>, 2> tail; };
    static void zero (std::vector<float>& v) { std::fill (v.begin(), v.end(), 0.0f); }

    void run (Ch& k, int set, int t, float* y, int m)
    {
        std::memcpy (y, k.tail[(size_t) t].data() + pos, sizeof (float) * (size_t) m);
        const float* x = k.hist.data() + B + pos; const float* h = sets[(size_t) set].head.data();
        for (int j = 0; j < B; ++j) juce::FloatVectorOperations::addWithMultiply (y, x - j, h[j], m);
    }
    void tailOf (const Ch& k, int set, std::vector<float>& dst)
    {
        zero (acc);
        const float* spec = sets[(size_t) set].spec.data(); float* d = acc.data();
        for (int p = 1; p < P; ++p)
        {
            const float* x = k.fdl.data() + (size_t) (((slot - (p - 1) + P) % P) * bins * 2);
            const float* h = spec + (size_t) (p * bins * 2);
            for (int q = 0; q < bins; ++q)
            {
                const float xr = x[2 * q], xi = x[2 * q + 1], hr = h[2 * q], hi = h[2 * q + 1];
                d[2 * q] += xr * hr - xi * hi; d[2 * q + 1] += xr * hi + xi * hr;
            }
        }
        fft.performRealOnlyInverseTransform (acc.data());
        std::memcpy (dst.data(), acc.data() + B, sizeof (float) * (size_t) B);
    }
    void boundary (int numCh)      // se completo un bloque: entra al historial de frecuencia y se calcula la cola del siguiente
    {
        if (fadeLeft > 0 && --fadeLeft == 0) active = 1 - active;
        if (ready && fadeLeft == 0) { ready = false; fadeLeft = fadeBlocks; }
        slot = (slot + 1) % P;
        for (int c = 0; c < numCh; ++c)
        {
            auto& k = ch[(size_t) c];
            zero (work); std::memcpy (work.data(), k.hist.data(), sizeof (float) * (size_t) (2 * B));
            fft.performRealOnlyForwardTransform (work.data(), true);
            std::memcpy (k.fdl.data() + (size_t) (slot * bins * 2), work.data(), sizeof (float) * (size_t) (bins * 2));
            tailOf (k, active, k.tail[0]);
            if (fadeLeft > 0) tailOf (k, 1 - active, k.tail[1]);
            std::memcpy (k.hist.data(), k.hist.data() + B, sizeof (float) * (size_t) B);
        }
    }

    juce::dsp::FFT fft;
    std::vector<float> work, acc, y1, y2;
    std::array<Set, 2> sets; std::array<Ch, 2> ch;
    int P = 1, pos = 0, slot = 0, active = 0, fadeLeft = 0;
    bool ready = false;
};

//==============================================================================
// Electronica del microfono (despues de la capsula).
//  - Etapa de valvula o transistor: distorsion suave con sus armonicos pares (h2) e impares (h3).
//  - Transformador de salida: su nucleo se satura con los graves (depende de voltaje / frecuencia), no con los agudos.
// Los valores salen del nivel maximo que publica cada fabricante, contando 0 dBFS como 120 dB SPL (una voz fuerte
// de cerca llega a 110-115). Un microfono de verdad distorsiona poco: por eso a 100 % es sutil, y de 100 a 200 % se le
// va subiendo la presion hasta +18 dB, como cantarle encima.
//   h2, h3: razon del 2.o y 3.er armonico con una onda de 0 dBFS. tr: 3.er armonico del transformador a 50 Hz y 0 dBFS.
struct ElecSpec { float h2, h3, tr; };
inline ElecSpec elecSpec (int mic)
{
    static constexpr ElecSpec e[] {
        { 0.0028f, 0.0004f, 0.004f },     // Terciopelo: 0.5 % a 125 dB
        { 0.0055f, 0.0050f, 0.012f },     // Estudio:    0.5 % a 117 dB (transistor y transformador)
        { 0.0100f, 0.0012f, 0.014f },     // Calido:     0.5 % a 114 dB, "caracteristica de valvula": crece igual que el nivel
        { 0.0044f, 0.0006f, 0.0050f },    // Gigante:    1 % a 127 dB (hoja de la reedicion actual de su fabricante); transformador grande
        { 0.0007f, 0.00002f, 0.003f },    // Golpe:      0.5 % a 137 dB
        { 0.0080f, 0.0010f, 0.007f },     // Seda:       valvula fina, tope 128 dB
        { 0.0f,    0.0f,    0.0f },       // Brillo:     0.5 % a 140 dB: a estos niveles no colorea nada
        { 0.0028f, 0.0003f, 0.003f },     // Aire:       1 % a 131 dB
        { 0.0100f, 0.0012f, 0.055f },     // Fuego:      1 % cerca de 120 dB, y en 50 Hz cinco veces mas (transformador chico), como en una medicion publicada
    };
    return e[std::clamp (mic, 0, numProfiles - 1)];
}
inline float elecDrive (float knob)       // 0..200 % -> cuanta presion le llega
{
    const float k = std::clamp (knob, 0.0f, 200.0f) * 0.01f;
    return k <= 1.0f ? k : std::pow (10.0f, (k - 1.0f) * 18.0f / 20.0f);
}
class Electronics
{
public:
    void prepare (double sr)
    {
        const double pi = juce::MathConstants<double>::pi;
        hpR = (float) std::exp (-2.0 * pi * 4.0 / sr);
        pole = std::exp (-2.0 * pi * 6.0 / sr); inK = 2.0 * pi * 50.0 / sr; outK = 1.0 / inK;
        // paso bajo de 2.o orden en 6.5 kHz: solo esa parte pasa por la etapa que distorsiona; lo de arriba se suma intacto.
        // Asi el 2.o y el 3.er armonico caen por debajo de Nyquist y no hay aliasing, sin sobremuestreo ni latencia.
        const double w = std::tan (pi * std::min (6500.0, 0.4 * sr) / sr), k2 = w * w, q = std::sqrt (2.0), a0 = 1.0 + q * w + k2;
        b0 = (float) (k2 / a0); a1 = (float) (2.0 * (k2 - 1.0) / a0); a2 = (float) ((1.0 - q * w + k2) / a0);
        smoothK = (float) (1.0 - std::exp (-16.0 / (0.03 * sr))); mixStep = (float) (1.0 / (0.02 * sr));
        reset();
    }
    void reset() { z1 = z2 = hx = hy = 0.0f; phi = bl = 0.0; count = 0; clean = true; }
    void set (int mic, float knob)
    {
        const auto e = elecSpec (mic); const float d = elecDrive (knob);
        on = d > 1.0e-4f && (e.h2 > 0.0f || e.tr > 0.0f);
        if (! on) return;                      // se apaga con un fundido y conserva sus valores mientras tanto
        // tanh(g(x+b)): h3 = (1-3t^2) g^2 / 12, h2 = t g / 2  (t = tanh(g b)), con x de amplitud 1
        const float g = std::sqrt (12.0f * e.h3), t = std::clamp (2.0f * e.h2 / g, 0.0f, 0.5f);
        tg = g / std::sqrt (1.0f - 3.0f * t * t) * d; tb = t; tc = std::sqrt (4.0f * e.tr) * d;
    }
    void snap() { cg = tg; cb = tb; cc = tc; dg = db = dc = 0.0f; mix = on ? 1.0f : 0.0f; }
    void process (float* d, int n)
    {
        if (! on && mix <= 0.0f) { if (! clean) reset(); return; }     // apagada: la senal pasa identica
        clean = false;
        const float goal = on ? 1.0f : 0.0f;
        for (int i = 0; i < n; ++i)
        {
            if (--count <= 0) { count = tramo; dg = paso (cg, tg); db = paso (cb, tb); dc = paso (cc, tc); }
            cg += dg; cb += db; cc += dc;
            const float x = d[i];
            const float lo = b0 * x + z1; z1 = 2.0f * b0 * x - a1 * lo + z2; z2 = b0 * x - a2 * lo;
            // tanh con polarizacion, normalizada a pendiente 1: tanh(gx + b') = (tanh gx + t) / (1 + t tanh gx)
            const float th = std::tanh (cg * lo);
            const float v = ((th + cb) / (1.0f + cb * th) - cb) / (cg * (1.0f - cb * cb)) + (x - lo);
            // transformador: flujo = integral de la senal; el nucleo lo aplasta; la salida es su derivada
            phi = pole * phi + inK * (double) v;
            const double bn = std::tanh ((double) cc * phi) / (double) cc;
            const float y = (float) ((bn - pole * bl) * outK); bl = bn;
            const float o = y - hx + hpR * hy; hx = y; hy = o;              // sin continua
            mix += std::clamp (goal - mix, -mixStep, mixStep);
            d[i] = x + (o - x) * mix * mix * (3.0f - 2.0f * mix);
        }
    }

private:
    static constexpr int tramo = 16;       // los valores se deslizan en rectas cortas hacia su meta (~30 ms): sin escalones
    float paso (float c, float t) const { return (t - c) * smoothK / (float) tramo; }
    float tg = 0.1f, tb = 0, tc = 0.1f, cg = 0.1f, cb = 0, cc = 0.1f, dg = 0, db = 0, dc = 0, smoothK = 0.3f, mix = 0, mixStep = 0.001f; int count = 0; bool on = false, clean = true;
    double pole = 0.999, inK = 0.0065, outK = 150.0, phi = 0, bl = 0;
    float hpR = 0.9995f, b0 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0, hx = 0, hy = 0;
};

//==============================================================================
// Saturacion de la version 1 (solo proyectos viejos)
namespace v1
{
struct SatSpec { float g, bias, trafo; };
inline SatSpec satSpec (int mic)
{
    static constexpr SatSpec s[] { { 1.6f, 0.12f, 0.5f }, { 1.0f, 0.03f, 1.4f }, { 1.8f, 0.15f, 0.8f }, { 2.2f, 0.18f, 1.0f },
                                   { 1.4f, 0.06f, 1.6f }, { 1.5f, 0.10f, 0.4f }, { 0.6f, 0.00f, 0.0f }, { 1.3f, 0.08f, 0.3f } };
    return s[std::clamp (mic, 0, profilesV1 - 1)];
}
class Saturator
{
public:
    void prepare (double sr)
    {
        hpR = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * 5.0 / sr);
        lpA = (float) (1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi * 150.0 / sr));
        const double w = std::tan (juce::MathConstants<double>::pi * std::min (6000.0, 0.4 * sr) / sr), k2 = w * w, q = std::sqrt (2.0);
        const double a0 = 1.0 + q * w + k2;
        b0 = (float) (k2 / a0); b1 = 2.0f * b0; b2 = b0;
        a1 = (float) (2.0 * (k2 - 1.0) / a0); a2 = (float) ((1.0 - q * w + k2) / a0);
        smoothK = (float) (1.0 - std::exp (-16.0 / (0.025 * sr)));
        reset();
    }
    void reset() { low = 0; hx = 0; hy = 0; z1 = z2 = 0; cg = tg; cb = tb; ct = tt; count = 0; update(); }
    void set (int mic, float amount)
    {
        const auto sp = satSpec (mic);
        tg = sp.g * 0.35f * amount; tb = amount > 1.0e-4f ? sp.bias : cb; tt = sp.trafo * 0.5f * amount;
    }
    void snap() { cg = tg; cb = tb; ct = tt; update(); }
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
        const float lo = b0 * x + z1;
        z1 = b1 * x - a1 * lo + z2; z2 = b2 * x - a2 * lo;
        const float hi = x - lo;
        if (! on) { low += lpA * (lo - low); hx = hy = x; return x; }
        low += lpA * (lo - low);
        float y = lo;
        if (t > 1.0e-4f) y += std::tanh (t * low) / t - low;
        const float v = (std::tanh (g * (y + b)) - off) * norm + hi;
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
    float low = 0, hx = 0, hy = 0;
    bool on = false;
};
}
} // namespace cap
