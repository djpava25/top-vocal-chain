#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include "ChoirEngine.h"

// TOP CHOIR 2 (AnalogHM): un coro hecho con tu voz.
//  1) TRANSFERIR graba la pista mientras el DAW reproduce (queda anclada a la linea de tiempo), o se importa un archivo.
//  2) El coro se canta solo en segundo plano y se vuelve a cantar cada vez que mueves algo.
//  3) Suena con la cancion, en su sitio. Se arrastra entero, por partes o cada cantante aparte.
class TopChoirProcessor : public juce::AudioProcessor,
                          private juce::Thread,
                          private juce::AsyncUpdater,
                          private juce::AudioProcessorValueTreeState::Listener
{
public:
    TopChoirProcessor();
    ~TopChoirProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Choir"; }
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
    static const char* partParam (int part);  // oct_up, third_down...
    static const char* levelParam (int part); // su volumen
    float value (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void setValue (const char* id, float v); // como si lo moviera el usuario
    void applyStyle (int style);             // pone las perillas como las pide el estilo

    // ---- la voz guia ----
    using Channels = std::vector<std::vector<float>>;
    struct Voice
    {
        std::shared_ptr<const Channels> audio;
        double rate = 48000.0, origin = 0.0; // origin: muestra de la cancion (a 'rate') donde empieza
        std::vector<std::pair<int, int>> cover;
        juce::String name;
        int size() const { return audio != nullptr && ! audio->empty() ? (int) audio->front().size() : 0; }
    };
    enum Status
    {
        Empty = 0,
        Recording,
        Listening,
        Ready
    };
    std::atomic<int> status{ Empty };
    std::atomic<float> progress{ 0.0f };
    std::atomic<bool> singing{ false }, exporting{ false };

    void setTransfer (bool on);
    bool isTransferring() const { return armed.load(); }
    double recordedSeconds() const { return (double) recCount.load() / juce::jmax (1.0, hostRate.load()); }
    bool importFile (const juce::File&);
    void loadVoice (Channels audio, double rate, double origin, const juce::String& name, bool follow);
    void clearVoice();
    bool hasVoice() const { return voice != nullptr && voice->size() > 0; }
    std::shared_ptr<const Voice> getVoice() const { return voice; }
    double getRate() const { return voice != nullptr ? voice->rate : hostRate.load(); }
    double getOrigin() const { return voice != nullptr ? voice->origin : 0.0; }
    // sonar con la cancion: si la voz vino de un archivo, se coloca donde este el cursor del DAW
    std::atomic<bool> follow{ true };
    void setFollow (bool on);
    ear::KeyGuess guess;
    bool keyIsAuto() const;
    void useVoiceKey();  // vuelve al tono que se oyo
    void keyTouched();   // alguien eligio otro tono a mano
    juce::String notice; // aviso para la ventana
    std::atomic<int> noticeCount{ 0 };
    bool waitUntilIdle (int timeoutMs); // para las pruebas

    // ---- la gente ----
    choir::Settings settingsNow() const;
    // lo ultimo que se canto, para dibujarlo
    struct Show
    {
        std::shared_ptr<const Voice> voice;
        std::shared_ptr<const choir::Lead> lead;
        choir::Settings settings;
        choir::Cast cast;
        std::vector<std::pair<float, float>> home;
        std::vector<std::shared_ptr<const choir::Take>> takes;
        bool complete = false;
    };
    std::shared_ptr<const Show> getShow() const;
    std::atomic<int> showVersion{ 0 };
    float levelOf (const Show&, int singer, double sample) const; // 0..1
    void moveSinger (int index, float x, float z);                // a mano
    void sendHome (int index);                                    // -1 = todos
    bool anyMoved() const;
    void otherPeople (int step);
    int people() const;

    // ---- escuchar ----
    std::atomic<double> playPos{ -1.0 }; // en muestras de la voz guia
    std::atomic<bool> hostPlaying{ false }, previewing{ false };
    void startPreview (double fromSample);
    void stopPreview() { wantStop.store (true); }
    std::atomic<double> loopFrom{ -1.0 }, loopTo{ -1.0 };
    std::atomic<double> bpm{ 120.0 }, hostPos{ 0.0 };
    std::atomic<int> sigNum{ 4 };
    std::atomic<float> meter{ 0.0f };

    // ---- exportar ----
    bool alignToSong = true;
    struct Files
    {
        int version = -1;
        juce::File mix;
        std::vector<std::pair<int, juce::File>> parts; // parte, archivo
        std::vector<juce::File> all() const
        {
            std::vector<juce::File> v;
            for (auto& p : parts) v.push_back (p.second);
            return v;
        }
    };
    void prepareFiles();     // los deja listos en segundo plano para arrastrarlos
    bool filesReady() const; // al dia con lo que suena
    Files getFiles() const;
    void keepFiles();                                                      // se usaron: no se borran al preparar otros
    Files writeFiles (const juce::File& folder, const juce::String& base); // ahora mismo
    std::vector<juce::File> writeSingers (const juce::File& folder, const juce::String& base);
    static juce::File exportFolder();
    juce::String fileBase() const;

    int viewW = 1280, viewH = 800;

private:
    struct Tape
    {
        std::shared_ptr<const Voice> voice;
        std::vector<std::shared_ptr<const choir::Take>> takes;
        std::shared_ptr<const choir::Stereo> hall;
        choir::Desk::Set desk;
        float trim = 1.0f, back = 1.0f;
        double start = 0.0, ratio = 1.0, rate = 0.0; // donde empieza en la cancion y cuantas muestras de voz caben en una del DAW, a esta frecuencia
        int length = 0;                              // muestras de la voz guia, con la cola de la sala
    };
    struct Mix // volumen de cada cosa en este momento
    {
        std::array<float, choir::numParts> part{ {} };
        float hall = 0, lead = 0, choir = 0;
    };

    void run() override;
    void handleAsyncUpdate() override;
    void parameterChanged (const juce::String&, float) override;
    void listenJob();
    void singJob (const choir::Settings&, bool voices);
    void publish (bool complete);
    void say (const juce::String&);
    static Channels resample (const Channels&, double from, double to);
    static juce::MemoryBlock encode (const Voice&);
    static std::shared_ptr<const Voice> decode (const void*, size_t);
    void loadOldState (const juce::ValueTree&);
    void setVoice (std::shared_ptr<const Voice>);
    std::array<float, choir::numParts> partGains() const;
    Mix mixNow() const;
    void read (const Tape&, double at, int n, const Mix& a, const Mix& b, float* l, float* r, float* leadL, float* leadR) noexcept;
    void finishTransfer();
    void clearRecording();
    int threadsToUse() const;
    choir::Desk::Set deskNow (const choir::Desk::Set& base) const;

    std::atomic<double> hostRate{ 48000.0 };
    juce::AudioFormatManager formats;
    std::shared_ptr<const Voice> voice; // hilo de mensajes
    bool settingKey = false;

    // lo que hay que hacer (bajo jobLock)
    mutable juce::CriticalSection jobLock;
    std::shared_ptr<const Voice> jobVoice;
    bool jobListen = false, keyFromVoice = true;
    int peopleSeed = 1;
    std::array<std::pair<float, float>, choir::maxSingers> spots;
    std::shared_ptr<const Show> show;
    bool heardReady = false;
    bool newVoice = false; // acaba de llegar (no viene de un proyecto guardado)
    std::atomic<bool> stale{ true }, levelsMoved{ false }, cancelListen{ false }, busy{ false }, needFinish{ false }, wantFiles{ false };

    // hilo de trabajo
    std::shared_ptr<const Voice> heardVoice;
    std::shared_ptr<const choir::Lead> lead;
    choir::Settings sung;
    bool everSung = false;
    choir::Cast castNow;
    std::vector<std::shared_ptr<const choir::Take>> takes;
    std::shared_ptr<const choir::Stereo> hallTape;
    std::array<float, choir::numParts> hallGains{ {} };
    int hallKind = -1;
    choir::Hall hall;
    double hallRate = 0;
    choir::Desk::Set deskBase;
    std::atomic<int> soundVersion{ 0 };

    // copia para guardar el proyecto desde cualquier hilo
    mutable juce::CriticalSection saveLock;
    std::shared_ptr<const Voice> savedVoice;
    std::shared_ptr<const juce::MemoryBlock> packed;
    std::shared_ptr<const Voice> packedOf;

    // archivos listos para arrastrar
    mutable juce::CriticalSection fileLock;
    Files files;
    bool filesUsed = true;

    // grabacion: trozos que se van creando por delante mientras se graba
    static constexpr int recBits = 17, recSize = 1 << recBits, recSlots = 2048;
    struct RecChunk
    { std::vector<float> l, r; };
    std::array<std::atomic<RecChunk*>, recSlots> rec;
    std::atomic<bool> armed{ false }, recBusy{ false }, recStopped{ false };
    std::atomic<juce::int64> recBase{ std::numeric_limits<juce::int64>::min() };
    std::atomic<int> recCount{ 0 };
    juce::AbstractFifo segFifo{ 512 };
    std::array<std::pair<juce::int64, juce::int64>, 512> segs;
    juce::int64 segA = 0, segB = -1;
    int quietBlocks = 0;
    int waited = 0; // lo que se ha esperado al coro en esta exportacion

    // hilo de audio
    std::atomic<Tape*> incoming{ nullptr };
    Tape* now = nullptr;
    Tape* before = nullptr;
    int fadeLeft = 0, fadeLen = 1;
    juce::AbstractFifo trashFifo{ 64 };
    std::array<Tape*, 64> trash{};
    static void fit (Tape*, double hostRate) noexcept;
    void toTrash (Tape*) noexcept;
    void emptyTrash();
    static constexpr int chunk = 256;
    std::array<std::vector<float>, 8> tmp; // izq/der del coro y de la guia, y lo mismo de la cinta anterior
    std::array<std::vector<float>, 4> raw; // a la frecuencia de la voz guia
    std::vector<float> sinc;
    choir::Desk desk;
    Mix mixAt;
    bool deskIdle = true;
    float prevGain = 0.0f, flow = 0.0f;
    double prevPos = 0.0;
    std::atomic<double> seekTo{ -1.0 };
    std::atomic<bool> wantStop{ false };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopChoirProcessor)
};
