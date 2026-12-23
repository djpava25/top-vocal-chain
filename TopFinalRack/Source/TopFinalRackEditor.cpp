#include "TopFinalRackEditor.h"
#include "Presets.h"

using juce::String; using juce::Colour; using juce::Rectangle;
static String U (const char* t) { return String::fromUTF8 (t); }
static const char* const finIds[14] { "k_in", "k_rep", "k_knee", "l_in", "l_push", "l_ceil", "l_att", "l_rel", "l_link", "l_style", "o_match", "o_dither", "o_target", "" };
static const Colour kAmbar (0xffffa53a), kClaro (0xffe4e2da), kGris (0xff8d8f92), kVerde (0xff8ff0c0);

Colour TopFinalRackEditor::colorDe (int t) { static const juce::uint32 c[tfr::kTipos] { 0xff303236, 0xff63b9c9, 0xff4f8a5e, 0xff2f86a6, 0xffc9c6bd, 0xffd2b27c, 0xff5f86d8, 0xffc0303c, 0xffe6d3a4, 0xffe0761e, 0xffb9bec5, 0xffd08a4e, 0xff7f9cc0 }; return Colour (c[juce::jlimit (0, tfr::kTipos - 1, t)]); }

// ============================================================================================ menus oscuros
struct TopFinalRackEditor::Estilo : juce::LookAndFeel_V4
{
    explicit Estilo (Arte& a) : arte_ (a) { setColour (juce::PopupMenu::backgroundColourId, Colour (0xff17181a)); setColour (juce::PopupMenu::textColourId, kClaro); setColour (juce::PopupMenu::headerTextColourId, kAmbar); setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (0xff3a2c18)); setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white); setColour (juce::TextEditor::backgroundColourId, Colour (0xff0b0c0d)); setColour (juce::TextEditor::textColourId, kClaro); setColour (juce::TextEditor::outlineColourId, Colour (0xff45474b)); setColour (juce::TextEditor::focusedOutlineColourId, kAmbar); setColour (juce::CaretComponent::caretColourId, kAmbar); }
    juce::Font getPopupMenuFont() override { return arte_.letra (17.0f * tam, 5); }
    void getIdealPopupMenuItemSize (const String& t, bool sep, int, int& w, int& h) override { if (sep) { w = 50; h = (int) (9 * tam); return; } w = juce::GlyphArrangement::getStringWidthInt (getPopupMenuFont(), t) + (int) (52 * tam); h = (int) (25 * tam); }
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override { g.fillAll (Colour (0xff17181a)); g.setColour (Colour (0xff45474b)); g.drawRect (0, 0, w, h); }
    Arte& arte_; float tam = 1.0f;
};

