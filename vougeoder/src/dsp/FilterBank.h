#pragma once

#include "DspCommon.h"

#include <array>

namespace sw
{
/** 2-Pol-Bandpass als TPT-State-Variable-Filter (Zavalishin), auf Spitzenverstaerkung 1 normiert. */
class SvfBandpass
{
public:
    struct Coeffs
    {
        float g = 0.0f, k = 1.0f, h = 1.0f;
    };
    static Coeffs makeCoeffs (float freqHz, float q, float sampleRate) noexcept
    {
        Coeffs c;
        const float f = std::clamp (freqHz, 10.0f, 0.45f * sampleRate);
        c.g = fastTan (pi * f / sampleRate);
        c.k = 1.0f / std::max (q, 0.05f);
        c.h = 1.0f / (1.0f + c.g * (c.g + c.k));
        return c;
    }

    void reset() noexcept { s1 = s2 = 0.0f; }

    float process (float x, const Coeffs& c) noexcept
    {
        const float hp = (x - (c.g + c.k) * s1 - s2) * c.h;
        const float v1 = c.g * hp;
        const float bp = v1 + s1;
        s1 = killDenormal (bp + v1);
        const float v2 = c.g * bp;
        s2 = killDenormal (bp * c.g + s2 + v2);
        return c.k * bp; // normierter Bandpass: Spitze = 1
    }

private:
    float s1 = 0.0f, s2 = 0.0f;
};

/** 4-Pol-Bandpass: zwei gleiche SVF-Stufen in Reihe (steilere Flanken, klassischer Vocoder-Klang). */
class Bandpass4
{
public:
    void reset() noexcept { a.reset(); b.reset(); }
    float process (float x, const SvfBandpass::Coeffs& c) noexcept { return b.process (a.process (x, c), c); }

private:
    SvfBandpass a, b;
};

/** Huellkurvenfolger: Gleichrichtung + asymmetrischer 1-Pol (Attack/Release getrennt). */
class EnvelopeFollower
{
public:
    void setTimes (float attackS, float releaseS, float sampleRate) noexcept
    {
        att = 1.0f - std::exp (-1.0f / (std::max (attackS, 1.0e-4f) * sampleRate));
        rel = 1.0f - std::exp (-1.0f / (std::max (releaseS, 1.0e-4f) * sampleRate));
    }
    void reset() noexcept { env = 0.0f; }
    float process (float x) noexcept
    {
        const float r = std::abs (x);
        env += (r > env ? att : rel) * (r - env);
        env = killDenormal (env);
        return env;
    }
    float value() const noexcept { return env; }

private:
    float att = 0.01f, rel = 0.001f, env = 0.0f;
};

/**
    Kanal-Vocoder: N logarithmisch verteilte Analyse-Baender (Modulator) steuern die Pegel
    von N Synthese-Baendern (Traeger). Die Synthese-Baender lassen sich gegen die Analyse
    verschieben (Spectral Shift), die Huellkurven einfrieren (Hold) und pro Band gewichten.
*/
class FilterBank
{
public:
    static constexpr int maxBands = 20;
    static constexpr float lowestHz = 100.0f, highestHz = 8000.0f;

    void prepare (double sr) noexcept
    {
        sampleRate = float (sr);
        setBandCount (numBands);
        reset();
    }

    void reset() noexcept
    {
        for (int i = 0; i < maxBands; ++i)
        {
            analysis[(size_t) i].reset();
            synthesis[(size_t) i].reset();
            follower[(size_t) i].reset();
            envOut[(size_t) i] = 0.0f;
        }
    }

    /** 10, 16 oder 20 Baender (andere Werte werden auf 4..20 begrenzt). Setzt die Filterzustaende zurueck. */
    void setBandCount (int n) noexcept
    {
        n = std::clamp (n, 4, maxBands);
        const bool changed = n != numBands;
        numBands = n;
        const float ratio = std::pow (highestHz / lowestHz, 1.0f / float (numBands - 1));
        for (int i = 0; i < numBands; ++i)
            centre[(size_t) i] = lowestHz * std::pow (ratio, float (i));
        // Bandbreite einer Stufe so, dass die 4-Pol-Kaskade die Baender etwa lueckenlos abdeckt:
        // Kaskade zweier 2-Pol-BP verengt die -3-dB-Breite um ~0.64.
        const float bwOct = std::log2 (ratio) / 0.64f;
        const float r = std::exp2 (bwOct);
        baseQ = std::sqrt (r) / (r - 1.0f);
        if (changed) reset();
        updateAnalysis();
        updateSynthesis();
    }
    int getBandCount() const noexcept { return numBands; }
    float getCentre (int band) const noexcept { return centre[(size_t) std::clamp (band, 0, maxBands - 1)]; }

    /** Q-Faktor relativ zur lueckenlosen Abdeckung (0.5 = breit/weich, 3 = schmal/resonant). */
    void setResonance (float qScale) noexcept
    {
        qScale = std::clamp (qScale, 0.3f, 6.0f);
        if (std::abs (qScale - resonance) < 1.0e-4f) return;
        resonance = qScale;
        updateAnalysis();
        updateSynthesis();
    }

