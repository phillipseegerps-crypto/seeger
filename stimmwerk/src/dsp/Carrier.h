#pragma once

#include "DspCommon.h"
#include "Envelope.h"
#include "Oscillator.h"

#include <array>

namespace sw
{
/**
    Interner Traeger: bis zu 8 paraphone Stimmen (je 2 Oszillatoren + eigene Amplituden-
    Huellkurve), Summe plus Rauschen. Im Mono-Modus eine Stimme mit Glide und Legato.
    Obertonreiche Wellenformen (Saw, Pulse) sind fuer die Sprachverstaendlichkeit wichtig.
*/
class Carrier
{
public:
    static constexpr int maxVoices = 8;

    struct Settings
    {
        int wave = 0;              // 0 Saw, 1 Pulse, 2 Saw+Pulse
        float pulseWidth = 0.5f;
        int octave = 0;            // -2..+2
        float detuneCents = 8.0f;  // Oszillator B gegen A
        float oscBMix = 0.5f;      // 0..1
        float noise = 0.05f;       // 0..1 Rauschanteil (Zisch-Laute)
        bool mono = false;
        float glideS = 0.0f;       // nur Mono
        float attack = 0.005f, decay = 0.3f, sustain = 1.0f, release = 0.2f;
    };

    void prepare (double sr) noexcept
    {
        sampleRate = float (sr);
        for (auto& v : voices) v.env.prepare (sr);
        reset();
    }

    void reset() noexcept
    {
        for (auto& v : voices)
        {
            v.env.reset();
            v.note = -1;
            v.held = false;
            v.oscA.reset (0.0f);
            v.oscB.reset (0.31f);
        }
        heldCount = 0;
    }

    void setSettings (const Settings& s) noexcept
    {
        settings = s;
        for (auto& v : voices)
            v.env.setParameters (s.attack, s.decay, s.sustain, s.release);
        glideCoef = s.glideS > 0.0005f ? 1.0f - std::exp (-1.0f / (s.glideS * sampleRate)) : 1.0f;
        const auto wA = s.wave == 1 ? Oscillator::Wave::Pulse : Oscillator::Wave::Saw;
        const auto wB = s.wave == 0 ? Oscillator::Wave::Saw : Oscillator::Wave::Pulse;
        for (auto& v : voices)
        {
            v.oscA.setWave (wA);
            v.oscB.setWave (wB);
            v.oscA.setPulseWidth (s.pulseWidth);
            v.oscB.setPulseWidth (s.pulseWidth);
        }
    }

    void setPitchBend (float semitones) noexcept { bend = semitones; }

    void noteOn (int note, float velocity) noexcept
    {
        (void) velocity; // Traegerpegel bewusst anschlagsunabhaengig: die Stimme formt die Dynamik
        if (settings.mono)
        {
            auto& v = voices[0];
            const bool legato = heldCount > 0;
            pushHeld (note);
            v.note = note;
            v.held = true;
            if (! legato) v.pitch = float (note); // legato: Glide zur neuen Note
            v.env.gateOn (! legato);
            return;
        }
        // Gleiche Note neu anschlagen, sonst freie Stimme, sonst die leiseste/aelteste
        int best = -1;
        for (int i = 0; i < maxVoices; ++i)
            if (voices[(size_t) i].note == note) { best = i; break; }
        if (best < 0)
            for (int i = 0; i < maxVoices; ++i)
                if (voices[(size_t) i].env.getStage() == Envelope::Stage::Idle) { best = i; break; }
        if (best < 0)
        {
            float lowest = 2.0f;
            for (int i = 0; i < maxVoices; ++i)
                if (! voices[(size_t) i].held && voices[(size_t) i].env.getLevel() < lowest)
                    { lowest = voices[(size_t) i].env.getLevel(); best = i; }
        }
        if (best < 0) best = int (nextSteal++ % maxVoices);
        auto& v = voices[(size_t) best];
        v.note = note;
        v.pitch = float (note);
        v.held = true;
        v.env.gateOn (true);
    }

    void noteOff (int note) noexcept
    {
        if (settings.mono)
        {
            popHeld (note);
            auto& v = voices[0];
            if (heldCount > 0)
                v.note = held[(size_t) heldCount - 1]; // zurueck zur zuletzt gehaltenen Taste
            else
            {
                v.held = false;
                v.env.gateOff();
            }
            return;
        }
        for (auto& v : voices)
            if (v.note == note && v.held)
            {
                v.held = false;
                v.env.gateOff();
            }
    }

    void allNotesOff() noexcept
    {
        heldCount = 0;
        for (auto& v : voices) { v.held = false; v.env.gateOff(); }
    }

    /** true, solange irgendeine Stimme klingt (Gate oder Release). */
    bool isActive() const noexcept
    {
        for (const auto& v : voices)
            if (v.env.getStage() != Envelope::Stage::Idle) return true;
        return false;
    }

    float process() noexcept
    {
        const float detuneRatio = std::exp2 (settings.detuneCents / 1200.0f);
        const float octMul = std::exp2 (float (settings.octave));
        float sum = 0.0f, envMax = 0.0f;
        const int n = settings.mono ? 1 : maxVoices;
        for (int i = 0; i < n; ++i)
        {
            auto& v = voices[(size_t) i];
            if (v.env.getStage() == Envelope::Stage::Idle)
                continue;
            if (settings.mono)
                v.pitch += glideCoef * (float (v.note) - v.pitch);
            const float hz = midiToHz (v.pitch + bend) * octMul;
            v.oscA.setIncrement (hz / sampleRate);
            v.oscB.setIncrement (hz * detuneRatio / sampleRate);
            float sync;
            const float a = v.oscA.process (sync);
            const float b = v.oscB.process (sync);
            const float env = v.env.process();
            envMax = std::max (envMax, env);
            sum += (a * (1.0f - 0.5f * settings.oscBMix) + b * settings.oscBMix) * env;
        }
        // -9 dB pro Stimme: ein 8-Klang mit phasengleichen Pulsen bleibt unter +9 dBFS (vor dem Vocoder)
        // Rauschen folgt der lautesten Stimme: ohne gespielte Taste ist der Traeger still
        return sum * 0.35f + noise.next() * settings.noise * 0.7f * envMax;
    }

private:
    void pushHeld (int note) noexcept
    {
        popHeld (note);
        if (heldCount < (int) held.size()) held[(size_t) heldCount++] = note;
    }
    void popHeld (int note) noexcept
    {
        for (int i = 0; i < heldCount; ++i)
            if (held[(size_t) i] == note)
            {
                for (int j = i; j + 1 < heldCount; ++j) held[(size_t) j] = held[(size_t) j + 1];
                --heldCount;
                return;
            }
    }

    struct Voice
    {
        Oscillator oscA, oscB;
        Envelope env;
        int note = -1;
        float pitch = 60.0f;
        bool held = false;
    };

    std::array<Voice, maxVoices> voices {};
    std::array<int, 16> held {};
    int heldCount = 0;
    unsigned nextSteal = 0;
    Settings settings;
    float sampleRate = 48000.0f, glideCoef = 1.0f, bend = 0.0f;
    Noise noise { 0x7a11 };
};
} // namespace sw
