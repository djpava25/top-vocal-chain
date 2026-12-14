#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopTrimProcessor.h"

// Look propio de AnalogHM: perilla oscura con arco dorado.
class TopTrimLook : public juce::LookAndFeel_V4
{
public:
    TopTrimLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
};

class TopTrimEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopTrimEditor (TopTrimProcessor&);
    ~TopTrimEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider&, juce::Label&, const juce::String& name);

    TopTrimProcessor& proc;
    TopTrimLook look;

    juce::Slider gainKnob, widthKnob, monoKnob;
    juce::Label gainLabel, widthLabel, monoLabel;
    juce::TextButton phaseLButton { "FASE L" }, phaseRButton { "FASE R" }, bypassButton { "BYPASS" };

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SA> gainAtt, widthAtt, monoAtt;
    std::unique_ptr<BA> phaseLAtt, phaseRAtt, bypassAtt;

    float inDb = -60.0f, outDb = -60.0f, corr = 1.0f;
    juce::Rectangle<int> meterArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTrimEditor)
};
