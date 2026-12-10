#include "TopTune2Editor.h"
#include <array>

namespace tt2ui
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi, k2Pi = juce::MathConstants<float>::twoPi;

namespace C
{
    const juce::Colour voidc { 0xff03020a }, deep { 0xff0d0a24 }, edge { 0xff2e2a66 },
                       text { 0xffeef0ff }, dim { 0xff9093bd }, faint { 0xff4a4c7a },
                       plasma { 0xff3ff0ff }, violet { 0xffa27bff }, rose { 0xffff5fd2 }, gold { 0xffffcf6b };
}
static juce::Font sans (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
static juce::Font wide (float h, float k = 0.14f, bool bold = true) { auto f = sans (h, bold); f.setExtraKerningFactor (k); return f; }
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
    g.setGradientFill (juce::ColourGradient (C::deep.brighter (0.2f).withAlpha (0.74f), r.getX(), r.getY(), C::deep.withAlpha (0.86f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0x66b8a8ff), r.getX(), r.getY(), juce::Colour (0x1050e8ff), r.getRight(), r.getBottom(), false));
    g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
}
static const char* noteName (int pc) { static const char* n[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return n[((pc % 12) + 12) % 12]; }

//==============================================================================
// Fondo: espacio violeta y turquesa, y un pozo de gravedad (rejilla que se hunde en el portal)
static juce::Image makeSpace (int W, int H, juce::Point<float> c, float R)
{
    const int w = W / 4, h = H / 4;
    juce::Image neb (juce::Image::RGB, w, h, true);
    {
        juce::Image::BitmapData bd (neb, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const float u = (float) x / (float) w, v = (float) y / (float) h;
                const float q = fbm (u * 2.6f, v * 2.0f, 5);
                const float n = fbm (u * 3.0f + 2.0f * q, v * 2.4f + 1.6f * q, 17);
                const float n2 = fbm (u * 4.4f + 9.0f, v * 3.6f + 2.4f * q, 41);
                const float dx = (float) x * 4.0f - c.x, dy = (float) y * 4.0f - c.y, d = std::sqrt (dx * dx + dy * dy) / R;
                const float halo = std::exp (-sq (d - 1.05f) / 0.10f);
                const float left = std::exp (-(sq (u - 0.10f) / 0.06f + sq (v - 0.75f) / 0.20f));
                const float right = std::exp (-(sq (u - 0.92f) / 0.05f + sq (v - 0.22f) / 0.16f));
                const float a = juce::jlimit (0.0f, 1.0f, (n - 0.38f) * 2.4f) * (left + 0.65f * halo);
                const float b = juce::jlimit (0.0f, 1.0f, (n2 - 0.40f) * 2.6f) * (right + 0.45f * halo);
                const float r = 3 + a * 120 + b * 20, gg = 2 + a * 30 + b * 120, bb = 10 + a * 170 + b * 150;
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r * 0.62f), (juce::uint8) juce::jmin (255.0f, gg * 0.62f), (juce::uint8) juce::jmin (255.0f, bb * 0.62f)));
            }
    }
    juce::Image img (juce::Image::RGB, W, H, true);
    juce::Graphics g (img);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
    juce::Random rnd (2026120922);
    for (int i = 0; i < 1300; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
        const float m = std::pow (rnd.nextFloat(), 3.2f), s = 0.5f + m * 1.6f, tint = rnd.nextFloat();
        const auto col = tint < 0.2f ? juce::Colour (0xffbff6ff) : tint < 0.45f ? juce::Colour (0xffdcc8ff) : juce::Colours::white;
        g.setColour (col.withAlpha (0.2f + 0.8f * m)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    // pozo de gravedad: anillos en perspectiva que se cierran hacia el centro y lineas radiales curvadas
    for (int i = 0; i < 16; ++i)
    {
        const float f = (float) i / 15.0f, rr = R * (2.2f - 1.15f * std::pow (f, 0.55f));
        const float squash = 0.42f + 0.58f * f, yo = (1.0f - f) * R * 0.30f;
        g.setColour (juce::Colour (0xff7b6cff).withAlpha (0.05f + 0.07f * f));
        g.drawEllipse (c.x - rr, c.y + yo - rr * squash, 2 * rr, 2 * rr * squash, 1.0f);
    }
    for (int i = 0; i < 36; ++i)
    {
        const float a = (float) i / 36.0f * k2Pi;
        juce::Path p;
        for (int k = 0; k <= 24; ++k)
        {
            const float f = (float) k / 24.0f, rr = R * (2.2f - 1.15f * std::pow (f, 0.55f));
            const float squash = 0.42f + 0.58f * f, yo = (1.0f - f) * R * 0.30f, tw = a + 0.35f * f;
            const juce::Point<float> pt (c.x + std::cos (tw) * rr, c.y + yo + std::sin (tw) * rr * squash);
            if (k == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        g.setColour (juce::Colour (0xff6fdcff).withAlpha (0.045f));
        g.strokePath (p, juce::PathStrokeType (0.8f));
    }
    // borde del portal: aro de plasma
    for (int i = 0; i < 4; ++i)
    {
        const float rr = R + 2.0f + (float) i * 3.0f;
        g.setColour ((i % 2 ? C::violet : C::plasma).withAlpha (0.16f - 0.03f * (float) i));
        g.drawEllipse (c.x - rr, c.y - rr, 2 * rr, 2 * rr, 2.2f);
    }
    // tunel: anillos hacia el fondo, del violeta al turquesa, con el nucleo oscuro
    for (int i = 0; i < 26; ++i)
    {
        const float f = (float) i / 25.0f, rr = R * (1.0f - 0.74f * std::pow (f, 0.7f));
        const float ox = std::sin (f * 3.0f) * 6.0f * f, oy = std::cos (f * 2.3f) * 5.0f * f;
        g.setColour (C::violet.interpolatedWith (C::plasma, f).withAlpha (0.10f + 0.10f * f));
        g.drawEllipse (c.x + ox - rr, c.y + oy - rr, 2 * rr, 2 * rr, 1.2f);
    }
    const float core = R * 0.28f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff000000), c.x, c.y, juce::Colour (0x0003020a), c.x + core * 1.6f, c.y, true));
    g.fillEllipse (c.x - core * 1.6f, c.y - core * 1.6f, core * 3.2f, core * 3.2f);
    return img;
}

