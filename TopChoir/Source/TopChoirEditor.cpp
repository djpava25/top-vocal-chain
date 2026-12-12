#include "TopChoirEditor.h"

namespace
{
    // tema galactico: espacio profundo, nebulosa violeta, brillo cian y dorado de estrella
    const juce::Colour bg (0xff05071a), panel (0x7a0f1436), panelHi (0x8c1a1f52), line (0x55a78bff), gold (0xfff3cf72), text (0xffe6ecff),
                       dim (0xff9aa6d6), coral (0xff8a4dff), coralDark (0xff26105a), cyan (0xff62e0f0), btn (0xe0101538), star (0xffd8f4ff);
    float hash (int x, int y, int seed) { juce::uint32 h = (juce::uint32) x * 374761393u + (juce::uint32) y * 668265263u + (juce::uint32) seed * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
    float vnoise (float x, float y, int seed)
    {
        const int xi = (int) std::floor (x), yi = (int) std::floor (y);
        float fx = x - (float) xi, fy = y - (float) yi; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
        const float a = hash (xi, yi, seed), b = hash (xi + 1, yi, seed), c = hash (xi, yi + 1, seed), d = hash (xi + 1, yi + 1, seed);
        return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
    }
    float fbm (float x, float y, int seed) { float v = 0, amp = 0.5f; for (int o = 0; o < 5; ++o) { v += amp * vnoise (x, y, seed + o); x *= 2.03f; y *= 2.03f; amp *= 0.5f; } return v; }

    // nebulosa violeta arriba, azul abajo, y cientos de estrellas
    juce::Image makeSpace (int W, int H)
    {
        const int w = W / 4, h = H / 4;
        juce::Image neb (juce::Image::RGB, w, h, true);
        {
            juce::Image::BitmapData bd (neb, juce::Image::BitmapData::writeOnly);
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                {
                    const float u = (float) x / (float) w, v = (float) y / (float) h;
                    const float q = fbm (u * 2.2f, v * 3.0f, 11);
                    const float n = fbm (u * 2.8f + 2.0f * q, v * 3.6f + 1.2f * q, 29);
                    const float violet = juce::jlimit (0.0f, 1.0f, (n - 0.38f) * 2.4f) * std::exp (-((u - 0.75f) * (u - 0.75f) / 0.2f + (v - 0.22f) * (v - 0.22f) / 0.08f));
                    const float blue = juce::jlimit (0.0f, 1.0f, (n - 0.42f) * 2.6f) * std::exp (-((u - 0.2f) * (u - 0.2f) / 0.15f + (v - 0.72f) * (v - 0.72f) / 0.12f));
                    const float r = 5 + violet * 120 + blue * 10, g = 7 + violet * 30 + blue * 60, b = 26 + violet * 150 + blue * 150;
                    bd.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jmin (255.0f, r * 0.6f), (juce::uint8) juce::jmin (255.0f, g * 0.6f), (juce::uint8) juce::jmin (255.0f, b * 0.6f)));
                }
        }
        juce::Image img (juce::Image::RGB, W, H, true);
        juce::Graphics g (img);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageTransformed (neb, juce::AffineTransform::scale ((float) W / (float) w, (float) H / (float) h));
        juce::Random rnd (20261212);
        for (int i = 0; i < 700; ++i)
        {
            const float x = rnd.nextFloat() * (float) W, y = rnd.nextFloat() * (float) H;
            const float m = std::pow (rnd.nextFloat(), 3.0f), sz = 0.5f + m * 1.8f, tint = rnd.nextFloat();
            const auto col = tint < 0.2f ? juce::Colour (0xffffe3c4) : tint < 0.45f ? juce::Colour (0xffc9dcff) : juce::Colours::white;
            if (m > 0.6f) { g.setColour (col.withAlpha (0.12f)); g.fillEllipse (x - sz * 2.5f, y - sz * 2.5f, sz * 5, sz * 5); }
            g.setColour (col.withAlpha (0.25f + 0.75f * m)); g.fillEllipse (x - sz * 0.5f, y - sz * 0.5f, sz, sz);
        }
        return img;
    }
    juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
    juce::Font sans (float h, bool b = false) { return juce::Font (juce::FontOptions (h, b ? juce::Font::bold : juce::Font::plain)); }
}

