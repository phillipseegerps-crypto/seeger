#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

/** Alle Parameter-IDs zentral. Die IDs sind Teil des Preset-/Session-Formats: nicht umbenennen. */
namespace pid
{
#define SW_ID(name) inline constexpr const char* name = #name;
SW_ID (mode) SW_ID (bands) SW_ID (resonance) SW_ID (shift) SW_ID (env_attack) SW_ID (env_release) SW_ID (hold)
SW_ID (spread) SW_ID (sibilance) SW_ID (mod_gain) SW_ID (gate)
SW_ID (car_source) SW_ID (car_wave) SW_ID (car_pw) SW_ID (car_oct) SW_ID (car_detune) SW_ID (car_bmix) SW_ID (car_noise)
SW_ID (car_mono) SW_ID (car_glide) SW_ID (car_attack) SW_ID (car_decay) SW_ID (car_sustain) SW_ID (car_release)
SW_ID (drone) SW_ID (drone_note)
SW_ID (mod_direct) SW_ID (car_direct) SW_ID (mod_source)
SW_ID (lfo_wave) SW_ID (lfo_rate) SW_ID (lfo_sync) SW_ID (lfo_div) SW_ID (lfo_shift) SW_ID (sweep) SW_ID (sweep_width)
SW_ID (drive) SW_ID (volume)
#undef SW_ID

inline constexpr int numBandControls = 10;
inline juce::String band (int i) { return "band" + juce::String (i + 1); }
} // namespace pid

