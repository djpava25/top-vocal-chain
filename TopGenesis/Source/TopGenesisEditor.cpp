#include "TopGenesisEditor.h"

namespace gnui
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi, k2Pi = juce::MathConstants<float>::twoPi;

namespace C
{
    const juce::Colour voidc { 0xff04030b }, deep { 0xff0e0a22 }, edge { 0xff35295e },
                       text { 0xfff1ecff }, dim { 0xff9d93c4 }, faint { 0xff574d80 },
                       cyan { 0xff62e6ff }, violet { 0xffa47bff }, gold { 0xffffcf6e }, rose { 0xffff6bb5 }, mint { 0xff6dffc4 }, ember { 0xffff8a4c };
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
static void glass (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour acc = C::violet, float rad = 16.0f)
{
    g.setColour (juce::Colours::black.withAlpha (0.38f)); g.fillRoundedRectangle (r.translated (0, 3), rad);
    g.setGradientFill (juce::ColourGradient (C::deep.brighter (0.2f).withAlpha (0.72f), r.getX(), r.getY(), C::deep.withAlpha (0.90f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setGradientFill (juce::ColourGradient (acc.withAlpha (0.40f), r.getX(), r.getY(), C::cyan.withAlpha (0.06f), r.getRight(), r.getBottom(), false));
    g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
}
static void panelTitle (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, juce::Colour acc)
{
    g.setFont (sans (12.5f, true)); g.setColour (acc.interpolatedWith (juce::Colours::white, 0.3f));
    g.drawText (t, juce::Rectangle<float> (r.getX() + 18, r.getY() + 8, r.getWidth() - 36, 18), juce::Justification::centredLeft, false);
    glow (g, { r.getX() + 11, r.getY() + 17 }, 7, acc, 0.9f);
    g.setColour (juce::Colours::white); g.fillEllipse (r.getX() + 9.5f, r.getY() + 15.5f, 3, 3);
}

// Fondo: nebulosa de nacimiento de estrellas (rosa, violeta y oro) con polvo y estrellas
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
                const float q = fbm (u * 2.4f, v * 2.0f, 11);
                const float n = fbm (u * 3.2f + 2.0f * q, v * 2.6f + 1.4f * q, 29);
                const float n2 = fbm (u * 4.0f + 3.0f, v * 3.4f + 1.1f * q, 53);
                const float a = juce::jlimit (0.0f, 1.0f, (n - 0.40f) * 2.4f) * std::exp (-(sq (u - 0.30f) / 0.10f + sq (v - 0.48f) / 0.22f));
                const float b = juce::jlimit (0.0f, 1.0f, (n2 - 0.42f) * 2.6f) * std::exp (-(sq (u - 0.86f) / 0.07f + sq (v - 0.30f) / 0.20f));
                const float dust = juce::jlimit (0.0f, 1.0f, (fbm (u * 8.0f, v * 6.0f, 91) - 0.55f) * 3.0f) * a;
                const float r = 6 + a * 190 + b * 90 - dust * 60, gg = 4 + a * 70 + b * 60 - dust * 30, bb = 16 + a * 170 + b * 210 - dust * 40;
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jlimit (0.0f, 255.0f, r * 0.45f), (juce::uint8) juce::jlimit (0.0f, 255.0f, gg * 0.45f), (juce::uint8) juce::jlimit (0.0f, 255.0f, bb * 0.45f)));
            }
    }
    juce::Image img (juce::Image::RGB, (int) (W * k), (int) (H * k), true);
    juce::Graphics g (img);
    g.addTransform (juce::AffineTransform::scale (k));
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
    juce::Random rnd (2026121313);
    for (int i = 0; i < 1400; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
        const float m = std::pow (rnd.nextFloat(), 3.0f), s = 0.5f + m * 1.7f, tint = rnd.nextFloat();
        const auto col = tint < 0.2f ? juce::Colour (0xffffd9f0) : tint < 0.35f ? juce::Colour (0xffd8e6ff) : juce::Colours::white;
        g.setColour (col.withAlpha (0.2f + 0.8f * m)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
        if (m > 0.75f) { glow (g, { x, y }, 6.0f + 6.0f * m, col, 0.35f); }
    }
    return img;
}

//==============================================================================
LnF::LnF()
{
    setColour (juce::ComboBox::backgroundColourId, C::deep);
    setColour (juce::ComboBox::textColourId, C::text);
    setColour (juce::ComboBox::outlineColourId, C::edge);
    setColour (juce::ComboBox::arrowColourId, C::cyan);
    setColour (juce::PopupMenu::backgroundColourId, C::deep);
    setColour (juce::PopupMenu::textColourId, C::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C::violet.withAlpha (0.35f));
    setColour (juce::PopupMenu::highlightedTextColourId, C::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf00e0a22));
    setColour (juce::TooltipWindow::textColourId, C::text);
    setColour (juce::TooltipWindow::outlineColourId, C::edge);
    setColour (juce::TextEditor::textColourId, C::text);
    setColour (juce::TextEditor::highlightColourId, C::violet.withAlpha (0.45f));
    setColour (juce::TextEditor::highlightedTextColourId, C::text);
    setColour (juce::CaretComponent::caretColourId, C::cyan);
}

// Perilla "planeta": esfera iluminada del lado al que apunta, con orbita y luna
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float R = (float) std::min (w, h) * 0.5f - 3.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float ang = a0 + pos * (a1 - a0);
    const float tr = R - 4.0f;
    for (int i = 0; i <= 20; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 20.0f, maj = (i % 5 == 0) ? 1.0f : 0.0f;
        const float r0 = tr + 2.0f, r1 = tr + (maj > 0 ? 5.0f : 3.5f);
        g.setColour (juce::Colours::white.withAlpha (maj > 0 ? 0.30f : 0.12f));
        g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0, cx + std::sin (a) * r1, cy - std::cos (a) * r1, 1.0f);
    }
    juce::Path bg; bg.addCentredArc (cx, cy, tr, tr, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.strokePath (bg, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const bool bip = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float aZero = bip ? a0 + (a1 - a0) * (float) ((0.0 - s.getMinimum()) / (s.getMaximum() - s.getMinimum())) : a0;
    if (std::abs (ang - aZero) > 0.01f)
    {
        juce::Path arc; arc.addCentredArc (cx, cy, tr, tr, 0, std::min (aZero, ang), std::max (aZero, ang), true);
        g.setColour (col.withAlpha (0.18f)); g.strokePath (arc, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (col); g.strokePath (arc, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const float rb = tr * 0.64f;
    const juce::Point<float> lit (cx + std::sin (ang) * rb * 0.55f, cy - std::cos (ang) * rb * 0.55f);
    glow (g, { cx, cy }, rb * 1.4f, col, 0.16f);
    g.setGradientFill (juce::ColourGradient (col.interpolatedWith (juce::Colour (0xff2a1d4e), 0.55f), lit.x, lit.y, juce::Colour (0xff030208), cx - (lit.x - cx) * 1.2f, cy - (lit.y - cy) * 1.2f, true));
    g.fillEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip; clip.addEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb); g.reduceClipRegion (clip);
        for (int b = -2; b <= 2; ++b)
        {
            g.setColour (juce::Colours::white.withAlpha (0.035f));
            g.fillRect (juce::Rectangle<float> (cx - rb, cy + (float) b * rb * 0.34f - rb * 0.06f, 2 * rb, rb * 0.09f));
        }
    }
    g.setColour (col.withAlpha (0.55f)); g.drawEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb, 1.1f);
    const juce::Point<float> head (cx + std::sin (ang) * tr, cy - std::cos (ang) * tr);
    glow (g, head, 8.0f, col, 0.9f);
    g.setColour (juce::Colours::white); g.fillEllipse (head.x - 2.4f, head.y - 2.4f, 4.8f, 4.8f);
    const juce::Point<float> in (cx + std::sin (ang) * rb * 0.25f, cy - std::cos (ang) * rb * 0.25f), out (cx + std::sin (ang) * rb * 0.9f, cy - std::cos (ang) * rb * 0.9f);
    g.setColour (juce::Colours::white.withAlpha (0.85f)); g.drawLine (in.x, in.y, out.x, out.y, 1.5f);
}

void LnF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (b.isMouseOver (true) ? C::cyan : C::edge.brighter (0.35f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    juce::Path tri; const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 3.5f, ay - 2, ax + 3.5f, ay - 2, ax, ay + 2.5f);
    g.setColour (C::cyan); g.fillPath (tri);
}
void LnF::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (10, 0, b.getWidth() - 26, b.getHeight()); l.setFont (getComboBoxFont (b)); }
juce::Font LnF::getComboBoxFont (juce::ComboBox& b) { return sans (b.getHeight() > 28 ? 14.0f : 12.5f); }
juce::Font LnF::getPopupMenuFont() { return sans (14.0f); }
void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h) { g.fillAll (C::deep); g.setColour (C::edge); g.drawRect (0, 0, w, h); }
void LnF::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (r, 12.0f);
}
void LnF::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& t)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    const bool f = t.hasKeyboardFocus (true);
    g.setGradientFill (juce::ColourGradient (C::cyan.withAlpha (f ? 0.9f : 0.45f), r.getX(), r.getY(), C::rose.withAlpha (f ? 0.8f : 0.35f), r.getRight(), r.getBottom(), false));
    g.drawRoundedRectangle (r, 12.0f, f ? 1.6f : 1.0f);
}

