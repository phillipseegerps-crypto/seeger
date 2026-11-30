#include "TestHelpers.h"
#include "dsp/FilterBank.h"
#include "dsp/VocoderEngine.h"
#include "dsp/TalkGenerator.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <chrono>

using namespace sw;
using namespace swtest;
using Catch::Approx;

namespace
{
constexpr double fs = 48000.0;

std::vector<float> sine (float hz, float amp, size_t n)
{
    std::vector<float> x (n);
    for (size_t i = 0; i < n; ++i) x[i] = amp * std::sin (twoPi * hz * float (i) / float (fs));
    return x;
}

std::vector<float> noise (float amp, size_t n, uint32_t seed = 1234)
{
    Noise ns (seed);
    std::vector<float> x (n);
    for (auto& v : x) v = amp * ns.next();
    return x;
}

/** Rendert die Engine blockweise; Rueckgabe linker Kanal (rechts optional). */
std::vector<float> run (VocoderEngine& e, const std::vector<float>* mod, const std::vector<float>* car, size_t n,
                        std::vector<float>* right = nullptr)
{
    std::vector<float> l (n), r (n);
    for (size_t pos = 0; pos < n; pos += 256)
    {
        const int len = (int) std::min<size_t> (256, n - pos);
        e.render (mod ? mod->data() + pos : nullptr, car ? car->data() + pos : nullptr, l.data() + pos, r.data() + pos, len);
    }
    if (right) *right = r;
    return l;
}

/** Energie (dB) in einem Frequenzband aus dem Leistungsspektrum. */
float bandDb (const std::vector<float>& x, float lo, float hi, size_t from)
{
    std::vector<float> seg (x.begin() + (long) from, x.begin() + (long) from + (1 << 15));
    const auto p = powerSpectrum (seg, 15);
    const double binHz = fs / double (1 << 15);
    double e = 1e-30;
    for (size_t b = size_t (lo / binHz); b < size_t (hi / binHz) && b < p.size(); ++b) e += p[b];
    return float (10.0 * std::log10 (e));
}
} // namespace

TEST_CASE ("Bandpass: Spitzenverstaerkung 1 in der Mitte, Flanken fallen", "[dsp][bank]")
{
    const auto c = SvfBandpass::makeCoeffs (1000.0f, 2.0f, float (fs));
    auto gainAt = [&] (float hz)
    {
        Bandpass4 bp;
        const auto x = sine (hz, 1.0f, 48000);
        std::vector<float> y (x.size());
        for (size_t i = 0; i < x.size(); ++i) y[i] = bp.process (x[i], c);
        return toDb (rms (y, 24000) * std::sqrt (2.0f));
    };
    const float centre = gainAt (1000.0f), octUp = gainAt (2000.0f), octDown = gainAt (500.0f);
    INFO ("Mitte " << centre << " dB, +1 Okt " << octUp << " dB, -1 Okt " << octDown << " dB");
    CHECK (centre == Approx (0.0f).margin (0.3f));
    CHECK (octUp < -12.0f);
    CHECK (octDown < -12.0f);
}

TEST_CASE ("Filterbank: Baender decken 150 Hz bis 6 kHz ohne Loecher ab", "[dsp][bank]")
{
    for (int bands : { 10, 16, 20 })
    {
        FilterBank bank;
        bank.prepare (fs);
        bank.setBandCount (bands);
        for (int i = 0; i < bands; ++i) bank.setBandOverride (i, 1.0f);
        // Sinus-Sweep in Terzschritten: Summe aller Baender soll etwa flach sein
        float lo = 1e9f, hi = -1e9f;
        for (float hz = 150.0f; hz <= 6000.0f; hz *= 1.26f)
        {
            bank.reset();
            const auto x = sine (hz, 0.5f, 24000);
            std::vector<float> y (x.size());
            for (size_t i = 0; i < x.size(); ++i)
            {
                float l, r;
                bank.process (0.0f, x[i], l, r);
                y[i] = l;
            }
            const float g = toDb (rms (y, 12000) / rms (x, 12000));
            lo = std::min (lo, g);
            hi = std::max (hi, g);
        }
        INFO (bands << " Baender: min " << lo << " dB, max " << hi << " dB");
        CHECK (hi - lo < 8.0f); // Welligkeit eines 4-Pol-Vocoders, keine Loecher
    }
}

