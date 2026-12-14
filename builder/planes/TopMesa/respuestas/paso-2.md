# Respuesta de Nemotron, paso 2: Interfaz

<<<ARCHIVO: TopMesa/Source/TopMesaEditor.h>>>
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopMesaProcessor.h"

// ================================================================================
// LookAndFeel personalizado para perillas rotativas
// ================================================================================
class TopMesaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TopMesaLookAndFeel() = default;

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<float> (x, y, width, height).reduced (4.0f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
        auto centre = bounds.getCentre();

        // Circulo de fondo
        g.setColour (juce::Colour (0xff1a1d22));
        g.fillEllipse (bounds);
        g.setColour (juce::Colour (0xff3a4048));
        g.drawEllipse (bounds, 1.0f);

        // Riel del arco
        juce::Path backgroundArc;
        backgroundArc.addCentredArc (centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0.0f,
                                     rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff2a2f36));
        g.strokePath (backgroundArc, juce::PathStrokeType (6.0f));

        // Arco de valor con color de acento
        auto accent = slider.getProperties().contains ("accent")
                        ? juce::Colour ((juce::uint32) slider.getProperties()["accent"])
                        : juce::Colour (0xffe8dcc2);
        auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        juce::Path valueArc;
        valueArc.addCentredArc (centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0.0f,
                                rotaryStartAngle, angle, true);
        g.setColour (accent);
        g.strokePath (valueArc, juce::PathStrokeType (6.0f));

        // Linea indicadora (marfil)
        auto lineLength = radius - 10.0f;
        auto indicatorAngle = angle;
        auto x1 = centre.x + std::sin (indicatorAngle) * (radius - 14.0f);
        auto y1 = centre.y - std::cos (indicatorAngle) * (radius - 14.0f);
        auto x2 = centre.x + std::sin (indicatorAngle) * lineLength;
        auto y2 = centre.y - std::cos (indicatorAngle) * lineLength;
        g.setColour (juce::Colour (0xffe8dcc2));
        g.drawLine (x1, y1, x2, y2, 2.0f);
    }
};

// ================================================================================
// Componente medidor vertical
// ================================================================================
class VerticalMeter : public juce::Component
{
public:
    VerticalMeter (const juce::String& name) : labelText (name) {}

    void setLevel (float newLevel) { targetLevel = newLevel; }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();

        // Riel oscuro
        g.setColour (juce::Colour (0xff101114));
        g.fillRect (bounds);

        // Nivel mostrado con caida suave
        auto levelDb = juce::Decibels::gainToDecibels (juce::jmax (displayLevel, 0.00001f));
        levelDb = juce::jlimit (-60.0f, 6.0f, levelDb);
        auto y = juce::jmap (levelDb, -60.0f, 6.0f, bounds.getBottom(), bounds.getY());

        // Color de la barra
        juce::Colour barColour = juce::Colour (0xff7fbf7f); // verde
        if (levelDb > 0.0f) barColour = juce::Colour (0xfff44336); // rojo
        else if (levelDb > -6.0f) barColour = juce::Colour (0xffffb347); // ambar

        g.setColour (barColour);
        g.fillRect (bounds.getX(), y, bounds.getWidth(), bounds.getBottom() - y);

        // Etiqueta abajo
        g.setColour (juce::Colour (0xff9a9ca3));
        g.setFont (juce::FontOptions (10.0f));
        g.drawText (labelText, bounds.reduced (2.0f), juce::Justification::centredBottom);
    }

    void updateSmoothing()
    {
        displayLevel = juce::jmax (targetLevel, displayLevel * 0.85f);
        repaint();
    }

private:
    juce::String labelText;
    float targetLevel = 0.0f;
    float displayLevel = 0.0f;
};

// ================================================================================
// LED SAT redondo
// ================================================================================
class SatLed : public juce::Component
{
public:
    SatLed() {}

    void setSatPeak (float peak) { satPeak = peak; }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced (4.0f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
        auto centre = bounds.getCentre();

        // Brillo proporcional a satPeak (apagado < 0.5, pleno >= 1.5)
        float brightness = juce::jlimit (0.0f, 1.0f, (satPeak - 0.5f) / 1.0f);
        juce::Colour ledColour = juce::Colour (0xffffb347).withAlpha (brightness);

        g.setColour (ledColour);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        // Borde tenue
        g.setColour (juce::Colour (0xff3a4048));
        g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.0f);
    }

private:
    float satPeak = 0.0f;
};

