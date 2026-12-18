#include "TopMixCheckEditor.h"
#include "T3AParts.h"
#include <map>
#include "UI/CacheEstatica.h"

using namespace tmcui;
using juce::Colour; namespace Colours = juce::Colours; using juce::Graphics; using juce::Path; using juce::Rectangle;
using Pt = juce::Point<float>;

namespace
{
    juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
    constexpr float pi = juce::MathConstants<float>::pi;

    // tintas de texto, series (validadas sobre el vidrio: azul y dorado) y estados (siempre con simbolo y texto)
    const Colour ink (0xffece6d8), inkDim (0xff9c968a), inkFaint (0xff5e5a54), engr (0xff232528);
    const Colour serNow (0xff4f9fe0), serAvg (0xffc98f2a);
    const Colour good (0xff5cc48a), warn (0xffe3a63c), bad (0xfff0583c), glassC (0xff111214);

    // ------------------------------------------------------------------ tipografia
    juce::String pickFont (std::initializer_list<const char*> names, const juce::String& fallback)
    {
        static const juce::StringArray all = juce::Font::findAllTypefaceNames();
        for (auto* n : names) if (all.contains (n, true)) return n;
        return fallback;
    }
    const juce::String& sansName() { static const juce::String n = pickFont ({ "Helvetica Neue", "Helvetica", "Arial", "Liberation Sans" }, juce::Font::getDefaultSansSerifFontName()); return n; }
    const juce::String& wideName() { static const juce::String n = pickFont ({ "Eurostile", "Microgramma", "Arial Black", "Helvetica Neue", "Arial", "Liberation Sans" }, sansName()); return n; }
    const juce::String& serifName() { static const juce::String n = pickFont ({ "Didot", "Bodoni 72", "Georgia", "Times New Roman", "Liberation Serif", "DejaVu Serif" }, sansName()); return n; }
    const juce::String& monoName() { static const juce::String n = pickFont ({ "SF Mono", "Menlo", "Consolas", "DejaVu Sans Mono", "Liberation Mono" }, sansName()); return n; }
    float capRatio (const juce::String& name, int style)
    {
        static std::map<juce::String, float> ratioMap;
        const juce::String key = name + juce::String (style);
        auto it = ratioMap.find (key);
        if (it != ratioMap.end()) return it->second;
        juce::GlyphArrangement ga; ga.addLineOfText (juce::Font (juce::FontOptions (name, 100.0f, style)), "H", 0, 0);
        Path p; ga.createPath (p);
        const float r = juce::jmax (0.3f, p.getBounds().getHeight() / 100.0f);
        ratioMap[key] = r; return r;
    }
    juce::Font capFont (const juce::String& name, int style, float cap) { return juce::Font (juce::FontOptions (name, cap / capRatio (name, style), style)); }
    float capOf (const juce::Font& f) { return f.getHeight() * capRatio (f.getTypefaceName(), f.getStyleFlags() & juce::Font::bold ? juce::Font::bold : juce::Font::plain); }
    juce::Font sans (float cap, bool bold = false) { return capFont (sansName(), bold ? juce::Font::bold : juce::Font::plain, cap); }
    juce::Font num (float cap) { return capFont (sansName(), juce::Font::plain, cap); }
    juce::Font wide (float cap) { return capFont (wideName(), juce::Font::bold, cap); }
    juce::Font serif (float cap) { return capFont (serifName(), juce::Font::plain, cap); }
    // texto como trazado; align: 0 centro, -1 izquierda, 1 derecha
    Path textPath (const juce::String& t, float x, float y, const juce::Font& f, float track = 0.0f, int align = 0)
    {
        juce::GlyphArrangement ga; ga.addLineOfText (f.withExtraKerningFactor (track), t, 0, 0);
        Path p; ga.createPath (p);
        const auto b = p.getBounds();
        const float ax = align == 0 ? x - b.getCentreX() : align < 0 ? x - b.getX() : x - b.getRight();
        p.applyTransform (juce::AffineTransform::translation (ax, y - b.getCentreY()));
        return p;
    }
    // texto alineado por su linea base (para numeros que cambian: no "saltan")
    void textBase (Graphics& g, const juce::String& t, float x, float base, const juce::Font& f, int align = -1, float track = 0.0f)
    {
        const auto ff = f.withExtraKerningFactor (track);
        g.setFont (ff);
        const float w = juce::GlyphArrangement::getStringWidth (ff, t);
        const float x0 = align == 0 ? x - 0.5f * w : align < 0 ? x : x - w;
        juce::GlyphArrangement ga; ga.addLineOfText (ff, t, x0, base);
        ga.draw (g);
    }
    void textAt (Graphics& g, const juce::String& t, float x, float y, const juce::Font& f, float track = 0.0f, int align = 0)
    {
        const auto ff = f.withExtraKerningFactor (track);
        g.setFont (ff);
        const float w = juce::GlyphArrangement::getStringWidth (ff, t);
        const float x0 = align == 0 ? x - 0.5f * w : align < 0 ? x : x - w;
        juce::GlyphArrangement ga; ga.addLineOfText (ff, t, x0, y + 0.5f * capOf (f));
        ga.draw (g);
    }
    void engrave (Graphics& g, const juce::String& t, float x, float y, const juce::Font& f, float track = 0.08f, int align = 0)
    {
        g.setColour (Colours::white.withAlpha (0.42f)); textAt (g, t, x, y + 0.8f, f, track, align);
        g.setColour (engr); textAt (g, t, x, y, f, track, align);
    }
    juce::String fixed (float v, int dec) { return dec == 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, dec); }
    juce::String sgn (float v, int dec) { const juce::String t = fixed (v, dec); return (t.getFloatValue() > 0.0f ? "+" : "") + t; }
    juce::String fmtDb (float v, int dec = 1) { return v < -99.0f ? U ("—") : (v > 0.05f ? "+" : "") + juce::String (v, dec); }
    juce::String mmss (float t) { const int s = (int) std::max (0.0f, t); return juce::String (s / 60).paddedLeft ('0', 2) + ":" + juce::String (s % 60).paddedLeft ('0', 2); }

    // ------------------------------------------------------------------ geometria
    const Rectangle<float> lcdR { 470, 16, 330, 34 };
    const Rectangle<float> sonR { 52, 74, 520, 350 }, pkR { 584, 74, 250, 350 }, stR { 846, 74, 300, 350 }, tnR { 1158, 74, 290, 350 };
    const Rectangle<float> avR { 52, 436, 1396, 52 }, spR { 52, 500, 1396, 378 }, mnR { 52, 74, 1396, 104 };
    // sonoridad
    Rectangle<float> histR() { return { sonR.getX() + 24.0f, sonR.getY() + 232.0f, sonR.getWidth() - 74.0f, 100.0f }; }
    Rectangle<float> rulerR() { return { sonR.getX() + 24.0f, sonR.getY() + 128.0f, sonR.getWidth() - 48.0f, 10.0f }; }
    // picos
    Rectangle<float> pkBar (int c) { return { pkR.getX() + 168.0f + 30.0f * (float) c, pkR.getY() + 44.0f, 18.0f, pkR.getHeight() - 74.0f }; }
    // estereo
    constexpr float gonR = 70.0f;
    Pt gonC() { return { stR.getX() + 90.0f, stR.getY() + 120.0f }; }
    Rectangle<float> corrR() { return { stR.getX() + 18.0f, stR.getY() + 222.0f, stR.getWidth() - 36.0f, 10.0f }; }
    // balance tonal
    Rectangle<float> tnCol (int b) { return { tnR.getX() + 30.0f + 64.0f * (float) b, tnR.getY() + 46.0f, 38.0f, 186.0f }; }
    constexpr float tnRange = 12.0f;
    // espectro
    Rectangle<float> spG() { return { spR.getX() + 58.0f, spR.getY() + 58.0f, spR.getWidth() - 80.0f, spR.getHeight() - 92.0f }; }
    constexpr float spTop = 0.0f, spBot = -84.0f;
    float fToX (const Rectangle<float>& g, float f) { return g.getX() + g.getWidth() * (std::log10 (juce::jlimit (20.0f, 20000.0f, f)) - std::log10 (20.0f)) / 3.0f; }
    float xToF (const Rectangle<float>& g, float x) { return std::pow (10.0f, std::log10 (20.0f) + 3.0f * juce::jlimit (0.0f, 1.0f, (x - g.getX()) / g.getWidth())); }
    float dbToY (const Rectangle<float>& g, float db, float top, float bot) { return g.getY() + g.getHeight() * (top - juce::jlimit (bot, top, db)) / (top - bot); }
    double bandLo (int b) { return 20.0 * std::pow (2.0, (double) b / 6.0); }
    double bandHi (int b) { return 20.0 * std::pow (2.0, (double) (b + 1) / 6.0); }

    // ------------------------------------------------------------------ render del frente (uno por vista)
    std::vector<float> maskOf (int w, int h, float k, const std::function<void (Graphics&)>& draw, int r)
    {
        juce::Image m (juce::Image::SingleChannel, w, h, true);
        { Graphics g (m); g.addTransform (juce::AffineTransform::scale (k)); g.setColour (Colours::white); draw (g); }
        std::vector<float> a ((size_t) (w * h)), t ((size_t) (w * h));
        { juce::Image::BitmapData bd (m, juce::Image::BitmapData::readOnly); for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) a[(size_t) (y * w + x)] = bd.getPixelColour (x, y).getFloatAlpha(); }
        for (int pass = 0; pass < (r > 0 ? 2 : 0); ++pass)
        {
            for (int y = 0; y < h; ++y) { float acc = 0; for (int x = -r; x < w + r; ++x) { if (x + r < w) acc += a[(size_t) (y * w + x + r)]; if (x - r - 1 >= 0) acc -= a[(size_t) (y * w + x - r - 1)]; if (x >= 0 && x < w) t[(size_t) (y * w + x)] = acc / (float) (2 * r + 1); } }
            for (int x = 0; x < w; ++x) { float acc = 0; for (int y = -r; y < h + r; ++y) { if (y + r < h) acc += t[(size_t) ((y + r) * w + x)]; if (y - r - 1 >= 0) acc -= t[(size_t) ((y - r - 1) * w + x)]; if (y >= 0 && y < h) a[(size_t) (y * w + x)] = acc / (float) (2 * r + 1); } }
        }
        return a;
    }
    std::vector<Rectangle<float>> windowsFor (int view)
    {
        std::vector<Rectangle<float>> w { lcdR };
        if (view == 0) w.push_back (mnR);
        else { for (auto r : { sonR, pkR, stR, tnR, avR }) w.push_back (r); if (view == 2) w.push_back (spR); }
        return w;
    }
    juce::Image renderPlate (int view)
    {
        constexpr float k = 1.25f;
        const int H = Content::heightFor (view);
        const int iw = (int) ((float) Content::W * k), ih = (int) ((float) H * k);
        const auto wins = windowsFor (view);
        auto shapes = [wins] (Graphics& g, float grow) { for (auto r : wins) g.fillRoundedRectangle (r.expanded (grow), 7.0f + grow); };
        const auto glassM = maskOf (iw, ih, k, [&] (Graphics& g) { shapes (g, 0.0f); }, 1);
        const auto bezelM = maskOf (iw, ih, k, [&] (Graphics& g) { shapes (g, 5.0f); }, 2);
        const auto innerSh = maskOf (iw, ih, k, [&] (Graphics& g) { shapes (g, -4.0f); }, 5);
        const float Hf = (float) H;
        const Pt screws[] { { 46, 12 }, { 1454, 12 }, { 46, Hf - 12 }, { 1454, Hf - 12 } };
        const float cx = (float) iw * 0.5f, cy = (float) ih * 0.5f;
        auto fn = [&] (float rx, float ry)
        {
            const float px = rx + cx, py = ry + cy;
            const int ix = juce::jlimit (0, iw - 1, (int) px), iy = juce::jlimit (0, ih - 1, (int) py);
            const size_t i = (size_t) (iy * iw + ix);
            const float X = px / k, Y = py / k;
            r3d::Sample s;
            if (X < 36.0f || X > 1464.0f)
            {
                // nogal aceitado
                const float lx = X < 36.0f ? X : 1500.0f - X;
                const float warp = 7.0f * r3d::fbm (px * 0.004f, py * 0.0012f, 801 + (X < 36 ? 0 : 9), 4);
                const float ring = 0.5f + 0.5f * std::sin ((lx * 0.35f + warp * 1.6f) * 2.0f + 3.0f * r3d::fbm (px * 0.015f, py * 0.0016f, 803, 3));
                const float fig = r3d::fbm (px * 0.03f, py * 0.004f, 805, 3);
                const float pore = r3d::hash ((int) (px * 0.7f), (int) (py * 0.18f), 807) > 0.93f ? 1.0f : 0.0f;
                const float t = 0.62f + 0.42f * ring * ring * ring + 0.22f * fig;
                r3d::Mat w = r3d::srgb (0.42f * t, 0.245f * t, 0.13f * t, 0, 0.48f + 0.12f * ring); w.f0 = 0.04f;
                w.r *= 1.0f - 0.35f * pore; w.g *= 1.0f - 0.35f * pore; w.b *= 1.0f - 0.35f * pore;
                s.m = w;
                const float edge = std::min (lx, 36.0f - lx);
                s.h = 6.0f * r3d::fillet (edge + 1.0f, 9.0f) + 0.15f * ring - 0.3f * pore - (lx > 33.5f ? 2.0f * (lx - 33.5f) : 0.0f);
                return s;
            }
            // aluminio cepillado
            const float brush = r3d::vnoise (px * 0.0025f, py * 1.1f, 811) * 0.6f + r3d::vnoise (px * 0.011f, py * 2.3f, 813) * 0.4f;
            const float cloud = r3d::fbm (px * 0.0018f, py * 0.0030f, 815, 3);
            const float t = 0.92f + 0.09f * (brush - 0.5f) + 0.05f * (cloud - 0.5f);
            r3d::Mat m = r3d::srgb (0.70f * t, 0.705f * t, 0.715f * t, 0, 0.46f + 0.14f * (brush - 0.5f)); m.f0 = 0.16f;
            s.m = m;
            float h = 2.0f + 0.05f * (brush - 0.5f);
            const float de = std::min (X - 36.0f, 1464.0f - X), yd = std::min (Y, Hf - Y);
            if (de < 3.0f) h -= 1.2f * (1.0f - de / 3.0f);
            if (yd < 3.0f) h -= 1.2f * (1.0f - yd / 3.0f);
            if (bezelM[i] > 0) { r3d::Mat b = r3d::srgb (0.035f, 0.036f, 0.04f, 0, 0.55f); b.f0 = 0.06f; s.m = t3p::mixM (s.m, b, bezelM[i]); h += 1.6f * bezelM[i]; }
            if (glassM[i] > 0)
            {
                r3d::Mat gl = r3d::srgb (0.010f, 0.011f, 0.012f, 0, 0.96f); gl.f0 = 0.05f;
                const float sh = 1.0f - 0.6f * (1.0f - innerSh[i]);
                gl.r *= sh; gl.g *= sh; gl.b *= sh;
                s.m = t3p::mixM (s.m, gl, glassM[i]);
                h = h * (1.0f - glassM[i]) + 0.6f * glassM[i];
            }
            for (Pt c : screws)
            {
                const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = 5.0f * k;
                if (dx * dx + dy * dy < (R + 1) * (R + 1)) { auto q = t3p::phillips (dx, dy, R); q.m.r = q.m.r * 0.4f + 0.25f; q.m.g = q.m.g * 0.4f + 0.25f; q.m.b = q.m.b * 0.4f + 0.26f; q.m.metal = 1; s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; }
            }
            s.h = h; return s;
        };
        return r3d::render (iw, ih, fn);
    }
    std::map<juce::String, juce::Image>& cache() { static std::map<juce::String, juce::Image> c; AHM_VACIAR_AL_CERRAR ([] { c.clear(); }); return c; }
    const juce::Image& keyImage (int w, int h, bool pressed)
    {
        const juce::String key = "K" + juce::String (w) + "x" + juce::String (h) + (pressed ? "d" : "u");
        auto& c = cache();
        auto it = c.find (key);
        if (it != c.end()) return it->second;
        auto img = r3d::render (w, h, [=] (float x, float y) { return t3p::squareKey (x, y, (float) w * 0.5f - 3.0f, (float) h * 0.5f - 3.0f, pressed); },
                                { 0, pressed ? 1.0f : 2.5f, 3.0f, 0.55f, 2.0f, 0.45f });
        return c[key] = img;
    }
    // titulo de una pantalla (tinta tenue, en mayusculas como en los equipos)
    void panelTitle (Graphics& g, const Rectangle<float>& r, const juce::String& t)
    {
        g.setColour (inkDim); textAt (g, t, r.getX() + 16.0f, r.getY() + 18.0f, sans (6.2f, true), 0.14f, -1);
    }
    // ficha de estado: simbolo + texto (nunca solo color)
    float chip (Graphics& g, float xRight, float y, const juce::String& t, Colour c)
    {
        const auto p = textPath (t, 0, 0, sans (5.8f, true), 0.08f, -1);
        const float w = p.getBounds().getWidth() + 18.0f;
        const Rectangle<float> r (xRight - w, y - 10.0f, w, 20.0f);
        g.setColour (c.withAlpha (0.14f)); g.fillRoundedRectangle (r, 4.0f);
        g.setColour (c.withAlpha (0.8f)); g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
        g.setColour (c); g.fillPath (p, juce::AffineTransform::translation (r.getX() + 9.0f, y - p.getBounds().getCentreY()));
        return w;
    }
    void dashed (Graphics& g, float x0, float y0, float x1, float y1, Colour c, float w = 1.0f)
    {
        Path l; l.startNewSubPath (x0, y0); l.lineTo (x1, y1);
        const float d[] { 4.0f, 3.0f }; Path o; juce::PathStrokeType (w).createDashedStroke (o, l, d, 2);
        g.setColour (c); g.fillPath (o);
    }
}

