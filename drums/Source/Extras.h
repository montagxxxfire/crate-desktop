// Crate Kick and Crate Snare - layers that come with the plug-in. Each is worked out from scratch, so no samples ship with it.
#pragma once
#include "Produced.h"

namespace drum
{
using Audio = std::shared_ptr<const juce::AudioBuffer<float>>;
constexpr double kRate = pkit::kDesignRate;

struct Extra { juce::String name; bool kick, snare; int flavour = 0, seed = 0; };      // flavour: a whole studio drum from Produced.h
inline const std::vector<Extra>& extras()
{
    static const std::vector<Extra> v = [] { std::vector<Extra> e = {
        { "Felt beater", true, false }, { "Plastic beater", true, false }, { "Wood knock", true, true }, { "Box thump", true, false }, { "Tape crunch", true, true },
        { "Sub drop", true, false }, { "Room thud", true, false }, { "Rumble tail", true, false }, { "Skin slap", true, true }, { "Air burst", true, true },
        { "Stick crack", false, true }, { "Rimshot", true, true }, { "Hand claps", false, true }, { "Shell ring", false, true }, { "Wire buzz", false, true },
        { "Steel plate", true, true }, { "Glass tick", false, true }, { "Gated room", false, true }, { "Paper tear", false, true }, { "Pressure hiss", false, true } };
        for (int f = 1; f < pkit::kNumFlavours; ++f) for (int k = 1; k <= 6; ++k) { e.push_back ({ juce::String (pkit::flavourName (f)) + " kick " + juce::String (k), true, false, f, k }); e.push_back ({ juce::String (pkit::flavourName (f)) + " snare " + juce::String (k), false, true, f, k }); }
        return e; }();
    return v;
}

inline Audio makeExtra (const juce::String& name)
{
    for (auto& e : extras()) if (e.flavour > 0 && e.name == name) return std::make_shared<juce::AudioBuffer<float>> (pkit::producedHit (e.flavour, e.kick ? pk::Kick : pk::Snare, (juce::uint64) e.seed));
    const float sr = (float) kRate;
    struct Part { float t0, atk, dec, lo, hi, gain, hz, hz2, sweep; };      // noise between lo and hi (hz 0), or a tone that slides from hz to hz2
    std::vector<Part> ps; float len = 0.3f, drive = 0, room = 0; bool wide = false;
    auto noise = [&] (float t, float atk, float dec, float lo, float hi, float g) { ps.push_back ({ t, atk, dec, lo, hi, g, 0, 0, 0 }); };
    auto tone = [&] (float t, float dec, float hz, float hz2, float sweep, float g) { ps.push_back ({ t, 0.0004f, dec, 0, 0, g, hz, hz2, sweep }); };
    if      (name == "Felt beater")    { noise (0, 0.0015f, 0.011f, 300, 2600, 1.2f); tone (0, 0.014f, 420, 210, 0.006f, 0.8f); len = 0.08f; }
    else if (name == "Plastic beater") { noise (0, 0.0002f, 0.005f, 1800, 9000, 1.3f); tone (0, 0.007f, 2400, 1500, 0.003f, 0.6f); tone (0, 0.012f, 560, 340, 0.005f, 0.6f); len = 0.06f; }
    else if (name == "Wood knock")     { tone (0, 0.022f, 790, 740, 0.01f, 1); tone (0, 0.014f, 1310, 1290, 0.01f, 0.6f); tone (0, 0.008f, 2260, 2240, 0.01f, 0.35f); noise (0, 0.0002f, 0.003f, 2000, 8000, 0.5f); len = 0.12f; }
    else if (name == "Box thump")      { tone (0, 0.045f, 230, 128, 0.012f, 1); tone (0, 0.03f, 345, 300, 0.02f, 0.45f); noise (0, 0.001f, 0.02f, 200, 1400, 0.8f); len = 0.2f; drive = 0.3f; }
    else if (name == "Tape crunch")    { noise (0, 0.0005f, 0.028f, 500, 5200, 1.3f); tone (0, 0.03f, 310, 160, 0.01f, 0.7f); len = 0.16f; drive = 0.9f; }
    else if (name == "Sub drop")       { tone (0, 0.34f, 92, 38, 0.11f, 1); len = 0.9f; drive = 0.12f; }
    else if (name == "Room thud")      { tone (0, 0.04f, 150, 88, 0.02f, 0.8f); noise (0, 0.001f, 0.012f, 200, 2200, 0.8f); len = 0.38f; room = 0.9f; wide = true; }
    else if (name == "Rumble tail")    { noise (0.05f, 0.05f, 0.24f, 38, 150, 3.6f); noise (0.05f, 0.05f, 0.14f, 150, 420, 0.5f); len = 0.75f; drive = 0.7f; }
    else if (name == "Skin slap")      { noise (0, 0.0003f, 0.013f, 700, 4800, 1.2f); tone (0, 0.035f, 410, 250, 0.008f, 0.9f); tone (0, 0.022f, 655, 610, 0.01f, 0.35f); len = 0.14f; }
    else if (name == "Air burst")      { noise (0, 0.0004f, 0.035f, 7000, 19000, 1.5f); len = 0.18f; wide = true; }
    else if (name == "Stick crack")    { noise (0, 0.0001f, 0.0045f, 2500, 13000, 1.6f); tone (0, 0.009f, 1780, 1650, 0.004f, 0.8f); tone (0, 0.02f, 905, 860, 0.01f, 0.5f); len = 0.09f; drive = 0.35f; }
    else if (name == "Rimshot")        { tone (0, 0.02f, 1690, 1660, 0.01f, 0.8f); tone (0, 0.028f, 478, 465, 0.01f, 0.8f); tone (0, 0.011f, 2950, 2930, 0.01f, 0.4f); noise (0, 0.0001f, 0.004f, 3000, 12000, 0.8f); len = 0.13f; drive = 0.3f; }
    else if (name == "Hand claps")     { for (float t : { 0.0f, 0.0104f, 0.0213f }) noise (t, 0.0003f, 0.0055f, 900, 6500, 1.2f); noise (0.0298f, 0.0005f, 0.062f, 950, 7200, 1.1f); len = 0.3f; wide = true; }
    else if (name == "Shell ring")     { tone (0, 0.16f, 418, 412, 0.02f, 1); tone (0, 0.11f, 692, 688, 0.02f, 0.5f); tone (0, 0.07f, 1046, 1042, 0.02f, 0.3f); len = 0.5f; }
    else if (name == "Wire buzz")      { for (int i = 0; i < 12; ++i) { const float t = 0.0045f * (float) i + 0.00035f * (float) (i * i); noise (t, 0.0002f, 0.004f, 2600, 11000, 1.0f * std::pow (0.84f, (float) i)); } noise (0, 0.002f, 0.09f, 3200, 12000, 0.35f); len = 0.3f; wide = true; }
    else if (name == "Steel plate")    { const float h[6] = { 920, 1364, 1966, 2641, 3698, 5120 }; for (int i = 0; i < 6; ++i) tone (0, 0.085f / (1.0f + 0.5f * (float) i), h[i] * 1.03f, h[i], 0.006f, 0.9f / (1.0f + 0.4f * (float) i)); noise (0, 0.0001f, 0.003f, 3000, 15000, 0.9f); len = 0.3f; drive = 0.25f; }
    else if (name == "Glass tick")     { tone (0, 0.024f, 4120, 4100, 0.01f, 0.9f); tone (0, 0.017f, 6330, 6300, 0.01f, 0.7f); tone (0, 0.01f, 9180, 9150, 0.01f, 0.5f); len = 0.12f; }
    else if (name == "Gated room")     { noise (0, 0.0005f, 0.02f, 500, 7000, 1.2f); tone (0, 0.03f, 240, 190, 0.01f, 0.5f); len = 0.24f; room = 1; wide = true; }
    else if (name == "Paper tear")     { for (int i = 0; i < 26; ++i) { const float u = (float) i / 26.0f, t = 0.085f * u * (0.8f + 0.2f * std::sin (41.0f * u)); noise (t, 0.0001f, 0.0016f, 1800, 14000, 1.2f * (1.0f - 0.75f * u) * (0.55f + 0.45f * std::sin (97.0f * u + 1.0f))); } len = 0.15f; drive = 0.4f; wide = true; }
    else if (name == "Pressure hiss")  { noise (0, 0.0002f, 0.01f, 3500, 16000, 1); noise (0.012f, 0.018f, 0.05f, 4200, 15000, 1.0f); len = 0.24f; wide = true; }
    else return {};

    const int n = (int) (len * sr); auto b = std::make_shared<juce::AudioBuffer<float>> (2, n); b->clear();
    for (size_t k = 0; k < ps.size(); ++k)
    {
        const auto& q = ps[k]; const int at = (int) (q.t0 * sr); double ph = 0;
        for (int c = 0; c < 2; ++c)
        {
            if (c == 1 && ! (wide && q.hz == 0)) { b->addFrom (1, 0, *b, 0, 0, 0); continue; }
            pk::Noise nz; nz.s = 0x1F123BB5u + (juce::uint32) k * 7919u + (juce::uint32) c * 104729u; pk::Biquad h1, h2, l1, l2;
            if (q.hz == 0) { h1.set (pk::Biquad::HighPass, q.lo, 0.7f, sr); h2.set (pk::Biquad::HighPass, q.lo, 0.7f, sr); l1.set (pk::Biquad::LowPass, q.hi, 0.7f, sr); l2.set (pk::Biquad::LowPass, q.hi, 0.7f, sr); }
            for (int i = at; i < n; ++i)
            {
                const float t = (float) (i - at) / sr, e = std::min (1.0f, t / q.atk) * std::exp (-std::max (0.0f, t - q.atk) / q.dec); float s;
                if (q.hz == 0) s = l2.process (l1.process (h2.process (h1.process (nz.next())))) * 2.0f;
                else { ph += (q.hz2 + (q.hz - q.hz2) * std::exp (-t / q.sweep)) / sr; ph -= std::floor (ph); s = std::sin (pk::kTwoPi * (float) ph); }
                b->addSample (c, i, s * e * q.gain);
                if (! (wide && q.hz == 0)) b->addSample (1, i, s * e * q.gain);
            }
        }
    }
    if (room > 0)
    {
        // a small bright room, shut off before the end
        static const float ms[6] = { 8.7f, 11.3f, 14.9f, 18.1f, 23.3f, 29.7f }; std::vector<float> d[6]; int w[6] = {}; float lp[6] = {};
        for (int k = 0; k < 6; ++k) d[k].assign ((size_t) (ms[k] * 0.001f * sr), 0.0f);
        for (int i = 0; i < n; ++i)
        {
            const float in = 0.5f * (b->getSample (0, i) + b->getSample (1, i)); float o[6], sum = 0;
            for (int k = 0; k < 6; ++k) { lp[k] += (d[k][(size_t) w[k]] - lp[k]) * 0.5f; o[k] = lp[k]; sum += o[k]; }
            for (int k = 0; k < 6; ++k) { d[k][(size_t) w[k]] = (k & 1 ? -in : in) * 0.6f + (o[k] - sum / 3.0f) * 0.84f; if (++w[k] >= (int) d[k].size()) w[k] = 0; }
            const float g = room * juce::jlimit (0.0f, 1.0f, (float) (n - i) / (0.06f * sr));
            b->addSample (0, i, (o[0] + o[2] - o[4]) * g); b->addSample (1, i, (o[1] - o[3] + o[5]) * g);
        }
    }
    for (int c = 0; c < 2; ++c) { float* x = b->getWritePointer (c); for (int i = 0; i < n; ++i) { if (drive > 0) x[i] = std::tanh (x[i] * (1.0f + 5.0f * drive)); x[i] *= std::min (1.0f, (float) (n - i) / (0.006f * sr)); } }
    b->applyGain (0.89f / std::max (1.0e-6f, b->getMagnitude (0, n)));
    return b;
}
} // namespace drum
