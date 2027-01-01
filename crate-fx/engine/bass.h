// Crate FX engine (was Crate Dubplate, and Crate Bass before that). One header, no dependencies, no allocation.
// Used unchanged by the VST3/AU plugin and by the browser version (WebAssembly).
#pragma once
#include <stdint.h>

namespace rp {

// ---------- maths (own versions, so every build sounds the same) ----------
constexpr float PI = 3.14159265f;
inline float fabsF(float x) { return __builtin_fabsf(x); }
inline float floorF(float x) { return __builtin_floorf(x); }
inline double floorD(double x) { return __builtin_floor(x); }
inline float clampF(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float sinTurn(float t) { // sine of t turns
    t -= floorF(t + 0.5f);
    if (t > 0.25f) t = 0.5f - t; else if (t < -0.25f) t = -0.5f - t;
    float z = t * 2 * PI, q = z * z;
    return z * (1 + q * (-1 / 6.f + q * (1 / 120.f + q * (-1 / 5040.f + q / 362880.f))));
}
inline float exp2F(float x) {
    x = clampF(x, -60, 60);
    float i = floorF(x), f = x - i;
    float p = 1 + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * (0.0096181f + f * 0.0013398f))));
    union { uint32_t u; float f; } c; c.u = (uint32_t)((int)i + 127) << 23;
    return p * c.f;
}
inline float log2F(float x) {
    if (x < 1e-12f) return -40;
    union { float f; uint32_t u; } c; c.f = x;
    float e = (float)((int)(c.u >> 23) - 127);
    c.u = (c.u & 0x7fffff) | 0x3f800000;
    float t = (c.f - 1.4142136f) / (c.f + 1.4142136f), q = t * t; // atanh series
    return e + 0.5f + 2.8853901f * t * (1 + q * (1 / 3.f + q * (0.2f + q / 7.f)));
}
inline float db2g(float db) { return exp2F(db / 6.0206f); }
inline float g2db(float g) { return 6.0206f * log2F(g); }
inline float tanhF(float x) { x = clampF(x, -3, 3); return x * (27 + x * x) / (27 + 9 * x * x); }
inline float poleMs(float ms, float sr) { return 1 - exp2F(-1.4427f / (ms * 0.001f * sr)); }
struct Rng { uint32_t s = 1; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s & 0xffffff) / 16777216.f; } };
inline float hash01(int n) { uint32_t h = (uint32_t)n * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return (h & 0xffffff) / 16777216.f; }

// ---------- parameters ----------
enum { SAMPLER, DRIVE, NOTCH, COMB, FILTER, SHIFT, SQUASH, PUNCH, SPACE, WIDTH, PHASE, GATE, GLITCH, ECHO, FILTER2, PITCH,
    // Crate's other effects. These came later, so their settings are numbered after everything older.
    EQ, PEQ, COMP, LIMIT, NGATE, CHORUS, FLANGER, PHASER, TREM, VINYL, STUTTER, REVERSE, SWEEP, AUTOF, TALK, UTIL, CONV, NMOD };
constexpr int NOLD = 16;
enum { G_RATE = NOLD * 4, G_SHAPE, G_SUB, G_BLEND, G_PITCH, G_OUT, G_START, G_LEN, G_LOCUT, G_HICUT, G_SUBLEV, G_SUBSAT, G_SUBOCT, P_NEW };
constexpr int NEWN[NMOD - NOLD] = { 4, 13, 6, 4, 5, 4, 6, 7, 5, 4, 4, 2, 8, 9, 7, 3, 7 };   // how many settings each newer effect has
constexpr int modCount(int m) { return m < NOLD ? 4 : NEWN[m - NOLD]; }
constexpr int modBase(int m) { if (m < NOLD) return m * 4; int b = P_NEW; for (int i = NOLD; i < m; i++) b += NEWN[i - NOLD]; return b; }
constexpr int NPARAM = modBase(NMOD - 1) + modCount(NMOD - 1);
// which effect a setting belongs to: NMOD = global, NMOD + 1 = the sub
inline int modOf(int p) { if (p < NOLD * 4) return p / 4; if (p < G_SUBLEV) return NMOD; if (p < P_NEW) return NMOD + 1; int m = NOLD; while (p >= modBase(m) + modCount(m)) m++; return m; }
constexpr int NMACRO = 8, NSTEP = 16, MAXMAP = 128;
constexpr const char* MODKEY = "SDNCFBOPRWATLEVI"; // patch-text letter per module; G = global, U = sub
constexpr const char* NEWKEY = "EQCLGHFPTVSRNWYUB"; // the newer ones are a $ and a letter
inline const char* moduleName(int m) {
    static const char* n[] = { "Sampler", "Drive", "Notch", "Comb", "Filter", "Shift", "Squash", "Punch", "Space", "Width", "Phase", "Gate", "Glitch", "Echo", "Filter 2", "Pitch",
        "EQ", "Pro EQ", "Compressor", "Limiter", "Noise gate", "Chorus", "Flanger", "Phaser", "Tremolo", "Vinyl", "Stutter", "Reverse", "Notch sweep", "Auto filter", "Talker", "Utility", "Convolution", "Global" };
    return n[m];
}
// Crate's effect groups: Tone, Space, Movement, Dirt, Glitch, Pitch, Dynamics
inline int moduleGroup(int m) { static const uint8_t g[] = { 3, 3, 2, 2, 0, 5, 0, 0, 1, 2, 3, 4, 4, 1, 0, 5, 0, 0, 6, 6, 6, 2, 2, 2, 2, 3, 4, 4, 2, 2, 2, 0, 1 }; return g[m]; }
struct PInfo { const char* name; float def; };
inline const PInfo& pinfo(int p) {
    static const PInfo t[NPARAM] = {
        {"Rate", .81f}, {"Bits", .67f}, {"Alias", .5f}, {"Mix", 1},
        {"Drive", .35f}, {"Shape", 0}, {"Tone", .75f}, {"Mix", 1},
        {"Centre", .5f}, {"Sweep", .4f}, {"Reso", .4f}, {"Mix", 1},
        {"Tune", .35f}, {"Feedback", .5f}, {"Sweep", .2f}, {"Mix", .4f},
        {"Cutoff", .8f}, {"Reso", .25f}, {"Type", 0}, {"Sweep", .5f},
        {"Shift", .5f}, {"Feedback", 0}, {"Spread", 0}, {"Mix", .5f},
        {"Amount", .4f}, {"Time", .35f}, {"Body", .5f}, {"Air", .5f},
        {"Attack", .5f}, {"Sustain", .5f}, {"Boom", 0}, {"Clip", 0},
        {"Size", .35f}, {"Decay", .3f}, {"Gate", .3f}, {"Mix", .2f},
        {"Detune", .2f}, {"Width", .5f}, {"Mono", .4f}, {"Trim", .5f},
        {"Amount", .5f}, {"Source", 0}, {"Freq", .5f}, {"Mix", .8f},
        {"Pattern", .2f}, {"Depth", .8f}, {"Soft", .3f}, {"Pan", 0},
        {"Repeat", 0}, {"Stop", 0}, {"Scatter", 0}, {"Mix", 1},
        {"Time", .5f}, {"Feedback", .42f}, {"Tone", .7f}, {"Mix", .3f},
        {"Cutoff", .8f}, {"Reso", .25f}, {"Type", 0}, {"Sweep", .5f},
        {"Voice 1", .25f}, {"Voice 2", .5f}, {"Detune", .2f}, {"Mix", .5f},
        {"LFO rate", .5f}, {"LFO shape", 0}, {"Sub lock", 0}, {"Blend", 1},
        {"Pitch", .5f}, {"Output", .6667f}, {"Start", 0}, {"Length", 1}, {"Low cut", 0}, {"High cut", 1},
        {"Sub level", .6667f}, {"Warmth", 0}, {"Sub octave", 0},
        {"Low", .5f}, {"Mid", .5f}, {"High", .5f}, {"Mid freq", .5f},
        {"Low cut", 0}, {"Low freq", .25f}, {"Low", .5f}, {"Freq 1", .4f}, {"Gain 1", .5f}, {"Width 1", .4f}, {"Freq 2", .68f}, {"Gain 2", .5f}, {"Width 2", .4f}, {"High freq", .85f}, {"High", .5f}, {"High cut", 1}, {"Output", .5f},
        {"Threshold", .6f}, {"Ratio", .35f}, {"Attack", .3f}, {"Release", .35f}, {"Make-up", .2f}, {"Mix", 1},
        {"Push", .2f}, {"Ceiling", .95f}, {"Release", .35f}, {"Soft clip", 0},
        {"Threshold", .45f}, {"Reduction", 1}, {"Opens in", .1f}, {"Holds", .15f}, {"Closes in", .2f},
        {"Rate", .79f}, {"Depth", .5f}, {"Width", 1}, {"Mix", .5f},
        {"Rate", .12f}, {"Depth", .7f}, {"Feedback", .6f}, {"Centre", .3f}, {"Stereo", .3f}, {"Mix", .5f},
        {"Rate", .16f}, {"Depth", .7f}, {"Centre", .5f}, {"Feedback", .4f}, {"Stages", .4f}, {"Stereo", .3f}, {"Mix", .7f},
        {"Rate", .4f}, {"Depth", .6f}, {"Shape", 0}, {"Pan", 0}, {"Smooth", .2f},
        {"Crackle", .4f}, {"Wow", .35f}, {"Age", .4f}, {"Mix", 1},
        {"Slice", .4f}, {"How often", .35f}, {"Climb", 0}, {"Mix", 1},
        {"Slice", .4f}, {"Mix", 1},
        {"Rate", .16f}, {"Depth", .6f}, {"Centre", .5f}, {"Reso", .4f}, {"Notches", .6f}, {"Shape", 0}, {"Stereo", .2f}, {"Mix", 1},
        {"Rate", .33f}, {"Depth", .7f}, {"Cutoff", .4f}, {"Reso", .4f}, {"Type", 0}, {"Shape", 0}, {"Drive", .2f}, {"Follow", .5f}, {"Mix", 1},
        {"Rate", .26f}, {"From", .1f}, {"To", .5f}, {"Sharp", .5f}, {"Shape", 0}, {"Lift", .5f}, {"Mix", .8f},
        {"Gain", .5f}, {"Pan", .5f}, {"Width", .5f},
        {"Sound of", 9 / 255.f}, {"Length", .5f}, {"Pre-delay", 0}, {"Low cut", .18f}, {"High cut", 1}, {"Backwards", 0}, {"Mix", .35f} };
    return t[p];
}

// ranges
inline float hz(float v, float lo, float octs) { return lo * exp2F(v * octs); }
inline float smpRate(float v) { return hz(v, 1500, 5.1f); }            // 1.5k .. 51k
inline float smpBits(float v) { return 4 + v * 12; }
inline float cutHz(float v) { return hz(v, 30, 9.3f); }                // 30 .. 18.9k
inline float combHz(float v) { return hz(v, 30, 6); }
inline float shiftHz(float v) { float b = v * 2 - 1; return b * b * b * 800; }
inline float subHz(float v) { return v < .02f ? 0 : 40 + v * 200; }
inline float pitchSt(float v) { return floorF((v * 2 - 1) * 24 + .5f); }
inline float outDb(float v) { return v < .001f ? -100 : -24 + v * 36; }
inline float bip(float v) { return v * 2 - 1; }
inline float loCutHz(float v) { return v < .01f ? 0 : 10 * exp2F(v * 9.6439f); }  // 10 Hz .. 8 kHz, as on Crate's master
inline float hiCutHz(float v) { return v > .995f ? 0 : 40 * exp2F(v * 8.9658f); }  // 40 Hz .. 20 kHz
inline float modHz(float v) { return hz(v, 20, 6.644f); }                          // 20 Hz .. 2 kHz
inline float voiceSt(float v) { return floorF((v * 2 - 1) * 24 + .5f); }
inline float repeatBeats(float v) { return v < .04f ? 0 : v < .3f ? 1 : v < .5f ? .5f : v < .7f ? .25f : v < .88f ? .125f : 1 / 12.f; }
constexpr int NPAT = 8;
constexpr int NDIV = 11;
inline float divBeats(float v, int* idx = 0) {
    static const float d[NDIV] = { 8, 4, 3, 2, 1, .75f, .5f, 1 / 3.f, .25f, 1 / 6.f, .125f };
    int i = (int)(clampF(v, 0, .9999f) * NDIV); if (idx) *idx = i; return d[i];
}

// the self-moving effects' own speeds: in time with the song, or free
constexpr int NRATE = 29, NSYNC = 17;
inline float rateOf(float v, int* idx = 0) { static const float t[NRATE] = { 64, 32, 16, 8, 4, 3, 2, 1.5f, 1, .75f, 2 / 3.f, .5f, .375f, 1 / 3.f, .25f, 1 / 6.f, .125f, .05f, .1f, .2f, .35f, .6f, 1, 1.6f, 2.5f, 4, 6, 9, 14 }; int i = (int)(clampF(v, 0, .9999f) * NRATE); if (idx) *idx = i; return t[i]; }
inline float eqHz(float v) { return hz(v, 20, 9.9658f); }                          // 20 Hz .. 20 kHz
inline float db18(float v) { return (v * 2 - 1) * 18; }
inline float compTh(float v) { return -60 + v * 60; }
inline float compRa(float v) { return 1 + v * v * 19; }
inline float msExp(float v, float lo, float hi) { return lo * exp2F(v * log2F(hi / lo)); }
inline int pickN(float v, int n) { int i = (int)(clampF(v, 0, .9999f) * n); return i; }
constexpr int STAGES[4] = { 4, 6, 8, 12 }, NOTCHES[5] = { 1, 2, 3, 4, 6 };
constexpr float SLICES[4] = { .125f, .25f, .5f, 1 }, REVS[4] = { .5f, 1, 2, 4 };

