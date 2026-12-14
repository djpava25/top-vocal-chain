#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include "BusBotDsp.h"

// ============================================================================================================
// TOP MASTERING RACK (AnalogHM): cadena de mastering analogica en un solo plugin, en el orden de la cadena
// que se ve en las fotos de los estudios de mastering:
//   D/A -> 01 compresor de bus VCA + EQ dinamica -> 02 EQ de bobinas con salida de valvulas (estereo o M/S)
//       -> 03 compresor de valvulas vari-mu (estereo o M/S) -> 04 transformador de master (entrada, EQ,
//       compresor optico de color, ancho, seda, salida) -> 05 EQ M/S con saturacion de valvula por banda -> A/D
// Comportamiento sacado de los manuales y pruebas publicadas de esos tipos de equipo; nombres, paneles y
// sonido final propios de AnalogHM. Todo corre a 2x en doble precision (el procesador hace el sobremuestreo).
// ============================================================================================================
namespace tmr
{
constexpr double PI = 3.14159265358979323846;
inline double dbToGain (double db) { return std::pow (10.0, db / 20.0); }
inline double clampd (double v, double lo, double hi) { return std::min (hi, std::max (lo, v)); }

// ---------------------------------------------------------------- biquad (RBJ) en doble precision
struct BQ
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    inline double process (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void pass() { b0 = 1; b1 = b2 = a1 = a2 = 0; }
    void set (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    static double fc (double fs, double f) { return clampd (f, 5.0, 0.45 * fs); }
    void peak (double fs, double f, double q, double db)
    {
        if (std::abs (db) < 1.0e-4) { pass(); return; }
        const double A = std::pow (10.0, db / 40.0), w = 2 * PI * fc (fs, f) / fs, al = std::sin (w) / (2 * q), cs = std::cos (w);
        set (1 + al * A, -2 * cs, 1 - al * A, 1 + al / A, -2 * cs, 1 - al / A);
    }
    void lowShelf (double fs, double f, double q, double db)
    {
        if (std::abs (db) < 1.0e-4) { pass(); return; }
        const double A = std::pow (10.0, db / 40.0), w = 2 * PI * fc (fs, f) / fs, cs = std::cos (w), al = std::sin (w) / (2 * q), sa = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * cs + sa), 2 * A * ((A - 1) - (A + 1) * cs), A * ((A + 1) - (A - 1) * cs - sa),
             (A + 1) + (A - 1) * cs + sa, -2 * ((A - 1) + (A + 1) * cs), (A + 1) + (A - 1) * cs - sa);
    }
    void highShelf (double fs, double f, double q, double db)
    {
        if (std::abs (db) < 1.0e-4) { pass(); return; }
        const double A = std::pow (10.0, db / 40.0), w = 2 * PI * fc (fs, f) / fs, cs = std::cos (w), al = std::sin (w) / (2 * q), sa = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * cs + sa), -2 * A * ((A - 1) + (A + 1) * cs), A * ((A + 1) + (A - 1) * cs - sa),
             (A + 1) - (A - 1) * cs + sa, 2 * ((A - 1) - (A + 1) * cs), (A + 1) - (A - 1) * cs - sa);
    }
    void highpass (double fs, double f, double q)
    {
        const double w = 2 * PI * fc (fs, f) / fs, cs = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + cs) / 2, -(1 + cs), (1 + cs) / 2, 1 + al, -2 * cs, 1 - al);
    }
    void lowpass (double fs, double f, double q)
    {
        const double w = 2 * PI * fc (fs, f) / fs, cs = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - cs) / 2, 1 - cs, (1 - cs) / 2, 1 + al, -2 * cs, 1 - al);
    }
    void lowpass1 (double fs, double f) { const double k = std::tan (PI * fc (fs, f) / fs); b0 = k / (1 + k); b1 = b0; b2 = 0; a1 = (k - 1) / (1 + k); a2 = 0; }
    void highpass1 (double fs, double f) { const double k = std::tan (PI * fc (fs, f) / fs); b0 = 1 / (1 + k); b1 = -b0; b2 = 0; a1 = (k - 1) / (1 + k); a2 = 0; }
};

