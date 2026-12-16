#include "TopAuroraProcessor.h"
#include "TopAuroraEditor.h"

namespace
{
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    const std::vector<Preset>& presets()
    {
        // modo: 0 REALCE, 1 LIMPIA, 2 AIRE, 3 APLASTA, 4 COMPUERTA
        static const std::vector<Preset> p {
            { "Inicio (REALCE al centro)", {} },
            { "Voz: aire de estudio (AIRE 16 %)", { { "mode", 2.0f }, { "amount", 5.0f }, { "mix", 16.0f } } },
            { "Voz: aire suave (AIRE 12 %)", { { "mode", 2.0f }, { "amount", 4.5f }, { "mix", 12.0f } } },
            { "Voz: brillo fuerte (AIRE 22 %)", { { "mode", 2.0f }, { "amount", 6.0f }, { "mix", 22.0f } } },
            { "Voz: detalle y respiraciones (REALCE)", { { "mode", 0.0f }, { "amount", 4.0f }, { "mix", 50.0f }, { "sc", 1.0f } } },
            { "Voz reggaetón al frente (REALCE + corte)", { { "mode", 0.0f }, { "amount", 5.0f }, { "mix", 40.0f }, { "sc", 1.0f } } },
            { "Coros brillantes (AIRE)", { { "mode", 2.0f }, { "amount", 6.0f }, { "mix", 25.0f } } },
            { "Mezcla: abrir el máster (REALCE suave)", { { "mode", 0.0f }, { "amount", 3.0f }, { "mix", 20.0f }, { "sc", 2.0f }, { "release", 250.0f } } },
            { "Batería: sala aplastada (APLASTA)", { { "mode", 3.0f }, { "amount", 7.0f }, { "mix", 40.0f } } },
            { "Batería: sala cortada de los 80 (COMPUERTA)", { { "mode", 4.0f }, { "amount", 5.0f }, { "mix", 70.0f } } },
            { "Bajo / 808 con cuerpo (APLASTA)", { { "mode", 3.0f }, { "amount", 5.0f }, { "mix", 50.0f }, { "release", 200.0f } } },
            { "Limpiar soplido y ruido (LIMPIA)", { { "mode", 1.0f }, { "amount", 4.0f }, { "mix", 60.0f } } },
            { "Deshacer una grabación realzada (LIMPIA 100 %)", { { "mode", 1.0f }, { "amount", 5.0f }, { "mix", 100.0f } } } };
        return p;
    }
}

const juce::StringArray& TopAuroraProcessor::modeNames()
{
    static const juce::StringArray n { "REALCE", "LIMPIA", "AIRE", "APLASTA", "COMPUERTA" };
    return n;
}

