#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// Herramientas de voz de Top Cosmos (AnalogHM), diseno propio. Van despues del nivelador y miran 10 ms adelante:
//  - PLOSIVAS: los golpes de aire en los graves ("p", "b"): un salto de graves sin medios que lo acompanen.
//    Solo se baja la parte de abajo de 150 Hz, el resto de la voz no se toca.
//  - SIBILANCIA: las "s" y "ch" fuertes. Se compara la banda alta (desde FRECUENCIA S) con la voz entera:
//    si la banda alta se dispara, solo esa banda baja (de-esser de banda partida, umbral automatico).
//  - RESPIRACIONES: el aire entre frases. Es respiracion lo que esta bastante mas bajo que la voz reciente,
//    por encima del piso, con mas energia de 1-4 kHz que de graves (no es vocal) y menos que de 5-10 kHz
//    (no es una "s"), y que dura algo. Se baja entera la cantidad elegida.
// Las tres partes son "resta de banda": con la herramienta en 0 la senal sale identica (solo retrasada).
namespace cosmosvoice
{
struct Settings
{
    double breathDb = 0.0;     // 0..24: cuanto bajan las respiraciones
    double deessDb = 0.0;      // 0..12: maximo que baja la banda de las "s"
    double deessHz = 6000.0;   // donde empieza la banda de las "s"
    double plosiveDb = 0.0;    // 0..18: maximo que bajan los golpes de aire
};

struct Bq
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline double process (double x) noexcept { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
    void set (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    void lp (double sr, double f, double q = 0.7071067811865476) { const double w = 2 * pi * std::min (f, sr * 0.45) / sr, c = std::cos (w), al = std::sin (w) / (2 * q); set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
    void hp (double sr, double f, double q = 0.7071067811865476) { const double w = 2 * pi * std::min (f, sr * 0.45) / sr, c = std::cos (w), al = std::sin (w) / (2 * q); set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
    // estantes RBJ (S = 1): con 0 dB son exactamente "pasa igual"
    void lowShelf (double sr, double f, double dbGain) { shelf (sr, f, dbGain, false); }
    void highShelf (double sr, double f, double dbGain) { shelf (sr, f, dbGain, true); }
    void shelf (double sr, double f, double dbGain, bool high)
    {
        const double A = std::pow (10.0, dbGain / 40.0), w = 2 * pi * std::min (f, sr * 0.45) / sr, c = std::cos (w);
        const double al = std::sin (w) / 2.0 * std::sqrt (2.0), q = 2.0 * std::sqrt (A) * al;
        if (high) set (A * ((A + 1) + (A - 1) * c + q), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - q),
                       (A + 1) - (A - 1) * c + q, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - q);
        else      set (A * ((A + 1) - (A - 1) * c + q), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - q),
                       (A + 1) + (A - 1) * c + q, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - q);
    }
    static constexpr double pi = 3.14159265358979323846;
};

class Tools
{
public:
    void prepare (double sampleRate, int channelCount)
    {
        sr = sampleRate; channels = std::clamp (channelCount, 1, 2);
        look = std::max (1, (int) std::lround (0.010 * sr));
        for (auto& d : delay) d.assign ((size_t) look, 0.0);
        pos = 0;
        // detectores (sobre la suma mono, sin retraso)
        dHp.hp (sr, 90.0); dLow1.lp (sr, 700.0); dLow2 = dLow1;
        dMid1.hp (sr, 1000.0); dMid2.lp (sr, 4000.0);
        dS1.hp (sr, 5000.0); dS2.lp (sr, 10000.0);
        // golpe: lo de debajo de 80 Hz (una "p" es casi todo sub-grave; la fundamental de una voz, aun grave, esta mas arriba)
        dPop.lp (sr, 80.0); dPop2 = dPop; dBody.hp (sr, 250.0); dBody2.lp (sr, 2500.0); dLv.hp (sr, 100.0); dLv2.lp (sr, 300.0);
        for (auto* q : { &dHp, &dLow1, &dLow2, &dMid1, &dMid2, &dS1, &dS2, &dPop, &dPop2, &dBody, &dBody2, &dLv, &dLv2 }) q->reset();
        eAll = eLow = eMid = eS = ePop = eBody = eSib = eFull = eLv = 0;
        voiceRef = -120; floorDb = -120; winMin = 1e9; winCount = 0; mins.fill (1e9); floorWin = std::max (1, (int) (0.3 * sr));
        breathRun = 0; breathHold = 0; gBreath = gS = gPop = 1.0;
        kEnv = coef (0.008); kFast = coef (0.003); refFall = 3.0 / sr;
        kBreathDown = coef (0.012); kBreathUp = coef (0.040);
        kSdown = coef (0.0015); kSup = coef (0.030); kPdown = coef (0.002); kPup = coef (0.060);
        minBreath = (int) (0.050 * sr); holdBreath = (int) (0.060 * sr);
        set (cur, true);
        meterBreath = meterS = meterPop = 0;
    }
    int latency() const { return look; }
    void set (const Settings& s, bool force = false)
    {
        if (force) { for (int c = 0; c < 2; ++c) for (auto* q : { &sA[c], &sB[c], &pA[c], &pB[c] }) { *q = Bq(); } appliedP = 1e9; coefCountdown = 0; }
        if (force || s.deessHz != cur.deessHz) { dS1.hp (sr, std::clamp (s.deessHz, 2000.0, 12000.0) * 0.85); appliedS = 1e9; }
        cur = s;
    }
    bool active() const { return cur.breathDb > 0.01 || cur.deessDb > 0.01 || cur.plosiveDb > 0.01; }

    // procesa una muestra (l y r se reemplazan por la salida retrasada `look` muestras)
    void process (float& l, float& r)
    {
        const double x = channels > 1 ? 0.5 * ((double) l + (double) r) : (double) l;
        // ---------------- detectores
        const double h = dHp.process (x);
        const double lo = dLow2.process (dLow1.process (h));
        const double mi = dMid2.process (dMid1.process (h));
        const double ss = dS2.process (dS1.process (h));
        const double pp = dPop2.process (dPop.process (x));
        const double bd = dBody2.process (dBody.process (x));
        const double lv = dLv2.process (dLv.process (x));
        eAll += (h * h - eAll) * kEnv; eLow += (lo * lo - eLow) * kEnv; eMid += (mi * mi - eMid) * kEnv; eS += (ss * ss - eS) * kEnv;
        ePop += (pp * pp - ePop) * kFast; eBody += (bd * bd - eBody) * kEnv; eLv += (lv * lv - eLv) * kFast;
        eSib += (ss * ss - eSib) * kFast; eFull += (h * h - eFull) * kFast;
        const double T = db (eAll), Lw = db (eLow), M = db (eMid), S = db (eS);
        // piso y voz reciente
        winMin = std::min (winMin, T);
        if (++winCount >= floorWin) { winCount = 0; for (size_t k = mins.size() - 1; k > 0; --k) mins[k] = mins[k - 1]; mins[0] = winMin; winMin = 1e9; }
        double fl = winMin; for (double m : mins) fl = std::min (fl, m);
        floorDb = fl > 1e8 ? T : fl;
        voiceRef = std::max (-120.0, voiceRef - refFall);
        const bool vowel = Lw > M + 3.0 && T > floorDb + 10.0;
        if (vowel) voiceRef = std::max (voiceRef, T);

        // ---------------- respiraciones
        double tBreath = 1.0;
        if (cur.breathDb > 0.01)
        {
            const bool cand = T < voiceRef - 12.0 && T > floorDb + 5.0 && M > Lw - 2.0 && M > S + 1.0 && voiceRef > floorDb + 15.0;
            breathRun = cand ? breathRun + 1 : 0;
            if (breathRun >= minBreath) breathHold = holdBreath;
            else if (breathHold > 0 && ! vowel) --breathHold;
            else breathHold = 0;
            if (breathHold > 0) tBreath = std::pow (10.0, -cur.breathDb / 20.0);
        }
        gBreath += (tBreath - gBreath) * (tBreath < gBreath ? kBreathDown : kBreathUp);

        // ---------------- sibilancia (umbral automatico: la banda alta comparada con la voz entera)
        double tS = 1.0;
        if (cur.deessDb > 0.01)
        {
            const double rel = db (eSib) - db (eFull);                  // 0 dB = todo es "s"
            const double over = rel + 7.0;                               // empieza cuando la banda alta pasa -7 dB del total
            if (over > 0 && db (eSib) > floorDb + 12.0)
                tS = std::pow (10.0, -std::min (cur.deessDb, over * 1.5) / 20.0);
        }
        gS += (tS - gS) * (tS < gS ? kSdown : kSup);

        // ---------------- plosivas: sub-graves de golpe por encima de la fundamental (100-300 Hz) y del cuerpo de la voz
        double tP = 1.0;
        if (cur.plosiveDb > 0.01)
        {
            const double over = db (ePop) - std::max (db (eBody) + 3.0, db (eLv)) - 3.0;
            if (over > 0 && db (ePop) > floorDb + 12.0)
                tP = std::pow (10.0, -std::min (cur.plosiveDb, over * 1.2) / 20.0);
        }
        gPop += (tP - gPop) * (tP < gPop ? kPdown : kPup);

        // ---------------- salida retrasada: estantes dinamicos (dos en cascada = mas pendiente; con 0 dB no tocan nada)
        if (--coefCountdown <= 0)
        {
            coefCountdown = 16;
            const double dS = 20.0 * std::log10 (std::max (gS, 1e-6)), dP = 20.0 * std::log10 (std::max (gPop, 1e-6));
            if (std::abs (dS - appliedS) > 0.01 || appliedS > 1e8)
            {
                appliedS = dS; const double f = std::clamp (cur.deessHz, 2000.0, 12000.0) * 0.85;   // el estante corta de lleno desde FRECUENCIA S
                for (int c = 0; c < 2; ++c) { sA[c].highShelf (sr, f, dS * 0.5); sB[c].highShelf (sr, f, dS * 0.5); }
            }
            if (std::abs (dP - appliedP) > 0.01)
            {
                appliedP = dP;
                for (int c = 0; c < 2; ++c) { pA[c].lowShelf (sr, 160.0, dP * 0.5); pB[c].lowShelf (sr, 160.0, dP * 0.5); }
            }
        }
        const size_t i = (size_t) pos;
        double in[2] { delay[0][i], delay[1][i] };
        delay[0][i] = l; delay[1][i] = r;
        pos = (pos + 1) % look;
        for (int c = 0; c < channels; ++c)
        {
            double y = in[c];
            y = pB[c].process (pA[c].process (y));
            y = sB[c].process (sA[c].process (y));
            y *= gBreath;
            in[c] = y;
        }
        l = (float) in[0]; r = channels > 1 ? (float) in[1] : (float) in[0];
        meterBreath = std::max (meterBreath, -20.0 * std::log10 (std::max (gBreath, 1e-6)));
        meterS = std::max (meterS, -20.0 * std::log10 (std::max (gS, 1e-6)));
        meterPop = std::max (meterPop, -20.0 * std::log10 (std::max (gPop, 1e-6)));
    }
    // cuanto bajo cada herramienta desde la ultima lectura (dB)
    void take (double& br, double& s, double& p) { br = meterBreath; s = meterS; p = meterPop; meterBreath = meterS = meterPop = 0; }
    bool breathNow() const { return gBreath < 0.9; }

private:
    static double db (double e) { return 10.0 * std::log10 (e + 1e-14); }
    double coef (double seconds) const { return -std::expm1 (-1.0 / (seconds * sr)); }
    double sr = 48000;
    int channels = 2, look = 480, pos = 0;
    std::array<std::vector<double>, 2> delay;
    Bq dHp, dLow1, dLow2, dMid1, dMid2, dS1, dS2, dPop, dPop2, dBody, dBody2, dLv, dLv2;
    Bq sA[2], sB[2], pA[2], pB[2];
    double appliedS = 0, appliedP = 0; int coefCountdown = 0;
    double eAll = 0, eLow = 0, eMid = 0, eS = 0, ePop = 0, eBody = 0, eSib = 0, eFull = 0, eLv = 0;
    double kEnv = 0, kFast = 0, refFall = 0, kBreathDown = 0, kBreathUp = 0, kSdown = 0, kSup = 0, kPdown = 0, kPup = 0;
    double voiceRef = -120, floorDb = -120, winMin = 1e9; std::array<double, 4> mins {}; int floorWin = 14400, winCount = 0;
    int breathRun = 0, breathHold = 0, minBreath = 2400, holdBreath = 2880;
    double gBreath = 1, gS = 1, gPop = 1;
    double meterBreath = 0, meterS = 0, meterPop = 0;
    Settings cur;
};
} // namespace cosmosvoice
