#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>

class TopTrimProcessor : public juce::AudioProcessor
{
public:
    TopTrimProcessor();
    ~TopTrimProcessor() override;

    // AudioProcessor overrides
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Trim"; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    // Parameter layout
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Public APVTS
    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "TopTrim", createLayout() };

    // Meters for the editor
    std::atomic<float> inPeak  { 0.0f };
    std::atomic<float> outPeak { 0.0f };
    std::atomic<float> correlation { 1.0f };

private:
    // Smoothed parameters
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> widthSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassSmooth;

    // Mono-low filters (Linkwitz-Riley 4th order = two 2nd order sections)
    juce::dsp::LinkwitzRileyFilter<float> lowpassL, highpassL;
    juce::dsp::LinkwitzRileyFilter<float> lowpassR, highpassR;
    double currentMonoLowFreq = 0.0;
    bool monoLowEnabled = false;
    bool monoLowWasEnabled = false;
    double sampleRate = 44100.0;

    // Dry buffer for bypass crossfade
    juce::AudioBuffer<float> dryBuffer;

    // Raw parameter pointers
    std::atomic<float>* gainParam = nullptr;
    std::atomic<float>* widthParam = nullptr;
    std::atomic<float>* monoLowParam = nullptr;
    std::atomic<float>* phaseLParam = nullptr;
    std::atomic<float>* phaseRParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTrimProcessor)
};
