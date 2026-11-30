#pragma once

#include "Theme.h"

/** Statischer Hintergrund: Holzwangen, Panel, Sektionsrahmen, Titel, Logo, Badge. */
class PanelBackground final : public juce::Component
{
public:
    PanelBackground();
    void paint (juce::Graphics&) override;

    /** Zusaetzliche Gravur-Beschriftungen (z.B. Untergruppen), von aussen registriert. */
    void addEngraving (juce::Rectangle<int> r, juce::String text) { engravings.push_back ({ r, std::move (text) }); }

private:
    void paintWood (juce::Graphics&, juce::Rectangle<float> area, juce::uint32 seed);
    void paintPanel (juce::Graphics&, juce::Rectangle<float> area);
    void paintSection (juce::Graphics&, juce::Rectangle<int> area, const juce::String& title, juce::Colour colour, int jackStrips);
    void paintScrew (juce::Graphics&, juce::Point<float> c, float angle);
    void paintLogo (juce::Graphics&);
    void paintBadge (juce::Graphics&);

    std::vector<std::pair<juce::Rectangle<int>, juce::String>> engravings;
};
