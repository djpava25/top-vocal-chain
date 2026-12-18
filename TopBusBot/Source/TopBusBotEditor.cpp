#include "TopBusBotEditor.h"
#include "T3AParts.h"
#include <map>
#include <cstring>
#include "UI/CacheEstatica.h"

using namespace tbot;
using juce::Colour; namespace Colours = juce::Colours; using juce::Graphics; using juce::Path; using juce::Rectangle;
using Pt = juce::Point<float>;

namespace
{
    juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
    constexpr float pi = juce::MathConstants<float>::pi, deg = pi / 180.0f;
    float param (TopBusBotProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }
    void setParam (TopBusBotProcessor& p, const char* id, float v)
    { if (auto* q = p.apvts.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } }
    Pt polar (Pt c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }
    const Colour cyan (0xff43e6ff);

    // ------------------------------------------------------------------ tipografia
    juce::String pickFont (std::initializer_list<const char*> names, const juce::String& fallback)
    {
        static const juce::StringArray all = juce::Font::findAllTypefaceNames();
        for (auto* n : names) if (all.contains (n, true)) return n;
        return fallback;
    }
    const juce::String& sansName() { static const juce::String n = pickFont ({ "Helvetica", "Helvetica Neue", "Arial", "Liberation Sans" }, juce::Font::getDefaultSansSerifFontName()); return n; }
    const juce::String& wideName() { static const juce::String n = pickFont ({ "Eurostile", "Microgramma", "Arial Black", "Helvetica Neue", "Arial", "Liberation Sans" }, sansName()); return n; }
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
    void textAt (Graphics& g, const juce::String& t, float x, float y, const juce::Font& f, float hs = 1.0f, float track = 0.0f)
    {
        juce::GlyphArrangement ga; ga.addLineOfText (f.withHorizontalScale (hs).withExtraKerningFactor (track), t, 0, 0);
        Path p; ga.createPath (p);
        const auto b = p.getBounds();
        p.applyTransform (juce::AffineTransform::translation (x - b.getCentreX(), y - b.getCentreY()));
        g.fillPath (p);
    }

    // ------------------------------------------------------------------ geometria del robot (620 x 940)
    const Pt bulbC { 310, 26 };
    constexpr float bulbR = 11.0f;
    const Rectangle<float> headR { 120, 70, 380, 260 }, screenR { 150, 98, 320, 204 }, neckR { 272, 330, 76, 34 };
    const Rectangle<float> earL { 97, 148, 26, 104 }, earR { 497, 148, 26, 104 };
    const Rectangle<float> bodyR { 110, 362, 400, 498 }, chestR { 136, 388, 348, 450 };
    const Rectangle<float> footL { 172, 886, 106, 34 }, footR { 342, 886, 106, 34 };
    const Pt eyeL { 236, 150 }, eyeRc { 384, 150 };
    constexpr float eyeRad = 23.0f;
    const Pt pivot { 310, 152 };
    constexpr float needleLen = 112.0f, swing = 44.0f, grFull = 20.0f;
    float grAngle (float gr) { return (-swing + 2.0f * swing * juce::jlimit (0.0f, 1.04f, gr / grFull)) * deg; }   // 0 = abajo
    Pt hang (Pt c, float r, float a) { return { c.x + r * std::sin (a), c.y + r * std::cos (a) }; }                 // la aguja cuelga: 0 dB a la izquierda
    const Rectangle<float> lcdR { 190, 456, 240, 34 }, keyPrevR { 150, 456, 34, 34 }, keyNextR { 436, 456, 34, 34 };
    const Pt cThr { 205, 562 }, cMk { 415, 562 }, cAtt { 205, 678 }, cRel { 415, 678 }, cRat { 205, 792 }, cHpf { 415, 792 };
    const Pt cMix { 310, 562 }, cHeart { 310, 678 }, nutVca { 310, 794 };
    constexpr float heartR = 25.0f, nutR = 12.0f;
    constexpr float mBodyR = 29.0f, mCapR = 20.5f, mKnobHalf = 38.0f, sBodyR = 19.0f, sCapR = 13.0f, sKnobHalf = 28.0f;
    constexpr float numsR = 47.0f, dotsR = 37.0f;
    // brazos: hombro, codo y mano
    const Pt shL { 104, 404 }, elL { 74, 560 }, haL { 82, 700 }, shR { 516, 404 }, elR { 546, 560 }, haR { 538, 700 };
    constexpr float armR = 13.0f, handR = 24.0f;
    const Pt chestScrews[] { { 150, 402 }, { 470, 402 }, { 150, 826 }, { 470, 826 } };
    const Pt headBolts[] { { 138, 88 }, { 482, 88 }, { 138, 312 }, { 482, 312 } };
    // escalas de las perillas por pasos
    constexpr float stepA0 = -100.0f, stepA1 = 100.0f, relA0 = -120.0f, relA1 = 120.0f, contA0 = -135.0f, contA1 = 135.0f;