// ---------------------------------------------------------------- valvula (triodo) con pendiente 1 en reposo
// la ganancia a nivel bajo es exactamente 1 (por eso subir la saturacion casi no cambia el volumen); la
// asimetria (bias) da sobre todo 2do armonico, como un triodo; el DC que deja se quita despues.
inline double triode (double x, double k, double bias)
{
    if (k < 1.0e-4) return x;
    const double t0 = std::tanh (k * bias), d = 1.0 - t0 * t0;
    return (std::tanh (k * (x + bias)) - t0) / (k * d);
}
// recorte suave tipo zener (arranca en 'knee', no pasa de 'ceil')
inline double softClip (double x, double knee, double ceil)
{
    const double a = std::abs (x);
    if (a <= knee) return x;
    const double r = ceil - knee;
    return std::copysign (knee + r * std::tanh ((a - knee) / r), x);
}
struct DcBlock { BQ f; void prepare (double fs) { f.highpass1 (fs, 5.0); f.reset(); } inline double process (double x) { return f.process (x); } void reset() { f.reset(); } };

// hierro: los graves saturan antes que los agudos (nucleo del transformador)
struct Iron
{
    BQ lp; double amt = 0;
    void prepare (double fs) { lp.lowpass1 (fs, 110.0); lp.reset(); }
    void reset() { lp.reset(); }
    inline double process (double x)
    {
        if (amt <= 0) return x;
        const double l = lp.process (x);
        const double k = amt;
        return x - l + (k > 0 ? std::tanh (k * l) / k : l);
    }
};

// rampa de encendido de cada modulo (sin clics al prender/apagar)
struct Ramp
{
    double v = 1, tgt = 1, step = 0.001;
    void prepare (double fs) { step = 1.0 / (0.03 * fs); }
    void set (bool on, bool force = false) { tgt = on ? 1.0 : 0.0; if (force) v = tgt; }
    inline double next() { if (v < tgt) v = std::min (tgt, v + step); else if (v > tgt) v = std::max (tgt, v - step); return v; }
    bool idle() const { return v <= 0.0 && tgt <= 0.0; }
};

