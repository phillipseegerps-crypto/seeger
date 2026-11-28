#include "Patchbay.h"
#include "Lettering.h"
#include "../PluginProcessor.h"

namespace
{
constexpr int jackW = 70, jackH = 46;
constexpr float holeRadius = 11.0f;
} // namespace

// ============================================================================ Jack
Jack::Jack (Patchbay& o, bool isInput, int i) : input (isInput), index (i), owner (o)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Jack::paint (juce::Graphics& g)
{
    using namespace theme;
    const auto c = holeCentre();
    const auto ring = juce::Rectangle<float> (holeRadius * 2.0f, holeRadius * 2.0f).withCentre (c);

    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillEllipse (ring.translated (0.8f, 1.6f));
    juce::Path nut;
    nut.addPolygon (c, 6, holeRadius, 0.0f);
    g.setGradientFill (juce::ColourGradient (metalLight, c.x - 8.0f, c.y - 9.0f, juce::Colour (0xff2a2b2e),
                                             c.x + 8.0f, c.y + 9.0f, false));
    g.fillPath (nut);
    g.setColour (juce::Colour (0xff6e6f73));
    g.drawEllipse (ring.reduced (3.0f), 1.2f);
    g.setColour (juce::Colour (0xff0b0b0c));
    g.fillEllipse (ring.reduced (5.5f));
    if (hot)
    {
        g.setColour (copperHot);
        g.drawEllipse (ring.expanded (2.0f), 1.8f);
    }

    // Beschriftung: Ausgaenge invertiert (Bone-Feld), Eingaenge Bone auf Anthrazit
    const juce::String name = input ? sg::dstNames[(size_t) index] : sg::srcNames[(size_t) index];
    const juce::Rectangle<float> labelArea (2.0f, 29.0f, (float) getWidth() - 4.0f, 9.0f);
    if (input)
    {
        lettering::draw (g, name, labelArea, 5.4f, juce::Justification::centred, bone, 0.95f, 0.14f);
        const int normal = sg::normalledSource[(size_t) index];
        if (normal >= 0)
            lettering::draw (g, juce::String ("N ") + sg::srcNames[(size_t) normal], labelArea.translated (0.0f, 8.5f),
                             4.6f, juce::Justification::centred, copper.withAlpha (0.8f), 0.85f, 0.14f);
    }
    else
    {
        const float w = lettering::measure (name, 5.4f, 0.14f) + 8.0f;
        const auto box = labelArea.withSizeKeepingCentre (w, 9.5f);
        g.setColour (bone);
        g.fillRoundedRectangle (box, 2.0f);
        lettering::draw (g, name, box, 5.4f, juce::Justification::centred, panelDark, 1.0f, 0.14f);
    }
}

void Jack::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        owner.showJackMenu (*this);
        return;
    }
    owner.beginDrag (*this, owner.toParent (e));
}

void Jack::mouseDrag (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
        owner.dragTo (owner.toParent (e));
}

void Jack::mouseUp (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
        owner.endDrag (owner.toParent (e));
}

void Jack::mouseDoubleClick (const juce::MouseEvent&)
{
    if (input)
        owner.removeCable (index);
}

// ============================================================================ CableLayer
CableLayer::CableLayer (Patchbay& o) : owner (o)
{
    setInterceptsMouseClicks (false, false);
}

void CableLayer::startSwing (int dst, float amount)
{
    swing[(size_t) dst] = { amount, 0.0f };
    if (! isTimerRunning()) startTimerHz (60);
}

void CableLayer::timerCallback()
{
    // Gedaempfte Feder: das Kabel schwingt nach dem Einstecken kurz nach
    constexpr float dt = 1.0f / 60.0f, k = 90.0f, damping = 5.0f;
    bool moving = false;
    for (auto& s : swing)
    {
        const float acc = -k * s.offset - damping * s.velocity;
        s.velocity += acc * dt;
        s.offset += s.velocity * dt;
        if (std::abs (s.offset) < 0.15f && std::abs (s.velocity) < 0.3f)
            s = {};
        else
            moving = true;
    }
    repaint();
    if (! moving) stopTimer();
}