// =====================================================================================================
Look::Look()
{
    setColour (juce::PopupMenu::backgroundColourId, Colour (0xff17181a));
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (0xff23384d));
    setColour (juce::PopupMenu::headerTextColourId, inkDim);
    setColour (juce::TooltipWindow::backgroundColourId, Colour (0xff17181a));
    setColour (juce::TooltipWindow::textColourId, ink);
}

void Key::paint (Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight();
    const bool on = isOn != nullptr && isOn();
    const juce::String t = label ? label() : juce::String();
    if (glass)
    {
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (on ? serNow.withAlpha (0.20f) : Colours::white.withAlpha (held ? 0.10f : 0.04f)); g.fillRoundedRectangle (r, 4.0f);
        g.setColour (on ? serNow : inkFaint); g.drawRoundedRectangle (r, 4.0f, 1.0f);
        g.setColour (on ? ink : inkDim); textAt (g, t, w * 0.5f, h * 0.5f, sans (5.6f, true), 0.08f);
        return;
    }
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (keyImage ((int) w * 2, (int) h * 2, held), getLocalBounds().toFloat());
    const float cx = w * 0.5f, cy = h * 0.5f + (held ? 0.8f : 0.0f);
    g.setColour (on ? warn : Colour (0xffc9c0ad));
    if (arrowLeft || arrowRight)
    {
        Path p; const float s = 5.0f;
        if (arrowLeft) p.addTriangle (cx - s, cy, cx + s * 0.7f, cy - s, cx + s * 0.7f, cy + s);
        else p.addTriangle (cx + s, cy, cx - s * 0.7f, cy - s, cx - s * 0.7f, cy + s);
        g.fillPath (p); return;
    }
    if (gear)
    {
        Path p; const int teeth = 8; const float r0 = 6.5f, r1 = 8.5f;
        for (int i = 0; i < teeth * 2; ++i)
        {
            const float a0 = (float) i * pi / teeth, a1 = (float) (i + 1) * pi / teeth, r = (i % 2 == 0) ? r1 : r0;
            const Pt p0 (cx + r * std::cos (a0 + 0.08f), cy + r * std::sin (a0 + 0.08f)), p1 (cx + r * std::cos (a1 - 0.08f), cy + r * std::sin (a1 - 0.08f));
            if (i == 0) p.startNewSubPath (p0); else p.lineTo (p0);
            p.lineTo (p1);
        }
        p.closeSubPath();
        p.addEllipse (cx - 2.8f, cy - 2.8f, 5.6f, 5.6f); p.setUsingNonZeroWinding (false);
        g.fillPath (p); return;
    }
    const bool lamp = on && w > 60.0f;
    if (lamp) { g.setColour (warn.withAlpha (0.35f)); g.fillEllipse (6.0f, cy - 5.0f, 10.0f, 10.0f); g.setColour (warn); g.fillEllipse (8.4f, cy - 2.6f, 5.2f, 5.2f); g.setColour (warn); }
    textAt (g, t, cx + (lamp ? 4.0f : 0.0f), cy, sans (5.8f, true), 0.1f);
}

DragBox::DragBox (juce::AudioProcessorValueTreeState& s, const juce::String& pid, std::function<juce::String (float)> f, std::vector<float> m)
    : st (s), id (pid), fmt (std::move (f)), menu (std::move (m)) { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
void DragBox::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (Colours::white.withAlpha (isMouseOver() ? 0.09f : 0.05f)); g.fillRoundedRectangle (r, 4.0f);
    g.setColour (inkFaint); g.drawRoundedRectangle (r, 4.0f, 1.0f);
    g.setColour (ink); textAt (g, fmt (st.getRawParameterValue (id)->load()), r.getCentreX() - 4.0f, r.getCentreY(), num (r.getHeight() * 0.36f));
    g.setColour (inkFaint);
    Path a; const float x = r.getRight() - 8.0f, y = r.getCentreY();
    a.addTriangle (x - 3, y - 2, x + 3, y - 2, x, y - 6); a.addTriangle (x - 3, y + 2, x + 3, y + 2, x, y + 6);
    g.fillPath (a);
}
void DragBox::setV (float v) { if (auto* p = st.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); }
void DragBox::mouseDown (const juce::MouseEvent&) { startV = st.getRawParameterValue (id)->load(); dragged = false; if (auto* p = st.getParameter (id)) p->beginChangeGesture(); }
void DragBox::mouseDrag (const juce::MouseEvent& e)
{
    if (std::abs (e.getDistanceFromDragStartY()) > 2) dragged = true;
    if (dragged) { auto* p = st.getParameter (id); const auto rg = p->getNormalisableRange(); setV (rg.snapToLegalValue (startV - 0.1f * (float) e.getDistanceFromDragStartY() / 2.0f)); repaint(); }
}
void DragBox::mouseUp (const juce::MouseEvent&)
{
    if (auto* p = st.getParameter (id)) p->endChangeGesture();
    if (dragged || menu.empty()) return;
    juce::PopupMenu m; const float cur = st.getRawParameterValue (id)->load();
    for (size_t i = 0; i < menu.size(); ++i) m.addItem ((int) i + 1, fmt (menu[i]), true, std::abs (menu[i] - cur) < 0.05f);
    juce::Component::SafePointer<DragBox> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r) { if (safe != nullptr && r > 0) { safe->setV (safe->menu[(size_t) r - 1]); safe->repaint(); } });
}
void DragBox::mouseDoubleClick (const juce::MouseEvent&) { if (auto* p = st.getParameter (id)) { p->setValueNotifyingHost (p->getDefaultValue()); repaint(); } }
void DragBox::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    auto* p = st.getParameter (id); const auto rg = p->getNormalisableRange();
    setV (rg.snapToLegalValue (st.getRawParameterValue (id)->load() + (w.deltaY > 0 ? 0.1f : -0.1f))); repaint();
}

