#include "TopMesaProcessor.h"
#include "TopMesaEditor.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <algorithm>

//------------------------------------------------------------------
// Layout de parametros
//------------------------------------------------------------------
juce::AudioProcessorValueTreeState::ParameterLayout TopMesaProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto attrDB  = juce::AudioParameterFloatAttributes().withLabel ("dB");
    auto attrHz  = juce::AudioParameterFloatAttributes().withLabel ("Hz");
    auto attrQ   = juce::AudioParameterFloatAttributes().withLabel ("Q");

    // Entrada
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "input", 1 }, "Entrada",
        juce::NormalisableRange<float> (-20.0f, 20.0f, 0.1f), 0.0f, attrDB));

    // Filtro paso alto
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "hpfOn", 1 }, "Filtro IN", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "hpfFreq", 1 }, "Filtro frec",
        juce::NormalisableRange<float> (20.0f, 500.0f, 1.0f).setSkewForCentre (100.0f), 80.0f, attrHz));

    // EQ global
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "eqOn", 1 }, "EQ IN", true));

    // Graves
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "loGain", 1 }, "Graves ganancia",
        juce::NormalisableRange<float> (-10.0f, 10.0f, 0.1f), 0.0f, attrDB));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "loFreq", 1 }, "Graves frec",
        juce::NormalisableRange<float> (40.0f, 800.0f, 1.0f).setSkewForCentre (180.0f), 120.0f, attrHz));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "loBell", 1 }, "Graves campana", false));

    // Medios
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "midGain", 1 }, "Medios ganancia",
        juce::NormalisableRange<float> (-10.0f, 10.0f, 0.1f), 0.0f, attrDB));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "midFreq", 1 }, "Medios frec",
        juce::NormalisableRange<float> (400.0f, 8000.0f, 1.0f).setSkewForCentre (1800.0f), 1500.0f, attrHz));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "midQ", 1 }, "Medios ancho",
        juce::NormalisableRange<float> (0.4f, 4.0f, 0.01f).setSkewForCentre (1.0f), 0.9f, attrQ));

    // Agudos
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "hiGain", 1 }, "Agudos ganancia",
        juce::NormalisableRange<float> (-10.0f, 10.0f, 0.1f), 0.0f, attrDB));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "hiFreq", 1 }, "Agudos frec",
        juce::NormalisableRange<float> (800.0f, 15000.0f, 1.0f).setSkewForCentre (4000.0f), 8000.0f, attrHz));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "hiBell", 1 }, "Agudos campana", false));

    return { params.begin(), params.end() };
}

//------------------------------------------------------------------
// Constructor / Destructor
//------------------------------------------------------------------
TopMesaProcessor::TopMesaProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      smInputGain  (20.0), // ms
      smHpfFreq    (30.0),
      smLoFreq     (30.0),
      smMidFreq    (30.0),
      smHiFreq     (30.0),
      smLoGain     (30.0),
      smMidGain    (30.0),
      smHiGain     (30.0),
      smMidQ       (30.0),
      smHpfMix     (20.0)
{
    // Captura punteros atomicos
    paramInput   = apvts.getRawParameterValue ("input");
    paramHpfOn   = apvts.getRawParameterValue ("hpfOn");
    paramHpfFreq = apvts.getRawParameterValue ("hpfFreq");
    paramEqOn    = apvts.getRawParameterValue ("eqOn");
    paramLoGain  = apvts.getRawParameterValue ("loGain");
    paramLoFreq  = apvts.getRawParameterValue ("loFreq");
    paramLoBell  = apvts.getRawParameterValue ("loBell");
    paramMidGain = apvts.getRawParameterValue ("midGain");
    paramMidFreq = apvts.getRawParameterValue ("midFreq");
    paramMidQ    = apvts.getRawParameterValue ("midQ");
    paramHiGain  = apvts.getRawParameterValue ("hiGain");
    paramHiFreq  = apvts.getRawParameterValue ("hiFreq");
    paramHiBell  = apvts.getRawParameterValue ("hiBell");
}

TopMesaProcessor::~TopMesaProcessor() = default;