// ---------- tiny text writer ----------
struct Txt {
    char* p; int cap; int n = 0;
    Txt(char* b, int c) : p(b), cap(c) { if (c) b[0] = 0; }
    Txt& ch(char c) { if (n < cap - 1) { p[n++] = c; p[n] = 0; } return *this; }
    Txt& s(const char* t) { while (*t) ch(*t++); return *this; }
    Txt& i(int v) { if (v < 0) { ch('-'); v = -v; } char b[12]; int k = 0; do b[k++] = char('0' + v % 10); while (v /= 10); while (k) ch(b[--k]); return *this; }
    Txt& f(float v, int dp) {
        int m = 1; for (int k = 0; k < dp; k++) m *= 10;
        int q = (int)floorF(fabsF(v) * m + .5f); if (v < 0 && q) ch('-');
        i(q / m); if (dp) { ch('.'); q %= m; for (m /= 10; m; m /= 10) ch(char('0' + q / m % 10)); } return *this;
    }
};
inline void fHz(Txt& t, float h) { if (h >= 1000) t.f(h / 1000, 1).s(" kHz"); else t.f(h, 0).s(" Hz"); }
inline void fPct(Txt& t, float v) { t.f(v * 100, 0).ch('%'); }
inline void fSgn(Txt& t, float v, int dp, const char* u) { if (v > 0.0001f) t.ch('+'); t.f(v, dp).s(u); }
inline const char* irName(int i); inline int irIndex(float v); inline float irSeconds(int i); inline int irKind(int i);     // the convolution's sounds live in ir.h
inline void formatParam(int p, float v, char* out, int cap) {
    Txt t(out, cap);
    static const char* div[NDIV] = { "2 bars", "1 bar", "3/4", "1/2", "1/4", "1/8 dot", "1/8", "1/8 trip", "1/16", "1/16 trip", "1/32" };
    static const char* shp[] = { "Sine", "Ramp down", "Ramp up", "Square", "Random" };
    static const char* drv[] = { "Tube", "Clip", "Fold", "Sine" };
    switch (p) {
    case 0: fHz(t, smpRate(v)); break;
    case 1: t.f(smpBits(v), 1).s(" bit"); break;
    case 4: t.f(v * 42, 0).s(" dB"); break;
    case 5: t.s(drv[(int)(v * 3 + .5f)]); break;
    case 8: case 16: fHz(t, cutHz(v)); break;
    case 12: fHz(t, combHz(v)); break;
    case 18: t.s(v < .2f ? "Low pass" : v < .4f ? "LP to BP" : v < .6f ? "Band pass" : v < .8f ? "BP to HP" : "High pass"); break;
    case 19: case 28: case 29: fSgn(t, bip(v) * 100, 0, "%"); break;
    case 20: { float h = shiftHz(v); fSgn(t, h, fabsF(h) < 10 ? 1 : 0, " Hz"); break; }
    case 26: case 27: case 39: fSgn(t, bip(v) * 12, 1, " dB"); break;
    case 31: t.f(v * 18, 1).s(" dB"); break;
    case 37: t.f(v * 200, 0).ch('%'); break;
    case 38: fHz(t, 20 + v * 380); break;
    case 40: fPct(t, v); break;
    case 41: { static const char* a[] = { "Itself", "Sine", "Saw", "Square", "Ring" }; t.s(a[(int)(clampF(v, 0, .999f) * 5)]); break; }
    case 42: fHz(t, modHz(v)); break;
    case 44: { static const char* a[] = { "1/4", "1/8", "1/16", "1/32", "Gallop", "3-3-2", "Pump", "Broken" }; t.s(a[(int)(clampF(v, 0, .999f) * NPAT)]); break; }
    case 48: { float b = repeatBeats(v); t.s(b == 0 ? "Off" : b == 1 ? "1/4" : b == .5f ? "1/8" : b == .25f ? "1/16" : b == .125f ? "1/32" : "1/48"); break; }
    case 52: { int i; divBeats(v, &i); t.s(div[i]); break; }
    case 56: fHz(t, cutHz(v)); break;
    case 58: t.s(v < .2f ? "Low pass" : v < .4f ? "LP to BP" : v < .6f ? "Band pass" : v < .8f ? "BP to HP" : "High pass"); break;
    case 59: fSgn(t, bip(v) * 100, 0, "%"); break;
    case 60: fSgn(t, voiceSt(v), 0, " st"); break;
    case 61: if (voiceSt(v) == 0) t.s("Off"); else fSgn(t, voiceSt(v), 0, " st"); break;
    case 62: t.f(v * 50, 0).s(" ct"); break;
    case G_LOCUT: if (loCutHz(v) == 0) t.s("Off"); else fHz(t, loCutHz(v)); break;
    case G_HICUT: if (hiCutHz(v) == 0) t.s("Off"); else fHz(t, hiCutHz(v)); break;
    case G_RATE: { int i; divBeats(v, &i); t.s(div[i]); break; }
    case G_SHAPE: t.s(shp[(int)(clampF(v, 0, .999f) * 5)]); break;
    case G_SUB: if (subHz(v) == 0) t.s("Off"); else fHz(t, subHz(v)); break;
    case G_PITCH: fSgn(t, pitchSt(v), 0, " st"); break;
    case G_SUBLEV: case G_OUT: if (v < .001f) t.s("Off"); else fSgn(t, outDb(v), 1, " dB"); break;
    default: { static const char* rt[NRATE] = { "16 bars", "8 bars", "4 bars", "2 bars", "1 bar", "3/4", "1/2", "1/4 dot", "1/4", "1/8 dot", "1/4 trip", "1/8", "1/16 dot", "1/8 trip", "1/16", "1/16 trip", "1/32", "0.05 Hz", "0.1 Hz", "0.2 Hz", "0.35 Hz", "0.6 Hz", "1 Hz", "1.6 Hz", "2.5 Hz", "4 Hz", "6 Hz", "9 Hz", "14 Hz" };
        static const char* vw[] = { "Ah", "Eh", "Ee", "Oh", "Oo", "Er" };
        int m = p < P_NEW ? -1 : modOf(p), q = m < 0 ? 0 : p - modBase(m); auto rate = [&] { int i; rateOf(v, &i); t.s(rt[i]); };
        switch (m) {
        case EQ: if (q == 3) fHz(t, 200 * exp2F(v * 5)); else fSgn(t, bip(v) * 15, 1, " dB"); return;
        case PEQ: if (q == 0 && v < .01f) t.s("Off"); else if (q == 11 && v > .995f) t.s("Off"); else if (q == 0 || q == 1 || q == 3 || q == 6 || q == 9 || q == 11) fHz(t, eqHz(v)); else if (q == 5 || q == 8) t.f(.3f * exp2F(v * 5), 1); else fSgn(t, db18(v), 1, " dB"); return;
        case COMP: if (q == 0) t.f(compTh(v), 0).s(" dB"); else if (q == 1) t.f(compRa(v), 1).s(":1"); else if (q == 2) t.f(msExp(v, .1f, 100), 1).s(" ms"); else if (q == 3) t.f(msExp(v, 10, 1500), 0).s(" ms"); else if (q == 4) fSgn(t, v * 24, 1, " dB"); else fPct(t, v); return;
        case LIMIT: if (q == 0) fSgn(t, v * 24, 1, " dB"); else if (q == 1) t.f(-12 + v * 12, 1).s(" dB"); else if (q == 2) t.f(msExp(v, 5, 800), 0).s(" ms"); else fPct(t, v); return;
        case NGATE: if (q == 0) t.f(compTh(v), 0).s(" dB"); else if (q == 2) t.f(msExp(v, .1f, 30), 1).s(" ms"); else if (q == 3) t.f(v * 300, 0).s(" ms"); else if (q == 4) t.f(msExp(v, 5, 600), 0).s(" ms"); else fPct(t, v); return;
        case CHORUS: case FLANGER: if (q == 0) rate(); else fPct(t, v); return;
        case PHASER: if (q == 0) rate(); else if (q == 2) fHz(t, hz(v, 100, 6)); else if (q == 4) t.i(STAGES[pickN(v, 4)]); else fPct(t, v); return;
        case TREM: if (q == 0) rate(); else if (q == 2) t.s(shp[pickN(v, 5)]); else fPct(t, v); return;
        case STUTTER: if (q == 0) { static const char* a[] = { "1/32", "1/16", "1/8", "1/4" }; t.s(a[pickN(v, 4)]); } else fPct(t, v); return;
        case REVERSE: if (q == 0) { static const char* a[] = { "1/8", "1/4", "1/2", "1 bar" }; t.s(a[pickN(v, 4)]); } else fPct(t, v); return;
        case SWEEP: if (q == 0) rate(); else if (q == 2) fHz(t, cutHz(v)); else if (q == 4) t.i(NOTCHES[pickN(v, 5)]); else if (q == 5) t.s(shp[pickN(v, 5)]); else fPct(t, v); return;
        case AUTOF: if (q == 0) rate(); else if (q == 2) fHz(t, cutHz(v)); else if (q == 4) { static const char* a[] = { "Low pass", "Band pass", "High pass" }; t.s(a[pickN(v, 3)]); } else if (q == 5) t.s(shp[pickN(v, 5)]); else if (q == 7) fSgn(t, bip(v) * 100, 0, "%"); else fPct(t, v); return;
        case TALK: if (q == 0) rate(); else if (q == 1 || q == 2) t.s(vw[pickN(v, 6)]); else if (q == 4) t.s(shp[pickN(v, 5)]); else if (q == 5) fSgn(t, bip(v) * 12, 0, " st"); else fPct(t, v); return;
        case UTIL: if (q == 0) fSgn(t, bip(v) * 24, 1, " dB"); else if (q == 1) { int k = (int)floorF(fabsF(bip(v)) * 100 + .5f); if (!k) t.s("Centre"); else t.s(bip(v) < 0 ? "L " : "R ").i(k); } else t.f(v * 200, 0).ch('%'); return;
        case CONV: if (q == 0) t.s(irName(irIndex(v))); else if (q == 1) t.f(exp2F((v * 2 - 1) * 1.6f) * 100, 0).ch('%'); else if (q == 2) t.f(v * v * 250, 0).s(" ms"); else if (q == 3) { if (v < .01f) t.s("Off"); else fHz(t, eqHz(v)); } else if (q == 4) { if (v > .995f) t.s("Off"); else fHz(t, eqHz(v)); } else if (q == 5) t.s(v > .5f ? "On" : "Off"); else fPct(t, v); return;
        default: fPct(t, v); } }
    }
}

// ---------- patch state ----------
struct Map { int macro, param; float depth; };
struct Step { int8_t src, rev, mute, reps; };
#include "mods.h"
inline bool canMove(int p) { return p != G_OUT && p != G_PITCH && p != G_START && p != G_LEN && p != G_RATE && p != G_SHAPE && p != modBase(CONV) && p != modBase(CONV) + 1 && p != modBase(CONV) + 5; } // those belong to the player, not the rack
struct State {
    char name[32];
    float base[NPARAM];
    uint8_t on[NMOD];
    uint8_t order[NMOD];
    float macro[NMACRO];
    uint8_t mom[NMACRO];      // springs back to zero when released
    char macroName[NMACRO][16];
    Map maps[MAXMAP]; int nMaps;
    Step steps[NSTEP];
    Mod mods[NMODS]; int nMods;

    void init() {
        Txt(name, 32).s("Init");
        for (int p = 0; p < NPARAM; p++) base[p] = pinfo(p).def;
        for (int m = 0; m < NMOD; m++) { on[m] = 0; order[m] = (uint8_t)m; }
        for (int k = 0; k < NMACRO; k++) { macro[k] = 0; mom[k] = 0; Txt(macroName[k], 16).s("Macro ").i(k + 1); }
        nMaps = 0; nMods = 0; resetSteps();
    }
    void resetSteps() { for (int i = 0; i < NSTEP; i++) steps[i] = { (int8_t)i, 0, 0, 1 }; }
    int addMod(int ty) { if (nMods >= NMODS) return -1; mods[nMods].init(ty); mods[nMods].seed = 1 + nMods * 13 % 97; return nMods++; }
    void cutMod(int i) { if (i < 0 || i >= nMods) return; for (; i < nMods - 1; i++) mods[i] = mods[i + 1]; nMods--; }
    bool link(int i, int p, float amt) { return i >= 0 && i < nMods && (p < 0 ? p >= -NMACRO : p < NPARAM && canMove(p)) && mods[i].link(p, amt) >= 0; }
    void setMap(int k, int p, float d) {
        if (k < 0 || k >= NMACRO || p < 0 || p >= NPARAM) return;
        d = clampF(d, -1, 1);
        for (int i = 0; i < nMaps; i++) if (maps[i].macro == k && maps[i].param == p) {
            if (fabsF(d) < .005f) { for (int j = i; j < nMaps - 1; j++) maps[j] = maps[j + 1]; nMaps--; } else maps[i].depth = d;
            return;
        }
        if (nMaps < MAXMAP && fabsF(d) >= .005f) maps[nMaps++] = { k, p, d };
    }
    float getMap(int k, int p) const { for (int i = 0; i < nMaps; i++) if (maps[i].macro == k && maps[i].param == p) return maps[i].depth; return 0; }
    void effective(float* out) const {
        for (int p = 0; p < NPARAM; p++) out[p] = base[p];
        for (int i = 0; i < nMaps; i++) out[maps[i].param] += maps[i].depth * macro[maps[i].macro];
        for (int p = 0; p < NPARAM; p++) out[p] = clampF(out[p], 0, 1);
    }
    // Shuffle the 16 steps. Swaps stay on like-for-like beats, so the groove survives.
    void flip(float amt, uint32_t seed) {
        Rng r; r.s = seed | 1; for (int i = 0; i < 8; i++) r.next();
        resetSteps();
        for (int i = 0; i < NSTEP; i++) {
            float w = (i % 4 == 0) ? .45f : 1; // downbeats move less
            if (r.next() < amt * w) steps[i].src = (int8_t)((i % 4 + 4 * (int)(r.next() * 4)) % 16);
            if (r.next() < amt * .16f) steps[i].rev = 1;
            if (i % 4 >= 2 && r.next() < amt * .3f) steps[i].reps = (int8_t)(2 + (int)(r.next() * 3));
        }
    }
};

// ---------- patch text: the preset format, readable and shareable ----------
// n Name ; o SDnF... (lower case = off) ; v D0=.5 G2=.3 ; m Growl=.4 F0+.5 D0-.3 (m !Name springs back) ; x 0 1 2r 3*2 -
// reads one effect letter ("D", or "$P" for the newer ones) and moves past it; capital = on
inline int readKey(const char*& s, bool* on = 0) {
    bool nw = *s == '$'; if (nw) s++; char c = *s; if (!c || c == ';' || c == '\n') return -1; s++; if (on) *on = c < 'a'; if (c >= 'a' && c <= 'z') c -= 32;
    const char* K = nw ? NEWKEY : MODKEY; for (int i = 0; K[i]; i++) if (K[i] == c) return nw ? NOLD + i : i;
    return nw ? -1 : c == 'G' ? NMOD : c == 'U' ? NMOD + 1 : -1; }
