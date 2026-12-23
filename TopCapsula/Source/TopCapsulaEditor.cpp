#include "TopCapsulaEditor.h"

using namespace juce;
namespace capui
{
namespace
{
constexpr float pi = MathConstants<float>::pi;
float pantalla (Graphics& g) { return jlimit (0.5f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); }
// donde cae en pantalla una pieza que sobresale "cm" del mueble (la foto esta tomada desde arriba, a 170 cm)
Point<float> asoma (Point<float> p, float cm)
{
    const float s = 170.0f / (170.0f - cm);
    return { (31.0f + (p.x / 20.0f - 31.0f) * s) * 20.0f, (float) H - (52.0f + (((float) H - p.y) / 20.0f - 52.0f) * s) * 20.0f };
}
// dibuja un trozo de una imagen que ya esta al tamano de la pantalla
void pega (Graphics& g, const Image& im, float sc, float alfa = 1.0f)
{
    g.setOpacity (alfa); g.drawImageTransformed (im, AffineTransform::scale (1.0f / sc));
}
// letras de oro incrustadas en la madera
void incrustado (Graphics& g, const String& t, Rectangle<float> r, const Font& f, Justification j, Colour c = tinta::laton)
{
    g.setFont (f);
    g.setColour (Colours::black.withAlpha (0.75f)); g.drawText (t, r.translated (0, 1.2f), j, false);
    g.setColour (c); g.drawText (t, r, j, false);
}
Point<float> polar (Point<float> c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }
float angDe (float norma) { return (-135.0f + 270.0f * norma) * pi / 180.0f; }
void rayas (Graphics& g, Point<float> c, float r0, float r1, float a, float ancho) { g.drawLine ({ polar (c, r0, a), polar (c, r1, a) }, ancho); }
String cm (float v) { return (v < 10.0f && std::abs (v - std::round (v)) > 0.05f ? String (v, 1) : String (roundToInt (v))) + " cm"; }

constexpr float rPolar = 50.0f;                       // radio de 0 dB en la esfera
struct Sitio { const char* id; float x, y, r; const char* nombre; };
const Sitio sitios[] { { "amt", 522, 424, 72, "Cantidad" }, { "sat", 690, 430, 57, "Electr\xc3\xb3nica" }, { "corr", 838, 430, 57, "Correcci\xc3\xb3n" },
                       { "cut", 986, 430, 57, "Corte de graves" }, { "out", 1134, 430, 57, "Salida" } };
const Rectangle<int> rNicho (28, 64, 380, 420), rRegla (28, 490, 380, 38), rFicha (440, 62, 518, 260);
const Point<float> cEsfera (1092, 150), cBoton[3] { { 1022, 284 }, { 1092, 284 }, { 1162, 284 } };
}

//==============================================================================
Look::Look (Art& a) : art (a)
{
    setDefaultSansSerifTypeface (a.media);
    setColour (PopupMenu::backgroundColourId, tinta::papel); setColour (PopupMenu::textColourId, tinta::sepia);
}
void Look::drawPopupMenuBackground (Graphics& g, int w, int h)
{
    g.fillAll (tinta::papel); g.setColour (Colour (0xffb08a45)); g.drawRect (0, 0, w, h, 2); g.setColour (Colour (0xff6b4c1e)); g.drawRect (2, 2, w - 4, h - 4, 1);
}
void Look::getIdealPopupMenuItemSize (const String& t, bool sep, int, int& w, int& h)
{
    if (sep) { w = 60; h = 9; return; }
    h = 27; w = roundToInt (GlyphArrangement::getStringWidth (getPopupMenuFont(), t)) + 62;
}
void Look::drawPopupMenuItem (Graphics& g, const Rectangle<int>& r, bool sep, bool activo, bool sobre, bool marcado, bool sub, const String& t, const String& corto, const Drawable*, const Colour*)
{
    if (sep) { g.setColour (tinta::sepiaClara.withAlpha (0.45f)); g.fillRect (r.reduced (14, 0).withSizeKeepingCentre (r.getWidth() - 28, 1)); return; }
    if (sobre && activo) { g.setColour (Colour (0xff17514d)); g.fillRect (r.reduced (5, 1)); }
    g.setColour ((sobre && activo ? tinta::papel : tinta::sepia).withAlpha (activo ? 1.0f : 0.45f)); g.setFont (marcado ? art.fb (15.0f) : getPopupMenuFont());
    g.drawText (t, r.withTrimmedLeft (30).withTrimmedRight (16), Justification::centredLeft);
    if (corto.isNotEmpty()) { g.setFont (art.fm (12.0f)); g.drawText (corto, r.withTrimmedRight (14), Justification::centredRight); }
    if (marcado) { g.setColour (sobre ? tinta::menta : tinta::rojo); g.fillEllipse (Rectangle<float> (7, 7).withCentre ({ (float) r.getX() + 17.0f, (float) r.getCentreY() })); }
    if (sub) { Path q; const float x = (float) r.getRight() - 13.0f, y = (float) r.getCentreY(); q.addTriangle (x, y - 4, x + 5, y, x, y + 4); g.fillPath (q); }
}
TextLayout Look::globo (const String& t) const
{
    AttributedString a; a.setJustification (Justification::topLeft); a.append (t, art.fm (14.0f), tinta::sepia);
    TextLayout l; l.createLayout (a, 300.0f); return l;
}
Rectangle<int> Look::getTooltipBounds (const String& t, Point<int> p, Rectangle<int> area)
{
    const auto l = globo (t); const int w = (int) std::ceil (l.getWidth()) + 24, h = (int) std::ceil (l.getHeight()) + 16;
    return Rectangle<int> (p.x > area.getCentreX() ? p.x - w - 12 : p.x + 16, p.y > area.getCentreY() ? p.y - h - 8 : p.y + 16, w, h).constrainedWithin (area);
}
void Look::drawTooltip (Graphics& g, const String& t, int w, int h)
{
    drawPopupMenuBackground (g, w, h); globo (t).draw (g, Rectangle<float> (12.0f, 8.0f, (float) w - 20.0f, (float) h - 12.0f));
}

//==============================================================================
Perilla::Perilla (Ctx& x, const char* id, Point<float> centro, float radio, std::function<String (float)> tx)
    : p (x, id, [this] { repaint(); }), cx (x), r (radio), texto (std::move (tx))
{
    const auto z = asoma (centro, 0.98f); const int w = roundToInt (radio) + 16;
    setBounds (roundToInt (centro.x) - w, roundToInt (centro.y) - roundToInt (radio) - 6, 2 * w, 536 - roundToInt (centro.y) + roundToInt (radio) + 6);
    c = z - getPosition().toFloat(); setMouseCursor (MouseCursor::PointingHandCursor); p.empieza();
}
bool Perilla::hitTest (int x, int y) { return Point<float> ((float) x, (float) y).getDistanceFrom (c) < r + 2.0f || y > (int) (c.y + r); }
void Perilla::paint (Graphics& g)
{
    if (encima || agarrada)
    {   // un brillo suave en el aro
        g.setColour (tinta::menta.withAlpha (agarrada ? 0.50f : 0.28f)); g.drawEllipse (Rectangle<float> (2 * r - 7, 2 * r - 7).withCentre (c.translated (0, -3)), 2.2f);
    }
    if (cx.art.aguja.isValid())
    {
        const float s = 2.0f * r / (float) cx.art.aguja.getWidth();
        const auto t = AffineTransform::translation (-0.5f * (float) cx.art.aguja.getWidth(), -0.5f * (float) cx.art.aguja.getHeight()).scaled (s).rotated (angDe (p.norma()));
        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.setColour (Colours::black.withAlpha (0.38f)); g.drawImageTransformed (cx.art.aguja, t.translated (c.x + 2.0f, c.y + 4.0f), true);
        g.setOpacity (1.0f); g.drawImageTransformed (cx.art.aguja, t.translated (c.x, c.y));
    }
    incrustado (g, texto (p.valor), Rectangle<float> (0, (float) getHeight() - 21.0f, (float) getWidth(), 19.0f), cx.art.fb (15.5f), Justification::centred, tinta::marfil);
}
void Perilla::mouseDown (const MouseEvent& e) { agarrada = true; v0 = p.norma(); ultimo = e.position; p.abre(); repaint(); }
void Perilla::mouseDrag (const MouseEvent& e)
{
    const auto d = e.position - ultimo; ultimo = e.position;
    v0 = jlimit (0.0f, 1.0f, v0 + (d.x - d.y) / (e.mods.isShiftDown() ? 1200.0f : 220.0f)); p.pon01 (v0);
}
void Perilla::mouseUp (const MouseEvent&) { agarrada = false; p.cierra(); repaint(); }
void Perilla::mouseDoubleClick (const MouseEvent&) { p.deUnaVez (p.defecto()); }
void Perilla::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
{
    const int n = p.param.getNumSteps(); const float paso = n > 1 && n < 20 ? 1.0f / (float) (n - 1) * (w.deltaY > 0 ? 1.0f : -1.0f) : w.deltaY * 0.12f;
    if (std::abs (w.deltaY) > 0.001f) p.deUnaVez (p.param.convertFrom0to1 (jlimit (0.0f, 1.0f, p.norma() + paso)));
}

//==============================================================================
Nicho::Nicho (Ctx& x) : cx (x), ang (x, "ang", [] {}), dist (x, "dist", [this] { repaint (0, getHeight() - 62, getWidth(), 62); }), mic (x, "mic", [] {})
{
    setBounds (rNicho); setMouseCursor (MouseCursor::LeftRightResizeCursor);
    setTooltip (u8 ("Arrastra a los lados para girar el micr\xc3\xb3" "fono: al ponerlo de lado bajan los agudos y las eses. Con la rueda lo acercas o lo alejas. Doble clic: de frente."));
    ang.empieza(); dist.empieza(); mic.empieza();
}
void Nicho::carga (int m, int v, float s)
{
    const int w = roundToInt ((float) getWidth() * s), h = roundToInt ((float) getHeight() * s);
    const auto a = cx.art.vista (m, v), b = cx.art.brillo (m, v); ++decodificados;
    base = a.isValid() ? escala (a, a.getBounds(), w, h).convertedToFormat (Image::RGB) : Image (Image::RGB, w, h, true);
    brillo = b.isValid() ? b.rescaled (w, h, Graphics::mediumResamplingQuality).convertedToFormat (Image::RGB) : Image (Image::RGB, w, h, true);
    if (cuadro.isNull() || cuadro.getWidth() != w || cuadro.getHeight() != h) cuadro = Image (Image::RGB, w, h, true);
    // hasta donde alumbra la capsula: asi, cuando se mueve la luz, solo se repinta ese pedazo
    const Image::BitmapData d (brillo, Image::BitmapData::readOnly); int x0 = w, y0 = h, x1 = -1, y1 = -1;
    for (int y = 0; y < h; y += 2)
    {
        const uint8* q = d.getLinePointer (y);
        for (int x = 0; x < w; x += 2) { const uint8* e = q + x * d.pixelStride; if (e[0] + e[1] + e[2] > 14) { x0 = jmin (x0, x); x1 = jmax (x1, x); y0 = jmin (y0, y); y1 = y; } }
    }
    zona = x1 < 0 ? Rectangle<int>() : Rectangle<int>::leftTopRightBottom (x0, y0, jmin (w, x1 + 2), jmin (h, y1 + 2));
    micVisto = m; vista = v; sc = s; compone (cuadro.getBounds());
}
void Nicho::compone (Rectangle<int> r)
{
    r = r.getIntersection (cuadro.getBounds()); if (r.isEmpty()) return;
    const Image::BitmapData a (base, Image::BitmapData::readOnly), b (brillo, Image::BitmapData::readOnly); Image::BitmapData o (cuadro, Image::BitmapData::readWrite);
    const int kt = roundToInt (256.0f * jlimit (0.0f, 1.0f, tono)), kl = roundToInt (256.0f * jlimit (0.0f, 1.3f, luz));
    for (int y = r.getY(); y < r.getBottom(); ++y)
    {
        const uint8 *p = a.getPixelPointer (r.getX(), y), *q = b.getPixelPointer (r.getX(), y); uint8* d = o.getPixelPointer (r.getX(), y);
        for (int x = r.getWidth(); --x >= 0; p += a.pixelStride, q += b.pixelStride, d += o.pixelStride)
            for (int k = 0; k < 3; ++k) d[k] = (uint8) jmin (255, (p[k] * kt + q[k] * kl) >> 8);
    }
}
void Nicho::paint (Graphics& g)
{
    const float s = pantalla (g);
    if (micVisto < 0 || std::abs (s - sc) > 1.0e-4f) { if (micVisto < 0) { micMeta = (int) mic.valor; carga (micMeta, vistaDe (ang.valor), s); } else carga (micVisto, vista, s); }
    pega (g, cuadro, sc);
    // lecturas en el piso del nicho
    const float h = (float) getHeight(), w = (float) getWidth(); auto lee = [&] (const String& n, const String& v, Rectangle<float> r, Justification j)
    {
        g.setColour (Colours::black.withAlpha (0.55f)); g.setFont (cx.art.ft (25.0f)); g.drawText (v, r.translated (0, 1.5f), j, false); g.setColour (tinta::marfil); g.drawText (v, r, j, false);
        g.setFont (cx.art.fm (12.5f)); g.setColour (tinta::marfil.withAlpha (0.78f)); g.drawText (n, r.translated (0, -20.0f), j, false);
    };
    lee (u8 ("\xc3\x81ngulo"), String (roundToInt (ang.valor)) + u8 ("\xc2\xb0"), { 14, h - 40, 110, 30 }, Justification::centredLeft);
    lee ("Distancia", cm (dist.valor), { w - 124, h - 40, 110, 30 }, Justification::centredRight);
}
void Nicho::alInstante()
{
    fase = 0; t = 0; tono = 1; micMeta = (int) mic.valor;
    if (micVisto >= 0 && (micVisto != micMeta || vista != vistaDe (ang.valor))) carga (micMeta, vistaDe (ang.valor), sc);
    repaint();
}
void Nicho::tick (float seg)
{
    // la capsula se enciende con la voz: sube rapido y baja despacio
    const float db = cx.proc.apvts.getRawParameterValue ("power")->load() > 0.5f ? cx.proc.inLevel.load() : -90.0f, meta = std::pow (jlimit (0.0f, 1.0f, (db + 46.0f) / 42.0f), 1.5f) * 1.12f;      // apagado no enciende
    const float antes = luz, k = 1.0f - std::exp (-seg / (meta > luz ? 0.03f : 0.16f)); float nueva = luz + (meta - luz) * k; if (nueva < 0.004f) nueva = 0;
    if (micVisto < 0) { luz = nueva; return; }
    const int quiere = (int) mic.valor;
    if (quiere != micMeta) { micMeta = quiere; if (fase != 1) { fase = 1; t = 0; } }
    if (fase != 0)
    {   // el plato gira, la luz se apaga, cambia el microfono y vuelve girando
        t += seg / 0.20f; const float q = jmin (1.0f, t), e = q * q * (3.0f - 2.0f * q); const int v0 = vistaDe (ang.valor);
        const int v = fase == 1 ? roundToInt ((float) v0 + (float) (Art::vistas - 1 - v0) * e) : roundToInt ((float) (Art::vistas - 1) + (float) (v0 - Art::vistas + 1) * e);
        luz = nueva; tono = fase == 1 ? 1.0f - 0.94f * e : 0.06f + 0.94f * e;
        const int m = fase == 1 ? micVisto : micMeta;
        if (m != micVisto || v != vista) carga (m, v, sc); else compone (cuadro.getBounds());
        if (q >= 1.0f) { t = 0; fase = fase == 1 ? 2 : (micMeta != micVisto ? 1 : 0); if (fase == 0) { tono = 1; compone (cuadro.getBounds()); } }
        repaint(); return;
    }
    if (const int v = vistaDe (ang.valor); v != vista) { luz = nueva; carga (micVisto, v, sc); repaint(); return; }
    if (std::abs (nueva - antes) > 0.006f || (nueva <= 0.0f && antes > 0.0f))
    {
        luz = nueva; compone (zona);
        if (! zona.isEmpty()) repaint ((zona.toFloat() / sc).getSmallestIntegerContainer().expanded (1));
    }
}
void Nicho::mouseDown (const MouseEvent&) { ang0 = ang.norma(); modo = 1; ang.abre(); }
void Nicho::mouseDrag (const MouseEvent& e)
{
    ang.pon01 (ang0 + (float) e.getDistanceFromDragStartX() / 260.0f); repaint (0, getHeight() - 62, 130, 62);
}
void Nicho::mouseUp (const MouseEvent&) { if (modo == 1) ang.cierra(); modo = 0; }
void Nicho::mouseDoubleClick (const MouseEvent&) { ang.deUnaVez (0.0f); repaint(); }
void Nicho::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) > 0.001f) dist.deUnaVez (dist.param.convertFrom0to1 (jlimit (0.0f, 1.0f, dist.norma() - w.deltaY * 0.12f)));
}

