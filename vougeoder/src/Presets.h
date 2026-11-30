#pragma once

#include "Parameters.h"
#include "dsp/Patch.h"

#include <vector>

namespace swpresets
{
inline constexpr juce::uint32 cableColours[] { 0xffc8743a, 0xffd9c38a, 0xff6f8f7a, 0xff8a6f9c, 0xffb8452e, 0xff5d7f9e };

struct Cable
{
    sw::Dst dst;
    sw::Src src;
    juce::uint32 colour = cableColours[0];
};

struct FactoryPreset
{
    juce::String name;
    juce::String category;
    std::vector<std::pair<juce::String, float>> values; // nur Abweichungen vom Default
    std::vector<Cable> cables = {};
};

const std::vector<FactoryPreset>& factoryPresets();

/** Setzt alle Parameter auf Default und dann die Werte des Presets. */
void applyToParameters (const FactoryPreset& preset, juce::AudioProcessorValueTreeState& apvts);
} // namespace swpresets
