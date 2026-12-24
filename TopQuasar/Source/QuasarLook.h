// TOP QUASAR: aspecto de hardware (perillas de metal, botones con luz) y colores
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>

namespace qz
{
namespace col
{
    inline const juce::Colour chassisTop { 0xff2b2e37 }, chassisLow { 0xff17191f };
    inline const juce::Colour screen { 0xff070914 }, screenEdge { 0xff20263c };
    inline const juce::Colour cyan { 0xff6fe3ff }, violet { 0xffb58cff }, amber { 0xffffc46b }, red { 0xffff6a6a }, green { 0xff7dffb0 };
    inline const juce::Colour text { 0xffe9e6df }, dim { 0xff8d93a3 }, panel { 0xff20232b };
}

inline juce::Font font (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}

class Look : public juce::LookAndFeel_V4
{
public:
    Look()
    {
        setColour (juce::Slider::textBoxTextColourId, col::text);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, col::violet.withAlpha (0.45f));
        setColour (juce::Label::textColourId, col::text);
        setColour (juce::ComboBox::textColourId, col::text);
        setColour (juce::PopupMenu::backgroundColourId, col::panel);
        setColour (juce::PopupMenu::textColourId, col::text);
        setColour (juce::PopupMenu::headerTextColourId, col::cyan);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::violet.withAlpha (0.35f));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::TextButton::textColourOffId, col::dim);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (13.5f); }
    juce::Font getPopupMenuFont() override { return font (14.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return font (juce::jmin (13.0f, h * 0.55f), true); }
    juce::Font getLabelFont (juce::Label& l) override { return font (juce::jmin (12.5f, l.getHeight() * 0.85f)); }

    // perilla: aro de luz + cuerpo de metal torneado + indicador
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        const float size = (float) juce::jmin (w, h);
        const float cx = x + w * 0.5f, cy = y + h * 0.5f, r = size * 0.5f - 2.0f;
        if (r < 6.0f) return;
        const float ang = a0 + pos * (a1 - a0);
        const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);

        juce::Path track, lit;
        track.addCentredArc (cx, cy, r, r, 0.0f, a0, a1, true);
        g.setColour (juce::Colour (0xff0b0d12));
        g.strokePath (track, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
        const float from = bipolar ? a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0) : a0;
        lit.addCentredArc (cx, cy, r, r, 0.0f, juce::jmin (from, ang), juce::jmax (from, ang), true);
        g.setColour (accent.withAlpha (s.isEnabled() ? 0.25f : 0.1f));
        g.strokePath (lit, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent.withAlpha (s.isEnabled() ? 1.0f : 0.35f));
        g.strokePath (lit, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float br = r - 5.0f;
        const int d = juce::roundToInt (br * 2.0f);
        g.drawImage (knobBody (d), juce::Rectangle<float> (cx - br - 4.0f, cy - br - 4.0f, br * 2.0f + 8.0f, br * 2.0f + 8.0f));

        const float s0 = std::sin (ang), c0 = std::cos (ang);
        g.setColour (juce::Colour (0xfffdfbf5));
        g.drawLine (cx + s0 * br * 0.38f, cy - c0 * br * 0.38f, cx + s0 * br * 0.86f, cy - c0 * br * 0.86f, juce::jmax (1.8f, br * 0.09f));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = b.getToggleState();
        const auto accent = b.findColour (juce::TextButton::buttonOnColourId);
        if (b.getProperties().contains ("led"))
        {
            // lucecita de encendido
            const float d = juce::jmin (r.getWidth(), r.getHeight()) - 3.0f;
            auto dot = juce::Rectangle<float> (d, d).withCentre (r.getCentre());
            g.setColour (juce::Colour (0xff05060a)); g.fillEllipse (dot.expanded (2.0f));
            if (on) { g.setColour (accent.withAlpha (0.35f)); g.fillEllipse (dot.expanded (3.5f)); }
            g.setGradientFill (juce::ColourGradient (on ? accent.brighter (0.8f) : juce::Colour (0xff4a4f5c), dot.getX(), dot.getY(),
                                                     on ? accent.darker (0.2f) : juce::Colour (0xff1c1f27), dot.getRight(), dot.getBottom(), true));
            g.fillEllipse (dot);
            return;
        }
        g.setGradientFill (juce::ColourGradient (juce::Colour (down ? 0xff14161c : 0xff363a46), 0.0f, r.getY(),
                                                 juce::Colour (down ? 0xff262a33 : 0xff1b1e26), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 5.0f);
        if (on) { g.setColour (accent.withAlpha (0.32f)); g.fillRoundedRectangle (r, 5.0f); }
        g.setColour (on ? accent : juce::Colour (over ? 0xff6b7284 : 0xff454a58));
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool down) override
    {
        if (b.getProperties().contains ("led")) return;
        LookAndFeel_V4::drawButtonText (g, b, over, down);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (1.0f);
        g.setColour (col::screen); g.fillRoundedRectangle (r, 5.0f);
        g.setColour (box.hasKeyboardFocus (true) ? col::cyan : col::screenEdge.brighter (0.4f)); g.drawRoundedRectangle (r, 5.0f, 1.0f);
        juce::Path p;
        const float cx = w - 13.0f, cy = h * 0.5f;
        p.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
        g.setColour (col::cyan); g.fillPath (p);
    }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& l) override
    {
        l.setBounds (4, 1, box.getWidth() - 24, box.getHeight() - 2);
        l.setFont (getComboBoxFont (box));
    }