// ================================================================================
// Editor principal
// ================================================================================
class TopMesaEditor : public juce::AudioProcessorEditor,
                      public juce::Timer
{
public:
    TopMesaEditor (TopMesaProcessor&);
    ~TopMesaEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    TopMesaProcessor& processor;
    TopMesaLookAndFeel lnf;

    // Controles
    juce::Slider inputSlider;
    juce::Label inputLabel { {}, "Nivel" };

    juce::Slider hpfFreqSlider;
    juce::Label hpfFreqLabel { {}, "Frec" };
    juce::Label hpfTextLabel { {}, "12 dB/oct" };

    juce::Slider loFreqSlider;
    juce::Label loFreqLabel { {}, "Frec" };
    juce::Slider loGainSlider;
    juce::Label loGainLabel { {}, "Ganancia" };

    juce::Slider midFreqSlider;
    juce::Label midFreqLabel { {}, "Frec" };
    juce::Slider midGainSlider;
    juce::Label midGainLabel { {}, "Ganancia" };
    juce::Slider midQSlider;
    juce::Label midQLabel { {}, "Ancho Q" };

    juce::Slider hiFreqSlider;
    juce::Label hiFreqLabel { {}, "Frec" };
    juce::Slider hiGainSlider;
    juce::Label hiGainLabel { {}, "Ganancia" };

    // Botones
    juce::TextButton eqOnButton { "EQ IN" };
    juce::TextButton hpfOnButton { "IN" };
    juce::TextButton loBellButton { "SHELF" };
    juce::TextButton hiBellButton { "SHELF" };

    // Medidores y LED
    VerticalMeter inMeter { "Entrada" };
    VerticalMeter outMeter { "Salida" };
    SatLed satLed;

    // Attachments (declarados despues de los controles)
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hpfFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> loFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> loGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> midFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> midGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> midQAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hiFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hiGainAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> eqOnAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> hpfOnAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> loBellAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> hiBellAttachment;

    // Rectangulos de columna para separadores
    std::array<juce::Rectangle<int>, 5> columnBounds;

    // Funciones de formato para cajas de texto
    static juce::String gainToText (double value)
    {
        return juce::String (value, 1) + " dB";
    }
    static double textToGain (const juce::String& text)
    {
        return text.replace ("dB", "").replace ("+", "").getDoubleValue();
    }
    static juce::String freqToText (double value)
    {
        if (value < 1000.0)
            return juce::String (juce::roundToInt (value)) + " Hz";
        return juce::String (value / 1000.0, 1) + " kHz";
    }
    static double textToFreq (const juce::String& text)
    {
        auto t = text.replace ("Hz", "").replace ("kHz", "").replace ("k", "").trim();
        double v = t.getDoubleValue();
        if (text.containsIgnoreCase ("k"))
            v *= 1000.0;
        return v;
    }
    static juce::String qToText (double value)
    {
        return juce::String (value, 2);
    }
    static double textToQ (const juce::String& text)
    {
        return text.getDoubleValue();
    }

    void setupSlider (juce::Slider& slider, const juce::Colour& accent,
                      std::function<juce::String(double)> textFn,
                      std::function<double(const juce::String&)> valueFn);
    void setupLabel (juce::Label& label);
    void setupButton (juce::TextButton& button, const juce::Colour& accent);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopMesaEditor)
};
<<<FIN>>>

<<<ARCHIVO: TopMesa/Source/TopMesaEditor.cpp>>>
#include "TopMesaEditor.h"

