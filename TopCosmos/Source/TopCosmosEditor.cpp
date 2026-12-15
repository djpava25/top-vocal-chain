#include "TopCosmosEditor.h"

namespace cosui
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi;

namespace C
{
    const juce::Colour voidc { 0xff03040b }, deep { 0xff0a1022 }, edge { 0xff2b3a5e },
                       text { 0xffecf4ff }, dim { 0xff93a4c4 }, faint { 0xff4b5a7a },
                       teal { 0xff45f0d8 }, cyan { 0xff6fd8ff }, violet { 0xffa27bff }, rose { 0xffff5fa8 },
                       gold { 0xffffd06a }, dust { 0xffff9b4a };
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
static void glass (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour accent, float rad = 16.0f)
{
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0, 3), rad);
    g.setGradientFill (juce::ColourGradient (C::deep.brighter (0.25f).withAlpha (0.72f), r.getX(), r.getY(), C::deep.withAlpha (0.90f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.45f), r.getX(), r.getY(), C::violet.withAlpha (0.08f), r.getRight(), r.getBottom(), false));
    g.drawRoundedRectangle (r, rad, 1.2f);
}

//==============================================================================
LnF::LnF()
{
    setColour (juce::ComboBox::backgroundColourId, C::deep);
    setColour (juce::ComboBox::textColourId, C::text);
    setColour (juce::ComboBox::outlineColourId, C::edge);
    setColour (juce::ComboBox::arrowColourId, C::teal);
    setColour (juce::PopupMenu::backgroundColourId, C::deep);
    setColour (juce::PopupMenu::textColourId, C::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C::teal.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, C::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf00a1022));
    setColour (juce::TooltipWindow::textColourId, C::text);
    setColour (juce::TooltipWindow::outlineColourId, C::edge);
}

