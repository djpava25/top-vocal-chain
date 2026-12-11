#pragma once
#include "DSP/PitchCorrector.h"   // tvc::PitchShifter (copias del Doble)
#include "DSP/Psola.h"            // toptune::CycleShifter
#include "Psola2.h"               // tt2::Psola2
#include "Yin2.h"                 // tt2::PitchDetector2
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <atomic>

// TOP TUNE 2: afinador con las curvas medidas en la referencia que eligio el usuario
// (19 exportaciones sobre prueba_TUNE_AnalogHM.wav).
//  - Velocidad: filtro de un polo sobre la correccion; la constante de tiempo es el valor en ms
//    (medido: 10 -> 8.6, 25 -> 24.4, 50 -> 49.8, 100 -> 99.9, 200 -> 199 ms).
//  - Cantidad: escala la correccion en forma lineal (50 % -> la mitad de los cents).
//  - Cambio de nota: la nota permitida mas cercana; cambia justo en el punto medio.
//  - Sosten negativo: la correccion se relaja en las notas largas (vibrato vuelve ~70 % a los 0.6 s con -50).
//  - Velocidad negativa: cambia de nota unos ms antes, sin suavizado y pasando un poco de largo.
//  - El ataque de cada nota pasa natural ~17 ms antes de que empiece la correccion.
// Motor: detector YIN con proteccion contra armonicos (Yin2.h) y TD-PSOLA con marcas alineadas al ciclo
// real (Psola2.h): el tono de salida queda exacto y el vibrato natural no se achica.
//  - Doble: dos copias desafinadas que vagan entre 0 y ~30 cents (izquierda abajo, derecha arriba),
//    ~15 ms detras de la voz; con la mezcla al 50 % la voz y las copias quedan a volumen completo.
namespace tt2
{
namespace k
{
    constexpr double sustainMaxSec = 0.07;   // a -100 la correccion llega a relajarse 70 ms
    constexpr double sustainStart  = 0.20;   // la nota tiene que durar 0.2 s antes de relajarse
    constexpr double sustainRise   = 0.35;   // constante de subida del sosten
    constexpr double sustainKeep   = 0.5;    // al cambiar de nota queda la mitad del sosten
    constexpr double releaseSec    = 0.03;   // al terminar la voz la correccion vuelve a 0
    constexpr double stabLookSec   = 0.20;   // anticipacion del estabilizador (latencia extra)
    constexpr double stabSec[4]    = { 0.0, 0.040, 0.080, 0.200 };
    constexpr double hystSemis     = 0.02;   // histeresis minima al cambiar de nota
    constexpr double onsetSec      = 0.019;  // la correccion empieza ~17 ms despues del inicio de la nota (medido)
    constexpr double alignSec      = 0.0;     // alineado detector -> audio (verificado con la referencia)
    constexpr double switchLead    = 0.0070;  // con velocidad 0 la decision de cambiar de nota mira 7 ms adelante
                                              // (desaparece hacia 20 ms; asi el cambio sale a tiempo)
    constexpr double negAnticip    = 0.5;     // velocidad negativa: anticipa 0.5 ms por cada ms bajo cero
    constexpr double negKick       = 0.07;    // y pasa de largo un poco (7 % del salto por cada ms bajo cero)
    constexpr double negKickTau    = 0.004;   // (se apaga en 4 ms)
    constexpr double dblCentre     = 14.0, dblDepth = 12.5;   // cents de las copias del Doble
    constexpr double dblRateA      = 0.43, dblRateB = 0.71;   // Hz (dos senos: deriva irregular)
}

struct Settings
{
    double speedMs = 20.0;   // -3 .. 200
    double amount  = 1.0;    // 0 .. 1
    double sustain = 0.0;    // -100 .. 100
    int    stab    = 0;      // 0 apagado, 1 corto, 2 medio, 3 largo
    int    mask    = 0xFFF;  // notas permitidas (bit 0 = C)
    double refHz   = 440.0;
    double dblMix  = 0.0;    // 0 .. 1
    double dblWidth = 1.0;   // 0 .. 1
    bool   power   = true;
};

// nota permitida mas cercana a 'midi' (si la mascara esta vacia, todas)
inline int nearestInMask (double midi, int mask) noexcept
{
    if ((mask & 0xFFF) == 0) mask = 0xFFF;
    const int c = (int) std::lround (midi);
    int best = c; double bd = 1.0e9;
    for (int n = c - 7; n <= c + 7; ++n)
    {
        const int pc = ((n % 12) + 12) % 12;
        if (! (mask & (1 << pc))) continue;
        const double d = std::abs ((double) n - midi);
        if (d < bd) { bd = d; best = n; }
    }
    return best;
}

//==============================================================================
class Engine
{
public:
    static constexpr int historySize = 512;
    struct Meters
    {
        std::atomic<float> inMidi { 0.0f }, outMidi { 0.0f }, target { -1.0f };
        std::atomic<bool> voiced { false };
        std::atomic<int> histPos { 0 };
        float inHist[historySize] {}, outHist[historySize] {}, tgtHist[historySize] {};   // 0 = sin voz
    };
    Meters meters;

