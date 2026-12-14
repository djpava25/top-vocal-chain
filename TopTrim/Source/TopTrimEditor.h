#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopTrimProcessor.h"

class TopTrimLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TopTrimLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
    juce::Colour bgDark      { 0xff1c1d21 };
    juce::Colour bgKnob      { 0xff16171a };
    juce::Colour gold        { 0xffd8b36a };
    juce::Colour goldDim     { 0xff9a7d3e };
    juce::Colour textColour  { 0xffe8e6e0 };
};

class LevelMeter : public juce::Component
{
public:
    LevelMeter (const juce::String& labelText, bool isInput);
    void setLevel (float newLevelDb);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::String label;
    bool inputMeter;
    float currentLevelDb = -60.0f;
    float displayedLevelDb = -60.0f;
    juce::Colour bgDark  { 0xff16171a };
    juce::Colour railCol { 0xff101114 };
    juce::Colour gold    { 0xffd8b36a };
    juce::Colour green   { 0xff4ade80 };
    juce::Colour yellow  { 0xfffbbf24 };
    juce::Colour red     { 0xfff87171 };
};

class CorrelationMeter : public juce::Component
{
public:
    CorrelationMeter();
    void setCorrelation (float newCorr);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    float currentCorr = 1.0f;
    float displayedCorr = 1.0f;
    juce::Colour bgDark { 0xff16171a };
    juce::Colour railCol { 0xff101114 };
    juce::Colour gold   { 0xffd8b36a };
    juce::Colour green  { 0xff4ade80 };
    juce::Colour red    { 0xfff87171 };
};

class TopTrimEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    TopTrimEditor (TopTrimProcessor&);
    ~TopTrimEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    TopTrimProcessor& processor;
    TopTrimLookAndFeel lnf;

    // Controles
    juce::Slider gainSlider, widthSlider, monoLowSlider;
    juce::Label gainLabel, widthLabel, monoLowLabel;
    juce::TextButton phaseLButton, phaseRButton, bypassButton;

    // Attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> widthAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> monoLowAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> phaseLAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> phaseRAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;

    // Medidores
    LevelMeter inMeter, outMeter;
    CorrelationMeter corrMeter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopTrimEditor)
};
