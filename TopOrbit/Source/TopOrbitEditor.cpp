#include "TopOrbitEditor.h"

namespace orbui
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi, k2Pi = juce::MathConstants<float>::twoPi;
static float gClock = 0.0f;   // reloj de la animacion (segundos), lo avanza la ventana

namespace C
{
    const juce::Colour voidc { 0xff02040b }, deep { 0xff0a1122 }, edge { 0xff2a3a5c },
                       text { 0xffeef4ff }, dim { 0xff96a6c4 }, faint { 0xff4d5a76 },
                       cyan { 0xff4fe3ff }, violet { 0xff9c7bff }, gold { 0xffffcf6a }, rose { 0xffff5f96 },
                       mint { 0xff5dffb4 }, ice { 0xffc9ecff };
}
static juce::Colour bandCol (int b)
{
    static const juce::Colour c[] { C::cyan, C::violet, C::gold, C::rose };
    return c[juce::jlimit (0, 3, b)];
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
// destello en cruz de una estrella brillante
static void flare (juce::Graphics& g, juce::Point<float> c, float len, juce::Colour col, float a)
{
    if (a <= 0.01f) return;
    g.setGradientFill (juce::ColourGradient (col.withAlpha (a), c.x, c.y, col.withAlpha (0.0f), c.x + len, c.y, true));
    g.fillRect (c.x - len, c.y - 0.6f, 2 * len, 1.2f);
    g.fillRect (c.x - 0.6f, c.y - len, 1.2f, 2 * len);
}
static juce::String hzText (float f)
{
    return f >= 1000.0f ? juce::String (f / 1000.0f, f >= 10000.0f ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz";
}

// Panel de cristal oscuro con borde de luz; un cometa pequeno recorre el borde (cada panel a su ritmo)
static void glass (juce::Graphics& g, juce::Rectangle<float> r, int seed, juce::Colour accent, float rad = 16.0f)
{
    g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (r.translated (0, 4), rad);
    g.setGradientFill (juce::ColourGradient (C::deep.brighter (0.25f).withAlpha (0.72f), r.getX(), r.getY(), C::deep.withAlpha (0.9f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    // brillo de cristal arriba
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.045f), r.getX(), r.getY(), juce::Colours::transparentWhite, r.getX(), r.getY() + 40.0f, false));
    g.fillRoundedRectangle (r.withHeight (40.0f), rad);
    g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.42f), r.getX(), r.getY(), C::violet.withAlpha (0.08f), r.getRight(), r.getBottom(), false));
    g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
    juce::Path border; border.addRoundedRectangle (r.reduced (0.5f), rad);
    const float len = border.getLength();
    if (len <= 1.0f) return;
    const float speed = 70.0f + 9.0f * (float) seed, pos = std::fmod (gClock * speed + (float) seed * 311.0f, len);
    for (int k = 0; k < 7; ++k)
    {
        const float d = pos - (float) k * 7.0f;
        const auto p = border.getPointAlongPath (d < 0 ? d + len : d);
        glow (g, p, 7.0f - (float) k * 0.6f, accent, 0.55f * (1.0f - (float) k / 7.0f));
    }
    const auto head = border.getPointAlongPath (pos);
    g.setColour (juce::Colours::white.withAlpha (0.85f)); g.fillEllipse (head.x - 1.3f, head.y - 1.3f, 2.6f, 2.6f);
}

//==============================================================================
// Fondo: nebulosa fria (azul y turquesa) con un brazo violeta, una galaxia espiral lejana, estrellas y orbitas.
// Se dibuja a la resolucion real de la pantalla (k = pixeles por punto) para que no se vea borroso al agrandar.
static juce::Image makeSpace (int W, int H, float k)
{
    const int w = W / 4, h = H / 4;
    juce::Image neb (juce::Image::RGB, w, h, true);
    {
        juce::Image::BitmapData bd (neb, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const float u = (float) x / (float) w, v = (float) y / (float) h;
                const float q = fbm (u * 2.2f, v * 2.6f, 41);
                const float n = fbm (u * 3.0f + 2.0f * q, v * 2.4f + 1.6f * q, 77);
                const float n2 = fbm (u * 4.2f + 5.0f, v * 3.0f + 2.1f * q, 13);
                const float teal = std::exp (-(sq (u - 0.22f) / 0.12f + sq (v - 0.55f) / 0.30f));
                const float vio = std::exp (-(sq (u - 0.80f) / 0.08f + sq (v - 0.22f) / 0.14f));
                const float pink = std::exp (-(sq (u - 0.62f) / 0.05f + sq (v - 0.86f) / 0.04f));
                const float a = juce::jlimit (0.0f, 1.0f, (n - 0.38f) * 2.5f) * teal;
                const float b = juce::jlimit (0.0f, 1.0f, (n2 - 0.40f) * 2.6f) * vio;
                const float c = juce::jlimit (0.0f, 1.0f, (n - 0.42f) * 2.2f) * pink;
                const float r = 3 + a * 20 + b * 120 + c * 150, gg = 5 + a * 120 + b * 50 + c * 40, bb = 14 + a * 170 + b * 200 + c * 110;
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r * 0.5f), (juce::uint8) juce::jmin (255.0f, gg * 0.5f), (juce::uint8) juce::jmin (255.0f, bb * 0.5f)));
            }
    }
    const int PW = juce::roundToInt ((float) W * k), PH = juce::roundToInt ((float) H * k);
    juce::Image img (juce::Image::RGB, PW, PH, true);
    juce::Graphics g (img);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) PW / (float) w, (float) PH / (float) h));
    g.addTransform (juce::AffineTransform::scale (k));
    // galaxia espiral lejana (abajo a la derecha)
    {
        const juce::Point<float> gc ((float) W * 0.88f, (float) H * 0.80f);
        juce::Random rr (77);
        for (int i = 0; i < 900; ++i)
        {
            const float t = rr.nextFloat(), arm = (float) (i % 2) * kPi;
            const float ang = arm + t * 7.0f + (rr.nextFloat() - 0.5f) * 0.5f, rad = 6.0f + t * 70.0f;
            const float x = gc.x + std::cos (ang) * rad, y = gc.y + std::sin (ang) * rad * 0.42f;
            g.setColour ((t < 0.25f ? C::gold : C::ice).withAlpha (0.12f + 0.25f * (1.0f - t)));
            g.fillEllipse (x - 0.7f, y - 0.7f, 1.4f, 1.4f);
        }
        glow (g, gc, 26.0f, C::gold, 0.35f);
    }
    juce::Random rnd (2026121107);
    for (int i = 0; i < 1500; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
        const float m = std::pow (rnd.nextFloat(), 3.2f), s = 0.45f + m * 1.5f, tint = rnd.nextFloat();
        const auto col = tint < 0.25f ? C::ice : tint < 0.35f ? juce::Colour (0xffffe6c4) : juce::Colours::white;
        g.setColour (col.withAlpha (0.18f + 0.8f * m)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    for (int i = 0; i < 4; ++i)
    {
        const float rx = 420.0f + 130.0f * (float) i, ry = rx * 0.30f;
        g.setColour ((i % 2 ? C::violet : C::cyan).withAlpha (0.06f));
        g.drawEllipse ((float) W * 0.5f - rx, (float) H * 0.52f - ry, 2 * rx, 2 * ry, 1.2f);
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
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C::cyan.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, C::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf00b1224));
    setColour (juce::TooltipWindow::textColourId, C::text);
    setColour (juce::TooltipWindow::outlineColourId, C::edge);
}

