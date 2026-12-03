#include "PluginEditor.h"

TopVoxBotEditor::TopVoxBotEditor(TopVoxBotProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p) {
    setLookAndFeel(&lookAndFeel);
    setSize(1080, 600);

    // Top bar
    for (int i = 0; i < audioProcessor.getNumPrograms(); ++i)
        presetBox.addItem(audioProcessor.getProgramName(i), i + 1);
    presetBox.setSelectedId(audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setTextWhenNothingSelected("Presets");
    presetBox.onChange = [this] {
        audioProcessor.setCurrentProgram(presetBox.getSelectedId() - 1);
    };
    addAndMakeVisible(presetBox);
    addAndMakeVisible(bypassBtn);
    addAndMakeVisible(spacePostBtn);
    addAndMakeVisible(filterPostBtn);

    auto bindBtn = [&](juce::ToggleButton& b, const char* id) {
        addAndMakeVisible(b);
        buttonAtts.push_back(std::make_unique<ButtonAtt>(audioProcessor.apvts, id, b));
    };
    bindBtn(bypassBtn, "bypass");
    bindBtn(spacePostBtn, "spacePost");
    bindBtn(filterPostBtn, "filterPost");
    bindBtn(dynOnBtn, "dynOn");   bindBtn(dynSoloBtn, "dynSolo");
    bindBtn(toneOnBtn, "toneOn"); bindBtn(toneSoloBtn, "toneSolo");
    bindBtn(spaceOnBtn, "spaceOn"); bindBtn(spaceSoloBtn, "spaceSolo");
    bindBtn(sfxOnBtn, "sfxOn");   bindBtn(sfxSoloBtn, "sfxSolo");
    bindBtn(pingPongBtn, "delayPingPong");

    auto bindCombo = [&](juce::ComboBox& c, const char* id) {
        if (auto* param = dynamic_cast<juce::AudioParameterChoice*>(audioProcessor.apvts.getParameter(id))) {
            c.addItemList(param->choices, 1);
        }
        addAndMakeVisible(c);
        comboAtts.push_back(std::make_unique<ComboAtt>(audioProcessor.apvts, id, c));
    };
    bindCombo(dynModeBox, "dynMode");
    bindCombo(toneModeBox, "toneMode");
    bindCombo(spaceModeBox, "spaceMode");
    bindCombo(sfxModeBox, "sfxMode");
    bindCombo(delayRateBox, "delayRate");

    auto bindKnob = [&](juce::Slider& s, juce::Label& l, const juce::String& text, const char* id) {
        setupKnob(s, l, text);
        sliderAtts.push_back(std::make_unique<SliderAtt>(audioProcessor.apvts, id, s));
    };

    bindKnob(gateSlider, gateLbl, "Compuerta", "gate");
    bindKnob(compSlider, compLbl, juce::String::fromUTF8 ("Compresión"), "comp");
    bindKnob(compColorSlider, compColorLbl, "Color", "compColor");
    bindKnob(deEssSlider, deEssLbl, "De-esser", "deEss");
    bindKnob(deEssFocusSlider, deEssFocusLbl, "Foco", "deEssFocus");

    bindKnob(hpfSlider, hpfLbl, "HPF", "hpf");
    bindKnob(lpfSlider, lpfLbl, "LPF", "lpf");
    bindKnob(lowSlider, lowLbl, "Graves", "lowTone");
    bindKnob(midSlider, midLbl, "Medios", "midTone");
    bindKnob(highSlider, highLbl, "Agudos", "highTone");
    bindKnob(airSlider, airLbl, "Aire", "airPlus");

    bindKnob(revSlider, revLbl, "Reverb", "reverb");
    bindKnob(revTimeSlider, revTimeLbl, "Tiempo", "revTime");
    bindKnob(revDuckSlider, revDuckLbl, "Duck reverb", "revDuck");
    bindKnob(delSlider, delLbl, "Delay", "delay");
    bindKnob(delDuckSlider, delDuckLbl, "Duck delay", "delayDuck");
    bindKnob(spaceToneSlider, spaceToneLbl, "Tono", "spaceTone");

    bindKnob(sfxSlider, sfxLbl, "Efecto", "sfxAmount");
    bindKnob(enhSlider, enhLbl, "Realce", "enhancer");
    bindKnob(inGainSlider, inGainLbl, "Entrada", "inputGain");
    bindKnob(outGainSlider, outGainLbl, "Salida", "outputGain");

    startTimerHz(30);
}

TopVoxBotEditor::~TopVoxBotEditor() {
    setLookAndFeel(nullptr);
}

void TopVoxBotEditor::setupKnob(juce::Slider& s, juce::Label& l, const juce::String& text) {
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 16);
    addAndMakeVisible(s);

    l.setText(text, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    addAndMakeVisible(l);
}

void TopVoxBotEditor::timerCallback() {
    uiIn = audioProcessor.meterIn.load();
    uiOut = audioProcessor.meterOut.load();
    uiGr = audioProcessor.meterGrDb.load();
    uiDs = audioProcessor.meterDsDb.load();
    // si el programa cambia el preset, la lista lo sigue
    if (audioProcessor.getCurrentProgram() != lastPreset) {
        lastPreset = audioProcessor.getCurrentProgram();
        presetBox.setSelectedId(lastPreset + 1, juce::dontSendNotification);
    }
    repaint(370, 516, 260, 74);   // solo los medidores (antes se redibujaba toda la ventana 30 veces por segundo)
}

void TopVoxBotEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xFF14161B));

    // Header
    g.setColour(juce::Colour(0xFF1C1F26));
    g.fillRect(0, 0, getWidth(), 52);
    g.setColour(juce::Colour(0xFFF2B705));
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("TOP VOX BOT  |  Channel strip vocal", 16, 10, 420, 32, juce::Justification::centredLeft);
    g.setColour(juce::Colours::grey);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText("ANALOG HM  -  DJ PAVA HM MUSIC", 16, 34, 300, 14, juce::Justification::centredLeft);

    // 4 Module Cards
    const juce::String titles[4] = { juce::String::fromUTF8 ("DINÁMICA"), "TONO", "ESPACIO", "EFECTOS" };
    const int cardW = (getWidth() - 50) / 4;
    for (int i = 0; i < 4; ++i) {
        juce::Rectangle<float> card(10.0f + i * (cardW + 10.0f), 62.0f, static_cast<float>(cardW), 438.0f);
        g.setColour(juce::Colour(0xFF1D2028));
        g.fillRoundedRectangle(card, 10.0f);
        g.setColour(juce::Colour(0xFF2D323E));
        g.drawRoundedRectangle(card, 10.0f, 1.5f);

        g.setColour(juce::Colour(0xFFF2B705));
        g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
        g.drawText(titles[i], static_cast<int>(card.getX()) + 12, 72, 120, 24, juce::Justification::centredLeft);
    }

    // Bottom bar & Meters
    g.setColour(juce::Colour(0xFF1C1F26));
    g.fillRect(0, 510, getWidth(), 90);

    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::FontOptions(12.0f));
    g.drawText(juce::String::formatted("COMP: -%.1f dB   DE-ESS: -%.1f dB", uiGr, uiDs), 380, 525, 240, 20, juce::Justification::centred);

    auto drawMeter = [&](int x, int y, const char* lbl, float val, juce::Colour col) {
        g.setColour(juce::Colours::grey);
        g.drawText(lbl, x, y, 40, 16, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xFF2B2E36));
        g.fillRoundedRectangle(static_cast<float>(x + 42), static_cast<float>(y + 3), 180.0f, 10.0f, 4.0f);
        g.setColour(col);
        g.fillRoundedRectangle(static_cast<float>(x + 42), static_cast<float>(y + 3),
                               180.0f * juce::jlimit(0.0f, 1.0f, val), 10.0f, 4.0f);
    };
    drawMeter(380, 550, "ENT", uiIn, juce::Colour(0xFF38BDF8));
    drawMeter(380, 570, "SAL", uiOut, juce::Colour(0xFFF2B705));
}

