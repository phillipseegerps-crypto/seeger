#include "PanelBackground.h"
#include "Lettering.h"

PanelBackground::PanelBackground()
{
    setInterceptsMouseClicks (false, false);
    setBufferedToImage (true); // nur bei Groessenaenderung neu rendern
}

void PanelBackground::paint (juce::Graphics& g)
{
    using namespace theme;
    const auto all = getLocalBounds().toFloat();

    paintPanel (g, all.reduced ((float) cheekWidth, 0.0f));
    paintWood (g, all.withWidth ((float) cheekWidth), 0x5eed1234u);
    paintWood (g, all.withLeft (all.getRight() - (float) cheekWidth), 0x0ddba11u);

    // Helle Kopf- und Fussleiste
    const auto inner = all.reduced ((float) cheekWidth, 0.0f);
    for (auto strip : { inner.withHeight (66.0f), inner.withTop (inner.getBottom() - 20.0f) })
    {
        g.setGradientFill (juce::ColourGradient (headerLight.brighter (0.06f), strip.getX(), strip.getY(),
                                                 headerLight.darker (0.08f), strip.getX(), strip.getBottom(), false));
        g.fillRect (strip);
    }
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRect (inner.getX(), 66.0f, inner.getWidth(), 1.5f);

    paintSection (g, area::modulator, "MODULATOR", field::oscillator, 1);
    paintSection (g, area::lfo, "MODULATION", field::modulation, 1);
    paintSection (g, area::bands, "SPECTRUM", field::filter, 2);
    paintSection (g, area::carrier, "CARRIER", field::mixer, 1);
    paintSection (g, area::output, "OUTPUT", field::amp, 0);

    // Signalfluss: Modulator -> Spektrum <- Traeger, Spektrum -> Ausgang
    g.setColour (boneDim);
    auto arrow = [&g] (float x, float y, bool right)
    {
        juce::Path p;
        if (right) p.addTriangle (x - 3.0f, y - 3.5f, x - 3.0f, y + 3.5f, x + 2.5f, y);
        else       p.addTriangle (x + 3.0f, y - 3.5f, x + 3.0f, y + 3.5f, x - 2.5f, y);
        g.fillPath (p);
    };
    arrow ((float) area::bands.getX() - 4.0f, (float) area::bands.getY() + 12.0f, true);
    arrow ((float) area::carrier.getX() - 4.0f, (float) area::carrier.getY() + 12.0f, false);

    // Frequenzskala unter den Fadern (Mittenfrequenzen bei 10 Baendern)
    {
        const char* freqs[] { "100", "163", "265", "431", "701", "1.1K", "1.9K", "3.0K", "4.9K", "8.0K" };
        for (int i = 0; i < 10; ++i)
        {
            const float cx = (float) (area::bands.getX() + bandsLayout::centreX (i));
            const float y = (float) (area::bands.getY() + bandsLayout::faderTop + bandsLayout::faderHeight + 6);
            lettering::draw (g, freqs[i], { cx - 30.0f, y, 60.0f, 10.0f }, 5.6f, juce::Justification::centred, boneDim, 0.95f, 0.16f);
        }
    }

    for (const auto& [r, text] : engravings)
        lettering::draw (g, text, r.toFloat(), 6.5f, juce::Justification::centred, boneDim, 1.0f, 0.22f);

    // Schrauben in den Panelecken
    paintScrew (g, { 54.0f, 14.0f }, 0.4f);
    paintScrew (g, { 1426.0f, 14.0f }, 1.3f);
    paintScrew (g, { 54.0f, 890.0f }, 2.1f);
    paintScrew (g, { 1426.0f, 890.0f }, 0.9f);

    paintLogo (g);
    paintBadge (g);
}

