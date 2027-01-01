// PocketKit - makes drum sounds from nothing, to suit a style: designed kicks and snares, claps, machine and real
// cymbals, hand percussion modelled on how skins, bells, wood and shakers ring, then the style's own dirt and room.
// From the same parts: percussion loops of up to eight players, and breaks played by a (very patient) drummer.
#pragma once
#include <JuceHeader.h>
#include "Design.h"
#include "SoundTypes.h"
#include "Styles.h"

namespace pkit
{
constexpr double kMakeRate = 48000.0;
using Mono = std::vector<float>;

// ---- instruments ----------------------------------------------------------------------------------------
enum Body { bSkin, bMetal, bWood, bShake, bScrape, bLog, bSnap };
struct Instrument { const char* id; const char* name; Body body; float hz, decay, bright; int type; };   // type: what it counts as on the map
inline const std::vector<Instrument>& instruments()
{
    static const std::vector<Instrument> v = {
        { "shaker", "Shaker", bShake, 7200, 0.07f, 0.5f, tShaker }, { "tambourine", "Tambourine", bShake, 9000, 0.16f, 0.9f, tShaker }, { "caxixi", "Caxixi", bShake, 4600, 0.05f, 0.3f, tShaker },
        { "conga", "Conga open", bSkin, 205, 0.30f, 0.35f, tPerc }, { "congaslap", "Conga slap", bSkin, 330, 0.09f, 0.95f, tPerc }, { "tumba", "Conga low", bSkin, 138, 0.36f, 0.25f, tPerc },
        { "bongo", "Bongo high", bSkin, 390, 0.13f, 0.6f, tPerc }, { "bongolow", "Bongo low", bSkin, 285, 0.17f, 0.5f, tPerc }, { "djembe", "Djembe tone", bSkin, 250, 0.20f, 0.6f, tPerc }, { "djembebass", "Djembe bass", bSkin, 78, 0.34f, 0.2f, tPerc },
        { "timbale", "Timbale", bSkin, 330, 0.38f, 0.8f, tPerc }, { "cajon", "Cajon", bSkin, 96, 0.14f, 0.7f, tPerc }, { "udu", "Udu", bLog, 118, 0.26f, 0.1f, tPerc }, { "surdo", "Surdo", bSkin, 64, 0.50f, 0.12f, tPerc },
        { "cowbell", "Cowbell", bMetal, 560, 0.20f, 0.5f, tPerc }, { "bell", "Bell", bMetal, 880, 0.55f, 0.7f, tPerc }, { "agogo", "Agogo high", bMetal, 1080, 0.26f, 0.5f, tPerc }, { "agogolow", "Agogo low", bMetal, 760, 0.28f, 0.45f, tPerc }, { "triangle", "Triangle", bMetal, 2600, 1.10f, 1, tPerc },
        { "clave", "Clave", bWood, 2500, 0.05f, 0.3f, tRim }, { "woodblock", "Woodblock", bWood, 1050, 0.06f, 0.5f, tRim }, { "rim", "Rim click", bWood, 1700, 0.04f, 0.8f, tRim },
        { "guiro", "Guiro", bScrape, 3100, 0.16f, 0.6f, tPerc }, { "logdrum", "Log drum", bLog, 98, 0.42f, 0.35f, tPerc }, { "snap", "Snap", bSnap, 2100, 0.07f, 0.6f, tClap },
    };
    return v;
}
inline int instrumentIndex (const std::string& id) { for (int i = 0; i < (int) instruments().size(); ++i) if (id == instruments()[(size_t) i].id) return i; return 0; }

inline void normalise (Mono& x, float to) { float t = 1.0e-6f; for (float v : x) t = std::max (t, std::abs (v)); for (float& v : x) v *= to / t; }
inline void fadeEnds (Mono& x, double sr) { const int n = (int) x.size(), f = std::min (n / 4, (int) (0.006 * sr)); for (int i = 0; i < f; ++i) x[(size_t) (n - 1 - i)] *= (float) i / (float) f; }

// one hit of an instrument. 'seed' picks this particular drum, 'take' this particular stroke
inline Mono strike (int inst, juce::uint32 seed, int take, float vel, float tune, float decayMul)
{
    const auto& I = instruments()[(size_t) juce::jlimit (0, (int) instruments().size() - 1, inst)];
    const float sr = (float) kMakeRate;
    pk::Rng who (((juce::uint64) seed << 8) * 0x9E3779B97F4A7C15ull + (juce::uint64) inst + 11), now ((juce::uint64) seed * 2654435761ull + (juce::uint64) take * 7919 + 5);
    const float hz = I.hz * std::pow (2.0f, (tune + (who.next01() - 0.5f) * 3.0f + (now.next01() - 0.5f) * 0.25f) / 12.0f), dec = I.decay * decayMul * (0.8f + 0.4f * who.next01()) * (0.85f + 0.15f * vel);
    const float br = juce::jlimit (0.0f, 1.0f, I.bright * (0.6f + 0.4f * vel) + (who.next01() - 0.5f) * 0.2f);
    const int n = (int) (std::min (2.5f, dec * 5.0f + 0.03f) * sr);
    Mono x ((size_t) n, 0.0f);
    pk::Noise nz; nz.s = now.nextU32() | 1u;
    auto ring = [&] (float f, float amp, float seconds, float bend = 0.0f) {
        if (f > sr * 0.45f) return;
        const float c = pk::decayCoef (seconds * 4.0f, sr), bc = pk::decayCoef (0.02f, sr); float e = amp, b = bend, ph = 0;
        for (int i = 0; i < n && e > 1.0e-5f; ++i) { x[(size_t) i] += e * std::sin (pk::kTwoPi * ph); ph += f * (1.0f + b) / sr; if (ph > 1) ph -= 1; e *= c; b *= bc; }
    };
    auto hiss = [&] (float f, float q, float amp, float seconds, float attack = 0.0f) {
        pk::Biquad bp; bp.set (pk::Biquad::BandPass, std::min (f, 16000.0f), q, sr); const float c = pk::decayCoef (seconds * 4.0f, sr); float e = amp;
        for (int i = 0; i < n; ++i) { const float a = attack > 0 ? std::min (1.0f, (float) i / (attack * sr)) : 1.0f; x[(size_t) i] += e * a * bp.process (nz.next()) * 2.0f; if (a >= 1) e *= c; }
    };
    switch (I.body)
    {
        case bSkin:
        {
            // a circular drumhead: these are the ratios it rings at
            static const float r[6] = { 1, 1.594f, 2.136f, 2.296f, 2.653f, 2.918f };
            for (int k = 0; k < 6; ++k) ring (hz * r[k] * (1 + (who.next01() - 0.5f) * 0.03f), (k == 0 ? 1.0f : (0.25f + 0.5f * br) / (float) (k + 1)) * (0.9f + 0.2f * now.next01()), dec / (1.0f + 0.7f * (float) k), 0.12f * vel);
            hiss (900.0f + 3500.0f * br, 0.8f, 0.25f + 0.9f * br, 0.004f + 0.012f * br);
            if (I.type == tPerc && std::strcmp (I.id, "cajon") == 0) hiss (4200, 0.7f, 0.35f * vel, 0.035f);
            break;
        }
        case bMetal:
        {
            static const float bell[7] = { 1, 1.504f, 2.0f, 2.76f, 3.93f, 5.41f, 6.8f };
            for (int k = 0; k < 7; ++k) { const float amp = 0.8f / (1.0f + (1.6f - br) * (float) k), f = hz * bell[k] * (1 + (who.next01() - 0.5f) * 0.04f); ring (f, amp, dec / (1.0f + 0.35f * (float) k)); ring (f * 1.0035f, amp * 0.6f, dec / (1.0f + 0.4f * (float) k)); }
            hiss (6000, 0.6f, 0.5f * vel, 0.004f);
            break;
        }
        case bWood:
            ring (hz, 1, dec, 0.05f); ring (hz * 1.47f, 0.4f + 0.4f * br, dec * 0.6f); ring (hz * 2.71f, 0.35f * br, dec * 0.35f); hiss (hz * 2.2f, 0.9f, 0.5f * br, 0.003f);
            break;
        case bLog:
            ring (hz, 1, dec, 0.45f * vel); ring (hz * 2.02f, 0.4f, dec * 0.55f, 0.3f); ring (hz * 3.4f, 0.22f * br * 2, dec * 0.25f); hiss (700, 1.2f, 0.3f, 0.006f);
            break;
        case bShake:
        {
            // beads: a swarm of tiny grains rather than plain noise
            const bool jingles = std::strcmp (I.id, "tambourine") == 0;
            pk::Biquad bp, hp; bp.set (pk::Biquad::BandPass, hz, 0.8f, sr); hp.set (pk::Biquad::HighPass, hz * 0.45f, 0.7f, sr);
            const float at = 0.006f + 0.016f * who.next01() * (1.2f - vel), c = pk::decayCoef (dec * 4.0f, sr); float e = 1, grain = 0;
            for (int i = 0; i < n; ++i)
            {
                const float a = std::min (1.0f, (float) i / (at * sr));
                if (now.next01() < 0.10f + 0.25f * a) grain = now.next01() * 1.6f; grain *= 0.86f;
                x[(size_t) i] += hp.process (bp.process (nz.next() * (0.35f + grain))) * a * e * 2.2f;
                if (a >= 1) e *= c;
            }
            if (jingles) for (int k = 0; k < 9; ++k) ring (4800.0f + 7600.0f * who.next01(), 0.09f * vel * (0.5f + now.next01()), dec * (0.5f + who.next01()));
            break;
        }
        case bScrape:
        {
            pk::Biquad bp; bp.set (pk::Biquad::BandPass, hz, 1.6f, sr); const float dur = dec * 1.6f; const int teeth = 9 + (int) (who.next01() * 10); float e = 0;
            int nextTooth = 0, k = 0;
            for (int i = 0; i < n; ++i)
            {
                if (k < teeth && i >= nextTooth) { e = 0.6f + 0.4f * now.next01(); nextTooth += (int) (dur * sr / (float) teeth * (1.25f - 0.5f * (float) k / (float) teeth)); ++k; }
                x[(size_t) i] = bp.process (nz.next()) * e * 3.0f; e *= 0.9972f;
            }
            break;
        }
        case bSnap:
            hiss (hz, 1.8f, 1, 0.012f); hiss (hz * 1.6f, 1.2f, 0.8f, dec); ring (hz * 0.8f, 0.3f, 0.01f);
            break;
    }
    normalise (x, 0.9f);
    fadeEnds (x, kMakeRate);
    return x;
}

inline Mono makeClap (pk::Rng& r, float bright, float lenMul)
{
    const float sr = (float) kMakeRate; const int n = (int) (0.5f * lenMul * sr) + 4000; Mono x ((size_t) n, 0.0f);
    const int hands = 3 + r.below (3); const float centre = 1050.0f + 900.0f * r.next01() + 500.0f * bright, gap = 0.007f + 0.006f * r.next01();
    float at = 0;
    for (int h = 0; h < hands; ++h)
    {
        pk::Noise nz; nz.s = r.nextU32() | 1u; pk::Biquad a, b; a.set (pk::Biquad::BandPass, centre * (0.85f + 0.3f * r.next01()), 1.3f, sr); b.set (pk::Biquad::HighPass, 480, 0.7f, sr);
        const bool last = h == hands - 1; const float c = pk::decayCoef (last ? 0.28f * lenMul : 0.03f, sr); float e = last ? 1.0f : 0.65f + 0.3f * r.next01();
        for (int i = (int) (at * sr); i < n && e > 1.0e-5f; ++i) { const float q = nz.next(); x[(size_t) i] += b.process (a.process (q) * 2.0f + q * 0.18f * (1 + bright)) * e; e *= c; }
        at += gap * (0.7f + 0.6f * r.next01());
    }
    normalise (x, 0.9f); fadeEnds (x, kMakeRate); return x;
}

// hats and cymbals. kind: 0 thin machine, 1 bright machine, 2 real, 3 dusty sampled
inline Mono makeCymbal (pk::Rng& r, int kind, float seconds, float bright, float vel = 1.0f)
{
    const float sr = (float) kMakeRate; const int n = (int) (std::min (4.0f, seconds * 5.0f + 0.02f) * sr); Mono x ((size_t) n, 0.0f);
    pk::Noise nz; nz.s = r.nextU32() | 1u;
    if (kind <= 1)
    {
        // six square oscillators that never agree, high-passed
        static const float f8[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f }, f9[6] = { 263, 400, 421, 474, 587, 845 };
        const float t = (kind == 0 ? 1.0f : 1.35f) * (0.85f + 0.35f * r.next01()); float ph[6]; for (auto& p : ph) p = r.next01();
        pk::Biquad h1, h2, bp; h1.set (pk::Biquad::HighPass, 6500 + 1800 * bright, 0.8f, sr); h2.set (pk::Biquad::HighPass, 6500 + 1800 * bright, 0.8f, sr); bp.set (pk::Biquad::BandPass, 9500, 0.8f, sr);
        const float c = pk::decayCoef (seconds * 4, sr), mix = kind == 0 ? 0.25f : 0.6f; float e = 1;
        for (int i = 0; i < n; ++i) { float s = 0; for (int k = 0; k < 6; ++k) { ph[k] += (kind == 0 ? f8[k] : f9[k]) * t * 2.2f / sr; if (ph[k] > 1) ph[k] -= 1; s += ph[k] < 0.5f ? 1.0f : -1.0f; } const float q = nz.next(); x[(size_t) i] = h2.process (h1.process (s * 0.16f * (1 - mix) + q * mix)) * e + 0.25f * bp.process (q) * e; e *= c; }
    }
    else
    {
        // struck bronze: many partials, the high ones dying first, and stick noise
        const int parts = 46; const float base = kind == 3 ? 2300.0f : 3000.0f;
        for (int k = 0; k < parts; ++k)
        {
            const float f = base * std::pow (4.6f, r.next01()) * (0.9f + 0.2f * bright), sec = seconds * (0.35f + 0.9f * r.next01()) * std::pow (4000.0f / f, 0.4f), c = pk::decayCoef (sec * 4, sr); if (f > 19000) continue;
            float e = (0.4f + 0.6f * r.next01()) / 12.0f, ph = r.next01(); for (int i = 0; i < n && e > 1.0e-5f; ++i) { x[(size_t) i] += e * std::sin (pk::kTwoPi * ph); ph += f / sr; if (ph > 1) ph -= 1; e *= c; }
        }
        pk::Biquad hp; hp.set (pk::Biquad::HighPass, kind == 3 ? 3800.0f : 5200.0f, 0.7f, sr); const float c = pk::decayCoef (seconds * 3, sr); float e = 0.55f, tick = 0.9f * vel;
        for (int i = 0; i < n; ++i) { x[(size_t) i] += hp.process (nz.next()) * (e + tick); e *= c; tick *= 0.996f; }
    }
    normalise (x, 0.9f); fadeEnds (x, kMakeRate); return x;
}
inline Mono makeTom (pk::Rng& r, float hz, float seconds, bool real)
{
    const float sr = (float) kMakeRate; const int n = (int) ((seconds * 4 + 0.05f) * sr); Mono x ((size_t) n, 0.0f); pk::Noise nz; nz.s = r.nextU32() | 1u;
    static const float rt[4] = { 1, 1.594f, 2.136f, 2.653f };
    for (int k = 0; k < (real ? 4 : 1); ++k) { const float c = pk::decayCoef (seconds * 4 / (1 + (float) k), sr), bc = pk::decayCoef (0.12f, sr); float e = k == 0 ? 1.0f : 0.28f / (float) k, ph = 0, b = real ? 0.18f : 0.7f; for (int i = 0; i < n && e > 1.0e-5f; ++i) { x[(size_t) i] += e * std::sin (pk::kTwoPi * ph); ph += hz * rt[k] * (1 + b) / sr; if (ph > 1) ph -= 1; e *= c; b *= bc; } }
    pk::Biquad bp; bp.set (pk::Biquad::BandPass, 2600, 0.6f, sr); float e = 0.5f; const float c = pk::decayCoef (real ? 0.05f : 0.02f, sr); for (int i = 0; i < n; ++i) { x[(size_t) i] += bp.process (nz.next()) * e; e *= c; }
    normalise (x, 0.9f); fadeEnds (x, kMakeRate); return x;
}

// ---- the style's own sound: tilt, saturation, old sampler, room, vinyl ----
inline juce::AudioBuffer<float> dress (const juce::AudioBuffer<float>& in, const Style& st, pk::Rng& r, float roomMul, bool low, bool loop = false)
{
    const float sr = (float) kMakeRate; const int ch = in.getNumChannels(), body = in.getNumSamples(); const float room = juce::jlimit (0.0f, 1.0f, st.room * roomMul);
    const int tail = loop || room < 0.02f ? 0 : (int) (sr * (st.roomType == 0 ? 0.35f : st.roomType == 2 ? 0.28f : 0.9f)), n = body + tail;
    juce::AudioBuffer<float> b (2, n); b.clear();
    for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, in, std::min (c, ch - 1), 0, body);
    // old samplers: fewer bits and a lower rate, which is where the crunch comes from
    if (st.crush > 0.02f)
    {
        const float rate = 44100.0f * std::pow (0.42f, st.crush), step = std::pow (2.0f, 15.0f - 5.0f * st.crush), hold = sr / rate;
        for (int c = 0; c < 2; ++c) { auto* x = b.getWritePointer (c); float held = 0, t = 0; for (int i = 0; i < body; ++i) { if (t <= 0) { held = std::round (x[i] * step) / step; t += hold; } t -= 1; x[i] = held; } }
    }
    const float tilt = st.bright * (low ? 0.4f : 1.0f);
    for (int c = 0; c < 2; ++c)
    {
        auto* x = b.getWritePointer (c); pk::Biquad lp; if (tilt < -0.03f) lp.set (pk::Biquad::LowPass, 19000.0f * std::pow (0.16f, -tilt), 0.6f, sr); pk::Biquad hp; hp.set (pk::Biquad::HighPass, 3500, 0.6f, sr);
        const float k = 1 + st.dirt * (low ? 3.0f : 4.5f), nrm = 1 / std::tanh (k);
        for (int i = 0; i < n; ++i) { float s = x[i]; if (tilt < -0.03f) s = lp.process (s); else s += hp.process (s) * tilt * 0.8f; if (st.dirt > 0.02f) s = std::tanh ((s + 0.06f * st.dirt * s * s) * k) * nrm; x[i] = s; }
    }
    if (room >= 0.02f)
    {
        juce::Reverb v; juce::Reverb::Parameters p; const int t = st.roomType;
        p.roomSize = t == 0 ? 0.25f : t == 1 ? 0.55f : t == 2 ? 0.8f : 0.82f; p.damping = t == 0 ? 0.6f : t == 1 ? 0.25f : 0.45f; p.wetLevel = 1; p.dryLevel = 0; p.width = 1; p.freezeMode = 0; v.setSampleRate (sr); v.setParameters (p);
        juce::AudioBuffer<float> w; w.makeCopyOf (b);
        if (low) for (int c = 0; c < 2; ++c) { pk::Biquad hp; hp.set (pk::Biquad::HighPass, 260, 0.7f, sr); auto* x = w.getWritePointer (c); for (int i = 0; i < n; ++i) x[i] = hp.process (x[i]); }
        if (loop) { juce::AudioBuffer<float> pre; pre.makeCopyOf (w); v.processStereo (pre.getWritePointer (0), pre.getWritePointer (1), n); }      // so a loop's room carries over its own seam
        v.processStereo (w.getWritePointer (0), w.getWritePointer (1), n);
        if (t == 2) for (int c = 0; c < 2; ++c) { auto* x = w.getWritePointer (c); const int shut = std::min (n - 1, (int) (0.2f * sr) + body / 3); for (int i = shut; i < n && ! loop; ++i) x[i] *= std::max (0.0f, 1.0f - (float) (i - shut) / (0.03f * sr)); }
        for (int c = 0; c < 2; ++c) b.addFrom (c, 0, w, c, 0, n, room * (t == 2 ? 1.1f : 0.8f));
    }
    if (st.vinyl > 0.02f)
    {
        pk::Noise nz; nz.s = r.nextU32() | 1u; pk::Biquad bp; bp.set (pk::Biquad::BandPass, 2400, 0.4f, sr); float pop = 0; const int len = loop ? n : body;
        for (int i = 0; i < len; ++i) { if (r.next01() < 9.0f / sr * st.vinyl) pop = (r.next01() - 0.5f) * 0.35f; const float s = (bp.process (nz.next()) * 0.007f + pop * 0.12f) * st.vinyl * (loop ? 1.0f : 1.0f - (float) i / (float) len); pop *= 0.8f; for (int c = 0; c < 2; ++c) b.addSample (c, i, s); }
    }
    if (loop) return b;
    // tidy: level, trim, fade
    const float top = std::max (1.0e-5f, b.getMagnitude (0, n)); b.applyGain (0.93f / top);
    int len = n; while (len > 480 && b.getMagnitude (len - 240, 240) < 0.0012f) len -= 240;
    b.setSize (2, len, true); const int f = std::min (len / 4, (int) (0.012f * sr)); b.applyGainRamp (len - f, f, 1, 0);
    return b;
}
inline juce::AudioBuffer<float> toBuffer (const Mono& m) { juce::AudioBuffer<float> b (1, (int) m.size()); b.copyFrom (0, 0, m.data(), (int) m.size()); return b; }

