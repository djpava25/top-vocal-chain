#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "TopOrbitProcessor.h"

// TOP ORBIT: un sistema planetario vivo. Cada banda es una orbita: cuanto mas ancha, mas se abre la corriente de
// estrellas de su zona en el mapa. El radar barre la salida, el escudo cuida la fase y la Gravedad mantiene los
// graves en el centro. La ventana se agranda o se achica a cualquier tamano sin perder nitidez.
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
    static constexpr int baseW = 1160, baseH = 780;

private:
    void timerCallback() override { tickNow(); }
    TopOrbitProcessor& proc;
    orbui::LnF lnf;
    std::unique_ptr<orbui::MainView> view;
    juce::TooltipWindow tips { this, 700 };
    bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopOrbitEditor)
};
