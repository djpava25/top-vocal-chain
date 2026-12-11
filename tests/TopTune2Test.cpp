// Pruebas de Top Tune 2 contra las mediciones (tests/TopTune2Ref.h, 19 exportaciones de la referencia que eligio el
// usuario). La voz de prueba se sintetiza aqui igual que prueba_TUNE_AnalogHM.wav (tono conocido muestra a muestra)
// y el tono de salida se mide con demodulacion de armonicos, como en las mediciones.
#include "TopTune2Processor.h"
#include "TopTune2Editor.h"
#include "TopTune2Ref.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>
#include <complex>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-44s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static void setP (TopTune2Processor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static const double SR = 48000.0, A3 = 220.0, C4 = 261.6255653, E4 = 329.6275569, A4 = 440.0;
using Vec = std::vector<double>;
static double cents (double f, double c) { return f * std::pow (2.0, c / 1200.0); }

//==============================================================================
// Voz sintetica: fuente de armonicos con los formantes de la vocal "a" (igual que el archivo de prueba)
struct Voice { std::vector<float> x; Vec f0; };
static double envA (double f)
{
    static const double F[4][3] { { 700, 80, 1.0 }, { 1220, 90, 0.5 }, { 2600, 120, 0.25 }, { 3500, 150, 0.1 } };
    double e = 0;
    for (auto& v : F) e += v[2] / (1.0 + std::pow ((f - v[0]) / v[1], 2.0));
    return e * std::min (1.0, std::pow (f / 120.0, 2.0)) / (1.0 + f / 3000.0) + 1e-4;
}
static void sing (Voice& v, const Vec& f0, double levelDb = -12.0)
{
    const size_t n = f0.size();
    std::vector<double> y (n, 0.0), ph (n);
    double acc = 0; for (size_t i = 0; i < n; ++i) { acc += 2 * juce::MathConstants<double>::pi * f0[i] / SR; ph[i] = acc; }
    const double fmin = *std::min_element (f0.begin(), f0.end());
    const int kmax = (int) (12000.0 / fmin);
    for (int k = 1; k <= kmax; ++k)
        for (size_t i = 0; i < n; ++i)
        {
            const double fk = k * f0[i];
            if (fk < std::min (12000.0, SR / 2 - 2000)) y[i] += envA (fk) / std::pow (k, 0.6) * std::sin (k * ph[i]);
        }
    const size_t na = (size_t) (0.03 * SR), nr = (size_t) (0.05 * SR);
    for (size_t i = 0; i < na && i < n; ++i) y[i] *= (double) i / (double) na;
    for (size_t i = 0; i < nr && i < n; ++i) y[n - 1 - i] *= (double) i / (double) nr;
    double pk = 1e-12; for (auto s : y) pk = std::max (pk, std::abs (s));
    const double g = std::pow (10.0, levelDb / 20.0) / pk;
    for (size_t i = 0; i < n; ++i) { v.x.push_back ((float) (y[i] * g)); v.f0.push_back (f0[i]); }
}
static void silence (Voice& v, double sec) { for (int i = 0; i < (int) (sec * SR); ++i) { v.x.push_back (0.0f); v.f0.push_back (0.0); } }
static Vec hold (double f, double sec, double c = 0.0, double drift = 0.0)
{
    Vec r ((size_t) (sec * SR));
    for (size_t i = 0; i < r.size(); ++i) r[i] = cents (f, c + drift * (double) i / (double) r.size());
    return r;
}
static Vec vibrato (double f, double sec, double depth, double rate = 5.5)
{
    Vec r ((size_t) (sec * SR));
    for (size_t i = 0; i < r.size(); ++i) r[i] = cents (f, depth * std::sin (2 * juce::MathConstants<double>::pi * rate * (double) i / SR));
    return r;
}