// breed two presets into something new, inside the style's range
inline Design breed (const Style& st, bool snare, pk::Rng& r)
{
    const auto& ps = snare ? snarePresets() : kickPresets(); const auto ids = splitText (snare ? st.snares : st.kicks, ',');
    const auto& A = ps[(size_t) std::stoi (ids[(size_t) r.below ((int) ids.size())]) % ps.size()], & B = ps[(size_t) std::stoi (ids[(size_t) r.below ((int) ids.size())]) % ps.size()];
    Design d = A; const float mix = 0.5f * r.next01(), len = (snare ? st.snareLen : st.kickLen) * (0.8f + 0.4f * r.next01());
    for (int e = 0; e < Design::numEnvs (snare); ++e) for (size_t i = 0; i < d.env[e].p.size(); ++i)
    {
        auto& q = d.env[e].p[i];
        if (e == 0) q.v *= std::pow (B.env[0].at (q.ms) / std::max (20.0f, q.v), mix) * (0.85f + 0.3f * r.next01()); else if (q.v > 0 && q.v < 1) q.v = juce::jlimit (0.0f, 1.0f, q.v * (0.8f + 0.4f * r.next01()));
        if (e == 0) q.v = juce::jlimit (25.0f, 11000.0f, q.v);
        q.ms *= len;
    }
    float end = 0; for (int e = 1; e < Design::numEnvs (snare); ++e) end = std::max (end, d.env[e].p.back().ms);
    d.setTail (r.in (snare ? pk::Range { st.snareHz[0], st.snareHz[1] } : pk::Range { st.kickHz[0], st.kickHz[1] }));
    for (int i = 1; i < numDesignParams (snare); ++i) { const auto& s = designParams (snare)[i]; if (std::strcmp (s.unit, "click") == 0 || std::strcmp (s.unit, "drive") == 0) continue; d.p[i] = juce::jlimit (s.lo, s.hi, (A.p[i] + (B.p[i] - A.p[i]) * mix) * (0.85f + 0.3f * r.next01())); }
    d.p[0] = juce::jlimit (designParams (snare)[0].lo, designParams (snare)[0].hi, end); d.p[snare ? (int) sLevel : (int) kLevel] = 0; d.clickPath = {};
    // a snare without enough rattle reads as a tom
    if (snare) { const bool rimmy = ids[0] == "7"; d.p[sNoise] = std::max (d.p[sNoise], rimmy ? 0.45f : 0.62f); d.p[sBody] = std::min (d.p[sBody], rimmy ? 0.75f : 0.62f); d.p[sHP] = std::min (d.p[sHP], 1700.0f); }
    return d;
}

