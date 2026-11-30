#include "TestHelpers.h"
#include "dsp/Effects.h"
#include "dsp/SynthEngine.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <chrono>

using namespace sg;
using namespace sgtest;
using Catch::Approx;

namespace
{
constexpr double fs = 48000.0;

std::vector<float> sine (float freq, float amp, size_t n)
{
    std::vector<float> x (n);
    for (size_t i = 0; i < n; ++i) x[i] = amp * std::sin (twoPi * freq * float (i) / float (fs));
    return x;
}

/** Pegel (dB) der k-ten Harmonischen relativ zur Grundwelle. */
float harmonicDb (const std::vector<float>& x, float f0, int k)
{
    const auto p = powerSpectrum (x, 16);
    const double binHz = fs / double (1 << 16);
    auto peak = [&] (double f)
    {
        const int c = int (std::lround (f / binHz));
        float m = 0.0f;
        for (int b = c - 3; b <= c + 3; ++b) m = std::max (m, p[(size_t) b]);
        return m;
    };
    return 10.0f * std::log10 (peak (f0 * k) / peak (f0));
}

std::vector<float> reverbImpulse (float decay, float tone, size_t n, std::vector<float>* right = nullptr)
{
    SpringReverb r;
    r.prepare (fs);
    r.setParameters (decay, tone);
    std::vector<float> l (n);
    if (right) right->resize (n);
    for (size_t i = 0; i < n; ++i)
    {
        float wl, wr;
        r.process (i == 0 ? 1.0f : 0.0f, wl, wr);
        l[i] = wl;
        if (right) (*right)[i] = wr;
    }
    return l;
}

/** Zeit (s), bis die gleitende Energie 40 dB unter ihr Maximum faellt. */
double decayTime40 (const std::vector<float>& x)
{
    const size_t win = 2400;
    std::vector<double> e;
    for (size_t i = 0; i + win <= x.size(); i += win)
    {
        double s = 0.0;
        for (size_t j = i; j < i + win; ++j) s += double (x[j]) * x[j];
        e.push_back (s);
    }
    const double peak = *std::max_element (e.begin(), e.end());
    for (size_t i = e.size(); i-- > 0;)
        if (e[i] > peak * 1.0e-4) return double ((i + 1) * win) / fs;
    return 0.0;
}
} // namespace

TEST_CASE ("Drive: mehr Drive = mehr Obertoene, gerade Harmonische vorhanden", "[fx][drive]")
{
    const auto x = sine (100.0f, 0.3f, 1u << 16);
    auto shaped = [&] (float amount)
    {
        Drive d;
        d.setAmount (amount);
        std::vector<float> y (x.size());
        for (size_t i = 0; i < x.size(); ++i) y[i] = d.process (x[i]);
        return y;
    };
    const auto clean = shaped (0.0f), mid = shaped (0.5f), hot = shaped (1.0f);
    CHECK (clean == x); // Drive 0 = Bypass

    const float h3mid = harmonicDb (mid, 100.0f, 3), h3hot = harmonicDb (hot, 100.0f, 3);
    const float h2hot = harmonicDb (hot, 100.0f, 2);
    INFO ("H3 mid " << h3mid << " dB, H3 hot " << h3hot << " dB, H2 hot " << h2hot << " dB");
    CHECK (h3hot > h3mid);
    CHECK (h3mid > -40.0f);
    CHECK (h2hot > -45.0f); // Asymmetrie -> gerade Harmonische

    // Lautheit bleibt im Rahmen (Makeup-Gain)
    const float d0 = toDb (rms (x)), d1 = toDb (rms (mid)), d2 = toDb (rms (hot));
    INFO ("RMS: clean " << d0 << ", mid " << d1 << ", hot " << d2);
    CHECK (std::abs (d1 - d0) < 4.0f);
    CHECK (std::abs (d2 - d0) < 5.0f);
}

TEST_CASE ("Federhall: Ausklang endlich, laenger mit Decay, stabil bei Maximum", "[fx][reverb]")
{
    const auto shortTail = reverbImpulse (0.0f, 0.5f, 48000 * 6);
    const auto longTail = reverbImpulse (1.0f, 0.5f, 48000 * 6);
    const double t0 = decayTime40 (shortTail), t1 = decayTime40 (longTail);
    INFO ("T40 Decay 0: " << t0 << " s, Decay 1: " << t1 << " s");
    CHECK (t1 > 2.0 * t0);
    CHECK (t1 < 5.9); // klingt innerhalb des Fensters aus
    CHECK (allFiniteNoDenormals (longTail));

    // Dauerbelastung: 10 s Rauschen bei max. Decay bleibt begrenzt
    SpringReverb r;
    r.prepare (fs);
    r.setParameters (1.0f, 1.0f);
    Noise n;
    float peak = 0.0f;
    for (int i = 0; i < 480000; ++i)
    {
        float wl, wr;
        r.process (n.next(), wl, wr);
        peak = std::max ({ peak, std::abs (wl), std::abs (wr) });
        REQUIRE (std::isfinite (wl));
    }
    CHECK (peak < 2.0f);
}

