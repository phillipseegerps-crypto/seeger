#pragma once

#include "Parameters.h"
#include "Presets.h"
#include "dsp/Patch.h"
#include "dsp/Sequencer.h"
#include "dsp/SynthEngine.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

class SiggisGrandfatherProcessor final : public juce::AudioProcessor,
                                         private juce::Timer
{
public:
    SiggisGrandfatherProcessor();
    ~SiggisGrandfatherProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    // Programme = Factory-Presets (fuer den Preset-Browser des Hosts)
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---------------------------------------------------------------- Patchbay
    void connectCable (sg::Dst dst, sg::Src src, juce::uint32 colour);
    void disconnectCable (sg::Dst dst);
    juce::uint32 getCableColour (sg::Dst dst) const;
    void setCableColour (sg::Dst dst, juce::uint32 colour);
    const sg::PatchState& getPatch() const noexcept { return patch; }

    // ---------------------------------------------------------------- Presets
    void loadFactoryPreset (int index);
    bool saveUserPreset (const juce::File& file);
    bool loadUserPreset (const juce::File& file);
    static juce::File getUserPresetFolder();
    juce::String getPresetName() const;

    // ---------------------------------------------------------------- MIDI-Learn
    void startMidiLearn (int parameterIndex) noexcept { learnTarget.store (parameterIndex); }
    void cancelMidiLearn() noexcept { learnTarget.store (-1); }
    int getMidiLearnTarget() const noexcept { return learnTarget.load(); }
    int getLearnedCc (int parameterIndex) const noexcept;
    void clearMidiLearn (int parameterIndex) noexcept;

    juce::AudioProcessorValueTreeState apvts;

    /** Fuer die GUI: aktueller Gate-Zustand und LFO-Wert (LED-Anzeigen). */
    std::atomic<float> uiLfoValue { 0.0f }, uiEnvValue { 0.0f };
    std::atomic<bool> uiGate { false };
    std::atomic<int> uiSeqStep { -1 };

    /** GUI-Skalierung (1.0 .. 2.0), wird im State gespeichert. Nur Message-Thread. */
    float getUiScale() const { return (float) apvts.state.getProperty ("uiScale", 1.0f); }
    void setUiScale (float s) { apvts.state.setProperty ("uiScale", juce::jlimit (1.0f, 2.0f, s), nullptr); }

private:
    void timerCallback() override;
    void updateEngineParams() noexcept;
    sg::Sequencer::Transport readTransport() const noexcept;
    void handleMidi (const juce::MidiMessage& m) noexcept;
    void syncPatchFromState();
    void forceParametersFromState();
    juce::ValueTree getPatchTree();

    sg::SynthEngine engine;
    sg::Sequencer sequencer;
    juce::MidiBuffer sequencedMidi;
    sg::PatchState patch;
    int currentProgram = 0;

    struct ParamPtrs
    {
        std::atomic<float>* get (juce::AudioProcessorValueTreeState& s, const juce::String& id)
        {
            auto* p = s.getRawParameterValue (id);
            jassert (p != nullptr);
            return p;
        }
    };
    std::atomic<float> *pOsc1Wave {}, *pOsc1Oct {}, *pOsc1Fine {}, *pOsc1Pw {}, *pOsc2Wave {}, *pOsc2Oct {},
        *pOsc2Semi {}, *pOsc2Fine {}, *pOsc2Pw {}, *pSync {}, *pGlide {}, *pModPitch {}, *pMix1 {}, *pMix2 {},
        *pMixN {}, *pCutoff {}, *pRes {}, *pKeytrack {}, *pVcfEnv {}, *pVcfLfo {}, *pHp {}, *pA {}, *pD {},
        *pS {}, *pR {}, *pRetrig {}, *pVcaEnv {}, *pLfoWave {}, *pLfoRate {}, *pLfoSync {}, *pLfoDiv {},
        *pAtten {}, *pDrive {}, *pVolume {}, *pOs {}, *pRevMix {}, *pRevDecay {}, *pRevTone {}, *pArpMode {},
        *pArpRate {}, *pArpOct {}, *pArpGate {}, *pSeqLen {}, *pSwing {};
    std::array<std::atomic<float>*, pid::numSteps> pSeqStep {}, pSeqGate {};

    // MIDI-Learn: CC -> Parameterindex (-1 = frei); Werte gehen per FIFO an den Message-Thread
    std::array<std::atomic<int>, 128> ccMap;
    std::atomic<int> learnTarget { -1 };
    juce::AbstractFifo ccFifo { 256 };
    std::array<std::pair<int, float>, 256> ccFifoData {};
    juce::Array<juce::RangedAudioParameter*> paramList;

    int lastLatency = -1;
    std::atomic<int> engineLatency { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SiggisGrandfatherProcessor)
};
