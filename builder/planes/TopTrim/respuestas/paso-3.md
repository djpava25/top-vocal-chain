# Respuesta de Nemotron, paso 3: Arreglos del procesador (revision de Claude)

<<<ARCHIVO: TopTrim/Source/TopTrimProcessor.h>>>
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>

class TopTrimProcessor : public juce::AudioProcessor
{
public:
    TopTrimProcessor();
    ~TopTrimProcessor() override;

    // AudioProcessor overrides
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Trim"; }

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

    // Parameter layout
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Public APVTS
    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "TopTrim", createLayout() };

    // Meters for the editor
    std::atomic<float> inPeak  { 0.0f };
    std::atomic<float> outPeak { 0.0f };
    std::atomic<float> correlation { 1.0f };

private:
    // Smoothed parameters
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> widthSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassSmooth;

    // Mono-low filters (Linkwitz-Riley 4th order = two 2nd order sections)
    juce::dsp::LinkwitzRileyFilter<float> lowpassL, highpassL;
    juce::dsp::LinkwitzRileyFilter<float> lowpassR, highpassR;
    double currentMonoLowFreq = 0.0;
    bool monoLowEnabled = false;
    bool monoLowWasEnabled = false;
    double sampleRate = 44100.0;

    // Dry buffer for bypass crossfade
    juce::AudioBuffer<float> dryBuffer;

    // Raw parameter pointers
    std::atomic<float>* gainParam = nullptr;
    std::atomic<float>* widthParam = nullptr;
    std::atomic<float>* monoLowParam = nullptr;
    std::atomic<float>* phaseLParam = nullptr;
    std::atomic<float>* phaseRParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTrimProcessor)
};

<<<FIN>>>
<<<ARCHIVO: TopTrim/Source/TopTrimProcessor.cpp>>>
#include "TopTrimProcessor.h"
#include "TopTrimEditor.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

TopTrimProcessor::TopTrimProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      gainSmooth  (0.0f),
      widthSmooth (1.0f),
      bypassSmooth(0.0f)
{
    // Smoothing time 20 ms
    gainSmooth.reset  (44100, 0.02);
    widthSmooth.reset (44100, 0.02);
    bypassSmooth.reset(44100, 0.02);

    // Cache raw parameter pointers
    gainParam    = apvts.getRawParameterValue ("gain");
    widthParam   = apvts.getRawParameterValue ("width");
    monoLowParam = apvts.getRawParameterValue ("monolow");
    phaseLParam  = apvts.getRawParameterValue ("phaseL");
    phaseRParam  = apvts.getRawParameterValue ("phaseR");
    bypassParam  = apvts.getRawParameterValue ("bypass");
}

TopTrimProcessor::~TopTrimProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout TopTrimProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    // Gain: -24 to +24 dB, step 0.1, default 0
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "gain", 1 },
        "Ganancia", NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    // Width: 0 to 200 %, step 1, default 100
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "width", 1 },
        "Ancho", NormalisableRange<float> (0.0f, 200.0f, 1.0f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    // MonoLow: 0 to 300 Hz, step 1, default 0 (0 = off)
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "monolow", 1 },
        "Graves mono", NormalisableRange<float> (0.0f, 300.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("Hz")));

    // Phase L
    params.push_back (std::make_unique<AudioParameterBool> (ParameterID { "phaseL", 1 },
        "Fase L", false));

    // Phase R
    params.push_back (std::make_unique<AudioParameterBool> (ParameterID { "phaseR", 1 },
        "Fase R", false));

    // Bypass
    params.push_back (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 },
        "Bypass", false));

    return { params.begin(), params.end() };
}

bool TopTrimProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Only support mono-mono and stereo-stereo
    const auto inSet  = layouts.getChannelSet (true, 0);
    const auto outSet = layouts.getChannelSet (false, 0);
    return (inSet == outSet) && (inSet == juce::AudioChannelSet::mono() || inSet == juce::AudioChannelSet::stereo());
}

void TopTrimProcessor::prepareToPlay (double sampleRate_, int samplesPerBlock)
{
    sampleRate = sampleRate_;

    gainSmooth.reset  (sampleRate, 0.02);
    widthSmooth.reset (sampleRate, 0.02);
    bypassSmooth.reset(sampleRate, 0.02);

    // Prepare filters
    juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32> (samplesPerBlock), 2 };
    lowpassL.prepare  (spec);
    highpassL.prepare (spec);
    lowpassR.prepare  (spec);
    highpassR.prepare (spec);

    // Set filter types: lowpass for lowpass, highpass for highpass
    lowpassL.setType  (juce::dsp::LinkwitzRileyFilterType::lowpass);
    lowpassR.setType  (juce::dsp::LinkwitzRileyFilterType::lowpass);
    highpassL.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
    highpassR.setType (juce::dsp::LinkwitzRileyFilterType::highpass);

    // Reset filters
    lowpassL.reset();
    highpassL.reset();
    lowpassR.reset();
    highpassR.reset();

    // Allocate dry buffer for bypass crossfade (minimum 2 channels for stereo)
    const int numOutChannels = juce::jmax (2, getTotalNumOutputChannels());
    dryBuffer.setSize (numOutChannels, samplesPerBlock);
}

void TopTrimProcessor::releaseResources()
{
    dryBuffer.setSize (0, 0);
}

void TopTrimProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();

    // Read parameters via cached pointers
    const float gainDb   = gainParam->load();
    const float widthPct = widthParam->load();
    const float monoLow  = monoLowParam->load();
    const bool  phaseL   = phaseLParam->load();
    const bool  phaseR   = phaseRParam->load();
    const bool  bypass   = bypassParam->load();

    // Update smoothed values
    gainSmooth.setTargetValue   (juce::Decibels::decibelsToGain (gainDb));
    widthSmooth.setTargetValue  (widthPct / 100.0f);
    bypassSmooth.setTargetValue (bypass ? 1.0f : 0.0f);

    // Update mono-low filters if frequency changed
    if (monoLow != currentMonoLowFreq)
    {
        currentMonoLowFreq = monoLow;
        monoLowEnabled = (monoLow > 0.0f);
        if (monoLowEnabled)
        {
            // Limit frequency to valid range
            const float limitedFreq = juce::jlimit (20.0f, static_cast<float> (sampleRate * 0.45), monoLow);
            lowpassL.setCutoffFrequency  (limitedFreq);
            highpassL.setCutoffFrequency (limitedFreq);
            lowpassR.setCutoffFrequency  (limitedFreq);
            highpassR.setCutoffFrequency (limitedFreq);
        }

        // Reset filters when enabling/disabling mono-low
        if (monoLowEnabled != monoLowWasEnabled)
        {
            lowpassL.reset();
            highpassL.reset();
            lowpassR.reset();
            highpassR.reset();
            monoLowWasEnabled = monoLowEnabled;
        }
    }

    // Store dry signal for bypass crossfade (channel by channel, no allocation)
    const int dryChannels = dryBuffer.getNumChannels();
    const int copyChannels = juce::jmin (numChannels, dryChannels);
    if (dryBuffer.getNumSamples() >= numSamples)
    {
        for (int ch = 0; ch < copyChannels; ++ch)
            dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);
    }

    // Input peak meter
    float inPeakVal = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
        inPeakVal = juce::jmax (inPeakVal, buffer.getMagnitude (ch, 0, numSamples));
    inPeak.store (inPeakVal);

    // Process
    float* chL = buffer.getWritePointer (0);
    float* chR = (numChannels > 1) ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        float l = chL[i];
        float r = (chR) ? chR[i] : 0.0f;

        // Phase inversion
        if (phaseL) l = -l;
        if (phaseR) r = -r;

        // Mono low
        if (monoLowEnabled && chR)
        {
            // Process left
            float lowL  = lowpassL.processSample (0, l);
            float highL = highpassL.processSample (0, l);
            // Process right
            float lowR  = lowpassR.processSample (1, r);
            float highR = highpassR.processSample (1, r);

            // Mono the low part
            float monoLowSum = (lowL + lowR) * 0.5f;
            l = monoLowSum + highL;
            r = monoLowSum + highR;
        }

        // Width (mid/side) - only stereo
        if (chR)
        {
            const float width = widthSmooth.getNextValue();
            float mid  = (l + r) * 0.5f;
            float side = (l - r) * 0.5f * width;
            l = mid + side;
            r = mid - side;
        }

        // Gain
        const float gain = gainSmooth.getNextValue();
        l *= gain;
        if (chR) r *= gain;

        // Bypass crossfade per sample
        const float bypassMix = bypassSmooth.getNextValue();
        if (bypassMix > 0.0f && dryBuffer.getNumSamples() >= numSamples)
        {
            const float wetMix = 1.0f - bypassMix;
            const float dryL = dryBuffer.getReadPointer (0)[i];
            l = l * wetMix + dryL * bypassMix;
            if (chR && dryChannels > 1)
            {
                const float dryR = dryBuffer.getReadPointer (1)[i];
                r = r * wetMix + dryR * bypassMix;
            }
        }

        // Write back
        chL[i] = l;
        if (chR) chR[i] = r;
    }

    // Output peak meter
    float outPeakVal = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
        outPeakVal = juce::jmax (outPeakVal, buffer.getMagnitude (ch, 0, numSamples));
    outPeak.store (outPeakVal);

    // Correlation meter (stereo only) - accumulate in double
    if (numChannels == 2)
    {
        double sumL = 0.0, sumR = 0.0, sumLR = 0.0, sumL2 = 0.0, sumR2 = 0.0;
        const float* l = buffer.getReadPointer (0);
        const float* r = buffer.getReadPointer (1);
        for (int i = 0; i < numSamples; ++i)
        {
            sumL  += l[i];
            sumR  += r[i];
            sumLR += static_cast<double> (l[i]) * r[i];
            sumL2 += static_cast<double> (l[i]) * l[i];
            sumR2 += static_cast<double> (r[i]) * r[i];
        }
        const double meanL = sumL / numSamples;
        const double meanR = sumR / numSamples;
        const double cov   = (sumLR / numSamples) - meanL * meanR;
        const double varL  = (sumL2 / numSamples) - meanL * meanL;
        const double varR  = (sumR2 / numSamples) - meanR * meanR;
        const double denom = std::sqrt (varL * varR);
        float corr = (denom > 0.0) ? static_cast<float> (cov / denom) : 1.0f;
        corr = juce::jlimit (-1.0f, 1.0f, corr);
        correlation.store (corr);
    }
    else
    {
        correlation.store (1.0f);
    }
}

juce::AudioProcessorEditor* TopTrimProcessor::createEditor()
{
    return new TopTrimEditor (*this);
}

void TopTrimProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void TopTrimProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TopTrimProcessor();
}

<<<FIN>>>
