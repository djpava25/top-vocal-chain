#include "TopChoirEditor.h"
#include "TopChoirData.h"
#include "ChoirStage.h"

using namespace tch;
using choir::numParts;

namespace
{
juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
template <typename T> T lim (T v, T a, T b) { return v < a ? a : v > b ? b : v; }
float widthOfText (const juce::Font& f, const juce::String& s) { return juce::GlyphArrangement::getStringWidth (f, s); }
juce::Image load (const char* d, int n) { return juce::ImageFileFormat::loadFrom (d, (size_t) n); }
juce::Image soft (int w, int h) { return juce::Image (juce::Image::ARGB, w, h, true, juce::SoftwareImageType()); }
juce::String signedText (double v, int dec, const juce::String& unit)
{
    const auto t = juce::String (std::abs (v), dec);
    const bool zero = choir::same (t.getDoubleValue(), 0.0);
    return (zero ? juce::String() : v > 0 ? juce::String ("+") : U ("−")) + t + unit;
}
juce::String dbText (float v) { return v <= -59.9f ? juce::String ("nada") : signedText (v, 1, " dB"); }
juce::String pct (float v) { return juce::String (juce::roundToInt (v)) + " %"; }
// el pincel gira el color de los polipos: cada voz del coro tiene el suyo
constexpr float turn[numParts]{ 0.0f, -0.42f, -0.20f, 0.34f, -0.50f, 0.17f, 0.075f };
juce::Colour fogColour() { return juce::Colour (0xff0b4a66); }

struct StyleText
{
    const char* name;
    const char* say;
};
const StyleText styleText[8]{
    { "Gospel", "Cálido, con vibrato" },         { "Pop", "Dobles limpios y abiertos" }, { "Clásico", "Coro de teatro" },
    { "Urbano", "Pocos, duros y pegados" },      { "Etéreo", "Aire y eco largo" },       { "Iglesia", "Muchos, en un templo" },
    { "Concierto", "El público canta contigo" }, { "Himno", "Todos a una, con fuerza" }
};
const int styleOrder[8]{ 7, 0, 1, 3, 2, 5, 4, 6 };
}

juce::Colour tch::colourOf (int p)
{
    static const juce::uint32 c[numParts]{ 0xffff5fae, 0xff4fd8ff, 0xff9d7bff, 0xff9fe84a, 0xff3fe0a0, 0xffffb63d, 0xffff6a4a };
    return juce::Colour (c[lim (p, 0, (int) numParts - 1)]);
}
juce::String tch::nameOf (const choir::Singer& q)
{
    static const char* const k[6]{ "Bajo", "Barítono", "Tenor", "Contralto", "Mezzo", "Soprano" };
    return U (k[lim (q.kind, 0, 5)]) + ", " + U (choir::partInfo (q.part).name).toLowerCase();
}

//==============================================================================
Art::Art()
{
    reef = load (TopChoirData::arrecife_jpg, TopChoirData::arrecife_jpgSize);
    auto sheet = [] (const char* c, int cn, const char* m, int mn)
    {
        const auto im = load (c, cn), mk = load (m, mn);
        Sheet s;
        s.w = im.getWidth();
        s.h = im.getHeight();
        s.px.resize ((size_t) (s.w * s.h * 4));
        const juce::Image::BitmapData a (im, juce::Image::BitmapData::readOnly), b (mk, juce::Image::BitmapData::readOnly);
        const int mw = juce::jmax (1, mk.getWidth()), mh = juce::jmax (1, mk.getHeight()); // una silueta chica vale para todas las celdas
        for (int y = 0; y < s.h; ++y)
            for (int x = 0; x < s.w; ++x)
            {
                const auto p = a.getPixelColour (x, y);
                auto* d = &s.px[(size_t) ((y * s.w + x) * 4)];
                d[0] = p.getRed();
                d[1] = p.getGreen();
                d[2] = p.getBlue();
                const auto q = b.getPixelColour (x % mw, y % mh);
                d[3] = q.getRed();
            }
        return s;
    };
    polyps = sheet (TopChoirData::polipo_jpg, TopChoirData::polipo_jpgSize, TopChoirData::polipo_alfa_png, TopChoirData::polipo_alfa_pngSize);
    tubes = sheet (TopChoirData::pie_jpg, TopChoirData::pie_jpgSize, TopChoirData::pie_alfa_png, TopChoirData::pie_alfa_pngSize);
    urchin = sheet (TopChoirData::erizo_jpg, TopChoirData::erizo_jpgSize, TopChoirData::erizo_alfa_png, TopChoirData::erizo_alfa_pngSize);
    shells = sheet (TopChoirData::conchas_jpg, TopChoirData::conchas_jpgSize, TopChoirData::conchas_alfa_png, TopChoirData::conchas_alfa_pngSize);
    display = juce::Typeface::createSystemTypefaceFor (TopChoirData::CoralTitulos_ttf, (size_t) TopChoirData::CoralTitulos_ttfSize);
    medium = juce::Typeface::createSystemTypefaceFor (TopChoirData::AlegreyaSansMedium_ttf, (size_t) TopChoirData::AlegreyaSansMedium_ttfSize);
    bold = juce::Typeface::createSystemTypefaceFor (TopChoirData::AlegreyaSansExtraBold_ttf, (size_t) TopChoirData::AlegreyaSansExtraBold_ttfSize);
    const char* d[]{ "M7.5 4.2v15.6L20 12z",
                     "M6.5 6.5h11v11h-11z",
                     "M10 14a4 4 0 0 0 6 .4l3-3a4.2 4.2 0 0 0-6-6l-1.5 1.5M14 10a4 4 0 0 0-6-.4l-3 3a4.2 4.2 0 0 0 6 6l1.5-1.5",
                     "M12 3.5a3 3 0 0 0-3 3v5a3 3 0 0 0 6 0v-5a3 3 0 0 0-3-3zM5.5 11.5a6.5 6.5 0 0 0 13 0M12 18v3M8.5 21h7",
                     "M3.5 7H13M18 7h2.5M3.5 17H6M11 17h9.5M18 7a2.5 2.5 0 1 0-5 0a2.5 2.5 0 1 0 5 0zM11 17a2.5 2.5 0 1 0-5 0a2.5 2.5 0 1 0 5 0z",
                     "M14 4h6v6M20 4l-8.5 8.5M18 14v6H4V6h6",
                     "M4.5 4.5h15v15h-15zM8.6 8.6h.01M15.4 8.6h.01M12 12h.01M8.6 15.4h.01M15.4 15.4h.01",
                     "M4 11.5L12 4l8 7.5M6 10v9.5h12V10",
                     "M9 5h.01M15 5h.01M9 12h.01M15 12h.01M9 19h.01M15 19h.01",
                     "M12 3v12M7.5 10.5L12 15l4.5-4.5M4 19.5h16",
                     "M4 12a4.5 4.5 0 1 0 9 0a4.5 4.5 0 1 0-9 0M11 12a4.5 4.5 0 1 0 9 0a4.5 4.5 0 1 0-9 0" };
    for (size_t i = 0; i < icons.size(); ++i) icons[i] = juce::Drawable::parseSVGPath (d[i]);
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
        g.strokePath (p,
                      juce::PathStrokeType ((i == IcGrip || i == IcDice ? 1.35f : 1.0f) * thick / s, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded),
                      t);
}