struct MadeSound { juce::AudioBuffer<float> audio; juce::String what; };      // what: "Kick", "Conga open"...
constexpr int fvMachine = 0; int flavourOf (const Style&); juce::AudioBuffer<float> producedHit (int fv, int pad, juce::uint64 seed, float tuneHz = 0);      // Produced.h
// a brand-new sound for a pad, to suit the style
inline MadeSound makeSample (const Style& st, int pad, juce::uint64 seed)
{
    pk::Rng r (seed * 0x9E3779B97F4A7C15ull + (juce::uint64) pad * 977 + 3); const bool machine = st.hat <= 1;
    MadeSound m;
    if (const int fv = flavourOf (st); fv != fvMachine) { static const char* n[8] = { "Kick", "Snare", "Clap", "Closed Hat", "Open Hat", "Tom", "Rim", "Perc" }; m.what = n[pad & 7]; m.audio = producedHit (fv, pad, seed); return m; }
    switch (pad)
    {
        case pk::Kick:  m.what = "Kick"; m.audio = dress (renderDesign (breed (st, false, r)), st, r, 0.35f, true); break;
        case pk::Snare: m.what = "Snare"; m.audio = dress (renderDesign (breed (st, true, r)), st, r, 1.0f, false); break;
        case pk::Clap:  m.what = "Clap"; m.audio = dress (toBuffer (makeClap (r, st.bright, st.snareLen)), st, r, 1.1f, false); break;
        case pk::ClosedHat: m.what = "Closed Hat"; m.audio = dress (toBuffer (makeCymbal (r, st.hat, 0.014f + 0.022f * r.next01(), st.bright)), st, r, 0.15f, false); break;
        case pk::OpenHat:   m.what = "Open Hat"; m.audio = dress (toBuffer (makeCymbal (r, st.hat, 0.12f + 0.16f * r.next01(), st.bright)), st, r, 0.5f, false); break;
        case pk::Tom:   m.what = "Tom"; m.audio = dress (toBuffer (makeTom (r, 85.0f * std::pow (2.0f, r.next01() * 1.1f), 0.12f + 0.14f * r.next01(), ! machine)), st, r, 0.9f, false); break;
        case pk::Rim:   { static const char* k[3] = { "rim", "woodblock", "clave" }; const int i = instrumentIndex (k[r.next01() < 0.6f ? 0 : 1 + r.below (2)]); m.what = juce::String ("Rim") + (i == instrumentIndex ("rim") ? "" : juce::String (" ") + instruments()[(size_t) i].name); m.audio = dress (toBuffer (strike (i, r.nextU32(), 0, 1, (r.next01() - 0.5f) * 6, 1)), st, r, 1, false); break; }
        default:
        {
            const auto ids = splitText (st.perc, ','); const int i = instrumentIndex (ids[(size_t) std::min ((int) ids.size() - 1, (int) (r.next01() * r.next01() * (float) ids.size() * 1.4f))]);
            m.what = "Perc " + juce::String (instruments()[(size_t) i].name); m.audio = dress (toBuffer (strike (i, r.nextU32(), 0, 1, (r.next01() - 0.5f) * 5, 1)), st, r, 0.9f, false);
        }
    }
    return m;
}