//==============================================================================
struct Run { std::vector<float> L, R; Vec corr; int latency = 0; };
static Run run (TopTune2Processor& p, const Voice& v)
{
    p.setPlayConfigDetails (2, 2, SR, 512);
    p.prepareToPlay (SR, 512);
    const int lat = p.getLatencySamples(), N = (int) v.x.size();
    Run r; r.latency = lat;
    juce::AudioBuffer<float> b (2, 512);
    for (int pos = 0; pos < N + lat; pos += 512)
    {
        const int n = std::min (512, N + lat - pos);
        b.clear();
        for (int i = 0; i < n; ++i) { const float s = pos + i < N ? v.x[(size_t) (pos + i)] : 0.0f; b.setSample (0, i, s); b.setSample (1, i, s); }
        juce::MidiBuffer m; p.processBlock (b, m);
        for (int i = 0; i < n; ++i) if (pos + i >= lat) { r.L.push_back (b.getSample (0, i)); r.R.push_back (b.getSample (1, i)); }
        const int ready = std::min (N, pos + n - (int) (0.4 * SR));
        while ((int) r.corr.size() < ready) r.corr.push_back (100.0 * p.correctionAt ((long long) r.corr.size()));
    }
    while ((int) r.corr.size() < N) r.corr.push_back (100.0 * p.correctionAt ((long long) r.corr.size()));
    return r;
}

// filtro paso bajo de 2o orden (RBJ), ida y vuelta dos veces (sin desfase)
static void lowpassZero (std::vector<double>& x, double fc)
{
    const double w = 2 * juce::MathConstants<double>::pi * fc / SR, al = std::sin (w) / (2 * 0.7071), cw = std::cos (w), a0 = 1 + al;
    const double b0 = (1 - cw) / 2 / a0, b1 = (1 - cw) / a0, b2 = b0, a1 = -2 * cw / a0, a2 = (1 - al) / a0;
    for (int pass = 0; pass < 4; ++pass)
    {
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        if (pass % 2 == 1) std::reverse (x.begin(), x.end());
        for (auto& s : x) { const double y = b0 * s + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = s; y2 = y1; y1 = y; s = y; }
        if (pass % 2 == 1) std::reverse (x.begin(), x.end());
    }
}
// desvio del tono de salida respecto de la entrada (cents), por demodulacion con la fase de entrada
static Vec trackCents (const std::vector<float>& y, const Vec& f0)
{
    const size_t n = std::min (y.size(), f0.size());
    Vec ph (n); double acc = 0; for (size_t i = 0; i < n; ++i) { acc += 2 * juce::MathConstants<double>::pi * f0[i] / SR; ph[i] = acc; }
    Vec num (n, 0.0), den (n, 0.0);
    for (int k = 1; k <= 3; ++k)
    {
        Vec re (n), im (n);
        for (size_t i = 0; i < n; ++i) { re[i] = y[i] * std::cos (k * ph[i]); im[i] = -y[i] * std::sin (k * ph[i]); }
        lowpassZero (re, 35.0); lowpassZero (im, 35.0);
        for (size_t i = 1; i < n; ++i)
        {
            const std::complex<double> a (re[i - 1], im[i - 1]), b (re[i], im[i]);
            const double dphi = std::arg (b * std::conj (a)), w = std::norm (b);
            num[i] += w * dphi * SR / (2 * juce::MathConstants<double>::pi) / k; den[i] += w;
        }
    }
    Vec c (n, 0.0);
    for (size_t i = 1; i < n; ++i)
        c[i] = f0[i] > 0 && den[i] > 1e-20 ? 1200.0 * std::log2 (std::max (1e-3, 1.0 + num[i] / den[i] / f0[i])) : 0.0;
    return c;
}
static double median (Vec v) { if (v.empty()) return 0; std::sort (v.begin(), v.end()); return v[v.size() / 2]; }
static double medianOf (const Vec& c, double t0, double t1) { return median (Vec (c.begin() + (long) (t0 * SR), c.begin() + (long) (t1 * SR))); }
// ganancia a 5.5 Hz del vibrato que queda en la salida
static double vibGain (const Vec& outDev, const Vec& f0, double ref, double t0, double t1, double start)
{
    std::complex<double> X, O;
    for (long i = (long) ((start + t0) * SR); i < (long) ((start + t1) * SR); ++i)
    {
        const double t = (double) i / SR, x = 1200.0 * std::log2 (f0[(size_t) i] / ref);
        const auto e = std::polar (1.0, -2 * juce::MathConstants<double>::pi * 5.5 * t);
        X += x * e; O += (x + outDev[(size_t) i]) * e;
    }
    return std::abs (O / X);
}
static TopTune2Processor* fresh (std::unique_ptr<TopTune2Processor>& p, std::initializer_list<std::pair<const char*, float>> v)
{
    p = std::make_unique<TopTune2Processor>();
    setP (*p, "scale", 0);   // C mayor, como la referencia
    for (auto& [id, val] : v) setP (*p, id, val);
    return p.get();
}
static int baseLatency() { TopTune2Processor p; p.setPlayConfigDetails (2, 2, SR, 512); p.prepareToPlay (SR, 512); return p.getLatencySamples(); }

