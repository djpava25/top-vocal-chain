#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "TopGenesisProcessor.h"

// TOP GENESIS: el nacimiento de un sonido. Arriba le escribes a la IA; en el centro una galaxia en espiral se forma
// con la onda que suena (cada nota es una estrella en orbita); a la derecha los pasos del arpegio como planetas.
namespace gnui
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
} // namespace gnui

class TopGenesisEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopGenesisEditor (TopGenesisProcessor&);
    ~TopGenesisEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();
    static constexpr int W = 1280, H = 846;
    gnui::MainView* getView() { return view.get(); }
    void openListen();                 // abre el oido (para la foto de prueba)

private:
    void timerCallback() override { tickNow(); }
    TopGenesisProcessor& proc;
    gnui::LnF lnf;
    std::unique_ptr<gnui::MainView> view;
    juce::TooltipWindow tips { this, 700 };
    bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopGenesisEditor)
};