// Perilla "planeta con anillo": disco con bandas de nubes, anillo inclinado, un satelite que gira solo y una
// luna en el borde que marca el valor con su estela.
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float R = (float) std::min (w, h) * 0.5f - 4.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const bool bip = (bool) s.getProperties()["bipolar"];
    const bool on = s.isEnabled();
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId).withMultipliedAlpha (on ? 1.0f : 0.35f);
    const float ang = a0 + pos * (a1 - a0), from = bip ? (a0 + a1) * 0.5f : a0;
    const float tr = R - 4.0f;
    const bool big = R > 34.0f;
    for (int i = 0; i <= 20; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 20.0f, b = (i % 5 == 0) ? 1.0f : 0.0f;
        const float r0 = tr + 2.0f, r1 = tr + (b > 0 ? 5.0f : 3.5f);
        g.setColour (juce::Colours::white.withAlpha (b > 0 ? 0.28f : 0.10f));
        g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0, cx + std::sin (a) * r1, cy - std::cos (a) * r1, 1.0f);
    }
    juce::Path bg; bg.addCentredArc (cx, cy, tr, tr, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.strokePath (bg, juce::PathStrokeType (big ? 6.0f : 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs (ang - from) > 0.005f)
    {
        juce::Path arc; arc.addCentredArc (cx, cy, tr, tr, 0, std::min (from, ang), std::max (from, ang), true);
        g.setColour (col.withAlpha (0.18f)); g.strokePath (arc, juce::PathStrokeType (big ? 14.0f : 9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (col.withMultipliedSaturation (0.6f), cx - tr, cy + tr, col, cx + tr, cy - tr, false));
        g.strokePath (arc, juce::PathStrokeType (big ? 3.5f : 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // planeta
    const float rb = tr * 0.64f;
    glow (g, { cx, cy }, rb * 1.5f, col, 0.2f);
    juce::Path ringBack; ringBack.addCentredArc (cx, cy, rb * 1.5f, rb * 0.38f, -0.35f, kPi * 0.5f, kPi * 1.5f, true);
    g.setColour (col.withAlpha (0.3f)); g.strokePath (ringBack, juce::PathStrokeType (1.2f));
    g.setGradientFill (juce::ColourGradient (col.interpolatedWith (C::ice, 0.15f).interpolatedWith (C::deep, 0.45f), cx - rb * 0.45f, cy - rb * 0.5f, juce::Colour (0xff02040a), cx + rb, cy + rb, true));
    g.fillEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    juce::Path sh; sh.addEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    g.saveState(); g.reduceClipRegion (sh);
    // bandas de nubes que se desplazan despacio
    const float drift = std::fmod (gClock * 6.0f, rb * 2.0f);
    for (int k = -3; k <= 3; ++k)
    {
        const float yy = cy + (float) k * rb * 0.3f;
        g.setColour (col.withAlpha (0.06f + 0.03f * (float) (k & 1)));
        g.fillRoundedRectangle (cx - rb * 1.6f + drift - rb * 0.6f * (float) (k & 1), yy - 1.6f, rb * 2.6f, 3.2f, 1.6f);
    }
    // terminador (lado de sombra)
    g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, cx - rb * 0.2f, cy - rb * 0.2f, juce::Colours::black.withAlpha (0.55f), cx + rb, cy + rb, false));
    g.fillEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    g.restoreState();
    juce::Path ringFront; ringFront.addCentredArc (cx, cy, rb * 1.5f, rb * 0.38f, -0.35f, -kPi * 0.5f, kPi * 0.5f, true);
    g.setColour (col.withAlpha (0.55f)); g.strokePath (ringFront, juce::PathStrokeType (1.4f));
    // satelite que orbita el planeta (vivo)
    if (on)
    {
        const float sa = gClock * (big ? 0.9f : 1.3f) + cx * 0.05f;
        const float ex = std::cos (sa) * rb * 1.5f, ey = std::sin (sa) * rb * 0.38f;
        const float c0 = std::cos (-0.35f), s0 = std::sin (-0.35f);
        const juce::Point<float> sp (cx + ex * c0 - ey * s0, cy + ex * s0 + ey * c0);
        if (std::sin (sa) > 0.0f || sp.getDistanceFrom ({ cx, cy }) > rb)
        {
            glow (g, sp, big ? 6.0f : 4.0f, C::ice, 0.7f);
            g.setColour (juce::Colours::white); g.fillEllipse (sp.x - 1.2f, sp.y - 1.2f, 2.4f, 2.4f);
        }
    }
    // luna en la posicion del valor, con estela
    for (int k = 4; k >= 1; --k)
    {
        const float ta = ang - (ang > from ? 1.0f : -1.0f) * 0.06f * (float) k;
        if ((ang > from && ta < from) || (ang < from && ta > from)) continue;
        glow (g, { cx + std::sin (ta) * tr, cy - std::cos (ta) * tr }, (big ? 9.0f : 6.0f) - (float) k, col, 0.35f - 0.07f * (float) k);
    }
    const juce::Point<float> head (cx + std::sin (ang) * tr, cy - std::cos (ang) * tr);
    glow (g, head, big ? 13.0f : 9.0f, col, 0.9f);
    const float hr = big ? 3.2f : 2.4f;
    g.setColour (juce::Colours::white); g.fillEllipse (head.x - hr, head.y - hr, 2 * hr, 2 * hr);
}

void LnF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (b.isMouseOver (true) ? C::cyan : C::edge.brighter (0.3f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    juce::Path tri; const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (C::cyan); g.fillPath (tri);
}
void LnF::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (14, 0, b.getWidth() - 36, b.getHeight()); l.setFont (getComboBoxFont (b)); }
juce::Font LnF::getComboBoxFont (juce::ComboBox&) { return sans (14.0f); }
juce::Font LnF::getPopupMenuFont() { return sans (14.0f); }
void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h) { g.fillAll (C::deep); g.setColour (C::edge); g.drawRect (0, 0, w, h); }

//==============================================================================
struct Pill : juce::Button
{
    juce::Colour acc = C::cyan; float fontH = 12.5f; bool lamp = true;
    Pill (const juce::String& t, bool toggles = true) : juce::Button (t) { setClickingTogglesState (toggles); }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float rad = r.getHeight() * 0.5f;
        const bool lit = getToggleState();
        if (lit) glow (g, r.getCentre(), r.getWidth() * 0.6f, acc, 0.16f + 0.04f * std::sin (gClock * 2.0f));
        g.setColour (juce::Colours::black.withAlpha (down ? 0.6f : 0.42f)); g.fillRoundedRectangle (r, rad);
        if (lit) { g.setColour (acc.withAlpha (0.12f)); g.fillRoundedRectangle (r, rad); }
        g.setColour (lit ? acc : C::edge.brighter (over ? 0.6f : 0.25f)); g.drawRoundedRectangle (r, rad, lit ? 1.5f : 1.0f);
        int trim = 0;
        if (lamp)
        {
            const juce::Point<float> pl (r.getX() + rad, r.getCentreY());
            if (lit) glow (g, pl, 8.0f, acc, 0.8f);
            g.setColour (lit ? juce::Colours::white : C::faint); g.fillEllipse (pl.x - 2.5f, pl.y - 2.5f, 5, 5);
            trim = (int) (rad * 1.6f);
        }
        g.setColour (lit ? acc.interpolatedWith (juce::Colours::white, 0.35f) : (over ? C::text : C::dim));
        g.setFont (sans (fontH, lit)); g.drawFittedText (getButtonText(), getLocalBounds().withTrimmedLeft (trim).reduced (4, 0), juce::Justification::centred, 1);
    }
};

struct Knob : juce::Component
{
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String title; std::function<juce::String (float)> fmt; juce::Colour col; bool side, compact = false;
    std::function<void (double)> onUserChange;   // recibe cuanto cambio el usuario (para Unir bandas)
    double lastV = 0.0;
    Knob (APVTS& st, const juce::String& id, juce::String t, juce::Colour c, bool bipolar, bool sideLabel, std::function<juce::String (float)> f)
        : title (std::move (t)), fmt (std::move (f)), col (c), side (sideLabel)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (kPi * 1.22f, kPi * 2.78f, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, c);
        slider.getProperties().set ("bipolar", bipolar);
        slider.setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        att = std::make_unique<APVTS::SliderAttachment> (st, id, slider);
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (st.getParameter (id)))
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        lastV = slider.getValue();
        slider.onValueChange = [this]
        {
            const double v = slider.getValue(), d = v - lastV; lastV = v;
            if (onUserChange && (slider.isMouseButtonDown() || slider.hasKeyboardFocus (false))) onUserChange (d);
            repaint();
        };
        addAndMakeVisible (slider);
    }
    int textH() const { return compact ? 28 : 36; }
    void resized() override
    {
        if (side) { auto r = getLocalBounds(); slider.setBounds (r.removeFromLeft (std::min (r.getHeight(), 84))); }
        else slider.setBounds (getLocalBounds().withTrimmedBottom (textH()));
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds();
        if (side) { r = r.withTrimmedLeft (slider.getRight() + 4); r = r.withSizeKeepingCentre (r.getWidth(), 38); }
        else r = r.removeFromBottom (textH());
        const auto j = side ? juce::Justification::centredLeft : juce::Justification::centred;
        g.setFont (sans (compact ? 11.5f : 13.5f, true)); g.setColour (isEnabled() ? C::text : C::faint);
        g.drawText (title, r.removeFromTop (compact ? 14 : 18), j, false);
        g.setFont (sans (compact ? 11.5f : 13.0f)); g.setColour (isEnabled() ? col.interpolatedWith (C::text, 0.3f) : C::faint);
        g.drawText (fmt ((float) slider.getValue()), r, side ? juce::Justification::topLeft : juce::Justification::centredTop, false);
    }
};

static juce::String widthText (float v)
{
    const int i = juce::roundToInt (v);
    if (i <= -100) return "Mono";
    return i == 0 ? juce::String ("0") : (i > 0 ? "+" : "") + juce::String (i);
}
static juce::String panText (float v)
{
    const int i = juce::roundToInt (v);
    return i == 0 ? juce::String ("Centro") : (i < 0 ? "L " + juce::String (-i) : "R " + juce::String (i));
}
static juce::String rotText (float v)
{
    const int i = juce::roundToInt (v);
    return i == 0 ? U ("0\xc2\xb0") : juce::String (std::abs (i)) + U ("\xc2\xb0 ") + (i < 0 ? "L" : "R");
}