//==============================================================================
static void testSpeedAndAmount()
{
    // C4 -40 cents, 1.6 s, despues de 0.3 s de silencio
    Voice v; silence (v, 0.3); sing (v, hold (C4, 1.6, -40.0)); silence (v, 0.2);
    for (int i = 0; i < tt2ref::nSpeeds; ++i)
    {
        std::unique_ptr<TopTune2Processor> p; fresh (p, { { "speed", (float) tt2ref::speedMs[i] } });
        const auto r = run (*p, v);
        const double fin = medianOf (r.corr, 1.4, 1.8);
        // tiempos al 10 % y al 63 % del valor final -> constante de tiempo
        double t10 = -1, t63 = -1;
        for (size_t k = (size_t) (0.3 * SR); k < r.corr.size(); ++k)
        {
            if (t10 < 0 && std::abs (r.corr[k]) >= 0.1 * std::abs (fin)) t10 = (double) k / SR;
            if (t63 < 0 && std::abs (r.corr[k]) >= (1.0 - std::exp (-1.0)) * std::abs (fin)) { t63 = (double) k / SR; break; }
        }
        const double tau = (t63 - t10) / (1.0 - std::log (1.0 / 0.9)) * 1000.0;
        const double onset = (t10 - 0.3) * 1000.0 - tau * std::log (1.0 / 0.9);
        const double ref = tt2ref::tauMs[i];
        const juce::String nm = "velocidad " + juce::String ((int) tt2ref::speedMs[i]) + " ms";
        report (nm.toRawUTF8(), std::abs (tau - ref) <= std::max (2.5, 0.12 * ref) && std::abs (fin - 40.0) < 0.6,
                "tau " + juce::String (tau, 1) + " ms (ref " + juce::String (ref, 1) + "), final " + juce::String (fin, 2) + " cents");
        if (i == 1) report ("inicio de la correccion", std::abs (onset - tt2ref::onsetMs) < 6.0, juce::String (onset, 1) + " ms (ref " + juce::String (tt2ref::onsetMs, 1) + ")");
    }
    for (float am : { 50.0f, 75.0f })
    {
        std::unique_ptr<TopTune2Processor> p; fresh (p, { { "speed", 0.0f }, { "amount", am } });
        const auto r = run (*p, v);
        const double fr = medianOf (r.corr, 1.0, 1.8) / 40.0, ref = am == 50.0f ? tt2ref::amount50 : tt2ref::amount75;
        const juce::String nm = "cantidad " + juce::String ((int) am) + " %";
        report (nm.toRawUTF8(), std::abs (fr - ref) < 0.015, "fraccion " + juce::String (fr, 3) + " (ref " + juce::String (ref, 3) + ")");
    }
}

static void testSteadyAndExactPitch()
{
    Voice v; silence (v, 0.2);
    const double starts[3] { 0.2, 2.4, 4.6 };
    sing (v, hold (C4, 2.0, -40.0)); silence (v, 0.2); sing (v, hold (E4, 2.0, 15.0)); silence (v, 0.2); sing (v, hold (A4, 2.0, -20.0)); silence (v, 0.2);
    std::unique_ptr<TopTune2Processor> p; fresh (p, { { "speed", 25.0f } });
    const auto r = run (*p, v);
    const auto dev = trackCents (r.L, v.f0);
    double worst = 0;
    juce::String info;
    for (int i = 0; i < 3; ++i)
    {
        const double d = medianOf (dev, starts[i] + 0.8, starts[i] + 1.8);
        worst = std::max (worst, std::abs (d - tt2ref::steady[i]));
        info << juce::String (d, 2) << " ";
    }
    report ("notas sostenidas (tono de salida real)", worst < 0.6, "cents " + info + "(ref 40 -15 20), error max " + juce::String (worst, 2));
}

