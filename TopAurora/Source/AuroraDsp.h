#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include "AuroraCal.h"

// TOP AURORA (AnalogHM): realzador dinamico multibanda. Doble precision, sin latencia.
//
// Como funciona: la senal se reparte en cuatro bandas que se solapan (graves hasta 80 Hz, medios, medios
// altos desde 3 kHz y agudos desde 8.5 kHz, todas de 12 dB/oct). Cada banda tiene una "luz" lateral que se
// suma a la senal: con poco nivel suma mucho y con mucho nivel se frena (y hasta resta un poco). Por eso lo
// bajito se aclara y lo fuerte queda igual. Las curvas de cada banda, el umbral de la CANTIDAD y la
// ganancia automatica estan medidas de una referencia (AuroraCal.h).
//
// Cinco modos:
//  REALCE     las cuatro luces suman: detalle, presencia y brillo
//  LIMPIA     lo contrario, por realimentacion: lo bajito baja (soplido, ruido de fondo, sala)
//  AIRE       solo la luz de medios altos y agudos, sin la senal original: se mezcla poquito (12 a 25 %)
//  APLASTA    compresor de una banda para aplastar en paralelo
//  COMPUERTA  compuerta delante de APLASTA (con MEZCLA en 0 queda solo la compuerta)
//
// FILTRO SC: el detector puede escuchar sin graves (150 Hz, 12 dB/oct) o con inclinacion de +3 dB/oct.
// El audio no pasa por ese filtro, solo el detector.
namespace aurora
{
static constexpr double kPi = 3.14159265358979323846;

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

// filtro del detector: 0 apagado, 1 corte de graves 150 Hz 12 dB/oct, 2 inclinacion +3 dB/oct (0 dB en el pivote medido)
struct ScFilter
{
    int mode = 0;
    Bq hp;
    std::array<Bq, 6> tilt;
    double tiltNorm = 1.0;
    void prepare (double sr)
    {
        hp.highpass (sr, 150.0, 0.7071067811865476);
        // ceros y polos alternados cada media decada: +10 dB por decada en promedio (= +3 dB por octava) hasta ~5.6 kHz
        const double z[6] { 10.0, 31.6, 100.0, 316.0, 1000.0, 3162.0 };
        for (size_t i = 0; i < tilt.size(); ++i) tilt[i].zeroPole (sr, z[i], std::min (z[i] * 1.7783, sr * 0.45));
        double m = 1.0;
        for (auto& t : tilt) m *= t.magAt (sr, cal::tiltPivot);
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
        if (mode == 1) return hp.magAt (sr, f);
        if (mode == 2) { double m = tiltNorm; for (auto& t : tilt) m *= t.magAt (sr, f); return m; }
        return 1.0;
    }
};

// bandas que se solapan: b1 = pasa bajos 80 Hz, b3 = pasa altos 3 kHz, b4 = pasa altos 8.5 kHz,
// b2 = lo que queda entre b1 y b3 (x - b1 - b3). Asi, si las tres primeras suman igual, el resultado es plano.
struct Bands
{
    Bq lp, hp3, hp4;
    void prepare (double sr)
    {
        lp.lowpass (sr, 80.0, 0.7071067811865476);
        hp3.highpass (sr, 3000.0, 0.7071067811865476);
        hp4.highpass (sr, std::min (8508.4, sr * 0.45), 0.65);
        reset();
    }
    void reset() { lp.reset(); hp3.reset(); hp4.reset(); }
    inline void process (double x, double* b) noexcept
    {
        b[0] = lp.process (x); b[2] = hp3.process (x); b[3] = hp4.process (x);
        b[1] = x - b[0] - b[2];
    }
    // parte "sin retardo" de cada banda (b0 del biquad) y parte que depende del pasado (estado)
    inline void split (double* h0, double* st) const noexcept
    {
        h0[0] = lp.b0; st[0] = lp.z1; h0[2] = hp3.b0; st[2] = hp3.z1; h0[3] = hp4.b0; st[3] = hp4.z1;
        h0[1] = 1.0 - h0[0] - h0[2]; st[1] = -st[0] - st[2];
    }
    std::array<double, 4> magAt (double sr, double f) const
    {
        // magnitud compleja de b2 = 1 - lp - hp3
        auto cplx = [sr, f] (const Bq& q, double& re, double& im)
        {
            const double w = 2 * kPi * f / sr;
            const double nr = q.b0 + q.b1 * std::cos (w) + q.b2 * std::cos (2 * w), ni = -(q.b1 * std::sin (w) + q.b2 * std::sin (2 * w));
            const double dr = 1 + q.a1 * std::cos (w) + q.a2 * std::cos (2 * w), di = -(q.a1 * std::sin (w) + q.a2 * std::sin (2 * w));
            const double d = dr * dr + di * di;
            re = (nr * dr + ni * di) / d; im = (ni * dr - nr * di) / d;
        };
        double r1, i1, r3, i3;
        cplx (lp, r1, i1); cplx (hp3, r3, i3);
        return { std::hypot (r1, i1), std::hypot (1.0 - r1 - r3, -i1 - i3), std::hypot (r3, i3), hp4.magAt (sr, f) };
    }
};

// interpolacion lineal en las tablas medidas (nudos cada 3 dB)
inline double tab (const float* t, double u) noexcept
{
    const double x = (u - cal::k0) / cal::kStep;
    if (x <= 0.0) return t[0];
    if (x >= cal::nk - 1) return t[cal::nk - 1];
    const int i = (int) x; const double f = x - i;
    return t[i] + (t[i + 1] - t[i]) * f;
}

// la CANTIDAD (0..10) mueve todo el mapa de niveles: desplazamiento (dB) y ganancia automatica de salida (dB)
inline double interp4 (const float* xs, const float* ys, double a) noexcept
{
    if (a <= xs[0]) return ys[0] + (ys[1] - ys[0]) * (a - xs[0]) / (xs[1] - xs[0]);
    for (int i = 0; i < 3; ++i)
        if (a <= xs[i + 1]) return ys[i] + (ys[i + 1] - ys[i]) * (a - xs[i]) / (xs[i + 1] - xs[i]);
    return ys[3];
}
inline double exciteShift (double amount) noexcept { return interp4 (cal::excAmt, cal::excShift, std::clamp (amount / 10.0, 0.0, 1.0)); }
inline double exciteOutDb (double amount) noexcept { return interp4 (cal::excAmt, cal::excOutDb, std::clamp (amount / 10.0, 0.0, 1.0)); }
// cuanto se mueve el mapa respecto del centro, en la escala del realce (0 en el centro)
inline double relShift (double amount) noexcept { return exciteShift (amount) - exciteShift (5.0); }
inline double expandShift (double amount) noexcept
{
    const double a = std::clamp (amount / 10.0, 0.0, 1.0);
    if (a >= 0.5) return cal::expShiftMid + (cal::expShiftMax - cal::expShiftMid) * (a - 0.5) * 2.0;
    return cal::expShiftMid + relShift (amount);
}
// compresor de una banda: reduccion (dB, >= 0) para una envolvente u (dBFS ya desplazada)
inline double crushGrDb (double u, int ratioMode, bool softKnee) noexcept
{
    const double W = softKnee ? cal::crushKnee : 2.0, h = W * 0.5, o = u - cal::crushTh;
    double s = o <= -h ? 0.0 : (o < h ? 0.75 * (o + h) * (o + h) / (2.0 * W) : 0.75 * o);
    if (ratioMode == 2) { const double e = std::max (0.0, o - h); s += 0.25 * e * (1.0 - 1.0 / (1.0 + cal::crushVar * e)); }
    return std::min (s, (double) cal::crushCap);
}
inline double crushShift (double amount) noexcept
{
    return cal::crushShiftMax * relShift (amount) / std::max (1.0, relShift (10.0));
}
inline double crushOutDb (double amount) noexcept
{
    return cal::crushOutDb + (cal::crushOutMaxDb - cal::crushOutDb) * relShift (amount) / std::max (1.0, relShift (10.0));
}

struct Settings
{
    int mode = 0;            // 0 REALCE, 1 LIMPIA, 2 AIRE, 3 APLASTA, 4 COMPUERTA
    double amount = 5.0;     // 0..10
    double mix = 1.0;        // 0..1
    double margin = 0.0;     // dB: + mas sutil, - mas extremo
    double releaseMs = 120.0;// 120 = como la referencia; mas = mas lento
    double outDb = 0.0;
    int sc = 0;              // 0 apagado, 1 corte de graves, 2 inclinacion
    int ratio = 0;           // 0 segun el modo (APLASTA y COMPUERTA 4:1), 1 4:1, 2 variable
    bool softKnee = true;
    bool link = true;
};

// detector de envolvente: rectifica y sube / baja con sus tiempos (en amplitud). Tiene una rama rapida
// que reacciona al instante pero "dice" que el nivel es 'fastDb' menor: asi un golpe fuerte se frena en
// parte enseguida y el resto entra con el ataque normal (como el recortador de sobrepicos de un equipo real).
struct Env
{
    double v = 0, slow = 0, fast = 0, att = 0, rel = 0, fAtt = 1, fK = 0;
    void set (double sr, double attMs, double relMs, double fastDb = 200.0)
    {
        att = 1.0 - std::exp (-1.0 / (attMs * 0.001 * sr));
        rel = 1.0 - std::exp (-1.0 / (relMs * 0.001 * sr));
        fAtt = 1.0 - std::exp (-1.0 / (0.05 * 0.001 * sr));
        fK = fastDb >= 199.0 ? 0.0 : std::pow (10.0, -fastDb / 20.0);
    }
    int kind = 0;   // 0 picos, 1 eficaz (RMS x raiz de 2: en un seno da la amplitud)
    inline double process (double x) noexcept
    {
        if (kind == 1)
        {
            const double q = 2.0 * x * x;
            slow += (q - slow) * (q > slow ? att : rel);
            fast += (q - fast) * (q > fast ? fAtt : rel);
            v = std::sqrt (std::max (slow, fast * fK * fK));
            return v;
        }
        const double a = std::abs (x);
        slow += (a - slow) * (a > slow ? att : rel);
        fast += (a - fast) * (a > fast ? fAtt : rel);
        v = std::max (slow, fast * fK);
        return v;
    }
};

// tiempos medidos (ms) con la LIBERACION en el centro (inline: las pruebas de calibracion los ajustan)
namespace times
{
    inline double bandAtt = 0.3, bandRel = 60.0, expAtt = 1.0, expRel = 100.0;   // REALCE / AIRE y LIMPIA
    inline double bandFast = 200.0, expFast = 200.0, compFast = 200.0;           // rama rapida (dB por debajo)
    inline int bandKind = 0, expKind = 0, compKind = 0;                          // 0 picos, 1 eficaz
    inline double compAtt = 3.0, compRel = 120.0;                                // APLASTA
    inline double gateAtt = 0.3, gateRel = 25.0;                                 // detector de la compuerta
    inline double gateHoldMs = 40.0, gateCloseMs = 80.0, gateThMid = -27.0, gateFloorDb = -105.0;
}

class Enhancer
{
public:
    void prepare (double sampleRate, int numChannels)
    {
        sr = sampleRate; chans = std::clamp (numChannels, 1, 2);
        for (int c = 0; c < 2; ++c)
        {
            audio[c].prepare (sr); det[c].prepare (sr); sc[c].prepare (sr);
            for (auto& e : bandEnv[c]) e.v = e.slow = e.fast = 0;
            fullEnv[c].v = fullEnv[c].slow = fullEnv[c].fast = 0; gateEnv[c].v = 0; gate[c] = 0; hold[c] = 0;
        }
        set (cur, true);
    }

