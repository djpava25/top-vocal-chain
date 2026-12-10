#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <vector>

// Compresor optico a valvulas de Top Blue Comp.
// Calibrado con mediciones de una referencia de software que eligio el usuario (escalones de nivel,
// rafagas de 50 ms a 4 s, barridos y filtro del sidechain), en tres modos:
//  - Fixed:   detector doble (uno rapido y uno lento en paralelo) con ataque y release automaticos
//  - Fix/Man: el mismo detector, con el release a mano
//  - Manual:  detector de pico; el ataque es una espera antes de comprimir (de 4 a 62 ms) y el
//             release baja a velocidad casi constante en dB (de unos 13 ms a varios segundos)
// Curva: codo suave de unos 3 dB; el ratio actua sobre todo cuando la senal pasa unos 10 dB el threshold.
// Color: transformador muy sutil (2o armonico mas fuerte en graves), +0.3 dB en 20-30 Hz y +0.2 dB en agudos.
class TubeOptoCompressor
{
public:
    enum Select { fixedSel = 0, fixManSel = 1, manualSel = 2 };

    // valores medidos
    struct Ref
    {
        static constexpr float fixA1 = 9.68f, fixR1 = 12.11f, fixA2 = 34.26f, fixR2 = 3.69f, fixMix = 0.503f;
        static constexpr float fixOffset = -14.48f, manOffset = -12.07f, knee = 2.94f, slope = 0.548f;
        static constexpr float manDetRelease = 8.64f, releaseShape = 0.221f;
        static constexpr float fixManFast = 2.564f, fixManSlow = 306.0f;
        static constexpr float delayMs[3] { 4.05f, 22.5f, 61.9f };     // ataque Manual: rapido, centro, lento
        static constexpr float attackMs[3] { 1.0f, 11.3f, 15.4f };
        static constexpr float releaseRate[3] { 0.773f, 0.0594f, 0.0012f };   // dB/ms con 12 dB de reduccion
    };

