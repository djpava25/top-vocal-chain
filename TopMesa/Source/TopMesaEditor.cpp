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
