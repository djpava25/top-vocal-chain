// TOP QUASAR (AnalogHM): afinacion y coros en tiempo real.
// Parte del motor de Top Tune 2 (detector YIN protegido + TD-PSOLA con formantes) y le suma:
//  - Margen: las notas muy lejos de la afinacion se dejan pasar (afinacion mas natural).
//  - Vibrato anadido en las notas largas.
//  - Formante independiente.
//  - Dos voces de coro dentro de la tonalidad, alineadas muestra a muestra con la voz principal
//    (usan la misma entrada y la misma configuracion de PSOLA, asi no llegan tarde).
// No depende de JUCE: se prueba fuera del plugin.
#pragma once
#include "DSP/PitchCorrector.h"   // tvc::PitchShifter (copias del doble)
#include "DSP/Psola.h"            // toptune::CycleShifter
#include "Psola2.h"               // tt2::Psola2
#include "Yin2.h"                 // tt2::PitchDetector2
#include <vector>
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>

namespace qz
{
constexpr int numVoices = 2;

// intervalos del coro: pasos dentro de la escala, o semitonos fijos para la octava
struct Interval { int steps; int semis; };
inline const Interval* intervals() noexcept
{
    static const Interval t[] { { 0, 0 }, { 2, 0 }, { -2, 0 }, { 3, 0 }, { -3, 0 }, { 4, 0 }, { -4, 0 }, { 5, 0 }, { 0, 12 }, { 0, -12 } };
    return t;
}
constexpr int numIntervals = 10;

inline bool inMask (int note, int mask) noexcept { return (mask & (1 << (((note % 12) + 12) % 12))) != 0; }

inline int nearestNote (double midi, int mask) noexcept
{
    if ((mask & 0xFFF) == 0) mask = 0xFFF;
    const int c = (int) std::lround (midi);
    int best = c; double bd = 1.0e9;
    for (int n = c - 7; n <= c + 7; ++n)
    {
        if (! inMask (n, mask)) continue;
        const double d = std::abs ((double) n - midi);
        if (d < bd) { bd = d; best = n; }
    }
    return best;
}

// cuantos semitonos hay desde 'note' para llegar al intervalo elegido dentro de la escala 'mask'
inline int intervalSemis (int note, int interval, int mask) noexcept
{
    const auto iv = intervals()[std::clamp (interval, 0, numIntervals - 1)];
    if (iv.steps == 0) return iv.semis;
    if ((mask & 0xFFF) == 0) mask = 0xAB5;            // mayor de C
    const int dir = iv.steps > 0 ? 1 : -1;
    int target = note, moved = 0, guard = 0;
    while (moved < std::abs (iv.steps) && guard++ < 48)
    {
        target += dir;
        if (inMask (target, mask)) ++moved;
    }
    return target - note;
}

struct VoiceSettings { int interval = 1; double level = 0.7; double pan = 0.0; };

struct TuneSettings
{
    double speedMs = 20.0;    // 0 .. 200
    double amount = 1.0;      // 0 .. 1
    double human = 0.0;       // 0 .. 1  (relaja las notas largas)
    double flex = 0.0;        // 0 .. 1  (margen: notas lejanas pasan naturales)
    double vibrato = 0.0;     // 0 .. 1
    double formant = 0.0;     // semitonos (-7 .. 7), solo en modo estudio
    int mask = 0xFFF;         // notas permitidas (bit 0 = C)
    int harmonyMask = 0xAB5;  // escala de los coros
    bool harmonyOn = false;
    double harmonyLevel = 0.8;
    double spread = 0.4;      // 0 .. 1 (humanizar coros: desafinado y retraso)
    std::array<VoiceSettings, numVoices> voice {};
    double dblMix = 0.0, dblWidth = 1.0;
    bool power = true;        // apagado: la voz principal sale intacta (retrasada lo mismo)
};

struct TuneMeters
{
    static constexpr int historySize = 512;
    std::atomic<float> inMidi { 0.0f }, outMidi { 0.0f };
    std::atomic<int> target { -1 };
    std::atomic<bool> voiced { false };
    std::atomic<int> voiceNote[numVoices] {};
    std::atomic<int> histPos { 0 };
    std::atomic<float> inHist[historySize] {}, outHist[historySize] {};   // 0 = sin voz
};

class TuneEngine
{
public:
    void prepare (double sampleRate, bool direct)
    {
        sr = sampleRate; directMode = direct;
        det.setHopDivision (16);
        det.setThreshold (0.15f);
        det.prepare (sr);
        decim = det.getDecimation();
        dsr = det.getDecimatedRate();
        frameDec = det.getFrameDec();
        tauMaxDec = det.getTauMaxDec();
        const int halfFrame = (frameDec * decim) / 2;
        hopSamples = std::max (8, frameDec / 16) * decim;

        psola.configure (70.0, 1.5, true);
        psola.prepare (sr);
        cycle.prepare (sr);
        for (auto& v : voices)
        {
            v.psola.configure (70.0, 1.5, true);
            v.psola.prepare (sr);
            v.cycle.prepare (sr);
            int size = 1;
            while (size < (int) (sr * 0.06)) size <<= 1;
            v.dl.assign ((size_t) size, 0.0f);
        }
        dblL.prepare (sr, 0.028); dblR.prepare (sr, 0.028);

        const int psolaLook = psola.getLookahead();
        const int needLook = halfFrame + 2 * hopSamples + (int) std::ceil (0.011 * sr);
        preDelay = directMode ? 0 : std::max (0, needLook - psolaLook);
        latency = directMode ? cycle.getLatency() : preDelay + psola.getLatency();

        int size = 1;
        while (size < preDelay + 16) size <<= 1;
        preL.assign ((size_t) size, 0.0f); preR.assign ((size_t) size, 0.0f); preMask = size - 1;
        size = 1;
        while (size < latency + 16) size <<= 1;
        dryL.assign ((size_t) size, 0.0f); dryR.assign ((size_t) size, 0.0f); dryMask = size - 1;
        size = 1;
        while (size < (int) (sr * 1.5)) size <<= 1;
        ringC.assign ((size_t) size, 0.0f); ringP.assign ((size_t) size, 0.0f);
        ringH.assign ((size_t) size, 0.0f); ringN.assign ((size_t) size, -1.0f); ringMask = size - 1;
        recs.assign (2048, Rec {});
        reset();
    }

