#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <set>
#include "TopNoteEditorProcessor.h"
#include "Feather.h"

namespace tne
{
enum Tool
{
    Main = 0,
    Modulation,
    Drift,
    Glide,
    Formant,
    Amplitude,
    Air,
    Separate,
    NumTools
};
enum Icon
{
    IcMove = 0,
    IcVibrato,
    IcDrift,
    IcGlide,
    IcTimbre,
    IcVolume,
    IcAir,
    IcCut,
    IcUndo,
    IcRedo,
    IcPlay,
    IcStop,
    IcLoop,
    IcFit,
    IcMenu,
    IcDrag,
    IcLink
};

namespace col
{
const juce::Colour jungle (0xff05201c), deep (0xff031512), malachite (0xff0c3a2f), ink (0xfff4eee2), sage (0xffa7c6ba), gold (0xffe9b44c),
    rose (0xffff4f86), larimar (0xff46c6de), ebony (0xff10201c);
}

// Imagenes y letras de la ventana. Viven con ella: nada queda guardado al cerrar el plugin.
struct Art
{
    Art();
    juce::Image jungle, stone, pearl, knobs, knobMask, crest;
    juce::Typeface::Ptr display, medium, bold;
    juce::Font title (float px) const { return juce::Font (juce::FontOptions (display).withPointHeight (px)); }
    juce::Font text (float px) const { return juce::Font (juce::FontOptions (medium).withPointHeight (px)); }
    juce::Font strong (float px) const { return juce::Font (juce::FontOptions (bold).withPointHeight (px)); }
    void icon (juce::Graphics&, Icon, juce::Rectangle<float>, juce::Colour, float thick = 1.8f) const;
    void panel (juce::Graphics&, juce::Rectangle<int>, int offset, float shade) const; // piedra pulida
    void knob (juce::Graphics&, juce::Rectangle<float>, double value01);
    static constexpr int frames = 61, cell = 168, perRow = 8;

private:
    struct KnobSet
    {
        int size = 0;
        std::array<juce::Image, frames> f;
    };
    std::array<KnobSet, 3> sets;
    int nextSet = 0;
    std::array<juce::Path, IcLink + 1> icons;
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
    void drawCallOutBoxBackground (juce::CallOutBox&, juce::Graphics&, const juce::Path&, juce::Image&) override;
    int getCallOutBoxBorderSize (const juce::CallOutBox&) override { return 16; }
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int, int, int, int, bool, int, int, bool, bool) override;

private:
    juce::TextLayout tip (const juce::String&, juce::Colour) const;
    Art& art;
};