// ============================================================================================ biblioteca
class TopFinalRackEditor::Biblioteca : public juce::Component
{
public:
    explicit Biblioteca (TopFinalRackEditor& e) : ed (e) { static const int orden[4][5] { { tfr::tPeq, tfr::tLcr, tfr::tSeq, tfr::tBax, 0 }, { tfr::tBus, tfr::tVmu, tfr::tOpt, tfr::tDbr, tfr::tMul }, { tfr::tCin, tfr::tTub, 0, 0, 0 }, { tfr::tMid, 0, 0, 0, 0 } }; float y = 4; for (int g = 0; g < 4; ++g) { grupos.push_back ({ U (tfr::grupoDe (g)), y }); y += 20; int k = 0; for (int t : orden[g]) if (t) { cosas.push_back ({ t, k % 2 == 0 ? 0.0f : 78.0f, y + (float) (k / 2) * 134.0f }); ++k; } y += 134.0f * (float) ((k + 1) / 2) + 4; } total = y; }
    void paint (juce::Graphics& g) override
    {
        const float s = ed.s; g.reduceClipRegion (getLocalBounds());
        for (auto& [n, y] : grupos) { const auto r = Rectangle<float> (4 * s, (y - des) * s, (float) getWidth() - 8 * s, 18 * s); if (r.getBottom() < 0 || r.getY() > (float) getHeight()) continue; g.setFont (ed.arte.letra (11.5f * s, 7)); g.setColour (kAmbar.withAlpha (0.85f)); g.drawText (n, r, juce::Justification::centred, false); }
        const float pf = g.getInternalContext().getPhysicalPixelScaleFactor();
        for (size_t i = 0; i < cosas.size(); ++i)
        {
            auto& c = cosas[i]; const float x = c.x * s, y = (c.y - des) * s, w = 76 * s; if (y > (float) getHeight() || y + 134 * s < 0) continue; const bool h = (int) i == sobre; const int al = juce::roundToInt (106.0f * s * pf * (h ? 1.05f : 1.0f)); const auto& im = ed.arte.mini (tfr::ficha (c.tipo).clave, al); const float iw = (float) im.getWidth() / pf, ih = (float) im.getHeight() / pf, ix = x + (w - iw) * 0.5f, iy = y + 5 * s - (h ? 2.6f * s : 0);
            juce::Path sombra; sombra.addRoundedRectangle (ix + iw * 0.10f, iy + ih * 0.10f, iw * 0.94f, ih * 0.92f, 3 * s); juce::DropShadow (juce::Colours::black.withAlpha (h ? 0.75f : 0.6f), juce::roundToInt (9 * s), { juce::roundToInt (3 * s), juce::roundToInt (4 * s) }).drawForPath (g, sombra);
            g.setOpacity (1.0f); g.drawImageTransformed (im, juce::AffineTransform::scale (1.0f / pf).translated (ix, iy)); g.setFont (ed.arte.letra (12.0f * s)); g.setColour (h ? juce::Colours::white : kClaro.withAlpha (0.86f)); g.drawText (U (tfr::ficha (c.tipo).nombre), Rectangle<float> (x, y + 113 * s, w, 16 * s), juce::Justification::centred, false);
        }
        const float vis = (float) getHeight() / s; if (total > vis) { const float h = vis / total * vis; g.setColour (juce::Colours::white.withAlpha (0.16f)); g.fillRoundedRectangle ((float) getWidth() - 4 * s, des / total * vis * s, 2.6f * s, h * s, 1.3f * s); }
    }
    int en (juce::Point<int> p) const { const float s = ed.s, x = (float) p.x / s, y = (float) p.y / s + des; for (size_t i = 0; i < cosas.size(); ++i) if (Rectangle<float> (cosas[i].x, cosas[i].y, 76, 130).contains (x, y)) return (int) i; return -1; }
    void mouseMove (const juce::MouseEvent& e) override { const int k = en (e.getPosition()); if (k != sobre) { sobre = k; repaint(); setMouseCursor (k >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); setHelpText ({}); if (k >= 0) ed.aviso (U (tfr::ficha (cosas[(size_t) k].tipo).nombre) + "  " + U (tfr::ficha (cosas[(size_t) k].tipo).titulo)); } }
    void mouseExit (const juce::MouseEvent&) override { sobre = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { cogido = en (e.getPosition()); movio = false; }
    void mouseDrag (const juce::MouseEvent& e) override { if (cogido < 0) return; if (! movio && e.getDistanceFromDragStart() < 6) return; movio = true; ed.arrastra (-1, cosas[(size_t) cogido].tipo, e.getEventRelativeTo (&ed).getPosition(), false); }
    void mouseUp (const juce::MouseEvent& e) override { if (cogido < 0) return; const int t = cosas[(size_t) cogido].tipo; cogido = -1; if (movio) ed.arrastra (-1, t, e.getEventRelativeTo (&ed).getPosition(), true); else if (e.getNumberOfClicks() < 2) ed.anade (t); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { const float mx = std::max (0.0f, total - (float) getHeight() / ed.s); const float n = juce::jlimit (0.0f, mx, des - w.deltaY * 260.0f); if (std::abs (n - des) > 0.01f) { des = n; sobre = -1; repaint(); } }
private:
    struct Cosa { int tipo; float x, y; }; TopFinalRackEditor& ed; std::vector<Cosa> cosas; std::vector<std::pair<String, float>> grupos; float des = 0, total = 0; int sobre = -1, cogido = -1; bool movio = false;
};

// ============================================================================================ el nombre del aparato, sobre su espacio
class TopFinalRackEditor::Campo : public juce::Component
{
public:
    Campo (TopFinalRackEditor& e, int k) : ed (e), esp_ (k) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        const float s = ed.s; const int t = ed.proc.tipo (esp_); const auto& f = tfr::ficha (t); auto r = getLocalBounds().toFloat().reduced (6 * s, 0); const auto c = t ? kClaro : kGris; g.setColour (sobre ? juce::Colours::white : c); g.setFont (ed.arte.letra (13.0f * s)); const String n = t ? U (f.nombre) : U ("Elegir aparato"); g.drawText (n, r, juce::Justification::centredLeft, false);
        if (t) { const float w = juce::GlyphArrangement::getStringWidth (ed.arte.letra (13.0f * s), n) + 6 * s; g.setColour (kGris); g.setFont (ed.arte.letra (10.5f * s, 5)); g.drawText (U (f.titulo), r.withTrimmedLeft (w).withTrimmedRight (12 * s), juce::Justification::centredLeft, true); }
        juce::Path p; const float x = r.getRight() - 4 * s, y = r.getCentreY(); p.addTriangle (x - 3.6f * s, y - 1.8f * s, x + 3.6f * s, y - 1.8f * s, x, y + 2.6f * s); g.setColour (sobre ? kAmbar : kGris); g.fillPath (p);
    }
    void mouseEnter (const juce::MouseEvent&) override { sobre = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { sobre = false; repaint(); }
    void mouseDown (const juce::MouseEvent&) override { movio = false; }
    void mouseDrag (const juce::MouseEvent& e) override { if (ed.proc.tipo (esp_) == 0 || (! movio && e.getDistanceFromDragStart() < 6)) return; movio = true; ed.arrastra (esp_, ed.proc.tipo (esp_), e.getEventRelativeTo (&ed).getPosition(), false); }
    void mouseUp (const juce::MouseEvent& e) override { if (movio) ed.arrastra (esp_, ed.proc.tipo (esp_), e.getEventRelativeTo (&ed).getPosition(), true); else ed.menuAparato (esp_, *this); movio = false; }
private:
    TopFinalRackEditor& ed; int esp_; bool sobre = false, movio = false;
};
class TopFinalRackEditor::Pie : public juce::Component
{
public:
    Pie (TopFinalRackEditor& e, int k) : ed (e), esp_ (k) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        const float s = ed.s; const int t = ed.proc.tipo (esp_); auto r = getLocalBounds().toFloat(); g.setFont (ed.arte.letra (13.0f * s, 7)); g.setColour (kGris); g.drawText (String (esp_ + 1), r.withWidth (30 * s), juce::Justification::centred, false); g.setColour (t ? colorDe (t) : Colour (0xff2a2b2e)); g.fillRoundedRectangle (32 * s, r.getCentreY() - 5 * s, 3 * s, 10 * s, 1.5f * s);
        g.setFont (ed.arte.letra (12.0f * s)); g.setColour (t ? kClaro.withAlpha (0.8f) : kGris.withAlpha (0.6f)); g.drawText (t ? U (tfr::ficha (t).titulo) : U ("libre"), r.withTrimmedLeft (42 * s).withTrimmedRight (30 * s), juce::Justification::centredLeft, true); g.setColour (kGris.withAlpha (0.7f)); for (int i = 0; i < 3; ++i) for (int j = 0; j < 2; ++j) g.fillEllipse (r.getRight() - (22 - 6 * (float) i) * s, r.getCentreY() + (-3.6f + 5.2f * (float) j) * s, 2 * s, 2 * s);
    }
    void mouseDown (const juce::MouseEvent&) override { movio = false; }
    void mouseDrag (const juce::MouseEvent& e) override { if (ed.proc.tipo (esp_) == 0 || (! movio && e.getDistanceFromDragStart() < 6)) return; movio = true; ed.arrastra (esp_, ed.proc.tipo (esp_), e.getEventRelativeTo (&ed).getPosition(), false); }
    void mouseUp (const juce::MouseEvent& e) override { if (movio) ed.arrastra (esp_, ed.proc.tipo (esp_), e.getEventRelativeTo (&ed).getPosition(), true); movio = false; }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY; ac += d; if (std::abs (ac) > 0.12f) { ed.ve (ed.primero + (ac > 0 ? -1 : 1)); ac = 0; } }
private:
    TopFinalRackEditor& ed; int esp_; bool movio = false; float ac = 0;
};

// ============================================================================================ un espacio libre: tocar para elegir
class TopFinalRackEditor::Hueco : public juce::Component
{
public:
    Hueco (TopFinalRackEditor& e, int k) : ed (e), esp_ (k) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        const float s = ed.s; const auto c = juce::Point<float> ((float) getWidth() * 0.5f, 316 * s); const float R = 26 * s; g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillEllipse (Rectangle<float> (R * 2, R * 2).withCentre (c)); g.setColour (sobre ? kAmbar : kGris.withAlpha (0.75f)); g.drawEllipse (Rectangle<float> (R * 2, R * 2).withCentre (c), 1.6f * s); g.fillRoundedRectangle (Rectangle<float> (20 * s, 2.4f * s).withCentre (c), 1.2f * s); g.fillRoundedRectangle (Rectangle<float> (2.4f * s, 20 * s).withCentre (c), 1.2f * s);
        g.setFont (ed.arte.letra (14.0f * s)); g.setColour (sobre ? kClaro : kGris); g.drawText (U ("Elegir aparato"), Rectangle<float> (0, c.y + 34 * s, (float) getWidth(), 20 * s), juce::Justification::centred, false);
    }
    void mouseEnter (const juce::MouseEvent&) override { sobre = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { sobre = false; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition())) ed.menuAparato (esp_, *ed.esp[(size_t) esp_].campo); }
private:
    TopFinalRackEditor& ed; int esp_; bool sobre = false;
};

