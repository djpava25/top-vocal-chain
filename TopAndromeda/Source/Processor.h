#pragma once
#include <array>
#include <atomic>
#include <complex>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "DSP/Biquad.h"
#include "DSP/PitchCorrector.h"
#include "DSP/Psola.h"
#include "DSP/Retune.h"
#include "DSP/Effects.h"
#include "DSP/VoiceAnalysis.h"
#include "Params.h"

namespace andro
{
// Copia de la senal para el analizador del EQ (escribe el audio, lee la interfaz)
struct Tap
{
    static constexpr int size = 8192;
    std::array<float, size> buf {};
    std::atomic<int> write { 0 };
    void push (const float* L, const float* R, int n) noexcept
    {
        int w = write.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i) { buf[(size_t) w] = R ? 0.5f * (L[i] + R[i]) : L[i]; w = (w + 1) & (size - 1); }
        write.store (w, std::memory_order_release);
    }
    void read (float* out, int n) const noexcept
    {
        const int w = write.load (std::memory_order_acquire);
        for (int i = 0; i < n; ++i) out[i] = buf[(size_t) ((w - n + i + size) & (size - 1))];
    }
};

struct Meters
{
    std::atomic<float> inDb { -100 }, outDb { -100 }, grDb { 0 }, deessDb { 0 };
    std::atomic<float> sungMidi { 0 }, targetNote { -1 }, corrCents { 0 };
    std::atomic<bool> voiced { false };
};

// Parametros que el audio lee en cada bloque (punteros guardados: sin textos en el hilo de audio)
enum Pid
{
    pInGain, pOutGain, pMix, pBypass, pMode,
    pTuneOn, pTuneKey, pTuneScale, pTuneMask, pTuneSpeed, pTuneAmount, pTuneTol, pTuneFormant,
    pEqOn,
    pCompOn, pCompAmt, pDynMode, pColor, pDeessAmt, pDeessFreq,
    pToneOn, pToneLow, pToneLowMid, pToneHiMid, pToneHigh, pToneProfile,
    pMagicOn, pMagicAmt, pCharType,
    pRevOn, pRevAmt, pRevTime, pRevType, pRevLowCut, pRevHiCut,
    pDlyOn, pDlyAmt, pDlyDiv, pDlyFb, pDlyLowCut, pDlyHiCut,
    numPids
};
const char* pidName (int);

enum EqField { efOn = 0, efType, efFreq, efGain, efQ, numEqFields };

class Processor : public juce::AudioProcessor,
                  private juce::AudioProcessorValueTreeState::Listener,
                  private juce::Timer
{
public:
    Processor();
    ~Processor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Andromeda"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    // Un solo programa para el DAW: los presets van por el menu propio (cambiar de programa no borra nada)
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return currentPresetName; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;
    Meters meters;
    Tap tapPost;

    float get (Pid id) const noexcept { return params[(size_t) id]->load(); }
    float eqGet (int band, EqField f) const noexcept { return eqParams[(size_t) band][(size_t) f]->load(); }
    void setParam (const juce::String& id, float plainValue);

    // ----- Asistente: escucha la toma, analiza y aplica una premezcla
    enum class AssistState { idle, listening, ready };
    void startListening();
    void stopListening();
    AssistState getAssistState() const;
    float getListenProgress() const { return analysis.progress(); }
    bool applyAssist();                         // hilo de la interfaz, cuando el analisis termino
    void showOriginal (bool original);          // A/B: Original o Asistida
    bool hasAssist() const { return assisted.isValid(); }
    bool isShowingOriginal() const { return showingOriginal; }
    void resetAssist();
    const tvc::VoiceAnalysis::Report& getReport() const { return report; }
    void matchEqToVoice();                      // EQ: "Igualar a mi voz" con el ultimo analisis

    // ----- Presets
    static int numFactoryPresets();
    static juce::String factoryPresetName (int);
    void applyFactoryPreset (int);
    static juce::File userPresetFolder();
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File&);
    juce::String currentPresetName { "Estrella natural" };
    int currentFactory = 0;

    // ----- Comparar A/B
    void switchSlot (int slot);
    int getSlot() const { return slot; }

    // Respuesta del EQ (para la grafica)
    float eqMagnitudeDb (double freq) const;
    float bandMagnitudeDb (int band, double freq) const;
    double getSampleRateSafe() const { return sr; }

    // Tamano de la ventana (se guarda con el proyecto)
    std::atomic<float> uiScale { 1.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void parameterChanged (const juce::String&, float) override;
    void timerCallback() override;
    void processChunk (float* L, float* R, int numCh, int n);
    void updateEq();
    int tuneLatency() const;
    juce::ValueTree captureParams();
    void restoreParams (const juce::ValueTree&);

    std::array<std::atomic<float>*, numPids> params {};
    std::array<std::array<std::atomic<float>*, numEqFields>, numEqBands> eqParams {};

    double sr = 44100.0;
    int chunk = 512;
    std::atomic<bool> prepared { false };

    // Afinacion
    tvc::PitchDetector detector;
    toptune::Psola psola;
    toptune::CycleShifter live;
    bool liveActive = false;
    toptune::Retune retune;
    float corrSemis = 0.0f, formantSm = 1.0f;
    int samplesSinceEstimate = 0;
    std::vector<float> mono;

    // EQ (8 bandas) + tono (4 bandas)
    tvc::Biquad eq[numEqBands][2];
    std::atomic<bool> eqDirty { true };
    tvc::Biquad tone[4][2];
    float lastTone[4] { -99, -99, -99, -99 };

    // Dinamica
    tvc::VocalCompressor comp;
    tvc::Biquad dsDet, dsHp[2];
    float dsEnvS = 0, dsEnvA = 0, dsGr = 0, dsShelfGr = -1.0f, dsFocus = 0.0f;
    tvc::PreampStage colour;

    // Magia (caracter), a 2x
    juce::dsp::Oversampling<float> os { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false };
    tvc::PreampStage character;

    // Espacio
    tvc::StereoDelay delay;
    tvc::FdnReverb reverb;
    bool dlyActive = false, revActive = false;

    // Mezcla, bypass y entrada/salida
    juce::SmoothedValue<float> inGain, outGain, wetMix, procMix;
    juce::AudioBuffer<float> dryRing;   // se reserva en prepareToPlay con el tamano maximo
    int dryPos = 0, latency = 0;
    std::atomic<int> latencyForHost { 0 };

    // Asistente
    tvc::VoiceAnalysis analysis;
    tvc::VoiceAnalysis::Report report;
    juce::ValueTree original, assisted;
    bool showingOriginal = false, consumed = true;

    juce::ValueTree slots[2];
    int slot = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
} // namespace andro