TopChoirEditor::LnF::LnF()
{
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, coralDark);
}
void TopChoirEditor::LnF::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const bool on = b.getToggleState(), red = (bool) b.getProperties()["red"];
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r.translated (0, 2), 6);
    if (red)
    {
        g.setGradientFill (juce::ColourGradient (coral.brighter (over ? 0.1f : 0.0f), r.getCentreX(), r.getCentreY(), coralDark, r.getX(), r.getY(), true));
        g.fillRoundedRectangle (r, 6);
    }
    else
    {
        g.setColour (btn.brighter (over ? 0.12f : 0.0f).darker (down ? 0.3f : 0.0f)); g.fillRoundedRectangle (r, 6);
        if (on) { g.setColour (cyan.withAlpha (0.12f)); g.fillRoundedRectangle (r, 6); }
    }
    g.setColour (on ? cyan.withAlpha (0.7f) : juce::Colours::black.withAlpha (0.6f)); g.drawRoundedRectangle (r, 6, 1.2f);
}
void TopChoirEditor::LnF::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool on = b.getToggleState(), red = (bool) b.getProperties()["red"];
    const float size = (float) b.getProperties().getWithDefault ("size", 16.0);
    g.setFont (sans (size, ! red));
    auto r = b.getLocalBounds();
    if (on) { g.setColour (cyan.withAlpha (0.35f)); g.drawFittedText (b.getButtonText(), r.translated (0, 1), juce::Justification::centred, 1); }
    g.setColour (on ? cyan : red ? text : (b.isEnabled() ? text.withAlpha (0.85f) : dim.withAlpha (0.4f)));
    g.drawFittedText (b.getButtonText(), r, juce::Justification::centred, 1);
}

