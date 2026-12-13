#pragma once
#include "L3aDsp.h"

// TOP PULSAR: amplificador nivelador optico a valvulas (estilo LA-2A), en doble precision y a 4x.
//
// Cadena (como el diagrama de bloques del equipo):
//   trafo de entrada -> ATENUADOR OPTICO (resistencia en serie + fotorresistencia a masa) -> amplificador 12AX7
//   -> (aqui sale la cadena lateral: por eso GAIN no cambia la compresion) -> potenciometro GAIN
//   -> etapa de salida 12BH7 / 6AQ5 -> trafo de salida.
//   Cadena lateral (realimentacion): PEAK REDUCTION -> enfasis de agudos (el R37 de atras del equipo)
//   -> excitador -> panel electroluminiscente -> luz -> fotorresistencia de CdS (celda T4).
//   LIMIT: parte de la entrada entra tambien en la cadena lateral, la relacion sube con la compresion fuerte.
//
// Calibracion con mediciones publicadas de equipos reales (manual del fabricante y 6 unidades medidas,
// 3 Teletronix originales y 3 reediciones):
//  * -18 dBFS = +4 dBu (0 dBFS = +22 dBu). Nivel nominal del equipo +10 dBu.
//  * respuesta: unos -2.3 dB en 20 Hz (graves que caen bajo 30 Hz); la unidad "Oscura" cae ~5 dB arriba de 14 kHz
//  * distorsion SIN compresion: < 0.35 % a +10 dBu de salida y < 0.75 % a +16 dBu (sobre todo 2o armonico, valvulas)
//  * distorsion CON 6 dB de compresion (+4 dBu): 1 a 4 % con el 3er armonico dominante (-28 a -42 dBc): sale de la
//    fotorresistencia, que no es lineal con la tension; por eso crece con la compresion y es casi igual en toda frecuencia
//  * tiempos: ataque medio ~10 ms, release al 50 % en ~60 ms, release completo 0.5 a 5 s segun cuanto comprimio antes
//  * relacion ~3:1 a 4:1 en COMPRESS, mas alta en LIMIT; hasta 40 dB de reduccion
namespace pulsar
{
using l3a::Bq;

// valvula: tanh con polarizacion (2o armonico) normalizada a pendiente 1, y techo suave de la etapa
struct Tube
{
    double k = 0.08, b = 0.6, t0 = 0, norm = 1, ceil = 7.0, p = 2.6;
    void set (double kk, double bb, double ceiling, double power)
    {
        k = kk; b = bb; ceil = ceiling; p = power;
        t0 = std::tanh (k * b); norm = 1.0 / (k * (1.0 - t0 * t0));
    }
    inline double process (double x) const noexcept
    {
        const double y = (std::tanh (k * (x + b)) - t0) * norm;
        return y / std::pow (1.0 + std::pow (std::abs (y / ceil), p), 1.0 / p);
    }
};

// voces medidas: cada una sigue a una de las unidades reales
struct Voice
{
    double ldr3 = 1.0;     // no linealidad de la fotorresistencia (3er armonico)
    double ldr2 = 0.01;    // asimetria (2o armonico)
    double lfHz = 18.0;    // caida de graves (2o orden)
    double hfHz = 40000;   // caida de agudos (4o orden)
};
inline Voice voice (int unit)
{
    Voice v;
    switch (unit)
    {
        case 1:  v.ldr3 = 1.15; v.ldr2 = 0.014; v.lfHz = 18.0; v.hfHz = 40000.0; break;   // Limpia (unidad 6)
        case 2:  v.ldr3 = 3.80; v.ldr2 = 0.055; v.lfHz = 7.0;  v.hfHz = 17600.0; break;   // Oscura (unidad 1)
        default: v.ldr3 = 3.00; v.ldr2 = 0.012; v.lfHz = 18.0; v.hfHz = 40000.0; break;   // Clasica (mediana)
    }
    return v;
}

// perillas -> circuito
inline double taper (double t, double b) { t = std::clamp (t, 0.0, 1.0); return (std::pow (b, t) - 1.0) / (b - 1.0); }
// GAIN 0-100: hasta +40 dB (la ganancia del equipo); ganancia unidad cerca de 40
inline double gainLin (double knob) { return 100.0 * taper (knob / 100.0, 2000.0); }
inline double gainDb (double knob) { const double g = gainLin (knob); return g > 1e-9 ? 20.0 * std::log10 (g) : -180.0; }
// PEAK REDUCTION 0-100: nivel que llega al excitador del panel
inline double peakLin (double knob) { return taper (knob / 100.0, 60.0); }
// enfasis de agudos de la cadena lateral (R37): 0 = plano (de fabrica), 100 = +17 dB en 15 kHz
inline double emphDb (double knob) { return 0.17 * std::clamp (knob, 0.0, 100.0); }

struct Settings
{
    double gain = 40.0, peak = 0.0, emph = 0.0;
    bool limit = false;
    int unit = 0;
};

// celda optica del nivelador: fotorresistencia de CdS con una parte rapida y dos partes lentas ("memoria").
//  * parte rapida: generacion por la luz + recombinacion bimolecular (n^2): ataque que depende del nivel y la
//    primera etapa del release (la mitad en unas decenas de ms)
//  * partes lentas: se cargan mientras la celda conduce (segundos) y se descargan despacio: dan la cola del
//    release, que dura mas cuanto mas tiempo y mas fuerte comprimio antes (0.5 a 5 s)
struct CellSpec
{
    double beta = 19.8, kappa = 19.8, tauR = 2.95, Lsat = 4000.0;
    double a2 = 0.91, c2 = 1.17, d2 = 0.29;  // parte lenta 1: proporcion, carga (s), descarga (s)
    double a3 = 0.31, c3 = 7.2, d3 = 1.22;   // parte lenta 2 (la memoria larga)
};
class PulsarCell
{
public:
    void prepare (double fs, const CellSpec& s)
    {
        sp = s; dt = 1.0 / fs;
        kc2 = 1.0 - std::exp (-dt / sp.c2); kd2 = 1.0 - std::exp (-dt / sp.d2);
        kc3 = 1.0 - std::exp (-dt / sp.c3); kd3 = 1.0 - std::exp (-dt / sp.d3);
        reset();
    }
    void reset() { n1 = n2 = n3 = 0; }
    inline double step (double L) noexcept
    {
        const double Lg = L / (1.0 + L / sp.Lsat);
        n1 = (n1 + dt * sp.kappa * Lg) / (1.0 + dt * (sp.beta * n1 + 1.0 / sp.tauR));
        const double t2 = sp.a2 * n1, t3 = sp.a3 * n1;
        n2 += (t2 - n2) * (t2 > n2 ? kc2 : kd2);
        n3 += (t3 - n3) * (t3 > n3 ? kc3 : kd3);
        if (n1 < 1e-12) n1 = 0;
        if (n2 < 1e-12) n2 = 0;
        if (n3 < 1e-12) n3 = 0;
        return n1 + n2 + n3;
    }
    double conductance() const { return n1 + n2 + n3; }
    double memory() const { return n2 + n3; }
    CellSpec sp;
private:
    double dt = 1.0 / 192000.0, n1 = 0, n2 = 0, n3 = 0, kc2 = 0, kd2 = 0, kc3 = 0, kd3 = 0;
};

class Leveler
{
public:
    static constexpr double inScale = 3.9810717055349722;   // 0 dBFS = +22 dBu; u = 1 -> +10 dBu (nominal)
    double vEl = 0.05;                                      // tension del excitador en la rodilla (u)
    double lambdaLimit = 0.08, ffMax = 3.0, flicker = 0.10, lightLaw = 3.4;   // brillo del panel ~ V^6.8 (relacion ~3.3:1 en COMPRESS)
    double riseMs = 19.8, fallMs = 1.0;                       // excitador del panel: subida y bajada
    CellSpec spec;

