#include "Controls.h"
#include "Lettering.h"
#include "../PluginProcessor.h"

namespace
{
constexpr float startAngle = -2.356194f; // -135 Grad (0 = 12 Uhr, im Uhrzeigersinn)
constexpr float endAngle   =  2.356194f;
constexpr float normalDragPixels = 240.0f;  // Pixel fuer vollen Regelweg
constexpr float fineDragPixels   = 2400.0f; // mit Shift: 10x feiner

juce::Point<float> polar (juce::Point<float> c, float radius, float angle)
{
    return { c.x + radius * std::sin (angle), c.y - radius * std::cos (angle) };
}

juce::Font valueFont (float h) { return juce::FontOptions (h, juce::Font::plain); }
} // namespace

// ============================================================================ ParamControl
ParamControl::ParamControl (VougeoderProcessor& p, const juce::String& paramId, juce::String labelText)
    : processor (p),
      param (*p.apvts.getParameter (paramId)),
      attachment (param, [this] (float v) { value = v; repaint(); }, nullptr),
      label (std::move (labelText))
{
    paramIndex = param.getParameterIndex();
    attachment.sendInitialUpdate();
    setRepaintsOnMouseActivity (false);
}

void ParamControl::setNormalised (float norm, bool asGesture)
{
    const float plain = param.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, norm));
    if (asGesture)
        attachment.setValueAsPartOfGesture (plain);
    else
        attachment.setValueAsCompleteGesture (plain);
}

bool ParamControl::isLearning() const
{
    return processor.getMidiLearnTarget() == paramIndex;
}

void ParamControl::showContextMenu()
{
    juce::PopupMenu m;
    const int cc = processor.getLearnedCc (paramIndex);
    m.addSectionHeader (param.getName (64));
    m.addItem (1, "Auf Default zuruecksetzen");
    m.addSeparator();
    m.addItem (2, isLearning() ? "MIDI-Learn abbrechen" : "MIDI-Learn (naechsten CC bewegen)");
    if (cc >= 0)
        m.addItem (3, "MIDI-Zuordnung loeschen (CC " + juce::String (cc) + ")");

    juce::Component::SafePointer<ParamControl> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r)
    {
        if (safe == nullptr) return;
        auto& self = *safe;
        if (r == 1)
            self.attachment.setValueAsCompleteGesture (self.param.convertFrom0to1 (self.param.getDefaultValue()));
        else if (r == 2)
        {
            if (self.isLearning()) self.processor.cancelMidiLearn();
            else                   self.processor.startMidiLearn (self.paramIndex);
        }
        else if (r == 3)
            self.processor.clearMidiLearn (self.paramIndex);
        self.repaint();
    });
}

