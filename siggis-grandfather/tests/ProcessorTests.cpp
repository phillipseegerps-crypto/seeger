#include "PluginProcessor.h"
#include "TestHelpers.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <set>

using Catch::Approx;

namespace
{
// APVTS/Timer brauchen eine initialisierte JUCE-Laufzeit (MessageManager)
struct JuceRuntime
{
    juce::ScopedJuceInitialiser_GUI init;
};
JuceRuntime& runtime()
{
    static JuceRuntime r;
    return r;
}

std::vector<float> renderNote (SiggisGrandfatherProcessor& proc, int note, int blocks)
{
    proc.setPlayConfigDetails (0, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buf (2, 512);
    std::vector<float> out;
    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0 && note >= 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.9f), 100);
        proc.processBlock (buf, midi);
        out.insert (out.end(), buf.getReadPointer (0), buf.getReadPointer (0) + 512);
    }
    return out;
}

float paramPlain (SiggisGrandfatherProcessor& proc, const juce::String& id)
{
    return proc.apvts.getRawParameterValue (id)->load();
}
} // namespace

TEST_CASE ("Parameter: eindeutige IDs, alle automatisierbar", "[params]")
{
    runtime();
    SiggisGrandfatherProcessor proc;
    std::set<juce::String> ids;
    for (auto* p : proc.getParameters())
    {
        auto* r = dynamic_cast<juce::RangedAudioParameter*> (p);
        REQUIRE (r != nullptr);
        CHECK (r->isAutomatable());
        CHECK (ids.insert (r->getParameterID()).second);
    }
    CHECK (ids.size() == 44 + 2 * pid::numSteps);
}

TEST_CASE ("Presets: Init + 99 Presets mit gueltigen Werten", "[presets]")
{
    runtime();
    SiggisGrandfatherProcessor proc;
    const auto& all = sgpresets::factoryPresets();
    REQUIRE (all.size() == 160);
    CHECK (all[0].name == "Init");
    CHECK (proc.getNumPrograms() == 160);

    std::set<juce::String> names, categories;
    for (const auto& p : all)
    {
        CHECK (names.insert (p.name).second);
        categories.insert (p.category);
        for (const auto& [id, value] : p.values)
        {
            auto* param = proc.apvts.getParameter (id);
            INFO (p.name << ": " << id);
            REQUIRE (param != nullptr);
            const auto range = param->getNormalisableRange();
            CHECK (value >= range.start);
            CHECK (value <= range.end);
        }
    }
    for (const char* c : { "Sub-Bass", "Rumble", "Sequenz", "Perkussion", "Drone", "FX", "Lead", "Atmo", "Pluck", "Stab" })
        CHECK (categories.count (c) == 1);
}

TEST_CASE ("Presets: Laden setzt Parameter, Kabel und Namen", "[presets]")
{
    runtime();
    SiggisGrandfatherProcessor proc;
    int kick = -1;
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        if (proc.getProgramName (i) == "Deep Kick") kick = i;
    REQUIRE (kick > 0);

    proc.setCurrentProgram (kick);
    CHECK (proc.getCurrentProgram() == kick);
    CHECK (proc.getPresetName() == "Deep Kick");
    CHECK (paramPlain (proc, pid::mod_pitch) == Approx (0.85f).margin (1e-4));
    CHECK (paramPlain (proc, pid::env_sustain) == Approx (0.0f));
    CHECK (proc.getPatch().sourceFor (sg::Dst::Osc1Pitch) == int (sg::Src::Env));

    // Zurueck auf Init: alle Defaults, keine Kabel
    proc.setCurrentProgram (0);
    CHECK (paramPlain (proc, pid::mod_pitch) == Approx (0.0f));
    CHECK (paramPlain (proc, pid::vcf_cutoff) == Approx (1200.0f).epsilon (1e-3));
    for (int d = 0; d < sg::numDst; ++d)
        CHECK_FALSE (proc.getPatch().isPatched (sg::Dst (d)));
}

