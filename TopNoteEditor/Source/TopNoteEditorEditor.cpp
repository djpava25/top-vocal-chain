#include "TopNoteEditorEditor.h"
#include "TopNoteData.h"

using namespace tne;

namespace
{
juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
template <typename T> T lim (T v, T a, T b) { return v < a ? a : v > b ? b : v; }
float widthOfText (const juce::Font& f, const juce::String& s) { return juce::GlyphArrangement::getStringWidth (f, s); }
juce::Image load (const char* d, int n) { return juce::ImageFileFormat::loadFrom (d, (size_t) n); }
juce::String pct (double v) { return juce::String (juce::roundToInt (v * 100)) + " %"; }
juce::String signedText (double v, int dec, const juce::String& unit)
{
    const auto t = juce::String (std::abs (v), dec);
    const bool zero = t.getDoubleValue() == 0.0;
    return (zero ? juce::String() : v > 0 ? juce::String ("+") : U ("−")) + t + unit;
}
// imagen en memoria normal: se le pintan los pixeles a mano y solo al final se pasa a la tarjeta grafica
juce::Image soft (int w, int h, bool clear) { return juce::Image (juce::Image::ARGB, w, h, clear, juce::SoftwareImageType()); }
juce::Colour of (feather::Rgb c) { return juce::Colour::fromFloatRGBA (c.r, c.g, c.b, 1.0f); }
struct GridStep
{
    const char* name;
    double beats;
};
const GridStep grids[]{ { "Libre", 0 },   { "1/4", 1 }, { "1/8", 0.5 }, { "1/8 tresillo", 1.0 / 3 }, { "1/16", 0.25 }, { "1/16 tresillo", 1.0 / 6 },
                        { "1/32", 0.125 } };
}

//==============================================================================
Art::Art()
{
    jungle = load (TopNoteData::selva_jpg, TopNoteData::selva_jpgSize);
    stone = load (TopNoteData::malaquita_jpg, TopNoteData::malaquita_jpgSize);
    pearl = load (TopNoteData::nacar_jpg, TopNoteData::nacar_jpgSize);
    knobs = load (TopNoteData::larimar_jpg, TopNoteData::larimar_jpgSize);
    knobMask = load (TopNoteData::larimar_alfa_png, TopNoteData::larimar_alfa_pngSize);
    display = juce::Typeface::createSystemTypefaceFor (TopNoteData::Shrikhand_ttf, (size_t) TopNoteData::Shrikhand_ttfSize);
    medium = juce::Typeface::createSystemTypefaceFor (TopNoteData::MuktaMedium_ttf, (size_t) TopNoteData::MuktaMedium_ttfSize);
    bold = juce::Typeface::createSystemTypefaceFor (TopNoteData::MuktaBold_ttf, (size_t) TopNoteData::MuktaBold_ttfSize);
    const char* d[]{
        "M12 3v18M3 12h18M9 6l3-3 3 3M9 18l3 3 3-3M6 9l-3 3 3 3M18 9l3 3-3 3",
        "M2 12c1.4-7.5 3.4-7.5 5 0s3.6 7.5 5 0 3.6-7.5 5 0 3.6 7.5 5 0",
        "M3 16c3-11 6-1 9-5s5-6 9-4M3 20.5h18",
        "M2 18h5c6 0 4-12 10-12h5",
        "M3 11c4-5 6-2 9-3 3 1 5-2 9 3-3 6-6 7-9 7s-6-1-9-7zM6.5 11.6c4 .9 7 .9 11 0",
        "M4 20v-6M9.3 20V9M14.6 20V4M20 20v-9",
        "M3 8h11c4 0 4-5 1-5M3 12.5h15.5c4 0 4 6 0 6M3 17h7.5c3 0 3 4 0 4",
        "M8.3 7.8L20 17.5M8.3 16.2L20 6.5M8.8 6a2.7 2.7 0 1 0-5.4 0a2.7 2.7 0 1 0 5.4 0zM8.8 18a2.7 2.7 0 1 0-5.4 0a2.7 2.7 0 1 0 5.4 0z",
        "M9 6.5L4 11.5l5 5M4.4 11.5H14c4 0 6.5 2.4 6.5 6.5",
        "M15 6.5l5 5-5 5M19.6 11.5H10c-4 0-6.5 2.4-6.5 6.5",
        "M7.5 4.2v15.6L20 12z",
        "M6.5 6.5h11v11h-11z",
        "M17 3l3 3-3 3M19.6 6H8.4C5 6 3.4 8 3.4 11M7 21l-3-3 3-3M4.4 18h11.2c3.4 0 5-2 5-5",
        "M4 9V4h5M20 9V4h-5M4 15v5h5M20 15v5h-5",
        "M3.5 7H13M18 7h2.5M3.5 17H6M11 17h9.5M18 7a2.5 2.5 0 1 0-5 0a2.5 2.5 0 1 0 5 0zM11 17a2.5 2.5 0 1 0-5 0a2.5 2.5 0 1 0 5 0z",
        "M14 4h6v6M20 4l-8.5 8.5M18 14v6H4V6h6",
        "M10 14a4 4 0 0 0 6 .4l3-3a4.2 4.2 0 0 0-6-6l-1.5 1.5M14 10a4 4 0 0 0-6-.4l-3 3a4.2 4.2 0 0 0 6 6l1.5-1.5"
    };
    for (size_t i = 0; i < icons.size(); ++i) icons[i] = juce::Drawable::parseSVGPath (d[i]);
    // el emblema: una pluma con fondo transparente (se dibuja sobre negro y sobre blanco para saber que es pluma y que no)
    const int W = 440, H = 170;
    juce::Image im[2];
    for (int k = 0; k < 2; ++k)
    {
        im[k] = soft (W, H, true);
        {
            juce::Graphics g (im[k]);
            g.fillAll (k == 0 ? juce::Colours::black : juce::Colours::white);
        }
        juce::Image::BitmapData b (im[k], juce::Image::BitmapData::readWrite);
        feather::Surface s{ b.data, W, H, b.lineStride };
        feather::Shape f;
        f.px = 2.6f;
        f.seed = 77;
        f.quill = 6;
        f.start = 84;
        f.end = W - 6;
        f.col = 0;
        f.y.resize ((size_t) W);
        f.w.resize ((size_t) W);
        for (int x = 0; x < W; ++x)
        {
            const float t = lim (((float) x - f.start) / (f.end - f.start), 0.0f, 1.0f);
            f.y[(size_t) x] = (float) H * 0.5f - 13.0f * std::sin (t * 2.6f);
            f.w[(size_t) x] = (float) x < f.start ? 0.0f : 60.0f * std::pow (std::sin (juce::MathConstants<float>::pi * (0.10f + 0.80f * t)), 0.7f);
        }
        feather::draw (s, f, 0, W);
    }
    crest = soft (W, H, true);
    {
        juce::Image::BitmapData a (im[0], juce::Image::BitmapData::readOnly), w (im[1], juce::Image::BitmapData::readOnly),
            o (crest, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
            {
                const auto* p = a.getPixelPointer (x, y);
                const auto* q = w.getPixelPointer (x, y);
                const int al = juce::jlimit (0, 255, 255 - (q[1] - p[1]));
                auto* z = o.getPixelPointer (x, y);
                for (int c = 0; c < 3; ++c) z[c] = (juce::uint8) juce::jmin ((int) p[c], al);
                z[3] = (juce::uint8) al;
            }
    }
}

void Art::icon (juce::Graphics& g, Icon i, juce::Rectangle<float> r, juce::Colour c, float thick) const
{
    const float s = juce::jmin (r.getWidth(), r.getHeight()) / 24.0f;
    const auto t = juce::AffineTransform::scale (s).translated (r.getCentreX() - 12 * s, r.getCentreY() - 12 * s);
    g.setColour (c);
    const auto& p = icons[(size_t) i];
    if (i == IcPlay || i == IcStop)
        g.fillPath (p, t);
    else
        g.strokePath (p, juce::PathStrokeType (thick / s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t);
}

void Art::panel (juce::Graphics& g, juce::Rectangle<int> r, int offset, float shade) const
{
    g.saveState();
    g.reduceClipRegion (r);
    g.setOpacity (1.0f);
    const int W = stone.getWidth(), H = stone.getHeight();
    for (int y = r.getHeight() > H ? r.getY() : r.getY() - (H - r.getHeight()) / 2; y < r.getBottom(); y += H)
        for (int x = r.getX() - offset; x < r.getRight(); x += W)
        {
            const int k = (y - r.getY()) / juce::jmax (1, H);
            g.drawImageAt (stone, x - (k * 611) % W, y);
            if (k > 0) g.drawImageAt (stone, x - (k * 611) % W + W, y);
        }
    g.setColour (col::deep.withAlpha (shade));
    g.fillRect (r);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.07f), 0, (float) r.getY(), juce::Colours::transparentWhite, 0,
                                             (float) r.getY() + (float) r.getHeight() * 0.5f, false));
    g.fillRect (r);
    g.restoreState();
}

void Art::knob (juce::Graphics& g, juce::Rectangle<float> r, double v)
{
    const float sc = juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int size = juce::jlimit (24, 300, juce::roundToInt (r.getWidth() * sc)),
              fr = juce::jlimit (0, frames - 1, juce::roundToInt (v * (frames - 1)));
    KnobSet* s = nullptr;
    for (auto& q : sets)
        if (q.size == size) s = &q;
    if (s == nullptr)
    {
        s = &sets[(size_t) nextSet];
        nextSet = (nextSet + 1) % (int) sets.size();
        *s = {};
        s->size = size;
    }
    auto& im = s->f[(size_t) fr];
    if (im.isNull())
    {
        // reduccion por promedio de area: el granulado del aro no centellea
        const juce::Image::BitmapData a (knobs, juce::Image::BitmapData::readOnly), m (knobMask, juce::Image::BitmapData::readOnly);
        auto t = soft (size, size, true);
        {
            juce::Image::BitmapData o (t, juce::Image::BitmapData::writeOnly);
            const int cx = (fr % perRow) * cell, cy = (fr / perRow) * cell;
            const double k = (double) cell / size;
            for (int y = 0; y < size; ++y)
                for (int x = 0; x < size; ++x)
                {
                    double R = 0, G = 0, B = 0, A = 0, w = 0;
                    for (int j = (int) (y * k); j < juce::jmin (cell, (int) std::ceil ((y + 1) * k)); ++j)
                        for (int i = (int) (x * k); i < juce::jmin (cell, (int) std::ceil ((x + 1) * k)); ++i)
                        {
                            const double q = juce::jmin (j + 1.0, (y + 1) * k) - juce::jmax ((double) j, y * k),
                                         p = juce::jmin (i + 1.0, (x + 1) * k) - juce::jmax ((double) i, x * k), u = p * q;
                            const auto c = a.getPixelColour (cx + i, cy + j);
                            const double al = m.getPixelColour (i, j).getFloatRed();
                            R += c.getRed() * al * u;
                            G += c.getGreen() * al * u;
                            B += c.getBlue() * al * u;
                            A += al * u;
                            w += u;
                        }
                    auto* d = o.getPixelPointer (x, y);
                    d[0] = (juce::uint8) (B / w);
                    d[1] = (juce::uint8) (G / w);
                    d[2] = (juce::uint8) (R / w);
                    d[3] = (juce::uint8) (A / w * 255.0 + 0.5);
                }
        }
        im = juce::NativeImageType().convert (t);
    }
    g.setOpacity (1.0f);
    g.drawImage (im, r);
}

//==============================================================================
Look::Look (Art& a) : art (a)
{
    setDefaultSansSerifTypeface (a.medium);
    setColour (juce::ComboBox::textColourId, col::ink);
    setColour (juce::PopupMenu::backgroundColourId, col::jungle);
    setColour (juce::PopupMenu::textColourId, col::ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::gold);
    setColour (juce::PopupMenu::highlightedTextColourId, col::deep);
    setColour (juce::TooltipWindow::textColourId, col::ink);
}
void Look::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (col::deep.withAlpha (b.isMouseOver (true) ? 0.72f : 0.55f));
    g.fillRoundedRectangle (r, 9);
    g.setColour (col::ink.withAlpha (0.16f));
    g.drawRoundedRectangle (r, 9, 1);
    juce::Path p;
    const float x = (float) w - 16, y = (float) h * 0.5f;
    p.startNewSubPath (x - 4, y - 2);
    p.lineTo (x, y + 2.5f);
    p.lineTo (x + 4, y - 2);
    g.setColour (col::sage);
    g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
