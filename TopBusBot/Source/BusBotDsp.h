#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// ============================================================================================================
// TOP BUS BOT: compresor VCA de bus estereo con el comportamiento del clasico compresor de consola de los 80
// (el "pegamento" de la mezcla). Diseno, nombre y panel propios de AnalogHM.
// Como el circuito publicado (clones documentados y la descripcion del fabricante del plugin oficial):
//  - un solo detector para los dos lados: L y R se SUMAN antes del detector (lo paneado a un lado comprime menos)
//  - REALIMENTADO: el detector escucha una VCA "fantasma" que copia la reduccion (mira la salida, no la entrada)
//  - rectificador de onda completa de PICO; el ATAQUE es una resistencia que carga el capacitor y el SOLTADO
//    una resistencia que lo descarga SIEMPRE (por eso un ataque lento con soltado rapido deja pasar golpes)
//  - rodilla suave que se cierra con relaciones altas (tipico de la realimentacion)
//  - AUTO: dos capacitores apilados; golpes sueltos sueltan rapido (~0.1 s) y la compresion sostenida carga el
//    capacitor lento y suelta en segundos. AUTO 2 = el doble de rapido.
//  - filtro pasa altos solo en el detector (OFF, 30, 60, 105, 125, 185 Hz)
//  - VCA MODERNA (muy limpia) o VINTAGE (mas 2do armonico, crece con la reduccion)
// ============================================================================================================
namespace tbb
{
constexpr double PI = 3.14159265358979323846;
constexpr int numRatios = 6, numAttacks = 6, numReleases = 7, numHpf = 6;
constexpr int relAuto = 5, relAuto2 = 6;
inline double ratioValue (int i) { static const double r[numRatios] { 1.5, 2.0, 3.0, 4.0, 5.0, 10.0 }; return r[std::clamp (i, 0, numRatios - 1)]; }
inline double attackMs (int i) { static const double a[numAttacks] { 0.1, 0.3, 1.0, 3.0, 10.0, 30.0 }; return a[std::clamp (i, 0, numAttacks - 1)]; }
inline double releaseSec (int i) { static const double r[5] { 0.1, 0.2, 0.4, 0.8, 1.6 }; return r[std::clamp (i, 0, 4)]; }
inline double hpfHz (int i) { static const double h[numHpf] { 0.0, 30.0, 60.0, 105.0, 125.0, 185.0 }; return h[std::clamp (i, 0, numHpf - 1)]; }
// rodilla (dB): ancha en 1.5:1 y 2:1, cerrada en 10:1
inline double kneeDb (int i) { static const double k[numRatios] { 16.0, 14.0, 10.0, 8.0, 6.5, 4.0 }; return k[std::clamp (i, 0, numRatios - 1)]; }
// la perilla UMBRAL va de -20 a +20; 0 = -10 dBFS de pico
inline double thresholdDbfs (double knob) { return std::clamp (knob, -20.0, 20.0) - 10.0; }

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    inline double process (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void pass() { b0 = 1; b1 = b2 = a1 = a2 = 0; }
    void highpass (double fs, double f, double q)
    {
        const double w = 2 * PI * f / fs, cs = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
        b0 = (1 + cs) / 2 / a0; b1 = -(1 + cs) / a0; b2 = b0; a1 = -2 * cs / a0; a2 = (1 - al) / a0;
    }
    void highpass1 (double fs, double f) { const double k = std::tan (PI * f / fs); b0 = 1 / (1 + k); b1 = -b0; b2 = 0; a1 = (k - 1) / (1 + k); a2 = 0; }
};

struct Settings
{
    double threshold = 0, makeupDb = 0;     // UMBRAL -20..+20, GANANCIA -5..+15 dB
    int ratio = 3, attack = 3, release = relAuto, hpf = 0;
    bool vintage = false;
};

class Engine
{
public:
    void prepare (double sampleRate, int channels)
    {
        fs = sampleRate; nch = std::clamp (channels, 1, 2);
        kSm = 1.0 - std::exp (-1.0 / (0.02 * fs));
        for (auto& d : dc) d.highpass1 (fs, 3.0);
        set (s, true);
        reset();
    }
    void reset()
    {
        hp.reset(); for (auto& d : dc) d.reset();
        vf = vs = 0; gain = 1; mkCur = mkTgt;
    }
    void set (const Settings& n, bool force = false)
    {
        const bool hpfChanged = force || n.hpf != s.hpf;
        s = n;
        thr = thresholdDbfs (s.threshold);
        slope = ratioValue (s.ratio) - 1.0;                       // realimentado: reduccion = (R - 1) x exceso de la salida
        knee = kneeDb (s.ratio);
        aA = std::min (0.35, 1.0 - std::exp (-1.0 / (attackMs (s.attack) * 0.001 * fs)));
        if (s.release < relAuto) { aR = 1.0 - std::exp (-1.0 / (releaseSec (s.release) * fs)); }
        else
        {
            const double sp = s.release == relAuto2 ? 0.5 : 1.0;
            aFast = 1.0 - std::exp (-1.0 / (0.10 * sp * fs));      // el capacitor chico se vacia hacia el grande
            aCharge = 1.0 - std::exp (-1.0 / (0.62 * sp * fs));    // el grande se carga desde el chico (91k x 6.8 uF)
            aSlow = 1.0 - std::exp (-1.0 / (2.4 * sp * fs));       // y se descarga lento
        }
        mkTgt = std::pow (10.0, std::clamp (s.makeupDb, -5.0, 15.0) / 20.0);
        if (force) mkCur = mkTgt;
        // VCA: 2do armonico que crece con la reduccion (la VINTAGE ensucia ~5 veces mas)
        c2 = s.vintage ? 0.0040 : 0.0008; c3 = s.vintage ? 0.0012 : 0.0002;
        if (hpfChanged)
        {
            if (hpfHz (s.hpf) > 0.0) hp.highpass (fs, hpfHz (s.hpf), 0.7071); else hp.pass();
            hp.reset();
        }
    }
    const Settings& settings() const { return s; }

