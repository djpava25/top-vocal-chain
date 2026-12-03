#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// ============================================================================================================
// TOP TALLER: preamp de valvula + compresor FET + EQ de 2 bandas, con piezas que se cambian (diseno propio AnalogHM).
// Cadena (se procesa a 4x en doble precision):
//   ENTRADA -> [NIVEL DE OPERACION] -> valvula (DRIVE de 10 pasos, BIAS, 12AX7 / ECC83 / 5751)
//           -> trafo (NIQUEL / ACERO / HIERRO) -> [vuelve el nivel] -> inclinacion del BIAS -> PESO (63/171 Hz) -> FOCO (1.6/2.4 kHz)
//           -> compresor FET (2:1-50:1, 0.1-200 ms, 8-1200 ms, transistor y resistencias) -> GANANCIA / AUTO -> SALIDA
// DRIVE compensa el volumen: un seno a 0 VU (-18 dBFS RMS) sale con el mismo nivel en todos los pasos; lo que cambia es
// cuanto color tiene y cuanto se aplastan los picos. NIVEL DE OPERACION empuja valvula y trafo y despues devuelve el nivel.
// ============================================================================================================
namespace ttl
{
constexpr double PI = 3.14159265358979323846;
enum Tube { t12ax7, tEcc83, t5751, numTubes };
enum Core { nickel, steel, iron, numCores };
enum Fet { fSoft, fClassic, fHard, numFets };
enum Res { metalFilm, carbonFilm, carbonComp, numRes };
constexpr int numDrive = 10;
constexpr double refPeak = 0.17782794100389228;          // seno a 0 VU (-18 dBFS RMS) = pico -15 dBFS

inline double driveDb (int step) { return -31.0 + 6.0 * (double) std::clamp (step, 0, numDrive - 1); }   // ganancia en la grilla

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    inline double process (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void set (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    void pass() { set (1, 0, 0, 1, 0, 0); }
    void lowpass1 (double fs, double f)
    {
        if (f <= 0 || f > 0.45 * fs) { pass(); return; }
        const double k = std::tan (PI * f / fs); set (k, k, 0, 1 + k, k - 1, 0);
    }
    void highpass1 (double fs, double f) { const double k = std::tan (PI * f / fs); set (1, -1, 0, 1 + k, k - 1, 0); }
    void peak (double fs, double f, double q, double db)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * PI * f / fs, cs = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 + al * A, -2 * cs, 1 - al * A, 1 + al / A, -2 * cs, 1 - al / A);
    }
    void shelf (double fs, double f, double db, bool high)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * PI * f / fs, cs = std::cos (w), sn = std::sin (w);
        const double al = sn / 2 * std::sqrt ((A + 1 / A) * (1 / 0.7 - 1) + 2), sq = 2 * std::sqrt (A) * al;
        if (! high)
            set (A * ((A + 1) - (A - 1) * cs + sq), 2 * A * ((A - 1) - (A + 1) * cs), A * ((A + 1) - (A - 1) * cs - sq),
                 (A + 1) + (A - 1) * cs + sq, -2 * ((A - 1) + (A + 1) * cs), (A + 1) + (A - 1) * cs - sq);
        else
            set (A * ((A + 1) + (A - 1) * cs + sq), -2 * A * ((A - 1) + (A + 1) * cs), A * ((A + 1) + (A - 1) * cs - sq),
                 (A + 1) - (A - 1) * cs + sq, 2 * ((A - 1) - (A + 1) * cs), (A + 1) - (A - 1) * cs - sq);
    }
};

struct Settings
{
    double inputDb = 0, outputDb = 0;
    int drive = 3; double bias = 0;                    // drive 0..9, bias -1 (frio) .. +1 (caliente)
    int tube = t12ax7, core = steel;
    double weightDb = 0; bool weightHi = false;        // 63 Hz / 171 Hz
    double focusDb = 0; bool focusHi = false;          // 1.6 kHz / 2.4 kHz
    double opLevelDb = 0;                              // -12..+12
    bool comp = true; double thrDb = -15, ratio = 4, attackMs = 10, releaseMs = 120;
    bool autoMk = true; double makeupDb = 0;
    int fet = fClassic, res = metalFilm;
};