juce::Font Look::getComboBoxFont (juce::ComboBox&) { return art.text (14.0f); }
void Look::positionComboBoxText (juce::ComboBox& b, juce::Label& l)
{
    l.setBounds (8, 1, b.getWidth() - 30, b.getHeight() - 2);
    l.setFont (getComboBoxFont (b));
}
juce::Font Look::getPopupMenuFont() { return art.text (14.0f); }
void Look::getIdealPopupMenuItemSize (const juce::String& t, bool sep, int, int& w, int& h)
{
    if (sep)
    {
        w = 50;
        h = 9;
        return;
    }
    h = 28;
    w = (int) widthOfText (getPopupMenuFont(), t) + 60;
}
void Look::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (col::jungle);
    g.setColour (col::gold.withAlpha (0.55f));
    g.drawRect (0, 0, w, h, 1);
}
void Look::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& r, bool sep, bool on, bool hi, bool tick, bool sub,
                              const juce::String& t, const juce::String& key, const juce::Drawable*, const juce::Colour*)
{
    if (sep)
    {
        g.setColour (col::ink.withAlpha (0.14f));
        g.fillRect (r.getX() + 10, r.getCentreY(), r.getWidth() - 20, 1);
        return;
    }
    if (hi && on)
    {
        g.setColour (col::gold);
        g.fillRoundedRectangle (r.toFloat().reduced (4, 1), 6);
    }
    const auto c = ! on ? col::sage.withAlpha (0.45f) : hi ? col::deep : col::ink;
    g.setColour (c);
    g.setFont (getPopupMenuFont());
    g.drawText (t, r.withTrimmedLeft (30).withTrimmedRight (18), juce::Justification::centredLeft);
    if (key.isNotEmpty()) g.drawText (key, r.withTrimmedRight (14), juce::Justification::centredRight);
    if (tick)
    {
        juce::Path p;
        const float x = (float) r.getX() + 12, y = (float) r.getCentreY();
        p.startNewSubPath (x, y);
        p.lineTo (x + 3.5f, y + 4);
        p.lineTo (x + 10, y - 4.5f);
        g.strokePath (p, juce::PathStrokeType (2, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    if (sub)
    {
        juce::Path p;
        const float x = (float) r.getRight() - 14, y = (float) r.getCentreY();
        p.startNewSubPath (x - 3, y - 4);
        p.lineTo (x + 1.5f, y);
        p.lineTo (x - 3, y + 4);
        g.strokePath (p, juce::PathStrokeType (1.6f));
    }
}
juce::TextLayout Look::tip (const juce::String& s, juce::Colour c) const
{
    juce::AttributedString a;
    a.setJustification (juce::Justification::centredLeft);
    a.append (s, art.text (13.5f), c);
    juce::TextLayout l;
    l.createLayoutWithBalancedLineLengths (a, 320.0f);
    return l;
}
juce::Rectangle<int> Look::getTooltipBounds (const juce::String& s, juce::Point<int> p, juce::Rectangle<int> area)
{
    const auto l = tip (s, col::ink);
    const int w = (int) l.getWidth() + 24, h = (int) l.getHeight() + 14;
    return juce::Rectangle<int> (p.x > area.getCentreX() ? p.x - (w + 12) : p.x + 18, p.y > area.getCentreY() ? p.y - (h + 8) : p.y + 14, w, h)
        .constrainedWithin (area);
}
void Look::drawTooltip (juce::Graphics& g, const juce::String& s, int w, int h)
{
    g.fillAll (col::jungle);
    g.setColour (col::gold.withAlpha (0.6f));
    g.drawRect (0, 0, w, h, 1);
    tip (s, col::ink).draw (g, juce::Rectangle<float> (12, 6, (float) w - 24, (float) h - 12));
}
void Look::drawCallOutBoxBackground (juce::CallOutBox&, juce::Graphics& g, const juce::Path& p, juce::Image&)
{
    g.setColour (col::jungle);
    g.fillPath (p);
    g.setColour (col::gold.withAlpha (0.7f));
    g.strokePath (p, juce::PathStrokeType (1.4f));
}
void Look::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vert, int s, int n, bool over, bool down)
{
    g.setColour (col::sage.withAlpha (down ? 0.8f : over ? 0.6f : 0.4f));
    g.fillRoundedRectangle ((vert ? juce::Rectangle<int> (x, s, w, n) : juce::Rectangle<int> (s, y, n, h)).toFloat().reduced (2), 3);
}

//==============================================================================
void Btn::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();
    const float dim = isEnabled() ? 1.0f : 0.35f;
    juce::Colour ink = col::ink;
    if (kind == Rail)
    {
        if (on)
        {
            juce::Path p;
            p.addRoundedRectangle (r.reduced (3, 2), 10);
            g.saveState();
            g.reduceClipRegion (p);
            g.drawImage (art.pearl, r, juce::RectanglePlacement::fillDestination);
            g.restoreState();
            g.setColour (col::gold);
            g.strokePath (p, juce::PathStrokeType (1.4f));
            ink = col::ebony;
        }
        else if (over)
        {
            g.setColour (col::ink.withAlpha (0.10f));
            g.fillRoundedRectangle (r.reduced (3, 2), 10);
        }
        else
            ink = col::ink.withAlpha (0.82f);
        art.icon (g, (Icon) ic, r.withTrimmedBottom (r.getHeight() * 0.34f).withTrimmedTop (r.getHeight() * 0.10f).withSizeKeepingCentre (23, 23),
                  ink, 1.8f);
        g.setColour (ink);
        g.setFont (art.text (11.5f));
        g.drawText (getButtonText(), r.withTop (r.getBottom() - r.getHeight() * 0.36f), juce::Justification::centredTop);
        return;
    }
    juce::Colour fill = col::deep.withAlpha (over ? 0.72f : 0.50f);
    if (kind == Quiet) fill = col::ink.withAlpha (over ? 0.12f : 0.0f);
    if (kind == Rose) fill = on ? col::rose : col::rose.withAlpha (over ? 1.0f : 0.90f);
    if (kind == Gold) fill = col::gold.withAlpha (over ? 1.0f : 0.92f);
    if (on && kind != Rose) fill = col::gold;
    if (down) fill = fill.darker (0.15f);
    if (kind == Gold || kind == Rose || on) ink = kind == Rose ? juce::Colour (0xff2a0312) : col::deep;
    g.setColour (fill.withMultipliedAlpha (dim));
    g.fillRoundedRectangle (r, 9);
    if (kind == Plain && ! on)
    {
        g.setColour (col::ink.withAlpha (0.16f * dim));
        g.drawRoundedRectangle (r, 9, 1);
    }
    ink = ink.withMultipliedAlpha (dim);
    const auto t = getButtonText();
    g.setFont (kind == Gold || kind == Rose ? art.strong (14.0f) : art.text (14.0f));
    const float tw = t.isEmpty() ? 0.0f : widthOfText (g.getCurrentFont(), t), iw = ic >= 0 ? 17.0f : 0.0f, gap = tw > 0 && iw > 0 ? 7.0f : 0.0f;
    float x = r.getCentreX() - (tw + iw + gap) * 0.5f;
    if (ic >= 0)
    {
        art.icon (g, (Icon) ic, { x, r.getCentreY() - 8.5f, 17, 17 }, ink, 1.8f);
        x += iw + gap;
    }
    g.setColour (ink);
    if (tw > 0) g.drawText (t, juce::Rectangle<float> (x, r.getY(), tw + 4, r.getHeight()), juce::Justification::centredLeft, false);
}

//==============================================================================
void Knob::set (double v, bool on, const juce::String& w)
{
    if (held) return;
    if (std::abs (v - value) < 1e-6 && w == word && on == active) return;
    value = v;
    word = w;
    active = on;
    setAlpha (on ? 1.0f : 0.38f);
    repaint();
}
void Knob::put (double v)
{
    v = lim (v, mn, mx);
    if (std::abs (v - value) < 1e-9) return;
    value = v;
    word.clear();
    if (change) change (v);
    repaint();
}
void Knob::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float d = juce::jmin (b.getWidth() - 14, b.getHeight() - 50);
    const auto r = juce::Rectangle<float> (b.getCentreX() - d / 2, 24, d, d);
    const double u = (value - mn) / (mx - mn);
    const float a0 = -2.356f, a1 = 2.356f, z = (float) (a0 + (a1 - a0) * u), c0 = centre ? (float) (a0 + (a1 - a0) * (0 - mn) / (mx - mn)) : a0;
    g.setColour (held ? col::ink : col::sage);
    g.setFont (art.text (13.0f));
    g.drawText (name, b.withHeight (18), juce::Justification::centred, false);
    juce::Path tr, fi;
    tr.addCentredArc (r.getCentreX(), r.getCentreY(), d / 2 + 4, d / 2 + 4, 0, a0, a1, true);
    fi.addCentredArc (r.getCentreX(), r.getCentreY(), d / 2 + 4, d / 2 + 4, 0, juce::jmin (c0, z), juce::jmax (c0, z), true);
    g.setColour (col::deep.withAlpha (0.75f));
    g.strokePath (tr, juce::PathStrokeType (3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs (z - c0) > 0.02f)
    {
        g.setColour (over || held ? col::gold.brighter (0.25f) : col::gold);
        g.strokePath (fi, juce::PathStrokeType (3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.fillEllipse (r.translated (0, 3).reduced (1));
    art.knob (g, r, u);
    // aguja nitida por encima del render, para que se lea tambien en pequeno
    const float cx = r.getCentreX(), cy = r.getCentreY(), sx = std::sin (z), sy = -std::cos (z);
    juce::Path p;
    p.startNewSubPath (cx + sx * d * 0.12f, cy + sy * d * 0.12f);
    p.lineTo (cx + sx * d * 0.335f, cy + sy * d * 0.335f);
    g.setColour (col::deep.withAlpha (0.55f));
    g.strokePath (p, juce::PathStrokeType (d * 0.085f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (juce::Colour (0xfffff6df));
    g.strokePath (p, juce::PathStrokeType (d * 0.050f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (held ? col::gold : col::ink);
    g.setFont (art.strong (15.0f));
    g.drawText (word.isNotEmpty() && ! held ? word
                : show                      ? show (value)
                                            : juce::String (value, 1),
                b.withTop (r.getBottom() + 5), juce::Justification::centredTop, false);
}
void Knob::mouseDown (const juce::MouseEvent& e)
{
    if (! active || e.mods.isPopupMenu()) return;
    held = true;
    moved = false;
    start = value;
    repaint();
}
void Knob::mouseDrag (const juce::MouseEvent& e)
{
    if (! held) return;
    if (! moved)
    {
        if (std::abs (e.getDistanceFromDragStartY()) < 2 && std::abs (e.getDistanceFromDragStartX()) < 2) return;
        moved = true;
        if (begin) begin();
    }
    const double k = (mx - mn) / (e.mods.isShiftDown() || e.mods.isAltDown() ? 900.0 : 180.0);
    double v = start + (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) * k;
    if (centre && std::abs (v) < (mx - mn) * 0.012) v = 0;
    put (v);
}
void Knob::mouseUp (const juce::MouseEvent&)
{
    if (! held) return;
    held = false;
    if (moved && end) end();
    repaint();
}
void Knob::mouseDoubleClick (const juce::MouseEvent&)
{
    if (! active) return;
    if (begin) begin();
    value = mn - 1;
    put (df);
    if (end) end();
}
void Knob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (! active || std::abs (w.deltaY) < 1e-4f) return;
    const auto t = juce::Time::getMillisecondCounter();
    if (t - lastWheel > 700 && begin) begin();
    lastWheel = t;
    put (value + (w.isReversed ? -1 : 1) * w.deltaY * (mx - mn) * (e.mods.isShiftDown() ? 0.03 : 0.15));
    if (end) end();
}

//==============================================================================
NoteView::NoteView (TopNoteEditorProcessor& p, Art& a) : proc (p), art (a)
{
    setWantsKeyboardFocus (true);
    setOpaque (true);
}

void NoteView::stale (bool g)
{
    dirtyGround = dirtyGround || g;
    dirtyNotes = true;
    repaint();
    if (g && onView) onView();
}
float NoteView::xOf (double s) const { return (float) keyW + (float) ((s / proc.getRate() - viewStart) * pxPerSec); }
double NoteView::sampleOf (float x) const { return ((x - (float) keyW) / pxPerSec + viewStart) * proc.getRate(); }
float NoteView::yOf (float m) const { return (float) rulerH + (top - m) * lane; }
float NoteView::midiOf (float y) const { return top - (y - (float) rulerH) / lane; }
double NoteView::totalSeconds() const
{
    double e = proc.sourceLength();
    for (const auto& q : proc.shown()) e = juce::jmax (e, q.t1);
    return juce::jmax (1.0, e / proc.getRate());
}
void NoteView::setViewStart (double s)
{
    const double v = lim (s, 0.0, juce::jmax (0.0, totalSeconds() - visibleSeconds() * 0.6));
    if (std::abs (v - viewStart) < 1e-9) return;
    viewStart = v;
    stale (true);
}
void NoteView::toggleNames()
{
    proc.solfege = ! proc.solfege;
    stale (true);
    if (onSelection) onSelection();
}

juce::String NoteView::nameOf (float midi, bool cents) const
{
    static const char* en[12]{ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* es[12]{ "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
    const int n = juce::roundToInt (midi), k = ((n % 12) + 12) % 12;
    auto s = juce::String (proc.solfege ? es[k] : en[k]) + juce::String (n / 12 - 1);
    const int c = juce::roundToInt ((midi - (float) n) * 100);
    if (cents && c != 0) s << "  " << signedText (c, 0, "");
    return s;
}

void NoteView::fitAll()
{
    if (! proc.hasSource() || getWidth() <= keyW) return;
    pxPerSec = lim ((float) ((getWidth() - keyW - 24) / totalSeconds()), 4.0f, 2000.0f);
    viewStart = 0;
    std::vector<float> v;
    for (const auto& q : proc.shown())
        if (q.pitched) v.push_back (q.target());
    const float H = (float) (getHeight() - rulerH);
    if (v.empty())
    {
        lane = 26;
        top = 72;
    }
    else
    {
        std::sort (v.begin(), v.end());
        const float lo = v[v.size() / 50], hi = v[v.size() - 1 - v.size() / 50];
        lane = lim (H / (hi - lo + 5.0f), 17.0f, 40.0f);
        top = (hi + lo) * 0.5f + H / lane * 0.5f;
    }
    stale (true);
}
void NoteView::fitStart()
{
    fitAll();
    const double vis = 11.0;
    if (totalSeconds() > vis * 1.4)
    {
        pxPerSec = (float) ((getWidth() - keyW) / vis);
        double s = 1e9;
        for (const auto& q : proc.shown())
            if (q.pitched)
            {
                s = q.t0 / proc.getRate();
                break;
            }
        viewStart = s < 1e8 ? juce::jmax (0.0, s - 0.6) : 0.0;
    }
    stale (true);
}
void NoteView::zoom (float f, float x)
{
    const double at = viewStart + (x - keyW) / pxPerSec;
    pxPerSec = lim (pxPerSec * f, 4.0f, 2000.0f);
    viewStart = lim (at - (x - keyW) / pxPerSec, 0.0, juce::jmax (0.0, totalSeconds() - visibleSeconds() * 0.6));
    stale (true);
}

// deshacer puede dejar menos notas que las que estaban seleccionadas
void NoteView::validate()
{
    const int n = (int) proc.notes().size();
    const auto k = sel.size();
    for (auto it = sel.begin(); it != sel.end();)
        if (*it >= n)
            it = sel.erase (it);
        else
            ++it;
    if (hover >= n) hover = -1;
    if (hoverJoint >= n) hoverJoint = -1;
    if (k != sel.size() && onSelection) onSelection();
}
void NoteView::selectAll()
{
    sel.clear();
    for (int i = 0; i < (int) proc.notes().size(); ++i) sel.insert (i);
    stale();
    if (onSelection) onSelection();
}
void NoteView::clearSelection()
{
    if (sel.empty()) return;
    sel.clear();
    stale();
    if (onSelection) onSelection();
}
void NoteView::choose (int i, bool add)
{
    if (add)
    {
        if (sel.count (i))
            sel.erase (i);
        else
            sel.insert (i);
    }
    else if (! sel.count (i))
        sel = { i };
    stale();
    if (onSelection) onSelection();
}

// el tono que de verdad va a sonar, cuadro a cuadro, y el volumen suavizado que da el ancho de las plumas
void NoteView::curves()
{
    const auto c = proc.getCurve();
    const auto& v = proc.shown();
    if (c == nullptr)
    {
        pitch.clear();
        loud.clear();
        loudOf = nullptr;
        return;
    }
    if (loudOf != c)
    {
        loudOf = c;
        const int n = c->frames();
        loud.assign ((size_t) n, 0.0f);
        for (int i = 0; i < n; ++i)
        {
            float s = 0, w = 0;
            for (int k = -4; k <= 4; ++k)
                if (i + k >= 0 && i + k < n)
                {
                    const float u = 5.0f - (float) std::abs (k);
                    s += u * c->db[(size_t) (i + k)];
                    w += u;
                }
            loud[(size_t) i] = std::pow (lim ((s / w - c->top + 40) / 38, 0.0f, 1.0f), 1.35f);
        }
        pitchVersion = -1;
    }
    if (pitchVersion == proc.modelVersion.load() && pitch.size() == v.size()) return;
    pitchVersion = proc.modelVersion.load();
    pitch.assign (v.size(), {});
    for (size_t i = 0; i < v.size();)
    {
        size_t j = i;
        if (! v[i].pitched)
        {
            ++i;
            continue;
        }
        while (j + 1 < v.size() && ned::linked (v[j], v[j + 1])) ++j;
        const auto p = ned::pathOf (*c, &v[i], (int) (j - i + 1));
        for (size_t k = i; k <= j; ++k)
        {
            auto& o = pitch[k];
            o.resize ((size_t) v[k].len());
            for (int f = v[k].f0; f <= v[k].f1; ++f) o[(size_t) (f - v[k].f0)] = c->midi[(size_t) f] + p.move[(size_t) (f - p.a)];
        }
        i = j + 1;
    }
}

float NoteView::widthOf (const ned::Note& q) const { return lane * lim (1.0f + (q.gainDb) / 26.0f, 0.30f, 1.5f); }

void NoteView::ground (float sc)
{
    const int W = juce::jmax (1, juce::roundToInt ((float) getWidth() * sc)), H = juce::jmax (1, juce::roundToInt ((float) getHeight() * sc));
    backScale = sc;
    if (fitted.isNull() || fitted.getWidth() != W || fitted.getHeight() != H)
    {
        fitted = soft (W, H, false);
        juce::Graphics g (fitted);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (art.jungle, 0, 0, W, H, 0, 0, art.jungle.getWidth(), juce::jmin (art.jungle.getHeight(), art.jungle.getWidth() * H / W));
        g.setColour (col::deep.withAlpha (0.20f));
        g.fillAll();
        back = soft (W, H, false);
        full = soft (W, H, false);
    }
    {
        const juce::Image::BitmapData a (fitted, juce::Image::BitmapData::readOnly);
        juce::Image::BitmapData b (back, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < H; ++y) std::memcpy (b.getLinePointer (y), a.getLinePointer (y), (size_t) W * 4);
    }
    juce::Graphics g (back);
    g.addTransform (juce::AffineTransform::scale (sc));
    const float w = (float) getWidth(), h = (float) getHeight();
    const int scale = (int) proc.apvts.getRawParameterValue ("scale")->load(), key = (int) proc.apvts.getRawParameterValue ("key")->load();
    const auto& mask = TopNoteEditorProcessor::scaleMask (scale);
    auto black = [] (int m)
    {
        const int k = ((m % 12) + 12) % 12;
        return k == 1 || k == 3 || k == 6 || k == 8 || k == 10;
    };
    const int lo = (int) std::floor (midiOf (h)) - 1, hi = (int) std::ceil (top) + 1;
    for (int m = lo; m <= hi; ++m)
    {
        const float y0 = yOf ((float) m + 0.5f), y1 = yOf ((float) m - 0.5f);
        const int deg = ((m - key) % 12 + 12) % 12;
        const bool in = scale == 0 ? ! black (m) : mask[(size_t) deg] != 0;
        g.setColour (in ? col::deep.withAlpha (0.10f) : col::deep.withAlpha (scale == 0 ? 0.36f : 0.58f));
        g.fillRect (juce::Rectangle<float> (keyW, y0, w - keyW, y1 - y0));
        g.setColour (col::ink.withAlpha (scale != 0 && deg == 0 ? 0.0f : 0.045f));
        g.fillRect (juce::Rectangle<float> (keyW, y1 - 0.5f, w - keyW, 1));
        if (scale != 0 && deg == 0)
        {
            g.setColour (col::gold.withAlpha (0.10f));
            g.fillRect (juce::Rectangle<float> (keyW, y0, w - keyW, y1 - y0));
        }
    }
    // compases y rejilla al tempo de la cancion
    const double rate = proc.getRate(), beat = rate * 60.0 / juce::jmax (20.0, proc.bpm.load()), org = proc.getOrigin();
    const int sig = juce::jmax (1, proc.sigNum.load());
    const float bpx = (float) (beat / rate * pxPerSec);
    const double a = org + sampleOf (keyW), b = org + sampleOf (w);
    if (const double st = grids[juce::jlimit (0, 6, proc.gridIndex)].beats; st > 0 && bpx * (float) st > 9)
    {
        g.setColour (col::ink.withAlpha (0.045f));
        for (juce::int64 k = (juce::int64) std::floor (a / beat / st); k <= (juce::int64) std::ceil (b / beat / st); ++k)
            g.fillRect (juce::Rectangle<float> (xOf ((double) k * st * beat - org), rulerH, 1, h - rulerH));
    }
    g.setColour (col::deep.withAlpha (0.82f));
    g.fillRect (juce::Rectangle<float> (0, 0, w, rulerH));
    int every = 1;
    while (bpx * (float) (every * sig) < 46) every *= 2;
    g.setFont (art.strong (12.5f));
    for (juce::int64 k = (juce::int64) std::floor (a / beat); k <= (juce::int64) std::ceil (b / beat); ++k)
    {
        const float x = xOf ((double) k * beat - org);
        if (x < keyW - 1) continue;
        const bool bar = k % sig == 0;
        const auto n = k / sig;
        if (bar ? n % every != 0 : (every > 1 || bpx < 14)) continue;
        g.setColour (col::ink.withAlpha (bar ? 0.13f : 0.055f));
        g.fillRect (juce::Rectangle<float> (x, rulerH, 1, h - rulerH));
        g.setColour (bar ? col::gold : col::sage.withAlpha (0.6f));
        g.fillRect (juce::Rectangle<float> (x, bar ? 7.0f : rulerH - 7.0f, 1.2f, bar ? rulerH - 7.0f : 7.0f));
        if (bar)
        {
            g.setColour (col::ink);
            g.drawText (juce::String (n + 1), juce::Rectangle<float> (x + 5, 3, 60, rulerH - 6), juce::Justification::centredLeft, false);
        }
    }
    // teclado de nacar y ebano
    g.saveState();
    g.reduceClipRegion (0, rulerH, keyW, (int) h - rulerH);
    const float kw = keyW - 4.0f;
    g.setColour (col::ebony);
    g.fillRect (0, rulerH, keyW, (int) h);
    g.setFont (art.strong (juce::jmin (12.5f, lane * 0.52f)));
    for (int m = lo; m <= hi; ++m)
        if (! black (m))
        {
            const float up = black (m + 1) ? 0.98f : 0.5f, dn = black (m - 1) ? 0.98f : 0.5f, y0 = yOf ((float) m + up) + 0.7f,
                        y1 = yOf ((float) m - dn) - 0.7f;
            juce::Path p;
            p.addRoundedRectangle (0, y0, kw, y1 - y0, 4, 4, false, true, false, true);
            g.saveState();
            g.reduceClipRegion (p);
            g.setOpacity (1);
            const int oy = ((m * 97) % 500 + 500) % 500;
            g.drawImage (art.pearl, juce::Rectangle<float> (0, y0, kw, y1 - y0), juce::RectanglePlacement::fillDestination);
            juce::ignoreUnused (oy);
            g.setGradientFill (
                juce::ColourGradient (juce::Colours::white.withAlpha (0.25f), 0, 0, juce::Colour (0xff4b4334).withAlpha (0.38f), kw, 0, false));
            g.fillRect (juce::Rectangle<float> (0, y0, kw, y1 - y0));
            g.restoreState();
        }
    for (int m = lo; m <= hi; ++m)
        if (black (m))
        {
            const float y0 = yOf ((float) m + 0.5f) + 0.5f, y1 = yOf ((float) m - 0.5f) - 0.5f;
            const auto r = juce::Rectangle<float> (0, y0, kw * 0.60f, y1 - y0);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff26332f), 0, y0, juce::Colour (0xff080d0b), 0, y1, false));
            g.fillRoundedRectangle (r, 3);
            g.setColour (juce::Colours::white.withAlpha (0.10f));
            g.fillRect (r.reduced (2, 1).withHeight (1));
        }
    for (int m = lo; m <= hi; ++m)
    {
        const int deg = ((m - key) % 12 + 12) % 12;
        const bool in = scale != 0 && mask[(size_t) deg] != 0, root = scale != 0 && deg == 0;
        const float yc = yOf ((float) m);
        if (in)
        {
            g.setColour (root ? col::gold : col::larimar.darker (0.25f));
            const float s = juce::jmin (3.4f, lane * 0.16f);
            g.fillEllipse (kw - 9 - s, yc - s, 2 * s, 2 * s);
        }
        if (((m % 12) + 12) % 12 == 0 || lane >= 17)
        {
            const bool bk = black (m);
            g.setColour (bk ? col::sage.withAlpha (0.75f) : juce::Colour (0xff22302b));
            g.drawText (nameOf ((float) m, false), juce::Rectangle<float> (5, yc - 9, kw, 18), juce::Justification::centredLeft, false);
        }
    }
    g.restoreState();
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRect (juce::Rectangle<float> (kw, rulerH, 1.5f, h));
    dirtyGround = false;
}

void NoteView::feathers (float sc, int xa, int xb)
{
    const auto c = proc.getCurve();
    if (c == nullptr) return;
    const auto& v = proc.shown();
    juce::Image::BitmapData bits (full, juce::Image::BitmapData::readWrite);
    feather::Surface s{ bits.data, full.getWidth(), full.getHeight(), bits.lineStride };
    const int H = c->hop, k0 = juce::roundToInt ((float) keyW * sc), y0 = juce::roundToInt ((float) rulerH * sc);
    xa = juce::jmax (xa, k0);
    feather::Surface under = s;
    under.px += (size_t) y0 * (size_t) s.stride;
    under.h -= y0; // las plumas no pisan la regla ni el teclado
    feather::Shape f;
    f.px = sc;
    f.shaft = false;
    for (int turn = 0; turn < 2; ++turn)
        for (size_t i = 0; i < v.size(); ++i)
        {
            const auto& q = v[i];
            const bool chosen = sel.count ((int) i) > 0;
            if (chosen != (turn == 1)) continue;
            const double con = (q.f0 - q.fc) * (double) H;
            const float X0 = xOf (q.t0 - con) * sc, X1 = xOf (q.t0) * sc, X2 = xOf (q.t1) * sc;
            if (X2 < (float) xa - 40 || X0 > (float) xb + 40) continue;
            f.loose = ! q.pitched;
            f.quill = X0;
            f.start = f.loose ? X0 : X1;
            f.end = juce::jmax (X2, X1 + 2 * sc);
            f.seed = (uint32_t) (q.f0 * 7 + 3);
            f.selected = chosen;
            f.hot = (int) i == hover && ! chosen;
            f.mute = q.mute;
            f.off = f.loose ? 0 : lim ((proc.offPitch (q.target()) - 0.04f) / 0.42f, 0.0f, 1.0f);
            f.col = (int) std::floor (X0) - 2;
            const int n = juce::jmax (3, (int) std::ceil (f.end) - f.col + 3);
            if (n > 60000) continue;
            f.y.resize ((size_t) n);
            f.w.resize ((size_t) n);
            const float wide = juce::jmin (widthOf (q) * sc, 5.0f * sc + 0.62f * juce::jmax (0.0f, X2 - (f.loose ? X0 : X1))), cen = q.target();
            const double span = juce::jmax (1.0, q.t1 - q.t0);
            const int L = q.len(), F = (int) loud.size();
            for (int z = 0; z < n; ++z)
            {
                const double t = sampleOf (((float) (f.col + z)) / sc);
                const double fr = t < q.t0 ? q.f0 - (q.t0 - t) / H : q.f0 + (t - q.t0) / span * L;
                const int fi = lim ((int) fr, 0, F - 1), k = lim ((int) fr - q.f0, 0, L - 1);
                float y = cen;
                if (q.pitched && q.slow != nullptr && k < (int) q.slow->size())
                    y += lim (((*q.slow)[(size_t) k] - q.center) * q.drift, -0.30f, 0.30f);
                f.y[(size_t) z] = (yOf (y) - (float) rulerH) * sc + (float) (juce::roundToInt ((float) rulerH * sc) - y0);
                f.w[(size_t) z] =
                    wide * (0.10f + 0.70f * loud[(size_t) fi]) * (t < q.t0 && ! f.loose ? 0.72f * lim (1 + q.airDb / 24, 0.15f, 1.4f) : 1.0f);
            }
            feather::draw (under, f, xa, xb);
        }
}

void NoteView::lines (juce::Graphics& g, float xa, float xb)
{
    const auto& v = proc.shown();
    const float near = lim ((pxPerSec - 16.0f) / 42.0f, 0.0f, 1.0f);
    if (pitch.size() != v.size() || near <= 0) return;
    g.saveState();
    g.reduceClipRegion (juce::Rectangle<int> ((int) xa, rulerH, (int) (xb - xa) + 1, getHeight() - rulerH).withLeft (juce::jmax (keyW, (int) xa)));
    juce::Path cur;
    bool pen = false;
    auto flush = [&] (bool strong, bool mute)
    {
        if (cur.isEmpty()) return;
        if (! mute)
        {
            g.setColour (juce::Colours::black.withAlpha (0.38f * near));
            g.strokePath (cur, juce::PathStrokeType (2.9f, juce::PathStrokeType::curved), juce::AffineTransform::translation (0, 0.8f));
        }
        g.setColour ((strong ? juce::Colour (0xffffe3a0) : juce::Colour (0xfffff8ea)).withAlpha ((mute ? 0.35f : 0.96f) * near));
        g.strokePath (cur, juce::PathStrokeType (strong ? 2.0f : 1.45f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        cur.clear();
        pen = false;
    };
    for (size_t i = 0; i < v.size(); ++i)
    {
        const auto& q = v[i];
        const auto& p = pitch[i];
        if (p.empty()) continue;
        const float x0 = xOf (q.t0), x1 = xOf (q.t1);
        if (x1 < xa - 30 || x0 > xb + 30) { continue; }
        const bool strong = sel.count ((int) i) > 0;
        const int L = (int) p.size();
        const float per = (x1 - x0) / (float) L;
        const int st = juce::jmax (1, (int) (0.9f / juce::jmax (0.001f, per)));
        const bool after = i > 0 && ned::linked (v[i - 1], q), next = i + 1 < v.size() && ned::linked (q, v[i + 1]);
        // en las orillas de la frase, donde la voz ya casi no suena, el tono medido no dice nada: no se dibuja
        auto empty = [&] (int k)
        {
            const float l = loud[(size_t) juce::jlimit (0, (int) loud.size() - 1, q.f0 + k)];
            return l < 0.06f || (l < 0.40f && std::abs (p[(size_t) k] - q.target()) > 3.0f);
        };
        int first = 0, last = L - 1;
        if (! after)
            while (first < last && empty (first)) ++first;
        if (! next)
            while (last > first && empty (last)) --last;
        if (std::abs (q.shift) > 0.4f && x1 - x0 > 8)
        {
            // donde se canto
            const float d[]{ 3, 3 };
            g.setColour (col::ink.withAlpha (0.42f * near));
            g.drawDashedLine ({ x0, yOf (q.center), x1, yOf (q.center) }, d, 2, 1.0f);
        }
        for (int k = first; k <= last; k += st)
        {
            const float x = x0 + ((float) k + 0.5f) * per, y = yOf (p[(size_t) k]);
            if (! pen)
            {
                cur.startNewSubPath (x, y);
                pen = true;
            }
            else
                cur.lineTo (x, y);
        }
        const bool on = i + 1 < v.size() && ned::linked (q, v[i + 1]) && std::abs (v[i + 1].t0 - q.t1) < 2 &&
                        (sel.count ((int) i + 1) > 0) == strong && v[i + 1].mute == q.mute;
        if (! on)
        {
            if (i + 1 < v.size() && ned::linked (q, v[i + 1]) && std::abs (v[i + 1].t0 - q.t1) < 2 && ! pitch[i + 1].empty())
                cur.lineTo (xOf (v[i + 1].t0), yOf (pitch[i + 1][0]));
            flush (strong, q.mute);
        }
    }
    flush (false, false);
    g.restoreState();
}

void NoteView::paint (juce::Graphics& g)
{
    if (getWidth() <= keyW || getHeight() <= rulerH) return;
    const float sc = lim (g.getInternalContext().getPhysicalPixelScaleFactor(), 0.5f, 3.0f);
    if (std::abs (sc - backScale) > 0.001f || back.isNull() || back.getWidth() != juce::roundToInt ((float) getWidth() * sc) ||
        back.getHeight() != juce::roundToInt ((float) getHeight() * sc))
        dirtyGround = true;
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    const bool work = dirtyGround || dirtyNotes;
    if (dirtyGround)
    {
        ground (sc);
        dirtyNotes = true;
    }
    if (dirtyNotes)
    {
        dirtyNotes = false;
        {
            const juce::Image::BitmapData a (back, juce::Image::BitmapData::readOnly);
            juce::Image::BitmapData b (full, juce::Image::BitmapData::writeOnly);
            for (int y = 0; y < a.height; ++y) std::memcpy (b.getLinePointer (y), a.getLinePointer (y), (size_t) a.width * 4);
        }
        if (proc.hasSource())
        {
            curves();
            feathers (sc, 0, full.getWidth());
            juce::Graphics q (full);
            q.addTransform (juce::AffineTransform::scale (sc));
            lines (q, 0, (float) getWidth());
        }
        ready = juce::NativeImageType().convert (full);
    }
    if (work)
    {
        lastPaintMs = juce::Time::getMillisecondCounterHiRes() - t0;
        ++paints;
    }
    g.setOpacity (1.0f);
    g.drawImage (ready, getLocalBounds().toFloat());
    overlay (g);
}

void NoteView::overlay (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight();
    const auto& v = proc.shown();
    g.saveState();
    g.reduceClipRegion (keyW, 0, (int) w - keyW, (int) h);
    // repetir y cursor
    const double lf = proc.loopFrom.load(), lt = proc.loopTo.load();
    if (lt > lf && lf >= 0)
    {
        const float a = xOf (lf), b = xOf (lt);
        g.setColour (col::larimar.withAlpha (0.07f));
        g.fillRect (juce::Rectangle<float> (a, rulerH, b - a, h));
        g.setColour (col::larimar);
        g.fillRoundedRectangle (a, rulerH - 6, b - a, 5, 2.5f);
    }
    if (proc.hasSource())
    {
        const float x = xOf (cursor);
        juce::Path p;
        p.addTriangle (x - 6, rulerH - 11, x + 6, rulerH - 11, x, rulerH - 1);
        g.setColour (col::rose);
        g.fillPath (p);
        if (! proc.previewing.load() && ! proc.hostPlaying.load())
        {
            g.setColour (col::rose.withAlpha (0.45f));
            g.fillRect (juce::Rectangle<float> (x - 0.5f, rulerH, 1, h));
        }
    }
    const double pp = proc.playPos.load();
    if (pp >= 0 && (proc.previewing.load() || proc.hostPlaying.load() || proc.isTransferring()))
    {
        const float x = xOf (pp);
        g.setColour (col::rose.withAlpha (0.20f));
        g.fillRect (juce::Rectangle<float> (x - 3, rulerH, 6, h));
        g.setColour (col::rose);
        g.fillRect (juce::Rectangle<float> (x - 0.8f, 0, 1.6f, h));
    }
    if (drag == Band && ! band.isEmpty())
    {
        g.setColour (col::ink.withAlpha (0.08f));
        g.fillRect (band);
        g.setColour (col::ink.withAlpha (0.55f));
        g.drawRect (band, 1);
    }
    // cortar y unir
    if (tool == Separate && drag == None && mouse.x >= 0)
    {
        if (hoverJoint >= 0 && hoverJoint + 1 < (int) v.size())
        {
            const float x = xOf (v[(size_t) hoverJoint].t1),
                        y = 0.5f * (yOf (v[(size_t) hoverJoint].target()) + yOf (v[(size_t) hoverJoint + 1].target()));
            g.setColour (col::deep.withAlpha (0.85f));
            g.fillEllipse (x - 14, y - 14, 28, 28);
            art.icon (g, IcLink, { x - 9, y - 9, 18, 18 }, col::gold);
        }
        else if (hover >= 0 && hover < (int) v.size() && v[(size_t) hover].pitched)
        {
            const auto& q = v[(size_t) hover];
            const float y = yOf (q.target()), r = lane * 1.1f;
            g.setColour (col::ink);
            const float d[]{ 4, 3 };
            g.drawDashedLine ({ mouse.x, y - r, mouse.x, y + r }, d, 2, 1.5f);
        }
    }
    // etiqueta de la nota
    const int i = drag != None && drag != Band && drag != Ruler && drag != Pan ? primary : hover;
    if (i >= 0 && i < (int) v.size())
    {
        const auto& q = v[(size_t) i];
        juce::String s;
        const int cents = juce::roundToInt ((q.target() - std::round (q.target())) * 100);
        if (! q.pitched)
            s = "Soplo";
        else
            s = nameOf (q.target(), false) + (proc.offPitch (q.target()) > 0.5f ? juce::String ("  fuera de la escala")
                                              : cents != 0                      ? "  " + signedText (cents, 0, " cents")
                                                                                : U ("  en su sitio"));
        switch (tool)
        {
            case Modulation: s = "Vibrato " + pct (q.mod); break;
            case Drift: s = "Deriva " + pct (q.drift); break;
            case Glide: s = "Paso " + pct (q.glide); break;
            case Formant: s = "Timbre " + signedText (q.formant, 1, ""); break;
            case Amplitude: s = q.mute ? "En silencio" : "Volumen " + signedText (q.gainDb, 1, " dB"); break;
            case Air: s = "Eses " + signedText (q.airDb, 1, " dB"); break;
            case Main:
            case Separate:
            case NumTools: break;
        }
        if (drag == Move && axis == 2) s = signedText ((q.t0 - baseShown[(size_t) i].t0) / proc.getRate() * 1000, 0, " ms");
        if (drag == EdgeL || drag == EdgeR) s = juce::String ((q.t1 - q.t0) / proc.getRate(), 2) + " s";
        g.setFont (art.strong (13.5f));
        const float tw = widthOfText (g.getCurrentFont(), s) + 20;
        float x = lim ((xOf (q.t0) + xOf (q.t1)) * 0.5f - tw * 0.5f, (float) keyW + 4, juce::jmax ((float) keyW + 4, w - tw - 4)),
              y = yOf (q.target()) - lane * 0.95f - 26;
        if (y < rulerH + 4) y = yOf (q.target()) + lane * 0.95f + 4;
        const juce::Rectangle<float> r (x, y, tw, 23);
        g.setColour (col::deep.withAlpha (0.90f));
        g.fillRoundedRectangle (r, 11.5f);
        g.setColour (col::gold.withAlpha (0.55f));
        g.drawRoundedRectangle (r, 11.5f, 1);
        g.setColour (col::ink);
        g.drawText (s, r, juce::Justification::centred, false);
    }
    g.restoreState();
    if (toast.isNotEmpty() && juce::Time::getMillisecondCounter() < toastUntil)
    {
        g.setFont (art.text (14.0f));
        const float tw = juce::jmin (w - keyW - 40, widthOfText (g.getCurrentFont(), toast) + 40);
        const juce::Rectangle<float> r ((w + keyW - tw) * 0.5f, rulerH + 12, tw, 32);
        g.setColour (col::ink);
        g.fillRoundedRectangle (r, 16);
        g.setColour (col::deep);
        g.drawFittedText (toast, r.reduced (14, 0).toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }
    card (g);
}

void NoteView::card (juce::Graphics& g)
{
    const int st = proc.status.load();
    const float cx = (float) (getWidth() + keyW) * 0.5f, cy = (float) (getHeight() + rulerH) * 0.5f;
    auto text = [&] (const juce::String& s, const juce::Font& f, juce::Colour c, float y, float h, float width)
    {
        g.setFont (f);
        g.setColour (c);
        g.drawFittedText (s, juce::Rectangle<float> (cx - width / 2, y, width, h).toNearestInt(), juce::Justification::centred, 3, 0.9f);
    };
    if (dropping)
    {
        g.setColour (col::deep.withAlpha (0.72f));
        g.fillRect (getLocalBounds());
        text (U ("Suéltala aquí"), art.title (40), col::ink, cy - 40, 60, 600);
        return;
    }
    if (st == TopNoteEditorProcessor::Empty)
    {
        g.setColour (col::deep.withAlpha (0.45f));
        g.fillRect (getLocalBounds().withTrimmedLeft (keyW).withTrimmedTop (rulerH));
        const float s = juce::jmin (1.0f, (float) getWidth() / 1150.0f);
        g.saveState();
        g.addTransform (juce::AffineTransform::rotation (-0.16f).scaled (s * 1.15f).translated (cx, cy - 92));
        g.setOpacity (1);
        g.drawImageAt (art.crest, -art.crest.getWidth() / 2, -art.crest.getHeight() / 2);
        g.restoreState();
        text ("Trae una voz", art.title (38 * s + 2), col::ink, cy + 6, 54, 700);
        text (U ("Pulsa Transferir y dale play a la pista en tu programa. Se detiene sola cuando pares la canción.\nTambién puedes soltar aquí un "
                 "archivo de audio."),
              art.text (16), col::sage, cy + 64, 58, juce::jmin (700.0f, (float) getWidth() - 120));
        return;
    }
    if (st == TopNoteEditorProcessor::Recording || st == TopNoteEditorProcessor::Analysing)
    {
        const bool rec = st == TopNoteEditorProcessor::Recording;
        const juce::Rectangle<float> r (cx - 250, cy - 66, 500, 132);
        g.setColour (col::deep.withAlpha (0.92f));
        g.fillRoundedRectangle (r, 20);
        g.setColour ((rec ? col::rose : col::gold).withAlpha (0.8f));
        g.drawRoundedRectangle (r, 20, 1.6f);
        if (rec)
        {
            const double s = proc.recordedSeconds();
            text (s > 0 ? U ("Transfiriendo  ") + juce::String (s, 1) + " s" : juce::String (U ("Listo para transferir")), art.title (28), col::ink,
                  r.getY() + 16, 46, 460);
            text (s > 0 ? U ("Se detiene sola cuando pares la canción.") : U ("Dale play a la pista de voz en tu programa."), art.text (15.5f),
                  col::sage, r.getY() + 70, 40, 460);
        }
        else
        {
            text ("Escuchando la voz", art.title (28), col::ink, r.getY() + 14, 46, 460);
            const auto b = juce::Rectangle<float> (cx - 170, r.getY() + 82, 340, 8);
            g.setColour (col::ink.withAlpha (0.14f));
            g.fillRoundedRectangle (b, 4);
            g.setColour (col::gold);
            g.fillRoundedRectangle (b.withWidth (juce::jmax (8.0f, 340 * lim (proc.progress.load(), 0.0f, 1.0f))), 4);
        }
    }
}

void NoteView::tick()
{
    const int v = proc.modelVersion.load(),
              sk = (int) proc.apvts.getRawParameterValue ("key")->load() * 100 + (int) proc.apvts.getRawParameterValue ("scale")->load(),
              st = proc.status.load(), beat = juce::roundToInt (proc.bpm.load() * 100) * 32 + proc.sigNum.load();
    if (beat != drawnBeat)
    {
        drawnBeat = beat;
        stale (true);
    }
    if (sk != drawnScale)
    {
        if (drawnScale >= 0) proc.refreshScale();
        drawnScale = sk;
        stale (true);
    }
    if (v != drawnVersion)
    {
        drawnVersion = v;
        validate();
        stale();
        if (onView) onView();
    }
    if (st != seenStatus)
    {
        const bool born = st == TopNoteEditorProcessor::Ready && seenStatus != TopNoteEditorProcessor::Recording;
        seenStatus = st;
        if (born) fitStart();
        stale (true);
    }
    else if (st == TopNoteEditorProcessor::Recording || st == TopNoteEditorProcessor::Analysing)
        repaint();
    if (toast.isNotEmpty() && juce::Time::getMillisecondCounter() >= toastUntil)
    {
        toast.clear();
        repaint (0, rulerH, getWidth(), 60);
    }
    const bool run = proc.previewing.load() || proc.hostPlaying.load();
    const float x = run ? xOf (proc.playPos.load()) : -1.0f;
    if (std::abs (x - lastHead) > 0.4f)
    {
        for (float q : { x, lastHead })
            if (q > (float) keyW - 8 && q < (float) getWidth() + 8) repaint ((int) q - 5, 0, 11, getHeight());
        if ((x < 0) != (lastHead < 0)) repaint();
        lastHead = x;
    }
    if (run && drag == None)
    {
        const double t = proc.playPos.load() / proc.getRate(), vis = visibleSeconds();
        if (t >= 0 && t < totalSeconds() && (t > viewStart + vis * 0.94 || t < viewStart)) setViewStart (t - vis * 0.06);
    }
}

//==============================================================================
int NoteView::hit (juce::Point<float> p, int& edge) const
{
    edge = 0;
    if (p.x < keyW || p.y < rulerH) return -1;
    const auto& v = proc.shown();
    const int H = proc.getCurve() != nullptr ? proc.getCurve()->hop : 220;
    int best = -1;
    float bd = 1e9f;
    for (int i = 0; i < (int) v.size(); ++i)
    {
        const auto& q = v[(size_t) i];
        const float x0 = xOf (q.t0 - (q.f0 - q.fc) * (double) H), x1 = xOf (q.t1);
        if (p.x < x0 - 2 || p.x > juce::jmax (x1, x0 + 6) + 2) continue;
        const float d = std::abs (p.y - yOf (q.target()));
        if (d > juce::jmax (9.0f, lane * 0.62f)) continue;
        const float sc = d + (p.x < x0 || p.x > x1 ? 6.0f : 0.0f);
        if (sc < bd)
        {
            bd = sc;
            best = i;
        }
    }
    if (best >= 0)
    {
        const auto& q = v[(size_t) best];
        const float x0 = xOf (q.t0), x1 = xOf (q.t1), e = juce::jmin (7.0f, (x1 - x0) * 0.22f);
        if (std::abs (p.x - x1) < e)
            edge = 1;
        else if (std::abs (p.x - x0) < e)
            edge = -1;
    }
    return best;
}
int NoteView::joint (juce::Point<float> p) const
{
    const auto& v = proc.shown();
    for (int i = 0; i + 1 < (int) v.size(); ++i)
    {
        const auto& a = v[(size_t) i];
        const auto& b = v[(size_t) i + 1];
        if (! ned::linked (a, b) || std::abs (xOf (a.t1) - p.x) > 6 || std::abs (b.t0 - a.t1) > 2) continue;
        const float y0 = yOf (a.target()), y1 = yOf (b.target());
        if (p.y > juce::jmin (y0, y1) - lane && p.y < juce::jmax (y0, y1) + lane) return i;
    }
    return -1;
}

void NoteView::setCursorFor (juce::Point<float> p)
{
    auto c = juce::MouseCursor::NormalCursor;
    int e = 0;
    if (p.x < keyW)
        c = juce::MouseCursor::PointingHandCursor;
    else if (p.y >= rulerH && hit (p, e) >= 0)
        c = tool == Main       ? (e != 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor)
            : tool == Separate ? juce::MouseCursor::IBeamCursor
                               : juce::MouseCursor::UpDownResizeCursor;
    setMouseCursor (c);
}
void NoteView::mouseMove (const juce::MouseEvent& e)
{
    validate();
    mouse = e.position;
    int edge = 0;
    const int h = proc.hasSource() ? hit (e.position, edge) : -1, j = tool == Separate ? joint (e.position) : -1;
    if (h != hover)
    {
        hover = h;
        stale();
    }
    if (tool == Separate || j != hoverJoint)
    {
        hoverJoint = j;
        repaint();
    }
    hoverEdge = edge;
    setCursorFor (e.position);
}
void NoteView::mouseExit (const juce::MouseEvent&)
{
    mouse = { -1, -1 };
    if (hover >= 0)
    {
        hover = -1;
        stale();
    }
    hoverJoint = -1;
    repaint();
}

void NoteView::hear (int i)
{
    if (! proc.hearMoves || i < 0 || i >= (int) proc.shown().size() || proc.getCurve() == nullptr) return;
    const auto& q = proc.shown()[(size_t) i];
    proc.audition (juce::jmax (0.0, q.t0 - (q.f0 - q.fc) * (double) proc.getCurve()->hop), q.t1);
}
void NoteView::changed (bool live)
{
    const auto t = juce::Time::getMillisecondCounter();
    if (live && t - lastSent < 16) return;
    lastSent = t;
    proc.notesChanged();
    drawnVersion = proc.modelVersion.load();
    validate();
    stale();
    if (onSelection) onSelection();
}
double NoteView::magnet (double t) const
{
    const double st = grids[juce::jlimit (0, 6, proc.gridIndex)].beats;
    if (st <= 0) return t;
    const double g = st * proc.getRate() * 60.0 / juce::jmax (20.0, proc.bpm.load()), h = proc.getOrigin() + t, n = std::round (h / g) * g;
    return std::abs (n - h) / proc.getRate() * pxPerSec < 9 ? n - proc.getOrigin() : t;
}

void NoteView::mouseDown (const juce::MouseEvent& e)
{
    validate();
    grabKeyboardFocus();
    if (! proc.hasSource() || proc.status.load() == TopNoteEditorProcessor::Analysing) return;
    const auto p = e.position;
    mouse = p;
    drag = None;
    axis = 0;
    editing = false;
    lastTarget = -1000;
    if (e.mods.isMiddleButtonDown() || (e.mods.isAltDown() && e.mods.isShiftDown()))
    {
        drag = Pan;
        panView = viewStart;
        panTop = top;
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        return;
    }
    if (p.y < rulerH)
    {
        if (p.x >= keyW)
        {
            drag = Ruler;
            cursor = juce::jmax (0.0, sampleOf (p.x));
            if (proc.previewing.load()) proc.startPreview (cursor);
            repaint();
        }
        return;
    }
    if (p.x < keyW)
    {
        drag = Pan;
        panView = viewStart;
        panTop = top;
        return;
    }
    int edge = 0;
    const int h = hit (p, edge);
    if (e.mods.isPopupMenu())
    {
        if (h >= 0)
        {
            if (! sel.count (h))
            {
                sel = { h };
                stale();
                if (onSelection) onSelection();
            }
            menu (h, p);
        }
        return;
    }
    if (tool == Separate)
    {
        const int j = joint (p);
        if (j >= 0)
        {
            merge (j);
            return;
        }
        if (h >= 0)
        {
            split (h, sampleOf (p.x));
            return;
        }
    }
    if (h < 0)
    {
        drag = Band;
        band = { p, p };
        bandBase = e.mods.isShiftDown() || e.mods.isCommandDown() ? sel : std::set<int>();
        if (! bandBase.size())
        {
            cursor = juce::jmax (0.0, sampleOf (p.x));
            clearSelection();
        }
        repaint();
        return;
    }
    if (e.mods.isShiftDown() || e.mods.isCommandDown())
    {
        choose (h, true);
        if (! sel.count (h)) return;
    }
    else
        choose (h, false);
    primary = h;
    base = proc.notes();
    baseShown = proc.shown();
    if (tool == Main)
        drag = edge < 0 ? EdgeL : edge > 0 ? EdgeR : Move;
    else if (tool != Separate)
        drag = Param;
}

void NoteView::mouseDrag (const juce::MouseEvent& e)
{
    const float dx = (float) e.getDistanceFromDragStartX(), dy = (float) e.getDistanceFromDragStartY();
    mouse = e.position;
    const auto c = proc.getCurve();
    if (drag == Pan)
    {
        viewStart = lim (panView - dx / pxPerSec, 0.0, juce::jmax (0.0, totalSeconds() - visibleSeconds() * 0.6));
        top = lim (panTop + dy / lane, 24.0f, 120.0f);
        stale (true);
        return;
    }
    if (drag == Ruler)
    {
        if (std::abs (dx) > 4)
        {
            const double a = juce::jmax (0.0, sampleOf (e.mouseDownPosition.x)), b = juce::jmax (0.0, sampleOf (e.position.x));
            proc.loopFrom.store (juce::jmin (a, b));
            proc.loopTo.store (juce::jmax (a, b));
            repaint();
            if (onSelection) onSelection();
        }
        return;
    }
    if (drag == Band)
    {
        band = juce::Rectangle<float> (e.mouseDownPosition, e.position);
        auto s = bandBase;
        const auto& v = proc.shown();
        for (int i = 0; i < (int) v.size(); ++i)
            if (juce::Rectangle<float> (xOf (v[(size_t) i].t0), yOf (v[(size_t) i].target()) - lane * 0.4f,
                                        juce::jmax (2.0f, xOf (v[(size_t) i].t1) - xOf (v[(size_t) i].t0)), lane * 0.8f)
                    .intersects (band))
                s.insert (i);
        if (s != sel)
        {
            sel = std::move (s);
            stale();
            if (onSelection) onSelection();
        }
        repaint();
        return;
    }
    if (drag == None || c == nullptr || primary < 0 || primary >= (int) base.size() || proc.notes().size() != base.size()) return;
    if (! editing)
    {
        if (std::abs (dx) < 3 && std::abs (dy) < 3) return;
        proc.beginEdit();
        editing = true;
    }
    const bool fine = e.mods.isAltDown();
    const double dS = dx / pxPerSec * proc.getRate();
    auto& N = proc.notes();
    if (drag == Move)
    {
        if (axis == 0) axis = std::abs (dy) >= std::abs (dx) ? 1 : 2;
        const auto P = baseShown[(size_t) primary];
        if (axis == 1)
        {
            const float ds = -dy / lane, one = P.target(), aim = fine ? std::round ((one + ds) * 100) / 100 : proc.snapPitch (one + ds);
            if (! P.pitched) return;
            if (std::abs (aim - lastTarget) < 0.004f) return;
            lastTarget = aim;
            for (int i : sel)
            {
                const auto& b = baseShown[(size_t) i];
                if (! b.pitched) continue;
                const float t = i == primary ? aim : fine ? b.target() + (aim - one) : proc.snapPitch (b.target() + ds);
                N[(size_t) i].shift = lim (t - b.center, -36.0f, 36.0f);
                N[(size_t) i].hand = true;
            }
            changed (false);
            if (! fine) hear (primary);
            return;
        }
        double d = dS;
        if (! fine) d = magnet (P.t0 + dS) - P.t0;
        N = ned::Timeline::move (base, { sel.begin(), sel.end() }, d, *c);
    }
    else if (drag == EdgeL || drag == EdgeR)
    {
        const bool r = drag == EdgeR;
        const double was = r ? base[(size_t) primary].t1 : base[(size_t) primary].t0;
        N = ned::Timeline::edge (base, primary, r, fine ? was + dS : magnet (was + dS), *c);
    }
    else if (drag == Param)
        for (int i : sel)
        {
            auto& q = N[(size_t) i];
            const auto& b = base[(size_t) i];
            auto step = [] (float v, float s) { return std::round (v / s) * s; };
            const float k = fine ? 0.25f : 1.0f;
            if (tool == Modulation)
                q.mod = lim (step (b.mod - dy * k / 110, 0.01f), 0.0f, 2.0f);
            else if (tool == Drift)
                q.drift = lim (step (b.drift - dy * k / 110, 0.01f), 0.0f, 2.0f);
            else if (tool == Glide)
                q.glide = lim (step (b.glide - dy * k / 130, 0.01f), 0.0f, 1.0f);
            else if (tool == Formant)
                q.formant = lim (step (b.formant - dy * k / 26, 0.1f), -8.0f, 8.0f);
            else if (tool == Amplitude)
            {
                q.gainDb = lim (step (b.gainDb - dy * k / 6, 0.1f), -36.0f, 12.0f);
                q.mute = false;
            }
            else if (tool == Air)
                q.airDb = lim (step (b.airDb - dy * k / 6, 0.1f), -24.0f, 9.0f);
        }
    changed (true);
}

void NoteView::mouseUp (const juce::MouseEvent& e)
{
    validate();
    if (drag == Ruler && std::abs (e.getDistanceFromDragStartX()) <= 4)
    {
        proc.loopFrom.store (-1);
        proc.loopTo.store (-1);
        if (onSelection) onSelection();
    }
    const bool was = editing;
    const auto d = drag;
    const int ax = axis;
    editing = false;
    drag = None;
    band = {};
    if (was)
    {
        changed (false);
        if (d != Move || ax == 2) hear (primary);
    }
    else if ((d == Move || d == Param) && ! e.mods.isShiftDown() && ! e.mods.isCommandDown() && sel.size() > 1 && e.getNumberOfClicks() == 1 &&
             ! e.mouseWasDraggedSinceMouseDown())
    {
        sel = { primary };
        stale();
        if (onSelection) onSelection();
    }
    setCursorFor (e.position);
    repaint();
}

void NoteView::mouseDoubleClick (const juce::MouseEvent& e)
{
    validate();
    if (e.position.x < keyW && e.position.y > rulerH)
    {
        toggleNames();
        return;
    }
    if (e.position.y < rulerH)
    {
        if (e.position.x >= keyW)
        {
            cursor = juce::jmax (0.0, sampleOf (e.position.x));
            proc.startPreview (cursor);
        }
        return;
    }
    int edge = 0;
    const int h = hit (e.position, edge);
    if (h < 0 || tool == Separate) return;
    proc.beginEdit();
    auto t = sel;
    t.insert (h);
    const bool on = tool == Main && proc.offPitch (proc.shown()[(size_t) h].target()) > 0.005f;
    for (int i : t)
    {
        auto& q = proc.notes()[(size_t) i];
        switch (tool)
        {
            case Main:
                q.hand = false;
                q.shift = 0;
                q.tune = on ? 1.0f : 0.0f;
                break;
            case Modulation: q.mod = 1; break;
            case Drift: q.drift = 1; break;
            case Glide: q.glide = 0.5f; break;
            case Formant: q.formant = 0; break;
            case Amplitude: q.mute = ! q.mute; break;
            case Air: q.airDb = 0; break;
            case Separate:
            case NumTools: break;
        }
    }
    changed (false);
    hear (h);
}

void NoteView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (e.mods.isCommandDown() && e.mods.isShiftDown())
    {
        const float m = midiOf (e.position.y);
        lane = lim (lane * (1 + w.deltaY * 0.6f), 9.0f, 90.0f);
        top = m + (e.position.y - rulerH) / lane;
        stale (true);
        return;
    }
    if (e.mods.isCommandDown())
    {
        zoom (std::exp (w.deltaY * 0.9f), e.position.x);
        return;
    }
    if (e.mods.isShiftDown() || std::abs (w.deltaX) > std::abs (w.deltaY) || e.position.y < rulerH)
    {
        setViewStart (viewStart - (std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY) * visibleSeconds() * 0.35);
        return;
    }
    top = lim (top + w.deltaY * 7.0f, 24.0f, 120.0f);
    stale (true);
}
void NoteView::mouseMagnify (const juce::MouseEvent& e, float f) { zoom (f, e.position.x); }

void NoteView::split (int i, double ts)
{
    const auto c = proc.getCurve();
    if (c == nullptr) return;
    const auto q = proc.notes()[(size_t) i];
    if (! q.pitched && proc.getAlgorithm() != ned::Percussive) return;
    const int f = q.f0 + (int) std::lround ((ts - q.t0) / juce::jmax (1.0, q.t1 - q.t0) * q.len());
    if (f - q.f0 < 6 || q.f1 + 1 - f < 6)
    {
        toast = U ("Ahí la nota quedaría demasiado corta.");
        toastUntil = juce::Time::getMillisecondCounter() + 3000;
        repaint();
        return;
    }
    proc.beginEdit();
    auto a = q, b = q;
    const double at = q.t0 + (double) (f - q.f0) / q.len() * (q.t1 - q.t0);
    a.f1 = f - 1;
    a.t1 = at;
    a.cut = false;
    b.f0 = b.fc = f;
    b.t0 = at;
    b.airDb = 0;
    ned::measure (a, *c);
    ned::measure (b, *c);
    auto& v = proc.notes();
    v[(size_t) i] = a;
    v.insert (v.begin() + i + 1, b);
    sel = { i, i + 1 };
    hoverJoint = -1;
    changed (false);
}
void NoteView::merge (int i)
{
    const auto c = proc.getCurve();
    auto& v = proc.notes();
    if (c == nullptr || i < 0 || i + 1 >= (int) v.size() || ! ned::linked (v[(size_t) i], v[(size_t) i + 1])) return;
    proc.beginEdit();
    auto m = v[(size_t) i];
    const auto& b = v[(size_t) i + 1];
    m.f1 = b.f1;
    m.t1 = b.t1;
    m.cut = b.cut;
    m.glide = b.glide;
    ned::measure (m, *c);
    if (m.hand) m.shift = proc.shown()[(size_t) i].target() - m.center;
    v[(size_t) i] = m;
    v.erase (v.begin() + i + 1);
    sel = { i };
    hover = hoverJoint = -1;
    changed (false);
}

void NoteView::menu (int i, juce::Point<float> p)
{
    const auto q = proc.notes()[(size_t) i];
    const auto s = proc.shown()[(size_t) i];
    const int n = (int) proc.notes().size();
    juce::PopupMenu m;
    const bool many = sel.size() > 1;
    if (q.pitched) m.addItem (1, many ? U ("Afinar las seleccionadas") : "Afinar a " + nameOf (proc.snapPitch (s.target()), false));
    m.addItem (2, "Dejar como se " + U ("cantó"));
    m.addItem (3, q.mute ? "Quitar el silencio" : "Silenciar");
    m.addSeparator();
    if (q.pitched)
    {
        m.addItem (4, U ("Cortar aquí"));
        m.addItem (5, "Unir con la siguiente", i + 1 < n && ned::linked (q, proc.notes()[(size_t) i + 1]));
        m.addItem (6, q.cut ? U ("Volver a ligar con la siguiente") : U ("Soltar de la siguiente (para separarlas)"),
                   i + 1 < n && ned::linked (q, proc.notes()[(size_t) i + 1]));
        m.addSeparator();
        m.addItem (7, "Seleccionar todas las " + nameOf (s.target(), false));
    }
    m.addItem (8, U ("Escuchar"));
    const double ts = sampleOf (p.x);
    m.setLookAndFeel (&getLookAndFeel());
    juce::Component::SafePointer<NoteView> self (this);
    m.showMenuAsync (juce::PopupMenu::Options()
                         .withParentComponent (getTopLevelComponent())
                         .withTargetScreenArea (localAreaToGlobal (juce::Rectangle<int> ((int) p.x, (int) p.y, 1, 1))),
                     [self, i, ts] (int r)
                     {
                         if (self == nullptr || r == 0 || i >= (int) self->proc.notes().size()) return;
                         auto& v = self->proc.notes();
                         const auto t = self->selection();
                         if (r == 1)
                         {
                             self->proc.tuneNotes (t, 1, -1, -1, -1);
                             self->hear (i);
                         }
                         else if (r == 2)
                             self->proc.restore (t);
                         else if (r == 3)
                         {
                             self->proc.beginEdit();
                             const bool on = ! v[(size_t) i].mute;
                             for (int k : t) v[(size_t) k].mute = on;
                             self->changed (false);
                         }
                         else if (r == 4)
                             self->split (i, ts);
                         else if (r == 5)
                             self->merge (i);
                         else if (r == 6)
                         {
                             self->proc.beginEdit();
                             v[(size_t) i].cut = ! v[(size_t) i].cut;
                             self->proc.replaceNotes (v);
                             self->changed (false);
                         }
                         else if (r == 7)
                         {
                             const int n0 = juce::roundToInt (self->proc.shown()[(size_t) i].target());
                             self->sel.clear();
                             for (int k = 0; k < (int) self->proc.shown().size(); ++k)
                                 if (self->proc.shown()[(size_t) k].pitched && juce::roundToInt (self->proc.shown()[(size_t) k].target()) == n0)
                                     self->sel.insert (k);
                             self->stale();
                             if (self->onSelection) self->onSelection();
                         }
                         else if (r == 8)
                         {
                             const bool h = self->proc.hearMoves;
                             self->proc.hearMoves = true;
                             self->hear (i);
                             self->proc.hearMoves = h;
                             self->proc.notesChanged();
                         }
                     });
}

void NoteView::nudge (int semis, int cents, double secs)
{
    validate();
    if (sel.empty() || proc.getCurve() == nullptr) return;
    proc.beginEdit();
    auto& v = proc.notes();
    const auto s = proc.shown();
    if (secs != 0) v = ned::Timeline::move (v, { sel.begin(), sel.end() }, secs * proc.getRate(), *proc.getCurve());
    for (int i : sel)
        if (v[(size_t) i].pitched && (semis != 0 || cents != 0))
        {
            float t = s[(size_t) i].target();
            if (cents != 0)
                t += (float) cents / 100.0f;
            else
            {
                const int dir = semis > 0 ? 1 : -1;
                if (std::abs (semis) == 12)
                    t += (float) semis;
                else
                {
                    float w = t;
                    for (int k = 1; k < 8; ++k)
                    {
                        w = proc.snapPitch (t + (float) (dir * k));
                        if ((w - t) * (float) dir > 0.02f) break;
                    }
                    t = w;
                }
            }
            v[(size_t) i].shift = lim (t - v[(size_t) i].center, -36.0f, 36.0f);
            v[(size_t) i].hand = true;
        }
    changed (false);
    hear (*sel.begin());
}

bool NoteView::keyPressed (const juce::KeyPress& k)
{
    validate();
    const int c = k.getKeyCode();
    const auto m = k.getModifiers();
    const bool cmd = m.isCommandDown(), sh = m.isShiftDown(), alt = m.isAltDown();
    if (cmd && c == 'Z')
    {
        if (sh)
            proc.redo();
        else
            proc.undo();
        return true;
    }
    if (cmd && c == 'Y')
    {
        proc.redo();
        return true;
    }
    if (cmd && c == 'A')
    {
        selectAll();
        return true;
    }
    if (c == juce::KeyPress::escapeKey)
    {
        clearSelection();
        return true;
    }
    if (c == juce::KeyPress::spaceKey)
    {
        if (proc.previewing.load())
            proc.stopPreview();
        else
            proc.startPreview (proc.loopFrom.load() >= 0 ? proc.loopFrom.load() : cursor);
        return true;
    }
    if (c == juce::KeyPress::homeKey)
    {
        setViewStart (0);
        return true;
    }
    if (c == juce::KeyPress::endKey)
    {
        setViewStart (totalSeconds());
        return true;
    }
    if (! cmd && (c == 'F' || c == 'f'))
    {
        fitAll();
        return true;
    }
    if (c == juce::KeyPress::leftKey || c == juce::KeyPress::rightKey)
    {
        const double d = c == juce::KeyPress::leftKey ? -1 : 1;
        if (sel.empty())
            setViewStart (viewStart + d * visibleSeconds() * (sh ? 0.9 : 0.25));
        else
            nudge (0, 0, d * (alt ? 0.001 : sh ? 0.050 : 0.010));
        return true;
    }
    if (c == juce::KeyPress::upKey || c == juce::KeyPress::downKey)
    {
        const int d = c == juce::KeyPress::upKey ? 1 : -1;
        if (sel.empty())
        {
            top = lim (top + (float) d * 2, 24.0f, 120.0f);
            stale (true);
        }
        else if (alt)
            nudge (0, d * 5, 0);
        else
            nudge (sh ? 12 * d : d, 0, 0);
        return true;
    }
    if ((c == juce::KeyPress::deleteKey || c == juce::KeyPress::backspaceKey) && ! sel.empty())
    {
        proc.beginEdit();
        auto& v = proc.notes();
        const bool on = ! v[(size_t) *sel.begin()].mute;
        for (int i : sel) v[(size_t) i].mute = on;
        changed (false);
        return true;
    }
    if (! cmd && c >= '1' && c <= '8')
    {
        if (auto* ed = findParentComponentOfClass<TopNoteEditorEditor>()) ed->setTool (c - '1');
        return true;
    }
    return false;
}

//==============================================================================
void Overview::tick()
{
    const double p = proc.previewing.load() || proc.hostPlaying.load() ? proc.playPos.load() : -1.0;
    if (proc.modelVersion.load() != version || proc.status.load() != lastStatus || std::abs (view.visibleFrom() - lastFrom) > 1e-6 ||
        std::abs (view.visibleSeconds() - lastVis) > 1e-6 || std::abs (p - lastPos) > proc.getRate() * 0.02)
    {
        lastPos = p;
        lastFrom = view.visibleFrom();
        lastVis = view.visibleSeconds();
        lastStatus = proc.status.load();
        repaint();
    }
}
void Overview::paint (juce::Graphics& g)
{
    const int W = getWidth(), H = getHeight();
    const double tot = view.totalSeconds(), rate = proc.getRate();
    g.fillAll (col::deep);
    if (! proc.hasSource()) return;
    auto X = [&] (double s) { return (float) (s / rate / tot * W); };
    if (version != proc.modelVersion.load() || map.isNull() || map.getWidth() != W)
    {
        version = proc.modelVersion.load();
        map = juce::Image (juce::Image::ARGB, W, H, true);
        juce::Graphics q (map);
        const auto& v = proc.shown();
        float lo = 200, hi = 0;
        for (auto& n : v)
            if (n.pitched)
            {
                lo = juce::jmin (lo, n.target());
                hi = juce::jmax (hi, n.target());
            }
        if (hi < lo)
        {
            lo = 58;
            hi = 62;
        }
        for (auto& n : v)
        {
            const float y = 6 + (hi - n.target()) / juce::jmax (4.0f, hi - lo) * (float) (H - 12), a = X (n.t0), b = juce::jmax (a + 1.5f, X (n.t1));
            q.setColour (
                n.pitched
                    ? of (feather::colourOf (lim ((proc.offPitch (n.target()) - 0.04f) / 0.42f, 0.0f, 1.0f), 0.42f)).withAlpha (n.mute ? 0.25f : 1.0f)
                    : col::sage.withAlpha (0.35f));
            q.fillRoundedRectangle (a, y - 1.6f, b - a, n.pitched ? 3.2f : 1.6f, 1.6f);
        }
    }
    g.drawImageAt (map, 0, 0);
    const float a = X (view.visibleFrom() * rate), b = X ((view.visibleFrom() + view.visibleSeconds()) * rate);
    g.setColour (col::deep.withAlpha (0.62f));
    g.fillRect (juce::Rectangle<float> (0, 0, a, (float) H));
    g.fillRect (juce::Rectangle<float> (b, 0, (float) W - b, (float) H));
    g.setColour (col::gold.withAlpha (0.85f));
    g.drawRoundedRectangle (juce::Rectangle<float> (a, 1, juce::jmax (4.0f, juce::jmin (b, (float) W) - a), (float) H - 2).reduced (0.7f), 5, 1.4f);
    if (lastPos >= 0)
    {
        g.setColour (col::rose);
        g.fillRect (juce::Rectangle<float> (X (lastPos), 0, 1.5f, (float) H));
    }
}
void Overview::mouseDown (const juce::MouseEvent& e)
{
    const double t = e.position.x / juce::jmax (1, getWidth()) * view.totalSeconds(), a = view.visibleFrom(), v = view.visibleSeconds();
    grab = t >= a && t <= a + v ? t - a : v * 0.5;
    mouseDrag (e);
}
void Overview::mouseDrag (const juce::MouseEvent& e) { view.setViewStart (e.position.x / juce::jmax (1, getWidth()) * view.totalSeconds() - grab); }
void Overview::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    juce::ignoreUnused (e);
    view.zoom (std::exp (w.deltaY * 0.9f), (float) (view.getWidth() + NoteView::keyW) * 0.5f);
}

//==============================================================================
void DragTile::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1);
    const bool on = proc.hasSource() && proc.status.load() == TopNoteEditorProcessor::Ready;
    juce::Path p;
    p.addRoundedRectangle (r, 14);
    g.saveState();
    g.reduceClipRegion (p);
    if (on)
    {
        g.setOpacity (1);
        g.drawImage (art.pearl, r, juce::RectanglePlacement::fillDestination);
        g.setColour (juce::Colours::white.withAlpha (hover ? 0.25f : 0.0f));
        g.fillRect (r);
    }
    else
    {
        g.setColour (col::deep.withAlpha (0.45f));
        g.fillRect (r);
    }
    g.restoreState();
    g.setColour (on ? col::gold : col::ink.withAlpha (0.14f));
    g.strokePath (p, juce::PathStrokeType (on ? 1.8f : 1.0f));
    g.saveState();
    g.addTransform (juce::AffineTransform::rotation (-0.55f).scaled (0.235f).translated (r.getX() + 46, r.getCentreY()));
    g.setOpacity (on ? 1.0f : 0.25f);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageAt (art.crest, -art.crest.getWidth() / 2, -art.crest.getHeight() / 2);
    g.restoreState();
    const float tx = r.getX() + 88, tw = r.getRight() - tx - 6;
    const auto ink = on ? col::ebony : col::sage.withAlpha (0.7f);
    g.setColour (ink);
    g.setFont (art.strong (16.5f));
    g.drawText ("Arrastra la voz", juce::Rectangle<float> (tx, r.getY() + 13, tw, 22), juce::Justification::centredLeft, false);
    g.drawText ("afinada", juce::Rectangle<float> (tx, r.getY() + 33, tw, 22), juce::Justification::centredLeft, false);
    g.setFont (art.text (12.5f));
    g.setColour (ink.withAlpha (0.78f));
    g.drawText (! on                                       ? U ("Primero trae una voz")
                : proc.alignToSong && proc.getOrigin() > 0 ? U ("Suéltala en el compás 1")
                                                           : U ("Suéltala en tu programa"),
                juce::Rectangle<float> (tx, r.getY() + 60, tw, 20), juce::Justification::centredLeft, false);
}
void DragTile::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6 || ! proc.hasSource() || proc.status.load() != TopNoteEditorProcessor::Ready) return;
    dragging = true;
    const auto f = proc.dragFile();
    if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}
void DragTile::mouseUp (const juce::MouseEvent& e)
{
    if (! dragging && e.getDistanceFromDragStart() < 6 && proc.hasSource() && proc.status.load() == TopNoteEditorProcessor::Ready)
    {
        const auto f = proc.dragFile();
        if (f.existsAsFile()) f.revealToUser();
    }
    dragging = false;
}

//==============================================================================
// Ritmo: acerca el comienzo de cada nota al compas. Se oye mientras se mueve y es un solo paso de deshacer
namespace
{
class RhythmPanel : public juce::Component
{
public:
    RhythmPanel (TopNoteEditorProcessor& p, NoteView& v, Art& a) :
        proc (p), view (v), art (a), base (p.notes()), amount (a, "Cantidad", 0, 1, 0, false)
    {
        int id = 1;
        for (auto& g : grids) grid.addItem (g.name, id++);
        grid.setSelectedId (proc.gridIndex + 1, juce::dontSendNotification);
        grid.onChange = [this]
        {
            proc.gridIndex = grid.getSelectedId() - 1;
            view.stale (true);
            apply();
        };
        amount.show = pct;
        amount.change = [this] (double) { apply(); };
        addAndMakeVisible (grid);
        addAndMakeVisible (amount);
        amount.set (0, true);
        setSize (372, 196);
    }
    void resized() override
    {
        grid.setBounds (20, 128, 176, 34);
        amount.setBounds (232, 42, 116, 142);
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (col::ink);
        g.setFont (art.title (22));
        g.drawText ("Ritmo", 20, 10, 300, 34, juce::Justification::centredLeft);
        g.setColour (col::sage);
        g.setFont (art.text (13.5f));
        g.drawFittedText (U ("Acerca el comienzo de cada nota a la rejilla de tu canción (") + juce::String (proc.bpm.load(), 1) + " BPM). " +
                              (view.selection().empty() ? U ("Se aplica a toda la voz.") : U ("Se aplica a lo seleccionado.")),
                          20, 44, 200, 76, juce::Justification::topLeft, 5, 1.0f);
    }

private:
    void apply()
    {
        const auto c = proc.getCurve();
        const double st = grids[juce::jlimit (0, 6, proc.gridIndex)].beats;
        if (c == nullptr) return;
        if (st <= 0)
        {
            if (amount.get() > 0)
            {
                view.toast = U ("Elige una rejilla (1/8, 1/16…) para acomodar el ritmo.");
                view.toastUntil = juce::Time::getMillisecondCounter() + 3500;
                view.repaint();
            }
            if (begun) proc.replaceNotes (base);
            return;
        }
        if (! begun)
        {
            if (amount.get() <= 0) return;
            proc.beginEdit();
            begun = true;
        }
        proc.replaceNotes (ned::Timeline::quantize (base, proc.targetsOf (view.selection()),
                                                    st * proc.getRate() * 60.0 / juce::jmax (20.0, proc.bpm.load()), proc.getOrigin(),
                                                    (float) amount.get(), *c));
    }
    TopNoteEditorProcessor& proc;
    NoteView& view;
    Art& art;
    std::vector<ned::Note> base;
    juce::ComboBox grid;
    Knob amount;
    bool begun = false;
};
}

//==============================================================================
TopNoteEditorEditor::TopNoteEditorEditor (TopNoteEditorProcessor& p) :
    AudioProcessorEditor (&p), proc (p), look (art), view (p, art), map (p, view, art), transfer (art, "Transferir", Btn::Rose),
    import (art, "Importar", Btn::Plain), play (art, "", Btn::Plain, IcPlay), loop (art, "", Btn::Plain, IcLoop), ab (art, "Original", Btn::Plain),
    undoB (art, "", Btn::Quiet, IcUndo), redoB (art, "", Btn::Quiet, IcRedo), rhythm (art, "Ritmo", Btn::Plain),
    exportB (art, "Exportar", Btn::Plain, IcDrag), menuB (art, "", Btn::Quiet, IcMenu), fit (art, "", Btn::Quiet, IcFit),
    kTune (art, U ("Afinación"), 0, 1, 1, false), kDrift (art, "Deriva", 0, 2, 1, false), kVib (art, "Vibrato", 0, 2, 1, false),
    kGlide (art, "Paso", 0, 1, 0.5, false), kForm (art, "Timbre", -8, 8, 0, true), kVol (art, "Volumen", -24, 12, 0, true),
    kAir (art, "Eses", -24, 9, 0, true), kEven (art, "Parejo", 0, 1, 0, false), tile (p, art)
{
    setLookAndFeel (&look);
    tips.setLookAndFeel (&look);
    setOpaque (true);
    addAndMakeVisible (view);
    addAndMakeVisible (map);
    transfer.setTooltip (U ("Graba la pista mientras tu programa reproduce. Si ya hay una voz, la parte nueva se suma y lo que editaste se queda."));
    transfer.onClick = [this]
    {
        proc.setTransfer (! proc.isTransferring());
        timerCallback();
    };
    import.setTooltip (U ("Abrir un archivo: WAV, AIFF, FLAC, MP3 u OGG"));
    import.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Importar una voz", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& f)
                              {
                                  if (f.getResult().existsAsFile()) proc.importFile (f.getResult());
                              });
    };
    play.setTooltip (U ("Escuchar desde la marca rosada (barra espaciadora). Doble clic en la regla empieza ahí."));
    play.onClick = [this]
    {
        if (proc.previewing.load())
            proc.stopPreview();
        else
            proc.startPreview (proc.loopFrom.load() >= 0 ? proc.loopFrom.load() : view.cursor);
    };
    loop.setTooltip (U ("Repetir lo seleccionado. También puedes arrastrar sobre la regla."));
    loop.onClick = [this]
    {
        if (proc.loopFrom.load() >= 0)
        {
            proc.loopFrom.store (-1);
            proc.loopTo.store (-1);
        }
        else
        {
            const auto s = view.selection();
            const auto& v = proc.shown();
            if (! s.empty())
            {
                proc.loopFrom.store (juce::jmax (0.0, v[(size_t) s.front()].t0 - 0.1 * proc.getRate()));
                proc.loopTo.store (v[(size_t) s.back()].t1 + 0.05 * proc.getRate());
            }
            else
            {
                proc.loopFrom.store (view.visibleFrom() * proc.getRate());
                proc.loopTo.store ((view.visibleFrom() + view.visibleSeconds()) * proc.getRate());
            }
        }
        view.repaint();
        timerCallback();
    };
    ab.setTooltip (U ("Compara con la voz tal como se cantó"));
    ab.onClick = [this]
    {
        proc.original.store (! proc.original.load());
        ab.setToggleState (proc.original.load(), juce::dontSendNotification);
    };
    undoB.setTooltip ("Deshacer (Ctrl+Z)");
    undoB.onClick = [this] { proc.undo(); };
    redoB.setTooltip ("Rehacer (Ctrl+Y)");
    redoB.onClick = [this] { proc.redo(); };
    rhythm.setTooltip (U ("Acomodar el tiempo de las notas a tu canción"));
    rhythm.onClick = [this] { openRhythm (&rhythm); };
    exportB.onClick = [this] { exportMenu(); };
    menuB.setTooltip ("Opciones");
    menuB.onClick = [this] { mainMenu(); };
    fit.setTooltip ("Ver toda la voz (F)");
    fit.onClick = [this] { view.fitAll(); };
    for (auto* b : { &transfer, &import, &play, &loop, &ab, &undoB, &redoB, &rhythm, &exportB, &menuB, &fit }) addAndMakeVisible (b);
    keyBox.addItemList ({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    scaleBox.addItemList (TopNoteEditorProcessor::scaleNames(), 1);
    keyAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "key", keyBox);
    scaleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "scale", scaleBox);
    keyBox.setTooltip (U ("Tono de la canción"));
    scaleBox.setTooltip (U ("Escala: las notas en automático y las que muevas caen en ella"));
    for (auto* b : { &keyBox, &scaleBox })
    {
        b->setWantsKeyboardFocus (false);
        addAndMakeVisible (b);
    }
    const char* tn[]{ "Mover", "Vibrato", "Deriva", "Paso", "Timbre", "Volumen", "Eses", "Cortar" };
    const char* tt[]{
        "Mover (1). Arriba y abajo cambia la nota; a los lados, el tiempo; en las puntas, la duración. Con Alt se mueve libre. Doble clic la afina.",
        "Vibrato (2). Arrastra hacia arriba o abajo. Doble clic vuelve a 100 %.",
        "Deriva (3). Cuánto se pasea el tono dentro de la nota. En 0 % queda firme.",
        "Paso (4). Cómo se pasa de una nota a la siguiente: seco abajo, largo arriba.",
        "Timbre (5). Voz más grande o más pequeña sin cambiar la nota.",
        "Volumen (6). Doble clic silencia la nota.",
        "Eses (7). Volumen de la consonante que va delante de la nota: baja las eses que molestan.",
        "Cortar (8). Clic en una nota la divide; clic en la unión de dos las junta."
    };
    for (int i = 0; i < NumTools; ++i)
    {
        auto* b = tools.add (new Btn (art, tn[i], Btn::Rail, i));
        b->setTooltip (U (tt[i]));
        b->onClick = [this, i] { setTool (i); };
        addAndMakeVisible (b);
    }
    const char* sn[]{ "Natural", "Pop", "Firme", "Robot" };
    const char* st[]{ "Corrige lo justo y deja el movimiento de la voz", "Afinada y pareja, como en la radio",
                      "Muy pegada a la nota, con poco vibrato", "Salta de nota en nota, sin curva: el efecto duro" };
    for (int i = 0; i < 4; ++i)
    {
        auto* b = style.add (new Btn (art, sn[i], Btn::Plain));
        b->setTooltip (U (st[i]));
        b->onClick = [this, i] { styles (i); };
        addAndMakeVisible (b);
    }
    {
        auto* b = style.add (new Btn (art, "Como se " + U ("cantó"), Btn::Quiet));
        b->setTooltip (U ("Quita todos los cambios de lo seleccionado (o de toda la voz)"));
        b->onClick = [this]
        {
            if (proc.hasSource()) proc.restore (view.selection());
        };
        addAndMakeVisible (b);
    }

    // ---- perillas: valen para lo seleccionado; si no hay nada seleccionado, para toda la voz ----
    auto start = [this]
    {
        proc.beginEdit();
        knobBase = proc.notes();
    };
    auto wire = [this, start] (Knob& k, bool pitchedOnly, bool relative, std::function<void (ned::Note&, const ned::Note&, float, float)> f)
    {
        auto v0 = std::make_shared<double> (0.0);
        k.begin = [&k, start, v0]
        {
            start();
            *v0 = k.get();
        };
        k.change = [this, v0, pitchedOnly, relative, f] (double v)
        {
            auto& n = proc.notes();
            if (n.size() != knobBase.size()) return;
            for (int i : proc.targetsOf (view.selection(), pitchedOnly))
                f (n[(size_t) i], knobBase[(size_t) i], (float) v, relative ? (float) (v - *v0) : 0.0f);
            proc.notesChanged();
        };
        addAndMakeVisible (k);
    };
    wire (kTune, true, false,
          [this] (ned::Note& q, const ned::Note& b, float v, float)
          {
              if (b.hand && view.selection().empty()) return;
              q.tune = v;
              q.hand = false;
          });
    wire (kDrift, true, false, [] (ned::Note& q, const ned::Note&, float v, float) { q.drift = v; });
    wire (kVib, true, false, [] (ned::Note& q, const ned::Note&, float v, float) { q.mod = v; });
    wire (kGlide, true, false, [] (ned::Note& q, const ned::Note&, float v, float) { q.glide = v; });
    wire (kForm, true, false, [] (ned::Note& q, const ned::Note&, float v, float) { q.formant = std::round (v * 10) / 10; });
    wire (kVol, false, true, [] (ned::Note& q, const ned::Note& b, float, float d) { q.gainDb = lim (b.gainDb + d, -36.0f, 12.0f); });
    wire (kAir, true, true, [] (ned::Note& q, const ned::Note& b, float, float d) { q.airDb = lim (b.airDb + d, -24.0f, 9.0f); });
    kEven.begin = [this] { proc.beginEdit(); };
    kEven.change = [this] (double v) { proc.setEven ((float) v); };
    addAndMakeVisible (kEven);
    kTune.show = kDrift.show = kVib.show = kGlide.show = kEven.show = pct;
    kForm.show = [] (double v) { return signedText (v, 1, ""); };
    kVol.show = kAir.show = [] (double v) { return signedText (v, 1, " dB"); };
    kTune.setTooltip (U ("Cuánto se acerca cada nota a su nota de la escala. Las que moviste a mano no cambian."));
    kDrift.setTooltip (U ("Cuánto se pasea el tono dentro de la nota. 100 % es como se cantó."));
    kVib.setTooltip (U ("Fuerza del vibrato. 100 % es como se cantó."));
    kGlide.setTooltip (U ("Paso entre notas ligadas: 0 % salta seco, 100 % resbala."));
    kForm.setTooltip (U ("Voz más grande (−) o más pequeña (+) sin cambiar la nota."));
    kVol.setTooltip ("Volumen de las notas");
    kAir.setTooltip (U ("Volumen de las consonantes (s, t, ch…) sin tocar la voz."));
    kEven.setTooltip (U ("Empareja el volumen entre una nota y otra, antes del compresor."));
    tile.setTooltip (U ("Agarra aquí y suelta en tu programa. Un clic abre la carpeta con el archivo."));
    addAndMakeVisible (tile);
    view.onSelection = [this] { refreshKnobs(); };
    view.onView = [this] { map.tick(); };
    setTool (0);
    lastNotice = proc.noticeCount.load();
    setResizable (true, true);
    setResizeLimits (1140, 600, 2600, 1600);
    setSize (juce::jlimit (1140, 2600, proc.viewW), juce::jlimit (600, 1600, proc.viewH));
    refreshKnobs();
    timerCallback();
    startTimerHz (30);
}
TopNoteEditorEditor::~TopNoteEditorEditor()
{
    stopTimer();
    proc.viewW = getWidth();
    proc.viewH = getHeight();
    keyAtt = nullptr;
    scaleAtt = nullptr;
    tips.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void TopNoteEditorEditor::setTool (int t)
{
    view.tool = (Tool) juce::jlimit (0, NumTools - 1, t);
    for (int i = 0; i < tools.size(); ++i) tools[i]->setToggleState (i == t, juce::dontSendNotification);
    view.repaint();
}
void TopNoteEditorEditor::styles (int i)
{
    if (! proc.hasSource()) return;
    const float s[4][4]{ { 0.85f, 0.75f, 1.0f, 0.55f }, { 1.0f, 0.40f, 0.90f, 0.40f }, { 1.0f, 0.12f, 0.50f, 0.22f }, { 1.0f, 0.0f, 0.0f, 0.0f } };
    proc.tuneNotes (view.selection(), s[i][0], s[i][1], s[i][2], s[i][3]);
    refreshKnobs();
}
juce::Component* TopNoteEditorEditor::rhythmPanel() { return new RhythmPanel (proc, view, art); }
void TopNoteEditorEditor::openRhythm (juce::Component* a)
{
    if (! proc.hasSource()) return;
    juce::CallOutBox::launchAsynchronously (std::unique_ptr<juce::Component> (rhythmPanel()), a->getBounds(), this);
}
void TopNoteEditorEditor::save (bool midi)
{
    const auto name = juce::File::createLegalFileName (proc.getSourceName()) + (midi ? ".mid" : "_afinada.wav");
    chooser = std::make_unique<juce::FileChooser> (midi ? "Guardar MIDI" : "Guardar la voz afinada",
                                                   TopNoteEditorProcessor::exportFolder().getChildFile (name), midi ? "*.mid" : "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this, midi] (const juce::FileChooser& c)
                          {
                              auto f = c.getResult();
                              if (f == juce::File()) return;
                              f = f.withFileExtension (midi ? "mid" : "wav");
                              const bool ok = midi ? proc.exportMidi (f) : proc.exportWav (f);
                              view.toast = ok ? "Guardado: " + f.getFileName() : U ("No pude guardar ahí. Prueba en otra carpeta.");
                              view.toastUntil = juce::Time::getMillisecondCounter() + 4500;
                              view.repaint();
                          });
}
void TopNoteEditorEditor::exportMenu()
{
    juce::PopupMenu m;
    const bool on = proc.hasSource();
    m.addItem (1, U ("Guardar la voz afinada (WAV)…"), on);
    m.addItem (2, U ("Guardar las notas (MIDI)…"), on);
    m.addSeparator();
    m.addItem (3, U ("Empezar en el compás 1"), true, proc.alignToSong);
    m.addItem (4, "Abrir la carpeta de exportados");
    m.setLookAndFeel (&look);
    juce::Component::SafePointer<TopNoteEditorEditor> self (this);
    m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this).withTargetComponent (exportB),
                     [self] (int r)
                     {
                         if (self == nullptr) return;
                         if (r == 1 || r == 2)
                             self->save (r == 2);
                         else if (r == 3)
                         {
                             self->proc.alignToSong = ! self->proc.alignToSong;
                             self->tile.repaint();
                         }
                         else if (r == 4)
                             TopNoteEditorProcessor::exportFolder().revealToUser();
                     });
}
void TopNoteEditorEditor::mainMenu()
{
    juce::PopupMenu m;
    m.addItem (1, "Nombres: C D E", true, ! proc.solfege);
    m.addItem (2, "Nombres: Do Re Mi", true, proc.solfege);
    m.addSeparator();
    m.addItem (3, "Escuchar la nota al moverla", true, proc.hearMoves);
    m.addSeparator();
    m.addItem (4, U ("Material: voz o instrumento de una nota"), true, proc.getAlgorithm() == ned::Melodic);
    m.addItem (5, U ("Material: percusión (cada golpe, una nota)"), true, proc.getAlgorithm() == ned::Percussive);
    m.setLookAndFeel (&look);
    juce::Component::SafePointer<TopNoteEditorEditor> self (this);
    m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this).withTargetComponent (menuB),
                     [self] (int r)
                     {
                         if (self == nullptr) return;
                         auto& q = self->proc;
                         if (r == 1 || r == 2)
                         {
                             if (q.solfege != (r == 2)) self->view.toggleNames();
                         }
                         else if (r == 3)
                             q.hearMoves = ! q.hearMoves;
                         else if (r == 4 || r == 5)
                         {
                             const int a = r == 5 ? ned::Percussive : ned::Melodic;
                             if (a != q.getAlgorithm()) q.reanalyse (a);
                         }
                     });
}
void TopNoteEditorEditor::filesDropped (const juce::StringArray& f, int, int)
{
    view.dropping = false;
    view.repaint();
    if (! f.isEmpty()) proc.importFile (juce::File (f[0]));
}

