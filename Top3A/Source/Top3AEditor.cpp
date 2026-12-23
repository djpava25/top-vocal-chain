#include "Top3AEditor.h"
#include "Presets.h"
using juce::String; using juce::Colour; using juce::Rectangle;
static String U (const char* t) { return String::fromUTF8 (t); }
static const Colour kCobre (0xffffa766), kClaro (0xffe9e4d6), kGris (0xff95918a), kLuz (0xff6df3d2);
const char* const Top3AEditor::ids[9] { "gain", "peak", "meter", "mode", "schp", "emph", "mix", "trim", "link" };

// ============================================================================================ menus oscuros
struct Top3AEditor::Estilo : juce::LookAndFeel_V4
{
    explicit Estilo (Arte& a) : arte_ (a)
    {
        setColour (juce::PopupMenu::backgroundColourId, Colour (0xff181715)); setColour (juce::PopupMenu::textColourId, kClaro); setColour (juce::PopupMenu::headerTextColourId, kCobre); setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (0xff43291a)); setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::TextEditor::backgroundColourId, Colour (0xff0c0b0a)); setColour (juce::TextEditor::textColourId, kClaro); setColour (juce::TextEditor::outlineColourId, Colour (0xff4a4640)); setColour (juce::TextEditor::focusedOutlineColourId, kCobre); setColour (juce::CaretComponent::caretColourId, kCobre);
    }
    juce::Font getPopupMenuFont() override { return arte_.letra (15.5f * tam, 5); }
    void getIdealPopupMenuItemSize (const String& t, bool sep, int, int& w, int& h) override { if (sep) { w = 50; h = (int) (9 * tam); return; } w = juce::GlyphArrangement::getStringWidthInt (getPopupMenuFont(), t) + (int) (52 * tam); h = (int) (25 * tam); }
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override { g.fillAll (Colour (0xff181715)); g.setColour (Colour (0xff4a4640)); g.drawRect (0, 0, w, h); }
    Arte& arte_; float tam = 1.0f;
};

