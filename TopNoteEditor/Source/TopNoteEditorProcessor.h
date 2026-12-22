#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include "NoteEngine.h"

// TOP NOTE EDITOR 2 (AnalogHM): afinacion de voz nota por nota.
//  1) TRANSFERIR graba la pista mientras el DAW reproduce (queda anclada a la linea de tiempo), o se importa un archivo.
//     Transferir otra parte se suma a lo que ya habia: lo editado no se pierde.
//  2) La toma se separa en notas. Cada nota guarda lo que le pides; el audio original nunca se toca.
//  3) Al reproducir, el plugin suena con tus cambios en su sitio. Tambien exporta WAV y MIDI.
class TopNoteEditorProcessor : public juce::AudioProcessor, private juce::Thread, private juce::AsyncUpdater
{
public:
    TopNoteEditorProcessor();
    ~TopNoteEditorProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Note Editor"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;
    static juce::StringArray scaleNames();
    static const std::array<int, 12>& scaleMask (int scale);

    // ---- la toma y lo que se le pide (hilo de mensajes) ----
    struct Take
    {
        std::shared_ptr<const ned::Channels> audio;
        double rate = 44100.0, origin = 0.0;    // origin: muestra de la cancion (a 'rate') donde empieza
        std::vector<std::pair<int, int>> cover; // que partes tienen voz grabada
        juce::String name;
        int size() const { return audio != nullptr && ! audio->empty() ? (int) audio->front().size() : 0; }
    };
    struct Session
    {
        std::shared_ptr<const Take> take;
        std::shared_ptr<const ned::Curve> curve;
        std::vector<ned::Note> notes;
        float even = 0.0f;
    };

    enum Status
    {
        Empty = 0,
        Recording,
        Analysing,
        Ready
    };
    std::atomic<int> status{ Empty };
    std::atomic<float> progress{ 0.0f }, renderProgress{ 1.0f };
    std::atomic<bool> rendering{ false };

    void setTransfer (bool on);
    bool isTransferring() const { return armed.load(); }
    double recordedSeconds() const { return (double) recCount.load() / juce::jmax (1.0, hostRate.load()); }
    bool importFile (const juce::File&);
    void loadBuffer (std::vector<float> mono, double rate, juce::int64 originSample, const juce::String& name);
    void loadTake (ned::Channels audio, double rate, double origin, const juce::String& name);
    void reanalyse (int algorithm);
    int getAlgorithm() const { return algorithm; }
    bool hasSource() const { return session.take != nullptr && session.take->size() > 0; }
    int sourceLength() const { return session.take != nullptr ? session.take->size() : 0; }
    std::shared_ptr<const Take> getTake() const { return session.take; }
    std::shared_ptr<const ned::Curve> getCurve() const { return session.curve; }
    double getRate() const { return session.take != nullptr ? session.take->rate : hostRate.load(); }
    double getOrigin() const { return session.take != nullptr ? session.take->origin : 0.0; }
    juce::String getSourceName() const { return session.take != nullptr ? session.take->name : juce::String(); }
    juce::String notice; // aviso para la ventana (vacio = nada que decir)
    std::atomic<int> noticeCount{ 0 };
    bool waitUntilIdle (int timeoutMs); // para las pruebas

    std::vector<ned::Note>& notes() { return session.notes; }
    const std::vector<ned::Note>& notes() const { return session.notes; }
    const std::vector<ned::Note>& shown() const { return resolved; } // con la afinacion automatica y el volumen parejo ya aplicados
    float getEven() const { return session.even; }
    void setEven (float v)
    {
        session.even = v;
        notesChanged();
    }
    std::atomic<int> modelVersion{ 0 };
    void beginEdit();
    void dropEdit(); // la edicion no cambio nada: quita el paso de deshacer
    void notesChanged();
    void replaceNotes (std::vector<ned::Note>); // pone una lista nueva, en orden
    void refreshScale();                        // la escala cambio: las notas en automatico se recolocan
    void undo();
    void redo();
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }
    float snapPitch (float midi) const; // la nota de la escala mas cercana
    float offPitch (float midi) const;  // semitonos hasta esa nota (siempre positivo)
    ned::KeyGuess guess;                // tono que se detecto en la toma

    // ---- acciones sobre varias notas (vacio = toda la voz) ----
    std::vector<int> targetsOf (const std::vector<int>& selected, bool pitchedOnly = false) const;
    void tuneNotes (const std::vector<int>& sel, float tune, float drift, float vibrato, float glide);
    void quantize (const std::vector<int>& sel, double gridBeats, float amount);
    void restore (const std::vector<int>& sel);

    // ---- escuchar ----
    std::atomic<double> playPos{ -1.0 }; // en muestras de la toma
    std::atomic<bool> hostPlaying{ false }, previewing{ false }, original{ false };
    void startPreview (double fromSample, double untilSample = -1.0);
    void stopPreview() { wantStop.store (true); }
    void audition (double from, double to); // suena una vez cuando el cambio este listo
    std::atomic<double> loopFrom{ -1.0 }, loopTo{ -1.0 };
    std::atomic<double> bpm{ 120.0 };
    std::atomic<int> sigNum{ 4 };

    // ---- exportar ----
    bool alignToSong = true; // el WAV empieza en el compas 1 de la cancion
    bool exportWav (const juce::File&);
    juce::File exportWav();
    juce::File dragFile(); // archivo listo para arrastrar; se vuelve a crear solo si hubo cambios
    bool exportMidi (const juce::File&) const;
    static juce::File exportFolder();
    ned::Channels renderNow(); // toda la toma con los cambios (la que ya esta calculada si sirve)
    juce::File lastExport;

    // ---- gustos de la ventana ----
    int viewW = 1280, viewH = 800;
    bool solfege = false, hearMoves = true;
    int gridIndex = 0;

