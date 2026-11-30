#pragma once

#include "Parameters.h"

#include <vector>

namespace swpresets
{
struct FactoryPreset
{
    juce::String name;
    juce::String category;
    std::vector<std::pair<const char*, float>> values; // nur Abweichungen vom Default
};

const std::vector<FactoryPreset>& factoryPresets();

/** Setzt alle Parameter auf Default und dann die Werte des Presets. */
void applyToParameters (const FactoryPreset& preset, juce::AudioProcessorValueTreeState& apvts);
} // namespace swpresets