// ============================================================================================ globo de ayuda y dialogo
class Top3AEditor::Globo : public juce::Component
{
public:
    explicit Globo (Top3AEditor& e) : ed (e) { setInterceptsMouseClicks (false, false); }
    void muestra (Rectangle<int> z, const String& n, const String& v, const String& a, bool moviendo = false) { const bool mismo = n == nombre && z == zona && isVisible(); if (! mismo || moviendo) { desde = ed.reloj; if (texto.isNotEmpty()) texto = {}; } ayuda_ = a; if (mismo && v == valor && ! moviendo) return; nombre = n; valor = v; zona = z; coloca(); setVisible (true); toFront (false); repaint(); }
    void reloj() { if (isVisible() && texto.isEmpty() && ayuda_.isNotEmpty() && ed.reloj - desde > 750) { texto = ayuda_; coloca(); repaint(); } }
    void paint (juce::Graphics& g) override
    {
        const float s = ed.s; auto r = getLocalBounds().toFloat().reduced (1); g.setColour (Colour (0xf4161513)); g.fillRoundedRectangle (r, 6 * s); g.setColour (Colour (0xff5a5248)); g.drawRoundedRectangle (r, 6 * s, 1.0f); r.reduce (10 * s, 7 * s); auto l = r.removeFromTop (20 * s); g.setFont (ed.arte.letra (12.5f * s)); g.setColour (kGris.brighter (0.4f)); g.drawText (nombre, l, juce::Justification::centredLeft, false); g.setFont (ed.arte.letra (15.5f * s)); g.setColour (kCobre); g.drawText (valor, l, juce::Justification::centredRight, false);
        if (texto.isNotEmpty()) { r.removeFromTop (3 * s); g.setFont (ed.arte.letra (13.0f * s, 5)); g.setColour (kClaro.withAlpha (0.92f)); g.drawFittedText (texto, r.toNearestInt(), juce::Justification::topLeft, 5, 1.0f); }
    }
private:
    void coloca()
    {
        const float s = ed.s; const float wn = juce::GlyphArrangement::getStringWidth (ed.arte.letra (12.5f * s), nombre) + juce::GlyphArrangement::getStringWidth (ed.arte.letra (15.5f * s), valor) + 38 * s; float w = std::max (wn, 110 * s), h = 34 * s;
        if (texto.isNotEmpty()) { w = std::max (w, 250 * s); juce::AttributedString a; a.append (texto, ed.arte.letra (13.0f * s, 5)); juce::TextLayout t; t.createLayout (a, w - 22 * s); h += t.getHeight() + 8 * s; }
        int x = zona.getCentreX() - (int) (w * 0.5f), y = zona.getY() - (int) h - (int) (4 * s); if (y < 2) y = zona.getBottom() + (int) (4 * s); x = juce::jlimit (4, std::max (4, ed.getWidth() - (int) w - 4), x); setBounds (x, y, (int) w, (int) h);
    }
    Top3AEditor& ed; String nombre, valor, texto, ayuda_; Rectangle<int> zona; double desde = 0;
};
class Top3AEditor::Dialogo : public juce::Component
{
public:
    Dialogo (Top3AEditor& e, const String& t, const String& b, const String& inicial) : ed (e), titulo (t), boton (b) { texto.setFont (ed.arte.letra (17.0f * ed.s, 5)); texto.setText (inicial, false); texto.selectAll(); texto.setIndents ((int) (8 * ed.s), (int) (6 * ed.s)); texto.onReturnKey = [this] { fin (true); }; texto.onEscapeKey = [this] { fin (false); }; addAndMakeVisible (texto); setWantsKeyboardFocus (true); }
    void resized() override { const float s = ed.s; caja = Rectangle<float> (380 * s, 158 * s).withCentre (getLocalBounds().toFloat().getCentre()); texto.setBounds (Rectangle<float> (caja.getX() + 22 * s, caja.getY() + 56 * s, caja.getWidth() - 44 * s, 34 * s).toNearestInt()); si = { caja.getRight() - 132 * s, caja.getBottom() - 46 * s, 110 * s, 28 * s }; no = { caja.getRight() - 252 * s, caja.getBottom() - 46 * s, 110 * s, 28 * s }; }
    void paint (juce::Graphics& g) override
    {
        const float s = ed.s; g.fillAll (juce::Colours::black.withAlpha (0.58f)); g.setColour (Colour (0xff1c1a18)); g.fillRoundedRectangle (caja, 8 * s); g.setColour (Colour (0xff5a5248)); g.drawRoundedRectangle (caja, 8 * s, 1.2f); g.setFont (ed.arte.letra (17.0f * s)); g.setColour (kClaro); g.drawText (titulo, caja.withTrimmedLeft (22 * s).withHeight (52 * s), juce::Justification::centredLeft, false);
        g.setColour (kCobre); g.fillRoundedRectangle (si, 4 * s); g.setColour (Colour (0xff35322e)); g.fillRoundedRectangle (no, 4 * s); g.setFont (ed.arte.letra (13.5f * s)); g.setColour (juce::Colours::black); g.drawText (boton, si, juce::Justification::centred, false); g.setColour (kClaro); g.drawText ("Cancelar", no, juce::Justification::centred, false);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (si.contains (e.position)) fin (true); else if (no.contains (e.position) || ! caja.contains (e.position)) fin (false); }
    void parentHierarchyChanged() override { if (isShowing()) texto.grabKeyboardFocus(); }
    std::function<void (bool, String)> listo;
private:
    void fin (bool b) { auto f = listo; const auto t = texto.getText(); juce::MessageManager::callAsync ([f, b, t] { if (f) f (b, t); }); }
    Top3AEditor& ed; String titulo, boton; juce::TextEditor texto; Rectangle<float> caja, si, no;
};

