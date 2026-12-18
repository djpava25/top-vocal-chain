#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "TopMixCheckProcessor.h"
#include "UI/CacheEstatica.h"

// Top Mix Check (diseno propio AnalogHM): frente de aluminio cepillado con laterales de nogal y pantallas de vidrio.
// Vistas: MINIMA (una franja), ESTANDAR (sonoridad, picos, estereo, balance tonal y avisos) y PRECISION (+ espectro con
// promedio y referencia). Espanol / ingles.
namespace tmcui
{
class Look : public juce::LookAndFeel_V4
{
public:
    Look();
};

// tecla: fisica (en el aluminio) o de vidrio (dentro de las pantallas)
class Key : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { held = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { held = false; repaint(); if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    std::function<void()> onClick;
    std::function<bool()> isOn;
    std::function<juce::String()> label;
    bool glass = false, arrowLeft = false, arrowRight = false, gear = false;
private:
    bool held = false;
};

// caja de valor: se arrastra hacia arriba/abajo, rueda, clic = lista de valores, doble clic = valor de fabrica
class DragBox : public juce::Component, public juce::SettableTooltipClient
{
public:
    DragBox (juce::AudioProcessorValueTreeState&, const juce::String& id, std::function<juce::String (float)> fmt, std::vector<float> menu);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    void setV (float v);
    juce::AudioProcessorValueTreeState& st;
    juce::String id;
    std::function<juce::String (float)> fmt;
    std::vector<float> menu;
    float startV = 0; bool dragged = false;
};

class Content : public juce::Component
{
public:
    explicit Content (TopMixCheckProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void tick();
    void applyView();
    static constexpr int W = 1500;
    static int heightFor (int view) { return view == 0 ? 190 : view == 1 ? 500 : 892; }
    std::function<void()> onViewChanged;
private:
    juce::String tr (const char* es, const char* en) const;
    void analyse();
    void paintHeader (juce::Graphics&);
    void paintLoud (juce::Graphics&);
    void paintPeaks (juce::Graphics&);
    void paintStereo (juce::Graphics&);
    void paintTonal (juce::Graphics&);
    void paintWarnings (juce::Graphics&);
    void paintSpectrum (juce::Graphics&);
    void paintMinimal (juce::Graphics&);
    void showHistory();
    void showAdvice();
    void showGear();
    juce::String eventText (const tmc::Event&) const;
    int worstBand (float& dev) const;
    TopMixCheckProcessor& proc;
    Key prevKey, nextKey, esKey, enKey, gearKey, resetKey, adviceKey, captureKey, histKey, dismissKey, lrKey, msKey;
    juce::OwnedArray<Key> viewKeys;
    DragBox targetBox, tolBox, tpBox;
    std::array<juce::Image, 3> plates;
    juce::Image scaledPlate;
    int scaledFor = -1;
    // analisis de la pantalla
    juce::dsp::FFT fft { 13 };
    std::vector<float> bufL, bufR, win;
    static constexpr int specBands = 60;
    std::array<float, specBands> specNow {}, specSide {}, specAvg {};
    std::array<double, specBands> avgSum {}, capSum {};
    double avgN = 0, capN = 0;
    bool wasCapturing = false;
    float lastMeasured = 0;
    std::vector<juce::Point<float>> dots;
    float peakShow[2] { -100, -100 };
    juce::Point<float> hover { -1, -1 };
    float lastSig = 0;
    double lastT = 0;
};
} // namespace tmcui

class TopMixCheckEditor : public juce::AudioProcessorEditor, private juce::Timer
{
    ahm::CacheEstatica::Ventana ventanaAbierta;   // primero: al cerrar la ultima ventana vacia las imagenes static
public:
    explicit TopMixCheckEditor (TopMixCheckProcessor&);
    ~TopMixCheckEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1a1a1a)); }
    void tickNow() { for (int i = 0; i < 60; ++i) { juce::Thread::sleep (16); timerCallback(); } }
    void setNativeScale() { scale = 1.0f; applySize(); }
    static constexpr int W = tmcui::Content::W;
private:
    void applySize();
    void timerCallback() override { content.tick(); }
    TopMixCheckProcessor& proc;
    tmcui::Look look;
    tmcui::Content content;
    juce::TooltipWindow tips { this, 600 };
    float scale = 0.82f;
    bool sizing = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopMixCheckEditor)
};
