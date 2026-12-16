#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "SingDsp.h"

// TOP SINGULARIDAD (AnalogHM): procesador de bus de mezcla y master con diseno de agujero negro.
class TopSingularidadProcessor : public juce::AudioProcessor
{
public:
    TopSingularidadProcessor();
    ~TopSingularidadProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Singularidad"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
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

    // medidores para la ventana
    std::atomic<float> inPk { -120.0f }, inRms { -120.0f }, outPk { -120.0f }, outRms { -120.0f }, limGr { 0.0f };
    std::array<std::atomic<float>, 3> gr {}, share {};
    std::atomic<int> blocks { 0 };

private:
    sing::Settings read() const;
    sing::Engine fx;
    int currentProgram = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopSingularidadProcessor)
};
