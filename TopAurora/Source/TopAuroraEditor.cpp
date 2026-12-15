#include "TopAuroraEditor.h"

namespace auui
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi, k2Pi = juce::MathConstants<float>::twoPi;

namespace C
{
    const juce::Colour voidc { 0xff03050c }, deep { 0xff0b1224 }, edge { 0xff2a3a5c },
                       text { 0xffeaf3ff }, dim { 0xff8ea0bf }, faint { 0xff4a5a78 },
                       beam { 0xff6fe9ff }, violet { 0xff9d7bff }, gold { 0xffffd27a }, rose { 0xffff5fb1 },
                       aurora { 0xff5dffb0 };
    // color de cada modo: NOVA, NEBULOSA, ETER, COLAPSO, DESTELLO
    const juce::Colour mode[5] { juce::Colour (0xffff8a3d), juce::Colour (0xff4dff9a), juce::Colour (0xff4fa8ff), juce::Colour (0xffffc83d), juce::Colour (0xffb06bff) };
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
            g.drawText (juce::String (juce::roundToInt (s.getMinimum() + (s.getMaximum() - s.getMinimum()) * i / 10.0)), juce::Rectangle<float> (p.x - 14, p.y - 8, 28, 16), juce::Justification::centred, false);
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
// Fondo: cielo de otro planeta (nebulosa verde y violeta, estrellas) y abajo el borde de un planeta oscuro
static constexpr float kHorizonY = 470.0f;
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
                const float q = fbm (u * 2.0f, v * 2.2f, 23);
                const float n = fbm (u * 3.1f + 1.8f * q, v * 2.5f + 1.4f * q, 57);
                const float n2 = fbm (u * 4.0f + 7.0f, v * 3.2f + 1.1f * q, 91);
                const float a = juce::jlimit (0.0f, 1.0f, (n - 0.40f) * 2.2f) * std::exp (-(sq (u - 0.18f) / 0.06f + sq (v - 0.35f) / 0.20f));
                const float b = juce::jlimit (0.0f, 1.0f, (n2 - 0.40f) * 2.4f) * std::exp (-(sq (u - 0.85f) / 0.07f + sq (v - 0.40f) / 0.22f));
                const float c = std::exp (-(sq (u - 0.5f) / 0.12f + sq (v - 0.28f) / 0.03f)) * 0.35f;
                const float r = 4 + a * 30 + b * 150 + c * 20, gg = 7 + a * 150 + b * 40 + c * 90, bb = 14 + a * 120 + b * 210 + c * 90;
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r * 0.45f), (juce::uint8) juce::jmin (255.0f, gg * 0.45f), (juce::uint8) juce::jmin (255.0f, bb * 0.45f)));
            }
    }
    juce::Image img (juce::Image::RGB, (int) (W * k), (int) (H * k), true);
    juce::Graphics g (img);
    g.addTransform (juce::AffineTransform::scale (k));
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
    juce::Random rnd (2026121515);
    for (int i = 0; i < 1000; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * kHorizonY;
        const float m = std::pow (rnd.nextFloat(), 3.2f), s = 0.5f + m * 1.6f, tint = rnd.nextFloat();
        const auto col = tint < 0.25f ? juce::Colour (0xffc8ffe6) : tint < 0.35f ? juce::Colour (0xffffe6c8) : juce::Colours::white;
        g.setColour (col.withAlpha (0.2f + 0.8f * m)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    // planeta: un arco enorme y oscuro con atmosfera fina
    const float R = 2400.0f, cx = (float) W * 0.5f, cy = kHorizonY + R;
    g.setGradientFill (juce::ColourGradient (C::aurora.withAlpha (0.22f), cx, kHorizonY - 8, C::aurora.withAlpha (0.0f), cx, kHorizonY - 70, false));
    g.fillEllipse (cx - R - 20, cy - R - 40, 2 * R + 40, 2 * R + 40);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0b1a22), cx, kHorizonY, juce::Colour (0xff010205), cx, (float) H, false));
    g.fillEllipse (cx - R, cy - R, 2 * R, 2 * R);
    g.setColour (C::aurora.withAlpha (0.45f)); g.drawEllipse (cx - R, cy - R, 2 * R, 2 * R, 1.2f);
    return img;
}

