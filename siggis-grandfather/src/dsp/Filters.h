#pragma once

#include "DspCommon.h"

namespace sg
{
/** Bilineare Vorverzerrung g = tan(pi * fc / fs) mit Begrenzung knapp unter Nyquist. */
inline float prewarp (float cutoffHz, float sampleRate) noexcept
{
    const float fc = std::clamp (cutoffHz, 5.0f, 0.45f * sampleRate);
    return std::tan (pi * fc / sampleRate);
}

/**
    4-Pol-Ladder-Tiefpass (24 dB/Okt.) als Zero-Delay-Feedback/TPT-Modell
    (Zavalishin, "The Art of VA Filter Design", Kap. 5).

    Die Rueckkopplungsschleife wird pro Sample exakt geloest (kein Unit-Delay im
    Feedback), anschliessend wird der Eingang der ersten Stufe ueber tanh
    gesaettigt. Das begrenzt die Selbstoszillation weich und liefert den
    typischen Drive, wenn der Mixer heiss gefahren wird.
*/
class LadderFilter
{
public:
    void reset() noexcept { s[0] = s[1] = s[2] = s[3] = 0.0f; }

    /** Pro Basis-Sample vorberechnete Koeffizienten (spart Divisionen im Oversampling-Pfad). */
    struct Coeffs
    {
        float G = 0.0f, k = 0.0f, invDen = 1.0f, inGain = 1.0f;
    };
    static Coeffs makeCoeffs (float g, float k) noexcept
    {
        Coeffs c;
        c.G = g / (1.0f + g);
        c.k = k;
        const float G2 = c.G * c.G;
        c.invDen = 1.0f / (1.0f + k * G2 * G2);
        c.inGain = 1.0f + 0.35f * k; // Bass-Teilkompensation bei hoher Resonanz
        return c;
    }

    /** g = prewarp(fc, fs), k = Resonanz 0..~4.2 (4 = Selbstoszillationsgrenze). */
    float process (float x, float g, float k) noexcept { return process (x, makeCoeffs (g, k)); }

    float process (float x, const Coeffs& c) noexcept
    {
        const float G = c.G;
        const float invOnePlusG = 1.0f - G; // = 1 / (1 + g)
        const float G2 = G * G, G3 = G2 * G;
        const float S = (G3 * s[0] + G2 * s[1] + G * s[2] + s[3]) * invOnePlusG;
        float u = fastTanh ((x * c.inGain - c.k * S) * c.invDen);

        float y = u;
        for (int i = 0; i < 4; ++i)
        {
            const float v = (y - s[i]) * G;
            const float lp = v + s[i];
            s[i] = killDenormal (lp + v);
            y = lp;
        }
        return y;
    }

private:
    float s[4] {};
};

/** 1-Pol-TPT-Hochpass (6 dB/Okt.). */
class OnePoleHighpass
{
public:
    void reset() noexcept { s = 0.0f; }
    float process (float x, float g) noexcept { return processG (x, g / (1.0f + g)); }
    /** Mit vorberechnetem G = g / (1 + g). */
    float processG (float x, float G) noexcept
    {
        const float v = (x - s) * G;
        const float lp = v + s;
        s = killDenormal (lp + v);
        return x - lp;
    }

private:
    float s = 0.0f;
};

/**
    Analog anmutender ADSR mit exponentiellen Segmenten.
    Attack laeuft auf ein Ziel ueber 1 (Overshoot), damit die Kurve wie bei einem
    RC-Glied konkav ist und trotzdem in endlicher Zeit 1 erreicht.
*/
class Envelope
{
public:
    enum class Stage { Idle, Attack, Decay, Sustain, Release };

    void prepare (double sr) noexcept { sampleRate = float (sr); }
    void reset() noexcept { level = 0.0f; stage = Stage::Idle; }

    void setParameters (float attackS, float decayS, float sustain, float releaseS) noexcept
    {
        sustainLevel = std::clamp (sustain, 0.0f, 1.0f);
        attackCoef  = coefFor (attackS,  attackRatio);
        decayCoef   = coefFor (decayS,   decayRatio);
        releaseCoef = coefFor (releaseS, decayRatio);
        attackBase  = (1.0f + attackRatio) * (1.0f - attackCoef);
        decayBase   = (sustainLevel - decayRatio) * (1.0f - decayCoef);
        releaseBase = -decayRatio * (1.0f - releaseCoef);
    }

    void gateOn (bool retrigger) noexcept
    {
        if (retrigger || stage == Stage::Idle || stage == Stage::Release)
            stage = Stage::Attack;
    }
    void gateOff() noexcept
    {
        if (stage != Stage::Idle)
            stage = Stage::Release;
    }

    float process() noexcept
    {
        switch (stage)
        {
            case Stage::Idle: break;
            case Stage::Attack:
                level = attackBase + level * attackCoef;
                if (level >= 1.0f) { level = 1.0f; stage = Stage::Decay; }
                break;
            case Stage::Decay:
                level = decayBase + level * decayCoef;
                if (level <= sustainLevel) { level = sustainLevel; stage = Stage::Sustain; }
                break;
            case Stage::Sustain:
                level = sustainLevel;
                break;
            case Stage::Release:
                level = releaseBase + level * releaseCoef;
                if (level <= 0.0f) { level = 0.0f; stage = Stage::Idle; }
                break;
        }
        return level;
    }

    Stage getStage() const noexcept { return stage; }
    float getLevel() const noexcept { return level; }

private:
    float coefFor (float seconds, float ratio) const noexcept
    {
        const float samples = std::max (seconds, 0.0005f) * sampleRate;
        return std::exp (-std::log ((1.0f + ratio) / ratio) / samples);
    }

    static constexpr float attackRatio = 0.3f;    // Overshoot-Ziel 1.3
    static constexpr float decayRatio  = 0.0001f; // praktisch exponentiell bis -80 dB

    float sampleRate = 48000.0f;
    Stage stage = Stage::Idle;
    float level = 0.0f, sustainLevel = 1.0f;
    float attackCoef = 0.0f, decayCoef = 0.0f, releaseCoef = 0.0f;
    float attackBase = 0.0f, decayBase = 0.0f, releaseBase = 0.0f;
};
} // namespace sg
