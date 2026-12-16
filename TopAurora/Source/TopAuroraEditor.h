#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopAuroraProcessor.h"

// TOP AURORA: equipo de rack con aspecto real, diseno propio de AnalogHM (esmalte martillado verde petroleo,
// asas cromadas, perillas moleteadas, selector de puntero, medidor redondo de aguja y LEDs por banda).
// Se dibuja a la resolucion real de la pantalla y se puede agrandar o achicar (40 % a 250 %).
namespace auui { class Panel; }

class TopAuroraEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopAuroraEditor (TopAuroraProcessor&);
    ~TopAuroraEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();
    static constexpr int W = 1160, H = 400;

private:
    void timerCallback() override { tickNow(); }
    TopAuroraProcessor& proc;
    std::unique_ptr<auui::Panel> panel;
    juce::TooltipWindow tips { this, 700 };
    bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopAuroraEditor)
};
