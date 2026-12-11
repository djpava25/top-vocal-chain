#include "TopExpansionEditor.h"

namespace txui
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi, k2Pi = juce::MathConstants<float>::twoPi;

namespace C
{
    const juce::Colour voidc { 0xff06030d }, deep { 0xff150b2b }, edge { 0xff3d2a66 },
                       text { 0xfff4ecff }, dim { 0xffa797c6 }, faint { 0xff5f5182 },
                       gold { 0xffffc560 }, hot { 0xfffff2d8 }, magenta { 0xffe35cff }, cyan { 0xff72e2ff };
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
static juce::Path star4 (juce::Point<float> c, float r)
{
    juce::Path p;
    for (int i = 0; i < 8; ++i)
    {
        const auto q = polar (c, (i % 2 == 0 ? 1.0f : 0.26f) * r, (float) i * kPi * 0.25f);
        if (i == 0) p.startNewSubPath (q); else p.lineTo (q);
    }
    p.closeSubPath();
    return p;
}

//==============================================================================
// Fondo: nebulosa magenta y dorada con el resplandor de la singularidad en el centro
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
                const float q = fbm (u * 2.4f, v * 2.0f, 7);
                const float n = fbm (u * 3.2f + 2.0f * q, v * 2.6f + 1.4f * q, 29);
                const float m = std::exp (-(sq (u - 0.5f) / 0.09f + sq (v - 0.44f) / 0.16f));
                const float side = std::exp (-(sq (u - 0.12f) / 0.05f + sq (v - 0.75f) / 0.12f)) + std::exp (-(sq (u - 0.9f) / 0.04f + sq (v - 0.2f) / 0.1f));
                const float a = juce::jlimit (0.0f, 1.0f, (n - 0.36f) * 2.4f);
                const float r = 6 + a * (150 * m + 90 * side);
                const float gg = 3 + a * (70 * m + 20 * side);
                const float bb = 14 + a * (120 * m + 150 * side);
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r * 0.42f), (juce::uint8) juce::jmin (255.0f, gg * 0.42f),
                                                       (juce::uint8) juce::jmin (255.0f, bb * 0.42f)));
            }
    }
    juce::Image img (juce::Image::RGB, W, H, true);
    juce::Graphics g (img);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
    juce::Random rnd (777123);
    for (int i = 0; i < 1100; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
        const float mm = std::pow (rnd.nextFloat(), 3.4f), s = 0.5f + mm * 1.7f, tint = rnd.nextFloat();
        const auto col = tint < 0.2f ? juce::Colour (0xffffe1b8) : tint < 0.32f ? juce::Colour (0xfff0c8ff) : juce::Colours::white;
        g.setColour (col.withAlpha (0.18f + 0.8f * mm)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    return img;
}

//==============================================================================
LnF::LnF()
{
    setColour (juce::ComboBox::backgroundColourId, C::deep);
    setColour (juce::ComboBox::textColourId, C::text);
    setColour (juce::ComboBox::outlineColourId, C::edge);
    setColour (juce::ComboBox::arrowColourId, C::gold);
    setColour (juce::PopupMenu::backgroundColourId, C::deep);
    setColour (juce::PopupMenu::textColourId, C::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C::magenta.withAlpha (0.3f));
    setColour (juce::PopupMenu::highlightedTextColourId, C::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf0150b2b));
    setColour (juce::TooltipWindow::textColourId, C::text);
    setColour (juce::TooltipWindow::outlineColourId, C::edge);
}

