#include "TopSupernovaEditor.h"

namespace snui
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi, k2Pi = juce::MathConstants<float>::twoPi;

namespace C
{
    const juce::Colour voidc { 0xff050309 }, deep { 0xff140b1e }, edge { 0xff40284a },
                       text { 0xfff6efff }, dim { 0xffa696b6 }, faint { 0xff5c4c6a },
                       ember { 0xffff7a3d }, flare { 0xffffc65a }, rose { 0xffff4f8b }, cool { 0xff5ccfff }, violet { 0xffa27bff };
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
    g.setGradientFill (juce::ColourGradient (C::deep.brighter (0.25f).withAlpha (0.72f), r.getX(), r.getY(), C::deep.withAlpha (0.86f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0x66ffb27a), r.getX(), r.getY(), juce::Colour (0x10ff4f8b), r.getRight(), r.getBottom(), false));
    g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
}
// color de la estrella segun la temperatura t (0 = fria azul, 1 = al rojo)
static juce::Colour heat (float t)
{
    t = juce::jlimit (0.0f, 1.0f, t);
    if (t < 0.30f) return C::cool.interpolatedWith (juce::Colour (0xfff4f6ff), t / 0.30f);
    if (t < 0.55f) return juce::Colour (0xfff4f6ff).interpolatedWith (C::flare, (t - 0.30f) / 0.25f);
    if (t < 0.80f) return C::flare.interpolatedWith (C::ember, (t - 0.55f) / 0.25f);
    return C::ember.interpolatedWith (C::rose, (t - 0.80f) / 0.20f);
}