// Recorta un sprite, lo achica promediando (sin centelleo), le gira el color y le pone la neblina del agua
juce::Image Art::cut (const Sheet& s, juce::Rectangle<int> from, int w, int h, float hue, float fog, int lip, bool flip) const
{
    auto t = soft (w, h);
    {
        juce::Image::BitmapData o (t, juce::Image::BitmapData::writeOnly);
        const double kx = (double) from.getWidth() / w, ky = (double) from.getHeight() / h;
        const auto fc = fogColour();
        const float fr = fc.getFloatRed(), fg = fc.getFloatGreen(), fb = fc.getFloatBlue();
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                double R = 0, G = 0, B = 0, A = 0, W = 0;
                for (int j = (int) (y * ky); j < juce::jmin (from.getHeight(), (int) std::ceil ((y + 1) * ky)); ++j)
                    for (int i = (int) (x * kx); i < juce::jmin (from.getWidth(), (int) std::ceil ((x + 1) * kx)); ++i)
                    {
                        const int px = from.getX() + i, py = from.getY() + j;
                        if (px < 0 || py < 0 || px >= s.w || py >= s.h) continue;
                        const double u = (juce::jmin (j + 1.0, (y + 1) * ky) - juce::jmax ((double) j, y * ky)) *
                                         (juce::jmin (i + 1.0, (x + 1) * kx) - juce::jmax ((double) i, x * kx));
                        const auto* c = &s.px[(size_t) ((py * s.w + px) * 4)];
                        double al = c[3] / 255.0;
                        if (lip != 0)
                        {
                            // el tubo en dos: lo que queda detras del polipo (1) y el labio de delante que le tapa el pie (2)
                            const double dx = (i - 102) / 21.0, edge = std::abs (dx) < 1 ? 11.5 + 6.0 * std::sqrt (1 - dx * dx) : 11.5,
                                         k = lim (j - edge + 0.5, 0.0, 1.0);
                            al *= lip == 2 ? k : 1 - k;
                        }
                        R += c[0] * al * u;
                        G += c[1] * al * u;
                        B += c[2] * al * u;
                        A += al * u;
                        W += u;
                    }
                auto* d = o.getPixelPointer (flip ? w - 1 - x : x, y);
                if (A <= 0.002 || W <= 0)
                {
                    d[0] = d[1] = d[2] = d[3] = 0;
                    continue;
                }
                float r = (float) (R / A / 255), g = (float) (G / A / 255), b = (float) (B / A / 255);
                if (! choir::same (hue, 0.0f))
                {
                    const float mx = juce::jmax (r, g, b), mn = juce::jmin (r, g, b), c = mx - mn;
                    if (c > 1e-4f)
                    {
                        float q = choir::same (mx, r)   ? std::fmod ((g - b) / c + 6.0f, 6.0f)
                                  : choir::same (mx, g) ? (b - r) / c + 2.0f
                                                        : (r - g) / c + 4.0f;
                        q = std::fmod (q + hue * 6.0f + 12.0f, 6.0f);
                        const float z = c * (1 - std::abs (std::fmod (q, 2.0f) - 1));
                        r = q < 1 || q >= 5 ? c : q < 2 || q >= 4 ? z : 0;
                        g = q >= 1 && q < 3 ? c : q < 4 ? z : 0;
                        b = q >= 3 && q < 5 ? c : q >= 2 ? z : 0;
                        r += mn;
                        g += mn;
                        b += mn;
                    }
                }
                r += (fr - r) * fog;
                g += (fg - g) * fog;
                b += (fb - b) * fog;
                const float a = (float) (A / W);
                d[0] = (juce::uint8) lim (b * a * 255 + 0.5f, 0.0f, 255.0f);
                d[1] = (juce::uint8) lim (g * a * 255 + 0.5f, 0.0f, 255.0f);
                d[2] = (juce::uint8) lim (r * a * 255 + 0.5f, 0.0f, 255.0f);
                d[3] = (juce::uint8) lim (a * 255 + 0.5f, 0.0f, 255.0f);
            }
    }
    return juce::NativeImageType().convert (t);
}
void Art::trim()
{
    if (crowns.size() > 900) crowns.clear();
    if (tubeCuts.size() > 120) tubeCuts.clear();
    if (knobCuts.size() > 260) knobCuts.clear();
    if (shellCuts.size() > 60) shellCuts.clear();
}
const juce::Image& Art::crown (int type, int part, int frame, int width, int fog, bool flip)
{
    auto& im = crowns[{ type, part, frame, width, fog, flip ? 1 : 0 }];
    if (im.isNull())
        im = cut (polyps, { (frame % 8) * polypW, (frame / 8 + type * 2) * polypH, polypW, polypH }, width,
                  juce::roundToInt ((float) (width * polypH) / polypW), turn[part], (float) fog * 0.075f, 0, flip);
    return im;
}
const juce::Image& Art::tube (int type, int width, int fog, bool front)
{
    auto& im = tubeCuts[{ type, width, fog, front ? 1 : 0, 0, 0 }];
    if (im.isNull())
    {
        const int h = front ? tubeH : 22;
        im = cut (tubes, { type * tubeW, 0, tubeW, h }, width, juce::jmax (1, juce::roundToInt ((float) (width * h) / tubeW)), 0, (float) fog * 0.10f,
                  front ? 2 : 1);
    }
    return im;
}
void Art::knob (juce::Graphics& g, juce::Rectangle<float> r, double v)
{
    const float sc = juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int size = juce::jlimit (24, 260, juce::roundToInt (r.getWidth() * sc)),
              f = juce::jlimit (0, frames - 1, juce::roundToInt (v * (frames - 1)));
    auto& im = knobCuts[{ size, f, 0, 0, 0, 0 }];
    if (im.isNull()) im = cut (urchin, { (f % 8) * knobCell, (f / 8) * knobCell, knobCell, knobCell }, size, size);
    g.setOpacity (1.0f);
    g.drawImage (im, r);
}
void Art::shell (juce::Graphics& g, juce::Rectangle<float> r, int s, float alpha)
{
    const float sc = juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int size = juce::jlimit (16, 300, juce::roundToInt (r.getWidth() * sc));
    auto& im = shellCuts[{ size, s, 0, 0, 0, 0 }];
    if (im.isNull()) im = cut (shells, { (s % 4) * shellCell, (s / 4) * shellCell, shellCell, shellCell }, size, size);
    g.setOpacity (alpha);
    g.drawImage (im, r);
    g.setOpacity (1.0f);
}
void Art::abalone (juce::Graphics& g, juce::Rectangle<int> r)
{
    if (pearl.isNull())
    {
        const int w = 1400, h = 6;
        auto t = soft (w, h);
        {
            juce::Image::BitmapData o (t, juce::Image::BitmapData::writeOnly);
            static const juce::uint32 cs[7]{ 0xff0b5a6b, 0xff1fae9c, 0xff8fe8c4, 0xff3a62c8, 0xff8a4fc0, 0xfff0a0cc, 0xffffd9a0 };
            for (int x = 0; x < w; ++x)
                for (int y = 0; y < h; ++y)
                {
                    const float u = (float) x, v = std::fmod (0.011f * u + 0.9f * std::sin (u * 0.021f) + 0.55f * std::sin (u * 0.057f + 1.0f) +
                                                                  0.05f * (float) y + 70.0f,
                                                              7.0f);
                    const int k = (int) v;
                    const auto c = juce::Colour (cs[k % 7])
                                       .interpolatedWith (juce::Colour (cs[(k + 1) % 7]), v - (float) k)
                                       .withMultipliedBrightness (y < 2 ? 1.15f : 0.8f);
                    o.setPixelColour (x, y, c);
                }
        }
        pearl = juce::NativeImageType().convert (t);
    }
    g.setOpacity (1.0f);
    g.drawImage (pearl, r.toFloat());
}

//==============================================================================
Look::Look (Art& a) : art (a)
{
    setDefaultSansSerifTypeface (a.medium);
    setColour (juce::ComboBox::textColourId, col::ink);
    setColour (juce::PopupMenu::backgroundColourId, col::glass);
    setColour (juce::PopupMenu::textColourId, col::ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::coral);
    setColour (juce::PopupMenu::highlightedTextColourId, col::night);
    setColour (juce::TooltipWindow::textColourId, col::ink);
}
void Look::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (col::night.withAlpha (b.isMouseOver (true) ? 0.75f : 0.55f));
    g.fillRoundedRectangle (r, 9);
    g.setColour (col::ink.withAlpha (0.18f));
    g.drawRoundedRectangle (r, 9, 1);
    juce::Path p;
    const float x = (float) w - 15, y = (float) h * 0.5f;
    p.startNewSubPath (x - 4, y - 2);
    p.lineTo (x, y + 2.5f);
    p.lineTo (x + 4, y - 2);
    g.setColour (col::mist);
    g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
juce::Font Look::getComboBoxFont (juce::ComboBox&) { return art.text (14.5f); }
void Look::positionComboBoxText (juce::ComboBox& b, juce::Label& l)
{
    l.setBounds (6, 1, b.getWidth() - 26, b.getHeight() - 2);
    l.setFont (getComboBoxFont (b));
}
juce::Font Look::getPopupMenuFont() { return art.text (15.0f); }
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
    g.fillAll (col::glass);
    g.setColour (col::foam.withAlpha (0.45f));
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
        g.setColour (col::coral);
        g.fillRoundedRectangle (r.toFloat().reduced (4, 1), 7);
    }
    g.setColour (! on ? col::mist.withAlpha (0.55f) : hi ? col::night : col::ink);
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
    a.append (s, art.text (14.0f), c);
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
    g.fillAll (col::glass);
    g.setColour (col::foam.withAlpha (0.5f));
    g.drawRect (0, 0, w, h, 1);
    tip (s, col::ink).draw (g, juce::Rectangle<float> (12, 6, (float) w - 24, (float) h - 12));
}

