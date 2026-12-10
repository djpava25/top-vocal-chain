#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Tune2Engine.h"

//==============================================================================
// TOP TUNE 2: afinador en tiempo real ajustado con mediciones (plugin aparte; Top Tune sigue igual)
class TopTune2Processor : public juce::AudioProcessor
{
public:
    TopTune2Processor();
    ~TopTune2Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Tune 2"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static const juce::StringArray& keyNames();
    static const juce::StringArray& scaleNames();
    static const juce::StringArray& stabNames();
    static constexpr int scaleMajor = 0, scaleMinor = 1, scaleChromatic = 2, scaleCustom = 3;

    // notas permitidas (bit 0 = C)
    int getActiveMask() const;
    // tocar una nota del anillo: pasa a escala Personalizada con esa nota encendida/apagada
    void toggleNote (int pitchClass);
    int getCustomMask() const { return customMask.load(); }

    // valores para la interfaz
    tt2::Engine::Meters& meters() { return engine.meters; }
    int getLatencyNow() const { return engine.getLatency(); }

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;

    // para las pruebas: correccion aplicada a la muestra de entrada u (semitonos)
    float correctionAt (long long u) const { return engine.correctionAt (u); }
    float periodAt (long long u) const { return engine.periodAt (u); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void rebuildEngine();

    double sr = 44100.0;
    int blockSize = 512, currentProgram = 0;
    std::atomic<int> customMask { 0xAB5 };     // C mayor
    tt2::Engine engine;
    bool engineDirect = false, engineStab = false;
    juce::SmoothedValue<float> outGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTune2Processor)
};
