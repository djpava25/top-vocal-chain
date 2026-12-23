#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// ============================================================================================================
// TOP FINAL RACK (AnalogHM): rack de masterizacion final, pensado para dar el volumen final sin destruir la mezcla.
//
// Cadena (todo a 4x en doble precision; el procesador hace el sobremuestreo):
//   01 PREP-1  matriz M/S: ajuste de entrada, graves en mono (filtro LR4 solo en el Side) y ancho
//   02 PEQ-2   EQ pasiva con salida de valvula: el "truco" de subir y atenuar graves a la vez, medios, campana de
//              agudos con ancho y estante de atenuacion; la valvula y el transformador dan color sin cambiar volumen
//   03 BC-2    compresor de bus VCA: detector "dominante" (manda el canal mas fuerte), filtro de cadena lateral
//              para que el 808 no bombee, rodilla que cambia con la relacion, soltado automatico de dos etapas
//   04 TM-30   maquina de cinta de master: pre/de-enfasis reales (NAB 50 us a 15 ips, AES 17.5 us a 30 ips), por eso
//              los agudos saturan antes que los graves; saturacion magnetica, BIAS y el golpe de cabeza en graves
//   05 CL-1    recortador: afeita los picos cortos antes del limitador (REPARTO = cuantos dB le deja al limitador)
//   06 LM-4    limitador de pared con anticipacion: minimo deslizante + soltado de dos etapas + promedio en
//              cascada; por construccion nunca pasa del techo en la frecuencia sobremuestreada
//   Despues de bajar a la frecuencia original: guardia de true peak (interpolacion 4x, como BS.1770) para los
//   picos entre muestras que deja el filtro, dither opcional y medicion de sonoridad.
// ============================================================================================================
namespace tfr
{
constexpr double PI = 3.14159265358979323846;
inline double dbToGain (double db) { return std::pow (10.0, db / 20.0); }
inline double gainToDb (double g) { return 20.0 * std::log10 (std::max (g, 1.0e-12)); }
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
    // estante de primer orden con constante de tiempo (como las curvas de enfasis de las maquinas de cinta)
    // grabacion: H(s) = (1 + s*T1) / (1 + s*T1/g) sube 'db' por encima de 1/(2 pi T1);
    // reproduccion (inverse = true): la inversa exacta, asi grabar + reproducir es plano en nivel bajo
    void tauShelf (double fs, double tauUs, double db, bool inverse = false)
    {
        const double T1 = tauUs * 1.0e-6, g = dbToGain (db), T2 = T1 / g;
        const double c = 2.0 * fs;                     // transformacion bilineal
        const double tz = inverse ? T2 : T1, tp = inverse ? T1 : T2;
        set (1 + c * tz, 1 - c * tz, 0, 1 + c * tp, 1 - c * tp, 0);
    }
};

// ---------------------------------------------------------------- valvula (triodo): pendiente 1 en reposo
// la asimetria (bias) da sobre todo 2do armonico; el DC que deja se quita despues
inline double triode (double x, double k, double bias)
{
    if (k < 1.0e-4) return x;
    const double t0 = std::tanh (k * bias), d = 1.0 - t0 * t0;
    return (std::tanh (k * (x + bias)) - t0) / (k * d);
}
// copia solo los coeficientes (el estado sigue: sin clics al mover una perilla)
inline void coef (BQ& d, const BQ& s) { d.b0 = s.b0; d.b1 = s.b1; d.b2 = s.b2; d.a1 = s.a1; d.a2 = s.a2; }
struct DcBlock { BQ f; void prepare (double fs, double hz = 5.0) { f.highpass1 (fs, hz); f.reset(); } inline double process (double x) { return f.process (x); } void reset() { f.reset(); } };

// rampa de encendido (sin clics al prender/apagar un equipo)
struct Ramp
{
    double v = 1, tgt = 1, step = 0.001;
    void prepare (double fs) { step = 1.0 / (0.03 * fs); }
    void set (bool on, bool force = false) { tgt = on ? 1.0 : 0.0; if (force) v = tgt; }
    inline double next() { if (v < tgt) v = std::min (tgt, v + step); else if (v > tgt) v = std::max (tgt, v - step); return v; }
};