//==============================================================================
Regla::Regla (Ctx& x) : p (x, "dist", [this] { repaint(); }), cx (x)
{
    setBounds (rRegla); setMouseCursor (MouseCursor::LeftRightResizeCursor);
    setTooltip (u8 ("Distancia de la boca al micr\xc3\xb3" "fono. 20 cm es como se graba normalmente y no cambia nada; m\xc3\xa1s cerca suben los graves y m\xc3\xa1s lejos bajan, igual que en el estudio."));
    p.empieza();
}
void Regla::paint (Graphics& g)
{
    const float x = xDe (p.norma()); const auto& im = cx.art.cursor; if (! im.isValid()) return;
    const float h = 40.0f, w = h * (float) im.getWidth() / (float) im.getHeight(); g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.setColour (Colours::black.withAlpha (0.35f)); g.drawImage (im, { x - w / 2 + 1.5f, 1.5f, w, h }, RectanglePlacement::stretchToFit, true);
    g.setOpacity (1.0f); g.drawImage (im, { x - w / 2, -1.0f, w, h }, RectanglePlacement::stretchToFit);
}
void Regla::mouseDown (const MouseEvent& e)
{
    const float x = xDe (p.norma()); agarre = std::abs (e.position.x - x) < 14.0f ? e.position.x - x : 0.0f; p.abre(); mouseDrag (e);
}
void Regla::mouseDrag (const MouseEvent& e) { p.pon01 (x01 (e.position.x - agarre)); }

