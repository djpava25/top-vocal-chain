#include "TopMasteringRackEditor.h"

namespace tmrui
{
using namespace juce;

// ------------------------------------------------------------------------------------------------ medidas
constexpr int RX = 24, RW = 980, EAR = 26;            // rack: x, ancho (con orejas), oreja
constexpr int HEADER = 96, GAP = 24, FOOT = 40;
constexpr int hIO = 62, h1 = 118, h2 = 192, h3 = 178, h4 = 136, h5 = 178;

namespace C
{
    const Colour bg { 0xff0b0e13 }, gold { 0xffc9a25a }, txt { 0xffe8e8ea }, dim { 0xff8a8f98 }, line { 0xff262b33 };
    const Colour ink { 0xffe6e6e2 }, inkDark { 0xff1b1b1d };
    const Colour blue { 0xff2f6fd6 }, red { 0xffd13b2f }, orange { 0xffe8902a }, green { 0xff38d36a }, amber { 0xffffb52e }, white { 0xfff2f2ee };
}

enum KnobStyle { kCap = 0, kBlack, kChrome, kRed, kLedRing, kBig };
enum Finish { fConv = 0, fBus, fTube, fMbt, fMsq };

// ------------------------------------------------------------------------------------------------ look and feel
class RackLnF : public LookAndFeel_V4
{
public:
    RackLnF()
    {
        setColour (ComboBox::backgroundColourId, Colour (0xff15191f));
        setColour (ComboBox::outlineColourId, Colour (0xff3a404a));
        setColour (ComboBox::textColourId, C::txt);
        setColour (ComboBox::arrowColourId, C::gold);
        setColour (PopupMenu::backgroundColourId, Colour (0xff15191f));
        setColour (PopupMenu::textColourId, C::txt);
        setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xff2b3340));
        setColour (BubbleComponent::backgroundColourId, Colour (0xee101317));
        setColour (BubbleComponent::outlineColourId, C::gold.withAlpha (0.6f));
        setColour (TooltipWindow::textColourId, C::txt);
    }
    Font getComboBoxFont (ComboBox&) override { return FontOptions (13.0f); }
    Font getPopupMenuFont() override { return FontOptions (14.0f); }
    Font getSliderPopupFont (Slider&) override { return FontOptions (13.0f, Font::bold); }
    int getSliderPopupPlacement (Slider&) override { return BubbleComponent::above; }

    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s) override
    {
        const int st = (int) s.getProperties().getWithDefault ("st", 0);
        const Colour cap = Colour ((uint32) (int64) s.getProperties().getWithDefault ("c", (int64) 0xff2f6fd6));
        const bool darkInk = (bool) s.getProperties().getWithDefault ("darkInk", false);
        const float cx = x + w * 0.5f, cy = y + h * 0.5f, r = std::min (w, h) * 0.5f - 6.0f;
        const float ang = a0 + pos * (a1 - a0);
        const Colour ink = darkInk ? C::inkDark : C::ink;
        const bool stepped = s.getInterval() >= 1.0 && s.getMaximum() - s.getMinimum() <= 12.0;
        // escala alrededor
        const int nt = stepped ? (int) (s.getMaximum() - s.getMinimum()) + 1 : 11;
        for (int i = 0; i < nt; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / (float) std::max (1, nt - 1);
            const float r0 = r + 2.0f, r1 = r + ((i == 0 || i == nt - 1 || (! stepped && i == 5)) ? 5.5f : 4.0f);
            g.setColour (ink.withAlpha (0.75f));
            g.drawLine (cx + r0 * std::sin (a), cy - r0 * std::cos (a), cx + r1 * std::sin (a), cy - r1 * std::cos (a), 1.0f);
        }
        // sombra
        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillEllipse (cx - r + 1.5f, cy - r + 2.5f, 2 * r, 2 * r);
        auto pointer = [&] (float rIn, float rOut, Colour c, float th)
        { g.setColour (c); g.drawLine (cx + rIn * std::sin (ang), cy - rIn * std::cos (ang), cx + rOut * std::sin (ang), cy - rOut * std::cos (ang), th); };

        switch (st)
        {
            case kCap:   // falda gris oscura + tapa de color (consola)
            {
                ColourGradient sk (Colour (0xff4a4d52), cx, cy - r, Colour (0xff17181a), cx, cy + r, false);
                g.setGradientFill (sk); g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
                const float rc = r * 0.66f;
                ColourGradient cg (cap.brighter (0.45f), cx - rc * 0.4f, cy - rc * 0.6f, cap.darker (0.55f), cx + rc * 0.4f, cy + rc, true);
                g.setGradientFill (cg); g.fillEllipse (cx - rc, cy - rc, 2 * rc, 2 * rc);
                g.setColour (Colours::white.withAlpha (0.18f)); g.drawEllipse (cx - rc, cy - rc, 2 * rc, 2 * rc, 0.8f);
                pointer (r * 0.25f, r * 0.98f, Colours::white, 2.0f);
                break;
            }
            case kBlack: // perilla negra moleteada con aro (equipos de valvulas)
            {
                ColourGradient sk (Colour (0xff3b3d41), cx, cy - r, Colour (0xff0c0c0d), cx, cy + r, false);
                g.setGradientFill (sk); g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
                const int teeth = 28;
                g.setColour (Colours::black.withAlpha (0.55f));
                for (int i = 0; i < teeth; ++i)
                {
                    const float a = MathConstants<float>::twoPi * (float) i / (float) teeth;
                    g.drawLine (cx + (r - 0.5f) * std::sin (a), cy - (r - 0.5f) * std::cos (a), cx + (r * 0.82f) * std::sin (a), cy - (r * 0.82f) * std::cos (a), 0.9f);
                }
                const float rc = r * 0.72f;
                ColourGradient cg (Colour (0xff2c2e31), cx - rc * 0.5f, cy - rc * 0.7f, Colour (0xff070708), cx + rc * 0.5f, cy + rc, true);
                g.setGradientFill (cg); g.fillEllipse (cx - rc, cy - rc, 2 * rc, 2 * rc);
                g.setColour (Colours::white.withAlpha (0.10f)); g.drawEllipse (cx - rc, cy - rc, 2 * rc, 2 * rc, 0.8f);
                pointer (r * 0.30f, r * 0.92f, C::white, 1.8f);
                break;
            }
            case kChrome: // perilla de aluminio con linea negra
            {
                ColourGradient sk (Colour (0xffe9e9ea), cx - r * 0.5f, cy - r, Colour (0xff6e7074), cx + r * 0.5f, cy + r, false);
                g.setGradientFill (sk); g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
                const float rc = r * 0.74f;
                ColourGradient cg (Colour (0xfff5f5f5), cx - rc * 0.4f, cy - rc * 0.6f, Colour (0xff9a9ca0), cx + rc * 0.4f, cy + rc, true);
                g.setGradientFill (cg); g.fillEllipse (cx - rc, cy - rc, 2 * rc, 2 * rc);
                g.setColour (Colours::black.withAlpha (0.35f)); g.drawEllipse (cx - r, cy - r, 2 * r, 2 * r, 0.8f);
                pointer (r * 0.20f, r * 0.95f, Colour (0xff111111), 1.8f);
                break;
            }
            case kRed:   // perilla roja grande con falda negra
            {
                ColourGradient sk (Colour (0xff3a3a3c), cx, cy - r, Colour (0xff0e0e0f), cx, cy + r, false);
                g.setGradientFill (sk); g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
                const float rc = r * 0.78f;
                ColourGradient cg (Colour (0xffee5a4a), cx - rc * 0.4f, cy - rc * 0.6f, Colour (0xff7a120c), cx + rc * 0.4f, cy + rc, true);
                g.setGradientFill (cg); g.fillEllipse (cx - rc, cy - rc, 2 * rc, 2 * rc);
                g.setColour (Colours::white.withAlpha (0.22f)); g.drawEllipse (cx - rc, cy - rc, 2 * rc, 2 * rc, 0.8f);
                pointer (r * 0.18f, r * 0.95f, C::white, 2.0f);
                break;
            }
            case kLedRing: // perilla negra con anillo de LEDs
            {
                const int nl = 11; const int lit = (int) std::round (pos * (float) (nl - 1));
                for (int i = 0; i < nl; ++i)
                {
                    const float a = a0 + (a1 - a0) * (float) i / (float) (nl - 1), rr = r + 3.5f;
                    const bool on = i <= lit && pos > 0.001f;
                    g.setColour (on ? cap : cap.withAlpha (0.13f));
                    g.fillEllipse (cx + rr * std::sin (a) - 1.6f, cy - rr * std::cos (a) - 1.6f, 3.2f, 3.2f);
                    if (on) { g.setColour (cap.withAlpha (0.25f)); g.fillEllipse (cx + rr * std::sin (a) - 3.0f, cy - rr * std::cos (a) - 3.0f, 6.0f, 6.0f); }
                }
                ColourGradient sk (Colour (0xff36383c), cx, cy - r, Colour (0xff09090a), cx, cy + r, false);
                g.setGradientFill (sk); g.fillEllipse (cx - r * 0.86f, cy - r * 0.86f, 1.72f * r, 1.72f * r);
                g.setColour (Colours::white.withAlpha (0.08f)); g.drawEllipse (cx - r * 0.86f, cy - r * 0.86f, 1.72f * r, 1.72f * r, 0.8f);
                pointer (r * 0.25f, r * 0.80f, C::white, 1.8f);
                break;
            }
            default:     // kBig: perilla grande de conversor (aluminio oscuro con aro)
            {
                ColourGradient ring (Colour (0xff8e9196), cx - r, cy - r, Colour (0xff2a2c30), cx + r, cy + r, false);
                g.setGradientFill (ring); g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
                const float rc = r * 0.84f;
                ColourGradient cg (Colour (0xff4b4e53), cx - rc * 0.5f, cy - rc * 0.7f, Colour (0xff101113), cx + rc * 0.5f, cy + rc, true);
                g.setGradientFill (cg); g.fillEllipse (cx - rc, cy - rc, 2 * rc, 2 * rc);
                // brillo del torneado
                g.setColour (Colours::white.withAlpha (0.06f));
                for (float rr = rc * 0.2f; rr < rc; rr += 2.2f) g.drawEllipse (cx - rr, cy - rr, 2 * rr, 2 * rr, 0.5f);
                g.setColour (C::white.withAlpha (0.9f));
                const float d = r * 0.66f;
                g.fillEllipse (cx + d * std::sin (ang) - 1.8f, cy - d * std::cos (ang) - 1.8f, 3.6f, 3.6f);
                break;
            }
        }
    }
};

