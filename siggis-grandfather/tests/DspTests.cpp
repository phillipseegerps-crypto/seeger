#include "TestHelpers.h"
#include "dsp/Filters.h"
#include "dsp/Oscillator.h"
#include "dsp/SynthEngine.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <random>

using namespace sg;
using namespace sgtest;
using Catch::Approx;

namespace
{
constexpr double fs = 48000.0;

std::vector<float> renderOsc (Oscillator::Wave w, double freq, size_t n, float pw = 0.5f)
{
    Oscillator o;
    o.setWave (w);
    o.setPulseWidth (pw);
    o.setIncrement (float (freq / fs));
    std::vector<float> out (n);
    float sync;
    for (auto& s : out) s = o.process (sync);
    return out;
}

std::vector<float> naiveSaw (double freq, size_t n)
{
    std::vector<float> out (n);
    double ph = 0.0;
    for (auto& s : out) { s = float (2.0 * ph - 1.0); ph += freq / fs; if (ph >= 1.0) ph -= 1.0; }
    return out;
}

std::vector<float> naiveTri (double freq, size_t n)
{
    std::vector<float> out (n);
    double ph = 0.0;
    for (auto& s : out) { s = float (1.0 - 4.0 * std::abs (ph - 0.5)); ph += freq / fs; if (ph >= 1.0) ph -= 1.0; }
    return out;
}

/** Misst den eingeschwungenen Pegel eines Sinus durch den Ladder (Kleinsignal, also linear). */
float ladderGainDb (float cutoff, float testFreq, float k)
{
    LadderFilter f;
    const float g = prewarp (cutoff, float (fs));
    const size_t n = 48000;
    std::vector<float> out (n);
    for (size_t i = 0; i < n; ++i)
        out[i] = f.process (0.001f * std::sin (twoPi * testFreq * float (i) / float (fs)), g, k);
    return toDb (rms (out, n / 2) / (0.001f / std::sqrt (2.0f)));
}
} // namespace

TEST_CASE ("VCO: Frequenzgenauigkeit aller Wellenformen", "[osc]")
{
    const auto wave = GENERATE (Oscillator::Wave::Triangle, Oscillator::Wave::Saw,
                                Oscillator::Wave::Ramp, Oscillator::Wave::Pulse);
    const double freq = GENERATE (27.5, 55.0, 110.0, 440.0, 1234.5, 5000.0);

    const auto x = renderOsc (wave, freq, 96000);
    const double measured = zeroCrossingFrequency (x, fs, 4800);
    const double cents = 1200.0 * std::log2 (measured / freq);
    INFO ("wave=" << int (wave) << " f=" << freq << " gemessen=" << measured << " Hz, Fehler=" << cents << " ct");
    CHECK (std::abs (cents) < 0.1);
}

TEST_CASE ("VCO: PolyBLEP reduziert Aliasing gegenueber naivem Saw", "[osc]")
{
    // Gemessen: konstant 14-16 dB besser als naiv (110 Hz .. 5 kHz bei 48 kHz, ohne Oversampling)
    const double f0 = GENERATE (110.3, 1013.3, 4987.3);
    const int order = 16;
    const auto blep  = renderOsc (Oscillator::Wave::Saw, f0, 1u << order);
    const auto naive = naiveSaw (f0, 1u << order);
    const float aBlep  = aliasRatioDb (blep, fs, f0, order);
    const float aNaive = aliasRatioDb (naive, fs, f0, order);
    INFO ("f0=" << f0 << " Alias naiv=" << aNaive << " dB, PolyBLEP=" << aBlep << " dB");
    CHECK (aBlep < aNaive - 12.0f);
}

TEST_CASE ("Engine: Oversampling senkt das VCO-Aliasing deutlich", "[engine][osc]")
{
    // Saw A4 (440 Hz) mit offenem Filter; Rest-Aliasing in Abhaengigkeit vom OS-Faktor
    auto aliasAt = [] (int osIndex)
    {
        SynthEngine eng;
        eng.prepare (fs, 512);
        EngineParams p;
        p.osc1Wave = 1;
        p.cutoff = 20000.0f;
        p.filterEnvAmount = 0.0f;
        p.sustain = 1.0f;
        p.mixOsc1 = 0.3f; // klein halten: Ladder-tanh soll nicht verzerren
        p.oversamplingIndex = osIndex;
        eng.setParams (p);
        eng.reset();
        eng.noteOn (69, 1.0f);
        std::vector<float> out ((1u << 16) + 8192);
        for (size_t pos = 0; pos < out.size(); pos += 512)
            eng.render (out.data() + pos, 512);
        std::vector<float> tail (out.begin() + 8192, out.end());
        return aliasRatioDb (tail, fs, 440.0, 16);
    };
    const float a1 = aliasAt (0), a2 = aliasAt (1), a4 = aliasAt (2);
    INFO ("Alias 1x=" << a1 << " dB, 2x=" << a2 << " dB, 4x=" << a4 << " dB");
    // Gemessen: 1x ~ -44.6 dB, 2x ~ -59.4 dB, 4x ~ -58.1 dB (Messboden erreicht)
    CHECK (a2 < a1 - 10.0f);
    CHECK (a4 < a1 - 10.0f);
    CHECK (a2 < -50.0f);
    CHECK (a4 < -50.0f);
}