// ============================================================================================================
// 01  COMPRESOR DE BUS (VCA) + EQ DINAMICA de 2 bandas
// El compresor es el motor de Top Bus Bot (detector unico realimentado, AUTO de 2 capacitores, VCA moderna /
// vintage). La EQ dinamica: estante de graves y de agudos que bajan (perilla a la izquierda) o suben (a la
// derecha) cuando esa banda salta por encima de su propio promedio: doma un bombo que retumba o un platillo
// que pica sin tocar el resto, o les da golpe si se gira al otro lado.
// ============================================================================================================
namespace s1
{
inline double lfHz (int i) { static const double f[4] { 60, 90, 150, 250 }; return f[std::clamp (i, 0, 3)]; }
inline double hfHz (int i) { static const double f[4] { 3000, 5000, 8000, 12000 }; return f[std::clamp (i, 0, 3)]; }
struct Params { tbb::Settings comp; int lfF = 1, hfF = 2; double lfDyn = 0, hfDyn = 0, mix = 1; };

class Stage
{
public:
    void prepare (double sr)
    {
        fs = sr; eng.prepare (fs, 2);
        aLfA = 1 - std::exp (-1.0 / (0.010 * fs)); aLfR = 1 - std::exp (-1.0 / (0.100 * fs));
        aHfA = 1 - std::exp (-1.0 / (0.001 * fs)); aHfR = 1 - std::exp (-1.0 / (0.050 * fs));
        aSlowA = 1 - std::exp (-1.0 / (0.300 * fs)); aSlowR = 1 - std::exp (-1.0 / (1.500 * fs));
        set (p, true); reset();
    }
    void reset()
    {
        eng.reset(); for (auto& f : lsh) f.reset(); for (auto& f : hsh) f.reset();
        lfDet.reset(); hfDet.reset(); eLf = sLf = eHf = sHf = 0; gLf = gHf = 0; curLf = curHf = 1.0e9; cnt = 0;
    }
    void set (const Params& n, bool force = false)
    {
        const bool fch = force || n.lfF != p.lfF || n.hfF != p.hfF;
        p = n; eng.set (p.comp, force);
        if (fch)
        {
            lfDet.lowpass (fs, lfHz (p.lfF) * 1.3, 0.7071); hfDet.highpass (fs, hfHz (p.hfF) * 0.8, 0.7071);
            curLf = curHf = 1.0e9;
        }
    }
    inline void process (double* v)
    {
        const double d0 = v[0], d1 = v[1];
        eng.process (v);
        // EQ dinamica despues del compresor (detector en la suma)
        const double sc = 0.5 * (v[0] + v[1]);
        const double al = std::abs (lfDet.process (sc)), ah = std::abs (hfDet.process (sc));
        eLf += (al - eLf) * (al > eLf ? aLfA : aLfR); sLf += (al - sLf) * (al > sLf ? aSlowA : aSlowR);
        eHf += (ah - eHf) * (ah > eHf ? aHfA : aHfR); sHf += (ah - sHf) * (ah > sHf ? aSlowA : aSlowR);
        if (++cnt >= 16)
        {
            cnt = 0;
            auto amt = [] (double e, double s) { if (e < 1.0e-5) return 0.0; return clampd ((20.0 * std::log10 ((e + 1e-9) / (s + 1e-9)) - 1.0) / 6.0, 0.0, 1.0); };
            gLf = p.lfDyn * amt (eLf, sLf); gHf = p.hfDyn * amt (eHf, sHf);
            if (std::abs (gLf - curLf) > 0.03) { curLf = gLf; for (auto& f : lsh) f.lowShelf (fs, lfHz (p.lfF), 0.6, gLf); }
            if (std::abs (gHf - curHf) > 0.03) { curHf = gHf; for (auto& f : hsh) f.highShelf (fs, hfHz (p.hfF), 0.6, gHf); }
        }
        v[0] = hsh[0].process (lsh[0].process (v[0])); v[1] = hsh[1].process (lsh[1].process (v[1]));
        if (p.mix < 0.9999) { v[0] = d0 + (v[0] - d0) * p.mix; v[1] = d1 + (v[1] - d1) * p.mix; }
    }
    double grDb() const { return eng.grDb(); }
    double dynLf() const { return gLf; }
    double dynHf() const { return gHf; }
private:
    double fs = 88200;
    Params p;
    tbb::Engine eng;
    std::array<BQ, 2> lsh, hsh;
    BQ lfDet, hfDet;
    double aLfA = 0, aLfR = 0, aHfA = 0, aHfR = 0, aSlowA = 0, aSlowR = 0;
    double eLf = 0, sLf = 0, eHf = 0, sHf = 0, gLf = 0, gHf = 0, curLf = 1e9, curHf = 1e9;
    int cnt = 0;
};
} // namespace s1