template <typename Get> void TopNoteEditorEditor::read (Knob& k, Get get, bool pitchedOnly)
{
    const auto t = proc.targetsOf (view.selection(), pitchedOnly);
    if (t.empty())
    {
        k.set (k.get(), false);
        return;
    }
    double s = 0, lo = 1e9, hi = -1e9;
    for (int i : t)
    {
        const double v = get (proc.notes()[(size_t) i]);
        s += v;
        lo = juce::jmin (lo, v);
        hi = juce::jmax (hi, v);
    }
    k.set (s / (double) t.size(), true, hi - lo > 0.011 * juce::jmax (1.0, std::abs (hi)) ? "varias" : "");
}
void TopNoteEditorEditor::refreshKnobs()
{
    const auto sel = view.selection();
    const auto& v = proc.shown();
    {
        const auto t = proc.targetsOf (sel, true);
        double s = 0, lo = 2, hi = -1;
        int n = 0;
        for (int i : t)
        {
            const auto& q = proc.notes()[(size_t) i];
            if (q.hand && t.size() > 1) continue;
            const double u = q.hand ? 1.0 : q.tune;
            s += u;
            lo = juce::jmin (lo, u);
            hi = juce::jmax (hi, u);
            ++n;
        }
        const bool hand = t.size() == 1 && proc.notes()[(size_t) t[0]].hand;
        kTune.set (n > 0 ? s / n : 0, ! t.empty(), hand ? "a mano" : n > 1 && hi - lo > 0.011 ? "varias" : "");
    }
    read (kDrift, [] (const ned::Note& q) { return (double) q.drift; }, true);
    read (kVib, [] (const ned::Note& q) { return (double) q.mod; }, true);
    read (kGlide, [] (const ned::Note& q) { return (double) q.glide; }, true);
    read (kForm, [] (const ned::Note& q) { return (double) q.formant; }, true);
    read (kVol, [] (const ned::Note& q) { return (double) q.gainDb; }, false);
    read (kAir, [] (const ned::Note& q) { return (double) q.airDb; }, true);
    kEven.set (proc.getEven(), proc.hasSource() && sel.empty());
    int sung = 0, off = 0;
    for (int i : proc.targetsOf (sel, true))
    {
        ++sung;
        if (proc.offPitch (v[(size_t) i].target()) > 0.12f) ++off;
    }
    if (! proc.hasSource())
    {
        infoTitle = U ("Sin voz todavía");
        infoLine = {};
    }
    else if (sel.empty())
    {
        infoTitle = "Toda la voz";
        infoLine = juce::String (sung) + (sung == 1 ? " nota, " : " notas, ") +
                   (off == 0 ? U ("todas en su sitio") : juce::String (off) + (off == 1 ? " desafinada" : " desafinadas"));
    }
    else if (sel.size() == 1 && sel[0] < (int) v.size())
    {
        const auto& q = v[(size_t) sel[0]];
        infoTitle = q.pitched ? view.nameOf (q.target(), false) : juce::String ("Soplo");
        const int c = juce::roundToInt ((q.target() - std::round (q.target())) * 100);
        infoLine = (q.pitched ? (proc.offPitch (q.target()) > 0.5f ? juce::String ("fuera de la escala")
                                 : c == 0                          ? juce::String ("en su sitio")
                                                                   : signedText (c, 0, " cents")) +
                                    ", "
                              : juce::String()) +
                   juce::String ((q.t1 - q.t0) / proc.getRate(), 2) + " s" + (q.hand ? ", movida a mano" : "") + (q.mute ? ", en silencio" : "");
    }
    else
    {
        infoTitle = juce::String ((int) sel.size()) + " notas";
        infoLine = off == 0 ? juce::String ("todas en su sitio") : juce::String (off) + (off == 1 ? " desafinada" : " desafinadas");
    }
    repaint (infoArea);
}

