#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopTallerProcessor.h"
#include "UI/CacheEstatica.h"

// Top Taller (diseno propio AnalogHM): frente de chasis pintado verde petroleo martillado con placa de laton grabada,
// ventana redonda que deja ver la valvula encendida, DRIVE de 10 pasos, BIAS, EQ PESO / FOCO, medidor redondo de
// reduccion, compresor (UMBRAL, RELACION, ATAQUE, SOLTADO, GANANCIA) y bandeja con presets, ENTRADA, SALIDA y MEZCLA.
// Con "ABRIR TAPA" (o tocando la ventana) se ve la placa por dentro y se cambian las piezas con un clic:
// valvula, transformador, transistor, resistencias y el NIVEL DE OPERACION. Todo se dibuja con el renderizador 3D por pixel.
namespace ttal
{
using APVTS = juce::AudioProcessorValueTreeState;

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>&) override;
};

// perilla: kind 0 = grande, 1 = chica, 2 = bandeja, 3 = mediana
class Knob : public juce::Slider
{
public:
    Knob (APVTS&, const juce::String& id, int kind);
    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    float angleRad() const;
    int kind;
private:
    std::unique_ptr<APVTS::SliderAttachment> att;
};

// palanca de bate (izquierda / derecha)
class Toggle : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    std::function<void()> onClick;
    std::function<bool()> isRight;
};

// tecla cuadrada (flechas de preset y ABRIR / CERRAR TAPA)
class Key : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { held = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { held = false; repaint(); if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    std::function<void()> onClick;
    std::function<juce::String()> text;    // si no hay texto dibuja una flecha
    bool left = true;
private:
    bool held = false;
};

// pieza de la placa (zona que se toca para ponerla)
class Part : public juce::Component, public juce::SettableTooltipClient
{
public:
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; if (onHover) onHover(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; if (onHover) onHover(); }
    std::function<void()> onClick, onHover;
    bool hover = false;
};

class Content : public juce::Component
{
public:
    explicit Content (TopTallerProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void tick();
    void animate();
    void setInside (bool inside);
    bool isInside() const { return inside; }
    static constexpr int W = 1400, H = 420;
private:
    void presetMenu();
    void paintFront (juce::Graphics&);
    void paintInside (juce::Graphics&);
    TopTallerProcessor& proc;
    Knob drive, bias, weight, focus, thr, ratio, makeup, attack, release, input, output, mix, opLevel;
    Toggle weightHz, focusHz, compSw, autoSw;
    Key prevKey, nextKey, viewKey;
    std::array<Part, 12> parts;      // 3 valvulas, 3 trafos, 3 transistores, 3 resistencias
    juce::Image front, insideImg, meterGlass, portGlass;
    std::unique_ptr<juce::VBlankAttachment> vblank;
    bool inside = false;
    float fade = 0.0f;               // 0 = frente, 1 = por dentro (fundido corto al cambiar)
    float needle = 1.0f, needleVel = 0, tgtSm = 1.0f, glow = 0.3f, compLamp = 1.0f;
    int lastBits = -1;
    double lastT = 0;
};
} // namespace ttal

class TopTallerEditor : public juce::AudioProcessorEditor, private juce::Timer
{
    ahm::CacheEstatica::Ventana ventanaAbierta;   // primero: al cerrar la ultima ventana vacia las imagenes static
public:
    explicit TopTallerEditor (TopTallerProcessor&);
    ~TopTallerEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0b0c0c)); }
    void tickNow() { for (int i = 0; i < 90; ++i) { juce::Thread::sleep (16); timerCallback(); } }
    static constexpr int W = ttal::Content::W, H = ttal::Content::H;
    ttal::Content& getContent() { return content; }
private:
    void timerCallback() override { content.tick(); }
    ttal::Look look;
    ttal::Content content;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTallerEditor)
};