    // un paso del detector (realimentado) con la senal del detector ya filtrada; devuelve la reduccion en dB
    inline double detect (double sc)
    {
        const double u = sc * gain;                                 // la VCA fantasma copia la reduccion
        const double over = 20.0 * std::log10 (std::abs (u) + 1.0e-12) - thr;
        double tgt = 0;
        if (2.0 * over >= knee) tgt = slope * over;
        else if (2.0 * over > -knee) tgt = slope * (over + 0.5 * knee) * (over + 0.5 * knee) / (2.0 * knee);
        // el diodo solo conduce cuando el rectificador supera al capacitor (ATAQUE); la descarga esta siempre
        const double charge = tgt > vf ? (tgt - vf) * aA : 0.0;
        if (s.release < relAuto) vf += charge - vf * aR;
        else
        {
            vf += charge - (vf - vs) * aFast;
            vs += (vf - vs) * aCharge - vs * aSlow;
            vs = std::max (vs, 0.0);
        }
        vf = std::clamp (vf, 0.0, 60.0);
        gain = std::pow (10.0, -vf / 20.0);
        return vf;
    }
    inline void process (double* v)
    {
        mkCur += (mkTgt - mkCur) * kSm;
        double sc = nch == 2 ? 0.5 * (v[0] + v[1]) : v[0];         // un solo detector para los dos lados (suma)
        detect (hp.process (sc));
        const double g = gain * mkCur, k = 1.0 + vf / 10.0;
        for (int c = 0; c < nch; ++c)
        {
            double y = v[c] * g;
            y = y + k * (c2 * y * y - c3 * y * y * y);
            y = dc[(size_t) c].process (y);
            // etapa de salida: se aplana suave recien por encima de +4 dBFS
            const double a = std::abs (y);
            if (a > 1.6) y = std::copysign (1.6 + 0.8 * std::tanh ((a - 1.6) / 0.8), y);
            v[c] = y;
        }
    }
    double grDb() const { return vf; }
    double slowCap() const { return vs; }

private:
    double fs = 96000, thr = -10, slope = 3, knee = 6.5, aA = 0.1, aR = 0.0001, aFast = 0, aCharge = 0, aSlow = 0;
    double kSm = 0, mkTgt = 1, mkCur = 1, c2 = 0, c3 = 0;
    double vf = 0, vs = 0, gain = 1;
    int nch = 2;
    Settings s;
    Biquad hp;
    std::array<Biquad, 2> dc;
};
} // namespace tbb