// ============================================================================ Knob
Knob::Knob (VougeoderProcessor& p, const juce::String& paramId, const juce::String& labelText,
            Style s, float d)
    : ParamControl (p, paramId, labelText), style (s), diameter (d)
{
    if (param.isDiscrete() || dynamic_cast<juce::AudioParameterBool*> (&param) != nullptr)
        numSteps = param.getNumSteps();
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

juce::Rectangle<int> Knob::boundsFor (juce::Point<int> centre, float d)
{
    const int w = juce::jmax (64, int (d) + 24);
    const int h = int (d) + 16 + 32; // Platz fuer Name + ggf. Wertzeile
    return { centre.x - w / 2, centre.y - int (d * 0.5f) - 8, w, h };
}

juce::Rectangle<float> Knob::knobArea() const
{
    const float cx = float (getWidth()) * 0.5f;
    return { cx - diameter * 0.5f, 8.0f, diameter, diameter };
}

void Knob::paint (juce::Graphics& g)
{
    const auto area = knobArea();
    const auto c = area.getCentre();
    const float r = diameter * 0.5f;
    const float norm = getNormalised();
    const float angle = startAngle + norm * (endAngle - startAngle);
    const bool active = dragging || isMouseOverOrDragging();
    const bool learning = isLearning();

    // Skala
    const int ticks = numSteps > 1 && numSteps <= 16 ? numSteps : 11;
    for (int i = 0; i < ticks; ++i)
    {
        const float t = float (i) / float (ticks - 1);
        const float a = startAngle + t * (endAngle - startAngle);
        const bool major = i == 0 || i == ticks - 1 || (bipolar && i == ticks / 2);
        g.setColour (major ? theme::boneDim : theme::boneFaint);
        g.drawLine ({ polar (c, r + 2.5f, a), polar (c, r + (major ? 7.0f : 5.0f), a) }, major ? 1.4f : 1.0f);
    }
    // Aktueller Wert als Kupfer-Bogen bei Bedienung
    if (active || learning)
    {
        juce::Path arc;
        const float from = bipolar ? 0.0f : startAngle;
        arc.addCentredArc (c.x, c.y, r + 4.5f, r + 4.5f, 0.0f, from, angle, true);
        g.setColour (learning ? theme::copperHot : theme::copper);
        g.strokePath (arc, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    if (style == Style::Bakelite) drawBakelite (g, area, angle, active);
    else                          drawKnurled (g, area, angle, active);

    // Beschriftung bzw. Wert
    auto text = getLocalBounds().toFloat().withTop (area.getBottom() + 5.0f);
    if (showValueAlways)
    {
        // Gerasterte Waehler: Name + aktueller Wert darunter (Kupfer)
        lettering::draw (g, label, text.withHeight (12.0f), 7.0f, juce::Justification::centred, theme::bone, 1.05f);
        g.setColour (active ? theme::copperHot : theme::copper);
        g.setFont (valueFont (11.0f));
        g.drawText (param.getCurrentValueAsText(), text.withTrimmedTop (12.0f).withHeight (14.0f),
                    juce::Justification::centredTop, false);
    }
    else if (active)
    {
        g.setColour (theme::copperHot);
        g.setFont (valueFont (11.0f));
        g.drawText (param.getCurrentValueAsText(), text.withHeight (14.0f), juce::Justification::centredTop, false);
    }
    else
    {
        lettering::draw (g, label, text.withHeight (12.0f), 7.0f, juce::Justification::centred, theme::bone, 1.05f);
    }
    if (learning)
    {
        g.setColour (theme::copperHot);
        g.drawEllipse (area.expanded (8.0f), 1.2f);
    }
}

void Knob::drawBakelite (juce::Graphics& g, juce::Rectangle<float> area, float angle, bool active)
{
    const auto c = area.getCentre();
    const float r = area.getWidth() * 0.5f;

    // Schlagschatten
    for (int i = 4; i > 0; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.09f));
        g.fillEllipse (area.translated (1.5f, 2.5f).expanded (float (i)));
    }

    // Geriffelter Rand (18 Riefen)
    juce::Path body;
    constexpr int pts = 144;
    for (int i = 0; i <= pts; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * float (i) / float (pts);
        const float rr = r * (1.0f - 0.035f * (0.5f + 0.5f * std::cos (18.0f * a)));
        const auto p = polar (c, rr, a);
        if (i == 0) body.startNewSubPath (p); else body.lineTo (p);
    }
    body.closeSubPath();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a2f27), c.x - r * 0.5f, c.y - r * 0.6f,
                                             juce::Colour (0xff0b0907), c.x + r * 0.6f, c.y + r * 0.8f, true));
    g.fillPath (body);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.strokePath (body, juce::PathStrokeType (1.0f));

    // Kappe
    const float cr = r * 0.74f;
    const auto cap = juce::Rectangle<float> (cr * 2.0f, cr * 2.0f).withCentre (c);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3b3029), c.x - cr * 0.6f, c.y - cr * 0.7f,
                                             theme::bakelite, c.x + cr * 0.5f, c.y + cr * 0.7f, false));
    g.fillEllipse (cap);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawEllipse (cap.reduced (0.5f), 1.0f);
    // Glanzlicht
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.13f), c.x - cr * 0.35f, c.y - cr * 0.55f,
                                             juce::Colours::transparentWhite, c.x, c.y, true));
    g.fillEllipse (cap.reduced (cr * 0.15f).translated (-cr * 0.12f, -cr * 0.18f));

    // Zeiger
    g.setColour (active ? theme::copperHot : theme::bone);
    g.drawLine ({ polar (c, r * 0.22f, angle), polar (c, r * 0.92f, angle) }, juce::jmax (2.0f, r * 0.09f));
}