private:
    static constexpr int blockBits = 13, blockSize = 1 << blockBits;
    struct Block
    { std::array<std::vector<float>, 2> ch; };
    using BlockPtr = std::shared_ptr<const Block>;
    // lo que lee el hilo de audio: no se modifica nunca, se cambia entero por otro
    struct Tape
    {
        std::vector<BlockPtr> wet, dry;
        std::vector<std::pair<int, int>> cover;
        int length = 0;
        double start = 0.0, ratio = 1.0;
    };

    void run() override;
    void handleAsyncUpdate() override;
    void publish (const Take&, int from, int to, bool fresh);
    void sendTape (std::unique_ptr<Tape>);
    static void readTape (const std::vector<BlockPtr>&, int index, float& l, float& r) noexcept;
    float coverAt (const Tape&, int index) const noexcept;
    void finishTransfer();
    void startAnalysis (std::shared_ptr<const Take>, std::vector<ned::Note> keep, std::shared_ptr<const ned::Curve> keepCurve);
    void setTakeAndKeep (std::shared_ptr<const Take>, std::vector<ned::Note> keep, std::shared_ptr<const ned::Curve> known);
    void resolve();
    void dropAnalysis();
    void say (const juce::String&);
    static ned::Channels resample (const ned::Channels&, double from, double to);
    static juce::MemoryBlock encode (const Take&);
    static std::shared_ptr<const Take> decode (const void*, size_t);
    void loadOldState (const juce::ValueTree&);

    std::atomic<double> hostRate{ 44100.0 };
    juce::AudioFormatManager formats;
    Session session;
    std::vector<ned::Note> resolved;
    int algorithm = ned::Melodic;
    std::vector<Session> undoStack, redoStack;

    // copia para guardar el proyecto desde cualquier hilo
    juce::CriticalSection saveLock;
    Session saved;
    std::shared_ptr<const juce::MemoryBlock> packed;
    std::shared_ptr<const Take> packedOf;

    // grabacion: trozos que se van creando por delante mientras se graba
    static constexpr int recBits = 17, recSize = 1 << recBits, recSlots = 2048;
    struct RecChunk
    { std::vector<float> l, r; };
    std::array<std::atomic<RecChunk*>, recSlots> rec;
    std::atomic<bool> armed{ false }, recBusy{ false }, recStopped{ false };
    std::atomic<juce::int64> recBase{ std::numeric_limits<juce::int64>::min() }, recAt{ 0 };
    std::atomic<int> recCount{ 0 };
    juce::AbstractFifo segFifo{ 512 };
    std::array<std::pair<juce::int64, juce::int64>, 512> segs;
    juce::int64 segA = 0, segB = -1;
    int quietBlocks = 0;
    void clearRecording();

    // trabajo en segundo plano
    juce::CriticalSection jobLock, renderLock;
    struct Analysis
    {
        std::shared_ptr<const Take> take;
        std::vector<ned::Note> keep;
        std::shared_ptr<const ned::Curve> keepCurve;
        int algorithm = 0;
    };
    std::unique_ptr<Analysis> jobAnalysis;
    std::atomic<bool> wantRender{ false }, cancelJob{ false }, busy{ false }, needFinish{ false };
    std::shared_ptr<const Take> jobTake;
    std::shared_ptr<const ned::Curve> jobCurve;
    std::vector<ned::Note> jobNotes;
    int jobVersion = 0;
    std::shared_ptr<const Take> doneTake;
    std::shared_ptr<const ned::Curve> doneCurve;
    std::vector<ned::Note> doneNotes;
    bool doneReady = false;
    ned::Renderer renderer;
    std::shared_ptr<const Take> renderTake;
    std::shared_ptr<const ned::Curve> renderCurve;
    int renderedVersion = -1; // bajo renderLock
    std::unique_ptr<Tape> draft;
    double draftRate = 0.0; // ultimo publicado (bajo renderLock)
    std::atomic<double> audFrom{ -1.0 }, audTo{ -1.0 };

    // hilo de audio
    std::atomic<Tape*> incoming{ nullptr };
    Tape* now = nullptr;
    Tape* before = nullptr;
    int fadeLeft = 0, fadeLen = 1;
    juce::AbstractFifo trashFifo{ 64 };
    std::array<Tape*, 64> trash{};
    void toTrash (Tape*) noexcept;
    void emptyTrash();
    float abMix = 0.0f, prevGain = 0.0f;
    double prevPos = 0.0, prevUntil = -1.0;
    std::atomic<double> seekTo{ -1.0 }, seekUntil{ -1.0 };
    std::atomic<bool> wantStop{ false };

    int exportedVersion = -1;
    bool exportedAlign = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopNoteEditorProcessor)
};
