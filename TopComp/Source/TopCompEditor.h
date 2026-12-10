#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "TopCompProcessor.h"

// TOP BLUE COMP (linea espacial): perillas como planetas con su orbita y un medidor en forma de ventana
// redonda; la aguja es el rayo de la lampara optica, que brilla mas cuanto mas comprime.
namespace topcompui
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
} // namespace topcompui

class TopCompEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopCompEditor (TopCompProcessor&);
    ~TopCompEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();
    static constexpr int baseW = 1400, baseH = 500;

private:
    void timerCallback() override { tickNow(); }
    topcompui::LnF lnf;
    std::unique_ptr<topcompui::MainView> view;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopCompEditor)
};