// ------------------------------------------------------------------------------------------------ piezas
class Knob : public Slider
{
public:
    Knob() : Slider (RotaryHorizontalVerticalDrag, NoTextBox)
    {
        setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
        setMouseDragSensitivity (220);
        setVelocityBasedMode (false);
    }
    bool sideB = false;
};

class LedBtn : public Button
{
public:
    LedBtn (const String& t, Colour c, int style) : Button (t), led (c), st (style) { setClickingTogglesState (true); }
    void paintButton (Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        const bool on = getToggleState();
        if (st == 0)          // tecla cuadrada que se ilumina entera
        {
            g.setColour (Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (r.translated (0, 1.2f), 2.5f);
            const Colour face = on ? led : Colour (0xff2a2c30);
            ColourGradient gr (face.brighter (on ? 0.35f : 0.12f), r.getX(), r.getY(), face.darker (on ? 0.25f : 0.5f), r.getX(), r.getBottom(), false);
            g.setGradientFill (gr); g.fillRoundedRectangle (r, 2.5f);
            if (on) { g.setColour (led.withAlpha (0.35f)); g.drawRoundedRectangle (r.expanded (1.5f), 3.5f, 2.0f); }
            g.setColour (on ? Colour (0xff101010) : C::ink.withAlpha (0.85f));
            g.setFont (FontOptions (std::min (10.5f, r.getHeight() * 0.62f), Font::bold));
            g.drawFittedText (getButtonText(), r.toNearestInt(), Justification::centred, 1);
        }
        else                  // tecla negra con LED arriba
        {
            g.setColour (Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (r.translated (0, 1.2f), 2.0f);
            ColourGradient gr (Colour (0xff3a3c41), r.getX(), r.getY(), Colour (0xff141517), r.getX(), r.getBottom(), false);
            g.setGradientFill (gr); g.fillRoundedRectangle (r, 2.0f);
            const float lr = std::min (3.0f, r.getHeight() * 0.22f);
            const float lx = r.getX() + lr + 3.0f, ly = r.getCentreY();
            if (on) { g.setColour (led.withAlpha (0.35f)); g.fillEllipse (lx - lr * 2, ly - lr * 2, lr * 4, lr * 4); }
            g.setColour (on ? led : led.withAlpha (0.18f)); g.fillEllipse (lx - lr, ly - lr, 2 * lr, 2 * lr);
            g.setColour (C::ink.withAlpha (0.9f));
            g.setFont (FontOptions (std::min (10.0f, r.getHeight() * 0.62f), Font::bold));
            g.drawFittedText (getButtonText(), r.withTrimmedLeft (lr * 2 + 4).toNearestInt(), Justification::centred, 1);
        }
        if (over || down) { g.setColour (Colours::white.withAlpha (down ? 0.10f : 0.05f)); g.fillRoundedRectangle (r, 2.0f); }
    }
    bool sideB = false;
private:
    Colour led; int st;
};

// VU de aguja (reduccion o nivel)
class Vu : public Component
{
public:
    Vu (std::function<float()> s, bool reduction, String c) : src (std::move (s)), gr (reduction), cap (std::move (c)) { setOpaque (true); }
    void update()
    {
        float p;
        const float v = src ? src() : 0.0f;
        if (gr) p = 1.0f - std::log10 (1.0f + jlimit (0.0f, 20.0f, v)) / std::log10 (21.0f);
        else
        {
            const float vu = Decibels::gainToDecibels (v, -100.0f) + 18.0f;       // -18 dBFS RMS = 0 VU
            const float lo = Decibels::decibelsToGain (-20.0f), hi = Decibels::decibelsToGain (3.0f);
            p = jlimit (0.0f, 1.05f, (Decibels::decibelsToGain (jlimit (-30.0f, 4.0f, vu)) - lo) / (hi - lo));
        }
        needle += (p - needle) * 0.28f;
        if (std::abs (needle - shown) > 0.0015f) { shown = needle; repaint(); }
    }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (Colour (0xff050505)); g.fillRect (b);
        auto f = b.reduced (3.0f);
        ColourGradient face (Colour (0xfff3e7c4), f.getCentreX(), f.getY(), Colour (0xffd9c79a), f.getCentreX(), f.getBottom(), false);
        g.setGradientFill (face); g.fillRoundedRectangle (f, 2.0f);
        const float cx = f.getCentreX(), cy = f.getBottom() + f.getHeight() * 0.55f, R = f.getHeight() * 1.18f;
        const float a0 = -0.72f, a1 = 0.72f;
        auto at = [&] (float p, float rr) { const float a = a0 + (a1 - a0) * p; return Point<float> (cx + rr * std::sin (a), cy - rr * std::cos (a)); };
        // arco y marcas
        Path arc; arc.addCentredArc (cx, cy, R * 0.80f, R * 0.80f, 0, a0, a1, true);
        g.setColour (Colour (0xff222222)); g.strokePath (arc, PathStrokeType (1.0f));
        if (! gr) { Path red; red.addCentredArc (cx, cy, R * 0.80f, R * 0.80f, 0, a0 + (a1 - a0) * 0.76f, a1, true); g.setColour (Colour (0xffc0281e)); g.strokePath (red, PathStrokeType (2.2f)); }
        g.setFont (FontOptions (std::max (6.5f, f.getHeight() * 0.15f)));
        std::vector<std::pair<float, String>> marks;
        if (gr) for (float d : { 20.0f, 10.0f, 5.0f, 3.0f, 1.0f, 0.0f }) marks.push_back ({ 1.0f - std::log10 (1.0f + d) / std::log10 (21.0f), String ((int) d) });
        else
        {
            const float lo = Decibels::decibelsToGain (-20.0f), hi = Decibels::decibelsToGain (3.0f);
            for (float d : { -20.0f, -10.0f, -5.0f, -3.0f, 0.0f, 3.0f }) marks.push_back ({ (Decibels::decibelsToGain (d) - lo) / (hi - lo), d > 0 ? "+" + String ((int) d) : String ((int) d) });
        }
        for (auto& [p, t] : marks)
        {
            auto p0 = at (p, R * 0.80f), p1 = at (p, R * 0.88f), pt = at (p, R * 0.98f);
            g.setColour (Colour (0xff222222)); g.drawLine ({ p0, p1 }, 1.0f);
            g.drawText (t, Rectangle<float> (0, 0, 22, 10).withCentre (pt), Justification::centred);
        }
        g.setColour (Colour (0xff3a3328)); g.setFont (FontOptions (std::max (6.0f, f.getHeight() * 0.14f), Font::bold));
        g.drawText (cap, f.withTrimmedTop (f.getHeight() * 0.50f).withTrimmedBottom (2), Justification::centred);
        // aguja
        const float p = jlimit (-0.03f, 1.04f, shown);
        auto tip = at (p, R * 0.95f), base = at (p, R * 0.30f);
        g.saveState(); g.reduceClipRegion (f.toNearestInt());
        g.setColour (Colours::black.withAlpha (0.18f)); g.drawLine ({ base.translated (1.5f, 1.5f), tip.translated (1.5f, 1.5f) }, 1.4f);
        g.setColour (Colour (0xff111111)); g.drawLine ({ base, tip }, 1.2f);
        g.restoreState();
        // vidrio
        ColourGradient glass (Colours::white.withAlpha (0.20f), f.getX(), f.getY(), Colours::transparentWhite, f.getX(), f.getCentreY(), false);
        g.setGradientFill (glass); g.fillRoundedRectangle (f, 2.0f);
        g.setColour (Colour (0xff6d6250)); g.drawRoundedRectangle (f, 2.0f, 0.8f);
    }
private:
    std::function<float()> src; bool gr; String cap; float needle = 1.0f, shown = -1.0f;
};

// escalera de LEDs (vertical u horizontal) en dBFS
class LedBar : public Component
{
public:
    LedBar (std::function<float()> s, bool vertical, int segments) : src (std::move (s)), vert (vertical), n (segments) { setOpaque (true); }
    void update()
    {
        const float db = Decibels::gainToDecibels (src ? src() : 0.0f, -80.0f);
        const int lit = (int) std::round (jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f) * (float) n);
        if (lit != shownLit) { shownLit = lit; repaint(); }
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff070809));
        auto b = getLocalBounds().toFloat().reduced (1.5f);
        const float seg = (vert ? b.getHeight() : b.getWidth()) / (float) n;
        for (int i = 0; i < n; ++i)
        {
            const float t = (float) i / (float) n;
            const Colour c = t > 0.90f ? Colour (0xffff3b2f) : (t > 0.75f ? Colour (0xffffc23a) : Colour (0xff35d46a));
            Rectangle<float> r = vert ? Rectangle<float> (b.getX(), b.getBottom() - (i + 1) * seg, b.getWidth(), seg)
                                      : Rectangle<float> (b.getX() + i * seg, b.getY(), seg, b.getHeight());
            r = r.reduced (vert ? 0.0f : 0.8f, vert ? 0.8f : 0.0f);
            g.setColour (i < shownLit ? c : c.withAlpha (0.10f));
            g.fillRect (r);
        }
    }
