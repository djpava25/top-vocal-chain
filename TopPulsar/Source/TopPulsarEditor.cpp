#include "TopPulsarEditor.h"

namespace psui
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi, k2Pi = juce::MathConstants<float>::twoPi;

namespace C
{
    const juce::Colour voidc { 0xff03050c }, deep { 0xff0b1224 }, edge { 0xff2a3a5c },
                       text { 0xffeaf3ff }, dim { 0xff8ea0bf }, faint { 0xff4a5a78 },
                       beam { 0xff6fe9ff }, violet { 0xff9d7bff }, gold { 0xffffd27a }, rose { 0xffff5fb1 };
}
static juce::Font sans (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
static float sq (float v) { return v * v; }
static float hashf (int x, int y, int s)
{
    juce::uint32 h = (juce::uint32) x * 374761393u + (juce::uint32) y * 668265263u + (juce::uint32) s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
    return (float) (h & 0xffffffu) / 16777215.0f;
}
static float vnoise (float x, float y, int s)
{
    const int xi = (int) std::floor (x), yi = (int) std::floor (y);
    float fx = x - (float) xi, fy = y - (float) yi;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    const float a = hashf (xi, yi, s), b = hashf (xi + 1, yi, s), c = hashf (xi, yi + 1, s), d = hashf (xi + 1, yi + 1, s);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static float fbm (float x, float y, int s)
{
    float sum = 0, amp = 0.5f;
    for (int o = 0; o < 5; ++o) { sum += amp * vnoise (x, y, s + o * 31); x = x * 2.07f + 3.1f; y = y * 2.07f + 5.3f; amp *= 0.5f; }
    return sum;
}
static void glow (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col, float a)
{
    if (a <= 0.001f || r <= 0.5f) return;
    g.setGradientFill (juce::ColourGradient (col.withAlpha (juce::jlimit (0.0f, 1.0f, a)), c.x, c.y, col.withAlpha (0.0f), c.x + r, c.y, true));
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
}
static void glass (juce::Graphics& g, juce::Rectangle<float> r, float rad = 14.0f)
{
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0, 3), rad);
    g.setGradientFill (juce::ColourGradient (C::deep.brighter (0.25f).withAlpha (0.70f), r.getX(), r.getY(), C::deep.withAlpha (0.88f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setGradientFill (juce::ColourGradient (C::beam.withAlpha (0.35f), r.getX(), r.getY(), C::violet.withAlpha (0.08f), r.getRight(), r.getBottom(), false));
    g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
}

// centro del pulsar y del VU
static const juce::Point<float> kCore { 500.0f, 318.0f };
static constexpr float kArcR = 196.0f, kArcA0 = -0.92f, kArcA1 = 0.92f;   // arco del VU (radianes desde arriba)

//==============================================================================
// Fondo: nebulosa fria (azul y violeta), estrellas, y los pulsos de radio del pulsar como anillos
static juce::Image makeSpace (int W, int H, float k)
{
    const int w = W / 3, h = H / 3;
    juce::Image neb (juce::Image::RGB, w, h, true);
    {
        juce::Image::BitmapData bd (neb, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const float u = (float) x / (float) w, v = (float) y / (float) h;
                const float q = fbm (u * 2.2f, v * 2.0f, 17);
                const float n = fbm (u * 3.0f + 2.0f * q, v * 2.4f + 1.6f * q, 41);
                const float n2 = fbm (u * 4.2f + 5.0f, v * 3.0f + 1.2f * q, 73);
                const float a = juce::jlimit (0.0f, 1.0f, (n - 0.38f) * 2.3f) * std::exp (-(sq (u - 0.22f) / 0.09f + sq (v - 0.62f) / 0.30f));
                const float b = juce::jlimit (0.0f, 1.0f, (n2 - 0.40f) * 2.4f) * std::exp (-(sq (u - 0.82f) / 0.08f + sq (v - 0.30f) / 0.25f));
                const float c = std::exp (-(sq (u - 0.5f) / 0.03f + sq (v - 0.5f) / 0.05f)) * 0.5f;
                const float r = 4 + a * 70 + b * 150 + c * 30, gg = 6 + a * 120 + b * 50 + c * 60, bb = 14 + a * 200 + b * 190 + c * 110;
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r * 0.5f), (juce::uint8) juce::jmin (255.0f, gg * 0.5f), (juce::uint8) juce::jmin (255.0f, bb * 0.5f)));
            }
    }
    juce::Image img (juce::Image::RGB, (int) (W * k), (int) (H * k), true);
    juce::Graphics g (img);
    g.addTransform (juce::AffineTransform::scale (k));
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
    juce::Random rnd (2026121212);
    for (int i = 0; i < 1100; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
        const float m = std::pow (rnd.nextFloat(), 3.2f), s = 0.5f + m * 1.6f, tint = rnd.nextFloat();
        const auto col = tint < 0.25f ? juce::Colour (0xffc8e6ff) : tint < 0.35f ? juce::Colour (0xffffe6c8) : juce::Colours::white;
        g.setColour (col.withAlpha (0.2f + 0.8f * m)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    for (int i = 0; i < 7; ++i)
    {
        const float r = 120.0f + 40.0f * (float) i;
        g.setColour ((i % 2 ? C::violet : C::beam).withAlpha (0.055f - 0.006f * (float) i));
        g.drawEllipse (kCore.x - r, kCore.y - r * 0.9f, 2 * r, 1.8f * r, 1.2f);
    }
    return img;
}

//==============================================================================
LnF::LnF()
{
    setColour (juce::ComboBox::backgroundColourId, C::deep);
    setColour (juce::ComboBox::textColourId, C::text);
    setColour (juce::ComboBox::outlineColourId, C::edge);
    setColour (juce::ComboBox::arrowColourId, C::beam);
    setColour (juce::PopupMenu::backgroundColourId, C::deep);
    setColour (juce::PopupMenu::textColourId, C::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C::beam.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, C::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf00b1224));
    setColour (juce::TooltipWindow::textColourId, C::text);
    setColour (juce::TooltipWindow::outlineColourId, C::edge);
}

// Perilla "planeta": esfera oscura iluminada de lado, anillo de orbita con la escala 0-100 y una luna que marca
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float R = (float) std::min (w, h) * 0.5f - 4.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const bool big = R > 70.0f;
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float ang = a0 + pos * (a1 - a0);
    const float tr = R - (big ? 22.0f : 6.0f);
    if (big)
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 10.0f, rr = R - 8.0f;
            const juce::Point<float> p (cx + std::sin (a) * rr, cy - std::cos (a) * rr);
            g.setFont (sans (12.0f, true)); g.setColour ((float) i / 10.0f <= pos + 0.001f ? col.interpolatedWith (juce::Colours::white, 0.35f) : C::faint);
            g.drawText (juce::String (i * 10), juce::Rectangle<float> (p.x - 14, p.y - 8, 28, 16), juce::Justification::centred, false);
        }
    for (int i = 0; i <= 50; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 50.0f, maj = (i % 5 == 0) ? 1.0f : 0.0f;
        const float r0 = tr + 3.0f, r1 = tr + (maj > 0 ? 8.0f : 5.0f);
        g.setColour (juce::Colours::white.withAlpha (maj > 0 ? 0.32f : 0.12f));
        g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0, cx + std::sin (a) * r1, cy - std::cos (a) * r1, 1.0f);
    }
    juce::Path bg; bg.addCentredArc (cx, cy, tr, tr, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.strokePath (bg, juce::PathStrokeType (big ? 6.0f : 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (pos > 0.002f)
    {
        juce::Path arc; arc.addCentredArc (cx, cy, tr, tr, 0, a0, ang, true);
        g.setColour (col.withAlpha (0.16f)); g.strokePath (arc, juce::PathStrokeType (big ? 16.0f : 10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (col.withMultipliedSaturation (0.6f), cx - tr, cy + tr, col, cx + tr, cy - tr, false));
        g.strokePath (arc, juce::PathStrokeType (big ? 3.5f : 2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // planeta: lado iluminado hacia donde apunta la perilla
    const float rb = tr * (big ? 0.70f : 0.66f);
    const juce::Point<float> lit (cx + std::sin (ang) * rb * 0.55f, cy - std::cos (ang) * rb * 0.55f);
    glow (g, { cx, cy }, rb * 1.4f, col, 0.18f);
    g.setGradientFill (juce::ColourGradient (col.interpolatedWith (juce::Colour (0xff20304e), 0.55f), lit.x, lit.y, juce::Colour (0xff02040a), cx - (lit.x - cx) * 1.2f, cy - (lit.y - cy) * 1.2f, true));
    g.fillEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    // bandas del planeta
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip; clip.addEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb); g.reduceClipRegion (clip);
        for (int b = -2; b <= 2; ++b)
        {
            g.setColour (juce::Colours::white.withAlpha (0.035f));
            g.fillRect (juce::Rectangle<float> (cx - rb, cy + (float) b * rb * 0.34f - rb * 0.06f, 2 * rb, rb * 0.09f));
        }
    }
    g.setColour (col.withAlpha (0.55f)); g.drawEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb, 1.3f);
    // luna (indicador)
    const juce::Point<float> head (cx + std::sin (ang) * tr, cy - std::cos (ang) * tr);
    glow (g, head, big ? 15.0f : 9.0f, col, 0.9f);
    g.setColour (juce::Colours::white); g.fillEllipse (head.x - (big ? 4.0f : 2.6f), head.y - (big ? 4.0f : 2.6f), big ? 8.0f : 5.2f, big ? 8.0f : 5.2f);
    const juce::Point<float> in (cx + std::sin (ang) * rb * 0.25f, cy - std::cos (ang) * rb * 0.25f), out (cx + std::sin (ang) * rb * 0.9f, cy - std::cos (ang) * rb * 0.9f);
    g.setColour (juce::Colours::white.withAlpha (0.85f)); g.drawLine (in.x, in.y, out.x, out.y, big ? 2.4f : 1.6f);
}

void LnF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (b.isMouseOver (true) ? C::beam : C::edge.brighter (0.3f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    juce::Path tri; const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (C::beam); g.fillPath (tri);
}
void LnF::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (14, 0, b.getWidth() - 36, b.getHeight()); l.setFont (getComboBoxFont (b)); }
juce::Font LnF::getComboBoxFont (juce::ComboBox&) { return sans (14.0f); }
juce::Font LnF::getPopupMenuFont() { return sans (14.0f); }
void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h) { g.fillAll (C::deep); g.setColour (C::edge); g.drawRect (0, 0, w, h); }

//==============================================================================
// boton tipo pildora (radio de un grupo o interruptor)
struct Pill : juce::Button
{
    juce::Colour acc = C::beam; float fontH = 12.5f;
    explicit Pill (const juce::String& t) : juce::Button (t) {}
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float rad = r.getHeight() * 0.5f;
        const bool lit = getToggleState();
        if (lit) glow (g, r.getCentre(), r.getWidth() * 0.6f, acc, 0.16f);
        g.setColour (juce::Colours::black.withAlpha (down ? 0.6f : 0.42f)); g.fillRoundedRectangle (r, rad);
        g.setColour (lit ? acc : C::edge.brighter (over ? 0.6f : 0.25f)); g.drawRoundedRectangle (r, rad, lit ? 1.5f : 1.0f);
        const juce::Point<float> pl (r.getX() + rad, r.getCentreY());
        if (lit) glow (g, pl, 8.0f, acc, 0.8f);
        g.setColour (lit ? juce::Colours::white : C::faint); g.fillEllipse (pl.x - 2.5f, pl.y - 2.5f, 5, 5);
        g.setColour (lit ? acc.interpolatedWith (juce::Colours::white, 0.35f) : (over ? C::text : C::dim));
        g.setFont (sans (fontH, lit)); g.drawFittedText (getButtonText(), getLocalBounds().withTrimmedLeft ((int) (rad * 1.6f)).reduced (4, 0), juce::Justification::centred, 1);
    }
};

// grupo de pildoras unido a un parametro de opciones
struct ChoiceRow : juce::Component, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
    APVTS& st; juce::String id; juce::OwnedArray<Pill> pills;
    ChoiceRow (APVTS& s, const juce::String& pid, const juce::StringArray& labels, juce::Colour acc) : st (s), id (pid)
    {
        for (int i = 0; i < labels.size(); ++i)
        {
            auto* p = pills.add (new Pill (labels[i])); p->acc = acc;
            p->onClick = [this, i] { if (auto* prm = st.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i)); refresh(); };
            addAndMakeVisible (p);
        }
        st.addParameterListener (id, this); refresh();
    }
    ~ChoiceRow() override { st.removeParameterListener (id, this); }
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { refresh(); }
    void refresh() { const int v = (int) std::lround (st.getRawParameterValue (id)->load()); for (int i = 0; i < pills.size(); ++i) pills[i]->setToggleState (i == v, juce::dontSendNotification); }
    void resized() override
    {
        const int n = pills.size(), gap = 8; const int w = (getWidth() - gap * (n - 1)) / n;
        for (int i = 0; i < n; ++i) pills[i]->setBounds (i * (w + gap), 0, w, getHeight());
    }
};