inline Txt& writeKey(Txt& t, int m, bool on = true) { char c = m >= NMOD ? (m == NMOD ? 'G' : 'U') : m < NOLD ? MODKEY[m] : NEWKEY[m - NOLD]; if (m >= NOLD && m < NMOD) t.ch('$'); return t.ch(on ? c : char(c + 32)); }
inline float readF(const char*& s) {
    float sg = 1, v = 0; if (*s == '-') { sg = -1; s++; } else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') v = v * 10 + (float)(*s++ - '0');
    if (*s == '.') { s++; for (float k = .1f; *s >= '0' && *s <= '9'; k *= .1f) v += k * (*s++ - '0'); }
    return sg * v;
}
inline int readParam(const char*& q) { const char* z = q; int m = readKey(z); if (m < 0) return -1; int k = *z >= '0' && *z <= '9' ? *z - '0' : *z >= 'a' && *z <= 'f' ? *z - 'a' + 10 : -1; if (k < 0 || k >= (m == NMOD ? 10 : m > NMOD ? 3 : modCount(m))) return -1; q = z + 1; return (m == NMOD ? (int)G_RATE : m > NMOD ? (int)G_SUBLEV : modBase(m)) + k; }
// l kind, what it moves (D0+.4 a setting, m2-.3 a macro), its settings, points in ( ), the Performer's rows in [ ] and { }
inline void readMod(const char*& s, State& st, int at) {
    Mod& o = st.mods[at]; auto end = [&] { return !*s || *s == ';' || *s == '\n'; }; auto d36 = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 : 0; };
    while (!end()) { if (*s == ' ') { s++; continue; } char c = *s;
        if (c == '$' || (c >= 'A' && c <= 'Z')) { int p = readParam(s); if (p < 0) { while (!end() && *s != ' ') s++; continue; } float v = clampF(readF(s), -1, 1); st.link(at, p, v); }
        else if (c == 'm') { s++; int k = *s >= '0' && *s < '0' + NMACRO ? *s - '0' : -1; if (k >= 0) { s++; st.link(at, -1 - k, clampF(readF(s), -1, 1)); } else while (!end() && *s != ' ') s++; }
        else if (c == '(') { s++; int n = 0; while (!end() && *s != ')') { float v[3] = {}; for (int q = 0; q < 3; q++) { v[q] = readF(s); if (*s == ',') s++; } if (n < MAXPT) { o.pt[n] = { clampF(v[0], n ? o.pt[n - 1].x : 0, 1), clampF(v[1], 0, 1), clampF(v[2], -1, 1) }; n++; } if (*s == '/') s++; else if (*s != ')') break; } while (!end() && *s != ' ') s++; if (n > 1) { o.pt[0].x = 0; o.pt[n - 1].x = 1; o.npt = n; o.sh = NSH; } }
        else if (c == '[' || c == '{') { s++; Cell* R = o.st[c == '{']; for (int q = 0; q < 16 && !end() && *s != ']' && *s != '}'; q++) { int v[4] = {}; for (int z = 0; z < 4 && !end() && *s != ']' && *s != '}'; z++) v[z] = d36(*s++); R[q] = { (uint8_t)(v[0] < NPSH ? v[0] : 0), (uint8_t)(v[3] ? 1 : 0), clampF((v[1] * 36 + v[2]) / 1000.f, 0, 1) }; } while (!end() && *s != ' ') s++; }
        else { s++; float v = readF(s); auto u = [&](float a, float b) { return (uint8_t)(clampF(v, a, b) + .5f); };
            switch (c) { case 'o': o.on = v > .5f; break; case 'f': o.free = 1; o.rate = clampF(v, .02f, 40); break; case 'v': o.div = u(0, NMDIV - 1); break; case 's': o.sh = u(0, NSH - 1); break; case 'r': o.dir = u(0, 2); break; case 'e': o.once = v > .5f; break; case 'i': o.rise = clampF(v, 0, 8); break; case 'w': o.del = clampF(v, 0, 4); break; case 't': o.rt = clampF(v, 0, 64); break; case 'p': o.ph = clampF(v, 0, 1); break;
                case 'u': o.uni = v > .5f; break; case 'n': o.inv = v > .5f; break; case 'k': o.sm = clampF(v, 0, 1); break; case 'z': o.seed = (int)clampF(v, 0, 9999); break; case 'x': o.xf = clampF(v, 0, 1); break; case 'b': o.ls = u(0, 15); break; case 'c': o.le = u(1, 16); break; case 'g': if (o.ty == M_FOLLOW) o.gn = clampF(v, .1f, 4); else o.sw = clampF(v, 0, 1); break; case 'a': o.a = clampF(v, 0, 4); break; case 'h': o.h = clampF(v, 0, 2); break; case 'd': o.d = clampF(v, .005f, 8); break; case 'q': o.cv = clampF(v, 0, 1); break;
                case 'y': o.gx = u(1, 32); break; case 'j': o.gy = u(1, 16); break; case 'l': o.snap = v > .5f; break; default: while (!end() && *s != ' ') s++; } } }
    if (o.le <= o.ls) o.le = (uint8_t)(o.ls + 1); }
inline bool parsePatch(const char* s, State& st) {
    st.init(); int mac = 0; bool any = false;
    auto param = [&](const char*& q) { const char* z = q; int m = readKey(z); if (m < 0) return -1; int k = *z >= '0' && *z <= '9' ? *z - '0' : *z >= 'a' && *z <= 'f' ? *z - 'a' + 10 : -1; if (k < 0 || k >= (m == NMOD ? 10 : m > NMOD ? 3 : modCount(m))) return -1; q = z + 1; return (m == NMOD ? (int)G_RATE : m > NMOD ? (int)G_SUBLEV : modBase(m)) + k; };
    while (*s) {
        while (*s == ' ' || *s == ';' || *s == '\n' || *s == '\r') s++;
        char c = *s; if (!c) break; s++; while (*s == ' ') s++;
        auto end = [&] { return !*s || *s == ';' || *s == '\n'; };
        if (c == 'n') { Txt t(st.name, 32); while (!end()) t.ch(*s++); any = true; }
        else if (c == 'o') {
            bool used[NMOD] = {}; int n = 0; any = true;
            while (!end()) { bool o = false; int m = readKey(s, &o); if (m >= 0 && m < NMOD && !used[m]) { used[m] = true; st.order[n++] = (uint8_t)m; st.on[m] = o; } }
            for (int m = 0; m < NMOD; m++) if (!used[m]) st.order[n++] = (uint8_t)m;
        } else if (c == 'v') {
            while (!end()) { if (*s == ' ') { s++; continue; } int p = param(s); if (p < 0 || *s != '=') { while (!end() && *s != ' ') s++; continue; } s++; st.base[p] = clampF(readF(s), 0, 1); }
        } else if (c == 'm' && mac < NMACRO) {
            if (*s == '!') { st.mom[mac] = 1; s++; }
            Txt t(st.macroName[mac], 16); while (!end() && *s != '=') t.ch(*s++);
            if (*s == '=') { s++; st.macro[mac] = clampF(readF(s), 0, 1); }
            while (!end()) { if (*s == ' ') { s++; continue; } int p = param(s); if (p < 0) { while (!end() && *s != ' ') s++; continue; } st.setMap(mac, p, readF(s)); }
            mac++;
        } else if (c == 'x') {
            for (int i = 0; i < NSTEP && !end(); i++) {
                while (*s == ' ') s++;
                if (end()) break;
                Step q{ (int8_t)i, 0, 0, 1 };
                if (*s >= '0' && *s <= '9') q.src = (int8_t)((int)clampF(readF(s), 0, 15));
                while (!end() && *s != ' ') { if (*s == 'r') q.rev = 1; else if (*s == '-') q.mute = 1; else if (*s == '*' && s[1] >= '1' && s[1] <= '4') { q.reps = (int8_t)(s[1] - '0'); s++; } s++; }
                st.steps[i] = q;
            }
        } else if (c == 'l' && st.nMods < NMODS) { int i = st.addMod((int)clampF(readF(s), 0, NMTYPE - 1)); readMod(s, st, i);
        } else while (!end()) s++;
    }
    return any;
}
inline void token(Txt& t, int p) { int m = modOf(p), k = p - (m == NMOD ? (int)G_RATE : m > NMOD ? (int)G_SUBLEV : modBase(m)); writeKey(t, m); t.ch(char(k < 10 ? '0' + k : 'a' + k - 10)); }
inline Txt& num(Txt& t, float v) { t.f(v, 4); while (t.n && t.p[t.n - 1] == '0') t.p[--t.n] = 0; if (t.n && t.p[t.n - 1] == '.') t.p[--t.n] = 0; return t; }
inline void writeMod(Txt& t, const Mod& o, bool links = true) {
    Mod d; d.init(o.ty); t.i(o.ty); auto put = [&](char c, float v, float def) { if (fabsF(v - def) > 5e-5f) num(t.ch(' ').ch(c), v); }; auto c36 = [](int v) { return (char)(v < 10 ? '0' + v : 'a' + v - 10); };
    if (links) for (int i = 0; i < o.ntg; i++) { t.ch(' '); if (o.tg[i].p < 0) t.ch('m').ch(char('0' - 1 - o.tg[i].p)); else token(t, o.tg[i].p); if (o.tg[i].amt >= 0) t.ch('+'); num(t, o.tg[i].amt); }
    if (!o.on) t.s(" o0"); if (o.free) num(t.s(" f"), o.rate); if (o.div != d.div) t.s(" v").i(o.div);
    if (o.ty == M_LFO) { if (o.npt < 2) put('s', o.sh < NSH ? o.sh : 0, 0); put('r', o.dir, 0); put('e', o.once, 0); put('y', o.gx, 8); put('j', o.gy, 4); put('l', o.snap, 1); if (o.npt > 1) { t.s(" ("); for (int i = 0; i < o.npt; i++) { if (i) t.ch('/'); num(num(num(t, o.pt[i].x).ch(','), o.pt[i].y).ch(','), o.pt[i].c); } t.ch(')'); } }
    if (o.ty == M_LFO || o.ty == M_STEP) { put('p', o.ph, 0); put('i', o.rise, 0); put('w', o.del, 0); put('t', o.rt, 0); }
    if (o.ty == M_STEP) { put('b', o.ls, 0); put('c', o.le, 16); put('g', o.sw, 0); put('x', o.xf, 0); for (int r = 0; r < 2; r++) { bool same = true; for (int i = 0; i < 16; i++) { const Cell &a = o.st[r][i], &b = d.st[r][i]; same &= a.s == b.s && a.f == b.f && fabsF(a.a - b.a) < 5e-4f; } if (same) continue; t.s(r ? " {" : " ["); for (int i = 0; i < 16; i++) { auto& c = o.st[r][i]; int v = (int)(c.a * 1000 + .5f); t.ch(c36(c.s)).ch(c36(v / 36)).ch(c36(v % 36)).ch(c.f ? '1' : '0'); } t.ch(r ? '}' : ']'); } }
    if (o.ty == M_RND || o.ty == M_DRIFT) t.s(" z").i(o.seed); if (o.ty == M_ENV) { put('a', o.a, d.a); put('h', o.h, 0); put('d', o.d, d.d); put('q', o.cv, .5f); } if (o.ty == M_FOLLOW) { put('a', o.a, d.a); put('d', o.d, d.d); put('g', o.gn, 1); } if (o.uni) t.s(" u1"); if (o.inv) t.s(" n1"); put('k', o.sm, d.sm); }
// a preset keeps what the modulator moves
inline void useModPreset(State& st, int at, const char* text) { Mod k = st.mods[at]; st.mods[at].init(k.ty); const char* s = text; readF(s); readMod(s, st, at); Mod& o = st.mods[at]; o.on = k.on; o.ntg = 0; for (int i = 0; i < k.ntg; i++) o.link(k.tg[i].p, k.tg[i].amt); o.gx = k.gx; o.gy = k.gy; o.snap = k.snap; o.br = k.br; }
inline int writePatch(const State& st, char* out, int cap) {
    Txt t(out, cap); t.s("n ").s(st.name).s("\no ");
    for (int i = 0; i < NMOD; i++) { int m = st.order[i]; if (m < NOLD || st.on[m]) writeKey(t, m, st.on[m]); }
    t.s("\nv");
    for (int p = 0; p < NPARAM; p++) if (fabsF(st.base[p] - pinfo(p).def) > .0004f) { t.ch(' '); token(t, p); t.ch('=').f(st.base[p], 3); }
    for (int k = 0; k < NMACRO; k++) {
        t.s("\nm "); if (st.mom[k]) t.ch('!'); t.s(st.macroName[k]).ch('=').f(st.macro[k], 3);
        for (int i = 0; i < st.nMaps; i++) if (st.maps[i].macro == k) { t.ch(' '); token(t, st.maps[i].param); if (st.maps[i].depth >= 0) t.ch('+'); t.f(st.maps[i].depth, 3); }
    }
    for (int i = 0; i < st.nMods; i++) { t.s("\nl "); writeMod(t, st.mods[i]); }
    t.s("\nx"); for (int i = 0; i < NSTEP; i++) { auto& q = st.steps[i]; t.ch(' ').i(q.src); if (q.rev) t.ch('r'); if (q.mute) t.ch('-'); if (q.reps > 1) t.ch('*').i(q.reps); }
    return t.n;
}