//==============================================================================
// Fondo: nebulosa caliente (magenta y naranja) a un lado y fria (azul) al otro, estrellas y los anillos de
// la onda expansiva alrededor del nucleo
static juce::Image makeSpace (int W, int H, juce::Point<float> c)
{
    const int w = W / 4, h = H / 4;
    juce::Image neb (juce::Image::RGB, w, h, true);
    {
        juce::Image::BitmapData bd (neb, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const float u = (float) x / (float) w, v = (float) y / (float) h;
                const float q = fbm (u * 2.4f, v * 2.2f, 9);
                const float n = fbm (u * 3.1f + 2.2f * q, v * 2.6f + 1.4f * q, 23);
                const float n2 = fbm (u * 4.0f + 7.0f, v * 3.2f + 1.8f * q, 57);
                const float dx = (float) x * 4.0f - c.x, dy = (float) y * 4.0f - c.y, d = std::sqrt (dx * dx + dy * dy) / 260.0f;
                const float halo = std::exp (-sq (d - 0.9f) / 0.25f);
                const float warm = std::exp (-(sq (u - 0.30f) / 0.10f + sq (v - 0.35f) / 0.25f)) + 0.6f * halo;
                const float cold = std::exp (-(sq (u - 0.88f) / 0.06f + sq (v - 0.75f) / 0.20f));
                const float a = juce::jlimit (0.0f, 1.0f, (n - 0.36f) * 2.4f) * warm;
                const float b = juce::jlimit (0.0f, 1.0f, (n2 - 0.42f) * 2.6f) * cold;
                const float r = 6 + a * 190 + b * 20, gg = 3 + a * 60 + b * 90, bb = 10 + a * 90 + b * 190;
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r * 0.55f), (juce::uint8) juce::jmin (255.0f, gg * 0.55f), (juce::uint8) juce::jmin (255.0f, bb * 0.55f)));
            }
    }
    juce::Image img (juce::Image::RGB, W, H, true);
    juce::Graphics g (img);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
    juce::Random rnd (2026121007);
    for (int i = 0; i < 1200; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
        const float m = std::pow (rnd.nextFloat(), 3.2f), s = 0.5f + m * 1.6f, tint = rnd.nextFloat();
        const auto col = tint < 0.2f ? juce::Colour (0xffffe0c0) : tint < 0.4f ? juce::Colour (0xffc8e6ff) : juce::Colours::white;
        g.setColour (col.withAlpha (0.2f + 0.8f * m)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    // restos de explosiones anteriores: anillos irregulares
    for (int i = 0; i < 5; ++i)
    {
        const float r = 170.0f + 46.0f * (float) i;
        juce::Path p;
        for (int k = 0; k <= 120; ++k)
        {
            const float a = (float) k / 120.0f * k2Pi;
            const float rr = r * (1.0f + 0.05f * (vnoise (std::cos (a) * 3.0f + (float) i * 7.0f, std::sin (a) * 3.0f, 3) - 0.5f));
            const juce::Point<float> pt (c.x + std::cos (a) * rr, c.y + std::sin (a) * rr * 0.92f);
            if (k == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        g.setColour ((i % 2 ? C::rose : C::ember).withAlpha (0.07f - 0.01f * (float) i));
        g.strokePath (p, juce::PathStrokeType (1.4f));
    }
    return img;
}

//==============================================================================
LnF::LnF()
{
    setColour (juce::ComboBox::backgroundColourId, C::deep);
    setColour (juce::ComboBox::textColourId, C::text);
    setColour (juce::ComboBox::outlineColourId, C::edge);
    setColour (juce::ComboBox::arrowColourId, C::flare);
    setColour (juce::PopupMenu::backgroundColourId, C::deep);
    setColour (juce::PopupMenu::textColourId, C::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C::ember.withAlpha (0.3f));
    setColour (juce::PopupMenu::highlightedTextColourId, C::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf0140b1e));
    setColour (juce::TooltipWindow::textColourId, C::text);
    setColour (juce::TooltipWindow::outlineColourId, C::edge);
}

// Perilla "estrella en orbita": disco oscuro con borde caliente, anillo de energia y una chispa que orbita
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float R = (float) std::min (w, h) * 0.5f - 6.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const bool bip = (bool) s.getProperties()["bipolar"], nums = (bool) s.getProperties()["numbers"];
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float ang = a0 + pos * (a1 - a0), from = bip ? (a0 + a1) * 0.5f : a0;
    const float tr = R - (nums ? 18.0f : 4.0f), big = R > 70.0f ? 1.0f : 0.0f;
    if (nums)
    {
        // escala 0..10 como planetas pequenos
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 10.0f, rr = R - 4.0f;
            const juce::Point<float> p (cx + std::sin (a) * rr, cy - std::cos (a) * rr);
            g.setFont (sans (13.0f, true)); g.setColour ((float) i / 10.0f <= pos + 0.001f ? col.interpolatedWith (juce::Colours::white, 0.3f) : C::faint);
            g.drawText (juce::String (i), juce::Rectangle<float> (p.x - 12, p.y - 8, 24, 16), juce::Justification::centred, false);
        }
    }
    else
        for (int i = 0; i <= 30; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 30.0f, b = (i % 5 == 0) ? 1.0f : 0.0f;
            const float r0 = tr + 3.0f, r1 = tr + (b > 0 ? 7.0f : 5.0f);
            g.setColour (juce::Colours::white.withAlpha (b > 0 ? 0.30f : 0.12f));
            g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0, cx + std::sin (a) * r1, cy - std::cos (a) * r1, 1.0f);
        }
    juce::Path bg; bg.addCentredArc (cx, cy, tr, tr, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.strokePath (bg, juce::PathStrokeType (big > 0 ? 7.0f : 5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs (ang - from) > 0.005f)
    {
        juce::Path arc; arc.addCentredArc (cx, cy, tr, tr, 0, std::min (from, ang), std::max (from, ang), true);
        juce::ColourGradient cg (col.withMultipliedSaturation (0.7f), cx - tr, cy + tr, col, cx + tr, cy - tr, false);
        g.setColour (col.withAlpha (0.18f)); g.strokePath (arc, juce::PathStrokeType (big > 0 ? 18.0f : 11.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (cg); g.strokePath (arc, juce::PathStrokeType (big > 0 ? 4.0f : 2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const float rb = tr * 0.74f;
    glow (g, { cx, cy }, rb * 1.35f, col, 0.22f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1020), cx - rb * 0.4f, cy - rb * 0.5f, juce::Colour (0xff030206), cx + rb, cy + rb, true));
    g.fillEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    g.setGradientFill (juce::ColourGradient (col.withAlpha (0.7f), cx - rb, cy - rb, C::rose.withAlpha (0.2f), cx + rb, cy + rb, false));
    g.drawEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb, 1.6f);
    const juce::Point<float> head (cx + std::sin (ang) * tr, cy - std::cos (ang) * tr);
    glow (g, head, big > 0 ? 16.0f : 10.0f, col, 0.9f);
    g.setColour (juce::Colours::white); g.fillEllipse (head.x - (big > 0 ? 3.5f : 2.4f), head.y - (big > 0 ? 3.5f : 2.4f), big > 0 ? 7.0f : 4.8f, big > 0 ? 7.0f : 4.8f);
}

void LnF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (b.isMouseOver (true) ? C::ember : C::edge.brighter (0.3f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    juce::Path tri; const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (C::flare); g.fillPath (tri);
}
void LnF::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (14, 0, b.getWidth() - 36, b.getHeight()); l.setFont (getComboBoxFont (b)); }
juce::Font LnF::getComboBoxFont (juce::ComboBox&) { return sans (14.0f); }
juce::Font LnF::getPopupMenuFont() { return sans (14.0f); }
void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h) { g.fillAll (C::deep); g.setColour (C::edge); g.drawRect (0, 0, w, h); }

//==============================================================================
struct Pill : juce::Button
{
    juce::Colour acc = C::flare; float fontH = 12.5f;
    Pill (const juce::String& t) : juce::Button (t) { setClickingTogglesState (true); }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float rad = r.getHeight() * 0.5f;
        const bool lit = getToggleState();
        if (lit) glow (g, r.getCentre(), r.getWidth() * 0.6f, acc, 0.18f);
        g.setColour (juce::Colours::black.withAlpha (down ? 0.6f : 0.42f)); g.fillRoundedRectangle (r, rad);
        g.setColour (lit ? acc : C::edge.brighter (over ? 0.6f : 0.25f)); g.drawRoundedRectangle (r, rad, lit ? 1.5f : 1.0f);
        // piloto
        const juce::Point<float> pl (r.getX() + rad, r.getCentreY());
        if (lit) glow (g, pl, 8.0f, acc, 0.8f);
        g.setColour (lit ? juce::Colours::white : C::faint); g.fillEllipse (pl.x - 2.5f, pl.y - 2.5f, 5, 5);
        g.setColour (lit ? acc.interpolatedWith (juce::Colours::white, 0.35f) : (over ? C::text : C::dim));
        g.setFont (sans (fontH, lit)); g.drawFittedText (getButtonText(), getLocalBounds().withTrimmedLeft ((int) (rad * 1.6f)).reduced (4, 0), juce::Justification::centred, 1);
    }
};

// Big Bang: un boton redondo con una explosion dibujada
struct BigBang : juce::Button
{
    float t = 0.0f;
    BigBang() : juce::Button ("Big Bang") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced (4.0f);
        const auto c = r.getCentre(); const float R = std::min (r.getWidth(), r.getHeight()) * 0.5f;
        const bool on = getToggleState();
        if (on) glow (g, c, R * 2.0f, C::ember, 0.55f);
        g.setColour (juce::Colour (0xff0a0610)); g.fillEllipse (c.x - R, c.y - R, 2 * R, 2 * R);
        g.setColour (on ? C::flare : C::edge.brighter (over ? 0.7f : 0.3f)); g.drawEllipse (c.x - R, c.y - R, 2 * R, 2 * R, on ? 2.0f : 1.2f);
        juce::Path burst;
        const int spikes = 12;
        for (int i = 0; i < spikes * 2; ++i)
        {
            const float a = (float) i / (float) (spikes * 2) * k2Pi + (on ? t * 0.6f : 0.0f);
            const float rr = (i % 2 == 0 ? 0.78f : 0.34f) * R * (on ? 1.0f + 0.06f * std::sin (t * 5.0f + (float) i) : 0.85f);
            const juce::Point<float> p (c.x + std::cos (a) * rr, c.y + std::sin (a) * rr);
            if (i == 0) burst.startNewSubPath (p); else burst.lineTo (p);
        }
        burst.closeSubPath();
        g.setGradientFill (juce::ColourGradient (on ? juce::Colours::white : C::dim, c.x, c.y, on ? C::ember : C::faint, c.x + R * 0.8f, c.y, true));
        g.fillPath (burst);
    }
};