static void testVibrato()
{
    Voice v; silence (v, 0.3); sing (v, vibrato (A3, 3.0, 20.0)); silence (v, 0.2);
    for (int i = 0; i < 6; ++i)
    {
        std::unique_ptr<TopTune2Processor> p; fresh (p, { { "speed", (float) tt2ref::vibSpeed[i] } });
        const auto r = run (*p, v);
        const auto dev = trackCents (r.L, v.f0);
        const double gn = vibGain (dev, v.f0, A3, 0.5, 2.7, 0.3), ref = tt2ref::vibGain[i];
        const juce::String nm = "vibrato con velocidad " + juce::String ((int) tt2ref::vibSpeed[i]);
        // con 10 ms la referencia deja algo mas (su detector suaviza el vibrato ~10 %): margen mayor
        report (nm.toRawUTF8(), std::abs (gn - ref) < (i == 1 ? 0.14 : 0.09), "queda " + juce::String (gn, 3) + " (ref " + juce::String (ref, 3) + ")");
    }
}

static void testSustain()
{
    Voice v; silence (v, 0.3); sing (v, vibrato (A3, 3.0, 50.0)); silence (v, 0.2);
    for (float s : { 0.0f, -50.0f })
    {
        std::unique_ptr<TopTune2Processor> p; fresh (p, { { "speed", 0.0f }, { "sustain", s } });
        const auto r = run (*p, v);
        const auto dev = trackCents (r.L, v.f0);
        const double gn = vibGain (dev, v.f0, A3, 0.6, 1.2, 0.3), ref = s < 0 ? tt2ref::sustainGain : tt2ref::sustainOffGain;
        const juce::String nm = juce::String::fromUTF8 ("sost\xc3\xa9n ") + juce::String ((int) s) + ": vibrato largo";
        report (nm.toRawUTF8(), std::abs (gn - ref) < 0.12, "queda " + juce::String (gn, 3) + " (ref " + juce::String (ref, 3) + ")");
    }
}

static Voice glideVoice()
{
    Voice v; silence (v, 0.3);
    Vec f; const int n = (int) (3.0 * SR);
    for (int i = 0; i < n; ++i) f.push_back (A3 * std::pow (2.0, (double) i / n));
    for (int i = 0; i < n; ++i) f.push_back (A4 * std::pow (2.0, -(double) i / n));
    sing (v, f); silence (v, 0.2);
    return v;
}
// cambios de nota de la salida: mesetas (nota estable 30 ms) y el momento en que la salida cruza el punto medio
// entre una meseta y la siguiente
static std::vector<std::pair<double, int>> switches (const Vec& dev, const Vec& f0, double start)
{
    std::vector<std::pair<double, int>> s; int prev = -1000; size_t prevIdx = 0;
    const int hop = 24, need = (int) (0.03 * SR);
    auto midiAt = [&] (size_t k) { return 69.0 + 12.0 * std::log2 (f0[k] / 440.0) + dev[k] / 100.0; };
    for (size_t i = (size_t) ((start + 0.15) * SR); i + (size_t) need < dev.size() && f0[i + (size_t) need] > 0; i += hop)
    {
        const int nn = (int) std::lround (midiAt (i));
        bool stable = true; for (size_t k = i; k < i + (size_t) need; k += hop) if ((int) std::lround (midiAt (k)) != nn) { stable = false; break; }
        if (! stable || nn == prev) continue;
        double t = (double) i / SR - start;
        if (prev > -1000)
        {
            const double mid = 0.5 * (prev + nn), dir = nn > prev ? 1.0 : -1.0;
            for (size_t k = prevIdx; k <= i; ++k) if ((midiAt (k) - mid) * dir > 0) { t = (double) k / SR - start; break; }
        }
        s.push_back ({ t, nn }); prev = nn; prevIdx = i;
    }
    return s;
}
static void testScaleAndSwitching()
{
    const auto v = glideVoice();
    std::unique_ptr<TopTune2Processor> p; fresh (p, { { "speed", 0.0f } });
    const auto r = run (*p, v);
    const auto dev = trackCents (r.L, v.f0);
    const auto sw = switches (dev, v.f0, 0.3);
    bool notesOk = (int) sw.size() == tt2ref::nSteps + 1;
    double worst = 0, sum = 0;
    for (int i = 0; i < (int) sw.size() && notesOk; ++i)
    {
        notesOk = sw[(size_t) i].second == tt2ref::glideNotes[i];
        if (i > 0 && notesOk) { const double e = (sw[(size_t) i].first - tt2ref::glideSwitch[i - 1]) * 1000.0; worst = std::max (worst, std::abs (e)); sum += e; }
    }
    report ("escala C mayor: notas del deslizamiento", notesOk, juce::String ((int) sw.size()) + " notas (ref " + juce::String (tt2ref::nSteps + 1) + ")");
    report ("cambio de nota en el punto medio", notesOk && worst < 8.0, "diferencia max " + juce::String (worst, 1) + " ms, media " + juce::String (sum / tt2ref::nSteps, 1) + " ms");

    // velocidad negativa: cambia antes
    std::unique_ptr<TopTune2Processor> q; fresh (q, { { "speed", -3.0f } });
    const auto rn = run (*q, v);
    const auto swn = switches (trackCents (rn.L, v.f0), v.f0, 0.3);
    Vec d;
    for (size_t i = 1; i < std::min (sw.size(), swn.size()); ++i) if (sw[i].second == swn[i].second) d.push_back ((sw[i].first - swn[i].first) * 1000.0);
    const double earlier = median (d);
    report ("velocidad -3: cambia antes", earlier > 0.3 && earlier < 4.0, juce::String (earlier, 2) + " ms antes (ref " + juce::String (tt2ref::negEarlierMs, 1) + ")");
}