    // ------------------------------------------------------------------ serigrafia blanca del pecho
    void drawSilk (Graphics& g)
    {
        g.setColour (Colours::white);
        auto T = [&g] (const juce::String& t, float x, float y, float cap, bool bold = true, float tr = 0.08f) { textAt (g, t, x, y, sans (cap, bold), 1.0f, tr); if (! bold) textAt (g, t, x + 0.35f, y, sans (cap, bold), 1.0f, tr); };
        auto dot = [&g] (Pt c, float r) { g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2); };
        // marca
        g.drawEllipse (178.0f - 12.0f, 416.0f - 12.0f, 24, 24, 1.8f);
        T ("HM", 178, 416, 7.0f, true, 0.0f);
        textAt (g, "ANALOG HM", 262, 416, wide (9.0f), 1.1f, 0.06f);
        textAt (g, "TOP BUS BOT", 380, 416, wide (11.0f), 1.0f, 0.05f);
        T ("PRESET", 310, 446, 6.0f, true, 0.14f);
        // perillas continuas
        auto cont = [&] (Pt c, const juce::String& lab, std::initializer_list<std::pair<float, const char*>> nums, const char* unit)
        {
            for (int i = 0; i <= 10; ++i) dot (polar (c, dotsR, (contA0 + (contA1 - contA0) * (float) i / 10.0f) * deg), i % 5 == 0 ? 1.8f : 1.2f);
            for (auto& [pos, t] : nums) { const Pt q = polar (c, numsR + 2.0f, (contA0 + (contA1 - contA0) * pos) * deg); T (t, q.x, q.y, 6.6f, false); }
            T (lab, c.x, c.y - 64.0f, 8.0f, true, 0.12f);
            juce::ignoreUnused (unit);
        };
        cont (cThr, "UMBRAL", { { 0.0f, "-20" }, { 0.5f, "0" }, { 1.0f, "+20" } }, "dB");
        cont (cMk, "GANANCIA", { { 0.0f, "-5" }, { 0.25f, "0" }, { 1.0f, "+15" } }, "dB");
        // perillas por pasos
        auto stepped = [&] (Pt c, const juce::String& lab, std::initializer_list<const char*> names, float a0, float a1, const char* unit)
        {
            const int n = (int) names.size(); int i = 0;
            for (auto* t : names)
            {
                const float a = (a0 + (a1 - a0) * (float) i / (float) (n - 1)) * deg;
                dot (polar (c, dotsR, a), 1.6f);
                const Pt q = polar (c, numsR + 3.0f + (std::strlen (t) > 3 ? 7.0f : 0.0f), a);
                T (t, q.x, q.y, 6.6f, false);
                ++i;
            }
            T (lab + "  " + unit, c.x, c.y - 64.0f, 8.0f, true, 0.12f);
        };
        stepped (cAtt, "ATAQUE", { ".1", ".3", "1", "3", "10", "30" }, stepA0, stepA1, "ms");
        stepped (cRel, "SOLTADO", { ".1", ".2", ".4", ".8", "1.6", "AUTO", "AUTO2" }, relA0, relA1, "s");
        stepped (cRat, U ("RELACIÓN"), { "1.5", "2", "3", "4", "5", "10" }, stepA0, stepA1, ":1");
        stepped (cHpf, "FILTRO", { "OFF", "30", "60", "105", "125", "185" }, stepA0, stepA1, "Hz");
        // columna del centro
        for (int i = 0; i <= 10; ++i) dot (polar (cMix, 27.0f, (contA0 + (contA1 - contA0) * (float) i / 10.0f) * deg), 1.1f);
        T ("MEZCLA", cMix.x, cMix.y - 44.0f, 7.0f, true, 0.12f);
        { const Pt a = polar (cMix, 34.0f, contA0 * deg), b = polar (cMix, 34.0f, contA1 * deg); T ("SECO", a.x - 6.0f, a.y + 4.0f, 5.4f, false); T ("TODO", b.x + 6.0f, b.y + 4.0f, 5.4f, false); }
        T (U ("EN LÍNEA"), cHeart.x, cHeart.y + 42.0f, 7.0f, true, 0.12f);
        T ("VCA", nutVca.x, nutVca.y - 28.0f, 7.0f, true, 0.12f);
        T ("MODERNA", nutVca.x - 24.0f, nutVca.y + 26.0f, 5.4f, true, 0.06f);
        T ("VINTAGE", nutVca.x + 24.0f, nutVca.y + 26.0f, 5.4f, true, 0.06f);
    }
    // tinta cian de la pantalla de la cara (escala de la aguja con forma de sonrisa)
    void drawFaceInk (Graphics& g)
    {
        g.setColour (Colours::white);
        Path arc;
        const int N = 40;
        for (int i = 0; i <= N; ++i) { const Pt p = hang (pivot, needleLen, grAngle (grFull * (float) i / N)); if (i == 0) arc.startNewSubPath (p); else arc.lineTo (p); }
        g.strokePath (arc, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        for (int db = 0; db <= 20; ++db)
        {
            const float a = grAngle ((float) db);
            const bool major = db % 4 == 0;
            g.drawLine ({ hang (pivot, needleLen, a), hang (pivot, needleLen + (major ? 9.0f : 5.0f), a) }, major ? 1.6f : 1.0f);
            if (major) { const Pt q = hang (pivot, needleLen + 18.0f, a); textAt (g, juce::String (db), q.x, q.y, sans (7.2f, true)); }
        }
        textAt (g, "dB", pivot.x, 292, sans (6.0f, true), 1.0f, 0.1f);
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
    // distancia de un punto al segmento ab
    float segDist (Pt p, Pt a, Pt b, float& t)
    {
        const Pt ab = b - a, ap = p - a;
        t = juce::jlimit (0.0f, 1.0f, (ap.x * ab.x + ap.y * ab.y) / (ab.x * ab.x + ab.y * ab.y));
        return p.getDistanceFrom (a + ab * t);
    }
    float roundRectDist (Pt p, const Rectangle<float>& r, float rad)   // distancia hacia adentro (positiva dentro)
    {
        const float qx = std::abs (p.x - r.getCentreX()) - (r.getWidth() * 0.5f - rad), qy = std::abs (p.y - r.getCentreY()) - (r.getHeight() * 0.5f - rad);
        const float out = std::sqrt (std::max (qx, 0.0f) * std::max (qx, 0.0f) + std::max (qy, 0.0f) * std::max (qy, 0.0f)) + std::min (std::max (qx, qy), 0.0f);
        return rad - out;
    }

    // ------------------------------------------------------------------ el robot (se calcula una vez)
    r3d::Mat graphite (float px, float py, float wear)
    {
        const float n = r3d::fbm (px * 0.02f, py * 0.02f, 201, 3), f = r3d::vnoise (px * 0.3f, py * 0.3f, 203);
        const float t = 0.90f + 0.08f * n + 0.03f * (f - 0.5f) + 0.10f * wear;
        r3d::Mat m = r3d::srgb (0.235f * t, 0.262f * t, 0.158f * t, 0, 0.40f - 0.12f * wear); m.f0 = 0.05f;   // verde militar mate
        return m;
    }
    // pintura vieja: se desconcha en las orillas y deja ver el acero, rayones, golpes, sucio en las esquinas y polvo
    // d = distancia hacia adentro desde la orilla de la pieza (px de diseno); scr / dent = mascaras de rayones y golpes
    r3d::Mat agedPaint (float px, float py, float d, float scr, float dent, float& dh, int seed)
    {
        r3d::Mat m = graphite (px, py, 0.0f);
        const float edge = std::exp (-std::max (0.0f, d) / 4.0f);
        const float chipN = r3d::fbm (px * 0.045f, py * 0.045f, 301 + seed, 4);
        const float chip = r3d::smooth ((chipN + 0.30f * edge + 0.35f * dent - 0.74f) / 0.035f);
        r3d::Mat steel = r3d::srgb (0.47f, 0.48f, 0.50f, 1, 0.40f);
        { const float t = 0.80f + 0.25f * r3d::vnoise (px * 0.4f, py * 0.4f, 305); steel.r *= t; steel.g *= t; steel.b *= t; }
        dh = -0.45f * chip - 2.2f * dent;
        m = t3p::mixM (m, steel, chip);
        // borde del desconchado: la pintura se levanta un poco y se ve mas clara
        const float rim = std::exp (-std::pow ((chipN + 0.30f * edge + 0.35f * dent - 0.74f) / 0.02f, 2.0f)) * (1.0f - chip);
        m.r += 0.04f * rim; m.g += 0.04f * rim; m.b += 0.045f * rim; dh += 0.25f * rim;
        // rayones finos que dejan ver el metal
        if (scr > 0) { m = t3p::mixM (m, steel, 0.55f * scr); dh -= 0.12f * scr; }
        // sucio: se junta en las orillas y abajo, la pintura pierde brillo
        const float grimeN = r3d::fbm (px * 0.018f, py * 0.018f, 307 + seed, 4);
        const float grime = r3d::clamp01 ((grimeN - 0.30f) * 2.2f) * (0.25f + 0.55f * edge);
        m.r *= 1.0f - 0.42f * grime; m.g *= 1.0f - 0.40f * grime; m.b *= 1.0f - 0.38f * grime; m.gloss -= 0.22f * grime;
        // manchas de agua y polvo claro
        const float stain = r3d::clamp01 ((r3d::fbm (px * 0.008f, py * 0.012f, 309 + seed, 3) - 0.62f) * 5.0f);
        m.r += 0.03f * stain; m.g += 0.03f * stain; m.b += 0.028f * stain; m.gloss -= 0.15f * stain;
        if (r3d::hash ((int) (px * 0.6f), (int) (py * 0.6f), 311) > 0.9965f) { m.r += 0.10f; m.g += 0.10f; m.b += 0.09f; m.gloss = 0.2f; }
        return m;
    }
    // cromo viejo: opaco, con picaduras
    r3d::Mat oldChrome (float px, float py, float tone)
    {
        r3d::Mat m = t3p::chrome (0.62f, tone);
        const float n = r3d::fbm (px * 0.05f, py * 0.05f, 313, 3);
        const float t = 0.80f + 0.25f * n; m.r *= t; m.g *= t; m.b *= t;
        if (r3d::hash ((int) px, (int) py, 317) > 0.985f) { m.r *= 0.5f; m.g *= 0.5f; m.b *= 0.5f; m.gloss = 0.3f; }
        return m;
    }
    juce::Image renderPlate()
    {
        static juce::Image cached; AHM_VACIAR_AL_CERRAR (cached);
        if (cached.isValid()) return cached;
        constexpr float k = 1.5f;
        const int iw = (int) ((float) Content::W * k), ih = (int) ((float) Content::H * k);
        const auto silk = maskOf (iw, ih, k, [] (Graphics& g) { drawSilk (g); }, 0);
        const auto ink = maskOf (iw, ih, k, [] (Graphics& g) { drawFaceInk (g); }, 0);
        const auto lcdM = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (lcdR, 4.0f); }, 1);
        const auto floorSh = maskOf (iw, ih, k, [] (Graphics& g) { g.fillEllipse (130, 902, 360, 30); }, 14);
        const auto bodySh = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (bodyR.translated (6, 10), 36.0f); g.fillRoundedRectangle (headR.translated (6, 10), 46.0f); }, 16);
        // rayones (lineas finas al azar, casi todas en la misma direccion, como de uso) y golpes (abolladuras)
        const auto scratchM = maskOf (iw, ih, k, [] (Graphics& g)
        {
            juce::Random r (4242);
            for (int n = 0; n < 420; ++n)
            {
                const float x = 60.0f + 500.0f * r.nextFloat(), y = 60.0f + 840.0f * r.nextFloat();
                const float ang = (r.nextFloat() < 0.75f ? -0.35f : 1.2f) + 0.5f * (r.nextFloat() - 0.5f), len = 4.0f + 30.0f * r.nextFloat() * r.nextFloat();
                g.setOpacity (0.35f + 0.65f * r.nextFloat());
                g.drawLine (x, y, x + len * std::cos (ang), y + len * std::sin (ang), 0.35f + 0.5f * r.nextFloat());
            }
        }, 0);
        const auto dentM = maskOf (iw, ih, k, [] (Graphics& g)
        {
            juce::Random r (777);
            const Pt spots[] { { 172, 120 }, { 470, 290 }, { 128, 520 }, { 496, 700 }, { 300, 352 }, { 140, 760 }, { 488, 470 }, { 230, 318 }, { 410, 80 }, { 72, 640 }, { 548, 600 }, { 200, 900 } };
            for (Pt c : spots)
            {
                const float w = 8.0f + 14.0f * r.nextFloat(), hh = 5.0f + 9.0f * r.nextFloat();
                g.setOpacity (0.5f + 0.5f * r.nextFloat());
                g.fillEllipse (c.x - w * 0.5f, c.y - hh * 0.5f, w, hh);
            }
        }, 5);
        const float cx = (float) iw * 0.5f, cy = (float) ih * 0.5f;
        auto fn = [&] (float rx, float ry)
        {
            const float px = rx + cx, py = ry + cy;
            const int ix = juce::jlimit (0, iw - 1, (int) px), iy = juce::jlimit (0, ih - 1, (int) py);
            const size_t i = (size_t) (iy * iw + ix);
            const float X = px / k, Y = py / k;
            const Pt P (X, Y);
            r3d::Sample s;
            // fondo: taller oscuro con un poco de luz cian desde arriba
            {
                const float v = 1.0f - 0.5f * juce::jlimit (0.0f, 1.0f, Y / (float) Content::H);
                const float glowB = std::exp (-std::pow ((X - 310.0f) / 260.0f, 2.0f)) * (0.5f + 0.5f * v);
                s.m = r3d::srgb (0.045f + 0.02f * glowB, 0.055f + 0.035f * glowB, 0.066f + 0.045f * glowB, 0, 0.2f);
                if (Y > 896.0f)
                {
                    // piso de cemento del taller
                    const float c1 = r3d::fbm (px * 0.03f, py * 0.09f, 321, 4), sp = r3d::hash (ix, iy, 323);
                    const float t = 0.75f + 0.30f * c1 + (sp > 0.97f ? 0.12f : 0.0f);
                    s.m = r3d::srgb (0.085f * t, 0.088f * t, 0.092f * t, 0, 0.25f);
                }
                const float sh = std::max (floorSh[i] * 0.75f, bodySh[i] * 0.45f);
                s.m.r *= 1.0f - sh; s.m.g *= 1.0f - sh; s.m.b *= 1.0f - sh;
            }
            float h = 0;
            auto put = [&] (const r3d::Mat& m, float a, float hh) { if (a <= 0.0f) return; s.m = t3p::mixM (s.m, m, a); h = h * (1.0f - a) + hh * a; };
            // antena
            { float t; const float d = segDist (P, { 310, 70 }, { 310, 32 }, t); if (d < 3.2f) put (oldChrome (px, py, 0.78f), r3d::clamp01 ((3.2f - d) * k), 8.0f + 3.0f * std::sqrt (std::max (0.0f, 1.0f - (d / 3.2f) * (d / 3.2f)))); }
            { const float d = P.getDistanceFrom ({ 310, 70 }); if (d < 12.0f && Y < 74) put (oldChrome (px, py, 0.66f), r3d::clamp01 ((12.0f - d) * k), 9.0f + 2.0f * r3d::fillet (12.0f - d, 4.0f)); }
            // piernas y pies
            for (float lx : { 225.0f, 395.0f })
            {
                const float d = std::abs (X - lx);
                if (Y > 850 && Y < 892 && d < 14.0f) { r3d::Mat m = oldChrome (px, py, 0.66f); const float rib = 0.5f + 0.5f * std::cos ((Y - 850.0f) * 0.9f); m.r *= 0.8f + 0.2f * rib; m.g *= 0.8f + 0.2f * rib; m.b *= 0.8f + 0.2f * rib; put (m, r3d::clamp01 ((14.0f - d) * k), 10.0f * std::sqrt (std::max (0.0f, 1.0f - (d / 14.0f) * (d / 14.0f)))); }
            }
            for (auto& f : { footL, footR })
            {
                const float d = roundRectDist (P, f, 14.0f);
                if (d > -1.0f)
                {
                    float dh; r3d::Mat m = agedPaint (px, py, d, scratchM[i], dentM[i], dh, 5); m.r *= 0.7f; m.g *= 0.7f; m.b *= 0.7f;
                    if (Y > f.getBottom() - 9.0f) { m = r3d::srgb (0.03f, 0.03f, 0.032f, 0, 0.22f); const float dust = r3d::fbm (px * 0.05f, py * 0.05f, 325, 2); m.r += 0.03f * dust; m.g += 0.03f * dust; m.b += 0.03f * dust; }   // suela de goma gastada
                    put (m, r3d::clamp01 ((d + 0.5f) * k), 12.0f * r3d::fillet (d, 8.0f) + dh);
                }
            }
            // brazos (tubos con hombro, codo y mano)
            for (int side = 0; side < 2; ++side)
            {
                const Pt sh = side == 0 ? shL : shR, el = side == 0 ? elL : elR, ha = side == 0 ? haL : haR;
                for (auto seg : { std::pair<Pt, Pt> { sh, el }, std::pair<Pt, Pt> { el, ha } })
                {
                    float t; const float d = segDist (P, seg.first, seg.second, t);
                    if (d < armR)
                    {
                        const float z = std::sqrt (std::max (0.0f, 1.0f - (d / armR) * (d / armR)));
                        float dh; const r3d::Mat m = agedPaint (px, py, armR - d, scratchM[i], dentM[i], dh, 7);
                        put (m, r3d::clamp01 ((armR - d) * k), 14.0f + 9.0f * z + dh);
                    }
                }
                for (auto [c, R] : { std::pair<Pt, float> { sh, 17.0f }, std::pair<Pt, float> { el, 15.0f } })
                {
                    const float d = P.getDistanceFrom (c);
                    if (d < R) put (oldChrome (px, py, 0.70f), r3d::clamp01 ((R - d) * k), 18.0f + 12.0f * std::sqrt (std::max (0.0f, 1.0f - (d / R) * (d / R))));
                }
                {
                    // mano: disco con una ranura (pinza simple)
                    const float d = P.getDistanceFrom (ha);
                    if (d < handR)
                    {
                        float dh; r3d::Mat m = agedPaint (px, py, handR - d, scratchM[i], dentM[i], dh, 9);
                        float hh = 16.0f + 10.0f * r3d::fillet (handR - d, 7.0f) + dh;
                        if (std::abs (X - ha.x) < 3.0f && Y > ha.y) { m.r *= 0.3f; m.g *= 0.3f; m.b *= 0.3f; hh -= 8.0f; }
                        put (m, r3d::clamp01 ((handR - d) * k), hh);
                    }
                }
            }
            // cuerpo
            {
                const float d = roundRectDist (P, bodyR, 36.0f);
                if (d > -1.0f)
                {
                    float dh; const r3d::Mat m = agedPaint (px, py, d, scratchM[i], dentM[i], dh, 1);
                    float hh = 20.0f + 10.0f * r3d::fillet (d, 14.0f) + dh;
                    // remaches a los lados del cuerpo
                    for (float rx : { bodyR.getX() + 12.0f, bodyR.getRight() - 12.0f })
                        for (float ry = bodyR.getY() + 40.0f; ry < bodyR.getBottom() - 30.0f; ry += 34.0f)
                        { const float rr = P.getDistanceFrom ({ rx, ry }); if (rr < 3.4f) hh += 1.6f * std::sqrt (std::max (0.0f, 1.0f - (rr / 3.4f) * (rr / 3.4f))); }
                    put (m, r3d::clamp01 ((d + 0.5f) * k), hh);
                }
                const float dc = roundRectDist (P, chestR, 20.0f);
                if (dc > -1.0f)
                {
                    // placa del pecho: aluminio cepillado oscuro, hundida
                    const float br = r3d::vnoise (px * 0.004f, py * 1.4f, 221), fine = r3d::vnoise (px * 0.03f, py * 2.6f, 223);
                    const float t = 0.86f + 0.08f * br + 0.05f * (fine - 0.5f);
                    r3d::Mat m = r3d::srgb (0.28f * t, 0.29f * t, 0.31f * t, 1, 0.50f + 0.08f * br);
                    // uso: rayones, sucio en las orillas y huellas alrededor de las perillas
                    if (scratchM[i] > 0) { m.r *= 1.0f + 0.5f * scratchM[i]; m.g *= 1.0f + 0.5f * scratchM[i]; m.b *= 1.0f + 0.5f * scratchM[i]; }
                    const float edgeC = std::exp (-std::max (0.0f, dc) / 6.0f), gN = r3d::fbm (px * 0.02f, py * 0.02f, 331, 4);
                    const float grime = r3d::clamp01 ((gN - 0.32f) * 2.0f) * (0.20f + 0.60f * edgeC);
                    m.r *= 1.0f - 0.45f * grime; m.g *= 1.0f - 0.43f * grime; m.b *= 1.0f - 0.40f * grime; m.gloss -= 0.2f * grime;
                    const float smudge = r3d::clamp01 ((r3d::fbm (px * 0.012f, py * 0.012f, 333, 3) - 0.58f) * 4.0f);
                    m.gloss -= 0.18f * smudge;
                    const float a = r3d::clamp01 ((dc + 0.5f) * k);
                    s.m = t3p::mixM (s.m, m, a);
                    h = h - 4.0f * r3d::fillet (dc, 3.0f) + 0.08f * fine - 1.2f * dentM[i];
                    // letras gastadas: se borran un poco donde mas se toca
                    const float worn = 0.50f * r3d::clamp01 ((r3d::fbm (px * 0.06f, py * 0.06f, 335, 3) - 0.48f) * 3.0f);
                    const float sk = silk[i] * (1.0f - worn) * (1.0f - 0.8f * scratchM[i]);
                    if (sk > 0) { r3d::Mat inkOld = t3p::ink(); inkOld.r *= 0.86f; inkOld.g *= 0.86f; inkOld.b *= 0.82f; s.m = t3p::mixM (s.m, inkOld, sk); h += 0.3f * sk; }
                    if (lcdM[i] > 0) { auto gm = r3d::srgb (0.010f, 0.012f, 0.014f, 0, 0.95f); gm.f0 = 0.06f; s.m = t3p::mixM (s.m, gm, lcdM[i]); h -= 2.5f * lcdM[i]; }
                }
            }
            // cuello (fuelle cromado)
            if (neckR.contains (P)) { const float rib = 0.5f + 0.5f * std::cos ((Y - neckR.getY()) * 0.75f); r3d::Mat m = oldChrome (px, py, 0.52f); m.r *= 0.75f + 0.25f * rib; m.g *= 0.75f + 0.25f * rib; m.b *= 0.75f + 0.25f * rib; put (m, 1.0f, 16.0f + 3.0f * rib + 4.0f * std::sqrt (std::max (0.0f, 1.0f - std::pow ((X - 310.0f) / 38.0f, 2.0f)))); }
            // orejas (cilindros con rejilla)
            for (auto& e : { earL, earR })
            {
                const float d = roundRectDist (P, e, 10.0f);
                if (d > -1.0f)
                {
                    float dh; r3d::Mat m = agedPaint (px, py, d, scratchM[i], dentM[i], dh, 3);
                    float hh = 18.0f + 6.0f * r3d::fillet (d, 6.0f) + dh;
                    if (d > 5.0f && std::fmod (Y - e.getY(), 9.0f) < 3.0f) { m.r *= 0.35f; m.g *= 0.35f; m.b *= 0.35f; hh -= 2.0f; }
                    put (m, r3d::clamp01 ((d + 0.5f) * k), hh);
                }
            }
            // cabeza y pantalla
            {
                const float d = roundRectDist (P, headR, 46.0f);
                if (d > -1.0f) { float dh; const r3d::Mat m = agedPaint (px, py, d, scratchM[i], dentM[i], dh, 11); put (m, r3d::clamp01 ((d + 0.5f) * k), 24.0f + 12.0f * r3d::fillet (d, 18.0f) + dh); }
                const float ds = roundRectDist (P, screenR, 26.0f);
                if (ds > -3.0f && ds < 0.0f) { s.m = t3p::mixM (s.m, oldChrome (px, py, 0.72f), r3d::clamp01 ((ds + 3.0f) * k * 0.6f)); h += 1.5f; }   // marco cromado
                if (ds > 0.0f)
                {
                    // pantalla de vidrio oscuro retroiluminada en cian (mas luz en el centro)
                    const float gx = (X - screenR.getCentreX()) / (screenR.getWidth() * 0.5f), gy = (Y - screenR.getCentreY()) / (screenR.getHeight() * 0.5f);
                    const float uneven = 0.78f + 0.30f * r3d::fbm (px * 0.012f, py * 0.012f, 341, 3) - 0.10f * std::exp (-std::pow ((Y - 214.0f) / 5.0f, 2.0f));
                    const float lit = juce::jmax (0.0f, 1.0f - 0.55f * gx * gx - 0.45f * gy * gy) * r3d::smooth (ds / 14.0f) * uneven;
                    r3d::Mat m = r3d::srgb (0.012f, 0.020f, 0.026f, 0, 0.92f); m.f0 = 0.05f;
                    m.er = 0.010f * lit; m.eg = 0.045f * lit; m.eb = 0.060f * lit;
                    // rejilla de pixeles muy fina
                    if (((int) (X * 2.0f) % 3 == 0) || ((int) (Y * 2.0f) % 3 == 0)) { m.eg *= 0.85f; m.eb *= 0.85f; }
                    if (ink[i] > 0) { r3d::Mat in = r3d::srgb (0.30f, 0.90f, 1.00f, 0, 0.5f); in.er = 0.10f; in.eg = 0.55f; in.eb = 0.70f; m = t3p::mixM (m, in, ink[i]); }
                    s.m = t3p::mixM (s.m, m, r3d::clamp01 (ds * k));
                    h = h - 6.0f * r3d::fillet (ds, 4.0f);
                }
            }
            // tornillos
            for (Pt c : headBolts) { const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = 6.0f * k; if (std::sqrt (dx * dx + dy * dy) < R + 1) { const auto q = t3p::phillips (dx, dy, R); s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; } }
            for (Pt c : chestScrews) { const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = 5.0f * k; if (std::sqrt (dx * dx + dy * dy) < R + 1) { const auto q = t3p::phillips (dx, dy, R); s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; } }
            { const float dx = (X - nutVca.x) * k, dy = (Y - nutVca.y) * k, R = nutR * k; if (std::sqrt (dx * dx + dy * dy) < R + 1) { const auto q = t3p::hexNut (dx, dy, R); if (q.m.alpha > 0) { s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; } } }
            // sombra de contacto de perillas y del corazon
            struct Kc { Pt c; float R; };
            for (const Kc& kc : { Kc { cThr, mBodyR }, Kc { cMk, mBodyR }, Kc { cAtt, mBodyR }, Kc { cRel, mBodyR }, Kc { cRat, mBodyR }, Kc { cHpf, mBodyR }, Kc { cMix, sBodyR }, Kc { cHeart, heartR + 4.0f } })
            {
                const float dx = X - kc.c.x - 1.5f, dy = Y - kc.c.y - 3.0f, rr = std::sqrt (dx * dx + dy * dy);
                if (rr < kc.R * 1.5f) { const float ao = 1.0f - 0.55f * std::exp (-std::pow ((rr - kc.R) / (0.16f * kc.R), 2.0f)) - (rr < kc.R ? 0.4f : 0.0f); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
            }
            s.h = h; return s;
        };
        cached = r3d::render (iw, ih, fn);
        return cached;
    }
    // vidrio de la pantalla (reflejos por encima de ojos y aguja)
    juce::Image renderGlass()
    {
        static juce::Image cached; AHM_VACIAR_AL_CERRAR (cached);
        if (cached.isValid()) return cached;
        constexpr float k = 2.0f;
        const int w = (int) (screenR.getWidth() * k), hgt = (int) (screenR.getHeight() * k);
        juce::Image img (juce::Image::ARGB, w, hgt, true);
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < hgt; ++y)
            for (int x = 0; x < w; ++x)
            {
                const Pt P (screenR.getX() + (float) x / k, screenR.getY() + (float) y / k);
                const float d = roundRectDist (P, screenR, 26.0f);
                if (d < 0) continue;
                const float X = P.x - screenR.getX(), Y = P.y - screenR.getY();
                float a = 0.0f;
                // franja curva del reflejo arriba a la izquierda y brillo del canto
                a += 0.13f * r3d::smooth ((Y - 6.0f) / 6.0f) * r3d::smooth ((44.0f - Y + 0.12f * X) / 16.0f) * r3d::smooth ((X - 18.0f) / 30.0f) * r3d::smooth ((200.0f - X) / 60.0f);
                a += 0.05f * r3d::smooth ((X - 268.0f) / 10.0f) * r3d::smooth ((Y - 120.0f) / 30.0f) * r3d::smooth ((300.0f - X) / 6.0f);
                a += 0.10f * (1.0f - r3d::smooth (d / 2.5f));
                if (r3d::hash (x / 3, y / 3, 231) > 0.998f) a += 0.08f * r3d::hash (x, y, 232);
                // vidrio viejo: manchas de dedos y polvo
                a += 0.05f * r3d::clamp01 ((r3d::fbm (X * 0.03f, Y * 0.03f, 233, 4) - 0.55f) * 4.0f);
                if (r3d::hash (x / 2, y / 2, 235) > 0.9975f) a += 0.10f;
                bd.setPixelColour (x, y, Colours::white.withAlpha (juce::jlimit (0.0f, 0.5f, a)));
            }
        {
            // rayones finos sobre el vidrio
            Graphics g (img);
            g.addTransform (juce::AffineTransform::scale (k));
            Path clip; clip.addRoundedRectangle (0, 0, screenR.getWidth(), screenR.getHeight(), 26.0f);
            g.reduceClipRegion (clip);
            juce::Random r (99);
            for (int n = 0; n < 70; ++n)
            {
                const float x = screenR.getWidth() * r.nextFloat(), y = screenR.getHeight() * r.nextFloat();
                const float ang = -0.25f + 0.5f * r.nextFloat() + (r.nextFloat() < 0.3f ? 1.4f : 0.0f), len = 6.0f + 40.0f * r.nextFloat() * r.nextFloat();
                g.setColour (Colours::white.withAlpha (0.05f + 0.10f * r.nextFloat()));
                g.drawLine (x, y, x + len * std::cos (ang), y + len * std::sin (ang), 0.4f + 0.4f * r.nextFloat());
            }
        }
        cached = img;
        return cached;
    }

    // ------------------------------------------------------------------ piezas (cache)
    std::map<juce::String, juce::Image>& cache() { static std::map<juce::String, juce::Image> c; AHM_VACIAR_AL_CERRAR ([] { c.clear(); }); return c; }
    void knobDims (int kind, float& half, float& R, float& Rc)
    {
        if (kind == 3) { half = mKnobHalf; R = mBodyR; Rc = mCapR; }
        else { half = sKnobHalf; R = sBodyR; Rc = sCapR; }
    }
    const juce::Image& bodyImage (int kind, int px)
    {
        const juce::String key = "k" + juce::String (kind) + "_" + juce::String (px);
        auto& c = cache();
        auto it = c.find (key);
        if (it != c.end()) return it->second;
        float half, R0, Rc0; knobDims (kind, half, R0, Rc0);
        const float sc = (float) px / (2.0f * half), R = R0 * sc, Rc = Rc0 * sc;
        auto img = r3d::render (px, px, [=] (float x, float y)
                                { return t3p::knobBody (x, y, R, Rc, kind == 3 ? 32 : 24, 0.55f * R, -0.05f * R, -0.06f * R, 0, 17 + kind); },
                                { 0.05f * R, 0.11f * R, 0.13f * R, 0.62f, 0.05f * R, 0.5f });
        return c[key] = img;
    }
    const juce::Image& leverImage (bool right, int px)
    {
        const juce::String key = juce::String (right ? "R" : "L") + juce::String (px);
        auto& c = cache();
        auto it = c.find (key);
        if (it != c.end()) return it->second;
        const float sc = (float) px / 56.0f, R = nutR * sc;
        auto img = r3d::render (px, px, [=] (float x, float y) { return t3p::batLever (x, y, R, right ? 1.0f : -1.0f); }, { 0.10f * R * (right ? 1.0f : -1.0f), 0.30f * R, 0.20f * R, 0.55f, 0, 0 });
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
    // boton redondo de plastico translucido con aro cromado (encendido brilla en cian)
    const juce::Image& heartImage (int px, bool on, bool pressed)
    {
        const juce::String key = "H" + juce::String (px) + (on ? "1" : "0") + (pressed ? "p" : "");
        auto& c = cache();
        auto it = c.find (key);
        if (it != c.end()) return it->second;
        const float R = (float) px * 0.5f - 2.0f, Rl = R * 0.78f;
        auto img = r3d::render (px, px, [=] (float x, float y)
        {
            r3d::Sample s; const float r = std::sqrt (x * x + y * y);
            s.m = t3p::chrome (0.86f, 0.80f); s.m.alpha = r3d::clamp01 (R + 0.5f - r);
            s.h = 0.18f * R * r3d::fillet (R - r, 0.12f * R);
            if (r < Rl + 0.5f)
            {
                const float u = r / Rl, a = r3d::clamp01 (Rl + 0.5f - r);
                r3d::Mat m = r3d::srgb (on ? 0.25f : 0.05f, on ? 0.80f : 0.15f, on ? 0.92f : 0.18f, 0, 0.94f); m.f0 = 0.06f;
                const float glowF = on ? (1.0f - 0.55f * u * u) : 0.0f;
                m.er = 0.08f * glowF; m.eg = 0.55f * glowF; m.eb = 0.70f * glowF;
                s.m = t3p::mixM (s.m, m, a);
                s.h = s.h * (1.0f - a) + ((pressed ? 0.10f : 0.16f) * R + 0.22f * Rl * std::sqrt (std::max (0.0f, 1.0f - u * u))) * a;
            }
            return s;
        }, { 0.04f * R, 0.10f * R, 0.12f * R, 0.55f, 0.04f * R, 0.4f });
        return c[key] = img;
    }
}

