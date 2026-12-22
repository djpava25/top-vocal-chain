#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <map>
#include "TopChoirProcessor.h"

// La ventana: una coral de verdad. Cada cantante es un polipo de coral organo que se abre cuando canta, en un arrecife de noche.
namespace tch
{
enum Icon
{
    IcPlay = 0,
    IcStop,
    IcLink,
    IcVoice,
    IcMenu,
    IcExport,
    IcDice,
    IcHome,
    IcGrip,
    IcIn,
    IcStereo
};

namespace col
{
const juce::Colour abyss (0xff020d15), water (0xff07304a), glass (0xff031a27), ink (0xfffff1dc), mist (0xffa9cdd2), coral (0xffff6148),
    amber (0xffffb84d), foam (0xff7ff5dc), night (0xff010709), wine (0xff3a0612);
}
juce::Colour colourOf (int part);
juce::String nameOf (const choir::Singer&);

// Imagenes y letras. Viven con la ventana: nada queda guardado al cerrar el plugin.
struct Art
{
    Art();
    // lamina de sprites: color y silueta juntos
    struct Sheet
    {
        int w = 0, h = 0;
        std::vector<juce::uint8> px;
    };
    juce::Image reef;
    Sheet polyps, tubes, urchin, shells;
    juce::Typeface::Ptr display, medium, bold;
    juce::Font title (float px) const { return juce::Font (juce::FontOptions (display).withPointHeight (px)); }
    juce::Font text (float px) const { return juce::Font (juce::FontOptions (medium).withPointHeight (px)); }
    juce::Font strong (float px) const { return juce::Font (juce::FontOptions (bold).withPointHeight (px)); }
    void icon (juce::Graphics&, Icon, juce::Rectangle<float>, juce::Colour, float thick = 1.8f) const;
    void knob (juce::Graphics&, juce::Rectangle<float>, double value01);
    void shell (juce::Graphics&, juce::Rectangle<float>, int style, float alpha);
    void abalone (juce::Graphics&, juce::Rectangle<int>);
    // un polipo: tipo 0 o 1, color de su parte, cuanto esta abierto (0..15) y tamano en pixeles reales
    const juce::Image& crown (int type, int part, int frame, int width, int fog, bool flip);
    const juce::Image& tube (int type, int width, int fog, bool front); // el labio de delante va aparte: tapa el pie del polipo
    void trim();                                                        // suelta lo que hace rato no se usa

    static constexpr int frames = 61, knobCell = 184, polypW = 234, polypH = 190, tubeW = 204, tubeH = 273, shellCell = 224;

private:
    juce::Image cut (const Sheet&, juce::Rectangle<int> from, int w, int h, float hue = 0, float fog = 0, int lip = 0, bool flip = false) const;
    std::map<std::array<int, 6>, juce::Image> crowns, tubeCuts, knobCuts, shellCuts;
    juce::Image pearl;
    std::array<juce::Path, IcStereo + 1> icons;
};

class Look : public juce::LookAndFeel_V4
{
public:
    explicit Look (Art&);
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int, int) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool, bool, bool, bool, bool, const juce::String&, const juce::String&,
                            const juce::Drawable*, const juce::Colour*) override;
    juce::Font getPopupMenuFont() override;
    void getIdealPopupMenuItemSize (const juce::String&, bool, int, int&, int&) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;

private:
    juce::TextLayout tip (const juce::String&, juce::Colour) const;
    Art& art;
};