// Perilla "anillo de acrecion": disco oscuro con estelas que giran, arco encendido y una estrella en el valor
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const bool bip = (bool) s.getProperties().getWithDefault ("bipolar", false);
    const juce::Point<float> c ((float) x + (float) w * 0.5f, (float) y + (float) h * 0.5f);
    const float R = (float) std::min (w, h) * 0.5f - 8.0f, inner = R * 0.70f;
    const float ang = a0 + pos * (a1 - a0);
    const auto c1 = s.findColour (juce::Slider::rotarySliderFillColourId), c2 = s.findColour (juce::Slider::thumbColourId);
    // marcas
    for (int i = 0; i <= 10; ++i)
    {
        const auto p = polar (c, R + 6.0f, a0 + (a1 - a0) * (float) i / 10.0f);
        g.setColour (C::dim.withAlpha (i % 5 == 0 ? 0.7f : 0.3f)); const float d = i % 5 == 0 ? 1.8f : 1.2f;
        g.fillEllipse (p.x - d, p.y - d, 2 * d, 2 * d);
    }
    juce::Path track; track.addCentredArc (c.x, c.y, R, R, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.08f)); g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float from = bip ? (a0 + a1) * 0.5f : a0;
    if (std::abs (ang - from) > 0.004f)
    {
        juce::Path arc; arc.addCentredArc (c.x, c.y, R, R, 0, std::min (from, ang), std::max (from, ang), true);
        g.setColour (c2.withAlpha (0.14f)); g.strokePath (arc, juce::PathStrokeType (14.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (c1, polar (c, R, from), c2, polar (c, R, ang), false));
        g.strokePath (arc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // disco con estelas que giran con el valor
    g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillEllipse (c.x - inner + 2, c.y - inner + 4, 2 * inner, 2 * inner);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a1a4a), c.x - inner * 0.4f, c.y - inner * 0.5f, juce::Colour (0xff07040f), c.x + inner, c.y + inner, true));
    g.fillEllipse (c.x - inner, c.y - inner, 2 * inner, 2 * inner);
    for (int k = 0; k < 3; ++k)
    {
        const float rr = inner * (0.38f + 0.2f * (float) k), st = ang + (float) k * 2.1f;
        juce::Path sw; sw.addCentredArc (c.x, c.y, rr, rr, 0, st, st + 1.4f, true);
        g.setColour (c2.withAlpha (0.10f + 0.05f * (float) k)); g.strokePath (sw, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    glow (g, c, inner * 0.35f, c2, 0.18f);
    g.setColour (C::edge.brighter (0.4f)); g.drawEllipse (c.x - inner, c.y - inner, 2 * inner, 2 * inner, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.drawLine (juce::Line<float> (polar (c, inner * 0.35f, ang), polar (c, inner * 0.9f, ang)), 2.0f);
    // estrella sobre el anillo
    const auto sp = polar (c, R, ang);
    glow (g, sp, 14.0f, c2, 0.8f);
    g.setColour (C::hot); g.fillPath (star4 (sp, 7.0f));
}

void LnF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (b.isMouseOver (true) ? C::gold : C::edge.brighter (0.3f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    juce::Path tri; const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (C::gold); g.fillPath (tri);
}
void LnF::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (14, 0, b.getWidth() - 36, b.getHeight()); l.setFont (getComboBoxFont (b)); }
juce::Font LnF::getComboBoxFont (juce::ComboBox&) { return sans (14.0f); }
juce::Font LnF::getPopupMenuFont() { return sans (14.0f); }
void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h) { g.fillAll (C::deep); g.setColour (C::edge); g.drawRect (0, 0, w, h); }

//==============================================================================
struct KnobView : juce::Component
{
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String title, lo, hi;
    std::function<juce::String()> valueText;
    float ring;
    KnobView (APVTS& st, const juce::String& id, juce::String t, juce::String l, juce::String hgh, juce::Colour c1, juce::Colour c2, float ringR, bool bipolar = false)
        : title (std::move (t)), lo (std::move (l)), hi (std::move (hgh)), ring (ringR)
    {
        setInterceptsMouseClicks (false, true);
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (kPi * 1.25f, kPi * 2.75f, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, c1);
        slider.setColour (juce::Slider::thumbColourId, c2);
        slider.getProperties().set ("bipolar", bipolar);
        slider.setMouseDragSensitivity (260);
        slider.setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        att = std::make_unique<APVTS::SliderAttachment> (st, id, slider);
        if (auto* p = st.getParameter (id)) slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        slider.onValueChange = [this] { repaint(); };
        addAndMakeVisible (slider);
    }
    juce::Point<float> centre() const { return { (float) getWidth() * 0.5f, ring + 14.0f }; }
    void placeAt (int cx, int cy) { const int w = (int) (2 * ring + 80); setBounds (cx - w / 2, cy - (int) (ring + 14.0f), w, (int) (2 * ring + 14.0f + 52.0f)); }
    void resized() override { const float e = ring + 8.0f; slider.setBounds (juce::Rectangle<float> (2 * e, 2 * e).withCentre (centre()).toNearestInt()); }
    void paint (juce::Graphics& g) override
    {
        const auto c = centre();
        const auto rp = slider.getRotaryParameters();
        g.setFont (sans (12.0f)); g.setColour (C::dim);
        g.drawText (lo, juce::Rectangle<float> (48, 16).withCentre (polar (c, ring + 22.0f, rp.startAngleRadians).translated (-6, 6)), juce::Justification::centred, false);
        g.drawText (hi, juce::Rectangle<float> (48, 16).withCentre (polar (c, ring + 22.0f, rp.endAngleRadians).translated (6, 6)), juce::Justification::centred, false);
        const float ty = c.y + ring + 14.0f;
        g.setFont (sans (16.0f, true)); g.setColour (C::text);
        g.drawText (title, juce::Rectangle<float> (0, ty, (float) getWidth(), 20), juce::Justification::centred, false);
        if (valueText)
        {
            g.setFont (sans (14.0f)); g.setColour (C::gold.interpolatedWith (C::text, 0.3f));
            g.drawText (valueText(), juce::Rectangle<float> (0, ty + 20, (float) getWidth(), 18), juce::Justification::centred, false);
        }
    }
};

// interruptor en forma de capsula con una estrella que se enciende
struct Pill : juce::ToggleButton
{
    explicit Pill (const juce::String& t) { setButtonText (t); }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float rad = r.getHeight() * 0.5f; const bool on = getToggleState();
        if (on) glow (g, r.getCentre(), r.getWidth() * 0.55f, C::gold, 0.14f);
        g.setColour (juce::Colours::black.withAlpha (down ? 0.6f : 0.45f)); g.fillRoundedRectangle (r, rad);
        g.setColour (on ? C::gold : C::edge.brighter (over ? 0.6f : 0.25f)); g.drawRoundedRectangle (r, rad, on ? 1.4f : 1.0f);
        const juce::Point<float> sc (r.getX() + rad + 2.0f, r.getCentreY());
        if (on) glow (g, sc, 11.0f, C::gold, 0.7f);
        g.setColour (on ? C::hot : C::faint); g.fillPath (star4 (sc, on ? 6.0f : 5.0f));
        g.setColour (on || over ? C::text : C::dim); g.setFont (sans (14.0f, on));
        g.drawText (getButtonText(), r.withTrimmedLeft (rad * 2.0f + 2.0f).withTrimmedRight (10.0f), juce::Justification::centred, false);
    }
};

