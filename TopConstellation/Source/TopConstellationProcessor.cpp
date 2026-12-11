#include "TopConstellationProcessor.h"
#include "TopConstellationEditor.h"

using juce::String;
static String U (const char* s) { return String::fromUTF8 (s); }

namespace
{
struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p {
        { "Inicial",                                         {} },
        { "Sutil (casi no se nota)",                         { { "give", 60 }, { "target", 2 }, { "depth", 5 }, { "release", 260 }, { "harm", 30 } } },
        { "Equilibrado",                                     { { "give", 90 }, { "target", 4 }, { "depth", 8 }, { "harm", 40 } } },
        { "Abrir paso fuerte",                               { { "give", 100 }, { "target", 6 }, { "depth", 14 }, { "attack", 6 }, { "release", 140 }, { "harm", 50 } } },
        { "Graves limpios (808 y bombo)",                    { { "give", 90 }, { "target", 3 }, { "depth", 10 }, { "attack", 4 }, { "release", 110 }, { "harm", 55 }, { "colour", 20 } } },
        { "Dembow / reguet\xc3\xb3n: flow r\xc3\xa1pido",    { { "give", 85 }, { "target", 3 }, { "depth", 8 }, { "attack", 5 }, { "release", 100 }, { "harm", 40 } } },
        { "Bachata / balada: suave y natural",               { { "give", 70 }, { "target", 3 }, { "depth", 6 }, { "attack", 14 }, { "release", 260 }, { "harm", 35 }, { "colour", 25 } } },
        { "Relleno c\xc3\xa1lido (pares)",                   { { "harm", 60 }, { "colour", 0 } } },
        { "Relleno brillante (impares)",                     { { "harm", 50 }, { "colour", 85 } } },
        { "Solo ceder (sin relleno)",                        { { "harm", 0 } } },
        { "Limpio y lento (ac\xc3\xbastico)",                { { "give", 70 }, { "target", 3 }, { "depth", 6 }, { "attack", 25 }, { "release", 700 }, { "harm", 12 }, { "colour", 25 } } },
    };
    return p;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout TopConstellationProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&ps] (const char* id, const String& name, NormalisableRange<float> r, float def, const String& unit)
    {
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def, AudioParameterFloatAttributes().withLabel (unit)));
    };
    auto skew = [] (float lo, float hi, float centre) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; };
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "role", 1 }, "Rol", cst::roleNames(), cst::numRoles - 1));
    ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { "priority", 1 }, "Prioridad", 1, 10, 5));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "group", 1 }, U ("Constelaci\xc3\xb3n"), cst::groupNames(), 0));
    F ("give",    "Ceder",                    { 0.0f, 100.0f, 0.1f }, 90.0f, "%");
    F ("target",  "Claridad",                 { 0.0f, 12.0f, 0.1f }, 4.0f, "dB");
    F ("depth",   U ("Profundidad m\xc3\xa1x"), { 0.0f, 18.0f, 0.1f }, 8.0f, "dB");
    F ("attack",  "Ataque",                   skew (0.5f, 100.0f, 10.0f), 10.0f, "ms");
    F ("release", U ("Liberaci\xc3\xb3n"),    skew (20.0f, 2000.0f, 200.0f), 180.0f, "ms");
    F ("harm",    U ("Arm\xc3\xb3nicos"),     skew (0.0f, 100.0f, 25.0f), 40.0f, "%");     // mas recorrido en lo sutil
    F ("colour",  "Color",                    { 0.0f, 100.0f, 0.1f }, 35.0f, "%");
    F ("out",     "Salida",                   { -12.0f, 12.0f, 0.01f }, 0.0f, "dB");
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "power", 1 }, "Encendido", true));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "listen", 1 }, "Escuchar",
                    StringArray { "Normal", U ("Lo que se quita"), U ("Solo arm\xc3\xb3nicos") }, 0));
    return { ps.begin(), ps.end() };
}

TopConstellationProcessor::TopConstellationProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "TopConstellation", createLayout())
{
    star = cst::Link::get().join();
    engine.prepare (48000.0);
    publishName();
}

TopConstellationProcessor::~TopConstellationProcessor()
{
    cst::Link::get().leave (star);
}

bool TopConstellationProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet(), in = l.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return in == out;
}

void TopConstellationProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    engine.prepare (sampleRate);
    setLatencySamples (engine.latency());
    outGain.reset (sampleRate, 0.05);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p ("out")));
    publishName();
}