//==============================================================================
struct Pill : juce::Button
{
    juce::Colour acc = C::cyan; float fontH = 12.5f; bool solid = false, dot = true;
    explicit Pill (const juce::String& t) : juce::Button (t) {}
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float rad = r.getHeight() * 0.5f;
        const bool lit = getToggleState() || solid;
        if (solid)
        {
            glow (g, r.getCentre(), r.getWidth() * 0.62f, acc, over ? 0.38f : 0.24f);
            g.setGradientFill (juce::ColourGradient (acc.withAlpha (down ? 0.55f : 0.85f), r.getX(), r.getY(), acc.interpolatedWith (C::rose, 0.5f).withAlpha (down ? 0.5f : 0.8f), r.getRight(), r.getBottom(), false));
            g.fillRoundedRectangle (r, rad);
            g.setColour (juce::Colours::white.withAlpha (0.6f)); g.drawRoundedRectangle (r, rad, 1.0f);
            g.setColour (juce::Colour (0xff0b0618)); g.setFont (sans (fontH, true));
            g.drawFittedText (getButtonText(), getLocalBounds().reduced (6, 0), juce::Justification::centred, 1);
            return;
        }
        if (lit) glow (g, r.getCentre(), r.getWidth() * 0.6f, acc, 0.16f);
        g.setColour (juce::Colours::black.withAlpha (down ? 0.6f : 0.42f)); g.fillRoundedRectangle (r, rad);
        g.setColour (lit ? acc : C::edge.brighter (over ? 0.7f : 0.3f)); g.drawRoundedRectangle (r, rad, lit ? 1.5f : 1.0f);
        if (! dot)
        {
            g.setColour (over ? acc : C::text); g.setFont (sans (fontH, true));
            g.drawFittedText (getButtonText(), getLocalBounds(), juce::Justification::centred, 1);
            return;
        }
        const juce::Point<float> pl (r.getX() + rad, r.getCentreY());
        if (lit) glow (g, pl, 7.0f, acc, 0.8f);
        g.setColour (lit ? juce::Colours::white : C::faint); g.fillEllipse (pl.x - 2.3f, pl.y - 2.3f, 4.6f, 4.6f);
        g.setColour (lit ? acc.interpolatedWith (juce::Colours::white, 0.35f) : (over ? C::text : C::dim));
        g.setFont (sans (fontH, lit)); g.drawFittedText (getButtonText(), getLocalBounds().withTrimmedLeft ((int) (rad * 1.5f)).reduced (3, 0), juce::Justification::centred, 1);
    }
};

struct ChoiceRow : juce::Component, private APVTS::Listener, private juce::AsyncUpdater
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
    ~ChoiceRow() override { st.removeParameterListener (id, this); cancelPendingUpdate(); }
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { refresh(); }
    void refresh() { const int v = (int) std::lround (st.getRawParameterValue (id)->load()); for (int i = 0; i < pills.size(); ++i) pills[i]->setToggleState (i == v, juce::dontSendNotification); }
    void resized() override
    {
        const int n = pills.size(), gap = 6; const int w = (getWidth() - gap * (n - 1)) / n;
        for (int i = 0; i < n; ++i) pills[i]->setBounds (i * (w + gap), 0, w, getHeight());
    }
};

struct Toggle : Pill
{
    std::unique_ptr<APVTS::ButtonAttachment> att;
    Toggle (APVTS& st, const juce::String& id, const juce::String& t, juce::Colour c) : Pill (t)
    {
        acc = c; setClickingTogglesState (true);
        att = std::make_unique<APVTS::ButtonAttachment> (st, id, *this);
    }
};

struct Knob : juce::Component
{
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String title; std::function<juce::String (float)> fmt; juce::Colour col;
    Knob (APVTS& st, const juce::String& id, juce::String t, juce::Colour c, std::function<juce::String (float)> f, const juce::String& tip = {})
        : title (std::move (t)), fmt (std::move (f)), col (c)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (kPi * 1.25f, kPi * 2.75f, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, c);
        slider.setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        auto* prm = st.getParameter (id);
        slider.setDoubleClickReturnValue (true, (double) prm->convertFrom0to1 (prm->getDefaultValue()));
        if (tip.isNotEmpty()) slider.setTooltip (tip);
        addAndMakeVisible (slider);
        att = std::make_unique<APVTS::SliderAttachment> (st, id, slider);
        slider.onValueChange = [this] { repaint(); };
    }
    void resized() override
    {
        auto r = getLocalBounds();
        r.removeFromTop (16); r.removeFromBottom (16);
        const int s = std::min (r.getWidth(), r.getHeight());
        slider.setBounds (r.withSizeKeepingCentre (s, s));
    }
    void paint (juce::Graphics& g) override
    {
        g.setFont (sans (11.0f, true)); g.setColour (C::text.withAlpha (0.9f));
        g.drawText (title, getLocalBounds().removeFromTop (15), juce::Justification::centred, false);
        g.setFont (sans (11.0f)); g.setColour (col.interpolatedWith (juce::Colours::white, 0.45f));
        g.drawText (fmt ((float) slider.getValue()), getLocalBounds().removeFromBottom (15), juce::Justification::centred, false);
    }
};

struct Combo : juce::ComboBox
{
    std::unique_ptr<APVTS::ComboBoxAttachment> att;
    Combo (APVTS& st, const juce::String& id, const juce::StringArray& items, const juce::String& tip = {})
    {
        addItemList (items, 1);
        if (tip.isNotEmpty()) setTooltip (tip);
        att = std::make_unique<APVTS::ComboBoxAttachment> (st, id, *this);
    }
};

