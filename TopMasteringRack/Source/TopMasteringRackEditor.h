#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "TopMasteringRackProcessor.h"

namespace tmrui { class RackView; class RackLnF; }

// Interfaz de TOP MASTERING RACK: los equipos uno debajo del otro, como un rack de mastering real, con las
// flechas de la senal entre ellos y, a la derecha, la etapa y el modelo de cada uno (todo propio de AnalogHM).
class TopMasteringRackEditor : public juce::AudioProcessorEditor
{
public:
    explicit TopMasteringRackEditor (TopMasteringRackProcessor&);
    ~TopMasteringRackEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void setScale (float s);
    float getScale() const { return scale; }
    void tickNow();                            // para las pruebas: actualiza medidores al instante
    static constexpr int W = 1240, H = 1206;   // tamano de diseno (escala 1.0)
private:
    TopMasteringRackProcessor& proc;
    std::unique_ptr<tmrui::RackLnF> lnf;
    std::unique_ptr<tmrui::RackView> view;
    float scale = 0.72f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopMasteringRackEditor)
};