//==============================================================================
// Espectro de ancho: FFT del Medio y los Lados de la salida, en 180 puntos de 20 Hz a 20 kHz
struct WidthSpectrum
{
    static constexpr int order = 12, size = 1 << order, points = 180;
    juce::dsp::FFT fft { order };
    std::vector<float> win, bm, bs;
    std::array<float, points> width {}, level {};
    WidthSpectrum() : win ((size_t) size), bm ((size_t) size * 2), bs ((size_t) size * 2)
    {
        for (int i = 0; i < size; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (k2Pi * (float) i / (float) (size - 1));
        level.fill (-100.0f);
    }
    static float freqOf (int i) { return 20.0f * std::pow (1000.0f, (float) i / (float) (points - 1)); }
    void update (TopOrbitProcessor& p)
    {
        const int end = p.scopePos.load (std::memory_order_acquire);
        for (int i = 0; i < size; ++i)
        {
            const int k = (end - size + i + orb::scopeSize) % orb::scopeSize;
            const float l = p.scopeL[(size_t) k].load (std::memory_order_relaxed), r = p.scopeR[(size_t) k].load (std::memory_order_relaxed);
            bm[(size_t) i] = 0.5f * (l + r) * win[(size_t) i]; bs[(size_t) i] = 0.5f * (l - r) * win[(size_t) i];
        }
        std::fill (bm.begin() + size, bm.end(), 0.0f); std::fill (bs.begin() + size, bs.end(), 0.0f);
        fft.performFrequencyOnlyForwardTransform (bm.data(), true);
        fft.performFrequencyOnlyForwardTransform (bs.data(), true);
        const double sr = p.sampleRate.load();
        const float binHz = (float) sr / (float) size;
        for (int i = 0; i < points; ++i)
        {
            const float f0 = freqOf (i) / 1.03f, f1 = freqOf (i) * 1.03f;
            int b0 = std::max (1, (int) std::floor (f0 / binHz)), b1 = std::max (b0, (int) std::ceil (f1 / binHz));
            b1 = std::min (b1, size / 2 - 1);
            double em = 0, es = 0;
            for (int b = b0; b <= b1; ++b) { em += (double) bm[(size_t) b] * bm[(size_t) b]; es += (double) bs[(size_t) b] * bs[(size_t) b]; }
            const double e = em + es;
            const float w = e > 1.0e-12 ? (float) (es / e) : 0.0f;
            const float lv = (float) (10.0 * std::log10 (std::max (e / (double) (b1 - b0 + 1), 1.0e-14))) - 50.0f;
            width[(size_t) i] += (w - width[(size_t) i]) * 0.25f;
            level[(size_t) i] += (lv - level[(size_t) i]) * (lv > level[(size_t) i] ? 0.5f : 0.15f);
        }
    }
    // altura de la nebulosa (0..1) en una posicion 0..1 del mapa
    float heightAt (float u) const
    {
        const float fi = juce::jlimit (0.0f, (float) (points - 1), u * (float) (points - 1));
        const int i = (int) fi; const int j = std::min (points - 1, i + 1); const float t = fi - (float) i;
        const float wv = width[(size_t) i] + (width[(size_t) j] - width[(size_t) i]) * t;
        const float lv = level[(size_t) i] + (level[(size_t) j] - level[(size_t) i]) * t;
        return std::sqrt (juce::jlimit (0.0f, 1.0f, wv)) * (0.25f + 0.75f * juce::jlimit (0.0f, 1.0f, (lv + 90.0f) / 60.0f));
    }
    float levelAt (float u) const { return juce::jlimit (0.0f, 1.0f, (level[(size_t) juce::jlimit (0, points - 1, (int) (u * (float) (points - 1)))] + 90.0f) / 60.0f); }
};

//==============================================================================
// Mapa de orbitas: cada banda es una aurora de su color; la corriente de estrellas que cruza el mapa se abre
// tanto como suena de ancha cada frecuencia. Los cortes son estrellas que se arrastran.
class BandMap : public juce::Component, public juce::SettableTooltipClient
{
public:
    TopOrbitProcessor& proc;
    WidthSpectrum& spec;
    int dragK = -1, hoverK = -1;
    struct Star { float u, lane, speed, size, phase; };
    std::vector<Star> stars;
    BandMap (TopOrbitProcessor& p, WidthSpectrum& s) : proc (p), spec (s)
    {
        setTooltip (U ("Arrastra las estrellas de los cortes para mover las bandas (doble clic = valor inicial). "
                       "Rueda del rat\xc3\xb3n sobre una banda = cambia su ancho. La corriente de estrellas muestra lo ancho que suena cada frecuencia."));
        juce::Random r (99);
        for (int i = 0; i < 260; ++i)
            stars.push_back ({ r.nextFloat(), (r.nextFloat() * 2.0f - 1.0f) * std::sqrt (r.nextFloat()), 0.015f + 0.05f * r.nextFloat(), 0.8f + 1.8f * std::pow (r.nextFloat(), 3.0f), r.nextFloat() * k2Pi });
    }
    void tick (float dt) { for (auto& s : stars) { s.u += s.speed * dt; if (s.u > 1.0f) s.u -= 1.0f; } }
    int bands() const { return 1 + (int) proc.apvts.getRawParameterValue ("bands")->load(); }
    float xOfF (float f) const { return (float) getWidth() * std::log (f / 20.0f) / std::log (1000.0f); }
    float fOfX (float x) const { return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, x / (float) getWidth())); }
    float cut (int k) const { return proc.settings().xover[(size_t) k]; }
    int bandAtF (float f, const orb::Settings& s) const
    {
        for (int k = 0; k < s.bands - 1; ++k) if (f < s.xover[(size_t) k]) return k;
        return s.bands - 1;
    }
    int bandAt (float x) const { return bandAtF (fOfX (x), proc.settings()); }
    int handleAt (float x) const
    {
        for (int k = 0; k < bands() - 1; ++k) if (std::abs (xOfF (cut (k)) - x) < 10.0f) return k;
        return -1;
    }
    juce::RangedAudioParameter* xp (int k) const { return proc.apvts.getParameter ("x" + juce::String (k + 1)); }

    void mouseMove (const juce::MouseEvent& e) override
    {
        const int h = handleAt (e.position.x);
        if (h != hoverK) { hoverK = h; setMouseCursor (h >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); repaint(); }
    }
    void mouseExit (const juce::MouseEvent&) override { hoverK = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        dragK = handleAt (e.position.x);
        if (dragK >= 0) xp (dragK)->beginChangeGesture();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragK < 0) return;
        float f = fOfX (e.position.x);
        if (dragK > 0) f = std::max (f, cut (dragK - 1) * 1.26f);
        if (dragK < bands() - 2) f = std::min (f, cut (dragK + 1) / 1.26f);
        auto* q = xp (dragK); q->setValueNotifyingHost (q->convertTo0to1 (juce::jlimit (30.0f, 15000.0f, f)));
    }
    void mouseUp (const juce::MouseEvent&) override { if (dragK >= 0) xp (dragK)->endChangeGesture(); dragK = -1; }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int k = handleAt (e.position.x);
        if (k >= 0) { auto* q = xp (k); q->beginChangeGesture(); q->setValueNotifyingHost (q->getDefaultValue()); q->endChangeGesture(); }
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        auto* q = proc.apvts.getParameter (TopOrbitProcessor::bandId ("w", bandAt (e.position.x)));
        const float v = q->convertFrom0to1 (q->getValue()) + (w.deltaY > 0 ? 5.0f : -5.0f) * (w.isReversed ? -1.0f : 1.0f);
        q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (juce::jlimit (-100.0f, 100.0f, v))); q->endChangeGesture();
    }

    void paint (juce::Graphics& g) override
    {
        const float W = (float) getWidth(), H = (float) getHeight(), cy = H * 0.5f, half = H * 0.5f - 18.0f;
        const auto s = proc.settings();
        const int nb = s.bands;
        bool anySolo = false; for (int b = 0; b < nb; ++b) anySolo = anySolo || s.solo[(size_t) b];
        // auroras de las bandas: cortinas de luz con el borde ondulando
        for (int b = 0; b < nb; ++b)
        {
            const float x0 = b == 0 ? 0.0f : xOfF (s.xover[(size_t) b - 1]), x1 = b == nb - 1 ? W : xOfF (s.xover[(size_t) b]);
            const bool live = s.on[(size_t) b] && (! anySolo || s.solo[(size_t) b]);
            const auto col = bandCol (b);
            const float w = s.on[(size_t) b] ? s.width[(size_t) b] : 0.0f, t = half * (0.5f + 0.5f * w * 0.01f) * 0.9f;
            for (int side = -1; side <= 1; side += 2)
            {
                juce::Path cur;
                cur.startNewSubPath (x0, cy);
                for (float x = x0; x <= x1 + 0.1f; x += 6.0f)
                {
                    const float wave = 5.0f * std::sin (x * 0.035f + gClock * 1.4f + (float) b * 1.7f) + 3.0f * std::sin (x * 0.011f - gClock * 0.7f);
                    cur.lineTo (std::min (x, x1), cy + (float) side * std::max (2.0f, t + wave));
                }
                cur.lineTo (x1, cy); cur.closeSubPath();
                g.setGradientFill (juce::ColourGradient (col.withAlpha (live ? 0.16f : 0.05f), 0.0f, cy, col.withAlpha (0.0f), 0.0f, cy + (float) side * (t + 12.0f), false));
                g.fillPath (cur);
            }
            g.setColour (col.withAlpha (live ? 0.04f : 0.015f)); g.fillRect (x0, 0.0f, x1 - x0, H);
            g.setColour (col.withAlpha (live ? 0.6f : 0.2f));
            const float dash[] { 5.0f, 4.0f };
            g.drawDashedLine ({ x0 + 4, cy - t, x1 - 4, cy - t }, dash, 2, 1.0f);
            g.drawDashedLine ({ x0 + 4, cy + t, x1 - 4, cy + t }, dash, 2, 1.0f);
            g.setFont (sans (12.5f, true)); g.setColour (col.withAlpha (live ? 0.95f : 0.4f));
            const juce::String lab = ! s.on[(size_t) b] ? "Apagada" : widthText (w);
            g.drawText (lab, juce::Rectangle<float> (x0, 2.0f, x1 - x0, 14.0f), juce::Justification::centred, false);
        }
        // eje de frecuencias
        g.setFont (sans (10.5f));
        for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        {
            const float x = xOfF (f);
            g.setColour (juce::Colours::white.withAlpha (0.05f)); g.drawVerticalLine ((int) x, 18.0f, H - 14.0f);
            g.setColour (C::faint); g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), juce::Rectangle<float> (x - 20, H - 13, 40, 12), juce::Justification::centred, false);
        }
        g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawHorizontalLine ((int) cy, 0.0f, W);
        // nebulosa de ancho medido (simetrica arriba y abajo)
        juce::Path top, bot, fill;
        for (int i = 0; i < WidthSpectrum::points; ++i)
        {
            const float u = (float) i / (float) (WidthSpectrum::points - 1), x = u * W, hh = half * spec.heightAt (u);
            if (i == 0) { top.startNewSubPath (x, cy - hh); bot.startNewSubPath (x, cy + hh); fill.startNewSubPath (x, cy - hh); }
            else { top.lineTo (x, cy - hh); bot.lineTo (x, cy + hh); fill.lineTo (x, cy - hh); }
        }
        for (int i = WidthSpectrum::points - 1; i >= 0; --i)
        {
            const float u = (float) i / (float) (WidthSpectrum::points - 1);
            fill.lineTo (u * W, cy + half * spec.heightAt (u));
        }
        fill.closeSubPath();
        juce::ColourGradient ng (C::ice.withAlpha (0.42f), W * 0.5f, cy, C::violet.withAlpha (0.05f), W * 0.5f, cy - half, true);
        ng.addColour (0.5, C::cyan.withAlpha (0.22f));
        g.setGradientFill (ng); g.fillPath (fill);
        g.setColour (C::ice.withAlpha (0.55f)); g.strokePath (top, juce::PathStrokeType (1.1f)); g.strokePath (bot, juce::PathStrokeType (1.1f));
        // corriente de estrellas: cada estrella vive en un carril y se abre segun el ancho de su frecuencia
        for (const auto& st : stars)
        {
            const float x = st.u * W, hh = half * spec.heightAt (st.u), lv = spec.levelAt (st.u);
            const float y = cy + st.lane * hh;
            const int b = bandAtF (fOfX (x), s);
            const bool live = s.on[(size_t) b] && (! anySolo || s.solo[(size_t) b]);
            const float tw = 0.55f + 0.45f * std::sin (gClock * 3.0f + st.phase);
            const float a = (0.15f + 0.75f * lv) * tw * (live ? 1.0f : 0.3f);
            const auto col = bandCol (b).interpolatedWith (juce::Colours::white, 0.35f);
            if (st.size > 1.8f) glow (g, { x, y }, st.size * 3.5f, col, a * 0.6f);
            g.setColour (col.withAlpha (juce::jlimit (0.0f, 1.0f, a))); g.fillEllipse (x - st.size * 0.5f, y - st.size * 0.5f, st.size, st.size);
        }
        // cortes: estrellas con destello
        for (int k = 0; k < nb - 1; ++k)
        {
            const float x = xOfF (s.xover[(size_t) k]);
            const bool hot = k == hoverK || k == dragK;
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (hot ? 0.9f : 0.5f), x, cy, juce::Colours::white.withAlpha (0.05f), x, 18.0f, false));
            g.fillRect (x - (hot ? 1.0f : 0.6f), 18.0f, hot ? 2.0f : 1.2f, H - 32.0f);
            const float pulse = 1.0f + 0.15f * std::sin (gClock * 3.0f + (float) k);
            glow (g, { x, cy }, (hot ? 18.0f : 12.0f) * pulse, C::gold, 0.8f);
            flare (g, { x, cy }, hot ? 16.0f : 11.0f, juce::Colours::white, 0.8f);
            g.setColour (juce::Colours::white); g.fillEllipse (x - 3.5f, cy - 3.5f, 7, 7);
            g.setFont (sans (11.0f, true)); g.setColour (C::gold);
            g.drawText (hzText (s.xover[(size_t) k]), juce::Rectangle<float> (x - 34, cy + 9, 68, 13), juce::Justification::centred, false);
        }
    }
};

