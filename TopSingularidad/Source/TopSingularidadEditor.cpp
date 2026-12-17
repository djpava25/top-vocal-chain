#include "TopSingularidadEditor.h"
#include <random>

// TOP SINGULARIDAD: el centro es un agujero negro con su disco de acrecion que gira (el mismo de la pagina de
// AnalogHM). Arrastrarlo cambia la MASA; el disco gira mas rapido y brilla mas con mas MASA, y se enciende
// cuando la dinamica trabaja. Alrededor: ENTRADA y EQ a la izquierda, LIMITE y SALIDA a la derecha.
namespace sgui
{
using namespace juce;
static String U (const char* s) { return String::fromUTF8 (s); }
using Pt = Point<float>;
constexpr float W = (float) TopSingularidadEditor::W, H = (float) TopSingularidadEditor::H;

// paleta (la de la pagina)
const Colour cBg (0xff06050d), cInk (0xffeae6ff), cSoft (0xffa79fd6), cDim (0xff5d5785), cAmber (0xffffb46b), cPink (0xffff4f9b),
             cViolet (0xffa27bff), cCyan (0xff59e1ff), cGreen (0xff58f0a8), cTrack (0xff221d38);

// medidas (puntos de diseno)
const Pt hole { 590, 292 };
constexpr float holeR = 40.0f, tilt = 0.2f;
const Rectangle<float> inMeter { 34, 104, 30, 446 }, outMeter { 1116, 104, 30, 446 };
const Pt cIn { 152, 162 }, cHigh { 152, 286 }, cMid { 152, 390 }, cLow { 152, 494 }, cLim { 1000, 168 }, cOut { 1000, 420 };
constexpr float rBig = 38.0f, rEq = 32.0f;
const Rectangle<float> presetBox { 846, 20, 300, 32 };
const Rectangle<float> grArea { 392, 520, 396, 64 };
const Rectangle<float> bDyn { 402, 600, 116, 28 }, bSc { 532, 600, 116, 28 }, bLim { 942, 238, 116, 28 }, bPow { 942, 540, 116, 28 };
const Rectangle<float> masaZone { 330, 150, 520, 300 };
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

// ------------------------------------------------------------------ fondo: cielo con nebulosa y estrellas
static Image renderSky (float k)
{
    const int iw = (int) std::ceil (W * k), ih = (int) std::ceil (H * k);
    Image im (Image::ARGB, iw, ih, true);
    Graphics g (im);
    g.addTransform (AffineTransform::scale (k));
    g.fillAll (cBg);
    auto blob = [&] (float x, float y, float r, Colour c, float a)
    {
        ColourGradient gr (c.withAlpha (a), x, y, c.withAlpha (0.0f), x + r, y, true);
        g.setGradientFill (gr); g.fillEllipse (x - r, y - r, 2 * r, 2 * r);
    };
    blob (590, 300, 420, Colour (0xff3a1d5c), 0.55f);
    blob (330, 520, 300, Colour (0xff5a2a1a), 0.30f);
    blob (900, 160, 280, Colour (0xff1b2f5c), 0.35f);
    blob (140, 120, 220, Colour (0xff2b1a4a), 0.35f);
    blob (1040, 560, 240, Colour (0xff4a1838), 0.25f);
    std::mt19937 rng (7);
    std::uniform_real_distribution<float> u (0.0f, 1.0f);
    for (int i = 0; i < 520; ++i)
    {
        const float x = u (rng) * W, y = u (rng) * H, s = 0.4f + 1.3f * std::pow (u (rng), 3.0f), a = 0.25f + 0.6f * u (rng);
        const float t = u (rng);
        const Colour c = t < 0.7f ? Colours::white : t < 0.85f ? cAmber : cCyan;
        g.setColour (c.withAlpha (a)); g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
        if (s > 1.3f) { g.setColour (c.withAlpha (a * 0.15f)); g.fillEllipse (x - s * 2, y - s * 2, s * 4, s * 4); }
    }
    // paneles de vidrio oscuro detras de las columnas
    auto glass = [&] (Rectangle<float> r)
    {
        g.setColour (Colour (0xff0d0b1c).withAlpha (0.72f)); g.fillRoundedRectangle (r, 18.0f);
        g.setColour (cViolet.withAlpha (0.22f)); g.drawRoundedRectangle (r.reduced (0.5f), 18.0f, 1.0f);
    };
    glass ({ 18, 76, 296, 540 });
    glass ({ 866, 76, 296, 540 });
    glass ({ 372, 500, 436, 140 });
    return im;
}

// ------------------------------------------------------------------ agujero negro: capas fijas (atras y delante)
static void glowStroke (Graphics& g, const Path& p, Colour c, float width, float blur)
{
    for (int i = 5; i >= 1; --i)
    {
        const float w = width + blur * (float) i * 0.5f;
        g.setColour (c.withMultipliedAlpha (0.10f * (6 - i) / 5.0f));
        g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded));
    }
    g.setColour (c); g.strokePath (p, PathStrokeType (width, PathStrokeType::curved, PathStrokeType::rounded));
}
// banda suave del disco (elipse inclinada), mas brillante a la izquierda: la parte que viene hacia ti
static Image renderBand (float k)
{
    const int iw = (int) std::ceil (W * k), ih = (int) std::ceil (H * k);
    Image im (Image::ARGB, iw, ih, true);
    {
        Graphics g (im);
        g.addTransform (AffineTransform::scale (k));
        g.addTransform (AffineTransform::scale (1.0f, tilt, hole.x, hole.y));
        const float r = holeR;
        ColourGradient gr (Colour::fromFloatRGBA (1.0f, 0.93f, 0.78f, 0.0f), hole.x, hole.y, Colour::fromFloatRGBA (1.0f, 0.24f, 0.35f, 0.0f), hole.x + r * 6.2f, hole.y, true);
        gr.addColour (1.4f / 6.2f, Colour::fromFloatRGBA (1.0f, 0.93f, 0.78f, 0.0f));
        gr.addColour (1.6f / 6.2f, Colour::fromFloatRGBA (1.0f, 0.89f, 0.71f, 0.50f));
        gr.addColour (2.6f / 6.2f, Colour::fromFloatRGBA (1.0f, 0.67f, 0.35f, 0.28f));
        gr.addColour (4.1f / 6.2f, Colour::fromFloatRGBA (1.0f, 0.35f, 0.31f, 0.10f));
        g.setGradientFill (gr);
        g.fillEllipse (hole.x - r * 6.2f, hole.y - r * 6.2f, r * 12.4f, r * 12.4f);
    }
    // mas brillo a la izquierda
    Image::BitmapData bd (im, Image::BitmapData::readWrite);
    const float x0 = (hole.x - holeR * 6.0f) * k, x1 = (hole.x + holeR * 6.0f) * k;
    for (int y = 0; y < bd.height; ++y)
        for (int x = 0; x < bd.width; ++x)
        {
            const float t = jlimit (0.0f, 1.0f, ((float) x - x0) / (x1 - x0)), m = 1.0f - 0.6f * t;
            auto c = bd.getPixelColour (x, y);
            if (c.getAlpha() > 0) bd.setPixelColour (x, y, c.withMultipliedAlpha (m));
        }
    return im;
}
static void renderHole (float k, Image& back, Image& front)
{
    const int iw = (int) std::ceil (W * k), ih = (int) std::ceil (H * k);
    const Image band = renderBand (k);
    const float r = holeR;
    back = Image (Image::ARGB, iw, ih, true);
    {
        Graphics g (back);
        g.addTransform (AffineTransform::scale (k));
        ColourGradient gr (cAmber.withAlpha (0.20f), hole.x, hole.y, cViolet.withAlpha (0.0f), hole.x + r * 6.5f, hole.y, true);
        gr.addColour (0.45, cPink.withAlpha (0.07f)); gr.addColour (0.75, cViolet.withAlpha (0.04f));
        g.setGradientFill (gr); g.fillEllipse (hole.x - r * 6.5f, hole.y - r * 6.5f, r * 13.0f, r * 13.0f);
        g.drawImageTransformed (band, AffineTransform::scale (1.0f / k));
        // luz doblada por encima (la parte de atras del disco que se ve arriba)
        {
            Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (Rectangle<int> (0, 0, (int) W, (int) hole.y));
            Path ring; ring.addEllipse (hole.x - r * 1.3f, hole.y - r * 1.3f, r * 2.6f, r * 2.6f);
            glowStroke (g, ring, Colour::fromFloatRGBA (1.0f, 0.84f, 0.63f, 0.32f), r * 0.34f, r * 0.5f);
        }
        Path ring2; ring2.addEllipse (hole.x - r * 1.3f, hole.y - r * 1.3f, r * 2.6f, r * 2.6f);
        g.setColour (Colour::fromFloatRGBA (1.0f, 0.78f, 0.55f, 0.10f)); g.strokePath (ring2, PathStrokeType (r * 0.3f));
    }
    front = Image (Image::ARGB, iw, ih, true);
    {
        Graphics g (front);
        g.addTransform (AffineTransform::scale (k));
        g.setColour (Colours::black); g.fillEllipse (hole.x - r, hole.y - r, 2 * r, 2 * r);
        Path ph; ph.addEllipse (hole.x - r * 1.03f, hole.y - r * 1.03f, r * 2.06f, r * 2.06f);
        glowStroke (g, ph, Colour::fromFloatRGBA (1.0f, 0.95f, 0.86f, 0.95f), std::max (1.2f, r * 0.025f), r * 0.25f);
        // la parte del disco que pasa por delante de la sombra
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (Rectangle<int> (0, (int) hole.y, (int) W, (int) (H - hole.y)));
        Path c; c.addEllipse (hole.x - r * 1.04f, hole.y - r * 1.04f, r * 2.08f, r * 2.08f);
        g.reduceClipRegion (c);
        g.drawImageTransformed (band, AffineTransform::scale (1.0f / k));
    }
}

