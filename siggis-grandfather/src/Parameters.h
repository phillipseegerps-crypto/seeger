#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

/** Alle Parameter-IDs zentral. Die IDs sind Teil des Preset-/Session-Formats: nicht umbenennen. */
namespace pid
{
#define SG_ID(name) inline constexpr const char* name = #name;
SG_ID (osc1_wave) SG_ID (osc1_oct) SG_ID (osc1_fine) SG_ID (osc1_pw)
SG_ID (osc2_wave) SG_ID (osc2_oct) SG_ID (osc2_semi) SG_ID (osc2_fine) SG_ID (osc2_pw)
SG_ID (osc_sync) SG_ID (glide) SG_ID (mod_pitch)
SG_ID (mix_osc1) SG_ID (mix_osc2) SG_ID (mix_noise)
SG_ID (vcf_cutoff) SG_ID (vcf_res) SG_ID (vcf_keytrack) SG_ID (vcf_env) SG_ID (vcf_lfo) SG_ID (hpf_cutoff)
SG_ID (env_attack) SG_ID (env_decay) SG_ID (env_sustain) SG_ID (env_release) SG_ID (env_retrig)
SG_ID (vca_env)
SG_ID (lfo_wave) SG_ID (lfo_rate) SG_ID (lfo_sync) SG_ID (lfo_div)
SG_ID (util_atten)
SG_ID (drive) SG_ID (volume) SG_ID (oversampling)
SG_ID (rev_mix) SG_ID (rev_decay) SG_ID (rev_tone)
SG_ID (arp_mode) SG_ID (arp_rate) SG_ID (arp_oct) SG_ID (arp_gate) SG_ID (seq_length) SG_ID (seq_swing)
#undef SG_ID

inline constexpr int numSteps = 16;
inline juce::String seqStep (int i) { return "seq_step" + juce::String (i + 1); }
inline juce::String seqGate (int i) { return "seq_gate" + juce::String (i + 1); }
} // namespace pid