juce::AudioProcessorValueTreeState::ParameterLayout TopAuroraProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&ps] (const char* id, const char* name, NormalisableRange<float> r, float d, const char* unit)
    { ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, d, AudioParameterFloatAttributes().withLabel (unit))); };
    auto C = [&ps] (const char* id, const char* name, StringArray items, int d) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, d)); };
    auto B = [&ps] (const char* id, const char* name, bool d) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, d)); };
    F ("amount", "Cantidad", { 0.0f, 10.0f, 0.01f }, 5.0f, "");
    F ("mix", "Mezcla", { 0.0f, 100.0f, 0.1f }, 100.0f, "%");
    C ("mode", "Modo", modeNames(), 0);
    C ("sc", "Filtro SC", { "Apagado", "Corte de graves", String::fromUTF8 ("Inclinación") }, 0);
    C ("meter", "Medidor", { "IN", "GR" }, 1);
    B ("power", "Encendido", true);
    F ("margin", "Margen", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB");
    NormalisableRange<float> rel (20.0f, 1000.0f, 1.0f); rel.setSkewForCentre (150.0f);
    F ("release", "Liberacion", rel, 120.0f, "ms");
    F ("out", "Salida", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB");
    C ("ratio", "Ratio", { juce::String::fromUTF8 ("Automático"), "4:1", "Variable" }, 0);
    C ("knee", "Rodilla", { "Suave", "Dura" }, 0);
    B ("link", "Enlace L/R", true);
    return { ps.begin(), ps.end() };
}

TopAuroraProcessor::TopAuroraProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopAurora", createLayout())
{
}

bool TopAuroraProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

aurora::Settings TopAuroraProcessor::settings() const
{
    auto f = [this] (const char* id) { return (double) apvts.getRawParameterValue (id)->load(); };
    aurora::Settings s;
    s.mode = (int) std::lround (f ("mode"));
    s.amount = f ("amount"); s.mix = f ("mix") * 0.01; s.margin = f ("margin"); s.releaseMs = f ("release"); s.outDb = f ("out");
    s.sc = (int) std::lround (f ("sc")); s.ratio = (int) std::lround (f ("ratio")); s.softKnee = f ("knee") < 0.5; s.link = f ("link") > 0.5;
    return s;
}

void TopAuroraProcessor::prepareToPlay (double sr, int block)
{
    const auto s = settings();
    fx.prepare (sr, std::min (2, std::max (1, getTotalNumInputChannels())));
    fx.set (s, true);
    fx.setMeterFall (std::exp (-1.0 / (0.25 * sr)));
    amountSm.reset (sr, 0.05); mixSm.reset (sr, 0.05); outSm.reset (sr, 0.05); marginSm.reset (sr, 0.05); onSm.reset (sr, 0.03);
    amountSm.setCurrentAndTargetValue (s.amount); mixSm.setCurrentAndTargetValue (s.mix);
    outSm.setCurrentAndTargetValue (s.outDb); marginSm.setCurrentAndTargetValue (s.margin);
    onSm.setCurrentAndTargetValue (apvts.getRawParameterValue ("power")->load() > 0.5f ? 1.0f : 0.0f);
    dry.setSize (2, std::max (1, block));
}

void TopAuroraProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), chs = std::min (2, getTotalNumInputChannels());
    for (int c = chs; c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);
    if (n == 0 || chs == 0) return;
    if (n > dry.getNumSamples()) dry.setSize (2, n, false, false, true);
    for (int c = 0; c < chs; ++c) dry.copyFrom (c, 0, buffer, c, 0, n);

    auto s = settings();
    amountSm.setTargetValue (s.amount); mixSm.setTargetValue (s.mix); outSm.setTargetValue (s.outDb); marginSm.setTargetValue (s.margin);
    onSm.setTargetValue (apvts.getRawParameterValue ("power")->load() > 0.5f ? 1.0f : 0.0f);
    const bool fullyOff = ! onSm.isSmoothing() && onSm.getTargetValue() < 0.5f;
    if (fullyOff) { grDb.store (0.0f); inDb.store (-60.0f); for (auto& b : bandDb) b.store (0.0f); return; }

    constexpr int sub = 32;   // los controles se suavizan cada 32 muestras
    float* p0 = buffer.getWritePointer (0);
    float* p1 = chs > 1 ? buffer.getWritePointer (1) : nullptr;
    double v[2];
    for (int i0 = 0; i0 < n; i0 += sub)
    {
        const int m = std::min (sub, n - i0);
        s.amount = amountSm.skip (m); s.mix = mixSm.skip (m); s.outDb = outSm.skip (m); s.margin = marginSm.skip (m);
        fx.set (s);
        for (int i = i0; i < i0 + m; ++i)
        {
            v[0] = (double) p0[i]; v[1] = p1 != nullptr ? (double) p1[i] : v[0];
            fx.process (v);
            const float on = onSm.getNextValue();
            p0[i] = (float) v[0] * on + dry.getSample (0, i) * (1.0f - on);
            if (p1 != nullptr) p1[i] = (float) v[1] * on + dry.getSample (1, i) * (1.0f - on);
        }
    }
    grDb.store ((float) fx.grDb());
    inDb.store ((float) fx.inDb());
    for (int b = 0; b < 4; ++b) bandDb[b].store ((float) fx.bandDb (b));
}

int TopAuroraProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopAuroraProcessor::getProgramName (int i) { return juce::isPositiveAndBelow (i, getNumPrograms()) ? juce::String::fromUTF8 (presets()[(size_t) i].name) : ""; }
void TopAuroraProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    currentProgram = i;
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (r->getParameterID() != "power" && r->getParameterID() != "meter") r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& [id, v] : presets()[(size_t) i].v)
        if (auto* r = apvts.getParameter (id)) r->setValueNotifyingHost (r->convertTo0to1 (v));
}
void TopAuroraProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState(); st.setProperty ("program", currentProgram, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopAuroraProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (t.isValid() && t.hasType (apvts.state.getType()))
        {
            currentProgram = (int) t.getProperty ("program", 0);
            apvts.replaceState (t);
        }
    }
}
juce::AudioProcessorEditor* TopAuroraProcessor::createEditor() { return new TopAuroraEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopAuroraProcessor(); }
