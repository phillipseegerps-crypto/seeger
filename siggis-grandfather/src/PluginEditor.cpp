#include "PluginEditor.h"

namespace
{
    const juce::Colour anthracite { 0xff2a2b2d };
    const juce::Colour boneWhite  { 0xffe8e1d3 };
    const juce::Colour copper     { 0xffb87333 };
}

SiggisGrandfatherEditor::SiggisGrandfatherEditor (SiggisGrandfatherProcessor& p)
    : AudioProcessorEditor (p)
{
    setSize (900, 500); // Platzhalter; finales Panel kommt in Phase 4
}

void SiggisGrandfatherEditor::paint (juce::Graphics& g)
{
    g.fillAll (anthracite);
    g.setColour (boneWhite);
    g.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    g.drawText ("Siggis Grandfather", getLocalBounds().reduced (24), juce::Justification::topLeft);
    g.setColour (copper);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("Phase 1 - Geruest", getLocalBounds().reduced (24), juce::Justification::bottomRight);
}