// ============================================================================================ mapa: los ocho espacios de un vistazo
class TopFinalRackEditor::Mapa : public juce::Component
{
public:
    explicit Mapa (TopFinalRackEditor& e) : ed (e) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        const float s = ed.s, y = (float) getHeight() * 0.5f; g.setFont (ed.arte.letra (10.5f * s)); g.setColour (kGris); g.drawText ("CADENA", Rectangle<float> (12 * s, 0, 50 * s, (float) getHeight()), juce::Justification::centredLeft, false);
        const auto v = Rectangle<float> ((62 + 28.0f * (float) ed.primero - 3) * s, y - 10.5f * s, (28.0f * (float) ed.visibles + 1) * s, 21 * s); g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillRoundedRectangle (v, 4 * s); g.setColour (juce::Colours::white.withAlpha (0.30f)); g.drawRoundedRectangle (v, 4 * s, 1.0f);
        for (int i = 0; i < tfr::kEspacios; ++i) { const int t = ed.proc.tipo (i); const bool on = ed.proc.param (TopFinalRackProcessor::idOn (i).toRawUTF8()) > 0.5f; const auto r = Rectangle<float> ((62 + 28.0f * (float) i) * s, y - 7 * s, 23 * s, 14 * s); g.setColour (t ? colorDe (t).withMultipliedBrightness (on ? 1.0f : 0.4f) : Colour (0xff242528)); g.fillRoundedRectangle (r, 2.5f * s); g.setColour (t && on ? juce::Colours::black.withAlpha (0.8f) : kGris); g.setFont (ed.arte.letra (10.5f * s)); g.drawText (String (i + 1), r, juce::Justification::centred, false); }
    }
    void mouseDown (const juce::MouseEvent& e) override { const int k = (int) std::floor (((float) e.x / ed.s - 62) / 28); if (k >= 0 && k < tfr::kEspacios) ed.ve (k < ed.primero ? k : (k >= ed.primero + ed.visibles ? k - ed.visibles + 1 : ed.primero)); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { ac += w.deltaY + w.deltaX; if (std::abs (ac) > 0.12f) { ed.ve (ed.primero + (ac > 0 ? -1 : 1)); ac = 0; } }
private:
    TopFinalRackEditor& ed; float ac = 0;
};

// ============================================================================================ globo de ayuda, fantasma de arrastre y dialogo
class TopFinalRackEditor::Globo : public juce::Component
{
public:
    explicit Globo (TopFinalRackEditor& e) : ed (e) { setInterceptsMouseClicks (false, false); }
    void muestra (Rectangle<int> z, const String& n, const String& v, const String& a, bool moviendo = false) { const bool mismo = n == nombre && z == zona && isVisible(); if (! mismo || moviendo) { desde = ed.reloj; if (texto.isNotEmpty()) texto = {}; } ayuda_ = a; if (mismo && v == valor && ! moviendo) return; nombre = n; valor = v; zona = z; coloca(); setVisible (true); toFront (false); repaint(); }
    void reloj() { if (isVisible() && texto.isEmpty() && ayuda_.isNotEmpty() && ed.reloj - desde > 750) { texto = ayuda_; coloca(); repaint(); } }
    void paint (juce::Graphics& g) override
    {
        const float s = ed.s; auto r = getLocalBounds().toFloat().reduced (1); g.setColour (Colour (0xf2141517)); g.fillRoundedRectangle (r, 6 * s); g.setColour (Colour (0xff4b4d52)); g.drawRoundedRectangle (r, 6 * s, 1.0f); r.reduce (10 * s, 7 * s); auto l = r.removeFromTop (20 * s); g.setFont (ed.arte.letra (13.5f * s)); g.setColour (kGris.brighter (0.4f)); g.drawText (nombre, l, juce::Justification::centredLeft, false); g.setFont (ed.arte.letra (17.0f * s)); g.setColour (kAmbar); g.drawText (valor, l, juce::Justification::centredRight, false);
        if (texto.isNotEmpty()) { r.removeFromTop (3 * s); g.setFont (ed.arte.letra (13.5f * s, 5)); g.setColour (kClaro.withAlpha (0.9f)); g.drawFittedText (texto, r.toNearestInt(), juce::Justification::topLeft, 4, 1.0f); }
    }
private:
    void coloca()
    {
        const float s = ed.s; const float wn = juce::GlyphArrangement::getStringWidth (ed.arte.letra (13.5f * s), nombre) + juce::GlyphArrangement::getStringWidth (ed.arte.letra (17.0f * s), valor) + 38 * s; float w = std::max (wn, 118 * s), h = 34 * s;
        if (texto.isNotEmpty()) { w = std::max (w, 236 * s); juce::AttributedString a; a.append (texto, ed.arte.letra (13.5f * s, 5)); juce::TextLayout t; t.createLayout (a, w - 22 * s); h += t.getHeight() + 8 * s; }
        int x = zona.getCentreX() - (int) (w * 0.5f), y = zona.getY() - (int) h - (int) (4 * s); if (y < 2) y = zona.getBottom() + (int) (4 * s); x = juce::jlimit (4, std::max (4, ed.getWidth() - (int) w - 4), x); setBounds (x, y, (int) w, (int) h);
    }
    TopFinalRackEditor& ed; String nombre, valor, texto, ayuda_; Rectangle<int> zona; double desde = 0;
};
class TopFinalRackEditor::Fantasma : public juce::Component
{
public:
    explicit Fantasma (TopFinalRackEditor& e) : ed (e) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        const float s = ed.s, pf = g.getInternalContext().getPhysicalPixelScaleFactor(); if (meta >= 0) { const auto r = ed.R (ed.xEspacios() + 236.0f * (float) (meta - ed.primero), 84, 236, 640).toFloat().reduced (3 * s); g.setColour (kAmbar.withAlpha (0.13f)); g.fillRoundedRectangle (r, 6 * s); g.setColour (kAmbar); g.drawRoundedRectangle (r, 6 * s, 2.4f * s); }
        const auto& im = ed.arte.mini (tfr::ficha (tipo).clave, juce::roundToInt (170 * s * pf)); g.setOpacity (0.93f); g.drawImageTransformed (im, juce::AffineTransform::scale (1.0f / pf).translated ((float) raton.x - (float) im.getWidth() / pf * 0.5f, (float) raton.y - (float) im.getHeight() / pf * 0.4f));
    }
    TopFinalRackEditor& ed; int tipo = 0, meta = -1; juce::Point<int> raton;
};
class TopFinalRackEditor::Dialogo : public juce::Component
{
public:
    Dialogo (TopFinalRackEditor& e, const String& inicial) : ed (e) { texto.setFont (ed.arte.letra (19.0f * ed.s, 5)); texto.setText (inicial, false); texto.selectAll(); texto.setIndents ((int) (8 * ed.s), (int) (6 * ed.s)); texto.onReturnKey = [this] { fin (true); }; texto.onEscapeKey = [this] { fin (false); }; addAndMakeVisible (texto); setWantsKeyboardFocus (true); }
    void resized() override { const float s = ed.s; caja = Rectangle<float> (380 * s, 158 * s).withCentre (getLocalBounds().toFloat().getCentre()); texto.setBounds (Rectangle<float> (caja.getX() + 22 * s, caja.getY() + 56 * s, caja.getWidth() - 44 * s, 34 * s).toNearestInt()); si = { caja.getRight() - 132 * s, caja.getBottom() - 46 * s, 110 * s, 28 * s }; no = { caja.getRight() - 252 * s, caja.getBottom() - 46 * s, 110 * s, 28 * s }; }
    void paint (juce::Graphics& g) override
    {
        const float s = ed.s; g.fillAll (juce::Colours::black.withAlpha (0.55f)); g.setColour (Colour (0xff1a1b1d)); g.fillRoundedRectangle (caja, 8 * s); g.setColour (Colour (0xff4b4d52)); g.drawRoundedRectangle (caja, 8 * s, 1.2f); g.setFont (ed.arte.letra (17.0f * s, 7)); g.setColour (kClaro); g.drawText (U ("Guardar preset"), caja.withTrimmedLeft (22 * s).withHeight (52 * s), juce::Justification::centredLeft, false);
        g.setColour (kAmbar); g.fillRoundedRectangle (si, 4 * s); g.setColour (Colour (0xff303236)); g.fillRoundedRectangle (no, 4 * s); g.setFont (ed.arte.letra (15.0f * s)); g.setColour (juce::Colours::black); g.drawText ("Guardar", si, juce::Justification::centred, false); g.setColour (kClaro); g.drawText ("Cancelar", no, juce::Justification::centred, false);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (si.contains (e.position)) fin (true); else if (no.contains (e.position) || ! caja.contains (e.position)) fin (false); }
    void parentHierarchyChanged() override { if (isShowing()) texto.grabKeyboardFocus(); }
    std::function<void (bool, String)> listo;
private:
    void fin (bool b) { auto f = listo; const auto t = texto.getText(); juce::MessageManager::callAsync ([f, b, t] { if (f) f (b, t); }); }
    TopFinalRackEditor& ed; juce::TextEditor texto; Rectangle<float> caja, si, no;
};