//==============================================================================
// Radar: vectorscopio de la salida en tres vistas (Puntos, Rayos, Lissajous) con un haz que barre la cupula,
// correlacion y balance
class Radar : public juce::Component, public juce::SettableTooltipClient
{
public:
    TopOrbitProcessor& proc;
    int mode = 0;
    std::vector<juce::Point<float>> pts;   // (lados, medio) de las ultimas muestras
    std::vector<bool> clip;
    std::array<float, 61> rays {};
    float corr = 1.0f, bal = 0.0f;
    explicit Radar (TopOrbitProcessor& p) : proc (p)
    {
        setTooltip (U ("Radar est\xc3\xa9reo: lo que est\xc3\xa1 dentro de las l\xc3\xadneas de 45\xc2\xb0 est\xc3\xa1 en fase. "
                       "Barra de la derecha: correlaci\xc3\xb3n (+1 = mono, 0 = muy ancho, negativo = problemas de fase al sumar en mono). "
                       "Barra de abajo: balance izquierda-derecha."));
    }
    juce::Rectangle<float> scopeArea() const { return getLocalBounds().toFloat().withTrimmedRight (40).withTrimmedBottom (30).reduced (8); }

    void update()
    {
        const int end = proc.scopePos.load (std::memory_order_acquire), n = 2048;
        pts.resize ((size_t) n); clip.resize ((size_t) n);
        std::array<double, 61> acc {}; std::array<int, 61> cnt {};
        constexpr float r2 = 0.70710678f;
        for (int i = 0; i < n; ++i)
        {
            const int k = (end - n + i + orb::scopeSize) % orb::scopeSize;
            const float l = proc.scopeL[(size_t) k].load (std::memory_order_relaxed), r = proc.scopeR[(size_t) k].load (std::memory_order_relaxed);
            pts[(size_t) i] = { (r - l) * r2, (l + r) * r2 };
            clip[(size_t) i] = std::abs (l) > 1.0f || std::abs (r) > 1.0f;
            float sx = pts[(size_t) i].x, m = pts[(size_t) i].y;
            if (m < 0) { m = -m; sx = -sx; }
            const float e = sx * sx + m * m;
            if (e < 1.0e-10f) continue;
            const int b = juce::jlimit (0, 60, juce::roundToInt ((std::atan2 (sx, m) / kPi + 0.5f) * 60.0f));
            acc[(size_t) b] += e; cnt[(size_t) b]++;
        }
        for (int b = 0; b <= 60; ++b)
        {
            const float v = cnt[(size_t) b] > 0 ? 2.2f * std::sqrt ((float) (acc[(size_t) b] / (double) cnt[(size_t) b])) : 0.0f;
            rays[(size_t) b] += (v - rays[(size_t) b]) * (v > rays[(size_t) b] ? 0.6f : 0.12f);
        }
        corr += (proc.correlation.load() - corr) * 0.3f;
        bal += (proc.balance.load() - bal) * 0.3f;
    }
    static float compress (float r) { return std::sqrt (juce::jlimit (0.0f, 2.0f, r) / 1.41421356f); }

    void paint (juce::Graphics& g) override
    {
        const auto a = scopeArea();
        const float R = std::min (a.getWidth() * 0.5f, a.getHeight() - 4.0f);
        if (mode < 2) paintPolar (g, { a.getCentreX(), a.getBottom() - 2.0f }, R);
        else paintLissajous (g, a.getCentre(), std::min (a.getWidth(), a.getHeight()) * 0.5f - 4.0f);
        paintCorrelation (g);
        paintBalance (g);
    }

    void paintPolar (juce::Graphics& g, juce::Point<float> c, float R)
    {
        // haz del radar que barre la cupula de lado a lado, con su estela
        const float beam = std::sin (gClock * 0.8f) * kPi * 0.5f, dir = std::cos (gClock * 0.8f) >= 0.0f ? 1.0f : -1.0f;
        for (int k = 0; k < 10; ++k)
        {
            const float a0 = beam - dir * 0.045f * (float) (k + 1), a1 = beam - dir * 0.045f * (float) k;
            juce::Path w; w.addPieSegment (c.x - R, c.y - R, 2 * R, 2 * R, std::min (a0, a1), std::max (a0, a1), 0.0f);
            g.setColour (C::cyan.withAlpha (0.10f * (1.0f - (float) k / 10.0f)));
            g.fillPath (w);
        }
        g.setGradientFill (juce::ColourGradient (C::cyan.withAlpha (0.05f), c.x, c.y, C::ice.withAlpha (0.7f), c.x + std::sin (beam) * R, c.y - std::cos (beam) * R, false));
        g.drawLine (c.x, c.y, c.x + std::sin (beam) * R, c.y - std::cos (beam) * R, 1.4f);
        // cupula del radar
        for (int i = 1; i <= 4; ++i)
        {
            const float rr = R * (float) i / 4.0f;
            juce::Path arc; arc.addCentredArc (c.x, c.y, rr, rr, 0, -kPi * 0.5f, kPi * 0.5f, true);
            g.setColour (juce::Colours::white.withAlpha (i == 4 ? 0.22f : 0.07f)); g.strokePath (arc, juce::PathStrokeType (1.0f));
        }
        for (float deg : { -90.0f, -45.0f, 0.0f, 45.0f, 90.0f })
        {
            const float an = deg * kPi / 180.0f;
            const bool safe = std::abs (deg) == 45.0f;
            g.setColour (safe ? C::gold.withAlpha (0.45f) : juce::Colours::white.withAlpha (0.08f));
            g.drawLine (c.x, c.y, c.x + std::sin (an) * R, c.y - std::cos (an) * R, safe ? 1.2f : 1.0f);
        }
        g.setFont (sans (11.0f, true)); g.setColour (C::dim);
        g.drawText ("L", juce::Rectangle<float> (c.x - R * 0.75f - 14, c.y - R * 0.75f - 14, 16, 14), juce::Justification::centred, false);
        g.drawText ("R", juce::Rectangle<float> (c.x + R * 0.75f - 2, c.y - R * 0.75f - 14, 16, 14), juce::Justification::centred, false);
        g.drawText ("M", juce::Rectangle<float> (c.x - 8, c.y - R - 16, 16, 14), juce::Justification::centred, false);
        if (mode == 0)
        {
            for (size_t i = 0; i < pts.size(); ++i)
            {
                float sx = pts[i].x, m = pts[i].y;
                if (m < 0) { m = -m; sx = -sx; }
                const float rr = std::sqrt (sx * sx + m * m);
                if (rr < 1.0e-5f) continue;
                const float rd = R * compress (rr), an = std::atan2 (sx, m);
                const float x = c.x + std::sin (an) * rd, y = c.y - std::cos (an) * rd;
                const bool out = std::abs (an) > kPi * 0.25f;
                // los puntos que toca el haz brillan mas
                const float lit = std::max (0.0f, 1.0f - std::abs (an - beam) * 4.0f);
                g.setColour ((clip[i] ? C::rose : out ? C::gold : C::cyan).interpolatedWith (juce::Colours::white, 0.5f * lit)
                                 .withAlpha (juce::jlimit (0.0f, 1.0f, 0.3f + 0.5f * (float) i / (float) pts.size() + 0.3f * lit)));
                g.fillRect (x - 0.8f, y - 0.8f, 1.6f, 1.6f);
            }
        }
        else
        {
            for (int b = 0; b <= 60; ++b)
            {
                const float an = ((float) b / 60.0f - 0.5f) * kPi;
                const float rd = R * compress (rays[(size_t) b]);
                if (rd < 1.0f) continue;
                const bool out = std::abs (an) > kPi * 0.25f + 0.01f;
                const auto col = out ? C::gold : C::cyan;
                const juce::Point<float> tip (c.x + std::sin (an) * rd, c.y - std::cos (an) * rd);
                g.setGradientFill (juce::ColourGradient (col.withAlpha (0.15f), c.x, c.y, col.withAlpha (0.9f), tip.x, tip.y, false));
                g.drawLine ({ c, tip }, 2.4f);
                glow (g, tip, 5.0f, col, 0.7f);
            }
        }
        glow (g, c, 12.0f + 2.0f * std::sin (gClock * 2.5f), C::ice, 0.6f);
    }