//==============================================================================
void Btn::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();
    const float dim = isEnabled() ? 1.0f : 0.38f;
    auto fill = col::night.withAlpha (over ? 0.78f : 0.55f);
    auto ink = col::ink;
    if (kind == Quiet) fill = col::ink.withAlpha (over ? 0.12f : 0.0f);
    if (kind == Coral)
    {
        fill = col::coral.withMultipliedBrightness (over ? 1.08f : 1.0f);
        ink = col::wine;
    }
    else if (on)
    {
        fill = col::foam.withAlpha (over ? 1.0f : 0.90f);
        ink = col::night;
    }
    if (down) fill = fill.darker (0.15f);
    g.setColour (fill.withMultipliedAlpha (dim));
    g.fillRoundedRectangle (r, 9);
    if (kind == Glass && ! on)
    {
        g.setColour (col::ink.withAlpha (0.18f * dim));
        g.drawRoundedRectangle (r, 9, 1);
    }
    ink = ink.withMultipliedAlpha (dim);
    const auto t = getButtonText();
    g.setFont (kind == Coral ? art.strong (size) : art.text (size));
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
Knob::Knob (Art& a, TopChoirProcessor& p, const char* i, const juce::String& n, bool bipolar, std::function<juce::String (float)> f) :
    art (a), proc (p), id (i), name (n), centre (bipolar), show (std::move (f)), param (*p.apvts.getParameter (i))
{
    setWantsKeyboardFocus (false);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    proc.apvts.addParameterListener (id, this);
}
Knob::~Knob() { proc.apvts.removeParameterListener (id, this); }
void Knob::put (float v)
{
    v = lim (v, 0.0f, 1.0f);
    if (centre && std::abs (v - 0.5f) < 0.012f) v = 0.5f;
    if (std::abs (v - param.getValue()) > 1e-6f) param.setValueNotifyingHost (v);
    repaint();
}
void Knob::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float d = juce::jmin (b.getWidth() - 12, b.getHeight() - 44);
    const auto r = juce::Rectangle<float> (b.getCentreX() - d / 2, 22, d, d);
    const float u = param.getValue(), a0 = -2.356f, a1 = 2.356f, z = a0 + (a1 - a0) * u, c0 = centre ? 0.0f : a0;
    g.setColour (held || over ? col::ink : col::mist);
    g.setFont (art.text (14.0f));
    g.drawText (name, b.withHeight (18), juce::Justification::centred, false);
    juce::Path tr, fi;
    tr.addCentredArc (r.getCentreX(), r.getCentreY(), d / 2 + 4, d / 2 + 4, 0, a0, a1, true);
    fi.addCentredArc (r.getCentreX(), r.getCentreY(), d / 2 + 4, d / 2 + 4, 0, juce::jmin (c0, z), juce::jmax (c0, z), true);
    g.setColour (col::night.withAlpha (0.8f));
    g.strokePath (tr, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs (z - c0) > 0.02f)
    {
        g.setColour (over || held ? col::coral.brighter (0.25f) : col::coral);
        g.strokePath (fi, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (juce::Colours::black.withAlpha (0.38f));
    g.fillEllipse (r.translated (0, 3).reduced (1));
    art.knob (g, r, u);
    // aguja nitida por encima del render, para que se lea tambien en pequeno
    const float cx = r.getCentreX(), cy = r.getCentreY(), sx = std::sin (z), sy = -std::cos (z);
    juce::Path p;
    p.startNewSubPath (cx + sx * d * 0.13f, cy + sy * d * 0.13f);
    p.lineTo (cx + sx * d * 0.37f, cy + sy * d * 0.37f);
    g.setColour (juce::Colour (0xffb01c10));
    g.strokePath (p, juce::PathStrokeType (d * 0.095f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (juce::Colour (0xfffff3d6));
    g.strokePath (p, juce::PathStrokeType (d * 0.052f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (held ? col::amber : col::ink);
    g.setFont (art.strong (15.0f));
    g.drawText (show (param.convertFrom0to1 (u)), b.withTop (r.getBottom() + 4), juce::Justification::centredTop, false);
}
void Knob::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    held = true;
    start = param.getValue();
    param.beginChangeGesture();
    repaint();
}
void Knob::mouseDrag (const juce::MouseEvent& e)
{
    if (! held) return;
    put (start +
         (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / (e.mods.isShiftDown() || e.mods.isAltDown() ? 900.0f : 190.0f));
}
void Knob::mouseUp (const juce::MouseEvent&)
{
    if (! held) return;
    held = false;
    param.endChangeGesture();
    repaint();
}
void Knob::mouseDoubleClick (const juce::MouseEvent&)
{
    param.beginChangeGesture();
    param.setValueNotifyingHost (home ? param.convertTo0to1 (home()) : param.getDefaultValue());
    param.endChangeGesture();
    repaint();
}
void Knob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) < 1e-4f) return;
    param.beginChangeGesture();
    put (param.getValue() + (w.isReversed ? -1.0f : 1.0f) * w.deltaY * (e.mods.isShiftDown() ? 0.03f : 0.15f));
    param.endChangeGesture();
}

//==============================================================================
Stage::Stage (TopChoirProcessor& p, Art& a) : proc (p), art (a) { setOpaque (true); }

int Stage::women() const
{
    int n = 0;
    for (auto& b : people) n += b.who.woman ? 1 : 0;
    return n;
}
juce::Rectangle<int> Stage::crowd() const { return { leftEdge, 62, rightEdge - leftEdge, getHeight() - 62 }; }

// sitio del escenario (x -1..1, z 0..1) -> punto de la ventana, con la perspectiva del render
juce::Point<float> Stage::where (float x, float z, float& depth) const
{
    auto at = [] (float u, float v, int c)
    {
        const float a = lim ((u + 1) * 0.5f, 0.0f, 1.0f) * 12.0f, b = lim (v, 0.0f, 1.0f) * 8.0f;
        const int i = juce::jmin (11, (int) a), j = juce::jmin (7, (int) b);
        const float f = a - (float) i, g = b - (float) j;
        return (1 - g) * ((1 - f) * stageMap[j][i][c] + f * stageMap[j][i + 1][c]) +
               g * ((1 - f) * stageMap[j + 1][i][c] + f * stageMap[j + 1][i + 1][c]);
    };
    // que quepan entre los paneles
    const float room = juce::jmax (120.0f, (float) (rightEdge - leftEdge) * 0.5f - 52.0f), half = (at (1, z, 0) - 640.0f) * zoom,
                k = juce::jmin (1.0f, room / half), u = x * k;
    depth = at (u, z, 2);
    const float centre = (float) (leftEdge + rightEdge) * 0.5f;
    return { centre + (at (u, z, 0) - 640.0f) * zoom, offY + at (u, z, 1) * zoom };
}
void Stage::unproject (juce::Point<float> p, float& x, float& z) const
{
    for (int k = 0; k < 14; ++k)
    {
        float d;
        const auto a = where (x, z, d), b = where (x, juce::jmin (1.0f, z + 0.02f), d), c = where (juce::jmin (1.0f, x + 0.02f), z, d);
        const float dz = (b.y - a.y) / 0.02f, dx = (c.x - a.x) / 0.02f;
        if (std::abs (dz) > 1) z = lim (z + 0.8f * (p.y - a.y) / dz, 0.0f, 1.0f);
        if (std::abs (dx) > 1) x = lim (x + 0.8f * (p.x - a.x) / dx, -1.0f, 1.0f);
    }
}

void Stage::resized()
{
    zoom = juce::jmax ((float) getWidth() / 1280.0f, (float) getHeight() / 578.0f);
    offX = ((float) getWidth() - 1280.0f * zoom) * 0.5f;
    offY = (float) getHeight() - 578.0f * zoom;
    back = {};
    arrange (true);
}

void Stage::arrange (bool force)
{
    const auto s = proc.settingsNow();
    const auto sh = proc.getShow();
    const auto L = sh != nullptr ? sh->lead : nullptr;
    if (! force && known && s == last && L == leadSeen) return;
    static const choir::Lead nobody;
    const auto c = choir::cast (s, L != nullptr ? *L : nobody);
    std::vector<Body> next (c.singers.size());
    const int n = (int) next.size();
    const float k = lim (0.575f - 0.0045f * (float) n, 0.37f, 0.54f) * zoom;
    for (int i = 0; i < n; ++i)
    {
        auto& b = next[(size_t) i];
        const auto& q = c.singers[(size_t) i];
        const bool had = i < (int) people.size();
        if (had) b = people[(size_t) i];
        b.who = q;
        if (i == held && had)
        {
            b.who.x = people[(size_t) i].who.x;
            b.who.z = people[(size_t) i].who.z;
        }
        b.at = where (b.who.x, b.who.z, b.depth);
        b.size = k * 9.2f / b.depth;
        b.flip = (q.seed & 4) != 0;
        b.rest = 0.30f + 0.28f * (float) ((q.seed >> 5) & 255) / 255.0f;
        if (! had) b.open = 0;
    }
    people = std::move (next);
    order.resize ((size_t) n);
    for (int i = 0; i < n; ++i) order[(size_t) i] = i;
    std::sort (order.begin(), order.end(), [this] (int a, int b) { return people[(size_t) a].at.y < people[(size_t) b].at.y; });
    last = s;
    leadSeen = L;
    known = true;
    if (hover >= n) hover = -1;
    if (held >= n) held = -1;
    repaint();
}

void Stage::tick (float dt)
{
    if (held < 0) arrange (false);
    const int v = proc.showVersion.load();
    if (v != showSeen)
    {
        showSeen = v;
        const auto s = proc.getShow();
        if (s != nullptr && s->complete && (show == nullptr || show->lead != s->lead || ! show->complete))
            wave = -0.1f; // el coro nuevo se abre en ola
        show = s;
        arrange (false);
    }
    const int st = proc.status.load();
    if (st != statusSeen || dropping != dropSeen)
    {
        statusSeen = st;
        dropSeen = dropping;
        repaint();
    }
    const bool playing = (proc.hostPlaying.load() && proc.follow.load() && ! proc.isTransferring()) || proc.previewing.load();
    const double at = proc.playPos.load();
    const bool voice = proc.hasVoice();
    time = playing ? time + dt : 0;
    if (wave < 3) wave += dt * 1.5f;
    bool changed = false;
    for (int i = 0; i < (int) people.size(); ++i)
    {
        auto& b = people[(size_t) i];
        // cada silaba lo abre de golpe y, si la nota se queda, se relaja un poco y se mece
        float o = 0;
        if (playing && show != nullptr) o = lim ((20.0f * std::log10 (proc.levelOf (*show, i, at) + 1.0e-5f) + 34.0f) / 24.0f, 0.0f, 1.0f);
        b.tired += (o - b.tired) * (1 - std::exp (-dt / (o > b.tired ? 0.45f : 0.09f)));
        const float sway = std::sin (6.2832f * (time * (0.75f + 0.35f * b.rest) + 5.0f * b.who.x + 3.0f * b.who.z));
        float aim = ! voice ? 0.05f + 0.16f * b.rest : playing ? 0.25f * b.rest * (1 - o) + o * (1.0f - 0.26f * b.tired + 0.06f * sway) : b.rest;
        if (wave < 3)
        {
            const float d = (wave * 1.25f - (std::abs (b.who.x) * 0.85f + b.who.z * 0.35f)) / 0.20f;
            aim = juce::jmax (aim, 1.0f * std::exp (-d * d));
        }
        if (dropping) aim = 0.9f;
        aim = lim (aim, 0.0f, 1.0f);
        b.open += (aim - b.open) * (1 - std::exp (-dt / (aim > b.open ? 0.045f : 0.110f)));
        const float glow = playing ? o * (1.0f - 0.22f * b.tired) : wave < 3 ? juce::jmax (0.0f, b.open - b.rest) : 0.0f;
        b.glow += (glow - b.glow) * (1 - std::exp (-dt / (glow > b.glow ? 0.040f : 0.200f)));
        const float seen = (float) juce::roundToInt (b.open * 15) + 0.1f * std::round (b.glow * 9.0f);
        changed = changed || std::abs (seen - b.seen) > 0.05f;
    }
    // 20 dibujos por segundo bastan, y no le quitan fuerza al programa de musica
    wait += dt;
    if (! changed || (wait < 0.045f && dt > 0)) return;
    wait = 0;
    for (auto& b : people) b.seen = (float) juce::roundToInt (b.open * 15) + 0.1f * std::round (b.glow * 9.0f);
    repaint (crowd());
}

// La luz de los que cantan, sumada en pequeno y estirada: los colores se mezclan en el agua y caen en el suelo
void Stage::light (juce::Graphics& g)
{
    constexpr int k = 8;
    const auto area = crowd();
    const int w = area.getWidth() / k + 1, h = area.getHeight() / k + 1;
    int x0 = w, x1 = -1, y0 = h, y1 = -1;
    glowMap.assign ((size_t) (w * h * 3), 0.0f);
    for (const auto& b : people)
    {
        if (b.glow < 0.04f) continue;
        const auto c = colourOf (b.who.part);
        const float cw = Art::polypW * b.size, mouthY = b.at.y - 252.0f * b.size;
        auto spot = [&] (float cx, float cy, float rx, float ry, float power)
        {
            cx = (cx - (float) area.getX()) / k;
            cy = (cy - (float) area.getY()) / k;
            rx /= k;
            ry /= k;
            const int a = juce::jmax (0, (int) (cx - rx)), e = juce::jmin (w - 1, (int) (cx + rx) + 1), d = juce::jmax (0, (int) (cy - ry)),
                      f = juce::jmin (h - 1, (int) (cy + ry) + 1);
            for (int y = d; y <= f; ++y)
                for (int x = a; x <= e; ++x)
                {
                    const float dx = ((float) x + 0.5f - cx) / rx, dy = ((float) y + 0.5f - cy) / ry, r = dx * dx + dy * dy;
                    if (r >= 1) continue;
                    const float v = power * (1 - r) * (1 - r) * (1 - r);
                    auto* p = &glowMap[(size_t) ((y * w + x) * 3)];
                    p[0] += v * c.getFloatRed();
                    p[1] += v * c.getFloatGreen();
                    p[2] += v * c.getFloatBlue();
                }
            x0 = juce::jmin (x0, a);
            x1 = juce::jmax (x1, e);
            y0 = juce::jmin (y0, d);
            y1 = juce::jmax (y1, f);
        };
        spot (b.at.x, mouthY - cw * 0.30f, cw * 1.15f, cw * 1.05f, 0.27f * b.glow);
        spot (b.at.x, b.at.y - 4 * b.size, cw * 1.35f, cw * 0.46f, 0.36f * b.glow);
    }
    if (x1 < x0) return;
    x0 = juce::jmax (0, x0 - 1);
    y0 = juce::jmax (0, y0 - 1);
    x1 = juce::jmin (w - 1, x1 + 1);
    y1 = juce::jmin (h - 1, y1 + 1);
    const int nw = x1 - x0 + 1, nh = y1 - y0 + 1;
    auto t = soft (nw, nh);
    {
        juce::Image::BitmapData o (t, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < nh; ++y)
            for (int x = 0; x < nw; ++x)
            {
                const auto* p = &glowMap[(size_t) (((y + y0) * w + x + x0) * 3)];
                const float r = 0.8f * (1 - std::exp (-p[0])), gr = 0.8f * (1 - std::exp (-p[1])), b = 0.8f * (1 - std::exp (-p[2])),
                            a = juce::jmax (r, gr, b);
                auto* d = o.getPixelPointer (x, y);
                d[0] = (juce::uint8) (b * 255);
                d[1] = (juce::uint8) (gr * 255);
                d[2] = (juce::uint8) (r * 255);
                d[3] = (juce::uint8) (a * 255);
            }
    }
    g.setOpacity (1.0f);
    g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality);
    g.drawImage (t, juce::Rectangle<int> (area.getX() + x0 * k, area.getY() + y0 * k, nw * k, nh * k).toFloat());
}

void Stage::paint (juce::Graphics& g)
{
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    const float sc = juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (back.isNull() || std::abs (backScale - sc) > 0.01f)
    {
        backScale = sc;
        auto t = soft (juce::jmax (1, juce::roundToInt ((float) getWidth() * sc)), juce::jmax (1, juce::roundToInt ((float) getHeight() * sc)));
        {
            juce::Graphics q (t);
            q.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            const float z = zoom * sc * 1280.0f / (float) art.reef.getWidth();
            q.drawImageTransformed (art.reef, juce::AffineTransform::scale (z).translated (offX * sc, offY * sc));
        }
        back = juce::NativeImageType().convert (t);
        art.trim();
    }
    g.setOpacity (1.0f);
    g.drawImage (back, getLocalBounds().toFloat());

    const bool voice = proc.hasVoice();
    const float dim = voice || dropping ? 1.0f : 0.62f;
    const auto clip = g.getClipBounds().toFloat();
    light (g);
    // cada sprite se pone pixel a pixel, sin volver a escalarlo
    auto put = [&] (const juce::Image& im, float x, float y)
    { g.drawImageTransformed (im, juce::AffineTransform::scale (1.0f / sc).translated (std::round (x * sc) / sc, std::round (y * sc) / sc)); };
    const int who = held >= 0 ? held : hover;
    for (int i : order)
    {
        const auto& b = people[(size_t) i];
        const auto& q = b.who;
        const int type = q.woman ? 1 : 0, fog = juce::jlimit (0, 6, juce::roundToInt ((b.depth - 8.6f) * 1.25f));
        const float cw = Art::polypW * b.size, ch = Art::polypH * b.size, tw = Art::tubeW * b.size;
        const float mouthY = b.at.y - (264.0f - 12.0f) * b.size, x = b.at.x;
        if (! clip.intersects (juce::Rectangle<float> (x - cw, mouthY - ch, cw * 2, b.at.y - mouthY + ch + 30))) continue;
        const int cpx = juce::jmax (8, juce::roundToInt (cw * sc / 4) * 4), tpx = juce::jmax (8, juce::roundToInt (tw * sc / 4) * 4);
        if (b.glow < 0.06f)
        {
            g.setColour (juce::Colours::black.withAlpha (0.22f));
            g.fillEllipse (juce::Rectangle<float> (tw * 0.95f, tw * 0.26f).withCentre ({ x, b.at.y - 5 * b.size }));
        }
        if (i == who)
        {
            g.setColour (colourOf (q.part));
            g.drawEllipse (juce::Rectangle<float> (tw * 0.98f, tw * 0.30f).withCentre ({ x, b.at.y - 5 * b.size }), 2.5f);
        }
        g.setOpacity (dim);
        const float tx = x - (float) tpx / sc / 2, ty = b.at.y - 264.0f * b.size;
        put (art.tube (type, tpx, fog, false), tx, ty);
        const auto& c = art.crown (type, q.part, juce::jlimit (0, 15, juce::roundToInt (b.open * 15)), cpx, fog, b.flip);
        put (c, x - (float) c.getWidth() / sc / 2, mouthY - (float) c.getHeight() / sc * 0.955f);
        put (art.tube (type, tpx, fog, true), tx, ty);
    }
    g.setOpacity (1.0f);
    // de quien se trata
    if (who >= 0 && who < (int) people.size())
    {
        const auto& b = people[(size_t) who];
        auto t = nameOf (b.who);
        if (held >= 0 && moved)
        {
            const int side = juce::roundToInt (std::abs (b.who.x) * 100);
            t = (side < 4 ? U ("Al centro") : (b.who.x < 0 ? U ("Izquierda ") : U ("Derecha ")) + juce::String (side)) +
                (b.who.z < 0.25f   ? U (", delante")
                 : b.who.z > 0.75f ? U (", al fondo")
                                   : juce::String());
        }
        const auto font = art.strong (14.5f);
        const float w = widthOfText (font, t) + 24, y = b.at.y - (264.0f + Art::polypH * 0.92f) * b.size - 30;
        const auto r = juce::Rectangle<float> (w, 26).withCentre (
            { lim (b.at.x, (float) leftEdge + w / 2 + 4, (float) rightEdge - w / 2 - 4), juce::jmax (84.0f, y + 13) });
        g.setColour (col::night.withAlpha (0.82f));
        g.fillRoundedRectangle (r, 13);
        g.setColour (colourOf (b.who.part));
        g.drawRoundedRectangle (r, 13, 1.2f);
        g.setColour (col::ink);
        g.setFont (font);
        g.drawText (t, r, juce::Justification::centred, false);
    }
    // sin voz: que hacer
    const int st = proc.status.load();
    if (! voice || st == TopChoirProcessor::Recording || st == TopChoirProcessor::Listening || dropping)
    {
        const auto r = crowd().toFloat();
        juce::ColourGradient sh (col::abyss.withAlpha (0.72f), r.getCentreX(), r.getY() + r.getHeight() * 0.36f, col::abyss.withAlpha (0.0f),
                                 r.getCentreX() + r.getWidth() * 0.55f, r.getY() + r.getHeight() * 0.36f, true);
        g.setGradientFill (sh);
        g.fillRect (r);
        juce::String a = "Trae una voz", b = U ("Pulsa Transferir y dale play a tu pista: se detiene sola cuando pares la canción."),
                     c = U ("También puedes soltar aquí un archivo de audio.");
        if (dropping)
        {
            a = U ("Suéltala aquí");
            b = c = {};
        }
        else if (st == TopChoirProcessor::Recording)
        {
            const bool any = proc.recordedSeconds() > 0.05;
            a = any ? U ("Escuchando tu pista") : U ("Dale play a la canción");
            b = any ? juce::String (proc.recordedSeconds(), 1) + U (" segundos. Para la canción cuando termine la parte del coro.")
                    : U ("El plugin tiene que estar en la pista de la voz.");
            c = {};
        }
        else if (st == TopChoirProcessor::Listening)
        {
            a = U ("Aprendiéndose la canción");
            b = c = {};
        }
        const float y = r.getY() + r.getHeight() * 0.27f;
        g.setColour (col::ink);
        g.setFont (art.title (46.0f));
        g.drawText (a, r.withY (y).withHeight (58), juce::Justification::centred, false);
        g.setFont (art.text (17.0f));
        g.setColour (col::ink.withAlpha (0.92f));
        g.drawText (b, r.withY (y + 62).withHeight (24), juce::Justification::centred, false);
        g.drawText (c, r.withY (y + 87).withHeight (24), juce::Justification::centred, false);
    }
    lastPaintMs = juce::Time::getMillisecondCounterHiRes() - t0;
    ++paints;
}

int Stage::hit (juce::Point<float> p) const
{
    for (size_t k = order.size(); k-- > 0;)
    {
        const auto& b = people[(size_t) order[k]];
        const float w = Art::polypW * b.size * 0.40f, top = b.at.y - (264.0f + Art::polypH * 0.80f) * b.size;
        const bool head = std::abs (p.x - b.at.x) < w && p.y > top && p.y < b.at.y - 230.0f * b.size,
                   foot = std::abs (p.x - b.at.x) < w * 0.6f && p.y >= b.at.y - 230.0f * b.size && p.y < b.at.y + 4;
        if (head || foot) return order[k];
    }
    return -1;
}
void Stage::mouseMove (const juce::MouseEvent& e)
{
    const int h = proc.hasVoice() ? hit (e.position) : -1;
    if (h == hover) return;
    hover = h;
    setMouseCursor (h >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    repaint (crowd());
}
void Stage::mouseExit (const juce::MouseEvent&)
{
    if (hover < 0) return;
    hover = -1;
    repaint (crowd());
}
void Stage::mouseDown (const juce::MouseEvent& e)
{
    const int h = proc.hasVoice() ? hit (e.position) : -1;
    if (e.mods.isPopupMenu())
    {
        menu (h);
        return;
    }
    held = h;
    moved = false;
    if (h >= 0) grab = people[(size_t) h].at - e.position;
}
void Stage::mouseDrag (const juce::MouseEvent& e)
{
    if (held < 0 || (! moved && e.getDistanceFromDragStart() < 4)) return;
    moved = true;
    auto& b = people[(size_t) held];
    float x = b.who.x, z = b.who.z;
    unproject (e.position + grab, x, z);
    if (std::abs (x) < 0.02f) x = 0;
    b.who.x = x;
    b.who.z = z;
    b.at = where (x, z, b.depth);
    b.size = lim (0.575f - 0.0045f * (float) people.size(), 0.37f, 0.54f) * zoom * 9.2f / b.depth;
    std::sort (order.begin(), order.end(), [this] (int a, int c) { return people[(size_t) a].at.y < people[(size_t) c].at.y; });
    proc.moveSinger (held, x, z);
    repaint (crowd());
}
void Stage::mouseUp (const juce::MouseEvent&)
{
    held = -1;
    moved = false;
    arrange (true);
}
void Stage::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (const int h = proc.hasVoice() ? hit (e.position) : -1; h >= 0) proc.sendHome (h);
}
void Stage::menu (int h)
{
    juce::PopupMenu m;
    if (h >= 0) m.addItem (1, U ("Volver a su sitio"), ! std::isnan (proc.settingsNow().spot[(size_t) h].first));
    m.addItem (2, U ("Todos a su sitio"), proc.anyMoved());
    m.addSeparator();
    m.addItem (3, U ("Traer otra gente"), proc.hasVoice());
    m.addItem (4, U ("Volver a la gente anterior"), proc.people() > 1);
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(),
                     [safe = juce::Component::SafePointer<Stage> (this), h] (int r)
                     {
                         if (safe == nullptr) return;
                         auto& p = safe->proc;
                         if (r == 1) p.sendHome (h);
                         if (r == 2) p.sendHome (-1);
                         if (r == 3) p.otherPeople (1);
                         if (r == 4) p.otherPeople (-1);
                     });
}