TEST_CASE ("State: Roundtrip mit Parametern, Kabeln und MIDI-Learn", "[state]")
{
    runtime();
    juce::MemoryBlock blob;
    {
        SiggisGrandfatherProcessor a;
        a.apvts.getParameter (pid::vcf_cutoff)->setValueNotifyingHost (0.25f);
        a.apvts.getParameter (pid::osc2_semi)->setValueNotifyingHost (0.75f);
        a.connectCable (sg::Dst::VcfMod2, sg::Src::Osc2, 0xff5e8c6a);
        a.connectCable (sg::Dst::AttIn, sg::Src::Env, 0xffa4453b);

        // MIDI-Learn: CC 74 auf Cutoff anlernen
        int cutoffIndex = -1;
        auto params = a.getParameters();
        for (int i = 0; i < params.size(); ++i)
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (params[i]))
                if (r->getParameterID() == pid::vcf_cutoff) cutoffIndex = i;
        a.startMidiLearn (cutoffIndex);
        a.setPlayConfigDetails (0, 2, 48000.0, 64);
        a.prepareToPlay (48000.0, 64);
        juce::AudioBuffer<float> buf (2, 64);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 74, 64), 0);
        a.processBlock (buf, midi);
        CHECK (a.getLearnedCc (cutoffIndex) == 74);

        a.getStateInformation (blob);
    }

    SiggisGrandfatherProcessor b;
    b.setStateInformation (blob.getData(), (int) blob.getSize());
    // CC 74 (Wert 64) wurde direkt im Audio-Thread angewendet und mitgespeichert
    CHECK (b.apvts.getParameter (pid::vcf_cutoff)->getValue() == Approx (64.0f / 127.0f).margin (1e-4));
    CHECK (b.apvts.getParameter (pid::osc2_semi)->getValue() == Approx (0.75f).margin (1e-4));
    CHECK (b.getPatch().sourceFor (sg::Dst::VcfMod2) == int (sg::Src::Osc2));
    CHECK (b.getPatch().sourceFor (sg::Dst::AttIn) == int (sg::Src::Env));
    CHECK (b.getCableColour (sg::Dst::VcfMod2) == 0xff5e8c6au);
    CHECK_FALSE (b.getPatch().isPatched (sg::Dst::VcfIn));

    int cutoffIndex = -1;
    auto params = b.getParameters();
    for (int i = 0; i < params.size(); ++i)
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (params[i]))
            if (r->getParameterID() == pid::vcf_cutoff) cutoffIndex = i;
    CHECK (b.getLearnedCc (cutoffIndex) == 74);
}

TEST_CASE ("State: Bools mit normalisierten Zwischenwerten werden korrekt wiederhergestellt", "[state]")
{
    // Nachstellung des pluginval-Tests "Plugin state restoration"
    runtime();
    SiggisGrandfatherProcessor proc;
    auto* sync = proc.apvts.getParameter (pid::osc_sync);
    auto* gate = proc.apvts.getParameter (pid::seqGate (0));
    sync->setValueNotifyingHost (0.0f);
    gate->setValueNotifyingHost (1.0f);
    juce::MemoryBlock blob;
    proc.getStateInformation (blob);

    sync->setValueNotifyingHost (0.24f);  // plain bleibt 0
    gate->setValueNotifyingHost (0.66f);  // plain bleibt 1
    proc.setStateInformation (blob.getData(), (int) blob.getSize());
    CHECK (sync->getValue() == Approx (0.0f).margin (1e-6));
    CHECK (gate->getValue() == Approx (1.0f).margin (1e-6));
}

TEST_CASE ("State: Kabel ziehen stellt die Normalverbindung wieder her", "[state]")
{
    runtime();
    SiggisGrandfatherProcessor proc;
    CHECK (proc.getPatch().effectiveSource (sg::Dst::VcfMod1) == int (sg::Src::Env));
    proc.connectCable (sg::Dst::VcfMod1, sg::Src::Lfo, sgpresets::cableColours[0]);
    CHECK (proc.getPatch().effectiveSource (sg::Dst::VcfMod1) == int (sg::Src::Lfo));
    proc.disconnectCable (sg::Dst::VcfMod1);
    CHECK (proc.getPatch().effectiveSource (sg::Dst::VcfMod1) == int (sg::Src::Env));
}

