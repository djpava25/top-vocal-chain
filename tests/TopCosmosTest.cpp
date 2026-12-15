// Pruebas de Top Cosmos (limpieza de ruido + nivelador de voz de AnalogHM)
#include "TopCosmosProcessor.h"
#include "TopCosmosEditor.h"
#include <cstdio>
#include <functional>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-66s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static double SR = 48000.0;
static const double TWO_PI = 6.283185307179586;
static const int BS = 256;
static void setP (TopCosmosProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static float dbAmp (double d) { return (float) std::pow (10.0, d / 20.0); }

struct Run
{
    TopCosmosProcessor& p; std::vector<float> L, R, in; std::vector<float> ride;
    explicit Run (TopCosmosProcessor& pp, int chans = 2) : p (pp) { p.setPlayConfigDetails (chans, chans, SR, BS); p.prepareToPlay (SR, BS); }
    void go (const std::vector<float>& x)
    {
        const int chs = p.getTotalNumInputChannels();
        juce::AudioBuffer<float> b (chs, BS);
        for (size_t i0 = 0; i0 + BS <= x.size(); i0 += BS)
        {
            for (int i = 0; i < BS; ++i) for (int c = 0; c < chs; ++c) b.setSample (c, i, x[i0 + (size_t) i]);
            juce::MidiBuffer m; p.processBlock (b, m);
            for (int i = 0; i < BS; ++i) { L.push_back (b.getSample (0, i)); R.push_back (b.getSample (chs > 1 ? 1 : 0, i)); in.push_back (x[i0 + (size_t) i]); }
            ride.push_back (p.rideDb.load());
        }
    }
    int lat() const { return p.getLatencySamples(); }
    // RMS de la salida alineada con la entrada (quita la latencia)
    double outDb (double t0, double t1) const
    {
        double s = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR);
        for (int i = a; i < b; ++i) { const float v = L[(size_t) (i + lat())]; s += (double) v * v; }
        return 10 * std::log10 (s / (b - a) + 1e-30);
    }
};
static double rmsDb (const std::vector<float>& x, double t0, double t1)
{
    double s = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i) s += (double) x[(size_t) i] * x[(size_t) i];
    return 10 * std::log10 (s / (b - a) + 1e-30);
}

// "voz" de prueba: tono con armonicos (como una vocal) que vibra un poco, con forma de silabas
struct Voice
{
    double ph = 0, ph2 = 0;
    float next (int i, double f0 = 196.0)
    {
        const double t = i / SR;
        const double f = f0 * (1.0 + 0.01 * std::sin (TWO_PI * 5.5 * t));
        ph += TWO_PI * f / SR; ph2 += TWO_PI * 4.0 / SR;
        double s = 0;
        for (int k = 1; k <= 12; ++k) s += std::sin (k * ph) / (k * 0.9) * (k >= 3 && k <= 5 ? 1.6 : 1.0);
        const double syl = 0.75 + 0.25 * std::sin (ph2);          // silabas suaves (4 por segundo)
        return (float) (s * syl * 0.25);
    }
};
// escala un tramo a un nivel RMS dado
static void scaleTo (std::vector<float>& v, size_t a, size_t b, double db)
{
    double s = 0; for (size_t i = a; i < b; ++i) s += (double) v[i] * v[i];
    const double k = std::pow (10.0, db / 20.0) / std::sqrt (s / (double) (b - a) + 1e-30);
    for (size_t i = a; i < b; ++i) v[i] = (float) (v[i] * k);
}
// ruido de piso de prueba: rosa (como el de un cuarto con computadora y aire), nivel RMS en dBFS
static std::vector<float> pinkNoise (size_t n, double db, int seed = 1234)
{
    juce::Random r (seed); double b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;
    std::vector<float> v (n);
    for (auto& s : v)
    {
        const double w = r.nextFloat() * 2.0 - 1.0;
        b0 = 0.99886 * b0 + w * 0.0555179; b1 = 0.99332 * b1 + w * 0.0750759; b2 = 0.96900 * b2 + w * 0.1538520;
        b3 = 0.86650 * b3 + w * 0.3104856; b4 = 0.55000 * b4 + w * 0.5329522; b5 = -0.7616 * b5 - w * 0.0168980;
        s = (float) (b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362); b6 = w * 0.115926;
    }
    scaleTo (v, 0, n, db);
    return v;
}
// nivel de una banda (paso alto + paso bajo) en un tramo, con `off` muestras de corrimiento
static double bandDb (const std::vector<float>& v, size_t off, double t0, double t1, double f0, double f1)
{
    juce::IIRFilter a, b; a.setCoefficients (juce::IIRCoefficients::makeHighPass (SR, f0)); b.setCoefficients (juce::IIRCoefficients::makeLowPass (SR, f1));
    double s = 0; int c = 0; const size_t i0 = (size_t) (t0 * SR), i1 = (size_t) (t1 * SR);
    for (size_t i = i0 - 4800; i < i1; ++i) { const float y = b.processSingleSampleRaw (a.processSingleSampleRaw (v[i + off])); if (i >= i0) { s += (double) y * y; ++c; } }
    return 10 * std::log10 (s / c + 1e-30);
}

