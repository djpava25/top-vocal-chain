#include "TopFuriaEditor.h"
#include "T3AParts.h"
#include <map>
#include "UI/CacheEstatica.h"

using namespace tfur;
using juce::Colour; namespace Colours = juce::Colours; using juce::Graphics; using juce::Path; using juce::Rectangle;
using Pt = juce::Point<float>;

namespace
{
    juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
    constexpr float pi = juce::MathConstants<float>::pi, deg = pi / 180.0f;
    float param (TopFuriaProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }
    void setParam (TopFuriaProcessor& p, const char* id, float v)
    { if (auto* q = p.apvts.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } }
    Pt polar (Pt c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }

    // ------------------------------------------------------------------ tipografia (calibrada por la altura real de las mayusculas)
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

    // ------------------------------------------------------------------ geometria (frente 2U: 1388 x 255 + bandeja)
    const Rectangle<float> panelR { 6, 6, 1388, 255 }, trayR { 6, 270, 1388, 84 };
    const Pt cIn { 420, 138 }, cAtt { 590, 86 }, cRel { 590, 196 }, cRat { 1040, 138 }, cOut { 1228, 138 };
    const Pt cColor { 890, 318 }, cMix { 1160, 318 };
    constexpr float bodyR = 46.0f, capR = 33.0f, dotsR = 62.0f, numsR = 80.0f, knobHalf = 58.0f;
    constexpr float sBodyR = 21.0f, sCapR = 14.5f, sDotsR = 33.0f, sNumsR = 44.0f, sKnobHalf = 30.0f;
    constexpr float tBodyR = 16.0f, tCapR = 11.0f, tDotsR = 24.0f, tKnobHalf = 22.0f;
    constexpr float mBodyR = 29.0f, mCapR = 20.5f, mDotsR = 41.0f, mNumsR = 64.0f, mKnobHalf = 38.0f;
    constexpr float bigA0 = -150.0f, bigA1 = 150.0f, ratA0 = -135.0f, ratA1 = 135.0f, colA0 = -60.0f, colA1 = 60.0f, mixA0 = -135.0f, mixA1 = 135.0f;
    const Pt screws[] { { 66, 62 }, { 66, 206 }, { 1342, 62 }, { 1342, 206 } };
    const Pt slots[] { { 28, 24 }, { 28, 243 }, { 1372, 24 }, { 1372, 243 } };
    const Pt nutPower { 150, 205 }, nutDetHp { 430, 318 }, nutDetBand { 535, 318 }, nutLink { 640, 318 }, nutAudioHp { 780, 318 }, nutBruto { 1025, 318 };
    constexpr float nutR = 12.0f;
    const Pt ledPower { 238, 205 }, ledD1 { 760, 224 }, ledD3 { 840, 224 };
    constexpr float ledR = 7.0f;
    // medidor de reduccion
    const Rectangle<float> bezelR { 664, 46, 272, 156 }, windowR { 678, 58, 244, 128 }, lipR { 676, 164, 248, 24 };
    const Pt pivot { 800, 300 };
    constexpr float arcR = 198.0f, swing = 30.0f, grFull = 26.0f;
    float grPos (float gr) { return 1.0f - std::sqrt (juce::jlimit (0.0f, 1.2f * grFull, gr) / grFull); }   // 1 = sin reduccion (derecha)
    float grAngle (float gr) { return (-swing + 2.0f * swing * grPos (gr)) * deg; }
    // bandeja
    const Rectangle<float> lcdR { 74, 299, 236, 38 }, keyPrevR { 34, 300, 34, 36 }, keyNextR { 316, 300, 34, 36 };