//==============================================================================
double Strip::sampleAt (float x) const
{ return of == nullptr ? 0.0 : lim ((double) (x - 10) / juce::jmax (1, getWidth() - 20), 0.0, 1.0) * of->size(); }
float Strip::xOf (double s) const { return of == nullptr || of->size() == 0 ? 10.0f : 10.0f + (float) (s / of->size()) * (float) (getWidth() - 20); }
void Strip::tick()
{
    const auto v = proc.getVoice();
    if (v != of || width != getWidth())
    {
        of = v;
        width = getWidth();
        const int n = juce::jmax (1, width - 20);
        peaks.assign ((size_t) n, 0.0f);
        if (v != nullptr && v->size() > 0)
        {
            const auto& x = v->audio->front();
            const auto& y = v->audio->back();
            float mx = 1e-5f;
            for (int i = 0; i < n; ++i)
            {
                const size_t a = (size_t) ((double) i / n * (double) x.size()),
                             b = juce::jmin (x.size(), juce::jmax (a + 1, (size_t) ((double) (i + 1) / n * (double) x.size())));
                const size_t step = juce::jmax ((size_t) 1, (b - a) / 400);
                float p = 0;
                for (size_t k = a; k < b; k += step) p = juce::jmax (p, std::abs (x[k] + y[k]) * 0.5f);
                peaks[(size_t) i] = p;
                mx = juce::jmax (mx, p);
            }
            for (auto& p : peaks) p = std::pow (p / mx, 0.7f);
        }
        drawn[0] = drawn[1] = {};
        repaint();
    }
    const float h = proc.playPos.load() >= 0 && of != nullptr && proc.playPos.load() <= of->size() ? xOf (proc.playPos.load()) : -1.0f;
    const double a = proc.loopFrom.load(), b = proc.loopTo.load();
    const int st = proc.status.load();
    const float pr = proc.singing.load() || st == TopChoirProcessor::Listening ? proc.progress.load() : -1.0f;
    if (std::abs (h - head) > 0.4f || ! choir::same (a, loopA) || ! choir::same (b, loopB) || st != statusSeen ||
        std::abs (pr - progressSeen) > 0.02f)
    {
        head = h;
        loopA = a;
        loopB = b;
        statusSeen = st;
        progressSeen = pr;
        repaint();
    }
}
void Strip::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (col::night.withAlpha (0.66f));
    g.fillRoundedRectangle (r, 11);
    g.setColour (col::ink.withAlpha (0.14f));
    g.drawRoundedRectangle (r.reduced (0.5f), 11, 1);
    if (of == nullptr || of->size() == 0) return;
    if (loopA >= 0 && loopB > loopA)
    {
        g.setColour (col::amber.withAlpha (0.24f));
        g.fillRoundedRectangle (juce::Rectangle<float>::leftTopRightBottom (xOf (loopA), 3, xOf (loopB), r.getBottom() - 3), 5);
    }
    const float sc = juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (drawn[0].isNull() || std::abs (drawnScale - sc) > 0.01f)
    {
        drawnScale = sc;
        const float mid = r.getCentreY(), amp = r.getHeight() * 0.40f;
        juce::Path p;
        for (size_t i = 0; i < peaks.size(); i += 3)
        {
            float v = peaks[i];
            for (size_t k = 1; k < 3 && i + k < peaks.size(); ++k) v = juce::jmax (v, peaks[i + k]);
            const float h = juce::jmax (0.8f, v * amp);
            p.addRoundedRectangle (10.0f + (float) i, mid - h, 2.0f, h * 2, 1.0f);
        }
        for (int k = 0; k < 2; ++k)
        {
            auto t = soft (juce::jmax (1, juce::roundToInt (r.getWidth() * sc)), juce::jmax (1, juce::roundToInt (r.getHeight() * sc)));
            {
                juce::Graphics q (t);
                q.addTransform (juce::AffineTransform::scale (sc));
                q.setColour (k == 0 ? col::ink.withAlpha (0.62f) : col::coral);
                q.fillPath (p);
            }
            drawn[k] = juce::NativeImageType().convert (t);
        }
    }
    g.setOpacity (1.0f);
    const int cutAt = juce::jlimit (0, getWidth(), juce::roundToInt (head));
    for (int k = 0; k < 2; ++k)
    {
        juce::Graphics::ScopedSaveState st (g);
        if (g.reduceClipRegion (k == 0 ? getLocalBounds().withTrimmedLeft (cutAt) : getLocalBounds().withWidth (cutAt)))
            g.drawImageTransformed (drawn[k], juce::AffineTransform::scale (1.0f / sc));
    }
    if (head >= 0)
    {
        g.setColour (col::ink);
        g.fillRect (head - 0.75f, 3.0f, 1.5f, r.getHeight() - 6);
    }
    if (progressSeen >= 0)
    {
        g.setColour (col::foam);
        g.fillRoundedRectangle (10, r.getBottom() - 3.5f, (r.getWidth() - 20) * lim (progressSeen, 0.02f, 1.0f), 2.5f, 1.2f);
    }
}
void Strip::mouseDown (const juce::MouseEvent& e)
{
    down = e.position.x;
    drew = false;
}
void Strip::mouseDrag (const juce::MouseEvent& e)
{
    if (of == nullptr || (! drew && std::abs (e.position.x - down) < 6)) return;
    drew = true;
    proc.loopFrom.store (sampleAt (juce::jmin (down, e.position.x)));
    proc.loopTo.store (sampleAt (juce::jmax (down, e.position.x)));
    tick();
}
void Strip::mouseUp (const juce::MouseEvent& e)
{
    if (of == nullptr) return;
    if (! drew)
    {
        proc.loopFrom.store (-1);
        proc.loopTo.store (-1);
    }
    if (! proc.hostPlaying.load()) proc.startPreview (drew ? proc.loopFrom.load() : sampleAt (e.position.x));
}

