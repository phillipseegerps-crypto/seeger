#pragma once

#include "DspCommon.h"

namespace sw
{
/** LFO: Dreieck, Square, Saw (steigend), Ramp (fallend), Sample & Hold. Ausgang bipolar +-1. */
class Lfo
{
public:
    enum class Wave { Triangle = 0, Square, Saw, Ramp, SampleHold };

    void prepare (double sr) noexcept
    {
        sampleRate = float (sr);
        // ~1.5 ms Glaettung gegen Klicks bei Square/S&H (Cutoff-/VCA-Modulation)
        smoothCoef = 1.0f - std::exp (-1.0f / (0.0015f * sampleRate));
        reset();
    }
    void reset() noexcept
    {
        phase = 0.0f;
        held = 0.0f;
        out = 0.0f;
    }

    void setWave (Wave w) noexcept { wave = w; }
    /** Phase direkt setzen (Host-Sync); 0..1. Loest bei S&H ggf. einen neuen Wert aus. */
    void setPhase (float p) noexcept
    {
        p -= std::floor (p);
        if (p < phase - 0.5f) held = rng.next();
        phase = p;
    }
    float getPhase() const noexcept { return phase; }

    /** Ein Sample mit Frequenz hz. */
    float process (float hz) noexcept
    {
        phase += hz / sampleRate;
        if (phase >= 1.0f)
        {
            phase -= std::floor (phase);
            held = rng.next();
        }
        float target = 0.0f;
        switch (wave)
        {
            case Wave::Triangle:   target = 1.0f - 4.0f * std::abs (phase - 0.5f); break;
            case Wave::Square:     target = phase < 0.5f ? 1.0f : -1.0f; break;
            case Wave::Saw:        target = 2.0f * phase - 1.0f; break;
            case Wave::Ramp:       target = 1.0f - 2.0f * phase; break;
            case Wave::SampleHold: target = held; break;
        }
        // Dreieck braucht keine Glaettung (stetig), die anderen schon
        out = wave == Wave::Triangle ? target : out + smoothCoef * (target - out);
        return out;
    }

private:
    Wave wave = Wave::Triangle;
    float sampleRate = 48000.0f, phase = 0.0f, held = 0.0f, out = 0.0f, smoothCoef = 0.1f;
    Noise rng { 0x51ce };
};
} // namespace sw
