#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

// TOP TRIM: utilidad de AnalogHM. Nivel, ancho estereo, fase y graves en mono.
class TopTrimProcessor : public juce::AudioProcessor
{
public:
    TopTrimProcessor();
    ~TopTrimProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Trim"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "TopTrim", createLayout() };

    // Medidores para la interfaz
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };
    std::atomic<float> correlation { 1.0f };

private:
    std::atomic<float>* gainParam = nullptr;
    std::atomic<float>* widthParam = nullptr;
    std::atomic<float>* monoLowParam = nullptr;
    std::atomic<float>* phaseLParam = nullptr;
    std::atomic<float>* phaseRParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;

    juce::SmoothedValue<float> gainSm, widthSm, bypassSm;
    juce::dsp::LinkwitzRileyFilter<float> lowPass, highPass;
    juce::AudioBuffer<float> dryBuffer, lowBuffer;
    float currentMonoFreq = -1.0f;
    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTrimProcessor)
};