    void prepare (double sampleRate, bool direct, bool stabiliser)
    {
        sr = sampleRate; directMode = direct; stabOn = stabiliser && ! direct;
        unisonDwell = (int) std::ceil (sr * 0.040);
        transitionRadius = (int) std::ceil (sr * 0.008);
        blendStep = (float) (1.0 / std::max (1.0, sr * 0.004));
        det.setHopDivision (16);
        det.setThreshold (0.15f);
        det.prepare (sr);
        decim = det.getDecimation();
        dsr = det.getDecimatedRate();
        frameDec = det.getFrameDec();
        tauMaxDec = det.getTauMaxDec();
        const int frame = frameDec;
        halfFrame = (frame * decim) / 2;
        hopSamples = std::max (8, frame / 16) * decim;

        psola.configure (70.0, 1.0, true);
        psola.prepare (sr);
        cycle.prepare (sr);
        dblL.prepare (sr, 0.028); dblR.prepare (sr, 0.028);

        const int psolaLook = psola.getLookahead();
        const int needLook = halfFrame + 2 * hopSamples + (int) std::ceil ((0.004 + k::switchLead) * sr) + (int) std::ceil (std::max (0.0, -k::alignSec) * sr);
        preDelay = directMode ? 0 : std::max (0, needLook - psolaLook) + (stabOn ? (int) std::ceil (k::stabLookSec * sr) : 0);
        latency = directMode ? cycle.getLatency() : preDelay + psola.getLatency();

        int size = 1;
        while (size < preDelay + 16) size <<= 1;
        preL.assign ((size_t) size, 0.0f); preR.assign ((size_t) size, 0.0f); preMask = size - 1;
        size = 1;
        while (size < latency + 16) size <<= 1;
        dryL.assign ((size_t) size, 0.0f); dryR.assign ((size_t) size, 0.0f); dryMask = size - 1;
        size = 1;
        while (size < (int) (sr * 1.5)) size <<= 1;
        ringC.assign ((size_t) size, 0.0f); ringP.assign ((size_t) size, 0.0f); ringMask = size - 1;
        recs.assign (2048, Rec {});
        reset();
    }

    void reset()
    {
        det.reset(); psola.reset(); cycle.reset(); dblL.reset(); dblR.reset();
        std::fill (preL.begin(), preL.end(), 0.0f); std::fill (preR.begin(), preR.end(), 0.0f);
        std::fill (dryL.begin(), dryL.end(), 0.0f); std::fill (dryR.begin(), dryR.end(), 0.0f);
        std::fill (ringC.begin(), ringC.end(), 0.0f); std::fill (ringP.begin(), ringP.end(), 0.0f);
        now = 0; recCount = 0; ctrlIdx = 0; lastCtrlT = -1; lastVal = 0.0f; lastPer = 0.0f;
        corr = 0.0; held = -1; hold = 0.0; susU = 0.0; kick = 0.0; passing = false;
        voiced = prevRecVoiced = false; voicedRun = unvoicedRun = octaveRun = 0; lastM = 0.0f; voicedSince = 0;
        lfoA = 0.0; lfoB = 0.37; histTick = 0.0; tunedBlend = 0.0f; nearUnison = false; unisonSamples = 0;
    }