TEST_CASE ("Vocoder: Modulator-Spektrum formt den Traeger", "[dsp][vocoder]")
{
    VocoderEngine e;
    e.prepare (fs, 256);
    EngineParams p;
    p.carrierSource = 1;
    p.sibilance = 0.0f;
    e.setParams (p);
    e.reset();
    const auto car = noise (0.3f, 96000);

    for (float hz : { 300.0f, 1200.0f, 4000.0f })
    {
        e.reset();
        const auto mod = sine (hz, 0.3f, 96000);
        const auto out = run (e, &mod, &car, 96000);
        // Energie pro Hz vergleichen (die Bereiche sind unterschiedlich breit)
        const float inBand = bandDb (out, hz / 1.4f, hz * 1.4f, 48000) - 10.0f * std::log10 (hz * (1.4f - 1.0f / 1.4f));
        const float far = bandDb (out, hz * 3.0f, hz * 6.0f, 48000) - 10.0f * std::log10 (hz * 3.0f);
        INFO (hz << " Hz: im Band " << inBand << " dB/Hz, weit weg " << far << " dB/Hz");
        CHECK (inBand - far > 20.0f);
    }
}

TEST_CASE ("Vocoder: Pegel kalibriert (Rauschen auf Rauschen etwa gleich laut)", "[dsp][vocoder]")
{
    for (auto [bands, res] : { std::pair { 10, 1.0f }, { 16, 1.0f }, { 20, 1.0f }, { 10, 0.5f }, { 10, 3.0f }, { 20, 3.0f } })
    {
        VocoderEngine e;
        e.prepare (fs, 256);
        EngineParams p;
        p.bands = bands;
        p.resonance = res;
        p.carrierSource = 1;
        p.sibilance = 0.0f;
        p.volumeDb = 0.0f;
        e.setParams (p);
        e.reset();
        const auto car = noise (0.3f, 96000, 99);
        const auto mod = noise (0.3f, 96000, 7);
        const auto out = run (e, &mod, &car, 96000);
        const float ratio = toDb (rms (out, 48000) / rms (mod, 48000));
        INFO (bands << " Baender, Resonanz " << res << ": Ausgang/Modulator " << ratio << " dB");
        CHECK (std::abs (ratio) < 4.0f);
    }
}

TEST_CASE ("Vocoder: Spectral Shift verschiebt die Formanten", "[dsp][vocoder]")
{
    auto peakWith = [] (float shift)
    {
        VocoderEngine e;
        e.prepare (fs, 256);
        EngineParams p;
        p.carrierSource = 1;
        p.sibilance = 0.0f;
        p.shift = shift;
        p.bands = 20;
        e.setParams (p);
        e.reset();
        const auto mod = sine (800.0f, 0.3f, 96000);
        const auto car = noise (0.3f, 96000);
        const auto out = run (e, &mod, &car, 96000);
        std::vector<float> seg (out.begin() + 48000, out.end());
        seg.resize (1 << 15);
        // Schwerpunkt des Spektrums
        const auto pw = powerSpectrum (seg, 15);
        double num = 0, den = 0;
        for (size_t b = 1; b < pw.size(); ++b) { num += double (b) * pw[b]; den += pw[b]; }
        return float (num / den * fs / double (1 << 15));
    };
    const float base = peakWith (0.0f), up = peakWith (1.0f), down = peakWith (-1.0f);
    INFO ("Schwerpunkt: 0 Okt " << base << " Hz, +1 " << up << " Hz, -1 " << down << " Hz");
    CHECK (up / base == Approx (2.0f).epsilon (0.25));
    CHECK (base / down == Approx (2.0f).epsilon (0.25));
}

TEST_CASE ("Vocoder: Hold friert das Spektrum ein, Rauschsperre schliesst", "[dsp][vocoder]")
{
    VocoderEngine e;
    e.prepare (fs, 256);
    EngineParams p;
    p.carrierSource = 1;
    p.sibilance = 0.0f;
    p.gateDb = -50.0f;
    e.setParams (p);
    e.reset();
    const auto car = noise (0.3f, 48000);
    const auto loud = sine (600.0f, 0.3f, 48000);
    const std::vector<float> silent (48000, 0.0f);
    const auto hiss = noise (0.0005f, 48000); // -66 dBFS, unter der Rauschsperre

    run (e, &loud, &car, 48000);
    p.hold = true;
    e.setParams (p);
    const auto held = run (e, &silent, &car, 48000);
    p.hold = false;
    e.setParams (p);
    const auto released = run (e, &silent, &car, 48000);
    const auto gated = run (e, &hiss, &car, 48000);
    INFO ("Hold " << toDb (rms (held, 24000)) << " dB, ohne Hold " << toDb (rms (released, 24000))
          << " dB, Rauschen unter Sperre " << toDb (rms (gated, 24000)) << " dB");
    CHECK (rms (held, 24000) > 0.01f);
    CHECK (rms (released, 24000) < 1.0e-4f);
    CHECK (rms (gated, 24000) < 1.0e-4f);
}