// ============================================================================================ la ventana
TopFinalRackEditor::TopFinalRackEditor (TopFinalRackProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    estilo = std::make_unique<Estilo> (arte); setLookAndFeel (estilo.get()); setOpaque (true); biblio = proc.uiBiblioteca.load();
    auto foto = [this] (const char* id, PanelFoto::Fuente f) { auto q = std::make_unique<PanelFoto> (arte, Arte::panel (id), std::move (f)); addAndMakeVisible (*q); return q; }; auto quieto = [] { PanelFoto::Fuente f; f.valor = [] (int) { return 0.0f; }; return f; };
    latIzq = foto ("lateral", quieto()); latDer = foto ("lateral", quieto()); estante = foto ("estante", quieto()); rielFin = foto ("riel_fin", quieto()); rielInfin = foto ("riel_infin", quieto()); barraMed = foto ("barra_med", quieto());
    {   // barra izquierda: biblioteca, preset y guardar
        PanelFoto::Fuente f; f.valor = [this] (int k) { return k == 0 && biblio ? 1.0f : 0.0f; }; f.rotulo = [] (int k) { return String (k == 0 ? "@biblioteca" : k == 1 ? "@sube" : k == 2 ? "@baja" : k == 3 ? "GUARDAR" : "@ajustes"); }; f.pantalla = [this] (juce::Graphics& g, Rectangle<float> r, float) { pantallaPreset (g, r); };
        f.pulsa = [this] (int k) { switch (k) { case -1: menuPresets(); break; case 0: biblio = ! biblio; proc.uiBiblioteca = biblio; tamano(); break; case 1: pasaPreset (-1); break; case 2: pasaPreset (1); break; case 3: guardaPreset(); break; default: menuAjustes(); } };
        f.ayuda = [this] (int k, Rectangle<int> z, bool) { static const char* t[5] { "Biblioteca de aparatos: mostrar u ocultar", "Preset anterior", "Preset siguiente", "Guarda este rack como preset tuyo", "Tamaño de la ventana y espacios a la vista" }; if (k >= 0 && k < 5) globo->muestra (z + barraIzq->getPosition(), U (t[k]), {}, {}); else if (k == -2) globo->muestra (z + barraIzq->getPosition(), U ("Presets: toca para ver la lista"), {}, {}); else globo->setVisible (false); };
        barraIzq = foto ("barra_izq", std::move (f));
    }
    {   // barra derecha: A/B, calibre y apagado general
        PanelFoto::Fuente f; f.valor = [this] (int k) { return (k == 0 && ! proc.enB) || (k == 2 && proc.enB) || (k == 4 && proc.param ("o_match") > 0.5f) || (k == 3 && proc.param ("rackIn") > 0.5f) ? 1.0f : 0.0f; }; f.rotulo = [this] (int k) { return String (k == 0 ? "A" : k == 1 ? (proc.enB ? "@copiaR" : "@copia") : k == 2 ? "B" : k == 3 ? "RACK ON" : "IGUALAR"); };
        f.pantalla = [this] (juce::Graphics& g, Rectangle<float> r, float) { g.setFont (arte.pantalla (15.5f * s)); g.setColour (calibreRaro() ? kAmbar : kVerde); g.drawText (TopFinalRackProcessor::calNames()[(int) proc.param ("cal")], r, juce::Justification::centred, false); };
        f.pulsa = [this] (int k) { switch (k) { case -1: menuCalibre(); break; case 0: proc.eligeAB (false); aviso ("A"); break; case 1: proc.copiaAB(); aviso (proc.enB ? U ("B copiado en A") : U ("A copiado en B")); break; case 2: proc.eligeAB (true); aviso ("B"); break; case 3: proc.setParam ("rackIn", proc.param ("rackIn") > 0.5f ? 0.0f : 1.0f); break; default: proc.setParam ("o_match", proc.param ("o_match") > 0.5f ? 0.0f : 1.0f); } };
        f.ayuda = [this] (int k, Rectangle<int> z, bool) { static const char* t[5] { "Rack A", "Copia esta letra en la otra", "Rack B: otra versión para comparar", "Apaga todo el rack y oye tu mezcla", "Iguala el volumen para juzgar el sonido, no la fuerza" }; if (k >= 0 && k < 5) globo->muestra (z + barraDer->getPosition(), U (t[k]), {}, {}); else if (k == -2) globo->muestra (z + barraDer->getPosition(), "0 VU", TopFinalRackProcessor::calNames()[(int) proc.param ("cal")], calibreRaro() ? U ("Tu mezcla va a otro volumen: toca aquí y elige “Ajustar a mi mezcla” para que las agujas y los compresores trabajen en su punto.") : U ("A qué nivel de tu mezcla trabaja el equipo analógico. Más bajo, más color y más compresión.")); else globo->setVisible (false); };
        barraDer = foto ("barra_der", std::move (f));
    }
    fin = foto ("fin", fuenteFinal()); biblioteca = std::make_unique<Biblioteca> (*this); addAndMakeVisible (*biblioteca); mapa = std::make_unique<Mapa> (*this); addAndMakeVisible (*mapa);
    fantasma = std::make_unique<Fantasma> (*this); addChildComponent (*fantasma); globo = std::make_unique<Globo> (*this); addChildComponent (*globo);
    setResizable (false, false); tamano(); tPrevio = juce::Time::getMillisecondCounterHiRes(); startTimerHz (30);
}
TopFinalRackEditor::~TopFinalRackEditor() { stopTimer(); juce::PopupMenu::dismissAllActiveMenus(); setLookAndFeel (nullptr); }

