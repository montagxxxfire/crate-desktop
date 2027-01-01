// Crate XY: one effect you play with one dot. Two engines sit under the pad. Grains breaks the sound into overlapping pieces and
// puts them back somewhere else in time and pitch. Heat is three distortion stages, each on its own part of the spectrum.
// The pad moves up to four settings each way, and Motion moves the pad in time with the song. Plain C++, so the plug-in and the page share it.
#pragma once
#include "bass.h"
#ifndef CXY_RB
#define CXY_RB 18
#endif
namespace cxy {
using namespace rp;
enum P { X_, Y_, MIX, ORDER, G_AMT, G_SIZE, G_DENS, G_SCAT, G_PIT, G_SPR, G_SCALE, G_REV, G_SLIP, G_PAN, G_STEP, G_DLY, G_FB, S1, S1D = S1 + 1, S1L, S1H, S1M, S2, S3 = S2 + 5, WIDTH = S3 + 5, LOCUT, HICUT, ROOM, GLUE, M_SHAPE, M_RATE, M_AMT, M_ENV, OUT, NP };
enum Kind { PCT, LIST, HZ, MS, SEMI, DB, BI };
struct Info { const char* code; const char* name; float def; uint8_t kind; float lo, hi; const char* list; };
static const char* const STAGES = "Off|Tube|Tape|Clip|Fold|Fuzz|Octave|Sine|Scream|Crush|Alias|Self FM|Ring";
static const char* const NOTES = "1/1|1/2|1/2 dot|1/4|1/4 dot|1/8|1/8 dot|1/8 trip|1/16|1/32";
inline const Info& info(int p) {
    static const Info t[NP] = {
        { "x", "Across", .5f, PCT, 0, 1, 0 }, { "y", "Up", .5f, PCT, 0, 1, 0 }, { "mix", "Mix", 1, PCT, 0, 1, 0 }, { "ord", "Order", 0, LIST, 0, 1, "Grains first|Heat first" },
        { "ga", "Grains", 0, PCT, 0, 1, 0 }, { "gs", "Size", .5f, MS, 8, 600, 0 }, { "gd", "Density", .5f, PCT, 0, 1, 0 }, { "gt", "Scatter", .1f, PCT, 0, 1, 0 }, { "gp", "Pitch", .5f, SEMI, -24, 24, 0 }, { "gc", "Pitch spread", 0, PCT, 0, 1, 0 }, { "gk", "Scale", 0, LIST, 0, 6, "Octaves|Fifths|Minor|Major|Pentatonic|Chromatic|Loose" }, { "gr", "Backwards", 0, PCT, 0, 1, 0 }, { "gl", "Slow time", 0, PCT, 0, 1, 0 }, { "gw", "Spread out", .4f, PCT, 0, 1, 0 }, { "gn", "In time", 0, LIST, 0, 5, "Free|1/4|1/8|1/8 trip|1/16|1/32" }, { "gq", "Echo time", .56f, LIST, 0, 9, NOTES }, { "gf", "Echo", 0, PCT, 0, 1, 0 },
        { "h1", "Stage 1", 0, LIST, 0, 12, STAGES }, { "d1", "Stage 1 heat", .4f, PCT, 0, 1, 0 }, { "l1", "Stage 1 from", 0, HZ, 20, 20000, 0 }, { "u1", "Stage 1 to", 1, HZ, 20, 20000, 0 }, { "m1", "Stage 1 mix", 1, PCT, 0, 1, 0 },
        { "h2", "Stage 2", 0, LIST, 0, 12, STAGES }, { "d2", "Stage 2 heat", .4f, PCT, 0, 1, 0 }, { "l2", "Stage 2 from", 0, HZ, 20, 20000, 0 }, { "u2", "Stage 2 to", 1, HZ, 20, 20000, 0 }, { "m2", "Stage 2 mix", 1, PCT, 0, 1, 0 },
        { "h3", "Stage 3", 0, LIST, 0, 12, STAGES }, { "d3", "Stage 3 heat", .4f, PCT, 0, 1, 0 }, { "l3", "Stage 3 from", 0, HZ, 20, 20000, 0 }, { "u3", "Stage 3 to", 1, HZ, 20, 20000, 0 }, { "m3", "Stage 3 mix", 1, PCT, 0, 1, 0 },
        { "wd", "Width", .5f, BI, 0, 200, 0 }, { "lc", "Low cut", 0, HZ, 20, 20000, 0 }, { "hc", "High cut", 1, HZ, 20, 20000, 0 }, { "rm", "Space", 0, PCT, 0, 1, 0 }, { "cp", "Glue", 0, PCT, 0, 1, 0 },
        { "ms", "Motion", 0, LIST, 0, 9, "Circle|Figure eight|Side to side|Up and down|Spiral|Four corners|Random jumps|Wander|Ramp|Pump" }, { "mr", "Speed", .5f, LIST, 0, 8, "8 bars|4 bars|2 bars|1 bar|1/2|1/4|1/8|1/8 trip|1/16" }, { "ma", "Motion amount", 0, PCT, 0, 1, 0 }, { "me", "Follow level", .5f, BI, -100, 100, 0 }, { "out", "Output", .5f, DB, -18, 18, 0 } };
    return t[p];
}
inline const char* about(int p) {
    static const char* const t[NP] = { "", "", "Your sound against the effect", "Which one comes first", "How much is cut into pieces", "How long each piece is", "How many pieces overlap", "How far back pieces may come from", "Moves every piece up or down", "How often a piece jumps to another note", "The notes it may jump to", "How many pieces play backwards", "Slows time. Full holds the moment", "Throws pieces left and right", "Start each piece on a beat", "The gap between repeats", "Repeats the pieces over and over",
        "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "Narrower or wider", "Takes the lows out", "Takes the highs out", "Puts it in a room", "Squeezes it into one piece", "The path the dot takes", "How long one trip takes", "How far it travels", "Louder playing pushes the dot up", "Level at the end" };
    return p >= S1 && p < WIDTH ? ((p - S1) % 5 == 1 ? "How hard it's pushed" : (p - S1) % 5 == 4 ? "How much of it you hear" : "") : t[p];
}
inline int listCount(int p) { const char* s = info(p).list; int n = 1; if (!s) return 0; for (; *s; s++) n += *s == '|'; return n; }
inline int listAt(int p, float v) { int n = listCount(p); return (int)(clampF(v, 0, 1) * (n - 1) + .5f); }
inline float listV(int p, int i) { return (float)i / (listCount(p) - 1); }
inline void listName(int p, int i, Txt& t) { const char* s = info(p).list; while (i > 0 && *s) if (*s++ == '|') i--; while (*s && *s != '|') t.ch(*s++); }
inline float xhz(float v) { return 20 * exp2F(clampF(v, 0, 1) * 9.9658f); }
inline float grainMs(float v) { return 8 * exp2F(clampF(v, 0, 1) * 6.2288f); }
inline void format(int p, float v, char* out, int cap) {
    Txt t(out, cap); const Info& q = info(p); v = clampF(v, 0, 1);
    switch (q.kind) { case LIST: listName(p, listAt(p, v), t); break; case HZ: if (v < .005f || v > .995f) t.s("Open"); else fHz(t, xhz(v)); break; case MS: t.f(grainMs(v), 0).s(" ms"); break; case SEMI: { float s = floorF((v * 2 - 1) * 24 + .5f); if (s > 0) t.ch('+'); t.f(s, 0).s(" st"); break; } case DB: { float d = (v * 2 - 1) * 18; if (d > .05f) t.ch('+'); t.f(d, 1).s(" dB"); break; } case BI: if (p == WIDTH) t.f(v * 200, 0).ch('%'); else { float d = (v * 2 - 1) * 100; if (d > .5f) t.ch('+'); t.f(d, 0).ch('%'); } break; default: t.f(v * 100, 0).ch('%'); }
}

struct Link { int8_t p; float amt; };                       // amt: how far it moves from one side of the pad to the other, in full turns
struct Patch {
    float v[NP]; Link lk[2][4]; bool on = true; char name[28];
    void init() { for (int i = 0; i < NP; i++) v[i] = info(i).def; for (auto& a : lk) for (auto& l : a) l = { -1, 0 }; on = true; const char* n = "Clean"; int i = 0; for (; n[i]; i++) name[i] = n[i]; name[i] = 0; }
};
// what a setting is once the pad has moved it. A link starts from the setting itself at the left, or the bottom
inline float eff(const Patch& q, int p, float x, float y) { float v = q.v[p]; for (int i = 0; i < 4; i++) { if (q.lk[0][i].p == p) v += q.lk[0][i].amt * x; if (q.lk[1][i].p == p) v += q.lk[1][i].amt * y; } return clampF(v, 0, 1); }
// text: "ga.8 gs.3 x:gs.5,gd-.4 y:d1.6"
inline int codeOf(const char*& s) { int best = -1, len = 0; for (int p = 0; p < NP; p++) { const char* c = info(p).code; int n = 0; while (c[n] && s[n] == c[n]) n++; if (!c[n] && n > len) { best = p; len = n; } } s += len; return best; }
inline float numAt(const char*& s) { float g = 1, v = 0; if (*s == '-') { g = -1; s++; } while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0'); if (*s == '.') { s++; float k = .1f; while (*s >= '0' && *s <= '9') { v += (*s++ - '0') * k; k *= .1f; } } return v * g; }
inline void parse(const char* s, Patch& q) {
    q.init(); while (*s) {
        while (*s == ' ' || *s == '\n') s++; if (!*s) break;
        if (*s == '!') { q.on = false; s++; continue; }
        if (*s == '"') { s++; int i = 0; while (*s && *s != '"') { if (i < 27) q.name[i++] = *s; s++; } q.name[i] = 0; if (*s) s++; continue; }
        if ((s[0] == 'x' || s[0] == 'y') && s[1] == ':') { int a = s[0] == 'y', n = 0; s += 2; while (*s && *s != ' ') { int p = codeOf(s); if (p < 0) { while (*s && *s != ' ' && *s != ',') s++; } else { float v = numAt(s); if (n < 4 && p > Y_) q.lk[a][n++] = { (int8_t)p, clampF(v, -1, 1) }; } if (*s == ',') s++; } continue; }
        int p = codeOf(s); if (p < 0) { while (*s && *s != ' ') s++; continue; }
        if (*s == '#') { s++; q.v[p] = clampF(listV(p, (int)numAt(s)), 0, 1); } else q.v[p] = clampF(numAt(s), 0, 1);
    }
}
inline void write(const Patch& q, char* out, int cap) {
    Txt t(out, cap); auto num = [&](float v) { if (v < 0) { t.ch('-'); v = -v; } int k = (int)(v * 1000 + .5f); if (k >= 1000) { t.ch((char)('0' + k / 1000)); k %= 1000; } if (k) { t.ch('.'); char d[3] = { (char)('0' + k / 100), (char)('0' + k / 10 % 10), (char)('0' + k % 10) }; int n = d[2] != '0' ? 3 : d[1] != '0' ? 2 : 1; for (int i = 0; i < n; i++) t.ch(d[i]); } else if (v < 1) t.ch('0'); };
    t.ch('"').s(q.name).ch('"'); if (!q.on) t.s(" !"); for (int p = 0; p < NP; p++) if (fabsF(q.v[p] - info(p).def) > .0005f) { t.ch(' ').s(info(p).code); if (info(p).kind == LIST) { t.ch('#'); t.f((float)listAt(p, q.v[p]), 0); } else num(q.v[p]); }
    for (int a = 0; a < 2; a++) { bool any = false; for (auto& l : q.lk[a]) if (l.p >= 0 && fabsF(l.amt) > .0005f) { t.s(any ? "," : a ? " y:" : " x:").s(info(l.p).code); num(l.amt); any = true; } }
}

struct Preset { const char* name; const char* group; const char* hint; const char* text; };
inline const Preset* presets(int& n) {
    static const Preset t[] = {
        // grains
        { "Event Horizon", "Grains", "Across slows time down, up lifts it an octave", "ga.85 gs.62 gd.6 gt.1 gw.6 rm.2 x:gl.95,gs.2 y:gc.9,rm.3" },
        { "Glass Rain", "Grains", "Tiny bright drops that scatter as you go across", "ga.9 gs.25 gd.35 gt.15 gp.75 gc.3 gk#4 gw.9 rm.25 hc.9 x:gt.7,gd.5 y:gc.6,gs.4" },
        { "Backwash", "Grains", "Everything turns round and washes back in", "ga.9 gs.7 gd.5 gt.2 gr1 gw.5 gf.3 gq#3 x:gf.5,gt.3 y:rm.7,hc-.3" },
        { "Choir Of One", "Grains", "One voice becomes a chord", "ga.8 gs.66 gd.75 gt.12 gk#2 gc.5 gw.8 rm.2 x:gc.5,gt.25 y:gp.25,rm.4" },
        { "Stutter Gate", "Grains", "Sixteenth note slices, tighter to the right", "ga1 gs.55 gd0 gt0 gn#4 gw.2 x:gs-.45,gt.25 y:gr.9,gp.25" },
        { "Frozen Lake", "Grains", "Hold a moment of it still", "ga1 gs.72 gd.9 gt.06 gl1 gw.7 rm.3 x:gt.5,gs.2 y:gc.7,hc-.35" },
        { "Triplet Shuffle", "Grains", "Eighth triplets over straight time", "ga.8 gs.5 gd.1 gn#3 gf.25 gq#7 gw.7 x:gf.55,gt.3 y:gp.25,gc.4" },
        { "Moth Wings", "Grains", "A soft flutter around the sound", "ga.55 gs.32 gd.7 gt.05 gw1 hc.85 x:gd-.45,gs-.15 y:gc.5,wd.4" },
        { "Falling Up", "Grains", "Echoes that climb", "ga.8 gs.6 gd.55 gt.05 gp.75 gf.45 gq#5 gw.6 rm.2 x:gf.45,gs-.2 y:gp.25,rm.35" },
        { "Down The Drain", "Grains", "Echoes that sink", "ga.8 gs.66 gd.55 gp.25 gf.5 gq#6 gw.5 x:gf.4,hc-.45 y:gt.5,rm.4" },
        { "Tape Ghost", "Grains", "An old copy trailing behind", "ga.6 gs.7 gd.6 gt.08 gl.4 gk#6 gc.12 hc.78 h1#2 d1.35 x:gl.5,gc.2 y:gf.7,d1.4" },
        { "Mosaic", "Grains", "The same bar in the wrong order", "ga1 gs.66 gd0 gn#2 gt.4 gw.35 x:gt.6,gr.5 y:gs-.35,gc.5" },
        // heat
        { "Slow Burn", "Heat", "Warm on the left, on fire on the right", "h1#1 d1.15 h2#2 d2.1 x:d1.6,d2.5 y:hc-.3,cp.6" },
        { "Three Alarm", "Heat", "Low, middle and top each catch fire by themselves", "h1#1 d1.3 u1.35 h2#8 d2.25 l2.35 u2.68 h3#4 d3.2 l3.68 cp.3 x:d2.6,d3.5 y:d1.5,wd.25" },
        { "Solder", "Heat", "Folds the top, leaves the sub alone", "h1#4 d1.2 l1.32 h2#1 d2.2 x:d1.7,wd.2 y:l1.25,d2.5" },
        { "Blown Cone", "Heat", "A speaker on its last day", "h1#5 d1.35 u1.72 h2#3 d2.3 hc.74 x:d1.5,hc-.25 y:d2.6,lc.35" },
        { "Nitrous", "Heat", "Octave fuzz that screams as you go up", "h1#6 d1.3 l1.25 h2#8 d2.3 l2.4 x:d1.6,m1-.2 y:d2.6,rm.2" },
        { "Radioactive", "Heat", "Self FM from a tickle to a meltdown", "h1#11 d1.1 l1.25 h2#1 d2.2 x:d1.75,wd.2 y:d2.5,hc-.3" },
        { "Bit Furnace", "Heat", "Digital on the left, destroyed on the right", "h1#9 d1.2 h2#10 d2.1 l2.3 cp.25 x:d1.65,d2.4 y:d2.5,hc-.3" },
        { "Copper Wire", "Heat", "Metal ring that tunes as it goes up", "h1#12 d1.25 l1.25 m1.5 h2#2 d2.25 x:m1.5,d2.4 y:d1.65,wd.2" },
        { "Sub Forge", "Heat", "Only the low end gets hot", "h1#1 d1.35 u1.38 h2#7 d2.15 u2.5 cp.3 x:d1.55,d2.35 y:u1.3,cp.5" },
        { "Air Fryer", "Heat", "Only the air gets crisp", "h1#7 d1.3 l1.72 h2#2 d2.2 l2.6 x:d1.6,wd.35 y:d2.6,l1-.3" },
        { "Parallel Crush", "Heat", "Your sound, with a flattened one underneath", "h1#3 d1.7 m1.35 cp.6 x:m1.55,d1.3 y:cp.4,hc-.25" },
        // both
        { "Supernova", "Both", "Grains that catch fire", "ga.5 gs.5 gd.6 gt.15 gk#1 gc.3 gw.8 h1#4 d1.1 l1.35 h2#1 d2.25 rm.2 x:ga.45,gt.4,gc.4 y:d1.7,d2.4,rm.2" },
        { "Lava Lamp", "Both", "Slow warm blobs", "ga.7 gs.85 gd.6 gt.2 gl.35 gk#1 gc.25 gw.7 h1#2 d1.35 hc.8 rm.25 ma.3 ms#1 mr#1 x:gl.5,gs-.2 y:d1.5,hc.2" },
        { "Broken Elevator", "Both", "Stuck between floors", "ga.9 gs.6 gn#4 gt.2 gk#5 gc.4 h1#9 d1.3 m1.6 x:gt.6,gr.6 y:gc.6,d1.5" },
        { "Hot Static", "Both", "Dust first, then distortion", "ga.75 gs.06 gd.5 gt.1 gw1 h1#8 d1.3 l1.35 x:gd.5,gt.5 y:d1.65,gp.25" },
        { "Reese Shredder", "Both", "Made for a long bass note", "ga.5 gs.4 gn#4 gd.2 gk#0 gc.2 h1#4 d1.3 l1.3 h2#8 d2.3 l2.42 cp.4 ord#1 x:ga.5,gs-.25 y:d1.5,d2.5" },
        { "Drop The Floor", "Both", "Pull it up and right before the drop, then let go", "ga.3 gs.55 gd.6 gf.2 gq#5 x:lc.55,gf.45,rm.4 y:gp.25,ga.6,hc-.1" },
        { "Scrapyard", "Both", "Metal, backwards, in pieces", "ga.8 gs.45 gn#4 gr.4 gt.25 h1#12 d1.4 l1.3 m1.6 h2#3 d2.4 x:gt.6,gr.5 y:d1.5,d2.4" },
        { "Cathedral On Fire", "Both", "Huge, slow and burning", "ga.85 gs.9 gd.8 gt.3 gk#1 gc.4 gw1 rm.6 h1#1 d1.3 h2#4 d2.05 l2.45 x:gt.5,gc.4 y:d1.5,d2.5,rm.2" },
        // motion
        { "Orbit", "Moving", "Goes round by itself, once a bar", "ga.6 gs.5 gd.5 gt.1 gw.8 h1#1 d1.2 l1.25 ms#0 mr#3 ma.7 x:gt.5,gs-.3 y:d1.6,gc.5" },
        { "Talking Steel", "Moving", "Eighth note jaw", "h1#8 d1.45 l1.28 u1.75 h2#2 d2.3 ms#3 mr#6 ma.9 x:d1.4,d2.3 y:u1-.35,l1.25" },
        { "Random Access", "Moving", "Jumps somewhere new every eighth", "ga1 gs.5 gn#4 gt.1 h1#9 d1.1 m1.5 ms#6 mr#6 ma1 x:gt.7,gr.5,gp.25 y:d1.6,gs-.3" },
        { "Sidecar", "Moving", "Pumps with the beat", "ga.5 gs.66 gd.7 gw.9 rm.35 ms#9 mr#5 ma1 x:ga.3,rm.3 y:hc-.35,out-.3" },
        { "Slow Tide", "Moving", "Eight bars out, eight bars back", "ga.65 gs.75 gd.6 gt.15 gk#1 gc.25 gw.8 rm.3 ms#4 mr#0 ma.9 x:gt.5,gl.5 y:rm.4,gc.4" },
        { "Corner Shop", "Moving", "Four sounds, one on each beat", "ga.5 gs.5 gn#4 h1#4 d1.1 l1.3 ms#5 mr#3 ma1 x:ga.5,gp.25 y:d1.7,wd.3" },
        { "Hit Me", "Moving", "The harder you play, the hotter it gets", "h1#1 d1.15 h2#4 d2.05 l2.35 me1 ma.0 x:gf.4,rm.3 y:d1.6,d2.6" },
        { "Bouncing Ball", "Moving", "Speeds up through the bar", "ga.95 gs.6 gn#2 gt0 gw.4 ms#8 mr#3 ma1 x:gs-.4,gd.4 y:gp.25" },
        // simple
        { "Filter And Room", "Simple", "Across opens the filter, up adds a room", "hc.35 x:hc.65 y:rm.8" },
        { "Thin Then Echo", "Simple", "Across takes the lows away, up repeats it", "ga.5 gs.6 gd.3 gq#4 x:lc.6 y:gf.85,rm.2" },
        { "Build Up", "Simple", "Pull to the top right before the drop", "ga0 gn#4 gs.5 x:lc.5,rm.35 y:ga1,gs-.25" },
        { "Repeat And Crush", "Simple", "Across repeats it, up breaks it into bits", "ga0 gn#2 gs.66 gd0 gt.3 h1#9 d1.1 m1.0 x:ga1,gs-.3 y:m11,d1.6" },
        { "Dark And Dirty", "Simple", "Across adds dirt, up takes the light away", "h1#1 d1.1 x:d1.75 y:hc-.6" },
        // gentle
        { "Just Warm It", "Gentle", "A little tube and tape", "h1#1 d1.18 h2#2 d2.15 x:d1.3,d2.25 y:cp.5,hc-.2" },
        { "Halo", "Gentle", "A quiet shimmer behind", "ga.3 gs.66 gd.7 gp.75 gw1 rm.4 x:ga.4,rm.3 y:gc.5,gf.4" },
        { "Wider", "Gentle", "Spreads it out without losing the middle", "ga.25 gs.3 gd.8 gt.03 gw1 wd.6 x:wd.35,ga.25 y:rm.3,h1.0" },
        { "Dust Jacket", "Gentle", "An old record of itself", "ga.2 gs.5 gl.3 gk#6 gc.08 h1#2 d1.3 hc.82 lc.25 x:d1.4,hc-.25 y:ga.4,lc.2" },
        { "Parallel Glow", "Gentle", "Heat underneath, clean on top", "h1#1 d1.6 m1.25 cp.3 rm.08 x:m1.45 y:rm.3,wd.25" } };
    n = (int)(sizeof(t) / sizeof(t[0])); return t;
}

// ---- the sound ----------------------------------------------------------------------------------------------------------------------
inline double noteBeats(int i) { static const double t[] = { 4, 2, 3, 1, 1.5, .5, .75, 1 / 3., .25, .125 }; return t[i < 0 ? 0 : i > 9 ? 9 : i]; }
struct Engine {
    static constexpr int RB = CXY_RB, RN = 1 << RB, RM = RN - 1, MAXG = 32, Q = 16;
    float ring[2][RN], echo[2][RN]; int w = 0, rw = 0, got = 0; float sr = 48000; Rng rng;
    struct Grain { bool on = false; double pos = 0, inc = 1; int n = 0, len = 1; float gl = 0, gr = 0; } gr[MAXG]; double next = 0, slip = 0; long long lastStep = -1;
    struct Stage { float lo[2] = {}, hi[2] = {}, lo2[2] = {}, hi2[2] = {}, in = 1e-4f, out = 1e-4f, hold[2] = {}, ph = 0, tone[2] = {}, res1[2] = {}, res2[2] = {}, dc[2] = {}; float line[2][256] = {}; int c = 0, lw = 0; float g = 1; } st[3]; Half up[2], dn[2];
    float cur[NP] = {}; bool fresh = true; float env = 0, comp = 1, px = .5f, py = .5f, mute = 0; double beat = 0; float jx = 0, jy = 0; long long jAt = -99; float wx[2] = {}, wy[2] = {};
    float lcs[2][2] = {}, hcs[2][2] = {}; float fdn[4][8192]; int fw = 0; float fl[4] = {}; float side[2048]; int sw = 0; float hot = 0;   // hot: how hard Heat is working, for the picture
    struct Seen { float x, y, pan, size, lev; } seen[MAXG]; int nSeen = 0;
    void prepare(float s) { sr = s < 8000 ? 8000 : s; reset(); }
    void reset() { for (auto& a : ring) for (float& v : a) v = 0; for (auto& a : echo) for (float& v : a) v = 0; for (auto& g : gr) g.on = false; for (auto& a : fdn) for (float& v : a) v = 0; for (float& v : side) v = 0; for (auto& s : st) s = Stage(); for (int c = 0; c < 2; c++) { up[c] = Half(); dn[c] = Half(); lcs[c][0] = lcs[c][1] = hcs[c][0] = hcs[c][1] = 0; } for (float& v : fl) v = 0; w = rw = got = fw = sw = 0; next = slip = 0; lastStep = -1; fresh = true; env = 0; comp = 1; rng.s = 12345; jAt = -99; hot = 0; }
    // where Motion has pushed the dot to
    void motion(const Patch& q, double b) {
        static const double R[] = { 32, 16, 8, 4, 2, 1, .5, 1 / 3., .25 }; const double T = R[listAt(M_RATE, q.v[M_RATE])], ph = b / T, u = ph - floorD(ph); const float a = q.v[M_AMT] * .5f, t = (float)u; float dx = 0, dy = 0;
        switch (listAt(M_SHAPE, q.v[M_SHAPE])) {
            case 0: dx = sinTurn(t); dy = sinTurn(t + .25f); break; case 1: dx = sinTurn(t); dy = sinTurn(t * 2) * .8f; break; case 2: dx = sinTurn(t); break; case 3: dy = sinTurn(t); break;
            case 4: { float r = t < .5f ? t * 2 : 2 - t * 2; dx = sinTurn(t * 4) * r; dy = sinTurn(t * 4 + .25f) * r; break; } case 5: { int k = (int)(t * 4); dx = k == 1 || k == 2 ? 1.f : -1.f; dy = k >= 2 ? 1.f : -1.f; break; }
            case 6: { long long k = (long long)floorD(ph); if (k != jAt) { jAt = k; jx = hash01((int)(k * 2 + 11)) * 2 - 1; jy = hash01((int)(k * 2 + 12)) * 2 - 1; } dx = jx; dy = jy; break; }
            case 7: { long long k = (long long)floorD(ph); float s = t * t * (3 - 2 * t); auto h = [](long long i, int o) { return hash01((int)(i * 2 + o)) * 2 - 1; }; dx = lerp(h(k, 31), h(k + 1, 31), s); dy = lerp(h(k, 32), h(k + 1, 32), s); break; }
            case 8: dx = t * 2 - 1; dy = t * t * 2 - 1; break; case 9: { float s = exp2F(-t * 5); dy = s * 2 - 1; dx = -dy; break; } }
        const float f = (q.v[M_ENV] * 2 - 1) * clampF(env * 1.6f, 0, 1); px = clampF(q.v[X_] + dx * a, 0, 1); py = clampF(q.v[Y_] + dy * a + f, 0, 1);
    }
    static float pole(float& s, float x, float k) { s += k * (x - s); return s; }
    static float shape(Stage& s, int c, int type, float x, float d, float sr2) {
        const float g = 1 + d * d * 40;
        switch (type) {
            case 1: { float y = x * g + .18f * d; y = y > 0 ? tanhF(y) : tanhF(y * .75f) * 1.15f; return y; }
            case 2: { float y = tanhF(x * (1 + d * d * 14)); s.tone[c] += (.75f - d * .45f) * (y - s.tone[c]); return s.tone[c]; }
            case 3: return clampF(x * g, -1, 1);
            case 4: return sinTurn(x * (.16f + d * d * 2.2f));
            case 5: { float y = x * (1 + d * 120) + .25f * d; return y / (.35f + fabsF(y)) * (fabsF(x) < .002f * d ? 0.f : 1.f); }
            case 6: return lerp(x, fabsF(x) * 2 - .25f * fabsF(x), d) * (1 + d) + .0f;
            case 7: return sinTurn(tanhF(x * (1 + d * 3)) * (.25f + d * 1.3f));
            case 8: { float k = 2 * sinTurn(clampF(900 * exp2F(d * 1.6f) / sr2, .001f, .12f) * .5f), y = tanhF(x * (1 + d * 18) + s.res1[c] * (1.2f + d * 1.3f)); s.res2[c] += k * s.res1[c]; float hp = y - s.res2[c] - .35f * s.res1[c]; s.res1[c] = clampF(s.res1[c] + k * hp, -2, 2); return tanhF(y * .6f + s.res1[c] * 1.3f); }
            case 9: { float n = exp2F(1 + (1 - d) * 9); return __builtin_floorf(x * n + .5f) / n; }
            case 10: { if (c == 0) { s.ph += .5f * exp2F(-d * 6.2f); if (s.ph >= 1 || s.c == 0) { s.ph -= floorF(s.ph); s.c = 3; } } if (s.c & (1 << c)) { s.hold[c] = x; s.c &= ~(1 << c); if (!s.c) s.c = 4; } return s.hold[c]; }
            case 11: { s.line[c][s.lw & 255] = x; float m = 2 + (x * .5f + .5f) * d * d * 180 + d * 4; m = clampF(m, 1, 250); int i = (int)m; float f = m - i; float a = s.line[c][(s.lw - i) & 255], b = s.line[c][(s.lw - i - 1) & 255]; if (c) s.lw++; return a + f * (b - a); }
            case 12: { if (c == 0) { s.ph += 40 * exp2F(d * 6.5f) / sr2; s.ph -= floorF(s.ph); } return x * sinTurn(s.ph) * 1.5f; } }
        return x;
    }
    void heat(const float* e, float* L, float* R, int n) {
        bool any = false; for (int k = 0; k < 3; k++) any = any || listAt(S1 + k * 5, e[S1 + k * 5]) > 0; float* ch[2] = { L, R }; if (!any) { hot *= .98f; return; } const float sr2 = sr * 2; float buf[2][Q * 2]; float act = 0;
        for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) { buf[c][i * 2] = up[c].run(ch[c][i] * 2); buf[c][i * 2 + 1] = up[c].run(0); }
        for (int k = 0; k < 3; k++) {
            const int b0 = S1 + k * 5, ty = listAt(b0, e[b0]); if (!ty) continue; Stage& s = st[k]; const float d = e[b0 + 1], m = e[b0 + 4]; float fa = xhz(e[b0 + 2]), fb = xhz(e[b0 + 3]); if (fb < fa * 1.2f) fb = fa * 1.2f; const bool cutL = e[b0 + 2] > .01f, cutH = e[b0 + 3] < .99f; const float ka = 1 - exp2F(-9.06472f * fa / sr2), kb = 1 - exp2F(-9.06472f * (fb > sr * .45f ? sr * .45f : fb) / sr2), kr = 1 - exp2F(-1 / (.05f * sr2)), g = s.g;
            for (int i = 0; i < n * 2; i++) for (int c = 0; c < 2; c++) {
                const float x = buf[c][i]; float b = x; if (cutH) { pole(s.hi[c], b, kb); pole(s.hi2[c], s.hi[c], kb); b = s.hi2[c]; } if (cutL) { pole(s.lo[c], b, ka); pole(s.lo2[c], s.lo[c], ka); b -= s.lo2[c] + (s.lo[c] - s.lo2[c]); }
                float y = shape(s, c, ty, b, d, sr2); s.dc[c] += .0006f * (y - s.dc[c]); y -= s.dc[c]; s.in += kr * (b * b - s.in); s.out += kr * (y * y - s.out); buf[c][i] = x + m * (y * g - b);
            }
            // as loud after as before, and a little louder when it's pushed
            const float want = s.in > 1e-8f ? clampF(__builtin_sqrtf((s.in + 1e-9f) / (s.out + 1e-9f)) * (1 + .35f * d), 0, 4) : s.g; s.g += .12f * (want - s.g); act += d * m * clampF(__builtin_sqrtf(s.in) * 4, 0, 1);
        }
        for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) { dn[c].run(buf[c][i * 2]); ch[c][i] = dn[c].run(buf[c][i * 2 + 1]); } hot += .2f * (clampF(act, 0, 1.5f) - hot);
    }
    static int snapTo(int scale, float r, Rng& g) { static const int8_t S[6][7] = { { -12, 12, 0, 12, -12, 24, 0 }, { 7, 12, -12, 19, 0, 7, -5 }, { 3, 7, 12, 10, 0, -5, 15 }, { 4, 7, 12, 11, 0, -5, 16 }, { 3, 5, 7, 10, 12, 0, -2 }, { 1, 2, 4, 6, 8, 11, -1 } }; (void)r; return S[scale][(int)(g.next() * 6.999f)]; }
    void grains(const float* e, float* L, float* R, int n, double b, double bps) {
        const float amt = e[G_AMT], ms = grainMs(e[G_SIZE]), fb = e[G_FB] * .86f; const int step = listAt(G_STEP, e[G_STEP]), len = (int)clampF(ms * .001f * sr, 32, RN * .25f), sc = listAt(G_SCALE, e[G_SCALE]); const double beatN = bps > 0 ? 1 / bps : sr * .5;
        const int dl = (int)clampF((float)(noteBeats(listAt(G_DLY, e[G_DLY])) * beatN), 64, RN - 4096.f); const float over = 1 + e[G_DENS] * 7, slow = e[G_SLIP], same = 1 - clampF(e[G_SPR] * 1.2f + e[G_SCAT] * 2 + e[G_REV], 0, 1); const double win = beatN * 2 < RN * .4 ? beatN * 2 : RN * .4; static const double ST[] = { 0, 1, .5, 1 / 3., .25, .125 };
        for (int i = 0; i < n; i++) {
            const float eL = echo[0][(w - dl) & RM], eR = echo[1][(w - dl) & RM], k = slow > .97f && got > win && !(b - floorD(b / 8) * 8 < 1) ? 0.f : 1.f;       // at the very end of Slow time the moment is held, and caught again every two bars
            if (k > 0) { ring[0][rw & RM] = L[i] + eR * fb; ring[1][rw & RM] = R[i] + eL * fb; rw++; if (got < RN) got++; } bool fire = false;
            if (k > 0) { slip += slow; if (slip > win) slip -= win; if (slow < .005f && slip > 0) slip = slip > 4 ? slip - 4 : 0; } else { slip -= 1; if (slip < 0) slip += win; }
            if (step) { const long long s = (long long)floorD((b + i * bps) / ST[step] + 1e-7); if (s != lastStep) { lastStep = s; fire = true; } } else if ((next -= 1) <= 0) { next += len / over; if (next < 1) next = 1; fire = true; }
            if (fire && amt > .001f) for (auto& g : gr) if (!g.on) {
                float st2 = floorF((e[G_PIT] * 2 - 1) * 24 + .5f); if (rng.next() < e[G_SPR]) st2 += sc == 6 ? (rng.next() * 2 - 1) * 1.2f * (1 + e[G_SPR] * 2) : (float)snapTo(sc, 0, rng); double inc = exp2F(clampF(st2, -36, 36) / 12); const bool rev = rng.next() < e[G_REV]; const double far = e[G_SCAT] * e[G_SCAT] * (beatN * 4 < RN * .5 ? beatN * 4 : RN * .5) * rng.next();
                double back = far + slip + (inc > 1 && !rev ? len * (inc - 1) : 0) + 2; if (step && e[G_SCAT] > .02f) { const double u = ST[step] * beatN; back = floorD(back / u) * u + (inc > 1 && !rev ? len * (inc - 1) : 0) + 2; } if (back > RN * .7) back = RN * .7;
                const double at = (double)rw; g.on = true; g.n = 0; g.len = len; g.inc = rev ? -inc : inc; g.pos = at - back; const float p = .5f + (rng.next() - .5f) * e[G_PAN]; g.gl = __builtin_sqrtf(1 - p) * 1.41421f; g.gr = __builtin_sqrtf(p) * 1.41421f; break; }
            float gl = 0, gR = 0; for (auto& g : gr) if (g.on) {
                const double q = g.pos; const long long a = (long long)floorD(q); const float f = (float)(q - a), t = (float)g.n / g.len, edge = step ? .06f : .5f, wn = t < edge ? .5f - .5f * sinTurn(t / edge * .5f + .25f) : t > 1 - edge ? .5f - .5f * sinTurn((1 - t) / edge * .5f + .25f) : 1.f;
                const float l = ring[0][a & RM] + f * (ring[0][(a + 1) & RM] - ring[0][a & RM]), r = ring[1][a & RM] + f * (ring[1][(a + 1) & RM] - ring[1][a & RM]); gl += l * g.gl * wn; gR += r * g.gr * wn; g.pos += g.inc; if (++g.n >= g.len) g.on = false; }
            const float nrm = step ? 1.f : 1.15f * exp2F(-(.5f + .45f * same) * log2F(over * .5f + .5f)); gl *= nrm; gR *= nrm; echo[0][w & RM] = tanhF(gl * .8f) * 1.25f; echo[1][w & RM] = tanhF(gR * .8f) * 1.25f; w++;
            const float dry = amt < .5f ? 1 : 2 - 2 * amt, wet = amt < .5f ? amt * 2 : 1; L[i] = L[i] * dry + gl * wet; R[i] = R[i] * dry + gR * wet;
        }
    }
    void process(const Patch& q, float* L, float* R, int n, double b, double bpm) { const double bps = bpm / 60 / sr; for (int o = 0; o < n; o += Q) { const int m = n - o < Q ? n - o : Q; block(q, L + o, R + o, m, b + o * bps, bps); } beat = b + n * bps; }
    void block(const Patch& q, float* L, float* R, int n, double b, double bps) {
        float pk = 0; for (int i = 0; i < n; i++) { const float a = fabsF(L[i]) + fabsF(R[i]); if (a > pk) pk = a; } pk *= .5f; env += (pk > env ? .25f : .006f) * (pk - env); motion(q, b);
        for (int p = MIX; p < NP; p++) { const float t = eff(q, p, px, py); cur[p] = fresh || info(p).kind == LIST ? t : cur[p] + .09f * (t - cur[p]); } fresh = false; const float* e = cur;
        mute += .02f * ((q.on ? 1.f : 0.f) - mute); float dL[Q], dR[Q]; for (int i = 0; i < n; i++) { dL[i] = L[i]; dR[i] = R[i]; } if (!q.on && mute < .001f) { mute = 0; for (int i = 0; i < n; i++) { ring[0][rw & RM] = L[i]; ring[1][rw & RM] = R[i]; rw++; if (got < RN) got++; echo[0][w & RM] = echo[1][w & RM] = 0; w++; } return; }
        if (listAt(ORDER, e[ORDER])) { heat(e, L, R, n); grains(e, L, R, n, b, bps); } else { grains(e, L, R, n, b, bps); heat(e, L, R, n); }
        const float kl = 1 - exp2F(-9.06472f * xhz(e[LOCUT]) / sr), kh = 1 - exp2F(-9.06472f * (xhz(e[HICUT]) > sr * .45f ? sr * .45f : xhz(e[HICUT])) / sr), wd = e[WIDTH] * 2, room = e[ROOM], gl = e[GLUE], out = db2g((e[OUT] * 2 - 1) * 18); const bool lc = e[LOCUT] > .01f, hc = e[HICUT] < .99f;
        static const int D[4] = { 1687, 2053, 2539, 3067 }; const float sc = sr / 48000 > 2.5f ? 2.5f : sr / 48000, dec = .72f + room * .22f;
        for (int i = 0; i < n; i++) {
            float x[2] = { L[i], R[i] }; for (int c = 0; c < 2; c++) { if (lc) { x[c] -= pole(lcs[c][0], x[c], kl); x[c] -= pole(lcs[c][1], x[c], kl); } if (hc) { x[c] = pole(hcs[c][0], x[c], kh); x[c] = pole(hcs[c][1], x[c], kh); } }
            if (wd != 1) { float M = (x[0] + x[1]) * .5f, S = (x[0] - x[1]) * .5f * (wd < 1 ? wd : 1 + (wd - 1) * .8f); side[sw & 2047] = M; if (wd > 1) S += (side[(sw - (int)(sr * .0125f)) & 2047] - .0f) * (wd - 1) * .3f; sw++; x[0] = M + S; x[1] = M - S; }
            if (room > .004f) { float r[4], s = 0; for (int k = 0; k < 4; k++) { r[k] = fdn[k][(fw - (int)(D[k] * sc)) & 8191]; fl[k] += .38f * (r[k] - fl[k]); s += fl[k]; } s *= .5f; for (int k = 0; k < 4; k++) fdn[k][fw & 8191] = (x[k & 1]) * .5f + (fl[k] - s) * dec + 1e-20f; fw++; const float g = room * .9f; x[0] += (r[0] + r[2]) * g; x[1] += (r[1] + r[3]) * g; x[0] *= 1 - room * .25f; x[1] *= 1 - room * .25f; }
            if (gl > .004f) { const float a = fabsF(x[0]) > fabsF(x[1]) ? fabsF(x[0]) : fabsF(x[1]), th = .5f - .38f * gl, t = a > th ? exp2F(log2F(th / a) * (.5f + .35f * gl)) : 1.f; comp += (t < comp ? .02f : .0006f) * (t - comp); const float mk = comp * (1 + gl * .9f); x[0] *= mk; x[1] *= mk; }
            const float m = e[MIX] * mute; for (int c = 0; c < 2; c++) { float y = x[c] * out; const float a = fabsF(y); if (a > .9f) y = (y > 0 ? 1.f : -1.f) * (.9f + .1f * tanhF((a - .9f) * 5)); if (!(y > -8 && y < 8)) { y = 0; } (c ? R : L)[i] = (c ? dR : dL)[i] * (1 - m) + y * m; }
        }
        nSeen = 0; for (auto& g : gr) if (g.on && nSeen < MAXG) { const double lag = (double)rw - g.pos; const float t = (float)g.n / g.len; seen[nSeen++] = { clampF((float)(lag / (bps > 0 ? 2 / bps : sr)), 0, 1), (float)(log2F((float)(g.inc < 0 ? -g.inc : g.inc))), g.gr - g.gl, (float)g.len / sr, 1 - fabsF(t * 2 - 1) }; }
    }
};
} // namespace cxy