    void paintLissajous (juce::Graphics& g, juce::Point<float> c, float R)
    {
        // anillo que gira despacio alrededor de la vista
        juce::Path ring; ring.addCentredArc (c.x, c.y, R * 1.02f, R * 1.02f, 0, gClock * 0.4f, gClock * 0.4f + kPi * 0.6f, true);
        g.setColour (C::cyan.withAlpha (0.25f)); g.strokePath (ring, juce::PathStrokeType (1.5f));
        juce::Path dia;
        dia.startNewSubPath (c.x, c.y - R); dia.lineTo (c.x + R, c.y); dia.lineTo (c.x, c.y + R); dia.lineTo (c.x - R, c.y); dia.closeSubPath();
        g.setColour (juce::Colours::white.withAlpha (0.18f)); g.strokePath (dia, juce::PathStrokeType (1.0f));
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawLine (c.x - R, c.y, c.x + R, c.y); g.drawLine (c.x, c.y - R, c.x, c.y + R);
        g.setColour (C::gold.withAlpha (0.45f));
        g.drawLine (c.x - R * 0.5f, c.y - R * 0.5f, c.x + R * 0.5f, c.y + R * 0.5f);
        g.drawLine (c.x + R * 0.5f, c.y - R * 0.5f, c.x - R * 0.5f, c.y + R * 0.5f);
        g.setFont (sans (11.0f, true)); g.setColour (C::dim);
        g.drawText ("L", juce::Rectangle<float> (c.x - R * 0.5f - 18, c.y - R * 0.5f - 16, 16, 14), juce::Justification::centred, false);
        g.drawText ("R", juce::Rectangle<float> (c.x + R * 0.5f + 2, c.y - R * 0.5f - 16, 16, 14), juce::Justification::centred, false);
        juce::Path trace;
        for (size_t i = 0; i < pts.size(); ++i)
        {
            const float rr = std::sqrt (pts[i].x * pts[i].x + pts[i].y * pts[i].y);
            const float k = rr > 1.0e-6f ? compress (rr) / rr : 0.0f;
            const juce::Point<float> q (c.x + pts[i].x * k * R, c.y - pts[i].y * k * R);
            if (i == 0) trace.startNewSubPath (q); else trace.lineTo (q);
            if (clip[i]) { g.setColour (C::rose); g.fillEllipse (q.x - 1.5f, q.y - 1.5f, 3, 3); }
        }
        g.setColour (C::cyan.withAlpha (0.55f)); g.strokePath (trace, juce::PathStrokeType (0.9f));
    }

    void paintCorrelation (juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat().removeFromRight (34).withTrimmedBottom (34).reduced (8, 10);
        g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (b, 4.0f);
        const float mid = b.getCentreY(), y = mid - corr * b.getHeight() * 0.5f;
        const auto col = corr < 0.0f ? C::rose : corr < 0.3f ? C::gold : C::mint;
        g.setColour (col.withAlpha (0.85f)); g.fillRect (b.getX() + 2, std::min (mid, y), b.getWidth() - 4, std::abs (y - mid));
        g.setColour (juce::Colours::white.withAlpha (0.4f)); g.drawHorizontalLine ((int) mid, b.getX(), b.getRight());
        glow (g, { b.getCentreX(), y }, 9.0f, col, 0.9f);
        g.setFont (sans (10.0f)); g.setColour (C::dim);
        g.drawText ("+1", juce::Rectangle<float> (b.getX() - 4, b.getY() - 12, b.getWidth() + 8, 11), juce::Justification::centred, false);
        g.drawText ("-1", juce::Rectangle<float> (b.getX() - 4, b.getBottom() + 1, b.getWidth() + 8, 11), juce::Justification::centred, false);
    }

    void paintBalance (juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat().removeFromBottom (30).withTrimmedRight (40).reduced (24, 11);
        g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (b, 4.0f);
        g.setColour (juce::Colours::white.withAlpha (0.35f)); g.drawVerticalLine ((int) b.getCentreX(), b.getY(), b.getBottom());
        const float x = b.getCentreX() + juce::jlimit (-1.0f, 1.0f, bal) * b.getWidth() * 0.5f;
        g.setColour (C::cyan.withAlpha (0.6f)); g.fillRect (std::min (x, b.getCentreX()), b.getY() + 2, std::abs (x - b.getCentreX()), b.getHeight() - 4);
        glow (g, { x, b.getCentreY() }, 8.0f, C::cyan, 0.9f);
        g.setFont (sans (10.5f, true)); g.setColour (C::dim);
        g.drawText ("L", juce::Rectangle<float> (b.getX() - 16, b.getY() - 2, 12, b.getHeight() + 4), juce::Justification::centred, false);
        g.drawText ("R", juce::Rectangle<float> (b.getRight() + 4, b.getY() - 2, 12, b.getHeight() + 4), juce::Justification::centred, false);
    }
};

//==============================================================================
class MainView : public juce::Component
{
public:
    static constexpr int W = TopOrbitEditor::baseW, H = TopOrbitEditor::baseH;
    TopOrbitProcessor& proc;
    juce::Image space; float spaceK = 0.0f;
    WidthSpectrum spec;
    BandMap map;
    Radar radar;
    std::array<std::unique_ptr<Knob>, orb::maxBands> width, pan, rot;
    std::array<std::unique_ptr<Pill>, orb::maxBands> onB, soloB, countB;
    std::array<std::unique_ptr<APVTS::ButtonAttachment>, orb::maxBands> onAtt, soloAtt;
    std::array<float, orb::maxBands> corrShown {}, cutShown {};
    Pill link { "Unir bandas" }, stz { "Expansor de mono" }, comet { "Cometa", false }, nebula { "Nebulosa", false },
         grav { "Gravedad" }, power { "Encendido" };
    std::array<std::unique_ptr<Pill>, 3> scopeB, shieldB;
    std::unique_ptr<APVTS::ButtonAttachment> linkAtt, stzAtt, gravAtt, powAtt;
    Knob stzAmt, gravHz, out, recover;
    juce::ComboBox presets;
    bool linking = false;
    struct Twinkle { juce::Point<float> p; float size, speed, phase; juce::Colour col; };
    std::vector<Twinkle> twinkles;
    float meteorT = 3.0f; juce::Point<float> meteorA, meteorB;

    const juce::Rectangle<float> mapR { 20, 66, 760, 250 }, bandsR { 20, 326, 760, 344 }, radarR { 790, 66, 350, 330 },
                                 stzR { 790, 406, 350, 128 }, safeR { 790, 544, 350, 126 }, footR { 20, 680, 1120, 84 };

