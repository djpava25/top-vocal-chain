#pragma once
// TOP VOX BOT (AnalogHM): ventana con 4 tarjetas (DINAMICA, TONO, ESPACIO, EFECTOS), ruteo y medidores.
#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

class TopVoxBotLook : public juce::LookAndFeel_V4 {
public:
    TopVoxBotLook() {
        setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xFFF2B705));
        setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xFF2B2E36));
        setColour(juce::Slider::thumbColourId, juce::Colour(0xFF38BDF8));
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1E2028));
        setColour(juce::ComboBox::textColourId, juce::Colours::white);
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xFF3A3F4B));
    }
};

class TopVoxBotEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit TopVoxBotEditor(TopVoxBotProcessor&);
    ~TopVoxBotEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    int lastPreset = -1;
    void setupKnob(juce::Slider& s, juce::Label& l, const juce::String& text);

    TopVoxBotProcessor& audioProcessor;
    TopVoxBotLook lookAndFeel;

    // Top bar
    juce::ComboBox presetBox;
    juce::ToggleButton bypassBtn{ "APAGADO" };
    juce::ToggleButton spacePostBtn{ juce::String::fromUTF8 ("Espacio al final") };
    juce::ToggleButton filterPostBtn{ "Tono al final" };

    // Module toggles & modes
    juce::ToggleButton dynOnBtn{ "ON" }, dynSoloBtn{ "S" };
    juce::ToggleButton toneOnBtn{ "ON" }, toneSoloBtn{ "S" };
    juce::ToggleButton spaceOnBtn{ "ON" }, spaceSoloBtn{ "S" };
    juce::ToggleButton sfxOnBtn{ "ON" }, sfxSoloBtn{ "S" };

    juce::ComboBox dynModeBox, toneModeBox, spaceModeBox, sfxModeBox, delayRateBox;
    juce::ToggleButton pingPongBtn{ "Ping-Pong" };

    // Sliders & labels
    juce::Slider gateSlider, compSlider, compColorSlider, deEssSlider, deEssFocusSlider;
    juce::Slider hpfSlider, lpfSlider, lowSlider, midSlider, highSlider, airSlider;
    juce::Slider revSlider, revTimeSlider, revDuckSlider, delSlider, delDuckSlider, spaceToneSlider;
    juce::Slider sfxSlider, enhSlider, inGainSlider, outGainSlider;

    juce::Label gateLbl, compLbl, compColorLbl, deEssLbl, deEssFocusLbl;
    juce::Label hpfLbl, lpfLbl, lowLbl, midLbl, highLbl, airLbl;
    juce::Label revLbl, revTimeLbl, revDuckLbl, delLbl, delDuckLbl, spaceToneLbl;
    juce::Label sfxLbl, enhLbl, inGainLbl, outGainLbl;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::vector<std::unique_ptr<SliderAtt>> sliderAtts;
    std::vector<std::unique_ptr<ButtonAtt>> buttonAtts;
    std::vector<std::unique_ptr<ComboAtt>> comboAtts;

    float uiIn = 0.0f, uiOut = 0.0f, uiGr = 0.0f, uiDs = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TopVoxBotEditor)
};
