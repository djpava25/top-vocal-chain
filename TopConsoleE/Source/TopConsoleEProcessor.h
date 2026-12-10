#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "ConsoleEDsp.h"

// TOP CONSOLE E: canal de consola ajustado con mediciones (diseno propio de Dj Pava Hm Music).
class TopConsoleEProcessor : public juce::AudioProcessor
{
public:
    TopConsoleEProcessor();
    ~TopConsoleEProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Console E"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.2; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;
    juce::ValueTree abStore[2]; int abSlot = 0;          // comparacion A/B
    tce::Params readParams() const;

    std::atomic<float> inPeakL { 0 }, inPeakR { 0 }, outPeakL { 0 }, outPeakR { 0 };
    std::atomic<float> inPeak { 0 }, inRms { 0 }, outPeak { 0 }, outRms { 0 };
    float compGr() const { return (hqActive ? strip2 : strip1).compGr.load(); }
    float gateGr() const { return (hqActive ? strip2 : strip1).gateGr.load(); }
    // curva del EQ (para la pantalla y las pruebas)
    float eqMagnitudeDb (double f) const { return strip1.eq.magnitudeDb (f); }

private:
    double sr = 44100.0;
    tce::Strip strip1, strip2;
    std::unique_ptr<juce::dsp::Oversampling<float>> os, osSc;
    bool hqActive = false;
    void updateLatency();
    int maxBlock = 512, program = 0;
    std::vector<float> monoR, scA, scB;
    float inRmsAcc = 0, outRmsAcc = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopConsoleEProcessor)
};