//==============================================================================
Ficha::Ficha (Ctx& x) : cx (x) { setBounds (rFicha); }
void Ficha::tick()
{
    const auto s = cx.proc.settings();
    if (! hecho || s != visto) { visto = s; hecho = true; curvas(); repaint(); }
}
void Ficha::curvas()
{
    const auto gr = grafica(); tuyo.clear(); elegido.clear(); total.clear();
    auto s = visto; s.outDb = 0;
    // para comparar formas, las tres se dibujan contra su propio promedio de la zona de la voz
    const float niv = cap::autoGainDb (s);
    auto linea = [&] (Path& p, auto&& f)
    {
        for (int i = 0; i <= 224; ++i)
        {
            const float x = (float) i / 224.0f, hz = 20.0f * std::pow (1000.0f, x), y = jlimit (gr.getY() - 30.0f, gr.getBottom() + 30.0f, yDb (f (hz)));
            if (i == 0) p.startNewSubPath (gr.getX(), y); else p.lineTo (gr.getX() + x * gr.getWidth(), y);
        }
    };
    linea (elegido, [&] (float f) { return cap::targetDb (visto, f); });
    linea (tuyo, [&] (float f) { return visto.engine == 1 ? cap::detail::at (cap::v1::source (visto.src), f) : cap::sourceDb (visto.src, f); });
    linea (total, [&] (float f) { return cap::curveDb (s, f) + niv; });
}
void Ficha::paint (Graphics& g)
{
    if (! hecho) { visto = cx.proc.settings(); hecho = true; curvas(); }
    const int m = visto.mic; const auto gr = grafica(); const auto cf = campoFuente();
    // con que grabaste
    if (zona == 1) { g.setColour (tinta::azul.withAlpha (0.10f)); g.fillRoundedRectangle (cf, 4); }
    const auto fu = cx.art.ft (20.0f); const String sn = visto.src == 0 ? u8 ("Elige tu micr\xc3\xb3" "fono") : u8 (cap::sourceName (visto.src));
    g.setColour (tinta::azul); g.setFont (fu); g.drawText (sn, cf.withTrimmedLeft (4).withTrimmedTop (15), Justification::centredLeft, false);
    { const float x = jmin (cf.getRight() - 8.0f, cf.getX() + 12.0f + GlyphArrangement::getStringWidth (fu, sn)), y = cf.getY() + 30.0f; Path q; q.addTriangle (x - 4, y - 2, x + 4, y - 2, x, y + 4); g.fillPath (q); }
    // como suena
    {
        const auto fn = cx.art.ft (24.0f); const String n = u8 (cap::profileName (m)); g.setColour (tinta::sepia); g.setFont (fn); g.drawText (n, Rectangle<float> (268, 24, 230, 30), Justification::centredLeft, false);
        g.setFont (cx.art.fm (13.5f)); g.setColour (tinta::sepiaClara); g.drawText (u8 (cap::profileStyle (m)), Rectangle<float> (268.0f + GlyphArrangement::getStringWidth (fn, n) + 9.0f, 27, 160, 28), Justification::centredLeft, false);
    }
    // las curvas, en tinta
    {
        Graphics::ScopedSaveState ss (g); g.reduceClipRegion (gr.toNearestInt());
        if (visto.src > 0) { Path d; const float guion[] { 5.0f, 3.5f }; PathStrokeType (1.5f).createDashedStroke (d, tuyo, guion, 2); g.setColour (tinta::azul.withAlpha (0.85f)); g.fillPath (d); }
        g.setColour (tinta::sepia.withAlpha (0.80f)); g.strokePath (elegido, PathStrokeType (1.5f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (tinta::rojo.withAlpha (0.16f)); g.strokePath (total, PathStrokeType (5.0f, PathStrokeType::curved, PathStrokeType::rounded)); g.setColour (tinta::rojo); g.strokePath (total, PathStrokeType (2.3f, PathStrokeType::curved, PathStrokeType::rounded));
        if (cursor >= 0.0f)
        {
            const float hz = 20.0f * std::pow (1000.0f, (cursor - gr.getX()) / gr.getWidth()); auto s = visto; s.outDb = 0; const float v = cap::curveDb (s, hz) + cap::autoGainDb (s);
            g.setColour (tinta::sepia.withAlpha (0.5f)); g.fillRect (cursor - 0.5f, gr.getY(), 1.0f, gr.getHeight()); g.setColour (tinta::rojo); g.fillEllipse (Rectangle<float> (7, 7).withCentre ({ cursor, yDb (jlimit (dbBot, dbTop, v)) }));
            const String t = (hz < 1000 ? String (roundToInt (hz)) + " Hz" : String (hz / 1000.0f, 1) + " kHz") + "   " + (v >= 0 ? "+" : u8 ("\xe2\x88\x92")) + String (std::abs (v), 1) + " dB";
            const bool izq = cursor > gr.getCentreX(); const Rectangle<float> r (izq ? cursor - 128.0f : cursor + 8.0f, gr.getY() + 5.0f, 120.0f, 19.0f); g.setColour (tinta::papel.withAlpha (0.92f)); g.fillRoundedRectangle (r, 3); g.setColour (tinta::sepia); g.setFont (cx.art.fb (13.0f)); g.drawText (t, r, Justification::centred);
        }
    }
    if (visto.engine == 1)      // un proyecto viejo: se avisa y se puede pasar al sonido nuevo
    {
        const auto r = aviso(); g.setColour (tinta::rojo.withAlpha (zona == 2 ? 0.20f : 0.09f)); g.fillRoundedRectangle (r, 4); g.setColour (tinta::rojo); g.drawRoundedRectangle (r, 4, 1.1f);
        g.setFont (cx.art.fb (13.0f)); g.drawText (u8 ("Usa el sonido de la versi\xc3\xb3n 1. Toca aqu\xc3\xad para pasar al nuevo."), r, Justification::centred, false);
    }
    else { g.setColour (tinta::sepia); g.setFont (cx.art.fm (13.5f)); g.drawText (u8 (cap::profileText (m)), Rectangle<float> (20, 216, 478, 18), Justification::centred, true); }
    // leyenda
    struct L { Colour c; const char* t; bool guion; }; const bool est = m == 3 && visto.engine == 2;
    const L l[] { { tinta::azul, "tu micr\xc3\xb3" "fono", true }, { tinta::sepia, est ? "el elegido (curva estimada)" : "el elegido", false }, { tinta::rojo, "lo que hace Top C\xc3\xa1psula", false } };
    g.setFont (cx.art.fm (12.0f)); float an = 0; for (const auto& q : l) an += 24.0f + GlyphArrangement::getStringWidth (cx.art.fm (12.0f), u8 (q.t)) + 20.0f;
    float x = 259.0f - (an - 20.0f) / 2;
    for (const auto& q : l)
    {
        g.setColour (q.c); if (q.guion) { g.fillRect (x, 242.0f, 7.0f, 1.8f); g.fillRect (x + 10.0f, 242.0f, 7.0f, 1.8f); } else g.fillRect (x, 241.8f, 17.0f, 2.2f);
        const float w = GlyphArrangement::getStringWidth (cx.art.fm (12.0f), u8 (q.t)) + 2.0f; g.setColour (tinta::sepia.withAlpha (0.85f)); g.drawText (u8 (q.t), Rectangle<float> (x + 22.0f, 234, w + 4, 17), Justification::centredLeft, false); x += 24.0f + w + 18.0f;
    }
}
void Ficha::mouseMove (const MouseEvent& e)
{
    const auto gr = grafica(); const float c = gr.contains (e.position) ? e.position.x : -1.0f; const int z = campoFuente().contains (e.position) ? 1 : visto.engine == 1 && aviso().contains (e.position) ? 2 : 0;
    setMouseCursor (z > 0 ? MouseCursor::PointingHandCursor : c >= 0 ? MouseCursor::CrosshairCursor : MouseCursor::NormalCursor);
    setTooltip (z == 1 ? u8 ("El micr\xc3\xb3" "fono con el que grabaste la voz. Primero se quita su color y despu\xc3\xa9s se pone el del que elijas.") : z == 2 ? u8 ("Las curvas nuevas salen de las gr\xc3\xa1" "ficas oficiales de cada micr\xc3\xb3" "fono. La mezcla va a cambiar un poco: esc\xc3\xba" "chala.") : String());
    if (z != zona || std::abs (c - cursor) > 0.1f) { zona = z; cursor = c; repaint(); }
}
void Ficha::mouseExit (const MouseEvent&) { zona = 0; cursor = -1; repaint(); }
void Ficha::mouseDown (const MouseEvent& e)
{
    auto pon = [&] (const char* id, float v) { auto* q = cx.proc.apvts.getParameter (id); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); };
    if (visto.engine == 1 && aviso().contains (e.position)) { pon ("motor", 0); return; }
    if (! campoFuente().contains (e.position)) return;
    PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); static constexpr int orden[] { 0, 1, 2, 3, 5, 4, 6, 10, 11, 8, 7, 9, 12 };
    for (int i : orden) { m.addItem (i + 1, u8 (cap::sourceName (i)), true, i == visto.src); if (i == 0) m.addSeparator(); }
    const auto r = campoFuente().toNearestInt();
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (r)).withParentComponent (nullptr), [safe = Component::SafePointer<Ficha> (this)] (int k)
    {
        if (safe == nullptr || k <= 0) return;
        auto* q = safe->cx.proc.apvts.getParameter ("src"); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 ((float) (k - 1))); q->endChangeGesture();
    });
}

