#pragma once

#include "Parameters.h"
#include "dsp/Patch.h"

#include <vector>

namespace sgpresets
{
struct Cable
{
    sg::Dst dst;
    sg::Src src;
    juce::uint32 colour;
};

struct FactoryPreset
{
    juce::String name;
    juce::String category;
    std::vector<std::pair<const char*, float>> values; // Klartextwerte (Choice = Index)
    std::vector<int> seqSteps;                          // optional, bis 16
    std::vector<bool> seqGates;                         // optional, bis 16
    std::vector<Cable> cables;
};

/** Init + 10 Start-Presets. Index 0 ist immer Init. */
const std::vector<FactoryPreset>& factoryPresets();

/** Setzt alle Parameter auf Default und wendet danach das Preset an (inkl. Kabel-Liste). */
void applyToParameters (const FactoryPreset& preset, juce::AudioProcessorValueTreeState& apvts);

/** Standard-Kabelfarben (ARGB). */
inline constexpr juce::uint32 cableColours[] { 0xffb87333, 0xffd9c9a3, 0xff5e8c6a, 0xff7f97b0, 0xffa4453b, 0xff1f1f1f };
} // namespace sgpresets
