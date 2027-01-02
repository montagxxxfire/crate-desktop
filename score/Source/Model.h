// Crate Score - the music: scores, chords, whole pieces and classical passages, worked out the same way as in Crate
#pragma once
#include "Ensemble.h"
#include "Roll.h"
#include <map>
#include <set>
#include <functional>

namespace cs
{
using juce::String; using juce::var;
constexpr int RLO = 24, RHI = 96, kSec = 4;
inline const char* secId (int i) { static const char* s[] = { "I", "A", "B", "O" }; return s[i & 3]; }
inline const char* secName (int i) { static const char* s[] = { "Intro", "Main A", "Main B", "Outro" }; return s[i & 3]; }
inline int secFrom (const String& s) { for (int i = 0; i < 4; ++i) if (s == secId (i)) return i; return 1; }
inline const char* keyName (int k) { static const char* s[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return s[((k % 12) + 12) % 12]; }
inline double jround (double x) { return std::floor (x + 0.5); }

struct Rng { juce::uint32 a; explicit Rng (juce::uint32 s) : a (s == 0 ? 1 : s) {} double operator()() { a += 0x6D2B79F5u; juce::uint32 t = (a ^ (a >> 15)) * (1u | a); t = (t + (t ^ (t >> 7)) * (61u | t)) ^ t; return (double) (t ^ (t >> 14)) / 4294967296.0; } };

struct Chord
{
    int d = 0; char q = 'M'; int b = 1, n = 0; std::array<int, 12> iv {}; String r;
    bool same (const Chord& o) const { return d == o.d && q == o.q; }
    var toVar() const { auto* o = new juce::DynamicObject(); o->setProperty ("d", d); o->setProperty ("q", String::charToString (q)); o->setProperty ("b", b); o->setProperty ("r", r); if (n > 0) { juce::Array<var> a; for (int i = 0; i < n; ++i) a.add (iv[(size_t) i]); o->setProperty ("iv", a); } return var (o); }
    static Chord from (const var& v) { Chord c; c.d = juce::jlimit (0, 11, (int) v.getProperty ("d", 0)); const String q = v.getProperty ("q", "M").toString(); c.q = q.isEmpty() ? 'M' : (char) q[0]; if (! String ("MmDd").containsChar (c.q)) c.q = 'M'; c.b = juce::jlimit (1, 4, (int) v.getProperty ("b", 1)); c.r = v.getProperty ("r", "").toString(); if (auto* a = v.getProperty ("iv", var()).getArray()) for (auto& x : *a) if (c.n < 12) c.iv[(size_t) c.n++] = juce::jlimit (0, 11, (int) x); return c; }
};
struct Tones { int n = 0; int v[12] {}; void add (int x) { if (n < 12) v[n++] = x; } bool has (int x) const { for (int i = 0; i < n; ++i) if (v[i] == x) return true; return false; } };
inline Tones basic (char q) { Tones t; for (int x : { 0, q == 'm' || q == 'd' ? 3 : 4, q == 'd' ? 6 : 7 }) t.add (x); return t; }
inline Tones chordTones (const Chord& c, int col)
{
    Tones t; if (c.n > 0) { for (int i = 0; i < c.n; ++i) t.add (c.iv[(size_t) i]); return t; }
    static const int x7[4][4] = { { 0, 4, 7, 11 }, { 0, 3, 7, 10 }, { 0, 4, 7, 10 }, { 0, 3, 6, 9 } }, x9[4][5] = { { 0, 4, 7, 14, -1 }, { 0, 3, 7, 14, -1 }, { 0, 4, 7, 10, 14 }, { 0, 3, 6, 9, -1 } }, xo[4][3] = { { 0, 7, 14 }, { 0, 7, 14 }, { 0, 5, 7 }, { 0, 6, 12 } };
    const int k = c.q == 'M' ? 0 : c.q == 'm' ? 1 : c.q == 'D' ? 2 : 3;
    if (col == 1) for (int x : x7[k]) t.add (x); else if (col == 2) { for (int x : x9[k]) if (x >= 0) t.add (x); } else if (col == 3) for (int x : xo[k]) t.add (x); else t = basic (c.q);
    return t;
}
// note k of a chord for a part that starts at lo: low parts take the root, the rest the nearest inversion, so lines move smoothly
inline int chordNote (int root, const Tones& iv, int lo, int k)
{
    const int up = (((root - lo) % 12) + 12) % 12;
    if (lo < 50) return lo + up + iv.v[k % iv.n] + 12 * (k / iv.n);
    int P[12], n = 0;
    for (int i = 0; i < iv.n; ++i) { const int x = lo + (((root + iv.v[i] - lo) % 12) + 12) % 12; bool h = false; for (int j = 0; j < n; ++j) h = h || P[j] == x; if (! h) P[n++] = x; }
    std::sort (P, P + n); return P[k % n] + 12 * (k / n);
}

struct Part { int i = 0, ins = Str, lo = 60, orig = Str; float g = 0.7f, at = 0, pan = 0; std::string pat[4]; String nm; bool off = false, perc = false; };
inline float partGain (const Part& p, float dyn) { if (p.off) return 0; const float x = juce::jlimit (0.0f, 1.0f, (dyn - p.at + 0.08f) / 0.16f); return p.g * x * (0.4f + 0.6f * dyn); }
struct Hit { int n = 0, p[12] {}, len = 0, rep = 1; float acc = 0; bool own = false; float l[12] {}, at[12] {}, v[12] {}; };   // own: written out in notes, each with its own length, place in the step and strength
// rolls in drum patterns: which drum, how many hits, over how many sixteenths
struct RollDef { char c; int drum, hits, span; };
inline const RollDef* rollOf (char c) { static const RollDef R[] = { { 'b', 2, 2, 1 }, { 'c', 2, 3, 1 }, { 'd', 2, 4, 1 }, { 't', 2, 3, 2 }, { 'v', 2, 6, 2 }, { 'r', 1, 2, 1 }, { 's', 1, 3, 2 }, { 'u', 1, 4, 2 }, { 'k', 0, 2, 1 } }; for (auto& r : R) if (r.c == c) return &r; return nullptr; }
inline float rollVel (int r, int n) { return n > 1 ? 0.66f + 0.34f * (float) (r + 1) / (float) n : 1.0f; }
// what one part plays on one sixteenth. Safe on the audio thread
inline int chordBits (const Chord& c) { if (c.n == 0) return roll::triad (c.q); int b = 0; for (int i = 0; i < c.n; ++i) b |= 1 << (((c.iv[(size_t) i] % 12) + 12) % 12); return b; }
inline int rollPitch (const Part& p, const roll::Note& n, const roll::Head& H, const Chord& ch, int key, bool maj) { if (p.perc) return juce::jlimit (0, 127, roll::base (p.lo, 0) + n.p); const int b = juce::jlimit (0, 63, (int) (n.s / 16)) % H.n; return juce::jlimit (12, 115, roll::base (p.lo, key) + roll::follow (n.p, H.d[b], H.q[b], ch.d, roll::chordMask (ch.d, chordBits (ch)), p.lo < 50, maj)); }
inline int rollBars (const std::string& s) { roll::Head H; return roll::head (s.c_str(), H) ? H.bars : 0; }
inline bool stepHit (const Part& p, int sec, int k, const Chord& ch, int col, int key, bool maj, Hit& h)
{
    const auto& s = p.pat[sec]; const int L = (int) s.size(); if (L == 0) return false; h.own = false;
    if (s[0] == '@')
    {
        roll::Head H; if (! roll::head (s.c_str(), H)) return false; const int n = H.bars * 16, i = ((k % n) + n) % n; h.own = true; h.n = 0; h.len = 1; h.rep = 1; h.acc = 0; roll::Note q; const char* c = H.at;
        while (h.n < 12 && roll::next (c, q)) { if ((int) q.s != i) continue; const int z = rollPitch (p, q, H, ch, key, maj); bool dup = false; for (int j = 0; j < h.n; ++j) dup = dup || (h.p[j] == z && std::abs (h.at[j] - (q.s - (float) i)) < 0.05f); if (dup) continue; h.p[h.n] = z; h.l[h.n] = q.l; h.at[h.n] = q.s - (float) i; h.v[h.n] = (float) q.v / 127.0f; h.acc = std::max (h.acc, h.v[h.n]); h.len = std::max (h.len, (int) std::ceil (q.l)); ++h.n; }
        return h.n > 0;
    }
    const int i = ((k % L) + L) % L; const char c = s[(size_t) i]; if (c == '.' || c == '-') return false;
    int l = 1; while (l < L && i + l < L && s[(size_t) (i + l)] == '-') ++l;
    h.n = 0; h.len = l; h.rep = 1; h.acc = i % 8 == 0 ? 1.0f : i % 4 == 0 ? 0.92f : i % 2 == 0 ? 0.82f : 0.7f;
    auto add = [&] (int x) { for (int j = 0; j < h.n; ++j) if (h.p[j] == x) return; if (h.n < 12) h.p[h.n++] = x; };
    const int dig = c >= '0' && c <= '9' ? c - '0' : 0;
    if (p.perc) { const auto* r = rollOf (c); const int dr = r != nullptr ? r->drum : dig; add ((p.ins & 255) == Kit ? kitNote (dr) : 36 + dr * 6); if (r != nullptr) { h.rep = r->hits; h.len = r->span; } return true; }
    const int root = (key + ch.d) % 12; const auto iv = chordTones (ch, col); if (iv.n == 0) return false;
    if (c != 'X') { add (chordNote (root, iv, p.lo, dig)); return true; }
    if (p.lo < 44) { const int b = chordNote (root, iv, p.lo, 0); add (b); add (b + 7 < p.lo + 14 && iv.has (7) ? b + 7 : b + 12); return true; }
    for (int j = 0; j < iv.n; ++j) add (chordNote (root, iv, p.lo, j));
    return true;
}

struct Ev { double t = 0, d = 0; int p = 60, v = 100; };
struct PartEv { String key, nm; int i = 0, ins = Str; float g = 0.7f, pan = 0; bool perc = false; std::vector<Ev> ev; };

struct ScoreDef { String n, cat, mood, prog; int bpm = 100; std::vector<Part> parts; };
struct PatDef { String n; std::string p; };
struct Sec { String n { "Section" }; int sec = 1, bars = 8; double d0 = 0.5, d1 = 0.6; int tr = 0; String feel { "normal" }, lead { "none" }, score; double vary = 0; bool cr = false, hit = false; juce::uint32 seed = 1; std::vector<Chord> prog; std::map<int, int> who;   // who: 1 always, 2 never
    var toVar() const { auto* o = new juce::DynamicObject(); o->setProperty ("n", n); o->setProperty ("sec", secId (sec)); o->setProperty ("bars", bars); o->setProperty ("d0", d0); o->setProperty ("d1", d1); o->setProperty ("tr", tr); o->setProperty ("feel", feel); o->setProperty ("lead", lead); o->setProperty ("score", score); o->setProperty ("vary", vary); o->setProperty ("cr", cr); o->setProperty ("hit", hit); o->setProperty ("seed", (int) seed);
        juce::Array<var> a; for (auto& c : prog) a.add (c.toVar()); o->setProperty ("prog", a); auto* w = new juce::DynamicObject(); for (auto& x : who) w->setProperty (String (x.first), x.second); o->setProperty ("who", var (w)); return var (o); }
    static Sec from (const var& v) { Sec s; s.n = v.getProperty ("n", "Section").toString(); s.sec = secFrom (v.getProperty ("sec", "A").toString()); s.bars = juce::jlimit (1, 32, (int) v.getProperty ("bars", 8)); s.d0 = juce::jlimit (0.0, 1.0, (double) v.getProperty ("d0", 0.5)); s.d1 = juce::jlimit (0.0, 1.0, (double) v.getProperty ("d1", 0.6)); s.tr = juce::jlimit (-12, 12, (int) v.getProperty ("tr", 0)); s.feel = v.getProperty ("feel", "normal").toString(); s.lead = v.getProperty ("lead", "none").toString(); s.score = v.getProperty ("score", "").toString(); s.vary = v.getProperty ("vary", 0.0); s.cr = v.getProperty ("cr", false); s.hit = v.getProperty ("hit", false); s.seed = (juce::uint32) (int) v.getProperty ("seed", 1);
        if (auto* a = v.getProperty ("prog", var()).getArray()) for (auto& c : *a) s.prog.push_back (Chord::from (c)); if (auto* w = v.getProperty ("who", var()).getDynamicObject()) for (auto& p : w->getProperties()) if ((int) p.value > 0) s.who[p.name.toString().getIntValue()] = (int) p.value; return s; } };

struct Track { char role = 'h'; int ins = Str; std::string s; };
struct Passage { int i = 0, k = 0, b = 8, bpm = 100; bool m = false, eighths = false; double q = 4; String sig, c, t, g, find, key; std::string ch; std::vector<Track> tr; bool has (char r) const { for (auto& x : tr) if (x.role == r) return true; return false; } };
inline String plain (String s) { static const juce::juce_wchar from[] = { 225, 224, 226, 228, 227, 229, 233, 232, 234, 235, 237, 236, 238, 239, 243, 242, 244, 246, 245, 250, 249, 251, 252, 241, 231, 253, 345, 353, 269, 382, 283, 367, 324, 322, 0 }; static const char* to = "aaaaaaeeeeiiiiooooouuuuncyrsczeunl"; s = s.toLowerCase(); String o; for (auto p = s.getCharPointer(); ! p.isEmpty();) { auto c = p.getAndAdvance(); for (int i = 0; from[i] != 0; ++i) if (from[i] == c) { c = (juce::juce_wchar) to[i]; break; } if (c == 0x2019) c = '\''; o += c; } return o; }

// everything that ships with the plug-in, read once
struct Library
{
    std::vector<ScoreDef> scores; std::vector<PatDef> pats; std::vector<std::pair<String, std::pair<String, std::vector<Sec>>>> shapes; std::vector<Passage> pass; std::map<String, int> byKey; juce::StringArray cats, scoreCats; std::vector<std::pair<String, int>> composers;
    Library (const String& scoresJson, const void* gz, size_t gzSize)
    {
        const var v = juce::JSON::parse (scoresJson);
        for (auto& x : *v["scores"].getArray())
        {
            ScoreDef s; s.n = x[0].toString(); s.cat = x[1].toString(); s.mood = x[2].toString(); s.bpm = x[3]; s.prog = x[4].toString(); scoreCats.addIfNotAlreadyThere (s.cat); int i = 0;
            for (auto& y : *x[5].getArray()) { Part p = part (y); p.i = i++; s.parts.push_back (p); }
            bool o = false; for (auto& p : s.parts) o = o || ! p.pat[3].empty(); if (! o) for (auto& p : s.parts) p.pat[3] = p.pat[0];
            scores.push_back (std::move (s));
        }
        if (auto* o = v["was"].getDynamicObject()) for (auto& x : o->getProperties()) if (auto* a = x.value.getArray()) for (auto& i : *a) was[x.name.toString()].push_back ((int) i);
        for (auto& x : *v["patterns"].getArray()) pats.push_back ({ x[0].toString(), x[1].isString() ? x[1].toString().toStdString() : std::string() });
        for (auto& p : v["shapes"].getDynamicObject()->getProperties())
        {
            std::vector<Sec> L; for (auto& x : *p.value[1].getArray()) { auto* o = new juce::DynamicObject(); if (x.size() > 5) if (auto* m = x[5].getDynamicObject()) for (auto& q : m->getProperties()) o->setProperty (q.name, q.value); var h (o); o->setProperty ("n", x[0]); o->setProperty ("sec", x[1]); o->setProperty ("bars", x[2]); o->setProperty ("d0", x[3]); o->setProperty ("d1", x[4]); L.push_back (Sec::from (h)); }
            shapes.push_back ({ p.name.toString(), { p.value[0].toString(), L } });
        }
        juce::MemoryInputStream in (gz, gzSize, false); juce::GZIPDecompressorInputStream z (&in, false, juce::GZIPDecompressorInputStream::gzipFormat); juce::MemoryOutputStream out; out.writeFromInputStream (z, -1);
        const var c = juce::JSON::parse (String::fromUTF8 ((const char*) out.getData(), (int) out.getDataSize())); std::map<String, int> n;
        if (auto* a = c.getArray()) for (auto& x : *a)
        {
            Passage p; p.i = (int) pass.size(); p.k = x["k"]; p.m = (int) x["m"] != 0; p.q = x["q"]; p.b = x["b"]; p.sig = x["sig"].toString(); p.ch = x["ch"].toString().toStdString(); p.bpm = x["bpm"]; p.c = x["c"].toString(); p.t = x["t"].toString(); p.g = x["g"].toString(); p.eighths = p.sig.endsWith ("/8") || p.sig.endsWith ("/16");
            for (auto& y : *x["tr"].getArray()) { const String s = y[1].toString(); p.tr.push_back ({ (char) y[0].toString()[0], s == "pluck" ? 100 : s == "perc" ? 101 : insFrom (s), y[2].toString().toStdString() }); }
            p.find = plain (p.c + " " + p.t + " " + p.g); p.key = p.c + "|" + p.t; if (byKey.find (p.key) == byKey.end()) byKey[p.key] = p.i; cats.addIfNotAlreadyThere (p.g); ++n[p.c]; pass.push_back (std::move (p));
        }
        for (auto& x : n) composers.push_back (x); std::sort (composers.begin(), composers.end(), [] (auto& a, auto& b) { return a.second > b.second; });
    }
    static Part part (const var& y) { Part p; p.ins = p.orig = insFrom (y[0].toString()); p.lo = y[1]; p.g = y[2]; p.at = y[3]; p.pan = y[4]; for (int k = 0; k < 4; ++k) p.pat[k] = y[5].getProperty (secId (k), "").toString().toStdString(); p.nm = y[6].toString(); p.perc = insPerc (p.ins); return p; }
    std::map<String, std::vector<int>> was;   // where the parts of the older scores went when the drums came out
    int moved (const String& n, int i, int v) const { if (v >= 2) return i; auto it = was.find (n); return it == was.end() ? i : i >= 0 && i < (int) it->second.size() ? it->second[(size_t) i] : -1; }
    int score (const String& n) const { for (int i = 0; i < (int) scores.size(); ++i) if (scores[(size_t) i].n == n) return i; return -1; }
    const Passage* passage (const String& k) const { auto it = byKey.find (k); return it == byKey.end() ? nullptr : &pass[(size_t) it->second]; }
};

struct PartMod { int ins = -1, oct = 0, pn = 0; float g = -1, at = -1, pan = -9; bool off = false; String nm, src; std::string rl[4]; };   // src: a part from another score, "Iron Coast|3", or "-" for an empty one. rl: sections written out in notes

struct Slot { String k; int ins = -1, oct = 0; float g = 0.8f; bool off = false, lock = false; char tw = 'n'; int seed = 1; };
constexpr const char* kRoles = "mhbp";
inline const char* roleName (int r) { static const char* s[] = { "Melody", "Harmony", "Bass", "Pulse" }; return s[r & 3]; }
struct Mix { Slot s[4]; char from = 'h'; int bars = 8; String mine;   // mine: the chords you played, two letters a beat, for from 'k'
    var toVar() const { auto* o = new juce::DynamicObject(); o->setProperty ("from", String::charToString (from)); o->setProperty ("bars", bars); juce::Array<var> a; for (auto& x : s) { auto* p = new juce::DynamicObject(); p->setProperty ("k", x.k); p->setProperty ("ins", x.ins < 0 ? String() : insId (x.ins)); p->setProperty ("oct", x.oct); p->setProperty ("g", x.g); p->setProperty ("off", x.off); p->setProperty ("lock", x.lock); p->setProperty ("tw", String::charToString (x.tw)); p->setProperty ("seed", x.seed); a.add (var (p)); } o->setProperty ("s", a); if (mine.isNotEmpty()) o->setProperty ("mine", mine); return var (o); }
    static Mix from_ (const var& v) { Mix m; const String f = v.getProperty ("from", "h").toString(); m.from = f.isNotEmpty() && String ("hmbok").containsChar (f[0]) ? (char) f[0] : 'h'; m.mine = v.getProperty ("mine", "").toString().substring (0, 128); const int b = v.getProperty ("bars", 8); m.bars = b == 4 || b == 16 ? b : 8; if (auto* a = v.getProperty ("s", var()).getArray()) for (int i = 0; i < juce::jmin (4, a->size()); ++i) { const var& x = a->getReference (i); auto& s = m.s[i]; s.k = x.getProperty ("k", "").toString(); s.ins = insFrom (x.getProperty ("ins", "").toString(), -1); s.oct = juce::jlimit (-2, 2, (int) x.getProperty ("oct", 0)); s.g = x.getProperty ("g", 0.8f); s.off = x.getProperty ("off", false); s.lock = x.getProperty ("lock", false); const String t = x.getProperty ("tw", "n").toString(); s.tw = t.isEmpty() ? 'n' : (char) t[0]; s.seed = x.getProperty ("seed", 1); } return m; } };

class Model
{
public:
    explicit Model (const Library& l) : lib (l) { setScore ("Iron Coast"); shape = "Film cue"; piece = freshShape ("Film cue"); }
    const Library& lib;
    int key = 9; bool maj = false; double bpm = 120;
    int view = 3;   // 0 Score, 1 Classics, 2 whole piece, 3 Perform. New songs open on Perform
    String score { "Iron Coast" }; int col = 0; bool write = false, own = false, fresh = false; std::vector<Chord> prog; std::map<String, std::map<int, PartMod>> mods;
    std::vector<Sec> piece; String shape; bool pieceLoop = false; std::map<String, std::vector<Sec>> myShapes;
    int keys = 1, keyStep = 0; bool keyWait = true, keyAfter = true;   // what the keyboard does on Classics: see Keys.h
    Mix mix; std::map<String, Mix> mixes; std::map<String, String> mySounds;

    /* chords */
    std::vector<Chord> pads() const { return padsFor (maj); }
    static std::vector<Chord> padsFor (bool major)
    {
        struct P { int d; char q; const char* r; }; static const P M[] = { { 0, 'M', "I" }, { 2, 'm', "ii" }, { 4, 'm', "iii" }, { 5, 'M', "IV" }, { 7, 'D', "V" }, { 9, 'm', "vi" }, { 5, 'm', "iv" }, { 10, 'M', "bVII" }, { 4, 'M', "III" }, { 8, 'M', "bVI" } },
            m[] = { { 0, 'm', "i" }, { 3, 'M', "III" }, { 5, 'm', "iv" }, { 7, 'm', "v" }, { 8, 'M', "VI" }, { 10, 'M', "VII" }, { 7, 'D', "V" }, { 1, 'M', "bII" }, { 5, 'M', "IV" }, { 2, 'd', "ii\xc2\xb0" } };
        std::vector<Chord> o; for (auto& p : major ? M : m) { Chord c; c.d = p.d; c.q = p.q; c.r = String::fromUTF8 (p.r); o.push_back (c); } return o;
    }
    Chord roman (const String& r) const
    {
        for (auto& c : pads()) if (c.r == r) return c;
        Chord c; c.r = r; String t = r; int acc = 0; if (t.startsWithChar ('b')) { acc = -1; t = t.substring (1); } else if (t.startsWithChar ('#')) { acc = 1; t = t.substring (1); }
        const int N = juce::StringArray ({ "i", "ii", "iii", "iv", "v", "vi", "vii" }).indexOf (t.toLowerCase()); static const int A[] = { 0, 2, 4, 5, 7, 9, 11 }, B[] = { 0, 2, 3, 5, 7, 8, 10 };
        int d = N < 0 ? 0 : (maj ? A : B)[N] + acc; if (r == "bII") d = 1; if (r == "#iv") d = 6; const bool up = t == t.toUpperCase(); c.d = ((d % 12) + 12) % 12; c.q = up ? (N == 4 ? 'D' : 'M') : 'm'; return c;
    }
    String noteName (int d) const
    {
        const String n = keyName (key + d), k = keyName (key); const bool fl = maj ? juce::StringArray ({ "F", "A#", "D#", "G#", "C#" }).contains (k) : juce::StringArray ({ "D", "G", "C", "F", "A#", "D#" }).contains (k);
        if (fl) { if (n == "A#") return "Bb"; if (n == "D#") return "Eb"; if (n == "G#") return "Ab"; if (n == "C#") return "Db"; if (n == "F#") return "Gb"; } return n;
    }
    String chordName (const Chord& c) const { return noteName (c.d) + (c.q == 'm' ? "m" : c.q == 'd' ? "dim" : ""); }
    std::vector<Chord> defaultProg (const String& n) const
    {
        const auto& s = lib.scores[(size_t) juce::jmax (0, lib.score (n))]; juce::StringArray t; t.addTokens (s.prog, " ", ""); const bool mn = t[0] == "i"; std::map<String, String> mp;
        if (mn && maj) mp = { { "i", "vi" }, { "VI", "IV" }, { "III", "I" }, { "VII", "V" }, { "iv", "ii" }, { "v", "iii" }, { "bII", "bVII" }, { "#iv", "ii" } };
        else if (! mn && ! maj) mp = { { "I", "III" }, { "V", "VII" }, { "vi", "i" }, { "IV", "VI" }, { "III", "V" }, { "iii", "v" }, { "iv", "iv" } };
        std::vector<Chord> o; for (auto& r : t) { auto c = roman (mp.count (r) ? mp[r] : r); c.b = 1; o.push_back (c); } return o;
    }
    void setScore (const String& n) { if (lib.score (n) >= 0) { score = n; if (! own) prog = defaultProg (n); } }
    // a new key or mode: the score's own progression is written again in it
    void setKey (int k, bool m) { const bool was = maj; key = ((k % 12) + 12) % 12; maj = m; if (was != m && ! own) prog = defaultProg (score); }
    const ScoreDef& def (const String& n = {}) const { return lib.scores[(size_t) juce::jmax (0, lib.score (n.isEmpty() ? score : n))]; }
    std::vector<Chord> line (const std::vector<Chord>& p) const { std::vector<Chord> L; for (auto& c : p) for (int b = 0; b < c.b; ++b) L.push_back (c); return L; }

    /* parts */
    std::vector<Part> parts (const String& n = {}) const
    {
        const String nm = n.isEmpty() ? score : n; auto P = def (nm).parts; auto it = mods.find (nm); if (it == mods.end()) return P;
        for (auto& m : it->second) if (m.first >= (int) P.size() && m.second.src.isNotEmpty() && P.size() < 24) { Part p; p.i = (int) P.size(); P.push_back (p); }
        for (auto& p : P)
        {
            auto m = it->second.find (p.i); if (m == it->second.end()) continue; const auto& q = m->second; if (q.src.isNotEmpty()) { const int i = p.i; p = source (q.src); p.i = i; }
            if (q.ins >= 0) p.ins = q.ins; p.lo += 12 * q.oct; if (q.g >= 0) p.g = q.g; if (q.at >= 0) p.at = q.at; if (q.pan > -2) p.pan = q.pan; if (q.nm.isNotEmpty()) p.nm = q.nm; p.off = q.off; if (q.pn > 0 && q.pn < (int) lib.pats.size()) for (auto& s : p.pat) s = lib.pats[(size_t) q.pn].p; for (int k = 0; k < 4; ++k) if (! q.rl[k].empty()) p.pat[k] = q.rl[k]; p.perc = insPerc (p.ins);
        }
        return P;
    }
    struct HC { double t; int root; char q; }; struct Harm { double len = 16; std::vector<HC> L; String k;
        const HC& at (double t) const { t = std::fmod (std::fmod (t, len) + len, len); const HC* r = &L[0]; for (auto& q : L) if (q.t <= t + 1e-6) r = &q; else break; return *r; } };
    PartMod& mod (int i) { return mods[score][i]; }
    // a part from any score, or an empty one
    Part source (const String& s) const
    {
        const int a = lib.score (s.upToLastOccurrenceOf ("|", false, false)), b = s.fromLastOccurrenceOf ("|", false, false).getIntValue(); if (a >= 0 && b >= 0 && b < (int) lib.scores[(size_t) a].parts.size()) return lib.scores[(size_t) a].parts[(size_t) b];
        Part p; p.ins = p.orig = Piano; p.lo = 60; p.nm = "New part"; for (auto& x : p.pat) x = "@4;0m;"; return p;
    }
    int written() const { return (int) def().parts.size(); }   // parts from here up are ones you added
    int addPart (const String& src) { const int i = (int) parts().size(); if (i >= 24) return -1; auto& q = mods[score][i]; q = PartMod(); q.src = src; return i; }
    void removePart (int i) { if (i < written()) return; auto& M = mods[score]; M.erase (i); for (int k = i + 1; k < 64; ++k) { auto it = M.find (k); if (it != M.end()) { M[k - 1] = it->second; M.erase (k); } } }
    void swapPart (int i, const String& src) { auto& q = mod (i); const float g = q.g; const bool off = q.off; q = PartMod(); if (i >= written() || src != score + "|" + String (i)) q.src = src; q.g = g; q.off = off; }

    /* a part's section as notes you can edit: what it plays over the progression */
    struct Shown { int bars = 4; std::vector<Chord> chords; std::vector<roll::Note> n; bool mine = false; };
    std::vector<Chord> over (int bars) const { const auto L = line (prog); std::vector<Chord> o; for (int b = 0; b < bars; ++b) o.push_back (L.empty() ? Chord() : L[(size_t) b % L.size()]); return o; }
    Shown notesOf (int i, int sec, int bars = 0) const
    {
        Shown o; const auto P = parts(); if (i < 0 || i >= (int) P.size()) return o; const auto& p = P[(size_t) i]; const auto& s = p.pat[sec]; auto it = mods.find (score); if (it != mods.end()) { auto m = it->second.find (i); o.mine = m != it->second.end() && ! m->second.rl[sec].empty(); }
        const int own = s.empty() ? 1 : s[0] == '@' ? rollBars (s) : juce::jmax (1, (int) s.size() / 16), L = (int) line (prog).size(); o.bars = bars > 0 ? bars : juce::jlimit (1, 8, juce::jmax (own, L <= 1 ? 1 : L <= 2 ? 2 : L <= 4 ? 4 : 8)); o.chords = over (o.bars); Hit h;
        for (int k = 0; k < o.bars * 16; ++k)
        {
            if (! stepHit (p, sec, k, o.chords[(size_t) k / 16], col, key, maj, h)) continue;
            if (h.own) for (int j = 0; j < h.n; ++j) o.n.push_back ({ (float) k + h.at[j], h.l[j], h.p[j], juce::roundToInt (h.v[j] * 127) });
            else for (int r = 0; r < h.rep; ++r) for (int j = 0; j < h.n; ++j) o.n.push_back ({ (float) k + (float) (r * h.len) / (float) h.rep, (float) h.len / (float) h.rep, h.p[j], juce::roundToInt (h.acc * rollVel (r, h.rep) * 127) });
        }
        return o;
    }
    static std::string num (double v) { String s (v, 3); while (s.endsWithChar ('0')) s = s.dropLastCharacters (1); if (s.endsWithChar ('.')) s = s.dropLastCharacters (1); return s.toStdString(); }
    void setNotes (int i, int sec, const Shown& x)
    {
        const auto P = parts(); if (i < 0 || i >= (int) P.size()) return; const auto& p = P[(size_t) i]; const int b = p.perc ? roll::base (p.lo, 0) : roll::base (p.lo, key); std::string t = "@" + std::to_string (x.bars) + ";"; for (auto& c : x.chords) { t += std::to_string (c.d); t += c.q; } t += ";"; bool first = true;
        auto N = x.n; std::stable_sort (N.begin(), N.end(), [] (auto& a, auto& c) { return a.s < c.s; }); for (auto& n : N) { if (n.s < 0 || n.s >= (float) (x.bars * 16)) continue; if (! first) t += ' '; first = false; t += num (n.s) + "," + num (juce::jmax (0.1f, n.l)) + "," + std::to_string (n.p - b) + "," + std::to_string (juce::jlimit (1, 127, n.v)); }
        mod (i).rl[sec] = t;
    }
    int patOf (int i) const { auto a = mods.find (score); if (a == mods.end()) return 0; auto b = a->second.find (i); return b == a->second.end() ? 0 : b->second.pn; }

    // the whole thing as notes: section, chords, bars
    std::vector<PartEv> scNotes (int sec, const std::vector<Chord>& pr, int bars, double d0, double d1, int colour, const std::vector<Part>& P) const
    {
        const auto L = line (pr); std::vector<PartEv> out; if (L.empty()) return out;
        std::vector<int> id; for (int i = 0; i < (int) pr.size(); ++i) for (int b = 0; b < pr[(size_t) i].b; ++b) id.push_back (i);   // which entry each bar belongs to
        for (auto& p : P)
        {
            if (p.off || p.pat[sec].empty() || std::max (d0, d1) < p.at - 0.05) continue;
            PartEv o; o.i = p.i; o.ins = p.ins; o.nm = p.nm; o.g = p.g; o.pan = p.pan; o.perc = p.perc; Hit h;
            for (int k = 0; k < bars * 16; ++k)
            {
                const auto ci = (size_t) (k / 16) % L.size(); const double dyn = d0 + (d1 - d0) * k / (bars * 16); if (! stepHit (p, sec, k, L[ci], colour, key, maj, h)) continue;
                const double x = juce::jlimit (0.0, 1.0, (dyn - p.at + 0.08) / 0.16), g = x * (0.4 + 0.6 * dyn); if (g < 0.05) continue;
                if (h.own) { for (int j = 0; j < h.n; ++j) o.ev.push_back ({ (k + h.at[j]) / 4.0, std::min ((double) h.l[j], bars * 16.0 - k) / 4.0 * (h.l[j] > 2 ? 0.98 : 0.86), h.p[j], (int) std::max (12.0, jround (127 * h.v[j] * (0.35 + 0.65 * g * (0.45 + 0.55 * dyn)))) }); continue; }
                const int e = (k + h.len - 1) / 16; const bool cut = e != k / 16 && id[(size_t) e % L.size()] != id[ci]; const int last = cut ? 16 - k % 16 : h.len;
                for (int r = 0; r < h.rep; ++r) for (int j = 0; j < h.n; ++j) o.ev.push_back ({ k / 4.0 + r * h.len / 4.0 / h.rep, h.rep > 1 ? h.len / 4.0 / h.rep * 0.8 : last / 4.0 * (h.len > 2 ? 0.98 : 0.8), h.p[j], (int) std::max (12.0, jround (127 * h.acc * rollVel (r, h.rep) * (0.35 + 0.65 * g * (0.45 + 0.55 * dyn)))) });
            }
            if (! o.ev.empty()) out.push_back (std::move (o));
        }
        return out;
    }
    int loopBars (int sec = -1) const { const int L = (int) line (prog).size(); int b = juce::jmin (16, L < 4 && L > 0 && 4 % L == 0 ? 4 : juce::jmax (1, L)); if (sec >= 0) { int r = 0; for (auto& p : parts()) if (! p.off) r = juce::jmax (r, rollBars (p.pat[sec])); while (b < r && b <= 8) b *= 2; } return b; }

    /* whole pieces */
    static juce::uint32 roll() { return 1u + (juce::uint32) juce::Random::getSystemRandom().nextInt (9998); }
    std::vector<Sec> freshShape (const String& n) const { std::vector<Sec> o; for (auto& s : lib.shapes) if (s.first == n) o = s.second.second; for (auto& x : o) x.seed = roll(); return o; }
    int pieceBars() const { int n = 0; for (auto& s : piece) n += s.bars; return n; }
    static bool isMix (const Sec& q) { return q.score.startsWith ("cl:"); }
    String orchestra (const Sec& q) const { return q.score.isNotEmpty() && lib.score (q.score) >= 0 ? q.score : score; }
    struct Player { Part p; int who = 0; String key; bool joins = false; std::vector<Ev> ev; };
    std::vector<Player> players (const Sec& q) const
    {
        std::vector<Player> o; const double top = std::max (q.d0, q.d1); auto who = [&] (int i) { auto w = q.who.find (i); return w == q.who.end() ? 0 : w->second; };
        if (isMix (q))
        {
            auto it = mixes.find (q.score.substring (3)); if (it == mixes.end()) return o;
            static const std::map<char, float> AT { { 'h', 0.0f }, { 'b', 0.18f }, { 'm', 0.32f }, { 'p', 0.5f } }; static const char* sec[] = { "hb", "mhb", "mhbp", "hb" }; int i = 0;
            for (auto& n : mixNotes (it->second, juce::jmax (1, q.bars)))
            {
                Player x; x.p.i = i; x.p.ins = n.ins; x.p.nm = n.nm; x.p.g = n.g; x.p.pan = n.pan; x.p.perc = n.perc; x.who = who (i); const char r = (char) n.key[0]; x.key = q.score + "|" + n.key; x.p.at = x.who == 1 ? 0.0f : AT.at (r); x.p.off = x.who == 2;
                if (String (sec[q.sec]).containsChar (r) || x.who == 1) x.p.pat[q.sec] = "0"; x.ev = n.ev; x.joins = ! x.p.off && ! x.p.pat[q.sec].empty() && top >= x.p.at - 0.05; o.push_back (std::move (x)); ++i;
            }
            return o;
        }
        const String n = orchestra (q);
        for (auto& p : parts (n))
        {
            Player x; x.p = p; x.who = who (p.i); x.key = n + "|" + String (p.i); x.p.off = x.who == 2 || (p.off && x.who != 1); if (x.who == 1) x.p.at = 0;
            if (p.pat[q.sec].empty() && x.who == 1) x.p.pat[q.sec] = ! p.pat[1].empty() ? p.pat[1] : ! p.pat[2].empty() ? p.pat[2] : ! p.pat[0].empty() ? p.pat[0] : p.pat[3];
            x.joins = x.who == 1 || (x.who == 0 && ! x.p.off && ! x.p.pat[q.sec].empty() && top >= x.p.at - 0.05); o.push_back (std::move (x));
        }
        return o;
    }
    std::vector<PartEv> pcNotes (const Sec& q) const
    {
        const double f = q.feel == "half" ? 2 : q.feel == "double" ? 0.5 : 1, len = q.bars * 4; const auto PL = players (q); Rng R (q.seed * 131u + 7u); std::vector<PartEv> N; const int bars = juce::jmax (1, (int) std::ceil (q.bars / f));
        if (isMix (q))
        {
            for (auto& x : PL)
            {
                if (! x.joins) continue; PartEv o; o.i = x.p.i; o.ins = x.p.ins; o.nm = x.p.nm; o.g = x.p.g; o.pan = x.p.pan; o.perc = x.p.perc;
                for (auto e : x.ev) { if (e.t * f >= len) continue; const double y = q.d0 + (q.d1 - q.d0) * e.t * f / len, z = juce::jlimit (0.0, 1.0, (y - x.p.at + 0.08) / 0.16); if (z <= 0.02) continue; e.v = (int) jround (juce::jlimit (12.0, 127.0, e.v * (0.35 + 0.75 * y) * (0.3 + 0.7 * z))); o.ev.push_back (e); }
                if (! o.ev.empty()) N.push_back (std::move (o));
            }
        }
        else { std::vector<Part> P; for (auto& x : PL) P.push_back (x.p); N = scNotes (q.sec, q.prog.empty() ? prog : q.prog, bars, q.d0, q.d1, col, P); }
        for (auto& p : N)
        {
            std::vector<Ev> ev; for (auto e : p.ev) { e.t *= f; e.d *= f; if (e.t >= len - 1e-6) continue; e.d = std::min (e.d, len - e.t); if (! p.perc) e.p = juce::jlimit (RLO, RHI, e.p + q.tr); ev.push_back (e); }
            if (q.vary > 0)
            {
                std::vector<Ev> pool, o; for (auto& e : ev) if (e.d <= 1) pool.push_back (e);
                if (pool.size() > 3)
                {
                    for (auto& e : ev)
                    {
                        if (e.d > 1.5) { o.push_back (e); continue; } const bool down = std::fmod (e.t, 4.0) == 0; const double r = R();
                        if (! down && r < q.vary * 0.3) continue;
                        if (! p.perc && r < q.vary * 0.75) { const int bar = (int) std::floor (e.t / 4); std::vector<int> near; for (auto& x : pool) if ((int) std::floor (x.t / 4) == bar && x.p != e.p) near.push_back (x.p); auto n = e; if (! near.empty() && R() < 0.7) n.p = near[(size_t) std::floor (R() * (double) near.size())]; else n.p = std::min (RHI, e.p + (e.p < 60 ? 0 : 12)); o.push_back (n); continue; }
                        if (r > 1 - q.vary * 0.22 && e.d >= 0.35) { auto a = e, b = e; a.d = e.d * 0.45; b.t = e.t + e.d * 0.55; b.d = e.d * 0.4; b.v = (int) jround (e.v * 0.75); o.push_back (a); o.push_back (b); continue; }
                        o.push_back (e);
                    }
                    ev = std::move (o);
                }
            }
            if (q.lead == "stop") { std::vector<Ev> o; for (auto e : ev) if (e.t < len - 1) { e.d = std::min (e.d, len - 1 - e.t); o.push_back (e); } ev = std::move (o); }
            if (q.lead == "cym") for (auto& e : ev) { const double x = (e.t - (len - 8)) / 8; if (x > 0) e.v = std::min (127, (int) jround (e.v * (1 + 0.5 * x))); }
            p.ev = std::move (ev); p.key = PL[(size_t) p.i].key;
        }
        drop (N);
        if (q.cr)
        {
            // two moving parts take turns, two bars each, and swap over halfway
            std::vector<PartEv*> mv; for (auto& p : N) if (! p.perc && (int) p.ev.size() > q.bars * 2) mv.push_back (&p); std::stable_sort (mv.begin(), mv.end(), [] (auto* a, auto* b) { return a->ev.size() > b->ev.size(); });
            if (mv.size() >= 2) { const int T = q.bars >= 8 ? 8 : q.bars >= 4 ? 4 : 2; for (int j = 0; j < 2; ++j) { std::vector<Ev> o; for (auto& e : mv[(size_t) j]->ev) if (((int) std::floor (e.t / T) + (e.t >= len / 2 && q.bars >= 8 ? 1 : 0)) % 2 == j) o.push_back (e); mv[(size_t) j]->ev = std::move (o); } }
        }
        drop (N); return N;
    }
    struct Fx { int ins; int bars; double at; };
    static std::vector<Fx> fx (const Sec& q) { std::vector<Fx> o; if (q.hit) o.push_back ({ FxImpact, juce::jmin (2, q.bars), 0 }); const int k = juce::StringArray ({ "riser", "snare", "swell", "sweep" }).indexOf (q.lead); if (k >= 0) { static const int I[] = { FxRiser, FxSnare, FxSwell, FxSweep }; const int n = juce::jmin (k == 3 ? 1 : q.bars >= 8 ? 4 : 2, q.bars); o.push_back ({ I[k], n, (double) (q.bars - n) }); } return o; }
    std::vector<Sec> surprise() const
    {
        auto& Q = juce::Random::getSystemRandom(); auto R = [&] { return Q.nextDouble(); }; auto pk = [&] (std::initializer_list<int> a) { return *(a.begin() + Q.nextInt ((int) a.size())); };
        static const std::vector<const char*> names[4] = { { "Fog", "Before", "Doorway", "First light" }, { "Walking", "The question", "Undertow", "Small hours", "Turning" }, { "Breaking open", "Overhead", "The answer", "Full sail", "Collision" }, { "After", "Embers", "Leaving", "Last page" } };
        juce::StringArray used; auto nm = [&] (int k) { juce::StringArray f; for (auto* x : names[k]) if (! used.contains (x)) f.add (x); if (f.isEmpty()) f.add (names[k][0]); const String x = f[Q.nextInt (f.size())]; used.add (x); return x; };
        const int n = 4 + Q.nextInt (4), big = 1 + Q.nextInt (n - 2); double lv = 0.15 + R() * 0.2; std::vector<Sec> o; static const char* ld[] = { "none", "none", "riser", "snare", "swell", "cym", "stop" };
        for (int i = 0; i < n; ++i)
        {
            const bool last = i == n - 1; const int k = i == 0 ? 0 : last ? 3 : i == big || i == n - 2 ? 2 : R() < 0.65 ? 1 : 2; const double to = last ? 0.08 : k == 2 ? 0.85 + R() * 0.15 : std::min (0.8, 0.3 + R() * 0.45); if (k == 2) lv = std::max (lv, 0.75);
            Sec s; s.n = nm (k); s.sec = k; s.bars = last || i == 0 ? pk ({ 4, 4, 8 }) : pk ({ 8, 8, 8, 16, 4 }); s.d0 = jround (lv * 100) / 100; s.d1 = jround (to * 100) / 100; s.tr = k == 2 && i == n - 2 && R() < 0.5 ? pk ({ 1, 2, 3 }) : R() < 0.15 ? pk ({ -5, -3, 5 }) : 0; s.feel = ! last && i > 0 && R() < 0.2 ? (R() < 0.5 ? "half" : "double") : "normal";
            s.vary = i > 1 && ! last ? pk ({ 0, 0, 20, 35, 50 }) / 100.0 : 0; s.cr = k != 0 && ! last && R() < 0.25; s.hit = k == 2 && R() < 0.6; s.lead = last ? "none" : ld[Q.nextInt (7)]; s.seed = roll(); o.push_back (s); lv = last ? lv : std::max (0.1, to - (R() < 0.4 ? 0.35 : 0));
        }
        return o;
    }

    /* Classics: any passage taken apart and put on one set of chords, in 4/4 and in your key */
    static std::vector<Ev> raw (const std::string& s) { auto d = [] (char c) { return c >= 'a' ? c - 'a' + 10 : c >= 'A' ? c - 'A' + 10 : c - '0'; }; std::vector<Ev> o; int t = 0; for (size_t i = 0; i + 5 < s.size(); i += 6) { t += d (s[i]) * 36 + d (s[i + 1]); o.push_back ({ t / 24.0, (d (s[i + 2]) * 36 + d (s[i + 3])) / 24.0, d (s[i + 4]) * 36 + d (s[i + 5]), 100 }); } return o; }
    struct Grid { double len = 16; int kind = 0; double at (double t) const { auto f3 = [] (double u) { return u < 2 ? u : 2 + (u - 2) * 2; }; auto lean = [] (double u) { return u < 0.5 ? u * 1.5 : u < 1 ? 0.75 + (u - 0.5) * 1.5 : 1.5 + (u - 1); };
        if (kind == 1) { const double b = std::floor (t / 3 + 1e-6); return b * 4 + f3 (t - b * 3); } if (kind == 2) return t * 2 / 3; if (kind == 3) { const double b = std::floor (t / 1.5 + 1e-6); return b * 2 + lean (t - b * 1.5); } return t; } };
    static Grid grid (const Passage& x) { Grid g; if (x.q == 4 || x.q == 2) { g.len = x.b * x.q; } else if (! x.eighths && (x.q == 3 || x.q == 6)) { g.kind = 1; g.len = x.b * x.q / 3 * 4; } else if (x.q == 6) { g.kind = 2; g.len = x.b * 4; } else { g.kind = 3; g.len = x.b * x.q / 1.5 * 2; } return g; }
    int shift (const Passage& x) const { int d = key - x.k; if (x.m != ! maj) d += x.m ? 9 : 3; d = ((d % 12) + 12) % 12; return d > 6 ? d - 12 : d; }
    const Passage* piecOf (const Mix& c, int r) const { return lib.passage (c.s[r].k); }
    Harm harmony (const Mix& c) const
    {
        if (c.from == 'k' && c.mine.length() > 1) { Harm H; const int n = c.mine.length() / 2; for (int i = 0; i < n; ++i) { const char h = (char) c.mine[i * 2], q = (char) c.mine[i * 2 + 1]; const int d = h >= 'A' ? h - 'A' + 10 : h - '0'; if (H.L.empty() || H.L.back().root != (key + d) % 12 || H.L.back().q != q) H.L.push_back ({ (double) i, (key + d) % 12, q }); } H.len = n; return H; }
        const int fr = c.from == 'o' || c.from == 'k' ? -1 : String (kRoles).indexOfChar (c.from); const auto* src = fr < 0 ? nullptr : piecOf (c, fr); Harm H;
        if (src == nullptr || src->ch.size() < 2) { double t = 0; for (auto& ch : prog) { H.L.push_back ({ t, (key + ch.d) % 12, ch.q }); t += 4 * ch.b; } if (H.L.empty()) H.L.push_back ({ 0, key, maj ? 'M' : 'm' }); H.len = std::max (4.0, t); return H; }
        const auto G = grid (*src); const int sh = shift (*src), n = (int) src->ch.size() / 2; const double st = src->b * src->q / n; H.len = G.len; H.k = src->key;
        for (int i = 0; i < n; ++i) { const char h = src->ch[(size_t) i * 2]; const int r = h >= 'a' ? h - 'a' + 10 : h >= 'A' ? h - 'A' + 10 : h - '0'; H.L.push_back ({ G.at (i * st), (r + sh + 24) % 12, src->ch[(size_t) i * 2 + 1] }); } return H;
    }
    static int nearest (int p, juce::uint32 mask) { for (int d = 0; d <= 6; ++d) { if (mask & (1u << ((((p - d) % 12) + 12) % 12))) return p - d; if (mask & (1u << ((p + d) % 12))) return p + d; } return p; }
    static juce::uint32 maskOf (int root, char q) { juce::uint32 m = 0; for (int x : { 0, q == 'm' || q == 'd' ? 3 : 4, q == 'd' ? 6 : 7 }) m |= 1u << ((x + root) % 12); if (q == 'D') m |= 1u << ((10 + root) % 12); return m; }
    static int classicIns (int s) { return s == 100 ? Pizz : s == 101 ? Cym : s; }
    std::vector<PartEv> slotNotes (const Mix& c, int role, int bars, const Harm& H) const
    {
        std::vector<PartEv> out; const auto& s = c.s[role]; const auto* x = piecOf (c, role); if (x == nullptr) return out; const char rc = kRoles[role];
        const auto G = grid (*x); const int sh = shift (*x) + 12 * s.oct; juce::uint32 sc = 0; if (maj) { for (int q : { 0, 2, 4, 5, 7, 9, 11 }) sc |= 1u << ((q + key) % 12); } else for (int q : { 0, 2, 3, 5, 7, 8, 10, 11 }) sc |= 1u << ((q + key) % 12);
        const bool same = H.k == x->key && s.tw == 'n'; const double tot = bars * 4; int zi = -1;
        for (auto& z : x->tr)
        {
            if (z.role != rc) continue; ++zi; const bool drum = z.ins == 101; auto L = raw (z.s); double len = G.len;
            for (auto& e : L) { const double a = G.at (e.t); e.d = std::max (0.08, G.at (e.t + e.d) - a); e.t = a; if (! drum) e.p += sh; }
            if (s.tw == 'r') for (auto& e : L) e.t = std::max (0.0, len - e.t - e.d);
            else if (s.tw == 'i') { double m = 0; for (auto& e : L) m += e.p; m /= (double) juce::jmax ((size_t) 1, L.size()); for (auto& e : L) e.p = (int) jround (2 * m - e.p); }
            else if (s.tw == 'h') { for (auto& e : L) { e.t *= 2; e.d *= 2; } len *= 2; } else if (s.tw == 'd') { for (auto& e : L) { e.t /= 2; e.d /= 2; } len /= 2; }
            else if (s.tw == 's') { Rng R ((juce::uint32) s.seed * 97u + 5u); const int n = (int) std::floor (len / 4); std::vector<int> o; for (int i = 0; i < n; ++i) o.push_back (i); for (int i = n; --i > 0;) std::swap (o[(size_t) i], o[(size_t) std::floor (R() * (i + 1))]); std::vector<Ev> M; for (int i = 0; i < n; ++i) { const int b = o[(size_t) i]; for (auto e : L) if (e.t >= b * 4 - 1e-6 && e.t < b * 4 + 4 - 1e-6) { e.d = std::min (e.d, b * 4 + 4 - e.t); e.t += (i - b) * 4; M.push_back (e); } } L = std::move (M); }
            std::vector<Ev> ev; for (double o = 0; o < tot; o += len) for (auto e : L) { e.t += o; if (e.t < tot - 1e-6) { e.d = std::min (e.d, tot - e.t); ev.push_back (e); } }
            std::stable_sort (ev.begin(), ev.end(), [] (auto& a, auto& b) { return a.t < b.t; });
            const HC* lastC = nullptr; int lastTurn = -1;
            if (! same && ! drum) for (auto& e : ev)
            {
                const auto& h = H.at (e.t); const auto T = maskOf (h.root, h.q); const bool beat = std::abs (e.t - jround (e.t)) < 0.02; const int turn = (int) std::floor (e.t / H.len);
                if (z.ins == Timp) { e.p = nearest (e.p, (1u << h.root) | (1u << ((h.root + 7) % 12))); continue; }
                if (rc == 'b' && (&h != lastC || turn != lastTurn)) { e.p = nearest (e.p, 1u << h.root); lastC = &h; lastTurn = turn; } else if (beat || e.d >= 0.5 || rc == 'h') e.p = nearest (e.p, T); else e.p = nearest (e.p, sc);
            }
            PartEv o; std::set<std::pair<long, int>> seen;
            for (auto& e : ev) { while (e.p > RHI) e.p -= 12; while (e.p < RLO) e.p += 12; e.v = std::fmod (e.t, 4.0) < 0.02 ? 104 : std::abs (e.t - jround (e.t)) < 0.02 ? 92 : 80; if (seen.insert ({ (long) jround (e.t * 24), e.p }).second) o.ev.push_back (e); }
            if (o.ev.empty()) continue;
            o.key = String::charToString (rc) + String (zi); o.ins = s.ins >= 0 ? s.ins : z.ins == Str && rc == 'p' ? (int) Strs : z.ins == 100 && rc != 'p' ? (int) Harp : classicIns (z.ins); o.perc = drum; o.nm = String (roleName (role)) + (zi ? " " + String (zi + 1) : String());
            static const float gm[] = { 1, 0.62f, 0.95f, 0.6f }, pn[] = { -0.4f, 0.4f, -0.65f, 0.65f, 0, 0.2f }; o.g = s.g * gm[role]; o.pan = rc == 'h' ? pn[zi % 6] : rc == 'p' ? 0.3f : rc == 'm' ? -0.05f : 0; out.push_back (std::move (o));
        }
        return out;
    }
    std::vector<PartEv> mixNotes (const Mix& c, int bars) const { const auto H = harmony (c); std::vector<PartEv> o; for (int r = 0; r < 4; ++r) if (! c.s[r].off) for (auto& p : slotNotes (c, r, bars, H)) o.push_back (p); for (int i = 0; i < (int) o.size(); ++i) o[(size_t) i].i = i; return o; }
    // a passage as the composer left it
    std::vector<PartEv> original (const Passage& x) const { std::vector<PartEv> o; int k = 0; static const float pn[] = { -0.4f, 0.4f, -0.6f, 0.6f }; for (auto& z : x.tr) { PartEv p; p.i = k; p.nm = String (roleName (String (kRoles).indexOfChar (z.role))); p.key = String (k); p.ins = classicIns (z.ins); p.perc = z.ins == 101; p.g = z.role == 'm' ? 0.95f : z.role == 'b' ? 0.9f : 0.6f; p.pan = z.role == 'h' ? pn[k % 4] : 0; p.ev = raw (z.s); for (auto& e : p.ev) e.v = std::fmod (e.t, x.q) < 0.02 ? 102 : std::abs (e.t - jround (e.t)) < 0.02 ? 90 : 80; o.push_back (std::move (p)); ++k; } return o; }
    struct Filter { String find, cat, comp; int mode = 0; };
    std::vector<int> list (const Filter& f, char role = 0) const { juce::StringArray w; w.addTokens (plain (f.find), " ", ""); w.removeEmptyStrings(); std::vector<int> o; for (auto& x : lib.pass) { if (role != 0 && ! x.has (role)) continue; if (f.cat.isNotEmpty() && x.g != f.cat) continue; if (f.comp.isNotEmpty() && x.c != f.comp) continue; if (f.mode != 0 && (f.mode == 2) != x.m) continue; bool ok = true; for (auto& s : w) ok = ok && x.find.contains (s); if (ok) o.push_back (x.i); } return o; }
    void use (int i, int role) { const auto& x = lib.pass[(size_t) i]; if (role >= 0) { if (! x.has (kRoles[role])) return; mix.s[role].k = x.key; mix.s[role].off = false; return; } for (int r = 0; r < 4; ++r) { auto& s = mix.s[r]; s.k = x.has (kRoles[r]) ? x.key : String(); s.off = false; s.tw = 'n'; s.oct = 0; } mix.from = x.has ('h') ? 'h' : x.has ('b') ? 'b' : 'm'; const double b = grid (x).len / 4; mix.bars = b >= 16 ? 16 : b >= 8 ? 8 : 4; }
    void surpriseMix (const Filter& f, int one = -1)
    {
        auto& Q = juce::Random::getSystemRandom();
        for (int r = 0; r < 4; ++r) { auto& s = mix.s[r]; if (one >= 0 ? r != one : s.lock) continue; auto L = list (f, kRoles[r]); if (L.size() < 8) L = list ({}, kRoles[r]); s.k = lib.pass[(size_t) L[(size_t) Q.nextInt ((int) L.size())]].key; s.off = false; s.seed = 1 + Q.nextInt (999); if (one < 0) s.tw = Q.nextDouble() < 0.22 ? "rihs"[Q.nextInt (4)] : 'n'; }
        if (one < 0) mix.from = "hhbm"[Q.nextInt (4)];
    }
    void stepMix (const Filter& f, int role, int d) { auto L = list (f, kRoles[role]); if (L.empty()) return; int at = -1; for (int i = 0; i < (int) L.size(); ++i) if (lib.pass[(size_t) L[(size_t) i]].key == mix.s[role].k) at = i; const int n = (int) L.size(); mix.s[role].k = lib.pass[(size_t) L[(size_t) (at < 0 ? 0 : (at + d + n) % n)]].key; mix.s[role].off = false; }
    String mixName (const Mix& c) const { juce::StringArray n; for (int r = 0; r < 4; ++r) if (auto* x = piecOf (c, r)) n.addIfNotAlreadyThere (x->c); if (n.isEmpty()) return "Classic mix"; if (n.size() > 2) return n[0] + ", " + n[1] + " + " + String (n.size() - 2); return n.joinIntoString (String::fromUTF8 (" \xc3\x97 ")); }
    String keepMix() { bool any = false; for (auto& s : mix.s) any = any || s.k.isNotEmpty(); if (! any) return {}; const String now = juce::JSON::toString (mix.toVar(), true); for (auto& m : mixes) if (juce::JSON::toString (m.second.toVar(), true) == now) return m.first; String b = mixName (mix), n = b; int i = 2; while (mixes.count (n)) n = b + " " + String (i++); mixes[n] = mix; return n; }

    /* saving */
    var toVar() const
    {
        auto* o = new juce::DynamicObject(); o->setProperty ("v", 2); o->setProperty ("view", view); o->setProperty ("score", score); o->setProperty ("col", col); o->setProperty ("write", write); o->setProperty ("own", own); o->setProperty ("prog", chords (prog));
        auto* M = new juce::DynamicObject(); for (auto& a : mods) { auto* q = new juce::DynamicObject(); for (auto& b : a.second) { auto* p = new juce::DynamicObject(); p->setProperty ("ins", b.second.ins < 0 ? String() : insId (b.second.ins)); p->setProperty ("oct", b.second.oct); p->setProperty ("pn", b.second.pn); p->setProperty ("g", b.second.g); p->setProperty ("at", b.second.at); p->setProperty ("off", b.second.off); if (b.second.pan > -2) p->setProperty ("pan", b.second.pan); if (b.second.nm.isNotEmpty()) p->setProperty ("nm", b.second.nm); if (b.second.src.isNotEmpty()) p->setProperty ("src", b.second.src); for (int k = 0; k < 4; ++k) if (! b.second.rl[k].empty()) p->setProperty (String ("rl") + secId (k), String (b.second.rl[k])); q->setProperty (String (b.first), var (p)); } M->setProperty (a.first, var (q)); } o->setProperty ("mods", var (M));
        o->setProperty ("piece", secs (piece)); o->setProperty ("shape", shape); o->setProperty ("loop", pieceLoop); o->setProperty ("mix", mix.toVar()); o->setProperty ("keys", keys); o->setProperty ("keyStep", keyStep); o->setProperty ("keyWait", keyWait); o->setProperty ("keyAfter", keyAfter); auto* X = new juce::DynamicObject(); for (auto& m : mixes) X->setProperty (m.first, m.second.toVar()); o->setProperty ("mixes", var (X)); auto* Y = new juce::DynamicObject(); for (auto& m : myShapes) Y->setProperty (m.first, secs (m.second)); o->setProperty ("shapes", var (Y)); auto* W = new juce::DynamicObject(); for (auto& m : mySounds) W->setProperty (m.first, m.second); o->setProperty ("sounds", var (W)); return var (o);
    }
    void fromVar (const var& v)
    {
        if (! v.isObject()) return; view = juce::jlimit (0, 3, (int) v.getProperty ("view", 0)); const String s = v.getProperty ("score", "Iron Coast").toString(); if (lib.score (s) >= 0) score = s; col = juce::jlimit (0, 3, (int) v.getProperty ("col", 0)); write = v.getProperty ("write", false); own = v.getProperty ("own", false); prog = chords (v["prog"]); if (prog.empty()) prog = defaultProg (score);
        mods.clear(); if (auto* M = v["mods"].getDynamicObject()) for (auto& a : M->getProperties()) if (auto* q = a.value.getDynamicObject()) for (auto& b : q->getProperties()) { PartMod p; p.ins = insFrom (b.value["ins"].toString(), -1); p.oct = juce::jlimit (-2, 2, (int) b.value["oct"]); p.pn = juce::jlimit (0, (int) lib.pats.size() - 1, (int) b.value["pn"]); p.g = b.value["g"]; p.at = b.value["at"]; p.off = b.value["off"]; p.pan = (float) b.value.getProperty ("pan", -9); p.nm = b.value["nm"].toString(); p.src = b.value["src"].toString(); for (int k = 0; k < 4; ++k) { p.rl[k] = b.value.getProperty (String ("rl") + secId (k), "").toString().toStdString(); roll::Head H; if (! roll::head (p.rl[k].c_str(), H)) p.rl[k].clear(); } const int i = lib.moved (a.name.toString(), b.name.toString().getIntValue(), (int) v.getProperty ("v", 1)); if (i >= 0) mods[a.name.toString()][i] = p; }
        piece = secs (v["piece"]); if (piece.empty()) piece = freshShape ("Film cue"); shape = v["shape"].toString(); pieceLoop = v["loop"]; keys = juce::jlimit (0, 3, (int) v.getProperty ("keys", 0)); keyStep = juce::jlimit (0, 2, (int) v.getProperty ("keyStep", 0)); keyWait = v.getProperty ("keyWait", true); keyAfter = v.getProperty ("keyAfter", true); mix = Mix::from_ (v["mix"]); mixes.clear(); if (auto* X = v["mixes"].getDynamicObject()) for (auto& m : X->getProperties()) mixes[m.name.toString()] = Mix::from_ (m.value); myShapes.clear(); if (auto* Y = v["shapes"].getDynamicObject()) for (auto& m : Y->getProperties()) { auto L = secs (m.value); if (! L.empty()) myShapes[m.name.toString()] = L; } if ((int) v.getProperty ("v", 1) < 2) { for (auto& q : piece) moveWho (q); for (auto& m : myShapes) for (auto& q : m.second) moveWho (q); } mySounds.clear(); if (auto* W = v["sounds"].getDynamicObject()) for (auto& m : W->getProperties()) mySounds[m.name.toString()] = m.value.toString();
    }
    void moveWho (Sec& q) const { if (isMix (q)) return; std::map<int, int> w; for (auto& x : q.who) { const int i = lib.moved (orchestra (q), x.first, 1); if (i >= 0) w[i] = x.second; } q.who = w; }
    static var secs (const std::vector<Sec>& L) { juce::Array<var> a; for (auto& s : L) a.add (s.toVar()); return a; }
    static std::vector<Sec> secs (const var& v) { std::vector<Sec> o; if (auto* a = v.getArray()) for (auto& x : *a) if (o.size() < 26) o.push_back (Sec::from (x)); return o; }
    static var chords (const std::vector<Chord>& L) { juce::Array<var> a; for (auto& c : L) a.add (c.toVar()); return a; }
    static std::vector<Chord> chords (const var& v) { std::vector<Chord> o; if (auto* a = v.getArray()) for (auto& x : *a) if (o.size() < 16) o.push_back (Chord::from (x)); return o; }
private:
    static void drop (std::vector<PartEv>& N) { N.erase (std::remove_if (N.begin(), N.end(), [] (auto& p) { return p.ev.empty(); }), N.end()); }
};
} // namespace cs