//==============================================================================
Esfera::Esfera (Ctx& x) : cx (x), ang (x, "ang", [this] { repaint(); }), mic (x, "mic", [this] { repaint(); }), pat (x, "pat", [this] { repaint(); })
{
    setBounds (Rectangle<int> (188, 188).withCentre (cEsfera.toInt())); setMouseCursor (MouseCursor::PointingHandCursor);
    setTooltip (u8 ("Hacia d\xc3\xb3nde oye el micr\xc3\xb3" "fono (diagrama publicado por su fabricante: negro 1 kHz, rojo 12 kHz) y la manecilla del \xc3\xa1ngulo. Arr\xc3\xa1strala para ponerlo de lado."));
    ang.empieza(); mic.empieza(); pat.empieza();
}
bool Esfera::hitTest (int x, int y) { return Point<int> (x, y).getDistanceFrom (getLocalBounds().getCentre()) < 92; }
void Esfera::paint (Graphics& g)
{
    const Point<float> c (94, 94); const int m = (int) mic.valor, pt = cap::usedPattern (m, (int) pat.valor); const float r0 = rPolar;
    auto curva = [&] (float f) { Path p; for (int i = -60; i <= 60; ++i) { const float d = jmax (-25.0f, cap::offAxisDb (m, pt, std::abs ((float) i) * 3.0f, f)), r = jmax (0.6f, r0 * (1.0f + d / 25.0f)); const auto q = polar (c, r, (float) i * 3.0f * pi / 180.0f); if (i == -60) p.startNewSubPath (q); else p.lineTo (q); } p.closeSubPath(); return p; };
    const auto a = curva (1000.0f), b = curva (12000.0f); g.setColour (Colour (0xff17514d).withAlpha (0.14f)); g.fillPath (a);
    g.setColour (tinta::rojo.withAlpha (0.8f)); g.strokePath (b, PathStrokeType (1.2f, PathStrokeType::curved)); g.setColour (tinta::sepia); g.strokePath (a, PathStrokeType (1.8f, PathStrokeType::curved));
    const float s = 2.0f * 64.0f / (float) jmax (1, cx.art.aguja.getWidth()); const auto z = asoma (cEsfera, 0.35f) - cEsfera + c;
    const auto t = AffineTransform::translation (-0.5f * (float) cx.art.aguja.getWidth(), -0.5f * (float) cx.art.aguja.getHeight()).scaled (s).rotated (ang.valor * pi / 180.0f);
    if (cx.art.aguja.isValid())
    {
        g.setImageResamplingQuality (Graphics::highResamplingQuality); g.setColour (Colours::black.withAlpha (0.28f)); g.drawImageTransformed (cx.art.aguja, t.translated (z.x + 1.5f, z.y + 3.0f), true);
        g.setOpacity (1.0f); g.drawImageTransformed (cx.art.aguja, t.translated (z.x, z.y));
    }
}
void Esfera::apunta (const MouseEvent& e)
{
    const auto d = e.position - Point<float> (94, 94); if (d.getDistanceFromOrigin() < 6) return;
    ang.pon01 (jlimit (0.0f, 90.0f, std::abs (std::atan2 (d.x * signo, -d.y)) * 180.0f / pi) / 90.0f);
}
void Esfera::mouseDown (const MouseEvent& e) { signo = e.position.x < 94 ? -1.0f : 1.0f; ang.abre(); if (e.getNumberOfClicks() < 2) apunta (e); }
void Esfera::mouseDrag (const MouseEvent& e) { apunta (e); }

