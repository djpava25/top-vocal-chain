#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "TopVoxPrimeProcessor.h"
#include "UI/CacheEstatica.h"

// Top Vox Prime (diseno propio AnalogHM): frente de aluminio cepillado gris con laterales de nogal, letras grabadas,
// pantalla de vidrio con analizador, curva de EQ (paso alto y caja se arrastran) y guia de equilibrio (eses contra
// presencia), medidor de aguja con fuente elegible, columnas de salida, y los 8 modulos de la cadena en orden.
namespace tvpui
{
using APVTS = juce::AudioProcessorValueTreeState;

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>&) override;
};

// perilla negra moleteada con tapa de aluminio torneado: kind 0 chica, 1 mediana, 2 grande, 3 selector
class Knob : public juce::Slider
{
public:
    Knob (APVTS&, const juce::String& id, int kind);
    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    int kind;
    juce::String id;
private:
    std::unique_ptr<APVTS::SliderAttachment> att;
};

// fader de la grafica: ranura grabada y tapa negra con raya
class Fader : public juce::Slider
{
public:
    Fader (APVTS&, const juce::String& id);
    void paint (juce::Graphics&) override;
private:
    std::unique_ptr<APVTS::SliderAttachment> att;
};

// palanca de dos posiciones (parametro de dos opciones)
class Lever : public juce::Component, public juce::SettableTooltipClient
{
public:
    Lever (APVTS&, const juce::String& id);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    APVTS& st;
    juce::String id;
};

class Key : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { held = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { held = false; repaint(); if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    std::function<void()> onClick;
    std::function<bool()> isOn;
    juce::String text;
    bool arrowLeft = false, arrowRight = false, lamp = false;
private:
    bool held = false;
};

class Content : public juce::Component
{
public:
    explicit Content (TopVoxPrimeProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void tick();
    static constexpr int W = 1560, H = 880;
private:
    void presetMenu();
    void analyse();
    void paintDisplay (juce::Graphics&);
    void paintVu (juce::Graphics&);
    void paintMeters (juce::Graphics&);
    TopVoxPrimeProcessor& proc;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<Fader> faders;
    Lever charLever, modeLever;
    juce::OwnedArray<Key> moduleKeys, srcKeys;
    Key phaseKey, listenKey, limKey, prevKey, nextKey, keyA, keyB, copyKey;
    juce::Image plate;
    // analizador
    juce::dsp::FFT fft { 12 };
    std::vector<float> fftBuf, window;
    static constexpr int numBars = 64;
    std::array<float, numBars> bars {}, barPeak {};
    float presLv = -90, esesLv = -90;
    // medidores
    int vuSrc = 0;
    float vuPos = 0, vuVel = 0, inShow = 0, dsShow = 0, cellGlow = 0, limLamp = 0;
    std::array<float, 2> outShow {}, outPk {};
    int drag = -1;
    float lastSig = 0;
    double lastT = 0;
};
} // namespace tvpui

class TopVoxPrimeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
    ahm::CacheEstatica::Ventana ventanaAbierta;   // primero: al cerrar la ultima ventana vacia las imagenes static
public:
    explicit TopVoxPrimeEditor (TopVoxPrimeProcessor&);
    ~TopVoxPrimeEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1a1a1a)); }
    void tickNow() { for (int i = 0; i < 60; ++i) { juce::Thread::sleep (16); timerCallback(); } }
    static constexpr int W = tvpui::Content::W, H = tvpui::Content::H;
private:
    void timerCallback() override { content.tick(); }
    tvpui::Look look;
    tvpui::Content content;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopVoxPrimeEditor)
};
