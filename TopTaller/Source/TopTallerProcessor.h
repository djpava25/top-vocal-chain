#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "TallerDsp.h"
#include "UI/CacheEstatica.h"

// TOP TALLER: preamp de valvula + compresor FET + EQ de 2 bandas con piezas que se cambian por dentro
// (valvula, trafo, transistor y resistencias). Motor a 4x en doble precision. Diseno, nombre y panel propios de AnalogHM.
class TopTallerProcessor : public juce::AudioProcessor
{
    ahm::CacheEstatica::Uso usoImagenes;   // primero: al borrar el ultimo plugin vacia las imagenes static
public:
    TopTallerProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Taller"; }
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
    static juce::StringArray tubeNames() { return { "12AX7", "ECC83", "5751" }; }
    static juce::StringArray coreNames() { return { juce::String::fromUTF8 ("NÍQUEL"), "ACERO", "HIERRO" }; }
    static juce::StringArray fetNames() { return { "SUAVE", juce::String::fromUTF8 ("CLÁSICO"), "DURO" }; }
    static juce::StringArray resNames() { return { juce::String::fromUTF8 ("PELÍCULA METÁLICA"), juce::String::fromUTF8 ("PELÍCULA DE CARBÓN"), juce::String::fromUTF8 ("CARBÓN COMPRIMIDO") }; }
    ttl::Settings settings() const;
    bool compOn() const { return apvts.getRawParameterValue ("comp")->load() > 0.5f; }
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> grDb { 0.0f }, glow { 0.0f }, outPeak { 0.0f };   // aguja, brillo de la valvula, salida
    std::atomic<bool> insideView { false };                               // la vista "por dentro" queda guardada con el proyecto
    ttl::Engine& engine() { return eng; }
private:
    juce::dsp::Oversampling<float> os { 2 };
    ttl::Engine eng;
    juce::AudioBuffer<float> dry;
    std::array<std::vector<float>, 2> delay;
    int delayPos = 0, latency = 0, maxBlock = 0;
    bool prepared = false;
    juce::SmoothedValue<float> mixSm;
    float grHold = 0, glowSm = 0, peakHold = 0;
    int currentProgram = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTallerProcessor)
};