//==============================================================================
Patrones::Patrones (Ctx& x) : cx (x), pat (x, "pat", [this] { repaint(); }), mic (x, "mic", [this] { repaint(); })
{
    setBounds (992, 254, 200, 60); pat.empieza(); mic.empieza();
}
int Patrones::cual (Point<float> p) const { for (int i = 0; i < 3; ++i) if ((p + getPosition().toFloat()).getDistanceFrom (cBoton[i]) < 29.0f) return i; return -1; }
void Patrones::paint (Graphics& g)
{
    const float s = pantalla (g); const auto& on = cx.art.encendido (s); const int m = (int) mic.valor, usado = cap::usedPattern (m, (int) pat.valor);
    for (int i = 0; i < 3; ++i)
    {
        const auto c = cBoton[i] - getPosition().toFloat(); const auto r = Rectangle<float> (54, 54).withCentre (c.translated (0, 1)); const bool hay = cap::hasPattern (m, i);
        if (i == usado || (i == encima && hay))
        {
            Graphics::ScopedSaveState ss (g); Path q; q.addEllipse (r); g.reduceClipRegion (q); g.addTransform (AffineTransform::translation ((float) -getX(), (float) -getY())); pega (g, on, s, i == usado ? 1.0f : 0.35f);
        }
        if (! hay) { g.setColour (tinta::noche.withAlpha (0.62f)); g.fillEllipse (r.reduced (7.0f)); }
    }
}
void Patrones::mouseMove (const MouseEvent& e)
{
    const int i = cual (e.position), m = (int) mic.valor; setMouseCursor (i >= 0 && cap::hasPattern (m, i) ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
    static const char* const t[] { "Cardioide: oye de frente y rechaza lo de atr\xc3\xa1s. Lo normal para una voz.", "Omni: oye parejo hacia todos lados y no engorda los graves al acercarse.", "Ocho: oye por delante y por detr\xc3\xa1s; es el que m\xc3\xa1s graves suma de cerca." };
    setTooltip (i < 0 ? String() : cap::hasPattern (m, i) ? u8 (t[i]) : u8 ("El micr\xc3\xb3" "fono de este sonido no tiene ese patr\xc3\xb3n."));
    if (i != encima) { encima = i; repaint(); }
}
void Patrones::mouseDown (const MouseEvent& e) { const int i = cual (e.position); if (i >= 0 && cap::hasPattern ((int) mic.valor, i)) pat.deUnaVez ((float) i); }

//==============================================================================
Estante::Estante (Ctx& x) : cx (x), mic (x, "mic", [] {}) { setBounds (14, 552, 1212, 202); setMouseCursor (MouseCursor::PointingHandCursor); mic.empieza(); luz[(size_t) jlimit (0, 7, (int) mic.valor)] = 1.0f; }
int Estante::cual (Point<float> p) const { for (int i = 0; i < 8; ++i) if (nicho (i).withBottom (750).expanded (4, 6).contains (p + getPosition().toFloat())) return i; return -1; }
void Estante::paint (Graphics& g)
{
    const float s = pantalla (g); const auto& on = cx.art.encendido (s); const auto o = getPosition().toFloat();
    for (int i = 0; i < 8; ++i)
        if (luz[(size_t) i] > 0.004f)
        {
            Graphics::ScopedSaveState ss (g); const auto r = nicho (i).translated (-o.x, -o.y); g.reduceClipRegion (r.expanded (4.75f, 9.0f).withBottom (164.0f).getSmallestIntegerContainer());
            g.addTransform (AffineTransform::translation (-o.x, -o.y)); pega (g, on, s, jmin (1.0f, luz[(size_t) i]));
        }
    g.setFont (cx.art.fv (16.5f));
    for (int i = 0; i < 8; ++i)
    {
        const float l = luz[(size_t) i]; g.setColour (tinta::sepia.interpolatedWith (tinta::rojo, l));
        g.drawText (u8 (cap::profileName (i)), Rectangle<float> (112, 22).withCentre (Point<float> (94.0f + 149.5f * (float) i, 734.0f) - o), Justification::centred, false);
    }
}
void Estante::tick (float seg)
{
    const int sel = (int) mic.valor;
    for (int i = 0; i < 8; ++i)
    {
        const float meta = i == sel ? 1.0f : i == encima ? 0.45f : 0.0f; auto& l = luz[(size_t) i]; if (std::abs (meta - l) < 0.002f) continue;
        const float d = meta - l; l = std::abs (d) < 0.02f ? meta : l + d * (1.0f - std::exp (-seg / 0.09f)); repaint (nicho (i).translated ((float) -getX(), (float) -getY()).expanded (6, 10).withBottom (200).getSmallestIntegerContainer());
    }
}
void Estante::mouseMove (const MouseEvent& e)
{
    encima = cual (e.position); setTooltip (encima < 0 ? String() : u8 (cap::profileName (encima)) + " (" + u8 (cap::profileStyle (encima)) + "). " + u8 (cap::profileText (encima)) + ".");
}
void Estante::mouseDown (const MouseEvent& e) { const int i = cual (e.position); if (i >= 0) mic.deUnaVez ((float) i); }

//==============================================================================
Joya::Joya (Ctx& x, const char* id, Point<float> centro, float radio) : cx (x), p (x, id, [this] { repaint(); }), r (radio)
{
    setBounds (Rectangle<int> (roundToInt (2 * radio) + 20, roundToInt (2 * radio) + 16).withCentre (centro.toInt())); c = centro - getPosition().toFloat(); setMouseCursor (MouseCursor::PointingHandCursor); p.empieza();
}
void Joya::paint (Graphics& g)
{
    if (p.valor < 0.5f) return;
    const float s = pantalla (g); Graphics::ScopedSaveState ss (g); Path q; q.addEllipse (Rectangle<float> (2 * r + 11, 2 * r + 11).withCentre (c)); g.reduceClipRegion (q);
    g.addTransform (AffineTransform::translation ((float) -getX(), (float) -getY())); pega (g, cx.art.encendido (s), s);
}

//==============================================================================
Presets::Presets (Ctx& x) : cx (x) { setBounds (466, 6, 338, 42); setMouseCursor (MouseCursor::PointingHandCursor); setTooltip (u8 ("Sonidos listos y tama\xc3\xb1o de la ventana. Tu micr\xc3\xb3" "fono no cambia al elegir uno.")); }
void Presets::tick() { if (const int n = cx.proc.getCurrentProgram(); n != visto) { visto = n; repaint(); } }
void Presets::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (8, 7); g.setColour (tinta::sepia); g.setFont (cx.art.ft (20.0f)); g.drawText (cx.proc.getProgramName (cx.proc.getCurrentProgram()), r.reduced (30, 0).translated (0, -1), Justification::centred);
    for (int k : { -1, 1 })
    {
        const float x = k < 0 ? r.getX() + 14.0f : r.getRight() - 14.0f, y = r.getCentreY(); Path q; q.addTriangle (x + 4.5f * (float) k, y, x - 4.0f * (float) k, y - 6.0f, x - 4.0f * (float) k, y + 6.0f);
        g.setColour (encima == k ? tinta::rojo : tinta::sepiaClara); g.fillPath (q);
    }
}
void Presets::mouseMove (const MouseEvent& e) { const int z = e.x < 40 ? -1 : e.x > getWidth() - 40 ? 1 : 0; if (z != encima) { encima = z; repaint(); } }
void Presets::mouseDown (const MouseEvent& e)
{
    const int n = cx.proc.getNumPrograms(), a = cx.proc.getCurrentProgram();
    if (e.x < 40 || e.x > getWidth() - 40) { cx.proc.setCurrentProgram ((a + (e.x < 40 ? n - 1 : 1)) % n); cx.proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withProgramChanged (true)); return; }
    PopupMenu m, v; m.setLookAndFeel (&getLookAndFeel()); v.setLookAndFeel (&getLookAndFeel());
    for (int i = 0; i < n; ++i) m.addItem (i + 1, cx.proc.getProgramName (i), true, i == a);
    for (int t : { 75, 100, 125, 150, 175, 200 }) v.addItem (1000 + t, String (t) + " %");
    const bool v1 = cx.proc.settings().engine == 1;
    m.addSeparator(); m.addSubMenu (u8 ("Tama\xc3\xb1o de la ventana"), v); m.addItem (900, u8 ("Usar el sonido de la versi\xc3\xb3n 1"), true, v1);
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (getLocalBounds())), [safe = Component::SafePointer<Presets> (this), v1] (int k)
    {
        if (safe == nullptr || k <= 0) return;
        if (k > 1000) { if (safe->tamano) safe->tamano (k - 1000); return; }
        if (k == 900) { auto* q = safe->cx.proc.apvts.getParameter ("motor"); q->beginChangeGesture(); q->setValueNotifyingHost (v1 ? 0.0f : 1.0f); q->endChangeGesture(); return; }
        safe->cx.proc.setCurrentProgram (k - 1); safe->cx.proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withProgramChanged (true)); safe->tick();
    });
}