    int getLatency() const noexcept { return latency; }
    bool isDirect() const noexcept { return directMode; }
    bool isStabiliser() const noexcept { return stabOn; }

    // correccion (semitonos, ya con la Cantidad) aplicada a la muestra de entrada u (para las pruebas)
    float correctionAt (long long u) const noexcept { return valueAt (u, ringC); }
    float periodAt (long long u) const noexcept { return valueAt (u, ringP); }
    long long samplesProcessed() const noexcept { return now; }

    void process (float* L, float* R, int n, const Settings& s) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            const float xl = L[i], xr = R ? R[i] : xl;
            const float mono = R ? 0.5f * (xl + xr) : xl;

            if (det.push (mono)) addRecord (s);

            // linea seca alineada (Encendido apagado)
            dryL[(size_t) (now & dryMask)] = xl; dryR[(size_t) (now & dryMask)] = xr;
            const long long dr = now - latency;
            const float dl = dr >= 0 ? dryL[(size_t) (dr & dryMask)] : 0.0f, drr = dr >= 0 ? dryR[(size_t) (dr & dryMask)] : 0.0f;

            float l = xl, r = xr;
            if (directMode)
            {
                const long long u = now - cycle.getLatency();
                const double ratio = std::exp2 ((double) valueAt (u, ringC) / 12.0);
                cycle.process (l, r, R != nullptr, (double) valueAt (u, ringP), ratio);
            }
            else
            {
                if (preDelay > 0)
                {
                    preL[(size_t) (now & preMask)] = xl; preR[(size_t) (now & preMask)] = xr;
                    const long long pr = now - preDelay;
                    l = pr >= 0 ? preL[(size_t) (pr & preMask)] : 0.0f; r = pr >= 0 ? preR[(size_t) (pr & preMask)] : 0.0f;
                }
                const long long u = now - preDelay - psola.getLookahead();
                const double ratio = std::exp2 ((double) valueAt (u, ringC) / 12.0);
                psola.process (l, r, R != nullptr, (double) valueAt (u, ringP), ratio, 1.0);
            }
            // Use the aligned input for aperiodic material. Let voiced grains ring
            // into the transition for four milliseconds to avoid a hard splice.
            const auto period = valueAt (dr, ringP);
            const auto end = std::min (dr + transitionRadius, lastCtrlT);
            const auto before = valueAt (end - 2 * transitionRadius, ringP);
            const auto after = valueAt (end, ringP);
            // Two semitones in 16 ms marks a new pitch epoch. Follow the
            // aligned articulation while pulse marks settle on the new period.
            constexpr float jumpRatio = 1.122462f;
            // Keep scale correction engaged while crossing a forbidden note.
            const bool jump = std::abs (valueAt (dr, ringC)) < 0.45f
                           && before > 0 && after > 0
                           && std::max (before, after) > jumpRatio * std::min (before, after);
            // Do not re-grain a pitch already at its destination. Hysteresis
            // prevents blend chatter on the edge of the one-cent region.
            const float displacement = std::abs (valueAt (dr, ringC));
            // A glide crosses unison briefly. Keep synthesizing until the
            // singer has actually settled, rather than splicing twice there.
            if (period > 0 && displacement < (nearUnison ? 0.012f : 0.005f))
                unisonSamples = std::min (unisonDwell, unisonSamples + 1);
            else
                unisonSamples = 0;
            nearUnison = unisonSamples >= unisonDwell;
            const bool needsTuning = s.amount > 0.0 && period > 0.0f && ! jump && ! nearUnison;
            tunedBlend = std::clamp (tunedBlend + (needsTuning ? blendStep : -blendStep), 0.0f, 1.0f);
            if (tunedBlend < 1.0f)
            {
                l = dl + tunedBlend * (l - dl);
                r = drr + tunedBlend * (r - drr);
            }
            if (! R) r = l;