void Knob::drawKnurled (juce::Graphics& g, juce::Rectangle<float> area, float angle, bool active)
{
    const auto c = area.getCentre();
    const float r = area.getWidth() * 0.5f;

    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (area.translated (1.0f, 2.0f));

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6a6b70), c.x - r * 0.6f, c.y - r * 0.8f,
                                             juce::Colour (0xff1d1e20), c.x + r * 0.6f, c.y + r * 0.8f, false));
    g.fillEllipse (area);

    // Raendelung
    constexpr int ridges = 40;
    for (int i = 0; i < ridges; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * float (i) / float (ridges) + angle;
        g.setColour (i % 2 == 0 ? juce::Colours::black.withAlpha (0.5f) : juce::Colours::white.withAlpha (0.12f));
        g.drawLine ({ polar (c, r * 0.80f, a), polar (c, r * 0.99f, a) }, 1.0f);
    }

    const float cr = r * 0.74f;
    const auto cap = juce::Rectangle<float> (cr * 2.0f, cr * 2.0f).withCentre (c);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff47484c), c.x, c.y - cr,
                                             juce::Colour (0xff252629), c.x, c.y + cr, false));
    g.fillEllipse (cap);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawEllipse (cap, 0.8f);

    g.setColour (active ? theme::copperHot : theme::bone);
    g.drawLine ({ polar (c, r * 0.15f, angle), polar (c, r * 0.78f, angle) }, juce::jmax (1.6f, r * 0.12f));
}

void Knob::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        showContextMenu();
        return;
    }
    dragging = true;
    dragNorm = getNormalised();
    lastPos = e.position;
    attachment.beginGesture();
    repaint();
}

void Knob::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const float pixels = e.mods.isShiftDown() ? fineDragPixels : normalDragPixels;
    const float delta = (lastPos.y - e.position.y) + (e.position.x - lastPos.x) * 0.25f;
    lastPos = e.position;
    dragNorm = juce::jlimit (0.0f, 1.0f, dragNorm + delta / pixels * (numSteps > 1 ? 1.6f : 1.0f));

    float target = dragNorm;
    if (numSteps > 1)
        target = std::round (dragNorm * float (numSteps - 1)) / float (numSteps - 1);
    if (std::abs (target - getNormalised()) > 1.0e-6f)
        setNormalised (target, true);
}

void Knob::mouseUp (const juce::MouseEvent&)
{
    if (! dragging) return;
    dragging = false;
    attachment.endGesture();
    repaint();
}

void Knob::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    attachment.setValueAsCompleteGesture (param.convertFrom0to1 (param.getDefaultValue()));
}

void Knob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const float step = numSteps > 1 ? 1.0f / float (numSteps - 1) * (w.deltaY > 0 ? 1.0f : -1.0f)
                                    : w.deltaY * (e.mods.isShiftDown() ? 0.01f : 0.08f);
    setNormalised (getNormalised() + step, false);
}

// ============================================================================ LeverSwitch
LeverSwitch::LeverSwitch (VougeoderProcessor& p, const juce::String& paramId,
                          const juce::String& labelText, juce::StringArray positionLabels)
    : ParamControl (p, paramId, labelText), positions (std::move (positionLabels))
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

int LeverSwitch::currentIndex() const
{
    return juce::jlimit (0, numPositions() - 1, juce::roundToInt (getNormalised() * float (numPositions() - 1)));
}

juce::Rectangle<float> LeverSwitch::switchArea() const
{
    return getLocalBounds().toFloat().withTrimmedTop (16.0f);
}

