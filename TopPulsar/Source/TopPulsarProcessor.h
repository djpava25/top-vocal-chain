#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "PulsarDsp.h"

// TOP PULSAR (AnalogHM): amplificador nivelador optico a valvulas (estilo LA-2A). Celda optica simulada (panel
// electroluminiscente + fotorresistencia con memoria), valvulas y transformadores; todo a 4x en doble precision.
class TopPulsarProcessor : public juce::AudioProcessor
{
public:
    TopPulsarProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Pulsar"; }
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
    pulsar::Settings settings() const;
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> grDb { 0.0f }, outRms { 0.0f };     // reduccion en dB y salida (valor eficaz) para el VU
private:
    juce::dsp::Oversampling<float> os { 2 };
    pulsar::Leveler lv;
    juce::AudioBuffer<float> dry;
    std::array<std::vector<float>, 2> delay;
    int delayPos = 0, latency = 0;
    juce::SmoothedValue<float> mixSm, onSm;
    double ms = 0, msA = 0.001;
    int currentProgram = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopPulsarProcessor)
};