// =====================================================================================================
Look::Look()
{
    setColour (juce::PopupMenu::backgroundColourId, Colour (0xff171b20));
    setColour (juce::PopupMenu::textColourId, Colour (0xffe6ecef));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (0xff17606e));
    setColour (juce::PopupMenu::headerTextColourId, Colour (0xff9fb3ba));
    setColour (juce::TooltipWindow::backgroundColourId, Colour (0xff171b20));
    setColour (juce::TooltipWindow::textColourId, Colour (0xffe6ecef));
}
void Look::drawBubble (Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const Rectangle<float>& body)
{
    g.setColour (Colour (0xf0171b20)); g.fillRoundedRectangle (body, 4);
    g.setColour (Colour (0x8043e6ff)); g.drawRoundedRectangle (body.reduced (0.5f), 4, 1.0f);
}

Knob::Knob (APVTS& s, const juce::String& id, int k, float a0, float a1) : kind (k)
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (a0 * deg + 2 * pi, a1 * deg + 2 * pi, true);
    setMouseDragSensitivity (kind == 3 ? 240 : 200);
    setPopupDisplayEnabled (true, true, nullptr, 900);
    setVelocityBasedMode (false);
    if (auto* p = s.getParameter (id)) setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    att = std::make_unique<APVTS::SliderAttachment> (s, id, *this);
}
float Knob::angleRad() const
{
    const auto rp = getRotaryParameters();
    const float pos = (float) getNormalisableRange().convertTo0to1 (getValue());
    return rp.startAngleRadians + pos * (rp.endAngleRadians - rp.startAngleRadians);
}
bool Knob::hitTest (int x, int y)
{
    float half, R, Rc; knobDims (kind, half, R, Rc);
    const float c = (float) getWidth() * 0.5f, dx = (float) x - c, dy = (float) y - c;
    return dx * dx + dy * dy < (R + 6) * (R + 6);
}
void Knob::paint (Graphics& g)
{
    const float S = (float) getWidth(), half = S * 0.5f;
    float h0, R, Rc; knobDims (kind, h0, R, Rc);
    const float a = angleRad();
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (bodyImage (kind, juce::roundToInt (S * 2.0f)), Rectangle<float> (0, 0, S, S));
    const Pt top = Pt (half, half) + Pt (-0.05f * R, -0.06f * R);
    const float w = kind == 3 ? 2.8f : 2.2f;
    const juce::Line<float> lt (polar (top, Rc + 1.5f, a), polar (top, R - 1.2f, a));
    g.setColour (Colours::black.withAlpha (0.55f)); g.drawLine (lt, w + 1.6f);
    g.setColour (cyan); g.drawLine (lt, w);
    const juce::Line<float> lc (polar (top, Rc * 0.30f, a), polar (top, Rc * 0.86f, a));
    g.setColour (Colours::black.withAlpha (0.45f)); g.drawLine (lc, 1.3f);
    g.setColour (Colours::white.withAlpha (0.35f)); g.drawLine ({ lc.getStart().translated (0.6f, 0.6f), lc.getEnd().translated (0.6f, 0.6f) }, 0.6f);
}