// Perilla "planeta": esfera iluminada del lado al que apunta, anillo de orbita y una luna como indicador
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float R = (float) std::min (w, h) * 0.5f - 4.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float ang = a0 + pos * (a1 - a0);
    const float tr = R - 6.0f;
    for (int i = 0; i <= 40; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 40.0f; const bool maj = i % 10 == 0;
        const float r0 = tr + 3.0f, r1 = tr + (maj ? 7.0f : 4.5f);
        g.setColour (juce::Colours::white.withAlpha (maj ? 0.32f : 0.12f));
        g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0, cx + std::sin (a) * r1, cy - std::cos (a) * r1, 1.0f);
    }
    juce::Path bg; bg.addCentredArc (cx, cy, tr, tr, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.strokePath (bg, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (pos > 0.002f)
    {
        juce::Path arc; arc.addCentredArc (cx, cy, tr, tr, 0, a0, ang, true);
        g.setColour (col.withAlpha (0.16f)); g.strokePath (arc, juce::PathStrokeType (10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (col.withMultipliedSaturation (0.6f), cx - tr, cy + tr, col, cx + tr, cy - tr, false));
        g.strokePath (arc, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const float rb = tr * 0.66f;
    const juce::Point<float> lit (cx + std::sin (ang) * rb * 0.55f, cy - std::cos (ang) * rb * 0.55f);
    glow (g, { cx, cy }, rb * 1.4f, col, 0.18f);
    g.setGradientFill (juce::ColourGradient (col.interpolatedWith (juce::Colour (0xff20304e), 0.55f), lit.x, lit.y, juce::Colour (0xff02040a), cx - (lit.x - cx) * 1.2f, cy - (lit.y - cy) * 1.2f, true));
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
    g.setColour (col.withAlpha (0.55f)); g.drawEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb, 1.3f);
    const juce::Point<float> head (cx + std::sin (ang) * tr, cy - std::cos (ang) * tr);
    glow (g, head, 9.0f, col, 0.9f);
    g.setColour (juce::Colours::white); g.fillEllipse (head.x - 2.6f, head.y - 2.6f, 5.2f, 5.2f);
    const juce::Point<float> in (cx + std::sin (ang) * rb * 0.25f, cy - std::cos (ang) * rb * 0.25f), out (cx + std::sin (ang) * rb * 0.9f, cy - std::cos (ang) * rb * 0.9f);
    g.setColour (juce::Colours::white.withAlpha (0.85f)); g.drawLine (in.x, in.y, out.x, out.y, 1.6f);
}

void LnF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (b.isMouseOver (true) ? C::teal : C::edge.brighter (0.3f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    juce::Path tri; const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (C::teal); g.fillPath (tri);
}
void LnF::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (14, 0, b.getWidth() - 36, b.getHeight()); l.setFont (getComboBoxFont (b)); }
juce::Font LnF::getComboBoxFont (juce::ComboBox&) { return sans (14.0f); }
juce::Font LnF::getPopupMenuFont() { return sans (14.0f); }
void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h) { g.fillAll (C::deep); g.setColour (C::edge); g.drawRect (0, 0, w, h); }

//==============================================================================
struct Pill : juce::Button
{
    juce::Colour acc = C::teal; float fontH = 12.5f;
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

// interruptor unido a un parametro booleano
struct Toggle : Pill, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
    APVTS& st; juce::String id;
    Toggle (APVTS& s, const juce::String& pid, const juce::String& label, juce::Colour c) : Pill (label), st (s), id (pid)
    {
        acc = c;
        onClick = [this] { if (auto* prm = st.getParameter (id)) prm->setValueNotifyingHost (getToggleState() ? 0.0f : 1.0f); refresh(); };
        st.addParameterListener (id, this); refresh();
    }
    ~Toggle() override { st.removeParameterListener (id, this); }
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { refresh(); }
    void refresh() { setToggleState (st.getRawParameterValue (id)->load() > 0.5f, juce::dontSendNotification); repaint(); }
};

// grupo de pildoras unido a un parametro de opciones (en fila o en columna)
struct ChoiceRow : juce::Component, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
    APVTS& st; juce::String id; juce::OwnedArray<Pill> pills; bool vertical;
    ChoiceRow (APVTS& s, const juce::String& pid, const juce::StringArray& labels, juce::Colour acc, bool vert) : st (s), id (pid), vertical (vert)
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
        const int n = pills.size(), gap = 6;
        if (vertical) { const int h = (getHeight() - gap * (n - 1)) / n; for (int i = 0; i < n; ++i) pills[i]->setBounds (0, i * (h + gap), getWidth(), h); }
        else { const int w = (getWidth() - gap * (n - 1)) / n; for (int i = 0; i < n; ++i) pills[i]->setBounds (i * (w + gap), 0, w, getHeight()); }
    }
};

struct Knob : juce::Component
{
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String title; std::function<juce::String (float)> fmt; juce::Colour col;
    Knob (APVTS& st, const juce::String& id, juce::String t, juce::Colour c, std::function<juce::String (float)> f, const char* tip)
        : title (std::move (t)), fmt (std::move (f)), col (c)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (kPi * 1.25f, kPi * 2.75f, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, c);
        slider.setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        slider.setDoubleClickReturnValue (true, (double) st.getParameter (id)->convertFrom0to1 (st.getParameter (id)->getDefaultValue()));
        slider.setTooltip (U (tip));
        addAndMakeVisible (slider);
        att = std::make_unique<APVTS::SliderAttachment> (st, id, slider);
        slider.onValueChange = [this] { repaint(); };
    }
    void resized() override
    {
        auto r = getLocalBounds();
        r.removeFromTop (22); r.removeFromBottom (22);
        const int s = std::min (r.getWidth(), r.getHeight());
        slider.setBounds (r.withSizeKeepingCentre (s, s));
    }
    void paint (juce::Graphics& g) override
    {
        g.setFont (sans (11.5f, true)); g.setColour (C::text);
        g.drawText (title, getLocalBounds().removeFromTop (18), juce::Justification::centred, false);
        g.setFont (sans (12.5f, true)); g.setColour (col.interpolatedWith (juce::Colours::white, 0.4f));
        g.drawText (fmt ((float) slider.getValue()), getLocalBounds().removeFromBottom (20), juce::Justification::centred, false);
    }
};

static juce::String dbTxt (float v) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; }

