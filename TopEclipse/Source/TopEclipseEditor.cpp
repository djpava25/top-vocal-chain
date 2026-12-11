#include "TopEclipseEditor.h"

namespace eclui
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi, k2Pi = juce::MathConstants<float>::twoPi;

namespace C
{
    const juce::Colour voidc { 0xff04040b }, deep { 0xff0e1024 }, edge { 0xff33304f },
                       text { 0xfff4f1ff }, dim { 0xffa9a4c6 }, faint { 0xff5a5677 },
                       sun { 0xffffc757 }, corona { 0xffff8a3d }, violet { 0xff8d6bff }, cyan { 0xff53d8ff },
                       rose { 0xffff4f7e }, mint { 0xff5dffb4 }, ice { 0xffd6e4ff };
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
static void glass (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour rim = C::sun, float rad = 14.0f)
{
    g.setColour (juce::Colours::black.withAlpha (0.38f)); g.fillRoundedRectangle (r.translated (0, 3), rad);
    g.setGradientFill (juce::ColourGradient (C::deep.brighter (0.18f).withAlpha (0.76f), r.getX(), r.getY(), C::deep.withAlpha (0.9f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setGradientFill (juce::ColourGradient (rim.withAlpha (0.42f), r.getX(), r.getY(), C::violet.withAlpha (0.10f), r.getRight(), r.getBottom(), false));
    g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
}
static juce::String hzText (float f)
{
    return f >= 1000.0f ? juce::String (f / 1000.0f, f >= 10000.0f ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz";
}

//==============================================================================
// Fondo: cielo profundo con una corona de eclipse a la izquierda (luz dorada que se escapa), nebulosa violeta y estrellas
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
                const float q = fbm (u * 2.4f, v * 2.2f, 91);
                const float n = fbm (u * 3.2f + 2.0f * q, v * 2.6f + 1.4f * q, 17);
                const float n2 = fbm (u * 4.0f + 7.0f, v * 3.4f + 2.0f * q, 53);
                const float warm = std::exp (-(sq (u - 0.30f) / 0.10f + sq (v - 0.40f) / 0.22f));
                const float vio = std::exp (-(sq (u - 0.82f) / 0.10f + sq (v - 0.70f) / 0.20f));
                const float a = juce::jlimit (0.0f, 1.0f, (n - 0.40f) * 2.4f) * warm;
                const float b = juce::jlimit (0.0f, 1.0f, (n2 - 0.40f) * 2.6f) * vio;
                const float r = 5 + a * 150 + b * 90, gg = 4 + a * 70 + b * 40, bb = 14 + a * 30 + b * 190;
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r * 0.45f), (juce::uint8) juce::jmin (255.0f, gg * 0.45f), (juce::uint8) juce::jmin (255.0f, bb * 0.45f)));
            }
    }
    juce::Image img (juce::Image::RGB, W, H, true);
    juce::Graphics g (img);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
    juce::Random rnd (2026121115);
    for (int i = 0; i < 1400; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
        const float m = std::pow (rnd.nextFloat(), 3.2f), s = 0.5f + m * 1.6f, tint = rnd.nextFloat();
        const auto col = tint < 0.2f ? C::ice : tint < 0.35f ? juce::Colour (0xffffe2b8) : juce::Colours::white;
        g.setColour (col.withAlpha (0.2f + 0.8f * m)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    return img;
}

//==============================================================================
LnF::LnF()
{
    setColour (juce::ComboBox::backgroundColourId, C::deep);
    setColour (juce::ComboBox::textColourId, C::text);
    setColour (juce::ComboBox::outlineColourId, C::edge);
    setColour (juce::ComboBox::arrowColourId, C::sun);
    setColour (juce::PopupMenu::backgroundColourId, C::deep);
    setColour (juce::PopupMenu::textColourId, C::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C::sun.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, C::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf00e1024));
    setColour (juce::TooltipWindow::textColourId, C::text);
    setColour (juce::TooltipWindow::outlineColourId, C::edge);
    setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::textColourId, C::text);
    setColour (juce::TextEditor::highlightColourId, C::sun.withAlpha (0.3f));
    setColour (juce::AlertWindow::backgroundColourId, C::deep);
    setColour (juce::AlertWindow::textColourId, C::text);
    setColour (juce::AlertWindow::outlineColourId, C::edge);
}