void Toggle::paint (Graphics& g)
{
    const bool right = isRight != nullptr && isRight();
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (leverImage (right, getWidth() * 2), getLocalBounds().toFloat());
}

void Key::paint (Graphics& g)
{
    const int w = getWidth(), h = getHeight();
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (keyImage (w * 2, h * 2, held), getLocalBounds().toFloat());
    g.setColour (Colour (0xffd8e4e8));
    const float cx = (float) w * 0.5f, cy = (float) h * 0.5f + (held ? 1.0f : 0.0f), s = 5.0f;
    Path p;
    if (left) p.addTriangle (cx - s, cy, cx + s * 0.7f, cy - s, cx + s * 0.7f, cy + s);
    else p.addTriangle (cx + s, cy, cx - s * 0.7f, cy - s, cx - s * 0.7f, cy + s);
    g.fillPath (p);
}

bool Heart::hitTest (int x, int y)
{
    const float c = (float) getWidth() * 0.5f, dx = (float) x - c, dy = (float) y - c;
    return dx * dx + dy * dy < c * c;
}
void Heart::paint (Graphics& g)
{
    const bool on = isOn != nullptr && isOn();
    const float S = (float) getWidth();
    if (on)
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (cyan.withAlpha (0.05f * (float) i));
            const float r = S * 0.5f - 6.0f + 2.2f * (float) (5 - i);
            g.fillEllipse (S * 0.5f - r, S * 0.5f - r, r * 2, r * 2);
        }
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    const float inset = 8.0f;
    g.drawImage (heartImage (juce::roundToInt ((S - 2 * inset) * 2.0f), on, held), Rectangle<float> (inset, inset, S - 2 * inset, S - 2 * inset));
    g.setColour (on ? Colour (0xff04252c) : Colour (0xff9fb3ba));
    textAt (g, "IN", S * 0.5f, S * 0.5f + (held ? 0.8f : 0.0f), sans (8.0f, true), 1.0f, 0.1f);
}