// ================================================================================
TopMesaEditor::TopMesaEditor (TopMesaProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (760, 440);
    setLookAndFeel (&lnf);

    // Colores de acento por seccion
    const juce::Colour accentIn  (0xffe8dcc2); // marfil
    const juce::Colour accentLo  (0xffd9774a); // cobre
    const juce::Colour accentMid (0xff6fb3a8); // verde agua
    const juce::Colour accentHi  (0xff8fa8d8); // azul claro

    // ---- ENTRADA ----
    setupSlider (inputSlider, accentIn, gainToText, textToGain);
    inputSlider.setRange (-20.0, 20.0, 0.1);
    inputSlider.setValue (0.0);
    setupLabel (inputLabel);
    addAndMakeVisible (inputSlider);
    addAndMakeVisible (inputLabel);
    addAndMakeVisible (satLed);

    // ---- FILTRO ----
    setupSlider (hpfFreqSlider, accentIn, freqToText, textToFreq);
    hpfFreqSlider.setRange (20.0, 500.0, 1.0);
    hpfFreqSlider.setValue (80.0);
    setupLabel (hpfFreqLabel);
    addAndMakeVisible (hpfFreqSlider);
    addAndMakeVisible (hpfFreqLabel);

    hpfTextLabel.setColour (juce::Label::textColourId, juce::Colour (0xff9a9ca3));
    hpfTextLabel.setFont (juce::FontOptions (12.0f));
    hpfTextLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (hpfTextLabel);

    // ---- GRAVES ----
    setupSlider (loFreqSlider, accentLo, freqToText, textToFreq);
    loFreqSlider.setRange (40.0, 800.0, 1.0);
    loFreqSlider.setValue (120.0);
    setupLabel (loFreqLabel);
    addAndMakeVisible (loFreqSlider);
    addAndMakeVisible (loFreqLabel);

    setupSlider (loGainSlider, accentLo, gainToText, textToGain);
    loGainSlider.setRange (-10.0, 10.0, 0.1);
    loGainSlider.setValue (0.0);
    setupLabel (loGainLabel);
    addAndMakeVisible (loGainSlider);
    addAndMakeVisible (loGainLabel);

    // ---- MEDIOS ----
    setupSlider (midFreqSlider, accentMid, freqToText, textToFreq);
    midFreqSlider.setRange (400.0, 8000.0, 1.0);
    midFreqSlider.setValue (1500.0);
    setupLabel (midFreqLabel);
    addAndMakeVisible (midFreqSlider);
    addAndMakeVisible (midFreqLabel);

    setupSlider (midGainSlider, accentMid, gainToText, textToGain);
    midGainSlider.setRange (-10.0, 10.0, 0.1);
    midGainSlider.setValue (0.0);
    setupLabel (midGainLabel);
    addAndMakeVisible (midGainSlider);
    addAndMakeVisible (midGainLabel);

    setupSlider (midQSlider, accentMid, qToText, textToQ);
    midQSlider.setRange (0.4, 4.0, 0.01);
    midQSlider.setValue (0.9);
    setupLabel (midQLabel);
    addAndMakeVisible (midQSlider);
    addAndMakeVisible (midQLabel);

    // ---- AGUDOS ----
    setupSlider (hiFreqSlider, accentHi, freqToText, textToFreq);
    hiFreqSlider.setRange (800.0, 15000.0, 1.0);
    hiFreqSlider.setValue (8000.0);
    setupLabel (hiFreqLabel);
    addAndMakeVisible (hiFreqSlider);
    addAndMakeVisible (hiFreqLabel);

    setupSlider (hiGainSlider, accentHi, gainToText, textToGain);
    hiGainSlider.setRange (-10.0, 10.0, 0.1);
    hiGainSlider.setValue (0.0);
    setupLabel (hiGainLabel);
    addAndMakeVisible (hiGainSlider);
    addAndMakeVisible (hiGainLabel);

    // ---- BOTONES ----
    setupButton (eqOnButton, accentIn);
    eqOnButton.setClickingTogglesState (true);
    addAndMakeVisible (eqOnButton);

    setupButton (hpfOnButton, accentIn);
    hpfOnButton.setClickingTogglesState (true);
    addAndMakeVisible (hpfOnButton);

    setupButton (loBellButton, accentLo);
    loBellButton.setClickingTogglesState (true);
    loBellButton.onStateChange = [this]()
    {
        loBellButton.setButtonText (loBellButton.getToggleState() ? "CAMPANA" : "SHELF");
    };
    loBellButton.setButtonText (processor.apvts.getRawParameterValue ("loBell")->load() > 0.5f ? "CAMPANA" : "SHELF");
    addAndMakeVisible (loBellButton);

    setupButton (hiBellButton, accentHi);
    hiBellButton.setClickingTogglesState (true);
    hiBellButton.onStateChange = [this]()
    {
        hiBellButton.setButtonText (hiBellButton.getToggleState() ? "CAMPANA" : "SHELF");
    };
    hiBellButton.setButtonText (processor.apvts.getRawParameterValue ("hiBell")->load() > 0.5f ? "CAMPANA" : "SHELF");
    addAndMakeVisible (hiBellButton);

    // ---- MEDIDORES ----
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);

    // ---- ATTACHMENTS ----
    inputAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "input",   inputSlider);
    hpfFreqAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "hpfFreq", hpfFreqSlider);
    loFreqAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "loFreq",  loFreqSlider);
    loGainAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "loGain",  loGainSlider);
    midFreqAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "midFreq", midFreqSlider);
    midGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "midGain", midGainSlider);
    midQAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "midQ",    midQSlider);
    hiFreqAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "hiFreq",  hiFreqSlider);
    hiGainAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "hiGain",  hiGainSlider);

    eqOnAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "eqOn",    eqOnButton);
    hpfOnAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "hpfOn",   hpfOnButton);
    loBellAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "loBell",  loBellButton);
    hiBellAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "hiBell",  hiBellButton);

    // Asignar funciones de formato DESPUES de crear attachments
    inputSlider.textFromValueFunction   = gainToText;
    inputSlider.valueFromTextFunction   = textToGain;
    hpfFreqSlider.textFromValueFunction = freqToText;
    hpfFreqSlider.valueFromTextFunction = textToFreq;
    loFreqSlider.textFromValueFunction  = freqToText;
    loFreqSlider.valueFromTextFunction  = textToFreq;
    loGainSlider.textFromValueFunction  = gainToText;
    loGainSlider.valueFromTextFunction  = textToGain;
    midFreqSlider.textFromValueFunction = freqToText;
    midFreqSlider.valueFromTextFunction = textToFreq;
    midGainSlider.textFromValueFunction = gainToText;
    midGainSlider.valueFromTextFunction = textToGain;
    midQSlider.textFromValueFunction    = qToText;
    midQSlider.valueFromTextFunction    = textToQ;
    hiFreqSlider.textFromValueFunction  = freqToText;
    hiFreqSlider.valueFromTextFunction  = textToFreq;
    hiGainSlider.textFromValueFunction  = gainToText;
    hiGainSlider.valueFromTextFunction  = textToGain;

    // Forzar actualizacion de texto
    inputSlider.updateText();
    hpfFreqSlider.updateText();
    loFreqSlider.updateText();
    loGainSlider.updateText();
    midFreqSlider.updateText();
    midGainSlider.updateText();
    midQSlider.updateText();
    hiFreqSlider.updateText();
    hiGainSlider.updateText();

    // Timer para medidores (30 Hz)
    startTimerHz (30);
}