// ============================================================================================ la ventana
Top3AEditor::Top3AEditor (Top3AProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    estilo = std::make_unique<Estilo> (arte); setLookAndFeel (estilo.get()); setOpaque (true); globo = std::make_unique<Globo> (*this);
    barra = std::make_unique<PanelFoto> (arte, Arte::panel ("barra"), fuenteBarra()); addAndMakeVisible (*barra); frente = std::make_unique<PanelFoto> (arte, Arte::panel ("frente"), fuenteFrente()); addAndMakeVisible (*frente); addChildComponent (*globo);
    setResizable (false, false); tamano(); tPrevio = juce::Time::getMillisecondCounterHiRes(); startTimerHz (30);
}
Top3AEditor::~Top3AEditor() { stopTimer(); juce::PopupMenu::dismissAllActiveMenus(); setLookAndFeel (nullptr); }
void Top3AEditor::tamano()
{
    auto ua = Rectangle<int> (0, 0, 1920, 1040); if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) ua = d->userArea;
    const float e = proc.uiScale.load(); s = e > 0.3f ? juce::jlimit (0.5f, 2.5f, e) : juce::jlimit (0.6f, 1.35f, std::min ((float) ua.getWidth() * 0.66f / ancho, (float) ua.getHeight() * 0.74f / alto)); estilo->tam = juce::jlimit (0.85f, 1.35f, s); arte.olvida();
    const int w = juce::roundToInt (ancho * s), h = juce::roundToInt (alto * s); if (getWidth() == w && getHeight() == h) resized(); else setSize (w, h); repaint();
}
void Top3AEditor::resized() { if (frente == nullptr) return; const int b = juce::roundToInt (altoBarra * s); barra->setBounds (0, 0, getWidth(), b); frente->setBounds (0, b, getWidth(), getHeight() - b); if (dial) dial->setBounds (getLocalBounds()); }
void Top3AEditor::aviso (const String& t) { textoAviso = t; finAviso = reloj + 3200; }

