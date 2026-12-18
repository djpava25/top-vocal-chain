#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "BusBotDsp.h"
#include "UI/CacheEstatica.h"

// TOP BUS BOT: compresor VCA de bus estereo (el "pegamento" de la mezcla) con el comportamiento del clasico
// compresor de consola de los 80. Motor a 2x en doble precision. Robot, nombre y panel propios de AnalogHM.
class TopBusBotProcessor : public juce::AudioProcessor
{
    ahm::CacheEstatica::Uso usoImagenes;   // primero: al borrar el ultimo plugin vacia las imagenes static
public:
    TopBusBotProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Bus Bot"; }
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
    static juce::StringArray ratioNames() { return { "1.5", "2", "3", "4", "5", "10" }; }
    static juce::StringArray attackNames() { return { "0.1 ms", "0.3 ms", "1 ms", "3 ms", "10 ms", "30 ms" }; }
    static juce::StringArray releaseNames() { return { "0.1 s", "0.2 s", "0.4 s", "0.8 s", "1.6 s", "AUTO", "AUTO 2" }; }
    static juce::StringArray hpfNames() { return { "OFF", "30 Hz", "60 Hz", "105 Hz", "125 Hz", "185 Hz" }; }
    tbb::Settings settings() const;
    bool isIn() const { return apvts.getRawParameterValue ("in")->load() > 0.5f; }
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> grDb { 0.0f }, outPeak { 0.0f };    // aguja (reduccion) y salida
    tbb::Engine& engine() { return eng; }
private:
    juce::dsp::Oversampling<float> os { 2 };
    tbb::Engine eng;
    juce::AudioBuffer<float> dry;
    std::array<std::vector<float>, 2> delay;
    int delayPos = 0, latency = 0, maxBlock = 0;
    bool prepared = false;
    juce::SmoothedValue<float> mixSm, inSm;
    float grHold = 0, peakHold = 0;
    int currentProgram = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopBusBotProcessor)
};
