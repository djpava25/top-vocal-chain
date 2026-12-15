#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

// TOP ORBIT: motor de imagen estereo multibanda (AnalogHM / Dj Pava Hm Music)
//
// Todo trabaja en Medio/Lados (M = (L+R)/2, S = (L-R)/2):
//   1. Expansor de mono (Cometa / Nebulosa): crea Lados a partir del Medio. Como solo toca S, la suma en mono
//      (L+R = 2M) no cambia nunca: es 100 % compatible con mono.
//   2. Divisor de hasta 4 bandas (Linkwitz-Riley de 4.o orden). Cada banda pasa por los paso-todo de los cortes
//      que no le tocan, asi la suma de las bandas es plana y M y S quedan con la misma fase.
//   3. Ancho por banda: S de la banda x (1 + ancho/100). -100 = mono, 0 = igual, +100 = el doble de Lados.
//   4. Gravedad: todo lo que esta por debajo de su frecuencia queda en mono (graves firmes).
//   5. Escudo de fase: mide cada banda y limita su ancho para que la correlacion no baje de 0 (sin cancelaciones
//      al sumar en mono). "Proteger" solo frena lo que el usuario abre; "Corregir" tambien cierra lo que ya
//      llega fuera de fase.
//   6. Giro y Paneo por banda: el giro rota la imagen (en el radar se ve girar) sin perder energia; el paneo es un
//      balance clasico (el lado contrario baja).
//   7. Recuperar lados: lo que se quita de los Lados al estrechar vuelve al Medio con la fase girada, para que
//      no se pierda al sumar en mono.
namespace orb
{
static constexpr int maxBands = 4;
static constexpr int scopeSize = 8192;   // muestras guardadas para el vectorscopio y el espectro de ancho

struct Settings
{
    int bands = 1;
    std::array<float, maxBands - 1> xover { 200.0f, 2000.0f, 8000.0f };
    std::array<float, maxBands> width { 0, 0, 0, 0 };      // -100 .. +100
    std::array<bool, maxBands> on { true, true, true, true };
    std::array<bool, maxBands> solo { false, false, false, false };
    std::array<float, maxBands> pan { 0, 0, 0, 0 };        // -100 (izquierda) .. +100 (derecha)
    std::array<float, maxBands> rot { 0, 0, 0, 0 };        // grados, -45 .. +45 (positivo = hacia la derecha)
    int shield = 1;           // 0 = apagado, 1 = proteger, 2 = corregir
    float recover = 0.0f;     // 0 .. 100
    bool stereoize = false;
    int stzMode = 0;          // 0 = Cometa (retardo), 1 = Nebulosa (fase)
    float stzAmount = 0.0f;   // 0 .. 100
    bool gravity = false;
    float gravityHz = 120.0f;
    float outDb = 0.0f;
};

// Decorrelador de la Nebulosa: cadena de paso-todo de 2.o orden con frecuencias repartidas. Cambia la fase
// de forma distinta en cada frecuencia sin tocar el volumen ni retrasar los golpes.
class Nebula
{
public:
    void prepare (double sr, bool alt = false)
    {
        static const double fa[] { 190.0, 410.0, 830.0, 1630.0, 3100.0, 5900.0 };
        static const double qa[] { 0.55, 0.62, 0.58, 0.66, 0.6, 0.7 };
        // segunda cadena (Recuperar lados): otras frecuencias y Q bajo, para no dejar huecos marcados
        static const double fb[] { 260.0, 700.0, 1900.0, 4800.0, 9000.0, 14000.0 };
        static const double qb[] { 0.35, 0.4, 0.38, 0.42, 0.4, 0.45 };
        const double* f = alt ? fb : fa; const double* q = alt ? qb : qa;
        for (int i = 0; i < n; ++i)
        {
            const double w = juce::MathConstants<double>::twoPi * std::min (f[i], sr * 0.45) / sr;
            const double alpha = std::sin (w) / (2.0 * q[i]), a0 = 1.0 + alpha;
            st[i].b0 = (1.0 - alpha) / a0; st[i].b1 = -2.0 * std::cos (w) / a0; st[i].b2 = 1.0;   // b2 = a0/a0
            st[i].a1 = st[i].b1; st[i].a2 = st[i].b0;
            st[i].z1 = st[i].z2 = 0.0;
        }
    }
    void reset() { for (auto& s : st) s.z1 = s.z2 = 0.0; }
    double process (double x)
    {
        for (int i = 0; i < n; ++i)
        {
            auto& s = st[i];
            const double y = s.b0 * x + s.z1;
            s.z1 = s.b1 * x - s.a1 * y + s.z2;
            s.z2 = s.b2 * x - s.a2 * y;
            x = y;
        }
        return x;
    }
private:
    static constexpr int n = 6;
    struct Stage { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; };
    Stage st[n];
};

// Filtro de un polo para pulir la senal que crea el expansor (sin graves que ensucien ni agudos asperos)
struct OnePole
{
    double a = 0.0, z = 0.0;
    void setLow (double fc, double sr) { a = std::exp (-juce::MathConstants<double>::twoPi * fc / sr); }
    void reset() { z = 0.0; }
    double lp (double x) { z = x + a * (z - x); return z; }
    double hp (double x) { return x - lp (x); }
};

// Divisor de bandas para dos senales (canal 0 = M, canal 1 = S)
class Splitter
{
public:
    void prepare (double sr, int maxBlock)
    {
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) std::max (1, maxBlock), 2 };
        for (int k = 0; k < maxBands - 1; ++k)
        {
            lp[k].setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
            hp[k].setType (juce::dsp::LinkwitzRileyFilterType::highpass);
            lp[k].prepare (spec); hp[k].prepare (spec);
            for (int b = 0; b < maxBands; ++b) { ap[b][k].setType (juce::dsp::LinkwitzRileyFilterType::allpass); ap[b][k].prepare (spec); }
        }
        nyq = sr * 0.45;
    }
    void reset()
    {
        for (int k = 0; k < maxBands - 1; ++k) { lp[k].reset(); hp[k].reset(); for (int b = 0; b < maxBands; ++b) ap[b][k].reset(); }
    }
    void setCutoffs (const std::array<float, maxBands - 1>& f)
    {
        for (int k = 0; k < maxBands - 1; ++k)
        {
            const float fc = (float) juce::jlimit (20.0, nyq, (double) f[(size_t) k]);
            lp[k].setCutoffFrequency (fc); hp[k].setCutoffFrequency (fc);
            for (int b = 0; b < maxBands; ++b) ap[b][k].setCutoffFrequency (fc);
        }
    }
    // Divide (m, s) en `bands` bandas: out[b][0] = M de la banda, out[b][1] = S de la banda
    void split (float m, float s, int bands, float out[maxBands][2])
    {
        float rm = m, rs = s;
        for (int k = 0; k < bands - 1; ++k)
        {
            out[k][0] = lp[k].processSample (0, rm); out[k][1] = lp[k].processSample (1, rs);
            rm = hp[k].processSample (0, rm);        rs = hp[k].processSample (1, rs);
        }
        out[bands - 1][0] = rm; out[bands - 1][1] = rs;
        // compensacion de fase: la banda k pasa por los paso-todo de los cortes j > k
        for (int b = 0; b < bands - 1; ++b)
            for (int j = b + 1; j < bands - 1; ++j)
            {
                out[b][0] = ap[b][j].processSample (0, out[b][0]);
                out[b][1] = ap[b][j].processSample (1, out[b][1]);
            }
    }