//==============================================================================
static String porciento (float v) { return String (roundToInt (v)) + " %"; }
Gabinete::Gabinete (Ctx c)
    : cx (c), presets (cx), nivelar (cx, "auto", { 1040, 27 }, 13), encendido (cx, "power", { 1192, 27 }, 15), nicho (cx), regla (cx), ficha (cx), esfera (cx), patrones (cx), estante (cx),
      cantidad (cx, "amt", { sitios[0].x, sitios[0].y }, sitios[0].r, porciento), electronica (cx, "sat", { sitios[1].x, sitios[1].y }, sitios[1].r, [] (float v) { return v < 0.5f ? String ("Apagada") : porciento (v); }),
      correccion (cx, "corr", { sitios[2].x, sitios[2].y }, sitios[2].r, porciento),
      graves (cx, "cut", { sitios[3].x, sitios[3].y }, sitios[3].r, [] (float v) { static const char* const t[] { "Sin corte", "40 Hz", "80 Hz", "120 Hz" }; return String (t[jlimit (0, 3, roundToInt (v))]); }),
      salida (cx, "out", { sitios[4].x, sitios[4].y }, sitios[4].r, [] (float v) { return (v > 0.04f ? "+" : v < -0.04f ? u8 ("\xe2\x88\x92") : String()) + String (std::abs (v), 1) + " dB"; })
{
    setSize (W, H); setOpaque (true);
    cantidad.setTooltip (u8 ("Cu\xc3\xa1nto se parece al micr\xc3\xb3" "fono elegido. 100 % es la respuesta tal como la publica su fabricante; m\xc3\xa1s de 100 la exagera."));
    electronica.setTooltip (u8 ("La v\xc3\xa1lvula o el transistor y el transformador. A 100 % distorsiona lo mismo que el micr\xc3\xb3" "fono de verdad (poco); hacia 200 % es como cantarle encima."));
    correccion.setTooltip (u8 ("Cu\xc3\xa1nto se quita del color de tu micr\xc3\xb3" "fono antes de poner el otro."));
    graves.setTooltip (u8 ("Corte de graves para golpes de aire y ruidos bajos."));
    salida.setTooltip (u8 ("Volumen de salida.")); nivelar.setTooltip (u8 ("Nivelar: la voz suena igual de fuerte con cualquier micr\xc3\xb3" "fono, para comparar sin enga\xc3\xb1os."));
    encendido.setTooltip (u8 ("Encendido. Ap\xc3\xa1galo para comparar con tu voz original."));
    for (Component* q : { (Component*) &presets, (Component*) &nivelar, (Component*) &encendido, (Component*) &nicho, (Component*) &regla, (Component*) &ficha, (Component*) &esfera, (Component*) &patrones, (Component*) &estante,
                          (Component*) &cantidad, (Component*) &electronica, (Component*) &correccion, (Component*) &graves, (Component*) &salida }) addAndMakeVisible (q);
}
void Gabinete::tick (float seg)
{
    const bool v2 = cx.proc.settings().engine == 2;
    if (v2 != nuevo) { nuevo = v2; for (Component* q : { (Component*) &regla, (Component*) &esfera, (Component*) &patrones }) { q->setAlpha (v2 ? 1.0f : 0.35f); q->setInterceptsMouseClicks (v2, v2); } nicho.setInterceptsMouseClicks (v2, v2); }
    presets.tick(); nicho.tick (seg); ficha.tick(); estante.tick (seg);
}
void Gabinete::paint (Graphics& g)
{
    const float s = pantalla (g); if (fijo.isNull() || std::abs (s - hecha) > 1.0e-4f) placa (s);
    pega (g, fijo, s);
}
// todo lo que no se mueve: la foto del mueble y lo impreso encima (escalas, nombres, la cuadricula del papel)
void Gabinete::placa (float s)
{
    fijo = cx.art.mueble (s).createCopy(); hecha = s; Graphics g (fijo); g.addTransform (AffineTransform::scale (s)); const auto& a = cx.art;
    // escalas de las perillas
    for (int k = 0; k < 5; ++k)
    {
        const auto& q = sitios[k]; const auto c = asoma ({ q.x, q.y }, 0.12f); g.setColour (tinta::sepia);
        const int n = k == 0 || k == 1 ? 40 : k == 2 ? 20 : k == 3 ? 3 : 24, gr = k == 0 || k == 1 ? 10 : k == 2 ? 5 : k == 3 ? 1 : 6;
        for (int i = 0; i <= n; ++i) { const bool m = i % gr == 0, h = k != 3 && i % (gr / 2 > 0 ? gr / 2 : 1) == 0; rayas (g, c, q.r - (m ? 8.5f : h ? 6.5f : 5.0f), q.r - 2.2f, angDe ((float) i / (float) n), m ? 1.6f : 0.8f); }
        static const char* const t[5][5] { { "0", "50", "100", "150", "200" }, { "0", "50", "100", "150", "200" }, { "0", "25", "50", "75", "100" }, { "0", "40", "80", "120", "" }, { "12", "6", "0", "6", "12" } };
        const float pf = k == 0 ? 12.5f : 10.5f; g.setFont (a.fb (pf)); const int nt = k == 3 ? 4 : 5;
        for (int i = 0; i < nt; ++i) { const auto p = polar (c, q.r - (k == 0 ? 17.0f : 14.6f), angDe ((float) i / (float) (nt - 1))); String x = t[k][i]; if (k == 4) x = (i < 2 ? u8 ("\xe2\x88\x92") : i > 2 ? String ("+") : String()) + x; g.drawText (x, Rectangle<float> (34, 14).withCentre (p), Justification::centred, false); }
        incrustado (g, u8 (q.nombre), Rectangle<float> (160, 20).withCentre ({ q.x, 506 }), a.fv (16.0f), Justification::centred);
    }
    incrustado (g, "Nivelar", { 900, 17, 120, 20 }, a.fv (16.0f), Justification::centredRight); incrustado (g, "Encendido", { 1050, 17, 120, 20 }, a.fv (16.0f), Justification::centredRight);
    // la regla
    {
        const auto e = cx.proc.apvts.getParameter ("dist"); const float y = asoma ({ 0, 509 }, 0.32f).y;
        for (int d : { 3, 4, 5, 6, 7, 8, 9, 10, 12, 14, 16, 18, 20, 25, 30, 35, 40, 45, 50, 60, 70, 80, 90, 100 })
        {
            const float x = 28.0f + Regla::xDe (e->convertTo0to1 ((float) d)); const bool m = d == 3 || d == 5 || d == 10 || d == 20 || d == 50 || d == 100;
            g.setColour (d == 20 ? tinta::rojo : tinta::sepia); g.fillRect (x - 0.6f, y - 12.0f, m ? 1.4f : 0.8f, m ? 9.0f : 6.0f);
            if (m) { g.setFont (a.fb (11.5f)); g.drawText (String (d), Rectangle<float> (40, 14).withCentre ({ x, y + 5.0f }), Justification::centred, false); }
        }
        g.setColour (tinta::sepiaClara); g.setFont (a.fm (11.0f)); g.drawText ("cm", Rectangle<float> (30, 14).withCentre ({ 28.0f + Regla::xDe (0.915f), y + 5.0f }), Justification::centred, false);
    }
    // la esfera del angulo
    {
        const auto c = cEsfera; g.setColour (tinta::sepia.withAlpha (0.30f)); for (int i = 0; i < 5; ++i) { const float r = rPolar * (1.0f - (float) i / 5.0f); g.drawEllipse (Rectangle<float> (2 * r, 2 * r).withCentre (c), i == 0 ? 1.2f : 0.7f); }
        for (int i = 0; i < 12; ++i) rayas (g, c, 6, rPolar, (float) i * pi / 6.0f, 0.6f);
        g.setColour (tinta::sepia); for (int i = -18; i <= 18; ++i) { const bool m = i % 3 == 0; rayas (g, c, m ? 53.0f : 55.0f, 58.0f, (float) i * 5.0f * pi / 180.0f, m ? 1.3f : 0.7f); }
        g.setFont (a.fb (9.5f)); for (int i : { -90, -60, -30, 0, 30, 60, 90 }) g.drawText (String (std::abs (i)), Rectangle<float> (24, 12).withCentre (polar (c, 65.0f, (float) i * pi / 180.0f)), Justification::centred, false);
        g.setFont (a.fm (9.5f)); g.setColour (tinta::sepiaClara); g.drawText (u8 ("5 dB por c\xc3\xadrculo"), Rectangle<float> (90, 12).withCentre ({ c.x, c.y + 59.5f }), Justification::centred, false);
    }
    // el papel: letra chica y cuadricula
    {
        Graphics::ScopedSaveState ss (g); g.addTransform (AffineTransform::translation (440.0f, 62.0f)); const auto r = Ficha::grafica(); g.setColour (tinta::sepiaClara); g.setFont (a.fv (14.0f));
        g.drawText ("Grabado con", Rectangle<float> (30, 12, 180, 16), Justification::centredLeft); g.drawText ("Suena como", Rectangle<float> (268, 12, 180, 16), Justification::centredLeft);
        g.setColour (tinta::sepiaClara.withAlpha (0.8f)); g.drawArrow ({ 238.0f, 42.0f, 258.0f, 42.0f }, 1.2f, 6.0f, 6.0f);
        for (int f : { 20, 30, 40, 50, 60, 70, 80, 90, 100, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000, 20000 })
        {
            const bool m = f == 20 || f == 50 || f == 100 || f == 200 || f == 500 || f == 1000 || f == 2000 || f == 5000 || f == 10000 || f == 20000; const float x = Ficha::xHz ((float) f);
            g.setColour (Colour (0xff5b8f86).withAlpha (m ? 0.55f : 0.26f)); g.fillRect (x - 0.4f, r.getY(), m ? 0.9f : 0.7f, r.getHeight());
            if (m) { g.setColour (tinta::sepiaClara); g.setFont (a.fm (11.0f)); g.drawText (f < 1000 ? String (f) : String (f / 1000) + " k", Rectangle<float> (36, 12).withCentre ({ x, r.getBottom() + 8.0f }), Justification::centred, false); }
        }
        for (int d = -18; d <= 12; d += 2)
        {
            const float y = Ficha::yDb ((float) d); const bool m = d % 6 == 0; g.setColour (d == 0 ? tinta::sepia.withAlpha (0.55f) : Colour (0xff5b8f86).withAlpha (m ? 0.55f : 0.20f)); g.fillRect (r.getX(), y - 0.4f, r.getWidth(), d == 0 ? 1.1f : 0.8f);
            if (m) { g.setColour (tinta::sepiaClara); g.setFont (a.fm (11.0f)); g.drawText ((d > 0 ? "+" : d < 0 ? u8 ("\xe2\x88\x92") : String()) + String (std::abs (d)), Rectangle<float> (12, y - 7, 30, 14), Justification::centredRight, false); }
        }
    }
}
} // namespace capui