    Leveler()
    {
        inTube.set (0.06, 0.45, 9.0, 3.0);      // 12AX7: muy limpio, casi solo 2o armonico
        outTube.set (0.085, 0.42, 7.0, 5.0);    // 12BH7 + 6AQ5 de una sola punta: 2o armonico y techo ~+24 dBu
    }
    void prepare (double rate, int numCh)
    {
        fs = rate; chs = std::clamp (numCh, 1, 2);
        cell.prepare (fs, spec);
        aRise = 1.0 - std::exp (-1.0 / (riseMs * 0.001 * fs)); aFall = 1.0 - std::exp (-1.0 / (fallMs * 0.001 * fs));
        smA = 1.0 - std::exp (-1.0 / (0.020 * fs));
        for (auto& c : ch)
        {
            c.inT.prepare (fs, 4.0, 0.02, 0.15, 0.005);
            c.outT.prepare (fs, 3.0, 0.03, 0.20, 0.010);
            c.scHp.setHP1 (fs, 30.0);
            c.qs.prepare (fs); c.qf.prepare (fs);
        }
        setVoice (unitNow < 0 ? 0 : unitNow, true);
        setSidechainFilter (0.0);
        reset();
    }
    void reset()
    {
        cell.reset(); drv = 0;
        for (auto& c : ch)
        {
            c.inT.reset(); c.outT.reset(); c.lf.reset(); c.hf1.reset(); c.hf2.reset(); c.scHp.reset(); c.sc.reset();
            c.qs.reset(); c.qf.reset(); c.dcIn = c.dcOut = 0;
        }
        gp = gpT; pr = prT; lam = lamT;
    }
    void set (const Settings& s, bool snap = false)
    {
        gpT = gainLin (s.gain); prT = peakLin (s.peak); lamT = s.limit ? lambdaLimit : 0.0;
        if (std::abs (s.emph - emphNow) > 1e-6) setSidechainFilter (s.emph);
        if (s.unit != unitNow) setVoice (s.unit, false);
        if (snap) { gp = gpT; pr = prT; lam = lamT; }
    }

