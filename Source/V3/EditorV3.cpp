#include "EditorV3.h"
#include <array>

// TOP VOCAL CHAIN V3 — diseno "La Cadena": la voz recorre cuatro carriles en el orden real del audio.
// Cada carril tiene su identidad (encendido, modo, trim), una ventana en vivo que muestra lo que ese
// modulo le hace a la voz, y sus controles con anillos de LEDs.
namespace tvc3
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }

namespace C
{
    // madera oscura y metal calido; cada modulo con el color de una lampara de estudio
    const juce::Colour bg { 0xff15120f }, lane { 0xff201b17 }, laneHi { 0xff28221c }, edge { 0xff3b3229 }, lens { 0xff0f0c0a },
                       text { 0xffefe6d8 }, dim { 0xffa69885 }, faint { 0xff5d5147 }, ledOff { 0xff3a3129 },
                       dyn { 0xfff2a93b }, tone { 0xff8cc084 }, space { 0xff6fa8dc }, sfx { 0xffe0645c }, warn { 0xffff7a45 };
}
static juce::Font sans (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }

static void lensBox (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (C::lens); g.fillRoundedRectangle (r, 6.0f);
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawRoundedRectangle (r.translated (0, -1), 6.0f, 1.0f);
    g.setColour (C::edge.withAlpha (0.7f)); g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

//==============================================================================
LnF::LnF()
{
    setColour (juce::PopupMenu::backgroundColourId, C::lane);
    setColour (juce::PopupMenu::textColourId, C::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C::dyn.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, C::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf0211c17));
    setColour (juce::TooltipWindow::textColourId, C::text);
    setColour (juce::TooltipWindow::outlineColourId, C::edge);
    setColour (juce::TextEditor::backgroundColourId, C::lens);
}

// Perilla: cuerpo de metal oscuro, linea indicadora clara y anillo de LEDs del color del modulo
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float R = std::min (w, h) * 0.5f - 2.0f;
    const float cx = x + w * 0.5f, cy = y + h * 0.5f;
    const bool small = R < 24.0f;
    const bool bip = (bool) s.getProperties()["bipolar"];
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float ang = a0 + pos * (a1 - a0), mid = (a0 + a1) * 0.5f;
    // anillo de LEDs
    const int n = small ? 17 : 27;
    const float rr = R - (small ? 2.0f : 3.0f), dot = small ? 2.4f : 3.4f;
    for (int i = 0; i < n; ++i)
    {
        const float a = a0 + (a1 - a0) * i / (n - 1);
        const bool lit = bip ? ((a >= std::min (mid, ang) - 1.0e-3f) && (a <= std::max (mid, ang) + 1.0e-3f)) : (a <= ang + 1.0e-3f && pos > 0.003f);
        const float px = cx + std::sin (a) * rr, py = cy - std::cos (a) * rr;
        if (lit) { g.setColour (col.withAlpha (0.25f)); g.fillEllipse (px - dot * 1.6f, py - dot * 1.6f, dot * 3.2f, dot * 3.2f); }
        g.setColour (lit ? col : C::ledOff);
        g.fillEllipse (px - dot * 0.5f, py - dot * 0.5f, dot, dot);
    }
    // cuerpo
    const float rb = R * (small ? 0.62f : 0.66f);
    g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillEllipse (cx - rb, cy - rb + 3, 2 * rb, 2 * rb);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4038), cx, cy - rb, juce::Colour (0xff1c1713), cx, cy + rb, false));
    g.fillEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff302822), cx, cy - rb * 0.8f, juce::Colour (0xff221c17), cx, cy + rb * 0.8f, false));
    g.fillEllipse (cx - rb * 0.84f, cy - rb * 0.84f, rb * 1.68f, rb * 1.68f);
    g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb, 1.0f);
    // indicador
    g.setColour (C::text);
    g.drawLine (cx + std::sin (ang) * rb * 0.28f, cy - std::cos (ang) * rb * 0.28f, cx + std::sin (ang) * rb * 0.86f, cy - std::cos (ang) * rb * 0.86f, small ? 1.8f : 2.6f);
}

void LnF::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    const auto col = s.findColour (juce::Slider::trackColourId);
    const float cy = y + h * 0.5f, l = (float) x + 8, r = (float) (x + w) - 8;
    g.setColour (C::lens); g.fillRoundedRectangle (l, cy - 3, r - l, 6, 3);
    g.setColour (col); g.fillRoundedRectangle (l, cy - 1, pos - l, 2, 1);
    g.setColour (C::text); g.fillEllipse (pos - 6, cy - 6, 12, 12);
}

void LnF::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    const juce::Colour acc = b.getProperties().contains ("accent") ? juce::Colour ((juce::uint32) (juce::int64) b.getProperties()["accent"]) : C::dyn;
    const float rad = r.getHeight() * 0.5f;
    g.setColour (on ? acc.withAlpha (0.18f) : C::laneHi.brighter (over ? 0.06f : 0.0f).darker (down ? 0.2f : 0.0f));
    g.fillRoundedRectangle (r, rad);
    g.setColour (on ? acc : C::edge);
    g.drawRoundedRectangle (r, rad, 1.2f);
}
void LnF::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const juce::Colour acc = b.getProperties().contains ("accent") ? juce::Colour ((juce::uint32) (juce::int64) b.getProperties()["accent"]) : C::dyn;
    g.setFont (sans (std::min (14.0f, b.getHeight() * 0.48f), b.getToggleState()));
    g.setColour (b.getToggleState() ? acc : (b.isEnabled() ? C::text : C::faint));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 0), juce::Justification::centred, 1);
}
void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h) { g.fillAll (C::lane); g.setColour (C::edge); g.drawRect (0, 0, w, h); }

//==============================================================================
struct Knob : juce::Component
{
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String title; std::function<juce::String()> valueFn;
    Knob (APVTS& s, const juce::String& id, juce::String t, juce::Colour col, bool bipolar = false) : title (std::move (t))
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, col);
        slider.getProperties().set ("bipolar", bipolar);
        slider.setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        slider.setPopupDisplayEnabled (true, true, nullptr);
        att = std::make_unique<APVTS::SliderAttachment> (s, id, slider);
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (s.getParameter (id)))
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        addAndMakeVisible (slider);
    }
    void resized() override { slider.setBounds (title.isEmpty() ? getLocalBounds() : getLocalBounds().withTrimmedBottom (34)); }
    void paint (juce::Graphics& g) override
    {
        if (title.isEmpty()) return;
        auto r = getLocalBounds().removeFromBottom (34);
        g.setFont (sans (13.0f, true)); g.setColour (C::text.withAlpha (0.9f));
        g.drawText (title, r.removeFromTop (17), juce::Justification::centred, false);
        if (valueFn) { g.setFont (sans (11.5f)); g.setColour (C::dim); g.drawText (valueFn(), r, juce::Justification::centredTop, false); }
    }
};