// ============================================================================================================
// 02  EQ DE BOBINAS CON SALIDA DE VALVULAS: THD -> pasa altos/bajos -> 4 bandas (LF/HF pueden ser estante)
// -> salida limpia o de valvulas (12AT7/12AU7 + transformador). ESTEREO (un juego manda los dos lados) o M/S
// (el juego izquierdo = Mid, el derecho = Side). Q constante. Rangos de frecuencia como el equipo.
// ============================================================================================================
namespace s2
{
struct Side
{
    double hpf = 10, lpf = 40000;             // hpf <= 12 = OFF, lpf >= 30000 = OFF
    double f[4] { 60, 300, 2500, 12000 }, g[4] { 0, 0, 0, 0 }, q[4] { 0.7, 0.9, 0.9, 0.7 };
    bool shelfLf = true, shelfHf = true;
    double thd = 0;                           // 0..1
    double driveDb = 0, levelDb = 0;
};
struct Params { Side a, b; bool ms = false, tube = true; };

struct Chain
{
    BQ hp, lp, band[4]; DcBlock dc; double k = 0;
    void reset() { hp.reset(); lp.reset(); for (auto& b : band) b.reset(); dc.reset(); }
    void design (double fs, const Side& s)
    {
        if (s.hpf > 12.0) hp.highpass (fs, s.hpf, 0.7071); else hp.pass();
        if (s.lpf < 30000.0) lp.lowpass (fs, s.lpf, 0.7071); else lp.pass();
        for (int i = 0; i < 4; ++i)
        {
            const bool sh = (i == 0 && s.shelfLf) || (i == 3 && s.shelfHf);
            if (sh)
            {
                const double sq = 0.45 + (clampd (s.q[i], 0.5, 4.0) - 0.5) * 0.25;   // la Q del estante marca el "rebote"
                if (i == 0) band[i].lowShelf (fs, s.f[i], sq, s.g[i]); else band[i].highShelf (fs, s.f[i], sq, s.g[i]);
            }
            else band[i].peak (fs, s.f[i], clampd (s.q[i], 0.5, 4.0), s.g[i]);
        }
        k = s.thd > 0 ? 0.03 + 2.2 * std::pow (s.thd, 1.5) : 0.0;
    }
    inline double process (double x)
    {
        if (k > 0) x = dc.process (triode (x, k, 0.30));
        x = lp.process (hp.process (x));
        for (auto& b : band) x = b.process (x);
        return x;
    }
};

class Stage
{
public:
    void prepare (double sr)
    {
        fs = sr; for (auto& d : outDc) d.prepare (fs); for (auto& c : ch) c.dc.prepare (fs);
        for (auto& i : iron) { i.prepare (fs); i.amt = 0.35; }
        for (auto& l : xf) l.lowpass1 (fs, 42000.0);
        set (p, true); reset();
    }
    void reset() { for (auto& c : ch) c.reset(); for (auto& d : outDc) d.reset(); for (auto& i : iron) i.reset(); for (auto& l : xf) l.reset(); }
    void set (const Params& n, bool force = false)
    {
        const bool same = ! force && n.ms == p.ms && std::memcmp (&n.a, &p.a, sizeof (Side)) == 0 && std::memcmp (&n.b, &p.b, sizeof (Side)) == 0;
        p = n;
        drive = dbToGain (p.a.driveDb);
        lvA = dbToGain (p.a.levelDb); lvB = dbToGain (p.ms ? p.b.levelDb : p.a.levelDb);
        if (same) return;
        ch[0].design (fs, p.a); ch[1].design (fs, p.ms ? p.b : p.a);
    }
    inline void process (double* v)
    {
        double x0 = v[0], x1 = v[1];
        if (p.ms) { const double m = 0.5 * (x0 + x1), s = 0.5 * (x0 - x1); x0 = m; x1 = s; }
        x0 = ch[0].process (x0) * lvA; x1 = ch[1].process (x1) * lvB;
        if (p.ms) { const double m = x0, s = x1; x0 = m + s; x1 = m - s; }
        if (p.tube)
        {
            // salida de valvulas: DRIVE empuja las valvulas y el pad de hierro lo devuelve (mismo volumen, mas color)
            for (int c = 0; c < 2; ++c)
            {
                double y = (c == 0 ? x0 : x1) * drive;
                y = triode (y, 0.55, 0.18);
                y = iron[(size_t) c].process (y);
                y = xf[(size_t) c].process (outDc[(size_t) c].process (y)) / drive;
                (c == 0 ? x0 : x1) = y;
            }
        }
        v[0] = x0; v[1] = x1;
    }
private:
    double fs = 88200, drive = 1, lvA = 1, lvB = 1;
    Params p;
    std::array<Chain, 2> ch;
    std::array<DcBlock, 2> outDc;
    std::array<Iron, 2> iron;
    std::array<BQ, 2> xf;
};
} // namespace s2

