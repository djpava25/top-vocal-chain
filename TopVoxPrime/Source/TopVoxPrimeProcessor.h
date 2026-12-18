#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "VoxPrimeDsp.h"
#include "UI/CacheEstatica.h"

// TOP VOX PRIME (AnalogHM): cadena vocal completa (ENTRADA, LIMPIEZA, GRAFICA + PRE, DE-ESSER, PASIVA, OPTICO,
// DOBLADOR, SALIDA) en un solo plugin, con comparacion A/B y analizador con guia de equilibrio.
class TopVoxPrimeProcessor : public juce::AudioProcessor
{
    ahm::CacheEstatica::Uso usoImagenes;   // primero: al borrar el ultimo plugin vacia las imagenes static
public:
    TopVoxPrimeProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Vox Prime"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::String onId (int m) { return "on" + juce::String (m + 1); }
    static juce::String gId (int b) { return "g" + juce::String (b + 1); }
    tvp::Settings settings() const;
    juce::AudioProcessorValueTreeState apvts;

    // comparacion A/B: cada lado guarda todos los ajustes
    int abSide() const { return abSlot; }
    void switchAB();
    void copyToOther();

    // medidores
    std::atomic<float> inLv { 0 }, outL { 0 }, outR { 0 }, dsGr { 0 }, opGr { 0 }, limGr { 0 };
    // analizador: los ultimos 8192 valores de la salida (mono) a la frecuencia del programa
    static constexpr int scopeSize = 8192;
    std::array<float, scopeSize> scope {};
    std::atomic<int> scopePos { 0 };
    double analysisRate() const { return getSampleRate() > 1000.0 ? getSampleRate() : 44100.0; }
    int oversampling() const { return osFactor; }
private:
    juce::dsp::Oversampling<float> os2 { 2 }, os4 { 2 };
    juce::dsp::Oversampling<float>* os = nullptr;
    tvp::Engine eng;
    int maxBlock = 0, osFactor = 4;
    bool prepared = false;
    float inHold = 0, lHold = 0, rHold = 0, dsHold = 0, opHold = 0, limHold = 0;
    int currentProgram = 0, abSlot = 0;
    juce::ValueTree abState[2];
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopVoxPrimeProcessor)
};
