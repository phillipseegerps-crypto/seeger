#pragma once

#include "Theme.h"
#include "../dsp/Patch.h"

class SiggisGrandfatherProcessor;
class Patchbay;

/** Eine 3,5-mm-Buchse der Patchbay. */
class Jack final : public juce::Component
{
public:
    Jack (Patchbay& owner, bool isInput, int index);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    bool hitTest (int x, int y) override;

    /** Mittelpunkt der Buchse in lokalen Koordinaten. */
    static juce::Point<float> holeCentre() { return { 35.0f, 14.0f }; }

    const bool input;
    const int index;
    bool hot = false; // Hervorhebung als Drop-Ziel

private:
    Patchbay& owner;
};

/** Zeichnet alle Kabel ueber dem Panel (faengt keine Mausklicks). */
class CableLayer final : public juce::Component, private juce::Timer
{
public:
    explicit CableLayer (Patchbay& owner);
    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override { return false; }

    void startSwing (int dst, float amount);

private:
    void timerCallback() override;
    void drawCable (juce::Graphics&, juce::Point<float> a, juce::Point<float> b, juce::Colour c, float sagOffset,
                    bool plugA, bool plugB);

    Patchbay& owner;
    struct Swing { float offset = 0.0f, velocity = 0.0f; };
    std::array<Swing, sg::numDst> swing {};
};

/** Verwaltet Buchsen, Kabel-Ziehen und die Verbindung zum Processor. */
class Patchbay
{
public:
    Patchbay (SiggisGrandfatherProcessor& p, juce::Component& parent);

    juce::Point<float> jackCentre (bool input, int index) const;
    SiggisGrandfatherProcessor& getProcessor() { return processor; }

    // Interaktion (aufgerufen von den Buchsen, Koordinaten in Parent-Koordinaten)
    void beginDrag (Jack& from, juce::Point<float> pos);
    void dragTo (juce::Point<float> pos);
    void endDrag (juce::Point<float> pos);
    void showJackMenu (Jack& jack);
    void removeCable (int dst);

    /** Pruefen, ob sich der Kabelzustand (z.B. durch Preset-Wechsel) geaendert hat. */
    void refreshIfChanged();

    struct DragState
    {
        bool active = false;
        bool anchoredAtOutput = true; // Kabel haengt am Ausgang, das freie Ende am Mauszeiger
        int anchorIndex = -1;
        juce::Colour colour;
        juce::Point<float> pos;
    };
    const DragState& getDrag() const { return drag; }
    juce::Component& getParent() { return parent; }
    juce::Point<float> toParent (const juce::MouseEvent& e) const { return e.getEventRelativeTo (&parent).position; }

private:
    Jack* jackAt (juce::Point<float> pos) const;
    juce::Colour nextColour();
    juce::int64 patchFingerprint() const;

    SiggisGrandfatherProcessor& processor;
    juce::Component& parent;
    std::vector<std::unique_ptr<Jack>> inputs, outputs;
    std::unique_ptr<CableLayer> layer;
    DragState drag;
    int colourIndex = 0;
    juce::int64 lastFingerprint = -1;
};
