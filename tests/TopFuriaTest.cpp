// Pruebas de Top Furia contra el comportamiento publicado del compresor clasico de 8 curvas
// (manual del fabricante y resenas: tiempos 50 us - 30 ms / 50 ms - 3.5 s, opto hasta 20 s, HP Bessel 18 dB/oct
// con -3 dB ~60-65 Hz y -12 dB a 30 Hz, detector HP 100 Hz 6 dB/oct, enfasis en 6 kHz, THD por modo,
// TOTAL dentro de ~1 dB, 2:1 de rodilla larguisima, 6:1 cuya relacion sube despues de la rodilla).
#include "TopFuriaProcessor.h"
#include "TopFuriaEditor.h"
#include <cstdio>
#include <cstring>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-62s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 48000.0, TWO_PI = 6.283185307179586;
static const int BS = 256;
static void setP (TopFuriaProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static float dbAmp (double d) { return (float) std::pow (10.0, d / 20.0); }

struct Run
{
    TopFuriaProcessor& p; std::vector<float> L, R; std::vector<float> gr;
    explicit Run (TopFuriaProcessor& pp, int chans = 2, double sr = SR) : p (pp) { p.setPlayConfigDetails (chans, chans, sr, BS); p.prepareToPlay (sr, BS); }
    template <typename G> void go (double secs, G gen)
    {
        const int chs = p.getTotalNumInputChannels();
        juce::AudioBuffer<float> b (chs, BS);
        const int nb = (int) (secs * SR / BS);
        for (int k = 0; k < nb; ++k)
        {
            const size_t i0 = L.size();
            for (int i = 0; i < BS; ++i) for (int c = 0; c < chs; ++c) b.setSample (c, i, gen ((int) i0 + i, c));
            juce::MidiBuffer m; p.processBlock (b, m);
            for (int i = 0; i < BS; ++i) { L.push_back (b.getSample (0, i)); R.push_back (b.getSample (chs > 1 ? 1 : 0, i)); }
            gr.push_back (p.grDb.load());
        }
    }
};
static auto sine (double hz, float amp) { return [=] (int i, int) { return amp * (float) std::sin (TWO_PI * hz * i / SR); }; }
static double level (const std::vector<float>& x, double hz, double t0, double t1)
{
    double re = 0, im = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i) { const double w = 0.5 - 0.5 * std::cos (TWO_PI * (i - a) / (b - a)); re += x[(size_t) i] * w * std::cos (TWO_PI * hz * i / SR); im += x[(size_t) i] * w * std::sin (TWO_PI * hz * i / SR); }
    return 20 * std::log10 (std::sqrt (re * re + im * im) / (b - a) * 4 + 1e-15);
}
static double thdPct (const std::vector<float>& x, double hz, double t0, double t1)
{
    const double f = level (x, hz, t0, t1); double s = 0;
    for (int k = 2; k <= 9 && k * hz < 20000; ++k) s += std::pow (10.0, (level (x, k * hz, t0, t1) - f) / 10.0);
    return std::sqrt (s) * 100.0;
}
using Setup = std::function<void (TopFuriaProcessor&)>;
static Setup cfg (int ratio, float in = 5, float att = 5, float rel = 5, int color = 0, float out = 5)
{
    return [=] (TopFuriaProcessor& p) { setP (p, "ratio", (float) ratio); setP (p, "input", in); setP (p, "attack", att); setP (p, "release", rel); setP (p, "color", (float) color); setP (p, "output", out); };
}
static Setup plus (Setup a, Setup b) { return [=] (TopFuriaProcessor& p) { a (p); b (p); }; }
static Setup with (const char* id, float v) { return [=] (TopFuriaProcessor& p) { setP (p, id, v); }; }
// reduccion estable (dB) y nivel de salida
static double steady (Setup s, double hz, double inDb, double secs = 1.2, double* outDb = nullptr, std::vector<float>* keep = nullptr)
{
    TopFuriaProcessor p; s (p); Run r (p); r.go (secs, sine (hz, dbAmp (inDb)));
    if (outDb) *outDb = level (r.L, hz, secs - 0.4, secs - 0.02);
    if (keep) *keep = r.L;
    return r.gr.back();
}
// entrada (dBFS) que produce 'target' dB de reduccion
static double inFor (Setup s, double target, double hz = 1000)
{
    double a = -60, b = 6;
    for (int it = 0; it < 16; ++it) { const double m = 0.5 * (a + b); (steady (s, hz, m, 0.6) > target ? b : a) = m; }
    return 0.5 * (a + b);
}