TopChoirEditor::TopChoirEditor (TopChoirProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (surface);
    surface.setSize (W, H);
    space = makeSpace (W, H);
    surface.painter = [this] (juce::Graphics& g) { drawUi (g); };
    surface.addMouseListener (this, false);   // arrastrar el coro al DAW desde el panel
    for (auto* b : { &startOver, &gear, &play, &mixBtn, &clearBtn, &browseBtn, &modelL, &modelR, &micL, &micR, &octUp, &octDown, &keyBtn, &scaleBtn,
                     &thirdUp, &thirdDown, &fifthUp, &fifthDown, &stereoBtn, &create, &openFolder })
        surface.addAndMakeVisible (b);
    keyBtn.getProperties().set ("red", true); scaleBtn.getProperties().set ("red", true);
    for (auto* b : { &keyBtn, &scaleBtn }) b->getProperties().set ("size", 20.0);
    create.getProperties().set ("size", 22.0);
    octUp.setButtonText (U ("Octava Arriba")); octDown.setButtonText (U ("Octava Abajo"));
    thirdUp.setButtonText (U ("Arriba")); thirdDown.setButtonText (U ("Abajo")); fifthUp.setButtonText (U ("Arriba")); fifthDown.setButtonText (U ("Abajo"));
    create.setButtonText (U ("Crear Voces")); openFolder.setButtonText (U ("Abrir carpeta"));
    auto attach = [this] (juce::Button& b, const char* id)
    {
        b.setClickingTogglesState (true);
        atts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, b));
    };
    attach (octUp, "oct_up"); attach (octDown, "oct_down"); attach (thirdUp, "third_up"); attach (thirdDown, "third_down");
    attach (fifthUp, "fifth_up"); attach (fifthDown, "fifth_down"); attach (stereoBtn, "stereo");
    mixBtn.setClickingTogglesState (true);
    mixBtn.onClick = [this] { proc.mixLead = mixBtn.getToggleState(); };
    mixBtn.setTooltip (U ("M: escuchar el coro junto con tu voz original"));
    play.onClick = [this] { if (proc.hasVoice()) { proc.playing = ! proc.playing.load(); if (proc.playing) proc.playPos = 0.0; } };
    clearBtn.onClick = [this] { proc.clearAll(); peaks.clear(); status = {}; repaint(); };
    startOver.onClick = [this] { proc.clearAll(); peaks.clear(); status = {}; repaint(); };
    browseBtn.onClick = [this] { browse(); };
    gear.onClick = [this] { showSettings(); };
    auto step = [this] (const char* id, int d)
    {
        auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id));
        const int n = prm->choices.size(), v = (prm->getIndex() + d + n) % n;
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) v));
        repaint();
    };
    modelL.onClick = [step] { step ("model", -1); }; modelR.onClick = [step] { step ("model", 1); };
    micL.onClick = [step] { step ("mic", -1); }; micR.onClick = [step] { step ("mic", 1); };
    scaleBtn.onClick = [step] { step ("scale", 1); };
    keyBtn.onClick = [this]
    {
        juce::PopupMenu m;
        m.addItem (100, U ("Detectar tonalidad de la voz"), proc.hasVoice());
        m.addSeparator();
        const juce::StringArray keys { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        for (int i = 0; i < 12; ++i) m.addItem (i + 1, keys[i], true, (int) proc.apvts.getRawParameterValue ("key")->load() == i);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&keyBtn), [this] (int r)
        {
            if (r == 100) status = proc.autoDetectKey() ? U ("Tonalidad detectada") : U ("No se pudo detectar la tonalidad");
            else if (r > 0) { auto* prm = proc.apvts.getParameter ("key"); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) (r - 1))); }
            repaint();
        });
    };
    create.onClick = [this] { proc.createVocals(); status = {}; };
    openFolder.onClick = [] { TopChoirProcessor::outputFolder().createDirectory(); TopChoirProcessor::outputFolder().startAsProcess(); };
    stereoBtn.setTooltip (U ("ST = coro abierto en estéreo · MONO = todo al centro"));
    create.setTooltip (U ("Genera el coro y lo guarda como WAV (Documentos/Top Choir)"));
    layout();
    // la ventana se puede agrandar o achicar a cualquier tamano (manteniendo la forma); recuerda el ultimo tamano
    setResizable (true, true);
    setResizeLimits (W * 2 / 5, H * 2 / 5, W * 5 / 2, H * 5 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    double scale = (double) proc.apvts.state.getProperty ("uiScale", 0.0);
    if (scale < 0.4 || scale > 2.5)
    {
        scale = 1.0;   // la primera vez: que quepa en la pantalla
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (0.4, 1.0, (d->userArea.getHeight() - 80) / (double) H);
    }
    setSize (juce::roundToInt (W * scale), juce::roundToInt (H * scale));
    ready = true;
    startTimerHz (20);
}

TopChoirEditor::~TopChoirEditor() { stopTimer(); setLookAndFeel (nullptr); }


void TopChoirEditor::resized()
{
    const float s = std::min ((float) getWidth() / (float) W, (float) getHeight() / (float) H);
    const float x = ((float) getWidth() - W * s) * 0.5f, y = ((float) getHeight() - H * s) * 0.5f;
    surface.setTransform (juce::AffineTransform::scale (s).translated (x, y));
    if (ready) proc.apvts.state.setProperty ("uiScale", (double) s, nullptr);
}

void TopChoirEditor::layout()
{
    startOver.setBounds (20, 20, 118, 44); gear.setBounds (384, 24, 38, 38);
    play.setBounds (20, 104, 42, 40); mixBtn.setBounds (20, 152, 42, 40);
    clearBtn.setBounds (waveR.getRight() - 30, waveR.getY() + 6, 24, 22);
    browseBtn.setBounds (dropR.getCentreX() - 80, dropR.getCentreY() + 2, 160, 34);
    modelL.setBounds (210, 384, 48, 50); modelR.setBounds (372, 384, 48, 50);
    micL.setBounds (210, 446, 48, 50); micR.setBounds (372, 446, 48, 50);
    octUp.setBounds (208, 528, 104, 42); octDown.setBounds (316, 528, 104, 42);
    keyBtn.setBounds (208, 582, 96, 50); scaleBtn.setBounds (308, 582, 112, 50);
    thirdUp.setBounds (300, 642, 58, 38); thirdDown.setBounds (362, 642, 58, 38);
    fifthUp.setBounds (300, 688, 58, 38); fifthDown.setBounds (362, 688, 58, 38);
    stereoBtn.setBounds (150, 752, 70, 34);
    create.setBounds (234, 744, 186, 52);
    openFolder.setBounds (resultR.getRight() - 112, resultR.getY() + 18, 104, 34);
}