private:
    juce::dsp::LinkwitzRileyFilter<float> lp[maxBands - 1], hp[maxBands - 1], ap[maxBands][maxBands - 1];
    double nyq = 20000.0;
};

// Gravedad: Linkwitz-Riley sobre S. Lo de abajo del corte se descarta de S (queda solo en M = mono).
class Gravity
{
public:
    void prepare (double sr, int maxBlock)
    {
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) std::max (1, maxBlock), 2 };
        hp.setType (juce::dsp::LinkwitzRileyFilterType::highpass); hp.prepare (spec);
        ap.setType (juce::dsp::LinkwitzRileyFilterType::allpass); ap.prepare (spec);
    }
    void reset() { hp.reset(); ap.reset(); }
    void setCutoff (float f) { hp.setCutoffFrequency (f); ap.setCutoffFrequency (f); }
    // M pasa por el paso-todo para quedar con la misma fase que S
    void process (float& m, float& s) { m = ap.processSample (0, m); s = hp.processSample (1, s); }
private:
    juce::dsp::LinkwitzRileyFilter<float> hp, ap;
};

// Escudo de fase de una banda. Con M y S de la banda antes del ancho calcula el mayor ancho que deja la
// correlacion por encima de `floorCorr`:   (Em - w^2 Es) / (Em + w^2 Es) >= c   =>   w^2 <= Em (1 - c) / (Es (1 + c)).
// (Si M y S estan correlados la correlacion real es incluso mayor, asi que el calculo queda del lado seguro.)
// Devuelve el factor (0..1) por el que se multiplica el ancho; baja rapido (30 ms) y vuelve despacio (400 ms).
struct Shield
{
    double em = 0.0, es = 0.0, aE = 0.0, aAtk = 0.0, aRel = 0.0;
    float g = 1.0f;
    static constexpr double floorCorr = 0.05;
    void prepare (double sr)
    {
        aE = 1.0 - std::exp (-1.0 / (0.12 * sr));
        aAtk = 1.0 - std::exp (-1.0 / (0.03 * sr));
        aRel = 1.0 - std::exp (-1.0 / (0.4 * sr));
        reset();
    }
    void reset() { em = es = 0.0; g = 1.0f; }
    float process (float m, float s, float wUser, int mode)
    {
        em += aE * ((double) m * m - em); es += aE * ((double) s * s - es);
        double target = 1.0;
        if (mode > 0 && wUser > 1.0e-6f && es > 1.0e-12)
        {
            const double wMax = std::sqrt (em * (1.0 - floorCorr) / (es * (1.0 + floorCorr)));
            const double lim = mode == 1 ? std::max (1.0, wMax) : wMax;   // Proteger: nunca mas estrecho que como entra
            target = std::min (1.0, lim / (double) wUser);
        }
        g += (float) ((target < g ? aAtk : aRel) * (target - g));
        return g;
    }
};

// Velocidad a la que se aplican los cambios del usuario (sin clicks)
struct Ramp
{
    float cur = 0.0f, target = 0.0f, step = 0.0f; int left = 0, len = 1;
    void reset (double sr, double sec, float v) { len = std::max (1, (int) (sr * sec)); cur = target = v; left = 0; }
    void set (float v) { if (v == target) return; target = v; left = len; step = (target - cur) / (float) len; }
    float next() { if (left > 0) { cur += step; if (--left == 0) cur = target; } return cur; }
};

} // namespace orb
