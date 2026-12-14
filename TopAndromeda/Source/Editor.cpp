#include "Editor.h"

namespace andro
{
using juce::String;
static String U (const char* s) { return String::fromUTF8 (s); }
static juce::Font font (float size, bool bold = false) { return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain)); }
static String upper (const String& s)
{
    // toUpperCase depende del idioma del sistema: los acentos se pasan a mano
    auto r = s.toUpperCase();
    const char* lo[] { "á", "é", "í", "ó", "ú", "ñ", "ü" };
    const char* up[] { "Á", "É", "Í", "Ó", "Ú", "Ñ", "Ü" };
    for (int i = 0; i < 7; ++i) r = r.replace (String::fromUTF8 (lo[i]), String::fromUTF8 (up[i]));
    return r;
}

//==============================================================================
Look::Look()
{
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::backgroundColourId, col::panel2);
    setColour (juce::PopupMenu::backgroundColourId, col::panel);
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::violet.withAlpha (0.45f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::PopupMenu::headerTextColourId, col::cyan);
    setColour (juce::TextButton::textColourOffId, col::text);
    setColour (juce::TextButton::buttonOnColourId, col::violet);
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::AlertWindow::backgroundColourId, col::panel);
    setColour (juce::AlertWindow::textColourId, col::text);
    setColour (juce::AlertWindow::outlineColourId, col::violet);
    setColour (juce::TextEditor::backgroundColourId, col::bg);
    setColour (juce::TextEditor::textColourId, col::text);
    setColour (juce::TextEditor::outlineColourId, col::line);
    setColour (juce::TextEditor::focusedOutlineColourId, col::violet);
}

void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const auto c = b.getCentre();
    const float R = std::min (b.getWidth(), b.getHeight()) * 0.5f;
    const float ang = a0 + pos * (a1 - a0);
    const float alpha = s.isEnabled() ? 1.0f : 0.35f;

    // orbita completa
    juce::Path track; track.addCentredArc (c.x, c.y, R - 3.0f, R - 3.0f, 0.0f, a0, a1, true);
    g.setColour (col::line.withMultipliedAlpha (alpha));
    g.strokePath (track, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // orbita recorrida, con brillo
    juce::Path arc; arc.addCentredArc (c.x, c.y, R - 3.0f, R - 3.0f, 0.0f, a0, ang, true);
    g.setColour (accent.withAlpha (0.25f * alpha));
    g.strokePath (arc, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent.withMultipliedAlpha (alpha));
    g.strokePath (arc, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // luna sobre la orbita
    const auto moon = c.getPointOnCircumference (R - 3.0f, ang);
    g.setColour (juce::Colours::white.withAlpha (0.25f * alpha)); g.fillEllipse (moon.x - 7.0f, moon.y - 7.0f, 14.0f, 14.0f);
    g.setColour (juce::Colours::white.withMultipliedAlpha (alpha)); g.fillEllipse (moon.x - 3.5f, moon.y - 3.5f, 7.0f, 7.0f);

    // planeta
    const float kr = R * 0.6f;
    g.setColour (accent.withAlpha (0.12f * alpha)); g.fillEllipse (c.x - kr * 1.25f, c.y - kr * 1.25f, kr * 2.5f, kr * 2.5f);
    juce::ColourGradient body (accent.brighter (0.6f), c.x - kr * 0.45f, c.y - kr * 0.5f, col::bg, c.x + kr * 0.8f, c.y + kr * 0.9f, true);
    body.addColour (0.45, accent.darker (0.35f));
    g.setGradientFill (body);
    g.setOpacity (alpha);
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
    g.setOpacity (1.0f);
    // anillo del planeta
    juce::Path ring; ring.addEllipse (-kr * 1.45f, -kr * 0.32f, kr * 2.9f, kr * 0.64f);
    ring.applyTransform (juce::AffineTransform::rotation (-0.35f).translated (c.x, c.y));
    g.setColour (juce::Colours::white.withAlpha (0.28f * alpha));
    g.strokePath (ring, juce::PathStrokeType (1.2f));
    // marca del valor sobre la superficie
    const auto p1 = c.getPointOnCircumference (kr * 0.25f, ang), p2 = c.getPointOnCircumference (kr * 0.82f, ang);
    g.setColour (juce::Colours::white.withAlpha (0.9f * alpha));
    g.drawLine ({ p1, p2 }, 2.2f);
}

void Look::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle st, juce::Slider& s)
{
    const auto accent = s.findColour (juce::Slider::trackColourId);
    if (st == juce::Slider::LinearVertical)
    {
        const float cx = (float) x + (float) w * 0.5f;
        const auto tr = juce::Rectangle<float> (cx - 2.0f, (float) y, 4.0f, (float) h);
        g.setColour (col::line); g.fillRoundedRectangle (tr, 2.0f);
        g.setColour (accent); g.fillRoundedRectangle (tr.withTop (pos), 2.0f);
        g.setColour (accent.withAlpha (0.3f)); g.fillEllipse (cx - 10.0f, pos - 10.0f, 20.0f, 20.0f);
        g.setColour (juce::Colours::white); g.fillEllipse (cx - 6.0f, pos - 6.0f, 12.0f, 12.0f);
        return;
    }
    const float cy = (float) y + (float) h * 0.5f;
    const auto tr = juce::Rectangle<float> ((float) x, cy - 2.0f, (float) w, 4.0f);
    g.setColour (col::line); g.fillRoundedRectangle (tr, 2.0f);
    juce::ColourGradient grad (accent.darker (0.4f), (float) x, cy, accent.brighter (0.3f), pos, cy, false);
    g.setGradientFill (grad); g.fillRoundedRectangle (tr.withRight (pos), 2.0f);
    g.setColour (accent.withAlpha (0.3f)); g.fillEllipse (pos - 10.0f, cy - 10.0f, 20.0f, 20.0f);
    g.setColour (juce::Colours::white); g.fillEllipse (pos - 6.0f, cy - 6.0f, 12.0f, 12.0f);
}

void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const auto accent = b.findColour (juce::TextButton::buttonOnColourId);
    const float a = b.isEnabled() ? 1.0f : 0.4f;
    const float rad = r.getHeight() * 0.5f;
    if (on)
    {
        juce::ColourGradient grad (accent.withAlpha (0.55f * a), r.getX(), r.getY(), accent.darker (0.5f).withAlpha (0.55f * a), r.getRight(), r.getBottom(), false);
        g.setGradientFill (grad); g.fillRoundedRectangle (r, rad);
        g.setColour (accent.brighter (0.3f).withMultipliedAlpha (a)); g.drawRoundedRectangle (r, rad, 1.2f);
        return;
    }
    g.setColour ((over ? col::panel2.brighter (0.15f) : col::panel2).withAlpha (0.85f * a).darker (down ? 0.2f : 0.0f));
    g.fillRoundedRectangle (r, rad);
    g.setColour ((over ? accent.withAlpha (0.7f) : col::line).withMultipliedAlpha (a)); g.drawRoundedRectangle (r, rad, 1.0f);
}

void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour ((b.getToggleState() ? juce::Colours::white : col::text.withAlpha (0.85f)).withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.4f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 0), juce::Justification::centred, 1, 0.8f);
}

void Look::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (col::panel2.withAlpha (0.9f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (col::line.brighter (0.2f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    juce::Path arrow; const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (col::cyan); g.fillPath (arrow);
}

void Look::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (12, 1, box.getWidth() - 34, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void Look::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (col::panel);
    g.setColour (col::violet.withAlpha (0.6f)); g.drawRect (0, 0, w, h, 1);
}

//==============================================================================
static String valueText (juce::RangedAudioParameter* prm)
{
    if (prm == nullptr) return {};
    const float x = prm->convertFrom0to1 (prm->getValue());
    const auto lab = prm->getLabel();
    if (lab == "Hz") return x >= 1000.0f ? String (x / 1000.0f, x >= 10000.0f ? 1 : 2) + " kHz" : String (juce::roundToInt (x)) + " Hz";
    if (lab == "dB") return (x > 0.05f ? "+" : "") + String (x, 1) + " dB";
    if (lab == "%") return String (juce::roundToInt (x)) + " %";
    if (lab == "ms") return String (juce::roundToInt (x)) + " ms";
    if (lab == "s") return String (x, 2) + " s";
    if (lab == "ct") return String (juce::roundToInt (x)) + " ct";
    return String (x, 2);
}

PlanetKnob::PlanetKnob (Processor& p, const String& paramId, const String& t, juce::Colour c, bool b) : proc (p), title (t), big (b)
{
    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);
    bind (paramId);
}

void PlanetKnob::bind (const String& paramId)
{
    att.reset();
    id = paramId;
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, slider);
    if (auto* prm = proc.apvts.getParameter (id))
        slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    repaint();
}

void PlanetKnob::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (big ? 24 : 17);
    r.removeFromBottom (big ? 28 : 20);
    const int d = std::min ({ r.getWidth(), r.getHeight(), big ? 190 : 96 });
    slider.setBounds (r.withSizeKeepingCentre (d, d));
}

void PlanetKnob::paint (juce::Graphics& g)
{
    g.setColour (col::muted);
    g.setFont (font (big ? 14.0f : 11.0f, true));
    g.drawText (upper (title), getLocalBounds().removeFromTop (big ? 24 : 17), juce::Justification::centred);
    g.setColour (col::text);
    g.setFont (font (big ? 19.0f : 13.5f, true));
    g.drawText (valueText (proc.apvts.getParameter (id)), getLocalBounds().removeFromBottom (big ? 28 : 20), juce::Justification::centred);
}

//==============================================================================
Seg::Seg (Processor& p, const String& paramId, juce::Colour c, juce::StringArray labels)
{
    auto* prm = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (paramId));
    jassert (prm != nullptr);
    if (labels.isEmpty()) labels = prm->choices;
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (labels[i]));
        b->setColour (juce::TextButton::buttonOnColourId, c);
        b->getProperties().set ("small", true);
        b->onClick = [this, i] { if (att) att->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    att = std::make_unique<juce::ParameterAttachment> (*prm, [this] (float v) { current = juce::roundToInt (v); refresh(); }, nullptr);
    att->sendInitialUpdate();
}

