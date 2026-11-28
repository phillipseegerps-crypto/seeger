#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** Farben und Masse des Panels. Alle Koordinaten in Basis-Pixeln (100 %). */
namespace theme
{
inline const juce::Colour panel      { 0xff2a2b2d }; // mattes Anthrazit
inline const juce::Colour panelDark  { 0xff222325 };
inline const juce::Colour panelLight { 0xff333436 };
inline const juce::Colour bone       { 0xffe6dfcf }; // Beschriftung
inline const juce::Colour boneDim    { 0x8ce6dfcf };
inline const juce::Colour boneFaint  { 0x33e6dfcf };
inline const juce::Colour copper     { 0xffb87333 }; // Akzent
inline const juce::Colour copperHot  { 0xffe39a5a };
inline const juce::Colour copperDim  { 0xff5c3a1c };
inline const juce::Colour bakelite   { 0xff17130f };
inline const juce::Colour metal      { 0xff3b3c3f };
inline const juce::Colour metalLight { 0xff8a8b8f };

inline constexpr int baseWidth  = 1480;
inline constexpr int baseHeight = 780;
inline constexpr int cheekWidth = 40;

/** Sektionsrahmen (Signalfluss links -> rechts, Modulation unten, Patchbay rechts). */
namespace area
{
inline const juce::Rectangle<int> vco1    { 56, 76, 210, 364 };
inline const juce::Rectangle<int> vco2    { 274, 76, 240, 364 };
inline const juce::Rectangle<int> mixer   { 522, 76, 130, 364 };
inline const juce::Rectangle<int> filter  { 660, 76, 280, 364 };
inline const juce::Rectangle<int> output  { 948, 76, 310, 364 };
inline const juce::Rectangle<int> env     { 56, 452, 290, 312 };
inline const juce::Rectangle<int> lfo     { 354, 452, 270, 312 };
inline const juce::Rectangle<int> seq     { 632, 452, 516, 312 };
inline const juce::Rectangle<int> util    { 1156, 452, 102, 312 };
inline const juce::Rectangle<int> patch   { 1270, 76, 154, 664 };
inline const juce::Rectangle<int> header  { 40, 0, 1400, 64 };
} // namespace area
} // namespace theme