// ============================================================================================================
// 01  PREP-1: matriz M/S. Graves en mono: el Side pasa por un pasa altos Linkwitz-Riley de 4to orden, asi lo que
// queda debajo de la frecuencia es mono (el 808 y el bombo no se mueven de lado y el limitador no gasta techo en
// graves desfasados). ANCHO: ganancia del Side por encima de esa frecuencia (100 % = igual).
// ============================================================================================================
namespace prep
{
struct Params { double trimDb = 0, monoHz = 20, width = 1.0; };
class Stage
{
public:
    void prepare (double sr) { fs = sr; for (auto& d : dc) d.prepare (fs, 4.0); set (p, true); reset(); }
    void reset() { hp1.reset(); hp2.reset(); for (auto& d : dc) d.reset(); }
    void set (const Params& n, bool force = false)
    {
        const bool fch = force || std::abs (n.monoHz - p.monoHz) > 1.0e-6;
        p = n; trim = dbToGain (p.trimDb);
        if (fch) { mono = p.monoHz > 20.5; if (mono) { hp1.highpass (fs, p.monoHz, 0.7071067811865476); hp2 = hp1; } hp1.reset(); hp2.reset(); }
    }
    inline void process (double* v)
    {
        const double l = dc[0].process (v[0] * trim), r = dc[1].process (v[1] * trim);
        const double m = 0.5 * (l + r);
        double s = 0.5 * (l - r);
        if (mono) s = hp2.process (hp1.process (s));
        s *= p.width;
        v[0] = m + s; v[1] = m - s;
    }
private:
    double fs = 192000, trim = 1; bool mono = false;
    Params p; BQ hp1, hp2; std::array<DcBlock, 2> dc;
};
} // namespace prep

// ============================================================================================================
// 02  PEQ-2: EQ pasiva de valvulas.
//  GRAVES  20/30/60/100 Hz. BOOST (0-10) es un estante ancho y resonante; ATTEN (0-10) es un estante de corte con
//          el codo un poco mas arriba (x1.6) y algo mas fuerte por paso. Por eso, usados a la vez, queda la
//          subida abajo y una cuenca justo encima: graves llenos pero sin barro (el truco clasico de los pasivos).
//  MEDIOS  300 Hz - 5 kHz, +/-6 dB, campana ancha (para adelantar o sentar la voz sin tocar el bajo).
//  AGUDOS  campana 3-16 kHz con ANCHO (1 = estrecha, 10 = muy ancha) y ATTEN en estante 5/10/20 kHz.
//  TUBO    empuja la etapa de salida de valvula + transformador (graves saturan antes que agudos). Pendiente 1:
//          girarlo da color y densidad, no volumen.
// ============================================================================================================
namespace peq
{
inline double lowHz (int i) { static const double f[4] { 20, 30, 60, 100 }; return f[std::clamp (i, 0, 3)]; }
inline double midHz (int i) { static const double f[5] { 300, 700, 1500, 3000, 5000 }; return f[std::clamp (i, 0, 4)]; }
inline double highHz (int i) { static const double f[7] { 3000, 4000, 5000, 8000, 10000, 12000, 16000 }; return f[std::clamp (i, 0, 6)]; }
inline double attHz (int i) { static const double f[3] { 5000, 10000, 20000 }; return f[std::clamp (i, 0, 2)]; }
struct Params { int lf = 2, mf = 2, hf = 4, haf = 1; double lb = 0, la = 0, mg = 0, hbw = 5, hb = 0, ha = 0, tube = 2; };

struct Chain
{
    BQ lb, la, md, hb, ha;
    void reset() { lb.reset(); la.reset(); md.reset(); hb.reset(); ha.reset(); }
    inline double process (double x) { return ha.process (hb.process (md.process (la.process (lb.process (x))))); }
};
class Stage
{
public:
    void prepare (double sr)
    {
        fs = sr;
        for (auto& d : dc) d.prepare (fs);
        for (auto& l : ironLp) l.lowpass1 (fs, 90.0);
        for (auto& l : xf) l.lowpass1 (fs, 60000.0);
        set (p, true); reset();
    }
    void reset() { for (auto& c : ch) c.reset(); for (auto& d : dc) d.reset(); for (auto& l : ironLp) l.reset(); for (auto& l : xf) l.reset(); }
    void set (const Params& n, bool force = false)
    {
        const bool same = ! force && n.lf == p.lf && n.mf == p.mf && n.hf == p.hf && n.haf == p.haf && n.lb == p.lb && n.la == p.la
                          && n.mg == p.mg && n.hbw == p.hbw && n.hb == p.hb && n.ha == p.ha;
        p = n;
        k = 0.06 + 0.11 * clampd (p.tube, 0, 10);                        // 0 -> casi limpio, 10 -> valvula empujada
        iron = 0.10 + 0.05 * clampd (p.tube, 0, 10);
        if (same) return;
        Chain c;
        const double f = lowHz (p.lf);
        c.lb.lowShelf (fs, f, 0.78, 1.40 * clampd (p.lb, 0, 10));
        c.la.lowShelf (fs, f * 2.2, 0.50, -1.50 * clampd (p.la, 0, 10));
        c.md.peak (fs, midHz (p.mf), 0.8, clampd (p.mg, -6, 6));
        const double q = 2.6 * std::pow (0.4 / 2.6, (clampd (p.hbw, 1, 10) - 1.0) / 9.0);   // ancho 1 = Q 2.6, 10 = Q 0.4
        c.hb.peak (fs, highHz (p.hf), q, 1.0 * clampd (p.hb, 0, 10));
        c.ha.highShelf (fs, attHz (p.haf), 0.55, -1.0 * clampd (p.ha, 0, 10));
        for (auto& x : ch) { coef (x.lb, c.lb); coef (x.la, c.la); coef (x.md, c.md); coef (x.hb, c.hb); coef (x.ha, c.ha); }
    }
    inline void process (double* v)
    {
        for (int c = 0; c < 2; ++c)
        {
            double y = ch[(size_t) c].process (v[c]);
            // salida de valvula (12AU7) + transformador: el hierro satura primero los graves
            y = dc[(size_t) c].process (triode (y, k, 0.22));
            const double lo = ironLp[(size_t) c].process (y);
            y = y - lo + std::tanh (iron * lo) / iron;
            v[c] = xf[(size_t) c].process (y);
        }
    }
private:
    double fs = 192000, k = 0.2, iron = 0.2;
    Params p;
    std::array<Chain, 2> ch;
    std::array<DcBlock, 2> dc;
    std::array<BQ, 2> ironLp, xf;
};
} // namespace peq

