#include "TestHelpers.h"
#include "dsp/Lfo.h"
#include "dsp/SynthEngine.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/generators/catch_generators.hpp>

using namespace sg;
using namespace sgtest;
using Catch::Approx;

namespace
{
constexpr double fs = 48000.0;

EngineParams openParams()
{
    EngineParams p;
    p.osc1Wave = 0;          // Dreieck: klare Nulldurchgaenge
    p.cutoff = 16000.0f;
    p.filterEnvAmount = 0.0f;
    p.sustain = 1.0f;
    p.mixOsc1 = 0.5f;
    p.oversamplingIndex = 1;
    return p;
}

std::vector<float> render (SynthEngine& eng, size_t n, int note = 45)
{
    eng.noteOn (note, 1.0f);
    std::vector<float> out (n);
    for (size_t pos = 0; pos < n; pos += 256)
        eng.render (out.data() + pos, (int) std::min<size_t> (256, n - pos));
    return out;
}

std::vector<float> slice (const std::vector<float>& x, size_t from, size_t len)
{
    return { x.begin() + (long) from, x.begin() + (long) (from + len) };
}
} // namespace

TEST_CASE ("LFO: Frequenz und Wertebereich aller Wellenformen", "[lfo]")
{
    const auto wave = GENERATE (Lfo::Wave::Triangle, Lfo::Wave::Square, Lfo::Wave::Saw, Lfo::Wave::Ramp);
    Lfo l;
    l.prepare (fs);
    l.setWave (wave);
    std::vector<float> out (96000 * 2);
    for (auto& v : out) v = l.process (3.0f);
    float lo = 1.0f, hi = -1.0f;
    for (float v : out) { lo = std::min (lo, v); hi = std::max (hi, v); }
    CHECK (hi <= 1.0001f);
    CHECK (lo >= -1.0001f);
    CHECK (hi > 0.95f);
    CHECK (lo < -0.95f);
    CHECK (zeroCrossingFrequency (out, fs, 4800) == Approx (3.0).epsilon (0.01));
}

TEST_CASE ("LFO: Sample & Hold haelt den Wert pro Zyklus", "[lfo]")
{
    Lfo l;
    l.prepare (fs);
    l.setWave (Lfo::Wave::SampleHold);
    std::vector<float> out (48000);
    for (auto& v : out) v = l.process (4.0f); // 12000 Samples pro Zyklus
    // Nach der Glaettung (~1.5 ms) ist der Wert innerhalb eines Zyklus konstant
    CHECK (out[3000] == Approx (out[11000]).margin (1e-5));
    CHECK (out[15000] == Approx (out[23000]).margin (1e-5));
    CHECK (std::abs (out[11000] - out[23000]) > 1e-4); // neuer Zufallswert
}

TEST_CASE ("Patch: VCF IN mit OSC 2 umgeht den Mixer", "[patch]")
{
    PatchState patch;
    patch.connect (Dst::VcfIn, Src::Osc2);
    auto run = [&] (float mix1)
    {
        SynthEngine eng;
        eng.prepare (fs, 256);
        eng.setPatch (&patch);
        auto p = openParams();
        p.mixOsc1 = mix1;
        eng.setParams (p);
        eng.reset();
        return render (eng, 24000);
    };
    const auto a = run (1.0f), b = run (0.0f);
    float maxDiff = 0.0f;
    for (size_t i = 0; i < a.size(); ++i) maxDiff = std::max (maxDiff, std::abs (a[i] - b[i]));
    CHECK (maxDiff < 1.0e-6f);
    CHECK (rms (a) > 0.01f);

    // Ohne Kabel (Normalverbindung MIX) wirkt der Mixer
    patch.disconnect (Dst::VcfIn);
    const auto c = run (1.0f), d = run (0.0f);
    CHECK (std::abs (rms (c) - rms (d)) > 0.01f);
}

TEST_CASE ("Patch: ENV -> OSC1 PITCH erzeugt einen Pitch-Sweep (Kick)", "[patch]")
{
    PatchState patch;
    patch.connect (Dst::Osc1Pitch, Src::Env);
    SynthEngine eng;
    eng.prepare (fs, 256);
    eng.setPatch (&patch);
    auto p = openParams();
    p.modPitch = 0.7f;          // 0.49 * 4 = ~2 Oktaven
    p.attack = 0.0005f;
    p.decay = 0.15f;
    p.sustain = 0.0f;
    p.vcaEnvAmount = 0.0f;      // VCA offen, damit der Ton hoerbar bleibt
    eng.setParams (p);
    eng.reset();
    const auto out = render (eng, 96000);
    // Erste 10 ms: Huellkurve noch nahe 1 -> ~2 Oktaven ueber dem Grundton
    const double early = zeroCrossingFrequency (slice (out, 0, 480), fs, 0);
    const double late = zeroCrossingFrequency (slice (out, 72000, 24000), fs, 0);
    INFO ("frueh " << early << " Hz, spaet " << late << " Hz");
    CHECK (late == Approx (110.0).epsilon (0.01));
    CHECK (early > 2.5 * late);
}