    void reset()
    {
        det.reset(); psola.reset(); cycle.reset(); dblL.reset(); dblR.reset();
        for (auto& v : voices)
        {
            v.psola.reset(); v.cycle.reset();
            std::fill (v.dl.begin(), v.dl.end(), 0.0f);
            v.w = 0; v.semis = 0.0; v.gain = 0.0; v.lfo = 0.13 + 0.47 * (double) (&v - voices.data());
        }
        std::fill (preL.begin(), preL.end(), 0.0f); std::fill (preR.begin(), preR.end(), 0.0f);
        std::fill (dryL.begin(), dryL.end(), 0.0f); std::fill (dryR.begin(), dryR.end(), 0.0f);
        onMix = -1.0;
        std::fill (ringC.begin(), ringC.end(), 0.0f); std::fill (ringP.begin(), ringP.end(), 0.0f);
        std::fill (ringH.begin(), ringH.end(), 0.0f); std::fill (ringN.begin(), ringN.end(), -1.0f);
        now = 0; recCount = 0; ctrlIdx = 0; lastCtrlT = -1;
        lastVal = 0.0f; lastPer = 0.0f; lastH = 0.0f;
        corr = 0.0; hcorr = 0.0; held = -1; hold = 0.0; susU = 0.0;
        voiced = prevRecVoiced = false; voicedRun = unvoicedRun = octaveRun = 0; lastM = 0.0f; voicedSince = 0;
        lfoA = 0.0; lfoB = 0.37; histTick = 0.0; vibPhase = 0.0; vibEnv = 0.0;
    }

    int getLatency() const noexcept { return latency; }
    TuneMeters meters;