// formatos de valores
static juce::String pct (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }
static juce::String secs (float v) { return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s"; }
static juce::String hz (float v) { return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz"; }

//==============================================================================
// Pantalla de la IA: lo que entendio, lo que hizo y como tocarlo
struct AiLines : juce::Component
{
    juce::String understood, made, tip;
    float flash = 0;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        if (flash > 0.01f) { g.setColour (C::cyan.withAlpha (0.10f * flash)); g.fillRoundedRectangle (r, 10.0f); }
        g.setFont (sans (13.5f, true)); g.setColour (C::cyan.interpolatedWith (juce::Colours::white, 0.25f));
        g.drawFittedText (understood, r.removeFromTop (20).toNearestInt().withTrimmedLeft (6), juce::Justification::centredLeft, 1);
        g.setFont (sans (13.0f)); g.setColour (C::text);
        g.drawFittedText (made, r.removeFromTop (20).toNearestInt().withTrimmedLeft (6), juce::Justification::centredLeft, 1);
        g.setFont (sans (12.0f)); g.setColour (C::gold.interpolatedWith (juce::Colours::white, 0.3f));
        g.drawFittedText (tip, r.removeFromTop (18).toNearestInt().withTrimmedLeft (6), juce::Justification::centredLeft, 1);
    }
};

//==============================================================================
//==============================================================================
// OIDO: escucha tu cancion (arrastras el beat al plugin, o Top Genesis Oido en el master la oye en vivo)
// y propone sonidos que encajen: donde hay espacio, en su tono y con su estilo.
class FileHearing : public juce::Thread
{
public:
    FileHearing() : juce::Thread ("TopGenesis oido") {}
    ~FileHearing() override { stopThread (4000); }
    void start (const juce::File& f, std::function<void (bool, gen::listen::Summary, juce::String)> done)
    {
        stopThread (4000);
        file = f; onDone = std::move (done);
        startThread (juce::Thread::Priority::low);
    }
    void run() override
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (file));
        gen::listen::Summary s; bool ok = false;
        if (rd != nullptr && rd->sampleRate > 1000)
        {
            gen::listen::Analyzer a; a.prepare (rd->sampleRate);
            const juce::int64 total = std::min<juce::int64> (rd->lengthInSamples, (juce::int64) (rd->sampleRate * 600.0));
            const int chunk = 32768, ch = (int) std::min<unsigned int> (2, rd->numChannels);
            juce::AudioBuffer<float> buf (std::max (1, ch), chunk);
            std::vector<float> mono ((size_t) chunk);
            for (juce::int64 pos = 0; pos < total && ! threadShouldExit(); pos += chunk)
            {
                const int n = (int) std::min<juce::int64> (chunk, total - pos);
                rd->read (&buf, 0, n, pos, true, ch > 1);
                for (int i = 0; i < n; ++i) mono[(size_t) i] = ch > 1 ? 0.5f * (buf.getSample (0, i) + buf.getSample (1, i)) : buf.getSample (0, i);
                a.push (mono.data(), n);
            }
            s = a.summary(); s.bpm = a.estimateTempo(); s.bpmFromHost = 0; s.stampMs = juce::Time::currentTimeMillis();
            ok = ! threadShouldExit() && s.valid();
        }
        if (threadShouldExit()) return;
        auto cb = onDone; const auto name = file.getFileName();
        juce::MessageManager::callAsync ([cb, ok, s, name] { if (cb) cb (ok, s, name); });
    }
private:
    juce::File file;
    std::function<void (bool, gen::listen::Summary, juce::String)> onDone;
};

static bool isAudioFile (const juce::String& f)
{
    const auto e = juce::File (f).getFileExtension().toLowerCase();
    return e == ".wav" || e == ".mp3" || e == ".aif" || e == ".aiff" || e == ".flac" || e == ".ogg";
}

class ListenPanel : public juce::Component, private juce::Timer
{
public:
    std::function<void (const juce::String&)> onCreate;
    std::function<void()> onClose;

    ListenPanel (TopGenesisProcessor& p) : proc (p), lock (p.apvts, "keyLock", U ("SOLO NOTAS DE LA CANCIÓN"), C::gold)
    {
        style.addItem (U ("Estilo: lo que oigo (automático)"), 1);
        for (int g : styleOrder()) style.addItem (U ("Estilo: ") + U (gen::ai::genreName (g)), g + 2);
        style.setTooltip (U ("El estilo que crees que tiene tu canción. Si lo dejas en automático lo adivina el oído."));
        style.onChange = [this] { const int id = style.getSelectedId(); proc.setHeardStyle (id <= 1 ? -1 : id - 2); seed = 0; rebuild (true); };
        load.acc = C::cyan; load.fontH = 12.0f;
        load.setTooltip (U ("Elige tu beat o canción (WAV, MP3, AIFF, FLAC). También puedes arrastrarla encima del plugin."));
        load.onClick = [this] { choose(); };
        more.acc = C::violet; more.fontH = 12.0f; more.dot = false;
        more.setTooltip (U ("Otras ideas para la misma canción."));
        more.onClick = [this] { ++seed; rebuild (true); };
        live.acc = C::mint; live.fontH = 12.0f;
        live.setTooltip (U ("Volver a escuchar en vivo lo que suena en FL Studio (Top Génesis Oído en el master)."));
        live.onClick = [this] { preferFile = false; timerCallback(); };
        close.acc = C::rose; close.fontH = 16.0f; close.dot = false;
        close.setTooltip (U ("Cerrar el oído"));
        close.onClick = [this] { if (onClose) onClose(); };
        lock.fontH = 11.5f;
        lock.setTooltip (U ("Las notas que toques fuera del tono de la canción suenan dentro (también los acordes y el arpegio)."));
        for (auto* c : std::initializer_list<juce::Component*> { &style, &load, &more, &close, &lock }) addAndMakeVisible (c);
        addChildComponent (live);
        for (int i = 0; i < 5; ++i)
        {
            auto* b = makeBtns.add (new Pill (U ("CREAR")));
            b->solid = true; b->acc = C::gold; b->fontH = 12.0f;
            b->onClick = [this, i] { if (i < (int) list.size() && onCreate) { onCreate (U (list[(size_t) i].text.c_str())); picked = i; repaint(); } };
            addChildComponent (b);
        }
        // lo que ya oyo (se guarda con el proyecto)
        int st = -1;
        heard = proc.getHeard (&source, &st);
        if (heard.valid()) source = source.isNotEmpty() ? U ("Archivo: ") + source : U ("Lo último que escuché");
        style.setSelectedId (st < 0 ? 1 : st + 2, juce::dontSendNotification);
        rebuild (true);
        startTimerHz (2);
    }
    ~ListenPanel() override { stopTimer(); }

    void hearFile (const juce::File& f)
    {
        busy = true; preferFile = true; source = U ("Escuchando ") + f.getFileName() + "...";
        repaint();
        juce::Component::SafePointer<ListenPanel> self (this);
        hearing.start (f, [self] (bool ok, gen::listen::Summary s, juce::String name)
        {
            if (self == nullptr) return;
            self->busy = false;
            if (! ok) { self->source = U ("No pude leer ") + name + U (". Prueba con un WAV o MP3."); self->repaint(); return; }
            self->heard = s; self->source = U ("Archivo: ") + name;
            self->proc.setHeard (s, name);
            self->seed = 0; self->rebuild (true);
        });
    }
    void dragHint (bool on) { dropping = on; repaint(); }

