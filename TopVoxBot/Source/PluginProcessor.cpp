#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> list {
            { "Voz pop principal", { { "dynMode", 0 }, { "comp", 42 }, { "deEss", 30 }, { "toneMode", 0 }, { "hpf", 95 }, { "airPlus", 35 },
                                     { "spaceMode", 1 }, { "reverb", 26 }, { "delay", 18 }, { "sfxMode", 0 }, { "sfxAmount", 18 } } },
            { "R&B suave", { { "dynMode", 3 }, { "comp", 35 }, { "deEss", 35 }, { "toneMode", 1 }, { "hpf", 85 }, { "airPlus", 40 },
                             { "spaceMode", 0 }, { "reverb", 38 }, { "delay", 22 }, { "sfxMode", 1 }, { "sfxAmount", 20 } } },
            { "Rap claro", { { "dynMode", 1 }, { "comp", 55 }, { "deEss", 40 }, { "toneMode", 4 }, { "hpf", 110 }, { "airPlus", 30 },
                             { "spaceMode", 4 }, { "reverb", 16 }, { "delay", 14 }, { "sfxMode", 6 }, { "sfxAmount", 22 } } },
            { "Valvula vintage", { { "dynMode", 2 }, { "comp", 45 }, { "compColor", 145 }, { "toneMode", 6 }, { "hpf", 90 }, { "airPlus", 15 },
                                   { "spaceMode", 11 }, { "reverb", 28 }, { "delay", 12 }, { "sfxMode", 9 }, { "sfxAmount", 25 } } },
            { "Ad-lib telefono", { { "dynMode", 5 }, { "comp", 65 }, { "toneMode", 3 }, { "hpf", 250 }, { "lpf", 4500 },
                                   { "spaceMode", 5 }, { "reverb", 45 }, { "delay", 35 }, { "sfxMode", 4 }, { "sfxAmount", 85 } } } };
        return list;
    }
    juce::String dbText(float v) { return (v > 0.0f ? "+" : "") + juce::String(v, 1) + " dB"; }
    juce::String pct(float v) { return juce::String(v, 0) + " %"; }
}