    void set (const Settings& s, bool force = false)
    {
        const bool changedTimes = force || s.releaseMs != cur.releaseMs || s.mode != cur.mode;
        if (force || s.sc != cur.sc) for (auto& f : sc) { f.mode = s.sc; f.reset(); }
        if (force || s.mode != cur.mode) for (int c = 0; c < 2; ++c) { audio[c].reset(); det[c].reset(); }
        cur = s;
        if (changedTimes)
        {
            const double k = std::clamp (s.releaseMs / 120.0, 0.15, 8.0);
            for (int c = 0; c < 2; ++c)
            {
                for (auto& e : bandEnv[c]) e.set (sr, s.mode == 1 ? times::expAtt : times::bandAtt, (s.mode == 1 ? times::expRel : times::bandRel) * k,
                                                  s.mode == 1 ? times::expFast : times::bandFast);
                for (auto& e : bandEnv[c]) e.kind = s.mode == 1 ? times::expKind : times::bandKind;
                fullEnv[c].kind = times::compKind;
                fullEnv[c].set (sr, times::compAtt, times::compRel * k, times::compFast);
                gateEnv[c].set (sr, times::gateAtt, times::gateRel);
            }
            gateOpen = 1.0 - std::exp (-1.0 / (0.0004 * sr));
            gateClose = 1.0 - std::exp (-1.0 / (times::gateCloseMs * std::sqrt (k) * 0.001 * sr));
            holdSamples = (int) (times::gateHoldMs * 0.001 * sr);
            gateFloor = dbToLin (times::gateFloorDb);
        }
        const double m = s.margin;
        switch (s.mode)
        {
            case 0:  shift = exciteShift (s.amount) - m; mainGain = dbToLin (exciteOutDb (s.amount)); break;
            case 1:  shift = expandShift (s.amount) - m; mainGain = dbToLin (cal::expOutDb); break;
            case 2:  shift = relShift (s.amount) - m;    mainGain = dbToLin (exciteOutDb (s.amount) - exciteOutDb (5.0)); break;
            default: shift = crushShift (s.amount) - m;  mainGain = dbToLin (crushOutDb (s.amount)); break;
        }
        gateDb = times::gateThMid - crushShift (s.amount) + m;
        ratioMode = s.ratio == 0 ? 1 : s.ratio;        // por ahora solo cambia APLASTA y COMPUERTA
        outGain = dbToLin (s.outDb);
    }