// =====================================================================================================
Content::Content (TopMixCheckProcessor& p)
    : proc (p),
      targetBox (p.apvts, "target", [] (float v) { return juce::String (v, 1); }, { -6, -7, -8, -9, -10, -11, -12, -13, -14, -16, -18, -23, -24 }),
      tolBox (p.apvts, "tol", [] (float v) { return U ("±") + juce::String (v, 1); }, { 0.5f, 1.0f, 1.5f, 2.0f, 3.0f }),
      tpBox (p.apvts, "tpLimit", [] (float v) { return juce::String (v, 1); }, { 0.0f, -0.1f, -0.3f, -0.5f, -1.0f, -1.5f, -2.0f, -3.0f })
{
    bufL.assign (2 * 8192, 0.0f); bufR.assign (2 * 8192, 0.0f); win.resize (8192);
    for (int i = 0; i < 8192; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (2.0f * pi * (float) i / 8191.0f);
    specNow.fill (-120.0f); specSide.fill (-120.0f); specAvg.fill (-120.0f);
    // teclas del encabezado
    prevKey.arrowLeft = true; nextKey.arrowRight = true;
    prevKey.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n); repaint(); };
    nextKey.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % proc.getNumPrograms()); repaint(); };
    const char* vEs[] { "MÍNIMA", "ESTÁNDAR", "PRECISIÓN" }; const char* vEn[] { "MINIMAL", "STANDARD", "PRECISION" };
    for (int v = 0; v < 3; ++v)
    {
        auto* k = viewKeys.add (new Key());
        k->label = [this, v, vEs, vEn] { return tr (vEs[v], vEn[v]); };
        k->isOn = [this, v] { return proc.view.load() == v; };
        k->onClick = [this, v] { proc.view = v; applyView(); if (onViewChanged) onViewChanged(); };
        addAndMakeVisible (k);
    }
    esKey.label = [] { return juce::String ("ES"); }; enKey.label = [] { return juce::String ("EN"); };
    esKey.isOn = [this] { return proc.lang.load() == 0; }; enKey.isOn = [this] { return proc.lang.load() == 1; };
    esKey.onClick = [this] { proc.lang = 0; applyView(); repaint(); }; enKey.onClick = [this] { proc.lang = 1; applyView(); repaint(); };
    gearKey.gear = true; gearKey.onClick = [this] { showGear(); };
    resetKey.label = [this] { return tr ("REINICIAR", "RESET"); };
    resetKey.onClick = [this] { proc.requestReset(); avgSum.fill (0.0); avgN = 0; specAvg.fill (-120.0f); repaint(); };
    // teclas de vidrio
    for (Key* k : { &adviceKey, &captureKey, &histKey, &dismissKey, &lrKey, &msKey }) k->glass = true;
    adviceKey.label = [this]
    {
        float d = 0; const int b = worstBand (d);
        const char* es[] { "REVISAR GRAVES", "REVISAR MEDIOS", "REVISAR M. ALTOS", "REVISAR BRILLO" }; const char* en[] { "CHECK LOWS", "CHECK MIDS", "CHECK HIGH MIDS", "CHECK AIR" };
        return b < 0 ? tr ("TODO EN RANGO", "ALL IN RANGE") : tr (es[b], en[b]);
    };
    adviceKey.isOn = [this] { float d = 0; return worstBand (d) >= 0; };
    adviceKey.onClick = [this] { showAdvice(); };
    captureKey.label = [this] { return proc.capturing.load() ? tr ("LISTO ", "DONE ") + mmss (proc.captureSecs.load()) : tr ("CAPTURAR REF.", "CAPTURE REF."); };
    captureKey.isOn = [this] { return proc.capturing.load(); };
    captureKey.onClick = [this] { if (proc.capturing.load()) proc.stopCapture(); else { capSum.fill (0.0); capN = 0; proc.startCapture(); } repaint(); };
    histKey.label = [this] { return tr ("HISTORIAL", "HISTORY"); };
    histKey.onClick = [this] { showHistory(); };
    dismissKey.label = [this] { return tr ("DESCARTAR", "DISMISS"); };
    dismissKey.onClick = [this] { proc.dismissedUpTo = proc.events.written(); repaint(); };
    lrKey.label = [] { return juce::String ("L+R"); }; msKey.label = [] { return juce::String ("M/S"); };
    lrKey.isOn = [this] { return proc.specMode.load() == 0; }; msKey.isOn = [this] { return proc.specMode.load() == 1; };
    lrKey.onClick = [this] { proc.specMode = 0; repaint(); }; msKey.onClick = [this] { proc.specMode = 1; repaint(); };
    for (juce::Component* c : std::initializer_list<juce::Component*> { &prevKey, &nextKey, &esKey, &enKey, &gearKey, &resetKey, &adviceKey, &captureKey, &histKey, &dismissKey, &lrKey, &msKey, &targetBox, &tolBox, &tpBox })
        addAndMakeVisible (c);
    applyView();
}

juce::String Content::tr (const char* es, const char* en) const { return U (proc.lang.load() == 1 ? en : es); }

void Content::applyView()
{
    const int v = proc.view.load();
    if (! plates[(size_t) v].isValid()) plates[(size_t) v] = renderPlate (v);
    setSize (W, heightFor (v));
    const bool full = v > 0;
    for (juce::Component* c : std::initializer_list<juce::Component*> { &adviceKey, &captureKey, &histKey, &dismissKey, &targetBox, &tolBox, &tpBox }) c->setVisible (full);
    lrKey.setVisible (v == 2); msKey.setVisible (v == 2);
    // ayudas (en el idioma elegido)
    prevKey.setTooltip (tr ("Meta anterior", "Previous target")); nextKey.setTooltip (tr ("Meta siguiente", "Next target"));
    viewKeys[0]->setTooltip (tr ("Vista mínima: lo esencial en una franja", "Minimal view: the essentials in one strip"));
    viewKeys[1]->setTooltip (tr ("Vista estándar: todos los medidores", "Standard view: all meters"));
    viewKeys[2]->setTooltip (tr ("Precisión: agrega el espectro con promedio y referencia", "Precision: adds the spectrum with average and reference"));
    gearKey.setTooltip (tr ("Ajustes: referencia tonal y captura", "Settings: tonal reference and capture"));
    resetKey.setTooltip (tr ("Empieza a medir de cero (integrado, máximos, clips y avisos)", "Start measuring from zero (integrated, maxima, clips and warnings)"));
    targetBox.setTooltip (tr ("Meta de sonoridad (LUFS integrados). Arrastra, usa la rueda o haz clic para elegir.", "Loudness target (integrated LUFS). Drag, scroll or click to pick."));
    tolBox.setTooltip (tr ("Cuánto se puede alejar de la meta y seguir bien (LU)", "How far from the target is still fine (LU)"));
    tpBox.setTooltip (tr ("Límite de true peak: si se pasa, aparece un aviso", "True peak limit: going over raises a warning"));
    adviceKey.setTooltip (tr ("Qué hacer con la banda que más se sale de la referencia", "What to do about the band furthest from the reference"));
    captureKey.setTooltip (tr ("Pon una canción de referencia y captura su balance tonal: queda como tu meta", "Play a reference song and capture its tonal balance: it becomes your target"));
    histKey.setTooltip (tr ("Todos los avisos con el minuto de la canción", "All warnings with the song time"));
    dismissKey.setTooltip (tr ("Borra los avisos de la pantalla", "Clear warnings from the screen"));
    lrKey.setTooltip (tr ("Espectro de la mezcla (L+R)", "Mix spectrum (L+R)")); msKey.setTooltip (tr ("Espectro del centro (M) y los lados (S)", "Mid (M) and side (S) spectrum"));
    resized();
    repaint();
}

void Content::resized()
{
    prevKey.setBounds (430, 20, 34, 26); nextKey.setBounds (806, 20, 34, 26);
    viewKeys[0]->setBounds (866, 20, 94, 26); viewKeys[1]->setBounds (964, 20, 104, 26); viewKeys[2]->setBounds (1072, 20, 108, 26);
    esKey.setBounds (1196, 20, 36, 26); enKey.setBounds (1236, 20, 36, 26); gearKey.setBounds (1278, 20, 36, 26); resetKey.setBounds (1320, 20, 126, 26);
    targetBox.setBounds ((int) sonR.getX() + 380, (int) sonR.getY() + 40, 82, 30);
    tolBox.setBounds ((int) sonR.getX() + 380, (int) sonR.getY() + 76, 82, 24);
    tpBox.setBounds ((int) pkR.getX() + 16, (int) pkR.getY() + 212, 86, 28);
    adviceKey.setBounds ((int) tnR.getX() + 12, (int) tnR.getY() + 312, 160, 28);
    captureKey.setBounds ((int) tnR.getX() + 178, (int) tnR.getY() + 312, 100, 28);
    histKey.setBounds ((int) avR.getRight() - 218, (int) avR.getY() + 12, 104, 28);
    dismissKey.setBounds ((int) avR.getRight() - 108, (int) avR.getY() + 12, 96, 28);
    lrKey.setBounds ((int) spR.getRight() - 150, (int) spR.getY() + 10, 64, 24);
    msKey.setBounds ((int) spR.getRight() - 80, (int) spR.getY() + 10, 64, 24);
}