void TopNoteEditorEditor::resized()
{
    const int W = getWidth(), H = getHeight(), by = 14, bh = 34;
    int x = 214;
    auto put = [&] (juce::Component& c, int w, int gap = 6)
    {
        c.setBounds (x, by, w, bh);
        x += w + gap;
    };
    put (transfer, 104);
    put (import, 84, 18);
    put (play, 44);
    put (loop, 40);
    put (ab, 80, 18);
    put (keyBox, 66);
    put (scaleBox, 156);
    put (rhythm, 70, 18);
    put (undoB, 34, 2);
    put (redoB, 34);
    menuB.setBounds (W - 48, by, 34, bh);
    exportB.setBounds (W - 48 - 114, by, 106, bh);
    const int bottom = H - panelH, rail = bottom - topH, n = tools.size(), th = juce::jmin (62, rail / n);
    for (int i = 0; i < n; ++i) tools[i]->setBounds (3, topH + 6 + i * th, railW - 6, th - 2);
    view.setBounds (railW, topH, W - railW, bottom - topH - mapH);
    map.setBounds (railW + NoteView::keyW, bottom - mapH, W - railW - NoteView::keyW, mapH);
    fit.setBounds (railW + 12, bottom - mapH + 5, 34, 30);
    infoArea = { 0, bottom, 262, panelH };
    style[0]->setBounds (18, bottom + 74, 72, 28);
    style[1]->setBounds (94, bottom + 74, 48, 28);
    style[2]->setBounds (146, bottom + 74, 56, 28);
    style[3]->setBounds (206, bottom + 74, 58, 28);
    style[4]->setBounds (6, bottom + 107, 116, 28);
    const int tw = 232;
    tile.setBounds (W - tw - 16, bottom + 26, tw, 96);
    const int a = 282, room = W - tw - 34 - a;
    juce::Component* ks[]{ &kDrift, &kVib, &kGlide, &kForm, &kVol, &kAir, &kEven };
    const int big = 112, kw = juce::jlimit (68, 122, (room - big) / 7);
    kTune.setBounds (a, bottom + 8, big, panelH - 12);
    for (int i = 0; i < 7; ++i) ks[i]->setBounds (a + big + i * kw, bottom + 17, kw, 118);
}