    // procesa una muestra de cada canal (v[0], v[1]) en su lugar
    inline void process (double* v) noexcept
    {
        double peakGr = 0, inPk = 0;
        const double mix = cur.mix;
        if (cur.mode <= 2)
        {
            double env[2][4];
            if (cur.mode == 1)
            {
                // LIMPIA: w + sum(e_b * banda_b(w)) = x, resuelto sin retardo; el detector escucha la salida
                for (int c = 0; c < chans; ++c) for (int b = 0; b < 4; ++b) env[c][b] = bandEnv[c][b].v;
                if (cur.link && chans == 2) for (int b = 0; b < 4; ++b) env[0][b] = env[1][b] = std::max (env[0][b], env[1][b]);
                for (int c = 0; c < chans; ++c)
                {
                    const double x = v[c];
                    inPk = std::max (inPk, std::abs (x));
                    double e[4], h0[4], st[4];
                    for (int b = 0; b < 4; ++b)
                    {
                        e[b] = tab (cal::expand[b], linToDb (env[c][b]) + shift);
                        bandNow[b] = std::max (bandNow[b], std::abs (linToDb (std::max (0.02, 1.0 + e[b]))));
                    }
                    audio[c].split (h0, st);
                    double hs = 1.0, ss = 0.0;
                    for (int b = 0; b < 4; ++b) { hs += e[b] * h0[b]; ss += e[b] * st[b]; }
                    const double w = (x - ss) / std::max (0.05, hs);
                    double bw[4]; audio[c].process (w, bw);
                    double d[4];
                    if (cur.sc == 0) for (int b = 0; b < 4; ++b) d[b] = bw[b];
                    else det[c].process (sc[c].process (w), d);
                    for (int b = 0; b < 4; ++b) bandEnv[c][b].process (d[b]);
                    const double y = w * mainGain;
                    peakGr = std::max (peakGr, -linToDb (std::abs (y) / std::max (std::abs (x), 1e-9)) * (std::abs (x) > 1e-5 ? 1.0 : 0.0));
                    v[c] = (x * (1.0 - mix) + y * mix) * outGain;
                }
            }
            else
            {
                double bands[2][4];
                for (int c = 0; c < chans; ++c)
                {
                    inPk = std::max (inPk, std::abs (v[c]));
                    audio[c].process (v[c], bands[c]);
                    double d[4];
                    if (cur.sc == 0) for (int b = 0; b < 4; ++b) d[b] = bands[c][b];
                    else det[c].process (sc[c].process (v[c]), d);
                    for (int b = 0; b < 4; ++b) env[c][b] = bandEnv[c][b].process (d[b]);
                }
                if (cur.link && chans == 2) for (int b = 0; b < 4; ++b) env[0][b] = env[1][b] = std::max (env[0][b], env[1][b]);
                for (int c = 0; c < chans; ++c)
                {
                    const double x = v[c];
                    double y;
                    if (cur.mode == 0)
                    {
                        y = x;
                        for (int b = 0; b < 4; ++b)
                        {
                            const double k = tab (cal::excite[b], linToDb (env[c][b]) + shift);
                            y += k * bands[c][b];
                            const double act = linToDb (std::max (0.02, 1.0 + k));
                            bandNow[b] = std::max (bandNow[b], std::abs (act));
                            peakGr = std::max (peakGr, act);
                        }
                    }
                    else
                    {
                        const double k3 = tab (cal::air[0], linToDb (env[c][2]) + shift), k4 = tab (cal::air[1], linToDb (env[c][3]) + shift);
                        y = k3 * bands[c][2] + k4 * bands[c][3];
                        bandNow[2] = std::max (bandNow[2], std::max (0.0, linToDb (std::max (1e-3, k3))));
                        bandNow[3] = std::max (bandNow[3], std::max (0.0, linToDb (std::max (1e-3, k4))));
                        peakGr = std::max (peakGr, linToDb (std::max (k3, k4)));
                    }
                    y *= mainGain;
                    v[c] = (x * (1.0 - mix) + y * mix) * outGain;
                }
            }
        }
        else
        {
            // APLASTA / COMPUERTA: una banda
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
                    const bool open = ged > gateDb || (gate[c] > 0.5 && ged > gateDb - 3.0);   // 3 dB de histeresis
                    if (open) hold[c] = holdSamples;
                    const bool want = open || hold[c] > 0;
                    if (hold[c] > 0) --hold[c];
                    gate[c] += ((want ? 1.0 : 0.0) - gate[c]) * (want ? gateOpen : gateClose);
                    x *= gateFloor + (1.0 - gateFloor) * gate[c];
                }
                const double grDb_ = crushGrDb (linToDb (e[c]) + shift, ratioMode, cur.softKnee);
                peakGr = std::max (peakGr, grDb_);
                for (auto& bn : bandNow) bn = std::max (bn, grDb_);
                const double comp = x * dbToLin (-grDb_) * mainGain;
                v[c] = (x * (1.0 - mix) + comp * mix) * outGain;
            }
        }
        grPeak = std::max (grPeak * grFall, peakGr);
        inPeak = std::max (inPeak * grFall, inPk);
        for (int b = 0; b < 4; ++b) { bandPeak[b] = std::max (bandPeak[b] * grFall, bandNow[b]); bandNow[b] = 0.0; }
    }
    // cuanto trabaja cada banda (dB, para los LEDs del frente)
    double bandDb (int b) const { return bandPeak[std::clamp (b, 0, 3)]; }

    // accion de la banda mas activa (dB, positivo): REALCE / AIRE = cuanto suma, LIMPIA = cuanto baja,
    // APLASTA / COMPUERTA = reduccion de ganancia del compresor
    double grDb() const { return grPeak; }
    double inDb() const { return linToDb (inPeak) + shift - thRef(); }   // 0 = donde empieza a actuar
    double threshold() const { return thRef() - shift; }
    void setMeterFall (double f) { grFall = f; }

private:
    double thRef() const { return cur.mode >= 3 ? (double) cal::crushTh : -24.0; }
    double sr = 48000;
    int chans = 2;
    Settings cur;
    Bands audio[2], det[2];
    ScFilter sc[2];
    Env bandEnv[2][4], fullEnv[2], gateEnv[2];
    double gate[2] {}, gateOpen = 0.1, gateClose = 0.001, gateFloor = 0.0;
    int hold[2] {}, holdSamples = 500;
    double shift = 0, mainGain = 1, outGain = 1, gateDb = -25;
    int ratioMode = 1;
    double grPeak = 0, inPeak = 0, grFall = 0.9999;
    double bandNow[4] {}, bandPeak[4] {};
};
} // namespace aurora