// Perilla "eclipse": un sol dorado que la luna va cubriendo; el anillo de corona marca el valor
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float R = (float) std::min (w, h) * 0.5f - 4.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId).withMultipliedAlpha (s.isEnabled() ? 1.0f : 0.35f);
    const float ang = a0 + pos * (a1 - a0);
    const float tr = R - 4.0f;
    const bool big = R > 34.0f;
    for (int i = 0; i <= 20; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 20.0f, b = (i % 5 == 0) ? 1.0f : 0.0f;
        const float r0 = tr + 2.0f, r1 = tr + (b > 0 ? 5.0f : 3.5f);
        g.setColour (juce::Colours::white.withAlpha (b > 0 ? 0.26f : 0.09f));
        g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0, cx + std::sin (a) * r1, cy - std::cos (a) * r1, 1.0f);
    }
    juce::Path bg; bg.addCentredArc (cx, cy, tr, tr, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.strokePath (bg, juce::PathStrokeType (big ? 6.0f : 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (ang - a0 > 0.005f)
    {
        juce::Path arc; arc.addCentredArc (cx, cy, tr, tr, 0, a0, ang, true);
        g.setColour (col.withAlpha (0.18f)); g.strokePath (arc, juce::PathStrokeType (big ? 14.0f : 9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (col.withMultipliedSaturation (0.6f), cx - tr, cy + tr, col, cx + tr, cy - tr, false));
        g.strokePath (arc, juce::PathStrokeType (big ? 3.5f : 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // sol con la luna desplazada segun el valor: a mas valor, mas corona libre
    const float rb = tr * 0.58f;
    glow (g, { cx, cy }, rb * (1.5f + 0.5f * pos), col, 0.16f + 0.22f * pos);
    g.setGradientFill (juce::ColourGradient (col.brighter (0.4f), cx - rb * 0.3f, cy - rb * 0.3f, col.darker (0.6f), cx + rb, cy + rb, true));
    g.fillEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    const float off = rb * (0.15f + 0.85f * pos);
    const float mx = cx + std::sin (ang) * off * 0.6f, my = cy - std::cos (ang) * off * 0.6f;
    g.setColour (juce::Colour (0xff05050c)); g.fillEllipse (mx - rb * 0.97f, my - rb * 0.97f, rb * 1.94f, rb * 1.94f);
    g.setColour (col.withAlpha (0.25f)); g.drawEllipse (mx - rb * 0.97f, my - rb * 0.97f, rb * 1.94f, rb * 1.94f, 0.8f);
    // marcador en el anillo
    const juce::Point<float> head (cx + std::sin (ang) * tr, cy - std::cos (ang) * tr);
    glow (g, head, big ? 13.0f : 9.0f, col, 0.9f);
    const float hr = big ? 3.2f : 2.4f;
    g.setColour (juce::Colours::white); g.fillEllipse (head.x - hr, head.y - hr, 2 * hr, 2 * hr);
}

void LnF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (b.isMouseOver (true) ? C::sun : C::edge.brighter (0.4f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    juce::Path tri; const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (C::sun); g.fillPath (tri);
}
void LnF::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (14, 0, b.getWidth() - 36, b.getHeight()); l.setFont (getComboBoxFont (b)); }
juce::Font LnF::getComboBoxFont (juce::ComboBox&) { return sans (14.0f); }
juce::Font LnF::getPopupMenuFont() { return sans (14.0f); }
void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h) { g.fillAll (C::deep); g.setColour (C::edge); g.drawRect (0, 0, w, h); }
void LnF::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool)
{
    auto r = vertical ? juce::Rectangle<float> ((float) x + (float) w * 0.5f - 2.0f, (float) thumbStart, 4.0f, (float) thumbSize)
                      : juce::Rectangle<float> ((float) thumbStart, (float) y + (float) h * 0.5f - 2.0f, (float) thumbSize, 4.0f);
    g.setColour (C::sun.withAlpha (over ? 0.6f : 0.3f)); g.fillRoundedRectangle (r, 2.0f);
}

//==============================================================================
struct Pill : juce::Button
{
    juce::Colour acc = C::sun; float fontH = 12.5f; bool lamp = true;
    Pill (const juce::String& t, bool toggles = true) : juce::Button (t) { setClickingTogglesState (toggles); }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float rad = r.getHeight() * 0.5f;
        const bool lit = getToggleState();
        if (lit) glow (g, r.getCentre(), r.getWidth() * 0.6f, acc, 0.16f);
        g.setColour (juce::Colours::black.withAlpha (down ? 0.6f : 0.42f)); g.fillRoundedRectangle (r, rad);
        g.setColour (lit ? acc : C::edge.brighter (over ? 0.7f : 0.35f)); g.drawRoundedRectangle (r, rad, lit ? 1.5f : 1.0f);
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

// Boton de accion (no se queda encendido)
struct Action : juce::Button
{
    juce::Colour acc = C::sun; bool primary = false;
    explicit Action (const juce::String& t) : juce::Button (t) {}
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float rad = r.getHeight() * 0.5f;
        if (primary)
        {
            glow (g, r.getCentre(), r.getWidth() * 0.55f, acc, over ? 0.28f : 0.18f);
            g.setGradientFill (juce::ColourGradient (acc.withAlpha (down ? 0.5f : 0.38f), r.getX(), r.getY(), acc.darker (0.6f).withAlpha (0.5f), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, rad);
            g.setColour (acc); g.drawRoundedRectangle (r, rad, 1.4f);
        }
        else
        {
            g.setColour (juce::Colours::black.withAlpha (down ? 0.6f : 0.42f)); g.fillRoundedRectangle (r, rad);
            g.setColour (over ? acc : C::edge.brighter (0.5f)); g.drawRoundedRectangle (r, rad, 1.0f);
        }
        g.setColour (isEnabled() ? (primary ? juce::Colours::white : (over ? C::text : C::dim)) : C::faint);
        g.setFont (sans (12.5f, primary)); g.drawFittedText (getButtonText(), getLocalBounds().reduced (6, 0), juce::Justification::centred, 1);
    }
};

struct Knob : juce::Component
{
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String title; std::function<juce::String (float)> fmt; juce::Colour col; bool side;
    Knob (APVTS& st, const juce::String& id, juce::String t, juce::Colour c, bool sideLabel, std::function<juce::String (float)> f)
        : title (std::move (t)), fmt (std::move (f)), col (c), side (sideLabel)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (kPi * 1.22f, kPi * 2.78f, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, c);
        slider.setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        att = std::make_unique<APVTS::SliderAttachment> (st, id, slider);
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (st.getParameter (id)))
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        slider.onValueChange = [this] { repaint(); };
        addAndMakeVisible (slider);
    }
    void resized() override
    {
        if (side) { auto r = getLocalBounds(); slider.setBounds (r.removeFromLeft (std::min (r.getHeight(), 64))); }
        else slider.setBounds (getLocalBounds().withTrimmedBottom (36));
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds();
        if (side) { r = r.withTrimmedLeft (slider.getRight() + 4); r = r.withSizeKeepingCentre (r.getWidth(), 36); }
        else r = r.removeFromBottom (36);
        const auto j = side ? juce::Justification::centredLeft : juce::Justification::centred;
        g.setFont (sans (13.0f, true)); g.setColour (isEnabled() ? C::text : C::faint);
        g.drawText (title, r.removeFromTop (18), j, false);
        g.setFont (sans (12.5f)); g.setColour (isEnabled() ? col.interpolatedWith (C::text, 0.3f) : C::faint);
        g.drawText (fmt ((float) slider.getValue()), r, side ? juce::Justification::topLeft : juce::Justification::centredTop, false);
    }
};

//==============================================================================
// Lecturas en vivo, suavizadas para la vista
struct Live
{
    std::array<float, ecl::numBands> voice {}, beat {}, mask {}, cut {};
    float clarB = 0, clarA = 0, cutAvg = 0;
    bool voiceOn = false;
    Live() { voice.fill (-100); beat.fill (-100); mask.fill (-100); }
    void update (const ecl::Engine& e)
    {
        for (int b = 0; b < ecl::numBands; ++b)
        {
            const size_t i = (size_t) b;
            auto sm = [] (float& d, float v, float up, float dn) { d += (v - d) * (v > d ? up : dn); };
            sm (voice[i], e.liveVoice[i].load(), 0.6f, 0.2f);
            sm (beat[i], e.liveBeat[i].load(), 0.6f, 0.2f);
            sm (mask[i], e.liveMask[i].load(), 0.6f, 0.2f);
            sm (cut[i], e.liveCut[i].load(), 0.7f, 0.3f);
        }
        clarB += (e.liveClarBefore.load() - clarB) * 0.2f;
        clarA += (e.liveClarAfter.load() - clarA) * 0.2f;
        cutAvg += (e.liveCutAvg.load() - cutAvg) * 0.3f;
        voiceOn = e.liveVoiceOn.load();
    }
};

//==============================================================================
// Mapa del eclipse: el beat como nebulosa (con la sombra que se le quita), la voz como corona dorada,
// puntos rojos donde el beat tapa la voz. Desde / Hasta se arrastran.
class EclipseMap : public juce::Component
{
public:
    TopEclipseProcessor& proc; Live& live;
    int drag = -1, hover = -1; float hoverX = -1.0f;
    static constexpr float fMin = 30.0f, fMax = 20000.0f, dbTop = -6.0f, dbBot = -96.0f;
    EclipseMap (TopEclipseProcessor& p, Live& l) : proc (p), live (l) {}
    float xOfF (float f) const { return (float) getWidth() * std::log (f / fMin) / std::log (fMax / fMin); }
    float fOfX (float x) const { return fMin * std::pow (fMax / fMin, juce::jlimit (0.0f, 1.0f, x / (float) getWidth())); }
    float yOfDb (float d) const { return (float) (getHeight() - 16) * (dbTop - juce::jlimit (dbBot, dbTop, d)) / (dbTop - dbBot); }
    float par (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    int handleAt (float x) const
    {
        if (std::abs (x - xOfF (par ("low"))) < 9.0f) return 0;
        if (std::abs (x - xOfF (par ("high"))) < 9.0f) return 1;
        return -1;
    }
    void mouseMove (const juce::MouseEvent& e) override
    {
        hover = handleAt (e.position.x); hoverX = e.position.x;
        setMouseCursor (hover >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; hoverX = -1.0f; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        drag = handleAt (e.position.x);
        if (drag >= 0) proc.apvts.getParameter (drag == 0 ? "low" : "high")->beginChangeGesture();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (drag < 0) return;
        auto* q = proc.apvts.getParameter (drag == 0 ? "low" : "high");
        float f = fOfX (e.position.x);
        f = drag == 0 ? juce::jlimit (20.0f, std::min (1000.0f, par ("high") / 1.5f), f) : juce::jlimit (std::max (1000.0f, par ("low") * 1.5f), 20000.0f, f);
        q->setValueNotifyingHost (q->convertTo0to1 (f));
        hoverX = e.position.x;
    }
    void mouseUp (const juce::MouseEvent&) override { if (drag >= 0) proc.apvts.getParameter (drag == 0 ? "low" : "high")->endChangeGesture(); drag = -1; }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int h = handleAt (e.position.x);
        if (h >= 0) { auto* q = proc.apvts.getParameter (h == 0 ? "low" : "high"); q->beginChangeGesture(); q->setValueNotifyingHost (q->getDefaultValue()); q->endChangeGesture(); }
    }

    juce::Path curve (const std::array<float, ecl::numBands>& v, float shift = 0.0f, const std::array<float, ecl::numBands>* sub = nullptr) const
    {
        juce::Path p;
        for (int b = 0; b < ecl::numBands; ++b)
        {
            const float x = xOfF (proc.engine.centre[(size_t) b]);
            const float d = v[(size_t) b] + shift - (sub != nullptr ? (*sub)[(size_t) b] : 0.0f);
            if (b == 0) { p.startNewSubPath (0.0f, yOfDb (d)); p.lineTo (x, yOfDb (d)); }
            else p.lineTo (x, yOfDb (d));
        }
        p.lineTo ((float) getWidth(), yOfDb (v[ecl::numBands - 1] + shift - (sub != nullptr ? (*sub)[ecl::numBands - 1] : 0.0f)));
        return p.createPathWithRoundedCorners (14.0f);
    }
    static juce::Path closeDown (juce::Path p, float W, float bottom) { p.lineTo (W, bottom); p.lineTo (0.0f, bottom); p.closeSubPath(); return p; }

    void paint (juce::Graphics& g) override
    {
        const float W = (float) getWidth(), H = (float) getHeight(), bottom = H - 16.0f;
        const float lo = par ("low"), hi = par ("high"), target = par ("target");
        // rejilla
        g.setFont (sans (10.5f));
        for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        {
            const float x = xOfF (f);
            g.setColour (juce::Colours::white.withAlpha (0.05f)); g.drawVerticalLine ((int) x, 0.0f, bottom);
            g.setColour (C::faint); g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), juce::Rectangle<float> (x - 20, H - 14, 40, 12), juce::Justification::centred, false);
        }
        for (float d : { -20.0f, -40.0f, -60.0f, -80.0f })
        {
            g.setColour (juce::Colours::white.withAlpha (0.04f)); g.drawHorizontalLine ((int) yOfDb (d), 0.0f, W);
            g.setColour (C::faint.withAlpha (0.8f)); g.drawText (juce::String ((int) d), juce::Rectangle<float> (2, yOfDb (d) - 12, 30, 11), juce::Justification::left, false);
        }
        // beat original (contorno tenue) y beat tras el eclipse (nebulosa)
        const auto beatP = curve (live.beat), afterP = curve (live.beat, 0.0f, &live.cut);
        juce::ColourGradient ng (C::violet.withAlpha (0.55f), 0.0f, yOfDb (-30.0f), C::cyan.withAlpha (0.06f), 0.0f, bottom, false);
        ng.addColour (0.5, C::violet.withAlpha (0.26f));
        g.setGradientFill (ng); g.fillPath (closeDown (afterP, W, bottom));
        // sombra: lo que se le quita al beat (entre el original y el resultado)
        {
            juce::Path shadow (beatP);
            for (int b = ecl::numBands - 1; b >= 0; --b)
            {
                const float x = xOfF (proc.engine.centre[(size_t) b]);
                shadow.lineTo (x, yOfDb (live.beat[(size_t) b] - live.cut[(size_t) b]));
            }
            shadow.lineTo (0.0f, yOfDb (live.beat[0] - live.cut[0]));
            shadow.closeSubPath();
            g.setColour (juce::Colour (0xff020208).withAlpha (0.75f)); g.fillPath (shadow);
            g.setColour (C::rose.withAlpha (0.18f)); g.fillPath (shadow);
        }
        g.setColour (C::violet.withAlpha (0.45f)); g.strokePath (beatP, juce::PathStrokeType (1.0f));
        g.setColour (C::cyan.withAlpha (0.85f)); g.strokePath (afterP, juce::PathStrokeType (1.4f));
        // fuera del rango: oscurecido
        g.setColour (juce::Colours::black.withAlpha (0.42f));
        g.fillRect (0.0f, 0.0f, xOfF (lo), bottom); g.fillRect (xOfF (hi), 0.0f, W - xOfF (hi), bottom);
        // voz: corona dorada (con halo)
        const auto voiceP = curve (live.voice);
        const float va = live.voiceOn ? 1.0f : 0.35f;
        g.setColour (C::corona.withAlpha (0.10f * va)); g.strokePath (voiceP, juce::PathStrokeType (10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (C::sun.withAlpha (0.22f * va)); g.strokePath (voiceP, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (C::sun.withAlpha (0.95f * va)); g.strokePath (voiceP, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        // donde el beat tapa la voz: brasas rojas sobre la linea de la voz
        float vPeak = -100.0f; for (auto v : live.voice) vPeak = std::max (vPeak, v);
        int worst = -1; float worstCut = 0.5f;
        for (int b = 0; b < ecl::numBands; ++b)
        {
            const size_t i = (size_t) b;
            const float x = xOfF (proc.engine.centre[i]);
            if (live.cut[i] > worstCut) { worstCut = live.cut[i]; worst = b; }
            if (! live.voiceOn || live.voice[i] < vPeak - 30.0f) continue;
            const float def = live.mask[i] + target - live.voice[i];
            if (def > 0.0f)
            {
                const float a = juce::jlimit (0.0f, 1.0f, def / 9.0f);
                glow (g, { x, yOfDb (live.voice[i]) }, 6.0f + 8.0f * a, C::rose, 0.35f + 0.5f * a);
            }
        }
        if (worst >= 0)
        {
            const float x = xOfF (proc.engine.centre[(size_t) worst]), y = yOfDb (live.beat[(size_t) worst] - live.cut[(size_t) worst]);
            g.setColour (C::rose); g.fillEllipse (x - 3, y - 3, 6, 6);
            g.setFont (sans (11.5f, true));
            const auto t = "-" + juce::String (live.cut[(size_t) worst], 1) + " dB  " + hzText (proc.engine.centre[(size_t) worst]);
            g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (juce::Rectangle<float> (x - 50, y + 8, 100, 17), 8.0f);
            g.setColour (C::rose.interpolatedWith (C::text, 0.4f)); g.drawText (t, juce::Rectangle<float> (x - 50, y + 8, 100, 17), juce::Justification::centred, false);
        }
        // tiradores Desde / Hasta
        for (int k = 0; k < 2; ++k)
        {
            const float f = k == 0 ? lo : hi, x = xOfF (f);
            const bool hot = hover == k || drag == k;
            g.setColour (C::sun.withAlpha (hot ? 0.9f : 0.45f)); g.drawLine (x, 0.0f, x, bottom, hot ? 2.0f : 1.2f);
            glow (g, { x, 12.0f }, hot ? 12.0f : 8.0f, C::sun, 0.8f);
            g.setColour (juce::Colours::white); g.fillEllipse (x - 3.5f, 8.5f, 7, 7);
            g.setFont (sans (11.0f, true)); g.setColour (C::sun);
            g.drawText ((k == 0 ? "Desde " : "Hasta ") + hzText (f), juce::Rectangle<float> (k == 0 ? x + 6 : x - 116, 4, 110, 15),
                        k == 0 ? juce::Justification::left : juce::Justification::right, false);
        }
        // lectura bajo el raton
        if (hoverX >= 0.0f && hover < 0)
        {
            const float f = fOfX (hoverX);
            int b = 0; while (b < ecl::numBands - 1 && proc.engine.centre[(size_t) b + 1] < f) ++b;
            const size_t i = (size_t) b;
            g.setColour (juce::Colours::white.withAlpha (0.18f)); g.drawVerticalLine ((int) hoverX, 0.0f, bottom);
            juce::String t = hzText (f) + U ("  \xe2\x80\xa2  voz ") + juce::String (juce::roundToInt (live.voice[i])) + U (" dB  \xe2\x80\xa2  beat ")
                           + juce::String (juce::roundToInt (live.beat[i])) + " dB";
            if (live.cut[i] > 0.3f) t << U ("  \xe2\x80\xa2  se quita ") << juce::String (live.cut[i], 1) << " dB";
            auto box = juce::Rectangle<float> (juce::jlimit (4.0f, W - 304.0f, hoverX - 150.0f), bottom - 44.0f, 300.0f, 20.0f);
            g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (box, 9.0f);
            g.setFont (sans (11.5f)); g.setColour (C::text); g.drawText (t, box, juce::Justification::centred, false);
            g.setColour (C::dim); g.setFont (sans (11.0f));
            g.drawText (ecl::instrumentAt (f, proc.genre()), box.translated (0, 20), juce::Justification::centred, false);
        }
    }
};

//==============================================================================
// Anillo de claridad: el valor con Top Eclipse y una marca con el valor sin el plugin
struct ClarityRing : juce::Component
{
    float before = 0, after = 0; bool active = false;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const float R = std::min (r.getWidth(), r.getHeight()) * 0.5f - 10.0f;
        const juce::Point<float> c = r.getCentre();
        const float a0 = kPi * 1.25f, a1 = kPi * 2.75f;
        juce::Path bg; bg.addCentredArc (c.x, c.y, R, R, 0, a0, a1, true);
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.strokePath (bg, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float vb = juce::jlimit (0.0f, 1.0f, before * 0.01f), va = juce::jlimit (0.0f, 1.0f, after * 0.01f);
        const auto col = after < 50 ? C::rose : after < 70 ? C::sun : C::mint;
        if (active)
        {
            juce::Path pb; pb.addCentredArc (c.x, c.y, R, R, 0, a0, a0 + (a1 - a0) * vb, true);
            g.setColour (C::dim.withAlpha (0.35f)); g.strokePath (pb, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            juce::Path pa; pa.addCentredArc (c.x, c.y, R, R, 0, a0, a0 + (a1 - a0) * va, true);
            g.setColour (col.withAlpha (0.2f)); g.strokePath (pa, juce::PathStrokeType (16.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (col); g.strokePath (pa, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            const float am = a0 + (a1 - a0) * va;
            glow (g, { c.x + std::sin (am) * R, c.y - std::cos (am) * R }, 12.0f, col, 0.9f);
        }
        // eclipse en el centro: corona que crece con la claridad
        const float rs = R * 0.42f;
        glow (g, c, rs * (1.4f + 0.9f * va), C::sun, active ? 0.35f : 0.12f);
        g.setColour (juce::Colour (0xff05050c)); g.fillEllipse (c.x - rs, c.y - rs, 2 * rs, 2 * rs);
        g.setColour (C::sun.withAlpha (0.5f)); g.drawEllipse (c.x - rs, c.y - rs, 2 * rs, 2 * rs, 1.0f);
        g.setFont (sans (30.0f, true)); g.setColour (active ? C::text : C::faint);
        g.drawText (active ? juce::String (juce::roundToInt (after)) : juce::String ("--"), juce::Rectangle<float> (c.x - 50, c.y - 20, 100, 32), juce::Justification::centred, false);
        g.setFont (sans (10.5f)); g.setColour (C::dim);
        g.drawText ("de 100", juce::Rectangle<float> (c.x - 50, c.y + 10, 100, 14), juce::Justification::centred, false);
    }
};

//==============================================================================
class MainView : public juce::Component
{
public:
    static constexpr int W = TopEclipseEditor::baseW, H = TopEclipseEditor::baseH;
    TopEclipseProcessor& proc;
    juce::Image space;
    float clock = 0.0f;
    Live live;
    EclipseMap map;
    ClarityRing ring;
    Knob amount, target, depth, attack, release, sides, low, high, smooth, sens, out;
    Pill power { "Encendido" }, delta { "Escuchar lo que se quita" }, tabLocal { "IA local", false }, tabClaude { "Claude", false };
    Action apply { "Aplicar sugerencias" }, renew { U ("Nuevo an\xc3\xa1lisis") }, ask { "Preguntar a Claude" }, key { "Clave API" };
    std::unique_ptr<APVTS::ButtonAttachment> powAtt, deltaAtt;
    juce::ComboBox presets, genreBox;
    std::unique_ptr<APVTS::ComboBoxAttachment> genreAtt;
    juce::TextEditor tipsBox;
    ecl::Advice advice;
    int tab = 0, adviceTimer = 0;
    juce::String shownText;
    const juce::Rectangle<float> mapR { 20, 70, 700, 300 }, nowR { 20, 378, 700, 40 }, knobsR { 20, 426, 700, 158 },
                                 footR { 20, 592, 700, 72 }, copR { 732, 70, 328, 594 };

    explicit MainView (TopEclipseProcessor& p)
        : proc (p), space (makeSpace (W, H)), map (p, live),
          amount  (p.apvts, "amount",  "Espacio",     C::sun,    false, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; }),
          target  (p.apvts, "target",  "Claridad",    C::mint,   false, [] (float v) { return "+" + juce::String (v, 1) + " dB"; }),
          depth   (p.apvts, "depth",   "Profundidad", C::rose,   false, [] (float v) { return "-" + juce::String (v, 1) + " dB"; }),
          attack  (p.apvts, "attack",  "Ataque",      C::cyan,   false, [] (float v) { return juce::String (v, v < 10 ? 1 : 0) + " ms"; }),
          release (p.apvts, "release", U ("Liberaci\xc3\xb3n"), C::cyan, false, [] (float v) { return juce::String (juce::roundToInt (v)) + " ms"; }),
          sides   (p.apvts, "sides",   "Lados",       C::violet, false, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; }),
          low     (p.apvts, "low",     "Desde",       C::corona, false, [] (float v) { return hzText (v); }),
          high    (p.apvts, "high",    "Hasta",       C::corona, false, [] (float v) { return hzText (v); }),
          smooth  (p.apvts, "smooth",  "Suavidad",    C::ice,    true,  [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; }),
          sens    (p.apvts, "sens",    "Sensibilidad", C::ice,   true,  [] (float v) { return juce::String (juce::roundToInt (v)) + " dBFS"; }),
          out     (p.apvts, "out",     "Salida",      C::ice,    true,  [] (float v) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; })
    {
        addAndMakeVisible (map); addAndMakeVisible (ring);
        amount.slider.setTooltip (U ("Cu\xc3\xa1nto espacio abre para la voz (0 = nada, 100 = todo lo que hace falta)."));
        target.slider.setTooltip (U ("Cu\xc3\xa1ntos dB debe quedar la voz por encima del beat en cada zona. M\xc3\xa1s = voz m\xc3\xa1s al frente."));
        depth.slider.setTooltip (U ("Lo m\xc3\xa1ximo que se puede bajar el beat en una zona. Protege el beat de cortes grandes."));
        attack.slider.setTooltip (U ("Qu\xc3\xa9 tan r\xc3\xa1pido se abre el espacio cuando empieza a sonar la voz."));
        release.slider.setTooltip (U ("Qu\xc3\xa9 tan r\xc3\xa1pido vuelve el beat cuando la voz para. Corto = flow r\xc3\xa1pido."));
        sides.slider.setTooltip (U ("La voz vive en el centro. Con 0 % solo se toca el centro del beat y la anchura queda intacta."));
        low.slider.setTooltip (U ("Por debajo de esta frecuencia no se toca nada (protege el sub del 808). Tambi\xc3\xa9n se arrastra en el mapa."));
        high.slider.setTooltip (U ("Por encima de esta frecuencia no se toca nada (protege el aire y los hi-hats). Tambi\xc3\xa9n se arrastra en el mapa."));
        smooth.slider.setTooltip (U ("Suaviza el corte entre zonas vecinas: m\xc3\xa1s natural, menos preciso."));
        sens.slider.setTooltip (U ("Por debajo de este nivel la voz se trata como silencio (no se abre espacio con respiraciones o ruido)."));
        out.slider.setTooltip (U ("Volumen de salida."));
        for (juce::Component* c : { (juce::Component*) &amount, (juce::Component*) &target, (juce::Component*) &depth, (juce::Component*) &attack,
                                    (juce::Component*) &release, (juce::Component*) &sides, (juce::Component*) &low, (juce::Component*) &high,
                                    (juce::Component*) &smooth, (juce::Component*) &sens, (juce::Component*) &out, (juce::Component*) &power,
                                    (juce::Component*) &delta, (juce::Component*) &tabLocal, (juce::Component*) &tabClaude, (juce::Component*) &apply,
                                    (juce::Component*) &renew, (juce::Component*) &ask, (juce::Component*) &key })
            addAndMakeVisible (c);
        power.acc = C::sun; delta.acc = C::rose;
        tabLocal.lamp = tabClaude.lamp = false; tabLocal.acc = C::sun; tabClaude.acc = C::corona;
        apply.primary = true;
        power.setTooltip (U ("Apagado = beat original (con el mismo retraso, para comparar sin saltos)."));
        delta.setTooltip (U ("Escucha solo lo que se le quita al beat. Si oyes la melod\xc3\xad" "a clara, est\xc3\xa1s quitando demasiado."));
        powAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "power", power);
        deltaAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "delta", delta);
        tabLocal.onClick = [this] { setTab (0); };
        tabClaude.onClick = [this] { setTab (1); };
        apply.setTooltip (U ("Pone en el plugin los ajustes que propone el Copiloto."));
        renew.setTooltip (U ("Borra lo escuchado y empieza a escuchar de nuevo (por ejemplo, en otra parte de la canci\xc3\xb3n)."));
        ask.setTooltip (U ("Env\xc3\xad" "a el an\xc3\xa1lisis a Claude por internet y te devuelve consejos (necesita tu clave de API de Anthropic)."));
        key.setTooltip (U ("Pega tu clave de API de Anthropic (console.anthropic.com). Se guarda solo en este ordenador."));
        apply.onClick = [this]
        {
            if (tab == 0) proc.applySettings (advice.settings);
            else proc.applySettings (proc.getClaudeSettings());
        };
        renew.onClick = [this] { proc.resetAnalysis(); adviceTimer = 0; };
        ask.onClick = [this] { proc.askClaude(); };
        key.onClick = [this] { askForKey(); };

        for (int i = 0; i < p.getNumPrograms(); ++i) presets.addItem (p.getProgramName (i), i + 1);
        presets.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
        presets.onChange = [this] { if (presets.getSelectedId() > 0) proc.setCurrentProgram (presets.getSelectedId() - 1); };
        addAndMakeVisible (presets);
        genreBox.addItemList (ecl::genreNames(), 1);
        genreAtt = std::make_unique<APVTS::ComboBoxAttachment> (p.apvts, "genre", genreBox);
        genreBox.setTooltip (U ("El g\xc3\xa9nero cambia c\xc3\xb3mo nombra los instrumentos y qu\xc3\xa9 ajustes propone el Copiloto."));
        genreBox.onChange = [this] { adviceTimer = 0; };
        addAndMakeVisible (genreBox);

        tipsBox.setMultiLine (true, true); tipsBox.setReadOnly (true); tipsBox.setCaretVisible (false);
        tipsBox.setScrollbarsShown (true); tipsBox.setPopupMenuEnabled (false);
        tipsBox.setFont (sans (13.5f)); tipsBox.setIndents (2, 2);
        addAndMakeVisible (tipsBox);
        setSize (W, H);
        setTab (0);
        refreshAdvice();
    }

    void setTab (int t)
    {
        tab = t;
        tabLocal.setToggleState (tab == 0, juce::dontSendNotification);
        tabClaude.setToggleState (tab == 1, juce::dontSendNotification);
        ask.setVisible (tab == 1); key.setVisible (tab == 1); renew.setVisible (tab == 0);
        updateText();
    }

    void askForKey()
    {
        auto* w = new juce::AlertWindow (U ("Clave de API de Anthropic"),
                                         U ("Crea una clave en console.anthropic.com (se paga aparte, por uso) y p\xc3\xa9gala aqu\xc3\xad.\nSe guarda solo en este ordenador."),
                                         juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("key", TopEclipseProcessor::loadApiKey(), "sk-ant-...", true);
        w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([w] (int r)
        {
            if (r == 1) TopEclipseProcessor::saveApiKey (w->getTextEditorContents ("key"));
        }), true);
    }

    void refreshAdvice() { advice = proc.localAdvice(); updateText(); }

    juce::String currentText() const
    {
        if (tab == 0)
        {
            juce::String t;
            for (auto& s : advice.tips) t << U ("\xe2\x80\xa2 ") << s << "\n\n";
            return t.trimEnd();
        }
        switch (proc.askState.load())
        {
            case TopEclipseProcessor::AskState::running: return U ("Pensando... (Claude est\xc3\xa1 revisando el an\xc3\xa1lisis)");
            case TopEclipseProcessor::AskState::idle:
                return U ("Opcional: pulsa Clave API una vez y luego Preguntar a Claude. Claude recibe el an\xc3\xa1lisis del Copiloto (no el audio) "
                          "y te devuelve consejos para la mezcla y ajustes que puedes aplicar.");
            default: return proc.getClaudeText();
        }
    }
    void updateText()
    {
        const auto t = currentText();
        if (t != shownText) { shownText = t; tipsBox.setText (t, false); }
        apply.setEnabled (tab == 0 ? ! advice.settings.empty() : ! proc.getClaudeSettings().empty());
    }

    void resized() override
    {
        presets.setBounds (380, 18, 250, 30);
        power.setBounds (942, 18, 118, 30);
        map.setBounds (mapR.toNearestInt().withTrimmedTop (34).reduced (12, 6));
        const float kw = (knobsR.getWidth() - 16.0f) / 8.0f;
        int i = 0;
        for (auto* k : { &amount, &target, &depth, &attack, &release, &sides, &low, &high })
            k->setBounds ((int) (knobsR.getX() + 8.0f + kw * (float) i++), (int) knobsR.getY() + 36, (int) kw, 116);
        smooth.setBounds ((int) footR.getX() + 12, (int) footR.getY() + 6, 170, 60);
        sens.setBounds ((int) footR.getX() + 186, (int) footR.getY() + 6, 190, 60);
        delta.setBounds ((int) footR.getX() + 384, (int) footR.getY() + 22, 170, 28);
        out.setBounds ((int) footR.getRight() - 150, (int) footR.getY() + 6, 144, 60);
        // copiloto
        const int cx = (int) copR.getX(), cy = (int) copR.getY(), cw = (int) copR.getWidth();
        tabLocal.setBounds (cx + cw - 172, cy + 10, 78, 26);
        tabClaude.setBounds (cx + cw - 90, cy + 10, 78, 26);
        ring.setBounds (cx + 14, cy + 44, 150, 150);
        genreBox.setBounds (cx + 16, cy + 228, cw - 32, 30);
        tipsBox.setBounds (cx + 14, cy + 292, cw - 28, 226);
        apply.setBounds (cx + 14, cy + 530, cw - 28, 28);
        renew.setBounds (cx + 14, cy + 562, cw - 28, 24);
        ask.setBounds (cx + 14, cy + 562, (cw - 34) / 2 + 30, 24);
        key.setBounds (cx + 14 + (cw - 34) / 2 + 36, cy + 562, (cw - 34) / 2 - 30, 24);
    }

    void tick()
    {
        clock += 1.0f / 30.0f;
        live.update (proc.engine);
        ring.before = live.clarB; ring.after = live.clarA; ring.active = proc.sidechainActive() && (live.clarA > 0.5f);
        ring.repaint();
        if (--adviceTimer <= 0) { adviceTimer = 45; refreshAdvice(); }
        else updateText();
        if (presets.getSelectedId() != proc.getCurrentProgram() + 1) presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
        repaint();
    }

    // Frase en vivo: el choque mas fuerte en este momento, en palabras
    juce::String nowSentence (juce::Colour& col) const
    {
        if (proc.apvts.getRawParameterValue ("power")->load() < 0.5f) { col = C::faint; return U ("Apagado: el beat pasa tal cual."); }
        if (! proc.sidechainActive()) { col = C::rose; return U ("No llega la voz: conecta la pista de la voz al sidechain (ver Copiloto)."); }
        if (! live.voiceOn) { col = C::dim; return U ("Sin voz ahora mismo: el beat suena completo."); }
        int worst = -1; float best = 0.8f;
        for (int b = 0; b < ecl::numBands; ++b) if (live.cut[(size_t) b] > best) { best = live.cut[(size_t) b]; worst = b; }
        if (worst < 0) { col = C::mint; return U ("La voz est\xc3\xa1 libre: no hace falta quitarle nada al beat."); }
        const float f = proc.engine.centre[(size_t) worst];
        auto who = ecl::instrumentAt (f, proc.genre());
        col = C::sun;
        return U ("Ahora: ") + who + ecl::coversWord (who) + ecl::hzWords (f) + U (". Le quito ") + juce::String (best, 1).replaceCharacter ('.', ',') + " dB.";
    }

    void paint (juce::Graphics& g) override
    {
        g.drawImageAt (space, 0, 0);
        paintHeader (g);
        glass (g, mapR); glass (g, nowR, C::corona, 12.0f); glass (g, knobsR); glass (g, footR); glass (g, copR, C::corona);
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText ("Mapa del eclipse", mapR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (10).withHeight (20), juce::Justification::left);
        // leyenda
        auto legend = [&g] (float x, float y, juce::Colour c, const juce::String& t)
        {
            g.setColour (c); g.fillRoundedRectangle (x, y + 6, 14, 3, 1.5f);
            g.setFont (sans (11.5f)); g.setColour (C::dim); g.drawText (t, juce::Rectangle<float> (x + 19, y, 120, 15), juce::Justification::left, false);
        };
        legend (mapR.getX() + 160, mapR.getY() + 12, C::sun, "Voz");
        legend (mapR.getX() + 220, mapR.getY() + 12, C::cyan, U ("Beat (resultado)"));
        legend (mapR.getX() + 342, mapR.getY() + 12, C::rose.withAlpha (0.7f), U ("Lo que se quita"));
        legend (mapR.getX() + 466, mapR.getY() + 12, C::rose, U ("Choque"));
        g.setFont (sans (11.0f)); g.setColour (C::faint);
        g.drawText (U ("arrastra Desde / Hasta"), juce::Rectangle<float> (mapR.getRight() - 160, mapR.getY() + 12, 146, 15), juce::Justification::right, false);
        // frase en vivo
        juce::Colour sc; const auto s = nowSentence (sc);
        glow (g, { nowR.getX() + 22, nowR.getCentreY() }, 12.0f, sc, 0.8f);
        g.setColour (juce::Colours::white); g.fillEllipse (nowR.getX() + 19, nowR.getCentreY() - 3, 6, 6);
        g.setFont (sans (14.5f, true)); g.setColour (sc.interpolatedWith (C::text, 0.35f));
        g.drawFittedText (s, nowR.toNearestInt().withTrimmedLeft (38).withTrimmedRight (120), juce::Justification::centredLeft, 1);
        g.setFont (sans (11.0f)); g.setColour (C::dim);
        g.drawText ("Espacio abierto", juce::Rectangle<float> (nowR.getRight() - 118, nowR.getY() + 5, 106, 13), juce::Justification::right, false);
        g.setFont (sans (15.0f, true)); g.setColour (C::sun);
        g.drawText ("-" + juce::String (live.cutAvg, 1) + " dB", juce::Rectangle<float> (nowR.getRight() - 118, nowR.getY() + 18, 106, 18), juce::Justification::right, false);

        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText ("Control del espacio", knobsR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (10).withHeight (20), juce::Justification::left);
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawText (U ("solo se baja lo necesario para que la voz quede por encima"), knobsR.toNearestInt().withTrimmedLeft (170).withTrimmedTop (12).withHeight (18), juce::Justification::left);
        paintCopilot (g);
    }

    void paintCopilot (juce::Graphics& g)
    {
        const float x = copR.getX(), y = copR.getY(), w = copR.getWidth();
        // icono: estrella-guia
        const juce::Point<float> ic (x + 24, y + 23);
        glow (g, ic, 14.0f, C::sun, 0.6f + 0.3f * std::sin (clock * 2.0f));
        juce::Path star; star.addStar (ic, 4, 2.0f, 8.0f, clock * 0.4f);
        g.setColour (juce::Colours::white); g.fillPath (star);
        g.setFont (sans (15.0f, true)); g.setColour (C::text);
        g.drawText ("Copiloto IA", juce::Rectangle<float> (x + 38, y + 12, 120, 22), juce::Justification::left, false);
        // claridad
        g.setFont (sans (13.0f, true)); g.setColour (C::text);
        g.drawText ("Claridad de la voz", juce::Rectangle<float> (x + 172, y + 62, w - 184, 18), juce::Justification::left, false);
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawFittedText (U ("Cu\xc3\xa1nto se entienden las palabras sobre el beat (0 a 100)."), juce::Rectangle<int> ((int) x + 172, (int) y + 82, (int) w - 184, 30), juce::Justification::topLeft, 2);
        const bool act = ring.active;
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawText ("Sin Top Eclipse", juce::Rectangle<float> (x + 172, y + 122, w - 184, 14), juce::Justification::left, false);
        g.setFont (sans (17.0f, true)); g.setColour (C::dim.brighter (0.2f));
        g.drawText (act ? juce::String (juce::roundToInt (live.clarB)) : juce::String ("--"), juce::Rectangle<float> (x + 172, y + 136, 60, 20), juce::Justification::left, false);
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawText ("Con Top Eclipse", juce::Rectangle<float> (x + 172, y + 160, w - 184, 14), juce::Justification::left, false);
        g.setFont (sans (17.0f, true)); g.setColour (C::mint);
        juce::String gain = act ? juce::String (juce::roundToInt (live.clarA)) : juce::String ("--");
        if (act && live.clarA - live.clarB >= 1.0f) gain << "  (+" << juce::roundToInt (live.clarA - live.clarB) << ")";
        g.drawText (gain, juce::Rectangle<float> (x + 172, y + 174, w - 184, 20), juce::Justification::left, false);
        // genero + estado del analisis
        g.setFont (sans (11.5f, true)); g.setColour (C::dim);
        g.drawText (U ("G\xc3\xa9nero de la canci\xc3\xb3n"), juce::Rectangle<float> (x + 18, y + 208, w - 36, 16), juce::Justification::left, false);
        const auto snap = ecl::Snapshot::from (proc.engine);
        const float prog = juce::jlimit (0.0f, 1.0f, snap.voiceSec / 8.0f);
        auto bar = juce::Rectangle<float> (x + 16, y + 270, w - 32, 4);
        g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (bar, 2.0f);
        g.setColour ((prog >= 1.0f ? C::mint : C::sun).withAlpha (0.85f)); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * prog), 2.0f);
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        juce::String st = tab == 1 ? U ("Consejos de Claude (por internet, opcional)")
                        : (prog < 1.0f ? U ("Escuchando la voz: ") + juce::String (juce::roundToInt (snap.voiceSec)) + U (" de 8 s")
                                       : U ("Escuch\xc3\xa9 ") + juce::String (juce::roundToInt (snap.voiceSec)) + U (" s de voz \xe2\x80\xa2 ") + advice.summary);
        g.drawFittedText (st, juce::Rectangle<int> ((int) x + 16, (int) y + 276, (int) w - 32, 14), juce::Justification::left, 1);
    }

    void paintHeader (juce::Graphics& g)
    {
        // logo: eclipse con anillo de diamante; la corona respira con el espacio que se abre
        const juce::Point<float> lc (44, 36);
        const float k = juce::jlimit (0.0f, 1.0f, live.cutAvg / 6.0f);
        glow (g, lc, 30.0f + 8.0f * k, C::corona, 0.30f + 0.3f * k);
        for (int i = 0; i < 16; ++i)
        {
            const float a = (float) i / 16.0f * k2Pi + clock * 0.15f, len = 15.0f + 5.0f * std::sin (clock * 1.7f + (float) i * 1.3f) + 6.0f * k;
            g.setColour (C::sun.withAlpha (0.18f + 0.2f * k));
            g.drawLine (lc.x + std::cos (a) * 12.0f, lc.y + std::sin (a) * 12.0f, lc.x + std::cos (a) * len, lc.y + std::sin (a) * len, 1.0f);
        }
        g.setColour (C::sun); g.drawEllipse (lc.x - 12, lc.y - 12, 24, 24, 1.6f);
        g.setColour (juce::Colour (0xff04040a)); g.fillEllipse (lc.x - 11, lc.y - 11, 22, 22);
        const juce::Point<float> dia (lc.x + 8.5f, lc.y - 8.5f);
        glow (g, dia, 9.0f, juce::Colours::white, 0.9f);
        g.setColour (juce::Colours::white); g.fillEllipse (dia.x - 2, dia.y - 2, 4, 4);
        auto f = sans (25.0f, true); f.setExtraKerningFactor (0.05f);
        g.setFont (f); g.setColour (C::text); g.drawText ("Top Eclipse", 78, 14, 260, 28, juce::Justification::left);
        g.setFont (sans (12.0f)); g.setColour (C::dim);
        g.drawText (U ("Espacio para la voz \xe2\x80\xa2 AnalogHM \xe2\x80\xa2 Dj Pava Hm Music"), 79, 41, 300, 16, juce::Justification::left);
        // estado del sidechain
        const bool sc = proc.sidechainActive();
        const auto col = sc ? C::mint : C::rose;
        auto r = juce::Rectangle<float> (652, 18, 278, 30);
        g.setColour (juce::Colours::black.withAlpha (0.42f)); g.fillRoundedRectangle (r, 15.0f);
        g.setColour (col.withAlpha (0.8f)); g.drawRoundedRectangle (r, 15.0f, 1.0f);
        glow (g, { r.getX() + 16, r.getCentreY() }, 9.0f, col, sc && live.voiceOn ? 0.95f : 0.5f);
        g.setColour (juce::Colours::white); g.fillEllipse (r.getX() + 13.5f, r.getCentreY() - 2.5f, 5, 5);
        g.setFont (sans (12.5f, true)); g.setColour (col.interpolatedWith (C::text, 0.4f));
        g.drawText (sc ? (live.voiceOn ? U ("Voz conectada \xe2\x80\xa2 cantando") : U ("Voz conectada \xe2\x80\xa2 en silencio"))
                       : U ("Conecta la voz al sidechain"), r.withTrimmedLeft (28), juce::Justification::centredLeft, false);
    }
};
} // namespace eclui

//==============================================================================
TopEclipseEditor::TopEclipseEditor (TopEclipseProcessor& p) : juce::AudioProcessorEditor (p)
{
    setLookAndFeel (&lnf);
    view = std::make_unique<eclui::MainView> (p);
    addAndMakeVisible (*view);
    setResizable (true, true);
    setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 3 / 2, baseH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);
    startTimerHz (30);
}
TopEclipseEditor::~TopEclipseEditor() { stopTimer(); setLookAndFeel (nullptr); }
void TopEclipseEditor::tickNow() { view->tick(); }
void TopEclipseEditor::refreshAdviceNow() { view->refreshAdvice(); }
juce::String TopEclipseEditor::adviceText() const { return view->currentText(); }
void TopEclipseEditor::paint (juce::Graphics& g) { g.fillAll (eclui::C::voidc); }
void TopEclipseEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    view->setTransform (juce::AffineTransform::scale (s));
    view->setBounds (0, 0, baseW, baseH);
}