void TopChoirEditor::buildPeaks()
{
    const bool useChoir = proc.hasChoir();
    const auto f = useChoir ? proc.getChoirFile() : proc.getVoiceFile();
    if (f == peaksFor && useChoir == peaksChoir && ! peaks.empty()) return;
    peaksFor = f; peaksChoir = useChoir;
    const auto& b = useChoir ? proc.getChoir() : proc.getVoice();
    const int cols = waveR.getWidth() - 8;
    peaks.assign ((size_t) cols, 0.0f);
    if (b.getNumSamples() == 0) return;
    const int per = std::max (1, b.getNumSamples() / cols);
    for (int c = 0; c < cols; ++c)
        peaks[(size_t) c] = b.getMagnitude (0, c * per, std::min (per, b.getNumSamples() - c * per));
    const float mx = *std::max_element (peaks.begin(), peaks.end());
    if (mx > 0) for (auto& v : peaks) v /= mx;
}

void TopChoirEditor::paint (juce::Graphics& g) { g.fillAll (bg); }

std::vector<juce::Rectangle<int>> TopChoirEditor::partRects (int count) const
{
    std::vector<juce::Rectangle<int>> r;
    const int cols = 4, gap = 6, w = (partsR.getWidth() - gap * (cols - 1)) / cols, h = 26;
    for (int i = 0; i < count; ++i)
        r.push_back ({ partsR.getX() + (i % cols) * (w + gap), partsR.getY() + 32 + (i / cols) * (h + 6), w, h });
    return r;
}