//==============================================================================
// Gema de luz de un modo: cuadros concentricos (ondas) que laten cuando el modo esta encendido
struct ModeGem : juce::Button
{
    juce::Colour col; float phase = 0, act = 0;
    explicit ModeGem (const juce::String& t, juce::Colour c) : juce::Button (t), col (c) {}
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (6.0f);
        const bool lit = getToggleState();
        if (lit) glow (g, r.getCentre(), r.getWidth() * 0.95f, col, 0.30f + 0.25f * act);
        g.setColour (juce::Colours::black.withAlpha (0.65f)); g.fillRoundedRectangle (r.expanded (4.0f), 12.0f);
        g.setColour (C::edge.brighter (over ? 0.5f : 0.2f)); g.drawRoundedRectangle (r.expanded (4.0f), 12.0f, 1.0f);
        if (down) r = r.reduced (1.5f);
        // fondo de la gema
        g.setGradientFill (juce::ColourGradient (lit ? col.brighter (0.2f) : col.withMultipliedBrightness (0.28f), r.getCentreX(), r.getCentreY(),
                                                 lit ? col.withMultipliedBrightness (0.45f) : col.withMultipliedBrightness (0.10f), r.getX(), r.getY(), true));
        g.fillRoundedRectangle (r, 8.0f);
        // ondas concentricas que salen del centro
        const int rings = 6;
        for (int i = 0; i < rings; ++i)
        {
            float f = ((float) i + (lit ? phase : 0.0f)) / (float) rings;
            f = f - std::floor (f);
            const auto rr = r.withSizeKeepingCentre (r.getWidth() * (0.12f + 0.86f * f), r.getHeight() * (0.12f + 0.86f * f));
            const float a = lit ? (0.85f - 0.6f * f) * (0.6f + 0.4f * act) : 0.22f;
            g.setColour ((lit ? juce::Colours::white.interpolatedWith (col, 0.35f + 0.5f * f) : col.withMultipliedBrightness (0.7f)).withAlpha (a));
            g.drawRoundedRectangle (rr, 3.0f + 5.0f * f, 1.4f);
        }
        if (lit) { glow (g, r.getCentre(), r.getWidth() * 0.22f, juce::Colours::white, 0.7f); }
        // brillo de vidrio
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.22f), r.getX(), r.getY(), juce::Colours::white.withAlpha (0.0f), r.getX(), r.getCentreY(), false));
        g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.5f), 8.0f);
    }
};