    /** Verschiebung der Synthese-Baender in Oktaven (-2..+2). Pro Block aufrufen. */
    void setShift (float octaves) noexcept
    {
        octaves = std::clamp (octaves, -2.0f, 2.0f);
        if (std::abs (octaves - shift) < 1.0e-4f) return;
        shift = octaves;
        updateSynthesis();
    }

    void setEnvelopeTimes (float attackS, float releaseS) noexcept
    {
        for (auto& f : follower) f.setTimes (attackS, releaseS, sampleRate);
    }

    /** true: Huellkurven eingefroren (Hold/Freeze). */
    void setHold (bool h) noexcept { hold = h; }

    /** Gewicht pro Band (0..1), z. B. aus den Band-Reglern oder dem Filterbank-Sweep. */
    void setBandGain (int band, float g) noexcept { gain[(size_t) std::clamp (band, 0, maxBands - 1)] = std::max (g, 0.0f); }

    /** Externe Steuerspannung pro Band statt Huellkurve (Filterbank-Modus / Patchbay). < 0 = Huellkurve nutzen. */
    void setBandOverride (int band, float level) noexcept { override_[(size_t) std::clamp (band, 0, maxBands - 1)] = level; }

    /** Stereo-Spreizung: 0 = mono, 1 = Baender abwechselnd hart links/rechts. */
    void setSpread (float s) noexcept
    {
        s = std::clamp (s, 0.0f, 1.0f);
        for (int i = 0; i < maxBands; ++i)
        {
            const float pan = (i % 2 == 0 ? -1.0f : 1.0f) * s; // -1 links .. +1 rechts
            const float a = (pan + 1.0f) * 0.25f * pi;
            panL[(size_t) i] = std::cos (a) * sqrt2;
            panR[(size_t) i] = std::sin (a) * sqrt2;
        }
    }

    /** Ein Sample: Modulator analysieren, Traeger formen. Ergebnis stereo. */
    void process (float modulator, float carrier, float& outL, float& outR) noexcept
    {
        float l = 0.0f, r = 0.0f;
        for (int i = 0; i < numBands; ++i)
        {
            const auto idx = (size_t) i;
            float level;
            if (! hold)
                envOut[idx] = follower[idx].process (analysis[idx].process (modulator, aCoeffs[idx]));
            level = override_[idx] >= 0.0f ? override_[idx] : envOut[idx] * envMakeup;
            // Jedes zweite Band invertiert: benachbarte 4-Pol-Bandpaesse liegen am Uebergang ~180 Grad
            // auseinander und wuerden sich sonst ausloeschen (wie bei Linkwitz-Riley-Weichen).
            const float polarity = (i & 1) ? -1.0f : 1.0f;
            const float y = synthesis[idx].process (carrier, sCoeffs[idx]) * level * gain[idx] * polarity;
            l += y * panL[idx];
            r += y * panR[idx];
        }
        outL = l;
        outR = r;
    }

    /** Huellkurve eines Bandes (fuer Anzeige/Patchbay), normiert auf ca. 0..1 bei Vollaussteuerung. */
    float getEnvelope (int band) const noexcept { return envOut[(size_t) std::clamp (band, 0, maxBands - 1)] * envMakeup; }

private:
    static constexpr float sqrt2 = 1.41421356f;

    void updateAnalysis() noexcept
    {
        for (int i = 0; i < numBands; ++i)
            aCoeffs[(size_t) i] = SvfBandpass::makeCoeffs (centre[(size_t) i], baseQ * resonance, sampleRate);
    }
    void updateSynthesis() noexcept
    {
        const float f = std::exp2 (shift);
        for (int i = 0; i < numBands; ++i)
            sCoeffs[(size_t) i] = SvfBandpass::makeCoeffs (centre[(size_t) i] * f, baseQ * resonance, sampleRate);
    }

    float sampleRate = 48000.0f;
    int numBands = 10;
    float baseQ = 2.0f, resonance = 1.0f, shift = 0.0f;
    bool hold = false;
    // Mittelwert |sin| = 2/pi: Huellkurve eines Vollaussteuerungs-Sinus -> ~1
    static constexpr float envMakeup = 1.5707963f;

    std::array<float, maxBands> centre {};
    std::array<SvfBandpass::Coeffs, maxBands> aCoeffs {}, sCoeffs {};
    std::array<Bandpass4, maxBands> analysis {}, synthesis {};
    std::array<EnvelopeFollower, maxBands> follower {};
    std::array<float, maxBands> envOut {};
    std::array<float, maxBands> gain = [] { std::array<float, maxBands> a {}; a.fill (1.0f); return a; }();
    std::array<float, maxBands> override_ = [] { std::array<float, maxBands> a {}; a.fill (-1.0f); return a; }();
    std::array<float, maxBands> panL = [] { std::array<float, maxBands> a {}; a.fill (1.0f); return a; }();
    std::array<float, maxBands> panR = [] { std::array<float, maxBands> a {}; a.fill (1.0f); return a; }();
};
} // namespace sw
