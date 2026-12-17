#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "CosmosClean.h"
#include "CosmosRider.h"
#include "CosmosVoice.h"

// TOP COSMOS (AnalogHM): limpieza de ruido y nivelador de voz en un solo plugin.
// 1) LIMPIEZA: el motor de Vox Clean (RUIDO / SALA, REDUCCION, AMBIENTE) quita el ruido de piso.
// 2) NIVELADOR: lleva la voz ya limpia a un nivel parejo (OBJETIVO, RANGO, FUERZA, VELOCIDAD, SENSIBILIDAD)
//    sin subir nunca las pausas.
// 3) VOZ: PLOSIVAS, SIBILANCIA (con su FRECUENCIA) y RESPIRACIONES.
// Latencia fija (bloque de la limpieza + 10 ms del nivelador + 10 ms de las herramientas de voz), avisada al DAW.
class TopCosmosProcessor : public juce::AudioProcessor
{
public:
    TopCosmosProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Cosmos"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

    // medidores (los lee la interfaz)
    std::atomic<float> inDb { -90.0f }, outDb { -90.0f }, removedDb { 0.0f }, rideDb { 0.0f };
    std::atomic<float> breathDb { 0.0f }, sibDb { 0.0f }, popDb { 0.0f };   // cuanto bajo cada herramienta de voz
    std::atomic<bool> breathNow { false };
    static constexpr int bands = cosmosclean::Cleaner::displayBands;
    std::array<std::array<std::atomic<float>, bands>, 3> spectrum {};   // entrada, piso de ruido, reduccion (0..1)
    // historia del nivelador: ~30 puntos por segundo
    static constexpr int historySize = 256;
    struct Point { std::atomic<float> in { -90 }, out { -90 }, gain { 0 }; std::atomic<bool> voice { false }, breath { false }; };
    std::array<Point, historySize> history;
    std::atomic<int> historyWrite { 0 };

private:
    cosmosvoice::Settings readTools() const;
    cosmosclean::Cleaner cleaner;
    cosmosrider::Rider rider;
    cosmosvoice::Tools tools;
    juce::SmoothedValue<float> cleanWet, outGain, onSm;
    std::array<std::vector<float>, 2> dryLine;
    int dryPos = 0, latencyTotal = 0;
    double histIn = 0, histOut = 0; int histCount = 0, histLen = 1600;
    double removedSm = 0;
    int currentProgram = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopCosmosProcessor)
};
