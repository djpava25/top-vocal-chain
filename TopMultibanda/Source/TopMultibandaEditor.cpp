#include "TopMultibandaEditor.h"
#include "T3AParts.h"
#include <map>
#include "UI/CacheEstatica.h"

using namespace tmbui;
using juce::Colour; namespace Colours = juce::Colours; using juce::Graphics; using juce::Path; using juce::Rectangle;
using Pt = juce::Point<float>;

namespace
{
    juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
    constexpr float pi = juce::MathConstants<float>::pi, deg = pi / 180.0f;
    float param (TopMultibandaProcessor& p, const juce::String& id) { return p.apvts.getRawParameterValue (id)->load(); }
    void setParam (TopMultibandaProcessor& p, const juce::String& id, float v)
    { if (auto* q = p.apvts.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } }
    Pt polar (Pt c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }
    const Colour amber (0xfff2c230), cream (0xffe8e2c8), ledBlue (0xff4aa8e8);   // amarillo (luces y barras) / azul (nivel)
    const Colour bandCol[4] { Colour (0xffeec04a), Colour (0xff58b2e8), Colour (0xfff6e08a), Colour (0xff7a8ff0) };

    // ------------------------------------------------------------------ tipografia
    juce::String pickFont (std::initializer_list<const char*> names, const juce::String& fallback)
    {
        static const juce::StringArray all = juce::Font::findAllTypefaceNames();
        for (auto* n : names) if (all.contains (n, true)) return n;
        return fallback;
    }
    const juce::String& sansName() { static const juce::String n = pickFont ({ "Helvetica", "Helvetica Neue", "Arial", "Liberation Sans" }, juce::Font::getDefaultSansSerifFontName()); return n; }
    const juce::String& wideName() { static const juce::String n = pickFont ({ "Eurostile", "Microgramma", "Arial Black", "Helvetica Neue", "Arial", "Liberation Sans" }, sansName()); return n; }
    const juce::String& serifName() { static const juce::String n = pickFont ({ "Bookman Old Style", "Georgia", "Times New Roman", "Liberation Serif", "DejaVu Serif" }, sansName()); return n; }
    juce::Font capFont (const juce::String& name, int style, float cap)
    {
        static std::map<juce::String, float> ratioMap;
        const juce::String key = name + juce::String (style);
        auto it = ratioMap.find (key);
        float r;
        if (it == ratioMap.end())
        {
            juce::GlyphArrangement ga; ga.addLineOfText (juce::Font (juce::FontOptions (name, 100.0f, style)), "H", 0, 0);
            Path p; ga.createPath (p);
            r = juce::jmax (0.3f, p.getBounds().getHeight() / 100.0f); ratioMap[key] = r;
        }
        else r = it->second;
        return juce::Font (juce::FontOptions (name, cap / r, style));
    }
    juce::Font sans (float cap, bool bold = false) { return capFont (sansName(), bold ? juce::Font::bold : juce::Font::plain, cap); }
    juce::Font wide (float cap) { return capFont (wideName(), juce::Font::bold, cap); }
    juce::Font serif (float cap) { return capFont (serifName(), juce::Font::bold | juce::Font::italic, cap); }
    void textAt (Graphics& g, const juce::String& t, float x, float y, const juce::Font& f, float hs = 1.0f, float track = 0.0f)
    {
        juce::GlyphArrangement ga; ga.addLineOfText (f.withHorizontalScale (hs).withExtraKerningFactor (track), t, 0, 0);
        Path p; ga.createPath (p);
        const auto b = p.getBounds();
        p.applyTransform (juce::AffineTransform::translation (x - b.getCentreX(), y - b.getCentreY()));
        g.fillPath (p);
    }

    // ------------------------------------------------------------------ geometria (1400 x 700)
    const Rectangle<float> panelR { 24, 20, 1352, 620 };
    const Rectangle<float> dispR { 266, 34, 606, 204 }, xferR { 886, 34, 178, 204 }, outMeterR { 1078, 34, 38, 204 };
    const Rectangle<float> lcdR { 48, 122, 196, 32 }, keyPrevR { 48, 158, 40, 26 }, keyNextR { 204, 158, 40, 26 };
    const Pt cBands { 162, 224 };
    const Pt cIn { 1174, 86 }, cOut { 1252, 86 }, cMix { 1330, 86 }, cCeil { 1174, 178 }, cLook { 1252, 178 }, cStereo { 1330, 178 };
    const Rectangle<float> limKeyR { 1144, 216, 86, 24 }, deltaKeyR { 1272, 216, 86, 24 };
    const Pt limLampC { 1236, 228 };
    float rowY (int k) { return 296.0f + 90.0f * (float) k; }
    float knobX (int i) { return 196.0f + 86.0f * (float) i; }
    constexpr float tcX = 884.0f;
    Rectangle<float> meterR (int k) { return { 936.0f, rowY (k) - 34.0f, 236.0f, 68.0f }; }
    // medidores de segmentos: fila de reduccion (amarilla, 0..20 dB) y fila de nivel de la banda (azul, -48..0 dBFS)
    constexpr int grSegs = 20, lvSegs = 24, outSegs = 30;
    Rectangle<float> grRow (int k) { const auto r = meterR (k); return { r.getX() + 34.0f, r.getY() + 17.0f, r.getWidth() - 44.0f, 13.0f }; }
    Rectangle<float> lvRow (int k) { const auto r = meterR (k); return { r.getX() + 34.0f, r.getY() + 40.0f, r.getWidth() - 44.0f, 8.0f }; }
    Rectangle<float> segRect (const Rectangle<float>& row, int i, int n) { const float w = row.getWidth() / (float) n; return { row.getX() + w * (float) i + 0.8f, row.getY(), w - 1.6f, row.getHeight() }; }
    Rectangle<float> outCol (int c) { return { outMeterR.getX() + 4.0f + 11.0f * (float) c, outMeterR.getY() + 10.0f, 8.0f, outMeterR.getHeight() - 34.0f }; }
    Rectangle<float> keyR (int k, int j) { return { 1186.0f + 58.0f * (float) j, rowY (k) - 15.0f, 52.0f, 30.0f }; }
    Rectangle<float> numR (int k) { return { 36.0f, rowY (k) - 40.0f, 124.0f, 80.0f }; }
    constexpr float bR = 17.0f, bHalf = 26.0f, mR = 20.0f, mHalf = 29.0f, sR = 14.0f, sHalf = 22.0f;
    const char* bandIds[9] { "g", "t", "r", "k", "b", "a", "l", "s", "c" };
    // escala de las perillas
    constexpr float A0 = -135.0f, A1 = 135.0f;
    constexpr float grFull = 20.0f;
    // pantalla de bandas
    Rectangle<float> graphR() { return { dispR.getX() + 34.0f, dispR.getY() + 14.0f, dispR.getWidth() - 46.0f, dispR.getHeight() - 36.0f }; }
    float fToX (float f) { const auto g = graphR(); return g.getX() + g.getWidth() * (std::log10 (juce::jlimit (20.0f, 20000.0f, f)) - std::log10 (20.0f)) / 3.0f; }
    float xToF (float x) { const auto g = graphR(); return std::pow (10.0f, std::log10 (20.0f) + 3.0f * juce::jlimit (0.0f, 1.0f, (x - g.getX()) / g.getWidth())); }
    constexpr float dbTop = 12.0f, dbBot = -30.0f;
    float dbToY (float db) { const auto g = graphR(); return g.getY() + g.getHeight() * (dbTop - juce::jlimit (dbBot, dbTop, db)) / (dbTop - dbBot); }
    Rectangle<float> xferGraph() { return { xferR.getX() + 26.0f, xferR.getY() + 12.0f, xferR.getWidth() - 36.0f, xferR.getHeight() - 34.0f }; }