static void testStabiliser()
{
    // nota corta de 150 ms (C4 +40) entre silencios
    Voice v; silence (v, 0.3); sing (v, hold (C4, 0.15, 40.0, -15.0)); silence (v, 0.3);
    std::unique_ptr<TopTune2Processor> a; fresh (a, { { "speed", 0.0f }, { "stab", 1.0f } });
    std::unique_ptr<TopTune2Processor> b; fresh (b, { { "speed", 0.0f }, { "stab", 3.0f } });
    const auto ra = run (*a, v), rb = run (*b, v);
    const double ca = medianOf (ra.corr, 0.36, 0.43), cb = medianOf (rb.corr, 0.36, 0.43);
    report ("estabilizador corto: corrige nota de 150 ms", ca < -25.0, juce::String (ca, 1) + " cents");
    report ("estabilizador largo: la deja natural", std::abs (cb) < 1.0, juce::String (cb, 1) + " cents");
    const int extra = ra.latency - baseLatency();
    report ("estabilizador: latencia extra", extra > (int) (0.19 * SR), juce::String (extra * 1000.0 / SR, 1) + " ms");
}

static void testDirect()
{
    Voice v; silence (v, 0.3); sing (v, hold (C4, 1.6, -40.0)); silence (v, 0.2);
    std::unique_ptr<TopTune2Processor> p; fresh (p, { { "speed", 20.0f }, { "direct", 1.0f } });
    const auto r = run (*p, v);
    const auto dev = trackCents (r.L, v.f0);
    const double fin = medianOf (dev, 1.0, 1.8);
    report ("Directo: latencia y correccion", r.latency * 1000.0 / SR < 10.0 && std::abs (fin - 40.0) < 1.0,
            juce::String (r.latency * 1000.0 / SR, 1) + " ms, nota " + juce::String (fin, 2) + " cents");
}

// A constant input isolates overlap modulation from the source waveform.
static void testChangingGrainOverlap()
{
    tt2::Psola2 shifter;
    shifter.configure (70.0, 1.0, true);
    shifter.prepare (SR);
    float worst = 0.0f;
    for (int i = 0; i < 24000; ++i)
    {
        const bool high = (i / 2400) % 2 != 0;
        float l = 0.2f, r = -0.1f;
        shifter.process (l, r, true, high ? 190.0 : 250.0, high ? 1.08 : 0.95, 1.0);
        if (i > 4000)
            worst = std::max (worst, std::max (std::abs (l - 0.2f), std::abs (r + 0.1f)));
    }
    report ("Grain overlap at pitch transitions", worst < 0.002f, juce::String (worst, 6));
}

static void testVocalTracking()
{
    Voice soft; silence (soft, 0.1); sing (soft, hold (A3, 1.2, 32));
    for (auto& x : soft.x) x *= 0.014f;
    std::unique_ptr<TopTune2Processor> p;
    fresh (p, { { "speed", 20.0f } });
    const auto quiet = run (*p, soft);
    const double shift = medianOf (trackCents (quiet.L, soft.f0), 0.4, 1.0);
    report ("Quiet voiced tail", std::abs (shift + 32) < 2.0, juce::String (shift, 2));

    fresh (p, { { "amount", 0.0f } });
    const auto dry = run (*p, soft);
    double peakDiff = 0;
    for (size_t i = 0; i < soft.x.size(); ++i)
        peakDiff = std::max (peakDiff, (double) std::abs (dry.L[i] - soft.x[i]));
    report ("Zero amount preserves aligned source", peakDiff < 1e-6, juce::String (peakDiff, 8));
}