// =====================================================================================================
Content::Content (TopBusBotProcessor& p)
    : proc (p),
      thr (p.apvts, "threshold", 3, contA0, contA1), makeup (p.apvts, "makeup", 3, contA0, contA1),
      attack (p.apvts, "attack", 3, stepA0, stepA1), release (p.apvts, "release", 3, relA0, relA1),
      ratio (p.apvts, "ratio", 3, stepA0, stepA1), hpf (p.apvts, "hpf", 3, stepA0, stepA1),
      mix (p.apvts, "mix", 1, contA0, contA1)
{
    plate = renderPlate();
    glass = renderGlass();
    vblank = std::make_unique<juce::VBlankAttachment> (this, [this] { animate(); });
    for (juce::Component* c : std::initializer_list<juce::Component*> { &thr, &makeup, &attack, &release, &ratio, &hpf, &mix, &vca, &prevKey, &nextKey, &heart })
        addAndMakeVisible (c);
    vca.isRight = [this] { return param (proc, "vca") > 0.5f; };
    vca.onClick = [this] { setParam (proc, "vca", param (proc, "vca") > 0.5f ? 0.0f : 1.0f); repaint(); };
    heart.isOn = [this] { return proc.isIn(); };
    heart.onClick = [this] { setParam (proc, "in", proc.isIn() ? 0.0f : 1.0f); repaint(); };
    prevKey.left = true; nextKey.left = false;
    prevKey.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n); repaint(); };
    nextKey.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % n); repaint(); };
    thr.setTooltip (U ("UMBRAL: desde dónde empieza a comprimir (-20 a +20; 0 = -10 dBFS de pico). Para el bus: busca 2 a 4 dB en la aguja"));
    makeup.setTooltip (U ("GANANCIA: recupera el volumen que quita la compresión (-5 a +15 dB)"));
    attack.setTooltip (U ("ATAQUE: 0.1 ms agarra todo; 10 y 30 ms dejan pasar el golpe del bombo y la caja (el clásico 'pegamento')"));
    release.setTooltip (U ("SOLTADO: 0.1 a 1.6 s. AUTO suelta rápido después de golpes sueltos y lento cuando comprime seguido; AUTO 2 es el doble de rápido"));
    ratio.setTooltip (U ("RELACIÓN: 1.5:1 y 2:1 (master suave) hasta 10:1 (casi limitador). La rodilla es suave y se cierra con relaciones altas"));
    hpf.setTooltip (U ("FILTRO: quita graves solo del detector (OFF, 30 a 185 Hz). El bombo y el bajo dejan de hacer bombear la mezcla"));
    mix.setTooltip (U ("MEZCLA: seco / comprimido (compresión en paralelo, sin desfase)"));
    vca.setTooltip (U ("VCA: MODERNA (muy limpia) o VINTAGE (más 2do armónico, crece cuando comprime)"));
    heart.setTooltip (U ("EN LÍNEA: apagado pasa la señal sin procesar (la aguja sigue marcando)"));
    prevKey.setTooltip (U ("Preset anterior")); nextKey.setTooltip (U ("Preset siguiente"));
    awake = proc.isIn() ? 1.0f : 0.0f;
    lastT = juce::Time::getMillisecondCounterHiRes();
    nextBlink = lastT + 4000.0;
}

