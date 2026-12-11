#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "TopEclipseProcessor.h"

// TOP ECLIPSE: la voz es el sol y el beat es la luna. Cuando la luna (el beat) tapa al sol (la voz),
// el plugin la aparta solo en esa zona. El mapa muestra la voz como una corona dorada, el beat como una
// nebulosa y la sombra que se quita al beat. El Copiloto IA explica el choque en palabras.
namespace eclui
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
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int, int, int, int, bool, int, int, bool, bool) override;
};
class MainView;
} // namespace eclui

class TopEclipseEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopEclipseEditor (TopEclipseProcessor&);
    ~TopEclipseEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();                 // un cuadro de animacion (las pruebas lo llaman a mano)
    void refreshAdviceNow();        // recalcula los consejos del Copiloto (pruebas)
    juce::String adviceText() const;
    static constexpr int baseW = 1080, baseH = 680;

private:
    void timerCallback() override { tickNow(); }
    eclui::LnF lnf;
    std::unique_ptr<eclui::MainView> view;
    juce::TooltipWindow tips { this, 700 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopEclipseEditor)
};