void TopChoirEditor::drawUi (juce::Graphics& g)
{
    g.fillAll (bg);
    g.drawImageAt (space, 0, 0);
    auto section = [&] (int y0, int y1, juce::Colour c)
    {
        g.setColour (c); g.fillRect (0, y0, W, y1 - y0);
        juce::ColourGradient lg (line.withAlpha (0.0f), 0.0f, 0.0f, line.withAlpha (0.0f), (float) W, 0.0f, false); lg.addColour (0.5, line);
        g.setGradientFill (lg); g.fillRect (0, y1 - 1, W, 1);
    };
    section (0, 84, panel.withMultipliedAlpha (0.6f)); section (84, 216, panelHi); section (216, 366, panel); section (366, 510, panel); section (510, 738, panel); section (738, H, panel);
    // titulo con brillo de estrella y una orbita alrededor
    {
        g.setColour (coral.withAlpha (0.35f));
        g.drawEllipse (juce::Rectangle<float> (140, 26, 250, 34), 1.0f);
        g.setColour (cyan); g.fillEllipse (378, 38, 5, 5);
        g.setColour (cyan.withAlpha (0.25f)); g.fillEllipse (374, 34, 13, 13);
    }
    g.setFont (sans (40.0f, true)); g.setColour (gold.withAlpha (0.25f));
    g.drawText ("TOP CHOIR", 150, 18, 230, 50, juce::Justification::centred);
    g.setColour (gold); g.drawText ("TOP CHOIR", 149, 16, 230, 50, juce::Justification::centred);
    g.setFont (sans (10.0f)); g.setColour (dim);
    g.drawText ("BY DJ PAVA HM MUSIC", 150, 62, 230, 14, juce::Justification::centred);
    // forma de onda
    auto w = waveR.toFloat();
    g.setGradientFill (juce::ColourGradient (coral, w.getCentreX(), w.getCentreY(), coralDark.darker (0.4f), w.getX(), w.getY(), true));
    g.fillRoundedRectangle (w, 6);
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawRoundedRectangle (w, 6, 1.5f);
    buildPeaks();
    if (proc.hasVoice() && ! peaks.empty())
    {
        g.setColour (star);
        for (size_t i = 0; i < peaks.size(); ++i)
        {
            const float h = std::max (1.0f, peaks[i] * (w.getHeight() * 0.42f));
            g.fillRect (w.getX() + 4 + (float) i, w.getCentreY() - h, 1.0f, h * 2);
        }
        const auto& b = proc.hasChoir() ? proc.getChoir() : proc.getVoice();
        if (proc.playing.load() && b.getNumSamples() > 0)
        {
            const float x = w.getX() + 4 + (float) (proc.playPos.load() / b.getNumSamples()) * (w.getWidth() - 8);
            g.setColour (juce::Colours::white); g.fillRect (x, w.getY() + 4, 2.0f, w.getHeight() - 8);
        }
        g.setFont (sans (11.0f, true)); g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.drawText (proc.hasChoir() ? U ("CORO") : U ("VOZ ORIGINAL"), w.reduced (8, 4), juce::Justification::topLeft);
    }
    else
    {
        g.setColour (star.withAlpha (0.6f)); g.fillRect (w.getX() + 6, w.getCentreY(), w.getWidth() - 12, 1.5f);
    }
    // nombre del archivo
    g.setFont (sans (19.0f)); g.setColour (text);
    g.drawText (proc.hasVoice() ? proc.getVoiceFile().getFileName() : U ("Sin archivo"), 74, 196, 340, 22, juce::Justification::centredLeft, true);
    {
        juce::Path doc; doc.addRoundedRectangle (40.0f, 199.0f, 14.0f, 17.0f, 2.0f);
        g.setColour (text); g.strokePath (doc, juce::PathStrokeType (1.5f));
    }
    // zona para soltar archivos
    {
        auto d = dropR.toFloat();
        juce::Path border; border.addRoundedRectangle (d, 6);
        juce::Path dashed; const float dl[] { 8, 6 };
        juce::PathStrokeType (1.6f).createDashedStroke (dashed, border, dl, 2);
        g.setColour (dragOver ? cyan : dim.withAlpha (0.7f)); g.fillPath (dashed);
        if (dragOver) { g.setColour (cyan.withAlpha (0.08f)); g.fillRoundedRectangle (d, 6); }
        g.setFont (sans (16.0f)); g.setColour (dim);
        g.drawText (U ("Arrastra tu voz aquí o"), d.withHeight (d.getHeight() * 0.5f), juce::Justification::centredBottom);
    }
    // filas de selectores
    auto label = [&] (const juce::String& t, int y, int h = 50)
    {
        g.setFont (sans (21.0f)); g.setColour (text); g.drawText (t, 22, y, 180, h, juce::Justification::centredLeft);
        g.setColour (dim.withAlpha (0.3f)); g.fillRect (22 + (int) juce::GlyphArrangement::getStringWidth (sans (21.0f), t) + 10, y + h / 2, 30, 1);
    };
    auto redBox = [&] (juce::Rectangle<int> r, const juce::String& t)
    {
        auto f = r.toFloat().reduced (1.5f);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (f.translated (0, 2), 6);
        g.setGradientFill (juce::ColourGradient (coral, f.getCentreX(), f.getCentreY(), coralDark, f.getX(), f.getY(), true));
        g.fillRoundedRectangle (f, 6);
        g.setFont (sans (19.0f)); g.setColour (text); g.drawFittedText (t, r.reduced (4, 0), juce::Justification::centred, 1);
    };
    label (U ("Modelo"), 384); label (U ("Micrófono"), 446);
    if ((int) proc.apvts.getRawParameterValue ("model")->load() == choir::crowdModelIndex())
    {
        // modo concierto: un publico de estrellas
        juce::Random r (5);
        for (int row = 0; row < 3; ++row)
            for (int k = 0; k < 6 + row; ++k)
            {
                const float x = 140.0f + (float) k * 10.0f - (float) row * 5.0f + r.nextFloat() * 3.0f, y = 398.0f + (float) row * 9.0f + r.nextFloat() * 2.0f;
                const float sz = 3.0f + (float) row * 0.8f;
                g.setColour (cyan.withAlpha (0.18f)); g.fillEllipse (x - sz, y - sz, sz * 2.0f, sz * 2.0f);
                g.setColour ((k + row) % 3 == 0 ? gold : star); g.fillEllipse (x - sz * 0.45f, y - sz * 0.45f, sz * 0.9f, sz * 0.9f);
            }
        g.setFont (sans (10.0f, true)); g.setColour (cyan);
        g.drawText (U ("PÚBLICO"), 128, 424, 80, 12, juce::Justification::centred);
    }
    redBox ({ 262, 384, 106, 50 }, choir::modelNames()[(int) proc.apvts.getRawParameterValue ("model")->load()]);
    redBox ({ 262, 446, 106, 50 }, choir::micNames()[(int) proc.apvts.getRawParameterValue ("mic")->load()]);
    label (U ("Octavas"), 524); label (U ("Armonías"), 582);
    g.setFont (sans (19.0f)); g.setColour (text);
    g.drawText (U ("Tercera"), 196, 642, 98, 38, juce::Justification::centredRight);
    g.drawText (U ("Quinta"), 196, 688, 98, 38, juce::Justification::centredRight);
    // generar
    label (U ("Crear coro"), 744);
    g.setFont (sans (12.0f, true)); g.setColour (dim);
    g.drawText ("MONO / ST", 150, 788, 70, 14, juce::Justification::centred);
    if (proc.isRendering())
    {
        auto pr = juce::Rectangle<float> (234, 800, 186, 6);
        g.setColour (line); g.fillRoundedRectangle (pr, 3);
        g.setColour (cyan); g.fillRoundedRectangle (pr.withWidth (pr.getWidth() * proc.renderProgress()), 3);
    }
    // resultado: arrastrar al DAW
    {
        auto r = resultR.toFloat().withTrimmedTop (4);
        if (proc.hasChoir())
        {
            g.setColour (cyan.withAlpha (0.1f)); g.fillRoundedRectangle (r.withTrimmedRight (120), 6);
            g.setColour (cyan.withAlpha (0.6f)); g.drawRoundedRectangle (r.withTrimmedRight (120), 6, 1.2f);
            g.setFont (sans (13.0f, true)); g.setColour (cyan);
            g.drawText (U ("ARRASTRA EL CORO A FL STUDIO >>"), r.withTrimmedRight (120).withHeight (30).translated (10, 4), juce::Justification::centredLeft);
            g.setFont (sans (12.0f)); g.setColour (text);
            g.drawText (proc.getChoirFile().getFileName(), r.withTrimmedRight (124).withTrimmedTop (30).translated (10, 0), juce::Justification::centredLeft, true);
        }
        else
        {
            g.setFont (sans (13.0f)); g.setColour (dim);
            g.drawFittedText (status.isNotEmpty() ? status : (proc.hasVoice() ? U ("Elige las voces y pulsa Crear Voces.") : U ("Carga una voz para empezar (WAV, AIFF, FLAC, MP3).")),
                              r.withTrimmedRight (120).toNearestInt().reduced (8, 0), juce::Justification::centredLeft, 2);
        }
    }
    // voces separadas: cada parte en su propio WAV para arrastrarla a su pista
    {
        const auto parts = proc.getParts();
        g.setFont (sans (13.0f, true)); g.setColour (text);
        g.drawText (U ("VOCES SEPARADAS"), partsR.getX() + 2, partsR.getY() + 2, 200, 24, juce::Justification::centredLeft);
        if (parts.empty())
        {
            g.setFont (sans (12.0f)); g.setColour (dim);
            g.drawFittedText (U ("Al crear el coro, cada voz sale también en su propio audio para llevarla a su pista en FL Studio."),
                              partsR.withTrimmedTop (30).reduced (4, 0), juce::Justification::centredLeft, 2);
        }
        else
        {
            auto all = allPartsR().toFloat();
            g.setGradientFill (juce::ColourGradient (coral, all.getCentreX(), all.getCentreY(), coralDark, all.getX(), all.getY(), true));
            g.fillRoundedRectangle (all, 5);
            g.setColour (cyan.withAlpha (0.7f)); g.drawRoundedRectangle (all, 5, 1.0f);
            g.setFont (sans (12.0f, true)); g.setColour (text);
            g.drawText (U ("TODAS >>"), all, juce::Justification::centred);
            const auto rs = partRects ((int) parts.size());
            for (size_t i = 0; i < parts.size(); ++i)
            {
                auto r = rs[i].toFloat();
                g.setColour (cyan.withAlpha (0.08f)); g.fillRoundedRectangle (r, 5);
                g.setColour (cyan.withAlpha (0.5f)); g.drawRoundedRectangle (r, 5, 1.0f);
                g.setColour (gold); g.fillEllipse (r.getX() + 6, r.getCentreY() - 2.5f, 5, 5);
                g.setFont (sans (11.0f, true)); g.setColour (text);
                g.drawFittedText (parts[i].name, rs[i].withTrimmedLeft (14).reduced (2, 0), juce::Justification::centred, 1);
            }
        }
    }
}