// Caja pequena con etiqueta y valor (arrastrar = cambiar, doble clic = reset)
struct ValueBox : juce::Component, juce::SettableTooltipClient
{
    APVTS& st; juce::String id, label; std::function<juce::String()> textFn; float startNorm = 0; juce::Colour acc;
    ValueBox (APVTS& s, juce::String p, juce::String l, juce::Colour a) : st (s), id (std::move (p)), label (std::move (l)), acc (a) {}
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1);
        g.setColour (C::lens.withAlpha (0.9f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (C::edge); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        const auto v = textFn ? textFn() : st.getParameter (id)->getCurrentValueAsText();
        auto inner = r.reduced (10, 0);
        g.setFont (sans (11.5f)); g.setColour (C::dim); g.drawText (label, inner, juce::Justification::centredLeft, false);
        g.setFont (sans (12.5f, true)); g.setColour (acc); g.drawText (v, inner, juce::Justification::centredRight, false);
    }
    void mouseDown (const juce::MouseEvent&) override { if (auto* p = st.getParameter (id)) { startNorm = p->getValue(); p->beginChangeGesture(); } }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (auto* p = st.getParameter (id)) p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, startNorm - e.getDistanceFromDragStartY() * (e.mods.isShiftDown() ? 0.001f : 0.005f)));
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { if (auto* p = st.getParameter (id)) p->endChangeGesture(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (auto* p = st.getParameter (id)) p->setValueNotifyingHost (p->getDefaultValue()); repaint(); }
};

//==============================================================================
// Identidad del carril: encendido, nombre, modo (clic = lista, flechas = anterior/siguiente) y trim
struct LaneHead : juce::Component, juce::SettableTooltipClient
{
    TopVocalChainProcessor& proc;
    juce::String title, modeParam, onParam, trimLabel; juce::Colour col;
    std::unique_ptr<Knob> trim;
    LaneHead (TopVocalChainProcessor& p, juce::String t, juce::String mode, juce::String onId, juce::Colour c, const juce::String& trimId, juce::String tl)
        : proc (p), title (std::move (t)), modeParam (std::move (mode)), onParam (std::move (onId)), trimLabel (std::move (tl)), col (c)
    {
        trim = std::make_unique<Knob> (p.apvts, trimId, juce::String(), c.withAlpha (0.8f), trimId != "rev_width");
        addAndMakeVisible (*trim);
    }
    const juce::StringArray& names() const
    {
        if (modeParam == "x_dyn_mode") return TopVocalChainProcessor::v3DynNames();
        if (modeParam == "x_tone_mode") return TopVocalChainProcessor::v3ToneNames();
        if (modeParam == "x_space_mode") return TopVocalChainProcessor::v3SpaceNames();
        return TopVocalChainProcessor::v3SfxNames();
    }
    int index() const { return juce::jlimit (0, names().size() - 1, (int) proc.apvts.getRawParameterValue (modeParam)->load()); }
    bool isOn() const { return proc.apvts.getRawParameterValue (onParam)->load() > 0.5f; }
    void setParam (const juce::String& id, float v) { if (auto* prm = proc.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v)); }
    void select (int i)
    {
        const int n = names().size(); i = (i + n) % n;
        proc.undoManager.beginNewTransaction();
        setParam (modeParam, (float) i);
        if (! isOn()) setParam (onParam, 1.0f);
        repaint();
    }
    juce::Rectangle<float> powerR() const { return { 10, 12, 24, 24 }; }
    juce::Rectangle<float> modeR() const { return { 10, 40, (float) getWidth() - 20, 38 }; }
    juce::Rectangle<float> prevR() const { return modeR().withWidth (30); }
    juce::Rectangle<float> nextR() const { return modeR().withTrimmedLeft (modeR().getWidth() - 30); }
    void resized() override { trim->setBounds (getWidth() - 50, getHeight() - 46, 40, 40); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (powerR().expanded (6).contains (e.position)) { proc.undoManager.beginNewTransaction(); setParam (onParam, isOn() ? 0.0f : 1.0f); }
        else if (prevR().contains (e.position)) select (index() - 1);
        else if (nextR().contains (e.position)) select (index() + 1);
        else if (modeR().contains (e.position))
        {
            juce::PopupMenu m;
            for (int i = 0; i < names().size(); ++i) m.addItem (i + 1, names()[i], true, i == index());
            juce::Component::SafePointer<LaneHead> safe (this);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()), [safe] (int r) { if (safe != nullptr && r > 0) safe->select (r - 1); });
        }
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        const bool on = isOn();
        // LED de encendido
        const auto pr = powerR().reduced (3);
        if (on) { g.setColour (col.withAlpha (0.25f)); g.fillEllipse (pr.expanded (5)); }
        g.setColour (on ? col : C::ledOff); g.fillEllipse (pr);
        g.setColour (juce::Colours::black.withAlpha (0.4f)); g.drawEllipse (pr, 1.0f);
        g.setFont (sans (19.0f, true)); g.setColour (on ? C::text : C::faint);
        g.drawText (title, 44, 10, getWidth() - 100, 28, juce::Justification::centredLeft, false);
        g.setFont (sans (12.0f)); g.setColour (C::dim);
        g.drawText (juce::String (index() + 1) + " / " + juce::String (names().size()), getWidth() - 70, 10, 60, 28, juce::Justification::centredRight, false);
        // ventana del modo
        auto mr = modeR();
        lensBox (g, mr);
        g.setFont (sans (20.0f, true)); g.setColour (on ? col : C::faint);
        g.drawFittedText (names()[index()], mr.reduced (32, 0).toNearestInt(), juce::Justification::centred, 1);
        for (int s = 0; s < 2; ++s)
        {
            const auto a = (s == 0 ? prevR() : nextR()).getCentre();
            juce::Path chev; chev.startNewSubPath (a.x + (s ? -3.0f : 3.0f), a.y - 6); chev.lineTo (a.x + (s ? 3.0f : -3.0f), a.y); chev.lineTo (a.x + (s ? -3.0f : 3.0f), a.y + 6);
            g.setColour (C::dim); g.strokePath (chev, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        // trim
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawText (trimLabel, 10, getHeight() - 40, getWidth() - 70, 16, juce::Justification::centredLeft, false);
        g.setFont (sans (12.5f, true)); g.setColour (C::text.withAlpha (0.85f));
        g.drawText (trim->slider.getTextFromValue (trim->slider.getValue()), 10, getHeight() - 24, getWidth() - 70, 16, juce::Justification::centredLeft, false);
    }
};

//==============================================================================
// Ventanas en vivo
static void readout (juce::Graphics& g, juce::Rectangle<float> lens, const juce::String& big, const juce::String& small, juce::Colour c)
{
    auto box = juce::Rectangle<float> (lens.getRight() - 128, lens.getY() + 8, 118, 38);
    g.setColour (C::lens.withAlpha (0.88f)); g.fillRoundedRectangle (box, 5);
    g.setFont (sans (14.0f, true)); g.setColour (c); g.drawText (big, box.reduced (8, 3), juce::Justification::topRight, false);
    g.setFont (sans (10.5f)); g.setColour (C::dim); g.drawText (small, box.reduced (8, 3), juce::Justification::bottomRight, false);
}
struct History
{
    static constexpr int N = 120;   // 4 s a 30 cuadros por segundo
    std::array<float, N> in {}, out {}, gr {}, ds {}; int pos = 0;
    History() { in.fill (-100); out.fill (-100); }
    void push (float i, float o, float g, float d) { in[(size_t) pos] = i; out[(size_t) pos] = o; gr[(size_t) pos] = g; ds[(size_t) pos] = d; pos = (pos + 1) % N; }
    float at (const std::array<float, N>& a, int k) const { return a[(size_t) ((pos + k) % N)]; }   // k = 0 el mas viejo
};

