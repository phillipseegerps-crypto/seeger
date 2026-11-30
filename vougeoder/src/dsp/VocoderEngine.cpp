#include "VocoderEngine.h"

namespace sw
{
namespace
{
float dbToGain (float db) noexcept { return db <= -80.0f ? 0.0f : std::pow (10.0f, db / 20.0f); }

// Kalibrierung: Vocoder-Ausgang etwa so laut wie der Modulator (Rauschen auf Rauschen).
// Gemessen per Test "Pegel kalibriert": Bedarf waechst mit Bandzahl^0.64; schmalere Baender
// (hoehere Resonanz) verlieren Energie in Analyse und Synthese, also etwa proportional zum Q-Faktor.
// Filterbank-Modus: offene Baender auf Traegerpegel gebracht (gemessen an den Presets, ~ +8 dB)
constexpr float filterbankMakeup = 2.5f;

float vocoderMakeup (int bands, float resonance) noexcept
{
    // Unter 1 ueberlappen die breiten Baender, der Energieverlust bleibt klein (gemessen ~res^0.1)
    const float r = std::clamp (resonance, 0.3f, 6.0f);
    return 11.57f * std::pow (float (bands) / 10.0f, 0.636f) * (r >= 1.0f ? r : std::pow (r, 0.1f));
}
} // namespace

void VocoderEngine::prepare (double sr, int)
{
    sampleRate = float (sr);
    bank.prepare (sr);
    carrier.prepare (sr);
    lfo.prepare (sr);
    gateFollower.setTimes (0.001f, 0.05f, sampleRate);
    gateCoef = 1.0f - std::exp (-1.0f / (0.005f * sampleRate));
    for (auto* s : { &volumeSm, &modDirectSm, &carDirectSm, &sibSm })
        s->prepare (sr, 0.02f);
    // Zischlaut-Hochpass 5 kHz, Butterworth
    sibG = fastTan (pi * std::min (5000.0f, 0.45f * sampleRate) / sampleRate);
    sibK = 1.41421356f;
    sibH = 1.0f / (1.0f + sibG * (sibG + sibK));
    setParams (params);
    reset();
}

void VocoderEngine::reset() noexcept
{
    bank.reset();
    carrier.reset();
    lfo.reset();
    gateFollower.reset();
    gateGain = 0.0f;
    sibS1 = sibS2 = 0.0f;
    sibGate = 0.0f;
    controlCounter = 0;
    volumeSm.reset (dbToGain (params.volumeDb));
    modDirectSm.reset (params.modDirect);
    carDirectSm.reset (params.carrierDirect);
    sibSm.reset (params.sibilance);
    updateControls();
}

void VocoderEngine::snapToParams() noexcept
{
    volumeSm.reset (dbToGain (params.volumeDb));
    modDirectSm.reset (params.modDirect);
    carDirectSm.reset (params.carrierDirect);
    sibSm.reset (params.sibilance);
    updateControls();
}

void VocoderEngine::setParams (const EngineParams& p) noexcept
{
    const bool bandsChanged = p.bands != params.bands;
    params = p;
    if (bandsChanged) bank.setBandCount (p.bands);
    bank.setResonance (p.resonance);
    bank.setEnvelopeTimes (p.attack, p.release);
    bank.setHold (p.hold);
    bank.setSpread (p.spread);
    carrier.setSettings (p.carrier);
    lfo.setWave (Lfo::Wave (std::clamp (p.lfoWave, 0, 4)));
    modGain = dbToGain (p.modGainDb);
    gateThreshold = p.gateDb <= -79.0f ? 0.0f : dbToGain (p.gateDb);
    volumeSm.setTarget (dbToGain (p.volumeDb));
    modDirectSm.setTarget (p.modDirect);
    carDirectSm.setTarget (p.carrierDirect);
    sibSm.setTarget (p.sibilance);

    makeupGain = vocoderMakeup (bank.getBandCount(), p.resonance);

    const float d = std::clamp (p.drive, 0.0f, 1.0f);
    driveActive = d > 0.001f;
    driveGain = std::exp2 (d * 4.0f);
    driveMakeup = 1.0f / std::pow (driveGain, 0.6f);
}

float VocoderEngine::bandLevelFor (int band) const noexcept
{
    // N Baender aus 10 Reglern linear interpolieren
    const int n = bank.getBandCount();
    const float pos = n > 1 ? float (band) * float (EngineParams::numBandControls - 1) / float (n - 1) : 0.0f;
    const int i0 = std::clamp (int (pos), 0, EngineParams::numBandControls - 1);
    const int i1 = std::min (i0 + 1, EngineParams::numBandControls - 1);
    const float frac = pos - float (i0);
    return params.bandLevel[(size_t) i0] * (1.0f - frac) + params.bandLevel[(size_t) i1] * frac;
}

int VocoderEngine::controlIndexFor (int band, int numBands) noexcept
{
    if (numBands <= 1) return 0;
    return std::clamp ((int) std::lround (float (band) * float (EngineParams::numBandControls - 1) / float (numBands - 1)),
                       0, EngineParams::numBandControls - 1);
}

float VocoderEngine::getSourceValue (Src s) const noexcept
{
    return srcValue[(size_t) std::clamp (int (s), 0, numSrc - 1)];
}

void VocoderEngine::updateControls() noexcept
{
    const int n = bank.getBandCount();

    // Patchbay-Quellen: 10 Band-Huellkurven (bei 16/20 Baendern gemittelt), LFO, Modulatorpegel
    std::array<float, EngineParams::numBandControls> sum {}, count {};
    for (int i = 0; i < n; ++i)
    {
        const auto k = (size_t) controlIndexFor (i, n);
        sum[k] += bank.getEnvelope (i);
        count[k] += 1.0f;
    }
    for (int k = 0; k < EngineParams::numBandControls; ++k)
        srcValue[(size_t) k] = count[(size_t) k] > 0.0f ? sum[(size_t) k] / count[(size_t) k] : 0.0f;
    srcValue[(size_t) Src::Lfo] = lastLfo;
    srcValue[(size_t) Src::ModLevel] = std::min (1.0f, gateFollower.value() * 1.5707963f);

    // Unipolare Quellen (Huellkurven, Pegel) fuer VCAs; der LFO wird dafuer auf 0..1 gelegt
    auto vcaValue = [this] (int src) { return src == int (Src::Lfo) ? 0.5f + 0.5f * lastLfo : srcValue[(size_t) src]; };

    float shiftCv = 0.0f;
    if (patch != nullptr)
        if (const int s = patch->sourceFor (Dst::ShiftCv); s >= 0)
            shiftCv = srcValue[(size_t) s]; // 1 Oktave pro Einheit, LFO bipolar
    bank.setShift (params.shift + lastLfo * params.lfoToShift + shiftCv);

    // Sweep-Fenster: Gauss-Glocke, deren Mitte der LFO ueber die Baender schiebt
    const float centre = 0.5f + 0.5f * lastLfo;
    const float width = std::max (params.sweepWidth, 0.03f);
    for (int i = 0; i < n; ++i)
    {
        const float x = n > 1 ? float (i) / float (n - 1) : 0.0f;
        const float d = (x - centre) / width;
        const float window = std::exp (-d * d);
        const float sweepWeight = 1.0f + params.sweep * (window - 1.0f);
        const float level = std::max (0.0f, bandLevelFor (i)) * sweepWeight;

        // Band-VCA-Eingang: normal mit der eigenen Huellkurve verbunden; ein Kabel ersetzt sie
        const int k = controlIndexFor (i, n);
        const int src = patch != nullptr ? patch->sourceFor (Dst (k)) : -1;
        if (src >= 0)
        {
            // Huellkurven-Quellen haben Vocoder-Pegel (Ausgleich ueber makeupGain); LFO/Pegel sind 0..1
            // und sollen einen VCA so laut oeffnen wie im Filterbank-Modus -> Ausgleich herausrechnen.
            const bool envSource = src <= int (Src::Env10);
            const float scale = (envSource || params.mode == 1) ? 1.0f : filterbankMakeup / std::max (makeupGain, 1.0e-3f);
            bank.setBandOverride (i, vcaValue (src) * level * scale);
            bank.setBandGain (i, 1.0f);
        }
        else if (params.mode == 1)
        {
            bank.setBandOverride (i, level); // Filterbank: Pegel direkt aus Reglern/Sweep
            bank.setBandGain (i, 1.0f);
        }
        else
        {
            bank.setBandOverride (i, -1.0f); // Vocoder: Huellkurve des Modulators, Regler gewichten
            bank.setBandGain (i, level);
        }
    }
}

void VocoderEngine::render (const float* modIn, const float* carrierIn, float* outL, float* outR, int numSamples) noexcept
{
    const bool external = params.carrierSource == 1 && carrierIn != nullptr;
    const bool filterbank = params.mode == 1;
    float peak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        if (controlCounter-- <= 0)
        {
            controlCounter = controlInterval - 1;
            updateControls();
        }
        lastLfo = lfo.process (lfoRateOverride > 0.0f ? lfoRateOverride : params.lfoRate);

        // Modulator mit Rauschsperre
        float mod = modIn != nullptr ? modIn[i] * modGain : 0.0f;
        const float level = gateFollower.process (mod);
        peak = std::max (peak, level);
        gateGain += gateCoef * ((level > gateThreshold ? 1.0f : 0.0f) - gateGain);
        mod *= gateGain;

        // Traeger: intern, extern oder beides nicht
        const float internal = carrier.process();
        const float car = external ? carrierIn[i] : internal;

        float l, r;
        bank.process (filterbank ? 0.0f : mod, car, l, r);
        const float makeup = filterbank ? filterbankMakeup : makeupGain;
        l *= makeup;
        r *= makeup;

        // Zischlaute (S, T, F) haben kaum Tonhoehe: hochpassgefilterten Modulator durchreichen
        const float hp = (mod - (sibG + sibK) * sibS1 - sibS2) * sibH;
        const float v1 = sibG * hp;
        const float bp = v1 + sibS1;
        sibS1 = killDenormal (bp + v1);
        const float v2 = sibG * bp;
        sibS2 = killDenormal (v2 + sibS2 + v2);
        // Beim internen Traeger nur, solange er klingt: sonst hoerte man ohne gespielte Taste die S-Laute
        const float carrierOpen = external ? 1.0f : (carrier.isActive() ? 1.0f : 0.0f);
        sibGate += gateCoef * (carrierOpen - sibGate);
        const float sib = filterbank ? 0.0f : hp * sibSm.next() * sibGate;

        const float direct = mod * modDirectSm.next() + car * carDirectSm.next();
        l += sib + direct;
        r += sib + direct;

        if (driveActive)
        {
            l = fastTanh (l * driveGain) * driveMakeup;
            r = fastTanh (r * driveGain) * driveMakeup;
        }
        const float vol = volumeSm.next();
        outL[i] = l * vol;
        if (outR != nullptr) outR[i] = r * vol;
    }
    modLevel = peak;
}
} // namespace sw