    // ------------------------------------------------------------------ pintura blanca del panel (gastada)
    void drawSilk (Graphics& g)
    {
        g.setColour (Colours::white);
        auto T = [&g] (const juce::String& t, float x, float y, float cap, bool bold = true, float tr = 0.08f) { textAt (g, t, x, y, sans (cap, bold), 1.0f, tr); };
        textAt (g, "ANALOG HM", 146, 50, wide (10.0f), 1.15f, 0.12f);
        textAt (g, "Top Multibanda", 146, 82, serif (17.0f), 1.0f, 0.0f);
        T ("COMPRESOR MULTIBANDA", 146, 108, 6.4f, true, 0.18f);
        T ("PRESET", 146, 171, 6.4f, true, 0.16f);
        T ("BANDAS", 96, 224, 7.0f, true, 0.14f);
        for (int i = 0; i < 3; ++i) { const Pt q = polar (cBands, 24.0f, (-60.0f + 60.0f * (float) i) * deg); T (juce::String (i + 2), q.x, q.y, 7.0f, true, 0.0f); }
        // generales
        auto master = [&] (Pt c, const juce::String& lab, const char* lo, const char* hi)
        {
            for (int i = 0; i <= 10; ++i) { const Pt q = polar (c, 30.0f, (A0 + (A1 - A0) * (float) i / 10.0f) * deg); g.fillEllipse (q.x - 1.2f, q.y - 1.2f, 2.4f, 2.4f); }
            const Pt a = polar (c, 37.0f, A0 * deg), b = polar (c, 37.0f, A1 * deg);
            T (lo, a.x - 4.0f, a.y + 2.0f, 5.6f, false); T (hi, b.x + 4.0f, b.y + 2.0f, 5.6f, false);
            T (lab, c.x, c.y - 42.0f, 7.0f, true, 0.12f);
        };
        T ("SALIDA", outMeterR.getCentreX(), outMeterR.getBottom() + 8.0f, 5.4f, true, 0.1f);
        master (cIn, "ENTRADA", "-24", "+24");
        master (cOut, "SALIDA", "-24", "+24");
        master (cMix, "MEZCLA", "0", "100");
        master (cCeil, "TECHO", "-12", "0");
        master (cLook, "ANTICIPO", "0", "5MS");
        { const char* st[3] { "ENL", "SEP", "M/S" }; for (int i = 0; i < 3; ++i) { const Pt q = polar (cStereo, 30.0f, (-60.0f + 60.0f * (float) i) * deg); T (st[i], q.x, q.y, 5.8f, true, 0.0f); } T (U ("ESTÉREO"), cStereo.x, cStereo.y - 42.0f, 7.0f, true, 0.12f); }
        // filas de bandas
        const juce::String labs[8] { "GANANCIA", "UMBRAL", U ("RELACIÓN"), "RODILLA", "MORDIDA", "ATAQUE", "SOLTADO", "SOLTADO 2" };
        for (int k = 0; k < 4; ++k)
        {
            const float y = rowY (k);
            textAt (g, juce::String (k + 1), 58, y - 4, wide (22.0f), 1.0f);
            for (int i = 0; i < 8; ++i)
            {
                const Pt c (knobX (i), y + 6.0f);
                for (int j = 0; j <= 10; ++j) { const Pt q = polar (c, 25.0f, (A0 + (A1 - A0) * (float) j / 10.0f) * deg); g.fillEllipse (q.x - 1.0f, q.y - 1.0f, 2.0f, 2.0f); }
                T (labs[i], c.x, y - 30.0f, 6.0f, true, 0.1f);
            }
            const Pt t (tcX, y + 6.0f);
            const char* tl[3] { "1", "2", "A" };
            for (int i = 0; i < 3; ++i) { const Pt q = polar (t, 23.0f, (-60.0f + 60.0f * (float) i) * deg); T (tl[i], q.x, q.y, 6.0f, true, 0.0f); }
            T ("CIRCUITO", tcX, y - 30.0f, 6.0f, true, 0.1f);
            if (k < 3) g.fillRect (36.0f, y + 44.0f, 1328.0f, 0.8f);
        }
        g.fillRect (36.0f, 250.0f, 1328.0f, 0.8f);
    }
    // numeros y nombres impresos en el vidrio de los medidores
    void drawMeterInk (Graphics& g)
    {
        g.setColour (Colours::white);
        for (int k = 0; k < 4; ++k)
        {
            const auto r = meterR (k), gr = grRow (k), lv = lvRow (k);
            textAt (g, "RED", r.getX() + 17.0f, gr.getCentreY(), sans (5.0f, true), 1.0f, 0.1f);
            textAt (g, "NIV", r.getX() + 17.0f, lv.getCentreY(), sans (5.0f, true), 1.0f, 0.1f);
            for (int db : { 0, 2, 4, 6, 8, 10, 12, 15, 20 })
            {
                const float x = gr.getX() + gr.getWidth() * (float) db / grFull;
                textAt (g, juce::String (db), juce::jlimit (gr.getX() + 3.0f, gr.getRight() - 4.0f, x), gr.getY() - 6.0f, sans (4.6f, true));
            }
            for (int db : { -48, -36, -24, -12, -6, 0 })
            {
                const float x = lv.getX() + lv.getWidth() * (float) (db + 48) / 48.0f;
                textAt (g, juce::String (db), juce::jlimit (lv.getX() + 5.0f, lv.getRight() - 4.0f, x), lv.getBottom() + 7.0f, sans (4.4f, true));
            }
        }
        for (int db : { 0, -6, -12, -24, -36, -48 })
        {
            const auto c = outCol (0);
            const float y = c.getBottom() - c.getHeight() * (float) (db + 48) / 48.0f;
            textAt (g, juce::String (db), outMeterR.getX() + 31.0f, y, sans (3.8f, true));
        }
        textAt (g, "L", outCol (0).getCentreX(), outMeterR.getBottom() - 12.0f, sans (5.0f, true));
        textAt (g, "R", outCol (1).getCentreX(), outMeterR.getBottom() - 12.0f, sans (5.0f, true));
    }
    // reticula de las pantallas (tinta crema palida)
    void drawGrid (Graphics& g)
    {
        g.setColour (Colours::white);
        const auto gr = graphR();
        for (float f : { 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f })
        {
            const float x = fToX (f);
            g.fillRect (x - 0.3f, gr.getY(), 0.6f, gr.getHeight());
            const juce::String t = f >= 1000.0f ? juce::String ((int) (f / 1000.0f)) + "K" : juce::String ((int) f);
            textAt (g, t, x, gr.getBottom() + 9.0f, sans (5.0f, true));
        }
        for (float db : { 12.0f, 6.0f, 0.0f, -6.0f, -12.0f, -18.0f, -24.0f, -30.0f })
        {
            const float y = dbToY (db);
            g.fillRect (gr.getX(), y - (db == 0.0f ? 0.5f : 0.3f), gr.getWidth(), db == 0.0f ? 1.0f : 0.6f);
            textAt (g, juce::String ((int) db), gr.getX() - 14.0f, y, sans (5.0f, true));
        }
        const auto xg = xferGraph();
        for (int i = 0; i <= 6; ++i)
        {
            const float t = (float) i / 6.0f;
            g.fillRect (xg.getX() + t * xg.getWidth() - 0.3f, xg.getY(), 0.6f, xg.getHeight());
            g.fillRect (xg.getX(), xg.getY() + t * xg.getHeight() - 0.3f, xg.getWidth(), 0.6f);
            textAt (g, juce::String (-60 + 10 * i), xg.getX() + t * xg.getWidth(), xg.getBottom() + 8.0f, sans (4.6f, true));
            textAt (g, juce::String (-10 * i), xg.getX() - 12.0f, xg.getY() + t * xg.getHeight(), sans (4.6f, true));
        }
        textAt (g, "ENTRADA  dB", xg.getCentreX(), xg.getBottom() + 16.0f, sans (4.4f, true), 1.0f, 0.1f);
    }

