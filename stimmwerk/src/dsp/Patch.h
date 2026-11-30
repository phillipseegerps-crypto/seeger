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