class Btn : public juce::Button
{
public:
    enum Kind
    {
        Quiet,
        Plain,
        Rose,
        Gold,
        Rail
    };
    Btn (Art& a, const juce::String& text, Kind k, int icon = -1) : juce::Button (text), art (a), kind (k), ic (icon)
    {
        setWantsKeyboardFocus (false);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    void paintButton (juce::Graphics&, bool, bool) override;
    Kind kind;
    int ic;
    Art& art;
};

// Perilla de larimar. Los valores los pone la ventana segun lo que este seleccionado.
class Knob : public juce::Component, public juce::SettableTooltipClient
{
public:
    Knob (Art& a, const juce::String& n, double lo, double hi, double def, bool bipolar) :
        art (a), name (n), mn (lo), mx (hi), df (def), value (def), centre (bipolar)
    {
        setWantsKeyboardFocus (false);
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    }
    // 'word' se lee en lugar del numero ("varias", "a mano")
    void set (double v, bool on, const juce::String& word = {});
    double get() const { return value; }
    bool dragging() const { return held; }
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
    std::function<void()> begin, end;
    std::function<void (double)> change;
    std::function<juce::String (double)> show;

private:
    void put (double v);
    Art& art;
    juce::String name, word;
    double mn, mx, df, value, start = 0;
    bool centre, active = true, held = false, moved = false, over = false;
    juce::uint32 lastWheel = 0;
};

// Lienzo: cada nota cantada es una pluma
class NoteView : public juce::Component
{
public:
    NoteView (TopNoteEditorProcessor&, Art&);
    void paint (juce::Graphics&) override;
    void resized() override { stale (true); }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMagnify (const juce::MouseEvent&, float) override;
    bool keyPressed (const juce::KeyPress&) override;
    void fitAll();
    void fitStart();
    void zoom (float factor, float aroundX);
    void tick();
    void stale (bool ground = false);
    void toggleNames();
    std::vector<int> selection() const { return { sel.begin(), sel.end() }; }
    void selectAll();
    void clearSelection();
    int hoverNote() const { return hover; }
    double visibleFrom() const { return viewStart; }
    double visibleSeconds() const { return juce::jmax (0.01, (double) (getWidth() - keyW) / pxPerSec); }
    double totalSeconds() const;
    void setViewStart (double s);
    void nudge (int semis, int cents, double seconds);
    juce::String nameOf (float midi, bool cents) const;
    double lastPaintMs = 0;
    int paints = 0; // para las pruebas de rendimiento
    std::function<void()> onSelection, onView;
    Tool tool = Main;
    double cursor = 0.0;
    bool dropping = false;
    juce::String toast;
    juce::uint32 toastUntil = 0;
    static constexpr int keyW = 60, rulerH = 28;

private:
    enum DragMode
    {
        None,
        Move,
        EdgeL,
        EdgeR,
        Param,
        Band,
        Ruler,
        Pan
    };
    float xOf (double sample) const;
    double sampleOf (float x) const;
    float yOf (float midi) const;
    float midiOf (float y) const;
    int hit (juce::Point<float>, int& edge) const;
    int joint (juce::Point<float>) const;
    float widthOf (const ned::Note&) const;
    void curves();
    void ground (float sc);
    void feathers (float sc, int xa, int xb);
    void lines (juce::Graphics&, float xa, float xb);
    void overlay (juce::Graphics&);
    void card (juce::Graphics&);
    void split (int, double);
    void merge (int);
    void menu (int, juce::Point<float>);
    void changed (bool live);
    void choose (int, bool add);
    void setCursorFor (juce::Point<float>);
    double magnet (double t0) const;
    void hear (int i);
    void validate();
    TopNoteEditorProcessor& proc;
    Art& art;
    double viewStart = 0.0;
    float pxPerSec = 110.0f, lane = 30.0f, top = 76.0f;
    std::set<int> sel;
    int hover = -1, hoverEdge = 0, hoverJoint = -1;
    juce::Point<float> mouse{ -1, -1 };
    juce::Image back, full, ready, fitted;
    float backScale = 0;
    bool dirtyGround = true, dirtyNotes = true;
    int drawnVersion = -1, drawnScale = -1, drawnBeat = -1, seenStatus = -1;
    float lastHead = -1;
    std::vector<std::vector<float>> pitch;
    int pitchVersion = -1;
    std::vector<float> loud;
    std::shared_ptr<const ned::Curve> loudOf;
    DragMode drag = None;
    int axis = 0, primary = -1;
    bool editing = false;
    std::vector<ned::Note> base, baseShown;
    juce::Rectangle<float> band;
    double panView = 0;
    float panTop = 0, lastTarget = -1000;
    juce::uint32 lastSent = 0;
    std::set<int> bandBase;
};

// Toda la toma de un vistazo
class Overview : public juce::Component
{
public:
    Overview (TopNoteEditorProcessor& p, NoteView& v, Art& a) : proc (p), view (v), art (a)
    {
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        setWantsKeyboardFocus (false);
    }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override;
    void tick();
    void resized() override { version = -2; }

private:
    TopNoteEditorProcessor& proc;
    NoteView& view;
    Art& art;
    juce::Image map;
    int version = -2, lastStatus = -1;
    double grab = 0, lastPos = -1, lastFrom = -1, lastVis = -1;
};

class DragTile : public juce::Component, public juce::SettableTooltipClient
{
public:
    DragTile (TopNoteEditorProcessor& p, Art& a) : proc (p), art (a)
    {
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        setWantsKeyboardFocus (false);
    }
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override
    {
        hover = true;
        repaint();
    }
    void mouseExit (const juce::MouseEvent&) override
    {
        hover = false;
        repaint();
    }

private:
    TopNoteEditorProcessor& proc;
    Art& art;
    bool hover = false, dragging = false;
};
} // namespace tne

class TopNoteEditorEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit TopNoteEditorEditor (TopNoteEditorProcessor&);
    ~TopNoteEditorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress& k) override { return view.keyPressed (k); }
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void fileDragEnter (const juce::StringArray&, int, int) override
    {
        view.dropping = true;
        view.repaint();
    }
    void fileDragExit (const juce::StringArray&) override
    {
        view.dropping = false;
        view.repaint();
    }
    void filesDropped (const juce::StringArray&, int, int) override;
    void tickNow() { timerCallback(); }
    tne::NoteView& getView() { return view; }
    void setTool (int);
    void openRhythm (juce::Component* anchor);
    juce::Component* rhythmPanel();
    static constexpr int topH = 62, railW = 68, mapH = 40, panelH = 146;

private:
    void timerCallback() override;
    void refreshKnobs();
    void exportMenu();
    void mainMenu();
    void save (bool midi);
    void styles (int);
    template <typename Get> void read (tne::Knob&, Get, bool relative = false);
    TopNoteEditorProcessor& proc;
    tne::Art art;
    tne::Look look;
    tne::NoteView view;
    tne::Overview map;
    juce::TooltipWindow tips{ this, 600 };
    tne::Btn transfer, import, play, loop, ab, undoB, redoB, rhythm, exportB, menuB, fit;
    juce::ComboBox keyBox, scaleBox;
    juce::OwnedArray<tne::Btn> tools, style;
    tne::Knob kTune, kDrift, kVib, kGlide, kForm, kVol, kAir, kEven;
    tne::DragTile tile;
    std::vector<ned::Note> knobBase;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt, scaleAtt;
    std::unique_ptr<juce::FileChooser> chooser;
    int lastVersion = -1, lastStatus = -1, lastNotice = 0, lastScale = -1;
    juce::Rectangle<int> infoArea;
    juce::String infoTitle, infoLine;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopNoteEditorEditor)
};
