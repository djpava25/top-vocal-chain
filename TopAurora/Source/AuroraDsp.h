#pragma once
#include <array>
#include <cmath>
#include <algorithm>

// TOP AURORA (AnalogHM): realzador dinamico multibanda. Diseno propio, en doble precision, sin latencia.
//
// Idea: la senal se reparte en cuatro bandas (graves, medios, medios altos, agudos). Cada banda tiene una
// "luz" lateral: un compresor cuya salida se SUMA (o se RESTA) a la banda. Con poco nivel la luz sale entera
// (hasta +10 dB por banda con MEZCLA al 100 %); con mucho nivel el compresor la frena y casi no suma nada.
// Por eso lo bajito se aclara y se oye mas, y lo fuerte queda igual: no se crean armonicos nuevos.
//
// Cinco modos (nombres propios de AnalogHM):
//  NOVA       las cuatro bandas suman: realza el detalle bajito (lo que otros llaman "excitar")
//  NEBULOSA   las cuatro bandas restan desde la salida (realimentacion): expansor hacia abajo que limpia
//             el ruido de fondo; es la inversa exacta de NOVA con la misma CANTIDAD y MEZCLA
//  ETER       solo medios altos y agudos suman: brillo y aire que se aplana cuando la voz sube
//  COLAPSO    compresor de una banda, 4:1, para aplastar en paralelo (baterias, salas, voces con cuerpo)
//  DESTELLO   compuerta delante de COLAPSO: sala que se corta de golpe (el sonido de bateria de los 80)
//
// CANTIDAD mueve el umbral y la ganancia automatica de salida mantiene el volumen parejo.
// FILTRO SC: el detector puede escuchar sin graves (corte de 150 Hz, 12 dB/oct) o con una inclinacion de
// +3 dB/oct (reacciona mas a los agudos). El audio no pasa por ese filtro, solo el detector.
namespace aurora
{
static constexpr double kPi = 3.14159265358979323846;
static constexpr double kMaxSide = 2.1622776601683795;   // 10^(10/20) - 1: la luz entera = +10 dB

inline double dbToLin (double d) noexcept { return std::pow (10.0, d / 20.0); }
inline double linToDb (double v) noexcept { return 20.0 * std::log10 (std::max (v, 1e-12)); }

// biquad (forma directa transpuesta II)
struct Bq
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline double process (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() noexcept { z1 = z2 = 0; }
    void setNorm (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
    { b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0; }
    void lowpass (double sr, double f, double q)
    {
        const double w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        setNorm ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highpass (double sr, double f, double q)
    {
        const double w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        setNorm ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void allpass (double sr, double f, double q)
    {
        const double w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        setNorm (1 - al, -2 * c, 1 + al, 1 + al, -2 * c, 1 - al);
    }
    // primer orden por transformada bilineal: cero en fz, polo en fp, ganancia 1 en continua
    void zeroPole (double sr, double fz, double fp)
    {
        const double wz = std::tan (kPi * fz / sr), wp = std::tan (kPi * fp / sr);
        // H(s) = (s/wz + 1) / (s/wp + 1); s = (1 - z^-1) / (1 + z^-1)
        const double nb0 = 1.0 / wz + 1.0, nb1 = 1.0 - 1.0 / wz;
        const double na0 = 1.0 / wp + 1.0, na1 = 1.0 - 1.0 / wp;
        b0 = nb0 / na0; b1 = nb1 / na0; b2 = 0; a1 = na1 / na0; a2 = 0;
    }
    double magAt (double sr, double f) const
    {
        const double w = 2 * kPi * f / sr;
        const double nr = b0 + b1 * std::cos (w) + b2 * std::cos (2 * w), ni = -(b1 * std::sin (w) + b2 * std::sin (2 * w));
        const double dr = 1 + a1 * std::cos (w) + a2 * std::cos (2 * w), di = -(a1 * std::sin (w) + a2 * std::sin (2 * w));
        return std::sqrt ((nr * nr + ni * ni) / (dr * dr + di * di));
    }
};

// Linkwitz-Riley de 4o orden (dos Butterworth en serie): las bandas suman plano
struct LR4
{
    Bq lp1, lp2, hp1, hp2;
    void set (double sr, double f)
    {
        const double q = 0.7071067811865476;
        lp1.lowpass (sr, f, q); lp2 = lp1; hp1.highpass (sr, f, q); hp2 = hp1;
    }
    void reset() { lp1.reset(); lp2.reset(); hp1.reset(); hp2.reset(); }
    inline void split (double x, double& lo, double& hi) noexcept
    {
        lo = lp2.process (lp1.process (x));
        hi = hp2.process (hp1.process (x));
    }
};

// reparto en 4 bandas que suman plano (con pasa-todos de compensacion)
struct Split4
{
    static constexpr double f1 = 120.0, f2 = 3000.0, f3 = 9000.0;
    LR4 mid, low, high;
    Bq apLow, apHigh;      // la rama de graves pasa por el pasa-todos de f3 y la de agudos por el de f1
    void prepare (double sr)
    {
        mid.set (sr, f2); low.set (sr, f1); high.set (sr, f3);
        apLow.allpass (sr, f3, 0.7071067811865476);
        apHigh.allpass (sr, f1, 0.7071067811865476);
        reset();
    }
    void reset() { mid.reset(); low.reset(); high.reset(); apLow.reset(); apHigh.reset(); }
    inline void process (double x, double* b) noexcept
    {
        double lo, hi;
        mid.split (x, lo, hi);
        lo = apLow.process (lo);
        hi = apHigh.process (hi);
        low.split (lo, b[0], b[1]);
        high.split (hi, b[2], b[3]);
    }
};

// filtro del detector: 0 apagado, 1 corte de graves 150 Hz 12 dB/oct, 2 inclinacion +3 dB/oct (pivote en 1 kHz)
struct ScFilter
{
    int mode = 0;
    Bq hp;
    std::array<Bq, 6> tilt;
    double tiltNorm = 1.0;
    void prepare (double sr)
    {
        hp.highpass (sr, 150.0, 0.7071067811865476);
        // ceros y polos alternados cada media decada: +10 dB por decada en promedio (= +3 dB por octava)
        const double z[6] { 10.0, 31.6, 100.0, 316.0, 1000.0, 3162.0 };
        for (size_t i = 0; i < tilt.size(); ++i) tilt[i].zeroPole (sr, z[i], std::min (z[i] * 1.7783, sr * 0.45));
        double m = 1.0;
        for (auto& t : tilt) m *= t.magAt (sr, 1000.0);
        tiltNorm = 1.0 / m;
        reset();
    }
    void reset() { hp.reset(); for (auto& t : tilt) t.reset(); }
    inline double process (double x) noexcept
    {
        if (mode == 1) return hp.process (x);
        if (mode == 2) { double y = x * tiltNorm; for (auto& t : tilt) y = t.process (y); return y; }
        return x;
    }
    double response (double sr, double f) const
    {
        if (mode == 1) { const double m = hp.magAt (sr, f); return m; }
        if (mode == 2) { double m = tiltNorm; for (auto& t : tilt) m *= t.magAt (sr, f); return m; }
        return 1.0;
    }
};

// ley del compresor: devuelve la ganancia (lineal, <= 1) para un nivel de envolvente 'envDb' y umbral 'thDb'
// ratio: 0 = 4:1 fijo; 1 = variable (4:1 al pasar el umbral, sube hasta casi limitador con 12 dB de mas)
inline double compGainDb (double envDb, double thDb, int ratioMode, bool softKnee) noexcept
{
    // ratio: 0 = 4:1 fijo; 1 = variable: 4:1 justo al pasar el umbral y sube con el nivel (r = 4 + 0.9 * o^2,
    // o = dB sobre el umbral): ~12:1 con 3 dB de mas, ~60:1 con 8 dB, casi limitador despues
    const double knee = softKnee ? 12.0 : 2.0, h = knee * 0.5;
    const double over = envDb - thDb;
    if (over <= -h) return 0.0;
    if (over < h) { const double t = over + h; return -0.75 * t * t / (2.0 * knee); }
    const double gk = -0.75 * knee / 2.0;                       // ganancia al final de la rodilla
    if (ratioMode == 0) return gk - 0.75 * (over - h);
    // integral cerrada de (1 - 1/(4 + 0.9 u^2)) du
    auto F = [] (double u) { return u - std::atan (u * 0.4743416490252569) / 1.8973665961010275; };
    return gk - (F (over) - F (h));
}

struct Settings
{
    int mode = 0;            // 0 NOVA, 1 NEBULOSA, 2 ETER, 3 COLAPSO, 4 DESTELLO
    double amount = 5.0;     // 0..10
    double mix = 1.0;        // 0..1
    double margin = 0.0;     // dB: + mas sutil, - mas extremo
    double releaseMs = 120.0;
    double outDb = 0.0;
    int sc = 0;              // 0 apagado, 1 corte de graves, 2 inclinacion
    int ratio = 1;           // 0 4:1, 1 variable (por defecto)
    bool softKnee = true;
    bool link = true;
};

// umbral (dBFS de la envolvente) segun el modo, la CANTIDAD y el MARGEN
inline double thresholdDb (const Settings& s) noexcept
{
    const double a = std::clamp (s.amount / 10.0, 0.0, 1.0);
    if (s.mode <= 2) return -72.0 + 32.0 * a + s.margin;      // mas cantidad = mas detalle bajo el umbral = mas efecto
    return -6.0 - 30.0 * a + s.margin;                        // compresores: mas cantidad = umbral mas bajo
}
inline double gateThresholdDb (const Settings& s) noexcept
{
    const double a = std::clamp (s.amount / 10.0, 0.0, 1.0);
    return -62.0 + 38.0 * a;                                  // DESTELLO: mas cantidad = la sala se corta antes
}

// luz lateral de una banda (fraccion de la luz entera) para una envolvente dada
inline double sideFrac (double envDb, double thDb, int ratioMode, bool softKnee) noexcept
{
    return dbToLin (compGainDb (envDb, thDb, ratioMode, softKnee));
}

// ganancia automatica de salida: compensa lo que el proceso cambia a un nivel de referencia de musica
// (bandas a -26 dBFS de envolvente, que es una mezcla tipica a -18 dBFS RMS repartida en 4 bandas)
inline double autoGainDb (const Settings& s) noexcept
{
    const double th = thresholdDb (s);
    if (s.mode <= 2)
    {
        const double refDb = -26.0;
        const double f = sideFrac (refDb, th, s.ratio, s.softKnee) * kMaxSide * s.mix;
        const double boost = linToDb (1.0 + f);
        const double w = s.mode == 2 ? 0.35 : 0.8;          // ETER: solo agudos, compensa menos
        return s.mode == 1 ? +w * boost : -w * boost;
    }
    // COLAPSO / DESTELLO: devuelve 80 % de la reduccion que tendria un pico tipico de -10 dBFS (solo la parte comprimida)
    const double gr = -compGainDb (-10.0, th, s.ratio, s.softKnee);
    const double wet = s.mix;
    const double compOut = dbToLin (-gr);
    const double total = (1.0 - wet) + wet * compOut;          // nivel de la mezcla sin compensar
    return std::min (24.0, -0.8 * linToDb (total));
}

// detector de picos con ataque rapido y liberacion ajustable
struct Env
{
    double v = 0, att = 0, rel = 0;
    void set (double sr, double attMs, double relMs)
    {
        att = 1.0 - std::exp (-1.0 / (attMs * 0.001 * sr));
        rel = 1.0 - std::exp (-1.0 / (relMs * 0.001 * sr));
    }
    inline double process (double x) noexcept
    {
        const double a = std::abs (x);
        v += (a - v) * (a > v ? att : rel);
        return v;
    }
};

class Enhancer
{
public:
    void prepare (double sampleRate, int numChannels)
    {
        sr = sampleRate; chans = std::clamp (numChannels, 1, 2);
        for (int c = 0; c < 2; ++c)
        {
            audio[c].prepare (sr); det[c].prepare (sr); sc[c].prepare (sr);
            for (auto& e : bandEnv[c]) e.v = 0;
            fullEnv[c].v = 0; gateEnv[c].v = 0; gate[c] = 0; hold[c] = 0;
            for (auto& y : prevOut[c]) y = 0;
        }
        set (cur, true);
    }

    void set (const Settings& s, bool force = false)
    {
        const bool changedTimes = force || s.releaseMs != cur.releaseMs || s.softKnee != cur.softKnee;
        if (force || s.sc != cur.sc) for (auto& f : sc) { f.mode = s.sc; f.reset(); }
        cur = s;
        if (changedTimes)
        {
            const double att = s.softKnee ? 4.0 : 0.6;
            for (int c = 0; c < 2; ++c)
            {
                for (auto& e : bandEnv[c]) e.set (sr, att, s.releaseMs);
                fullEnv[c].set (sr, att, s.releaseMs);
                gateEnv[c].set (sr, 0.3, 30.0);
            }
            gateOpen = 1.0 - std::exp (-1.0 / (0.0004 * sr));
            gateClose = 1.0 - std::exp (-1.0 / (std::max (5.0, s.releaseMs * 0.5) * 0.001 * sr));
            holdSamples = (int) (0.012 * sr);
        }
        thDb = thresholdDb (s);
        gateDb = gateThresholdDb (s);
        // NEBULOSA pone su compensacion a la ENTRADA: asi deshace exactamente la de NOVA antes de decodificar
        const double ag = autoGainDb (s);
        inGain = s.mode == 1 ? dbToLin (ag) : 1.0;
        outGain = dbToLin (s.outDb + (s.mode == 1 ? 0.0 : ag));
    }

    // procesa una muestra de cada canal (v[0], v[1]) en su lugar
    inline void process (double* v) noexcept
    {
        double peakGr = 0, inPk = 0;
        if (cur.mode <= 2)
        {
            double bands[2][4], dbands[2][4], env[2][4];
            for (int c = 0; c < chans; ++c)
            {
                v[c] *= inGain;
                inPk = std::max (inPk, std::abs (v[c]));
                audio[c].process (v[c], bands[c]);
                if (cur.mode == 1) continue;   // NEBULOSA detecta en la salida (realimentacion)
                if (cur.sc == 0) for (int b = 0; b < 4; ++b) dbands[c][b] = bands[c][b];
                else det[c].process (sc[c].process (v[c]), dbands[c]);
                for (int b = 0; b < 4; ++b) env[c][b] = bandEnv[c][b].process (dbands[c][b]);
            }
            if (cur.mode == 1)
            {
                // salida = banda / (1 + luz(salida)); la luz se mide sobre la salida anterior (como el equipo de cinta)
                for (int c = 0; c < chans; ++c)
                    for (int b = 0; b < 4; ++b)
                        env[c][b] = bandEnv[c][b].process (cur.sc == 0 ? prevOut[c][b] : scPrev[c][b]);
                if (cur.link && chans == 2) for (int b = 0; b < 4; ++b) env[0][b] = env[1][b] = std::max (env[0][b], env[1][b]);
                for (int c = 0; c < chans; ++c)
                {
                    double y = 0;
                    for (int b = 0; b < 4; ++b)
                    {
                        const double fr = sideFrac (linToDb (env[c][b]), thDb, cur.ratio, cur.softKnee);
                        const double k = 1.0 + cur.mix * kMaxSide * fr;
                        const double yb = bands[c][b] / k;
                        prevOut[c][b] = yb;
                        peakGr = std::max (peakGr, linToDb (k));        // cuanto baja esta banda
                        y += yb;
                    }
                    if (cur.sc != 0)
                    {
                        double tmp[4]; det[c].process (sc[c].process (y), tmp);
                        for (int b = 0; b < 4; ++b) scPrev[c][b] = tmp[b];
                    }
                    v[c] = y * outGain;
                }
            }
            else
            {
                if (cur.link && chans == 2) for (int b = 0; b < 4; ++b) env[0][b] = env[1][b] = std::max (env[0][b], env[1][b]);
                const int b0 = cur.mode == 2 ? 2 : 0;   // ETER: solo medios altos y agudos
                for (int c = 0; c < chans; ++c)
                {
                    double y = 0;
                    for (int b = 0; b < 4; ++b)
                    {
                        if (b < b0) { y += bands[c][b]; continue; }
                        const double fr = sideFrac (linToDb (env[c][b]), thDb, cur.ratio, cur.softKnee);
                        const double k = 1.0 + cur.mix * kMaxSide * fr;
                        peakGr = std::max (peakGr, linToDb (k));        // cuanto sube esta banda
                        y += bands[c][b] * k;
                    }
                    v[c] = y * outGain;
                }
            }
        }
        else
        {
            // COLAPSO / DESTELLO: una banda
            double e[2], ge[2];
            for (int c = 0; c < chans; ++c)
            {
                inPk = std::max (inPk, std::abs (v[c]));
                const double d = sc[c].process (v[c]);
                e[c] = fullEnv[c].process (d);
                ge[c] = gateEnv[c].process (d);
            }
            if (cur.link && chans == 2) { e[0] = e[1] = std::max (e[0], e[1]); ge[0] = ge[1] = std::max (ge[0], ge[1]); }
            for (int c = 0; c < chans; ++c)
            {
                double x = v[c];
                if (cur.mode == 4)
                {
                    const double ged = linToDb (ge[c]);
                    const bool open = ged > gateDb || (gate[c] > 0.5 && ged > gateDb - 4.0);   // 4 dB de histeresis
                    if (open) hold[c] = holdSamples;
                    const bool want = open || hold[c] > 0;
                    if (hold[c] > 0) --hold[c];
                    gate[c] += ((want ? 1.0 : 0.0) - gate[c]) * (want ? gateOpen : gateClose);
                    x *= gate[c];
                }
                const double grDb = -compGainDb (linToDb (e[c]), thDb, cur.ratio, cur.softKnee);
                peakGr = std::max (peakGr, grDb);
                const double comp = x * dbToLin (-grDb);
                v[c] = (x * (1.0 - cur.mix) + comp * cur.mix) * outGain;
            }
        }
        grPeak = std::max (grPeak * grFall, peakGr);
        inPeak = std::max (inPeak * grFall, inPk);
    }

    // accion de la banda mas activa (dB, positivo): NOVA / ETER = cuanto realza, NEBULOSA = cuanto baja,
    // COLAPSO / DESTELLO = reduccion de ganancia del compresor
    double grDb() const { return grPeak; }
    double inDb() const { return linToDb (inPeak) - thDb; }     // entrada relativa al umbral (0 = en el umbral)
    double threshold() const { return thDb; }
    void setMeterFall (double f) { grFall = f; }

private:
    double sr = 48000;
    int chans = 2;
    Settings cur;
    Split4 audio[2], det[2];
    ScFilter sc[2];
    Env bandEnv[2][4], fullEnv[2], gateEnv[2];
    double prevOut[2][4] {}, scPrev[2][4] {};
    double gate[2] {}, gateOpen = 0.1, gateClose = 0.001;
    int hold[2] {}, holdSamples = 500;
    double thDb = -30, gateDb = -40, outGain = 1, inGain = 1;
    double grPeak = 0, inPeak = 0, grFall = 0.9999;
};
} // namespace aurora