//------------------------------------------------------------------
// Preparacion
//------------------------------------------------------------------
void TopMesaProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    sampleRate = sr;

    // Filtros
    for (auto& f : hpfFilters)  f.prepare ({ sr, (juce::uint32) samplesPerBlock, 2 });
    for (auto& f : loFilters)   f.prepare ({ sr, (juce::uint32) samplesPerBlock, 2 });
    for (auto& f : midFilters)  f.prepare ({ sr, (juce::uint32) samplesPerBlock, 2 });
    for (auto& f : hiFilters)   f.prepare ({ sr, (juce::uint32) samplesPerBlock, 2 });

    // Suavizadores
    smInputGain .reset (sr, 0.02);
    smHpfFreq   .reset (sr, 0.03);
    smLoFreq    .reset (sr, 0.03);
    smMidFreq   .reset (sr, 0.03);
    smHiFreq    .reset (sr, 0.03);
    smLoGain    .reset (sr, 0.03);
    smMidGain   .reset (sr, 0.03);
    smHiGain    .reset (sr, 0.03);
    smMidQ      .reset (sr, 0.03);
    smHpfMix    .reset (sr, 0.02);

    // Valores iniciales
    const float inDb   = paramInput   ? paramInput  ->load() : 0.0f;
    const float hpfF   = paramHpfFreq ? paramHpfFreq->load() : 80.0f;
    const float loF    = paramLoFreq  ? paramLoFreq ->load() : 120.0f;
    const float midF   = paramMidFreq ? paramMidFreq->load() : 1500.0f;
    const float hiF    = paramHiFreq  ? paramHiFreq ->load() : 8000.0f;
    const float loG    = paramLoGain  ? paramLoGain ->load() : 0.0f;
    const float midG   = paramMidGain ? paramMidGain->load() : 0.0f;
    const float hiG    = paramHiGain  ? paramHiGain ->load() : 0.0f;
    const float midQv  = paramMidQ    ? paramMidQ   ->load() : 0.9f;

    smInputGain .setCurrentAndTargetValue (juce::Decibels::decibelsToGain (inDb));
    smHpfFreq   .setCurrentAndTargetValue (hpfF);
    smLoFreq    .setCurrentAndTargetValue (loF);
    smMidFreq   .setCurrentAndTargetValue (midF);
    smHiFreq    .setCurrentAndTargetValue (hiF);
    smLoGain    .setCurrentAndTargetValue (loG);
    smMidGain   .setCurrentAndTargetValue (midG);
    smHiGain    .setCurrentAndTargetValue (hiG);
    smMidQ      .setCurrentAndTargetValue (midQv);
    smHpfMix    .setCurrentAndTargetValue (0.0f);

    // Sobremuestreo 2x
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampling->initProcessing ((size_t) samplesPerBlock);
    setLatencySamples (juce::roundToInt (oversampling->getLatencyInSamples()));

    // Bloqueador DC
    for (auto& dcb : dcBlockers) dcb.prepare (sr);

    updateCoefficients();
}

void TopMesaProcessor::releaseResources()
{
    oversampling.reset();
}

//------------------------------------------------------------------
// Actualizacion de coeficientes (fuera de processBlock)
//------------------------------------------------------------------
void TopMesaProcessor::updateCoefficients()
{
    const float sr = float (sampleRate);
    const float nyq = sr * 0.45f;

    auto clampF = [&] (float f) { return juce::jlimit (20.0f, nyq, f); };

    // HPF 12 dB/oct (Q = 0.707)
    {
        float f = clampF (smHpfFreq.getTargetValue());
        auto c = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass (sr, f, 0.707f);
        for (auto& filt : hpfFilters) filt.coefficients = c;
    }

    // Graves
    {
        float f = clampF (smLoFreq.getTargetValue());
        float g = juce::Decibels::decibelsToGain (smLoGain.getTargetValue());
        bool bell = paramLoBell ? paramLoBell->load() > 0.5f : false;
        Coeffs c;
        if (bell)
            c = juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter (sr, f, 0.8f, g);
        else
            c = juce::dsp::IIR::ArrayCoefficients<float>::makeLowShelf (sr, f, 0.6f, g);
        for (auto& filt : loFilters) filt.coefficients = c;
    }

    // Medios (siempre campana)
    {
        float f = clampF (smMidFreq.getTargetValue());
        float g = juce::Decibels::decibelsToGain (smMidGain.getTargetValue());
        float q = smMidQ.getTargetValue();
        auto c = juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter (sr, f, q, g);
        for (auto& filt : midFilters) filt.coefficients = c;
    }

    // Agudos
    {
        float f = clampF (smHiFreq.getTargetValue());
        float g = juce::Decibels::decibelsToGain (smHiGain.getTargetValue());
        bool bell = paramHiBell ? paramHiBell->load() > 0.5f : false;
        Coeffs c;
        if (bell)
            c = juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter (sr, f, 0.8f, g);
        else
            c = juce::dsp::IIR::ArrayCoefficients<float>::makeHighShelf (sr, f, 0.6f, g);
        for (auto& filt : hiFilters) filt.coefficients = c;
    }
}

//------------------------------------------------------------------
// Curva de saturacion asimetrica
//------------------------------------------------------------------
float TopMesaProcessor::saturate (float x)
{
    constexpr float H = 2.0f;
    constexpr float b = 0.08f;
    const float t0 = std::tanh (b);
    const float denom = 1.0f - t0 * t0;
    float u = x / H;
    float y = (std::tanh (u + b) - t0) / denom;
    return H * y;
}