private:
    std::function<float()> src; bool vert; int n; int shownLit = -1;
};

// ------------------------------------------------------------------------------------------------ equipo (unidad de rack)
class Unit : public Component
{
public:
    Unit (TopMasteringRackProcessor& p, Finish f, int h) : proc (p), fin (f) { setSize (RW, h); }
    void paint (Graphics& g) override
    {
        paintChassis (g);
        paintFace (g);
        for (auto& l : lbls)
        {
            g.setColour (l.c.withMultipliedAlpha (l.sideB && dimB ? 0.35f : 1.0f));
            g.setFont (FontOptions (l.sz, l.bold ? Font::bold : Font::plain));
            g.drawFittedText (l.t, l.r.toNearestInt(), l.j, 1, 0.8f);
        }
    }
    virtual void paintFace (Graphics&) {}
    virtual void tick()
    {
        for (auto* v : vus) v->update();
        for (auto* l : leds) l->update();
        const bool d = dimSideB();
        if (d != dimB)
        {
            dimB = d;
            for (auto* k : knobs) if (k->sideB) { k->setAlpha (d ? 0.35f : 1.0f); }
            for (auto* b : btns) if (b->sideB) { b->setAlpha (d ? 0.35f : 1.0f); }
            repaint();
        }
    }
    virtual bool dimSideB() const { return false; }

protected:
    struct Lbl { String t; Rectangle<float> r; float sz; Colour c; Justification j; bool bold; bool sideB; };

    Colour ink() const { return fin == fMbt || fin == fConv ? C::ink : C::ink; }
    void text (const String& t, Rectangle<float> r, float sz, Colour c, Justification j = Justification::centred, bool bold = false, bool sideB = false)
    { lbls.push_back ({ t, r, sz, c, j, bold, sideB }); }

    Knob& knob (const String& id, const String& label, float x, float y, float r, int style, Colour c = C::blue, bool above = false, bool sideB = false)
    {
        auto* k = knobs.add (new Knob());
        k->getProperties().set ("st", style);
        k->getProperties().set ("c", (int64) c.getARGB());
        k->sideB = sideB;
        const int m = (int) std::ceil (r + 7.0f);
        k->setBounds ((int) std::round (x) - m, (int) std::round (y) - m, 2 * m, 2 * m);
        addAndMakeVisible (k);
        if (auto* prm = proc.apvts.getParameter (id))
        {
            sAtt.add (new AudioProcessorValueTreeState::SliderAttachment (proc.apvts, id, *k));
            k->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
            k->setPopupDisplayEnabled (true, true, getTopLevelComponent() != this ? nullptr : nullptr);
            k->setTooltip (prm->getName (64));
        }
        else jassertfalse;
        if (label.isNotEmpty())
        {
            const float lw = std::max (56.0f, 2 * r + 20.0f);
            if (above) text (label, { x - lw / 2, y - r - 17.0f, lw, 10.0f }, 8.6f, C::ink.withAlpha (0.92f), Justification::centred, true, sideB);
            else text (label, { x - lw / 2, y + r + 5.0f, lw, 10.0f }, 8.6f, C::ink.withAlpha (0.92f), Justification::centred, true, sideB);
        }
        return *k;
    }
    LedBtn& button (const String& id, const String& t, Rectangle<int> r, Colour c, int style = 0, bool sideB = false)
    {
        auto* b = btns.add (new LedBtn (t, c, style));
        b->sideB = sideB;
        b->setBounds (r);
        addAndMakeVisible (b);
        if (auto* prm = proc.apvts.getParameter (id)) { bAtt.add (new AudioProcessorValueTreeState::ButtonAttachment (proc.apvts, id, *b)); b->setTooltip (prm->getName (64)); }
        else jassertfalse;
        return *b;
    }
    Vu& vu (std::function<float()> s, bool red, const String& cap, Rectangle<int> r)
    { auto* v = vus.add (new Vu (std::move (s), red, cap)); v->setBounds (r); addAndMakeVisible (v); return *v; }
    LedBar& ledBar (std::function<float()> s, bool vert, int n, Rectangle<int> r)
    { auto* l = leds.add (new LedBar (std::move (s), vert, n)); l->setBounds (r); addAndMakeVisible (l); return *l; }

