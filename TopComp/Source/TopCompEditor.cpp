#include "TopCompEditor.h"

namespace topcompui
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi, k2Pi = juce::MathConstants<float>::twoPi;

namespace C
{
    const juce::Colour voidc { 0xff02050c }, deep { 0xff081226 }, edge { 0xff22406c },
                       text { 0xffeaf4ff }, dim { 0xff8ea6c8 }, faint { 0xff4c6588 },
                       ice { 0xff9fe0ff }, cyan { 0xff3fb4ff }, teal { 0xff4ff0cf }, peri { 0xff8f9bff }, hot { 0xffffb24d };
}
static juce::Font sans (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
static float sq (float v) { return v * v; }
static juce::Point<float> polar (juce::Point<float> c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }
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

// planeta helado con bandas que giran con la perilla
static void drawPlanet (juce::Graphics& g, juce::Point<float> c, float R, float ang, juce::Colour acc, bool dimmed)
{
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (c.x - R + 2, c.y - R + 4, 2 * R, 2 * R);
    glow (g, c, R * 1.5f, acc, dimmed ? 0.06f : 0.20f);
    juce::Path disc; disc.addEllipse (c.x - R, c.y - R, 2 * R, 2 * R);
    g.saveState();
    g.reduceClipRegion (disc);
    const juce::Point<float> lp (c.x - R * 0.36f, c.y - R * 0.46f);
    juce::ColourGradient body (juce::Colour (0xff5f8fcf).interpolatedWith (acc, 0.35f), lp.x, lp.y,
                               juce::Colour (0xff040a18), lp.x + R * 1.7f, lp.y, true);
    body.addColour (0.42, juce::Colour (0xff163262));
    g.setGradientFill (body); g.fillPath (disc);
    const auto rot = juce::AffineTransform::rotation (ang, c.x, c.y);
    for (int k = -3; k <= 3; ++k)
    {
        const float th = R * (k % 2 == 0 ? 0.10f : 0.18f);
        juce::Path band; band.addEllipse (c.x - R * 1.2f, c.y + (float) k * R * 0.27f - th * 0.5f, R * 2.4f, th);
        band.applyTransform (rot);
        g.setColour (k % 2 == 0 ? juce::Colours::white.withAlpha (0.07f) : juce::Colours::black.withAlpha (0.12f));
        g.fillPath (band);
    }
    g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, lp.x, lp.y, juce::Colours::black.withAlpha (0.62f), lp.x + R * 2.1f, lp.y, true));
    g.fillPath (disc);
    g.restoreState();
    juce::Path rim; rim.addCentredArc (c.x, c.y, R - 0.6f, R - 0.6f, 0, -kPi * 0.62f, kPi * 0.06f, true);
    g.setColour (acc.interpolatedWith (juce::Colours::white, 0.4f).withAlpha (dimmed ? 0.25f : 0.7f)); g.strokePath (rim, juce::PathStrokeType (1.3f));
    g.setColour (acc.withAlpha (0.22f)); g.drawEllipse (c.x - R, c.y - R, 2 * R, 2 * R, 0.8f);
    g.setColour (juce::Colours::white.withAlpha (dimmed ? 0.35f : 0.92f));
    g.drawLine (juce::Line<float> (polar (c, R * 0.30f, ang), polar (c, R * 0.86f, ang)), R > 25.0f ? 2.4f : 1.8f);
    if (dimmed) { g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillPath (disc); }
}