void Content::resized()
{
    auto place = [] (juce::Component& c, Pt ctr, float hb) { c.setBounds (juce::roundToInt (ctr.x - hb), juce::roundToInt (ctr.y - hb), juce::roundToInt (hb * 2), juce::roundToInt (hb * 2)); };
    place (thr, cThr, mKnobHalf); place (makeup, cMk, mKnobHalf); place (attack, cAtt, mKnobHalf); place (release, cRel, mKnobHalf);
    place (ratio, cRat, mKnobHalf); place (hpf, cHpf, mKnobHalf); place (mix, cMix, sKnobHalf);
    place (vca, nutVca, 28); place (heart, cHeart, heartR + 8.0f);
    prevKey.setBounds (keyPrevR.toNearestInt()); nextKey.setBounds (keyNextR.toNearestInt());
}

void Content::paint (Graphics& g)
{
    g.fillAll (Colour (0xff0c0f12));
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (plate, Rectangle<float> (0, 0, (float) W, (float) H));
    const float gr = needle * grFull;
    // antena: se prende con la compresion
    {
        const float on = bulb;
        for (int i = 5; i >= 1; --i) { g.setColour (cyan.withAlpha (0.06f * on * (float) i / 5.0f)); const float r = bulbR + 3.0f * (float) (6 - i); g.fillEllipse (bulbC.x - r, bulbC.y - r, r * 2, r * 2); }
        juce::ColourGradient gb (cyan.withMultipliedBrightness (0.25f + 0.75f * on).brighter (0.6f * on), bulbC.x - 3, bulbC.y - 4, Colour (0xff062a33).interpolatedWith (cyan, 0.5f * on), bulbC.x + 6, bulbC.y + 7, true);
        g.setGradientFill (gb); g.fillEllipse (bulbC.x - bulbR, bulbC.y - bulbR, bulbR * 2, bulbR * 2);
        g.setColour (Colours::white.withAlpha (0.35f + 0.3f * on)); g.fillEllipse (bulbC.x - 6, bulbC.y - 7, 6, 4);
    }
    {
        Graphics::ScopedSaveState ss (g);
        Path scr; scr.addRoundedRectangle (screenR, 26.0f);
        g.reduceClipRegion (scr);
        // ojos: aro cian, brillo y parpados que bajan cuando comprime fuerte (o cuando esta apagado)
        const float lidAmt = juce::jlimit (0.0f, 1.0f, juce::jmax (lids, 0.55f * (1.0f - awake), blink));
        for (Pt e : { eyeL, eyeRc })
        {
            const float bright = 0.35f + 0.65f * awake;
            for (int i = 4; i >= 1; --i) { g.setColour (cyan.withAlpha (0.05f * bright * (float) i)); const float r = eyeRad + 2.5f * (float) (5 - i); g.fillEllipse (e.x - r, e.y - r, r * 2, r * 2); }
            g.setGradientFill (juce::ColourGradient (cyan.withAlpha (0.55f * bright), e.x - 4, e.y - 6, Colour (0xff052a34).withAlpha (0.9f), e.x + eyeRad, e.y + eyeRad, true));
            g.fillEllipse (e.x - eyeRad, e.y - eyeRad, eyeRad * 2, eyeRad * 2);
            g.setColour (cyan.withAlpha (0.9f * bright)); g.drawEllipse (e.x - eyeRad + 1.5f, e.y - eyeRad + 1.5f, eyeRad * 2 - 3, eyeRad * 2 - 3, 3.0f);
            g.setColour (Colours::white.withAlpha (0.75f * bright)); g.fillEllipse (e.x - 9, e.y - 11, 8, 6);
            if (lidAmt > 0.01f)
            {
                Graphics::ScopedSaveState s2 (g);
                Path eye; eye.addEllipse (e.x - eyeRad - 3, e.y - eyeRad - 3, eyeRad * 2 + 6, eyeRad * 2 + 6);
                g.reduceClipRegion (eye);
                const float yLid = e.y - eyeRad - 3 + (2.0f * eyeRad + 6.0f) * lidAmt;
                g.setColour (Colour (0xff061418)); g.fillRect (e.x - eyeRad - 4, e.y - eyeRad - 4, eyeRad * 2 + 8, yLid - (e.y - eyeRad - 4));
                g.setColour (cyan.withAlpha (0.8f * bright)); g.drawLine (e.x - eyeRad - 3, yLid, e.x + eyeRad + 3, yLid, 2.0f);
            }
        }
        // aguja que cuelga de la nariz
        const float a = grAngle (gr);
        const Pt tip = hang (pivot, needleLen + 6.0f, a), base = pivot;
        for (int i = 3; i >= 1; --i) { g.setColour (cyan.withAlpha (0.06f * (float) i)); g.drawLine ({ base, tip }, 1.0f + 2.0f * (float) i); }
        g.setColour (Colour (0xffeafcff)); g.drawLine ({ base, tip }, 1.6f);
        g.setGradientFill (juce::ColourGradient (Colour (0xffd5dde2), pivot.x - 3, pivot.y - 4, Colour (0xff3a4148), pivot.x + 5, pivot.y + 6, true));
        g.fillEllipse (pivot.x - 8, pivot.y - 8, 16, 16);
        g.setColour (Colours::black.withAlpha (0.4f)); g.drawEllipse (pivot.x - 8, pivot.y - 8, 16, 16, 0.8f);
        g.drawImage (glass, screenR);
    }
    g.setColour (cyan.withAlpha (0.9f));
    g.setFont (sans (8.5f, true));
    g.drawFittedText (proc.getProgramName (proc.getCurrentProgram()), lcdR.reduced (6, 4).toNearestInt(), juce::Justification::centred, 1, 0.85f);
}

