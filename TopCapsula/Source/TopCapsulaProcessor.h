#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "CapsulaDsp.h"

// TOP CAPSULA: armario de microfonos. Quita el color de tu microfono y le pone el de uno de 8 microfonos
// clasicos, con cantidad, proximidad, corte de graves y nivelado automatico.
class TopCapsulaProcessor : public juce::AudioProcessor
{
public:
    TopCapsulaProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Capsula"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    cap::Settings settings() const;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> outLevel { -90.0f }, inLevel { -90.0f };   // dB (pico con caida) para el medidor
    std::atomic<double> sampleRate { 48000.0 };

private:
    cap::Designer designer;
    std::array<cap::PartConv, 2> conv;
    std::array<cap::Saturator, 2> sat; int satMic = -1; float satAmt = -1.0f;
    std::vector<float> ir;
    cap::Settings applied; bool pending = true; int sinceDesign = 0;
    std::array<std::vector<float>, 2> dry; int dryPos = 0;
    float power = 1.0f, powerStep = 0.0f, lvOut = 0.0f, lvIn = 0.0f, decay = 0.0f;
    int program = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopCapsulaProcessor)
};