// frases: lista de (segundos, nivel dB o NaN = pausa); ruido de fondo constante
static std::vector<float> phrases (const std::vector<std::pair<double, double>>& parts, double noiseDb)
{
    std::vector<float> v; Voice vo;
    for (auto& [secs, db] : parts)
    {
        const size_t a = v.size(), n = (size_t) (secs * SR);
        for (size_t i = 0; i < n; ++i) v.push_back (std::isnan (db) ? 0.0f : vo.next ((int) (a + i)));
        if (! std::isnan (db)) scaleTo (v, a, a + n, db);
    }
    if (noiseDb > -200) { auto nz = pinkNoise (v.size(), noiseDb); for (size_t i = 0; i < v.size(); ++i) v[i] += nz[i]; }
    return v;
}
static const double PAUSE = std::nan ("");
using Setup = std::function<void (TopCosmosProcessor&)>;

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopCosmosProcessor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 1);
        auto x = phrases ({ { 1.4, -30 }, { 0.4, PAUSE }, { 1.4, -12 }, { 0.4, PAUSE }, { 1.6, -26 }, { 0.5, PAUSE }, { 1.5, -14 }, { 0.6, PAUSE }, { 1.2, -28 }, { 0.3, PAUSE } }, -58);
        Run r (p); r.go (x);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (TopCosmosEditor::W, TopCosmosEditor::H);
        ed->setVisible (true);
        if (auto* te = dynamic_cast<TopCosmosEditor*> (ed.get())) for (int i = 0; i < 40; ++i) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }

    // 1. con todo apagado la salida es la entrada exacta, corrida la latencia avisada
    {
        TopCosmosProcessor p; setP (p, "clean_on", 0); setP (p, "level_on", 0);
        auto x = phrases ({ { 1.5, -20 } }, -50);
        Run r (p); r.go (x);
        double err = 0; const int lat = r.lat();
        for (size_t i = (size_t) (0.5 * SR); i + (size_t) lat < r.L.size(); ++i) err = std::max (err, (double) std::abs (r.L[i + (size_t) lat] - x[i]));
        report ("1. limpieza y nivelador apagados: salida = entrada (con latencia)", err < 1e-4, "lat " + juce::String (lat) + " muestras, error " + juce::String (err, 7));
        report ("   latencia = bloque de limpieza (1024) + 10 ms del nivelador", lat == 1024 + 480, juce::String (lat));
    }
    // 2. POWER apagado: igual a la entrada corrida
    {
        TopCosmosProcessor p; setP (p, "power", 0);
        auto x = phrases ({ { 1.0, -20 } }, -50);
        Run r (p); r.go (x);
        double err = 0; const int lat = r.lat();
        for (size_t i = (size_t) (0.3 * SR); i + (size_t) lat < r.L.size(); ++i) err = std::max (err, (double) std::abs (r.L[i + (size_t) lat] - x[i]));
        report ("2. POWER apagado: pasa la entrada sin cambios", err < 1e-6, juce::String (err, 7));
    }
    // 3. limpieza: el ruido de las pausas baja mucho (en graves-medios y en agudos) y la voz casi no cambia
    {
        auto parts = std::vector<std::pair<double, double>> { { 2.0, -20 }, { 1.0, PAUSE }, { 2.0, -20 }, { 1.0, PAUSE }, { 2.0, -20 }, { 1.0, PAUSE } };
        auto x = phrases (parts, -60);
        TopCosmosProcessor p; setP (p, "level_on", 0); setP (p, "reduce", 70);
        Run r (p); r.go (x); const size_t L = (size_t) r.lat();
        const double mid = bandDb (x, 0, 8.2, 8.9, 150, 1000) - bandDb (r.L, L, 8.2, 8.9, 150, 1000);
        const double top = bandDb (x, 0, 8.2, 8.9, 5000, 12000) - bandDb (r.L, L, 8.2, 8.9, 5000, 12000);
        const double low = bandDb (x, 0, 8.2, 8.9, 50, 150) - bandDb (r.L, L, 8.2, 8.9, 50, 150);
        report ("3. limpieza 70 %, ruido rosa -60: pausa 150 Hz-1 kHz baja 12 dB o mas", mid >= 12.0, juce::String (mid, 1) + " dB menos");
        report ("   agudos 5-12 kHz (soplido) bajan 5 dB o mas", top >= 5.0, juce::String (top, 1) + " dB menos");
        report ("   graves 50-150 Hz (retumbe) bajan 6 dB o mas", low >= 6.0, juce::String (low, 1) + " dB menos");
        const double inV = rmsDb (x, 6.3, 7.7), outV = r.outDb (6.3, 7.7);
        report ("   la voz queda igual (menos de 1 dB de cambio)", std::abs (inV - outV) < 1.0, juce::String (outV - inV, 2) + " dB");
        report ("   medidor RUIDO QUITADO marca algo", p.removedDb.load() > 2.0f, juce::String (p.removedDb.load(), 1) + " dB");
    }
    // 4. modo SALA tambien limpia y mas REDUCCION limpia mas
    {
        auto parts = std::vector<std::pair<double, double>> { { 2.0, -20 }, { 1.0, PAUSE }, { 2.0, -20 }, { 1.0, PAUSE } };
        auto x = phrases (parts, -60);
        auto gapCut = [&] (int mode, float red)
        {
            TopCosmosProcessor p; setP (p, "level_on", 0); setP (p, "cmode", (float) mode); setP (p, "reduce", red);
            Run r (p); r.go (x); return bandDb (x, 0, 5.2, 5.9, 150, 1000) - bandDb (r.L, (size_t) r.lat(), 5.2, 5.9, 150, 1000);
        };
        const double s = gapCut (1, 70), lo = gapCut (0, 25), hi = gapCut (0, 90);
        report ("4. modo SALA limpia las pausas (12 dB o mas)", s >= 12.0, juce::String (s, 1) + " dB");
        report ("   REDUCCION 90 % limpia mas que 25 %", hi > lo + 6.0, juce::String (lo, 1) + " -> " + juce::String (hi, 1) + " dB");
    }
    // 4b. una nota larga (8 s) no se come: el piso de ruido no sube hasta la voz
    {
        auto x = phrases ({ { 1.0, PAUSE }, { 8.0, -24 } }, -60);
        TopCosmosProcessor p; setP (p, "level_on", 0); setP (p, "reduce", 70);
        Run r (p); r.go (x);
        const double d = r.outDb (7.0, 8.8) - rmsDb (x, 7.0, 8.8);
        report ("4b. nota larga de 8 s: al final sigue igual (menos de 1 dB)", std::abs (d) < 1.0, juce::String (d, 2) + " dB");
    }
    // 5. nivelador: frases a -32 y -12 dB salen parejas cerca del objetivo
    {
        auto parts = std::vector<std::pair<double, double>> { { 2.0, -32 }, { 0.4, PAUSE }, { 2.0, -12 }, { 0.4, PAUSE }, { 2.0, -32 }, { 0.4, PAUSE }, { 2.0, -12 }, { 0.4, PAUSE } };
        auto x = phrases (parts, -75);
        TopCosmosProcessor p; setP (p, "clean_on", 0); setP (p, "range", 12); setP (p, "target", -20);
        Run r (p); r.go (x);
        const double a = r.outDb (5.6, 6.7), b = r.outDb (8.0, 9.1);
        report ("5. nivelador: -32 y -12 dB (20 dB de diferencia) salen parejos", std::abs (a - b) < 4.0, juce::String (a, 1) + " y " + juce::String (b, 1) + " dB (dif " + juce::String (std::abs (a - b), 1) + ")");
        report ("   las dos frases quedan cerca del objetivo (-20 dB, +-3)", std::abs (a + 20) < 3.0 && std::abs (b + 20) < 3.0, juce::String (a, 1) + " / " + juce::String (b, 1));
    }
    // 6. RANGO limita cuanto sube
    {
        auto x = phrases ({ { 3.0, -40 } }, -90);
        TopCosmosProcessor p; setP (p, "clean_on", 0); setP (p, "range", 6); setP (p, "target", -18);
        Run r (p); r.go (x);
        const double g = r.outDb (1.8, 2.8) - rmsDb (x, 1.8, 2.8);
        report ("6. RANGO 6 dB: una voz a -40 sube solo 6 dB", g > 5.0 && g < 6.5, "+" + juce::String (g, 2) + " dB");
    }
    // 7. FUERZA 50 % corrige la mitad
    {
        auto x = phrases ({ { 3.0, -26 } }, -90);
        TopCosmosProcessor p; setP (p, "clean_on", 0); setP (p, "range", 18); setP (p, "target", -18); setP (p, "strength", 50);
        Run r (p); r.go (x);
        const double g = r.outDb (1.8, 2.8) - rmsDb (x, 1.8, 2.8);
        report ("7. FUERZA 50 %: faltan 8 dB y sube ~4 dB", g > 3.0 && g < 5.0, "+" + juce::String (g, 2) + " dB");
    }
    // 8. el nivelador no sube las pausas (ni el ruido ni el aire)
    {
        auto parts = std::vector<std::pair<double, double>> { { 2.0, -34 }, { 1.2, PAUSE }, { 2.0, -34 }, { 1.2, PAUSE } };
        auto x = phrases (parts, -62);
        TopCosmosProcessor p; setP (p, "clean_on", 0); setP (p, "range", 12); setP (p, "target", -18);
        Run r (p); r.go (x);
        const double voiceUp = r.outDb (4.6, 5.1) - rmsDb (x, 4.6, 5.1), gap = r.outDb (5.6, 6.3) - rmsDb (x, 5.6, 6.3);
        report ("8. la voz baja sube (~12 dB) pero la pausa no sube", voiceUp > 10.0 && gap < 1.0, "voz +" + juce::String (voiceUp, 1) + ", pausa " + juce::String (gap, 1) + " dB");
    }
    // 9. lo que esta muy fuerte baja
    {
        auto x = phrases ({ { 3.0, -6 } }, -90);
        TopCosmosProcessor p; setP (p, "clean_on", 0); setP (p, "range", 9); setP (p, "target", -18);
        Run r (p); r.go (x);
        const double g = r.outDb (1.8, 2.8) - rmsDb (x, 1.8, 2.8);
        report ("9. voz a -6 dB baja hasta 9 dB (RANGO)", g < -8.0 && g > -9.5, juce::String (g, 2) + " dB");
    }
    // 10. todo junto: limpia y nivela; el ruido de la pausa queda abajo aunque la voz suba
    {
        auto parts = std::vector<std::pair<double, double>> { { 2.0, -30 }, { 1.0, PAUSE }, { 2.0, -14 }, { 1.0, PAUSE }, { 2.0, -30 }, { 1.0, PAUSE } };
        auto x = phrases (parts, -58);
        TopCosmosProcessor p; setP (p, "reduce", 70); setP (p, "range", 12); setP (p, "target", -20);
        Run r (p); r.go (x);
        const double a = r.outDb (6.8, 7.8), b = r.outDb (3.8, 4.8), gap = bandDb (r.L, (size_t) r.lat(), 8.2, 8.9, 150, 1000) - bandDb (x, 0, 8.2, 8.9, 150, 1000);
        report ("10. limpieza + nivelador: frases parejas (menos de 4 dB)", std::abs (a - b) < 4.0, juce::String (a, 1) + " y " + juce::String (b, 1) + " dB");
        report ("    y el ruido de la pausa queda 12 dB o mas por debajo (150 Hz-1 kHz)", gap <= -12.0, juce::String (gap, 1) + " dB");
    }
    // 10b. una frase fuerte despues de una suave no sale disparada al empezar
    {
        auto x = phrases ({ { 2.0, -32 }, { 0.5, PAUSE }, { 2.0, -12 } }, -75);
        TopCosmosProcessor p; setP (p, "clean_on", 0); setP (p, "range", 12); setP (p, "target", -20);
        Run r (p); r.go (x);
        double peak = -100, peakIn = -100;   // RMS en ventanas de 20 ms durante los primeros 300 ms de la frase fuerte
        for (double t = 2.5; t < 2.8; t += 0.02) { peak = std::max (peak, r.outDb (t, t + 0.02)); peakIn = std::max (peakIn, rmsDb (x, t, t + 0.02)); }
        report ("10b. frase fuerte tras una suave: el arranque no sube (la ganancia vieja no se aplica)", peak <= peakIn + 0.5, "salida " + juce::String (peak, 1) + " / entrada " + juce::String (peakIn, 1) + " dB");
        const double settled = r.outDb (3.2, 4.2);
        report ("     y despues queda en el objetivo (-20 dB, +-2)", std::abs (settled + 20) < 2.0, juce::String (settled, 1) + " dB");
    }
    // 11. velocidad: RAPIDA reacciona antes que LENTA
    {
        auto x = phrases ({ { 2.0, -18 }, { 2.0, -30 } }, -90);
        auto after = [&] (int sp)
        {
            TopCosmosProcessor p; setP (p, "clean_on", 0); setP (p, "range", 12); setP (p, "target", -18); setP (p, "speed", (float) sp);
            Run r (p); r.go (x); return r.outDb (2.15, 2.35) - rmsDb (x, 2.15, 2.35);
        };
        const double slow = after (0), fast = after (2);
        report ("11. RAPIDA corrige antes que LENTA (200 ms despues del cambio)", fast > slow + 3.0, "lenta +" + juce::String (slow, 1) + ", rapida +" + juce::String (fast, 1) + " dB");
    }
    // 12. otras frecuencias de muestreo, mono, valores raros
    {
        bool ok = true; juce::String info;
        for (double sr : { 44100.0, 96000.0 })
        {
            SR = sr;
            auto x = phrases ({ { 2.0, -30 }, { 0.5, PAUSE }, { 2.0, -12 } }, -60);
            TopCosmosProcessor p; Run r (p); r.go (x);
            bool fin = true; for (float v : r.L) fin = fin && std::isfinite (v);
            const double a = r.outDb (1.3, 1.9), b = r.outDb (3.6, 4.4);
            ok = ok && fin && std::abs (a - b) < 5.0;
            info << juce::String (sr / 1000.0, 1) << " kHz dif " << juce::String (std::abs (a - b), 1) << " dB  ";
        }
        SR = 48000.0;
        report ("12. 44.1 y 96 kHz: funciona y nivela", ok, info);
        auto x = phrases ({ { 2.0, -30 }, { 0.5, PAUSE }, { 2.0, -12 } }, -60);
        x[1000] = std::numeric_limits<float>::quiet_NaN(); x[2000] = std::numeric_limits<float>::infinity();
        TopCosmosProcessor p; Run r (p, 1); r.go (x);
        bool fin = true; for (float v : r.L) fin = fin && std::isfinite (v);
        report ("    mono y con NaN / infinito en la entrada: salida sin errores", fin, "");
    }
    // 13. presets y guardado
    {
        TopCosmosProcessor p; bool ok = p.getNumPrograms() >= 8;
        for (int i = 0; i < p.getNumPrograms(); ++i) { p.setCurrentProgram (i); ok = ok && p.getProgramName (i).isNotEmpty(); }
        p.setCurrentProgram (3);
        juce::MemoryBlock mb; p.getStateInformation (mb);
        TopCosmosProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        ok = ok && q.getCurrentProgram() == 3 && std::abs (q.apvts.getRawParameterValue ("speed")->load() - 2.0f) < 0.01f;
        report ("13. presets cargan y el estado se guarda y se recupera", ok, juce::String (p.getNumPrograms()) + " presets");
    }
    std::printf (fails == 0 ? "\nTODAS LAS PRUEBAS OK\n" : "\n%d PRUEBAS FALLARON\n", fails);
    return fails == 0 ? 0 : 1;
}
