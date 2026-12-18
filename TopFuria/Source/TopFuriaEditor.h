#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopFuriaProcessor.h"
#include "UI/CacheEstatica.h"

// Top Furia: frente rojo anodizado de 2 unidades de rack (diseno propio AnalogHM): bloque de marca con palanca de
// encendido y piloto, ENTRADA grande, ATAQUE y SOLTADO chicos, medidor de aguja de reduccion retroiluminado con
// dos luces de distorsion, selector giratorio de RELACION y SALIDA grande. Abajo una bandeja oscura con presets,
// palancas del DETECTOR (HP, BANDA, LINK), del AUDIO (HP), selector de COLOR, palanca BRUTO y MEZCLA.
// Todo se dibuja con el renderizador 3D por pixel.
namespace tfur
{
using APVTS = juce::AudioProcessorValueTreeState;

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>&) override;
};

// perilla: kind 0 = grande (ENTRADA/SALIDA), 1 = chica (ATAQUE/SOLTADO), 2 = bandeja, 3 = selector de RELACION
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

// palanca de bate (izquierda = apagado, derecha = encendido)
class Toggle : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    std::function<void()> onClick;
    std::function<bool()> isRight;
};

// flechas de preset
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

class Content : public juce::Component
{
public:
    explicit Content (TopFuriaProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void tick();
    void animate();
    static constexpr int W = 1400, H = 360;
private:
    void presetMenu();
    TopFuriaProcessor& proc;
    Knob input, attack, release, ratio, output, color, mix;
    Toggle powerSw, detHpSw, detBandSw, linkSw, audioHpSw, brutoSw;
    Key prevKey, nextKey;
    juce::Image plate, cover, glass;
    std::unique_ptr<juce::VBlankAttachment> vblank;
    float needle = 1.0f, needleVel = 0, tgtSm = 1.0f, lamp = 1.0f, led1 = 0, led3 = 0;
    int lastBits = -1;
    double lastT = 0;
};
} // namespace tfur

class TopFuriaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
    ahm::CacheEstatica::Ventana ventanaAbierta;   // primero: al cerrar la ultima ventana vacia las imagenes static
public:
    explicit TopFuriaEditor (TopFuriaProcessor&);
    ~TopFuriaEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0b0b0c)); }
    void tickNow() { for (int i = 0; i < 90; ++i) { juce::Thread::sleep (16); timerCallback(); } }
    static constexpr int W = tfur::Content::W, H = tfur::Content::H;
    tfur::Content& getContent() { return content; }
private:
    void timerCallback() override { content.tick(); }
    tfur::Look look;
    tfur::Content content;
    TopFuriaProcessor& proc;
    bool ready = false;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopFuriaEditor)
};