//==============================================================================
// Fondo: nebulosa azul y turquesa, estrellas y el borde iluminado de un planeta helado abajo a la izquierda
static juce::Image makeSpace (int W, int H)
{
    const int w = W / 4, h = H / 4;
    juce::Image neb (juce::Image::RGB, w, h, true);
    {
        juce::Image::BitmapData bd (neb, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const float u = (float) x / (float) w, v = (float) y / (float) h;
                const float q = fbm (u * 2.6f, v * 2.0f, 41);
                const float n = fbm (u * 3.4f + 2.0f * q, v * 2.8f + 1.3f * q, 17);
                const float n2 = fbm (u * 4.2f + 5.0f, v * 3.0f + 2.0f * q, 63);
                const float blue = std::exp (-(sq (u - 0.58f) / 0.16f + sq (v - 0.28f) / 0.18f));
                const float teal = std::exp (-(sq (u - 0.86f) / 0.035f + sq (v - 0.52f) / 0.14f));
                const float viol = std::exp (-(sq (u - 0.12f) / 0.05f + sq (v - 0.18f) / 0.10f));
                const float a = juce::jlimit (0.0f, 1.0f, (n - 0.38f) * 2.5f);
                const float b = juce::jlimit (0.0f, 1.0f, (n2 - 0.40f) * 2.6f);
                const float r = 3 + a * (30 * blue + 80 * viol) + b * 20 * teal;
                const float gg = 6 + a * (70 * blue + 55 * viol) + b * 150 * teal;
                const float bb = 14 + a * (190 * blue + 170 * viol) + b * 150 * teal;
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r * 0.45f), (juce::uint8) juce::jmin (255.0f, gg * 0.45f),
                                                       (juce::uint8) juce::jmin (255.0f, bb * 0.45f)));
            }
    }
    juce::Image img (juce::Image::RGB, W, H, true);
    juce::Graphics g (img);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
    juce::Random rnd (2026121012);
    for (int i = 0; i < 1300; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
        const float m = std::pow (rnd.nextFloat(), 3.4f), s = 0.5f + m * 1.7f, tint = rnd.nextFloat();
        const auto col = tint < 0.25f ? juce::Colour (0xffc6e8ff) : tint < 0.33f ? juce::Colour (0xffffe6c8) : juce::Colours::white;
        g.setColour (col.withAlpha (0.18f + 0.8f * m)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    // planeta helado: solo asoma el borde, iluminado desde arriba a la derecha
    const juce::Point<float> pc (170.0f, (float) H + 345.0f);
    const float pr = 425.0f;
    juce::Path pl; pl.addEllipse (pc.x - pr, pc.y - pr, 2 * pr, 2 * pr);
    for (int i = 4; i >= 1; --i)
    {
        g.setColour (C::cyan.withAlpha (0.035f * (float) (5 - i)));
        g.strokePath (pl, juce::PathStrokeType (6.0f * (float) i));
    }
    g.saveState();
    g.reduceClipRegion (pl);
    juce::ColourGradient body (juce::Colour (0xff1c4a7e), pc.x + pr * 0.45f, pc.y - pr * 0.95f, juce::Colour (0xff03070f), pc.x + pr * 0.45f, pc.y - pr * 0.95f + pr * 1.1f, true);
    body.addColour (0.35, juce::Colour (0xff0b1f3c));
    g.setGradientFill (body); g.fillPath (pl);
    for (int k = 0; k < 6; ++k)
    {
        juce::Path arc; const float rr = pr - 18.0f - (float) k * 23.0f;
        arc.addCentredArc (pc.x, pc.y, rr * 1.04f, rr, 0, -kPi * 0.42f, kPi * 0.42f, true);
        g.setColour ((k % 2 ? juce::Colours::black : C::ice).withAlpha (k % 2 ? 0.10f : 0.035f));
        g.strokePath (arc, juce::PathStrokeType (k % 2 ? 9.0f : 5.0f));
    }
    g.restoreState();
    juce::Path limb; limb.addCentredArc (pc.x, pc.y, pr, pr, 0, -kPi * 0.36f, kPi * 0.36f, true);
    g.setGradientFill (juce::ColourGradient (C::cyan.withAlpha (0.15f), pc.x - pr * 0.6f, 0, C::ice.withAlpha (0.85f), pc.x + pr * 0.55f, 0, false));
    g.strokePath (limb, juce::PathStrokeType (1.6f));
    return img;
}

//==============================================================================
LnF::LnF()
{
    setColour (juce::ComboBox::backgroundColourId, C::deep);
    setColour (juce::ComboBox::textColourId, C::text);
    setColour (juce::ComboBox::outlineColourId, C::edge);
    setColour (juce::ComboBox::arrowColourId, C::ice);
    setColour (juce::PopupMenu::backgroundColourId, C::deep);
    setColour (juce::PopupMenu::textColourId, C::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C::cyan.withAlpha (0.28f));
    setColour (juce::PopupMenu::highlightedTextColourId, C::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf0081226));
    setColour (juce::TooltipWindow::textColourId, C::text);
    setColour (juce::TooltipWindow::outlineColourId, C::edge);
}

