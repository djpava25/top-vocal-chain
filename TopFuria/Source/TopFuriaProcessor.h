#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "FuriaDsp.h"
#include "UI/CacheEstatica.h"

// TOP FURIA: compresor VCA de 8 curvas con distorsion programable (comportamiento del clasico de los 90).
// Motor a 2x en doble precision. Diseno, nombre y panel propios de AnalogHM.
class TopFuriaProcessor : public juce::AudioProcessor
{
    ahm::CacheEstatica::Uso usoImagenes;   // primero: al borrar el ultimo plugin vacia las imagenes static
public:
    TopFuriaProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Furia"; }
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
    static juce::StringArray ratioNames();
    tfu::Settings settings() const;
    bool powered() const { return apvts.getRawParameterValue ("power")->load() > 0.5f; }
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> grDb { 0.0f }, distPct { 0.0f }, outPeak { 0.0f };   // medidor, luces de distorsion, salida
    tfu::Engine& engine() { return eng; }
private:
    juce::dsp::Oversampling<float> os { 2 };
    tfu::Engine eng;
    juce::AudioBuffer<float> dry;
    std::array<std::vector<float>, 2> delay;
    int delayPos = 0, latency = 0, maxBlock = 0;
    bool prepared = false;
    juce::SmoothedValue<float> mixSm, onSm;
    float grHold = 0, distHold = 0, peakHold = 0;
    int currentProgram = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopFuriaProcessor)
};