void Content::mouseUp (const juce::MouseEvent& e)
{
    if (lcdR.contains (e.position)) presetMenu();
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
    animate();
    const int bits = proc.getCurrentProgram() * 4 + (proc.isIn() ? 2 : 0) + (param (proc, "vca") > 0.5f ? 1 : 0);
    if (bits != lastBits) { lastBits = bits; repaint(); }
}
void Content::animate()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    float dt = (float) juce::jlimit (0.0, 0.1, (now - lastT) * 0.001);
    lastT = now;
    if (dt <= 0.0002f) return;
    const float gr = proc.grDb.load();
    const float prev = needle, lidPrev = lids, bulbPrev = bulb, awakePrev = awake, blinkPrev = blink;
    // aguja (2do orden) en 0..1 de la escala
    float tgt = juce::jlimit (0.0f, 1.04f, gr / grFull);
    tgtSm += (tgt - tgtSm) * (1.0f - std::exp (-dt / 0.006f));
    const int sub = juce::jlimit (2, 16, (int) std::ceil (dt / 0.002f));
    for (int i = 0; i < sub; ++i)
    {
        const float h = dt / (float) sub, wn = 20.0f, z = 0.75f;
        const float acc = wn * wn * (tgtSm - needle) - 2.0f * z * wn * needleVel;
        needleVel += acc * h; needle += needleVel * h;
        if (needle < -0.02f) { needle = -0.02f; needleVel = 0; }
        if (needle > 1.04f) { needle = 1.04f; needleVel = 0; }
    }
    // gestos: entrecierra los ojos cuando comprime mas de 4 dB, la antena se prende desde 1 dB, parpadea cada tanto
    lids += (juce::jlimit (0.0f, 0.5f, (gr - 4.0f) / 16.0f) - lids) * (1.0f - std::exp (-dt / 0.25f));
    bulb += (juce::jlimit (0.0f, 1.0f, (gr - 0.5f) / 4.0f) - bulb) * (1.0f - std::exp (-dt / 0.08f));
    awake += ((proc.isIn() ? 1.0f : 0.0f) - awake) * (1.0f - std::exp (-dt / 0.3f));
    if (now > nextBlink) { blink = 1.0f; nextBlink = now + 5500.0 + 3000.0 * juce::Random::getSystemRandom().nextDouble(); }
    else blink = juce::jmax (0.0f, blink - dt / 0.16f);
    if (std::abs (prev - needle) > 0.0004f || std::abs (lids - lidPrev) > 0.002f || std::abs (awake - awakePrev) > 0.002f || std::abs (blink - blinkPrev) > 0.001f)
        repaint (screenR.toNearestInt().expanded (2));
    if (std::abs (bulb - bulbPrev) > 0.003f) repaint (Rectangle<float> (bulbC.x - 30, bulbC.y - 30, 60, 60).toNearestInt());
}

TopBusBotEditor::TopBusBotEditor (TopBusBotProcessor& p) : AudioProcessorEditor (p), content (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (content);
    content.setBounds (0, 0, W, H);
    setResizable (true, true);
    setResizeLimits (372, 564, W, H);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    setSize (496, 752);
    startTimerHz (60);
}
TopBusBotEditor::~TopBusBotEditor() { setLookAndFeel (nullptr); }
void TopBusBotEditor::resized() { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); }
