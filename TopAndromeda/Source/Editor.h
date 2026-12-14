#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "Processor.h"

namespace andro
{
// Colores de Top Andromeda (espacio profundo)
namespace col
{
    const juce::Colour bg { 0xff050716 }, panel { 0xff0c1030 }, panel2 { 0xff141a40 }, line { 0xff283066 },
                       text { 0xffeef0ff }, muted { 0xff8a90bc }, violet { 0xff8b6bff }, cyan { 0xff3fe0ff },
                       pink { 0xffff5fd2 }, gold { 0xffffcf5c }, green { 0xff4cf0a0 };
}

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (14.0f)); }
    juce::Font getTextButtonFont (juce::TextButton& b, int) override
    { return juce::Font (juce::FontOptions (b.getProperties().contains ("small") ? 11.0f : 13.0f, juce::Font::bold)); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
};

// Perilla "planeta": la orbita muestra el valor
class PlanetKnob : public juce::Component
{
public:
    PlanetKnob (Processor&, const juce::String& paramId, const juce::String& title, juce::Colour, bool big = false);
    void bind (const juce::String& paramId);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider;
private:
    Processor& proc;
    juce::String id, title;
    bool big;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// Botones en fila para un parametro de opciones
class Seg : public juce::Component
{
public:
    Seg (Processor&, const juce::String& paramId, juce::Colour, juce::StringArray labels = {});
    void resized() override;
private:
    void refresh();
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> att;
    int current = 0;
};

// Barra horizontal con nombre y valor
class HSlider : public juce::Component
{
public:
    HSlider (Processor&, const juce::String& paramId, const juce::String& title, juce::Colour);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider;
private:
    juce::String title;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// Interruptor con una estrella que se enciende
class StarToggle : public juce::ToggleButton
{
public:
    StarToggle (Processor&, const juce::String& paramId, const juce::String& label, juce::Colour);
    void paintButton (juce::Graphics&, bool, bool) override;
private:
    juce::Colour colour;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

class LevelMeter : public juce::Component
{
public:
    explicit LevelMeter (const juce::String& t) : title (t) {}
    void setLevel (float db);
    void paint (juce::Graphics&) override;
private:
    juce::String title;
    float level = -100.0f, peak = -100.0f; int hold = 0;
};

// Galaxia del asistente: los brazos se llenan mientras escucha
class GalaxyDial : public juce::Component
{
public:
    std::function<void()> onClick;
    void set (int state, float progress, float t) { st = state; prog = progress; time = t; repaint(); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override { if (onClick) onClick(); }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { hover = false; repaint(); }
private:
    int st = 0; float prog = 0.0f, time = 0.0f; bool hover = false;
};

// Grafica del EQ sobre una nebulosa, con analizador
class EqGraph : public juce::Component
{
public:
    explicit EqGraph (Processor& p);
    std::function<void (int)> onSelect;
    int selected = 0;
    void update();
    void paint (juce::Graphics&) override;
    void resized() override { lastKey.clear(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    float xForFreq (double f) const;
    double freqForX (float x) const;
    float yForDb (float db) const;
    float dbForY (float y) const;
    juce::Point<float> nodePos (int band) const;
    int bandAt (juce::Point<float>) const;
    void gesture (int band, bool begin);
    void rebuildCurve();
    Processor& proc;
    juce::dsp::FFT fft { 12 };
    std::vector<float> fftData, window, smooth, buf;
    std::vector<float> lastKey;
    juce::Path curve;
    int dragBand = -1;
};

// Teclado de una octava para elegir las notas del afinador
class Keyboard : public juce::Component
{
public:
    explicit Keyboard (Processor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    juce::Rectangle<float> keyRect (int pc) const;
    static bool isBlack (int pc) { return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }
    Processor& proc;
};

// Nota detectada y cuanto se corrige
class NoteDisplay : public juce::Component
{
public:
    explicit NoteDisplay (Processor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    Processor& proc;
};

// Vumetro de reduccion de ganancia en forma de orbita
class OrbitVU : public juce::Component
{
public:
    void setGr (float db) { gr = db < gr ? db : gr + (db - gr) * 0.2f; repaint(); }
    void paint (juce::Graphics&) override;
private:
    float gr = 0.0f;
};

// Curva de la magia (saturacion) segun el tipo y la cantidad
class MagicCurve : public juce::Component
{
public:
    explicit MagicCurve (Processor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    Processor& proc;
};

// Curva del tono (4 bandas + perfil)
class ToneCurve : public juce::Component
{
public:
    explicit ToneCurve (Processor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    Processor& proc;
};

// Campo de nebulosa: arrastra la estrella (derecha = mas delay, arriba = mas reverb)
class NebulaPad : public juce::Component
{
public:
    explicit NebulaPad (Processor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    void setFrom (juce::Point<float>);
    Processor& proc;
    bool dragging = false;
};

//==============================================================================
// Toda la interfaz, a tamano fijo; el editor la escala
class MainPanel : public juce::Component, private juce::Timer
{
public:
    explicit MainPanel (Processor&);
    ~MainPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    void setView (int v);    // 0 Asistente, 1 Simple, 2 Avanzado
    void setTab (int t);     // 0 EQ, 1 Afinacion, 2 Dinamica, 3 Tono, 4 Espacio, 5 Magia
    void tick() { timerCallback(); }
    static constexpr int W = 1180, H = 720;

private:
    void timerCallback() override;
    void layoutSimple (juce::Rectangle<int>);
    void layoutAdvanced (juce::Rectangle<int>);
    void selectBand (int b);
    void refreshPresetBox();
    void savePresetDialog();
    void startOrStopListening();
    void updateAssistTexts();
    void syncTuneCombos();
    void stepPreset (int delta);
    juce::Rectangle<int> centreArea() const { return { 104, 112, W - 208, H - 112 - 14 }; }

    Processor& proc;
    Look look;
    juce::Image stars;
    int view = 0, tab = 0;
    float animTime = 0.0f;
    struct Card { juce::Rectangle<int> r; juce::String title; juce::Colour c; };
    std::vector<Card> cards;
    std::vector<juce::Component*> assistC, simpleC, advC, tabC[6];
    std::vector<float> lastTabKey;
    juce::String lastPresetName;

    // Cabecera
    juce::OwnedArray<juce::TextButton> viewBtns;
    juce::TextButton tuneChip;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> tuneAtt;
    Seg modeSeg;
    juce::TextButton powerBtn;
    juce::TextButton prevBtn { juce::String::fromUTF8 ("\xe2\x80\xb9") }, nextBtn { juce::String::fromUTF8 ("\xe2\x80\xba") },
                     saveBtn { "Guardar" }, aBtn { "A" }, bBtn { "B" }, undoBtn { "Deshacer" };
    juce::ComboBox presetBox;
    juce::Array<juce::File> userPresets;
    LevelMeter inMeter { "ENTRADA" }, outMeter { "SALIDA" };
    juce::Slider inSlider, outSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inAtt, outAtt;
    PlanetKnob mixKnob;

    // Asistente
    GalaxyDial dial;
    juce::TextButton origBtn { "Original" }, assistBtn { "Asistida" }, resetBtn { "Reiniciar" };
    juce::String assistLine;
    juce::StringArray resultChips;
    int lastAssistState = -1;
    bool assistFailed = false;

    // Simple
    StarToggle sCompOn, sMagicOn, sRevOn, sDlyOn;
    PlanetKnob sComp, sMagic, sRev, sDly;
    Seg charSeg, revSeg, dlySeg;
    HSlider charAmt, revLo, revHi, dlyLo, dlyHi;

    // Avanzado
    juce::OwnedArray<juce::TextButton> tabBtns;
    // EQ
    StarToggle eqOn;
    EqGraph eqGraph;
    juce::OwnedArray<juce::TextButton> bandBtns;
    juce::ComboBox typeBox;
    PlanetKnob eqFreq, eqGain, eqQ;
    juce::TextButton addBand { "+ Banda" }, delBand { "Quitar banda" }, matchBtn { "Igualar a mi voz" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> typeAtt;
    // Afinacion
    StarToggle tuneOn, formantBtn;
    juce::ComboBox keyBox, scaleBox;
    Keyboard keyboard;
    NoteDisplay noteDisplay;
    PlanetKnob tSpeed, tAmount, tTol;
    // Dinamica
    StarToggle dynOn;
    OrbitVU orbitVu;
    PlanetKnob dComp, dColor, dDeess, dFocus;
    Seg dynSeg;
    // Tono
    StarToggle toneOn;
    ToneCurve toneCurve;
    PlanetKnob tLow, tLowMid, tHiMid, tHigh;
    Seg profileSeg;
    // Espacio
    StarToggle revOn, dlyOn;
    NebulaPad nebula;
    PlanetKnob spRev, spTime, spDly, spFb;
    Seg revSeg2, dlySeg2;
    // Magia
    StarToggle magicOn;
    MagicCurve magicCurve;
    PlanetKnob mAmt;
    Seg charSeg2;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};

class Editor : public juce::AudioProcessorEditor
{
public:
    explicit Editor (Processor&);
    ~Editor() override = default;
    void resized() override;
    MainPanel& getPanel() { return panel; }
private:
    Processor& proc;
    MainPanel panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};
} // namespace andro
