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

    VougeoderProcessor proc;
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
    VougeoderProcessor proc (false);
    std::set<juce::String> ids;
    for (auto* prm : proc.getParameters())
    {
        auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm);
        REQUIRE (r != nullptr);
        CHECK (r->isAutomatable());
        CHECK (ids.insert (r->getParameterID()).second);
    }
    CHECK (ids.size() == 38 + pid::numBandControls);
}

TEST_CASE ("Busse: Instrument und Effekt mit Sidechain, Stereo/Mono", "[processor]")
{
    runtime();
    for (bool fx : { false, true })
    {
        VougeoderProcessor proc (fx);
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
    rig.set (pid::mod_source, 1.0f); // nur Sidechain: kein Vorschau-Pfad
    const auto voice = noise (0.3f, 48000, 5);
    const std::vector<float> none;

    const auto silentNoNote = rig.run (voice, none, 24000);
    CHECK (swtest::rms (silentNoNote, 12000) < 1.0e-4f); // ohne Note kein Traeger und kein Zischpfad

    Rig rig2 (false);
    rig2.set (pid::mod_source, 1.0f);
    rig2.set (pid::sibilance, 0.0f);
    const auto played = rig2.run (voice, none, 48000, 48);
    CHECK (swtest::rms (played, 24000) > 0.02f);
    CHECK (swtest::allFiniteNoDenormals (played));

    Rig rig3 (false);
    rig3.set (pid::mod_source, 1.0f);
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
    rig.set (pid::mod_source, 1.0f);
    rig.set (pid::sibilance, 0.0f);
    rig.set (pid::drone, 0.0f);
    const auto car = noise (0.3f, 48000, 3), mod = noise (0.3f, 48000, 4);
    const auto out = rig.run (mod, car, 48000);
    const float ratio = swtest::toDb (swtest::rms (out, 24000) / swtest::rms (mod, 24000));
    INFO ("Ausgang/Modulator " << ratio << " dB (inkl. Volume -6 dB)");
    CHECK (ratio == Approx (-6.0f).margin (4.0f));

    Rig quiet (true);
    quiet.set (pid::mod_source, 1.0f);
    quiet.set (pid::sibilance, 0.0f);
    quiet.set (pid::drone, 0.0f);
    const auto noMod = quiet.run ({}, car, 48000);
    CHECK (swtest::rms (noMod, 24000) < 1.0e-4f);
}

TEST_CASE ("State: Roundtrip inkl. Bool/Choice und Presetname", "[state]")
{
    runtime();
    VougeoderProcessor a (false);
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

    VougeoderProcessor b (false);
    b.setStateInformation (block.getData(), (int) block.getSize());
    auto plain = [&b] (const char* id) { return b.apvts.getRawParameterValue (id)->load(); };
    CHECK (plain (pid::mode) == Approx (1.0f));
    CHECK (plain (pid::bands) == Approx (2.0f));
    CHECK (plain (pid::hold) == Approx (1.0f));
    CHECK (plain (pid::shift) == Approx (-0.75f).margin (1e-4));
    CHECK (b.apvts.getRawParameterValue (pid::band (3))->load() == Approx (0.2f).margin (1e-4));
    CHECK (plain (pid::car_mono) == Approx (1.0f));
}

TEST_CASE ("Presets: Anzahl, Namen eindeutig, Werte im Bereich, Kategorien", "[presets]")
{
    runtime();
    VougeoderProcessor proc (false);
    const auto& all = swpresets::factoryPresets();
    CHECK (all.size() == 64);
    CHECK (all[0].name == "Init");
    std::set<juce::String> names, categories;
    for (const auto& pr : all)
    {
        CHECK (names.insert (pr.name).second);
        categories.insert (pr.category);
        for (const auto& [id, value] : pr.values)
        {
            auto* prm = proc.apvts.getParameter (id);
            INFO (pr.name << ": " << id);
            REQUIRE (prm != nullptr);
            CHECK (value >= prm->getNormalisableRange().start);
            CHECK (value <= prm->getNormalisableRange().end);
        }
        for (const auto& c : pr.cables)
        {
            CHECK (int (c.dst) >= 0);
            CHECK (int (c.dst) < sw::numDst);
            CHECK (int (c.src) < sw::numSrc);
        }
    }
    for (const char* c : { "Robot", "Choir", "Drums", "Filterbank", "FX", "Techno" })
        CHECK (categories.count (c) == 1);
}

TEST_CASE ("Presets: alle klingen sofort, ohne Sidechain, MIDI oder Spur-Audio (beide Varianten)", "[presets][processor]")
{
    runtime();
    for (bool fx : { false, true })
        for (int i = 0; i < (int) swpresets::factoryPresets().size(); ++i)
        {
            Rig rig (fx);
            rig.proc.setCurrentProgram (i);
            const auto out = rig.run ({}, {}, 96000); // nichts angeschlossen, nichts gespielt
            INFO ((fx ? "FX " : "Instrument ") << rig.proc.getProgramName (i));
            CHECK (swtest::allFiniteNoDenormals (out));
            float peak = 0.0f;
            for (float v : out) peak = std::max (peak, std::abs (v));
            CHECK (peak < 1.5f);
            CHECK (peak > 0.02f);
            CHECK (rig.proc.uiInternalVoice.load());
        }
}

TEST_CASE ("Presets: alle klingen mit Stimme + Note, keine NaN, Pegel im Rahmen", "[presets][processor]")
{
    runtime();
    const auto voice = noise (0.25f, 96000, 21);
    for (int i = 1; i < (int) swpresets::factoryPresets().size(); ++i)
    {
        Rig rig (false);
        rig.proc.setCurrentProgram (i);
        const auto out = rig.run (voice, {}, 96000, 48);
        INFO ("Preset " << rig.proc.getProgramName (i));
        CHECK (swtest::allFiniteNoDenormals (out));
        float peak = 0.0f;
        for (float v : out) peak = std::max (peak, std::abs (v));
        CHECK (peak < 1.5f);
        CHECK (peak > 0.02f);
    }
}

TEST_CASE ("Messung: Pegel aller Presets (nur manuell)", "[.loudness]")
{
    runtime();
    const auto voice = noise (0.25f, 96000, 21);
    for (int i = 1; i < (int) swpresets::factoryPresets().size(); ++i)
    {
        Rig rig (false);
        rig.proc.setCurrentProgram (i);
        const auto out = rig.run (voice, {}, 96000, 48);
        float peak = 0.0f;
        for (float v : out) peak = std::max (peak, std::abs (v));
        std::printf ("%-11s %-18s RMS %6.1f dB  Peak %6.1f dB\n", swpresets::factoryPresets()[(size_t) i].category.toRawUTF8(),
                     rig.proc.getProgramName (i).toRawUTF8(), swtest::toDb (swtest::rms (out, 48000)), swtest::toDb (peak));
    }
}

TEST_CASE ("Presets: GUI-Wechsel blendet klickfrei um", "[presets][click]")
{
    runtime();
    Rig rig (false);
    rig.proc.setCurrentProgram (1);
    const auto voice = noise (0.25f, 48000, 4);
    rig.run (voice, {}, 24064, 48);
    rig.proc.requestFactoryPreset (2);
    CHECK (rig.proc.getPresetName() == swpresets::factoryPresets()[1].name); // erst nach der Blende
    int blocks = 0;
    while (rig.proc.getPresetName() != swpresets::factoryPresets()[2].name && blocks < 20)
    {
        rig.run (voice, {}, 256);
        rig.proc.dispatchPendingPresetChange();
        ++blocks;
    }
    CHECK (rig.proc.getPresetName() == swpresets::factoryPresets()[2].name);
    CHECK (blocks <= 3);
}

TEST_CASE ("Vorschau-Pfad: tritt zur Seite, sobald echtes Signal kommt", "[processor][preview]")
{
    runtime();
    // Instrument: nichts angeschlossen -> interne Stimme + Drone
    Rig rig (false);
    rig.run ({}, {}, 4096);
    CHECK (rig.proc.uiInternalVoice.load());
    CHECK (rig.proc.uiAutoCarrier.load());

    // Sidechain-Signal kommt an -> interne Stimme aus, Drone bleibt bis zur ersten Note
    rig.run (noise (0.2f, 4096, 3), {}, 4096);
    CHECK_FALSE (rig.proc.uiInternalVoice.load());
    CHECK (rig.proc.uiAutoCarrier.load());

    // Erste Note -> Drone aus; danach bleibt es dabei, auch wenn der Sidechain wieder schweigt
    rig.run (noise (0.2f, 4096, 4), {}, 4096, 48);
    CHECK_FALSE (rig.proc.uiAutoCarrier.load());
    rig.run ({}, {}, 4096);
    CHECK_FALSE (rig.proc.uiInternalVoice.load());

    // Mit Sidechain-Modus ohne Eingang: still (kein Vorschau-Pfad)
    Rig strict (false);
    strict.set (pid::mod_source, 1.0f);
    strict.set (pid::sibilance, 0.0f);
    const auto out = strict.run ({}, {}, 48000);
    CHECK (swtest::rms (out, 24000) < 1.0e-4f);

    // FX: leere Spur -> interner Traeger; Ton auf der Spur -> Spur wird Traeger
    Rig fxRig (true);
    fxRig.run ({}, {}, 4096);
    CHECK (fxRig.proc.uiAutoCarrier.load());
    fxRig.run ({}, noise (0.2f, 4096, 5), 4096);
    CHECK_FALSE (fxRig.proc.uiAutoCarrier.load());

    // Intern-Modus: Stimme bleibt auch mit Sidechain-Signal
    Rig internal (false);
    internal.set (pid::mod_source, 2.0f);
    internal.run (noise (0.2f, 4096, 6), {}, 4096);
    CHECK (internal.proc.uiInternalVoice.load());
}

TEST_CASE ("Messung: Pegel aller Presets im Vorschau-Pfad (nur manuell)", "[.preview]")
{
    runtime();
    for (bool fx : { false, true })
        for (int i = 0; i < (int) swpresets::factoryPresets().size(); ++i)
        {
            Rig rig (fx);
            rig.proc.setCurrentProgram (i);
            const auto out = rig.run ({}, {}, 144000);
            float peak = 0.0f;
            for (float v : out) peak = std::max (peak, std::abs (v));
            std::printf ("%s %-18s RMS %6.1f dB  Peak %6.1f dB\n", fx ? "FX " : "INS", rig.proc.getProgramName (i).toRawUTF8(),
                         swtest::toDb (swtest::rms (out, 96000)), swtest::toDb (peak));
        }
}