namespace sgparams
{
inline const juce::StringArray waveNames { "Triangle", "Saw", "Ramp", "Pulse" };
inline const juce::StringArray octaveNames { "32'", "16'", "8'", "4'", "2'" };
inline const juce::StringArray lfoWaveNames { "Triangle", "Square", "Saw", "Ramp", "S&H" };
inline const juce::StringArray lfoDivNames { "4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32",
                                             "1/4T", "1/8T", "1/16T", "1/4.", "1/8.", "1/16." };
/** Laenge der LFO-Teiler in Vierteln (passend zu lfoDivNames). */
inline constexpr float lfoDivBeats[] { 16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f,
                                       2.0f / 3.0f, 1.0f / 3.0f, 1.0f / 6.0f, 1.5f, 0.75f, 0.375f };
inline const juce::StringArray arpModeNames { "Off", "Up", "Down", "Up/Down", "Random", "Sequencer" };
inline const juce::StringArray arpRateNames { "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T" };
inline constexpr float arpRateBeats[] { 1.0f, 0.5f, 0.25f, 0.125f, 1.0f / 3.0f, 1.0f / 6.0f };
inline const juce::StringArray osNames { "1x", "2x", "4x" };

/** Logarithmische Range (gleiche Verhaeltnisse pro Weg) fuer Frequenzen und Zeiten. */
inline juce::NormalisableRange<float> logRange (float lo, float hi)
{
    return { lo, hi,
             [] (float s, float e, float n) { return s * std::pow (e / s, n); },
             [] (float s, float e, float v) { return std::log (v / s) / std::log (e / s); },
             [] (float s, float e, float v) { return juce::jlimit (s, e, v); } };
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    using F = AudioParameterFloat;
    using C = AudioParameterChoice;
    using B = AudioParameterBool;
    using I = AudioParameterInt;
    constexpr int v = 1; // Parameter-Versionshinweis fuer VST3/AU

    auto hz = AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (
        [] (float x, int) { return x < 1000.0f ? String (x, x < 100.0f ? 1 : 0) + " Hz" : String (x / 1000.0f, 2) + " kHz"; });
    auto sec = AudioParameterFloatAttributes().withLabel ("s").withStringFromValueFunction (
        [] (float x, int) { return x < 1.0f ? String (x * 1000.0f, x < 0.01f ? 1 : 0) + " ms" : String (x, 2) + " s"; });
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float x, int) { return String (roundToInt (x * 100.0f)) + " %"; });
    auto bip = AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float x, int) { return (x > 0.0f ? "+" : "") + String (roundToInt (x * 100.0f)) + " %"; });
    auto cents = AudioParameterFloatAttributes().withLabel ("ct");
    auto db = AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (
        [] (float x, int) { return String (x, 1) + " dB"; });

    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto add = [&p] (auto* param) { p.emplace_back (param); };

    // VCO 1
    add (new C ({ pid::osc1_wave, v }, "OSC1 Wave", waveNames, 1));
    add (new C ({ pid::osc1_oct, v }, "OSC1 Octave", octaveNames, 2));
    add (new F ({ pid::osc1_fine, v }, "OSC1 Fine", NormalisableRange<float> (-100.0f, 100.0f), 0.0f, cents));
    add (new F ({ pid::osc1_pw, v }, "OSC1 PW", NormalisableRange<float> (0.05f, 0.95f), 0.5f, pct));
    // VCO 2
    add (new C ({ pid::osc2_wave, v }, "OSC2 Wave", waveNames, 1));
    add (new C ({ pid::osc2_oct, v }, "OSC2 Octave", octaveNames, 2));
    add (new I ({ pid::osc2_semi, v }, "OSC2 Semi", -12, 12, 0));
    add (new F ({ pid::osc2_fine, v }, "OSC2 Fine", NormalisableRange<float> (-100.0f, 100.0f), 0.0f, cents));
    add (new F ({ pid::osc2_pw, v }, "OSC2 PW", NormalisableRange<float> (0.05f, 0.95f), 0.5f, pct));
    add (new B ({ pid::osc_sync, v }, "Hard Sync", false));
    add (new F ({ pid::glide, v }, "Glide", NormalisableRange<float> (0.0f, 2.0f, 0.0f, 0.35f), 0.0f, sec));
    add (new F ({ pid::mod_pitch, v }, "Pitch Mod", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    // Mixer
    add (new F ({ pid::mix_osc1, v }, "Mix OSC1", NormalisableRange<float> (0.0f, 1.0f), 0.8f, pct));
    add (new F ({ pid::mix_osc2, v }, "Mix OSC2", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    add (new F ({ pid::mix_noise, v }, "Mix Noise", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    // Filter
    add (new F ({ pid::vcf_cutoff, v }, "Cutoff", logRange (20.0f, 20000.0f), 1200.0f, hz));
    add (new F ({ pid::vcf_res, v }, "Resonance", NormalisableRange<float> (0.0f, 1.0f), 0.1f, pct));
    add (new F ({ pid::vcf_keytrack, v }, "Keytrack", NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
    add (new F ({ pid::vcf_env, v }, "Filter Env", NormalisableRange<float> (-1.0f, 1.0f), 0.35f, bip));
    add (new F ({ pid::vcf_lfo, v }, "Filter LFO", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    add (new F ({ pid::hpf_cutoff, v }, "Highpass", logRange (10.0f, 2000.0f), 10.0f, hz));
    // ADSR / VCA
    add (new F ({ pid::env_attack, v }, "Attack", logRange (0.0005f, 10.0f), 0.002f, sec));
    add (new F ({ pid::env_decay, v }, "Decay", logRange (0.001f, 10.0f), 0.35f, sec));
    add (new F ({ pid::env_sustain, v }, "Sustain", NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
    add (new F ({ pid::env_release, v }, "Release", logRange (0.001f, 10.0f), 0.15f, sec));
    add (new B ({ pid::env_retrig, v }, "Env Retrigger", true));
    add (new F ({ pid::vca_env, v }, "VCA Env", NormalisableRange<float> (0.0f, 1.0f), 1.0f, pct));
    // LFO
    add (new C ({ pid::lfo_wave, v }, "LFO Wave", lfoWaveNames, 0));
    add (new F ({ pid::lfo_rate, v }, "LFO Rate", logRange (0.02f, 40.0f), 2.0f, hz));
    add (new B ({ pid::lfo_sync, v }, "LFO Sync", false));
    add (new C ({ pid::lfo_div, v }, "LFO Division", lfoDivNames, 4));
    // Utilities
    add (new F ({ pid::util_atten, v }, "Attenuator", NormalisableRange<float> (-1.0f, 1.0f), 1.0f, bip));
    // Output
    add (new F ({ pid::drive, v }, "Drive", NormalisableRange<float> (0.0f, 1.0f), 0.1f, pct));
    add (new F ({ pid::volume, v }, "Volume", NormalisableRange<float> (-36.0f, 6.0f), -6.0f, db));
    add (new C ({ pid::oversampling, v }, "Oversampling", osNames, 1));
    // Federhall
    add (new F ({ pid::rev_mix, v }, "Spring Mix", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    add (new F ({ pid::rev_decay, v }, "Spring Decay", NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
    add (new F ({ pid::rev_tone, v }, "Spring Tone", NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
    // Arp / Sequencer
    add (new C ({ pid::arp_mode, v }, "Arp Mode", arpModeNames, 0));
    add (new C ({ pid::arp_rate, v }, "Arp Rate", arpRateNames, 2));
    add (new I ({ pid::arp_oct, v }, "Arp Octaves", 1, 3, 1));
    add (new F ({ pid::arp_gate, v }, "Arp Gate", NormalisableRange<float> (0.05f, 1.0f), 0.5f, pct));
    add (new I ({ pid::seq_length, v }, "Seq Length", 1, pid::numSteps, 16));
    add (new F ({ pid::seq_swing, v }, "Swing", NormalisableRange<float> (0.0f, 0.6f), 0.0f, pct));
    for (int i = 0; i < pid::numSteps; ++i)
    {
        add (new I ({ pid::seqStep (i), v }, "Step " + String (i + 1) + " Pitch", -24, 24, 0));
        add (new B ({ pid::seqGate (i), v }, "Step " + String (i + 1) + " Gate", true));
    }

    return { p.begin(), p.end() };
}
} // namespace sgparams
