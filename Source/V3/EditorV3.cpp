#include "EditorV3.h"
#include <array>

// TOP VOCAL GALAXY (V3): cuatro modulos como cuerpos celestes sobre una nebulosa.
// Cada modulo es un astro que reacciona a la voz; sus modos son lunas en orbita.
namespace tvc3
{
using APVTS = juce::AudioProcessorValueTreeState;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static constexpr float kPi = juce::MathConstants<float>::pi, k2Pi = juce::MathConstants<float>::twoPi, kHalfPi = juce::MathConstants<float>::halfPi;

namespace C
{
    const juce::Colour bg { 0xff04050d }, deep { 0xff0a0d24 }, glassEdge { 0xff2c3266 }, lens { 0xff03040b },
                       text { 0xffe9ecff }, dim { 0xff8f97c4 }, faint { 0xff4b5180 }, off { 0xff1a1e3e },
                       dyn { 0xffffa23a }, tone { 0xff4cf0a0 }, space { 0xff8b93ff }, sfx { 0xffff3f8e }, warn { 0xffff5a4a };
}
static juce::Font sans (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
static juce::Font spaced (float h, float k = 0.18f, bool bold = true) { auto f = sans (h, bold); f.setExtraKerningFactor (k); return f; }

//==============================================================================
// Ruido para la nebulosa (procedural, sin imagenes externas)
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
    for (int o = 0; o < 5; ++o) { sum += amp * vnoise (x, y, s + o * 17); x = x * 2.03f + 1.7f; y = y * 2.03f + 9.2f; amp *= 0.5f; }
    return sum;
}
static float sq (float v) { return v * v; }

// Cielo: nebulosa violeta / magenta arriba, azul turquesa abajo, una banda de via lactea y estrellas
static juce::Image makeSky (int W, int H)
{
    const int w = W / 4, h = H / 4;
    juce::Image neb (juce::Image::RGB, w, h, true);
    {
        juce::Image::BitmapData bd (neb, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const float u = (float) x / (float) w, v = (float) y / (float) h;
                const float q = fbm (u * 3.2f, v * 2.2f, 3);
                const float n = fbm (u * 3.2f + 1.8f * q, v * 2.2f + 1.8f * q, 11);
                const float n2 = fbm (u * 5.0f + 7.0f, v * 4.0f + 2.0f * q, 29);
                const float m1 = std::exp (-(sq (u - 0.22f) / 0.10f + sq (v - 0.28f) / 0.14f));
                const float m2 = std::exp (-(sq (u - 0.82f) / 0.10f + sq (v - 0.78f) / 0.12f));
                const float band = std::exp (-sq ((v - 0.12f) - u * 0.72f) / 0.018f);
                const float d1 = juce::jlimit (0.0f, 1.0f, (n - 0.36f) * 2.4f) * (m1 + 0.45f * band);
                const float d2 = juce::jlimit (0.0f, 1.0f, (n2 - 0.40f) * 2.6f) * (m2 + 0.25f * band);
                const float mixM = juce::jlimit (0.0f, 1.0f, (n2 - 0.30f) * 2.0f);
                const float k = 0.62f;
                const float r = 4 + k * (d1 * (110 + 120 * mixM) + d2 * 18);
                const float g = 5 + k * (d1 * (36 + 14 * mixM) + d2 * 125);
                const float b = 14 + k * (d1 * (220 - 70 * mixM) + d2 * 175);
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r), (juce::uint8) juce::jmin (255.0f, g), (juce::uint8) juce::jmin (255.0f, b)));
            }
    }
    juce::Image img (juce::Image::RGB, W, H, true);
    juce::Graphics g (img);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
    juce::Random rnd (20261209);
    for (int i = 0; i < 1700; ++i)
    {
        float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
        if (i < 650) { const float u = rnd.nextFloat(); x = u * (float) W; y = (0.12f + u * 0.72f + (rnd.nextFloat() - 0.5f) * 0.16f) * (float) H; }
        const float m = std::pow (rnd.nextFloat(), 3.0f), s = 0.5f + m * 1.5f, tint = rnd.nextFloat();
        const auto c = tint < 0.15f ? juce::Colour (0xffffd9b0) : tint < 0.45f ? juce::Colour (0xffbcd0ff) : juce::Colours::white;
        g.setColour (c.withAlpha (0.22f + 0.78f * m)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    for (int i = 0; i < 28; ++i)
    {
        const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H, r = 2.0f + rnd.nextFloat() * 3.0f;
        const auto c = rnd.nextBool() ? juce::Colour (0xffc9d6ff) : juce::Colour (0xffffe2c4);
        g.setGradientFill (juce::ColourGradient (c.withAlpha (0.45f), x, y, c.withAlpha (0.0f), x + r * 4, y, true));
        g.fillEllipse (x - r * 4, y - r * 4, r * 8, r * 8);
        if (i < 8)
        {
            g.setColour (c.withAlpha (0.35f));
            g.drawLine (x - r * 6, y, x + r * 6, y, 0.8f); g.drawLine (x, y - r * 6, x, y + r * 6, 0.8f);
        }
        g.setColour (juce::Colours::white); g.fillEllipse (x - 1.2f, y - 1.2f, 2.4f, 2.4f);
    }
    return img;
}

//==============================================================================
static void glow (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col, float a)
{
    if (a <= 0.001f || r <= 0.5f) return;
    g.setGradientFill (juce::ColourGradient (col.withAlpha (juce::jlimit (0.0f, 1.0f, a)), c.x, c.y, col.withAlpha (0.0f), c.x + r, c.y, true));
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
}
// panel de cristal: deja ver la nebulosa un poco
static void glass (juce::Graphics& g, juce::Rectangle<float> r, float rad = 16.0f, float alpha = 0.70f)
{
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0, 4), rad);
    g.setGradientFill (juce::ColourGradient (C::deep.brighter (0.25f).withAlpha (alpha), r.getX(), r.getY(), C::deep.withAlpha (juce::jmin (1.0f, alpha + 0.12f)), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0x77b4bcff), r.getX(), r.getY(), juce::Colour (0x14b4bcff), r.getRight(), r.getBottom(), false));
    g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
}
static void lensBox (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (C::lens.withAlpha (0.86f)); g.fillRoundedRectangle (r, 9.0f);
    g.setColour (C::glassEdge.withAlpha (0.7f)); g.drawRoundedRectangle (r.reduced (0.5f), 9.0f, 1.0f);
}

