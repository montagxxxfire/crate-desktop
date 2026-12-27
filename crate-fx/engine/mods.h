// Crate's modulators: an LFO you draw, a Performer, random steps, an envelope, a level follower and a drift.
// The curves and the arithmetic are the ones in web/kernel.js, which come from Crate.
#pragma once
#include "mod_data.h"
enum { M_LFO, M_STEP, M_RND, M_ENV, M_FOLLOW, M_DRIFT, NMTYPE };
inline const char* modTypeName(int t) { static const char* n[] = { "LFO", "Performer", "Random", "Envelope", "Follow the level", "Drift" }; return n[t]; }
inline const char* modTypeTip(int t) { static const char* n[] = { "A curve you draw", "16 steps, each with its own curve", "A new value every step", "Rise and fall, retriggered", "Loud parts push, quiet parts relax", "Slow, never the same twice" }; return n[t]; }
constexpr int MAXPT = 48, NMODS = 8, NTG = 8;
struct Cell { uint8_t s, f; float a; };
struct Target { int16_t p; float amt; }; // p: a setting, or -1 - k for macro k
struct Mod {
    uint8_t ty, on, free, div, sh, dir, once, uni, inv, gx, gy, snap, ls, le, br; int seed, npt, ntg;
    float rate, rise, del, rt, ph, sm, xf, sw, a, h, d, cv, gn; // the follower uses a and d for its attack and release
    Cell st[2][16]; Pt pt[MAXPT]; Target tg[NTG];
    void init(int t) {
        ty = (uint8_t)t; on = 1; free = 0; div = (uint8_t)(t == M_LFO ? 12 : t == M_STEP ? 3 : t == M_RND ? 6 : 14); sh = dir = once = uni = inv = 0; gx = 8; gy = 4; snap = 1; ls = 0; le = 16; br = 5; seed = 7; npt = ntg = 0;
        rate = 1; rise = del = rt = ph = xf = sw = 0; sm = t == M_FOLLOW ? .25f : t == M_RND ? .1f : 0; a = t == M_FOLLOW ? .01f : .05f; h = 0; d = t == M_FOLLOW ? .15f : .5f; cv = .5f; gn = 1;
        for (int i = 0; i < 16; i++) { const float l[4] = { 1, .5f, .7f, .5f }; st[0][i] = { 5, 0, l[i & 3] }; st[1][i] = { 1, 0, 1 }; } }
    bool oneWay() const { return uni || ty == M_ENV || ty == M_FOLLOW; }
    const Pt* pts(int& n) const { if (npt > 1) { n = npt; return pt; } return shapePts(sh < NSH ? sh : 0, n); }
    int link(int p, float amt) { for (int i = 0; i < ntg; i++) if (tg[i].p == p) { tg[i].amt = amt; return i; } if (ntg >= NTG) return -1; tg[ntg] = { (int16_t)p, amt }; return ntg++; }
    void unlink(int i) { if (i < 0 || i >= ntg) return; for (; i < ntg - 1; i++) tg[i] = tg[i + 1]; ntg--; }
};
inline float expE(float x) { return exp2F(x * 1.4426950f); }
inline float segY(float t, float c) { if (fabsF(c) < 1e-4f) return t; float k = c * 9; return (expE(k * t) - 1) / (expE(k) - 1); }
inline float ptsY(const Pt* P, int n, float f) { int i = 0; while (i < n - 1 && P[i + 1].x <= f) i++; if (i + 1 >= n) return P[i].y; const Pt &a = P[i], &b = P[i + 1]; float w = b.x - a.x; return w < 1e-6f ? b.y : a.y + (b.y - a.y) * segY((f - a.x) / w, a.c); }
inline float cellY(const Cell& q, float f) { int n; const Pt* p = stepPts(q.s < NPSH ? q.s : 0, n); return ptsY(p, n, q.f ? 1 - f : f) * q.a; }
inline float h01(int s, int i) { uint32_t x = (uint32_t)s * 374761393u + (uint32_t)i * 668265263u; x *= 1274126177u; x ^= x >> 13; x = (x * 1103515245u) ^ (x >> 16); return x / 4294967296.f; }
inline double fmodD(double a, double b) { return a - floorD(a / b) * b; }
inline double modBeats(const Mod& o, double bpm) { double r = o.rate < .02f ? .02f : o.rate; return o.free ? bpm / 60 / r : modDiv(o.div < NMDIV ? o.div : 12); }
// where in its curve or its row a modulator is. "from" is the beat it started on
inline float modPos(const Mod& o, double beat, double from, double bpm) {
    double b = o.once || o.rt > 0 ? beat - (o.rt > 0 ? 0 : from) : beat; if (o.rt > 0) b = fmodD(b, o.rt); double per = modBeats(o, bpm), p = b / per;
    if (o.ty == M_LFO) { p += o.ph; if (o.once) { if (p > 1 - 1e-7) p = 1 - 1e-7; if (p < 0) p = 0; } double i = floorD(p); float f = (float)(p - i); if (o.dir == 1 || (o.dir == 2 && fmodD(i, 2) >= 1)) f = 1 - f; return f; }
    if (o.ty == M_STEP) { int a = o.ls > 15 ? 15 : o.ls, n = o.le - a < 1 ? 1 : o.le - a; p += o.ph * n; double i = floorD(p), f = p - i; if (o.sw > 0) { double P = floorD(p / 2), q = p - 2 * P, c = 1 + o.sw * .6; if (q < c) { i = 2 * P; f = q / c; } else { i = 2 * P + 1; f = (q - c) / (2 - c); } } return (float)(a + fmodD(i, n) + f); }
    return (float)(p - floorD(p)); }