float LeverSwitch::positionY (int index) const
{
    const auto a = switchArea();
    const float spacing = juce::jmin (17.0f, (a.getHeight() - 8.0f) / float (juce::jmax (1, numPositions() - 1) + 1));
    const float total = spacing * float (numPositions() - 1);
    return a.getCentreY() - total * 0.5f + spacing * float (index);
}

void LeverSwitch::selectIndex (int index)
{
    index = juce::jlimit (0, numPositions() - 1, index);
    if (index != currentIndex())
        setNormalised (float (index) / float (juce::jmax (1, numPositions() - 1)), false);
}

void LeverSwitch::paint (juce::Graphics& g)
{
    const auto a = switchArea();
    const int cur = currentIndex();
    const juce::Point<float> pivot (14.0f, a.getCentreY());

    lettering::draw (g, label, getLocalBounds().toFloat().withHeight (12.0f), 7.0f,
                     juce::Justification::left, theme::bone, 1.05f);

    // Positionen
    for (int i = 0; i < numPositions(); ++i)
    {
        const float y = positionY (i);
        const bool sel = i == cur;
        g.setColour (sel ? theme::copperHot : theme::boneFaint);
        g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ 36.0f, y }));
        lettering::draw (g, positions[i], { 42.0f, y - 6.0f, a.getWidth() - 42.0f, 12.0f }, 6.5f,
                         juce::Justification::left, sel ? theme::bone : theme::boneDim, 1.0f, 0.16f);
    }

    // Montageplatte + Mutter
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (juce::Rectangle<float> (22.0f, 22.0f).withCentre (pivot.translated (1.0f, 2.0f)));
    g.setGradientFill (juce::ColourGradient (theme::metalLight, pivot.x - 8.0f, pivot.y - 9.0f,
                                             juce::Colour (0xff2b2c2f), pivot.x + 8.0f, pivot.y + 9.0f, false));
    juce::Path nut;
    nut.addPolygon (pivot, 6, 10.5f, juce::MathConstants<float>::pi / 6.0f);
    g.fillPath (nut);
    g.setColour (juce::Colour (0xff151517));
    g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (pivot));

    // Hebel zeigt auf die gewaehlte Position
    const juce::Point<float> target (34.0f, positionY (cur));
    const auto dir = (target - pivot) / juce::jmax (1.0f, target.getDistanceFrom (pivot));
    const juce::Point<float> normal (-dir.y, dir.x);
    const float len = 24.0f;
    const auto tip = pivot + dir * len;
    juce::Path bat;
    bat.startNewSubPath (pivot + normal * 2.6f);
    bat.lineTo (tip + normal * 3.6f);
    bat.lineTo (tip - normal * 3.6f);
    bat.lineTo (pivot - normal * 2.6f);
    bat.closeSubPath();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8d9dc), pivot.x, pivot.y - 4.0f,
                                             juce::Colour (0xff55565a), pivot.x, pivot.y + 6.0f, false));
    g.fillPath (bat);
    g.setColour (juce::Colour (0xffe9e9ea));
    g.fillEllipse (juce::Rectangle<float> (7.6f, 7.6f).withCentre (tip));
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.drawEllipse (juce::Rectangle<float> (7.6f, 7.6f).withCentre (tip), 0.6f);

    if (isLearning())
    {
        g.setColour (theme::copperHot);
        g.drawRoundedRectangle (a.reduced (1.0f), 3.0f, 1.2f);
    }
}

void LeverSwitch::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        showContextMenu();
        return;
    }
    dragStartY = e.position.y;
    dragStartIndex = currentIndex();

    if (e.position.x > 30.0f)
    {
        // Klick auf eine Beschriftung waehlt direkt
        int best = 0;
        for (int i = 1; i < numPositions(); ++i)
            if (std::abs (positionY (i) - e.position.y) < std::abs (positionY (best) - e.position.y))
                best = i;
        selectIndex (best);
    }
    else
    {
        selectIndex ((currentIndex() + 1) % numPositions());
    }
    dragStartIndex = currentIndex();
}

void LeverSwitch::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    const int delta = juce::roundToInt ((e.position.y - dragStartY) / 14.0f);
    selectIndex (dragStartIndex + delta);
}