TopMesaEditor::~TopMesaEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

// ================================================================================
void TopMesaEditor::paint (juce::Graphics& g)
{
    // Fondo pizarra
    g.fillAll (juce::Colour (0xff262a30));

    // Franja superior
    g.setColour (juce::Colour (0xff31363e));
    g.fillRect (0, 0, getWidth(), 44);

    // Titulo izquierda
    g.setColour (juce::Colour (0xffe8dcc2));
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("TOP MESA", 20, 0, 200, 44, juce::Justification::centredLeft);

    // Texto derecha
    g.setColour (juce::Colour (0xff9a9ca3));
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("EQ de consola  -  AnalogHM", getWidth() - 260, 0, 240, 44, juce::Justification::centredRight);

    // Separadores verticales entre columnas
    g.setColour (juce::Colour (0xff3a4048));
    for (int i = 0; i < 4; ++i)
    {
        auto x = columnBounds[i].getRight();
        g.drawLine (x, 44, x, getHeight(), 1.0f);
    }
}

void TopMesaEditor::resized()
{
    auto area = getLocalBounds().withTrimmedTop (44).reduced (14);

    // Medidores a la derecha
    auto meters = area.removeFromRight (84);
    area.removeFromRight (14); // gap
    inMeter  = meters.removeFromLeft (meters.getWidth() / 2).reduced (4, 0);
    outMeter = meters.reduced (4, 0);

    // Cinco columnas iguales
    const int w = area.getWidth() / 5;
    columnBounds.fill (juce::Rectangle<int>());

    // Arreglo de punteros a controles por columna para layout generico
    struct ColControls
    {
        juce::Component* title = nullptr;
        juce::Component* btn = nullptr;
        juce::Component* row1Label = nullptr;
        juce::Component* row1Knob = nullptr;
        juce::Component* row2Label = nullptr;
        juce::Component* row2Knob = nullptr;
        juce::Component* row3Label = nullptr;
        juce::Component* row3Knob = nullptr;
    };

    std::array<ColControls, 5> cols;

    // Columna 0: ENTRADA
    cols[0].title = new juce::Label ({}, "ENTRADA");
    cols[0].row1Label = &inputLabel;
    cols[0].row1Knob = &inputSlider;
    cols[0].row2Knob = &satLed; // LED en fila 2
    cols[0].btn = &eqOnButton;

    // Columna 1: FILTRO
    cols[1].title = new juce::Label ({}, "FILTRO");
    cols[1].row1Label = &hpfFreqLabel;
    cols[1].row1Knob = &hpfFreqSlider;
    cols[1].row2Knob = &hpfTextLabel; // Texto fijo en fila 2
    cols[1].btn = &hpfOnButton;

    // Columna 2: GRAVES
    cols[2].title = new juce::Label ({}, "GRAVES");
    cols[2].row1Label = &loFreqLabel;
    cols[2].row1Knob = &loFreqSlider;
    cols[2].row2Label = &loGainLabel;
    cols[2].row2Knob = &loGainSlider;
    cols[2].btn = &loBellButton;

    // Columna 3: MEDIOS
    cols[3].title = new juce::Label ({}, "MEDIOS");
    cols[3].row1Label = &midFreqLabel;
    cols[3].row1Knob = &midFreqSlider;
    cols[3].row2Label = &midGainLabel;
    cols[3].row2Knob = &midGainSlider;
    cols[3].row3Label = &midQLabel;
    cols[3].row3Knob = &midQSlider;
    cols[3].btn = nullptr;

    // Columna 4: AGUDOS
    cols[4].title = new juce::Label ({}, "AGUDOS");
    cols[4].row1Label = &hiFreqLabel;
    cols[4].row1Knob = &hiFreqSlider;
    cols[4].row2Label = &hiGainLabel;
    cols[4].row2Knob = &hiGainSlider;
    cols[4].btn = &hiBellButton;

    for (int i = 0; i < 5; ++i)
    {
        auto col = area.removeFromLeft (w).reduced (6, 0);
        columnBounds[i] = col; // guardar para separadores

        // Titulo
        auto titleArea = col.removeFromTop (22);
        if (cols[i].title)
        {
            cols[i].title->setColour (juce::Label::textColourId, juce::Colour (0xffe8dcc2));
            cols[i].title->setFont (juce::FontOptions (13.0f, juce::Font::bold));
            cols[i].title->setJustificationType (juce::Justification::centred);
            addAndMakeVisible (cols[i].title);
            cols[i].title->setBounds (titleArea);
        }

        // Boton abajo
        juce::Rectangle<int> btnArea;
        if (cols[i].btn)
        {
            btnArea = col.removeFromBottom (30);
            cols[i].btn->setBounds (btnArea.reduced (0, 2).withHeight (26));
        }
        else
        {
            col.removeFromBottom (30); // espacio vacio
        }
        col.removeFromBottom (8); // gap

        // Tres filas iguales
        const int h = col.getHeight() / 3;
        auto row1 = col.removeFromTop (h);
        auto row2 = col.removeFromTop (h);
        auto row3 = col; // lo que queda

        auto placeRow = [](juce::Rectangle<int> r, juce::Component* label, juce::Component* knob)
        {
            if (label)
            {
                label->setBounds (r.removeFromTop (16));
            }
            if (knob)
            {
                knob->setBounds (r);
            }
        };

        placeRow (row1, cols[i].row1Label, cols[i].row1Knob);
        placeRow (row2, cols[i].row2Label, cols[i].row2Knob);
        placeRow (row3, cols[i].row3Label, cols[i].row3Knob);
    }
}

