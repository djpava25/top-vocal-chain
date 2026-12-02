#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// ============================================================================================================
// TOP FURIA: motor de compresor VCA con distorsion programable (diseno y codigo propios de AnalogHM).
// Reproduce el COMPORTAMIENTO publicado del compresor clasico de 8 curvas de los 90:
//  - umbral fijo: cada RELACION trae su propio umbral y su rodilla; el control ENTRADA empuja la senal hacia el
//  - 2:1 y 3:1 con rodilla "parabolica" muy larga (hasta 30 dB), 4:1 y 6:1 mas cortas (en 6:1 la relacion
//    sigue subiendo despues de la rodilla), 10:1 con detector OPTO aparte (soltado en dos etapas, hasta 20 s),
//    20:1 y TOTAL como limitadores de ladrillo (TOTAL suelta rapido al principio y despues lento)
//  - ataque 50 us .. 30 ms (aun mas rapido en 2:1, 3:1 y 4:1 con ataque en 0), soltado 50 ms .. 3.5 s
//  - detector: HP de 100 Hz (6 dB/oct), enfasis en la banda de 6 kHz, LINK estereo
//  - audio: HP Bessel de 3er orden (-3 dB ~62 Hz, -12 dB a 30 Hz, 18 dB/oct), distorsion de 2do armonico
//    (mas fuerte mientras comprime, armonicos altos muy bajos) y de 3er armonico tipo cinta (crece con el nivel
//    que sale del VCA); THD limpio ~0.02-0.3 %, 2do 0.05-3 %, 3ro 0.1-20 %
//  - modo BRUTO: la compresion agresiva de "todos los botones" del limitador FET (rodilla rara que sobrecomprime,
//    envolvente mas brusca y mas distorsion), aplicable a cualquier relacion
// ============================================================================================================
namespace tfu
{
constexpr double PI = 3.14159265358979323846;

enum Ratio { r1, r2, r3, r4, r6, r10opto, r20, rTotal, numRatios };
enum Color { clean, dist2, dist3 };

// ENTRADA / SALIDA: escala 0..10.5 del frente -> ganancia en dB (5 = 0 dB)
inline double knobToDb (double k)
{
    static const double pts[][2] { { 0, -40 }, { 1, -24 }, { 2, -16 }, { 3, -10 }, { 4, -5 }, { 5, 0 }, { 6, 4 }, { 7, 8 },
                                   { 8, 12 }, { 9, 16 }, { 10, 20 }, { 10.5, 22 } };
    k = std::clamp (k, 0.0, 10.5);
    for (int i = 0; i < 11; ++i)
        if (k <= pts[i + 1][0])
        {
            const double t = (k - pts[i][0]) / (pts[i + 1][0] - pts[i][0]);
            return pts[i][1] + t * (pts[i + 1][1] - pts[i][1]);
        }
    return 22.0;
}
// ATAQUE 0..10.5: 50 us (0) .. 30 ms (10), escala logaritmica. Con 2:1, 3:1 y 4:1 el 0 es todavia mas rapido.
inline double attackSec (double k, int ratio)
{
    k = std::clamp (k, 0.0, 10.5);
    double t = 50e-6 * std::pow (600.0, k / 10.0);
    if (k < 1.0 && ratio >= r2 && ratio <= r4) t *= 0.4 + 0.6 * k;
    return t;
}
// SOLTADO 0..10.5: 50 ms (0) .. 3.5 s (10)
inline double releaseSec (double k) { return 0.05 * std::pow (70.0, std::clamp (k, 0.0, 10.5) / 10.0); }

struct Curve { double t0, knee, ratio, ratio2, knee2; };
inline const Curve& curve (int r)
{
    // t0 = donde empieza la rodilla (dBFS despues de ENTRADA), knee = largo de la rodilla (dB)
    static const Curve c[numRatios] {
        { 0, 1, 1, 1, 0 },          // 1:1   sin compresion (solo los circuitos de color)
        { -30, 30, 2, 2, 0 },       // 2:1   rodilla parabolica larguisima
        { -26, 22, 3, 3, 0 },       // 3:1
        { -23, 15, 4, 4, 0 },       // 4:1
        { -20, 10, 6, 9, 12 },      // 6:1   la relacion sigue subiendo despues de la rodilla
        { -18, 6, 10, 10, 0 },      // 10:1  OPTO (rodilla mas corta)
        { -15, 3, 20, 20, 0 },      // 20:1  limitador
        { -13, 0.8, 1.0e4, 1.0e4, 0 } };  // TOTAL: ladrillo, umbral medio
    return c[std::clamp (r, 0, (int) numRatios - 1)];
}

// reduccion de ganancia estatica (dB, positiva) para un nivel de detector en dBFS
inline double staticGr (int r, double lvl, bool bruto)
{
    if (r <= r1 && ! bruto) return 0.0;
    const Curve& c = curve (r <= r1 ? r20 : r);
    double t0 = c.t0, s1 = 1.0 - 1.0 / c.ratio, W = c.knee;
    if (bruto) { t0 -= 4.0; s1 = std::max (s1, 0.95); W = std::min (W, 4.0); }
    const double x = lvl - t0;
    if (x <= 0.0) return 0.0;
    double gr = x < W ? s1 * x * x / (2.0 * W) : s1 * (x - 0.5 * W);
    if (c.knee2 > 0.0 && ! bruto && x > W)
    {
        const double s2 = 1.0 - 1.0 / c.ratio2, y = x - W;
        gr += y < c.knee2 ? (s2 - s1) * y * y / (2.0 * c.knee2) : (s2 - s1) * (y - 0.5 * c.knee2);
    }
    if (bruto) { const double u = (x - 6.0) / 5.0; gr += 4.0 * std::exp (-u * u); }   // sobrecompresion en la rodilla
    return gr;
}

// ------------------------------------------------------------------------------------------------ filtros
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    inline double process (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void set (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    void highpass (double fs, double f, double q)
    {
        const double w = 2 * PI * f / fs, cs = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + cs) / 2, -(1 + cs), (1 + cs) / 2, 1 + al, -2 * cs, 1 - al);
    }
    void highpass1 (double fs, double f)
    {
        const double k = std::tan (PI * f / fs);
        set (1, -1, 0, 1 + k, k - 1, 0);   // bilineal de s/(s+w)
    }
    void peak (double fs, double f, double q, double db)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * PI * f / fs, cs = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 + al * A, -2 * cs, 1 - al * A, 1 + al / A, -2 * cs, 1 - al / A);
    }
    void shelf (double fs, double f, double db, bool high)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * PI * f / fs, cs = std::cos (w), sn = std::sin (w);
        const double al = sn / 2 * std::sqrt ((A + 1 / A) * (1 / 0.75 - 1) + 2), sq = 2 * std::sqrt (A) * al;
        if (high) set (A * ((A + 1) + (A - 1) * cs + sq), -2 * A * ((A - 1) + (A + 1) * cs), A * ((A + 1) + (A - 1) * cs - sq),
                       (A + 1) - (A - 1) * cs + sq, 2 * ((A - 1) - (A + 1) * cs), (A + 1) - (A - 1) * cs - sq);
        else set (A * ((A + 1) - (A - 1) * cs + sq), 2 * A * ((A - 1) - (A + 1) * cs), A * ((A + 1) - (A - 1) * cs - sq),
                  (A + 1) + (A - 1) * cs + sq, -2 * ((A - 1) + (A + 1) * cs), (A + 1) + (A - 1) * cs - sq);
    }
};