TEST_CASE ("VCO: PolyBLAMP reduziert Aliasing beim Dreieck", "[osc]")
{
    const double f0 = 6987.3;
    const int order = 16;
    const auto blamp = renderOsc (Oscillator::Wave::Triangle, f0, 1u << order);
    const auto naive = naiveTri (f0, 1u << order);
    const float aBlamp = aliasRatioDb (blamp, fs, f0, order);
    const float aNaive = aliasRatioDb (naive, fs, f0, order);
    INFO ("Alias naiv=" << aNaive << " dB, PolyBLAMP=" << aBlamp << " dB");
    CHECK (aBlamp < aNaive - 10.0f);
}

TEST_CASE ("VCO: Pulsbreite bestimmt das Tastverhaeltnis", "[osc]")
{
    const auto x = renderOsc (Oscillator::Wave::Pulse, 100.0, 48000, 0.25f);
    size_t high = 0;
    for (size_t i = 4800; i < x.size(); ++i) high += x[i] > 0.0f ? 1u : 0u;
    CHECK (double (high) / double (x.size() - 4800) == Approx (0.25).margin (0.005));
}

TEST_CASE ("VCO: Hard Sync zwingt den Slave auf die Master-Frequenz", "[osc]")
{
    Oscillator master, slave;
    master.setWave (Oscillator::Wave::Saw);
    slave.setWave (Oscillator::Wave::Saw);
    master.setIncrement (float (110.0 / fs));
    slave.setIncrement (float (287.0 / fs));
    std::vector<float> out (96000);
    for (auto& s : out)
    {
        float syncT;
        master.process (syncT);
        s = slave.processSynced (syncT);
    }
    // Grundperiode = Master: Spektralspitze bei einer Harmonischen von 110 Hz
    const double peak = peakFrequency (out, fs, 16);
    const double harmonic = std::round (peak / 110.0);
    CHECK (std::abs (peak - harmonic * 110.0) < 1.0);
    CHECK (allFiniteNoDenormals (out));
}

TEST_CASE ("fastTan: relative Abweichung zu std::tan < 1e-5", "[filter]")
{
    float worst = 0.0f;
    for (int i = 1; i <= 1400; ++i)
    {
        const float x = float (i) * 0.001f; // 0.001 .. 1.4 rad (deckt prewarp bis 0.45 * fs ab)
        worst = std::max (worst, std::abs (fastTan (x) - std::tan (x)) / std::tan (x));
    }
    INFO ("max. rel. Fehler " << worst);
    CHECK (worst < 1.0e-5f);
}

TEST_CASE ("Ladder: Cutoff-Frequenzgang (24 dB/Okt.)", "[filter]")
{
    const float fc = 1000.0f;
    const float atCut  = ladderGainDb (fc, fc, 0.0f);
    const float pass   = ladderGainDb (fc, 100.0f, 0.0f);
    const float oct2   = ladderGainDb (fc, 2.0f * fc, 0.0f);
    const float oct4   = ladderGainDb (fc, 4.0f * fc, 0.0f);
    INFO ("Pass=" << pass << " fc=" << atCut << " 2fc=" << oct2 << " 4fc=" << oct4 << " dB");
    CHECK (atCut == Approx (-12.04f).margin (0.5f)); // 4 x -3.01 dB
    CHECK (pass == Approx (0.0f).margin (0.3f));
    CHECK ((oct2 - oct4) == Approx (24.0f).margin (2.5f));
}

TEST_CASE ("Ladder: Cutoff stimmt ueber den ganzen Bereich", "[filter]")
{
    const float fc = GENERATE (50.0f, 200.0f, 2000.0f, 8000.0f);
    CHECK (ladderGainDb (fc, fc, 0.0f) == Approx (-12.04f).margin (0.6f));
}

