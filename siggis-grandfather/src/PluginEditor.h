#pragma once

#include "PluginProcessor.h"
#include "gui/Controls.h"
#include "gui/PanelBackground.h"
#include "gui/Patchbay.h"
#include "gui/PresetBar.h"

#include <juce_gui_basics/juce_gui_basics.h>

/** Enthaelt das komplette Panel in Basisgroesse; wird per AffineTransform skaliert. */
class PanelContent final : public juce::Component
{
public:
    explicit PanelContent (SiggisGrandfatherProcessor&);
    void resized() override {}

    void updateIndicators();

    PanelBackground background;
    PresetBar presetBar;
    juce::String shownPresetName;

private:
    Knob& knob (const juce::String& id, const juce::String& label, Knob::Style s, float d,
                juce::Point<int> centre, bool compact = false);
    LeverSwitch& lever (const juce::String& id, const juce::String& label, juce::StringArray positions,
                        juce::Rectangle<int> bounds);

    SiggisGrandfatherProcessor& processor;
    std::vector<std::unique_ptr<ParamControl>> controls;
    std::array<LedButton*, pid::numSteps> gateButtons {};
    Led gateLed, lfoLed;
    std::unique_ptr<Patchbay> patchbay;
    int lastLearnTarget = -2;
};

class SiggisGrandfatherEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SiggisGrandfatherEditor (SiggisGrandfatherProcessor&);
    ~SiggisGrandfatherEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override;

    /** Rendert das Panel offscreen (fuer Entwurfs-PNGs und Doku). */
    juce::Image renderSnapshot (float scale);

private:
    void timerCallback() override;

    SiggisGrandfatherProcessor& processor;
    PanelContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SiggisGrandfatherEditor)
};