    // Procesa en el sitio. R puede ser nullptr (mono).
    void process (float* L, float* R, int n, const TuneSettings& s) noexcept
    {
        const double coefSemis = 1.0 - std::exp (-1.0 / (0.012 * sr));
        const double coefGain = 1.0 - std::exp (-1.0 / (0.015 * sr));
        const double formantRatio = std::exp2 (std::clamp (s.formant, -7.0, 7.0) / 12.0);

        for (int i = 0; i < n; ++i)
        {
            const float xl = L[i], xr = R ? R[i] : xl;
            const float mono = R ? 0.5f * (xl + xr) : xl;
            if (det.push (mono)) addRecord (s);

            float l = xl, r = xr;
            long long u;
            if (directMode) u = now - cycle.getLatency();
            else
            {
                if (preDelay > 0)
                {
                    preL[(size_t) (now & preMask)] = xl; preR[(size_t) (now & preMask)] = xr;
                    const long long pr = now - preDelay;
                    l = pr >= 0 ? preL[(size_t) (pr & preMask)] : 0.0f;
                    r = pr >= 0 ? preR[(size_t) (pr & preMask)] : 0.0f;
                }
                u = now - preDelay - psola.getLookahead();
            }
            const float inL = l, inR = r;
            const double corrNow = valueAt (u, ringC);
            const double period = valueAt (u, ringP);
            const float noteF = noteAt (u);
            const int note = noteF >= 0.0f ? (int) noteF : -1;
            const bool sung = period > 0.0;

            // vibrato anadido: entra poco a poco en las notas sostenidas
            double vib = 0.0;
            if (s.vibrato > 0.0 && sung && note >= 0)
            {
                if (note != vibNote) { vibNote = note; vibEnv = 0.0; vibHold = 0.0; }
                vibHold += 1.0 / sr;
                if (vibHold > 0.22) vibEnv += (1.0 - vibEnv) * (1.0 / (0.25 * sr));
                vibPhase += 5.4 / sr; vibPhase -= std::floor (vibPhase);
                vib = s.vibrato * 0.45 * vibEnv * std::sin (6.283185307179586 * vibPhase);
            }
            else { vibEnv = 0.0; vibHold = 0.0; }

            const double ratio = std::exp2 ((corrNow + vib) / 12.0);
            if (directMode) cycle.process (l, r, R != nullptr, period, ratio);
            else            psola.process (l, r, R != nullptr, period, ratio, formantRatio);
            if (! R) r = l;

            // afinacion apagada: la voz original, retrasada lo mismo (cambio con fundido)
            dryL[(size_t) (now & dryMask)] = xl; dryR[(size_t) (now & dryMask)] = xr;
            if (onMix < 0.0) onMix = s.power ? 1.0 : 0.0;
            onMix += ((s.power ? 1.0 : 0.0) - onMix) * coefGain;
            if (onMix < 0.9999)
            {
                const long long dr = now - latency;
                const float dl = dr >= 0 ? dryL[(size_t) (dr & dryMask)] : 0.0f;
                const float drr = dr >= 0 ? dryR[(size_t) (dr & dryMask)] : 0.0f;
                l = dl + (float) onMix * (l - dl);
                r = drr + (float) onMix * (r - drr);
            }

            // ---- coros
            float hl = 0.0f, hr = 0.0f;
            const double hBase = valueAt (u, ringH);
            for (int k = 0; k < numVoices; ++k)
            {
                auto& v = voices[(size_t) k];
                const auto& vs = s.voice[(size_t) k];
                const bool on = s.harmonyOn && vs.level > 0.001 && s.harmonyLevel > 0.001;
                const double want = note >= 0 ? (double) intervalSemis (note, vs.interval, s.harmonyMask) : v.semis;
                if (std::abs (want - v.semis) > 13.0) v.semis = want;
                v.semis += (want - v.semis) * coefSemis;
                v.lfo += (k == 0 ? 0.53 : 0.71) / sr; v.lfo -= std::floor (v.lfo);
                const double det_ = (k == 0 ? -1.0 : 1.0) * s.spread * (7.0 + 6.0 * std::sin (6.283185307179586 * v.lfo)) / 100.0;
                const double vr = std::exp2 ((hBase + v.semis + det_ + vib) / 12.0);
                float vl = 0.5f * (inL + inR), dummy = 0.0f;
                if (directMode) v.cycle.process (vl, dummy, false, period, vr);
                else            v.psola.process (vl, dummy, false, period, vr, formantRatio);
                // retraso humano (distinto en cada voz)
                const int dmask = (int) v.dl.size() - 1;
                v.dl[(size_t) (v.w & dmask)] = vl;
                const int d = (int) (s.spread * (k == 0 ? 0.013 : 0.021) * sr);
                vl = v.dl[(size_t) ((v.w - d) & dmask)];
                ++v.w;
                // solo suenan cuando hay nota (las consonantes quedan de la voz principal)
                const double gt = on && sung && note >= 0 ? vs.level * s.harmonyLevel : 0.0;
                v.gain += (gt - v.gain) * coefGain;
                const double a = (std::clamp (vs.pan, -1.0, 1.0) + 1.0) * 0.7853981633974483;
                hl += (float) (vl * v.gain * std::cos (a) * 1.2);
                hr += (float) (vl * v.gain * std::sin (a) * 1.2);
            }

            // ---- doble: dos copias desafinadas que vagan despacio
            if (s.dblMix > 0.0005)
            {
                lfoA += 0.43 / sr; lfoA -= std::floor (lfoA);
                lfoB += 0.71 / sr; lfoB -= std::floor (lfoB);
                const double wa = 0.62 * std::sin (6.283185307 * lfoA) + 0.38 * std::sin (6.283185307 * lfoB + 1.1);
                const double wb = 0.62 * std::sin (6.283185307 * lfoA + 2.3) + 0.38 * std::sin (6.283185307 * lfoB + 4.0);
                const float cl = (float) -(13.0 + 11.0 * wa), cr = (float) (13.0 + 11.0 * wb);
                const float m = 0.5f * (l + r);
                const float dL = dblL.process (m, std::exp2 (cl / 1200.0f)), dR = dblR.process (m, std::exp2 (cr / 1200.0f));
                const float w = (float) std::clamp (s.dblWidth, 0.0, 1.0);
                const float aL = 0.78539816f * (1.0f - w), aR = 0.78539816f * (1.0f + w);
                const float g = (float) s.dblMix * 0.8f;
                l += g * (dL * std::cos (aL) + dR * std::cos (aR));
                r += g * (dL * std::sin (aL) + dR * std::sin (aR));
            }
            else { dblL.process (0.5f * (l + r), 1.0f); dblR.process (0.5f * (l + r), 1.0f); }

            l += hl; r += hr;
            L[i] = R ? l : 0.5f * (l + r);
            if (R) R[i] = r;
            if ((now & 255) == 0)
                for (int k = 0; k < numVoices; ++k)
                    meters.voiceNote[k].store (s.harmonyOn && sung && note >= 0 ? note + (int) std::lround (voices[(size_t) k].semis) : -1);
            ++now;
        }
    }

private:
    struct Rec { long long t = 0, since = 0; float midi = 0.0f; float period = 0.0f; bool voiced = false; };
    struct HVoice
    {
        tt2::Psola2 psola;
        toptune::CycleShifter cycle;
        std::vector<float> dl;
        int w = 0;
        double semis = 0.0, gain = 0.0, lfo = 0.0;
    };

