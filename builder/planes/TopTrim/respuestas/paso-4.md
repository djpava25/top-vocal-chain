# Respuesta de Nemotron, paso 4: Arreglos de la interfaz (revision de Claude)

<<<ARCHIVO: TopTrim/Source/TopTrimEditor.h>>>
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopTrimProcessor.h"

class TopTrimLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TopTrimLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
    juce::Colour bgDark      { 0xff1c1d21 };
    juce::Colour bgKnob      { 0xff16171a };
    juce::Colour gold        { 0xffd8b36a };
    juce::Colour goldDim     { 0xff9a7d3e };
    juce::Colour textColour  { 0xffe8e6e0 };
};

class LevelMeter : public juce::Component
{
public:
    LevelMeter (const juce::String& labelText, bool isInput);
    void setLevel (float newLevelDb);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::String label;
    bool inputMeter;
    float currentLevelDb = -60.0f;
    float displayedLevelDb = -60.0f;
    juce::Colour bgDark  { 0xff16171a };
    juce::Colour railCol { 0xff101114 };
    juce::Colour gold    { 0xffd8b36a };
    juce::Colour green   { 0xff4ade80 };
    juce::Colour yellow  { 0xfffbbf24 };
    juce::Colour red     { 0xfff87171 };
};

class CorrelationMeter : public juce::Component
{
public:
    CorrelationMeter();
    void setCorrelation (float newCorr);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    float currentCorr = 1.0f;
    float displayedCorr = 1.0f;
    juce::Colour bgDark { 0xff16171a };
    juce::Colour railCol { 0xff101114 };
    juce::Colour gold   { 0xffd8b36a };
    juce::Colour green  { 0xff4ade80 };
    juce::Colour red    { 0xfff87171 };
};

class TopTrimEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    TopTrimEditor (TopTrimProcessor&);
    ~TopTrimEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    TopTrimProcessor& processor;
    TopTrimLookAndFeel lnf;

    // Controles
    juce::Slider gainSlider, widthSlider, monoLowSlider;
    juce::Label gainLabel, widthLabel, monoLowLabel;
    juce::TextButton phaseLButton, phaseRButton, bypassButton;

    // Attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> widthAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> monoLowAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> phaseLAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> phaseRAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;

    // Medidores
    LevelMeter inMeter, outMeter;
    CorrelationMeter corrMeter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTrimEditor)
};

<<<FIN>>>
<<<ARCHIVO: TopTrim/Source/TopTrimEditor.cpp>>>
#include "TopTrimEditor.h"

// ============================================================
// TopTrimLookAndFeel
// ============================================================
TopTrimLookAndFeel::TopTrimLookAndFeel()
{
    setColour (juce::Slider::thumbColourId, gold);
    setColour (juce::Slider::rotarySliderFillColourId, gold);
    setColour (juce::Slider::rotarySliderOutlineColourId, bgKnob);
    setColour (juce::TextButton::buttonColourId, bgKnob);
    setColour (juce::TextButton::buttonOnColourId, gold);
    setColour (juce::TextButton::textColourOffId, juce::Colour (0xff8a8a8a));
    setColour (juce::TextButton::textColourOnId, bgDark);
}

void TopTrimLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> (x, y, width, height).reduced (4.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();

    // Fondo del knob
    g.setColour (bgKnob);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    // Aro exterior
    g.setColour (juce::Colour (0xff2a2c33));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 2.0f);

    // Arco de valor
    auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    juce::Path arc;
    arc.addCentredArc (centre.x, centre.y, radius - 6.0f, radius - 6.0f, 0.0f,
                       rotaryStartAngle, angle, true);
    g.setColour (gold);
    g.strokePath (arc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Linea indicadora: en JUCE 0 esta arriba (12h) y crece en sentido horario
    // x = centro.x + radio * sin(angulo), y = centro.y - radio * cos(angulo)
    auto indicatorAngle = angle;
    auto lineLength = radius - 10.0f;
    auto x1 = centre.x + std::sin (indicatorAngle) * (radius - 18.0f);
    auto y1 = centre.y - std::cos (indicatorAngle) * (radius - 18.0f);
    auto x2 = centre.x + std::sin (indicatorAngle) * lineLength;
    auto y2 = centre.y - std::cos (indicatorAngle) * lineLength;
    g.setColour (gold);
    g.drawLine (x1, y1, x2, y2, 2.5f);

    // Punto central
    g.setColour (juce::Colour (0xff2a2c33));
    g.fillEllipse (centre.x - 4.0f, centre.y - 4.0f, 8.0f, 8.0f);
}