// ---- piezas (valores propios, elegidos para que cada cambio se escuche)
struct TubeSpec { double asym, mu, lpHz; };
inline const TubeSpec& tubeSpec (int t)
{
    static const TubeSpec s[numTubes] { { 0.20, 1.00, 0.0 },        // 12AX7: alta ganancia, completa
                                        { 0.25, 0.95, 16000.0 },    // ECC83: un poco mas de 2do y la punta mas suave
                                        { 0.15, 0.71, 0.0 } };      // 5751: -3 dB de ganancia, mas limpia y con mas aire
    return s[std::clamp (t, 0, (int) numTubes - 1)];
}
struct CoreSpec { double k, shelfHz, shelfDb, midDb, lpHz; };
inline const CoreSpec& coreSpec (int c)
{
    static const CoreSpec s[numCores] { { 0.15, 60.0, -0.3, 0.0, 0.0 },        // NIQUEL: lineal, rapido, graves apretados
                                        { 0.50, 90.0, 0.5, 0.0, 32000.0 },      // ACERO: el del medio
                                        { 1.40, 110.0, 1.0, 0.6, 19000.0 } };   // HIERRO: gordo, se satura en graves, punta redonda
    return s[std::clamp (c, 0, (int) numCores - 1)];
}
struct FetSpec { double kneeDb, atkMul, k2, k3; };
inline const FetSpec& fetSpec (int f)
{
    static const FetSpec s[numFets] { { 12.0, 1.4, 0.004, 0.002 },      // SUAVE: rodilla ancha, agarra despacio, casi limpio
                                      { 6.0, 1.0, 0.011, 0.009 },       // CLASICO
                                      { 2.0, 0.6, 0.034, 0.028 } };     // DURO: rodilla cerrada, rapido y sucio
    return s[std::clamp (f, 0, (int) numFets - 1)];
}
struct ResSpec { double k2, k3, relMul, lpHz; };
inline const ResSpec& resSpec (int r)
{
    static const ResSpec s[numRes] { { 0.0, 0.0, 1.00, 0.0 },           // PELICULA METALICA: limpia y exacta
                                     { 0.004, 0.001, 1.08, 0.0 },       // PELICULA DE CARBON: un poco de calor
                                     { 0.010, 0.003, 1.20, 17000.0 } }; // CARBON COMPRIMIDO: el mas calido, suelta mas lento
    return s[std::clamp (r, 0, (int) numRes - 1)];
}

// curva del triodo: un lado se aplana antes que el otro (2do armonico) y tanh la acota
inline double triode (double u, double a) { return std::tanh (u - a * u * u / (1.0 + 0.3 * u * u)); }