void TopVoxBotEditor::resized() {
    presetBox.setBounds(450, 12, 180, 28);
    spacePostBtn.setBounds(650, 12, 110, 28);
    filterPostBtn.setBounds(770, 12, 110, 28);
    bypassBtn.setBounds(960, 12, 100, 28);

    const int cardW = (getWidth() - 50) / 4;
    auto placeHeader = [&](int col, juce::ToggleButton& on, juce::ToggleButton& solo, juce::ComboBox& mode) {
        int x = 10 + col * (cardW + 10);
        on.setBounds(x + cardW - 100, 70, 48, 24);
        solo.setBounds(x + cardW - 48, 70, 40, 24);
        mode.setBounds(x + 12, 104, cardW - 24, 26);
    };
    placeHeader(0, dynOnBtn, dynSoloBtn, dynModeBox);
    placeHeader(1, toneOnBtn, toneSoloBtn, toneModeBox);
    placeHeader(2, spaceOnBtn, spaceSoloBtn, spaceModeBox);
    placeHeader(3, sfxOnBtn, sfxSoloBtn, sfxModeBox);

    auto placeKnob = [&](int col, int row, int subCol, juce::Slider& s, juce::Label& l) {
        int x = 20 + col * (cardW + 10) + subCol * ((cardW - 20) / 2);
        int y = 146 + row * 110;
        l.setBounds(x, y, 100, 16);
        s.setBounds(x + 10, y + 18, 80, 82);
    };

    // Col 0: Dynamics
    placeKnob(0, 0, 0, gateSlider, gateLbl);
    placeKnob(0, 0, 1, compSlider, compLbl);
    placeKnob(0, 1, 0, compColorSlider, compColorLbl);
    placeKnob(0, 1, 1, deEssSlider, deEssLbl);
    placeKnob(0, 2, 0, deEssFocusSlider, deEssFocusLbl);

    // Col 1: Tone
    placeKnob(1, 0, 0, hpfSlider, hpfLbl);
    placeKnob(1, 0, 1, lpfSlider, lpfLbl);
    placeKnob(1, 1, 0, lowSlider, lowLbl);
    placeKnob(1, 1, 1, midSlider, midLbl);
    placeKnob(1, 2, 0, highSlider, highLbl);
    placeKnob(1, 2, 1, airSlider, airLbl);

    // Col 2: Space
    placeKnob(2, 0, 0, revSlider, revLbl);
    placeKnob(2, 0, 1, revTimeSlider, revTimeLbl);
    placeKnob(2, 1, 0, revDuckSlider, revDuckLbl);
    placeKnob(2, 1, 1, delSlider, delLbl);
    placeKnob(2, 2, 0, delDuckSlider, delDuckLbl);
    placeKnob(2, 2, 1, spaceToneSlider, spaceToneLbl);
    delayRateBox.setBounds(22 + 2 * (cardW + 10), 464, 105, 24);
    pingPongBtn.setBounds(135 + 2 * (cardW + 10), 464, 105, 24);

    // Col 3: SFX
    placeKnob(3, 0, 0, sfxSlider, sfxLbl);
    placeKnob(3, 0, 1, enhSlider, enhLbl);

    // Bottom I/O
    inGainLbl.setBounds(20, 514, 70, 16);
    inGainSlider.setBounds(20, 530, 70, 64);
    outGainLbl.setBounds(980, 514, 70, 16);
    outGainSlider.setBounds(980, 530, 70, 64);
}
