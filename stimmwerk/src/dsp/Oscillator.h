#pragma once

#include "DspCommon.h"

namespace sw
{
/**
    Bandbegrenzter VCO mit PolyBLEP (Spruenge) und PolyBLAMP (Knicke).

    Ereignisbasierte Umsetzung: Jede Diskontinuitaet wird mit ihrer exakten
    Sub-Sample-Position registriert und als 2-Sample-Residuum auf das vorige
    und das aktuelle Sample verteilt. Dafuer ist der Ausgang um genau 1 Sample
    verzoegert. Dadurch funktionieren auch Hard Sync und Audio-Rate-FM sauber.
*/
class Oscillator
{
public:
    enum class Wave { Triangle = 0, Saw, Ramp, Pulse };

    void reset (float startPhase = 0.0f) noexcept
    {
        phase = startPhase;
        prevValue = 0.0f;
        corrCur = 0.0f;
    }

    void setWave (Wave w) noexcept { wave = w; }
    /** Pulsbreite 0..1, intern auf [0.02, 0.98] begrenzt. */
    void setPulseWidth (float pw) noexcept { pulseWidth = std::clamp (pw, 0.02f, 0.98f); }
    /** Phaseninkrement pro Sample = f / fs. Auf < 0.45 begrenzt. */
    void setIncrement (float i) noexcept { inc = std::clamp (i, 1.0e-7f, 0.45f); }

    /** Rechnet ein Sample. Liefert in syncOut die Zeit seit dem eigenen Phasenumbruch
        in Samples (0..1], oder -1, wenn kein Umbruch stattfand. */
    float process (float& syncOut) noexcept
    {
        corrCur = 0.0f;
        syncOut = runSegment (1.0f, 0.0f);
        return finishSample();
    }

    /** Wie process(), aber mit Hard-Sync-Reset: syncIn ist die Zeit (in Samples, 0..1]
        seit dem Master-Umbruch, oder < 0 fuer keinen Reset. */
    float processSynced (float syncIn) noexcept
    {
        corrCur = 0.0f;
        if (syncIn < 0.0f)
        {
            runSegment (1.0f, 0.0f);
            return finishSample();
        }

        // Bis zum Reset-Zeitpunkt laufen, dann Sprung auf Phase 0 mit BLEP/BLAMP.
        runSegment (1.0f - syncIn, syncIn);
        const float before = naive (phase);
        const float slopeBefore = slope (phase);
        phase = 0.0f;
        addStep (naive (0.0f) - before, syncIn);
        if (wave == Wave::Triangle)
            addRamp (slope (0.0f) - slopeBefore, syncIn);
        runSegment (syncIn, 0.0f);
        return finishSample();
    }

    float getPhase() const noexcept { return phase; }

private:
    float naive (float p) const noexcept
    {
        switch (wave)
        {
            case Wave::Triangle: return 1.0f - 4.0f * std::abs (p - 0.5f);
            case Wave::Saw:      return 2.0f * p - 1.0f;
            case Wave::Ramp:     return 1.0f - 2.0f * p;
            case Wave::Pulse:    return p < pulseWidth ? 1.0f : -1.0f;
        }
        return 0.0f;
    }

    /** Steigung in Wert pro Sample (nur fuer Dreieck relevant). */
    float slope (float p) const noexcept
    {
        return (p < 0.5f ? 4.0f : -4.0f) * inc;
    }

    /** Sprung der Hoehe h, t = Abstand vom Sprung bis zum aktuellen Sample (0..1]. */
    void addStep (float h, float t) noexcept
    {
        prevValue += h * 0.5f * t * t;
        corrCur   += h * (t - 0.5f * t * t - 0.5f);
    }

    /** Steigungsknick der Groesse m (Wert/Sample), t wie oben. */
    void addRamp (float m, float t) noexcept
    {
        const float u = 1.0f - t;
        prevValue += m * (t * t * t) * (1.0f / 6.0f);
        corrCur   += m * (u * u * u) * (1.0f / 6.0f);
    }

    /** Laesst die Phase fuer 'duration' Samples laufen. timeToEnd = Abstand vom Segmentende
        zum aktuellen Sample. Liefert die Zeit seit einem Umbruch (oder -1). */
    float runSegment (float duration, float timeToEnd) noexcept
    {
        const float start = phase;
        float end = start + inc * duration;
        float wrapT = -1.0f;

        auto crossing = [&] (float from, float to, float threshold, float baseTime)
        {
            if (from < threshold && to >= threshold)
            {
                const float t = (to - threshold) / inc + baseTime;
                onThreshold (std::clamp (t, 0.0f, 1.0f));
            }
        };

        if (end >= 1.0f)
        {
            end -= 1.0f;
            const float tAfterWrap = end / inc + timeToEnd;
            // Schwelle vor dem Umbruch: Abstand = (1 - thr)/inc + tAfterWrap
            crossing (start, 1.0f, threshold(), tAfterWrap);
            wrapT = std::clamp (tAfterWrap, 0.0f, 1.0f);
            onWrap (wrapT);
            crossing (0.0f, end, threshold(), timeToEnd);
        }
        else
        {
            crossing (start, end, threshold(), timeToEnd);
        }

        phase = end;
        return wrapT;
    }

    float threshold() const noexcept
    {
        return wave == Wave::Pulse ? pulseWidth : (wave == Wave::Triangle ? 0.5f : 2.0f);
    }

    void onThreshold (float t) noexcept
    {
        if (wave == Wave::Pulse)
            addStep (-2.0f, t);
        else if (wave == Wave::Triangle)
            addRamp (-8.0f * inc, t);
    }

    void onWrap (float t) noexcept
    {
        switch (wave)
        {
            case Wave::Saw:      addStep (-2.0f, t); break;
            case Wave::Ramp:     addStep ( 2.0f, t); break;
            case Wave::Pulse:    addStep ( 2.0f, t); break;
            case Wave::Triangle: addRamp (8.0f * inc, t); break;
        }
    }

    float finishSample() noexcept
    {
        const float out = prevValue;
        prevValue = naive (phase) + corrCur;
        return out;
    }

    Wave wave = Wave::Saw;
    float phase = 0.0f, inc = 0.001f, pulseWidth = 0.5f;
    float prevValue = 0.0f, corrCur = 0.0f;
};
} // namespace sw