// Perilla "planeta en orbita": el planeta gira con el valor y una luna recorre la orbita encendida
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto& pr = s.getProperties();
    const float sR = (float) pr.getWithDefault ("sR", 30.0), rR = (float) pr.getWithDefault ("rR", 42.0);
    const int steps = (int) pr.getWithDefault ("steps", 0);
    const bool fromEnd = (bool) pr.getWithDefault ("fromEnd", false), off = (bool) pr.getWithDefault ("inactive", false);
    const float fade = off ? 0.35f : 1.0f;
    const auto acc = s.findColour (juce::Slider::rotarySliderFillColourId);
    const juce::Point<float> c ((float) x + (float) w * 0.5f, (float) y + (float) h * 0.5f);
    const float ang = a0 + pos * (a1 - a0);

    juce::Path track; track.addCentredArc (c.x, c.y, rR, rR, 0, std::min (a0, a1), std::max (a0, a1), true);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.strokePath (track, juce::PathStrokeType (steps > 0 ? 1.2f : 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (steps > 1)
    {
        for (int i = 0; i < steps; ++i)
        {
            const float t = (float) i / (float) (steps - 1), a = a0 + (a1 - a0) * t;
            const bool sel = std::abs (t - pos) < 0.02f;
            const auto p = polar (c, rR, a);
            if (sel) glow (g, p, 10.0f, acc, 0.85f * fade);
            g.setColour (sel ? juce::Colours::white.withAlpha (fade) : C::faint);
            const float d = sel ? 2.8f : 2.0f;
            g.fillEllipse (p.x - d, p.y - d, 2 * d, 2 * d);
        }
    }
    else
    {
        const float from = fromEnd ? a1 : a0;
        if (std::abs (ang - from) > 0.004f)
        {
            juce::Path arc; arc.addCentredArc (c.x, c.y, rR, rR, 0, std::min (from, ang), std::max (from, ang), true);
            g.setColour (acc.withAlpha (0.15f * fade));
            g.strokePath (arc, juce::PathStrokeType (12.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setGradientFill (juce::ColourGradient (acc.withAlpha (0.45f * fade), polar (c, rR, from),
                                                     acc.interpolatedWith (juce::Colours::white, 0.25f).withAlpha (fade), polar (c, rR, ang), false));
            g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
    drawPlanet (g, c, sR, ang, acc, off);
    if (steps <= 1)
    {
        const auto m = polar (c, rR, ang);
        glow (g, m, sR * 0.45f, acc, 0.85f * fade);
        const float mr = sR > 25.0f ? 3.6f : 2.6f;
        g.setColour (juce::Colours::white.withAlpha (fade)); g.fillEllipse (m.x - mr, m.y - mr, 2 * mr, 2 * mr);
    }
}

void LnF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (b.isMouseOver (true) ? C::ice : C::edge.brighter (0.3f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    juce::Path tri; const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (C::ice); g.fillPath (tri);
}
void LnF::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (14, 0, b.getWidth() - 36, b.getHeight()); l.setFont (getComboBoxFont (b)); }
juce::Font LnF::getComboBoxFont (juce::ComboBox&) { return sans (14.0f); }
juce::Font LnF::getPopupMenuFont() { return sans (14.0f); }
void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h) { g.fillAll (C::deep); g.setColour (C::edge); g.drawRect (0, 0, w, h); }

//==============================================================================
struct KnobView : juce::Component
{
    struct Mark { float v; juce::String t; };
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String title;
    std::vector<Mark> marks;
    float sR, rR, labR;
    juce::Colour acc;
    std::function<juce::String()> valueText;

    KnobView (APVTS& st, const juce::String& id, juce::String t, std::vector<Mark> m, juce::Colour a,
              float sr, float rr, float lr, float a0, float a1, int steps = 0)
        : title (std::move (t)), marks (std::move (m)), sR (sr), rR (rr), labR (lr), acc (a)
    {
        setInterceptsMouseClicks (false, true);
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (a0, a1, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, a);
        slider.getProperties().set ("sR", sr);
        slider.getProperties().set ("rR", rr);
        slider.getProperties().set ("steps", steps);
        slider.setMouseDragSensitivity (steps > 0 ? 120 : 250);
        slider.setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        att = std::make_unique<APVTS::SliderAttachment> (st, id, slider);
        if (auto* p = st.getParameter (id))
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        slider.onValueChange = [this] { repaint(); };
        addAndMakeVisible (slider);
    }
    juce::Point<float> centre() const { return { (float) getWidth() * 0.5f, labR + 14.0f }; }
    int prefHeight() const { return (int) (labR + 14.0f + rR + 14.0f + 36.0f); }
    void placeAt (int cx, int cy, int w) { setBounds (cx - w / 2, cy - (int) (labR + 14.0f), w, prefHeight()); }
    void resized() override
    {
        const float e = rR + 14.0f;
        slider.setBounds (juce::Rectangle<float> (2 * e, 2 * e).withCentre (centre()).toNearestInt());
    }
    bool inactive() const { return (bool) slider.getProperties().getWithDefault ("inactive", false); }
    void setInactive (bool b)
    {
        if (inactive() == b) return;
        slider.getProperties().set ("inactive", b);
        repaint(); slider.repaint();
    }
    void paint (juce::Graphics& g) override
    {
        const auto c = centre();
        const auto rp = slider.getRotaryParameters();
        const bool off = inactive();
        g.setFont (sans (12.5f));
        for (const auto& mk : marks)
        {
            const float prop = (float) slider.valueToProportionOfLength (mk.v);
            const float a = rp.startAngleRadians + prop * (rp.endAngleRadians - rp.startAngleRadians);
            const auto d = polar (c, rR + 8.0f, a);
            g.setColour (C::dim.withAlpha (off ? 0.35f : 0.8f)); g.fillEllipse (d.x - 1.6f, d.y - 1.6f, 3.2f, 3.2f);
            if (mk.t.isNotEmpty())
            {
                const auto lp = polar (c, labR + std::abs (std::sin (a)) * 8.0f, a);
                g.setColour (off ? C::faint : C::dim);
                g.drawText (mk.t, juce::Rectangle<float> (72, 16).withCentre (lp), juce::Justification::centred, false);
            }
        }
        const float ty = c.y + rR + 14.0f;
        g.setFont (sans (15.0f, true)); g.setColour (off ? C::faint : C::text);
        g.drawText (title, juce::Rectangle<float> (0, ty, (float) getWidth(), 18), juce::Justification::centred, false);
        if (valueText)
        {
            g.setFont (sans (13.0f)); g.setColour (off ? C::faint : acc.interpolatedWith (C::text, 0.35f));
            g.drawText (valueText(), juce::Rectangle<float> (0, ty + 18, (float) getWidth(), 16), juce::Justification::centred, false);
        }
    }
};

struct Chip : juce::Button
{
    juce::Colour acc = C::cyan;
    explicit Chip (const juce::String& t) : juce::Button (t) {}
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float rad = r.getHeight() * 0.5f;
        const bool lit = getToggleState();
        if (lit) glow (g, r.getCentre(), r.getWidth() * 0.55f, acc, 0.16f);
        g.setColour (juce::Colours::black.withAlpha (down ? 0.6f : 0.42f)); g.fillRoundedRectangle (r, rad);
        g.setColour (lit ? acc : C::edge.brighter (over ? 0.5f : 0.15f)); g.drawRoundedRectangle (r, rad, lit ? 1.4f : 1.0f);
        g.setColour (lit || over ? C::text : C::dim);
        g.setFont (sans (13.5f, lit));
        g.drawFittedText (getButtonText(), getLocalBounds(), juce::Justification::centred, 1);
    }
};

// grupo de botones que eligen una opcion de un parametro de lista
struct ChoiceChips : juce::Component
{
    juce::RangedAudioParameter* prm;
    juce::OwnedArray<Chip> chips;
    ChoiceChips (APVTS& st, const juce::String& id, const juce::StringArray& labels, juce::Colour acc)
        : prm (st.getParameter (id))
    {
        for (int i = 0; i < labels.size(); ++i)
        {
            auto* c = chips.add (new Chip (labels[i]));
            c->acc = acc;
            c->onClick = [this, i]
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
                prm->endChangeGesture();
                sync();
            };
            addAndMakeVisible (c);
        }
        sync();
    }
    int current() const { return juce::roundToInt (prm->convertFrom0to1 (prm->getValue())); }
    void sync()
    {
        const int cur = current();
        for (int i = 0; i < chips.size(); ++i) chips[i]->setToggleState (i == cur, juce::dontSendNotification);
    }
    void resized() override
    {
        const int n = chips.size(), gap = 6;
        const float w = ((float) getWidth() - (float) (gap * (n - 1))) / (float) n;
        for (int i = 0; i < n; ++i)
            chips[i]->setBounds (juce::roundToInt ((float) i * (w + (float) gap)), 0, juce::roundToInt (w), getHeight());
    }
};

// IN: una estrella de cuatro puntas que se enciende
struct StarSwitch : juce::Button
{
    StarSwitch() : juce::Button ("IN") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat();
        const auto c = r.getCentre(); const float R = juce::jmin (26.0f, std::min (r.getWidth(), r.getHeight()) * 0.25f);
        const bool on = getToggleState();
        if (on) glow (g, c, R * 1.85f, C::ice, 0.32f);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (c.x - R, c.y - R, 2 * R, 2 * R);
        g.setColour (on ? C::ice : C::edge.brighter (over ? 0.6f : 0.25f)); g.drawEllipse (c.x - R, c.y - R, 2 * R, 2 * R, on ? 1.6f : 1.1f);
        juce::Path st;
        for (int i = 0; i < 8; ++i)
        {
            const auto p = polar (c, (i % 2 == 0 ? 0.66f : 0.17f) * R, (float) i * kPi * 0.25f);
            if (i == 0) st.startNewSubPath (p); else st.lineTo (p);
        }
        st.closeSubPath();
        if (on) g.setGradientFill (juce::ColourGradient (juce::Colours::white, c.x, c.y, C::cyan, c.x + R * 0.66f, c.y, true));
        else g.setColour (C::faint);
        g.fillPath (st);
    }
};

//==============================================================================
namespace
{
    float vuPos (float db)
    {
        const float v = std::pow (10.0f, db / 20.0f);
        return juce::jlimit (-0.04f, 1.05f, (v - 0.1f) / (1.41254f - 0.1f));
    }
    float vuAngle (float p) { return juce::degreesToRadians (-48.0f + 96.0f * p); }
}

// Ventana redonda con la escala: la aguja es el rayo de la lampara optica
class Porthole : public juce::Component
{
public:
    explicit Porthole (TopCompProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    void resized() override { buildFace(); }
    void tick()
    {
        const int s = (int) proc.apvts.getRawParameterValue ("meter")->load();
        const float gr = juce::jlimit (-40.0f, 0.0f, proc.grDb.load());
        float target, read;
        if (s == 1) { target = vuPos (juce::jmax (-25.0f, gr)); read = gr; }
        else
        {
            const float lv = juce::jmax (-90.0f, s == 0 ? proc.inLevelDb.load() : proc.outLevelDb.load());
            target = vuPos (lv + 15.0f); read = lv;
        }
        const float lampT = juce::jlimit (0.0f, 1.0f, -gr / 20.0f);
        const float n0 = needle, l0 = lamp, r0 = readout;
        needle += (target - needle) * 0.24f;
        lamp += (lampT - lamp) * 0.20f;
        readout += (read - readout) * 0.25f;
        if (s != src || std::abs (needle - n0) > 1.0e-4f || std::abs (lamp - l0) > 1.0e-3f || std::abs (readout - r0) > 0.02f)
        {
            src = s;
            repaint();
        }
    }
    void paint (juce::Graphics& g) override
    {
        g.drawImageAt (face, 0, 0);
        const auto c = centre(); const float R = radius();
        const auto pv = pivot(); const float sr = scaleR();
        juce::Path win; win.addEllipse (c.x - R, c.y - R, 2 * R, 2 * R);
        g.saveState();
        g.reduceClipRegion (win);
        // lampara optica: brilla mas cuanto mas comprime
        glow (g, pv, 18.0f + 50.0f * lamp, C::ice, 0.22f + 0.55f * lamp);
        glow (g, pv, 7.0f + 9.0f * lamp, juce::Colours::white, 0.85f);
        // rayo
        const float a = vuAngle (needle);
        const auto tip = polar (pv, sr + 12.0f, a), base = polar (pv, 9.0f, a);
        g.setColour (C::cyan.withAlpha (0.12f));
        g.drawLine (juce::Line<float> (base, tip), 7.0f);
        g.setGradientFill (juce::ColourGradient (C::ice.withAlpha (0.35f), base, juce::Colours::white, tip, false));
        g.drawLine (juce::Line<float> (base, tip), 1.8f);
        glow (g, tip, 9.0f, C::ice, 0.9f);
        g.setColour (juce::Colours::white); g.fillEllipse (tip.x - 2.2f, tip.y - 2.2f, 4.4f, 4.4f);
        g.setColour (juce::Colours::white); g.fillEllipse (pv.x - 3.0f, pv.y - 3.0f, 6.0f, 6.0f);
        // lectura digital
        juce::String v, lab;
        if (src == 1) { v = (readout > -0.05f ? juce::String ("0.0") : juce::String (readout, 1)) + " dB"; lab = U ("Compresi\xc3\xb3n"); }
        else { v = readout <= -89.0f ? U ("-\xe2\x88\x9e") : juce::String (readout, 1) + " dBFS"; lab = src == 0 ? "Entrada" : "Salida"; }
        g.setColour (C::text); g.setFont (sans (22.0f, true));
        g.drawText (v, juce::Rectangle<float> (c.x - 90, pv.y + 14, 180, 26), juce::Justification::centred, false);
        g.setColour (C::dim); g.setFont (sans (12.5f));
        g.drawText (lab, juce::Rectangle<float> (c.x - 90, pv.y + 40, 180, 16), juce::Justification::centred, false);
        // reflejo del vidrio
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.06f), c.x - R * 0.7f, c.y - R * 0.7f,
                                                 juce::Colours::transparentWhite, c.x - R * 0.1f, c.y - R * 0.1f, false));
        g.fillPath (win);
        g.restoreState();
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.drawEllipse (c.x - R, c.y - R, 2 * R, 2 * R, 3.0f);
    }