    void resized() override
    {
        close.setBounds (getWidth() - 46, 8, 32, 26);
        load.setBounds (18, 186, 160, 28); lock.setBounds (186, 186, 230, 28);
        style.setBounds (440, 32, 320, 26); more.setBounds (770, 32, 140, 26); live.setBounds (920, 32, 110, 26);
        for (int i = 0; i < makeBtns.size(); ++i) makeBtns[i]->setBounds (getWidth() - 112, 66 + i * 30, 92, 26);
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (C::voidc.withAlpha (0.96f)); g.fillRoundedRectangle (r, 16.0f);
        glass (g, r, C::gold);
        panelTitle (g, r, U ("OÍDO GÉNESIS  ·  ideas de sonidos que van con tu canción"), C::gold);
        if (dropping) { g.setColour (C::gold.withAlpha (0.12f)); g.fillRoundedRectangle (r.reduced (3), 14.0f); g.setColour (C::gold); g.drawRoundedRectangle (r.reduced (3), 14.0f, 2.0f); }
        // ---- izquierda: lo que oye
        g.setFont (sans (12.0f)); g.setColour (liveNow ? C::mint : C::dim);
        g.drawFittedText (dropping ? U ("Suelta aquí tu beat o canción") : busy ? source : source.isNotEmpty() ? source
                          : U ("Arrastra aquí tu beat o canción, o pon Top Génesis Oído en el master de FL Studio y dale play."),
                          juce::Rectangle<int> (18, 32, 405, 30), juce::Justification::topLeft, 2);
        if (rd.ok)
        {
            const auto key = rd.root >= 0 ? U (gen::listen::keyName (rd).c_str()) : U ("Tono sin definir");
            g.setFont (sans (26.0f, true)); g.setGradientFill (juce::ColourGradient (C::gold, 18, 64, C::rose, 300, 90, false));
            g.drawText (key, 18, 62, 400, 30, juce::Justification::centredLeft, false);
            g.setFont (sans (11.5f)); g.setColour (C::dim);
            juce::String notes = rd.root >= 0 ? U (rd.modeSure ? "Notas: " : "Sin tercera no se sabe. Notas si es menor: ") + U (gen::listen::scaleNotes (rd).c_str()) : U ("Todavía no se distinguen las notas.");
            if (rd.root >= 0 && rd.modeSure) { gen::listen::Reading rel = rd; rel.minor = ! rd.minor; rel.root = rd.minor ? (rd.root + 3) % 12 : (rd.root + 9) % 12; notes << U ("  (las mismas de ") << U (gen::listen::keyName (rel).c_str()) << ")"; }
            g.drawFittedText (notes, juce::Rectangle<int> (18, 92, 405, 16), juce::Justification::centredLeft, 1);
            juce::StringArray tags;
            if (rd.bpm > 30) tags.add (juce::String (juce::roundToInt (rd.bpm)) + " BPM" + (rd.bpmHost ? "" : " aprox."));
            if (rd.energetic) tags.add (U ("con energía")); else if (rd.calm) tags.add ("tranquila");
            if (rd.dark) tags.add ("oscura"); else if (rd.bright) tags.add ("brillante");
            if (rd.busy) tags.add (U ("mucho ritmo")); else if (rd.sparse) tags.add ("con huecos");
            g.setFont (sans (12.5f, true)); g.setColour (C::text);
            g.drawFittedText (tags.joinIntoString (U ("  ·  ")), juce::Rectangle<int> (18, 110, 405, 16), juce::Justification::centredLeft, 1);
            if (rd.genres.size() >= 3 && rd.bpm > 30)
            {
                g.setFont (sans (11.0f)); g.setColour (C::dim);
                g.drawFittedText (U ("Suena a: ") + U (gen::ai::genreName (rd.genres[0].first)) + U ("  ·  ") + U (gen::ai::genreName (rd.genres[1].first)) + U ("  ·  ") + U (gen::ai::genreName (rd.genres[2].first)),
                                  juce::Rectangle<int> (18, 126, 405, 14), juce::Justification::centredLeft, 1);
            }
            // zonas: que tan llenas estan
            const char* zn[] { "GRAVES", "MEDIOS", "AGUDOS" };
            const juce::Colour zc[] { C::rose, C::violet, C::cyan };
            for (int z = 0; z < 3; ++z)
            {
                const float y = 143.0f + (float) z * 13.0f;
                const float fill = juce::jlimit (0.04f, 1.0f, 1.0f - rd.deficit[z] / 18.0f);
                g.setFont (sans (10.5f, true)); g.setColour (C::dim); g.drawText (zn[z], juce::Rectangle<float> (18, y, 60, 12), juce::Justification::centredLeft, false);
                g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillRoundedRectangle (80, y + 2, 250, 8, 4);
                g.setColour (zc[z]); g.fillRoundedRectangle (80, y + 2, 250 * fill, 8, 4);
                const bool gap = z == 0 ? rd.lowGap : z == 1 ? rd.midGap : rd.highGap;
                g.setFont (sans (10.5f, gap)); g.setColour (gap ? C::gold : C::faint.brighter (0.5f));
                g.drawText (gap ? U ("hay espacio") : U ("lleno"), juce::Rectangle<float> (338, y, 80, 12), juce::Justification::centredLeft, false);
            }
        }
        else if (! busy)
        {
            g.setFont (sans (12.0f)); g.setColour (C::text.withAlpha (0.85f));
            g.drawFittedText (U ("1. Arrastra tu beat (WAV o MP3) encima del plugin, o pulsa CARGAR CANCIÓN.\n2. O en vivo: pon Top Génesis Oído en el master y dale play.\n3. Te digo el tono y qué sonidos le van, y lo creo con un clic."),
                              juce::Rectangle<int> (18, 68, 405, 110), juce::Justification::topLeft, 6);
        }
        // ---- derecha: las ideas
        g.setColour (juce::Colours::white.withAlpha (0.06f)); g.drawLine (430, 34, 430, getHeight() - 14.0f, 1.0f);
        for (int i = 0; i < (int) list.size() && i < 5; ++i)
        {
            const int y = 66 + i * 30;
            const bool on = i == picked;
            if (on) { g.setColour (C::gold.withAlpha (0.09f)); g.fillRoundedRectangle (436, (float) y - 2, (float) getWidth() - 450, 30, 8); }
            g.setFont (sans (13.5f, true)); g.setColour (on ? C::gold : C::text);
            g.drawFittedText (U (list[(size_t) i].text.c_str()), juce::Rectangle<int> (446, y, 330, 26), juce::Justification::centredLeft, 1);
            g.setFont (sans (11.5f)); g.setColour (C::dim);
            g.drawFittedText (U (list[(size_t) i].why.c_str()), juce::Rectangle<int> (782, y, getWidth() - 902, 26), juce::Justification::centredLeft, 2);
        }
    }

private:
    TopGenesisProcessor& proc;
    juce::ComboBox style;
    Pill load { U ("CARGAR CANCIÓN") }, more { U ("OTRAS IDEAS") }, live { U ("EN VIVO") }, close { U ("×") };
    Toggle lock;
    juce::OwnedArray<Pill> makeBtns;
    FileHearing hearing;
    std::unique_ptr<juce::FileChooser> chooser;
    gen::listen::Summary heard;
    gen::listen::Reading rd;
    std::vector<gen::listen::Idea> list;
    juce::String source, sig;
    int seed = 0, picked = -1, lastKey = -2;
    bool busy = false, preferFile = false, liveNow = false, dropping = false;
    juce::uint32 lastSeq = 0;

    static const std::vector<int>& styleOrder()
    {
        using namespace gen::ai;
        static const std::vector<int> o { gAtlanta, gDetroit, gTrap, gDrill, gPlugg, gPluggnb, gRage, gPhonk, gMemphis, gJersey, gBoomBap, gReggaeton, gDembow, gDancehall,
                                          gSalsa, gMerengue, gBachata, gCumbia, gReggae, gAfro, gFunk, gRnb, gLofi, gHouse, gFutureBass, gSynthwave, gPop };
        return o;
    }
    void choose()
    {
        chooser = std::make_unique<juce::FileChooser> (U ("Elige tu beat o canción"), juce::File(), "*.wav;*.mp3;*.aif;*.aiff;*.flac;*.ogg");
        juce::Component::SafePointer<ListenPanel> self (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [self] (const juce::FileChooser& fc) { if (self != nullptr && fc.getResult().existsAsFile()) self->hearFile (fc.getResult()); });
    }
    // en vivo: lee lo que escribe Top Genesis Oido
    void timerCallback() override
    {
        gen::listen::Summary s;
        const bool fresh = gen::listen::readBridge (s) && s.valid() && juce::Time::currentTimeMillis() - s.stampMs < 4000;
        live.setVisible (fresh && preferFile);
        const bool wasLive = liveNow;
        liveNow = fresh && ! preferFile && ! busy;
        if (liveNow && s.seq != lastSeq)
        {
            lastSeq = s.seq; heard = s;
            source = U ("Escuchando en vivo desde Top Génesis Oído");
            proc.setHeard (s, {});
            rebuild (false);
        }
        else if (wasLive && ! liveNow && ! busy && ! preferFile) { source = U ("Top Génesis Oído en pausa: muestro lo último que oyó"); repaint(); }
    }
    // vuelve a pensar las ideas; en vivo solo si la cancion cambio de verdad (para que no salten todo el tiempo)
    void rebuild (bool force)
    {
        rd = gen::listen::read (heard);
        int g = style.getSelectedId() <= 1 ? -1 : style.getSelectedId() - 2;
        if (g < 0) g = rd.ok && ! rd.genres.empty() ? rd.genres[0].first : gen::ai::gTrap;
        juce::String newSig; newSig << rd.root << (int) rd.minor << (int) rd.modeSure << (int) rd.lowGap << (int) rd.midGap << (int) rd.highGap << (int) rd.busy << (int) rd.sparse << (int) rd.dark << "/" << g;
        if (rd.ok && rd.root >= 0 && rd.root * 2 + (rd.minor ? 1 : 0) != lastKey)
        {
            lastKey = rd.root * 2 + (rd.minor ? 1 : 0);
            if (auto* pr = proc.apvts.getParameter ("keyRoot")) pr->setValueNotifyingHost (pr->convertTo0to1 ((float) rd.root));
            if (auto* pm = proc.apvts.getParameter ("keyMinor")) pm->setValueNotifyingHost (rd.minor ? 1.0f : 0.0f);
        }
        if (style.getSelectedId() <= 1 && rd.ok && ! rd.genres.empty())
        {
            const auto t = U ("Estilo: ") + U (gen::ai::genreName (g)) + U ("  (lo que oigo)");
            style.changeItemText (1, t); style.setText (t, juce::dontSendNotification);
        }
        if (force || newSig != sig)
        {
            sig = newSig;
            // sin cancion no hay ideas, salvo que tu elijas el estilo
            if (rd.ok || style.getSelectedId() > 1) list = gen::listen::ideas (rd, g, seed); else list.clear();
            picked = -1;
        }
        for (int i = 0; i < makeBtns.size(); ++i) makeBtns[i]->setVisible (i < (int) list.size());
        more.setVisible (! list.empty());
        repaint();
    }
};