struct Knob : juce::Component
{
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String title, sub; std::function<juce::String (float)> fmt; juce::Colour col;
    Knob (APVTS& st, const juce::String& id, juce::String t, juce::String subtitle, juce::Colour c, std::function<juce::String (float)> f)
        : title (std::move (t)), sub (std::move (subtitle)), fmt (std::move (f)), col (c)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (kPi * 1.25f, kPi * 2.75f, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, c);
        slider.setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        slider.setDoubleClickReturnValue (true, (double) st.getParameter (id)->convertFrom0to1 (st.getParameter (id)->getDefaultValue()));
        addAndMakeVisible (slider);
        att = std::make_unique<APVTS::SliderAttachment> (st, id, slider);
        slider.onValueChange = [this] { repaint(); };
    }
    void resized() override
    {
        auto r = getLocalBounds();
        r.removeFromTop (24); r.removeFromBottom (22);
        const int s = std::min (r.getWidth(), r.getHeight());
        slider.setBounds (r.withSizeKeepingCentre (s, s));
    }
    void paint (juce::Graphics& g) override
    {
        const bool big = getWidth() > 160;
        g.setFont (sans (big ? 15.0f : 11.5f, true)); g.setColour (C::text);
        g.drawText (title, getLocalBounds().removeFromTop (20), juce::Justification::centred, false);
        auto b = getLocalBounds().removeFromBottom (22);
        g.setFont (sans (big ? 14.0f : 12.0f, true)); g.setColour (col.interpolatedWith (juce::Colours::white, 0.4f));
        g.drawText (fmt ((float) slider.getValue()), b, juce::Justification::centred, false);
    }
};

