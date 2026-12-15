#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopCapsulaProcessor.h"

// TOP CAPSULA: equipo de rack de 3 unidades con aspecto real (placa con pintura en polvo azul grafito, placa de
// laton grabada, botones de tapa crema que se iluminan, perillas moleteadas con tapa de aluminio, pantalla de
// fosforo verde con la curva y medidor de LEDs). Se dibuja a la resolucion real de la pantalla.
namespace capui { class Panel; }

class TopCapsulaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopCapsulaEditor (TopCapsulaProcessor&);
    ~TopCapsulaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();
    static constexpr int W = 1240, H = 420;

private:
    void timerCallback() override { tickNow(); }
    TopCapsulaProcessor& proc;
    std::unique_ptr<capui::Panel> panel;
    juce::TooltipWindow tips { this, 700 };
    bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopCapsulaEditor)
};
