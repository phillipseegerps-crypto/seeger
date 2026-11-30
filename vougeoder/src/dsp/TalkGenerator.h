#pragma once

#include "DspCommon.h"
#include "FilterBank.h"
#include "Oscillator.h"

#include <array>

namespace sw
{
/**
    Interne "Sprechstimme" als Ersatz-Modulator, damit jedes Preset ohne Sidechain sofort klingt.
    Stimmquelle (Saegezahn ~110 Hz, leichtes Vibrato) durch drei Formant-Bandpaesse, die im
    Takt durch die Vokale A-E-I-O-U wandern; pro Silbe eine Huellkurve und ab und zu ein
    Zischlaut (S/T) aus gefiltertem Rauschen. Silbenlaenge = eine Viertelnote im Host-Tempo.
*/
class TalkGenerator
{
public:
    void prepare (double sr) noexcept
    {
        sampleRate = float (sr);
        voice.setWave (Oscillator::Wave::Saw);
        formantCoef = 1.0f - std::exp (-1.0f / (0.035f * sampleRate)); // ~35 ms Formant-Gleiten
        hissG = fastTan (pi * std::min (6000.0f, 0.45f * sampleRate) / sampleRate);
        reset();
    }

    void reset() noexcept
    {
        voice.reset (0.0f);
        for (auto& f : formants) f.reset();
        phase = 0.0f;
        syllable = 0;
        vibrato = 0.0f;
        hissS = 0.0f;
        for (int k = 0; k < 3; ++k) current[(size_t) k] = vowels[0][(size_t) k];
    }

    /** Silbenrate aus dem Tempo (Viertel pro Silbe). */
    void setTempo (double bpm) noexcept { syllableHz = float (std::clamp (bpm, 40.0, 300.0) / 60.0); }

    float process() noexcept
    {
        // Silbentakt
        phase += syllableHz / sampleRate;
        if (phase >= 1.0f)
        {
            phase -= 1.0f;
            syllable = (syllable + 1) % numSyllables;
        }
        const auto& target = vowels[(size_t) pattern[(size_t) syllable]];
        for (int k = 0; k < 3; ++k)
            current[(size_t) k] += formantCoef * (target[(size_t) k] - current[(size_t) k]);

        // Silbenhuellkurve: schneller Einsatz, leichtes Abklingen, kurze Pause am Ende
        const float env = phase < 0.03f ? phase / 0.03f
                        : phase < 0.82f ? 1.0f - 0.35f * (phase - 0.03f) / 0.79f
                        : std::max (0.0f, 0.65f * (1.0f - (phase - 0.82f) / 0.08f));

        // Stimmquelle mit Vibrato (5 Hz, +-1 %)
        vibrato += 5.0f / sampleRate;
        vibrato -= std::floor (vibrato);
        const float pitch = 110.0f * (1.0f + 0.01f * std::sin (twoPi * vibrato)) * (pattern[(size_t) syllable] == 2 ? 1.12f : 1.0f);
        voice.setIncrement (pitch / sampleRate);
        float sync;
        const float src = voice.process (sync);

        float y = 0.0f;
        for (int k = 0; k < 3; ++k)
        {
            const auto c = SvfBandpass::makeCoeffs (current[(size_t) k], 9.0f, sampleRate);
            y += formants[(size_t) k].process (src, c) * gains[(size_t) k];
        }

        // Zischlaut am Silbenanfang (jede zweite Silbe): hochpassgefiltertes Rauschen, ~40 ms
        float hiss = 0.0f;
        if (syllable % 2 == 1 && phase < 0.12f)
        {
            const float n = noise.next();
            hissS += hissG * (n - hissS);           // 1-Pol-Tiefpass ...
            hiss = (n - hissS) * 0.35f * (1.0f - phase / 0.12f); // ... davon der Hochpass-Anteil
        }
        return (y * env + hiss) * 0.6f;
    }

private:
    static constexpr int numSyllables = 8;
    // Formanten F1-F3 in Hz (Mittelwerte einer maennlichen Stimme)
    static constexpr std::array<std::array<float, 3>, 5> vowels { {
        { 800.0f, 1150.0f, 2900.0f },  // A
        { 400.0f, 2000.0f, 2550.0f },  // E
        { 270.0f, 2300.0f, 3000.0f },  // I
        { 450.0f, 800.0f, 2830.0f },   // O
        { 325.0f, 700.0f, 2530.0f } } }; // U
    static constexpr std::array<int, numSyllables> pattern { 0, 1, 3, 2, 0, 4, 1, 3 };
    static constexpr std::array<float, 3> gains { 1.0f, 0.55f, 0.3f };

    float sampleRate = 48000.0f, syllableHz = 140.0f / 60.0f, phase = 0.0f, formantCoef = 0.001f;
    float vibrato = 0.0f, hissG = 0.5f, hissS = 0.0f;
    int syllable = 0;
    std::array<float, 3> current {};
    std::array<SvfBandpass, 3> formants {};
    Oscillator voice;
    Noise noise { 0x7a1c };
};
} // namespace sw