// ============================================================================================================
// 03  COMPRESOR DE VALVULAS VARI-MU: la relacion crece sola con la reduccion (suave al principio, firme al
// apretar). Detector con filtro de cadena lateral; ataque 0.5-100 ms, soltado 0.1-3 s (se alarga cuando la
// reduccion se sostiene), saturacion de valvula, mezcla paralela, entrada y salida. ESTEREO enlazado o M/S.
// ============================================================================================================
namespace s3
{
struct Side { double thrDb = -6, attMs = 30, relS = 0.6, mix = 1, sat = 0.2, scHz = 20, inDb = 0, outDb = 0; };
struct Params { Side a, b; bool ms = false; };

// reduccion estatica (dB) para un exceso 'over' (dB sobre el umbral)
inline double staticGr (double over)
{
    const double os = 3.0 * std::log1p (std::exp (over / 3.0));     // rodilla suave
    const double r = std::min (12.0, 1.2 + 0.35 * os);               // la relacion sube con el exceso
    return os * (1.0 - 1.0 / r);
}

struct Det
{
    BQ sc; double env = 0, gr = 0, hold = 0, aEnvA = 0, aEnvR = 0, aA = 0, aR = 0, aHold = 0;
    void reset() { sc.reset(); env = gr = hold = 0; }
};

class Stage
{
public:
    void prepare (double sr)
    {
        fs = sr;
        for (auto& d : det) { d.aEnvA = 1 - std::exp (-1.0 / (0.0005 * fs)); d.aEnvR = 1 - std::exp (-1.0 / (0.030 * fs)); d.aHold = 1 - std::exp (-1.0 / (1.5 * fs)); }
        for (auto& d : dc) d.prepare (fs);
        set (p, true); reset();
    }
    void reset() { for (auto& d : det) d.reset(); for (auto& d : dc) d.reset(); }
    void set (const Params& n, bool force = false)
    {
        const bool scCh = force || n.a.scHz != p.a.scHz || n.b.scHz != p.b.scHz || n.ms != p.ms;
        p = n;
        for (int i = 0; i < 2; ++i)
        {
            const Side& s = (i == 0 || p.ms) ? (i == 0 ? p.a : p.b) : p.a;
            auto& d = det[(size_t) i];
            d.aA = 1 - std::exp (-1.0 / (clampd (s.attMs, 0.5, 100.0) * 0.001 * fs));
            d.aR = 1 - std::exp (-1.0 / (clampd (s.relS, 0.1, 3.0) * fs));
            if (scCh) { if (s.scHz > 21.0) d.sc.highpass (fs, s.scHz, 0.7071); else d.sc.pass(); d.sc.reset(); }
            inG[(size_t) i] = dbToGain (s.inDb); outG[(size_t) i] = dbToGain (s.outDb);
            k[(size_t) i] = 0.04 + 1.8 * clampd (s.sat, 0.0, 1.0);
            mix[(size_t) i] = clampd (s.mix, 0.0, 1.0); thr[(size_t) i] = s.thrDb;
        }
    }
    inline void step (Det& d, double lvl, double th)
    {
        d.env += (lvl - d.env) * (lvl > d.env ? d.aEnvA : d.aEnvR);
        const double over = 20.0 * std::log10 (d.env + 1.0e-12) - th;
        const double tgt = staticGr (over);
        // soltado que depende del programa: si la reduccion se sostiene, suelta mas lento (la valvula "recuerda")
        d.hold += (d.gr - d.hold) * d.aHold;
        const double rel = d.aR / (1.0 + 0.08 * clampd (d.hold, 0.0, 12.0));
        d.gr += (tgt - d.gr) * (tgt > d.gr ? d.aA : rel);
        d.gr = clampd (d.gr, 0.0, 40.0);
    }
    inline void process (double* v)
    {
        double x[2] { v[0], v[1] };
        if (p.ms) { const double m = 0.5 * (x[0] + x[1]), s = 0.5 * (x[0] - x[1]); x[0] = m; x[1] = s; }
        for (int c = 0; c < 2; ++c) x[c] *= inG[(size_t) (p.ms ? c : 0)];
        if (p.ms)
        {
            step (det[0], std::abs (det[0].sc.process (x[0])), thr[0]);
            step (det[1], std::abs (det[1].sc.process (x[1])), thr[1]);
        }
        else
        {
            const double l = std::max (std::abs (det[0].sc.process (x[0])), std::abs (det[1].sc.process (x[1])));
            step (det[0], l, thr[0]); det[1].gr = det[0].gr;
        }
        for (int c = 0; c < 2; ++c)
        {
            const size_t s = (size_t) (p.ms ? c : 0);
            const double gr = det[(size_t) (p.ms ? c : 0)].gr;
            double y = x[c] * dbToGain (-gr);
            // la valvula se ensucia un poco mas mientras comprime (cambia el bias)
            y = dc[(size_t) c].process (triode (y, k[s] + 0.012 * gr, 0.22));
            const double dry = x[c];
            x[c] = (dry + (y - dry) * mix[s]) * outG[s];
        }
        if (p.ms) { const double m = x[0], s = x[1]; x[0] = m + s; x[1] = m - s; }
        v[0] = x[0]; v[1] = x[1];
    }
    double grDb (int i) const { return det[(size_t) std::clamp (i, 0, 1)].gr; }
private:
    double fs = 88200;
    Params p;
    std::array<Det, 2> det;
    std::array<DcBlock, 2> dc;
    std::array<double, 2> inG { 1, 1 }, outG { 1, 1 }, k { 0.4, 0.4 }, mix { 1, 1 }, thr { -6, -6 };
};
} // namespace s3