// DYNAMICS: la voz que entra (sombra), la que sale (linea) y la compresion colgando desde arriba
struct DynLens : juce::Component
{
    const History& h; TopVocalChainProcessor& proc;
    DynLens (const History& hh, TopVocalChainProcessor& p) : h (hh), proc (p) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat(); lensBox (g, r);
        auto p = r.reduced (10, 10).withTrimmedBottom (14);
        auto y01 = [] (float db) { return juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f); };
        auto xOf = [&] (int k) { return p.getX() + p.getWidth() * k / (float) (History::N - 1); };
        g.setColour (juce::Colours::white.withAlpha (0.04f));
        for (float db : { -12.0f, -24.0f, -36.0f, -48.0f }) g.fillRect (p.getX(), p.getBottom() - y01 (db) * p.getHeight(), p.getWidth(), 1.0f);
        juce::Path in, out; in.startNewSubPath (p.getX(), p.getBottom());
        for (int k = 0; k < History::N; ++k)
        {
            const float yi = p.getBottom() - y01 (h.at (h.in, k)) * p.getHeight(), yo = p.getBottom() - y01 (h.at (h.out, k)) * p.getHeight();
            in.lineTo (xOf (k), yi);
            if (k == 0) out.startNewSubPath (xOf (k), yo); else out.lineTo (xOf (k), yo);
        }
        in.lineTo (p.getRight(), p.getBottom()); in.closeSubPath();
        g.setColour (C::dim.withAlpha (0.18f)); g.fillPath (in);
        g.setColour (C::dyn); g.strokePath (out, juce::PathStrokeType (1.8f));
        // compresion (barras desde arriba, 0..24 dB) y de-esser (marcas finas)
        for (int k = 0; k < History::N; ++k)
        {
            const float gr = std::min (24.0f, std::abs (h.at (h.gr, k))), ds = std::min (24.0f, std::abs (h.at (h.ds, k)));
            if (gr > 0.2f) { g.setColour (C::dyn.withAlpha (0.30f)); g.fillRect (xOf (k) - 1.2f, p.getY(), 2.4f, gr / 24.0f * p.getHeight() * 0.4f); }
            if (ds > 0.2f) { g.setColour (C::text.withAlpha (0.45f)); g.fillRect (xOf (k) - 0.5f, p.getY(), 1.0f, ds / 24.0f * p.getHeight() * 0.4f); }
        }
        const float now = std::abs (proc.meters.compGrDb.load());
        readout (g, r, "-" + juce::String (now, 1) + " dB", U ("compresión"), C::dyn);
        g.setFont (sans (10.5f)); g.setColour (C::faint);
        g.drawText (U ("Sombra: voz que entra.  Línea: voz que sale"), r.reduced (12, 6), juce::Justification::bottomLeft, false);
    }
};

struct Spectrum
{
    static constexpr int order = 11, N = 1 << order, points = 96;
    juce::dsp::FFT fft { order };
    std::vector<float> win = std::vector<float> ((size_t) N), buf = std::vector<float> ((size_t) N * 2), l = std::vector<float> ((size_t) N), r = std::vector<float> ((size_t) N);
    std::array<float, points> sm {};
    Spectrum() { for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / (N - 1)); sm.fill (-120); }
    void update (const AudioTap& tap, double sr)
    {
        tap.read (l.data(), r.data(), N);
        for (int i = 0; i < N; ++i) buf[(size_t) i] = 0.5f * (l[(size_t) i] + r[(size_t) i]) * win[(size_t) i];
        std::fill (buf.begin() + N, buf.end(), 0.0f);
        fft.performFrequencyOnlyForwardTransform (buf.data(), true);
        for (int p = 0; p < points; ++p)
        {
            const double f0 = 20.0 * std::pow (1000.0, (double) p / points), f1 = 20.0 * std::pow (1000.0, (double) (p + 1) / points);
            int b0 = juce::jlimit (1, N / 2 - 1, (int) (f0 / sr * N)), b1 = juce::jlimit (b0 + 1, N / 2, (int) (f1 / sr * N));
            float m = 0; for (int b = b0; b < b1; ++b) m = std::max (m, buf[(size_t) b]);
            const float db = juce::Decibels::gainToDecibels (m * 4.0f / N, -120.0f) + 4.5f * (float) std::log2 (std::sqrt (f0 * f1) / 1000.0);
            auto& s = sm[(size_t) p]; s = db > s ? s + (db - s) * 0.6f : s + (db - s) * 0.12f;
        }
    }
};