class Btn : public juce::Button
{
public:
    enum Kind
    {
        Glass,
        Coral,
        Quiet
    };
    Btn (Art& a, const juce::String& name, Kind k, int icon = -1) : juce::Button (name), kind (k), ic (icon), art (a)
    {
        setWantsKeyboardFocus (false);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    void paintButton (juce::Graphics&, bool, bool) override;
    Kind kind;
    int ic;
    float size = 14.5f;
    Art& art;
};

// Perilla: caparazon de erizo de mar en aro de nacar
class Knob : public juce::Component,
             public juce::SettableTooltipClient,
             private juce::AudioProcessorValueTreeState::Listener,
             private juce::AsyncUpdater
{
public:
    Knob (Art&, TopChoirProcessor&, const char* id, const juce::String& name, bool bipolar, std::function<juce::String (float)> show);
    ~Knob() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override
    {
        over = true;
        repaint();
    }
    void mouseExit (const juce::MouseEvent&) override
    {
        over = false;
        repaint();
    }
    std::function<float()> home; // a donde vuelve con doble clic (lo del estilo)

private:
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { repaint(); }
    void put (float v);
    Art& art;
    TopChoirProcessor& proc;
    juce::String id, name;
    bool centre, over = false, held = false;
    float start = 0;
    std::function<juce::String (float)> show;
    juce::RangedAudioParameter& param;
};

// El arrecife y su gente
class Stage : public juce::Component, public juce::SettableTooltipClient
{
public:
    Stage (TopChoirProcessor&, Art&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void tick (float seconds);
    juce::Rectangle<int> crowd() const; // la zona donde esta la gente
    int count() const { return (int) people.size(); }
    juce::Point<float> placeOf (int i) const { return people[(size_t) i].at; }
    int women() const;
    bool dropping = false;
    int leftEdge = 236, rightEdge = 1062; // lo que tapan los paneles
    double lastPaintMs = 0;
    int paints = 0;

private:
    struct Body
    {
        choir::Singer who;
        juce::Point<float> at; // donde pisa
        float size = 1, depth = 9;
        float open = 0, seen = -1, rest = 0.4f, glow = 0, tired = 0;
        bool flip = false;
    };
    void arrange (bool force);
    juce::Point<float> where (float x, float z, float& depth) const;
    void unproject (juce::Point<float>, float& x, float& z) const;
    int hit (juce::Point<float>) const;
    void menu (int);
    void light (juce::Graphics&);
    TopChoirProcessor& proc;
    Art& art;
    std::vector<Body> people;
    std::vector<float> glowMap;
    std::vector<int> order;
    choir::Settings last;
    bool known = false;
    std::shared_ptr<const choir::Lead> leadSeen;
    int showSeen = -1;
    std::shared_ptr<const TopChoirProcessor::Show> show;
    juce::Image back;
    float backScale = 0, wave = 9, wait = 0, time = 0;
    float zoom = 1, offX = 0, offY = 0;
    int hover = -1, held = -1;
    bool moved = false, live = false;
    juce::Point<float> grab;
    int statusSeen = -1;
    bool dropSeen = false;
};

// La voz guia de un vistazo
class Strip : public juce::Component, public juce::SettableTooltipClient
{
public:
    Strip (TopChoirProcessor& p, Art& a) : proc (p), art (a) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void tick();

private:
    double sampleAt (float x) const;
    float xOf (double s) const;
    TopChoirProcessor& proc;
    Art& art;
    std::vector<float> peaks;
    juce::Image drawn[2]; // la onda, por cantar y ya cantada
    float drawnScale = 0;
    std::shared_ptr<const TopChoirProcessor::Voice> of;
    int width = 0;
    float head = -1, down = 0;
    double loopA = -2, loopB = -2;
    bool drew = false;
    int statusSeen = -1;
    float progressSeen = -1;
};

// Una voz del coro: se enciende, se le da volumen y se arrastra su audio
class PartRow : public juce::Component,
                public juce::SettableTooltipClient,
                private juce::AudioProcessorValueTreeState::Listener,
                private juce::AsyncUpdater
{
public:
    PartRow (TopChoirProcessor&, Art&, int part);
    ~PartRow() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent& e) override { mouseMove (e); }
    void mouseExit (const juce::MouseEvent&) override
    {
        zone = 0;
        repaint();
    }

private:
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { repaint(); }
    juce::Rectangle<float> bar() const, grip() const;
    int zoneAt (juce::Point<float>) const;
    TopChoirProcessor& proc;
    Art& art;
    int part, zone = 0, held = 0;
    bool dragging = false;
};

class StyleRow : public juce::Component, public juce::SettableTooltipClient
{
public:
    StyleRow (Art& a, int s) : style (s), art (a) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (contains (e.getPosition()) && pick) pick (style);
    }
    void mouseEnter (const juce::MouseEvent&) override
    {
        over = true;
        repaint();
    }
    void mouseExit (const juce::MouseEvent&) override
    {
        over = false;
        repaint();
    }
    bool on = false, over = false;
    int style;
    std::function<void (int)> pick;
    Art& art;
};

// El coro terminado, listo para arrastrarlo al DAW
class Tile : public juce::Component, public juce::SettableTooltipClient
{
public:
    Tile (TopChoirProcessor& p, Art& a) : proc (p), art (a) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
    void tick();

private:
    TopChoirProcessor& proc;
    Art& art;
    bool hover = false, dragging = false;
    int seen = -1;
};
} // namespace tch

namespace tch
{
// panel de cristal: solo dibuja, no estorba al raton
struct Pane : public juce::Component
{
    Pane() { setInterceptsMouseClicks (false, false); }
    std::function<void (juce::Graphics&)> draw;
    void paint (juce::Graphics& g) override
    {
        if (draw) draw (g);
    }
};
} // namespace tch

class TopChoirEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit TopChoirEditor (TopChoirProcessor&);
    ~TopChoirEditor() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void fileDragEnter (const juce::StringArray&, int, int) override { stage.dropping = true; }
    void fileDragExit (const juce::StringArray&) override { stage.dropping = false; }
    void filesDropped (const juce::StringArray&, int, int) override;
    void tickNow (float seconds = 1.0f / 30) { step (seconds); }
    tch::Stage& getStage() { return stage; }
    static constexpr int topH = 60, consoleH = 168;

private:
    void timerCallback() override;
    void step (float seconds);
    void playStop();
    void exportMenu();
    void mainMenu();
    void saveTo (int what);
    void pickStyle (int);
    juce::Rectangle<int> consoleArea() const { return getLocalBounds().removeFromBottom (consoleH); }
    TopChoirProcessor& proc;
    tch::Art art;
    tch::Look look;
    tch::Stage stage;
    tch::Pane header, left, right;
    tch::Strip strip;
    juce::TooltipWindow tips{ this, 600 };
    tch::Btn transfer, import, play, withSong, voiceB, exportB, menuB, dice, home;
    juce::ComboBox keyBox, scaleBox, hallBox, micBox;
    juce::OwnedArray<tch::PartRow> parts;
    juce::OwnedArray<tch::StyleRow> styles;
    juce::OwnedArray<tch::Knob> knobs;
    tch::Tile tile;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt, scaleAtt, hallAtt, micAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> voiceAtt;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> noteArea, lineArea;
    juce::String toast, line;
    float toastLeft = 0, busyFor = 0;
    int lastNotice = 0, lastStatus = -1, lastStyle = -1;
    juce::uint32 lastTick = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopChoirEditor)
};