// ============================================================================================================
// 03  BC-2: compresor de bus VCA ("pegamento").
//  Detector dominante: cada lado se rectifica por separado y manda el mas fuerte (no se mueve la imagen).
//  Relacion 1.5 / 2 / 4 / 10 con rodilla mas suave cuanto mas baja la relacion. Ataque 0.1-30 ms, soltado
//  0.1 / 0.3 / 0.6 / 1.2 s o AUTO: dos etapas (una rapida que suelta los golpes y una lenta que solo crece si la
//  compresion se sostiene: no bombea en lo denso y no aplasta los golpes). Filtro de cadena lateral 12 dB/oct
//  (20 = apagado) para que el 808 no mande el compresor. MEZCLA paralela y MAKE-UP. VCA limpia.
// ============================================================================================================
namespace bc
{
inline double ratioOf (int i) { static const double r[4] { 1.5, 2.0, 4.0, 10.0 }; return r[std::clamp (i, 0, 3)]; }
inline double attackMs (int i) { static const double a[6] { 0.1, 0.3, 1.0, 3.0, 10.0, 30.0 }; return a[std::clamp (i, 0, 5)]; }
inline double releaseS (int i) { static const double r[5] { 0.1, 0.3, 0.6, 1.2, -1.0 }; return r[std::clamp (i, 0, 4)]; }
struct Params { double thrDb = -12, scHz = 20, mix = 1.0, makeupDb = 0; int ratio = 1, att = 4, rel = 4; };

// reduccion estatica (dB) para un nivel (dB) con rodilla cuadratica
inline double staticGr (double lvl, double thr, double ratio, double knee)
{
    const double over = lvl - thr, sl = 1.0 - 1.0 / ratio;
    if (2.0 * over <= -knee) return 0.0;
    if (2.0 * over >= knee) return over * sl;
    const double t = over + knee * 0.5;
    return sl * t * t / (2.0 * knee);
}
class Stage
{
public:
    void prepare (double sr) { fs = sr; set (p, true); reset(); }
    void reset() { for (auto& f : sc) f.reset(); env = 0; grF = grS = 0; gr = 0; }
    void set (const Params& n, bool force = false)
    {
        const bool fch = force || n.scHz != p.scHz;
        const bool tch = force || n.att != p.att || n.rel != p.rel;
        p = n;
        ratio = ratioOf (p.ratio);
        knee = ratio <= 1.6 ? 8.0 : (ratio <= 2.1 ? 6.0 : (ratio <= 4.1 ? 4.0 : 2.0));
        mk = dbToGain (p.makeupDb);
        kneeLin = dbToGain (p.thrDb - knee * 0.5);
        if (fch)
        {
            scOn = p.scHz > 20.5;
            for (auto& f : sc) { f.highpass (fs, std::max (21.0, p.scHz), 0.7071); f.reset(); }
        }
        if (tch)
        {
            auto co = [this] (double sec) { return 1.0 - std::exp (-1.0 / (std::max (1.0e-5, sec) * fs)); };
            const double at = attackMs (p.att) * 0.001, rs = releaseS (p.rel);
            aA = co (at);
            autoRel = rs < 0;
            aR = co (autoRel ? 0.10 : rs);
            aSA = co (std::max (0.08, at * 8.0)); aSR = co (1.5);
            aEnv = co (0.0004);   // detector: casi pico (0.4 ms) para que el ataque lo marque la perilla
        }
    }
    inline void process (double* v)
    {
        double d0 = v[0], d1 = v[1];
        if (scOn) { d0 = sc[0].process (d0); d1 = sc[1].process (d1); }
        const double pk = std::max (std::abs (d0), std::abs (d1));           // canal dominante
        env = pk > env ? pk : env + (pk - env) * aEnv;
        const double tgt = env <= kneeLin ? 0.0 : staticGr (gainToDb (env + 1.0e-12), p.thrDb, ratio, knee);
        // etapa rapida (ataque de la perilla, soltado de la perilla o 100 ms en AUTO)
        grF += (tgt - grF) * (tgt > grF ? aA : aR);
        double g = grF;
        if (autoRel)
        {
            grS += (tgt - grS) * (tgt > grS ? aSA : aSR);            // se carga lento y suelta lento
            g = std::max (grF, 0.85 * grS);                           // lo sostenido suelta lento, los golpes rapido
        }
        gr = g;
        const double gain = dbToGain (-g) * mk;
        // MEZCLA paralela: la parte seca no lleva make-up (como un bus paralelo real)
        const double gg = p.mix < 0.9999 ? p.mix * gain + (1.0 - p.mix) : gain;
        v[0] *= gg; v[1] *= gg;
    }
    double grDb() const { return gr; }
private:
    double fs = 192000, ratio = 2, knee = 6, mk = 1, kneeLin = 0.1;
    double aA = 0, aR = 0, aSA = 0, aSR = 0, aEnv = 0, env = 0, grF = 0, grS = 0, gr = 0;
    bool scOn = false, autoRel = true;
    Params p;
    std::array<BQ, 2> sc;
};
} // namespace bc

