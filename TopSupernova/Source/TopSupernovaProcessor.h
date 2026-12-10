#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "NovaEngine.h"

//==============================================================================
// TOP SUPERNOVA: saturador de 5 estilos con diseno espacial propio (AnalogHM / Dj Pava Hm Music)
class TopSupernovaProcessor : public juce::AudioProcessor
{
public:
    TopSupernovaProcessor();
    ~TopSupernovaProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Supernova"; }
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

    static const juce::StringArray& styleNames();
    sn::Settings settings() const;

    // medidores para la interfaz
    std::atomic<float> coreDb { -60.0f };   // nivel que entra a la saturacion (dB sobre el punto donde empieza a saturar)
    std::atomic<float> outDb { -60.0f };
    std::atomic<float> autoDb { 0.0f };     // lo que baja Auto

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    juce::dsp::Oversampling<float> os { 2 };
    sn::Channel ch[2];
    sn::Shaper shaper[2];
    std::vector<float> delayLine[2];
    juce::AudioBuffer<float> dry;
    int latency = 0, delayPos = 0, maxBlock = 0, currentProgram = 0;
    double sr = 48000.0;
    bool prepared = false;
    sn::Settings last;
    bool haveLast = false;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> driveSm, outSm;
    juce::SmoothedValue<float> mixSm, powerSm;
    double meterAcc = 0.0, outAcc = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopSupernovaProcessor)
};