    // ------------------------------------------------------------------ mascaras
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

    // ------------------------------------------------------------------ el panel viejo (se calcula una vez)
    juce::Image renderPlate()
    {
        static juce::Image cached; AHM_VACIAR_AL_CERRAR (cached);
        if (cached.isValid()) return cached;
        constexpr float k = 1.5f;
        const int iw = (int) ((float) Content::W * k), ih = (int) ((float) Content::H * k);
        const auto panel = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (panelR, 3.0f); }, 1);
        const auto panelSh = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (panelR.translated (2, 4), 3.0f); }, 6);
        const auto silk = maskOf (iw, ih, k, [] (Graphics& g) { drawSilk (g); }, 0);
        const auto glassM = maskOf (iw, ih, k, [] (Graphics& g)
        {
            g.fillRoundedRectangle (dispR, 6.0f); g.fillRoundedRectangle (xferR, 6.0f); g.fillRoundedRectangle (lcdR, 4.0f);
            g.fillRoundedRectangle (outMeterR, 4.0f); for (int b = 0; b < 4; ++b) g.fillRoundedRectangle (meterR (b), 4.0f);
        }, 1);
        const auto grid = maskOf (iw, ih, k, [] (Graphics& g) { drawGrid (g); }, 0);
        const auto bezel = maskOf (iw, ih, k, [] (Graphics& g)
        {
            for (int b = 0; b < 4; ++b) g.fillRoundedRectangle (meterR (b).expanded (5.0f), 7.0f);
            g.fillRoundedRectangle (dispR.expanded (6.0f), 9.0f); g.fillRoundedRectangle (xferR.expanded (6.0f), 9.0f); g.fillRoundedRectangle (outMeterR.expanded (5.0f), 7.0f);
        }, 2);
        const auto ink = maskOf (iw, ih, k, [] (Graphics& g) { drawMeterInk (g); }, 0);
        // rayones finos (la mayoria casi horizontales, de uso) y saltaduras en las orillas
        const auto scratchM = maskOf (iw, ih, k, [] (Graphics& g)
        {
            juce::Random r (2026);
            for (int n = 0; n < 900; ++n)
            {
                const float x = 30.0f + 1340.0f * r.nextFloat(), y = 24.0f + 612.0f * r.nextFloat();
                const float ang = (r.nextFloat() < 0.7f ? 0.0f : 1.4f) + 0.5f * (r.nextFloat() - 0.5f), len = 3.0f + 34.0f * r.nextFloat() * r.nextFloat();
                g.setOpacity (0.25f + 0.75f * r.nextFloat());
                g.drawLine (x, y, x + len * std::cos (ang), y + len * std::sin (ang), 0.3f + 0.5f * r.nextFloat());
            }
        }, 0);
        const Pt screws[] { { 40, 34 }, { 1360, 34 }, { 40, 626 }, { 1360, 626 } };
        const float cx = (float) iw * 0.5f, cy = (float) ih * 0.5f;
        auto fn = [&] (float rx, float ry)
        {
            const float px = rx + cx, py = ry + cy;
            const int ix = juce::jlimit (0, iw - 1, (int) px), iy = juce::jlimit (0, ih - 1, (int) py);
            const size_t i = (size_t) (iy * iw + ix);
            const float X = px / k, Y = py / k;
            r3d::Sample s;
            float h = 0;
            {
                // gabinete gris azulado viejo: pintura nublada, manchas, raspones y alguna gota de pintura
                const float cl = r3d::fbm (px * 0.004f, py * 0.004f, 501, 4), fn2 = r3d::fbm (px * 0.05f, py * 0.05f, 503, 3);
                const float stain = r3d::clamp01 ((r3d::fbm (px * 0.010f, py * 0.006f, 505, 4) - 0.58f) * 4.0f);
                const float t = 0.88f + 0.10f * cl + 0.04f * (fn2 - 0.5f);
                r3d::Mat m = r3d::srgb (0.585f * t, 0.640f * t, 0.645f * t, 0, 0.30f + 0.10f * fn2); m.f0 = 0.04f;
                m.r *= 1.0f - 0.22f * stain; m.g *= 1.0f - 0.20f * stain; m.b *= 1.0f - 0.24f * stain;
                const float chip = r3d::smooth ((r3d::fbm (px * 0.035f, py * 0.035f, 507, 4) - 0.79f) / 0.02f);
                m = t3p::mixM (m, r3d::srgb (0.20f, 0.21f, 0.21f, 0, 0.25f), chip * 0.8f);
                if (r3d::hash (ix / 2, iy / 2, 509) > 0.997f) { m.r *= 0.6f; m.g *= 0.6f; m.b *= 0.6f; }
                s.m = m; h = 0.4f * fn2 - 0.5f * chip;
                const float sh = panelSh[i] * (1.0f - panel[i]);
                s.m.r *= 1.0f - 0.45f * sh; s.m.g *= 1.0f - 0.45f * sh; s.m.b *= 1.0f - 0.45f * sh;
            }
            if (panel[i] > 0)
            {
                // panel azul marino muy viejo:
                //  1. la pintura se destiñe en nubes (mas clara y sin brillo)
                //  2. alrededor de las perillas y en las orillas se adelgaza y deja ver la base gris
                //  3. en las orillas y donde se golpeo salta y deja ver el aluminio
                //  4. rayones finos, sucio en las orillas y polvo
                const float d = std::min ({ X - panelR.getX(), panelR.getRight() - X, Y - panelR.getY(), panelR.getBottom() - Y });
                const float edge = std::exp (-std::max (0.0f, d) / 7.0f);
                float rubK = 0.0f;
                for (int b = 0; b < 4; ++b)
                    for (int j = 0; j < 9; ++j)
                    {
                        const float kx = j == 8 ? tcX : knobX (j), ky = rowY (b) + 6.0f, dd = std::hypot (X - kx, Y - ky);
                        rubK = std::max (rubK, (j == 1 || j == 2 || j == 0 ? 1.0f : 0.55f) * std::exp (-std::pow ((dd - 23.0f) / 7.0f, 2.0f)));
                    }
                for (Pt c : { cIn, cOut, cMix, cCeil, cLook }) rubK = std::max (rubK, std::exp (-std::pow ((std::hypot (X - c.x, Y - c.y) - 28.0f) / 9.0f, 2.0f)));
                const float fadeN = r3d::fbm (px * 0.0035f, py * 0.0035f, 541, 4), rubN = r3d::fbm (px * 0.012f, py * 0.012f, 543, 4);
                const float chipN = r3d::fbm (px * 0.055f, py * 0.055f, 545, 4), fine = r3d::fbm (px * 0.09f, py * 0.09f, 547, 3);
                const float streak = r3d::vnoise (px * 0.03f, py * 0.0045f, 549);
                r3d::Mat m = r3d::srgb (0.062f, 0.090f, 0.165f, 0, 0.44f); m.f0 = 0.045f;
                const float fade = r3d::clamp01 ((fadeN - 0.42f) * 2.2f) * 0.55f;
                m.r += (0.165f - 0.062f) * fade; m.g += (0.200f - 0.090f) * fade; m.b += (0.280f - 0.165f) * fade; m.gloss -= 0.20f * fade;
                const float thin = r3d::smooth ((rubN * 0.60f + streak * 0.25f + 0.30f * rubK + 0.25f * edge + 0.08f * fine - 0.76f) / 0.06f);
                r3d::Mat primer = r3d::srgb (0.40f, 0.42f, 0.43f, 0, 0.32f);
                m = t3p::mixM (m, primer, 0.85f * thin);
                const float chip = r3d::smooth ((chipN + 0.40f * edge + 0.10f * rubK + 0.06f * thin - 0.80f) / 0.012f);
                const float at = 0.85f + 0.2f * r3d::vnoise (px * 0.3f, py * 0.3f, 551);
                r3d::Mat alu = r3d::srgb (0.62f * at, 0.63f * at, 0.64f * at, 1, 0.45f);
                m = t3p::mixM (m, alu, chip);
                if (scratchM[i] > 0) m = t3p::mixM (m, alu, 0.55f * scratchM[i]);
                const float grime = r3d::clamp01 ((r3d::fbm (px * 0.02f, py * 0.02f, 553, 4) - 0.30f) * 2.0f) * (0.15f + 0.75f * edge + 0.35f * rubK * (1.0f - thin));
                m.r *= 1.0f - 0.40f * grime; m.g *= 1.0f - 0.44f * grime; m.b *= 1.0f - 0.52f * grime; m.gloss -= 0.2f * grime;
                if (r3d::hash (ix, iy, 555) > 0.9955f) { m.r += 0.07f; m.g += 0.07f; m.b += 0.065f; m.gloss = 0.2f; }   // polvo
                s.m = t3p::mixM (s.m, m, panel[i]);
                h = h * (1.0f - panel[i]) + (3.0f - 0.35f * chip - 0.12f * thin - 0.15f * scratchM[i] + 0.05f * fine) * panel[i];
                if (d < 2.5f) h -= 0.8f * (1.0f - d / 2.5f) * panel[i];
                // letras de pintura amarilla, tambien gastadas
                const float sw = silk[i] * (1.0f - 0.40f * r3d::clamp01 ((r3d::fbm (px * 0.07f, py * 0.07f, 557, 3) - 0.48f) * 3.0f)) * (1.0f - 0.85f * chip) * (1.0f - 0.45f * thin);
                if (sw > 0) { r3d::Mat w = r3d::srgb (0.90f, 0.76f, 0.34f, 0, 0.35f); s.m = t3p::mixM (s.m, w, sw); h += 0.2f * sw; }
            }
            // marcos de baquelita de los medidores y pantallas
            if (bezel[i] > 0)
            {
                r3d::Mat b = r3d::srgb (0.025f, 0.024f, 0.024f, 0, 0.75f); b.f0 = 0.05f;
                const float dust = r3d::clamp01 ((r3d::fbm (px * 0.03f, py * 0.03f, 525, 3) - 0.5f) * 2.0f);
                b.r += 0.04f * dust; b.g += 0.04f * dust; b.b += 0.035f * dust; b.gloss -= 0.3f * dust;
                s.m = t3p::mixM (s.m, b, bezel[i]);
                h += 5.0f * bezel[i];
            }
            // vidrio de las pantallas: negro con la reticula crema palida
            if (glassM[i] > 0)
            {
                r3d::Mat gm = r3d::srgb (0.010f, 0.014f, 0.026f, 0, 0.94f); gm.f0 = 0.055f;
                const float smudge = r3d::clamp01 ((r3d::fbm (px * 0.03f, py * 0.03f, 559, 3) - 0.55f) * 3.0f);
                gm.gloss -= 0.25f * smudge;
                if (grid[i] > 0) { r3d::Mat gl = r3d::srgb (0.20f, 0.26f, 0.34f, 0, 0.5f); gl.er = 0.05f; gl.eg = 0.08f; gl.eb = 0.12f; gm = t3p::mixM (gm, gl, grid[i] * 0.85f); }
                if (ink[i] > 0) { r3d::Mat in = r3d::srgb (0.55f, 0.60f, 0.66f, 0, 0.5f); in.er = 0.18f; in.eg = 0.20f; in.eb = 0.24f; gm = t3p::mixM (gm, in, ink[i]); }
                s.m = t3p::mixM (s.m, gm, glassM[i]);
                h = h * (1.0f - glassM[i]) + 2.0f * glassM[i];
            }
            for (Pt c : screws)
            {
                const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = 6.0f * k, rr = std::sqrt (dx * dx + dy * dy);
                if (rr < R + 1) { auto q = t3p::phillips (dx, dy, R); q.m.r *= 0.75f; q.m.g *= 0.72f; q.m.b *= 0.66f; s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; }
            }
            // sombras de contacto de las perillas
            auto ksh = [&] (Pt c, float R)
            {
                const float dx = X - c.x - 1.5f, dy = Y - c.y - 3.0f, rr = std::sqrt (dx * dx + dy * dy);
                if (rr < R * 1.5f) { const float ao = 1.0f - 0.5f * std::exp (-std::pow ((rr - R) / (0.16f * R), 2.0f)) - (rr < R ? 0.35f : 0.0f); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
            };
            for (int b = 0; b < 4; ++b) { for (int j = 0; j < 8; ++j) ksh ({ knobX (j), rowY (b) + 6.0f }, bR); ksh ({ tcX, rowY (b) + 6.0f }, sR); }
            for (Pt c : { cIn, cOut, cMix, cCeil, cLook }) ksh (c, mR);
            ksh (cStereo, sR); ksh (cBands, sR);
            s.h = h; return s;
        };
        cached = r3d::render (iw, ih, fn);
        return cached;
    }
    // ------------------------------------------------------------------ piezas (cache)
    std::map<juce::String, juce::Image>& cache() { static std::map<juce::String, juce::Image> c; AHM_VACIAR_AL_CERRAR ([] { c.clear(); }); return c; }
    void knobDims (int kind, float& half, float& R)
    {
        if (kind == 1) { half = mHalf; R = mR; }
        else if (kind == 2) { half = sHalf; R = sR; }
        else { half = bHalf; R = bR; }
    }
    // perilla de baquelita negra: falda, cuerpo estriado y tapa abombada; vieja (polvo en las estrias, rayones)
    r3d::Sample bakelite (float x, float y, float R, int flutes, int seed)
    {
        r3d::Sample s; const float r = std::sqrt (x * x + y * y), th = std::atan2 (y, x);
        s.m.alpha = r3d::clamp01 (R + 0.5f - r);
        if (s.m.alpha <= 0) return s;
        r3d::Mat m = r3d::srgb (0.020f, 0.019f, 0.019f, 0, 0.86f); m.f0 = 0.05f;
        float h = 0.12f * R * r3d::fillet (R - r, 0.06f * R);
        const float rf = 0.80f * R * (1.0f - 0.05f * (0.5f + 0.5f * std::cos ((float) flutes * th)));
        if (r < rf + 0.5f)
        {
            const float a = r3d::clamp01 (rf + 0.5f - r);
            h = h * (1.0f - a) + (0.12f * R + 0.42f * R * r3d::fillet (rf - r, 0.10f * R)) * a;
            const float groove = 0.5f + 0.5f * std::cos ((float) flutes * th);
            if (r > 0.62f * R) { const float dust = groove * r3d::clamp01 ((r3d::fbm (x * 0.2f, y * 0.2f, seed, 2) - 0.3f) * 2.0f); m.r += 0.05f * dust; m.g += 0.048f * dust; m.b += 0.042f * dust; m.gloss -= 0.4f * dust; }
        }
        if (r < 0.60f * R) h += 0.07f * R * std::sqrt (std::max (0.0f, 1.0f - (r / (0.60f * R)) * (r / (0.60f * R))));
        const float sc = t3p::scratches (x, y, 0.6f * R, seed);
        m.r += 0.05f * sc; m.g += 0.05f * sc; m.b += 0.05f * sc;
        s.m = t3p::mixM (s.m, m, 1.0f); s.m.alpha = r3d::clamp01 (R + 0.5f - r);
        s.h = h; return s;
    }
    const juce::Image& knobImage (int kind, int px)
    {
        const juce::String key = "b" + juce::String (kind) + "_" + juce::String (px);
        auto& c = cache();
        auto it = c.find (key);
        if (it != c.end()) return it->second;
        float half, R0; knobDims (kind, half, R0);
        const float sc = (float) px / (2.0f * half), R = R0 * sc;
        auto img = r3d::render (px, px, [=] (float x, float y) { return bakelite (x, y, R, kind == 2 ? 12 : 18, 61 + kind); },
                                { 0.05f * R, 0.11f * R, 0.13f * R, 0.62f, 0.05f * R, 0.5f });
        return c[key] = img;
    }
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
    // magnitud de cada banda (Linkwitz-Riley de 4to orden: LP = 1 / (1 + (f/fc)^4))
    float bandMag (int k, int nb, float f, const float* x)
    {
        auto lp = [f] (float fc) { const float t = std::pow (f / fc, 4.0f); return 1.0f / (1.0f + t); };
        auto hp = [f] (float fc) { const float t = std::pow (f / fc, 4.0f); return t / (1.0f + t); };
        if (nb == 2) return k == 0 ? lp (x[0]) : hp (x[0]);
        if (nb == 3) return k == 0 ? lp (x[0]) : k == 1 ? hp (x[0]) * lp (x[1]) : hp (x[0]) * hp (x[1]);
        return k == 0 ? lp (x[1]) * lp (x[0]) : k == 1 ? lp (x[1]) * hp (x[0]) : k == 2 ? hp (x[1]) * lp (x[2]) : hp (x[1]) * hp (x[2]);
    }
}