    // caja de seccion con titulo (estilo transformador)
    static void section (Graphics& g, Rectangle<float> r, const String& t, Colour edge)
    {
        g.setColour (Colours::black.withAlpha (0.25f)); g.fillRoundedRectangle (r, 3.0f);
        g.setColour (edge); g.drawRoundedRectangle (r, 3.0f, 1.0f);
        auto hdr = r.removeFromTop (13.0f);
        g.setColour (edge.withAlpha (0.35f)); g.fillRoundedRectangle (hdr.reduced (1.0f), 2.0f);
        g.setColour (C::ink); g.setFont (FontOptions (8.8f, Font::bold));
        g.drawText (t, hdr, Justification::centred);
    }
    static void screw (Graphics& g, float x, float y, float r)
    {
        ColourGradient sg (Colour (0xffd8d8da), x - r, y - r, Colour (0xff55575c), x + r, y + r, false);
        g.setGradientFill (sg); g.fillEllipse (x - r, y - r, 2 * r, 2 * r);
        g.setColour (Colour (0xff2b2c30));
        g.drawLine (x - r * 0.6f, y, x + r * 0.6f, y, 1.1f); g.drawLine (x, y - r * 0.6f, x, y + r * 0.6f, 1.1f);
    }
    void paintChassis (Graphics& g)
    {
        auto b = getLocalBounds().toFloat();
        Colour base;
        switch (fin)
        {
            case fConv: base = Colour (0xff1e2024); break;
            case fBus:  base = Colour (0xff1b1c1f); break;
            case fTube: base = Colour (0xff17181a); break;
            case fMbt:  base = Colour (0xff222428); break;
            default:    base = Colour (0xff111214); break;
        }
        g.setColour (Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (b.translated (0, 3.0f), 3.0f);
        ColourGradient gr (base.brighter (0.18f), 0, 0, base.darker (0.25f), 0, b.getHeight(), false);
        g.setGradientFill (gr); g.fillRoundedRectangle (b, 3.0f);
        // textura de cepillado / pintura
        Random rnd (fin * 977 + getHeight());
        for (int y = 1; y < getHeight(); y += 2)
        {
            g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.012f + 0.016f * rnd.nextFloat()));
            g.drawHorizontalLine (y, (float) EAR, (float) (getWidth() - EAR));
        }
        // orejas del rack
        for (int s = 0; s < 2; ++s)
        {
            auto ear = s == 0 ? b.withWidth ((float) EAR) : b.withLeft (b.getRight() - (float) EAR);
            ColourGradient eg (base.brighter (0.28f), ear.getX(), 0, base.darker (0.1f), ear.getRight(), 0, false);
            g.setGradientFill (eg); g.fillRect (ear.reduced (0, 0.5f));
            g.setColour (Colours::black.withAlpha (0.45f));
            g.drawVerticalLine (s == 0 ? EAR : getWidth() - EAR, 2.0f, b.getHeight() - 2.0f);
            const int holes = getHeight() > 140 ? 2 : 1;
            for (int k = 0; k < holes; ++k)
            {
                const float hy = holes == 1 ? b.getCentreY() : (k == 0 ? 22.0f : b.getHeight() - 22.0f);
                Rectangle<float> slot (ear.getCentreX() - 6.5f, hy - 4.5f, 13.0f, 9.0f);
                g.setColour (Colour (0xff050506)); g.fillRoundedRectangle (slot, 4.5f);
                screw (g, ear.getCentreX(), hy, 4.0f);
            }
        }
        // biseles
        g.setColour (Colours::white.withAlpha (0.10f)); g.drawHorizontalLine (1, 0, b.getRight());
        g.setColour (Colours::black.withAlpha (0.55f)); g.drawHorizontalLine (getHeight() - 1, 0, b.getRight());
    }
    // marca AnalogHM pequena (logo HM en recuadro + texto)
    static void brand (Graphics& g, float x, float y, Colour c, float s = 1.0f)
    {
        Rectangle<float> box (x, y, 20 * s, 12 * s);
        g.setColour (c); g.drawRoundedRectangle (box, 2.0f, 1.0f);
        g.setFont (FontOptions (8.5f * s, Font::bold)); g.drawText ("HM", box, Justification::centred);
        g.setFont (FontOptions (9.5f * s, Font::bold)); g.drawText ("AnalogHM", Rectangle<float> (x + 24 * s, y - 1, 80 * s, 14 * s), Justification::centredLeft);
    }

    TopMasteringRackProcessor& proc;
    Finish fin;
    OwnedArray<Knob> knobs; OwnedArray<LedBtn> btns; OwnedArray<Vu> vus; OwnedArray<LedBar> leds;
    OwnedArray<AudioProcessorValueTreeState::SliderAttachment> sAtt;
    OwnedArray<AudioProcessorValueTreeState::ButtonAttachment> bAtt;
    std::vector<Lbl> lbls;
    bool dimB = false;
};

// ------------------------------------------------------------------------------------------------ D/A y A/D
class ConvUnit : public Unit
{
public:
    ConvUnit (TopMasteringRackProcessor& p, bool output) : Unit (p, fConv, hIO), out (output)
    {
        auto& P = proc;
        if (! out)
        {
            ledBar ([&P] { return P.inPk[0].load(); }, false, 32, { 196, 16, 250, 11 });
            ledBar ([&P] { return P.inPk[1].load(); }, false, 32, { 196, 33, 250, 11 });
            knob ("inGain", "", 520, 31, 19, kBig);
            text ("INPUT", { 552, 18, 60, 10 }, 8.6f, C::ink, Justification::centredLeft, true);
            text ("TRIM", { 552, 32, 60, 10 }, 8.0f, C::dim, Justification::centredLeft);
            button ("rackIn", "RACK IN", { 846, 21, 62, 20 }, C::green, 1);
        }
        else
        {
            ledBar ([&P] { return P.outPk[0].load(); }, false, 32, { 196, 16, 250, 11 });
            ledBar ([&P] { return P.outPk[1].load(); }, false, 32, { 196, 33, 250, 11 });
            knob ("outGain", "", 520, 31, 19, kBig);
            text ("OUTPUT", { 552, 18, 60, 10 }, 8.6f, C::ink, Justification::centredLeft, true);
            text ("TRIM", { 552, 32, 60, 10 }, 8.0f, C::dim, Justification::centredLeft);
            knob ("ceiling", "", 690, 31, 11, kChrome);
            text ("CEILING", { 708, 25, 60, 12 }, 8.0f, C::ink, Justification::centredLeft, true);
            button ("adClip", "A/D CLIP", { 846, 21, 62, 20 }, C::red, 1);
        }
    }
    void paintFace (Graphics& g) override
    {
        brand (g, 40, 13, C::ink.withAlpha (0.85f));
        g.setColour (C::ink); g.setFont (FontOptions (13.0f, Font::bold));
        g.drawText ("CONVERT 32", Rectangle<float> (40, 30, 140, 16), Justification::centredLeft);
        g.setColour (C::dim); g.setFont (FontOptions (8.0f));
        g.drawText (out ? "A/D CONVERSION" : "D/A CONVERSION", Rectangle<float> (40, 45, 140, 10), Justification::centredLeft);
        // ventana del medidor
        g.setColour (Colour (0xff050607)); g.fillRoundedRectangle (186, 9, 270, 44, 3);
        g.setColour (Colour (0xff3a3e45)); g.drawRoundedRectangle (186, 9, 270, 44, 3, 1);
        g.setColour (C::dim); g.setFont (FontOptions (7.5f, Font::bold));
        g.drawText ("L", Rectangle<float> (188, 15, 8, 12), Justification::centred);
        g.drawText ("R", Rectangle<float> (188, 32, 8, 12), Justification::centred);
        g.setFont (FontOptions (6.8f));
        int i = 0;
        for (const char* t : { "-48", "-36", "-24", "-12", "-6", "0" })
        {
            const float xs[] { 0, 0.25f, 0.5f, 0.75f, 0.875f, 1.0f };
            g.drawText (t, Rectangle<float> (196 + 250 * xs[i] - 10, 44, 20, 8), Justification::centred); ++i;
        }
        // perillas y luces decorativas a la derecha como el equipo
        for (int k = 0; k < 4; ++k)
        {
            const float x = 640.0f + k * 34.0f;
            if (out) continue;
            g.setColour (Colour (0xff0b0c0d)); g.fillEllipse (x - 4, 27, 8, 8);
            g.setColour (Colour (0xff6a6e75)); g.drawEllipse (x - 4, 27, 8, 8, 0.8f);
        }
        const bool lock = proc.param ("rackIn") > 0.5f;
        g.setColour (lock ? C::green : C::green.withAlpha (0.2f)); g.fillEllipse (790, 18, 5, 5);
        g.setColour (C::amber); g.fillEllipse (790, 32, 5, 5);
        g.setColour (C::dim); g.setFont (FontOptions (7.0f));
        g.drawText ("LOCK", Rectangle<float> (798, 16, 40, 9), Justification::centredLeft);
        g.drawText ("2x OS", Rectangle<float> (798, 30, 40, 9), Justification::centredLeft);
        // tecla roja de encendido del conversor
        g.setColour (Colour (0xff8a1a12)); g.fillRoundedRectangle (930, 22, 16, 18, 2);
        g.setColour (Colours::white.withAlpha (0.5f)); g.drawLine (934, 31, 942, 31, 1.2f);
    }
    void tick() override { Unit::tick(); const bool l = proc.param ("rackIn") > 0.5f; if (l != lockShown) { lockShown = l; repaint (785, 14, 60, 30); } }
private:
    bool out; bool lockShown = true;
};

