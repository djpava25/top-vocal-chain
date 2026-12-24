// TOP QUASAR: ventana. Distribucion propia de AnalogHM:
//   arriba el visor de la etapa elegida, en medio la fila de 8 etapas con una perilla rapida cada una,
//   abajo el cajon con todos los controles de la etapa elegida.
#pragma once
#include <juce_dsp/juce_dsp.h>
#include "QuasarLook.h"
#include "QuasarProcessor.h"

namespace qz
{
constexpr int uiW = 1200, uiH = 760;

// perilla con nombre arriba y valor abajo
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const char* id, const juce::String& name, const juce::String& unit, juce::Colour accent);
    void resized() override;
    juce::Slider slider;
private:
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// lista con nombre arriba
class Pick : public juce::Component
{
public:
    Pick (juce::AudioProcessorValueTreeState&, const char* id, const juce::String& name);
    void resized() override;
    juce::ComboBox box;
private:
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

// boton que se queda encendido
class Switch : public juce::TextButton
{
public:
    Switch (juce::AudioProcessorValueTreeState&, const char* id, const juce::String& name, juce::Colour accent, bool led = false);
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

// una etapa de la fila central
class StageCard : public juce::Component
{
public:
    StageCard (Processor&, int index, const char* powerId, const char* macroId, const juce::String& macroName, const juce::String& unit);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    bool selected = false;
    float activity = 0.0f;
    std::function<void (int)> onSelect;
    Switch power;
    Knob macro;
private:
    const int index;
};

// pantalla central
class Visor : public juce::Component
{
public:
    explicit Visor (Processor&);
    void paint (juce::Graphics&) override;
    void tick();
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    int stage = 0;
private:
    void paintTune (juce::Graphics&);
    void paintHarmony (juce::Graphics&);
    void paintPreamp (juce::Graphics&);
    void paintEq (juce::Graphics&);
    void paintControl (juce::Graphics&);
    void paintAir (juce::Graphics&);
    void paintSpace (juce::Graphics&);
    void paintFx (juce::Graphics&);
    void updatePreampCurve();
    void drawSpectrum (juce::Graphics&, juce::Rectangle<float>, float f0, float f1, juce::Colour);

    juce::Rectangle<float> keyRect (int k) const;
    juce::Rectangle<float> eqArea() const;
    juce::Point<float> eqPoint (int i) const;
    float eqX (double f) const;
    double eqF (float x) const;
    float eqY (double db) const;

    Processor& proc;
    juce::dsp::FFT fft { 11 };
    static constexpr int fftSize = 2048, bins = 220;
    std::array<float, 2 * fftSize> fftData {};
    std::array<float, bins> spec {};
    std::array<float, 260> grHist {};
    int grPos = 0;
    float centreNote = 60.0f;
    int dragPoint = -1;
    double preKey = -1.0;
    std::array<juce::Point<float>, 240> preCurve {};
    std::array<float, 8> preHarm {};
    juce::Image stars;
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    void selectStage (int);
    void refresh() { timerCallback(); }     // para la captura de la prueba

private:
    struct Panel : public juce::Component
    {
        std::function<void (juce::Graphics&)> painter;
        void paint (juce::Graphics& g) override { if (painter) painter (g); }
    };
    void timerCallback() override;
    void paintPanel (juce::Graphics&);
    void buildBackground();
    void buildHeader();
    void buildDrawer();
    void fillPresetBox();
    void place (int stage, juce::Component&, int x, int y, int w, int h);

    Processor& proc;
    Look look;
    Panel panel;
    juce::Image background;

    juce::ComboBox presetBox, comboBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "Guardar" }, loadBtn { "Abrir" }, aBtn { "A" }, bBtn { "B" };
    std::unique_ptr<Switch> directBtn, bypassBtn, safetyBtn;
    std::unique_ptr<juce::FileChooser> chooser;

    std::unique_ptr<Knob> inKnob, outKnob, mixKnob;
    std::unique_ptr<Visor> visor;
    std::array<std::unique_ptr<StageCard>, 8> cards;
    std::vector<std::pair<int, std::unique_ptr<juce::Component>>> drawer;
    float inMeter = 0.0f, outMeter = 0.0f;
    int current = -1, lastPreset = -2;
};
} // namespace qz