    // ------------------------------------------------------------------ serigrafia blanca
    void drawSilk (Graphics& g)
    {
        g.setColour (Colours::white);
        auto T = [&g] (const juce::String& t, float x, float y, float cap, bool bold = true, float hs = 1.0f, float tr = 0.0f)
        { textAt (g, t, x, y, sans (cap, bold), hs, tr); if (! bold) textAt (g, t, x + 0.4f, y, sans (cap, bold), hs, tr); };
        auto dot = [&g] (Pt c, float r) { g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2); };
        // ---- escalas 0..10 de ENTRADA y SALIDA (puntos intermedios)
        for (Pt c : { cIn, cOut })
        {
            for (int i = 0; i <= 20; ++i)
            {
                const float a = (bigA0 + (bigA1 - bigA0) * (float) i / 20.0f) * deg;
                dot (polar (c, dotsR, a), i % 2 == 0 ? 2.3f : 1.4f);
            }
            for (int i = 0; i <= 10; ++i)
            {
                const float a = (bigA0 + (bigA1 - bigA0) * (float) i / 10.0f) * deg;
                const Pt q = polar (c, numsR, a);
                T (juce::String (i), q.x, q.y, 9.5f, false);
            }
        }
        T ("ENTRADA", cIn.x, 240, 10.5f, true, 1.05f, 0.10f);
        T ("SALIDA", cOut.x, 240, 10.5f, true, 1.05f, 0.10f);
        // ---- ATAQUE / SOLTADO: 0 2 4 6 8 10
        for (Pt c : { cAtt, cRel })
        {
            for (int i = 0; i <= 10; ++i)
            {
                const float a = (bigA0 + (bigA1 - bigA0) * (float) i / 10.0f) * deg;
                if (i % 2 == 0) { const Pt q = polar (c, sNumsR, a); T (juce::String (i), q.x, q.y, 7.5f, false); dot (polar (c, sDotsR, a), 1.6f); }
                else dot (polar (c, sDotsR, a), 1.2f);
            }
        }
        T ("ATAQUE", cAtt.x, 24, 9.0f, true, 1.05f, 0.10f);
        T ("SOLTADO", cRel.x, 250, 9.0f, true, 1.05f, 0.10f);
        // ---- RELACION: 8 posiciones
        const auto names = TopFuriaProcessor::ratioNames();
        for (int i = 0; i < 8; ++i)
        {
            const float a = (ratA0 + (ratA1 - ratA0) * (float) i / 7.0f) * deg;
            g.drawLine ({ polar (cRat, mDotsR, a), polar (cRat, mDotsR + 7.0f, a) }, 1.6f);
            const Pt q = polar (cRat, mNumsR, a);
            if (i == 5) { T ("10:1", q.x, q.y - 4.5f, 8.5f, false); T ("OPTO", q.x, q.y + 6.0f, 5.8f, true, 1.0f, 0.10f); }
            else T (names[i], q.x, q.y, i == 7 ? 7.5f : 8.5f, i == 7, 1.0f, i == 7 ? 0.08f : 0.0f);
        }
        T (U ("RELACIÓN"), cRat.x, 240, 10.5f, true, 1.05f, 0.10f);
        // ---- medidor y luces
        T (U ("DISTORSIÓN"), 800, 248, 7.0f, true, 1.0f, 0.14f);
        T ("1%", ledD1.x + 22, ledD1.y, 7.5f, false);
        T ("3%", ledD3.x + 22, ledD3.y, 7.5f, false);
        // ---- marca propia AnalogHM
        g.drawEllipse (122.0f - 14.0f, 50.0f - 14.0f, 28, 28, 2.0f);
        T ("HM", 122, 50, 8.5f, true, 0.92f);
        textAt (g, "ANALOG HM", 212, 50, wide (13.0f), 1.15f, 0.04f);
        textAt (g, "TOP FURIA", 190, 104, wide (24.0f), 1.05f, 0.06f);
        T ("COMPRESOR  VCA  DE  8  CURVAS", 190, 136, 7.2f, true, 1.0f, 0.12f);
        T (U ("CON  DISTORSIÓN  PROGRAMABLE"), 190, 152, 6.2f, true, 1.0f, 0.12f);
        T ("ENCENDIDO", 194, 240, 7.0f, true, 1.0f, 0.14f);
        // ---- bandeja
        T ("PRESET", lcdR.getCentreX(), 286, 7.5f, true, 1.1f, 0.1f);
        T ("HP 100", nutDetHp.x, 287, 7.5f, true); T ("BANDA 6K", nutDetBand.x, 287, 7.5f, true); T ("LINK", nutLink.x, 287, 7.5f, true);
        T ("DETECTOR", nutDetBand.x, 345, 6.8f, true, 1.0f, 0.14f);
        T ("HP 62", nutAudioHp.x, 287, 7.5f, true);
        T ("LIMPIO", cColor.x - 30, 296, 6.0f, true); T (U ("VÁLVULA"), cColor.x, 284, 6.0f, true); T ("CINTA", cColor.x + 30, 296, 6.0f, true);
        T ("AUDIO", (nutAudioHp.x + cColor.x) * 0.5f, 345, 6.8f, true, 1.0f, 0.14f);
        T ("BRUTO", nutBruto.x, 287, 7.5f, true); T ("AGRESIVO", nutBruto.x, 345, 6.8f, true, 1.0f, 0.14f);
        for (Pt c : { nutPower, nutDetHp, nutDetBand, nutLink, nutAudioHp, nutBruto })      // marca de "encendido" a la derecha
            dot ({ c.x + 33.0f, c.y + (c.y > 260 ? 13.0f : 15.0f) }, 1.6f);
        for (int i = 0; i <= 10; ++i) dot (polar (cMix, tDotsR, (mixA0 + (mixA1 - mixA0) * (float) i / 10.0f) * deg), 1.2f);
        T ("SECO", cMix.x - 28, 344, 6.0f, true); T ("COMP", cMix.x + 28, 344, 6.0f, true);
        T ("MEZCLA", cMix.x, 284, 7.5f, true);
        T ("DJ PAVA HM MUSIC", 1300, 318, 6.2f, true, 1.0f, 0.14f);
    }
    // ------------------------------------------------------------------ escala del medidor (tinta negra / roja sobre la cara ambar)
    void drawFace (Graphics& g, bool red)
    {
        auto T = [&g] (const juce::String& t, float x, float y, float cap) { textAt (g, t, x, y, sans (cap, false), 0.92f); textAt (g, t, x + 0.25f, y, sans (cap, false), 0.92f); };
        g.setColour (Colours::white);
        const float split = 10.0f;
        Path arc;
        if (! red) arc.addCentredArc (pivot.x, pivot.y, arcR, arcR, 0, grAngle (split), grAngle (0) + 0.004f, true);
        else arc.addCentredArc (pivot.x, pivot.y, arcR, arcR, 0, grAngle (grFull) - 0.004f, grAngle (split), true);
        g.strokePath (arc, juce::PathStrokeType (1.2f));
        if (red)
        {
            Path band; const int N = 24;
            for (int i = 0; i <= N; ++i) { const float t = (float) i / N, a = grAngle (split) + t * (grAngle (grFull) - grAngle (split)); const Pt p = polar (pivot, arcR - 1.5f, a); if (i == 0) band.startNewSubPath (p); else band.lineTo (p); }
            for (int i = N; i >= 0; --i) { const float t = (float) i / N, a = grAngle (split) + t * (grAngle (grFull) - grAngle (split)); band.lineTo (polar (pivot, arcR - 1.5f - (3.0f + 7.0f * t), a)); }
            band.closeSubPath(); g.fillPath (band);
        }
        const float marks[] { 0, 1, 2, 3, 4, 6, 8, 10, 14, 20, 26 };
        for (float db : marks)
        {
            if ((db > split) != red && ! (db == split && ! red)) continue;
            const float a = grAngle (db);
            g.drawLine ({ polar (pivot, arcR, a), polar (pivot, arcR + 9.0f, a) }, 1.3f);
            const Pt q = polar (pivot, arcR + 18.0f, a);
            T (juce::String ((int) db), q.x, q.y, 7.6f);
        }
        if (! red)
        {
            for (float db : { 0.5f, 1.5f, 2.5f, 5.0f, 7.0f }) { const float a = grAngle (db); g.drawLine ({ polar (pivot, arcR, a), polar (pivot, arcR + 5.0f, a) }, 1.0f); }
            T (U ("REDUCCIÓN  dB"), 800, 150, 6.8f);
            g.drawEllipse (800 - 7.0f, 128 - 7.0f, 14, 14, 1.0f);
            textAt (g, "HM", 800, 128, sans (4.6f, true), 0.92f);
        }
        else for (float db : { 12.0f, 17.0f, 23.0f }) { const float a = grAngle (db); g.drawLine ({ polar (pivot, arcR, a), polar (pivot, arcR + 5.0f, a) }, 1.0f); }
    }

    // ------------------------------------------------------------------ mascaras para la placa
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

    // ------------------------------------------------------------------ placa roja (se calcula una vez)
    juce::Image renderPlate()
    {
        static juce::Image cached; AHM_VACIAR_AL_CERRAR (cached);
        if (cached.isValid()) return cached;
        constexpr float k = 1.5f;
        const int iw = (int) ((float) Content::W * k), ih = (int) ((float) Content::H * k);
        const auto panel = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (panelR, 2.0f); }, 1);
        const auto tray = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (trayR, 2.5f); }, 1);
        const auto silk = maskOf (iw, ih, k, [] (Graphics& g) { drawSilk (g); }, 0);
        const auto holes = maskOf (iw, ih, k, [] (Graphics& g) { for (Pt c : slots) g.fillRoundedRectangle (c.x - 11.0f, c.y - 5.5f, 22.0f, 11.0f, 5.5f); }, 1);
        const auto ledRing = maskOf (iw, ih, k, [] (Graphics& g) { for (Pt c : { ledPower, ledD1, ledD3 }) g.fillEllipse (c.x - ledR - 3.0f, c.y - ledR - 3.0f, (ledR + 3.0f) * 2, (ledR + 3.0f) * 2); }, 1);
        const auto outer = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (bezelR, 6.0f); }, 3);
        const auto ledge = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (windowR.expanded (5.0f), 4.0f); }, 2);
        const auto win = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (windowR, 2.5f); }, 2);
        const auto winSh = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (windowR.translated (3.0f, 10.0f).reduced (5.0f, 0.0f), 3.0f); }, 10);
        const auto inkB = maskOf (iw, ih, k, [] (Graphics& g) { drawFace (g, false); }, 0);
        const auto inkR = maskOf (iw, ih, k, [] (Graphics& g) { drawFace (g, true); }, 0);
        const auto glassM = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (lcdR, 4.0f); }, 1);
        const auto inkM = t3p::ink();
        const auto chassis = r3d::srgb (0.025f, 0.025f, 0.028f, 0, 0.3f);
        const float cx = (float) iw * 0.5f, cy = (float) ih * 0.5f;
        auto fn = [&] (float rx, float ry)
        {
            const float px = rx + cx, py = ry + cy;
            const int ix = juce::jlimit (0, iw - 1, (int) px), iy = juce::jlimit (0, ih - 1, (int) py);
            const size_t i = (size_t) (iy * iw + ix);
            const float X = px / k, Y = py / k;
            r3d::Sample s; s.m = chassis;
            float h = 0;
            if (panel[i] > 0)
            {
                // aluminio anodizado rojo con cepillado horizontal fino
                const float streak = r3d::vnoise (px * 0.0025f, py * 1.35f, 43), fineS = r3d::vnoise (px * 0.02f, py * 2.6f, 47);
                const float cloud = r3d::fbm (px * 0.004f, py * 0.004f, 3, 3), grain = r3d::hash (ix, iy, 41);
                const float tone = 0.80f + 0.06f * cloud + 0.06f * (streak - 0.5f) + 0.04f * (fineS - 0.5f) + 0.025f * (grain - 0.5f);
                r3d::Mat m = r3d::srgb (0.60f * tone, 0.055f * tone, 0.050f * tone, 0, 0.48f + 0.10f * streak); m.f0 = 0.07f;
                s.m = t3p::mixM (s.m, m, panel[i]);
                h += 4.0f * panel[i] + 0.12f * fineS + 0.05f * streak + 0.02f * grain;
                const float ex = std::min ({ X - panelR.getX(), panelR.getRight() - X, Y - panelR.getY(), panelR.getBottom() - Y });
                if (ex < 3.0f) h -= 1.2f * (1.0f - ex / 3.0f) * panel[i];
            }
            if (tray[i] > 0)
            {
                const float tone = 0.94f + 0.06f * r3d::fbm (px * 0.02f, py * 0.02f, 5, 3) + 0.05f * (r3d::vnoise (px * 0.003f, py * 0.7f, 13) - 0.5f);
                r3d::Mat m = r3d::srgb (0.120f * tone, 0.118f * tone, 0.122f * tone, 0, 0.42f);
                s.m = t3p::mixM (s.m, m, tray[i]);
                h += 4.0f * tray[i];
            }
            if (silk[i] > 0) { s.m = t3p::mixM (s.m, inkM, silk[i]); h += 0.35f * silk[i]; }
            if (holes[i] > 0) { s.m = t3p::mixM (s.m, r3d::srgb (0.008f, 0.008f, 0.009f, 0, 0.2f), holes[i]); h -= 7.0f * holes[i]; }
            if (ledRing[i] > 0) { s.m = t3p::mixM (s.m, t3p::chrome (0.80f, 0.70f), ledRing[i]); h += 2.0f * ledRing[i]; }
            // marco del medidor (plastico negro en relieve) y la cara ambar hundida
            const float o = outer[i], w = win[i], le = ledge[i];
            if (o > 0)
            {
                h += 10.0f * o - 5.0f * le - 14.0f * w;
                s.m = t3p::mixM (s.m, t3p::plastic (0.030f, 0.030f, 0.033f, 0.72f), juce::jlimit (0.0f, 1.0f, o * 1.4f));
                if (le > 0.02f && w < 0.98f) s.m = t3p::mixM (s.m, t3p::plastic (0.018f, 0.018f, 0.020f, 0.38f), juce::jlimit (0.0f, 1.0f, le * (1.0f - w)));
                if (w > 0)
                {
                    const float lit = 0.25f + 0.75f * winSh[i];
                    const float gx = (X - 800.0f) / 120.0f, gy = (Y - 122.0f) / 60.0f;
                    const float glow = (1.0f - 0.24f * gx * gx - 0.12f * gy * gy) * lit;
                    r3d::Mat face = r3d::srgb (0.97f, 0.84f, 0.58f, 0, 0.22f); face.f0 = 0.03f;
                    face.r *= lit; face.g *= lit; face.b *= lit;
                    face.er = 0.48f * glow; face.eg = 0.32f * glow; face.eb = 0.11f * glow;
                    const float tex = 0.97f + 0.03f * r3d::vnoise (px * 0.3f, py * 0.3f, 21);
                    face.r *= tex; face.g *= tex; face.b *= tex;
                    if (inkB[i] > 0) { r3d::Mat in = r3d::srgb (0.06f, 0.055f, 0.05f, 0, 0.3f); in.er = face.er * 0.10f; in.eg = face.eg * 0.10f; in.eb = face.eb * 0.10f; face = t3p::mixM (face, in, inkB[i]); }
                    if (inkR[i] > 0) { r3d::Mat in = r3d::srgb (0.82f, 0.10f, 0.07f, 0, 0.3f); in.er = face.er * 0.55f; in.eg = face.eg * 0.06f; in.eb = face.eb * 0.04f; face = t3p::mixM (face, in, inkR[i]); }
                    s.m = t3p::mixM (s.m, face, w);
                }
            }
            if (glassM[i] > 0) { auto gm = r3d::srgb (0.010f, 0.010f, 0.011f, 0, 0.95f); gm.f0 = 0.06f; s.m = t3p::mixM (s.m, gm, glassM[i]); h -= 3.0f * glassM[i]; }
            for (Pt c : { nutPower, nutDetHp, nutDetBand, nutLink, nutAudioHp, nutBruto })
            {
                const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = nutR * k, rr = std::sqrt (dx * dx + dy * dy);
                if (rr < R + 1) { const auto q = t3p::hexNut (dx, dy, R); if (q.m.alpha > 0) { s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; } }
                if (rr < R * 1.6f) { const float ao = 1.0f - 0.45f * std::exp (-std::pow ((rr - 0.95f * R) / (0.25f * R), 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
            }
            for (Pt c : screws)
            {
                const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = 8.5f * k, rr = std::sqrt (dx * dx + dy * dy);
                if (rr < R + 1) { const auto q = t3p::phillips (dx, dy, R); s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; }
                else if (rr < R * 1.7f) { const float ao = 1.0f - 0.45f * std::exp (-std::pow ((rr - R) / (0.3f * R), 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
            }
            struct Kc { Pt c; float R; };
            for (const Kc& kc : { Kc { cIn, bodyR }, Kc { cOut, bodyR }, Kc { cAtt, sBodyR }, Kc { cRel, sBodyR }, Kc { cRat, mBodyR }, Kc { cColor, tBodyR }, Kc { cMix, tBodyR } })
            {
                const float dx = X - kc.c.x - 1.5f, dy = Y - kc.c.y - 3.0f, rr = std::sqrt (dx * dx + dy * dy);
                if (rr < kc.R * 1.5f) { const float ao = 1.0f - 0.55f * std::exp (-std::pow ((rr - kc.R) / (0.16f * kc.R), 2.0f)) - (rr < kc.R ? 0.4f : 0.0f); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
            }
            s.h = h; return s;
        };
        cached = r3d::render (iw, ih, fn);
        return cached;
    }
    // labio inferior del medidor (se dibuja ENCIMA de la aguja)
    juce::Image renderCover()
    {
        static juce::Image cached; AHM_VACIAR_AL_CERRAR (cached);
        if (cached.isValid()) return cached;
        constexpr float k = 2.0f;
        const int iw = (int) (lipR.getWidth() * k), ih = (int) (lipR.getHeight() * k);
        const float cx = (float) iw * 0.5f, cy = (float) ih * 0.5f;
        cached = r3d::render (iw, ih, [=] (float rx, float ry)
        {
            const float X = (rx + cx) / k, Y = (ry + cy) / k;
            r3d::Sample s; s.m = t3p::plastic (0.040f, 0.040f, 0.044f, 0.55f);
            const float top = Y - 2.0f;
            s.m.alpha = juce::jlimit (0.0f, 1.0f, top * k + 0.5f) * juce::jlimit (0.0f, 1.0f, (X - 2.0f) * k + 0.5f) * juce::jlimit (0.0f, 1.0f, (lipR.getWidth() - 2.0f - X) * k + 0.5f);
            float h = 8.0f * r3d::fillet (top, 4.0f);
            const float tex = 0.92f + 0.08f * r3d::vnoise (rx * 0.2f, ry * 0.2f, 31);
            s.m.r *= tex; s.m.g *= tex; s.m.b *= tex;
            s.h = h; return s;
        }, { 0, 2.5f * k, 3.5f * k, 0.45f, 0, 0 });
        return cached;
    }
    // vidrio del medidor (reflejos, ondulado, polvo y canto) por encima de la aguja
    juce::Image renderGlass()
    {
        static juce::Image cached; AHM_VACIAR_AL_CERRAR (cached);
        if (cached.isValid()) return cached;
        constexpr float k = 2.0f;
        const int iw = (int) (windowR.getWidth() * k), ih = (int) (windowR.getHeight() * k);
        juce::Image img (juce::Image::ARGB, iw, ih, true);
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
        const float Wd = windowR.getWidth(), Hd = windowR.getHeight();
        for (int y = 0; y < ih; ++y)
            for (int x = 0; x < iw; ++x)
            {
                const float X = (float) x / k, Y = (float) y / k;
                const float wave = r3d::fbm (X * 0.025f, Y * 0.07f, 51, 3);
                const float sk = X * 0.22f;
                float a = 0.0f;
                a += 0.15f * r3d::smooth ((Y + sk * 0.10f - 2.0f) / 3.0f) * r3d::smooth ((20.0f - (Y + sk * 0.10f) + 4.0f * (wave - 0.5f)) / 10.0f)
                           * r3d::smooth ((X - 12.0f) / 20.0f) * r3d::smooth ((Wd * 0.70f - X) / 40.0f);
                a += 0.040f * r3d::smooth ((X - (Wd - 40.0f)) / 6.0f) * r3d::smooth ((Wd - 22.0f - X) / 6.0f) * r3d::smooth ((Hd - 20.0f - Y) / 35.0f);
                a += 0.055f * (1.0f - r3d::smooth ((X + Y * 0.7f) / 100.0f));
                a += 0.016f * r3d::clamp01 ((r3d::fbm (X * 0.04f, Y * 0.04f, 57, 3) - 0.55f) * 4.0f);
                const float sp = r3d::hash (x / 3, y / 3, 61);
                if (sp > 0.9975f) a += 0.10f * r3d::hash (x, y, 62);
                if (Y < 1.2f) a += 0.22f;
                if (X < 1.0f || X > Wd - 1.0f) a += 0.08f;
                a *= 0.85f + 0.3f * wave;
                bd.setPixelColour (x, y, Colours::white.withAlpha (juce::jlimit (0.0f, 0.5f, a)));
            }
        cached = img;
        return cached;
    }

    // ------------------------------------------------------------------ imagenes de piezas (cache)
    std::map<juce::String, juce::Image>& cache() { static std::map<juce::String, juce::Image> c; AHM_VACIAR_AL_CERRAR ([] { c.clear(); }); return c; }
    void knobDims (int kind, float& half, float& R, float& Rc)
    {
        if (kind == 0) { half = knobHalf; R = bodyR; Rc = capR; }
        else if (kind == 1) { half = sKnobHalf; R = sBodyR; Rc = sCapR; }
        else if (kind == 3) { half = mKnobHalf; R = mBodyR; Rc = mCapR; }
        else { half = tKnobHalf; R = tBodyR; Rc = tCapR; }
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
                                { return t3p::knobBody (x, y, R, Rc, kind == 0 ? 54 : kind == 3 ? 40 : 30, 0.55f * R, -0.05f * R, -0.06f * R, kind == 3 ? 1 : 0, 7 + kind * 3); },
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
    // luz piloto: lente con brillo propio (rojo o ambar)
    void drawLed (Graphics& g, Pt c, Colour col, float on)
    {
        const float r = ledR;
        if (on > 0.01f)
            for (int i = 4; i >= 1; --i)
            {
                g.setColour (col.withAlpha (0.07f * on * (float) i / 4.0f));
                const float rr = r + 2.0f + 3.5f * (float) (5 - i);
                g.fillEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2);
            }
        const Colour base = col.withMultipliedBrightness (0.22f + 0.78f * on).withMultipliedSaturation (0.85f);
        juce::ColourGradient gr (base.brighter (0.5f * on + 0.15f), c.x - r * 0.35f, c.y - r * 0.4f, base.darker (0.6f), c.x + r * 0.6f, c.y + r * 0.7f, true);
        g.setGradientFill (gr);
        g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
        g.setColour (Colours::white.withAlpha (0.25f + 0.35f * on));
        g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.62f, r * 0.55f, r * 0.38f);
        g.setColour (Colours::black.withAlpha (0.55f));
        g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 0.8f);
    }
}

// =====================================================================================================
Look::Look()
{
    setColour (juce::PopupMenu::backgroundColourId, Colour (0xff1b1c1f));
    setColour (juce::PopupMenu::textColourId, Colour (0xffe8e6e2));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (0xff8a1c1c));
    setColour (juce::PopupMenu::headerTextColourId, Colour (0xffb0aca4));
    setColour (juce::TooltipWindow::backgroundColourId, Colour (0xff1b1c1f));
    setColour (juce::TooltipWindow::textColourId, Colour (0xffe8e6e2));
}
void Look::drawBubble (Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const Rectangle<float>& body)
{
    g.setColour (Colour (0xf01b1c1f)); g.fillRoundedRectangle (body, 4);
    g.setColour (Colour (0x80e8e6e2)); g.drawRoundedRectangle (body.reduced (0.5f), 4, 1.0f);
}

Knob::Knob (APVTS& s, const juce::String& id, int k, float a0, float a1) : kind (k)
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (a0 * deg + 2 * pi, a1 * deg + 2 * pi, true);
    setMouseDragSensitivity (kind == 0 ? 300 : kind == 3 ? 260 : 200);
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
    g.setOpacity (1.0f);
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (bodyImage (kind, juce::roundToInt (S * 2.0f)), Rectangle<float> (0, 0, S, S));
    // raya roja sobre el aro negro moleteado + marca grabada en la tapa
    const Pt top = Pt (half, half) + Pt (-0.05f * R, -0.06f * R);
    const float w = kind == 0 ? 3.2f : kind == 3 ? 2.8f : 2.2f;
    const juce::Line<float> lt (polar (top, Rc + (kind == 0 ? 2.5f : 1.5f), a), polar (top, R - (kind == 0 ? 2.0f : 1.2f), a));
    g.setColour (Colours::black.withAlpha (0.55f)); g.drawLine (lt, w + 1.6f);
    g.setColour (Colour (0xffff3b2f)); g.drawLine (lt, w);
    const juce::Line<float> lc (polar (top, Rc * 0.30f, a), polar (top, Rc * 0.86f, a));
    g.setColour (Colours::black.withAlpha (0.45f)); g.drawLine (lc, kind == 0 ? 1.6f : 1.1f);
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
    g.setColour (Colour (0xffd8d4cc));
    const float cx = (float) w * 0.5f, cy = (float) h * 0.5f + (held ? 1.0f : 0.0f), s = 5.5f;
    Path p;
    if (left) p.addTriangle (cx - s, cy, cx + s * 0.7f, cy - s, cx + s * 0.7f, cy + s);
    else p.addTriangle (cx + s, cy, cx - s * 0.7f, cy - s, cx - s * 0.7f, cy + s);
    g.fillPath (p);
}

// =====================================================================================================
Content::Content (TopFuriaProcessor& p)
    : proc (p),
      input (p.apvts, "input", 0, bigA0, bigA1), attack (p.apvts, "attack", 1, bigA0, bigA1), release (p.apvts, "release", 1, bigA0, bigA1),
      ratio (p.apvts, "ratio", 3, ratA0, ratA1), output (p.apvts, "output", 0, bigA0, bigA1),
      color (p.apvts, "color", 2, colA0, colA1), mix (p.apvts, "mix", 2, mixA0, mixA1)
{
    plate = renderPlate();
    cover = renderCover();
    glass = renderGlass();
    vblank = std::make_unique<juce::VBlankAttachment> (this, [this] { animate(); });
    for (juce::Component* c : std::initializer_list<juce::Component*> { &input, &attack, &release, &ratio, &output, &color, &mix,
                                                                          &powerSw, &detHpSw, &detBandSw, &linkSw, &audioHpSw, &brutoSw, &prevKey, &nextKey })
        addAndMakeVisible (c);
    auto lever = [this] (Toggle& t, const char* id)
    {
        t.isRight = [this, id] { return param (proc, id) > 0.5f; };
        t.onClick = [this, id] { setParam (proc, id, param (proc, id) > 0.5f ? 0.0f : 1.0f); repaint(); };
    };
    lever (powerSw, "power"); lever (detHpSw, "det_hp"); lever (detBandSw, "det_band"); lever (linkSw, "link");
    lever (audioHpSw, "audio_hp"); lever (brutoSw, "bruto");
    prevKey.left = true; nextKey.left = false;
    prevKey.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n); repaint(); };
    nextKey.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % n); repaint(); };
    input.setTooltip (U ("ENTRADA: cuánta señal entra. No hay umbral: cada relación tiene el suyo y con más entrada comprime más"));
    output.setTooltip (U ("SALIDA: volumen de salida (no cambia la compresión). 5 = sin cambio"));
    attack.setTooltip (U ("ATAQUE: 0 = 50 microsegundos (agarra todo), 10 = 30 ms (deja pasar el golpe)"));
    release.setTooltip (U ("SOLTADO: 0 = 50 ms, 10 = 3.5 s (en 10:1 OPTO suelta en dos etapas, hasta 20 s)"));
    ratio.setTooltip (U ("RELACIÓN: 1:1 solo color; 2:1 y 3:1 rodilla larguísima (suave); 4:1 y 6:1 más firmes; 10:1 OPTO; 20:1 y TOTAL limitan"));
    color.setTooltip (U ("COLOR: LIMPIO, VÁLVULA (2do armónico, más fuerte cuando comprime) o CINTA (3er armónico, crece con el nivel)"));
    mix.setTooltip (U ("MEZCLA: compresión en paralelo (seco / comprimido), sin desfase"));
    powerSw.setTooltip (U ("ENCENDIDO: a la izquierda pasa la señal sin procesar (el medidor sigue marcando)"));
    detHpSw.setTooltip (U ("DETECTOR HP 100: el compresor no escucha los graves (6 dB/oct) -> el bajo no hace bombear"));
    detBandSw.setTooltip (U ("DETECTOR BANDA 6K: escucha más los 6 kHz -> controla sibilancia y dureza"));
    linkSw.setTooltip (U ("LINK: los dos lados comprimen igual (imagen estéreo estable)"));
    audioHpSw.setTooltip (U ("AUDIO HP 62: quita subgraves del sonido (Bessel 18 dB/oct, -3 dB en 62 Hz)"));
    brutoSw.setTooltip (U ("BRUTO: compresión agresiva de 'todos los botones' (rodilla rara, más distorsión). Sirve con cualquier relación"));
    prevKey.setTooltip (U ("Preset anterior")); nextKey.setTooltip (U ("Preset siguiente"));
    lamp = proc.powered() ? 1.0f : 0.0f;
    lastT = juce::Time::getMillisecondCounterHiRes();
}