void TopFinalRackEditor::tamano()
{
    auto ua = Rectangle<int> (0, 0, 1920, 1040); if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) ua = d->userArea; const float base = biblio ? 524.0f : 356.0f; auto cabe = [&] (int v) { return std::min ((float) ua.getWidth() * 0.82f / (base + 236.0f * (float) v), (float) ua.getHeight() * 0.82f / alto); };
    int v = proc.uiEspacios.load(); if (v < 3) v = cabe (5) >= 1.05f ? 5 : 4; if (! biblio) v = std::max (4, v); visibles = juce::jlimit (3, tfr::kEspacios, v);
    const float e = proc.uiScale.load(); s = e > 0.3f ? juce::jlimit (0.45f, 2.0f, e) : juce::jlimit (0.5f, 1.2f, cabe (visibles)); estilo->tam = juce::jlimit (0.85f, 1.3f, s); primero = juce::jlimit (0, tfr::kEspacios - visibles, primero); arte.olvida();
    const int w = juce::roundToInt (ancho() * s), h = juce::roundToInt (alto * s); if (getWidth() == w && getHeight() == h) resized(); else setSize (w, h); repaint();
}
void TopFinalRackEditor::resized() { colocaTodo(); }
void TopFinalRackEditor::colocaTodo()
{
    if (rielInfin == nullptr || fin == nullptr) return; const float W = ancho(), x0 = xEspacios();
    barraIzq->setBounds (R (0, 0, 660, 54)); barraDer->setBounds (R (W - 572, 0, 572, 54)); barraMed->setVisible (W - 572 > 660); barraMed->setBounds (R (660, 0, std::max (1.0f, W - 572 - 660), 54)); latIzq->setBounds (R (0, 54, 28, 706)); latDer->setBounds (R (W - 28, 54, 28, 706));
    estante->setVisible (biblio); biblioteca->setVisible (biblio); estante->setBounds (R (28, 54, 168, 706)); biblioteca->setBounds (R (35, 91, 154, 660)); const float xf = x0 + 236.0f * (float) visibles; rielFin->setBounds (R (xf, 54, 300, 30)); fin->setBounds (R (xf, 84, 300, 640)); rielInfin->setBounds (R (xf, 724, 300, 36)); mapa->setBounds (R (xf, 724, 300, 36));
    for (int e = 0; e < tfr::kEspacios; ++e)
    {
        auto& u = esp[(size_t) e]; const bool ve_ = e >= primero && e < primero + visibles; if (ve_ && (u.cab == nullptr || u.tipo != proc.tipo (e))) rehaz (e); if (u.cab == nullptr) continue; const float x = x0 + 236.0f * (float) (e - primero);
        for (juce::Component* c : { (juce::Component*) u.cab.get(), (juce::Component*) u.panel.get(), (juce::Component*) u.pie.get(), (juce::Component*) u.campo.get(), (juce::Component*) u.rotulo.get() }) c->setVisible (ve_); if (u.hueco) { u.hueco->setVisible (ve_); u.hueco->setBounds (R (x, 84, 236, 640)); } if (! ve_) continue;
        u.cab->setBounds (R (x, 54, 236, 30)); u.campo->setBounds (R (x + 36, 59, 126, 20)); u.panel->setBounds (R (x, 84, 236, 640)); u.pie->setBounds (R (x, 724, 236, 36)); u.rotulo->setBounds (u.pie->getBounds());
    }
    fantasma->setBounds (getLocalBounds()); if (dialogo != nullptr) dialogo->setBounds (getLocalBounds()); globo->setVisible (false); mapa->repaint();
}
void TopFinalRackEditor::paint (juce::Graphics& g) { g.fillAll (Colour (0xff070708)); }

void TopFinalRackEditor::rehaz (int e)
{
    auto& u = esp[(size_t) e]; const int t = proc.tipo (e);
    if (u.cab == nullptr)
    {
        PanelFoto::Fuente f; f.valor = [this, e] (int k) { return (k == 0 && proc.tipo (e) != 0 && proc.param (TopFinalRackProcessor::idOn (e).toRawUTF8()) > 0.5f) || (k == 1 && proc.enSolo (e)) || (k == 2 && proc.candado (e)) ? 1.0f : 0.0f; }; f.rotulo = [this, e] (int k) { return String (k == 0 ? "@energia" : k == 1 ? "S" : k == 2 ? (proc.candado (e) ? "@candado1" : "@candado0") : "@x"); };
        f.pulsa = [this, e] (int k) { if (k == 0) { if (proc.tipo (e)) { const auto id = TopFinalRackProcessor::idOn (e); proc.setParam (id, proc.param (id.toRawUTF8()) > 0.5f ? 0.0f : 1.0f); } } else if (k == 1) { if (proc.tipo (e)) proc.solo (e); } else if (k == 2) { proc.candado (e, ! proc.candado (e)); aviso (proc.candado (e) ? U ("Con candado: los presets no lo tocan") : U ("Sin candado")); } else if (k == 3) proc.ponAparato (e, 0); };
        f.ayuda = [this, e] (int k, Rectangle<int> z, bool) { static const char* t[4] { "Enciende o apaga este aparato", "Solo: oye nada más este aparato", "Candado: se queda aunque cambies de preset", "Quita el aparato" }; if (k >= 0 && k < 4) globo->muestra (z + esp[(size_t) e].cab->getPosition(), U (t[k]), {}, {}); else globo->setVisible (false); };
        u.cab = std::make_unique<PanelFoto> (arte, Arte::panel ("riel_sup"), std::move (f)); addAndMakeVisible (*u.cab); PanelFoto::Fuente q; q.valor = [] (int) { return 0.0f; }; u.pie = std::make_unique<PanelFoto> (arte, Arte::panel ("riel_inf"), std::move (q)); addAndMakeVisible (*u.pie); u.campo = std::make_unique<Campo> (*this, e); addAndMakeVisible (*u.campo); u.rotulo = std::make_unique<Pie> (*this, e); addAndMakeVisible (*u.rotulo);
    }
    const auto b = u.panel != nullptr ? u.panel->getBounds() : Rectangle<int>(); u.tipo = t; u.panel = std::make_unique<PanelFoto> (arte, Arte::panel (tfr::ficha (t).clave), fuenteEspacio (e)); addAndMakeVisible (*u.panel); u.panel->setBounds (b); u.hueco.reset(); if (t == 0) { u.hueco = std::make_unique<Hueco> (*this, e); addAndMakeVisible (*u.hueco); u.hueco->setBounds (b); } u.campo->repaint(); u.rotulo->repaint(); globo->setVisible (false); fantasma->toFront (false); globo->toFront (false); if (mapa) mapa->repaint();
}

juce::RangedAudioParameter* TopFinalRackEditor::par (int e, int p) const { return e < 0 ? (p >= 0 && p < 13 ? proc.apvts.getParameter (finIds[p]) : nullptr) : proc.apvts.getParameter (TopFinalRackProcessor::idCtl (e, p)); }