// --------------------------------------------------------------------------- motor a nivel de muestra (96 kHz)
struct EngRun
{
    tfu::Engine e; double fs = 96000.0; std::vector<double> gr;
    explicit EngRun (tfu::Settings s) { e.prepare (fs, 1); e.set (s, true); }
    void hold (double amp, double secs) { const int n = (int) (secs * fs); for (int i = 0; i < n; ++i) { double v[2] = { amp, 0 }; e.process (v); gr.push_back (e.grDb()); } }
};
static double timeTo (const std::vector<double>& g, size_t from, double level, bool rising, double fs)
{
    for (size_t i = from; i < g.size(); ++i) if (rising ? g[i] >= level : g[i] <= level) return (double) (i - from) / fs;
    return 1e9;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopFuriaProcessor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 1);
        { Run r (p); r.go (1.2, [] (int i, int) { return 0.40f * (float) std::sin (TWO_PI * 220.0 * i / SR) * (float) (0.6 + 0.4 * std::sin (TWO_PI * 1.3 * i / SR)); }); }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true); if (argc > 4 && juce::String (argv[4]) == "full") ed->setSize (TopFuriaEditor::W, TopFuriaEditor::H);
        if (argc > 4 && juce::String (argv[4]).containsOnly ("0123456789")) ed->setSize (juce::String (argv[4]).getIntValue(), juce::String (argv[4]).getIntValue() * TopFuriaEditor::H / TopFuriaEditor::W);
        if (auto* te = dynamic_cast<TopFuriaEditor*> (ed.get())) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }

    // ---------------------------------------------------------------- 1. ganancia y respuesta (1:1 LIMPIO)
    {
        double out; steady (cfg (0), 1000, -30, 0.6, &out);
        report ("Ganancia unidad (1:1, ENTRADA 5, SALIDA 5)", std::abs (out + 30) < 0.2, juce::String (out + 30, 2) + " dB");
        double lo = 1e9, hi = -1e9;
        for (double hz : { 20.0, 40.0, 100.0, 1000.0, 5000.0, 10000.0, 16000.0, 20000.0 })
        { double o; steady (cfg (0), hz, -30, 0.8, &o); lo = std::min (lo, o + 30); hi = std::max (hi, o + 30); }
        report ("Respuesta 20 Hz - 20 kHz en LIMPIO (espec. 2 Hz-160 kHz)", lo > -0.5 && hi < 0.5, juce::String (lo, 2) + " .. " + juce::String (hi, 2) + " dB");
        double o9; steady (cfg (0, 9), 1000, -40, 0.6, &o9);
        report ("ENTRADA 9 = +16 dB", std::abs (o9 + 40 - 16) < 0.3, juce::String (o9 + 40, 2) + " dB");
    }
    // ---------------------------------------------------------------- 2. curvas estaticas por relacion
    {
        report ("1:1: no comprime ni a 0 dBFS", steady (cfg (0), 1000, 0) < 0.05, juce::String (steady (cfg (0), 1000, 0), 2) + " dB");
        const double g2low = steady (cfg (1), 1000, -24), g2 = steady (cfg (1), 1000, -10);
        report ("2:1: la rodilla empieza muy abajo (GR a -24 dBFS)", g2low > 0.1 && g2low < 1.5, juce::String (g2low, 2) + " dB");
        report ("2:1: compresion suave a -10 dBFS", g2 > 1.5 && g2 < 7.0, juce::String (g2, 2) + " dB");
        double a, b; steady (cfg (1), 1000, -6, 1.2, &a); steady (cfg (1), 1000, 0, 1.2, &b);
        report ("2:1: arriba la relacion es ~2:1 (no limita)", (b - a) > 2.3 && (b - a) < 3.6, "sube " + juce::String (b - a, 2) + " dB con +6 dB");
        double s1, s2, s3; steady (cfg (4), 1000, -16, 1.2, &s1); steady (cfg (4), 1000, -10, 1.2, &s2); steady (cfg (4), 1000, -2, 1.2, &s3);
        const double r1 = 6.0 / std::max (1e-3, s2 - s1), r2 = 8.0 / std::max (1e-3, s3 - s2);
        report ("6:1: la relacion sigue subiendo despues de la rodilla", r2 > r1 * 1.3 && r2 > 5.0, juce::String (r1, 1) + ":1 -> " + juce::String (r2, 1) + ":1");
        double l1, l2; steady (cfg (6, 5, 3), 1000, -6, 1.2, &l1); steady (cfg (6, 5, 3), 1000, 0, 1.2, &l2);
        report ("20:1: limita (sube menos de 1 dB con +6 dB)", (l2 - l1) < 1.0, juce::String (l2 - l1, 2) + " dB");
        double n1, n2; steady (cfg (7, 5, 3), 1000, -8, 1.2, &n1); steady (cfg (7, 5, 3), 1000, 0, 1.2, &n2);
        report ("TOTAL: ladrillo, la salida queda dentro de ~1 dB", (n2 - n1) < 1.0, juce::String (n2 - n1, 2) + " dB con +8 dB");
        // umbral: con relaciones mas altas hace falta mas nivel para el mismo 3 dB de reduccion
        double prev = -100; bool up = true; juce::String list;
        for (int r : { 1, 2, 3, 4, 6, 7 }) { const double t = inFor (cfg (r, 5, 3), 1.0); if (t <= prev) up = false; prev = t; list << juce::String (t, 1) << " "; }
        report ("Cada relacion trae su umbral (sube de 2:1 a TOTAL)", up, list.trim() + " dBFS");
    }
    // ---------------------------------------------------------------- 3. tiempos (motor por muestra a 96 kHz)
    {
        auto attackT = [] (double knob)
        {
            tfu::Settings s; s.ratio = tfu::r6; s.attack = knob; s.release = 5; s.input = 5;
            EngRun r (s); r.hold (0.01, 0.2); const size_t i0 = r.gr.size(); r.hold (0.5, knob > 8 ? 0.4 : 0.05);
            const double fin = r.gr.back();
            return timeTo (r.gr, i0, 0.632 * fin, true, r.fs);
        };
        const double a0 = attackT (0), a10 = attackT (10);
        report ("Ataque en 0 = ~50 us", a0 > 20e-6 && a0 < 100e-6, juce::String (a0 * 1e6, 1) + " us");
        report ("Ataque en 10 = ~30 ms", a10 > 0.020 && a10 < 0.040, juce::String (a10 * 1000, 1) + " ms");
        tfu::Settings s4; s4.ratio = tfu::r4; s4.attack = 0; EngRun r4 (s4); r4.hold (0.01, 0.1); const size_t j0 = r4.gr.size(); r4.hold (0.5, 0.02);
        const double a4 = timeTo (r4.gr, j0, 0.632 * r4.gr.back(), true, r4.fs);
        report ("Ataque en 0 con 4:1 es todavia mas rapido", a4 < a0 * 0.8, juce::String (a4 * 1e6, 1) + " us");
        auto releaseT = [] (double knob, int ratio)
        {
            tfu::Settings s; s.ratio = ratio; s.attack = 2; s.release = knob;
            EngRun r (s); r.hold (0.5, 0.5); const double g0 = r.gr.back(); const size_t i0 = r.gr.size();
            r.hold (0.0001, knob > 8 ? 12.0 : 0.6);
            return timeTo (r.gr, i0, 0.1 * g0, false, r.fs);                    // hasta recuperar el 90 %
        };
        const double r0 = releaseT (0, tfu::r6), r10 = releaseT (10, tfu::r6);
        report ("Soltado en 0 = ~50 ms", r0 > 0.035 && r0 < 0.080, juce::String (r0 * 1000, 0) + " ms");
        report ("Soltado en 10 = ~3.5 s", r10 > 2.5 && r10 < 5.0, juce::String (r10, 2) + " s");
        // OPTO: dos etapas (rapida y lenta segun cuanto comprimio) y hasta 20 s con el soltado al maximo
        tfu::Settings so; so.ratio = tfu::r10opto; so.attack = 10; so.release = 0;
        EngRun ro (so); ro.hold (0.5, 4.0); const double go = ro.gr.back(); const size_t k0 = ro.gr.size(); ro.hold (0.0001, 3.0);
        const double at150 = ro.gr[k0 + (size_t) (0.15 * ro.fs)], at1 = ro.gr[k0 + (size_t) (1.0 * ro.fs)];
        report ("OPTO: suelta rapido la mitad (150 ms)", at150 < 0.55 * go, juce::String (100 * at150 / go, 0) + " % de " + juce::String (go, 1) + " dB");
        report ("OPTO: la otra parte suelta lenta (1 s)", at1 > 0.12 * go, juce::String (100 * at1 / go, 0) + " %");
        tfu::Settings sl = so; sl.release = 10;
        EngRun rl (sl); rl.hold (0.5, 6.0); const double gl = rl.gr.back(); const size_t m0 = rl.gr.size(); rl.hold (0.0001, 25.0);
        const double t95 = timeTo (rl.gr, m0, 0.05 * gl, false, rl.fs);
        report ("OPTO con soltado 10: recuperacion total ~20 s", t95 > 12.0 && t95 < 30.0, juce::String (t95, 1) + " s");
        // TOTAL: suelta rapido al principio y despues mas lento
        tfu::Settings st; st.ratio = tfu::rTotal; st.attack = 2; st.release = 5;
        EngRun rt (st); rt.hold (0.8, 0.5); const size_t n0 = rt.gr.size(); rt.hold (0.0001, 1.0);
        const double t0 = rt.gr[n0], t1 = rt.gr[n0 + (size_t) (0.05 * rt.fs)], t2 = rt.gr[n0 + (size_t) (0.10 * rt.fs)];
        report ("TOTAL: soltado logaritmico (rapido y despues lento)", (t0 - t1) > 1.3 * (t1 - t2), juce::String (t0 - t1, 2) + " dB y luego " + juce::String (t1 - t2, 2) + " dB");
    }
    // ---------------------------------------------------------------- 4. filtros
    {
        auto resp = [] (double hz) { double o; steady (plus (cfg (0), with ("audio_hp", 1)), hz, -30, 1.5, &o); return o + 30; };
        const double h30 = resp (30), h62 = resp (62), h200 = resp (200);
        report ("Audio HP: -3 dB cerca de 60-65 Hz", h62 > -4.0 && h62 < -2.0, juce::String (h62, 2) + " dB a 62 Hz");
        report ("Audio HP: -12 dB a 30 Hz (18 dB/oct)", h30 > -15.0 && h30 < -9.0, juce::String (h30, 2) + " dB");
        report ("Audio HP: no toca los 200 Hz", h200 > -0.6, juce::String (h200, 2) + " dB");
        const double gNo = steady (cfg (4), 50, -8), gHp = steady (plus (cfg (4), with ("det_hp", 1)), 50, -8);
        report ("Detector HP 100: los graves comprimen menos", gHp < gNo - 2.0, juce::String (gNo, 1) + " -> " + juce::String (gHp, 1) + " dB");
        const double bNo = steady (cfg (4), 6000, -16), bOn = steady (plus (cfg (4), with ("det_band", 1)), 6000, -16);
        report ("Detector BANDA 6K: los 6 kHz comprimen mas", bOn > bNo + 2.5, juce::String (bNo, 1) + " -> " + juce::String (bOn, 1) + " dB");
    }
    // ---------------------------------------------------------------- 5. distorsion
    {
        std::vector<float> y;
        steady (cfg (0), 1000, -12, 0.8, nullptr, &y);
        const double tClean = thdPct (y, 1000, 0.3, 0.78);
        report ("LIMPIO 1:1: casi sin distorsion", tClean < 0.03, juce::String (tClean, 4) + " %");
        const double inC = inFor (cfg (4), 10.0);
        steady (cfg (4), 1000, inC, 1.2, nullptr, &y);
        const double tCC = thdPct (y, 1000, 0.7, 1.18);
        report ("LIMPIO 6:1 con 10 dB de reduccion (espec. 0.025-0.3 %)", tCC > 0.005 && tCC < 0.4, juce::String (tCC, 3) + " %");
        // VALVULA (2do armonico)
        const double in6 = inFor (cfg (4, 5, 5, 5, 1), 6.0);
        steady (cfg (4, 5, 5, 5, 1), 1000, in6, 1.2, nullptr, &y);
        const double t2 = thdPct (y, 1000, 0.7, 1.18), h2 = level (y, 2000, 0.7, 1.18), h3 = level (y, 3000, 0.7, 1.18), f = level (y, 1000, 0.7, 1.18);
        report ("VALVULA: manda el 2do armonico", h2 > h3 + 6.0, "H2 " + juce::String (h2 - f, 1) + " dBc, H3 " + juce::String (h3 - f, 1) + " dBc");
        report ("VALVULA con 6 dB de reduccion (espec. 0.05-3 %)", t2 > 0.1 && t2 < 3.0, juce::String (t2, 2) + " %");
        double hiMax = -200; for (int k = 4; k <= 7; ++k) hiMax = std::max (hiMax, level (y, 1000.0 * k, 0.7, 1.18) - f);
        report ("VALVULA: armonicos altos debajo de -60 dB", hiMax < -60.0, juce::String (hiMax, 1) + " dBc");
        const double inLow = inFor (cfg (4, 5, 5, 5, 1), 1.5), inHigh = inFor (cfg (4, 5, 5, 5, 1), 14.0);
        steady (cfg (4, 5, 5, 5, 1), 1000, inLow, 1.2, nullptr, &y); const double tLo = thdPct (y, 1000, 0.7, 1.18);
        steady (cfg (4, 5, 5, 5, 1), 1000, inHigh, 1.2, nullptr, &y); const double tHi = thdPct (y, 1000, 0.7, 1.18);
        report ("VALVULA: distorsiona mas mientras mas comprime", tHi > 1.5 * tLo, juce::String (tLo, 2) + " -> " + juce::String (tHi, 2) + " %");
        // CINTA (3er armonico): crece con el nivel que sale del VCA
        steady (cfg (0, 5, 5, 5, 2), 1000, -20, 0.8, nullptr, &y); const double c1 = thdPct (y, 1000, 0.3, 0.78);
        steady (cfg (0, 5, 5, 5, 2), 1000, 0, 0.8, nullptr, &y);  const double c2 = thdPct (y, 1000, 0.3, 0.78);
        const double c3h3 = level (y, 3000, 0.3, 0.78), c3h2 = level (y, 2000, 0.3, 0.78);
        steady (cfg (0, 6.5, 5, 5, 2), 1000, 0, 0.8, nullptr, &y); const double c3 = thdPct (y, 1000, 0.3, 0.78);
        report ("CINTA: poca distorsion con poco nivel (espec. desde 0.1 %)", c1 > 0.05 && c1 < 0.6, juce::String (c1, 2) + " %");
        report ("CINTA: manda el 3er armonico", c3h3 > c3h2 + 6.0, "H3 " + juce::String (c3h3 - c3h2, 1) + " dB sobre H2");
        report ("CINTA: crece con el nivel (espec. hasta 20 %)", c2 > 3.0 && c2 < 12.0 && c3 > c2 && c3 < 25.0, juce::String (c2, 1) + " % a 0 dBFS -> " + juce::String (c3, 1) + " % empujada");
        // medidor de distorsion (luces 1 % y 3 %)
        TopFuriaProcessor p; cfg (0, 9, 5, 5, 2) (p); Run r (p); r.go (0.6, sine (1000, dbAmp (-6)));
        report ("Luz de distorsion: marca lo que agrega CINTA", p.distPct.load() > 3.0, juce::String (p.distPct.load(), 1) + " %");
    }
    // ---------------------------------------------------------------- 6. BRUTO, LINK, MEZCLA, ENCENDIDO
    {
        std::vector<float> yN, yB;
        const double gN = steady (cfg (3, 6), 1000, -12, 1.2, nullptr, &yN), gB = steady (plus (cfg (3, 6), with ("bruto", 1)), 1000, -12, 1.2, nullptr, &yB);
        report ("BRUTO: comprime mucho mas", gB > gN + 3.0, juce::String (gN, 1) + " -> " + juce::String (gB, 1) + " dB");
        report ("BRUTO: y ensucia mas", thdPct (yB, 1000, 0.7, 1.18) > 2.0 * thdPct (yN, 1000, 0.7, 1.18),
                juce::String (thdPct (yN, 1000, 0.7, 1.18), 2) + " -> " + juce::String (thdPct (yB, 1000, 0.7, 1.18), 2) + " %");
        report ("BRUTO tambien funciona en 1:1", steady (plus (cfg (0, 6), with ("bruto", 1)), 1000, -10) > 3.0, "");
        auto rOut = [] (bool link)
        {
            TopFuriaProcessor p; cfg (4) (p); setP (p, "link", link ? 1.0f : 0.0f); Run r (p);
            r.go (1.2, [] (int i, int c) { return (c == 0 ? dbAmp (-4) : dbAmp (-30)) * (float) std::sin (TWO_PI * 1000.0 * i / SR); });
            return level (r.R, 1000, 0.8, 1.18);
        };
        const double rNo = rOut (false), rLink = rOut (true);
        report ("LINK: el lado bajo comprime igual que el alto", rLink < rNo - 3.0, juce::String (rNo, 1) + " -> " + juce::String (rLink, 1) + " dBFS");
        for (const char* what : { "mix", "power" })
        {
            TopFuriaProcessor p; cfg (7, 8, 0, 0, 2) (p); setP (p, what, 0.0f); Run r (p);
            r.go (0.5, [] (int i, int) { return 0.5f * (float) std::sin (TWO_PI * 330.0 * i / SR); });
            const int lat = p.getLatencySamples(); double mx = 0;
            for (size_t i = 12000; i < r.L.size(); ++i) mx = std::max (mx, (double) std::abs (r.L[i] - 0.5f * (float) std::sin (TWO_PI * 330.0 * ((double) i - lat) / SR)));
            report (std::strcmp (what, "mix") == 0 ? "MEZCLA 0 = senal seca exacta" : "APAGADO = senal seca exacta", mx < 1.0e-5, juce::String (mx, 7));
        }
    }
    // ---------------------------------------------------------------- 7. robustez, presets y estado
    {
        { TopFuriaProcessor p; juce::AudioBuffer<float> b (2, 512); b.clear(); juce::MidiBuffer m; p.processBlock (b, m); report ("Procesar antes de preparar no se cae", true, ""); }
        bool finite = true; juce::Random rnd (7);
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (int chans : { 1, 2 })
            {
                TopFuriaProcessor p; p.setPlayConfigDetails (chans, chans, sr, 512); p.prepareToPlay (sr, 512);
                for (int blk = 0; blk < 300; ++blk)
                {
                    if (blk % 7 == 0) for (auto* prm : p.getParameters()) prm->setValueNotifyingHost (rnd.nextFloat());
                    if (blk % 11 == 0) for (auto* id : { "input", "attack", "release", "output", "mix" }) p.apvts.getParameter (id)->setValueNotifyingHost (rnd.nextBool() ? 0.0f : 1.0f);
                    const int n = blk % 50 == 0 ? 4096 : 1 + rnd.nextInt (700);
                    juce::AudioBuffer<float> b (chans, n);
                    for (int c = 0; c < chans; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, (rnd.nextFloat() - 0.5f) * (blk % 13 == 0 ? 8.0f : 1.0f));
                    juce::MidiBuffer m; p.processBlock (b, m);
                    for (int c = 0; c < chans; ++c) for (int i = 0; i < n; ++i) if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 4.0f) finite = false;
                }
            }
        report ("Ruido, parametros al azar, todas las frecuencias y bloques", finite, "");
        bool presOk = true; juce::String bad;
        TopFuriaProcessor pp;
        for (int i = 0; i < pp.getNumPrograms(); ++i)
        {
            TopFuriaProcessor p; p.setCurrentProgram (i); Run r (p);
            r.go (1.0, [] (int k, int) { return 0.3f * (float) std::sin (TWO_PI * 200.0 * k / SR) * (float) (0.5 + 0.5 * std::sin (TWO_PI * 2.0 * k / SR)); });
            float pk = 0; for (float v : r.L) pk = std::max (pk, std::abs (v));
            if (! std::isfinite (pk) || pk > 1.6f || pk < 0.03f) { presOk = false; bad << p.getProgramName (i) << " (" << juce::String (pk, 2) << ") "; }
        }
        report (("Los " + juce::String (pp.getNumPrograms()) + " presets suenan con nivel sano").toRawUTF8(), presOk, bad);
        TopFuriaProcessor a; setP (a, "ratio", 5); setP (a, "input", 7.3f); setP (a, "color", 2); setP (a, "bruto", 1); setP (a, "mix", 37);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        TopFuriaProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = true; for (int i = 0; i < a.getParameters().size(); ++i) if (std::abs (a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()) > 1e-4f) same = false;
        report ("Guardar y abrir el proyecto deja todo igual", same, "");
        { TopFuriaProcessor p; Run r (p); std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); if (auto* te = dynamic_cast<TopFuriaEditor*> (ed.get())) te->tickNow(); report ("La ventana se abre", ed != nullptr, "");
          // se agranda y se achica a cualquier tamano sin deformarse, y recuerda el tamano
          ed->setSize (2800, 720); const float big = ed->getChildComponent (0)->getTransform().mat00;
          ed->setSize (560, 144);  const float small = ed->getChildComponent (0)->getTransform().mat00;
          ed->setSize (2100, 540);
          std::unique_ptr<juce::AudioProcessorEditor> ed2 (p.createEditor());
          report ("Ventana de cualquier tamano (se escala y lo recuerda)", ed->isResizable() && std::abs (big - 2.0f) < 0.01f && std::abs (small - 0.4f) < 0.01f && ed2->getWidth() == 2100,
                  juce::String::formatted ("x%.2f, x%.2f, reabre a %d px", big, small, ed2->getWidth())); }
    }
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODO OK" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
