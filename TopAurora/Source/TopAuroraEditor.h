#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopAuroraProcessor.h"

// TOP AURORA: una aurora en el cielo de otro planeta. Las cinco gemas de luz son los modos; la cortina de luz se
// tine del color del modo y se mueve con lo que el plugin esta haciendo. Abajo, el horizonte es el medidor.
namespace auui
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
} // namespace auui

class TopAuroraEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopAuroraEditor (TopAuroraProcessor&);
    ~TopAuroraEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();
    static constexpr int W = 1000, H = 620;

private:
    void timerCallback() override { tickNow(); }
    TopAuroraProcessor& proc;
    auui::LnF lnf;
    std::unique_ptr<auui::MainView> view;
    juce::TooltipWindow tips { this, 700 };
    bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopAuroraEditor)
};
