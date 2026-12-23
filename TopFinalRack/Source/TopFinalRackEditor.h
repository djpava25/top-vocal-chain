#pragma once
#include "TopFinalRackProcessor.h"
class TopFinalRackEditor : public juce::GenericAudioProcessorEditor
{
public:
    explicit TopFinalRackEditor (TopFinalRackProcessor& p) : juce::GenericAudioProcessorEditor (p) {}
};