// ------------------------------------------------------------------ particulas del disco
struct Particle { float R, th, s, a; int c; };
static std::vector<Particle> makeParticles (int n)
{
    std::mt19937 rng (11); std::uniform_real_distribution<float> u (0.0f, 1.0f);
    std::vector<Particle> ps ((size_t) n);
    for (auto& p : ps) { const float t = std::pow (u (rng), 1.9f); p = { 1.5f + t * 4.6f, u (rng) * MathConstants<float>::twoPi, 1.0f + u (rng) * 1.4f, 1.0f - t * 0.75f, std::min (6, (int) (t * 7.0f)) }; }
    std::sort (ps.begin(), ps.end(), [] (const Particle& a, const Particle& b) { return a.c < b.c; });
    return ps;
}
static Colour partColour (int k)
{
    const float t = (float) k / 6.0f;
    auto mix = [] (Colour a, Colour b, float x) { return a.interpolatedWith (b, x); };
    return t < 0.35f ? mix (Colour (255, 246, 225), Colour (255, 178, 90), t / 0.35f) : mix (Colour (255, 178, 90), Colour (255, 80, 70), (t - 0.35f) / 0.65f);
}

// ------------------------------------------------------------------ controles
struct NoDraw : LookAndFeel_V4 { void drawRotarySlider (Graphics&, int, int, int, int, float, float, float, Slider&) override {} };
struct Click : Component, SettableTooltipClient
{
    std::function<void()> onClick;
    Click() { setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseUp (const MouseEvent& e) override { if (onClick && getLocalBounds().contains (e.getPosition())) onClick(); }
};
// zona del agujero negro: arrastrar arriba/abajo cambia la MASA; doble clic = 100 %
struct MasaZone : Component, SettableTooltipClient
{
    std::function<float()> get; std::function<void (float)> set; std::function<void (bool)> gesture;
    float start = 0;
    MasaZone() { setMouseCursor (MouseCursor::UpDownResizeCursor); }
    void mouseDown (const MouseEvent&) override { start = get(); gesture (true); }
    void mouseDrag (const MouseEvent& e) override
    {
        const float sens = e.mods.isShiftDown() ? 0.12f : 0.6f;
        set (jlimit (0.0f, 200.0f, start - (float) e.getDistanceFromDragStartY() * sens));
    }
    void mouseUp (const MouseEvent&) override { gesture (false); }
    void mouseDoubleClick (const MouseEvent&) override { gesture (true); set (100.0f); gesture (false); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { gesture (true); set (jlimit (0.0f, 200.0f, get() + w.deltaY * 20.0f)); gesture (false); }
};

//==============================================================================
class Panel : public Component
{
public:
    TopSingularidadProcessor& proc;
    NoDraw nodraw;
    struct K { const char* id; Pt c; float R; bool bipolar; Slider s; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att; };
    std::array<K, 6> knobs;
    Click dyn, sc, lim, pow, prev, next, preset;
    MasaZone masa;
    std::vector<Particle> parts = makeParticles (1900);
    float spin = 1.0f, heat = 0.0f;
    float inPkS = -120, inRmsS = -120, outPkS = -120, outRmsS = -120, inHold = -120, outHold = -120, limGrS = 0;
    std::array<float, 3> grS {}, shareS { -6.0f, -2.0f, -12.0f };

