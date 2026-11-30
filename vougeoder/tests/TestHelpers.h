#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <vector>

namespace swtest
{
inline float rms (const std::vector<float>& x, size_t from = 0)
{
    double acc = 0.0;
    for (size_t i = from; i < x.size(); ++i)
        acc += double (x[i]) * x[i];
    return float (std::sqrt (acc / double (std::max<size_t> (1, x.size() - from))));
}

inline float toDb (float g) { return 20.0f * std::log10 (std::max (g, 1.0e-12f)); }

/** Mittlere Periodendauer aus interpolierten steigenden Nulldurchgaengen -> Frequenz in Hz. */
inline double zeroCrossingFrequency (const std::vector<float>& x, double fs, size_t skip)
{
    double first = -1.0, last = -1.0;
    int count = 0;
    for (size_t i = skip + 1; i < x.size(); ++i)
    {
        if (x[i - 1] < 0.0f && x[i] >= 0.0f)
        {
            const double frac = double (-x[i - 1]) / double (x[i] - x[i - 1]);
            const double t = double (i - 1) + frac;
            if (first < 0.0) first = t; else ++count;
            last = t;
        }
    }
    return count > 0 ? fs * count / (last - first) : 0.0;
}

/** Leistungsspektrum (Blackman-Harris-Fenster), N = 2^order. */
inline std::vector<float> powerSpectrum (const std::vector<float>& x, int order)
{
    const int n = 1 << order;
    juce::dsp::FFT fft (order);
    std::vector<float> buf ((size_t) n * 2, 0.0f);
    for (int i = 0; i < n; ++i)
    {
        const double a = 2.0 * juce::MathConstants<double>::pi * i / (n - 1);
        const double w = 0.35875 - 0.48829 * std::cos (a) + 0.14128 * std::cos (2 * a) - 0.01168 * std::cos (3 * a);
        buf[(size_t) i] = float (x[(size_t) i] * w);
    }
    fft.performFrequencyOnlyForwardTransform (buf.data());
    std::vector<float> p ((size_t) n / 2);
    for (int i = 0; i < n / 2; ++i)
        p[(size_t) i] = buf[(size_t) i] * buf[(size_t) i];
    return p;
}

/** Verhaeltnis Nicht-Harmonischen-Energie zu Harmonischen-Energie in dB. */
inline float aliasRatioDb (const std::vector<float>& x, double fs, double f0, int order)
{
    const auto p = powerSpectrum (x, order);
    const int n = 1 << order;
    const double binHz = fs / n;
    std::vector<bool> harmonic (p.size(), false);
    for (double f = f0; f < fs * 0.5; f += f0)
    {
        const int c = int (std::lround (f / binHz));
        for (int b = c - 4; b <= c + 4; ++b)
            if (b >= 0 && b < (int) p.size()) harmonic[(size_t) b] = true;
    }
    double h = 0.0, a = 0.0;
    for (size_t b = 2; b < p.size(); ++b)
        (harmonic[b] ? h : a) += p[b];
    return float (10.0 * std::log10 (a / h));
}

/** Frequenz der staerksten Spektrallinie mit parabolischer Interpolation. */
inline double peakFrequency (const std::vector<float>& x, double fs, int order)
{
    const auto p = powerSpectrum (x, order);
    size_t best = 2;
    for (size_t b = 2; b + 1 < p.size(); ++b)
        if (p[b] > p[best]) best = b;
    const double a = std::log (p[best - 1] + 1e-30), b = std::log (p[best] + 1e-30), c = std::log (p[best + 1] + 1e-30);
    const double delta = 0.5 * (a - c) / (a - 2 * b + c);
    return (double (best) + delta) * fs / double (1 << order);
}

inline bool allFiniteNoDenormals (const std::vector<float>& x)
{
    for (float v : x)
        if (! std::isfinite (v) || std::fpclassify (v) == FP_SUBNORMAL)
            return false;
    return true;
}
} // namespace swtest
