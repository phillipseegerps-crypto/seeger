#pragma once

#include "Parameters.h"
#include "dsp/Patch.h"
#include "dsp/TalkGenerator.h"
#include "dsp/VocoderEngine.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <functional>

/**
    Vougeoder. Zwei Varianten aus einem Code:
    - Instrument (fxVariant = false): Traeger per MIDI gespielt, Modulator kommt ueber den Sidechain.
    - Effekt (fxVariant = true): sitzt auf der Traeger-Spur (Haupteingang), Modulator ueber den Sidechain.
*/
class VougeoderProcessor final : public juce::AudioProcessor,
                                 private juce::AsyncUpdater
{
public:
    explicit VougeoderProcessor (bool fxVariant);
    ~VougeoderProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override { prepared.store (false); }
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return fx ? "Vougeoder FX" : "Vougeoder"; }
    bool acceptsMidi() const override { return ! fx; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---------------------------------------------------------------- Presets
    void loadFactoryPreset (int index);
    bool saveUserPreset (const juce::File& file);
    bool loadUserPreset (const juce::File& file);
    static juce::File getUserPresetFolder();
    juce::String getPresetName() const;
    /** Klickfreier Presetwechsel fuer die GUI (5-ms-Blende). Nur Message-Thread. */
    void requestFactoryPreset (int index);
    bool requestUserPreset (const juce::File& file);
    void dispatchPendingPresetChange() { handleUpdateNowIfNeeded(); }

    bool isFxVariant() const noexcept { return fx; }

    // ---------------------------------------------------------------- MIDI-Learn (Instrument)
    void startMidiLearn (int parameterIndex) noexcept { learnTarget.store (parameterIndex); }
    void cancelMidiLearn() noexcept { learnTarget.store (-1); }
    int getMidiLearnTarget() const noexcept { return learnTarget.load(); }
    int getLearnedCc (int parameterIndex) const noexcept;
    void clearMidiLearn (int parameterIndex) noexcept;

    // ---------------------------------------------------------------- Patchbay (nur Message-Thread)
    void connectCable (sw::Dst dst, sw::Src src, juce::uint32 colour);
    void disconnectCable (sw::Dst dst);
    juce::uint32 getCableColour (sw::Dst dst) const;
    void setCableColour (sw::Dst dst, juce::uint32 colour);
    const sw::PatchState& getPatch() const noexcept { return patch; }

    juce::AudioProcessorValueTreeState apvts;

    /** Fuer die GUI (LED-/Pegelanzeigen). */
    std::array<std::atomic<float>, sw::FilterBank::maxBands> uiBandEnv {};
    std::atomic<int> uiBandCount { 10 };
    std::atomic<float> uiModLevel { 0.0f }, uiLfo { 0.0f };
    std::atomic<bool> uiCarrierActive { false };
    /** Vorschau-Pfad aktiv: interne Sprechstimme bzw. automatischer Drone-Traeger. */
    std::atomic<bool> uiInternalVoice { false }, uiAutoCarrier { false };

    float getUiScale() const { return (float) apvts.state.getProperty ("uiScale", 1.0f); }
    void setUiScale (float s) { apvts.state.setProperty ("uiScale", juce::jlimit (1.0f, 2.0f, s), nullptr); }

private:
    static BusesProperties makeBuses (bool fx);
    void updateEngineParams() noexcept;
    void handleMidi (const juce::MidiMessage& m) noexcept;
    void forceParametersFromState();
    void syncPatchFromState();
    juce::ValueTree getPatchTree();
    void handleAsyncUpdate() override;
    void requestPresetChange (std::function<void()> apply);
    void applyPresetFade (float* l, float* r, int numSamples) noexcept;
    bool isAudioRunning() const noexcept;
    void renderChunk (const float* mod, const float* car, float* l, float* r, int n) noexcept;

    const bool fx;
    sw::VocoderEngine engine;
    sw::PatchState patch;
    int currentProgram = 0;
    int droneNotePlaying = -1;

    std::vector<float> modScratch, carScratch, talkScratch;

    // Vorschau-Pfad: bis echtes Signal ankommt, klingt jedes Preset mit interner Stimme bzw. Drone.
    // Einmal erkannt, bleibt die Instanz beim echten Signal (Latch, nur Audio-Thread).
    sw::TalkGenerator talk;
    bool sidechainSeen = false, midiSeen = false, trackAudioSeen = false, forceInternalCarrier = false;
    // Pegelangleich nur im Vorschau-Pfad (jedes Preset gleich laut), gleitet zurueck auf 1 bei echtem Signal
    float previewRms = 0.0f, previewGain = 1.0f, previewRmsCoef = 0.001f, previewGainCoef = 0.0005f;
    void processOutputStage (float* l, float* r, int n, bool preview) noexcept;

    // MIDI-Learn: CC -> Parameterindex (-1 = frei)
    std::array<std::atomic<int>, 128> ccMap;
    std::atomic<int> learnTarget { -1 };
    juce::Array<juce::RangedAudioParameter*> paramList;

    struct Ptrs
    {
        std::atomic<float> *mode {}, *bands {}, *res {}, *shift {}, *att {}, *rel {}, *hold {}, *spread {}, *sib {},
            *modGain {}, *gate {}, *src {}, *wave {}, *pw {}, *oct {}, *detune {}, *bmix {}, *noise {}, *mono {},
            *glide {}, *cA {}, *cD {}, *cS {}, *cR {}, *drone {}, *droneNote {}, *modDirect {}, *carDirect {},
            *lfoWave {}, *lfoRate {}, *lfoSync {}, *lfoDiv {}, *lfoShift {}, *sweep {}, *sweepWidth {}, *drive {}, *volume {},
            *modSource {};
        std::array<std::atomic<float>*, pid::numBandControls> band {};
    } p;

    // Presetwechsel-Blende: Idle -> FadingOut -> Muted (AsyncUpdate) -> Applied -> Einblenden -> Idle
    enum PresetSwitch : int { switchIdle, switchFadingOut, switchMuted, switchApplied };
    std::atomic<int> presetSwitch { switchIdle };
    std::function<void()> pendingPresetApply; // nur Message-Thread
    float presetFadeGain = 1.0f, presetFadeStep = 1.0f / 240.0f;
    std::atomic<juce::uint32> lastProcessMs { 0 };
    std::atomic<bool> prepared { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VougeoderProcessor)
};