//==============================================================================
PartRow::PartRow (TopChoirProcessor& p, Art& a, int k) : proc (p), art (a), part (k)
{
    proc.apvts.addParameterListener (TopChoirProcessor::partParam (part), this);
    proc.apvts.addParameterListener (TopChoirProcessor::levelParam (part), this);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}
PartRow::~PartRow()
{
    proc.apvts.removeParameterListener (TopChoirProcessor::partParam (part), this);
    proc.apvts.removeParameterListener (TopChoirProcessor::levelParam (part), this);
}
juce::Rectangle<float> PartRow::bar() const { return { 44, (float) getHeight() - 15, (float) getWidth() - 44 - 74, 4 }; }
juce::Rectangle<float> PartRow::grip() const { return { (float) getWidth() - 28, 0, 28, (float) getHeight() }; }
int PartRow::zoneAt (juce::Point<float> p) const
{
    const bool on = proc.value (TopChoirProcessor::partParam (part)) > 0.5f;
    if (on && proc.hasVoice() && grip().contains (p)) return 3;
    if (on && bar().expanded (8, 9).contains (p)) return 2;
    return 1;
}
void PartRow::paint (juce::Graphics& g)
{
    const bool on = proc.value (TopChoirProcessor::partParam (part)) > 0.5f;
    const auto c = colourOf (part);
    if (zone == 1 || zone == 3)
    {
        g.setColour (col::ink.withAlpha (0.07f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (0, 1), 9);
    }
    const float sc = juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const float w = 40, h = w * Art::polypH / Art::polypW;
    g.setOpacity (on ? 1.0f : 0.34f);
    g.drawImage (art.crown (part % 2, part, on ? 13 : 1, juce::roundToInt (w * sc), 0, false),
                 juce::Rectangle<float> (0, (float) getHeight() * 0.5f - h * 0.52f, w, h));
    g.setOpacity (1.0f);
    g.setColour (on ? col::ink : col::mist.withAlpha (0.75f));
    g.setFont (on ? art.strong (15.0f) : art.text (15.0f));
    g.drawText (U (choir::partInfo (part).name),
                juce::Rectangle<float> (44, on ? 4.0f : 0.0f, (float) getWidth() - 72, on ? 20.0f : (float) getHeight()),
                juce::Justification::centredLeft, false);
    if (! on) return;
    const auto& prm = *proc.apvts.getParameter (TopChoirProcessor::levelParam (part));
    const auto b = bar();
    const float v = prm.getValue(), x = b.getX() + b.getWidth() * v;
    g.setColour (col::night.withAlpha (0.8f));
    g.fillRoundedRectangle (b, 2);
    g.setColour (c.withAlpha (0.9f));
    g.fillRoundedRectangle (b.withWidth (juce::jmax (2.0f, x - b.getX())), 2);
    g.setColour (zone == 2 || held == 2 ? juce::Colours::white : c.brighter (0.4f));
    g.fillEllipse (juce::Rectangle<float> (11, 11).withCentre ({ x, b.getCentreY() }));
    g.setColour (col::mist);
    g.setFont (art.text (12.5f));
    g.drawText (signedText (prm.convertFrom0to1 (v), 1, ""), juce::Rectangle<float> (b.getRight() + 9, b.getY() - 7, 36, 18),
                juce::Justification::centredLeft, false);
    if (proc.hasVoice()) art.icon (g, IcGrip, grip().withSizeKeepingCentre (19, 19), zone == 3 ? c : col::mist.withAlpha (0.8f), 2.6f);
}
void PartRow::mouseMove (const juce::MouseEvent& e)
{
    const int z = zoneAt (e.position);
    if (z == zone) return;
    zone = z;
    setMouseCursor (z == 3   ? juce::MouseCursor::DraggingHandCursor
                    : z == 2 ? juce::MouseCursor::LeftRightResizeCursor
                             : juce::MouseCursor::PointingHandCursor);
    setTooltip (z == 3   ? U ("Arrástrala a tu programa: esta voz sola, en su sitio")
                : z == 2 ? U ("Volumen de esta voz. Doble clic: 0 dB")
                         : juce::String());
    if (z == 3) proc.prepareFiles();
    repaint();
}
void PartRow::mouseDown (const juce::MouseEvent& e)
{
    held = zoneAt (e.position);
    dragging = false;
    if (held == 2)
    {
        proc.apvts.getParameter (TopChoirProcessor::levelParam (part))->beginChangeGesture();
        mouseDrag (e);
    }
}
void PartRow::mouseDrag (const juce::MouseEvent& e)
{
    if (held == 2)
    {
        const auto b = bar();
        auto* p = proc.apvts.getParameter (TopChoirProcessor::levelParam (part));
        float v = lim ((e.position.x - b.getX()) / b.getWidth(), 0.0f, 1.0f);
        if (std::abs (v - 0.8f) < 0.03f) v = 0.8f; // 0 dB
        p->setValueNotifyingHost (v);
        repaint();
        return;
    }
    if (held != 3 || dragging || e.getDistanceFromDragStart() < 5) return;
    if (! proc.filesReady())
    {
        proc.prepareFiles(); // en cuanto este listo, el arrastre arranca
        return;
    }
    for (auto& f : proc.getFiles().parts)
        if (f.first == part && f.second.existsAsFile())
        {
            dragging = true;
            proc.keepFiles();
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.second.getFullPathName() }, false, this);
            return;
        }
}
void PartRow::mouseUp (const juce::MouseEvent& e)
{
    const int h = held;
    held = 0;
    if (h == 2) proc.apvts.getParameter (TopChoirProcessor::levelParam (part))->endChangeGesture();
    if (h == 1 && zoneAt (e.position) == 1 && contains (e.getPosition()))
    {
        const char* id = TopChoirProcessor::partParam (part);
        proc.setValue (id, proc.value (id) > 0.5f ? 0.0f : 1.0f);
    }
    repaint();
}
void PartRow::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (zoneAt (e.position) == 2) proc.setValue (TopChoirProcessor::levelParam (part), 0.0f);
}