static constexpr int kStyleIds = 100000;   // ids del menu "por estilo" (mismo sonido, otro id)
class MainView : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    explicit MainView (TopGenesisProcessor& p) : proc (p), st (p.apvts),
        engine (st, "engine", { U ("ANALÓGICO"), "FM", "PIANO", "CUERDA" }, C::cyan),
        wave1 (st, "wave1", { "Sierra", "Cuadrada", U ("Triángulo"), "Seno" }, U ("Forma de onda del oscilador 1 (motor analógico).")),
        wave2 (st, "wave2", { "Sierra", "Cuadrada", U ("Triángulo"), "Seno" }, U ("Forma de onda del oscilador 2 (motor analógico).")),
        ratio (st, "fmRatio", { "FM x0.5", "FM x1", "FM x2", "FM x3", "FM x3.5", "FM x4", "FM x5", "FM x7", "FM x14" }, U ("Razón del modulador FM: x1 piano eléctrico, x3.5-x5 campanas y marimbas.")),
        timbre (st, "timbre", "TIMBRE", C::cyan, pct, U ("FM: cuánto brillo de modulación. Piano: dureza del martillo. Cuerda: brillo de la púa.")),
        body (st, "body", "CUERPO", C::cyan, pct, U ("FM: el golpe metálico (piano eléctrico). Piano: resonancia y largo. Cuerda: cuánto dura.")),
        detune (st, "detune", U ("DESAFINAR"), C::violet, pct, U ("Abre las voces del unísono y separa los dos osciladores.")),
        unison (st, "unison", U ("UNÍSONO"), C::violet, [] (float v) { return juce::String (juce::roundToInt (v)) + " voces"; }, U ("Copias desafinadas de cada nota (sonido más grande).")),
        sub (st, "sub", "SUB", C::violet, pct, U ("Una onda una octava abajo para más grave.")),
        noise (st, "noise", "RUIDO", C::violet, pct, U ("Aire y textura.")),
        mix2 (st, "mix2", "ONDA 2", C::violet, pct, U ("Nivel del segundo oscilador.")),
        semi2 (st, "semi2", "SEMITONOS", C::violet, [] (float v) { const int s = juce::roundToInt (v); return (s > 0 ? "+" : "") + juce::String (s) + " st"; }, U ("Afinación del oscilador 2 (12 = una octava).")),
        ftype (st, "ftype", { "Paso bajo", "Paso banda", "Paso alto" }),
        cutoff (st, "cutoff", "CORTE", C::rose, hz, U ("Frecuencia del filtro: más alto = más brillante.")),
        reso (st, "reso", "RESONANCIA", C::rose, pct),
        fenv (st, "fenv", "ENV FILTRO", C::rose, [] (float v) { return (v >= 0 ? "+" : "") + pct (v); }, U ("Cuánto abre el filtro al tocar (el 'pluck').")),
        fdec (st, "fD", U ("CAÍDA FILTRO"), C::rose, secs),
        lfo (st, "lfoDepth", "LFO", C::rose, pct, U ("Movimiento: vibrato, filtro que respira o trémolo (lo elige la IA).")),
        lfoRate (st, "lfoRate", "VEL LFO", C::rose, [] (float v) { return juce::String (v, v < 1 ? 2 : 1) + " Hz"; }),
        att (st, "aA", "ATAQUE", C::gold, secs), dec (st, "aD", U ("CAÍDA"), C::gold, secs), sus (st, "aS", "SOSTENIDO", C::gold, pct), rel (st, "aR", "RELAJO", C::gold, secs),
        punch (st, "pitchAmt", "GOLPE TONO", C::gold, [] (float v) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " st"; }, U ("Bajada de tono al inicio de cada nota (el golpe de un 808).")),
        glide (st, "glide", "GLIDE", C::gold, secs, U ("Deslizado entre notas (en modo MONO).")),
        mono (st, "mono", "MONO", C::gold),
        drive (st, "drive", U ("SATURACIÓN"), C::mint, pct),
        crush (st, "crush", "LO-FI", C::mint, pct, U ("Baja la calidad a propósito: el grano de un sampler viejo, del phonk y de los videojuegos.")), chorusK (st, "chorus", "CHORUS", C::mint, pct), delayK (st, "delay", "DELAY", C::mint, pct),
        reverbK (st, "reverb", "REVERB", C::mint, pct), width (st, "width", "ANCHO", C::mint, [] (float v) { return juce::String (juce::roundToInt (v * 200.0f)) + " %"; }),
        volume (st, "volume", "VOLUMEN", C::mint, [] (float v) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; }),
        dtime (st, "delayTime", { "1/16", "1/8", "1/8 pt", "1/4", "1/4 pt", "1/8T" }, U ("Tiempo del delay, al tempo de FL Studio.")),
        arpOn (st, "arpOn", "ARPEGIO", C::gold),
        pattern (st, "arpPattern", { "Libre", "Dembow", "Trap", "Montuno (salsa)", "Merengue", "Skank (reggae)", "Bachata", "Afro", "Detroit", "Plugg", "Drill", "Jersey" }, U ("Patrón rítmico del género.")),
        order (st, "arpMode", { "Arriba", "Abajo", "Arriba y abajo", "Aleatorio", "Acorde" }, U ("Orden de las notas en el patrón Libre.")),
        rate (st, "arpRate", { "1/4", "1/8", "1/8 tresillo", "1/16", "1/16 tresillo", "1/32" }, U ("Velocidad de los pasos, al tempo de FL Studio.")),
        chord (st, "chord", { "Sin acorde", "Mayor", "Menor", "Menor 7", "Mayor 7", "Menor 9", "Sus2", "Quinta", "Octavas" }, U ("Acorde automático: tocas una nota y suena el acorde.")),
        octK (st, "arpOct", "OCTAVAS", C::gold, [] (float v) { return juce::String (juce::roundToInt (v)); }),
        gateK (st, "arpGate", U ("DURACIÓN"), C::gold, pct, U ("Cuánto dura cada nota del arpegio.")),
        swingK (st, "arpSwing", "SWING", C::gold, pct),
        octave (st, "octave", "OCTAVA", C::gold, [] (float v) { const int o = juce::roundToInt (v); return (o > 0 ? "+" : "") + juce::String (o); }),
        keys (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard),
        listen (p)
    {
        bg = makeSpace (TopGenesisEditor::W, TopGenesisEditor::H, 2.0f);
        // ---- IA
        prompt.setMultiLine (false); prompt.setReturnKeyStartsNewLine (false);
        prompt.setFont (sans (17.0f)); prompt.setIndents (14, 10);
        prompt.setJustification (juce::Justification::centredLeft);
        prompt.setTextToShowWhenEmpty (U ("Describe tu sonido...  ej. arpegio oscuro para reguetón, piano para salsa, 808 con slides"), C::faint.brighter (0.4f));
        prompt.onReturnKey = [this] { doCreate (false); };
        prompt.setTooltip (U ("Escribe lo que quieres oír y pulsa CREAR (o Enter). Género + instrumento + cómo lo quieres."));
        create.solid = true; create.acc = C::cyan; create.fontH = 15.0f;
        create.onClick = [this] { doCreate (false); };
        create.setTooltip (U ("La IA del plugin crea el sonido con tu descripción (sin internet)."));
        again.acc = C::violet; again.fontH = 13.0f;
        again.onClick = [this] { doCreate (true); };
        again.setTooltip (U ("Otra versión de la misma descripción, con pequeños cambios."));
        const char* chipText[][2] {
            { "Arpegio reguetón", "arpegio oscuro para reggaeton" }, { "Flauta Atlanta", "flauta triste de atlanta" }, { "808 trap", "808 con slides para trap" },
            { "Piano salsa", "piano para salsa" }, { "Piano merengue", "piano para merengue" }, { "\xc3\x93rgano reggae", "organo para reggae" },
            { "Dembow", "arpegio agresivo de dembow" }, { "Piano Detroit", "piano siniestro de detroit" }, { "Pad c\xc3\xb3smico", "pad cosmico sonador muy ancho" } };
        for (auto& c : chipText)
        {
            auto* b = chips.add (new Pill (U (c[0]))); b->acc = C::rose; b->fontH = 11.5f;
            const juce::String t = U (c[1]);
            b->onClick = [this, t] { prompt.setText (t, false); doCreate (false); };
            addAndMakeVisible (b);
        }
        // presets
        // navegador por categorias (submenus), como el de un sintetizador
        {
            auto* root = presets.getRootMenu();
            juce::String cat; juce::PopupMenu sub;
            auto flush = [&] { if (cat.isNotEmpty()) root->addSubMenu (cat, sub); sub = juce::PopupMenu(); };
            for (int i = 0; i < p.getNumPrograms(); ++i)
            {
                const auto c = TopGenesisProcessor::getProgramCategory (i);
                if (i == 0) { root->addItem (i + 1, p.getProgramName (i)); root->addSeparator(); continue; }
                if (c != cat) { flush(); cat = c; }
                sub.addItem (i + 1, p.getProgramName (i));
            }
            flush();
            // los mismos sonidos agrupados por estilo (trap de Atlanta, Detroit, drill, phonk...)
            using namespace gen::ai;
            static const int order[] { gAtlanta, gDetroit, gTrap, gDrill, gPlugg, gPluggnb, gRage, gPhonk, gMemphis, gJersey, gBoomBap, gReggaeton, gDembow, gDancehall,
                                       gSalsa, gMerengue, gBachata, gCumbia, gReggae, gAfro, gFunk, gRnb, gLofi, gHouse, gFutureBass, gSynthwave, gPop, -1 };
            juce::PopupMenu styles;
            for (int g : order)
            {
                juce::PopupMenu m;
                for (int i = 1; i < p.getNumPrograms(); ++i) if (TopGenesisProcessor::getProgramGenre (i) == g) m.addItem (kStyleIds + i + 1, p.getProgramName (i));
                if (m.getNumItems() == 0) continue;
                auto name = g < 0 ? U ("Sin estilo (instrumentos)") : U (genreName (g));
                styles.addSubMenu (name.substring (0, 1).toUpperCase() + name.substring (1) + "  (" + juce::String (m.getNumItems()) + ")", m);
            }
            root->addSeparator();
            root->addSubMenu (U ("POR ESTILO  ›"), styles);
        }
        prev.onClick = [this] { stepPreset (-1); }; next.onClick = [this] { stepPreset (1); };
        prev.setTooltip (U ("Sonido anterior")); next.setTooltip (U ("Sonido siguiente"));
        prev.acc = next.acc = C::gold; prev.fontH = next.fontH = 18.0f; prev.dot = next.dot = false;
        presets.onChange = [this] { int i = presets.getSelectedId() - 1; if (i >= kStyleIds) i -= kStyleIds; if (i >= 0 && i < proc.getNumPrograms() && ! updating) { proc.setCurrentProgram (i); syncAi(); } };
        presets.setTooltip (U ("Sonidos de fábrica hechos por la IA con descripciones por género."));

        for (auto* c : std::initializer_list<juce::Component*> { &prev, &next, &prompt, &create, &again, &lines, &presets, &engine, &wave1, &wave2, &ratio, &timbre, &body, &detune, &unison, &sub, &noise, &mix2, &semi2,
                                                                   &ftype, &cutoff, &reso, &fenv, &fdec, &lfo, &lfoRate, &att, &dec, &sus, &rel, &punch, &glide, &mono,
                                                                   &drive, &crush, &chorusK, &delayK, &reverbK, &width, &volume, &dtime, &arpOn, &pattern, &order, &rate, &chord, &octK, &gateK, &swingK, &octave, &keys })
            addAndMakeVisible (c);
        lines.setInterceptsMouseClicks (false, false);
        keys.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffe9e4fb));
        keys.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff120c26));
        keys.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff6a5d99));
        keys.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, C::cyan.withAlpha (0.75f));
        keys.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, C::violet.withAlpha (0.35f));
        keys.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::black.withAlpha (0.4f));
        keys.setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, C::deep);
        keys.setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, C::cyan);
        keys.setAvailableRange (24, 96); keys.setOctaveForMiddleC (5); keys.setKeyWidth (1220.0f / 43.0f - 0.05f); keys.setScrollButtonsVisible (false);
        keys.setWantsKeyboardFocus (false);

        // el oido
        ear.acc = C::gold; ear.fontH = 12.5f; ear.setClickingTogglesState (true);
        ear.setTooltip (U ("Top Génesis escucha tu canción (arrastra el beat aquí o usa Top Génesis Oído en el master) y te propone sonidos que van con ella."));
        ear.onClick = [this] { showListen (ear.getToggleState()); };
        addAndMakeVisible (ear);
        addChildComponent (listen);
        listen.onCreate = [this] (const juce::String& t) { prompt.setText (t, false); doCreate (false); };
        listen.onClose = [this] { showListen (false); };

        layout();
        syncAi();
        juce::Component::SafePointer<MainView> self (this);
        proc.onPatchChanged = [self] { juce::MessageManager::callAsync ([self] { if (self != nullptr) self->syncAi(); }); };
    }
    ~MainView() override { proc.onPatchChanged = nullptr; }

    void layout()
    {
        // cabecera
        prev.setBounds (872, 22, 32, 30); presets.setBounds (910, 22, 302, 30); next.setBounds (1218, 22, 32, 30);
        // IA
        prompt.setBounds (48, 112, 820, 46);
        create.setBounds (882, 112, 170, 46);
        again.setBounds (1064, 112, 172, 46);
        for (int i = 0; i < chips.size(); ++i) chips[i]->setBounds (48 + i * 132, 168, 124, 26);
        lines.setBounds (44, 200, 1200, 60);
        // galaxia: 30..700 x 278..500 ; arpegio 710..1250
        arpOn.setBounds (850, 285, 116, 26); chord.setBounds (1068, 285, 168, 26);
        pattern.setBounds (726, 322, 176, 26); rate.setBounds (910, 322, 150, 26); order.setBounds (1068, 322, 168, 26);
        octK.setBounds (1012, 418, 74, 78); gateK.setBounds (1088, 418, 74, 78); swingK.setBounds (1164, 418, 74, 78);
        // fila de abajo: y 514..770
        engine.setBounds (44, 544, 446, 26);
        wave1.setBounds (44, 586, 130, 26); wave2.setBounds (44, 620, 130, 26); ratio.setBounds (44, 654, 130, 26); octave.setBounds (44, 684, 130, 76);
        const int kw = 76, kh = 84;
        Knob* motor[] { &timbre, &body, &detune, &unison, &mix2, &semi2, &sub, &noise };
        for (int i = 0; i < 8; ++i) motor[i]->setBounds (186 + (i % 4) * kw, 584 + (i / 4) * (kh + 6), kw, kh);
        ftype.setBounds (630, 518, 120, 24);
        Knob* filt[] { &cutoff, &reso, &fenv, &fdec, &lfo, &lfoRate };
        for (int i = 0; i < 6; ++i) filt[i]->setBounds (520 + (i % 3) * kw, 584 + (i / 3) * (kh + 6), kw, kh);
        mono.setBounds (906, 518, 84, 24);
        Knob* env[] { &att, &dec, &sus, &rel, &punch, &glide };
        for (int i = 0; i < 6; ++i) env[i]->setBounds (776 + (i % 3) * kw, 584 + (i / 3) * (kh + 6), kw, kh);
        dtime.setBounds (1150, 518, 92, 24);
        Knob* fx[] { &drive, &crush, &chorusK, &delayK, &reverbK, &width };
        for (int i = 0; i < 6; ++i) fx[i]->setBounds (1024 + (i % 3) * kw, 584 + (i / 3) * (kh + 6), kw, kh);
        volume.setBounds (692, 3, 76, 80);
        ear.setBounds (436, 22, 236, 32);
        listen.setBounds (30, 276, 1220, 224);
        keys.setBounds (30, 778, 1220, 56);
    }

    void showListen (bool on)
    {
        listen.setVisible (on); ear.setToggleState (on, juce::dontSendNotification);
        if (on) listen.toFront (false);
    }
    // arrastrar una cancion encima del plugin
    bool isInterestedInFileDrag (const juce::StringArray& files) override { for (auto& f : files) if (isAudioFile (f)) return true; return false; }
    void fileDragEnter (const juce::StringArray&, int, int) override { showListen (true); listen.dragHint (true); }
    void fileDragExit (const juce::StringArray&) override { listen.dragHint (false); }
    void filesDropped (const juce::StringArray& files, int, int) override
    {
        listen.dragHint (false);
        for (auto& f : files) if (isAudioFile (f)) { showListen (true); listen.hearFile (juce::File (f)); break; }
    }

    void stepPreset (int d)
    {
        const int n = proc.getNumPrograms();
        int i = proc.isCustom() ? proc.getCurrentProgram() : proc.getCurrentProgram() + d;
        if (proc.isCustom() && d < 0) i = proc.getCurrentProgram() - 1;
        i = ((i % n) + n) % n;
        proc.setCurrentProgram (i); syncAi();
    }
    void doCreate (bool newVersion)
    {
        auto text = prompt.getText().trim();
        if (text.isEmpty()) { prompt.grabKeyboardFocus(); return; }
        proc.create (text, newVersion);
        syncAi();
        lines.flash = 1.0f; birth = 1.0f;
    }
    void syncAi()
    {
        const auto a = proc.lastAi();
        lines.understood = a.understood; lines.made = a.made; lines.tip = a.tip; lines.repaint();
        if (a.text.isNotEmpty() && ! prompt.hasKeyboardFocus (true)) prompt.setText (a.text, false);
        if (! updating)
        {
            updating = true;
            if (proc.isCustom()) { presets.setSelectedId (0, juce::dontSendNotification); presets.setText (U ("Tu sonido: ") + a.text.substring (0, 40), juce::dontSendNotification); }
            else presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
            updating = false;
        }
    }

    void tick()
    {
        const float dt = 1.0f / 30.0f;
        t += dt; rot += dt * 0.25f;
        lines.flash *= 0.92f; if (lines.flash > 0.01f) lines.repaint();
        birth *= 0.95f;
        const float pk = proc.outPeak.load();
        level += (pk - level) * 0.3f;
        pulse = std::max (pulse * 0.82f, proc.visPulse.exchange (0.0f));
        repaint (galaxyBox.toNearestInt().expanded (4));
        repaint (arpBox.toNearestInt().expanded (4));
    }

    void paint (juce::Graphics& g) override
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageTransformed (bg, juce::AffineTransform::scale (0.5f));
        // cabecera
        g.setFont (sans (32.0f, true));
        g.setGradientFill (juce::ColourGradient (C::gold, 44, 20, C::rose, 330, 56, false));
        g.drawText (U ("TOP GÉNESIS"), 44, 16, 360, 40, juce::Justification::centredLeft, false);
        g.setFont (sans (12.5f)); g.setColour (C::dim);
        g.drawText (U ("AnalogHM  ·  sintetizador que crea el sonido que le describes"), 46, 54, 520, 18, juce::Justification::centredLeft, false);
        g.setFont (sans (11.0f, true)); g.setColour (C::dim);
        g.drawText (U ("SONIDOS"), 780, 22, 84, 30, juce::Justification::centredRight, false);
        // paneles
        glass (g, { 30, 84, 1220, 182 }, C::cyan);
        panelTitle (g, { 30, 84, 1220, 182 }, U ("IA GÉNESIS  ·  describe el sonido y la IA lo crea (funciona sin internet)"), C::cyan);
        glass (g, galaxyBox, C::violet);
        glass (g, arpBox, C::gold);
        panelTitle (g, arpBox, U ("ARPEGIADOR"), C::gold);
        const juce::Rectangle<float> pm { 30, 508, 470, 262 }, pf { 508, 508, 256, 262 }, pe { 772, 508, 244, 262 }, px { 1024, 508, 226, 262 };
        glass (g, pm, C::cyan); panelTitle (g, pm, "MOTOR", C::cyan);
        glass (g, pf, C::rose); panelTitle (g, pf, U ("FILTRO · LFO"), C::rose);
        glass (g, pe, C::gold); panelTitle (g, pe, "ENVOLVENTE", C::gold);
        glass (g, px, C::mint); panelTitle (g, px, "EFECTOS", C::mint);
        drawGalaxy (g);
        drawSteps (g);
    }

