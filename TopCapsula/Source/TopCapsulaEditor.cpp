#include "TopCapsulaEditor.h"
#include "T3AParts.h"
#include <map>

namespace capui
{
using namespace juce;
static String U (const char* s) { return String::fromUTF8 (s); }
using Pt = Point<float>;

// ------------------------------------------------------------------ medidas del frente (puntos de diseno)
constexpr float W = (float) TopCapsulaEditor::W, H = (float) TopCapsulaEditor::H;
const Rectangle<float> faceR { 2, 4, 1236, 412 };
const Rectangle<float> brassR { 46, 14, 1148, 54 };
const Pt slots[] { { 22, 46 }, { 22, 374 }, { 1218, 46 }, { 1218, 374 } };
const Pt brassScrews[] { { 62, 41 }, { 1178, 41 } };
const float secX[] { 324.0f, 754.0f, 968.0f };
const Rectangle<float> srcLcd { 68, 100, 232, 36 }, descLcd { 350, 320, 378, 30 }, amtLcd { 774, 322, 92, 28 }, presetLcd { 660, 25, 290, 32 };
const Rectangle<float> crtR { 988, 98, 190, 118 }, meterR { 988, 230, 190, 9 };
const Pt cSrc { 184, 220 }, cCorr { 184, 334 }, cAmt { 861, 214 }, cSat { 922, 336 }, cProx { 1012, 292 }, cCut { 1083, 292 }, cOut { 1154, 292 };
constexpr float rSrc = 50.0f, rCorr = 21.0f, rAmt = 64.0f, rSmall = 21.0f, rSat = 18.0f;
const Rectangle<float> autoKey { 990, 360, 46, 24 };
const Pt autoLed { 1052, 372 }, leverC { 1124, 372 }, pilotC { 1174, 372 };
constexpr float nutR = 12.0f, pilotR = 8.0f, ledR = 5.0f;
constexpr float a0 = -2.3562f, a1 = 2.3562f;   // recorrido de las perillas (0 = arriba, horario)
// vitrina iluminada con los 8 microfonos de pie
const Rectangle<float> caseR { 336, 98, 412, 168 };
static Rectangle<float> micSlot (int i) { return { 342.0f + (float) i * 50.0f, 102.0f, 50.0f, 162.0f }; }
static Pt micLed (int i) { return { micSlot (i).getCentreX(), 280.0f }; }
constexpr float micFloor = 154.0f;                       // repisa de la vitrina, en unidades del espacio (desde arriba)
constexpr float shelfY = 102.0f + micFloor;              // la misma repisa en el frente
static Pt polar (Pt c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }

static Font sans (float h, bool bold = false) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }
static void textAt (Graphics& g, const String& t, float cx, float cy, const Font& f, Justification j = Justification::centred, float w = 400.0f)
{
    g.setFont (f);
    if (j == Justification::centred) g.drawText (t, Rectangle<float> (cx - w * 0.5f, cy - f.getHeight(), w, f.getHeight() * 2.0f), j, false);
    else if (j == Justification::centredLeft) g.drawText (t, Rectangle<float> (cx, cy - f.getHeight(), w, f.getHeight() * 2.0f), j, false);
    else g.drawText (t, Rectangle<float> (cx - w, cy - f.getHeight(), w, f.getHeight() * 2.0f), j, false);
}
static Font tracked (float h, bool bold, float track) { auto f = sans (h, bold); f.setExtraKerningFactor (track); return f; }
// mayusculas tambien para las vocales con tilde (no depende del idioma del sistema)
static String upper (const String& t)
{
    return t.toUpperCase().replace (U ("\xc3\xa1"), U ("\xc3\x81")).replace (U ("\xc3\xa9"), U ("\xc3\x89")).replace (U ("\xc3\xad"), U ("\xc3\x8d"))
            .replace (U ("\xc3\xb3"), U ("\xc3\x93")).replace (U ("\xc3\xba"), U ("\xc3\x9a")).replace (U ("\xc3\xb1"), U ("\xc3\x91"));
}

// ------------------------------------------------------------------ serigrafia crema sobre la pintura
static void scaleTicks (Graphics& g, Pt c, float r, int n, float len, float major, int every)
{
    for (int i = 0; i < n; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / (float) (n - 1);
        const bool big = i % every == 0;
        g.drawLine ({ polar (c, r, a), polar (c, r + (big ? major : len), a) }, big ? 1.4f : 1.0f);
    }
}
static void drawSilk (Graphics& g)
{
    const auto title = tracked (12.5f, true, 0.16f);
    textAt (g, U ("TU MICR\xc3\x93" "FONO"), 186, 86, title);
    textAt (g, U ("MICR\xc3\x93" "FONO CL\xc3\x81SICO"), 539, 86, title);
    textAt (g, "CANTIDAD", 861, 86, title);
    textAt (g, "RESPUESTA", 1083, 86, title);
    for (float x : secX) g.fillRect (x - 0.6f, 80.0f, 1.2f, 322.0f);
    // selector de tu microfono: 13 posiciones
    for (int i = 0; i < cap::numSources; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / (float) (cap::numSources - 1);
        const Pt p = polar (cSrc, rSrc + 13.0f, a);
        const float r = i == 0 ? 2.6f : 1.8f;
        g.fillEllipse (p.x - r, p.y - r, 2 * r, 2 * r);
    }
    textAt (g, "PLANO", polar (cSrc, rSrc + 27.0f, a0).x + 4, polar (cSrc, rSrc + 27.0f, a0).y + 6, sans (9.5f, true));
    // correccion
    scaleTicks (g, cCorr, rCorr + 5.0f, 11, 3.0f, 5.0f, 5);
    textAt (g, "0", polar (cCorr, rCorr + 16.0f, a0).x, polar (cCorr, rCorr + 16.0f, a0).y + 2, sans (9.0f, true));
    textAt (g, "100", polar (cCorr, rCorr + 18.0f, a1).x, polar (cCorr, rCorr + 18.0f, a1).y + 2, sans (9.0f, true));
    textAt (g, U ("CORRECCI\xc3\x93N"), cCorr.x, 378, tracked (10.5f, true, 0.1f));
    // nombres de los 8 microfonos (debajo de la vitrina, con su piloto)
    for (int i = 0; i < cap::numProfiles; ++i)
    {
        textAt (g, upper (U (cap::profileName (i))), micSlot (i).getCentreX(), 294.0f, tracked (8.6f, true, 0.02f), Justification::centred, 60.0f);
        textAt (g, U (cap::profileStyle (i)).fromFirstOccurrenceOf (" ", false, false), micSlot (i).getCentreX(), 306.0f, sans (8.4f, false), Justification::centred, 60.0f);
    }
    textAt (g, U ("QUITA EL COLOR DE TU MICR\xc3\x93" "FONO Y PONE EL DEL CL\xc3\x81SICO"), 539, 366, tracked (9.0f, true, 0.1f), Justification::centred, 420);
    textAt (g, U ("Los nombres de los modelos son marcas de sus due\xc3\xb1os; solo indican a qu\xc3\xa9 sonido se parece."), 539, 380, sans (7.6f, false), Justification::centred, 420);
    // cantidad: 0 a 200 %
    scaleTicks (g, cAmt, rAmt + 9.0f, 21, 4.0f, 8.0f, 5);
    const String lab[] { "MIN", "NORM", U ("M\xc3\x81X") };
    for (int i = 0; i < 3; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 2.0f;
        const Pt p = polar (cAmt, rAmt + 28.0f, a);
        textAt (g, lab[i], p.x, p.y + 3.0f, sans (10.5f, true));
    }
    // saturacion
    scaleTicks (g, cSat, rSat + 5.0f, 11, 3.0f, 5.0f, 5);
    textAt (g, "0", polar (cSat, rSat + 14.0f, a0).x, polar (cSat, rSat + 14.0f, a0).y + 2, sans (8.0f, true));
    textAt (g, U ("2\xc3\x97"), polar (cSat, rSat + 14.0f, a1).x, polar (cSat, rSat + 14.0f, a1).y + 2, sans (8.0f, true));
    textAt (g, U ("SATURACI\xc3\x93N"), cSat.x, 377, tracked (8.8f, true, 0.05f));
    textAt (g, "CANTIDAD", amtLcd.getCentreX(), 360, tracked (8.0f, true, 0.08f));
    // perillas chicas
    scaleTicks (g, cProx, rSmall + 5.0f, 11, 3.0f, 5.0f, 5);
    scaleTicks (g, cOut, rSmall + 5.0f, 13, 3.0f, 5.0f, 6);
    for (int i = 0; i < 4; ++i)
    {
        const float a = -1.2f + 0.8f * (float) i;
        const Pt p = polar (cCut, rSmall + 5.0f, a), q = polar (cCut, rSmall + 9.0f, a);
        g.drawLine ({ p, q }, 1.3f);
        const char* t[] { "OFF", "40", "80", "120" };
        const Pt l = polar (cCut, rSmall + 17.0f, a);
        textAt (g, t[i], l.x, l.y + 2.0f, sans (8.5f, true));
    }
    textAt (g, "-12", polar (cOut, rSmall + 17.0f, a0).x, polar (cOut, rSmall + 17.0f, a0).y + 2, sans (8.5f, true));
    textAt (g, "+12", polar (cOut, rSmall + 17.0f, a1).x, polar (cOut, rSmall + 17.0f, a1).y + 2, sans (8.5f, true));
    textAt (g, "0", polar (cOut, rSmall + 15.0f, 0.0f).x, polar (cOut, rSmall + 15.0f, 0.0f).y, sans (8.5f, true));
    textAt (g, "PROXIMIDAD", cProx.x, 334, tracked (9.5f, true, 0.06f));
    textAt (g, "CORTE", cCut.x, 334, tracked (9.5f, true, 0.06f));
    textAt (g, "SALIDA", cOut.x, 334, tracked (9.5f, true, 0.06f));
    // medidor
    const char* mt[] { "-40", "-20", "-10", "-6", "-3", "0" };
    const float mdb[] { -40, -20, -10, -6, -3, 0 };
    for (int i = 0; i < 6; ++i)
    {
        const float x = meterR.getX() + meterR.getWidth() * (mdb[i] + 42.0f) / 45.0f;
        textAt (g, mt[i], x, meterR.getBottom() + 9.0f, sans (8.0f, true));
    }
    textAt (g, "NIVELAR", autoKey.getCentreX() + 14.0f, 398, tracked (9.0f, true, 0.06f));
    textAt (g, "ENCENDIDO", (leverC.x + pilotC.x) * 0.5f, 398, tracked (9.0f, true, 0.06f));
    textAt (g, "MOD. TC-8", 1186, 408, sans (7.5f, true), Justification::centredRight, 200);
}
// grabado en la placa de laton (se rellena con pintura oscura)
static void drawBrassInk (Graphics& g)
{
    textAt (g, "AnalogHM", 86, 42, tracked (21.0f, true, 0.02f), Justification::centredLeft, 300);
    g.fillRect (198.0f, 26.0f, 1.4f, 30.0f);
    textAt (g, U ("TOP C\xc3\x81PSULA"), 212, 36, tracked (24.0f, true, 0.12f), Justification::centredLeft, 400);
    textAt (g, U ("ARMARIO DE MICR\xc3\x93" "FONOS  \xc2\xb7  8 CL\xc3\x81SICOS"), 213, 58, tracked (11.0f, true, 0.12f), Justification::centredLeft, 400);
    textAt (g, "PRESET", presetLcd.getX() - 10.0f, presetLcd.getCentreY() + 1.0f, tracked (11.0f, true, 0.12f), Justification::centredRight, 100);
    textAt (g, "Dj Pava Hm Music", 1162, 42, tracked (14.0f, true, 0.03f), Justification::centredRight, 300);
}

