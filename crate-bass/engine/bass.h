// Crate Dubplate engine. One header, no dependencies, no allocation.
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
enum { SAMPLER, DRIVE, NOTCH, COMB, FILTER, SHIFT, SQUASH, PUNCH, SPACE, WIDTH, PHASE, GATE, GLITCH, ECHO, FILTER2, PITCH, NMOD };
enum { G_RATE = NMOD * 4, G_SHAPE, G_SUB, G_BLEND, G_PITCH, G_OUT, G_START, G_LEN, G_LOCUT, G_HICUT, G_SUBLEV, G_SUBSAT, G_SUBOCT, NPARAM };
constexpr int NMACRO = 8, NSTEP = 16, MAXMAP = 64;
constexpr const char* MODKEY = "SDNCFBOPRWATLEVIGU"; // patch-text letter per module, G = global, U = sub
inline const char* moduleName(int m) {
    static const char* n[] = { "Sampler", "Drive", "Notch", "Comb", "Filter", "Shift", "Squash", "Punch", "Space", "Width", "Phase", "Gate", "Glitch", "Echo", "Filter 2", "Pitch", "Global" };
    return n[m];
}
// Crate's effect groups: Tone, Space, Movement, Dirt, Glitch, Pitch
inline int moduleGroup(int m) { static const uint8_t g[] = { 3, 3, 2, 2, 0, 5, 0, 0, 1, 2, 3, 4, 4, 1, 0, 5 }; return g[m]; }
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
        {"Sub level", .6667f}, {"Warmth", 0}, {"Sub octave", 0} };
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
constexpr int NGATE = 8;
constexpr int NDIV = 11;
inline float divBeats(float v, int* idx = 0) {
    static const float d[NDIV] = { 8, 4, 3, 2, 1, .75f, .5f, 1 / 3.f, .25f, 1 / 6.f, .125f };
    int i = (int)(clampF(v, 0, .9999f) * NDIV); if (idx) *idx = i; return d[i];
}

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
    case 44: { static const char* a[] = { "1/4", "1/8", "1/16", "1/32", "Gallop", "3-3-2", "Pump", "Broken" }; t.s(a[(int)(clampF(v, 0, .999f) * NGATE)]); break; }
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
    default: fPct(t, v);
    }
}