void Seg::refresh()
{
    for (int i = 0; i < buttons.size(); ++i) buttons[i]->setToggleState (i == current, juce::dontSendNotification);
}

void Seg::resized()
{
    auto r = getLocalBounds();
    const int w = r.getWidth() / std::max (1, buttons.size());
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setBounds (i == buttons.size() - 1 ? r : r.removeFromLeft (w).withTrimmedRight (4));
}

//==============================================================================
HSlider::HSlider (Processor& p, const String& paramId, const String& t, juce::Colour c) : title (t)
{
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::trackColourId, c);
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, paramId, slider);
    if (auto* prm = p.apvts.getParameter (paramId))
        slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
}

void HSlider::resized() { slider.setBounds (getLocalBounds().withTrimmedTop (16).reduced (2, 0)); }

void HSlider::paint (juce::Graphics& g)
{
    const double v = slider.getValue();
    const String vs = slider.getMaximum() > 200.0 ? (v >= 1000.0 ? String (v / 1000.0, 1) + " kHz" : String (juce::roundToInt (v)) + " Hz")
                                                  : String (juce::roundToInt (v)) + " %";
    auto top = getLocalBounds().removeFromTop (16);
    g.setFont (font (11.0f, true));
    g.setColour (col::muted); g.drawText (upper (title), top, juce::Justification::centredLeft);
    g.setColour (col::text); g.drawText (vs, top, juce::Justification::centredRight);
}

//==============================================================================
StarToggle::StarToggle (Processor& p, const String& paramId, const String& label, juce::Colour c) : juce::ToggleButton (label), colour (c)
{
    att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, paramId, *this);
}

static juce::Path starPath (juce::Point<float> c, float r)
{
    juce::Path p;
    p.addStar (c, 4, r * 0.38f, r, 0.0f);
    return p;
}

void StarToggle::paintButton (juce::Graphics& g, bool over, bool)
{
    const bool on = getToggleState();
    auto r = getLocalBounds().toFloat();
    const juce::Point<float> c (r.getX() + 11.0f, r.getCentreY());
    if (on)
    {
        g.setColour (colour.withAlpha (0.25f)); g.fillEllipse (c.x - 10.0f, c.y - 10.0f, 20.0f, 20.0f);
        g.setColour (colour.brighter (0.4f)); g.fillPath (starPath (c, 8.0f));
    }
    else { g.setColour (col::line.brighter (0.3f)); g.strokePath (starPath (c, 7.0f), juce::PathStrokeType (1.2f)); }
    g.setColour (on ? col::text : (over ? col::text : col::muted));
    g.setFont (font (12.0f, true));
    g.drawText (getButtonText(), r.withTrimmedLeft (26.0f), juce::Justification::centredLeft);
}

//==============================================================================
void LevelMeter::setLevel (float db)
{
    const float nl = db > level ? db : level - 1.2f;
    float np = peak; int nh = hold;
    if (db >= np) { np = db; nh = 40; }
    else if (--nh < 0) np -= 0.6f;
    if (std::abs (nl - level) > 0.05f || std::abs (np - peak) > 0.05f) { level = nl; peak = np; hold = nh; repaint(); }
    else { level = nl; peak = np; hold = nh; }
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::muted); g.setFont (font (10.5f, true));
    g.drawText (title, r.removeFromTop (16.0f), juce::Justification::centred);
    auto txt = r.removeFromBottom (20.0f);
    const auto bar = r.withSizeKeepingCentre (12.0f, r.getHeight());
    g.setColour (col::bg.withAlpha (0.8f)); g.fillRoundedRectangle (bar, 6.0f);
    g.setColour (col::line); g.drawRoundedRectangle (bar, 6.0f, 1.0f);
    auto norm = [] (float db) { return juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 63.0f); };
    const float h = bar.getHeight() - 4.0f, fillH = h * norm (level);
    if (fillH > 0.0f)
    {
        juce::ColourGradient grad (col::cyan, 0.0f, bar.getBottom(), col::pink, 0.0f, bar.getY(), false);
        grad.addColour (0.7, col::violet);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bar.reduced (2.0f).withTop (bar.getBottom() - 2.0f - fillH), 4.0f);
    }
    if (peak > -60.0f)
    {
        g.setColour (col::text);
        g.fillRect (bar.getX() + 2.0f, bar.getBottom() - 2.0f - h * norm (peak), bar.getWidth() - 4.0f, 2.0f);
    }
    g.setColour (col::text); g.setFont (font (12.0f, true));
    g.drawText (peak <= -59.0f ? U ("-\xe2\x88\x9e") : String (peak, 1), txt, juce::Justification::centred);
}

//==============================================================================
void GalaxyDial::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const float R = std::min (b.getWidth(), b.getHeight()) * 0.5f - 6.0f;
    const float spin = (st == 1 ? time * 0.9f : time * 0.12f);

    // halo
    juce::ColourGradient halo (col::violet.withAlpha (hover ? 0.38f : 0.28f), c.x, c.y, col::violet.withAlpha (0.0f), c.x + R, c.y, true);
    g.setGradientFill (halo); g.fillEllipse (c.x - R, c.y - R, R * 2.0f, R * 2.0f);

    // brazos en espiral: cada estrella se enciende cuando el escaneo pasa por ella
    const int perArm = 90;
    for (int arm = 0; arm < 3; ++arm)
        for (int i = 0; i < perArm; ++i)
        {
            const float f = (float) i / (float) perArm;
            const float theta = f * 4.2f + (float) arm * juce::MathConstants<float>::twoPi / 3.0f + spin;
            const float rr = R * (0.12f + 0.86f * f);
            const float jitter = std::sin ((float) (i * 37 + arm * 11)) * R * 0.035f;
            const juce::Point<float> p (c.x + (rr + jitter) * std::cos (theta), c.y + (rr + jitter) * 0.82f * std::sin (theta));
            const float sz = 1.4f + 2.6f * (1.0f - f) * (0.6f + 0.4f * std::abs (std::sin ((float) i * 1.7f)));
            juce::Colour cc = col::line.brighter (0.4f).withAlpha (0.55f);
            if (st == 2) cc = col::green.interpolatedWith (col::cyan, f).withAlpha (0.9f);
            else if (st == 1)
            {
                if (f <= prog) cc = col::cyan.interpolatedWith (col::pink, f).withAlpha (0.95f);
                else cc = col::line.brighter (0.5f).withAlpha (0.35f + 0.25f * (0.5f + 0.5f * std::sin (time * 5.0f - (float) i * 0.3f)));
            }
            else cc = col::violet.interpolatedWith (col::cyan, f).withAlpha (0.55f);
            g.setColour (cc.withAlpha (cc.getFloatAlpha() * 0.3f)); g.fillEllipse (p.x - sz * 1.8f, p.y - sz * 1.8f, sz * 3.6f, sz * 3.6f);
            g.setColour (cc); g.fillEllipse (p.x - sz * 0.5f, p.y - sz * 0.5f, sz, sz);
        }

    // nucleo
    const float core = R * 0.36f;
    juce::ColourGradient cg (juce::Colours::white.withAlpha (0.95f), c.x, c.y, (st == 2 ? col::green : col::violet).withAlpha (0.0f), c.x + core, c.y, true);
    cg.addColour (0.35, (st == 1 ? col::cyan : st == 2 ? col::green : col::violet).withAlpha (0.6f));
    g.setGradientFill (cg); g.fillEllipse (c.x - core, c.y - core, core * 2.0f, core * 2.0f);

    // texto
    g.setColour (col::bg.withAlpha (0.55f));
    g.fillRoundedRectangle (juce::Rectangle<float> (c.x - 90.0f, c.y + R * 0.52f, 180.0f, 46.0f), 12.0f);
    g.setColour (col::text); g.setFont (font (17.0f, true));
    const String main = st == 1 ? U ("Escaneando ") + String (juce::roundToInt (prog * 100.0f)) + " %" : st == 2 ? U ("Listo") : U ("Escanear voz");
    const String sub  = st == 1 ? U ("pulsa para detener") : st == 2 ? U ("pulsa para repetir") : U ("hasta 15 segundos");
    g.drawText (main, juce::Rectangle<float> (c.x - 90.0f, c.y + R * 0.52f + 3.0f, 180.0f, 22.0f), juce::Justification::centred);
    g.setColour (col::muted); g.setFont (font (11.5f));
    g.drawText (sub, juce::Rectangle<float> (c.x - 90.0f, c.y + R * 0.52f + 24.0f, 180.0f, 16.0f), juce::Justification::centred);
}

//==============================================================================
EqGraph::EqGraph (Processor& p) : proc (p)
{
    fftData.assign (8192, 0.0f);
    buf.assign (4096, 0.0f);
    window.resize (4096);
    for (int i = 0; i < 4096; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / 4095.0f);
}

float EqGraph::xForFreq (double f) const { return (float) (std::log (f / 20.0) / std::log (1000.0)) * (float) getWidth(); }
double EqGraph::freqForX (float x) const  { return 20.0 * std::pow (1000.0, juce::jlimit (0.0, 1.0, (double) x / std::max (1, getWidth()))); }
float EqGraph::yForDb (float db) const    { return (float) getHeight() * (0.5f - db / 40.0f); }
float EqGraph::dbForY (float y) const     { return (0.5f - y / (float) std::max (1, getHeight())) * 40.0f; }

static bool typeHasGain (int type) { return type == eqBell || type == eqHighShelf || type == eqLowShelf; }

juce::Point<float> EqGraph::nodePos (int b) const
{
    const int type = (int) proc.eqGet (b, efType);
    return { xForFreq (proc.eqGet (b, efFreq)), yForDb (typeHasGain (type) ? proc.eqGet (b, efGain) : 0.0f) };
}