void TopTrimLookAndFeel::drawLinearSlider (juce::Graphics&, int, int, int, int,
                                           float, float, float,
                                           const juce::Slider::SliderStyle, juce::Slider&)
{
    // No usado
}

juce::Font TopTrimLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return juce::Font (juce::FontOptions (juce::jmin (13.0f, buttonHeight * 0.6f), juce::Font::bold)
                       .withName (juce::Font::getDefaultMonospacedFontName()));
}

void TopTrimLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                               const juce::Colour& backgroundColour,
                                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (2.0f);
    auto corner = 4.0f;

    bool isOn = button.getToggleState();
    bool isOver = shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown;

    juce::Colour fillCol = isOn ? gold : bgKnob;
    if (isOver && !isOn) fillCol = juce::Colour (0xff2a2c33);

    g.setColour (fillCol);
    g.fillRoundedRectangle (bounds, corner);

    g.setColour (isOn ? bgDark : (isOver ? goldDim : juce::Colour (0xff4a4c54)));
    g.drawRoundedRectangle (bounds, corner, 1.5f);
}

// ============================================================
// LevelMeter
// ============================================================
LevelMeter::LevelMeter (const juce::String& labelText, bool isInput)
    : label (labelText), inputMeter (isInput)
{
    setOpaque (true);
}

void LevelMeter::setLevel (float newLevelDb)
{
    currentLevelDb = juce::jlimit (-60.0f, 0.0f, newLevelDb);
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (bgDark);
    g.fillRect (bounds);

    // Area del medidor (todo el alto menos espacio para etiqueta abajo)
    auto meterArea = bounds.reduced (8.0f, 8.0f);
    auto labelArea = meterArea.removeFromBottom (18.0f);

    // Riel oscuro que ocupa todo el alto del medidor
    g.setColour (railCol);
    g.fillRoundedRectangle (meterArea, 4.0f);

    // Nivel mostrado con caida suave
    displayedLevelDb += (currentLevelDb - displayedLevelDb) * 0.3f;
    if (displayedLevelDb < currentLevelDb) displayedLevelDb = currentLevelDb;

    float levelNorm = (displayedLevelDb + 60.0f) / 60.0f;
    float fillHeight = meterArea.getHeight() * levelNorm;
    auto fillRect = meterArea.removeFromBottom (fillHeight);

    // Color segun nivel
    juce::Colour fillCol = green;
    if (displayedLevelDb > -12.0f) fillCol = yellow;
    if (displayedLevelDb > -3.0f) fillCol = red;

    g.setColour (fillCol);
    g.fillRoundedRectangle (fillRect, 4.0f);

    // Marcas de -12 y -3 dB
    g.setColour (juce::Colour (0xff3a3c44));
    for (float db : { -12.0f, -3.0f })
    {
        float y = meterArea.getBottom() - (db + 60.0f) / 60.0f * meterArea.getHeight();
        g.drawLine (meterArea.getX(), y, meterArea.getRight(), y, 0.5f);
    }

    // Etiqueta abajo
    g.setColour (juce::Colour (0xff9a9ca3));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (label, labelArea, juce::Justification::centred);
}

void LevelMeter::resized() {}

// ============================================================
// CorrelationMeter
// ============================================================
CorrelationMeter::CorrelationMeter()
{
    setOpaque (true);
}

void CorrelationMeter::setCorrelation (float newCorr)
{
    currentCorr = juce::jlimit (-1.0f, 1.0f, newCorr);
}