void PanelBackground::paintPanel (juce::Graphics& g, juce::Rectangle<float> a)
{
    using namespace theme;
    g.setGradientFill (juce::ColourGradient (panelLight, a.getX(), a.getY(), panelDark, a.getX(), a.getBottom(), false));
    g.fillRect (a);

    // Feine matte Koernung (deterministisch)
    juce::Random rng (0x2a2b2d);
    for (int i = 0; i < 5200; ++i)
    {
        const float x = a.getX() + rng.nextFloat() * a.getWidth();
        const float y = a.getY() + rng.nextFloat() * a.getHeight();
        g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.025f + 0.02f * rng.nextFloat()));
        g.fillRect (x, y, 1.0f, 1.0f);
    }

    // Kanten: leichte Fase
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawLine (a.getX(), a.getY() + 0.5f, a.getRight(), a.getY() + 0.5f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.drawLine (a.getX(), a.getBottom() - 0.5f, a.getRight(), a.getBottom() - 0.5f, 1.0f);
    g.drawLine (a.getX() + 0.5f, a.getY(), a.getX() + 0.5f, a.getBottom(), 1.0f);
    g.drawLine (a.getRight() - 0.5f, a.getY(), a.getRight() - 0.5f, a.getBottom(), 1.0f);
}

void PanelBackground::paintWood (juce::Graphics& g, juce::Rectangle<float> a, juce::uint32 seed)
{
    // Raeuchereiche: dunkles, warmes Braun, feine Laengsmaserung + helle Markstrahlen ("Spiegel")
    juce::Random rng ((juce::int64) seed);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a3423), a.getX(), a.getY(),
                                             juce::Colour (0xff2a1c12), a.getRight(), a.getBottom(), false));
    g.fillRect (a);

    // Breite, weiche Farbbaender (Spaet-/Fruehholz)
    for (int i = 0; i < 9; ++i)
    {
        const float x = a.getX() + rng.nextFloat() * a.getWidth();
        const float w = 2.0f + rng.nextFloat() * 6.0f;
        g.setColour (juce::Colour (rng.nextBool() ? 0xff1a110a : 0xff5e4430).withAlpha (0.25f));
        g.fillRect (x, a.getY(), w, a.getHeight());
    }

    // Jahresringe als leicht wellige Laengslinien
    for (int i = 0; i < 90; ++i)
    {
        const float x0 = a.getX() + rng.nextFloat() * a.getWidth();
        const float amp = 0.6f + rng.nextFloat() * 2.2f;
        const float freq = 0.004f + rng.nextFloat() * 0.012f;
        const float phase = rng.nextFloat() * 6.28f;
        juce::Path line;
        for (float y = a.getY(); y <= a.getBottom(); y += 6.0f)
        {
            const float x = x0 + amp * std::sin (y * freq + phase) + 0.6f * std::sin (y * freq * 5.3f + phase * 2.0f);
            if (y == a.getY()) line.startNewSubPath (x, y); else line.lineTo (x, y);
        }
        const bool dark = rng.nextFloat() < 0.7f;
        g.setColour ((dark ? juce::Colour (0xff150d07) : juce::Colour (0xff5b4330)).withAlpha (0.18f + 0.3f * rng.nextFloat()));
        g.strokePath (line, juce::PathStrokeType (0.5f + rng.nextFloat() * 1.3f));
    }

    // Markstrahlen: kurze, helle Flecken quer zur Faser (typisch fuer Eiche)
    for (int i = 0; i < 55; ++i)
    {
        const float x = a.getX() + rng.nextFloat() * a.getWidth();
        const float y = a.getY() + rng.nextFloat() * a.getHeight();
        const float len = 2.0f + rng.nextFloat() * 7.0f;
        g.setColour (juce::Colour (0xff7a5c40).withAlpha (0.12f + 0.18f * rng.nextFloat()));
        g.fillEllipse (x, y, len * 0.45f, len);
    }

    // Lack: seitliches Glanzlicht und dunkle Kanten
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.07f), a.getCentreX(), a.getY(),
                                             juce::Colours::transparentWhite, a.getRight(), a.getY(), false));
    g.fillRect (a);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawRect (a, 1.0f);
}