void EqGraph::rebuildCurve()
{
    // la curva solo se recalcula si cambio algun ajuste del EQ
    std::vector<float> key;
    key.reserve (numEqBands * numEqFields + 3);
    key.push_back (proc.get (pEqOn)); key.push_back ((float) getWidth()); key.push_back ((float) proc.getSampleRateSafe());
    for (int b = 0; b < numEqBands; ++b)
        for (int f = 0; f < numEqFields; ++f) key.push_back (proc.eqGet (b, (EqField) f));
    if (key == lastKey) return;
    lastKey = key;
    const bool eqOn = proc.get (pEqOn) >= 0.5f;
    curve.clear();
    for (int x = 0; x <= getWidth(); x += 2)
    {
        const float y = yForDb (eqOn ? juce::jlimit (-24.0f, 24.0f, proc.eqMagnitudeDb (freqForX ((float) x))) : 0.0f);
        if (x == 0) curve.startNewSubPath ((float) x, y); else curve.lineTo ((float) x, y);
    }
}

void EqGraph::update()
{
    if (! isShowing()) return;
    proc.tapPost.read (buf.data(), 4096);
    std::fill (fftData.begin(), fftData.end(), 0.0f);
    for (int i = 0; i < 4096; ++i) fftData[(size_t) i] = buf[(size_t) i] * window[(size_t) i];
    fft.performFrequencyOnlyForwardTransform (fftData.data());
    const int w = std::max (1, getWidth());
    if ((int) smooth.size() != w) smooth.assign ((size_t) w, -100.0f);
    const double sr = proc.getSampleRateSafe();
    for (int x = 0; x < w; ++x)
    {
        const double f0 = freqForX ((float) x), f1 = freqForX ((float) x + 1.0f);
        int k0 = (int) (f0 / sr * 4096.0), k1 = std::max (k0 + 1, (int) (f1 / sr * 4096.0));
        k0 = juce::jlimit (1, 2047, k0); k1 = juce::jlimit (k0 + 1, 2048, k1);
        float m = 0.0f;
        for (int k = k0; k < k1; ++k) m = std::max (m, fftData[(size_t) k]);
        const float db = juce::Decibels::gainToDecibels (m / 1024.0f, -100.0f) + 4.5f * (float) std::log2 (std::max (1.0, f0 / 1000.0));
        auto& s = smooth[(size_t) x];
        s = db > s ? db : s + (db - s) * 0.18f;
    }
    rebuildCurve();
    repaint();
}

void EqGraph::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::bg.withAlpha (0.78f)); g.fillRoundedRectangle (r, 10.0f);
    // nebulosa de fondo
    {
        juce::ColourGradient n1 (col::violet.withAlpha (0.16f), r.getWidth() * 0.3f, r.getHeight() * 0.6f, col::violet.withAlpha (0.0f), r.getWidth() * 0.62f, r.getHeight() * 0.1f, true);
        g.setGradientFill (n1); g.fillRoundedRectangle (r, 10.0f);
        juce::ColourGradient n2 (col::pink.withAlpha (0.10f), r.getWidth() * 0.78f, r.getHeight() * 0.35f, col::pink.withAlpha (0.0f), r.getWidth(), r.getHeight(), true);
        g.setGradientFill (n2); g.fillRoundedRectangle (r, 10.0f);
    }
    g.setFont (font (10.5f));
    for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
    {
        const float x = xForFreq (f);
        g.setColour (col::line.withAlpha (0.45f)); g.drawVerticalLine ((int) x, 0.0f, r.getBottom());
        g.setColour (col::muted.withAlpha (0.8f));
        g.drawText (f >= 1000.0 ? String ((int) (f / 1000.0)) + "k" : String ((int) f), (int) x + 3, getHeight() - 15, 34, 13, juce::Justification::left);
    }
    for (float db : { -12.0f, -6.0f, 0.0f, 6.0f, 12.0f })
    {
        const float y = yForDb (db);
        g.setColour (std::abs (db) < 0.01f ? col::line.brighter (0.4f) : col::line.withAlpha (0.45f));
        g.drawHorizontalLine ((int) y, 0.0f, r.getRight());
        g.setColour (col::muted.withAlpha (0.8f));
        g.drawText ((db > 0 ? "+" : "") + String ((int) db), 6, (int) y - 13, 30, 12, juce::Justification::left);
    }
    // analizador
    if (! smooth.empty())
    {
        juce::Path sp; sp.startNewSubPath (0.0f, r.getBottom());
        for (int x = 0; x < (int) smooth.size(); ++x)
            sp.lineTo ((float) x, juce::jlimit (0.0f, r.getBottom(), r.getBottom() - (smooth[(size_t) x] + 90.0f) / 90.0f * r.getHeight()));
        sp.lineTo ((float) smooth.size(), r.getBottom()); sp.closeSubPath();
        juce::ColourGradient ag (col::cyan.withAlpha (0.22f), 0.0f, r.getHeight() * 0.4f, col::cyan.withAlpha (0.02f), 0.0f, r.getBottom(), false);
        g.setGradientFill (ag); g.fillPath (sp);
    }
    // curva del EQ
    if (curve.isEmpty()) rebuildCurve();
    const bool eqOn = proc.get (pEqOn) >= 0.5f;
    g.setColour ((eqOn ? col::pink : col::muted).withAlpha (0.3f));
    g.strokePath (curve, juce::PathStrokeType (6.0f));
    g.setColour ((eqOn ? col::pink : col::muted).withAlpha (0.95f));
    g.strokePath (curve, juce::PathStrokeType (2.2f));
    // estrellas (nodos)
    for (int b = 0; b < numEqBands; ++b)
    {
        if (proc.eqGet (b, efOn) < 0.5f) continue;
        const auto pt = nodePos (b);
        const bool sel = b == selected;
        g.setColour ((sel ? col::gold : col::cyan).withAlpha (0.25f)); g.fillEllipse (pt.x - 14.0f, pt.y - 14.0f, 28.0f, 28.0f);
        g.setColour (sel ? col::gold : col::cyan); g.fillPath (starPath (pt, sel ? 12.0f : 10.0f));
        g.setColour (col::bg); g.setFont (font (10.0f, true));
        g.drawText (String (b + 1), juce::Rectangle<float> (pt.x - 8.0f, pt.y - 7.0f, 16.0f, 14.0f), juce::Justification::centred);
    }
    if (! eqOn) { g.setColour (col::muted); g.setFont (font (13.0f, true)); g.drawText ("EQ apagado", r, juce::Justification::centred); }
    g.setColour (col::muted.withAlpha (0.7f)); g.setFont (font (10.5f));
    g.drawText (U ("Doble clic: agregar banda  \xc2\xb7  Rueda: ancho  \xc2\xb7  Clic derecho: quitar"), r.reduced (10.0f, 6.0f), juce::Justification::topRight);
}

int EqGraph::bandAt (juce::Point<float> pos) const
{
    for (int b = numEqBands; --b >= 0;)
        if (proc.eqGet (b, efOn) >= 0.5f && pos.getDistanceFrom (nodePos (b)) < 14.0f) return b;
    return -1;
}

void EqGraph::gesture (int b, bool begin)
{
    for (auto* w : { "freq", "gain" })
        if (auto* prm = proc.apvts.getParameter (eqId (b, w)))
        { if (begin) prm->beginChangeGesture(); else prm->endChangeGesture(); }
}

void EqGraph::mouseDown (const juce::MouseEvent& e)
{
    const int b = bandAt (e.position);
    if (b >= 0 && e.mods.isPopupMenu())
    {
        proc.setParam (eqId (b, "on"), 0.0f);
        repaint();
        return;
    }
    dragBand = b;
    if (dragBand >= 0) { selected = dragBand; if (onSelect) onSelect (dragBand); gesture (dragBand, true); repaint(); }
}

void EqGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (dragBand < 0) return;
    auto set = [&] (const char* w, float v)
    {
        if (auto* prm = proc.apvts.getParameter (eqId (dragBand, w))) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set ("freq", (float) freqForX (e.position.x));
    if (typeHasGain ((int) proc.eqGet (dragBand, efType))) set ("gain", juce::jlimit (-18.0f, 18.0f, dbForY (e.position.y)));
    repaint();
}

void EqGraph::mouseUp (const juce::MouseEvent&) { if (dragBand >= 0) gesture (dragBand, false); dragBand = -1; }

void EqGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (bandAt (e.position) >= 0) return;
    for (int b = 0; b < numEqBands; ++b)
        if (proc.eqGet (b, efOn) < 0.5f)
        {
            proc.setParam (eqId (b, "type"), (float) eqBell);
            proc.setParam (eqId (b, "freq"), (float) freqForX (e.position.x));
            proc.setParam (eqId (b, "gain"), juce::jlimit (-18.0f, 18.0f, dbForY (e.position.y)));
            proc.setParam (eqId (b, "q"), 1.0f);
            proc.setParam (eqId (b, "on"), 1.0f);
            selected = b; if (onSelect) onSelect (b);
            repaint();
            return;
        }
}

void EqGraph::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int b = bandAt (e.position);
    if (b < 0) return;
    const float q = proc.eqGet (b, efQ) * std::exp2 (w.deltaY * 1.5f);
    proc.setParam (eqId (b, "q"), juce::jlimit (0.1f, 10.0f, q));
    repaint();
}

