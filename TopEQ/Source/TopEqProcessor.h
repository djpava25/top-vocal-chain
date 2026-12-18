#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "EqDsp.h"
#include "UI/CacheEstatica.h"

// TOP EQ-1A: ecualizador pasivo a valvulas con el "truco" de graves
class TopEqProcessor : public juce::AudioProcessor
{
    ahm::CacheEstatica::Uso usoImagenes;   // primero: al borrar el ultimo plugin vacia las imagenes static
public:
    TopEqProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top EQ-1A"; }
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
    teq::Settings settings() const;
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> outPeak { 0.0f }, inPeak { 0.0f };
private:
    juce::dsp::Oversampling<float> os { 2 };                  // 8x con filtros de -110 dB (ver constructor)
    std::array<teq::Channel, 2> ch;
    teq::Settings last, cur;
    std::array<juce::SmoothedValue<float>, 5> knobSm;
    juce::SmoothedValue<float> driveSm;
    juce::AudioBuffer<float> dry;
    std::array<std::vector<float>, 2> delay;
    int delayPos = 0, latency = 0;
    juce::SmoothedValue<float> outSm, onSm;
    int currentProgram = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopEqProcessor)
};
