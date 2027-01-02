// Crate Drop - what a drop is, and how one gets written. The styles, rhythms and beats come from Assets/tables.json, which tables.js takes
// out of Crate's own Drop Builder, so the plug-in and the page write the same music.
#pragma once
#include <JuceHeader.h>
#include <map>
#include <set>

namespace drp
{
using juce::String; using juce::var;
inline String u8 (const char* s) { return String::fromUTF8 (s); }
struct Rng
{
    juce::uint32 s; explicit Rng (juce::uint32 seed) : s (seed) {}
    double f() { s += 0x6D2B79F5u; juce::uint32 t = s; t = (t ^ (t >> 15)) * (t | 1u); t ^= t + (t ^ (t >> 7)) * (t | 61u); return (double) (t ^ (t >> 14)) / 4294967296.0; }
    int n (int k) { return k <= 0 ? 0 : juce::jmin (k - 1, (int) (f() * k)); }
};
inline juce::uint32 dice() { return (juce::uint32) juce::Random::getSystemRandom().nextInt(); }
inline const var& tables() { static const var v = juce::JSON::parse (String::fromUTF8 (BinaryData::tables_json, BinaryData::tables_jsonSize)); return v; }
using juce::StringArray;
inline StringArray strings (const var& v) { StringArray a; if (auto* A = v.getArray()) for (auto& x : *A) a.add (x.toString()); return a; }

struct Style { String id, name, family, rhythm, pitch, beat, hint; double bpm = 174, swing = 0; bool snare = false; StringArray gun[2], sol[2]; };
inline const std::vector<Style>& styles()
{
    static const std::vector<Style> v = [] { std::vector<Style> o; if (auto* G = tables()["G"].getDynamicObject()) for (auto& p : G->getProperties()) { const var& q = p.value; Style s; s.id = p.name.toString(); s.name = q["n"]; s.family = q["f"]; s.rhythm = q["r"]; s.pitch = q["p"]; s.beat = q["d"]; s.hint = q["s"]; s.bpm = q["t"]; s.swing = q["sw"]; s.snare = (int) q["snare"] != 0;
        s.gun[0] = strings (q["a"]); s.gun[1] = strings (q["b"]); const var S = tables()["SOL"][juce::Identifier (s.id)]; s.sol[0] = strings (S[0]); s.sol[1] = strings (S[1]); o.push_back (std::move (s)); } return o; }();
    return v;
}
inline const Style& style (const String& id) { for (auto& s : styles()) if (s.id == id) return s; return styles().front(); }

struct Form { String id, name, seq; };
inline const std::vector<Form>& forms() { static const std::vector<Form> v = [] { std::vector<Form> o; if (auto* A = tables()["FORM"].getArray()) for (auto& x : *A) o.push_back ({ x[0], x[1], x[2] }); return o; }(); return v; }
static const char* const kKeys[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static const char* const kWho[5] = { "Call", "Response", "Second call", "Second response", "Drums" };
static const char* const kWhat[4] = { "The line everyone remembers", "Answers it. Leave it a gap to land in", "A new question for the second half", "The last word before it turns round" };
inline juce::Colour voiceColour (int i) { static const juce::uint32 c[] = { 0xffff5d73, 0xff3ec7e0, 0xffffb02e, 0xffa98bff, 0xff7ddc6a }; return juce::Colour (c[juce::jlimit (0, 4, i)]); }

struct Note { double s = 0, l = 1; int p = 0, v = 110; };           // start and length in sixteenths, half steps from the root
using Line = std::vector<Note>;

// ---- effects and movement -----------------------------------------------------------------------------------------
enum Param { pCut, pHp, pDly, pVerb, pPan, pDrv, pVol, kParams };
static const float kRest[kParams] = { 1, 0, 0, 0, 0.5f, 0, 0.8f };
static const char* const kParamName[kParams] = { "Filter", "Low cut", "Echo", "Reverb", "Pan", "Distortion", "Volume" };
struct MoveDef { const char* id; const char* name; const char* family; const char* tip; bool drums; StringArray opts; int def; const char* hold; };
inline const std::vector<MoveDef>& moves()
{
    static const std::vector<MoveDef> v = {
        { "open", "Opens up", "Filter", "Starts muffled and opens to full brightness", true, {}, 0, "cut" }, { "close", "Closes down", "Filter", "Gets darker until only the weight is left", true, {}, 0, "cut" },
        { "talk", "Talks", "Filter", "Opens and shuts its mouth on every note", false, {}, 0, "cut" }, { "wob", "Wobbles", "Filter", "The filter swings in time", false, { "1/4", "1/8", "1/8 triplet", "1/16" }, 1, "cut" },
        { "thin", "Thins out", "Filter", "The low end drains away, so the next hit lands harder", true, {}, 0, "hp" }, { "echo", "Echoes out", "Space", "The last note repeats into the gap", true, {}, 0, "dly" },
        { "throw", "Reverb throw", "Space", "The last note lands in a big room", true, {}, 0, "verb" }, { "ping", "Side to side", "Space", "Each note jumps to the other speaker", false, {}, 0, "pan" },
        { "grit", "Gets dirtier", "Dirt", "Distortion builds through the phrase. The sub stays clean", true, {}, 0, "drv" }, { "crush", "Breaks up", "Dirt", "The second half falls apart into bits", true, {}, 0, "crush" },
        { "robot", "Robot", "Dirt", "Metallic and tuned wrong", false, { "Low", "Mid", "High", "Bell" }, 1, "robot" }, { "phase", "Swirls", "Dirt", "A phaser moves through it", true, {}, 0, "phase" },
        { "pump", "Pumps", "Volume", "Ducks on every beat, like a kick is under it", false, {}, 0, "vol" }, { "swell", "Swells in", "Volume", "Comes up from almost nothing", true, {}, 0, "vol" },
        { "gate", "Chopped", "Volume", "Cut into a rhythm", true, { "8ths", "Gallop", "3-3-2", "Broken" }, 2, "gate" }, { "dead", "Stops dead", "Ending", "Silence right before the next phrase", true, { "Short", "A beat", "Two beats" }, 1, "vol" },
        { "stut", "Repeats", "Ending", "The last note gets stuck", true, { "1/8", "1/16", "1/32", "Speeds up" }, 1, "end" }, { "tape", "Tape stop", "Ending", "Winds down like someone pulled the plug", true, { "Short", "Half a bar", "A bar" }, 1, "end" },
        { "dive", "Dives", "Ending", "The last note falls in pitch", false, { "Short", "Half a bar", "A bar" }, 1, "end" }, { "rise", "Rises", "Ending", "The last note climbs into the next phrase", false, { "Short", "Half a bar", "A bar" }, 1, "end" },
        { "flip", "Backwards", "Ending", "Ends with what just played, in reverse", true, {}, 0, "end" } };
    return v;
}
inline const MoveDef* moveDef (const String& id) { for (auto& m : moves()) if (id == m.id) return &m; return nullptr; }
struct Move { String m; float a = 0.6f; bool k = false, me = false; int o = 0; String why; int param = 0; std::vector<float> draw; };     // k: on the drums. me: you asked for it. m "draw": a curve of your own
inline String holdOf (const Move& m) { if (m.m == "draw") { static const char* h[] = { "cut", "hp", "dly", "verb", "pan", "drv", "vol" }; return h[m.param]; } auto* d = moveDef (m.m); return d ? String (d->hold) : m.m; }
struct ColourDef { const char* id; const char* name; const char* tip; };
static const ColourDef kColours[7] = { { "grit", "Grit", "Distortion, with the sub left clean" }, { "wide", "Wide", "Spreads the top, keeps the sub in the middle" }, { "squash", "Squash", "Everything loud, all at once" }, { "crunch", "Crunch", "Old sampler bits" }, { "swirl", "Swirl", "A slow phaser" }, { "echo", "Echo", "Repeats in time" }, { "room", "Room", "Puts it in a space" } };

enum WinType { wCrush, wRing, wPhase, wGate, wRepeat, wTape, wBend, wReverse };
struct Win { WinType t; double a, b; float x = 0, y = 0, z = 0; };                 // in bars
struct Curve { int p; std::vector<std::pair<double, float>> pts; };               // in bars, 0 to 1
struct Shape { std::vector<Curve> au; std::vector<Win> fx; };

inline Shape shapeOf (const Move& m, int u, const Line& N)
{
    Shape o; const double a = m.a, U = u; const String& id = m.m; const int opt = m.o;
    auto ease = [&] (int p, std::initializer_list<std::pair<double, double>> f) { Curve c { p, {} }; for (auto& q : f) c.pts.push_back ({ q.first * U, (float) q.second }); o.au.push_back (std::move (c)); };
    auto lastNote = [&] (double min) { double b = -1; for (auto& n : N) if (U * 16 - n.s >= min) b = n.s; return b >= 0 ? b / 16 : std::max (0.0, U - 0.5); };
    auto end = [&] (double len) { const double s = lastNote (4); return std::make_pair (s, std::min (U, s + len)); };
    static const double LEN[3] = { 0.25, 0.5, 1 };
    if (id == "draw") { Curve c { m.param, {} }; for (size_t i = 0; i < m.draw.size(); ++i) c.pts.push_back ({ (double) i / 16, m.draw[i] }); if (! m.draw.empty()) { c.pts.push_back ({ U, m.draw.back() }); o.au.push_back (std::move (c)); } }
    else if (id == "open") ease (pCut, { { 0, 0.72 - 0.42 * a }, { 0.85, 1 }, { 1, 1 } });
    else if (id == "close") ease (pCut, { { 0, 1 }, { 0.15, 1 }, { 1, 0.66 - 0.34 * a } });
    else if (id == "talk") { const float lo = (float) (0.66 - 0.32 * a); Curve c { pCut, { { 0, lo } } }; for (auto& n : N) { const double s = n.s / 16, l = std::min (n.l / 16, U - s); c.pts.push_back ({ s, lo }); c.pts.push_back ({ s + l * 0.4, 0.97f }); c.pts.push_back ({ s + l * 0.97, lo + 0.04f }); } o.au.push_back (std::move (c)); }
    else if (id == "wob") { static const double R[4] = { 0.25, 0.125, 1.0 / 12, 0.0625 }; const double r = R[juce::jlimit (0, 3, opt)]; const float lo = (float) (0.68 - 0.33 * a); Curve c { pCut, {} }; int k = 0; for (double t = 0; t < U + 1e-6; t += r / 2, ++k) c.pts.push_back ({ std::min (t, U), k & 1 ? 0.97f : lo }); o.au.push_back (std::move (c)); }
    else if (id == "thin") ease (pHp, { { 0, 0 }, { 0.1, 0.08 }, { 1 - 0.12 / U, 0.25 + 0.42 * a }, { 1, 0 } });
    else if (id == "echo" || id == "throw") { const double s = lastNote (m.k ? 8 : 2); const float v = (float) (id == "echo" ? 0.3 + 0.7 * a : 0.25 + 0.75 * a); o.au.push_back ({ id == "echo" ? (int) pDly : (int) pVerb, { { 0, 0 }, { std::max (0.0, s - 0.01), 0 }, { s, v }, { U, v } } }); }
    else if (id == "ping") { Curve c { pPan, { { 0, 0.5f } } }; int i = 0; for (auto& n : N) { const double s = n.s / 16, l = std::min (n.l / 16, U - s); const float v = (float) (0.5 + (i++ & 1 ? 1 : -1) * 0.42 * a); c.pts.push_back ({ s, v }); c.pts.push_back ({ s + l * 0.95, v }); } o.au.push_back (std::move (c)); }
    else if (id == "grit") ease (pDrv, { { 0, 0.12 * a }, { 1, a } });
    else if (id == "crush") o.fx.push_back ({ wCrush, U / 2, U, (float) std::round (11 - 7 * a), (float) std::round (2 + 10 * a), (float) (0.55 + 0.4 * a) });
    else if (id == "robot") { static const float F[4] = { 90, 180, 320, 640 }; o.fx.push_back ({ wRing, 0, U, F[juce::jlimit (0, 3, opt)], (float) (0.25 + 0.55 * a) }); }
    else if (id == "phase") o.fx.push_back ({ wPhase, 0, U, (float) (0.35 + 0.9 * a), (float) (0.45 + 0.5 * a) });
    else if (id == "pump") { const float lo = (float) (0.8 * (1 - 0.9 * a)); Curve c { pVol, {} }; for (double t = 0; t < U - 1e-6; t += 0.25) { c.pts.push_back ({ t, lo }); c.pts.push_back ({ t + 0.16, 0.8f }); c.pts.push_back ({ t + 0.245, 0.8f }); } o.au.push_back (std::move (c)); }
    else if (id == "swell") ease (pVol, { { 0, 0.8 * (1 - 0.95 * a) }, { 0.9, 0.8 }, { 1, 0.8 } });
    else if (id == "gate") o.fx.push_back ({ wGate, 0, U, (float) juce::jlimit (0, 3, opt), (float) (0.45 + 0.55 * a) });
    else if (id == "dead") { static const double L[3] = { 0.125, 0.25, 0.5 }; const double s = U - L[juce::jlimit (0, 2, opt)]; o.au.push_back ({ pVol, { { 0, 0.8f }, { s - 0.012, 0.8f }, { s, 0 }, { U, 0 } } }); }
    else if (id == "stut") { auto e = end (0.5); o.fx.push_back ({ wRepeat, e.first, e.second, (float) juce::jlimit (0, 3, opt) }); }
    else if (id == "tape") { auto e = end (1); o.fx.push_back ({ wTape, e.first, U, (float) std::min (U - e.first, LEN[juce::jlimit (0, 2, opt)]) }); }
    else if (id == "dive" || id == "rise") { auto e = end (1); o.fx.push_back ({ wBend, e.first, U, (float) std::min (U - e.first, LEN[juce::jlimit (0, 2, opt)]), (float) (id == "dive" ? -std::round (5 + 19 * a) : std::round (3 + 9 * a)) }); }
    else if (id == "flip") { auto e = end (0.5); o.fx.push_back ({ wReverse, e.first, e.second }); }
    return o;
}

// ---- what a voice plays with ----------------------------------------------------------------------------------------
enum Kind { kLow, kSol, kSample, kHost, kHigh, kHil };      // the numbers are saved with a project, so new ones go on the end
inline bool isSynth (int kind) { return kind == kLow || kind == kSol || kind == kHigh || kind == kHil; }
struct Source
{
    int kind = kLow; String name, ident, mine;      // ident: a sample's file, or what the DAW calls a plug-in. mine: a synth sound you saved, as its own file holds it
    float macro[8] = {}; int shift = 0;              // shift: half steps, so a lead doesn't play where a bass does
    juce::MemoryBlock state; String sound;           // a hosted plug-in's own state, and the Crate Instrument sound it's on
    int rootNote = 36; bool hold = true; float tune = 0, fade = 0.02f, start = 0;      // the sampler
};
struct Voice { Source src; juce::uint32 seed = 1; bool lock = false; int oct = 0; float level = 0.8f, pan = 0; bool mute = false, solo = false; std::map<String, float> fx; };

static const char* const kDrum[8] = { "Kick", "Snare", "Clap", "Closed hat", "Open hat", "Tom", "Rim", "Perc" };
static const int kDrumNote[8] = { 36, 38, 39, 42, 46, 45, 37, 56 };
static const float kDrumLevel[8] = { 0.74f, 0.68f, 0.42f, 0.28f, 0.25f, 0.52f, 0.38f, 0.33f };
static const char* const kKit[6] = { "ac", "rock", "dnb", "neuro", "dub", "edm" };        // the order Produced.h has them in, from 1
static const char* const kKitName[6] = { "Acoustic", "Rock", "Drum & bass", "Neuro", "Dubstep", "EDM" };
constexpr int kTakes = 16;                                                                 // how many of each studio drum there are to step through
static const String kNone = "................";

struct Drop
{
    String g = "neuro", form = "trade", seq = "ABAbABAF"; int len = 8, u = 1, key = 5; bool major = false, clearSnare = true, drums = true; float en = 0.6f, sp = 0.4f, mx = 0.5f, sw = -1;
    juce::uint32 ds = 1, ms = 1; Voice v[4]; std::map<String, Line> own; std::map<int, Line> cell; std::map<int, std::vector<Move>> mv; std::map<String, float> kfx;
    float sub = 0.6f, duck = 0.65f, drumPush = 0.5f; bool mix = true, drumMute = false, drumSolo = false;      // the mix: see Rack.h
    float drumLevel = 1, rowLevel[8] = { 1, 1, 1, 1, 1, 1, 1, 1 }; StringArray beat; String kit, hit[8];   // beat and hit: empty until you choose. hit: "3/0/7" for a studio drum, or a file

    int cells() const { return juce::jmax (1, len / juce::jmax (1, u)); }
    juce::juce_wchar at (int i) const { return i >= 0 && i < seq.length() ? seq[i] : (juce::juce_wchar) '.'; }
    int voiceOf (juce::juce_wchar c) const { if (c == '.') return -1; if (c == 'F') return u > 1 ? 3 : 1; const int k = (int) juce::CharacterFunctions::toUpperCase (c) - 'A'; return k >= 0 && k < 4 ? k : -1; }
    int root() const { const int r = 24 + key; return r < 28 ? r + 12 : r; }
    int base (int p) const { return root() + v[p].src.shift + v[p].oct * 12; }
    bool inScale (int p) const { static const int M[7] = { 0, 2, 4, 5, 7, 9, 11 }, m[7] = { 0, 2, 3, 5, 7, 8, 10 }; const int k = ((p % 12) + 12) % 12; for (int i = 0; i < 7; ++i) if ((major ? M : m)[i] == k) return true; return false; }
    int stepScale (int p, int d) const { do p += d; while (! inScale (p)); return juce::jlimit (-24, 24, p); }
    double swing() const { return sw >= 0 ? sw : style (g).swing; }
    String kitId() const { return kit.isNotEmpty() ? kit : tables()["SDST"][juce::Identifier (g)].toString(); }
    int flavour() const { for (int i = 0; i < 6; ++i) if (kitId() == kKit[i]) return i + 1; return 3; }

    StringArray rows() const
    {
        if (beat.size() == 8) return beat; StringArray r; const auto& s = style (g); const auto pat = strings (tables()["D2"][juce::Identifier (s.beat)]);
        for (int i = 0; i < 8; ++i) r.add (i < pat.size() ? pat[i] : kNone); if (en > 0.5f && s.beat != "half") r.set (4, s.family == "dnb" ? "..............x." : "..x...x...x...x."); if (en > 0.7f) r.set (6, "...x..x....x..x."); return r;
    }
    String hitId (int row) const { if (hit[row].isNotEmpty()) return hit[row]; Rng r (ds ^ (juce::uint32) (row * 7919)); return String (flavour()) + "/" + String (row) + "/" + String (1 + r.n (kTakes)); }

    // which lanes are heard: one bit each, with the drums last
    int heard() const { int mute = drumMute ? 16 : 0, solo = drumSolo ? 16 : 0; for (int i = 0; i < 4; ++i) { mute |= v[i].mute ? 1 << i : 0; solo |= v[i].solo ? 1 << i : 0; } return solo ? solo : 31 & ~mute; }
    String shape() const { String f = forms().front().seq; for (auto& x : forms()) if (x.id == form) f = x.seq; String s; const int n = cells(); for (int i = 0; i < n; ++i) { const int k = i % 8; s << String::charToString (i == n - 1 && n > 2 ? f[7] : k == 7 ? (juce::juce_wchar) 'b' : f[k]); } return s; }

    // one phrase, worked out from the voice's own dice
    Line phrase (juce::juce_wchar ch) const
    {
        Line out; if (ch == '.') return out; const bool fill = ch == 'F'; const int L = voiceOf (ch); if (L < 0) return out; const bool alt = ! fill && juce::CharacterFunctions::isLowerCase (ch); const auto& q = style (g); Rng r (v[L].seed), w (v[L].seed ^ 0x5bd1e995u); const int n = u * 16;
        const bool call = L == 0 || L == 2; auto bank = strings (tables()["R"][juce::Identifier (q.rhythm)][call ? 0 : 1]); if (bank.isEmpty()) return out; std::vector<String> by; for (auto& b : bank) by.push_back (b); auto hits = [] (const String& s) { return s.retainCharacters ("x").length(); };
        std::stable_sort (by.begin(), by.end(), [&] (const String& a, const String& b) { return hits (a) < hits (b); });
        auto choose = [&] { return by[(size_t) juce::jlimit (0, (int) by.size() - 1, (int) std::floor ((en * 0.65 + r.f() * 0.55) * (double) by.size()))]; }; const auto FILL = strings (tables()["FILL"]); std::string str;
        for (int k = 0; k < u; ++k) { auto s = (fill && k == u - 1 ? FILL[w.n (FILL.size())] : choose()).toStdString(); if (u > 1 && ! fill && call && k == 1 && r.f() < 0.5) for (size_t i = 9; i < s.size(); ++i) if (s[i] == 'x') s[i] = '.'; str += s; }
        if (alt) { const auto s = bank[w.n (bank.size())].toStdString(); const int c = n - (w.f() < 0.5 ? 8 : 6); str = str.substr (0, (size_t) c) + s.substr ((size_t) (c % 16)); }
        std::vector<int> P; if (auto* A = tables()["P"][juce::Identifier (q.pitch)].getArray()) for (auto& x : *A) P.push_back ((int) x); if (P.empty()) P.push_back (0);
        int p = 0, k = 0;
        for (int i = 0; i < n && i < (int) str.size(); ++i)
        {
            if (str[(size_t) i] != 'x') continue; int l = 1; while (i + l < n && str[(size_t) (i + l)] == '-') ++l;
            const double tone = r.f(); if (k && tone > 0.45) p = P[(size_t) r.n ((int) P.size())]; else if (! k) p = 0; if (alt && i > n - 8 && w.f() < 0.6) p = P[(size_t) w.n ((int) P.size())]; if (fill && i >= n - 8) p = (i - (n - 8)) >> 1; ++k;
            if (sp > 0.3f && ! fill && k > 2 && w.f() < (sp - 0.3) * 0.9) continue; out.push_back ({ (double) i, (double) l, juce::jlimit (-7, 12, p), i % 4 == 0 ? 118 : 104 });
        }
        if (en > 0.55f && ! fill) { const auto was = out; for (size_t i = 0; i < was.size(); ++i) if (was[i].l >= 3 && w.f() < (en - 0.5) * 0.7) { const double l = was[i].l - 1, c = std::max (1.0, std::floor (l / 2)); out.push_back ({ was[i].s + c, l - c + 1, was[i].p, 92 }); out[i].l = c; } }
        std::sort (out.begin(), out.end(), [] (auto& a, auto& b) { return a.s < b.s; }); return out;
    }
    // leave the snare alone: nothing starts on it, and nothing rings over it
    Line clear (Line N) const
    {
        if (! clearSnare || ! drums) return N; const auto R = rows(); auto on = [&] (int i) { return R[1][i % 16] == 'x' || R[2][i % 16] == 'x'; }; Line out;
        for (auto x : N) { int s = (int) x.s, l = (int) x.l; if (on (s)) { ++s; --l; } for (int k = 1; k < l; ++k) if (on (s + k)) { l = k; break; } if (l > 0) { x.s = s; x.l = l; out.push_back (x); } } return out;
    }
    static String letter (juce::juce_wchar c) { return String::charToString (c); }
    int mine (int i) const { const auto c = at (i); return cell.count (i) ? 2 : own.count (letter (c)) ? 1 : 0; }      // 2: this phrase only, 1: every phrase with its letter
    Line line (int i, juce::juce_wchar as = 0) const
    {
        const auto ch = as ? as : at (i); if (ch == '.') return {}; if (! as) { auto c = cell.find (i); if (c != cell.end()) return c->second; } auto o = own.find (letter (ch)); if (o != own.end()) return o->second;
        // a changed ending follows the line you wrote: same start, new last few notes
        const auto U = juce::CharacterFunctions::toUpperCase (ch); if (U != ch) { auto q = own.find (letter (U)); if (q != own.end()) { const double c = u * 16 - 6; Line N; for (auto x : q->second) if (x.s < c) { x.l = std::min (x.l, c - x.s); N.push_back (x); } for (auto& x : clear (phrase (ch))) if (x.s >= c) N.push_back (x); return N; } }
        return clear (phrase (ch));
    }
    static void tidy (Line& N, double n)
    {
        N.erase (std::remove_if (N.begin(), N.end(), [n] (auto& x) { return x.s >= n || x.l <= 0; }), N.end()); std::stable_sort (N.begin(), N.end(), [] (auto& a, auto& b) { return a.s < b.s; });
        for (size_t i = 0; i + 1 < N.size();) { if (N[i + 1].s - N[i].s < 0.01) N.erase (N.begin() + (long) i); else { N[i].l = std::max (0.25, std::min (N[i].l, N[i + 1].s - N[i].s)); ++i; } } if (! N.empty()) N.back().l = std::min (N.back().l, n - N.back().s);
    }
    void keep (int i, Line N, bool one) { tidy (N, u * 16); if (one || mine (i) == 2) cell[i] = N; else own[letter (at (i))] = N; }

    // Crate's own ideas for effects. Yours are never touched. keepCall: leave the first call as it is
    void plan (bool keepCall = false)
    {
        const var q = tables()["MIX"][juce::Identifier (g)]; const int n = cells(); auto old = mv; mv.clear(); std::set<int> seen; Rng r0 (ms); String ownMove[4]; double ownOdds[4]; const auto answers = strings (q[1]); for (int k = 0; k < 4; ++k) { ownMove[k] = answers[r0.n (answers.size())]; ownOdds[k] = r0.f(); }
        for (int i = 0; i < n; ++i)
        {
            const auto ch = at (i); const int L = voiceOf (ch); std::vector<Move> mineM, out; for (auto& m : old[i]) if (m.me) mineM.push_back (m); Rng r (ms ^ (juce::uint32) ((juce::uint32) i * 2654435761u));
            auto put = [&] (const String& id, bool k, const char* why) { auto* d = moveDef (id); if (d == nullptr || (k && ! d->drums)) return; Move m; m.m = id; m.k = k; m.o = d->def; m.why = why; m.a = (float) juce::jlimit (0.0, 1.0, 0.3 + 0.5 * mx + (r.f() - 0.5) * 0.24); for (auto* V : { &out, &mineM }) for (auto& z : *V) if (z.k == k && holdOf (z) == holdOf (m)) return; out.push_back (m); };
            auto pick = [&] (const StringArray& a) { return a[r.n (a.size())]; };
            if (keepCall && (ch == 'A' || ch == 'a' || (L >= 0 && v[L].lock))) { if (! old[i].empty()) mv[i] = old[i]; if (L >= 0) seen.insert (L); continue; }
            if (mx > 0 && L >= 0)
            {
                const bool call = L == 0 || L == 2, again = seen.count (L) > 0;
                if (ch == 'F') { if (r.f() < 0.55 + mx / 2) put (pick (strings (q[3])), false, "fill"); if (r.f() < mx * 0.9) put (pick (style (g).family == "dnb" ? StringArray { "dead", "thin", "stut" } : StringArray { "dead", "thin", "echo" }), true, "drum"); }
                else { if (call && again && r.f() < mx * 0.7) put (pick (strings (q[0])), false, "again"); if (! call && ownOdds[L] < 0.35 + mx * 0.65) put (ownMove[L], false, "ans"); if (juce::CharacterFunctions::isLowerCase (ch) && r.f() < 0.3 + mx * 0.6) put (pick (strings (q[2])), false, "end"); if (i == n - 1 && n > 1 && out.empty()) put (pick (strings (q[2])), false, "turn"); }
                seen.insert (L);
            }
            mineM.insert (mineM.end(), out.begin(), out.end()); if (! mineM.empty()) mv[i] = mineM;
        }
    }
    // ---- writing from nothing
    // phrases laid out and waiting, with no notes, no effects and no drums written for you beyond a plain beat
    void blank()
    {
        seq = shape().toUpperCase().replaceCharacter ('F', 'B'); own.clear(); cell.clear(); mv.clear(); kfx.clear(); mx = 0; clearSnare = false; for (auto* l : { "A", "B", "C", "D" }) own[l] = {}; for (auto& x : v) x.fx.clear();
    }
    StringArray rhythms (int i) const { const int L = voiceOf (at (i)); auto b = strings (tables()["R"][juce::Identifier (style (g).rhythm)][L == 1 || L == 3 ? 1 : 0]); const auto F = strings (tables()["FILL"]); for (int k = 0; b.size() < 8 && k < F.size(); ++k) b.add (F[k]); while (b.size() > 8) b.remove (b.size() - 1); return b; }
    Line withRhythm (int i, const String& r) const { const auto was = line (i); Line N; size_t k = 0; const int n = u * 16; for (int s = 0; s < n; ++s) { if (r[s % 16] != 'x') continue; int l = 1; while (s % 16 + l < 16 && r[s % 16 + l] == '-') ++l; N.push_back ({ (double) s, (double) l, was.empty() ? 0 : was[k % was.size()].p, s % 4 ? 104 : 118 }); ++k; } return N; }
    struct Tune { const char* name; std::vector<int> p; bool dark; };
    static const std::vector<Tune>& tunes() { static const std::vector<Tune> t { { "Root", { 0 }, false }, { "Octaves", { 0, 12, 0, 0 }, false }, { "Creep", { 0, 0, 1, 0 }, true }, { "Climb", { 0, 3, 5, 7 }, false }, { "Fall", { 7, 5, 3, 0 }, false }, { "Tease", { 0, 0, 0, 7 }, false }, { "Hook", { 0, 10, 7, 12 }, false }, { "Dark", { 0, -2, 3, 1 }, true } }; return t; }
    Line withTune (int i, int t) const { auto N = line (i); if (N.empty()) N = withRhythm (i, rhythms (i)[0]); const auto& T = tunes()[(size_t) t]; for (size_t k = 0; k < N.size(); ++k) { N[k].p = T.p[k % T.p.size()]; if (! T.dark && ! inScale (N[k].p)) N[k].p = stepScale (N[k].p, -1); } return N; }
    // an answer to a phrase: it speaks where the call left room, and turns the tune round. Returns the phrase it was written in, or -1
    int answer (int i)
    {
        const auto N = line (i); const int n = u * 16, me = voiceOf (at (i)); if (N.empty() || me < 0 || cells() < 2) return -1; const int to = (i + 1) % cells(); auto ch = at (to); if (voiceOf (ch) == me || ch == '.' || ch == 'F') ch = (juce::juce_wchar) (me == 0 ? 'B' : me == 2 ? 'D' : 'A');
        auto covered = [&] (int s) { for (auto& x : N) if (x.s <= s && s < x.s + x.l) return true; return false; }; int best = 0, off = n / 2; for (int s = 0; s < n; ++s) { if (covered (s)) continue; int w = 0; for (int q = s; q < std::min (n, s + n / 2); ++q) w += ! covered (q); if (w > best) { best = w; off = s; } }
        Line A; for (auto x : N) { x.s = std::fmod (x.s + off, n); x.l = std::min (x.l, n - x.s); A.push_back (x); } std::sort (A.begin(), A.end(), [] (auto& a, auto& b) { return a.s < b.s; }); const size_t c = N.size(); for (size_t k = 0; k < A.size(); ++k) { const int p = N[c - 1 - k % c].p; A[k].p = k + 1 == A.size() ? 0 : juce::jlimit (-12, 12, p == 0 && k % 3 == 1 ? stepScale (0, 1) : p); } tidy (A, n);
        while (seq.length() < cells()) seq << "."; seq = seq.substring (0, to) + letter (ch) + seq.substring (to + 1); cell.erase (to); own[letter (ch)] = A; return to;
    }
    void copyPhrase (int from, int to) { if (from == to || from < 0 || to < 0 || from >= cells() || to >= cells()) return; while (seq.length() < cells()) seq << "."; seq = seq.substring (0, to) + letter (at (from)) + seq.substring (to + 1); auto c = cell.find (from); if (c != cell.end()) cell[to] = Line (c->second); else cell.erase (to); auto f = mv.find (from); if (f != mv.end()) mv[to] = std::vector<Move> (f->second); else mv.erase (to); }
    void colour (int L) { const auto c = tables()["COL"][juce::Identifier (g)][L & 1].toString(); v[L].fx.clear(); if (c.isNotEmpty() && mx > 0) v[L].fx[c] = 0.25f + 0.35f * mx; }
    Move& give (int i, const String& id, bool k) { Move m; m.m = id; m.k = k; m.me = true; if (auto* d = moveDef (id)) m.o = d->def; auto& V = mv[i]; V.erase (std::remove_if (V.begin(), V.end(), [&] (auto& z) { return z.k == k && holdOf (z) == holdOf (m); }), V.end()); V.push_back (m); return V.back(); }
    void newBeat()
    {
        const auto& s = style (g); auto& r = juce::Random::getSystemRandom(); const String f = s.beat == "half" ? "half" : s.family == "dnb" ? "dnb" : s.beat == "ukg" ? "two" : "four"; const var B = tables()["BEATS"][juce::Identifier (f)]; const auto b = strings (B[r.nextInt (B.size())]);
        static const char* H[] = { "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx", "x.xxx.xxx.xxx.xx", "..x...x...x...x.", "x.xxxxx.x.xxxxx." }; auto p = rows(); const bool four = f == "four"; p.set (0, b[0]); p.set (1, four && r.nextFloat() < 0.6f ? kNone : b[1]); p.set (2, four || r.nextFloat() < 0.25f ? String ("....x.......x...") : kNone); p.set (3, H[r.nextInt (5)]);
        p.set (4, r.nextFloat() < 0.5f ? String ("..............x.") : r.nextFloat() < 0.5f ? String ("..x...x...x...x.") : kNone); p.set (6, r.nextFloat() < 0.4f ? String ("...x..x....x..x.") : kNone); p.set (7, r.nextFloat() < 0.35f ? String ("......x......x..") : kNone); beat = p;
    }

    // ---- saving
    static var lineVar (const Line& N) { juce::Array<var> a; for (auto& x : N) { juce::Array<var> q; q.add (x.s); q.add (x.l); q.add (x.p); q.add (x.v); a.add (q); } return a; }
    static Line lineFrom (const var& x) { Line N; if (auto* A = x.getArray()) for (auto& q : *A) { Note n; n.s = juce::jlimit (0.0, 64.0, (double) q[0]); n.l = juce::jlimit (0.05, 64.0, (double) q[1]); n.p = juce::jlimit (-36, 36, (int) q[2]); n.v = juce::jlimit (1, 127, (int) q[3]); N.push_back (n); } return N; }
    static var fxVar (const std::map<String, float>& f) { auto* o = new juce::DynamicObject(); for (auto& x : f) o->setProperty (x.first, x.second); return o; }
    static std::map<String, float> fxFrom (const var& x) { std::map<String, float> m; if (auto* o = x.getDynamicObject()) for (auto& p : o->getProperties()) m[p.name.toString()] = juce::jlimit (0.0f, 1.0f, (float) p.value); return m; }
    var toVar() const
    {
        auto* o = new juce::DynamicObject(); const var keepO (o); auto S = [&] (const char* k, const var& x) { o->setProperty (k, x); }; S ("g", g); S ("form", form); S ("seq", seq); S ("len", len); S ("u", u); S ("key", key); S ("major", major); S ("clear", clearSnare); S ("drums", drums); S ("en", en); S ("sp", sp); S ("mx", mx); S ("sw", sw); S ("ds", (juce::int64) ds); S ("ms", (juce::int64) ms); S ("kit", kit); S ("dl", drumLevel); S ("beat", beat.joinIntoString ("|")); S ("kfx", fxVar (kfx)); S ("sub", sub); S ("duck", duck); S ("push", drumPush); S ("mix", mix); S ("kmute", drumMute); S ("ksolo", drumSolo);
        juce::Array<var> h, rl, V, M; for (int i = 0; i < 8; ++i) { h.add (hit[i]); rl.add (rowLevel[i]); } S ("hit", h); S ("rl", rl);
        for (auto& x : v)
        {
            auto* q = new juce::DynamicObject(); auto P = [q] (const char* k, const var& y) { q->setProperty (k, y); }; auto& s = x.src; P ("kind", s.kind); P ("name", s.name); P ("ident", s.ident); P ("mine", s.mine); P ("shift", s.shift); P ("sound", s.sound); if (s.state.getSize() > 0) P ("state", s.state.toBase64Encoding()); P ("root", s.rootNote); P ("hold", s.hold); P ("tune", s.tune); P ("fade", s.fade); P ("start", s.start);
            juce::Array<var> m; for (float y : s.macro) m.add (y); P ("macro", m); P ("seed", (juce::int64) x.seed); P ("lock", x.lock); P ("oct", x.oct); P ("level", x.level); P ("pan", x.pan); P ("mute", x.mute); P ("solo", x.solo); P ("fx", fxVar (x.fx)); V.add (var (q));
        }
        S ("v", V); auto* ow = new juce::DynamicObject(); for (auto& x : own) ow->setProperty ("n" + String::toHexString ((int) x.first[0]), lineVar (x.second)); S ("own", var (ow)); auto* ce = new juce::DynamicObject(); for (auto& x : cell) ce->setProperty ("c" + String (x.first), lineVar (x.second)); S ("cell", var (ce));
        for (auto& x : mv) for (auto& m : x.second) { auto* q = new juce::DynamicObject(); q->setProperty ("i", x.first); q->setProperty ("m", m.m); q->setProperty ("a", m.a); q->setProperty ("k", m.k); q->setProperty ("me", m.me); q->setProperty ("o", m.o); q->setProperty ("y", m.why); q->setProperty ("p", m.param); if (! m.draw.empty()) { juce::Array<var> d; for (float y : m.draw) d.add (y); q->setProperty ("d", d); } M.add (var (q)); } S ("mv", M);
        return keepO;
    }
    static Drop fromVar (const var& x)
    {
        Drop d; if (! x.isObject()) return d; d.g = style (x["g"].toString()).id; d.form = x["form"]; d.len = juce::jlimit (1, 32, (int) x["len"]); d.u = juce::jlimit (1, 2, (int) x["u"]); d.seq = x["seq"].toString().retainCharacters ("AaBbCcDdF.").paddedRight ('.', d.cells()).substring (0, d.cells()); d.key = juce::jlimit (0, 11, (int) x["key"]); d.major = x["major"]; d.clearSnare = x["clear"]; d.drums = x["drums"];
        auto f = [&] (const char* k, float lo, float hi) { return juce::jlimit (lo, hi, (float) x[k]); }; d.en = f ("en", 0, 1); d.sp = f ("sp", 0, 1); d.mx = f ("mx", 0, 1); d.sw = f ("sw", -1, 0.6f); d.ds = (juce::uint32) (juce::int64) x["ds"]; d.ms = (juce::uint32) (juce::int64) x["ms"]; d.kit = x["kit"]; d.drumLevel = f ("dl", 0, 2); d.kfx = fxFrom (x["kfx"]); if (x.hasProperty ("sub")) { d.sub = f ("sub", 0, 1); d.duck = f ("duck", 0, 1); d.drumPush = f ("push", 0, 1); d.mix = x["mix"]; d.drumMute = x["kmute"]; d.drumSolo = x["ksolo"]; }
        d.beat = StringArray::fromTokens (x["beat"].toString(), "|", ""); if (d.beat.size() != 8) d.beat.clear(); for (auto& b : d.beat) b = b.retainCharacters ("x.").paddedRight ('.', 16).substring (0, 16); for (int i = 0; i < 8; ++i) { d.hit[i] = x["hit"][i].toString(); if (x["rl"].size() == 8) d.rowLevel[i] = juce::jlimit (0.0f, 2.0f, (float) x["rl"][i]); }
        for (int i = 0; i < 4 && i < x["v"].size(); ++i)
        {
            const var q = x["v"][i]; auto& V = d.v[i]; auto& s = V.src; s.kind = juce::jlimit (0, 4, (int) q["kind"]); s.name = q["name"]; s.ident = q["ident"]; s.mine = q["mine"]; s.sound = q["sound"]; s.shift = juce::jlimit (-48, 48, (int) q["shift"]); if (q["state"].toString().isNotEmpty()) s.state.fromBase64Encoding (q["state"].toString()); s.rootNote = juce::jlimit (0, 127, (int) q["root"]); s.hold = q["hold"]; s.tune = juce::jlimit (-24.0f, 24.0f, (float) q["tune"]); s.fade = juce::jlimit (0.0f, 2.0f, (float) q["fade"]); s.start = juce::jlimit (0.0f, 0.99f, (float) q["start"]);
            for (int k = 0; k < 8 && k < q["macro"].size(); ++k) s.macro[k] = juce::jlimit (0.0f, 1.0f, (float) q["macro"][k]); V.seed = (juce::uint32) (juce::int64) q["seed"]; V.lock = q["lock"]; V.oct = juce::jlimit (-3, 3, (int) q["oct"]); V.level = juce::jlimit (0.0f, 1.5f, (float) q["level"]); V.pan = juce::jlimit (-1.0f, 1.0f, (float) q["pan"]); V.mute = q["mute"]; V.solo = q["solo"]; V.fx = fxFrom (q["fx"]);
        }
        if (auto* o = x["own"].getDynamicObject()) for (auto& p : o->getProperties()) d.own[letter ((juce::juce_wchar) p.name.toString().substring (1).getHexValue32())] = lineFrom (p.value); if (auto* o = x["cell"].getDynamicObject()) for (auto& p : o->getProperties()) d.cell[p.name.toString().substring (1).getIntValue()] = lineFrom (p.value);
        if (auto* A = x["mv"].getArray()) for (auto& q : *A) { Move m; m.m = q["m"]; if (m.m != "draw" && moveDef (m.m) == nullptr) continue; m.a = juce::jlimit (0.0f, 1.0f, (float) q["a"]); m.k = q["k"]; m.me = q["me"]; m.o = q["o"]; m.why = q["y"]; m.param = juce::jlimit (0, (int) kParams - 1, (int) q["p"]); if (auto* D = q["d"].getArray()) for (auto& y : *D) m.draw.push_back (juce::jlimit (0.0f, 1.0f, (float) y)); d.mv[(int) q["i"]].push_back (std::move (m)); }
        return d;
    }
};

// ---- everything one lane plays, worked out ahead so the audio side only reads it -------------------------------------
struct Ev { double at, len; int note, vel; };               // in beats
struct Lane { std::vector<Ev> ev; std::vector<std::pair<double, float>> au[kParams]; std::vector<Win> wins; float col[7] = {}; bool used = false; };   // curves and windows in beats
// how each lane is brought to the same loudness. hi and lo: gains above and below 105 Hz. sine: how loud a clean sub plays under a sound that hasn't got one of its own
struct Trim { float hi = 1, lo = 1, sine = 0; };
struct Program { double beats = 32, phrase = 4; Lane lane[5]; float level[5] = {}, pan[4] = {}, row[8] = {}; bool mix = false; float duck = 0; Trim trim[5]; int heard = 31; std::vector<std::pair<double, float>> hits; };

inline Lane laneOf (const Drop& d, int w)
{
    Lane o; const bool K = w == 4; const auto& fx = K ? d.kfx : d.v[w].fx; for (int c = 0; c < 7; ++c) { auto f = fx.find (kColours[c].id); if (f != fx.end()) o.col[c] = f->second; }
    Line pulse; for (int i = 0; i < d.u * 8; ++i) pulse.push_back ({ i * 2.0, 2, 0, 100 }); const int n = d.cells();
    if (! K) for (int i = 0; i < n; ++i) { if (d.voiceOf (d.at (i)) != w) continue; for (auto& x : d.line (i)) o.ev.push_back ({ (i * d.u * 16 + x.s) / 4, x.l / 4, juce::jlimit (0, 127, d.base (w) + x.p), x.v }); }
    else if (d.drums) { const auto R = d.rows(); const double sw = d.swing(); const int bars = d.len, every = juce::jlimit (4, 8, d.len); Rng r (d.ds ^ 77); for (int b = 0; b < bars; ++b) { const bool fill = b % every == every - 1; for (int i = 0; i < 16; ++i) for (int v = 0; v < 8; ++v) { bool on = R[v][i] == 'x'; int vel = v == 3 ? (i % 4 == 0 ? 112 : i % 2 ? 78 : 94) : v >= 5 ? 96 : 120;
            if (fill && i >= 12) { if (v == 1 && r.f() < 0.35 + 0.35 * d.en) { on = true; vel = 74 + (i - 12) * 13; } if (v == 3) on = on && r.f() < 0.5; if (v == 0 && i > 12) on = false; } if (on) o.ev.push_back ({ b * 4 + (i + (i & 1 ? sw : 0)) / 4, 0.24, kDrumNote[v], vel }); } } }
    o.used = ! o.ev.empty(); std::stable_sort (o.ev.begin(), o.ev.end(), [] (auto& a, auto& b) { return a.at < b.at; });
    for (auto& c : d.mv)
    {
        const int i = c.first; if (i < 0 || i >= n) continue; const double at = i * d.u, U = d.u;
        for (auto& m : c.second)
        {
            if (m.k != K || (! K && d.voiceOf (d.at (i)) != w)) continue; const auto s = shapeOf (m, d.u, K ? pulse : d.line (i));
            for (auto& q : s.au) { auto& P = o.au[q.p]; const float z = kRest[q.p]; if (q.pts.empty()) continue; double t0 = at + 0.006; if (P.empty() && at <= 0) t0 = at; else if (! P.empty() && P.back().first > at * 4) { P.pop_back(); } else P.push_back ({ std::max (0.0, at - 0.006) * 4, z });
                bool first = true; for (auto& x : q.pts) { double t = at + juce::jlimit (0.0, U, x.first); if (first) t = std::max (t, t0); first = false; P.push_back ({ t * 4, juce::jlimit (0.0f, 1.0f, x.second) }); } P.push_back ({ (at + U) * 4, P.back().second }); P.push_back ({ (at + U + 0.006) * 4, z }); double t = -1; for (auto& x : P) { x.first = std::max (x.first, t); t = x.first; } }
            for (auto q : s.fx) { q.a = (at + q.a) * 4; q.b = (at + q.b) * 4; o.wins.push_back (q); }
        }
    }
    return o;
}
inline std::shared_ptr<const Program> programOf (const Drop& d)
{
    auto p = std::make_shared<Program>(); p->beats = d.len * 4; p->phrase = d.u * 4; for (int i = 0; i < 5; ++i) { p->lane[i] = laneOf (d, i); p->level[i] = i < 4 ? d.v[i].level : d.drumLevel; if (i < 4) p->pan[i] = d.v[i].pan; } for (int i = 0; i < 8; ++i) p->row[i] = kDrumLevel[i] * d.rowLevel[i]; p->mix = d.mix; p->duck = d.duck; p->heard = d.heard();
    if (p->heard & 16) for (auto& e : p->lane[4].ev) if (e.note == kDrumNote[0] || ((e.note == kDrumNote[1] || e.note == kDrumNote[2]) && e.vel > 100)) p->hits.push_back ({ e.at, e.note == kDrumNote[0] ? 1.0f : 0.5f }); return p;
}
} // namespace drp
