#pragma once

#include "DspCommon.h"
#include "Effects.h"
#include "Filters.h"
#include "Lfo.h"
#include "Oscillator.h"
#include "Patch.h"

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <memory>
#include <vector>

namespace sg
{
/** Alle klangrelevanten Parameter in Klartext-Einheiten. Wird pro Block vom Processor befuellt. */
struct EngineParams
{
    // VCOs
    int   osc1Wave = 1, osc2Wave = 1;     // 0 Tri, 1 Saw, 2 Ramp, 3 Pulse
    int   osc1Octave = 0, osc2Octave = 0; // -2..+2
    float osc2Semi = 0.0f;                // -12..+12 Halbtoene
    float osc1Fine = 0.0f, osc2Fine = 0.0f; // Cent
    float osc1Pw = 0.5f, osc2Pw = 0.5f;
    bool  sync = false;                   // OSC1 wird von OSC2 zurueckgesetzt
    float glide = 0.0f;                   // Sekunden
    float modPitch = 0.0f;                // Betrag der Pitch-Mod-Eingaenge (0..1 -> 0..4 Oktaven, quadratisch)

    // Mixer
    float mixOsc1 = 0.8f, mixOsc2 = 0.0f, mixNoise = 0.0f;

    // Filter
    float cutoff = 2000.0f;               // Hz
    float resonance = 0.0f;               // 0..1 (1 = Selbstoszillation)
    float keytrack = 0.0f;                // 0..1
    float filterEnvAmount = 0.5f;         // VCF MOD 1: -1..+1 (je +-7 Oktaven)
    float filterLfoAmount = 0.0f;         // VCF MOD 2: 0..1 (+-4 Oktaven)
    float hpCutoff = 10.0f;               // Hz

    // ADSR / VCA
    float attack = 0.002f, decay = 0.3f, sustain = 0.6f, release = 0.2f;
    float vcaEnvAmount = 1.0f;            // 0 = VCA offen (Drone), 1 = voll ueber VCA-CV
    bool  retrigger = true;               // ADSR bei Legato neu starten

    // LFO
    int   lfoWave = 0;                    // 0 Tri, 1 Square, 2 Saw, 3 Ramp, 4 S&H
    float lfoRate = 2.0f;                 // Hz (bei Host-Sync vom Processor aus BPM berechnet)

    // Utilities
    float attenuator = 1.0f;              // -1..+1

    // Output
    float drive = 0.0f;                   // 0..1
    float reverbMix = 0.0f;               // 0..1
    float reverbDecay = 0.5f, reverbTone = 0.5f;
    float volumeDb = -6.0f;
    int   oversamplingIndex = 1;          // 0 = 1x, 1 = 2x, 2 = 4x
};

class SynthEngine
{
public:
    static constexpr int maxSubBlock = 64;

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();
    /** Loescht die Hallfahne und setzt alle Glaetter auf die aktuellen Parameter (Noten bleiben). */
    void snapToParams() noexcept;

    void setParams (const EngineParams& p) noexcept;
    /** Kabelzustand (lock-frei, gehoert dem Processor). nullptr = nur Normalverbindungen. */
    void setPatch (const PatchState* p) noexcept { patch = p; }

    void noteOn (int note, float velocity) noexcept;
    void noteOff (int note) noexcept;
    void allNotesOff() noexcept;
    void setPitchBend (float semitones) noexcept { pitchBend = semitones; }

    /** LFO-Phase fuer Host-Sync setzen (0..1). */
    void setLfoPhase (float p) noexcept { lfo.setPhase (p); }
    /** LFO-Rate direkt setzen (Host-Sync, ueberschreibt EngineParams::lfoRate bis zum naechsten setParams). */
    void setLfoRate (float hz) noexcept { params.lfoRate = hz; }