// ---------- building blocks ----------
constexpr int CB = 16; // control block
struct Svf {
    float a = 0, b = 0, lp = 0, bp = 0, hp = 0;
    inline void run(float x, float g, float k) { float h = 1 / (1 + g * (g + k)); hp = (x - (g + k) * a - b) * h; bp = g * hp + a; a = g * hp + bp; lp = g * bp + b; b = g * bp + lp; }
};
inline float gOf(float f, float sr) { float t = clampF(f / sr, 1e-5f, .49f) * .5f; return sinTurn(t) / sinTurn(t + .25f); }
struct Bq { // biquad, for the EQs
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    // 0 bell, 1 low shelf, 2 high shelf, 3 high pass, 4 low pass
    void set(int ty, float f, float db, float q, float sr) {
        f = clampF(f, 10, sr * .47f); float s = sinTurn(f / sr), c = sinTurn(f / sr + .25f), al = s / (2 * q), A = db2g(db * .5f), a0;
        if (ty == 0) { b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * c; a2 = 1 - al / A; }
        else if (ty < 3) { float r = 2 * db2g(db * .25f) * al, g = ty == 1 ? 1.f : -1.f; b0 = A * ((A + 1) - g * (A - 1) * c + r); b1 = g * 2 * A * ((A - 1) - g * (A + 1) * c); b2 = A * ((A + 1) - g * (A - 1) * c - r); a0 = (A + 1) + g * (A - 1) * c + r; a1 = -g * 2 * ((A - 1) + g * (A + 1) * c); a2 = (A + 1) + g * (A - 1) * c - r; }
        else { float w = ty == 3 ? 1 + c : 1 - c; b0 = b2 = w * .5f; b1 = ty == 3 ? -w : w; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; }
        float i = 1 / a0; b0 *= i; b1 *= i; b2 *= i; a1 *= i; a2 *= i; }
    inline float run(float x) { float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};
struct Split { Svf l1, l2, h1, h2; inline void run(float x, float g, float& lo, float& hi) { l1.run(x, g, 1.41421f); l2.run(l1.lp, g, 1.41421f); lo = l2.lp; h2.run(l1.hp, g, 1.41421f); hi = h2.hp; } };
struct Half { // half-band low pass, two all-pass chains, ~70 dB
    float ax[4][2] = {}, ay[4][2] = {}, bx[4][2] = {}, by[4][2] = {}, old = 0;
    static inline float ap(float x, float c, float* X, float* Y) { float y = X[1] + (x - Y[1]) * c; X[1] = X[0]; X[0] = x; Y[1] = Y[0]; Y[0] = y; return y; }
    inline float run(float x) {
        static const float A[4] = { .0771150798f, .4820706251f, .7968204713f, .9412514278f }, B[4] = { .2659685265f, .6651041533f, .8841015086f, .9820054142f };
        float p = x, q = x; for (int i = 0; i < 4; i++) { p = ap(p, A[i], ax[i], ay[i]); q = ap(q, B[i], bx[i], by[i]); }
        float y = (p + old) * .5f; old = q; return y;
    }
};
template <int N> struct Delay { // N power of two
    float d[N] = {}; int w = 0;
    inline void push(float x) { d[w = (w + 1) & (N - 1)] = x; }
    inline float at(float t) const { int i = (int)t; float f = t - i; return lerp(d[(w - i) & (N - 1)], d[(w - i - 1) & (N - 1)], f); }
};
struct Hilbert {
    float x1[4][2] = {}, y1[4][2] = {}, x2[4][2] = {}, y2[4][2] = {}, dl = 0;
    static inline float ap(float x, float a2, float* X, float* Y) { float y = a2 * (x + Y[1]) - X[1]; X[1] = X[0]; X[0] = x; Y[1] = Y[0]; Y[0] = y; return y; }
    inline void run(float x, float& re, float& im) {
        static const float A[4] = { .4794008670f, .8762184935f, .9765975895f, .9974992559f }, B[4] = { .1617584983f, .7330289323f, .9453497003f, .9905991567f };
        float p = x, q = x; for (int i = 0; i < 4; i++) { p = ap(p, A[i], x1[i], y1[i]); q = ap(q, B[i], x2[i], y2[i]); }
        re = dl; dl = p; im = q;
    }
};

// ---------- the rack ----------
// an effect's own LFO shapes
inline float lfoShape(int s, double q, int salt) { float p = (float)(q - floorD(q)); switch (s) { case 0: return sinTurn(p); case 1: return 1 - 2 * p; case 2: return 2 * p - 1; case 3: return p < .5f ? 1.f : -1.f; default: return hash01((int)floorD(q) + 77 + salt) * 2 - 1; } }
inline void convRun(void* c, float* L, float* R, int n, float sr, const float* p);
struct Rack {
    void* conv = nullptr; // rir::Conv, given by whoever owns the rack. Without one the convolution lets sound through untouched
    float sr = 48000; float e[NPARAM]; float en[NMOD]; uint8_t ord[NMOD]; bool fresh = true; float dip = 1; float lfo = 0, lfoR = 0;
    // module state
    float shPh = 0, shL = 0, shR = 0; Svf sF[2], sF2[2];
    Half up1[2], up2[2], dn1[2], dn2[2]; Svf dT[2]; float dGain = 1;
    Svf nt[2][4]; float nC = 0;
    Delay<8192> cb[2]; float cT = 0;
    Svf fl[2];
    Hilbert hb[2]; float hPh = 0, fbL = 0, fbR = 0;
    Split s1[2], s2[2]; float oe[3] = {}, og[3] = { 1, 1, 1 };
    float pf = 0, ps = 0, pr = 0, pg = 1; Svf pb;
    Delay<32768> fd[4]; float fz[4] = {}, ge = 0, gg = 0, sz = 0; Svf rh[2];
    Delay<8192> wd[2]; Split wm[2];
    Delay<8192> pd[2]; Svf pl[2];
    float gt[2] = { 1, 1 };
    Delay<262144> gb[2]; int gLen = 0, gPos = 0, gBack = 0; double gLag = 0; float gRate = 1, gWet = 0; bool gWas = false;
    Delay<131072> ed[2]; float eT = 0, eL[2] = {};
    Svf fl2[2]; Delay<16384> pv[2]; float pp[2][2] = {};
    Svf pc[4][2]; Svf so[2]; float sFlip = 1, sEnv = 0; bool sHigh = false;
    // the newer effects
    Bq eq[2][3], pq[2][6]; float cE = 0, cG = 1, lG = 1, nE = 0, nG = 0, nH = 0; bool nOpen = false;
    Delay<8192> chd[2], fld[2], vyd[2]; float chT[2] = {}, flT[2] = {}, vyT = 0, vyL[2] = {}, flL[2] = {}; Rng vr;
    float ap[2][12] = {}, apF[2] = {}, apG[2] = {}; float tG[2] = { 1, 1 }, uG[2][2] = { { 1, 0 }, { 0, 1 } };
    Delay<131072> std_[2]; Delay<262144> rvd[2]; float stW = 0;
    Svf sw[2][6], af[2], fm[2][3]; float mo[7][2] = {}, afE = 0;
    double cBeat = 0, cBps = 0; const float* tgt = 0;
    Split sub[2]; float subMix = 0; float dcx[2] = {}, dcy[2] = {}; float lim = 1;

    // Cleared in place: a temporary Rack is over 600 KB, too big for a plugin thread's stack.
    void reset() {
        float s = sr; unsigned char* b = (unsigned char*)this; for (unsigned i = 0; i < sizeof(Rack); i++) b[i] = 0;
        sr = s; fresh = first = true; sFlip = dip = dGain = pg = lim = gRate = gt[0] = gt[1] = 1; cG = lG = tG[0] = tG[1] = uG[0][0] = uG[1][1] = 1; vr.s = 77; og[0] = og[1] = og[2] = 1; poleMsG = .001f;
    }

    static float lfoAt(double beats, float div, float shape) {
        double q = beats / div; float p = (float)(q - floorD(q)); int s = (int)(clampF(shape, 0, .999f) * 5);
        switch (s) { case 0: return sinTurn(p); case 1: return 1 - 2 * p; case 2: return 2 * p - 1; case 3: return p < .5f ? 1.f : -1.f; default: return hash01((int)floorD(q) + 77) * 2 - 1; }
    }
    // an effect's own movement, −1..1. side: 0 left, 1 right (stereo pulls them apart). Steps are rounded off a little.
    float own(int slot, float rate, float shp, float stereo, int side) {
        int i; float r = rateOf(rate, &i); double div = i < NSYNC ? r : cBps * sr / r, sh = side ? stereo * .5 * div : 0; 
        double q = (cBeat + sh) / div; float p = (float)(q - floorD(q)), v; switch (pickN(shp, 5)) { case 0: v = sinTurn(p); break; case 1: v = 1 - 2 * p; break; case 2: v = 2 * p - 1; break; case 3: v = p < .5f ? 1.f : -1.f; break; default: v = hash01((int)floorD(q) + 77 + slot * 31) * 2 - 1; }
        float& m = mo[slot][side]; m += (v - m) * (first ? 1.f : .22f); return m; }
    bool first = true; float tmpB[2][CB];
    static inline float shape(float x, float s) {
        s *= 3; int i = (int)s; if (i > 2) i = 2; float f = s - i, a[2];
        for (int k = 0; k < 2; k++) switch (i + k) {
        case 0: a[k] = (tanhF(x + .3f) - .2913f) * 1.05f; break;
        case 1: a[k] = clampF(x, -1, 1); break;
        case 2: { float q = (x + 1) * .25f; q -= floorF(q); a[k] = (q < .5f ? q * 4 - 1 : 3 - q * 4); break; }
        default: a[k] = sinTurn(x * .25f);
        }
        return lerp(a[0], a[1], f);
    }