TEST_CASE ("Federhall: Stereo dekorreliert, Sub bleibt trocken", "[fx][reverb]")
{
    std::vector<float> right;
    const auto left = reverbImpulse (0.6f, 0.5f, 48000, &right);
    double sxy = 0, sxx = 0, syy = 0;
    for (size_t i = 0; i < left.size(); ++i) { sxy += left[i] * right[i]; sxx += left[i] * left[i]; syy += right[i] * right[i]; }
    const double corr = sxy / std::sqrt (sxx * syy);
    INFO ("Korrelation L/R " << corr);
    CHECK (std::abs (corr) < 0.5);

    auto wetLevel = [] (float freq)
    {
        SpringReverb r;
        r.prepare (fs);
        r.setParameters (0.6f, 0.5f);
        std::vector<float> out (96000);
        for (size_t i = 0; i < out.size(); ++i)
        {
            float wl, wr;
            r.process (0.5f * std::sin (twoPi * freq * float (i) / float (fs)), wl, wr);
            out[i] = wl;
        }
        return toDb (rms (out, 48000));
    };
    const float sub = wetLevel (40.0f), mid = wetLevel (1000.0f);
    INFO ("Wet 40 Hz " << sub << " dB, 1 kHz " << mid << " dB");
    CHECK (mid - sub > 12.0f);
}

TEST_CASE ("Engine: Hall 0 = Mono identisch, Hall > 0 = Stereo", "[fx][engine]")
{
    auto renderStereo = [] (float mix)
    {
        SynthEngine eng;
        eng.prepare (fs, 256);
        EngineParams p;
        p.reverbMix = mix;
        p.drive = 0.6f;
        eng.setParams (p);
        eng.reset();
        eng.noteOn (40, 1.0f);
        std::vector<float> l (24000), r (24000);
        for (size_t pos = 0; pos < l.size(); pos += 256)
            eng.render (l.data() + pos, r.data() + pos, (int) std::min<size_t> (256, l.size() - pos));
        return std::make_pair (l, r);
    };
    const auto [l0, r0] = renderStereo (0.0f);
    CHECK (l0 == r0);
    const auto [l1, r1] = renderStereo (0.5f);
    float diff = 0.0f;
    for (size_t i = 0; i < l1.size(); ++i) diff = std::max (diff, std::abs (l1[i] - r1[i]));
    CHECK (diff > 1.0e-3f);
    CHECK (allFiniteNoDenormals (l1));
    CHECK (allFiniteNoDenormals (r1));
}

TEST_CASE ("CPU: Last pro Instanz bei 48 kHz / 128 Samples", "[cpu]")
{
    // Realistischer Worst-Case-Patch: 2 VCOs + Noise, Sync, Resonanz, Drive, Federhall,
    // Audio-Rate-FM ueber die Patchbay. Gemessen wird Renderzeit / Echtzeit.
    auto measure = [] (int osIndex, bool audioRatePatch)
    {
        SynthEngine eng;
        eng.prepare (fs, 128);
        PatchState patch;
        if (audioRatePatch)
            patch.connect (Dst::VcfMod2, Src::Osc2);
        eng.setPatch (&patch);
        EngineParams p;
        p.mixOsc1 = 0.8f; p.mixOsc2 = 0.6f; p.mixNoise = 0.1f;
        p.sync = true; p.resonance = 0.7f; p.drive = 0.6f; p.reverbMix = 0.3f;
        p.filterLfoAmount = 0.3f;
        p.oversamplingIndex = osIndex;
        eng.setParams (p);
        eng.reset();
        eng.noteOn (36, 1.0f);
        std::vector<float> l (128), r (128);
        const int blocks = int (10.0 * fs / 128); // 10 s Audio
        for (int b = 0; b < 200; ++b) eng.render (l.data(), r.data(), 128); // Aufwaermen
        // Bestes von 3 Durchlaeufen: misst die Engine, nicht Stoerungen durch andere Prozesse/VMs
        double best = 1.0e9;
        for (int rep = 0; rep < 3; ++rep)
        {
            const auto t0 = std::chrono::steady_clock::now();
            for (int b = 0; b < blocks; ++b)
            {
                if (b % 750 == 0) eng.noteOn (36 + (b / 750) % 12, 1.0f);
                eng.render (l.data(), r.data(), 128);
            }
            best = std::min (best, std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count());
        }
        return 100.0 * best / 10.0;
    };
    const double os1 = measure (0, false), os2 = measure (1, false), os4 = measure (2, false);
    const double os2fm = measure (1, true), os4fm = measure (2, true);
    std::printf ("CPU pro Instanz (ein Kern): 1x %.2f %% | 2x %.2f %% | 4x %.2f %% | 2x+FM %.2f %% | 4x+FM %.2f %%\n",
                 os1, os2, os4, os2fm, os4fm);
    // Absolutzeiten schwanken mit der Runner-Hardware (CI-Maschinen bis ~1,7x langsamer).
    // Daher: Kosten relativ zur 1x-Basis (hardwareunabhaengig) plus grobe Absolutgrenze.
    // Zielwert < 3 % pro Instanz gilt fuer einen ueblichen Desktop-Kern (siehe README).
    INFO ("Faktor gegen 1x: 2x " << os2 / os1 << " | 4x " << os4 / os1
          << " | 2x+FM " << os2fm / os1 << " | 4x+FM " << os4fm / os1);
    CHECK (os2 / os1 < 2.0);   // Standardeinstellung
    CHECK (os4 / os1 < 2.5);
    CHECK (os2fm / os1 < 2.5); // Audio-Rate-FM ueber die Patchbay
    CHECK (os4fm / os1 < 3.0);
    CHECK (os4fm < 6.0);       // grobe Regressionsgrenze auch auf langsamen Runnern
}