// ---- percussion loops -----------------------------------------------------------------------------------
constexpr int kMaxLayers = 8, kLoopSteps = 64;
struct Layer
{
    int inst = 0; juce::uint32 seed = 1; juce::String path;       // path: a sample of your own instead of the instrument
    float vol = 0.7f, pan = 0, tune = 0, decay = 1, late = 0; bool on = true;
    float v[kLoopSteps] {};
};
struct LoopSpec
{
    std::vector<Layer> layers; int bars = 2, style = 0; float swing = 0.1f, human = 0.4f, room = 0.3f, dirt = 0.2f, tone = 0.5f, complexity = 0.6f; juce::uint32 seed = 1; juce::String name;
    juce::ValueTree toTree() const
    {
        juce::ValueTree t ("LOOPSPEC"); t.setProperty ("bars", bars, nullptr); t.setProperty ("style", style, nullptr); t.setProperty ("swing", swing, nullptr); t.setProperty ("human", human, nullptr); t.setProperty ("room", room, nullptr); t.setProperty ("dirt", dirt, nullptr); t.setProperty ("tone", tone, nullptr); t.setProperty ("complexity", complexity, nullptr); t.setProperty ("seed", (juce::int64) seed, nullptr); t.setProperty ("name", name, nullptr);
        for (auto& l : layers)
        {
            juce::ValueTree c ("LAYER"); c.setProperty ("inst", instruments()[(size_t) l.inst].id, nullptr); c.setProperty ("seed", (juce::int64) l.seed, nullptr); c.setProperty ("path", l.path, nullptr); c.setProperty ("vol", l.vol, nullptr); c.setProperty ("pan", l.pan, nullptr); c.setProperty ("tune", l.tune, nullptr); c.setProperty ("decay", l.decay, nullptr); c.setProperty ("late", l.late, nullptr); c.setProperty ("on", l.on, nullptr);
            juce::StringArray a; for (float x : l.v) a.add (juce::String (juce::roundToInt (x * 1000))); c.setProperty ("v", a.joinIntoString (","), nullptr); t.appendChild (c, nullptr);
        }
        return t;
    }
    static LoopSpec fromTree (const juce::ValueTree& t)
    {
        LoopSpec s; auto f = [] (const juce::ValueTree& q, const char* id, float d, float lo, float hi) { const float x = (float) q.getProperty (id, d); return std::isfinite (x) ? juce::jlimit (lo, hi, x) : d; };
        s.bars = juce::jlimit (1, 4, (int) t.getProperty ("bars", 2)); s.style = juce::jlimit (0, (int) styles().size() - 1, (int) t.getProperty ("style")); s.swing = f (t, "swing", 0, 0, 0.5f); s.human = f (t, "human", 0.4f, 0, 1); s.room = f (t, "room", 0.3f, 0, 1); s.dirt = f (t, "dirt", 0.2f, 0, 1); s.tone = f (t, "tone", 0.5f, 0, 1); s.complexity = f (t, "complexity", 0.6f, 0, 1); s.seed = (juce::uint32) (juce::int64) t.getProperty ("seed", 1); s.name = t.getProperty ("name").toString();
        for (const auto c : t) if (c.hasType ("LAYER") && (int) s.layers.size() < kMaxLayers)
        {
            Layer l; l.inst = instrumentIndex (c.getProperty ("inst").toString().toStdString()); l.seed = (juce::uint32) (juce::int64) c.getProperty ("seed", 1); l.path = c.getProperty ("path").toString(); l.vol = f (c, "vol", 0.7f, 0, 1); l.pan = f (c, "pan", 0, -1, 1); l.tune = f (c, "tune", 0, -24, 24); l.decay = f (c, "decay", 1, 0.2f, 3); l.late = f (c, "late", 0, -40, 40); l.on = (bool) c.getProperty ("on", true);
            const auto a = juce::StringArray::fromTokens (c.getProperty ("v").toString(), ",", ""); for (int i = 0; i < std::min (kLoopSteps, a.size()); ++i) l.v[i] = juce::jlimit (0.0f, 1.0f, (float) a[i].getIntValue() / 1000.0f); s.layers.push_back (l);
        }
        return s;
    }
};
// the rhythms percussionists actually play, each as one or more parts that fit together
struct Cell { const char* id; const char* parts; };      // "instrument=pattern|instrument=pattern"
inline const std::vector<Cell>& cells()
{
    static const std::vector<Cell> v = {
        { "shaker16", "shaker=XoxoXoxoXoxoXoxo" }, { "shaker8", "caxixi=x.X.x.X.x.X.x.X." }, { "tamb24", "tambourine=....X.......X..." }, { "tamb16", "tambourine=xoXoxoXoxoXoxoXo" },
        { "offbeat", "shaker=..X...X...X...X." }, { "tresillo", "woodblock=X..X..X.X..X..X." }, { "sonclave", "clave=X..X..X.....X.X......X.X..X....." }, { "rumba", "clave=X..X...X....X.X......X.X...X...." }, { "bossa", "rim=X..X..X...X..X..|agogo=..x..x.....x..x." },
        { "conga", "congaslap=....X.......X...|conga=......x.x.....xx|tumba=.......o.......X" }, { "cascara", "timbale=X.x.xx.xx.x.xx.x" }, { "bongoroll", "bongo=X.xxX.x.X.xxX.x.|bongolow=.x.....x.x.....x" }, { "cowbellriff", "cowbell=X..x..X..x..X.x." }, { "cowbell4", "cowbell=X...x...X...x..." },
        { "dembow", "timbale=...X..X....X..X.|conga=X.......x.......|tumba=....x.......x..x" }, { "guiro", "guiro=X...x.x.X...x.x." }, { "surdo", "surdo=o...X...o...X..x" }, { "logdrum", "logdrum=...X..X...x..X.x..x..X....X.x..." },
        { "djembe", "djembebass=X.....x.X.......|djembe=...xx..x..xx..x.|congaslap=....X.......X..x" }, { "bembe", "bell=X.x.xx.x.x.xX.x.|udu=x.....x...x....." }, { "cajon", "cajon=X..x..x.X.x.....|snap=....X.......X..." }, { "ride", "triangle=X...x..xX...x..x" }, { "trapperc", "woodblock=......x..x....x.|snap=........X......." }, { "sparse", "triangle=X...............|udu=......x......x.." },
    };
    return v;
}
inline LoopSpec makeLoop (int style, int bars, float complexity, juce::uint32 seed)
{
    const auto& st = styles()[(size_t) juce::jlimit (0, (int) styles().size() - 1, style)];
    pk::Rng r ((juce::uint64) seed * 0x9E3779B97F4A7C15ull + 77); LoopSpec s; s.style = style; s.bars = juce::jlimit (1, 4, bars); s.complexity = complexity; s.seed = seed;
    s.swing = r.in ({ st.swLo, st.swHi }); s.human = juce::jlimit (0.0f, 1.0f, st.human + 0.15f); s.room = juce::jlimit (0.05f, 0.7f, st.room * 1.2f); s.dirt = st.dirt * 0.7f; s.tone = juce::jlimit (0.0f, 1.0f, 0.5f + st.bright * 0.4f);
    s.name = juce::String (st.name) + " perc";
    const int total = s.bars * 16, want = juce::jlimit (2, kMaxLayers, 2 + (int) std::round (complexity * 5.0f));
    auto ids = splitText (st.cells, ',');
    for (size_t i = 1; i < ids.size(); ++i) if (r.next01() < 0.35f) std::swap (ids[i], ids[1 + (size_t) r.below ((int) ids.size() - 1)]);
    int taken[kLoopSteps] {};
    auto add = [&] (const std::string& inst, const std::string& pat, float vol) {
        if ((int) s.layers.size() >= want || pat.empty()) return;
        Layer l; l.inst = instrumentIndex (inst); l.seed = r.nextU32() | 1u; l.vol = vol; l.tune = (float) (r.below (5) - 2);
        const auto body = instruments()[(size_t) l.inst].body; const float wide = body == bShake ? 0.35f : 0.6f; l.pan = (s.layers.size() % 2 ? 1.0f : -1.0f) * wide * (0.35f + 0.65f * r.next01()); l.late = (r.next01() - 0.5f) * 10.0f * s.human;
        for (int i = 0; i < total; ++i)
        {
            const char c = pat[(size_t) i % pat.size()]; float x = c == 'X' ? 1.0f : c == 'x' ? 0.68f : c == 'o' ? 0.34f : 0.0f;
            const int bar = i / 16;
            // each time round a player leaves something out or slips something in, more so the more complex it is
            if (x > 0 && bar > 0 && c != 'X' && r.next01() < 0.12f * complexity) x = 0;
            if (x <= 0 && r.next01() < 0.09f * complexity * (bar % 2 ? 1.6f : 0.7f) && body != bMetal && taken[i] < 2) x = 0.25f + 0.25f * r.next01();
            // two parts landing together: the later one mostly makes way
            if (x > 0 && x < 0.9f && taken[i] >= 2 && r.next01() < 0.5f) x = 0;
            if (x > 0) { x = juce::jlimit (0.1f, 1.0f, x * (0.88f + 0.24f * r.next01())); if (body != bShake) ++taken[i]; }
            l.v[i] = x;
        }
        // the last bar answers: a short run into the top of the loop
        if (body == bSkin && s.bars > 1 && r.next01() < 0.35f + 0.5f * complexity) { const int from = total - 2 - r.below (4); for (int i = from; i < total; ++i) if (r.next01() < 0.75f) l.v[i] = 0.45f + 0.5f * (float) (i - from + 1) / (float) (total - from); }
        s.layers.push_back (l);
    };
    for (size_t k = 0; k < ids.size() && (int) s.layers.size() < want; ++k)
    {
        if (ids[k] == "euclid")
        {
            // k hits spread as evenly as they'll go round an uneven cycle, so the loop keeps shifting against the bar
            const auto pi = splitText (st.perc, ','); const int len[4] = { 16, 12, 10, 7 }, n = len[r.below (4)], h = 3 + r.below (std::max (1, n / 2 - 2)), rot = r.below (n); std::string p ((size_t) n, '.');
            for (int i = 0; i < n; ++i) if ((i * h) % n < h) p[(size_t) ((i + rot) % n)] = i == 0 ? 'X' : 'x';
            add (pi[(size_t) r.below ((int) pi.size())], p, 0.5f); continue;
        }
        for (auto& c : cells()) if (ids[k] == c.id) for (auto& part : splitText (c.parts, '|')) { const auto e = part.find ('='); const auto in = part.substr (0, e); const auto b = instruments()[(size_t) instrumentIndex (in)].body; add (in, part.substr (e + 1), b == bShake ? 0.42f : b == bMetal ? 0.4f : b == bWood ? 0.48f : 0.72f); }
    }
    // still room: more voices from the style's own percussion, answering what's there
    const auto more = splitText (st.perc, ',');
    for (int guard = 0; (int) s.layers.size() < want && guard < 12; ++guard)
    {
        const auto in = more[(size_t) guard % more.size()]; bool have = false; for (auto& l : s.layers) have = have || in == instruments()[(size_t) l.inst].id; if (have && guard < (int) more.size()) continue;
        const int cyc = r.next01() < 0.5f * complexity ? 12 : 16; std::string p ((size_t) cyc, '.'); const int hits = 2 + r.below (3 + (int) (3 * complexity)); for (int i = 0; i < hits; ++i) { const int at = r.below (cyc); p[(size_t) at] = taken[at] > 1 ? 'o' : 'x'; }
        add (in, p, 0.42f);
    }
    return s;
}
using ReadSample = std::function<Mono (const juce::String&)>;      // a file as mono at kMakeRate
using StrikeCache = std::map<juce::String, Mono>;                  // strokes already worked out, so an edit is quick to hear
inline juce::AudioBuffer<float> renderLoopSpec (const LoopSpec& s, double bpm, const ReadSample& read, StrikeCache* cache = nullptr)
{
    const double sr = kMakeRate, step = 15.0 / juce::jlimit (30.0, 300.0, bpm) * sr; const int total = s.bars * 16, n = std::max (64, (int) std::round (total * step));
    juce::AudioBuffer<float> b (2, n); b.clear(); float *bl = b.getWritePointer (0), *br = b.getWritePointer (1); StrikeCache here; auto& made = cache != nullptr ? *cache : here; if (made.size() > 400) made.clear();
    for (size_t li = 0; li < s.layers.size(); ++li)
    {
        const auto& l = s.layers[li]; if (! l.on || l.vol <= 0) continue;
        pk::Rng h ((juce::uint64) l.seed * 40503 + 9);
        // a few different strokes, soft and hard, taken in turn: no machine-gun repeats
        Mono takes[2][3]; const Mono own = l.path.isNotEmpty() && read ? read (l.path) : Mono();
        for (int hard = 0; hard < 2 && own.empty(); ++hard) for (int k = 0; k < 3; ++k) { const auto key = juce::String (l.inst) + "/" + juce::String (l.seed) + "/" + juce::String (hard * 3 + k) + "/" + juce::String (l.tune, 2) + "/" + juce::String (l.decay, 2); auto it = made.find (key); if (it == made.end()) it = made.emplace (key, strike (l.inst, l.seed, hard * 3 + k, hard ? 1.0f : 0.5f, l.tune, l.decay)).first; takes[hard][k] = it->second; }
        const float a = (l.pan + 1) * juce::MathConstants<float>::pi * 0.25f, gl = std::cos (a) * 1.414f, gr = std::sin (a) * 1.414f; const double ratio = std::pow (2.0, l.tune / 12.0);
        for (int i = 0; i < total; ++i)
        {
            const float v = l.v[i], wob = (h.next01() - 0.5f), pick = h.next01(); if (v <= 0) continue;
            const double at = (i + ((i & 1) ? s.swing : 0.0f)) * step + (l.late + wob * 14.0f * s.human) * 0.001 * sr; const float g = l.vol * v * v * 0.75f + l.vol * v * 0.25f;
            const Mono& x = own.empty() ? takes[v > 0.62f ? 1 : 0][(int) (pick * 2.99f)] : own; const int m = own.empty() ? (int) x.size() : (int) std::min ((double) x.size() / ratio * juce::jlimit (0.1f, 1.0f, l.decay), (double) n);
            int o = ((int) std::llround (at) % n + n) % n;
            for (int k = 0; k < m; ++k) { float q; if (own.empty()) q = x[(size_t) k]; else { const double p = k * ratio; const size_t j = (size_t) p; if (j + 1 >= x.size()) break; q = x[j] + (x[j + 1] - x[j]) * (float) (p - (double) j); if (m - k < 200) q *= (float) (m - k) / 200.0f; } bl[o] += q * g * gl; br[o] += q * g * gr; if (++o >= n) o = 0; }
        }
    }
    Style look = styles()[(size_t) s.style]; look.room = s.room; look.dirt = s.dirt; look.bright = (s.tone - 0.5f) * 2; look.crush *= 0.6f; look.vinyl = 0;
    const float top0 = b.getMagnitude (0, n); if (top0 > 1.0e-4f) b.applyGain (0.7f / top0);
    pk::Rng r (s.seed + 1); auto o = dress (b, look, r, 1, false, true); const float top = o.getMagnitude (0, n); if (top > 1.0e-4f) o.applyGain (0.85f / top); return o;
}