    void module(int m, float* L, float* R, int n) {
        const float* p = e + modBase(m); float* ch[2] = { L, R };
        switch (m) {
        case SAMPLER: {
            float r = smpRate(p[0]), inc = r / sr, q = exp2F(smpBits(p[1]) - 1), iq = 1 / q, g = gOf(r * .42f, sr), al = p[2], mx = p[3];
            for (int i = 0; i < n; i++) {
                float in[2] = { L[i], R[i] }, x[2];
                for (int c = 0; c < 2; c++) { sF[c].run(in[c], g, .8f); sF2[c].run(sF[c].lp, g, 1.6f); x[c] = lerp(sF2[c].lp, in[c], al); }
                shPh += inc; if (shPh >= 1) { shPh -= floorF(shPh); shL = floorF(x[0] * q + .5f) * iq; shR = floorF(x[1] * q + .5f) * iq; }
                L[i] = lerp(in[0], shL, mx); R[i] = lerp(in[1], shR, mx);
            } break; }
        case DRIVE: {
            float dg = db2g(p[0] * 42), comp = db2g(-p[0] * 42 * .30f), g = gOf(cutHz(.45f + p[2] * .55f), sr), mx = p[3];
            for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) {
                float in = ch[c][i], gg0 = lerp(dGain, dg, (i + 1.f) / n), y = 0;
                for (int a = 0; a < 2; a++) { float u = up1[c].run(a ? 0 : in * 2), z = 0;
                    for (int b = 0; b < 2; b++) z = dn2[c].run(shape(up2[c].run(b ? 0 : u * 2) * gg0, p[1]));
                    y = dn1[c].run(z); }
                dT[c].run(y * comp, g, 1.3f); ch[c][i] = lerp(in, dT[c].lp, mx);
            } dGain = dg; break; }
        case NOTCH: { // four notches in a row, swept together
            float k = lerp(1.6f, .18f, p[2]), mx = p[3];
            for (int c = 0; c < 2; c++) { float f0 = p[0] + (c ? lfoR : lfo) * p[1] * .35f, g[4];
                for (int j = 0; j < 4; j++) g[j] = gOf(clampF(cutHz(clampF(f0 + (j - 1.5f) * .115f, 0, 1)), 30, sr * .45f), sr);
                for (int i = 0; i < n; i++) { float x = ch[c][i], y = x; for (int j = 0; j < 4; j++) { nt[c][j].run(y, g[j], k); y = nt[c][j].lp + nt[c][j].hp; } ch[c][i] = lerp(x, y * 1.12f, mx); } } break; }
        case COMB: {
            float fb = p[1] * .95f, mx = p[3], t1 = sr / combHz(clampF(p[0] + lfo * p[2] * .3f, 0, 1)); if (cT == 0) cT = t1; t1 = clampF(t1, 2, 8000);
            for (int i = 0; i < n; i++) { float t = lerp(cT, t1, (i + 1.f) / n);
                for (int c = 0; c < 2; c++) { float d = cb[c].at(t - 1 + c * .7f), x = ch[c][i]; cb[c].push(tanhF((x + d * fb) * .8f) * 1.25f); ch[c][i] = lerp(x, (x + d) * lerp(.75f, .55f, p[1]), mx); } } cT = t1; break; }
        case FILTER: case FILTER2: {
            float k = lerp(1.5f, .07f, p[1]), ty = p[2] * 2, comp = lerp(1, .72f, p[1]);
            for (int c = 0; c < 2; c++) { float g = gOf(clampF(cutHz(clampF(p[0] + (c ? lfoR : lfo) * bip(p[3]) * .5f, 0, 1)), 25, sr * .45f), sr);
                for (int i = 0; i < n; i++) { auto& f = m == FILTER ? fl[c] : fl2[c]; f.run(ch[c][i], g, k); f.a = clampF(f.a, -4, 4); float b = f.bp * lerp(1, k, .5f); ch[c][i] = comp * (ty < 1 ? lerp(f.lp, b, ty) : lerp(b, f.hp, ty - 1)); } } break; }
        case SHIFT: {
            float h = shiftHz(p[0]), inc = h / sr, fb = p[1] * .85f, sp = p[2], mx = p[3];
            for (int i = 0; i < n; i++) { hPh += inc; hPh -= floorF(hPh); float s = sinTurn(hPh), co = sinTurn(hPh + .25f), re, im;
                hb[0].run(tanhF(L[i] + fbL * fb), re, im); fbL = re * co + im * s;
                hb[1].run(tanhF(R[i] + fbR * fb), re, im); fbR = re * co + im * s * (1 - 2 * sp);
                L[i] = lerp(L[i], fbL, mx); R[i] = lerp(R[i], fbR, mx); } break; }
        case SQUASH: { // three bands, squeezed from above and pulled up from below
            float g1 = gOf(120, sr), g2 = gOf(2500, sr), at = poleMs(lerp(.4f, 18, p[1]), sr), rl = poleMs(lerp(25, 320, p[1]), sr), tg[3];
            float tr[3] = { bip(p[2]) * 12, 0, bip(p[3]) * 12 }, b[2][3][CB];
            for (int i = 0; i < n; i++) { for (int c = 0; c < 2; c++) { float lo, hi, mi, tp; s1[c].run(ch[c][i], g1, lo, hi); s2[c].run(hi, g2, mi, tp); b[c][0][i] = lo; b[c][1][i] = mi; b[c][2][i] = tp; }
                for (int j = 0; j < 3; j++) { float a = fabsF(b[0][j][i]), a2 = fabsF(b[1][j][i]); if (a2 > a) a = a2; oe[j] += (a - oe[j]) * (a > oe[j] ? at : rl); } }
            for (int j = 0; j < 3; j++) { float lv = g2db(oe[j]), th = j == 2 ? -30.f : -24.f, gd = 0;
                if (lv > th) gd = (th - lv) * .7f; else if (lv < th - 8) { gd = (th - 8 - lv) * .6f; if (gd > 20) gd = 20; if (lv < -62) gd *= clampF((lv + 80) / 18, 0, 1); }
                tg[j] = db2g((gd + 8) * p[0] + tr[j]); }
            for (int i = 0; i < n; i++) { float t = (i + 1.f) / n; for (int c = 0; c < 2; c++) { float y = 0; for (int j = 0; j < 3; j++) y += b[c][j][i] * lerp(og[j], tg[j], t); ch[c][i] = y; } }
            for (int j = 0; j < 3; j++) og[j] = tg[j]; break; }
        case PUNCH: {
            float fa = poleMs(.5f, sr), fr = poleMs(35, sr), sa = poleMs(22, sr), lr = poleMs(260, sr), tmp[CB];
            for (int i = 0; i < n; i++) { float a = fabsF(L[i]), a2 = fabsF(R[i]); if (a2 > a) a = a2; tmp[i] = (L[i] + R[i]) * .5f;
                pf += (a - pf) * (a > pf ? fa : fr); ps += (a - ps) * (a > ps ? sa : fr); pr += (a - pr) * (a > pr ? fa : lr); }
            float at = clampF(g2db((pf + 1e-5f) / (ps + 1e-5f)), 0, 15), su = clampF(g2db((pr + 1e-5f) / (pf + 1e-5f)), 0, 18);
            float tg = db2g(clampF(bip(p[0]) * at * 1.1f + bip(p[1]) * su * .9f, -30, 15)), cg = db2g(p[3] * 18), cc = db2g(-p[3] * 18 * .45f), g = gOf(52, sr);
            for (int i = 0; i < n; i++) { float q = lerp(pg, tg, (i + 1.f) / n); pb.run(tmp[i], g, .22f); float bm = tanhF(pb.bp * .5f) * p[2] * 1.8f;
                for (int c = 0; c < 2; c++) { float y = ch[c][i] * q + bm; ch[c][i] = p[3] > .001f ? lerp(y, clampF(tanhF(y * cg * .7f) * 1.4f, -1, 1) * cc, clampF(p[3] * 8, 0, 1)) : y; } }
            pg = tg; break; }
        case SPACE: {
            static const float ln[4] = { .0131f, .0177f, .0229f, .0293f }; float k = .5f + p[0] * 2.6f; if (sz == 0) sz = k;
            float fb = .35f + p[1] * .62f, dm = .55f - p[1] * .2f, g = gOf(160, sr), rs = poleMs(lerp(400, 18, p[2]), sr), oa = poleMs(1, sr), th = db2g(lerp(-90, -16, p[2])), mx = p[3];
            for (int i = 0; i < n; i++) { sz += (k - sz) * .0005f; float in[2]; for (int c = 0; c < 2; c++) { rh[c].run(ch[c][i], g, 1.4f); in[c] = rh[c].hp * mx + 1e-15f; } // a send, so throws ring on
                float a = fabsF(L[i]) + fabsF(R[i]); ge += (a - ge) * (a > ge ? oa : poleMsG); float o = p[2] < .02f || ge > th ? 1.f : 0.f; gg += (o - gg) * (o > gg ? oa : rs);
                float v[4]; for (int j = 0; j < 4; j++) { float t = clampF(ln[j] * sz * sr, 1, 32000); fz[j] += (fd[j].at(t) - fz[j]) * dm; v[j] = fz[j]; }
                float a0 = v[0] + v[1], a1 = v[0] - v[1], a2 = v[2] + v[3], a3 = v[2] - v[3];
                fd[0].push(in[0] + (a0 + a2) * .5f * fb); fd[1].push(in[1] + (a1 + a3) * .5f * fb); fd[2].push(in[0] + (a0 - a2) * .5f * fb); fd[3].push(in[1] + (a1 - a3) * .5f * fb);
                L[i] = L[i] * (1 - .4f * mx) + (v[0] + v[2]) * gg; R[i] = R[i] * (1 - .4f * mx) + (v[1] + v[3]) * gg; } break; }
        case PHASE: { // the signal's own delay time is modulated, by itself or by an oscillator
            int src = (int)(clampF(p[1], 0, .999f) * 5); float f = modHz(p[2]), mx = p[3], am = p[0], g = gOf(150 * exp2F(p[2] * 6), sr);
            double cpb = floorD(f / (cBps * sr) * 4 + .5) / 4; // whole cycles per bar, so prints loop
            float dep = (src == 0 ? .008f : .0035f * (f > 55 ? 220 / f : 4)) * am * sr, base = .012f * sr; if (src && f > 0 && 220 / f > 4) dep = .014f * am * sr;
            for (int i = 0; i < n; i++) { double q = (cBeat + i * cBps) * cpb; float ph = (float)(q - floorD(q)), o = src == 2 ? 2 * ph - 1 : src == 3 ? tanhF(sinTurn(ph) * 6) : sinTurn(ph);
                if (src == 4) { float a = lerp(1, o * 1.4f, am * mx * 1.6f > 1 ? 1 : am * mx * 1.6f); L[i] *= a; R[i] *= a; continue; }
                for (int c = 0; c < 2; c++) { float x = ch[c][i], md = o; if (src == 0) { pl[c].run(tanhF(x * 1.6f), g, 1.3f); md = pl[c].lp; }
                    pd[c].push(x); ch[c][i] = lerp(x, pd[c].at(clampF(base + md * dep, 1, 8000)), mx); } } break; }
        case GATE: {
            static const char* pat[4] = { "xxx.xx.xxx.xx.x.", "x..x..x.x..x..x.", "xx.xx.x.xx.xx.x.", "x.xxx.x.x.xxx.xx" };
            int k = (int)(clampF(p[0], 0, .999f) * NPAT); float co = poleMs(lerp(.6f, 40, p[2] * p[2]), sr);
            for (int i = 0; i < n; i++) { double b = cBeat + i * cBps; float o; if (k < 4) { double q = b * (1 << k); o = q - floorD(q) < .5 ? 1.f : 0.f; } else o = pat[k - 4][(int)floorD(b * 4) & 15] == 'x' ? 1.f : 0.f;
                for (int c = 0; c < 2; c++) { float v = c ? lerp(o, 1 - o, p[3]) : o; gt[c] += (v - gt[c]) * co; ch[c][i] *= 1 - p[1] * (1 - gt[c]); } } break; }
        case GLITCH: { // beat repeat, tape stop, scattered slices
            double beat = 1 / cBps; if (beat > 120000) beat = 120000; float rb = repeatBeats(tgt[GLITCH * 4]), st = p[1], sc = p[2]; int len = rb > 0 ? (int)(beat * rb) : 0; if (len && len < 128) len = 128;
            if (len != gLen) { if (!gLen) { gBack = (int)beat; gPos = 0; } else if (len) gPos %= len; gLen = len; }
            bool stop = st > .02f; if (stop && !gWas) { gLag = 1; gRate = 1; } gWas = stop; float tr = 1 - st, dec = 1 / (.65f * sr), xf = 1 / (.004f * sr);
            for (int i = 0; i < n; i++) { float x[2], y[2]; for (int c = 0; c < 2; c++) { gb[c].push(ch[c][i]); x[c] = y[c] = ch[c][i]; } bool on = false;
                if (stop) { on = true; gRate = gRate > tr ? (gRate - dec > tr ? gRate - dec : tr) : (gRate + dec < tr ? gRate + dec : tr); gLag += 1 - gRate; if (gLag > 250000) gLag -= beat; float a = gRate * 4 > 1 ? 1 : gRate * 4; for (int c = 0; c < 2; c++) y[c] = gb[c].at((float)gLag) * a; }
                else if (gLen) { on = true; float a = gPos < 48 ? gPos / 48.f : gLen - gPos < 48 ? (gLen - gPos) / 48.f : 1; for (int c = 0; c < 2; c++) y[c] = gb[c].d[(gb[c].w - gBack + gPos) & 262143] * a; gBack++; if (++gPos >= gLen) gPos = 0; }
                else if (sc > .01f) { double q = (cBeat + i * cBps) * 4, sl = beat / 4; int id = (int)floorD(q) & 63; float h = hash01(id * 3 + 5), h2 = hash01(id * 7 + 1); if (h < sc * .6f) { double d = (q - floorD(q)) * sl; bool rv = h2 < .4f; int bk = 1 + (int)(hash01(id * 11 + 2) * 4); float e0 = (float)(d < sl - d ? d : sl - d) / 64; double lag = rv ? 2 * d + 1 : bk * sl; if (lag < 260000) for (int c = 0; c < 2; c++) y[c] = gb[c].at((float)lag) * (e0 < 1 ? e0 : 1); on = true; } }
                gWet += on ? (gWet + xf < 1 ? xf : 1 - gWet) : (gWet > xf ? -xf : -gWet); for (int c = 0; c < 2; c++) ch[c][i] = lerp(x[c], on ? y[c] : x[c], gWet * p[3]); } break; }
        case ECHO: { // ping-pong, fed by a send so throws ring on
            float t1 = clampF((float)(divBeats(tgt[ECHO * 4]) / cBps), 64, 131000), fb = p[1] * .95f, g = poleMs(lerp(.32f, .012f, p[2]), sr); if (eT == 0) eT = t1; if (fabsF(eT - t1) > sr * .02f) eT += (t1 - eT) * .08f; else eT = t1;
            for (int i = 0; i < n; i++) { float a = ed[0].at(eT), b = ed[1].at(eT); eL[0] += (a - eL[0]) * g; eL[1] += (b - eL[1]) * g; float m = (L[i] + R[i]) * .5f * p[3] + 1e-15f; ed[0].push(tanhF(m + eL[1] * fb)); ed[1].push(tanhF(eL[0] * fb)); L[i] += eL[0]; R[i] += eL[1]; } break; }
        case PITCH: { // two voices, each from two crossfading read heads
            float win = .055f * sr, mx = p[3]; float vs[2] = { voiceSt(p[0]), voiceSt(p[1]) }; int nv = vs[1] == 0 ? 1 : 2;
            for (int i = 0; i < n; i++) { float w[2] = {}; for (int c = 0; c < 2; c++) pv[c].push(ch[c][i]);
                for (int v = 0; v < nv; v++) for (int c = 0; c < 2; c++) { float& q = pp[v][c]; if (i == 0) pr2[v][c] = (1 - exp2F((vs[v] + (c ? -1 : 1) * p[2] * .5f) / 12)) / win; q += pr2[v][c]; q -= floorF(q); float q2 = q < .5f ? q + .5f : q - .5f, a = .5f - .5f * sinTurn(q + .25f); w[c] += (pv[c].at(q * win + 2) * a + pv[c].at(q2 * win + 2) * (1 - a)) / (nv == 2 ? 1.3f : 1); }
                for (int c = 0; c < 2; c++) ch[c][i] = lerp(ch[c][i], w[c], mx); } break; }
        case EQ: { float f = 200 * exp2F(p[3] * 5); for (int c = 0; c < 2; c++) { eq[c][0].set(1, 180, bip(p[0]) * 15, .707f, sr); eq[c][1].set(0, f, bip(p[1]) * 15, .8f, sr); eq[c][2].set(2, 5000, bip(p[2]) * 15, .707f, sr); for (int i = 0; i < n; i++) ch[c][i] = eq[c][2].run(eq[c][1].run(eq[c][0].run(ch[c][i]))); } break; }
        case PEQ: { bool lo = p[0] >= .01f, hi = p[11] <= .995f; float g = db2g(db18(p[12]));
            for (int c = 0; c < 2; c++) { Bq* q = pq[c]; q[0].set(3, eqHz(p[0]), 0, .707f, sr); q[1].set(1, eqHz(p[1]), db18(p[2]), .707f, sr); q[2].set(0, eqHz(p[3]), db18(p[4]), .3f * exp2F(p[5] * 5), sr); q[3].set(0, eqHz(p[6]), db18(p[7]), .3f * exp2F(p[8] * 5), sr); q[4].set(2, eqHz(p[9]), db18(p[10]), .707f, sr); q[5].set(4, eqHz(p[11]), 0, .707f, sr);
                for (int i = 0; i < n; i++) { float x = ch[c][i]; if (lo) x = q[0].run(x); x = q[4].run(q[3].run(q[2].run(q[1].run(x)))); if (hi) x = q[5].run(x); ch[c][i] = x * g; } } break; }
        case COMP: { float th = compTh(p[0]), sl = 1 - 1 / compRa(p[1]), at = poleMs(msExp(p[2], .1f, 100), sr), rl = poleMs(msExp(p[3], 10, 1500), sr), mk = db2g(p[4] * 24), mx = p[5], pk = cE;
            for (int i = 0; i < n; i++) { float a = fabsF(L[i]), b = fabsF(R[i]); if (b > a) a = b; cE += (a - cE) * (a > cE ? at : rl); if (cE > pk) pk = cE; }
            float o = g2db(pk + 1e-9f) - th, red = o <= -3 ? 0 : o < 3 ? sl * (o + 3) * (o + 3) / 12 : sl * o, tg = db2g(-red);
            for (int i = 0; i < n; i++) { float g = lerp(cG, tg, (i + 1.f) / n) * mk; L[i] = lerp(L[i], L[i] * g, mx); R[i] = lerp(R[i], R[i] * g, mx); } cG = tg; break; }
        case LIMIT: { float g = db2g(p[0] * 24), C = db2g(-12 + p[1] * 12), rl = poleMs(msExp(p[2], 5, 800), sr), kn = p[3];
            for (int i = 0; i < n; i++) { float x[2] = { L[i] * g, R[i] * g }, pk = 0; for (int c = 0; c < 2; c++) { if (kn > .001f) x[c] = lerp(x[c], C * tanhF(x[c] / C), kn); float a = fabsF(x[c]); if (a > pk) pk = a; } float w = pk > C ? C / pk : 1; lG = w < lG ? w : lG + (w - lG) * rl; L[i] = clampF(x[0] * lG, -C, C); R[i] = clampF(x[1] * lG, -C, C); } break; }
        case NGATE: { float th = db2g(compTh(p[0])), fl = 1 - p[1], at = poleMs(msExp(p[2], .1f, 30), sr), rl = poleMs(msExp(p[4], 5, 600), sr), hd = p[3] * .3f * sr, dc = poleMs(8, sr);
            for (int i = 0; i < n; i++) { float a = fabsF(L[i]), b = fabsF(R[i]); if (b > a) a = b; nE = a > nE ? a : nE + (a - nE) * dc; if (nE > th) { nOpen = true; nH = hd; } else if (nE < th * .7f) { if (nH > 0) nH -= 1; else nOpen = false; } float t = nOpen ? 1.f : fl; nG += (t - nG) * (nOpen ? at : rl); L[i] *= nG; R[i] *= nG; } break; }
        case CHORUS: { float mx = p[3], w = p[2] * .5f; for (int c = 0; c < 2; c++) { float t1 = (.018f + c * .006f + .006f * p[1] * own(0, p[0], 0, .27f, c)) * sr; if (chT[c] == 0) chT[c] = t1; for (int i = 0; i < n; i++) { chd[c].push(ch[c][i]); tmpB[c][i] = chd[c].at(lerp(chT[c], t1, (i + 1.f) / n)); } chT[c] = t1; }
            for (int i = 0; i < n; i++) { float a = tmpB[0][i], b = tmpB[1][i], l = L[i], r = R[i]; L[i] = l * (1 - mx * .4f) + (a * (.5f + w) + b * (.5f - w)) * mx * .9f; R[i] = r * (1 - mx * .4f) + (b * (.5f + w) + a * (.5f - w)) * mx * .9f; } break; }
        case FLANGER: { float mx = p[5], fb = p[2] * .92f; for (int c = 0; c < 2; c++) { float t1 = clampF((.0004f + .008f * p[3] * p[3] * 2 + .0035f * p[1] * (1 + own(1, p[0], 0, p[4], c))) * sr, 2, 4000); if (flT[c] == 0) flT[c] = t1; for (int i = 0; i < n; i++) { float d = fld[c].at(lerp(flT[c], t1, (i + 1.f) / n) - 1), x = ch[c][i]; fld[c].push(tanhF((x + d * fb) * .9f) * 1.111f); ch[c][i] = (x + d * mx) * (1 - .25f * mx); } flT[c] = t1; } break; }
        case PHASER: { int st = STAGES[pickN(p[4], 4)]; float mx = p[6], fb = p[3] * .85f; for (int c = 0; c < 2; c++) { float f = clampF(hz(clampF(p[2] + own(2, p[0], 0, p[5], c) * p[1] * .4f, 0, 1.05f), 100, 6), 40, sr * .4f), t = sinTurn(f / sr * .5f) / sinTurn(f / sr * .5f + .25f), g1 = (t - 1) / (t + 1); if (first) apG[c] = g1;
                for (int i = 0; i < n; i++) { float g = lerp(apG[c], g1, (i + 1.f) / n), x = ch[c][i], y = tanhF(x + apF[c] * fb); for (int k = 0; k < st; k++) { float z = g * y + ap[c][k]; ap[c][k] = y - g * z; y = z; } apF[c] = y; ch[c][i] = lerp(x, (x + y) * .62f, mx); } apG[c] = g1; } break; }
        case TREM: { float d = p[1], pn = p[3], sm = poleMs(.5f + p[4] * 25, sr); float a = own(3, p[0], p[2], 0, 0), v = 1 - d * (.5f - .5f * a), l = 1 - d * clampF(a, 0, 1), q = 1 - d * clampF(-a, 0, 1), t[2] = { lerp(v, l, pn), lerp(v, q, pn) };
            for (int i = 0; i < n; i++) for (int c = 0; c < 2; c++) { tG[c] += (t[c] - tG[c]) * sm; ch[c][i] *= tG[c]; } break; }
        case VINYL: { double sec = cBeat / (cBps * sr); float w = .0025f * p[1] * sr, t1 = w * 1.4f + 2 + w * (sinTurn((float)(sec * .55 - floorD(sec * .55))) + .3f * sinTurn((float)(sec * 6.1 - floorD(sec * 6.1)))), g = 1 - exp2F(-1.4427f * 6.2832f * (3000 + (1 - p[2]) * 15000) / sr), mx = p[3]; if (vyT == 0) vyT = t1;
            for (int i = 0; i < n; i++) { float ck = vr.next() < .0006f * p[0] ? (vr.next() - .5f) * .6f * p[0] : 0; for (int c = 0; c < 2; c++) { vyd[c].push(ch[c][i]); float v = vyd[c].at(clampF(lerp(vyT, t1, (i + 1.f) / n), 1, 8000)); vyL[c] += (v - vyL[c]) * g; ch[c][i] = lerp(ch[c][i], vyL[c] + ck + (vr.next() - .5f) * .012f * p[0], mx); } } vyT = t1; break; }
        case STUTTER: { float sl = SLICES[pickN(tgt[modBase(STUTTER)], 4)]; double beat = 1 / cBps, W = beat * sl * 2; if (W > 120000) W = 120000; float xf = 1 / (.003f * sr);
            for (int i = 0; i < n; i++) { for (int c = 0; c < 2; c++) std_[c].push(ch[c][i]); double q = (cBeat + i * cBps) / (sl * 2); int id = (int)floorD(q) & 63; float h = hash01(id * 5 + 9), h2 = hash01(id * 13 + 4); bool on = h < p[1]; double d = (q - floorD(q)) * W; int reps = h2 < .5f ? 2 : h2 < .85f ? 4 : 8; double w = W / reps; int k = (int)(d / w); double o = d - k * w; on = on && k > 0; stW += on ? (stW + xf < 1 ? xf : 1 - stW) : (stW > xf ? -xf : -stW);
                if (stW > 0) { double rt = 1 + p[2] * k / (double)(reps - 1), lag = d - o * rt; float en = (float)(o < w - o ? o : w - o) / 64; if (en > 1) en = 1; for (int c = 0; c < 2; c++) ch[c][i] = lerp(ch[c][i], std_[c].at((float)(lag < 0 ? 0 : lag)) * (on ? en : 1), stW * p[3]); } } break; }
        case REVERSE: { float sl = REVS[pickN(tgt[modBase(REVERSE)], 4)]; double W = sl / cBps; while (W * 2 > 262000) { W *= .5; sl *= .5f; }
            for (int i = 0; i < n; i++) { double q = (cBeat + i * cBps) / sl, d = (q - floorD(q)) * W; float en = (float)(d < W - d ? d : W - d) / 160; if (en > 1) en = 1; for (int c = 0; c < 2; c++) { rvd[c].push(ch[c][i]); ch[c][i] = lerp(ch[c][i], rvd[c].at((float)(2 * d)) * en, p[1]); } } break; }
        case SWEEP: { int N = NOTCHES[pickN(p[4], 5)]; float k = lerp(1.6f, .18f, p[3]), mx = p[7]; for (int c = 0; c < 2; c++) { float f0 = p[2] + own(4, p[0], p[5], p[6], c) * p[1] * .4f, g[6]; for (int j = 0; j < N; j++) g[j] = gOf(clampF(cutHz(clampF(f0 + (j - (N - 1) * .5f) * .1f, 0, 1)), 30, sr * .45f), sr);
                for (int i = 0; i < n; i++) { float x = ch[c][i], y = x; for (int j = 0; j < N; j++) { sw[c][j].run(y, g[j], k); y = sw[c][j].lp + sw[c][j].hp; } ch[c][i] = lerp(x, y * 1.1f, mx); } } break; }
        case AUTOF: { float k = lerp(1.5f, .09f, p[3]), cp = lerp(1, .7f, p[3]), dr = 1 + p[6] * 7, dk = 1 / (1 + p[6] * 2.2f), mx = p[8], at = poleMs(4, sr), rl = poleMs(140, sr); int ty = pickN(p[4], 3); for (int i = 0; i < n; i++) { float a = fabsF(L[i] + R[i]) * .5f; afE += (a - afE) * (a > afE ? at : rl); }
            for (int c = 0; c < 2; c++) { float g = gOf(clampF(cutHz(clampF(p[2] + own(5, p[0], p[5], 0, c) * p[1] * .4f + bip(p[7]) * clampF(afE * 1.6f, 0, 1) * .6f, 0, 1)), 25, sr * .45f), sr);
                for (int i = 0; i < n; i++) { float x = ch[c][i], y = p[6] > .001f ? tanhF(x * dr) * dk * 1.3f : x; af[c].run(y, g, k); af[c].a = clampF(af[c].a, -4, 4); y = cp * (ty == 0 ? af[c].lp : ty == 1 ? af[c].bp * lerp(1, k, .5f) : af[c].hp); ch[c][i] = lerp(x, y, mx); } } break; }
        case TALK: { // three moving formants
            static const float V[6][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 }, { 490, 1350, 1690 } }; const float *A = V[pickN(p[1], 6)], *B = V[pickN(p[2], 6)]; float k = lerp(.5f, .07f, p[3]), up = bip(p[5]), t = .5f + .5f * own(6, p[0], p[4], 0, 0), mx = p[6]; static const float G[3] = { 1.5f, 1.25f, .9f };
            for (int j = 0; j < 3; j++) { float f = A[j] * exp2F(log2F(B[j] / A[j]) * t + up), g = gOf(clampF(f, 60, sr * .4f), sr); for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) { if (j == 0) tmpB[c][i] = 0; fm[c][j].run(ch[c][i], g, k); tmpB[c][i] += fm[c][j].bp * k * G[j] * 2.2f; } }
            for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) ch[c][i] = lerp(ch[c][i], tmpB[c][i], mx); break; }
        case UTIL: { float g = db2g(bip(p[0]) * 24), pn = bip(p[1]), w = p[2] * 2, l = g * (pn > 0 ? 1 - pn : 1), q = g * (pn < 0 ? 1 + pn : 1); for (int i = 0; i < n; i++) { float mi = (L[i] + R[i]) * .5f, si = (L[i] - R[i]) * .5f * w; uG[0][0] += (l - uG[0][0]) * .003f; uG[1][1] += (q - uG[1][1]) * .003f; L[i] = (mi + si) * uG[0][0]; R[i] = (mi - si) * uG[1][1]; } break; }
        case CONV: { float q[7]; for (int i = 0; i < 7; i++) q[i] = p[i]; if (tgt) { q[0] = tgt[modBase(CONV)]; q[1] = tgt[modBase(CONV) + 1]; q[5] = tgt[modBase(CONV) + 5]; } convRun(conv, L, R, n, sr, q); break; } // its sound, length and direction jump: no gliding through the ones in between
        case WIDTH: {
            float d = p[0], w = p[1] * 2, g = gOf(20 + p[2] * 380, sr), tr = db2g(bip(p[3]) * 12), md = lfoSlow * d * .0011f * sr, base = .009f * sr;
            for (int i = 0; i < n; i++) { float lo[2], hi[2]; for (int c = 0; c < 2; c++) wm[c].run(ch[c][i], g, lo[c], hi[c]);
                wd[0].push(hi[0]); wd[1].push(hi[1]); wT += (md - wT) * .002f; float a = wd[0].at(base + wT), b = wd[1].at(base * 1.31f - wT);
                hi[0] += a * d * .7f; hi[1] += b * d * .7f; float mid = (hi[0] + hi[1]) * .5f, si = (hi[0] - hi[1]) * .5f * w, l = (lo[0] + lo[1]) * .5f;
                L[i] = (l + mid + si) * tr; R[i] = (l + mid - si) * tr; } break; }
        }
    }
    float mt[NPARAM], mv[NMODS] = {}, my[NMODS] = {}, me[NMODS] = {}, top = .05f; bool mGo[NMODS] = {}; float mac[NMACRO] = {}; double mFrom = 0, mNext = -1e9; // settings with the modulators added, where each one is, its smoothing and level, and the beat they started on
    Rng nz; float pr2[2][2] = {}; float poleMsG = .001f, lfoSlow = 0, wT = 0;

    // beat0: song position in beats at the first sample; bps: beats per sample
    void process(const State& st, const float* still, float* L, float* R, int total, double beat0, double bps) {
        float sm = 1 - exp2F(-1.4427f * CB / (.008f * sr)); poleMsG = poleMs(30, sr);
        if (fresh) { for (int p = 0; p < NPARAM; p++) e[p] = still[p]; for (int m = 0; m < NMOD; m++) { en[m] = st.on[m]; ord[m] = st.order[m]; } }
        for (int m = 0; m < NMOD; m++) if (ord[m] != st.order[m]) { for (int j = 0; j < NMOD; j++) ord[j] = st.order[j]; dip = 0; break; }
        for (int o = 0; o < total; o += CB) {
            int n = total - o < CB ? total - o : CB; float *l = L + o, *r = R + o; double bt = beat0 + o * bps; cBeat = bt; cBps = bps > 1e-9 ? bps : 1e-9; const float* target = still;
            if (st.nMods) { float pk = 0; for (int i = 0; i < n; i++) { float x = fabsF(l[i]) > fabsF(r[i]) ? fabsF(l[i]) : fabsF(r[i]); if (x > pk) pk = x; } if (!(pk < 8)) pk = 0; float dt = CB / sr; top = pk > top ? pk : top * (1 - dt * .1f); if (top < .02f) top = .02f;
                if (bt < mNext - .02 || bt > mNext + .02) mFrom = bt; mNext = bt + n * cBps; double bpm = cBps * sr * 60; for (int p = 0; p < NPARAM; p++) mt[p] = still[p]; float dm[NMACRO] = {}; bool anyM = false;
                for (int i = 0; i < st.nMods; i++) { const Mod& q = st.mods[i]; if (!q.on) { mv[i] = 0; mGo[i] = false; continue; } if (q.ty == M_FOLLOW) { float x = pk / top; me[i] = x + (me[i] - x) * expE(-dt / (x > me[i] ? (q.a > .001f ? q.a : .001f) : (q.d > .005f ? q.d : .005f))); }
                    float y = modOut(q, modRaw(q, bt, mFrom, bpm, me[i])) * modFade(q, bt, mFrom, bpm); if (q.sm > 0 && mGo[i]) y += (my[i] - y) * expE(-dt / (.002f + q.sm * q.sm * .8f)); my[i] = mv[i] = y; mGo[i] = true;
                    for (int g = 0; g < q.ntg; g++) { if (q.tg[g].p < 0) { dm[-1 - q.tg[g].p] += y * q.tg[g].amt; anyM = true; } else mt[q.tg[g].p] += y * q.tg[g].amt; } }
                if (anyM) { for (int k = 0; k < NMACRO; k++) { mac[k] = clampF(st.macro[k] + dm[k], 0, 1); dm[k] = mac[k] - st.macro[k]; } for (int i = 0; i < st.nMaps; i++) if (canMove(st.maps[i].param)) mt[st.maps[i].param] += st.maps[i].depth * dm[st.maps[i].macro]; } else for (int k = 0; k < NMACRO; k++) mac[k] = st.macro[k];
                for (int p = 0; p < NPARAM; p++) mt[p] = clampF(mt[p], 0, 1); target = mt; }
            tgt = target;
            for (int p = 0; p < NPARAM; p++) e[p] += (target[p] - e[p]) * sm;
            float dv = divBeats(target[G_RATE]), a = lfoAt(bt, dv, target[G_SHAPE]), b = lfoAt(bt + dv * .06f, dv, target[G_SHAPE]); lfoSlow = sinTurn((float)(bt / 8 - floorD(bt / 8)));
            float ls = fresh ? 1.f : .25f; lfo += (a - lfo) * ls; lfoR += (b - lfoR) * ls; fresh = false;
            float dl[CB], dr[CB], sl[CB], sh = subHz(e[G_SUB]), g = gOf(sh > 0 ? sh : 40, sr); float sT = sh > 0 ? 1.f : 0.f, bl = e[G_BLEND], sg = db2g(outDb(e[G_SUBLEV])), sw = e[G_SUBSAT], sd = 1 + sw * 7, sk = 1 / (1 + sw * 1.6f), oc = e[G_SUBOCT], og1 = gOf(85, sr);
            for (int i = 0; i < n; i++) { dl[i] = l[i]; dr[i] = r[i]; nz.s = nz.s * 1664525u + 1013904223u; float tiny = (float)(int)nz.s * 1e-19f; l[i] += tiny; r[i] -= tiny; float a1, h1, a2, h2; sub[0].run(l[i], g, a1, h1); sub[1].run(r[i], g, a2, h2); subMix += (sT - subMix) * .003f; float x = (a1 + a2) * .5f, ax = fabsF(x); sEnv += (ax - sEnv) * (ax > sEnv ? .05f : .0004f); // the sub: mono, clean, with its own octave, warmth and level
                if (!sHigh && x > sEnv * .25f + 1e-4f) { sHigh = true; sFlip = -sFlip; } else if (sHigh && x < -sEnv * .25f - 1e-4f) sHigh = false;
                so[0].run(x * sFlip, og1, 1.41421f); so[1].run(so[0].lp, og1, 1.41421f); x += so[1].lp * oc * 1.8f; if (sw > .001f) x = lerp(x, tanhF(x * sd) * sk, clampF(sw * 6, 0, 1)); sl[i] = x * sg * subMix; l[i] = lerp(l[i], h1, subMix); r[i] = lerp(r[i], h2, subMix); }
            for (int k = 0; k < NMOD; k++) { int m = ord[k]; float t = st.on[m] ? 1.f : 0.f; if (t == 0 && en[m] < .001f) { en[m] = 0; continue; }
                if (en[m] > .999f && t == 1) module(m, l, r, n);
                else { float tl[CB], tr[CB]; for (int i = 0; i < n; i++) { tl[i] = l[i]; tr[i] = r[i]; } module(m, l, r, n); for (int i = 0; i < n; i++) { en[m] += (t - en[m]) * .004f; l[i] = lerp(tl[i], l[i], en[m]); r[i] = lerp(tr[i], r[i], en[m]); } } }
            first = false;
            for (int i = 0; i < n; i++) { dip += (1 - dip) * .01f; float x[2] = { l[i] * dip + sl[i], r[i] * dip + sl[i] };
                for (int c = 0; c < 2; c++) { float y = x[c] - dcx[c] + .9995f * dcy[c]; dcx[c] = x[c]; dcy[c] = y; if (!(fabsF(y) < 1e6f)) { y = 0; dcy[c] = 0; } x[c] = y; }
                l[i] = lerp(dl[i], x[0], bl); r[i] = lerp(dr[i], x[1], bl); }
            float lc = loCutHz(e[G_LOCUT]), hc = hiCutHz(e[G_HICUT]); // the performance filters, after everything
            for (int c = 0; c < 2; c++) { float* q = c ? r : l; if (lc > 0) { float gg1 = gOf(lc, sr); for (int i = 0; i < n; i++) { pc[0][c].run(q[i], gg1, 1.41421f); pc[1][c].run(pc[0][c].hp, gg1, 1.41421f); q[i] = pc[1][c].hp; } }
                if (hc > 0) { float gg2 = gOf(hc < sr * .45f ? hc : sr * .45f, sr); for (int i = 0; i < n; i++) { pc[2][c].run(q[i], gg2, 1.41421f); pc[3][c].run(pc[2][c].lp, gg2, 1.1f); q[i] = pc[3][c].lp; } } }
        }
    }
    void output(float gain, float* L, float* R, int n) { // trim and safety limiter
        float rl = poleMs(70, sr);
        for (int i = 0; i < n; i++) { float a = L[i] * gain, b = R[i] * gain, pk = fabsF(a) > fabsF(b) ? fabsF(a) : fabsF(b); float w = pk > .97f ? .97f / pk : 1; lim = w < lim ? w : lim + (w - lim) * rl; L[i] = a * lim; R[i] = b * lim; }
    }
};