TopVoxBotProcessor::TopVoxBotProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout TopVoxBotProcessor::createParameterLayout() {
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;
    // los ID llevan version (lo pide el formato AU y evita avisos en JUCE 8)
    auto F = [&params](const char* id, const char* name, NormalisableRange<float> r, float d, std::function<String(float, int)> txt) {
        params.push_back(std::make_unique<AudioParameterFloat>(ParameterID{ id, 1 }, String::fromUTF8(name), r, d, AudioParameterFloatAttributes().withStringFromValueFunction(txt)));
    };
    auto B = [&params](const char* id, const char* name, bool d) { params.push_back(std::make_unique<AudioParameterBool>(ParameterID{ id, 1 }, String::fromUTF8(name), d)); };
    auto C = [&params](const char* id, const char* name, StringArray items, int d) { params.push_back(std::make_unique<AudioParameterChoice>(ParameterID{ id, 1 }, String::fromUTF8(name), items, d)); };
    auto P = [](float v, int) { return pct(v); };

    // Global
    B("bypass", "Apagado", false);
    F("inputGain", "Entrada", { -18.0f, 18.0f, 0.1f }, 0.0f, [](float v, int) { return dbText(v); });
    F("outputGain", "Salida", { -18.0f, 18.0f, 0.1f }, 0.0f, [](float v, int) { return dbText(v); });
    B("spacePost", "Espacio al final", true);
    B("filterPost", "Tono al final", false);

    // Dinamica
    B("dynOn", "Dinamica encendida", true);
    B("dynSolo", "Dinamica solo", false);
    C("dynMode", "Modo de dinamica", { "Opto + FET", "VCA + FET", "Válvula + FET", "Suave", "Bus de voces", "FET", "Doble etapa" }, 0);
    F("gate", "Compuerta", { 0.0f, 100.0f, 0.1f }, 10.0f, P);
    F("comp", "Compresion", { 0.0f, 100.0f, 0.1f }, 35.0f, P);
    F("compColor", "Color", { 0.0f, 200.0f, 0.1f }, 100.0f, P);
    F("deEss", "De-esser", { 0.0f, 100.0f, 0.1f }, 25.0f, P);
    F("deEssFocus", "Foco del de-esser", { 2500.0f, 11000.0f, 10.0f }, 6500.0f, [](float v, int) { return String(v / 1000.0f, 1) + " kHz"; });

    // Tono
    B("toneOn", "Tono encendido", true);
    B("toneSolo", "Tono solo", false);
    C("toneMode", "Modo de tono", { "Moderno", "Claro", "Vintage", "Urbano", "Moldeador", "Británico limpio", "Válvula vintage" }, 0);
    F("hpf", "HPF", NormalisableRange<float>(20.0f, 500.0f, 1.0f, 0.4f), 80.0f, [](float v, int) { return v <= 22.0f ? String("OFF") : String(roundToInt(v)) + " Hz"; });
    F("lpf", "LPF", NormalisableRange<float>(2000.0f, 20000.0f, 10.0f, 0.4f), 20000.0f, [](float v, int) { return v >= 19500.0f ? String("OFF") : String(v / 1000.0f, 1) + " kHz"; });
    F("lowTone", "Graves", { -12.0f, 12.0f, 0.1f }, 0.0f, [](float v, int) { return dbText(v); });
    F("midTone", "Medios", { -12.0f, 12.0f, 0.1f }, 1.5f, [](float v, int) { return dbText(v); });
    F("highTone", "Agudos", { -12.0f, 12.0f, 0.1f }, 2.0f, [](float v, int) { return dbText(v); });
    F("airPlus", "Aire", { 0.0f, 100.0f, 0.1f }, 25.0f, P);

    // Espacio
    B("spaceOn", "Espacio encendido", true);
    B("spaceSolo", "Espacio solo", false);
    C("spaceMode", "Modo de espacio", { "Sala oscura", "Placa", "Digital", "Cuarto", "Placa corta", "Infinito", "Sala brillante",
                                        "Cámara", "Cristal", "Vibrante", "Ambiente", "Retro", "Cuarto grande", "Enorme" }, 1);
    F("reverb", "Reverb", { 0.0f, 100.0f, 0.1f }, 25.0f, P);
    F("revTime", "Tiempo de reverb", { 0.3f, 8.0f, 0.01f }, 1.8f, [](float v, int) { return String(v, 2) + " s"; });
    F("revDuck", "Ducking de reverb", { 0.0f, 100.0f, 0.1f }, 20.0f, P);
    F("delay", "Delay", { 0.0f, 100.0f, 0.1f }, 15.0f, P);
    C("delayRate", "Division del delay", { "1/16", "1/8d", "1/8", "1/4d", "1/4", "1/2", "1/1" }, 2);
    B("delayPingPong", "Ping-pong", true);
    F("delayDuck", "Ducking de delay", { 0.0f, 100.0f, 0.1f }, 25.0f, P);
    F("spaceTone", "Tono del espacio", { 0.0f, 100.0f, 0.1f }, 55.0f, P);

    // Efectos
    B("sfxOn", "Efectos encendidos", true);
    B("sfxSolo", "Efectos solo", false);
    C("sfxMode", "Modo de efecto", { "Ensanchador", "Chorus", "Phaser", "Amplificador", "Teléfono", "Unísono",
                                     "Cinta", "Modulación extrema", "Analógico +", "Válvula +", "Cinta +" }, 0);
    F("sfxAmount", "Efecto", { 0.0f, 100.0f, 0.1f }, 18.0f, P);
    F("enhancer", "Realce", { 0.0f, 100.0f, 0.1f }, 25.0f, P);

    return { params.begin(), params.end() };
}

void TopVoxBotProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    if (! (sampleRate > 1000.0)) sampleRate = 44100.0;
    dynamics.prepare(sampleRate);
    tone.prepare(sampleRate);
    space.prepare(sampleRate);
    sfx.prepare(sampleRate);
    dryBuf.setSize(2, std::max(1, samplesPerBlock));
    inSm.reset(sampleRate, 0.03); outSm.reset(sampleRate, 0.03); bypassSm.reset(sampleRate, 0.02);
    inSm.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(p("inputGain")));
    outSm.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(p("outputGain")));
    bypassSm.setCurrentAndTargetValue(p("bypass") > 0.5f ? 1.0f : 0.0f);
    prepared = true;
}

bool TopVoxBotProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void TopVoxBotProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    if (! prepared || buffer.getNumChannels() < 2 || numSamples == 0) return;
    if (numSamples > dryBuf.getNumSamples()) dryBuf.setSize(2, numSamples, false, false, true);   // el programa mando un bloque mas grande

    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getWritePointer(1);
    dryBuf.copyFrom(0, 0, left, numSamples);
    dryBuf.copyFrom(1, 0, right, numSamples);

    // APAGADO: pasa la senal original, sin la ganancia de ENTRADA y con un fundido corto (sin clics)
    bypassSm.setTargetValue(p("bypass") > 0.5f ? 1.0f : 0.0f);
    if (! bypassSm.isSmoothing() && bypassSm.getTargetValue() > 0.5f) {
        float pk = 0.0f;
        for (int i = 0; i < numSamples; ++i) pk = std::max(pk, std::max(std::abs(left[i]), std::abs(right[i])));
        meterIn.store(pk); meterOut.store(pk); meterGrDb.store(0.0f); meterDsDb.store(0.0f);
        return;
    }

    inSm.setTargetValue(juce::Decibels::decibelsToGain(p("inputGain")));
    outSm.setTargetValue(juce::Decibels::decibelsToGain(p("outputGain")));
    float inPeak = 0.0f;
    for (int i = 0; i < numSamples; ++i) {
        const float g = inSm.getNextValue();
        left[i] *= g;
        right[i] *= g;
        inPeak = std::max(inPeak, std::max(std::abs(left[i]), std::abs(right[i])));
    }
    meterIn.store(inPeak);

    const bool dynSolo = p("dynSolo") > 0.5f, toneSolo = p("toneSolo") > 0.5f, spaceSolo = p("spaceSolo") > 0.5f, sfxSolo = p("sfxSolo") > 0.5f;
    const bool anySolo = dynSolo || toneSolo || spaceSolo || sfxSolo;
    auto idx = [this](const char* id, int hi) { return juce::jlimit(0, hi, static_cast<int>(std::lround(p(id)))); };

    tvx::DynamicsModule::Params dp;
    dp.enabled = p("dynOn") > 0.5f && (! anySolo || dynSolo);
    dp.mode = idx("dynMode", 6);
    dp.gateAmount = p("gate"); dp.compAmount = p("comp"); dp.compColor = p("compColor");
    dp.deEssAmount = p("deEss"); dp.deEssFocusHz = p("deEssFocus");

    tvx::ToneModule::Params tp;
    tp.enabled = p("toneOn") > 0.5f && (! anySolo || toneSolo);
    tp.mode = idx("toneMode", 6);
    tp.hpfHz = p("hpf"); tp.lpfHz = p("lpf");
    tp.lowDb = p("lowTone"); tp.midDb = p("midTone"); tp.highDb = p("highTone"); tp.airPlus = p("airPlus");

    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto hostBpm = pos->getBpm()) bpm = *hostBpm;

    tvx::SpaceModule::Params sp;
    sp.enabled = p("spaceOn") > 0.5f && (! anySolo || spaceSolo);
    sp.mode = idx("spaceMode", 13);
    sp.reverbAmount = p("reverb"); sp.reverbTimeSec = p("revTime"); sp.reverbDuck = p("revDuck");
    sp.delayAmount = p("delay"); sp.delayRateIndex = idx("delayRate", 6); sp.delayPingPong = p("delayPingPong") > 0.5f;
    sp.delayDuck = p("delayDuck"); sp.spaceTone = p("spaceTone"); sp.bpm = bpm;

    tvx::SfxModule::Params xp;
    xp.enabled = p("sfxOn") > 0.5f && (! anySolo || sfxSolo);
    xp.mode = idx("sfxMode", 10);
    xp.sfxAmount = p("sfxAmount"); xp.enhancer = p("enhancer");

    const bool spacePost = p("spacePost") > 0.5f, filterPost = p("filterPost") > 0.5f;

    dynamics.processStereo(left, right, numSamples, dp);
    if (! filterPost) tone.processStereo(left, right, numSamples, tp);
    if (spacePost) {
        sfx.processStereo(left, right, numSamples, xp);
        space.processStereo(left, right, numSamples, sp);
    } else {
        space.processStereo(left, right, numSamples, sp);
        sfx.processStereo(left, right, numSamples, xp);
    }
    if (filterPost) tone.processStereo(left, right, numSamples, tp);

    float outPeak = 0.0f;
    bool bad = false;
    const float* dl = dryBuf.getReadPointer(0);
    const float* dr = dryBuf.getReadPointer(1);
    for (int i = 0; i < numSamples; ++i) {
        const float g = outSm.getNextValue(), b = bypassSm.getNextValue();
        float l = left[i] * g, r = right[i] * g;
        if (! std::isfinite(l) || ! std::isfinite(r)) { l = r = 0.0f; bad = true; }
        // seguro de salida: no toca nada por debajo de +6 dBFS y nunca deja pasar mas de +12 dBFS (protege oidos y bocinas)
        auto safe = [](float x) { const float a = std::abs(x); return a <= 2.0f ? x : std::copysign(2.0f + 2.0f * std::tanh((a - 2.0f) * 0.5f), x); };
        l = safe(l); r = safe(r);
        left[i] = l * (1.0f - b) + dl[i] * b;
        right[i] = r * (1.0f - b) + dr[i] * b;
        outPeak = std::max(outPeak, std::max(std::abs(left[i]), std::abs(right[i])));
    }
    if (bad) prepareToPlay(getSampleRate(), dryBuf.getNumSamples());   // si algo se dispara, se limpia todo (no deja ruido pegado)
    meterOut.store(outPeak);
    meterGrDb.store(dynamics.getGainReductionDb());
    meterDsDb.store(dynamics.getDeEsserReductionDb());
}

