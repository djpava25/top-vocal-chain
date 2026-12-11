#include "TopConstellationEditor.h"

namespace cstui
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi, k2Pi = juce::MathConstants<float>::twoPi;

namespace C
{
    const juce::Colour voidc { 0xff03040c }, deep { 0xff0c1028 }, edge { 0xff2f3558 },
                       text { 0xfff2f4ff }, dim { 0xffa4abcc }, faint { 0xff565d80 },
                       star { 0xffffe7a8 }, gold { 0xffffc757 }, violet { 0xff8d6bff }, cyan { 0xff53d8ff },
                       rose { 0xffff4f7e }, mint { 0xff5dffb4 }, ice { 0xffd6e4ff };
}
// color de cada rol (mismo orden que cst::roles())
static juce::Colour roleColour (int r)
{
    static const juce::Colour c[] = { juce::Colour (0xffffc757), juce::Colour (0xffffa14f), juce::Colour (0xffff5fd2), juce::Colour (0xffff4f6a),
                                      juce::Colour (0xffff7b54), juce::Colour (0xfff5e05a), juce::Colour (0xff53d8ff), juce::Colour (0xffa9c8ff),
                                      juce::Colour (0xff9d7bff), juce::Colour (0xffc6f25a), juce::Colour (0xff4fe0c8), juce::Colour (0xffdfe3f2) };
    return c[juce::jlimit (0, cst::numRoles - 1, r)];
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
static void glass (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour rim = C::cyan, float rad = 14.0f)
{
    g.setColour (juce::Colours::black.withAlpha (0.38f)); g.fillRoundedRectangle (r.translated (0, 3), rad);
    g.setGradientFill (juce::ColourGradient (C::deep.brighter (0.16f).withAlpha (0.74f), r.getX(), r.getY(), C::deep.withAlpha (0.9f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setGradientFill (juce::ColourGradient (rim.withAlpha (0.40f), r.getX(), r.getY(), C::violet.withAlpha (0.10f), r.getRight(), r.getBottom(), false));
    g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
}
static juce::String num (float v, int dec) { return dec <= 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, dec).replaceCharacter ('.', ','); }
static juce::String hzText (float f)
{
    return f >= 1000.0f ? num (f / 1000.0f, f >= 10000.0f ? 1 : 1) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz";
}
// estrella de 4 puntas (destello)
static void sparkle (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col, float rot = 0.0f)
{
    juce::Path s; s.addStar (c, 4, r * 0.22f, r, rot);
    g.setColour (col); g.fillPath (s);
}

//==============================================================================
// Fondo: cielo profundo con dos nebulosas (azul y violeta), polvo de estrellas y la Via Lactea en diagonal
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
                const float q = fbm (u * 2.2f, v * 2.0f, 41);
                const float n = fbm (u * 3.0f + 2.0f * q, v * 2.8f + 1.2f * q, 7);
                const float n2 = fbm (u * 4.2f + 5.0f, v * 3.6f + 2.0f * q, 77);
                const float band = std::exp (-sq ((v - 0.25f) - (u - 0.2f) * 0.55f) / 0.03f);        // via lactea
                const float blue = std::exp (-(sq (u - 0.22f) / 0.09f + sq (v - 0.55f) / 0.25f));
                const float vio = std::exp (-(sq (u - 0.86f) / 0.10f + sq (v - 0.30f) / 0.18f));
                const float a = juce::jlimit (0.0f, 1.0f, (n - 0.38f) * 2.4f) * (blue + 0.6f * band);
                const float b = juce::jlimit (0.0f, 1.0f, (n2 - 0.40f) * 2.6f) * vio;
                const float r = 4 + a * 40 + b * 120, gg = 6 + a * 80 + b * 40, bb = 16 + a * 170 + b * 190;
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r * 0.42f), (juce::uint8) juce::jmin (255.0f, gg * 0.42f), (juce::uint8) juce::jmin (255.0f, bb * 0.42f)));
            }
    }
    juce::Image img (juce::Image::RGB, W, H, true);
    juce::Graphics g (img);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
    juce::Random rnd (2026121119);
    for (int i = 0; i < 1600; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
        const float m = std::pow (rnd.nextFloat(), 3.2f), s = 0.5f + m * 1.6f, tint = rnd.nextFloat();
        const auto col = tint < 0.25f ? C::ice : tint < 0.35f ? juce::Colour (0xffffe2b8) : juce::Colours::white;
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
    setColour (juce::ComboBox::arrowColourId, C::cyan);
    setColour (juce::PopupMenu::backgroundColourId, C::deep);
    setColour (juce::PopupMenu::textColourId, C::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C::cyan.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, C::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf00c1028));
    setColour (juce::TooltipWindow::textColourId, C::text);
    setColour (juce::TooltipWindow::outlineColourId, C::edge);
    setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::textColourId, C::text);
    setColour (juce::TextEditor::highlightColourId, C::cyan.withAlpha (0.3f));
    setColour (juce::CaretComponent::caretColourId, C::cyan);
}