void Content::resized()
{
    auto place = [] (juce::Component& c, Pt ctr, float hb) { c.setBounds (juce::roundToInt (ctr.x - hb), juce::roundToInt (ctr.y - hb), juce::roundToInt (hb * 2), juce::roundToInt (hb * 2)); };
    place (input, cIn, knobHalf); place (output, cOut, knobHalf);
    place (attack, cAtt, sKnobHalf); place (release, cRel, sKnobHalf);
    place (ratio, cRat, mKnobHalf);
    place (color, cColor, tKnobHalf); place (mix, cMix, tKnobHalf);
    place (powerSw, nutPower, 28); place (detHpSw, nutDetHp, 28); place (detBandSw, nutDetBand, 28); place (linkSw, nutLink, 28);
    place (audioHpSw, nutAudioHp, 28); place (brutoSw, nutBruto, 28);
    prevKey.setBounds (keyPrevR.toNearestInt()); nextKey.setBounds (keyNextR.toNearestInt());
}

void Content::paint (Graphics& g)
{
    g.fillAll (Colour (0xff0b0b0c));
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (plate, Rectangle<float> (0, 0, (float) W, (float) H));
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (windowR.toNearestInt());
        if (lamp < 0.999f) { g.setColour (Colour (0xff120c05).withAlpha (0.72f * (1.0f - lamp))); g.fillRect (windowR); }
        const float a = (-swing + 2.0f * swing * needle) * deg;
        const Pt tip = polar (pivot, arcR + 13.0f, a), base = polar (pivot, 118.0f, a);
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (Colour (0xff3a2208).withAlpha (0.030f * (float) i * (0.4f + 0.6f * lamp)));
            g.drawLine ({ base.translated (2.0f, 3.5f), tip.translated (2.0f, 3.5f) }, 0.5f + 1.0f * (float) i);
        }
        Path nd;
        const Pt n (std::cos (a), std::sin (a));
        nd.startNewSubPath (base + n * 1.2f); nd.lineTo (tip + n * 0.4f); nd.lineTo (tip - n * 0.4f); nd.lineTo (base - n * 1.2f); nd.closeSubPath();
        g.setColour (Colour (0xff0d0c0b)); g.fillPath (nd);
        g.setColour (Colours::white.withAlpha (0.10f));
        g.drawLine ({ base - n * 0.6f, tip - n * 0.2f }, 0.45f);
        g.setOpacity (1.0f);
        g.drawImage (cover, lipR);
        g.setColour (Colours::black.withAlpha (0.10f)); g.fillRect (windowR.getX(), windowR.getY() + 1.2f, windowR.getWidth(), 1.6f);
        g.setOpacity (1.0f);
        g.drawImage (glass, windowR);
    }
    drawLed (g, ledPower, Colour (0xffff4a2a), lamp);
    drawLed (g, ledD1, Colour (0xffffb030), led1);
    drawLed (g, ledD3, Colour (0xffff2a1a), led3);
    g.setColour (Colour (0xffff5a3a).withAlpha (0.35f + 0.65f * lamp));
    g.setFont (sans (9.5f, true));
    g.drawFittedText (proc.getProgramName (proc.getCurrentProgram()), lcdR.reduced (8, 5).toNearestInt(), juce::Justification::centred, 2, 0.9f);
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
    int bits = proc.getCurrentProgram();
    for (const char* id : { "power", "det_hp", "det_band", "link", "audio_hp", "bruto" }) bits = bits * 2 + (param (proc, id) > 0.5f ? 1 : 0);
    if (bits != lastBits) { lastBits = bits; repaint(); }
}
void Content::animate()
{
    // aguja de bobina movil (2do orden, rapida) integrada con el tiempo real entre cuadros
    const double now = juce::Time::getMillisecondCounterHiRes();
    float dt = (float) juce::jlimit (0.0, 0.1, (now - lastT) * 0.001);
    lastT = now;
    if (dt <= 0.0002f) return;
    const bool power = proc.powered();
    const float lampPrev = lamp, l1p = led1, l3p = led3;
    lamp += ((power ? 1.0f : 0.0f) - lamp) * (1.0f - std::exp (-dt / (power ? 0.12f : 0.25f)));
    const float dist = proc.distPct.load();
    led1 += ((dist >= 1.0f ? 1.0f : 0.0f) - led1) * (1.0f - std::exp (-dt / 0.03f));
    led3 += ((dist >= 3.0f ? 1.0f : 0.0f) - led3) * (1.0f - std::exp (-dt / 0.03f));
    float tgt = grPos (proc.grDb.load());
    tgtSm += (tgt - tgtSm) * (1.0f - std::exp (-dt / 0.006f));
    tgt = tgtSm;
    const float prev = needle;
    const int sub = juce::jlimit (2, 16, (int) std::ceil (dt / 0.002f));
    for (int i = 0; i < sub; ++i)
    {
        const float h = dt / (float) sub, wn = 22.0f, z = 0.75f;
        const float acc = wn * wn * (tgt - needle) - 2.0f * z * wn * needleVel;
        needleVel += acc * h; needle += needleVel * h;
        if (needle < -0.04f) { needle = -0.04f; needleVel = 0; }
        if (needle > 1.04f) { needle = 1.04f; needleVel = 0; }
    }
    if (std::abs (prev - needle) > 0.0002f || std::abs (lamp - lampPrev) > 0.001f) repaint (windowR.toNearestInt().expanded (2));
    if (std::abs (lamp - lampPrev) > 0.002f) { repaint (lcdR.toNearestInt()); repaint (Rectangle<float> (ledPower.x - 30, ledPower.y - 30, 60, 60).toNearestInt()); }
    if (std::abs (led1 - l1p) > 0.002f || std::abs (led3 - l3p) > 0.002f) repaint (Rectangle<float> (ledD1.x - 30, ledD1.y - 30, ledD3.x - ledD1.x + 60, 60).toNearestInt());
}

