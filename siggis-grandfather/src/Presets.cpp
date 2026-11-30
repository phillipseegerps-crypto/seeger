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
              { rev_mix, 0.1f }, { volume, -4.0f } },
            {}, { false, false, true, false, false, false, true, false, false, false, true, false, false, false, true, true }, {} });

        // ================================================================== Abgeleitete Presets (Archetyp + Overrides)
        using V = std::vector<std::pair<const char*, float>>;
        auto find = [&p] (const char* n) -> const FactoryPreset&
        {
            for (const auto& x : p) if (x.name == n) return x;
            return p.front();
        };
        auto derive = [&p, &find] (const char* name, const char* cat, const char* base, V over,
                                    std::vector<int> steps = {}, std::vector<bool> gates = {}, std::vector<Cable> cables = {})
        {
            FactoryPreset out = find (base);
            out.name = name;
            out.category = cat;
            for (const auto& [id, v] : over)
            {
                bool replaced = false;
                for (auto& [oid, ov] : out.values)
                    if (juce::String (oid) == id) { ov = v; replaced = true; }
                if (! replaced) out.values.push_back ({ id, v });
            }
            if (! steps.empty()) out.seqSteps = steps;
            if (! gates.empty()) out.seqGates = gates;
            if (! cables.empty()) out.cables = cables;
            p.push_back (out);
        };
        const std::vector<int> pA { 0, 0, 12, 0, 0, 0, 0, 7, 0, 0, 12, 0, 0, 3, 0, 0 };
        const std::vector<int> pB { 0, 0, 0, 12, 0, 0, 10, 0, 0, 0, 7, 0, 0, 0, 5, 0 };
        const std::vector<int> pC { 0, 12, 0, 0, 0, 12, 0, 3, 0, 12, 0, 0, 0, 12, 7, 0 };
        const std::vector<int> pD { 0, 0, 0, 0, -12, 0, 0, 0, 0, 0, 0, 0, -12, 0, 3, 0 };
        const std::vector<int> pE { 0, 3, 7, 10, 12, 10, 7, 3, 0, 3, 7, 10, 12, 15, 12, 10 };
        const std::vector<int> pF { 0, 0, 1, 0, 0, 0, -2, 0, 0, 0, 1, 0, 0, 5, 0, -2 };
        const std::vector<bool> gOff  { false, true, true, true, false, true, true, true, false, true, true, true, false, true, true, true };
        const std::vector<bool> gHalf { true, false, true, false, true, false, true, true, true, false, true, false, true, true, false, true };
        const std::vector<bool> gDrive { true, true, false, true, true, false, true, true, true, true, false, true, true, false, true, false };
        const std::vector<bool> gHat  { false, false, true, false, false, false, true, false, false, false, true, false, false, false, true, true };
        const std::vector<bool> gRide { false, true, false, true, false, true, false, true, false, true, false, true, false, true, true, true };
        const std::vector<bool> gKick { true, false, false, false, true, false, false, false, true, false, false, false, true, false, false, true };

        // ---- Sub-Bass (+18)
        derive ("Sine Floor", "Sub-Bass", "Sub Foundation", { { mix_osc2, 0.0f }, { vcf_cutoff, 120.0f }, { drive, 0.05f } });
        derive ("Warm Sub", "Sub-Bass", "Sub Foundation", { { vcf_cutoff, 320.0f }, { drive, 0.35f }, { osc2_wave, 3 }, { mix_osc2, 0.15f } });
        derive ("Detuned Sub", "Sub-Bass", "Sub Foundation", { { osc2_wave, 0 }, { osc2_fine, 9.0f }, { mix_osc2, 0.6f } });
        derive ("Octave Sub", "Sub-Bass", "Sub Foundation", { { osc2_oct, 0 }, { osc2_wave, 0 }, { mix_osc2, 0.5f } });
        derive ("Click Sub", "Sub-Bass", "Sub Foundation", { { vcf_env, 0.45f }, { env_decay, 0.08f }, { env_sustain, 0.85f } });
        derive ("Pluck Sub", "Sub-Bass", "Pressure Sub", { { env_sustain, 0.0f }, { env_decay, 0.22f }, { env_release, 0.15f } });
        derive ("Square Pressure", "Sub-Bass", "Pressure Sub", { { osc1_wave, 3 }, { osc1_pw, 0.5f }, { vcf_cutoff, 180.0f } });
        derive ("Narrow Pulse Sub", "Sub-Bass", "Pressure Sub", { { osc2_pw, 0.12f }, { mix_osc2, 0.45f }, { vcf_cutoff, 220.0f } });
        derive ("Growl Sub", "Sub-Bass", "Pressure Sub", { { drive, 0.8f }, { vcf_res, 0.4f }, { vcf_cutoff, 140.0f } });
        derive ("Glide Sub", "Sub-Bass", "Sub Foundation", { { glide, 0.09f }, { env_retrig, 0 } });
        derive ("Long Glide Sub", "Sub-Bass", "Sub Foundation", { { glide, 0.25f }, { env_retrig, 0 }, { drive, 0.3f } });
        derive ("Wobble Sub", "Sub-Bass", "Pressure Sub", { { lfo_sync, 1 }, { lfo_div, 5 }, { vcf_lfo, 0.3f } });
        derive ("Slow Wobble Sub", "Sub-Bass", "Pressure Sub", { { lfo_sync, 1 }, { lfo_div, 3 }, { vcf_lfo, 0.35f }, { lfo_wave, 0 } });
        derive ("Vibrato Sub", "Sub-Bass", "Sub Foundation", { { mod_pitch, 0.12f }, { lfo_rate, 5.5f } });
        derive ("Res Sub", "Sub-Bass", "Sub Foundation", { { vcf_res, 0.75f }, { vcf_cutoff, 90.0f }, { vcf_keytrack, 1.0f } });
        derive ("Saw Sub", "Sub-Bass", "Pressure Sub", { { osc2_wave, 1 }, { mix_osc2, 0.3f }, { vcf_cutoff, 260.0f }, { vcf_env, 0.3f } });
        derive ("Mono Weight", "Sub-Bass", "Sub Foundation", { { volume, -2.0f }, { drive, 0.45f }, { hpf_cutoff, 22.0f } });
        derive ("Thump Sub", "Sub-Bass", "Sub Foundation", { { mod_pitch, 0.4f }, { env_decay, 0.25f }, { env_sustain, 0.6f } }, {}, {},
                { { Dst::Osc1Pitch, Src::Env, cableColours[4] } });

        // ---- Rumble (+13)
        derive ("Rumble Deep", "Rumble", "Rumble Chamber", { { vcf_cutoff, 100.0f }, { rev_decay, 0.95f } });
        derive ("Rumble Dark", "Rumble", "Rumble Chamber", { { rev_tone, 0.05f }, { drive, 0.8f } });
        derive ("Rumble Pump", "Rumble", "Rumble Chamber", { { lfo_div, 5 }, { vcf_lfo, 0.3f }, { lfo_wave, 2 } });
        derive ("Rumble Tail", "Rumble", "Rumble Wash", { { rev_mix, 0.75f }, { rev_decay, 1.0f } });
        derive ("Rumble Grit", "Rumble", "Rumble Wash", { { mix_noise, 0.25f }, { drive, 0.9f } });
        derive ("Rumble Short", "Rumble", "Rumble Chamber", { { env_decay, 0.45f }, { rev_decay, 0.55f } });
        derive ("Rumble Sweep", "Rumble", "Rumble Wash", { { vcf_env, 0.6f }, { env_decay, 0.8f } });
        derive ("Rumble Offbeat", "Rumble", "Rumble Chamber", { { arp_mode, 5 }, { arp_rate, 1 }, { arp_gate, 0.4f } },
                std::vector<int> (16, 0), gRide);
        derive ("Rumble Roll", "Rumble", "Rumble Chamber", { { arp_mode, 5 }, { arp_rate, 2 }, { arp_gate, 0.6f } },
                std::vector<int> (16, 0), gOff);
        derive ("Rumble Haze", "Rumble", "Rumble Wash", { { mix_noise, 0.15f }, { rev_tone, 0.4f }, { vcf_res, 0.5f } });
        derive ("Rumble Sub Res", "Rumble", "Rumble Chamber", { { vcf_res, 0.8f }, { vcf_cutoff, 80.0f } });
        derive ("Rumble Knock", "Rumble", "Rumble Chamber", { { mod_pitch, 0.5f }, { env_decay, 0.3f } }, {}, {},
                { { Dst::Osc1Pitch, Src::Env, cableColours[1] } });
        derive ("Rumble Mist", "Rumble", "Rumble Wash", { { hpf_cutoff, 40.0f }, { rev_mix, 0.7f }, { rev_tone, 0.3f } });

        // ---- Sequenz (+22)
        derive ("Hypno 138", "Sequenz", "Hypno 140", { { seq_length, 16 } }, pB);
        derive ("Hypno Swing", "Sequenz", "Hypno 140", { { seq_swing, 0.35f } }, pA, gHalf);
        derive ("Hypno Dark", "Sequenz", "Hypno 140", { { vcf_cutoff, 220.0f }, { vcf_res, 0.6f } }, pF);
        derive ("Hypno Acidfree", "Sequenz", "Hypno 140", { { vcf_res, 0.25f }, { vcf_env, 0.35f } }, pC, gDrive);
        derive ("Hypno 12", "Sequenz", "Hypno 140", { { seq_length, 12 } }, pA);
        derive ("Hypno 7", "Sequenz", "Hypno 140", { { seq_length, 7 } }, pB);
        derive ("Hypno Drift", "Sequenz", "Hypno 140", { { lfo_div, 0 }, { vcf_lfo, 0.5f } }, pF, gHalf);
        derive ("Tunnel Deep", "Sequenz", "Tunnel Run", { { osc1_oct, 1 }, { vcf_cutoff, 600.0f } }, pD);
        derive ("Tunnel Sync", "Sequenz", "Tunnel Run", { { mod_pitch, 0.5f }, { vcf_res, 0.4f } }, pB);
        derive ("Tunnel Wide", "Sequenz", "Tunnel Run", { { rev_mix, 0.3f }, { rev_decay, 0.7f } }, pC);
        derive ("Rolling Dark", "Sequenz", "Rolling Sub", { { vcf_cutoff, 180.0f } }, pD, gOff);
        derive ("Rolling Swing", "Sequenz", "Rolling Sub", { { seq_swing, 0.3f } }, {}, gOff);
        derive ("Rolling Octaves", "Sequenz", "Rolling Sub", {}, pC, gOff);
        derive ("Rolling Drive", "Sequenz", "Rolling Sub", { { drive, 0.7f }, { vcf_res, 0.35f } }, pF, gOff);
        derive ("Gallop", "Sequenz", "Rolling Sub", { { arp_gate, 0.35f } }, std::vector<int> (16, 0), gDrive);
        derive ("Arp Up Bass", "Sequenz", "Hypno 140", { { arp_mode, 1 }, { arp_oct, 2 } });
        derive ("Arp Down Bass", "Sequenz", "Hypno 140", { { arp_mode, 2 }, { arp_oct, 2 } });
        derive ("Arp UpDown", "Sequenz", "Hypno 140", { { arp_mode, 3 }, { arp_oct, 3 }, { arp_rate, 3 } });
        derive ("Arp Random", "Sequenz", "Hypno 140", { { arp_mode, 4 }, { arp_oct, 2 }, { rev_mix, 0.25f } });
        derive ("Minor Run", "Sequenz", "Hypno 140", { { vcf_cutoff, 500.0f } }, pE);
        derive ("Triplet Pulse", "Sequenz", "Hypno 140", { { arp_rate, 5 }, { seq_length, 12 } }, pA);
        derive ("Eighths Drone", "Sequenz", "Hypno 140", { { arp_rate, 1 }, { arp_gate, 0.9f }, { rev_mix, 0.3f } }, pF);

        // ---- Perkussion (+12)
        derive ("Hard Kick", "Perkussion", "Deep Kick", { { drive, 0.85f }, { env_decay, 0.14f } });
        derive ("Long Kick", "Perkussion", "Deep Kick", { { env_decay, 0.45f }, { mod_pitch, 0.75f } });
        derive ("Click Kick", "Perkussion", "Deep Kick", { { mix_noise, 0.2f }, { vcf_cutoff, 1500.0f } });
        derive ("Kick Seq", "Perkussion", "Deep Kick", { { arp_mode, 5 }, { arp_rate, 2 }, { arp_gate, 0.5f } },
                std::vector<int> (16, 0), gKick);
        derive ("Tom Low", "Perkussion", "Deep Kick", { { osc1_oct, 2 }, { mod_pitch, 0.55f }, { env_decay, 0.25f } });
        derive ("Rim", "Perkussion", "Metal Tick", { { env_decay, 0.03f }, { hpf_cutoff, 1200.0f } });
        derive ("Metal Seq", "Perkussion", "Metal Tick", { { arp_mode, 5 }, { arp_rate, 2 } }, pC, gHat);
        derive ("Clank", "Perkussion", "Metal Tick", { { osc2_semi, 5 }, { vcf_res, 0.6f }, { rev_mix, 0.35f } });
        derive ("Open Hat Seq", "Perkussion", "Noise Hat Seq", { { env_decay, 0.12f }, { env_release, 0.1f } });
        derive ("Shaker Seq", "Perkussion", "Noise Hat Seq", { { hpf_cutoff, 2000.0f }, { seq_swing, 0.3f } }, {}, gRide);
        derive ("Noise Snare", "Perkussion", "Noise Hat Seq", { { arp_mode, 0 }, { hpf_cutoff, 400.0f }, { vcf_cutoff, 5000.0f },
                { env_decay, 0.16f }, { mix_osc1, 0.4f }, { osc1_wave, 0 }, { osc1_oct, 3 } });
        derive ("Zap", "Perkussion", "Deep Kick", { { osc1_oct, 4 }, { mod_pitch, 1.0f }, { env_decay, 0.07f } });

        // ---- Drone (+12): VCA offen, langsame Modulation
        V drone { { vca_env, 0.0f }, { arp_mode, 0 }, { lfo_sync, 0 }, { lfo_rate, 0.07f }, { vcf_lfo, 0.3f }, { rev_mix, 0.4f },
                  { rev_decay, 0.85f } };
        auto droneWith = [&drone] (V extra) { V v = drone; v.insert (v.end(), extra.begin(), extra.end()); return v; };
        derive ("Drone Root", "Drone", "Rumble Wash", droneWith ({ { vcf_cutoff, 160.0f } }));
        derive ("Drone Fifth", "Drone", "Rumble Wash", droneWith ({ { osc2_semi, 7 }, { osc2_fine, 0.0f } }));
        derive ("Drone Beat", "Drone", "Rumble Wash", droneWith ({ { osc2_fine, 3.0f }, { mix_osc2, 0.8f } }));
        derive ("Drone Res", "Drone", "Rumble Wash", droneWith ({ { vcf_res, 0.9f }, { vcf_lfo, 0.5f } }));
        derive ("Drone Noise", "Drone", "Rumble Wash", droneWith ({ { mix_noise, 0.4f }, { vcf_cutoff, 400.0f } }));
        derive ("Drone S&H", "Drone", "Rumble Wash", droneWith ({ { lfo_wave, 4 }, { lfo_rate, 0.8f }, { vcf_lfo, 0.4f } }));
        derive ("Drone Sync", "Drone", "Rumble Wash", droneWith ({ { osc_sync, 1 }, { osc1_oct, 2 }, { mod_pitch, 0.3f } }));
        derive ("Drone Pulse", "Drone", "Rumble Wash", droneWith ({ { osc1_wave, 3 } }), {}, {},
                { { Dst::Osc1Pw, Src::Lfo, cableColours[2] } });
        derive ("Drone Tremolo", "Drone", "Rumble Wash", droneWith ({ { vca_env, 1.0f }, { lfo_rate, 4.0f }, { lfo_wave, 1 } }), {}, {},
                { { Dst::VcaCv, Src::Lfo, cableColours[3] } });
        derive ("Drone Deep", "Drone", "Rumble Wash", droneWith ({ { osc1_oct, 0 }, { vcf_cutoff, 70.0f } }));
        derive ("Drone Air", "Drone", "Rumble Wash", droneWith ({ { hpf_cutoff, 300.0f }, { vcf_cutoff, 2500.0f }, { rev_tone, 0.7f } }));
        derive ("Drone FM", "Drone", "Rumble Wash", droneWith ({ { vcf_env, 0.15f } }), {}, {},
                { { Dst::VcfMod1, Src::Osc2, cableColours[0] } });

        // ---- FX (+12): Patchbay-lastige Klaenge
        derive ("Filter FM", "FX", "Hypno 140", { { arp_mode, 0 }, { vcf_env, 0.25f } }, {}, {},
                { { Dst::VcfMod1, Src::Osc2, cableColours[0] } });
        derive ("Pitch FM", "FX", "Pressure Sub", { { mod_pitch, 0.3f }, { osc2_oct, 3 } }, {}, {},
                { { Dst::Osc1Pitch, Src::Osc2, cableColours[3] } });
        derive ("Noise Res", "FX", "Rumble Wash", { { vcf_res, 0.85f } }, {}, {},
                { { Dst::VcfRes, Src::Noise, cableColours[1] } });
        derive ("Random Cutoff", "FX", "Hypno 140", { { lfo_wave, 4 }, { lfo_div, 6 }, { vcf_lfo, 0.6f } });
        derive ("Velocity Bite", "FX", "Pressure Sub", { { vcf_env, 0.0f } }, {}, {},
                { { Dst::VcfMod1, Src::Vel, cableColours[4] } });
        derive ("Keytrack Res", "FX", "Sub Foundation", { { vcf_res, 0.7f } }, {}, {},
                { { Dst::VcfRes, Src::Kb, cableColours[2] } });
        derive ("Gate Wah", "FX", "Hypno 140", { { vcf_lfo, 0.7f } }, {}, {},
                { { Dst::VcfMod2, Src::Gate, cableColours[5] } });
        derive ("Inverse Env", "FX", "Pressure Sub", { { util_atten, -1.0f }, { mod_pitch, 0.4f } }, {}, {},
                { { Dst::AttIn, Src::Env, cableColours[0] }, { Dst::Osc1Pitch, Src::AttOut, cableColours[0] } });
        derive ("LFO Chase", "FX", "Hypno 140", { { lfo_wave, 2 } }, {}, {},
                { { Dst::LfoRate, Src::Env, cableColours[3] } });
        derive ("Ring Ish", "FX", "Pressure Sub", { { osc2_semi, 7 }, { osc2_oct, 3 } }, {}, {},
                { { Dst::VcaCv, Src::Osc2, cableColours[1] } });
        derive ("Mult Sweep", "FX", "Hypno 140", { { vcf_lfo, 0.5f }, { mod_pitch, 0.15f } }, {}, {},
                { { Dst::MultIn, Src::Lfo, cableColours[2] }, { Dst::VcfMod2, Src::Mult1, cableColours[2] },
                  { Dst::Osc2Pitch, Src::Mult2, cableColours[2] } });
        derive ("Self Osc Ping", "FX", "Deep Kick", { { vcf_res, 1.0f }, { vcf_cutoff, 900.0f }, { mix_osc1, 0.0f }, { vcf_env, 0.4f } }, {}, {},
                { { Dst::VcfIn, Src::Gate, cableColours[4] } });

        // ================================================================== Neue Kategorien (Lead, Atmo, Pluck, Stab)
        // Eigene Archetypen, damit sich die Kategorien klanglich deutlich unterscheiden.
        p.push_back ({ "Lead Mono", "Lead",
            { { osc1_wave, 1 }, { osc1_oct, 3 }, { mix_osc1, 0.75f },
              { osc2_wave, 1 }, { osc2_oct, 3 }, { osc2_fine, 6.0f }, { mix_osc2, 0.55f },
              { vcf_cutoff, 1800.0f }, { vcf_res, 0.3f }, { vcf_env, 0.35f }, { vcf_keytrack, 0.7f },
              { env_attack, 0.004f }, { env_decay, 0.5f }, { env_sustain, 0.7f }, { env_release, 0.25f },
              { glide, 0.06f }, { env_retrig, 0 }, { lfo_rate, 5.2f }, { mod_pitch, 0.06f },
              { drive, 0.3f }, { rev_mix, 0.22f }, { rev_decay, 0.55f }, { volume, -10.0f } }, {}, {}, {} });

        p.push_back ({ "Lead Square", "Lead",
            { { osc1_wave, 3 }, { osc1_oct, 3 }, { osc1_pw, 0.5f }, { mix_osc1, 0.8f },
              { osc2_wave, 3 }, { osc2_oct, 2 }, { osc2_pw, 0.3f }, { mix_osc2, 0.35f },
              { vcf_cutoff, 2400.0f }, { vcf_res, 0.15f }, { vcf_env, 0.2f }, { vcf_keytrack, 0.8f },
              { env_attack, 0.002f }, { env_decay, 0.3f }, { env_sustain, 0.8f }, { env_release, 0.18f },
              { drive, 0.2f }, { rev_mix, 0.18f }, { volume, -11.0f } }, {}, {},
            { { Dst::Osc1Pw, Src::Lfo, cableColours[2] } } });

        p.push_back ({ "Atmo Veil", "Atmo",
            { { vca_env, 1.0f }, { osc1_wave, 1 }, { osc1_oct, 2 }, { mix_osc1, 0.6f },
              { osc2_wave, 1 }, { osc2_oct, 2 }, { osc2_fine, -11.0f }, { mix_osc2, 0.6f }, { mix_noise, 0.05f },
              { vcf_cutoff, 700.0f }, { vcf_res, 0.35f }, { vcf_env, 0.25f }, { vcf_keytrack, 0.5f },
              { env_attack, 1.6f }, { env_decay, 2.5f }, { env_sustain, 0.8f }, { env_release, 3.5f },
              { lfo_wave, 0 }, { lfo_rate, 0.12f }, { vcf_lfo, 0.25f },
              { drive, 0.15f }, { rev_mix, 0.65f }, { rev_decay, 0.9f }, { rev_tone, 0.45f },
              { hpf_cutoff, 60.0f }, { volume, -8.0f } }, {}, {}, {} });

        p.push_back ({ "Pluck Wood", "Pluck",
            { { osc1_wave, 0 }, { osc1_oct, 2 }, { mix_osc1, 0.8f },
              { osc2_wave, 3 }, { osc2_oct, 3 }, { osc2_pw, 0.25f }, { mix_osc2, 0.3f },
              { vcf_cutoff, 450.0f }, { vcf_res, 0.35f }, { vcf_env, 0.6f }, { vcf_keytrack, 0.9f },
              { env_attack, 0.0005f }, { env_decay, 0.28f }, { env_sustain, 0.0f }, { env_release, 0.25f },
              { drive, 0.2f }, { rev_mix, 0.25f }, { rev_decay, 0.5f }, { volume, -6.0f } }, {}, {}, {} });

        p.push_back ({ "Stab Minor", "Stab",
            { { osc1_wave, 1 }, { osc1_oct, 2 }, { mix_osc1, 0.7f },
              { osc2_wave, 1 }, { osc2_oct, 2 }, { osc2_semi, 3 }, { mix_osc2, 0.7f },
              { vcf_cutoff, 900.0f }, { vcf_res, 0.3f }, { vcf_env, 0.45f }, { vcf_keytrack, 0.6f },
              { env_attack, 0.001f }, { env_decay, 0.22f }, { env_sustain, 0.0f }, { env_release, 0.35f },
              { drive, 0.25f }, { rev_mix, 0.45f }, { rev_decay, 0.75f }, { rev_tone, 0.35f },
              { hpf_cutoff, 120.0f }, { volume, -5.0f } }, {}, {}, {} });

        // ---- Lead (+13)
        derive ("Lead Glide", "Lead", "Lead Mono", { { glide, 0.22f } });
        derive ("Lead Sync Scream", "Lead", "Lead Mono", { { osc_sync, 1 }, { osc1_oct, 4 }, { mod_pitch, 0.35f }, { mix_osc2, 0.0f } }, {}, {},
                { { Dst::Osc1Pitch, Src::Env, cableColours[3] } });
        derive ("Lead Hollow", "Lead", "Lead Square", { { osc1_pw, 0.18f }, { vcf_cutoff, 1500.0f }, { vcf_res, 0.35f } });
        derive ("Lead Fifths", "Lead", "Lead Mono", { { osc2_semi, 7 }, { osc2_fine, 0.0f }, { mix_osc2, 0.5f } });
        derive ("Lead Dark", "Lead", "Lead Mono", { { osc1_oct, 2 }, { osc2_oct, 2 }, { vcf_cutoff, 700.0f }, { vcf_res, 0.45f } });
        derive ("Lead Whistle", "Lead", "Lead Square", { { osc1_wave, 0 }, { osc1_oct, 4 }, { mix_osc2, 0.0f }, { mod_pitch, 0.1f },
                { vcf_cutoff, 5000.0f }, { rev_mix, 0.35f } });
        derive ("Lead Saw Stack", "Lead", "Lead Mono", { { osc2_fine, 14.0f }, { mix_osc2, 0.75f }, { drive, 0.5f } });
        derive ("Lead Delay Space", "Lead", "Lead Mono", { { rev_mix, 0.5f }, { rev_decay, 0.85f }, { rev_tone, 0.6f } });
        derive ("Lead Resonant", "Lead", "Lead Mono", { { vcf_res, 0.7f }, { vcf_env, 0.5f }, { env_decay, 0.25f }, { env_sustain, 0.4f } });
        derive ("Lead Noise Breath", "Lead", "Lead Square", { { mix_noise, 0.2f }, { env_attack, 0.05f }, { vcf_cutoff, 1200.0f } });
        derive ("Lead Arp", "Lead", "Lead Mono", { { arp_mode, 1 }, { arp_oct, 2 }, { arp_rate, 2 }, { arp_gate, 0.55f } });
        derive ("Lead Wobble", "Lead", "Lead Square", { { lfo_sync, 1 }, { lfo_div, 5 }, { vcf_lfo, 0.4f } });
        derive ("Lead Gritty", "Lead", "Lead Mono", { { drive, 0.85f }, { vcf_cutoff, 1100.0f }, { volume, -3.0f } });

        // ---- Atmo (+14)
        derive ("Atmo Dust", "Atmo", "Atmo Veil", { { mix_noise, 0.35f }, { vcf_cutoff, 1400.0f }, { hpf_cutoff, 200.0f } });
        derive ("Atmo Deep Space", "Atmo", "Atmo Veil", { { osc1_oct, 1 }, { osc2_oct, 1 }, { vcf_cutoff, 300.0f }, { rev_decay, 1.0f } });
        derive ("Atmo Glass", "Atmo", "Atmo Veil", { { osc1_wave, 0 }, { osc2_wave, 0 }, { osc1_oct, 3 }, { osc2_oct, 3 }, { osc2_semi, 7 },
                { vcf_cutoff, 3500.0f }, { rev_tone, 0.75f } });
        derive ("Atmo Breathing", "Atmo", "Atmo Veil", { { lfo_rate, 0.3f }, { vcf_lfo, 0.5f }, { vcf_res, 0.5f } });
        derive ("Atmo Choir Ish", "Atmo", "Atmo Veil", { { osc1_wave, 3 }, { osc1_pw, 0.3f }, { vcf_cutoff, 900.0f }, { vcf_res, 0.55f }, { volume, -4.0f } }, {}, {},
                { { Dst::Osc1Pw, Src::Lfo, cableColours[2] } });
        derive ("Atmo Fifth Field", "Atmo", "Atmo Veil", { { osc2_semi, 7 }, { osc2_fine, 4.0f } });
        derive ("Atmo Minor Cloud", "Atmo", "Atmo Veil", { { osc2_semi, 3 }, { osc2_fine, 3.0f }, { rev_mix, 0.75f } });
        derive ("Atmo Wind", "Atmo", "Atmo Veil", { { mix_osc1, 0.0f }, { mix_osc2, 0.0f }, { mix_noise, 0.9f }, { vcf_res, 0.75f },
                { vcf_cutoff, 800.0f }, { lfo_wave, 4 }, { lfo_rate, 0.25f }, { vcf_lfo, 0.45f }, { volume, -2.0f } });
        derive ("Atmo Drift Tape", "Atmo", "Atmo Veil", { { mod_pitch, 0.08f }, { lfo_rate, 0.4f }, { drive, 0.4f } });
        derive ("Atmo Swell", "Atmo", "Atmo Veil", { { env_attack, 4.0f }, { vcf_env, 0.6f }, { env_decay, 4.0f } });
        derive ("Atmo Cold", "Atmo", "Atmo Veil", { { hpf_cutoff, 350.0f }, { vcf_cutoff, 2200.0f }, { rev_tone, 0.8f } });
        derive ("Atmo Pulse Pad", "Atmo", "Atmo Veil", { { lfo_sync, 1 }, { lfo_div, 5 }, { lfo_wave, 1 } }, {}, {},
                { { Dst::VcaCv, Src::Lfo, cableColours[3] } });
        derive ("Atmo Sub Bed", "Atmo", "Atmo Veil", { { osc1_oct, 1 }, { osc2_oct, 2 }, { osc1_wave, 0 }, { vcf_cutoff, 500.0f }, { volume, -4.0f } });
        derive ("Atmo Shimmer", "Atmo", "Atmo Veil", { { osc2_oct, 4 }, { mix_osc2, 0.35f }, { rev_mix, 0.8f }, { rev_tone, 0.9f } });

        // ---- Pluck (+14)
        derive ("Pluck Bell", "Pluck", "Pluck Wood", { { osc2_semi, 7 }, { osc2_oct, 4 }, { vcf_cutoff, 2000.0f }, { env_decay, 0.6f },
                { env_release, 0.6f }, { rev_mix, 0.4f } }, {}, {},
                { { Dst::Osc1Pitch, Src::Osc2, cableColours[1] } });
        derive ("Pluck Short", "Pluck", "Pluck Wood", { { env_decay, 0.12f }, { env_release, 0.1f } });
        derive ("Pluck Long", "Pluck", "Pluck Wood", { { env_decay, 0.8f }, { env_release, 0.7f }, { rev_mix, 0.35f } });
        derive ("Pluck Saw", "Pluck", "Pluck Wood", { { osc1_wave, 1 }, { vcf_cutoff, 600.0f }, { vcf_res, 0.4f } });
        derive ("Pluck Marimba", "Pluck", "Pluck Wood", { { mix_osc2, 0.0f }, { osc1_oct, 3 }, { vcf_cutoff, 1500.0f }, { vcf_res, 0.1f },
                { env_decay, 0.35f }, { mod_pitch, 0.08f } }, {}, {},
                { { Dst::Osc1Pitch, Src::Env, cableColours[4] } });
        derive ("Pluck Kalimba", "Pluck", "Pluck Wood", { { osc1_wave, 0 }, { osc2_wave, 0 }, { osc2_oct, 4 }, { mix_osc2, 0.25f },
                { vcf_cutoff, 3000.0f }, { env_decay, 0.5f }, { rev_mix, 0.3f } });
        derive ("Pluck Resonant", "Pluck", "Pluck Wood", { { vcf_res, 0.8f }, { vcf_cutoff, 300.0f }, { vcf_env, 0.7f } });
        derive ("Pluck Dub", "Pluck", "Pluck Wood", { { rev_mix, 0.6f }, { rev_decay, 0.85f }, { hpf_cutoff, 150.0f } });
        derive ("Pluck Seq", "Pluck", "Pluck Wood", { { arp_mode, 5 }, { arp_rate, 2 }, { arp_gate, 0.4f } }, pE, gHalf);
        derive ("Pluck Arp Up", "Pluck", "Pluck Wood", { { arp_mode, 1 }, { arp_oct, 3 }, { arp_rate, 2 }, { arp_gate, 0.3f } });
        derive ("Pluck Sync", "Pluck", "Pluck Wood", { { osc_sync, 1 }, { osc1_wave, 1 }, { osc1_oct, 3 }, { mod_pitch, 0.25f } }, {}, {},
                { { Dst::Osc1Pitch, Src::Env, cableColours[0] } });
        derive ("Pluck Velocity", "Pluck", "Pluck Wood", { { vcf_env, 0.2f } }, {}, {},
                { { Dst::VcfMod1, Src::Vel, cableColours[4] } });
        derive ("Pluck Noise Hit", "Pluck", "Pluck Wood", { { mix_noise, 0.3f }, { env_decay, 0.18f } });
        derive ("Pluck Low", "Pluck", "Pluck Wood", { { osc1_oct, 1 }, { osc2_oct, 2 }, { vcf_cutoff, 250.0f } });

        // ---- Stab (+14)
        derive ("Stab Fifth", "Stab", "Stab Minor", { { osc2_semi, 7 } });
        derive ("Stab Major", "Stab", "Stab Minor", { { osc2_semi, 4 } });
        derive ("Stab Fourth", "Stab", "Stab Minor", { { osc2_semi, 5 } });
        derive ("Stab Octave", "Stab", "Stab Minor", { { osc2_semi, 0 }, { osc2_oct, 3 } });
        derive ("Stab Minor 7", "Stab", "Stab Minor", { { osc2_semi, 10 } });
        derive ("Stab Dub Chord", "Stab", "Stab Minor", { { rev_mix, 0.65f }, { rev_decay, 0.9f }, { vcf_cutoff, 600.0f } });
        derive ("Stab Short", "Stab", "Stab Minor", { { env_decay, 0.1f }, { env_release, 0.12f } });
        derive ("Stab Filtered", "Stab", "Stab Minor", { { vcf_cutoff, 450.0f }, { vcf_res, 0.55f }, { vcf_env, 0.6f } });
        derive ("Stab Bright", "Stab", "Stab Minor", { { vcf_cutoff, 2500.0f }, { vcf_env, 0.3f }, { hpf_cutoff, 250.0f } });
        derive ("Stab Square Chord", "Stab", "Stab Minor", { { osc1_wave, 3 }, { osc2_wave, 3 }, { osc2_semi, 7 } });
        derive ("Stab Offbeat Seq", "Stab", "Stab Minor", { { arp_mode, 5 }, { arp_rate, 1 }, { arp_gate, 0.35f } },
                std::vector<int> (16, 0), gRide);
        derive ("Stab Chord Seq", "Stab", "Stab Minor", { { arp_mode, 5 }, { arp_rate, 2 }, { arp_gate, 0.3f }, { seq_length, 12 } },
                { 0, 0, 0, 5, 0, 0, 3, 0, 0, 7, 0, 0 }, gHalf);
        derive ("Stab Drive", "Stab", "Stab Minor", { { drive, 0.75f }, { volume, 1.0f } });
        derive ("Stab Wobble", "Stab", "Stab Minor", { { env_sustain, 0.5f }, { lfo_sync, 1 }, { lfo_div, 5 }, { vcf_lfo, 0.4f } });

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