//==============================================================================
juce::Rectangle<float> Keyboard::keyRect (int pc) const
{
    static const int whiteIndex[12] { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
    static const float blackPos[12] { 0, 1, 0, 2, 0, 0, 4, 0, 5, 0, 6, 0 };
    const float ww = (float) getWidth() / 7.0f, h = (float) getHeight();
    if (! isBlack (pc)) return { ww * (float) whiteIndex[pc], 0.0f, ww - 3.0f, h };
    return { ww * blackPos[pc] - ww * 0.32f, 0.0f, ww * 0.6f, h * 0.6f };
}

void Keyboard::paint (juce::Graphics& g)
{
    const int mask = (int) proc.get (pTuneMask);
    const int target = juce::roundToInt (proc.meters.targetNote.load());
    const bool voiced = proc.meters.voiced.load() && target >= 0;
    const int tpc = voiced ? ((target % 12) + 12) % 12 : -1;
    for (int pass = 0; pass < 2; ++pass)
        for (int pc = 0; pc < 12; ++pc)
        {
            if (isBlack (pc) != (pass == 1)) continue;
            const auto r = keyRect (pc);
            const bool on = (mask >> pc) & 1;
            juce::Colour c = isBlack (pc) ? juce::Colour (0xff10142e) : juce::Colour (0xff262d5c);
            if (on) c = isBlack (pc) ? col::violet.darker (0.2f) : col::violet.brighter (0.15f);
            g.setColour (c); g.fillRoundedRectangle (r, 5.0f);
            g.setColour (col::bg); g.drawRoundedRectangle (r, 5.0f, 1.2f);
            if (pc == tpc)
            {
                g.setColour (col::gold.withAlpha (0.35f)); g.fillRoundedRectangle (r.reduced (2.0f), 5.0f);
                g.setColour (col::gold); g.drawRoundedRectangle (r.reduced (2.0f), 5.0f, 2.5f);
            }
            g.setColour (on ? juce::Colours::white : col::muted);
            g.setFont (font (11.0f, true));
            g.drawText (keyNames()[pc], r.withTrimmedTop (r.getHeight() - 20.0f), juce::Justification::centred);
        }
}

void Keyboard::mouseDown (const juce::MouseEvent& e)
{
    int hit = -1;
    for (int pc = 0; pc < 12 && hit < 0; ++pc) if (isBlack (pc) && keyRect (pc).contains (e.position)) hit = pc;
    for (int pc = 0; pc < 12 && hit < 0; ++pc) if (! isBlack (pc) && keyRect (pc).contains (e.position)) hit = pc;
    if (hit < 0) return;
    const int mask = (int) proc.get (pTuneMask) ^ (1 << hit);
    if (auto* prm = proc.apvts.getParameter ("tune_mask"))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) mask));
        prm->endChangeGesture();
    }
    repaint();
}

//==============================================================================
void NoteDisplay::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::bg.withAlpha (0.7f)); g.fillRoundedRectangle (r, 10.0f);
    g.setColour (col::line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
    const bool voiced = proc.meters.voiced.load();
    const int target = juce::roundToInt (proc.meters.targetNote.load());
    g.setColour (col::muted); g.setFont (font (11.0f, true));
    g.drawText (U ("NOTA DETECTADA"), r.removeFromTop (24.0f), juce::Justification::centred);
    auto cents = r.removeFromBottom (36.0f).reduced (16.0f, 8.0f);
    g.setColour (voiced ? col::gold : col::muted.withAlpha (0.5f)); g.setFont (font (44.0f, true));
    g.drawText (voiced && target >= 0 ? noteName (target) : String ("--"), r, juce::Justification::centred);
    // barra de correccion: cuanto se mueve la voz (centro = nada)
    g.setColour (col::line); g.fillRoundedRectangle (cents.withSizeKeepingCentre (cents.getWidth(), 4.0f), 2.0f);
    const float cc = juce::jlimit (-100.0f, 100.0f, proc.meters.corrCents.load());
    const float x = cents.getCentreX() + cc / 100.0f * cents.getWidth() * 0.5f;
    g.setColour (col::cyan.withAlpha (0.35f)); g.fillEllipse (x - 8.0f, cents.getCentreY() - 8.0f, 16.0f, 16.0f);
    g.setColour (col::cyan); g.fillEllipse (x - 4.0f, cents.getCentreY() - 4.0f, 8.0f, 8.0f);
    g.setColour (col::muted); g.setFont (font (10.0f));
    g.drawText (U ("correcci\xc3\xb3n ") + String (juce::roundToInt (cc)) + " ct", cents.translated (0.0f, 12.0f), juce::Justification::centred);
}

//==============================================================================
void OrbitVU::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::bg.withAlpha (0.7f)); g.fillRoundedRectangle (r, 10.0f);
    g.setColour (col::line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
    const juce::Point<float> c (r.getCentreX(), r.getBottom() - 26.0f);
    const float R = std::min (r.getWidth() * 0.42f, r.getHeight() - 50.0f);
    const float a0 = -juce::MathConstants<float>::halfPi * 0.95f, a1 = juce::MathConstants<float>::halfPi * 0.95f;
    juce::Path track; track.addCentredArc (c.x, c.y, R, R, 0.0f, a0, a1, true);
    g.setColour (col::line); g.strokePath (track, juce::PathStrokeType (3.0f));
    // marcas 0..-20 dB
    g.setFont (font (10.0f));
    for (int db = 0; db <= 20; db += 5)
    {
        const float a = a0 + (a1 - a0) * (1.0f - (float) db / 20.0f);
        g.setColour (col::muted);
        g.drawLine (juce::Line<float> (c.getPointOnCircumference (R - 6.0f, a), c.getPointOnCircumference (R + 4.0f, a)), 1.2f);
        const auto tp = c.getPointOnCircumference (R + 16.0f, a);
        g.drawText (db == 0 ? "0" : "-" + String (db), juce::Rectangle<float> (tp.x - 14.0f, tp.y - 7.0f, 28.0f, 14.0f), juce::Justification::centred);
    }
    const float v = juce::jlimit (0.0f, 20.0f, -gr);
    const float a = a0 + (a1 - a0) * (1.0f - v / 20.0f);
    juce::Path arc; arc.addCentredArc (c.x, c.y, R, R, 0.0f, a, a1, true);
    g.setColour (col::pink.withAlpha (0.35f)); g.strokePath (arc, juce::PathStrokeType (8.0f));
    g.setColour (col::pink); g.strokePath (arc, juce::PathStrokeType (3.0f));
    const auto planet = c.getPointOnCircumference (R, a);
    g.setColour (col::gold.withAlpha (0.35f)); g.fillEllipse (planet.x - 11.0f, planet.y - 11.0f, 22.0f, 22.0f);
    g.setColour (col::gold); g.fillEllipse (planet.x - 6.0f, planet.y - 6.0f, 12.0f, 12.0f);
    g.setColour (col::text); g.setFont (font (18.0f, true));
    g.drawText (String (-v, 1) + " dB", juce::Rectangle<float> (c.x - 60.0f, c.y - 30.0f, 120.0f, 24.0f), juce::Justification::centred);
    g.setColour (col::muted); g.setFont (font (10.5f, true));
    g.drawText (U ("REDUCCI\xc3\x93N"), juce::Rectangle<float> (c.x - 60.0f, c.y - 6.0f, 120.0f, 16.0f), juce::Justification::centred);
}

//==============================================================================
void MagicCurve::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::bg.withAlpha (0.7f)); g.fillRoundedRectangle (r, 10.0f);
    g.setColour (col::line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
    auto a = r.reduced (18.0f);
    g.setColour (col::line.withAlpha (0.6f));
    g.drawLine (a.getX(), a.getCentreY(), a.getRight(), a.getCentreY(), 1.0f);
    g.drawLine (a.getCentreX(), a.getY(), a.getCentreX(), a.getBottom(), 1.0f);
    g.drawLine (a.getX(), a.getBottom(), a.getRight(), a.getY(), 1.0f);
    const bool on = proc.get (pMagicOn) >= 0.5f;
    const float amt = on ? proc.get (pMagicAmt) * 0.01f : 0.0f;
    const int type = juce::jlimit (0, 2, (int) proc.get (pCharType));
    const float k = 1.0f + amt * (type == 2 ? 6.0f : 3.5f);
    const float bias = type == 0 ? 0.12f * amt : 0.0f;
    auto shape = [&] (float x)
    {
        if (amt < 0.001f) return x;
        const float y = (std::tanh (k * x + bias) - std::tanh (bias)) / std::tanh (k);
        return juce::jlimit (-1.0f, 1.0f, type == 1 ? y + 0.15f * amt * x * x * x : y);
    };
    juce::Path p;
    for (int i = 0; i <= 200; ++i)
    {
        const float x = -1.0f + 2.0f * (float) i / 200.0f;
        const juce::Point<float> pt (a.getX() + (x + 1.0f) * 0.5f * a.getWidth(), a.getCentreY() - shape (x) * 0.5f * a.getHeight());
        if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
    }
    const auto cc = type == 0 ? col::gold : type == 1 ? col::cyan : col::pink;
    g.setColour (cc.withAlpha (0.3f)); g.strokePath (p, juce::PathStrokeType (7.0f));
    g.setColour (cc); g.strokePath (p, juce::PathStrokeType (2.4f));
    g.setColour (col::muted); g.setFont (font (10.5f, true));
    g.drawText (U ("CURVA DE LA MAGIA"), r.reduced (10.0f, 6.0f), juce::Justification::topLeft);
}

//==============================================================================
void ToneCurve::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::bg.withAlpha (0.7f)); g.fillRoundedRectangle (r, 10.0f);
    g.setColour (col::line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
    const double sr = 48000.0;
    const bool on = proc.get (pToneOn) >= 0.5f;
    const int prof = (int) proc.get (pToneProfile);
    const float gains[4] { proc.get (pToneLow), proc.get (pToneLowMid), proc.get (pToneHiMid), proc.get (pToneHigh) };
    tvc::Biquad f[4];
    for (int k = 0; k < 4; ++k)
    {
        const float gk = on ? gains[k] + toneProfileOffset (prof, k) : 0.0f;
        if (k == 0) f[k].setLowShelf (sr, toneFreqs[0], gk);
        else if (k == 3) f[k].setHighShelf (sr, toneFreqs[3], gk);
        else f[k].setPeak (sr, toneFreqs[k], 0.8, gk);
    }
    auto xFor = [&] (double fr) { return r.getX() + (float) (std::log (fr / 20.0) / std::log (1000.0)) * r.getWidth(); };
    auto yFor = [&] (float db) { return r.getCentreY() - db / 15.0f * r.getHeight() * 0.45f; };
    g.setColour (col::line.withAlpha (0.6f)); g.drawHorizontalLine ((int) yFor (0.0f), r.getX(), r.getRight());
    juce::Path p;
    for (int x = 0; x <= (int) r.getWidth(); x += 3)
    {
        const double fr = 20.0 * std::pow (1000.0, (double) x / r.getWidth());
        const double w = 2.0 * juce::MathConstants<double>::pi * fr / sr;
        const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
        double db = 0.0;
        for (auto& b : f)
        {
            const auto h = ((double) b.b0 + (double) b.b1 * z1 + (double) b.b2 * z2) / (1.0 + (double) b.a1 * z1 + (double) b.a2 * z2);
            db += 20.0 * std::log10 (std::max (1.0e-9, std::abs (h)));
        }
        const juce::Point<float> pt (r.getX() + (float) x, yFor ((float) db));
        if (x == 0) p.startNewSubPath (pt); else p.lineTo (pt);
    }
    g.setColour (col::gold.withAlpha (0.3f)); g.strokePath (p, juce::PathStrokeType (7.0f));
    g.setColour (col::gold); g.strokePath (p, juce::PathStrokeType (2.2f));
    g.setFont (font (10.0f));
    for (int k = 0; k < 4; ++k)
    {
        const float x = xFor (toneFreqs[k]);
        g.setColour (col::muted);
        g.drawText (toneFreqs[k] >= 1000.0 ? String ((int) (toneFreqs[k] / 1000.0)) + "k" : String ((int) toneFreqs[k]),
                    juce::Rectangle<float> (x - 20.0f, r.getBottom() - 16.0f, 40.0f, 14.0f), juce::Justification::centred);
    }
}