    Rec& rec (long long j) noexcept { return recs[(size_t) (j & (long long) (recs.size() - 1))]; }

    float valueAt (long long u, const std::vector<float>& ring) const noexcept
    {
        if (lastCtrlT < 0 || u < 0) return 0.0f;
        if (u > lastCtrlT) u = lastCtrlT;
        if (lastCtrlT - u > ringMask) return 0.0f;
        return ring[(size_t) (u & ringMask)];
    }
    float noteAt (long long u) const noexcept
    {
        if (lastCtrlT < 0 || u < 0) return -1.0f;
        if (u > lastCtrlT) u = lastCtrlT;
        if (lastCtrlT - u > ringMask) return -1.0f;
        return ringN[(size_t) (u & ringMask)];
    }

    void addRecord (const TuneSettings& s) noexcept
    {
        Rec r;
        const bool raw = det.isVoiced();
        const double tauDec = raw ? dsr / std::max (60.0, (double) det.getFrequency()) : dsr / 200.0;
        r.t = now - (long long) frameDec * decim + (long long) std::llround (0.5 * decim * ((frameDec - tauMaxDec) + tauDec));
        if (raw) { ++voicedRun; unvoicedRun = 0; } else { ++unvoicedRun; voicedRun = 0; }
        const bool was = voiced;
        if (! voiced && voicedRun >= 2) voiced = true;
        else if (voiced && unvoicedRun >= 4) voiced = false;
        if (voiced && raw)
        {
            const double hz = det.getFrequency();
            float m = (float) (69.0 + 12.0 * std::log2 (hz / 440.0));
            if (was && std::abs (std::abs (m - lastM) - 12.0f) < 0.6f && octaveRun < 3) { ++octaveRun; m = lastM; }
            else octaveRun = 0;
            lastM = m;
            r.midi = m; r.voiced = true;
            r.period = (float) (sr / (440.0 * std::exp2 ((m - 69.0) / 12.0)));
        }
        else if (voiced) { r.midi = lastM; r.voiced = true; r.period = (float) (sr / (440.0 * std::exp2 ((lastM - 69.0) / 12.0))); }
        if (r.voiced && ! prevRecVoiced) voicedSince = r.t;
        prevRecVoiced = r.voiced;
        r.since = voicedSince;
        rec (recCount) = r; ++recCount;
        if (recCount - ctrlIdx > (long long) recs.size() - 4) ctrlIdx = recCount - (long long) recs.size() + 4;

        const long long look = hopSamples + (long long) std::ceil (0.007 * sr);
        while (ctrlIdx < recCount && rec (ctrlIdx).t + look <= r.t) finalise (ctrlIdx++, s);
    }