//==============================================================================
void StyleRow::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0, 1.5f);
    if (on)
    {
        g.setGradientFill (juce::ColourGradient (col::coral.withAlpha (0.92f), r.getX(), 0, col::coral.withAlpha (0.55f), r.getRight(), 0, false));
        g.fillRoundedRectangle (r, 12);
    }
    else if (over)
    {
        g.setColour (col::ink.withAlpha (0.09f));
        g.fillRoundedRectangle (r, 12);
    }
    const float d = r.getHeight() + (on ? 6.0f : 2.0f);
    art.shell (g, juce::Rectangle<float> (d, d).withCentre ({ r.getX() + 30, r.getCentreY() }), style, on || over ? 1.0f : 0.82f);
    const auto& t = styleText[style];
    g.setColour (on ? col::wine : col::ink);
    g.setFont (art.title (17.0f));
    g.drawText (U (t.name), r.withTrimmedLeft (62).withHeight (r.getHeight() * 0.56f), juce::Justification::bottomLeft, false);
    g.setColour (on ? col::wine.withAlpha (0.9f) : col::mist);
    g.setFont (art.text (12.5f));
    g.drawText (U (t.say), r.withTrimmedLeft (62).withTrimmedTop (r.getHeight() * 0.56f), juce::Justification::topLeft, false);
}

//==============================================================================
void Tile::tick()
{
    const auto s = proc.getShow();
    const bool ready = proc.hasVoice() && s != nullptr && s->complete;
    const int now = (ready ? 1 : 0) + (proc.filesReady() ? 2 : 0) + (proc.exporting.load() ? 4 : 0);
    if (now == seen) return;
    seen = now;
    repaint();
}
void Tile::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool ready = (seen & 1) != 0;
    if (ready)
    {
        g.setGradientFill (
            juce::ColourGradient (juce::Colour (0xffff7a55), r.getX(), r.getY(), juce::Colour (0xffe8325e), r.getRight(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 16);
        g.setColour (juce::Colours::white.withAlpha (hover ? 0.55f : 0.25f));
        g.drawRoundedRectangle (r.reduced (1), 15, 1.6f);
    }
    else
    {
        g.setColour (col::night.withAlpha (0.45f));
        g.fillRoundedRectangle (r, 16);
        g.setColour (col::ink.withAlpha (0.16f));
        g.drawRoundedRectangle (r, 16, 1);
    }
    const float d = r.getHeight() * 0.80f;
    art.shell (g, juce::Rectangle<float> (d, d).withCentre ({ r.getX() + d * 0.48f, r.getCentreY() }), 7, ready ? 1.0f : 0.35f);
    const auto t = r.withTrimmedLeft (d * 0.95f);
    g.setColour (ready ? col::wine : col::mist.withAlpha (0.8f));
    g.setFont (art.title (21.0f));
    const float mid = r.getCentreY();
    g.drawText ("Arrastra", t.withY (mid - 44).withHeight (26), juce::Justification::centredLeft, false);
    g.drawText ("el coro", t.withY (mid - 19).withHeight (26), juce::Justification::centredLeft, false);
    g.setFont (art.text (13.0f));
    const auto a = ! ready           ? U ("Primero trae")
                   : (seen & 4) != 0 ? U ("Preparando")
                                     : U ("y suéltalo en"),
               b = ! ready           ? U ("una voz")
                   : (seen & 4) != 0 ? U ("el audio…")
                                     : U ("tu programa");
    g.drawText (a, t.withY (mid + 11).withHeight (16), juce::Justification::centredLeft, false);
    g.drawText (b, t.withY (mid + 26).withHeight (16), juce::Justification::centredLeft, false);
}
void Tile::mouseEnter (const juce::MouseEvent&)
{
    hover = true;
    proc.prepareFiles();
    repaint();
}
void Tile::mouseExit (const juce::MouseEvent&)
{
    hover = false;
    repaint();
}
void Tile::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 5 || ! proc.hasVoice()) return;
    if (! proc.filesReady())
    {
        proc.prepareFiles();
        return;
    }
    const auto f = proc.getFiles().mix;
    if (! f.existsAsFile()) return;
    dragging = true;
    proc.keepFiles();
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