    explicit MainView (TopOrbitProcessor& p)
        : proc (p), map (p, spec), radar (p),
          stzAmt (p.apvts, "stzamt", "Cantidad", C::violet, false, false, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; }),
          gravHz (p.apvts, "gravhz", U ("Mono por debajo de"), C::gold, false, true, [] (float v) { return hzText (v); }),
          out (p.apvts, "out", "Salida", C::ice, true, true, [] (float v) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; }),
          recover (p.apvts, "rec", U ("Recuperar lados"), C::mint, false, false, [] (float v) { const int i = juce::roundToInt (v); return i == 0 ? U ("Apagado") : juce::String (i) + " %"; })
    {
        addAndMakeVisible (map); addAndMakeVisible (radar);
        for (int b = 0; b < orb::maxBands; ++b)
        {
            const auto col = bandCol (b);
            width[(size_t) b] = std::make_unique<Knob> (p.apvts, TopOrbitProcessor::bandId ("w", b), "Ancho", col, true, false, [] (float v) { return widthText (v); });
            width[(size_t) b]->slider.setTooltip (U ("Ancho de esta banda: -100 = mono, 0 = como entra, +100 = el doble de lados. Doble clic = 0."));
            width[(size_t) b]->onUserChange = [this, b] (double d) { linkMove (b, d); };
            addAndMakeVisible (*width[(size_t) b]);
            pan[(size_t) b] = std::make_unique<Knob> (p.apvts, TopOrbitProcessor::bandId ("pan", b), "Paneo", col, true, false, [] (float v) { return panText (v); });
            pan[(size_t) b]->compact = true;
            pan[(size_t) b]->slider.setTooltip (U ("Paneo de la banda (balance): el lado contrario baja. Doble clic = centro."));
            addAndMakeVisible (*pan[(size_t) b]);
            rot[(size_t) b] = std::make_unique<Knob> (p.apvts, TopOrbitProcessor::bandId ("rot", b), "Giro", col, true, false, [] (float v) { return rotText (v); });
            rot[(size_t) b]->compact = true;
            rot[(size_t) b]->slider.setTooltip (U ("Giro de la banda: rota toda su imagen (en el radar se ve girar) sin perder volumen. Doble clic = 0\xc2\xb0."));
            addAndMakeVisible (*rot[(size_t) b]);
            onB[(size_t) b] = std::make_unique<Pill> ("Activa"); onB[(size_t) b]->acc = col;
            onB[(size_t) b]->setTooltip (U ("Apagada, la banda pasa sin cambios."));
            soloB[(size_t) b] = std::make_unique<Pill> ("Solo"); soloB[(size_t) b]->acc = col;
            soloB[(size_t) b]->setTooltip (U ("Escucha solo esta banda (puedes poner varias en solo)."));
            onAtt[(size_t) b] = std::make_unique<APVTS::ButtonAttachment> (p.apvts, TopOrbitProcessor::bandId ("on", b), *onB[(size_t) b]);
            soloAtt[(size_t) b] = std::make_unique<APVTS::ButtonAttachment> (p.apvts, TopOrbitProcessor::bandId ("solo", b), *soloB[(size_t) b]);
            addAndMakeVisible (*onB[(size_t) b]); addAndMakeVisible (*soloB[(size_t) b]);
            countB[(size_t) b] = std::make_unique<Pill> (juce::String (b + 1), false);
            countB[(size_t) b]->lamp = false; countB[(size_t) b]->fontH = 13.0f;
            countB[(size_t) b]->setTooltip (U ("N\xc3\xbamero de bandas"));
            countB[(size_t) b]->onClick = [this, b] { setChoice ("bands", b); };
            addAndMakeVisible (*countB[(size_t) b]);
            corrShown[(size_t) b] = 1.0f;
        }
        static const char* scopeNames[] { "Puntos", "Rayos", "Lissajous" };
        static const char* scopeTips[] { "Cada muestra es un punto en la c\xc3\xbapula del radar.",
                                         "Rayos: hacia d\xc3\xb3nde va la energ\xc3\xad" "a est\xc3\xa9reo y con cu\xc3\xa1nta fuerza.",
                                         "Lissajous: vertical = casi mono, horizontal = mucha diferencia entre L y R." };
        static const char* shieldNames[] { "Apagado", "Proteger", "Corregir" };
        static const char* shieldTips[] { "Escudo apagado: el ancho hace exactamente lo que pides.",
                                          "Proteger: si al abrir una banda la fase se va a negativo, el escudo frena el ancho lo justo. Nunca cierra m\xc3\xa1s de como entra.",
                                          "Corregir: adem\xc3\xa1s cierra solo lo que ya llega fuera de fase, para que siempre suene bien en mono." };
        for (int i = 0; i < 3; ++i)
        {
            scopeB[(size_t) i] = std::make_unique<Pill> (scopeNames[i], false);
            scopeB[(size_t) i]->lamp = false; scopeB[(size_t) i]->fontH = 12.0f;
            scopeB[(size_t) i]->setTooltip (U (scopeTips[i]));
            scopeB[(size_t) i]->onClick = [this, i] { setScopeMode (i); };
            addAndMakeVisible (*scopeB[(size_t) i]);
            shieldB[(size_t) i] = std::make_unique<Pill> (shieldNames[i], false);
            shieldB[(size_t) i]->lamp = false; shieldB[(size_t) i]->fontH = 12.0f;
            shieldB[(size_t) i]->acc = i == 0 ? C::dim : i == 1 ? C::mint : C::gold;
            shieldB[(size_t) i]->setTooltip (U (shieldTips[i]));
            shieldB[(size_t) i]->onClick = [this, i] { setChoice ("shield", i); };
            addAndMakeVisible (*shieldB[(size_t) i]);
        }
        setScopeMode ((int) proc.apvts.state.getProperty ("scopeMode", 0));

        link.acc = C::gold; stz.acc = C::violet; comet.acc = C::cyan; nebula.acc = C::violet; grav.acc = C::gold; power.acc = C::cyan;
        comet.lamp = nebula.lamp = false;
        link.setTooltip (U ("Unir bandas: al mover el ancho de una banda, las dem\xc3\xa1s se mueven lo mismo."));
        stz.setTooltip (U ("Expansor de mono: crea est\xc3\xa9reo en sonidos mono o muy estrechos. No cambia nada al sumar en mono."));
        comet.setTooltip (U ("Cometa: una copia retrasada del centro va a los lados (efecto Haas). Abre mucho, con un leve color."));
        nebula.setTooltip (U ("Nebulosa: gira la fase del centro de forma distinta en cada frecuencia. M\xc3\xa1s natural y respeta los golpes."));
        grav.setTooltip (U ("Gravedad: todo lo que est\xc3\xa1 por debajo de la frecuencia elegida queda en mono (graves firmes en el centro)."));
        stzAmt.slider.setTooltip (U ("Cu\xc3\xa1nto est\xc3\xa9reo nuevo crea el expansor."));
        recover.slider.setTooltip (U ("Recuperar lados: lo que quitas de los lados al estrechar vuelve al centro con la fase girada, as\xc3\xad no pierdes volumen ni ambiente (y se oye en mono)."));
        out.slider.setTooltip (U ("Volumen de salida."));
        linkAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "link", link);
        stzAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "stz", stz);
        gravAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "gravity", grav);
        powAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "power", power);
        comet.onClick = [this] { setChoice ("stzmode", 0); };
        nebula.onClick = [this] { setChoice ("stzmode", 1); };
        for (juce::Component* c : { (juce::Component*) &link, (juce::Component*) &stz, (juce::Component*) &comet, (juce::Component*) &nebula,
                                    (juce::Component*) &grav, (juce::Component*) &power, (juce::Component*) &stzAmt, (juce::Component*) &gravHz,
                                    (juce::Component*) &out, (juce::Component*) &recover })
            addAndMakeVisible (c);
        for (int i = 0; i < p.getNumPrograms(); ++i) presets.addItem (p.getProgramName (i), i + 1);
        presets.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
        presets.onChange = [this] { if (presets.getSelectedId() > 0) proc.setCurrentProgram (presets.getSelectedId() - 1); };
        addAndMakeVisible (presets);

        juce::Random r (515);
        for (int i = 0; i < 140; ++i)
        {
            const float t = r.nextFloat();
            twinkles.push_back ({ { r.nextFloat() * (float) W, r.nextFloat() * (float) H }, 0.8f + 1.6f * std::pow (r.nextFloat(), 2.0f),
                                  0.6f + 2.2f * r.nextFloat(), r.nextFloat() * k2Pi, t < 0.3f ? C::ice : t < 0.4f ? juce::Colour (0xffffe6c4) : juce::Colours::white });
        }
        setSize (W, H);
        refreshStates();
    }

    void setChoice (const char* id, int v)
    {
        auto* q = proc.apvts.getParameter (id);
        q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 ((float) v)); q->endChangeGesture();
    }
    void setScopeMode (int m)
    {
        radar.mode = juce::jlimit (0, 2, m);
        proc.apvts.state.setProperty ("scopeMode", radar.mode, nullptr);
        for (int i = 0; i < 3; ++i) scopeB[(size_t) i]->setToggleState (i == radar.mode, juce::dontSendNotification);
        radar.repaint();
    }
    int bands() const { return 1 + (int) proc.apvts.getRawParameterValue ("bands")->load(); }

    // Unir bandas: lo que el usuario mueve en una banda se suma a las demas bandas activas
    void linkMove (int from, double d)
    {
        if (linking || std::abs (d) < 1.0e-6 || proc.apvts.getRawParameterValue ("link")->load() < 0.5f) return;
        linking = true;
        for (int b = 0; b < bands(); ++b)
        {
            if (b == from) continue;
            auto* q = proc.apvts.getParameter (TopOrbitProcessor::bandId ("w", b));
            const float v = q->convertFrom0to1 (q->getValue()) + (float) d;
            q->setValueNotifyingHost (q->convertTo0to1 (juce::jlimit (-100.0f, 100.0f, v)));
        }
        linking = false;
    }

    void refreshStates()
    {
        const int nb = bands();
        for (int b = 0; b < orb::maxBands; ++b)
        {
            const bool used = b < nb;
            const bool on = proc.apvts.getRawParameterValue (TopOrbitProcessor::bandId ("on", b))->load() > 0.5f;
            for (juce::Component* c : { (juce::Component*) width[(size_t) b].get(), (juce::Component*) pan[(size_t) b].get(), (juce::Component*) rot[(size_t) b].get(),
                                        (juce::Component*) onB[(size_t) b].get(), (juce::Component*) soloB[(size_t) b].get() })
                c->setVisible (used);
            width[(size_t) b]->setEnabled (on); pan[(size_t) b]->setEnabled (on); rot[(size_t) b]->setEnabled (on);
            countB[(size_t) b]->setToggleState (b == nb - 1, juce::dontSendNotification);
        }
        const int mode = (int) proc.apvts.getRawParameterValue ("stzmode")->load();
        comet.setToggleState (mode == 0, juce::dontSendNotification); nebula.setToggleState (mode == 1, juce::dontSendNotification);
        const int sh = (int) proc.apvts.getRawParameterValue ("shield")->load();
        for (int i = 0; i < 3; ++i) shieldB[(size_t) i]->setToggleState (i == sh, juce::dontSendNotification);
        const bool st = proc.apvts.getRawParameterValue ("stz")->load() > 0.5f;
        stzAmt.setEnabled (st);
        gravHz.setEnabled (proc.apvts.getRawParameterValue ("gravity")->load() > 0.5f);
        link.setVisible (nb > 1);
    }

    float colW() const { return (bandsR.getWidth() - 24.0f) / 4.0f; }
    void resized() override
    {
        presets.setBounds (430, 16, 260, 32);
        power.setBounds (1022, 16, 118, 32);
        map.setBounds (mapR.toNearestInt().withTrimmedTop (34).reduced (12, 6));
        for (int b = 0; b < orb::maxBands; ++b) countB[(size_t) b]->setBounds ((int) mapR.getRight() - 162 + b * 38, (int) mapR.getY() + 8, 34, 24);
        link.setBounds ((int) bandsR.getRight() - 140, (int) bandsR.getY() + 8, 126, 24);
        const float cw = colW();
        for (int b = 0; b < orb::maxBands; ++b)
        {
            const int x = (int) (bandsR.getX() + 12.0f + cw * (float) b), y = (int) bandsR.getY(), c = x + (int) cw / 2;
            width[(size_t) b]->setBounds (c - 58, y + 70, 116, 106);
            pan[(size_t) b]->setBounds (c - 84, y + 176, 82, 88);
            rot[(size_t) b]->setBounds (c + 2, y + 176, 82, 88);
            onB[(size_t) b]->setBounds (x + 8, (int) bandsR.getBottom() - 34, (int) cw / 2 - 10, 24);
            soloB[(size_t) b]->setBounds (x + (int) cw / 2 + 2, (int) bandsR.getBottom() - 34, (int) cw / 2 - 10, 24);
        }
        radar.setBounds (radarR.toNearestInt().withTrimmedTop (40).reduced (8, 4));
        for (int i = 0; i < 3; ++i) scopeB[(size_t) i]->setBounds ((int) radarR.getX() + 110 + i * 78, (int) radarR.getY() + 10, 74, 24);
        stz.setBounds ((int) stzR.getX() + 12, (int) stzR.getY() + 12, 170, 26);
        comet.setBounds ((int) stzR.getX() + 14, (int) stzR.getY() + 52, 80, 26);
        nebula.setBounds ((int) stzR.getX() + 100, (int) stzR.getY() + 52, 88, 26);
        stzAmt.setBounds ((int) stzR.getRight() - 118, (int) stzR.getY() + 6, 106, 118);
        for (int i = 0; i < 3; ++i) shieldB[(size_t) i]->setBounds ((int) safeR.getX() + 14 + i * 74, (int) safeR.getY() + 40, 70, 26);
        recover.setBounds ((int) safeR.getRight() - 118, (int) safeR.getY() + 4, 106, 118);
        grav.setBounds ((int) footR.getX() + 14, (int) footR.getY() + 30, 112, 26);
        gravHz.setBounds ((int) footR.getX() + 136, (int) footR.getY() + 7, 230, 70);
        out.setBounds ((int) footR.getRight() - 230, (int) footR.getY() + 7, 210, 70);
    }

    void tick()
    {
        const float dt = 1.0f / 30.0f;
        gClock += dt;
        spec.update (proc);
        radar.update();
        map.tick (dt);
        for (int b = 0; b < orb::maxBands; ++b)
        {
            corrShown[(size_t) b] += (proc.bandCorr[(size_t) b].load() - corrShown[(size_t) b]) * 0.25f;
            cutShown[(size_t) b] += (proc.shieldCut[(size_t) b].load() - cutShown[(size_t) b]) * 0.3f;
        }
        // estrella fugaz de vez en cuando
        meteorT -= dt;
        if (meteorT < -1.0f)
        {
            juce::Random r ((juce::int64) (gClock * 1000.0f));
            meteorT = 4.0f + 6.0f * r.nextFloat();
            meteorA = { (float) W * (0.1f + 0.7f * r.nextFloat()), 4.0f + 40.0f * r.nextFloat() };
            meteorB = meteorA + juce::Point<float> (180.0f + 120.0f * r.nextFloat(), 60.0f + 50.0f * r.nextFloat());
        }
        refreshStates();
        if (presets.getSelectedId() != proc.getCurrentProgram() + 1) presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        // fondo a la resolucion real (se rehace si la ventana cambia mucho de tamano)
        const float k = juce::jlimit (0.5f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        if (space.isNull() || std::abs (k / spaceK - 1.0f) > 0.12f) { space = makeSpace (W, H, k); spaceK = k; }
        g.drawImageTransformed (space, juce::AffineTransform::scale (1.0f / spaceK));
        paintSky (g);
        paintHeader (g);
        glass (g, mapR, 1, C::cyan); glass (g, bandsR, 2, C::violet); glass (g, radarR, 3, C::cyan);
        glass (g, stzR, 4, C::violet); glass (g, safeR, 5, C::mint); glass (g, footR, 6, C::gold);
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText (U ("Mapa de \xc3\xb3rbitas"), mapR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (10).withHeight (20), juce::Justification::left);
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawText (U ("ancho medido por frecuencia \xe2\x80\xa2 arrastra las estrellas de los cortes"), mapR.toNearestInt().withTrimmedLeft (140).withTrimmedTop (12).withHeight (18), juce::Justification::left);
        g.setColour (C::dim); g.setFont (sans (11.5f, true));
        g.drawText ("Bandas", juce::Rectangle<float> (mapR.getRight() - 222, mapR.getY() + 8, 56, 24), juce::Justification::centredRight, false);
        paintBands (g);
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText ("Radar", radarR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (12).withHeight (20), juce::Justification::left);
        paintFoot (g);
        if (proc.apvts.getRawParameterValue ("stz")->load() > 0.5f) glow (g, { stzR.getX() + 30, stzR.getY() + 25 }, 30.0f, C::violet, 0.15f);
        g.setFont (sans (11.0f)); g.setColour (C::dim);
        g.drawFittedText (U ("Crea est\xc3\xa9reo en fuentes mono. Seguro al sumar en mono."), juce::Rectangle<int> ((int) stzR.getX() + 14, (int) stzR.getY() + 86, 180, 32), juce::Justification::topLeft, 2);
        paintSafe (g);
    }

    // estrellas que titilan, una estrella fugaz y dos lunas lejanas en orbita
    void paintSky (juce::Graphics& g)
    {
        for (const auto& t : twinkles)
        {
            const float a = 0.25f + 0.75f * (0.5f + 0.5f * std::sin (gClock * t.speed + t.phase));
            g.setColour (t.col.withAlpha (a)); g.fillEllipse (t.p.x - t.size * 0.5f, t.p.y - t.size * 0.5f, t.size, t.size);
            if (t.size > 2.0f) flare (g, t.p, t.size * 3.0f * a, t.col, 0.5f * a);
        }
        if (meteorT < 0.0f)
        {
            const float u = juce::jlimit (0.0f, 1.0f, -meteorT);
            const auto head = meteorA + (meteorB - meteorA) * u, tail = meteorA + (meteorB - meteorA) * std::max (0.0f, u - 0.35f);
            const float a = std::sin (u * kPi);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.0f), tail.x, tail.y, juce::Colours::white.withAlpha (0.9f * a), head.x, head.y, false));
            g.drawLine ({ tail, head }, 1.6f);
            glow (g, head, 6.0f, C::ice, 0.8f * a);
        }
        for (int i = 0; i < 2; ++i)
        {
            const float rx = 470.0f + 130.0f * (float) i, ry = rx * 0.30f, an = gClock * (i == 0 ? 0.05f : -0.035f) + (float) i * 2.4f;
            const juce::Point<float> p ((float) W * 0.5f + std::cos (an) * rx, (float) H * 0.52f + std::sin (an) * ry);
            glow (g, p, 10.0f, i == 0 ? C::cyan : C::violet, 0.35f);
            g.setColour (juce::Colours::white.withAlpha (0.7f)); g.fillEllipse (p.x - 1.6f, p.y - 1.6f, 3.2f, 3.2f);
        }
    }

    void paintHeader (juce::Graphics& g)
    {
        // logo: planeta con anillo y dos lunas en orbita
        const juce::Point<float> lc (44, 36);
        juce::Path back; back.addCentredArc (lc.x, lc.y, 24, 8.5f, -0.4f, kPi * 0.5f, kPi * 1.5f, true);
        g.setColour (C::cyan.withAlpha (0.5f)); g.strokePath (back, juce::PathStrokeType (1.4f));
        glow (g, lc, 28 + 3.0f * std::sin (gClock * 1.6f), C::cyan, 0.35f);
        g.setGradientFill (juce::ColourGradient (C::ice, lc.x - 4, lc.y - 5, C::violet.darker (0.6f), lc.x + 10, lc.y + 10, true));
        g.fillEllipse (lc.x - 11, lc.y - 11, 22, 22);
        juce::Path front; front.addCentredArc (lc.x, lc.y, 24, 8.5f, -0.4f, -kPi * 0.5f, kPi * 0.5f, true);
        g.setColour (C::cyan); g.strokePath (front, juce::PathStrokeType (1.6f));
        for (int i = 0; i < 2; ++i)
        {
            const float a = gClock * (i == 0 ? 0.9f : -0.6f) + (float) i * 2.0f;
            const float ex = std::cos (a) * 24.0f, ey = std::sin (a) * 8.5f, c0 = std::cos (-0.4f), s0 = std::sin (-0.4f);
            const juce::Point<float> m (lc.x + ex * c0 - ey * s0, lc.y + ex * s0 + ey * c0);
            glow (g, m, 6.0f, i == 0 ? C::gold : C::rose, 0.9f);
            g.setColour (juce::Colours::white); g.fillEllipse (m.x - 1.8f, m.y - 1.8f, 3.6f, 3.6f);
        }
        // titulo con brillo que recorre las letras
        auto f = sans (26.0f, true); f.setExtraKerningFactor (0.06f);
        g.setFont (f);
        const float sweep = std::fmod (gClock * 60.0f, 520.0f) - 120.0f;
        juce::ColourGradient tg (C::text, 80.0f + sweep - 60.0f, 0.0f, C::text, 80.0f + sweep + 60.0f, 0.0f, false);
        tg.addColour (0.5, C::cyan.interpolatedWith (juce::Colours::white, 0.5f));
        g.setGradientFill (tg); g.drawText ("Top Orbit", 80, 14, 260, 30, juce::Justification::left);
        g.setFont (sans (12.0f)); g.setColour (C::dim); g.drawText (U ("Imagen est\xc3\xa9reo multibanda \xe2\x80\xa2 AnalogHM \xe2\x80\xa2 Dj Pava Hm Music"), 81, 42, 360, 16, juce::Justification::left);
        g.setFont (sans (11.0f, true)); g.setColour (C::dim);
        g.drawText ("Preset", 372, 16, 52, 32, juce::Justification::centredRight);
    }

    void paintBands (juce::Graphics& g)
    {
        const auto s = proc.settings();
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText ("Bandas", bandsR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (10).withHeight (20), juce::Justification::left);
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawText (U ("ancho, paneo y giro de cada \xc3\xb3rbita"), bandsR.toNearestInt().withTrimmedLeft (80).withTrimmedTop (12).withHeight (18), juce::Justification::left);
        const float cw = colW();
        for (int b = 0; b < orb::maxBands; ++b)
        {
            const float x = bandsR.getX() + 12.0f + cw * (float) b;
            const auto col = bandCol (b);
            const juce::Rectangle<float> cell (x + 4, bandsR.getY() + 38, cw - 8, bandsR.getHeight() - 46);
            if (b >= s.bands)
            {
                g.setColour (juce::Colours::white.withAlpha (0.04f)); g.drawRoundedRectangle (cell, 12.0f, 1.0f);
                g.setFont (sans (11.5f)); g.setColour (C::faint);
                g.drawFittedText (U ("Elige m\xc3\xa1s bandas en el mapa"), cell.toNearestInt().reduced (10), juce::Justification::centred, 2);
                continue;
            }
            g.setGradientFill (juce::ColourGradient (col.withAlpha (0.07f), cell.getX(), cell.getY(), col.withAlpha (0.0f), cell.getX(), cell.getBottom(), false));
            g.fillRoundedRectangle (cell, 12.0f);
            g.setColour (col.withAlpha (0.18f)); g.drawRoundedRectangle (cell, 12.0f, 1.0f);
            const float lo = b == 0 ? 20.0f : s.xover[(size_t) b - 1], hi = b == s.bands - 1 ? 20000.0f : s.xover[(size_t) b];
            glow (g, { x + 16, bandsR.getY() + 50 }, 8.0f, col, 0.6f);
            g.setColour (col); g.fillEllipse (x + 12, bandsR.getY() + 46, 8, 8);
            g.setFont (sans (12.5f, true)); g.setColour (C::text);
            g.drawText ("Banda " + juce::String (b + 1), juce::Rectangle<float> (x + 26, bandsR.getY() + 42, cw - 30, 16), juce::Justification::left, false);
            g.setFont (sans (10.5f)); g.setColour (C::dim);
            g.drawText (hzText (lo) + U (" \xe2\x80\x93 ") + hzText (hi), juce::Rectangle<float> (x + 26, bandsR.getY() + 57, cw - 30, 13), juce::Justification::left, false);
            // medidor de fase de la banda: barra de -1 a +1 y el escudo cuando actua
            const float my = bandsR.getY() + 270.0f, bx = x + 18.0f, bw = cw - 36.0f;
            const float c = juce::jlimit (-1.0f, 1.0f, corrShown[(size_t) b]);
            const auto cc = c < 0.0f ? C::rose : c < 0.3f ? C::gold : C::mint;
            g.setFont (sans (10.5f)); g.setColour (C::dim);
            g.drawText ("Fase", juce::Rectangle<float> (bx, my - 2, 40, 13), juce::Justification::left, false);
            g.setColour (cc); g.setFont (sans (10.5f, true));
            g.drawText ((c >= 0 ? "+" : "") + juce::String (c, 2), juce::Rectangle<float> (bx + 30, my - 2, 40, 13), juce::Justification::left, false);
            const float cut = cutShown[(size_t) b];
            const bool shieldOn = (int) proc.apvts.getRawParameterValue ("shield")->load() > 0;
            {
                const juce::Point<float> sc (bx + bw - 6.0f, my + 4.0f);
                juce::Path shp;
                shp.startNewSubPath (sc.x, sc.y - 6.5f); shp.lineTo (sc.x + 5.5f, sc.y - 4.0f); shp.lineTo (sc.x + 4.5f, sc.y + 2.5f);
                shp.quadraticTo (sc.x + 2.0f, sc.y + 5.5f, sc.x, sc.y + 7.0f); shp.quadraticTo (sc.x - 2.0f, sc.y + 5.5f, sc.x - 4.5f, sc.y + 2.5f);
                shp.lineTo (sc.x - 5.5f, sc.y - 4.0f); shp.closeSubPath();
                const bool acting = cut > 0.02f;
                if (acting) glow (g, sc, 12.0f, C::gold, 0.6f);
                g.setColour (acting ? C::gold : shieldOn ? C::mint.withAlpha (0.55f) : C::faint.withAlpha (0.5f)); g.fillPath (shp);
                if (acting)
                {
                    g.setFont (sans (10.0f, true)); g.setColour (C::gold);
                    g.drawText (U ("\xe2\x88\x92") + juce::String (juce::roundToInt (cut * 100.0f)) + " %", juce::Rectangle<float> (sc.x - 54, my - 2, 44, 13), juce::Justification::right, false);
                }
            }
            const juce::Rectangle<float> bar (bx, my + 14.0f, bw, 4.0f);
            g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (bar, 2.0f);
            const float zx = bar.getCentreX(), vx = zx + c * bw * 0.5f;
            g.setColour (cc.withAlpha (0.9f)); g.fillRoundedRectangle (std::min (zx, vx), bar.getY(), std::abs (vx - zx), bar.getHeight(), 2.0f);
            g.setColour (juce::Colours::white.withAlpha (0.4f)); g.fillRect (zx - 0.5f, bar.getY() - 2.0f, 1.0f, bar.getHeight() + 4.0f);
            glow (g, { vx, bar.getCentreY() }, 6.0f, cc, 0.8f);
        }
    }

    void paintSafe (juce::Graphics& g)
    {
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText ("Escudo de fase", juce::Rectangle<float> (safeR.getX() + 16, safeR.getY() + 10, 200, 20), juce::Justification::left, false);
        float worst = 0.0f;
        for (int b = 0; b < bands(); ++b) worst = std::max (worst, cutShown[(size_t) b]);
        g.setFont (sans (11.0f)); g.setColour (worst > 0.02f ? C::gold : C::dim);
        const int sh = (int) proc.apvts.getRawParameterValue ("shield")->load();
        const juce::String msg = sh == 0 ? U ("Apagado: el ancho hace justo lo que pides.")
                               : worst > 0.02f ? U ("Cuidando la fase: frena el ancho ") + juce::String (juce::roundToInt (worst * 100.0f)) + " %."
                               : U ("Vigilando: la fase est\xc3\xa1 bien en todas las bandas.");
        g.drawFittedText (msg, juce::Rectangle<int> ((int) safeR.getX() + 14, (int) safeR.getY() + 76, 220, 40), juce::Justification::topLeft, 2);
    }

    void paintFoot (juce::Graphics& g)
    {
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawText ("graves firmes en el centro", juce::Rectangle<float> (footR.getX() + 14, footR.getY() + 60, 200, 14), juce::Justification::left, false);
        const float c = radar.corr, b = radar.bal, o = proc.outDb.load();
        const float cx = footR.getCentreX() + 20.0f;
        auto cell = [&] (float x, const juce::String& t, const juce::String& v, juce::Colour col)
        {
            g.setFont (sans (11.0f)); g.setColour (C::dim);
            g.drawText (t, juce::Rectangle<float> (x - 70, footR.getY() + 18, 140, 14), juce::Justification::centred, false);
            g.setFont (sans (19.0f, true)); g.setColour (col);
            g.drawText (v, juce::Rectangle<float> (x - 70, footR.getY() + 34, 140, 26), juce::Justification::centred, false);
        };
        cell (cx - 140, U ("Correlaci\xc3\xb3n"), (c >= 0 ? "+" : "") + juce::String (c, 2), c < 0.0f ? C::rose : c < 0.3f ? C::gold : C::mint);
        const int bp = juce::roundToInt (b * 100.0f);
        cell (cx, "Balance", bp == 0 ? juce::String ("Centro") : (bp < 0 ? "L " + juce::String (-bp) : "R " + juce::String (bp)), C::cyan);
        cell (cx + 140, "Nivel", o > -80.0f ? juce::String (o, 1) + " dB" : juce::String ("--"), C::ice);
    }
};
} // namespace orbui