// ------------------------------------------------------------------------------------------------ 01 compresor de bus
class BusUnit : public Unit
{
public:
    BusUnit (TopMasteringRackProcessor& p) : Unit (p, fBus, h1)
    {
        auto& P = proc;
        const Colour blue (0xff2e6bd0), grey (0xff8e9197), red (0xffc23a2e), blk (0xff2a2b2e);
        knob ("s1_thr", "THRESHOLD", 156, 40, 15, kCap, red, false);
        knob ("s1_ratio", "RATIO", 216, 40, 13, kCap, blue);
        knob ("s1_att", "ATTACK", 268, 40, 13, kCap, blue);
        knob ("s1_rel", "RELEASE", 320, 40, 13, kCap, blue);
        knob ("s1_makeup", "MAKE UP", 156, 90, 13, kCap, blue);
        knob ("s1_hpf", "S/C HPF", 216, 90, 13, kCap, grey);
        knob ("s1_mix", "MIX", 268, 90, 13, kCap, grey);
        button ("s1_harm", "HARM", { 302, 80, 40, 18 }, C::orange, 0);
        button ("s1_in", "IN", { 372, 26, 34, 18 }, C::white, 0);
        vu ([&P] { return P.gr1.load(); }, true, "GAIN REDUCTION", { 420, 12, 118, 64 });
        vu ([&P] { return P.outVu.load(); }, false, "OUTPUT VU", { 548, 12, 118, 64 });
        knob ("s1_lfF", "LF FREQ", 712, 40, 12, kCap, grey);
        knob ("s1_lfDyn", "LF DYN", 712, 90, 13, kCap, blk);
        knob ("s1_hfF", "HF FREQ", 774, 40, 12, kCap, grey);
        knob ("s1_hfDyn", "HF DYN", 774, 90, 13, kCap, blk);
    }
    void paintFace (Graphics& g) override
    {
        // placa lateral con la marca
        g.setColour (Colour (0xff101113)); g.fillRoundedRectangle (34, 10, 86, 98, 3);
        g.setColour (Colour (0xff35383d)); g.drawRoundedRectangle (34, 10, 86, 98, 3, 1);
        brand (g, 40, 18, C::ink.withAlpha (0.9f), 0.85f);
        g.setColour (C::ink); g.setFont (FontOptions (17.0f, Font::bold));
        g.drawText ("BUS-2", Rectangle<float> (38, 42, 80, 22), Justification::centred);
        g.setColour (C::dim); g.setFont (FontOptions (7.5f));
        g.drawFittedText ("STEREO BUS\nCOMPRESSOR\n+ DYNAMIC EQ", Rectangle<int> (38, 66, 80, 36), Justification::centred, 3);
        // franjas de seccion
        g.setColour (Colour (0xff2a2d33)); g.drawLine (130, 108, 410, 108, 1); g.drawLine (690, 108, 800, 108, 1);
        g.setColour (C::gold.withAlpha (0.8f)); g.setFont (FontOptions (8.0f, Font::bold));
        g.drawText ("COMPRESSOR", Rectangle<float> (130, 4, 200, 10), Justification::centredLeft);
        g.drawText ("DYNAMIC EQ", Rectangle<float> (690, 4, 110, 10), Justification::centredLeft);
        g.drawText ("METERS", Rectangle<float> (420, 80, 246, 10), Justification::centred);
        // luces de actividad de la EQ dinamica
        auto lamp = [&] (float x, float y, float v, const String& t)
        {
            const float a = jlimit (0.0f, 1.0f, std::abs (v) / 4.0f);
            const Colour c = v < 0 ? C::amber : C::green;
            g.setColour (Colour (0xff080808)); g.fillEllipse (x - 4.5f, y - 4.5f, 9, 9);
            g.setColour (c.withAlpha (0.12f + 0.88f * a)); g.fillEllipse (x - 3.2f, y - 3.2f, 6.4f, 6.4f);
            g.setColour (C::ink.withAlpha (0.85f)); g.setFont (FontOptions (7.2f, Font::bold));
            g.drawText (t, Rectangle<float> (x + 6, y - 5, 40, 10), Justification::centredLeft);
        };
        lamp (822, 40, lf, "LF ACT"); lamp (822, 62, hf, "HF ACT");
        // modelo a la derecha
        g.setColour (C::ink); g.setFont (FontOptions (15.0f, Font::bold));
        g.drawText ("BUS-2", Rectangle<float> (860, 80, 86, 18), Justification::centredRight);
        g.setColour (C::dim); g.setFont (FontOptions (7.0f));
        g.drawText ("ANALOG BUS PROCESSOR", Rectangle<float> (836, 96, 110, 9), Justification::centredRight);
    }
    void tick() override
    {
        Unit::tick();
        const float a = proc.dynLf.load(), b = proc.dynHf.load();
        if (std::abs (a - lf) > 0.1f || std::abs (b - hf) > 0.1f) { lf = a; hf = b; repaint (812, 30, 60, 42); }
    }
private:
    float lf = 0, hf = 0;
};