//==============================================================================
class MainView : public juce::Component, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
public:
    explicit MainView (TopAuroraProcessor& p) : proc (p),
        amount (p.apvts, "amount", "CANTIDAD", "", C::aurora, [] (float v) { return juce::String (v, 1); }),
        mix (p.apvts, "mix", "MEZCLA", "", C::violet, [] (float v) { return v < 0.5f ? U ("seco") : v > 99.5f ? U ("procesado") : juce::String (juce::roundToInt (v)) + " %"; }),
        margin (p.apvts, "margin", "MARGEN", "", C::beam, [] (float v) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; }),
        release (p.apvts, "release", U ("LIBERACIÓN"), "", C::beam, [] (float v) { return juce::String (juce::roundToInt (v)) + " ms"; }),
        out (p.apvts, "out", "SALIDA", "", C::gold, [] (float v) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; }),
        sc (p.apvts, "sc", { "APAGADO", "CORTE 150", "INCLINA" }, C::beam),
        meter (p.apvts, "meter", { "IN", "GR" }, C::gold),
        ratio (p.apvts, "ratio", { "4:1", "VARIABLE" }, C::violet),
        knee (p.apvts, "knee", { "SUAVE", "DURA" }, C::violet),
        power ("POWER"), link ("ENLACE L/R")
    {
        bg = makeSpace (TopAuroraEditor::W, TopAuroraEditor::H, 2.0f);
        const auto& names = TopAuroraProcessor::modeNames();
        const char* tips[5] {
            "NOVA: las cuatro bandas se encienden y suman. Lo bajito (detalle, respiraciones, colas) sube hasta 10 dB; lo fuerte casi no cambia. No agrega distorsión.",
            "NEBULOSA: lo contrario de NOVA. Lo bajito baja y lo fuerte queda igual: limpia soplido y ruido de fondo. Con la misma CANTIDAD y MEZCLA deshace a NOVA.",
            "ÉTER: solo medios altos y agudos. Aire y brillo que se aplanan solos cuando la voz sube. Funciona mejor con poca MEZCLA (15 a 30 %).",
            "COLAPSO: compresor de una banda (4:1) para aplastar en paralelo. Baja la MEZCLA para usarlo como compresor normal.",
            "DESTELLO: una compuerta antes de COLAPSO. La sala suena gorda y se corta de golpe. Con MEZCLA en 0 solo queda la compuerta." };
        for (int i = 0; i < 5; ++i)
        {
            auto* gm = gems.add (new ModeGem (names[i], C::mode[i]));
            gm->setTooltip (U (tips[i]));
            gm->onClick = [this, i] { if (auto* prm = proc.apvts.getParameter ("mode")) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i)); refreshModes(); };
            addAndMakeVisible (gm);
        }
        for (auto* c : std::initializer_list<juce::Component*> { &amount, &mix, &margin, &release, &out, &sc, &meter, &ratio, &knee, &power, &link, &presets })
            addAndMakeVisible (c);
        amount.slider.setTooltip (U ("Cuánto trabaja. Mueve el umbral; la salida se compensa sola para que el volumen no salte."));
        mix.slider.setTooltip (U ("Mezcla con la señal original. En NEBULOSA la señal original siempre pasa: la MEZCLA dice cuánto se resta."));
        margin.slider.setTooltip (U ("Ajuste fino del umbral: + más sutil, - más extremo. En DESTELLO mueve solo el compresor, no la compuerta."));
        release.slider.setTooltip (U ("Qué tan rápido suelta. Corto = más vivo y con más bombeo; largo = más suave."));
        out.slider.setTooltip (U ("Volumen final, después de la compensación automática."));
        for (auto* pl : sc.pills) pl->setTooltip (U ("Filtro del detector (no del audio). CORTE 150: ignora los graves para que el bombo no haga bombear. INCLINA: +3 dB por octava, reacciona más a los agudos."));
        for (auto* pl : meter.pills) pl->setTooltip (U ("IN: la entrada comparada con el umbral (0 = justo en el umbral). GR: la banda más activa; en NOVA y ÉTER cuánto realza, en NEBULOSA cuánto baja y en COLAPSO y DESTELLO cuánto comprime."));
        for (auto* pl : ratio.pills) pl->setTooltip (U ("4:1 fijo, o VARIABLE: empieza en 4:1 y se vuelve limitador cuando la señal pasa mucho el umbral."));
        for (auto* pl : knee.pills) pl->setTooltip (U ("SUAVE: entra poco a poco y deja pasar el golpe. DURA: entra de golpe, más agresivo."));
        link.setTooltip (U ("Encendido: izquierda y derecha se mueven juntas y la imagen estéreo no se corre."));
        power.acc = C::rose; power.setClickingTogglesState (true);
        powerAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "power", power);
        link.acc = C::beam; link.setClickingTogglesState (true);
        linkAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "link", link);
        for (int i = 0; i < p.getNumPrograms(); ++i) presets.addItem (p.getProgramName (i), i + 1);
        presets.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
        presets.onChange = [this] { const int i = presets.getSelectedId() - 1; if (i >= 0) proc.setCurrentProgram (i); };
        proc.apvts.addParameterListener ("mode", this);
        refreshModes();

        amount.setBounds (30, 105, 260, 320);
        mix.setBounds (710, 105, 260, 320);
        for (int i = 0; i < 5; ++i) gems[i]->setBounds (296 + i * 84, 118, 80, 80);
        meter.setBounds (450, 432, 100, 26);
        sc.setBounds (40, 450, 280, 30);
        power.setBounds (790, 450, 120, 30);
        margin.setBounds (40, 506, 100, 106);
        release.setBounds (150, 506, 100, 106);
        out.setBounds (260, 506, 100, 106);
        ratio.setBounds (400, 556, 200, 28);
        knee.setBounds (630, 556, 170, 28);
        link.setBounds (830, 556, 130, 28);
        presets.setBounds (560, 26, 260, 30);
    }
    ~MainView() override { proc.apvts.removeParameterListener ("mode", this); }

    void tick()
    {
        const float dt = 1.0f / 30.0f;
        t += dt;
        const bool on = proc.apvts.getRawParameterValue ("power")->load() > 0.5f;
        const int md = (int) std::lround (proc.apvts.getRawParameterValue ("mode")->load());
        const float gr = on ? proc.grDb.load() : 0.0f, in = on ? proc.inDb.load() : -60.0f;
        const float mixv = proc.apvts.getRawParameterValue ("mix")->load() * 0.01f;
        const bool grMode = proc.apvts.getRawParameterValue ("meter")->load() > 0.5f;
        const float target = grMode ? juce::jlimit (0.0f, md <= 2 ? 12.0f : 24.0f, gr) : juce::jlimit (-40.0f, 12.0f, in);
        needle += (target - needle) * (1.0f - std::exp (-dt / 0.07f));
        // actividad de la aurora: cuanto esta realzando (NOVA, ETER), bajando (NEBULOSA) o comprimiendo (COLAPSO, DESTELLO)
        float a;
        if (! on) a = 0.0f;
        else if (md <= 2) a = juce::jlimit (0.0f, 1.0f, gr / (md == 2 ? 4.0f : 7.0f)) * (in > -80.0f ? 1.0f : 0.0f);
        else a = juce::jlimit (0.0f, 1.0f, gr / 12.0f);
        (void) mixv;
        activity += (a - activity) * (1.0f - std::exp (-dt / 0.12f));
        lastMode = md;
        for (int i = 0; i < gems.size(); ++i) { gems[i]->phase = std::fmod (t * (0.35f + 0.9f * activity), 1.0f); gems[i]->act = activity; gems[i]->repaint(); }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageTransformed (bg, juce::AffineTransform::scale (0.5f));
        const bool on = proc.apvts.getRawParameterValue ("power")->load() > 0.5f;
        drawAurora (g, on);
        g.setFont (sans (30.0f, true)); g.setColour (C::text);
        g.drawText ("TOP AURORA", 40, 18, 300, 36, juce::Justification::centredLeft, false);
        g.setFont (sans (12.5f)); g.setColour (C::dim);
        g.drawText (U ("AnalogHM  ·  realzador dinámico multibanda"), 42, 52, 400, 18, juce::Justification::centredLeft, false);
        g.setFont (sans (12.0f, true));
        for (int i = 0; i < 5; ++i)
        {
            const auto r = gems[i]->getBounds();
            g.setColour (i == lastMode ? C::mode[i].interpolatedWith (juce::Colours::white, 0.35f) : C::dim);
            g.drawText (TopAuroraProcessor::modeNames()[i], r.getX() - 10, r.getY() - 20, r.getWidth() + 20, 16, juce::Justification::centred, false);
        }
        g.setFont (sans (13.0f)); g.setColour (C::mode[juce::jlimit (0, 4, lastMode)].interpolatedWith (juce::Colours::white, 0.45f));
        g.drawText (modeHint (lastMode), 290, 204, 420, 18, juce::Justification::centred, false);
        g.setFont (sans (10.5f, true)); g.setColour (C::dim);
        g.drawText ("FILTRO SC", 40, 434, 280, 14, juce::Justification::centred, false);
        g.drawText ("min", 52, 412, 40, 14, juce::Justification::centredLeft, false);
        g.drawText ("max", 228, 412, 40, 14, juce::Justification::centredRight, false);
        g.drawText ("seco", 732, 412, 40, 14, juce::Justification::centredLeft, false);
        g.drawText ("procesado", 878, 412, 70, 14, juce::Justification::centredRight, false);
        // luz de encendido
        glow (g, { 800.0f, 465.0f }, 10.0f, C::rose, on ? 0.9f : 0.0f);
        glass (g, { 24.0f, 500.0f, 952.0f, 112.0f }, 16.0f);
        g.setFont (sans (10.5f, true)); g.setColour (C::dim);
        g.drawText ("AJUSTES", 380, 508, 580, 14, juce::Justification::centred, false);
        g.drawText ("RATIO", 400, 538, 200, 14, juce::Justification::centred, false);
        g.drawText ("RODILLA", 630, 538, 170, 14, juce::Justification::centred, false);
        g.drawText (U ("ESTÉREO"), 830, 538, 130, 14, juce::Justification::centred, false);
        drawMeter (g, on);
    }

