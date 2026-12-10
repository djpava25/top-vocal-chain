#include "TopCompProcessor.h"
#include "TopCompEditor.h"

using tvc::dbToGain;
using tvc::gainToDb;

const juce::StringArray& TopCompProcessor::selectNames() { static const juce::StringArray s { "Fixed", "Fix/Man", "Manual" }; return s; }
const juce::StringArray& TopCompProcessor::hpfNames()    { static const juce::StringArray s { "Off", "60 Hz", "120 Hz", "180 Hz", "250 Hz", "500 Hz" }; return s; }
const juce::StringArray& TopCompProcessor::modeNames()   { static const juce::StringArray s { "LR", "M", "S", "Delta" }; return s; }

namespace
{
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    const std::vector<Preset>& compPresets()
    {
        static const std::vector<Preset> p {
            { "Default", {} },
            { "Voz Suave (Fixed)", { { "thr", -6 }, { "ratio", 3 }, { "select", 0 }, { "gain", 4 }, { "hpf", 2 } } },
            { "Voz al Frente", { { "thr", -12 }, { "ratio", 4 }, { "select", 2 }, { "attack", 25 }, { "release", 40 }, { "gain", 7 }, { "hpf", 2 } } },
            { "Rap Agresivo", { { "thr", -16 }, { "ratio", 8 }, { "select", 2 }, { "attack", 10 }, { "release", 25 }, { "gain", 9 }, { "hpf", 3 } } },
            { "Bus de Bateria", { { "thr", -8 }, { "ratio", 4 }, { "select", 2 }, { "attack", 55 }, { "release", 30 }, { "gain", 5 }, { "hpf", 1 }, { "mix", 70 } } },
            { "Compresion Paralela", { { "thr", -20 }, { "ratio", 10 }, { "select", 2 }, { "attack", 5 }, { "release", 35 }, { "gain", 10 }, { "mix", 40 } } },
            { "Bajo Gordo", { { "thr", -8 }, { "ratio", 4 }, { "select", 1 }, { "release", 55 }, { "gain", 6 } } },
            { "Pegamento Mix (M/S)", { { "thr", -2 }, { "ratio", 2 }, { "select", 0 }, { "gain", 2 }, { "hpf", 3 }, { "mode", 1 } } },
        };
        return p;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout TopCompProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto addF = [&ps] (const char* id, const char* name, NormalisableRange<float> r, float def, String unit, int dec)
    {
        auto toText = [unit, dec] (float v, int) { return String (v, dec) + (unit.isNotEmpty() ? " " + unit : String()); };
        auto fromText = [] (const String& t) { return t.retainCharacters ("-0123456789.").getFloatValue(); };
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                          AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction (toText).withValueFromStringFunction (fromText)));
    };
    auto addB = [&ps] (const char* id, const char* name, bool def) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto addC = [&ps] (const char* id, const char* name, const StringArray& c, int def) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, c, def)); };

    addB ("power", "In", true);
    addF ("gain", "Gain", { -20.0f, 30.0f, 0.1f }, 0.0f, "dB", 1);
    NormalisableRange<float> ratio (2.0f, 10.0f, 0.01f); ratio.setSkewForCentre (4.0f);
    addF ("ratio", "Ratio", ratio, 2.0f, ":1", 1);
    // el extremo izquierdo (por encima de 0.5) apaga el threshold: queda solo el color
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "thr", 1 }, "Threshold", NormalisableRange<float> { -40.0f, 1.0f, 0.1f }, 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return v > 0.5f ? String ("off") : String (v, 1) + " dB"; })
            .withValueFromStringFunction ([] (const String& t) { return t.containsIgnoreCase ("off") ? 1.0f : t.retainCharacters ("-0123456789.").getFloatValue(); })));
    addF ("mix", "Dry/Wet", { 0.0f, 100.0f, 0.1f }, 100.0f, "%", 0);
    addF ("attack", "Attack", { 0.0f, 100.0f, 0.1f }, 30.0f, "%", 0);
    addF ("release", "Release", { 0.0f, 100.0f, 0.1f }, 40.0f, "%", 0);
    addC ("select", "Attack/Release Select", selectNames(), 0);
    addC ("hpf", "Sidechain HPF", hpfNames(), 0);
    addC ("mode", "Modo (LR / M / S / Delta)", modeNames(), 0);
    addF ("color", "Color (armonicos)", { 0.0f, 200.0f, 0.1f }, 100.0f, "%", 0);
    addC ("meter", "VU (Input / Compression / Output)", { "Input", "Compression", "Output" }, 1);
    return { ps.begin(), ps.end() };
}

TopCompProcessor::TopCompProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopBlueComp", createLayout())
{
}

bool TopCompProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet(), in = l.getMainInputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) && in == out;
}

void TopCompProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate; osr = sr * 2.0;
    maxBlock = std::max (32, samplesPerBlock);
    oversampling.reset();
    oversampling.initProcessing ((size_t) maxBlock);
    dryLatency = (int) std::round (oversampling.getLatencyInSamples());
    setLatencySamples (dryLatency);
    for (auto& r : dryRing) r.assign ((size_t) dryLatency + 1, 0.0f);
    dryPos = 0;
    dryBuf.setSize (2, maxBlock);
    comp.prepare (osr);
    lastHpf = -1;
    for (int c = 0; c < 2; ++c) { scHp[c].reset(); dcX[c] = dcY[c] = 0.0f; }
    inPeak = outPeak = 0.0f;
    gainSm.reset (osr, 0.03); gainSm.setCurrentAndTargetValue (dbToGain (p ("gain")));
    mixSm.reset (sr, 0.03);   mixSm.setCurrentAndTargetValue (p ("mix") * 0.01f);
    powerSm.reset (sr, 0.02); powerSm.setCurrentAndTargetValue (on ("power") ? 1.0f : 0.0f);
}

void TopCompProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int chans = std::min (2, buffer.getNumChannels());
    for (int c = chans; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (n == 0 || chans == 0) return;

    dryBuf.setSize (2, n, false, false, true);
    for (int c = 0; c < chans; ++c) dryBuf.copyFrom (c, 0, buffer, c, 0, n);
    if (chans == 1) dryBuf.copyFrom (1, 0, buffer, 0, 0, n);

    float pk = 0.0f;
    for (int c = 0; c < chans; ++c) pk = std::max (pk, buffer.getMagnitude (c, 0, n));
    inPeak = std::max (pk, inPeak * 0.9f);
    inLevelDb.store (gainToDb (inPeak));

    const int hpf = (int) p ("hpf");
    if (hpf != lastHpf)
    {
        lastHpf = hpf;
        for (auto& h : scHp) { if (hpf == 0) h.setIdentity(); else h.setHighPass (osr, TubeOptoCompressor::sidechainHz (hpf), 0.7071); }
    }

    // ---- tiempos segun ATTACK/RELEASE SELECT
    comp.setParameters (p ("thr"), p ("ratio"), (int) p ("select"), p ("attack") * 0.01f, p ("release") * 0.01f, p ("color") * 0.01f);
    const int mode = (int) p ("mode");
    gainSm.setTargetValue (dbToGain (p ("gain")));
    float maxGr = 0.0f;

    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) chans, (size_t) n);
    auto up = oversampling.processSamplesUp (block);
    float* L = up.getChannelPointer (0);
    float* R = chans > 1 ? up.getChannelPointer (1) : nullptr;
    const int un = (int) up.getNumSamples();

    // dc blocker a 8 Hz (la asimetria de la valvula genera algo de DC)
    const float dcK = std::exp (-2.0f * juce::MathConstants<float>::pi * 2.0f / (float) osr);
    for (int i = 0; i < un; ++i)
    {
        float l = L[i], r = R ? R[i] : l;
        // M/S
        float a = l, b = r;
        if (mode == 1 || mode == 2) { a = 0.5f * (l + r); b = 0.5f * (l - r); }
        // detector enlazado con HPF del sidechain
        float sc;
        if (mode == 1)      sc = scHp[0].process (a);
        else if (mode == 2) sc = scHp[0].process (b);
        else { const float sl = scHp[0].process (l), sr2 = scHp[1].process (r); sc = std::abs (sl) > std::abs (sr2) ? sl : sr2; }
        const float grNow = comp.detect (sc);
        maxGr = std::max (maxGr, grNow);
        // 4. reduccion de ganancia + makeup
        const float g = dbToGain (-grNow), og = gainSm.getNextValue();
        if (mode == 1)      { a *= g; l = a + b; r = a - b; }
        else if (mode == 2) { b *= g; l = a + b; r = a - b; }
        else                { l *= g; r *= g; }
        // 5 y 6. valvula + transformador de salida
        for (int c = 0; c < 2; ++c)
        {
            float& x = c == 0 ? l : r;
            x = comp.colour (c, x);
            const float yv = x - dcX[c] + dcK * dcY[c];
            dcX[c] = x; dcY[c] = yv; x = yv * og;          // Gain despues del color: limpio, como en la referencia
        }
        L[i] = l; if (R) R[i] = r;
    }
    oversampling.processSamplesDown (block);
    grDb.store (-maxGr);

    // ---- DRY/WET, DELTA y IN (dry alineado con la latencia)
    mixSm.setTargetValue (p ("mix") * 0.01f);
    powerSm.setTargetValue (on ("power") ? 1.0f : 0.0f);
    const int len = dryLatency + 1;
    for (int i = 0; i < n; ++i)
    {
        const float mx = mixSm.getNextValue(), pw = powerSm.getNextValue();
        const int rd = (dryPos + 1) % len;
        for (int c = 0; c < chans; ++c)
        {
            auto& ring = dryRing[c];
            ring[(size_t) dryPos] = dryBuf.getSample (c, i);
            const float dry = ring[(size_t) rd];
            float wet = buffer.getSample (c, i);
            wet = dry + (wet - dry) * mx;
            if (mode == 3) wet = dry - wet;                              // DELTA: escuchas lo que el compresor cambia
            buffer.setSample (c, i, dry + (wet - dry) * pw);
        }
        dryPos = rd;
    }
    if (chans == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    pk = 0.0f;
    for (int c = 0; c < chans; ++c) pk = std::max (pk, buffer.getMagnitude (c, 0, n));
    outPeak = std::max (pk, outPeak * 0.9f);
    outLevelDb.store (gainToDb (outPeak));
}

int TopCompProcessor::getNumPrograms() { return (int) compPresets().size(); }
const juce::String TopCompProcessor::getProgramName (int i)
{ return juce::isPositiveAndBelow (i, (int) compPresets().size()) ? juce::String (compPresets()[(size_t) i].name) : juce::String(); }
void TopCompProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) compPresets().size())) return;
    currentProgram = index;
    for (auto* prm : getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm)) rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& [id, val] : compPresets()[(size_t) index].v) if (auto* rp = apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (val));
}
void TopCompProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}
void TopCompProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}
juce::AudioProcessorEditor* TopCompProcessor::createEditor() { return new TopCompEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopCompProcessor(); }