// TONE: espectro en vivo + curva del EQ; las manijas Low Cut / High Cut se arrastran sobre la curva
struct ToneLens : juce::Component, juce::SettableTooltipClient
{
    TopVocalChainProcessor& proc; const Spectrum& spec; int drag = -1;
    ToneLens (TopVocalChainProcessor& p, const Spectrum& s) : proc (p), spec (s)
    { setTooltip (U ("Arrastra las manijas: izquierda = Low Cut, derecha = High Cut (18 dB/oct). Doble clic = abiertos")); }
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced (12, 10).withTrimmedBottom (14); }
    float xOf (double f) const { auto p = plot(); return p.getX() + (float) (std::log (f / 20.0) / std::log (1000.0)) * p.getWidth(); }
    double fOf (float x) const { auto p = plot(); return 20.0 * std::pow (1000.0, juce::jlimit (0.0, 1.0, (double) ((x - p.getX()) / p.getWidth()))); }
    float yOf (float db) const { auto p = plot(); return p.getCentreY() - juce::jlimit (-18.0f, 18.0f, db) / 18.0f * p.getHeight() * 0.5f; }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat(); lensBox (g, r);
        auto p = plot();
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        for (double f : { 100.0, 1000.0, 10000.0 }) g.fillRect (xOf (f), p.getY(), 1.0f, p.getHeight());
        g.fillRect (p.getX(), yOf (0), p.getWidth(), 1.0f);
        g.setFont (sans (10.5f)); g.setColour (C::faint);
        for (auto [f, t] : { std::pair<double, const char*> { 100.0, "100" }, { 1000.0, "1k" }, { 10000.0, "10k" } })
            g.drawText (t, (int) xOf (f) - 16, (int) p.getBottom() + 1, 32, 12, juce::Justification::centred);
        juce::Path s;
        for (int i = 0; i < Spectrum::points; ++i)
        {
            const double f = 20.0 * std::pow (1000.0, (i + 0.5) / Spectrum::points);
            const float y = p.getBottom() - juce::jlimit (0.0f, 1.0f, (spec.sm[(size_t) i] + 84.0f) / 78.0f) * p.getHeight();
            if (i == 0) s.startNewSubPath (xOf (f), y); else s.lineTo (xOf (f), y);
        }
        g.setColour (C::dim.withAlpha (0.35f)); g.strokePath (s, juce::PathStrokeType (1.0f));
        juce::Path c, fill;
        for (int i = 0; i <= 120; ++i)
        {
            const double f = 20.0 * std::pow (1000.0, i / 120.0);
            const float y = yOf (proc.getEqMagnitudeDb (f));
            if (i == 0) { c.startNewSubPath (xOf (f), y); fill.startNewSubPath (xOf (f), yOf (0)); fill.lineTo (xOf (f), y); }
            else { c.lineTo (xOf (f), y); fill.lineTo (xOf (f), y); }
        }
        fill.lineTo (p.getRight(), yOf (0)); fill.closeSubPath();
        g.setColour (C::tone.withAlpha (0.16f)); g.fillPath (fill);
        g.setColour (C::tone); g.strokePath (c, juce::PathStrokeType (2.0f));
        for (int k = 0; k < 2; ++k)
        {
            const float hz = proc.apvts.getRawParameterValue (k == 0 ? "x_lc" : "x_hc")->load();
            const float x = xOf (juce::jlimit (20.0, 20000.0, (double) hz));
            const bool openCut = k == 0 ? hz <= 20.5f : hz >= 19900.0f;
            g.setColour ((openCut ? C::faint : C::tone).withAlpha (0.8f)); g.fillRect (x - 0.75f, p.getY(), 1.5f, p.getHeight());
            juce::Path tab; tab.addRoundedRectangle (x - 7, p.getY() - 2, 14, 18, 4);
            g.setColour (openCut ? C::laneHi : C::tone); g.fillPath (tab);
            g.setFont (sans (10.0f, true)); g.setColour (openCut ? C::dim : C::lens);
            g.drawText (k == 0 ? "L" : "H", juce::Rectangle<float> (x - 7, p.getY() - 2, 14, 18), juce::Justification::centred);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const float lx = xOf (juce::jlimit (20.0, 20000.0, (double) proc.apvts.getRawParameterValue ("x_lc")->load()));
        const float hx = xOf (juce::jlimit (20.0, 20000.0, (double) proc.apvts.getRawParameterValue ("x_hc")->load()));
        drag = std::abs (e.position.x - lx) < std::abs (e.position.x - hx) ? 0 : 1;
        proc.apvts.getParameter (drag == 0 ? "x_lc" : "x_hc")->beginChangeGesture();
        mouseDrag (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (drag < 0) return;
        auto* prm = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (drag == 0 ? "x_lc" : "x_hc"));
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) fOf (e.position.x)));
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { if (drag >= 0) proc.apvts.getParameter (drag == 0 ? "x_lc" : "x_hc")->endChangeGesture(); drag = -1; }
    void mouseDoubleClick (const juce::MouseEvent&) override
    { for (auto* id : { "x_lc", "x_hc" }) proc.apvts.getParameter (id)->setValueNotifyingHost (proc.apvts.getParameter (id)->getDefaultValue()); repaint(); }
};

// SPACE: como se apaga la reverb elegida (graves, medios y agudos) y donde caen los ecos del delay
struct SpaceLens : juce::Component
{
    TopVocalChainProcessor& proc;
    explicit SpaceLens (TopVocalChainProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    float v (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat(); lensBox (g, r);
        auto p = r.reduced (12, 10).withTrimmedBottom (40);
        const float span = 6.0f;   // segundos
        auto xOf = [&] (float t) { return p.getX() + t / span * p.getWidth(); };
        auto yOf = [&] (float db) { return p.getY() + juce::jlimit (0.0f, 1.0f, -db / 60.0f) * p.getHeight(); };
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        for (int s = 1; s < 6; ++s) g.fillRect (xOf ((float) s), p.getY(), 1.0f, p.getHeight());
        g.setFont (sans (10.5f)); g.setColour (C::faint);
        for (int s = 1; s < 6; ++s) g.drawText (juce::String (s) + " s", (int) xOf ((float) s) - 14, (int) p.getBottom() + 1, 28, 12, juce::Justification::centred);
        const int mode = juce::jlimit (0, v3x::kNumRev - 1, (int) v ("x_space_mode"));
        const float ts = std::pow (juce::jlimit (0.5f, 3.5f, v ("x_time")) / 3.0f, v3x::kTimeExp);
        const float rev = v ("x_rev") / 100.0f;
        static const float alpha[3] { 0.55f, 1.0f, 0.45f };
        for (int b = 0; b < 3; ++b)
        {
            const float rt = juce::jlimit (0.1f, v3x::kRev[mode].rt[1] * 1.6f, v3x::kRev[mode].rt[b]) * ts;
            juce::Path c; c.startNewSubPath (xOf (0), yOf (0));
            for (int i = 1; i <= 60; ++i) { const float t = span * i / 60.0f; c.lineTo (xOf (t), yOf (-60.0f * t / rt)); }
            if (b == 1)
            {
                juce::Path f (c); f.lineTo (xOf (span), p.getBottom()); f.lineTo (xOf (0), p.getBottom()); f.closeSubPath();
                g.setGradientFill (juce::ColourGradient (C::space.withAlpha (0.10f + 0.25f * rev), p.getX(), p.getY(), C::space.withAlpha (0.0f), p.getRight(), p.getY(), false));
                g.fillPath (f);
            }
            g.setColour (C::space.withAlpha (alpha[b] * (rev > 0.01f ? 1.0f : 0.35f)));
            g.strokePath (c, juce::PathStrokeType (b == 1 ? 2.0f : 1.2f));
        }
        // ecos del delay
        const float dly = v ("x_dly") / 100.0f;
        if (dly > 0.01f)
        {
            const float T = (float) proc.getDelayMs() * 0.001f;
            float lvl = 20.0f * std::log10 (std::max (1.0e-4f, v3x::kDly.gain * dly * 2.0f));
            for (float t = T; t < span && lvl > -60.0f; t += T, lvl += 20.0f * std::log10 (v3x::kDly.fb))
            {
                g.setColour (C::text.withAlpha (0.75f)); g.fillRect (xOf (t) - 1.5f, yOf (lvl), 3.0f, p.getBottom() - yOf (lvl));
                g.fillEllipse (xOf (t) - 3, yOf (lvl) - 3, 6, 6);
            }
        }
        readout (g, r, juce::String (v3x::kRev[mode].rt[1] * ts, 1) + " s", U ("caída de la reverb"), C::space);
    }
};

// SFX: imagen estereo de la voz que sale (cada punto es una muestra)
struct SfxLens : juce::Component
{
    TopVocalChainProcessor& proc;
    std::vector<float> l = std::vector<float> (1024), r = std::vector<float> (1024);
    float corr = 1.0f;
    explicit SfxLens (TopVocalChainProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    void update()
    {
        proc.tapPost.read (l.data(), r.data(), 1024);
        double lr = 0, ll = 0, rr = 0;
        for (int i = 0; i < 1024; ++i) { lr += l[(size_t) i] * r[(size_t) i]; ll += l[(size_t) i] * l[(size_t) i]; rr += r[(size_t) i] * r[(size_t) i]; }
        const float c = (ll > 1e-9 && rr > 1e-9) ? (float) (lr / std::sqrt (ll * rr)) : 1.0f;
        corr += (c - corr) * 0.2f;
    }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat(); lensBox (g, b);
        auto sq = b.reduced (10).withWidth (b.getHeight() - 20);
        const auto c = sq.getCentre(); const float R = sq.getWidth() * 0.5f;
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.drawEllipse (sq, 1.0f);
        g.drawLine (c.x, sq.getY(), c.x, sq.getBottom(), 1.0f); g.drawLine (sq.getX(), c.y, sq.getRight(), c.y, 1.0f);
        float pk = 1.0e-4f; for (int i = 0; i < 1024; ++i) pk = std::max (pk, std::max (std::abs (l[(size_t) i]), std::abs (r[(size_t) i])));
        const float k = R * 0.85f / std::max (pk, 0.05f);
        for (int i = 0; i < 1024; i += 2)
        {
            const float m = (l[(size_t) i] + r[(size_t) i]) * 0.7071f, s = (l[(size_t) i] - r[(size_t) i]) * 0.7071f;
            const float x = c.x + s * k, y = c.y - m * k;
            g.setColour (C::sfx.withAlpha (0.12f + 0.5f * i / 1024.0f)); g.fillRect (x, y, 1.6f, 1.6f);
        }
        auto info = b.withTrimmedLeft (sq.getRight() - b.getX() + 14).reduced (0, 12);
        g.setFont (sans (12.0f, true)); g.setColour (C::sfx);
        g.drawText (U ("Imagen estéreo"), info.removeFromTop (18), juce::Justification::centredLeft, false);
        g.setFont (sans (11.5f)); g.setColour (C::dim);
        g.drawText (U ("Correlación ") + juce::String (corr, 2), info.removeFromTop (18), juce::Justification::centredLeft, false);
        // barra de correlacion -1..+1
        auto bar = info.removeFromTop (14).withWidth (std::min (info.getWidth(), 160.0f));
        g.setColour (C::ledOff); g.fillRoundedRectangle (bar.withHeight (4).translated (0, 5), 2);
        const float x = bar.getX() + (corr + 1.0f) * 0.5f * bar.getWidth();
        g.setColour (corr < 0 ? C::warn : C::sfx); g.fillEllipse (x - 4, bar.getY() + 3, 8, 8);
        g.setFont (sans (11.0f)); g.setColour (C::faint);
        g.drawFittedText (U ("Arriba = centro, a los lados = ancho"), info.removeFromTop (30).toNearestInt(), juce::Justification::centredLeft, 2);
    }
};

//==============================================================================
class MainView : public juce::Component
{
public:
    static constexpr int W = 1100, H = 700;
    static constexpr int laneTop = 62, laneH = 136, laneGap = 10;
    static constexpr int colHead = 12, headW = 220, colLens = 244, lensW = 444, colCtl = 700;
    TopVocalChainProcessor& proc;
    History hist; Spectrum spec;
    LaneHead hDyn, hTone, hSpace, hSfx;
    DynLens dynLens; ToneLens toneLens; SpaceLens spaceLens; SfxLens sfxLens;
    Knob gate, comp, color, deess, focus, low, mid, high, air, reverb, delay, time, sTone, sfxAmt, enhancer, inKnob, outKnob;
    ValueBox rateBox, vrbDuck, dlyDuck;
    juce::TextButton undoBtn { "Undo" }, redoBtn { "Redo" }, prevBtn { "<" }, nextBtn { ">" }, plusBtn { "+" }, assistBtn { "AI" }, bypassBtn { "Bypass" },
                     spcPost { "SFX antes" }, fltPost { "Filtros al final" }, msBtn { "ST" }, pingBtn { "Ping pong" };
    std::vector<std::unique_ptr<APVTS::ButtonAttachment>> btnAtt;
    std::unique_ptr<juce::Component> assist;
    std::unique_ptr<juce::FileChooser> chooser;
    float inShown = -100, outShown = -100;
    bool sfxFirst = true;
    const juce::Rectangle<float> presetR { 380, 12, 300, 36 };