TEST_CASE ("Vocoder: Zischlaute werden durchgereicht", "[dsp][vocoder]")
{
    auto hfLevel = [] (float sib)
    {
        VocoderEngine e;
        e.prepare (fs, 256);
        EngineParams p;
        p.carrierSource = 1;
        p.sibilance = sib;
        e.setParams (p);
        e.reset();
        const auto mod = noise (0.2f, 96000);
        const std::vector<float> car (96000, 0.0f); // Traeger stumm: nur der Zischpfad klingt
        const auto out = run (e, &mod, &car, 96000);
        return bandDb (out, 7000.0f, 12000.0f, 48000);
    };
    const float off = hfLevel (0.0f), on = hfLevel (1.0f);
    INFO ("HF ohne " << off << " dB, mit " << on << " dB");
    CHECK (on - off > 40.0f);
}

TEST_CASE ("Traeger: Tonhoehe, Paraphonie, Mono-Glide", "[dsp][carrier]")
{
    Carrier c;
    c.prepare (fs);
    Carrier::Settings s;
    s.wave = 1;      // Pulse, Grundton dominant genug fuer Nulldurchgaenge? -> Saw-B aus
    s.oscBMix = 0.0f;
    s.noise = 0.0f;
    c.setSettings (s);
    c.noteOn (57, 1.0f); // A3 = 220 Hz
    std::vector<float> x (48000);
    for (auto& v : x) v = c.process();
    CHECK (peakFrequency (x, fs, 15) == Approx (220.0).epsilon (0.003));

    // 8 Stimmen gleichzeitig, die 9. stiehlt
    c.reset();
    for (int n = 0; n < 9; ++n) c.noteOn (48 + n, 1.0f);
    float peak = 0.0f;
    for (int i = 0; i < 24000; ++i) peak = std::max (peak, std::abs (c.process()));
    CHECK (std::isfinite (peak));
    CHECK (peak < 3.0f);
    c.allNotesOff();
    for (int i = 0; i < 48000; ++i) c.process();
    CHECK_FALSE (c.isActive());

    // Mono mit Glide: Legato gleitet, kein Neuanschlag
    s.mono = true;
    s.glideS = 0.1f;
    c.setSettings (s);
    c.reset();
    c.noteOn (45, 1.0f); // 110 Hz
    for (int i = 0; i < 9600; ++i) c.process();
    c.noteOn (57, 1.0f); // legato -> 220 Hz
    std::vector<float> early (4096), late (1 << 15);
    for (auto& v : early) v = c.process();
    for (int i = 0; i < 48000; ++i) c.process();
    for (auto& v : late) v = c.process();
    CHECK (zeroCrossingFrequency (early, fs, 0) < 200.0);
    CHECK (peakFrequency (late, fs, 15) == Approx (220.0).epsilon (0.005));
}

TEST_CASE ("Filterbank-Modus: Regler formen den Traeger, Sweep wandert", "[dsp][filterbank]")
{
    VocoderEngine e;
    e.prepare (fs, 256);
    EngineParams p;
    p.mode = 1;
    p.carrierSource = 1;
    p.bandLevel.fill (0.0f);
    p.bandLevel[2] = 1.0f; // nur ein tiefes Band offen
    e.setParams (p);
    e.reset();
    const auto car = noise (0.3f, 96000);
    const auto out = run (e, nullptr, &car, 96000);
    const float lowBand = bandDb (out, 150.0f, 500.0f, 48000);
    const float highBand = bandDb (out, 2000.0f, 8000.0f, 48000);
    INFO ("tief " << lowBand << " dB, hoch " << highBand << " dB");
    CHECK (lowBand - highBand > 25.0f);

    // Sweep: LFO schiebt ein Fenster ueber alle Baender -> Schwerpunkt aendert sich ueber die Zeit
    p.bandLevel.fill (1.0f);
    p.sweep = 1.0f;
    p.sweepWidth = 0.15f;
    p.lfoRate = 0.5f;
    p.lfoWave = 2; // Saw: linear von tief nach hoch
    e.setParams (p);
    e.reset();
    const auto swept = run (e, nullptr, &car, 96000);
    const float early = bandDb (swept, 2000.0f, 8000.0f, 4000) - bandDb (swept, 100.0f, 400.0f, 4000);
    const float late = bandDb (swept, 2000.0f, 8000.0f, 48000 + 8000) - bandDb (swept, 100.0f, 400.0f, 48000 + 8000);
    INFO ("hoch-minus-tief frueh " << early << " dB, spaet " << late << " dB");
    CHECK (std::abs (late - early) > 10.0f);
}

