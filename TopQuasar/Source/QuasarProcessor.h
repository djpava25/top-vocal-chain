// TOP QUASAR: procesador (parametros, presets, A/B y estado del proyecto)
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "QuasarChain.h"
#include "QuasarParams.h"
#include "QuasarPresets.h"

namespace qz
{
// copia de la salida para el analizador (escribe el audio, lee la ventana)
struct Tap
{
    static constexpr int size = 8192;
    std::array<std::atomic<float>, size> buf {};
    std::atomic<int> write { 0 };
    void push (const float* L, const float* R, int n) noexcept
    {
        int w = write.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
        {
            buf[(size_t) w].store (R != nullptr ? 0.5f * (L[i] + R[i]) : L[i], std::memory_order_relaxed);
            w = (w + 1) & (size - 1);
        }
        write.store (w, std::memory_order_release);
    }
    void read (float* out, int n) const noexcept
    {
        const int w = write.load (std::memory_order_acquire);
        for (int i = 0; i < n; ++i) out[i] = buf[(size_t) ((w - n + i + size) & (size - 1))].load (std::memory_order_relaxed);
    }
};

class Processor : public juce::AudioProcessor, private juce::Timer
{
public:
    Processor();
    ~Processor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Quasar"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return presetName; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    float value (const char* id) const;                 // valor real del parametro
    void setValue (const juce::String& id, float v);    // desde la ventana
    Params readParams() const noexcept;

    // presets
    const std::vector<Preset>& presets() const noexcept { return factory; }
    void applyPreset (int index);
    void applyFxCombo (int index);
    static juce::File userFolder();
    bool saveUserPreset (const juce::File&);
    bool loadUserPreset (const juce::File&);
    juce::String presetName { "Voz natural" };
    int presetIndex = 0;

    // comparar A / B
    void switchSlot (int newSlot);
    int slot() const noexcept { return currentSlot; }

    // para la ventana
    Chain chain;
    Tap tap;
    double sampleRateNow() const noexcept { return sr.load(); }
    double bpmNow() const noexcept { return bpm.load(); }
    bool directNow() const noexcept { return value ("direct") > 0.5f; }

    std::atomic<int> uiStage { 0 };
    std::atomic<float> uiScale { 1.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;
    void restoreParams (const juce::ValueTree&);

    std::vector<Preset> factory;
    std::atomic<double> sr { 48000.0 }, bpm { 120.0 };
    std::atomic<bool> prepared { false };
    juce::ValueTree slots[2];
    int currentSlot = 0;

    // punteros a los parametros (el hilo de audio no busca por texto)
    struct Raw;
    std::unique_ptr<Raw> raw;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
} // namespace qz