            // Doble: dos copias desafinadas que vagan despacio
            if (s.dblMix > 0.0005)
            {
                lfoA += k::dblRateA / sr; lfoA -= std::floor (lfoA);
                lfoB += k::dblRateB / sr; lfoB -= std::floor (lfoB);
                const double wa = 0.62 * std::sin (6.283185307 * lfoA) + 0.38 * std::sin (6.283185307 * lfoB + 1.1);
                const double wb = 0.62 * std::sin (6.283185307 * lfoA + 2.3) + 0.38 * std::sin (6.283185307 * lfoB + 4.0);
                const float cl = (float) -(k::dblCentre + k::dblDepth * wa), cr = (float) (k::dblCentre + k::dblDepth * wb);
                const float m = 0.5f * (l + r);
                const float dL = dblL.process (m, std::exp2 (cl / 1200.0f)), dR = dblR.process (m, std::exp2 (cr / 1200.0f));
                const float w = (float) std::clamp (s.dblWidth, 0.0, 1.0);
                const float aL = 0.78539816f * (1.0f - w), aR = 0.78539816f * (1.0f + w);   // angulo de paneo 0 = izq, pi/2 = der
                const float gd = (float) std::min (1.0, 2.0 * (1.0 - s.dblMix)), gw = (float) std::min (1.0, 2.0 * s.dblMix);
                l = gd * l + gw * (dL * std::cos (aL) + dR * std::cos (aR));
                r = gd * r + gw * (dL * std::sin (aL) + dR * std::sin (aR));
            }
            else { dblL.process (0.5f * (l + r), 1.0f); dblR.process (0.5f * (l + r), 1.0f); }

            if (! s.power) { l = dl; r = drr; }
            L[i] = l; if (R) R[i] = r;
            ++now;
        }
    }