static double rms (const std::vector<float>& x, double t0, double t1) { double s = 0; long n = 0; for (long i = (long) (t0 * SR); i < (long) (t1 * SR); ++i, ++n) s += (double) x[(size_t) i] * x[(size_t) i]; return std::sqrt (s / std::max (1L, n)); }
static void testDouble()
{
    Voice v; silence (v, 0.3); sing (v, hold (C4, 2.0, -40.0)); silence (v, 0.3);
    std::unique_ptr<TopTune2Processor> p; fresh (p, { { "speed", 25.0f }, { "dbl_mix", 50.0f }, { "dbl_width", 100.0f } });
    const auto r = run (*p, v);
    std::vector<float> in (v.x), side (r.L.size()), mid (r.L.size());
    for (size_t i = 0; i < r.L.size(); ++i) { side[i] = 0.5f * (r.L[i] - r.R[i]); mid[i] = 0.5f * (r.L[i] + r.R[i]); }
    const double ri = rms (in, 0.7, 1.7);
    const double gl = rms (r.L, 0.7, 1.7) / ri, gr = rms (r.R, 0.7, 1.7) / ri, gm = rms (mid, 0.7, 1.7) / ri, gs = rms (side, 0.7, 1.7) / ri;
    const bool ok = std::abs (gl - tt2ref::dblL) < 0.18 && std::abs (gr - tt2ref::dblR) < 0.18 && std::abs (gm - tt2ref::dblMid) < 0.12 && std::abs (gs - tt2ref::dblSide) < 0.12;
    report ("Doble 50 %: niveles", ok, "L " + juce::String (gl, 2) + " R " + juce::String (gr, 2) + " centro " + juce::String (gm, 2) + " lados " + juce::String (gs, 2)
                                       + " (ref " + juce::String (tt2ref::dblL, 2) + " " + juce::String (tt2ref::dblR, 2) + " " + juce::String (tt2ref::dblMid, 2) + " " + juce::String (tt2ref::dblSide, 2) + ")");
    // retraso de las copias: el lado (solo copias) arranca despues que la entrada
    auto start = [&] (const std::vector<float>& x)
    {
        const double lv = 0.5 * rms (x, 0.6, 1.0);
        for (size_t i = (size_t) (0.25 * SR); i + 96 < x.size(); i += 24) { double s = 0; for (int k = 0; k < 96; ++k) s += (double) x[i + (size_t) k] * x[i + (size_t) k]; if (std::sqrt (s / 96) > lv) return (double) i / SR; }
        return 0.0;
    };
    const double dl = (start (side) - start (in)) * 1000.0;
    report ("Doble: copias detras de la voz", std::abs (dl - tt2ref::dblDelayMs) < 9.0, juce::String (dl, 1) + " ms (ref " + juce::String (tt2ref::dblDelayMs, 0) + ")");
}

static void testStateAndUi()
{
    TopTune2Processor p;
    setP (p, "speed", 37.0f); p.toggleNote (1);
    juce::MemoryBlock mb; p.getStateInformation (mb);
    TopTune2Processor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    report ("estado y escala personalizada", std::abs (q.apvts.getRawParameterValue ("speed")->load() - 37.0f) < 0.2f
                                              && (int) q.apvts.getRawParameterValue ("scale")->load() == TopTune2Processor::scaleCustom
                                              && q.getActiveMask() == p.getActiveMask(), "mascara " + juce::String::toHexString (q.getActiveMask()));
    bool presetsOk = p.getNumPrograms() >= 8;
    for (int i = 0; i < p.getNumPrograms(); ++i) { p.setCurrentProgram (i); presetsOk = presetsOk && p.getProgramName (i).isNotEmpty(); }
    report ("presets", presetsOk, juce::String (p.getNumPrograms()) + " presets");
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    ed->setSize (TopTune2Editor::baseW, TopTune2Editor::baseH);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds());
    report ("ventana", img.getWidth() == TopTune2Editor::baseW, juce::String (img.getWidth()) + "x" + juce::String (img.getHeight()));
}