PanelFoto::Fuente Top3AEditor::fuenteFrente()
{
    PanelFoto::Fuente f; f.valor = [this] (int p) { auto* q = par (p); const float v = q != nullptr ? q->getValue() : 0.0f; return alReves (p) ? 1.0f - v : v; }; f.fabrica = [this] (int p) { auto* q = par (p); return q != nullptr ? q->getDefaultValue() : 0.0f; };
    f.mueve = [this] (int p, float v, int fase) { if (auto* q = par (p)) { if (fase == 0) { proc.recuerda(); q->beginChangeGesture(); } else if (fase == 1) q->setValueNotifyingHost (alReves (p) ? 1.0f - v : v); else { q->endChangeGesture(); proc.olvidaSiIgual(); } } };
    f.encendido = [this] { return proc.param ("power") > 0.5f; }; f.alterna = [this] { proc.setParam ("power", proc.param ("power") > 0.5f ? 0.0f : 1.0f); };
    f.aguja = [this] (int) { return proc.param ("meter") < 0.5f ? juce::Decibels::decibelsToGain (-proc.grDb.load(), -90.0f) : proc.vu.load(); };
    f.brillo = [this] { return std::pow (juce::jlimit (0.0f, 1.0f, proc.luz.load()), 0.24f) * 1.25f; };      // el ojo ve la luz en escala logaritmica
    f.ayuda = [this] (int p, Rectangle<int> z, bool m)
    {
        static const char* n[9] { "GANANCIA", "REDUCCIÓN", "MEDIDOR", "MODO", "GRAVES S/C", "ÉNFASIS HF", "MEZCLA", "TRIM", "ENLACE" };
        static const char* a[9] { "Recupera el volumen que quitó la compresión. Va después de la célula, así que nunca cambia cuánto comprime. Muy arriba, el amplificador se calienta.", "Cuánta señal enciende el panel de luz. Súbela hasta que la aguja baje entre 3 y 7 dB en lo más fuerte.", "Qué enseña la aguja: cuánto está bajando (GR) o con qué nivel sale del amplificador.", "COMP nivela, cerca de 3 a 1. LIMIT sujeta mucho más cuando la reducción es profunda.", "Quita graves de la detección: el bombo y el 808 dejan de hundir todo lo demás. El sonido no pierde graves.", "Hace que los agudos compriman antes: doma eses y platillos sin tocar el cuerpo.", "Cuánto de señal procesada y cuánto de original. Sirve para comprimir en paralelo.", "Volumen final, sin color. Con GANANCIA alta y TRIM abajo oyes el amplificador saturado sin subir el volumen.", "ESTÉREO: los dos canales bajan juntos y el centro no se mueve. DUAL: cada canal con su propia célula." };
        if (p == -9) { globo->muestra (z.reduced (juce::roundToInt (30 * s)) + frente->getPosition(), U ("CÉLULA ÓPTICA"), {}, U ("El anillo de luz se enciende con la música y la fotorresistencia del centro la mira: cuanto más brilla, más baja el volumen.")); return; }
        if (p < 0 || p > 8) { globo->setVisible (false); return; } globo->muestra (z + frente->getPosition(), U (n[p]), par (p)->getCurrentValueAsText(), U (a[p]), m);
    };
    f.menu = [this] (int p, juce::Point<int> q) { if (p >= 0) menuControl (p, q); }; return f;
}
PanelFoto::Fuente Top3AEditor::fuenteBarra()
{
    PanelFoto::Fuente f; f.valor = [this] (int k) { return (k == 5 && ! proc.enB) || (k == 7 && proc.enB) || (k == 8 && (reloj < finCompensa || reloj < finEspera)) ? 1.0f : 0.0f; };
    f.rotulo = [this] (int k) { static const char* t[10] { "@deshace", "@rehace", "@sube", "@baja", "GUARDAR", "A", "", "B", "COMPENSAR", "@ajustes" }; return k == 6 ? String (proc.enB ? "@copiaR" : "@copia") : String (k >= 0 && k < 10 ? t[k] : ""); };
    f.pantalla = [this] (int c, juce::Graphics& g, Rectangle<float> r, float) { pantalla (c, g, r); };
    f.pulsa = [this] (int k)
    {
        switch (k)
        {
            case -1: menuPresets(); break; case -2: menuCalibre(); break; case 0: case 1: if (proc.puede (k == 1)) { proc.deshace (k == 1); aviso (k == 1 ? U ("Rehecho") : U ("Deshecho")); } else aviso (k == 1 ? U ("Nada que rehacer") : U ("Nada que deshacer")); break;
            case 2: pasaPreset (-1); break; case 3: pasaPreset (1); break; case 4: guardaPreset(); break; case 5: proc.eligeAB (false); break; case 6: proc.copiaAB(); aviso (proc.enB ? U ("B copiado en A") : U ("A copiado en B")); break; case 7: proc.eligeAB (true); break; case 8: if (! compensa()) { finEspera = reloj + 9000; aviso (U ("Midiendo... deja sonar la pista")); finAviso = finEspera; } break; default: menuAjustes();
        }
    };
    f.ayuda = [this] (int k, Rectangle<int> z, bool)
    {
        static const char* t[10] { "Deshacer", "Rehacer", "Preset anterior", "Preset siguiente", "Guardar como preset tuyo", "Ajuste A", "Copiar este ajuste en la otra letra", "Ajuste B, para comparar", "Compensar volumen", "Tamaño de la ventana" }; const auto d = z + barra->getPosition();
        if (k >= 0 && k < 10) globo->muestra (d, U (t[k]), {}, k == 8 ? U ("Mide lo que entra y lo que sale, y mueve GANANCIA hasta que suenen igual de fuerte. Así juzgas el sonido y no el volumen.") : String()); else if (k == -2) globo->muestra (d, U ("Presets"), {}, U ("Toca para ver la lista. A la derecha, los dB que está bajando.")); else if (k == -3) globo->muestra (d, "0 VU", Top3AProcessor::calNames()[(int) proc.param ("cal")], U ("Qué nivel de tu pista es el cero del aparato. Si tu pista viene floja, ponlo más bajo y la célula trabajará en su punto.")); else globo->setVisible (false);
    };
    return f;
}
void Top3AEditor::pantalla (int c, juce::Graphics& g, Rectangle<float> r)
{
    g.setFont (arte.pantalla (16.0f * s)); if (c == 1) { const int k = proc.calibreIdeal(), a = (int) proc.param ("cal"); g.setColour (k >= 0 && std::abs (Top3AProcessor::calDb (k) - Top3AProcessor::calDb (a)) > 5.0 ? kCobre : kLuz); g.drawText (Top3AProcessor::calNames()[a], r, juce::Justification::centred, false); return; }
    r.reduce (9 * s, 0); if (reloj < finAviso) { g.setColour (kCobre); g.drawFittedText (textoAviso, r.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f); return; }
    const bool on = proc.param ("power") > 0.5f; const String gr = on ? (grVisto < 0.05f ? String ("0.0") : "-" + String (grVisto, 1)) + " dB" : String ("OFF"); const float w = juce::GlyphArrangement::getStringWidth (arte.pantalla (16.0f * s), gr) + 12 * s; g.setColour (kLuz.withAlpha (0.60f)); g.drawText (gr, r, juce::Justification::centredRight, false); g.setColour (kLuz); g.drawText (proc.presetActual.isEmpty() ? U ("Sin nombre") : proc.presetActual, r.withTrimmedRight (w), juce::Justification::centredLeft, true);
}

