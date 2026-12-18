#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopMultibandaProcessor.h"
#include "UI/CacheEstatica.h"

// Top Multibanda (diseno propio AnalogHM): panel azul marino muy viejo (pintura desteñida, gastada alrededor de las
// perillas, saltada en las orillas, rayones, sucio y polvo) montado en un gabinete gris azulado, letras amarillas,
// perillas de baquelita, pantalla de bandas con los cruces que se arrastran, curva de la banda elegida, medidores de
// reduccion por segmentos amarillos (y el nivel de cada banda en azul) y medidor de salida estereo.
namespace tmbui
{
using APVTS = juce::AudioProcessorValueTreeState;

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>&) override;
};

// perilla de baquelita: kind 0 = chica (bandas), 1 = mediana (generales), 2 = selector (pasos)
class Knob : public juce::Slider
{
public:
    Knob (APVTS&, const juce::String& id, int kind, float startDeg, float endDeg);
    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    int kind;
private:
    std::unique_ptr<APVTS::SliderAttachment> att;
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
    bool arrowLeft = false, arrowRight = false;
private:
    bool held = false;
};

class Content : public juce::Component
{
public:
    explicit Content (TopMultibandaProcessor&);
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void tick();
    static constexpr int W = 1400, H = 700;
private:
    void presetMenu();
    void paintDisplay (juce::Graphics&);
    void paintTransfer (juce::Graphics&);
    void paintMeters (juce::Graphics&);
    void updateEnabled();
    int numBands() const;
    TopMultibandaProcessor& proc;
    juce::OwnedArray<Knob> bandKnobs;          // 4 bandas x 9 (8 perillas + circuito)
    Knob input, output, mix, ceiling, lookahead, stereo, bandsSel;
    juce::OwnedArray<Key> bandKeys;            // 4 bandas x 3 (EN, SOLO, MUDO)
    Key limiterKey, deltaKey, prevKey, nextKey;
    juce::Image plate;
    std::array<float, tmb::maxBands> grShow {}, lvShow {}, grPeak {};
    std::array<float, 2> outShow {}, outPeakHold {};
    float limLamp = 0;
    int dragX = -1, lastBits = -1, lastBands = -1;
    float lastSig = 0;
    double lastT = 0;
};
} // namespace tmbui

class TopMultibandaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
    ahm::CacheEstatica::Ventana ventanaAbierta;   // primero: al cerrar la ultima ventana vacia las imagenes static
public:
    explicit TopMultibandaEditor (TopMultibandaProcessor&);
    ~TopMultibandaEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1b1e1f)); }
    void tickNow() { for (int i = 0; i < 60; ++i) { juce::Thread::sleep (16); timerCallback(); } }
    static constexpr int W = tmbui::Content::W, H = tmbui::Content::H;
private:
    void timerCallback() override { content.tick(); }
    tmbui::Look look;
    tmbui::Content content;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopMultibandaEditor)
};
