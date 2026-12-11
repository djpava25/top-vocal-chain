#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "TopConstellationProcessor.h"

// TOP CONSTELLATION: cada pista es una estrella del mismo cielo. En el mapa, lo horizontal es donde vive la
// pista en frecuencia (graves a la izquierda, brillo a la derecha) y lo vertical su prioridad. Cuando una pista
// le abre espacio a otra, una linea de luz va de la que cede a la que se protege, con cuanto y en que frecuencia.
namespace cstui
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
    void fillTextEditorBackground (juce::Graphics&, int, int, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int, int, juce::TextEditor&) override;
};
class MainView;
} // namespace cstui

class TopConstellationEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopConstellationEditor (TopConstellationProcessor&);
    ~TopConstellationEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();                 // un cuadro de animacion (las pruebas lo llaman a mano)
    juce::String nowText() const;   // la frase en vivo (pruebas)
    static constexpr int baseW = 1080, baseH = 680;

private:
    void timerCallback() override { tickNow(); }
    cstui::LnF lnf;
    std::unique_ptr<cstui::MainView> view;
    juce::TooltipWindow tips { this, 700 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopConstellationEditor)
};