    // atenuador optico: v_l * (1 + n (1 + a2 v_l + a3 v_l^2)) = v  (Newton, 3 pasos desde la solucion lineal)
    inline double opto (double v, double n) const noexcept
    {
        if (n < 1e-9) return v;
        double y = v / (1.0 + n);
        for (int i = 0; i < 3; ++i)
        {
            const double f = y * (1.0 + n * (1.0 + vc.ldr2 * y + vc.ldr3 * y * y)) - v;
            const double d = 1.0 + n * (1.0 + 2.0 * vc.ldr2 * y + 3.0 * vc.ldr3 * y * y);
            y -= f / d;
        }
        return y;
    }

    inline void process (double* x) noexcept
    {
        gp += (gpT - gp) * smA; pr += (prT - pr) * smA; lam += (lamT - lam) * smA;
        const double n = cell.conductance();
        double E2max = 0.0, cosMax = 0.0;
        for (int c = 0; c < chs; ++c)
        {
            auto& k = ch[(size_t) c];
            // entrada: graves del trafo -> atenuador optico -> 12AX7
            const double u = k.inT.process (k.lf.process (x[c] * inScale));
            double s1 = inTube.process (opto (u, n));
            k.dcIn += (s1 - k.dcIn) * dcA; s1 -= k.dcIn;
            // cadena lateral: realimentacion desde la salida del 12AX7 (+ entrada en LIMIT)
            double a1, b1, a2, b2;
            k.qs.process (k.sc.process (k.scHp.process (s1)) * pr, a1, b1);
            k.qf.process (u * pr * lam, a2, b2);
            const double e2 = a2 * a2 + b2 * b2;
            const double g2 = 1.0 / std::sqrt (1.0 + e2 / (ffMax * ffMax * vEl * vEl));
            const double A = a1 + g2 * a2, B = b1 + g2 * b2, E2 = A * A + B * B;
            if (E2 > E2max) { E2max = E2; cosMax = E2 > 1e-30 ? (A * A - B * B) / E2 : 0.0; }
            // salida: GAIN -> 12BH7/6AQ5 -> trafo de salida -> agudos
            double o = outTube.process (s1 * gp);
            k.dcOut += (o - k.dcOut) * dcA; o -= k.dcOut;
            o = k.hf2.process (k.hf1.process (k.outT.process (o)));
            x[c] = o / inScale;
        }
        // excitador + panel: el brillo tarda en subir (unos ms) y baja rapido; ley de brillo muy empinada
        const double amp = std::sqrt (E2max);
        drv += (amp - drv) * (amp > drv ? aRise : aFall);
        const double q = drv * drv / (vEl * vEl);
        cell.step (std::pow (q, lightLaw) * (1.0 + flicker * cosMax));
    }
    double grDb() const { return 20.0 * std::log10 (1.0 + cell.conductance()); }
    double memory() const { return cell.memory(); }
    const Voice& currentVoice() const { return vc; }

private:
    void setVoice (int unit, bool force)
    {
        unitNow = std::clamp (unit, 0, 2);
        vc = voice (unitNow);
        for (auto& c : ch)
        {
            auto keep = [] (Bq& q, auto fn) { const double z1 = q.z1, z2 = q.z2; fn (q); q.z1 = z1; q.z2 = z2; };
            keep (c.lf, [&] (Bq& q) { q.setHP2 (fs, vc.lfHz, 0.7071); });
            keep (c.hf1, [&] (Bq& q) { q.setLP2 (fs, std::min (vc.hfHz, 0.45 * fs), 0.5412); });
            keep (c.hf2, [&] (Bq& q) { q.setLP2 (fs, std::min (vc.hfHz, 0.45 * fs), 1.3066); });
            if (force) { c.lf.reset(); c.hf1.reset(); c.hf2.reset(); }
        }
        dcA = 1.0 - std::exp (-2.0 * l3a::pi * 3.0 / fs);
    }
    void setSidechainFilter (double emphKnob)
    {
        emphNow = emphKnob;
        for (auto& c : ch) { const double z1 = c.sc.z1, z2 = c.sc.z2; c.sc.setHighShelf (fs, 6000.0, 0.62, emphDb (emphKnob)); c.sc.z1 = z1; c.sc.z2 = z2; }
    }
    struct Chan
    {
        Bq lf, hf1, hf2, scHp, sc;
        l3a::Transformer inT, outT;
        l3a::Quad qs, qf;
        double dcIn = 0, dcOut = 0;
    };
    double fs = 192000.0, smA = 0.001, emphNow = -1.0, dcA = 0.0001, aRise = 0.01, aFall = 0.1, drv = 0;
    double gp = 1, gpT = 1, pr = 0, prT = 0, lam = 0, lamT = 0;
    int chs = 2, unitNow = -1;
    Voice vc;
    Tube inTube, outTube;
    PulsarCell cell;
    std::array<Chan, 2> ch;
};
} // namespace pulsar