//==============================================================================
void NebulaPad::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::bg.withAlpha (0.8f)); g.fillRoundedRectangle (r, 10.0f);
    const float dx = proc.get (pDlyAmt) * 0.01f, ry = proc.get (pRevAmt) * 0.01f;
    const juce::Point<float> p (r.getX() + dx * r.getWidth(), r.getBottom() - ry * r.getHeight());
    juce::ColourGradient n1 (col::violet.withAlpha (0.35f), p.x, p.y, col::violet.withAlpha (0.0f), p.x + r.getWidth() * 0.45f, p.y, true);
    g.setGradientFill (n1); g.fillRoundedRectangle (r, 10.0f);
    juce::ColourGradient n2 (col::cyan.withAlpha (0.12f), r.getRight(), r.getY(), col::cyan.withAlpha (0.0f), r.getX(), r.getBottom(), true);
    g.setGradientFill (n2); g.fillRoundedRectangle (r, 10.0f);
    g.setColour (col::line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
    // estrellitas de fondo fijas
    juce::Random rnd (7);
    for (int i = 0; i < 60; ++i)
    {
        const float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
        g.setColour (juce::Colours::white.withAlpha (0.15f + 0.4f * rnd.nextFloat())); g.fillEllipse (x, y, 1.6f, 1.6f);
    }
    g.setColour (col::gold.withAlpha (0.3f)); g.fillEllipse (p.x - 16.0f, p.y - 16.0f, 32.0f, 32.0f);
    g.setColour (col::gold); g.fillPath (starPath (p, 11.0f));
    g.setColour (col::muted); g.setFont (font (10.5f, true));
    g.drawText (U ("M\xc3\x81S REVERB \xe2\x86\x91"), r.reduced (10.0f, 6.0f), juce::Justification::topLeft);
    g.drawText (U ("M\xc3\x81S DELAY \xe2\x86\x92"), r.reduced (10.0f, 6.0f), juce::Justification::bottomRight);
}

void NebulaPad::setFrom (juce::Point<float> pos)
{
    auto r = getLocalBounds().toFloat();
    const float dx = juce::jlimit (0.0f, 1.0f, (pos.x - r.getX()) / r.getWidth());
    const float ry = juce::jlimit (0.0f, 1.0f, (r.getBottom() - pos.y) / r.getHeight());
    if (auto* d = proc.apvts.getParameter ("dly_amt")) d->setValueNotifyingHost (d->convertTo0to1 (dx * 100.0f));
    if (auto* v = proc.apvts.getParameter ("rev_amt")) v->setValueNotifyingHost (v->convertTo0to1 (ry * 100.0f));
    repaint();
}

void NebulaPad::mouseDown (const juce::MouseEvent& e)
{
    dragging = true;
    for (auto* id : { "dly_amt", "rev_amt" }) if (auto* prm = proc.apvts.getParameter (id)) prm->beginChangeGesture();
    setFrom (e.position);
}
void NebulaPad::mouseDrag (const juce::MouseEvent& e) { if (dragging) setFrom (e.position); }
void NebulaPad::mouseUp (const juce::MouseEvent&)
{
    if (! dragging) return;
    dragging = false;
    for (auto* id : { "dly_amt", "rev_amt" }) if (auto* prm = proc.apvts.getParameter (id)) prm->endChangeGesture();
}

//==============================================================================
static juce::Image makeStarfield (int w, int h)
{
    juce::Image img (juce::Image::ARGB, w, h, true);
    juce::Graphics g (img);
    juce::ColourGradient bg (juce::Colour (0xff0a0d2a), (float) w * 0.5f, (float) h * 0.35f, col::bg, 0.0f, (float) h, true);
    g.setGradientFill (bg); g.fillAll();
    // nebulosas
    struct Neb { float x, y, r; juce::Colour c; };
    const Neb nebs[] { { 0.18f, 0.78f, 0.45f, col::violet.withAlpha (0.16f) }, { 0.86f, 0.22f, 0.40f, col::pink.withAlpha (0.10f) },
                       { 0.62f, 0.92f, 0.35f, col::cyan.withAlpha (0.07f) }, { 0.45f, 0.15f, 0.30f, col::violet.withAlpha (0.08f) } };
    for (const auto& n : nebs)
    {
        juce::ColourGradient cg (n.c, n.x * (float) w, n.y * (float) h, n.c.withAlpha (0.0f), (n.x + n.r) * (float) w, n.y * (float) h, true);
        g.setGradientFill (cg); g.fillRect (0, 0, w, h);
    }
    // estrellas
    juce::Random rnd (2025);
    for (int i = 0; i < 650; ++i)
    {
        const float x = rnd.nextFloat() * (float) w, y = rnd.nextFloat() * (float) h;
        const float s = rnd.nextFloat() < 0.93f ? 0.6f + rnd.nextFloat() * 1.0f : 1.8f + rnd.nextFloat() * 1.4f;
        const auto c = rnd.nextFloat() < 0.8f ? juce::Colours::white : (rnd.nextBool() ? col::cyan : col::pink);
        g.setColour (c.withAlpha (0.25f + 0.6f * rnd.nextFloat()));
        g.fillEllipse (x, y, s, s);
        if (s > 2.4f) { g.setColour (c.withAlpha (0.12f)); g.fillEllipse (x - s * 1.5f, y - s * 1.5f, s * 4.0f, s * 4.0f); }
    }
    return img;
}

