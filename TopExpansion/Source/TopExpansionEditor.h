#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "TopExpansionProcessor.h"

// TOP EXPANSION (linea espacial): al centro una singularidad donde se ve la forma de la curva y como la senal
// se expande; perillas como anillos de acrecion con una estrella que marca el valor.
namespace txui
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
} // namespace txui

class TopExpansionEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopExpansionEditor (TopExpansionProcessor&);
    ~TopExpansionEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();
    static constexpr int baseW = 1000, baseH = 600;

private:
    void timerCallback() override { tickNow(); }
    txui::LnF lnf;
    std::unique_ptr<txui::MainView> view;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopExpansionEditor)
};