    explicit MainView (TopVocalChainProcessor& p)
        : proc (p),
          hDyn (p, "Dynamics", "x_dyn_mode", "comp_on", C::dyn, "x_dyn_trim", "Trim"),
          hTone (p, "Tone", "x_tone_mode", "eq_on", C::tone, "air_trim", "Trim"),
          hSpace (p, "Space", "x_space_mode", "rev_on", C::space, "rev_width", "Ancho"),
          hSfx (p, "SFX", "x_sfx_mode", "sfx_on", C::sfx, "sfx_trim", "Trim"),
          dynLens (hist, p), toneLens (p, spec), spaceLens (p), sfxLens (p),
          gate (p.apvts, "gate_thr", "Gate", C::dyn), comp (p.apvts, "x_comp", "Comp", C::dyn), color (p.apvts, "x_color", "Color", C::dyn, true),
          deess (p.apvts, "x_deess", "De-ess", C::dyn), focus (p.apvts, "x_focus", "Focus", C::dyn),
          low (p.apvts, "x_low", "Low", C::tone, true), mid (p.apvts, "x_mid", "Mid", C::tone, true), high (p.apvts, "x_high", "High", C::tone, true),
          air (p.apvts, "x_air", "Air+", C::tone),
          reverb (p.apvts, "x_rev", "Reverb", C::space), delay (p.apvts, "x_dly", "Delay", C::space), time (p.apvts, "x_time", "Time", C::space),
          sTone (p.apvts, "x_stone", "Tono", C::space, true),
          sfxAmt (p.apvts, "x_sfx", "Cantidad", C::sfx), enhancer (p.apvts, "x_enh", "Enhancer", C::sfx),
          inKnob (p.apvts, "in_gain", {}, C::dim, true), outKnob (p.apvts, "out_gain", {}, C::dim, true),
          rateBox (p.apvts, "dly_div", "Rate", C::space), vrbDuck (p.apvts, "x_vduck", "Duck reverb", C::space), dlyDuck (p.apvts, "x_dduck", "Duck delay", C::space)
    {
        for (auto* c : std::initializer_list<juce::Component*> { &hDyn, &hTone, &hSpace, &hSfx, &dynLens, &toneLens, &spaceLens, &sfxLens,
                                                                  &gate, &comp, &color, &deess, &focus, &low, &mid, &high, &air, &reverb, &delay, &time, &sTone,
                                                                  &sfxAmt, &enhancer, &inKnob, &outKnob, &rateBox, &vrbDuck, &dlyDuck })
            addAndMakeVisible (c);
        auto pct = [this] (const char* id) { return [this, id] { return juce::String (juce::roundToInt (val (id))) + " %"; }; };
        gate.valueFn = [this] { return val ("gate_thr") <= -79.5f ? U ("apagado") : juce::String (juce::roundToInt (val ("gate_thr"))) + " dB"; };
        comp.valueFn = pct ("x_comp"); color.valueFn = pct ("x_color"); deess.valueFn = pct ("x_deess");
        focus.valueFn = [this] { return juce::String (val ("x_focus") / 1000.0f, 1) + " kHz"; };
        for (auto* k : { &low, &mid, &high }) { auto* kk = k; kk->valueFn = [this, kk] { return juce::String (juce::roundToInt (kk->slider.getValue())) + " %"; }; }
        air.valueFn = pct ("x_air"); reverb.valueFn = pct ("x_rev"); delay.valueFn = pct ("x_dly"); sTone.valueFn = pct ("x_stone");
        time.valueFn = [this] { return juce::String (val ("x_time"), 1) + " s"; };
        sfxAmt.valueFn = pct ("x_sfx"); enhancer.valueFn = pct ("x_enh");
        rateBox.textFn = [this] { return TopVocalChainProcessor::divisionNames()[(int) val ("dly_div")]; };
        vrbDuck.textFn = pct ("x_vduck"); dlyDuck.textFn = pct ("x_dduck");
        gate.slider.setTooltip (U ("Gate: silencia el ruido entre frases (todo a la izquierda = apagado)"));
        comp.slider.setTooltip (U ("Comp: más compresión y más volumen a la vez"));
        color.slider.setTooltip (U ("Color del compresor: izquierda = brillante, centro = neutro, derecha = oscuro"));
        deess.slider.setTooltip (U ("De-ess: cuánto bajan las \"S\""));
        focus.slider.setTooltip (U ("Focus: en qué frecuencia busca las \"S\""));
        air.slider.setTooltip (U ("Air+: brillo arriba"));
        time.slider.setTooltip (U ("Duración de la reverb")); sTone.slider.setTooltip (U ("Tono del espacio: izquierda = oscuro, derecha = brillante"));
        sfxAmt.slider.setTooltip (U ("Cantidad del efecto elegido")); enhancer.slider.setTooltip (U ("Enhancer: presencia y armónicos"));
        inKnob.slider.setTooltip (U ("Ganancia de entrada")); outKnob.slider.setTooltip (U ("Volumen de salida"));
        rateBox.setTooltip (U ("Tiempo del delay (sigue el tempo)"));
        vrbDuck.setTooltip (U ("La reverb baja mientras cantas y sube en las pausas"));
        dlyDuck.setTooltip (U ("El delay baja mientras cantas y sube en las pausas"));
        hDyn.setTooltip (U ("Dynamics: clic en el nombre = lista de modos, flechas = anterior / siguiente, luz = encender"));
        hTone.setTooltip (U ("Tone: carácter del ecualizador")); hSpace.setTooltip (U ("Space: tipo de reverb")); hSfx.setTooltip (U ("SFX: efecto de color"));
        // botones
        for (auto* b : { &undoBtn, &redoBtn, &prevBtn, &nextBtn, &plusBtn, &assistBtn, &bypassBtn, &spcPost, &fltPost, &msBtn, &pingBtn }) addAndMakeVisible (b);
        for (auto* b : { &bypassBtn, &spcPost, &fltPost, &pingBtn }) b->setClickingTogglesState (true);
        auto accent = [] (juce::Button& b, juce::Colour c) { b.getProperties().set ("accent", (juce::int64) c.getARGB()); };
        accent (spcPost, C::sfx); accent (fltPost, C::sfx); accent (pingBtn, C::space); accent (msBtn, C::tone); accent (bypassBtn, C::warn);
        btnAtt.push_back (std::make_unique<APVTS::ButtonAttachment> (p.apvts, "global_bypass", bypassBtn));
        btnAtt.push_back (std::make_unique<APVTS::ButtonAttachment> (p.apvts, "sfx_pre_space", spcPost));
        btnAtt.push_back (std::make_unique<APVTS::ButtonAttachment> (p.apvts, "flt_post", fltPost));
        btnAtt.push_back (std::make_unique<APVTS::ButtonAttachment> (p.apvts, "dly_pingpong", pingBtn));
        spcPost.setTooltip (U ("Encendido: el SFX va antes del Space (la reverb no se ensucia). Los carriles cambian de orden para mostrarlo"));
        fltPost.setTooltip (U ("Los filtros Low / High Cut del Tone se aplican después del SFX"));
        pingBtn.setTooltip (U ("Ping pong: el eco salta de izquierda a derecha"));
        msBtn.setTooltip (U ("EQ en estéreo (ST) o solo en el centro (MID)"));
        msBtn.onClick = [this] { setParam ("eq_ms", (int) val ("eq_ms") == 1 ? 0.0f : 1.0f); };
        undoBtn.onClick = [this] { proc.undoManager.undo(); };
        redoBtn.onClick = [this] { proc.undoManager.redo(); };
        prevBtn.onClick = [this] { stepPreset (-1); };
        nextBtn.onClick = [this] { stepPreset (1); };
        plusBtn.onClick = [this] { savePreset(); };
        plusBtn.setTooltip (U ("Guardar tus ajustes como preset"));
        assistBtn.onClick = [this] { openAssist(); };
        assistBtn.setTooltip (U ("AI: la IA escucha tu voz y propone ajustes"));
        sfxFirst = val ("sfx_pre_space") > 0.5f;
    }
    float val (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void setParam (const char* id, float v) { if (auto* prm = proc.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v)); }
    void stepPreset (int d) { const int n = proc.getNumPrograms(); proc.undoManager.beginNewTransaction(); proc.setCurrentProgram ((proc.getCurrentProgram() + d + n) % n); repaint(); }
    void savePreset()
    {
        chooser = std::make_unique<juce::FileChooser> (U ("Guardar preset"), TopVocalChainProcessor::getUserPresetFolder().getChildFile ("Mi preset.tvcpreset"), "*.tvcpreset");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& fc) { const auto f = fc.getResult(); if (f != juce::File()) proc.saveUserPreset (f.withFileExtension ("tvcpreset")); });
    }
    void choosePreset()
    {
        juce::PopupMenu m;
        for (int i = 0; i < proc.getNumPrograms(); ++i) m.addItem (i + 1, proc.getProgramName (i), true, i == proc.getCurrentProgram());
        const auto user = TopVocalChainProcessor::getUserPresetFolder().findChildFiles (juce::File::findFiles, false, "*.tvcpreset");
        if (! user.isEmpty()) { m.addSeparator(); for (int i = 0; i < user.size(); ++i) m.addItem (1000 + i, user[i].getFileNameWithoutExtension()); }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (presetR.toNearestInt())), [this, user] (int r)
        {
            proc.undoManager.beginNewTransaction();
            if (r >= 1000) proc.loadUserPreset (user[r - 1000]); else if (r > 0) proc.setCurrentProgram (r - 1);
            repaint();
        });
    }

    // orden real de la cadena: Dynamics, Tone y luego SFX / Space segun "SFX antes"
    int slotOf (int module) const { return module < 2 ? module : (sfxFirst ? (module == 3 ? 2 : 3) : (module == 2 ? 2 : 3)); }   // 0 dyn, 1 tone, 2 space, 3 sfx
    juce::Rectangle<int> laneR (int slot) const { return { 6, laneTop + slot * (laneH + laneGap), W - 12, laneH }; }

    void resized() override
    {
        undoBtn.setBounds (238, 14, 58, 32); redoBtn.setBounds (300, 14, 58, 32);
        prevBtn.setBounds ((int) presetR.getRight() + 6, 14, 34, 32); nextBtn.setBounds ((int) presetR.getRight() + 42, 14, 34, 32);
        plusBtn.setBounds ((int) presetR.getRight() + 84, 14, 34, 32);
        assistBtn.setBounds (W - 182, 14, 54, 32); bypassBtn.setBounds (W - 120, 14, 108, 32);
        auto place = [this] (int module, LaneHead& head, juce::Component& lens)
        {
            const auto r = laneR (slotOf (module));
            head.setBounds (r.getX() + colHead - 6, r.getY() + 4, headW, laneH - 8);
            lens.setBounds (colLens, r.getY() + 10, lensW, laneH - 20);
            return r;
        };
        auto knobs = [] (juce::Rectangle<int> r, std::initializer_list<juce::Component*> ks, int x0, int step)
        {
            int x = x0; for (auto* k : ks) { k->setBounds (x, r.getY() + 10, 78, laneH - 20); x += step; }
        };
        auto rd = place (0, hDyn, dynLens);   knobs (rd, { &gate, &comp, &color, &deess, &focus }, colCtl, 78);
        auto rt = place (1, hTone, toneLens); knobs (rt, { &low, &mid, &high, &air }, colCtl, 78);
        msBtn.setBounds (colCtl + 4 * 78 + 6, rt.getY() + 54, 66, 28);
        auto rs = place (2, hSpace, spaceLens); knobs (rs, { &reverb, &delay, &time, &sTone }, colCtl, 78);
        rateBox.setBounds (colCtl + 4 * 78 + 2, rs.getY() + 30, 72, 28); pingBtn.setBounds (colCtl + 4 * 78 + 2, rs.getY() + 66, 72, 28);
        vrbDuck.setBounds (colLens + 10, rs.getY() + laneH - 44, 150, 26); dlyDuck.setBounds (colLens + 168, rs.getY() + laneH - 44, 150, 26);
        auto rx = place (3, hSfx, sfxLens); knobs (rx, { &sfxAmt, &enhancer }, colCtl, 78);
        spcPost.setBounds (colCtl + 2 * 78 + 16, rx.getY() + 30, 210, 28); fltPost.setBounds (colCtl + 2 * 78 + 16, rx.getY() + 66, 210, 28);
        inKnob.setBounds (14, H - 46, 38, 38); outKnob.setBounds (W - 52, H - 46, 38, 38);
        if (assist) assist->setBounds (getLocalBounds().withSizeKeepingCentre (600, 440));
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (C::bg);
        // ---- cabecera: sello propio HM + nombre
        {
            auto seal = juce::Rectangle<float> (14, 12, 38, 38);
            g.setColour (C::dyn); g.fillRoundedRectangle (seal, 9);
            g.setFont (sans (17.0f, true)); g.setColour (C::bg); g.drawText ("HM", seal, juce::Justification::centred);
            g.setFont (sans (21.0f, true)); g.setColour (C::text); g.drawText ("Vocal Chain", 62, 10, 140, 26, juce::Justification::centredLeft);
            g.setFont (sans (12.0f)); g.setColour (C::dim); g.drawText (U ("V3 · AnalogHM"), 62, 33, 140, 16, juce::Justification::centredLeft);
            lensBox (g, presetR);
            g.setFont (sans (15.0f, true)); g.setColour (C::text);
            g.drawText (proc.getProgramName (proc.getCurrentProgram()), presetR.reduced (14, 0), juce::Justification::centredLeft, true);
            g.setFont (sans (11.0f)); g.setColour (C::faint);
            g.drawText ("preset", presetR.reduced (14, 0), juce::Justification::centredRight, false);
        }
        // ---- carriles en el orden real
        const juce::Colour cols[4] { C::dyn, C::tone, C::space, C::sfx };
        const bool ons[4] { val ("comp_on") > 0.5f, val ("eq_on") > 0.5f, val ("rev_on") > 0.5f, val ("sfx_on") > 0.5f };
        for (int m = 0; m < 4; ++m)
        {
            const auto r = laneR (slotOf (m)).toFloat();
            g.setGradientFill (juce::ColourGradient (C::laneHi, r.getX(), r.getY(), C::lane, r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 10);
            // vetas sutiles de madera
            g.setColour (juce::Colours::white.withAlpha (0.012f));
            for (int k = 0; k < 9; ++k) g.fillRect (r.getX() + 10, r.getY() + 12 + k * 14.0f + (k % 3) * 2.0f, r.getWidth() - 20, 1.0f);
            g.setColour (C::edge); g.drawRoundedRectangle (r, 10, 1.0f);
            // borde de color = modulo encendido
            g.setColour (ons[m] ? cols[m] : C::ledOff); g.fillRoundedRectangle (r.getX(), r.getY() + 14, 3.5f, r.getHeight() - 28, 1.5f);
        }
        // ---- el cable: la voz baja por la cadena
        for (int s = 0; s < 3; ++s)
        {
            const float y0 = (float) laneR (s).getBottom(), y1 = (float) laneR (s + 1).getY();
            const float x = 26.0f;
            g.setColour (C::edge); g.fillRect (x - 1.0f, y0 - 2, 2.0f, y1 - y0 + 4);
            juce::Path a; a.startNewSubPath (x - 4, y0 + 1); a.lineTo (x, y1 - 1); a.lineTo (x + 4, y0 + 1);
            g.setColour (C::dim); g.strokePath (a, juce::PathStrokeType (1.4f));
        }
        // ---- pie
        const float fy = (float) (H - 40);
        g.setFont (sans (13.0f, true)); g.setColour (C::text);
        g.drawText ("Input", 58, (int) fy, 60, 30, juce::Justification::centredLeft);
        g.drawText ("Output", W - 120, (int) fy, 64, 30, juce::Justification::centredRight);
        g.setFont (sans (12.0f)); g.setColour (C::dim);
        g.drawText ((val ("in_gain") >= 0 ? "+" : "") + juce::String (val ("in_gain"), 1) + " dB", 104, (int) fy, 70, 30, juce::Justification::centredLeft);
        g.drawText ((val ("out_gain") >= 0 ? "+" : "") + juce::String (val ("out_gain"), 1) + " dB", W - 190, (int) fy, 66, 30, juce::Justification::centredRight);
        auto meter = [&] (float x0, float x1, float db)
        {
            const int n = 32; const float lit = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f) * n;
            for (int i = 0; i < n; ++i)
            {
                const float x = x0 + (x1 - x0) * i / (float) n, t = (float) i / n;
                g.setColour (i < lit ? (t > 0.9f ? C::warn : t > 0.75f ? C::dyn : C::tone) : C::ledOff);
                g.fillRoundedRectangle (x, fy + 12, (x1 - x0) / n - 2.0f, 6.0f, 1.5f);
            }
        };
        meter (178, 398, inShown);
        meter ((float) W - 418, (float) W - 198, outShown);
        g.setFont (sans (12.5f)); g.setColour (C::faint);
        g.drawText ("Dj Pava Hm Music", W / 2 - 120, (int) fy, 240, 30, juce::Justification::centred);
    }
    void mouseUp (const juce::MouseEvent& e) override { if (presetR.contains (e.position)) choosePreset(); }

    void tick()
    {
        spec.update (proc.tapPost, proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0);
        sfxLens.update();
        const float in = proc.meters.inLevelDb.load(), out = proc.meters.outLevelDb.load();
        hist.push (in, out, proc.meters.compGrDb.load(), proc.meters.deessDb.load());
        inShown = in > inShown ? in : inShown - 1.5f;
        outShown = out > outShown ? out : outShown - 1.5f;
        msBtn.setButtonText ((int) val ("eq_ms") == 1 ? "MID" : "ST");
        msBtn.setToggleState ((int) val ("eq_ms") == 1, juce::dontSendNotification);
        undoBtn.setEnabled (proc.undoManager.canUndo()); redoBtn.setEnabled (proc.undoManager.canRedo());
        const bool sf = val ("sfx_pre_space") > 0.5f;
        if (sf != sfxFirst) { sfxFirst = sf; resized(); }
        repaint();
    }
    void openAssist();
};

