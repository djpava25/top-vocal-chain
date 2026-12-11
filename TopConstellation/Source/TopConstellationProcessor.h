#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "ConstellationEngine.h"

//==============================================================================
// TOP CONSTELLATION: reparto de frecuencias entre pistas. La MISMA copia va en cada pista (voz, bajo, bombo,
// guitarra, piano...). Las copias se encuentran solas dentro del proyecto, comparan sus espectros y la pista
// menos importante se aparta solo donde tapa a otra, solo mientras chocan, y rellena con armonicos sutiles.
class TopConstellationProcessor : public juce::AudioProcessor
{
public:
    TopConstellationProcessor();
    ~TopConstellationProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Constellation"; }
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
    void updateTrackProperties (const TrackProperties&) override;   // el DAW nos dice el nombre de la pista

    cst::Params params() const;
    int starIndex() const { return star; }               // puesto en la constelacion (-1 = sola)
    int role() const      { return (int) apvts.getRawParameterValue ("role")->load(); }

    // Nombre que ven las demas copias: el que escribe el usuario, si no el del DAW, si no el del rol
    void setUserName (const juce::String&);
    juce::String userName() const { return customName; }
    juce::String displayName() const;
    void setRoleWithPriority (int role);                 // cambia el rol y pone su prioridad tipica

    cst::Engine engine;
    std::atomic<float> outDb { -90.0f }, inDb { -90.0f };

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void run (juce::AudioBuffer<float>&, bool bypassed);
    void publishName();

    double sr = 48000.0;
    int currentProgram = 0;
    int star = -1;
    juce::String customName, hostName;
    juce::LinearSmoothedValue<float> outGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopConstellationProcessor)
};