// recorte suave: lineal hasta 'k', despues se acerca a 'c' (pendiente continua)
inline double softLimit (double x, double k, double c)
{
    const double a = std::abs (x);
    if (a <= k) return x;
    return std::copysign (k + (c - k) * std::tanh ((a - k) / (c - k)), x);
}

struct Settings
{
    double input = 5, attack = 5, release = 5, output = 5;
    int ratio = r6, color = clean;
    bool detHp = false, detBand = false, link = true, audioHp = false, bruto = false;
};

// ------------------------------------------------------------------------------------------------ motor
class Engine
{
public:
    void prepare (double sampleRate, int channels)
    {
        fs = sampleRate; nch = std::clamp (channels, 1, 2);
        for (auto& c : ch)
        {
            // HP de audio: Bessel 3er orden con -3 dB en 62 Hz (polos normalizados a -3 dB: -1.3226, -1.0474 +- j0.9993)
            // -> 1er orden en fc / 1.3226 + 2do orden en fc / 1.4476 con Q 0.691
            c.hpA.highpass1 (fs, 62.0 / 1.3226); c.hpB.highpass (fs, 62.0 / 1.4476, 0.6910);
            c.detHp.highpass1 (fs, 100.0);
            c.detBand.peak (fs, 6000.0, 0.8, 6.0);
            c.d2Low.shelf (fs, 120.0, 0.6, false); c.d2High.shelf (fs, 16000.0, -0.5, true);
            c.d3Bump.peak (fs, 90.0, 0.8, 1.0); c.d3High.shelf (fs, 12000.0, -0.8, true);
            c.dc.highpass1 (fs, 8.0); c.dcMeas.highpass1 (fs, 20.0);
        }
        kRms = 1.0 - std::exp (-1.0 / (0.004 * fs));
        kMeas = 1.0 - std::exp (-1.0 / (0.08 * fs));
        reset();
        set (s, true);
    }
    void reset()
    {
        for (auto& c : ch)
        {
            for (auto* b : { &c.hpA, &c.hpB, &c.detHp, &c.detBand, &c.d2Low, &c.d2High, &c.d3Bump, &c.d3High, &c.dc, &c.dcMeas }) b->reset();
            c.gr = c.grF = c.grS = 0; c.g = 1; c.ms = 0; c.mem = 0;
        }
        distE = sigE = 0; grNow = 0;
    }
    void set (const Settings& n, bool force = false)
    {
        if (! force && n.attack == s.attack && n.release == s.release && n.ratio == s.ratio && n.input == s.input
            && n.output == s.output && n.bruto == s.bruto) { s = n; return; }
        s = n;
        inGain = std::pow (10.0, knobToDb (s.input) / 20.0);
        outGain = std::pow (10.0, knobToDb (s.output) / 20.0);
        double ta = attackSec (s.attack, s.ratio), tr = releaseSec (s.release) * 0.5;   // tiempo publicado ~ 2 constantes
        if (s.ratio == r2) tr *= 1.25;
        if (s.ratio == r20) tr *= 0.8;
        if (s.ratio == rTotal) ta *= 0.5;
        if (s.bruto) { ta *= 1.6; tr *= 0.5; }
        aCoef = coef (ta); rCoef = coef (tr);
        // OPTO: celda de luz con ataque propio (no tan rapido) y soltado en dos etapas
        const double relScale = 1.0 + 3.0 * std::clamp (s.release, 0.0, 10.5) / 10.0;
        aOpto = coef (std::max (0.0015, 0.33 * attackSec (s.attack, s.ratio)));
        rFast = coef (0.06 * relScale);
        slowBase = 0.15 * relScale; slowSpan = 1.5 * relScale;          // con soltado 10 la recuperacion total llega a ~20 s
        kMemUp = 1.0 - std::exp (-1.0 / (2.0 * fs)); kMemDown = 1.0 - std::exp (-1.0 / (8.0 * fs));
    }
    const Settings& settings() const { return s; }