cst::Params TopConstellationProcessor::params() const
{
    cst::Params q;
    q.role = (int) p ("role"); q.priority = (int) p ("priority"); q.group = (int) p ("group");
    q.give = p ("give") * 0.01f; q.target = p ("target"); q.depth = p ("depth");
    q.attackMs = p ("attack"); q.releaseMs = p ("release");
    q.harm = p ("harm") * 0.01f; q.colour = p ("colour") * 0.01f;
    q.listen = (int) p ("listen"); q.power = p ("power") > 0.5f;
    return q;
}

void TopConstellationProcessor::run (juce::AudioBuffer<float>& buffer, bool bypassed)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    auto main = getBusBuffer (buffer, true, 0);
    const int numCh = juce::jmin (2, main.getNumChannels());
    if (numCh == 0 || n == 0) return;

    float ip = 0.0f;
    for (int c = 0; c < numCh; ++c) ip = std::max (ip, main.getMagnitude (c, 0, n));
    inDb.store (juce::Decibels::gainToDecibels (ip, -90.0f));

    // apagado o en bypass: la pista no cede, pero sigue publicando su espectro para que las demas la respeten
    auto q = params();
    if (bypassed) { q.power = false; q.listen = 0; }
    engine.process (main.getWritePointer (0), numCh > 1 ? main.getWritePointer (1) : nullptr, n, q, star);

    outGain.setTargetValue (bypassed ? 1.0f : juce::Decibels::decibelsToGain (p ("out")));
    if (outGain.isSmoothing() || std::abs (outGain.getTargetValue() - 1.0f) > 1.0e-6f)
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = outGain.getNextValue();
            for (int c = 0; c < numCh; ++c) main.getWritePointer (c)[i] *= g;
        }
    }
    float op = 0.0f;
    for (int c = 0; c < numCh; ++c) op = std::max (op, main.getMagnitude (c, 0, n));
    outDb.store (juce::Decibels::gainToDecibels (op, -90.0f));
    for (int c = numCh; c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);
}

void TopConstellationProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { run (buffer, false); }
void TopConstellationProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { run (buffer, true); }

//==============================================================================
juce::String TopConstellationProcessor::displayName() const
{
    if (customName.isNotEmpty()) return customName;
    if (hostName.isNotEmpty()) return hostName;
    return cst::roleNames()[role()];
}

void TopConstellationProcessor::publishName()
{
    if (star < 0) return;
    auto& s = cst::Link::get().star (star);
    s.setName (displayName());
    s.role.store (role());
    s.priority.store ((int) p ("priority"));
    s.group.store ((int) p ("group"));
}

void TopConstellationProcessor::setUserName (const juce::String& n)
{
    customName = n.trim().substring (0, 40);
    publishName();
}

void TopConstellationProcessor::updateTrackProperties (const TrackProperties& t)
{
    hostName = t.name.trim().substring (0, 40);
    if (star >= 0) cst::Link::get().star (star).hostColour.store (t.colour.isTransparent() ? 0 : (int) t.colour.getARGB());
    publishName();
}

void TopConstellationProcessor::setRoleWithPriority (int r)
{
    r = juce::jlimit (0, cst::numRoles - 1, r);
    for (auto [id, v] : { std::pair<const char*, float> { "role", (float) r }, { "priority", (float) cst::defaultPriority (r) } })
        if (auto* rp = apvts.getParameter (id))
        {
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->convertTo0to1 (v));
            rp->endChangeGesture();
        }
    publishName();
}

//==============================================================================
int TopConstellationProcessor::getNumPrograms() { return (int) presets().size(); }

const juce::String TopConstellationProcessor::getProgramName (int i)
{
    return juce::isPositiveAndBelow (i, (int) presets().size()) ? U (presets()[(size_t) i].name) : String();
}

// Los presets cambian COMO cede la pista; nunca su identidad (rol, prioridad, constelacion)
void TopConstellationProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size())) return;
    currentProgram = index;
    const auto& pr = presets()[(size_t) index];
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            const auto id = rp->getParameterID();
            if (id == "power" || id == "listen" || id == "role" || id == "priority" || id == "group" || id == "out") continue;
            float v = rp->convertFrom0to1 (rp->getDefaultValue());
            for (auto& [k, val] : pr.v) if (id == k) v = val;
            rp->setValueNotifyingHost (rp->convertTo0to1 (v));
        }
}

void TopConstellationProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("trackName", customName, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void TopConstellationProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) tree.getProperty ("program", 0));
            customName = tree.getProperty ("trackName", String()).toString();
            apvts.replaceState (tree);
            publishName();
        }
}

juce::AudioProcessorEditor* TopConstellationProcessor::createEditor() { return new TopConstellationEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopConstellationProcessor(); }
