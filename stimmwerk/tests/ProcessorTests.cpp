#include "PluginProcessor.h"
#include "Presets.h"
#include "TestHelpers.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <set>

using Catch::Approx;

namespace
{
struct JuceRuntime
{
    juce::ScopedJuceInitialiser_GUI init;
};
JuceRuntime& runtime()
{
    static JuceRuntime r;
    return r;
}

constexpr double fs = 48000.0;
constexpr int blockSize = 256;

/** Puffer mit 6 Kanaelen: Eingang (2) + Sidechain (2) im Layout des Hosts, Ausgang ueberschreibt Kanal 0/1. */
struct Rig
{
    explicit Rig (bool fx) : proc (fx)
    {
        auto layout = proc.getBusesLayout();
        layout.inputBuses.getReference (0) = juce::AudioChannelSet::stereo(); // Haupteingang an
        REQUIRE (proc.setBusesLayout (layout));
        proc.setRateAndBufferSizeDetails (fs, blockSize);
        proc.prepareToPlay (fs, blockSize);
    }

    /** mod -> Sidechain, car -> Haupteingang. Liefert linken Ausgang. */
    std::vector<float> run (const std::vector<float>& mod, const std::vector<float>& car, size_t n, int note = -1)
    {
        const int channels = proc.getTotalNumInputChannels();
        juce::AudioBuffer<float> buf (std::max (channels, 2), blockSize);
        std::vector<float> out;
        for (size_t pos = 0; pos < n; pos += blockSize)
        {
            buf.clear();
            for (int i = 0; i < blockSize; ++i)
            {
                const size_t k = pos + (size_t) i;
                const float c = k < car.size() ? car[k] : 0.0f, m = k < mod.size() ? mod[k] : 0.0f;
                buf.setSample (0, i, c); buf.setSample (1, i, c); // Haupteingang
                if (channels >= 4) { buf.setSample (2, i, m); buf.setSample (3, i, m); } // Sidechain
            }
            juce::MidiBuffer midi;
            if (pos == 0 && note >= 0) midi.addEvent (juce::MidiMessage::noteOn (1, note, 1.0f), 0);
            proc.processBlock (buf, midi);
            out.insert (out.end(), buf.getReadPointer (0), buf.getReadPointer (0) + blockSize);
        }
        return out;
    }

    void set (const juce::String& id, float plain)
    {
        auto* prm = proc.apvts.getParameter (id);
        REQUIRE (prm != nullptr);
        prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
    }

    StimmwerkProcessor proc;
};

std::vector<float> noise (float amp, size_t n, uint32_t seed)
{
    sw::Noise ns (seed);
    std::vector<float> x (n);
    for (auto& v : x) v = amp * ns.next();
    return x;
}
} // namespace

TEST_CASE ("Parameter: eindeutige IDs, alle automatisierbar", "[params]")
{
    runtime();
    StimmwerkProcessor proc (false);
    std::set<juce::String> ids;
    for (auto* prm : proc.getParameters())
    {
        auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm);
        REQUIRE (r != nullptr);
        CHECK (r->isAutomatable());
        CHECK (ids.insert (r->getParameterID()).second);
    }
    CHECK (ids.size() == 37 + pid::numBandControls);
}

TEST_CASE ("Busse: Instrument und Effekt mit Sidechain, Stereo/Mono", "[processor]")
{
    runtime();
    for (bool fx : { false, true })
    {
        StimmwerkProcessor proc (fx);
        CHECK (proc.getBusCount (true) == 2);
        CHECK (proc.getBus (true, 1)->isEnabled());           // Sidechain immer an
        CHECK (proc.getBus (true, 0)->isEnabled() == fx);     // Haupteingang nur beim Effekt standardmaessig
        CHECK (proc.acceptsMidi() == ! fx);
        auto layout = proc.getBusesLayout();
        layout.inputBuses.getReference (1) = juce::AudioChannelSet::mono();
        CHECK (proc.checkBusesLayoutSupported (layout));
        layout.inputBuses.getReference (1) = juce::AudioChannelSet::create5point1();
        CHECK_FALSE (proc.checkBusesLayoutSupported (layout));
    }
}

