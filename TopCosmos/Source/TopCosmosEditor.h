#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopCosmosProcessor.h"

// TOP COSMOS: mapa estelar. NEBULOSA (el espectro: voz, piso de ruido y lo que se quita), ORBITA DE LA VOZ
// (el nivelador) y tres constelaciones de perillas: LIMPIEZA, NIVELADOR y VOZ. Se agranda o achica (40-250 %).
namespace cosui { class MainView; }

class TopCosmosEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopCosmosEditor (TopCosmosProcessor&);
    ~TopCosmosEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickNow();
    static constexpr int W = 1200, H = 720;

private:
    void timerCallback() override { tickNow(); }
    TopCosmosProcessor& proc;
    std::unique_ptr<cosui::MainView> view;
    juce::TooltipWindow tips { this, 700 };
    bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopCosmosEditor)
};