//==============================================================================
TopCapsulaEditor::TopCapsulaEditor (TopCapsulaProcessor& p)
    : AudioProcessorEditor (p), proc (p), look (art), gabinete (capui::Ctx { p, art }), globos (this, 600)
{
    const int w = jlimit (W * 6 / 10, W * 2, proc.viewW.load());      // antes de poner los limites, que ya mueven el tamano
    setLookAndFeel (&look); globos.setLookAndFeel (&look); setOpaque (true); addAndMakeVisible (gabinete);
    gabinete.presets.tamano = [this] (int t) { setSize (W * t / 100, H * t / 100); };
    setResizable (true, true); setResizeLimits (W * 6 / 10, H * 6 / 10, W * 2, H * 2); getConstrainer()->setFixedAspectRatio ((double) W / H);
    setSize (w, roundToInt ((double) w * H / W));
    gabinete.tick (0.0f); antes = Time::getMillisecondCounter(); startTimerHz (30);
}
TopCapsulaEditor::~TopCapsulaEditor() { stopTimer(); globos.setLookAndFeel (nullptr); setLookAndFeel (nullptr); }
void TopCapsulaEditor::resized()
{
    proc.viewW.store (getWidth()); gabinete.setTransform (AffineTransform::scale ((float) getWidth() / (float) W, (float) getHeight() / (float) H));
}
void TopCapsulaEditor::timerCallback()
{
    const auto t = Time::getMillisecondCounter(); const float seg = jlimit (0.0f, 0.1f, (float) (t - antes) * 0.001f); antes = t; gabinete.tick (seg);
}