// ============================================================================================================
// 04  TM-30: maquina de cinta de master (1/2 pulgada).
//  VELOCIDAD 15 ips (curva NAB, 50 us -> 3.2 kHz) o 30 ips (curva AES, 17.5 us -> 9.1 kHz). La grabacion
//  levanta los agudos antes de la cinta y la reproduccion los baja despues: por eso los platillos y las eses
//  saturan antes que el bajo (la "compresion de agudos" de la cinta).
//  GOLPE DE CABEZA: subida de graves que depende de la velocidad (a 15 ips mas abajo y mas gorda; a 30 ips mas
//  arriba, mas plana y con el corte de graves un poco antes).
//  NIVEL: cuanto se pega a la cinta (el volumen de salida se compensa: es color y densidad, no volumen).
//  BIAS: sobre-bias (+) = mas suave y un poco menos brillo; sub-bias (-) = mas distorsion y el "agarre" de la
//  histeresis en nivel bajo (el bias real existe para quitar ese agarre).
// ============================================================================================================
namespace tape
{
struct Params { double levelDb = 0, bias = 0; int speed = 1; };   // speed 0 = 15 ips, 1 = 30 ips
class Stage
{
public:
    void prepare (double sr) { fs = sr; set (p, true); reset(); }
    void reset() { for (auto& c : ch) { c.pre.reset(); c.de.reset(); c.bump.reset(); c.dip.reset(); c.hp.reset(); c.lp.reset(); c.dc.reset(); c.m = 0; } }
    void set (const Params& n, bool force = false)
    {
        const bool fch = force || n.speed != p.speed || n.bias != p.bias;
        p = n;
        drive = dbToGain (p.levelDb + 3.0);           // 0 dB de NIVEL ya pega un poco (cinta calibrada caliente)
        const double b = clampd (p.bias, -1, 1);
        k = 0.55 + 0.15 * b * -1.0;                   // sub-bias: rodilla mas dura
        w = 0.0010 + 0.0040 * std::max (0.0, -b);     // ancho del "agarre" de histeresis
        if (! fch) return;
        const bool s15 = p.speed == 0;
        Ch c;
        const double tau = s15 ? 50.0 : 17.5;
        c.pre.tauShelf (fs, tau, 8.0); c.de.tauShelf (fs, tau, 8.0, true);
        if (s15) { c.bump.peak (fs, 48, 1.1, 1.4); c.dip.peak (fs, 105, 1.4, -0.6); c.hp.highpass (fs, 16, 0.6); }
        else     { c.bump.peak (fs, 85, 1.2, 0.9); c.dip.peak (fs, 180, 1.5, -0.5); c.hp.highpass (fs, 26, 0.6); }
        c.lp.lowpass (fs, (s15 ? 24000.0 : 34000.0) * (1.0 - 0.12 * std::max (0.0, b)), 0.7071);
        for (auto& x : ch) { coef (x.pre, c.pre); coef (x.de, c.de); coef (x.bump, c.bump); coef (x.dip, c.dip); coef (x.hp, c.hp); coef (x.lp, c.lp); x.dc.prepare (fs); }
    }
    inline void process (double* v)
    {
        for (int i = 0; i < 2; ++i)
        {
            auto& c = ch[(size_t) i];
            double x = c.pre.process (v[i] * drive);
            // histeresis simple (operador "play"): la magnetizacion se queda agarrada +/- w hasta que la senal la empuja
            if (x > c.m + w) c.m = x - w; else if (x < c.m - w) c.m = x + w;
            const double h = x + 0.35 * (c.m - x);
            // saturacion magnetica (simetrica: sobre todo 3er armonico)
            double y = std::tanh (k * h) / k;
            y = c.de.process (y) / drive;
            y = c.lp.process (c.hp.process (c.dip.process (c.bump.process (y))));
            v[i] = c.dc.process (y);
        }
    }
private:
    struct Ch { BQ pre, de, bump, dip, hp, lp; DcBlock dc; double m = 0; };
    double fs = 192000, drive = 1, k = 0.55, w = 0.001;
    Params p;
    std::array<Ch, 2> ch;
};
} // namespace tape