// Perilla "orbita": un anillo de luz con una estrella que da la vuelta y se enciende con el valor
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float R = (float) std::min (w, h) * 0.5f - 4.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId).withMultipliedAlpha (s.isEnabled() ? 1.0f : 0.35f);
    const float ang = a0 + pos * (a1 - a0), tr = R - 4.0f;
    const bool big = R > 30.0f;
    for (int i = 0; i <= 20; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 20.0f; const bool major = i % 5 == 0;
        const float r0 = tr + 2.0f, r1 = tr + (major ? 5.0f : 3.5f);
        g.setColour (juce::Colours::white.withAlpha (major ? 0.26f : 0.09f));
        g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0, cx + std::sin (a) * r1, cy - std::cos (a) * r1, 1.0f);
    }
    juce::Path bg; bg.addCentredArc (cx, cy, tr, tr, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.strokePath (bg, juce::PathStrokeType (big ? 5.0f : 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (ang - a0 > 0.005f)
    {
        juce::Path arc; arc.addCentredArc (cx, cy, tr, tr, 0, a0, ang, true);
        g.setColour (col.withAlpha (0.18f)); g.strokePath (arc, juce::PathStrokeType (big ? 12.0f : 9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (col.withMultipliedSaturation (0.6f), cx - tr, cy + tr, col, cx + tr, cy - tr, false));
        g.strokePath (arc, juce::PathStrokeType (big ? 3.2f : 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // planeta central con orbita interior
    const float rb = tr * 0.50f;
    glow (g, { cx, cy }, rb * (1.4f + 0.6f * pos), col, 0.10f + 0.20f * pos);
    g.setGradientFill (juce::ColourGradient (C::deep.brighter (0.5f), cx - rb * 0.4f, cy - rb * 0.4f, juce::Colour (0xff05060f), cx + rb, cy + rb, true));
    g.fillEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    g.setColour (col.withAlpha (0.35f)); g.drawEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb, 1.0f);
    const juce::Point<float> head (cx + std::sin (ang) * tr, cy - std::cos (ang) * tr);
    glow (g, head, big ? 13.0f : 9.0f, col, 0.9f);
    sparkle (g, head, big ? 7.0f : 5.0f, juce::Colours::white);
}

void LnF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (b.isMouseOver (true) ? C::cyan : C::edge.brighter (0.4f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    juce::Path tri; const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (C::cyan); g.fillPath (tri);
}
void LnF::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (12, 0, b.getWidth() - 32, b.getHeight()); l.setFont (getComboBoxFont (b)); }
juce::Font LnF::getComboBoxFont (juce::ComboBox&) { return sans (13.5f); }
juce::Font LnF::getPopupMenuFont() { return sans (14.0f); }
void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h) { g.fillAll (C::deep); g.setColour (C::edge); g.drawRect (0, 0, w, h); }
void LnF::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
}
void LnF::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& t)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (t.hasKeyboardFocus (true) ? C::cyan : C::edge.brighter (0.4f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
}

//==============================================================================
struct Pill : juce::Button
{
    juce::Colour acc = C::cyan;
    explicit Pill (const juce::String& t) : juce::Button (t) { setClickingTogglesState (true); }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float rad = r.getHeight() * 0.5f;
        const bool lit = getToggleState();
        if (lit) glow (g, r.getCentre(), r.getWidth() * 0.6f, acc, 0.16f);
        g.setColour (juce::Colours::black.withAlpha (down ? 0.6f : 0.42f)); g.fillRoundedRectangle (r, rad);
        g.setColour (lit ? acc : C::edge.brighter (over ? 0.7f : 0.35f)); g.drawRoundedRectangle (r, rad, lit ? 1.5f : 1.0f);
        const juce::Point<float> pl (r.getX() + rad, r.getCentreY());
        if (lit) glow (g, pl, 8.0f, acc, 0.8f);
        g.setColour (lit ? juce::Colours::white : C::faint); g.fillEllipse (pl.x - 2.5f, pl.y - 2.5f, 5, 5);
        g.setColour (lit ? acc.interpolatedWith (juce::Colours::white, 0.35f) : (over ? C::text : C::dim));
        g.setFont (sans (12.5f, lit)); g.drawFittedText (getButtonText(), getLocalBounds().withTrimmedLeft ((int) (rad * 1.6f)).reduced (4, 0), juce::Justification::centred, 1);
    }
};

struct Knob : juce::Component
{
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String title; std::function<juce::String (float)> fmt; juce::Colour col;
    Knob (APVTS& st, const juce::String& id, juce::String t, juce::Colour c, std::function<juce::String (float)> f, const juce::String& tip)
        : title (std::move (t)), fmt (std::move (f)), col (c)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (kPi * 1.22f, kPi * 2.78f, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, c);
        slider.setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        slider.setTooltip (tip);
        att = std::make_unique<APVTS::SliderAttachment> (st, id, slider);
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (st.getParameter (id)))
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        slider.onValueChange = [this] { repaint(); };
        addAndMakeVisible (slider);
    }
    void resized() override { slider.setBounds (getLocalBounds().withTrimmedBottom (34)); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().removeFromBottom (34);
        g.setFont (sans (12.5f, true)); g.setColour (C::text);
        g.drawText (title, r.removeFromTop (17), juce::Justification::centred, false);
        g.setFont (sans (12.0f)); g.setColour (col.interpolatedWith (C::text, 0.3f));
        g.drawText (fmt ((float) slider.getValue()), r, juce::Justification::centredTop, false);
    }
};

//==============================================================================
// Lo que la interfaz sabe de cada estrella de mi constelacion (leido del enlace, suavizado para la vista)
struct StarView
{
    bool alive = false, me = false;
    juce::String name;
    int role = 11, prio = 5;
    float level = -100.0f, centroid = 500.0f, cutAvg = 0.0f, harmDb = -100.0f;
    std::array<float, cst::numBands> band {}, cut {};
    std::array<float, cst::maxStars> yield {}, yieldHz {};
    juce::Point<float> pos;            // posicion suavizada en el mapa
    float appear = 0.0f;               // 0..1 aparece / desaparece suave
    juce::Colour colour() const { return roleColour (role); }
};

//==============================================================================
class MainView : public juce::Component
{
public:
    TopConstellationProcessor& proc;
    std::array<StarView, cst::maxStars> stars;
    std::array<float, cst::numBands> myBand {}, myCut {};
    std::array<float, cst::numRegions> myHarm {};
    float clock = 0.0f, cutAvg = 0.0f;
    int me = -1, groupCount = 0;
    juce::Image space;
    const juce::Rectangle<float> mapR { 16, 76, 560, 380 }, specR { 588, 76, 476, 380 }, nowR { 16, 464, 1048, 42 },
                                 idR { 16, 514, 330, 154 }, knobsR { 358, 514, 706, 154 };
    juce::Rectangle<float> skyR;      // zona util del mapa

    juce::ComboBox presets, listen, roleBox, groupBox;
    std::unique_ptr<APVTS::ComboBoxAttachment> listenAtt, groupAtt;
    std::unique_ptr<APVTS::ButtonAttachment> powerAtt;
    Pill power { "Encendido" };
    juce::TextEditor nameBox;
    juce::Slider prioSlider;
    std::unique_ptr<APVTS::SliderAttachment> prioAtt;
    Knob give, target, depth, attack, release, harm, colour, out;

