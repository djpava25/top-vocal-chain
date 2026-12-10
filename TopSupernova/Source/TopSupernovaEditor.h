#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "TopSupernovaProcessor.h"

// TOP SUPERNOVA: una estrella a punto de explotar. El medidor es el nucleo de la estrella (se calienta y
// crece cuanto mas empujas el Drive) y los 5 estilos son astros en una orbita.
namespace snui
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
} // namespace snui

class TopSupernovaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopSupernovaEditor (TopSupernovaProcessor&);
    ~TopSupernovaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();
    static constexpr int baseW = 1000, baseH = 600;

private:
    void timerCallback() override { tickNow(); }
    snui::LnF lnf;
    std::unique_ptr<snui::MainView> view;
    juce::TooltipWindow tips { this, 700 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopSupernovaEditor)
};
