#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace sg
{
inline constexpr float pi    = std::numbers::pi_v<float>;
inline constexpr float twoPi = 2.0f * std::numbers::pi_v<float>;

inline float midiToHz (float note) noexcept
{
    return 440.0f * std::exp2 ((note - 69.0f) * (1.0f / 12.0f));
}

/** Rational tanh-Approximation (Pade 7/6, auf +-1 geklemmt). Fehler < 1e-3 im Bereich |x| < 3. */
inline float fastTanh (float x) noexcept
{
    x = std::clamp (x, -4.97f, 4.97f);
    const float x2 = x * x;
    const float num = x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)));
    const float den = 135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f));
    return std::clamp (num / den, -1.0f, 1.0f);
}

/** tan(x) fuer 0 <= x < pi/2: Pade-Naeherung bis 1.0 rad (rel. Fehler < 1e-5), darueber std::tan. */
inline float fastTan (float x) noexcept
{
    if (x > 1.0f) return std::tan (x);
    const float x2 = x * x;
    return x * (945.0f + x2 * (-105.0f + x2)) / (945.0f + x2 * (-420.0f + 15.0f * x2));
}

/** Setzt Werte unterhalb der Denormal-Schwelle hart auf 0 (zusaetzlich zu FTZ/DAZ). */
inline float killDenormal (float x) noexcept
{
    return std::abs (x) < 1.0e-20f ? 0.0f : x;
}

/** Einpoliger Parameter-Glätter gegen Zipper-Noise. */
class Smoother
{
public:
    void prepare (double sampleRate, float timeSeconds) noexcept
    {
        coef = 1.0f - std::exp (-1.0f / (float (sampleRate) * std::max (timeSeconds, 1.0e-4f)));
    }
    void reset (float v) noexcept { value = target = v; }
    void setTarget (float t) noexcept { target = t; }
    float next() noexcept
    {
        value += coef * (target - value);
        return value;
    }
    float current() const noexcept { return value; }

private:
    float coef = 1.0f, value = 0.0f, target = 0.0f;
};

/** DC-Blocker: y[n] = x[n] - x[n-1] + R*y[n-1], Grenzfrequenz ~ 8 Hz. */
class DcBlocker
{
public:
    void prepare (double sampleRate) noexcept
    {
        r = 1.0f - (twoPi * 8.0f / float (sampleRate));
        reset();
    }
    void reset() noexcept { x1 = y1 = 0.0f; }
    float process (float x) noexcept
    {
        const float y = x - x1 + r * y1;
        x1 = x;
        y1 = killDenormal (y);
        return y;
    }

private:
    float r = 0.999f, x1 = 0.0f, y1 = 0.0f;
};

/** Schneller xorshift-Rauschgenerator, weiss, Bereich [-1, 1). */
class Noise
{
public:
    explicit Noise (uint32_t seed = 0x12345678u) : state (seed ? seed : 1u) {}
    float next() noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return float (int32_t (state)) * (1.0f / 2147483648.0f);
    }

private:
    uint32_t state;
};
} // namespace sg