TEST_CASE ("User-Preset: Speichern und Laden ueber Datei", "[presets]")
{
    runtime();
    const auto file = juce::File::createTempFile (".sgpreset");
    {
        SiggisGrandfatherProcessor a;
        a.apvts.getParameter (pid::vcf_res)->setValueNotifyingHost (0.66f);
        a.connectCable (sg::Dst::Osc1Pw, sg::Src::Lfo, sgpresets::cableColours[2]);
        REQUIRE (a.saveUserPreset (file));
    }
    SiggisGrandfatherProcessor b;
    REQUIRE (b.loadUserPreset (file));
    CHECK (b.apvts.getParameter (pid::vcf_res)->getValue() == Approx (0.66f).margin (1e-4));
    CHECK (b.getPatch().sourceFor (sg::Dst::Osc1Pw) == int (sg::Src::Lfo));
    CHECK (b.getPresetName() == file.getFileNameWithoutExtension());
    file.deleteFile();
}

TEST_CASE ("Processor: Stille ohne Noten, Klang mit Note, alles endlich", "[processor]")
{
    runtime();
    SiggisGrandfatherProcessor proc;
    const auto silent = renderNote (proc, -1, 20);
    CHECK (sgtest::rms (silent) == 0.0f);

    SiggisGrandfatherProcessor proc2;
    const auto sound = renderNote (proc2, 36, 40);
    CHECK (sgtest::rms (sound) > 0.01f);
    CHECK (sgtest::allFiniteNoDenormals (sound));
}

namespace
{
/** Simulierter Host-Transport. */
struct FakePlayHead final : juce::AudioPlayHead
{
    double bpm = 140.0, ppq = 0.0;
    bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm (bpm);
        info.setPpqPosition (ppq);
        info.setIsPlaying (playing);
        return info;
    }
};
} // namespace

TEST_CASE ("Processor: Sequencer-Preset laeuft synchron zum Host", "[processor][seq]")
{
    runtime();
    SiggisGrandfatherProcessor proc;
    int hypno = -1;
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        if (proc.getProgramName (i) == "Hypno 140") hypno = i;
    REQUIRE (hypno > 0);
    proc.setCurrentProgram (hypno);

    FakePlayHead head;
    proc.setPlayHead (&head);
    proc.setPlayConfigDetails (0, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);

    juce::AudioBuffer<float> buf (2, 512);
    std::vector<float> out;
    std::set<int> stepsSeen;
    for (int b = 0; b < 200; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 36, 0.9f), 0);
        proc.processBlock (buf, midi);
        out.insert (out.end(), buf.getReadPointer (0), buf.getReadPointer (0) + 512);
        stepsSeen.insert (proc.uiSeqStep.load());
        head.ppq += 512.0 * head.bpm / 60.0 / 48000.0;
    }
    CHECK (sgtest::rms (out) > 0.005f);
    CHECK (sgtest::allFiniteNoDenormals (out));
    CHECK (stepsSeen.size() >= 8); // ~2 Sekunden bei 140 BPM = ~18 Sechzehntel
    proc.setPlayHead (nullptr);
}

TEST_CASE ("Processor: LFO-Host-Sync folgt der Songposition", "[processor][lfo]")
{
    runtime();
    SiggisGrandfatherProcessor proc;
    proc.apvts.getParameter (pid::lfo_sync)->setValueNotifyingHost (1.0f);
    // Division 1/1 (Index 2): ein Zyklus pro Takt; Dreieck
    auto* div = proc.apvts.getParameter (pid::lfo_div);
    div->setValueNotifyingHost (div->convertTo0to1 (2.0f));

    FakePlayHead head;
    head.bpm = 120.0;
    proc.setPlayHead (&head);
    proc.setPlayConfigDetails (0, 2, 48000.0, 64);
    proc.prepareToPlay (48000.0, 64);
    juce::AudioBuffer<float> buf (2, 64);

    auto lfoAt = [&] (double ppq)
    {
        head.ppq = ppq;
        juce::MidiBuffer midi;
        proc.processBlock (buf, midi);
        return proc.uiLfoValue.load();
    };
    // Dreieck: Phase 0 -> -1, Phase 0.5 (2 Viertel) -> +1, Phase 0.25 -> 0
    CHECK (lfoAt (0.0) == Approx (-1.0f).margin (0.02f));
    CHECK (lfoAt (2.0) == Approx (1.0f).margin (0.02f));
    CHECK (lfoAt (5.0) == Approx (0.0f).margin (0.02f)); // 5 Viertel = Phase 0.25
    proc.setPlayHead (nullptr);
}