int TopVoxBotProcessor::getNumPrograms() { return static_cast<int>(presets().size()); }

void TopVoxBotProcessor::setCurrentProgram(int index) {
    if (! juce::isPositiveAndBelow(index, getNumPrograms())) return;
    currentPreset = index;
    // primero todo a su valor inicial (antes quedaban valores del preset anterior, por ejemplo el LPF del telefono)
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(prm))
            if (r->getParameterID() != "bypass") r->setValueNotifyingHost(r->getDefaultValue());
    for (auto& [id, v] : presets()[static_cast<size_t>(index)].v)
        if (auto* r = apvts.getParameter(id)) r->setValueNotifyingHost(r->convertTo0to1(v));
}

const juce::String TopVoxBotProcessor::getProgramName(int index) {
    return juce::isPositiveAndBelow(index, getNumPrograms()) ? juce::String::fromUTF8(presets()[static_cast<size_t>(index)].name) : juce::String();
}

void TopVoxBotProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    state.setProperty("preset", currentPreset, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, destData);
}

void TopVoxBotProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (auto xmlState = getXmlFromBinary(data, sizeInBytes))
        if (xmlState->hasTagName(apvts.state.getType())) {
            auto t = juce::ValueTree::fromXml(*xmlState);
            currentPreset = juce::jlimit(0, getNumPrograms() - 1, static_cast<int>(t.getProperty("preset", 0)));
            apvts.replaceState(t);
        }
}

juce::AudioProcessorEditor* TopVoxBotProcessor::createEditor() { return new TopVoxBotEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopVoxBotProcessor(); }