    // procesa una muestra por canal (v[0], v[1]) en la frecuencia interna (ya sobremuestreada)
    inline void process (double* v)
    {
        double a[2] = { 0, 0 }, lv[2] = { 0, 0 };
        for (int c = 0; c < nch; ++c)
        {
            auto& st = ch[(size_t) c];
            double x = softLimit (v[c] * inGain, 1.4, 2.2);              // amplificador de entrada (se satura si lo empujan)
            if (s.audioHp) x = st.hpB.process (st.hpA.process (x));
            a[c] = x;
            double d = x;
            if (s.detHp) d = st.detHp.process (d);
            if (s.detBand) d = st.detBand.process (d);
            if (s.ratio == r2) { st.ms += (d * d - st.ms) * kRms; lv[c] = std::sqrt (2.0 * st.ms); }   // detector especial (promedio)
            else lv[c] = std::abs (d);
        }
        if (s.link && nch == 2) lv[0] = lv[1] = std::max (lv[0], lv[1]);
        double grMax = 0;
        for (int c = 0; c < nch; ++c)
        {
            auto& st = ch[(size_t) c];
            const double target = staticGr (s.ratio, 20.0 * std::log10 (lv[c] + 1.0e-12), s.bruto);
            double gr;
            if (s.ratio == r10opto && ! s.bruto)
            {
                // dos etapas: rapida (60 % de la reduccion) y lenta segun cuanto tiempo viene comprimiendo
                st.mem += ((st.gr > 1.0 ? 1.0 : 0.0) - st.mem) * (st.gr > 1.0 ? kMemUp : kMemDown);
                const double rSlow = coef (slowBase + slowSpan * st.mem);
                st.grF += (target - st.grF) * (target > st.grF ? aOpto : rFast);
                st.grS += (target - st.grS) * (target > st.grS ? aOpto : rSlow);
                gr = 0.6 * st.grF + 0.4 * st.grS;
                st.g = std::pow (10.0, -gr / 20.0);
            }
            else if (s.ratio == rTotal && ! s.bruto)
            {
                // TOTAL: el soltado trabaja en ganancia lineal -> suelta rapido al principio y despues lento
                const double gT = std::pow (10.0, -target / 20.0);
                st.g += (gT - st.g) * (gT < st.g ? aCoef : rCoef);
                gr = -20.0 * std::log10 (std::max (st.g, 1.0e-6));
                st.grF = st.grS = gr;
            }
            else
            {
                st.gr += (target - st.gr) * (target > st.gr ? aCoef : rCoef);
                gr = st.gr;
                st.g = std::pow (10.0, -gr / 20.0);
                st.grF = st.grS = gr;
            }
            st.gr = gr;
            grMax = std::max (grMax, gr);
            // VCA + circuitos de color
            const double y = a[c] * st.g;
            double o = colorStage (y, gr);
            const double dd = st.dcMeas.process (o - y);                     // lo que agrego la distorsion (sin DC)
            distE += (dd * dd - distE) * kMeas; sigE += (y * y - sigE) * kMeas;
            if (s.color != clean) o = st.dc.process (o);
            if (s.color == dist2) o = st.d2High.process (st.d2Low.process (o));
            else if (s.color == dist3) o = st.d3High.process (st.d3Bump.process (o));
            o *= outGain;
            v[c] = softLimit (o, 1.0, 1.6);                                  // etapa de salida (recorta suave arriba de 0 dBFS)
        }
        grNow = grMax;
    }
    double grDb() const { return grNow; }
    // distorsion agregada en este momento (proporcion, 0.01 = 1 %)
    double distRatio() const { return sigE > 1.0e-12 ? std::sqrt (distE / sigE) : 0.0; }

private:
    struct Ch
    {
        Biquad hpA, hpB, detHp, detBand, d2Low, d2High, d3Bump, d3High, dc, dcMeas;
        double gr = 0, grF = 0, grS = 0, g = 1, ms = 0, mem = 0;
    };
    double coef (double sec) const { return 1.0 - std::exp (-1.0 / (std::max (sec, 1.0e-7) * fs)); }
    inline double colorStage (double y, double gr) const
    {
        const double g = std::min (gr, 25.0);
        double a2 = 0, a3 = 0;
        if (s.bruto) { a2 += 0.03 + 0.004 * g; a3 += 0.02 + 0.002 * g; }
        auto even = [] (double u, double k) { return k * u * u / (1.0 + 0.3 * u * u); };
        auto odd = [] (double u, double k) { return k * u * u * u / (1.0 + 0.3 * u * u); };
        switch (s.color)
        {
            case dist2:
            {
                a2 += std::min (0.14, 0.012 + 0.005 * g); a3 += 0.15 * a2;
                return y + even (y, a2) - odd (y, a3);
            }
            case dist3:
            {
                a2 += 0.02 + 0.002 * g;
                const double u = y + even (y, a2) - odd (y, a3);
                return u / std::sqrt (1.0 + 0.5 * u * u);                     // aplana picos y valles: 3er armonico de cinta
            }
            default:
                a2 += 0.0006 * g;                                            // el VCA ensucia un poco cuando reduce mucho
                return y + even (y, a2) - odd (y, a3);
        }
    }
    double fs = 96000.0, inGain = 1, outGain = 1, aCoef = 0, rCoef = 0, aOpto = 0, rFast = 0, slowBase = 0.4, slowSpan = 4.6;
    double kRms = 0, kMeas = 0, kMemUp = 0, kMemDown = 0, distE = 0, sigE = 0, grNow = 0;
    int nch = 2;
    Settings s;
    std::array<Ch, 2> ch;
};
} // namespace tfu