// ------------------------------------------------------------------ mascaras para la placa
static std::vector<float> maskOf (int w, int h, float k, const std::function<void (Graphics&)>& draw, int r)
{
    Image m (Image::SingleChannel, w, h, true);
    { Graphics g (m); g.addTransform (AffineTransform::scale (k)); g.setColour (Colours::white); draw (g); }
    std::vector<float> a ((size_t) (w * h)), t ((size_t) (w * h));
    { Image::BitmapData bd (m, Image::BitmapData::readOnly); for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) a[(size_t) (y * w + x)] = bd.getPixelColour (x, y).getFloatAlpha(); }
    for (int pass = 0; pass < (r > 0 ? 2 : 0); ++pass)
    {
        for (int y = 0; y < h; ++y) { float acc = 0; for (int x = -r; x < w + r; ++x) { if (x + r < w) acc += a[(size_t) (y * w + x + r)]; if (x - r - 1 >= 0) acc -= a[(size_t) (y * w + x - r - 1)]; if (x >= 0 && x < w) t[(size_t) (y * w + x)] = acc / (float) (2 * r + 1); } }
        for (int x = 0; x < w; ++x) { float acc = 0; for (int y = -r; y < h + r; ++y) { if (y + r < h) acc += t[(size_t) ((y + r) * w + x)]; if (y - r - 1 >= 0) acc -= t[(size_t) ((y - r - 1) * w + x)]; if (y >= 0 && y < h) a[(size_t) (y * w + x)] = acc / (float) (2 * r + 1); } }
    }
    return a;
}
static void windows (Graphics& g, float grow, bool withMeter = true)
{
    for (auto r : { srcLcd, descLcd, amtLcd, crtR }) g.fillRoundedRectangle (r.expanded (grow), 3.0f + grow);
    if (withMeter) g.fillRoundedRectangle (meterR.expanded (grow), 2.0f + grow);
}