TEST_CASE ("Engine: Stereo-Spreizung, keine NaN/Denormals bei Extremwerten", "[dsp][fuzz]")
{
    VocoderEngine e;
    e.prepare (fs, 256);
    EngineParams p;
    p.bands = 20;
    p.resonance = 6.0f;
    p.shift = 2.0f;
    p.spread = 1.0f;
    p.drive = 1.0f;
    p.attack = 0.0001f;
    p.release = 0.001f;
    p.carrier.noise = 1.0f;
    p.volumeDb = 6.0f;
    e.setParams (p);
    e.reset();
    for (int n = 0; n < 8; ++n) e.noteOn (24 + n * 12, 1.0f);
    auto mod = noise (1.0f, 96000);
    for (size_t i = 0; i < mod.size(); i += 4000) mod[i] = 50.0f; // Spitzen
    std::vector<float> right;
    const auto left = run (e, &mod, nullptr, 96000, &right);
    CHECK (allFiniteNoDenormals (left));
    CHECK (allFiniteNoDenormals (right));
    float diff = 0.0f;
    for (size_t i = 0; i < left.size(); ++i) diff = std::max (diff, std::abs (left[i] - right[i]));
    CHECK (diff > 1.0e-3f);

    // Danach Stille: klingt aus, ohne Denormals
    e.allNotesOff();
    const std::vector<float> silent (96000, 0.0f);
    const auto tail = run (e, &silent, nullptr, 96000);
    CHECK (allFiniteNoDenormals (tail));
    CHECK (rms (tail, 48000) < 1.0e-4f);
}

TEST_CASE ("CPU: Vocoder-Last pro Instanz", "[cpu]")
{
    auto measure = [] (int bands, int voices)
    {
        VocoderEngine e;
        e.prepare (fs, 128);
        EngineParams p;
        p.bands = bands;
        e.setParams (p);
        e.reset();
        for (int n = 0; n < voices; ++n) e.noteOn (48 + n * 3, 1.0f);
        const auto mod = noise (0.3f, 128);
        std::vector<float> l (128), r (128);
        const int blocks = int (5.0 * fs / 128);
        double best = 1e9;
        for (int rep = 0; rep < 3; ++rep)
        {
            const auto t0 = std::chrono::steady_clock::now();
            for (int b = 0; b < blocks; ++b) e.render (mod.data(), nullptr, l.data(), r.data(), 128);
            best = std::min (best, std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count());
        }
        return 100.0 * best / 5.0;
    };
    const double b10 = measure (10, 1), b20 = measure (20, 8);
    std::printf ("CPU pro Instanz (ein Kern): 10 Baender/1 Stimme %.2f %% | 20 Baender/8 Stimmen %.2f %%\n", b10, b20);
    CHECK (b20 / b10 < 4.0); // Skaliert mit Baendern/Stimmen, keine Ausreisser
    CHECK (b20 < 6.0);       // grobe Grenze, auch auf langsamen CI-Runnern
}

TEST_CASE ("Sprechstimme: hoerbar, Vokale wechseln im Takt, keine NaN", "[dsp][talk]")
{
    TalkGenerator t;
    t.prepare (fs);
    t.setTempo (120.0); // 2 Silben pro Sekunde
    std::vector<float> x (96000);
    for (auto& v : x) v = t.process();
    CHECK (allFiniteNoDenormals (x));
    CHECK (rms (x) > 0.02f);
    float peak = 0.0f;
    for (float v : x) peak = std::max (peak, std::abs (v));
    CHECK (peak < 1.0f);

    // Spektraler Schwerpunkt je Silbe: A (offen) und I (hell) unterscheiden sich deutlich
    auto centroid = [&] (size_t from)
    {
        std::vector<float> seg (x.begin() + (long) from, x.begin() + (long) from + (1 << 13));
        seg.resize (1 << 13);
        const auto p = powerSpectrum (seg, 13);
        double num = 0, den = 0;
        for (size_t b = 1; b < p.size(); ++b) { num += double (b) * p[b]; den += p[b]; }
        return float (num / den * fs / double (1 << 13));
    };
    const float a = centroid (2000), o = centroid (48000 + 2000); // Silbe 0 = A, Silbe 2 = O
    INFO ("Schwerpunkt A " << a << " Hz, O " << o << " Hz");
    CHECK (std::abs (a - o) > 150.0f);
}