//==============================================================================
TopChoirEditor::TopChoirEditor (TopChoirProcessor& p) :
    AudioProcessorEditor (&p), proc (p), look (art), stage (p, art), strip (p, art), transfer (art, "Transferir", Btn::Coral, IcIn),
    import (art, "Importar", Btn::Glass), play (art, "", Btn::Glass, IcPlay), withSong (art, U ("Con la canción"), Btn::Glass, IcLink),
    voiceB (art, "Tu voz", Btn::Glass, IcVoice), exportB (art, "Exportar", Btn::Glass, IcExport), menuB (art, "", Btn::Glass, IcMenu),
    dice (art, "Otra gente", Btn::Glass, IcDice), home (art, "Ordenar", Btn::Glass, IcHome), tile (p, art)
{
    setLookAndFeel (&look);
    setOpaque (true);
    setWantsKeyboardFocus (true);
    for (auto* c : std::initializer_list<juce::Component*>{ &stage, &header, &left, &right, &strip, &transfer, &import, &play, &withSong, &voiceB,
                                                            &exportB, &menuB, &dice, &home, &keyBox, &scaleBox, &hallBox, &micBox, &tile })
        addAndMakeVisible (c);
    header.draw = [this] (juce::Graphics& g)
    {
        const auto r = header.getLocalBounds();
        g.setGradientFill (juce::ColourGradient (col::abyss.withAlpha (0.92f), 0, 0, col::abyss.withAlpha (0.55f), 0, (float) r.getHeight(), false));
        g.fillRect (r);
        g.setColour (col::ink);
        g.setFont (art.title (31.0f));
        g.drawText ("Top Choir", 18, 6, 220, 36, juce::Justification::centredLeft, false);
        g.setFont (art.text (12.0f));
        g.setColour (col::mist);
        g.drawText ("AnalogHM, Dj Pava Hm Music", 22, 39, 220, 14, juce::Justification::centredLeft, false);
        art.abalone (g, r.withTop (r.getBottom() - 2));
    };
    auto glass = [this] (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t)
    {
        const auto f = r.toFloat().reduced (0.5f);
        g.setGradientFill (juce::ColourGradient (col::glass.withAlpha (0.84f), 0, f.getY(), col::glass.withAlpha (0.70f), 0, f.getBottom(), false));
        g.fillRoundedRectangle (f, 16);
        g.setColour (col::foam.withAlpha (0.20f));
        g.drawRoundedRectangle (f, 16, 1);
        g.setColour (col::ink);
        g.setFont (art.title (18.0f));
        g.drawText (t, r.withTrimmedLeft (16).withHeight (36), juce::Justification::centredLeft, false);
    };
    left.draw = [this, glass] (juce::Graphics& g) { glass (g, left.getLocalBounds(), "Voces"); };
    right.draw = [this, glass] (juce::Graphics& g) { glass (g, right.getLocalBounds(), "Estilo"); };

    for (int i = 0; i < numParts; ++i) addAndMakeVisible (parts.add (new PartRow (p, art, i)));
    for (int k : styleOrder)
    {
        auto* s = styles.add (new StyleRow (art, k));
        s->pick = [this] (int v) { pickStyle (v); };
        addAndMakeVisible (s);
    }
    auto knob = [this] (const char* id, const char* name, bool bi, std::function<juce::String (float)> show, const char* tip,
                        std::function<float (const choir::Style&)> home_)
    {
        auto* k = knobs.add (new Knob (art, proc, id, U (name), bi, std::move (show)));
        k->setTooltip (U (tip));
        if (home_) k->home = [this, home_] { return home_ (choir::styles()[(size_t) (int) proc.value ("model")]); };
        addAndMakeVisible (k);
    };
    using S = choir::Style;
    knob (
        "singers", "Cantantes", false, [] (float v) { return juce::String (juce::roundToInt (v)); },
        "Cuántas personas cantan. Se reparten entre las voces encendidas.", [] (const S& s) { return (float) s.singers; });
    knob ("loose", "Soltura", false, pct, "Qué tan sueltos van: entradas, afinación y resbalones. Poco = pegados, mucho = una multitud.",
          [] (const S& s) { return s.loose * 100; });
    knob (
        "gender", "Quién canta", true,
        [] (float v)
        {
            return std::abs (v) < 2 ? juce::String ("Mixto")
                                    : (v < 0 ? U ("Hombres +") : U ("Mujeres +")) + juce::String (juce::roundToInt (std::abs (v)));
        },
        "Hacia la izquierda, más hombres. Hacia la derecha, más mujeres.", [] (const S& s) { return s.gender * 100; });
    knob ("effort", "Fuerza", false, pct, "De un susurro a gritarlo con el alma.", [] (const S& s) { return s.effort * 100; });
    knob ("vibrato", "Vibrato", false, pct, "Cada quien tiene el suyo: distinta velocidad y distinto momento.",
          [] (const S& s) { return s.vibrato * 100; });
    knob ("tune", U ("Afinación").toRawUTF8(), false, pct, "Cuánto se acerca el coro a la nota exacta de la escala, aunque tu voz no esté afinada.",
          [] (const S& s) { return s.tune * 100; });
    knob ("room", "Sala", false, pct, "Cuánto se oye el lugar donde cantan.", [] (const S& s) { return s.room * 100; });
    knob ("width", "Ancho", false, pct, "Qué tan abierto suena. 0 % es mono.", [] (const S&) { return 100.0f; });
    knob (
        "bright", "Brillo", true, [] (float v) { return signedText (v, 0, ""); }, "Más oscuro o más brillante.",
        [] (const S& s) { return s.bright * 100; });
    knob ("lead", "Tu voz", false, dbText, "Volumen de tu voz original.", [] (const S&) { return 0.0f; });
    knob ("choir", "Coro", false, dbText, "Volumen del coro. A 0 dB suena tan fuerte como tu voz.", [] (const S&) { return 0.0f; });

    keyBox.addItemList ({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    scaleBox.addItemList ({ U ("Cromática"), "Mayor", "Menor" }, 1);
    int k = 1;
    for (auto* n : { "Estudio", "Salón", "Teatro", "Templo", "Estadio" }) hallBox.addItem (U (n), k++);
    k = 1;
    for (auto* n : { "Tubo clásico", "Condensador", "De cinta", "Dinámico", "Válvula vieja" }) micBox.addItem (U (n), k++);
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    keyAtt = std::make_unique<CA> (p.apvts, "key", keyBox);
    scaleAtt = std::make_unique<CA> (p.apvts, "scale", scaleBox);
    hallAtt = std::make_unique<CA> (p.apvts, "hall", hallBox);
    micAtt = std::make_unique<CA> (p.apvts, "mic", micBox);
    keyBox.onChange = scaleBox.onChange = [this] { proc.keyTouched(); };
    voiceB.setClickingTogglesState (true);
    voiceAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "lead_on", voiceB);
    for (auto* b : { &keyBox, &scaleBox, &hallBox, &micBox }) b->setWantsKeyboardFocus (false);

    transfer.setTooltip (U ("Pulsa y dale play a la pista de la voz. Se detiene sola cuando paras la canción. Si transfieres otra parte, se suma."));
    import.setTooltip (U ("Abrir un archivo de audio con la voz (WAV, AIFF, FLAC, MP3, OGG)"));
    play.setTooltip (U ("Escuchar aquí, con el DAW parado (barra espaciadora)"));
    withSong.setTooltip (U ("El coro suena en su sitio cuando le das play a la canción. Con un archivo importado, se coloca donde esté el cursor."));
    voiceB.setTooltip (U ("Oír tu voz junto con el coro, o el coro solo"));
    dice.setTooltip (U ("Cambia a todos por otras personas"));
    home.setTooltip (U ("Los que moviste vuelven a su sitio"));
    keyBox.setTooltip (U ("Tono de la canción. Se detecta con tu voz; de él salen las terceras y las quintas."));
    scaleBox.setTooltip (keyBox.getTooltip());
    hallBox.setTooltip (U ("El lugar donde cantan"));
    micBox.setTooltip (U ("Micrófono con el que se graba al coro"));
    tile.setTooltip (U ("El coro completo en WAV de 24 bits. Para llevar una sola voz, usa los puntitos de la lista de la izquierda."));
    strip.setTooltip (U ("Clic: escuchar desde aquí. Arrastra para repetir una parte."));
    transfer.onClick = [this] { proc.setTransfer (! proc.isTransferring()); };
    import.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> (U ("Elige la voz"), juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                       "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& f)
                              {
                                  if (f.getResult().existsAsFile()) proc.importFile (f.getResult());
                              });
    };
    play.onClick = [this] { playStop(); };
    withSong.onClick = [this] { proc.setFollow (! proc.follow.load()); };
    exportB.onClick = [this] { exportMenu(); };
    menuB.onClick = [this] { mainMenu(); };
    dice.onClick = [this] { proc.otherPeople (1); };
    home.onClick = [this] { proc.sendHome (-1); };
    lastNotice = proc.noticeCount.load();
    setResizable (true, true);
    setResizeLimits (1120, 680, 2400, 1500);
    setSize (juce::jlimit (1120, 2400, proc.viewW), juce::jlimit (680, 1500, proc.viewH));
    startTimerHz (30);
    step (0.03f);
}
TopChoirEditor::~TopChoirEditor()
{
    stopTimer();
    if (proc.previewing.load()) proc.stopPreview();
    setLookAndFeel (nullptr);
}

void TopChoirEditor::resized()
{
    const int W = getWidth(), H = getHeight(), stageH = H - consoleH;
    proc.viewW = W;
    proc.viewH = H;
    header.setBounds (0, 0, W, topH);
    // --- cabecera
    int x = W < 1200 ? 206 : 236;
    auto put = [&] (juce::Component& c, int w, int gap = 8)
    {
        c.setBounds (x, 14, w, 33);
        x += w + gap;
    };
    put (transfer, 116);
    put (import, 86, 16);
    put (play, 44);
    put (withSong, 140);
    put (voiceB, 94, 16);
    put (keyBox, 64, 6);
    put (scaleBox, 108);
    menuB.setBounds (W - 14 - 42, 14, 42, 33);
    exportB.setBounds (menuB.getX() - 8 - 106, 14, 106, 33);
    // --- paneles
    const int rowH = lim ((stageH - topH - 24 - 40 - 14) / 7, 38, 46), lh = 38 + rowH * 7 + 8;
    left.setBounds (14, topH + 12, 214, lh);
    for (int i = 0; i < parts.size(); ++i) parts[i]->setBounds (24, topH + 12 + 38 + i * rowH, 196, rowH);
    const int sr = lim ((stageH - topH - 24 - 40 - 8) / 8, 46, 60), rh = 38 + sr * 8 + 8;
    right.setBounds (W - 14 - 214, topH + 12, 214, rh);
    for (int i = 0; i < styles.size(); ++i) styles[i]->setBounds (W - 14 - 214 + 7, topH + 12 + 38 + i * sr, 200, sr);
    stage.leftEdge = 236;
    stage.rightEdge = W - 236;
    stage.setBounds (0, 0, W, stageH);
    strip.setBounds (244, stageH - 46, W - 488, 36);
    noteArea = { 260, topH + 10, W - 520, 34 };
    // --- consola
    const auto con = consoleArea();
    const int tileW = 224, kw = lim ((W - 28 - tileW - 60) / 11, 68, 104), kh = 118, y = con.getY() + 12;
    int kx = 18;
    for (int i = 0; i < knobs.size(); ++i)
    {
        if (i == 6 || i == 9) kx += 18; // la gente, el lugar, la mezcla
        knobs[i]->setBounds (kx, y, kw, kh);
        kx += kw;
    }
    tile.setBounds (W - 14 - tileW, con.getY() + 16, tileW, consoleH - 32);
    const int by = con.getY() + 12 + kh + 3;
    dice.setBounds (24, by, 108, 27);
    home.setBounds (138, by, 92, 27);
    lineArea = { 240, by, knobs[5]->getRight() - 240, 27 };
    hallBox.setBounds (knobs[6]->getX() + 6, by, kw + kw / 2 - 10, 27);
    micBox.setBounds (hallBox.getRight() + 8, by, knobs[8]->getRight() - hallBox.getRight() - 14, 27);
    stage.tick (0);
}

