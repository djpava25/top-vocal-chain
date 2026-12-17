#include "TopCosmosEditor.h"
#include <random>

// TOP COSMOS: un mapa estelar. Arriba a la izquierda la NEBULOSA: el espectro de la voz brilla como gas,
// el piso de ruido es polvo ambar y lo que la limpieza quita baja como una cortina rosa. Las herramientas de
// voz se encienden en su zona (golpes abajo, "s" arriba, respiraciones en el medio). Arriba a la derecha la
// ORBITA: el anillo dorado es el OBJETIVO, la voz es un planeta que se acerca o se aleja y la estela muestra
// los ultimos segundos. Abajo, tres constelaciones de perillas: LIMPIEZA, NIVELADOR y VOZ.
namespace cosui
{
using namespace juce;
static String U (const char* s) { return String::fromUTF8 (s); }
using Pt = Point<float>;
constexpr float W = (float) TopCosmosEditor::W, H = (float) TopCosmosEditor::H;

const Colour cBg (0xff05040c), cInk (0xffece8ff), cSoft (0xffa9a1d8), cDim (0xff5f5888), cAmber (0xffffb46b), cPink (0xffff5fa2),
             cViolet (0xffa27bff), cCyan (0xff5fe3ff), cGold (0xffffd27a), cGreen (0xff58f0a8), cTrack (0xff201b36);

// medidas
const Rectangle<float> neb { 26, 84, 770, 330 };          // nebulosa (espectro)
const Pt orbC { 1000, 246 };                              // orbita de la voz
constexpr float orbR = 128.0f;
const Rectangle<float> secClean { 26, 452, 330, 236 }, secLevel { 372, 452, 444, 236 }, secVoice { 832, 452, 342, 236 };
const Rectangle<float> presetBox { 712, 22, 300, 32 }, bPower { 1030, 22, 144, 32 };
const Rectangle<float> bClean { 238, 466, 104, 26 }, bLevel { 696, 466, 106, 26 };
const Rectangle<float> bNoise { 248, 552, 94, 28 }, bRoom { 248, 588, 94, 28 };
const Rectangle<float> bSlow { 728, 540, 78, 26 }, bMid { 728, 574, 78, 26 }, bFast { 728, 608, 78, 26 };
const Pt cReduce { 86, 580 }, cAmb { 180, 580 }, cTarget { 424, 580 }, cRange { 502, 580 }, cStrength { 580, 580 }, cSens { 658, 580 };
const Pt cPlos { 878, 580 }, cSib { 960, 580 }, cSibHz { 1042, 580 }, cBreath { 1124, 580 }, cOut { 1126, 366 };
constexpr float rK = 30.0f, rS = 26.0f, rOut = 22.0f;
constexpr float a0 = -2.35f, a1 = 2.35f;
static Pt polar (Pt c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }
static Font sans (float h, bool bold = false) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }
static Font tracked (float h, bool bold, float t) { auto f = sans (h, bold); f.setExtraKerningFactor (t); return f; }
static void text (Graphics& g, const String& s, float cx, float cy, const Font& f, Colour c, Justification j = Justification::centred, float w = 400)
{
    g.setColour (c); g.setFont (f);
    const float x = j == Justification::centred ? cx - w * 0.5f : j == Justification::centredLeft ? cx : cx - w;
    g.drawText (s, Rectangle<float> (x, cy - f.getHeight(), w, f.getHeight() * 2.0f), j, false);
}
static float freqX (float hz) { return neb.getX() + 40.0f + (neb.getWidth() - 54.0f) * std::log (hz / 45.0f) / std::log (19000.0f / 45.0f); }