    // posicion de la perilla (0..1) -> valor, interpolando en escala logaritmica por los tres puntos medidos
    static float knobCurve (const float (&y)[3], float p) noexcept
    {
        p = juce::jlimit (0.0f, 1.0f, p);
        const float l0 = std::log (y[0]), l1 = std::log (y[1]), l2 = std::log (y[2]);
        return std::exp (l0 * 2.0f * (p - 0.5f) * (p - 1.0f) - l1 * 4.0f * p * (p - 1.0f) + l2 * 2.0f * p * (p - 0.5f));
    }
    // tiempos aproximados para mostrar en la perilla
    static float attackDisplayMs (float a01) noexcept { return knobCurve (Ref::delayMs, a01) + knobCurve (Ref::attackMs, a01); }
    static float releaseDisplayMs (int select, float r01) noexcept
    {
        if (select == manualSel) return 10.0f / knobCurve (Ref::releaseRate, r01) * std::pow (1.2f, Ref::releaseShape);
        const float kr = std::exp (std::log (Ref::fixManFast) + juce::jlimit (0.0f, 1.0f, r01) * (std::log (Ref::fixManSlow) - std::log (Ref::fixManFast)));
        return 12.0f * kr;
    }
    // filtro del sidechain: frecuencia de corte real (2o orden) para cada posicion 60/120/180/250/500
    static float sidechainHz (int index) noexcept
    {
        static const float f[] { 0.0f, 77.1f, 114.0f, 143.3f, 172.4f, 255.0f };
        return f[juce::jlimit (0, 5, index)];
    }

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        const int cap = (int) std::ceil (sampleRate * 0.2) + 4;
        qIdx.assign ((size_t) cap, 0); qVal.assign ((size_t) cap, 0.0f);
        reset();
        lastColour = -1.0f;
        setParameters (0.0f, 2.0f, fixedSel, 0.5f, 0.5f, 1.0f);
    }
    void reset() noexcept
    {
        e1 = e2 = em = 1.0e-5f; gr = grOut = 0.0f; n = 0; qHead = qTail = 0;
        for (int c = 0; c < 2; ++c) lp[c] = env[c] = lsLp[c] = hsLp[c] = 0.0f;
    }

    // thrDb > 0.5 = threshold apagado; colour: 0..2 (1 = como la referencia)
    void setParameters (float thrDb, float ratio, int select, float attack01, float release01, float colour)
    {
        off = thrDb > 0.5f;
        sel = juce::jlimit (0, 2, select);
        const float r = juce::jlimit (2.0f, 10.0f, ratio);
        extraSlope = juce::jmax (0.0f, (1.0f - 1.0f / (1.1f * r)) - Ref::slope);
        teff = thrDb + (sel == manualSel ? Ref::manOffset : Ref::fixOffset);
        const float kr = sel == fixManSel ? std::exp (std::log (Ref::fixManFast) + juce::jlimit (0.0f, 1.0f, release01) * (std::log (Ref::fixManSlow) - std::log (Ref::fixManFast))) : 1.0f;
        ca1 = coef (Ref::fixA1); cr1 = coef (Ref::fixR1 * kr); ca2 = coef (Ref::fixA2); cr2 = coef (Ref::fixR2 * kr);
        cam = coef (0.1f); crm = coef (Ref::manDetRelease);
        delaySamples = juce::jlimit (1, (int) qIdx.size() - 2, (int) std::round (knobCurve (Ref::delayMs, attack01) * 1.0e-3 * sampleRate));
        cAtt = coef (knobCurve (Ref::attackMs, attack01));
        rate = knobCurve (Ref::releaseRate, release01) * (float) (1000.0 / sampleRate);
        if (colour != lastColour)
        {
            lastColour = colour;
            const float c = juce::jlimit (0.0f, 2.0f, colour), ce = juce::jmin (1.0f, c);
            amount = c;
            drive = juce::jmax (0.0f, c - 1.0f) * 0.25f;
            levelGain = juce::Decibels::decibelsToGain (0.11f * ce);
            const float twoPi = juce::MathConstants<float>::twoPi;
            lpK = std::exp (-twoPi * 400.0f / (float) sampleRate);
            envK = std::exp (-1.0f / (float) (sampleRate * 0.08));
            lsK = std::exp (-twoPi * 20.0f / (float) sampleRate);
            hsK = std::exp (-twoPi * 6000.0f / (float) sampleRate);
            lsAmt = 0.06f * ce; hsAmt = 0.021f * ce;
        }
    }

    // detector + curva + balistica: recibe el sidechain (ya filtrado y enlazado) y devuelve la reduccion en dB
    float detect (float sidechain) noexcept
    {
        const float x = std::abs (sidechain);
        if (off) { gr = grOut = 0.0f; e1 = e2 = em = 1.0e-5f; qHead = qTail = 0; ++n; return 0.0f; }
        float target;
        if (sel == manualSel)
        {
            em = x > em ? x + cam * (em - x) : x + crm * (em - x);
            target = curve (juce::Decibels::gainToDecibels (em + 1.0e-9f, -200.0f) - teff);
            // espera de ataque: minimo movil de la reduccion pedida (subir tarda, bajar no)
            const int cap = (int) qIdx.size();
            while (qTail != qHead && qVal[(size_t) ((qTail - 1 + cap) % cap)] >= target) qTail = (qTail - 1 + cap) % cap;
            qIdx[(size_t) qTail] = n; qVal[(size_t) qTail] = target; qTail = (qTail + 1) % cap;
            while (qIdx[(size_t) qHead] <= n - delaySamples) qHead = (qHead + 1) % cap;
            const float held = qVal[(size_t) qHead];
            if (held > gr) gr = held + cAtt * (gr - held);
            else
            {
                const float step = rate * std::pow (12.0f / juce::jmax (gr, 0.5f), Ref::releaseShape);
                gr = juce::jmax (held, gr - step);
            }
            grOut = gr;
        }
        else
        {
            e1 = x > e1 ? x + ca1 * (e1 - x) : x + cr1 * (e1 - x);
            e2 = x > e2 ? x + ca2 * (e2 - x) : x + cr2 * (e2 - x);
            const float e = Ref::fixMix * e1 + (1.0f - Ref::fixMix) * e2;
            grOut = curve (juce::Decibels::gainToDecibels (e + 1.0e-9f, -200.0f) - teff);
        }
        ++n;
        if (n > (1 << 30)) rebase();
        return grOut;
    }

    // transformador (2o y 3er armonico, mas en graves) + valvula opcional (COLOR > 100 %) + curva de frecuencia
    float colour (int channel, float x) noexcept
    {
        const int c = channel & 1;
        if (amount <= 0.0f) return x;
        lp[c] = x + lpK * (lp[c] - x);
        const float u = lp[c], au = std::abs (u);
        env[c] = au > env[c] ? au : envK * env[c];
        const float den = juce::jmax (env[c], 1.0e-4f);
        // parte fija (crece con el nivel) + parte que sigue al nivel (armonicos presentes tambien en senal baja)
        float y = x + amount * (a2 * u * u + a2n * u * u / den + a3n * u * u * u / (den * den));
        if (drive > 0.0f) y = 2.0f * tube (0.5f * y, drive);
        // curva de frecuencia: +0.3 dB en 20-30 Hz y +0.2 dB en agudos (estantes de 1er orden)
        lsLp[c] = y + lsK * (lsLp[c] - y);
        hsLp[c] = y + hsK * (hsLp[c] - y);
        y += lsAmt * lsLp[c] + hsAmt * (y - hsLp[c]);
        return y * levelGain;
    }
    float getReductionDb() const noexcept { return grOut; }

