// Crate XY: one dot, four corners. Each corner holds an effect, the middle is your sound untouched, and moving toward a corner
// brings its effect in. Every effect has two settings you shape by dragging its picture: one across, one up.
// The pictures are drawn here as plain shapes, so the plug-in and Crate's page show the same thing.
#pragma once
#include "xy.h"
#ifndef COR_DB
#define COR_DB 18
#endif
namespace cor {
using namespace rp;
enum Fx { GRAINS, REPEAT, FREEZE, PITCH, BACK, TUBE, TAPE, CLIP, FOLD, FUZZ, SCREAM, CRUSH, METAL, ECHO, SPACE, FILTER, THIN, WIDE, NFX };
struct FxInfo { const char* code; const char* name; const char* group; const char* ax; const char* up; const char* about; uint32_t col; float a, b; };
inline const FxInfo& fx(int i) {
    static const FxInfo t[NFX] = {
        { "gr", "Grains", "Pieces", "Size", "Scatter", "Cuts the sound into overlapping pieces", 0x4fd0e7, .5f, .35f },
        { "rp", "Repeat", "Pieces", "Length", "Fall", "Catches a slice and plays it again and again", 0xf5cf57, .5f, 0 },
        { "fz", "Freeze", "Pieces", "Color", "Shimmer", "Holds one moment still", 0xa9dcff, .6f, .2f },
        { "pt", "Pitch", "Pieces", "Chord", "Pitch", "Moves it up or down, or turns it into a chord", 0xb9a3ff, 0, .75f },
        { "bk", "Backwards", "Pieces", "Size", "Scatter", "Plays the pieces in reverse", 0x6fb4ff, .6f, .1f },
        { "tb", "Warm tube", "Heat", "Tone", "Push", "Warm and round", 0xff9a4d, .6f, .45f },
        { "tp", "Tape", "Heat", "Tone", "Push", "Soft and a little dull, like old tape", 0xe8b07a, .5f, .5f },
        { "cl", "Hard clip", "Heat", "Tone", "Push", "Flat, loud and hard", 0xff7a4d, .65f, .45f },
        { "fd", "Fold", "Heat", "Tone", "Push", "Folds back on itself. Metallic and bright", 0xff6f91, .6f, .4f },
        { "fu", "Fuzz", "Heat", "Tone", "Push", "Ripped speaker", 0xff5d5d, .6f, .5f },
        { "sc", "Scream", "Heat", "Tone", "Push", "A filter that howls", 0xff4d7d, .5f, .45f },
        { "cr", "Crush", "Heat", "Bits", "Rate", "Turns it into an old game console", 0x7be0a0, .5f, .4f },
        { "mt", "Metal", "Heat", "Tune", "Ring", "Rings like a struck pipe", 0xc3cbe0, .4f, .6f },
        { "ec", "Echo", "Space", "Time", "Repeats", "Repeats that fade away", 0xff7ab8, .5f, .5f },
        { "sp", "Space", "Space", "Size", "Brightness", "Puts it in a room", 0x6fdc9a, .6f, .6f },
        { "fl", "Dark", "Tone", "Where", "Peak", "Takes the highs away", 0x8f9bff, .35f, .4f },
        { "hp", "Thin", "Tone", "Where", "Peak", "Takes the lows away, for build-ups", 0x9fe3ff, .55f, .3f },
        { "wd", "Wide", "Tone", "Width", "Shimmer", "Spreads it out to the sides", 0x5fd3b5, .7f, .2f } };
    return t[i < 0 ? 0 : i >= NFX ? NFX - 1 : i];
}
// order they run in: pieces, then heat, then tone, then echo and space
inline int rank(int f) { static const uint8_t r[NFX] = { 1, 0, 2, 1, 1, 4, 4, 4, 4, 4, 4, 5, 5, 8, 9, 6, 6, 7 }; return r[f]; }
enum { TL, TR, BL, BR };                                                      // which corner
enum P { X_, Y_, FX0, A0 = FX0 + 4, B0 = A0 + 4, MV = B0 + 4, MR, MA, MIX, OUT, NP };
static const char* const MOVES = "Circle|Figure eight|Side to side|Up and down|Spiral|Four corners|Random jumps|Wander|Ramp|Pump";
static const char* const RATES = "8 bars|4 bars|2 bars|1 bar|1/2|1/4|1/8|1/8 trip|1/16";
static const char* const CN[4] = { "Top left", "Top right", "Bottom left", "Bottom right" };
inline int lists(int p) { return p >= FX0 && p < A0 ? NFX : p == MV ? 10 : p == MR ? 9 : 0; }
inline float defOf(int p) { static const int F[4] = { GRAINS, TUBE, ECHO, SPACE }; if (p <= Y_) return .5f; if (p < A0) return F[p - FX0] / (float)(NFX - 1); if (p < B0) return fx(F[p - A0]).a; if (p < MV) return fx(F[p - B0]).b; return p == MR ? 3 / 8.f : p == MIX ? 1.f : p == OUT ? .5f : 0.f; }
inline void code(int p, Txt& t) { static const char* const c[] = { "x", "y" }; if (p <= Y_) t.s(c[p]); else if (p < MV) t.ch("fab"[(p - FX0) / 4]).i((p - FX0) % 4 + 1); else { static const char* const m[] = { "mv", "mr", "ma", "mix", "out" }; t.s(m[p - MV]); } }
inline void nameOf(int p, Txt& t) { static const char* const c[] = { "Across", "Up" }; if (p <= Y_) t.s(c[p]); else if (p < MV) { const int k = (p - FX0) / 4; t.s(CN[(p - FX0) % 4]).s(k == 0 ? " effect" : k == 1 ? " picture across" : " picture up"); } else { static const char* const m[] = { "Movement", "Movement speed", "Movement amount", "Mix", "Output" }; t.s(m[p - MV]); } }
inline int pickAt(int p, float v) { const int n = lists(p); return (int)(clampF(v, 0, 1) * (n - 1) + .5f); }
inline void item(const char* s, int i, Txt& t) { while (i > 0 && *s) if (*s++ == '|') i--; while (*s && *s != '|') t.ch(*s++); }

struct Patch { float v[NP]; bool on; char name[28]; void init() { for (int i = 0; i < NP; i++) v[i] = defOf(i); on = true; name[0] = 0; } int f(int c) const { return pickAt(FX0, v[FX0 + c]); } };
// how much of each corner the dot asks for: nothing in the middle, all of it in the corner
inline float amount(int c, float x, float y) { const float dx = (c & 1) ? 1 - x : x, dy = c < 2 ? 1 - y : y, d = __builtin_sqrtf(dx * dx + dy * dy); float w = clampF(1 - d * 1.41421f, 0, 1); w = 1 - (1 - w) * (1 - w) * (1 - w * .3f); return w > .985f ? 1 : w < .01f ? 0 : w; }

// what a setting reads, in words. s: 0 across, 1 up
static const float ETB[] = { .125f, .25f, 1 / 3.f, .5f, .75f, 1, 1.5f, 2 };
static const char* const ETN[] = { "1/32", "1/16", "1/8 trip", "1/8", "1/8 dot", "1/4", "1/4 dot", "1/2" };
static const float RTB[] = { .125f, .25f, 1 / 3.f, .5f, 1, 2 };
static const char* const RTN[] = { "1/32", "1/16", "1/8 trip", "1/8", "1/4", "1/2" };
inline int stepOf(float v, int n) { return (int)(clampF(v, 0, .9999f) * n); }
inline int semis(float b) { return (int)floorF((b * 2 - 1) * 24 + .5f); }
static const char* const CHORDS[] = { "One note", "Octaves", "Fifths", "Minor", "Major", "Pentatonic" };
inline float cutHz(float v) { return 90 * exp2F(v * 6.6f); }
inline void fmt(int f, int s, float v, Txt& t) {
    v = clampF(v, 0, 1); auto pct = [&]() { t.f(v * 100, 0).ch('%'); };
    if (!s) switch (f) {
        case GRAINS: case BACK: t.f(cxy::grainMs(.15f + v * .8f), 0).s(" ms"); return; case REPEAT: t.s(RTN[5 - stepOf(v, 6)]); return; case PITCH: t.s(CHORDS[stepOf(v, 6)]); return; case ECHO: t.s(ETN[stepOf(v, 8)]); return;
        case TUBE: case TAPE: case CLIP: case FOLD: case FUZZ: case SCREAM: case FREEZE: t.s(v < .2f ? "Very dark" : v < .42f ? "Dark" : v < .62f ? "Even" : v < .85f ? "Bright" : "Very bright"); return;
        case CRUSH: t.f(1.5f + (1 - v) * 9, 0).s(" bits"); return; case METAL: fHz(t, 40 * exp2F(v * 6)); return; case FILTER: case THIN: fHz(t, cutHz(v)); return; case SPACE: t.s(v < .2f ? "Closet" : v < .4f ? "Room" : v < .65f ? "Hall" : v < .88f ? "Church" : "Cave"); return; }
    else if (f == PITCH) { const int k = semis(v); if (k > 0) t.ch('+'); t.i(k).s(k == 1 || k == -1 ? " step" : " steps"); return; } else if (f == REPEAT && v < .03f) { t.s("None"); return; }
    pct();
}
inline void format(int p, float v, char* out, int cap, const Patch* q = nullptr) { Txt t(out, cap); if (p >= FX0 && p < A0) t.s(fx(pickAt(p, v)).name); else if (q && p >= A0 && p < MV) fmt(q->f((p - A0) % 4), p >= B0, v, t); else if (p == MV) item(MOVES, pickAt(p, v), t); else if (p == MR) item(RATES, pickAt(p, v), t); else if (p == OUT) { const float d = (v * 2 - 1) * 18; if (d > .05f) t.ch('+'); t.f(d, 1).s(" dB"); } else t.f(clampF(v, 0, 1) * 100, 0).ch('%'); }

// text: "Name" 1gr.5,.3 2tb.6,.4 3ec.5,.5 4sp.6,.6 mv#0 mr#3 ma.5
inline void parse(const char* s, Patch& q) {
    q.init(); auto num = [&]() { return clampF(cxy::numAt(s), 0, 1); };
    while (*s) { while (*s == ' ' || *s == '\n') s++; if (!*s) break;
        if (*s == '!') { q.on = false; s++; continue; } if (*s == '"') { s++; int i = 0; while (*s && *s != '"') { if (i < 27) q.name[i++] = *s; s++; } q.name[i] = 0; if (*s) s++; continue; }
        if (*s >= '1' && *s <= '4' && s[1] && s[2]) { const int c = *s - '1'; int f = -1; for (int i = 0; i < NFX; i++) if (fx(i).code[0] == s[1] && fx(i).code[1] == s[2]) f = i; s += 3; if (f < 0) { while (*s && *s != ' ') s++; continue; } q.v[FX0 + c] = f / (float)(NFX - 1); q.v[A0 + c] = fx(f).a; q.v[B0 + c] = fx(f).b; if (*s && *s != ' ' && *s != ',') q.v[A0 + c] = num(); if (*s == ',') { s++; q.v[B0 + c] = num(); } continue; }
        bool hit = false; static const uint8_t PL[] = { MV, MR, MA, MIX, OUT, X_, Y_ }; for (int p : PL) { char k[8]; Txt t(k, 8); code(p, t); int n = 0; while (k[n] && s[n] == k[n]) n++; if (k[n]) continue; s += n; if (*s == '#') { s++; q.v[p] = clampF(cxy::numAt(s) / (lists(p) - 1), 0, 1); } else q.v[p] = num(); hit = true; break; }
        if (!hit) while (*s && *s != ' ') s++; }
}
inline void write(const Patch& q, char* out, int cap) {
    Txt t(out, cap); auto num = [&](float v) { int k = (int)(clampF(v, 0, 1) * 1000 + .5f); if (k >= 1000) { t.ch('1'); return; } if (!k) { t.ch('0'); return; } t.ch('.').ch((char)('0' + k / 100)).ch((char)('0' + k / 10 % 10)).ch((char)('0' + k % 10)); };
    t.ch('"').s(q.name).ch('"'); if (!q.on) t.s(" !"); for (int c = 0; c < 4; c++) { t.ch(' ').i(c + 1).s(fx(q.f(c)).code); num(q.v[A0 + c]); t.ch(','); num(q.v[B0 + c]); }
    static const uint8_t PL[] = { X_, Y_, MV, MR, MA, MIX, OUT }; for (int p : PL) if (fabsF(q.v[p] - defOf(p)) > .0005f) { t.ch(' '); code(p, t); if (lists(p)) t.ch('#').i(pickAt(p, q.v[p])); else num(q.v[p]); }
}

struct Preset { const char* name; const char* group; const char* text; float x, y; };    // x, y: a good place to hear it
inline const Preset* presets(int& n) {
    static const Preset t[] = {
        { "First Touch", "Start here", "1gr.5,.35 2tb.6,.45 3ec.5,.5 4sp.6,.6", .75f, .75f }, { "Build And Drop", "Start here", "1hp.6,.35 2rp.55,0 3ec.5,.6 4sp.8,.7", .85f, .8f }, { "Filter Pad", "Start here", "1fl.3,.5 2hp.55,.4 3ec.4,.5 4sp.6,.6", .15f, .8f }, { "Dirt Box", "Start here", "1tb.5,.5 2fu.6,.5 3cr.5,.4 4fd.6,.4", .8f, .8f }, { "Space Box", "Start here", "1ec.6,.55 2sp.75,.7 3fz.6,.3 4wd.8,.3", .85f, .85f },
        { "Glass Rain", "Pieces", "1gr.25,.7 2pt.35,.75 3ec.3,.6 4sp.7,.9", .2f, .8f }, { "Broken Loop", "Pieces", "1rp.55,0 2bk.5,.3 3cr.6,.5 4ec.25,.5", .2f, .8f }, { "Falling Up", "Pieces", "1pt.2,.75 2gr.55,.5 3ec.5,.7 4sp.7,.6", .2f, .85f }, { "Frozen Lake", "Pieces", "1fz.7,.4 2fz.3,.1 3gr.8,.3 4sp.9,.7", .15f, .85f }, { "Down The Drain", "Pieces", "1rp.4,.5 2pt0,.25 3fl.25,.5 4ec.6,.7", .15f, .8f }, { "Mosaic", "Pieces", "1gr.65,.9 2rp.7,0 3bk.6,.5 4wd.8,.4", .2f, .8f }, { "Choir Of One", "Pieces", "1pt.6,.5 2pt.75,.75 3fz.6,.5 4sp.8,.6", .2f, .8f },
        { "Slow Burn", "Heat", "1tp.45,.5 2tb.6,.7 3fl.4,.3 4fu.5,.5", .85f, .85f }, { "Bit Furnace", "Heat", "1cr.5,.3 2cr.85,.7 3mt.3,.6 4sc.5,.4", .8f, .8f }, { "Scrapyard", "Heat", "1mt.35,.7 2fd.6,.6 3bk.4,.4 4fu.7,.5", .8f, .8f }, { "Blown Cone", "Heat", "1fu.3,.7 2cl.5,.6 3fl.2,.6 4sp.25,.3", .2f, .85f }, { "Reese Shredder", "Heat", "1sc.5,.6 2fd.65,.5 3rp.65,0 4wd.8,.2", .8f, .8f },
        { "Dub Siren", "Space", "1ec.65,.85 2sc.6,.5 3fl.35,.6 4sp.7,.35", .2f, .8f }, { "Cathedral", "Space", "1sp1,.6 2fz.6,.5 3ec.9,.5 4pt.35,.75", .15f, .85f }, { "Tape Ghost", "Space", "1tp.3,.5 2ec.7,.7 3bk.8,.2 4sp.5,.3", .8f, .8f }, { "Halo", "Space", "1wd.8,.6 2pt.3,.75 3sp.7,.9 4fz.8,.6", .8f, .8f },
        { "Orbit", "Moves by itself", "1gr.5,.5 2tb.6,.5 3ec.4,.5 4sp.6,.6 mv#0 mr#3 ma.75", .5f, .5f }, { "Random Access", "Moves by itself", "1rp.6,0 2cr.6,.5 3gr.35,.7 4bk.5,.3 mv#6 mr#5 ma1", .5f, .5f }, { "Talking Steel", "Moves by itself", "1sc.35,.6 2sc.7,.6 3fl.3,.7 4fl.55,.7 mv#2 mr#6 ma.95", .5f, .72f }, { "Slow Tide", "Moves by itself", "1fz.6,.4 2sp.8,.6 3gr.7,.4 4fl.35,.3 mv#4 mr#0 ma.9", .5f, .5f }, { "Corner Shop", "Moves by itself", "1gr.4,.5 2fd.6,.4 3cr.5,.4 4ec.3,.6 mv#5 mr#3 ma.9", .5f, .5f } };
    n = (int)(sizeof(t) / sizeof(t[0])); return t;
}

// ---- the sound ----------------------------------------------------------------------------------------------------------------------
// a delay whose time can change without clicks, a room with a size, a stutter and a peaky filter; the rest comes from the grain and heat engine
struct Unit {
    cxy::Engine core; cxy::Patch q; int f = -1; float sr = 48000, amt = 0, a = .5f, b = .5f;
    static constexpr int DN = 1 << COR_DB, DM = DN - 1; float dl[2][DN]; int w = 0; float dt = 24000, dl1[2] = {};
    static constexpr int FN = 1 << 14, FM = FN - 1; float fd[8][FN]; int fw = 0; float flp[8] = {}, rsz = .5f;
    bool held = false; int hs = 0, hl = 0, hw = 0; double hp = 0; float hpit = 1; long long bar = -1; int got = 0; float ic[2][2] = {}, cut = .5f;
    void prepare(float s) { sr = s < 8000 ? 8000 : s; core.prepare(sr); f = -1; clear(); }
    void clear() { for (auto& c : dl) for (float& v : c) v = 0; for (auto& c : fd) for (float& v : c) v = 0; for (float& v : flp) v = 0; dl1[0] = dl1[1] = 0; w = fw = 0; held = false; got = 0; bar = -1; amt = 0; for (auto& c : ic) c[0] = c[1] = 0; }
    static bool cored(int f) { return f <= PITCH && f != REPEAT ? true : f == BACK || (f >= TUBE && f <= METAL) || f == WIDE; }
    void setup() { using namespace cxy; q.init(); auto L = [&](int p, int i) { q.v[p] = listV(p, i); };
        switch (f) {
            case GRAINS: q.v[G_SIZE] = .15f + a * .8f; q.v[G_DENS] = .35f + a * .3f; q.v[G_SCAT] = .02f + b * .9f; q.v[G_PAN] = .3f + b * .7f; break;
            case BACK: q.v[G_SIZE] = .15f + a * .8f; q.v[G_DENS] = .4f; q.v[G_SCAT] = .02f + b * .8f; q.v[G_REV] = 1; q.v[G_PAN] = .3f + b * .6f; break;
            case FREEZE: q.v[G_SIZE] = .72f; q.v[G_DENS] = .9f; q.v[G_SCAT] = .08f; q.v[G_SLIP] = 1; q.v[G_PAN] = .8f; L(G_SCALE, 0); q.v[G_SPR] = b * .8f; if (a < .5f) q.v[HICUT] = .45f + a; else q.v[LOCUT] = (a - .5f) * .9f; q.v[ROOM] = .25f; break;
            case PITCH: { static const int S[] = { 0, 0, 1, 2, 3, 4 }; const int c = stepOf(a, 6); q.v[G_SIZE] = .5f; q.v[G_DENS] = .45f; q.v[G_SCAT] = .01f; q.v[G_PIT] = (semis(b) + 24) / 48.f; L(G_SCALE, S[c]); q.v[G_SPR] = c ? .6f : 0; q.v[G_PAN] = c ? .6f : .15f; break; }
            case WIDE: q.v[cxy::WIDTH] = .5f + a * .5f; q.v[G_SIZE] = .4f; q.v[G_DENS] = .7f; q.v[G_PAN] = 1; q.v[G_SCAT] = .03f; L(G_SCALE, 0); q.v[G_SPR] = b * .5f; break;
            case CRUSH: L(S1, 9); q.v[S1D] = .05f + a * .95f; L(S2, 10); q.v[S2 + 1] = b; break;
            case METAL: L(S1, 12); q.v[S1D] = a * .64f; q.v[S1M] = .25f + b * .75f; break;
            default: if (f >= TUBE && f <= SCREAM) { static const int T[] = { 1, 2, 3, 4, 5, 8 }; L(S1, T[f - TUBE]); q.v[S1D] = .12f + b * .88f; if (f == FOLD || f == SCREAM) q.v[S1L] = .28f; if (a < .5f) q.v[HICUT] = .5f + a; else q.v[LOCUT] = (a - .55f) > 0 ? (a - .55f) * .8f : 0; } }
    }
    void want(int nf, float na, float nb) { if (nf != f) { f = nf; a = na; b = nb; setup(); core.fresh = true; held = false; bar = -1; } else if (na != a || nb != b) { a = na; b = nb; setup(); } }
    void process(float* L, float* R, int n, float to, double beat, double bps) {
        if (f < 0) return; const float k = 1 - exp2F(-1.44f * n / (.02f * sr)); amt += k * (to - amt); if (amt < .0005f && to <= 0) amt = 0;
        if (cored(f)) { using namespace cxy; const bool gr = f < TUBE || f == WIDE; float d[2][16]; for (int i = 0; i < n; i++) { d[0][i] = L[i]; d[1][i] = R[i]; } q.on = amt > 0;
            if (amt <= 0) { core.process(q, L, R, n, beat, bps * 60 * sr); for (int i = 0; i < n; i++) { L[i] = d[0][i]; R[i] = d[1][i]; } return; }
            if (gr && f != WIDE) q.v[G_AMT] = f == FREEZE ? 1.f : amt; if (f == WIDE) q.v[G_AMT] = .35f * b;
            core.process(q, L, R, n, beat, bps * 60 * sr); if (!gr || f == WIDE || f == FREEZE) for (int i = 0; i < n; i++) { L[i] = d[0][i] + amt * (L[i] - d[0][i]); R[i] = d[1][i] + amt * (R[i] - d[1][i]); } return; }
        switch (f) { case ECHO: echo(L, R, n, bps); break; case SPACE: room(L, R, n); break; case REPEAT: repeat(L, R, n, to, beat, bps); break; default: filter(L, R, n); }
    }
    void echo(float* L, float* R, int n, double bps) { const double bt = bps > 0 ? 1 / bps : sr * .5; const float T = clampF((float)(ETB[stepOf(a, 8)] * bt), 32, DN - 8.f), fb = .15f + b * .75f; if (fabsF(T - dt) > T * .5f) dt = T;
        for (int i = 0; i < n; i++) { dt += .0004f * (T - dt); const int j = (int)dt; const float fr = dt - j; float r[2]; for (int c = 0; c < 2; c++) { r[c] = dl[c][(w - j) & DM] * (1 - fr) + dl[c][(w - j - 1) & DM] * fr; dl1[c] += .45f * (r[c] - dl1[c]); } const float in = amt; dl[0][w & DM] = tanhF(L[i] * in + dl1[1] * fb); dl[1][w & DM] = tanhF(R[i] * in * .6f + dl1[0] * fb); w++; L[i] += r[0] * .8f; R[i] += r[1] * .8f; } }            // the tail rings on after the dot has left
    void room(float* L, float* R, int n) { static const int D[8] = { 1423, 1777, 2137, 2557, 3049, 3571, 4177, 4831 }; const float sc = (sr / 48000) * (.45f + a * 1.25f), T = .35f + a * a * 6.5f, lp = .12f + b * b * .8f; rsz += .002f * (sc - rsz); float dm[8]; int dl8[8]; for (int k = 0; k < 8; k++) { dl8[k] = (int)clampF(D[k] * sc, 64, FN - 4.f); dm[k] = exp2F(-9.966f * dl8[k] / (T * sr)); }
        for (int i = 0; i < n; i++) { float v[8], s = 0; for (int k = 0; k < 8; k++) { flp[k] += lp * (fd[k][(fw - dl8[k]) & FM] - flp[k]); v[k] = flp[k] * dm[k]; s += v[k]; } s *= .25f; for (int k = 0; k < 8; k++) fd[k][fw & FM] = ((k & 1) ? R[i] : L[i]) * amt * .42f + v[k] - s + 1e-20f; fw++; const float l = v[0] + v[2] - v[4] + v[6], r = v[1] - v[3] + v[5] + v[7]; const float dry = 1 - amt * .35f; L[i] = L[i] * dry + l * .78f; R[i] = R[i] * dry + r * .78f; } }
    void repeat(float* L, float* R, int n, float to, double beat, double bps) { const double bt = bps > 0 ? 1 / bps : sr * .5; const int len = (int)clampF((float)(RTB[5 - stepOf(a, 6)] * bt), 48, DN * .4f);
        for (int i = 0; i < n; i++) { const double bb = beat + i * bps; const long long B = (long long)floorD(bb / 4); dl[0][w & DM] = L[i]; dl[1][w & DM] = R[i]; w++; if (got < DN) got++;
            if (to > .02f && (!held || B != bar || len != hl)) { if (!held || B != bar) { hw = w - 1; } held = true; bar = B; hl = len; hs = hw; hp = 0; hpit = 1; } if (to <= .02f && amt < .01f) held = false; if (!held) continue;
            // the slice is the one starting now, so the first time through is the sound itself
            const int tm = (int)hp, cyc = tm / hl; hp += 1; if (tm % hl == 0) hpit = cyc ? clampF(hpit * exp2F(-b * .3f), .15f, 1) : 1; const int in = tm - cyc * hl; const float ph = in * hpit, e = cyc == 0 ? 1.f : clampF(in / 48.f, 0, 1) * clampF((hl - in) / 48.f, 0, 1); const int z = hs + (int)ph, z1 = z + 1 < w ? z + 1 : z; const float fr = ph - (int)ph;
            for (int c = 0; c < 2; c++) { float& o = c ? R[i] : L[i]; const float y = (dl[c][z & DM] * (1 - fr) + dl[c][z1 & DM] * fr) * e; o += clampF(amt * 1.6f, 0, 1) * (y - o); } } }
    void filter(float* L, float* R, int n) { const bool lo = f == FILTER; const float end = clampF(a, 0, 1), c0 = lo ? 1.05f + (end - 1.05f) * amt : -.25f + (end + .25f) * amt; if (amt <= 0) { for (auto& s : ic) s[0] = s[1] = 0; cut = c0; return; } const float Q = .6f + b * b * 7, kq = 1 / Q, wet = clampF(amt * 12, 0, 1), trim = 1 / (1 + b * b * .9f * amt);
        for (int i = 0; i < n; i++) { cut += .004f * (c0 - cut); const float g0 = clampF(cutHz(cut) / sr, .0002f, .45f), g = sinTurn(g0 * .5f) / sinTurn(g0 * .5f + .25f), h = 1 / (1 + g * (g + kq)); for (int c = 0; c < 2; c++) { float& x = c ? R[i] : L[i]; const float hp = (x - (g + kq) * ic[c][0] - ic[c][1]) * h, bp = g * hp + ic[c][0]; ic[c][0] = clampF(g * hp + bp, -8, 8); const float lp = g * bp + ic[c][1]; ic[c][1] = clampF(g * bp + lp, -8, 8); x += wet * ((lo ? lp : hp) * trim - x); } } }
};
struct Engine {
    Unit u[4]; float sr = 48000, px = .5f, py = .5f, am[4] = {}, mute = 0, mix = 1, out = 1, lim = 1; long long jAt = -99; float jx = 0, jy = 0;
    void prepare(float s) { sr = s < 8000 ? 8000 : s; for (auto& q : u) q.prepare(sr); mute = 0; jAt = -99; lim = 1; for (float& v : am) v = 0; }
    void motion(const Patch& q, double b) { auto& c = u[0].core; cxy::Patch m; m.init(); m.v[cxy::M_SHAPE] = q.v[MV]; m.v[cxy::M_RATE] = q.v[MR]; m.v[cxy::M_AMT] = q.v[MA]; m.v[cxy::X_] = q.v[X_]; m.v[cxy::Y_] = q.v[Y_]; c.jAt = jAt; c.jx = jx; c.jy = jy; c.motion(m, b); jAt = c.jAt; jx = c.jx; jy = c.jy; px = c.px; py = c.py; }
    void process(const Patch& q, float* L, float* R, int n, double b, double bpm) { const double bps = bpm / 60 / sr; for (int o = 0; o < n; o += 16) { const int m = n - o < 16 ? n - o : 16; block(q, L + o, R + o, m, b + o * bps, bps); } }
    void block(const Patch& q, float* L, float* R, int n, double b, double bps) {
        motion(q, b); mute += .02f * ((q.on ? 1.f : 0.f) - mute); if (!q.on && mute < .001f) mute = 0; mix += .05f * (q.v[MIX] - mix); out += .05f * (db2g((q.v[OUT] * 2 - 1) * 18) - out); float d[2][16]; for (int i = 0; i < n; i++) { d[0][i] = L[i]; d[1][i] = R[i]; }
        int o[4] = { 0, 1, 2, 3 }; for (int i = 1; i < 4; i++) for (int j = i; j > 0 && rank(q.f(o[j])) < rank(q.f(o[j - 1])); j--) { const int t = o[j]; o[j] = o[j - 1]; o[j - 1] = t; }
        for (int i = 0; i < 4; i++) { const int c = o[i]; am[c] = q.on ? amount(c, px, py) : 0; u[c].want(q.f(c), q.v[A0 + c], q.v[B0 + c]); u[c].process(L, R, n, am[c], b, bps); }
        const float m = mix * mute; for (int i = 0; i < n; i++) { float l = L[i] * out, r = R[i] * out; if (!(l > -16 && l < 16)) l = 0; if (!(r > -16 && r < 16)) r = 0; const float a = fabsF(l) > fabsF(r) ? fabsF(l) : fabsF(r), dd = fabsF(d[0][i]) > fabsF(d[1][i]) ? fabsF(d[0][i]) : fabsF(d[1][i]), top = dd > .98f ? dd : .98f, t = a > top ? top / a : 1; lim = t < lim ? t : lim + .0002f * (t - lim); L[i] = d[0][i] * (1 - m) + l * lim * m; R[i] = d[1][i] * (1 - m) + r * lim * m; }
    }
};

// ---- the pictures -------------------------------------------------------------------------------------------------------------------
// shapes in a box w by h. R x y w h radius alpha, C x y r alpha, L alpha width n x y..., F (filled) alpha n x y...
struct Pen { float* o; int cap, n = 0; template <class... T> void put(T... l) { const float a[] = { (float)l... }; if (n + (int)sizeof...(l) >= cap) return; for (float v : a) o[n++] = v; } void rect(float x, float y, float w, float h, float r, float a) { put(1, x, y, w, h, r, a); } void dot(float x, float y, float r, float a) { put(2, x, y, r, a); } };
inline float wob(int i, float t) { return sinTurn(hash01(i * 7 + 3) + t * (.25f + .35f * hash01(i * 5 + 1))); }
// amt: how far in the corner's effect is, t: seconds. Across is always wider or longer to the right, up is always more at the top
inline int draw(int f, float a, float b, float amt, float t, float w, float h, float* out, int cap) {
    Pen p{ out, cap }; const float live = .5f + .5f * amt, mv = amt;
    switch (f) {
        case GRAINS: case BACK: { const int n = (int)(11 - a * 7.99f); const float g = w * .02f, bw = (w - g * (n - 1)) / n, bh = h * (.3f + .25f * a); for (int i = 0; i < n; i++) { const float o = (hash01(i * 11 + 5) * 2 - 1) * b, y = h / 2 - bh / 2 + (o * .9f + wob(i, t) * mv * (.12f + .25f * b)) * (h - bh) * .5f, x = i * (bw + g); p.rect(x, y, bw, bh, 4, live * (.6f + .4f * hash01(i + 9))); if (f == BACK && bw > 9) { const float s = bw * .22f < 9 ? bw * .22f : 9, cx = x + bw / 2, cy = y + bh / 2; p.put(5, 1, 3, cx - s, cy, cx + s * .7f, cy - s, cx + s * .7f, cy + s); } } break; }
        case REPEAT: { const int n[] = { 2, 3, 4, 6, 8, 12 }; const int k = n[stepOf(a, 6)]; const float g = w * .025f, bw = (w - g * (k - 1)) / k; const int on = mv > .02f ? (int)(t * k) % k : -1; for (int i = 0; i < k; i++) { const float bh = h * .5f, y = (h - bh) * (.5f - .5f * b) + (h - bh) * b * i / (k - 1); p.rect(i * (bw + g), y, bw, bh, 4, i == on ? 1 : live * .6f); } break; }
        case FREEZE: { const float cx = w / 2, cy = h / 2, r = (h < w ? h : w) * (.3f + .14f * amt); for (int i = 0; i < 6; i++) { const float u = i / 6.f + t * .01f * (1 - amt), c = sinTurn(u + .25f), s = sinTurn(u); p.put(4, live, 4, 2, cx, cy, cx + c * r, cy + s * r); for (int k = 1; k < 3; k++) { const float q = r * (.35f + .28f * k), m = r * .2f; for (int z = -1; z < 2; z += 2) { const float c2 = sinTurn(u + .125f * z + .25f), s2 = sinTurn(u + .125f * z); p.put(4, live, 3, 2, cx + c * q, cy + s * q, cx + c * q + c2 * m, cy + s * q + s2 * m); } } } const int n = (int)(b * 22); for (int i = 0; i < n; i++) p.dot(w * hash01(i * 3 + 2), h * hash01(i * 5 + 4), 2 + 2 * hash01(i), live * (.5f + .5f * sinTurn(hash01(i) + t * .3f))); for (int i = 0; i < 7; i++) p.rect(w * (.06f + i * .0f) + i * w * .135f, h - 5, w * .1f, 5, 2, a * 7 >= i ? live : .18f); break; }
        case PITCH: { const int n = 9; for (int i = 0; i < n; i++) p.put(4, .28f, 3, 2, w * .2f, h * (.08f + .84f * i / (n - 1)), w * .8f, h * (.08f + .84f * i / (n - 1))); const float y = h * (.92f - .84f * b); const int c = stepOf(a, 6); static const int8_t D[6][3] = { { 0, 0, 0 }, { 12, -12, 0 }, { 7, -12, 0 }, { 3, 7, 0 }, { 4, 7, 0 }, { 5, 10, 0 } }; const float bob = wob(1, t) * mv * 3; for (int i = 0; i < 2; i++) if (c) p.dot(w * (.5f + (i ? .15f : -.15f)), clampF(y - D[c][i] * h * .84f / 48 * 1.6f, 6, h - 6) + bob, h * .075f, live * .7f); p.dot(w / 2, y + bob, h * .11f, live); break; }
        case TUBE: case TAPE: case CLIP: case FOLD: case FUZZ: case SCREAM: { const int n = 2 + (int)(a * 4.99f); const float cw = w / n; for (int i = 0; i < n; i++) { const float k = (.35f + .6f * b) * (.82f + .18f * hash01(i * 3 + f)), fl = 1 + .1f * mv * wob(i, t * 5), H = h * k * fl, hw = (cw * .46f < H * .42f ? cw * .46f : H * .42f), cx = cw * (i + .5f), y = h - 2, sw = wob(i + 20, t * 3) * mv * hw * .35f; static const float U[][2] = { { -.55f, 0 }, { -1, .18f }, { -.92f, .42f }, { -.5f, .68f }, { -.42f, .5f }, { -.12f, .72f }, { .12f, 1 }, { .3f, .74f }, { .62f, .52f }, { .68f, .66f }, { 1, .36f }, { .9f, .14f }, { .5f, 0 } }; if (p.n + 30 < p.cap) { p.put(5, live * (.65f + .35f * hash01(i + 4)), 13); for (auto& q : U) p.put(cx + q[0] * hw + sw * q[1] * q[1], y - q[1] * H); } } break; }
        case CRUSH: { const int n = 3 + (int)((1 - a) * 8.99f); const float s = (w < h * 1.8f ? w : h * 1.8f) / n, rows = h / s; const float x0 = (w - n * s) / 2; for (int i = 0; i < n; i++) for (int j = 0; j < (int)(rows + .01f); j++) { const float r = hash01(i * 17 + j * 31 + (int)(t * 6 * mv)); if (r > .25f + b * .5f) p.rect(x0 + i * s + 1, h - (j + 1) * s + 1, s - 2, s - 2, 1, live * (.45f + .55f * r)); } break; }
        case METAL: { const float cx = w / 2, cy = h / 2; const int n = 1 + (int)(b * 4.99f); const float mxr = (w * .46f / 1.5f < h * .44f ? w * .46f / 1.5f : h * .44f), r = mxr / 3.3f; p.dot(cx, cy, r * .55f, live); for (int i = 0; i < n; i++) { const float q = r * (1 + i * .55f) * (1 + .05f * mv * sinTurn(t * (1 + a * 6) + i * .2f)) * (1 - a * .25f); if (p.n + 66 < p.cap) { const int S = 28; p.put(4, live * (1 - i * .17f), 3, (float)S + 1); for (int k = 0; k <= S; k++) p.put(cx + q * 1.5f * sinTurn(k / (float)S + .25f), cy + q * sinTurn(k / (float)S)); } } break; }
        case ECHO: { const int s = stepOf(a, 8); const float g = w * (.085f + s * .03f), bw = w * .07f; const int n = (int)(w / g) + 1; float v = 1; const int on = mv > .02f ? (int)(t * 4) % n : -1; for (int i = 0; i < n && v > .04f; i++) { if (i * g + bw > w) break; p.rect(i * g, h - h * .94f * v, bw, h * .94f * v, 4, i == on ? 1 : live * (.35f + .65f * v)); v *= .3f + .62f * b; } break; }
        case SPACE: { const float R = (w * .48f < h * .9f ? w * .48f : h * .9f) * (.3f + .7f * a); const int n = 2 + (int)(a * 3.99f); for (int i = 0; i < n; i++) { const float q = R * (i + 1) / n * (1 + .03f * mv * sinTurn(t * .5f - i * .15f)); if (p.n + 46 < p.cap) { p.put(4, live * (.25f + .75f * b) * (1 - .6f * i / n), 5, 19); for (int k = 0; k <= 18; k++) p.put(w / 2 + q * sinTurn(k / 36.f - .25f), h - 5 - q * sinTurn(k / 36.f)); } } p.dot(w / 2, h - 6, 5, live); break; }
        case FILTER: case THIN: { const float X = w * (.12f + .76f * a), top = h * .36f, pk = h * (.34f - .3f * b), bt = h * .97f; const float s = f == FILTER ? 1.f : -1.f, e = f == FILTER ? 0 : w; const float P[][2] = { { e, top }, { X - s * 30, top }, { X - s * 16, top - (top - pk) * .25f }, { X - s * 6, pk }, { X + s * 4, pk }, { X + s * 12, top + (bt - top) * .25f }, { X + s * 24, top + (bt - top) * .68f }, { X + s * 40, bt } }; p.put(5, live * .35f, 9); for (auto& q : P) p.put(clampF(q[0], 0, w), q[1]); p.put(e, bt); p.put(4, live, 4, 8); for (auto& q : P) p.put(clampF(q[0], 0, w), q[1]); break; }
        case WIDE: { const float c = w / 2, d = w * (.06f + .36f * a) * (1 + .03f * mv * sinTurn(t * .5f)); const float hh = h * .6f, y = (h - hh) / 2; p.rect(c - 4, y + hh * .15f, 8, hh * .7f, 4, live * .5f); for (int s = -1; s < 2; s += 2) { p.rect(c + s * d - 6, y, 12, hh, 5, live); const int n = (int)(b * 6.99f); for (int i = 0; i < n; i++) p.dot(c + s * d * (.3f + .6f * hash01(i * 3 + s + 2)), y + hh * hash01(i * 7 + s + 2), 3, live * (.5f + .5f * wob(i + s * 9 + 9, t))); } break; }
    }
    return p.n;
}
} // namespace cor