// ------------------------------------------------------------------ cielo: nebulosas tenues, estrellas y constelaciones
static Image renderSky (float k)
{
    const int iw = (int) std::ceil (W * k), ih = (int) std::ceil (H * k);
    Image im (Image::ARGB, iw, ih, true);
    Graphics g (im);
    g.addTransform (AffineTransform::scale (k));
    g.fillAll (cBg);
    auto blob = [&] (float x, float y, float r, Colour c, float a)
    { ColourGradient gr (c.withAlpha (a), x, y, c.withAlpha (0.0f), x + r, y, true); g.setGradientFill (gr); g.fillEllipse (x - r, y - r, 2 * r, 2 * r); };
    blob (300, 250, 420, Colour (0xff2c1856), 0.55f);
    blob (1010, 240, 260, Colour (0xff3d2a10), 0.35f);
    blob (620, 600, 380, Colour (0xff12224a), 0.45f);
    blob (90, 640, 240, Colour (0xff3a1236), 0.35f);
    std::mt19937 rng (21); std::uniform_real_distribution<float> u (0.0f, 1.0f);
    for (int i = 0; i < 620; ++i)
    {
        const float x = u (rng) * W, y = u (rng) * H, s = 0.4f + 1.4f * std::pow (u (rng), 3.0f), a = 0.2f + 0.6f * u (rng), t = u (rng);
        const Colour c = t < 0.7f ? Colours::white : t < 0.85f ? cAmber : cCyan;
        g.setColour (c.withAlpha (a)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    // marcos de vidrio finos para cada zona (sin cajas pesadas): solo un borde con luz
    auto frame = [&] (Rectangle<float> r, Colour c)
    {
        g.setColour (Colour (0xff0b0a18).withAlpha (0.62f)); g.fillRoundedRectangle (r, 16.0f);
        ColourGradient gr (c.withAlpha (0.55f), r.getX(), r.getY(), c.withAlpha (0.05f), r.getRight(), r.getBottom(), false);
        g.setGradientFill (gr); g.drawRoundedRectangle (r.reduced (0.5f), 16.0f, 1.2f);
    };
    frame (neb.expanded (6.0f, 6.0f), cViolet);
    frame ({ 820, 78, 354, 342 }, cGold);
    frame (secClean, cCyan); frame (secLevel, cGold); frame (secVoice, cPink);
    // lineas de constelacion que unen las perillas de cada zona
    auto con = [&] (std::initializer_list<Pt> pts, Colour c)
    {
        Path p; bool first = true;
        for (auto q : pts) { if (first) p.startNewSubPath (q); else p.lineTo (q); first = false; }
        g.setColour (c.withAlpha (0.20f)); g.strokePath (p, PathStrokeType (1.0f));
        for (auto q : pts) { g.setColour (c.withAlpha (0.35f)); g.fillEllipse (q.x - 2, q.y - 2, 4, 4); }
    };
    con ({ cReduce, cAmb, bNoise.getCentre(), bRoom.getCentre() }, cCyan);
    con ({ cTarget, cRange, cStrength, cSens, bMid.getCentre() }, cGold);
    con ({ cPlos, cSib, cSibHz, cBreath }, cPink);
    return im;
}

// ------------------------------------------------------------------ controles
struct NoDraw : LookAndFeel_V4 { void drawRotarySlider (Graphics&, int, int, int, int, float, float, float, Slider&) override {} };
struct Click : Component, SettableTooltipClient
{
    std::function<void()> onClick;
    Click() { setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseUp (const MouseEvent& e) override { if (onClick && getLocalBounds().contains (e.getPosition())) onClick(); }
};

//==============================================================================
class MainView : public Component
{
public:
    TopCosmosProcessor& proc;
    NoDraw nodraw;
    struct K { const char* id; Pt c; float R; Colour col; bool bip; Slider s; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att; };
    std::array<K, 11> knobs;
    Click clean, level, noise, room, slow, mid, fast, power, prev, next, preset;
    std::array<std::array<float, TopCosmosProcessor::bands>, 3> spec {};
    float mIn = -90, mOut = -90, mRemoved = 0, mRide = 0, mBreath = 0, mSib = 0, mPop = 0, t = 0;
    std::vector<Pt> dust;

    explicit MainView (TopCosmosProcessor& p) : proc (p)
    {
        const char* ids[] { "reduce", "ambience", "target", "range", "strength", "sens", "plosive", "deess", "deessHz", "breath", "out" };
        const Pt cs[] { cReduce, cAmb, cTarget, cRange, cStrength, cSens, cPlos, cSib, cSibHz, cBreath, cOut };
        const float rs[] { rK, rK, rK, rK, rK, rK, rS, rS, rS, rS, rOut };
        const Colour cols[] { cCyan, cCyan, cGold, cGold, cGold, cGold, cPink, cPink, cViolet, cViolet, cAmber };
        const bool bip[] { false, false, false, false, false, false, false, false, false, false, true };
        const char* tips[] {
            "Reducci\xc3\xb3n: cu\xc3\xa1nto ruido de fondo se quita (PC, aire, soplido).",
            "Ambiente: cu\xc3\xa1nto aire del cuarto se deja cerca de la voz para que no suene seca.",
            "Objetivo: el nivel al que el nivelador lleva tu voz.",
            "Rango: lo m\xc3\xa1ximo que el nivelador sube o baja.",
            "Fuerza: qu\xc3\xa9 tanto obedece al objetivo (100 % = todo).",
            "Sensibilidad: por debajo de este nivel nunca es voz (las pausas no se suben).",
            "Plosivas: baja los golpes de aire de la \"p\" y la \"b\" (solo los graves, debajo de 150 Hz). 0 = apagado.",
            "Sibilancia: baja las \"s\" y \"ch\" fuertes, solo en su banda. 0 = apagado.",
            "Frecuencia S: desde d\xc3\xb3nde empieza la banda de las \"s\" (voces graves: m\xc3\xa1s bajo; voces brillantes: m\xc3\xa1s alto).",
            "Respiraciones: cu\xc3\xa1nto bajan las respiraciones entre frases. 0 = apagado.",
            "Salida: volumen final." };
        for (size_t i = 0; i < knobs.size(); ++i)
        {
            auto& k = knobs[i];
            k.id = ids[i]; k.c = cs[i]; k.R = rs[i]; k.col = cols[i]; k.bip = bip[i];
            k.s.setLookAndFeel (&nodraw);
            k.s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
            k.s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
            k.s.setRotaryParameters (a0 + MathConstants<float>::twoPi, a1 + MathConstants<float>::twoPi, true);
            k.s.setVelocityModeParameters (0.25, 1, 0.0, true, ModifierKeys::shiftModifier);
            k.s.setTooltip (U (tips[i]));
            k.att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (p.apvts, k.id, k.s);
            if (auto* q = p.apvts.getParameter (k.id)) k.s.setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue()));
            k.s.onValueChange = [this] { repaint(); };
            addAndMakeVisible (k.s);
        }
        clean.onClick = [this] { toggle ("clean_on"); }; clean.setTooltip (U ("Encender o apagar la LIMPIEZA."));
        level.onClick = [this] { toggle ("level_on"); }; level.setTooltip (U ("Encender o apagar el NIVELADOR."));
        noise.onClick = [this] { setP ("cmode", 0); }; noise.setTooltip (U ("RUIDO: para ruido constante (PC, aire, hiss)."));
        room.onClick = [this] { setP ("cmode", 1); }; room.setTooltip (U ("SALA: para cuartos sin tratar (tambi\xc3\xa9n baja el tono del cuarto)."));
        slow.onClick = [this] { setP ("speed", 0); }; mid.onClick = [this] { setP ("speed", 1); }; fast.onClick = [this] { setP ("speed", 2); };
        slow.setTooltip (U ("Velocidad del nivelador: lenta (baladas)")); mid.setTooltip (U ("Velocidad media")); fast.setTooltip (U ("R\xc3\xa1pida (rap, reggaet\xc3\xb3n, trap)"));
        power.onClick = [this] { toggle ("power"); }; power.setTooltip (U ("Encendido: apagado deja pasar el original con la misma latencia."));
        prev.onClick = [this] { stepPreset (-1); }; next.onClick = [this] { stepPreset (1); }; preset.onClick = [this] { presetMenu(); };
        for (Component* c : { (Component*) &clean, (Component*) &level, (Component*) &noise, (Component*) &room, (Component*) &slow, (Component*) &mid, (Component*) &fast,
                              (Component*) &power, (Component*) &prev, (Component*) &next, (Component*) &preset })
            addAndMakeVisible (c);
        std::mt19937 rng (5); std::uniform_real_distribution<float> u (0.0f, 1.0f);
        for (int i = 0; i < 260; ++i) dust.push_back ({ u (rng), u (rng) });
        setSize ((int) W, (int) H);
    }
    ~MainView() override { for (auto& k : knobs) k.s.setLookAndFeel (nullptr); }

    float param (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void setP (const char* id, float v) { auto* q = proc.apvts.getParameter (id); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); repaint(); }
    void toggle (const char* id) { setP (id, param (id) > 0.5f ? 0.0f : 1.0f); }
    void stepPreset (int d) { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + d + n) % n); repaint(); }
    void presetMenu()
    {
        PopupMenu m;
        for (int i = 0; i < proc.getNumPrograms(); ++i) m.addItem (i + 1, proc.getProgramName (i), true, i == proc.getCurrentProgram());
        Component::SafePointer<MainView> sp (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (&preset), [sp] (int r) { if (sp != nullptr && r > 0) { sp->proc.setCurrentProgram (r - 1); sp->repaint(); } });
    }
    void resized() override
    {
        for (auto& k : knobs) k.s.setBounds (Rectangle<float> (k.c.x - k.R - 6, k.c.y - k.R - 6, 2 * k.R + 12, 2 * k.R + 12).toNearestInt());
        clean.setBounds (bClean.toNearestInt()); level.setBounds (bLevel.toNearestInt()); noise.setBounds (bNoise.toNearestInt()); room.setBounds (bRoom.toNearestInt());
        slow.setBounds (bSlow.toNearestInt()); mid.setBounds (bMid.toNearestInt()); fast.setBounds (bFast.toNearestInt()); power.setBounds (bPower.toNearestInt());
        prev.setBounds (presetBox.withWidth (30).toNearestInt()); next.setBounds (presetBox.withTrimmedLeft (presetBox.getWidth() - 30).toNearestInt());
        preset.setBounds (presetBox.reduced (32, 0).toNearestInt());
    }
    void tick()
    {
        t += 1.0f / 30.0f;
        for (int k = 0; k < TopCosmosProcessor::bands; ++k)
            for (int j = 0; j < 3; ++j)
            {
                const float v = proc.spectrum[(size_t) j][(size_t) k].load (std::memory_order_relaxed);
                spec[(size_t) j][(size_t) k] += (v - spec[(size_t) j][(size_t) k]) * 0.35f;
            }
        auto fall = [] (float& m, float v, float a) { m = v > m ? v : m + (v - m) * a; };
        fall (mIn, proc.inDb.load(), 0.25f); fall (mOut, proc.outDb.load(), 0.25f);
        mRemoved += (proc.removedDb.load() - mRemoved) * 0.2f;
        mRide += (proc.rideDb.load() - mRide) * 0.3f;
        fall (mBreath, proc.breathDb.load(), 0.12f); fall (mSib, proc.sibDb.load(), 0.15f); fall (mPop, proc.popDb.load(), 0.15f);
        repaint();
    }

    // ----------------------------------------------------------------------------------------- dibujo
    Image sky; float skyK = 0;
    void paint (Graphics& g) override
    {
        const float phys = g.getInternalContext().getPhysicalPixelScaleFactor();
        const float k = jlimit (1.0f, 2.5f, phys);
        if (sky.isNull() || std::abs (skyK - k) > 0.01f) { sky = renderSky (k); skyK = k; }
        g.drawImageTransformed (sky, AffineTransform::scale (1.0f / k));
        drawHeader (g);
        drawNebula (g);
        drawOrbit (g);
        drawSections (g);
        drawKnobs (g);
    }
    void drawHeader (Graphics& g)
    {
        const Pt lc { 48, 40 };
        g.setColour (cCyan.withAlpha (0.15f)); g.fillEllipse (lc.x - 23, lc.y - 23, 46, 46);
        g.setColour (cCyan); g.drawEllipse (lc.x - 18, lc.y - 18, 36, 36, 2.4f);
        { Path orb; orb.addEllipse (lc.x - 26, lc.y - 7, 52, 14); orb.applyTransform (AffineTransform::rotation (-0.35f, lc.x, lc.y)); g.strokePath (orb, PathStrokeType (1.5f)); }
        text (g, "HM", lc.x, lc.y + 1, sans (13.0f, true), cCyan);
        text (g, "TOP COSMOS", 84, 32, tracked (26.0f, true, 0.20f), cInk, Justification::centredLeft, 400);
        text (g, U ("LIMPIEZA, NIVELADOR Y VOZ"), 86, 56, tracked (9.5f, true, 0.20f), cSoft, Justification::centredLeft, 400);
        text (g, "AnalogHM  /  Dj Pava Hm Music", 690, 38, tracked (10.5f, true, 0.06f), cDim, Justification::centredRight, 300);
        const auto r = presetBox;
        g.setColour (Colour (0xff100d22)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (cViolet.withAlpha (0.45f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        text (g, proc.getProgramName (proc.getCurrentProgram()), r.getCentreX(), r.getCentreY(), sans (12.0f, true), cInk, Justification::centred, r.getWidth() - 64);
        Path pl, pr; const float cy = r.getCentreY();
        pl.addTriangle (r.getX() + 13, cy, r.getX() + 21, cy - 5, r.getX() + 21, cy + 5);
        pr.addTriangle (r.getRight() - 13, cy, r.getRight() - 21, cy - 5, r.getRight() - 21, cy + 5);
        g.setColour (cAmber); g.fillPath (pl); g.fillPath (pr);
        pill (g, bPower, "ENCENDIDO", param ("power") > 0.5f, cGreen);
    }
    void pill (Graphics& g, Rectangle<float> r, const String& s, bool lit, Colour col)
    {
        g.setColour (lit ? col.withAlpha (0.18f) : Colour (0xff100d22)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (lit ? col : cDim); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
        if (lit) { g.setColour (col.withAlpha (0.25f)); g.fillEllipse (r.getX() + 8, r.getCentreY() - 7, 14, 14); }
        g.setColour (lit ? col : cDim); g.fillEllipse (r.getX() + 12, r.getCentreY() - 3, 6, 6);
        text (g, s, r.getCentreX() + 6, r.getCentreY(), tracked (9.8f, true, 0.10f), lit ? cInk : cDim, Justification::centred, r.getWidth());
    }

    // nebulosa: espectro como gas, piso como polvo, lo quitado como cortina
    void drawNebula (Graphics& g)
    {
        const auto r = neb;
        const bool on = param ("power") > 0.5f;
        auto y = [&] (float v) { return r.getBottom() - 16.0f - (r.getHeight() - 40.0f) * jlimit (0.0f, 1.0f, (v - 0.12f) / 0.88f); };
        // reticula: frecuencias como meridianos
        for (float hz : { 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        {
            const float x = freqX (hz);
            g.setColour (cViolet.withAlpha (0.10f)); g.drawVerticalLine ((int) x, r.getY() + 20, r.getBottom() - 16);
            text (g, hz >= 1000 ? String ((int) (hz / 1000)) + "k" : String ((int) hz), x, r.getBottom() - 6, sans (9.0f), cDim, Justification::centred, 40);
        }
        const int N = TopCosmosProcessor::bands;
        auto bx = [&] (int k) { return r.getX() + 40.0f + (r.getWidth() - 54.0f) * (float) k / (float) (N - 1); };
        // herramientas de voz: brillo en su zona
        auto zone = [&] (float f0, float f1, Colour c, float amt)
        {
            if (amt < 0.3f) return;
            const float x0 = freqX (f0), x1 = freqX (f1), a = jlimit (0.0f, 0.28f, amt / 24.0f);
            ColourGradient gr (c.withAlpha (a), (x0 + x1) * 0.5f, r.getBottom() - 30, c.withAlpha (0.0f), (x0 + x1) * 0.5f, r.getY() + 30, false);
            g.setGradientFill (gr); g.fillRoundedRectangle (Rectangle<float> (x0, r.getY() + 24, x1 - x0, r.getHeight() - 42), 10.0f);
        };
        zone (45, 150, cPink, mPop);
        zone (param ("deessHz"), 13000, cCyan, mSib * 1.5f);
        zone (800, 4500, cViolet, mBreath);
        // cortina: lo que la limpieza baja
        {
            Path cur; cur.startNewSubPath (bx (0), r.getY() + 20);
            for (int k = 0; k < N; ++k) cur.lineTo (bx (k), r.getY() + 20 + (r.getHeight() - 60) * spec[2][(size_t) k]);
            cur.lineTo (bx (N - 1), r.getY() + 20); cur.closeSubPath();
            ColourGradient gr (cPink.withAlpha (0.38f), 0, r.getY() + 20, cPink.withAlpha (0.04f), 0, r.getY() + 20 + (r.getHeight() - 60) * 0.7f, false);
            g.setGradientFill (gr); g.fillPath (cur);
        }
        // gas de la voz
        {
            Path gas; gas.startNewSubPath (bx (0), r.getBottom() - 16);
            for (int k = 0; k < N; ++k) gas.lineTo (bx (k), y (spec[0][(size_t) k]));
            gas.lineTo (bx (N - 1), r.getBottom() - 16); gas.closeSubPath();
            ColourGradient gr (cCyan.withAlpha (on ? 0.55f : 0.2f), 0, r.getY() + 40, cViolet.withAlpha (0.06f), 0, r.getBottom() - 16, false);
            gr.addColour (0.45, cViolet.withAlpha (on ? 0.32f : 0.12f));
            g.setGradientFill (gr); g.fillPath (gas);
            Path top; for (int k = 0; k < N; ++k) { const Pt q (bx (k), y (spec[0][(size_t) k])); if (k == 0) top.startNewSubPath (q); else top.lineTo (q); }
            for (int i = 3; i >= 1; --i) { g.setColour (cCyan.withAlpha (0.08f * (4 - i))); g.strokePath (top, PathStrokeType (1.5f + 2.5f * i)); }
            g.setColour (cCyan.withAlpha (0.95f)); g.strokePath (top, PathStrokeType (1.4f));
        }
        // polvo: el piso de ruido, con particulas que tiemblan
        {
            for (auto& d : dust)
            {
                const float fx = d.x * (float) (N - 1); const int k = jlimit (0, N - 2, (int) fx); const float fr = fx - (float) k;
                const float v = spec[1][(size_t) k] * (1 - fr) + spec[1][(size_t) k + 1] * fr;
                const float yy = y (v) + 6.0f * std::sin (t * 1.3f + d.y * 40.0f) + 10.0f * (d.y - 0.5f);
                const float a = 0.25f + 0.35f * (0.5f + 0.5f * std::sin (t * 2.0f + d.x * 30.0f));
                g.setColour (cAmber.withAlpha (a)); g.fillEllipse (bx (0) + d.x * (bx (N - 1) - bx (0)) - 1.0f, yy - 1.0f, 2.0f, 2.0f);
            }
            Path fl; for (int k = 0; k < N; ++k) { const Pt q (bx (k), y (spec[1][(size_t) k])); if (k == 0) fl.startNewSubPath (q); else fl.lineTo (q); }
            Path dashed; const float dl[] { 3.0f, 4.0f }; PathStrokeType (1.2f).createDashedStroke (dashed, fl, dl, 2);
            g.setColour (cAmber.withAlpha (0.8f)); g.fillPath (dashed);
        }
        // leyenda
        float lx = r.getX() + 16;
        auto leg = [&] (const String& s, Colour c) { g.setColour (c); g.fillEllipse (lx, r.getY() + 10, 7, 7); text (g, s, lx + 12, r.getY() + 14, tracked (9.0f, true, 0.12f), c, Justification::centredLeft, 160); lx += 14 + g.getCurrentFont().getStringWidthFloat (s) * 1.15f + 22; };
        leg ("VOZ", cCyan); leg ("PISO DE RUIDO", cAmber); leg ("QUITADO", cPink);
        if (mPop > 0.3f) leg ("PLOSIVA", cPink);
        if (mSib > 0.3f) leg ("S", cCyan);
        if (mBreath > 0.3f) leg (U ("RESPIRACI\xc3\x93N"), cViolet);
        text (g, "NEBULOSA", r.getRight() - 14, r.getY() + 14, tracked (10.0f, true, 0.30f), cSoft, Justification::centredRight, 200);
    }

    // orbita de la voz: anillo dorado = objetivo, planeta = la voz ahora, estela = ultimos segundos
    void drawOrbit (Graphics& g)
    {
        const bool on = param ("power") > 0.5f && param ("level_on") > 0.5f;
        const float target = param ("target"), range = param ("range");
        auto rad = [&] (float db) { return jlimit (18.0f, orbR + 30.0f, orbR * 0.62f + (db - target) * 3.2f); };
        text (g, U ("\xc3\x93RBITA DE LA VOZ"), 836, 98, tracked (10.0f, true, 0.30f), cSoft, Justification::centredLeft, 300);
        // rango: anillo suave
        const float rIn = rad (target - range), rOutR = rad (target + range);
        g.setColour (cGold.withAlpha (0.06f)); g.fillEllipse (orbC.x - rOutR, orbC.y - rOutR, 2 * rOutR, 2 * rOutR);
        g.setColour (cBg.withAlpha (0.7f)); g.fillEllipse (orbC.x - rIn, orbC.y - rIn, 2 * rIn, 2 * rIn);
        // objetivo
        const float rT = rad (target);
        for (int i = 3; i >= 1; --i) { g.setColour (cGold.withAlpha (0.06f * (4 - i))); g.drawEllipse (orbC.x - rT, orbC.y - rT, 2 * rT, 2 * rT, 1.5f + 3.0f * i); }
        g.setColour (cGold.withAlpha (0.9f)); g.drawEllipse (orbC.x - rT, orbC.y - rT, 2 * rT, 2 * rT, 1.2f);
        // estrella central
        ColourGradient sun (Colour (0xfffff1d0), orbC.x, orbC.y, cAmber.withAlpha (0.0f), orbC.x + 22, orbC.y, true);
        g.setGradientFill (sun); g.fillEllipse (orbC.x - 22, orbC.y - 22, 44, 44);
        // estela con la historia del nivelador
        const int Nh = TopCosmosProcessor::historySize, w0 = proc.historyWrite.load (std::memory_order_acquire);
        const int len = 150;
        Pt prevP; bool have = false;
        for (int i = 0; i < len; ++i)
        {
            const auto& pt = proc.history[(size_t) ((w0 - len + i + Nh * 2) % Nh)];
            const float out = pt.out.load(), a = t * 0.9f + (float) (i - len) * 0.035f;
            if (out < -80) { have = false; continue; }
            const Pt q = polar (orbC, rad (out), a);
            const float al = (float) i / (float) len;
            if (have) { g.setColour ((pt.breath.load() ? cViolet : pt.voice.load() ? cCyan : cDim).withAlpha (0.1f + 0.6f * al)); g.drawLine ({ prevP, q }, 1.0f + 1.5f * al); }
            prevP = q; have = true;
        }
        // planeta = la voz ahora
        {
            const float a = t * 0.9f;
            const Pt q = polar (orbC, rad (mOut), a);
            const Colour c = on ? cCyan : cDim;
            g.setColour (c.withAlpha (0.25f)); g.fillEllipse (q.x - 12, q.y - 12, 24, 24);
            ColourGradient pl (Colours::white, q.x - 2, q.y - 2, c, q.x + 6, q.y + 6, true);
            g.setGradientFill (pl); g.fillEllipse (q.x - 6, q.y - 6, 12, 12);
        }
        // arco de lo que el nivelador sube o baja
        {
            // arco a la derecha del anillo: hacia arriba = sube, hacia abajo = baja
            const float rr = orbR + 20.0f, gdb = jlimit (-18.0f, 18.0f, mRide), mid0 = 1.5708f;
            Path tr; tr.addCentredArc (orbC.x, orbC.y, rr, rr, 0.0f, mid0 - 0.8f, mid0 + 0.8f, true);
            g.setColour (cTrack); g.strokePath (tr, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));
            if (std::abs (gdb) > 0.05f)
            {
                Path ar; ar.addCentredArc (orbC.x, orbC.y, rr, rr, 0.0f, mid0, mid0 - 0.8f * gdb / 18.0f, true);
                g.setColour (gdb > 0 ? cGreen : cPink); g.strokePath (ar, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));
            }
            text (g, "NIVELADOR", 1160, 98, tracked (8.5f, true, 0.2f), cDim, Justification::centredRight, 200);
            text (g, (mRide >= 0 ? "+" : "") + String (mRide, 1) + " dB", 1160, 118, sans (15.0f, true), mRide >= 0 ? cGreen : cPink, Justification::centredRight, 200);
        }
        // medidores pequenos de entrada / salida
        auto bar = [&] (float x, float v, const String& s, Colour c)
        {
            const Rectangle<float> b (x, 318, 8, 84);
            g.setColour (cTrack); g.fillRoundedRectangle (b, 4.0f);
            const float f = jlimit (0.0f, 1.0f, (v + 60.0f) / 60.0f);
            g.setColour (c); g.fillRoundedRectangle (b.withTop (b.getBottom() - b.getHeight() * f), 4.0f);
            text (g, s, x + 4, 410, tracked (7.5f, true, 0.1f), cDim, Justification::centred, 40);
        };
        bar (838, mIn, "IN", cSoft); bar (856, mOut, "OUT", cCyan);
        text (g, String (mOut, 1) + " dB", 880, 404, sans (10.0f, true), cInk, Justification::centredLeft, 80);
    }

    void drawSections (Graphics& g)
    {
        const bool cl = param ("clean_on") > 0.5f, lv = param ("level_on") > 0.5f;
        text (g, "LIMPIEZA", secClean.getX() + 18, secClean.getY() + 22, tracked (13.0f, true, 0.22f), cCyan, Justification::centredLeft);
        text (g, "quita el polvo: ruido de fondo y de cuarto", secClean.getX() + 18, secClean.getY() + 42, sans (10.0f), cDim, Justification::centredLeft);
        pill (g, bClean, "ACTIVA", cl, cCyan);
        pill (g, bNoise, "RUIDO", param ("cmode") < 0.5f, cCyan);
        pill (g, bRoom, "SALA", param ("cmode") > 0.5f, cCyan);
        text (g, U ("QUITADO"), 295, 640, tracked (8.5f, true, 0.18f), cDim);
        text (g, (mRemoved > 0.05f ? "-" : "") + String (mRemoved, 1) + " dB", 295, 662, sans (16.0f, true), cPink);

        text (g, "NIVELADOR", secLevel.getX() + 18, secLevel.getY() + 22, tracked (13.0f, true, 0.22f), cGold, Justification::centredLeft);
        text (g, U ("la gravedad deja la voz en su \xc3\xb3rbita"), secLevel.getX() + 18, secLevel.getY() + 42, sans (10.0f), cDim, Justification::centredLeft);
        pill (g, bLevel, "ACTIVO", lv, cGold);
        const int sp = (int) param ("speed");
        pill (g, bSlow, "LENTA", sp == 0, cGold); pill (g, bMid, "MEDIA", sp == 1, cGold); pill (g, bFast, U ("R\xc3\x81PIDA"), sp == 2, cGold);

        text (g, "VOZ", secVoice.getX() + 18, secVoice.getY() + 22, tracked (13.0f, true, 0.22f), cPink, Justification::centredLeft);
        text (g, "golpes, eses y respiraciones", secVoice.getX() + 18, secVoice.getY() + 42, sans (10.0f), cDim, Justification::centredLeft);
        // lunas de actividad de cada herramienta
        auto moon = [&] (Pt c, float db, Colour col)
        {
            const float a = jlimit (0.0f, 1.0f, db / 8.0f);
            g.setColour (col.withAlpha (0.12f + 0.5f * a)); g.fillEllipse (c.x - 9, c.y - 9, 18, 18);
            g.setColour (col.withAlpha (0.4f + 0.6f * a)); g.fillEllipse (c.x - 4, c.y - 4, 8, 8);
            text (g, db > 0.1f ? "-" + String (db, 1) : "0.0", c.x, c.y + 18, sans (9.5f, true), a > 0.05f ? cInk : cDim, Justification::centred, 60);
        };
        moon ({ cPlos.x, 660 }, mPop, cPink); moon ({ cSib.x, 660 }, mSib, cCyan); moon ({ cBreath.x, 660 }, mBreath, cViolet);
    }

    // perilla planeta: disco oscuro, arco de luz y una luna en la punta
    void drawKnob (Graphics& g, K& k, const String& name, const String& val)
    {
        const float R = k.R;
        const double pos = k.s.valueToProportionOfLength (k.s.getValue());
        const float a = a0 + (a1 - a0) * (float) pos;
        Path track; track.addCentredArc (k.c.x, k.c.y, R * 1.14f, R * 1.14f, 0.0f, a0, a1, true);
        g.setColour (cTrack); g.strokePath (track, PathStrokeType (R * 0.11f, PathStrokeType::curved, PathStrokeType::rounded));
        const float from = k.bip ? 0.0f : a0;
        if (std::abs (a - from) > 0.01f)
        {
            Path arc; arc.addCentredArc (k.c.x, k.c.y, R * 1.14f, R * 1.14f, 0.0f, std::min (from, a), std::max (from, a), true);
            for (int i = 3; i >= 1; --i) { g.setColour (k.col.withAlpha (0.10f * (4 - i))); g.strokePath (arc, PathStrokeType (R * 0.11f + i * 3.0f, PathStrokeType::curved, PathStrokeType::rounded)); }
            g.setColour (k.col); g.strokePath (arc, PathStrokeType (R * 0.11f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        ColourGradient body (k.col.withMultipliedBrightness (0.35f).withAlpha (1.0f), k.c.x - R * 0.5f, k.c.y - R * 0.6f, Colour (0xff070612), k.c.x + R * 0.6f, k.c.y + R * 0.9f, false);
        g.setGradientFill (body); g.fillEllipse (k.c.x - R * 0.9f, k.c.y - R * 0.9f, R * 1.8f, R * 1.8f);
        // bandas de planeta
        g.saveState();
        { Path cl; cl.addEllipse (k.c.x - R * 0.9f, k.c.y - R * 0.9f, R * 1.8f, R * 1.8f); g.reduceClipRegion (cl); }
        for (int i = -2; i <= 2; ++i) { g.setColour (Colours::white.withAlpha (0.035f)); g.fillRect (k.c.x - R, k.c.y + (float) i * R * 0.32f - R * 0.06f, 2 * R, R * 0.12f); }
        g.restoreState();
        g.setColour (k.col.withAlpha (0.45f)); g.drawEllipse (k.c.x - R * 0.9f, k.c.y - R * 0.9f, R * 1.8f, R * 1.8f, 1.0f);
        const Pt m = polar (k.c, R * 1.14f, a);
        g.setColour (k.col.withAlpha (0.3f)); g.fillEllipse (m.x - 6, m.y - 6, 12, 12);
        g.setColour (Colour (0xfffff6e8)); g.fillEllipse (m.x - 3.2f, m.y - 3.2f, 6.4f, 6.4f);
        g.setColour (cInk.withAlpha (0.9f)); g.drawLine ({ polar (k.c, R * 0.5f, a), polar (k.c, R * 0.82f, a) }, 2.0f);
        text (g, name, k.c.x, k.c.y - R * 1.14f - 12.0f, tracked (R < 28 ? 8.4f : 9.0f, true, 0.10f), cSoft, Justification::centred, 120);
        text (g, val, k.c.x, k.c.y + R * 1.14f + 12.0f, sans (11.0f, true), cInk, Justification::centred, 100);
    }
    void drawKnobs (Graphics& g)
    {
        auto pc = [] (double v) { return String ((int) std::lround (v)) + " %"; };
        auto dbs = [] (double v) { return String (v, 1) + " dB"; };
        drawKnob (g, knobs[0], U ("REDUCCI\xc3\x93N"), pc (knobs[0].s.getValue()));
        drawKnob (g, knobs[1], "AMBIENTE", pc (knobs[1].s.getValue()));
        drawKnob (g, knobs[2], "OBJETIVO", dbs (knobs[2].s.getValue()));
        drawKnob (g, knobs[3], "RANGO", U ("\xc2\xb1 ") + String (knobs[3].s.getValue(), 1) + " dB");
        drawKnob (g, knobs[4], "FUERZA", pc (knobs[4].s.getValue()));
        drawKnob (g, knobs[5], "SENSIBILIDAD", dbs (knobs[5].s.getValue()));
        auto down = [] (double v) { return v < 0.05 ? String ("apagado") : "-" + String (v, 1) + " dB"; };
        drawKnob (g, knobs[6], "PLOSIVAS", down (knobs[6].s.getValue()));
        drawKnob (g, knobs[7], "SIBILANCIA", down (knobs[7].s.getValue()));
        drawKnob (g, knobs[8], "FREC. S", String (knobs[8].s.getValue() / 1000.0, 1) + " kHz");
        drawKnob (g, knobs[9], "RESPIRACIONES", down (knobs[9].s.getValue()));
        drawKnob (g, knobs[10], "SALIDA", (knobs[10].s.getValue() > 0.04 ? "+" : "") + dbs (knobs[10].s.getValue()));
    }
};
} // namespace cosui

//==============================================================================
TopCosmosEditor::TopCosmosEditor (TopCosmosProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    view = std::make_unique<cosui::MainView> (p);
    addAndMakeVisible (*view);
    setResizable (true, true);
    setResizeLimits (W * 2 / 5, H * 2 / 5, W * 5 / 2, H * 5 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    double scale = (double) p.apvts.state.getProperty ("uiScale", 0.0);
    if (scale < 0.4 || scale > 2.5)
    {
        scale = 0.85;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (0.4, 0.85, (d->userArea.getWidth() - 40) / (double) W);
    }
    setSize (juce::roundToInt (W * scale), juce::roundToInt (H * scale));
    ready = true;
    startTimerHz (30);
}
TopCosmosEditor::~TopCosmosEditor() { stopTimer(); }
void TopCosmosEditor::tickNow() { view->tick(); }
void TopCosmosEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff05040c)); }
void TopCosmosEditor::resized()
{
    const float s = std::min ((float) getWidth() / (float) W, (float) getHeight() / (float) H);
    const float x = ((float) getWidth() - W * s) * 0.5f, y = ((float) getHeight() - H * s) * 0.5f;
    view->setBounds (0, 0, W, H);
    view->setTransform (juce::AffineTransform::scale (s).translated (x, y));
    if (ready) proc.apvts.state.setProperty ("uiScale", (double) s, nullptr);
}