    float midiAt (long long j, long long t) noexcept
    {
        long long a = j;
        while (a + 1 < recCount && rec (a + 1).t <= t) ++a;
        if (a + 1 >= recCount || ! rec (a + 1).voiced || ! rec (a).voiced) return rec (a).voiced ? rec (a).midi : rec (j).midi;
        const auto& A = rec (a); const auto& B = rec (a + 1);
        const double f = B.t > A.t ? (double) (t - A.t) / (double) (B.t - A.t) : 0.0;
        return (float) (A.midi + f * (B.midi - A.midi));
    }

    void finalise (long long j, const TuneSettings& s) noexcept
    {
        const Rec& r = rec (j);
        if (r.t <= lastCtrlT) return;
        const double dt = lastCtrlT < 0 ? 0.0 : std::min (0.05, (double) (r.t - lastCtrlT) / sr);
        float per = 0.0f;
        if (! r.voiced)
        {
            corr += (0.0 - corr) * (1.0 - std::exp (-dt / 0.03));
            if (std::abs (corr) < 1.0e-4) corr = 0.0;
            held = -1; hold = 0.0; susU = 0.0;
        }
        else
        {
            const double lead = 0.007 * std::clamp (1.0 - s.speedMs / 20.0, 0.0, 1.0);
            const float mDec = midiAt (j, r.t + (long long) std::llround (lead * sr));
            const int cand = nearestNote (mDec, s.mask);
            bool engaged = true;
            if (held < 0)
            {
                if ((double) (r.t - r.since) < 0.019 * sr) engaged = false;   // el ataque pasa natural
                else { held = cand; hold = 0.0; }
            }
            else if (cand != held)
            {
                if (std::abs (mDec - (float) cand) + 0.02 < std::abs (mDec - (float) held) || ! inMask (held, s.mask))
                { held = cand; hold = 0.0; susU *= 0.5; }
            }
            if (engaged)
            {
                hold += dt;
                if (hold >= 0.2) susU += (1.0 - susU) * (1.0 - std::exp (-dt / 0.35));
                const double human = std::clamp (s.human, 0.0, 1.0);
                const double tau = std::max (0.0, s.speedMs) * 0.001 + 0.18 * human * susU;
                double raw = (double) held - (double) r.midi;
                hcorr += (raw - hcorr) * (dt <= 0.0 ? 1.0 : 1.0 - std::exp (-dt / 0.025));
                if (s.flex > 0.001)
                {
                    const double w = 0.62 - 0.5 * std::clamp (s.flex, 0.0, 1.0);
                    raw *= std::clamp ((2.0 * w - std::abs (raw)) / w, 0.0, 1.0);
                }
                if (tau <= 1.0e-4 || dt <= 0.0) corr = raw;
                else corr += (raw - corr) * (1.0 - std::exp (-dt / tau));
            }
            else
            {
                corr += (0.0 - corr) * (1.0 - std::exp (-dt / 0.03));
                hcorr = 0.0;
            }
            per = r.period;
        }

        const float val = (float) (corr * std::clamp (s.amount, 0.0, 1.0));
        const float hv = (float) hcorr;
        const long long from = lastCtrlT < 0 ? r.t - hopSamples : lastCtrlT;
        const long long span = std::max<long long> (1, r.t - from);
        const float noteVal = (float) (r.voiced ? held : -1);
        for (long long u = from + 1; u <= r.t; ++u)
        {
            const float f = (float) (u - from) / (float) span;
            const size_t k = (size_t) (u & ringMask);
            ringC[k] = lastVal + f * (val - lastVal);
            ringH[k] = lastH + f * (hv - lastH);
            ringP[k] = (per > 0.0f && lastPer > 0.0f) ? lastPer + f * (per - lastPer) : per;
            ringN[k] = noteVal;
        }
        lastCtrlT = r.t; lastVal = val; lastPer = per; lastH = hv;

        meters.inMidi.store (r.voiced ? r.midi : 0.0f);
        meters.outMidi.store (r.voiced ? r.midi + val : 0.0f);
        meters.target.store (r.voiced ? held : -1);
        meters.voiced.store (r.voiced);
        histTick += dt > 0.0 ? dt : (double) hopSamples / sr;
        if (histTick >= 0.012)
        {
            histTick = 0.0;
            const int hp = (meters.histPos.load() + 1) % TuneMeters::historySize;
            meters.inHist[hp].store (r.voiced ? r.midi : 0.0f);
            meters.outHist[hp].store (r.voiced ? r.midi + val : 0.0f);
            meters.histPos.store (hp);
        }
    }