namespace swparams
{
inline const juce::StringArray modeNames { "Vocoder", "Filterbank" };
inline const juce::StringArray bandNames { "10", "16", "20" };
inline constexpr int bandCounts[] { 10, 16, 20 };
inline const juce::StringArray sourceNames { "Intern", "Extern" };
inline const juce::StringArray modSourceNames { "Auto", "Sidechain", "Intern" };
inline const juce::StringArray carWaveNames { "Saw", "Pulse", "Saw+Pulse" };
inline const juce::StringArray lfoWaveNames { "Triangle", "Square", "Saw", "Ramp", "S&H" };
inline const juce::StringArray lfoDivNames { "4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32",
                                             "1/4T", "1/8T", "1/16T", "1/4.", "1/8.", "1/16." };
/** Laenge der LFO-Teiler in Vierteln (passend zu lfoDivNames). */
inline constexpr float lfoDivBeats[] { 16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f,
                                       2.0f / 3.0f, 1.0f / 3.0f, 1.0f / 6.0f, 1.5f, 0.75f, 0.375f };

/** Logarithmische Range (gleiche Verhaeltnisse pro Weg) fuer Frequenzen und Zeiten. */
inline juce::NormalisableRange<float> logRange (float lo, float hi)
{
    return { lo, hi,
             [] (float s, float e, float n) { return s * std::pow (e / s, n); },
             [] (float s, float e, float v) { return std::log (v / s) / std::log (e / s); },
             [] (float s, float e, float v) { return juce::jlimit (s, e, v); } };
}

/** fxVariant: Effekt-Version (Traeger standardmaessig extern = Spur, auf der das Plugin sitzt). */
inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout (bool fxVariant)
{
    using namespace juce;
    using F = AudioParameterFloat;
    using C = AudioParameterChoice;
    using B = AudioParameterBool;
    using I = AudioParameterInt;
    constexpr int v = 1; // Parameter-Versionshinweis fuer VST3/AU

    auto sec = AudioParameterFloatAttributes().withLabel ("s").withStringFromValueFunction (
        [] (float x, int) { return x < 1.0f ? String (x * 1000.0f, x < 0.01f ? 1 : 0) + " ms" : String (x, 2) + " s"; });
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float x, int) { return String (roundToInt (x * 100.0f)) + " %"; });
    auto db = AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (
        [] (float x, int) { return String (x, 1) + " dB"; });
    auto oct = AudioParameterFloatAttributes().withLabel ("oct").withStringFromValueFunction (
        [] (float x, int) { return (x > 0.0f ? "+" : "") + String (x, 2) + " oct"; });
    auto times = AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float x, int) { return String (x, 2) + "x"; });
    auto hz = AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (
        [] (float x, int) { return String (x, x < 10.0f ? 2 : 1) + " Hz"; });

    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto add = [&p] (auto* param) { p.emplace_back (param); };

    // Vocoder-Kern
    add (new C ({ pid::mode, v }, "Mode", modeNames, 0));
    add (new C ({ pid::bands, v }, "Bands", bandNames, 0));
    add (new F ({ pid::resonance, v }, "Resonance", logRange (0.5f, 5.0f), 1.0f, times));
    add (new F ({ pid::shift, v }, "Spectral Shift", NormalisableRange<float> (-2.0f, 2.0f), 0.0f, oct));
    add (new F ({ pid::env_attack, v }, "Env Attack", logRange (0.0005f, 0.05f), 0.004f, sec));
    add (new F ({ pid::env_release, v }, "Env Release", logRange (0.005f, 2.0f), 0.06f, sec));
    add (new B ({ pid::hold, v }, "Hold", false));
    for (int i = 0; i < pid::numBandControls; ++i)
        add (new F ({ pid::band (i), v }, "Band " + String (i + 1), NormalisableRange<float> (0.0f, 1.0f), 1.0f, pct));
    add (new F ({ pid::spread, v }, "Stereo Spread", NormalisableRange<float> (0.0f, 1.0f), 0.3f, pct));
    add (new F ({ pid::sibilance, v }, "Sibilance", NormalisableRange<float> (0.0f, 1.0f), 0.3f, pct));
    add (new F ({ pid::mod_gain, v }, "Mod Gain", NormalisableRange<float> (-24.0f, 24.0f), 0.0f, db));
    add (new F ({ pid::gate, v }, "Mod Gate", NormalisableRange<float> (-80.0f, -20.0f), -60.0f, db));
    // Auto: interne Sprechstimme/Drone, bis echtes Signal (Sidechain, MIDI, Spur) ankommt
    add (new C ({ pid::mod_source, v }, "Mod Source", modSourceNames, 0));

    // Traeger
    add (new C ({ pid::car_source, v }, "Carrier Source", sourceNames, fxVariant ? 1 : 0));
    add (new C ({ pid::car_wave, v }, "Carrier Wave", carWaveNames, 0));
    add (new F ({ pid::car_pw, v }, "Carrier PW", NormalisableRange<float> (0.05f, 0.95f), 0.5f, pct));
    add (new I ({ pid::car_oct, v }, "Carrier Octave", -2, 2, 0));
    add (new F ({ pid::car_detune, v }, "Carrier Detune", NormalisableRange<float> (0.0f, 50.0f), 8.0f,
                 AudioParameterFloatAttributes().withLabel ("ct")));
    add (new F ({ pid::car_bmix, v }, "Carrier Osc B", NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
    add (new F ({ pid::car_noise, v }, "Carrier Noise", NormalisableRange<float> (0.0f, 1.0f), 0.05f, pct));
    add (new B ({ pid::car_mono, v }, "Carrier Mono", false));
    add (new F ({ pid::car_glide, v }, "Glide", NormalisableRange<float> (0.0f, 2.0f, 0.0f, 0.35f), 0.0f, sec));
    add (new F ({ pid::car_attack, v }, "Carrier Attack", logRange (0.0005f, 10.0f), 0.005f, sec));
    add (new F ({ pid::car_decay, v }, "Carrier Decay", logRange (0.001f, 10.0f), 0.3f, sec));
    add (new F ({ pid::car_sustain, v }, "Carrier Sustain", NormalisableRange<float> (0.0f, 1.0f), 1.0f, pct));
    add (new F ({ pid::car_release, v }, "Carrier Release", logRange (0.001f, 10.0f), 0.2f, sec));
    add (new B ({ pid::drone, v }, "Drone", fxVariant));
    add (new I ({ pid::drone_note, v }, "Drone Note", 24, 84, 48));

    // Mischung
    add (new F ({ pid::mod_direct, v }, "Mod Direct", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    add (new F ({ pid::car_direct, v }, "Carrier Direct", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));

    // LFO
    add (new C ({ pid::lfo_wave, v }, "LFO Wave", lfoWaveNames, 0));
    add (new F ({ pid::lfo_rate, v }, "LFO Rate", logRange (0.02f, 20.0f), 0.5f, hz));
    add (new B ({ pid::lfo_sync, v }, "LFO Sync", false));
    add (new C ({ pid::lfo_div, v }, "LFO Division", lfoDivNames, 2));
    add (new F ({ pid::lfo_shift, v }, "LFO > Shift", NormalisableRange<float> (0.0f, 2.0f), 0.0f, oct));
    add (new F ({ pid::sweep, v }, "Sweep", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    add (new F ({ pid::sweep_width, v }, "Sweep Width", NormalisableRange<float> (0.05f, 1.0f), 0.25f, pct));

    // Ausgang
    add (new F ({ pid::drive, v }, "Drive", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    add (new F ({ pid::volume, v }, "Volume", NormalisableRange<float> (-36.0f, 6.0f), -6.0f, db));

    return { p.begin(), p.end() };
}
} // namespace swparams