// ============================================================================================================
// 05  CL-1: recortador antes del limitador. El limitador baja TODO cada vez que pega un golpe; el recortador
// afeita solo la punta de ese golpe (sin ataque ni soltado), y el limitador se queda con menos trabajo.
// REPARTO: cuantos dB sobre el techo deja pasar hacia el limitador (0 = todo lo hace el recortador, 6 = el
// recortador solo toca lo extremo). RODILLA: 0 = recorte duro, 100 = curva suave que empieza 6 dB antes.
// ============================================================================================================
namespace clip
{
struct Params { double shareDb = 2.0, knee = 0.35; };
inline double soft (double x, double thr, double kneeDb)
{
    const double a = std::abs (x);
    if (kneeDb < 0.05) return a > thr ? std::copysign (thr, x) : x;
    const double kn = thr * dbToGain (-kneeDb);
    if (a <= kn) return x;
    const double r = thr - kn;
    return std::copysign (kn + r * std::tanh ((a - kn) / r), x);
}
class Stage
{
public:
    void prepare (double) {}
    void reset() { shaved = 0; }
    void set (const Params& n, double ceilingGain) { p = n; thr = ceilingGain * dbToGain (clampd (p.shareDb, 0, 6)); kneeDb = 6.0 * clampd (p.knee, 0, 1); kn = thr * dbToGain (-kneeDb); }
    inline void process (double* v)
    {
        for (int i = 0; i < 2; ++i)
        {
            const double a = std::abs (v[i]);
            if (a <= kn) continue;
            const double y = soft (v[i], thr, kneeDb);
            shaved = std::max (shaved, a / std::max (1.0e-9, std::abs (y)));
            v[i] = y;
        }
    }
    double takeShavedDb() { const double d = gainToDb (std::max (1.0, shaved)); shaved = 0; return d; }
private:
    Params p; double thr = 1, kneeDb = 2, kn = 0.5, shaved = 0;
};
} // namespace clip

// ============================================================================================================
// Motor de limitador de pared (sirve al LM-4 y a la guardia de true peak).
//  1. ganancia necesaria por muestra: g = min (1, techo / |x|) (enlace estereo ajustable)
//  2. minimo deslizante en una ventana de N muestras (mira N-1 hacia adelante)
//  3. soltado en dB de dos etapas: rapida (los golpes sueltan enseguida) y lenta (lo sostenido no bombea)
//  4. promedio en cascada (2 cajas, largo total N): la bajada empieza antes del pico como una curva suave
//  Como cada promedio solo mezcla valores menores o iguales que la ganancia necesaria de la muestra que se
//  esta tocando, la salida nunca pasa del techo (no hay "overshoot").
// ============================================================================================================
class SlidingMin
{
public:
    void prepare (int maxN) { cap = std::max (2, maxN + 2); val.assign ((size_t) cap, 1.0); idx.assign ((size_t) cap, 0); clear(); }
    void clear() { head = tail = 0; t = 0; }
    inline double push (double x, int N)
    {
        // cola monotona (indices crecientes, valores crecientes): el frente es el minimo de la ventana
        while (size() > 0 && val[(size_t) back()] >= x) tail = (tail - 1 + cap) % cap;
        val[(size_t) tail] = x; idx[(size_t) tail] = t; tail = (tail + 1) % cap;
        while (idx[(size_t) head] <= t - N) head = (head + 1) % cap;
        ++t;
        return val[(size_t) head];
    }
private:
    int size() const { return (tail - head + cap) % cap; }
    int back() const { return (tail - 1 + cap) % cap; }
    std::vector<double> val; std::vector<int64_t> idx;
    int cap = 2, head = 0, tail = 0; int64_t t = 0;
};
class BoxAvg
{
public:
    void prepare (int maxN) { buf.assign ((size_t) std::max (1, maxN), 1.0); N = 1; clear(); }
    void clear() { std::fill (buf.begin(), buf.end(), 1.0); sum = (double) N; pos = 0; cnt = 0; }
    void setLength (int n)
    {
        n = std::clamp (n, 1, (int) buf.size());
        if (n == N) return;
        double m = 1.0; for (int i = 0; i < N; ++i) m = std::min (m, buf[(size_t) i]);   // conservador: nunca sube la ganancia
        N = n; std::fill (buf.begin(), buf.end(), m); sum = m * (double) N; pos = 0; cnt = 0;
    }
    inline double push (double x)
    {
        sum += x - buf[(size_t) pos]; buf[(size_t) pos] = x; if (++pos >= N) pos = 0;
        if (++cnt >= 4096) { cnt = 0; sum = 0; for (int i = 0; i < N; ++i) sum += buf[(size_t) i]; }   // sin deriva
        return sum / (double) N;
    }
private:
    std::vector<double> buf; double sum = 1; int N = 1, pos = 0, cnt = 0;
};