// ------------------------------------------------------------------ analisis de la pantalla
void Content::analyse()
{
    const int N = 8192;
    const int pos = proc.scopePos.load (std::memory_order_acquire);
    float pk = 0.0f;
    for (int i = 0; i < N; ++i)
    {
        const int k = (pos - N + i) & (TopMixCheckProcessor::scopeSize - 1);
        const float l = proc.scopeL[(size_t) k], r = proc.scopeR[(size_t) k];
        if (proc.specMode.load() == 1) { bufL[(size_t) i] = 0.5f * (l + r) * win[(size_t) i]; bufR[(size_t) i] = 0.5f * (l - r) * win[(size_t) i]; }
        else { bufL[(size_t) i] = l * win[(size_t) i]; bufR[(size_t) i] = r * win[(size_t) i]; }
        if (i >= N - 2048) pk = std::max ({ pk, std::abs (l), std::abs (r) });
    }
    // puntos del vectorscopio (los ultimos 2048 pares), con ganancia automatica suave
    {
        dots.clear();
        const float g = 0.92f / std::max (0.08f, pk);
        for (int i = N - 2048; i < N; i += 2)
        {
            const int k = (pos - N + i) & (TopMixCheckProcessor::scopeSize - 1);
            const float l = proc.scopeL[(size_t) k] * g, r = proc.scopeR[(size_t) k] * g;
            dots.push_back ({ (r - l) * 0.7071f, (l + r) * 0.7071f });
        }
    }
    std::fill (bufL.begin() + N, bufL.end(), 0.0f); std::fill (bufR.begin() + N, bufR.end(), 0.0f);
    fft.performFrequencyOnlyForwardTransform (bufL.data());
    fft.performFrequencyOnlyForwardTransform (bufR.data());
    const double binHz = proc.rate() / N, norm = 1.0 / (1.5 * (N / 4.0) * (N / 4.0));
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const float dt = lastT > 0 ? (float) juce::jlimit (0.001, 0.2, now - lastT) : 0.033f;
    lastT = now;
    auto bandPow = [&] (const std::vector<float>& m, int b)
    {
        const double lo = bandLo (b), hi = bandHi (b), i0 = lo / binHz, i1 = hi / binHz;
        if (i1 - i0 < 2.0)
        {
            const double c = std::sqrt (lo * hi) / binHz; const int k = juce::jlimit (1, N / 2 - 2, (int) c); const double fr = c - k;
            const double p = (1 - fr) * (double) m[(size_t) k] * m[(size_t) k] + fr * (double) m[(size_t) k + 1] * m[(size_t) k + 1];
            return p * (i1 - i0) * norm;
        }
        double s = 0;
        for (int k = juce::jlimit (1, N / 2, (int) std::ceil (i0)); k < juce::jlimit (1, N / 2, (int) std::ceil (i1)); ++k) s += (double) m[(size_t) k] * m[(size_t) k];
        return s * norm;
    };
    const bool ms = proc.specMode.load() == 1, live = proc.playing.load() && proc.signal.load();
    if (proc.measuredSecs.load() < lastMeasured) { avgSum.fill (0.0); avgN = 0; }
    lastMeasured = proc.measuredSecs.load();
    const bool cap = proc.capturing.load();
    for (int b = 0; b < specBands; ++b)
    {
        const double pl = bandPow (bufL, b), pr = bandPow (bufR, b);
        const double p = ms ? pl : 0.5 * (pl + pr);
        const float db = (float) (10.0 * std::log10 (p + 1e-14));
        specNow[(size_t) b] = db > specNow[(size_t) b] ? db : std::max (db, specNow[(size_t) b] - 18.0f * dt);
        if (ms) { const float ds = (float) (10.0 * std::log10 (pr + 1e-14)); specSide[(size_t) b] = ds > specSide[(size_t) b] ? ds : std::max (ds, specSide[(size_t) b] - 18.0f * dt); }
        if (live && ! ms) { avgSum[(size_t) b] += p; }
        if (cap && proc.signal.load() && ! ms) capSum[(size_t) b] += p;
    }
    if (live && ! ms) avgN += 1;
    if (cap && proc.signal.load() && ! ms) capN += 1;
    if (avgN > 0) for (int b = 0; b < specBands; ++b) specAvg[(size_t) b] = (float) (10.0 * std::log10 (avgSum[(size_t) b] / avgN + 1e-14));
    // al terminar la captura: la curva fina se guarda en el procesador
    if (wasCapturing && ! cap && capN > 10)
    {
        double t = 0; for (double v : capSum) t += v;
        std::vector<float> rel; for (double v : capSum) rel.push_back ((float) (10.0 * std::log10 (v / t + 1e-14)));
        proc.setRefCurve (rel);
    }
    wasCapturing = cap;
    for (int c = 0; c < 2; ++c) { const float v = proc.meter.peak[c].load(); peakShow[c] = v > peakShow[c] ? v : std::max (v, peakShow[c] - 24.0f * dt); }
}

int Content::worstBand (float& dev) const
{
    const auto c = proc.refCenter(), t = proc.refTol();
    int w = -1; float most = 0;
    for (int b = 0; b < tmc::numBands; ++b)
    {
        const float d = proc.relLong[(size_t) b].load() - c[(size_t) b];
        const float over = std::abs (d) - t[(size_t) b];
        if (over > most) { most = over; w = b; dev = d; }
    }
    return proc.measuredSecs.load() > 3.0f ? w : -1;
}

// ------------------------------------------------------------------ pintura
void Content::paint (Graphics& g)
{
    const int v = proc.view.load();
    // el frente se guarda ya escalado al tamano real de la pantalla: dibujarlo es solo copiar pixeles
    const float ps = g.getInternalContext().getPhysicalPixelScaleFactor();
    const int pw = juce::roundToInt ((float) W * ps), ph = juce::roundToInt ((float) getHeight() * ps);
    if (scaledFor != v || scaledPlate.getWidth() != pw || scaledPlate.getHeight() != ph)
    {
        scaledPlate = plates[(size_t) v].rescaled (std::max (1, pw), std::max (1, ph), Graphics::highResamplingQuality);
        scaledFor = v;
    }
    g.setImageResamplingQuality (Graphics::lowResamplingQuality);
    g.drawImage (scaledPlate, getLocalBounds().toFloat());
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    paintHeader (g);
    if (v == 0) { paintMinimal (g); return; }
    paintLoud (g); paintPeaks (g); paintStereo (g); paintTonal (g); paintWarnings (g);
    if (v == 2) paintSpectrum (g);
}

void Content::paintHeader (Graphics& g)
{
    engrave (g, "ANALOG HM", 56, 24, wide (7.6f), 0.20f, -1);
    engrave (g, "Top Mix Check", 54, 46, serif (16.0f), 0.01f, -1);
    engrave (g, tr ("META", "TARGET"), lcdR.getCentreX(), 59, sans (5.0f, true), 0.2f);
    engrave (g, tr ("VISTA", "VIEW"), 1023, 59, sans (5.0f, true), 0.2f);
    engrave (g, tr ("IDIOMA", "LANGUAGE"), 1234, 59, sans (5.0f, true), 0.2f);
    g.setColour (serNow.withAlpha (0.08f)); g.fillRoundedRectangle (lcdR.reduced (2.0f), 4.0f);
    g.setColour (ink); textAt (g, proc.getProgramName (proc.getCurrentProgram()), lcdR.getCentreX(), lcdR.getCentreY(), sans (7.4f, true), 0.02f);
}