// =====================================================================================================
Look::Look()
{
    setColour (juce::PopupMenu::backgroundColourId, Colour (0xff161616));
    setColour (juce::PopupMenu::textColourId, Colour (0xffe9dcb8));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (0xff1d3a66));
    setColour (juce::PopupMenu::headerTextColourId, Colour (0xffb5a888));
    setColour (juce::TooltipWindow::backgroundColourId, Colour (0xff161616));
    setColour (juce::TooltipWindow::textColourId, Colour (0xffe9dcb8));
}
void Look::drawBubble (Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const Rectangle<float>& body)
{
    g.setColour (Colour (0xf0161616)); g.fillRoundedRectangle (body, 4);
    g.setColour (Colour (0x80e9dcb8)); g.drawRoundedRectangle (body.reduced (0.5f), 4, 1.0f);
}

Knob::Knob (APVTS& s, const juce::String& id, int k, float a0, float a1) : kind (k)
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (a0 * deg + 2 * pi, a1 * deg + 2 * pi, true);
    setMouseDragSensitivity (kind == 2 ? 120 : 220);
    setPopupDisplayEnabled (true, true, nullptr, 900);
    if (auto* p = s.getParameter (id)) setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    att = std::make_unique<APVTS::SliderAttachment> (s, id, *this);
}
bool Knob::hitTest (int x, int y)
{
    float half, R; knobDims (kind, half, R);
    const float c = (float) getWidth() * 0.5f, dx = (float) x - c, dy = (float) y - c;
    return dx * dx + dy * dy < (R + 5) * (R + 5);
}
void Knob::paint (Graphics& g)
{
    const float S = (float) getWidth(), half = S * 0.5f;
    float h0, R; knobDims (kind, h0, R);
    const auto rp = getRotaryParameters();
    const float a = rp.startAngleRadians + (float) getNormalisableRange().convertTo0to1 (getValue()) * (rp.endAngleRadians - rp.startAngleRadians);
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (knobImage (kind, juce::roundToInt (S * 2.0f)), Rectangle<float> (0, 0, S, S));
    // raya blanca pintada (vieja: un poco amarillenta)
    const Pt c (half - 0.04f * R, half - 0.05f * R);
    const juce::Line<float> ln (polar (c, 0.12f * R, a), polar (c, 0.56f * R, a));
    g.setColour (Colours::black.withAlpha (0.5f)); g.drawLine (ln, kind == 1 ? 3.2f : 2.6f);
    g.setColour (Colour (0xffe8e0c8)); g.drawLine (ln, kind == 1 ? 2.0f : 1.6f);
    Path tri; const Pt tp = polar (c, 0.93f * R, a), l = polar (c, 0.80f * R, a - 0.10f), r = polar (c, 0.80f * R, a + 0.10f);
    tri.addTriangle (tp, l, r); g.fillPath (tri);
}