private:
    static constexpr float a2 = 1.8e-3f, a2n = 4.1e-4f, a3n = 5.8e-4f;
    float coef (float ms) const noexcept { return ms <= 0.0f ? 0.0f : (float) std::exp (-1.0 / (sampleRate * ms * 1.0e-3)); }
    float curve (float over) const noexcept
    {
        float r = Ref::slope * Ref::knee * softplus (over / Ref::knee);
        if (extraSlope > 0.0f) r += extraSlope * 3.0f * softplus ((over - 10.0f) / 3.0f);
        return r;
    }
    static float softplus (float v) noexcept { return v > 30.0f ? v : std::log1p (std::exp (v)); }
    static float tube (float x, float d) noexcept
    {
        const float k = 1.0f + d * 2.5f, bias = 0.05f * d, t0 = std::tanh (bias);
        return (std::tanh (k * x + bias) - t0) / (k * (1.0f - t0 * t0));
    }
    void rebase() noexcept
    {
        const int cap = (int) qIdx.size(), shift = n - delaySamples - 1;
        for (int i = qHead; i != qTail; i = (i + 1) % cap) qIdx[(size_t) i] -= shift;
        n -= shift;
    }

    double sampleRate = 48000.0;
    bool off = false;
    int sel = fixedSel, delaySamples = 1, n = 0, qHead = 0, qTail = 0;
    float teff = -14.48f, extraSlope = 0.0f;
    float ca1 = 0, cr1 = 0, ca2 = 0, cr2 = 0, cam = 0, crm = 0, cAtt = 0, rate = 0;
    float e1 = 1.0e-5f, e2 = 1.0e-5f, em = 1.0e-5f, gr = 0.0f, grOut = 0.0f;
    std::vector<int> qIdx;
    std::vector<float> qVal;
    float amount = 1.0f, drive = 0.0f, levelGain = 1.0f, lpK = 0.0f, envK = 0.0f, lsK = 0.0f, hsK = 0.0f, lsAmt = 0.0f, hsAmt = 0.0f, lastColour = -1.0f;
    float lp[2] {}, env[2] {}, lsLp[2] {}, hsLp[2] {};
};