void Content::paintLoud (Graphics& g)
{
    const auto r = sonR;
    panelTitle (g, r, tr ("SONORIDAD", "LOUDNESS"));
    const float S = proc.meter.shortTerm.load(), I = proc.meter.integrated.load(), M = proc.meter.momentary.load();
    const float tgt = proc.target(), tl = proc.tol();
    // estado
    {
        juce::String t; Colour c = inkDim;
        if (! proc.playing.load()) t = tr ("EN PAUSA", "PAUSED");
        else if (! proc.signal.load() || S < -70.0f) t = tr ("SIN SEÑAL", "NO SIGNAL");
        else if (S > tgt + tl) { t = U ("▲ ") + tr ("ALTO", "HIGH"); c = bad; }
        else if (S < tgt - tl) { t = U ("▼ ") + tr ("BAJO", "LOW"); c = warn; }
        else { t = U ("✓ ") + tr ("EN LA META", "ON TARGET"); c = good; }
        chip (g, r.getRight() - 14.0f, r.getY() + 18.0f, t, c);
    }
    // numero grande (Short-Term)
    g.setColour (ink); textBase (g, fmtDb (S), r.getX() + 22.0f, r.getY() + 94.0f, num (38.0f), -1);
    g.setColour (ink); textAt (g, "LUFS S", r.getX() + 230.0f, r.getY() + 66.0f, sans (7.0f, true), 0.08f, -1);
    g.setColour (inkDim); textAt (g, tr ("corto plazo (3 s)", "short term (3 s)"), r.getX() + 230.0f, r.getY() + 84.0f, sans (5.4f), 0.04f, -1);
    g.setColour (inkDim);
    textAt (g, tr ("META", "TARGET"), r.getX() + 372.0f, r.getY() + 55.0f, sans (5.6f, true), 0.1f, 1);
    textAt (g, "LUFS", r.getX() + 468.0f, r.getY() + 55.0f, sans (5.2f, true), 0.06f, -1);
    textAt (g, tr ("TOL.", "TOL."), r.getX() + 372.0f, r.getY() + 88.0f, sans (5.6f, true), 0.1f, 1);
    textAt (g, "LU", r.getX() + 468.0f, r.getY() + 88.0f, sans (5.2f, true), 0.06f, -1);
    // regla: zona de la meta y marcas de S, I y M
    const float lo = tgt - 18.0f, hi = tgt + 6.0f;
    const auto rr = rulerR();
    auto xOf = [&] (float v) { return rr.getX() + rr.getWidth() * (juce::jlimit (lo, hi, v) - lo) / (hi - lo); };
    g.setColour (Colours::white.withAlpha (0.06f)); g.fillRoundedRectangle (rr, 3.0f);
    g.setColour (good.withAlpha (0.25f)); g.fillRect (Rectangle<float> (xOf (tgt - tl), rr.getY(), xOf (tgt + tl) - xOf (tgt - tl), rr.getHeight()));
    g.setColour (good); g.fillRect (xOf (tgt) - 0.75f, rr.getY() - 3.0f, 1.5f, rr.getHeight() + 6.0f);
    g.setColour (inkFaint);
    for (int k = 0; k <= 8; ++k)
    {
        const float v = lo + 3.0f * (float) k, x = xOf (v);
        g.fillRect (x - 0.5f, rr.getBottom() + 2.0f, 1.0f, 4.0f);
        g.setColour (inkDim); textAt (g, juce::String ((int) std::round (v)), x, rr.getBottom() + 13.0f, num (5.0f)); g.setColour (inkFaint);
    }
    if (I > -100.0f) { const float x = xOf (I); Path d; d.addQuadrilateral (x, rr.getBottom() + 1.0f, x + 5.0f, rr.getBottom() + 6.0f, x, rr.getBottom() + 11.0f, x - 5.0f, rr.getBottom() + 6.0f); g.setColour (serAvg); g.fillPath (d); }
    if (M > -100.0f) { g.setColour (serNow); g.fillRect (xOf (M) - 1.0f, rr.getY() - 2.0f, 2.0f, rr.getHeight() + 4.0f); }
    if (S > -100.0f) { const float x = xOf (S); Path t; t.addTriangle (x - 6.0f, rr.getY() - 10.0f, x + 6.0f, rr.getY() - 10.0f, x, rr.getY() - 1.0f); g.setColour (ink); g.fillPath (t); }
    // leyenda de la regla
    {
        float x = rr.getX(); const float y = rr.getY() - 18.0f;
        auto item = [&] (const juce::String& sym, Colour c, const juce::String& t) { g.setColour (c); textAt (g, sym, x, y, sans (6.0f, true), 0.0f, -1); x += 12.0f; g.setColour (inkDim); textAt (g, t, x, y, sans (5.2f), 0.04f, -1); x += textPath (t, 0, 0, sans (5.2f), 0.04f).getBounds().getWidth() + 16.0f; };
        item (U ("▼"), ink, "S"); item (U ("◆"), serAvg, "I"); item ("|", serNow, "M");
        g.setColour (good); textAt (g, "|", x, y, sans (6.0f, true), 0.0f, -1); x += 10.0f; g.setColour (inkDim); textAt (g, tr ("meta", "target"), x, y, sans (5.2f), 0.04f, -1);
    }
    // lecturas
    {
        struct Cell { juce::String label, value, unit; };
        const float tpR = proc.meter.tpRecent.load(), tpM = proc.meter.tpMax.load();
        const Cell cells[] {
            { tr ("INTEGRADA", "INTEGRATED"), fmtDb (I), "LUFS" }, { tr ("MOMENTÁNEA", "MOMENTARY"), fmtDb (M), "LUFS" }, { tr ("RANGO (LRA)", "RANGE (LRA)"), juce::String (proc.meter.lra.load(), 1), "LU" },
            { "PSR", S > -70.0f && tpR > -100.0f ? juce::String (tpR - S, 1) : U ("—"), "dB" }, { "PLR", I > -70.0f && tpM > -100.0f ? juce::String (tpM - I, 1) : U ("—"), "dB" },
            { tr ("MÁX. S", "MAX S"), fmtDb (proc.meter.stMax.load()), "LUFS" } };
        for (int k = 0; k < 6; ++k)
        {
            const float x = r.getX() + 24.0f + 162.0f * (float) (k % 3), y = r.getY() + 172.0f + 34.0f * (float) (k / 3);
            g.setColour (inkDim); textAt (g, cells[k].label, x, y - 8.0f, sans (5.0f, true), 0.08f, -1);
            g.setColour (ink); textBase (g, cells[k].value, x, y + 12.0f, num (11.0f), -1);
            g.setColour (inkDim); textBase (g, cells[k].unit, x + 64.0f, y + 12.0f, sans (5.4f), -1);
        }
    }
    // historia: ultimos 60 s de S (dorado) y M (azul), con la zona de la meta
    {
        const auto hr = histR();
        g.setColour (Colours::white.withAlpha (0.03f)); g.fillRect (hr);
        auto yOf = [&] (float v) { return dbToY (hr, v, hi, lo); };
        g.setColour (good.withAlpha (0.10f)); g.fillRect (Rectangle<float> (hr.getX(), yOf (tgt + tl), hr.getWidth(), yOf (tgt - tl) - yOf (tgt + tl)));
        dashed (g, hr.getX(), yOf (tgt), hr.getRight(), yOf (tgt), good.withAlpha (0.7f));
        g.setColour (inkFaint.withAlpha (0.5f));
        for (int k = 0; k <= 4; ++k) g.drawHorizontalLine ((int) yOf (lo + 6.0f * (float) k), hr.getX(), hr.getRight());
        for (int k = 0; k <= 4; ++k) { g.setColour (inkDim); textAt (g, juce::String ((int) std::round (lo + 6.0f * (float) k)), hr.getRight() + 13.0f, yOf (lo + 6.0f * (float) k), num (4.8f)); }
        g.setColour (inkDim);
        textAt (g, "-60 s", hr.getX(), hr.getBottom() + 9.0f, num (4.8f), 0.0f, -1); textAt (g, "-30 s", hr.getCentreX(), hr.getBottom() + 9.0f, num (4.8f));
        textAt (g, tr ("ahora", "now"), hr.getRight(), hr.getBottom() + 9.0f, sans (4.8f), 0.0f, 1);
        const int hc = proc.meter.histCount.load(), n = 600;
        auto line = [&] (const std::vector<float>& src, Colour c, float w)
        {
            Path p; bool on = false;
            for (int i = 0; i < n; ++i)
            {
                const int idx = hc - n + i;
                if (idx < 0) continue;
                const float v = src[(size_t) (idx % tmeter::Meter::historySize)];
                if (v < -100.0f) { on = false; continue; }
                const float x = hr.getX() + hr.getWidth() * (float) i / (float) (n - 1), y = yOf (v);
                if (! on) { p.startNewSubPath (x, y); on = true; } else p.lineTo (x, y);
            }
            g.setColour (c); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        g.saveState(); g.reduceClipRegion (hr.toNearestInt());
        line (proc.meter.histM, serNow.withAlpha (0.7f), 1.0f);
        line (proc.meter.histS, serAvg, 2.0f);
        g.restoreState();
        // leyenda
        g.setColour (serAvg); g.fillRect (hr.getRight() - 118.0f, hr.getY() + 8.0f, 14.0f, 2.0f);
        g.setColour (inkDim); textAt (g, "S", hr.getRight() - 100.0f, hr.getY() + 9.0f, sans (5.0f, true), 0.0f, -1);
        g.setColour (serNow); g.fillRect (hr.getRight() - 80.0f, hr.getY() + 8.5f, 14.0f, 1.0f);
        g.setColour (inkDim); textAt (g, "M", hr.getRight() - 62.0f, hr.getY() + 9.0f, sans (5.0f, true), 0.0f, -1);
        g.setColour (good); g.fillRect (hr.getRight() - 42.0f, hr.getY() + 8.5f, 14.0f, 1.0f);
        g.setColour (inkDim); textAt (g, tr ("meta", "target"), hr.getRight() - 24.0f, hr.getY() + 9.0f, sans (5.0f), 0.0f, -1);
        // lectura al pasar el raton
        if (hr.contains (hover))
        {
            const int i = juce::jlimit (0, n - 1, (int) std::round ((hover.x - hr.getX()) / hr.getWidth() * (float) (n - 1)));
            const int idx = hc - n + i;
            g.setColour (ink.withAlpha (0.4f)); g.drawVerticalLine ((int) hover.x, hr.getY(), hr.getBottom());
            if (idx >= 0)
            {
                const float sv = proc.meter.histS[(size_t) (idx % tmeter::Meter::historySize)], mv = proc.meter.histM[(size_t) (idx % tmeter::Meter::historySize)];
                const juce::String t = sgn (-(float) (n - 1 - i) * 0.1f, 1) + " s   S " + fmtDb (sv) + "   M " + fmtDb (mv);
                const float tx = juce::jlimit (hr.getX() + 4.0f, hr.getRight() - 150.0f, hover.x + 8.0f);
                g.setColour (Colour (0xe0181a1c)); g.fillRoundedRectangle (tx - 4.0f, hr.getY() + 18.0f, 150.0f, 18.0f, 3.0f);
                g.setColour (ink); textAt (g, t, tx, hr.getY() + 27.0f, num (5.0f), 0.0f, -1);
            }
        }
    }
}

void Content::paintPeaks (Graphics& g)
{
    const auto r = pkR;
    panelTitle (g, r, tr ("PICOS", "PEAKS"));
    const float pm = std::max (proc.meter.peakMax[0].load(), proc.meter.peakMax[1].load()), tp = proc.meter.tpMax.load(), lim = proc.tpLimit();
    const float x = r.getX() + 16.0f;
    g.setColour (inkDim); textAt (g, tr ("PICO MÁX.", "PEAK MAX"), x, r.getY() + 46.0f, sans (5.0f, true), 0.08f, -1);
    g.setColour (ink); textBase (g, fmtDb (pm), x, r.getY() + 78.0f, num (17.0f), -1);
    g.setColour (inkDim); textBase (g, "dBFS", x + 96.0f, r.getY() + 78.0f, sans (5.4f), -1);
    g.setColour (inkDim); textAt (g, tr ("TRUE PEAK MÁX.", "TRUE PEAK MAX"), x, r.getY() + 106.0f, sans (5.0f, true), 0.08f, -1);
    g.setColour (ink); textBase (g, fmtDb (tp), x, r.getY() + 138.0f, num (17.0f), -1);
    g.setColour (inkDim); textBase (g, "dBTP", x + 96.0f, r.getY() + 138.0f, sans (5.4f), -1);
    if (tp > -100.0f)
    {
        const bool over = tp > lim;
        g.setColour (over ? bad : good); textAt (g, over ? U ("▲ ") + tr ("SOBRE EL LÍMITE", "OVER LIMIT") : U ("✓ ") + tr ("BAJO EL LÍMITE", "UNDER LIMIT"), x, r.getY() + 156.0f, sans (5.0f, true), 0.06f, -1);
    }
    g.setColour (inkDim); textAt (g, tr ("LÍMITE TP", "TP LIMIT"), x, r.getY() + 200.0f, sans (5.0f, true), 0.08f, -1);
    textAt (g, "dBTP", x + 94.0f, r.getY() + 226.0f, sans (5.2f), 0.0f, -1);
    g.setColour (inkDim); textAt (g, "CLIPS", x, r.getY() + 268.0f, sans (5.0f, true), 0.08f, -1);
    const int cl = proc.clips.load();
    g.setColour (ink); textBase (g, juce::String (cl), x, r.getY() + 300.0f, num (17.0f), -1);
    if (cl > 0) { g.setColour (bad); textAt (g, U ("▲ ") + tr ("TOCÓ 0 dBFS", "HIT 0 dBFS"), x, r.getY() + 318.0f, sans (5.0f, true), 0.06f, -1); }
    // barras L/R (azul: nivel; la zona sobre el limite queda marcada)
    for (int c = 0; c < 2; ++c)
    {
        const auto b = pkBar (c);
        auto yOf = [&] (float db) { return dbToY (b, db, 0.0f, -60.0f); };
        g.setColour (Colours::white.withAlpha (0.05f)); g.fillRoundedRectangle (b, 3.0f);
        g.setColour (bad.withAlpha (0.18f)); g.fillRect (Rectangle<float> (b.getX(), b.getY(), b.getWidth(), yOf (lim) - b.getY()));
        const float v = peakShow[c];
        if (v > -60.0f)
        {
            const float y = yOf (v);
            g.setColour (serNow); g.fillRoundedRectangle (Rectangle<float> (b.getX() + 2.0f, y, b.getWidth() - 4.0f, b.getBottom() - y), 2.0f);
            if (v > lim) { g.setColour (bad); g.fillRect (Rectangle<float> (b.getX() + 2.0f, y, b.getWidth() - 4.0f, yOf (lim) - y)); }
        }
        const float hold = proc.meter.peakMax[c].load();
        if (hold > -60.0f) { g.setColour (ink); g.fillRect (b.getX(), yOf (hold) - 1.0f, b.getWidth(), 2.0f); }
        g.setColour (inkDim); textAt (g, c == 0 ? "L" : "R", b.getCentreX(), b.getBottom() + 10.0f, sans (5.4f, true));
    }
    dashed (g, pkBar (0).getX() - 4.0f, dbToY (pkBar (0), lim, 0, -60), pkBar (1).getRight() + 4.0f, dbToY (pkBar (0), lim, 0, -60), bad, 1.2f);
    for (int db : { 0, -6, -12, -24, -36, -48, -60 }) { g.setColour (inkDim); textAt (g, juce::String (db), pkBar (0).getX() - 6.0f, dbToY (pkBar (0), (float) db, 0, -60), num (4.6f), 0.0f, 1); }
}

void Content::paintStereo (Graphics& g)
{
    const auto r = stR;
    panelTitle (g, r, tr ("ESTÉREO", "STEREO"));
    // vectorscopio (centro arriba, lados a los costados)
    const Pt c = gonC();
    g.setColour (Colours::white.withAlpha (0.04f)); g.fillEllipse (c.x - gonR, c.y - gonR, 2 * gonR, 2 * gonR);
    g.setColour (inkFaint.withAlpha (0.7f)); g.drawEllipse (c.x - gonR, c.y - gonR, 2 * gonR, 2 * gonR, 1.0f);
    g.drawLine (c.x, c.y - gonR, c.x, c.y + gonR, 0.8f); g.drawLine (c.x - gonR, c.y, c.x + gonR, c.y, 0.8f);
    g.drawLine (c.x - gonR * 0.707f, c.y - gonR * 0.707f, c.x + gonR * 0.707f, c.y + gonR * 0.707f, 0.6f);
    g.drawLine (c.x + gonR * 0.707f, c.y - gonR * 0.707f, c.x - gonR * 0.707f, c.y + gonR * 0.707f, 0.6f);
    g.setColour (inkDim);
    textAt (g, "M", c.x, c.y - gonR - 8.0f, sans (5.0f, true)); textAt (g, "L", c.x - gonR * 0.78f, c.y - gonR * 0.78f, sans (5.0f, true));
    textAt (g, "R", c.x + gonR * 0.78f, c.y - gonR * 0.78f, sans (5.0f, true)); textAt (g, "S", c.x + gonR + 8.0f, c.y, sans (5.0f, true));
    g.setColour (serNow.withAlpha (0.55f));
    for (auto d : dots)
    {
        const float x = c.x + d.x * gonR, y = c.y - d.y * gonR;
        if ((x - c.x) * (x - c.x) + (y - c.y) * (y - c.y) < gonR * gonR) g.fillRect (x - 0.8f, y - 0.8f, 1.6f, 1.6f);
    }
    // lecturas
    const float x = r.getX() + 186.0f;
    const float wd = proc.width.load(), bal = proc.meter.balance.load(), balDb = 10.0f * std::log10 ((1.0f + bal + 1e-6f) / (1.0f - bal + 1e-6f));
    g.setColour (inkDim); textAt (g, tr ("ANCHURA", "WIDTH"), x, r.getY() + 52.0f, sans (5.0f, true), 0.08f, -1);
    g.setColour (ink); textBase (g, wd > 300.0f ? U ("—") : fixed (wd, 0) + " %", x, r.getY() + 82.0f, num (15.0f), -1);
    g.setColour (inkDim); textAt (g, tr ("BALANCE L/R", "L/R BALANCE"), x, r.getY() + 112.0f, sans (5.0f, true), 0.08f, -1);
    g.setColour (ink); textBase (g, sgn (balDb, 1) + " dB", x, r.getY() + 140.0f, num (12.0f), -1);
    if (std::abs (balDb) > 1.5f) { g.setColour (warn); textAt (g, U ("▲ ") + (balDb > 0 ? tr ("CARGADO A R", "LEANS RIGHT") : tr ("CARGADO A L", "LEANS LEFT")), x, r.getY() + 158.0f, sans (4.8f, true), 0.04f, -1); }
    // correlacion
    {
        const auto cr = corrR();
        const float cv = proc.meter.correlation.load();
        const Colour cc = cv < 0.0f ? bad : cv < 0.3f ? warn : good;
        g.setColour (inkDim); textAt (g, tr ("CORRELACIÓN", "CORRELATION"), cr.getX(), cr.getY() - 12.0f, sans (5.0f, true), 0.08f, -1);
        g.setColour (ink); textAt (g, sgn (cv, 2), cr.getRight(), cr.getY() - 12.0f, num (6.4f), 0.0f, 1);
        g.setColour (cc); textAt (g, cv < 0.0f ? U ("▲ ") + tr ("FASE", "PHASE") : cv < 0.3f ? U ("▼ ") + tr ("ANCHA", "WIDE") : U ("✓ OK"), cr.getRight() - 44.0f, cr.getY() - 12.0f, sans (4.8f, true), 0.04f, 1);
        g.setColour (Colours::white.withAlpha (0.06f)); g.fillRoundedRectangle (cr, 3.0f);
        const float x0 = cr.getCentreX(), x1 = cr.getX() + cr.getWidth() * (cv + 1.0f) * 0.5f;
        g.setColour (cc); g.fillRect (Rectangle<float> (std::min (x0, x1), cr.getY() + 2.0f, std::abs (x1 - x0), cr.getHeight() - 4.0f));
        g.setColour (ink); g.fillRect (x1 - 1.0f, cr.getY() - 2.0f, 2.0f, cr.getHeight() + 4.0f);
        g.setColour (inkFaint); g.fillRect (x0 - 0.5f, cr.getY() - 1.0f, 1.0f, cr.getHeight() + 2.0f);
        g.setColour (inkDim); textAt (g, "-1", cr.getX(), cr.getBottom() + 8.0f, num (4.6f), 0.0f, -1); textAt (g, "0", x0, cr.getBottom() + 8.0f, num (4.6f)); textAt (g, "+1", cr.getRight(), cr.getBottom() + 8.0f, num (4.6f), 0.0f, 1);
    }
    // por banda: anchura (barra) y correlacion
    const char* es[] { "GRAVES", "MEDIOS", "M. ALTOS", "BRILLO" }; const char* en[] { "LOWS", "MIDS", "HIGH MIDS", "AIR" };
    g.setColour (inkDim); textAt (g, tr ("ANCHURA POR BANDA", "WIDTH BY BAND"), r.getX() + 18.0f, r.getY() + 262.0f, sans (4.8f, true), 0.08f, -1);
    textAt (g, "CORR.", r.getRight() - 18.0f, r.getY() + 262.0f, sans (4.8f, true), 0.08f, 1);
    for (int b = 0; b < tmc::numBands; ++b)
    {
        const float y = r.getY() + 278.0f + 17.0f * (float) b;
        const float w = proc.bandWidth[(size_t) b].load(), cv = proc.bandCorr[(size_t) b].load();
        g.setColour (inkDim); textAt (g, tr (es[b], en[b]), r.getX() + 18.0f, y, sans (4.8f, true), 0.04f, -1);
        const Rectangle<float> bar (r.getX() + 86.0f, y - 3.5f, 130.0f, 7.0f);
        g.setColour (Colours::white.withAlpha (0.06f)); g.fillRoundedRectangle (bar, 2.0f);
        const bool risky = (b == 0 && (w > 30.0f || cv < 0.3f)) || cv < 0.0f;
        g.setColour (risky ? (cv < 0.0f ? bad : warn) : serNow); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, w / 150.0f)), 2.0f);
        g.setColour (inkFaint); g.fillRect (bar.getX() + bar.getWidth() * 100.0f / 150.0f, bar.getY() - 1.0f, 1.0f, bar.getHeight() + 2.0f);
        g.setColour (ink); textAt (g, fixed (std::min (w, 999.0f), 0) + "%", bar.getRight() + 26.0f, y, num (5.0f), 0.0f, 1);
        g.setColour (risky ? (cv < 0.0f ? bad : warn) : ink); textAt (g, (risky ? U ("▲") : juce::String()) + sgn (cv, 2), r.getRight() - 18.0f, y, num (5.0f), 0.0f, 1);
    }
}

