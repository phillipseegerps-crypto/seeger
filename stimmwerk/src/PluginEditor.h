#pragma once

#include "PluginProcessor.h"

/** Vorlaeufiger Editor (Phase 3): generische Regler. Das eigene Panel folgt in Phase 6. */
class StimmwerkEditor final : public juce::GenericAudioProcessorEditor
{
public:
    explicit StimmwerkEditor (StimmwerkProcessor& p) : juce::GenericAudioProcessorEditor (p) { setSize (720, 640); }
};