static Image renderPlate (float k)
{
    const int iw = (int) std::ceil (W * k), ih = (int) std::ceil (H * k);
    const auto face = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (faceR, 3.0f); }, 1);
    const auto brass = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (brassR, 3.0f); }, 1);
    const auto brassInk = maskOf (iw, ih, k, [] (Graphics& g) { drawBrassInk (g); }, 0);
    const auto silk = maskOf (iw, ih, k, [] (Graphics& g) { drawSilk (g); }, 0);
    const auto holes = maskOf (iw, ih, k, [] (Graphics& g) { for (Pt c : slots) g.fillRoundedRectangle (c.x - 6.0f, c.y - 13.0f, 12.0f, 26.0f, 6.0f); }, 1);
    const auto bezel = maskOf (iw, ih, k, [] (Graphics& g) { windows (g, 6.0f); g.fillRoundedRectangle (presetLcd.expanded (4.0f), 5.0f); }, 2);
    const auto glass = maskOf (iw, ih, k, [] (Graphics& g) { windows (g, 0.0f); g.fillRoundedRectangle (presetLcd, 2.5f); }, 1);
    const auto wells = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (autoKey.expanded (4.0f), 5.0f); for (int i = 0; i < 8; ++i) { const Pt c = micLed (i); g.fillEllipse (c.x - 5.5f, c.y - 5.5f, 11.0f, 11.0f); } }, 1);
    const auto caseBezel = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (caseR.expanded (7.0f), 8.0f); }, 2);
    const auto felt = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (caseR, 4.0f); }, 2);
    const r3d::Mat silkInk = [] { auto m = r3d::srgb (0.93f, 0.88f, 0.74f, 0, 0.32f); m.f0 = 0.03f; return m; }();
    const auto rack = r3d::srgb (0.02f, 0.02f, 0.022f, 0, 0.3f);
    const float cx = (float) iw * 0.5f, cy = (float) ih * 0.5f;
    struct Kc { Pt c; float R; };
    const Kc knobsAO[] { { cSrc, rSrc }, { cCorr, rCorr }, { cAmt, rAmt }, { cProx, rSmall }, { cCut, rSmall }, { cOut, rSmall }, { cSat, rSat } };
    auto fn = [&] (float rx, float ry)
    {
        const float px = rx + cx, py = ry + cy;
        const int ix = jlimit (0, iw - 1, (int) px), iy = jlimit (0, ih - 1, (int) py);
        const size_t i = (size_t) (iy * iw + ix);
        const float X = px / k, Y = py / k;
        r3d::Sample s; s.m = rack;
        float h = 0;
        if (face[i] > 0)
        {
            // pintura en polvo azul grafito: grano fino y un leve moteado
            const float grain = r3d::hash (ix, iy, 41), cloud = r3d::fbm (X * 0.03f, Y * 0.03f, 5, 3), fine = r3d::vnoise (X * 1.7f, Y * 1.7f, 9);
            const float tone = 0.90f + 0.05f * cloud + 0.05f * (fine - 0.5f) + 0.03f * (grain - 0.5f);
            auto m = r3d::srgb (0.115f * tone, 0.135f * tone, 0.172f * tone, 0, 0.30f + 0.08f * fine); m.f0 = 0.05f;
            s.m = t3p::mixM (s.m, m, face[i]);
            h += 4.0f * face[i] + 0.10f * fine + 0.05f * grain;
        }
        if (brass[i] > 0)
        {
            // placa de laton cepillado (vetas horizontales) atornillada encima
            const float streak = r3d::vnoise (X * 0.012f, Y * 3.2f, 43), fineS = r3d::vnoise (X * 0.08f, Y * 7.0f, 47);
            const float tone = 0.84f + 0.10f * (streak - 0.5f) + 0.06f * (fineS - 0.5f) + 0.04f * r3d::fbm (X * 0.01f, Y * 0.05f, 3, 3);
            auto m = r3d::srgb (0.95f * tone, 0.78f * tone, 0.47f * tone, 1, 0.30f + 0.08f * streak);
            s.m = t3p::mixM (s.m, m, brass[i]);
            const float ex = std::min ({ X - brassR.getX(), brassR.getRight() - X, Y - brassR.getY(), brassR.getBottom() - Y });
            h += 3.0f * brass[i] * r3d::fillet (ex, 1.6f) + 0.05f * fineS;
            if (brassInk[i] > 0) { s.m = t3p::mixM (s.m, r3d::srgb (0.030f, 0.024f, 0.020f, 0, 0.25f), brassInk[i]); h -= 0.25f * brassInk[i]; }
        }
        if (silk[i] > 0) { s.m = t3p::mixM (s.m, silkInk, silk[i]); h += 0.3f * silk[i]; }
        if (holes[i] > 0) { s.m = t3p::mixM (s.m, r3d::srgb (0.006f, 0.006f, 0.007f, 0, 0.2f), holes[i]); h -= 6.0f * holes[i]; }
        if (wells[i] > 0) { s.m = t3p::mixM (s.m, t3p::plastic (0.016f, 0.016f, 0.018f, 0.35f), wells[i]); h -= 3.0f * wells[i]; }
        if (caseBezel[i] > 0)
        {
            // marco de la vitrina (plastico negro) y fondo de fieltro iluminado desde arriba
            s.m = t3p::mixM (s.m, t3p::plastic (0.026f, 0.026f, 0.029f, 0.72f), jlimit (0.0f, 1.0f, caseBezel[i] * 1.5f));
            h += 3.0f * caseBezel[i];
            if (felt[i] > 0)
            {
                const float v = jlimit (0.0f, 1.0f, (Y - caseR.getY()) / caseR.getHeight());
                const float fib = 0.9f + 0.1f * r3d::vnoise (X * 1.3f, Y * 1.3f, 71);
                auto fm = r3d::srgb (0.055f * fib, 0.060f * fib, 0.075f * fib, 0, 0.08f); fm.f0 = 0.02f;
                const float lit = 0.055f * std::exp (-v * 3.2f) + 0.012f;
                fm.er = lit * 1.0f; fm.eg = lit * 0.92f; fm.eb = lit * 0.80f;
                if (Y > shelfY)
                {
                    // repisa de acrilico negro brillante con el canto iluminado
                    fm = r3d::srgb (0.020f, 0.021f, 0.025f, 0, 0.92f); fm.f0 = 0.05f;
                    const float edge = std::exp (-std::pow ((Y - shelfY - 0.6f) / 0.7f, 2.0f));
                    fm.er = fm.eg = fm.eb = 0.05f * edge;
                }
                s.m = t3p::mixM (s.m, fm, felt[i]);
                h -= 12.0f * felt[i];
            }
        }
        if (bezel[i] > 0)
        {
            s.m = t3p::mixM (s.m, t3p::plastic (0.028f, 0.028f, 0.031f, 0.70f), jlimit (0.0f, 1.0f, bezel[i] * 1.5f));
            h += 3.0f * bezel[i];
            if (glass[i] > 0) { auto gm = r3d::srgb (0.010f, 0.010f, 0.011f, 0, 0.95f); gm.f0 = 0.06f; s.m = t3p::mixM (s.m, gm, glass[i]); h -= 6.0f * glass[i]; }
        }
        // tuerca de la palanca y tornillos
        {
            const float dx = (X - leverC.x) * k, dy = (Y - leverC.y) * k, R = nutR * k, rr = std::sqrt (dx * dx + dy * dy);
            if (rr < R + 1) { const auto q = t3p::hexNut (dx, dy, R); if (q.m.alpha > 0) { s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; } }
            if (rr < R * 1.6f) { const float ao = 1.0f - 0.45f * std::exp (-std::pow ((rr - 0.95f * R) / (0.25f * R), 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
        }
        for (Pt c : slots)
        {
            const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = 8.0f * k, rr = std::sqrt (dx * dx + dy * dy);
            if (rr < R + 1) { auto q = t3p::phillips (dx, dy, R); q.m = t3p::mixM (q.m, t3p::chrome (0.7f, 0.75f), 0.6f); s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; }
            else if (rr < R * 1.7f) { const float ao = 1.0f - 0.45f * std::exp (-std::pow ((rr - R) / (0.3f * R), 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
        }
        for (Pt c : brassScrews)
        {
            const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = 5.0f * k, rr = std::sqrt (dx * dx + dy * dy);
            if (rr < R + 1) { auto q = t3p::phillips (dx, dy, R); q.m = t3p::mixM (q.m, r3d::srgb (0.78f, 0.62f, 0.38f, 1, 0.6f), 0.8f); s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += 3.0f + q.h * q.m.alpha; }
        }
        for (const auto& kc : knobsAO)
        {
            const float dx = X - kc.c.x - 1.5f, dy = Y - kc.c.y - 3.0f, rr = std::sqrt (dx * dx + dy * dy);
            if (rr < kc.R * 1.5f) { const float ao = 1.0f - 0.55f * std::exp (-std::pow ((rr - kc.R) / (0.16f * kc.R), 2.0f)) - (rr < kc.R ? 0.4f : 0.0f); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
        }
        s.h = h; return s;
    };
    return r3d::render (iw, ih, fn);
}

// ------------------------------------------------------------------ piezas (perillas, teclas, palanca, pilotos)
static std::map<String, Image>& cache() { static std::map<String, Image> c; return c; }
static const Image& knobImage (float R0, int teeth, int px, int seed)
{
    const String key = "k" + String (R0) + "_" + String (px);
    auto& c = cache();
    if (auto it = c.find (key); it != c.end()) return it->second;
    const float half = R0 * 1.35f, sc = (float) px / (2.0f * half), R = R0 * sc, Rc = 0.60f * R;
    auto img = r3d::render (px, px, [=] (float x, float y) { return t3p::knobBody (x, y, R, Rc, teeth, 0.55f * R, -0.05f * R, -0.06f * R, 0, seed); },
                            { 0.05f * R, 0.11f * R, 0.13f * R, 0.62f, 0.05f * R, 0.5f });
    return c[key] = img;
}
// microfonos de pie (vista de frente), disenos propios de AnalogHM: cabeza con malla tejida, aro cromado,
// cuerpo cilindrico con su acabado, placa redonda de laton con el sello HM y rosca abajo.
struct MicSpec { int head; float hcy, ha, hb, hr; bool seam; float bodyTop, bodyBot, bw0, bw1; int finish, grille; };
static const MicSpec& micSpec (int i)
{
    // head: 0 ovalada, 1 capsula (lados rectos), 2 cuadrada redondeada, 3 bola
    // finish / grille: 0 niquel satinado, 1 champan, 2 negro satinado, 3 negro brillante, 4 cromo, 5 champan oscuro
    static const MicSpec m[] {
        { 0, 30, 19.0f, 24.0f, 0, true,  56, 142, 15.0f, 13.0f, 1, 1 },   // Terciopelo
        { 1, 32, 17.0f, 27.0f, 0, true,  60, 146, 13.0f, 12.0f, 0, 0 },   // Estudio
        { 1, 31, 18.0f, 24.0f, 0, false, 56, 140, 14.0f, 14.0f, 5, 5 },   // Calido
        { 0, 29, 21.0f, 22.0f, 0, true,  52, 144, 17.0f, 12.5f, 5, 1 },   // Gigante
        { 3, 44, 18.0f, 18.0f, 0, false, 62, 128, 17.0f, 17.0f, 2, 0 },   // Golpe
        { 3, 33, 15.0f, 16.0f, 0, false, 50, 150, 10.0f, 10.0f, 3, 0 },   // Seda
        { 2, 34, 19.0f, 19.0f, 6, true,  55, 140, 14.0f, 14.0f, 2, 2 },   // Brillo
        { 0, 32, 18.0f, 25.0f, 0, false, 58, 144, 14.0f, 13.0f, 4, 4 },   // Aire
    };
    return m[jlimit (0, 7, i)];
}
static r3d::Mat micFinish (int f)
{
    switch (f)
    {
        case 1:  return r3d::srgb (0.84f, 0.74f, 0.55f, 1, 0.55f);
        case 2:  { auto m = r3d::srgb (0.055f, 0.055f, 0.06f, 0, 0.52f); m.f0 = 0.05f; return m; }
        case 3:  { auto m = r3d::srgb (0.030f, 0.030f, 0.034f, 0, 0.88f); m.f0 = 0.06f; return m; }
        case 4:  return r3d::srgb (0.93f, 0.93f, 0.94f, 1, 0.90f);
        case 5:  return r3d::srgb (0.62f, 0.53f, 0.40f, 1, 0.50f);
        default: return r3d::srgb (0.74f, 0.74f, 0.72f, 1, 0.55f);
    }
}
static r3d::Sample micSample (float mx, float my, const MicSpec& sp)
{
    r3d::Sample s; s.m.alpha = 0;
    const float dy = my - sp.hcy;
    // ---- cabeza
    float inside = -1.0f, hh = 0.0f;
    if (sp.head == 0 || sp.head == 3)
    {
        const float q = (mx / sp.ha) * (mx / sp.ha) + (dy / sp.hb) * (dy / sp.hb);
        if (q < 1.0f) { inside = (1.0f - std::sqrt (q)) * std::min (sp.ha, sp.hb); hh = std::min (sp.ha, sp.hb) * std::sqrt (1.0f - q); }
    }
    else if (sp.head == 1)
    {
        const float seg = std::max (0.0f, sp.hb - sp.ha), cy = jlimit (-seg, seg, dy);
        const float d = std::sqrt (mx * mx + (dy - cy) * (dy - cy));
        if (d < sp.ha) { inside = sp.ha - d; hh = std::sqrt (std::max (0.0f, sp.ha * sp.ha - d * d)); }
    }
    else
    {
        const float qx = std::abs (mx) - (sp.ha - sp.hr), qy = std::abs (dy) - (sp.hb - sp.hr);
        const float d = sp.hr - (std::sqrt (std::max (qx, 0.0f) * std::max (qx, 0.0f) + std::max (qy, 0.0f) * std::max (qy, 0.0f)) + std::min (std::max (qx, qy), 0.0f));
        if (d > 0) { inside = d; hh = sp.ha * std::sqrt (std::max (0.0f, 1.0f - (mx / sp.ha) * (mx / sp.ha))) * r3d::fillet (d, sp.hr); }
    }
    if (inside > 0)
    {
        auto gm = micFinish (sp.grille);
        if (sp.grille == 2 || sp.grille == 3) gm = r3d::srgb (0.50f, 0.50f, 0.50f, 1, 0.45f);   // malla de los negros: niquel oscuro
        const bool rim = inside < 1.3f, band = sp.seam && std::abs (dy) < 1.4f;
        if (! rim && ! band)
        {
            // malla exterior tejida en diagonal (rombos), una segunda malla mas fina detras y la capsula al fondo
            const float pitch = 1.25f, u = (mx + dy) / pitch, v = (mx - dy) / pitch;
            const float wu = r3d::smooth ((std::abs (std::cos (u * 3.14159265f)) - 0.62f) / 0.30f);
            const float wv = r3d::smooth ((std::abs (std::cos (v * 3.14159265f)) - 0.62f) / 0.30f);
            const float over = 0.5f + 0.5f * std::sin ((u + v) * 3.14159265f);           // un hilo pasa por encima del otro
            const float wire = std::max (wu * (0.75f + 0.25f * over), wv * (1.0f - 0.25f * over));
            const float holes = 1.0f - wire;
            const float inner = 0.5f + 0.5f * std::sin (mx * 9.0f) * std::sin (dy * 9.0f);
            const float capR = std::sqrt ((mx * mx) / (0.55f * sp.ha * sp.ha) + (dy * dy) / (0.55f * sp.hb * sp.hb));
            const float ring = std::exp (-std::pow ((capR - 0.85f) / 0.08f, 2.0f));       // aro dorado de la capsula
            float br = 0.18f + 0.22f * inner;
            br *= 0.55f + 0.45f * r3d::clamp01 (capR);
            r3d::Mat back = r3d::srgb (0.10f * br * 4.0f, 0.10f * br * 4.0f, 0.11f * br * 4.0f, 0, 0.3f);
            back = t3p::mixM (back, r3d::srgb (0.70f, 0.55f, 0.28f, 1, 0.5f), 0.35f * ring);
            gm = t3p::mixM (gm, back, 0.85f * holes);
            hh += 0.35f * wire - 0.30f * holes;
            gm.gloss = gm.gloss * (0.7f + 0.3f * wire);
        }
        else if (band) { gm = micFinish (sp.finish == 2 || sp.finish == 3 ? 0 : sp.finish); hh += 0.6f + 0.25f * (1.0f - std::abs (dy) / 1.4f); }
        // sombra donde la cabeza toca el aro
        const float toRing = sp.bodyTop - my;
        if (toRing < 4.0f && toRing > -1.0f) { const float ao = 0.55f + 0.45f * r3d::clamp01 (toRing / 4.0f); gm.r *= ao; gm.g *= ao; gm.b *= ao; }
        s.m = gm; s.m.alpha = r3d::clamp01 (inside * 2.0f); s.h = hh; return s;
    }
    // ---- aro bajo la cabeza
    const float bt = sp.bodyTop, ringH = 2.6f;
    if (my >= bt - 1.0f && my < bt + ringH)
    {
        const float w = sp.bw0 + 1.4f;
        if (std::abs (mx) < w) { s.m = micFinish (4); s.m.alpha = r3d::clamp01 ((w - std::abs (mx)) * 2.0f); s.h = w * std::sqrt (std::max (0.0f, 1.0f - (mx / w) * (mx / w))) + 1.0f; return s; }
        return s;
    }
    // ---- cuerpo
    if (my >= bt + ringH && my < sp.bodyBot)
    {
        const float t = (my - bt - ringH) / (sp.bodyBot - bt - ringH), w = sp.bw0 + (sp.bw1 - sp.bw0) * t;
        if (std::abs (mx) >= w + 0.5f) return s;
        auto m = micFinish (sp.finish);
        if (m.metal > 0.5f)   // cepillado vertical fino
        {
            const float br = 0.94f + 0.06f * r3d::vnoise (mx * 3.0f, my * 0.08f, 13);
            m.r *= br; m.g *= br; m.b *= br;
        }
        float h = w * std::sqrt (std::max (0.0f, 1.0f - (mx / w) * (mx / w)));
        { const float ao = 0.62f + 0.38f * r3d::clamp01 ((my - bt - ringH) / 5.0f); m.r *= ao; m.g *= ao; m.b *= ao; }
        // reflejos de estudio en el cilindro: una franja ancha a la izquierda, una fina a la derecha y el centro mas oscuro
        {
            const float u = mx / w;
            const float stripe = 0.85f * std::exp (-std::pow ((u + 0.48f) / 0.13f, 2.0f)) + 0.45f * std::exp (-std::pow ((u - 0.66f) / 0.07f, 2.0f));
            const float core = 0.30f * std::exp (-std::pow ((u - 0.12f) / 0.28f, 2.0f));
            const float lum = m.metal > 0.5f ? 0.22f : 0.07f;
            m.er += lum * stripe * (m.metal > 0.5f ? m.r * 2.2f : 1.0f); m.eg += lum * stripe * (m.metal > 0.5f ? m.g * 2.2f : 1.0f); m.eb += lum * stripe * (m.metal > 0.5f ? m.b * 2.2f : 1.0f);
            m.r *= 1.0f - core; m.g *= 1.0f - core; m.b *= 1.0f - core;
        }
        // placa redonda de laton con el sello HM
        const float by = bt + ringH + 13.0f, bx = mx, bd = std::sqrt (bx * bx + (my - by) * (my - by));
        if (bd < 4.0f)
        {
            auto b = r3d::srgb (0.86f, 0.70f, 0.42f, 1, 0.62f);
            if (bd > 3.2f) b = r3d::srgb (0.10f, 0.09f, 0.08f, 0, 0.5f);
            else if (std::abs (my - by) < 1.1f && std::abs (bx) < 2.2f) b = r3d::srgb (0.12f, 0.10f, 0.07f, 0, 0.4f);   // linea grabada
            m = t3p::mixM (m, b, r3d::clamp01 ((4.0f - bd) * 2.0f));
            h += 0.5f * r3d::fillet (4.0f - bd, 1.0f);
        }
        s.m = m; s.m.alpha = r3d::clamp01 ((w - std::abs (mx)) * 2.0f + 0.5f); s.h = h; return s;
    }
    // ---- rosca y tapa de abajo
    const float b0 = sp.bodyBot;
    if (my >= b0 && my < b0 + 9.0f)
    {
        const float w = (my < b0 + 2.5f ? sp.bw1 + 0.8f : sp.bw1 * 0.72f);
        if (std::abs (mx) >= w + 0.5f) return s;
        auto m = micFinish (4);
        if (my >= b0 + 2.5f) { const float th = 0.5f + 0.5f * std::sin ((my - b0) * 4.2f); m.r *= 0.6f + 0.4f * th; m.g *= 0.6f + 0.4f * th; m.b *= 0.6f + 0.4f * th; }
        s.m = m; s.m.alpha = r3d::clamp01 ((w - std::abs (mx)) * 2.0f + 0.5f); s.h = w * std::sqrt (std::max (0.0f, 1.0f - (mx / w) * (mx / w))); return s;
    }
    return s;
}
static const Image& micImage (int i, int pw, int ph)
{
    const String key = "m" + String (i) + "_" + String (pw) + "x" + String (ph);
    auto& c = cache();
    if (auto it = c.find (key); it != c.end()) return it->second;
    const auto& sp = micSpec (i);
    const int W2 = pw * 2, H2 = ph * 2;
    const float sc = (float) H2 / 162.0f;                    // pixeles por unidad (el espacio es de 50 x 162)
    const float lift = micFloor - 4.0f - (sp.bodyBot + 9.0f);  // todos de pie sobre la misma repisa
    auto big = r3d::render (W2, H2, [&sp, sc, H2, lift] (float x, float y)
    {
        const float mx = x / sc, my = (y + (float) H2 * 0.5f) / sc - 4.0f - lift;
        return micSample (mx, my, sp);
    }, { 2.0f * sc, 3.0f * sc, 5.0f * sc, 0.55f, 0, 0 });
    return c[key] = big.rescaled (pw, ph, Graphics::highResamplingQuality);
}

// tecla de tapa crema (se ilumina ambar cuando esta elegida)
static r3d::Sample creamKey (float x, float y, float hw, float hh, bool lit)
{
    r3d::Sample s;
    const float rr = 5.0f * hh / 19.0f, qx = std::abs (x) - (hw - rr), qy = std::abs (y) - (hh - rr);
    const float d = rr - (std::sqrt (std::max (qx, 0.0f) * std::max (qx, 0.0f) + std::max (qy, 0.0f) * std::max (qy, 0.0f)) + std::min (std::max (qx, qy), 0.0f));
    s.m = t3p::plastic (0.90f, 0.85f, 0.71f, 0.62f);
    s.m.alpha = r3d::clamp01 (d + 0.5f);
    const float u = x / hw, v = y / hh;
    if (lit)
    {
        const float glow = 1.0f - 0.35f * (u * u + v * v);
        s.m.r = r3d::lin (0.98f); s.m.g = r3d::lin (0.80f); s.m.b = r3d::lin (0.48f);
        s.m.er = 1.05f * glow; s.m.eg = 0.55f * glow; s.m.eb = 0.12f * glow;
    }
    const float tex = 0.97f + 0.03f * r3d::vnoise (x * 0.4f, y * 0.4f, 31);
    s.m.r *= tex; s.m.g *= tex; s.m.b *= tex;
    s.h = (lit ? 4.0f : 7.0f) * hh / 19.0f * r3d::fillet (d, 3.0f * hh / 19.0f) + 0.6f * (1.0f - 0.5f * (u * u + v * v));
    return s;
}
static const Image& keyImage (int w, int h, bool lit)
{
    const String key = "c" + String (w) + "x" + String (h) + (lit ? "on" : "off");
    auto& c = cache();
    if (auto it = c.find (key); it != c.end()) return it->second;
    const float hw = (float) w * 0.5f - 3.0f * (float) h / 44.0f, hh = (float) h * 0.5f - 3.0f * (float) h / 44.0f;
    auto img = r3d::render (w, h, [=] (float x, float y) { return creamKey (x, y, hw, hh, lit); },
                            { 0, (lit ? 1.0f : 2.5f) * (float) h / 44.0f, 3.0f * (float) h / 44.0f, 0.55f, 2.0f * (float) h / 44.0f, 0.45f });
    return c[key] = img;
}
static const Image& blackKeyImage (int w, int h, bool pressed)
{
    const String key = "b" + String (w) + "x" + String (h) + (pressed ? "d" : "u");
    auto& c = cache();
    if (auto it = c.find (key); it != c.end()) return it->second;
    auto img = r3d::render (w, h, [=] (float x, float y) { return t3p::squareKey (x, y, (float) w * 0.5f - 3.0f, (float) h * 0.5f - 3.0f, pressed); },
                            { 0, pressed ? 1.0f : 2.5f, 3.0f, 0.55f, 2.0f, 0.45f });
    return c[key] = img;
}
static const Image& leverImage (bool on, int px)
{
    const String key = String (on ? "Lon" : "Loff") + String (px);
    auto& c = cache();
    if (auto it = c.find (key); it != c.end()) return it->second;
    const float sc = (float) px / 56.0f, R = nutR * sc;
    auto img = r3d::render (px, px, [=] (float x, float y) { return t3p::batLever (x, y, R, on ? 1.0f : -1.0f); }, { 0.10f * R * (on ? 1.0f : -1.0f), 0.30f * R, 0.20f * R, 0.55f, 0, 0 });
    return c[key] = img;
}
static const Image& pilotImage (bool on, int px, float R0)
{
    const String key = String (on ? "Pon" : "Poff") + String (px) + "_" + String (R0);
    auto& c = cache();
    if (auto it = c.find (key); it != c.end()) return it->second;
    const float R = R0 * (float) px / (R0 * 3.0f);
    auto img = r3d::render (px, px, [=] (float x, float y) { return t3p::pilot (x, y, R, on); }, { 0, 0.15f * R, 0.25f * R, 0.5f, 0, 0 });
    return c[key] = img;
}

// ------------------------------------------------------------------ controles invisibles (solo raton)
struct NoDraw : LookAndFeel_V4 { void drawRotarySlider (Graphics&, int, int, int, int, float, float, float, Slider&) override {} };
struct Zone : Component, SettableTooltipClient
{
    std::function<void()> onClick;
    Zone() { setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseUp (const MouseEvent& e) override { if (onClick && getLocalBounds().contains (e.getPosition())) onClick(); }
};

//==============================================================================
class Panel : public Component
{
public:
    TopCapsulaProcessor& proc;
    NoDraw nodraw;
    struct K { const char* id; Pt c; float R; int teeth; Slider s; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att; };
    std::array<K, 7> knobs;
    std::array<Zone, 8> btn;
    Zone srcZone, autoZone, powerZone, presetPrev, presetNext, presetZone;
    float meterDb = -90.0f;
    cap::Settings shown; bool shownValid = false;
    std::array<float, 160> curve {};

    explicit Panel (TopCapsulaProcessor& p) : proc (p)
    {
        const char* ids[] { "src", "corr", "amt", "prox", "cut", "out", "sat" };
        const Pt cs[] { cSrc, cCorr, cAmt, cProx, cCut, cOut, cSat };
        const float rs[] { rSrc, rCorr, rAmt, rSmall, rSmall, rSmall, rSat };
        const int teeth[] { 40, 28, 48, 28, 28, 28, 26 };
        const char* tips[] { "Tu micr\xc3\xb3" "fono: el modelo con el que grabaste. Top C\xc3\xa1psula le quita su color antes de poner el del micr\xc3\xb3" "fono cl\xc3\xa1sico. Tambi\xc3\xa9n puedes hacer clic en la pantalla de arriba para elegirlo de una lista.",
                             "Correcci\xc3\xb3n: cu\xc3\xa1nto se quita del color de tu micr\xc3\xb3" "fono (100 % = todo).",
                             "Cantidad: cu\xc3\xa1nto color del micr\xc3\xb3" "fono cl\xc3\xa1sico se pone. MIN = poco, NORM = como el original, M\xc3\x81X = exagerado. Doble clic = NORM.",
                             "Proximidad: graves de cuando cantas cerca del micr\xc3\xb3" "fono (hasta +6 dB).",
                             "Corte de graves: el filtro del micr\xc3\xb3" "fono (apagado, 40, 80 o 120 Hz).",
                             "Salida: volumen final (-12 a +12 dB).",
                             "Saturaci\xc3\xb3n: el peque\xc3\xb1o calor de la electr\xc3\xb3nica de cada micr\xc3\xb3" "fono (v\xc3\xa1lvula, transistor o transformador). Centro = como es el micr\xc3\xb3" "fono, 0 = nada (igual que la referencia), 2\xc3\x97 = el doble. Se nota m\xc3\xa1s cuando cantas fuerte." };
        for (size_t i = 0; i < knobs.size(); ++i)
        {
            auto& k = knobs[i];
            k.id = ids[i]; k.c = cs[i]; k.R = rs[i]; k.teeth = teeth[i];
            k.s.setLookAndFeel (&nodraw);
            k.s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
            k.s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
            k.s.setRotaryParameters (a0 + MathConstants<float>::twoPi, a1 + MathConstants<float>::twoPi, true);
            k.s.setVelocityModeParameters (0.25, 1, 0.0, true, ModifierKeys::shiftModifier);
            k.s.setTooltip (U (tips[i]));
            if (juce::String (k.id) == "cut") k.s.setMouseDragSensitivity (120);
            if (juce::String (k.id) == "src") k.s.setMouseDragSensitivity (400);
            k.att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (p.apvts, k.id, k.s);
            if (auto* q = p.apvts.getParameter (k.id)) k.s.setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue()));
            k.s.onValueChange = [this] { repaint(); };
            addAndMakeVisible (k.s);
        }
        for (int i = 0; i < 8; ++i)
        {
            btn[(size_t) i].setTooltip (U (cap::profileName (i)) + " (" + U (cap::profileStyle (i)) + "): " + U (cap::profileText (i))
                                        + U (". Los nombres de los modelos son marcas de sus due\xc3\xb1os y solo indican a qu\xc3\xa9 sonido se parece."));
            btn[(size_t) i].onClick = [this, i] { setParam ("mic", (float) i); };
            addAndMakeVisible (btn[(size_t) i]);
        }
        srcZone.setTooltip (U ("Clic: elige tu micr\xc3\xb3" "fono de la lista."));
        srcZone.onClick = [this] { sourceMenu(); };
        autoZone.setTooltip (U ("Nivelar: mantiene el mismo volumen al cambiar de micr\xc3\xb3" "fono o de cantidad, para comparar con justicia."));
        autoZone.onClick = [this] { toggle ("auto"); };
        powerZone.setTooltip (U ("Encendido: apagado deja pasar el sonido original (para comparar)."));
        powerZone.onClick = [this] { toggle ("power"); };
        presetPrev.onClick = [this] { stepPreset (-1); };
        presetNext.onClick = [this] { stepPreset (1); };
        presetZone.onClick = [this] { presetMenu(); };
        presetZone.setTooltip ("Presets");
        for (Component* c : { (Component*) &srcZone, (Component*) &autoZone, (Component*) &powerZone, (Component*) &presetPrev, (Component*) &presetNext, (Component*) &presetZone })
            addAndMakeVisible (c);
        setSize ((int) W, (int) H);
    }
    ~Panel() override { for (auto& k : knobs) k.s.setLookAndFeel (nullptr); }

    float param (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void setParam (const char* id, float v)
    {
        auto* q = proc.apvts.getParameter (id);
        q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture();
        repaint();
    }
    void toggle (const char* id) { setParam (id, param (id) > 0.5f ? 0.0f : 1.0f); }
    void stepPreset (int d) { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + d + n) % n); repaint(); }
    void presetMenu()
    {
        PopupMenu m;
        for (int i = 0; i < proc.getNumPrograms(); ++i) m.addItem (i + 1, proc.getProgramName (i), true, i == proc.getCurrentProgram());
        Component::SafePointer<Panel> sp (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (&presetZone), [sp] (int r) { if (sp != nullptr && r > 0) { sp->proc.setCurrentProgram (r - 1); sp->repaint(); } });
    }
    void sourceMenu()
    {
        PopupMenu m;
        const int cur = (int) param ("src");
        for (int i = 0; i < cap::numSources; ++i) m.addItem (i + 1, U (cap::sourceName (i)), true, i == cur);
        Component::SafePointer<Panel> sp (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (&srcZone), [sp] (int r) { if (sp != nullptr && r > 0) sp->setParam ("src", (float) (r - 1)); });
    }

    void resized() override
    {
        for (auto& k : knobs) k.s.setBounds (Rectangle<float> (k.c.x - k.R - 6, k.c.y - k.R - 6, 2 * k.R + 12, 2 * k.R + 12).toNearestInt());
        for (int i = 0; i < 8; ++i) btn[(size_t) i].setBounds (micSlot (i).toNearestInt());
        srcZone.setBounds (srcLcd.toNearestInt());
        autoZone.setBounds (autoKey.expanded (3).toNearestInt());
        powerZone.setBounds (Rectangle<float> (leverC.x - 30, leverC.y - 18, 76, 36).toNearestInt());
        presetPrev.setBounds (Rectangle<float> (presetLcd.getX(), presetLcd.getY(), 26, presetLcd.getHeight()).toNearestInt());
        presetNext.setBounds (Rectangle<float> (presetLcd.getRight() - 26, presetLcd.getY(), 26, presetLcd.getHeight()).toNearestInt());
        presetZone.setBounds (presetLcd.reduced (28, 0).toNearestInt());
    }

    void tick()
    {
        const float lv = proc.outLevel.load();
        meterDb = lv > meterDb ? lv : meterDb + (lv - meterDb) * 0.25f;
        repaint();
    }

    // ----------------------------------------------------------------------------------------- dibujo
    Image plate; float plateK = 0.0f;
    void paint (Graphics& g) override
    {
        const float phys = g.getInternalContext().getPhysicalPixelScaleFactor();
        const float k = phys > 1.6f ? 2.5f : phys > 1.15f ? 2.0f : 1.5f;     // la placa se calcula con mas detalle que la pantalla (letras grabadas nitidas)
        if (plate.isNull() || plateK != k) { plate = renderPlate (k); plateK = k; }
        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.fillAll (Colour (0xff050506));
        g.drawImageTransformed (plate, AffineTransform::scale (1.0f / k));
        const float kp = std::max (1.0f, phys);
        drawKnobs (g, kp);
        drawKeys (g, kp);
        drawLcds (g);
        drawCrt (g);
        drawMeter (g);
    }
    void drawKnobs (Graphics& g, float kp)
    {
        for (auto& kn : knobs)
        {
            const float half = kn.R * 1.35f;
            const int px = (int) std::ceil (2.0f * half * kp);
            const auto& img = knobImage (kn.R, kn.teeth, px, kn.teeth);
            g.setOpacity (1.0f);
            g.drawImageTransformed (img, AffineTransform::scale ((2.0f * half) / (float) px).translated (kn.c.x - half, kn.c.y - half));
            // linea grabada en la tapa de aluminio
            const double pos = kn.s.valueToProportionOfLength (kn.s.getValue());
            const float a = a0 + (a1 - a0) * (float) pos;
            const Pt cc (kn.c.x - 0.05f * kn.R, kn.c.y - 0.06f * kn.R);
            const float Rc = 0.60f * kn.R;
            const Pt p0 = polar (cc, Rc * 0.18f, a), p1 = polar (cc, Rc * 0.90f, a);
            g.setColour (Colours::white.withAlpha (0.35f)); g.drawLine ({ p0.translated (0.6f, 0.8f), p1.translated (0.6f, 0.8f) }, kn.R > 40 ? 2.6f : 1.8f);
            g.setColour (Colour (0xff141416)); g.drawLine ({ p0, p1 }, kn.R > 40 ? 2.6f : 1.8f);
            // marca crema en el moleteado
            const Pt m0 = polar (kn.c, kn.R * 0.80f, a), m1 = polar (kn.c, kn.R * 0.97f, a);
            g.setColour (Colour (0xffeee3c6)); g.drawLine ({ m0, m1 }, kn.R > 40 ? 3.0f : 2.0f);
        }
    }
    void drawKeys (Graphics& g, float kp)
    {
        const int mic = (int) param ("mic");
        const bool pwr = param ("power") > 0.5f;
        g.saveState();
        g.reduceClipRegion (caseR.toNearestInt());
        // foco calido desde arriba sobre el microfono elegido
        if (pwr)
        {
            const auto r = micSlot (mic);
            ColourGradient cone (Colour (0xffffd9a0).withAlpha (0.30f), r.getCentreX(), caseR.getY(), Colour (0xffffd9a0).withAlpha (0.0f), r.getCentreX(), caseR.getBottom() + 10.0f, false);
            Path beam;
            beam.startNewSubPath (r.getCentreX() - 10.0f, caseR.getY()); beam.lineTo (r.getCentreX() + 10.0f, caseR.getY());
            beam.lineTo (r.getCentreX() + 34.0f, caseR.getBottom()); beam.lineTo (r.getCentreX() - 34.0f, caseR.getBottom()); beam.closeSubPath();
            g.setGradientFill (cone); g.fillPath (beam);
            g.setGradientFill (ColourGradient (Colour (0xffffc878).withAlpha (0.28f), r.getCentreX(), caseR.getBottom() - 4.0f, Colour (0xffffc878).withAlpha (0.0f), r.getCentreX() + 36.0f, caseR.getBottom() - 4.0f, true));
            g.fillEllipse (r.getCentreX() - 36.0f, caseR.getBottom() - 12.0f, 72.0f, 16.0f);
        }
        for (int i = 0; i < 8; ++i)
        {
            const auto r = micSlot (i);
            const int w = (int) std::ceil (r.getWidth() * kp), h = (int) std::ceil (r.getHeight() * kp);
            const auto& img = micImage (i, w, h);
            const auto place = AffineTransform::scale (r.getWidth() / (float) w, r.getHeight() / (float) h).translated (r.getX(), r.getY());
            // reflejo en la repisa brillante (invertido y desvanecido)
            {
                g.saveState();
                g.reduceClipRegion (Rectangle<float> (r.getX(), shelfY, r.getWidth(), caseR.getBottom() - shelfY).toNearestInt());
                g.setOpacity (0.22f);
                g.drawImageTransformed (img, place.followedBy (AffineTransform::scale (1.0f, -1.0f, 0.0f, shelfY)));
                g.restoreState();
            }
            // sombra de contacto sobre la repisa
            g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.55f), r.getCentreX(), shelfY, Colours::black.withAlpha (0.0f), r.getCentreX() + 20.0f, shelfY, true));
            g.fillEllipse (r.getCentreX() - 20.0f, shelfY - 3.0f, 40.0f, 6.0f);
            g.setOpacity (1.0f);
            g.drawImageTransformed (img, place);
        }
        // el reflejo se pierde hacia el frente de la repisa
        g.setGradientFill (ColourGradient (Colour (0xff050507).withAlpha (0.0f), 0.0f, shelfY + 1.0f, Colour (0xff050507).withAlpha (0.9f), 0.0f, caseR.getBottom(), false));
        g.fillRect (caseR.getX(), shelfY + 1.0f, caseR.getWidth(), caseR.getBottom() - shelfY - 1.0f);
        // penumbra de la vitrina: todo un poco oscuro menos el circulo de luz del elegido
        {
            const auto r = micSlot (mic);
            const float cx = r.getCentreX(), cy = r.getCentreY();
            g.saveState();
            g.addTransform (AffineTransform::scale (1.0f, 2.3f, cx, cy));
            ColourGradient vg (Colours::black.withAlpha (pwr ? 0.0f : 0.5f), cx, cy, Colours::black.withAlpha (pwr ? 0.42f : 0.55f), cx + 58.0f, cy, true);
            vg.addColour (0.55, Colours::black.withAlpha (pwr ? 0.05f : 0.5f));
            g.setGradientFill (vg);
            g.fillRect (caseR.getX() - 20.0f, cy - 60.0f, caseR.getWidth() + 40.0f, 120.0f);
            g.restoreState();
            if (pwr)
            {
                g.setGradientFill (ColourGradient (Colour (0xffffe2b0).withAlpha (0.16f), cx, r.getY(), Colour (0xffffe2b0).withAlpha (0.0f), cx, r.getY() + 70.0f, false));
                g.fillEllipse (cx - 26.0f, r.getY() - 6.0f, 52.0f, 80.0f);
            }
        }
        // reflejo del vidrio de la vitrina
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.10f), caseR.getX(), caseR.getY(), Colours::transparentWhite, caseR.getX() + caseR.getWidth() * 0.35f, caseR.getBottom(), false));
        Path refl; refl.addRectangle (caseR.getX(), caseR.getY(), caseR.getWidth() * 0.55f, caseR.getHeight());
        g.fillPath (refl);
        g.setColour (Colours::white.withAlpha (0.05f)); g.fillRect (caseR.getX(), caseR.getY(), caseR.getWidth(), 1.5f);
        g.restoreState();
        for (int i = 0; i < 8; ++i) drawPilot (g, micLed (i), 3.6f, pwr && i == mic, kp, Colour (0xffffb030));
        const bool autoOn = param ("auto") > 0.5f;
        {
            const int w = (int) std::ceil (autoKey.getWidth() * kp), h = (int) std::ceil (autoKey.getHeight() * kp);
            g.setOpacity (1.0f);
            g.drawImageTransformed (blackKeyImage (w, h, autoOn), AffineTransform::scale (autoKey.getWidth() / (float) w, autoKey.getHeight() / (float) h).translated (autoKey.getX(), autoKey.getY()));
            drawPilot (g, autoLed, ledR, autoOn, kp, Colour (0xffffb030));
        }
        const bool on = param ("power") > 0.5f;
        {
            const float sz = 56.0f; const int px = (int) std::ceil (sz * kp);
            g.setOpacity (1.0f);
            g.drawImageTransformed (leverImage (on, px), AffineTransform::scale (sz / (float) px).translated (leverC.x - sz * 0.5f, leverC.y - sz * 0.5f));
            drawPilot (g, pilotC, pilotR, on, kp, Colour (0xffff4a2a));
        }
    }
    void drawPilot (Graphics& g, Pt c, float R, bool on, float kp, Colour col)
    {
        const float sz = R * 3.0f; const int px = (int) std::ceil (sz * kp);
        if (on)
            for (int i = 4; i >= 1; --i)
            {
                g.setColour (col.withAlpha (0.06f * (float) i / 4.0f));
                const float rr = R + 2.0f + 3.0f * (float) (5 - i);
                g.fillEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2);
            }
        g.setOpacity (1.0f);
        g.drawImageTransformed (pilotImage (on, px, R), AffineTransform::scale (sz / (float) px).translated (c.x - sz * 0.5f, c.y - sz * 0.5f));
    }
    // pantallas ambar retroiluminadas
    void lcd (Graphics& g, Rectangle<float> r, const String& text, float size, Justification j = Justification::centred)
    {
        const bool on = param ("power") > 0.5f;
        ColourGradient bg (Colour (on ? 0xff3a2108 : 0xff120c06), r.getCentreX(), r.getCentreY(), Colour (on ? 0xff1a0f04 : 0xff0a0703), r.getX(), r.getY(), true);
        g.setGradientFill (bg); g.fillRoundedRectangle (r, 2.5f);
        g.setColour (Colours::black.withAlpha (0.18f));
        for (float y = r.getY() + 1.5f; y < r.getBottom(); y += 2.0f) g.fillRect (r.getX(), y, r.getWidth(), 0.6f);
        if (on)
        {
            g.setFont (tracked (size, true, 0.05f));
            const auto tr = r.reduced (8.0f, 0.0f);
            g.setColour (Colour (0xffffa63a).withAlpha (0.35f));
            for (float d : { -0.8f, 0.8f }) g.drawFittedText (text, tr.translated (d, 0).toNearestInt(), j, 1, 0.8f);
            g.setColour (Colour (0xffffc46b)); g.drawFittedText (text, tr.toNearestInt(), j, 1, 0.8f);
        }
        // reflejo del vidrio
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.10f), r.getX(), r.getY(), Colours::transparentWhite, r.getX(), r.getCentreY(), false));
        g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.5f), 2.5f);
    }
    void drawLcds (Graphics& g)
    {
        const auto s = proc.settings();
        lcd (g, srcLcd, upper (U (cap::sourceName (s.src))), 14.0f);
        lcd (g, descLcd, U (cap::profileText (s.mic)) + "  (" + U (cap::profileStyle (s.mic)) + ")", 12.5f);
        const int am = roundToInt (s.amt);
        lcd (g, amtLcd, am == 0 ? String ("MIN") : am == 100 ? String ("NORM") : am == 200 ? U ("M\xc3\x81X") : String (am) + " %", 15.0f);
        lcd (g, presetLcd, proc.getProgramName (proc.getCurrentProgram()), 13.0f);
        g.setColour (Colour (0xffffc46b).withAlpha (param ("power") > 0.5f ? 0.8f : 0.2f));
        Path l, r;
        const float cy = presetLcd.getCentreY();
        l.addTriangle (presetLcd.getX() + 9, cy, presetLcd.getX() + 17, cy - 6, presetLcd.getX() + 17, cy + 6);
        r.addTriangle (presetLcd.getRight() - 9, cy, presetLcd.getRight() - 17, cy - 6, presetLcd.getRight() - 17, cy + 6);
        g.fillPath (l); g.fillPath (r);
    }
    // pantalla de fosforo verde: la curva que se le aplica al sonido (de 20 Hz a 20 kHz, +-12 dB)
    void drawCrt (Graphics& g)
    {
        const auto r = crtR;
        const bool on = param ("power") > 0.5f;
        ColourGradient bg (Colour (on ? 0xff0b2414 : 0xff050a07), r.getCentreX(), r.getCentreY(), Colour (0xff020604), r.getX(), r.getY(), true);
        g.setGradientFill (bg); g.fillRoundedRectangle (r, 4.0f);
        const auto in = r.reduced (8.0f, 8.0f);
        auto xOf = [&] (float f) { return in.getX() + in.getWidth() * std::log (f / 20.0f) / std::log (1000.0f); };
        auto yOf = [&] (float db) { return in.getCentreY() - jlimit (-12.0f, 12.0f, db) / 12.0f * (in.getHeight() * 0.5f); };
        const Colour ph (0xff5dff8a);
        g.setColour (ph.withAlpha (on ? 0.10f : 0.04f));
        for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f }) g.drawVerticalLine ((int) xOf (f), in.getY(), in.getBottom());
        for (float d : { -6.0f, 6.0f }) g.drawHorizontalLine ((int) yOf (d), in.getX(), in.getRight());
        g.setColour (ph.withAlpha (on ? 0.22f : 0.06f)); g.drawHorizontalLine ((int) yOf (0), in.getX(), in.getRight());
        g.setFont (sans (8.0f, true)); g.setColour (ph.withAlpha (on ? 0.45f : 0.1f));
        g.drawText ("100", Rectangle<float> (xOf (100) - 12, in.getBottom() - 9, 24, 9), Justification::centred);
        g.drawText ("1k", Rectangle<float> (xOf (1000) - 12, in.getBottom() - 9, 24, 9), Justification::centred);
        g.drawText ("10k", Rectangle<float> (xOf (10000) - 12, in.getBottom() - 9, 24, 9), Justification::centred);
        g.drawText ("+12", Rectangle<float> (in.getX(), in.getY() - 1, 24, 9), Justification::left);
        g.drawText ("-12", Rectangle<float> (in.getX(), in.getBottom() - 18, 24, 9), Justification::left);
        if (on)
        {
            const auto s = proc.settings();
            if (! shownValid || s != shown)
            {
                shown = s; shownValid = true;
                for (size_t i = 0; i < curve.size(); ++i)
                    curve[i] = cap::totalDb (s, 20.0f * std::pow (1000.0f, (float) i / (float) (curve.size() - 1)));
            }
            Path p;
            for (size_t i = 0; i < curve.size(); ++i)
            {
                const float x = in.getX() + in.getWidth() * (float) i / (float) (curve.size() - 1), y = yOf (curve[i]);
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            g.setColour (ph.withAlpha (0.10f)); g.strokePath (p, PathStrokeType (7.0f, PathStrokeType::curved, PathStrokeType::rounded));
            g.setColour (ph.withAlpha (0.25f)); g.strokePath (p, PathStrokeType (3.5f, PathStrokeType::curved, PathStrokeType::rounded));
            g.setColour (ph.interpolatedWith (Colours::white, 0.35f)); g.strokePath (p, PathStrokeType (1.4f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        g.setColour (Colours::black.withAlpha (0.25f));
        for (float y = r.getY() + 1.0f; y < r.getBottom(); y += 2.0f) g.fillRect (r.getX(), y, r.getWidth(), 0.7f);
        g.setGradientFill (ColourGradient (Colours::transparentBlack, r.getCentreX(), r.getCentreY(), Colours::black.withAlpha (0.55f), r.getX(), r.getY(), true));
        g.fillRoundedRectangle (r, 4.0f);
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.09f), r.getX(), r.getY(), Colours::transparentWhite, r.getX() + r.getWidth() * 0.4f, r.getY() + r.getHeight() * 0.6f, false));
        g.fillRoundedRectangle (r, 4.0f);
    }
    // medidor de LEDs de salida (-42 a +3 dB)
    void drawMeter (Graphics& g)
    {
        const bool on = param ("power") > 0.5f;
        const int n = 18;
        const float gap = 2.0f, w = (meterR.getWidth() - gap * (float) (n - 1)) / (float) n;
        for (int i = 0; i < n; ++i)
        {
            const float db = -42.0f + 45.0f * ((float) i + 0.5f) / (float) n;
            const Colour c = db > -1.0f ? Colour (0xffff3b2a) : db > -6.0f ? Colour (0xffffb020) : Colour (0xff4cff7a);
            const bool lit = on && meterDb >= db;
            const auto rr = Rectangle<float> (meterR.getX() + (float) i * (w + gap), meterR.getY(), w, meterR.getHeight());
            if (lit) { g.setColour (c.withAlpha (0.25f)); g.fillRoundedRectangle (rr.expanded (2.0f), 2.0f); }
            g.setColour (lit ? c : c.withMultipliedBrightness (0.18f).withMultipliedSaturation (0.6f));
            g.fillRoundedRectangle (rr, 1.2f);
            g.setColour (Colours::white.withAlpha (lit ? 0.35f : 0.06f)); g.fillRect (rr.getX() + 1, rr.getY() + 1, rr.getWidth() - 2, 1.2f);
        }
    }
};
} // namespace capui