void Content::paintTonal (Graphics& g)
{
    const auto r = tnR;
    panelTitle (g, r, tr ("BALANCE TONAL", "TONAL BALANCE"));
    const int pr = proc.profile();
    juce::String ref = pr >= tmc::numProfiles ? (proc.hasCapturedRef() ? tr ("mi referencia", "my reference") : tr ("sin captura", "not captured"))
                                              : U (proc.lang.load() == 1 ? tmc::profiles()[(size_t) pr].en : tmc::profiles()[(size_t) pr].es);
    g.setColour (inkDim); textAt (g, "REF: " + ref, r.getRight() - 14.0f, r.getY() + 18.0f, sans (5.0f, true), 0.04f, 1);
    const auto c = proc.refCenter(), t = proc.refTol();
    const char* es[] { "GRAVES", "MEDIOS", "M. ALTOS", "BRILLO" }; const char* en[] { "LOWS", "MIDS", "HIGH MIDS", "AIR" };
    const char* rng[] { "20-120 Hz", "120 Hz-2 kHz", "2-7.5 kHz", "7.5-20 kHz" };
    const bool have = proc.measuredSecs.load() > 0.5f;
    for (int b = 0; b < tmc::numBands; ++b)
    {
        const auto col = tnCol (b);
        auto yOf = [&] (float d) { return dbToY (col, d, tnRange, -tnRange); };
        g.setColour (Colours::white.withAlpha (0.05f)); g.fillRoundedRectangle (col, 3.0f);
        const float tl = t[(size_t) b];
        g.setColour (Colours::white.withAlpha (0.07f)); g.fillRect (Rectangle<float> (col.getX(), yOf (tl), col.getWidth(), yOf (-tl) - yOf (tl)));
        dashed (g, col.getX(), yOf (tl), col.getRight(), yOf (tl), inkDim); dashed (g, col.getX(), yOf (-tl), col.getRight(), yOf (-tl), inkDim);
        g.setColour (inkDim); g.fillRect (col.getX() - 3.0f, yOf (0) - 0.5f, col.getWidth() + 6.0f, 1.0f);
        if (b == 0) for (int d : { 12, 6, 0, -6, -12 }) textAt (g, sgn ((float) d, 0), col.getX() - 7.0f, yOf ((float) d), num (4.4f), 0.0f, 1);
        float dS = 0, dL = 0;
        if (have)
        {
            dS = proc.relShort[(size_t) b].load() - c[(size_t) b]; dL = proc.relLong[(size_t) b].load() - c[(size_t) b];
            const Colour bc = dS > tl ? bad : dS < -tl ? warn : good;
            const float y0 = yOf (0), y1 = yOf (dS);
            g.setColour (bc); g.fillRoundedRectangle (Rectangle<float> (col.getX() + 8.0f, std::min (y0, y1), col.getWidth() - 16.0f, std::max (1.5f, std::abs (y1 - y0))), 2.0f);
            const float yl = yOf (dL);
            Path d; d.addQuadrilateral (col.getRight() + 1.0f, yl, col.getRight() + 6.0f, yl - 5.0f, col.getRight() + 11.0f, yl, col.getRight() + 6.0f, yl + 5.0f);
            g.setColour (serAvg); g.fillPath (d);
        }
        const float vx = col.getCentreX();
        const juce::String st = ! have ? U ("—") : (dL > tl ? U ("▲") : dL < -tl ? U ("▼") : U ("✓"));
        g.setColour (! have ? inkDim : dL > tl ? bad : dL < -tl ? warn : good); textAt (g, st, vx - 22.0f, col.getBottom() + 14.0f, sans (5.2f, true), 0.0f, -1);
        g.setColour (ink); textAt (g, have ? sgn (dL, 1) : U ("—"), vx + 24.0f, col.getBottom() + 14.0f, num (6.6f), 0.0f, 1);
        g.setColour (inkDim); textAt (g, tr (es[b], en[b]), vx, col.getBottom() + 32.0f, sans (4.8f, true), 0.06f);
        textAt (g, rng[b], vx, col.getBottom() + 44.0f, num (4.2f));
    }
    // leyenda
    g.setColour (inkDim); textAt (g, tr ("barra: ahora", "bar: now"), r.getX() + 16.0f, r.getY() + 300.0f, sans (4.6f), 0.0f, -1);
    g.setColour (serAvg); textAt (g, U ("◆"), r.getX() + 96.0f, r.getY() + 300.0f, sans (5.0f, true), 0.0f, -1);
    g.setColour (inkDim); textAt (g, tr ("promedio (dB vs ref.)", "average (dB vs ref.)"), r.getX() + 108.0f, r.getY() + 300.0f, sans (4.6f), 0.0f, -1);
}

juce::String Content::eventText (const tmc::Event& e) const
{
    const char* es[] { "GRAVES", "MEDIOS", "M. ALTOS", "BRILLO" }; const char* en[] { "Lows", "Mids", "High mids", "Air" };
    const juce::String v1 = juce::String (e.value, 1), v2 = juce::String (e.value, 2);
    switch (e.type)
    {
        case tmc::evTruePeak: return "True peak " + v1 + " dBTP " + tr ("sobre el límite", "over the limit");
        case tmc::evClip:     return tr ("Clip: tocó 0 dBFS", "Clip: hit 0 dBFS");
        case tmc::evLoudHigh: return tr ("Sonoridad ", "Loudness ") + v1 + " LUFS: " + tr ("por encima de la meta", "above the target");
        case tmc::evLoudLow:  return tr ("Sonoridad ", "Loudness ") + v1 + " LUFS: " + tr ("muy por debajo de la meta", "far below the target");
        case tmc::evPhase:    return tr ("Correlación ", "Correlation ") + v2 + ": " + tr ("riesgo de cancelación en mono", "risk of cancellation in mono");
        case tmc::evBassWide: return tr ("Graves anchos o fuera de fase (", "Wide or out-of-phase lows (") + v2 + "): " + tr ("se pierden en mono", "they get lost in mono");
        case tmc::evBalance:  return tr ("Balance L/R corrido ", "L/R balance off by ") + sgn (e.value, 1) + " dB";
        case tmc::evBandHigh: return tr (es[e.band], en[e.band]) + ": " + sgn (e.value, 1) + " dB " + tr ("sobre la referencia", "over the reference");
        case tmc::evBandLow:  return tr (es[e.band], en[e.band]) + ": " + sgn (e.value, 1) + " dB " + tr ("bajo la referencia", "under the reference");
        case tmc::evPsrLow:   return "PSR " + v1 + " dB: " + tr ("demasiado comprimido", "over-compressed");
        default: return {};
    }
}

