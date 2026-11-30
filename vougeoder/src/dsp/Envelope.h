#pragma once

#include "DspCommon.h"

namespace sw
{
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
} // namespace sw