PanelFoto::Fuente TopFinalRackEditor::fuenteEspacio (int e)
{
    PanelFoto::Fuente f; const int t = proc.tipo (e); if (t == 0) { f.valor = [] (int) { return 0.0f; }; f.pantalla = {}; return f; }
    f.valor = [this, e] (int p) { auto* q = par (e, p); return q != nullptr ? q->getValue() : 0.0f; }; f.fabrica = [this, e] (int p) { auto* q = par (e, p); return q != nullptr ? q->getDefaultValue() : 0.0f; };
    f.mueve = [this, e] (int p, float v, int fase) { if (auto* q = par (e, p)) { if (fase == 0) q->beginChangeGesture(); else if (fase == 1) q->setValueNotifyingHost (v); else q->endChangeGesture(); } };
    f.encendido = [this, e] { return proc.param (TopFinalRackProcessor::idOn (e).toRawUTF8()) > 0.5f && proc.param ("rackIn") > 0.5f; }; f.alterna = [this, e] { const auto id = TopFinalRackProcessor::idOn (e); proc.setParam (id, proc.param (id.toRawUTF8()) > 0.5f ? 0.0f : 1.0f); };
    f.aguja = [this, e, t] (int k) { auto& m = proc.motor.agujas[(size_t) e].m[(size_t) juce::jlimit (0, 2, k)]; if (t == tfr::tCin) return m.load(); const float v = m.exchange (0.0f); return t == tfr::tMul ? v / 12.0f : v; };
    if (t == tfr::tMid) f.puntos = [this, e] (float* l, float* r, int n) { auto& sc = proc.motor.scope[(size_t) e]; const auto w = sc.w.load(); if (w == ultimoScope[(size_t) e]) return 0; ultimoScope[(size_t) e] = w; for (int i = 0; i < n; ++i) { const auto q = (w - (uint32_t) (n - i)) & (tfr::Osciloscopio::N - 1); l[i] = sc.l[q].load(); r[i] = sc.r[q].load(); } return n; };
    f.gira = [this] { return proc.sonando.load(); }; f.brillo = [this] { return juce::jlimit (0.0f, 1.0f, 0.35f + 1.1f * std::sqrt (std::max (proc.inPk[0].load(), proc.inPk[1].load()))); };
    f.ayuda = [this, e] (int p, Rectangle<int> z, bool m) { if (auto& u = esp[(size_t) e]; u.panel != nullptr) ayuda (*u.panel, e, p, z, m); }; f.menu = [this, e] (int p, juce::Point<int> q) { if (p >= 0) menuControl (e, p, q); else menuAparato (e, *esp[(size_t) e].campo); }; return f;
}
PanelFoto::Fuente TopFinalRackEditor::fuenteFinal()
{
    PanelFoto::Fuente f; f.valor = [this] (int p) { auto* q = par (-1, p); return q != nullptr ? q->getValue() : 0.0f; }; f.fabrica = [this] (int p) { auto* q = par (-1, p); return q != nullptr ? q->getDefaultValue() : 0.0f; };
    f.mueve = [this] (int p, float v, int fase) { if (auto* q = par (-1, p)) { if (fase == 0) q->beginChangeGesture(); else if (fase == 1) q->setValueNotifyingHost (v); else q->endChangeGesture(); } };
    f.encendido = [this] { return proc.param ("rackIn") > 0.5f; }; f.alterna = [this] { proc.setParam ("rackIn", proc.param ("rackIn") > 0.5f ? 0.0f : 1.0f); };
    f.aguja = [this] (int k) { if (k < 2) { const float v = proc.outPk[k].load(); return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (v, -60.0f) + 36.0f) / 36.0f); } return juce::jlimit (0.0f, 1.0f, (proc.limGr.load() + proc.guardGr.load()) / 12.0f); };
    f.rotulo = [] (int p) { return String (p == 13 ? "AJUSTAR" : "IGUALAR"); }; f.pantalla = [this] (juce::Graphics& g, Rectangle<float> r, float l) { pantallaFinal (g, r, l); };
    f.pulsa = [this] (int p) { if (p == 10) proc.setParam ("o_match", proc.param ("o_match") > 0.5f ? 0.0f : 1.0f); else if (p == 13) { const float d = proc.nudgeToTarget(); aviso (std::isnan (d) ? U ("Pon a sonar la parte fuerte unos segundos") : U ("EMPUJE ") + (d >= 0 ? "+" : "") + String (d, 1) + " dB"); } else { proc.resetMeters = true; aviso (U ("Medidores a cero")); } };
    f.ayuda = [this] (int p, Rectangle<int> z, bool m) { ayuda (*fin, -1, p, z, m); }; f.menu = [this] (int p, juce::Point<int> q) { if (p >= 0 && p < 13) menuControl (-1, p, q); }; return f;
}

void TopFinalRackEditor::ayuda (PanelFoto& pf, int e, int p, Rectangle<int> z, bool mov)
{
    const auto donde = z + pf.getPosition(); if (p == -2) { globo->muestra (donde, U ("Medidores: toca para ponerlos a cero"), {}, {}); return; } if (p < 0) { globo->setVisible (false); return; }
    if (e >= 0) { const auto& c = tfr::ficha (proc.tipo (e)).c[(size_t) p]; if (c.forma == tfr::Control::nada) return; globo->muestra (donde, U (c.nombre), U (c.texto (par (e, p)->getValue()).c_str()), U (c.ayuda), mov); return; }
    static const char* n[14] { "RECORTADOR", "REPARTO", "RODILLA", "LIMITADOR", "EMPUJE", "TECHO", "ATAQUE", "SOLTADO", "ENLACE", "ESTILO", "IGUALAR", "DITHER", "OBJETIVO", "AJUSTAR" };
    static const char* a[14] { "Afeita las puntas antes del limitador: el volumen sube sin que el limitador bombee.", "Cuántos dB de pico deja pasar el recortador al limitador. Menos es más recorte.", "Dura corta seco; suave redondea antes de llegar.", "Limitador de pared con techo de pico real.", "Lo que sube el volumen final. Súbelo hasta que GR marque entre 2 y 5 dB.", "Lo más alto que puede salir. -1 dB es seguro para las plataformas.", "Cuánto se anticipa al pico. Corto pega más; largo es más suave.", "Cuánto tarda en soltar.", "100 %: los dos canales bajan juntos y la imagen no se mueve.", "Claro no se nota, golpe conserva la pegada, denso da más volumen.", "Baja el master al volumen de tu mezcla para comparar sin engaño.", "Solo para exportar a 16 o 24 bits. Va una única vez, al final.", "El volumen al que quieres llegar, en LUFS.", "Mide lo que sonó y mueve EMPUJE hasta tu objetivo." };
    if (p < 14) globo->muestra (donde, U (n[p]), p == 13 || p == 10 ? String() : (par (-1, p) != nullptr ? par (-1, p)->getCurrentValueAsText() : String()), U (a[p]), mov);
}