private:
    static juce::String modeHint (int m)
    {
        switch (m)
        {
            case 1:  return U ("baja lo bajito: limpia ruido · deshace NOVA");
            case 2:  return U ("aire y brillo que se calman cuando la voz sube");
            case 3:  return U ("compresor de una banda para aplastar en paralelo");
            case 4:  return U ("compuerta + compresor: la sala se corta de golpe");
            default: return U ("sube el detalle bajito en cuatro bandas");
        }
    }
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { refreshModes(); }
    void refreshModes()
    {
        const int v = (int) std::lround (proc.apvts.getRawParameterValue ("mode")->load());
        lastMode = v;
        for (int i = 0; i < gems.size(); ++i) gems[i]->setToggleState (i == v, juce::dontSendNotification);
        repaint();
    }

    // cortinas de la aurora: columnas de luz que ondulan, del color del modo, sobre el cielo
    void drawAurora (juce::Graphics& g, bool on)
    {
        const auto col = C::mode[juce::jlimit (0, 4, lastMode)];
        const float k = on ? 0.18f + 0.82f * activity : 0.06f;
        for (int layer = 0; layer < 2; ++layer)
        {
            const auto c = layer == 0 ? col.interpolatedWith (C::aurora, 0.35f) : col.interpolatedWith (C::violet, 0.4f);
            for (int x = 0; x < TopAuroraEditor::W; x += 4)
            {
                const float fx = (float) x;
                const float wave = std::sin (fx * 0.011f + t * (0.6f + 0.3f * (float) layer) + (float) layer * 2.0f) * 22.0f
                                 + std::sin (fx * 0.027f - t * 0.9f) * 9.0f;
                const float base = 236.0f + wave + (float) layer * 18.0f;                         // borde de abajo de la cortina
                const float tall = (120.0f + 60.0f * fbm (fx * 0.006f + t * 0.08f, (float) layer, 5)) * (0.6f + 0.6f * k);
                const float flick = 0.55f + 0.45f * fbm (fx * 0.02f + t * 0.5f, t * 0.2f + (float) layer, 9);
                const float a = (layer == 0 ? 0.34f : 0.20f) * k * flick;
                g.setGradientFill (juce::ColourGradient (c.withAlpha (a), fx, base, c.withAlpha (0.0f), fx, base - tall, false));
                g.fillRect (juce::Rectangle<float> (fx, base - tall, 4.2f, tall));
                g.setColour (juce::Colours::white.interpolatedWith (c, 0.4f).withAlpha (a * 0.9f));
                g.fillRect (juce::Rectangle<float> (fx, base - 1.5f, 4.2f, 2.0f));
            }
        }
    }

    // medidor: arco sobre el horizonte del planeta
    static constexpr float mCx = 500.0f, mCy = 640.0f, mR = 290.0f, mA0 = -0.42f, mA1 = 0.42f;
    static juce::Point<float> onArc (float pos, float r) { const float a = mA0 + (mA1 - mA0) * pos; return { mCx + std::sin (a) * r, mCy - std::cos (a) * r }; }
    void drawMeter (juce::Graphics& g, bool on)
    {
        const bool grMode = proc.apvts.getRawParameterValue ("meter")->load() > 0.5f;
        const int md = juce::jlimit (0, 4, lastMode);
        const bool boostScale = grMode && md <= 2;                  // NOVA / NEBULOSA / ETER: escala de 0 a 12 dB
        const float grMax = boostScale ? 12.0f : 24.0f;
        auto pos = [grMode, grMax] (float v) { return grMode ? juce::jlimit (0.0f, 1.0f, v / grMax) : juce::jlimit (0.0f, 1.0f, (v + 40.0f) / 52.0f); };
        juce::Path arc; arc.addCentredArc (mCx, mCy, mR, mR, 0, mA0, mA1, true);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.strokePath (arc, juce::PathStrokeType (34.0f));
        g.setColour (juce::Colours::white.withAlpha (0.14f)); g.strokePath (arc, juce::PathStrokeType (1.5f));
        const float marksGr[] { 0, 2, 4, 6, 8, 10, 12, 16, 20, 24 };
        const float marksBoost[] { 0, 1, 2, 3, 4, 6, 8, 9, 10, 12 };
        const float marksIn[] { -40, -30, -20, -12, -6, -3, 0, 3, 6, 12 };
        const auto mc = C::mode[md];
        for (int i = 0; i < 10; ++i)
        {
            const float d = boostScale ? marksBoost[i] : grMode ? marksGr[i] : marksIn[i];
            const float p = pos (d);
            const auto a = onArc (p, mR - 6), b = onArc (p, mR + 6), lab = onArc (p, mR - 20);
            const bool hot = boostScale ? d >= 9 : grMode ? d >= 12 : d > 0;
            g.setColour (hot ? C::rose : C::text.withAlpha (0.8f)); g.drawLine (a.x, a.y, b.x, b.y, 1.4f);
            g.setFont (sans (11.0f, true));
            const juce::String sign = d <= 0 ? juce::String() : (boostScale && md != 1) || (! grMode) ? juce::String ("+") : juce::String ("-");
            const juce::String lbl = sign + juce::String ((int) d);
            g.drawText (lbl, juce::Rectangle<float> (lab.x - 16, lab.y - 7, 32, 14), juce::Justification::centred, false);
        }
        for (int i = 0; i <= 48; ++i)
        {
            const float p = (float) i / 48.0f; const auto a = onArc (p, mR + 7), b = onArc (p, mR + 11);
            g.setColour (juce::Colours::white.withAlpha (0.2f)); g.drawLine (a.x, a.y, b.x, b.y, 0.8f);
        }
        // barra de luz hasta el valor
        const float p = pos (needle);
        if (on && p > 0.003f)
        {
            juce::Path lit; lit.addCentredArc (mCx, mCy, mR + 15, mR + 15, 0, mA0, mA0 + (mA1 - mA0) * p, true);
            g.setColour (mc.withAlpha (0.25f)); g.strokePath (lit, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (mc.interpolatedWith (juce::Colours::white, 0.3f)); g.strokePath (lit, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        // haz que sale del horizonte y marca
        const auto tip = onArc (p, mR + 14), base = onArc (p, mR - 48);
        const auto ncol = (! grMode && needle > 0.0f) ? C::rose : mc;
        g.setGradientFill (juce::ColourGradient (ncol.withAlpha (0.0f), base.x, base.y, ncol.withAlpha (0.95f), tip.x, tip.y, false));
        g.drawLine (base.x, base.y, tip.x, tip.y, 3.0f);
        g.setColour (juce::Colours::white.withAlpha (0.9f)); g.drawLine (onArc (p, mR - 20).x, onArc (p, mR - 20).y, tip.x, tip.y, 1.2f);
        glow (g, tip, 12.0f, ncol, on ? 0.9f : 0.3f);
        g.setFont (sans (11.0f, true)); g.setColour (C::dim);
        g.drawText (! grMode ? U ("ENTRADA vs UMBRAL  (dB)") : md == 0 || md == 2 ? U ("REALCE  (dB)") : U ("REDUCCIÓN  (dB)"), juce::Rectangle<float> (mCx - 120, 300, 240, 14), juce::Justification::centred, false);
        g.setFont (sans (20.0f, true)); g.setColour (C::text);
        const juce::String val = grMode ? (needle < 0.05f ? juce::String ("0.0 dB") : (md == 0 || md == 2 ? "+" : "-") + juce::String (needle, 1) + " dB")
                                        : (needle >= 0 ? "+" : "") + juce::String (needle, 1) + " dB";
        g.drawText (val, juce::Rectangle<float> (mCx - 90, 392, 180, 26), juce::Justification::centred, false);
    }

    TopAuroraProcessor& proc;
    juce::Image bg;
    juce::OwnedArray<ModeGem> gems;
    Knob amount, mix, margin, release, out;
    ChoiceRow sc, meter, ratio, knee;
    Pill power, link;
    std::unique_ptr<APVTS::ButtonAttachment> powerAtt, linkAtt;
    juce::ComboBox presets;
    float t = 0, needle = 0, activity = 0;
    int lastMode = 0;
};
} // namespace auui

//==============================================================================
TopAuroraEditor::TopAuroraEditor (TopAuroraProcessor& p) : juce::AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    view = std::make_unique<auui::MainView> (p);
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
TopAuroraEditor::~TopAuroraEditor() { stopTimer(); setLookAndFeel (nullptr); }
void TopAuroraEditor::tickNow() { view->tick(); }
void TopAuroraEditor::paint (juce::Graphics& g) { g.fillAll (auui::C::voidc); }
void TopAuroraEditor::resized()
{
    const float s = std::min ((float) getWidth() / (float) W, (float) getHeight() / (float) H);
    const float x = ((float) getWidth() - W * s) * 0.5f, y = ((float) getHeight() - H * s) * 0.5f;
    view->setTransform (juce::AffineTransform::scale (s).translated (x, y));
    if (ready) proc.apvts.state.setProperty ("uiScale", (double) s, nullptr);
}
