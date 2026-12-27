// Grow - breeds new drum sounds from one you like (framework-independent C++17). The same recipe as Crate's Grow:
// a synth drum is grown by its own knobs, a sample by a model of its body, noise and click.
#pragma once

#include "DrumEngine.h"
#include <vector>

namespace pk
{

struct GrowRandom
{
    uint32_t s;
    explicit GrowRandom (uint32_t seed) : s (seed ? seed : 0x9E3779B9u) {}
    float next01() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); }
    float bell()   { float u = 0.0f; for (int i = 0; i < 4; ++i) u += next01(); return (u - 2.0f) * 0.87f; }
};

// what the branches lean towards: -1, 0 or 1 each
struct GrowBias { int bright = 0, length = 0, grit = 0, noise = 0; };

struct DrumModel
{
    float bodyHz = 60, drop = 1.6f, dropTime = 0.03f, bodyDecay = 0.2f, body = 0.8f;
    float noiseHz = 4000, q = 0.8f, noiseDecay = 0.1f, noise = 0.5f, click = 0.2f, drive = 0.15f, len = 0.4f;
};

struct Gene
{
    bool sampled = false;
    int voice = 0;
    VoiceParams synth;     // used when it isn't sampled (level and pan stay the row's own)
    DrumModel model;       // used when it is
};

namespace growdetail
{
    inline float clampf (float v, float lo, float hi) { return std::min (hi, std::max (lo, v)); }

    inline std::vector<float> lowPass (const std::vector<float>& x, float f, float sr)
    {
        const float a = 1.0f - std::exp (-kTwoPi * f / sr);
        std::vector<float> y (x.size());
        float s = 0.0f;
        for (size_t i = 0; i < x.size(); ++i) { s += a * (x[i] - s); y[i] = s; }
        return y;
    }
    // half the zero crossings per second: a rough pitch
    inline float crossings (const std::vector<float>& x, int from, int to, float sr)
    {
        from = std::max (1, from);
        to = std::min ((int) x.size(), to);
        int z = 0;
        for (int i = from; i < to; ++i) if ((x[(size_t) i - 1] < 0) != (x[(size_t) i] < 0)) ++z;
        return to > from ? (float) z / ((float) (to - from) / sr) / 2.0f : 0.0f;
    }
    // seconds until it falls to 'fraction' of its peak
    inline float decayTime (const std::vector<float>& x, int from, float sr, float fraction)
    {
        const int w = std::max (1, (int) std::round (0.005f * sr)), n = (int) x.size();
        float peak = 0.0f;
        for (int j = from; j < std::min (n, from + (int) (0.03f * sr)); ++j) peak = std::max (peak, std::abs (x[(size_t) j]));
        if (peak < 1e-6f) return 0.05f;
        int k = from;
        while (k < n)
        {
            float m = 0.0f;
            for (int j = k; j < std::min (n, k + w); ++j) m = std::max (m, std::abs (x[(size_t) j]));
            if (m < peak * fraction) break;
            k += w;
        }
        return std::max (0.01f, (float) (std::min (k, n) - from) / sr);
    }
    inline void bandPass (std::vector<float>& x, float f, float q, float sr)
    {
        Biquad b;
        b.set (Biquad::BandPass, f, q, sr);
        for (auto& v : x) v = b.process (v);
    }
}

// listen to a hit (mono) and describe it
inline DrumModel analyseDrum (const std::vector<float>& x, float sr)
{
    using namespace growdetail;
    DrumModel m;
    const int n = (int) x.size();
    if (n < 64) return m;
    int at = 0;
    float peak = 0.0f;
    for (int i = 0; i < std::min (n, (int) (sr * 0.1f)); ++i) if (std::abs (x[(size_t) i]) > peak) { peak = std::abs (x[(size_t) i]); at = i; }
    const auto lo = lowPass (lowPass (x, 180, sr), 180, sr), mid = lowPass (x, 1200, sr);
    std::vector<float> hi (x.size());
    for (size_t i = 0; i < x.size(); ++i) hi[i] = x[i] - mid[i];
    double eL = 0, eH = 0, eT = 0, ck = 0;
    const int end = std::min (n, at + (int) (0.08f * sr)), clickEnd = std::min (n, at + (int) (0.003f * sr));
    for (int i = at; i < end; ++i)
    {
        const auto k = (size_t) i;
        eL += lo[k] * lo[k]; eH += hi[k] * hi[k]; eT += x[k] * x[k];
        if (i < clickEnd) ck += hi[k] * hi[k];
    }
    if (eT <= 0) eT = 1e-9;
    const float early = crossings (lo, at, at + (int) (0.012f * sr), sr);
    float late = crossings (lo, at + (int) (0.015f * sr), at + (int) (0.09f * sr), sr);
    if (late <= 0) late = 60;
    m.bodyHz = clampf (late, 30, 400);
    m.drop = clampf (early > m.bodyHz ? early / m.bodyHz : 1.6f, 1, 5);
    m.bodyDecay = decayTime (lo, at, sr, 0.1f);
    m.body = std::min (1.0f, (float) std::sqrt (eL / eT) * 1.2f);
    m.noiseHz = clampf (crossings (hi, at, at + (int) (0.05f * sr), sr) * 0.55f, 600, 12000);
    m.noiseDecay = decayTime (hi, at, sr, 0.1f);
    m.noise = std::min (1.0f, (float) std::sqrt (eH / eT) * 1.2f);
    m.click = eH > 0 ? std::min (1.0f, (float) std::sqrt (ck / eH) * 2.0f) : 0.2f;
    m.len = std::min (2.5f, std::max ({ 0.08f, decayTime (x, at, sr, 0.001f) + 0.03f, (float) n / sr * 0.8f }));
    return m;
}