// ---------- sample playback ----------
struct Sample { const float* L = 0; const float* R = 0; int len = 0; float sr = 48000; float beats = 8; };
inline float readAt(const float* d, int len, double pos) { // cubic, wraps
    int i = (int)floorD(pos); float f = (float)(pos - i); auto w = [&](int k) { k %= len; return d[k < 0 ? k + len : k]; };
    float a = w(i - 1), b = w(i), c = w(i + 1), e = w(i + 2);
    return b + .5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a)));
}
// Read the stepped loop at phase 0..1
inline void readLoop(const Sample& s, const Step* st, float start, float len, double ph, float& l, float& r) {
    ph -= floorD(ph); double reg0 = start * s.len, reg = clampF(len, .02f, 1) * (s.len - reg0); if (reg < 32) reg = 32;
    int k = (int)(ph * NSTEP); if (k > 15) k = 15; const Step &q = st[k], &pv = st[(k + 15) & 15], &nx = st[(k + 1) & 15];
    double sl = reg / NSTEP; float f = (float)(ph * NSTEP - k); int rp = q.reps < 1 ? 1 : q.reps; int ri = (int)(f * rp); double d = (f - (float)ri / rp) * sl, left = sl / rp - d;
    if (q.mute) { l = r = 0; return; }
    bool c0 = ri == 0 && !pv.rev && !q.rev && !pv.mute && pv.reps == 1 && ((pv.src + 1) & 15) == q.src, c1 = ri == rp - 1 && rp == 1 && !nx.rev && !q.rev && !nx.mute && ((q.src + 1) & 15) == nx.src;
    float g = 1, fi = s.sr * .0006f, fo = s.sr * .0025f; if (!c0 && d < fi) g = (float)d / fi; if (!c1 && left < fo) g *= (float)(left / fo);
    double pos = reg0 + (q.src + (q.rev ? 1 : 0)) * sl + (q.rev ? -d - 1 : d);
    l = readAt(s.L, s.len, pos) * g; r = readAt(s.R, s.len, pos) * g;
}