// its raw level, 0..1
inline float modRaw(const Mod& o, double beat, double from, double bpm, float level) {
    switch (o.ty) {
    case M_LFO: { float f = modPos(o, beat, from, bpm); if (o.npt < 2 && o.sh == 0) return .5f - .5f * sinTurn(f + .25f); int n; const Pt* p = o.pts(n); return ptsY(p, n, f < 1 - 1e-6f ? f : 1 - 1e-6f); }
    case M_STEP: { float q = modPos(o, beat, from, bpm); int k = (int)q; if (k > 15) k = 15; float f = q - k, va = cellY(o.st[0][k], f); return o.xf > 0 ? lerp(va, cellY(o.st[1][k], f), o.xf) : va; }
    case M_RND: return h01(o.seed, (int)floorD(beat / modBeats(o, bpm)));
    case M_DRIFT: { double p = beat / modBeats(o, bpm), i = floorD(p); float f = (float)(p - i); return lerp(h01(o.seed, (int)i), h01(o.seed, (int)i + 1), .5f - .5f * sinTurn(f * .5f + .25f)); }
    case M_ENV: { double per = modBeats(o, bpm); float t = (float)(fmodD(beat / per, 1) * per * 60 / bpm); if (t < o.a) return t / o.a; if (t < o.a + o.h) return 1; float y = 1 - (t - o.a - o.h) / (o.d > .01f ? o.d : .01f); return y <= 0 ? 0 : exp2F(log2F(y) * (1 + 3 * o.cv)); }
    default: { float v = level * o.gn; return v > 1 ? 1 : v; } } }
inline float modOut(const Mod& o, float v) { if (o.inv) v = 1 - v; return o.oneWay() ? v : v * 2 - 1; }
inline float modFade(const Mod& o, double beat, double from, double bpm) { if (o.del <= 0 && o.rise <= 0) return 1; double b = o.rt > 0 ? fmodD(beat, o.rt) : beat - from; float t = (float)(b * 60 / bpm) - o.del; return t < 0 ? 0 : o.rise > 0 && t < o.rise ? t / o.rise : 1; }
