#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "FinalRackDsp.h"
#include "MeterDsp.h"

// TOP FINAL RACK (AnalogHM): rack de masterizacion final para el volumen final.
// PREP-1 -> PEQ-2 -> BC-2 -> TM-30 -> CL-1 -> LM-4 (todo a 4x) -> guardia true peak -> dither -> medicion
class TopFinalRackProcessor : public juce::AudioProcessor
{
public:
    TopFinalRackProcessor();
    ~TopFinalRackProcessor() override = default;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Final Rack"; }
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

    // ---- medidores (los lee la interfaz) ----
    std::atomic<float> inPk[2] { 0, 0 }, outPk[2] { 0, 0 };
    std::atomic<float> compGr { 0 }, tapeVu[2] { 0, 0 }, clipDb { 0 }, limGr { 0 }, guardGr { 0 }, matchDb { 0 };
    tmeter::Meter inMeter, outMeter;
    std::atomic<bool> resetMeters { false };
    std::atomic<float> uiScale { 0.0f };           // 0 = el tamano por defecto
    static float targetLufs (int index);
    static const juce::StringArray& targetNames();
    // ajusta el EMPUJE para acercar la sonoridad integrada al objetivo (desde la interfaz). Devuelve los dB movidos
    // o NaN si todavia no hay suficiente medicion.
    float nudgeToTarget();

    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void setParam (const char* id, float v);

private:
    float f (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    bool b (const char* id) const { return f (id) > 0.5f; }
    int i (const char* id) const { return (int) std::lround (f (id)); }
    void readParams();

    static constexpr int osFactor = 4;
    juce::dsp::Oversampling<float> os { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true };
    tfr::prep::Stage s1; tfr::peq::Stage s2; tfr::bc::Stage s3; tfr::tape::Stage s4; tfr::clip::Stage s5; tfr::lim::Stage s6;
    tfr::TruePeakGuard guard; tfr::Dither dither[2];
    std::array<tfr::Ramp, 6> ramp;
    tfr::Ramp rackRamp, matchRamp;
    juce::AudioBuffer<float> dry;
    std::array<std::vector<float>, 2> delay;
    int delayPos = 0, latency = 0, maxBlock = 0, ditherBits = 0;
    bool prepared = false, match = false;
    double matchGain = 1.0, matchCoef = 0.0;
    float hold[10] {};
    double tapeAcc[2] {}, tapeV[2] {};
    int currentProgram = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopFinalRackProcessor)
};