//==============================================================================
TopOrbitEditor::TopOrbitEditor (TopOrbitProcessor& p) : juce::AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    view = std::make_unique<orbui::MainView> (p);
    addAndMakeVisible (*view);
    // cualquier tamano del 40 % al 250 % (sin deformarse); recuerda el ultimo tamano en el proyecto
    setResizable (true, true);
    setResizeLimits (baseW * 2 / 5, baseH * 2 / 5, baseW * 5 / 2, baseH * 5 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / (double) baseH);
    double scale = (double) p.apvts.state.getProperty ("uiScale", 0.0);
    if (scale < 0.4 || scale > 2.5)
    {
        scale = 1.0;   // la primera vez: que quepa en la pantalla
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (0.4, 1.0, std::min ((d->userArea.getHeight() - 80) / (double) baseH, (d->userArea.getWidth() - 40) / (double) baseW));
    }
    setSize (juce::roundToInt (baseW * scale), juce::roundToInt (baseH * scale));
    ready = true;
    startTimerHz (30);
}
TopOrbitEditor::~TopOrbitEditor() { stopTimer(); setLookAndFeel (nullptr); }
void TopOrbitEditor::tickNow() { view->tick(); }
void TopOrbitEditor::setScopeMode (int m) { view->setScopeMode (m); }
void TopOrbitEditor::paint (juce::Graphics& g) { g.fillAll (orbui::C::voidc); }
void TopOrbitEditor::resized()
{
    const float s = std::min ((float) getWidth() / (float) baseW, (float) getHeight() / (float) baseH);
    const float x = ((float) getWidth() - baseW * s) * 0.5f, y = ((float) getHeight() - baseH * s) * 0.5f;
    view->setBounds (0, 0, baseW, baseH);
    view->setTransform (juce::AffineTransform::scale (s).translated (x, y));
    if (ready) proc.apvts.state.setProperty ("uiScale", (double) s, nullptr);
}