    double sr = 48000.0;
    bool directMode = false;
    tt2::PitchDetector2 det;
    tt2::Psola2 psola;
    toptune::CycleShifter cycle;
    std::array<HVoice, numVoices> voices;
    tvc::PitchShifter dblL, dblR;
    int hopSamples = 136, preDelay = 0, latency = 0, decim = 4, frameDec = 552, tauMaxDec = 172;
    double dsr = 12000.0;
    std::vector<float> preL, preR, dryL, dryR, ringC, ringP, ringH, ringN;
    long long preMask = 0, dryMask = 0, ringMask = 0;
    double onMix = -1.0;
    std::vector<Rec> recs;
    long long now = 0, recCount = 0, ctrlIdx = 0, lastCtrlT = -1;
    float lastVal = 0.0f, lastPer = 0.0f, lastH = 0.0f;
    double corr = 0.0, hcorr = 0.0, hold = 0.0, susU = 0.0;
    int held = -1;
    bool voiced = false, prevRecVoiced = false; int voicedRun = 0, unvoicedRun = 0, octaveRun = 0; float lastM = 0.0f;
    long long voicedSince = 0;
    double lfoA = 0.0, lfoB = 0.37, histTick = 0.0;
    double vibPhase = 0.0, vibEnv = 0.0, vibHold = 0.0; int vibNote = -1;
};
} // namespace qz