// ============================================================================================================
// 04  TRANSFORMADOR DE MASTER: ENTRADA (trim, pasa altos 15-100 Hz) -> EQ (estantes 30-240 Hz / 3-24 kHz,
// +-9 dB) -> COMP DE COLOR (optico: ataque 20 ms, soltado 0.1-1.5 s con memoria, 2:1 o 5:1, mezcla, ganancia,
// filtro de cadena lateral) -> ANCHO (agrega lados por encima de su filtro: los graves quedan en su sitio) ->
// SEDA (azul = graves y medios bajos, roja = medios altos y agudos; ARMONICOS = cuanto satura el hierro)
// -> recorte suave opcional -> SALIDA. Cada seccion con su IN.
// ============================================================================================================
namespace s4
{
struct Params
{
    double trimDb = 0; bool hpfOn = false; double hpf = 25;
    bool eqOn = false; double lsF = 60, lsG = 0, hsF = 12000, hsG = 0;
    bool compOn = false; double scHz = 20, thrDb = 0, relS = 0.4, blend = 1, gainDb = 0; bool ratio5 = false;
    bool widthOn = false; double width = 0, wHpf = 200;
    double red = 0, blue = 0, harm = 0.2; bool clip = false; double outDb = 0;
};

class Stage
{
public:
    void prepare (double sr)
    {
        fs = sr;
        aEnvA = 1 - std::exp (-1.0 / (0.020 * fs)); aEnvR = 1 - std::exp (-1.0 / (0.060 * fs));
        aMem = 1 - std::exp (-1.0 / (3.0 * fs));
        for (auto& d : dc) d.prepare (fs);
        for (auto& i : iron) { i.prepare (fs); i.amt = 0.25; }
        set (p, true); reset();
    }
    void reset()
    {
        for (auto& f : hp) f.reset(); for (auto& f : ls) f.reset(); for (auto& f : hs) f.reset();
        for (auto& f : preL) f.reset(); for (auto& f : preH) f.reset(); for (auto& f : deL) f.reset(); for (auto& f : deH) f.reset();
        sc.reset(); sideHp.reset(); for (auto& d : dc) d.reset(); for (auto& i : iron) i.reset();
        env = gr = mem = 0;
    }
    void set (const Params& n, bool force = false)
    {
        const Params o = p; p = n;
        if (force || n.hpf != o.hpf) for (auto& f : hp) f.highpass (fs, clampd (p.hpf, 15, 100), 0.7071);
        if (force || n.lsF != o.lsF || n.lsG != o.lsG) for (auto& f : ls) f.lowShelf (fs, p.lsF, 0.55, p.lsG);
        if (force || n.hsF != o.hsF || n.hsG != o.hsG) for (auto& f : hs) f.highShelf (fs, p.hsF, 0.55, p.hsG);
        if (force || n.scHz != o.scHz) { if (p.scHz > 21) sc.highpass (fs, p.scHz, 0.7071); else sc.pass(); }
        if (force || n.wHpf != o.wHpf) sideHp.highpass (fs, clampd (p.wHpf, 50, 800), 0.7071);
        if (force || n.red != o.red || n.blue != o.blue)
        {
            const double r = 9.0 * clampd (p.red, 0, 1), b = 9.0 * clampd (p.blue, 0, 1);
            for (auto& f : preH) f.highShelf (fs, 2500.0, 0.6, r); for (auto& f : deH) f.highShelf (fs, 2500.0, 0.6, -r);
            for (auto& f : preL) f.lowShelf (fs, 220.0, 0.6, b); for (auto& f : deL) f.lowShelf (fs, 220.0, 0.6, -b);
        }
        trim = dbToGain (p.trimDb); outG = dbToGain (p.outDb); mk = dbToGain (p.gainDb);
        aR = 1 - std::exp (-1.0 / (clampd (p.relS, 0.1, 1.5) * fs));
        k = 0.05 + 1.6 * clampd (p.harm, 0, 1);
        silkOn = p.red > 0.001 || p.blue > 0.001 || p.harm > 0.001;
    }
    inline void process (double* v)
    {
        double x[2] { v[0] * trim, v[1] * trim };
        for (int c = 0; c < 2; ++c)
        {
            if (p.hpfOn) x[c] = hp[(size_t) c].process (x[c]);
            if (p.eqOn) x[c] = hs[(size_t) c].process (ls[(size_t) c].process (x[c]));
        }
        if (p.compOn)
        {
            // celda optica: detector RMS de la suma, ataque fijo de 20 ms y soltado con memoria
            const double s = sc.process (0.5 * (x[0] + x[1]));
            const double e2 = s * s;
            env += (e2 - env) * (e2 > env ? aEnvA : aEnvR);
            const double lvl = 10.0 * std::log10 (2.0 * env + 1.0e-20);   // RMS de seno = pico
            const double over = lvl - p.thrDb, r = p.ratio5 ? 5.0 : 2.0, kn = 6.0;
            double tgt = 0;
            if (2 * over >= kn) tgt = over * (1 - 1 / r);
            else if (2 * over > -kn) tgt = (1 - 1 / r) * (over + kn / 2) * (over + kn / 2) / (2 * kn);
            mem += (gr - mem) * aMem;
            const double rel = aR / (1.0 + 0.15 * clampd (mem, 0, 10));
            gr += (tgt - gr) * (tgt > gr ? aEnvA : rel);
            const double g = dbToGain (-gr) * mk, b = clampd (p.blend, 0, 1);
            for (auto& xc : x) xc = xc * (1 - b) + xc * g * b;
        }
        else gr = 0;
        if (p.widthOn && p.width > 0.0001)
        {
            const double m = 0.5 * (x[0] + x[1]), s = 0.5 * (x[0] - x[1]);
            const double s2 = s + 2.0 * clampd (p.width, 0, 1) * sideHp.process (s);
            x[0] = m + s2; x[1] = m - s2;
        }
        for (int c = 0; c < 2; ++c)
        {
            double y = x[c];
            if (silkOn)
            {
                y = preL[(size_t) c].process (preH[(size_t) c].process (y));
                y = dc[(size_t) c].process (triode (y, k, 0.25));
                y = deL[(size_t) c].process (deH[(size_t) c].process (y));
            }
            y = iron[(size_t) c].process (y);
            if (p.clip) y = softClip (y, 0.80, 1.0);
            x[c] = y * outG;
        }
        v[0] = x[0]; v[1] = x[1];
    }
    double grDb() const { return gr; }
private:
    double fs = 88200, trim = 1, outG = 1, mk = 1, aEnvA = 0, aEnvR = 0, aR = 0, aMem = 0, k = 0.3;
    double env = 0, gr = 0, mem = 0;
    bool silkOn = true;
    Params p;
    std::array<BQ, 2> hp, ls, hs, preL, preH, deL, deH;
    BQ sc, sideHp;
    std::array<DcBlock, 2> dc;
    std::array<Iron, 2> iron;
};
} // namespace s4