void CableLayer::drawCable (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b, juce::Colour colour,
                            float sagOffset, bool plugA, bool plugB)
{
    const float dist = a.getDistanceFrom (b);
    const float sag = 22.0f + 0.32f * dist + sagOffset;
    juce::Path p;
    p.startNewSubPath (a);
    p.cubicTo (a.translated (0.0f, sag), b.translated (0.0f, sag), b);

    const juce::PathStrokeType stroke (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.strokePath (p, stroke, juce::AffineTransform::translation (2.0f, 4.0f));
    g.setColour (colour.darker (0.45f));
    g.strokePath (p, juce::PathStrokeType (6.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (colour);
    g.strokePath (p, stroke);
    g.setColour (colour.brighter (0.6f).withAlpha (0.55f));
    g.strokePath (p, juce::PathStrokeType (1.3f), juce::AffineTransform::translation (-0.9f, -1.1f));

    auto plug = [&g, colour] (juce::Point<float> c)
    {
        const auto r = juce::Rectangle<float> (15.0f, 15.0f).withCentre (c);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillEllipse (r.translated (1.0f, 2.0f));
        g.setGradientFill (juce::ColourGradient (colour.brighter (0.3f), r.getX(), r.getY(), colour.darker (0.6f),
                                                 r.getRight(), r.getBottom(), false));
        g.fillEllipse (r);
        g.setColour (juce::Colour (0xffc9cacd));
        g.fillEllipse (r.reduced (4.5f));
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawEllipse (r, 0.8f);
    };
    if (plugA) plug (a);
    if (plugB) plug (b);
}

void CableLayer::paint (juce::Graphics& g)
{
    auto& proc = owner.getProcessor();
    const auto& patch = proc.getPatch();
    for (int d = 0; d < sg::numDst; ++d)
    {
        const int s = patch.sourceFor (sg::Dst (d));
        if (s < 0) continue;
        drawCable (g, owner.jackCentre (false, s), owner.jackCentre (true, d),
                   juce::Colour (proc.getCableColour (sg::Dst (d))), swing[(size_t) d].offset, true, true);
    }

    const auto& drag = owner.getDrag();
    if (drag.active)
    {
        const auto anchor = owner.jackCentre (! drag.anchoredAtOutput, drag.anchorIndex);
        drawCable (g, anchor, drag.pos, drag.colour, 0.0f, true, true);
    }
}

// ============================================================================ Patchbay
Patchbay::Patchbay (SiggisGrandfatherProcessor& p, juce::Component& par, juce::Rectangle<int> area)
    : processor (p), parent (par)
{
    // Spalten: Eingaenge links, Ausgaenge rechts; 12 Reihen
    for (int i = 0; i < sg::numDst; ++i)
    {
        auto j = std::make_unique<Jack> (*this, true, i);
        j->setBounds (area.getX() + 42 - jackW / 2, area.getY() + 46 + i * 51, jackW, jackH);
        parent.addAndMakeVisible (*j);
        inputs.push_back (std::move (j));
    }
    for (int i = 0; i < sg::numSrc; ++i)
    {
        auto j = std::make_unique<Jack> (*this, false, i);
        j->setBounds (area.getX() + 114 - jackW / 2, area.getY() + 46 + i * 51, jackW, jackH);
        parent.addAndMakeVisible (*j);
        outputs.push_back (std::move (j));
    }

    layer = std::make_unique<CableLayer> (*this);
    layer->setBounds (parent.getLocalBounds());
    parent.addAndMakeVisible (*layer); // zuletzt hinzugefuegt -> oberste Ebene
}

juce::Point<float> Patchbay::jackCentre (bool input, int index) const
{
    const auto& list = input ? inputs : outputs;
    return list[(size_t) index]->getPosition().toFloat() + Jack::holeCentre();
}

Jack* Patchbay::jackAt (juce::Point<float> pos) const
{
    for (const auto* list : { &inputs, &outputs })
        for (const auto& j : *list)
            if (jackCentre (j->input, j->index).getDistanceFrom (pos) < holeRadius + 6.0f)
                return j.get();
    return nullptr;
}

juce::Colour Patchbay::nextColour()
{
    constexpr int n = (int) std::size (sgpresets::cableColours);
    return juce::Colour (sgpresets::cableColours[(size_t) (colourIndex++ % n)]);
}

void Patchbay::beginDrag (Jack& from, juce::Point<float> pos)
{
    drag = {};
    drag.pos = pos;
    if (! from.input)
    {
        drag = { true, true, from.index, nextColour(), pos };
    }
    else if (processor.getPatch().isPatched (sg::Dst (from.index)))
    {
        // Kabel aus dem Eingang ziehen: es haengt weiter am Ausgang
        const int src = processor.getPatch().sourceFor (sg::Dst (from.index));
        drag = { true, true, src, juce::Colour (processor.getCableColour (sg::Dst (from.index))), pos };
        processor.disconnectCable (sg::Dst (from.index));
    }
    else
    {
        drag = { true, false, from.index, nextColour(), pos };
    }
    layer->repaint();
}

void Patchbay::dragTo (juce::Point<float> pos)
{
    if (! drag.active) return;
    drag.pos = pos;
    auto* target = jackAt (pos);
    for (const auto* list : { &inputs, &outputs })
        for (const auto& j : *list)
        {
            const bool hot = j.get() == target && j->input == drag.anchoredAtOutput;
            if (j->hot != hot) { j->hot = hot; j->repaint(); }
        }
    layer->repaint();
}

void Patchbay::endDrag (juce::Point<float> pos)
{
    if (! drag.active) return;
    if (auto* target = jackAt (pos))
    {
        if (drag.anchoredAtOutput && target->input)
        {
            processor.connectCable (sg::Dst (target->index), sg::Src (drag.anchorIndex), drag.colour.getARGB());
            layer->startSwing (target->index, 28.0f);
        }
        else if (! drag.anchoredAtOutput && ! target->input)
        {
            processor.connectCable (sg::Dst (drag.anchorIndex), sg::Src (target->index), drag.colour.getARGB());
            layer->startSwing (drag.anchorIndex, 28.0f);
        }
    }
    drag = {};
    for (const auto* list : { &inputs, &outputs })
        for (const auto& j : *list)
            if (j->hot) { j->hot = false; j->repaint(); }
    lastFingerprint = patchFingerprint();
    layer->repaint();
}

void Patchbay::removeCable (int dst)
{
    processor.disconnectCable (sg::Dst (dst));
    lastFingerprint = patchFingerprint();
    layer->repaint();
}

void Patchbay::showJackMenu (Jack& jack)
{
    if (! jack.input || ! processor.getPatch().isPatched (sg::Dst (jack.index)))
        return;

    juce::PopupMenu m;
    m.addSectionHeader (juce::String ("Kabel an ") + sg::dstNames[(size_t) jack.index]);
    const char* names[] { "Kupfer", "Bone", "Gruen", "Blau", "Rot", "Schwarz" };
    for (int i = 0; i < (int) std::size (sgpresets::cableColours); ++i)
        m.addColouredItem (i + 1, names[i], juce::Colour (sgpresets::cableColours[(size_t) i]));
    m.addSeparator();
    m.addItem (100, "Kabel entfernen");

    const int dst = jack.index;
    juce::Component::SafePointer<juce::Component> alive (&parent);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&jack), [this, dst, alive] (int r)
    {
        if (alive == nullptr) return; // Editor wurde inzwischen geschlossen
        if (r >= 1 && r <= (int) std::size (sgpresets::cableColours))
            processor.setCableColour (sg::Dst (dst), sgpresets::cableColours[(size_t) r - 1]);
        else if (r == 100)
            processor.disconnectCable (sg::Dst (dst));
        lastFingerprint = patchFingerprint();
        layer->repaint();
    });
}

juce::int64 Patchbay::patchFingerprint() const
{
    juce::int64 h = 1469598103934665603LL;
    for (int d = 0; d < sg::numDst; ++d)
    {
        const int s = processor.getPatch().sourceFor (sg::Dst (d));
        h = (h ^ (s + 2)) * 1099511628211LL;
        if (s >= 0)
            h = (h ^ (juce::int64) processor.getCableColour (sg::Dst (d))) * 1099511628211LL;
    }
    return h;
}

void Patchbay::refreshIfChanged()
{
    const auto fp = patchFingerprint();
    if (fp != lastFingerprint)
    {
        lastFingerprint = fp;
        layer->repaint();
    }
}