TopFuriaEditor::TopFuriaEditor (TopFuriaProcessor& p) : AudioProcessorEditor (p), content (p), proc (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (content);
    content.setBounds (0, 0, W, H);
    // la ventana se agranda o achica a cualquier tamano (del 40 % al 200 %), sin deformarse; recuerda el ultimo tamano
    setResizable (true, true);
    setResizeLimits (W * 2 / 5, H * 2 / 5, W * 2, H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    double scale = (double) p.apvts.state.getProperty ("uiScale", 0.0);
    if (scale < 0.4 || scale > 2.0)
    {
        scale = 0.8;   // la primera vez: 80 %, o lo que quepa en la pantalla
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (0.4, 0.8, (d->userArea.getWidth() - 40) / (double) W);
    }
    setSize (juce::roundToInt (W * scale), juce::roundToInt (H * scale));
    ready = true;
    startTimerHz (60);
}
TopFuriaEditor::~TopFuriaEditor() { setLookAndFeel (nullptr); }
void TopFuriaEditor::resized()
{
    const float s = std::min ((float) getWidth() / (float) W, (float) getHeight() / (float) H);
    const float x = ((float) getWidth() - W * s) * 0.5f, y = ((float) getHeight() - H * s) * 0.5f;
    content.setTransform (juce::AffineTransform::scale (s).translated (x, y));
    if (ready) proc.apvts.state.setProperty ("uiScale", (double) s, nullptr);
}
