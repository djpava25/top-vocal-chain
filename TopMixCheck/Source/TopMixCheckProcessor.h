#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "MixCheckDsp.h"
#include "UI/CacheEstatica.h"

// TOP MIX CHECK (AnalogHM): medidor para saber si la mezcla esta bien (sonoridad, picos, estereo, balance tonal,
// espectro y avisos). Va al final del master, despues del limitador. El audio pasa sin cambios.
class TopMixCheckProcessor : public juce::AudioProcessor
{
    ahm::CacheEstatica::Uso usoImagenes;   // primero: al borrar el ultimo plugin vacia las imagenes static
public:
    TopMixCheckProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Mix Check"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

    // ---- lectura desde la interfaz ----
    tmeter::Meter meter;
    tmc::EventLog events;
    std::atomic<int> dismissedUpTo { 0 };                 // avisos "descartados" en la pantalla
    std::array<std::atomic<float>, tmc::numBands> relShort, relLong, bandWidth, bandCorr;
    std::atomic<float> width { 0 }, songTime { 0 }, measuredSecs { 0 }, captureSecs { 0 };
    std::atomic<int> clips { 0 };
    std::atomic<bool> playing { false }, signal { false }, capturing { false };
    static constexpr int scopeSize = 16384;
    std::array<float, scopeSize> scopeL {}, scopeR {};
    std::atomic<int> scopePos { 0 };
    double rate() const { return getSampleRate() > 1000.0 ? getSampleRate() : 48000.0; }

    // ---- acciones ----
    void requestReset() { resetReq = true; }
    void startCapture();
    void stopCapture();                                   // guarda las bandas capturadas como "mi referencia"
    void setRefCurve (const std::vector<float>& relDb);   // curva fina del espectro capturada por la pantalla
    // referencia activa: centro y tolerancia de cada banda (dB respecto al total)
    std::array<float, tmc::numBands> refCenter() const;
    std::array<float, tmc::numBands> refTol() const;
    bool usingCapturedRef() const;
    bool hasCapturedRef() const { return hasRef; }
    std::vector<float> refCurve;                          // dB relativos por banda de 1/6 de octava (vacio = no hay)
    float refLufs = -100.0f;
    // estado de la ventana
    std::atomic<int> view { 1 }, lang { 0 }, specMode { 0 };
    float target() const { return apvts.getRawParameterValue ("target")->load(); }
    float tol() const { return apvts.getRawParameterValue ("tol")->load(); }
    float tpLimit() const { return apvts.getRawParameterValue ("tpLimit")->load(); }
    int profile() const { return (int) apvts.getRawParameterValue ("profile")->load(); }
private:
    void doReset();
    void checkEvents (double dt, float t);
    tmc::Bands bands;
    std::atomic<bool> resetReq { false };
    bool hasRef = false;
    std::array<float, tmc::numBands> refBands {};
    double fs = 48000.0, lr = 0, l2 = 0, r2 = 0, wCoef = 0.001;
    bool inClip[2] { false, false };
    int currentProgram = 0;
    // temporizadores de los avisos
    float lastTp = -100, lastClip = -100, tHigh = 0, tLow = 0, tPhase = 0, tBass = 0, tBal = 0, tPsr = 0, tOkHigh = 0, tOkPhase = 0, tOkBass = 0, tOkBal = 0, tOkPsr = 0, tOkLow = 0;
    bool fHigh = false, fLow = false, fPhase = false, fBass = false, fBal = false, fPsr = false;
    double bandClock = 0, silentFor = 0, measured = 0;
    std::array<int, tmc::numBands> bandState {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopMixCheckProcessor)
};