private:
    // La galaxia: brazos en espiral hechos con la onda que suena; las notas son estrellas en orbita
    void drawGalaxy (juce::Graphics& g)
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (galaxyBox.reduced (2).toNearestInt());
        const juce::Point<float> c { galaxyBox.getCentreX() - 40, galaxyBox.getCentreY() + 6 };
        const float lv = juce::jlimit (0.0f, 1.0f, level * 1.6f);
        glow (g, c, 210.0f, C::violet, 0.10f + 0.12f * lv);
        glow (g, c, 120.0f, C::rose, 0.08f + 0.15f * lv + 0.1f * birth);
        const int N = TopGenesisProcessor::kScope;
        const int sp = proc.scopePos.load();
        for (int arm = 0; arm < 3; ++arm)
        {
            const float base = rot + (float) arm * k2Pi / 3.0f;
            for (int i = 0; i < 180; ++i)
            {
                const float u = (float) i / 180.0f;
                const float th = base + u * 3.8f;
                const float s = proc.scope[(size_t) ((sp - 1 - i * 3 - arm * 7 + N * 4) % N)].load();
                const float rr = (14.0f + u * 175.0f) * (1.0f + 0.10f * birth) + s * 40.0f * (0.3f + u);
                const juce::Point<float> pt (c.x + std::cos (th) * rr, c.y + std::sin (th) * rr * 0.52f);
                const auto col = C::gold.interpolatedWith (C::rose, juce::jlimit (0.0f, 1.0f, u * 1.6f)).interpolatedWith (C::cyan, juce::jlimit (0.0f, 1.0f, (u - 0.5f) * 2.0f));
                const float a = (1.0f - u * 0.75f) * (0.30f + 0.7f * std::min (1.0f, std::abs (s) * 4.0f + 0.15f));
                const float sz = 1.2f + 2.6f * (1.0f - u) + std::abs (s) * 6.0f;
                if (i % 9 == 0) glow (g, pt, sz * 3.0f, col, a * 0.35f);
                g.setColour (col.withAlpha (a)); g.fillEllipse (pt.x - sz * 0.5f, pt.y - sz * 0.5f, sz, sz);
            }
        }
        // estrellas de las notas activas: orbita segun la altura
        const juce::uint64 lo = proc.noteMaskLo.load(), hi = proc.noteMaskHi.load();
        for (int n = 0; n < 128; ++n)
        {
            const bool on = n < 64 ? ((lo >> n) & 1) : ((hi >> (n - 64)) & 1);
            if (! on) continue;
            const float r = 40.0f + (float) (n - 24) * 2.6f;
            const float a = t * (0.6f + (float) (n % 12) * 0.05f) + (float) n * 0.9f;
            const juce::Point<float> pt (c.x + std::cos (a) * r, c.y + std::sin (a) * r * 0.52f);
            glow (g, pt, 16.0f, C::cyan, 0.8f);
            g.setColour (juce::Colours::white); g.fillEllipse (pt.x - 2.6f, pt.y - 2.6f, 5.2f, 5.2f);
        }
        // nucleo
        glow (g, c, 30.0f + 30.0f * lv + 20.0f * pulse, C::gold, 0.7f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white, c.x, c.y, C::gold.withAlpha (0.0f), c.x + 12 + 6 * lv, c.y, true));
        g.fillEllipse (c.x - 12 - 6 * lv, c.y - 12 - 6 * lv, 24 + 12 * lv, 24 + 12 * lv);
        g.setFont (sans (11.0f, true)); g.setColour (C::dim);
        g.drawText (U ("GALAXIA DEL SONIDO"), (int) galaxyBox.getX() + 18, (int) galaxyBox.getY() + 10, 300, 16, juce::Justification::centredLeft, false);
        g.setFont (sans (11.0f)); g.setColour (C::faint.brighter (0.5f));
        const int v = proc.voicesOn.load();
        g.drawText (v == 0 ? U ("toca una nota") : juce::String (v) + (v == 1 ? U (" estrella sonando") : U (" estrellas sonando")),
                    (int) galaxyBox.getRight() - 220, (int) galaxyBox.getBottom() - 24, 200, 16, juce::Justification::centredRight, false);
    }
    // Los pasos del patron como planetas en fila: llenos = suena, mas grande = acento, anillo = en octavas
    void drawSteps (juce::Graphics& g)
    {
        const int pid = (int) std::lround (st.getRawParameterValue ("arpPattern")->load());
        const bool on = st.getRawParameterValue ("arpOn")->load() > 0.5f;
        const auto& pat = gen::pattern (pid);
        const int L = std::min (16, (int) pat.s.size() == 1 ? 16 : (int) pat.s.size());
        const int cur = proc.visPattern.load() == pid ? proc.visStep.load() : -1;
        const float x0 = arpBox.getX() + 30, x1 = arpBox.getRight() - 30, y = arpBox.getY() + 108;
        const float dx = (x1 - x0) / (float) std::max (1, L - 1);
        // linea de orbita
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawLine (x0, y, x1, y, 1.0f);
        for (int i = 0; i < L; ++i)
        {
            const auto& s = pat.s.size() == 1 ? pat.s[0] : pat.s[(size_t) i];
            const float x = x0 + dx * (float) i;
            const float rad = s.on ? 5.0f + 5.0f * s.acc : 3.0f;
            const bool now = on && i == cur;
            if (s.on)
            {
                const auto col = (i % 4 == 0) ? C::gold : C::rose.interpolatedWith (C::gold, 0.3f);
                if (now) glow (g, { x, y }, rad * 3.2f, col, 0.9f);
                g.setGradientFill (juce::ColourGradient (col.interpolatedWith (juce::Colours::white, now ? 0.6f : 0.0f), x - rad * 0.4f, y - rad * 0.4f, col.darker (0.8f).withAlpha (on ? 1.0f : 0.4f), x + rad, y + rad, true));
                g.fillEllipse (x - rad, y - rad, 2 * rad, 2 * rad);
                if (s.dbl) { g.setColour (C::cyan.withAlpha (0.8f)); g.drawEllipse (x - rad - 4, y - rad * 0.45f - 2, 2 * rad + 8, rad * 0.9f + 4, 1.2f); }
                if (s.idx == gen::kAll) { g.setColour (juce::Colours::white.withAlpha (0.7f)); for (int k = 0; k < 3; ++k) g.fillEllipse (x - 1.5f, y - rad - 9 - k * 5.0f, 3, 3); }
            }
            else { g.setColour (juce::Colours::white.withAlpha (now ? 0.5f : 0.18f)); g.fillEllipse (x - rad, y - rad, 2 * rad, 2 * rad); }
            if (i % 4 == 0) { g.setFont (sans (10.0f)); g.setColour (C::faint.brighter (0.4f)); g.drawText (juce::String (i / 4 + 1), juce::Rectangle<float> (x - 10, y + 16, 20, 12), juce::Justification::centred, false); }
        }
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        static const char* help[] { "Libre: una nota por paso, en el orden elegido.", "Dembow: 3+3+2, el golpe del reguet\xc3\xb3n.", "Trap: dobles r\xc3\xa1pidos y saltos de octava.",
            "Montuno: piano en octavas con anticipaciones (2 compases).", "Merengue: guajeo de piano en octavas.", "Skank: acorde corto en los tiempos 2 y 4.",
            "Bachata: requinto que sube y baja.", "Afro: tresillo con aire.", "Detroit: piano que rebota y deja huecos.",
            "Plugg: melod\xc3\xad" "a saltarina de juguete.", "Drill: notas en grupos de tres a destiempo.", "Jersey: r\xc3\xa1" "fagas de tres golpes." };
        g.drawFittedText (U (help[juce::jlimit (0, 11, pid)]), juce::Rectangle<int> ((int) arpBox.getX() + 18, (int) arpBox.getBottom() - 62, 270, 48), juce::Justification::centredLeft, 2);
        if (! on) { g.setFont (sans (12.0f, true)); g.setColour (C::faint.brighter (0.6f)); g.drawText (U ("apagado: cada tecla suena normal"), juce::Rectangle<float> (x0, y - 46, 300, 16), juce::Justification::centredLeft, false); }
    }

    TopGenesisProcessor& proc;
    APVTS& st;
    juce::Image bg;
    const juce::Rectangle<float> galaxyBox { 30, 276, 672, 224 }, arpBox { 710, 276, 540, 224 };
    juce::TextEditor prompt;
    Pill create { U ("CREAR  ✦") }, again { U ("OTRA VERSIÓN") };
    juce::OwnedArray<Pill> chips;
    AiLines lines;
    juce::ComboBox presets;
    Pill prev { U ("‹") }, next { U ("›") };
    ChoiceRow engine;
    Combo wave1, wave2, ratio;
    Knob timbre, body, detune, unison, sub, noise, mix2, semi2;
    Combo ftype;
    Knob cutoff, reso, fenv, fdec, lfo, lfoRate;
    Knob att, dec, sus, rel, punch, glide;
    Toggle mono;
    Knob drive, crush, chorusK, delayK, reverbK, width, volume;
    Combo dtime;
    Toggle arpOn;
    Combo pattern, order, rate, chord;
    Knob octK, gateK, swingK, octave;
    juce::MidiKeyboardComponent keys;
    Pill ear { U ("ESCUCHAR TU CANCIÓN") };
    ListenPanel listen;
    bool updating = false;
    float t = 0, rot = 0, level = 0, pulse = 0, birth = 0;
};
} // namespace gnui