enum { STOPPED, LOOPING, NOTE, SLICE };
struct Engine {
    Rack rack; int mode = STOPPED; double ph = 0, beat = 0; float amp = 0, ampT = 0; float ratio = 1, ratioT = 1; int slice = 0, note = -1; double spos = 0; bool monitorPrint = false; float wetMix = 1; float eff[NPARAM];
    float peak = 0;
    void prepare(float sr) { rack.sr = sr; rack.reset(); }
    void playLoop() { mode = LOOPING; ph = 0; beat = 0; ampT = 1; ratio = ratioT = 1; }
    void stop() { ampT = 0; note = -1; }
    void noteOn(int n) { if (mode != NOTE || amp < .01f || ampT == 0) { ph = 0; beat = 0; ratio = exp2F((n - 48) / 12.f); } mode = NOTE; ratioT = exp2F((n - 48) / 12.f); note = n; ampT = 1; }
    void sliceOn(int n) { mode = SLICE; slice = (n - 36) & 15; spos = 0; note = n; amp = ampT = 1; beat = slice * .25; }
    void noteOff(int n) { if (n == note && mode != LOOPING) { if (mode == NOTE) ampT = 0; note = -1; } }
    // Adds the player to whatever is already in L/R (live input), then runs the rack.
    // hostBeat >= 0 locks the loop to the host's position.
    void process(const State& st, const Sample& s, float* L, float* R, int n, double bpm, double hostBeat = -1) {
        st.effective(eff); float sr = rack.sr; double bps = bpm / 60 / sr, b0 = hostBeat >= 0 ? hostBeat : beat;
        static const Step plain[NSTEP] = { {0,0,0,1},{1,0,0,1},{2,0,0,1},{3,0,0,1},{4,0,0,1},{5,0,0,1},{6,0,0,1},{7,0,0,1},{8,0,0,1},{9,0,0,1},{10,0,0,1},{11,0,0,1},{12,0,0,1},{13,0,0,1},{14,0,0,1},{15,0,0,1} };
        const Step* steps = monitorPrint ? plain : st.steps; float a0 = monitorPrint ? 0 : eff[G_START], ln = monitorPrint ? 1 : eff[G_LEN], pr = monitorPrint ? 1 : exp2F(pitchSt(eff[G_PITCH]) / 12);
        if (mode != STOPPED && s.len > 64) {
            double reg = clampF(ln, .02f, 1) * (1 - a0) * s.len, inc = pr * s.sr / sr / reg; float up = poleMs(2, sr), dn = poleMs(mode == NOTE ? 45 : 4, sr), gl = poleMs(18, sr);
            for (int i = 0; i < n; i++) {
                amp += (ampT - amp) * (ampT > amp ? up : dn); float l = 0, r = 0;
                if (mode == SLICE) { double sl = (double)s.len / NSTEP; if (spos >= sl) { mode = STOPPED; break; } double left = sl - spos; float g = left < sr * .003f ? (float)(left / (sr * .003f)) : 1; double q = slice * sl + spos; l = readAt(s.L, s.len, q) * g; r = readAt(s.R, s.len, q) * g; spos += pr * s.sr / sr; }
                else { ratio += (ratioT - ratio) * gl; if (mode == LOOPING && hostBeat >= 0) ph = (hostBeat + i * bps) / s.beats; readLoop(s, steps, a0, ln, ph, l, r); ph += inc * (mode == NOTE ? ratio : 1); if (ph >= 1) ph -= floorD(ph); }
                L[i] += l * amp; R[i] += r * amp;
            }
            if (ampT == 0 && amp < .0005f) { mode = STOPPED; amp = 0; }
        }
        if (mode == LOOPING && hostBeat < 0) { b0 = ph * s.beats * ln * (1 - a0); bps = inc4(s, a0, ln, pr, sr); } // motion stays locked to the loop
        float wT = monitorPrint ? 0.f : 1.f;
        if (wetMix > .001f || wT > 0) { float dl[CB], dr[CB]; for (int o = 0; o < n; o += CB) { int m = n - o < CB ? n - o : CB; for (int i = 0; i < m; i++) { dl[i] = L[o + i]; dr[i] = R[o + i]; } rack.process(st, eff, L + o, R + o, m, b0 + o * bps, bps); for (int i = 0; i < m; i++) { wetMix += (wT - wetMix) * .005f; L[o + i] = lerp(dl[i], L[o + i], wetMix); R[o + i] = lerp(dr[i], R[o + i], wetMix); } } }
        rack.output(db2g(outDb(eff[G_OUT])), L, R, n);
        if (hostBeat < 0) beat = b0 + n * bps;
        for (int i = 0; i < n; i++) { float a = fabsF(L[i]) > fabsF(R[i]) ? fabsF(L[i]) : fabsF(R[i]); peak = a > peak ? a : peak * .9998f; }
    }
    static double inc4(const Sample& s, float a0, float ln, float pr, float sr) { double reg = clampF(ln, .02f, 1) * (1 - a0) * s.len; return pr * s.sr / sr / reg * s.beats * ln * (1 - a0); }
};

// ---------- printing ----------
// Renders one generation of `s` through the rack into dL/dR and returns its length.
// The loop runs once unheard first, so tails wrap round and the result loops cleanly.
// pass 0 also bakes in crop, pitch and step order. drift moves the macros by a random amount per pass.
inline int printPass(Rack& rack, const State& in, const Sample& s, float* dL, float* dR, int cap, int pass, float drift, float repitch, uint32_t seed) {
    State st = in; Rng r; r.s = seed * 7919u + (uint32_t)pass * 104729u + 1; for (int i = 0; i < 10; i++) r.next();
    for (int k = 0; k < NMACRO; k++) { float d = (r.next() * 2 - 1) * drift; if (st.macro[k] > 0 && !st.mom[k]) st.macro[k] = clampF(st.macro[k] + d * .5f, 0, 1); }
    static const uint8_t loose[] = { 4, 6, 8, 9, 12, 14, 16, 17, 20, 24, 40, 56, 57 }; // tone controls only: never pitch, timing or performance effects
    for (int q : loose) { float d = (r.next() * 2 - 1) * drift; if (st.on[q / 4]) st.base[q] = clampF(st.base[q] + d * .18f, 0, 1); }
    float e[NPARAM]; st.effective(e);
    if (pass > 0) { st.resetSteps(); e[G_START] = 0; e[G_LEN] = 1; e[G_PITCH] = .5f; }
    double pr = exp2F((pitchSt(e[G_PITCH]) + repitch) / 12), reg = clampF(e[G_LEN], .02f, 1) * (1 - e[G_START]) * s.len;
    int out = (int)(reg / pr + .5); if (out > cap) out = cap; if (out < 64) return 0;
    float beats = s.beats * e[G_LEN] * (1 - e[G_START]); rack.sr = s.sr; rack.reset(); double bps = beats / out, step = 1.0 / out;
    for (int rnd = 0; rnd < 2; rnd++) for (int o = 0; o < out; o += CB) {
        float l[CB], q[CB]; int n = out - o < CB ? out - o : CB;
        for (int i = 0; i < n; i++) readLoop(s, st.steps, e[G_START], e[G_LEN], (o + i) * step, l[i], q[i]);
        rack.process(st, e, l, q, n, o * bps, bps);
        if (rnd) for (int i = 0; i < n; i++) { dL[o + i] = l[i]; dR[o + i] = q[i]; }
    }
    // effects whose timing doesn't divide into the loop leave a step at the loop point: ease both sides to meet
    for (int side = 0; side < 2; side++) { float* d = side ? dR : dL; float j = d[0] - d[out - 1]; int n = (int)(s.sr * .003f); if (fabsF(j) < .01f || out < n * 4) continue; for (int i = 0; i < n; i++) { float w = 1 - (float)i / n; w *= w * .5f; d[i] -= j * w; d[out - 1 - i] += j * w; } }
    float pk = 0; for (int i = 0; i < out; i++) { float a = fabsF(dL[i]), b = fabsF(dR[i]); if (a > pk) pk = a; if (b > pk) pk = b; }
    if (pk > 1e-5f) { float g = .89f / pk; for (int i = 0; i < out; i++) { dL[i] *= g; dR[i] *= g; } }
    return out;
}
// Imported audio: settle the beat count and soften the two ends so the loop point does not click.
inline float guessBeats(int len, float sr) { float sec = len / sr, best = 4, score = 1e9f; for (float b = 1; b <= 64; b *= 2) { float d = fabsF(log2F(b * 60 / sec / 125)); if (d < score) { score = d; best = b; } } return best; }
inline void sealEdges(float* L, float* R, int len, float sr) { int n = (int)(sr * .0015f); if (len < n * 4) return; for (int i = 0; i < n; i++) { float g = (float)i / n; L[i] *= g; R[i] *= g; L[len - 1 - i] *= g; R[len - 1 - i] *= g; } }

// ---------- built-in sources, all synthesised here ----------
constexpr int NSOURCE = 4;
inline const char* sourceName(int k) { static const char* n[] = { "Reese, 174", "Sine and noise, 174", "FM growl, 140", "808 line, 140" }; return n[k]; }
inline float saw(double p) { p -= floorD(p); return (float)(2 * p - 1); }
inline float blepSaw(double p, double inc) { p -= floorD(p); float v = (float)(2 * p - 1); if (p < inc) { float t = (float)(p / inc); v -= t + t - t * t - 1; } else if (p > 1 - inc) { float t = (float)((p - 1) / inc); v -= t * t + t + t + 1; } return v; }
inline int makeSource(int kind, float* L, float* R, int cap, float sr, float* beats) {
    static const float bp[NSOURCE] = { 174, 174, 140, 140 }; *beats = 8; float bpm = bp[kind]; int len = (int)(8 * 60 / bpm * sr); if (len > cap) len = cap; double T = len / (double)sr;
    for (int i = 0; i < len; i++) L[i] = R[i] = 0;
    auto lock = [&](double f) { return floorD(f * T + .5) / T; }; // whole cycles per loop
    Rng rn; rn.s = 4242; Svf f1, f2; 
    if (kind == 0) { double f[4] = { lock(43.65), lock(43.65) + 2 / T, lock(43.65) - 2 / T, lock(87.3) + 1 / T }; float g = gOf(2600, sr);
        for (int rd = 0; rd < 2; rd++) for (int i = 0; i < len; i++) { double t = i / (double)sr; float a = blepSaw(f[0] * t, f[0] / sr), b = blepSaw(f[1] * t + .3, f[1] / sr), c = blepSaw(f[2] * t + .6, f[2] / sr), d = blepSaw(f[3] * t, f[3] / sr) * .4f; f1.run(a * .8f + b * .75f + c * .35f + d, g, 1.2f); f2.run(a * .8f + b * .35f + c * .75f + d, g, 1.2f); L[i] = f1.lp * .32f; R[i] = f2.lp * .32f; } }
    else if (kind == 1) { double f = lock(43.65); float g = gOf(3000, sr); for (int i = 0; i < len; i++) { double t = i / (double)sr; float s = sinTurn((float)(f * t - floorD(f * t))), n1 = rn.next() * 2 - 1, n2 = rn.next() * 2 - 1; f1.run(n1, g, .9f); f2.run(n2, g, .9f); float w = .10f + .08f * sinTurn((float)(t / T * 4)); L[i] = s * .75f + f1.lp * w; R[i] = s * .75f + f2.lp * w; } }
    else if (kind == 2) { double f = lock(41.2); static const float riff[16] = { 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1 }; float a = 0; for (int i = 0; i < len; i++) { double t = i / (double)sr, st = t / T * 16; int k = (int)st; float idx = .22f + .2f * sinTurn((float)(t / T * (k < 8 ? 8 : 16)) - .25f); double q = f * t; float ph = (float)(q - floorD(q)); float m = sinTurn(ph * 3) * idx + sinTurn(ph) * .1f; float x = sinTurn(ph + m), y = sinTurn(ph + m * .93f); a += ((k < 16 ? riff[k] : 0) - a) * .004f; L[i] = x * .7f * a; R[i] = y * .7f * a; } }
    else if (kind == 3) { static const float n[8] = { 0, -99, 0, 3, -99, -2, 0, 7 }; double q = 0; float env = 0, f = 43.65f, ft = f; int last = -1; for (int i = 0; i < len; i++) { double t = i / (double)sr; int k = (int)(t / T * 8); if (k > 7) k = 7; double lo = t - k * T / 8; if (k != last) { last = k; if (n[k] > -50) { ft = 43.65f * exp2F(n[k] / 12); if (env < .05f) f = ft; env = 1; } } f += (ft - f) * .0006f; env *= 1 - 1.6f / sr; float ck = n[k] > -50 ? exp2F((float)-lo * 60) : 0; q += f * (1 + ck * 3) / sr; q -= floorD(q); float x = tanhF(sinTurn((float)q) * 1.5f) * env * .8f; float ed = (float)(T - t); if (ed < .01f) x *= ed / .01f; L[i] = R[i] = x; } }
    return len;
}

