#pragma once

#include "Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>

class VougeoderProcessor;

/** Basis fuer alle parametergebundenen Bedienelemente (Attachment, MIDI-Learn-Menue). */
class ParamControl : public juce::Component
{
public:
    ParamControl (VougeoderProcessor& p, const juce::String& paramId, juce::String labelText);
    ~ParamControl() override = default;

    juce::RangedAudioParameter& getParam() noexcept { return param; }
    float getNormalised() const noexcept { return param.convertTo0to1 (value); }

protected:
    /** Rechtsklick-Menue: Default, MIDI-Learn, Zuordnung loeschen. */
    void showContextMenu();
    void setNormalised (float norm, bool asGesture);
    bool isLearning() const;

    VougeoderProcessor& processor;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    juce::String label;
    float value = 0.0f; // Klartextwert
    int paramIndex = -1;
};

/** Drehknopf: grosser Bakelit-Knopf (Hauptparameter) oder kleiner Raendelknopf (Feinparameter). */
class Knob final : public ParamControl
{
public:
    enum class Style { Bakelite, Knurled };

    Knob (VougeoderProcessor& p, const juce::String& paramId, const juce::String& labelText,
          Style s, float diameter);

    void setBipolar (bool b) { bipolar = b; repaint(); }
    void setShowValueAlways (bool b) { showValueAlways = b; repaint(); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    /** Bevorzugte Groesse inkl. Beschriftung. */
    static juce::Rectangle<int> boundsFor (juce::Point<int> centre, float diameter);

private:
    juce::Rectangle<float> knobArea() const;
    void drawBakelite (juce::Graphics&, juce::Rectangle<float>, float angle, bool active);
    void drawKnurled (juce::Graphics&, juce::Rectangle<float>, float angle, bool active);

    Style style;
    float diameter;
    bool bipolar = false, dragging = false, showValueAlways = false;
    float dragNorm = 0.0f;
    juce::Point<float> lastPos;
    int numSteps = 0; // > 0 fuer gerasterte Parameter
};

/** Kippschalter mit 2..6 Positionen, Beschriftung rechts neben jeder Position. */
class LeverSwitch final : public ParamControl
{
public:
    LeverSwitch (VougeoderProcessor& p, const juce::String& paramId, const juce::String& labelText,
                 juce::StringArray positionLabels);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    int numPositions() const { return positions.size(); }
    int currentIndex() const;
    juce::Rectangle<float> switchArea() const;
    float positionY (int index) const;
    void selectIndex (int index);

    juce::StringArray positions;
    float dragStartY = 0.0f;
    int dragStartIndex = 0;
};

/** Kleiner LED-Taster fuer Bool-Parameter (Sequencer-Gates, Retrigger usw.). */
class LedButton final : public ParamControl
{
public:
    LedButton (VougeoderProcessor& p, const juce::String& paramId, const juce::String& labelText);
    void setHighlight (bool h) { if (h != highlight) { highlight = h; repaint(); } }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    bool highlight = false;
};

/** Rein dekorative LED (Gate, LFO, Step). */
class Led final : public juce::Component
{
public:
    void setLevel (float l)
    {
        l = juce::jlimit (0.0f, 1.0f, l);
        if (std::abs (l - level) > 0.02f) { level = l; repaint(); }
    }
    void paint (juce::Graphics&) override;

private:
    float level = 0.0f;
};

/** Senkrechter Bandregler mit 8-Segment-LED-Kette (Huellkurve des Bandes) daneben. */
class Fader final : public ParamControl
{
public:
    Fader (VougeoderProcessor& p, const juce::String& paramId, const juce::String& labelText);

    /** Pegel der Band-Huellkurve 0..1 fuer die LED-Kette. */
    void setMeter (float level);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    juce::Rectangle<float> slot() const;
    float capY (float norm) const;

    float meter = 0.0f, dragNorm = 0.0f, lastY = 0.0f;
    bool dragging = false;
};