void Content::paintWarnings (Graphics& g)
{
    const auto r = avR;
    const float y = r.getCentreY();
    juce::String st; Colour lc = inkFaint;
    if (proc.capturing.load()) { st = tr ("CAPTURANDO REFERENCIA ", "CAPTURING REFERENCE ") + mmss (proc.captureSecs.load()); lc = serNow; }
    else if (! proc.playing.load()) st = tr ("EN PAUSA", "PAUSED");
    else if (! proc.signal.load()) st = tr ("SIN SEÑAL", "NO SIGNAL");
    else { st = tr ("MIDIENDO ", "MEASURING ") + mmss (proc.measuredSecs.load()); lc = good; }
    g.setColour (lc.withAlpha (0.3f)); g.fillEllipse (r.getX() + 12.0f, y - 7.0f, 14.0f, 14.0f);
    g.setColour (lc); g.fillEllipse (r.getX() + 15.0f, y - 4.0f, 8.0f, 8.0f);
    g.setColour (ink); textAt (g, st, r.getX() + 36.0f, y, sans (5.8f, true), 0.08f, -1);
    const int w = proc.events.written(), d = proc.dismissedUpTo.load(), n = std::max (0, w - d);
    if (n > 0)
    {
        const auto e = proc.events.at (w - 1);
        const bool sev = e.type == tmc::evTruePeak || e.type == tmc::evClip || e.type == tmc::evPhase || e.type == tmc::evBandHigh || e.type == tmc::evLoudHigh;
        g.setColour (sev ? bad : warn); textAt (g, U ("▲"), r.getX() + 300.0f, y, sans (6.0f, true), 0.0f, -1);
        g.setColour (inkDim); textAt (g, mmss (e.time), r.getX() + 318.0f, y, num (6.2f), 0.0f, -1);
        g.setColour (ink); textAt (g, eventText (e), r.getX() + 362.0f, y, sans (6.2f), 0.02f, -1);
    }
    else { g.setColour (inkDim); textAt (g, U ("✓ ") + tr ("Sin avisos", "No warnings"), r.getX() + 300.0f, y, sans (6.0f), 0.02f, -1); }
    g.setColour (inkDim); textAt (g, tr ("AVISOS", "WARNINGS"), r.getRight() - 262.0f, y, sans (5.4f, true), 0.1f, 1);
    g.setColour (n > 0 ? bad : ink); textAt (g, juce::String (n), r.getRight() - 236.0f, y, num (9.0f), 0.0f, 0);
}

