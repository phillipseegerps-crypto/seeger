#pragma once

#include "Carrier.h"
#include "DspCommon.h"
#include "FilterBank.h"
#include "Lfo.h"
#include "Patch.h"

#include <array>

namespace sw
{
/** Alle Klangparameter der Engine (Klartextwerte). */
struct EngineParams
{
    static constexpr int numBandControls = 10;

    int mode = 0;               // 0 Vocoder, 1 Filterbank
    int bands = 10;             // 10, 16, 20
    float resonance = 1.0f;     // Q-Faktor relativ (0.3..6)
    float shift = 0.0f;         // Oktaven -2..+2
    float attack = 0.004f, release = 0.06f; // Huellkurvenfolger in s
    bool hold = false;
    std::array<float, numBandControls> bandLevel = [] { std::array<float, numBandControls> a {}; a.fill (1.0f); return a; }();
    float spread = 0.3f;        // Stereo 0..1
    float sibilance = 0.3f;     // Zischlaut-Durchreichung 0..1
    float modGainDb = 0.0f;     // Eingangsverstaerkung Modulator
    float gateDb = -60.0f;      // Rauschsperre Modulator
    int carrierSource = 0;      // 0 intern, 1 extern (nur FX-Version)
    Carrier::Settings carrier;
    float modDirect = 0.0f;     // Modulator trocken dazumischen 0..1
    float carrierDirect = 0.0f; // Traeger trocken dazumischen 0..1
    int lfoWave = 0;
    float lfoRate = 0.5f;       // Hz (Host-Sync setzt die Rate von aussen)
    float lfoToShift = 0.0f;    // Oktaven
    float sweep = 0.0f;         // Filterbank-Sweep-Tiefe 0..1
    float sweepWidth = 0.25f;   // Breite des Sweep-Fensters (Anteil der Baender)
    float drive = 0.0f;
    float volumeDb = -6.0f;
};

/**
    Vocoder-Engine, JUCE-frei: Modulator (Sidechain) -> Rauschsperre -> Analyse,
    Traeger (intern oder extern) -> Synthese-Baender, plus Zischlaut-Durchreichung,
    LFO (Shift/Sweep), Drive und Ausgangspegel. Stereo-Ausgang.
*/
class VocoderEngine
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void reset() noexcept;
    /** Nach einem Presetwechsel im stummen Zustand: Glaetter direkt auf die neuen Werte setzen. */
    void snapToParams() noexcept;
    void setParams (const EngineParams& p) noexcept;

    void noteOn (int note, float velocity) noexcept { carrier.noteOn (note, velocity); }
    void noteOff (int note) noexcept { carrier.noteOff (note); }
    void allNotesOff() noexcept { carrier.allNotesOff(); }
    void setPitchBend (float semitones) noexcept { carrier.setPitchBend (semitones); }

    void setLfoRate (float hz) noexcept { lfoRateOverride = hz; }
    void setLfoPhase (float p) noexcept { lfo.setPhase (p); }

    /** Patchbay (gehoert dem Processor, nullptr = nur Normalverbindungen). */
    void setPatch (const PatchState* p) noexcept { patch = p; }
    /** Wert einer Patchbay-Quelle (fuer Tests/Anzeige). Huellkurven/Pegel 0..~1, LFO bipolar. */
    float getSourceValue (Src s) const noexcept;

    /** modIn: Modulator mono (nullptr = Stille), carrierIn: externer Traeger mono (nullptr = keiner). */
    void render (const float* modIn, const float* carrierIn, float* outL, float* outR, int numSamples) noexcept;

    // Anzeige/Patchbay
    float getBandEnvelope (int band) const noexcept { return bank.getEnvelope (band); }
    int getBandCount() const noexcept { return bank.getBandCount(); }
    float getLfoValue() const noexcept { return lastLfo; }
    float getModulatorLevel() const noexcept { return modLevel; }
    bool isCarrierActive() const noexcept { return carrier.isActive(); }

private:
    void updateControls() noexcept;
    float bandLevelFor (int band) const noexcept;

    static constexpr int controlInterval = 32;

    EngineParams params;
    FilterBank bank;
    Carrier carrier;
    Lfo lfo;
    float sampleRate = 48000.0f;
    float lfoRateOverride = -1.0f, lastLfo = 0.0f;
    int controlCounter = 0;
    const PatchState* patch = nullptr;
    std::array<float, numSrc> srcValue {}; // pro Steuer-Intervall aktualisiert
    static int controlIndexFor (int band, int numBands) noexcept;

    // Modulator-Rauschsperre
    EnvelopeFollower gateFollower;
    float gateThreshold = 0.001f, gateGain = 0.0f, gateCoef = 0.01f, modGain = 1.0f, modLevel = 0.0f;
    // Zischlaute: Hochpass 2. Ordnung bei ~5 kHz auf den Modulator
    float sibS1 = 0.0f, sibS2 = 0.0f, sibG = 0.0f, sibK = 1.414f, sibH = 1.0f, sibGate = 0.0f;

    Smoother volumeSm, modDirectSm, carDirectSm, sibSm;
    float driveGain = 1.0f, driveMakeup = 1.0f, makeupGain = 1.0f;
    bool driveActive = false;
};
} // namespace sw
