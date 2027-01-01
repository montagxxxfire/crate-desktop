// PocketKit - the kick and snare designers: drawable curves in, a finished drum hit out.
//   Kick:  a sine whose pitch and volume follow curves you draw, harmonics, a click layer, low boost and drive.
//   Snare: a two-tone body with its own curves, a noise layer with its own curve and filters, a snap layer,
//          wire rattle and drive.
#pragma once
#include <JuceHeader.h>
#include "DrumEngine.h"

namespace pkit
{
struct EnvPoint { float ms, v, curve; };      // curve bends the line from this point to the next, -1..1

struct Env
{
    std::vector<EnvPoint> p;
    // position along a bent line, 0..1 in and out
    static float bend (float u, float c)
    {
        if (std::abs (c) < 0.01f) return u;
        const float k = c * 7.0f;
        return (1.0f - std::exp (-k * u)) / (1.0f - std::exp (-k));
    }
    float at (float ms) const
    {
        if (p.empty()) return 0.0f;
        if (ms <= p.front().ms) return p.front().v;
        for (size_t i = 0; i + 1 < p.size(); ++i)
            if (ms < p[i + 1].ms)
                return p[i].v + (p[i + 1].v - p[i].v) * bend ((ms - p[i].ms) / std::max (0.001f, p[i + 1].ms - p[i].ms), p[i].curve);
        return p.back().v;
    }
};

struct DesignParam { const char* id; const char* name; float lo, hi, def; const char* unit; float mid; };   // mid: value at the middle of the knob (0 = straight)

enum KickP { kLen, kH2, kH3, kH4, kHDec, kPhase, kClickType, kClickLev, kClickPitch, kClickDec, kClickHP, kLow, kTone, kDriveType, kDrive, kLevel, kNumKickP };
enum SnareP { sLen, sBody, sRatio, sTone2, sNoise, sLP, sHP, sRing, sWires, sWidth, sSnapType, sSnapLev, sSnapPitch, sSnapDec, sDriveType, sDrive, sLevel, sCrack, sCrackHz, sTail, sTailLen, kNumSnareP };
constexpr int kMaxDesignP = 21;

inline const DesignParam* designParams (bool snare)
{
    static const DesignParam k[kNumKickP] = {
        { "len", "Length", 80, 2000, 500, "ms", 500 }, { "h2", "2nd harm.", 0, 1, 0, "%", 0 }, { "h3", "3rd harm.", 0, 1, 0, "%", 0 }, { "h4", "4th harm.", 0, 1, 0, "%", 0 },
        { "hdec", "Harm. decay", 0.05f, 1, 0.4f, "%", 0 }, { "phase", "Phase", 0, 1, 0, "deg", 0 },
        { "ctype", "Click", 0, 4, 1, "click", 0 }, { "clev", "Click level", 0, 1, 0.35f, "%", 0 }, { "cpitch", "Click pitch", -24, 24, 0, "st", 0 }, { "cdec", "Click decay", 1, 120, 12, "ms", 20 }, { "chp", "Click low cut", 20, 8000, 400, "Hz", 500 },
        { "low", "Low boost", 0, 9, 0, "dB", 0 }, { "tone", "Brightness", 200, 20000, 20000, "Hz", 3000 }, { "dtype", "Drive type", 0, 2, 0, "drive", 0 }, { "drive", "Drive", 0, 1, 0.15f, "%", 0 }, { "level", "Level", -24, 0, 0, "dB", 0 } };
    static const DesignParam s[kNumSnareP] = {
        { "len", "Length", 60, 1500, 320, "ms", 400 }, { "body", "Body", 0, 1, 0.7f, "%", 0 }, { "ratio", "Tone 2 ratio", 1.2f, 3, 1.78f, "x", 0 }, { "tone2", "Tone 2", 0, 1, 0.5f, "%", 0 },
        { "noise", "Noise", 0, 1, 0.65f, "%", 0 }, { "lp", "Noise high cut", 1500, 20000, 12000, "Hz", 7000 }, { "hp", "Noise low cut", 100, 8000, 1200, "Hz", 1200 }, { "ring", "Noise ring", 0, 1, 0.15f, "%", 0 },
        { "wires", "Wires", 0, 1, 0.2f, "%", 0 }, { "width", "Noise width", 0, 1, 0.3f, "%", 0 },
        { "ctype", "Snap", 0, 4, 1, "click", 0 }, { "clev", "Snap level", 0, 1, 0.35f, "%", 0 }, { "cpitch", "Snap pitch", -24, 24, 0, "st", 0 }, { "cdec", "Snap decay", 1, 120, 8, "ms", 20 },
        { "dtype", "Drive type", 0, 2, 0, "drive", 0 }, { "drive", "Drive", 0, 1, 0.15f, "%", 0 }, { "level", "Level", -24, 0, 0, "dB", 0 },
        // crack: a short ring of struck metal. tail: a room that is cut off dead, the way drum and bass snares breathe out
        { "crack", "Crack", 0, 1, 0, "%", 0 }, { "crackhz", "Crack pitch", 400, 4000, 1100, "Hz", 1200 }, { "tail", "Tail", 0, 1, 0, "%", 0 }, { "taillen", "Tail length", 40, 600, 160, "ms", 180 } };
    return snare ? s : k;
}
inline int numDesignParams (bool snare) { return snare ? (int) kNumSnareP : (int) kNumKickP; }
inline const char* clickName (int i) { static const char* n[5] = { "Tick", "Beater", "Thock", "Noise", "Sample" }; return n[juce::jlimit (0, 4, i)]; }
inline const char* driveName (int i) { static const char* n[3] = { "Warm", "Hard", "Fold" }; return n[juce::jlimit (0, 2, i)]; }

inline juce::String noteName (float hz, bool cents = true)
{
    if (hz <= 0) return {};
    const float m = 69.0f + 12.0f * std::log2 (hz / 440.0f);
    const int n = (int) std::round (m), c = (int) std::round ((m - (float) n) * 100.0f);
    return juce::MidiMessage::getMidiNoteName (n, true, true, 3) + (cents && c != 0 ? (c > 0 ? " +" : " ") + juce::String (c) : juce::String());
}

struct Design
{
    bool snare = false;
    juce::String name;
    Env env[3];                    // kick: pitch (Hz), volume. snare: body pitch (Hz), body volume, noise volume
    float p[kMaxDesignP] {};
    juce::String clickPath;        // for the "Sample" click
    static int numEnvs (bool snare) { return snare ? 3 : 2; }