//==============================================================================
// AI: la IA escucha la voz y propone ajustes
struct AssistPanel : juce::Component
{
    TopVocalChainProcessor& proc;
    juce::TextButton apply { "Aplicar" }, again { "Repetir" }, close { "Cerrar" };
    std::function<void()> onClose;
    tvc::VoiceAnalysis::Report rep; bool shown = false;
    explicit AssistPanel (TopVocalChainProcessor& p) : proc (p)
    {
        for (auto* b : { &apply, &again, &close }) addAndMakeVisible (b);
        apply.getProperties().set ("accent", (juce::int64) C::dyn.getARGB()); apply.setToggleState (true, juce::dontSendNotification);
        apply.onClick = [this] { if (! (shown && rep.valid)) return; proc.undoManager.beginNewTransaction(); proc.applyReport (rep); if (onClose) onClose(); };
        again.onClick = [this] { shown = false; proc.startAnalysis(); };
        close.onClick = [this] { if (proc.analysis.isActive()) proc.analysis.cancel(); if (onClose) onClose(); };
        if (! proc.analysis.isReady()) proc.startAnalysis();
    }
    void resized() override
    {
        apply.setBounds (getWidth() - 330, getHeight() - 56, 124, 38);
        again.setBounds (getWidth() - 200, getHeight() - 56, 90, 38);
        close.setBounds (getWidth() - 104, getHeight() - 56, 86, 38);
    }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.65f)); g.fillRoundedRectangle (b.translated (0, 8), 12);
        g.setGradientFill (juce::ColourGradient (C::laneHi, 0, 0, C::lane, 0, b.getHeight(), false)); g.fillRoundedRectangle (b, 12);
        g.setColour (C::dyn); g.drawRoundedRectangle (b.reduced (0.5f), 12, 1.4f);
        auto r = b.reduced (24, 18);
        g.setFont (sans (22.0f, true)); g.setColour (C::dyn);
        g.drawText (U ("Asistente de voz"), r.removeFromTop (30), juce::Justification::centredLeft);
        g.setFont (sans (12.5f)); g.setColour (C::dim);
        g.drawText (U ("La IA escucha tu voz y propone ajustes. Tú decides si los aplicas."), r.removeFromTop (20), juce::Justification::centredLeft);
        r.removeFromTop (14);
        if (proc.analysis.isActive())
        {
            g.setFont (sans (16.0f, true)); g.setColour (C::text);
            g.drawText (U ("Canta normalmente unos 8 segundos..."), r.removeFromTop (28), juce::Justification::centredLeft);
            auto bar = r.removeFromTop (10).withTrimmedRight (30);
            g.setColour (C::ledOff); g.fillRoundedRectangle (bar, 5);
            g.setColour (C::dyn); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * proc.analysis.progress()), 5);
            return;
        }
        if (proc.analysis.isReady() && ! shown) { rep = proc.analysis.computeReport(); shown = true; }
        if (! shown) return;
        if (! rep.valid)
        {
            g.setFont (sans (15.0f)); g.setColour (C::text);
            g.drawFittedText (U ("No se detectó suficiente voz. Pulsa Repetir y canta al menos 8 segundos."), r.removeFromTop (44).toNearestInt(), juce::Justification::centredLeft, 2);
            return;
        }
        auto left = r.removeFromLeft (220);
        auto hz = [] (float f) { return f >= 1000 ? juce::String (f / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz"; };
        auto item = [&] (const juce::String& l, const juce::String& v)
        {
            auto rr = left.removeFromTop (40);
            g.setFont (sans (11.5f)); g.setColour (C::dim); g.drawText (l, rr.removeFromTop (14), juce::Justification::centredLeft);
            g.setFont (sans (15.5f, true)); g.setColour (C::text); g.drawText (v, rr, juce::Justification::centredLeft);
        };
        item (U ("Voz"), rep.registro);
        item (U ("Tonalidad"), TopVocalChainProcessor::keyNames()[rep.keyRoot] + (rep.minor ? U (" menor") : U (" mayor")));
        item (U ("Resonancia"), rep.cutResonance ? hz (rep.resonanceHz) : U ("Sin problema"));
        item (U ("Sibilancia"), rep.sibLabel + " (" + hz (rep.sibHz) + ")");
        item (U ("Dinámica"), rep.dynLabel);
        item (U ("Ruido"), rep.noiseLabel);
        g.setFont (sans (13.0f, true)); g.setColour (C::dyn);
        g.drawText (U ("Recomendaciones"), r.removeFromTop (18), juce::Justification::centredLeft);
        for (auto& line : rep.recommendations)
        {
            auto rr = r.removeFromTop (36);
            g.setColour (C::dyn); g.fillEllipse (rr.getX(), rr.getY() + 6, 6, 6);
            g.setFont (sans (13.0f)); g.setColour (C::text);
            g.drawFittedText (line, rr.withTrimmedLeft (14).toNearestInt(), juce::Justification::topLeft, 2);
        }
    }
};