class Brickwall
{
public:
    // maxN: ventana maxima (la latencia fija es maxN-1 muestras)
    void prepare (double sr, int maxN)
    {
        fs = sr; maxWin = std::max (2, maxN); delay = maxWin - 1;
        for (int c = 0; c < 2; ++c)
        {
            mins[(size_t) c].prepare (maxWin); a1[(size_t) c].prepare (maxWin); a2[(size_t) c].prepare (maxWin);
            audio[(size_t) c].assign ((size_t) std::max (1, delay + 1), 0.0);
            gdl[(size_t) c].assign ((size_t) std::max (1, maxWin + 1), 1.0);
        }
        setWindow (maxWin); setRelease (0.15, 0.010, 0.6); reset();
    }
    void reset()
    {
        for (int c = 0; c < 2; ++c) { mins[(size_t) c].clear(); a1[(size_t) c].clear(); a2[(size_t) c].clear(); std::fill (audio[(size_t) c].begin(), audio[(size_t) c].end(), 0.0); std::fill (gdl[(size_t) c].begin(), gdl[(size_t) c].end(), 1.0); fast[(size_t) c] = slow[(size_t) c] = 0; }
        apos = 0; gpos = 0; grNow = 0;
    }
    int latency() const { return delay; }
    void setWindow (int n)
    {
        n = std::clamp (n, 2, maxWin);
        if (n == N) return;
        N = n; n1 = (N + 1) / 2 + 1; n2 = N + 1 - n1; if (n2 < 1) { n2 = 1; n1 = N; }
        for (int c = 0; c < 2; ++c) { a1[(size_t) c].setLength (n1); a2[(size_t) c].setLength (n2); }
        gextra = delay - (N - 1);
    }
    // slowSec: soltado de la etapa lenta; fastSec: de la rapida; slowAttackSec: cuanto tarda la lenta en cargarse
    void setRelease (double slowSec, double fastSec, double slowAttackSec)
    {
        auto co = [this] (double s) { return 1.0 - std::exp (-1.0 / (std::max (1.0e-5, s) * fs)); };
        aFast = co (fastSec); aSlowR = co (slowSec); aSlowA = co (slowAttackSec);
    }
    void setCeiling (double g) { ceil = g; }
    void setLink (double l) { link = clampd (l, 0, 1); }
    // need: ganancia necesaria ya calculada por canal (para la guardia, que mide true peak); x: audio a demorar
    inline void processNeed (double* x, const double* need)
    {
        const double lk = std::min (need[0], need[1]);
        double gmin = 1.0;
        for (int c = 0; c < 2; ++c)
        {
            const double nd = link * lk + (1.0 - link) * need[c];
            const double h = mins[(size_t) c].push (nd, N);
            const double hd = h >= 1.0 ? 0.0 : -gainToDb (h);                 // dB de reduccion necesaria (>= 0)
            double& f = fast[(size_t) c]; double& s = slow[(size_t) c];
            f = hd > f ? hd : f + (hd - f) * aFast;
            s += (hd - s) * (hd > s ? aSlowA : aSlowR);
            const double rd = std::max (f, std::min (s, f + 24.0));
            const double r = rd > 1.0e-7 ? dbToGain (-rd) : 1.0;
            double gsm = a2[(size_t) c].push (a1[(size_t) c].push (r));
            // demora extra de la ganancia cuando la ventana es mas corta que la maxima
            auto& gd = gdl[(size_t) c];
            if (gextra > 0) { const double o = gd[(size_t) gpos]; gd[(size_t) gpos] = gsm; gsm = o; }
            auto& ab = audio[(size_t) c];
            const double old = ab[(size_t) apos]; ab[(size_t) apos] = x[c];
            x[c] = old * gsm;
            gmin = std::min (gmin, gsm);
        }
        if (delay > 0 && ++apos >= delay) apos = 0;
        if (delay == 0) apos = 0;
        if (gextra > 0 && ++gpos >= gextra) gpos = 0;
        grNow = std::max (grNow, -gainToDb (gmin));
    }
    inline void process (double* x)
    {
        const double need[2] { std::min (1.0, ceil / std::max (1.0e-12, std::abs (x[0]))), std::min (1.0, ceil / std::max (1.0e-12, std::abs (x[1]))) };
        processNeed (x, need);
    }
    double takeGrDb() { const double g = grNow; grNow = 0; return g; }
private:
    double fs = 192000, ceil = 1, link = 1, aFast = 0, aSlowA = 0, aSlowR = 0, grNow = 0;
    int maxWin = 2, delay = 1, N = 0, n1 = 1, n2 = 1, gextra = 0, apos = 0, gpos = 0;
    std::array<SlidingMin, 2> mins; std::array<BoxAvg, 2> a1, a2;
    std::array<std::vector<double>, 2> audio, gdl;
    std::array<double, 2> fast {}, slow {};
};