struct Knob : juce::Component
{
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String title; std::function<juce::String (float)> fmt; juce::Colour col; bool inner;
    Knob (APVTS& st, const juce::String& id, juce::String t, juce::Colour c, bool bipolar, bool numbers, bool innerValue, std::function<juce::String (float)> f)
        : title (std::move (t)), fmt (std::move (f)), col (c), inner (innerValue)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (kPi * 1.22f, kPi * 2.78f, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, c);
        slider.getProperties().set ("bipolar", bipolar);
        slider.getProperties().set ("numbers", numbers);
        slider.setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        att = std::make_unique<APVTS::SliderAttachment> (st, id, slider);
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (st.getParameter (id)))
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        slider.onValueChange = [this] { repaint(); };
        addAndMakeVisible (slider);
    }
    void resized() override { slider.setBounds (getLocalBounds().withTrimmedBottom (38)); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().removeFromBottom (38);
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText (title, r.removeFromTop (18), juce::Justification::centred, false);
        g.setFont (sans (13.0f)); g.setColour (col.interpolatedWith (C::text, 0.3f));
        g.drawText (fmt ((float) slider.getValue()), r, juce::Justification::centredTop, false);
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        if (! inner) return;
        auto k = slider.getBounds().toFloat();
        const float w = std::min (k.getWidth(), k.getHeight());
        g.setFont (sans (w > 200 ? 40.0f : w > 140 ? 26.0f : 18.0f, true)); g.setColour (C::text);
        g.drawText (fmt ((float) slider.getValue()).upToFirstOccurrenceOf (" ", false, false), k, juce::Justification::centred, false);
    }
};