// medidor vertical de estrellas: de -40 a +6 dB, la zona por encima de 0 en magenta
struct StarMeter : juce::Component, juce::SettableTooltipClient
{
    float level = -90.0f, held = -90.0f; int holdTicks = 0;
    static constexpr float lo = -40.0f, hi = 6.0f, step = 2.0f;
    void set (float db)
    {
        const float prev = level;
        level = db > level ? db : level + (db - level) * 0.35f;
        if (db >= held) { held = db; holdTicks = 30; } else if (--holdTicks < 0) held = juce::jmax (db, held - 0.6f);
        if (std::abs (prev - level) > 0.05f || holdTicks >= 0) repaint();
    }
    void paint (juce::Graphics& g) override
    {
        const int n = (int) ((hi - lo) / step) + 1;
        const float H = (float) getHeight() - 16.0f, dy = H / (float) (n - 1), cx = (float) getWidth() * 0.5f;
        for (int i = 0; i < n; ++i)
        {
            const float db = lo + step * (float) i, y = 8.0f + H - dy * (float) i;
            const auto col = db > 0.0f ? C::magenta : db > -6.0f ? C::gold : C::cyan;
            const bool lit = level >= db, pk = std::abs (held - db) < step * 0.5f && held > lo;
            if (lit) glow (g, { cx, y }, 7.0f, col, 0.5f);
            g.setColour (lit || pk ? col.interpolatedWith (juce::Colours::white, lit ? 0.35f : 0.0f) : C::faint.withAlpha (0.55f));
            const float d = lit ? 2.6f : 1.8f; g.fillEllipse (cx - d, y - d, 2 * d, 2 * d);
            if (std::abs (db) < 0.01f) { g.setColour (C::dim); g.drawLine (cx - 9, y, cx - 5, y, 1.0f); g.drawLine (cx + 5, y, cx + 9, y, 1.0f); }
        }
    }
};

