#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "CapsulaDsp.h"

// TOP CAPSULA 2: gabinete de microfonos. Quita el color de tu microfono y pone el de uno de 9 microfonos de estudio
// (respuestas publicadas por sus fabricantes), con patron, distancia, angulo, electronica y nivelado. Sin latencia.
class TopCapsulaProcessor : public juce::AudioProcessor
{
public:
    TopCapsulaProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Capsula"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.09; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    cap::Settings settings() const;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> outLevel { -90.0f }, inLevel { -90.0f };   // dB (pico con caida) para el medidor
    std::atomic<double> sampleRate { 48000.0 };
    std::atomic<int> viewW { 1240 };                              // ancho de la ventana (se guarda con el proyecto)

private:
    void updateElectronics (int mic, float knob, int engine);
    cap::Designer designer;
    cap::MicConv conv;
    std::array<cap::Electronics, 2> elec;
    std::array<cap::v1::Saturator, 2> sat1;
    int elMic = -1, elEngine = -1; float elKnob = -1.0f;
    cap::Settings applied; bool pending = false; int stepWait = 0;
    juce::AudioBuffer<float> wet;
    float power = 1.0f, powerStep = 0.0f, lvOut = 0.0f, lvIn = 0.0f, decay = 0.0f;
    struct Raw { std::atomic<float> *src, *corr, *mic, *amt, *pat, *dist, *ang, *prox, *cut, *out, *level, *sat, *power, *engine; } raw {};
    int program = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopCapsulaProcessor)
};