//==============================================================================
class MainView : public juce::Component
{
public:
    explicit MainView (TopPulsarProcessor& p) : proc (p),
        gain (p.apvts, "gain", "GAIN", "", C::gold, [] (float v) { const double d = pulsar::gainDb (v) - 0.0; return juce::String (v, 1) + "   (" + (d >= 0 ? "+" : "") + juce::String (d, 1) + " dB)"; }),
        peak (p.apvts, "peak", "PEAK REDUCTION", "", C::beam, [] (float v) { return juce::String (v, 1); }),
        emph (p.apvts, "emph", U ("AGUDOS · R37"), "", C::violet, [] (float v) { return v < 0.05f ? juce::String ("plano") : "+" + juce::String (pulsar::emphDb (v), 1) + " dB"; }),
        mix (p.apvts, "mix", "MIX", "", C::rose, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; }),
        mode (p.apvts, "mode", { "COMPRESS", "LIMIT" }, C::beam),
        meter (p.apvts, "meter", { "GR", "+4", "+10" }, C::gold),
        unit (p.apvts, "unit", { U ("CLÁSICA"), "LIMPIA", "OSCURA" }, C::violet),
        power ("POWER")
    {
        bg = makeSpace (TopPulsarEditor::W, TopPulsarEditor::H, 2.0f);
        for (auto* c : std::initializer_list<juce::Component*> { &gain, &peak, &emph, &mix, &mode, &meter, &unit, &power, &presets })
            addAndMakeVisible (c);
        gain.slider.setTooltip (U ("Volumen de salida. No cambia la compresión. Cerca de 40 = misma ganancia que entra."));
        peak.slider.setTooltip (U ("Cuánta luz llega a la celda óptica: más = más compresión. Con -18 dBFS, 50 da unos 3 dB."));
        emph.slider.setTooltip (U ("El ajuste de atrás del equipo (R37): hace que los agudos compriman más. De fábrica: plano."));
        mix.slider.setTooltip (U ("Mezcla con la señal sin procesar (compresión en paralelo)."));
        for (auto* pl : unit.pills) pl->setTooltip (U ("Carácter medido en unidades reales: Clásica (la del medio), Limpia (menos distorsión), Oscura (más 3er armónico y menos agudos)."));
        power.acc = C::gold; power.setClickingTogglesState (true);
        powerAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "power", power);
        for (int i = 0; i < p.getNumPrograms(); ++i) presets.addItem (p.getProgramName (i), i + 1);
        presets.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
        presets.onChange = [this] { const int i = presets.getSelectedId() - 1; if (i >= 0) proc.setCurrentProgram (i); };
        gain.setBounds (40, 140, 270, 330);
        peak.setBounds (690, 140, 270, 330);
        meter.setBounds (390, 448, 220, 28);
        mode.setBounds (60, 538, 250, 34);
        unit.setBounds (330, 538, 340, 34);
        emph.setBounds (700, 500, 120, 112);
        mix.setBounds (840, 500, 120, 112);
        presets.setBounds (626, 26, 240, 30);
        power.setBounds (880, 26, 90, 30);
    }

    void tick()
    {
        const float dt = 1.0f / 30.0f;
        t += dt;
        const int m = (int) std::lround (proc.apvts.getRawParameterValue ("meter")->load());
        const bool on = proc.apvts.getRawParameterValue ("power")->load() > 0.5f;
        const float gr = on ? proc.grDb.load() : 0.0f;
        float vu;
        if (m == 0) vu = -gr;
        else { const float rms = proc.outRms.load(); vu = 20.0f * std::log10 (rms + 1e-9f) + 3.0103f + (m == 1 ? 18.0f : 12.0f); }
        vu = juce::jlimit (-22.0f, 4.0f, vu);
        needle += (vu - needle) * (1.0f - std::exp (-dt / 0.09f));       // aguja de VU (~300 ms al 99 %)
        light += (gr - light) * (1.0f - std::exp (-dt / 0.05f));
        rot += dt * (0.8f + 0.25f * light);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageTransformed (bg, juce::AffineTransform::scale (0.5f));
        // cabecera
        g.setFont (sans (30.0f, true)); g.setColour (C::text);
        g.drawText ("TOP PULSAR", 40, 18, 300, 36, juce::Justification::centredLeft, false);
        g.setFont (sans (12.5f)); g.setColour (C::dim);
        g.drawText (U ("AnalogHM  ·  amplificador nivelador óptico a válvulas"), 42, 52, 400, 18, juce::Justification::centredLeft, false);
        glass (g, { 30.0f, 518.0f, 660.0f, 74.0f }, 16.0f);
        g.setFont (sans (10.5f, true)); g.setColour (C::dim);
        g.drawText ("MODO", 60, 522, 250, 14, juce::Justification::centred, false);
        g.drawText ("UNIDAD", 330, 522, 340, 14, juce::Justification::centred, false);
        g.drawText ("METER", 390, 432, 220, 14, juce::Justification::centred, false);
        drawMeter (g);
        drawPulsar (g);
    }

