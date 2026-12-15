// Pruebas de audio de Top Mesa (EQ de consola de AnalogHM). Ejemplo de referencia para Nemotron.
// Cada prueba procesa senales conocidas con el procesador real y mide el resultado.
// Imprime una linea por prueba con OK o FALLO y devuelve 1 si alguna falla.
#include "TopMesaProcessor.h"
#include <cmath>
#include <cstdio>
#include <functional>
#include <vector>

static int fallos = 0;
static const double SR = 48000.0;
static const int BS = 256;
static const double DOS_PI = 6.283185307179586;

static void reportar (const char* nombre, bool ok, const juce::String& info)
{
    if (! ok) ++fallos;
    std::printf ("%-48s %-28s %s\n", nombre, info.toRawUTF8(), ok ? "OK" : "FALLO");
}

// Pone un parametro en su valor real (no normalizado)
static void setP (TopMesaProcessor& p, const char* id, float v)
{
    auto* q = p.apvts.getParameter (id);
    q->setValueNotifyingHost (q->convertTo0to1 (v));
}

// Procesa 'segundos' de una senal generada y devuelve el canal izquierdo de salida
static std::vector<float> procesar (TopMesaProcessor& p, double segundos, std::function<float (int)> gen, int canales = 2)
{
    p.setPlayConfigDetails (canales, canales, SR, BS);
    p.prepareToPlay (SR, BS);
    std::vector<float> salida;
    juce::AudioBuffer<float> b (canales, BS);
    juce::MidiBuffer midi;
    const int bloques = (int) std::ceil (segundos * SR / BS);
    for (int k = 0; k < bloques; ++k)
    {
        for (int i = 0; i < BS; ++i)
            for (int c = 0; c < canales; ++c)
                b.setSample (c, i, gen (k * BS + i));
        p.processBlock (b, midi);
        for (int i = 0; i < BS; ++i)
            salida.push_back (b.getSample (0, i));
    }
    return salida;
}

static std::function<float (int)> seno (double hz, float amp)
{
    return [=] (int i) { return amp * (float) std::sin (DOS_PI * hz * i / SR); };
}

// Nivel en dB de una frecuencia (DFT con ventana Hann) entre t0 y t1 segundos. Un seno de amplitud 1 da 0 dB.
static double nivel (const std::vector<float>& x, double hz, double t0, double t1)
{
    double re = 0, im = 0;
    const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (DOS_PI * (i - a) / (b - a));
        re += x[(size_t) i] * w * std::cos (DOS_PI * hz * i / SR);
        im += x[(size_t) i] * w * std::sin (DOS_PI * hz * i / SR);
    }
    return 20.0 * std::log10 (std::sqrt (re * re + im * im) / (b - a) * 4.0 + 1e-15);
}

// Cambio de nivel en dB de un seno al pasar por el plugin con una configuracion
static double cambio (std::function<void (TopMesaProcessor&)> config, double hz, float amp = 0.1f)
{
    TopMesaProcessor p;
    config (p);
    auto y = procesar (p, 1.0, seno (hz, amp));
    return nivel (y, hz, 0.5, 1.0) - 20.0 * std::log10 (amp);
}

// Distorsion armonica total en %, armonicos 2 a 6
static double thd (const std::vector<float>& x, double hz)
{
    const double f = nivel (x, hz, 0.5, 1.0);
    double suma = 0;
    for (int k = 2; k <= 6; ++k)
        suma += std::pow (10.0, (nivel (x, k * hz, 0.5, 1.0) - f) / 10.0);
    return std::sqrt (suma) * 100.0;
}