// ---------- patch state ----------
struct Map { int macro, param; float depth; };
struct Step { int8_t src, rev, mute, reps; };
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

    void init() {
        Txt(name, 32).s("Init");
        for (int p = 0; p < NPARAM; p++) base[p] = pinfo(p).def;
        for (int m = 0; m < NMOD; m++) { on[m] = 0; order[m] = (uint8_t)m; }
        for (int k = 0; k < NMACRO; k++) { macro[k] = 0; mom[k] = 0; Txt(macroName[k], 16).s("Macro ").i(k + 1); }
        nMaps = 0; resetSteps();
    }
    void resetSteps() { for (int i = 0; i < NSTEP; i++) steps[i] = { (int8_t)i, 0, 0, 1 }; }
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
inline int keyOf(char c) { if (c >= 'a' && c <= 'z') c -= 32; for (int i = 0; MODKEY[i]; i++) if (MODKEY[i] == c) return i; return -1; }
inline float readF(const char*& s) {
    float sg = 1, v = 0; if (*s == '-') { sg = -1; s++; } else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    if (*s == '.') { s++; for (float k = .1f; *s >= '0' && *s <= '9'; k *= .1f) v += k * (*s++ - '0'); }
    return sg * v;
}
inline bool parsePatch(const char* s, State& st) {
    st.init(); int mac = 0; bool any = false;
    auto param = [&](const char*& q) { int m = keyOf(*q); if (m < 0 || q[1] < '0' || q[1] > '9') return -1; int k = q[1] - '0', p = m > NMOD ? G_SUBLEV + k : m * 4 + k; if (k > (m > NMOD ? 2 : m == NMOD ? 9 : 3)) return -1; q += 2; return p; };
    while (*s) {
        while (*s == ' ' || *s == ';' || *s == '\n' || *s == '\r') s++;
        char c = *s; if (!c) break; s++; while (*s == ' ') s++;
        auto end = [&] { return !*s || *s == ';' || *s == '\n'; };
        if (c == 'n') { Txt t(st.name, 32); while (!end()) t.ch(*s++); any = true; }
        else if (c == 'o') {
            bool used[NMOD] = {}; int n = 0; any = true;
            for (; !end(); s++) { int m = keyOf(*s); if (m >= 0 && m < NMOD && !used[m]) { used[m] = true; st.order[n++] = (uint8_t)m; st.on[m] = *s < 'a'; } }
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
        } else while (!end()) s++;
    }
    return any;
}
inline void token(Txt& t, int p) { int m = p >= G_SUBLEV ? NMOD + 1 : p / 4 > NMOD ? NMOD : p / 4; t.ch(MODKEY[m]).i(p - (m > NMOD ? G_SUBLEV : m * 4)); }
inline int writePatch(const State& st, char* out, int cap) {
    Txt t(out, cap); t.s("n ").s(st.name).s("\no ");
    for (int i = 0; i < NMOD; i++) { char c = MODKEY[st.order[i]]; t.ch(st.on[st.order[i]] ? c : char(c + 32)); }
    t.s("\nv");
    for (int p = 0; p < NPARAM; p++) if (fabsF(st.base[p] - pinfo(p).def) > .0004f) { t.ch(' '); token(t, p); t.ch('=').f(st.base[p], 3); }
    for (int k = 0; k < NMACRO; k++) {
        t.s("\nm "); if (st.mom[k]) t.ch('!'); t.s(st.macroName[k]).ch('=').f(st.macro[k], 3);
        for (int i = 0; i < st.nMaps; i++) if (st.maps[i].macro == k) { t.ch(' '); token(t, st.maps[i].param); if (st.maps[i].depth >= 0) t.ch('+'); t.f(st.maps[i].depth, 3); }
    }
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
struct Rack {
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
    double cBeat = 0, cBps = 0; const float* tgt = 0;
    Split sub[2]; float subMix = 0; float dcx[2] = {}, dcy[2] = {}; float lim = 1;

    // Cleared in place: a temporary Rack is over 600 KB, too big for a plugin thread's stack.
    void reset() {
        float s = sr; unsigned char* b = (unsigned char*)this; for (unsigned i = 0; i < sizeof(Rack); i++) b[i] = 0;
        sr = s; fresh = true; sFlip = dip = dGain = pg = lim = gRate = gt[0] = gt[1] = 1; og[0] = og[1] = og[2] = 1; poleMsG = .001f;
    }

    static float lfoAt(double beats, float div, float shape) {
        double q = beats / div; float p = (float)(q - floorD(q)); int s = (int)(clampF(shape, 0, .999f) * 5);
        switch (s) { case 0: return sinTurn(p); case 1: return 1 - 2 * p; case 2: return 2 * p - 1; case 3: return p < .5f ? 1.f : -1.f; default: return hash01((int)floorD(q) + 77) * 2 - 1; }
    }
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
        const float* p = e + m * 4; float* ch[2] = { L, R };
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
            int k = (int)(clampF(p[0], 0, .999f) * NGATE); float co = poleMs(lerp(.6f, 40, p[2] * p[2]), sr);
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
        case WIDTH: {
            float d = p[0], w = p[1] * 2, g = gOf(20 + p[2] * 380, sr), tr = db2g(bip(p[3]) * 12), md = lfoSlow * d * .0011f * sr, base = .009f * sr;
            for (int i = 0; i < n; i++) { float lo[2], hi[2]; for (int c = 0; c < 2; c++) wm[c].run(ch[c][i], g, lo[c], hi[c]);
                wd[0].push(hi[0]); wd[1].push(hi[1]); wT += (md - wT) * .002f; float a = wd[0].at(base + wT), b = wd[1].at(base * 1.31f - wT);
                hi[0] += a * d * .7f; hi[1] += b * d * .7f; float mid = (hi[0] + hi[1]) * .5f, si = (hi[0] - hi[1]) * .5f * w, l = (lo[0] + lo[1]) * .5f;
                L[i] = (l + mid + si) * tr; R[i] = (l + mid - si) * tr; } break; }
        }
    }
    Rng nz; float pr2[2][2] = {}; float poleMsG = .001f, lfoSlow = 0, wT = 0;

    // beat0: song position in beats at the first sample; bps: beats per sample
    void process(const State& st, const float* target, float* L, float* R, int total, double beat0, double bps) {
        float sm = 1 - exp2F(-1.4427f * CB / (.008f * sr)); poleMsG = poleMs(30, sr);
        if (fresh) { for (int p = 0; p < NPARAM; p++) e[p] = target[p]; for (int m = 0; m < NMOD; m++) { en[m] = st.on[m]; ord[m] = st.order[m]; } }
        for (int m = 0; m < NMOD; m++) if (ord[m] != st.order[m]) { for (int j = 0; j < NMOD; j++) ord[j] = st.order[j]; dip = 0; break; }
        for (int o = 0; o < total; o += CB) {
            int n = total - o < CB ? total - o : CB; float *l = L + o, *r = R + o; double bt = beat0 + o * bps; cBeat = bt; cBps = bps > 1e-9 ? bps : 1e-9; tgt = target;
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
    s.order[to] = (uint8_t)m; s.on[m] = 1; float* b = s.base + m * 4; auto put = [&](float x, float y, float z, float w) { b[0] = x; b[1] = y; b[2] = z; b[3] = w; };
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
constexpr int NPRESET = NCRATE + NOWN;
inline const Preset& preset(int i) { return i < NCRATE ? crateChain(i) : ownPreset(i - NCRATE); }
inline int presetGroup(int i) { return i < NBASS ? 0 : i < NCRATE ? 1 : 2; }
inline const char* groupName(int g) { static const char* n[] = { "Bass music", "Drum & bass", "Originals" }; return n[g]; }
inline void loadPresetState(int i, State& s) { parsePatch(preset(i).text, s); if (i < NCRATE) loadMacroSet(s, i < NBASS ? 0 : 1); }
} // namespace rp