void CorrelationMeter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (bgDark);
    g.fillRoundedRectangle (bounds, 4.0f);

    // Etiqueta arriba
    auto labelArea = bounds.removeFromTop (20.0f);
    g.setColour (juce::Colour (0xff9a9ca3));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("Correlacion", labelArea.reduced (8.0f), juce::Justification::centred);

    // Area del medidor
    auto meterArea = bounds.reduced (12.0f, 8.0f);
    g.setColour (railCol);
    g.fillRoundedRectangle (meterArea, 3.0f);

    // Centro (0)
    float centerX = meterArea.getCentreX();
    g.setColour (juce::Colour (0xff3a3c44));
    g.drawLine (centerX, meterArea.getY(), centerX, meterArea.getBottom(), 1.0f);

    // Valor mostrado con suavizado
    displayedCorr += (currentCorr - displayedCorr) * 0.2f;

    float posNorm = (displayedCorr + 1.0f) * 0.5f;
    float indicatorX = meterArea.getX() + meterArea.getWidth() * posNorm;

    // Barra desde el centro hasta la posicion
    juce::Rectangle<float> barRect;
    if (displayedCorr >= 0.0f)
        barRect = juce::Rectangle<float> (centerX, meterArea.getY(), indicatorX - centerX, meterArea.getHeight());
    else
        barRect = juce::Rectangle<float> (indicatorX, meterArea.getY(), centerX - indicatorX, meterArea.getHeight());

    juce::Colour barCol = (displayedCorr < 0.0f) ? red : green;
    g.setColour (barCol);
    g.fillRoundedRectangle (barRect, 3.0f);

    // Indicador triangular arriba
    juce::Path tri;
    tri.addTriangle (indicatorX, meterArea.getY() - 6.0f,
                     indicatorX - 6.0f, meterArea.getY() + 2.0f,
                     indicatorX + 6.0f, meterArea.getY() + 2.0f);
    g.setColour (barCol);
    g.fillPath (tri);
}

void CorrelationMeter::resized() {}

// ============================================================
// TopTrimEditor
// ============================================================
TopTrimEditor::TopTrimEditor (TopTrimProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      inMeter ("Entrada", true), outMeter ("Salida", false), corrMeter(),
      gainLabel ("gainLabel", "Ganancia"), widthLabel ("widthLabel", "Ancho"), monoLowLabel ("monoLowLabel", "Graves mono")
{
    setLookAndFeel (&lnf);
    setSize (520, 320);
    setResizable (false, false);

    // ----- Etiquetas de perillas -----
    auto setupLabel = [this] (juce::Label& lbl)
    {
        lbl.setColour (juce::Label::textColourId, juce::Colour (0xff9a9ca3));
        lbl.setFont (juce::FontOptions (13.0f));
        lbl.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (lbl);
    };
    setupLabel (gainLabel);
    setupLabel (widthLabel);
    setupLabel (monoLowLabel);

    // ----- Perillas -----
    auto setupKnob = [this] (juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 20);
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe8e6e0));
        s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff16171a));
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff2a2c33));
        addAndMakeVisible (s);
    };

    setupKnob (gainSlider);
    setupKnob (widthSlider);
    setupKnob (monoLowSlider);

    // ----- Botones -----
    auto setupButton = [this] (juce::TextButton& b, const juce::String& text)
    {
        b.setButtonText (text);
        b.setClickingTogglesState (true);
        b.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff8a8a8a));
        b.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1c1d21));
        addAndMakeVisible (b);
    };

    setupButton (phaseLButton, "FASE L");
    setupButton (phaseRButton, "FASE R");
    setupButton (bypassButton, "BYPASS");

    // ----- Attachments -----
    gainAttach    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "gain",    gainSlider);
    widthAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "width",   widthSlider);
    monoLowAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "monolow", monoLowSlider);
    phaseLAttach  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "phaseL",  phaseLButton);
    phaseRAttach  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "phaseR",  phaseRButton);
    bypassAttach  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "bypass",  bypassButton);

    // ----- Formato de texto de las cajas (despues de los attachments) -----
    // Ganancia: 1 decimal + " dB"
    gainSlider.setTextFromValueFunction ([](double value, int) {
        return juce::String (value, 1) + " dB";
    });
    gainSlider.setValueFromTextFunction ([](const juce::String& text) {
        return text.replace ("dB", "").replace (" ", "").getDoubleValue();
    });
    gainSlider.updateText();

    // Ancho: entero + " %"
    widthSlider.setTextFromValueFunction ([](double value, int) {
        return juce::String (juce::roundToInt (value)) + " %";
    });
    widthSlider.setValueFromTextFunction ([](const juce::String& text) {
        return text.replace ("%", "").replace (" ", "").getDoubleValue();
    });
    widthSlider.updateText();

    // Graves mono: entero + " Hz", o "Apagado" si es 0
    monoLowSlider.setTextFromValueFunction ([](double value, int) {
        if (value == 0.0) return juce::String ("Apagado");
        return juce::String (juce::roundToInt (value)) + " Hz";
    });
    monoLowSlider.setValueFromTextFunction ([](const juce::String& text) {
        if (text.containsIgnoreCase ("apagado")) return 0.0;
        return text.replace ("Hz", "").replace (" ", "").getDoubleValue();
    });
    monoLowSlider.updateText();

    // ----- Medidores -----
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (corrMeter);

    // Timer 30 Hz
    startTimerHz (30);
}