    explicit Panel (TopSingularidadProcessor& p) : proc (p)
    {
        const char* ids[] { "input", "high", "mid", "low", "limIn", "out" };
        const Pt cs[] { cIn, cHigh, cMid, cLow, cLim, cOut };
        const float rs[] { rBig, rEq, rEq, rEq, rBig, rBig };
        const bool bip[] { true, true, true, true, false, true };
        const char* tips[] {
            "Entrada: sube o baja lo que entra. Busca que la barra ancha (RMS) quede en la zona verde.",
            "Aire: agudos arriba de 10 kHz (brillo). La barrita de al lado dice si tus agudos est\xc3\xa1n en la zona gu\xc3\xad" "a.",
            "Cuerpo: los medios alrededor de 637 Hz (curva ancha).",
            "Graves: los graves debajo de 180 Hz (808 y bombo).",
            "L\xc3\xadmite (empuje): cu\xc3\xa1nto se empuja contra el limitador (viene en +4.9 dB). M\xc3\xa1s = m\xc3\xa1s fuerte y m\xc3\xa1s aplastado. El pico real nunca pasa de -0.1 dBFS.",
            "Salida: volumen final." };
        for (size_t i = 0; i < knobs.size(); ++i)
        {
            auto& k = knobs[i];
            k.id = ids[i]; k.c = cs[i]; k.R = rs[i]; k.bipolar = bip[i];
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
        masa.get = [this] { return param ("masa"); };
        masa.set = [this] (float v) { if (auto* q = proc.apvts.getParameter ("masa")) q->setValueNotifyingHost (q->convertTo0to1 (v)); repaint(); };
        masa.gesture = [this] (bool b) { if (auto* q = proc.apvts.getParameter ("masa")) { if (b) q->beginChangeGesture(); else q->endChangeGesture(); } };
        masa.setTooltip (U ("MASA (0 a 200 %): cu\xc3\xa1nto car\xc3\xa1" "cter le da a la mezcla: tres bandas que suben lo bajito y frenan lo fuerte, saturaci\xc3\xb3n suave y lados m\xc3\xa1s abiertos en los agudos. Arrastra el agujero negro arriba o abajo (Shift = fino). Doble clic = 100 %."));
        dyn.onClick = [this] { toggle ("dyn"); };
        dyn.setTooltip (U ("Din\xc3\xa1mica de tres bandas: encendida o apagada (la saturaci\xc3\xb3n, el color y el ancho siguen)."));
        sc.onClick = [this] { toggle ("sc"); };
        sc.setTooltip (U ("Sidechain: INT = la propia mezcla controla la din\xc3\xa1mica; EXT = la controla la se\xc3\xb1" "al que mandes a la entrada de sidechain."));
        lim.onClick = [this] { toggle ("lim"); };
        lim.setTooltip (U ("Limitador: encendido o apagado."));
        pow.onClick = [this] { toggle ("power"); };
        pow.setTooltip (U ("Encendido: apagado deja pasar el sonido original con la misma latencia (para comparar)."));
        prev.onClick = [this] { stepPreset (-1); };
        next.onClick = [this] { stepPreset (1); };
        preset.onClick = [this] { presetMenu(); };
        for (Component* c : { (Component*) &masa, (Component*) &dyn, (Component*) &sc, (Component*) &lim, (Component*) &pow, (Component*) &prev, (Component*) &next, (Component*) &preset })
            addAndMakeVisible (c);
        setSize ((int) W, (int) H);
    }
    ~Panel() override { for (auto& k : knobs) k.s.setLookAndFeel (nullptr); }

    float param (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void toggle (const char* id)
    {
        auto* q = proc.apvts.getParameter (id);
        q->beginChangeGesture(); q->setValueNotifyingHost (q->getValue() > 0.5f ? 0.0f : 1.0f); q->endChangeGesture(); repaint();
    }
    void stepPreset (int d) { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + d + n) % n); repaint(); }
    void presetMenu()
    {
        PopupMenu m;
        for (int i = 0; i < proc.getNumPrograms(); ++i) m.addItem (i + 1, proc.getProgramName (i), true, i == proc.getCurrentProgram());
        Component::SafePointer<Panel> sp (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (&preset), [sp] (int r) { if (sp != nullptr && r > 0) { sp->proc.setCurrentProgram (r - 1); sp->repaint(); } });
    }

