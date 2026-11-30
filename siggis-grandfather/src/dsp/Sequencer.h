#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace sg
{
/**
    Arpeggiator / 16-Step-Sequencer, synchron zum Host.

    Wandelt den eingehenden MIDI-Strom in einen neuen um (sample-genau):
    - Off:        Durchreichen
    - Up/Down/Up-Down/Random: Arpeggio ueber die gehaltenen Noten (x Oktaven)
    - Sequencer:  16-Step-Pattern, transponiert von der zuletzt gedrueckten Taste

    Laeuft der Host, rastet das Raster an der PPQ-Position ein (Pattern-Schritt = Songposition).
    Steht der Host, laeuft ein interner Takt im Host-Tempo ab dem ersten Tastendruck.
*/
class Sequencer
{
public:
    enum class Mode { Off = 0, Up, Down, UpDown, Random, Sequence };
    static constexpr int maxSteps = 16;

    struct Settings
    {
        Mode mode = Mode::Off;
        double stepBeats = 0.25;  // Schrittlaenge in Vierteln
        int octaves = 1;
        float gate = 0.5f;        // Anteil der Schrittlaenge, >= 0.99 = Legato
        int length = 16;
        float swing = 0.0f;       // 0..0.6: Verzoegerung ungerader Schritte (Anteil einer halben Schrittlaenge)
        std::array<int, maxSteps> pitch {};
        std::array<bool, maxSteps> gates {};
    };

    struct Transport
    {
        bool playing = false;
        double bpm = 120.0;
        double ppqAtStart = 0.0;
    };

    void prepare (double sr) noexcept { sampleRate = sr; reset(); }
    void reset() noexcept
    {
        numHeld = 0;
        playingNote = -1;
        internalPpq = 0.0;
        nextStep = 0;
        lastPpq = -1.0;
        offAtPpq = -1.0;
        counter = 0;
        current = -1;
    }

    void setSettings (const Settings& s) noexcept
    {
        if (s.mode != settings.mode && playingNote >= 0)
            pendingAllOff = true;
        settings = s;
        settings.length = std::clamp (s.length, 1, maxSteps);
        settings.octaves = std::clamp (s.octaves, 1, 3);
    }

    bool isActive() const noexcept { return settings.mode != Mode::Off; }
    /** Aktueller Pattern-Schritt (nur Sequencer-Modus und waehrend er laeuft), sonst -1. */
    int getCurrentStep() const noexcept { return settings.mode == Mode::Sequence && numHeld > 0 ? current : -1; }

    void process (const juce::MidiBuffer& in, juce::MidiBuffer& out, int numSamples, const Transport& t)
    {
        out.clear();
        if (pendingAllOff)
        {
            stopNote (out, 0);
            pendingAllOff = false;
        }
        if (! isActive())
        {
            out.addEvents (in, 0, numSamples, 0);
            numHeld = 0;
            return;
        }

        const double ppqPerSample = t.bpm / 60.0 / sampleRate;
        auto it = in.begin();

        for (int s = 0; s < numSamples; ++s)
        {
            // Eingehende Events dieses Samples
            for (; it != in.end() && (*it).samplePosition <= s; ++it)
            {
                const auto m = (*it).getMessage();
                if (m.isNoteOn())
                {
                    const bool first = numHeld == 0;
                    addHeld (m.getNoteNumber());
                    velocity = m.getFloatVelocity();
                    if (first)
                    {
                        counter = 0;
                        if (! t.playing)
                        {
                            internalPpq = 0.0; // freier Takt startet mit dem Tastendruck
                            nextStep = 0;
                            lastPpq = -1.0;
                        }
                    }
                }
                else if (m.isNoteOff())
                {
                    removeHeld (m.getNoteNumber());
                    if (numHeld == 0)
                        stopNote (out, s);
                }
                else if (m.isAllNotesOff() || m.isAllSoundOff())
                {
                    numHeld = 0;
                    stopNote (out, s);
                    out.addEvent (m, s);
                }
                else
                {
                    out.addEvent (m, s); // Pitchbend, CCs usw. durchreichen
                }
            }

            const double ppq = t.playing ? t.ppqAtStart + s * ppqPerSample : internalPpq;
            if (! t.playing) internalPpq += ppqPerSample;
            tick (ppq, out, s);
        }
    }

private:
    double onset (long long k) const noexcept
    {
        const double len = settings.stepBeats;
        return double (k) * len + ((k & 1) != 0 ? settings.swing * 0.5 * len : 0.0);
    }

    void resync (double ppq) noexcept
    {
        const auto k = (long long) std::floor (ppq / settings.stepBeats);
        // Mitten im Schritt: erst den naechsten ausloesen (kein verspaeteter Trigger)
        nextStep = ppq <= onset (k) + 1.0e-9 ? k : k + 1;
    }

    void tick (double ppq, juce::MidiBuffer& out, int s)
    {
        const double len = settings.stepBeats;
        // Sprung im Transport (Loop, Locator) -> Raster neu ausrichten
        if (lastPpq < 0.0 || ppq < lastPpq - 1.0e-9 || ppq > onset (nextStep) + len)
            resync (ppq);
        lastPpq = ppq;

        if (offAtPpq >= 0.0 && ppq >= offAtPpq)
        {
            stopNote (out, s);
            offAtPpq = -1.0;
        }

        if (ppq + 1.0e-9 >= onset (nextStep))
        {
            if (numHeld > 0)
                fireStep (nextStep, out, s);
            ++nextStep;
        }
    }

    void fireStep (long long k, juce::MidiBuffer& out, int s)
    {
        int note = -1;
        if (settings.mode == Mode::Sequence)
        {
            current = int (k % settings.length);
            if (settings.gates[(size_t) current])
                note = held[(size_t) numHeld - 1] + settings.pitch[(size_t) current];
        }
        else
        {
            note = arpNote (counter);
        }
        ++counter;

        const bool legato = settings.gate >= 0.99f;
        const int previous = playingNote;
        const bool valid = note >= 0 && note <= 127;

        if (legato && valid && previous == note)
            return; // Legato auf gleicher Tonhoehe: Note gebunden lassen

        // Ohne Legato (oder bei Pause) die alte Note zuerst beenden
        if (previous >= 0 && (! legato || ! valid))
            out.addEvent (juce::MidiMessage::noteOff (1, previous), s);

        if (valid)
        {
            out.addEvent (juce::MidiMessage::noteOn (1, note, velocity), s);
            playingNote = note;
            offAtPpq = legato ? -1.0 : onset (k) + settings.gate * settings.stepBeats;
        }
        else
        {
            playingNote = -1;
            offAtPpq = -1.0;
        }

        // Legato: Note-Off der alten Note erst nach dem neuen Note-On (Engine bindet/gleitet)
        if (previous >= 0 && legato && valid)
            out.addEvent (juce::MidiMessage::noteOff (1, previous), s);
    }

    int arpNote (int count) noexcept
    {
        // Gehaltene Noten aufsteigend sortiert, ueber Oktaven erweitert
        std::array<int, 16> sorted {};
        std::copy (held.begin(), held.begin() + numHeld, sorted.begin());
        std::sort (sorted.begin(), sorted.begin() + numHeld);
        const int n = numHeld * settings.octaves;
        auto at = [&] (int i) { return sorted[(size_t) (i % numHeld)] + 12 * (i / numHeld); };

        switch (settings.mode)
        {
            case Mode::Up:   return at (count % n);
            case Mode::Down: return at (n - 1 - count % n);
            case Mode::UpDown:
            {
                if (n == 1) return at (0);
                const int period = 2 * n - 2;
                const int pos = count % period;
                return at (pos < n ? pos : period - pos);
            }
            case Mode::Random: return at (int (random.nextInt (n)));
            default: return -1;
        }
    }

    void stopNote (juce::MidiBuffer& out, int s)
    {
        if (playingNote >= 0)
            out.addEvent (juce::MidiMessage::noteOff (1, playingNote), s);
        playingNote = -1;
        offAtPpq = -1.0;
    }

    void addHeld (int note) noexcept
    {
        removeHeld (note);
        if (numHeld < (int) held.size()) held[(size_t) numHeld++] = note;
    }
    void removeHeld (int note) noexcept
    {
        int w = 0;
        for (int i = 0; i < numHeld; ++i)
            if (held[(size_t) i] != note) held[(size_t) w++] = held[(size_t) i];
        numHeld = w;
    }

    Settings settings;
    double sampleRate = 48000.0;
    std::array<int, 16> held {};
    int numHeld = 0;
    float velocity = 0.8f;
    int playingNote = -1;
    double internalPpq = 0.0, lastPpq = -1.0, offAtPpq = -1.0;
    long long nextStep = 0;
    int counter = 0, current = -1;
    bool pendingAllOff = false;
    juce::Random random { 0x5ee9 };
};
} // namespace sg