// ============================================================================ LedButton / Led
LedButton::LedButton (VougeoderProcessor& p, const juce::String& paramId, const juce::String& labelText)
    : ParamControl (p, paramId, labelText)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void LedButton::paint (juce::Graphics& g)
{
    const bool on = getNormalised() > 0.5f;
    auto b = getLocalBounds().toFloat();
    auto led = b.removeFromTop (juce::jmin (12.0f, b.getHeight())).reduced (2.0f, 1.0f);

    if (on)
    {
        g.setColour (theme::copper.withAlpha (0.35f));
        g.fillRoundedRectangle (led.expanded (2.0f), 3.0f);
    }
    g.setGradientFill (juce::ColourGradient (on ? theme::copperHot : theme::copperDim.darker (0.4f), led.getCentreX(), led.getY(),
                                             on ? theme::copper : juce::Colour (0xff1c140d), led.getCentreX(), led.getBottom(), false));
    g.fillRoundedRectangle (led, 2.0f);
    g.setColour (highlight ? theme::bone : juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (led, 2.0f, highlight ? 1.4f : 0.8f);

    if (label.isNotEmpty() && b.getHeight() > 6.0f)
        lettering::draw (g, label, b, 6.0f, juce::Justification::centred, theme::boneDim, 0.95f, 0.14f);
}

void LedButton::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        showContextMenu();
        return;
    }
    setNormalised (getNormalised() > 0.5f ? 0.0f : 1.0f, false);
}

void Led::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (1.0f);
    const auto c = b.getCentre();
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    if (level > 0.02f)
    {
        g.setGradientFill (juce::ColourGradient (theme::copperHot.withAlpha (0.55f * level), c.x, c.y,
                                                 theme::copper.withAlpha (0.0f), c.x + r, c.y, true));
        g.fillEllipse (b);
    }
    const auto core = juce::Rectangle<float> (r, r).withCentre (c);
    g.setColour (theme::copperDim.interpolatedWith (theme::copperHot, level));
    g.fillEllipse (core);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawEllipse (core, 0.7f);
}

// ============================================================================ Fader
namespace
{
constexpr float capHeight = 26.0f, slotTop = 14.0f, slotBottomMargin = 30.0f, ledSegments = 8.0f;
}

