#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "EclipseEngine.h"
#include "EclipseAI.h"

//==============================================================================
// TOP ECLIPSE: espacio para la voz. Va en la pista del BEAT; la VOZ entra por el sidechain.
// Baja en el beat solo lo que tapa la voz, solo mientras se canta. Copiloto IA propio, dentro del plugin (sin internet).
class TopEclipseProcessor : public juce::AudioProcessor
{
public:
    TopEclipseProcessor();
    ~TopEclipseProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Eclipse"; }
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

    ecl::Params params() const;
    int genre() const { return (int) apvts.getRawParameterValue ("genre")->load(); }

    // --- Copiloto IA ---
    ecl::Advice localAdvice() const;                                    // analisis local (sin internet)
    void applySettings (const std::map<juce::String, float>&);          // aplica ajustes con limites seguros
    void resetAnalysis() { engine.resetStats.store (true); }
    bool sidechainActive() const { return scSeen.load() > 0; }          // llega voz por el sidechain

    ecl::Engine engine;
    std::atomic<float> outDb { -90.0f }, inDb { -90.0f };

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void run (juce::AudioBuffer<float>&, bool bypassed);

    double sr = 48000.0;
    int currentProgram = 0;
    std::atomic<int> scSeen { 0 };       // bloques que quedan "con voz vista" (se renueva al llegar senal)
    juce::LinearSmoothedValue<float> outGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopEclipseProcessor)
};
