#pragma once

#include <array>
#include <atomic>

namespace sg
{
/** Ausgaenge der Patchbay (Modulationsquellen). */
enum class Src : int
{
    Osc1 = 0, Osc2, Noise, Lfo, Env, Kb, Vel, Gate, Mix, AttOut, Mult1, Mult2,
    Count
};

/** Eingaenge der Patchbay (Modulationsziele). Jeder Eingang nimmt genau ein Kabel. */
enum class Dst : int
{
    Osc1Pitch = 0, // normal: LFO, Betrag = mod_pitch
    Osc2Pitch,     // normal: LFO, Betrag = mod_pitch
    Osc1Pw,        // normal: -
    Osc2Pw,        // normal: -
    VcfIn,         // normal: MIX (Audio)
    VcfMod1,       // normal: ENV, Betrag = vcf_env (bipolar)
    VcfMod2,       // normal: LFO, Betrag = vcf_lfo
    VcfRes,        // normal: -
    VcaCv,         // normal: ENV, Betrag = vca_env
    LfoRate,       // normal: -
    AttIn,         // normal: -
    MultIn,        // normal: -
    Count
};

inline constexpr int numSrc = int (Src::Count);
inline constexpr int numDst = int (Dst::Count);

/** Normalisierte Standardverbindung je Eingang (-1 = keine). */
inline constexpr std::array<int, numDst> normalledSource {
    int (Src::Lfo), int (Src::Lfo), -1, -1, int (Src::Mix), int (Src::Env), int (Src::Lfo), -1,
    int (Src::Env), -1, -1, -1
};

inline constexpr std::array<const char*, numSrc> srcNames {
    "OSC 1", "OSC 2", "NOISE", "LFO", "ENV", "KB", "VEL", "GATE", "MIX", "ATT", "MULT A", "MULT B"
};
inline constexpr std::array<const char*, numDst> dstNames {
    "OSC1 PITCH", "OSC2 PITCH", "OSC1 PW", "OSC2 PW", "VCF IN", "VCF MOD 1", "VCF MOD 2",
    "VCF RES", "VCA CV", "LFO RATE", "ATT IN", "MULT IN"
};
inline constexpr std::array<const char*, numSrc> srcIds {
    "osc1", "osc2", "noise", "lfo", "env", "kb", "vel", "gate", "mix", "att", "multA", "multB"
};
inline constexpr std::array<const char*, numDst> dstIds {
    "osc1Pitch", "osc2Pitch", "osc1Pw", "osc2Pw", "vcfIn", "vcfMod1", "vcfMod2", "vcfRes",
    "vcaCv", "lfoRate", "attIn", "multIn"
};

/**
    Lock-freier Kabelzustand: pro Eingang der Index der gesteckten Quelle oder -1 (normal).
    GUI-Thread schreibt, Audio-Thread liest.
*/
class PatchState
{
public:
    PatchState() { clear(); }
    void clear() noexcept
    {
        for (auto& d : routing) d.store (-1, std::memory_order_relaxed);
    }
    void connect (Dst d, Src s) noexcept { routing[(size_t) d].store (int (s), std::memory_order_release); }
    void disconnect (Dst d) noexcept { routing[(size_t) d].store (-1, std::memory_order_release); }
    int sourceFor (Dst d) const noexcept { return routing[(size_t) d].load (std::memory_order_acquire); }
    bool isPatched (Dst d) const noexcept { return sourceFor (d) >= 0; }

    /** Effektive Quelle: gestecktes Kabel, sonst Normalverbindung (-1 = keine). */
    int effectiveSource (Dst d) const noexcept
    {
        const int s = sourceFor (d);
        return s >= 0 ? s : normalledSource[(size_t) d];
    }

private:
    std::array<std::atomic<int>, numDst> routing;
};
} // namespace sg