class Engine
{
public:
    void prepare (double sampleRate, int channels)
    {
        fs = sampleRate; nch = std::clamp (channels, 1, 2);
        kSm = 1.0 - std::exp (-1.0 / (0.02 * fs));
        kEnv = 1.0 - std::exp (-1.0 / (0.03 * fs));
        kAuto = 1.0 - std::exp (-1.0 / (0.6 * fs));
        kMem = 1.0 - std::exp (-1.0 / (1.0 * fs));
        kMeas = 1.0 - std::exp (-1.0 / (0.05 * fs));
        for (auto& c : ch) { c.dcTube.highpass1 (fs, 4.0); c.dcOut.highpass1 (fs, 3.0); c.flux.lowpass1 (fs, 20.0); }
        set (s, true);
        reset();
    }
    void reset()
    {
        for (auto& c : ch)
        {
            for (auto* b : { &c.tubeLp, &c.dcTube, &c.flux, &c.coreShelf, &c.coreMid, &c.coreLp, &c.tiltLo, &c.tiltHi, &c.weight, &c.focus, &c.resLp, &c.dcOut }) b->reset();
            c.env = 0; c.gr = 0; c.mem = 0;
        }
        mk = 0; grNow = 0; satE = sigE = 0;
        cur = tgt;
    }
    void set (const Settings& n, bool force = false)
    {
        const bool tone = force || n.tube != s.tube || n.core != s.core || n.weightDb != s.weightDb || n.weightHi != s.weightHi
                       || n.focusDb != s.focusDb || n.focusHi != s.focusHi || n.res != s.res || n.bias != s.bias;
        s = n;
        const auto& ts = tubeSpec (s.tube);
        tubeA = ts.asym;
        tgt.inG = std::pow (10.0, std::clamp (s.inputDb, -24.0, 24.0) / 20.0);
        tgt.outG = std::pow (10.0, std::clamp (s.outputDb, -24.0, 24.0) / 20.0);
        tgt.opG = std::pow (10.0, std::clamp (s.opLevelDb, -12.0, 12.0) / 20.0);
        tgt.drv = std::pow (10.0, driveDb (s.drive) / 20.0) * ts.mu;
        tgt.bias = s.bias < 0 ? 0.16 * std::max (s.bias, -1.0) : 0.35 * std::min (s.bias, 1.0);   // frio: el 2do casi se anula / caliente: mas 2do
        tgt.tcomp = refPeak / peakOut (refPeak * tgt.drv, tgt.bias);
        coreK = coreSpec (s.core).k;
        const auto& fsx = fetSpec (s.fet);
        const auto& rs = resSpec (s.res);
        knee = fsx.kneeDb;
        fetK2 = fsx.k2; fetK3 = fsx.k3; resK2 = rs.k2; resK3 = rs.k3;
        thrA = std::pow (10.0, std::clamp (s.thrDb, -60.0, 0.0) / 20.0);
        slope = 1.0 - 1.0 / std::clamp (s.ratio, 1.0, 100.0);
        aCoef = 1.0 - std::exp (-1.0 / (std::clamp (s.attackMs, 0.1, 200.0) * 0.001 * fsx.atkMul * fs));
        relSec = std::clamp (s.releaseMs, 8.0, 1200.0) * 0.001 * rs.relMul;
        if (force) cur = tgt;
        if (tone)
            for (auto& c : ch)
            {
                c.tubeLp.lowpass1 (fs, ts.lpHz);
                const auto& cs = coreSpec (s.core);
                c.coreShelf.shelf (fs, cs.shelfHz, cs.shelfDb, false);
                if (cs.midDb != 0.0) c.coreMid.peak (fs, 250.0, 0.9, cs.midDb); else c.coreMid.pass();
                c.coreLp.lowpass1 (fs, cs.lpHz);
                const double b = std::clamp (s.bias, -1.0, 1.0);
                c.tiltLo.shelf (fs, 120.0, -1.2 * b, false);       // frio: graves mas llenos
                c.tiltHi.shelf (fs, 6000.0, 1.0 * b, true);        // caliente: la punta muerde mas
                c.weight.shelf (fs, s.weightHi ? 171.0 : 63.0, std::clamp (s.weightDb, -12.0, 12.0), false);
                c.focus.peak (fs, s.focusHi ? 2400.0 : 1600.0, 0.9, std::clamp (s.focusDb, -12.0, 12.0));
                c.resLp.lowpass1 (fs, rs.lpHz);
            }
    }
    const Settings& settings() const { return s; }

