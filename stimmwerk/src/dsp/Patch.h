#pragma once

#include <array>
#include <atomic>

namespace sw
{
/** Patchbay-Ausgaenge: 10 Band-Huellkurven, LFO, Gesamtpegel des Modulators. */
enum class Src : int { Env1 = 0, Env2, Env3, Env4, Env5, Env6, Env7, Env8, Env9, Env10, Lfo, ModLevel, Count };
/** Patchbay-Eingaenge: 10 Band-VCAs (normal mit der eigenen Band-Huellkurve verbunden), Shift-CV. */
enum class Dst : int { Vca1 = 0, Vca2, Vca3, Vca4, Vca5, Vca6, Vca7, Vca8, Vca9, Vca10, ShiftCv, Count };

inline constexpr int numSrc = int (Src::Count);
inline constexpr int numDst = int (Dst::Count);

/** Normalverbindung je Eingang (ohne Kabel): Band-VCA n haengt an Huellkurve n, Shift-CV an nichts. */
inline constexpr std::array<int, numDst> normalledSource { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -1 };
inline constexpr std::array<const char*, numSrc> srcNames {
    "ENV 1", "ENV 2", "ENV 3", "ENV 4", "ENV 5", "ENV 6", "ENV 7", "ENV 8", "ENV 9", "ENV 10", "LFO", "LEVEL" };
inline constexpr std::array<const char*, numDst> dstNames {
    "VCA 1", "VCA 2", "VCA 3", "VCA 4", "VCA 5", "VCA 6", "VCA 7", "VCA 8", "VCA 9", "VCA 10", "SHIFT" };

/**
    Lock-freier Patch-Zustand: pro Eingang die Quelle oder -1 (Normalverbindung).
    Schreiben nur vom Message-Thread, Lesen vom Audio-Thread.
*/
class PatchState
{
public:
    PatchState() { clear(); }

    void clear() noexcept
    {
        for (auto& s : source) s.store (-1, std::memory_order_relaxed);
    }
    void connect (Dst d, Src s) noexcept { source[(size_t) d].store (int (s), std::memory_order_release); }
    void disconnect (Dst d) noexcept { source[(size_t) d].store (-1, std::memory_order_release); }
    int sourceFor (Dst d) const noexcept { return source[(size_t) d].load (std::memory_order_acquire); }
    bool isPatched (Dst d) const noexcept { return sourceFor (d) >= 0; }

private:
    std::array<std::atomic<int>, numDst> source;
};
} // namespace sw