// ============================================================================================================
// 05  EQ M/S CON SATURACION: 3 bandas por lado (graves 30-400 Hz, medios 220 Hz-2.5 kHz, agudos 2-15 kHz,
// 8 frecuencias fijas cada una) con BOOST y CUT separados en serie (el corte es mas angosto: se pueden usar
// los dos a la vez), Q, y SAT: una valvula en paralelo solo sobre lo que agrega el boost (depende del nivel).
// Pasa altos 20/35/40/100 Hz, x2 (dobla el rango a +-16 dB), atenuador 0-4 dB, ESTEREO o M/S, solo de M o S.
// ============================================================================================================
namespace s5
{
inline double lowHz (int i) { static const double f[8] { 30, 50, 70, 100, 140, 200, 280, 400 }; return f[std::clamp (i, 0, 7)]; }
inline double midHz (int i) { static const double f[8] { 220, 330, 460, 650, 900, 1200, 1800, 2500 }; return f[std::clamp (i, 0, 7)]; }
inline double highHz (int i) { static const double f[8] { 2000, 3500, 5000, 6500, 8000, 10000, 12000, 15000 }; return f[std::clamp (i, 0, 7)]; }
inline double hpfHz (int i) { static const double f[5] { 0, 20, 35, 40, 100 }; return f[std::clamp (i, 0, 4)]; }
struct Band { int f = 3; double boost = 0, cut = 0, q = 1.0; bool sat = false; };
struct Side { Band b[3]; };
struct Params { Side a, b; bool ms = false, x2 = false, soloM = false, soloS = false; int hpf = 0; double attDb = 0; };

struct Chain
{
    BQ hp, cut[3], boost[3]; DcBlock dc[3]; bool sat[3] { false, false, false }, boosting[3] { false, false, false };
    void reset() { hp.reset(); for (auto& c : cut) c.reset(); for (auto& b : boost) b.reset(); for (auto& d : dc) d.reset(); }
    void design (double fs, const Side& s, int hpf, double mult)
    {
        if (hpfHz (hpf) > 0) hp.highpass (fs, hpfHz (hpf), 0.7071); else hp.pass();
        for (int i = 0; i < 3; ++i)
        {
            const Band& b = s.b[i];
            const double f = i == 0 ? lowHz (b.f) : (i == 1 ? midHz (b.f) : highHz (b.f));
            const double q = clampd (b.q, 0.3, 6.0);
            cut[i].peak (fs, f * (i == 0 ? 1.15 : 1.0), q * 1.6, -clampd (b.cut, 0, 8) * mult);
            const double bg = clampd (b.boost, 0, 8) * mult;
            if (i == 0) boost[i].lowShelf (fs, f, 0.35 + 0.15 * q, bg);
            else if (i == 2) boost[i].highShelf (fs, f, 0.35 + 0.15 * q, bg);
            else boost[i].peak (fs, f, q, bg);
            sat[i] = b.sat; boosting[i] = bg > 1.0e-4;
        }
    }
    inline double process (double x)
    {
        x = hp.process (x);
        for (int i = 0; i < 3; ++i)
        {
            x = cut[i].process (x);
            const double y = boost[i].process (x);
            if (sat[i] && boosting[i]) x = x + dc[i].process (triode (y - x, 1.6, 0.30));
            else x = y;
        }
        return x;
    }
};

class Stage
{
public:
    void prepare (double sr) { fs = sr; for (auto& c : ch) for (auto& d : c.dc) d.prepare (fs); set (p, true); reset(); }
    void reset() { for (auto& c : ch) c.reset(); }
    void set (const Params& n, bool force = false)
    {
        const bool same = ! force && std::memcmp (&n, &p, sizeof (Params)) == 0;
        p = n; att = dbToGain (-clampd (p.attDb, 0, 4));
        if (same) return;
        const double mult = p.x2 ? 2.0 : 1.0;
        ch[0].design (fs, p.a, p.hpf, mult); ch[1].design (fs, p.ms ? p.b : p.a, p.hpf, mult);
    }
    inline void process (double* v)
    {
        double x0 = v[0], x1 = v[1];
        if (p.ms)
        {
            double m = ch[0].process (0.5 * (x0 + x1)), s = ch[1].process (0.5 * (x0 - x1));
            if (p.soloM && ! p.soloS) s = 0; else if (p.soloS && ! p.soloM) { v[0] = s * att; v[1] = s * att; return; }
            x0 = m + s; x1 = m - s;
        }
        else { x0 = ch[0].process (x0); x1 = ch[1].process (x1); }
        v[0] = x0 * att; v[1] = x1 * att;
    }
private:
    double fs = 88200, att = 1;
    Params p;
    std::array<Chain, 2> ch;
};
} // namespace s5
} // namespace tmr