MainPanel::MainPanel (Processor& p)
    : proc (p),
      modeSeg (p, "mode", col::cyan),
      mixKnob (p, "mix", "Mezcla", col::cyan),
      sCompOn (p, "comp_on", "COMPRESOR", col::cyan), sMagicOn (p, "magic_on", "MAGIA", col::gold),
      sRevOn (p, "rev_on", "REVERB", col::violet), sDlyOn (p, "dly_on", "DELAY", col::pink),
      sComp (p, "comp_amt", U ("Compresi\xc3\xb3n"), col::cyan, true), sMagic (p, "magic_amt", "Magia", col::gold, true),
      sRev (p, "rev_amt", "Reverb", col::violet, true), sDly (p, "dly_amt", "Delay", col::pink, true),
      charSeg (p, "char_type", col::gold), revSeg (p, "rev_type", col::violet), dlySeg (p, "dly_div", col::pink),
      charAmt (p, "magic_amt", "Intensidad", col::gold),
      revLo (p, "rev_lowcut", "Corte graves", col::violet), revHi (p, "rev_hicut", "Corte agudos", col::violet),
      dlyLo (p, "dly_lowcut", "Corte graves", col::pink), dlyHi (p, "dly_hicut", "Corte agudos", col::pink),
      eqOn (p, "eq_on", "EQ ACTIVO", col::pink), eqGraph (p),
      eqFreq (p, eqId (0, "freq"), "Frecuencia", col::pink), eqGain (p, eqId (0, "gain"), "Ganancia", col::pink), eqQ (p, eqId (0, "q"), "Ancho Q", col::pink),
      tuneOn (p, "tune_on", U ("AFINACI\xc3\x93N ACTIVA"), col::cyan), formantBtn (p, "tune_formant", "CONSERVAR FORMANTES", col::cyan),
      keyboard (p), noteDisplay (p),
      tSpeed (p, "tune_speed", "Velocidad", col::cyan), tAmount (p, "tune_amount", "Cantidad", col::cyan), tTol (p, "tune_tol", "Tolerancia", col::cyan),
      dynOn (p, "comp_on", U ("DIN\xc3\x81MICA ACTIVA"), col::pink),
      dComp (p, "comp_amt", U ("Compresi\xc3\xb3n"), col::pink), dColor (p, "color", "Color", col::gold),
      dDeess (p, "deess_amt", "De-esser", col::cyan), dFocus (p, "deess_freq", "Enfoque de-esser", col::cyan),
      dynSeg (p, "dyn_mode", col::pink),
      toneOn (p, "tone_on", "TONO ACTIVO", col::gold), toneCurve (p),
      tLow (p, "tone_low", "Graves 120", col::gold), tLowMid (p, "tone_lowmid", "Medios graves 700", col::gold),
      tHiMid (p, "tone_himid", "Medios agudos 4k", col::gold), tHigh (p, "tone_high", "Agudos 12k", col::gold),
      profileSeg (p, "tone_profile", col::gold),
      revOn (p, "rev_on", "REVERB", col::violet), dlyOn (p, "dly_on", "DELAY", col::pink), nebula (p),
      spRev (p, "rev_amt", "Reverb", col::violet), spTime (p, "rev_time", "Tiempo", col::violet),
      spDly (p, "dly_amt", "Delay", col::pink), spFb (p, "dly_fb", "Repeticiones", col::pink),
      revSeg2 (p, "rev_type", col::violet), dlySeg2 (p, "dly_div", col::pink),
      magicOn (p, "magic_on", "MAGIA ACTIVA", col::gold), magicCurve (p),
      mAmt (p, "magic_amt", "Magia", col::gold, true), charSeg2 (p, "char_type", col::gold)
{
    setLookAndFeel (&look);
    stars = makeStarfield (W, H);
    addMouseListener (this, true);

    auto add = [this] (std::vector<juce::Component*>& group, std::initializer_list<juce::Component*> cs)
    {
        for (auto* c : cs) { addChildComponent (c); group.push_back (c); }
    };

    // ----- Cabecera (siempre visible)
    const char* views[] { "ASISTENTE", "SIMPLE", "AVANZADO" };
    for (int i = 0; i < 3; ++i)
    {
        auto* b = viewBtns.add (new juce::TextButton (views[i]));
        b->setColour (juce::TextButton::buttonOnColourId, col::violet);
        b->onClick = [this, i] { setView (i); };
        addAndMakeVisible (b);
    }
    tuneChip.setButtonText (U ("AFINACI\xc3\x93N"));
    tuneChip.setClickingTogglesState (true);
    tuneChip.setColour (juce::TextButton::buttonOnColourId, col::cyan.darker (0.2f));
    tuneAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "tune_on", tuneChip);
    addAndMakeVisible (tuneChip);
    addAndMakeVisible (modeSeg);
    powerBtn.setColour (juce::TextButton::buttonOnColourId, col::green.darker (0.3f));
    powerBtn.onClick = [this] { proc.setParam ("bypass", proc.get (pBypass) >= 0.5f ? 0.0f : 1.0f); };
    addAndMakeVisible (powerBtn);

    for (auto* b : { &prevBtn, &nextBtn, &saveBtn, &aBtn, &bBtn, &undoBtn }) addAndMakeVisible (b);
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (1); };
    saveBtn.onClick = [this] { savePresetDialog(); };
    aBtn.onClick = [this] { proc.switchSlot (0); };
    bBtn.onClick = [this] { proc.switchSlot (1); };
    for (auto* b : { &aBtn, &bBtn }) b->setColour (juce::TextButton::buttonOnColourId, col::gold.darker (0.3f));
    undoBtn.onClick = [this] { proc.undo.undo(); };
    presetBox.setJustificationType (juce::Justification::centred);
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= 1 && id < 100) proc.applyFactoryPreset (id - 1);
        else if (id >= 100 && id - 100 < userPresets.size()) proc.loadUserPreset (userPresets[id - 100]);
        presetBox.setText (proc.currentPresetName, juce::dontSendNotification);
        lastPresetName = proc.currentPresetName;
    };
    addAndMakeVisible (presetBox);
    refreshPresetBox();

    for (auto* m : { &inMeter, &outMeter }) addAndMakeVisible (m);
    for (auto* s : { &inSlider, &outSlider })
    {
        s->setSliderStyle (juce::Slider::LinearVertical);
        s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s->setColour (juce::Slider::trackColourId, col::cyan);
        s->setDoubleClickReturnValue (true, 0.0);
        addAndMakeVisible (s);
    }
    inAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "in_gain", inSlider);
    outAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "out_gain", outSlider);
    inSlider.onValueChange = [this] { repaint (0, H - 70, 104, 70); };
    outSlider.onValueChange = [this] { repaint (W - 104, H - 70, 104, 70); };
    addAndMakeVisible (mixKnob);

    // ----- Asistente
    dial.onClick = [this] { startOrStopListening(); };
    origBtn.onClick = [this] { proc.showOriginal (true); updateAssistTexts(); };
    assistBtn.onClick = [this] { proc.showOriginal (false); updateAssistTexts(); };
    resetBtn.onClick = [this] { proc.resetAssist(); assistFailed = false; updateAssistTexts(); };
    for (auto* b : { &origBtn, &assistBtn }) b->setColour (juce::TextButton::buttonOnColourId, col::cyan.darker (0.2f));
    add (assistC, { &dial, &origBtn, &assistBtn, &resetBtn });

    // ----- Simple
    add (simpleC, { &sCompOn, &sMagicOn, &sRevOn, &sDlyOn, &sComp, &sMagic, &sRev, &sDly,
                    &charSeg, &revSeg, &dlySeg, &charAmt, &revLo, &revHi, &dlyLo, &dlyHi });

    // ----- Avanzado
    const juce::StringArray tabNames { "EQ", U ("AFINACI\xc3\x93N"), U ("DIN\xc3\x81MICA"), "TONO", "ESPACIO", "MAGIA" };
    for (int i = 0; i < 6; ++i)
    {
        auto* b = tabBtns.add (new juce::TextButton (tabNames[i]));
        b->setColour (juce::TextButton::buttonOnColourId, col::pink.darker (0.2f));
        b->getProperties().set ("small", true);
        b->onClick = [this, i] { setTab (i); };
        addChildComponent (b);
        advC.push_back (b);
    }
    // EQ
    for (int b = 0; b < numEqBands; ++b)
    {
        auto* bb = bandBtns.add (new juce::TextButton (String (b + 1)));
        bb->setColour (juce::TextButton::buttonOnColourId, col::gold.darker (0.35f));
        bb->getProperties().set ("small", true);
        bb->onClick = [this, b] { selectBand (b); };
        addChildComponent (bb);
        tabC[0].push_back (bb);
    }
    typeBox.addItemList (eqTypeNames(), 1);
    eqGraph.onSelect = [this] (int b) { selectBand (b); };
    addBand.onClick = [this]
    {
        for (int b = 0; b < numEqBands; ++b)
            if (proc.eqGet (b, efOn) < 0.5f) { proc.setParam (eqId (b, "gain"), 0.0f); proc.setParam (eqId (b, "on"), 1.0f); selectBand (b); return; }
    };
    delBand.onClick = [this] { proc.setParam (eqId (eqGraph.selected, "on"), 0.0f); };
    matchBtn.setColour (juce::TextButton::buttonOnColourId, col::cyan);
    matchBtn.onClick = [this] { proc.matchEqToVoice(); };
    add (tabC[0], { &eqOn, &eqGraph, &typeBox, &eqFreq, &eqGain, &eqQ, &addBand, &delBand, &matchBtn });
    selectBand (0);
    // Afinacion
    keyBox.addItemList (keyNames(), 1);
    scaleBox.addItemList (scaleNames(), 1);
    auto applyKeyScale = [this]
    {
        const int k = keyBox.getSelectedId() - 1, s = scaleBox.getSelectedId() - 1;
        if (k < 0 || s < 0) return;
        proc.undo.beginNewTransaction();
        proc.setParam ("tune_key", (float) k);
        proc.setParam ("tune_scale", (float) s);
        proc.setParam ("tune_mask", (float) maskFor (k, s));
    };
    keyBox.onChange = applyKeyScale;
    scaleBox.onChange = applyKeyScale;
    add (tabC[1], { &tuneOn, &formantBtn, &keyBox, &scaleBox, &keyboard, &noteDisplay, &tSpeed, &tAmount, &tTol });
    // Dinamica
    add (tabC[2], { &dynOn, &orbitVu, &dComp, &dColor, &dDeess, &dFocus, &dynSeg });
    // Tono
    add (tabC[3], { &toneOn, &toneCurve, &tLow, &tLowMid, &tHiMid, &tHigh, &profileSeg });
    // Espacio
    add (tabC[4], { &revOn, &dlyOn, &nebula, &spRev, &spTime, &spDly, &spFb, &revSeg2, &dlySeg2 });
    // Magia
    add (tabC[5], { &magicOn, &magicCurve, &mAmt, &charSeg2 });

    syncTuneCombos();
    setSize (W, H);
    setView (0);
    updateAssistTexts();
    startTimerHz (30);
}

MainPanel::~MainPanel()
{
    stopTimer();
    removeMouseListener (this);
    typeAtt.reset();
    setLookAndFeel (nullptr);
}

void MainPanel::mouseDown (const juce::MouseEvent&) { proc.undo.beginNewTransaction(); }

void MainPanel::setView (int v)
{
    view = juce::jlimit (0, 2, v);
    for (int i = 0; i < viewBtns.size(); ++i) viewBtns[i]->setToggleState (i == view, juce::dontSendNotification);
    for (auto* c : assistC) c->setVisible (view == 0);
    for (auto* c : simpleC) c->setVisible (view == 1);
    for (auto* c : advC) c->setVisible (view == 2);
    setTab (tab);
}

void MainPanel::setTab (int t)
{
    tab = juce::jlimit (0, 5, t);
    for (int i = 0; i < tabBtns.size(); ++i) tabBtns[i]->setToggleState (i == tab, juce::dontSendNotification);
    for (int i = 0; i < 6; ++i)
        for (auto* c : tabC[i]) c->setVisible (view == 2 && i == tab);
    lastTabKey.clear();
    resized();
    repaint();
}

void MainPanel::selectBand (int b)
{
    b = juce::jlimit (0, numEqBands - 1, b);
    eqGraph.selected = b;
    eqFreq.bind (eqId (b, "freq"));
    eqGain.bind (eqId (b, "gain"));
    eqQ.bind (eqId (b, "q"));
    typeAtt.reset();
    typeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, eqId (b, "type"), typeBox);
    for (int i = 0; i < bandBtns.size(); ++i) bandBtns[i]->setToggleState (i == b, juce::dontSendNotification);
    eqGraph.repaint();
}

void MainPanel::syncTuneCombos()
{
    keyBox.setSelectedId ((int) proc.get (pTuneKey) + 1, juce::dontSendNotification);
    scaleBox.setSelectedId ((int) proc.get (pTuneScale) + 1, juce::dontSendNotification);
}

void MainPanel::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    presetBox.addSectionHeading (U ("De f\xc3\xa1" "brica"));
    for (int i = 0; i < Processor::numFactoryPresets(); ++i) presetBox.addItem (Processor::factoryPresetName (i), i + 1);
    userPresets.clear();
    for (const auto& f : Processor::userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.andro"))
        userPresets.add (f);
    std::sort (userPresets.begin(), userPresets.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName() < b.getFileName(); });
    if (! userPresets.isEmpty())
    {
        presetBox.addSectionHeading ("Mis presets");
        for (int i = 0; i < userPresets.size(); ++i) presetBox.addItem (userPresets[i].getFileNameWithoutExtension(), 100 + i);
    }
    presetBox.setText (proc.currentPresetName, juce::dontSendNotification);
    lastPresetName = proc.currentPresetName;
}

void MainPanel::stepPreset (int delta)
{
    const int n = Processor::numFactoryPresets();
    proc.applyFactoryPreset (((proc.currentFactory + delta) % n + n) % n);
    presetBox.setText (proc.currentPresetName, juce::dontSendNotification);
    lastPresetName = proc.currentPresetName;
}