//==============================================================================
TopGenesisEditor::TopGenesisEditor (TopGenesisProcessor& p) : juce::AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    view = std::make_unique<gnui::MainView> (p);
    addAndMakeVisible (*view);
    view->setBounds (0, 0, W, H);
    setWantsKeyboardFocus (false);
    // ventana de cualquier tamano (40 % a 200 %) sin deformarse; recuerda el ultimo tamano
    setResizable (true, true);
    setResizeLimits (W * 2 / 5, H * 2 / 5, W * 2, H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    double scale = (double) p.apvts.state.getProperty ("uiScale", 0.0);
    if (scale < 0.4 || scale > 2.0)
    {
        scale = 0.85;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (0.4, 0.85, std::min ((d->userArea.getWidth() - 40) / (double) W, (d->userArea.getHeight() - 80) / (double) H));
    }
    setSize (juce::roundToInt (W * scale), juce::roundToInt (H * scale));
    ready = true;
    startTimerHz (30);
}
TopGenesisEditor::~TopGenesisEditor() { stopTimer(); setLookAndFeel (nullptr); }
void TopGenesisEditor::tickNow() { view->tick(); }
void TopGenesisEditor::openListen() { view->showListen (true); }
void TopGenesisEditor::paint (juce::Graphics& g) { g.fillAll (gnui::C::voidc); }
void TopGenesisEditor::resized()
{
    const float s = std::min ((float) getWidth() / (float) W, (float) getHeight() / (float) H);
    const float x = ((float) getWidth() - W * s) * 0.5f, y = ((float) getHeight() - H * s) * 0.5f;
    view->setTransform (juce::AffineTransform::scale (s).translated (x, y));
    if (ready) proc.apvts.state.setProperty ("uiScale", (double) s, nullptr);
}