    /** Rendert numSamples Samples. outR darf nullptr sein (dann nur linker Kanal). */
    void render (float* outL, float* outR, int numSamples) noexcept;
    /** Mono-Variante (linker Kanal), fuer Tests. */
    void render (float* out, int numSamples) noexcept { render (out, nullptr, numSamples); }

    int getLatencySamples() const noexcept;
    bool isGateOpen() const noexcept { return numHeld > 0; }
    float getCurrentPitch() const noexcept { return currentPitch; }
    float getLfoValue() const noexcept { return lastLfo; }
    float getEnvValue() const noexcept { return env.getLevel(); }
    bool isUsingAudioRateModulation() const noexcept { return audioRateMod; }

private:
    void snapSmoothers() noexcept;
    /** Grundwerte + langsame Modulationsquellen eines Basis-Samples. */
    struct Frame
    {
        float pitch, cutoffOct, res, vcaAmt, pw1, pw2, m1, m2, mn;
        float envAmt, lfoAmt, pitchDepth, atten, GHp;
        float lfo, env, kb, vel, gate;
    };
    /** Fertige Steuerwerte fuer Oszillatoren, Filter und VCA. */
    struct Controls
    {
        float inc1, inc2, pw1, pw2, vca;
        LadderFilter::Coeffs ladder;
    };

    void renderSubBlock (float* outL, float* outR, int n) noexcept;
    void resolveRouting() noexcept;
    bool isAudioRate (int src, int depth = 0) const noexcept;
    /** Wendet die Matrix an. audio = { osc1, osc2, noise, mix } des aktuellen Samples. */
    enum : unsigned { gPitch1 = 1, gPitch2 = 2, gPw = 4, gFilter = 8, gVca = 16, gAll = 31 };
    /** Fuellt die per mask gewaehlten Gruppen von c (Audio-Rate-Pfad rechnet nur betroffene Gruppen neu). */
    void computeControls (const Frame& f, const float* audio, float invFsOs, float fsOs, Controls& c, unsigned mask) noexcept;
    float sourceValue (int src, const Frame& f, const float* audio) const noexcept;
    juce::dsp::Oversampling<float>* activeOversampler() noexcept;

    double sampleRate = 48000.0;
    EngineParams params;
    const PatchState* patch = nullptr;

    Oscillator osc1, osc2;
    Noise noise;
    LadderFilter ladder;
    OnePoleHighpass highpass;
    Envelope env;
    Lfo lfo;
    DcBlocker dcBlocker;
    Drive driveStage;
    SpringReverb reverb;

    std::unique_ptr<juce::dsp::Oversampling<float>> os2x, os4x;
    int osIndex = 1, pendingOsIndex = 1;

    // Glaettung
    Smoother cutoffLog2, resSm, mix1Sm, mix2Sm, mixNSm, vcaAmtSm, volumeSm, hpLog2, envAmtSm, lfoAmtSm,
        keytrackSm, pw1Sm, pw2Sm, pitchDepthSm, attenSm, driveSm, revMixSm;

    // Noten
    std::array<int, 16> heldNotes {};
    int numHeld = 0;
    float targetPitch = 60.0f, currentPitch = 60.0f;
    bool hasPlayed = false;
    float velocity = 1.0f;
    float pitchBend = 0.0f;
    float glideCoef = 1.0f;

    // Modulationsmatrix
    std::array<int, numDst> route {};
    bool audioRateMod = false;
    unsigned audioMask = 0;
    float attValue = 0.0f, multValue = 0.0f;   // Utility-Ausgaenge (z^-1 bei Rueckkopplung)
    std::array<float, 4> lastAudio {};          // osc1, osc2, noise, mix des letzten Samples
    float lastLfo = 0.0f;

    // Sub-Block-Puffer (Basisrate)
    std::array<Frame, maxSubBlock> frames {};
    std::array<Controls, maxSubBlock> controls {};
    std::array<float, maxSubBlock> outBuf {};
};
} // namespace sg
