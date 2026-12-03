#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/DynamicsModule.h"
#include "DSP/ToneModule.h"
#include "DSP/SpaceModule.h"
#include "DSP/SfxModule.h"
#include <atomic>

// TOP VOX BOT (AnalogHM): channel strip vocal de 4 modulos (DINAMICA, TONO, ESPACIO, EFECTOS) con ruteo creativo.
class TopVoxBotProcessor : public juce::AudioProcessor {
public:
    TopVoxBotProcessor();
    ~TopVoxBotProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Vox Bot"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter("bypass"); }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    std::atomic<float> meterIn{ 0.0f };
    std::atomic<float> meterOut{ 0.0f };
    std::atomic<float> meterGrDb{ 0.0f };
    std::atomic<float> meterDsDb{ 0.0f };

private:
    float p(const char* id) const { return apvts.getRawParameterValue(id)->load(); }
    int currentPreset = 0;
    bool prepared = false;
    tvx::DynamicsModule dynamics;
    tvx::ToneModule tone;
    tvx::SpaceModule space;
    tvx::SfxModule sfx;
    juce::AudioBuffer<float> dryBuf;
    juce::SmoothedValue<float> inSm, outSm, bypassSm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TopVoxBotProcessor)
};