void PanelBackground::paintSection (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title,
                                    juce::Colour colour, int jackStrips)
{
    using namespace theme;
    const auto r = area.toFloat();

    // Farbfeld mit leichtem Verlauf und Schatten
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 5.0f);
    g.setGradientFill (juce::ColourGradient (colour.brighter (0.10f), r.getX(), r.getY(),
                                             colour.darker (0.12f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 5.0f);

    // Buchsenleiste(n) unten, etwas dunkler abgesetzt
    for (int i = 0; i < jackStrips; ++i)
    {
        const auto strip = r.withTop (r.getBottom() - (float) (jackStrip * (i + 1))).withHeight ((float) jackStrip);
        g.setColour (colour.darker (0.55f).withAlpha (0.85f));
        g.fillRoundedRectangle (strip.reduced (5.0f, 4.0f), 4.0f);
    }

    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);

    lettering::draw (g, title, { r.getX() + 10.0f, r.getY() + 5.0f, r.getWidth() - 20.0f, 12.0f }, 8.0f,
                     juce::Justification::left, bone, 1.25f, 0.24f);
}

void PanelBackground::paintScrew (juce::Graphics& g, juce::Point<float> c, float angle)
{
    const auto r = juce::Rectangle<float> (9.0f, 9.0f).withCentre (c);
    g.setGradientFill (juce::ColourGradient (theme::metalLight, r.getX(), r.getY(),
                                             juce::Colour (0xff2a2a2c), r.getRight(), r.getBottom(), false));
    g.fillEllipse (r);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    const auto d = juce::Point<float> (std::cos (angle), std::sin (angle)) * 3.4f;
    g.drawLine ({ c - d, c + d }, 1.3f);
}

void PanelBackground::paintLogo (juce::Graphics& g)
{
    using namespace theme;
    // Schriftzug: eigene Monoline-Versalien, graviert (Schatten + Bone-White), Kupferlinie darunter
    const juce::String a, b = "VOUGEODER"; // Ein Wort, Kupfer (a bleibt fuer zweiteilige Schriftzuege)
    const float cap = 20.0f, tr = 0.30f;
    const float x = 72.0f, y = 18.0f;
    const auto stroke = juce::PathStrokeType (2.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    const float gap = a.isEmpty() ? 0.0f : cap * 0.9f;
    const float wa = a.isEmpty() ? 0.0f : lettering::measure (a, cap, tr);
    auto pa = lettering::makePath (a, x, y, cap, tr);
    auto pb = lettering::makePath (b, x + wa + gap, y, cap, tr);

    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.strokePath (pa, stroke, juce::AffineTransform::translation (0.0f, 1.0f));
    g.strokePath (pb, stroke, juce::AffineTransform::translation (0.0f, 1.0f));
    g.setColour (ink);
    g.strokePath (pa, stroke);
    g.setColour (copper.darker (0.25f));
    g.strokePath (pb, stroke);

    const float total = wa + gap + lettering::measure (b, cap, tr);
    g.setColour (copper.withAlpha (0.8f));
    g.fillRect (x, y + cap + 7.0f, total, 1.4f);
    lettering::draw (g, "SEMI-MODULAR SPECTRAL VOCODER", { x, y + cap + 11.0f, total, 10.0f }, 5.5f,
                     juce::Justification::left, ink.withAlpha (0.7f), 0.9f, 0.42f);
}

void PanelBackground::paintBadge (juce::Graphics& g)
{
    using namespace theme;
    // Kleines Metall-Badge unten rechts mit "seeger" in Kleinbuchstaben
    const juce::Rectangle<float> r (1336.0f, 880.5f, 76.0f, 19.0f);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (r.translated (0.0f, 1.5f), 3.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffc58a52), r.getX(), r.getY(),
                                             juce::Colour (0xff7a4a24), r.getRight(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawRoundedRectangle (r.reduced (1.5f), 2.0f, 0.8f);

    const float cap = 12.0f;
    const juce::String text = "seeger";
    const float w = lettering::measure (text, cap, 0.10f);
    // Kleinbuchstaben liegen zwischen 0.4 und 1.0 (g: bis 1.3) der Versalhoehe
    // x-Hoehen-Mitte (0.7 * cap) auf die Badge-Mitte legen, Unterlaenge des g passt in die Hoehe
    const auto path = lettering::makePath (text, r.getCentreX() - w * 0.5f, r.getCentreY() - cap * 0.78f, cap, 0.10f);
    g.setColour (juce::Colour (0xff2a1a0e));
    g.strokePath (path, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