// ============================================================================================================
// 06  LM-4: limitador final. EMPUJE (lo que sube el volumen), TECHO, ATAQUE (largo de la anticipacion), SOLTADO,
// ENLACE estereo y ESTILO:
//   TRANSPARENTE: la etapa rapida casi igual que la lenta, enlace total -> sin distorsion en graves
//   GOLPE: suelta los golpes rapido (6 ms) y deja la etapa lenta para lo sostenido -> mas pegada
//   DENSO: soltado muy rapido (2.5 ms) y lenta corta -> mas volumen, mas densidad (y algo de distorsion)
// ============================================================================================================
namespace lim
{
struct Params { double pushDb = 0, ceilDb = -1.0, attMs = 1.5, relMs = 150, link = 1.0; int style = 1; };
class Stage
{
public:
    static constexpr double maxAttMs = 5.0;
    void prepare (double sr, int baseDivisor)
    {
        fs = sr;
        // ventana maxima con latencia multiplo del factor de sobremuestreo (latencia entera a la frecuencia base)
        int d = (int) std::ceil (maxAttMs * 0.001 * fs);
        d = ((d + baseDivisor - 1) / baseDivisor) * baseDivisor;
        bw.prepare (fs, d + 1);
        aPush = 1.0 - std::exp (-1.0 / (0.02 * fs));
        set (p, true); bw.reset();
    }
    int latency() const { return bw.latency(); }
    void reset() { bw.reset(); }
    void set (const Params& n, bool force = false)
    {
        const bool rch = force || n.relMs != p.relMs || n.style != p.style || n.attMs != p.attMs;
        p = n;
        push = dbToGain (clampd (p.pushDb, 0, 24));
        ceil = dbToGain (clampd (p.ceilDb, -6, 0)) * dbToGain (-0.10);    // la guardia final cubre los ultimos 0.1 dB
        bw.setCeiling (off ? 1.0e6 : ceil);
        bw.setLink (p.style == 0 ? 1.0 : p.link);
        bw.setWindow ((int) std::round (clampd (p.attMs, 0.3, maxAttMs) * 0.001 * fs) + 1);
        if (rch)
        {
            const double rel = clampd (p.relMs, 10, 1000) * 0.001;
            if (p.style == 0)      bw.setRelease (rel, rel * 0.6, 0.080);
            else if (p.style == 1) bw.setRelease (rel, 0.006, 0.060);
            else                   bw.setRelease (rel * 0.5, 0.0025, 0.040);
        }
    }
    // apagado: misma demora (la latencia no cambia), sin empuje ni limite
    void bypass (bool b) { off = b; bw.setCeiling (off ? 1.0e6 : ceil); }
    void snapPush() { pushCur = off ? 1.0 : push; }
    // el EMPUJE va antes del recortador (el recortador afeita lo que el empuje lleva sobre el techo)
    inline void applyPush (double* v)
    {
        const double tgt = off ? 1.0 : push;
        pushCur += (tgt - pushCur) * aPush;
        v[0] *= pushCur; v[1] *= pushCur;
    }
    inline void process (double* v) { bw.process (v); }
    double takeGrDb() { return bw.takeGrDb(); }
    double ceilingGain() const { return ceil; }
private:
    double fs = 192000, push = 1, pushCur = 1, aPush = 0.0002, ceil = 1;
    bool off = false;
    Params p; Brickwall bw;
};
} // namespace lim

