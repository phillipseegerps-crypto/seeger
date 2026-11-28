#include "Presets.h"

namespace sgpresets
{
using namespace pid;
using sg::Dst;
using sg::Src;

const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> presets = []
    {
        std::vector<FactoryPreset> p;

        p.push_back ({ "Init", "Init", {}, {}, {}, {} });

        // ------------------------------------------------------------------ Sub-Bass
        p.push_back ({ "Sub Foundation", "Sub-Bass",
            { { osc1_wave, 0 }, { osc1_oct, 1 }, { mix_osc1, 0.9f },
              { osc2_wave, 1 }, { osc2_oct, 1 }, { mix_osc2, 0.08f },
              { vcf_cutoff, 220.0f }, { vcf_res, 0.0f }, { vcf_keytrack, 1.0f }, { vcf_env, 0.1f },
              { env_attack, 0.001f }, { env_decay, 0.4f }, { env_sustain, 0.9f }, { env_release, 0.08f },
              { drive, 0.2f }, { volume, -4.0f } }, {}, {}, {} });

        p.push_back ({ "Pressure Sub", "Sub-Bass",
            { { osc1_wave, 1 }, { osc1_oct, 1 }, { mix_osc1, 0.7f },
              { osc2_wave, 3 }, { osc2_oct, 0 }, { osc2_pw, 0.35f }, { mix_osc2, 0.6f },
              { vcf_cutoff, 160.0f }, { vcf_res, 0.25f }, { vcf_keytrack, 0.6f }, { vcf_env, 0.45f },
              { env_attack, 0.001f }, { env_decay, 0.25f }, { env_sustain, 0.3f }, { env_release, 0.1f },
              { drive, 0.45f }, { volume, -6.0f } }, {}, {}, {} });

        // ------------------------------------------------------------------ Rumble
        p.push_back ({ "Rumble Chamber", "Rumble",
            { { osc1_wave, 1 }, { osc1_oct, 1 }, { mix_osc1, 0.7f }, { mix_noise, 0.1f },
              { vcf_cutoff, 140.0f }, { vcf_res, 0.55f }, { vcf_env, 0.5f }, { vcf_keytrack, 0.3f },
              { env_attack, 0.001f }, { env_decay, 0.9f }, { env_sustain, 0.0f }, { env_release, 0.6f },
              { lfo_wave, 0 }, { lfo_sync, 1 }, { lfo_div, 4 }, { vcf_lfo, 0.15f },
              { hpf_cutoff, 25.0f }, { drive, 0.6f },
              { rev_mix, 0.45f }, { rev_decay, 0.8f }, { rev_tone, 0.25f }, { volume, -8.0f } }, {}, {}, {} });

        p.push_back ({ "Rumble Wash", "Rumble",
            { { osc1_wave, 0 }, { osc1_oct, 1 }, { mix_osc1, 0.8f },
              { osc2_wave, 1 }, { osc2_oct, 1 }, { osc2_fine, -8.0f }, { mix_osc2, 0.5f },
              { vcf_cutoff, 95.0f }, { vcf_res, 0.7f }, { vcf_env, 0.35f }, { vcf_keytrack, 0.3f },
              { env_attack, 0.002f }, { env_decay, 1.2f }, { env_sustain, 0.05f }, { env_release, 0.9f },
              { drive, 0.75f }, { rev_mix, 0.6f }, { rev_decay, 0.9f }, { rev_tone, 0.15f },
              { hpf_cutoff, 20.0f }, { volume, -9.0f } }, {}, {}, {} });

        // ------------------------------------------------------------------ Sequenzen
        p.push_back ({ "Hypno 140", "Sequenz",
            { { arp_mode, 5 }, { arp_rate, 2 }, { arp_gate, 0.45f }, { seq_length, 16 },
              { osc1_wave, 3 }, { osc1_oct, 1 }, { osc1_pw, 0.4f }, { mix_osc1, 0.75f },
              { osc2_wave, 1 }, { osc2_oct, 1 }, { osc2_fine, 7.0f }, { mix_osc2, 0.4f },
              { vcf_cutoff, 380.0f }, { vcf_res, 0.45f }, { vcf_env, 0.55f }, { vcf_keytrack, 0.4f },
              { env_attack, 0.001f }, { env_decay, 0.14f }, { env_sustain, 0.0f }, { env_release, 0.08f },
              { lfo_wave, 0 }, { lfo_sync, 1 }, { lfo_div, 1 }, { vcf_lfo, 0.35f },
              { drive, 0.35f }, { rev_mix, 0.12f }, { rev_decay, 0.4f } },
            { 0, 0, 12, 0, 0, 0, 0, 7, 0, 0, 12, 0, 0, 3, 0, 0 },
            { true, true, true, false, true, true, true, true, true, false, true, true, true, true, false, true }, {} });

        p.push_back ({ "Tunnel Run", "Sequenz",
            { { arp_mode, 5 }, { arp_rate, 2 }, { arp_gate, 0.6f }, { seq_length, 12 },
              { osc_sync, 1 }, { osc1_wave, 1 }, { osc1_oct, 2 }, { mix_osc1, 0.8f },
              { osc2_wave, 1 }, { osc2_oct, 1 }, { mix_osc2, 0.0f }, { mod_pitch, 0.35f },
              { vcf_cutoff, 900.0f }, { vcf_res, 0.3f }, { vcf_env, 0.3f },
              { env_attack, 0.001f }, { env_decay, 0.2f }, { env_sustain, 0.1f }, { env_release, 0.1f },
              { drive, 0.3f }, { rev_mix, 0.18f } },
            { 0, 0, 0, 12, 0, 0, 10, 0, 0, 0, 7, 0 }, {},
            { { Dst::Osc1Pitch, Src::Env, cableColours[0] } } });

        p.push_back ({ "Rolling Sub", "Sequenz",
            { { arp_mode, 5 }, { arp_rate, 2 }, { arp_gate, 0.5f }, { seq_length, 16 },
              { osc1_wave, 0 }, { osc1_oct, 1 }, { mix_osc1, 0.9f },
              { osc2_wave, 3 }, { osc2_oct, 0 }, { mix_osc2, 0.25f },
              { vcf_cutoff, 260.0f }, { vcf_res, 0.2f }, { vcf_env, 0.4f }, { vcf_keytrack, 0.5f },
              { env_attack, 0.001f }, { env_decay, 0.12f }, { env_sustain, 0.05f }, { env_release, 0.05f },
              { drive, 0.25f } },
            { 0, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
            { false, true, true, true, false, true, true, true, false, true, true, true, false, true, true, true }, {} });

        // ------------------------------------------------------------------ Perkussion
        p.push_back ({ "Deep Kick", "Perkussion",
            { { osc1_wave, 0 }, { osc1_oct, 1 }, { mix_osc1, 1.0f }, { mod_pitch, 0.85f },
              { vcf_cutoff, 600.0f }, { vcf_res, 0.0f }, { vcf_env, 0.0f }, { vcf_keytrack, 0.0f },
              { env_attack, 0.0005f }, { env_decay, 0.18f }, { env_sustain, 0.0f }, { env_release, 0.12f },
              { drive, 0.5f }, { volume, -4.0f } }, {}, {},
            { { Dst::Osc1Pitch, Src::Env, cableColours[4] } } });

        p.push_back ({ "Metal Tick", "Perkussion",
            { { osc_sync, 1 }, { osc1_wave, 1 }, { osc1_oct, 3 }, { mix_osc1, 0.7f },
              { osc2_wave, 3 }, { osc2_oct, 2 }, { osc2_semi, 7 }, { mix_osc2, 0.0f }, { mix_noise, 0.3f },
              { mod_pitch, 0.6f }, { hpf_cutoff, 700.0f },
              { vcf_cutoff, 6000.0f }, { vcf_res, 0.35f }, { vcf_env, 0.3f },
              { env_attack, 0.0005f }, { env_decay, 0.06f }, { env_sustain, 0.0f }, { env_release, 0.05f },
              { rev_mix, 0.2f } }, {}, {},
            { { Dst::Osc1Pitch, Src::Env, cableColours[1] } } });

        p.push_back ({ "Noise Hat Seq", "Perkussion",
            { { arp_mode, 5 }, { arp_rate, 2 }, { arp_gate, 0.3f }, { seq_length, 16 },
              { mix_osc1, 0.0f }, { mix_noise, 1.0f }, { hpf_cutoff, 2000.0f },
              { vcf_cutoff, 9000.0f }, { vcf_res, 0.2f }, { vcf_env, 0.0f }, { vcf_keytrack, 0.0f },
              { env_attack, 0.0005f }, { env_decay, 0.035f }, { env_sustain, 0.0f }, { env_release, 0.03f },
              { rev_mix, 0.1f }, { volume, -10.0f } },
            {}, { false, false, true, false, false, false, true, false, false, false, true, false, false, false, true, true }, {} });

        return p;
    }();
    return presets;
}

void applyToParameters (const FactoryPreset& preset, juce::AudioProcessorValueTreeState& apvts)
{
    auto set = [&apvts] (const juce::String& id, float plain)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (plain));
    };

    for (auto* param : apvts.processor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            ranged->setValueNotifyingHost (ranged->getDefaultValue());

    for (const auto& [id, value] : preset.values)
        set (id, value);
    for (size_t i = 0; i < preset.seqSteps.size() && i < (size_t) numSteps; ++i)
        set (seqStep ((int) i), float (preset.seqSteps[i]));
    for (size_t i = 0; i < preset.seqGates.size() && i < (size_t) numSteps; ++i)
        set (seqGate ((int) i), preset.seqGates[i] ? 1.0f : 0.0f);
}
} // namespace sgpresets
