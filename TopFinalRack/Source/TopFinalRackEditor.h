#pragma once
#include "TopFinalRackProcessor.h"
#include <map>

// Interfaz de TOP FINAL RACK: rack de 19" con equipos de metal real (aluminio anodizado, cepillado, acero), tornillos,
// asas cromadas, perillas moleteadas y medidores con luz. Todo se calcula con el mini renderizador fisico
// (Render3D.h) al abrir la ventana y se guarda en la propia ventana: al cerrarla se libera todo (nada queda en
// memoria estatica, asi el DAW no se congela al quitar el plugin).
namespace tfrui
{
using APVTS = juce::AudioProcessorValueTreeState;

// imagenes de la ventana (se crean al abrir y se sueltan al cerrar)
struct Art
{
    std::vector<juce::Image> plates;                       // un frente por equipo
    std::map<int, juce::Image> knobs;                      // por tamano (radio del cuerpo) y acabado
    juce::Image leverL, leverR, pilotOn, pilotOff, keyUp, keyDown;
    void clear() { plates.clear(); knobs.clear(); leverL = leverR = pilotOn = pilotOff = keyUp = keyDown = {}; }
};

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>&) override;
    juce::Font getSliderPopupFont (juce::Slider&) override;
    int getSliderPopupPlacement (juce::Slider&) override { return juce::BubbleComponent::above; }
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
};

class Knob : public juce::Slider
{
public:
    Knob (APVTS&, const juce::String& id, Art&, int bodyR, int finish);
    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override;
    int bodyR, finish;
private:
    Art& art;
    std::unique_ptr<APVTS::SliderAttachment> att;
};

class Lever : public juce::ToggleButton
{
public:
    Lever (APVTS&, const juce::String& id, Art&);
    void paintButton (juce::Graphics&, bool, bool) override;
private:
    Art& art;
    std::unique_ptr<APVTS::ButtonAttachment> att;
};

class Key : public juce::Button
{
public:
    Key (Art&, juce::Colour led);
    void paintButton (juce::Graphics&, bool, bool) override;
    std::function<bool()> lit;
    std::unique_ptr<APVTS::ButtonAttachment> att;
private:
    Art& art; juce::Colour led;
};

class Pilot : public juce::Component
{
public:
    explicit Pilot (Art& a) : art (a) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
    bool on = true;
private:
    Art& art;
};

// medidor de aguja (la cara esta en el frente; aqui va la aguja y el vidrio)
class Needle : public juce::Component
{
public:
    explicit Needle (int k) : kind (k) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
    void setValue (float v) { if (std::abs (v - value) > 0.002f) { value = v; repaint(); } }
    int kind;                           // 0 = VU de cinta (nivel), 1 = reduccion de ganancia del compresor
    float value = 0;
};

class LedBar : public juce::Component
{
public:
    LedBar (int s, int r, int k) : segs (s), rows (r), kind (k) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
    void setValues (float a, float b) { if (std::abs (a - v[0]) > 0.01f || std::abs (b - v[1]) > 0.01f) { v[0] = a; v[1] = b; repaint(); } }
    int segs, rows, kind;              // kind 0 = nivel (dBFS), 1 = reduccion (dB), 2 = recorte (dB)
    float v[2] { 0, 0 };
};

class Lcd : public juce::Component
{
public:
    Lcd() { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
    float m = -150, st = -150, integ = -150, tp = -150, psr = 0, target = -9, gr = 0, match = 0, inInt = -150;
    bool matchOn = false;
    juce::String message; double messageUntil = 0;
};
} // namespace tfrui

class TopFinalRackEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopFinalRackEditor (TopFinalRackProcessor&);
    ~TopFinalRackEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    class Content : public juce::Component
    {
    public:
        explicit Content (TopFinalRackEditor& e) : ed (e) {}
        void paint (juce::Graphics&) override;
        TopFinalRackEditor& ed;
    };

private:
    void timerCallback() override;
    void buildArt();
    void applyScale (float s);

    TopFinalRackProcessor& proc;
    tfrui::Look look;
    tfrui::Art art;
    Content content { *this };
    juce::OwnedArray<tfrui::Knob> knobs;
    juce::OwnedArray<tfrui::Lever> levers;
    juce::OwnedArray<tfrui::Key> keys;
    juce::OwnedArray<tfrui::Pilot> pilots;
    std::vector<juce::String> pilotParams;
    std::unique_ptr<tfrui::Needle> compVu, tapeVuL, tapeVuR;
    std::unique_ptr<tfrui::LedBar> inBar, clipBar, grBar, outBar;
    std::unique_ptr<tfrui::Lcd> lcd;
    juce::ComboBox presetBox, sizeBox;
    std::unique_ptr<juce::TooltipWindow> tips;
    float scale = 0.72f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopFinalRackEditor)
};
