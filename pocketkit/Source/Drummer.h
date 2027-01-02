// PocketKit - the drummer: plays breaks on the acoustic kit. Knows a dozen ways of playing, builds four-bar phrases that
// answer themselves, has two hands and two feet, and leaves a part you can redraw hit by hit.
#pragma once
#include "Produced.h"
#include "Fills.h"

namespace pkit
{
enum DLane { lnCrash, lnRide, lnOpen, lnHat, lnPedal, lnTomHi, lnTomLo, lnStick, lnSnare, lnKick, lnTomMid, kNumLanes };      // the order they're saved in
inline int laneAt (int row) { static const int o[kNumLanes] = { lnCrash, lnRide, lnOpen, lnHat, lnPedal, lnTomHi, lnTomMid, lnTomLo, lnStick, lnSnare, lnKick }; return o[juce::jlimit (0, kNumLanes - 1, row)]; }      // top to bottom on the page
enum Art { aPlain, aFlam, aDrag, aDouble, aBuzz, aRim, kNumArts };
inline const char* laneName (int l) { static const char* n[kNumLanes] = { "Crash", "Ride", "Open hat", "Hi-hat", "Foot hat", "High tom", "Floor tom", "Side stick", "Snare", "Kick", "Mid tom" }; return n[l]; }
inline const char* artName (int a) { static const char* n[kNumArts] = { "Plain", "Flam", "Drag", "Double", "Buzz", "Rimshot" }; return n[a]; }
inline int laneNote (int l) { static const int n[kNumLanes] = { 49, 51, 46, 42, 44, 48, 43, 37, 38, 36, 45 }; return n[l]; }
inline bool isHand (int l) { return l != lnKick && l != lnPedal; }
constexpr int kDSteps = 64;

struct DrumSpec
{
    float v[kNumLanes][kDSteps] {}; juce::uint8 art[kNumLanes][kDSteps] {}; float p[kNumDP] {};
    int bars = 4, family = 0, kit = 0, tape = 0, fill = -1, keep = 0; juce::String groove; juce::uint32 seed = 1, kitSeed = 1; double bpm = 165;
    DrumSpec() { for (int i = 0; i < kNumDP; ++i) p[i] = drummerParams()[i].def; }
    juce::ValueTree toTree() const
    {
        juce::ValueTree t ("DRUMMER"); t.setProperty ("bars", bars, nullptr); t.setProperty ("family", family, nullptr); t.setProperty ("kit", kit, nullptr); t.setProperty ("tape", tape, nullptr); t.setProperty ("fillStyle", fill, nullptr); if (keep) t.setProperty ("keep", keep, nullptr); if (groove.isNotEmpty()) t.setProperty ("groove", groove, nullptr); t.setProperty ("seed", (juce::int64) seed, nullptr); t.setProperty ("kitSeed", (juce::int64) kitSeed, nullptr); t.setProperty ("bpm", bpm, nullptr);
        for (int i = 0; i < kNumDP; ++i) t.setProperty (drummerParams()[i].id, p[i], nullptr);
        for (int l = 0; l < kNumLanes; ++l) { juce::String a; bool any = false; for (int s = 0; s < kDSteps; ++s) { any = any || v[l][s] > 0; a << juce::roundToInt (v[l][s] * 1000) << (art[l][s] ? "/" + juce::String ((int) art[l][s]) : juce::String()) << (s + 1 < kDSteps ? "," : ""); } if (any) t.setProperty ("lane" + juce::String (l), a, nullptr); }
        return t;
    }
    static DrumSpec fromTree (const juce::ValueTree& t)
    {
        DrumSpec d; if (! t.isValid()) return d; d.bars = juce::jlimit (1, 4, (int) t.getProperty ("bars", 4)); d.family = juce::jlimit (0, 255, (int) t.getProperty ("family")); d.keep = (int) t.getProperty ("keep", 0) & 15; d.groove = t.getProperty ("groove", "").toString(); d.kit = juce::jlimit (0, 63, (int) t.getProperty ("kit")); d.tape = juce::jlimit (0, 63, (int) t.getProperty ("tape")); d.fill = juce::jlimit (-1, kNumFills - 1, (int) t.getProperty ("fillStyle", -1)); d.seed = (juce::uint32) (juce::int64) t.getProperty ("seed", 1); d.kitSeed = (juce::uint32) (juce::int64) t.getProperty ("kitSeed", 1); d.bpm = juce::jlimit (40.0, 300.0, (double) t.getProperty ("bpm", 165.0));
        for (int i = 0; i < kNumDP; ++i) { const auto& q = drummerParams()[i]; const float x = (float) t.getProperty (q.id, q.def); d.p[i] = std::isfinite (x) ? juce::jlimit (q.lo, q.hi, x) : q.def; }
        for (int l = 0; l < kNumLanes; ++l) { const auto a = juce::StringArray::fromTokens (t.getProperty ("lane" + juce::String (l)).toString(), ",", ""); for (int s = 0; s < std::min (kDSteps, a.size()); ++s) { d.v[l][s] = juce::jlimit (0.0f, 1.0f, (float) a[s].getIntValue() / 1000.0f); d.art[l][s] = (juce::uint8) juce::jlimit (0, kNumArts - 1, a[s].fromFirstOccurrenceOf ("/", false, false).getIntValue()); } }
        return d;
    }
};

// ---- ways of playing --------------------------------------------------------------------------------------
// each bar is "kick|snare": X hard, x medium, o ghost, f flam, d drag, 2 a fast double, . nothing
struct Family { const char* name; const char* about; int keeper; float rec[2], swing, busy, ghosts, loose; int kit, tape; const char* main[3]; const char* alt[3]; const char* turn[3]; int group = 0; const char* hats = nullptr; int hand = -1; const char* foot = nullptr; bool stick = false; };      // keeper: 0 closed hats, 1 ride, 2 loose hats, 3 sixteenths, 4 side stick
} // namespace pkit
#include "Grooves.h"
namespace pkit
{
inline const std::vector<Family>& families()
{
    static const std::vector<Family> v = [] { std::vector<Family> v = {
        { "Jungle tumble", "Ride-led funk played loose, with late snares that trip over the bar line", 1, { 130, 140 }, 0.05f, 0.5f, 0.7f, 0.5f, 0, 0, { "X.X.......XX....|....X..o.o..X..o", "X.X.......x.X...|....X..o.o.o...X", "X.X......x.X....|....X..x.o..X..o" }, { "X.X.......X.....|....X..o.o....X.", "X..x......XX....|.o..X..o.o..X.o.", "X.X...x...X.....|....X..o.o.oX..x" }, { "..XX......X.....|.o..X..o.o....X.", "X.X.......X.x...|....X.o..x..X.xx", "x.X......X......|....X..X.o.X..X." } },
        { "Old-school hardcore", "Two hard backbeats, open hats and a kick that doubles back", 2, { 118, 130 }, 0.04f, 0.5f, 0.45f, 0.35f, 1, 1, { "X.x.......X.X...|....X.......X...", "X..X......X.....|....X..o....X...", "X.X...X...x.....|....X.......X..o" }, { "X.x.....x.X.....|....X..o....X.o.", "X..X..X...X.x...|....X.......X...", "X.......X.X.....|....X..x....X..x" }, { "X..X..X.........|....X...x.x.X.xx", "X.x.......X.X...|....X..o.x..f.x.", "X.X...X...X.....|....X.......2.2." } },
        { "Two-step", "Kick on one and just before four: the straight drum & bass engine", 3, { 150, 172 }, 0.02f, 0.4f, 0.5f, 0.2f, 2, 5, { "X.........X.....|....X.......X...", "X.........X.....|....X..o.o..X..o", "X.x.......X.....|....X.......X.o." }, { "X.........X..x..|....X..o....X...", "X.......x.X.....|....X....o..X..o", "X.........X.....|.o..X..o.o..X.o." }, { "X.........X.....|....X..o.x..X.xx", "X......X..X.....|....X.....x.X.2.", "X.........X..X..|....X..o.o..f..x" } },
        { "Rollers", "Smooth and endless, all ghost notes and shuffle", 3, { 148, 168 }, 0.09f, 0.55f, 0.9f, 0.3f, 2, 2, { "X.........X.....|.o..X..o.o.oX..o", "X..x......X.....|....X.oo.o..X.o.", "X.........x.x...|.oo.X..o.oo.X..o" }, { "X......x..X.....|.o..X..o.o..X.oo", "X.........X..x..|.o..X.o..o.oX...", "X..x..x...X.....|....X..o.o..X.oo" }, { "X.........X.....|.o..X..o.ooxX.xo", "X..x......X.x...|.o..X..x.o..Xoxo", "X......x..X.....|.oo.X..o.d..X.2." } },
        { "Drumfunk", "Restless and conversational: every bar a different sentence", 1, { 138, 156 }, 0.05f, 0.8f, 0.9f, 0.55f, 3, 2, { "X.x...x...x..x..|...oX.o..o.o..X.", "X..x.x....X.....|.o..X..o.o.X.o.o", "x.X....x..X..x..|.o.oX.o..X.o..o." }, { "X.....x.x..x....|..o.X.o..o..o.X.", "..X..x....x.X...|X..o..X.o..o.o.X", "X.x..x......x...|...oX.o.oX.o.oo." }, { "X..x......X..x..|.oXo.oX.o.o.X.d.", "..x.x...x..x..x.|X.o.o.X.o.X.oX.o", "X.x.......x.x...|.o.oX.2.o.2.X.oo" } },
        { "Tambourine funk", "Bright, straight and insistent, built to loop", 3, { 108, 122 }, 0.07f, 0.45f, 0.55f, 0.4f, 1, 1, { "X.......X.X.....|....X..o....X..o", "X..x....X.X.....|....X..o.o..X...", "X.X.....X.x.....|....X..o....X.o." }, { "X.......X..X....|....X..o.o..X..o", "X.x.....X.X.....|....X..o....X..x", "X..X....x.X.....|.o..X..o....X.o." }, { "X.......X.X.....|....X..o.x..X.xx", "X..x....X.......|....X..o..x.f.xx", "X.X.....X.X.....|....X.x..o..X.2." } },
        { "Steppers", "A kick on every beat with a rolling snare on top", 0, { 140, 160 }, 0.04f, 0.4f, 0.6f, 0.25f, 4, 5, { "X...X...X...X...|....X..o.o..X..o", "X...X...X...X...|.o..X..o....X.o.", "X...X...X..xX...|....X..o.o..X..o" }, { "X...X...X...X..x|....X..o.o.oX..o", "X...X..xX...X...|....X.o..o..X.o.", "X...X...X...X...|..o.X..x.o..X..x" }, { "X...X...X...X...|....X..o.x..Xxxx", "X...X...X.X.X...|....X..o....X.2.", "X...X...X.......|....X..x..x.f.xx" } },
        { "Halftime", "The snare waits until three; everything else runs double", 3, { 150, 172 }, 0.03f, 0.5f, 0.7f, 0.25f, 4, 5, { "X.....x..x......|........X......o", "X..x......x.....|...o....X..o..o.", "X.....X.........|..o.....X..o...o" }, { "X..x..x......x..|........X..o.o..", "X.........x..x..|...o.o..X.....o.", "X.....x.....x...|........X..o..oo" }, { "X..x......x.....|........X..x.x.x", "X.....x.........|...o....X..d..2.", "X..x..x..x..x...|........X....x.x" } },
        { "Hip-hop break", "Slow pocket, lazy snare, open hat on the way out", 0, { 86, 102 }, 0.16f, 0.45f, 0.6f, 0.5f, 5, 1, { "X.x.......xX....|....X..o....X..o", "X......x..X.....|....X..o.o..X...", "X.x...x...X.....|....X.......X..o" }, { "X.x....x..X.....|....X..o.o..X.o.", "X......xX.......|....X..o....X..o", "X..x......X.x...|....X.......X.o." }, { "X.x.......X.....|....X..o..x.X.xx", "X......x..X.....|....X..o.o..f.x.", "X.x...x.........|....X..x.x..X.oo" } },
        { "Jazz funk", "Light sticks, busy ride, the snare chattering underneath", 1, { 104, 126 }, 0.12f, 0.6f, 0.95f, 0.55f, 6, 4, { "X.....x...x.....|.o..X.oo.o.oX..o", "X..x......x..x..|.oo.X..o.o..X.oo", "x.....x..x......|.o.oX.o..oo.X.o." }, { "X..x..x.....x...|.o..X.o.oo..X..o", "X.....x...x.....|oo..X..oo.o.X.oo", "x..x.....x......|.o.oX..o.o.oX.o." }, { "X.....x.........|.o..X.oo.xoxX.xx", "x..x......x.....|.oo.X..d.o..X.2o", "X.....x..x......|.o.oX.o.X.o.X.oo" } },
        { "Rush", "Fast, violent edits played by hand: doubles, buzzes, no rest", 2, { 160, 176 }, 0, 0.9f, 0.6f, 0.2f, 3, 3, { "X.X..x..X.x...x.|...xX..2..x.X..2", "X..X..X...X..X..|..x.X..x.2..X.x.", "X.x.x...X..x....|....X.2...x.X.2." }, { "X..x..X..x..X...|..x.X.x..2.xX.x.", "X.X...x.X.......|....X..2..2.X222", "..X..X..X..X..x.|X.x.x..2..x.X..." }, { "X.x.X.x.X.......|.x.x.x.x.2222222", "X..X..X..X..X.X.|..x..x..x..x.x.2", "X...X...X.......|.2...2..222.2222" } },
        { "Rimshot liquid", "Side stick and brushed hats, with the snare saved for the turn", 4, { 158, 174 }, 0.05f, 0.4f, 0.4f, 0.3f, 6, 4, { "X.........x.....|....x.......x...", "X..x......x.....|....x..o....x...", "X.........x..x..|....x.......x..o" }, { "X......x..x.....|....x..o....x..o", "X.........x.....|....x..o.o..x...", "X..x......x..x..|....x.......x..o" }, { "X.........x.....|....x..o.o..X.xx", "X..x......x.....|....x.....x.X..x", "X......x..x.....|....x..o.d..X.2." } },
    }; morePlayers (v); return v; }();
    return v;
}

struct Preset { const char* name; const char* about; std::vector<std::pair<int, float>> set; };
inline const std::vector<Preset>& kitPresets()
{
    static const std::vector<Preset> v = {
        { "Loose '60s", "Slack heads, toms that hum along", { { dKSize, 22 }, { dKTune, 1 }, { dKDamp, 0.35f }, { dKBeater, 0.35f }, { dKRing, 0.6f }, { dSTune, 208 }, { dSDepth, 5.5f }, { dSDamp, 0.15f }, { dSWires, 0.62f }, { dSTight, 0.35f }, { dSShell, 0.45f }, { dSRim, 0.4f }, { dHSize, 14 }, { dHOpen, 0.2f }, { dHBright, 0.4f }, { dRSize, 20 }, { dRPing, 0.4f }, { dCSize, 17 }, { dCLength, 0.55f }, { dTTune, 0 }, { dTDamp, 0.15f }, { dTSymp, 0.75f } } },
        { "Dry '70s", "Towels on everything, tight and short", { { dKSize, 22 }, { dKTune, -1 }, { dKDamp, 0.85f }, { dKBeater, 0.55f }, { dKRing, 0.05f }, { dSTune, 185 }, { dSDepth, 6.5f }, { dSDamp, 0.75f }, { dSWires, 0.6f }, { dSTight, 0.7f }, { dSShell, 0.15f }, { dSRim, 0.2f }, { dHSize, 14 }, { dHOpen, 0.08f }, { dHBright, 0.4f }, { dRSize, 20 }, { dRPing, 0.6f }, { dCSize, 16 }, { dCLength, 0.35f }, { dTTune, -2 }, { dTDamp, 0.8f }, { dTSymp, 0.15f } } },
        { "Tight modern", "Focused kick, snappy snare, clean hats", { { dKSize, 20 }, { dKTune, 0 }, { dKDamp, 0.7f }, { dKBeater, 0.75f }, { dKRing, 0.15f }, { dSTune, 225 }, { dSDepth, 5 }, { dSDamp, 0.4f }, { dSWires, 0.65f }, { dSTight, 0.75f }, { dSShell, 0.4f }, { dSRim, 0.45f }, { dHSize, 14 }, { dHOpen, 0.06f }, { dHBright, 0.65f }, { dRSize, 21 }, { dRPing, 0.7f }, { dCSize, 17 }, { dCLength, 0.45f }, { dTTune, 1 }, { dTDamp, 0.45f }, { dTSymp, 0.2f } } },
        { "Piccolo", "High, ringing, ready to be sped up", { { dKSize, 18 }, { dKTune, 2 }, { dKDamp, 0.45f }, { dKBeater, 0.5f }, { dKRing, 0.4f }, { dSTune, 300 }, { dSDepth, 3.5f }, { dSDamp, 0.15f }, { dSWires, 0.6f }, { dSTight, 0.7f }, { dSShell, 0.75f }, { dSRim, 0.55f }, { dHSize, 13 }, { dHOpen, 0.12f }, { dHBright, 0.6f }, { dRSize, 20 }, { dRPing, 0.55f }, { dCSize, 15 }, { dCLength, 0.4f }, { dTTune, 4 }, { dTDamp, 0.3f }, { dTSymp, 0.45f } } },
        { "Big and deep", "Large shells, long notes", { { dKSize, 24 }, { dKTune, -1 }, { dKDamp, 0.4f }, { dKBeater, 0.5f }, { dKRing, 0.5f }, { dSTune, 172 }, { dSDepth, 8 }, { dSDamp, 0.3f }, { dSWires, 0.65f }, { dSTight, 0.45f }, { dSShell, 0.2f }, { dSRim, 0.35f }, { dHSize, 15 }, { dHOpen, 0.15f }, { dHBright, 0.45f }, { dRSize, 22 }, { dRPing, 0.5f }, { dCSize, 19 }, { dCLength, 0.7f }, { dTTune, -3 }, { dTDamp, 0.25f }, { dTSymp, 0.45f } } },
        { "Dusty pocket", "Soft beater, fat snare, dark hats", { { dKSize, 20 }, { dKTune, 1 }, { dKDamp, 0.6f }, { dKBeater, 0.2f }, { dKRing, 0.2f }, { dSTune, 190 }, { dSDepth, 6.5f }, { dSDamp, 0.45f }, { dSWires, 0.55f }, { dSTight, 0.45f }, { dSShell, 0.1f }, { dSRim, 0.25f }, { dHSize, 14 }, { dHOpen, 0.15f }, { dHBright, 0.2f }, { dRSize, 20 }, { dRPing, 0.4f }, { dCSize, 16 }, { dCLength, 0.4f }, { dTTune, -1 }, { dTDamp, 0.5f }, { dTSymp, 0.3f } } },
        { "Jazz kit", "Small, open and tuned up", { { dKSize, 18 }, { dKTune, 3 }, { dKDamp, 0.15f }, { dKBeater, 0.15f }, { dKRing, 0.8f }, { dSTune, 245 }, { dSDepth, 5 }, { dSDamp, 0.15f }, { dSWires, 0.55f }, { dSTight, 0.5f }, { dSShell, 0.35f }, { dSRim, 0.3f }, { dHSize, 14 }, { dHOpen, 0.12f }, { dHBright, 0.4f }, { dRSize, 22 }, { dRPing, 0.45f }, { dCSize, 18 }, { dCLength, 0.7f }, { dTTune, 4 }, { dTDamp, 0.1f }, { dTSymp, 0.55f } } },
    };
    return v;
}
inline const std::vector<Preset>& tapePresets()
{
    static const std::vector<Preset> v = {
        { "One mic, 1969", "A single far mic and a hot tape machine", { { dMClose, 0.15f }, { dMOver, 0.85f }, { dMRoom, 0.5f }, { dMSize, 0.35f }, { dMCrush, 0.4f }, { dMBleed, 0.8f }, { dMWidth, 0 }, { dRTape, 0.5f }, { dRComp, 0.42f }, { dRSampler, 0.3f }, { dRVinyl, 0.3f }, { dRLow, 45 }, { dRTone, 0.55f } } },
        { "Off the record", "Funk 45, sampled and crunched", { { dMClose, 0.45f }, { dMOver, 0.6f }, { dMRoom, 0.3f }, { dMSize, 0.25f }, { dMCrush, 0.4f }, { dMBleed, 0.6f }, { dMWidth, 0.1f }, { dRTape, 0.6f }, { dRComp, 0.5f }, { dRSampler, 0.6f }, { dRVinyl, 0.6f }, { dRLow, 55 }, { dRTone, 0.42f } } },
        { "Sampler, 1994", "Resampled, squashed, bright: the darkside sound", { { dMClose, 0.5f }, { dMOver, 0.65f }, { dMRoom, 0.35f }, { dMSize, 0.3f }, { dMCrush, 0.65f }, { dMBleed, 0.5f }, { dMWidth, 0.25f }, { dRTape, 0.5f }, { dRComp, 0.6f }, { dRSampler, 0.5f }, { dRVinyl, 0.15f }, { dRLow, 60 }, { dRTone, 0.68f } } },
        { "Blown out", "Everything too loud", { { dMClose, 0.6f }, { dMOver, 0.6f }, { dMRoom, 0.7f }, { dMSize, 0.4f }, { dMCrush, 1 }, { dMBleed, 0.6f }, { dMWidth, 0.3f }, { dRTape, 1 }, { dRComp, 1 }, { dRSampler, 0.65f }, { dRVinyl, 0.1f }, { dRLow, 50 }, { dRTone, 0.6f } } },
        { "Good room", "Open, natural, wide", { { dMClose, 0.45f }, { dMOver, 0.75f }, { dMRoom, 0.55f }, { dMSize, 0.55f }, { dMCrush, 0.2f }, { dMBleed, 0.5f }, { dMWidth, 0.65f }, { dRTape, 0.2f }, { dRComp, 0.25f }, { dRSampler, 0 }, { dRVinyl, 0 }, { dRLow, 30 }, { dRTone, 0.5f } } },
        { "Studio punch", "Close mics up front, clean and hard", { { dMClose, 0.9f }, { dMOver, 0.5f }, { dMRoom, 0.25f }, { dMSize, 0.3f }, { dMCrush, 0.6f }, { dMBleed, 0.25f }, { dMWidth, 0.5f }, { dRTape, 0.4f }, { dRComp, 0.55f }, { dRSampler, 0.08f }, { dRVinyl, 0 }, { dRLow, 42 }, { dRTone, 0.6f } } },
        { "Modern record", "Tight, loud and bright: how drums sound now", { { dMClose, 0.95f }, { dMOver, 0.5f }, { dMRoom, 0.3f }, { dMSize, 0.32f }, { dMCrush, 0.55f }, { dMBleed, 0.2f }, { dMWidth, 0.7f }, { dRTape, 0.22f }, { dRComp, 0.5f }, { dRSampler, 0 }, { dRVinyl, 0 }, { dRLow, 32 }, { dRTone, 0.64f } } },
        { "Big rock room", "A huge live room, squashed till it breathes", { { dMClose, 0.8f }, { dMOver, 0.55f }, { dMRoom, 0.75f }, { dMSize, 0.7f }, { dMCrush, 0.8f }, { dMBleed, 0.35f }, { dMWidth, 0.85f }, { dRTape, 0.3f }, { dRComp, 0.45f }, { dRSampler, 0 }, { dRVinyl, 0 }, { dRLow, 34 }, { dRTone, 0.58f } } },
    };
    return v;
}
inline void usePreset (DrumSpec& d, bool kit, int i) { const auto& v = kit ? kitPresets() : tapePresets(); i = juce::jlimit (0, (int) v.size() - 1, i); for (auto& q : v[(size_t) i].set) d.p[q.first] = q.second; (kit ? d.kit : d.tape) = i; }

// the parts of a take you can keep while the rest changes: 0 kick, 1 snare, 2 hats and ride, 3 toms and crash
enum { kpKick = 1, kpSnare = 2, kpHats = 4, kpToms = 8 };
inline int partOf (int lane) { switch (lane) { case lnKick: return 0; case lnSnare: case lnStick: return 1; case lnHat: case lnOpen: case lnPedal: case lnRide: return 2; default: return 3; } }
inline const char* partName (int p) { static const char* n[4] = { "Kick", "Snare", "Hats and ride", "Toms and crash" }; return n[p & 3]; }
inline void takePart (DrumSpec& d, const DrumSpec& from, int part) { for (int l = 0; l < kNumLanes; ++l) if (partOf (l) == part) for (int s = 0; s < kDSteps; ++s) { const int q = s % std::max (16, from.bars * 16); d.v[l][s] = s < d.bars * 16 ? from.v[l][q] : 0; d.art[l][s] = s < d.bars * 16 ? from.art[l][q] : (juce::uint8) 0; } }

// ---- playing ----------------------------------------------------------------------------------------------
inline void composeAll (DrumSpec& d);
inline void compose (DrumSpec& d) { if (d.keep == 0) { composeAll (d); return; } const DrumSpec was = d; composeAll (d); for (int p = 0; p < 4; ++p) if ((d.keep >> p) & 1) for (int l = 0; l < kNumLanes; ++l) if (partOf (l) == p) { std::copy (was.v[l], was.v[l] + kDSteps, d.v[l]); std::copy (was.art[l], was.art[l] + kDSteps, d.art[l]); } }
inline void composeAll (DrumSpec& d)
{
    const auto& F = families()[(size_t) juce::jlimit (0, (int) families().size() - 1, d.family)]; pk::Rng r ((juce::uint64) d.seed * 0x9E3779B97F4A7C15ull + 99); std::memset (d.v, 0, sizeof (d.v)); std::memset (d.art, 0, sizeof (d.art)); const float busy = d.p[dBusy], gh = d.p[dGhosts], vary = d.p[dVary], fill = d.p[dFills];
    const int m0 = r.below (3), a0 = r.below (3); auto hit = [&] (int l, int s, float x, int a = 0) { d.v[l][s] = juce::jlimit (0.0f, 1.0f, x); d.art[l][s] = (juce::uint8) a; };
    for (int bar = 0; bar < d.bars; ++bar)
    {
        const bool last = bar == d.bars - 1 && d.bars > 1; const char* src = last && r.next01() < 0.35f + 0.65f * fill ? F.turn[r.below (3)] : bar % 2 == 0 ? F.main[r.next01() < vary * 0.5f ? r.below (3) : m0] : r.next01() < 0.25f + 0.75f * vary ? F.alt[r.next01() < vary ? r.below (3) : a0] : F.main[m0];
        const int o = bar * 16; for (int s = 0; s < 16; ++s) { const char k = src[s], q = src[17 + s]; if (k != '.') hit (lnKick, o + s, k == 'X' ? 0.95f : 0.72f); const int sn = F.stick || (F.keeper == 4 && q == 'x') ? lnStick : lnSnare; if (q == 'X') hit (sn, o + s, 0.96f, r.next01() < d.p[dSRim] * 0.5f ? aRim : 0); else if (q == 'x') hit (sn, o + s, sn == lnStick ? 0.85f : 0.68f); else if (q == 'o') { if (r.next01() < 0.25f + gh) hit (lnSnare, o + s, 0.2f + 0.12f * r.next01()); } else if (q == 'f') hit (sn, o + s, 0.92f, aFlam); else if (q == 'd') hit (sn, o + s, 0.6f, aDrag); else if (q == '2') hit (sn, o + s, 0.62f, aDouble); }
        // more ghosts where the left hand is free, thicker around the backbeats
        static const float where[16] = { 0, 0.15f, 0.12f, 0.4f, 0, 0.2f, 0.28f, 0.6f, 0.08f, 0.6f, 0.25f, 0.45f, 0, 0.22f, 0.3f, 0.55f };
        for (int s = 0; s < 16; ++s) if (d.v[lnSnare][o + s] <= 0 && d.v[lnStick][o + s] <= 0 && r.next01() < where[s] * std::max (0.0f, gh - 0.35f) * (d.v[lnKick][o + s] > 0 ? 0.3f : 0.8f)) hit (lnSnare, o + s, 0.16f + 0.13f * r.next01(), r.next01() < 0.08f * gh ? aDrag : 0);
        // extra kicks: between the beats, never on top of a loud snare
        for (int s = 1; s < 16; ++s) if (d.v[lnKick][o + s] <= 0 && d.v[lnSnare][o + s] < 0.5f && s % 4 != 0 && r.next01() < 0.16f * std::max (0.0f, busy - 0.4f)) hit (lnKick, o + s, 0.6f + 0.15f * r.next01());
        if (busy < 0.35f) for (int s = 1; s < 16; ++s) if (d.v[lnKick][o + s] > 0 && d.v[lnKick][o + s] < 0.8f && r.next01() < 0.7f - 2 * busy) hit (lnKick, o + s, 0);
        // the right hand keeps time
        const int hand = F.hand >= 0 ? F.hand : F.keeper == 1 ? lnRide : lnHat;
        if (F.hats != nullptr) for (int s = 0; s < 16; ++s) { const char k = F.hats[s]; if (k == '.') { if (busy > 0.6f && r.next01() < (busy - 0.6f) * 0.6f) hit (hand, o + s, 0.3f); continue; } if (k == 'o' && busy < 0.25f && r.next01() < 0.6f) continue; if (k == 'O') { hit (lnOpen, o + s, 0.72f); hit (hand, o + s, 0); continue; } hit (hand, o + s, (k == 'X' ? 0.85f : k == 'x' ? 0.66f : 0.4f) * (0.9f + 0.2f * r.next01())); }
        if (F.foot != nullptr) for (int s = 0; s < 16; ++s) if (F.foot[s] != '.') hit (lnPedal, o + s, 0.5f);
        if (F.hats == nullptr) for (int s = 0; s < 16; ++s) { const bool eighth = s % 2 == 0; const bool six = F.keeper == 3 ? r.next01() < 0.55f + 0.45f * busy : r.next01() < 0.35f * std::max (0.0f, busy - 0.45f); if (! eighth && ! six) continue; const float acc = s % 4 == 0 ? 0.8f : eighth ? 0.68f : 0.38f; hit (hand, o + s, acc * (0.9f + 0.2f * r.next01())); }
        if (F.keeper == 1 && F.foot == nullptr) { for (int s : { 4, 12 }) if (r.next01() < 0.7f) hit (lnPedal, o + s, 0.45f); if (r.next01() < 0.3f * busy) for (int s = 0; s < 16; s += 4) hit (lnPedal, o + s, 0.4f); }
        if (F.keeper == 2 && F.hats == nullptr) for (int s = 2; s < 16; s += 4) if (r.next01() < 0.3f + 0.3f * busy) { hit (lnOpen, o + s, 0.75f); hit (lnHat, o + s, 0); }
        if (F.keeper != 1 && F.hats == nullptr && r.next01() < 0.2f + 0.4f * vary) { const int s = r.next01() < 0.7f ? 14 : 6 + 4 * r.below (2); hit (lnOpen, o + s, 0.72f); hit (lnHat, o + s, 0); }
        // the fill (Fills.h)
        bool filled = false;
        if (last && r.next01() < fill)
        {
            static const int kinds[] = { fillTomRun, fillRound, fillTumble, fillRuffs, fillBig, fillClimb, fillMarch, fillLinear, fillTurn, fillRound, fillTumble, fillChatter, fillSpeed };
            const int kind = d.fill >= 0 ? d.fill : kinds[r.below ((int) std::size (kinds))]; const float q = r.next01(); const int len = fill > 0.85f && q < 0.35f ? 16 : fill > 0.6f && q < 0.7f ? 8 : q < 0.5f ? 8 : 4; juce::Random jr ((juce::int64) r.nextU32());
            if (const auto ph = fillPhrase (kind, len, jr); ph.len > 0)
                for (int s = 0; s < ph.len; ++s)
                {
                    const int a = o + 16 - ph.len + s; for (int l = 0; l < kNumLanes; ++l) hit (l, a, 0);
                    for (auto& h : ph.step[s]) { const int l = h.what == 'S' ? lnSnare : h.what == 'K' ? lnKick : h.what == 'c' ? lnHat : h.what == 'H' ? lnTomHi : h.what == 'F' ? lnTomLo : lnTomMid; hit (l, a, h.vel, l == lnKick ? (h.rep > 1 ? aDouble : 0) : h.rep == kFlam ? aFlam : h.rep == 2 ? aDouble : h.rep > 2 ? aBuzz : 0); }
                }
            filled = true;
        }
        // crash: over the top, or falling late in the turnaround the way old breaks do
        if (bar == 0 && r.next01() < d.p[dCrash] * 0.45f) { hit (lnCrash, o, 0.8f); hit (hand, o, 0); d.v[lnKick][o] = std::max (d.v[lnKick][o], 0.9f); }
        if (last && ! filled && r.next01() < d.p[dCrash]) { const int s = 10 + r.below (2); hit (lnCrash, o + s, 0.88f); hit (lnKick, o + s, 0.85f); }
        // a drummer has two hands: time-keeping gives way first
        if (last) { bool same = true; for (int l = 0; l < kNumLanes; ++l) for (int s = 0; s < 16; ++s) same = same && (d.v[l][s] > 0) == (d.v[l][o + s] > 0); if (same) { hit (lnSnare, o + 14, 0.7f, aFlam); hit (lnTomLo, o + 15, 0.75f); } }      // always some answer at the end
        for (int s = o; s < o + 16; ++s) { int hands = 0; for (int l = 0; l < kNumLanes; ++l) hands += isHand (l) && d.v[l][s] > 0; for (int l : { (int) lnHat, (int) lnOpen, (int) lnRide, (int) lnStick, (int) lnTomLo, (int) lnTomMid, (int) lnTomHi }) if (hands > 2 && d.v[l][s] > 0) { d.v[l][s] = 0; d.art[l][s] = 0; --hands; } if (d.v[lnHat][s] > 0 && d.v[lnOpen][s] > 0) d.v[lnHat][s] = 0; if (d.v[lnPedal][s] > 0 && (d.v[lnHat][s] > 0 || d.v[lnOpen][s] > 0)) d.v[lnPedal][s] = 0; }
    }
}
// it's played near enough to the song's tempo: sped up a little sounds like a record, sped up a lot sounds like a toy
inline DrumSpec makeDrummer (int family, int bars, double bpm, juce::uint32 seed)
{
    DrumSpec d; d.family = juce::jlimit (0, (int) families().size() - 1, family); const auto& F = families()[(size_t) d.family]; pk::Rng r ((juce::uint64) seed * 7 + 3); d.bars = bars; d.bpm = bpm; d.seed = seed; d.kitSeed = r.nextU32() | 1u; usePreset (d, true, F.kit); static const int tape[] = { 2, 2, 6, 6, 6, 6, 6, 6, 1, 4, 6, 4 }; usePreset (d, false, d.family < 12 ? tape[d.family] : F.tape);
    d.p[dBusy] = F.busy; d.p[dGhosts] = F.ghosts; d.p[dLoose] = F.loose; d.p[dSwing] = F.swing; { float rec = r.in ({ F.rec[0], F.rec[1] }); const float k = (float) bpm / rec; if (k > 1.35f) rec = (float) bpm / 1.2f; else if (k < 0.8f) rec = (float) bpm / 0.92f; const auto& q = drummerParams()[dRTempo]; d.p[dRTempo] = std::round (juce::jlimit (q.lo, q.hi, rec)); } compose (d); return d;
}
// ---- grooves: a player, a take of theirs, and what was asked for --------------------------------------------
inline DrumSpec grooveSpec (const Groove& q, double bpm) { auto d = makeDrummer (q.family, q.bars, bpm, q.seed); if (q.kit >= 0) usePreset (d, true, q.kit); if (q.tape >= 0) usePreset (d, false, q.tape); for (auto& x : q.set) { const auto& w = drummerParams()[x.first]; d.p[x.first] = juce::jlimit (w.lo, w.hi, x.second); } d.groove = juce::String::fromUTF8 (q.name); compose (d); return d; }
// a groove's first bar, and what it's like, for the list
struct GrooveCard { juce::String name; juce::uint8 v[4][16] {}; int family = 0, mine = -1, tags = 0; };      // v: kick, snare, hats, toms and cymbals, how hard
inline GrooveCard grooveCard (const DrumSpec& d)
{
    GrooveCard c; c.family = juce::jlimit (0, (int) families().size() - 1, d.family); int hits = 0, ghosts = 0, open = 0, stick = 0, ride = 0; for (int l = 0; l < kNumLanes; ++l) for (int s = 0; s < 16; ++s) if (const float v = d.v[l][s]; v > 0) { const int q = partOf (l); c.v[q][s] = std::max (c.v[q][s], (juce::uint8) (40 + 215 * v)); ++hits; ghosts += l == lnSnare && v < 0.4f; open += l == lnOpen; stick += l == lnStick && v > 0.5f; ride += l == lnRide; }
    c.tags = (hits > 27 ? 1 : 0) | (hits < 18 ? 2 : 0) | (d.p[dSwing] > 0.11f ? 4 : 0) | (d.p[dSwing] < 0.035f ? 8 : 0) | (ghosts >= 4 ? 16 : 0) | (ride > 3 ? 32 : 0) | (open > 1 ? 64 : 0) | (stick > 0 ? 128 : 0); return c;
}
// changing one part by hand, a bar or the lot at a time
enum LaneTool { ltClear, ltEighths, ltSixteenths, ltOffbeats, ltBeats, ltEarlier, ltLater, ltSofter, ltLouder, ltHuman, ltThin, ltMore, ltMirror };
inline void laneTool (DrumSpec& d, int l, int bar, int tool, juce::uint32 seed)      // bar -1: every bar
{
    pk::Rng r ((juce::uint64) seed * 77 + 9); const int a = bar < 0 ? 0 : bar * 16, z = bar < 0 ? d.bars * 16 : a + 16, n = z - a; auto* v = d.v[l]; auto* t = d.art[l]; auto fill = [&] (int step, int from, float x) { for (int s = a; s < z; ++s) { v[s] = (s - a) % step == from ? x * ((s % 4) == 0 ? 1.0f : 0.84f) : 0; t[s] = 0; } };
    switch (tool)
    {
        case ltClear: fill (1, 2, 0); break; case ltEighths: fill (2, 0, 0.85f); break; case ltSixteenths: fill (1, 0, 0.8f); for (int s = a + 1; s < z; s += 2) v[s] *= 0.6f; break; case ltOffbeats: fill (4, 2, 0.8f); break; case ltBeats: fill (4, 0, 0.92f); break;
        case ltEarlier: case ltLater: { const int by = tool == ltLater ? n - 1 : 1; std::rotate (v + a, v + a + by, v + z); std::rotate (t + a, t + a + by, t + z); break; } case ltSofter: for (int s = a; s < z; ++s) if (v[s] > 0) v[s] = std::max (0.08f, v[s] * 0.8f); break; case ltLouder: for (int s = a; s < z; ++s) if (v[s] > 0) v[s] = std::min (1.0f, v[s] * 1.22f); break;
        case ltHuman: for (int s = a; s < z; ++s) if (v[s] > 0) v[s] = juce::jlimit (0.08f, 1.0f, v[s] * (0.8f + 0.4f * r.next01())); break; case ltThin: for (int s = a; s < z; ++s) if (v[s] > 0 && s % 4 != 0 && r.next01() < 0.4f) v[s] = 0; break; case ltMore: for (int s = a; s < z; ++s) if (v[s] <= 0 && r.next01() < (s % 2 ? 0.3f : 0.18f)) v[s] = 0.25f + 0.35f * r.next01(); break;
        case ltMirror: std::reverse (v + a, v + z); std::reverse (t + a, t + z); break; default: break;
    }
}
inline void copyBar (DrumSpec& d, int from, int to) { for (int l = 0; l < kNumLanes; ++l) for (int s = 0; s < 16; ++s) { d.v[l][to * 16 + s] = d.v[l][from * 16 + s]; d.art[l][to * 16 + s] = d.art[l][from * 16 + s]; } }
// which family suits a style of the kit's genres
inline int familyFor (int genre, const char* style) { const juce::String s (style); switch (genre) { case 5: return s == "Jungle" ? 0 : s == "Rollers" ? 3 : 2; case 0: return 7; case 1: return 8; case 2: return 9; case 3: return 6; case 4: return 6; case 8: return 5; case 9: return s == "Hip-hop break" ? 8 : s == "Big beat" ? 1 : 0; case 10: return 11; case 11: return 5; case 12: return 1; case 13: return 9; case 14: return 9; case 15: return 2; case 16: return 10; case 17: return 2; case 18: return 2; case 19: return s == "Tearout" ? 1 : 7; default: return 8; } }

// the mix bus: three bands held together and the tallest peaks shaved, so it's loud without being flat. Run twice round, so the loop joins up
inline void glue (juce::AudioBuffer<float>& b, const float* p)
{
    using namespace studio; const int n = b.getNumSamples(); Buf x (2, n * 2); for (int c = 0; c < 2; ++c) { x.copyFrom (c, 0, b, c, 0, n); x.copyFrom (c, n, b, c, 0, n); } dense (x, 0.18f + 0.22f * p[dRComp]); clip (x, 5 + 5 * p[dRComp]); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, x, c, n, n);
}
struct Played { juce::AudioBuffer<float> audio; std::vector<float> cuts; };
using HitCache = std::map<juce::String, Mono>;
inline void kitRoom (juce::AudioBuffer<float>& b, float size, juce::uint32 seed, bool loop)
{
    pk::Rng r ((juce::uint64) seed * 31 + 7); const int n = b.getNumSamples(); const float secs = 0.28f + 1.5f * std::pow (size, 1.35f); const auto ir = studio::room (r, secs, 6 + 15 * size, 0.5f + 0.15f * size, 0.5f);
    if (! loop) { const auto w = studio::through (b, ir, (float) n / (float) kMakeRate); for (int c = 0; c < 2; ++c) { b.applyGain (c, 0, n, 0.45f); b.addFrom (c, 0, w, c, 0, std::min (n, w.getNumSamples()), 0.55f); } return; }
    // round the loop: what rings past the end is already there at the start
    const int lead = ir.getNumSamples(), total = lead + n; studio::Buf x (2, total); for (int c = 0; c < 2; ++c) for (int i = 0; i < total; ++i) x.setSample (c, i, b.getSample (c, (((i - lead) % n) + n) % n));
    const auto w = studio::through (x, ir, (float) total / (float) kMakeRate); for (int c = 0; c < 2; ++c) { b.applyGain (c, 0, n, 0.45f); b.addFrom (c, 0, w, c, lead, std::min (n, w.getNumSamples() - lead), 0.55f); }
}
// what an engineer does to each close mic: weight under the kick, crack on the snare, the boxy part taken out. Soft strokes stay soft
inline Mono finishHit (const Mono& x, int piece, float vel, const float* p, juce::uint32 seed)
{
    using namespace studio; pk::Rng r ((juce::uint64) seed * 101 + (juce::uint64) piece * 7 + 1); const float hard = juce::jlimit (0.0f, 1.0f, (vel - 0.35f) / 0.5f); Buf b (2, (int) x.size()); b.clear(); add (b, x, 1);
    switch (piece)
    {
        case pcKick: { const float hz = 58.0f * std::pow (20.0f / p[dKSize], 0.85f) * std::pow (2.0f, p[dKTune] / 12), bt = p[dKBeater]; add (b, thump (hz * 2.7f, hz, 9, 24, 130 + 110 * (1 - p[dKDamp])), 0.3f + 0.22f * hard); add (b, studio::cutLow (x, 650), (0.5f + 1.5f * bt) * (0.3f + 0.7f * hard)); add (b, burst (r, 1500, 8500, 0.010f), (0.12f + 0.4f * bt) * hard); bell (b, 330, 1.1f, -5); bell (b, 70, 0.9f, 3); bell (b, 3200, 0.9f, 2 + 3 * bt); bite (b, 0.35f * hard, -0.05f); clip (b, 1 + 3 * hard); break; }
        case pcSnare: case pcRimshot: { const float hz = p[dSTune]; add (b, thump (hz * 1.35f, hz, 9, 12, 100, 0.3f), 0.16f * hard); add (b, burst (r, 950, 14000, 0.09f, 0, 0.5f), (0.12f + 0.3f * p[dSWires]) * (0.25f + 0.75f * hard)); add (b, burst (r, 2400, 15000, 0.007f), 0.35f * hard); studio::cutLow (b, hz * 0.6f, 2); bell (b, 470, 1.2f, -2.5f); bell (b, 1600, 0.7f, 1.5f); bell (b, 4300, 0.8f, 2.5f); high (b, 9000, 2); bite (b, 0.35f * hard, 0.05f); clip (b, 1 + 3.5f * hard); break; }
        case pcTomHi: case pcTomMid: case pcTomLo: { const float hz = tomHz (piece, p); add (b, thump (hz * 1.7f, hz, 15, 40, 260 - 130 * p[dTDamp]), 0.35f); add (b, studio::cutLow (x, 450), 1.3f * (0.4f + 0.6f * hard)); add (b, burst (r, 1400, 9000, 0.012f), 0.3f * hard); bell (b, 430, 1, -5); bell (b, 3800, 0.9f, 3.5f); bite (b, 0.3f * hard, 0); clip (b, 1 + 2 * hard); break; }
        case pcHat: case pcOpen: case pcPedal: studio::cutLow (b, 380); bell (b, 1100, 1, -3); bell (b, 3400, 1.1f, -2); high (b, 9500, 1.5f); bite (b, -0.25f, 0.1f); break;
        case pcRide: case pcBell: case pcCrash: studio::cutLow (b, 260); bell (b, 900, 0.9f, -2.5f); bell (b, 2600, 1, -2); high (b, 10000, 2); break;
        default: studio::cutLow (b, 220); bell (b, 2200, 0.9f, 2); clip (b, 1);
    }
    Mono o (x.size()); const float* L = b.getReadPointer (0), * R = b.getReadPointer (1); for (size_t i = 0; i < o.size(); ++i) o[i] = 0.5f * (L[i] + R[i]); normalise (o, 1.0f); fadeEnds (o, kMakeRate); return o;
}
inline juce::String kitKey (const DrumSpec& d, int piece)      // the settings this piece's sound depends on
{
    auto range = [&] (int a, int b) { juce::String s; for (int i = a; i <= b; ++i) s << juce::String (d.p[i], 2) << ","; return s; }; const juce::String s = juce::String (d.kitSeed) + "/";
    if (piece == pcKick) return s + range (dKSize, dKRing); if (piece <= pcStick) return s + range (dSTune, dSRim); if (piece <= pcPedal) return s + range (dHSize, dHBright); if (piece <= pcCrash) return s + range (dHBright, dHBright) + range (dRSize, dCLength); return s + range (dTTune, dTDamp);
}
inline const Mono& getHit (HitCache& c, const DrumSpec& d, int piece, float vel, int take)
{
    const int lv = juce::jlimit (0, 5, (int) (vel * 5.99f)); const bool cym = piece == pcRide || piece == pcBell || piece == pcCrash; const int takes = piece == pcCrash ? 2 : cym ? 3 : piece == pcOpen ? 3 : 5, level = cym ? (lv > 3 ? 5 : 2) : lv; take = ((take % takes) + takes) % takes;
    const auto k = juce::String (piece) + ":" + juce::String (level) + ":" + juce::String (take) + ":" + kitKey (d, piece); auto it = c.find (k); if (it == c.end()) { if (c.size() > 900) c.clear(); it = c.emplace (k, finishHit (pieceHit (piece, ((float) level + 0.7f) / 6.0f, d.p, d.kitSeed, level * 10 + take), piece, ((float) level + 0.7f) / 6.0f, d.p, d.kitSeed)).first; } return it->second;
}
inline int pieceFor (int lane, int art) { static const int m[kNumLanes] = { pcCrash, pcRide, pcOpen, pcHat, pcPedal, pcTomHi, pcTomLo, pcStick, pcSnare, pcKick, pcTomMid }; return lane == lnSnare && art == aRim ? pcRimshot : lane == lnRide && art == aRim ? pcBell : m[lane]; }
struct Stroke { int lane, piece; double at; float g, vel; int take, step; };      // at: samples, at the tempo it was recorded at
inline std::vector<Stroke> strokes (const DrumSpec& d)
{
    std::vector<Stroke> out; pk::Rng r ((juce::uint64) d.seed * 40503 + 5); const double sr = kMakeRate, step = 15.0 / d.p[dRTempo] * sr; const float loose = d.p[dLoose]; float drift = 0; const int total = d.bars * 16;
    const float scale = 0.45f + 0.9f * d.p[dDynamics]; auto gauss = [&] { return (r.next01() + r.next01() + r.next01() - 1.5f) * 1.2f; };
    for (int s = 0; s < total; ++s)
    {
        drift = drift * 0.86f + gauss() * 2.4f; const float home = std::min (1.0f, (float) (total - s) / 6.0f) * std::min (1.0f, (float) s / 4.0f);      // the drift comes home at the loop point
        for (int l = 0; l < kNumLanes; ++l)
        {
            float v = d.v[l][s]; const float j = gauss(), jv = gauss(); const int take = (int) (r.nextU32() & 0xffff); if (v <= 0) continue; const int a = d.art[l][s];
            if (l == lnSnare && v < 0.4f) v *= 0.35f + 1.3f * d.p[dGhostLev]; v = juce::jlimit (0.05f, 1.0f, v * (1 + jv * 0.13f * (0.3f + loose)));
            const float ms = (drift * home + j * (l == lnKick || l == lnRide ? 2.4f : 3.4f) + (v < 0.4f ? j * 2 : 0)) * loose + (l == lnSnare || l == lnStick ? (v > 0.5f ? d.p[dBehind] : 0) : 0);
            const double at = (s + ((s & 1) ? d.p[dSwing] : 0.0f)) * step + ms * 0.001 * sr; auto add = [&] (double off, float vel, int pc, int t) { out.push_back ({ l, pc, at + off, std::pow (vel, 1.0f + scale), vel, t, s }); }; const int pc = pieceFor (l, a);
            switch (a) { case aFlam: add (-0.027 * sr, v * 0.42f, pc, take + 1); add (0, v, pc, take); break; case aDrag: add (-0.062 * sr, v * 0.38f, pc, take + 1); add (-0.031 * sr, v * 0.42f, pc, take + 2); add (0, v, pc, take); break; case aDouble: add (0, v, pc, take); add (step * 0.5, v * 0.84f, pc, take + 1); break;
                         case aBuzz: for (int k = 0; k < 6; ++k) add (step * k / 6.0 * (1 + 0.04 * k), v * (0.7f - 0.07f * (float) k), pc, take + k); break; default: add (0, v, pc, take); }
        }
    }
    std::sort (out.begin(), out.end(), [] (const Stroke& a, const Stroke& b) { return a.at < b.at; }); return out;
}
inline juce::AudioBuffer<float> respeed (const juce::AudioBuffer<float>& b, int want)
{
    const int n = b.getNumSamples(); juce::AudioBuffer<float> o (b.getNumChannels(), want); const double k = (double) n / want;
    for (int c = 0; c < b.getNumChannels(); ++c) { const float* x = b.getReadPointer (c); auto* y = o.getWritePointer (c); for (int i = 0; i < want; ++i) { const double p = i * k; const int j = (int) p; const float f = (float) (p - j); auto at = [&] (int q) { return x[((q % n) + n) % n]; }; const float a = at (j - 1), b0 = at (j), e = at (j + 1), g = at (j + 2), k0 = (e - a) * 0.5f, k1 = a - 2.5f * b0 + 2 * e - 0.5f * g, k2 = 0.5f * (g - a) + 1.5f * (b0 - e); y[i] = ((k2 * f + k1) * f + k0) * f + b0; } }
    return o;
}
inline Played play (const DrumSpec& d, HitCache& cache, const std::function<bool()>& stop = {})
{
    Played o; const double sr = kMakeRate, step = 15.0 / d.p[dRTempo] * sr; const int total = d.bars * 16, n = (int) std::round (total * step); Studio st (d.p, n, true); const auto all = strokes (d); std::vector<double> first ((size_t) total, 1.0e12);
    for (size_t i = 0; i < all.size(); ++i)
    {
        if (stop && stop()) return o; const auto& q = all[i]; int choke = 1 << 30;
        // the next stroke on the hats shuts an open one
        if (q.piece == pcOpen) { for (size_t k = 1; k <= all.size(); ++k) { const auto& w = all[(i + k) % all.size()]; const double at = w.at + (i + k >= all.size() ? n : 0); if (w.lane == lnHat || w.lane == lnPedal || w.lane == lnOpen) { choke = std::max (600, (int) (at - q.at)); break; } } }
        st.put (q.piece, getHit (cache, d, q.piece, q.vel, q.take), q.at, q.g, choke);
        const float sy = d.p[dTSymp]; if (sy > 0.02f && (q.piece == pcSnare || q.piece == pcRimshot) && q.vel > 0.35f) { st.put (pcTomHi, getHit (cache, d, pcTomHi, 0.2f, 0), q.at + 60, q.g * sy * 0.17f); st.put (pcTomLo, getHit (cache, d, pcTomLo, 0.2f, 0), q.at + 90, q.g * sy * 0.15f); }
        if (sy > 0.02f && (q.piece == pcKick || q.piece == pcTomHi || q.piece == pcTomMid || q.piece == pcTomLo)) st.put (pcSnare, getHit (cache, d, pcSnare, 0.1f, q.take), q.at + 150, q.g * sy * 0.07f);
        const bool main = q.lane >= lnTomHi || q.lane == lnCrash || q.step % 2 == 0; if (main) first[(size_t) q.step] = std::min (first[(size_t) q.step], q.at);
    }
    auto mix = st.mix (d.seed); glue (mix, d.p); st.record (mix, d.seed); studio::clip (mix, 3.5f + 3 * d.p[dRComp]); const int want = std::max (64, (int) std::round (total * 15.0 / d.bpm * sr)); o.audio = want == n ? mix : respeed (mix, want); const float top = o.audio.getMagnitude (0, want); if (top > 1.0e-5f) o.audio.applyGain (0.93f / top);
    // we know where every hit is, so the slices are exact
    o.cuts.push_back (0); for (int s = 1; s < total && o.cuts.size() < 64; ++s) if (first[(size_t) s] < 1.0e11) { const float c = (float) ((first[(size_t) s] - 0.0025 * sr) / n); if (c > o.cuts.back() + 0.35f / (float) total && c < 0.998f) o.cuts.push_back (c); }
    return o;
}
// a single hit through the same mics and tape, for the pads
inline juce::AudioBuffer<float> padHit (const DrumSpec& d, HitCache& cache, int piece, float vel, int take)
{
    float p[kNumDP]; std::copy (d.p, d.p + kNumDP, p); p[dRVinyl] = 0; p[dRComp] *= 0.3f; p[dMCrush] *= 0.5f; const Mono& x = getHit (cache, d, piece, vel, take); const int n = (int) x.size() + (int) ((0.12f + 0.7f * p[dMSize] * p[dMRoom]) * (float) kMakeRate); Studio st (p, n, false); st.put (piece, x, 0, 1);
    if (p[dTSymp] > 0.02f && piece == pcSnare && vel > 0.35f) st.put (pcTomLo, getHit (cache, d, pcTomLo, 0.2f, 0), 60, p[dTSymp] * 0.15f);
    auto b = st.mix (1); st.record (b, 1); const double k = d.bpm / d.p[dRTempo]; if (std::abs (k - 1) > 0.01) b = respeed (b, (int) (n / juce::jlimit (0.5, 2.0, k)));
    int len = b.getNumSamples(); const float top = std::max (1.0e-5f, b.getMagnitude (0, len)); b.applyGain (0.92f / top); while (len > 480 && b.getMagnitude (len - 240, 240) < 0.0015f) len -= 240; int from = 0; while (from < 960 && b.getMagnitude (from, 8) < 0.02f) from += 8; from = std::max (0, from - 16);
    juce::AudioBuffer<float> o (2, len - from); for (int c = 0; c < 2; ++c) o.copyFrom (c, 0, b, c, from, len - from); const int f = std::min (o.getNumSamples() / 4, 480); o.applyGainRamp (o.getNumSamples() - f, f, 1, 0); return o;
}
} // namespace pkit