//==============================================================================
// Astros: cada modulo es uno distinto
static void shadeSphere (juce::Graphics& g, juce::Point<float> c, float r, float amt = 0.82f)
{
    juce::ColourGradient sh (juce::Colours::transparentBlack, c.x - r * 0.45f, c.y - r * 0.5f, juce::Colours::black.withAlpha (amt), c.x + r * 1.45f, c.y - r * 0.5f, true);
    sh.addColour (0.42, juce::Colours::transparentBlack);
    g.setGradientFill (sh); g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    juce::Path rim; rim.addCentredArc (c.x, c.y, r - 0.8f, r - 0.8f, 0, -1.9f, 0.25f, true);
    g.setColour (juce::Colours::white.withAlpha (0.35f)); g.strokePath (rim, juce::PathStrokeType (1.0f));
}
// DYNAMICS: una estrella; la corona crece con la compresion
static void drawSun (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col, float t, float e)
{
    glow (g, c, r * (2.3f + 1.2f * e), col, 0.30f + 0.35f * e);
    for (int i = 0; i < 64; ++i)
    {
        const float a = (float) i * k2Pi / 64.0f + t * 0.05f;
        const float n = vnoise ((float) i * 0.7f, t * 0.7f, 5);
        const float len = r * (0.12f + 0.32f * n + 0.45f * e * n);
        const float x0 = c.x + std::sin (a) * r * 0.9f, y0 = c.y - std::cos (a) * r * 0.9f;
        const float x1 = c.x + std::sin (a) * (r + len), y1 = c.y - std::cos (a) * (r + len);
        g.setGradientFill (juce::ColourGradient (col.brighter (0.5f).withAlpha (0.55f), x0, y0, col.withAlpha (0.0f), x1, y1, false));
        g.drawLine (x0, y0, x1, y1, 2.0f);
    }
    juce::ColourGradient body (juce::Colour (0xfffffbe8), c.x - r * 0.2f, c.y - r * 0.25f, col.darker (0.4f), c.x + r, c.y, true);
    body.addColour (0.35, juce::Colour (0xffffe39a)); body.addColour (0.72, col);
    g.setGradientFill (body); g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    juce::Graphics::ScopedSaveState ss (g);
    juce::Path clip; clip.addEllipse (c.x - r, c.y - r, 2 * r, 2 * r); g.reduceClipRegion (clip);
    for (int i = 0; i < 46; ++i)
    {
        const float u = hashf (i, 1, 9) * 2 - 1, v = hashf (i, 2, 9) * 2 - 1;
        if (u * u + v * v > 1) continue;
        const float fl = 0.5f + 0.5f * std::sin (t * (1.0f + hashf (i, 3, 9) * 2.0f) + (float) i);
        g.setColour (juce::Colours::white.withAlpha (0.12f * fl)); g.fillEllipse (c.x + u * r - 2.5f, c.y + v * r - 2.5f, 5, 5);
    }
}
// TONE: gigante gaseoso con bandas que giran y aurora en el polo
static void drawGiant (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col, float t, float e)
{
    glow (g, c, r * 2.0f, col, 0.20f + 0.30f * e);
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path sph; sph.addEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
        g.reduceClipRegion (sph);
        g.setColour (col.darker (0.7f)); g.fillPath (sph);
        const int nb = 9;
        for (int k = 0; k < nb; ++k)
        {
            const float y0 = c.y - r + 2 * r * (float) k / nb, hgt = 2 * r / nb;
            const float sh = hashf (k, 0, 41);
            const auto bc = sh < 0.33f ? col.brighter (0.35f) : sh < 0.66f ? col.withRotatedHue (0.05f) : col.darker (0.3f);
            juce::Path band; band.startNewSubPath (c.x - r, y0);
            for (int i = 0; i <= 24; ++i) band.lineTo (c.x - r + 2 * r * (float) i / 24, y0 + 1.6f * std::sin ((float) i * 0.7f + t * 0.9f + (float) k));
            for (int i = 24; i >= 0; --i) band.lineTo (c.x - r + 2 * r * (float) i / 24, y0 + hgt + 1.6f * std::sin ((float) i * 0.7f + t * 0.9f + (float) k + 1.3f));
            band.closeSubPath();
            g.setColour (bc.withAlpha (0.6f)); g.fillPath (band);
        }
        const float sx = std::fmod (t * 7.0f, r * 3.2f) - r * 1.6f;
        g.setColour (col.brighter (0.7f).withAlpha (0.7f)); g.fillEllipse (c.x + sx - r * 0.22f, c.y + r * 0.22f, r * 0.44f, r * 0.2f);
        shadeSphere (g, c, r);
    }
    juce::Path aur; aur.addCentredArc (c.x, c.y - r * 0.82f, r * 0.55f, r * 0.17f, 0, -1.3f, 1.3f, true);
    g.setColour (juce::Colour (0xff9dffd0).withAlpha (0.25f + 0.6f * e)); g.strokePath (aur, juce::PathStrokeType (2.2f));
    g.setColour (juce::Colour (0xff9dffd0).withAlpha (0.10f + 0.25f * e)); g.strokePath (aur, juce::PathStrokeType (6.0f));
}
// SFX: pulsar con disco y dos chorros de luz que crecen con la cantidad
static void drawPulsar (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col, float t, float e)
{
    glow (g, c, r * (2.0f + 0.8f * e), col, 0.25f + 0.4f * e);
    auto disc = [&] (bool front)
    {
        for (int k = 0; k < 5; ++k)
        {
            const float rx = r * (1.15f + 0.17f * (float) k), ry = rx * 0.26f;
            juce::Path p; p.addCentredArc (c.x, c.y, rx, ry, -0.25f, front ? kHalfPi : -kHalfPi, front ? kHalfPi + kPi : kHalfPi, true);
            g.setColour (col.brighter (0.4f).withAlpha ((0.42f - 0.06f * (float) k) * (0.55f + 0.45f * e)));
            g.strokePath (p, juce::PathStrokeType (1.6f));
        }
    };
    disc (false);
    const float ja = 0.45f + 0.25f * std::sin (t * 0.5f);
    for (int s = 0; s < 2; ++s)
    {
        const float a = ja + (s ? kPi : 0.0f), len = r * (1.3f + 2.2f * e), wb = r * 0.20f;
        const juce::Point<float> dir (std::sin (a), -std::cos (a)), perp (-dir.y, dir.x);
        juce::Path beam; beam.startNewSubPath (c + perp * wb); beam.lineTo (c + dir * len); beam.lineTo (c - perp * wb); beam.closeSubPath();
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.75f), c.x, c.y, col.withAlpha (0.0f), (c + dir * len).x, (c + dir * len).y, false));
        g.fillPath (beam);
    }
    const float rb = r * 0.70f;
    juce::ColourGradient body (juce::Colours::white, c.x - rb * 0.2f, c.y - rb * 0.25f, col.darker (0.5f), c.x + rb, c.y, true);
    body.addColour (0.45, col.brighter (0.4f));
    g.setGradientFill (body); g.fillEllipse (c.x - rb, c.y - rb, 2 * rb, 2 * rb);
    disc (true);
}
// SPACE: planeta con anillos que brillan con la reverb
static void drawRinged (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col, float t, float e)
{
    glow (g, c, r * 1.9f, col, 0.20f + 0.30f * e);
    auto rings = [&] (bool front)
    {
        for (int k = 0; k < 8; ++k)
        {
            const float rx = r * (1.32f + 0.075f * (float) k), ry = rx * 0.30f;
            juce::Path p; p.addCentredArc (c.x, c.y, rx, ry, -0.2f, front ? kHalfPi : -kHalfPi, front ? kHalfPi + kPi : kHalfPi, true);
            const float a = (k == 4 ? 0.10f : 0.42f) * (0.45f + 0.55f * e);
            g.setColour (col.brighter (0.5f).interpolatedWith (juce::Colours::white, 0.35f).withAlpha (a));
            g.strokePath (p, juce::PathStrokeType (k == 4 ? 1.0f : 2.0f));
        }
    };
    rings (false);
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path sph; sph.addEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
        g.reduceClipRegion (sph);
        g.setColour (col.darker (0.5f)); g.fillPath (sph);
        for (int k = 0; k < 6; ++k)
        {
            const float y0 = c.y - r + 2 * r * (float) k / 6.0f;
            g.setColour ((k % 2 ? col.brighter (0.2f) : col.darker (0.2f)).withAlpha (0.45f));
            g.fillRect (c.x - r, y0 + std::sin (t * 0.4f + (float) k) * 1.2f, 2 * r, 2 * r / 6.0f);
        }
        shadeSphere (g, c, r);
    }
    rings (true);
}

//==============================================================================
LnF::LnF()
{
    setColour (juce::PopupMenu::backgroundColourId, C::deep);
    setColour (juce::PopupMenu::textColourId, C::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C::space.withAlpha (0.3f));
    setColour (juce::PopupMenu::highlightedTextColourId, C::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf00a0d24));
    setColour (juce::TooltipWindow::textColourId, C::text);
    setColour (juce::TooltipWindow::outlineColourId, C::glassEdge);
    setColour (juce::TextEditor::backgroundColourId, C::lens);
    setColour (juce::BubbleComponent::backgroundColourId, C::deep);
    setColour (juce::BubbleComponent::outlineColourId, C::glassEdge);
}

// Perilla orbital: una luna oscura con un satelite que deja estela de cometa
void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float R = (float) std::min (w, h) * 0.5f - 4.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const bool small = R < 26.0f, bip = (bool) s.getProperties()["bipolar"];
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float ang = a0 + pos * (a1 - a0), mid = (a0 + a1) * 0.5f, tr = R - (small ? 2.0f : 5.0f);
    const int n = small ? 24 : 40;
    for (int i = 0; i <= n; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / (float) n;
        const float ds = (i % 5 == 0 ? 2.0f : 1.3f);
        g.setColour (juce::Colours::white.withAlpha (i % 5 == 0 ? 0.30f : 0.13f));
        g.fillEllipse (cx + std::sin (a) * tr - ds * 0.5f, cy - std::cos (a) * tr - ds * 0.5f, ds, ds);
    }
    const float from = bip ? mid : a0;
    if (std::abs (ang - from) > 0.01f)
    {
        const int segs = 28;
        for (int i = 0; i < segs; ++i)
        {
            const float f0 = (float) i / segs, f1 = (float) (i + 1) / segs;
            juce::Path p; p.addCentredArc (cx, cy, tr, tr, 0, from + (ang - from) * f0, from + (ang - from) * f1, true);
            const float al = std::pow (f1, 1.5f);
            g.setColour (col.withAlpha (0.16f * al)); g.strokePath (p, juce::PathStrokeType (small ? 5.0f : 9.0f));
            g.setColour (col.withAlpha (0.25f + 0.75f * al)); g.strokePath (p, juce::PathStrokeType (small ? 1.8f : 2.8f));
        }
    }
    const juce::Point<float> head (cx + std::sin (ang) * tr, cy - std::cos (ang) * tr);
    glow (g, head, small ? 7.0f : 13.0f, col, 0.75f);
    g.setColour (juce::Colours::white); g.fillEllipse (head.x - (small ? 1.6f : 2.6f), head.y - (small ? 1.6f : 2.6f), small ? 3.2f : 5.2f, small ? 3.2f : 5.2f);
    // cuerpo: luna oscura con crateres
    const float rb = R * (small ? 0.60f : 0.64f);
    g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillEllipse (cx - rb, cy - rb + 3, 2 * rb, 2 * rb);
    juce::ColourGradient body (juce::Colour (0xff343c7a), cx - rb * 0.4f, cy - rb * 0.5f, juce::Colour (0xff06081a), cx + rb * 1.1f, cy - rb * 0.5f, true);
    g.setGradientFill (body); g.fillEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
    if (! small)
        for (int k = 0; k < 4; ++k)
        {
            const float u = hashf (k, 5, 77) * 1.1f - 0.55f, v = hashf (k, 6, 77) * 1.1f - 0.55f, cr = rb * (0.10f + 0.12f * hashf (k, 7, 77));
            g.setColour (juce::Colours::black.withAlpha (0.22f)); g.fillEllipse (cx + u * rb - cr, cy + v * rb - cr, 2 * cr, 2 * cr);
            g.setColour (juce::Colours::white.withAlpha (0.05f)); g.drawEllipse (cx + u * rb - cr, cy + v * rb - cr + 0.6f, 2 * cr, 2 * cr, 0.8f);
        }
    g.setColour (col.withAlpha (0.35f)); g.drawEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb, 1.0f);
    const float ir = rb * 0.70f;
    g.setColour (col.withAlpha (0.5f));
    g.drawLine (cx + std::sin (ang) * rb * 0.25f, cy - std::cos (ang) * rb * 0.25f, cx + std::sin (ang) * ir, cy - std::cos (ang) * ir, small ? 1.2f : 1.6f);
    g.setColour (juce::Colours::white);
    const float dd = small ? 2.4f : 3.6f;
    g.fillEllipse (cx + std::sin (ang) * ir - dd * 0.5f, cy - std::cos (ang) * ir - dd * 0.5f, dd, dd);
}

