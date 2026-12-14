#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "MasteringRackDsp.h"

// TOP MASTERING RACK (AnalogHM): cadena de mastering analogica completa en un VST3, con aspecto de rack.
// D/A -> 01 Bus Comp -> 02 Tube EQ -> 03 Tube Comp -> 04 Master Transformer -> 05 M/S EQ -> A/D
class TopMasteringRackProcessor : public juce::AudioProcessor
{
public:
    TopMasteringRackProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Mastering Rack"; }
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
    juce::AudioProcessorValueTreeState apvts;

    // medidores (los lee la interfaz)
    std::atomic<float> inPk[2] { 0, 0 }, outPk[2] { 0, 0 }, inVu { 0 }, outVu { 0 };
    std::atomic<float> gr1 { 0 }, gr3a { 0 }, gr3b { 0 }, gr4 { 0 }, s4Out { 0 }, dynLf { 0 }, dynHf { 0 };
    std::atomic<float> uiScale { 0.0f };          // 0 = el tamano por defecto
    int stageCount() const { return 5; }

    // utilidades para pruebas
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void setParam (const char* id, float v);

private:
    float f (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    bool b (const char* id) const { return f (id) > 0.5f; }
    int i (const char* id) const { return (int) std::lround (f (id)); }
    void readParams();
    void cacheParams();
    std::array<std::array<std::atomic<float>*, 19>, 2> p2 {};
    std::array<std::array<std::atomic<float>*, 8>, 2> p3 {};
    std::array<std::array<std::atomic<float>*, 15>, 2> p5 {};

    juce::dsp::Oversampling<float> os { 2 };
    tmr::s1::Stage st1; tmr::s2::Stage st2; tmr::s3::Stage st3; tmr::s4::Stage st4; tmr::s5::Stage st5;
    std::array<tmr::Ramp, 5> ramp;
    tmr::Ramp rackRamp;
    juce::AudioBuffer<float> dry;
    std::array<std::vector<float>, 2> delay;
    int delayPos = 0, latency = 0, maxBlock = 0;
    bool prepared = false;
    double inGain = 1, outGain = 1, ceil = 1;
    bool clip = false;
    juce::SmoothedValue<double> inSm, outSm;
    float hold[12] {};
    double vuIn = 0, vuOut = 0;
    int currentProgram = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopMasteringRackProcessor)
};
