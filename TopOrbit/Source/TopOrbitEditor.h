#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "TopOrbitProcessor.h"

// TOP ORBIT: un sistema planetario. Cada banda es una orbita: cuanto mas ancha, mas se abre la nebulosa de su
// zona en el mapa. El vectorscopio es el radar de la nave y la Gravedad mantiene los graves en el centro.
namespace orbui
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
} // namespace orbui

class TopOrbitEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopOrbitEditor (TopOrbitProcessor&);
    ~TopOrbitEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();
    void setScopeMode (int);
    static constexpr int baseW = 1000, baseH = 640;

private:
    void timerCallback() override { tickNow(); }
    orbui::LnF lnf;
    std::unique_ptr<orbui::MainView> view;
    juce::TooltipWindow tips { this, 700 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopOrbitEditor)
};