// ------------------------------------------------------------------------------------------------ 02 EQ de valvulas
class TubeEqUnit : public Unit
{
public:
    TubeEqUnit (TopMasteringRackProcessor& p) : Unit (p, fTube, h2)
    {
        for (int s = 0; s < 2; ++s)
        {
            const bool B = s == 1;
            const String pre = B ? "s2b_" : "s2a_";
            const float ox = B ? 566.0f : 40.0f;
            const char* bands[] { "LF", "LMF", "HMF", "HF" };
            for (int k = 0; k < 4; ++k)
            {
                const float x = ox + 52.0f + k * 96.0f;
                knob (pre + "f" + String (k + 1), String (bands[k]) + " FREQ", x, 30, 11, kBlack, C::blue, false, B);
                knob (pre + "g" + String (k + 1), String (bands[k]) + " GAIN", x, 73, 11, kBlack, C::blue, false, B);
                knob (pre + "q" + String (k + 1), "Q", x, 116, 10, kBlack, C::blue, false, B);
                if (k == 0) button (pre + "sh1", "SHELF", { (int) x + 20, 108, 34, 14 }, C::red, 0, B);
                if (k == 3) button (pre + "sh4", "SHELF", { (int) x + 20, 108, 34, 14 }, C::red, 0, B);
            }
            knob (pre + "hpf", "HPF", ox + 52.0f, 160, 10, kBlack, C::blue, false, B);
            knob (pre + "lpf", "LPF", ox + 148.0f, 160, 10, kBlack, C::blue, false, B);
            knob (pre + "thd", "THD", ox + 244.0f, 160, 10, kBlack, C::blue, false, B);
            knob (pre + "level", "IRON PAD", ox + 340.0f, 160, 10, kBlack, C::blue, false, B);
        }
        button ("s2_ms", "M/S", { 458, 40, 62, 16 }, C::white, 0);
        button ("s2_tube", "TUBE", { 458, 62, 62, 16 }, C::red, 0);
        knob ("s2a_drive", "DRIVE", 489, 124, 12, kBlack);
        button ("s2_in", "BYPASS", { 458, 160, 62, 16 }, C::green, 1);
    }
    bool dimSideB() const override { return proc.param ("s2_ms") < 0.5f; }
    void paintFace (Graphics& g) override
    {
        g.setColour (C::ink.withAlpha (0.85f)); g.setFont (FontOptions (8.2f, Font::bold));
        g.drawText ("LEFT / MID", Rectangle<float> (40, 3, 400, 10), Justification::centred);
        g.setColour (C::ink.withAlpha (dimB ? 0.3f : 0.85f));
        g.drawText ("RIGHT / SIDE", Rectangle<float> (566, 3, 400, 10), Justification::centred);
        // seccion central
        g.setColour (Colour (0xff0b0b0c)); g.fillRoundedRectangle (448, 8, 82, 176, 3);
        g.setColour (Colour (0xff2e3035)); g.drawRoundedRectangle (448, 8, 82, 176, 3, 1);
        g.setColour (C::ink); g.setFont (FontOptions (7.5f, Font::bold));
        g.drawText ("PARAMETERS", Rectangle<float> (448, 11, 82, 9), Justification::centred);
        // pantalla
        g.setColour (Colour (0xff0d2a1a)); g.fillRoundedRectangle (456, 22, 66, 14, 2);
        g.setColour (Colour (0xff5dff9a)); g.setFont (FontOptions (8.5f, Font::bold));
        const bool ms = proc.param ("s2_ms") > 0.5f, tube = proc.param ("s2_tube") > 0.5f;
        g.drawText (String (ms ? "M/S" : "STEREO") + (tube ? " TUBE" : " CLEAN"), Rectangle<float> (456, 22, 66, 14), Justification::centred);
        g.setColour (C::ink); g.setFont (FontOptions (11.0f, Font::bold));
        g.drawText ("TQ-4", Rectangle<float> (448, 82, 82, 14), Justification::centred);
        g.setColour (C::dim); g.setFont (FontOptions (6.8f));
        g.drawText ("TUBE EQUALIZER", Rectangle<float> (448, 96, 82, 9), Justification::centred);
        // separadores de columnas
        g.setColour (Colour (0xff26282c));
        for (float x : { 136.0f, 232.0f, 328.0f, 662.0f, 758.0f, 854.0f }) g.drawLine (x, 16, x, 138, 0.8f);
        g.drawLine (40, 142, 440, 142, 0.8f); g.drawLine (566, 142, 966 - 20, 142, 0.8f);
    }
    void tick() override
    {
        Unit::tick();
        const int st = (proc.param ("s2_ms") > 0.5f ? 1 : 0) + (proc.param ("s2_tube") > 0.5f ? 2 : 0);
        if (st != shown) { shown = st; repaint(); }
    }
private:
    int shown = -1;
};

// ------------------------------------------------------------------------------------------------ 03 compresor de valvulas
class TubeCompUnit : public Unit
{
public:
    TubeCompUnit (TopMasteringRackProcessor& p) : Unit (p, fTube, h3)
    {
        auto& P = proc;
        for (int s = 0; s < 2; ++s)
        {
            const bool B = s == 1;
            const String pre = B ? "s3b_" : "s3a_";
            const float ox = B ? 566.0f : 40.0f;
            knob (pre + "thr", "THRESHOLD", ox + 50, 46, 18, kBlack, C::blue, false, B);
            knob (pre + "mix", "MIX", ox + 352, 46, 16, kBlack, C::blue, false, B);
            vu (B ? std::function<float()> ([&P] { return P.gr3b.load(); }) : std::function<float()> ([&P] { return P.gr3a.load(); }),
                true, "TUBE GR", { (int) ox + 126, 10, 150, 66 });
            knob (pre + "att", "ATTACK", ox + 50, 112, 13, kBlack, C::blue, false, B);
            knob (pre + "sat", "SATURATION", ox + 150, 112, 13, kBlack, C::blue, false, B);
            knob (pre + "scf", "S.C. FILTER", ox + 252, 112, 13, kBlack, C::blue, false, B);
            knob (pre + "rel", "RELEASE", ox + 352, 112, 13, kBlack, C::blue, false, B);
            knob (pre + "inp", "INPUT", ox + 150, 154, 11, kBlack, C::blue, false, B);
            knob (pre + "out", "OUTPUT", ox + 252, 154, 11, kBlack, C::blue, false, B);
        }
        button ("s3_ms", "M/S", { 458, 40, 62, 16 }, C::white, 0);
        button ("s3_in", "BYPASS", { 458, 146, 62, 16 }, C::green, 1);
    }
    bool dimSideB() const override { return proc.param ("s3_ms") < 0.5f; }
    void paintFace (Graphics& g) override
    {
        g.setColour (C::ink.withAlpha (0.85f)); g.setFont (FontOptions (8.2f, Font::bold));
        g.drawText ("LEFT / MID", Rectangle<float> (40, 0, 400, 10), Justification::centred);
        g.setColour (C::ink.withAlpha (dimB ? 0.3f : 0.85f));
        g.drawText ("RIGHT / SIDE", Rectangle<float> (566, 0, 400, 10), Justification::centred);
        g.setColour (Colour (0xff0b0b0c)); g.fillRoundedRectangle (448, 8, 82, 162, 3);
        g.setColour (Colour (0xff2e3035)); g.drawRoundedRectangle (448, 8, 82, 162, 3, 1);
        g.setColour (C::ink); g.setFont (FontOptions (7.5f, Font::bold));
        g.drawText ("PARAMETERS", Rectangle<float> (448, 11, 82, 9), Justification::centred);
        g.setColour (Colour (0xff0d2a1a)); g.fillRoundedRectangle (456, 22, 66, 14, 2);
        g.setColour (Colour (0xff5dff9a)); g.setFont (FontOptions (8.5f, Font::bold));
        g.drawText (proc.param ("s3_ms") > 0.5f ? "M/S" : "STEREO LINK", Rectangle<float> (456, 22, 66, 14), Justification::centred);
        g.setColour (C::ink); g.setFont (FontOptions (11.0f, Font::bold));
        g.drawText ("VM-2", Rectangle<float> (448, 70, 82, 14), Justification::centred);
        g.setColour (C::dim); g.setFont (FontOptions (7.0f));
        g.drawFittedText ("VARI-MU\nTUBE COMP", Rectangle<int> (448, 86, 82, 22), Justification::centred, 2);
        brand (g, 451, 126, C::ink.withAlpha (0.75f), 0.7f);
        // valvulas encendidas (ventanita)
        for (int k = 0; k < 3; ++k)
        {
            const float x = 462.0f + k * 20.0f;
            g.setColour (Colour (0xff160b05)); g.fillRoundedRectangle (x, 112, 14, 9, 2);
            ColourGradient glow (Colour (0xffffa53a).withAlpha (0.9f), x + 7, 116, Colour (0xff3a1a05).withAlpha (0.2f), x + 14, 116, true);
            g.setGradientFill (glow); g.fillRoundedRectangle (x + 1, 113, 12, 7, 2);
        }
    }
    void tick() override
    {
        Unit::tick();
        const int st = proc.param ("s3_ms") > 0.5f ? 1 : 0;
        if (st != shown) { shown = st; repaint(); }
    }
private:
    int shown = -1;
};

