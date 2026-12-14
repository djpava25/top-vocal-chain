#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "GenesisListen.h"

// TOP GENESIS OIDO (AnalogHM): se pone en el master (o en el beat) y escucha la cancion mientras suena.
// No cambia el audio. Lo que oye (tono, tempo, energia, zonas vacias) se lo pasa a Top Genesis,
// que con eso te propone sonidos que van con la cancion.
class TopGenesisOido : public juce::AudioProcessor, private juce::Timer
{
public:
    TopGenesisOido();
    ~TopGenesisOido() override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Top Genesis Oido"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    gen::listen::Summary latest() const { const juce::SpinLock::ScopedLockType sl (lock); return shared; }
    void restart() { wantReset = true; }
    bool isHearing() const { return juce::Time::getMillisecondCounter() - lastSound.load() < 1500; }
    void publishNow() { timerCallback(); }          // para las pruebas

private:
    void timerCallback() override;
    gen::listen::Analyzer an;
    std::vector<float> mono;
    mutable juce::SpinLock lock;
    gen::listen::Summary shared;
    std::atomic<bool> wantReset { false };
    std::atomic<juce::uint32> lastSound { 0 };
    double sr = 48000.0, hostBpm = 0.0, estBpm = 0.0, sinceTempo = 0.0;
    double lastFrames = -1, lastHeard = -1;
    juce::uint32 seq = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopGenesisOido)
};
