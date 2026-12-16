#include "TopAuroraEditor.h"
#include "T3AParts.h"
#include <map>

// TOP AURORA: equipo de rack con aspecto real, diseno propio de AnalogHM.
// Frente de esmalte martillado verde petroleo, asas cromadas, perillas negras moleteadas con tapa de aluminio,
// selector de modo de puntero de baquelita sobre una placa de aluminio cepillado, medidor redondo de aguja con
// aro cromado, columna de LEDs por banda y palancas de bate. La placa se calcula a la resolucion de la pantalla.
namespace auui
{
using namespace juce;
static String U (const char* s) { return String::fromUTF8 (s); }
using Pt = Point<float>;

// ------------------------------------------------------------------ medidas del frente (puntos de diseno)
constexpr float W = (float) TopAuroraEditor::W, H = (float) TopAuroraEditor::H;
const Rectangle<float> faceR { 2, 4, 1156, 392 };
const Pt slots[] { { 22, 40 }, { 22, 360 }, { 1138, 40 }, { 1138, 360 } };
constexpr float handleX[] { 52.0f, 1108.0f }, handleY0 = 70.0f, handleY1 = 330.0f, handleR = 7.0f;
const Rectangle<float> presetLcd { 470, 24, 300, 30 };
const Pt cAmt { 238, 218 }, cMix { 932, 218 }, cMode { 728, 214 }, cMeter { 500, 206 };
constexpr float rBig = 60.0f, rSmall = 17.0f, meterR = 86.0f, bezelR = 98.0f, plateR = 60.0f, pointerR = 37.0f;
const Pt cSc { 152, 352 }, cRatio { 664, 352 }, cMargin { 872, 352 }, cRel { 942, 352 }, cOut { 1012, 352 };
const Pt leverMeter { 318, 352 }, leverKnee { 742, 352 }, leverLink { 808, 352 }, leverPower { 1062, 222 };
const Pt pilotPower { 1062, 160 };
constexpr float nutR = 11.0f, pilotR = 8.0f;
const Rectangle<float> ledWin { 404, 316, 192, 64 };
constexpr float a0 = -2.3562f, a1 = 2.3562f;   // recorrido de las perillas (0 = arriba, horario)
static float modeAngle (int m) { return (-1.92f + 0.96f * (float) m); }   // 5 posiciones del selector
static Pt polar (Pt c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }

static Font sans (float h, bool bold = false) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }
static Font tracked (float h, bool bold, float track) { auto f = sans (h, bold); f.setExtraKerningFactor (track); return f; }
static void textAt (Graphics& g, const String& t, float cx, float cy, const Font& f, Justification j = Justification::centred, float w = 400.0f)
{
    g.setFont (f);
    if (j == Justification::centred) g.drawText (t, Rectangle<float> (cx - w * 0.5f, cy - f.getHeight(), w, f.getHeight() * 2.0f), j, false);
    else if (j == Justification::centredLeft) g.drawText (t, Rectangle<float> (cx, cy - f.getHeight(), w, f.getHeight() * 2.0f), j, false);
    else g.drawText (t, Rectangle<float> (cx - w, cy - f.getHeight(), w, f.getHeight() * 2.0f), j, false);
}
static void scaleTicks (Graphics& g, Pt c, float r, int n, float len, float major, int every, float aa = a0, float ab = a1)
{
    for (int i = 0; i < n; ++i)
    {
        const float a = aa + (ab - aa) * (float) i / (float) (n - 1);
        const bool big = i % every == 0;
        g.drawLine ({ polar (c, r, a), polar (c, r + (big ? major : len), a) }, big ? 1.4f : 1.0f);
    }
}
static const char* modeLabel (int m)
{
    static const char* n[] { "REALCE", "LIMPIA", "AIRE", "APLASTA", "COMPUERTA" };
    return n[jlimit (0, 4, m)];
}