//==============================================================================
// La singularidad: forma de la curva (dorada), la diagonal sin efecto, el punto del nivel actual y las ondas
class Singularity : public juce::Component
{
public:
    explicit Singularity (TopExpansionProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    void tick()
    {
        const auto s = proc.settings();
        const bool shapeChanged = std::abs (s.effect - last.effect) > 1e-4 || std::abs (s.curve - last.curve) > 1e-4 || s.clip != last.clip || s.bands != last.bands;
        last = s;
        const float in = proc.inDb.load(), lf = juce::jmax (0.0f, proc.liftDb.load());
        level += (juce::Decibels::decibelsToGain (in) - level) * 0.35f;
        lift += (lf - lift) * 0.2f;
        phase += 0.008f + 0.006f * juce::jlimit (0.0f, 1.0f, lift / 6.0f);
        if (phase > 1.0f) phase -= 1.0f;
        if (shapeChanged || in > -80.0f || lift > 0.01f) repaint();
    }
    void paint (juce::Graphics& g) override
    {
        const auto c = getLocalBounds().toFloat().getCentre();
        const float R = (float) std::min (getWidth(), getHeight()) * 0.5f - 6.0f;
        const float span = last.clip ? 1.1f : 2.2f;
        auto map = [&] (double x, double y) { return juce::Point<float> (c.x + (float) x / span * R * 0.9f, c.y - (float) y / span * R * 0.9f); };
        // disco y anillos de fondo
        glow (g, c, R * 1.25f, C::magenta, 0.16f);
        juce::Path disc; disc.addEllipse (c.x - R, c.y - R, 2 * R, 2 * R);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d1036), c.x, c.y, juce::Colour (0xff050209), c.x + R, c.y, true));
        g.fillPath (disc);
        g.saveState(); g.reduceClipRegion (disc);
        const float amt = juce::jlimit (0.0f, 1.0f, lift / 6.0f);
        for (int i = 0; i < 4; ++i)
        {
            float f = phase + (float) i * 0.25f; f -= std::floor (f);
            const float rr = R * (0.12f + 0.95f * f);
            g.setColour (C::gold.withAlpha ((1.0f - f) * (0.05f + 0.35f * amt)));
            g.drawEllipse (c.x - rr, c.y - rr, 2 * rr, 2 * rr, 1.2f + 2.0f * (1.0f - f));
        }
        g.setColour (C::dim.withAlpha (0.12f));
        g.drawLine (c.x - R, c.y, c.x + R, c.y, 1.0f); g.drawLine (c.x, c.y - R, c.x, c.y + R, 1.0f);
        // limites de 0 dBFS
        g.setColour (C::dim.withAlpha (0.28f));
        for (float v : { -1.0f, 1.0f })
        {
            const auto a = map (v, -span), b = map (v, span); g.drawLine (a.x, a.y, b.x, b.y, 0.8f);
            const auto d = map (-span, v), e = map (span, v); g.drawLine (d.x, d.y, e.x, e.y, 0.8f);
        }
        g.setFont (sans (11.0f)); g.setColour (C::dim.withAlpha (0.8f));
        g.drawText ("0 dB", juce::Rectangle<float> (40, 14).withCentre (map (1.0, -span * 0.8).translated (18, 0)), juce::Justification::centred, false);
        // diagonal sin efecto
        {
            juce::Path d; d.startNewSubPath (map (-span, -span)); d.lineTo (map (span, span));
            const float dash[] { 4.0f, 5.0f };
            juce::Path dd; juce::PathStrokeType (1.0f).createDashedStroke (dd, d, dash, 2);
            g.setColour (C::dim.withAlpha (0.35f)); g.fillPath (dd);
        }
        // la curva
        juce::Path curve;
        const int N = 160;
        for (int i = 0; i <= N; ++i)
        {
            const double x = -span + 2.0 * span * i / N;
            const auto p = map (x, tx::shape (x, last));
            if (i == 0) curve.startNewSubPath (p); else curve.lineTo (p);
        }
        g.setColour (C::gold.withAlpha (0.18f)); g.strokePath (curve, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (C::magenta, map (-span, -span), C::gold, map (span, span), false));
        g.strokePath (curve, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        // nucleo: brilla mas cuanto mas sube el volumen
        glow (g, c, 18.0f + 60.0f * amt, C::hot, 0.25f + 0.5f * amt);
        g.setColour (C::hot); g.fillPath (star4 (c, 6.0f + 5.0f * amt));
        // punto del nivel actual sobre la curva
        if (level > 0.003f)
        {
            const double x = juce::jmin ((double) level, (double) span);
            const auto p = map (x, tx::shape (x, last));
            glow (g, p, 16.0f, C::hot, 0.9f);
            g.setColour (juce::Colours::white); g.fillEllipse (p.x - 3.5f, p.y - 3.5f, 7.0f, 7.0f);
        }
        g.restoreState();
        g.setColour (C::edge.brighter (0.3f)); g.drawEllipse (c.x - R, c.y - R, 2 * R, 2 * R, 1.4f);
        // cuanto mas fuerte suena
        const float ry = c.y + R * 0.56f;
        g.setColour (C::text); g.setFont (sans (24.0f, true));
        g.drawText ((lift >= 0.05f ? "+" : "") + juce::String (lift, 1) + " dB", juce::Rectangle<float> (c.x - 90, ry, 180, 28), juce::Justification::centred, false);
        g.setColour (C::dim); g.setFont (sans (12.5f));
        g.drawText (U ("m\xc3\xa1s fuerte"), juce::Rectangle<float> (c.x - 90, ry + 27, 180, 16), juce::Justification::centred, false);
    }

