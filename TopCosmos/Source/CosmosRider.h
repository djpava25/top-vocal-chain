#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// Nivelador de voz de Top Cosmos (AnalogHM). Diseno propio:
//  - Detector: suma mono -> filtro paso alto de 120 Hz (el retumbe no mueve el nivelador) -> RMS en una ventana corta.
//  - Mira 10 ms hacia adelante: la ganancia ya esta lista cuando llega la silaba.
//  - Sabe donde esta el piso (minimos de las ultimas ~2 s) y donde esta la voz (pico reciente que cae 3 dB/s).
//    Es voz lo que pasa la SENSIBILIDAD y esta 8 dB sobre el piso (o a menos de 12 dB de la voz reciente);
//    esa decision usa un detector rapido (8 ms) para que la pausa se note enseguida.
//  - Con voz, la ganancia va hacia OBJETIVO - nivel (limitada a +-RANGO y escalada por FUERZA) con la VELOCIDAD elegida.
//  - En las pausas la ganancia se queda quieta por dentro, pero hacia afuera solo se deja lo que BAJA:
//    el nivelador nunca sube el ruido ni el aire de las pausas.
namespace cosmosrider
{
struct Settings
{
    double targetDb = -18.0;   // nivel RMS al que se lleva la voz (dBFS RMS)
    double rangeDb = 9.0;      // maximo que sube o baja
    double strength = 1.0;     // 0..1
    double sensDb = -55.0;     // por debajo de esto nunca es voz
    int speed = 1;             // 0 lenta, 1 media, 2 rapida
    bool on = true;
};

class Rider
{
public:
    void prepare (double sampleRate, int channelCount)
    {
        sr = sampleRate; channels = std::clamp (channelCount, 1, 2);
        look = std::max (1, (int) std::lround (0.010 * sr));
        for (auto& d : delay) d.assign ((size_t) look, 0.0f);
        pos = 0;
        // paso alto 120 Hz (RBJ, Q 0.707)
        {
            const double w = 2.0 * pi * 120.0 / sr, cw = std::cos (w), al = std::sin (w) / (2.0 * 0.7071067811865476);
            const double a0 = 1.0 + al;
            b0 = (1.0 + cw) / 2.0 / a0; b1 = -(1.0 + cw) / a0; b2 = b0; a1 = -2.0 * cw / a0; a2 = (1.0 - al) / a0;
        }
        z1 = z2 = 0; ms = 0; fastMs = 0; det = -120; g = 0; applied = 0; v = 0; holdLeft = 0; act = cur.on ? 1.0 : 0.0;
        floorWin = std::max (1, (int) (0.4 * sr)); winCount = 0; winMin = 1e9; mins.fill (1e9);
        voiceRef = -120; floorDb = -120; voiced = false;
        vUp = coef (0.003); fastK = coef (0.008); onsetK = coef (0.025); onsetSamples = (int) (0.080 * sr); onsetLeft = 0; vDown = coef (0.050); smoothApplied = coef (0.003); actK = coef (0.020);
        holdSamples = (int) (0.120 * sr);
        refFall = 3.0 / sr;
        set (cur, true);
    }
    int latency() const { return look; }
    void set (const Settings& s, bool force = false)
    {
        if (force || s.speed != cur.speed)
        {
            static const double win[3] { 0.080, 0.045, 0.025 }, tau[3] { 0.60, 0.25, 0.09 };
            const int sp = std::clamp (s.speed, 0, 2);
            msK = coef (win[sp]); gK = coef (tau[sp]); gDownK = coef (tau[sp] * 0.35);
        }
        cur = s;
    }
    // procesa una muestra (l y r se reemplazan por la salida retrasada `look` muestras)
    void process (float& l, float& r)
    {
        // detector
        const double x = channels > 1 ? 0.5 * ((double) l + (double) r) : (double) l;
        const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y;
        ms += (y * y - ms) * msK;
        fastMs += (y * y - fastMs) * fastK;
        det = 10.0 * std::log10 (ms + 1e-14);
        const double fastDet = 10.0 * std::log10 (fastMs + 1e-14);
        // piso: minimo de las ultimas 5 ventanas de 0.4 s
        winMin = std::min (winMin, det);
        if (++winCount >= floorWin) { winCount = 0; for (size_t k = mins.size() - 1; k > 0; --k) mins[k] = mins[k - 1]; mins[0] = winMin; winMin = 1e9; }
        double fl = winMin; for (double m : mins) fl = std::min (fl, m);
        floorDb = fl > 1e8 ? det : fl;
        // voz reciente
        voiceRef = std::max (-120.0, voiceRef - refFall);
        if (det > floorDb + 8.0 && det > cur.sensDb) voiceRef = std::max (voiceRef, det);
        const double thr = std::max (cur.sensDb, std::min (floorDb + 8.0, voiceRef - 12.0));
        voiced = fastDet > thr && det > cur.sensDb;
        if (voiced)
        {
            // frase nueva (venia de una pausa): los primeros 80 ms la ganancia se acomoda rapido, para que una
            // frase fuerte despues de una suave no salga disparada con la ganancia vieja
            if (holdLeft == 0 && v < 0.5) onsetLeft = onsetSamples;
            holdLeft = holdSamples;
            // nivel: el RMS normal, salvo que el detector rapido salte por encima (golpe o frase nueva)
            const double lvl = std::max (det, fastDet - 3.0);
            const double t = std::clamp (cur.targetDb - lvl, -cur.rangeDb, cur.rangeDb) * std::clamp (cur.strength, 0.0, 1.0);
            double k = t < g ? gDownK : gK;          // bajar es mas rapido que subir (como el ataque de un compresor)
            if (onsetLeft > 0) { --onsetLeft; k = std::max (k, onsetK); }
            g += (t - g) * k;
        }
        else if (holdLeft > 0) --holdLeft;
        const double vt = (voiced || holdLeft > 0) ? 1.0 : 0.0;
        v += (vt - v) * (vt > v ? vUp : vDown);
        act += ((cur.on ? 1.0 : 0.0) - act) * actK;
        double want = v * g + (1.0 - v) * std::min (g, 0.0);
        // guarda: la subida nunca empuja el nivel rapido mas de 6 dB sobre el OBJETIVO (arranques y gritos)
        if (want > 0.0) want = std::min (want, std::max (0.0, cur.targetDb + 6.0 - fastDet));
        want *= act;
        applied += (want - applied) * smoothApplied;
        // salida retrasada con la ganancia
        const float k = (float) std::pow (10.0, applied / 20.0);
        const size_t i = (size_t) pos;
        const float ol = delay[0][i], orr = delay[1][i];
        delay[0][i] = l; delay[1][i] = r;
        pos = (pos + 1) % look;
        l = ol * k; r = orr * k;
    }
    double gainDb() const { return applied; }
    double levelDb() const { return det; }
    double floorLevelDb() const { return floorDb; }
    bool isVoice() const { return voiced; }

private:
    static constexpr double pi = 3.14159265358979323846;
    double coef (double seconds) const { return -std::expm1 (-1.0 / (seconds * sr)); }
    double sr = 48000;
    int channels = 2, look = 480, pos = 0;
    std::array<std::vector<float>, 2> delay;
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    double ms = 0, fastMs = 0, fastK = 0, msK = 0, det = -120, g = 0, gK = 0, gDownK = 0, onsetK = 0, applied = 0, v = 0, vUp = 0, vDown = 0, smoothApplied = 0, act = 1, actK = 0;
    int holdLeft = 0, holdSamples = 4800, onsetLeft = 0, onsetSamples = 3840, floorWin = 19200, winCount = 0;
    double winMin = 1e9; std::array<double, 5> mins {};
    double voiceRef = -120, floorDb = -120, refFall = 0;
    bool voiced = false;
    Settings cur;
};
} // namespace cosmosrider