//==============================================================================
// Fondo: nebulosa turquesa y magenta, estrellas y un anillo de polvo que cruza el cielo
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
                const float q = fbm (u * 2.2f, v * 2.0f, 41);
                const float n = fbm (u * 3.0f + 1.6f * q, v * 2.6f + 1.2f * q, 73);
                const float n2 = fbm (u * 3.6f + 5.0f, v * 3.0f + 1.4f * q, 19);
                const float a = juce::jlimit (0.0f, 1.0f, (n - 0.42f) * 2.3f) * std::exp (-(sq (u - 0.22f) / 0.08f + sq (v - 0.30f) / 0.18f));
                const float b = juce::jlimit (0.0f, 1.0f, (n2 - 0.42f) * 2.4f) * std::exp (-(sq (u - 0.80f) / 0.08f + sq (v - 0.32f) / 0.20f));
                const float band = std::exp (-sq ((v - 0.10f - 0.9f * u * 0.55f) / 0.05f)) * 0.30f * fbm (u * 8.0f, v * 8.0f, 5);
                const float r = 3 + a * 20 + b * 170 + band * 140, gg = 5 + a * 160 + b * 40 + band * 110, bb = 12 + a * 150 + b * 160 + band * 120;
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r * 0.42f), (juce::uint8) juce::jmin (255.0f, gg * 0.42f), (juce::uint8) juce::jmin (255.0f, bb * 0.42f)));
            }
    }
    juce::Image img (juce::Image::RGB, (int) (W * k), (int) (H * k), true);
    juce::Graphics g (img);
    g.addTransform (juce::AffineTransform::scale (k));
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
    juce::Random rnd (2026121520);
    for (int i = 0; i < 1100; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
        const float m = std::pow (rnd.nextFloat(), 3.2f), s = 0.5f + m * 1.6f, tint = rnd.nextFloat();
        const auto col = tint < 0.25f ? juce::Colour (0xffc8fff4) : tint < 0.35f ? juce::Colour (0xffffe0f0) : juce::Colours::white;
        g.setColour (col.withAlpha (0.2f + 0.8f * m)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    return img;
}

//==============================================================================
class MainView : public juce::Component
{
public:
    explicit MainView (TopCosmosProcessor& p) : proc (p),
        reduce (p.apvts, "reduce", U ("REDUCCIÓN"), C::teal, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; },
                "Cuánto ruido quita. 30 a 60 % para ruido normal de casa; más alto si el ruido es fuerte."),
        ambience (p.apvts, "ambience", "AMBIENTE", C::cyan, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; },
                  "Cuánto ambiente natural deja respirar alrededor de la voz. Más alto suena más natural, más bajo más seco."),
        target (p.apvts, "target", "OBJETIVO", C::gold, [] (float v) { return juce::String (v, 1) + " dB"; },
                "El nivel parejo al que se lleva la voz (RMS). -18 dB es un buen punto de partida."),
        range (p.apvts, "range", "RANGO", C::gold, [] (float v) { return U ("± ") + juce::String (v, 1) + " dB"; },
               "Cuánto puede subir o bajar como máximo. 6 a 9 dB es natural; 12 o más para voces muy disparejas."),
        strength (p.apvts, "strength", "FUERZA", C::violet, [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; },
                  "Qué tanto corrige. 100 % lleva la voz al objetivo; 50 % corrige la mitad de la diferencia."),
        sens (p.apvts, "sens", "SENSIBILIDAD", C::violet, [] (float v) { return juce::String (v, 1) + " dB"; },
              "Por debajo de este nivel nunca es voz (no se sube). Súbelo si el nivelador reacciona a respiraciones o ruido."),
        out (p.apvts, "out", "SALIDA", C::rose, [] (float v) { return dbTxt (v); }, "Volumen final."),
        cmode (p.apvts, "cmode", { "RUIDO", "SALA" }, C::teal, true),
        speed (p.apvts, "speed", { "LENTA", "MEDIA", U ("RÁPIDA") }, C::gold, true),
        cleanOn (p.apvts, "clean_on", "ACTIVAR", C::teal),
        levelOn (p.apvts, "level_on", "ACTIVAR", C::gold),
        power (p.apvts, "power", "POWER", C::rose)
    {
        bg = makeSpace (TopCosmosEditor::W, TopCosmosEditor::H, 2.0f);
        for (auto* c : std::initializer_list<juce::Component*> { &reduce, &ambience, &target, &range, &strength, &sens, &out, &cmode, &speed, &cleanOn, &levelOn, &power, &presets })
            addAndMakeVisible (c);
        cmode.pills[0]->setTooltip (U ("RUIDO: quita el ruido de fondo constante (aire, computadora, zumbido, soplido)."));
        cmode.pills[1]->setTooltip (U ("SALA: además quita el sonido del cuarto (reverberación corta de un cuarto sin tratar)."));
        speed.pills[0]->setTooltip (U ("LENTA: corrige frase por frase, muy natural. Para baladas y bachata."));
        speed.pills[1]->setTooltip (U ("MEDIA: corrige palabra por palabra. Sirve para casi todo."));
        speed.pills[2]->setTooltip (U ("RÁPIDA: sigue cada sílaba. Para rap, trap y reggaetón rápido."));
        cleanOn.setTooltip (U ("Enciende o apaga la limpieza de ruido."));
        levelOn.setTooltip (U ("Enciende o apaga el nivelador."));
        power.setTooltip (U ("Apaga todo el plugin (la latencia se mantiene para que no se corra nada)."));
        for (int i = 0; i < proc.getNumPrograms(); ++i) presets.addItem (proc.getProgramName (i), i + 1);
        presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
        presets.setTextWhenNothingSelected ("Presets");
        presets.onChange = [this] { const int id = presets.getSelectedId(); if (id > 0) proc.setCurrentProgram (id - 1); };
    }

    void resized() override
    {
        presets.setBounds (590, 22, 310, 30);
        power.setBounds (912, 22, 108, 30);
        // limpieza
        const int ly = 84;
        cleanOn.setBounds (L.getRight() - 126, ly + 12, 110, 26);
        reduce.setBounds (36, ly + 250, 130, 145);
        ambience.setBounds (176, ly + 250, 130, 145);
        cmode.setBounds (330, ly + 270, 160, 66);
        // nivelador
        levelOn.setBounds (R.getRight() - 126, ly + 12, 110, 26);
        target.setBounds (540, ly + 250, 96, 145);
        range.setBounds (634, ly + 250, 96, 145);
        strength.setBounds (728, ly + 250, 96, 145);
        sens.setBounds (822, ly + 250, 96, 145);
        speed.setBounds (922, ly + 266, 90, 112);
        out.setBounds (880, 506, 110, 136);
    }

    void paint (juce::Graphics& g) override
    {
        g.drawImage (bg, getLocalBounds().toFloat());
        // encabezado
        {
            glow (g, { 52, 40 }, 34, C::teal, 0.35f);
            g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillEllipse (30, 18, 44, 44);
            g.setColour (C::teal); g.drawEllipse (30, 18, 44, 44, 1.5f);
            g.setColour (C::gold.withAlpha (0.8f)); g.drawEllipse (22, 32, 60, 16, 1.0f);
            g.setColour (C::text); g.setFont (sans (15.0f, true)); g.drawText ("HM", juce::Rectangle<float> (30, 18, 44, 44), juce::Justification::centred, false);
            g.setFont (sans (30.0f, true));
            g.setColour (C::teal.withAlpha (0.35f)); g.drawText ("TOP COSMOS", 92, 13, 360, 36, juce::Justification::left, false);
            g.setColour (C::text); g.drawText ("TOP COSMOS", 90, 11, 360, 36, juce::Justification::left, false);
            g.setFont (sans (12.0f, true)); g.setColour (C::dim);
            g.drawText (U ("LIMPIEZA DE RUIDO  +  NIVELADOR DE VOZ   ·   AnalogHM   ·   Dj Pava Hm Music"), 92, 46, 490, 18, juce::Justification::left, false);
        }
        paintClean (g);
        paintLevel (g);
        paintBottom (g);
    }

    void tick()
    {
        orbitPhase += 0.018f;
        for (int k = 0; k < TopCosmosProcessor::bands; ++k)
            for (int j = 0; j < 3; ++j)
            {
                const float v = proc.spectrum[(size_t) j][(size_t) k].load (std::memory_order_relaxed);
                spec[j][(size_t) k] += (v - spec[j][(size_t) k]) * 0.35f;
            }
        auto fall = [] (float& m, float v, float a) { m = v > m ? v : m + (v - m) * a; };
        fall (mIn, proc.inDb.load(), 0.25f); fall (mOut, proc.outDb.load(), 0.25f);
        mRemoved += (proc.removedDb.load() - mRemoved) * 0.2f;
        mRide += (proc.rideDb.load() - mRide) * 0.3f;
        repaint();
    }

