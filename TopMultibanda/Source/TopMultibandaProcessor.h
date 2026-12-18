#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "MultibandDsp.h"
#include "UI/CacheEstatica.h"

// TOP MULTIBANDA (AnalogHM): compresor de 2/3/4 bandas con RODILLA de -10 a +15, MORDIDA, circuitos TIPO 1 / TIPO 2 /
// AUTO, cruces Linkwitz-Riley con suma plana, ANTICIPO, M/S, MEZCLA, TECHO y DELTA. Motor a 2x en doble precision.
class TopMultibandaProcessor : public juce::AudioProcessor
{
    ahm::CacheEstatica::Uso usoImagenes;   // primero: al borrar el ultimo plugin vacia las imagenes static
public:
    TopMultibandaProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Multibanda"; }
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
    static juce::String bid (const char* base, int band) { return juce::String (base) + juce::String (band + 1); }
    tmb::Settings settings() const;
    juce::AudioProcessorValueTreeState apvts;
    std::array<std::atomic<float>, tmb::maxBands> bandGr {}, bandLv {};
    std::atomic<float> limGr { 0.0f }, inPeak { 0.0f }, outPeak { 0.0f }, outL { 0.0f }, outR { 0.0f };
    std::atomic<int> selectedBand { 0 };
    tmb::Engine& engine() { return eng; }
private:
    juce::dsp::Oversampling<float> os { 2 };
    tmb::Engine eng;
    int maxBlock = 0;
    bool prepared = false;
    std::array<float, tmb::maxBands> grHold {}, lvHold {};
    float limHold = 0, inHold = 0, outHold = 0, lHold = 0, rHold = 0;
    int currentProgram = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopMultibandaProcessor)
};