void TopChoirEditor::timerCallback()
{
    const auto* m = proc.apvts.getRawParameterValue ("scale");
    static const char* scales[] { "Cromática", "Mayor", "Menor" };
    scaleBtn.setButtonText (U ("Escala · ") + U (scales[juce::jlimit (0, 2, (int) m->load())]));
    const juce::StringArray keys { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    keyBtn.setButtonText (U ("Tono · ") + keys[(int) proc.apvts.getRawParameterValue ("key")->load()]);
    stereoBtn.setButtonText (stereoBtn.getToggleState() ? "ST" : "MONO");
    play.setButtonText (proc.playing.load() ? "||" : ">");
    create.setEnabled (proc.hasVoice() && ! proc.isRendering());
    create.setButtonText (proc.isRendering() ? U ("Creando... ") + juce::String (juce::roundToInt (proc.renderProgress() * 100)) + "%" : U ("Crear Voces"));
    openFolder.setVisible (proc.hasChoir());
    browseBtn.setVisible (true);
    repaint();
}

bool TopChoirEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".aif") || f.endsWithIgnoreCase (".aiff") || f.endsWithIgnoreCase (".flac") || f.endsWithIgnoreCase (".mp3")) return true;
    return false;
}
void TopChoirEditor::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    if (! files.isEmpty()) status = proc.loadVoice (juce::File (files[0])) ? juce::String() : U ("No se pudo abrir ese archivo.");
    peaks.clear(); repaint();
}
void TopChoirEditor::browse()
{
    chooser = std::make_unique<juce::FileChooser> (U ("Elige tu voz"), juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.mp3");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (f.existsAsFile()) { status = proc.loadVoice (f) ? juce::String() : U ("No se pudo abrir ese archivo."); peaks.clear(); repaint(); }
    });
}
void TopChoirEditor::showSettings()
{
    juce::PopupMenu m;
    m.addItem (1, U ("Abrir carpeta de coros"));
    m.addItem (2, U ("Detectar tonalidad de la voz"), proc.hasVoice());
    m.addItem (3, U ("Incluir unísono (mismas notas que tu voz)"), true, proc.apvts.getRawParameterValue ("unison")->load() > 0.5f);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&gear), [this] (int r)
    {
        if (r == 1) { TopChoirProcessor::outputFolder().createDirectory(); TopChoirProcessor::outputFolder().startAsProcess(); }
        if (r == 2) status = proc.autoDetectKey() ? U ("Tonalidad detectada") : U ("No se pudo detectar la tonalidad");
        if (r == 3) { auto* p = proc.apvts.getParameter ("unison"); p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f); }
    });
}
void TopChoirEditor::mouseUp (const juce::MouseEvent&) {}
void TopChoirEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (! proc.hasChoir() || e.getDistanceFromDragStart() <= 6) return;
    const auto down = e.getEventRelativeTo (&surface).getMouseDownPosition();
    // arrastrar el coro terminado al DAW
    if (resultR.withTrimmedRight (120).contains (down))
    {
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ proc.getChoirFile().getFullPathName() }, false, this);
        return;
    }
    // o una parte sola, o todas a la vez (FL Studio pone cada archivo en su propia pista, desde el mismo punto)
    const auto parts = proc.getParts();
    juce::StringArray files;
    if (allPartsR().contains (down))
        for (auto& pt : parts) files.add (pt.file.getFullPathName());
    else
    {
        const auto rs = partRects ((int) parts.size());
        for (size_t i = 0; i < rs.size(); ++i) if (rs[i].contains (down)) files.add (parts[i].file.getFullPathName());
    }
    if (! files.isEmpty()) juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this);
}