// ============================================================================================ menus
void TopFinalRackEditor::menuAparato (int e, juce::Component& c)
{
    juce::PopupMenu m; m.setLookAndFeel (estilo.get()); for (int g = 0; g < 4; ++g) { m.addSectionHeader (U (tfr::grupoDe (g))); for (int t = 1; t < tfr::kTipos; ++t) if (tfr::ficha (t).grupo == g) m.addItem (t, U (tfr::ficha (t).nombre) + "   " + U (tfr::ficha (t).titulo), true, proc.tipo (e) == t); }
    if (proc.tipo (e)) { m.addSeparator(); m.addItem (100, U ("Mover a la izquierda"), e > 0); m.addItem (101, U ("Mover a la derecha"), e < tfr::kEspacios - 1); m.addItem (102, U ("Valores de fábrica")); m.addItem (103, U ("Quitar")); }
    juce::Component::SafePointer<TopFinalRackEditor> yo (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (c).withMinimumWidth (c.getWidth()), [yo, e] (int r) { if (yo == nullptr || r == 0) return; auto& p = yo->proc; if (r < 100) p.ponAparato (e, r); else if (r == 100) p.mueve (e, e - 1); else if (r == 101) p.mueve (e, e + 1); else if (r == 102) p.ponAparato (e, p.tipo (e)); else p.ponAparato (e, 0); });
}
void TopFinalRackEditor::menuControl (int e, int p, juce::Point<int> q)
{
    auto* pr = par (e, p); if (pr == nullptr) return; globo->setVisible (false); juce::PopupMenu m; m.setLookAndFeel (estilo.get()); m.addItem (1, U ("Valor de fábrica")); if (e >= 0) { const auto& c = tfr::ficha (proc.tipo (e)).c[(size_t) p]; if (c.forma == tfr::Control::lista) { m.addSeparator(); for (int k = 0; k < c.pasos(); ++k) m.addItem (10 + k, U (c.opcion (k).c_str()), true, (int) c.real (pr->getValue()) == k); } } if (auto* h = getHostContext()) if (auto cm = h->getContextMenuForParameter (pr)) { m.addSeparator(); m.addSubMenu (U ("Automatización"), cm->getEquivalentPopupMenu()); }
    juce::Component::SafePointer<TopFinalRackEditor> yo (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea ({ q.x, q.y, 1, 1 }).withParentComponent (nullptr), [yo, e, p] (int r) { if (yo == nullptr || r == 0) return; if (auto* x = yo->par (e, p)) { x->beginChangeGesture(); if (r == 1) x->setValueNotifyingHost (x->getDefaultValue()); else if (r >= 10 && r < 60 && e >= 0) x->setValueNotifyingHost ((float) tfr::ficha (yo->proc.tipo (e)).c[(size_t) p].norma (r - 10)); x->endChangeGesture(); } });
}
void TopFinalRackEditor::menuPresets()
{
    const auto l = proc.listaPresets(); juce::PopupMenu m; m.setLookAndFeel (estilo.get()); String g; int k = 1; for (auto& e : l) { if (e.grupo != g) { g = e.grupo; if (k > 1) m.addSeparator(); m.addSectionHeader (g); } m.addItem (k++, e.nombre, true, e.nombre == proc.presetActual); } m.addSeparator(); m.addItem (9000, U ("Guardar como preset mío...")); m.addItem (9001, U ("Abrir la carpeta de mis presets"));
    juce::Component::SafePointer<TopFinalRackEditor> yo (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (barraIzq->localAreaToGlobal (juce::Rectangle<int>::leftTopRightBottom ((int) (246 * s), (int) (11 * s), (int) (508 * s), (int) (43 * s)))), [yo, l] (int r) { if (yo == nullptr || r == 0) return; if (r == 9000) yo->guardaPreset(); else if (r == 9001) { TopFinalRackProcessor::carpetaPresets().createDirectory(); TopFinalRackProcessor::carpetaPresets().startAsProcess(); } else if (r <= (int) l.size()) yo->ponPreset (l[(size_t) r - 1]); });
}
void TopFinalRackEditor::pasaPreset (int d) { const auto l = proc.listaPresets(); int k = 0; for (size_t i = 0; i < l.size(); ++i) if (l[i].nombre == proc.presetActual) k = (int) i; const int n = (int) l.size(); ponPreset (l[(size_t) ((k + d + n) % n)]); }
void TopFinalRackEditor::ponPreset (const TopFinalRackProcessor::Entrada& e) { if (proc.carga (e)) aviso (U ("Ajustado a tu mezcla (") + String (proc.mezclaLufs(), 1) + " LUFS)"); }
void TopFinalRackEditor::guardaPreset()
{
    String n = proc.presetActual; bool fabrica = false; for (auto& p : tfr::presetsFabrica()) fabrica = fabrica || U (p.nombre) == n; if (fabrica || n.isEmpty()) n = n.isEmpty() ? U ("Mi master") : n + U (" (mío)");
    dialogo = std::make_unique<Dialogo> (*this, n); juce::Component::SafePointer<TopFinalRackEditor> yo (this); dialogo->listo = [yo] (bool b, String t) { if (yo == nullptr) return; yo->dialogo.reset(); if (! b) return; juce::File f; yo->aviso (yo->proc.guarda (t, f) ? U ("Guardado") : U ("No se pudo guardar")); }; addAndMakeVisible (*dialogo); dialogo->setBounds (getLocalBounds()); dialogo->toFront (true);
}
void TopFinalRackEditor::menuAjustes()
{
    juce::PopupMenu m; m.setLookAndFeel (estilo.get()); if (proc.puedeDeshacer()) { m.addItem (500, U ("Deshacer el último cambio del rack")); m.addSeparator(); } const float e = proc.uiScale.load(); const int v = proc.uiEspacios.load(); m.addSectionHeader (U ("TAMAÑO")); m.addItem (1, U ("Automático"), true, e < 0.3f); for (int p : { 60, 70, 80, 90, 100, 110, 125, 150, 175 }) m.addItem (p, String (p) + " %", true, juce::roundToInt (e * 100) == p); m.addSeparator(); m.addSectionHeader (U ("ESPACIOS A LA VISTA")); m.addItem (300, U ("Automático"), true, v < 3); for (int n : { 3, 4, 5, 6, 8 }) m.addItem (300 + n, String (n), biblio || n > 3, v == n);
    juce::Component::SafePointer<TopFinalRackEditor> yo (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (*barraIzq).withTargetScreenArea (barraIzq->localAreaToGlobal (Rectangle<int> ((int) (624 * s), (int) (13 * s), (int) (28 * s), (int) (28 * s)))), [yo] (int r) { if (yo == nullptr || r == 0) return; if (r == 500) { yo->proc.deshace(); yo->aviso (U ("Deshecho")); return; } if (r == 1) yo->proc.uiScale = 0.0f; else if (r < 300) yo->proc.uiScale = (float) r / 100.0f; else yo->proc.uiEspacios = r - 300; yo->tamano(); });
}
bool TopFinalRackEditor::calibreRaro() const { const int k = proc.calibreIdeal(); return k >= 0 && std::abs (k - (int) proc.param ("cal")) > 1; }      // la mezcla va mucho mas fuerte o mas floja que el calibre
void TopFinalRackEditor::menuCalibre()
{
    juce::PopupMenu m; m.setLookAndFeel (estilo.get()); const auto& n = TopFinalRackProcessor::calNames(); const int ideal = proc.calibreIdeal(); m.addItem (100, ideal < 0 ? U ("Ajustar a mi mezcla (pon a sonar el tema)") : U ("Ajustar a mi mezcla:  ") + n[ideal], ideal >= 0); m.addSeparator(); m.addSectionHeader (U ("EL CERO DE LAS AGUJAS")); static const char* t[7] { "muy limpio", "limpio", "", "normal para master", "", "caliente", "muy caliente" }; for (int k = 6; k >= 0; --k) { const int i = 6 - k; m.addItem (i + 1, n[i] + (*t[6 - i] ? "   " + U (t[6 - i]) : String()), true, (int) proc.param ("cal") == i); }
    juce::Component::SafePointer<TopFinalRackEditor> yo (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (barraDer->localAreaToGlobal (Rectangle<int> ((int) (196 * s), (int) (11 * s), (int) (86 * s), (int) (32 * s)))), [yo] (int r) { if (yo == nullptr || r == 0) return; if (r == 100) yo->aviso (yo->proc.ajustaAMezcla() ? U ("Ajustado a tu mezcla") : U ("Ya estaba ajustado")); else yo->proc.setParam ("cal", (float) (r - 1)); });
}

