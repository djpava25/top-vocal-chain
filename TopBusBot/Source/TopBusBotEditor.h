#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopBusBotProcessor.h"
#include "UI/CacheEstatica.h"

// Top Bus Bot (robot propio de AnalogHM): un robot viejo verde militar de pie. Su cabeza es una pantalla: dos ojos cian que se
// entrecierran cuando el compresor trabaja duro y la aguja de reduccion cuelga de la "nariz" y recorre una escala con
// forma de sonrisa. La antena se prende con la compresion. En el pecho estan los controles: UMBRAL, GANANCIA, ATAQUE,
// SOLTADO, RELACION y FILTRO; en el centro MEZCLA, el boton EN LINEA (el corazon) y la palanca de VCA.
// Todo se dibuja con el renderizador 3D por pixel.
namespace tbot
{
using APVTS = juce::AudioProcessorValueTreeState;

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>&) override;
};

// perilla: kind 3 = mediana (controles principales), 1 = chica (MEZCLA)
class Knob : public juce::Slider
{
public:
    Knob (APVTS&, const juce::String& id, int kind, float startDeg, float endDeg);
    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    float angleRad() const;
    int kind;
private:
    std::unique_ptr<APVTS::SliderAttachment> att;
};

class Toggle : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    std::function<void()> onClick;
    std::function<bool()> isRight;
};

class Key : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { held = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { held = false; repaint(); if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    std::function<void()> onClick;
    bool left = true;
private:
    bool held = false;
};

// boton EN LINEA (el corazon del robot)
class Heart : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { held = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { held = false; repaint(); if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    bool hitTest (int x, int y) override;
    std::function<void()> onClick;
    std::function<bool()> isOn;
private:
    bool held = false;
};

class Content : public juce::Component
{
public:
    explicit Content (TopBusBotProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void tick();
    void animate();
    static constexpr int W = 620, H = 940;
private:
    void presetMenu();
    TopBusBotProcessor& proc;
    Knob thr, makeup, attack, release, ratio, hpf, mix;
    Toggle vca;
    Key prevKey, nextKey;
    Heart heart;
    juce::Image plate, glass;
    std::unique_ptr<juce::VBlankAttachment> vblank;
    float needle = 0.0f, needleVel = 0, tgtSm = 0.0f, lids = 0.0f, bulb = 0.0f, awake = 1.0f, blink = 0.0f;
    double nextBlink = 0, lastT = 0;
    int lastBits = -1;
};
} // namespace tbot

class TopBusBotEditor : public juce::AudioProcessorEditor, private juce::Timer
{
    ahm::CacheEstatica::Ventana ventanaAbierta;   // primero: al cerrar la ultima ventana vacia las imagenes static
public:
    explicit TopBusBotEditor (TopBusBotProcessor&);
    ~TopBusBotEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0c0f12)); }
    void tickNow() { for (int i = 0; i < 90; ++i) { juce::Thread::sleep (16); timerCallback(); } }
    static constexpr int W = tbot::Content::W, H = tbot::Content::H;
    tbot::Content& getContent() { return content; }
private:
    void timerCallback() override { content.tick(); }
    tbot::Look look;
    tbot::Content content;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopBusBotEditor)
};
