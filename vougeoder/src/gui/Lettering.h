#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/**
    Eigene Monoline-Schrift fuer Panel-Beschriftung und Schriftzug.
    Jede Glyphe ist als Pfad auf einer Versalhoehe von 1.0 definiert und wird
    gestrichen (nicht gefuellt) -> wirkt wie graviert/gesiebdruckt.
    Enthalten: A-Z, 0-9, einige Zeichen, Kleinbuchstaben fuer das "seeger"-Badge.
*/
namespace lettering
{
/** Breite des Textes in Pixeln bei gegebener Versalhoehe. */
float measure (const juce::String& text, float capHeight, float tracking = 0.18f);

/** Baut den Pfad des Textes; (x, baselineTopY) = linke obere Ecke der Versalhoehe. */
juce::Path makePath (const juce::String& text, float x, float y, float capHeight, float tracking = 0.18f);

/** Zeichnet Text zentriert/links/rechts in bounds (vertikal zentriert). */
void draw (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> bounds, float capHeight,
           juce::Justification just, juce::Colour colour, float strokeWidth, float tracking = 0.18f);
} // namespace lettering