// ============================================================================================ poner y mover aparatos
void TopFinalRackEditor::anade (int t)
{
    int d = -1; for (int e = primero; e < primero + visibles && d < 0; ++e) if (proc.tipo (e) == 0) d = e; for (int e = 0; e < tfr::kEspacios && d < 0; ++e) if (proc.tipo (e) == 0) d = e;
    if (d < 0) { aviso (U ("No queda espacio: quita un aparato")); return; } proc.ponAparato (d, t); if (d < primero) ve (d); else if (d >= primero + visibles) ve (d - visibles + 1); aviso (U (tfr::ficha (t).nombre) + U (" en el espacio ") + String (d + 1));
}
void TopFinalRackEditor::arrastra (int de, int tipo, juce::Point<int> q, bool suelta)
{
    int meta = -1; const float x = (float) q.x / s - xEspacios(), y = (float) q.y / s; if (y > 54 && x >= 0 && x < 236.0f * (float) visibles) meta = primero + (int) (x / 236.0f); globo->setVisible (false);
    if (! suelta) { fantasma->tipo = tipo; fantasma->meta = meta == de ? -1 : meta; fantasma->raton = q; if (! fantasma->isVisible()) { fantasma->setVisible (true); fantasma->toFront (false); } fantasma->repaint(); return; }
    fantasma->setVisible (false); if (meta < 0 || meta == de) return; if (de >= 0) proc.mueve (de, meta); else proc.ponAparato (meta, tipo);
}
void TopFinalRackEditor::ve (int k) { k = juce::jlimit (0, tfr::kEspacios - visibles, k); if (k != primero) { primero = k; colocaTodo(); repaint(); } }
void TopFinalRackEditor::aviso (const String& t) { textoAviso = t; finAviso = reloj + 2600; }

// ============================================================================================ pantallas
void TopFinalRackEditor::pantallaPreset (juce::Graphics& g, Rectangle<float> r)
{
    r.reduce (9 * s, 0); const bool av = reloj < finAviso; g.setFont (arte.pantalla (17.0f * s)); g.setColour (av ? kAmbar : kVerde); g.drawText (av ? textoAviso : (proc.presetActual.isEmpty() ? U ("Sin nombre") : proc.presetActual), r.withTrimmedRight (av ? 0 : 26 * s), juce::Justification::centredLeft, true); if (av) return; g.setColour (kVerde.withAlpha (0.55f)); g.drawText (proc.enB ? "B" : "A", r, juce::Justification::centredRight, false);
}
void TopFinalRackEditor::pantallaFinal (juce::Graphics& g, Rectangle<float> r, float luz)
{
    if (luz < 0.05f) return; g.setOpacity (luz); r.reduce (11 * s, 6 * s); auto n = [] (float v, int d = 1) { return v > -69.0f ? String (v, d) : String ("--.-"); }; auto& o = proc.outMeter; const float I = o.integrated.load(), st = o.shortTerm.load(), mo = o.momentary.load(), tp = o.tpMax.load(), tr = o.tpRecent.load(), obj = TopFinalRackProcessor::targetLufs ((int) proc.param ("o_target"));
    auto campo = [&] (float x, float y, float w, const char* t, const String& v, float h, Colour c) { g.setFont (arte.letra (9.6f * s)); g.setColour (kVerde.withAlpha (0.55f * luz)); g.drawText (U (t), Rectangle<float> (r.getX() + x * s, r.getY() + y * s, w * s, 10 * s), juce::Justification::centredLeft, false); g.setFont (arte.pantalla (h * s)); g.setColour (c.withMultipliedAlpha (luz)); g.drawText (v, Rectangle<float> (r.getX() + x * s, r.getY() + (y + 9.5f) * s, w * s, h * s), juce::Justification::centredLeft, false); };
    campo (0, 0, 100, "INTEGRADO  LUFS", n (I), 31, kVerde); campo (104, 0, 60, "CORTO", n (st), 20, kVerde); campo (168, 0, 60, "MOMENTO", n (mo), 20, kVerde); const float techo = proc.param ("l_ceil");
    campo (0, 43, 58, "PICO REAL", n (tp), 18, tp > techo + 0.15f && proc.param ("l_in") > 0.5f ? Colour (0xffff6a5a) : kAmbar); campo (62, 43, 44, "PSR", tr > -69 && st > -69 ? String (tr - st, 1) : String ("--.-"), 18, kAmbar); campo (110, 43, 54, "OBJETIVO", String ((int) obj), 18, kAmbar); const float d = I - obj; campo (168, 43, 60, "DIFERENCIA", I > -69 ? (d >= 0 ? "+" : "") + String (d, 1) : String ("--.-"), 18, std::abs (d) < 0.6f && I > -69 ? kVerde : kAmbar);
    g.setFont (arte.letra (10.4f * s, 5)); g.setColour (kVerde.withAlpha (0.6f * luz)); String t = U ("MEZCLA ") + n (proc.inMeter.integrated.load()) + U ("     RECORTA ") + String (std::max (0.0f, proc.clipDb.load()), 1) + U (" dB     LIMITA ") + String (std::max (0.0f, proc.limGr.load()), 1) + " dB"; if (proc.param ("o_match") > 0.5f) t << U ("     IGUAL ") << String (proc.matchDb.load(), 1); g.drawText (t, r.withTop (r.getBottom() - 13 * s), juce::Justification::centredLeft, false);
}

// ============================================================================================ reloj
void TopFinalRackEditor::timerCallback()
{
    const double t = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.005, 0.12, (t - tPrevio) * 0.001); tPrevio = t; reloj += dt * 1000; bool mp = false;
    for (int e = primero; e < primero + visibles; ++e) { auto& u = esp[(size_t) e]; if (u.tipo != proc.tipo (e)) { rehaz (e); mp = true; } u.cab->anima (dt); u.panel->anima (dt); }
    fin->anima (dt); barraIzq->anima (dt); barraDer->anima (dt); globo->reloj();
    if (! calibreRaro()) avisado = false; else if (! avisado && proc.sonando.load() && reloj > finAviso) { avisado = true; aviso (U ("Toca 0 VU: mezcla a ") + String (juce::roundToInt (proc.mezclaLufs())) + " LUFS"); finAviso = reloj + 7000; }      // una vez, sin tocar nada por su cuenta
    String f; for (int e = 0; e < tfr::kEspacios; ++e) f << proc.tipo (e) << (proc.param (TopFinalRackProcessor::idOn (e).toRawUTF8()) > 0.5f ? "+" : "-"); if (f != firmaPantalla) { firmaPantalla = f; mp = true; } if (mp) mapa->repaint();
}
void TopFinalRackEditor::fotoFija (int n) { stopTimer(); for (int k = 0; k < n; ++k) { reloj += 1000.0 / 30; for (int e = primero; e < primero + visibles; ++e) { auto& u = esp[(size_t) e]; if (u.tipo != proc.tipo (e)) rehaz (e); u.cab->anima (0.033); u.panel->anima (0.033); } fin->anima (0.033); barraIzq->anima (0.033); barraDer->anima (0.033); globo->reloj(); } }
