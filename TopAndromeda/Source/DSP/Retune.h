#pragma once
#include <cmath>
#include <algorithm>

namespace toptune
{
//==============================================================================
// Curva de afinacion (diseno propio de AnalogHM).
// Separa lo que canta la persona en dos partes:
//   - el CENTRO de la nota (se mueve lento): es lo que se corrige hacia la nota correcta;
//   - la EXPRESION (vibrato, temblor natural, inflexiones rapidas): se conserva mas o menos segun la velocidad.
// Con velocidad 0 todo se aplana (efecto "autotune duro"); con 30-50 ms la nota queda afinada y el
// vibrato intacto (sonido natural). El tono detectado se interpola entre estimaciones para que la
// correccion nunca cambie a saltos (los saltos son los que suenan "digitales").
class Retune
{
public:
    struct Out { float corr = 0.0f; double period = 0.0; bool voiced = false; int note = -1; float sung = 0.0f; };

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        slowCoef = coef (0.11);       // centro de la nota: ~110 ms (debajo de la velocidad del vibrato)
        fastCoef = coef (0.015);      // cambio de nota real: el centro alcanza la nota nueva en ~15 ms
        onsetCoef = coef (0.02);      // al empezar a cantar el centro sigue la entrada ("scoop") de cerca
        onsetLen = (int) (0.08 * sr);
        setLead (leadMs);
        releaseCoef = coef (0.03);
        smoothCoef = coef (0.0015);
        reset();
    }

    void reset()
    {
        haveVoice = onset = false; unvoicedHops = 0; sinceOnset = 0;
        cur = center = glide = 0.0f; corr = corrSm = 0.0f; note = -1;
        est = slope = 0.0f; estAge = 0; hopLen = 1; lastRaw = 0.0f; pending = 0.0f; havePending = false;
    }

    // Nueva estimacion del detector de tono (llega cada pocos milisegundos)
    void estimate (bool voiced, float midi, float confidence, int samplesSinceLast) noexcept
    {
        if (voiced)
        {
            float m = midi;
            // Proteccion de octava: un salto de justo una octava con poca confianza es un error del detector
            if (haveVoice && confidence < 0.93f)
            {
                const float d = m - lastRaw;
                if (std::abs (std::abs (d) - 12.0f) < 0.6f) m -= 12.0f * (d > 0.0f ? 1.0f : -1.0f);
            }
            lastRaw = m;
            if (haveVoice && std::abs (m - est) > 1.0f && ! havePending)
            {
                // salto grande: se confirma con la siguiente estimacion (un error aislado no mueve la nota)
                pending = m; havePending = true;
                unvoicedHops = 0;
                return;
            }
            havePending = false;
            hopLen = std::max (1, samplesSinceLast);
            if (! haveVoice) { est = m; slope = 0.0f; onset = true; sinceOnset = 0; }
            else
            {
                // tendencia por muestra (para seguir el vibrato sin retraso); limitada para no exagerar
                slope = std::clamp ((m - est) / (float) hopLen, -0.0006f, 0.0006f);
                est = m;
            }
            estAge = 0;
            unvoicedHops = 0;
            haveVoice = true;
        }
        else if (haveVoice && ++unvoicedHops >= 3)
        {
            haveVoice = false;   // ~15 ms sin voz: termino la frase (evita cortes por un solo error)
            havePending = false;
        }
    }

    // Una muestra. mask = notas permitidas (12 bits); speedMs = velocidad; amount 0..1; tol en semitonos.
    template <typename NearestFn, typename AllowedFn>
    Out next (int mask, float speedMs, float amount, float tolSemis, bool on, NearestFn nearest, AllowedFn allowed) noexcept
    {
        Out o;
        if (haveVoice)
        {
            // tono actual: ultima estimacion + tendencia (como mucho un salto y medio de extrapolacion)
            // (+ adelanto fijo: el detector mide unos ms antes del punto que esta afinando el motor)
            cur = est + slope * (float) std::min (estAge + lead, 2 * hopLen + lead);
            ++estAge;

            if (onset)
            {
                center = glide = cur;
                note = nearest (cur, mask);
                onset = false;
            }
            const float diff = cur - center;
            center += diff * (sinceOnset < onsetLen ? onsetCoef : std::abs (diff) > 0.7f ? fastCoef : slowCoef);
            ++sinceOnset;

            // Cambio de nota con histeresis: la candidata tiene que estar claramente mas cerca
            const int cand = nearest (center, mask);
            if (note < 0 || ! allowed (note, mask)) note = cand;
            else if (cand != note && std::abs (center - (float) cand) < std::abs (center - (float) note) - 0.24f) note = cand;

            const float off = (float) note - center;
            const float offEff = off > 0.0f ? std::max (0.0f, off - tolSemis) : std::min (0.0f, off + tolSemis);
            const float goal = center + offEff;
            if (speedMs < 0.5f) glide = goal;
            else glide += (goal - glide) * coef (speedMs * 0.001);

            // cuanta expresion se conserva: 0 con velocidad 0 (robot), ~93 % con 40 ms (natural)
            const float keep = 1.0f - std::exp (-speedMs / 14.0f);
            const float outPitch = glide + keep * (cur - center);
            corr = on ? (outPitch - cur) * amount : 0.0f;
            corrSm += (corr - corrSm) * smoothCoef;
            o.voiced = true;
            o.period = sr / (440.0 * std::exp2 ((cur - 69.0f) / 12.0f));
            o.note = note;
            o.sung = cur;
        }
        else
        {
            corrSm += (0.0f - corrSm) * releaseCoef;
            note = -1;
        }
        o.corr = corrSm;
        return o;
    }

private:
    float coef (double seconds) const noexcept { return (float) (1.0 - std::exp (-1.0 / (std::max (1.0e-5, seconds) * sr))); }

public:
    // adelanto de la curva: el detector mide unos ms antes del punto que se esta afinando
    // (Studio ~4 ms; Live necesita mas porque su retraso es mucho menor que el del detector)
    static inline double leadMs = 4.0, leadLiveMs = 14.0;   // ajustables en el banco de pruebas
    void setLead (double ms) noexcept { lead = (int) (ms * 0.001 * sr); }
private:
    double sr = 48000.0;
    int lead = 0;
    bool haveVoice = false, onset = false, havePending = false;
    int unvoicedHops = 0, note = -1, estAge = 0, hopLen = 1, sinceOnset = 0, onsetLen = 4000;
    float cur = 0.0f, center = 0.0f, glide = 0.0f, corr = 0.0f, corrSm = 0.0f;
    float est = 0.0f, slope = 0.0f, lastRaw = 0.0f, pending = 0.0f;
    float slowCoef = 0.001f, fastCoef = 0.01f, onsetCoef = 0.01f, releaseCoef = 0.001f, smoothCoef = 0.01f;
};
} // namespace toptune