//==============================================================================
static int render (int argc, char** argv)
{
    juce::File in (argv[2]), out (argv[3]);
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (in));
    if (! rd) { std::printf ("no se pudo leer %s\n", argv[2]); return 1; }
    const int N = (int) rd->lengthInSamples;
    juce::AudioBuffer<float> x (2, N); rd->read (&x, 0, N, 0, true, true);
    TopTune2Processor p;
    juce::String corrPath;
    for (int a = 4; a < argc; ++a)
    {
        juce::String kv (argv[a]);
        if (kv.startsWith ("corr=")) { corrPath = kv.fromFirstOccurrenceOf ("=", false, false); continue; }
        setP (p, kv.upToFirstOccurrenceOf ("=", false, false), kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
    }
    p.setPlayConfigDetails (2, 2, rd->sampleRate, 512);
    p.prepareToPlay (rd->sampleRate, 512);
    const int lat = p.getLatencySamples();
    juce::AudioBuffer<float> y (2, N + lat), b (2, 512);
    std::vector<float> corr;
    for (int pos = 0; pos < N + lat; pos += 512)
    {
        const int n = std::min (512, N + lat - pos);
        b.clear();
        for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < n; ++i) b.setSample (ch, i, pos + i < N ? x.getSample (ch, pos + i) : 0.0f);
        juce::MidiBuffer m; p.processBlock (b, m);
        for (int ch = 0; ch < 2; ++ch) y.copyFrom (ch, pos, b, ch, 0, n);
        const int ready = std::min (N, pos + n - (int) (0.4 * rd->sampleRate));
        while ((int) corr.size() < ready) corr.push_back (p.correctionAt ((long long) corr.size()));
    }
    if (corrPath.isNotEmpty()) { juce::File cf (corrPath); cf.deleteFile(); juce::FileOutputStream fo { cf }; fo.write (corr.data(), corr.size() * 4); }
    juce::AudioBuffer<float> z (2, N);
    for (int ch = 0; ch < 2; ++ch) z.copyFrom (ch, 0, y, ch, lat, N);
    out.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (out), rd->sampleRate, 2, 32, {}, 0));
    w->writeFromAudioSampleBuffer (z, 0, N);
    std::printf ("latencia %d muestras\n", lat);
    return 0;
}

static int snapshot (const char* path)
{
    TopTune2Processor p;
    setP (p, "scale", 0); setP (p, "speed", 20);
    p.setPlayConfigDetails (2, 2, SR, 512);
    p.prepareToPlay (SR, 512);
    juce::AudioBuffer<float> b (2, 512);
    double ph = 0.0;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto* e = dynamic_cast<TopTune2Editor*> (ed.get());
    for (int blk = 0; blk < 200; ++blk)
    {
        for (int i = 0; i < 512; ++i)
        {
            const double t = (blk * 512 + i) / SR;
            const double f = 220.0 * std::pow (2.0, (23.0 + 8.0 * std::sin (6.2831853 * 5.0 * t) - (t < 1.0 ? 200.0 * (1.0 - t) : 0.0)) / 1200.0);
            ph += 6.283185307 * f / SR;
            float x = 0.0f; for (int k = 1; k < 14; ++k) x += (float) (std::sin (k * ph) / std::pow (k, 0.8) * (k == 3 ? 1.8 : 1.0));
            b.setSample (0, i, 0.08f * x); b.setSample (1, i, 0.08f * x);
        }
        juce::MidiBuffer m; p.processBlock (b, m);
        if (blk % 3 == 0) e->tickNow();
    }
    ed->setSize (TopTune2Editor::baseW, TopTune2Editor::baseH);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File f (path); f.deleteFile();
    juce::FileOutputStream fo (f); juce::PNGImageFormat png; png.writeImageToStream (img, fo);
    std::printf ("captura %s\n", path);
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc >= 4 && juce::String (argv[1]) == "--render") return render (argc, argv);
    if (argc >= 3 && juce::String (argv[1]) == "--snapshot") return snapshot (argv[2]);
    testSpeedAndAmount();
    testSteadyAndExactPitch();
    testVibrato();
    testSustain();
    testScaleAndSwitching();
    testStabiliser();
    testDirect();
    testVocalTracking();
    testChangingGrainOverlap();
    testDouble();
    testStateAndUi();
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODAS LAS PRUEBAS PASARON" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