//------------------------------------------------------------------
// Procesamiento principal
//------------------------------------------------------------------
void TopMesaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();

    // Medidor de entrada (pico lineal del bloque, mayor de los canales)
    float inPk = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
        inPk = juce::jmax (inPk, buffer.getMagnitude (ch, 0, numSamples));
    inPeak.store (inPk);

    // Objetivos de suavizado (cada 32 muestras)
    constexpr int chunkSize = 32;
    const float inDbTarget   = paramInput   ? paramInput  ->load() : 0.0f;
    const float hpfFreqTarget = paramHpfFreq ? paramHpfFreq->load() : 80.0f;
    const float loFreqTarget  = paramLoFreq  ? paramLoFreq ->load() : 120.0f;
    const float midFreqTarget = paramMidFreq ? paramMidFreq->load() : 1500.0f;
    const float hiFreqTarget  = paramHiFreq  ? paramHiFreq ->load() : 8000.0f;
    const float loGainTarget  = paramLoGain  ? paramLoGain ->load() : 0.0f;
    const float midGainTarget = paramMidGain ? paramMidGain->load() : 0.0f;
    const float hiGainTarget  = paramHiGain  ? paramHiGain ->load() : 0.0f;
    const float midQTarget    = paramMidQ    ? paramMidQ   ->load() : 0.9f;
    const bool  eqOn          = paramEqOn    ? paramEqOn   ->load() > 0.5f : true;
    const bool  hpfOn         = paramHpfOn   ? paramHpfOn  ->load() > 0.5f : false;

    // EQ IN apagado -> ganancias a 0 dB
    const float loGainEff  = eqOn ? loGainTarget  : 0.0f;
    const float midGainEff = eqOn ? midGainTarget : 0.0f;
    const float hiGainEff  = eqOn ? hiGainTarget  : 0.0f;

    smInputGain .setTargetValue (juce::Decibels::decibelsToGain (inDbTarget));
    smHpfFreq   .setTargetValue (hpfFreqTarget);
    smLoFreq    .setTargetValue (loFreqTarget);
    smMidFreq   .setTargetValue (midFreqTarget);
    smHiFreq    .setTargetValue (hiFreqTarget);
    smLoGain    .setTargetValue (loGainEff);
    smMidGain   .setTargetValue (midGainEff);
    smHiGain    .setTargetValue (hiGainEff);
    smMidQ      .setTargetValue (midQTarget);
    smHpfMix    .setTargetValue (hpfOn ? 1.0f : 0.0f);

    // Procesamiento por tramos para suavizado
    for (int base = 0; base < numSamples; base += chunkSize)
    {
        const int len = juce::jmin (chunkSize, numSamples - base);

        // Avanzar suavizadores
        smInputGain .skip (len);
        smHpfFreq   .skip (len);
        smLoFreq    .skip (len);
        smMidFreq   .skip (len);
        smHiFreq    .skip (len);
        smLoGain    .skip (len);
        smMidGain   .skip (len);
        smHiGain    .skip (len);
        smMidQ      .skip (len);
        smHpfMix    .skip (len);

        // Recalcular coeficientes al inicio de cada tramo
        updateCoefficients();

        // Procesar muestra a muestra dentro del tramo
        for (int i = 0; i < len; ++i)
        {
            const int idx = base + i;

            // Ganancia de entrada (multiplicativa)
            const float gIn = smInputGain.getNextValue();

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float x = buffer.getSample (ch, idx) * gIn;

                // HPF con mezcla suave
                float hpfOut = hpfFilters[ch].processSample (x);
                float mix = smHpfMix.getNextValue();
                x = x + mix * (hpfOut - x);

                // EQ
                x = loFilters [ch].processSample (x);
                x = midFilters[ch].processSample (x);
                x = hiFilters [ch].processSample (x);

                buffer.setSample (ch, idx, x);
            }
        }
    }

    // Medidor pre-saturacion
    float satPk = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
        satPk = juce::jmax (satPk, buffer.getMagnitude (ch, 0, numSamples));
    satPeak.store (satPk);

    // Sobremuestreo + saturacion + bloqueador DC
    auto block = juce::dsp::AudioBlock<float> (buffer);
    auto upBlock = oversampling->processSamplesUp (block);

    const int upChannels = upBlock.getNumChannels();
    const int upSamples  = upBlock.getNumSamples();

    for (int ch = 0; ch < upChannels; ++ch)
    {
        float* chData = upBlock.getChannelPointer (ch);
        for (int i = 0; i < upSamples; ++i)
        {
            float x = chData[i];
            x = saturate (x);
            x = dcBlockers[ch].process (x);
            chData[i] = x;
        }
    }

    oversampling->processSamplesDown (block);

    // Medidor de salida
    float outPk = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
        outPk = juce::jmax (outPk, buffer.getMagnitude (ch, 0, numSamples));
    outPeak.store (outPk);

    // Limpiar canales de salida sobrantes (si los hay)
    for (int ch = numChannels; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);
}

//------------------------------------------------------------------
// Estado
//------------------------------------------------------------------
void TopMesaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto xml = apvts.copyState().createXml();
    copyXmlToBinary (*xml, destData);
}

void TopMesaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//------------------------------------------------------------------
// Buses
//------------------------------------------------------------------
bool TopMesaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getChannelSet (true,  0);
    const auto& out = layouts.getChannelSet (false, 0);
    return (in == out) && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

//------------------------------------------------------------------
// Editor
//------------------------------------------------------------------
juce::AudioProcessorEditor* TopMesaProcessor::createEditor()
{
    return new TopMesaEditor (*this);
}

//------------------------------------------------------------------
// Factory
//------------------------------------------------------------------
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TopMesaProcessor();
}