TEST_CASE ("Ladder: Selbstoszillation bei voller Resonanz nahe fc", "[filter]")
{
    const float fc = GENERATE (220.0f, 880.0f);
    LadderFilter f;
    const float g = prewarp (fc, float (fs));
    std::vector<float> out (96000);
    for (size_t i = 0; i < out.size(); ++i)
        out[i] = f.process (i == 0 ? 0.5f : 0.0f, g, 4.2f);
    const float level = rms (out, 48000);
    const double freq = zeroCrossingFrequency (out, fs, 48000);
    INFO ("fc=" << fc << " RMS=" << level << " f=" << freq);
    CHECK (level > 0.05f);
    CHECK (freq == Approx (fc).epsilon (0.05));
    CHECK (allFiniteNoDenormals (out));
}

TEST_CASE ("Highpass: -3 dB bei fc", "[filter]")
{
    OnePoleHighpass hp;
    const float fc = 200.0f;
    const float g = prewarp (fc, float (fs));
    std::vector<float> out (48000);
    for (size_t i = 0; i < out.size(); ++i)
        out[i] = hp.process (std::sin (twoPi * fc * float (i) / float (fs)), g);
    CHECK (toDb (rms (out, 24000) * std::sqrt (2.0f)) == Approx (-3.01f).margin (0.2f));
}

TEST_CASE ("ADSR: Attack- und Release-Zeiten", "[env]")
{
    Envelope e;
    e.prepare (fs);
    e.setParameters (0.010f, 0.1f, 1.0f, 0.100f);
    e.gateOn (true);
    int n = 0;
    while (e.getStage() == Envelope::Stage::Attack && n < 48000) { e.process(); ++n; }
    CHECK (n / fs == Approx (0.010).margin (0.001));

    for (int i = 0; i < 4800; ++i) e.process();
    CHECK (e.getLevel() == Approx (1.0f));

    e.gateOff();
    n = 0;
    while (e.getStage() != Envelope::Stage::Idle && n < 48000) { e.process(); ++n; }
    CHECK (n / fs == Approx (0.100).margin (0.005));
}

TEST_CASE ("ADSR: Decay endet auf Sustain-Pegel", "[env]")
{
    Envelope e;
    e.prepare (fs);
    e.setParameters (0.001f, 0.05f, 0.4f, 0.1f);
    e.gateOn (true);
    for (int i = 0; i < 24000; ++i) e.process();
    CHECK (e.getStage() == Envelope::Stage::Sustain);
    CHECK (e.getLevel() == Approx (0.4f));
}

TEST_CASE ("Engine: Grundton entspricht der MIDI-Note in allen Oversampling-Stufen", "[engine]")
{
    const int osIndex = GENERATE (0, 1, 2);
    SynthEngine eng;
    eng.prepare (fs, 512);
    EngineParams p;
    p.osc1Wave = 0; // Dreieck -> starke Grundwelle
    p.cutoff = 12000.0f;
    p.filterEnvAmount = 0.0f;
    p.sustain = 1.0f;
    p.oversamplingIndex = osIndex;
    eng.setParams (p);
    eng.reset();
    eng.noteOn (45, 1.0f); // A2 = 110 Hz

    std::vector<float> out (1u << 16);
    for (size_t pos = 0; pos < out.size(); pos += 512)
        eng.render (out.data() + pos, 512);

    const double peak = peakFrequency (out, fs, 16);
    INFO ("OS-Index " << osIndex << ": Peak " << peak << " Hz");
    CHECK (peak == Approx (110.0).epsilon (0.003));
    CHECK (allFiniteNoDenormals (out));
}

TEST_CASE ("Engine: Glide gleitet zur Zielnote", "[engine]")
{
    SynthEngine eng;
    eng.prepare (fs, 256);
    EngineParams p;
    p.glide = 0.1f;
    eng.setParams (p);
    eng.reset();
    eng.noteOn (36, 1.0f);
    std::vector<float> buf (256);
    eng.render (buf.data(), 256);
    eng.noteOn (48, 1.0f);
    eng.render (buf.data(), 256);
    const float mid = eng.getCurrentPitch();
    CHECK (mid > 36.0f);
    CHECK (mid < 48.0f);
    for (int i = 0; i < 100; ++i) eng.render (buf.data(), 256);
    CHECK (eng.getCurrentPitch() == Approx (48.0f).margin (0.01f));
}