void Key::paint (Graphics& g)
{
    const int w = getWidth(), h = getHeight();
    const bool on = isOn != nullptr && isOn();
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (keyImage (w * 2, h * 2, held), getLocalBounds().toFloat());
    const float cx = (float) w * 0.5f, cy = (float) h * 0.5f + (held ? 0.8f : 0.0f);
    if (arrowLeft || arrowRight)
    {
        g.setColour (cream);
        Path p; const float s = 5.0f;
        if (arrowLeft) p.addTriangle (cx - s, cy, cx + s * 0.7f, cy - s, cx + s * 0.7f, cy + s);
        else p.addTriangle (cx + s, cy, cx - s * 0.7f, cy - s, cx - s * 0.7f, cy + s);
        g.fillPath (p);
        return;
    }
    if (on) { g.setColour (amber.withAlpha (0.25f)); g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (5.0f), 3.0f); }
    g.setColour (on ? amber : Colour (0xffa59c86));
    textAt (g, text, cx, cy, sans (6.2f, true), 1.0f, 0.1f);
}

// =====================================================================================================
Content::Content (TopMultibandaProcessor& p)
    : proc (p),
      input (p.apvts, "input", 1, A0, A1), output (p.apvts, "output", 1, A0, A1), mix (p.apvts, "mix", 1, A0, A1),
      ceiling (p.apvts, "ceiling", 1, A0, A1), lookahead (p.apvts, "lookahead", 1, A0, A1),
      stereo (p.apvts, "stereo", 2, -60.0f, 60.0f), bandsSel (p.apvts, "bands", 2, -60.0f, 60.0f)
{
    plate = renderPlate();
    const char* tips[9] {
        "GANANCIA de la banda (-24 a +24 dB)",
        "UMBRAL: desde dónde comprime la banda (0 a -45 dB)",
        "RELACIÓN: 1:1 (nada) a 10:1",
        "RODILLA: negativa = suave; 0 = dura; 0 a 10 = la curva sube un poco después del umbral (más golpe); 10 a 15 = además aprieta cada vez más arriba (cola)",
        "MORDIDA: deja pasar los golpes sin agarrarlos (aunque el ataque sea rápido) y suelta más rápido cuando el sonido cae",
        "ATAQUE: 0.03 ms a 250 ms",
        "SOLTADO: 5 ms a 2.5 s",
        "SOLTADO 2: el soltado lento del circuito TIPO 2 (5 ms a 5 s)",
        "CIRCUITO: 1 = pico puro / 2 = soltado que se adapta (usa SOLTADO y SOLTADO 2) / A = automático" };
    for (int k = 0; k < tmb::maxBands; ++k)
        for (int i = 0; i < 9; ++i)
        {
            auto* kn = bandKnobs.add (new Knob (p.apvts, TopMultibandaProcessor::bid (bandIds[i], k), i == 8 ? 2 : 0, i == 8 ? -60.0f : A0, i == 8 ? 60.0f : A1));
            kn->setTooltip (U (tips[i]));
            addAndMakeVisible (kn);
        }
    const char* kt[3] { "EN", "SOLO", "MUDO" };
    const char* kid[3] { "in", "so", "mu" };
    for (int k = 0; k < tmb::maxBands; ++k)
        for (int j = 0; j < 3; ++j)
        {
            auto* key = bandKeys.add (new Key());
            key->text = kt[j];
            const juce::String id = TopMultibandaProcessor::bid (kid[j], k);
            key->isOn = [this, id] { return param (proc, id) > 0.5f; };
            key->onClick = [this, id] { setParam (proc, id, param (proc, id) > 0.5f ? 0.0f : 1.0f); repaint(); };
            key->setTooltip (j == 0 ? U ("EN: prende o apaga el compresor de la banda (apagada pasa tal cual)") : j == 1 ? U ("SOLO: escuchar solo esta banda") : U ("MUDO: callar esta banda"));
            addAndMakeVisible (key);
        }
    for (juce::Component* c : std::initializer_list<juce::Component*> { &input, &output, &mix, &ceiling, &lookahead, &stereo, &bandsSel, &limiterKey, &deltaKey, &prevKey, &nextKey })
        addAndMakeVisible (c);
    limiterKey.text = "LIMITADOR"; limiterKey.isOn = [this] { return param (proc, "limiter") > 0.5f; };
    limiterKey.onClick = [this] { setParam (proc, "limiter", param (proc, "limiter") > 0.5f ? 0.0f : 1.0f); repaint(); };
    deltaKey.text = "DELTA"; deltaKey.isOn = [this] { return param (proc, "delta") > 0.5f; };
    deltaKey.onClick = [this] { setParam (proc, "delta", param (proc, "delta") > 0.5f ? 0.0f : 1.0f); repaint(); };
    prevKey.arrowLeft = true; nextKey.arrowRight = true;
    prevKey.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n); repaint(); };
    nextKey.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % n); repaint(); };
    input.setTooltip (U ("ENTRADA (-24 a +24 dB)")); output.setTooltip (U ("SALIDA (-24 a +24 dB)"));
    mix.setTooltip (U ("MEZCLA: seco / comprimido (paralelo, en fase)"));
    ceiling.setTooltip (U ("TECHO del limitador final (-12 a 0 dBFS)"));
    lookahead.setTooltip (U ("ANTICIPO: el detector ve el sonido antes (0 a 5 ms) y agarra los picos sin distorsión"));
    stereo.setTooltip (U ("ESTÉREO: ENL = los dos lados juntos / SEP = cada lado por su cuenta / M/S = centro y lados por separado"));
    bandsSel.setTooltip (U ("BANDAS: 2, 3 o 4"));
    limiterKey.setTooltip (U ("LIMITADOR: no deja pasar nada arriba del TECHO (la luz ámbar se prende cuando trabaja)"));
    deltaKey.setTooltip (U ("DELTA: escuchar solo lo que está quitando el compresor"));
    prevKey.setTooltip (U ("Preset anterior")); nextKey.setTooltip (U ("Preset siguiente"));
    lastT = juce::Time::getMillisecondCounterHiRes();
    updateEnabled();
}