void TopNoteEditorEditor::paint (juce::Graphics& g)
{
    const int W = getWidth(), H = getHeight(), b = H - panelH;
    art.panel (g, { 0, 0, W, topH }, 0, 0.42f);
    art.panel (g, { 0, b, W, panelH }, 640, 0.46f);
    art.panel (g, { 0, topH, railW, b - topH }, 1180, 0.60f);
    g.setColour (col::deep);
    g.fillRect (railW, b - mapH, NoteView::keyW, mapH);
    g.setColour (col::gold.withAlpha (0.75f));
    g.fillRect (0, topH - 1, W, 1);
    g.fillRect (0, b, W, 1);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRect (0, topH, W, 1);
    g.fillRect (0, b + 1, W, 1);
    g.setColour (col::gold.withAlpha (0.35f));
    g.fillRect (railW - 1, topH, 1, b - topH);
    g.saveState();
    g.addTransform (juce::AffineTransform::rotation (-0.72f).scaled (0.165f).translated (34, 31));
    g.setOpacity (1);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageAt (art.crest, -art.crest.getWidth() / 2, -art.crest.getHeight() / 2);
    g.restoreState();
    g.setColour (col::ink);
    g.setFont (art.title (26));
    g.drawText ("Top Note", 62, 7, 150, 34, juce::Justification::centredLeft, false);
    g.setColour (col::sage);
    g.setFont (art.text (11.5f));
    g.drawText ("AnalogHM, Dj Pava Hm Music", 64, 37, 150, 16, juce::Justification::centredLeft, false);
    g.setColour (col::ink);
    g.setFont (art.title (25));
    g.drawFittedText (infoTitle, 18, b + 10, 240, 36, juce::Justification::centredLeft, 1, 0.8f);
    g.setColour (col::sage);
    g.setFont (art.text (13.5f));
    g.drawFittedText (infoLine, 18, b + 46, 246, 20, juce::Justification::centredLeft, 1, 0.85f);
    g.setColour (col::ink.withAlpha (0.10f));
    g.fillRect (272, b + 18, 1, panelH - 36);
    g.fillRect (getWidth() - 262, b + 18, 1, panelH - 36);
}

