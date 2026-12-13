#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopPulsarProcessor.h"

// TOP PULSAR: una estrella de neutrones que gira y lanza dos haces de luz. La luz es la de la celda optica:
// cuanto mas comprime, mas brilla el pulsar y mas abiertos salen los haces. Arriba, el VU (GR, +4, +10).
namespace psui
{
class LnF : public juce::LookAndFeel_V4
{
public:
    LnF();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int, int) override;
};
class MainView;
} // namespace psui

class TopPulsarEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopPulsarEditor (TopPulsarProcessor&);
    ~TopPulsarEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();
    static constexpr int W = 1000, H = 620;

private:
    void timerCallback() override { tickNow(); }
    TopPulsarProcessor& proc;
    psui::LnF lnf;
    std::unique_ptr<psui::MainView> view;
    juce::TooltipWindow tips { this, 700 };
    bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopPulsarEditor)
};