int Content::numBands() const { return 2 + juce::jlimit (0, 2, (int) std::lround (param (proc, "bands"))); }

void Content::updateEnabled()
{
    const int nb = numBands();
    for (int k = 0; k < tmb::maxBands; ++k)
    {
        const bool en = k < nb;
        for (int i = 0; i < 9; ++i) bandKnobs[k * 9 + i]->setEnabled (en);
        for (int j = 0; j < 3; ++j) bandKeys[k * 3 + j]->setEnabled (en);
    }
    lastBands = nb;
}

void Content::resized()
{
    auto place = [] (juce::Component& c, Pt ctr, float hb) { c.setBounds (juce::roundToInt (ctr.x - hb), juce::roundToInt (ctr.y - hb), juce::roundToInt (hb * 2), juce::roundToInt (hb * 2)); };
    for (int k = 0; k < tmb::maxBands; ++k)
    {
        for (int i = 0; i < 8; ++i) place (*bandKnobs[k * 9 + i], { knobX (i), rowY (k) + 6.0f }, bHalf);
        place (*bandKnobs[k * 9 + 8], { tcX, rowY (k) + 6.0f }, sHalf);
        for (int j = 0; j < 3; ++j) bandKeys[k * 3 + j]->setBounds (keyR (k, j).toNearestInt());
    }
    place (input, cIn, mHalf); place (output, cOut, mHalf); place (mix, cMix, mHalf); place (ceiling, cCeil, mHalf); place (lookahead, cLook, mHalf);
    place (stereo, cStereo, sHalf); place (bandsSel, cBands, sHalf);
    limiterKey.setBounds (limKeyR.toNearestInt()); deltaKey.setBounds (deltaKeyR.toNearestInt());
    prevKey.setBounds (keyPrevR.toNearestInt()); nextKey.setBounds (keyNextR.toNearestInt());
}

void Content::paint (Graphics& g)
{
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (plate, Rectangle<float> (0, 0, (float) W, (float) H));
    paintDisplay (g);
    paintTransfer (g);
    const int nb = numBands(), sel = juce::jlimit (0, nb - 1, proc.selectedBand.load());
    float x[3] { param (proc, "x1"), param (proc, "x2"), param (proc, "x3") };
    for (int k = 0; k < tmb::maxBands; ++k)
    {
        const float y = rowY (k);
        // color de la banda y rango de frecuencias
        g.setColour (bandCol[k].withAlpha (k < nb ? 0.9f : 0.25f));
        g.fillEllipse (52.0f, y + 16.0f, 12.0f, 12.0f);
        if (k < nb)
        {
            const float lo = k == 0 ? 20.0f : x[k - 1], hi = k == nb - 1 ? 20000.0f : x[k];
            auto ft = [] (float f) { return f >= 1000.0f ? juce::String (f / 1000.0f, f < 10000.0f ? 1 : 0) + "k" : juce::String (juce::roundToInt (f)); };
            g.setColour (cream.withAlpha (0.75f));
            g.setFont (sans (6.0f, true));
            g.drawText (ft (lo) + " - " + ft (hi) + " Hz", Rectangle<float> (72.0f, y + 12.0f, 90.0f, 18.0f), juce::Justification::centredLeft);
        }
        if (k == sel) { g.setColour (amber.withAlpha (0.55f)); g.drawRoundedRectangle (numR (k), 5.0f, 1.4f); }
    }
    paintMeters (g);
    // luz del limitador
    {
        const float on = limLamp;
        for (int i = 3; i >= 1; --i) { g.setColour (amber.withAlpha (0.07f * on * (float) i)); const float rr = 5.0f + 3.0f * (float) (4 - i); g.fillEllipse (limLampC.x - rr, limLampC.y - rr, rr * 2, rr * 2); }
        g.setColour (Colour (0xff3a2a14).interpolatedWith (amber, on)); g.fillEllipse (limLampC.x - 4.5f, limLampC.y - 4.5f, 9, 9);
    }
    g.setColour (amber.withAlpha (0.9f));
    g.setFont (sans (8.0f, true));
    g.drawFittedText (proc.getProgramName (proc.getCurrentProgram()), lcdR.reduced (6, 4).toNearestInt(), juce::Justification::centred, 2, 0.85f);
}