// ============================================================================================ menus y acciones
bool Top3AEditor::compensa()      // false: todavia no hay bastante musica para medir
{
    float db = 0; const auto r = proc.compensa (db); if (r == Top3AProcessor::Compensa::sinSenal) return false;
    aviso (r == Top3AProcessor::Compensa::igual ? U ("Ya entra y sale igual de fuerte") : U ("Volumen igualado: ") + (db > 0 ? "+" : "") + String (db, 1) + " dB"); finEspera = 0; finCompensa = reloj + 700; return true;
}
void Top3AEditor::menuControl (int p, juce::Point<int> q)
{
    auto* pr = par (p); if (pr == nullptr) return; globo->setVisible (false); juce::PopupMenu m; m.setLookAndFeel (estilo.get()); const bool perilla = p < 2 || (p > 3 && p < 8); if (perilla) m.addItem (2, U ("Escribir el valor...")); m.addItem (1, U ("Valor de fábrica")); if (auto* h = getHostContext()) if (auto cm = h->getContextMenuForParameter (pr)) { m.addSeparator(); m.addSubMenu (U ("Automatización"), cm->getEquivalentPopupMenu()); }
    juce::Component::SafePointer<Top3AEditor> yo (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea ({ q.x, q.y, 1, 1 }), [yo, p] (int r)
    {
        if (yo == nullptr || r == 0) return; auto* x = yo->par (p); if (r == 1) { yo->proc.recuerda(); x->beginChangeGesture(); x->setValueNotifyingHost (x->getDefaultValue()); x->endChangeGesture(); return; }
        yo->dialogo (x->getName (40), "Poner", String (x->convertFrom0to1 (x->getValue()), p == 4 || p == 6 ? 0 : 1), [yo, p] (String t) { if (yo == nullptr || ! t.containsAnyOf ("0123456789")) return; yo->proc.recuerda(); auto* y = yo->par (p); const auto& rg = y->getNormalisableRange(); yo->proc.setParam (ids[p], juce::jlimit (rg.start, rg.end, t.replaceCharacter (',', '.').getFloatValue())); });
    });
}
void Top3AEditor::dialogo (const String& titulo, const String& boton, const String& inicial, std::function<void (String)> f)
{
    dial = std::make_unique<Dialogo> (*this, titulo, boton, inicial); juce::Component::SafePointer<Top3AEditor> yo (this); dial->listo = [yo, f] (bool b, String t) { if (yo == nullptr) return; yo->dial.reset(); if (b) f (t); }; addAndMakeVisible (*dial); dial->setBounds (getLocalBounds()); dial->toFront (true);
}
void Top3AEditor::menuPresets()
{
    const auto l = proc.listaPresets(); juce::PopupMenu m; m.setLookAndFeel (estilo.get()); String g; int k = 1; for (auto& e : l) { if (e.grupo != g) { g = e.grupo; if (k > 1) m.addSeparator(); m.addSectionHeader (g); } m.addItem (k++, e.nombre, true, e.nombre == proc.presetActual); } m.addSeparator(); m.addItem (9000, U ("Guardar como preset mío...")); m.addItem (9001, U ("Abrir la carpeta de mis presets"));
    juce::Component::SafePointer<Top3AEditor> yo (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (enPantalla (92, 10, 292, 32)), [yo, l] (int r) { if (yo == nullptr || r == 0) return; if (r == 9000) yo->guardaPreset(); else if (r == 9001) { Top3AProcessor::carpetaPresets().createDirectory(); Top3AProcessor::carpetaPresets().startAsProcess(); } else if (r <= (int) l.size()) yo->ponPreset (l[(size_t) r - 1]); });
}
void Top3AEditor::pasaPreset (int d) { const auto l = proc.listaPresets(); int k = 0; for (size_t i = 0; i < l.size(); ++i) if (l[i].nombre == proc.presetActual) k = (int) i; const int n = (int) l.size(); ponPreset (l[(size_t) ((k + d + n) % n)]); }
void Top3AEditor::ponPreset (const Top3AProcessor::Entrada& e) { if (proc.carga (e)) aviso (U ("Ajustado a tu pista (") + String (proc.entra.lufs.load(), 1) + " LUFS)"); }
void Top3AEditor::guardaPreset()
{
    String n = proc.presetActual; bool fabrica = n.isEmpty(); for (auto& p : t3a::presetsFabrica()) fabrica = fabrica || U (p.nombre) == n; if (fabrica) n = U ("Mi ajuste");
    juce::Component::SafePointer<Top3AEditor> yo (this); dialogo (U ("Guardar preset"), "Guardar", n, [yo] (String t) { if (yo != nullptr) yo->aviso (yo->proc.guarda (t) ? U ("Guardado") : U ("No se pudo guardar")); });
}
void Top3AEditor::menuCalibre()
{
    juce::PopupMenu m; m.setLookAndFeel (estilo.get()); const auto& n = Top3AProcessor::calNames(); const int ideal = proc.calibreIdeal(), a = (int) proc.param ("cal"); m.addItem (100, ideal < 0 ? U ("Ajustar a mi pista (ponla a sonar)") : U ("Ajustar a mi pista:  ") + n[ideal], ideal >= 0); m.addSeparator(); m.addSectionHeader (U ("EL CERO DEL APARATO")); static const char* t[7] { "   pistas muy flojas", "", "", "   lo normal", "", "", "   pistas muy fuertes" }; for (int i = 0; i < 7; ++i) m.addItem (i + 1, n[i] + U (t[i]), true, a == i);
    juce::Component::SafePointer<Top3AEditor> yo (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (enPantalla (684, 10, 104, 32)), [yo, ideal] (int r) { if (yo == nullptr || r == 0) return; yo->proc.recuerda(); yo->proc.setParam ("cal", (float) (r == 100 ? ideal : r - 1)); yo->proc.olvidaSiIgual(); });
}
void Top3AEditor::menuAjustes()
{
    juce::PopupMenu m; m.setLookAndFeel (estilo.get()); const float e = proc.uiScale.load(); m.addSectionHeader (U ("TAMAÑO")); m.addItem (1, U ("Automático"), true, e < 0.3f); for (int p : { 60, 75, 90, 100, 115, 130, 150, 175, 200 }) m.addItem (p, String (p) + " %", true, juce::roundToInt (e * 100) == p);
    juce::Component::SafePointer<Top3AEditor> yo (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (enPantalla (912, 12, 28, 28)), [yo] (int r) { if (yo == nullptr || r == 0) return; yo->proc.uiScale = r == 1 ? 0.0f : (float) r / 100.0f; yo->tamano(); });
}

// ============================================================================================ reloj
void Top3AEditor::avanza (double dt)
{
    reloj += dt * 1000; if (finEspera > 0 && ! compensa() && reloj > finEspera) { finEspera = 0; aviso (U ("No suena nada que medir")); }      // COMPENSAR en cuanto haya musica
    const float g = proc.grDb.load(); grVisto += (g - grVisto) * (g > grVisto ? 0.6f : (float) std::min (1.0, dt * 6.0)); frente->anima (dt); barra->anima (dt); globo->reloj();
}
void Top3AEditor::timerCallback() { const double t = juce::Time::getMillisecondCounterHiRes(), dt = juce::jlimit (0.005, 0.12, (t - tPrevio) * 0.001); tPrevio = t; avanza (dt); }
void Top3AEditor::fotoFija (int n) { stopTimer(); for (int k = 0; k < n; ++k) avanza (1.0 / 30); }