    inline void process (double* v)
    {
        // pasos de DRIVE, BIAS y niveles sin clics
        cur.inG += (tgt.inG - cur.inG) * kSm; cur.outG += (tgt.outG - cur.outG) * kSm; cur.opG += (tgt.opG - cur.opG) * kSm;
        cur.drv += (tgt.drv - cur.drv) * kSm; cur.bias += (tgt.bias - cur.bias) * kSm; cur.tcomp += (tgt.tcomp - cur.tcomp) * kSm;
        double pre[2] = { 0, 0 }, lv[2] = { 0, 0 };
        for (int c = 0; c < nch; ++c)
        {
            auto& st = ch[(size_t) c];
            const double x = v[c] * cur.inG * cur.opG;
            // valvula: con golpes fuertes el capacitor de acople se carga y el punto de trabajo se enfria un poco
            const double g = x * cur.drv;
            st.env += (std::min (std::abs (g), 4.0) - st.env) * kEnv;
            const double b = cur.bias - 0.08 * st.env;
            double y = (triode (g + b, tubeA) - triode (b, tubeA)) * cur.tcomp;
            y = st.dcTube.process (st.tubeLp.process (y));
            // trafo: el nucleo se satura con el flujo (la integral de la senal), por eso ensucia los graves
            const double fl = st.flux.process (y);
            y -= coreK * fl * fl * fl / (1.0 + 2.0 * fl * fl);
            y = st.coreLp.process (st.coreMid.process (st.coreShelf.process (y)));
            const double lin = x * cur.drv * cur.tcomp * slope0;
            const double e = y - lin;
            satE += (e * e - satE) * kMeas; sigE += (y * y - sigE) * kMeas;
            y /= cur.opG;
            y = st.focus.process (st.weight.process (st.tiltHi.process (st.tiltLo.process (y))));
            pre[c] = y;
            lv[c] = std::abs (y);
        }
        double grMax = 0;
        if (s.comp)
        {
            if (nch == 2) lv[0] = lv[1] = std::max (lv[0], lv[1]);          // FET estereo enlazado
            for (int c = 0; c < nch; ++c)
            {
                auto& st = ch[(size_t) c];
                const double over = 20.0 * std::log10 (lv[c] + 1.0e-12) - s.thrDb;
                double target = 0;
                if (2.0 * over > knee) target = slope * over;
                else if (2.0 * over > -knee) target = slope * (over + 0.5 * knee) * (over + 0.5 * knee) / (2.0 * knee);
                // soltado del FET: rapido despues de un golpe suelto, mas lento si viene comprimiendo hace rato
                st.mem += ((st.gr > 1.0 ? 1.0 : 0.0) - st.mem) * kMem;
                const double rc = 1.0 - std::exp (-1.0 / (relSec * (0.6 + 0.8 * st.mem) * fs));
                st.gr += (target - st.gr) * (target > st.gr ? aCoef : rc);
                grMax = std::max (grMax, st.gr);
            }
            mk += ((s.autoMk ? grMax : 0.0) - mk) * kAuto;
        }
        else
        {
            for (auto& st : ch) { st.gr = 0; st.mem = 0; }
            mk = 0;
        }
        grNow = grMax;
        const double makeup = s.comp ? std::pow (10.0, (mk + std::clamp (s.makeupDb, -12.0, 24.0)) / 20.0) : 1.0;
        for (int c = 0; c < nch; ++c)
        {
            auto& st = ch[(size_t) c];
            double y = pre[c];
            if (s.comp)
            {
                y *= std::pow (10.0, -st.gr / 20.0);
                // el FET ensucia mas mientras mas reduce (el nivel se mide contra el umbral, como la tension sobre el FET);
                // las resistencias de carbon ponen calor aunque reduzca poco
                const double d = 0.05 + std::min (st.gr, 30.0) / 30.0, k2 = fetK2 * d + resK2 * (0.3 + 0.7 * d), k3 = fetK3 * d + resK3 * (0.3 + 0.7 * d);
                const double yn = y / thrA, yy = yn * yn;
                y -= thrA * (k2 * yy + k3 * yy * yn) / (1.0 + 0.25 * yy);
                y = st.resLp.process (y) * makeup;
            }
            y = st.dcOut.process (y) * cur.outG;
            v[c] = std::clamp (y, -4.0, 4.0);                               // seguro final (+12 dBFS)
        }
    }
    double grDb() const { return grNow; }
    double colorRatio() const { return sigE > 1.0e-14 ? std::sqrt (satE / sigE) : 0.0; }   // cuanto color pone valvula + trafo
    double makeupNow() const { return s.comp ? mk + s.makeupDb : 0.0; }
    double compensation() const { return tgt.tcomp * tgt.drv; }

private:
    // amplitud de la fundamental que sale de la valvula para un seno de pico u (para compensar el volumen del DRIVE)
    double peakOut (double u, double b)
    {
        slope0 = (triode (b + 1.0e-5, tubeA) - triode (b - 1.0e-5, tubeA)) / 2.0e-5;
        if (u == lastU && b == lastB && tubeA == lastA) return lastOut;
        const double t0 = triode (b, tubeA);
        double f = 0;
        constexpr int N = 64;
        for (int i = 0; i < N; ++i) { const double sn = std::sin (2.0 * PI * (i + 0.5) / N); f += (triode (u * sn + b, tubeA) - t0) * sn; }
        lastU = u; lastB = b; lastA = tubeA; lastOut = std::max (1.0e-9, 2.0 * f / N);
        return lastOut;
    }
    double lastU = -1, lastB = 0, lastA = 0, lastOut = 1;
    struct Ch { Biquad tubeLp, dcTube, flux, coreShelf, coreMid, coreLp, tiltLo, tiltHi, weight, focus, resLp, dcOut; double env = 0, gr = 0, mem = 0; };
    struct Smooth { double inG = 1, outG = 1, opG = 1, drv = 1, bias = 0, tcomp = 1; } tgt, cur;
    double fs = 192000, tubeA = 0.2, slope0 = 1, coreK = 0.5, knee = 6, fetK2 = 0.011, fetK3 = 0.009, resK2 = 0, resK3 = 0, thrA = 0.18, slope = 0.75, aCoef = 0.1, relSec = 0.12;
    double kSm = 0, kEnv = 0, kAuto = 0, kMem = 0, kMeas = 0;
    double mk = 0, grNow = 0, satE = 0, sigE = 0;
    int nch = 2;
    Settings s;
    std::array<Ch, 2> ch;
};
} // namespace ttl