void Content::paintSpectrum (Graphics& g)
{
    const auto r = spR, gr = spG();
    panelTitle (g, r, tr ("ESPECTRO Y REFERENCIA", "SPECTRUM AND REFERENCE"));
    const bool ms = proc.specMode.load() == 1;
    // zonas de las 4 bandas
    const char* es[] { "GRAVES", "MEDIOS", "M. ALTOS", "BRILLO" }; const char* en[] { "LOWS", "MIDS", "HIGH MIDS", "AIR" };
    for (int b = 0; b < tmc::numBands; ++b)
    {
        const float x0 = fToX (gr, (float) tmc::bandEdges()[b]), x1 = fToX (gr, (float) tmc::bandEdges()[b + 1]);
        g.setColour (inkDim); textAt (g, tr (es[b], en[b]), 0.5f * (x0 + x1), gr.getY() - 12.0f, sans (5.0f, true), 0.12f);
        if (b > 0) { g.setColour (inkFaint.withAlpha (0.8f)); g.drawVerticalLine ((int) x0, gr.getY() - 20.0f, gr.getBottom()); }
    }
    g.setColour (inkFaint.withAlpha (0.35f));
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f }) g.drawVerticalLine ((int) fToX (gr, f), gr.getY(), gr.getBottom());
    for (int db = -12; db >= -84; db -= 12) g.drawHorizontalLine ((int) dbToY (gr, (float) db, spTop, spBot), gr.getX(), gr.getRight());
    g.setColour (inkDim);
    const char* fl[] { "20", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k" }; const float ff[] { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 };
    for (int i = 0; i < 10; ++i) textAt (g, fl[i], fToX (gr, ff[i]), gr.getBottom() + 11.0f, num (5.0f));
    for (int db = 0; db >= -84; db -= 12) textAt (g, juce::String (db), gr.getX() - 8.0f, dbToY (gr, (float) db, spTop, spBot), num (5.0f), 0.0f, 1);
    textAt (g, "dB", gr.getX() - 8.0f, gr.getBottom() + 11.0f, sans (4.6f), 0.0f, 1);
    auto bx = [&] (int b) { return fToX (gr, (float) std::sqrt (bandLo (b) * bandHi (b))); };
    auto curve = [&] (const std::array<float, specBands>& v, bool close)
    {
        Path p;
        for (int b = 0; b < specBands; ++b) { const float x = bx (b), y = dbToY (gr, v[(size_t) b], spTop, spBot); if (b == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); }
        if (close) { p.lineTo (bx (specBands - 1), gr.getBottom()); p.lineTo (bx (0), gr.getBottom()); p.closeSubPath(); }
        return p;
    };
    g.saveState(); g.reduceClipRegion (gr.toNearestInt());
    // rango de referencia (curva del perfil o de la cancion capturada), al nivel del promedio
    bool refShown = false;
    if (! ms && avgN > 2)
    {
        double tot = 0; for (int b = 0; b < specBands; ++b) tot += std::pow (10.0, specAvg[(size_t) b] / 10.0);
        const float base = (float) (10.0 * std::log10 (tot + 1e-14));
        std::array<float, specBands> rel {};
        if (proc.usingCapturedRef() && (int) proc.refCurve.size() == specBands) for (int b = 0; b < specBands; ++b) rel[(size_t) b] = proc.refCurve[(size_t) b];
        else
        {
            const auto& m = tmc::profiles()[(size_t) juce::jlimit (0, tmc::numProfiles - 1, proc.profile())].m;
            double s = 0; std::array<double, specBands> p {};
            for (int b = 0; b < specBands; ++b) { p[(size_t) b] = std::pow (10.0, tmc::modelDb (m, std::sqrt (bandLo (b) * bandHi (b))) / 10.0); s += p[(size_t) b]; }
            for (int b = 0; b < specBands; ++b) rel[(size_t) b] = (float) (10.0 * std::log10 (p[(size_t) b] / s));
        }
        std::array<float, specBands> up {}, dn {};
        for (int b = 0; b < specBands; ++b) { up[(size_t) b] = base + rel[(size_t) b] + 3.0f; dn[(size_t) b] = base + rel[(size_t) b] - 3.0f; }
        Path band = curve (up, false);
        for (int b = specBands - 1; b >= 0; --b) band.lineTo (bx (b), dbToY (gr, dn[(size_t) b], spTop, spBot));
        band.closeSubPath();
        g.setColour (ink.withAlpha (0.08f)); g.fillPath (band);
        const float dl[] { 4.0f, 3.0f };
        for (auto* a : { &up, &dn }) { Path o; juce::PathStrokeType (1.0f).createDashedStroke (o, curve (*a, false), dl, 2); g.setColour (inkDim.withAlpha (0.7f)); g.fillPath (o); }
        refShown = true;
    }
    // ahora (azul, relleno suave) y promedio (dorado) — en M/S: centro (azul) y lados (dorado)
    g.setColour (serNow.withAlpha (0.18f)); g.fillPath (curve (specNow, true));
    g.setColour (serNow); g.strokePath (curve (specNow, false), juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (ms) { g.setColour (serAvg); g.strokePath (curve (specSide, false), juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    else if (avgN > 2) { g.setColour (serAvg); g.strokePath (curve (specAvg, false), juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    g.restoreState();
    // leyenda
    {
        float x = r.getRight() - 470.0f; const float y = r.getY() + 22.0f;
        auto item = [&] (Colour c, float h, const juce::String& t) { g.setColour (c); g.fillRect (x, y - h * 0.5f, 18.0f, h); x += 24.0f; g.setColour (inkDim); textAt (g, t, x, y, sans (5.2f), 0.02f, -1); x += textPath (t, 0, 0, sans (5.2f), 0.02f).getBounds().getWidth() + 18.0f; };
        if (ms) { item (serNow, 2.0f, tr ("centro (M)", "mid (M)")); item (serAvg, 2.0f, tr ("lados (S)", "side (S)")); }
        else { item (serNow, 2.0f, tr ("ahora", "now")); item (serAvg, 2.0f, tr ("promedio", "average")); if (refShown) item (ink.withAlpha (0.25f), 8.0f, tr ("referencia ±3 dB", "reference ±3 dB")); }
    }
    // lectura al pasar el raton
    if (gr.contains (hover))
    {
        const float f = xToF (gr, hover.x);
        int b = juce::jlimit (0, specBands - 1, (int) std::floor (6.0 * std::log2 (f / 20.0)));
        g.setColour (ink.withAlpha (0.4f)); g.drawVerticalLine ((int) hover.x, gr.getY(), gr.getBottom());
        const juce::String t = (f < 1000.0f ? juce::String ((int) f) + " Hz" : juce::String (f / 1000.0f, 2) + " kHz") + "   " + (ms ? "M " : tr ("ahora ", "now ")) + juce::String (specNow[(size_t) b], 1)
                             + (ms ? "   S " + juce::String (specSide[(size_t) b], 1) : (avgN > 2 ? tr ("   promedio ", "   average ") + juce::String (specAvg[(size_t) b], 1) : juce::String())) + " dB";
        const float tx = juce::jlimit (gr.getX() + 4.0f, gr.getRight() - 230.0f, hover.x + 10.0f);
        g.setColour (Colour (0xe0181a1c)); g.fillRoundedRectangle (tx - 5.0f, gr.getY() + 6.0f, 230.0f, 20.0f, 3.0f);
        g.setColour (ink); textAt (g, t, tx, gr.getY() + 16.0f, num (5.2f), 0.0f, -1);
    }
}

void Content::paintMinimal (Graphics& g)
{
    const auto r = mnR;
    const float y = r.getCentreY();
    const float S = proc.meter.shortTerm.load(), I = proc.meter.integrated.load(), tp = proc.meter.tpMax.load(), tgt = proc.target(), tl = proc.tol();
    auto divider = [&] (float x) { g.setColour (inkFaint.withAlpha (0.6f)); g.drawVerticalLine ((int) x, r.getY() + 16.0f, r.getBottom() - 16.0f); };
    auto label = [&] (const juce::String& t, float x) { g.setColour (inkDim); textAt (g, t, x, r.getY() + 22.0f, sans (5.0f, true), 0.1f, -1); };
    // S
    label ("LUFS S", r.getX() + 20.0f);
    g.setColour (ink); textBase (g, fmtDb (S), r.getX() + 20.0f, y + 26.0f, num (28.0f), -1);
    {
        juce::String t; Colour c = inkDim;
        if (! proc.playing.load()) t = tr ("EN PAUSA", "PAUSED");
        else if (S < -70.0f) t = tr ("SIN SEÑAL", "NO SIGNAL");
        else if (S > tgt + tl) { t = U ("▲ ") + tr ("ALTO", "HIGH"); c = bad; }
        else if (S < tgt - tl) { t = U ("▼ ") + tr ("BAJO", "LOW"); c = warn; }
        else { t = U ("✓ ") + tr ("EN LA META", "ON TARGET"); c = good; }
        chip (g, r.getX() + 300.0f, r.getY() + 22.0f, t, c);
        g.setColour (inkDim); textAt (g, tr ("meta ", "target ") + juce::String (tgt, 1) + U (" ±") + juce::String (tl, 1), r.getX() + 300.0f, y + 22.0f, sans (5.0f), 0.0f, 1);
    }
    divider (r.getX() + 318.0f);
    label (tr ("INTEGRADA", "INTEGRATED"), r.getX() + 334.0f);
    g.setColour (ink); textBase (g, fmtDb (I), r.getX() + 334.0f, y + 18.0f, num (16.0f), -1);
    g.setColour (inkDim); textAt (g, "LRA " + juce::String (proc.meter.lra.load(), 1) + " LU", r.getX() + 334.0f, y + 32.0f, sans (5.0f), 0.0f, -1);
    divider (r.getX() + 470.0f);
    label ("TRUE PEAK", r.getX() + 486.0f);
    g.setColour (ink); textBase (g, fmtDb (tp), r.getX() + 486.0f, y + 18.0f, num (16.0f), -1);
    if (tp > -100.0f) { const bool over = tp > proc.tpLimit(); g.setColour (over ? bad : good); textAt (g, over ? U ("▲ ") + tr ("SOBRE EL LÍMITE", "OVER LIMIT") : U ("✓ OK"), r.getX() + 486.0f, y + 32.0f, sans (5.0f, true), 0.04f, -1); }
    divider (r.getX() + 636.0f);
    label (tr ("CORRELACIÓN", "CORRELATION"), r.getX() + 652.0f);
    {
        const float cv = proc.meter.correlation.load();
        const Rectangle<float> cr (r.getX() + 652.0f, y - 2.0f, 200.0f, 10.0f);
        const Colour cc = cv < 0.0f ? bad : cv < 0.3f ? warn : good;
        g.setColour (Colours::white.withAlpha (0.06f)); g.fillRoundedRectangle (cr, 3.0f);
        const float x0 = cr.getCentreX(), x1 = cr.getX() + cr.getWidth() * (cv + 1.0f) * 0.5f;
        g.setColour (cc); g.fillRect (Rectangle<float> (std::min (x0, x1), cr.getY() + 2.0f, std::abs (x1 - x0), cr.getHeight() - 4.0f));
        g.setColour (ink); g.fillRect (x1 - 1.0f, cr.getY() - 2.0f, 2.0f, cr.getHeight() + 4.0f);
        g.setColour (ink); textAt (g, sgn (cv, 2) + "   " + tr ("ancho ", "width ") + fixed (std::min (proc.width.load(), 999.0f), 0) + "%", cr.getX(), y + 28.0f, num (5.4f), 0.0f, -1);
    }
    divider (r.getX() + 872.0f);
    label (tr ("BALANCE TONAL", "TONAL BALANCE"), r.getX() + 888.0f);
    {
        const auto c = proc.refCenter(), t = proc.refTol();
        const char* es[] { "GRAVES", "MEDIOS", "M. ALTOS", "BRILLO" }; const char* en[] { "LOWS", "MIDS", "HIGH MIDS", "AIR" };
        for (int b = 0; b < tmc::numBands; ++b)
        {
            const float x = r.getX() + 888.0f + 84.0f * (float) b;
            const Rectangle<float> col (x + 26.0f, r.getY() + 34.0f, 12.0f, 46.0f);
            auto yOf = [&] (float d) { return dbToY (col, d, tnRange, -tnRange); };
            g.setColour (Colours::white.withAlpha (0.06f)); g.fillRoundedRectangle (col, 2.0f);
            g.setColour (inkDim); g.fillRect (col.getX() - 3.0f, yOf (0) - 0.5f, col.getWidth() + 6.0f, 1.0f);
            const bool have = proc.measuredSecs.load() > 0.5f;
            const float d = have ? proc.relShort[(size_t) b].load() - c[(size_t) b] : 0.0f, tl2 = t[(size_t) b];
            if (have) { g.setColour (d > tl2 ? bad : d < -tl2 ? warn : good); g.fillRect (Rectangle<float> (col.getX() + 2.0f, std::min (yOf (0), yOf (d)), col.getWidth() - 4.0f, std::max (1.5f, std::abs (yOf (d) - yOf (0))))); }
            g.setColour (inkDim); textAt (g, tr (es[b], en[b]), col.getCentreX(), r.getBottom() - 12.0f, sans (4.2f, true), 0.02f);
            g.setColour (ink); textAt (g, have ? (d > tl2 ? U ("▲") : d < -tl2 ? U ("▼") : U ("✓")) + sgn (d, 0) : U ("—"), col.getRight() + 6.0f, yOf (0), num (4.8f), 0.0f, -1);
        }
    }
    divider (r.getX() + 1232.0f);
    label (tr ("AVISOS", "WARNINGS"), r.getX() + 1248.0f);
    const int n = std::max (0, proc.events.written() - proc.dismissedUpTo.load());
    g.setColour (n > 0 ? bad : ink); textBase (g, (n > 0 ? U ("▲ ") : U ("✓ ")) + juce::String (n), r.getX() + 1248.0f, y + 18.0f, num (16.0f), -1);
    if (n > 0) { g.setColour (inkDim); textAt (g, tr ("último ", "last ") + mmss (proc.events.at (proc.events.written() - 1).time), r.getX() + 1248.0f, y + 32.0f, sans (5.0f), 0.0f, -1); }
}

// ------------------------------------------------------------------ ventanas emergentes
void Content::showHistory()
{
    juce::PopupMenu m;
    const int w = proc.events.written(), from = std::max (0, w - tmc::EventLog::size);
    m.addSectionHeader (tr ("AVISOS (minuto de la canción)", "WARNINGS (song time)"));
    if (w == 0) m.addItem (1, tr ("Sin avisos", "No warnings"), false);
    for (int i = w - 1; i >= from && i >= w - 60; --i) { const auto e = proc.events.at (i); m.addItem (i + 2, mmss (e.time) + "   " + eventText (e), true, false); }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&histKey));
}
void Content::showAdvice()
{
    float d = 0; const int b = worstBand (d);
    const char* hiEs[] { "Sobran graves: baja el bajo/808 o el kick, o revisa el EQ entre 40 y 120 Hz.", "Sobran medios: suena a caja o encerrado. Baja 300-800 Hz en las pistas más llenas.",
                         "Sobran medios altos: suena duro o chillón. Revisa voces, guitarras y platillos entre 2 y 6 kHz.", "Sobra brillo: eses y platillos fuertes. Usa de-esser o baja 8-12 kHz." };
    const char* loEs[] { "Faltan graves: sube el bajo/808 o el kick, o revisa que un paso alto no corte de más.", "Faltan medios: la voz y los instrumentos pierden cuerpo. Sube con cuidado entre 500 Hz y 1.5 kHz.",
                         "Faltan medios altos: la voz no se entiende. Sube presencia entre 2 y 5 kHz.", "Falta brillo: suena apagada. Sube aire entre 10 y 16 kHz." };
    const char* hiEn[] { "Too much low end: turn down the bass/808 or kick, or check the EQ between 40 and 120 Hz.", "Too much midrange: boxy or closed. Cut 300-800 Hz on the busiest tracks.",
                         "Too many high mids: harsh. Check vocals, guitars and cymbals between 2 and 6 kHz.", "Too much air: loud esses and cymbals. Use a de-esser or cut 8-12 kHz." };
    const char* loEn[] { "Not enough low end: raise the bass/808 or kick, or check that a high-pass is not cutting too much.", "Not enough midrange: vocals and instruments lose body. Gently boost 500 Hz-1.5 kHz.",
                         "Not enough high mids: vocals are hard to understand. Add presence at 2-5 kHz.", "Not enough air: sounds dull. Add air at 10-16 kHz." };
    juce::PopupMenu m;
    if (b < 0) m.addItem (1, U ("✓ ") + tr ("Todas las bandas están dentro del rango de la referencia.", "Every band is within the reference range."), false);
    else
    {
        m.addSectionHeader ((d > 0 ? U ("▲ ") : U ("▼ ")) + sgn (d, 1) + " dB " + tr ("contra la referencia", "against the reference"));
        m.addItem (1, d > 0 ? tr (hiEs[b], hiEn[b]) : tr (loEs[b], loEn[b]), false);
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&adviceKey));
}
void Content::showGear()
{
    juce::PopupMenu m, refs;
    for (int i = 0; i < tmc::numProfiles; ++i) refs.addItem (100 + i, U (proc.lang.load() == 1 ? tmc::profiles()[(size_t) i].en : tmc::profiles()[(size_t) i].es), true, proc.profile() == i);
    refs.addItem (100 + tmc::numProfiles, tr ("Mi referencia (capturada)", "My reference (captured)"), proc.hasCapturedRef(), proc.profile() == tmc::numProfiles);
    m.addSubMenu (tr ("Referencia tonal", "Tonal reference"), refs);
    m.addItem (1, proc.capturing.load() ? tr ("Terminar la captura", "Finish capture") : tr ("Capturar referencia (pon la canción y dale play)", "Capture reference (play the song)"));
    m.addItem (2, tr ("Usar el volumen de la referencia como meta", "Use the reference loudness as target") + (proc.refLufs > -70.0f ? " (" + juce::String (proc.refLufs, 1) + " LUFS)" : juce::String()), proc.refLufs > -70.0f);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&gearKey), [this] (int r)
    {
        if (r >= 100) { if (auto* p = proc.apvts.getParameter ("profile")) p->setValueNotifyingHost (p->convertTo0to1 ((float) (r - 100))); }
        else if (r == 1) captureKey.onClick();
        else if (r == 2) { if (auto* p = proc.apvts.getParameter ("target")) p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (-30.0f, -4.0f, proc.refLufs))); }
        repaint();
    });
}

void Content::mouseMove (const juce::MouseEvent& e)
{
    hover = e.position;
    if (histR().expanded (4).contains (hover)) repaint (histR().expanded (8).toNearestInt());
    if (spG().expanded (4).contains (hover)) repaint (spG().expanded (8).toNearestInt());
}
void Content::mouseExit (const juce::MouseEvent&) { hover = { -1, -1 }; repaint(); }

// ------------------------------------------------------------------ animacion (30 cuadros por segundo)
void Content::tick()
{
    analyse();
    float sig = (float) proc.getCurrentProgram() * 31.0f + (float) proc.profile() * 7.0f + (float) proc.lang.load() * 3.0f;
    for (auto* p : proc.getParameters()) sig += p->getValue();
    if (std::abs (sig - lastSig) > 1e-6f) { lastSig = sig; repaint(); return; }
    // solo las pantallas cambian en cada cuadro (el aluminio y las teclas no)
    const int v = proc.view.load();
    if (v == 0) repaint (mnR.toNearestInt());
    else
    {
        for (auto rr : { sonR, pkR, stR, tnR, avR }) repaint (rr.toNearestInt());
        if (v == 2) repaint (spR.toNearestInt());
    }
}

// =====================================================================================================
TopMixCheckEditor::TopMixCheckEditor (TopMixCheckProcessor& p) : AudioProcessorEditor (p), proc (p), content (p)
{
    setLookAndFeel (&look);
    content.setLookAndFeel (&look);
    addAndMakeVisible (content);
    content.onViewChanged = [this] { applySize(); };
    setResizable (true, true);
    applySize();
    startTimerHz (30);
}
TopMixCheckEditor::~TopMixCheckEditor() { content.setLookAndFeel (nullptr); setLookAndFeel (nullptr); }
void TopMixCheckEditor::applySize()
{
    sizing = true;
    const int H = tmcui::Content::heightFor (proc.view.load());
    setResizeLimits (W / 3, H / 3, W * 2, H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    setSize ((int) std::round ((float) W * scale), (int) std::round ((float) H * scale));
    sizing = false;
    resized();
}
void TopMixCheckEditor::resized()
{
    if (! sizing) scale = (float) getWidth() / (float) W;
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W));
}