void MainView::openAssist()
{
    auto p = std::make_unique<AssistPanel> (proc);
    juce::Component::SafePointer<MainView> safeThis (this);
    p->onClose = [safeThis] { juce::MessageManager::callAsync ([safeThis] { if (safeThis != nullptr) safeThis->assist.reset(); }); };
    addAndMakeVisible (*p);
    assist = std::move (p);
    resized();
}

//==============================================================================
EditorV3::EditorV3 (TopVocalChainProcessor& p) : AudioProcessorEditor (&p)
{
    setLookAndFeel (&lnf);
    view = std::make_unique<MainView> (p);
    addAndMakeVisible (*view);
    setResizable (true, true);
    setResizeLimits (MainView::W / 2, MainView::H / 2, MainView::W * 2, MainView::H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) MainView::W / MainView::H);
    setSize (MainView::W, MainView::H);
    startTimerHz (30);
}
EditorV3::~EditorV3() { stopTimer(); view.reset(); setLookAndFeel (nullptr); }
void EditorV3::tickNow() { view->tick(); }
void EditorV3::paint (juce::Graphics& g) { g.fillAll (C::bg); }
void EditorV3::resized()
{
    view->setBounds (0, 0, MainView::W, MainView::H);
    view->setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) MainView::W));
}
} // namespace tvc3