private:
    // posicion de la aguja en la escala de VU (proporcional a la tension, como un VU de verdad)
    static float vuPos (float db) { const float lo = std::pow (10.0f, -22.0f / 20.0f), hi = std::pow (10.0f, 3.0f / 20.0f); return juce::jlimit (0.0f, 1.04f, (std::pow (10.0f, db / 20.0f) - lo) / (hi - lo)); }
    static juce::Point<float> onArc (float pos, float r) { const float a = kArcA0 + (kArcA1 - kArcA0) * pos; return { kCore.x + std::sin (a) * r, kCore.y - std::cos (a) * r }; }
    void drawMeter (juce::Graphics& g)
    {
        // arco del VU sobre el pulsar
        juce::Path arc; arc.addCentredArc (kCore.x, kCore.y, kArcR, kArcR, 0, kArcA0, kArcA1, true);
        g.setColour (juce::Colours::white.withAlpha (0.10f)); g.strokePath (arc, juce::PathStrokeType (2.0f));
        juce::Path red; red.addCentredArc (kCore.x, kCore.y, kArcR, kArcR, 0, kArcA0 + (kArcA1 - kArcA0) * vuPos (0.0f), kArcA1, true);
        g.setColour (C::rose.withAlpha (0.75f)); g.strokePath (red, juce::PathStrokeType (3.0f));
        const float marks[] { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
        for (float d : marks)
        {
            const float p = vuPos (d);
            const auto a = onArc (p, kArcR - 2), b = onArc (p, kArcR + 10), lab = onArc (p, kArcR + 24);
            g.setColour (d > 0 ? C::rose : C::text.withAlpha (0.75f)); g.drawLine (a.x, a.y, b.x, b.y, 1.4f);
            g.setFont (sans (12.0f, true));
            g.drawText ((d > 0 ? "+" : "") + juce::String ((int) d), juce::Rectangle<float> (lab.x - 16, lab.y - 8, 32, 16), juce::Justification::centred, false);
        }
        for (int i = 0; i <= 40; ++i)
        {
            const float p = (float) i / 40.0f; const auto a = onArc (p, kArcR - 1), b = onArc (p, kArcR + 4);
            g.setColour (juce::Colours::white.withAlpha (0.18f)); g.drawLine (a.x, a.y, b.x, b.y, 0.8f);
        }
        const int m = (int) std::lround (proc.apvts.getRawParameterValue ("meter")->load());
        g.setFont (sans (11.0f, true)); g.setColour (C::dim);
        g.drawText (m == 0 ? U ("REDUCCIÓN (dB)") : (m == 1 ? U ("SALIDA  ·  0 VU = +4 dBu") : U ("SALIDA  ·  0 VU = +10 dBu")),
                    juce::Rectangle<float> (kCore.x - 120, kCore.y - kArcR - 52, 240, 14), juce::Justification::centred, false);
        // el haz que marca: sale del pulsar y toca la escala
        const float p = vuPos (needle);
        const auto tip = onArc (p, kArcR + 6), base = onArc (p, 40.0f);
        const auto ncol = needle > 0.0f ? C::rose : C::gold;
        juce::Path beam; const float a = kArcA0 + (kArcA1 - kArcA0) * p;
        const juce::Point<float> nrm (std::cos (a), std::sin (a));
        beam.startNewSubPath (base.x - nrm.x * 5, base.y - nrm.y * 5); beam.lineTo (tip.x, tip.y); beam.lineTo (base.x + nrm.x * 5, base.y + nrm.y * 5); beam.closeSubPath();
        g.setGradientFill (juce::ColourGradient (ncol.withAlpha (0.0f), base.x, base.y, ncol.withAlpha (0.9f), tip.x, tip.y, false));
        g.fillPath (beam);
        g.setColour (juce::Colours::white.withAlpha (0.9f)); g.drawLine (base.x, base.y, tip.x, tip.y, 1.3f);
        glow (g, tip, 12.0f, ncol, 0.9f);
        g.setFont (sans (22.0f, true)); g.setColour (C::text);
        const juce::String val = m == 0 ? juce::String (-needle, 1) + " dB" : (needle >= 0 ? "+" : "") + juce::String (needle, 1) + " VU";
        g.drawText (val, juce::Rectangle<float> (kCore.x - 90, kCore.y + 72, 180, 28), juce::Justification::centred, false);
    }
    void drawPulsar (juce::Graphics& g)
    {
        const float k = juce::jlimit (0.0f, 1.0f, light / 18.0f);                 // brillo = luz de la celda
        // dos haces que giran (la luz del panel); se abren y brillan mas con la compresion
        for (int s = 0; s < 2; ++s)
        {
            const float a = rot + (float) s * kPi, spread = 0.10f + 0.14f * k, len = 150.0f + 70.0f * k;
            juce::Path b;
            b.startNewSubPath (kCore);
            b.lineTo (kCore.x + std::cos (a - spread) * len, kCore.y + std::sin (a - spread) * len * 0.55f);
            b.lineTo (kCore.x + std::cos (a + spread) * len, kCore.y + std::sin (a + spread) * len * 0.55f);
            b.closeSubPath();
            g.setGradientFill (juce::ColourGradient (C::beam.withAlpha (0.20f + 0.45f * k), kCore.x, kCore.y, C::beam.withAlpha (0.0f), kCore.x + std::cos (a) * len, kCore.y + std::sin (a) * len * 0.55f, false));
            g.fillPath (b);
        }
        glow (g, kCore, 90.0f + 50.0f * k, C::violet, 0.25f + 0.25f * k);
        glow (g, kCore, 46.0f + 30.0f * k, C::beam, 0.45f + 0.5f * k);
        const float r = 15.0f + 3.0f * std::sin (t * 9.0f) * k;
        g.setGradientFill (juce::ColourGradient (juce::Colours::white, kCore.x, kCore.y, C::beam.interpolatedWith (C::violet, 0.3f), kCore.x + r, kCore.y, true));
        g.fillEllipse (kCore.x - r, kCore.y - r, 2 * r, 2 * r);
        // pulso: un anillo que sale cada vuelta
        const float ph = std::fmod (rot / kPi, 1.0f);
        g.setColour (C::beam.withAlpha ((1.0f - ph) * (0.15f + 0.4f * k)));
        g.drawEllipse (kCore.x - 20 - 60 * ph, kCore.y - (20 + 60 * ph) * 0.9f, 2 * (20 + 60 * ph), 1.8f * (20 + 60 * ph), 1.5f);
    }

    TopPulsarProcessor& proc;
    juce::Image bg;
    Knob gain, peak, emph, mix;
    ChoiceRow mode, meter, unit;
    Pill power;
    std::unique_ptr<APVTS::ButtonAttachment> powerAtt;
    juce::ComboBox presets;
    float t = 0, needle = 0, light = 0, rot = 0;
};
} // namespace psui