void LnF::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle style, juce::Slider& s)
{
    const auto col = s.findColour (juce::Slider::trackColourId);
    const bool bip = (bool) s.getProperties()["bipolar"];
    if (style == juce::Slider::LinearVertical)
    {
        const float cx = (float) x + (float) w * 0.5f, top = (float) y + 6, bot = (float) (y + h) - 6;
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillRoundedRectangle (cx - 1.5f, top, 3, bot - top, 1.5f);
        for (int i = 0; i <= 8; ++i)
        {
            const float ty = top + (bot - top) * (float) i / 8.0f;
            g.setColour (juce::Colours::white.withAlpha (i == 4 && bip ? 0.45f : 0.16f));
            g.fillEllipse (cx - 11.0f, ty - 0.9f, 1.8f, 1.8f); g.fillEllipse (cx + 9.2f, ty - 0.9f, 1.8f, 1.8f);
        }
        const float from = bip ? (top + bot) * 0.5f : bot, y0 = std::min (from, pos), y1 = std::max (from, pos);
        g.setColour (col.withAlpha (0.22f)); g.fillRoundedRectangle (cx - 4.0f, y0, 8.0f, y1 - y0, 4.0f);
        g.setColour (col.withAlpha (0.9f)); g.fillRoundedRectangle (cx - 1.5f, y0, 3.0f, y1 - y0, 1.5f);
        glow (g, { cx, pos }, 18.0f, col, 0.45f);
        g.setColour (juce::Colour (0xff0b0e26)); g.fillRoundedRectangle (cx - 14, pos - 5, 28, 10, 5);
        g.setColour (col); g.drawRoundedRectangle (cx - 14, pos - 5, 28, 10, 5, 1.4f);
        g.setColour (juce::Colours::white); g.fillRoundedRectangle (cx - 6, pos - 1, 12, 2, 1);
    }
    else
    {
        const float cy = (float) y + (float) h * 0.5f, l = (float) x + 8, r = (float) (x + w) - 8;
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillRoundedRectangle (l, cy - 1.5f, r - l, 3, 1.5f);
        const float from = bip ? (l + r) * 0.5f : l, x0 = std::min (from, pos), x1 = std::max (from, pos);
        g.setColour (col.withAlpha (0.22f)); g.fillRoundedRectangle (x0, cy - 4, x1 - x0, 8, 4);
        g.setColour (col.withAlpha (0.9f)); g.fillRoundedRectangle (x0, cy - 1.5f, x1 - x0, 3, 1.5f);
        glow (g, { pos, cy }, 16.0f, col, 0.5f);
        g.setColour (juce::Colours::white); g.fillEllipse (pos - 5, cy - 5, 10, 10);
    }
}

static juce::Colour accentOf (juce::Button& b)
{ return b.getProperties().contains ("accent") ? juce::Colour ((juce::uint32) (juce::int64) b.getProperties()["accent"]) : C::space; }

void LnF::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    const auto acc = accentOf (b);
    const float rad = r.getHeight() * 0.5f;
    if (on) { g.setColour (acc.withAlpha (0.18f)); g.fillRoundedRectangle (r.expanded (2.0f), rad + 2); }
    g.setGradientFill (juce::ColourGradient (C::deep.brighter (on ? 0.5f : (over ? 0.35f : 0.2f)).withAlpha (0.9f), 0, r.getY(), C::deep.darker (down ? 0.4f : 0.1f).withAlpha (0.9f), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setColour (on ? acc : C::glassEdge.brighter (over ? 0.4f : 0.0f)); g.drawRoundedRectangle (r, rad, on ? 1.4f : 1.0f);
}
void LnF::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (spaced (std::min (13.0f, (float) b.getHeight() * 0.45f), 0.12f, true));
    g.setColour (b.getToggleState() ? accentOf (b) : (b.isEnabled() ? C::text : C::faint));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 0), juce::Justification::centred, 1);
}
void LnF::drawPopupMenuBackground (juce::Graphics& g, int w, int h) { g.fillAll (C::deep); g.setColour (C::glassEdge); g.drawRect (0, 0, w, h); }

//==============================================================================
struct Knob : juce::Component
{
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> att;
    juce::String title; std::function<juce::String()> valueFn; juce::Colour col;
    Knob (APVTS& s, const juce::String& id, juce::String t, juce::Colour c, bool bipolar = false) : title (std::move (t)), col (c)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (kPi * 1.25f, kPi * 2.75f, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, c);
        slider.getProperties().set ("bipolar", bipolar);
        slider.setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        slider.setPopupDisplayEnabled (true, true, nullptr);
        att = std::make_unique<APVTS::SliderAttachment> (s, id, slider);
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (s.getParameter (id)))
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        addAndMakeVisible (slider);
    }
    void resized() override { slider.setBounds (title.isEmpty() ? getLocalBounds() : getLocalBounds().withTrimmedBottom (36)); }
    void paint (juce::Graphics& g) override
    {
        if (title.isEmpty()) return;
        auto r = getLocalBounds().removeFromBottom (36);
        g.setFont (spaced (13.0f, 0.2f)); g.setColour (C::text);
        g.drawText (title, r.removeFromTop (18), juce::Justification::centred, false);
        if (valueFn) { g.setFont (sans (12.0f)); g.setColour (col.interpolatedWith (C::text, 0.35f)); g.drawText (valueFn(), r, juce::Justification::centredTop, false); }
    }
};