// ------------------------------------------------------------------ serigrafia crema sobre el esmalte
static void drawSilk (Graphics& g)
{
    const auto title = tracked (12.5f, true, 0.18f), lab = tracked (9.6f, true, 0.10f), small = sans (8.6f, true);
    // marca y modelo
    textAt (g, "AnalogHM", 92, 34, tracked (16.0f, true, 0.04f), Justification::centredLeft, 300);
    g.fillRect (190.0f, 22.0f, 1.3f, 26.0f);
    textAt (g, "TOP AURORA", 202, 31, tracked (20.0f, true, 0.20f), Justification::centredLeft, 400);
    textAt (g, U ("REALZADOR DIN\xc3\x81MICO MULTIBANDA"), 203, 49, tracked (8.6f, true, 0.16f), Justification::centredLeft, 400);
    textAt (g, "Dj Pava Hm Music", 1074, 34, tracked (13.0f, true, 0.04f), Justification::centredRight, 300);
    textAt (g, "PRESET", presetLcd.getX() - 10.0f, presetLcd.getCentreY() + 1.0f, tracked (9.6f, true, 0.14f), Justification::centredRight, 100);
    g.fillRect (80.0f, 66.0f, 1000.0f, 1.0f);
    // cantidad: 0 a 10
    textAt (g, "CANTIDAD", cAmt.x, 98, title);
    scaleTicks (g, cAmt, rBig + 9.0f, 21, 4.0f, 8.0f, 2);
    for (int i = 0; i <= 10; i += 2)
    {
        const Pt p = polar (cAmt, rBig + 26.0f, a0 + (a1 - a0) * (float) i / 10.0f);
        textAt (g, String (i), p.x, p.y + 3.0f, sans (10.5f, true));
    }
    // mezcla
    textAt (g, "MEZCLA", cMix.x, 98, title);
    scaleTicks (g, cMix, rBig + 9.0f, 21, 4.0f, 8.0f, 5);
    {
        const Pt p0 = polar (cMix, rBig + 30.0f, a0), p1 = polar (cMix, rBig + 30.0f, a1), pm = polar (cMix, rBig + 24.0f, 0.0f);
        textAt (g, "SECO", p0.x - 4.0f, p0.y + 4.0f, sans (10.0f, true));
        textAt (g, "PROCESADO", p1.x + 10.0f, p1.y + 4.0f, sans (10.0f, true));
        textAt (g, "50", pm.x, pm.y + 1.0f, sans (10.0f, true));
    }
    // selector de modo: 5 posiciones
    textAt (g, "MODO", cMode.x, 98, title);
    for (int m = 0; m < 5; ++m)
    {
        const float a = modeAngle (m);
        g.drawLine ({ polar (cMode, plateR + 3.0f, a), polar (cMode, plateR + 8.0f, a) }, 1.6f);
        const Pt p = polar (cMode, plateR + 30.0f, a);
        textAt (g, modeLabel (m), p.x + (m == 0 ? -10.0f : m == 4 ? 14.0f : m == 1 ? -8.0f : m == 3 ? 10.0f : 0.0f), p.y + 3.0f, tracked (9.4f, true, 0.06f), Justification::centred, 120);
    }
    // medidor
    textAt (g, U ("ENTRADA / ACCI\xc3\x93N"), cMeter.x, 98, title);
    textAt (g, "GRAVES", ledWin.getX() + ledWin.getWidth() * 0.125f, ledWin.getBottom() + 10.0f, small);
    textAt (g, "MEDIOS", ledWin.getX() + ledWin.getWidth() * 0.375f, ledWin.getBottom() + 10.0f, small);
    textAt (g, "M. ALTOS", ledWin.getX() + ledWin.getWidth() * 0.625f, ledWin.getBottom() + 10.0f, small);
    textAt (g, "AGUDOS", ledWin.getX() + ledWin.getWidth() * 0.875f, ledWin.getBottom() + 10.0f, small);
    // perillas chicas y palancas
    auto smallKnob = [&] (Pt c, const char* name, const char* l0, const char* l1, int n, int every)
    {
        scaleTicks (g, c, rSmall + 4.0f, n, 2.5f, 4.5f, every);
        const Pt p0 = polar (c, rSmall + 14.0f, a0), p1 = polar (c, rSmall + 14.0f, a1);
        textAt (g, U (l0), p0.x - 2.0f, p0.y + 3.0f, sans (7.8f, true), Justification::centred, 60);
        textAt (g, U (l1), p1.x + 2.0f, p1.y + 3.0f, sans (7.8f, true), Justification::centred, 60);
        textAt (g, U (name), c.x, c.y - rSmall - 12.0f, lab, Justification::centred, 120);
    };
    // filtro del detector: 3 posiciones
    {
        const float as[] { -1.0f, 0.0f, 1.0f };
        const char* ts[] { "APAGADO", "150 Hz", "INCLINA" };
        for (int i = 0; i < 3; ++i)
        {
            g.drawLine ({ polar (cSc, rSmall + 4.0f, as[i]), polar (cSc, rSmall + 9.0f, as[i]) }, 1.4f);
            const Pt p = polar (cSc, rSmall + 20.0f, as[i]);
            textAt (g, ts[i], p.x + (i == 0 ? -10.0f : i == 2 ? 10.0f : 0.0f), p.y + 3.0f, sans (7.8f, true), Justification::centred, 70);
        }
        textAt (g, "FILTRO DEL DETECTOR", cSc.x, 388, lab, Justification::centred, 200);
    }
    {
        const float as[] { -1.0f, 0.0f, 1.0f };
        const char* ts[] { "AUTO", "4:1", "VAR" };
        for (int i = 0; i < 3; ++i)
        {
            g.drawLine ({ polar (cRatio, rSmall + 4.0f, as[i]), polar (cRatio, rSmall + 9.0f, as[i]) }, 1.4f);
            const Pt p = polar (cRatio, rSmall + 18.0f, as[i]);
            textAt (g, ts[i], p.x + (i == 0 ? -6.0f : i == 2 ? 6.0f : 0.0f), p.y + 3.0f, sans (7.8f, true), Justification::centred, 60);
        }
        textAt (g, "RATIO", cRatio.x, 388, lab, Justification::centred, 120);
    }
    smallKnob (cMargin, "MARGEN", "-12", "+12", 11, 5);
    smallKnob (cRel, "LIBERACI\xc3\x93N", "R\xc3\x81PIDA", "LENTA", 11, 5);
    smallKnob (cOut, "SALIDA", "-12", "+12", 11, 5);
    // los nombres de estas tres van debajo para no chocar con las letras de arriba
    // palancas: arriba / abajo
    auto lever = [&] (Pt c, const char* up, const char* dn, const char* name)
    {
        textAt (g, U (up), c.x, c.y - 24.0f, sans (7.8f, true), Justification::centred, 80);
        textAt (g, U (dn), c.x, c.y + 27.0f, sans (7.8f, true), Justification::centred, 80);
        textAt (g, U (name), c.x, 388, lab, Justification::centred, 120);
    };
    lever (leverMeter, "ACCI\xc3\x93N", "ENTRADA", "MEDIDOR");
    lever (leverKnee, "DURA", "SUAVE", "RODILLA");
    lever (leverLink, "UNIDOS", "SEPARADOS", "ENLACE L/R");
    textAt (g, "ENCENDIDO", leverPower.x, leverPower.y + 34.0f, lab, Justification::centred, 120);
    textAt (g, "MOD. AU-5", 1080, 388, sans (7.5f, true), Justification::centredRight, 200);
    g.fillRect (392.0f, 80.0f, 1.0f, 300.0f);
    g.fillRect (608.0f, 80.0f, 1.0f, 300.0f);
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

static Image renderPlate (float k)
{
    const int iw = (int) std::ceil (W * k), ih = (int) std::ceil (H * k);
    const auto face = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (faceR, 3.0f); }, 1);
    const auto silk = maskOf (iw, ih, k, [] (Graphics& g) { drawSilk (g); }, 0);
    const auto holes = maskOf (iw, ih, k, [] (Graphics& g) { for (Pt c : slots) g.fillRoundedRectangle (c.x - 6.0f, c.y - 12.0f, 12.0f, 24.0f, 6.0f); }, 1);
    const auto lcdBezel = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (presetLcd.expanded (4.0f), 5.0f); g.fillRoundedRectangle (ledWin.expanded (5.0f), 5.0f); }, 2);
    const auto lcdGlass = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (presetLcd, 2.5f); g.fillRoundedRectangle (ledWin, 3.0f); }, 1);
    const r3d::Mat silkInk = [] { auto m = r3d::srgb (0.93f, 0.90f, 0.80f, 0, 0.32f); m.f0 = 0.03f; return m; }();
    const auto rack = r3d::srgb (0.02f, 0.02f, 0.022f, 0, 0.3f);
    const float cx = (float) iw * 0.5f, cy = (float) ih * 0.5f;
    struct Kc { Pt c; float R; };
    const Kc knobsAO[] { { cAmt, rBig }, { cMix, rBig }, { cSc, rSmall }, { cRatio, rSmall }, { cMargin, rSmall }, { cRel, rSmall }, { cOut, rSmall } };
    const Pt nuts[] { leverMeter, leverKnee, leverLink, leverPower };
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
            // esmalte martillado: celdas redondeadas (abolladuras) con brillo metalico en los bordes
            const float c1 = r3d::vnoise (X * 0.16f, Y * 0.16f, 5), c2 = r3d::vnoise (X * 0.33f + 7.0f, Y * 0.33f, 11), c3 = r3d::vnoise (X * 0.7f, Y * 0.7f, 13);
            const float dent = 0.62f * c1 + 0.28f * c2 + 0.10f * c3;
            const float cloud = r3d::fbm (X * 0.02f, Y * 0.02f, 21, 3), grain = r3d::hash (ix, iy, 41);
            const float tone = 0.92f + 0.08f * (cloud - 0.5f) + 0.10f * (dent - 0.5f) + 0.02f * (grain - 0.5f);
            auto m = r3d::srgb (0.150f * tone, 0.232f * tone, 0.218f * tone, 0.35f, 0.40f + 0.12f * dent); m.f0 = 0.07f;
            s.m = t3p::mixM (s.m, m, face[i]);
            h += 4.0f * face[i] + 1.5f * dent + 0.04f * grain;
        }
        if (silk[i] > 0) { s.m = t3p::mixM (s.m, silkInk, silk[i]); h += 0.3f * silk[i]; }
        if (holes[i] > 0) { s.m = t3p::mixM (s.m, r3d::srgb (0.006f, 0.006f, 0.007f, 0, 0.2f), holes[i]); h -= 6.0f * holes[i]; }
        if (lcdBezel[i] > 0)
        {
            s.m = t3p::mixM (s.m, t3p::plastic (0.028f, 0.028f, 0.031f, 0.70f), jlimit (0.0f, 1.0f, lcdBezel[i] * 1.5f));
            h += 2.5f * lcdBezel[i];
            if (lcdGlass[i] > 0) { auto gm = r3d::srgb (0.010f, 0.010f, 0.011f, 0, 0.95f); gm.f0 = 0.06f; s.m = t3p::mixM (s.m, gm, lcdGlass[i]); h -= 6.0f * lcdGlass[i]; }
        }
        // medidor: aro cromado y hueco
        {
            const float dx = X - cMeter.x, dy = Y - cMeter.y, rr = std::sqrt (dx * dx + dy * dy);
            if (rr < bezelR + 2.0f)
            {
                const float t = jlimit (0.0f, 1.0f, (bezelR + 0.5f - rr) * k);
                if (rr > meterR)
                {
                    const float u = (rr - meterR) / (bezelR - meterR);            // 0 adentro, 1 afuera
                    const float prof = std::sin (u * MathConstants<float>::pi);   // aro redondeado
                    s.m = t3p::mixM (s.m, t3p::chrome (0.86f, 0.88f), t);
                    h = 4.0f + 7.0f * prof * t + h * (1.0f - t);
                }
                else { s.m = r3d::srgb (0.01f, 0.01f, 0.012f, 0, 0.3f); h = -4.0f; }
            }
            else if (rr < bezelR * 1.12f) { const float ao = 1.0f - 0.5f * std::exp (-std::pow ((rr - bezelR) / 4.0f, 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
        }
        // placa de aluminio cepillado del selector de modo (vetas circulares)
        {
            const float dx = X - cMode.x, dy = Y - cMode.y, rr = std::sqrt (dx * dx + dy * dy);
            if (rr < plateR + 1.0f)
            {
                const float t = jlimit (0.0f, 1.0f, (plateR + 0.5f - rr) * k);
                const float ring = r3d::vnoise (rr * 4.0f, 0.5f, 61) * 0.6f + r3d::vnoise (rr * 14.0f, std::atan2 (dy, dx) * 0.8f, 63) * 0.4f;
                auto m = r3d::srgb (0.60f + 0.05f * ring, 0.615f + 0.05f * ring, 0.635f + 0.05f * ring, 0.6f, 0.52f + 0.08f * ring);
                s.m = t3p::mixM (s.m, m, t);
                h += t * (2.0f + 2.2f * r3d::fillet (plateR - rr, 3.0f) + 0.10f * std::sin (rr * k * 2.2f) + 0.12f * ring);
            }
            else if (rr < plateR * 1.15f) { const float ao = 1.0f - 0.4f * std::exp (-std::pow ((rr - plateR) / 3.0f, 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
        }
        // asas cromadas a los lados
        for (float hx : handleX)
        {
            const float dx = X - hx;
            const float cyl = std::abs (dx);
            const float yIn = std::min (Y - handleY0, handleY1 - Y);
            if (cyl < handleR + 1.0f && yIn > -handleR)
            {
                float z;
                if (yIn >= 0) z = std::sqrt (std::max (0.0f, handleR * handleR - dx * dx));
                else { const float d = std::sqrt (dx * dx + yIn * yIn); z = std::sqrt (std::max (0.0f, handleR * handleR - d * d)); }
                const float a = jlimit (0.0f, 1.0f, (z > 0 ? 1.0f : 0.0f));
                if (z > 0)
                {
                    s.m = t3p::mixM (s.m, t3p::chrome (0.90f, 0.92f), a);
                    h = std::max (h, 9.0f + z * 1.6f);
                }
            }
            // bases de las asas
            for (float by : { handleY0, handleY1 })
            {
                const float ddx = X - hx, ddy = Y - by, rr = std::sqrt (ddx * ddx + ddy * ddy);
                if (rr < 12.0f) { const float t = jlimit (0.0f, 1.0f, (12.0f - rr) * k * 0.6f); s.m = t3p::mixM (s.m, t3p::chrome (0.80f, 0.82f), t); h = std::max (h, 4.0f + 5.0f * r3d::fillet (12.0f - rr, 3.0f)); }
            }
            // sombra del asa sobre el frente
            if (std::abs (X - hx - 4.0f) < 14.0f && Y > handleY0 && Y < handleY1 + 8.0f && std::abs (dx) > handleR)
            { const float ao = 1.0f - 0.35f * std::exp (-std::pow ((X - hx - 6.0f) / 6.0f, 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
        }
        // tuercas de las palancas y tornillos
        for (Pt c : nuts)
        {
            const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = nutR * k, rr = std::sqrt (dx * dx + dy * dy);
            if (rr < R + 1) { const auto q = t3p::hexNut (dx, dy, R); if (q.m.alpha > 0) { s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; } }
            if (rr < R * 1.6f) { const float ao = 1.0f - 0.45f * std::exp (-std::pow ((rr - 0.95f * R) / (0.25f * R), 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
        }
        for (Pt c : slots)
        {
            const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = 8.0f * k, rr = std::sqrt (dx * dx + dy * dy);
            if (rr < R + 1) { auto q = t3p::phillips (dx, dy, R); q.m = t3p::mixM (q.m, t3p::chrome (0.7f, 0.75f), 0.6f); s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; }
            else if (rr < R * 1.7f) { const float ao = 1.0f - 0.45f * std::exp (-std::pow ((rr - R) / (0.3f * R), 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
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

// ------------------------------------------------------------------ piezas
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
// puntero de baquelita del selector de modo: cuerpo redondo con una punta larga, abombado
static r3d::Sample pointerSample (float x, float y, float R, float ang)
{
    r3d::Sample s;
    // al sistema del puntero (punta hacia arriba)
    const float ca = std::cos (-ang), sa = std::sin (-ang);
    const float u = x * ca - y * sa, v = x * sa + y * ca;        // v negativo = hacia la punta
    const float rb = 0.62f * R;
    // cuerpo + punta: distancia a un segmento con radio que se afina
    const float t = jlimit (0.0f, 1.0f, -v / (1.55f * R));
    const float rad = rb * (1.0f - 0.80f * t);
    const float d = rad - std::sqrt (u * u + (v + t * 1.55f * R) * (v + t * 1.55f * R));
    const float dBody = rb - std::sqrt (u * u + v * v);
    const float dd = std::max (d, dBody);
    s.m = t3p::plastic (0.035f, 0.032f, 0.030f, 0.78f);
    s.m.alpha = r3d::clamp01 (dd + 0.5f);
    const float hump = r3d::fillet (dd, 0.35f * rb);
    s.h = 0.42f * R * hump + 0.10f * R * r3d::clamp01 (1.0f - (u * u + v * v) / (rb * rb));
    // linea blanca grabada en la punta
    if (std::abs (u) < 0.045f * R && v < -0.55f * R && v > -1.45f * R) { s.m = t3p::mixM (s.m, t3p::plastic (0.92f, 0.90f, 0.84f, 0.5f), 0.9f * s.m.alpha); }
    return s;
}
static const Image& pointerImage (int mode, int px)
{
    const String key = "p" + String (mode) + "_" + String (px);
    auto& c = cache();
    if (auto it = c.find (key); it != c.end()) return it->second;
    const float sc = (float) px / (pointerR * 4.0f), R = pointerR * sc;
    auto img = r3d::render (px, px, [=] (float x, float y) { return pointerSample (x, y, R, modeAngle (mode)); },
                            { 0.10f * R, 0.20f * R, 0.20f * R, 0.65f, 0.06f * R, 0.5f });
    return c[key] = img;
}
static const Image& leverImage (bool up, int px)
{
    const String key = String (up ? "Lup" : "Ldn") + String (px);
    auto& c = cache();
    if (auto it = c.find (key); it != c.end()) return it->second;
    const float sc = (float) px / 56.0f, R = nutR * sc;
    // la palanca de bate apunta hacia arriba o hacia abajo: se gira la pieza horizontal
    auto img = r3d::render (px, px, [=] (float x, float y) { auto s = t3p::batLever (-y, x, R, up ? 1.0f : -1.0f); if (s.hasN) s.n = { s.n.y, -s.n.x, s.n.z }; return s; },
                            { 0.0f, 0.30f * R * (up ? -0.4f : 1.0f), 0.20f * R, 0.55f, 0, 0 });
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
// selector de modo: clic en un nombre o arrastrar / rueda sobre el puntero
struct ModeZone : Component, SettableTooltipClient
{
    std::function<void (int)> onPick; std::function<int()> current;
    ModeZone() { setMouseCursor (MouseCursor::PointingHandCursor); }
    int pick (Pt p) const
    {
        const Pt c = cMode - getPosition().toFloat();
        const float a = std::atan2 (p.x - c.x, c.y - p.y);
        int best = 0; float bd = 1e9f;
        for (int m = 0; m < 5; ++m) { const float d = std::abs (a - modeAngle (m)); if (d < bd) { bd = d; best = m; } }
        return best;
    }
    void mouseDown (const MouseEvent& e) override { if (onPick) onPick (pick (e.position)); }
    void mouseDrag (const MouseEvent& e) override { if (onPick) onPick (pick (e.position)); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override
    {
        if (! onPick || ! current) return;
        const int d = w.deltaY > 0 ? -1 : 1;
        onPick (jlimit (0, 4, current() + d));
    }
};

//==============================================================================
class Panel : public Component
{
public:
    TopAuroraProcessor& proc;
    NoDraw nodraw;
    struct K { const char* id; Pt c; float R; int teeth; Slider s; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att; };
    std::array<K, 7> knobs;
    Zone meterZone, kneeZone, linkZone, powerZone, presetPrev, presetNext, presetZone;
    ModeZone modeZone;
    float needle = 0.0f, needleV = 0.0f;
    std::array<float, 4> leds {};

    explicit Panel (TopAuroraProcessor& p) : proc (p)
    {
        const char* ids[] { "amount", "mix", "sc", "ratio", "margin", "release", "out" };
        const Pt cs[] { cAmt, cMix, cSc, cRatio, cMargin, cRel, cOut };
        const float rs[] { rBig, rBig, rSmall, rSmall, rSmall, rSmall, rSmall };
        const int teeth[] { 48, 48, 26, 26, 26, 26, 26 };
        const char* tips[] { "Cantidad: cu\xc3\xa1nto trabaja. Mueve el punto donde empieza a actuar y la ganancia autom\xc3\xa1tica mantiene el volumen parejo. Doble clic = centro.",
                             "Mezcla: original (seco) a procesado. En AIRE se usa poquito (12 a 25 %). En COMPUERTA, con 0 queda solo la compuerta.",
                             "Filtro del detector: APAGADO, 150 Hz (el detector no escucha los graves: el bombo no hace bombear) o INCLINA (+3 dB por octava: reacciona m\xc3\xa1s a los agudos). El sonido no pasa por este filtro.",
                             "Ratio: AUTO (APLASTA y COMPUERTA en 4:1), 4:1 fijo o VAR (sube hasta casi limitador). Cambia APLASTA y COMPUERTA.",
                             "Margen: mueve el punto de trabajo. Hacia + m\xc3\xa1s sutil, hacia - m\xc3\xa1s extremo.",
                             "Liberaci\xc3\xb3n: qu\xc3\xa9 tan r\xc3\xa1pido vuelve cuando el sonido baja. Centro = como la referencia.",
                             "Salida: volumen final (-12 a +12 dB)." };
        for (size_t i = 0; i < knobs.size(); ++i)
        {
            auto& k = knobs[i];
            k.id = ids[i]; k.c = cs[i]; k.R = rs[i]; k.teeth = teeth[i];
            k.s.setLookAndFeel (&nodraw);
            k.s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
            k.s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
            const bool three = String (k.id) == "sc" || String (k.id) == "ratio";
            if (three) k.s.setRotaryParameters (-1.0f + MathConstants<float>::twoPi, 1.0f + MathConstants<float>::twoPi, true);
            else k.s.setRotaryParameters (a0 + MathConstants<float>::twoPi, a1 + MathConstants<float>::twoPi, true);
            k.s.setVelocityModeParameters (0.25, 1, 0.0, true, ModifierKeys::shiftModifier);
            k.s.setTooltip (U (tips[i]));
            if (three) k.s.setMouseDragSensitivity (90);
            k.att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (p.apvts, k.id, k.s);
            if (auto* q = p.apvts.getParameter (k.id)) k.s.setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue()));
            k.s.onValueChange = [this] { repaint(); };
            addAndMakeVisible (k.s);
        }
        modeZone.onPick = [this] (int m) { if (m != (int) param ("mode")) setParam ("mode", (float) m); };
        modeZone.current = [this] { return (int) param ("mode"); };
        modeZone.setTooltip (U ("Modo (clic en el nombre o gira el puntero):\nREALCE: detalle, presencia y brillo en lo bajito.\nLIMPIA: lo contrario, baja lo bajito (soplido, ruido, sala).\nAIRE: solo brillo de medios altos y agudos; usa poca MEZCLA (12 a 25 %).\nAPLASTA: compresor de una banda para aplastar en paralelo.\nCOMPUERTA: compuerta delante de APLASTA (sala de bater\xc3\xad" "a cortada)."));
        meterZone.setTooltip (U ("Medidor: ENTRADA (nivel comparado con donde empieza a actuar) o ACCI\xc3\x93N (cu\xc3\xa1nto sube o baja la banda que m\xc3\xa1s trabaja)."));
        meterZone.onClick = [this] { toggle ("meter"); };
        kneeZone.setTooltip (U ("Rodilla: SUAVE o DURA (APLASTA y COMPUERTA)."));
        kneeZone.onClick = [this] { toggle ("knee"); };
        linkZone.setTooltip (U ("Enlace L/R: UNIDOS = los dos lados trabajan igual (la imagen est\xc3\xa9reo no se mueve); SEPARADOS = cada lado por su cuenta."));
        linkZone.onClick = [this] { toggle ("link"); };
        powerZone.setTooltip (U ("Encendido: apagado deja pasar el sonido original (para comparar)."));
        powerZone.onClick = [this] { toggle ("power"); };
        presetPrev.onClick = [this] { stepPreset (-1); };
        presetNext.onClick = [this] { stepPreset (1); };
        presetZone.onClick = [this] { presetMenu(); };
        presetZone.setTooltip ("Presets");
        for (Component* c : { (Component*) &modeZone, (Component*) &meterZone, (Component*) &kneeZone, (Component*) &linkZone, (Component*) &powerZone,
                              (Component*) &presetPrev, (Component*) &presetNext, (Component*) &presetZone })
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

    void resized() override
    {
        for (auto& k : knobs) k.s.setBounds (Rectangle<float> (k.c.x - k.R - 6, k.c.y - k.R - 6, 2 * k.R + 12, 2 * k.R + 12).toNearestInt());
        modeZone.setBounds (Rectangle<float> (cMode.x - plateR - 60, cMode.y - plateR - 30, 2 * plateR + 120, 2 * plateR + 40).toNearestInt());
        auto lz = [] (Pt c) { return Rectangle<float> (c.x - 18, c.y - 28, 36, 56).toNearestInt(); };
        meterZone.setBounds (lz (leverMeter)); kneeZone.setBounds (lz (leverKnee)); linkZone.setBounds (lz (leverLink)); powerZone.setBounds (lz (leverPower));
        presetPrev.setBounds (Rectangle<float> (presetLcd.getX(), presetLcd.getY(), 26, presetLcd.getHeight()).toNearestInt());
        presetNext.setBounds (Rectangle<float> (presetLcd.getRight() - 26, presetLcd.getY(), 26, presetLcd.getHeight()).toNearestInt());
        presetZone.setBounds (presetLcd.reduced (28, 0).toNearestInt());
    }

    // aguja con inercia (como un medidor de bobina movil)
    void tick()
    {
        const bool on = param ("power") > 0.5f;
        const bool action = param ("meter") > 0.5f;
        float target;
        if (! on) target = 0.0f;
        else if (action) target = jlimit (0.0f, 1.0f, proc.grDb.load() / 20.0f);
        else target = jlimit (0.0f, 1.0f, (proc.inDb.load() + 40.0f) / 46.0f);
        const float acc = (target - needle) * 0.55f - needleV * 0.45f;
        needleV += acc; needle = jlimit (-0.02f, 1.03f, needle + needleV);
        for (int b = 0; b < 4; ++b)
        {
            const float v = on ? proc.bandDb[(size_t) b].load() : 0.0f;
            leds[(size_t) b] = v > leds[(size_t) b] ? v : leds[(size_t) b] + (v - leds[(size_t) b]) * 0.3f;
        }
        repaint();
    }

    // ----------------------------------------------------------------------------------------- dibujo
    Image plate; float plateK = 0.0f;
    void paint (Graphics& g) override
    {
        const float phys = g.getInternalContext().getPhysicalPixelScaleFactor();
        const float k = phys > 1.6f ? 2.5f : phys > 1.15f ? 2.0f : 1.5f;
        if (plate.isNull() || plateK != k) { plate = renderPlate (k); plateK = k; }
        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.fillAll (Colour (0xff050506));
        g.drawImageTransformed (plate, AffineTransform::scale (1.0f / k));
        const float kp = std::max (1.0f, phys);
        drawMeter (g);
        drawKnobs (g, kp);
        drawMode (g, kp);
        drawLevers (g, kp);
        drawLeds (g);
        drawLcd (g);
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
            const double pos = kn.s.valueToProportionOfLength (kn.s.getValue());
            const bool three = String (kn.id) == "sc" || String (kn.id) == "ratio";
            const float a = three ? -1.0f + 2.0f * (float) pos : a0 + (a1 - a0) * (float) pos;
            const Pt cc (kn.c.x - 0.05f * kn.R, kn.c.y - 0.06f * kn.R);
            const float Rc = 0.60f * kn.R;
            const Pt p0 = polar (cc, Rc * 0.18f, a), p1 = polar (cc, Rc * 0.90f, a);
            g.setColour (Colours::white.withAlpha (0.35f)); g.drawLine ({ p0.translated (0.6f, 0.8f), p1.translated (0.6f, 0.8f) }, kn.R > 40 ? 2.6f : 1.6f);
            g.setColour (Colour (0xff141416)); g.drawLine ({ p0, p1 }, kn.R > 40 ? 2.6f : 1.6f);
            const Pt m0 = polar (kn.c, kn.R * 0.80f, a), m1 = polar (kn.c, kn.R * 0.97f, a);
            g.setColour (Colour (0xffeee3c6)); g.drawLine ({ m0, m1 }, kn.R > 40 ? 3.0f : 1.8f);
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
    void drawMode (Graphics& g, float kp)
    {
        const int m = jlimit (0, 4, (int) param ("mode"));
        const bool on = param ("power") > 0.5f;
        // lamparita ambar junto al nombre elegido
        for (int i = 0; i < 5; ++i) drawPilot (g, polar (cMode, plateR + 16.0f, modeAngle (i)), 3.4f, on && i == m, kp, Colour (0xffffb030));
        // brillo del aluminio cepillado en circulos: un "mono" de luz que cruza la placa
        {
            Path disc; disc.addEllipse (cMode.x - plateR + 1.5f, cMode.y - plateR + 1.5f, 2 * plateR - 3.0f, 2 * plateR - 3.0f);
            g.saveState(); g.reduceClipRegion (disc);
            for (float base : { -0.55f, -0.55f + MathConstants<float>::pi })
                for (float w : { 0.32f, 0.14f })
                {
                    Path wedge; wedge.startNewSubPath (cMode);
                    wedge.addCentredArc (cMode.x, cMode.y, plateR, plateR, 0.0f, base - w, base + w, false); wedge.closeSubPath();
                    ColourGradient cg (Colours::white.withAlpha (w > 0.2f ? 0.10f : 0.16f), cMode.x, cMode.y, Colours::white.withAlpha (0.02f), cMode.x + plateR, cMode.y, true);
                    g.setGradientFill (cg); g.fillPath (wedge);
                }
            g.restoreState();
        }
        const float sz = pointerR * 4.0f; const int px = (int) std::ceil (sz * kp);
        g.setOpacity (1.0f);
        g.drawImageTransformed (pointerImage (m, px), AffineTransform::scale (sz / (float) px).translated (cMode.x - sz * 0.5f, cMode.y - sz * 0.5f));
    }
    void drawLevers (Graphics& g, float kp)
    {
        auto lev = [&] (Pt c, bool up)
        {
            const float sz = 56.0f; const int px = (int) std::ceil (sz * kp);
            g.setOpacity (1.0f);
            g.drawImageTransformed (leverImage (up, px), AffineTransform::scale (sz / (float) px).translated (c.x - sz * 0.5f, c.y - sz * 0.5f));
        };
        lev (leverMeter, param ("meter") > 0.5f);
        lev (leverKnee, param ("knee") > 0.5f);
        lev (leverLink, param ("link") > 0.5f);
        const bool on = param ("power") > 0.5f;
        lev (leverPower, on);
        drawPilot (g, pilotPower, pilotR, on, kp, Colour (0xffff4a2a));
    }
    // medidor redondo de aguja: escala de ENTRADA (afuera) y de ACCION (adentro)
    void drawMeter (Graphics& g)
    {
        const bool on = param ("power") > 0.5f;
        const bool action = param ("meter") > 0.5f;
        const float R = meterR;
        // esfera crema retroiluminada
        ColourGradient face (Colour (on ? 0xfff6e7bf : 0xffcfc6ae), cMeter.x, cMeter.y + 10.0f, Colour (on ? 0xffd9c08a : 0xffa89f88), cMeter.x, cMeter.y - R, true);
        g.setGradientFill (face); g.fillEllipse (cMeter.x - R, cMeter.y - R, 2 * R, 2 * R);
        if (on) { g.setGradientFill (ColourGradient (Colour (0xffffb347).withAlpha (0.30f), cMeter.x, cMeter.y + 30.0f, Colour (0xffffb347).withAlpha (0.0f), cMeter.x + R, cMeter.y + 30.0f, true)); g.fillEllipse (cMeter.x - R, cMeter.y - R, 2 * R, 2 * R); }
        const Pt piv { cMeter.x, cMeter.y + 34.0f };      // eje de la aguja (abajo del centro)
        const float rs = 92.0f, aa = -0.80f, ab = 0.80f;
        auto ang = [&] (float t) { return aa + (ab - aa) * t; };
        const Colour ink (0xff2a2620), red (0xffb8321e);
        // arco de entrada (-40 a +6, rojo desde 0)
        g.setColour (ink);
        {
            Path arc; arc.addCentredArc (piv.x, piv.y, rs - 8.0f, rs - 8.0f, 0.0f, ang (0.0f), ang (40.0f / 46.0f), true);
            g.strokePath (arc, PathStrokeType (1.2f));
            Path rarc; rarc.addCentredArc (piv.x, piv.y, rs - 8.0f, rs - 8.0f, 0.0f, ang (40.0f / 46.0f), ang (1.0f), true);
            g.setColour (red); g.strokePath (rarc, PathStrokeType (3.0f));
        }
        const int inDb[] { -40, -30, -20, -10, -5, 0, 3, 6 };
        for (int d : inDb)
        {
            const float t = ((float) d + 40.0f) / 46.0f, a = ang (t);
            g.setColour (d > 0 ? red : ink);
            g.drawLine ({ polar (piv, rs - 8.0f, a), polar (piv, rs - 1.0f, a) }, 1.3f);
            const Pt p = polar (piv, rs + 7.0f, a);
            textAt (g, d > 0 ? "+" + String (d) : String (d), p.x, p.y + 1.0f, sans (8.0f, true), Justification::centred, 30);
        }
        // arco de accion (0 a 20 dB)
        g.setColour (ink.withAlpha (0.85f));
        {
            Path arc; arc.addCentredArc (piv.x, piv.y, rs - 30.0f, rs - 30.0f, 0.0f, ang (0.0f), ang (1.0f), true);
            g.strokePath (arc, PathStrokeType (1.0f));
        }
        for (int d : { 0, 2, 4, 6, 8, 10, 15, 20 })
        {
            const float a = ang ((float) d / 20.0f);
            g.drawLine ({ polar (piv, rs - 30.0f, a), polar (piv, rs - 24.0f, a) }, 1.1f);
            const Pt p = polar (piv, rs - 38.0f, a);
            textAt (g, String (d), p.x, p.y + 1.0f, sans (7.2f, true), Justification::centred, 30);
        }
        g.setColour (ink);
        textAt (g, action ? U ("ACCI\xc3\x93N dB") : "ENTRADA dB", cMeter.x, cMeter.y + 6.0f, tracked (8.4f, true, 0.12f));
        textAt (g, "AnalogHM", cMeter.x, cMeter.y + 22.0f, sans (7.6f, false));
        // aguja
        const float a = ang (needle);
        const Pt tip = polar (piv, rs - 2.0f, a), tail = polar (piv, -12.0f, a);
        g.setColour (Colours::black.withAlpha (0.18f)); g.drawLine ({ tail.translated (2.0f, 3.0f), tip.translated (2.0f, 3.0f) }, 1.6f);
        g.setColour (Colour (0xff1a1714)); g.drawLine ({ tail, tip }, 1.5f);
        g.setColour (red); g.drawLine ({ polar (piv, rs - 16.0f, a), tip }, 1.6f);
        // tapa del eje (se esconde bajo el borde de la esfera)
        g.setColour (Colour (0xff141210)); g.fillEllipse (piv.x - 7.0f, piv.y - 7.0f, 14.0f, 14.0f);
        // sombra interior del aro y reflejo del vidrio
        g.setGradientFill (ColourGradient (Colours::transparentBlack, cMeter.x, cMeter.y, Colours::black.withAlpha (0.35f), cMeter.x + R, cMeter.y, true));
        g.fillEllipse (cMeter.x - R, cMeter.y - R, 2 * R, 2 * R);
        {
            Path glass; glass.addEllipse (cMeter.x - R, cMeter.y - R, 2 * R, 2 * R);
            g.saveState(); g.reduceClipRegion (glass);
            g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.22f), cMeter.x - R * 0.6f, cMeter.y - R, Colours::transparentWhite, cMeter.x, cMeter.y - R * 0.1f, false));
            g.fillEllipse (cMeter.x - R * 1.2f, cMeter.y - R * 1.4f, R * 2.0f, R * 1.5f);
            g.restoreState();
        }
    }
    // LEDs por banda: cuanto trabaja cada una (0 a 14 dB)
    void drawLeds (Graphics& g)
    {
        const bool on = param ("power") > 0.5f;
        const int mode = (int) param ("mode");
        const auto in = ledWin.reduced (10.0f, 7.0f);
        const int n = 7;
        const float colW = in.getWidth() / 4.0f, gap = 2.5f, h = (in.getHeight() - gap * (float) (n - 1)) / (float) n;
        for (int b = 0; b < 4; ++b)
        {
            const bool used = ! (mode == 2 && b < 2);
            for (int i = 0; i < n; ++i)
            {
                const float thr = 1.0f + 2.0f * (float) i;
                const bool lit = on && used && leds[(size_t) b] >= thr;
                const Colour c = i >= 6 ? Colour (0xffff4a2a) : i >= 4 ? Colour (0xffffb020) : Colour (0xff59ff8a);
                const auto rr = Rectangle<float> (in.getX() + colW * (float) b + 8.0f, in.getBottom() - (float) (i + 1) * h - (float) i * gap, colW - 16.0f, h);
                if (lit) { g.setColour (c.withAlpha (0.25f)); g.fillRoundedRectangle (rr.expanded (2.0f), 2.0f); }
                g.setColour (lit ? c : c.withMultipliedBrightness (0.16f).withMultipliedSaturation (0.6f));
                g.fillRoundedRectangle (rr, 1.2f);
                g.setColour (Colours::white.withAlpha (lit ? 0.35f : 0.05f)); g.fillRect (rr.getX() + 1, rr.getY() + 1, rr.getWidth() - 2, 1.0f);
            }
        }
    }
    void drawLcd (Graphics& g)
    {
        const bool on = param ("power") > 0.5f;
        const auto r = presetLcd;
        ColourGradient bg (Colour (on ? 0xff3a2108 : 0xff120c06), r.getCentreX(), r.getCentreY(), Colour (on ? 0xff1a0f04 : 0xff0a0703), r.getX(), r.getY(), true);
        g.setGradientFill (bg); g.fillRoundedRectangle (r, 2.5f);
        g.setColour (Colours::black.withAlpha (0.18f));
        for (float y = r.getY() + 1.5f; y < r.getBottom(); y += 2.0f) g.fillRect (r.getX(), y, r.getWidth(), 0.6f);
        if (on)
        {
            const String t = proc.getProgramName (proc.getCurrentProgram());
            g.setFont (tracked (12.5f, true, 0.04f));
            const auto tr = r.reduced (28.0f, 0.0f);
            g.setColour (Colour (0xffffa63a).withAlpha (0.35f));
            for (float d : { -0.8f, 0.8f }) g.drawFittedText (t, tr.translated (d, 0).toNearestInt(), Justification::centred, 1, 0.8f);
            g.setColour (Colour (0xffffc46b)); g.drawFittedText (t, tr.toNearestInt(), Justification::centred, 1, 0.8f);
        }
        g.setColour (Colour (0xffffc46b).withAlpha (on ? 0.8f : 0.2f));
        Path l, rt;
        const float cy = r.getCentreY();
        l.addTriangle (r.getX() + 9, cy, r.getX() + 17, cy - 6, r.getX() + 17, cy + 6);
        rt.addTriangle (r.getRight() - 9, cy, r.getRight() - 17, cy - 6, r.getRight() - 17, cy + 6);
        g.fillPath (l); g.fillPath (rt);
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.10f), r.getX(), r.getY(), Colours::transparentWhite, r.getX(), r.getCentreY(), false));
        g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.5f), 2.5f);
    }
};
} // namespace auui

//==============================================================================
TopAuroraEditor::TopAuroraEditor (TopAuroraProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    panel = std::make_unique<auui::Panel> (p);
    addAndMakeVisible (*panel);
    // cualquier tamano del 40 % al 250 % (sin deformarse); recuerda el ultimo tamano en el proyecto
    setResizable (true, true);
    setResizeLimits (W * 2 / 5, H * 2 / 5, W * 5 / 2, H * 5 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    double scale = (double) p.apvts.state.getProperty ("uiScale", 0.0);
    if (scale < 0.4 || scale > 2.5)
    {
        scale = 0.9;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (0.4, 0.9, (d->userArea.getWidth() - 40) / (double) W);
    }
    setSize (juce::roundToInt (W * scale), juce::roundToInt (H * scale));
    ready = true;
    startTimerHz (30);
}
TopAuroraEditor::~TopAuroraEditor() { stopTimer(); }
void TopAuroraEditor::tickNow() { panel->tick(); }
void TopAuroraEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff050506)); }
void TopAuroraEditor::resized()
{
    const float s = std::min ((float) getWidth() / (float) W, (float) getHeight() / (float) H);
    const float x = ((float) getWidth() - W * s) * 0.5f, y = ((float) getHeight() - H * s) * 0.5f;
    panel->setBounds (0, 0, W, H);
    panel->setTransform (juce::AffineTransform::scale (s).translated (x, y));
    if (ready) proc.apvts.state.setProperty ("uiScale", (double) s, nullptr);
}
