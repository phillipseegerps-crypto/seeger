#include "dsp/Sequencer.h"

#include <catch2/catch_test_macros.hpp>
#include <set>
#include <vector>

using namespace sg;

namespace
{
constexpr double fs = 48000.0;

struct Ev
{
    long long sample;
    bool on;
    int note;
};

/** Laesst den Sequencer ueber mehrere Bloecke laufen. heldNotes werden bei Sample 0 gedrueckt. */
std::vector<Ev> run (Sequencer::Settings s, std::vector<int> heldNotes, int blocks, bool hostPlaying,
                     double bpm = 120.0, double ppqStart = 0.0, int block = 512)
{
    Sequencer seq;
    seq.prepare (fs);
    seq.setSettings (s);
    std::vector<Ev> events;
    juce::MidiBuffer out;
    double ppq = ppqStart;
    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer in;
        if (b == 0)
            for (int n : heldNotes) in.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), 0);
        seq.process (in, out, block, { hostPlaying, bpm, ppq });
        for (const auto m : out)
        {
            const auto msg = m.getMessage();
            if (msg.isNoteOnOrOff())
                events.push_back ({ (long long) b * block + m.samplePosition, msg.isNoteOn(), msg.getNoteNumber() });
        }
        ppq += block * bpm / 60.0 / fs;
    }
    return events;
}

std::vector<Ev> onsOnly (const std::vector<Ev>& e)
{
    std::vector<Ev> r;
    for (const auto& x : e) if (x.on) r.push_back (x);
    return r;
}

Sequencer::Settings seqSettings()
{
    Sequencer::Settings s;
    s.mode = Sequencer::Mode::Sequence;
    s.stepBeats = 0.25; // 1/16 bei 120 BPM = 6000 Samples
    s.gate = 0.5f;
    s.length = 16;
    s.gates.fill (true);
    return s;
}
} // namespace

TEST_CASE ("Sequencer: Schritte liegen sample-genau auf dem Host-Raster", "[seq]")
{
    const auto ons = onsOnly (run (seqSettings(), { 48 }, 60, true));
    REQUIRE (ons.size() >= 5);
    for (size_t i = 0; i < 5; ++i)
        CHECK (ons[i].sample == (long long) i * 6000);
}

TEST_CASE ("Sequencer: Pattern wird von der gehaltenen Taste transponiert", "[seq]")
{
    auto s = seqSettings();
    s.length = 3;
    s.pitch[0] = 0; s.pitch[1] = 12; s.pitch[2] = 7;
    const auto ons = onsOnly (run (s, { 50 }, 60, true));
    REQUIRE (ons.size() >= 5);
    CHECK (ons[0].note == 50);
    CHECK (ons[1].note == 62);
    CHECK (ons[2].note == 57);
    CHECK (ons[3].note == 50);
    CHECK (ons[4].note == 62);
}

TEST_CASE ("Sequencer: Gate aus = Pause, Gate-Laenge bestimmt Note-Off", "[seq]")
{
    auto s = seqSettings();
    s.gates[1] = false;
    const auto ev = run (s, { 48 }, 60, true);
    const auto ons = onsOnly (ev);
    REQUIRE (ons.size() >= 3);
    CHECK (ons[0].sample == 0);
    CHECK (ons[1].sample == 12000); // Schritt 2 (6000) ist eine Pause
    // Note-Off nach halber Schrittlaenge
    bool foundOff = false;
    for (const auto& e : ev)
        if (! e.on && e.sample == 3000) foundOff = true;
    CHECK (foundOff);
}

TEST_CASE ("Sequencer: Legato (Gate 100 %) setzt Note-On vor Note-Off", "[seq]")
{
    auto s = seqSettings();
    s.gate = 1.0f;
    s.length = 2;
    s.pitch[0] = 0; s.pitch[1] = 5;
    const auto ev = run (s, { 48 }, 30, true);
    // Bei Sample 6000: zuerst On(53), dann Off(48)
    std::vector<Ev> at;
    for (const auto& e : ev) if (e.sample == 6000) at.push_back (e);
    REQUIRE (at.size() == 2);
    CHECK (at[0].on);
    CHECK (at[0].note == 53);
    CHECK_FALSE (at[1].on);
    CHECK (at[1].note == 48);
}