// ------------------------------------------------------------------------------------------------ 04 transformador de master
class MbtUnit : public Unit
{
public:
    MbtUnit (TopMasteringRackProcessor& p) : Unit (p, fMbt, h4)
    {
        auto& P = proc;
        // ENTRADA
        knob ("s4_trim", "INPUT TRIM", 164, 56, 15, kRed);
        knob ("s4_hpf", "HPF FREQ", 164, 102, 10, kChrome);
        button ("s4_hpfOn", "HPF", { 196, 95, 30, 14 }, C::blue, 0);
        // EQ
        knob ("s4_lsF", "LF FREQ", 262, 50, 10, kChrome);
        knob ("s4_lsG", "LF GAIN", 262, 98, 13, kRed);
        knob ("s4_hsF", "HF FREQ", 322, 50, 10, kChrome);
        knob ("s4_hsG", "HF GAIN", 322, 98, 13, kRed);
        button ("s4_eqOn", "IN", { 347, 19, 22, 11 }, C::blue, 0);
        // COMP DE COLOR
        knob ("s4_scf", "S/C HPF", 402, 50, 10, kChrome);
        knob ("s4_thr", "THRESHOLD", 458, 50, 13, kChrome);
        knob ("s4_rel", "RELEASE", 514, 50, 10, kChrome);
        button ("s4_ratio", "5:1", { 388, 94, 30, 14 }, C::amber, 0);
        knob ("s4_blend", "BLEND", 458, 100, 11, kChrome);
        knob ("s4_gain", "GAIN", 514, 100, 11, kRed);
        button ("s4_cmpOn", "IN", { 527, 19, 22, 11 }, C::blue, 0);
        // ANCHO
        knob ("s4_width", "WIDTH", 588, 56, 14, kRed);
        knob ("s4_wHpf", "WIDTH HPF", 588, 102, 10, kChrome);
        button ("s4_wOn", "IN", { 603, 19, 22, 11 }, C::blue, 0);
        // TONO DE HIERRO
        knob ("s4_red", "RED", 656, 54, 11, kRed);
        knob ("s4_blue", "BLUE", 712, 54, 11, kChrome);
        knob ("s4_harm", "HARMONICS", 684, 100, 12, kChrome);
        button ("s4_clip", "CLIP", { 718, 96, 30, 14 }, C::amber, 0);
        // SALIDA
        knob ("s4_out", "OUTPUT TRIM", 800, 64, 17, kRed);
        ledBar ([&P] { return P.s4Out.load(); }, true, 16, { 852, 22, 12, 100 });
        button ("s4_in", "BYPASS", { 774, 106, 52, 15 }, C::green, 1);
    }
    void paintFace (Graphics& g) override
    {
        const Colour edge (0xff8a8f99);
        // placa de la marca
        g.setColour (C::ink); g.setFont (FontOptions (20.0f, Font::bold));
        g.drawText ("MT-1", Rectangle<float> (34, 30, 88, 24), Justification::centred);
        g.setColour (C::dim); g.setFont (FontOptions (7.6f));
        g.drawFittedText ("MASTER BUS\nTRANSFORMER", Rectangle<int> (34, 56, 88, 22), Justification::centred, 2);
        brand (g, 42, 96, C::ink.withAlpha (0.8f), 0.85f);
        section (g, { 128, 6, 106, 124 }, "INPUT", edge);
        section (g, { 238, 6, 136, 124 }, "EQUALIZER", edge);
        section (g, { 378, 6, 176, 124 }, "COLOR COMP", edge);
        section (g, { 558, 6, 72, 124 }, "WIDTH", edge);
        section (g, { 634, 6, 120, 124 }, "IRON TONE", edge);
        section (g, { 758, 6, 128, 124 }, "OUTPUT", edge);
        // LED de reduccion del comp de color
        const float a = jlimit (0.0f, 1.0f, gr / 6.0f);
        g.setColour (Colour (0xff080808)); g.fillEllipse (424, 92, 10, 10);
        g.setColour (C::amber.withAlpha (0.12f + 0.88f * a)); g.fillEllipse (425.5f, 93.5f, 7, 7);
        g.setColour (C::ink.withAlpha (0.8f)); g.setFont (FontOptions (6.8f, Font::bold));
        g.drawText ("GR", Rectangle<float> (420, 104, 18, 8), Justification::centred);
        // LEDs de seda roja y azul
        g.setColour (C::red.withAlpha (0.25f + 0.75f * jlimit (0.0f, 1.0f, red))); g.fillEllipse (640, 30, 6, 6);
        g.setColour (C::blue.withAlpha (0.25f + 0.75f * jlimit (0.0f, 1.0f, blue))); g.fillEllipse (740, 30, 6, 6);
        // escala del medidor
        g.setColour (C::dim); g.setFont (FontOptions (6.5f));
        int i = 0;
        for (const char* t : { "0", "-12", "-24", "-36", "-48" }) { g.drawText (t, Rectangle<float> (866, 18.0f + 25.0f * i, 18, 8), Justification::centredLeft); ++i; }
        // firma
        g.setColour (C::ink.withAlpha (0.7f)); g.setFont (FontOptions (FontOptions().withStyle ("Italic").withHeight (13.0f)));
        g.drawText ("HM", Rectangle<float> (900, 54, 44, 20), Justification::centred);
    }
    void tick() override
    {
        Unit::tick();
        const float a = proc.gr4.load(), r = proc.param ("s4_red") * 0.01f, b = proc.param ("s4_blue") * 0.01f;
        if (std::abs (a - gr) > 0.1f || r != red || b != blue) { gr = a; red = r; blue = b; repaint (410, 24, 340, 92); }
    }
private:
    float gr = 0, red = 0, blue = 0;
};

// ------------------------------------------------------------------------------------------------ 05 EQ M/S con saturacion
class MsqUnit : public Unit
{
public:
    MsqUnit (TopMasteringRackProcessor& p) : Unit (p, fMsq, h5)
    {
        const Colour bl (0xff3d8bff), rd (0xffff4a3a);
        for (int s = 0; s < 2; ++s)
        {
            const bool B = s == 1;
            const String pre = B ? "s5b_" : "s5a_";
            const float ox = B ? 582.0f : 40.0f;
            const char* bands[] { "l", "m", "h" };
            const char* names[] { "LOW", "MID", "HIGH" };
            for (int k = 0; k < 3; ++k)
            {
                const float x0 = ox + 34.0f + k * 128.0f, x1 = x0 + 56.0f;
                const String q = pre + bands[k];
                knob (q + "B", "BOOST", x0, 40, 14, kLedRing, bl, false, B);
                knob (q + "C", "CUT", x1, 40, 14, kLedRing, rd, false, B);
                knob (q + "F", String (names[k]) + " FREQ", x0, 98, 12, kBlack, C::blue, false, B);
                knob (q + "Q", "Q", x1, 98, 12, kBlack, C::blue, false, B);
                button (q + "S", "SAT", { (int) x0 + 6, 138, 44, 15 }, bl, 1, B);
            }
        }
        button ("s5_ms", "M/S", { 452, 46, 34, 15 }, C::white, 0);
        button ("s5_x2", "2X", { 494, 46, 34, 15 }, C::white, 0);
        button ("s5_soloM", "SOLO", { 452, 22, 34, 14 }, C::amber, 0);
        button ("s5_soloS", "SOLO", { 494, 22, 34, 14 }, C::amber, 0);
        knob ("s5_hpf", "HPF", 469, 98, 11, kBlack);
        knob ("s5_att", "ATT", 511, 98, 11, kBlack);
        button ("s5_in", "BYPASS", { 459, 136, 62, 16 }, C::green, 1);
    }
    bool dimSideB() const override { return proc.param ("s5_ms") < 0.5f; }
    void paintFace (Graphics& g) override
    {
        g.setColour (Colour (0xff0a0b0d)); g.fillRoundedRectangle (444, 8, 92, 162, 3);
        g.setColour (Colour (0xff283040)); g.drawRoundedRectangle (444, 8, 92, 162, 3, 1);
        g.setColour (C::ink); g.setFont (FontOptions (16.0f, Font::bold));
        g.drawText ("M", Rectangle<float> (452, 4, 34, 18), Justification::centred);
        g.drawText ("S", Rectangle<float> (494, 4, 34, 18), Justification::centred);
        // marca abajo (letras azules con brillo)
        g.setColour (Colour (0xff3d8bff).withAlpha (0.25f)); g.setFont (FontOptions (13.0f, Font::bold));
        g.drawText ("MSQ-3", Rectangle<float> (436, 156, 108, 18).translated (0.6f, 0.6f), Justification::centred);
        g.setColour (Colour (0xff6aa6ff));
        g.drawText ("MSQ-3", Rectangle<float> (436, 156, 108, 18), Justification::centred);
        g.setColour (C::ink.withAlpha (0.8f)); g.setFont (FontOptions (8.0f, Font::bold));
        g.drawText (proc.param ("s5_ms") > 0.5f ? "MID" : "LEFT / RIGHT", Rectangle<float> (40, 0, 380, 10), Justification::centred);
        g.setColour (C::ink.withAlpha (dimB ? 0.3f : 0.8f));
        g.drawText ("SIDE", Rectangle<float> (582, 0, 380, 10), Justification::centred);
        g.setColour (Colour (0xff1f2633));
        for (float x : { 156.0f, 284.0f, 698.0f, 826.0f }) g.drawLine (x, 16, x, 160, 0.8f);
        brand (g, 880, 160, C::ink.withAlpha (0.6f), 0.7f);
    }
    void tick() override
    {
        Unit::tick();
        const int st = proc.param ("s5_ms") > 0.5f ? 1 : 0;
        if (st != shown) { shown = st; repaint(); }
    }
private:
    int shown = -1;
};