void MainPanel::savePresetDialog()
{
    auto* w = new juce::AlertWindow (U ("Guardar preset"), U ("Nombre del preset:"), juce::MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel (&look);
    w->addTextEditor ("name", proc.currentPresetName);
    w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    auto safe = juce::Component::SafePointer<MainPanel> (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (safe != nullptr && r == 1)
        {
            safe->proc.saveUserPreset (w->getTextEditorContents ("name"));
            safe->refreshPresetBox();
        }
    }), true);
}

void MainPanel::startOrStopListening()
{
    if (proc.getAssistState() == Processor::AssistState::listening) proc.stopListening();
    else { assistFailed = false; resultChips.clear(); proc.startListening(); }
    updateAssistTexts();
}

void MainPanel::updateAssistTexts()
{
    const auto st = proc.getAssistState();
    const auto& r = proc.getReport();
    if (st == Processor::AssistState::listening)
        assistLine = U ("Reproduce la toma de voz en tu DAW (o canta). Al terminar se aplica sola.");
    else if (assistFailed)
        assistLine = U ("No se escuch\xc3\xb3 suficiente voz. Reproduce una toma m\xc3\xa1s larga y vuelve a escanear.");
    else if (r.valid && proc.hasAssist())
        assistLine = proc.isShowingOriginal() ? U ("Est\xc3\xa1s escuchando tus ajustes de antes.")
                                              : U ("Premezcla aplicada. Compara con Original o ajusta en Simple o Avanzado.");
    else
        assistLine = U ("Reproduce una toma de voz sola y pulsa la galaxia.");

    resultChips.clear();
    if (r.valid)
    {
        auto hz = [] (float f) { return f >= 1000.0f ? String (f / 1000.0f, 1) + " kHz" : String (juce::roundToInt (f)) + " Hz"; };
        resultChips.add ("Voz: " + r.registro);
        resultChips.add ("Tonalidad: " + keyNames()[r.keyRoot] + (r.minor ? " menor" : " mayor"));
        resultChips.add ("Corte de graves: " + hz (r.lowCut));
        if (r.cutResonance) resultChips.add ("Resonancia: " + String (r.midGain, 1) + " dB en " + hz (r.midFreq));
        resultChips.add ("De-esser: " + hz (r.sibHz));
        resultChips.add (U ("Compresi\xc3\xb3n: ") + String (juce::roundToInt (proc.get (pCompAmt))) + " %");
    }
    const bool has = proc.hasAssist();
    origBtn.setEnabled (has); assistBtn.setEnabled (has); resetBtn.setEnabled (has);
    origBtn.setToggleState (has && proc.isShowingOriginal(), juce::dontSendNotification);
    assistBtn.setToggleState (has && ! proc.isShowingOriginal(), juce::dontSendNotification);
    repaint();
}

void MainPanel::timerCallback()
{
    animTime += 1.0f / 30.0f;
    inMeter.setLevel (proc.meters.inDb.load());
    outMeter.setLevel (proc.meters.outDb.load());

    // Asistente: cuando termina de escuchar, aplica la premezcla
    const auto st = proc.getAssistState();
    if (st == Processor::AssistState::ready)
    {
        assistFailed = ! proc.applyAssist();
        syncTuneCombos();
    }
    const int sti = (int) proc.getAssistState();
    if (sti != lastAssistState) { lastAssistState = sti; updateAssistTexts(); }
    if (view == 0)
        dial.set (sti == 1 ? 1 : (proc.hasAssist() && ! assistFailed ? 2 : 0), proc.getListenProgress(), animTime);

    // Cabecera
    const bool bypassed = proc.get (pBypass) >= 0.5f;
    powerBtn.setToggleState (! bypassed, juce::dontSendNotification);
    powerBtn.setButtonText (bypassed ? "APAGADO" : "ENCENDIDO");
    aBtn.setToggleState (proc.getSlot() == 0, juce::dontSendNotification);
    bBtn.setToggleState (proc.getSlot() == 1, juce::dontSendNotification);
    undoBtn.setEnabled (proc.undo.canUndo());
    if (proc.currentPresetName != lastPresetName) { presetBox.setText (proc.currentPresetName, juce::dontSendNotification); lastPresetName = proc.currentPresetName; }

    if (view != 2) return;
    // Solo se redibuja lo que cambio
    std::vector<float> key;
    auto keyOf = [&] (std::initializer_list<Pid> ids) { for (auto id : ids) key.push_back (proc.get (id)); };
    switch (tab)
    {
        case 0:
            eqGraph.update();
            for (int b = 0; b < numEqBands; ++b)
                bandBtns[b]->setAlpha (proc.eqGet (b, efOn) >= 0.5f || b == eqGraph.selected ? 1.0f : 0.45f);
            delBand.setEnabled (proc.eqGet (eqGraph.selected, efOn) >= 0.5f);
            matchBtn.setEnabled (proc.getReport().valid);
            return;
        case 1:
            syncTuneCombos();
            keyboard.repaint();
            noteDisplay.repaint();
            return;
        case 2: orbitVu.setGr (proc.meters.grDb.load()); return;
        case 3: keyOf ({ pToneOn, pToneLow, pToneLowMid, pToneHiMid, pToneHigh, pToneProfile }); break;
        case 4: keyOf ({ pRevAmt, pDlyAmt }); break;
        default: keyOf ({ pMagicOn, pMagicAmt, pCharType }); break;
    }
    if (key != lastTabKey)
    {
        lastTabKey = key;
        toneCurve.repaint(); nebula.repaint(); magicCurve.repaint();
    }
}

//==============================================================================
void MainPanel::paint (juce::Graphics& g)
{
    g.drawImageAt (stars, 0, 0);

    // Logo: una pequena galaxia y el nombre
    {
        const juce::Point<float> c (38.0f, 34.0f);
        juce::ColourGradient cg (juce::Colours::white, c.x, c.y, col::violet.withAlpha (0.0f), c.x + 22.0f, c.y, true);
        cg.addColour (0.3, col::pink.withAlpha (0.8f));
        g.setGradientFill (cg); g.fillEllipse (c.x - 22.0f, c.y - 22.0f, 44.0f, 44.0f);
        juce::Path arm;
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i <= 30; ++i)
            {
                const float f = (float) i / 30.0f, th = f * 3.6f + (float) k * juce::MathConstants<float>::pi;
                const juce::Point<float> p (c.x + 20.0f * f * std::cos (th), c.y + 15.0f * f * std::sin (th));
                if (i == 0) arm.startNewSubPath (p); else arm.lineTo (p);
            }
        g.setColour (col::cyan.withAlpha (0.85f)); g.strokePath (arm, juce::PathStrokeType (1.6f));
        g.setColour (col::text); g.setFont (font (21.0f, true));
        g.drawText (U ("TOP ANDR\xc3\x93MEDA"), 68, 14, 230, 26, juce::Justification::centredLeft);
        g.setColour (col::muted); g.setFont (font (11.0f));
        g.drawText (U ("AnalogHM \xc2\xb7 voz todo en uno"), 69, 38, 230, 16, juce::Justification::centredLeft);
    }
    g.setColour (col::line.withAlpha (0.7f)); g.drawHorizontalLine (104, 14.0f, (float) W - 14.0f);
    g.setColour (col::muted); g.setFont (font (10.5f, true));
    g.drawText ("COMPARAR", aBtn.getX() - 80, aBtn.getY(), 74, aBtn.getHeight(), juce::Justification::centredRight);

    // Columnas de entrada y salida
    auto gainText = [&] (juce::Slider& s, int x)
    {
        const double v = s.getValue();
        g.setColour (col::text); g.setFont (font (11.5f, true));
        g.drawText ((v > 0.05 ? "+" : "") + String (v, 1) + " dB", x, s.getBottom() + 2, 104, 16, juce::Justification::centred);
    };
    gainText (inSlider, 0);
    gainText (outSlider, W - 104);

    // Tarjetas de la vista
    for (const auto& c : cards)
    {
        auto r = c.r.toFloat();
        g.setColour (col::panel.withAlpha (0.72f)); g.fillRoundedRectangle (r, 14.0f);
        g.setColour (c.c.withAlpha (0.35f)); g.drawRoundedRectangle (r.reduced (0.5f), 14.0f, 1.0f);
        if (c.title.isNotEmpty())
        {
            g.setColour (c.c); g.setFont (font (11.5f, true));
            g.drawText (c.title, c.r.reduced (16, 10).removeFromTop (16), juce::Justification::centredLeft);
        }
    }

    if (view == 0)
    {
        // resultado del escaneo
        auto card = cards.size() > 1 ? cards[1].r.reduced (22, 18) : juce::Rectangle<int>();
        card.removeFromTop (28);
        if (resultChips.isEmpty())
        {
            const juce::StringArray steps { U ("1. Pon a sonar una toma de voz sola en tu DAW."),
                                            U ("2. Pulsa la galaxia: escucha hasta 15 segundos."),
                                            U ("3. Se aplica una premezcla hecha para tu voz:"),
                                            U ("    EQ, afinaci\xc3\xb3n, compresi\xc3\xb3n, de-esser, magia y espacio."),
                                            U ("4. Compara Original y Asistida, y ajusta lo que quieras.") };
            g.setFont (font (14.0f));
            for (auto& s : steps) { g.setColour (col::text.withAlpha (0.85f)); g.drawText (s, card.removeFromTop (30), juce::Justification::centredLeft); }
        }
        else
            for (auto& chip : resultChips)
            {
                auto row = card.removeFromTop (38);
                g.setColour (col::gold); g.fillPath (starPath ({ (float) row.getX() + 8.0f, (float) row.getCentreY() }, 6.0f));
                g.setColour (col::text); g.setFont (font (15.0f, true));
                g.drawText (chip, row.withTrimmedLeft (24), juce::Justification::centredLeft);
            }
        g.setColour (col::text.withAlpha (0.85f)); g.setFont (font (14.0f));
        g.drawText (assistLine, centreArea().removeFromBottom (40), juce::Justification::centred);
    }
}