TEST_CASE ("Processor: wechselnde und zu grosse Blockgroessen (Host-Verhalten)", "[processor][robust]")
{
    runtime();
    SiggisGrandfatherProcessor proc;
    proc.setPlayConfigDetails (0, 2, 44100.0, 128);
    proc.prepareToPlay (44100.0, 128); // Host kuendigt 128 an ...
    const int sizes[] { 1, 7, 128, 33, 512, 2048, 64, 3 }; // ... und liefert anderes
    std::vector<float> all;
    for (int round = 0; round < 20; ++round)
        for (int n : sizes)
        {
            juce::AudioBuffer<float> buf (2, n);
            juce::MidiBuffer midi;
            if (round % 4 == 0 && n > 2) midi.addEvent (juce::MidiMessage::noteOn (1, 40, 0.8f), n / 2);
            if (round % 4 == 2) midi.addEvent (juce::MidiMessage::noteOff (1, 40), 0);
            proc.processBlock (buf, midi);
            all.insert (all.end(), buf.getReadPointer (1), buf.getReadPointer (1) + n);
        }
    CHECK (sgtest::allFiniteNoDenormals (all));
    CHECK (sgtest::rms (all) > 0.001f);

    // Mono-Ausgangsbus
    proc.releaseResources();
    proc.setPlayConfigDetails (0, 1, 48000.0, 256);
    proc.prepareToPlay (48000.0, 256);
    juce::AudioBuffer<float> mono (1, 256);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 40, 0.8f), 0);
    proc.processBlock (mono, midi);
    std::vector<float> m (mono.getReadPointer (0), mono.getReadPointer (0) + 256);
    CHECK (sgtest::allFiniteNoDenormals (m));
}

TEST_CASE ("Processor: alle Factory-Presets klingen ohne NaN", "[processor][presets]")
{
    runtime();
    for (int i = 0; i < (int) sgpresets::factoryPresets().size(); ++i)
    {
        SiggisGrandfatherProcessor proc;
        proc.setCurrentProgram (i);
        const auto out = renderNote (proc, 36, 60);
        INFO ("Preset " << proc.getProgramName (i));
        CHECK (sgtest::allFiniteNoDenormals (out));
        float peak = 0.0f;
        for (float v : out) peak = std::max (peak, std::abs (v));
        CHECK (peak < 2.0f);
        CHECK (peak > 0.03f); // hoerbar (ueber -30 dBFS)
    }
}