//==============================================================================
TopPulsarEditor::TopPulsarEditor (TopPulsarProcessor& p) : juce::AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    view = std::make_unique<psui::MainView> (p);
    addAndMakeVisible (*view);
    view->setBounds (0, 0, W, H);
    // la ventana se agranda o achica a cualquier tamano (del 40 % al 200 %) sin deformarse; recuerda el ultimo tamano
    setResizable (true, true);
    setResizeLimits (W * 2 / 5, H * 2 / 5, W * 2, H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    double scale = (double) p.apvts.state.getProperty ("uiScale", 0.0);
    if (scale < 0.4 || scale > 2.0)
    {
        scale = 0.9;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (0.4, 0.9, (d->userArea.getWidth() - 40) / (double) W);
    }
    setSize (juce::roundToInt (W * scale), juce::roundToInt (H * scale));
    ready = true;
    startTimerHz (30);
}
TopPulsarEditor::~TopPulsarEditor() { stopTimer(); setLookAndFeel (nullptr); }
void TopPulsarEditor::tickNow() { view->tick(); }
void TopPulsarEditor::paint (juce::Graphics& g) { g.fillAll (psui::C::voidc); }
void TopPulsarEditor::resized()
{
    const float s = std::min ((float) getWidth() / (float) W, (float) getHeight() / (float) H);
    const float x = ((float) getWidth() - W * s) * 0.5f, y = ((float) getHeight() - H * s) * 0.5f;
    view->setTransform (juce::AffineTransform::scale (s).translated (x, y));
    if (ready) proc.apvts.state.setProperty ("uiScale", (double) s, nullptr);
}