private:
    TopCosmosProcessor& proc;
    Knob reduce, ambience, target, range, strength, sens, out;
    ChoiceRow cmode, speed;
    Toggle cleanOn, levelOn, power;
    juce::ComboBox presets;
    juce::Image bg;
    const juce::Rectangle<float> L { 20, 84, 490, 404 }, R { 530, 84, 490, 404 }, B { 20, 500, 1000, 146 };
    std::array<std::array<float, TopCosmosProcessor::bands>, 3> spec {};
    float mIn = -90, mOut = -90, mRemoved = 0, mRide = 0, orbitPhase = 0;

    void panelTitle (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& num, const juce::String& t, const juce::String& sub, juce::Colour c)
    {
        glow (g, { r.getX() + 30, r.getY() + 25 }, 18, c, 0.5f);
        g.setColour (c); g.drawEllipse (r.getX() + 18, r.getY() + 13, 24, 24, 1.4f);
        g.setFont (sans (13.0f, true)); g.drawText (num, juce::Rectangle<float> (r.getX() + 18, r.getY() + 13, 24, 24), juce::Justification::centred, false);
        g.setColour (C::text); g.setFont (sans (16.0f, true)); g.drawText (t, (int) r.getX() + 52, (int) r.getY() + 10, 300, 18, juce::Justification::left, false);
        g.setColour (C::dim); g.setFont (sans (11.5f)); g.drawText (sub, (int) r.getX() + 52, (int) r.getY() + 28, 300, 14, juce::Justification::left, false);
    }

    void paintClean (juce::Graphics& g)
    {
        glass (g, L, C::teal);
        panelTitle (g, L, "1", "LIMPIEZA", U ("barre el polvo cósmico (ruido de piso)"), C::teal);
        auto gr = juce::Rectangle<float> (L.getX() + 16, L.getY() + 52, L.getWidth() - 32, 186);
        g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (gr, 10);
        const auto in = gr.reduced (8, 10);
        // rejilla de frecuencias
        auto fx = [&] (double hz) { return in.getX() + (float) (std::log (hz / 45.0) / std::log (19000.0 / 45.0)) * in.getWidth(); };
        g.setFont (sans (10.0f));
        for (double hz : { 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
        {
            const float x = fx (hz);
            g.setColour (juce::Colours::white.withAlpha (0.06f)); g.drawVerticalLine ((int) x, in.getY(), in.getBottom());
            g.setColour (C::faint); g.drawText (hz >= 1000 ? juce::String ((int) (hz / 1000)) + "k" : juce::String ((int) hz), juce::Rectangle<float> (x - 16, in.getBottom() - 12, 32, 12), juce::Justification::centred, false);
        }
        const int nb = TopCosmosProcessor::bands;
        auto px = [&] (int k) { return in.getX() + in.getWidth() * (float) k / (float) (nb - 1); };
        auto py = [&] (float v) { return in.getBottom() - 14 - juce::jlimit (0.0f, 1.0f, v) * (in.getHeight() - 14); };
        // voz (nebulosa)
        juce::Path fill, line, noise, cut;
        fill.startNewSubPath (px (0), in.getBottom() - 14);
        for (int k = 0; k < nb; ++k) { fill.lineTo (px (k), py (spec[0][(size_t) k])); if (k == 0) line.startNewSubPath (px (k), py (spec[0][0])); else line.lineTo (px (k), py (spec[0][(size_t) k])); }
        fill.lineTo (px (nb - 1), in.getBottom() - 14); fill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (C::teal.withAlpha (0.45f), 0, in.getY(), C::violet.withAlpha (0.10f), 0, in.getBottom(), false));
        g.fillPath (fill);
        g.setColour (C::teal.withAlpha (0.9f)); g.strokePath (line, juce::PathStrokeType (1.5f));
        // polvo: el piso de ruido como puntos
        for (int k = 0; k < nb; ++k)
        {
            const float y = py (spec[1][(size_t) k]);
            for (int d = 0; d < 3; ++d)
            {
                const float jx = (hashf (k, d, 3) - 0.5f) * 5.0f, jy = (hashf (k, d, 9) - 0.5f) * 7.0f;
                g.setColour (C::dust.withAlpha (0.35f + 0.3f * hashf (k, d, 1))); g.fillEllipse (px (k) + jx - 1.2f, y + jy - 1.2f, 2.4f, 2.4f);
            }
            if (k == 0) noise.startNewSubPath (px (k), y); else noise.lineTo (px (k), y);
        }
        g.setColour (C::dust.withAlpha (0.8f));
        juce::Path dashed; const float dash[] { 4.0f, 3.0f }; juce::PathStrokeType (1.2f).createDashedStroke (dashed, noise, dash, 2); g.fillPath (dashed);
        // reduccion: cortina rosa que baja desde arriba
        cut.startNewSubPath (px (0), in.getY());
        for (int k = 0; k < nb; ++k) cut.lineTo (px (k), in.getY() + juce::jlimit (0.0f, 1.0f, spec[2][(size_t) k]) * (in.getHeight() - 14));
        cut.lineTo (px (nb - 1), in.getY()); cut.closeSubPath();
        g.setGradientFill (juce::ColourGradient (C::rose.withAlpha (0.40f), 0, in.getY(), C::rose.withAlpha (0.05f), 0, in.getCentreY(), false));
        g.fillPath (cut);
        g.setFont (sans (10.5f, true));
        g.setColour (C::teal); g.drawText ("VOZ", (int) in.getX() + 4, (int) in.getY() + 2, 40, 12, juce::Justification::left, false);
        g.setColour (C::dust); g.drawText ("RUIDO", (int) in.getX() + 40, (int) in.getY() + 2, 50, 12, juce::Justification::left, false);
        g.setColour (C::rose); g.drawText (U ("REDUCCIÓN"), (int) in.getX() + 92, (int) in.getY() + 2, 80, 12, juce::Justification::left, false);
        // lectura grande
        g.setColour (C::dim); g.setFont (sans (11.0f, true));
        g.drawText ("MODO", 330, 84 + 252, 160, 14, juce::Justification::centred, false);
        g.drawText ("RUIDO QUITADO", 330, 84 + 346, 160, 14, juce::Justification::centred, false);
        g.setColour (C::rose.interpolatedWith (juce::Colours::white, 0.3f)); g.setFont (sans (20.0f, true));
        g.drawText ("-" + juce::String (std::max (0.0f, mRemoved), 1) + " dB", 330, 84 + 362, 160, 24, juce::Justification::centred, false);
    }

    void paintLevel (juce::Graphics& g)
    {
        glass (g, R, C::gold);
        panelTitle (g, R, "2", "NIVELADOR", U ("la gravedad deja la voz en una órbita pareja"), C::gold);
        auto gr = juce::Rectangle<float> (R.getX() + 16, R.getY() + 52, R.getWidth() - 32, 186);
        g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (gr, 10);
        const auto in = gr.reduced (30, 10).withTrimmedLeft (-4);
        const float lo = -60.0f, hi = 0.0f;
        auto py = [&] (float d) { return in.getBottom() - (juce::jlimit (lo, hi, d) - lo) / (hi - lo) * in.getHeight(); };
        g.setFont (sans (10.0f));
        for (int d = -60; d <= 0; d += 12)
        {
            g.setColour (juce::Colours::white.withAlpha (0.06f)); g.drawHorizontalLine ((int) py ((float) d), in.getX(), in.getRight());
            g.setColour (C::faint); g.drawText (juce::String (d), (int) gr.getX() + 2, (int) py ((float) d) - 6, 24, 12, juce::Justification::right, false);
        }
        const int N = TopCosmosProcessor::historySize, w0 = proc.historyWrite.load (std::memory_order_acquire);
        auto at = [&] (int i) -> TopCosmosProcessor::Point& { return proc.history[(size_t) ((w0 + i) % N)]; };
        auto px = [&] (int i) { return in.getX() + in.getWidth() * (float) i / (float) (N - 1); };
        // franjas donde hay voz
        for (int i = 0; i < N; ++i)
            if (at (i).voice.load()) { g.setColour (C::gold.withAlpha (0.05f)); g.fillRect (px (i), in.getY(), in.getWidth() / (float) (N - 1) + 0.6f, in.getHeight()); }
        // objetivo
        const float tgt = proc.apvts.getRawParameterValue ("target")->load();
        const float rg = proc.apvts.getRawParameterValue ("range")->load();
        g.setColour (C::gold.withAlpha (0.06f)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (in.getX(), py (tgt + 3), in.getRight(), py (tgt - 3)));
        juce::Path tl; tl.startNewSubPath (in.getX(), py (tgt)); tl.lineTo (in.getRight(), py (tgt));
        juce::Path td; const float dash[] { 6.0f, 4.0f }; juce::PathStrokeType (1.2f).createDashedStroke (td, tl, dash, 2);
        g.setColour (C::gold.withAlpha (0.8f)); g.fillPath (td);
        juce::Path pin, pout;
        for (int i = 0; i < N; ++i)
        {
            const float a = py (at (i).in.load()), b = py (at (i).out.load());
            if (i == 0) { pin.startNewSubPath (px (i), a); pout.startNewSubPath (px (i), b); } else { pin.lineTo (px (i), a); pout.lineTo (px (i), b); }
        }
        g.setColour (C::dim.withAlpha (0.55f)); g.strokePath (pin, juce::PathStrokeType (1.2f));
        g.setColour (C::cyan.withAlpha (0.25f)); g.strokePath (pout, juce::PathStrokeType (5.0f));
        g.setColour (C::cyan); g.strokePath (pout, juce::PathStrokeType (1.8f));
        g.setFont (sans (10.5f, true));
        g.setColour (C::dim); g.drawText ("ENTRADA", (int) in.getX() + 4, (int) in.getY() + 2, 60, 12, juce::Justification::left, false);
        g.setColour (C::cyan); g.drawText ("SALIDA", (int) in.getX() + 66, (int) in.getY() + 2, 50, 12, juce::Justification::left, false);
        g.setColour (C::gold); g.drawText ("OBJETIVO " + juce::String (tgt, 1) + U (" dB  ·  RANGO ± ") + juce::String (rg, 1), (int) in.getX() + 120, (int) in.getY() + 2, 220, 12, juce::Justification::left, false);
        g.setColour (C::dim); g.setFont (sans (11.0f, true));
        g.drawText ("VELOCIDAD", 922, 84 + 250, 90, 14, juce::Justification::centred, false);
    }

    void meterRow (juce::Graphics& g, float y, const juce::String& label, float value, float lo, float hi, juce::Colour c, bool centred, const juce::String& txt)
    {
        const float x0 = B.getX() + 140, x1 = B.getX() + 600;
        g.setColour (C::dim); g.setFont (sans (11.5f, true)); g.drawText (label, (int) B.getX() + 18, (int) y - 1, 120, 16, juce::Justification::left, false);
        const auto bar = juce::Rectangle<float> (x0, y, x1 - x0, 14);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (bar, 7);
        const float t = juce::jlimit (0.0f, 1.0f, (value - lo) / (hi - lo));
        juce::Rectangle<float> f;
        if (centred) { const float cx = bar.getCentreX(), x = bar.getX() + t * bar.getWidth(); f = juce::Rectangle<float>::leftTopRightBottom (std::min (cx, x), y, std::max (cx, x), y + 14); g.setColour (C::faint); g.drawVerticalLine ((int) cx, y - 2, y + 16); }
        else f = bar.withWidth (t * bar.getWidth());
        if (f.getWidth() > 0.5f)
        {
            g.setGradientFill (juce::ColourGradient (c.withAlpha (0.35f), f.getX(), y, c, f.getRight(), y, false));
            g.fillRoundedRectangle (f, 7);
            glow (g, { centred && value < 0 ? f.getX() : f.getRight(), y + 7 }, 12, c, 0.5f);
        }
        g.setColour (c.interpolatedWith (juce::Colours::white, 0.35f)); g.setFont (sans (12.5f, true));
        g.drawText (txt, (int) x1 + 8, (int) y - 1, 70, 16, juce::Justification::left, false);
    }

    void paintBottom (juce::Graphics& g)
    {
        glass (g, B, C::violet);
        const float y = B.getY() + 18;
        meterRow (g, y, "ENTRADA", mIn, -60, 0, C::dim.brighter (0.3f), false, juce::String (std::max (-60.0f, mIn), 1) + " dB");
        meterRow (g, y + 30, "RUIDO QUITADO", mRemoved, 0, 40, C::rose, false, "-" + juce::String (std::max (0.0f, mRemoved), 1) + " dB");
        meterRow (g, y + 60, "NIVELADOR", mRide, -18, 18, C::gold, true, dbTxt (mRide));
        meterRow (g, y + 90, "SALIDA", mOut, -60, 0, C::cyan, false, juce::String (std::max (-60.0f, mOut), 1) + " dB");
        // orbita de la voz: anillo dorado = objetivo; el planeta cian es la salida, el gris la entrada
        const juce::Point<float> c (B.getX() + 760, B.getCentreY());
        const float r0 = 46.0f, tgt = proc.apvts.getRawParameterValue ("target")->load();
        auto rad = [&] (float d) { return juce::jlimit (8.0f, 66.0f, r0 + (d - tgt) * 2.2f); };
        glow (g, c, 30, C::violet, 0.35f);
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillEllipse (c.x - 11, c.y - 11, 22, 22);
        g.setColour (C::violet); g.drawEllipse (c.x - 11, c.y - 11, 22, 22, 1.2f);
        g.setColour (C::gold.withAlpha (0.18f)); g.drawEllipse (c.x - r0 - 6, c.y - r0 - 6, 2 * r0 + 12, 2 * r0 + 12, 9.0f);
        g.setColour (C::gold.withAlpha (0.85f)); g.drawEllipse (c.x - r0, c.y - r0, 2 * r0, 2 * r0, 1.2f);
        const float ri = rad (mIn), ro = rad (mOut), a = orbitPhase;
        const juce::Point<float> pi (c.x + std::cos (a + 0.5f) * ri, c.y + std::sin (a + 0.5f) * ri), po (c.x + std::cos (a) * ro, c.y + std::sin (a) * ro);
        g.setColour (C::dim.withAlpha (0.7f)); g.fillEllipse (pi.x - 3.5f, pi.y - 3.5f, 7, 7);
        for (int k = 1; k <= 10; ++k)
        {
            const float aa = a - 0.06f * (float) k;
            g.setColour (C::cyan.withAlpha (0.35f * (1.0f - (float) k / 11.0f)));
            g.fillEllipse (c.x + std::cos (aa) * ro - 2, c.y + std::sin (aa) * ro - 2, 4, 4);
        }
        glow (g, po, 14, C::cyan, 0.8f);
        g.setColour (juce::Colours::white); g.fillEllipse (po.x - 4.5f, po.y - 4.5f, 9, 9);
        g.setColour (C::dim); g.setFont (sans (10.5f, true));
        g.drawText (U ("ÓRBITA DE LA VOZ"), (int) c.x - 80, (int) B.getBottom() - 16, 160, 12, juce::Justification::centred, false);
    }
};
} // namespace cosui

//==============================================================================
TopCosmosEditor::TopCosmosEditor (TopCosmosProcessor& p) : juce::AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    view = std::make_unique<cosui::MainView> (p);
    addAndMakeVisible (*view);
    setResizable (true, true);
    setResizeLimits (W * 2 / 5, H * 2 / 5, W * 2, H * 2);
    getConstrainer()->setFixedAspectRatio ((double) W / (double) H);
    setSize (W, H);
    startTimerHz (30);
}
TopCosmosEditor::~TopCosmosEditor() { stopTimer(); setLookAndFeel (nullptr); }
void TopCosmosEditor::paint (juce::Graphics& g) { g.fillAll (cosui::C::voidc); }
void TopCosmosEditor::resized()
{
    view->setBounds (0, 0, W, H);
    view->setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W, (float) getHeight() / (float) H));
}
void TopCosmosEditor::tickNow() { view->tick(); }
