#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "motor/Motor.h"
#include "MeterDsp.h"

// TOP FINAL RACK 2 (AnalogHM): rack modular de masterizacion.
// Ocho espacios donde se elige el aparato (12 modelos), y una salida fija: recortador -> limitador -> true peak -> dither.
class TopFinalRackProcessor;

// Un control de un espacio: guarda la posicion (0..1) y toma nombre, unidad y pasos del aparato que este puesto.
class ParamEspacio : public juce::RangedAudioParameter
{
public:
    ParamEspacio (TopFinalRackProcessor& p, int espacio, int control);
    const juce::NormalisableRange<float>& getNormalisableRange() const override { return rango; }
    float getValue() const override { return v.load (std::memory_order_relaxed); }
    void setValue (float x) override { v.store (juce::jlimit (0.0f, 1.0f, x), std::memory_order_relaxed); }
    float getDefaultValue() const override;
    juce::String getName (int max) const override;
    juce::String getLabel() const override { return {}; }
    juce::String getText (float x, int) const override;
    float getValueForText (const juce::String&) const override;
    int getNumSteps() const override;
    bool isDiscrete() const override;
    const tfr::Control& ficha() const;
    const int espacio, control;
private:
    TopFinalRackProcessor& proc; juce::NormalisableRange<float> rango { 0.0f, 1.0f }; std::atomic<float> v { 0.0f };
};

class TopFinalRackProcessor : public juce::AudioProcessor, private juce::AsyncUpdater, private juce::AudioProcessorValueTreeState::Listener
{
public:
    TopFinalRackProcessor();
    ~TopFinalRackProcessor() override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Final Rack"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return programa; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState::ParameterLayout crea();
    std::array<std::atomic<int>, tfr::kEspacios> tipoAhora;      // antes que apvts: los parametros lo consultan al nacer
    std::array<std::array<ParamEspacio*, tfr::kControles>, tfr::kEspacios> ctl {};
    juce::AudioProcessorValueTreeState apvts;

    // ---- el rack (hilo de la ventana)
    static juce::String idTipo (int e) { return "s" + juce::String (e + 1) + "_type"; }
    static juce::String idOn (int e) { return "s" + juce::String (e + 1) + "_on"; }
    static juce::String idCtl (int e, int c) { return "s" + juce::String (e + 1) + "_p" + juce::String (c + 1); }
    int tipo (int e) const { return tipoAhora[(size_t) e].load(); }
    void ponAparato (int e, int tipo);                            // con sus valores de fabrica
    void cambia (int a, int b);                                   // intercambia dos espacios
    void mueve (int de, int a);                                   // saca uno y lo mete en otro sitio
    void solo (int e) { soloM = soloM.load() == (1 << e) ? 0 : (1 << e); }
    bool enSolo (int e) const { return (soloM.load() >> e) & 1; }
    bool candado (int e) const { return (candados.load() >> e) & 1; }
    void candado (int e, bool b) { b ? candados |= (1 << e) : candados &= ~(1 << e); }

    void recuerda() { atras = foto(); atrasNombre = presetActual; }          // antes de quitar, mover o cargar
    bool puedeDeshacer() const { return atras.isValid(); }
    void deshace();

    // ---- A / B
    bool enB = false; void eligeAB (bool b); void copiaAB();
    // ---- presets de fabrica y del usuario
    struct Entrada { juce::String nombre, grupo; juce::File archivo; int fabrica = -1; };
    std::vector<Entrada> listaPresets() const;
    bool carga (const Entrada&);                                  // true si ademas lo acomodo al volumen de la mezcla que suena
    bool guarda (const juce::String& nombre, juce::File& archivo);
    static juce::File carpetaPresets();
    juce::String presetActual { juce::String::fromUTF8 ("Cadena clásica") };

    // ---- medidores
    tfr::Motor motor;
    std::atomic<float> inPk[2] { 0, 0 }, outPk[2] { 0, 0 };
    std::atomic<float> clipDb { 0 }, limGr { 0 }, guardGr { 0 }, matchDb { 0 };
    tmeter::Meter inMeter, outMeter;
    std::atomic<bool> resetMeters { false }, sonando { false };
    std::atomic<float> uiScale { 0.0f }; std::atomic<int> uiEspacios { 0 }; std::atomic<bool> uiBiblioteca { true };      // 0 = automatico
    static float targetLufs (int index);
    static const juce::StringArray& targetNames();
    static const juce::StringArray& calNames();
    static double calDb (int index);
    float nudgeToTarget();
    int calibreIdeal() const;                                     // que calibre le queda a la mezcla que sono (-1: aun no se sabe)
    float mezclaLufs() const;
    bool ajustaAMezcla();                                         // calibre y EMPUJE a la medida de esa mezcla
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void setParam (const juce::String& id, float real, bool gesto = true);

private:
    struct Quieto { std::atomic<int>& n; explicit Quieto (std::atomic<int>& q) : n (q) { ++n; } ~Quieto() { --n; } };      // el motor no lee a medio cambiar
    void handleAsyncUpdate() override;
    void parameterChanged (const juce::String&, float) override;
    float f (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    bool b (const char* id) const { return f (id) > 0.5f; }
    int i (const char* id) const { return (int) std::lround (f (id)); }
    void leeParametros();
    void tipoDirecto (int e, int tipo);
    juce::ValueTree foto() const;
    void aplica (const juce::ValueTree&, bool respetaCandados);
    static juce::ValueTree deV1 (const juce::ValueTree&);

    int factor = 4;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    std::vector<tfr::V2> trabajo;
    tfr::TruePeakGuard guard; tfr::Dither dither[2];
    tfr::Rampa rackRamp, matchRamp;
    juce::AudioBuffer<float> dry;
    std::array<std::vector<float>, 2> delay;
    int delayPos = 0, latency = 0, maxBlock = 0, ditherBits = 0;
    bool prepared = false, match = false;
    double matchGain = 1.0, matchCoef = 0.0;
    float hold[8] {};
    std::atomic<int> soloM { 0 }, candados { 0 }, quietos { 0 };
    struct Cache { int tipo = -1; std::array<float, tfr::kControles> n {}, real {}; };
    std::array<Cache, tfr::kEspacios> cache;
    std::array<std::atomic<float>*, tfr::kEspacios> pTipo {}, pOn {};
    juce::ValueTree otro;      // la letra que no esta sonando
    juce::ValueTree atras; juce::String atrasNombre;
    int programa = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopFinalRackProcessor)
};