TEST_CASE ("Patch: Attenuator invertiert (ENV -> ATT -> OSC1 PITCH)", "[patch]")
{
    PatchState patch;
    patch.connect (Dst::AttIn, Src::Env);
    patch.connect (Dst::Osc1Pitch, Src::AttOut);
    SynthEngine eng;
    eng.prepare (fs, 256);
    eng.setPatch (&patch);
    auto p = openParams();
    p.modPitch = 0.5f;          // 1 Oktave
    p.attenuator = -1.0f;
    p.vcaEnvAmount = 0.0f;
    eng.setParams (p);
    eng.reset();
    const auto out = render (eng, 48000, 57); // A3 = 220 Hz, Env voll (Sustain 1)
    const double f = zeroCrossingFrequency (slice (out, 24000, 24000), fs, 0);
    CHECK (f == Approx (110.0).epsilon (0.01)); // eine Oktave nach unten
}

TEST_CASE ("Patch: LFO -> MULT -> VCA CV moduliert die Lautstaerke", "[patch]")
{
    PatchState patch;
    patch.connect (Dst::MultIn, Src::Lfo);
    patch.connect (Dst::VcaCv, Src::Mult1);
    SynthEngine eng;
    eng.prepare (fs, 256);
    eng.setPatch (&patch);
    auto p = openParams();
    p.lfoWave = 1;      // Square
    p.lfoRate = 4.0f;   // 125 ms pro Halbwelle
    eng.setParams (p);
    eng.reset();
    const auto out = render (eng, 48000);
    const float on = rms (slice (out, 1500, 4000));         // erste Halbwelle: +1
    const float off = rms (slice (out, 6000 + 1500, 4000)); // zweite Halbwelle: -1 -> VCA zu
    INFO ("an " << on << ", aus " << off);
    CHECK (on > 0.05f);
    CHECK (off < on * 0.05f);
}

TEST_CASE ("Patch: Audio-Rate-Pfad nur bei Audioquellen an Steuereingaengen", "[patch]")
{
    PatchState patch;
    SynthEngine eng;
    eng.prepare (fs, 256);
    eng.setPatch (&patch);
    eng.setParams (openParams());
    eng.reset();
    std::vector<float> buf (256);

    eng.render (buf.data(), 256);
    CHECK_FALSE (eng.isUsingAudioRateModulation());

    patch.connect (Dst::VcfMod2, Src::Lfo);
    eng.render (buf.data(), 256);
    CHECK_FALSE (eng.isUsingAudioRateModulation());

    patch.connect (Dst::VcfIn, Src::Noise); // Audio am Audioeingang: kein Audio-Rate-Steuerpfad
    eng.render (buf.data(), 256);
    CHECK_FALSE (eng.isUsingAudioRateModulation());

    patch.connect (Dst::VcfMod1, Src::Osc2); // Filter-FM
    eng.render (buf.data(), 256);
    CHECK (eng.isUsingAudioRateModulation());

    patch.clear();
    patch.connect (Dst::AttIn, Src::Osc1);
    patch.connect (Dst::Osc2Pitch, Src::AttOut); // Audio ueber Attenuator -> Pitch-FM
    eng.render (buf.data(), 256);
    CHECK (eng.isUsingAudioRateModulation());
}

TEST_CASE ("Patch: Audio-Rate-FM bleibt stabil und endlich", "[patch][robust]")
{
    PatchState patch;
    patch.connect (Dst::VcfMod1, Src::Osc2);
    patch.connect (Dst::Osc1Pitch, Src::Osc2);
    patch.connect (Dst::VcfRes, Src::Noise);
    patch.connect (Dst::AttIn, Src::AttOut); // Rueckkopplung
    SynthEngine eng;
    eng.prepare (fs, 256);
    eng.setPatch (&patch);
    auto p = openParams();
    p.modPitch = 1.0f;
    p.resonance = 0.9f;
    p.filterEnvAmount = 1.0f;
    p.oversamplingIndex = 2;
    eng.setParams (p);
    eng.reset();
    const auto out = render (eng, 48000);
    CHECK (allFiniteNoDenormals (out));
    float peak = 0.0f;
    for (float v : out) peak = std::max (peak, std::abs (v));
    CHECK (peak < 4.0f);
}
