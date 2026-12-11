#include "TopOrbitEditor.h"

namespace orbui
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi, k2Pi = juce::MathConstants<float>::twoPi;

namespace C
{
    const juce::Colour voidc { 0xff03050c }, deep { 0xff0b1224 }, edge { 0xff2a3a5c },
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
static void glass (juce::Graphics& g, juce::Rectangle<float> r, float rad = 14.0f)
{
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0, 3), rad);
    g.setGradientFill (juce::ColourGradient (C::deep.brighter (0.2f).withAlpha (0.74f), r.getX(), r.getY(), C::deep.withAlpha (0.88f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0x664fe3ff), r.getX(), r.getY(), juce::Colour (0x109c7bff), r.getRight(), r.getBottom(), false));
    g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
}
static juce::String hzText (float f)
{
    return f >= 1000.0f ? juce::String (f / 1000.0f, f >= 10000.0f ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz";
}

//==============================================================================
// Fondo: nebulosa fria (azul y turquesa) con un brazo violeta, estrellas y las orbitas de un sistema planetario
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
                const float q = fbm (u * 2.2f, v * 2.6f, 41);
                const float n = fbm (u * 3.0f + 2.0f * q, v * 2.4f + 1.6f * q, 77);
                const float n2 = fbm (u * 4.2f + 5.0f, v * 3.0f + 2.1f * q, 13);
                const float teal = std::exp (-(sq (u - 0.22f) / 0.12f + sq (v - 0.55f) / 0.30f));
                const float vio = std::exp (-(sq (u - 0.78f) / 0.08f + sq (v - 0.25f) / 0.14f));
                const float a = juce::jlimit (0.0f, 1.0f, (n - 0.38f) * 2.5f) * teal;
                const float b = juce::jlimit (0.0f, 1.0f, (n2 - 0.40f) * 2.6f) * vio;
                const float r = 3 + a * 20 + b * 120, gg = 5 + a * 120 + b * 50, bb = 14 + a * 170 + b * 200;
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r * 0.5f), (juce::uint8) juce::jmin (255.0f, gg * 0.5f), (juce::uint8) juce::jmin (255.0f, bb * 0.5f)));
            }
    }
    juce::Image img (juce::Image::RGB, W, H, true);
    juce::Graphics g (img);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
    juce::Random rnd (2026121107);
    for (int i = 0; i < 1300; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
        const float m = std::pow (rnd.nextFloat(), 3.2f), s = 0.5f + m * 1.6f, tint = rnd.nextFloat();
        const auto col = tint < 0.25f ? C::ice : tint < 0.35f ? juce::Colour (0xffffe6c4) : juce::Colours::white;
        g.setColour (col.withAlpha (0.2f + 0.8f * m)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    // orbitas grandes que cruzan el fondo
    for (int i = 0; i < 4; ++i)
    {
        const float rx = 380.0f + 120.0f * (float) i, ry = rx * 0.32f;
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

// Perilla "planeta con anillo": disco oscuro, anillo de energia y una luna que orbita marcando el valor
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float R = (float) std::min (w, h) * 0.5f - 4.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const bool bip = (bool) s.getProperties()["bipolar"];
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId).withMultipliedAlpha (s.isEnabled() ? 1.0f : 0.35f);
    const float ang = a0 + pos * (a1 - a0), from = bip ? (a0 + a1) * 0.5f : a0;
    const float tr = R - 4.0f, big = R > 40.0f ? 1.0f : 0.0f;
    for (int i = 0; i <= 20; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 20.0f, b = (i % 5 == 0) ? 1.0f : 0.0f;
        const float r0 = tr + 2.0f, r1 = tr + (b > 0 ? 5.0f : 3.5f);
        g.setColour (juce::Colours::white.withAlpha (b > 0 ? 0.28f : 0.10f));
        g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0, cx + std::sin (a) * r1, cy - std::cos (a) * r1, 1.0f);
    }
    juce::Path bg; bg.addCentredArc (cx, cy, tr, tr, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.strokePath (bg, juce::PathStrokeType (big > 0 ? 6.0f : 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs (ang - from) > 0.005f)
    {
        juce::Path arc; arc.addCentredArc (cx, cy, tr, tr, 0, std::min (from, ang), std::max (from, ang), true);
        g.setColour (col.withAlpha (0.18f)); g.strokePath (arc, juce::PathStrokeType (big > 0 ? 14.0f : 9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (col.withMultipliedSaturation (0.6f), cx - tr, cy + tr, col, cx + tr, cy - tr, false));
        g.strokePath (arc, juce::PathStrokeType (big > 0 ? 3.5f : 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // planeta
    const float rb = tr * 0.66f;
    glow (g, { cx, cy }, rb * 1.4f, col, 0.18f);
    g.setGradientFill (juce::ColourGradient (col.interpolatedWith (C::deep, 0.55f), cx - rb * 0.45f, cy - rb * 0.5f, juce::Colour (0xff02040a), cx + rb, cy + rb, true));
    g.fillEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    juce::Path sh; sh.addEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    g.saveState(); g.reduceClipRegion (sh);
    for (int k = -2; k <= 2; ++k) { g.setColour (col.withAlpha (0.07f)); g.fillRect (cx - rb, cy + (float) k * rb * 0.34f - 1.5f, 2 * rb, 3.0f); }
    g.restoreState();
    // anillo inclinado
    juce::Path ring; ring.addCentredArc (cx, cy, rb * 1.45f, rb * 0.36f, -0.35f, 0.0f, k2Pi, true);
    g.setColour (col.withAlpha (0.35f)); g.strokePath (ring, juce::PathStrokeType (1.2f));
    // luna en la posicion del valor
    const juce::Point<float> head (cx + std::sin (ang) * tr, cy - std::cos (ang) * tr);
    glow (g, head, big > 0 ? 13.0f : 9.0f, col, 0.9f);
    const float hr = big > 0 ? 3.2f : 2.4f;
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
        if (lit) glow (g, r.getCentre(), r.getWidth() * 0.6f, acc, 0.16f);
        g.setColour (juce::Colours::black.withAlpha (down ? 0.6f : 0.42f)); g.fillRoundedRectangle (r, rad);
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
    juce::String title; std::function<juce::String (float)> fmt; juce::Colour col; bool side;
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
    void resized() override
    {
        if (side) { auto r = getLocalBounds(); slider.setBounds (r.removeFromLeft (std::min (r.getHeight(), 84))); }
        else slider.setBounds (getLocalBounds().withTrimmedBottom (36));
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds();
        if (side) { r = r.withTrimmedLeft (slider.getRight() + 4); r = r.withSizeKeepingCentre (r.getWidth(), 38); }
        else r = r.removeFromBottom (36);
        const auto j = side ? juce::Justification::centredLeft : juce::Justification::centred;
        g.setFont (sans (13.5f, true)); g.setColour (isEnabled() ? C::text : C::faint);
        g.drawText (title, r.removeFromTop (18), j, false);
        g.setFont (sans (13.0f)); g.setColour (isEnabled() ? col.interpolatedWith (C::text, 0.3f) : C::faint);
        g.drawText (fmt ((float) slider.getValue()), r, side ? juce::Justification::topLeft : juce::Justification::centredTop, false);
    }
};

static juce::String widthText (float v)
{
    const int i = juce::roundToInt (v);
    if (i <= -100) return "Mono";
    return i == 0 ? juce::String ("0") : (i > 0 ? "+" : "") + juce::String (i);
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
};

//==============================================================================
// Mapa de bandas: el espectro de ancho como una nebulosa simetrica, las bandas como zonas de color y los
// cortes como lineas que se arrastran. Rueda del raton sobre una banda = su ancho.
class BandMap : public juce::Component, public juce::SettableTooltipClient
{
public:
    TopOrbitProcessor& proc;
    WidthSpectrum& spec;
    int dragK = -1, hoverK = -1;
    BandMap (TopOrbitProcessor& p, WidthSpectrum& s) : proc (p), spec (s)
    {
        setTooltip (U ("Arrastra las l\xc3\xadneas para mover los cortes entre bandas (doble clic = valor inicial). "
                       "Rueda del rat\xc3\xb3n sobre una banda = cambia su ancho. La nebulosa muestra lo ancho que suena cada frecuencia."));
    }
    int bands() const { return 1 + (int) proc.apvts.getRawParameterValue ("bands")->load(); }
    float xOfF (float f) const { return (float) getWidth() * std::log (f / 20.0f) / std::log (1000.0f); }
    float fOfX (float x) const { return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, x / (float) getWidth())); }
    float cut (int k) const { return proc.settings().xover[(size_t) k]; }
    int bandAt (float x) const
    {
        const int nb = bands(); const float f = fOfX (x);
        for (int k = 0; k < nb - 1; ++k) if (f < cut (k)) return k;
        return nb - 1;
    }
    int handleAt (float x) const
    {
        for (int k = 0; k < bands() - 1; ++k) if (std::abs (xOfF (cut (k)) - x) < 9.0f) return k;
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
        const float W = (float) getWidth(), H = (float) getHeight(), cy = H * 0.5f, half = H * 0.5f - 16.0f;
        const auto s = proc.settings();
        const int nb = s.bands;
        bool anySolo = false; for (int b = 0; b < nb; ++b) anySolo = anySolo || s.solo[(size_t) b];
        // zonas de banda
        for (int b = 0; b < nb; ++b)
        {
            const float x0 = b == 0 ? 0.0f : xOfF (s.xover[(size_t) b - 1]), x1 = b == nb - 1 ? W : xOfF (s.xover[(size_t) b]);
            const bool live = s.on[(size_t) b] && (! anySolo || s.solo[(size_t) b]);
            const auto col = bandCol (b);
            g.setColour (col.withAlpha (live ? 0.06f : 0.02f)); g.fillRect (x0, 0.0f, x1 - x0, H);
            // altura objetivo del ancho de la banda: 0 = linea, +100 = casi lleno
            const float w = s.on[(size_t) b] ? s.width[(size_t) b] : 0.0f, t = half * (0.5f + 0.5f * w * 0.01f) * 0.9f;
            g.setColour (col.withAlpha (live ? 0.55f : 0.2f));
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
            g.setColour (juce::Colours::white.withAlpha (0.05f)); g.drawVerticalLine ((int) x, 16.0f, H - 14.0f);
            g.setColour (C::faint); g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), juce::Rectangle<float> (x - 20, H - 13, 40, 12), juce::Justification::centred, false);
        }
        g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawHorizontalLine ((int) cy, 0.0f, W);
        // nebulosa de ancho medido (simetrica arriba y abajo)
        juce::Path top, bot;
        for (int i = 0; i < WidthSpectrum::points; ++i)
        {
            const float x = xOfF (WidthSpectrum::freqOf (i));
            const float lv = juce::jlimit (0.0f, 1.0f, (spec.level[(size_t) i] + 90.0f) / 60.0f);
            const float hh = half * std::sqrt (juce::jlimit (0.0f, 1.0f, spec.width[(size_t) i])) * (0.25f + 0.75f * lv) * 1.0f;
            if (i == 0) { top.startNewSubPath (x, cy - hh); bot.startNewSubPath (x, cy + hh); }
            else { top.lineTo (x, cy - hh); bot.lineTo (x, cy + hh); }
        }
        juce::Path fill (top);
        for (int i = WidthSpectrum::points - 1; i >= 0; --i)
        {
            const float x = xOfF (WidthSpectrum::freqOf (i));
            const float lv = juce::jlimit (0.0f, 1.0f, (spec.level[(size_t) i] + 90.0f) / 60.0f);
            const float hh = half * std::sqrt (juce::jlimit (0.0f, 1.0f, spec.width[(size_t) i])) * (0.25f + 0.75f * lv);
            fill.lineTo (x, cy + hh);
        }
        fill.closeSubPath();
        juce::ColourGradient ng (C::ice.withAlpha (0.55f), W * 0.5f, cy, C::violet.withAlpha (0.08f), W * 0.5f, cy - half, true);
        ng.addColour (0.5, C::cyan.withAlpha (0.35f));
        g.setGradientFill (ng); g.fillPath (fill);
        g.setColour (C::ice.withAlpha (0.7f)); g.strokePath (top, juce::PathStrokeType (1.2f)); g.strokePath (bot, juce::PathStrokeType (1.2f));
        // cortes
        for (int k = 0; k < nb - 1; ++k)
        {
            const float x = xOfF (s.xover[(size_t) k]);
            const bool hot = k == hoverK || k == dragK;
            g.setColour (juce::Colours::white.withAlpha (hot ? 0.9f : 0.45f)); g.drawLine (x, 16.0f, x, H - 14.0f, hot ? 2.0f : 1.2f);
            glow (g, { x, cy }, hot ? 14.0f : 9.0f, C::gold, 0.8f);
            g.setColour (juce::Colours::white); g.fillEllipse (x - 4, cy - 4, 8, 8);
            g.setFont (sans (11.0f, true)); g.setColour (C::gold);
            g.drawText (hzText (s.xover[(size_t) k]), juce::Rectangle<float> (x - 34, cy + 7, 68, 13), juce::Justification::centred, false);
        }
    }
};

//==============================================================================
// Radar: vectorscopio de la salida en tres vistas (Puntos, Rayos, Lissajous) con correlacion y balance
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
                g.setColour ((clip[i] ? C::rose : out ? C::gold : C::cyan).withAlpha (0.35f + 0.5f * (float) i / (float) pts.size()));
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
        glow (g, c, 10.0f, C::ice, 0.6f);
    }

    void paintLissajous (juce::Graphics& g, juce::Point<float> c, float R)
    {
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
    juce::Image space;
    float clock = 0.0f;
    WidthSpectrum spec;
    BandMap map;
    Radar radar;
    std::array<std::unique_ptr<Knob>, orb::maxBands> width;
    std::array<std::unique_ptr<Pill>, orb::maxBands> onB, soloB, countB;
    std::array<std::unique_ptr<APVTS::ButtonAttachment>, orb::maxBands> onAtt, soloAtt;
    Pill link { "Unir bandas" }, stz { "Expansor de mono" }, comet { "Cometa", false }, nebula { "Nebulosa", false },
         grav { "Gravedad" }, power { "Encendido" };
    std::array<std::unique_ptr<Pill>, 3> scopeB;
    std::unique_ptr<APVTS::ButtonAttachment> linkAtt, stzAtt, gravAtt, powAtt;
    Knob stzAmt, gravHz, out;
    juce::ComboBox presets;
    bool linking = false;

    const juce::Rectangle<float> mapR { 20, 66, 640, 262 }, bandsR { 20, 338, 640, 196 }, radarR { 670, 66, 310, 330 },
                                 stzR { 670, 406, 310, 128 }, footR { 20, 544, 960, 82 };

    explicit MainView (TopOrbitProcessor& p)
        : proc (p), space (makeSpace (W, H)), map (p, spec), radar (p),
          stzAmt (p.apvts, "stzamt", "Cantidad", C::violet, false, false, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; }),
          gravHz (p.apvts, "gravhz", U ("Mono por debajo de"), C::gold, false, true, [] (float v) { return hzText (v); }),
          out (p.apvts, "out", "Salida", C::ice, true, true, [] (float v) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; })
    {
        addAndMakeVisible (map); addAndMakeVisible (radar);
        for (int b = 0; b < orb::maxBands; ++b)
        {
            const auto col = bandCol (b);
            width[(size_t) b] = std::make_unique<Knob> (p.apvts, TopOrbitProcessor::bandId ("w", b), "Ancho", col, true, false, [] (float v) { return widthText (v); });
            width[(size_t) b]->slider.setTooltip (U ("Ancho de esta banda: -100 = mono, 0 = como entra, +100 = el doble de lados. Doble clic = 0."));
            width[(size_t) b]->onUserChange = [this, b] (double d) { linkMove (b, d); };
            addAndMakeVisible (*width[(size_t) b]);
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
            countB[(size_t) b]->onClick = [this, b]
            {
                auto* q = proc.apvts.getParameter ("bands");
                q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 ((float) b)); q->endChangeGesture();
            };
            addAndMakeVisible (*countB[(size_t) b]);
        }
        static const char* scopeNames[] { "Puntos", "Rayos", "Lissajous" };
        static const char* scopeTips[] { "Cada muestra es un punto en la c\xc3\xba" "pula del radar.",
                                         "Rayos: hacia d\xc3\xb3nde va la energ\xc3\xad" "a est\xc3\xa9reo y con cu\xc3\xa1nta fuerza.",
                                         "Lissajous: vertical = casi mono, horizontal = mucha diferencia entre L y R." };
        for (int i = 0; i < 3; ++i)
        {
            scopeB[(size_t) i] = std::make_unique<Pill> (scopeNames[i], false);
            scopeB[(size_t) i]->lamp = false; scopeB[(size_t) i]->fontH = 12.0f;
            scopeB[(size_t) i]->setTooltip (U (scopeTips[i]));
            scopeB[(size_t) i]->onClick = [this, i] { setScopeMode (i); };
            addAndMakeVisible (*scopeB[(size_t) i]);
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
        out.slider.setTooltip (U ("Volumen de salida."));
        linkAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "link", link);
        stzAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "stz", stz);
        gravAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "gravity", grav);
        powAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "power", power);
        comet.onClick = [this] { setChoice ("stzmode", 0); };
        nebula.onClick = [this] { setChoice ("stzmode", 1); };
        for (juce::Component* c : { (juce::Component*) &link, (juce::Component*) &stz, (juce::Component*) &comet, (juce::Component*) &nebula,
                                    (juce::Component*) &grav, (juce::Component*) &power, (juce::Component*) &stzAmt, (juce::Component*) &gravHz, (juce::Component*) &out })
            addAndMakeVisible (c);
        for (int i = 0; i < p.getNumPrograms(); ++i) presets.addItem (p.getProgramName (i), i + 1);
        presets.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
        presets.onChange = [this] { if (presets.getSelectedId() > 0) proc.setCurrentProgram (presets.getSelectedId() - 1); };
        addAndMakeVisible (presets);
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
            width[(size_t) b]->setVisible (used); onB[(size_t) b]->setVisible (used); soloB[(size_t) b]->setVisible (used);
            width[(size_t) b]->setEnabled (proc.apvts.getRawParameterValue (TopOrbitProcessor::bandId ("on", b))->load() > 0.5f);
            countB[(size_t) b]->setToggleState (b == nb - 1, juce::dontSendNotification);
        }
        const int mode = (int) proc.apvts.getRawParameterValue ("stzmode")->load();
        comet.setToggleState (mode == 0, juce::dontSendNotification); nebula.setToggleState (mode == 1, juce::dontSendNotification);
        const bool st = proc.apvts.getRawParameterValue ("stz")->load() > 0.5f;
        stzAmt.setEnabled (st);
        gravHz.setEnabled (proc.apvts.getRawParameterValue ("gravity")->load() > 0.5f);
        link.setVisible (nb > 1);
    }

    void resized() override
    {
        presets.setBounds (380, 16, 240, 32);
        power.setBounds (862, 16, 118, 32);
        map.setBounds (mapR.toNearestInt().withTrimmedTop (34).reduced (12, 6));
        for (int b = 0; b < orb::maxBands; ++b) countB[(size_t) b]->setBounds ((int) mapR.getRight() - 162 + b * 38, (int) mapR.getY() + 8, 34, 24);
        link.setBounds ((int) bandsR.getRight() - 140, (int) bandsR.getY() + 8, 126, 24);
        const float colW = (bandsR.getWidth() - 24.0f) / 4.0f;
        for (int b = 0; b < orb::maxBands; ++b)
        {
            const int x = (int) (bandsR.getX() + 12.0f + colW * (float) b);
            width[(size_t) b]->setBounds (x + (int) colW / 2 - 55, (int) bandsR.getY() + 66, 110, 96);
            onB[(size_t) b]->setBounds (x + 8, (int) bandsR.getBottom() - 30, (int) colW / 2 - 10, 23);
            soloB[(size_t) b]->setBounds (x + (int) colW / 2 + 2, (int) bandsR.getBottom() - 30, (int) colW / 2 - 10, 23);
        }
        radar.setBounds (radarR.toNearestInt().withTrimmedTop (40).reduced (8, 4));
        for (int i = 0; i < 3; ++i) scopeB[(size_t) i]->setBounds ((int) radarR.getX() + 92 + i * 72, (int) radarR.getY() + 10, 68, 24);
        stz.setBounds ((int) stzR.getX() + 12, (int) stzR.getY() + 12, 160, 26);
        comet.setBounds ((int) stzR.getX() + 14, (int) stzR.getY() + 52, 76, 26);
        nebula.setBounds ((int) stzR.getX() + 96, (int) stzR.getY() + 52, 84, 26);
        stzAmt.setBounds ((int) stzR.getRight() - 112, (int) stzR.getY() + 6, 100, 118);
        grav.setBounds ((int) footR.getX() + 14, (int) footR.getY() + 28, 112, 26);
        gravHz.setBounds ((int) footR.getX() + 136, (int) footR.getY() + 6, 230, 70);
        out.setBounds ((int) footR.getRight() - 230, (int) footR.getY() + 6, 210, 70);
    }

    void tick()
    {
        clock += 1.0f / 30.0f;
        spec.update (proc);
        radar.update();
        refreshStates();
        if (presets.getSelectedId() != proc.getCurrentProgram() + 1) presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.drawImageAt (space, 0, 0);
        paintHeader (g);
        for (auto r : { mapR, bandsR, radarR, stzR, footR }) glass (g, r);
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText (U ("Mapa de \xc3\xb3rbitas"), mapR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (10).withHeight (20), juce::Justification::left);
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawText (U ("ancho medido por frecuencia \xe2\x80\xa2 arrastra los cortes"), mapR.toNearestInt().withTrimmedLeft (140).withTrimmedTop (12).withHeight (18), juce::Justification::left);
        g.setColour (C::dim); g.setFont (sans (11.5f, true));
        g.drawText ("Bandas", juce::Rectangle<float> (mapR.getRight() - 222, mapR.getY() + 8, 56, 24), juce::Justification::centredRight, false);
        paintBands (g);
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText ("Radar", radarR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (12).withHeight (20), juce::Justification::left);
        paintFoot (g);
        if (proc.apvts.getRawParameterValue ("stz")->load() > 0.5f) glow (g, { stzR.getX() + 30, stzR.getY() + 25 }, 30.0f, C::violet, 0.15f);
        g.setFont (sans (11.0f)); g.setColour (C::dim);
        g.drawFittedText (U ("Crea est\xc3\xa9reo en fuentes mono. Seguro al sumar en mono."), juce::Rectangle<int> ((int) stzR.getX() + 14, (int) stzR.getY() + 86, 170, 32), juce::Justification::topLeft, 2);
    }

    void paintHeader (juce::Graphics& g)
    {
        // logo: planeta con dos lunas en orbita
        const juce::Point<float> lc (44, 34);
        juce::Path back; back.addCentredArc (lc.x, lc.y, 22, 8, -0.4f, kPi * 0.5f, kPi * 1.5f, true);
        g.setColour (C::cyan.withAlpha (0.5f)); g.strokePath (back, juce::PathStrokeType (1.4f));
        glow (g, lc, 24, C::cyan, 0.35f);
        g.setGradientFill (juce::ColourGradient (C::ice, lc.x - 4, lc.y - 5, C::violet.darker (0.6f), lc.x + 10, lc.y + 10, true));
        g.fillEllipse (lc.x - 10, lc.y - 10, 20, 20);
        juce::Path front; front.addCentredArc (lc.x, lc.y, 22, 8, -0.4f, -kPi * 0.5f, kPi * 0.5f, true);
        g.setColour (C::cyan); g.strokePath (front, juce::PathStrokeType (1.6f));
        for (int i = 0; i < 2; ++i)
        {
            const float a = clock * (i == 0 ? 0.9f : -0.6f) + (float) i * 2.0f;
            const juce::Point<float> m (lc.x + std::cos (a) * 22.0f * std::cos (0.4f) - std::sin (a) * 8.0f * std::sin (-0.4f),
                                        lc.y + std::cos (a) * 22.0f * std::sin (-0.4f) * -1.0f + std::sin (a) * 8.0f);
            glow (g, m, 6.0f, i == 0 ? C::gold : C::rose, 0.9f);
            g.setColour (juce::Colours::white); g.fillEllipse (m.x - 1.8f, m.y - 1.8f, 3.6f, 3.6f);
        }
        auto f = sans (24.0f, true); f.setExtraKerningFactor (0.05f);
        g.setFont (f); g.setColour (C::text); g.drawText ("Top Orbit", 76, 14, 260, 28, juce::Justification::left);
        g.setFont (sans (12.0f)); g.setColour (C::dim); g.drawText (U ("Imagen est\xc3\xa9reo \xe2\x80\xa2 AnalogHM \xe2\x80\xa2 Dj Pava Hm Music"), 77, 40, 300, 16, juce::Justification::left);
    }

    void paintBands (juce::Graphics& g)
    {
        const auto s = proc.settings();
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText ("Ancho por banda", bandsR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (10).withHeight (20), juce::Justification::left);
        const float colW = (bandsR.getWidth() - 24.0f) / 4.0f;
        for (int b = 0; b < orb::maxBands; ++b)
        {
            const float x = bandsR.getX() + 12.0f + colW * (float) b;
            const auto col = bandCol (b);
            if (b >= s.bands)
            {
                g.setColour (juce::Colours::white.withAlpha (0.04f)); g.drawRoundedRectangle (x + 6, bandsR.getY() + 40, colW - 12, bandsR.getHeight() - 52, 10.0f, 1.0f);
                g.setFont (sans (11.5f)); g.setColour (C::faint);
                g.drawFittedText (U ("Elige m\xc3\xa1s bandas arriba"), juce::Rectangle<int> ((int) x + 12, (int) bandsR.getCentreY() - 10, (int) colW - 24, 32), juce::Justification::centred, 2);
                continue;
            }
            const float lo = b == 0 ? 20.0f : s.xover[(size_t) b - 1], hi = b == s.bands - 1 ? 20000.0f : s.xover[(size_t) b];
            g.setColour (col); g.fillEllipse (x + 10, bandsR.getY() + 43, 8, 8);
            g.setFont (sans (12.5f, true)); g.setColour (C::text);
            g.drawText ("Banda " + juce::String (b + 1), juce::Rectangle<float> (x + 22, bandsR.getY() + 38, colW - 26, 16), juce::Justification::left, false);
            g.setFont (sans (10.5f)); g.setColour (C::dim);
            g.drawText (hzText (lo) + U (" \xe2\x80\x93 ") + hzText (hi), juce::Rectangle<float> (x + 22, bandsR.getY() + 53, colW - 22, 13), juce::Justification::left, false);
            // medidor del ancho real de la banda: una linea que se abre desde el centro
            const float wm = proc.bandWidth[(size_t) b].load();
            const float mw = (colW - 40.0f) * juce::jlimit (0.0f, 1.0f, std::sqrt (wm));
            const float my = bandsR.getBottom() - 35.0f;
            g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (x + 20, my, colW - 40, 3, 1.5f);
            g.setColour (col.withAlpha (0.85f)); g.fillRoundedRectangle (x + 20 + (colW - 40 - mw) * 0.5f, my, mw, 3, 1.5f);
        }
    }

    void paintFoot (juce::Graphics& g)
    {
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawText ("graves firmes en el centro", juce::Rectangle<float> (footR.getX() + 14, footR.getY() + 58, 200, 14), juce::Justification::left, false);
        // lecturas centrales
        const float c = radar.corr, b = radar.bal, o = proc.outDb.load();
        const float cx = footR.getCentreX() + 30.0f;
        auto cell = [&] (float x, const juce::String& t, const juce::String& v, juce::Colour col)
        {
            g.setFont (sans (11.0f)); g.setColour (C::dim);
            g.drawText (t, juce::Rectangle<float> (x - 60, footR.getY() + 18, 120, 14), juce::Justification::centred, false);
            g.setFont (sans (18.0f, true)); g.setColour (col);
            g.drawText (v, juce::Rectangle<float> (x - 60, footR.getY() + 34, 120, 24), juce::Justification::centred, false);
        };
        cell (cx - 110, U ("Correlaci\xc3\xb3n"), (c >= 0 ? "+" : "") + juce::String (c, 2), c < 0.0f ? C::rose : c < 0.3f ? C::gold : C::mint);
        const int bp = juce::roundToInt (b * 100.0f);
        cell (cx, "Balance", bp == 0 ? juce::String ("Centro") : (bp < 0 ? "L " + juce::String (-bp) : "R " + juce::String (bp)), C::cyan);
        cell (cx + 110, "Nivel", o > -80.0f ? juce::String (o, 1) + " dB" : juce::String ("--"), C::ice);
    }
};
} // namespace orbui

//==============================================================================
TopOrbitEditor::TopOrbitEditor (TopOrbitProcessor& p) : juce::AudioProcessorEditor (p)
{
    setLookAndFeel (&lnf);
    view = std::make_unique<orbui::MainView> (p);
    addAndMakeVisible (*view);
    setResizable (true, true);
    setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 3 / 2, baseH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);
    startTimerHz (30);
}
TopOrbitEditor::~TopOrbitEditor() { stopTimer(); setLookAndFeel (nullptr); }
void TopOrbitEditor::tickNow() { view->tick(); }
void TopOrbitEditor::setScopeMode (int m) { view->setScopeMode (m); }
void TopOrbitEditor::paint (juce::Graphics& g) { g.fillAll (orbui::C::voidc); }
void TopOrbitEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    view->setTransform (juce::AffineTransform::scale (s));
    view->setBounds (0, 0, baseW, baseH);
}
