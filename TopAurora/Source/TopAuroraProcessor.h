#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "AuroraDsp.h"

// TOP AURORA (AnalogHM): realzador dinamico multibanda con cinco modos (REALCE, LIMPIA, AIRE, APLASTA, COMPUERTA).
// Cantidad, mezcla, filtro del detector, medidor de entrada / reduccion y encendido. Sin latencia.
class TopAuroraProcessor : public juce::AudioProcessor
{
public:
    TopAuroraProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Aurora"; }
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
    static const juce::StringArray& modeNames();
    aurora::Settings settings() const;
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> grDb { 0.0f }, inDb { -60.0f };   // medidor: accion (dB) y entrada relativa al umbral (dB)
    std::array<std::atomic<float>, 4> bandDb {};         // cuanto trabaja cada banda (LEDs del frente)
private:
    aurora::Enhancer fx;
    juce::SmoothedValue<double> amountSm, mixSm, outSm, marginSm;
    juce::SmoothedValue<float> onSm;
    juce::AudioBuffer<float> dry;
    int currentProgram = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopAuroraProcessor)
};
