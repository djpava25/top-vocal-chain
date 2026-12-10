#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "TopTune2Processor.h"

// TOP TUNE 2: un portal de otra dimension. Las 12 notas son estrellas en el borde del portal
// (se encienden y apagan con un clic), la voz entra como un cometa y la nota corregida brilla en dorado.
namespace tt2ui
{
class LnF : public juce::LookAndFeel_V4
{
public:
    LnF();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int, int) override;
};

class MainView;
} // namespace tt2ui

class TopTune2Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopTune2Editor (TopTune2Processor&);
    ~TopTune2Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();                          // un cuadro de animacion (para las pruebas)
    static constexpr int baseW = 1000, baseH = 640;

private:
    void timerCallback() override { tickNow(); }
    tt2ui::LnF lnf;
    std::unique_ptr<tt2ui::MainView> view;
    juce::TooltipWindow tips { this, 700 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTune2Editor)
};