//==============================================================================
LnF::LnF()
{
    setColour (juce::ComboBox::backgroundColourId, C::deep);
    setColour (juce::ComboBox::textColourId, C::text);
    setColour (juce::ComboBox::outlineColourId, C::edge);
    setColour (juce::ComboBox::arrowColourId, C::plasma);
    setColour (juce::PopupMenu::backgroundColourId, C::deep);
    setColour (juce::PopupMenu::textColourId, C::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C::violet.withAlpha (0.3f));
    setColour (juce::PopupMenu::highlightedTextColourId, C::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf00d0a24));
    setColour (juce::TooltipWindow::textColourId, C::text);
    setColour (juce::TooltipWindow::outlineColourId, C::edge);
    setColour (juce::BubbleComponent::backgroundColourId, C::deep);
    setColour (juce::BubbleComponent::outlineColourId, C::edge);
    setColour (juce::Slider::textBoxTextColourId, C::text);
}

// Perilla "horizonte de sucesos": un disco negro con un anillo de acrecion que se enciende
// y un pequeno astro que orbita hasta el valor
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float R = (float) std::min (w, h) * 0.5f - 6.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const bool bip = (bool) s.getProperties()["bipolar"];
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float ang = a0 + pos * (a1 - a0), from = bip ? (a0 + a1) * 0.5f : a0;
    const float tr = R - 4.0f, small = R < 40.0f ? 1.0f : 0.0f;
    // marcas de escala
    for (int i = 0; i <= 30; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 30.0f, big = (i % 5 == 0) ? 1.0f : 0.0f;
        const float r0 = tr + 3.0f, r1 = tr + (big > 0 ? 7.0f : 5.0f);
        g.setColour (juce::Colours::white.withAlpha (big > 0 ? 0.30f : 0.12f));
        g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0, cx + std::sin (a) * r1, cy - std::cos (a) * r1, 1.0f);
    }
    // anillo de acrecion
    juce::Path bg; bg.addCentredArc (cx, cy, tr, tr, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.strokePath (bg, juce::PathStrokeType (small > 0 ? 4.0f : 6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs (ang - from) > 0.005f)
    {
        juce::Path arc; arc.addCentredArc (cx, cy, tr, tr, 0, std::min (from, ang), std::max (from, ang), true);
        g.setColour (col.withAlpha (0.18f)); g.strokePath (arc, juce::PathStrokeType (small > 0 ? 10.0f : 16.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (col); g.strokePath (arc, juce::PathStrokeType (small > 0 ? 2.5f : 3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // disco negro con borde de luz (lente gravitacional)
    const float rb = R * 0.70f;
    glow (g, { cx, cy }, rb * 1.35f, col, 0.22f);
    g.setColour (juce::Colour (0xff020108)); g.fillEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    juce::ColourGradient rim (col.withAlpha (0.65f), cx - rb, cy - rb, C::violet.withAlpha (0.25f), cx + rb, cy + rb, false);
    g.setGradientFill (rim); g.drawEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb, 1.6f);
    // astro en orbita
    const juce::Point<float> head (cx + std::sin (ang) * tr, cy - std::cos (ang) * tr);
    glow (g, head, small > 0 ? 9.0f : 14.0f, col, 0.85f);
    g.setColour (juce::Colours::white); g.fillEllipse (head.x - (small > 0 ? 2.2f : 3.2f), head.y - (small > 0 ? 2.2f : 3.2f), small > 0 ? 4.4f : 6.4f, small > 0 ? 4.4f : 6.4f);
}

void LnF::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    const auto col = s.findColour (juce::Slider::trackColourId);
    const float cy = (float) y + (float) h * 0.5f, l = (float) x + 8, r = (float) (x + w) - 8, mid = (l + r) * 0.5f;
    g.setColour (juce::Colours::white.withAlpha (0.09f)); g.fillRoundedRectangle (l, cy - 1.5f, r - l, 3, 1.5f);
    g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillRect (mid - 0.5f, cy - 6, 1.0f, 12.0f);
    const float x0 = std::min (mid, pos), x1 = std::max (mid, pos);
    g.setColour (col.withAlpha (0.25f)); g.fillRoundedRectangle (x0, cy - 4, x1 - x0, 8, 4);
    g.setColour (col); g.fillRoundedRectangle (x0, cy - 1.5f, x1 - x0, 3, 1.5f);
    glow (g, { pos, cy }, 14.0f, col, 0.55f);
    g.setColour (juce::Colours::white); g.fillEllipse (pos - 5, cy - 5, 10, 10);
}

void LnF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (b.isMouseOver (true) ? C::violet : C::edge.brighter (0.3f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    juce::Path tri; const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (C::plasma); g.fillPath (tri);
}
void LnF::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (14, 0, b.getWidth() - 36, b.getHeight()); l.setFont (getComboBoxFont (b)); }
juce::Font LnF::getComboBoxFont (juce::ComboBox&) { return sans (14.0f); }
juce::Font LnF::getPopupMenuFont() { return sans (14.0f); }
void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h) { g.fillAll (C::deep); g.setColour (C::edge); g.drawRect (0, 0, w, h); }

//==============================================================================
// Boton de texto redondeado (escala, estabilizador, Directo...)
struct Pill : juce::Button
{
    juce::Colour acc = C::plasma; bool on = false; float fontH = 13.0f;
    Pill (const juce::String& t) : juce::Button (t) {}
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float rad = r.getHeight() * 0.5f;
        const bool lit = on || getToggleState();
        if (lit) glow (g, r.getCentre(), r.getWidth() * 0.6f, acc, 0.16f);
        g.setColour (juce::Colours::black.withAlpha (down ? 0.6f : 0.42f)); g.fillRoundedRectangle (r, rad);
        g.setColour (lit ? acc : C::edge.brighter (over ? 0.6f : 0.25f)); g.drawRoundedRectangle (r, rad, lit ? 1.5f : 1.0f);
        g.setColour (lit ? acc.interpolatedWith (juce::Colours::white, 0.35f) : (over ? C::text : C::dim));
        g.setFont (sans (fontH, lit)); g.drawFittedText (getButtonText(), getLocalBounds().reduced (4, 0), juce::Justification::centred, 1);
    }
};

// Perilla con titulo y valor debajo
struct Knob : juce::Component
{
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String title; std::function<juce::String (float)> fmt; juce::Colour col;
    Knob (APVTS& st, const juce::String& id, juce::String t, juce::Colour c, bool bipolar, std::function<juce::String (float)> f)
        : title (std::move (t)), fmt (std::move (f)), col (c)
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
    // el valor tambien dentro del disco negro (encima de la perilla)
    void paintOverChildren (juce::Graphics& g) override
    {
        auto k = slider.getBounds().toFloat();
        if (k.getWidth() < 70.0f) return;
        const bool big = k.getWidth() > 120.0f;
        const auto v = fmt ((float) slider.getValue());
        g.setFont (sans (big ? 34.0f : 17.0f, true)); g.setColour (C::text);
        g.drawText (v.upToFirstOccurrenceOf (" ", false, false), k.withTrimmedBottom (big ? 18.0f : 0.0f), juce::Justification::centred, false);
        if (big) { g.setFont (sans (14.0f)); g.setColour (col); g.drawText (v.fromFirstOccurrenceOf (" ", false, false), k.withTrimmedTop (44.0f), juce::Justification::centred, false); }
    }
};

//==============================================================================
class MainView : public juce::Component, public juce::SettableTooltipClient
{
public:
    static constexpr int W = TopTune2Editor::baseW, H = TopTune2Editor::baseH;
    const juce::Point<float> pc { 500.0f, 294.0f };
    static constexpr float R = 206.0f, ringR = 188.0f, cometR = 136.0f, coreR = 60.0f;

    TopTune2Processor& proc;
    juce::Image space;
    float clock = 0.0f;
    Knob speed, amount, sustain, dblMix, dblWidth;
    juce::Slider ref;
    std::unique_ptr<APVTS::SliderAttachment> refAtt;
    juce::OwnedArray<Pill> keys, scales, stabs;
    Pill direct { "Directo" }, power { "Encendido" };
    std::unique_ptr<APVTS::ButtonAttachment> directAtt, powerAtt;
    juce::ComboBox presets;
    struct Spark { float r, a, sp, s, hue; };
    std::vector<Spark> sparks;
    std::vector<juce::Point<float>> trail;
    float shownIn = 0.0f, shownOut = 0.0f, corrShown = 0.0f, targetGlow = 0.0f;
    int lastTarget = -1;

    explicit MainView (TopTune2Processor& p)
        : proc (p), space (makeSpace (W, H, { 500.0f, 294.0f }, R)),
          speed (p.apvts, "speed", "Velocidad", C::plasma, false, [] (float v) { return juce::String (v, v < 10.0f ? 1 : 0) + " ms"; }),
          amount (p.apvts, "amount", "Cantidad", C::violet, false, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; }),
          sustain (p.apvts, "sustain", U ("Sost\xc3\xa9n"), C::rose, true, [] (float v) { const int i = juce::roundToInt (v); return (i > 0 ? "+" : "") + juce::String (i); }),
          dblMix (p.apvts, "dbl_mix", "Mezcla", C::violet, false, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; }),
          dblWidth (p.apvts, "dbl_width", "Ancho", C::plasma, false, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; })
    {
        for (auto* k : { &speed, &amount, &sustain, &dblMix, &dblWidth }) addAndMakeVisible (*k);
        speed.slider.setTooltip (U ("Qu\xc3\xa9 tan r\xc3\xa1pido llega a la nota: 0 = instant\xc3\xa1neo, valores bajo cero cambian de nota antes de tiempo (efecto rob\xc3\xb3tico)."));
        amount.slider.setTooltip (U ("Cu\xc3\xa1nto se corrige: 50 % deja la mitad de la desafinaci\xc3\xb3n."));
        sustain.slider.setTooltip (U ("Notas largas: hacia la izquierda la correcci\xc3\xb3n se relaja y vuelve el vibrato; hacia la derecha se vuelve m\xc3\xa1s firme."));
        dblMix.slider.setTooltip (U ("Doble: dos copias levemente desafinadas a los lados. 50 % = voz y copias a volumen completo."));
        dblWidth.slider.setTooltip (U ("Qu\xc3\xa9 tan abiertas quedan las copias del Doble."));

        ref.setSliderStyle (juce::Slider::LinearHorizontal);
        ref.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        ref.setColour (juce::Slider::trackColourId, C::gold);
        refAtt = std::make_unique<APVTS::SliderAttachment> (p.apvts, "ref", ref);
        ref.setDoubleClickReturnValue (true, 440.0);
        ref.onValueChange = [this] { repaint (leftR.toNearestInt()); };
        ref.setTooltip (U ("Afinaci\xc3\xb3n de referencia del La (A4)."));
        addAndMakeVisible (ref);

        for (int i = 0; i < 12; ++i)
        {
            auto* b = keys.add (new Pill (noteName (i)));
            b->acc = C::gold; b->fontH = 12.5f;
            b->onClick = [this, i] { setChoice ("key", i); };
            b->setTooltip ("Tonalidad");
            addAndMakeVisible (b);
        }
        for (int i = 0; i < 4; ++i)
        {
            auto* b = scales.add (new Pill (TopTune2Processor::scaleNames()[i]));
            b->acc = C::plasma; b->fontH = 12.5f;
            b->onClick = [this, i] { setChoice ("scale", i); };
            addAndMakeVisible (b);
        }
        for (int i = 0; i < 4; ++i)
        {
            auto* b = stabs.add (new Pill (TopTune2Processor::stabNames()[i]));
            b->acc = C::rose; b->fontH = 12.5f;
            b->onClick = [this, i] { setChoice ("stab", i); };
            b->setTooltip (U ("Estabilizador: las notas de paso m\xc3\xa1s cortas que 40 / 80 / 200 ms quedan naturales (agrega 200 ms de latencia)."));
            addAndMakeVisible (b);
        }
        direct.setClickingTogglesState (true); direct.acc = C::gold;
        direct.setTooltip (U ("Directo: latencia de 7.5 ms para grabar o cantar en vivo (la correcci\xc3\xb3n llega un poco m\xc3\xa1s tarde)."));
        power.setClickingTogglesState (true); power.acc = C::plasma;
        directAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "direct", direct);
        powerAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "power", power);
        addAndMakeVisible (direct); addAndMakeVisible (power);

        for (int i = 0; i < p.getNumPrograms(); ++i) presets.addItem (p.getProgramName (i), i + 1);
        presets.setTextWhenNothingSelected ("Presets");
        presets.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
        presets.onChange = [this] { if (presets.getSelectedId() > 0) proc.setCurrentProgram (presets.getSelectedId() - 1); };
        addAndMakeVisible (presets);

        juce::Random rnd (99);
        for (int i = 0; i < 150; ++i)
            sparks.push_back ({ coreR + std::pow (rnd.nextFloat(), 0.8f) * (R - coreR - 8.0f), rnd.nextFloat() * k2Pi, 0.2f + rnd.nextFloat() * 0.8f, 0.6f + rnd.nextFloat() * 1.4f, rnd.nextFloat() });
        setTooltip (U ("Toca una estrella del anillo para quitar o agregar esa nota (escala Personalizada)."));
        setSize (W, H);
    }

    void setChoice (const char* id, int v)
    {
        if (auto* q = proc.apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 ((float) v));
        repaint();
    }
    int choice (const char* id) const { return (int) proc.apvts.getRawParameterValue (id)->load(); }

    // zonas
    const juce::Rectangle<float> leftR { 20, 74, 238, 428 }, rightR { 742, 74, 238, 428 }, trailR { 20, 520, 702, 104 }, dblR { 742, 520, 238, 104 };

    void resized() override
    {
        presets.setBounds (380, 16, 240, 32);
        direct.setBounds (742, 16, 110, 32);
        power.setBounds (862, 16, 118, 32);
        for (int i = 0; i < 12; ++i) keys[i]->setBounds (34 + (i % 6) * 36, 112 + (i / 6) * 32, 34, 28);
        for (int i = 0; i < 4; ++i) scales[i]->setBounds (34 + (i % 2) * 108, 214 + (i / 2) * 34, 104, 30);
        ref.setBounds (30, 326, 218, 26);
        for (int i = 0; i < 4; ++i) stabs[i]->setBounds (34 + (i % 2) * 108, 412 + (i / 2) * 34, 104, 30);
        speed.setBounds (771, 84, 180, 222);
        amount.setBounds (752, 318, 110, 150);
        sustain.setBounds (860, 318, 110, 150);
        dblMix.setBounds (812, 524, 80, 100);
        dblWidth.setBounds (894, 524, 80, 100);
    }

    juce::Point<float> onRing (float pcF, float r) const
    {
        const float a = -kPi * 0.5f + pcF * (kPi / 6.0f);
        return { pc.x + std::cos (a) * r, pc.y + std::sin (a) * r };
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        const auto p = e.position;
        for (int i = 0; i < 12; ++i)
            if (p.getDistanceFrom (onRing ((float) i, ringR)) < 18.0f) { proc.toggleNote (i); repaint(); return; }
    }

    void tick()
    {
        clock += 1.0f / 30.0f;
        auto& m = proc.meters();
        const bool v = m.voiced.load();
        const float in = m.inMidi.load(), out = m.outMidi.load();
        if (v && in > 0.0f)
        {
            shownIn = shownIn <= 0.0f ? in : shownIn + (in - shownIn) * 0.6f;
            shownOut = shownOut <= 0.0f ? out : shownOut + (out - shownOut) * 0.6f;
            trail.push_back (onRing (std::fmod (shownIn, 12.0f), cometR));
        }
        else if (! trail.empty()) trail.erase (trail.begin());
        while (trail.size() > 14) trail.erase (trail.begin());
        corrShown += (((v && in > 0.0f) ? out - in : 0.0f) - corrShown) * 0.5f;
        const int tg = (int) m.target.load();
        if (tg != lastTarget && tg >= 0) targetGlow = 1.0f;
        lastTarget = tg; targetGlow *= 0.9f;
        for (int i = 0; i < 12; ++i) keys[i]->on = choice ("key") == i;
        for (int i = 0; i < 4; ++i) { scales[i]->on = choice ("scale") == i; stabs[i]->on = choice ("stab") == i; }
        if (presets.getSelectedId() != proc.getCurrentProgram() + 1) presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.drawImageAt (space, 0, 0);
        paintHeader (g);
        paintPortal (g);
        paintLeft (g);
        paintRight (g);
        paintTrail (g);
        glass (g, dblR);
        g.setFont (sans (14.0f, true)); g.setColour (C::text); g.drawText ("Doble", dblR.toNearestInt().withTrimmedTop (10).withHeight (18).withTrimmedLeft (14), juce::Justification::left);
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawFittedText ("dos copias\nque flotan\na los lados", dblR.toNearestInt().withTrimmedTop (34).withTrimmedLeft (14).withWidth (64).withHeight (48), juce::Justification::topLeft, 3);
    }

    void paintHeader (juce::Graphics& g)
    {
        // logo: un aro con un punto que entra al portal
        const juce::Point<float> lc (44, 34);
        glow (g, lc, 26, C::violet, 0.35f);
        g.setColour (C::plasma); g.drawEllipse (lc.x - 15, lc.y - 15, 30, 30, 2.0f);
        g.setColour (C::violet); g.drawEllipse (lc.x - 9, lc.y - 9, 18, 18, 1.4f);
        g.setColour (juce::Colours::black); g.fillEllipse (lc.x - 5, lc.y - 5, 10, 10);
        const float a = clock * 1.4f;
        g.setColour (C::gold); g.fillEllipse (lc.x + std::cos (a) * 15 - 2.5f, lc.y + std::sin (a) * 15 - 2.5f, 5, 5);
        g.setFont (wide (24.0f, 0.06f)); g.setColour (C::text); g.drawText ("Top Tune 2", 70, 14, 200, 28, juce::Justification::left);
        g.setFont (sans (12.0f)); g.setColour (C::dim); g.drawText (U ("Dimensi\xc3\xb3n \xe2\x80\xa2 Dj Pava Hm Music"), 71, 40, 220, 16, juce::Justification::left);
        g.setFont (sans (12.0f)); g.setColour (C::faint);
        g.drawText ("latencia " + juce::String (proc.getLatencyNow() * 1000.0 / std::max (1.0, proc.getSampleRate()), 1) + " ms", 630, 22, 100, 20, juce::Justification::left);
    }

    void paintPortal (juce::Graphics& g)
    {
        auto& m = proc.meters();
        const bool v = m.voiced.load();
        const int mask = proc.getActiveMask();
        const int tg = (int) m.target.load();
        // chispas que giran hacia el centro (mas rapido cerca del nucleo)
        for (auto& s : sparks)
        {
            const float a = s.a + clock * s.sp * (R / s.r) * 0.25f;
            const float x = pc.x + std::cos (a) * s.r, y = pc.y + std::sin (a) * s.r;
            const auto col = C::violet.interpolatedWith (C::plasma, s.hue).withAlpha (0.18f + 0.5f * (1.0f - s.r / R));
            g.setColour (col); g.fillEllipse (x - s.s * 0.5f, y - s.s * 0.5f, s.s, s.s);
        }
        // anillo de las notas
        g.setColour (C::plasma.withAlpha (0.12f)); g.drawEllipse (pc.x - ringR, pc.y - ringR, 2 * ringR, 2 * ringR, 1.0f);
        g.setColour (C::violet.withAlpha (0.10f)); g.drawEllipse (pc.x - cometR, pc.y - cometR, 2 * cometR, 2 * cometR, 1.0f);
        for (int i = 0; i < 12; ++i)
        {
            const auto p = onRing ((float) i, ringR), lp = onRing ((float) i, ringR + 26.0f);
            const bool on = (mask >> i) & 1, isT = v && tg >= 0 && ((tg % 12) + 12) % 12 == i;
            if (isT)
            {
                // haz del nucleo a la nota corregida
                g.setGradientFill (juce::ColourGradient (C::gold.withAlpha (0.0f), pc.x, pc.y, C::gold.withAlpha (0.55f), p.x, p.y, false));
                g.drawLine ({ pc, p }, 2.5f);
                glow (g, p, 30.0f + 14.0f * targetGlow, C::gold, 0.55f);
                g.setColour (C::gold); g.fillEllipse (p.x - 7, p.y - 7, 14, 14);
                g.setColour (juce::Colours::white); g.fillEllipse (p.x - 3, p.y - 3, 6, 6);
            }
            else if (on)
            {
                const float tw = 0.75f + 0.25f * std::sin (clock * 2.0f + (float) i * 1.7f);
                glow (g, p, 16.0f, C::plasma, 0.45f * tw);
                g.setColour (juce::Colours::white); g.fillEllipse (p.x - 3.5f, p.y - 3.5f, 7, 7);
                g.setColour (C::plasma.withAlpha (0.6f));
                g.drawLine (p.x - 9, p.y, p.x + 9, p.y, 0.8f); g.drawLine (p.x, p.y - 9, p.x, p.y + 9, 0.8f);
            }
            else
            {
                g.setColour (C::faint); g.drawEllipse (p.x - 4, p.y - 4, 8, 8, 1.0f);
            }
            g.setFont (sans (14.0f, on || isT)); g.setColour (isT ? C::gold : (on ? C::text : C::faint));
            g.drawText (noteName (i), juce::Rectangle<float> (lp.x - 16, lp.y - 9, 32, 18), juce::Justification::centred, false);
        }
        // cometa de la voz (entrada) y marca de la salida
        if (v && shownIn > 0.0f)
        {
            for (size_t i = 0; i < trail.size(); ++i)
            {
                const float f = (float) (i + 1) / (float) trail.size();
                g.setColour (C::violet.withAlpha (0.15f + 0.45f * f));
                const float s = 2.0f + 5.0f * f; g.fillEllipse (trail[i].x - s * 0.5f, trail[i].y - s * 0.5f, s, s);
            }
            const auto cp = onRing (std::fmod (shownIn, 12.0f), cometR);
            glow (g, cp, 18.0f, C::violet, 0.8f);
            g.setColour (juce::Colours::white); g.fillEllipse (cp.x - 4, cp.y - 4, 8, 8);
            const auto op = onRing (std::fmod (shownOut, 12.0f), cometR + 20.0f);
            juce::Path d; d.addStar (op, 4, 3.0f, 7.0f, clock);
            g.setColour (C::plasma); g.fillPath (d);
        }
        // nucleo: nota y desvio
        glow (g, pc, coreR * 1.4f, v ? C::plasma : C::violet, v ? 0.18f : 0.08f);
        const float arcR = coreR + 12.0f, ca = juce::jlimit (-1.0f, 1.0f, corrShown) * kPi * 0.5f;
        if (std::abs (ca) > 0.01f)
        {
            juce::Path a; a.addCentredArc (pc.x, pc.y, arcR, arcR, 0, std::min (0.0f, ca), std::max (0.0f, ca), true);
            g.setColour (C::rose.withAlpha (0.85f)); g.strokePath (a, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        if (v && tg >= 0)
        {
            g.setFont (sans (34.0f, true)); g.setColour (C::text);
            g.drawText (juce::String (noteName (tg)) + juce::String (tg / 12 - 1), juce::Rectangle<float> (pc.x - 70, pc.y - 30, 140, 40), juce::Justification::centred, false);
            const int dev = juce::roundToInt ((shownIn - (float) tg) * 100.0f), devO = juce::roundToInt ((shownOut - (float) tg) * 100.0f);
            g.setFont (sans (13.0f));
            g.setColour (C::violet.brighter (0.4f));
            g.drawText ((dev > 0 ? "+" : "") + juce::String (dev) + U (" \xc2\xa2"), juce::Rectangle<float> (pc.x - 62, pc.y + 10, 56, 18), juce::Justification::right, false);
            g.setColour (C::dim); g.drawText (U ("\xe2\x86\x92"), juce::Rectangle<float> (pc.x - 6, pc.y + 10, 12, 18), juce::Justification::centred, false);
            g.setColour (C::plasma);
            g.drawText ((devO > 0 ? "+" : "") + juce::String (devO) + U (" \xc2\xa2"), juce::Rectangle<float> (pc.x + 6, pc.y + 10, 56, 18), juce::Justification::left, false);
        }
        else
        {
            g.setFont (sans (13.0f)); g.setColour (C::dim);
            g.drawText ("Esperando la voz", juce::Rectangle<float> (pc.x - 70, pc.y - 10, 140, 20), juce::Justification::centred, false);
        }
    }

    void paintLeft (juce::Graphics& g)
    {
        glass (g, leftR);
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText ("Tonalidad", 34, 88, 200, 18, juce::Justification::left);
        g.drawText ("Escala", 34, 190, 200, 18, juce::Justification::left);
        g.drawText ("Referencia", 34, 304, 120, 18, juce::Justification::left);
        g.drawText ("Estabilizador", 34, 388, 200, 18, juce::Justification::left);
        g.setFont (sans (13.0f)); g.setColour (C::gold);
        g.drawText (juce::String (ref.getValue(), 1) + " Hz", 150, 304, 96, 18, juce::Justification::right);
        g.setColour (C::faint);
        g.drawText ("430", 34, 352, 40, 14, juce::Justification::left);
        g.drawText ("450", 206, 352, 40, 14, juce::Justification::right);
    }

    void paintRight (juce::Graphics& g)
    {
        glass (g, rightR);
    }

    void paintTrail (juce::Graphics& g)
    {
        glass (g, trailR);
        auto& m = proc.meters();
        const auto plot = trailR.reduced (14, 12).withTrimmedLeft (64);
        g.setFont (sans (14.0f, true)); g.setColour (C::text); g.drawText ("Estela", trailR.toNearestInt().withTrimmedLeft (14).withTrimmedTop (10).withHeight (18), juce::Justification::left);
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawText ("entrada", (int) trailR.getX() + 14, (int) trailR.getY() + 34, 60, 14, juce::Justification::left);
        g.setColour (C::plasma); g.drawText ("salida", (int) trailR.getX() + 14, (int) trailR.getY() + 50, 60, 14, juce::Justification::left);
        g.setColour (C::violet); g.fillEllipse (trailR.getX() + 60, trailR.getY() + 39, 5, 5);
        // centro de la ventana: la nota actual (o la ultima)
        const int N = tt2::Engine::historySize, pos = m.histPos.load();
        float centre = 0.0f;
        for (int k = 0; k < N && centre <= 0.0f; ++k) { const float t = m.tgtHist[(pos - k + N) % N]; if (t > 0.0f) centre = t; }
        if (centre <= 0.0f) centre = 60.0f;
        const float span = 3.5f;     // +- semitonos
        auto yOf = [&] (float midi) { return plot.getCentreY() - (midi - centre) / span * plot.getHeight() * 0.5f; };
        const int mask = proc.getActiveMask();
        for (int n = (int) std::floor (centre - span); n <= (int) std::ceil (centre + span); ++n)
        {
            const float y = yOf ((float) n);
            if (y < plot.getY() || y > plot.getBottom()) continue;
            const bool on = (mask >> (((n % 12) + 12) % 12)) & 1;
            g.setColour (juce::Colours::white.withAlpha (on ? 0.10f : 0.03f)); g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
            if (on) { g.setFont (sans (10.0f)); g.setColour (C::faint); g.drawText (noteName (n), (int) plot.getRight() - 22, (int) y - 7, 20, 12, juce::Justification::right); }
        }
        juce::Path pin, pout; bool sIn = false, sOut = false;
        for (int k = N - 1; k >= 0; --k)
        {
            const int idx = (pos - k + N) % N;
            const float x = plot.getRight() - 26.0f - (float) k / (float) (N - 1) * (plot.getWidth() - 26.0f);
            const float a = m.inHist[idx], b = m.outHist[idx];
            if (a > 0.0f) { const float y = juce::jlimit (plot.getY(), plot.getBottom(), yOf (a)); if (! sIn) pin.startNewSubPath (x, y); else pin.lineTo (x, y); sIn = true; } else sIn = false;
            if (b > 0.0f) { const float y = juce::jlimit (plot.getY(), plot.getBottom(), yOf (b)); if (! sOut) pout.startNewSubPath (x, y); else pout.lineTo (x, y); sOut = true; } else sOut = false;
        }
        g.setColour (C::violet.withAlpha (0.75f)); g.strokePath (pin, juce::PathStrokeType (1.3f));
        g.setColour (C::plasma.withAlpha (0.25f)); g.strokePath (pout, juce::PathStrokeType (5.0f));
        g.setColour (C::plasma); g.strokePath (pout, juce::PathStrokeType (1.8f));
    }
};
} // namespace tt2ui

//==============================================================================
TopTune2Editor::TopTune2Editor (TopTune2Processor& p) : juce::AudioProcessorEditor (p)
{
    setLookAndFeel (&lnf);
    view = std::make_unique<tt2ui::MainView> (p);
    addAndMakeVisible (*view);
    setResizable (true, true);
    setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 3 / 2, baseH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);
    startTimerHz (30);
}

TopTune2Editor::~TopTune2Editor() { stopTimer(); setLookAndFeel (nullptr); }
void TopTune2Editor::tickNow() { view->tick(); }
void TopTune2Editor::paint (juce::Graphics& g) { g.fillAll (tt2ui::C::voidc); }
void TopTune2Editor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    view->setTransform (juce::AffineTransform::scale (s));
    view->setBounds (0, 0, baseW, baseH);
}
