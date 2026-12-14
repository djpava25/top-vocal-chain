# PRUEBA DEL BUILDER: respuesta simulada (la escribio Claude en un servidor de prueba, no Nemotron), paso 2: Interfaz

<<<ARCHIVO: TopTrim/Source/TopTrimEditor.h>>>
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopTrimProcessor.h"

// Look propio de AnalogHM: perilla oscura con arco dorado.
class TopTrimLook : public juce::LookAndFeel_V4
{
public:
    TopTrimLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
};

class TopTrimEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopTrimEditor (TopTrimProcessor&);
    ~TopTrimEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider&, juce::Label&, const juce::String& name);

    TopTrimProcessor& proc;
    TopTrimLook look;

    juce::Slider gainKnob, widthKnob, monoKnob;
    juce::Label gainLabel, widthLabel, monoLabel;
    juce::TextButton phaseLButton { "FASE L" }, phaseRButton { "FASE R" }, bypassButton { "BYPASS" };

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SA> gainAtt, widthAtt, monoAtt;
    std::unique_ptr<BA> phaseLAtt, phaseRAtt, bypassAtt;

    float inDb = -60.0f, outDb = -60.0f, corr = 1.0f;
    juce::Rectangle<int> meterArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTrimEditor)
};
<<<FIN>>>
<<<ARCHIVO: TopTrim/Source/TopTrimEditor.cpp>>>
```cpp
#include "TopTrimEditor.h"

namespace
{
    const juce::Colour bg (0xff1c1d21);
    const juce::Colour header (0xff26282e);
    const juce::Colour gold (0xffd8b36a);
    const juce::Colour textDim (0xff9a9ca3);
}

// ---------------------------------------------------------------- Look
TopTrimLook::TopTrimLook()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::textColourOffId, textDim);
    setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1c1d21));
}

void TopTrimLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                    float startAngle, float endAngle, juce::Slider&)
{
    auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6.0f);
    const float size = juce::jmin (area.getWidth(), area.getHeight());
    auto knob = area.withSizeKeepingCentre (size, size);
    const auto c = knob.getCentre();
    const float radius = size * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    juce::Path track;
    track.addCentredArc (c.x, c.y, radius - 3.0f, radius - 3.0f, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff34363d));
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (c.x, c.y, radius - 3.0f, radius - 3.0f, 0.0f, startAngle, angle, true);
    g.setColour (gold);
    g.strokePath (value, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    auto body = knob.reduced (10.0f);
    g.setColour (juce::Colour (0xff101114));
    g.fillEllipse (body);
    g.setColour (juce::Colour (0xff3a3c44));
    g.drawEllipse (body, 1.5f);

    const float r2 = body.getWidth() * 0.5f;
    juce::Point<float> tip (c.x + std::sin (angle) * (r2 - 6.0f), c.y - std::cos (angle) * (r2 - 6.0f));
    juce::Point<float> base (c.x + std::sin (angle) * (r2 * 0.35f), c.y - std::cos (angle) * (r2 * 0.35f));
    g.setColour (juce::Colours::white);
    g.drawLine ({ base, tip }, 2.5f);
}

void TopTrimLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                        bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    auto fill = on ? gold : juce::Colour (0xff2b2d33);
    if (highlighted) fill = fill.brighter (0.08f);
    if (down) fill = fill.darker (0.1f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (on ? gold.brighter (0.3f) : juce::Colour (0xff3a3c44));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
}

// ---------------------------------------------------------------- Editor
TopTrimEditor::TopTrimEditor (TopTrimProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);

    setupKnob (gainKnob, gainLabel, "Ganancia");
    setupKnob (widthKnob, widthLabel, "Ancho");
    setupKnob (monoKnob, monoLabel, "Graves mono");

    for (auto* b : { &phaseLButton, &phaseRButton, &bypassButton })
    {
        b->setClickingTogglesState (true);
        addAndMakeVisible (*b);
    }

    auto& s = proc.apvts;
    gainAtt   = std::make_unique<SA> (s, "gain", gainKnob);
    widthAtt  = std::make_unique<SA> (s, "width", widthKnob);
    monoAtt   = std::make_unique<SA> (s, "monolow", monoKnob);
    phaseLAtt = std::make_unique<BA> (s, "phaseL", phaseLButton);
    phaseRAtt = std::make_unique<BA> (s, "phaseR", phaseRButton);
    bypassAtt = std::make_unique<BA> (s, "bypass", bypassButton);

    // Los textos se ponen despues del attachment para que no los reemplace
    gainKnob.textFromValueFunction  = [] (double v) { return juce::String (v, 1) + " dB"; };
    widthKnob.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)) + " %"; };
    monoKnob.textFromValueFunction  = [] (double v) { return v < 1.0 ? juce::String ("Apagado") : juce::String (juce::roundToInt (v)) + " Hz"; };
    monoKnob.valueFromTextFunction  = [] (const juce::String& t) { return t.trim().startsWithIgnoreCase ("apag") ? 0.0 : t.getDoubleValue(); };
    for (auto* k : { &gainKnob, &widthKnob, &monoKnob })
        k->updateText();

    setSize (520, 300);
    startTimerHz (30);
}

TopTrimEditor::~TopTrimEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void TopTrimEditor::setupKnob (juce::Slider& k, juce::Label& l, const juce::String& name)
{
    k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 20);
    addAndMakeVisible (k);
    l.setText (name, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setColour (juce::Label::textColourId, textDim);
    l.setFont (juce::Font (juce::FontOptions (13.0f)));
    addAndMakeVisible (l);
}

void TopTrimEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (header);
    g.fillRect (0, 0, getWidth(), 44);

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
    g.drawText ("TOP TRIM", 16, 0, 200, 44, juce::Justification::centredLeft);
    g.setColour (gold);
    g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
    g.drawText ("AnalogHM", getWidth() - 116, 0, 100, 44, juce::Justification::centredRight);

    // Barras de nivel
    auto m = meterArea;
    auto bars = m.removeFromTop (m.getHeight() - 40);
    const int barW = 16;
    auto drawBar = [&] (juce::Rectangle<int> r, float db, const juce::String& name)
    {
        auto label = r.removeFromBottom (16);
        g.setColour (juce::Colour (0xff101114));
        g.fillRect (r);
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        auto lit = r.withTrimmedTop (juce::roundToInt ((float) r.getHeight() * (1.0f - norm)));
        g.setColour (db > -1.0f ? juce::Colours::red : (db > -12.0f ? gold : juce::Colour (0xff6fbf73)));
        g.fillRect (lit);
        g.setColour (textDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.drawText (name, label, juce::Justification::centred);
    };
    auto inR = bars.removeFromLeft (bars.getWidth() / 2).withSizeKeepingCentre (barW + 20, bars.getHeight());
    auto outR = bars.withSizeKeepingCentre (barW + 20, bars.getHeight());
    drawBar (inR.withSizeKeepingCentre (barW, inR.getHeight()).withHeight (inR.getHeight()), inDb, "IN");
    drawBar (outR.withSizeKeepingCentre (barW, outR.getHeight()).withHeight (outR.getHeight()), outDb, "OUT");

    // Correlacion
    auto corrArea = m.reduced (0, 8);
    auto corrLabel = corrArea.removeFromBottom (12);
    g.setColour (juce::Colour (0xff101114));
    g.fillRect (corrArea);
    const int mid = corrArea.getCentreX();
    const int pos = corrArea.getX() + juce::roundToInt ((corr + 1.0f) * 0.5f * (float) corrArea.getWidth());
    g.setColour (corr < 0.0f ? juce::Colours::red : gold);
    g.fillRect (juce::Rectangle<int>::leftTopRightBottom (juce::jmin (mid, pos), corrArea.getY(), juce::jmax (mid, pos), corrArea.getBottom()));
    g.setColour (textDim);
    g.drawVerticalLine (mid, (float) corrArea.getY(), (float) corrArea.getBottom());
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("-1", corrLabel, juce::Justification::centredLeft);
    g.drawText ("CORRELACION", corrLabel, juce::Justification::centred);
    g.drawText ("+1", corrLabel, juce::Justification::centredRight);
}

void TopTrimEditor::resized()
{
    auto r = getLocalBounds().withTrimmedTop (44).reduced (12);
    meterArea = r.removeFromRight (120);
    r.removeFromRight (8);

    auto buttons = r.removeFromBottom (36);
    const int bw = buttons.getWidth() / 3;
    phaseLButton.setBounds (buttons.removeFromLeft (bw).reduced (6, 2));
    phaseRButton.setBounds (buttons.removeFromLeft (bw).reduced (6, 2));
    bypassButton.setBounds (buttons.reduced (6, 2));

    r.removeFromBottom (8);
    const int kw = r.getWidth() / 3;
    auto place = [] (juce::Rectangle<int> a, juce::Slider& k, juce::Label& l)
    {
        l.setBounds (a.removeFromTop (18));
        k.setBounds (a);
    };
    place (r.removeFromLeft (kw), gainKnob, gainLabel);
    place (r.removeFromLeft (kw), widthKnob, widthLabel);
    place (r, monoKnob, monoLabel);
}

void TopTrimEditor::timerCallback()
{
    auto toDb = [] (float v) { return juce::Decibels::gainToDecibels (v, -60.0f); };
    const float newIn = toDb (proc.inPeak.load());
    const float newOut = toDb (proc.outPeak.load());
    inDb = newIn > inDb ? newIn : juce::jmax (newIn, inDb - 1.5f);
    outDb = newOut > outDb ? newOut : juce::jmax (newOut, outDb - 1.5f);
    corr += 0.2f * (proc.correlation.load() - corr);
    repaint (meterArea);
}
```
<<<FIN>>>