// medidores de segmentos: los apagados se ven tenues y los prendidos brillan (con un poco de resplandor)
void Content::paintMeters (Graphics& g)
{
    auto seg = [&g] (const Rectangle<float>& r, Colour c, bool on, float glowAmt)
    {
        if (on)
        {
            g.setColour (c.withAlpha (0.18f * glowAmt)); g.fillRoundedRectangle (r.expanded (1.8f), 2.0f);
            g.setColour (c); g.fillRoundedRectangle (r, 1.2f);
            g.setColour (Colours::white.withAlpha (0.28f)); g.fillRect (r.withHeight (r.getHeight() * 0.35f).reduced (0.6f, 0.0f));
        }
        else { g.setColour (c.withMultipliedBrightness (0.16f).withAlpha (0.9f)); g.fillRoundedRectangle (r, 1.2f); }
    };
    const int nb = numBands();
    for (int k = 0; k < tmb::maxBands; ++k)
    {
        const auto gr = grRow (k), lv = lvRow (k);
        const float grDb = k < nb ? grShow[(size_t) k] : 0.0f, pk = k < nb ? grPeak[(size_t) k] : 0.0f;
        const int litGr = (int) std::ceil (juce::jlimit (0.0f, grFull, grDb) / grFull * (float) grSegs - 0.15f);
        const int pkSeg = (int) std::ceil (juce::jlimit (0.0f, grFull, pk) / grFull * (float) grSegs - 0.15f) - 1;
        for (int i = 0; i < grSegs; ++i) seg (segRect (gr, i, grSegs), i >= 15 ? Colour (0xffff8a3a) : amber, i < litGr || i == pkSeg, 1.0f);
        const float lvDb = k < nb ? 20.0f * std::log10 (lvShow[(size_t) k] + 1.0e-6f) : -100.0f;
        const int litLv = (int) std::floor ((lvDb + 48.0f) / 48.0f * (float) lvSegs + 0.5f);
        for (int i = 0; i < lvSegs; ++i) seg (segRect (lv, i, lvSegs), i >= lvSegs - 2 ? amber : ledBlue, i < litLv, 0.8f);
    }
    for (int c = 0; c < 2; ++c)
    {
        const auto col = outCol (c);
        const float db = 20.0f * std::log10 (outShow[(size_t) c] + 1.0e-6f), pdb = 20.0f * std::log10 (outPeakHold[(size_t) c] + 1.0e-6f);
        const int lit = (int) std::floor ((db + 48.0f) / 48.0f * (float) outSegs + 0.5f), pk = (int) std::floor ((pdb + 48.0f) / 48.0f * (float) outSegs + 0.5f) - 1;
        const float h = col.getHeight() / (float) outSegs;
        for (int i = 0; i < outSegs; ++i)
        {
            const Rectangle<float> r (col.getX(), col.getBottom() - h * (float) (i + 1) + 0.7f, col.getWidth(), h - 1.4f);
            seg (r, i >= outSegs - 2 ? Colour (0xffff6a3a) : i >= outSegs - 6 ? amber : ledBlue, i < lit || i == pk, 0.8f);
        }
    }
}

void Content::paintOverChildren (Graphics& g)
{
    // las bandas que no se usan quedan apagadas
    const int nb = numBands();
    for (int k = nb; k < tmb::maxBands; ++k)
    {
        g.setColour (Colour (0xb8080808));
        g.fillRect (Rectangle<float> (150.0f, rowY (k) - 42.0f, 1214.0f, 84.0f));
    }
}

void Content::paintDisplay (Graphics& g)
{
    const auto gr = graphR();
    const int nb = numBands();
    const float x[3] { param (proc, "x1"), param (proc, "x2"), param (proc, "x3") };
    Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (dispR.reduced (2.0f).toNearestInt());
    const int N = 160;
    std::vector<float> total ((size_t) N + 1, 0.0f);
    bool anySolo = false;
    for (int k = 0; k < nb; ++k) anySolo = anySolo || param (proc, TopMultibandaProcessor::bid ("so", k)) > 0.5f;
    for (int k = 0; k < nb; ++k)
    {
        const bool in = param (proc, TopMultibandaProcessor::bid ("in", k)) > 0.5f;
        const bool aud = param (proc, TopMultibandaProcessor::bid ("mu", k)) < 0.5f && (! anySolo || param (proc, TopMultibandaProcessor::bid ("so", k)) > 0.5f);
        const float gdb = in ? param (proc, TopMultibandaProcessor::bid ("g", k)) - proc.bandGr[(size_t) k].load() : 0.0f;
        const float gl = std::pow (10.0f, gdb / 20.0f);
        Path p, fill;
        for (int i = 0; i <= N; ++i)
        {
            const float f = 20.0f * std::pow (1000.0f, (float) i / N);
            const float m = bandMag (k, nb, f, x) * gl;
            if (aud) total[(size_t) i] += m;
            const Pt q (fToX (f), dbToY (20.0f * std::log10 (m + 1.0e-6f)));
            if (i == 0) { p.startNewSubPath (q); fill.startNewSubPath (q.x, gr.getBottom()); fill.lineTo (q); } else { p.lineTo (q); fill.lineTo (q); }
        }
        fill.lineTo (gr.getRight(), gr.getBottom()); fill.closeSubPath();
        g.setColour (bandCol[k].withAlpha (aud ? 0.16f : 0.05f)); g.fillPath (fill);
        g.setColour (bandCol[k].withAlpha (aud ? 0.75f : 0.25f)); g.strokePath (p, juce::PathStrokeType (1.3f));
    }
    Path t;
    for (int i = 0; i <= N; ++i)
    {
        const float f = 20.0f * std::pow (1000.0f, (float) i / N);
        const Pt q (fToX (f), dbToY (20.0f * std::log10 (total[(size_t) i] + 1.0e-6f)));
        if (i == 0) t.startNewSubPath (q); else t.lineTo (q);
    }
    g.setColour (cream.withAlpha (0.25f)); g.strokePath (t, juce::PathStrokeType (4.0f));
    g.setColour (cream); g.strokePath (t, juce::PathStrokeType (1.5f));
    // cruces que se arrastran
    for (int i = 0; i < nb - 1; ++i)
    {
        const float xx = fToX (x[i]);
        const float dashes[] { 3.0f, 3.0f };
        Path ln; ln.startNewSubPath (xx, gr.getY()); ln.lineTo (xx, gr.getBottom());
        Path dl; juce::PathStrokeType (1.0f).createDashedStroke (dl, ln, dashes, 2);
        g.setColour (amber.withAlpha (dragX == i ? 0.95f : 0.55f)); g.fillPath (dl);
        g.setColour (amber); g.fillEllipse (xx - 5.0f, gr.getY() - 1.0f, 10.0f, 10.0f);
        g.setColour (Colour (0xff1a1206)); g.fillEllipse (xx - 2.0f, gr.getY() + 2.0f, 4.0f, 4.0f);
        g.setColour (amber.withAlpha (0.9f)); g.setFont (sans (5.6f, true));
        const juce::String ft = x[i] >= 1000.0f ? juce::String (x[i] / 1000.0f, 2) + "k" : juce::String (juce::roundToInt (x[i]));
        g.drawText (ft, Rectangle<float> (xx - 30.0f, gr.getY() + 10.0f, 60.0f, 12.0f), juce::Justification::centred);
    }
    // reflejo del vidrio
    g.setGradientFill (juce::ColourGradient (Colours::white.withAlpha (0.07f), dispR.getX(), dispR.getY(), Colours::white.withAlpha (0.0f), dispR.getX() + 180.0f, dispR.getY() + 90.0f, false));
    g.fillRoundedRectangle (dispR, 6.0f);
}