//==============================================================================
class MainView : public juce::Component
{
public:
    static constexpr int W = TopSupernovaEditor::baseW, H = TopSupernovaEditor::baseH;
    const juce::Point<float> core { 500.0f, 192.0f };
    TopSupernovaProcessor& proc;
    juce::Image space;
    float clock = 0.0f, shownCore = -60.0f, shownOut = -60.0f;
    struct Wave { float r, a; };
    std::vector<Wave> waves;
    bool wasHot = false;
    Knob drive, lowCut, tone, highCut, out, mix;
    Pill gravity { "Gravedad" }, horizon { "Horizonte" }, autoB { "Auto" }, power { "Encendido" };
    BigBang bang;
    std::unique_ptr<APVTS::ButtonAttachment> gAtt, hAtt, aAtt, pAtt, bAtt;
    juce::ComboBox presets;
    const juce::Rectangle<float> styleR { 20, 486, 960, 104 };

    explicit MainView (TopSupernovaProcessor& p)
        : proc (p), space (makeSpace (W, H, { 500.0f, 192.0f })),
          drive (p.apvts, "drive", "Drive", C::ember, false, true, true, [] (float v) { return juce::String (v, 1); }),
          lowCut (p.apvts, "lowcut", "Corte bajo", C::cool, false, false, false, [] (float v) { return juce::String (juce::roundToInt (v)) + " Hz"; }),
          tone (p.apvts, "tone", "Tono", C::flare, true, false, false, [] (float v)
                { const int i = juce::roundToInt (v); return i == 0 ? juce::String ("Neutro") : (i < 0 ? "Oscuro " + juce::String (-i) : "Brillante " + juce::String (i)); }),
          highCut (p.apvts, "highcut", "Corte alto", C::rose, false, false, false, [] (float v)
                { return v >= 19900.0f ? juce::String ("Abierto") : juce::String (v / 1000.0f, 1) + " kHz"; }),
          out (p.apvts, "out", "Salida", C::cool, true, false, true, [] (float v) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; }),
          mix (p.apvts, "mix", "Mezcla", C::violet, false, false, true, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; })
    {
        for (auto* k : { &drive, &lowCut, &tone, &highCut, &out, &mix }) addAndMakeVisible (*k);
        drive.slider.setTooltip (U ("Cu\xc3\xa1nto empujas la se\xc3\xb1" "al hacia la saturaci\xc3\xb3n (como la entrada de un equipo anal\xc3\xb3gico). Tambi\xc3\xa9n sube el volumen: comp\xc3\xa9nsalo con Salida o Auto."));
        lowCut.slider.setTooltip (U ("Quita graves ANTES de saturar (20 Hz a 1 kHz) para que no se ensucie."));
        tone.slider.setTooltip (U ("Inclina el color ANTES de saturar: oscuro sube graves y baja agudos; brillante al rev\xc3\xa9s."));
        highCut.slider.setTooltip (U ("Quita agudos DESPU\xc3\x89S de saturar (1 a 20 kHz): 6 dB/oct, o 30 dB/oct con Horizonte."));
        out.slider.setTooltip (U ("Volumen de salida. Con Auto, el nivel se compensa solo y esta perilla queda como ajuste fino."));
        mix.slider.setTooltip (U ("Mezcla la se\xc3\xb1" "al original con la saturada (procesamiento en paralelo)."));
        gravity.acc = C::cool; horizon.acc = C::rose; autoB.acc = C::cool; power.acc = C::flare;
        gravity.setTooltip (U ("Gravedad: unos dB de graves justo en la frecuencia del Corte bajo, antes de saturar."));
        horizon.setTooltip (U ("Horizonte: el Corte alto pasa de 6 a 30 dB por octava."));
        autoB.setTooltip (U ("Auto: baja la salida a medida que subes el Drive para que el volumen quede parecido."));
        bang.setTooltip (U ("Big Bang: 20 dB m\xc3\xa1s de Drive. Para llevarlo al extremo."));
        gAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "gravity", gravity);
        hAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "horizon", horizon);
        aAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "auto", autoB);
        pAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "power", power);
        bAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "bigbang", bang);
        for (juce::Component* c : { (juce::Component*) &gravity, (juce::Component*) &horizon, (juce::Component*) &autoB, (juce::Component*) &power, (juce::Component*) &bang }) addAndMakeVisible (c);
        for (int i = 0; i < p.getNumPrograms(); ++i) presets.addItem (p.getProgramName (i), i + 1);
        presets.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
        presets.onChange = [this] { if (presets.getSelectedId() > 0) proc.setCurrentProgram (presets.getSelectedId() - 1); };
        addAndMakeVisible (presets);
        setSize (W, H);
    }

    int style() const { return (int) proc.apvts.getRawParameterValue ("style")->load(); }
    juce::Point<float> stylePos (int i) const { return { 180.0f + 160.0f * (float) i, styleR.getY() + 44.0f }; }

    void resized() override
    {
        presets.setBounds (380, 16, 240, 32);
        power.setBounds (862, 16, 118, 32);
        drive.setBounds (40, 78, 220, 262);
        bang.setBounds (118, 362, 64, 64);
        lowCut.setBounds (300, 328, 120, 128);
        tone.setBounds (440, 328, 120, 128);
        highCut.setBounds (580, 328, 120, 128);
        gravity.setBounds (305, 458, 110, 24);
        horizon.setBounds (585, 458, 110, 24);
        out.setBounds (770, 76, 160, 190);
        autoB.setBounds (800, 268, 100, 26);
        mix.setBounds (785, 306, 130, 164);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < sn::numStyles; ++i)
            if (e.position.getDistanceFrom (stylePos (i)) < 40.0f)
            {
                if (auto* q = proc.apvts.getParameter ("style")) q->setValueNotifyingHost (q->convertTo0to1 ((float) i));
                repaint(); return;
            }
    }

    void tick()
    {
        clock += 1.0f / 30.0f;
        bang.t = clock; bang.repaint();
        const float c = proc.coreDb.load(), o = proc.outDb.load();
        shownCore += (c - shownCore) * (c > shownCore ? 0.6f : 0.25f);
        shownOut += (o - shownOut) * 0.4f;
        // onda expansiva cada vez que el nucleo entra en saturacion
        const bool hot = shownCore > 0.0f;
        if (hot && ! wasHot) waves.push_back ({ 60.0f, 0.8f });
        wasHot = hot;
        for (auto& w : waves) { w.r += 7.0f; w.a *= 0.93f; }
        waves.erase (std::remove_if (waves.begin(), waves.end(), [] (const Wave& w) { return w.a < 0.02f; }), waves.end());
        if (presets.getSelectedId() != proc.getCurrentProgram() + 1) presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.drawImageAt (space, 0, 0);
        paintHeader (g);
        glass (g, { 20, 70, 260, 404 });
        glass (g, { 290, 322, 420, 164 });
        glass (g, { 720, 70, 260, 404 });
        paintCore (g);
        paintStyles (g);
        g.setFont (sans (13.0f, true)); g.setColour (proc.apvts.getRawParameterValue ("bigbang")->load() > 0.5f ? C::flare : C::dim);
        g.drawText ("Big Bang", 100, 428, 100, 16, juce::Justification::centred);
        g.setFont (sans (11.0f)); g.setColour (C::faint);
        g.drawText ("+20 dB de Drive", 90, 444, 120, 14, juce::Justification::centred);
        if (proc.apvts.getRawParameterValue ("auto")->load() > 0.5f)
        {
            g.setColour (C::cool.interpolatedWith (C::text, 0.4f)); g.setFont (sans (11.5f));
            g.drawText ("Auto " + juce::String (proc.autoDb.load(), 1) + " dB", 770, 294, 160, 12, juce::Justification::centred);
        }
    }

    void paintHeader (juce::Graphics& g)
    {
        const juce::Point<float> lc (44, 34);
        glow (g, lc, 26, C::ember, 0.45f);
        juce::Path burst;
        for (int i = 0; i < 16; ++i)
        {
            const float a = (float) i / 16.0f * k2Pi + clock * 0.3f, rr = i % 2 == 0 ? 16.0f : 6.0f;
            const juce::Point<float> p (lc.x + std::cos (a) * rr, lc.y + std::sin (a) * rr);
            if (i == 0) burst.startNewSubPath (p); else burst.lineTo (p);
        }
        burst.closeSubPath();
        g.setGradientFill (juce::ColourGradient (juce::Colours::white, lc.x, lc.y, C::ember, lc.x + 16, lc.y, true)); g.fillPath (burst);
        auto f = sans (24.0f, true); f.setExtraKerningFactor (0.05f);
        g.setFont (f); g.setColour (C::text); g.drawText ("Top Supernova", 70, 14, 260, 28, juce::Justification::left);
        g.setFont (sans (12.0f)); g.setColour (C::dim); g.drawText (U ("Saturaci\xc3\xb3n \xe2\x80\xa2 Dj Pava Hm Music"), 71, 40, 240, 16, juce::Justification::left);
    }

    // Nucleo: la estrella crece y se calienta con lo que entra a la saturacion. El arco marca los dB
    // por encima o por debajo del punto donde empieza a saturar.
    void paintCore (juce::Graphics& g)
    {
        const float L = shownCore, t = juce::jlimit (0.0f, 1.0f, (L + 24.0f) / 36.0f);
        const bool on = proc.apvts.getRawParameterValue ("power")->load() > 0.5f;
        const auto col = heat (on ? t : 0.0f);
        // arco de escala
        const float R = 106.0f, a0 = -kPi * 0.78f, a1 = kPi * 0.78f;
        auto angOf = [&] (float db) { return a0 + (a1 - a0) * juce::jlimit (0.0f, 1.0f, (db + 24.0f) / 36.0f); };
        juce::Path arc; arc.addCentredArc (core.x, core.y, R, R, 0, a0, a1, true);
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.strokePath (arc, juce::PathStrokeType (3.0f));
        juce::Path hotArc; hotArc.addCentredArc (core.x, core.y, R, R, 0, angOf (0.0f), a1, true);
        g.setColour (C::rose.withAlpha (0.45f)); g.strokePath (hotArc, juce::PathStrokeType (3.0f));
        for (int db : { -24, -18, -12, -6, 0, 6, 12 })
        {
            const float a = angOf ((float) db);
            const juce::Point<float> p0 (core.x + std::sin (a) * (R - 6), core.y - std::cos (a) * (R - 6)), p1 (core.x + std::sin (a) * (R + 6), core.y - std::cos (a) * (R + 6));
            g.setColour (db >= 0 ? C::rose : C::dim); g.drawLine ({ p0, p1 }, 1.2f);
            const juce::Point<float> lp (core.x + std::sin (a) * (R + 17), core.y - std::cos (a) * (R + 17));
            g.setFont (sans (11.0f)); g.drawText ((db > 0 ? "+" : "") + juce::String (db), juce::Rectangle<float> (lp.x - 16, lp.y - 7, 32, 14), juce::Justification::centred, false);
        }
        if (on)
        {
            const float ma = angOf (L);
            const juce::Point<float> mp (core.x + std::sin (ma) * R, core.y - std::cos (ma) * R);
            glow (g, mp, 14.0f, col, 0.9f);
            g.setColour (juce::Colours::white); g.fillEllipse (mp.x - 3.5f, mp.y - 3.5f, 7, 7);
        }
        // ondas expansivas
        for (auto& w : waves) { g.setColour (C::ember.withAlpha (w.a * 0.6f)); g.drawEllipse (core.x - w.r, core.y - w.r, 2 * w.r, 2 * w.r, 2.0f); }
        // corona
        const float rc = 20.0f + 24.0f * t;
        glow (g, core, rc * 3.2f, col, 0.30f + 0.35f * t);
        for (int i = 0; i < 36; ++i)
        {
            const float a = (float) i / 36.0f * k2Pi + clock * 0.05f;
            const float n = vnoise ((float) i * 0.7f, clock * 1.6f, 11);
            const float len = rc * (0.35f + (0.4f + 1.6f * t) * n);
            const juce::Point<float> p0 (core.x + std::cos (a) * rc * 0.9f, core.y + std::sin (a) * rc * 0.9f), p1 (core.x + std::cos (a) * (rc + len), core.y + std::sin (a) * (rc + len));
            g.setGradientFill (juce::ColourGradient (col.withAlpha (0.8f), p0.x, p0.y, col.withAlpha (0.0f), p1.x, p1.y, false));
            g.drawLine ({ p0, p1 }, 2.0f);
        }
        // superficie con granulado que hierve
        g.setGradientFill (juce::ColourGradient (juce::Colours::white, core.x - rc * 0.3f, core.y - rc * 0.3f, col, core.x + rc, core.y + rc, true));
        g.fillEllipse (core.x - rc, core.y - rc, 2 * rc, 2 * rc);
        for (int i = 0; i < 14; ++i)
        {
            const float a = hashf (i, 1, 5) * k2Pi + clock * (0.2f + hashf (i, 2, 5)), d = rc * 0.75f * hashf (i, 3, 5);
            const float s = rc * (0.18f + 0.12f * hashf (i, 4, 5));
            g.setColour (col.darker (0.3f).withAlpha (0.25f));
            g.fillEllipse (core.x + std::cos (a) * d - s, core.y + std::sin (a) * d - s, 2 * s, 2 * s);
        }
        // lectura
        g.setFont (sans (13.0f, true));
        const juce::String txt = ! on ? "Apagado" : L > 0.5f ? U ("Saturando +") + juce::String (L, 1) + " dB" : L > -60.0f ? juce::String (L, 1) + " dB" : U ("Esperando se\xc3\xb1" "al");
        g.setColour (L > 0.5f && on ? C::flare : C::dim);
        g.drawText (txt, juce::Rectangle<float> (core.x - 90, core.y + R + 6, 180, 18), juce::Justification::centred, false);
    }

    void paintBody (juce::Graphics& g, int i, juce::Point<float> c, bool sel)
    {
        const float R = 22.0f;
        if (sel) glow (g, c, 54.0f, C::flare, 0.35f);
        switch (i)
        {
            case 0:   // Luna: crateres y terminador
            {
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe8e4ee), c.x - R * 0.4f, c.y - R * 0.4f, juce::Colour (0xff6d6878), c.x + R, c.y + R, true));
                g.fillEllipse (c.x - R, c.y - R, 2 * R, 2 * R);
                for (int k = 0; k < 5; ++k)
                {
                    const float a = hashf (k, 7, 1) * k2Pi, d = R * 0.6f * hashf (k, 8, 1), s = R * (0.12f + 0.12f * hashf (k, 9, 1));
                    g.setColour (juce::Colour (0x40302838)); g.fillEllipse (c.x + std::cos (a) * d - s, c.y + std::sin (a) * d - s, 2 * s, 2 * s);
                }
                juce::Path sh; sh.addEllipse (c.x - R, c.y - R, 2 * R, 2 * R);
                g.saveState(); g.reduceClipRegion (sh);
                g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, c.x - R * 0.2f, c.y, juce::Colour (0xb0000000), c.x + R, c.y, false));
                g.fillRect (c.x - R, c.y - R, 2 * R, 2 * R);
                g.restoreState();
                break;
            }
            case 1:   // Cometa: nucleo brillante con cola
            {
                juce::Path tail;
                tail.startNewSubPath (c.x + 6, c.y - 8); tail.quadraticTo (c.x - 30, c.y - 2, c.x - 62, c.y + 18);
                tail.quadraticTo (c.x - 28, c.y + 8, c.x + 6, c.y + 8); tail.closeSubPath();
                g.setGradientFill (juce::ColourGradient (C::cool.withAlpha (0.85f), c.x, c.y, C::cool.withAlpha (0.0f), c.x - 62, c.y + 18, false));
                g.fillPath (tail);
                glow (g, c, 20.0f, C::cool, 0.8f);
                g.setColour (juce::Colours::white); g.fillEllipse (c.x - 7, c.y - 7, 14, 14);
                break;
            }
            case 2:   // Saturno: bandas y anillo
            {
                const float rx = R * 1.75f, ry = R * 0.48f;
                juce::Path back; back.addCentredArc (c.x, c.y, rx, ry, -0.25f, kPi * 0.5f, kPi * 1.5f, true);
                g.setColour (juce::Colour (0xffd9b98a).withAlpha (0.7f)); g.strokePath (back, juce::PathStrokeType (3.0f));
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff1d3a0), c.x - R * 0.4f, c.y - R * 0.4f, juce::Colour (0xff8a5a32), c.x + R, c.y + R, true));
                g.fillEllipse (c.x - R, c.y - R, 2 * R, 2 * R);
                juce::Path sh; sh.addEllipse (c.x - R, c.y - R, 2 * R, 2 * R);
                g.saveState(); g.reduceClipRegion (sh);
                for (int k = -2; k <= 2; ++k) { g.setColour (juce::Colour (0x30603818)); g.fillRect (c.x - R, c.y + (float) k * R * 0.32f - 2.0f, 2 * R, 4.0f); }
                g.restoreState();
                juce::Path front; front.addCentredArc (c.x, c.y, rx, ry, -0.25f, -kPi * 0.5f, kPi * 0.5f, true);
                g.setColour (juce::Colour (0xffeed7aa)); g.strokePath (front, juce::PathStrokeType (3.0f));
                break;
            }
            case 3:   // Pulsar: estrella de neutrones con dos haces que giran
            {
                const float a = clock * 2.2f;
                for (int s = 0; s < 2; ++s)
                {
                    const float aa = a + (float) s * kPi;
                    juce::Path beam;
                    beam.startNewSubPath (c);
                    beam.lineTo (c.x + std::cos (aa - 0.12f) * 58, c.y + std::sin (aa - 0.12f) * 58);
                    beam.lineTo (c.x + std::cos (aa + 0.12f) * 58, c.y + std::sin (aa + 0.12f) * 58);
                    beam.closeSubPath();
                    g.setGradientFill (juce::ColourGradient (C::violet.withAlpha (0.8f), c.x, c.y, C::violet.withAlpha (0.0f), c.x + std::cos (aa) * 58, c.y + std::sin (aa) * 58, false));
                    g.fillPath (beam);
                }
                glow (g, c, 22.0f, C::violet, 0.9f);
                g.setColour (juce::Colours::white); g.fillEllipse (c.x - 6, c.y - 6, 12, 12);
                break;
            }
            default:  // Quasar: disco de acrecion y chorros
            {
                for (int s = -1; s <= 1; s += 2)
                {
                    juce::Path jet;
                    jet.startNewSubPath (c.x - 3, c.y); jet.lineTo (c.x, c.y + (float) s * 52); jet.lineTo (c.x + 3, c.y); jet.closeSubPath();
                    g.setGradientFill (juce::ColourGradient (C::cool.withAlpha (0.9f), c.x, c.y, C::cool.withAlpha (0.0f), c.x, c.y + (float) s * 52, false));
                    g.fillPath (jet);
                }
                g.setGradientFill (juce::ColourGradient (C::flare, c.x, c.y, C::rose.withAlpha (0.0f), c.x + 34, c.y, true));
                g.fillEllipse (c.x - 34, c.y - 8, 68, 16);
                glow (g, c, 18.0f, juce::Colours::white, 0.9f);
                g.setColour (juce::Colours::white); g.fillEllipse (c.x - 5, c.y - 5, 10, 10);
                break;
            }
        }
    }

    void paintStyles (juce::Graphics& g)
    {
        glass (g, styleR);
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText ("Estilo", styleR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (10).withHeight (18), juce::Justification::left);
        // orbita que une los astros
        juce::Path orbit; orbit.startNewSubPath (stylePos (0).x - 60, stylePos (0).y + 4);
        orbit.cubicTo (stylePos (1).x, stylePos (0).y - 10, stylePos (3).x, stylePos (0).y + 18, stylePos (4).x + 60, stylePos (0).y + 4);
        g.setColour (C::flare.withAlpha (0.18f)); g.strokePath (orbit, juce::PathStrokeType (1.2f));
        static const char* desc[] { "tubo suave", "graves y aire", "germanio", "triodo (pares)", "pentodo (impares)" };
        const int sel = style();
        for (int i = 0; i < sn::numStyles; ++i)
        {
            const auto c = stylePos (i);
            paintBody (g, i, c, i == sel);
            g.setFont (sans (14.0f, i == sel)); g.setColour (i == sel ? C::flare : C::text.withAlpha (0.8f));
            g.drawText (TopSupernovaProcessor::styleNames()[i], juce::Rectangle<float> (c.x - 70, c.y + 28, 140, 18), juce::Justification::centred, false);
            g.setFont (sans (11.0f)); g.setColour (C::dim);
            g.drawText (U (desc[i]), juce::Rectangle<float> (c.x - 70, c.y + 44, 140, 14), juce::Justification::centred, false);
        }
    }
};
} // namespace snui

//==============================================================================
TopSupernovaEditor::TopSupernovaEditor (TopSupernovaProcessor& p) : juce::AudioProcessorEditor (p)
{
    setLookAndFeel (&lnf);
    view = std::make_unique<snui::MainView> (p);
    addAndMakeVisible (*view);
    setResizable (true, true);
    setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 3 / 2, baseH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);
    startTimerHz (30);
}
TopSupernovaEditor::~TopSupernovaEditor() { stopTimer(); setLookAndFeel (nullptr); }
void TopSupernovaEditor::tickNow() { view->tick(); }
void TopSupernovaEditor::paint (juce::Graphics& g) { g.fillAll (snui::C::voidc); }
void TopSupernovaEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    view->setTransform (juce::AffineTransform::scale (s));
    view->setBounds (0, 0, baseW, baseH);
}