void TopNoteEditorEditor::timerCallback()
{
    const bool rec = proc.isTransferring(), on = proc.hasSource();
    if (transfer.getToggleState() != rec)
    {
        transfer.setToggleState (rec, juce::dontSendNotification);
        transfer.setButtonText (rec ? "Terminar" : "Transferir");
    }
    const bool pv = proc.previewing.load();
    if ((play.ic == IcStop) != pv)
    {
        play.ic = pv ? IcStop : IcPlay;
        play.repaint();
    }
    auto en = [] (juce::Component& c, bool e)
    {
        if (c.isEnabled() != e) c.setEnabled (e);
    };
    en (undoB, proc.canUndo());
    en (redoB, proc.canRedo());
    for (auto* b : { &play, &loop, &ab, &rhythm, &fit }) en (*b, on);
    for (auto* b : style) en (*b, on);
    en (import, ! rec);
    const bool lp = proc.loopFrom.load() >= 0;
    if (loop.getToggleState() != lp) loop.setToggleState (lp, juce::dontSendNotification);
    if (ab.getToggleState() != proc.original.load()) ab.setToggleState (proc.original.load(), juce::dontSendNotification);
    if (proc.noticeCount.load() != lastNotice)
    {
        lastNotice = proc.noticeCount.load();
        view.toast = proc.notice;
        view.toastUntil = juce::Time::getMillisecondCounter() + 6500;
        view.repaint();
    }
    const int v = proc.modelVersion.load(), st = proc.status.load();
    view.tick();
    map.tick();
    if (v != lastVersion || st != lastStatus)
    {
        lastVersion = v;
        lastStatus = st;
        refreshKnobs();
        tile.repaint();
    }
}