void TopChoirEditor::paint (juce::Graphics& g)
{
    const auto con = consoleArea();
    if (! g.getClipBounds().intersects (con)) return;
    g.setGradientFill (
        juce::ColourGradient (juce::Colour (0xff07293a), 0, (float) con.getY(), juce::Colour (0xff020c14), 0, (float) con.getBottom(), false));
    g.fillRect (con);
    // el fondo del mar sigue debajo del cristal
    g.saveState();
    g.reduceClipRegion (con);
    const float s = (float) getWidth() / (float) art.reef.getWidth();
    g.setOpacity (0.20f);
    g.drawImageTransformed (art.reef, juce::AffineTransform::scale (s * 1.1f).translated (
                                          -0.05f * (float) getWidth(), (float) con.getBottom() - (float) art.reef.getHeight() * s * 1.1f));
    g.restoreState();
    g.setOpacity (1.0f);
    art.abalone (g, con.withHeight (3));
    g.setColour (col::ink.withAlpha (0.12f));
    for (int i : { 6, 9 }) g.fillRect ((float) knobs[i]->getX() - 9.5f, (float) con.getY() + 20, 1.0f, (float) consoleH - 40);
    g.setColour (col::mist);
    g.setFont (art.text (13.5f));
    g.drawText (line, lineArea, juce::Justification::centredLeft, true);
}
void TopChoirEditor::paintOverChildren (juce::Graphics& g)
{
    if (toastLeft <= 0 || toast.isEmpty()) return;
    const auto f = art.text (15.0f);
    const float w = juce::jmin ((float) noteArea.getWidth(), widthOfText (f, toast) + 34), a = lim (toastLeft * 2.5f, 0.0f, 1.0f);
    const auto r = juce::Rectangle<float> (w, 32).withCentre (noteArea.getCentre().toFloat());
    g.setColour (col::ink.withAlpha (0.95f * a));
    g.fillRoundedRectangle (r, 16);
    g.setColour (col::night.withAlpha (a));
    g.setFont (f);
    g.drawText (toast, r, juce::Justification::centred, true);
}

void TopChoirEditor::timerCallback()
{
    const auto t = juce::Time::getMillisecondCounter();
    const float dt = lastTick == 0 ? 0.033f : lim ((float) (t - lastTick) * 0.001f, 0.005f, 0.2f);
    lastTick = t;
    if (isShowing()) step (dt);
}
void TopChoirEditor::step (float dt)
{
    stage.tick (dt);
    strip.tick();
    tile.tick();
    const bool voice = proc.hasVoice(), rec = proc.isTransferring();
    const int st = proc.status.load();
    if (st != lastStatus)
    {
        lastStatus = st;
        transfer.setButtonText (rec ? "Terminar" : "Transferir");
        transfer.kind = rec || ! voice ? Btn::Coral : Btn::Glass; // cuando ya hay coro, lo importante es llevarselo
        transfer.repaint();
    }
    for (auto* b : { &play, &withSong, &dice, &exportB }) b->setEnabled (voice && ! rec);
    strip.setVisible (voice);
    home.setEnabled (voice && proc.anyMoved());
    const bool on = proc.previewing.load();
    if (play.getToggleState() != on)
    {
        play.setToggleState (on, juce::dontSendNotification);
        play.ic = on ? IcStop : IcPlay;
        play.repaint();
    }
    withSong.setToggleState (voice && proc.follow.load(), juce::dontSendNotification);
    const int style = (int) proc.value ("model");
    if (style != lastStyle)
    {
        lastStyle = style;
        for (auto* s : styles)
        {
            s->on = s->style == style;
            s->repaint();
        }
    }
    busyFor = proc.singing.load() ? busyFor + dt : 0;
    const int n = stage.count(), w = stage.women();
    juce::String l;
    if (n == 0)
        l = U ("Enciende al menos una voz");
    else if (busyFor > 0.35f)
        l = U ("Cantando… ") + juce::String (juce::roundToInt (proc.progress.load() * 100)) + " %";
    else
    {
        l = juce::String (n - w) + (n - w == 1 ? " hombre y " : " hombres y ") + juce::String (w) + (w == 1 ? " mujer" : " mujeres") + ".";
        const auto more = l + U (" Arrástralos para moverlos.");
        if (widthOfText (art.text (14), more) < (float) lineArea.getWidth() - 4) l = more;
    }
    if (l != line)
    {
        line = l;
        repaint (lineArea);
    }
    if (proc.noticeCount.load() != lastNotice)
    {
        lastNotice = proc.noticeCount.load();
        toast = proc.notice;
        toastLeft = 7.0f;
        repaint (noteArea);
    }
    if (toastLeft > 0)
    {
        toastLeft -= dt;
        if (toastLeft < 0.45f) repaint (noteArea);
    }
}

void TopChoirEditor::playStop()
{
    if (! proc.hasVoice() || proc.hostPlaying.load()) return;
    if (proc.previewing.load())
    {
        proc.stopPreview();
        return;
    }
    const double lf = proc.loopFrom.load(), at = proc.playPos.load();
    const auto v = proc.getVoice();
    double from = lf >= 0 ? lf : at >= 0 && at < v->size() - v->rate * 0.3 ? at : 0.0;
    if (const auto s = proc.getShow(); from <= 0 && s != nullptr && s->lead != nullptr && ! s->lead->pieces.empty())
        from = juce::jmax (0, s->lead->pieces.front().a * s->lead->hop - (int) (0.2 * v->rate));
    proc.startPreview (from);
}
bool TopChoirEditor::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::spaceKey && ! proc.hostPlaying.load())
    {
        playStop();
        return true;
    }
    return false;
}
void TopChoirEditor::filesDropped (const juce::StringArray& f, int, int)
{
    stage.dropping = false;
    if (! f.isEmpty()) proc.importFile (juce::File (f[0]));
}
void TopChoirEditor::pickStyle (int s) { proc.applyStyle (s); }

void TopChoirEditor::exportMenu()
{
    proc.prepareFiles();
    juce::PopupMenu m;
    m.addItem (1, U ("El coro completo…"));
    m.addItem (2, U ("Cada voz en su archivo…"));
    m.addItem (3, U ("Cada cantante en su archivo (en mono, sin sala)…"));
    m.addSeparator();
    m.addItem (4, U ("Que empiecen en el compás 1 de la canción"), proc.follow.load(), proc.alignToSong && proc.follow.load());
    m.addItem (5, U ("Abrir la carpeta Top Choir"));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (exportB),
                     [safe = juce::Component::SafePointer<TopChoirEditor> (this)] (int r)
                     {
                         if (safe == nullptr || r == 0) return;
                         if (r <= 3) safe->saveTo (r);
                         if (r == 4)
                         {
                             safe->proc.alignToSong = ! safe->proc.alignToSong;
                             safe->proc.otherPeople (0); // los archivos preparados ya no sirven
                         }
                         if (r == 5) TopChoirProcessor::exportFolder().revealToUser();
                     });
}
void TopChoirEditor::saveTo (int what)
{
    const auto base = proc.fileBase();
    const auto home_ = TopChoirProcessor::exportFolder();
    if (what == 1)
    {
        chooser = std::make_unique<juce::FileChooser> (U ("Guardar el coro"), home_.getChildFile (base + ".wav"), "*.wav");
        chooser->launchAsync (
            juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
            [this] (const juce::FileChooser& c)
            {
                const auto f = c.getResult();
                if (f == juce::File()) return;
                const auto tmp = proc.writeFiles (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Top Choir"), "coro");
                const bool ok = tmp.mix.existsAsFile() && tmp.mix.copyFileTo (f.withFileExtension ("wav"));
                tmp.mix.deleteFile();
                for (auto& q : tmp.parts) q.second.deleteFile();
                toast = ok ? U ("Guardado: ") + f.getFileNameWithoutExtension() + ".wav" : U ("No pude guardar en esa carpeta.");
                toastLeft = 5;
                repaint (noteArea);
            });
        return;
    }
    chooser = std::make_unique<juce::FileChooser> (
        what == 2 ? U ("¿En qué carpeta guardo las voces?") : U ("¿En qué carpeta guardo a los cantantes?"), home_);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this, what, base] (const juce::FileChooser& c)
                          {
                              const auto d = c.getResult();
                              if (! d.isDirectory()) return;
                              const juce::MouseCursor::StandardCursorType wait = juce::MouseCursor::WaitCursor;
                              setMouseCursor (wait);
                              const int n = what == 2 ? (int) proc.writeFiles (d, base).parts.size() : (int) proc.writeSingers (d, base).size();
                              setMouseCursor (juce::MouseCursor::NormalCursor);
                              toast = n > 0 ? U ("Guardé ") + juce::String (n) + (n == 1 ? " archivo en " : " archivos en ") + d.getFileName()
                                            : U ("No pude guardar en esa carpeta.");
                              toastLeft = 5;
                              repaint (noteArea);
                          });
}
void TopChoirEditor::mainMenu()
{
    juce::PopupMenu m, z;
    static const int sizes[]{ 90, 100, 115, 130, 150, 175 };
    for (int s : sizes) z.addItem (100 + s, juce::String (s) + " %", true, std::abs (getWidth() - 1280 * s / 100) < 8);
    m.addSubMenu (U ("Tamaño de la ventana"), z);
    m.addItem (1, U ("Usar el tono de mi voz"), proc.hasVoice(), proc.hasVoice() && proc.keyIsAuto());
    m.addItem (2, U ("Estéreo"), true, proc.value ("stereo") > 0.5f);
    m.addSeparator();
    m.addItem (3, U ("Volver a la gente anterior"), proc.people() > 1);
    m.addItem (4, U ("Quitar la voz"), proc.hasVoice());
    m.addSeparator();
    m.addItem (9, U ("Top Choir 2.0, AnalogHM"), false);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (menuB),
                     [safe = juce::Component::SafePointer<TopChoirEditor> (this)] (int r)
                     {
                         if (safe == nullptr || r == 0) return;
                         auto& p = safe->proc;
                         if (r == 1) p.useVoiceKey();
                         if (r == 2) p.setValue ("stereo", p.value ("stereo") > 0.5f ? 0.0f : 1.0f);
                         if (r == 3) p.otherPeople (-1);
                         if (r == 4) p.clearVoice();
                         if (r > 100) safe->setSize (1280 * (r - 100) / 100, 800 * (r - 100) / 100);
                     });
}