Fader::Fader (VougeoderProcessor& p, const juce::String& paramId, const juce::String& labelText)
    : ParamControl (p, paramId, labelText)
{
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

void Fader::setMeter (float level)
{
    level = juce::jlimit (0.0f, 1.0f, level);
    // Neu zeichnen nur, wenn sich die Anzahl leuchtender Segmente sichtbar aendert
    if (std::abs (level - meter) * ledSegments > 0.25f)
    {
        meter = level;
        repaint();
    }
}

juce::Rectangle<float> Fader::slot() const
{
    const float cx = (float) getWidth() * 0.5f - 6.0f;
    return { cx - 3.0f, slotTop, 6.0f, (float) getHeight() - slotTop - slotBottomMargin };
}

float Fader::capY (float norm) const
{
    const auto s = slot();
    const float travel = s.getHeight() - capHeight;
    return s.getY() + (1.0f - norm) * travel; // Oberkante der Kappe
}

void Fader::paint (juce::Graphics& g)
{
    using namespace theme;
    const auto s = slot();
    const float norm = getNormalised();
    const bool active = dragging || isMouseOverOrDragging();
    const bool learning = isLearning();

    // Skala links
    for (int i = 0; i <= 10; ++i)
    {
        const float y = s.getY() + capHeight * 0.5f + (s.getHeight() - capHeight) * float (i) / 10.0f;
        const bool major = i % 5 == 0;
        g.setColour (major ? boneDim : boneFaint);
        g.drawLine (s.getX() - (major ? 11.0f : 8.0f), y, s.getX() - 4.0f, y, major ? 1.3f : 1.0f);
    }

    // Schlitz
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.fillRoundedRectangle (s, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawRoundedRectangle (s.expanded (0.5f), 3.0f, 0.8f);

    // Kupferspur vom unteren Ende bis zur Kappe bei Bedienung
    const float top = capY (norm);
    if (active || learning)
    {
        g.setColour ((learning ? copperHot : copper).withAlpha (0.8f));
        g.fillRoundedRectangle (s.withTop (top + capHeight * 0.5f).reduced (1.5f, 0.0f), 1.5f);
    }

    // Kappe: Bakelit mit Griffrillen und Bone-Markierung
    const juce::Rectangle<float> cap (s.getCentreX() - 15.0f, top, 30.0f, capHeight);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (cap.translated (1.0f, 2.0f), 3.0f);
    g.setGradientFill (juce::ColourGradient (bakelite.brighter (active ? 0.35f : 0.22f), cap.getX(), cap.getY(),
                                             bakelite, cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    for (int i = 1; i <= 3; ++i)
        g.drawLine (cap.getX() + 4.0f, cap.getY() + 4.0f * float (i), cap.getRight() - 4.0f, cap.getY() + 4.0f * float (i), 0.8f);
    g.setColour (bone);
    g.fillRect (cap.getX() + 3.0f, cap.getCentreY() - 0.8f, cap.getWidth() - 6.0f, 1.6f);

    // LED-Kette rechts: Huellkurve des Bandes, unten beginnend
    const float ledX = s.getRight() + 13.0f;
    const float span = s.getHeight() - 8.0f;
    for (int i = 0; i < (int) ledSegments; ++i)
    {
        const float t = (float (i) + 0.5f) / ledSegments;
        const float y = s.getBottom() - 4.0f - t * span;
        const float lit = juce::jlimit (0.0f, 1.0f, meter * ledSegments - float (i));
        const auto r = juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ ledX, y });
        if (lit > 0.05f)
        {
            g.setColour (copperHot.withAlpha (0.35f * lit));
            g.fillEllipse (r.expanded (3.0f));
        }
        g.setColour (copperDim.interpolatedWith (copperHot, lit));
        g.fillEllipse (r);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawEllipse (r, 0.6f);
    }

    // Bandnummer unten
    lettering::draw (g, label, { 0.0f, (float) getHeight() - 22.0f, (float) getWidth(), 12.0f }, 8.0f,
                     juce::Justification::centred, bone, 1.2f);
    if (active)
    {
        g.setColour (copperHot);
        g.setFont (valueFont (10.0f));
        g.drawText (param.getCurrentValueAsText(), juce::Rectangle<float> (0.0f, 0.0f, (float) getWidth(), 12.0f),
                    juce::Justification::centred, false);
    }
}

void Fader::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        showContextMenu();
        return;
    }
    dragging = true;
    dragNorm = getNormalised();
    lastY = e.position.y;
    // Klick neben die Kappe springt dorthin (wie ein Hardware-Fader angefasst)
    const float top = capY (dragNorm);
    if (e.position.y < top || e.position.y > top + capHeight)
    {
        const auto s = slot();
        dragNorm = juce::jlimit (0.0f, 1.0f, 1.0f - (e.position.y - s.getY() - capHeight * 0.5f) / (s.getHeight() - capHeight));
    }
    attachment.beginGesture();
    setNormalised (dragNorm, true);
}

void Fader::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const auto s = slot();
    const float travel = s.getHeight() - capHeight;
    const float dy = e.position.y - lastY;
    lastY = e.position.y;
    dragNorm = juce::jlimit (0.0f, 1.0f, dragNorm - dy / travel * (e.mods.isShiftDown() ? 0.1f : 1.0f));
    setNormalised (dragNorm, true);
}

void Fader::mouseUp (const juce::MouseEvent&)
{
    if (! dragging) return;
    dragging = false;
    attachment.endGesture();
    repaint();
}

void Fader::mouseDoubleClick (const juce::MouseEvent&)
{
    setNormalised (param.getDefaultValue(), false);
}

void Fader::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    setNormalised (getNormalised() + w.deltaY * (e.mods.isShiftDown() ? 0.01f : 0.06f), false);
}