    void resized() override
    {
        for (auto& k : knobs) k.s.setBounds (Rectangle<float> (k.c.x - k.R - 6, k.c.y - k.R - 6, 2 * k.R + 12, 2 * k.R + 12).toNearestInt());
        masa.setBounds (masaZone.toNearestInt());
        dyn.setBounds (bDyn.toNearestInt()); sc.setBounds (bSc.toNearestInt()); lim.setBounds (bLim.toNearestInt()); pow.setBounds (bPow.toNearestInt());
        prev.setBounds (presetBox.withWidth (30).toNearestInt()); next.setBounds (presetBox.withTrimmedLeft (presetBox.getWidth() - 30).toNearestInt());
        preset.setBounds (presetBox.reduced (32, 0).toNearestInt());
    }

    void tick()
    {
        const bool on = param ("power") > 0.5f;
        const float m = on ? param ("masa") / 100.0f : 0.0f;
        auto fall = [] (float& s, float v, float k) { s = v > s ? v : s + (v - s) * k; };
        fall (inPkS, proc.inPk.load(), 0.18f); fall (inRmsS, proc.inRms.load(), 0.12f);
        fall (outPkS, proc.outPk.load(), 0.18f); fall (outRmsS, proc.outRms.load(), 0.12f);
        inHold = std::max (inHold - 0.4f, inPkS); outHold = std::max (outHold - 0.4f, outPkS);
        fall (limGrS, on ? proc.limGr.load() : 0.0f, 0.2f);
        float grSum = 0;
        for (size_t b = 0; b < 3; ++b)
        {
            fall (grS[b], on ? proc.gr[b].load() : 0.0f, 0.2f); grSum += grS[b];
            if (proc.inRms.load() > -60.0f) shareS[b] += (proc.share[b].load() - shareS[b]) * 0.05f;
        }
        // el disco gira mas rapido con mas MASA y se enciende cuando la dinamica trabaja
        spin += ((0.35f + 0.65f * m) - spin) * 0.1f;
        heat += (jlimit (0.0f, 1.0f, grSum / 8.0f) - heat) * 0.15f;
        const float dt = 1.0f / 30.0f * spin;
        for (auto& p : parts)
        {
            p.th -= dt * 1.05f * std::pow (1.5f / p.R, 1.5f);
            p.R -= dt * 0.012f * (1.5f / p.R);
            if (p.R < 1.46f) { p.R = 6.1f - 0.4f * (float) ((&p - parts.data()) % 7) / 7.0f; p.th = (float) ((&p - parts.data()) % 628) / 100.0f; }
        }
        repaint();
    }