//==============================================================================
TopCapsulaEditor::TopCapsulaEditor (TopCapsulaProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    panel = std::make_unique<capui::Panel> (p);
    addAndMakeVisible (*panel);
    // cualquier tamano del 40 % al 250 % (sin deformarse); recuerda el ultimo tamano en el proyecto
    setResizable (true, true);
    setResizeLimits (W * 2 / 5, H * 2 / 5, W * 5 / 2, H * 5 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    double scale = (double) p.apvts.state.getProperty ("uiScale", 0.0);
    if (scale < 0.4 || scale > 2.5)
    {
        scale = 0.9;   // la primera vez: 90 %, o lo que quepa en la pantalla
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (0.4, 0.9, (d->userArea.getWidth() - 40) / (double) W);
    }
    setSize (juce::roundToInt (W * scale), juce::roundToInt (H * scale));
    ready = true;
    startTimerHz (30);
}
TopCapsulaEditor::~TopCapsulaEditor() { stopTimer(); }
void TopCapsulaEditor::tickNow() { panel->tick(); }
void TopCapsulaEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff050506)); }
void TopCapsulaEditor::resized()
{
    const float s = std::min ((float) getWidth() / (float) W, (float) getHeight() / (float) H);
    const float x = ((float) getWidth() - W * s) * 0.5f, y = ((float) getHeight() - H * s) * 0.5f;
    panel->setBounds (0, 0, W, H);
    panel->setTransform (juce::AffineTransform::scale (s).translated (x, y));
    if (ready) proc.apvts.state.setProperty ("uiScale", (double) s, nullptr);
}
