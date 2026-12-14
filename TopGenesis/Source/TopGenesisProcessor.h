#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "GenesisDsp.h"
#include "GenesisArp.h"
#include "GenesisAI.h"
#include "GenesisBank.h"
#include "GenesisListen.h"

// TOP GENESIS (AnalogHM): sintetizador con IA propia. Le describes el sonido con palabras y lo crea:
// motor, filtro, envolventes, arpegio con el patron del genero (dembow, trap, montuno, merengue, skank...),
// acorde automatico y efectos. La IA funciona dentro del plugin, sin internet.
class TopGenesisProcessor : public juce::AudioProcessor
{
public:
    TopGenesisProcessor();
    struct ForMeasure {};
    explicit TopGenesisProcessor (ForMeasure);
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Genesis"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    static juce::String getProgramCategory (int);
    static int getProgramGenre (int);          // estilo que la IA reconoce en la descripcion del sonido (-1 = ninguno)
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

    // ---- la IA (llamar desde la ventana, hilo de mensajes)
    struct AiText { juce::String text, understood, made, tip; int variation = 0; };
    AiText create (const juce::String& description, bool newVersion);
    bool isCustom() const { return custom.load(); }
    AiText lastAi() const { const juce::ScopedLock sl (aiLock); return ai; }
    std::function<void()> onPatchChanged;            // la ventana se entera cuando cambia el sonido

    // ---- para la pantalla
    static constexpr int kScope = 1024;
    std::array<std::atomic<float>, kScope> scope {};
    std::atomic<int> scopePos { 0 };
    std::atomic<int> visStep { -1 }, visPattern { 0 };
    std::atomic<float> visPulse { 0.0f }, outPeak { 0.0f };
    std::atomic<juce::uint64> noteMaskLo { 0 }, noteMaskHi { 0 };
    std::atomic<int> voicesOn { 0 };
    // teclado de la pantalla
    juce::MidiKeyboardState keyboard;

    // ---- el oido: lo ultimo que escucho (de un archivo o de Top Genesis Oido); se guarda con el proyecto
    gen::listen::Summary getHeard (juce::String* name = nullptr, int* style = nullptr) const
    { const juce::ScopedLock sl (heardLock); if (name) *name = heardName; if (style) *style = heardStyle; return heard; }
    void setHeard (const gen::listen::Summary& s, const juce::String& name) { const juce::ScopedLock sl (heardLock); heard = s; heardName = name; }
    void setHeardStyle (int g) { const juce::ScopedLock sl (heardLock); heardStyle = g; }

    // para las pruebas: tempo cuando FL no lo informa
    double fallbackBpm = 120.0;

private:
    static constexpr int kVoices = 24;
    std::array<gen::Voice, kVoices> voices;
    gen::Chorus chorus; gen::TempoDelay delay; gen::Reverb reverb;
    float crushL = 0, crushR = 0, crushPhase = 0;      // lo-fi: muestra retenida
    double sr = 48000.0;
    juce::uint64 stamp = 1;
    // teclas
    std::vector<int> held;            // teclas apretadas (en orden)
    std::vector<int> pedalHeld;       // teclas soltadas mientras el pedal esta abajo
    bool pedal = false;
    float lastVel = 0.8f;
    float bend = 0.0f, modWheel = 0.0f;
    // arpegiador
    struct ArpNote { int id; double left; };
    std::vector<ArpNote> arpNotes;
    double arpPpq = 0.0, lastHostPpq = -1.0, lastStepQn = 0.0;
    long lastStep = -1, orderCounter = 0;
    int arpIdCounter = 0;
    bool arpRunning = false, wasPlaying = false;
    gen::Rng arpRng { 777 };
    double lfoPhase = 0.0;
    juce::AudioBuffer<float> work;
    gen::VoiceParams vp;

    mutable juce::CriticalSection aiLock, heardLock;
    gen::listen::Summary heard; juce::String heardName; int heardStyle = -1;
    AiText ai;
    int currentProgram = 0;
    // nivelado automatico: cada sonido que crea la IA sale con un volumen parecido
    static gen::ai::Patch autoLevel (const gen::ai::Patch&, const std::string& key);
    std::atomic<bool> custom { false };

    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void readParams();
    void noteOn (int key, float vel);
    void noteOff (int key);
    void startVoice (int note, int key, float vel, bool legato);
    void releaseKey (int key);
    void allOff();
    int pickVoice();
    std::vector<int> heldPool() const;
    void arpStep (long k, double stepSamples);
    void render (float* L, float* R, int n);
    void applyPatch (const gen::ai::Patch&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopGenesisProcessor)
};