// ------------------------------------------------------------------------------------------------ vista del rack
class RackView : public Component, private Timer
{
public:
    RackView (TopMasteringRackProcessor& p, TopMasteringRackEditor& e) : proc (p), ed (e)
    {
        setSize (TopMasteringRackEditor::W, TopMasteringRackEditor::H);
        units.add (new ConvUnit (p, false));
        units.add (new BusUnit (p));
        units.add (new TubeEqUnit (p));
        units.add (new TubeCompUnit (p));
        units.add (new MbtUnit (p));
        units.add (new MsqUnit (p));
        units.add (new ConvUnit (p, true));
        int y = HEADER;
        for (auto* u : units) { addAndMakeVisible (u); u->setTopLeftPosition (RX, y); y += u->getHeight() + GAP; }

        for (int i = 0; i < proc.getNumPrograms(); ++i) presets.addItem (proc.getProgramName (i), i + 1);
        presets.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
        presets.setTextWhenNothingSelected ("Presets");
        presets.onChange = [this] { const int id = presets.getSelectedId(); if (id > 0) proc.setCurrentProgram (id - 1); };
        addAndMakeVisible (presets);
        presets.setBounds (RX + RW + 22, 32, 192, 24);
        const float sizes[] { 0.55f, 0.65f, 0.72f, 0.85f, 1.0f, 1.15f };
        for (int i = 0; i < 6; ++i) zoom.addItem (String ((int) std::round (sizes[i] * 100)) + " %", i + 1);
        int sel = 3;
        for (int i = 0; i < 6; ++i) if (std::abs (sizes[i] - ed.getScale()) < 0.01f) sel = i + 1;
        zoom.setSelectedId (sel, dontSendNotification);
        zoom.onChange = [this, sizes]
        {
            const int id = zoom.getSelectedId();
            if (id > 0) { const float s = sizes[id - 1]; MessageManager::callAsync ([sp = Component::SafePointer<TopMasteringRackEditor> (&ed), s] { if (sp) sp->setScale (s); }); }
        };
        addAndMakeVisible (zoom);
        zoom.setBounds (RX, 32, 92, 24);
        startTimerHz (30);
    }
    void tickNow() { for (int k = 0; k < 20; ++k) for (auto* u : units) u->tick(); }
    void paint (Graphics& g) override
    {
        g.fillAll (C::bg);
        // cabecera
        g.setColour (C::gold); g.setFont (FontOptions (10.5f, Font::bold));
        g.drawText (spaced ("ANALOG MASTERING"), Rectangle<float> (0, 10, (float) getWidth(), 14), Justification::centred);
        g.setColour (C::txt); g.setFont (FontOptions (38.0f, Font::bold));
        g.drawText ("TOP MASTERING RACK", Rectangle<float> (0, 24, (float) getWidth(), 42), Justification::centred);
        g.setColour (C::gold); g.setFont (FontOptions (10.0f, Font::bold));
        g.drawText (spaced ("ANALOGHM  -  DJ PAVA HM MUSIC"), Rectangle<float> (0, 66, (float) getWidth(), 14), Justification::centred);
        g.setColour (C::line); g.drawHorizontalLine (HEADER - 8, (float) RX, (float) (getWidth() - RX));
        g.setColour (C::dim); g.setFont (FontOptions (9.0f));
        g.drawText ("TAMANO", Rectangle<float> ((float) RX, 18, 92, 12), Justification::centredLeft);
        g.drawText ("PRESETS", Rectangle<float> ((float) (RX + RW + 22), 18, 192, 12), Justification::centredLeft);

        // flechas y etiquetas a la derecha
        const char* kind[] { "D/A CONVERSION", "ANALOG / 01", "ANALOG / 02", "ANALOG / 03", "ANALOG / 04", "ANALOG / 05", "A/D CONVERSION" };
        const char* model[] { "Convert 32 HM", "BUS-2", "TQ-4 Tube EQ", "VM-2 Tube Comp", "MT-1 Transformer", "MSQ-3 M/S EQ", "Convert 32 HM" };
        const char* what[] { "Entrada y medidores", "Compresor de bus + EQ dinamica", "EQ de bobinas con valvulas", "Compresor de valvulas vari-mu",
                             "Entrada, EQ, comp de color, ancho, hierro", "EQ Mid/Side con saturacion", "Salida, techo y recorte" };
        const float lx = (float) (RX + RW + 26);
        for (int i = 0; i < units.size(); ++i)
        {
            auto b = units[i]->getBounds().toFloat();
            const float cy = b.getCentreY();
            g.setColour (C::gold); g.setFont (FontOptions (9.0f, Font::bold));
            g.drawText (kind[i], Rectangle<float> (lx, cy - 26, 200, 11), Justification::centredLeft);
            g.setColour (C::dim); g.setFont (FontOptions (10.0f));
            g.drawText ("AnalogHM", Rectangle<float> (lx, cy - 13, 200, 12), Justification::centredLeft);
            g.setColour (C::txt); g.setFont (FontOptions (15.5f, Font::bold));
            g.drawText (model[i], Rectangle<float> (lx, cy, 200, 18), Justification::centredLeft);
            g.setColour (C::dim.withAlpha (0.8f)); g.setFont (FontOptions (9.0f));
            g.drawText (what[i], Rectangle<float> (lx, cy + 18, 210, 12), Justification::centredLeft);
            if (i + 1 < units.size())
            {
                const float ax = (float) (RX + RW / 2), ay = b.getBottom() + GAP * 0.5f;
                g.setColour (Colour (0xffb8bcc4));
                g.drawLine (ax, ay - 6, ax, ay + 4, 1.3f);
                Path arrow; arrow.addTriangle (ax - 4, ay + 2, ax + 4, ay + 2, ax, ay + 7);
                g.fillPath (arrow);
            }
        }
        // pie
        g.setColour (C::line); g.drawHorizontalLine (getHeight() - FOOT + 6, (float) RX, (float) (getWidth() - RX));
        g.setColour (C::dim); g.setFont (FontOptions (9.5f, Font::bold));
        g.drawText (spaced ("DIGITAL  /  ANALOG  /  DIGITAL"), Rectangle<float> (0, (float) (getHeight() - FOOT + 12), (float) getWidth(), 14), Justification::centred);
    }
private:
    static String spaced (const String& s) { String r; for (auto c : s) { r << String::charToString (c) << " "; } return r.trimEnd(); }
    void timerCallback() override { for (auto* u : units) u->tick(); }
    TopMasteringRackProcessor& proc;
    TopMasteringRackEditor& ed;
    OwnedArray<Unit> units;
    ComboBox presets, zoom;
};
} // namespace tmrui

// ================================================================================================ editor
TopMasteringRackEditor::TopMasteringRackEditor (TopMasteringRackProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    lnf = std::make_unique<tmrui::RackLnF>();
    setLookAndFeel (lnf.get());
    const float saved = proc.uiScale.load();
    if (saved >= 0.5f && saved <= 1.2f) scale = saved;
    view = std::make_unique<tmrui::RackView> (p, *this);
    addAndMakeVisible (*view);
    setResizable (false, false);
    setSize ((int) std::round (W * scale), (int) std::round (H * scale));
}
TopMasteringRackEditor::~TopMasteringRackEditor() { setLookAndFeel (nullptr); }
void TopMasteringRackEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff0b0e13)); }
void TopMasteringRackEditor::resized()
{
    const float s = (float) getWidth() / (float) W;
    view->setTransform (juce::AffineTransform::scale (s));
    view->setBounds (0, 0, W, H);
}
void TopMasteringRackEditor::setScale (float s)
{
    scale = juce::jlimit (0.5f, 1.2f, s);
    proc.uiScale = scale;
    setSize ((int) std::round (W * scale), (int) std::round (H * scale));
}
void TopMasteringRackEditor::tickNow() { view->tickNow(); }
