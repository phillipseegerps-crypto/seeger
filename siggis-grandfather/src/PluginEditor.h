#pragma once

#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

class SiggisGrandfatherEditor final : public juce::AudioProcessorEditor
{
public:
    explicit SiggisGrandfatherEditor (SiggisGrandfatherProcessor&);
    void paint (juce::Graphics&) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SiggisGrandfatherEditor)
};