// ---- breaks ---------------------------------------------------------------------------------------------
// a drummer in a room: one kit, played with ghost notes and drag, recorded the way the style likes it
inline juce::AudioBuffer<float> makeBreak (int style, double bpm, int bars, juce::uint32 seed)
{
    Style st = styles()[(size_t) style]; pk::Rng r ((juce::uint64) seed * 0x9E3779B97F4A7C15ull + 4242); const double sr = kMakeRate, step = 15.0 / bpm * sr; const int total = bars * 16, n = (int) std::round (total * step);
    static const char* const lines[8] = {      // written for this plugin, in the manner of classic funk drumming
        "K=X.x.......xx....X.x......xx.....|S=....X..o.o..X..o....X..o.o..X.oo|H=x.x.x.x.x.x.x.x.|O=......................x.........", "K=X......x.xx.....X..x....x.x.....|S=....X..o....X..o....X.oo.o..X..o|H=xoxoxoxoxoxoxoxo|O=..............................x.",
        "K=X.x...x.....x...X.x....x........|S=....X..o.o.oX..o....X..o.o..X.X.|H=x.x.x.x.x.x.x.x.", "K=X..x..x...x.x...X..x....x..x....|S=.o..X..o.o..X.o..o..X..o.oo.X.oo|H=x.xxx.xxx.xxx.xx|O=......x.........",
        "K=X.....x.x.x.....X.....x..xx.....|S=....X..o.o..X..o....X.o..o..X..x|R=x.x.x.x.x.x.x.x.", "K=X.x.....x.x.....X.x....x..x..x..|S=....X.......X..o....X..o....X.xx|H=x.x.x.x.x.x.x.x.|O=......x...............x.........",
        "K=X..x...x..x.....X..x...x.x......|S=....X.o..o..X..o..o.X....o.oX..o|H=x.x.x.x.x.x.x.x.|T=............................x.x.", "K=X.........x..x..X.x.......x.....|S=....X..o.o..X.o..o..X..o.o.oX...|R=X.xxX.xxX.xxX.xx" };
    std::string line[5]; const char* order = "KSHOR"; for (auto& p : splitText (lines[r.below (8)], '|')) { const char* q = std::strchr (order, p[0]); if (q) line[q - order] = p.substr (2); }
    juce::AudioBuffer<float> mix (2, n); mix.clear();
    const bool machine = st.hat <= 1; Style dry = st; dry.kicks = machine ? st.kicks : "9,8"; dry.snares = machine ? st.snares : "6,3"; if (dry.kickLen > 1) dry.kickLen = 0.9f;
    const auto kick = breed (dry, false, r), snare = breed (dry, true, r); juce::AudioBuffer<float> ks = renderDesign (kick), ss[2] = { renderDesign (snare), {} }; { Design g = snare; g.p[sSnapLev] *= 0.4f; for (auto& q : g.env[1].p) q.ms *= 0.6f; g.p[sNoise] = std::min (1.0f, g.p[sNoise] * 1.15f); ss[1] = renderDesign (g); }
    Mono hh[4], oh = makeCymbal (r, machine ? st.hat : 2, 0.2f, st.bright), rd = makeCymbal (r, 2, 0.5f, -0.2f); for (auto& h : hh) h = makeCymbal (r, machine ? st.hat : 2, 0.02f + 0.018f * r.next01(), st.bright);
    const float human = 0.3f + 0.7f * st.human, sw = r.in ({ st.swLo, st.swHi }) * 0.8f;
    auto put = [&] (const float* L, const float* R, int m, double at, float g, float pan) { int o = ((int) std::llround (at) % n + n) % n; const float a = (pan + 1) * juce::MathConstants<float>::pi * 0.25f, gl = std::cos (a) * 1.414f * g, gr = std::sin (a) * 1.414f * g; for (int k = 0; k < std::min (m, n); ++k) { mix.addSample (0, o, L[k] * gl); mix.addSample (1, o, R[k] * gr); if (++o >= n) o = 0; } };
    for (int i = 0; i < total; ++i)
    {
        const double base = (i + ((i & 1) ? sw : 0.0f)) * step; auto ms = [&] (float push) { return base + (push + (r.next01() - 0.5f) * 9.0f * human) * 0.001 * sr; };
        const bool turn = i >= total - 4 && bars > 1;
        for (int v = 0; v < 5; ++v)
        {
            if (line[v].empty()) continue; char c = line[v][(size_t) i % line[v].size()]; if (turn && v == 1 && c == '.' && r.next01() < 0.4f) c = 'x'; if (i >= 32 && c == 'o' && r.next01() < 0.3f) c = '.'; if (c == '.') continue;
            const float g = (c == 'X' ? 1.0f : c == 'x' ? 0.72f : 0.24f) * (0.88f + 0.2f * r.next01());
            if (v == 0) put (ks.getReadPointer (0), ks.getReadPointer (1), ks.getNumSamples(), ms (0), 0.9f * g, 0);
            else if (v == 1) { auto& s = ss[g < 0.4f ? 1 : 0]; put (s.getReadPointer (0), s.getReadPointer (1), s.getNumSamples(), ms (st.snareMs), 0.85f * g, 0.08f); }
            else if (v == 2) { auto& h = hh[r.below (4)]; put (h.data(), h.data(), (int) h.size(), ms (st.hatMs), 0.3f * g * ((i & 3) == 0 ? 1.1f : 0.8f), -0.3f); }
            else if (v == 3) put (oh.data(), oh.data(), (int) oh.size(), ms (st.hatMs), 0.3f * g, -0.3f);
            else put (rd.data(), rd.data(), (int) rd.size(), ms (st.hatMs), 0.26f * g, 0.35f);
        }
    }
    // squash it the way a break off a record is squashed: hits glued, room pulled up
    st.room = std::max (st.room, 0.18f); st.dirt = std::max (st.dirt, 0.3f); auto o = dress (mix, st, r, 1.2f, false, true); float e = 0; const float at = 1 - std::exp (-1.0f / (0.004f * (float) sr)), rl = 1 - std::exp (-1.0f / (0.09f * (float) sr));
    for (int pass = 0; pass < 2; ++pass) for (int i = 0; i < n; ++i) { const float p = std::max (std::abs (o.getSample (0, i)), std::abs (o.getSample (1, i))); e += (p - e) * (p > e ? at : rl); if (pass) { const float g = e > 0.25f ? std::pow (0.25f / e, 0.55f) : 1.0f; o.setSample (0, i, o.getSample (0, i) * g); o.setSample (1, i, o.getSample (1, i) * g); } }
    const float top = o.getMagnitude (0, n); if (top > 0) o.applyGain (0.93f / top);
    return o;
}
} // namespace pkit
