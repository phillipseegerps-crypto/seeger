#include "PluginProcessor.h"
#include "TestHelpers.h"
#include "dsp/VocoderEngine.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

using namespace sw;
using namespace swtest;

namespace
{
constexpr double fs = 48000.0;

std::vector<float> sine (float hz, float amp, size_t n)
{
    std::vector<float> x (n);
    for (size_t i = 0; i < n; ++i) x[i] = amp * std::sin (twoPi * hz * float (i) / float (fs));
    return x;
}
std::vector<float> noise (float amp, size_t n, uint32_t seed = 77)
{
    Noise ns (seed);
    std::vector<float> x (n);
    for (auto& v : x) v = amp * ns.next();
    return x;
}
std::vector<float> run (VocoderEngine& e, const std::vector<float>* mod, const std::vector<float>& car, size_t n)
{
    std::vector<float> l (n), r (n);
    for (size_t pos = 0; pos < n; pos += 256)
    {
        const int len = (int) std::min<size_t> (256, n - pos); // n muss kein Vielfaches der Blockgroesse sein
        e.render (mod ? mod->data() + pos : nullptr, car.data() + pos, l.data() + pos, r.data() + pos, len);
    }
    return l;
}
float bandDb (const std::vector<float>& x, float lo, float hi, size_t from)
{
    std::vector<float> seg (x.begin() + (long) from, x.begin() + (long) from + (1 << 15));
    const auto p = powerSpectrum (seg, 15);
    const double binHz = fs / double (1 << 15);
    double e = 1e-30;
    for (size_t b = size_t (lo / binHz); b < size_t (hi / binHz) && b < p.size(); ++b) e += p[b];
    return float (10.0 * std::log10 (e));
}
EngineParams externalCarrier()
{
    EngineParams p;
    p.carrierSource = 1;
    p.sibilance = 0.0f;
    return p;
}
} // namespace

TEST_CASE ("Patchbay: Normalverbindung = jedes Band folgt seiner eigenen Huellkurve", "[patch]")
{
    VocoderEngine e;
    PatchState patch;
    e.setPatch (&patch);
    e.prepare (fs, 256);
    e.setParams (externalCarrier());
    e.reset();
    const auto mod = sine (FilterBank::lowestHz * 1.0f, 0.3f, 48000); // nur Band 1 angeregt
    run (e, &mod, noise (0.3f, 48000), 48000);
    CHECK (e.getSourceValue (Src::Env1) > 0.05f);
    CHECK (e.getSourceValue (Src::Env10) < e.getSourceValue (Src::Env1) * 0.01f);
    CHECK (e.getSourceValue (Src::ModLevel) > 0.1f);
}

TEST_CASE ("Patchbay: Kreuz-Patch legt die Huellkurve von Band 2 auf Band 9", "[patch]")
{
    // Modulator nur im tiefen Bereich (Band 2), Ausgang soll im hohen Bereich (Band 9) erscheinen
    VocoderEngine e;
    PatchState patch;
    e.setPatch (&patch);
    e.prepare (fs, 256);
    e.setParams (externalCarrier());
    const float ratio = std::pow (FilterBank::highestHz / FilterBank::lowestHz, 1.0f / 9.0f);
    const float f2 = FilterBank::lowestHz * ratio, f9 = FilterBank::lowestHz * std::pow (ratio, 8.0f);
    const auto mod = sine (f2, 0.3f, 96000);
    const auto car = noise (0.3f, 96000);

    e.reset();
    const auto normal = run (e, &mod, car, 96000);
    patch.connect (Dst::Vca9, Src::Env2);
    e.reset();
    const auto crossed = run (e, &mod, car, 96000);
    const float hiNormal = bandDb (normal, f9 / 1.3f, f9 * 1.3f, 48000);
    const float hiCrossed = bandDb (crossed, f9 / 1.3f, f9 * 1.3f, 48000);
    INFO ("Band 9: normal " << hiNormal << " dB, gekreuzt " << hiCrossed << " dB");
    CHECK (hiCrossed - hiNormal > 20.0f);
}