// Caja con etiqueta y valor (arrastrar = cambiar, doble clic = valor inicial)
struct ValueBox : juce::Component, juce::SettableTooltipClient
{
    APVTS& st; juce::String id, label; std::function<juce::String()> textFn; float startNorm = 0; juce::Colour acc;
    ValueBox (APVTS& s, juce::String p, juce::String l, juce::Colour a) : st (s), id (std::move (p)), label (std::move (l)), acc (a) {}
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1);
        g.setColour (C::lens.withAlpha (0.8f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (acc.withAlpha (0.35f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        const auto v = textFn ? textFn() : st.getParameter (id)->getCurrentValueAsText();
        auto inner = r.reduced (11, 0);
        g.setFont (spaced (10.5f, 0.15f)); g.setColour (C::dim); g.drawText (label, inner, juce::Justification::centredLeft, false);
        g.setFont (sans (12.5f, true)); g.setColour (acc.interpolatedWith (C::text, 0.25f)); g.drawText (v, inner, juce::Justification::centredRight, false);
    }
    void mouseDown (const juce::MouseEvent&) override { if (auto* p = st.getParameter (id)) { startNorm = p->getValue(); p->beginChangeGesture(); } }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (auto* p = st.getParameter (id)) p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, startNorm - (float) e.getDistanceFromDragStartY() * (e.mods.isShiftDown() ? 0.001f : 0.005f)));
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { if (auto* p = st.getParameter (id)) p->endChangeGesture(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (auto* p = st.getParameter (id)) p->setValueNotifyingHost (p->getDefaultValue()); repaint(); }
};

//==============================================================================
// Modulo: el astro en el centro y sus modos como lunas en orbita (clic en una luna = ese modo)
struct Card : juce::Component, juce::SettableTooltipClient
{
    struct Style { const char* name; std::vector<std::pair<const char*, float>> v; };
    TopVocalChainProcessor& proc;
    juce::String key, title; juce::Colour col; int kind = 0;
    std::vector<Style> styles;
    std::function<bool()> isOn; std::function<void (bool)> setOn; std::function<float()> energy;
    const float* clock = nullptr;
    std::unique_ptr<Knob> trim; juce::String trimId, trimLabel;
    int defaultIndex = 0;
    juce::String modeParam;
    float rot = 0; bool rotInit = false;
    std::vector<std::pair<juce::Point<float>, int>> moons;
    Card (TopVocalChainProcessor& p, juce::String k, juce::String t, juce::Colour c, int kd) : proc (p), key (std::move (k)), title (std::move (t)), col (c), kind (kd) {}
    void setTrim (const juce::String& id, const juce::String& label)
    {
        trimId = id; trimLabel = label;
        trim = std::make_unique<Knob> (proc.apvts, id, juce::String(), col, id != "rev_width");
        addAndMakeVisible (*trim);
    }
    int index() const
    {
        if (modeParam.isNotEmpty()) if (auto* v = proc.apvts.getRawParameterValue (modeParam)) return juce::jlimit (0, (int) styles.size() - 1, (int) v->load());
        return juce::jlimit (0, (int) styles.size() - 1, (int) proc.apvts.state.getProperty ("v3_" + key, defaultIndex));
    }
    void select (int i)
    {
        i = (i + (int) styles.size()) % (int) styles.size();
        proc.undoManager.beginNewTransaction();
        proc.apvts.state.setProperty ("v3_" + key, i, nullptr);
        for (auto& [id, val] : styles[(size_t) i].v) if (auto* prm = proc.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (val));
        if (setOn && ! isOn()) setOn (true);
        repaint();
    }
    float targetRot() const { return kHalfPi - (float) index() * k2Pi / (float) std::max<size_t> (1, styles.size()); }
    void advance()
    {
        const float tg = targetRot();
        if (! rotInit) { rot = tg; rotInit = true; return; }
        const float d = std::remainder (tg - rot, k2Pi);
        rot += d * 0.16f;
    }
    juce::Point<float> centre() const { return { getWidth() * 0.5f, 86.0f }; }
    juce::Rectangle<float> powerR() const { return { 16, 14, 30, 30 }; }
    juce::Rectangle<float> leftR() const { return { 6, 62, 32, 48 }; }
    juce::Rectangle<float> rightR() const { return { (float) getWidth() - 38, 62, 32, 48 }; }
    void resized() override { if (trim) trim->setBounds (getWidth() - 50, getHeight() - 60, 38, 38); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (powerR().expanded (6).contains (e.position) && setOn) { proc.undoManager.beginNewTransaction(); setOn (! isOn()); }
        else if (leftR().contains (e.position)) select (index() - 1);
        else if (rightR().contains (e.position)) select (index() + 1);
        else
        {
            int best = -1; float bd = 11.0f;
            for (auto& [p, k] : moons) { const float d = p.getDistanceFrom (e.position); if (d < bd) { bd = d; best = k; } }
            if (best >= 0) select (best);
        }
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        if (! rotInit) advance();
        auto r = getLocalBounds().toFloat();
        glass (g, r.reduced (1), 18.0f, 0.38f);
        const bool on = isOn ? isOn() : true;
        const float t = clock ? *clock : 0.0f, e = on && energy ? energy() : 0.0f;
        const auto c = on ? col : col.withSaturation (0.12f).darker (0.5f);
        // orbita y lunas
        const auto cc = centre();
        const float orx = 86, ory = 34;
        const int n = (int) styles.size(), cur = index();
        moons.clear();
        auto orbit = [&] (bool front)
        {
            juce::Path o; o.addCentredArc (cc.x, cc.y, orx, ory, 0, front ? kHalfPi : -kHalfPi, front ? kHalfPi + kPi : kHalfPi, true);
            g.setColour (c.withAlpha (front ? 0.30f : 0.16f)); g.strokePath (o, juce::PathStrokeType (1.0f));
            for (int k = 0; k < n; ++k)
            {
                const float th = rot + (float) k * k2Pi / (float) n;
                const juce::Point<float> p (cc.x + std::cos (th) * orx, cc.y + std::sin (th) * ory);
                if ((std::sin (th) >= 0) != front) continue;
                moons.push_back ({ p, k });
                if (k == cur)
                {
                    glow (g, p, 13, c, front ? 0.8f : 0.4f);
                    g.setColour (juce::Colours::white.withAlpha (front ? 1.0f : 0.6f)); g.fillEllipse (p.x - 4.2f, p.y - 4.2f, 8.4f, 8.4f);
                }
                else
                {
                    const float ms = front ? 4.2f : 3.0f;
                    g.setColour (C::text.withAlpha (front ? 0.6f : 0.28f)); g.fillEllipse (p.x - ms * 0.5f, p.y - ms * 0.5f, ms, ms);
                }
            }
        };
        orbit (false);
        switch (kind)
        {
            case 0: drawSun (g, cc, 29, c, t, e); break;
            case 1: drawGiant (g, cc, 30, c, t, e); break;
            case 2: drawPulsar (g, cc, 30, c, t, e); break;
            default: drawRinged (g, cc, 27, c, t, e); break;
        }
        orbit (true);
        // titulo y encendido
        g.setFont (spaced (15.0f, 0.32f)); g.setColour (on ? c.interpolatedWith (C::text, 0.25f) : C::faint);
        g.drawText (title, r.withHeight (44), juce::Justification::centred, false);
        {
            const auto pc = powerR().getCentre();
            if (on) glow (g, pc, 18, c, 0.35f);
            juce::Path pw; pw.addCentredArc (pc.x, pc.y, 9, 9, 0, 0.6f, k2Pi - 0.6f, true);
            pw.startNewSubPath (pc.x, pc.y - 12); pw.lineTo (pc.x, pc.y - 3);
            g.setColour (on ? c.brighter (0.3f) : C::faint); g.strokePath (pw, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        // flechas
        for (int s = 0; s < 2; ++s)
        {
            const auto a = (s == 0 ? leftR() : rightR()).getCentre();
            juce::Path chev; chev.startNewSubPath (a.x + (s ? -4.0f : 4.0f), a.y - 9); chev.lineTo (a.x + (s ? 5.0f : -5.0f), a.y); chev.lineTo (a.x + (s ? -4.0f : 4.0f), a.y + 9);
            g.setColour (C::text.withAlpha (0.65f)); g.strokePath (chev, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        // nombre del modo
        g.setFont (spaced (17.0f, 0.22f)); g.setColour (on ? C::text : C::faint);
        g.drawText (styles[(size_t) cur].name, juce::Rectangle<float> (0, 126, r.getWidth(), 26), juce::Justification::centred, false);
        g.setFont (sans (11.0f)); g.setColour (C::dim);
        g.drawText (juce::String (cur + 1) + " / " + juce::String (n), juce::Rectangle<float> (0, 151, r.getWidth(), 16), juce::Justification::centred, false);
        if (trim)
        {
            g.setFont (sans (10.5f)); g.setColour (C::dim);
            g.drawText (trimLabel.isNotEmpty() ? trimLabel : trim->slider.getTextFromValue (trim->slider.getValue()),
                        juce::Rectangle<float> (r.getWidth() - 86, r.getHeight() - 21, 80, 14), juce::Justification::centred, false);
        }
    }
};

//==============================================================================
// Ventanas
struct Spectrum
{
    static constexpr int order = 11, N = 1 << order, points = 96;
    juce::dsp::FFT fft { order };
    std::vector<float> win = std::vector<float> ((size_t) N), buf = std::vector<float> ((size_t) N * 2), l = std::vector<float> ((size_t) N), r = std::vector<float> ((size_t) N);
    std::array<float, points> sm {};
    Spectrum() { for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (k2Pi * (float) i / (float) (N - 1)); sm.fill (-120); }
    void update (const AudioTap& tap, double sr)
    {
        tap.read (l.data(), r.data(), N);
        for (int i = 0; i < N; ++i) buf[(size_t) i] = 0.5f * (l[(size_t) i] + r[(size_t) i]) * win[(size_t) i];
        std::fill (buf.begin() + N, buf.end(), 0.0f);
        fft.performFrequencyOnlyForwardTransform (buf.data(), true);
        for (int p = 0; p < points; ++p)
        {
            const double f0 = 20.0 * std::pow (1000.0, (double) p / points), f1 = 20.0 * std::pow (1000.0, (double) (p + 1) / points);
            const int b0 = juce::jlimit (1, N / 2 - 1, (int) (f0 / sr * N)), b1 = juce::jlimit (b0 + 1, N / 2, (int) (f1 / sr * N));
            float m = 0; for (int b = b0; b < b1; ++b) m = std::max (m, buf[(size_t) b]);
            const float db = juce::Decibels::gainToDecibels (m * 4.0f / (float) N, -120.0f) + 4.5f * (float) std::log2 (std::sqrt (f0 * f1) / 1000.0);
            auto& s = sm[(size_t) p]; s = db > s ? s + (db - s) * 0.6f : s + (db - s) * 0.12f;
        }
    }
};

// TONE: espectro + curva del EQ; las manijas L y H son el Low Cut y el High Cut
struct ToneLens : juce::Component, juce::SettableTooltipClient
{
    TopVocalChainProcessor& proc; const Spectrum& spec; int drag = -1;
    ToneLens (TopVocalChainProcessor& p, const Spectrum& s) : proc (p), spec (s)
    { setTooltip (U ("Arrastra las manijas: L = Low Cut, H = High Cut (18 dB/oct). Doble clic = abiertos")); }
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced (12, 12).withTrimmedBottom (14); }
    float xOf (double f) const { auto p = plot(); return p.getX() + (float) (std::log (f / 20.0) / std::log (1000.0)) * p.getWidth(); }
    double fOf (float x) const { auto p = plot(); return 20.0 * std::pow (1000.0, juce::jlimit (0.0, 1.0, (double) ((x - p.getX()) / p.getWidth()))); }
    float yOf (float db) const { auto p = plot(); return p.getCentreY() - juce::jlimit (-18.0f, 18.0f, db) / 18.0f * p.getHeight() * 0.5f; }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat(); lensBox (g, r);
        auto p = plot();
        for (double f : { 100.0, 1000.0, 10000.0 })
            for (float yy = p.getY(); yy < p.getBottom(); yy += 6) { g.setColour (juce::Colours::white.withAlpha (0.10f)); g.fillRect (xOf (f), yy, 1.0f, 1.0f); }
        for (float xx = p.getX(); xx < p.getRight(); xx += 6) { g.setColour (juce::Colours::white.withAlpha (0.10f)); g.fillRect (xx, yOf (0), 1.0f, 1.0f); }
        g.setFont (sans (10.0f)); g.setColour (C::faint);
        for (auto [f, t] : { std::pair<double, const char*> { 100.0, "100" }, { 1000.0, "1k" }, { 10000.0, "10k" } })
            g.drawText (t, (int) xOf (f) - 16, (int) p.getBottom() + 1, 32, 12, juce::Justification::centred);
        juce::Path s;
        for (int i = 0; i < Spectrum::points; ++i)
        {
            const double f = 20.0 * std::pow (1000.0, (i + 0.5) / Spectrum::points);
            const float y = p.getBottom() - juce::jlimit (0.0f, 1.0f, (spec.sm[(size_t) i] + 84.0f) / 78.0f) * p.getHeight();
            if (i == 0) s.startNewSubPath (xOf (f), y); else s.lineTo (xOf (f), y);
        }
        g.setColour (C::dim.withAlpha (0.4f)); g.strokePath (s, juce::PathStrokeType (1.0f));
        juce::Path c, fill;
        for (int i = 0; i <= 120; ++i)
        {
            const double f = 20.0 * std::pow (1000.0, i / 120.0);
            const float y = yOf (proc.getEqMagnitudeDb (f));
            if (i == 0) { c.startNewSubPath (xOf (f), y); fill.startNewSubPath (xOf (f), yOf (0)); fill.lineTo (xOf (f), y); }
            else { c.lineTo (xOf (f), y); fill.lineTo (xOf (f), y); }
        }
        fill.lineTo (p.getRight(), yOf (0)); fill.closeSubPath();
        g.setColour (C::tone.withAlpha (0.14f)); g.fillPath (fill);
        g.setColour (C::tone.withAlpha (0.25f)); g.strokePath (c, juce::PathStrokeType (6.0f));
        g.setColour (C::tone); g.strokePath (c, juce::PathStrokeType (2.0f));
        for (int k = 0; k < 2; ++k)
        {
            const float hz = proc.apvts.getRawParameterValue (k == 0 ? "x_lc" : "x_hc")->load();
            const float x = xOf (juce::jlimit (20.0, 20000.0, (double) hz));
            const bool open = k == 0 ? hz <= 20.5f : hz >= 19900.0f;
            g.setColour ((open ? C::faint : C::tone).withAlpha (0.7f)); g.fillRect (x - 0.6f, p.getY(), 1.2f, p.getHeight());
            const juce::Rectangle<float> tab (x - 7, p.getY() - 4, 14, 16);
            if (! open) glow (g, tab.getCentre(), 14, C::tone, 0.5f);
            g.setColour (open ? C::off : C::tone); g.fillRoundedRectangle (tab, 4);
            g.setFont (sans (10.0f, true)); g.setColour (open ? C::dim : C::lens);
            g.drawText (k == 0 ? "L" : "H", tab, juce::Justification::centred);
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
        if (auto* prm = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (drag == 0 ? "x_lc" : "x_hc")))
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) fOf (e.position.x)));
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { if (drag >= 0) proc.apvts.getParameter (drag == 0 ? "x_lc" : "x_hc")->endChangeGesture(); drag = -1; }
    void mouseDoubleClick (const juce::MouseEvent&) override
    { for (auto* id : { "x_lc", "x_hc" }) proc.apvts.getParameter (id)->setValueNotifyingHost (proc.apvts.getParameter (id)->getDefaultValue()); repaint(); }
};

// SPACE: como se apaga la reverb (graves, medios, agudos) y donde caen los ecos del delay
struct SpaceLens : juce::Component
{
    TopVocalChainProcessor& proc;
    explicit SpaceLens (TopVocalChainProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    float v (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat(); lensBox (g, r);
        auto p = r.reduced (12, 12).withTrimmedBottom (40);
        const float span = 6.0f;
        auto xOf = [&] (float t) { return p.getX() + t / span * p.getWidth(); };
        auto yOf = [&] (float db) { return p.getY() + juce::jlimit (0.0f, 1.0f, -db / 60.0f) * p.getHeight(); };
        for (int s = 1; s < 6; ++s)
            for (float yy = p.getY(); yy < p.getBottom(); yy += 6) { g.setColour (juce::Colours::white.withAlpha (0.09f)); g.fillRect (xOf ((float) s), yy, 1.0f, 1.0f); }
        g.setFont (sans (10.0f)); g.setColour (C::faint);
        for (int s = 1; s < 6; ++s) g.drawText (juce::String (s) + " s", (int) xOf ((float) s) - 14, (int) p.getBottom() + 1, 28, 12, juce::Justification::centred);
        const int mode = juce::jlimit (0, v3x::kNumRev - 1, (int) v ("x_space_mode"));
        const float ts = std::pow (juce::jlimit (0.5f, 3.5f, v ("x_time")) / 3.0f, v3x::kTimeExp);
        const float rev = v ("x_rev") / 100.0f;
        static const float alpha[3] { 0.5f, 1.0f, 0.4f };
        for (int b = 0; b < 3; ++b)
        {
            const float rt = juce::jlimit (0.1f, v3x::kRev[mode].rt[1] * 1.6f, v3x::kRev[mode].rt[b]) * ts;
            juce::Path c; c.startNewSubPath (xOf (0), yOf (0));
            for (int i = 1; i <= 60; ++i) { const float t = span * (float) i / 60.0f; c.lineTo (xOf (t), yOf (-60.0f * t / rt)); }
            if (b == 1)
            {
                juce::Path f (c); f.lineTo (xOf (span), p.getBottom()); f.lineTo (xOf (0), p.getBottom()); f.closeSubPath();
                g.setGradientFill (juce::ColourGradient (C::space.withAlpha (0.12f + 0.28f * rev), p.getX(), p.getY(), C::space.withAlpha (0.0f), p.getRight(), p.getY(), false));
                g.fillPath (f);
            }
            g.setColour (C::space.withAlpha (alpha[b] * (rev > 0.01f ? 1.0f : 0.35f)));
            g.strokePath (c, juce::PathStrokeType (b == 1 ? 2.0f : 1.2f));
        }
        const float dly = v ("x_dly") / 100.0f;
        if (dly > 0.01f)
        {
            const float T = (float) proc.getDelayMs() * 0.001f;
            float lvl = 20.0f * std::log10 (std::max (1.0e-4f, v3x::kDly.gain * dly * 2.0f));
            if (T > 0.01f)
                for (float t = T; t < span && lvl > -60.0f; t += T, lvl += 20.0f * std::log10 (v3x::kDly.fb))
                {
                    g.setColour (C::text.withAlpha (0.7f)); g.fillRect (xOf (t) - 0.8f, yOf (lvl), 1.6f, p.getBottom() - yOf (lvl));
                    glow (g, { xOf (t), yOf (lvl) }, 7, C::space, 0.7f);
                    g.setColour (juce::Colours::white); g.fillEllipse (xOf (t) - 2, yOf (lvl) - 2, 4, 4);
                }
        }
        g.setFont (sans (14.0f, true)); g.setColour (C::space.interpolatedWith (C::text, 0.3f));
        g.drawText (juce::String (v3x::kRev[mode].rt[1] * ts, 1) + " s", r.reduced (12, 9), juce::Justification::topRight, false);
    }
};

static float dbTo01 (float db) { static const float marks[] { 0, -3, -6, -12, -24, -48, -96 }; for (int i = 0; i < 6; ++i) if (db >= marks[i + 1]) return 1.0f - ((float) i + (marks[i] - db) / (marks[i] - marks[i + 1])) / 6.0f; return 0.0f; }
static void vbar (juce::Graphics& g, juce::Rectangle<float> r, float v01, juce::Colour c, bool fromTop = false)
{
    g.setColour (juce::Colours::white.withAlpha (0.06f)); g.fillRoundedRectangle (r, r.getWidth() * 0.5f);
    const float h = r.getHeight() * juce::jlimit (0.0f, 1.0f, v01);
    if (h > 1)
    {
        auto f = fromTop ? r.withHeight (h) : r.withTrimmedTop (r.getHeight() - h);
        g.setColour (c.withAlpha (0.25f)); g.fillRoundedRectangle (f.expanded (2.5f, 0), r.getWidth());
        g.setGradientFill (juce::ColourGradient (c.brighter (0.4f), 0, f.getY(), c, 0, f.getBottom(), false));
        g.fillRoundedRectangle (f.reduced (1.0f, 0), r.getWidth() * 0.4f);
    }
}

// Logo: una galaxia espiral que gira despacio
struct GalaxyLogo
{
    std::vector<std::array<float, 4>> pts;   // radio, angulo, tamano, distancia 0..1
    GalaxyLogo()
    {
        juce::Random rnd (7);
        for (int i = 0; i < 420; ++i)
        {
            const float u = std::pow (rnd.nextFloat(), 0.8f);
            const float th = (float) (i % 2) * kPi + u * 4.6f + (rnd.nextFloat() - 0.5f) * (0.9f - 0.5f * u);
            pts.push_back ({ 1.5f + u * 22.0f, th, 0.6f + rnd.nextFloat() * 1.1f * (1.0f - u * 0.5f), u });
        }
    }
    void paint (juce::Graphics& g, juce::Point<float> c, float t) const
    {
        glow (g, c, 28, juce::Colour (0xff9b7bff), 0.35f);
        const float rot = t * 0.12f, ca = std::cos (-0.5f), sa = std::sin (-0.5f);
        for (auto& p : pts)
        {
            const float a = p[1] + rot, x = std::cos (a) * p[0], y = std::sin (a) * p[0] * 0.5f;
            const float xr = x * ca - y * sa, yr = x * sa + y * ca;
            const auto col = juce::Colours::white.interpolatedWith (p[3] > 0.55f ? juce::Colour (0xffff6fbf) : juce::Colour (0xff9a86ff), juce::jlimit (0.0f, 1.0f, p[3] * 1.4f));
            g.setColour (col.withAlpha (0.9f - 0.5f * p[3])); g.fillEllipse (c.x + xr - p[2] * 0.5f, c.y + yr - p[2] * 0.5f, p[2], p[2]);
        }
        glow (g, c, 8, juce::Colours::white, 0.95f);
    }
};

//==============================================================================
class MainView : public juce::Component
{
public:
    static constexpr int W = 1100, H = 700;
    TopVocalChainProcessor& proc;
    juce::Image sky;
    GalaxyLogo logo;
    float clock = 0, eDyn = 0, eTone = 0, eSfx = 0, eSpace = 0;
    Card dyn, tone, space, sfx;
    Spectrum spec;
    ToneLens toneLens; SpaceLens spaceLens;
    juce::Slider gate;
    std::unique_ptr<APVTS::SliderAttachment> gateAtt;
    Knob comp, deess, reverb, delay, sfxAmt, enhancer, inKnob, outKnob;
    ValueBox ratioBox, focusBox, vrbDuck, dlyDuck, timeBox, rateBox, lcBox, hcBox;
    juce::OwnedArray<juce::Slider> eq;
    juce::OwnedArray<APVTS::SliderAttachment> eqAtt;
    juce::Slider spaceTone;
    std::unique_ptr<APVTS::SliderAttachment> spaceToneAtt;
    juce::TextButton undoBtn { "UNDO" }, redoBtn { "REDO" }, prevBtn { "<" }, nextBtn { ">" }, plusBtn { "+" }, assistBtn { "AI" }, bypassBtn { "BYPASS" },
                     spcPost { "SPC POST" }, fltPost { "FLT POST" }, msBtn { "ST" }, pingBtn { "PP" };
    std::vector<std::unique_ptr<APVTS::ButtonAttachment>> btnAtt;
    std::unique_ptr<juce::Component> assist;
    std::unique_ptr<juce::FileChooser> chooser;
    float inShown = -100, outShown = -100;
    struct Twinkle { float x, y, ph, sp, s; };
    std::vector<Twinkle> twinkles;
    const juce::Rectangle<float> presetR { 420, 16, 260, 42 }, eqLcd { 290, 268, 244, 128 }, spLcd { 564, 268, 244, 128 };

    static constexpr int px (int i) { return 2 + i * 274; }

    explicit MainView (TopVocalChainProcessor& p)
        : proc (p), sky (makeSky (W, H)),
          dyn (p, "dyn", "DYNAMICS", C::dyn, 0), tone (p, "tone", "TONE", C::tone, 1), space (p, "space", "SPACE", C::space, 3), sfx (p, "sfx", "SFX", C::sfx, 2),
          toneLens (p, spec), spaceLens (p),
          comp (p.apvts, "x_comp", "COMP", C::dyn), deess (p.apvts, "x_deess", "DE-ESS", C::dyn),
          reverb (p.apvts, "x_rev", "REVERB", C::space), delay (p.apvts, "x_dly", "DELAY", C::space),
          sfxAmt (p.apvts, "x_sfx", "SFX", C::sfx), enhancer (p.apvts, "x_enh", "ENHANCER", C::sfx),
          inKnob (p.apvts, "in_gain", {}, C::tone, true), outKnob (p.apvts, "out_gain", {}, C::tone, true),
          ratioBox (p.apvts, "x_color", "COLOR", C::dyn), focusBox (p.apvts, "x_focus", "FOCUS", C::dyn),
          vrbDuck (p.apvts, "x_vduck", "VRB DUCK", C::space), dlyDuck (p.apvts, "x_dduck", "DLY DUCK", C::space),
          timeBox (p.apvts, "x_time", "TIME", C::space), rateBox (p.apvts, "dly_div", "RATE", C::space),
          lcBox (p.apvts, "x_lc", "LOW CUT", C::tone), hcBox (p.apvts, "x_hc", "HIGH CUT", C::tone)
    {
        juce::Random rnd (99);
        for (int i = 0; i < 70; ++i) twinkles.push_back ({ rnd.nextFloat() * W, rnd.nextFloat() * H, rnd.nextFloat() * k2Pi, 0.6f + rnd.nextFloat() * 1.8f, 1.0f + rnd.nextFloat() * 1.4f });
        setupCards();
        for (auto* c : std::initializer_list<juce::Component*> { &dyn, &tone, &space, &sfx, &toneLens, &spaceLens, &comp, &deess, &reverb, &delay, &sfxAmt, &enhancer, &inKnob, &outKnob,
                                                                  &ratioBox, &focusBox, &vrbDuck, &dlyDuck, &timeBox, &rateBox, &lcBox, &hcBox })
            addAndMakeVisible (c);
        // GATE
        gate.setSliderStyle (juce::Slider::LinearVertical); gate.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        gate.setColour (juce::Slider::trackColourId, C::dyn);
        gate.setTooltip (U ("GATE: silencia el ruido entre frases. Abajo del todo = apagado"));
        gateAtt = std::make_unique<APVTS::SliderAttachment> (p.apvts, "gate_thr", gate);
        gate.setDoubleClickReturnValue (true, -80.0);
        gate.setPopupDisplayEnabled (true, true, nullptr);
        addAndMakeVisible (gate);
        // valores
        auto hz = [] (float f) { return f >= 1000.0f ? juce::String (f / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz"; };
        ratioBox.textFn = [this] { return juce::String (juce::roundToInt (val ("x_color"))) + "%"; };
        focusBox.textFn = [this] { return juce::String (val ("x_focus") / 1000.0f, 1) + " kHz"; };
        vrbDuck.textFn = [this] { return juce::String (juce::roundToInt (val ("x_vduck"))) + "%"; };
        dlyDuck.textFn = [this] { return juce::String (juce::roundToInt (val ("x_dduck"))) + "%"; };
        timeBox.textFn = [this] { return juce::String (val ("x_time"), 1) + " s"; };
        rateBox.textFn = [this] { return TopVocalChainProcessor::divisionNames()[(int) val ("dly_div")]; };
        lcBox.textFn = [this, hz] { return val ("x_lc") <= 20.5f ? U ("abierto") : hz (val ("x_lc")); };
        hcBox.textFn = [this, hz] { return val ("x_hc") >= 19900.0f ? U ("abierto") : hz (val ("x_hc")); };
        comp.valueFn = [this] { return juce::String (juce::roundToInt (val ("x_comp"))) + " %"; };
        deess.valueFn = [this] { return juce::String (juce::roundToInt (val ("x_deess"))) + " %"; };
        reverb.valueFn = [this] { return juce::String (juce::roundToInt (val ("x_rev"))) + " %"; };
        delay.valueFn = [this] { return juce::String (juce::roundToInt (val ("x_dly"))) + " %"; };
        sfxAmt.valueFn = [this] { return juce::String (juce::roundToInt (val ("x_sfx"))) + " %"; };
        enhancer.valueFn = [this] { return juce::String (juce::roundToInt (val ("x_enh"))) + " %"; };
        comp.slider.setTooltip (U ("COMP: a la derecha = más compresión y más volumen a la vez"));
        deess.slider.setTooltip (U ("DE-ESS: cuánto bajan las \"S\". FOCUS = en qué frecuencia"));
        reverb.slider.setTooltip (U ("Cantidad de reverb")); delay.slider.setTooltip (U ("Cantidad de delay"));
        sfxAmt.slider.setTooltip (U ("SFX: cantidad del efecto elegido arriba"));
        enhancer.slider.setTooltip (U ("ENHANCER: aire sedoso y armónicos arriba"));
        inKnob.slider.setTooltip (U ("Ganancia de entrada")); outKnob.slider.setTooltip (U ("Volumen de salida"));
        ratioBox.setTooltip (U ("COLOR del compresor: 0 % = más brillante, 50 % = neutro, 100 % = más oscuro"));
        vrbDuck.setTooltip (U ("La reverb baja mientras cantas y sube en las pausas"));
        dlyDuck.setTooltip (U ("El delay baja mientras cantas y sube en las pausas"));
        lcBox.setTooltip (U ("Low Cut: quita graves (arrastra arriba / abajo o mueve la manija L)"));
        hcBox.setTooltip (U ("High Cut: quita agudos (arrastra arriba / abajo o mueve la manija H)"));
        // EQ
        static const char* ids[] { "x_low", "x_mid", "x_high", "x_air" };
        for (int i = 0; i < 4; ++i)
        {
            auto* s = eq.add (new juce::Slider (juce::Slider::LinearVertical, juce::Slider::NoTextBox));
            s->getProperties().set ("bipolar", i < 3);
            s->setColour (juce::Slider::trackColourId, C::tone);
            s->setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
            s->setPopupDisplayEnabled (true, true, nullptr);
            eqAtt.add (new APVTS::SliderAttachment (p.apvts, ids[i], *s));
            s->setDoubleClickReturnValue (true, 0.0);
            addAndMakeVisible (s);
        }
        // tono del espacio
        spaceTone.setSliderStyle (juce::Slider::LinearHorizontal); spaceTone.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        spaceTone.setColour (juce::Slider::trackColourId, C::space);
        spaceTone.getProperties().set ("bipolar", true);
        spaceToneAtt = std::make_unique<APVTS::SliderAttachment> (p.apvts, "x_stone", spaceTone);
        spaceTone.setDoubleClickReturnValue (true, 50.0);
        spaceTone.setTooltip (U ("Tono del espacio: izquierda = reverb y delay oscuros, derecha = brillantes"));
        addAndMakeVisible (spaceTone);
        // botones
        for (auto* b : { &undoBtn, &redoBtn, &prevBtn, &nextBtn, &plusBtn, &assistBtn, &bypassBtn, &spcPost, &fltPost, &msBtn, &pingBtn }) addAndMakeVisible (b);
        for (auto* b : { &bypassBtn, &spcPost, &fltPost, &pingBtn }) b->setClickingTogglesState (true);
        auto accent = [] (juce::Button& b, juce::Colour c) { b.getProperties().set ("accent", (juce::int64) c.getARGB()); };
        accent (spcPost, C::sfx); accent (fltPost, C::sfx); accent (pingBtn, C::space); accent (msBtn, C::tone); accent (bypassBtn, C::warn); accent (assistBtn, C::space);
        btnAtt.push_back (std::make_unique<APVTS::ButtonAttachment> (p.apvts, "global_bypass", bypassBtn));
        btnAtt.push_back (std::make_unique<APVTS::ButtonAttachment> (p.apvts, "sfx_pre_space", spcPost));
        btnAtt.push_back (std::make_unique<APVTS::ButtonAttachment> (p.apvts, "flt_post", fltPost));
        btnAtt.push_back (std::make_unique<APVTS::ButtonAttachment> (p.apvts, "dly_pingpong", pingBtn));
        spcPost.setTooltip (U ("SPC POST: la reverb y el delay van después del SFX"));
        fltPost.setTooltip (U ("FLT POST: los filtros Low / High Cut se aplican también después del SFX"));
        pingBtn.setTooltip (U ("Ping Pong: el eco salta de izquierda a derecha"));
        msBtn.setTooltip (U ("EQ en ST (estéreo) o solo en el centro (MID, la voz principal)"));
        msBtn.onClick = [this] { setParam ("eq_ms", (int) val ("eq_ms") == 1 ? 0.0f : 1.0f); };
        undoBtn.onClick = [this] { proc.undoManager.undo(); };
        redoBtn.onClick = [this] { proc.undoManager.redo(); };
        prevBtn.onClick = [this] { stepPreset (-1); };
        nextBtn.onClick = [this] { stepPreset (1); };
        plusBtn.onClick = [this] { savePreset(); };
        plusBtn.setTooltip (U ("Guardar tus ajustes como preset"));
        assistBtn.onClick = [this] { openAssist(); };
        assistBtn.setTooltip (U ("AI ASSIST: la IA escucha tu voz y propone ajustes"));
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
    void setupCards()
    {
        dyn.styles.clear(); tone.styles.clear();
        for (int i = 0; i < TopVocalChainProcessor::v3DynNames().size(); ++i)
            dyn.styles.push_back ({ TopVocalChainProcessor::v3DynNames().getReference (i).toRawUTF8(), { { "x_dyn_mode", (float) i } } });
        for (int i = 0; i < TopVocalChainProcessor::v3ToneNames().size(); ++i)
            tone.styles.push_back ({ TopVocalChainProcessor::v3ToneNames().getReference (i).toRawUTF8(), { { "x_tone_mode", (float) i } } });
        dyn.modeParam = "x_dyn_mode"; tone.modeParam = "x_tone_mode";
        space.styles.clear(); sfx.styles.clear();
        for (int i = 0; i < TopVocalChainProcessor::v3SpaceNames().size(); ++i)
            space.styles.push_back ({ TopVocalChainProcessor::v3SpaceNames().getReference (i).toRawUTF8(), { { "rev_on", 1 }, { "x_space_mode", (float) i } } });
        for (int i = 0; i < TopVocalChainProcessor::v3SfxNames().size(); ++i)
            sfx.styles.push_back ({ TopVocalChainProcessor::v3SfxNames().getReference (i).toRawUTF8(), { { "sfx_on", 1 }, { "x_sfx_mode", (float) i } } });
        space.modeParam = "x_space_mode"; sfx.modeParam = "x_sfx_mode";
        dyn.defaultIndex = 0; tone.defaultIndex = 0; space.defaultIndex = 1; sfx.defaultIndex = 0;
        dyn.isOn = [this] { return val ("comp_on") > 0.5f; }; dyn.setOn = [this] (bool o) { setParam ("comp_on", o); };
        tone.isOn = [this] { return val ("eq_on") > 0.5f; }; tone.setOn = [this] (bool o) { setParam ("eq_on", o); };
        space.isOn = [this] { return val ("rev_on") > 0.5f; }; space.setOn = [this] (bool o) { setParam ("rev_on", o); };
        sfx.isOn = [this] { return val ("sfx_on") > 0.5f; }; sfx.setOn = [this] (bool o) { setParam ("sfx_on", o); };
        dyn.energy = [this] { return eDyn; }; tone.energy = [this] { return eTone; }; space.energy = [this] { return eSpace; }; sfx.energy = [this] { return eSfx; };
        for (auto* c : { &dyn, &tone, &space, &sfx }) c->clock = &clock;
        dyn.setTrim ("x_dyn_trim", {}); tone.setTrim ("air_trim", {}); space.setTrim ("rev_width", "WIDTH"); sfx.setTrim ("sfx_trim", {});
        dyn.setTooltip (U ("DYNAMICS: la estrella. Su corona crece cuando comprime. Lunas o flechas = estilo, power = encender, perilla = trim"));
        tone.setTooltip (U ("TONE: el planeta de bandas. Lunas o flechas = carácter del EQ"));
        space.setTooltip (U ("SPACE: el planeta con anillos. Lunas o flechas = tipo de espacio"));
        sfx.setTooltip (U ("SFX: el púlsar. Sus rayos crecen con la cantidad. Lunas o flechas = efecto"));
    }

    void resized() override
    {
        undoBtn.setBounds (276, 16, 64, 42); redoBtn.setBounds (344, 16, 64, 42);
        prevBtn.setBounds (686, 16, 42, 42); nextBtn.setBounds (732, 16, 42, 42);
        plusBtn.setBounds (782, 16, 42, 42);
        assistBtn.setBounds (898, 16, 54, 42); bypassBtn.setBounds (960, 16, 124, 42);
        Card* cards[] { &dyn, &tone, &space, &sfx };
        for (int i = 0; i < 4; ++i) cards[i]->setBounds (px (i), 74, 272, 180);
        // DYNAMICS
        gate.setBounds (16, 288, 44, 350);
        comp.setBounds (142, 262, 128, 152); ratioBox.setBounds (150, 416, 112, 30);
        deess.setBounds (142, 454, 128, 152); focusBox.setBounds (150, 610, 112, 30);
        // TONE
        toneLens.setBounds (eqLcd.toNearestInt());
        for (int i = 0; i < 4; ++i) eq[i]->setBounds (px (1) + 18 + i * 60, 402, 54, 160);
        msBtn.setBounds (px (1) + 206, 588, 56, 20);
        lcBox.setBounds (px (1) + 12, 614, 122, 30); hcBox.setBounds (px (1) + 138, 614, 122, 30);
        // SPACE
        spaceLens.setBounds (spLcd.toNearestInt());
        vrbDuck.setBounds ((int) spLcd.getX() + 6, (int) spLcd.getBottom() - 36, 114, 28);
        dlyDuck.setBounds ((int) spLcd.getCentreX() + 2, (int) spLcd.getBottom() - 36, 114, 28);
        reverb.setBounds (px (2) + 8, 402, 128, 158); delay.setBounds (px (2) + 136, 402, 128, 158);
        timeBox.setBounds (px (2) + 14, 566, 116, 30); rateBox.setBounds (px (2) + 142, 566, 92, 30); pingBtn.setBounds (px (2) + 236, 568, 30, 26);
        spaceTone.setBounds (px (2) + 40, 608, 192, 36);
        // SFX
        spcPost.setBounds (px (3) + 12, 268, 98, 28); fltPost.setBounds (px (3) + 162, 268, 98, 28);
        sfxAmt.setBounds (px (3) + 40, 300, 192, 196);
        enhancer.setBounds (px (3) + 56, 490, 160, 160);
        inKnob.setBounds (10, 657, 40, 40); outKnob.setBounds (W - 50, 657, 40, 40);
        if (assist) assist->setBounds (getLocalBounds().withSizeKeepingCentre (600, 440));
    }

    void paint (juce::Graphics& g) override
    {
        g.drawImageAt (sky, 0, 0);
        for (auto& s : twinkles)
        {
            const float a = std::pow (0.5f + 0.5f * std::sin (clock * s.sp + s.ph), 3.0f);
            if (a < 0.05f) continue;
            glow (g, { s.x, s.y }, s.s * 4.0f, juce::Colour (0xffcfd8ff), 0.5f * a);
            g.setColour (juce::Colours::white.withAlpha (a)); g.fillEllipse (s.x - s.s * 0.5f, s.y - s.s * 0.5f, s.s, s.s);
        }
        // ---- cabecera
        {
            logo.paint (g, { 40, 37 }, clock);
            g.setFont (spaced (11.0f, 0.55f)); g.setColour (C::dim);
            g.drawText ("TOP VOCAL", 74, 14, 190, 16, juce::Justification::centredLeft);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white, 74, 30, juce::Colour (0xffb9a8ff), 230, 56, false));
            g.setFont (spaced (27.0f, 0.30f)); g.drawText ("GALAXY", 72, 28, 200, 32, juce::Justification::centredLeft);
            glass (g, presetR, 21.0f, 0.75f);
            g.setFont (spaced (15.0f, 0.12f)); g.setColour (C::text);
            g.drawText (proc.getProgramName (proc.getCurrentProgram()), presetR.reduced (20, 0), juce::Justification::centredLeft, true);
        }
        // ---- paneles
        for (int i = 0; i < 4; ++i) glass (g, juce::Rectangle<float> ((float) px (i), 258, 272, 394));
        // DYNAMICS: escala, GR y DS
        g.setFont (spaced (11.5f, 0.2f)); g.setColour (C::dim);
        g.drawText ("GATE", 16, 266, 60, 18, juce::Justification::centredLeft);
        g.drawText ("GR", 80, 266, 30, 18, juce::Justification::centred);
        g.drawText ("DS", 104, 266, 30, 18, juce::Justification::centred);
        const float mTop = 300, mBot = 628;
        static const float marks[] { 0, -3, -6, -12, -24, -48, -96 };
        g.setFont (sans (10.5f));
        for (int i = 0; i < 7; ++i)
        {
            const float y = mTop + (mBot - mTop) * (float) i / 6.0f;
            g.setColour (C::dim); g.drawText ((marks[i] < 0 ? "-" : "") + juce::String ((int) std::abs (marks[i])), 58, (int) y - 7, 24, 14, juce::Justification::centred);
            g.setColour (juce::Colours::white.withAlpha (0.18f)); g.fillEllipse (128.0f, y - 1.0f, 2.0f, 2.0f);
        }
        vbar (g, { 35, mTop, 6, mBot - mTop }, dbTo01 (inShown), C::text.withAlpha (0.35f));
        vbar (g, { 92, mTop, 7, mBot - mTop }, 1.0f - dbTo01 (-std::abs (proc.meters.compGrDb.load())), C::dyn, true);
        vbar (g, { 116, mTop, 7, mBot - mTop }, 1.0f - dbTo01 (-std::abs (proc.meters.deessDb.load())), C::dyn.brighter (0.4f), true);
        // TONE
        g.setFont (spaced (12.0f, 0.22f)); g.setColour (C::dim);
        static const char* eqL[] { "LOW", "MID", "HIGH", "AIR+" };
        for (int i = 0; i < 4; ++i) g.drawText (eqL[i], px (1) + 10 + i * 60, 564, 70, 22, juce::Justification::centred);
        // SPACE: iconos del tono
        g.setColour (C::dim);
        { const float y = 626; juce::Path a; a.startNewSubPath ((float) px (2) + 14, y - 6); a.lineTo ((float) px (2) + 24, y - 6); a.lineTo ((float) px (2) + 32, y + 6); g.strokePath (a, juce::PathStrokeType (1.6f));
          juce::Path b; b.startNewSubPath ((float) px (2) + 240, y + 6); b.lineTo ((float) px (2) + 248, y - 6); b.lineTo ((float) px (2) + 258, y - 6); g.strokePath (b, juce::PathStrokeType (1.6f)); }
        // ---- pie
        g.setFont (spaced (12.0f, 0.25f)); g.setColour (C::text.withAlpha (0.85f));
        g.drawText ("INPUT", 58, 660, 70, 34, juce::Justification::centredLeft);
        g.drawText ("OUTPUT", 856, 660, 80, 34, juce::Justification::centredLeft);
        g.setFont (sans (12.0f)); g.setColour (C::dim);
        g.drawText ((val ("in_gain") >= 0 ? "+" : "") + juce::String (val ("in_gain"), 1) + " dB", 122, 660, 70, 34, juce::Justification::centredLeft);
        g.drawText ((val ("out_gain") >= 0 ? "+" : "") + juce::String (val ("out_gain"), 1) + " dB", 942, 660, 80, 34, juce::Justification::centredLeft);
        auto meter = [&] (float x0, float x1, float db)
        {
            const float y = 676, lit = dbTo01 (db);
            g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillRoundedRectangle (x0, y - 2, x1 - x0, 4, 2);
            if (lit > 0.002f)
            {
                juce::ColourGradient cg (C::tone, x0, y, C::warn, x1, y, false); cg.addColour (0.7, C::dyn);
                g.setGradientFill (cg); g.fillRoundedRectangle (x0, y - 2, (x1 - x0) * lit, 4, 2);
                glow (g, { x0 + (x1 - x0) * lit, y }, 9, lit > 0.85f ? C::warn : C::tone, 0.6f);
            }
        };
        meter (196, 420, inShown);
        meter (626, 846, outShown);
        g.setFont (spaced (11.0f, 0.35f)); g.setColour (C::dim);
        g.drawText ("DJ PAVA HM MUSIC", 430, 660, 210, 34, juce::Justification::centred);
    }
    void mouseUp (const juce::MouseEvent& e) override { if (presetR.contains (e.position)) choosePreset(); }

    void tick()
    {
        clock += 1.0f / 30.0f;
        spec.update (proc.tapPost, proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0);
        const float in = proc.meters.inLevelDb.load(), out = proc.meters.outLevelDb.load();
        inShown = in > inShown ? in : inShown - 1.5f;
        outShown = out > outShown ? out : outShown - 1.5f;
        const float lvl = juce::jlimit (0.0f, 1.0f, (outShown + 48.0f) / 48.0f);
        eDyn += (juce::jmin (1.0f, std::abs (proc.meters.compGrDb.load()) / 10.0f) - eDyn) * 0.25f;
        eTone += (lvl * 0.8f - eTone) * 0.2f;
        eSfx += (val ("x_sfx") / 100.0f * (0.35f + 0.65f * lvl) - eSfx) * 0.2f;
        eSpace += (val ("x_rev") / 100.0f * (0.35f + 0.65f * lvl) - eSpace) * 0.2f;
        for (auto* c : { &dyn, &tone, &space, &sfx }) c->advance();
        msBtn.setButtonText ((int) val ("eq_ms") == 1 ? "MID" : "ST");
        msBtn.setToggleState ((int) val ("eq_ms") == 1, juce::dontSendNotification);
        undoBtn.setEnabled (proc.undoManager.canUndo()); redoBtn.setEnabled (proc.undoManager.canRedo());
        repaint();
    }
    void openAssist();
};

//==============================================================================
// AI ASSIST: la IA escucha la voz y propone ajustes
struct AssistPanel : juce::Component
{
    TopVocalChainProcessor& proc;
    juce::TextButton apply { "APPLY" }, again { "AGAIN" }, close { "CLOSE" };
    std::function<void()> onClose;
    tvc::VoiceAnalysis::Report rep; bool shown = false;
    explicit AssistPanel (TopVocalChainProcessor& p) : proc (p)
    {
        for (auto* b : { &apply, &again, &close }) addAndMakeVisible (b);
        apply.setButtonText (U ("APLICAR")); again.setButtonText (U ("REPETIR")); close.setButtonText (U ("CERRAR"));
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
        g.setGradientFill (juce::ColourGradient (C::deep.brighter (0.3f), 0, 0, C::deep, 0, b.getHeight(), false)); g.fillRoundedRectangle (b, 12);
        g.setColour (C::space); g.drawRoundedRectangle (b.reduced (0.5f), 12, 1.4f);
        auto r = b.reduced (24, 18);
        g.setFont (spaced (22.0f)); g.setColour (C::space);
        g.drawText ("AI ASSIST", r.removeFromTop (30), juce::Justification::centredLeft);
        g.setFont (sans (12.5f)); g.setColour (C::dim);
        g.drawText (U ("La IA escucha tu voz y propone ajustes. Tú decides si los aplicas."), r.removeFromTop (20), juce::Justification::centredLeft);
        r.removeFromTop (14);
        if (proc.analysis.isActive())
        {
            g.setFont (sans (16.0f, true)); g.setColour (C::text);
            g.drawText (U ("Canta normalmente unos 8 segundos..."), r.removeFromTop (28), juce::Justification::centredLeft);
            auto bar = r.removeFromTop (10).withTrimmedRight (30);
            g.setColour (C::off); g.fillRoundedRectangle (bar, 5);
            g.setColour (C::space); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * proc.analysis.progress()), 5);
            return;
        }
        if (proc.analysis.isReady() && ! shown) { rep = proc.analysis.computeReport(); shown = true; }
        if (! shown) return;
        if (! rep.valid)
        {
            g.setFont (sans (15.0f)); g.setColour (C::text);
            g.drawFittedText (U ("No se detectó suficiente voz. Pulsa REPETIR y canta al menos 8 segundos."), r.removeFromTop (44).toNearestInt(), juce::Justification::centredLeft, 2);
            return;
        }
        auto left = r.removeFromLeft (220);
        auto hz = [] (float f) { return f >= 1000 ? juce::String (f / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz"; };
        auto item = [&] (const juce::String& l, const juce::String& v)
        {
            auto rr = left.removeFromTop (40);
            g.setFont (spaced (11.0f)); g.setColour (C::dim); g.drawText (l, rr.removeFromTop (14), juce::Justification::centredLeft);
            g.setFont (sans (15.5f, true)); g.setColour (C::text); g.drawText (v, rr, juce::Justification::centredLeft);
        };
        item (U ("VOZ"), rep.registro);
        item (U ("TONALIDAD"), TopVocalChainProcessor::keyNames()[rep.keyRoot] + (rep.minor ? U (" menor") : U (" mayor")));
        item (U ("RESONANCIA"), rep.cutResonance ? hz (rep.resonanceHz) : U ("Sin problema"));
        item (U ("SIBILANCIA"), rep.sibLabel + " (" + hz (rep.sibHz) + ")");
        item (U ("DINÁMICA"), rep.dynLabel);
        item (U ("RUIDO"), rep.noiseLabel);
        g.setFont (spaced (12.0f)); g.setColour (C::space);
        g.drawText (U ("RECOMENDACIONES"), r.removeFromTop (18), juce::Justification::centredLeft);
        for (auto& line : rep.recommendations)
        {
            auto rr = r.removeFromTop (36);
            g.setColour (C::space); g.fillEllipse (rr.getX(), rr.getY() + 6, 6, 6);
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
