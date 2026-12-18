#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Strip3Dsp.h"
#include "UI/CacheEstatica.h"

// TOP STRIP 737: canal de valvulas clase A (preamp 6922 + compresor optico + EQ discreto de 4 bandas)
// modelado a nivel de circuito y calibrado con las especificaciones del hardware (ver Strip3Dsp.h)
class TopStrip3Processor : public juce::AudioProcessor
{
    ahm::CacheEstatica::Uso usoImagenes;   // primero: al borrar el ultimo plugin vacia las imagenes static
public:
    TopStrip3Processor();
    ~TopStrip3Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Strip 737 V3"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static const juce::StringArray& bassFreqs();
    static const juce::StringArray& lowMidFreqs();
    static const juce::StringArray& highMidFreqs();
    static const juce::StringArray& trebleFreqs();
    static float choiceHz (const juce::StringArray& list, int index);

    // respuesta analogica del EQ + pasa altos con los ajustes actuales (para la interfaz / pruebas)
    double eqResponseDb (double hz) const;

    // V3: deshacer / rehacer (cada gesto del usuario es una transaccion) y comparacion A/B
    juce::UndoManager undoManager { 30000, 60 };
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> inLevelDb { -100.0f }, outLevelDb { -100.0f }, grDb { 0.0f }, vuDb { -100.0f };
    std::atomic<float> dspLoad { 0.0f };                       // fraccion del tiempo disponible usada por el DSP
    int abSlot() const { return slot; }
    void abSelect (int newSlot);                               // guarda el ajuste actual y carga el de la otra ranura
    void abCopyToOther();                                      // copia el ajuste actual a la otra ranura
    int oversamplingFactor() const { return (int) os.getOversamplingFactor(); }

    // V3.1: presets del usuario (archivos .xml en Documentos/AnalogHM/Top Strip 737 V3/Presets, se pueden compartir)
    static juce::File userPresetFolder();
    static juce::Array<juce::File> userPresets();
    bool saveUserPreset (const juce::String& name);              // guarda el ajuste actual con ese nombre (reemplaza si existe)
    bool loadUserPreset (const juce::File&);
    bool deleteUserPreset (const juce::File&);
    juce::String currentUserPreset() const { const juce::ScopedLock sl (presetLock); return userPresetName; }
    double internalRate() const { return osRate; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    bool on (const char* id) const { return p (id) > 0.5f; }

    struct EqState
    {
        float bass = 0, lm = 0, hm = 0, tr = 0, hpf = 60;
        int bf = 2, lf = 5, hf = 8, tf = 1;
        bool lq = false, lx = false, hq = false, hx = false;
        bool operator== (const EqState& o) const
        {
            return bass == o.bass && lm == o.lm && hm == o.hm && tr == o.tr && hpf == o.hpf && bf == o.bf && lf == o.lf
                && hf == o.hf && tf == o.tf && lq == o.lq && lx == o.lx && hq == o.hq && hx == o.hx;
        }
    };
    EqState targetEq() const;
    void design (const EqState&);

    struct Channel
    {
        s737c::Tube pre, comp, out;
        s737c::OnePole hpf, bass, treble;
        s737c::Bq lm, hm, scLm, scHm;
        s737c::AdaaEq adaaEq;
        s737c::OnePole inLp, inHp;                  // respuesta medida de la entrada (V2)
        double dry[8] {};                           // senal directa alineada (MIX), a 8x
    };
    s737c::CurveTable preTab[3][2], compTab, outTab;     // curvas de las valvulas (LINE/INST/MIC x HIGH GAIN)

    int currentProgram = 0;
    juce::String userPresetName;                                 // vacio = preset de fabrica
    juce::CriticalSection presetLock;
    int slot = 0;
    juce::ValueTree abState[2];
    double loadSm = 0.0;
    double sr = 44100.0, osRate = 352800.0;
    int maxBlock = 512, latency = 0;
    int lastMode = -1; bool lastHigh = false;

    juce::dsp::Oversampling<float> os { 2 };          // 8x con filtros de -110 dB (ver constructor)
    Channel ch[2];
    s737c::Opto opto;
    EqState cur;
    bool designed = false;

    juce::SmoothedValue<float> preSm, outSm, powerSm, mixSm;
    int dryPosOs = 0;
    juce::SmoothedValue<float> eqSm[5];                // bass, low mid, high mid, treble, hpf

    juce::AudioBuffer<float> dryBuf;
    std::vector<float> dryRing[2];
    int dryPos = 0;
    float inPeak = 0.0f, outPeak = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopStrip3Processor)
};
