#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** Farben und Masse des Panels. Alle Koordinaten in Basis-Pixeln (100 %). */
namespace theme
{
inline const juce::Colour panel      { 0xff2a2b2d }; // mattes Anthrazit (Grundplatte)
inline const juce::Colour panelDark  { 0xff222325 };
inline const juce::Colour panelLight { 0xff333436 };
inline const juce::Colour bone       { 0xffe6dfcf }; // Beschriftung
inline const juce::Colour boneDim    { 0x9ae6dfcf };
inline const juce::Colour boneFaint  { 0x40e6dfcf };
inline const juce::Colour copper     { 0xffb87333 }; // Akzent
inline const juce::Colour copperHot  { 0xffe39a5a };
inline const juce::Colour copperDim  { 0xff5c3a1c };
inline const juce::Colour bakelite   { 0xff17130f };
inline const juce::Colour metal      { 0xff3b3c3f };
inline const juce::Colour metalLight { 0xff8a8b8f };
inline const juce::Colour headerLight { 0xffd6cfbf }; // helle Kopf-/Fussleiste
inline const juce::Colour ink        { 0xff24201b };  // Schrift auf hellem Grund

/** Gedeckte Sektionsfarben (eigene Palette, Funktionsgruppen farbcodiert). */
namespace field
{
inline const juce::Colour oscillator { 0xff3d5a4b }; // Oxidgruen
inline const juce::Colour mixer      { 0xff3b5064 }; // Rauchblau
inline const juce::Colour filter     { 0xff74432f }; // Kupfer-Terrakotta
inline const juce::Colour amp        { 0xff6e5730 }; // Ocker (Huellkurve / VCA / Output)
inline const juce::Colour modulation { 0xff4b3850 }; // Pflaume (LFO, Sequencer, Utilities)
} // namespace field

inline constexpr int baseWidth  = 1480;
inline constexpr int baseHeight = 900;
inline constexpr int cheekWidth = 40;

/** Sektionsrahmen (Signalfluss links -> rechts, Modulation unten). Jede Sektion hat unten eine Buchsenleiste. */
namespace area
{
inline const juce::Rectangle<int> vco1    { 56, 76, 210, 420 };
inline const juce::Rectangle<int> vco2    { 274, 76, 240, 420 };
inline const juce::Rectangle<int> mixer   { 522, 76, 130, 420 };
inline const juce::Rectangle<int> filter  { 660, 76, 280, 420 };
inline const juce::Rectangle<int> output  { 948, 76, 476, 420 };
inline const juce::Rectangle<int> env     { 56, 508, 290, 368 };
inline const juce::Rectangle<int> lfo     { 354, 508, 270, 368 };
inline const juce::Rectangle<int> seq     { 632, 508, 516, 368 };
inline const juce::Rectangle<int> util    { 1156, 508, 268, 368 };
inline const juce::Rectangle<int> header  { 40, 0, 1400, 64 };
} // namespace area

/** Hoehe der Buchsenleiste am unteren Rand jeder Sektion. */
inline constexpr int jackStrip = 58;
} // namespace theme
