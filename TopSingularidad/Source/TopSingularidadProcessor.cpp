#include "TopSingularidadProcessor.h"
#include "TopSingularidadEditor.h"

namespace
{
struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p {
        { "Inicio (MASA 100 %)", {} },
        { "Bus reggaetón", { { "masa", 110.0f }, { "low", 1.0f }, { "high", 0.8f }, { "limIn", 2.0f } } },
        { "Trap con 808", { { "masa", 100.0f }, { "low", 1.5f }, { "mid", -0.5f }, { "limIn", 3.0f } } },
        { "Dembow fuerte", { { "masa", 140.0f }, { "high", 1.0f }, { "limIn", 4.0f } } },
        { "Máster suave", { { "masa", 60.0f }, { "limIn", 1.5f } } },
        { "Más masa (150 %)", { { "masa", 150.0f } } },
        { "Balada / acústico", { { "masa", 70.0f }, { "mid", 0.5f }, { "high", 0.5f } } },
        { "Solo limitador", { { "masa", 0.0f }, { "limIn", 3.0f } } } };
    return p;
}
}

TopSingularidadProcessor::TopSingularidadProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                                       .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout TopSingularidadProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> v;
    auto F = [&] (const char* id, const char* name, float lo, float hi, float def, const char* unit, float step = 0.01f)
    { v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), NormalisableRange<float> (lo, hi, step), def, AudioParameterFloatAttributes().withLabel (unit))); };
    auto B = [&] (const char* id, const char* name, bool def) { v.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, String::fromUTF8 (name), def)); };
    F ("input", "Entrada", -12.0f, 12.0f, 0.0f, "dB");
    F ("low", "Graves", -6.0f, 6.0f, 0.0f, "dB");
    F ("mid", "Cuerpo", -6.0f, 6.0f, 0.0f, "dB");
    F ("high", "Aire", -6.0f, 6.0f, 0.0f, "dB");
    F ("masa", "Masa", 0.0f, 200.0f, 100.0f, "%", 0.1f);
    B ("dyn", "Dinámica", true);
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "sc", 1 }, "Sidechain", StringArray { "INT", "EXT" }, 0));
    B ("lim", "Limitador", true);
    F ("limIn", "Empuje del límite", 0.0f, 12.0f, 0.0f, "dB");
    F ("out", "Salida", -12.0f, 12.0f, 0.0f, "dB");
    B ("power", "Encendido", true);
    return { v.begin(), v.end() };
}

bool TopSingularidadProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (in != out) return false;
    if (in != juce::AudioChannelSet::stereo() && in != juce::AudioChannelSet::mono()) return false;
    if (l.inputBuses.size() > 1)
    {
        const auto sc = l.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::stereo() && sc != juce::AudioChannelSet::mono()) return false;
    }
    return true;
}

sing::Settings TopSingularidadProcessor::read() const
{
    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    sing::Settings s;
    s.inputDb = g ("input"); s.lowDb = g ("low"); s.midDb = g ("mid"); s.highDb = g ("high");
    s.masa = g ("masa") / 100.0; s.dyn = g ("dyn") > 0.5f; s.extSc = g ("sc") > 0.5f;
    s.limiter = g ("lim") > 0.5f; s.limInDb = g ("limIn"); s.outDb = g ("out"); s.power = g ("power") > 0.5f;
    return s;
}

void TopSingularidadProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    fx.set (read(), true);
    fx.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (fx.latency());
}

void TopSingularidadProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    auto main = getBusBuffer (buffer, true, 0);
    const int n = main.getNumSamples(), ch = main.getNumChannels();
    if (ch == 0) return;
    fx.set (read());
    const float* scp[2] { nullptr, nullptr };
    if (getBusCount (true) > 1)
    {
        auto sc = getBusBuffer (buffer, true, 1);
        if (sc.getNumChannels() > 0) { scp[0] = sc.getReadPointer (0); scp[1] = sc.getReadPointer (std::min (1, sc.getNumChannels() - 1)); }
    }
    float* l = main.getWritePointer (0);
    float* r = main.getWritePointer (std::min (1, ch - 1));
    for (int i = 0; i < n; ++i)
    {
        double v[2] { l[i], ch > 1 ? r[i] : l[i] };
        double s[2] { 0, 0 };
        if (scp[0] != nullptr) { s[0] = scp[0][i]; s[1] = scp[1][i]; }
        fx.process (v, scp[0] != nullptr ? s : nullptr);
        l[i] = (float) v[0];
        if (ch > 1) r[i] = (float) v[1];
        else l[i] = (float) (0.5 * (v[0] + v[1]));
    }
    const auto m = fx.take();
    inPk.store ((float) m.inPk); inRms.store ((float) m.inRms); outPk.store ((float) m.outPk); outRms.store ((float) m.outRms);
    limGr.store ((float) m.limGr);
    for (int b = 0; b < 3; ++b) { gr[(size_t) b].store ((float) m.gr[b]); share[(size_t) b].store ((float) m.share[b]); }
    ++blocks;
}

int TopSingularidadProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopSingularidadProcessor::getProgramName (int i) { return juce::String::fromUTF8 (presets()[(size_t) juce::jlimit (0, getNumPrograms() - 1, i)].name); }
void TopSingularidadProcessor::setCurrentProgram (int i)
{
    i = juce::jlimit (0, getNumPrograms() - 1, i);
    currentProgram = i;
    // todo a su valor normal y luego lo del preset
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->getParameterID() != "power") rp->setValueNotifyingHost (rp->getDefaultValue());
    for (auto& kv : presets()[(size_t) i].v)
        if (auto* q = apvts.getParameter (kv.first)) q->setValueNotifyingHost (q->convertTo0to1 (kv.second));
}

void TopSingularidadProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("program", currentProgram, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopSingularidadProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentProgram = (int) apvts.state.getProperty ("program", 0);
        }
}

juce::AudioProcessorEditor* TopSingularidadProcessor::createEditor() { return new TopSingularidadEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopSingularidadProcessor(); }
