#include "TopGenesisOido.h"

TopGenesisOido::TopGenesisOido()
    : juce::AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                             .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    an.setHalfLife (20.0);          // lo de hace 20 s pesa la mitad: sigue a la parte de la cancion que suena
    an.prepare (sr);
    startTimerHz (3);
}
TopGenesisOido::~TopGenesisOido() { stopTimer(); }

bool TopGenesisOido::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return l.getMainInputChannelSet() == out;
}

void TopGenesisOido::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate > 1000 ? sampleRate : 48000.0;
    const juce::SpinLock::ScopedLockType sl (lock);
    an.prepare (sr);
    mono.assign ((size_t) std::max (64, samplesPerBlock), 0.0f);
}

void TopGenesisOido::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buf.getNumSamples(), ch = getTotalNumInputChannels();
    for (int c = ch; c < getTotalNumOutputChannels(); ++c) buf.clear (c, 0, n);
    if (n <= 0 || ch <= 0) return;
    if (wantReset.exchange (false)) an.reset();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) hostBpm = *b;
    if ((int) mono.size() < n) mono.resize ((size_t) n);       // por si el host manda bloques mas grandes de lo anunciado
    double e = 0;
    for (int i = 0; i < n; ++i)
    {
        float v = buf.getSample (0, i);
        if (ch > 1) v = 0.5f * (v + buf.getSample (1, i));
        mono[(size_t) i] = v; e += (double) v * v;
    }
    if (e / n > 1e-7) lastSound = juce::Time::getMillisecondCounter();
    an.push (mono.data(), n);
    // tempo propio solo si FL no lo dice (cada 4 s)
    sinceTempo += n / sr;
    if (hostBpm <= 0 && sinceTempo > 4.0) { sinceTempo = 0; estBpm = an.estimateTempo(); }
    if (lock.tryEnter())
    {
        shared = an.summary();
        shared.bpm = hostBpm > 0 ? hostBpm : estBpm; shared.bpmFromHost = hostBpm > 0 ? 1.0 : 0.0;
        lock.exit();
    }
}

// cada tercio de segundo, mientras suena algo, le pasa a Top Genesis lo que oye
void TopGenesisOido::timerCallback()
{
    if (! isHearing()) return;
    auto s = latest();
    if (! s.valid()) return;
    s.stampMs = juce::Time::currentTimeMillis(); s.seq = ++seq;
    gen::listen::writeBridge (s);
}