    juce::ValueTree toTree() const
    {
        juce::ValueTree t (snare ? "SNARE" : "KICK");
        t.setProperty ("name", name, nullptr);
        t.setProperty ("click", clickPath, nullptr);
        for (int i = 0; i < numDesignParams (snare); ++i) t.setProperty (designParams (snare)[i].id, p[i], nullptr);
        for (int e = 0; e < numEnvs (snare); ++e)
        {
            juce::StringArray a;
            for (auto& q : env[e].p) a.add (juce::String (q.ms, 3) + "," + juce::String (q.v, 5) + "," + juce::String (q.curve, 3));
            t.setProperty ("env" + juce::String (e), a.joinIntoString (";"), nullptr);
        }
        return t;
    }
    static Design fromTree (const juce::ValueTree& t, const Design& fallback)
    {
        Design d = fallback;
        if (! t.isValid()) return d;
        d.name = t.getProperty ("name", d.name).toString();
        d.clickPath = t.getProperty ("click").toString();
        for (int i = 0; i < numDesignParams (d.snare); ++i)
        {
            const auto& s = designParams (d.snare)[i];
            const float v = (float) t.getProperty (s.id, d.p[i]);
            d.p[i] = std::isfinite (v) ? juce::jlimit (s.lo, s.hi, v) : s.def;
        }
        for (int e = 0; e < numEnvs (d.snare); ++e)
        {
            Env n;
            for (auto& s : juce::StringArray::fromTokens (t.getProperty ("env" + juce::String (e)).toString(), ";", ""))
            {
                auto q = juce::StringArray::fromTokens (s, ",", "");
                if (q.size() < 3 || n.p.size() >= 16) continue;
                const bool pitch = e == 0;
                const float ms = juce::jlimit (0.0f, 3000.0f, q[0].getFloatValue()), v = juce::jlimit (pitch ? 20.0f : 0.0f, pitch ? 12000.0f : 1.0f, q[1].getFloatValue());
                if (! n.p.empty() && ms < n.p.back().ms) continue;
                n.p.push_back ({ ms, v, juce::jlimit (-1.0f, 1.0f, q[2].getFloatValue()) });
            }
            if (n.p.size() >= 2) d.env[e] = n;
        }
        return d;
    }
    float tailHz() const { return env[0].p.empty() ? 50.0f : env[0].p.back().v; }
    // move the whole pitch curve so that it settles on this pitch
    void setTail (float hz)
    {
        const float r = hz / std::max (1.0f, tailHz());
        for (auto& q : env[0].p) q.v = juce::jlimit (20.0f, 12000.0f, q.v * r);
    }
};

// ---- presets --------------------------------------------------------------------------------------------
inline Design makeKick (const char* name, std::vector<EnvPoint> pitch, std::vector<EnvPoint> amp, std::initializer_list<std::pair<int, float>> ps)
{
    Design d; d.name = name; d.env[0].p = std::move (pitch); d.env[1].p = std::move (amp);
    for (int i = 0; i < kNumKickP; ++i) d.p[i] = designParams (false)[i].def;
    d.p[kLen] = d.env[1].p.back().ms;
    for (auto& q : ps) d.p[q.first] = q.second;
    return d;
}
inline Design makeSnare (const char* name, std::vector<EnvPoint> pitch, std::vector<EnvPoint> body, std::vector<EnvPoint> noise, std::initializer_list<std::pair<int, float>> ps)
{
    Design d; d.snare = true; d.name = name; d.env[0].p = std::move (pitch); d.env[1].p = std::move (body); d.env[2].p = std::move (noise);
    for (int i = 0; i < kNumSnareP; ++i) d.p[i] = designParams (true)[i].def;
    d.p[sLen] = std::max (d.env[1].p.back().ms, d.env[2].p.back().ms);
    for (auto& q : ps) d.p[q.first] = q.second;
    return d;
}
// 2.2's neuro sounds held flat and then stopped, pushed hard into the drive, which is what made them sound like a machine.
// Here they fall away like a struck drum, with the tone further back and far less drive
inline std::vector<Design> eased (std::vector<Design> v, bool snare)
{
    for (size_t k = 10; k < v.size(); ++k)
    {
        auto& d = v[k]; for (int e = 1; e < Design::numEnvs (snare); ++e) { auto& p = d.env[e].p; const float end = p.back().ms; for (size_t i = 0; i < p.size(); ++i) { auto& q = p[i]; if (q.v > 0 && q.ms > 3) q.v *= std::exp (-1.5f * q.ms / end); q.curve = juce::jlimit (-1.0f, 1.0f, q.curve + 0.35f); } }
        if (snare) { d.p[sBody] *= 0.62f; d.p[sDrive] *= 0.4f; d.p[sHP] *= 0.6f; d.p[sSnapLev] = std::min (1.0f, d.p[sSnapLev] * 1.3f); d.p[sWires] = std::max (d.p[sWires], 0.2f); } else { d.p[kDrive] *= 0.45f; d.p[kClickLev] = std::min (1.0f, d.p[kClickLev] * 1.35f); }
    }
    return v;
}
inline const std::vector<Design>& kickPresets()
{
    static const std::vector<Design> v = eased ({
        makeKick ("Punchy house", { { 0, 1400, 0.9f }, { 12, 260, 0.7f }, { 70, 62, 0.6f }, { 380, 49, 0 } }, { { 0, 1, 0 }, { 90, 0.92f, 0.1f }, { 380, 0, 0 } }, { { kClickLev, 0.35f }, { kDrive, 0.2f } }),
        makeKick ("Deep and round", { { 0, 420, 0.8f }, { 30, 95, 0.7f }, { 120, 50, 0.4f }, { 520, 43.65f, 0 } }, { { 0, 0.9f, 0 }, { 25, 1, 0 }, { 200, 0.75f, 0.2f }, { 520, 0, 0 } }, { { kClickLev, 0.12f }, { kClickType, 1 }, { kDrive, 0.1f }, { kLow, 2 } }),
        makeKick ("Long 808", { { 0, 380, 0.9f }, { 22, 80, 0.7f }, { 90, 46.25f, 0 }, { 1400, 43.65f, 0 } }, { { 0, 1, 0 }, { 120, 0.9f, 0.3f }, { 1400, 0, 0 } }, { { kClickLev, 0.18f }, { kClickType, 0 }, { kH2, 0.12f }, { kHDec, 0.8f }, { kDrive, 0.3f } }),
        makeKick ("Trap knock", { { 0, 2600, 0.95f }, { 8, 420, 0.8f }, { 55, 70, 0.6f }, { 600, 46.25f, 0 } }, { { 0, 1, 0 }, { 60, 0.85f, 0.4f }, { 600, 0, 0 } }, { { kClickLev, 0.5f }, { kClickType, 2 }, { kDrive, 0.4f }, { kH2, 0.2f }, { kHDec, 0.25f } }),
        makeKick ("Techno thump", { { 0, 900, 0.85f }, { 18, 180, 0.8f }, { 80, 55, 0.3f }, { 420, 51.91f, 0 } }, { { 0, 1, 0 }, { 130, 0.95f, -0.2f }, { 420, 0, 0 } }, { { kClickLev, 0.28f }, { kClickType, 3 }, { kDrive, 0.5f }, { kDriveType, 0 }, { kH2, 0.15f } }),
        makeKick ("Rumble", { { 0, 700, 0.9f }, { 20, 120, 0.8f }, { 100, 48, 0 }, { 900, 41.2f, 0 } }, { { 0, 1, 0 }, { 90, 0.8f, 0 }, { 150, 0.42f, 0 }, { 480, 0.5f, 0.1f }, { 900, 0, 0 } }, { { kClickLev, 0.2f }, { kDrive, 0.6f }, { kTone, 5000 }, { kLow, 3 } }),
        makeKick ("Hard fold", { { 0, 3000, 0.8f }, { 25, 520, 0.7f }, { 140, 110, 0.5f }, { 450, 55, 0 } }, { { 0, 1, 0 }, { 250, 0.95f, -0.3f }, { 450, 0, 0 } }, { { kClickLev, 0.3f }, { kDriveType, 2 }, { kDrive, 0.6f }, { kH2, 0.2f }, { kH3, 0.15f } }),
        makeKick ("Tight DnB", { { 0, 1900, 0.9f }, { 10, 300, 0.7f }, { 50, 82, 0.5f }, { 220, 58.27f, 0 } }, { { 0, 1, 0 }, { 70, 0.9f, 0.1f }, { 220, 0, 0 } }, { { kClickLev, 0.45f }, { kClickType, 1 }, { kDrive, 0.3f } }),
        makeKick ("Dusty boom bap", { { 0, 520, 0.8f }, { 22, 130, 0.6f }, { 90, 68, 0.4f }, { 260, 58, 0 } }, { { 0, 1, 0 }, { 60, 0.7f, 0.4f }, { 260, 0, 0 } }, { { kClickLev, 0.4f }, { kClickType, 1 }, { kDrive, 0.45f }, { kTone, 3800 }, { kDriveType, 1 } }),
        makeKick ("Acoustic", { { 0, 260, 0.7f }, { 25, 92, 0.6f }, { 100, 66, 0.3f }, { 320, 60, 0 } }, { { 0, 0.85f, 0 }, { 8, 1, 0.6f }, { 90, 0.35f, 0.5f }, { 320, 0, 0 } }, { { kClickLev, 0.55f }, { kClickType, 1 }, { kClickDec, 18 }, { kH2, 0.25f }, { kH3, 0.1f }, { kHDec, 0.3f }, { kDrive, 0.1f } }),
        // ---- neurofunk and modern drum and bass: short, tuned, and all front. They leave the low end to the bass
        makeKick ("Neuro punch", { { 0, 2400, 0.95f }, { 7, 420, 0.8f }, { 30, 128, 0.6f }, { 90, 72, 0.3f }, { 190, 55, 0 } }, { { 0, 1, 0 }, { 62, 0.96f, -0.2f }, { 110, 0.5f, 0.3f }, { 190, 0, 0 } }, { { kClickLev, 0.5f }, { kClickType, 1 }, { kClickDec, 7 }, { kClickHP, 1800 }, { kDriveType, 1 }, { kDrive, 0.42f }, { kH2, 0.18f }, { kHDec, 0.2f } }),
        makeKick ("Ram", { { 0, 1500, 0.9f }, { 10, 330, 0.7f }, { 45, 105, 0.5f }, { 240, 51.91f, 0 } }, { { 0, 1, 0 }, { 105, 1, -0.3f }, { 150, 0.55f, 0.2f }, { 240, 0, 0 } }, { { kClickLev, 0.42f }, { kClickType, 2 }, { kClickDec, 9 }, { kClickPitch, 4 }, { kDriveType, 1 }, { kDrive, 0.6f }, { kLow, 2.5f } }),
        makeKick ("Short fuse", { { 0, 3200, 0.95f }, { 5, 560, 0.85f }, { 22, 150, 0.6f }, { 120, 61.74f, 0 } }, { { 0, 1, 0 }, { 48, 0.9f, 0 }, { 120, 0, 0 } }, { { kClickLev, 0.62f }, { kClickType, 0 }, { kClickDec, 4 }, { kClickHP, 2500 }, { kDrive, 0.5f }, { kH3, 0.12f }, { kHDec, 0.15f } }),
        makeKick ("Iron lung", { { 0, 900, 0.85f }, { 16, 210, 0.7f }, { 60, 88, 0.4f }, { 300, 48.99f, 0 } }, { { 0, 1, 0 }, { 80, 0.9f, 0 }, { 130, 0.6f, 0 }, { 200, 0.55f, -0.2f }, { 300, 0, 0 } }, { { kClickLev, 0.35f }, { kClickType, 3 }, { kClickDec, 14 }, { kDriveType, 2 }, { kDrive, 0.38f }, { kTone, 9000 }, { kLow, 3 } }),
        makeKick ("Flat hammer", { { 0, 2000, 0.9f }, { 9, 260, 0.7f }, { 40, 118, 0.2f }, { 170, 65.41f, 0 } }, { { 0, 1, 0 }, { 95, 1, 0 }, { 104, 0.3f, 0.3f }, { 170, 0, 0 } }, { { kClickLev, 0.48f }, { kClickType, 1 }, { kClickDec, 10 }, { kClickHP, 1200 }, { kDriveType, 1 }, { kDrive, 0.75f }, { kH2, 0.25f }, { kHDec, 0.4f } }),
        makeKick ("Subframe", { { 0, 1200, 0.9f }, { 12, 190, 0.7f }, { 50, 70, 0.4f }, { 420, 43.65f, 0 } }, { { 0, 1, 0 }, { 70, 0.9f, 0.1f }, { 160, 0.7f, 0.1f }, { 420, 0, 0 } }, { { kClickLev, 0.4f }, { kClickType, 1 }, { kClickDec, 8 }, { kDrive, 0.35f }, { kLow, 3.5f } }),
    }, false);
    return v;
}
inline const std::vector<Design>& snarePresets()
{
    static const std::vector<Design> v = eased ({
        makeSnare ("Crisp all-rounder", { { 0, 420, 0.8f }, { 18, 205, 0.5f }, { 160, 185, 0 } }, { { 0, 1, 0.5f }, { 50, 0.4f, 0.5f }, { 160, 0, 0 } }, { { 0, 1, 0.5f }, { 70, 0.45f, 0.5f }, { 300, 0, 0 } }, {}),
        makeSnare ("Classic machine", { { 0, 300, 0.8f }, { 25, 190, 0.4f }, { 130, 180, 0 } }, { { 0, 1, 0.6f }, { 130, 0, 0 } }, { { 0, 0.9f, 0.55f }, { 220, 0, 0 } }, { { sWires, 0 }, { sBody, 0.6f }, { sNoise, 0.7f }, { sLP, 9000 }, { sHP, 1500 }, { sSnapLev, 0.2f } }),
        makeSnare ("Trap crack", { { 0, 900, 0.9f }, { 10, 280, 0.7f }, { 110, 233, 0 } }, { { 0, 1, 0.7f }, { 110, 0, 0 } }, { { 0, 1, 0.3f }, { 40, 0.8f, 0.5f }, { 240, 0, 0 } }, { { sBody, 0.55f }, { sNoise, 0.8f }, { sLP, 17000 }, { sHP, 2200 }, { sSnapLev, 0.6f }, { sSnapType, 2 }, { sDrive, 0.35f }, { sWires, 0.1f } }),
        makeSnare ("Fat boom bap", { { 0, 330, 0.7f }, { 30, 172, 0.4f }, { 200, 156, 0 } }, { { 0, 1, 0.4f }, { 80, 0.45f, 0.5f }, { 200, 0, 0 } }, { { 0, 0.9f, 0.4f }, { 90, 0.4f, 0.5f }, { 260, 0, 0 } }, { { sBody, 0.85f }, { sNoise, 0.55f }, { sLP, 6500 }, { sHP, 700 }, { sDrive, 0.45f }, { sDriveType, 1 }, { sWires, 0.3f }, { sSnapType, 1 } }),
        makeSnare ("DnB smack", { { 0, 700, 0.85f }, { 14, 240, 0.6f }, { 170, 208, 0 } }, { { 0, 1, 0.3f }, { 60, 0.6f, 0.5f }, { 170, 0, 0 } }, { { 0, 1, 0.5f }, { 45, 0.5f, 0.4f }, { 210, 0, 0 } }, { { sBody, 0.9f }, { sNoise, 0.65f }, { sLP, 15000 }, { sHP, 1800 }, { sSnapLev, 0.5f }, { sDrive, 0.4f } }),
        makeSnare ("House clap-snare", { { 0, 380, 0.8f }, { 15, 220, 0.5f }, { 90, 210, 0 } }, { { 0, 0.8f, 0.7f }, { 90, 0, 0 } }, { { 0, 1, 0.9f }, { 11, 0.25f, 0 }, { 12, 0.95f, 0.9f }, { 23, 0.25f, 0 }, { 24, 1, 0.6f }, { 280, 0, 0 } }, { { sBody, 0.25f }, { sNoise, 0.85f }, { sRing, 0.45f }, { sHP, 900 }, { sLP, 9000 }, { sWidth, 0.6f }, { sWires, 0 }, { sSnapLev, 0.1f } }),
        makeSnare ("Acoustic wires", { { 0, 310, 0.7f }, { 20, 215, 0.4f }, { 260, 200, 0 } }, { { 0, 1, 0.6f }, { 60, 0.35f, 0.4f }, { 260, 0, 0 } }, { { 0, 0.7f, 0 }, { 6, 1, 0.55f }, { 120, 0.35f, 0.4f }, { 420, 0, 0 } }, { { sBody, 0.7f }, { sRatio, 1.59f }, { sTone2, 0.7f }, { sNoise, 0.6f }, { sWires, 0.65f }, { sHP, 800 }, { sLP, 11000 }, { sDrive, 0.1f }, { sSnapType, 1 } }),
        makeSnare ("Tight rim", { { 0, 980, 0.8f }, { 8, 540, 0.5f }, { 70, 520, 0 } }, { { 0, 1, 0.7f }, { 70, 0, 0 } }, { { 0, 0.8f, 0.8f }, { 60, 0, 0 } }, { { sBody, 0.9f }, { sRatio, 1.47f }, { sNoise, 0.3f }, { sSnapLev, 0.6f }, { sSnapType, 2 }, { sHP, 2500 }, { sWires, 0 } }),
        makeSnare ("Lo-fi brush", { { 0, 240, 0.6f }, { 40, 180, 0.3f }, { 160, 170, 0 } }, { { 0, 0.6f, 0.4f }, { 160, 0, 0 } }, { { 0, 0.2f, -0.3f }, { 28, 1, 0.4f }, { 130, 0.5f, 0.5f }, { 360, 0, 0 } }, { { sBody, 0.35f }, { sNoise, 0.7f }, { sLP, 5200 }, { sHP, 500 }, { sSnapLev, 0.05f }, { sDrive, 0.3f } }),
        makeSnare ("Big 80s", { { 0, 420, 0.7f }, { 30, 196, 0.4f }, { 300, 175, 0 } }, { { 0, 1, 0.3f }, { 120, 0.5f, 0.4f }, { 300, 0, 0 } }, { { 0, 1, 0.2f }, { 260, 0.7f, 0 }, { 420, 0.55f, 0 }, { 470, 0, 0 } }, { { sBody, 0.75f }, { sNoise, 0.75f }, { sWidth, 0.8f }, { sLP, 10000 }, { sHP, 600 }, { sSnapLev, 0.4f }, { sDrive, 0.2f } }),
        // ---- neurofunk and modern drum and bass. A tuned body near 200 Hz that holds flat and then stops, a crack of
        // metal in front of it, and a room that is cut off before the next hat
        makeSnare ("Steel door", { { 0, 620, 0.9f }, { 9, 236, 0.5f }, { 150, 207.65f, 0 } }, { { 0, 1, 0 }, { 58, 0.92f, -0.2f }, { 95, 0.35f, 0.4f }, { 150, 0, 0 } }, { { 0, 1, 0.7f }, { 16, 0.5f, 0.2f }, { 105, 0.36f, -0.3f }, { 150, 0, 0 } }, { { sBody, 0.7f }, { sRatio, 1.5f }, { sTone2, 0.35f }, { sNoise, 0.98f }, { sLP, 16500 }, { sHP, 1900 }, { sSnapType, 2 }, { sSnapLev, 0.5f }, { sSnapDec, 6 }, { sWires, 0 }, { sDriveType, 1 }, { sDrive, 0.36f }, { sCrack, 0.6f }, { sCrackHz, 980 }, { sTail, 0.42f }, { sTailLen, 170 } }),
        makeSnare ("Glasshouse", { { 0, 900, 0.95f }, { 7, 262, 0.6f }, { 130, 233.08f, 0 } }, { { 0, 1, 0.1f }, { 45, 0.75f, 0.2f }, { 130, 0, 0 } }, { { 0, 1, 0.6f }, { 12, 0.55f, 0 }, { 130, 0.4f, -0.4f }, { 185, 0, 0 } }, { { sBody, 0.72f }, { sRatio, 2.02f }, { sTone2, 0.3f }, { sNoise, 0.78f }, { sLP, 19000 }, { sHP, 3200 }, { sSnapType, 0 }, { sSnapLev, 0.55f }, { sSnapDec, 4 }, { sSnapPitch, 5 }, { sWires, 0.05f }, { sWidth, 0.7f }, { sDrive, 0.38f }, { sCrack, 0.7f }, { sCrackHz, 1870 }, { sTail, 0.6f }, { sTailLen, 230 } }),
        makeSnare ("Piston", { { 0, 480, 0.85f }, { 12, 205, 0.5f }, { 120, 185, 0 } }, { { 0, 1, 0 }, { 72, 1, 0 }, { 84, 0.2f, 0.3f }, { 120, 0, 0 } }, { { 0, 1, 0.75f }, { 10, 0.45f, 0 }, { 78, 0.4f, 0 }, { 90, 0, 0 } }, { { sBody, 0.74f }, { sRatio, 1.34f }, { sTone2, 0.45f }, { sNoise, 0.9f }, { sLP, 15500 }, { sHP, 1500 }, { sSnapType, 1 }, { sSnapLev, 0.6f }, { sSnapDec, 9 }, { sWires, 0 }, { sWidth, 0.15f }, { sDriveType, 1 }, { sDrive, 0.44f }, { sCrack, 0.35f }, { sCrackHz, 760 } }),
        makeSnare ("Alloy snap", { { 0, 1100, 0.9f }, { 6, 300, 0.7f }, { 95, 246.94f, 0 } }, { { 0, 1, 0.2f }, { 95, 0, 0 } }, { { 0, 1, 0.5f }, { 30, 0.6f, 0.4f }, { 120, 0, 0 } }, { { sBody, 0.66f }, { sRatio, 1.72f }, { sTone2, 0.4f }, { sNoise, 0.85f }, { sLP, 18000 }, { sHP, 2600 }, { sSnapType, 2 }, { sSnapLev, 0.75f }, { sSnapDec, 5 }, { sSnapPitch, 7 }, { sWires, 0 }, { sDriveType, 1 }, { sDrive, 0.36f }, { sCrack, 0.9f }, { sCrackHz, 1420 }, { sTail, 0.25f }, { sTailLen, 110 } }),
        makeSnare ("Wet concrete", { { 0, 420, 0.8f }, { 16, 194, 0.4f }, { 190, 174.61f, 0 } }, { { 0, 1, 0 }, { 80, 0.85f, 0 }, { 190, 0, 0 } }, { { 0, 0.95f, 0.5f }, { 24, 0.55f, 0 }, { 150, 0.45f, -0.3f }, { 210, 0, 0 } }, { { sBody, 0.7f }, { sRatio, 1.59f }, { sTone2, 0.5f }, { sNoise, 0.95f }, { sLP, 13500 }, { sHP, 850 }, { sSnapType, 1 }, { sSnapLev, 0.45f }, { sWires, 0.18f }, { sWidth, 0.5f }, { sDriveType, 0 }, { sDrive, 0.42f }, { sCrack, 0.3f }, { sCrackHz, 690 }, { sTail, 0.75f }, { sTailLen, 260 } }),
        makeSnare ("Hydraulic", { { 0, 760, 0.9f }, { 8, 250, 0.3f }, { 60, 220, -0.2f }, { 140, 190, 0 } }, { { 0, 1, 0 }, { 66, 0.95f, 0 }, { 140, 0, 0 } }, { { 0, 1, 0.8f }, { 9, 0.3f, 0 }, { 40, 0.5f, 0 }, { 120, 0.3f, 0 }, { 138, 0, 0 } }, { { sBody, 0.68f }, { sRatio, 2.4f }, { sTone2, 0.28f }, { sNoise, 0.95f }, { sRing, 0.5f }, { sLP, 17000 }, { sHP, 2100 }, { sSnapType, 3 }, { sSnapLev, 0.5f }, { sSnapDec, 7 }, { sWires, 0 }, { sDriveType, 2 }, { sDrive, 0.3f }, { sCrack, 0.5f }, { sCrackHz, 1180 }, { sTail, 0.35f }, { sTailLen, 150 } }),
        makeSnare ("Paper bomb", { { 0, 560, 0.85f }, { 10, 228, 0.5f }, { 110, 207.65f, 0 } }, { { 0, 1, 0.3f }, { 50, 0.5f, 0.3f }, { 110, 0, 0 } }, { { 0, 1, 0.85f }, { 7, 0.3f, 0 }, { 9, 0.9f, 0.7f }, { 30, 0.55f, 0 }, { 120, 0.38f, 0 }, { 150, 0, 0 } }, { { sBody, 0.7f }, { sNoise, 0.85f }, { sRing, 0.25f }, { sLP, 15000 }, { sHP, 1300 }, { sWidth, 0.6f }, { sSnapType, 3 }, { sSnapLev, 0.4f }, { sWires, 0 }, { sDriveType, 1 }, { sDrive, 0.55f }, { sCrack, 0.25f }, { sCrackHz, 1650 }, { sTail, 0.5f }, { sTailLen, 190 } }),
        makeSnare ("Halftime slab", { { 0, 520, 0.85f }, { 14, 200, 0.4f }, { 260, 164.81f, 0 } }, { { 0, 1, 0 }, { 110, 0.9f, 0 }, { 260, 0, 0 } }, { { 0, 1, 0.6f }, { 25, 0.55f, 0 }, { 230, 0.42f, -0.3f }, { 340, 0, 0 } }, { { sBody, 0.8f }, { sRatio, 1.5f }, { sTone2, 0.5f }, { sNoise, 0.9f }, { sLP, 15500 }, { sHP, 1000 }, { sWidth, 0.7f }, { sSnapType, 2 }, { sSnapLev, 0.45f }, { sWires, 0.1f }, { sDriveType, 1 }, { sDrive, 0.42f }, { sCrack, 0.4f }, { sCrackHz, 880 }, { sTail, 0.85f }, { sTailLen, 420 } }),
        makeSnare ("Shrapnel", { { 0, 1300, 0.9f }, { 6, 330, 0.6f }, { 120, 220, 0 } }, { { 0, 1, 0.2f }, { 40, 0.7f, 0.2f }, { 120, 0, 0 } }, { { 0, 1, 0.5f }, { 20, 0.7f, 0.1f }, { 60, 0.25f, 0 }, { 64, 0.7f, 0.6f }, { 160, 0, 0 } }, { { sBody, 0.78f }, { sRatio, 2.76f }, { sTone2, 0.4f }, { sNoise, 0.7f }, { sLP, 17500 }, { sHP, 2400 }, { sWidth, 0.55f }, { sSnapType, 0 }, { sSnapLev, 0.6f }, { sSnapDec, 6 }, { sWires, 0 }, { sDriveType, 2 }, { sDrive, 0.6f }, { sCrack, 0.8f }, { sCrackHz, 2240 }, { sTail, 0.3f }, { sTailLen, 140 } }),
        makeSnare ("Ghost tick", { { 0, 700, 0.8f }, { 6, 260, 0.4f }, { 55, 240, 0 } }, { { 0, 0.8f, 0.5f }, { 55, 0, 0 } }, { { 0, 0.9f, 0.7f }, { 62, 0, 0 } }, { { sBody, 0.55f }, { sNoise, 0.5f }, { sLP, 13000 }, { sHP, 2400 }, { sSnapType, 1 }, { sSnapLev, 0.4f }, { sWires, 0 }, { sDrive, 0.25f }, { sCrack, 0.35f }, { sCrackHz, 1300 }, { sLevel, -4 } }),
    }, true);
    return v;
}
// a new design: one of the presets, pushed around within musical limits
inline Design randomDesign (bool snare, juce::Random& r)
{
    const auto& ps = snare ? snarePresets() : kickPresets();
    Design d = ps[(size_t) r.nextInt ((int) ps.size())];
    const auto& other = ps[(size_t) r.nextInt ((int) ps.size())];
    d.name = "Random";
    auto j = [&] (float amt) { return 1.0f + (r.nextFloat() * 2.0f - 1.0f) * amt; };
    if (r.nextFloat() < 0.5f) d.env[1] = other.env[1];
    if (snare && r.nextFloat() < 0.5f) d.env[2] = other.env[2];
    const float stretch = j (0.35f);
    float len = 0;
    for (int e = 0; e < Design::numEnvs (snare); ++e)
        for (size_t i = 0; i < d.env[e].p.size(); ++i)
        {
            auto& q = d.env[e].p[i];
            q.ms *= stretch;
            if (e == 0) q.v = juce::jlimit (30.0f, 8000.0f, q.v * (i + 1 == d.env[e].p.size() ? 1.0f : j (0.35f)));
            else if (q.v > 0.0f && q.v < 1.0f) q.v = juce::jlimit (0.0f, 1.0f, q.v * j (0.25f));
            q.curve = juce::jlimit (-1.0f, 1.0f, q.curve + (r.nextFloat() - 0.5f) * 0.3f);
            if (e > 0) len = std::max (len, q.ms);
        }
    d.setTail (snare ? 150.0f * std::pow (2.0f, r.nextFloat() * 0.8f) : 41.2f * std::pow (2.0f, (float) r.nextInt (8) / 12.0f));
    for (int i = 0; i < numDesignParams (snare); ++i)
    {
        const auto& s = designParams (snare)[i];
        const juce::String unit (s.unit);
        if (unit == "click") { d.p[i] = (float) r.nextInt (4); continue; }
        if (unit == "drive") { d.p[i] = (float) (r.nextFloat() < 0.7f ? 0 : 1 + r.nextInt (2)); continue; }
        if (i == (snare ? (int) sLevel : (int) kLevel) || juce::String (s.id) == "phase") continue;
        const float base = r.nextBool() ? d.p[i] : other.p[i];
        d.p[i] = juce::jlimit (s.lo, s.hi, base * j (0.3f));
    }
    d.p[0] = juce::jlimit (designParams (snare)[0].lo, designParams (snare)[0].hi, len);
    d.clickPath = {};
    return d;
}

// ---- rendering ------------------------------------------------------------------------------------------
inline float driveShape (float x, int type, float amt)
{
    if (amt < 0.005f) return x;
    switch (type)
    {
        case 1:  { const float k = 1.0f + amt * 7.0f, y = x * k; return juce::jlimit (-1.0f, 1.0f, y - 0.15f * y * y * y / (1.0f + y * y)); }
        case 2:  { const float k = 1.0f + amt * 3.0f; return std::sin (x * k * 1.5707963f); }
        default: { const float k = 1.0f + amt * 6.0f; return std::tanh (x * k) / std::tanh (k); }
    }
}

// the click / snap layer, at rate 'sr'
class ClickLayer
{
public:
    void start (int type, float pitch, float decayMs, float hp, const juce::AudioBuffer<float>* smp, double smpRate, float sr)
    {
        t = type; rate = sr; r = std::pow (2.0f, pitch / 12.0f); sample = smp; pos = 0; ph = ph2 = 0;
        inc = sample != nullptr ? smpRate / sr * r : 0.0;
        env = 1; coef = pk::decayCoef (decayMs * 0.001f * (type == 1 ? 1.6f : 1.0f), sr);
        hpf.reset(); bpf.reset(); hpf.set (pk::Biquad::HighPass, hp, 0.7f, sr);
        bpf.set (pk::Biquad::BandPass, (type == 1 ? 2600.0f : 4500.0f) * r, type == 1 ? 0.8f : 0.6f, sr);
        n.s = 0x2545F491u;
    }
    float next()
    {
        float x = 0;
        switch (t)
        {
            case 0:  ph += 3200.0f * r * (0.35f + 0.65f * env) / rate; ph -= std::floor (ph); x = std::sin (pk::kTwoPi * ph); break;
            case 1:  ph += 1100.0f * r * (0.4f + 0.6f * env) / rate; ph -= std::floor (ph); x = 0.5f * std::sin (pk::kTwoPi * ph) + 1.8f * bpf.process (n.next()); break;
            case 2:  ph += 820.0f * r / rate; ph -= std::floor (ph); ph2 += 1370.0f * r / rate; ph2 -= std::floor (ph2); x = 0.6f * std::sin (pk::kTwoPi * ph) + 0.5f * std::sin (pk::kTwoPi * ph2); break;
            case 3:  x = 1.4f * bpf.process (n.next()) + 0.5f * n.next(); break;
            default:
                if (sample != nullptr && (int) pos + 1 < sample->getNumSamples())
                {
                    const int i = (int) pos; const float f = (float) (pos - i); const int c = sample->getNumChannels();
                    for (int ch = 0; ch < c; ++ch) { const float* d = sample->getReadPointer (ch); x += (d[i] + (d[i + 1] - d[i]) * f) / (float) c; }
                    pos += inc;
                }
        }
        x = hpf.process (x) * env;
        env *= coef;
        return x;
    }
private:
    int t = 0; float rate = 48000, r = 1, env = 0, coef = 0, ph = 0, ph2 = 0; double pos = 0, inc = 0;
    const juce::AudioBuffer<float>* sample = nullptr;
    pk::Biquad hpf, bpf; pk::Noise n;
};

constexpr double kDesignRate = 48000.0;

// renders the whole hit: worked out at 4x the rate so drive stays clean, then brought down to 48 kHz
inline juce::AudioBuffer<float> renderDesign (const Design& d, const juce::AudioBuffer<float>* clickSmp = nullptr, double clickRate = 48000.0)
{
    constexpr int OS = 4;
    const float sr = (float) kDesignRate * OS;
    const float lenMs = juce::jlimit (30.0f, 2000.0f, d.p[0]);
    const float tailMs = d.snare && d.p[sTail] > 0.004f ? d.p[sTailLen] : 0.0f;
    const int outN = (int) (std::max (lenMs, tailMs + 6.0f) * 0.001 * kDesignRate) + 96, N = outN * OS;
    const int chans = d.snare ? 2 : 1;
    std::vector<float> x[2];
    for (int c = 0; c < chans; ++c) x[c].resize ((size_t) N);
    const float* p = d.p;

    // curves are read every 32 samples and joined with straight lines (pitch in octaves)
    constexpr int Hop = 32;
    auto stepEnv = [&] (const Env& e, int i, bool log2v) { const float v = e.at ((float) i * 1000.0f / sr); return log2v ? std::log2 (std::max (10.0f, v)) : v; };
    // curves always end at the chosen length: the last few ms fade so nothing clicks
    auto fade = [&] (int i) { const float left = lenMs - (float) i * 1000.0f / sr; return juce::jlimit (0.0f, 1.0f, left / 4.0f); };
    ClickLayer click;
    const int cType = (int) std::round (p[d.snare ? (int) sSnapType : (int) kClickType]);
    click.start (cType, p[d.snare ? (int) sSnapPitch : (int) kClickPitch], p[d.snare ? (int) sSnapDec : (int) kClickDec], d.snare ? 500.0f : p[kClickHP], clickSmp, clickRate, sr);
    const float cLev = p[d.snare ? (int) sSnapLev : (int) kClickLev];
    const int dType = (int) std::round (p[d.snare ? (int) sDriveType : (int) kDriveType]);
    const float drive = p[d.snare ? (int) sDrive : (int) kDrive], level = juce::Decibels::decibelsToGain (p[d.snare ? (int) sLevel : (int) kLevel]);

    double ph = d.snare ? 0.0 : p[kPhase], ph2 = 0;
    float f0 = stepEnv (d.env[0], 0, true), f1 = f0, a0 = stepEnv (d.env[1], 0, false), a1 = a0, n0 = 0, n1 = 0;
    if (d.snare) n1 = stepEnv (d.env[2], 0, false);

    if (! d.snare)
    {
        // low boost: a gentle bell around the pitch the kick settles on
        const float g = p[kLow], fc = juce::jlimit (30.0f, 200.0f, d.tailHz() * 1.1f);
        juce::IIRFilter bell; bell.setCoefficients (juce::IIRCoefficients::makePeakFilter (sr, fc, 0.9, juce::Decibels::decibelsToGain (g)));
        pk::Biquad lp; lp.set (pk::Biquad::LowPass, p[kTone], 0.7f, sr);
        const float hCoef = pk::decayCoef (0.001f * lenMs * p[kHDec], sr);
        float hEnv = 1;
        for (int i = 0; i < N; ++i)
        {
            if (i % Hop == 0) { f0 = f1; a0 = a1; f1 = stepEnv (d.env[0], i + Hop, true); a1 = stepEnv (d.env[1], i + Hop, false); }
            const float u = (float) (i % Hop) / (float) Hop, hz = std::exp2 (f0 + (f1 - f0) * u), amp = a0 + (a1 - a0) * u;
            const float w = pk::kTwoPi * (float) ph;
            float s = std::sin (w);
            if (p[kH2] > 0) s += p[kH2] * hEnv * std::sin (2 * w);
            if (p[kH3] > 0) s += p[kH3] * hEnv * std::sin (3 * w);
            if (p[kH4] > 0) s += p[kH4] * hEnv * std::sin (4 * w);
            hEnv *= hCoef;
            ph += hz / sr; ph -= std::floor (ph);
            s = s * amp + cLev * click.next();
            if (g > 0.05f) s = bell.processSingleSampleRaw (s);
            s = driveShape (s * 0.9f, dType, drive);
            if (p[kTone] < 19000.0f) s = lp.process (s);
            x[0][(size_t) i] = s * fade (i) * level;
        }
    }
    else
    {
        pk::Noise nz[3]; nz[0].s = 0x12345u; nz[1].s = 0x98765u; nz[2].s = 0xABCDEu;
        pk::Biquad hp[2], lp[2], lpb[2], bp[2];
        for (int c = 0; c < 2; ++c) { hp[c].set (pk::Biquad::HighPass, p[sHP], 0.7f, sr); lp[c].set (pk::Biquad::LowPass, p[sLP], 0.7f, sr); lpb[c].set (pk::Biquad::LowPass, p[sLP], 0.7f, sr); bp[c].set (pk::Biquad::BandPass, std::sqrt (p[sHP] * p[sLP]), 1.5f + 5.0f * p[sRing], sr); }
        // wires: short tuned echoes of the noise, like snare wires buzzing against the head
        std::vector<float> dl[2]; int dp[2] = { 0, 0 };
        float last[2] = {};
        const float wireHz[2] = { d.tailHz() * 2.02f, d.tailHz() * 2.31f };
        for (int c = 0; c < 2; ++c) dl[c].assign ((size_t) std::max (8, (int) (sr / std::max (60.0f, wireHz[c]))), 0.0f);
        // crack: five ringing partials of a struck plate, gone in a few hundredths of a second
        static const float plate[5] = { 1.0f, 1.483f, 2.137f, 2.871f, 4.02f }, loud[5] = { 1.0f, 0.8f, 0.62f, 0.45f, 0.3f };
        float mp[5] = {}, me[5], mc[5]; for (int k = 0; k < 5; ++k) { me[k] = loud[k]; mc[k] = pk::decayCoef (0.085f / (1.0f + 0.55f * (float) k), sr); }
        // tail: eight crossed delays make the room; a gate shuts it
        constexpr int Lines = 8; static const float ms[Lines] = { 7.3f, 9.1f, 11.9f, 13.7f, 16.3f, 19.1f, 22.7f, 26.9f };
        std::vector<float> room[Lines]; int rp[Lines] = {}; float rl[Lines] = {}; const float tail = p[sTail]; pk::Biquad tHp[2], tLp[2];
        if (tailMs > 0) for (int k = 0; k < Lines; ++k) room[k].assign ((size_t) (ms[k] * 0.001f * sr), 0.0f);
        for (int c = 0; c < 2; ++c) { tHp[c].set (pk::Biquad::HighPass, 320.0f, 0.7f, sr); tLp[c].set (pk::Biquad::LowPass, std::min (p[sLP], 11000.0f), 0.7f, sr); }
        const float w = p[sWidth], mid = std::sqrt (1.0f - 0.5f * w), side = std::sqrt (0.5f * w);
        for (int i = 0; i < N; ++i)
        {
            if (i % Hop == 0) { f0 = f1; a0 = a1; n0 = n1; f1 = stepEnv (d.env[0], i + Hop, true); a1 = stepEnv (d.env[1], i + Hop, false); n1 = stepEnv (d.env[2], i + Hop, false); }
            const float u = (float) (i % Hop) / (float) Hop, hz = std::exp2 (f0 + (f1 - f0) * u), amp = a0 + (a1 - a0) * u, na = n0 + (n1 - n0) * u;
            const float body = p[sBody] * amp * (std::sin (pk::kTwoPi * (float) ph) + p[sTone2] * std::sin (pk::kTwoPi * (float) ph2)) / (1.0f + 0.5f * p[sTone2]);
            ph += hz / sr; ph -= std::floor (ph); ph2 += hz * p[sRatio] / sr; ph2 -= std::floor (ph2);
            float metal = 0;
            if (p[sCrack] > 0.004f) for (int k = 0; k < 5; ++k) { mp[k] += p[sCrackHz] * plate[k] * (1.0f + 0.12f * me[k] * me[k]) / sr; mp[k] -= std::floor (mp[k]); metal += me[k] * std::sin (pk::kTwoPi * mp[k]); me[k] *= mc[k]; }
            const float m = nz[0].next(), c0 = cLev * 0.9f * click.next() + 0.42f * p[sCrack] * metal * std::min (1.0f, (float) i / (0.0004f * sr));
            float wet[2] = {};
            if (tailMs > 0)
            {
                float o[Lines], sum = 0; for (int k = 0; k < Lines; ++k) { rl[k] += (room[k][(size_t) rp[k]] - rl[k]) * 0.35f; o[k] = rl[k]; sum += o[k]; }
                const float in = (last[0] + last[1]) * 0.5f, at = (float) i * 1000.0f / sr, hold = tailMs * 0.72f;
                for (int k = 0; k < Lines; ++k) { room[k][(size_t) rp[k]] = (k & 1 ? -in : in) * 0.5f + (o[k] - sum * (2.0f / Lines)) * 0.86f; if (++rp[k] >= (int) room[k].size()) rp[k] = 0; }
                const float gate = at < hold ? 1.0f : std::max (0.0f, 1.0f - (at - hold) / (tailMs - hold)); const float g = tail * gate * gate * 1.1f;
                wet[0] = tLp[0].process (tHp[0].process (o[0] + o[2] + o[4] - o[6])) * g; wet[1] = tLp[1].process (tHp[1].process (o[1] + o[3] - o[5] + o[7])) * g;
            }
            for (int c = 0; c < 2; ++c)
            {
                float q = 2.0f * (m * mid + nz[1 + c].next() * side);
                q = lpb[c].process (lp[c].process (hp[c].process (q)));
                q = q * (1.0f - 0.5f * p[sRing]) + bp[c].process (q) * p[sRing] * 2.5f;
                auto& line = dl[c]; const float echo = line[(size_t) dp[c]];
                line[(size_t) dp[c]] = q + echo * 0.72f * p[sWires];
                if (++dp[c] >= (int) line.size()) dp[c] = 0;
                q += echo * p[sWires] * 0.9f;
                float s = (body + 1.1f * p[sNoise] * na * q + c0) * fade (i);
                last[c] = s;
                s = driveShape ((s + wet[c]) * 0.85f, dType, drive);
                x[c][(size_t) i] = s * level;
            }
        }
    }

    // bring it down to 48 kHz through a windowed-sinc low pass at 21 kHz
    constexpr int T = 96;
    static const std::vector<float> fir = [] {
        std::vector<float> h ((size_t) T + 1); double sum = 0;
        for (int i = 0; i <= T; ++i)
        {
            const double t = i - T / 2, fc = 21000.0 / (kDesignRate * OS), s = t == 0 ? 2 * fc : std::sin (2 * juce::MathConstants<double>::pi * fc * t) / (juce::MathConstants<double>::pi * t);
            const double wn = 0.42 - 0.5 * std::cos (2 * juce::MathConstants<double>::pi * i / T) + 0.08 * std::cos (4 * juce::MathConstants<double>::pi * i / T);
            h[(size_t) i] = (float) (s * wn); sum += s * wn;
        }
        for (auto& v : h) v = (float) (v / sum);
        return h;
    }();
    juce::AudioBuffer<float> out (2, outN);
    for (int c = 0; c < chans; ++c)
    {
        float* o = out.getWritePointer (c);
        const float* q = x[c].data();
        for (int i = 0; i < outN; ++i)
        {
            float s = 0;
            const int base = i * OS - T / 2;
            for (int k = std::max (0, -base); k <= T && base + k < N; ++k) s += fir[(size_t) k] * q[base + k];
            o[i] = s;
        }
    }
    // too hot: turn the whole hit down rather than clip its peaks
    const float top = out.getMagnitude (0, 0, outN), top2 = chans > 1 ? out.getMagnitude (1, 0, outN) : 0.0f, cap = 0.97f * level;
    if (std::max (top, top2) > cap) out.applyGain (cap / std::max (top, top2));
    if (chans == 1) out.copyFrom (1, 0, out, 0, 0, outN);
    return out;
}

// ---- match a recorded drum ------------------------------------------------------------------------------
// reads the pitch sweep and volume shape off a sample and sets the designer's curves to follow them
inline Design matchDesign (const Design& from, const juce::AudioBuffer<float>& b, double rate)
{
    if (b.getNumSamples() < 512 || b.getNumChannels() == 0 || b.getMagnitude (0, b.getNumSamples()) < 1.0e-4f) return from;      // nothing there to copy
    Design d = from;
    d.name = "Matched";
    const int n = std::min (b.getNumSamples(), (int) (2.0 * rate));
    if (n < 64) return d;
    std::vector<float> x ((size_t) n), lo, hi;
    float top = 1.0e-6f;
    for (int i = 0; i < n; ++i) { float s = 0; for (int c = 0; c < b.getNumChannels(); ++c) s += b.getSample (c, i); x[(size_t) i] = s; top = std::max (top, std::abs (s)); }
    int start = 0; while (start < n && std::abs (x[(size_t) start]) < top * 0.02f) ++start;
    x.erase (x.begin(), x.begin() + start);
    for (auto& s : x) s /= top;
    // the low part carries the pitch, the high part the noise
    pk::Biquad l1, l2, h1; const float sr = (float) rate, cut = d.snare ? 420.0f : 900.0f;
    l1.set (pk::Biquad::LowPass, cut, 0.7f, sr); l2.set (pk::Biquad::LowPass, cut, 0.7f, sr); h1.set (pk::Biquad::HighPass, 1500.0f, 0.7f, sr);
    for (float s : x) { lo.push_back (l2.process (l1.process (s))); hi.push_back (h1.process (s)); }

    // peak level in short windows, smoothed over one low cycle
    auto shape = [&] (const std::vector<float>& s, float winMs) {
        const int w = std::max (8, (int) (winMs * 0.001f * sr)); std::vector<float> e;
        for (size_t i = 0; i < s.size(); i += (size_t) w / 4) { float m = 0; for (size_t k = i > (size_t) w / 2 ? i - (size_t) w / 2 : 0; k < std::min (s.size(), i + (size_t) w / 2); ++k) m = std::max (m, std::abs (s[k])); e.push_back (m); }
        return std::pair<std::vector<float>, float> (e, (float) (w / 4) * 1000.0f / sr);
    };
    auto toEnv = [&] (const std::pair<std::vector<float>, float>& sh, float& lenMs) {
        const auto& e = sh.first; const float ms = sh.second;
        float m = 1.0e-6f; for (float v : e) m = std::max (m, v);
        size_t end = e.size() - 1; while (end > 2 && e[end] < m * 0.012f) --end;
        lenMs = juce::jlimit (30.0f, 1900.0f, (float) (end + 1) * ms);
        // evenly spread over the fall in level, so the points land where the shape bends
        Env v; float lastV = -1;
        for (float t : { 0.0f, 0.03f, 0.08f, 0.17f, 0.32f, 0.55f, 0.78f })
        {
            const float at = t * lenMs, val = juce::jlimit (0.0f, 1.0f, e[std::min (e.size() - 1, (size_t) (at / ms))] / m);
            if (lastV >= 0 && std::abs (val - lastV) < 0.02f) continue;
            v.p.push_back ({ at, val, 0.25f }); lastV = val;
        }
        v.p.push_back ({ lenMs, 0, 0 });
        return v;
    };
    float bodyLen = 0, noiseLen = 0;
    d.env[1] = toEnv (shape (lo, d.snare ? 8.0f : 22.0f), bodyLen);
    if (d.snare) d.env[2] = toEnv (shape (hi, 4.0f), noiseLen);

    // pitch from the time between upward zero crossings
    std::vector<std::pair<float, float>> tr;
    double last = -1;
    const size_t until = std::min (lo.size(), (size_t) (bodyLen * 0.001f * sr));
    for (size_t i = 1; i < until; ++i)
        if (lo[i - 1] < 0 && lo[i] >= 0)
        {
            const double at = (double) i - 1.0 + lo[i - 1] / (double) (lo[i - 1] - lo[i]);
            if (last >= 0) { const float hz = (float) (rate / (at - last)); if (hz > 25.0f && hz < 3000.0f) tr.push_back ({ (float) ((at + last) * 500.0 / rate), hz }); }
            last = at;
        }
    if (tr.size() >= 3)
    {
        std::vector<std::pair<float, float>> med = tr;
        for (size_t i = 1; i + 1 < tr.size(); ++i) { float a = tr[i - 1].second, c = tr[i].second, e = tr[i + 1].second; med[i].second = std::max (std::min (a, c), std::min (std::max (a, c), e)); }
        Env v;
        // before the first full cycle the sweep keeps the slope it had
        const float r0 = juce::jlimit (1.0f, 3.0f, med[0].second / med[1].second);
        v.p.push_back ({ 0, juce::jlimit (20.0f, 12000.0f, med[0].second * r0), 0.6f });
        const size_t m = med.size();
        float prev = -1;
        for (size_t i : { (size_t) 0, (size_t) 1, (size_t) 2, (size_t) 4, m / 3, m * 2 / 3 })
            if (i < m && med[i].first > prev + 1.0f) { v.p.push_back ({ med[i].first, juce::jlimit (20.0f, 12000.0f, med[i].second), 0.3f }); prev = med[i].first; }
        // settle on the median of the loud part's second half
        std::vector<float> tail; for (size_t i = m / 2; i < m; ++i) tail.push_back (med[i].second);
        std::nth_element (tail.begin(), tail.begin() + (long) tail.size() / 2, tail.end());
        v.p.push_back ({ std::max (prev + 5.0f, bodyLen), juce::jlimit (20.0f, 12000.0f, tail[tail.size() / 2]), 0 });
        d.env[0] = v;
    }
    d.p[0] = juce::jlimit (designParams (d.snare)[0].lo, designParams (d.snare)[0].hi, std::max (bodyLen, noiseLen));

    // balance the layers from how much of the energy is where
    double el = 1.0e-9, eh = 1.0e-9, clickE = 1.0e-9; const size_t c5 = (size_t) (0.006f * sr);
    for (size_t i = 0; i < lo.size(); ++i) { el += lo[i] * lo[i]; eh += hi[i] * hi[i]; if (i < c5) clickE = std::max (clickE, (double) std::abs (hi[i])); }
    if (d.snare)
    {
        const float r = (float) std::sqrt (eh / (el + eh));
        d.p[sNoise] = juce::jlimit (0.05f, 1.0f, 0.2f + 0.8f * r); d.p[sBody] = juce::jlimit (0.05f, 1.0f, 1.15f - r);
        d.p[sSnapLev] = juce::jlimit (0.0f, 0.6f, (float) clickE * 0.4f);
    }
    else { d.p[kClickLev] = juce::jlimit (0.0f, 0.8f, (float) clickE * 0.9f); d.p[kDrive] = 0.1f; d.p[kLow] = 0; for (int h : { (int) kH2, (int) kH3, (int) kH4 }) d.p[h] = 0; }
    return d;
}
} // namespace pkit
