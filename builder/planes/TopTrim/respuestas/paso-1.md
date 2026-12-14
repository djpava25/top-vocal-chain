# PRUEBA DEL BUILDER: respuesta simulada (la escribio Claude en un servidor de prueba, no Nemotron), paso 1: Procesador de audio

Aqui va el codigo.
<<<ARCHIVO: TopTrim/Source/TopTrimProcessor.h>>>
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

// TOP TRIM: utilidad de AnalogHM. Nivel, ancho estereo, fase y graves en mono.
class TopTrimProcessor : public juce::AudioProcessor
{
public:
    TopTrimProcessor();
    ~TopTrimProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Trim"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "TopTrim", createLayout() };

    // Medidores para la interfaz
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };
    std::atomic<float> correlation { 1.0f };

private:
    std::atomic<float>* gainParam = nullptr;
    std::atomic<float>* widthParam = nullptr;
    std::atomic<float>* monoLowParam = nullptr;
    std::atomic<float>* phaseLParam = nullptr;
    std::atomic<float>* phaseRParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;

    juce::SmoothedValue<float> gainSm, widthSm, bypassSm;
    juce::dsp::LinkwitzRileyFilter<float> lowPass, highPass;
    juce::AudioBuffer<float> dryBuffer, lowBuffer;
    float currentMonoFreq = -1.0f;
    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTrimProcessor)
};
<<<FIN>>>
<<<ARCHIVO: TopTrim/Source/TopTrimProcessor.cpp>>>
#include "TopTrimProcessor.h"
#include "TopTrimEditor.h"

TopTrimProcessor::TopTrimProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    gainParam    = apvts.getRawParameterValue ("gain");
    widthParam   = apvts.getRawParameterValue ("width");
    monoLowParam = apvts.getRawParameterValue ("monolow");
    phaseLParam  = apvts.getRawParameterValue ("phaseL");
    phaseRParam  = apvts.getRawParameterValue ("phaseR");
    bypassParam  = apvts.getRawParameterValue ("bypass");
}

juce::AudioProcessorValueTreeState::ParameterLayout TopTrimProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "gain", 1 }, "Ganancia",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "width", 1 }, "Ancho",
        juce::NormalisableRange<float> (0.0f, 200.0f, 1.0f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "monolow", 1 }, "Graves mono",
        juce::NormalisableRange<float> (0.0f, 300.0f, 1.0f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "phaseL", 1 }, "Fase L", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "phaseR", 1 }, "Fase R", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    return { p.begin(), p.end() };
}

bool TopTrimProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void TopTrimProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    const int ch = juce::jmax (1, getTotalNumOutputChannels());

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), (juce::uint32) ch };
    lowPass.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
    highPass.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
    lowPass.prepare (spec);
    highPass.prepare (spec);
    currentMonoFreq = -1.0f;

    dryBuffer.setSize (ch, juce::jmax (1, samplesPerBlock));
    lowBuffer.setSize (ch, juce::jmax (1, samplesPerBlock));

    gainSm.reset (sampleRate, 0.02);
    widthSm.reset (sampleRate, 0.02);
    bypassSm.reset (sampleRate, 0.02);
    gainSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (gainParam->load()));
    widthSm.setCurrentAndTargetValue (widthParam->load() / 100.0f);
    bypassSm.setCurrentAndTargetValue (bypassParam->load() > 0.5f ? 1.0f : 0.0f);
}

void TopTrimProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (buffer.getNumChannels(), getTotalNumOutputChannels());
    const int n = buffer.getNumSamples();
    if (numCh <= 0 || n <= 0)
        return;

    // Pico de entrada
    float inPk = 0.0f;
    for (int c = 0; c < numCh; ++c)
        inPk = juce::jmax (inPk, buffer.getMagnitude (c, 0, n));
    inPeak.store (inPk);

    // Copia seca para el bypass (si el host manda un bloque mas grande, no hay fundido seco)
    const bool canDry = dryBuffer.getNumChannels() >= numCh && dryBuffer.getNumSamples() >= n;
    if (canDry)
        for (int c = 0; c < numCh; ++c)
            dryBuffer.copyFrom (c, 0, buffer, c, 0, n);

    // 1) Fase
    if (phaseLParam->load() > 0.5f)
        buffer.applyGain (0, 0, n, -1.0f);
    if (numCh > 1 && phaseRParam->load() > 0.5f)
        buffer.applyGain (1, 0, n, -1.0f);

    const bool stereo = numCh > 1;

    // 2) Graves en mono
    const float monoFreq = monoLowParam->load();
    if (stereo && monoFreq >= 1.0f && lowBuffer.getNumSamples() >= n)
    {
        if (std::abs (monoFreq - currentMonoFreq) > 0.01f)
        {
            const float f = juce::jlimit (20.0f, (float) (sr * 0.45), monoFreq);
            lowPass.setCutoffFrequency (f);
            highPass.setCutoffFrequency (f);
            currentMonoFreq = monoFreq;
        }
        for (int c = 0; c < 2; ++c)
            lowBuffer.copyFrom (c, 0, buffer, c, 0, n);

        juce::dsp::AudioBlock<float> lowBlock (lowBuffer.getArrayOfWritePointers(), 2, (size_t) n);
        juce::dsp::AudioBlock<float> highBlock (buffer.getArrayOfWritePointers(), 2, (size_t) n);
        lowPass.process (juce::dsp::ProcessContextReplacing<float> (lowBlock));
        highPass.process (juce::dsp::ProcessContextReplacing<float> (highBlock));

        auto* l = buffer.getWritePointer (0);
        auto* r = buffer.getWritePointer (1);
        const auto* lo = lowBuffer.getReadPointer (0);
        const auto* ro = lowBuffer.getReadPointer (1);
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (lo[i] + ro[i]);
            l[i] += m;
            r[i] += m;
        }
    }
    else if (currentMonoFreq >= 0.0f)
    {
        lowPass.reset();
        highPass.reset();
        currentMonoFreq = -1.0f;
    }

    // 3) Ancho, 4) Ganancia, 5) Bypass
    gainSm.setTargetValue (juce::Decibels::decibelsToGain (gainParam->load()));
    widthSm.setTargetValue (widthParam->load() / 100.0f);
    bypassSm.setTargetValue (bypassParam->load() > 0.5f ? 1.0f : 0.0f);

    auto* l = buffer.getWritePointer (0);
    auto* r = stereo ? buffer.getWritePointer (1) : nullptr;
    double sLL = 0.0, sRR = 0.0, sLR = 0.0;
    float outPk = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        const float g = gainSm.getNextValue();
        const float w = widthSm.getNextValue();
        const float b = bypassSm.getNextValue();

        float L = l[i];
        float R = stereo ? r[i] : 0.0f;
        if (stereo)
        {
            const float mid = 0.5f * (L + R);
            const float side = 0.5f * (L - R) * w;
            L = mid + side;
            R = mid - side;
        }
        L *= g;
        R *= g;

        if (canDry)
        {
            L = L * (1.0f - b) + dryBuffer.getSample (0, i) * b;
            if (stereo)
                R = R * (1.0f - b) + dryBuffer.getSample (1, i) * b;
        }

        l[i] = L;
        outPk = juce::jmax (outPk, std::abs (L));
        if (stereo)
        {
            r[i] = R;
            outPk = juce::jmax (outPk, std::abs (R));
            sLL += (double) L * L;
            sRR += (double) R * R;
            sLR += (double) L * R;
        }
    }

    outPeak.store (outPk);
    if (stereo)
    {
        const double den = std::sqrt (sLL * sRR);
        correlation.store (den > 1.0e-12 ? (float) juce::jlimit (-1.0, 1.0, sLR / den) : 1.0f);
    }
    else
    {
        correlation.store (1.0f);
    }

    for (int c = numCh; c < buffer.getNumChannels(); ++c)
        buffer.clear (c, 0, n);
}

void TopTrimProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void TopTrimProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* TopTrimProcessor::createEditor()
{
    return new TopTrimEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TopTrimProcessor();
}
<<<FIN>>>
<<<ARCHIVO: CMakeLists.txt>>>
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

// TOP TRIM: utilidad de AnalogHM. Nivel, ancho estereo, fase y graves en mono.
class TopTrimProcessor : public juce::AudioProcessor
{
public:
    TopTrimProcessor();
    ~TopTrimProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Trim"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "TopTrim", createLayout() };

    // Medidores para la interfaz
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };
    std::atomic<float> correlation { 1.0f };

private:
    std::atomic<float>* gainParam = nullptr;
    std::atomic<float>* widthParam = nullptr;
    std::atomic<float>* monoLowParam = nullptr;
    std::atomic<float>* phaseLParam = nullptr;
    std::atomic<float>* phaseRParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;

    juce::SmoothedValue<float> gainSm, widthSm, bypassSm;
    juce::dsp::LinkwitzRileyFilter<float> lowPass, highPass;
    juce::AudioBuffer<float> dryBuffer, lowBuffer;
    float currentMonoFreq = -1.0f;
    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTrimProcessor)
};
<<<FIN>>>