void TopMesaEditor::timerCallback()
{
    // Medidores con caida suave
    inMeter.setLevel (processor.inPeak.load());
    outMeter.setLevel (processor.outPeak.load());
    inMeter.updateSmoothing();
    outMeter.updateSmoothing();

    // LED SAT
    satLed.setSatPeak (processor.satPeak.load());
    satLed.repaint();
}

// ================================================================================
void TopMesaEditor::setupSlider (juce::Slider& slider, const juce::Colour& accent,
                                 std::function<juce::String(double)> textFn,
                                 std::function<double(const juce::String&)> valueFn)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 18);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe8dcc2));
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff1a1d22));
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0x00000000));
    slider.getProperties().set ("accent", (juce::int64) accent.getARGB());
}

void TopMesaEditor::setupLabel (juce::Label& label)
{
    label.setColour (juce::Label::textColourId, juce::Colour (0xff9a9ca3));
    label.setFont (juce::FontOptions (12.0f));
    label.setJustificationType (juce::Justification::centred);
}

void TopMesaEditor::setupButton (juce::TextButton& button, const juce::Colour& accent)
{
    button.setColour (juce::TextButton::buttonColourId, accent);
    button.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff1a1d22));
    button.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1a1d22));
    button.setColour (juce::TextButton::buttonOnColourId, accent);
}
<<<FIN>>>
