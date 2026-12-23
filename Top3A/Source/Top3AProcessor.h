#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "motor/Nivelador.h"
#include "motor/Sonoridad.h"

// TOP 3A 2 (AnalogHM): nivelador optico de estado solido.
class Top3AProcessor : public juce::AudioProcessor
{
public:
    Top3AProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock; using AudioProcessor::processBlockBypassed;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top 3A"; }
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

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void setParam (const juce::String& id, float real, bool gesto = true);
    t3a::Ajustes ajustes() const;

    // ---- calibre: donde cae el 0 VU
    static const juce::StringArray& calNames();
    static double calDb (int indice);
    int calibreIdeal() const;                                     // el que mejor le va a la pista que sono (-1: aun no se sabe)

    // ---- COMPENSAR: mueve GANANCIA (y si no alcanza, TRIM) hasta que salga igual de fuerte que entra
    enum class Compensa { hecho, igual, sinSenal }; Compensa compensa (float& db);

    // ---- presets de fabrica y del usuario
    struct Entrada { juce::String nombre, grupo; juce::File archivo; int fabrica = -1; };
    std::vector<Entrada> listaPresets() const;
    bool carga (const Entrada&);                                  // true si ademas lo acomodo al volumen de la pista
    bool guarda (const juce::String& nombre);
    static juce::File carpetaPresets();
    juce::String presetActual { "Inicio" };

    // ---- A / B y deshacer
    bool enB = false; void eligeAB (bool b); void copiaAB();
    void recuerda();                                              // antes de cambiar algo
    void olvidaSiIgual();                                         // el gesto no cambio nada
    bool puede (bool rehacer) const { return ! (rehacer ? adelante : atras).empty(); }
    void deshace (bool rehacer);

    // ---- para la ventana
    std::atomic<float> grDb { 0.0f }, vu { 0.0f }, luz { 0.0f }, pico { 0.0f };      // reduccion, salida (1 = 0 VU), brillo del panel, pico de salida
    std::atomic<float> uiScale { 0.0f };                          // 0 = automatico
    t3a::Sonoridad entra, sale;

private:
    struct Foto { juce::ValueTree t; juce::String nombre; };
    juce::ValueTree foto() const { return const_cast<juce::AudioProcessorValueTreeState&> (apvts).copyState(); }
    void aplica (const juce::ValueTree&);
    static bool iguales (const juce::ValueTree&, const juce::ValueTree&);
    static juce::ValueTree deV1 (juce::ValueTree);
    void seca (const juce::AudioBuffer<float>&, int canales, int n);
    float tramo (juce::AudioBuffer<float>&, int canales, int n);

    int factor = 4, latency = 0, maxBlock = 0, delayPos = 0, programa = 0;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    t3a::Nivelador motor; std::vector<t3a::V2> trabajo;
    juce::AudioBuffer<float> dry; std::array<std::vector<float>, 2> delay;
    t3a::Liso trim; juce::SmoothedValue<float> mezcla, prendido;
    double rect = 0, rectA = 0.001; bool preparado = false, dormido = false; 
    // diferencia de sonoridad con los controles como estan ahora: al tocar cualquiera, se empieza a medir de cero
    double difA = 0, difB = 0, difPeso = 0, difCoef = 0.0001; t3a::Ajustes medido; float trimMedido = 0; std::atomic<float> difDb { 0.0f }; std::atomic<bool> difLista { false };
    juce::ValueTree otro; std::vector<Foto> atras, adelante;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Top3AProcessor)
};