//==============================================================================
// Ventana: lo que esta oyendo, sencillo y en el mismo estilo galactico de Top Genesis
namespace
{
juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
juce::Font sans (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
const juce::Colour cVoid { 0xff04030b }, cDeep { 0xff0e0a22 }, cEdge { 0xff35295e }, cText { 0xfff1ecff }, cDim { 0xff9d93c4 },
                   cCyan { 0xff62e6ff }, cViolet { 0xffa47bff }, cGold { 0xffffcf6e }, cRose { 0xffff6bb5 }, cMint { 0xff6dffc4 };

struct Btn : juce::Button
{
    explicit Btn (const juce::String& t) : juce::Button (t) {}
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (juce::Colours::black.withAlpha (down ? 0.6f : 0.42f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (over ? cGold : cEdge.brighter (0.4f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        g.setColour (over ? cGold : cText); g.setFont (sans (12.0f, true));
        g.drawFittedText (getButtonText(), getLocalBounds(), juce::Justification::centred, 1);
    }
};

class OidoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit OidoEditor (TopGenesisOido& p) : juce::AudioProcessorEditor (p), proc (p)
    {
        reset.setTooltip (U ("Empieza a escuchar de cero (por ejemplo, si cambiaste de canción)."));
        reset.onClick = [this] { proc.restart(); };
        addAndMakeVisible (reset);
        juce::Random rnd (2026121401);
        for (int i = 0; i < 160; ++i) stars.push_back ({ rnd.nextFloat() * 560.0f, rnd.nextFloat() * 330.0f, 0.4f + std::pow (rnd.nextFloat(), 3.0f) * 1.8f });
        setSize (560, 330);
        startTimerHz (4);
        timerCallback();
    }
    ~OidoEditor() override { stopTimer(); }
    void resized() override { reset.setBounds (getWidth() - 160, 22, 136, 28); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (cVoid);
        g.setGradientFill (juce::ColourGradient (cViolet.withAlpha (0.20f), 120, 200, cVoid.withAlpha (0.0f), 420, 330, true)); g.fillAll();
        g.setGradientFill (juce::ColourGradient (cRose.withAlpha (0.12f), 470, 60, cVoid.withAlpha (0.0f), 560, 260, true)); g.fillAll();
        for (auto& s : stars) { g.setColour (juce::Colours::white.withAlpha (0.25f + 0.4f * s.s / 2.2f)); g.fillEllipse (s.x, s.y, s.s, s.s); }
        g.setFont (sans (26.0f, true));
        g.setGradientFill (juce::ColourGradient (cGold, 24, 20, cRose, 300, 50, false));
        g.drawText (U ("TOP GÉNESIS OÍDO"), 24, 14, 360, 34, juce::Justification::centredLeft, false);
        g.setFont (sans (11.5f)); g.setColour (cDim);
        g.drawText (U ("AnalogHM  ·  escucha tu canción y se la cuenta a Top Génesis"), 26, 46, 420, 16, juce::Justification::centredLeft, false);
        // panel
        const juce::Rectangle<float> pr { 16, 74, 528, 240 };
        g.setColour (cDeep.withAlpha (0.85f)); g.fillRoundedRectangle (pr, 14.0f);
        g.setColour (cGold.withAlpha (0.35f)); g.drawRoundedRectangle (pr.reduced (0.5f), 14.0f, 1.0f);
        const bool on = proc.isHearing();
        g.setColour (on ? cMint : cDim); g.fillEllipse (32, 90, 8, 8);
        g.setFont (sans (12.5f, true));
        g.drawText (on ? U ("Escuchando la canción") : U ("Esperando música: dale play en FL Studio"), 46, 84, 400, 20, juce::Justification::centredLeft, false);
        if (rd.ok)
        {
            g.setFont (sans (30.0f, true)); g.setGradientFill (juce::ColourGradient (cGold, 32, 120, cRose, 330, 150, false));
            g.drawText (rd.root >= 0 ? U (gen::listen::keyName (rd).c_str()) : U ("Tono sin definir"), 32, 110, 480, 36, juce::Justification::centredLeft, false);
            g.setFont (sans (12.0f)); g.setColour (cDim);
            if (rd.root >= 0) g.drawText (U ("Notas: ") + U (gen::listen::scaleNotes (rd).c_str()), 32, 146, 480, 16, juce::Justification::centredLeft, false);
            juce::StringArray tags;
            if (rd.bpm > 30) tags.add (juce::String (juce::roundToInt (rd.bpm)) + " BPM");
            if (rd.energetic) tags.add (U ("con energía")); else if (rd.calm) tags.add ("tranquila");
            if (rd.dark) tags.add ("oscura"); else if (rd.bright) tags.add ("brillante");
            if (rd.busy) tags.add (U ("mucho ritmo")); else if (rd.sparse) tags.add ("con huecos");
            if (! rd.genres.empty() && rd.bpm > 30) tags.add (U ("suena a ") + U (gen::ai::genreName (rd.genres[0].first)));
            g.setFont (sans (13.0f, true)); g.setColour (cText);
            g.drawFittedText (tags.joinIntoString (U ("  ·  ")), juce::Rectangle<int> (32, 168, 490, 18), juce::Justification::centredLeft, 1);
            const char* zn[] { "GRAVES", "MEDIOS", "AGUDOS" };
            const juce::Colour zc[] { cRose, cViolet, cCyan };
            for (int z = 0; z < 3; ++z)
            {
                const float y = 196.0f + (float) z * 18.0f;
                const float fill = juce::jlimit (0.04f, 1.0f, 1.0f - rd.deficit[z] / 18.0f);
                const bool gap = z == 0 ? rd.lowGap : z == 1 ? rd.midGap : rd.highGap;
                g.setFont (sans (11.0f, true)); g.setColour (cDim); g.drawText (zn[z], juce::Rectangle<float> (32, y, 64, 14), juce::Justification::centredLeft, false);
                g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillRoundedRectangle (100, y + 3, 300, 9, 4.5f);
                g.setColour (zc[z]); g.fillRoundedRectangle (100, y + 3, 300 * fill, 9, 4.5f);
                g.setFont (sans (11.0f, gap)); g.setColour (gap ? cGold : cDim);
                g.drawText (gap ? U ("hay espacio") : U ("lleno"), juce::Rectangle<float> (410, y, 100, 14), juce::Justification::centredLeft, false);
            }
        }
        g.setFont (sans (12.0f)); g.setColour (cText.withAlpha (0.85f));
        g.drawFittedText (U ("Abre Top Génesis y pulsa ESCUCHAR TU CANCIÓN: ahí verás las ideas de sonidos para esta canción. Este plugin no cambia tu audio."),
                          juce::Rectangle<int> (32, 256, 496, 48), juce::Justification::centredLeft, 3);
    }
private:
    void timerCallback() override { rd = gen::listen::read (proc.latest()); repaint(); }
    struct Star { float x, y, s; };
    TopGenesisOido& proc;
    Btn reset { U ("EMPEZAR DE NUEVO") };
    gen::listen::Reading rd;
    std::vector<Star> stars;
};
} // namespace

juce::AudioProcessorEditor* TopGenesisOido::createEditor() { return new OidoEditor (*this); }

#ifndef TOPGENESISOIDO_NO_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopGenesisOido(); }
#endif
