#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "ExpansionEngine.h"

//==============================================================================
// TOP EXPANSION: realzador de volumen con diseno espacial propio (AnalogHM / Dj Pava Hm Music)
class TopExpansionProcessor : public juce::AudioProcessor
{
public:
    TopExpansionProcessor();
    ~TopExpansionProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Expansion"; }
    bool acceptsMidi() const override  { return false; }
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

    tx::Settings settings() const;

    // medidores para la interfaz (pico en dBFS, puede pasar de 0 sin techo)
    std::atomic<float> inDb { -90.0f }, outDb { -90.0f };
    std::atomic<float> liftDb { 0.0f };     // cuanto mas fuerte suena la curva que la senal original (promedio)

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    juce::dsp::Oversampling<float> os { 2 };
    tx::Channel ch[2];
    tx::PeakCeiling ceil;
    std::vector<float> delayLine[2];
    juce::AudioBuffer<float> dry;
    int latency = 0, delayPos = 0, maxBlock = 0, currentProgram = 0;
    double sr = 48000.0, inPk = 0.0, outPk = 0.0, msIn = 0.0, msOut = 0.0;
    bool prepared = false;
    juce::SmoothedValue<float> inSm, outSm, powerSm, effectSm, curveSm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopExpansionProcessor)
};
