#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopCosmosProcessor.h"

// TOP COSMOS: "del caos al cosmos". A la izquierda el polvo cosmico (el ruido) que la limpieza barre;
// a la derecha la gravedad que mantiene la voz en una orbita pareja. Abajo, los medidores y la orbita de la voz.
namespace cosui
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
} // namespace cosui

class TopCosmosEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopCosmosEditor (TopCosmosProcessor&);
    ~TopCosmosEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();
    static constexpr int W = 1040, H = 660;

private:
    void timerCallback() override { tickNow(); }
    TopCosmosProcessor& proc;
    cosui::LnF lnf;
    std::unique_ptr<cosui::MainView> view;
    juce::TooltipWindow tips { this, 700 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopCosmosEditor)
};