TopTrimEditor::~TopTrimEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void TopTrimEditor::paint (juce::Graphics& g)
{
    // Fondo principal
    g.fillAll (juce::Colour (0xff1c1d21));

    // Franja superior
    g.setColour (juce::Colour (0xff23242a));
    g.fillRect (0, 0, getWidth(), 44);

    // Textos cabecera
    g.setColour (juce::Colour (0xffd8b36a));
    g.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)
                          .withName (juce::Font::getDefaultMonospacedFontName())));
    g.drawText ("TOP TRIM", 20, 0, 200, 44, juce::Justification::centredLeft);
    g.drawText ("AnalogHM", getWidth() - 140, 0, 120, 44, juce::Justification::centredRight);
}

void TopTrimEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    area.removeFromTop (44); // espacio bajo la franja superior

    // Layout: perillas con etiquetas arriba, botones abajo (12px margen), medidores a la derecha ocupando todo el alto
    int knobW = 110;
    int knobH = 130;
    int labelH = 18;
    int gap = 16;
    int btnH = 32;
    int btnGap = 8;
    int marginBottom = 12;

    int startX = area.getX();
    int startY = area.getY();
    int rightMargin = 16;

    // Area de medidores a la derecha (ancho fijo)
    int meterW = 50;
    int meterGap = 10;
    int metersTotalW = 2 * meterW + meterGap;
    int meterX = area.getRight() - metersTotalW - rightMargin;

    // Area de controles a la izquierda
    int controlsRight = meterX - gap;

    // Perillas centradas horizontalmente en el area de controles
    int controlsWidth = controlsRight - startX;
    int knobsTotalW = 3 * knobW + 2 * gap;
    int knobsStartX = startX + (controlsWidth - knobsTotalW) / 2;

    // Etiquetas encima de perillas
    gainLabel.setBounds (knobsStartX, startY, knobW, labelH);
    widthLabel.setBounds (knobsStartX + knobW + gap, startY, knobW, labelH);
    monoLowLabel.setBounds (knobsStartX + 2 * (knobW + gap), startY, knobW, labelH);

    // Perillas
    int knobY = startY + labelH + 4;
    gainSlider.setBounds (knobsStartX, knobY, knobW, knobH);
    widthSlider.setBounds (knobsStartX + knobW + gap, knobY, knobW, knobH);
    monoLowSlider.setBounds (knobsStartX + 2 * (knobW + gap), knobY, knobW, knobH);

    // Botones pegados al borde inferior con margen
    int btnY = area.getBottom() - marginBottom - btnH;
    int btnW = 100;
    int buttonsTotalW = 3 * btnW + 2 * btnGap;
    int buttonsStartX = startX + (controlsWidth - buttonsTotalW) / 2;

    phaseLButton.setBounds (buttonsStartX, btnY, btnW, btnH);
    phaseRButton.setBounds (buttonsStartX + btnW + btnGap, btnY, btnW, btnH);
    bypassButton.setBounds (buttonsStartX + 2 * (btnW + btnGap), btnY, btnW, btnH);

    // Medidores a la derecha ocupando todo el alto disponible
    int meterY = startY;
    int meterH = area.getHeight() - (labelH + 4 + knobH) - 10; // deja espacio visual arriba

    inMeter.setBounds (meterX, meterY, meterW, meterH / 2 - 6);
    outMeter.setBounds (meterX + meterW + meterGap, meterY, meterW, meterH / 2 - 6);
    corrMeter.setBounds (meterX, meterY + meterH / 2 + 6, metersTotalW, 60);
}

void TopTrimEditor::timerCallback()
{
    auto linToDb = [] (float lin) -> float
    {
        return lin > 0.0f ? 20.0f * std::log10 (lin) : -60.0f;
    };

    float inDb  = linToDb (processor.inPeak.load());
    float outDb = linToDb (processor.outPeak.load());
    float corr  = processor.correlation.load();

    inMeter.setLevel (inDb);
    outMeter.setLevel (outDb);
    corrMeter.setCorrelation (corr);

    inMeter.repaint();
    outMeter.repaint();
    corrMeter.repaint();
}

<<<FIN>>>