private:
    TopCompProcessor& proc;
    juce::Image face;
    float needle = 0.686f, lamp = 0.0f, readout = 0.0f;
    int src = 1;
    juce::Point<float> centre() const { return { (float) getWidth() * 0.5f, (float) getHeight() * 0.5f }; }
    float radius() const { return (float) std::min (getWidth(), getHeight()) * 0.5f - 6.0f; }
    juce::Point<float> pivot() const { const auto c = centre(); return { c.x, c.y + radius() * 0.52f }; }
    float scaleR() const { return radius() * 0.93f; }

    void buildFace()
    {
        if (getWidth() <= 0 || getHeight() <= 0) return;
        face = juce::Image (juce::Image::ARGB, getWidth(), getHeight(), true);
        juce::Graphics g (face);
        const auto c = centre(); const float R = radius();
        const auto pv = pivot(); const float sr = scaleR();
        // aro exterior
        glow (g, c, R + 18.0f, C::cyan, 0.10f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff27446f), c.x - R, c.y - R, juce::Colour (0xff050b17), c.x + R, c.y + R, false));
        g.fillEllipse (c.x - R - 6, c.y - R - 6, 2 * R + 12, 2 * R + 12);
        juce::Path hl; hl.addCentredArc (c.x, c.y, R + 4.0f, R + 4.0f, 0, -kPi * 0.75f, -kPi * 0.05f, true);
        g.setColour (C::ice.withAlpha (0.45f)); g.strokePath (hl, juce::PathStrokeType (1.2f));
        // interior: espacio profundo
        juce::Path win; win.addEllipse (c.x - R, c.y - R, 2 * R, 2 * R);
        g.saveState();
        g.reduceClipRegion (win);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0d2650), pv.x, pv.y, juce::Colour (0xff02060f), pv.x, pv.y - R * 1.6f, true));
        g.fillPath (win);
        glow (g, { c.x + R * 0.35f, c.y - R * 0.45f }, R * 0.7f, C::teal, 0.07f);
        glow (g, { c.x - R * 0.45f, c.y - R * 0.2f }, R * 0.6f, C::peri, 0.06f);
        juce::Random rnd (1205);
        for (int i = 0; i < 170; ++i)
        {
            const float x = c.x + (rnd.nextFloat() * 2 - 1) * R, y = c.y + (rnd.nextFloat() * 2 - 1) * R;
            const float m = std::pow (rnd.nextFloat(), 3.0f), s = 0.6f + m * 1.4f;
            g.setColour (juce::Colours::white.withAlpha (0.12f + 0.55f * m)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
        }
        // marcas del borde de la ventana
        for (int i = 0; i < 72; ++i)
        {
            const float a = (float) i / 72.0f * k2Pi;
            g.setColour (C::ice.withAlpha (i % 6 == 0 ? 0.22f : 0.09f));
            g.drawLine (juce::Line<float> (polar (c, R - 2.0f, a), polar (c, R - (i % 6 == 0 ? 9.0f : 5.0f), a)), 1.0f);
        }
        // escala
        {
            juce::Path base; base.addCentredArc (pv.x, pv.y, sr, sr, 0, vuAngle (vuPos (-20)), vuAngle (vuPos (0)), true);
            g.setColour (C::dim.withAlpha (0.55f)); g.strokePath (base, juce::PathStrokeType (1.0f));
            juce::Path hot; hot.addCentredArc (pv.x, pv.y, sr + 3.0f, sr + 3.0f, 0, vuAngle (vuPos (0)), vuAngle (vuPos (3)), true);
            g.setColour (C::hot.withAlpha (0.18f)); g.strokePath (hot, juce::PathStrokeType (9.0f));
            g.setColour (C::hot); g.strokePath (hot, juce::PathStrokeType (3.0f));
        }
        for (float d = -20.0f; d < 0.0f; d += 1.0f)
        {
            const float a = vuAngle (vuPos (d));
            g.setColour (C::dim.withAlpha (0.6f));
            g.drawLine (juce::Line<float> (polar (pv, sr, a), polar (pv, sr + 4.0f, a)), 0.8f);
        }
        const float dbs[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
        for (float d : dbs)
        {
            const float a = vuAngle (vuPos (d));
            const bool hotZone = d > 0;
            const auto col = hotZone ? C::hot : C::text;
            glow (g, polar (pv, sr + 5.0f, a), 6.0f, hotZone ? C::hot : C::ice, 0.35f);
            g.setColour (col);
            g.drawLine (juce::Line<float> (polar (pv, sr, a), polar (pv, sr + 10.0f, a)), hotZone ? 2.0f : 1.5f);
            g.setFont (sans (d == 0 ? 14.0f : 12.5f, d == 0));
            g.drawText (juce::String ((int) std::abs (d)), juce::Rectangle<float> (26, 16).withCentre (polar (pv, sr + 22.0f, a)), juce::Justification::centred, false);
        }
        g.setFont (sans (18.0f, true));
        g.setColour (C::dim); g.drawText ("-", juce::Rectangle<float> (20, 20).withCentre (polar (pv, sr + 22.0f, vuAngle (-0.11f))), juce::Justification::centred, false);
        g.setColour (C::hot); g.drawText ("+", juce::Rectangle<float> (20, 20).withCentre (polar (pv, sr + 22.0f, vuAngle (1.12f))), juce::Justification::centred, false);
        g.restoreState();
    }
};

