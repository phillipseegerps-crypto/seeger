#include "Presets.h"

namespace swpresets
{
using namespace pid;
using sw::Dst;
using sw::Src;

const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> presets = []
    {
        using V = std::vector<std::pair<juce::String, float>>;
        std::vector<FactoryPreset> p;
        p.push_back ({ "Init", "Init", {} });

        // ================================================================== Archetypen
        // Werte fuer Choice-Parameter sind Indizes: bands 0/1/2 = 10/16/20, car_wave 0 Saw, 1 Pulse, 2 Saw+Pulse,
        // lfo_div 4 = 1/4, 5 = 1/8, 6 = 1/16.
        p.push_back ({ "Classic Robot", "Robot",
            { { bands, 1 }, { resonance, 1.2f }, { env_attack, 0.003f }, { env_release, 0.05f },
              { car_wave, 0 }, { car_detune, 6.0f }, { car_bmix, 0.4f }, { car_noise, 0.08f },
              { car_mono, 1 }, { car_glide, 0.03f }, { sibilance, 0.4f }, { spread, 0.25f }, { volume, -4.0f } } });

        p.push_back ({ "Choir Pad", "Choir",
            { { bands, 2 }, { resonance, 1.5f }, { env_attack, 0.008f }, { env_release, 0.15f },
              { car_wave, 2 }, { car_detune, 18.0f }, { car_bmix, 0.7f }, { car_noise, 0.04f },
              { car_attack, 0.4f }, { car_release, 1.5f }, { sibilance, 0.25f }, { spread, 0.8f }, { volume, -3.0f } } });

        p.push_back ({ "Drum Chord", "Drums",
            { { bands, 0 }, { resonance, 2.0f }, { env_attack, 0.0008f }, { env_release, 0.03f },
              { drone, 1 }, { drone_note, 48 }, { car_wave, 0 }, { car_detune, 12.0f }, { car_bmix, 0.6f },
              { car_noise, 0.25f }, { sibilance, 0.15f }, { spread, 0.5f }, { gate, -50.0f }, { volume, -3.0f } } });

        p.push_back ({ "Resonant Sweep", "Filterbank",
            { { mode, 1 }, { bands, 2 }, { resonance, 3.0f }, { drone, 1 }, { drone_note, 36 },
              { car_wave, 0 }, { car_bmix, 0.5f }, { car_detune, 9.0f }, { lfo_wave, 0 }, { lfo_sync, 1 }, { lfo_div, 2 },
              { sweep, 1.0f }, { sweep_width, 0.2f }, { spread, 0.6f }, { volume, -8.0f } } });

        p.push_back ({ "Band Swap", "FX",
            { { bands, 0 }, { resonance, 1.4f }, { car_wave, 0 }, { car_bmix, 0.5f }, { car_noise, 0.05f },
              { sibilance, 0.2f }, { volume, -10.0f } }, {
              { Dst::Vca1, Src::Env10, cableColours[0] }, { Dst::Vca2, Src::Env9, cableColours[0] },
              { Dst::Vca3, Src::Env8, cableColours[0] }, { Dst::Vca4, Src::Env7, cableColours[0] },
              { Dst::Vca5, Src::Env6, cableColours[0] }, { Dst::Vca6, Src::Env5, cableColours[1] },
              { Dst::Vca7, Src::Env4, cableColours[1] }, { Dst::Vca8, Src::Env3, cableColours[1] },
              { Dst::Vca9, Src::Env2, cableColours[1] }, { Dst::Vca10, Src::Env1, cableColours[1] } } });

        p.push_back ({ "Hypno Voice", "Techno",
            { { bands, 1 }, { resonance, 2.4f }, { env_attack, 0.002f }, { env_release, 0.08f },
              { car_oct, -1 }, { car_wave, 1 }, { car_pw, 0.3f }, { car_bmix, 0.5f }, { car_detune, 5.0f },
              { car_mono, 1 }, { car_glide, 0.05f }, { lfo_sync, 1 }, { lfo_div, 5 }, { lfo_wave, 0 }, { lfo_shift, 0.15f },
              { drive, 0.3f }, { sibilance, 0.3f }, { spread, 0.35f }, { volume, -4.0f } } });

        // ================================================================== Ableitungen
        auto find = [&p] (const char* n) -> const FactoryPreset&
        {
            for (const auto& x : p) if (x.name == n) return x;
            return p.front();
        };
        auto derive = [&p, &find] (const char* name, const char* cat, const char* base, V over, std::vector<Cable> cables = {})
        {
            FactoryPreset out = find (base);
            out.name = name;
            out.category = cat;
            for (const auto& [id, v] : over)
            {
                bool replaced = false;
                for (auto& [oid, ov] : out.values)
                    if (oid == id) { ov = v; replaced = true; }
                if (! replaced) out.values.push_back ({ id, v });
            }
            if (! cables.empty()) out.cables = cables;
            p.push_back (out);
        };
        auto lfoTo = [] (std::initializer_list<Dst> dsts, juce::uint32 colour)
        {
            std::vector<Cable> c;
            for (auto d : dsts) c.push_back ({ d, Src::Lfo, colour });
            return c;
        };

        // ---- Robot (+11)
        derive ("Robot 10 Band", "Robot", "Classic Robot", { { bands, 0 } });
        derive ("Robot 20 Band", "Robot", "Classic Robot", { { bands, 2 }, { resonance, 1.6f } });
        derive ("Robot Pulse", "Robot", "Classic Robot", { { car_wave, 1 }, { car_pw, 0.25f } });
        derive ("Robot Buzz", "Robot", "Classic Robot", { { car_wave, 2 }, { drive, 0.45f }, { volume, -6.0f } });
        derive ("Robot Smooth", "Robot", "Classic Robot", { { env_release, 0.12f }, { resonance, 0.8f } });
        derive ("Robot Snappy", "Robot", "Classic Robot", { { env_attack, 0.0008f }, { env_release, 0.02f } });
        derive ("Robot Glide", "Robot", "Classic Robot", { { car_glide, 0.18f } });
        derive ("Robot Low", "Robot", "Classic Robot", { { car_oct, -1 }, { shift, -0.25f } });
        derive ("Robot Breathy", "Robot", "Classic Robot", { { car_noise, 0.3f }, { sibilance, 0.7f } });
        derive ("Robot Poly", "Robot", "Classic Robot", { { car_mono, 0 }, { spread, 0.6f } });
        derive ("Robot Radio", "Robot", "Classic Robot", { { band (0), 0.0f }, { band (1), 0.2f }, { band (9), 0.3f },
                { drive, 0.6f }, { spread, 0.0f } });

        // ---- Choir (+9)
        derive ("Choir Dark", "Choir", "Choir Pad", { { band (7), 0.5f }, { band (8), 0.3f }, { band (9), 0.2f } });
        derive ("Choir Airy", "Choir", "Choir Pad", { { car_noise, 0.2f }, { sibilance, 0.5f }, { band (0), 0.5f } });
        derive ("Choir Slow", "Choir", "Choir Pad", { { car_attack, 1.5f }, { car_release, 3.0f }, { env_release, 0.3f } });
        derive ("Choir Octaves", "Choir", "Choir Pad", { { car_oct, 1 }, { car_detune, 25.0f } });
        derive ("Choir Low Men", "Choir", "Choir Pad", { { car_oct, -1 }, { shift, -0.4f } });
        derive ("Choir Glass", "Choir", "Choir Pad", { { resonance, 3.5f }, { shift, 0.5f }, { volume, -6.0f } });
        derive ("Choir Wide", "Choir", "Choir Pad", { { spread, 1.0f }, { car_detune, 30.0f } });
        derive ("Choir Pulse", "Choir", "Choir Pad", { { car_wave, 1 }, { car_pw, 0.35f } });
        derive ("Choir Breathing", "Choir", "Choir Pad", { { lfo_rate, 0.2f }, { lfo_shift, 0.1f } });

        // ---- Drums (+9): Schlagzeug als Modulator, gehaltener Akkord als Traeger
        derive ("Drum Fifth", "Drums", "Drum Chord", { { car_detune, 0.0f }, { car_bmix, 0.0f } });
        derive ("Drum Noise", "Drums", "Drum Chord", { { car_noise, 0.8f }, { car_bmix, 0.2f }, { volume, -10.0f } });
        derive ("Drum Low Tone", "Drums", "Drum Chord", { { drone_note, 36 }, { car_oct, -1 } });
        derive ("Drum High Ring", "Drums", "Drum Chord", { { drone_note, 60 }, { resonance, 3.5f }, { volume, -6.0f } });
        derive ("Drum Tight", "Drums", "Drum Chord", { { env_release, 0.012f }, { gate, -40.0f } });
        derive ("Drum Wash", "Drums", "Drum Chord", { { env_release, 0.25f }, { spread, 0.9f } });
        derive ("Drum Shifted", "Drums", "Drum Chord", { { shift, 0.6f } });
        derive ("Drum Metal", "Drums", "Drum Chord", { { car_wave, 1 }, { car_pw, 0.1f }, { resonance, 4.0f }, { volume, -7.0f } });
        derive ("Drum Pulse Gate", "Drums", "Drum Chord", { { lfo_sync, 1 }, { lfo_div, 6 }, { lfo_wave, 1 } },
                lfoTo ({ Dst::Vca8, Dst::Vca9, Dst::Vca10 }, cableColours[3]));

        // ---- Filterbank (+9): kein Gesang noetig
        derive ("Slow Sweep", "Filterbank", "Resonant Sweep", { { lfo_sync, 0 }, { lfo_rate, 0.08f } });
        derive ("Eighth Sweep", "Filterbank", "Resonant Sweep", { { lfo_div, 5 }, { lfo_wave, 2 } });
        derive ("Random Bands", "Filterbank", "Resonant Sweep", { { lfo_wave, 4 }, { lfo_div, 6 }, { sweep_width, 0.1f }, { volume, -1.0f } });
        derive ("Formant Drone", "Filterbank", "Resonant Sweep", { { sweep, 0.0f }, { band (0), 0.3f }, { band (1), 1.0f },
                { band (2), 0.2f }, { band (3), 0.1f }, { band (4), 0.9f }, { band (5), 0.2f }, { band (6), 0.0f },
                { band (7), 0.6f }, { band (8), 0.1f }, { band (9), 0.0f } });
        derive ("Comb Pad", "Filterbank", "Resonant Sweep", { { sweep, 0.0f }, { resonance, 5.0f }, { band (1), 0.0f },
                { band (3), 0.0f }, { band (5), 0.0f }, { band (7), 0.0f }, { band (9), 0.0f } });
        derive ("Wide Sweep", "Filterbank", "Resonant Sweep", { { sweep_width, 0.5f }, { spread, 1.0f } });
        derive ("Shifting Bank", "Filterbank", "Resonant Sweep", { { sweep, 0.3f }, { lfo_shift, 0.6f } });
        derive ("Noise Bank", "Filterbank", "Resonant Sweep", { { car_noise, 1.0f }, { car_bmix, 0.0f }, { resonance, 4.5f } });
        derive ("Rhythm Bank", "Filterbank", "Resonant Sweep", { { sweep, 0.0f }, { lfo_wave, 1 }, { lfo_div, 6 } },
                lfoTo ({ Dst::Vca2, Dst::Vca4, Dst::Vca6, Dst::Vca8, Dst::Vca10 }, cableColours[2]));

        // ---- FX / Patch (+9)
        derive ("Giant", "FX", "Classic Robot", { { shift, -1.0f }, { car_oct, -1 }, { bands, 2 } });
        derive ("Tiny", "FX", "Classic Robot", { { shift, 1.0f }, { car_oct, 1 } });
        derive ("Level Shift", "FX", "Classic Robot", {}, { { Dst::ShiftCv, Src::ModLevel, cableColours[3] } });
        derive ("Wobble Voice", "FX", "Classic Robot", { { lfo_sync, 1 }, { lfo_div, 5 }, { lfo_shift, 0.5f } });
        derive ("Stutter Voice", "FX", "Classic Robot", { { lfo_sync, 1 }, { lfo_div, 6 }, { lfo_wave, 1 }, { volume, -14.0f } },
                lfoTo ({ Dst::Vca1, Dst::Vca2, Dst::Vca3, Dst::Vca4, Dst::Vca5, Dst::Vca6, Dst::Vca7, Dst::Vca8, Dst::Vca9, Dst::Vca10 },
                       cableColours[4]));
        derive ("Low Only", "FX", "Classic Robot", { { band (5), 0.0f }, { band (6), 0.0f }, { band (7), 0.0f },
                { band (8), 0.0f }, { band (9), 0.0f }, { volume, 0.0f } });
        derive ("Spectral Smear", "FX", "Choir Pad", { { env_release, 1.2f }, { env_attack, 0.03f } });
        derive ("Swap Choir", "FX", "Band Swap", { { bands, 2 }, { car_wave, 2 }, { car_detune, 18.0f }, { spread, 0.9f } });
        derive ("Half Swap", "FX", "Classic Robot", { { bands, 0 }, { volume, -8.0f } }, {
                { Dst::Vca1, Src::Env6, cableColours[5] }, { Dst::Vca2, Src::Env7, cableColours[5] },
                { Dst::Vca3, Src::Env8, cableColours[5] }, { Dst::Vca4, Src::Env9, cableColours[5] },
                { Dst::Vca5, Src::Env10, cableColours[5] } });

        // ---- Techno (+10): hypnotisch, 137-144 BPM, Low-End bleibt sauber
        derive ("Hypno Chant", "Techno", "Hypno Voice", { { car_mono, 0 }, { car_wave, 0 }, { spread, 0.7f } });
        derive ("Dark Mantra", "Techno", "Hypno Voice", { { band (6), 0.4f }, { band (7), 0.25f }, { band (8), 0.15f },
                { band (9), 0.1f }, { resonance, 3.0f } });
        derive ("Talk Bass", "Techno", "Hypno Voice", { { car_oct, -2 }, { bands, 0 }, { drive, 0.5f }, { lfo_shift, 0.0f } });
        derive ("Tunnel Voice", "Techno", "Hypno Voice", { { shift, -0.5f }, { lfo_div, 4 }, { lfo_shift, 0.3f } });
        derive ("Peak Time Robot", "Techno", "Hypno Voice", { { drive, 0.6f }, { car_wave, 2 }, { volume, -6.0f } });
        derive ("Sixteenth Gate", "Techno", "Hypno Voice", { { lfo_div, 6 }, { lfo_wave, 1 }, { lfo_shift, 0.0f } },
                lfoTo ({ Dst::Vca3, Dst::Vca4, Dst::Vca5, Dst::Vca6, Dst::Vca7 }, cableColours[0]));
        derive ("Warehouse Choir", "Techno", "Choir Pad", { { car_oct, -1 }, { resonance, 2.2f }, { drive, 0.25f },
                { lfo_sync, 1 }, { lfo_div, 2 }, { lfo_shift, 0.15f } });
        derive ("Acidfree Bark", "Techno", "Hypno Voice", { { env_release, 0.03f }, { resonance, 3.5f }, { volume, -6.0f } });
        derive ("Drum Hypnosis", "Techno", "Drum Chord", { { drone_note, 41 }, { resonance, 2.8f }, { lfo_sync, 1 },
                { lfo_div, 5 }, { lfo_shift, 0.2f } });
        derive ("Frozen Floor", "Techno", "Choir Pad", { { env_release, 2.0f }, { car_oct, -1 }, { resonance, 2.5f },
                { car_attack, 0.8f } });

        return p;
    }();
    return presets;
}

void applyToParameters (const FactoryPreset& preset, juce::AudioProcessorValueTreeState& apvts)
{
    for (auto* param : apvts.processor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            ranged->setValueNotifyingHost (ranged->getDefaultValue());
    for (const auto& [id, value] : preset.values)
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
}
} // namespace swpresets
