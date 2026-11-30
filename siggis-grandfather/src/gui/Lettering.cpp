#include "Lettering.h"

#include <functional>
#include <map>

namespace lettering
{
namespace
{
/** Kleiner Pfad-Baukasten in Glyphenkoordinaten (Versalhoehe 1, y nach unten). */
struct G
{
    juce::Path p;
    G& m (float x, float y) { p.startNewSubPath (x, y); return *this; }
    G& l (float x, float y) { p.lineTo (x, y); return *this; }
    G& q (float cx, float cy, float x, float y) { p.quadraticTo (cx, cy, x, y); return *this; }
    G& line (float x1, float y1, float x2, float y2) { return m (x1, y1).l (x2, y2); }
    G& ell (float cx, float cy, float rx, float ry)
    {
        p.addCentredArc (cx, cy, rx, ry, 0.0f, 0.0f, juce::MathConstants<float>::twoPi, true);
        return *this;
    }
    /** Bogen, Winkel in Grad, 0 = 12 Uhr, positiv = im Uhrzeigersinn. */
    G& arc (float cx, float cy, float rx, float ry, float fromDeg, float toDeg, bool newSub = true)
    {
        p.addCentredArc (cx, cy, rx, ry, 0.0f, juce::degreesToRadians (fromDeg), juce::degreesToRadians (toDeg), newSub);
        return *this;
    }
};

struct Glyph
{
    float width;
    juce::Path path;
};

const std::map<juce::juce_wchar, Glyph>& glyphs()
{
    static const std::map<juce::juce_wchar, Glyph> table = []
    {
        std::map<juce::juce_wchar, Glyph> t;
        auto add = [&t] (juce::juce_wchar c, float w, const std::function<void (G&)>& build)
        {
            G g;
            build (g);
            t[c] = { w, g.p };
        };

        add ('A', 0.70f, [] (G& g) { g.m (0, 1).l (0.35f, 0).l (0.70f, 1); g.line (0.12f, 0.64f, 0.58f, 0.64f); });
        add ('B', 0.62f, [] (G& g) {
            g.m (0, 0).l (0, 1);
            g.m (0, 0).l (0.33f, 0).q (0.58f, 0, 0.58f, 0.25f).q (0.58f, 0.49f, 0.33f, 0.49f).l (0, 0.49f);
            g.m (0.33f, 0.49f).q (0.62f, 0.49f, 0.62f, 0.75f).q (0.62f, 1, 0.33f, 1).l (0, 1); });
        add ('C', 0.66f, [] (G& g) { g.arc (0.37f, 0.5f, 0.37f, 0.5f, 42.0f, -222.0f); });
        add ('D', 0.66f, [] (G& g) { g.m (0, 0).l (0, 1).l (0.28f, 1).q (0.66f, 1, 0.66f, 0.5f).q (0.66f, 0, 0.28f, 0).l (0, 0); });
        add ('E', 0.56f, [] (G& g) { g.m (0.56f, 0).l (0, 0).l (0, 1).l (0.56f, 1); g.line (0, 0.5f, 0.46f, 0.5f); });
        add ('F', 0.54f, [] (G& g) { g.m (0.54f, 0).l (0, 0).l (0, 1); g.line (0, 0.5f, 0.44f, 0.5f); });
        add ('G', 0.70f, [] (G& g) {
            g.arc (0.37f, 0.5f, 0.37f, 0.5f, 42.0f, -230.0f);
            g.m (0.42f, 0.56f).l (0.72f, 0.56f).l (0.72f, 0.86f); });
        add ('H', 0.62f, [] (G& g) { g.line (0, 0, 0, 1); g.line (0.62f, 0, 0.62f, 1); g.line (0, 0.5f, 0.62f, 0.5f); });
        add ('I', 0.0f, [] (G& g) { g.line (0, 0, 0, 1); });
        add ('J', 0.48f, [] (G& g) { g.m (0.48f, 0).l (0.48f, 0.7f).q (0.48f, 1, 0.24f, 1).q (0, 1, 0, 0.74f); });
        add ('K', 0.60f, [] (G& g) { g.line (0, 0, 0, 1); g.line (0.6f, 0, 0, 0.62f); g.line (0.2f, 0.46f, 0.62f, 1); });
        add ('L', 0.50f, [] (G& g) { g.m (0, 0).l (0, 1).l (0.5f, 1); });
        add ('M', 0.80f, [] (G& g) { g.m (0, 1).l (0, 0).l (0.4f, 0.66f).l (0.8f, 0).l (0.8f, 1); });
        add ('N', 0.66f, [] (G& g) { g.m (0, 1).l (0, 0).l (0.66f, 1).l (0.66f, 0); });
        add ('O', 0.76f, [] (G& g) { g.ell (0.38f, 0.5f, 0.38f, 0.5f); });
        add ('P', 0.60f, [] (G& g) { g.m (0, 1).l (0, 0).l (0.33f, 0).q (0.60f, 0, 0.60f, 0.27f).q (0.60f, 0.54f, 0.33f, 0.54f).l (0, 0.54f); });
        add ('Q', 0.78f, [] (G& g) { g.ell (0.38f, 0.5f, 0.38f, 0.5f); g.line (0.48f, 0.72f, 0.78f, 1.04f); });
        add ('R', 0.62f, [] (G& g) {
            g.m (0, 1).l (0, 0).l (0.33f, 0).q (0.60f, 0, 0.60f, 0.27f).q (0.60f, 0.54f, 0.33f, 0.54f).l (0, 0.54f);
            g.line (0.30f, 0.54f, 0.62f, 1); });
        add ('S', 0.60f, [] (G& g) {
            g.m (0.57f, 0.13f).q (0.48f, 0, 0.30f, 0).q (0.03f, 0, 0.03f, 0.25f).q (0.03f, 0.47f, 0.30f, 0.5f)
             .q (0.60f, 0.53f, 0.60f, 0.76f).q (0.60f, 1, 0.30f, 1).q (0.09f, 1, 0, 0.86f); });
        add ('T', 0.66f, [] (G& g) { g.line (0, 0, 0.66f, 0); g.line (0.33f, 0, 0.33f, 1); });
        add ('U', 0.62f, [] (G& g) { g.m (0, 0).l (0, 0.68f).q (0, 1, 0.31f, 1).q (0.62f, 1, 0.62f, 0.68f).l (0.62f, 0); });
        add ('V', 0.70f, [] (G& g) { g.m (0, 0).l (0.35f, 1).l (0.70f, 0); });
        add ('W', 0.96f, [] (G& g) { g.m (0, 0).l (0.22f, 1).l (0.48f, 0.34f).l (0.74f, 1).l (0.96f, 0); });
        add ('X', 0.64f, [] (G& g) { g.line (0, 0, 0.64f, 1); g.line (0.64f, 0, 0, 1); });
        add ('Y', 0.66f, [] (G& g) { g.m (0, 0).l (0.33f, 0.5f).l (0.66f, 0); g.line (0.33f, 0.5f, 0.33f, 1); });
        add ('Z', 0.60f, [] (G& g) { g.m (0, 0).l (0.6f, 0).l (0, 1).l (0.6f, 1); });

        add ('0', 0.56f, [] (G& g) { g.ell (0.28f, 0.5f, 0.28f, 0.5f); });
        add ('1', 0.30f, [] (G& g) { g.m (0.02f, 0.2f).l (0.28f, 0).l (0.28f, 1); });
        add ('2', 0.56f, [] (G& g) { g.m (0.01f, 0.22f).q (0.06f, 0, 0.28f, 0).q (0.55f, 0, 0.55f, 0.27f).q (0.55f, 0.46f, 0.30f, 0.66f).l (0, 1).l (0.56f, 1); });
        add ('3', 0.58f, [] (G& g) {
            g.m (0.02f, 0.1f).q (0.12f, 0, 0.28f, 0).q (0.55f, 0, 0.55f, 0.25f).q (0.55f, 0.48f, 0.24f, 0.48f)
             .q (0.58f, 0.48f, 0.58f, 0.75f).q (0.58f, 1, 0.28f, 1).q (0.08f, 1, 0, 0.88f); });
        add ('4', 0.60f, [] (G& g) { g.m (0.46f, 1).l (0.46f, 0).l (0, 0.7f).l (0.6f, 0.7f); });
        add ('5', 0.58f, [] (G& g) {
            g.m (0.55f, 0).l (0.07f, 0).l (0.03f, 0.45f).q (0.13f, 0.38f, 0.28f, 0.38f).q (0.58f, 0.38f, 0.58f, 0.69f)
             .q (0.58f, 1, 0.28f, 1).q (0.08f, 1, 0, 0.88f); });
        add ('6', 0.58f, [] (G& g) {
            g.m (0.52f, 0.06f).q (0.42f, 0, 0.30f, 0).q (0, 0, 0, 0.55f).q (0, 1, 0.30f, 1).q (0.58f, 1, 0.58f, 0.70f)
             .q (0.58f, 0.42f, 0.30f, 0.42f).q (0.08f, 0.42f, 0, 0.60f); });
        add ('7', 0.58f, [] (G& g) { g.m (0, 0).l (0.58f, 0).l (0.2f, 1); });
        add ('8', 0.58f, [] (G& g) { g.ell (0.29f, 0.245f, 0.245f, 0.245f); g.ell (0.29f, 0.745f, 0.29f, 0.255f); });
        add ('9', 0.58f, [] (G& g) {
            g.m (0.06f, 0.94f).q (0.16f, 1, 0.28f, 1).q (0.58f, 1, 0.58f, 0.45f).q (0.58f, 0, 0.28f, 0).q (0, 0, 0, 0.30f)
             .q (0, 0.58f, 0.28f, 0.58f).q (0.50f, 0.58f, 0.58f, 0.40f); });

        add (' ', 0.34f, [] (G&) {});
        add ('\'', 0.0f, [] (G& g) { g.line (0, 0, 0, 0.26f); });
        add ('/', 0.42f, [] (G& g) { g.line (0, 1, 0.42f, 0); });
        add ('-', 0.38f, [] (G& g) { g.line (0, 0.52f, 0.38f, 0.52f); });
        add ('+', 0.50f, [] (G& g) { g.line (0, 0.52f, 0.5f, 0.52f); g.line (0.25f, 0.27f, 0.25f, 0.77f); });
        add ('.', 0.02f, [] (G& g) { g.ell (0.01f, 0.97f, 0.015f, 0.015f); });
        add ('&', 0.66f, [] (G& g) {
            g.m (0.66f, 1).l (0.12f, 0.42f).q (0, 0.3f, 0.04f, 0.16f).q (0.1f, 0, 0.26f, 0).q (0.44f, 0, 0.46f, 0.18f)
             .q (0.47f, 0.34f, 0.24f, 0.5f).q (0, 0.64f, 0.02f, 0.82f).q (0.06f, 1, 0.28f, 1).q (0.52f, 1, 0.64f, 0.66f); });
        add ('%', 0.66f, [] (G& g) { g.line (0.04f, 1, 0.62f, 0); g.ell (0.13f, 0.16f, 0.12f, 0.16f); g.ell (0.53f, 0.84f, 0.12f, 0.16f); });
        add ('>', 0.42f, [] (G& g) { g.m (0, 0.24f).l (0.42f, 0.52f).l (0, 0.80f); });
        add ('<', 0.42f, [] (G& g) { g.m (0.42f, 0.24f).l (0, 0.52f).l (0.42f, 0.80f); });
        add (':', 0.02f, [] (G& g) { g.ell (0.01f, 0.35f, 0.015f, 0.015f); g.ell (0.01f, 0.95f, 0.015f, 0.015f); });
        add ('#', 0.60f, [] (G& g) { g.line (0.2f, 0, 0.12f, 1); g.line (0.48f, 0, 0.40f, 1); g.line (0, 0.33f, 0.6f, 0.33f); g.line (0, 0.67f, 0.6f, 0.67f); });

        // Kleinbuchstaben (x-Hoehe 0.6) fuer das Badge
        add ('s', 0.44f, [] (G& g) {
            g.m (0.42f, 0.5f).q (0.36f, 0.4f, 0.22f, 0.4f).q (0.02f, 0.4f, 0.02f, 0.55f).q (0.02f, 0.69f, 0.22f, 0.7f)
             .q (0.44f, 0.71f, 0.44f, 0.85f).q (0.44f, 1, 0.22f, 1).q (0.06f, 1, 0, 0.91f); });
        add ('e', 0.52f, [] (G& g) {
            g.m (0.02f, 0.70f).l (0.52f, 0.70f).q (0.52f, 0.4f, 0.27f, 0.4f).q (0.02f, 0.4f, 0.02f, 0.70f)
             .q (0.02f, 1, 0.27f, 1).q (0.44f, 1, 0.52f, 0.9f); });
        add ('g', 0.52f, [] (G& g) {
            g.ell (0.25f, 0.70f, 0.25f, 0.30f);
            g.m (0.52f, 0.4f).l (0.52f, 1.08f).q (0.52f, 1.30f, 0.26f, 1.30f).q (0.10f, 1.30f, 0.03f, 1.22f); });
        add ('r', 0.32f, [] (G& g) { g.line (0, 0.4f, 0, 1); g.m (0, 0.62f).q (0.08f, 0.4f, 0.32f, 0.4f); });
        return t;
    }();
    return table;
}

const Glyph* glyphFor (juce::juce_wchar c)
{
    const auto& t = glyphs();
    if (auto it = t.find (c); it != t.end()) return &it->second;
    if (auto it = t.find (juce::CharacterFunctions::toUpperCase (c)); it != t.end()) return &it->second;
    return nullptr;
}
} // namespace

float measure (const juce::String& text, float capHeight, float tracking)
{
    float w = 0.0f;
    int n = 0;
    for (auto c : text)
        if (auto* gl = glyphFor (c)) { w += gl->width; ++n; }
    return (w + float (std::max (0, n - 1)) * tracking) * capHeight;
}

juce::Path makePath (const juce::String& text, float x, float y, float capHeight, float tracking)
{
    juce::Path out;
    float cursor = 0.0f;
    for (auto c : text)
    {
        if (auto* gl = glyphFor (c))
        {
            out.addPath (gl->path, juce::AffineTransform::translation (cursor, 0.0f).scaled (capHeight).translated (x, y));
            cursor += gl->width + tracking;
        }
    }
    return out;
}

void draw (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> bounds, float capHeight,
           juce::Justification just, juce::Colour colour, float strokeWidth, float tracking)
{
    const float w = measure (text, capHeight, tracking);
    float x = bounds.getX();
    if (just.testFlags (juce::Justification::horizontallyCentred)) x = bounds.getCentreX() - w * 0.5f;
    else if (just.testFlags (juce::Justification::right))         x = bounds.getRight() - w;
    const float y = bounds.getCentreY() - capHeight * 0.5f;

    g.setColour (colour);
    g.strokePath (makePath (text, x, y, capHeight, tracking),
                  juce::PathStrokeType (strokeWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
} // namespace lettering