    explicit MainView (TopConstellationProcessor& p)
        : proc (p),
          give    (p.apvts, "give", "Ceder", C::cyan, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; },
                   U ("Cu\xc3\xa1nto se aparta esta pista cuando tapa a una m\xc3\xa1s importante.")),
          target  (p.apvts, "target", "Claridad", C::gold, [] (float v) { return num (v, 1) + " dB"; },
                   U ("Cu\xc3\xa1nto por encima de esta pista queremos a la m\xc3\xa1s importante, en la zona donde chocan.")),
          depth   (p.apvts, "depth", U ("Profundidad"), C::rose, [] (float v) { return num (v, 1) + " dB"; },
                   U ("Lo m\xc3\xa1ximo que esta pista se puede quitar en una banda.")),
          attack  (p.apvts, "attack", "Ataque", C::violet, [] (float v) { return num (v, v < 10 ? 1 : 0) + " ms"; },
                   U ("Qu\xc3\xa9 tan r\xc3\xa1pido se aparta cuando empieza el choque.")),
          release (p.apvts, "release", U ("Liberaci\xc3\xb3n"), C::violet, [] (float v) { return juce::String (juce::roundToInt (v)) + " ms"; },
                   U ("Qu\xc3\xa9 tan r\xc3\xa1pido vuelve a sonar completa cuando el choque termina.")),
          harm    (p.apvts, "harm", U ("Arm\xc3\xb3nicos"), C::mint, [] (float v) { return v < 0.05f ? U ("Apagado") : num (v, v < 10.0f ? 1 : 0) + " %"; },
                   U ("Relleno (0 % = apagado; la mitad de la perilla cubre de 0 a 25 %, para dejarlo muy sutil): donde la pista se aparta se crean arm\xc3\xb3nicos sutiles de lo que se quit\xc3\xb3, para que no quede hueca.")),
          colour  (p.apvts, "colour", "Color", C::star, [] (float v) { return v < 34.0f ? U ("C\xc3\xa1lido") : v < 67.0f ? U ("Mixto") : U ("Brillante"); },
                   U ("C\xc3\xa1lido = arm\xc3\xb3nicos pares (redondo). Brillante = impares (con m\xc3\xa1s filo).")),
          out     (p.apvts, "out", "Salida", C::ice, [] (float v) { return (v > 0 ? "+" : "") + num (v, 1) + " dB"; }, U ("Volumen de salida de esta pista."))
    {
        space = makeSpace (TopConstellationEditor::baseW, TopConstellationEditor::baseH);
        skyR = mapR.withTrimmedTop (40).withTrimmedBottom (34).withTrimmedLeft (54).withTrimmedRight (26);
        for (auto* k : { &give, &target, &depth, &attack, &release, &harm, &colour, &out }) addAndMakeVisible (*k);

        for (int i = 0; i < p.getNumPrograms(); ++i) presets.addItem (p.getProgramName (i), i + 1);
        presets.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
        presets.onChange = [this] { if (presets.getSelectedId() > 0) proc.setCurrentProgram (presets.getSelectedId() - 1); };
        presets.setTooltip (U ("Presets: cambian c\xc3\xb3mo cede esta pista, nunca su rol ni su prioridad."));
        addAndMakeVisible (presets);

        listen.addItemList ({ U ("Escuchar: normal"), U ("Escuchar: lo que se quita"), U ("Escuchar: solo arm\xc3\xb3nicos") }, 1);
        listenAtt = std::make_unique<APVTS::ComboBoxAttachment> (p.apvts, "listen", listen);
        addAndMakeVisible (listen);

        power.setToggleState (true, juce::dontSendNotification);
        powerAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, "power", power);
        power.acc = C::mint;
        addAndMakeVisible (power);

        nameBox.setFont (sans (14.0f)); nameBox.setIndents (12, 6);
        nameBox.setText (p.userName(), false);
        nameBox.setTextToShowWhenEmpty (p.displayName(), C::faint);
        nameBox.setInputRestrictions (40);
        nameBox.onTextChange = [this] { proc.setUserName (nameBox.getText()); };
        nameBox.setTooltip (U ("Nombre de esta pista en el mapa. Si lo dejas vac\xc3\xado se usa el del DAW o el del rol."));
        addAndMakeVisible (nameBox);

        roleBox.addItemList (cst::roleNames(), 1);
        roleBox.setSelectedId (p.role() + 1, juce::dontSendNotification);
        roleBox.onChange = [this] { if (roleBox.getSelectedId() > 0) proc.setRoleWithPriority (roleBox.getSelectedId() - 1); };
        roleBox.setTooltip (U ("Qu\xc3\xa9 instrumento es esta pista. Define su zona (lo que la hace reconocible) y pone una prioridad t\xc3\xadpica."));
        addAndMakeVisible (roleBox);

        groupBox.addItemList (cst::groupNames(), 1);
        groupAtt = std::make_unique<APVTS::ComboBoxAttachment> (p.apvts, "group", groupBox);
        groupBox.setTooltip (U ("Solo las pistas de la misma constelaci\xc3\xb3n se reparten el espacio. \xc3\x9asalo para separar canciones o buses."));
        addAndMakeVisible (groupBox);

        prioSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        prioSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        prioSlider.setColour (juce::Slider::trackColourId, C::gold);
        prioSlider.setColour (juce::Slider::backgroundColourId, juce::Colours::white.withAlpha (0.08f));
        prioSlider.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        prioAtt = std::make_unique<APVTS::SliderAttachment> (p.apvts, "priority", prioSlider);
        prioSlider.setTooltip (U ("Prioridad: la pista con menos prioridad se aparta cuando tapa a una con m\xc3\xa1s."));
        prioSlider.onValueChange = [this] { repaint(); };
        addAndMakeVisible (prioSlider);

        setSize (TopConstellationEditor::baseW, TopConstellationEditor::baseH);
        tick();
    }

    void resized() override
    {
        presets.setBounds (338, 20, 222, 30);
        listen.setBounds (570, 20, 196, 30);
        power.setBounds (948, 20, 116, 30);
        const int ix = (int) idR.getX() + 104, iw = (int) idR.getWidth() - 118;
        nameBox.setBounds (ix, (int) idR.getY() + 14, iw, 28);
        roleBox.setBounds (ix, (int) idR.getY() + 48, iw, 28);
        prioSlider.setBounds (ix - 4, (int) idR.getY() + 82, iw - 44, 28);
        groupBox.setBounds (ix, (int) idR.getY() + 116, iw, 28);
        const float kw = (knobsR.getWidth() - 16.0f) / 8.0f;
        int i = 0;
        for (auto* k : { &give, &target, &depth, &attack, &release, &harm, &colour, &out })
            k->setBounds ((int) (knobsR.getX() + 8.0f + kw * (float) i++), (int) knobsR.getY() + 30, (int) kw, 118);
    }

    //==========================================================================
    void readLink()
    {
        auto& link = cst::Link::get();
        me = proc.starIndex();
        const int grp = (int) proc.apvts.getRawParameterValue ("group")->load();
        const auto now = juce::Time::getMillisecondCounter();
        groupCount = 0;
        for (int i = 0; i < cst::maxStars; ++i)
        {
            auto& v = stars[(size_t) i];
            const auto& s = link.star (i);
            const bool alive = s.alive (now) && s.group.load() == grp;
            v.me = i == me;
            v.alive = alive || (v.me && me >= 0);
            if (! v.alive) { v.appear = std::max (0.0f, v.appear - 0.12f); continue; }
            ++groupCount;
            v.name = s.getName();
            v.role = s.role.load(); v.prio = s.priority.load();
            v.level += (s.levelDb.load() - v.level) * 0.3f;
            v.cutAvg += (s.cutAvg.load() - v.cutAvg) * 0.3f;
            v.harmDb = s.harmDb.load();
            double wsum = 0.0, lsum = 0.0;
            for (int b = 0; b < cst::numBands; ++b)
            {
                const float d = s.bandDb[(size_t) b].load(), c = s.cutDb[(size_t) b].load();
                v.band[(size_t) b] += (d - v.band[(size_t) b]) * (d > v.band[(size_t) b] ? 0.6f : 0.2f);
                v.cut[(size_t) b] += (c - v.cut[(size_t) b]) * 0.4f;
                if (d > -80.0f)
                {
                    const double w = std::pow (10.0, d / 10.0);
                    wsum += w; lsum += w * std::log (proc.engine.centre[(size_t) b]);
                }
            }
            if (wsum > 0.0) v.centroid += ((float) std::exp (lsum / wsum) - v.centroid) * 0.15f;
            for (int j = 0; j < cst::maxStars; ++j) { v.yield[(size_t) j] = s.yieldTo[(size_t) j].load(); v.yieldHz[(size_t) j] = s.yieldHz[(size_t) j].load(); }
            v.appear = std::min (1.0f, v.appear + 0.15f);
        }
        if (me < 0) { stars[0].me = false; }
        // posiciones: x = frecuencia central de la pista, y = prioridad; luego se separan si se pisan
        std::array<juce::Point<float>, cst::maxStars> goal;
        for (int i = 0; i < cst::maxStars; ++i)
        {
            auto& v = stars[(size_t) i];
            const float fx = std::log (juce::jlimit (40.0f, 12000.0f, v.centroid) / 40.0f) / std::log (12000.0f / 40.0f);
            const float fy = 1.0f - ((float) v.prio - 1.0f) / 9.0f;
            goal[(size_t) i] = { skyR.getX() + 20.0f + fx * (skyR.getWidth() - 40.0f), skyR.getY() + 16.0f + fy * (skyR.getHeight() - 32.0f) };
        }
        for (int it = 0; it < 12; ++it)
            for (int i = 0; i < cst::maxStars; ++i)
                for (int j = i + 1; j < cst::maxStars; ++j)
                {
                    if (! stars[(size_t) i].alive || ! stars[(size_t) j].alive) continue;
                    auto d = goal[(size_t) j] - goal[(size_t) i];
                    float len = d.getDistanceFromOrigin();
                    if (len < 70.0f)
                    {
                        if (len < 0.01f) { d = { 1.0f, 0.3f }; len = 1.0f; }
                        const auto push = d / len * ((70.0f - len) * 0.5f);
                        goal[(size_t) i] -= { push.x, push.y * 0.4f }; goal[(size_t) j] += { push.x, push.y * 0.4f };
                    }
                }
        for (int i = 0; i < cst::maxStars; ++i)
        {
            auto& v = stars[(size_t) i];
            auto gp = juce::Point<float> (juce::jlimit (skyR.getX() + 14.0f, skyR.getRight() - 14.0f, goal[(size_t) i].x),
                                          juce::jlimit (skyR.getY() + 10.0f, skyR.getBottom() - 10.0f, goal[(size_t) i].y));
            if (v.pos.isOrigin()) v.pos = gp;
            v.pos += (gp - v.pos) * 0.18f;
        }
        for (int b = 0; b < cst::numBands; ++b)
        {
            const float d = proc.engine.liveBand[(size_t) b].load(), c = proc.engine.liveCut[(size_t) b].load();
            myBand[(size_t) b] += (d - myBand[(size_t) b]) * (d > myBand[(size_t) b] ? 0.6f : 0.2f);
            myCut[(size_t) b] += (c - myCut[(size_t) b]) * 0.4f;
        }
        for (int z = 0; z < cst::numRegions; ++z) myHarm[(size_t) z] += (proc.engine.liveHarm[(size_t) z].load() - myHarm[(size_t) z]) * 0.3f;
        cutAvg += (proc.engine.liveCutAvg.load() - cutAvg) * 0.3f;
    }

    void tick()
    {
        clock += 1.0f / 30.0f;
        readLink();
        if (presets.getSelectedId() != proc.getCurrentProgram() + 1) presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
        if (roleBox.getSelectedId() != proc.role() + 1) roleBox.setSelectedId (proc.role() + 1, juce::dontSendNotification);
        if (! nameBox.hasKeyboardFocus (true))
        {
            if (nameBox.getText() != proc.userName()) nameBox.setText (proc.userName(), false);
            nameBox.setTextToShowWhenEmpty (proc.displayName(), C::faint);
        }
        repaint();
    }

    //==========================================================================
    // Frase en vivo
    juce::String nowSentence (juce::Colour& col) const
    {
        if (me < 0) { col = C::rose; return U ("Hay m\xc3\xa1s de 32 copias abiertas: esta funciona sola."); }
        if (proc.apvts.getRawParameterValue ("power")->load() < 0.5f) { col = C::faint; return U ("Apagado: esta pista no cede, pero las dem\xc3\xa1s la siguen respetando."); }
        if (groupCount <= 1) { col = C::dim; return U ("Sola en la constelaci\xc3\xb3n: pon Top Constellation en las otras pistas y aparecer\xc3\xa1n aqu\xc3\xad."); }
        const auto& mine = stars[(size_t) me];
        int best = -1; float bv = 0.4f;
        for (int j = 0; j < cst::maxStars; ++j) if (j != me && stars[(size_t) j].alive && mine.yield[(size_t) j] > bv) { bv = mine.yield[(size_t) j]; best = j; }
        if (best >= 0)
        {
            col = C::cyan;
            const float hz = mine.yieldHz[(size_t) best];
            juce::String s = U ("Ahora: ") + proc.displayName() + U (" le abre espacio a ") + stars[(size_t) best].name + U (" en ") + hzText (hz)
                           + U (" (\xe2\x88\x92") + num (bv, 1) + " dB)";
            if (proc.apvts.getRawParameterValue ("harm")->load() > 0.5f && hz < 8000.0f) s << U (" y lo rellena con arm\xc3\xb3nicos en ") << hzText (hz * 2.0f) << ".";
            else s << ".";
            return s;
        }
        int giver = -1; float gv = 0.4f;
        for (int j = 0; j < cst::maxStars; ++j)
            if (j != me && stars[(size_t) j].alive && stars[(size_t) j].yield[(size_t) me] > gv) { gv = stars[(size_t) j].yield[(size_t) me]; giver = j; }
        if (giver >= 0)
        {
            col = C::gold;
            return U ("Ahora: ") + stars[(size_t) giver].name + U (" le abre espacio a esta pista en ") + hzText (stars[(size_t) giver].yieldHz[(size_t) me])
                   + U (" (\xe2\x88\x92") + num (gv, 1) + " dB).";
        }
        col = C::mint;
        return U ("Sin choques ahora mismo: cada pista tiene su espacio.");
    }

    //==========================================================================
    void paint (juce::Graphics& g) override
    {
        g.drawImageAt (space, 0, 0);
        paintHeader (g);
        glass (g, mapR); glass (g, specR); glass (g, nowR, C::gold, 12.0f); glass (g, idR); glass (g, knobsR);
        paintMap (g);
        paintSpectrum (g);
        // frase en vivo
        juce::Colour sc; const auto s = nowSentence (sc);
        glow (g, { nowR.getX() + 22, nowR.getCentreY() }, 12.0f, sc, 0.8f);
        sparkle (g, { nowR.getX() + 22, nowR.getCentreY() }, 6.0f, juce::Colours::white, clock * 0.5f);
        g.setFont (sans (14.5f, true)); g.setColour (sc.interpolatedWith (C::text, 0.35f));
        g.drawFittedText (s, nowR.toNearestInt().withTrimmedLeft (38).withTrimmedRight (150), juce::Justification::centredLeft, 1);
        g.setFont (sans (11.0f)); g.setColour (C::dim);
        g.drawText ("Espacio cedido", juce::Rectangle<float> (nowR.getRight() - 140, nowR.getY() + 4, 128, 13), juce::Justification::right, false);
        g.setFont (sans (15.0f, true)); g.setColour (C::cyan);
        g.drawText (U ("\xe2\x88\x92") + num (cutAvg, 1) + " dB", juce::Rectangle<float> (nowR.getRight() - 140, nowR.getY() + 18, 128, 18), juce::Justification::right, false);
        // identidad
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText ("Esta pista", idR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (2).withHeight (14), juce::Justification::left);
        g.setFont (sans (12.0f, true)); g.setColour (C::dim);
        const int lx = (int) idR.getX() + 16;
        g.drawText ("Nombre", lx, (int) idR.getY() + 20, 84, 18, juce::Justification::left);
        g.drawText ("Rol", lx, (int) idR.getY() + 54, 84, 18, juce::Justification::left);
        g.drawText ("Prioridad", lx, (int) idR.getY() + 88, 84, 18, juce::Justification::left);
        g.drawText (U ("Constelaci\xc3\xb3n"), lx, (int) idR.getY() + 122, 90, 18, juce::Justification::left);
        g.setFont (sans (15.0f, true)); g.setColour (C::gold);
        g.drawText (juce::String ((int) proc.apvts.getRawParameterValue ("priority")->load()), (int) idR.getRight() - 54, (int) idR.getY() + 84, 40, 22, juce::Justification::centred);
        // perillas
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText (U ("C\xc3\xb3mo cede y c\xc3\xb3mo rellena"), knobsR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (8).withHeight (18), juce::Justification::left);
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawText (U ("solo cede donde tapa a una pista m\xc3\xa1s importante, y solo mientras chocan"),
                    knobsR.toNearestInt().withTrimmedLeft (236).withTrimmedTop (10).withHeight (16), juce::Justification::left);
    }

    void paintHeader (juce::Graphics& g)
    {
        // logo: cinco estrellas unidas (una constelacion) que laten
        const juce::Point<float> pts[] = { { 22, 46 }, { 34, 24 }, { 50, 36 }, { 62, 18 }, { 70, 44 } };
        g.setColour (C::cyan.withAlpha (0.55f));
        for (int i = 0; i < 4; ++i) g.drawLine ({ pts[i], pts[i + 1] }, 1.2f);
        g.drawLine ({ pts[2], pts[4] }, 0.8f);
        for (int i = 0; i < 5; ++i)
        {
            const float pulse = 0.5f + 0.5f * std::sin (clock * 2.2f + (float) i * 1.4f);
            glow (g, pts[i], 9.0f + 3.0f * pulse, i == 3 ? C::gold : C::cyan, 0.5f + 0.3f * pulse);
            sparkle (g, pts[i], i == 3 ? 7.0f : 5.0f, juce::Colours::white, clock * 0.2f);
        }
        auto f = sans (25.0f, true); f.setExtraKerningFactor (0.04f);
        g.setFont (f); g.setColour (C::text); g.drawText ("Top Constellation", 84, 14, 250, 28, juce::Justification::left);
        g.setFont (sans (12.0f)); g.setColour (C::dim);
        g.drawText (U ("AnalogHM \xe2\x80\xa2 Dj Pava Hm Music"), 85, 41, 245, 16, juce::Justification::left);
        // estado del enlace
        const bool ok = me >= 0 && groupCount > 1;
        const auto col = me < 0 ? C::rose : ok ? C::mint : C::gold;
        auto r = juce::Rectangle<float> (776, 20, 164, 30);
        g.setColour (juce::Colours::black.withAlpha (0.42f)); g.fillRoundedRectangle (r, 15.0f);
        g.setColour (col.withAlpha (0.8f)); g.drawRoundedRectangle (r, 15.0f, 1.0f);
        glow (g, { r.getX() + 15, r.getCentreY() }, 9.0f, col, 0.6f + 0.35f * std::sin (clock * 3.0f));
        g.setColour (juce::Colours::white); g.fillEllipse (r.getX() + 12.5f, r.getCentreY() - 2.5f, 5, 5);
        g.setFont (sans (12.5f, true)); g.setColour (col.interpolatedWith (C::text, 0.4f));
        g.drawText (me < 0 ? U ("Sin puesto libre") : groupCount == 1 ? U ("Esperando pistas") : juce::String (groupCount) + U (" pistas enlazadas"),
                    r.withTrimmedLeft (26), juce::Justification::centredLeft, false);
    }

    //==========================================================================
    void paintMap (juce::Graphics& g)
    {
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText (U ("Mapa de la constelaci\xc3\xb3n"), mapR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (10).withHeight (20), juce::Justification::left);
        g.setFont (sans (11.0f)); g.setColour (C::faint);
        g.drawText (proc.apvts.getParameter ("group")->getCurrentValueAsText(), mapR.toNearestInt().withTrimmedRight (16).withTrimmedTop (12).withHeight (16), juce::Justification::right);
        // ejes: prioridad (vertical) y zona de frecuencia (horizontal)
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        for (int k = 0; k <= 3; ++k) { const float y = skyR.getY() + skyR.getHeight() * (float) k / 3.0f; g.drawHorizontalLine ((int) y, skyR.getX(), skyR.getRight()); }
        for (float f : { 100.0f, 300.0f, 1000.0f, 3000.0f, 10000.0f })
        {
            const float x = skyR.getX() + 20.0f + std::log (f / 40.0f) / std::log (12000.0f / 40.0f) * (skyR.getWidth() - 40.0f);
            g.drawVerticalLine ((int) x, skyR.getY(), skyR.getBottom());
            g.setFont (sans (10.0f)); g.setColour (C::faint);
            g.drawText (hzText (f), juce::Rectangle<float> (x - 30, skyR.getBottom() + 2, 60, 12), juce::Justification::centred, false);
            g.setColour (juce::Colours::white.withAlpha (0.05f));
        }
        g.setFont (sans (11.0f, true)); g.setColour (C::dim);
        g.drawText ("graves", juce::Rectangle<float> (skyR.getX(), skyR.getBottom() + 15, 80, 14), juce::Justification::left, false);
        g.drawText ("medios", juce::Rectangle<float> (skyR.getCentreX() - 40, skyR.getBottom() + 15, 80, 14), juce::Justification::centred, false);
        g.drawText ("brillo", juce::Rectangle<float> (skyR.getRight() - 80, skyR.getBottom() + 15, 80, 14), juce::Justification::right, false);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.addTransform (juce::AffineTransform::rotation (-kPi * 0.5f, mapR.getX() + 22, skyR.getCentreY()));
            g.setFont (sans (11.0f, true)); g.setColour (C::dim);
            g.drawText (U ("prioridad \xe2\x86\x92"), juce::Rectangle<float> (mapR.getX() + 22 - 60, skyR.getCentreY() - 8, 120, 16), juce::Justification::centred, false);
        }
        g.setFont (sans (10.0f)); g.setColour (C::faint);
        g.drawText ("10", juce::Rectangle<float> (skyR.getX() - 24, skyR.getY() + 8, 18, 14), juce::Justification::right, false);
        g.drawText ("1", juce::Rectangle<float> (skyR.getX() - 24, skyR.getBottom() - 22, 18, 14), juce::Justification::right, false);

        // zonas ocupadas por estrellas y sus nombres, para que las etiquetas de las lineas no las tapen
        juce::Array<juce::Rectangle<float>> taken;
        struct Tag { juce::Rectangle<float> r; juce::String text; juce::Colour col; };
        std::vector<Tag> tags;
        for (int i = 0; i < cst::maxStars; ++i)
        {
            const auto& v = stars[(size_t) i];
            if (v.appear <= 0.01f) continue;
            taken.add (juce::Rectangle<float> (v.pos.x - 46, v.pos.y - 14, 92, 64));
        }
        // lineas de luz: de la pista que cede hacia la que se protege
        for (int i = 0; i < cst::maxStars; ++i)
        {
            const auto& a = stars[(size_t) i];
            if (! a.alive) continue;
            for (int j = 0; j < cst::maxStars; ++j)
            {
                const auto& b = stars[(size_t) j];
                const float y = a.yield[(size_t) j];
                if (j == i || ! b.alive || y < 0.15f) continue;
                const float k = juce::jlimit (0.0f, 1.0f, y / 6.0f) * std::min (a.appear, b.appear);
                const float hz = a.yieldHz[(size_t) j];
                const auto col = hz < 250.0f ? C::rose : hz < 2500.0f ? C::gold : C::cyan;
                const auto p0 = a.pos, p1 = b.pos;
                const auto mid = (p0 + p1) * 0.5f + juce::Point<float> (0.0f, -28.0f - 20.0f * k);
                juce::Path path; path.startNewSubPath (p0); path.quadraticTo (mid, p1);
                g.setColour (col.withAlpha (0.10f + 0.12f * k)); g.strokePath (path, juce::PathStrokeType (6.0f + 10.0f * k));
                g.setColour (col.withAlpha (0.45f + 0.4f * k)); g.strokePath (path, juce::PathStrokeType (1.2f + 2.2f * k));
                // particulas que viajan (energia que se cede)
                for (int q = 0; q < 4; ++q)
                {
                    const float t = std::fmod (clock * (0.35f + 0.25f * k) + (float) q / 4.0f, 1.0f);
                    const auto pt = p0 * ((1 - t) * (1 - t)) + mid * (2 * (1 - t) * t) + p1 * (t * t);
                    glow (g, pt, 6.0f, col, 0.7f * k + 0.2f);
                    g.setColour (juce::Colours::white.withAlpha (0.8f)); g.fillEllipse (pt.x - 1.3f, pt.y - 1.3f, 2.6f, 2.6f);
                }
                const juce::String tag = U ("\xe2\x88\x92") + num (y, 1) + " dB \xc2\xb7 " + hzText (hz);
                g.setFont (sans (10.5f, true));
                const float tw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), tag) + 14.0f;
                juce::Rectangle<float> tr;
                float bestOverlap = 1.0e9f;
                for (int c = 0; c < 21 && bestOverlap > 0.0f; ++c)
                {
                    const float ts[] = { 0.5f, 0.38f, 0.62f, 0.28f, 0.72f, 0.2f, 0.8f }, dy[] = { 0.0f, -21.0f, 21.0f };
                    const float t = ts[c % 7], oy = dy[c / 7];
                    const auto lp = p0 * ((1 - t) * (1 - t)) + mid * (2 * (1 - t) * t) + p1 * (t * t);
                    auto cand = juce::Rectangle<float> (lp.x - tw * 0.5f, lp.y - 9.0f + oy, tw, 18.0f).constrainedWithin (skyR.expanded (40.0f, 20.0f));
                    float ov = 0.0f;
                    for (auto& o : taken) { auto x = o.getIntersection (cand); ov += x.getWidth() * x.getHeight(); }
                    if (ov < bestOverlap) { bestOverlap = ov; tr = cand; }
                }
                taken.add (tr.expanded (3.0f, 2.0f));
                tags.push_back ({ tr, tag, col });
            }
        }
        // estrellas
        int shown = 0;
        for (int i = 0; i < cst::maxStars; ++i)
        {
            const auto& v = stars[(size_t) i];
            if (v.appear <= 0.01f) continue;
            ++shown;
            const auto col = v.colour();
            const float lv = juce::jlimit (0.0f, 1.0f, (v.level + 60.0f) / 50.0f);
            const float r = (5.0f + 7.0f * lv) * v.appear;
            const float tw = 0.85f + 0.15f * std::sin (clock * 3.1f + (float) i * 2.3f);
            glow (g, v.pos, r * 4.0f, col, (0.35f + 0.35f * lv) * tw * v.appear);
            if (v.me)
            {
                g.setColour (C::text.withAlpha (0.65f));
                g.drawEllipse (v.pos.x - r - 7, v.pos.y - r - 7, 2 * r + 14, 2 * r + 14, 1.0f);
                juce::Path orbit; orbit.addCentredArc (v.pos.x, v.pos.y, r + 7, r + 7, 0, clock, clock + 1.2f, true);
                g.setColour (C::cyan); g.strokePath (orbit, juce::PathStrokeType (2.0f));
            }
            sparkle (g, v.pos, r * 1.9f, col.interpolatedWith (juce::Colours::white, 0.55f), clock * 0.15f + (float) i);
            g.setColour (juce::Colours::white); g.fillEllipse (v.pos.x - r * 0.42f, v.pos.y - r * 0.42f, r * 0.84f, r * 0.84f);
            // nombre y datos
            g.setFont (sans (12.0f, true)); g.setColour (C::text.withAlpha (v.appear));
            auto lr = juce::Rectangle<float> (v.pos.x - 70, v.pos.y + r + 6, 140, 15);
            g.drawText (v.name.isEmpty() ? cst::roleNames()[v.role] : v.name, lr, juce::Justification::centred, false);
            g.setFont (sans (10.5f)); g.setColour (col.interpolatedWith (C::dim, 0.4f).withAlpha (v.appear));
            juce::String sub = "P" + juce::String (v.prio);
            if (v.me) sub << U (" \xc2\xb7 esta pista");
            if (v.cutAvg > 0.05f) sub << U (" \xc2\xb7 cede");
            g.drawText (sub, lr.translated (0, 14), juce::Justification::centred, false);
        }
        // etiquetas de las lineas, encima de todo
        g.setFont (sans (10.5f, true));
        for (auto& t : tags)
        {
            g.setColour (juce::Colour (0xe0070a1c)); g.fillRoundedRectangle (t.r, 9.0f);
            g.setColour (t.col.withAlpha (0.7f)); g.drawRoundedRectangle (t.r, 9.0f, 1.0f);
            g.setColour (t.col.interpolatedWith (C::text, 0.4f)); g.drawText (t.text, t.r, juce::Justification::centred, false);
        }
        if (shown <= 1)
        {
            g.setFont (sans (13.0f)); g.setColour (C::dim);
            g.drawFittedText (U ("Pon Top Constellation en las otras pistas (voz, bajo, bombo, guitarra, piano...).\nCada una aparece aqu\xc3\xad como una estrella y entre todas se reparten el espacio."),
                              skyR.toNearestInt().withTrimmedTop ((int) skyR.getHeight() - 70).reduced (10, 0), juce::Justification::centred, 3);
        }
    }

    //==========================================================================
    // Espectro de esta pista: lo que entra, lo que se cede (sombra), las otras pistas (lineas finas) y el relleno armonico
    float xOfF (float f) const { const auto r = specR.reduced (16.0f, 0.0f); return r.getX() + r.getWidth() * std::log (f / 30.0f) / std::log (20000.0f / 30.0f); }
    float yOfDb (float d, const juce::Rectangle<float>& r) const { return r.getY() + r.getHeight() * (-6.0f - juce::jlimit (-90.0f, -6.0f, d)) / 84.0f; }

    void paintSpectrum (juce::Graphics& g)
    {
        g.setFont (sans (14.0f, true)); g.setColour (C::text);
        g.drawText ("Espectro de esta pista", specR.toNearestInt().withTrimmedLeft (16).withTrimmedTop (10).withHeight (20), juce::Justification::left);
        auto legend = [&g] (float x, float y, juce::Colour c, const juce::String& t)
        {
            g.setColour (c); g.fillRoundedRectangle (x, y + 6, 12, 3, 1.5f);
            g.setFont (sans (11.0f)); g.setColour (C::dim); g.drawText (t, juce::Rectangle<float> (x + 16, y, 110, 15), juce::Justification::left, false);
        };
        const auto myCol = roleColour (proc.role());
        legend (specR.getX() + 18, specR.getY() + 34, myCol, "Esta pista");
        legend (specR.getX() + 104, specR.getY() + 34, C::rose.withAlpha (0.8f), "Lo que cede");
        legend (specR.getX() + 196, specR.getY() + 34, C::dim.withAlpha (0.6f), "Otras pistas");
        legend (specR.getX() + 296, specR.getY() + 34, C::mint, U ("Relleno arm\xc3\xb3nico"));
        auto r = specR.withTrimmedTop (58).withTrimmedBottom (70).reduced (16.0f, 0.0f);
        // rejilla
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        {
            const float x = xOfF (f); g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
            g.setFont (sans (9.5f)); g.setColour (C::faint);
            g.drawText (f >= 1000.0f ? juce::String ((int) (f / 1000.0f)) + "k" : juce::String ((int) f), juce::Rectangle<float> (x - 16, r.getBottom() + 2, 32, 11), juce::Justification::centred, false);
            g.setColour (juce::Colours::white.withAlpha (0.05f));
        }
        for (float d : { -24.0f, -48.0f, -72.0f }) g.drawHorizontalLine ((int) yOfDb (d, r), r.getX(), r.getRight());
        const auto& centre = proc.engine.centre;
        auto curve = [&] (const std::array<float, cst::numBands>& v, const std::array<float, cst::numBands>* minus)
        {
            juce::Path p;
            for (int b = 0; b < cst::numBands; ++b)
            {
                const float d = v[(size_t) b] - (minus != nullptr ? (*minus)[(size_t) b] : 0.0f);
                const juce::Point<float> pt (xOfF (centre[(size_t) b]), yOfDb (d, r));
                if (b == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            return p;
        };
        // otras pistas
        for (int i = 0; i < cst::maxStars; ++i)
        {
            const auto& v = stars[(size_t) i];
            if (! v.alive || v.me || v.appear < 0.05f) continue;
            g.setColour (v.colour().withAlpha (0.38f * v.appear));
            g.strokePath (curve (v.band, nullptr), juce::PathStrokeType (1.1f));
        }
        // esta pista: relleno con lo que queda, y la sombra de lo que cede
        auto before = curve (myBand, nullptr), after = curve (myBand, &myCut);
        juce::Path fillAfter (after);
        fillAfter.lineTo (xOfF (centre[cst::numBands - 1]), r.getBottom()); fillAfter.lineTo (xOfF (centre[0]), r.getBottom()); fillAfter.closeSubPath();
        g.setGradientFill (juce::ColourGradient (myCol.withAlpha (0.42f), 0, r.getY(), myCol.withAlpha (0.04f), 0, r.getBottom(), false));
        g.fillPath (fillAfter);
        juce::Path shadow (before);
        for (int b = cst::numBands - 1; b >= 0; --b)
            shadow.lineTo (xOfF (centre[(size_t) b]), yOfDb (myBand[(size_t) b] - myCut[(size_t) b], r));
        shadow.closeSubPath();
        g.setColour (C::rose.withAlpha (0.45f)); g.fillPath (shadow);
        g.setColour (C::rose.withAlpha (0.7f)); g.strokePath (before, juce::PathStrokeType (1.0f, juce::PathStrokeType::curved));
        g.setColour (myCol); g.strokePath (after, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));
        // relleno armonico: tres zonas, con brillo segun cuanto se crea
        auto hr = specR.withTrimmedTop (specR.getHeight() - 56).reduced (16.0f, 8.0f);
        g.setFont (sans (11.5f, true)); g.setColour (C::dim);
        g.drawText (U ("Relleno arm\xc3\xb3nico"), hr.withHeight (14), juce::Justification::left, false);
        const char* names[] = { "graves", "medios", "brillo" };
        const float zlo[] = { 40.0f, 300.0f, 2500.0f }, zhi[] = { 300.0f, 2500.0f, 8000.0f };
        for (int z = 0; z < cst::numRegions; ++z)
        {
            const float x0 = xOfF (zlo[z] * 2.0f), x1 = xOfF (std::min (18000.0f, zhi[z] * 3.0f));
            const float lv = juce::jlimit (0.0f, 1.0f, (myHarm[(size_t) z] + 72.0f) / 45.0f);
            auto bar = juce::Rectangle<float> (x0, hr.getY() + 20, x1 - x0 - 4.0f, 8.0f);
            g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (bar, 4.0f);
            if (lv > 0.01f)
            {
                glow (g, bar.getCentre(), bar.getWidth() * 0.5f, C::mint, 0.25f * lv);
                g.setColour (C::mint.withAlpha (0.25f + 0.7f * lv)); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * lv), 4.0f);
            }
            g.setFont (sans (10.5f)); g.setColour (lv > 0.01f ? C::mint.interpolatedWith (C::text, 0.3f) : C::faint);
            g.drawText (juce::String (names[z]) + (lv > 0.01f ? U (" \xc2\xb7 ") + num (myHarm[(size_t) z], 0) + " dB" : juce::String()),
                        juce::Rectangle<float> (bar.getX(), bar.getBottom() + 2, bar.getWidth(), 13), juce::Justification::centredLeft, false);
        }
    }
};
} // namespace cstui

//==============================================================================
TopConstellationEditor::TopConstellationEditor (TopConstellationProcessor& p) : juce::AudioProcessorEditor (p)
{
    setLookAndFeel (&lnf);
    view = std::make_unique<cstui::MainView> (p);
    addAndMakeVisible (*view);
    setResizable (true, true);
    setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 3 / 2, baseH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);
    startTimerHz (30);
}
TopConstellationEditor::~TopConstellationEditor() { stopTimer(); setLookAndFeel (nullptr); }
void TopConstellationEditor::tickNow() { view->tick(); }
juce::String TopConstellationEditor::nowText() const { juce::Colour c; return view->nowSentence (c); }
void TopConstellationEditor::paint (juce::Graphics& g) { g.fillAll (cstui::C::voidc); }
void TopConstellationEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    view->setTransform (juce::AffineTransform::scale (s));
    view->setBounds (0, 0, baseW, baseH);
}