TEST_CASE ("Arp: Up, Down und Up/Down ueber 2 Oktaven", "[seq][arp]")
{
    auto s = seqSettings();
    s.octaves = 2;
    auto notes = [&] (Sequencer::Mode m)
    {
        s.mode = m;
        std::vector<int> r;
        for (const auto& e : onsOnly (run (s, { 55, 48, 52 }, 120, true))) r.push_back (e.note);
        return r;
    };
    const auto up = notes (Sequencer::Mode::Up);
    REQUIRE (up.size() >= 7);
    CHECK (std::vector<int> (up.begin(), up.begin() + 7) == std::vector<int> { 48, 52, 55, 60, 64, 67, 48 });

    const auto down = notes (Sequencer::Mode::Down);
    CHECK (std::vector<int> (down.begin(), down.begin() + 7) == std::vector<int> { 67, 64, 60, 55, 52, 48, 67 });

    const auto ud = notes (Sequencer::Mode::UpDown);
    CHECK (std::vector<int> (ud.begin(), ud.begin() + 11) == std::vector<int> { 48, 52, 55, 60, 64, 67, 64, 60, 55, 52, 48 });

    const auto rnd = notes (Sequencer::Mode::Random);
    const std::set<int> allowed { 48, 52, 55, 60, 64, 67 };
    for (int n : rnd) CHECK (allowed.count (n) == 1);
}

TEST_CASE ("Sequencer: Swing verzoegert ungerade Schritte", "[seq]")
{
    auto s = seqSettings();
    s.swing = 0.4f; // 0.4 * halbe Schrittlaenge = 1200 Samples
    const auto ons = onsOnly (run (s, { 48 }, 60, true));
    REQUIRE (ons.size() >= 4);
    CHECK (ons[0].sample == 0);
    CHECK (ons[1].sample == 7200);
    CHECK (ons[2].sample == 12000);
    CHECK (ons[3].sample == 19200);
}

TEST_CASE ("Sequencer: freier Lauf startet mit dem Tastendruck", "[seq]")
{
    // Host steht, PPQ irgendwo: erster Schritt sofort, dann im Tempo-Raster
    const auto ons = onsOnly (run (seqSettings(), { 48 }, 40, false, 140.0, 17.3));
    REQUIRE (ons.size() >= 3);
    CHECK (ons[0].sample == 0);
    const long long stepSamples = (long long) std::llround (0.25 * 60.0 / 140.0 * fs);
    CHECK (std::llabs (ons[1].sample - stepSamples) <= 1);
    CHECK (std::llabs (ons[2].sample - 2 * stepSamples) <= 1);
}

TEST_CASE ("Sequencer: Transport mitten im Schritt -> kein verspaeteter Trigger, kein Doppel", "[seq]")
{
    // Start bei PPQ 0.1 (mitten in Schritt 0): naechster Schritt bei PPQ 0.25
    const auto ons = onsOnly (run (seqSettings(), { 48 }, 40, true, 120.0, 0.1));
    REQUIRE (ons.size() >= 2);
    const long long expected = (long long) std::llround ((0.25 - 0.1) * 60.0 / 120.0 * fs);
    CHECK (std::llabs (ons[0].sample - expected) <= 1);
    CHECK (ons[1].sample - ons[0].sample == 6000);
}

TEST_CASE ("Sequencer: Loslassen beendet die Note, Off-Modus reicht durch", "[seq]")
{
    Sequencer seq;
    seq.prepare (fs);
    seq.setSettings (seqSettings());
    juce::MidiBuffer in, out;
    in.addEvent (juce::MidiMessage::noteOn (1, 48, 0.8f), 0);
    in.addEvent (juce::MidiMessage::noteOff (1, 48), 100);
    seq.process (in, out, 512, { true, 120.0, 0.0 });
    int ons = 0, offs = 0;
    for (const auto m : out) { if (m.getMessage().isNoteOn()) ++ons; if (m.getMessage().isNoteOff()) ++offs; }
    CHECK (ons == 1);
    CHECK (offs == 1);

    auto off = seqSettings();
    off.mode = Sequencer::Mode::Off;
    seq.setSettings (off);
    juce::MidiBuffer in2, out2;
    in2.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 10);
    in2.addEvent (juce::MidiMessage::pitchWheel (1, 9000), 20);
    seq.process (in2, out2, 512, { true, 120.0, 1.0 });
    CHECK (out2.getNumEvents() == 2);
}