// ---------- presets ----------
struct Preset { int drums, source; const char* text; };
constexpr int NOWN = 7;
inline const Preset& ownPreset(int i) {
    static const Preset t[NOWN] = {
    {0,0,"n Neuro talker;o DNFOWIscbpr;v I0=.25 I1=.5 I2=0 I3=0 D0=.3 D1=.15 N0=.5 N1=.3 N2=.5 F0=.6 F1=.3 F3=.62 O0=.35 W0=.15 G0=.6 G2=.25;m Growl=.35 D0+.45 D1+.5 F1+.3;m Talk=.4 F0-.35 F3+.35 N1+.4;m Speed=.3 G0+.4;m Metal=0 N2+.5 D1+.4 N0+.2;m Squeeze=.3 O0+.55 O3+.2;m Weight=.3 O2+.35 G2+.3;m Wide=.2 W0+.6 W1+.35;m Drop=0 I3+1"},
    {0,0,"n Reese roller;o NDFOWscbpr;v D0=.22 N0=.42 N1=.5 N2=.3 F0=.62 F1=.15 F3=.55 O0=.25 W0=.35 G0=.1 G2=.3;m Dirt=.3 D0+.55 D1+.3;m Phase=.45 N1+.5 N2+.35;m Open=.4 F0+.35 D2+.25;m Speed=.2 G0+.5;m Glue=.3 O0+.55;m Sub=.3 G2+.45;m Wide=.3 W0+.5 W1+.2;m Air=.2 O3+.4"},
    {0,1,"n Sine smasher;o ODNDOWIscfbpr;v I0=.25 I1=.5 I2=0 I3=0 D0=.55 D1=.7 D2=.85 N0=.45 N1=.6 N2=.55 O0=.6 O1=.1 W0=.25 G0=.45 G2=.28;m Fold=.4 D0+.35 D1+.3;m Hiss=.4 O3+.4 O0+.3;m Notch=.5 N1+.4 N2+.4;m Speed=.3 G0+.45;m Centre=.4 N0+.4;m Sub=.3 G2+.4;m Wide=.3 W0+.5 W1+.3;m Drop=0 I3+1"},
    {0,2,"n Metal mouth;o CDBFOWsnpr;v C0=.5 C1=.65 C2=.35 C3=.45 D0=.4 D1=.35 B0=.62 B3=.35 F0=.68 F1=.35 F3=.68 O0=.4 G0=.6 G2=.3;m Clang=.4 C1+.3 C3+.45;m Tune=.4 C0+.5;m Shift=.3 B0+.3 B3+.3;m Bite=.4 D0+.45 D1+.4;m Speed=.3 G0+.4;m Talk=.4 F0-.3 F1+.35;m Squeeze=.3 O0+.5;m Wide=.2 W0+.5 B2+.6"},
    {0,2,"n Wobble press;o FDOWIsncbpr;v I0=.25 I1=.5 I2=0 I3=0 F0=.45 F1=.45 F3=.8 D0=.4 D1=.33 O0=.35 W0=.15 G0=.45 G2=.25;m Wob=.5 F3+.2 F1+.25;m Speed=.3 G0+.45;m Shape=0 G1+1;m Drive=.4 D0+.45 D1+.3;m Open=.3 F0+.35;m Squeeze=.3 O0+.55;m Wide=.2 W0+.5 W1+.3;m Drop=0 I3+1"},
    {0,3,"n 808 on tape;o DSOPWIncfbr;v I0=.25 I1=.5 I2=0 I3=0 D0=.3 D1=0 D2=.5 S0=.9 S1=.75 S2=.3 O0=.2 P2=.15 W0=0 W2=.6;m Warm=.4 D0+.4;m Knock=.3 P0+.45 P3+.35;m Boom=.2 P2+.5;m Grit=.2 S0-.45 S1-.35;m Fizz=0 D1+.7 D2+.4;m Glue=.3 O0+.5;m Wide=0 W0+.6 W1+.3;m Pitch=0 I3+1"},
    {0,0,"n Ghost pad;o NBFRWIsdcop;v I0=.25 I1=.5 I2=0 I3=0 N0=.55 N1=.6 B0=.56 B2=.5 B3=.5 F0=.62 F2=.2 F3=.6 R0=.8 R1=.75 R2=0 R3=.45 W0=.4 W1=.5 G0=.02;m Haze=.4 R3+.4 R1+.2;m Drift=.4 B0+.2 B3+.3;m Open=.4 F0+.35;m Swirl=.5 N1+.4 N2+.4;m Speed=0 G0+.5;m Thin=.2 F2+.6;m Wide=.5 W1+.3 W0+.3;m Drop=0 I3+1"},
    };
    return t[i];
}

// ---------- macro presets and sets, after Crate's ----------
enum { T_VERB, T_DLY, T_DFB, T_CUT, T_HP, T_STUT, T_STOP, T_CRUSH, T_DRIVE, T_GATE };
struct MTarget { int8_t k; float v; }; // v: how far it goes at full turn
struct MacroPreset { const char* name; int mom; const char* tip; MTarget t[4]; int n; };
constexpr int NMP = 18;
inline const MacroPreset& macroPreset(int i) {
    static const MacroPreset t[NMP] = {
        {"Reverb throw", 1, "Sends into a big reverb that rings on after you let go", {{T_VERB, .95f}, {T_HP, .22f}}, 2},
        {"Delay throw", 1, "Dotted echoes that keep repeating after you let go", {{T_DLY, .85f}, {T_DFB, .8f}, {T_CUT, .78f}}, 3},
        {"Beat repeat", 1, "Loops the last beat, then halves, quarters and eighths as you turn", {{T_STUT, 1}}, 1},
        {"Tape stop", 1, "Slows to a halt. Let go to drop back in", {{T_STOP, 1}}, 1},
        {"Freeze", 1, "Holds one beat and washes it into reverb", {{T_STUT, .2f}, {T_VERB, .8f}, {T_CUT, .7f}}, 3},
        {"Glitch", 1, "Fast repeats with a crushed edge", {{T_STUT, .95f}, {T_CRUSH, .5f}, {T_HP, .15f}}, 3},
        {"Filter sweep", 0, "Closes the high cut for a muffled breakdown", {{T_CUT, .12f}}, 1},
        {"Build-up", 0, "Thins the low end, adds space and a rising gate", {{T_HP, .6f}, {T_VERB, .45f}, {T_GATE, .8f}, {T_DLY, .3f}}, 4},
        {"Drop kill", 1, "Takes out the bass and kick for a moment", {{T_HP, .42f}}, 1},
        {"Gate chop", 0, "Synced sixteenth-note gate", {{T_GATE, 1}}, 1},
        {"Lo-fi crush", 0, "Bit crush with a darker top", {{T_CRUSH, .8f}, {T_CUT, .6f}}, 2},
        {"Dub echo", 0, "Echoes feeding back into themselves, darker as they go", {{T_DLY, .7f}, {T_DFB, .92f}, {T_CUT, .55f}}, 3},
        {"Grit", 0, "More drive and a little crush on everything", {{T_DRIVE, .8f}, {T_CRUSH, .3f}}, 2},
        {"Wobble", 0, "A synced gate with the filter closing in", {{T_GATE, .6f}, {T_CUT, .45f}}, 2},
        {"Half-speed", 1, "Drags everything down to half speed while held", {{T_STOP, .5f}}, 1},
        {"Rewind", 1, "Spins down into a wash of reverb", {{T_STOP, 1}, {T_VERB, .45f}, {T_HP, .15f}}, 3},
        {"Washout", 1, "Everything into reverb and echoes, thinner and darker", {{T_VERB, 1}, {T_DLY, .6f}, {T_CUT, .6f}, {T_HP, .3f}}, 4},
        {"Crunch", 0, "Bit crush with drive", {{T_CRUSH, .85f}, {T_DRIVE, .4f}}, 2} };
    return t[i];
}
inline void clearMacro(State& s, int k) { int n = 0; for (int i = 0; i < s.nMaps; i++) if (s.maps[i].macro != k) s.maps[n++] = s.maps[i]; s.nMaps = n; s.macro[k] = 0; s.mom[k] = 0; Txt(s.macroName[k], 16).s("Macro ").i(k + 1); }
// Switches a module on so that it does nothing until a macro moves it, at the end of the active chain.
inline void standby(State& s, int m) {
    if (s.on[m]) return; int at = 0, last = -1; for (int i = 0; i < NMOD; i++) { if (s.order[i] == m) at = i; if (s.on[s.order[i]]) last = i; }
    int to = at > last ? last + 1 : last; if (at < to) for (int i = at; i < to; i++) s.order[i] = s.order[i + 1]; else for (int i = at; i > to; i--) s.order[i] = s.order[i - 1];
    s.order[to] = (uint8_t)m; s.on[m] = 1; float* b = s.base + modBase(m); auto put = [&](float x, float y, float z, float w) { b[0] = x; b[1] = y; b[2] = z; b[3] = w; };
    if (m == DRIVE) put(.35f, .15f, .8f, 0); else if (m == SAMPLER) put(.52f, .3f, .6f, 0); else if (m == SPACE) put(.7f, .8f, 0, 0); else if (m == ECHO) put(.5f, .42f, .7f, 0); else if (m == GATE) put(.3f, 0, .3f, 0); else if (m == GLITCH) put(0, 0, 0, 1);
}
inline void loadMacro(State& s, int k, int which) {
    const MacroPreset& p = macroPreset(which); clearMacro(s, k); Txt(s.macroName[k], 16).s(p.name); s.mom[k] = (uint8_t)p.mom;
    static const int8_t md[] = { SPACE, ECHO, ECHO, -1, -1, GLITCH, GLITCH, SAMPLER, DRIVE, GATE };
    for (int i = 0; i < p.n; i++) { float v = p.t[i].v; int t = p.t[i].k, m = md[t]; if (m >= 0) standby(s, m); const float* b = s.base; auto to = [&](int q, float x) { s.setMap(k, q, x - b[q]); };
        switch (t) {
        case T_VERB: to(35, v); break; case T_DLY: to(55, v); break; case T_DFB: to(53, v); break; case T_CUT: s.setMap(k, G_HICUT, v - 1); break; case T_HP: s.setMap(k, G_LOCUT, v); break;
        case T_STUT: to(48, v); break; case T_STOP: to(49, v); break; case T_GATE: to(45, v > b[45] ? v : 1); break;
        case T_CRUSH: if (b[3] < .5f) to(3, v); else { s.setMap(k, 0, -.4f * v); s.setMap(k, 1, -.4f * v); } break;
        case T_DRIVE: if (b[7] < .5f) { to(7, clampF(v * 1.2f, 0, 1)); s.setMap(k, 4, .4f * v); } else { s.setMap(k, 4, .5f * v); s.setMap(k, 5, .25f * v); } break; } }
}
inline void loadMacroSet(State& s, int which) { // 0 bass music, 1 drum & bass, 2 performance
    static const uint8_t set[3][8] = { { 6, 12, 13, 2, 14, 1, 8, 0 }, { 7, 2, 5, 15, 17, 11, 8, 16 }, { 0, 1, 2, 3, 6, 7, 5, 9 } };
    for (int k = 0; k < 8; k++) clearMacro(s, k); for (int k = 0; k < 8; k++) loadMacro(s, k, set[which][k]);
}
#include "crate_chains.h"
#include "fx_presets.h"
constexpr int NPRESET = NCRATE + NOWN;
inline const Preset& preset(int i) { return i < NCRATE ? crateChain(i) : ownPreset(i - NCRATE); }
inline int presetGroup(int i) { return i < NCRATE ? chainGroup(i) : NGROUP - 1; }
inline void loadPresetState(int i, State& s) { parsePatch(preset(i).text, s); if (i < NCRATE) loadMacroSet(s, chainMacros(i)); }
// ---------- presets for one effect ----------
inline void useFxPreset(State& s, int i) { const FxPreset& q = fxPreset(i); int b = modBase(q.mod); for (int k = 0; k < modCount(q.mod); k++) s.base[b + k] = pinfo(b + k).def; const char* t = q.text; while (*t) { while (*t == ' ') t++; if (!*t) break; int k = *t >= 'a' ? *t - 'a' + 10 : *t - '0'; t += 2; float v = readF(t); if (k >= 0 && k < modCount(q.mod)) s.base[b + k] = clampF(v, 0, 1); } }
inline int whichFxPreset(const State& s, int m) { State q; for (int i = fxFirst(m); i < fxFirst(m + 1); i++) { useFxPreset(q, i); bool same = true; for (int k = modBase(m); k < modBase(m) + modCount(m); k++) if (fabsF(q.base[k] - s.base[k]) > .006f) same = false; if (same) return i; } return -1; }
// a dice roll that stays musical: one of the presets, nudged
inline void rollFx(State& s, int m, uint32_t seed) { Rng r; r.s = seed | 1; for (int i = 0; i < 8; i++) r.next(); int a = fxFirst(m), n = fxFirst(m + 1) - a; useFxPreset(s, a + (int)(r.next() * n)); for (int k = modBase(m); k < modBase(m) + modCount(m); k++) if (r.next() < .6f && !(pinfo(k).name[0] == 'M' && pinfo(k).name[1] == 'i' && pinfo(k).name[2] == 'x')) s.base[k] = clampF(s.base[k] + (r.next() - .5f) * .3f, 0, 1); }
} // namespace rp
#include "pictures.h"
#include "ir.h"