TEST_CASE ("Patchbay: LFO auf einen VCA zerhackt das Band rhythmisch", "[patch]")
{
    VocoderEngine e;
    PatchState patch;
    e.setPatch (&patch);
    e.prepare (fs, 256);
    auto p = externalCarrier();
    p.mode = 1;          // Filterbank: kein Modulator noetig
    p.bandLevel.fill (0.0f);
    p.bandLevel[4] = 1.0f;
    p.lfoWave = 1;       // Square
    p.lfoRate = 4.0f;
    e.setParams (p);
    e.reset();
    patch.connect (Dst::Vca5, Src::Lfo);
    const auto out = run (e, nullptr, noise (0.3f, 48000), 48000);
    // Pegel in 10-ms-Fenstern: muss zwischen laut und (fast) still wechseln
    float lo = 1e9f, hi = 0.0f;
    for (size_t i = 4800; i + 480 < out.size(); i += 480)
    {
        const float r = rms (std::vector<float> (out.begin() + (long) i, out.begin() + (long) i + 480));
        lo = std::min (lo, r);
        hi = std::max (hi, r);
    }
    INFO ("Fenster-RMS min " << lo << ", max " << hi);
    CHECK (hi > 0.01f);
    CHECK (lo < hi * 0.05f);
}

TEST_CASE ("Patchbay: Shift-CV verschiebt die Formanten", "[patch]")
{
    VocoderEngine e;
    PatchState patch;
    e.setPatch (&patch);
    e.prepare (fs, 256);
    auto p = externalCarrier();
    p.bands = 20;
    e.setParams (p);
    const auto mod = sine (700.0f, 0.9f, 96000); // Pegel ~0.9 -> Shift ~ +0.9 Oktaven
    const auto car = noise (0.3f, 96000);
    e.reset();
    const auto plain = run (e, &mod, car, 96000);
    patch.connect (Dst::ShiftCv, Src::ModLevel); // 1 Oktave pro Einheit
    e.reset();
    const auto shifted = run (e, &mod, car, 96000);
    const float plainUp = bandDb (plain, 1200.0f, 1800.0f, 48000) - bandDb (plain, 550.0f, 900.0f, 48000);
    const float shiftedUp = bandDb (shifted, 1200.0f, 1800.0f, 48000) - bandDb (shifted, 550.0f, 900.0f, 48000);
    INFO ("hoch-minus-original: ohne " << plainUp << " dB, mit Shift-CV " << shiftedUp << " dB");
    CHECK (shiftedUp - plainUp > 15.0f);
}

TEST_CASE ("Patchbay: Kabel landen im State und in Presets", "[patch][state]")
{
    juce::ScopedJuceInitialiser_GUI init;
    StimmwerkProcessor a (false);
    a.connectCable (Dst::Vca3, Src::Env7, 0xff112233);
    a.connectCable (Dst::ShiftCv, Src::Lfo, 0xff445566);
    a.connectCable (Dst::Vca3, Src::Lfo, 0xff778899); // Umstecken ersetzt
    juce::MemoryBlock block;
    a.getStateInformation (block);

    StimmwerkProcessor b (false);
    b.setStateInformation (block.getData(), (int) block.getSize());
    CHECK (b.getPatch().sourceFor (Dst::Vca3) == int (Src::Lfo));
    CHECK (b.getPatch().sourceFor (Dst::ShiftCv) == int (Src::Lfo));
    CHECK (b.getCableColour (Dst::Vca3) == 0xff778899);
    CHECK_FALSE (b.getPatch().isPatched (Dst::Vca1));

    b.disconnectCable (Dst::Vca3);
    CHECK_FALSE (b.getPatch().isPatched (Dst::Vca3));
    b.setCurrentProgram (0); // Init: keine Kabel
    for (int d = 0; d < numDst; ++d)
        CHECK_FALSE (b.getPatch().isPatched (Dst (d)));
}