TEST_CASE ("Engine: Last-Note-Prioritaet und Legato-Ruecksprung", "[engine]")
{
    SynthEngine eng;
    eng.prepare (fs, 64);
    eng.setParams (EngineParams {});
    eng.reset();
    std::vector<float> buf (64);
    eng.noteOn (40, 1.0f);
    eng.noteOn (43, 1.0f);
    eng.render (buf.data(), 64);
    CHECK (eng.getCurrentPitch() == Approx (43.0f));
    eng.noteOff (43);
    eng.render (buf.data(), 64);
    CHECK (eng.getCurrentPitch() == Approx (40.0f));
    CHECK (eng.isGateOpen());
    eng.noteOff (40);
    CHECK_FALSE (eng.isGateOpen());
}

TEST_CASE ("Engine: kein NaN/Inf/Denormal bei Parameter-Fuzzing und Extremwerten", "[engine][robust]")
{
    SynthEngine eng;
    eng.prepare (fs, 512);
    eng.reset();
    std::mt19937 rng (1234);
    std::uniform_real_distribution<float> u (0.0f, 1.0f);
    std::vector<float> out (512);
    bool ok = true;
    float peak = 0.0f;

    for (int block = 0; block < 800; ++block)
    {
        EngineParams p;
        p.osc1Wave = int (u (rng) * 4) % 4;
        p.osc2Wave = int (u (rng) * 4) % 4;
        p.osc1Octave = int (u (rng) * 5) - 2;
        p.osc2Octave = int (u (rng) * 5) - 2;
        p.osc2Semi = u (rng) * 24.0f - 12.0f;
        p.osc1Pw = u (rng);
        p.osc2Pw = u (rng);
        p.sync = u (rng) > 0.5f;
        p.glide = u (rng) * 0.5f;
        p.mixOsc1 = u (rng); p.mixOsc2 = u (rng); p.mixNoise = u (rng);
        p.cutoff = 20.0f * std::pow (1000.0f, u (rng));
        p.resonance = block % 3 == 0 ? 1.0f : u (rng);
        p.keytrack = u (rng);
        p.filterEnvAmount = u (rng) * 2.0f - 1.0f;
        p.hpCutoff = 10.0f * std::pow (100.0f, u (rng));
        p.attack = u (rng) * 0.5f; p.decay = u (rng); p.sustain = u (rng); p.release = u (rng);
        p.vcaEnvAmount = u (rng);
        p.oversamplingIndex = (block / 100) % 3;
        p.volumeDb = 0.0f;
        eng.setParams (p);

        if (block % 7 == 0) eng.noteOn (int (u (rng) * 127), u (rng));
        if (block % 11 == 0) eng.noteOff (int (u (rng) * 127));
        if (block % 50 == 0) eng.allNotesOff();

        eng.render (out.data(), 512);
        ok = ok && allFiniteNoDenormals (out);
        for (float v : out) peak = std::max (peak, std::abs (v));
    }
    INFO ("Spitzenpegel " << peak);
    CHECK (ok);
    CHECK (peak < 4.0f);
}

TEST_CASE ("Engine: Stille nach Release faellt exakt auf 0 (keine Denormals im Ausklang)", "[engine][robust]")
{
    SynthEngine eng;
    eng.prepare (fs, 512);
    EngineParams p;
    p.release = 0.05f;
    p.resonance = 0.9f;
    eng.setParams (p);
    eng.reset();
    eng.noteOn (36, 1.0f);
    std::vector<float> out (512);
    for (int i = 0; i < 20; ++i) eng.render (out.data(), 512);
    eng.noteOff (36);
    for (int i = 0; i < 400; ++i) eng.render (out.data(), 512);
    CHECK (allFiniteNoDenormals (out));
    float peak = 0.0f;
    for (float v : out) peak = std::max (peak, std::abs (v));
    CHECK (peak < 1.0e-6f);
}

TEST_CASE ("Messung: Aliasing-Tabelle (nur manuell)", "[.probe]")
{
    for (double f : { 110.3, 440.7, 1013.3, 2011.7, 4987.3 })
        for (int w = 0; w < 4; ++w)
        {
            const auto x = renderOsc (Oscillator::Wave (w), f, 1u << 16);
            std::vector<float> n (1u << 16);
            double ph = 0.0;
            for (auto& v : n)
            {
                v = w == 0 ? float (1 - 4 * std::abs (ph - 0.5)) : w == 1 ? float (2 * ph - 1)
                  : w == 2 ? float (1 - 2 * ph) : (ph < 0.5 ? 1.0f : -1.0f);
                ph += f / fs; if (ph >= 1.0) ph -= 1.0;
            }
            std::printf ("f=%7.1f w=%d blep=%6.1f dB naive=%6.1f dB\n", f, w,
                         aliasRatioDb (x, fs, f, 16), aliasRatioDb (n, fs, f, 16));
        }
}