// ============================================================================================================
// Guardia de true peak (a la frecuencia original, despues del filtro de bajada): interpola x4 cada muestra con
// un FIR polifasico (el metodo de BS.1770) y baja la ganancia con el mismo motor de pared, ventana corta.
// ============================================================================================================
class TruePeakGuard
{
public:
    static constexpr int taps = 12, phases = 4, center = 6;   // el FIR mira 'center' muestras hacia atras
    void prepare (double sr)
    {
        fs = sr;
        const int N = taps * phases;
        std::array<double, taps * phases> c {};
        for (int n = 0; n < N; ++n)
        {
            const double t = ((double) n - (N - 1) * 0.5) / phases;
            const double sinc = std::abs (t) < 1e-9 ? 1.0 : std::sin (PI * t) / (PI * t);
            const double w = 0.42 - 0.5 * std::cos (2 * PI * n / (N - 1)) + 0.08 * std::cos (4 * PI * n / (N - 1));
            c[(size_t) n] = sinc * w;
        }
        for (int p = 0; p < phases; ++p)
        {
            double s = 0;
            for (int k = 0; k < taps; ++k) s += c[(size_t) (p + k * phases)];
            for (int k = 0; k < taps; ++k) h[(size_t) p][(size_t) k] = c[(size_t) (p + k * phases)] / s;
        }
        win = std::max (8, (int) std::round (0.00035 * fs));
        bw.prepare (fs, win + 4);
        bw.setRelease (0.050, 0.004, 0.020); bw.setLink (1.0);
        for (auto& d : pre) d.assign ((size_t) (center + 1), 0.0);
        reset();
    }
    int latency() const { return bw.latency() + center + 1; }
    void reset() { for (auto& b : buf) b.fill (0); pos = 0; bw.reset(); for (auto& d : pre) std::fill (d.begin(), d.end(), 0.0); ppos = 0; for (auto& q : last) q.fill (0); }
    void setCeiling (double g) { ceil = g; }
    inline double tpOf (int c, double x)
    {
        auto& b = buf[(size_t) c];
        b[(size_t) pos] = b[(size_t) (pos + taps)] = x;
        double pk = 0;
        for (int p = 0; p < phases; ++p)
        {
            double y = 0;
            for (int k = 0; k < taps; ++k) y += h[(size_t) p][(size_t) k] * b[(size_t) (pos + taps - k)];
            pk = std::max (pk, std::abs (y));
        }
        // la muestra misma (t - center): los 4 puntos interpolados caen entre muestras, no encima
        return std::max (pk, std::abs (b[(size_t) (pos + taps - center)]));
    }
    inline void process (double* v)
    {
        double need[2];
        for (int c = 0; c < 2; ++c)
        {
            // pico verdadero alrededor de la muestra que sale de la demora 'center' (y sus vecinas)
            auto& L = last[(size_t) c];
            L[2] = L[1]; L[1] = L[0]; L[0] = tpOf (c, v[c]);
            const double pk = std::max ({ L[0], L[1], L[2] });
            need[c] = std::min (1.0, ceil / std::max (1.0e-12, pk));
            auto& d = pre[(size_t) c];
            const double o = d[(size_t) ppos]; d[(size_t) ppos] = v[c]; v[c] = o;
        }
        if (++ppos >= center + 1) ppos = 0;
        if (++pos >= taps) pos = 0;
        bw.processNeed (v, need);
        // red de seguridad final (nunca deberia actuar): recorte a +0.05 dB sobre el techo
        const double lim = ceil * 1.00577;
        for (int c = 0; c < 2; ++c) v[c] = clampd (v[c], -lim, lim);
    }
    double takeGrDb() { return bw.takeGrDb(); }
private:
    double fs = 48000, ceil = 1;
    int win = 16, pos = 0, ppos = 0;
    std::array<std::array<double, taps>, phases> h {};
    std::array<std::array<double, taps * 2 + 1>, 2> buf {};
    std::array<std::vector<double>, 2> pre;
    std::array<std::array<double, 3>, 2> last {};
    Brickwall bw;
};

// ---------------------------------------------------------------- dither TPDF (opcional, al final)
struct Dither
{
    uint32_t s = 0x12345678u;
    inline double rnd() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (double) s / 4294967296.0; }
    inline double process (double x, int bits)
    {
        if (bits <= 0) return x;
        const double q = 1.0 / (double) (1 << (bits - 1));
        return x + (rnd() - rnd()) * q;
    }
};
} // namespace tfr