void MainPanel::resized()
{
    // ----- Cabecera, fila 1
    {
        auto vb = juce::Rectangle<int> (252, 14, 396, 36);
        for (auto* b : viewBtns) b->setBounds (vb.removeFromLeft (130).withTrimmedRight (6));
        tuneChip.setBounds (W - 520, 16, 120, 32);
        modeSeg.setBounds (W - 388, 16, 200, 32);
        powerBtn.setBounds (W - 170, 16, 150, 32);
    }
    // ----- Fila 2: presets, comparar, deshacer
    {
        auto r = juce::Rectangle<int> (W / 2 - 400, 62, 800, 32);
        prevBtn.setBounds (r.removeFromLeft (34)); r.removeFromLeft (6);
        presetBox.setBounds (r.removeFromLeft (280)); r.removeFromLeft (6);
        nextBtn.setBounds (r.removeFromLeft (34)); r.removeFromLeft (10);
        saveBtn.setBounds (r.removeFromLeft (96)); r.removeFromLeft (90);
        aBtn.setBounds (r.removeFromLeft (40)); r.removeFromLeft (4);
        bBtn.setBounds (r.removeFromLeft (40)); r.removeFromLeft (14);
        undoBtn.setBounds (r.removeFromLeft (110));
    }
    // ----- Entrada y salida
    inMeter.setBounds (22, 116, 60, 330);
    outMeter.setBounds (W - 82, 116, 60, 330);
    inSlider.setBounds (32, 470, 40, 200);
    outSlider.setBounds (W - 72, 470, 40, 100);
    mixKnob.setBounds (W - 100, 598, 96, 106);

    cards.clear();
    auto c = centreArea();
    if (view == 0)
    {
        dial.setBounds (c.getX() + 20, c.getY() + 10, 470, 480);
        auto card = juce::Rectangle<int> (c.getX() + 520, c.getY() + 40, c.getWidth() - 540, 380);
        cards.push_back ({ juce::Rectangle<int> (c.getX(), c.getY(), 510, c.getHeight() - 46), {}, col::violet });
        cards.push_back ({ card, U ("RESULTADO DEL ESCANEO"), col::cyan });
        auto br = juce::Rectangle<int> (card.getX(), card.getBottom() + 20, card.getWidth(), 38);
        const int bw = (br.getWidth() - 16) / 3;
        origBtn.setBounds (br.removeFromLeft (bw)); br.removeFromLeft (8);
        assistBtn.setBounds (br.removeFromLeft (bw)); br.removeFromLeft (8);
        resetBtn.setBounds (br);
    }
    layoutSimple (c);
    layoutAdvanced (c);
}

void MainPanel::layoutSimple (juce::Rectangle<int> c)
{
    // cuatro planetas
    auto top = c.removeFromTop (318);
    const int kw = top.getWidth() / 4;
    StarToggle* toggles[] { &sCompOn, &sMagicOn, &sRevOn, &sDlyOn };
    PlanetKnob* knobs[] { &sComp, &sMagic, &sRev, &sDly };
    const juce::Colour colours[] { col::cyan, col::gold, col::violet, col::pink };
    for (int i = 0; i < 4; ++i)
    {
        auto cell = top.removeFromLeft (kw).reduced (6, 4);
        if (view == 1) cards.push_back ({ cell, {}, colours[i] });
        toggles[i]->setBounds (cell.removeFromTop (34).reduced (14, 6));
        knobs[i]->setBounds (cell.reduced (4, 0));
    }
    c.removeFromTop (12);
    // barra rapida: magia, reverb y delay
    const int cw = c.getWidth() / 3;
    struct Q { Seg* seg; HSlider* a; HSlider* b; const char* title; juce::Colour col; };
    const Q qs[] { { &charSeg, &charAmt, nullptr, "MAGIA", col::gold }, { &revSeg, &revLo, &revHi, "REVERB", col::violet },
                   { &dlySeg, &dlyLo, &dlyHi, "DELAY", col::pink } };
    for (const auto& q : qs)
    {
        auto r = c.removeFromLeft (cw).reduced (6, 0);
        if (view == 1) cards.push_back ({ r, q.title, q.col });
        r = r.reduced (18, 0);
        r.removeFromTop (38);
        q.seg->setBounds (r.removeFromTop (34));
        r.removeFromTop (18);
        q.a->setBounds (r.removeFromTop (40));
        r.removeFromTop (12);
        if (q.b != nullptr) q.b->setBounds (r.removeFromTop (40));
    }
}

void MainPanel::layoutAdvanced (juce::Rectangle<int> c)
{
    auto tabsRow = c.removeFromTop (34).withSizeKeepingCentre (6 * 136, 32);
    for (auto* b : tabBtns) b->setBounds (tabsRow.removeFromLeft (136).withTrimmedRight (6));
    c.removeFromTop (10);
    const juce::Colour tabCols[] { col::pink, col::cyan, col::pink, col::gold, col::violet, col::gold };
    if (view == 2) cards.push_back ({ c, {}, tabCols[tab] });
    auto r = c.reduced (18, 14);
    auto toggleRow = r.removeFromTop (30);
    r.removeFromTop (8);

    // EQ
    {
        auto t = toggleRow;
        eqOn.setBounds (t.removeFromLeft (150));
        auto a = r;
        eqGraph.setBounds (a.removeFromTop (300));
        a.removeFromTop (12);
        auto left = a.removeFromLeft (a.getWidth() / 2 + 20);
        auto row = left.removeFromTop (32);
        for (auto* b : bandBtns) b->setBounds (row.removeFromLeft (46).withTrimmedRight (6));
        left.removeFromTop (12);
        row = left.removeFromTop (32);
        typeBox.setBounds (row.removeFromLeft (220));
        left.removeFromTop (12);
        row = left.removeFromTop (34);
        addBand.setBounds (row.removeFromLeft (110)); row.removeFromLeft (8);
        delBand.setBounds (row.removeFromLeft (130)); row.removeFromLeft (8);
        matchBtn.setBounds (row.removeFromLeft (170));
        const int kw = a.getWidth() / 3;
        eqFreq.setBounds (a.removeFromLeft (kw)); eqGain.setBounds (a.removeFromLeft (kw)); eqQ.setBounds (a);
    }
    // Afinacion
    {
        auto t = toggleRow;
        tuneOn.setBounds (t.removeFromLeft (200)); t.removeFromLeft (10);
        keyBox.setBounds (t.removeFromLeft (100)); t.removeFromLeft (8);
        scaleBox.setBounds (t.removeFromLeft (220)); t.removeFromLeft (20);
        formantBtn.setBounds (t.removeFromLeft (240));
        auto a = r;
        auto top = a.removeFromTop (190);
        noteDisplay.setBounds (top.removeFromRight (280));
        top.removeFromRight (16);
        keyboard.setBounds (top);
        a.removeFromTop (16);
        const int kw = a.getWidth() / 3;
        tSpeed.setBounds (a.removeFromLeft (kw)); tAmount.setBounds (a.removeFromLeft (kw)); tTol.setBounds (a);
    }
    // Dinamica
    {
        dynOn.setBounds (toggleRow.withWidth (220));
        auto a = r;
        auto left = a.removeFromLeft (400);
        orbitVu.setBounds (left.removeFromTop (300));
        left.removeFromTop (16);
        dynSeg.setBounds (left.removeFromTop (34));
        a.removeFromLeft (20);
        auto row1 = a.removeFromTop (a.getHeight() / 2);
        dComp.setBounds (row1.removeFromLeft (row1.getWidth() / 2)); dColor.setBounds (row1);
        dDeess.setBounds (a.removeFromLeft (a.getWidth() / 2)); dFocus.setBounds (a);
    }
    // Tono
    {
        toneOn.setBounds (toggleRow.withWidth (180));
        auto a = r;
        toneCurve.setBounds (a.removeFromTop (180));
        a.removeFromTop (10);
        profileSeg.setBounds (a.removeFromBottom (34).withSizeKeepingCentre (560, 34));
        a.removeFromBottom (10);
        const int kw = a.getWidth() / 4;
        tLow.setBounds (a.removeFromLeft (kw)); tLowMid.setBounds (a.removeFromLeft (kw)); tHiMid.setBounds (a.removeFromLeft (kw)); tHigh.setBounds (a);
    }
    // Espacio
    {
        auto t = toggleRow;
        revOn.setBounds (t.removeFromLeft (140)); dlyOn.setBounds (t.removeFromLeft (140));
        auto a = r;
        nebula.setBounds (a.removeFromLeft (400));
        a.removeFromLeft (20);
        auto segs = a.removeFromBottom (34);
        revSeg2.setBounds (segs.removeFromLeft (segs.getWidth() / 2).withTrimmedRight (10));
        dlySeg2.setBounds (segs.withTrimmedLeft (10));
        a.removeFromBottom (12);
        auto row1 = a.removeFromTop (a.getHeight() / 2);
        spRev.setBounds (row1.removeFromLeft (row1.getWidth() / 2)); spTime.setBounds (row1);
        spDly.setBounds (a.removeFromLeft (a.getWidth() / 2)); spFb.setBounds (a);
    }
    // Magia
    {
        magicOn.setBounds (toggleRow.withWidth (180));
        auto a = r;
        magicCurve.setBounds (a.removeFromLeft (440));
        a.removeFromLeft (20);
        charSeg2.setBounds (a.removeFromBottom (34));
        a.removeFromBottom (12);
        mAmt.setBounds (a);
    }
}

//==============================================================================
Editor::Editor (Processor& p) : AudioProcessorEditor (&p), proc (p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (MainPanel::W * 6 / 10, MainPanel::H * 6 / 10, MainPanel::W * 2, MainPanel::H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) MainPanel::W / (double) MainPanel::H);
    const float s = juce::jlimit (0.6f, 2.0f, proc.uiScale.load());
    setSize (juce::roundToInt (MainPanel::W * s), juce::roundToInt (MainPanel::H * s));
}

void Editor::resized()
{
    const float s = (float) getWidth() / (float) MainPanel::W;
    panel.setTransform (juce::AffineTransform::scale (s));
    panel.setBounds (0, 0, MainPanel::W, MainPanel::H);
    proc.uiScale.store (s);
}
} // namespace andro
