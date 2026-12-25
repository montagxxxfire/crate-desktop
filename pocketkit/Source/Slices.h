// PocketKit - finds the hits in a recording, and plays a sliced loop at another tempo without changing its pitch.
#pragma once
#include <JuceHeader.h>
#include "DrumEngine.h"

namespace pkit
{
// where the hits start, as fractions of the whole. sense 0..1: how small a hit counts
inline std::vector<float> findHits (const juce::AudioBuffer<float>& b, double rate, float sense)
{
    const int n = b.getNumSamples(), hop = std::max (16, (int) (0.0029 * rate)), fr = n / hop; std::vector<float> cuts { 0.0f }; if (fr < 8) return cuts;
    std::vector<float> lo ((size_t) fr), hi ((size_t) fr), on ((size_t) fr, 0.0f); pk::Biquad hp; hp.set (pk::Biquad::HighPass, 2500, 0.7f, (float) rate); const int ch = b.getNumChannels();
    for (int f = 0; f < fr; ++f) { float a = 0, h = 0; for (int i = f * hop; i < (f + 1) * hop; ++i) { float s = 0; for (int c = 0; c < ch; ++c) s += b.getSample (c, i) / (float) ch; a += s * s; const float q = hp.process (s); h += q * q; } lo[(size_t) f] = std::log10 (a / (float) hop + 1.0e-7f); hi[(size_t) f] = std::log10 (h / (float) hop + 1.0e-7f); }
    for (int f = 1; f < fr; ++f) { float pl = lo[(size_t) f - 1], ph = hi[(size_t) f - 1]; if (f > 2) { pl = std::max (pl, lo[(size_t) f - 2]); ph = std::max (ph, hi[(size_t) f - 2]); } on[(size_t) f] = std::max (0.0f, lo[(size_t) f] - pl) + 0.8f * std::max (0.0f, hi[(size_t) f] - ph); }
    const float thr = 1.6f - 1.45f * juce::jlimit (0.0f, 1.0f, sense); const int gap = std::max (1, (int) (0.045 * rate / hop)); int last = -gap;
    float loud = -9; for (float v : lo) loud = std::max (loud, v);
    for (int f = 2; f + 1 < fr; ++f)
    {
        float local = 0; int c = 0; for (int k = std::max (0, f - 12); k < std::min (fr, f + 12); ++k) { local += on[(size_t) k]; ++c; }
        if (on[(size_t) f] > thr * 0.5f + 1.3f * local / (float) c && on[(size_t) f] >= on[(size_t) f - 1] && on[(size_t) f] >= on[(size_t) f + 1] && f - last >= gap && lo[(size_t) std::min (fr - 1, f + 2)] > loud - 4.2f)
        { last = f; const float at = (float) std::max (0, f * hop - hop / 2) / (float) n; if (at > 0.008f && (int) cuts.size() < 64) cuts.push_back (at); }
    }
    return cuts;
}
inline std::vector<float> evenCuts (int k) { std::vector<float> c; for (int i = 0; i < k; ++i) c.push_back ((float) i / (float) k); return c; }

// a sample read forwards from 'from'; past 'to' it swings back and forth over its fading tail, so a slice can last
// longer than it was recorded
inline float readSlice (const float* x, double p, int from, int to, int n)
{
    const double len = to - from; float g = 1;
    if (p >= len) { const double w = std::max (32.0, std::min (len * 0.4, 6000.0)), q = p - len, m = std::fmod (q, 2 * w); g = (float) std::exp (-q / (w * 1.6)); p = m < w ? len - 1 - m : len - 2 * w + m; }
    const double at = juce::jlimit (0.0, (double) std::max (0, n - 2), from + std::max (0.0, p)); const int i = (int) at; const float f = (float) (at - i); return (x[i] + (x[i + 1] - x[i]) * f) * g;
}
// the whole loop at a new length, every hit keeping its pitch
inline juce::AudioBuffer<float> stretchBySlices (const juce::AudioBuffer<float>& b, const std::vector<float>& cuts, int newLen)
{
    const int n = b.getNumSamples(), ch = b.getNumChannels(); juce::AudioBuffer<float> o (ch, newLen); o.clear(); if (n < 64 || cuts.empty()) return o;
    for (size_t i = 0; i < cuts.size(); ++i)
    {
        const float end = i + 1 < cuts.size() ? cuts[i + 1] : 1.0f; const int from = (int) (cuts[i] * (float) n), to = std::max (from + 2, (int) (end * (float) n)), a = (int) (cuts[i] * (float) newLen), z = i + 1 < cuts.size() ? (int) (end * (float) newLen) : newLen, fade = std::min (96, (z - a) / 4), over = std::min (fade, newLen - z);
        for (int c = 0; c < ch; ++c) { const float* x = b.getReadPointer (c); auto* y = o.getWritePointer (c); for (int k = 0; k < z - a + over; ++k) { float g = 1; if (k < fade && a > 0) g = (float) k / (float) fade; if (k >= z - a) g = 1 - (float) (k - (z - a)) / (float) std::max (1, over); y[a + k] += readSlice (x, k, from, to, n) * g; } }
    }
    return o;
}
} // namespace pkit