TEST_CASE ("Presets: GUI-Wechsel blendet klickfrei um, gehaltene Note klingt weiter", "[presets][click]")
{
    runtime();
    SiggisGrandfatherProcessor proc;
    auto find = [&] (const char* name)
    {
        for (int i = 0; i < proc.getNumPrograms(); ++i)
            if (proc.getProgramName (i) == name) return i;
        return -1;
    };
    const int from = find ("Warm Sub"), to = find ("Saw Sub");
    REQUIRE (from > 0);
    REQUIRE (to > 0);

    // Ohne laufendes Audio: sofortiger Wechsel
    proc.requestFactoryPreset (from);
    CHECK (proc.getPresetName() == "Warm Sub");

    proc.setPlayConfigDetails (0, 2, 48000.0, 256);
    proc.prepareToPlay (48000.0, 256);
    juce::AudioBuffer<float> buf (2, 256);
    std::vector<float> out;
    auto block = [&] (bool noteOn)
    {
        juce::MidiBuffer midi;
        if (noteOn) midi.addEvent (juce::MidiMessage::noteOn (1, 36, 0.9f), 0);
        proc.processBlock (buf, midi);
        out.insert (out.end(), buf.getReadPointer (0), buf.getReadPointer (0) + 256);
    };
    block (true);
    for (int b = 0; b < 40; ++b) block (false);
    const size_t switchAt = out.size();

    // Laufendes Audio: Wechsel wird erst nach dem Ausblenden angewendet
    proc.requestFactoryPreset (to);
    CHECK (proc.getCurrentProgram() == to);
    CHECK (proc.getPresetName() == "Warm Sub");
    int blocksUntilApplied = 0;
    while (proc.getPresetName() != "Saw Sub" && blocksUntilApplied < 20)
    {
        block (false);
        proc.dispatchPendingPresetChange();
        ++blocksUntilApplied;
    }
    CHECK (proc.getPresetName() == "Saw Sub");
    CHECK (blocksUntilApplied <= 3); // 5 ms Blende = 240 Samples
    for (int b = 0; b < 40; ++b) block (false);

    // Vor dem Wechsel laut, dazwischen ein stummer Punkt, danach wieder laut
    auto windowRms = [&] (size_t from, size_t n) { return sgtest::rms (std::vector<float> (out.begin() + (long) from, out.begin() + (long) (from + n))); };
    const float before = windowRms (switchAt - 4096, 4096);
    float quietest = 1.0f;
    for (size_t i = switchAt; i + 32 < switchAt + 256 * 4; i += 16)
        quietest = std::min (quietest, windowRms (i, 32));
    const float after = windowRms (out.size() - 4096, 4096);
    INFO ("RMS vorher " << before << ", Minimum " << quietest << ", nachher " << after);
    CHECK (before > 0.02f);
    CHECK (quietest < before * 0.01f); // Umschaltung passiert im Stummen
    CHECK (after > 0.02f);             // gehaltene Taste klingt mit dem neuen Preset weiter

    // Ein Klick ist ein Knick/Sprung im Verlauf: groesste zweite Differenz waehrend der Blende
    // darf nicht ueber der des Normalbetriebs liegen (Saw Sub hat selbst Saegezahn-Spruenge).
    auto maxKink = [&] (size_t a, size_t b)
    {
        float m = 0.0f;
        for (size_t i = a + 2; i < b; ++i) m = std::max (m, std::abs (out[i] - 2.0f * out[i - 1] + out[i - 2]));
        return m;
    };
    const float normal = std::max (maxKink (switchAt - 4096, switchAt), maxKink (out.size() - 4096, out.size()));
    const float during = maxKink (switchAt, switchAt + 256 * (size_t) (blocksUntilApplied + 2));
    INFO ("max. Knick normal " << normal << ", waehrend Wechsel " << during);
    CHECK (during <= normal * 2.0f); // Restknick liegt bei ca. -90 dBFS

    // Gegenprobe: harter Wechsel ohne Blende erzeugt einen deutlich groesseren Knick
    out.clear();
    proc.setCurrentProgram (from);
    for (int b = 0; b < 40; ++b) block (b == 0);
    const size_t hardAt = out.size();
    proc.setCurrentProgram (to);
    for (int b = 0; b < 4; ++b) block (false);
    const float hard = maxKink (hardAt - 2, hardAt + 1024);
    INFO ("harter Wechsel: Knick " << hard);
    CHECK (hard > during * 5.0f);
}

TEST_CASE ("Messung: Lautheit aller Presets (nur manuell)", "[.loudness]")
{
    runtime();
    for (int i = 0; i < (int) sgpresets::factoryPresets().size(); ++i)
    {
        SiggisGrandfatherProcessor proc;
        proc.setCurrentProgram (i);
        const auto out = renderNote (proc, 48, 120);
        float peak = 0.0f;
        for (float v : out) peak = std::max (peak, std::abs (v));
        std::printf ("%-12s %-20s RMS %6.1f dB  Peak %6.1f dB\n", sgpresets::factoryPresets()[(size_t) i].category.toRawUTF8(),
                     proc.getProgramName (i).toRawUTF8(), sgtest::toDb (sgtest::rms (out)), sgtest::toDb (peak));
    }
}