private:
    struct Rec { long long t = 0, since = 0; float midi = 0.0f; float period = 0.0f; bool voiced = false; };

    Rec& rec (long long j) noexcept { return recs[(size_t) (j & (long long) (recs.size() - 1))]; }

    float valueAt (long long u, const std::vector<float>& ring) const noexcept
    {
        if (lastCtrlT < 0 || u < 0) return 0.0f;
        if (u > lastCtrlT) u = lastCtrlT;
        if (lastCtrlT - u > ringMask) return 0.0f;
        return ring[(size_t) (u & ringMask)];
    }

    void addRecord (const Settings& s) noexcept
    {
        Rec r;
        const bool raw = det.isVoiced();
        // instante que representa la medicion de YIN: centro de la zona comparada (no el centro del cuadro)
        const double tauDec = raw ? dsr / std::max (60.0, (double) det.getFrequency()) : dsr / 200.0;
        r.t = now - (long long) frameDec * decim + (long long) std::llround (0.5 * decim * ((frameDec - tauMaxDec) + tauDec) + k::alignSec * sr);
        if (raw) { ++voicedRun; unvoicedRun = 0; } else { ++unvoicedRun; voicedRun = 0; }
        const bool was = voiced;
        if (! voiced && voicedRun >= 2) voiced = true;
        else if (voiced && unvoicedRun >= 4) voiced = false;
        if (voiced && raw)
        {
            const double hz = det.getFrequency();
            float m = (float) (69.0 + 12.0 * std::log2 (hz / s.refHz));
            // salto de octava aislado: se ignora
            if (was && std::abs (std::abs (m - lastM) - 12.0f) < 0.6f && octaveRun < 3) { ++octaveRun; m = lastM; }
            else octaveRun = 0;
            lastM = m;
            r.midi = m; r.voiced = true;
            r.period = (float) (sr / (s.refHz * std::exp2 ((m - 69.0) / 12.0)));
        }
        else if (voiced) { r.midi = lastM; r.voiced = true; r.period = (float) (sr / (s.refHz * std::exp2 ((lastM - 69.0) / 12.0))); }
        if (r.voiced && ! prevRecVoiced) voicedSince = r.t;
        prevRecVoiced = r.voiced;
        r.since = voicedSince;
        rec (recCount) = r; ++recCount;
        if (recCount - ctrlIdx > (long long) recs.size() - 4) ctrlIdx = recCount - (long long) recs.size() + 4;

        long long look = hopSamples + (long long) std::ceil (k::switchLead * sr);
        if (stabOn) look = (long long) std::ceil (k::stabLookSec * sr);
        else if (s.speedMs < 0.0) look += (long long) std::ceil (-s.speedMs * k::negAnticip * 0.001 * sr);
        while (ctrlIdx < recCount && rec (ctrlIdx).t + look <= r.t) finalise (ctrlIdx++, s);
    }

    // tono (midi) interpolado en el instante t, segun los registros ya medidos
    float midiAt (long long j, long long t) noexcept
    {
        long long a = j;
        while (a + 1 < recCount && rec (a + 1).t <= t) ++a;
        if (a + 1 >= recCount || ! rec (a + 1).voiced || ! rec (a).voiced) return rec (a).voiced ? rec (a).midi : rec (j).midi;
        const auto& A = rec (a); const auto& B = rec (a + 1);
        const double f = B.t > A.t ? (double) (t - A.t) / (double) (B.t - A.t) : 0.0;
        return (float) (A.midi + f * (B.midi - A.midi));
    }

    // la nota 'cand' se mantiene (con voz) durante 'dur' muestras despues del registro j
    bool persists (long long j, int cand, long long dur, int mask) noexcept
    {
        const long long tEnd = rec (j).t + dur;
        for (long long q = j + 1; q < recCount && rec (q).t <= tEnd; ++q)
        {
            if (! rec (q).voiced) return false;
            if (cand >= 0 && nearestInMask (rec (q).midi, mask) != cand) return false;
        }
        return true;
    }

    void finalise (long long j, const Settings& s) noexcept
    {
        const Rec& r = rec (j);
        if (r.t <= lastCtrlT) return;
        const double dt = lastCtrlT < 0 ? 0.0 : std::min (0.05, (double) (r.t - lastCtrlT) / sr);
        float per = 0.0f;
        if (! r.voiced)
        {
            corr += (0.0 - corr) * (1.0 - std::exp (-dt / k::releaseSec));
            if (std::abs (corr) < 1.0e-4) corr = 0.0;
            held = -1; hold = 0.0; susU = 0.0; passing = false;
        }
        else
        {
            const long long stabDur = (long long) std::llround (k::stabSec[std::clamp (s.stab, 0, 3)] * sr);
            const double lead = k::switchLead * std::clamp (1.0 - s.speedMs / 20.0, 0.0, 1.0) + (s.speedMs < 0.0 ? -s.speedMs * k::negAnticip * 0.001 : 0.0);
            const float mDec = midiAt (j, r.t + (long long) std::llround (lead * sr));
            const int cand = nearestInMask (mDec, s.mask);
            bool engaged = true;
            if (held < 0)
            {
                if ((double) (r.t - r.since) < k::onsetSec * sr) engaged = false;                      // el ataque pasa natural
                else if (stabOn && stabDur > 0 && ! persists (j, -1, stabDur, s.mask)) engaged = false;   // nota demasiado corta
                else { held = cand; hold = 0.0; }
            }
            else if (cand != held)
            {
                bool ok = std::abs (mDec - (float) cand) + k::hystSemis < std::abs (mDec - (float) held)
                          || ! (s.mask & (1 << (((held % 12) + 12) % 12)));
                passing = false;
                if (ok && stabOn && stabDur > 0 && ! persists (j, cand, stabDur, s.mask)) { ok = false; passing = true; }
                if (ok)
                {
                    if (s.speedMs < 0.0) kick += (double) (cand - held) * k::negKick * std::min (3.0, -s.speedMs);
                    held = cand; hold = 0.0; susU *= k::sustainKeep;
                }
            }
            if (engaged)
            {
                hold += dt;
                if (hold >= k::sustainStart) susU += (1.0 - susU) * (1.0 - std::exp (-dt / k::sustainRise));
                double tau = std::max (0.0, s.speedMs) * 0.001;
                if (s.sustain < 0.0) tau += k::sustainMaxSec * (-s.sustain / 100.0) * susU;
                else if (s.sustain > 0.0) tau *= std::max (0.0, 1.0 - (s.sustain / 100.0) * susU);
                // Estabilizador: una nota de paso mas corta que el tiempo elegido no se corrige (queda natural)
                if (cand == held) passing = false;
                const double raw = passing ? 0.0 : (double) held - (double) r.midi;
                if (passing) tau = std::max (tau, 0.005);
                if (tau <= 1.0e-4 || dt <= 0.0) corr = raw;
                else corr += (raw - corr) * (1.0 - std::exp (-dt / tau));
                kick *= std::exp (-dt / k::negKickTau);
                per = r.period;
            }
            else
            {
                corr += (0.0 - corr) * (1.0 - std::exp (-dt / k::releaseSec));
                per = r.period;
            }
        }

        if (! r.voiced) kick = 0.0;
        const float val = (float) ((corr + kick) * std::clamp (s.amount, 0.0, 1.0));
        // escribir la correccion muestra a muestra (interpolada entre registros)
        const long long from = lastCtrlT < 0 ? r.t - hopSamples : lastCtrlT;
        const long long span = std::max<long long> (1, r.t - from);
        for (long long u = from + 1; u <= r.t; ++u)
        {
            const float f = (float) (u - from) / (float) span;
            ringC[(size_t) (u & ringMask)] = lastVal + f * (val - lastVal);
            ringP[(size_t) (u & ringMask)] = (per > 0.0f && lastPer > 0.0f) ? lastPer + f * (per - lastPer) : per;
        }
        lastCtrlT = r.t; lastVal = val; lastPer = per;

        // medidores (unos 100 por segundo)
        meters.inMidi.store (r.voiced ? r.midi : 0.0f);
        meters.outMidi.store (r.voiced ? r.midi + val : 0.0f);
        meters.target.store (r.voiced && held >= 0 ? (float) held : -1.0f);
        meters.voiced.store (r.voiced);
        histTick += dt > 0.0 ? dt : (double) hopSamples / sr;
        if (histTick >= 0.01)
        {
            histTick = 0.0;
            const int hp = (meters.histPos.load() + 1) % historySize;
            meters.inHist[hp] = r.voiced ? r.midi : 0.0f;
            meters.outHist[hp] = r.voiced ? r.midi + val : 0.0f;
            meters.tgtHist[hp] = r.voiced && held >= 0 ? (float) held : 0.0f;
            meters.histPos.store (hp);
        }
    }

    bool nearUnison = false;
    int transitionRadius = 0, unisonDwell = 1, unisonSamples = 0;
    float tunedBlend = 0.0f, blendStep = 1.0f;
    double sr = 48000.0;
    bool directMode = false, stabOn = false;
    PitchDetector2 det;
    Psola2 psola;
    toptune::CycleShifter cycle;
    tvc::PitchShifter dblL, dblR;
    int halfFrame = 1104, hopSamples = 136, preDelay = 0, latency = 0, decim = 4, frameDec = 552, tauMaxDec = 172;
    double dsr = 12000.0;
    std::vector<float> preL, preR, dryL, dryR, ringC, ringP;
    long long preMask = 0, dryMask = 0, ringMask = 0;
    std::vector<Rec> recs;
    long long now = 0, recCount = 0, ctrlIdx = 0, lastCtrlT = -1;
    float lastVal = 0.0f, lastPer = 0.0f;
    double corr = 0.0, hold = 0.0, susU = 0.0, kick = 0.0;
    bool passing = false;
    int held = -1;
    bool voiced = false, prevRecVoiced = false; int voicedRun = 0, unvoicedRun = 0, octaveRun = 0; float lastM = 0.0f;
    long long voicedSince = 0;
    double lfoA = 0.0, lfoB = 0.37, histTick = 0.0;
};
} // namespace tt2
