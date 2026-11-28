#pragma once

#include "Theme.h"

class SiggisGrandfatherProcessor;

/** Preset-Browser in der Kopfleiste: < Name >, Speichern, Fenstergroesse. */
class PresetBar final : public juce::Component, private juce::Timer
{
public:
    explicit PresetBar (SiggisGrandfatherProcessor&);
    ~PresetBar() override;

    std::function<void (float)> onScaleChosen;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override { if (shownName != currentName()) repaint(); }
    juce::String currentName() const;
    void step (int delta);
    void showPresetMenu();
    void showScaleMenu();
    void saveAs();
    juce::Array<juce::File> userPresets() const;

    SiggisGrandfatherProcessor& processor;
    juce::Rectangle<int> prevBox, nameBox, nextBox, saveBox, scaleBox;
    juce::String shownName;
    std::unique_ptr<juce::FileChooser> chooser;
};
