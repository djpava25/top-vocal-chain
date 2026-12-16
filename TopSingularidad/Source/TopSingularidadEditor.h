#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopSingularidadProcessor.h"

// TOP SINGULARIDAD: ventana con el agujero negro de AnalogHM en el centro (disco de acrecion que gira).
// Se puede agrandar o achicar (40 % a 250 %) y recuerda el tamano.
namespace sgui { class Panel; }

class TopSingularidadEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopSingularidadEditor (TopSingularidadProcessor&);
    ~TopSingularidadEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();
    static constexpr int W = 1180, H = 660;

private:
    void timerCallback() override { tickNow(); }
    TopSingularidadProcessor& proc;
    std::unique_ptr<sgui::Panel> panel;
    juce::TooltipWindow tips { this, 700 };
    bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopSingularidadEditor)
};