private:
    // el cuerpo de cada tamano se dibuja una vez y se guarda aqui (miembro, nunca static:
    // asi se libera al cerrar la ventana y no traba al DAW al quitar el plugin)
    const juce::Image& knobBody (int d)
    {
        auto it = bodies.find (d);
        if (it != bodies.end()) return it->second;
        const int k = 3, side = (d + 8) * k;
        juce::Image img (juce::Image::ARGB, side, side, true);
        {
            juce::Graphics g (img);     // se cierra antes de usar la imagen (Direct2D pinta al cerrar)
            g.addTransform (juce::AffineTransform::scale ((float) k));
            paintKnobBody (g, d);
        }
        return bodies.emplace (d, img).first->second;
    }
    static void paintKnobBody (juce::Graphics& g, int d)
    {
        const float c = (d + 8) * 0.5f, r = d * 0.5f;
        // sombra
        for (int i = 6; i >= 1; --i)
        {
            g.setColour (juce::Colours::black.withAlpha (0.09f));
            g.fillEllipse (c - r - i * 0.5f, c - r + 2.0f - i * 0.3f, 2.0f * r + i, 2.0f * r + i);
        }
        // borde estriado
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6b707d), c - r, c - r, juce::Colour (0xff15171d), c + r, c + r, false));
        g.fillEllipse (c - r, c - r, 2.0f * r, 2.0f * r);
        const int teeth = juce::jmax (18, (int) (r * 1.7f));
        for (int i = 0; i < teeth; ++i)
        {
            const float a = i * juce::MathConstants<float>::twoPi / teeth;
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.drawLine (c + std::sin (a) * r * 0.86f, c - std::cos (a) * r * 0.86f, c + std::sin (a) * r * 0.99f, c - std::cos (a) * r * 0.99f, 0.9f);
        }
        // tapa de aluminio torneado
        const float cr = r * 0.8f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd9dbe1), c - cr * 0.7f, c - cr, juce::Colour (0xff4a4f5b), c + cr * 0.6f, c + cr, false));
        g.fillEllipse (c - cr, c - cr, 2.0f * cr, 2.0f * cr);
        juce::Random rnd (d * 31 + 7);
        for (float rr = cr - 0.6f; rr > 1.0f; rr -= 0.75f)
        {
            g.setColour ((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.03f + rnd.nextFloat() * 0.07f));
            g.drawEllipse (c - rr, c - rr, 2.0f * rr, 2.0f * rr, 0.6f);
        }
        // reflejos cruzados del torneado
        for (int i = 0; i < 2; ++i)
        {
            juce::Path wedge;
            const float a = juce::MathConstants<float>::pi * (i == 0 ? -0.22f : 0.78f);
            wedge.addPieSegment (c - cr, c - cr, 2.0f * cr, 2.0f * cr, a - 0.3f, a + 0.3f, 0.0f);
            g.setColour (juce::Colours::white.withAlpha (0.12f));
            g.fillPath (wedge);
        }
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawEllipse (c - cr, c - cr, 2.0f * cr, 2.0f * cr, 1.0f);
        // centro oscuro donde va la linea
        g.setColour (juce::Colour (0xff1b1e26).withAlpha (0.82f));
        g.fillEllipse (c - cr * 0.93f, c - cr * 0.93f, 1.86f * cr, 1.86f * cr);
    }
    std::map<int, juce::Image> bodies;
};
} // namespace qz