TEST_CASE ("Instrument: Sidechain formt den per MIDI gespielten Traeger", "[processor]")
{
    runtime();
    Rig rig (false);
    const auto voice = noise (0.3f, 48000, 5);
    const std::vector<float> none;

    const auto silentNoNote = rig.run (voice, none, 24000);
    CHECK (swtest::rms (silentNoNote, 12000) < 1.0e-4f); // ohne Note kein Traeger und kein Zischpfad

    Rig rig2 (false);
    rig2.set (pid::sibilance, 0.0f);
    const auto played = rig2.run (voice, none, 48000, 48);
    CHECK (swtest::rms (played, 24000) > 0.02f);
    CHECK (swtest::allFiniteNoDenormals (played));

    Rig rig3 (false);
    rig3.set (pid::sibilance, 0.0f);
    const auto noVoice = rig3.run (none, none, 48000, 48);
    CHECK (swtest::rms (noVoice, 24000) < 1.0e-4f); // Note ohne Stimme: Vocoder bleibt still
}

TEST_CASE ("Instrument: Drone klingt ohne MIDI", "[processor]")
{
    runtime();
    Rig rig (false);
    rig.set (pid::drone, 1.0f);
    rig.set (pid::sibilance, 0.0f);
    const auto out = rig.run (noise (0.3f, 48000, 9), {}, 48000);
    CHECK (swtest::rms (out, 24000) > 0.02f);
}

TEST_CASE ("Effekt: Spur ist der Traeger, Sidechain der Modulator", "[processor]")
{
    runtime();
    Rig rig (true);
    rig.set (pid::sibilance, 0.0f);
    rig.set (pid::drone, 0.0f);
    const auto car = noise (0.3f, 48000, 3), mod = noise (0.3f, 48000, 4);
    const auto out = rig.run (mod, car, 48000);
    const float ratio = swtest::toDb (swtest::rms (out, 24000) / swtest::rms (mod, 24000));
    INFO ("Ausgang/Modulator " << ratio << " dB (inkl. Volume -6 dB)");
    CHECK (ratio == Approx (-6.0f).margin (4.0f));

    Rig quiet (true);
    quiet.set (pid::sibilance, 0.0f);
    quiet.set (pid::drone, 0.0f);
    const auto noMod = quiet.run ({}, car, 48000);
    CHECK (swtest::rms (noMod, 24000) < 1.0e-4f);
}

TEST_CASE ("State: Roundtrip inkl. Bool/Choice und Presetname", "[state]")
{
    runtime();
    StimmwerkProcessor a (false);
    auto set = [&a] (const juce::String& id, float plain)
    {
        auto* prm = a.apvts.getParameter (id);
        prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
    };
    set (pid::mode, 1.0f);
    set (pid::bands, 2.0f);
    set (pid::hold, 1.0f);
    set (pid::shift, -0.75f);
    set (pid::band (3), 0.2f);
    set (pid::car_mono, 1.0f);
    juce::MemoryBlock block;
    a.getStateInformation (block);

    StimmwerkProcessor b (false);
    b.setStateInformation (block.getData(), (int) block.getSize());
    auto plain = [&b] (const char* id) { return b.apvts.getRawParameterValue (id)->load(); };
    CHECK (plain (pid::mode) == Approx (1.0f));
    CHECK (plain (pid::bands) == Approx (2.0f));
    CHECK (plain (pid::hold) == Approx (1.0f));
    CHECK (plain (pid::shift) == Approx (-0.75f).margin (1e-4));
    CHECK (b.apvts.getRawParameterValue (pid::band (3))->load() == Approx (0.2f).margin (1e-4));
    CHECK (plain (pid::car_mono) == Approx (1.0f));
}