void Content::paintTransfer (Graphics& g)
{
    const auto xg = xferGraph();
    const int nb = numBands(), k = juce::jlimit (0, nb - 1, proc.selectedBand.load());
    const float thr = param (proc, TopMultibandaProcessor::bid ("t", k)), ratio = param (proc, TopMultibandaProcessor::bid ("r", k)), knee = param (proc, TopMultibandaProcessor::bid ("k", k));
    Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (xferR.reduced (2.0f).toNearestInt());
    auto toPt = [&xg] (float in, float out) { return Pt (xg.getX() + xg.getWidth() * (in + 60.0f) / 60.0f, xg.getY() + xg.getHeight() * (-out) / 60.0f); };
    g.setColour (cream.withAlpha (0.18f)); g.drawLine ({ toPt (-60, -60), toPt (0, 0) }, 1.0f);
    Path p;
    for (int i = 0; i <= 120; ++i)
    {
        const float in = -60.0f + 0.5f * (float) i;
        const float out = in - (float) tmb::staticGr (in - thr, ratio, knee);
        const Pt q = toPt (in, out);
        if (i == 0) p.startNewSubPath (q); else p.lineTo (q);
    }
    g.setColour (bandCol[k].withAlpha (0.35f)); g.strokePath (p, juce::PathStrokeType (4.0f));
    g.setColour (bandCol[k]); g.strokePath (p, juce::PathStrokeType (1.6f));
    const Pt tp = toPt (thr, thr);
    g.setColour (amber); g.fillEllipse (tp.x - 3.0f, tp.y - 3.0f, 6.0f, 6.0f);
    g.setColour (cream.withAlpha (0.85f)); g.setFont (sans (6.0f, true));
    g.drawText ("BANDA " + juce::String (k + 1), Rectangle<float> (xg.getX() + 4.0f, xg.getY() + 2.0f, 80.0f, 12.0f), juce::Justification::centredLeft);
    g.setGradientFill (juce::ColourGradient (Colours::white.withAlpha (0.07f), xferR.getX(), xferR.getY(), Colours::white.withAlpha (0.0f), xferR.getX() + 90.0f, xferR.getY() + 80.0f, false));
    g.fillRoundedRectangle (xferR, 6.0f);
}

void Content::mouseDown (const juce::MouseEvent& e)
{
    dragX = -1;
    const auto gr = graphR();
    if (dispR.contains (e.position))
    {
        const int nb = numBands();
        float best = 14.0f;
        for (int i = 0; i < nb - 1; ++i)
        {
            const float d = std::abs (e.position.x - fToX (param (proc, "x" + juce::String (i + 1))));
            if (d < best) { best = d; dragX = i; }
        }
        if (dragX >= 0) if (auto* q = proc.apvts.getParameter ("x" + juce::String (dragX + 1))) q->beginChangeGesture();
        juce::ignoreUnused (gr);
        return;
    }
    for (int k = 0; k < numBands(); ++k)
        if (numR (k).contains (e.position)) { proc.selectedBand.store (k); repaint(); return; }
}
void Content::mouseDrag (const juce::MouseEvent& e)
{
    if (dragX < 0) return;
    if (auto* q = proc.apvts.getParameter ("x" + juce::String (dragX + 1)))
        q->setValueNotifyingHost (q->convertTo0to1 (xToF (e.position.x)));
    repaint (dispR.toNearestInt().expanded (4));
    repaint (Rectangle<int> (36, 252, 130, 380));
}
void Content::mouseUp (const juce::MouseEvent& e)
{
    if (dragX >= 0) { if (auto* q = proc.apvts.getParameter ("x" + juce::String (dragX + 1))) q->endChangeGesture(); dragX = -1; repaint(); return; }
    if (lcdR.contains (e.position)) presetMenu();
}
void Content::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! dispR.contains (e.position)) return;
    for (int i = 0; i < numBands() - 1; ++i)
        if (std::abs (e.position.x - fToX (param (proc, "x" + juce::String (i + 1)))) < 14.0f)
            if (auto* q = proc.apvts.getParameter ("x" + juce::String (i + 1))) { q->beginChangeGesture(); q->setValueNotifyingHost (q->getDefaultValue()); q->endChangeGesture(); repaint(); }
}
void Content::presetMenu()
{
    juce::PopupMenu m; m.addSectionHeader ("PRESETS");
    for (int i = 0; i < proc.getNumPrograms(); ++i) m.addItem (i + 1, proc.getProgramName (i), true, i == proc.getCurrentProgram());
    juce::Component::SafePointer<Content> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (lcdR.toNearestInt())), [sp] (int r) { if (sp != nullptr && r > 0) { sp->proc.setCurrentProgram (r - 1); sp->repaint(); } });
}

void Content::tick()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit (0.001, 0.1, (now - lastT) * 0.001);
    lastT = now;
    if (numBands() != lastBands) { updateEnabled(); repaint(); }
    bool moved = false;
    for (int k = 0; k < tmb::maxBands; ++k)
    {
        // reduccion: sube rapido y baja suave (300 ms); nivel: como un medidor de picos; marca de pico 1.5 s
        const float gr = proc.bandGr[(size_t) k].load(), lv = proc.bandLv[(size_t) k].load();
        const float pg = grShow[(size_t) k], pl = lvShow[(size_t) k], pp = grPeak[(size_t) k];
        grShow[(size_t) k] = gr > grShow[(size_t) k] ? gr : grShow[(size_t) k] + (gr - grShow[(size_t) k]) * (1.0f - std::exp (-dt / 0.3f));
        lvShow[(size_t) k] = lv > lvShow[(size_t) k] ? lv : lvShow[(size_t) k] * std::exp (-dt / 0.35f);
        grPeak[(size_t) k] = gr >= grPeak[(size_t) k] ? gr : std::max (0.0f, grPeak[(size_t) k] - dt * 4.0f);
        if (std::abs (pg - grShow[(size_t) k]) > 0.02f || std::abs (pl - lvShow[(size_t) k]) > 0.001f || std::abs (pp - grPeak[(size_t) k]) > 0.02f)
        { moved = true; repaint (meterR (k).toNearestInt().expanded (3)); }
    }
    for (int c = 0; c < 2; ++c)
    {
        const float v = (c == 0 ? proc.outL : proc.outR).load(), prev = outShow[(size_t) c];
        outShow[(size_t) c] = v > outShow[(size_t) c] ? v : outShow[(size_t) c] * std::exp (-dt / 0.35f);
        outPeakHold[(size_t) c] = v >= outPeakHold[(size_t) c] ? v : outPeakHold[(size_t) c] * std::exp (-dt / 1.5f);
        if (std::abs (prev - outShow[(size_t) c]) > 0.0005f) repaint (outMeterR.toNearestInt().expanded (3));
    }
    const float lampT = juce::jlimit (0.0f, 1.0f, proc.limGr.load() / 1.5f);
    const float lp = limLamp;
    limLamp += (lampT - limLamp) * (1.0f - std::exp (-dt / 0.06f));
    if (std::abs (lp - limLamp) > 0.003f) repaint (Rectangle<float> (limLampC.x - 16, limLampC.y - 16, 32, 32).toNearestInt());
    if (moved) { repaint (dispR.toNearestInt().expanded (4)); }
    int bits = proc.getCurrentProgram() * 64 + proc.selectedBand.load() * 16;
    for (const char* id : { "limiter", "delta" }) bits = bits * 2 + (param (proc, id) > 0.5f ? 1 : 0);
    for (int k = 0; k < tmb::maxBands; ++k) for (const char* b : { "in", "so", "mu" }) bits = bits * 2 + (param (proc, TopMultibandaProcessor::bid (b, k)) > 0.5f ? 1 : 0);
    float sig = 0.0f;
    for (const char* id : { "x1", "x2", "x3" }) sig += param (proc, id);
    for (int k = 0; k < tmb::maxBands; ++k) for (const char* b : { "g", "t", "r", "k" }) sig += param (proc, TopMultibandaProcessor::bid (b, k)) * (float) (k + 3);
    if (bits != lastBits || std::abs (sig - lastSig) > 1.0e-4f) { lastBits = bits; lastSig = sig; repaint(); }
}

TopMultibandaEditor::TopMultibandaEditor (TopMultibandaProcessor& p) : AudioProcessorEditor (p), content (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (content);
    content.setBounds (0, 0, W, H);
    setResizable (true, true);
    setResizeLimits (700, 350, W, H);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    setSize (1120, 560);
    startTimerHz (40);
}
TopMultibandaEditor::~TopMultibandaEditor() { setLookAndFeel (nullptr); }
void TopMultibandaEditor::resized() { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); }
