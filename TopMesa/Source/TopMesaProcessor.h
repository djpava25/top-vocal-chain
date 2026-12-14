#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <array>
#include <memory>

class TopMesaProcessor : public juce::AudioProcessor
{
public:
    TopMesaProcessor();
    ~TopMesaProcessor() override;

    // AudioProcessor
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Mesa"; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    // Parametros
    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "TopMesa", createLayout() };
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Medidores para la interfaz
    std::atomic<float> inPeak  { 0.0f };
    std::atomic<float> satPeak { 0.0f };
    std::atomic<float> outPeak { 0.0f };

private:
    // Punteros a parametros atomicos (sin busquedas de texto en processBlock)
    std::atomic<float>* paramInput   = nullptr;
    std::atomic<float>* paramHpfOn   = nullptr;
    std::atomic<float>* paramHpfFreq = nullptr;
    std::atomic<float>* paramEqOn    = nullptr;
    std::atomic<float>* paramLoGain  = nullptr;
    std::atomic<float>* paramLoFreq  = nullptr;
    std::atomic<float>* paramLoBell  = nullptr;
    std::atomic<float>* paramMidGain = nullptr;
    std::atomic<float>* paramMidFreq = nullptr;
    std::atomic<float>* paramMidQ    = nullptr;
    std::atomic<float>* paramHiGain  = nullptr;
    std::atomic<float>* paramHiFreq  = nullptr;
    std::atomic<float>* paramHiBell  = nullptr;

    // Frecuencia de muestreo
    double sampleRate = 44100.0;
    int maxBlock = 512; // tamano maximo de bloque para sobremuestreo

    // Filtros: un array de 2 por banda (L y R)
    using Filter = juce::dsp::IIR::Filter<float>;

    std::array<Filter, 2> hpfFilters;
    std::array<Filter, 2> loFilters;
    std::array<Filter, 2> midFilters;
    std::array<Filter, 2> hiFilters;

    // Suavizadores (30 ms para EQ, 20 ms para entrada y HPF mix)
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smInputGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smHpfFreq;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smLoFreq;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smMidFreq;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smHiFreq;
    juce::SmoothedValue<float> smLoGain;
    juce::SmoothedValue<float> smMidGain;
    juce::SmoothedValue<float> smHiGain;
    juce::SmoothedValue<float> smMidQ;
    juce::SmoothedValue<float> smHpfMix; // 0 = bypass, 1 = filtrado

    // Sobremuestreo para saturacion
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;

    // Bloqueador DC (un polo a 5 Hz)
    struct DCBlocker
    {
        float x1 = 0.0f, y1 = 0.0f, r = 0.0f;
        void prepare (double sr) { r = 1.0f - float (2.0 * juce::MathConstants<double>::pi * 5.0 / sr); }
        void reset() { x1 = y1 = 0.0f; }
        float process (float x)
        {
            float y = x - x1 + r * y1;
            x1 = x;
            y1 = y;
            return y;
        }
    };
    std::array<DCBlocker, 2> dcBlockers;

    // Recalcula coeficientes con los valores actuales suavizados
    void updateCoefficients();

    // Curva de saturacion asimetrica
    static float saturate (float x);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopMesaProcessor)
};
