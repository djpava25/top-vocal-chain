#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "OrbitEngine.h"

//==============================================================================
// TOP ORBIT: imagen estereo multibanda con diseno espacial propio (AnalogHM / Dj Pava Hm Music)
class TopOrbitProcessor : public juce::AudioProcessor
{
public:
    TopOrbitProcessor();
    ~TopOrbitProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Top Orbit"; }
    bool acceptsMidi() const override  { return false; }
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

    orb::Settings settings() const;
    static juce::String bandId (const char* base, int band) { return juce::String (base) + juce::String (band + 1); }

    // --- medidores para la interfaz (se leen sin bloquear el audio) ---
    std::array<std::atomic<float>, orb::scopeSize> scopeL, scopeR;   // salida, para vectorscopio y espectro
    std::atomic<int> scopePos { 0 };
    std::atomic<float> correlation { 1.0f };     // -1 .. +1
    std::atomic<float> balance { 0.0f };         // -1 (izquierda) .. +1 (derecha)
    std::atomic<float> outDb { -90.0f };
    std::array<std::atomic<float>, orb::maxBands> bandWidth;   // ancho medido por banda: 0 = mono, 1 = solo lados
    std::array<std::atomic<float>, orb::maxBands> bandCorr;    // correlacion de salida por banda (-1 .. +1)
    std::array<std::atomic<float>, orb::maxBands> bandLevel;   // nivel de salida por banda (dB)
    std::array<std::atomic<float>, orb::maxBands> shieldCut;   // cuanto ancho quita el escudo (0 .. 1)
    std::atomic<double> sampleRate { 48000.0 };

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateRot (int band, float deg);
    void updatePan (int band, float v);
    float p (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }

    orb::Splitter splitter;
    orb::Gravity gravity;
    orb::Nebula nebula, recNeb;
    std::array<orb::Shield, orb::maxBands> shields;
    orb::OnePole stzHp, stzLp;
    std::vector<float> cometLine;
    int cometPos = 0, cometLen = 1;
    double sr = 48000.0;
    int maxBlock = 0, currentProgram = 0, lastBands = -1;
    bool prepared = false;

    std::array<orb::Ramp, orb::maxBands> widthR, gainR, rotR, panR;
    std::array<float, orb::maxBands> rotC {}, rotS {}, panL {}, panRt {};
    orb::Ramp stzR, outR, powerR, gravR, recR;
    std::array<float, orb::maxBands - 1> xoverNow { 200.0f, 2000.0f, 8000.0f };

    double cLR = 0, cLL = 0, cRR = 0;                       // correlacion
    std::array<double, orb::maxBands> bM {}, bS {};         // energia M y S por banda
    std::array<double, orb::maxBands> bLL {}, bRR {}, bLR {}; // correlacion por banda
    double outAcc = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopOrbitProcessor)
};