//==============================================================================
static juce::StringArray labels (std::initializer_list<const char*> l) { juce::StringArray s; for (auto* t : l) s.add (U (t)); return s; }
static juce::String dbText (float v) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; }
static juce::String msText (float ms) { return ms >= 1000.0f ? juce::String (ms / 1000.0f, 2) + " s" : juce::String (ms, ms < 10.0f ? 1 : 0) + " ms"; }

class MainView : public juce::Component
{
public:
    static constexpr int W = TopCompEditor::baseW, H = TopCompEditor::baseH;
    TopCompProcessor& proc;
    juce::Image bg;
    KnobView gain, ratio, thr, mix, attack, release, select, hpf, color;
    ChoiceChips mode, meter;
    StarSwitch inSw;
    std::unique_ptr<APVTS::ButtonAttachment> inAtt;
    Porthole port;
    juce::ComboBox presets;

    explicit MainView (TopCompProcessor& p)
        : proc (p),
          gain (p.apvts, "gain", "Gain", { { -20, "-20" }, { -10, "-10" }, { 0, "0" }, { 10, "+10" }, { 20, "+20" }, { 30, "+30" } },
                C::ice, 34, 46, 70, kPi * 1.25f, kPi * 2.75f),
          ratio (p.apvts, "ratio", "Ratio", { { 2, "2:1" }, { 3, "3" }, { 4, "4:1" }, { 6, "6" }, { 10, "10:1" } },
                 C::cyan, 34, 46, 70, kPi * 1.25f, kPi * 2.75f),
          thr (p.apvts, "thr", "Threshold", { { 1, "off" }, { 0, "" }, { -10, "-10" }, { -20, "-20" }, { -30, "-30" }, { -40, "-40" } },
               C::teal, 34, 46, 70, kPi * 2.75f, kPi * 1.25f),
          mix (p.apvts, "mix", "Dry/Wet", { { 0, "dry" }, { 50, "" }, { 100, "wet" } }, C::peri, 20, 28, 46, kPi * 1.25f, kPi * 2.75f),
          attack (p.apvts, "attack", "Attack", { { 0, U ("r\xc3\xa1pido") }, { 50, "" }, { 100, "lento" } }, C::cyan, 34, 46, 70, kPi * 1.25f, kPi * 2.75f),
          release (p.apvts, "release", "Release", { { 0, U ("r\xc3\xa1pido") }, { 50, "" }, { 100, "lento" } }, C::cyan, 34, 46, 70, kPi * 1.25f, kPi * 2.75f),
          select (p.apvts, "select", "Attack/Release", { { 0, "Fixed" }, { 1, "Fix/Man" }, { 2, "Manual" } },
                  C::ice, 21, 30, 56, k2Pi - 1.05f, k2Pi + 1.05f, 3),
          hpf (p.apvts, "hpf", "Sidechain HPF", { { 0, "off" }, { 1, "60" }, { 2, "120" }, { 3, "180" }, { 4, "250" }, { 5, "500" } },
               C::teal, 21, 30, 56, k2Pi - 1.92f, k2Pi + 1.92f, 6),
          color (p.apvts, "color", "Color", { { 0, "0" }, { 100, "100" }, { 200, "200" } }, C::hot, 20, 28, 46, kPi * 1.25f, kPi * 2.75f),
          mode (p.apvts, "mode", labels ({ "LR", "M", "S", "\xce\x94" }), C::ice),
          meter (p.apvts, "meter", labels ({ "Entrada", "Compresi\xc3\xb3n", "Salida" }), C::cyan),
          port (p)
    {
        thr.slider.getProperties().set ("fromEnd", true);
        auto par = [&p] (const char* id) { return p.apvts.getRawParameterValue (id)->load(); };
        gain.valueText = [this] { return dbText ((float) gain.slider.getValue()); };
        ratio.valueText = [this] { return juce::String (ratio.slider.getValue(), 1) + ":1"; };
        thr.valueText = [this] { return thr.slider.getValue() > 0.5 ? juce::String ("off") : juce::String (thr.slider.getValue(), 1) + " dB"; };
        mix.valueText = [this] { return juce::String (juce::roundToInt (mix.slider.getValue())) + " %"; };
        color.valueText = [this] { return juce::String (juce::roundToInt (color.slider.getValue())) + " %"; };
        attack.valueText = [this, par]
        {
            if ((int) par ("select") != 2) return juce::String ("auto");
            return msText (TubeOptoCompressor::attackDisplayMs ((float) attack.slider.getValue() * 0.01f));
        };
        release.valueText = [this, par]
        {
            const int sel = (int) par ("select");
            if (sel == 0) return juce::String ("auto");
            return msText (TubeOptoCompressor::releaseDisplayMs (sel, (float) release.slider.getValue() * 0.01f));
        };
        for (auto* k : { &gain, &ratio, &thr, &mix, &attack, &release, &select, &hpf, &color }) addAndMakeVisible (*k);
        gain.slider.setTooltip (U ("Gain: volumen de salida. Subirlo empuja la v\xc3\xa1lvula (m\xc3\xa1s arm\xc3\xb3nicos)."));
        ratio.slider.setTooltip (U ("Ratio: cu\xc3\xa1nto comprime por encima del threshold (2:1 suave, 10:1 fuerte)."));
        thr.slider.setTooltip (U ("Threshold: a la derecha empieza a comprimir antes (m\xc3\xa1s compresi\xc3\xb3n). Todo a la izquierda (off) no comprime: queda solo el color."));
        mix.slider.setTooltip (U ("Dry/Wet: mezcla la se\xc3\xb1" "al original con la comprimida (compresi\xc3\xb3n en paralelo)."));
        attack.slider.setTooltip (U ("Attack (solo en Manual): cu\xc3\xa1nto espera antes de comprimir. R\xc3\xa1pido atrapa el golpe, lento lo deja pasar."));
        release.slider.setTooltip (U ("Release (en Fix/Man y Manual): qu\xc3\xa9 tan r\xc3\xa1pido suelta."));
        select.slider.setTooltip (U ("Fixed: ataque y release autom\xc3\xa1ticos seg\xc3\xban la m\xc3\xbasica.\nFix/Man: ataque autom\xc3\xa1tico, release a mano.\nManual: los dos a mano."));
        hpf.slider.setTooltip (U ("Sidechain HPF: el compresor ignora los graves (no bombea con el bombo o el bajo)."));
        color.slider.setTooltip (U ("Color: drive de la v\xc3\xa1lvula (arm\xc3\xb3nicos 2\xc2\xba y 3\xc2\xba) sin subir el volumen. 100 = normal."));
        const char* modeTips[] { "LR: est\xc3\xa9reo enlazado", "M: comprime solo el centro", "S: comprime solo los lados",
                                 "\xce\x94: escuchas solo lo que el compresor quita" };
        for (int i = 0; i < mode.chips.size(); ++i) mode.chips[i]->setTooltip (U (modeTips[i]));
        meter.chips[0]->setTooltip ("El medidor muestra el nivel de entrada");
        meter.chips[1]->setTooltip (U ("El medidor muestra cu\xc3\xa1ntos dB comprime"));
        meter.chips[2]->setTooltip ("El medidor muestra el nivel de salida");
        addAndMakeVisible (mode);
        addAndMakeVisible (meter);
        addAndMakeVisible (port);
        inAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "power", inSw);
        inSw.setTooltip ("IN: enciende el compresor (apagado = bypass)");
        addAndMakeVisible (inSw);
        for (int i = 0; i < p.getNumPrograms(); ++i) presets.addItem (p.getProgramName (i), i + 1);
        presets.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
        presets.onChange = [this] { if (presets.getSelectedId() > 0) proc.setCurrentProgram (presets.getSelectedId() - 1); };
        addAndMakeVisible (presets);
        buildBackground();
        tick();
    }

    void buildBackground()
    {
        bg = makeSpace (W, H);
        juce::Graphics g (bg);
        // marca: planeta con anillo + nombre
        const juce::Point<float> pc (62.0f, 80.0f);
        const float pr = 17.0f;
        juce::Path ring; ring.addEllipse (pc.x - 31, pc.y - 7.5f, 62, 15);
        ring.applyTransform (juce::AffineTransform::rotation (-0.38f, pc.x, pc.y));
        g.setColour (C::ice.withAlpha (0.55f)); g.strokePath (ring, juce::PathStrokeType (1.6f));
        drawPlanet (g, pc, pr, -0.38f + kPi * 0.5f, C::cyan, false);
        g.saveState();
        g.reduceClipRegion (juce::Rectangle<int> (0, (int) pc.y + 1, 140, 40));
        g.setColour (C::ice.withAlpha (0.85f)); g.strokePath (ring, juce::PathStrokeType (1.6f));
        g.restoreState();
        g.setGradientFill (juce::ColourGradient (C::ice, 100, 0, juce::Colours::white, 280, 0, false));
        g.setFont (sans (34.0f, true).withExtraKerningFactor (0.05f));
        g.drawText ("TOP BLUE", juce::Rectangle<float> (100, 58, 200, 40), juce::Justification::centredLeft, false);
        const float tw = (float) juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), "TOP BLUE ");
        g.setColour (C::dim); g.setFont (sans (34.0f).withExtraKerningFactor (0.05f));
        g.drawText ("COMP", juce::Rectangle<float> (100 + tw, 58, 140, 40), juce::Justification::centredLeft, false);
        g.setColour (C::dim); g.setFont (sans (15.0f));
        g.drawText (U ("Compresor \xc3\xb3ptico a v\xc3\xa1lvulas"), juce::Rectangle<float> (101, 98, 260, 20), juce::Justification::centredLeft, false);
        g.setColour (C::faint); g.setFont (sans (13.0f));
        g.drawText ("Dj Pava Hm Music", juce::Rectangle<float> (101, 118, 260, 18), juce::Justification::centredLeft, false);
        // rotulos fijos
        g.setColour (C::text); g.setFont (sans (15.0f, true));
        g.drawText ("IN", juce::Rectangle<float> (48, 298, 60, 18), juce::Justification::centred, false);
        g.setColour (C::dim); g.setFont (sans (13.0f));
        g.drawText ("Modo", juce::Rectangle<float> (42, 340, 120, 16), juce::Justification::centredLeft, false);
        g.drawText ("Preset", juce::Rectangle<float> (1070, 22, 70, 28), juce::Justification::centredRight, false);
    }

    void resized() override
    {
        gain.placeAt (450, 168, 208);
        ratio.placeAt (615, 168, 208);
        thr.placeAt (780, 168, 208);
        mix.placeAt (935, 172, 160);
        attack.placeAt (450, 372, 208);
        release.placeAt (615, 372, 208);
        select.placeAt (780, 376, 188);
        hpf.placeAt (945, 376, 188);
        color.placeAt (222, 254, 160);
        inSw.setBounds (78 - 50, 254 - 50, 100, 100);
        mode.setBounds (42, 360, 250, 30);
        port.setBounds (1205 - 156, 250 - 156, 312, 312);
        meter.setBounds (1205 - 165, 420, 330, 30);
        presets.setBounds (1150, 22, 220, 28);
    }

    void paint (juce::Graphics& g) override { g.drawImageAt (bg, 0, 0); }

    void tick()
    {
        port.tick();
        mode.sync(); meter.sync();
        const int sel = (int) proc.apvts.getRawParameterValue ("select")->load();
        if (sel != lastSel)
        {
            lastSel = sel;
            attack.setInactive (sel != 2);
            release.setInactive (sel == 0);
            attack.repaint(); release.repaint();
        }
        if (presets.getSelectedId() != proc.getCurrentProgram() + 1) presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    }

private:
    int lastSel = -1;
};
} // namespace topcompui

//==============================================================================
TopCompEditor::TopCompEditor (TopCompProcessor& p) : AudioProcessorEditor (&p)
{
    view = std::make_unique<topcompui::MainView> (p);
    view->setLookAndFeel (&lnf);
    tips.setLookAndFeel (&lnf);
    addAndMakeVisible (*view);
    setResizable (true, true);
    setResizeLimits (baseW / 2, baseH / 2, baseW * 3 / 2, baseH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW * 8 / 10, baseH * 8 / 10);
    startTimerHz (30);
}
TopCompEditor::~TopCompEditor()
{
    stopTimer();
    tips.setLookAndFeel (nullptr);
    view->setLookAndFeel (nullptr);
}
void TopCompEditor::tickNow() { view->tick(); }
void TopCompEditor::paint (juce::Graphics& g) { g.fillAll (topcompui::C::voidc); }
void TopCompEditor::resized()
{
    view->setBounds (0, 0, baseW, baseH);
    view->setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW));
}