static juce::String dB (double v) { return juce::String (v, 2) + " dB"; }

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    std::printf ("Pruebas de Top Mesa\n\n");

    // 1. Con todo en su valor por defecto el plugin no cambia el nivel ni ensucia
    {
        TopMesaProcessor p;
        auto y = procesar (p, 1.0, seno (1000.0, 0.1f));
        const double g = nivel (y, 1000.0, 0.5, 1.0) + 20.0;
        reportar ("Defecto: ganancia unitaria a 1 kHz", std::abs (g) < 0.3, dB (g));
        const double d = thd (y, 1000.0);
        // La curva asimetrica da ~0.2 % de 2do armonico a -20 dBFS: es el color de consola buscado
        reportar ("Defecto: color suave a -20 dBFS (< 0.5 %)", d < 0.5, juce::String (d, 3) + " %");
    }

    // 2. Cada banda hace lo que dice su perilla, y no toca lo que esta lejos
    {
        auto loShelf = [] (TopMesaProcessor& p) { setP (p, "loGain", 10.0f); setP (p, "loFreq", 120.0f); };
        const double a = cambio (loShelf, 40.0), b = cambio (loShelf, 5000.0);
        reportar ("Graves shelf +10: sube 40 Hz", a > 8.5 && a < 10.8, dB (a));
        reportar ("Graves shelf +10: no toca 5 kHz", std::abs (b) < 0.5, dB (b));
    }
    {
        auto loBell = [] (TopMesaProcessor& p) { setP (p, "loGain", 10.0f); setP (p, "loFreq", 200.0f); setP (p, "loBell", 1.0f); };
        const double a = cambio (loBell, 200.0), b = cambio (loBell, 40.0);
        reportar ("Graves campana +10: sube 200 Hz", a > 9.0 && a < 10.8, dB (a));
        reportar ("Graves campana: 40 Hz sube mucho menos", b < 4.0, dB (b));
    }
    {
        auto mid = [] (TopMesaProcessor& p) { setP (p, "midGain", -10.0f); setP (p, "midFreq", 1500.0f); };
        const double a = cambio (mid, 1500.0), b = cambio (mid, 100.0);
        reportar ("Medios -10: baja 1.5 kHz", a < -9.0 && a > -10.8, dB (a));
        reportar ("Medios -10: no toca 100 Hz", std::abs (b) < 0.5, dB (b));
    }
    {
        auto hi = [] (TopMesaProcessor& p) { setP (p, "hiGain", 10.0f); setP (p, "hiFreq", 5000.0f); };
        const double a = cambio (hi, 15000.0), b = cambio (hi, 200.0);
        reportar ("Agudos shelf +10: sube 15 kHz", a > 8.5 && a < 10.8, dB (a));
        reportar ("Agudos shelf +10: no toca 200 Hz", std::abs (b) < 0.5, dB (b));
    }

    // 3. Los interruptores funcionan
    {
        auto apagado = [] (TopMesaProcessor& p) { setP (p, "loGain", 10.0f); setP (p, "midGain", 10.0f); setP (p, "hiGain", 10.0f); setP (p, "eqOn", 0.0f); };
        const double a = cambio (apagado, 1500.0);
        reportar ("EQ IN apagado: plano aunque haya ganancia", std::abs (a) < 0.3, dB (a));
    }
    {
        auto hpf = [] (TopMesaProcessor& p) { setP (p, "hpfOn", 1.0f); setP (p, "hpfFreq", 200.0f); };
        const double a = cambio (hpf, 50.0), b = cambio (hpf, 2000.0);
        reportar ("Paso alto 200 Hz: corta 50 Hz (12 dB/oct)", a < -20.0, dB (a));
        reportar ("Paso alto 200 Hz: no toca 2 kHz", std::abs (b) < 0.3, dB (b));
    }

    // 4. La saturacion aparece al empujar la entrada, con armonicos pares, y sin pasarse
    {
        TopMesaProcessor p;
        setP (p, "input", 18.0f);
        auto y = procesar (p, 1.0, seno (200.0, 0.25f));
        const double d = thd (y, 200.0);
        const double h2 = nivel (y, 400.0, 0.5, 1.0) - nivel (y, 200.0, 0.5, 1.0);
        float pico = 0.0f;
        for (size_t i = (size_t) (0.5 * SR); i < y.size(); ++i) pico = juce::jmax (pico, std::abs (y[i]));
        reportar ("Entrada +18 dB: satura (distorsion > 1 %)", d > 1.0, juce::String (d, 2) + " %");
        reportar ("Saturacion con 2do armonico (par)", h2 > -50.0, dB (h2));
        reportar ("Saturacion: pico de salida acotado", pico < 2.1f, juce::String (pico, 3));
    }

    // 5. Silencio entra, silencio sale (sin DC ni ruido), y nada de NaN
    {
        TopMesaProcessor p;
        setP (p, "input", 20.0f);
        auto y = procesar (p, 1.0, [] (int) { return 0.0f; });
        float maximo = 0.0f; bool finito = true;
        for (float v : y) { maximo = juce::jmax (maximo, std::abs (v)); finito = finito && std::isfinite (v); }
        reportar ("Silencio: salida en silencio y sin NaN", finito && maximo < 1.0e-6f, juce::String (maximo));
    }

    // 6. Funciona en mono
    {
        TopMesaProcessor p;
        setP (p, "midGain", 6.0f);
        auto y = procesar (p, 1.0, seno (1500.0, 0.1f), 1);
        const double g = nivel (y, 1500.0, 0.5, 1.0) + 20.0;
        reportar ("Mono: procesa y sube medios", g > 5.0 && g < 6.6, dB (g));
    }

    // 7. Mover una perilla de golpe no produce un click
    {
        TopMesaProcessor p;
        auto entrada = seno (1000.0, 0.1f);
        p.setPlayConfigDetails (2, 2, SR, BS);
        p.prepareToPlay (SR, BS);
        juce::AudioBuffer<float> b (2, BS);
        juce::MidiBuffer midi;
        float salto = 0.0f, anterior = 0.0f;
        for (int k = 0; k < 200; ++k)
        {
            if (k == 100) setP (p, "midGain", 10.0f);
            for (int i = 0; i < BS; ++i) { b.setSample (0, i, entrada (k * BS + i)); b.setSample (1, i, entrada (k * BS + i)); }
            p.processBlock (b, midi);
            for (int i = 0; i < BS; ++i)
            {
                if (k > 10) salto = juce::jmax (salto, std::abs (b.getSample (0, i) - anterior));
                anterior = b.getSample (0, i);
            }
        }
        // Un seno de 1 kHz y amplitud 0.316 (+10 dB) cambia como mucho 0.042 por muestra a 48 kHz
        reportar ("Cambio brusco de perilla sin click", salto < 0.06f, juce::String (salto, 4));
    }

    // 8. Guarda y recupera el estado
    {
        TopMesaProcessor a, b;
        setP (a, "hiFreq", 3000.0f);
        setP (a, "loBell", 1.0f);
        juce::MemoryBlock estado;
        a.getStateInformation (estado);
        b.setStateInformation (estado.getData(), (int) estado.getSize());
        const float f = b.apvts.getRawParameterValue ("hiFreq")->load();
        const float bell = b.apvts.getRawParameterValue ("loBell")->load();
        reportar ("Guarda y carga el estado", std::abs (f - 3000.0f) < 1.0f && bell > 0.5f, juce::String (f, 0) + " Hz");
    }

    std::printf ("\n%s (%d fallos)\n", fallos == 0 ? "TODAS LAS PRUEBAS PASARON" : "HAY PRUEBAS QUE FALLAN", fallos);
    return fallos == 0 ? 0 : 1;
}