// one hit of a gene, mono, peaking just under full scale
inline std::vector<float> renderGene (const Gene& g, float sr)
{
    using namespace growdetail;
    std::vector<float> out;
    if (! g.sampled)
    {
        DrumVoice v;
        v.prepare (g.voice, sr);
        auto p = g.synth;
        p.level = 1.0f; p.pan = 0.0f;
        v.trigger (1.0f, p);
        const size_t most = (size_t) (sr * 3.0f);
        out.reserve (most);
        while (out.size() < most && (out.size() < 64 || v.isActive())) out.push_back (v.render());
        while (out.size() > 64 && std::abs (out.back()) < 1e-4f) out.pop_back();
    }
    else
    {
        const auto& m = g.model;
        const int n = std::max (64, (int) (m.len * sr));
        out.assign ((size_t) n, 0.0f);
        std::vector<float> noise ((size_t) n);
        GrowRandom r (11);
        for (auto& v : noise) v = r.next01() * 2.0f - 1.0f;
        bandPass (noise, m.noiseHz, std::max (0.3f, m.q), sr);
        bandPass (noise, m.noiseHz * 1.3f, std::max (0.3f, m.q), sr);
        float nm = 0.0f;
        for (auto v : noise) nm = std::max (nm, std::abs (v));
        if (nm <= 0) nm = 1;
        const float k = 1.0f + m.drive * 6.0f, norm = std::tanh (k);
        const int cl = std::max (1, (int) (0.0025f * sr));
        double ph = 0;
        for (int i = 0; i < n; ++i)
        {
            const float t = (float) i / sr;
            ph += kTwoPi * m.bodyHz * (1.0f + (m.drop - 1.0f) * std::exp (-t / std::max (0.004f, m.dropTime))) / sr;
            float v = (float) std::sin (ph) * std::exp (-t * 6.9f / std::max (0.02f, m.bodyDecay * 2.2f)) * std::min (1.0f, t / 0.0008f) * m.body;
            v += noise[(size_t) i] / nm * std::exp (-t * 6.9f / std::max (0.01f, m.noiseDecay * 2.0f)) * std::min (1.0f, t / 0.0005f) * m.noise * 0.8f;
            if (i < cl) v += (r.next01() * 2.0f - 1.0f) * m.click * 0.6f * (1.0f - (float) i / (float) cl);
            if (m.drive > 0.01f) v = std::tanh (v * k) / norm;
            out[(size_t) i] = v;
        }
    }
    float peak = 0.0f;
    for (auto v : out) peak = std::max (peak, std::abs (v));
    const float gain = peak > 0 ? 0.89f / peak : 1.0f;
    const int fade = std::min ((int) out.size(), std::max (1, (int) (sr * 0.005f)));
    for (size_t i = 0; i < out.size(); ++i)
    {
        const int left = (int) (out.size() - i) - 1;
        out[i] *= gain * (left < fade ? (float) left / (float) fade : 1.0f);
    }
    return out;
}

// a branch: the seed, moved by 'amount' (0..1) and leaning the way the bias says
inline Gene mutateGene (const Gene& seed, float amount, GrowRandom& r, const GrowBias& b)
{
    using namespace growdetail;
    Gene g = seed;
    if (! g.sampled)
    {
        auto& p = g.synth;
        p.tune  = clampf (p.tune + r.bell() * amount * 9.0f, -12, 12);
        p.decay = clampf (p.decay * std::exp (r.bell() * amount * 1.1f + (float) b.length * 0.45f), 0.1f, 4);
        p.tone  = clampf (p.tone + r.bell() * amount * 0.6f + (float) b.bright * 0.22f, 0, 1);
        p.punch = clampf (p.punch + r.bell() * amount * 0.6f, 0, 1);
        p.grit  = clampf (p.grit + r.bell() * amount * 0.4f + (float) b.grit * 0.25f, 0, 1);
        return g;
    }
    auto& m = g.model;
    auto by = [&] (float v, float k, float lo, float hi) { return clampf (v * std::exp (r.bell() * amount * k), lo, hi); };
    auto add = [&] (float v, float k) { return clampf (v + r.bell() * amount * k, 0, 1); };
    m.bodyHz = by (m.bodyHz, 0.35f, 28, 500); m.drop = by (m.drop, 0.5f, 1, 6); m.dropTime = by (m.dropTime, 0.6f, 0.004f, 0.2f);
    m.bodyDecay = by (m.bodyDecay, 0.6f, 0.02f, 2); m.body = add (m.body, 0.25f);
    m.noiseHz = by (m.noiseHz, 0.5f, 400, 14000); m.q = by (m.q, 0.6f, 0.3f, 6); m.noiseDecay = by (m.noiseDecay, 0.6f, 0.01f, 1.5f);
    m.noise = add (m.noise, 0.25f); m.click = add (m.click, 0.3f); m.drive = add (m.drive, 0.2f);
    if (b.bright != 0) { m.noiseHz = clampf (m.noiseHz * std::exp ((float) b.bright * 0.5f), 400, 14000); m.click = clampf (m.click + (float) b.bright * 0.2f, 0, 1); }
    if (b.length != 0) { const float k = std::exp ((float) b.length * 0.5f); m.bodyDecay = clampf (m.bodyDecay * k, 0.02f, 2); m.noiseDecay = clampf (m.noiseDecay * k, 0.01f, 1.5f); }
    if (b.noise != 0) m.noise = clampf (m.noise + (float) b.noise * 0.2f, 0, 1);
    if (b.grit != 0) m.drive = clampf (m.drive + (float) b.grit * 0.25f, 0, 1);
    m.len = clampf (std::max (m.bodyDecay, m.noiseDecay) * 2.4f + 0.03f, 0.08f, 2.5f);
    return g;
}

} // namespace pk
