#pragma once

#include "DspCommon.h"
#include "Filters.h"

#include <array>
#include <vector>

namespace sg
{
/**
    Drive-Stufe: asymmetrische tanh-Saettigung (gerade + ungerade Obertoene).
    Laeuft auf der Oversampling-Rate. Der Bias-Gleichanteil wird abgezogen,
    die Lautheit grob kompensiert, damit Drive vor allem die Farbe aendert.
*/
class Drive
{
public:
    void setAmount (float amount) noexcept
    {
        amount = std::clamp (amount, 0.0f, 1.0f);
        gain = std::exp2 (amount * 4.5f);            // bis ~ +27 dB in die Saettigung
        bias = 0.22f * amount;                      // Asymmetrie -> gerade Harmonische
        biasOut = fastTanh (bias);
        makeup = 1.0f / std::pow (gain, 0.62f);     // empirisch: RMS bleibt etwa konstant
        active = amount > 0.001f;
    }

    float process (float x) const noexcept
    {
        if (! active) return x;
        return (fastTanh (gain * x + bias) - biasOut) * makeup;
    }

private:
    float gain = 1.0f, bias = 0.0f, biasOut = 0.0f, makeup = 1.0f;
    bool active = false;
};

/** Einfache Delay-Leitung mit linearer Interpolation. */
class DelayLine
{
public:
    void prepare (int maxSamples) { buf.assign ((size_t) maxSamples + 2, 0.0f); pos = 0; }
    void reset() noexcept { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) noexcept
    {
        buf[(size_t) pos] = x;
        if (++pos >= (int) buf.size()) pos = 0;
    }
    /** Lesen 'delay' Samples in die Vergangenheit (>= 1). */
    float read (float delay) const noexcept
    {
        const int size = (int) buf.size();
        const float d = std::clamp (delay, 1.0f, float (size - 2));
        const int i = int (d);
        const float frac = d - float (i);
        int a = pos - i, b = pos - i - 1;
        if (a < 0) a += size;
        if (b < 0) b += size;
        return buf[(size_t) a] + frac * (buf[(size_t) b] - buf[(size_t) a]);
    }

private:
    std::vector<float> buf;
    int pos = 0;
};

/**
    Algorithmischer Federhall (angelehnt an Valimaki/Parker/Abel 2010):
    - Kaskade aus Allpaessen 1. Ordnung erzeugt die typische Dispersion ("Chirp", "Drip")
    - Rueckkopplungs-Delay pro Feder mit Tiefpass (Tone) und leichter Modulation
    - Zwei unterschiedlich lange Federn fuer L/R
    - Hochpass am Eingang: der Sub bleibt trocken und mono
*/
class SpringReverb
{
public:
    static constexpr int numAllpass = 18;

    void prepare (double sr)
    {
        sampleRate = float (sr);
        for (auto& s : springs)
            s.delay.prepare (int (0.12f * sampleRate) + 4);
        lfoInc = 0.6f / sampleRate;
        hpG = prewarp (180.0f, sampleRate);
        reset();
    }

    void reset() noexcept
    {
        for (auto& s : springs)
        {
            s.delay.reset();
            s.ap.fill ({});
            s.lp = 0.0f;
        }
        inputHp.reset();
        lfoPhase = 0.0f;
    }

    void setParameters (float decay, float tone) noexcept
    {
        decay = std::clamp (decay, 0.0f, 1.0f);
        tone = std::clamp (tone, 0.0f, 1.0f);
        feedback = 0.45f + 0.515f * decay;                // 0.45 .. 0.965 (lange Rumble-Fahnen)
        const float fc = 900.0f * std::exp2 (tone * 3.2f); // ~0.9 .. 8 kHz
        lpCoef = 1.0f - std::exp (-twoPi * fc / sampleRate);
        apCoef = 0.52f + 0.12f * tone;                     // hellere Federn chirpen staerker
    }

    /** Mono rein, Stereo-Hallanteil (nur Wet) raus. */
    void process (float in, float& wetL, float& wetR) noexcept
    {
        const float x = inputHp.process (in, hpG);
        lfoPhase += lfoInc;
        if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
        const float mod = std::sin (twoPi * lfoPhase);

        wetL = springs[0].process (x, feedback, lpCoef, apCoef, 0.0365f * sampleRate + 9.0f * mod);
        wetR = springs[1].process (x, feedback, lpCoef, apCoef, 0.0431f * sampleRate - 7.0f * mod);
    }

private:
    struct Spring
    {
        DelayLine delay;
        std::array<std::pair<float, float>, numAllpass> ap {}; // (x[n-1], y[n-1])
        float lp = 0.0f;

        float process (float x, float fb, float lpCoef, float a, float delaySamples) noexcept
        {
            const float loop = delay.read (delaySamples);
            lp += lpCoef * (loop - lp);
            lp = killDenormal (lp);

            float v = x + fb * lp;
            // Dispersive Allpass-Kaskade: y = -a*x + x1 + a*y1
            for (auto& [x1, y1] : ap)
            {
                const float y = -a * v + x1 + a * y1;
                x1 = v;
                y1 = killDenormal (y);
                v = y;
            }
            delay.push (fastTanh (v)); // weiche Begrenzung haelt die Schleife stabil
            return loop;
        }
    };

    std::array<Spring, 2> springs;
    OnePoleHighpass inputHp;
    float sampleRate = 48000.0f, hpG = 0.01f;
    float feedback = 0.7f, lpCoef = 0.2f, apCoef = 0.6f;
    float lfoPhase = 0.0f, lfoInc = 0.0f;
};
} // namespace sg