private:
    TopExpansionProcessor& proc;
    tx::Settings last;
    float level = 0.0f, lift = 0.0f, phase = 0.0f;
};

//==============================================================================
class MainView : public juce::Component
{
public:
    static constexpr int W = TopExpansionEditor::baseW, H = TopExpansionEditor::baseH;
    TopExpansionProcessor& proc;
    juce::Image bg;
    KnobView input, output, effect, curve;
    Pill clip { "Techo 0 dB" }, bands { "Tres bandas" }, power { "Encendido" };
    std::unique_ptr<APVTS::ButtonAttachment> clipAtt, bandsAtt, powerAtt;
    StarMeter inMeter, outMeter;
    Singularity sing;
    juce::ComboBox presets;

    explicit MainView (TopExpansionProcessor& p)
        : proc (p),
          input (p.apvts, "input", "Entrada", "-6", "+12", C::cyan, C::hot, 52.0f),
          output (p.apvts, "output", "Salida", "-12", "0", C::cyan, C::hot, 52.0f),
          effect (p.apvts, "effect", U ("Expansi\xc3\xb3n"), "0", "100", C::magenta, C::gold, 46.0f),
          curve (p.apvts, "curve", "Curva", "-50", "+50", C::magenta, C::gold, 46.0f, true),
          sing (p)
    {
        auto val = [] (juce::Slider& s, int dec, const char* unit, bool sign) {
            return [&s, dec, unit, sign] { const double v = s.getValue(); return (sign && v > 0.05 ? "+" : "") + juce::String (v, dec) + unit; }; };
        input.valueText = val (input.slider, 1, " dB", true);
        output.valueText = val (output.slider, 1, " dB", true);
        effect.valueText = val (effect.slider, 0, " %", false);
        curve.valueText = val (curve.slider, 1, "", true);
        for (auto* k : { &input, &output, &effect, &curve }) addAndMakeVisible (*k);
        input.slider.setTooltip (U ("Entrada: cu\xc3\xa1nto empujas la se\xc3\xb1" "al hacia la curva."));
        output.slider.setTooltip (U ("Salida: volumen final (para comparar al mismo volumen)."));
        effect.slider.setTooltip (U ("Expansi\xc3\xb3n: mezcla la se\xc3\xb1" "al original con la curva. 100 % = toda la curva."));
        curve.slider.setTooltip (U ("Curva: hacia +50 m\xc3\xa1s cuerpo y volumen en lo suave; hacia -50 m\xc3\xa1s transparente, solo redondea los picos."));
        clip.setTooltip (U ("Techo 0 dB: la entrada no pasa de 0 dBFS antes de la curva. Apagado deja hasta +6 dB de margen."));
        bands.setTooltip (U ("Tres bandas: graves, medios y agudos se procesan por separado."));
        power.setTooltip (U ("Encendido: apagado = se\xc3\xb1" "al original, para comparar."));
        clipAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "clip", clip);
        bandsAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "bands", bands);
        powerAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "power", power);
        for (auto* b : { &clip, &bands, &power }) addAndMakeVisible (*b);
        inMeter.setTooltip ("Entrada (pico)"); outMeter.setTooltip ("Salida (pico)");
        addAndMakeVisible (inMeter); addAndMakeVisible (outMeter); addAndMakeVisible (sing);
        for (int i = 0; i < p.getNumPrograms(); ++i) presets.addItem (p.getProgramName (i), i + 1);
        presets.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
        presets.onChange = [this] { if (presets.getSelectedId() > 0) proc.setCurrentProgram (presets.getSelectedId() - 1); };
        addAndMakeVisible (presets);
        buildBackground();
    }

    void buildBackground()
    {
        bg = makeSpace (W, H);
        juce::Graphics g (bg);
        g.setGradientFill (juce::ColourGradient (C::gold, 40, 0, C::hot, 300, 0, false));
        g.setFont (sans (30.0f, true).withExtraKerningFactor (0.08f));
        g.drawText ("TOP EXPANSION", juce::Rectangle<float> (40, 26, 360, 40), juce::Justification::centredLeft, false);
        g.setColour (C::dim); g.setFont (sans (14.5f));
        g.drawText ("Realzador de volumen", juce::Rectangle<float> (41, 64, 300, 18), juce::Justification::centredLeft, false);
        g.setColour (C::faint); g.setFont (sans (12.5f));
        g.drawText ("Dj Pava Hm Music", juce::Rectangle<float> (41, 82, 300, 16), juce::Justification::centredLeft, false);
        g.setColour (C::dim); g.setFont (sans (13.0f));
        g.drawText ("Preset", juce::Rectangle<float> (700, 28, 62, 28), juce::Justification::centredRight, false);
        g.setFont (sans (11.5f));
        g.drawText ("IN", juce::Rectangle<float> (30, 412, 40, 14), juce::Justification::centred, false);
        g.drawText ("OUT", juce::Rectangle<float> (932, 412, 40, 14), juce::Justification::centred, false);
    }

    void resized() override
    {
        input.placeAt (178, 250);
        output.placeAt (822, 250);
        effect.placeAt (300, 492);
        curve.placeAt (700, 492);
        sing.setBounds (500 - 172, 262 - 172, 344, 344);
        clip.setBounds (500 - 78, 452, 156, 32);
        bands.setBounds (500 - 78, 494, 156, 32);
        power.setBounds (500 - 78, 536, 156, 32);
        inMeter.setBounds (38, 140, 24, 270);
        outMeter.setBounds (940, 140, 24, 270);
        presets.setBounds (770, 28, 200, 28);
    }
    void paint (juce::Graphics& g) override { g.drawImageAt (bg, 0, 0); }
    void tick()
    {
        sing.tick();
        inMeter.set (proc.inDb.load()); outMeter.set (proc.outDb.load());
        if (presets.getSelectedId() != proc.getCurrentProgram() + 1) presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    }
};
} // namespace txui

//==============================================================================
TopExpansionEditor::TopExpansionEditor (TopExpansionProcessor& p) : AudioProcessorEditor (&p)
{
    view = std::make_unique<txui::MainView> (p);
    view->setLookAndFeel (&lnf);
    tips.setLookAndFeel (&lnf);
    addAndMakeVisible (*view);
    setResizable (true, true);
    setResizeLimits (baseW / 2, baseH / 2, baseW * 3 / 2, baseH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW * 9 / 10, baseH * 9 / 10);
    startTimerHz (30);
}
TopExpansionEditor::~TopExpansionEditor()
{
    stopTimer();
    tips.setLookAndFeel (nullptr);
    view->setLookAndFeel (nullptr);
}
void TopExpansionEditor::tickNow() { view->tick(); }
void TopExpansionEditor::paint (juce::Graphics& g) { g.fillAll (txui::C::voidc); }
void TopExpansionEditor::resized()
{
    view->setBounds (0, 0, baseW, baseH);
    view->setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW));
}