    // ----------------------------------------------------------------------------------------- dibujo
    Image sky, back, front; float layerK = 0;
    void paint (Graphics& g) override
    {
        const float phys = g.getInternalContext().getPhysicalPixelScaleFactor();
        const float k = jlimit (1.0f, 2.5f, phys);
        if (sky.isNull() || std::abs (layerK - k) > 0.01f) { sky = renderSky (k); renderHole (k, back, front); layerK = k; }
        const auto unscale = AffineTransform::scale (1.0f / k);
        g.drawImageTransformed (sky, unscale);
        drawHole (g, unscale);
        drawHeader (g);
        drawKnobs (g);
        drawMeters (g);
        drawMasa (g);
        drawGr (g);
        drawButtons (g);
        text (g, "Dj Pava Hm Music", 1150, 640, tracked (12.0f, true, 0.06f), cSoft, Justification::centredRight);
        text (g, "Arrastra el agujero negro para cambiar la MASA", hole.x, 484, sans (10.5f), cDim);
    }
    void drawHole (Graphics& g, const AffineTransform& un)
    {
        const bool on = param ("power") > 0.5f;
        const float m = on ? param ("masa") / 100.0f : 0.0f;
        const float bright = 0.45f + 0.35f * std::min (m, 2.0f) * 0.5f + 0.35f * heat;
        g.setOpacity (jlimit (0.3f, 1.0f, 0.55f + 0.45f * bright));
        g.drawImageTransformed (back, un);
        const float r = holeR;
        auto dot = [&] (const Particle& p, float x, float y, float al)
        {
            g.setColour (partColour (p.c).withAlpha (jlimit (0.0f, 1.0f, al * bright)));
            g.fillRect (x - p.s * 0.5f, y - p.s * 0.5f, p.s, p.s);
        };
        for (const auto& p : parts)
        {
            const float co = std::cos (p.th), si = std::sin (p.th);
            if (si >= 0) continue;
            dot (p, hole.x + p.R * r * co, hole.y + p.R * r * si * tilt, p.a * (0.35f + 0.65f * (0.5f - 0.5f * co)));
        }
        for (size_t i = 0; i < parts.size(); i += 2)
        {
            const auto& p = parts[i];
            const float co = std::cos (p.th), si = std::sin (p.th), q = r * (1.12f + (p.R - 1.5f) * 0.1f);
            dot (p, hole.x + q * co, hole.y + q * si, p.a * (si < 0 ? 0.8f : 0.3f) * (0.45f + 0.55f * (0.5f - 0.5f * co)));
        }
        g.setOpacity (1.0f);
        g.drawImageTransformed (front, un);
        for (const auto& p : parts)
        {
            const float co = std::cos (p.th), si = std::sin (p.th);
            if (si < 0) continue;
            dot (p, hole.x + p.R * r * co, hole.y + p.R * r * si * tilt, p.a * (0.35f + 0.65f * (0.5f - 0.5f * co)));
        }
    }
    void drawHeader (Graphics& g)
    {
        // logo HM con su orbita
        const Pt lc { 46, 36 };
        g.setColour (cAmber.withAlpha (0.18f)); g.fillEllipse (lc.x - 22, lc.y - 22, 44, 44);
        g.setColour (cAmber); g.drawEllipse (lc.x - 17, lc.y - 17, 34, 34, 2.6f);
        { Path orb; orb.addEllipse (lc.x - 25, lc.y - 7, 50, 14); orb.applyTransform (AffineTransform::rotation (-0.35f, lc.x, lc.y)); g.strokePath (orb, PathStrokeType (1.6f)); }
        text (g, "HM", lc.x, lc.y + 1, sans (13.0f, true), cAmber);
        text (g, "AnalogHM", 76, 36, tracked (19.0f, true, 0.02f), cInk, Justification::centredLeft);
        text (g, "TOP SINGULARIDAD", hole.x, 30, tracked (24.0f, true, 0.22f), cInk);
        text (g, U ("PROCESADOR DE BUS DE MEZCLA Y M\xc3\x81STER"), hole.x, 54, tracked (9.5f, true, 0.20f), cSoft);
        // preset en una pastilla
        const auto r = presetBox;
        g.setColour (Colour (0xff120f22)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (cViolet.withAlpha (0.45f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        text (g, proc.getProgramName (proc.getCurrentProgram()), r.getCentreX(), r.getCentreY(), sans (12.5f, true), cInk, Justification::centred, r.getWidth() - 64);
        Path pl, pr; const float cy = r.getCentreY();
        pl.addTriangle (r.getX() + 13, cy, r.getX() + 21, cy - 5, r.getX() + 21, cy + 5);
        pr.addTriangle (r.getRight() - 13, cy, r.getRight() - 21, cy - 5, r.getRight() - 21, cy + 5);
        g.setColour (cAmber); g.fillPath (pl); g.fillPath (pr);
        text (g, "PRESET", r.getX() - 10, cy, tracked (9.0f, true, 0.18f), cDim, Justification::centredRight, 100);
    }
    // perilla orbital: disco de vidrio oscuro, arco de luz ambar a rosa y un "planeta" en la punta
    void drawKnob (Graphics& g, K& k, const String& name, const String& val)
    {
        const float R = k.R;
        const double pos = k.s.valueToProportionOfLength (k.s.getValue());
        const float a = a0 + (a1 - a0) * (float) pos;
        // halo
        g.setColour (cViolet.withAlpha (0.08f)); g.fillEllipse (k.c.x - R * 1.35f, k.c.y - R * 1.35f, R * 2.7f, R * 2.7f);
        // pista
        Path track; track.addCentredArc (k.c.x, k.c.y, R * 1.12f, R * 1.12f, 0.0f, a0, a1, true);
        g.setColour (cTrack); g.strokePath (track, PathStrokeType (R * 0.10f, PathStrokeType::curved, PathStrokeType::rounded));
        // arco de valor (desde el centro si es de +/-)
        const float from = k.bipolar ? 0.0f : a0;
        if (std::abs (a - from) > 0.01f)
        {
            Path arc; arc.addCentredArc (k.c.x, k.c.y, R * 1.12f, R * 1.12f, 0.0f, std::min (from, a), std::max (from, a), true);
            ColourGradient cg (cAmber, k.c.x - R, k.c.y, cPink, k.c.x + R, k.c.y, false);
            g.setGradientFill (cg);
            for (int i = 3; i >= 1; --i) { g.setOpacity (0.12f * (float) (4 - i)); g.strokePath (arc, PathStrokeType (R * 0.10f + (float) i * 3.0f, PathStrokeType::curved, PathStrokeType::rounded)); }
            g.setOpacity (1.0f); g.strokePath (arc, PathStrokeType (R * 0.10f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        // disco
        ColourGradient body (Colour (0xff2a2442), k.c.x - R * 0.4f, k.c.y - R * 0.6f, Colour (0xff09081a), k.c.x + R * 0.5f, k.c.y + R * 0.8f, false);
        g.setGradientFill (body); g.fillEllipse (k.c.x - R * 0.92f, k.c.y - R * 0.92f, R * 1.84f, R * 1.84f);
        g.setColour (cViolet.withAlpha (0.35f)); g.drawEllipse (k.c.x - R * 0.92f, k.c.y - R * 0.92f, R * 1.84f, R * 1.84f, 1.0f);
        g.setColour (Colours::white.withAlpha (0.07f)); g.fillEllipse (k.c.x - R * 0.7f, k.c.y - R * 0.86f, R * 1.4f, R * 0.7f);
        // planeta en la punta del arco e indicador
        const Pt pl = polar (k.c, R * 1.12f, a);
        g.setColour (cAmber.withAlpha (0.25f)); g.fillEllipse (pl.x - 7, pl.y - 7, 14, 14);
        g.setColour (Colour (0xfffff1dc)); g.fillEllipse (pl.x - 3.6f, pl.y - 3.6f, 7.2f, 7.2f);
        g.setColour (cInk.withAlpha (0.85f)); g.drawLine ({ polar (k.c, R * 0.66f, a), polar (k.c, R * 0.86f, a) }, 2.0f);
        text (g, val, k.c.x, k.c.y + 1, sans (R > 35 ? 13.0f : 11.5f, true), cInk);
        text (g, name, k.c.x, k.c.y + R * 1.12f + 16.0f, tracked (10.5f, true, 0.16f), cSoft);
    }
    void drawKnobs (Graphics& g)
    {
        auto dbs = [] (double v) { return (v > 0.04 ? "+" : "") + String (v, 1) + " dB"; };
        drawKnob (g, knobs[0], "ENTRADA", dbs (knobs[0].s.getValue()));
        drawKnob (g, knobs[1], "AIRE", dbs (knobs[1].s.getValue()));
        drawKnob (g, knobs[2], "CUERPO", dbs (knobs[2].s.getValue()));
        drawKnob (g, knobs[3], "GRAVES", dbs (knobs[3].s.getValue()));
        drawKnob (g, knobs[4], U ("L\xc3\x8dMITE"), "+" + String (knobs[4].s.getValue(), 1) + " dB");
        drawKnob (g, knobs[5], "SALIDA", dbs (knobs[5].s.getValue()));
        // guia de balance junto a cada perilla del EQ: punto = como esta tu mezcla, zona verde = guia
        struct Gd { Pt c; int band; float lo, hi; const char* tag; };
        const Gd gd[] { { cHigh, 2, -15.0f, -9.0f, "agudos" }, { cMid, 1, -3.5f, -1.0f, "medios" }, { cLow, 0, -8.0f, -3.5f, "graves" } };
        for (const auto& d : gd)
        {
            const Rectangle<float> bar (d.c.x + 54, d.c.y - 3, 92, 6);
            const float lo = -24, hi = 0;
            auto px = [&] (float v) { return bar.getX() + bar.getWidth() * jlimit (0.0f, 1.0f, (v - lo) / (hi - lo)); };
            g.setColour (cTrack); g.fillRoundedRectangle (bar, 3.0f);
            g.setColour (cGreen.withAlpha (0.45f)); g.fillRoundedRectangle (Rectangle<float> (px (d.lo), bar.getY(), px (d.hi) - px (d.lo), bar.getHeight()), 3.0f);
            const float v = shareS[(size_t) d.band];
            const bool inside = v >= d.lo && v <= d.hi;
            const float x = px (v);
            g.setColour ((inside ? cGreen : cAmber).withAlpha (0.3f)); g.fillEllipse (x - 7, bar.getCentreY() - 7, 14, 14);
            g.setColour (inside ? cGreen : cAmber); g.fillEllipse (x - 4, bar.getCentreY() - 4, 8, 8);
            text (g, String ("tus ") + d.tag, bar.getX(), bar.getY() - 10, sans (9.5f), cDim, Justification::centredLeft, 120);
        }
    }
    // medidor vertical: pico (fino) y RMS (ancho), con zona verde de entrada
    void drawMeter (Graphics& g, Rectangle<float> r, float pk, float rms, float hold, bool target, const String& name)
    {
        const float lo = -48.0f, hi = 0.0f;
        auto y = [&] (float d) { return r.getBottom() - r.getHeight() * jlimit (0.0f, 1.0f, (d - lo) / (hi - lo)); };
        g.setColour (Colour (0xff0a0816)); g.fillRoundedRectangle (r, 6.0f);
        g.setColour (cViolet.withAlpha (0.25f)); g.drawRoundedRectangle (r, 6.0f, 1.0f);
        if (target) { g.setColour (cGreen.withAlpha (0.16f)); g.fillRect (Rectangle<float> (r.getX() + 2, y (-10.0f), r.getWidth() - 4, y (-16.0f) - y (-10.0f))); }
        const auto in = r.reduced (4.0f, 4.0f);
        const Rectangle<float> rb (in.getX(), in.getY(), in.getWidth() * 0.62f, in.getHeight()), pb (in.getX() + in.getWidth() * 0.72f, in.getY(), in.getWidth() * 0.28f, in.getHeight());
        auto fill = [&] (Rectangle<float> b, float d, float alpha)
        {
            const float top = std::max (b.getY(), y (d));
            if (top >= b.getBottom()) return;
            ColourGradient cg (cPink.withAlpha (alpha), 0, y (0.0f), cViolet.withAlpha (alpha), 0, y (-48.0f), false);
            cg.addColour (0.25, cAmber.withAlpha (alpha));
            g.setGradientFill (cg); g.fillRoundedRectangle (Rectangle<float> (b.getX(), top, b.getWidth(), b.getBottom() - top), 2.0f);
        };
        fill (rb, rms, 0.95f); fill (pb, pk, 0.8f);
        g.setColour (cInk); g.fillRect (pb.getX(), y (hold) - 1.0f, pb.getWidth(), 2.0f);
        for (int d : { 0, -6, -12, -18, -24, -36, -48 })
        {
            g.setColour (cDim.withAlpha (0.6f)); g.fillRect (r.getRight() + 2, y ((float) d) - 0.5f, 4.0f, 1.0f);
            text (g, String (d), r.getRight() + 8, y ((float) d), sans (8.5f), cDim, Justification::centredLeft, 30);
        }
        text (g, name, r.getCentreX(), r.getBottom() + 14, tracked (8.5f, true, 0.12f), cSoft, Justification::centred, 80);
        text (g, pk < -99 ? "-inf" : String (pk, 1), r.getCentreX(), r.getY() - 10, sans (9.0f, true), pk > -0.3f ? cPink : cInk, Justification::centred, 60);
    }
    void drawMeters (Graphics& g)
    {
        drawMeter (g, inMeter, inPkS, inRmsS, inHold, true, "IN");
        drawMeter (g, outMeter.translated (-30, 0), outPkS, outRmsS, outHold, false, "OUT");
        // reduccion del limitador
        text (g, (limGrS < 0.05f ? String ("0.0") : String (-limGrS, 1)) + " dB", cLim.x, 296, sans (18.0f, true), limGrS > 0.3f ? cAmber : cSoft);
        text (g, U ("reducci\xc3\xb3n del limitador"), cLim.x, 316, sans (9.5f), cDim);
    }
    void drawMasa (Graphics& g)
    {
        const float m = param ("masa");
        text (g, "MASA", hole.x, 426, tracked (11.0f, true, 0.30f), cSoft);
        text (g, String (m, 0) + " %", hole.x, 454, sans (26.0f, true), cInk);
        // medidor curvo de la MASA bajo el disco (0 a 200 %)
        Path track; track.addCentredArc (hole.x, 372, 150, 30, 0.0f, 2.2f, 4.08f, true);
        g.setColour (cTrack); g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
        const float t = jlimit (0.0f, 1.0f, m / 200.0f);
        if (t > 0.002f)
        {
            Path arc; arc.addCentredArc (hole.x, 372, 150, 30, 0.0f, 4.08f, 4.08f - 1.88f * t, true);
            g.setGradientFill (ColourGradient (cAmber, hole.x - 150, 380, cPink, hole.x + 150, 380, false));
            g.strokePath (arc, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
        }
    }
    void drawGr (Graphics& g)
    {
        const char* nm[] { "GRAVES", "MEDIOS", "AGUDOS" };
        const bool on = param ("dyn") > 0.5f && param ("power") > 0.5f;
        text (g, U ("DIN\xc3\x81MICA: REDUCCI\xc3\x93N POR BANDA"), grArea.getCentreX(), grArea.getY() - 2, tracked (9.0f, true, 0.18f), cDim);
        for (int b = 0; b < 3; ++b)
        {
            const float w = (grArea.getWidth() - 24.0f) / 3.0f, x = grArea.getX() + (float) b * (w + 12.0f);
            const Rectangle<float> bar (x, grArea.getY() + 26, w, 8);
            g.setColour (cTrack); g.fillRoundedRectangle (bar, 4.0f);
            const float t = jlimit (0.0f, 1.0f, grS[(size_t) b] / 12.0f);
            if (on && t > 0.002f)
            {
                g.setGradientFill (ColourGradient (cAmber, bar.getX(), 0, cPink, bar.getRight(), 0, false));
                g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * t), 4.0f);
            }
            text (g, nm[b], x, grArea.getY() + 14, tracked (9.0f, true, 0.12f), cSoft, Justification::centredLeft, 80);
            text (g, on ? (grS[(size_t) b] < 0.05f ? String ("0.0") : String (-grS[(size_t) b], 1)) + " dB" : "--", x + w, grArea.getY() + 14, sans (10.5f, true), cInk, Justification::centredRight, 80);
        }
    }
    void pill (Graphics& g, Rectangle<float> r, const String& t, bool lit, Colour col)
    {
        g.setColour (lit ? col.withAlpha (0.20f) : Colour (0xff120f22)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (lit ? col : cDim); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
        g.setColour (lit ? col : cDim); g.fillEllipse (r.getX() + 12, r.getCentreY() - 3, 6, 6);
        text (g, t, r.getCentreX() + 6, r.getCentreY(), tracked (10.0f, true, 0.10f), lit ? cInk : cDim, Justification::centred, r.getWidth());
    }
    void drawButtons (Graphics& g)
    {
        pill (g, bDyn, U ("DIN\xc3\x81MICA"), param ("dyn") > 0.5f, cAmber);
        pill (g, bSc, param ("sc") > 0.5f ? "SC  EXT" : "SC  INT", param ("sc") > 0.5f, cCyan);
        pill (g, bLim, "LIMITADOR", param ("lim") > 0.5f, cPink);
        pill (g, bPow, "ENCENDIDO", param ("power") > 0.5f, cGreen);
    }
};
} // namespace sgui

//==============================================================================
TopSingularidadEditor::TopSingularidadEditor (TopSingularidadProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    panel = std::make_unique<sgui::Panel> (p);
    addAndMakeVisible (*panel);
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
TopSingularidadEditor::~TopSingularidadEditor() { stopTimer(); }
void TopSingularidadEditor::tickNow() { panel->tick(); }
void TopSingularidadEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff06050d)); }
void TopSingularidadEditor::resized()
{
    const float s = std::min ((float) getWidth() / (float) W, (float) getHeight() / (float) H);
    const float x = ((float) getWidth() - W * s) * 0.5f, y = ((float) getHeight() - H * s) * 0.5f;
    panel->setBounds (0, 0, W, H);
    panel->setTransform (juce::AffineTransform::scale (s).translated (x, y));
    if (ready) proc.apvts.state.setProperty ("uiScale", (double) s, nullptr);
}
