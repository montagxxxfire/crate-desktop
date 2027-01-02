// Clatter - a percussion designer. Eight pads, each built from a struck object, a tone, a noise and a sample of your own, with a loop
// maker, auto pan, an echo with an object inside it, and a room. No framework and no allocation while it plays, so the plug-in and
// Crate's own page run the same code.
#pragma once
#ifdef CL_WASM
extern "C" { double sin (double); double cos (double); double tan (double); double exp (double); double pow (double, double); }
#else
 #include <cmath>
#endif
namespace cl
{
constexpr float kPi = 3.14159265f, kTau = 2 * kPi; constexpr int Pads = 8, Steps = 32, Modes = 16, Macros = 8, MaxBlock = 64;
inline float clampf (float v, float a, float b) { return v < a ? a : v > b ? b : v; } inline int clampi (int v, int a, int b) { return v < a ? a : v > b ? b : v; } inline float absf (float v) { return __builtin_fabsf (v); } inline float minf (float a, float b) { return a < b ? a : b; } inline float maxf (float a, float b) { return a > b ? a : b; } inline float root (float x) { return __builtin_sqrtf (x); }
inline float sn (float x) { return (float) ::sin ((double) x); } inline float cs (float x) { return (float) ::cos ((double) x); } inline float ex (float x) { return (float) ::exp ((double) x); } inline float pw (float a, float b) { return a <= 0 ? 0 : (float) ::pow ((double) a, (double) b); } inline float hzOf (float n) { return 440 * (float) ::pow (2.0, (double) (n - 69) / 12); } inline float mix (float a, float b, float t) { return a + (b - a) * t; } inline double flo (double x) { return __builtin_floor (x); }
inline float soft (float x) { x = clampf (x, -3, 3); return x * (27 + x * x) / (27 + 9 * x * x); }
struct Rng { unsigned s = 1; unsigned bits() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float f() { return (float) (bits() >> 8) * (1.0f / 16777216); } float n() { return f() * 2 - 1; } }; inline Rng seeded (unsigned a) { Rng r; r.s = a * 2654435761u + 12345u; if (! r.s) r.s = 7; for (int i = 0; i < 4; ++i) r.bits(); return r; }
struct Svf { float a = 0, b = 0, k = 1, a1 = 0, a2 = 0, a3 = 0; void set (float f, float q, float sr) { const float g = (float) ::tan ((double) (kPi * clampf (f, 15, sr * 0.45f) / sr)); k = 1 / q; a1 = 1 / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2; } void run (float x, float& lo, float& bp, float& hi) { const float v3 = x - b, v1 = a1 * a + a2 * v3, v2 = b + a2 * a + a3 * v3; a = 2 * v1 - a; b = 2 * v2 - b; lo = v2; bp = k * v1; hi = x - k * v1 - v2; } };

// ---- what each pad is made of
enum { OLev, OKind, OTune, ORing, OMat, OPos, OHard, OWarp, OBend, OBendT,  TLev, TWave, TTune, TDrop, TDropT, TDecay, TFm, TInto,  NLev, NKind, NTone, NWidth, NAtt, NDecay, NHits, NGap, NInto,  SLev, STune, SStart, SDecay, SRev, SInto,  Cut, Res, FType, Drive, Snap,  Level, Pan, APan, ARate, AShape, Echo, Room, Choke, Loose, NP };
struct Par { const char* id; const char* name; float lo, hi, def; };
static const Par kPar[NP] = {
    { "olev", "Object", 0, 1, 0.8f }, { "okind", "Kind", 0, 9, 0 }, { "otune", "Pitch", 24, 96, 60 }, { "oring", "Ring", 0, 1, 0.4f }, { "omat", "Material", 0, 1, 0.5f }, { "opos", "Where it's hit", 0, 1, 0.35f }, { "ohard", "Hardness", 0, 1, 0.5f }, { "owarp", "Stretch", -1, 1, 0 }, { "obend", "Bend", -1, 1, 0 }, { "obent", "Bend time", 0, 1, 0.3f },
    { "tlev", "Tone", 0, 1, 0 }, { "twave", "Wave", 0, 5, 0 }, { "ttune", "Pitch", 24, 108, 60 }, { "tdrop", "Drop", -24, 60, 12 }, { "tdropt", "Drop time", 0, 1, 0.3f }, { "tdec", "Length", 0, 1, 0.35f }, { "tfm", "Ripple", 0, 1, 0 }, { "tinto", "Through the object", 0, 1, 0 },
    { "nlev", "Noise", 0, 1, 0 }, { "nkind", "Kind", 0, 6, 0 }, { "ntone", "Color", 0, 1, 0.6f }, { "nwide", "Width", 0, 1, 0.6f }, { "natt", "Attack", 0, 1, 0 }, { "ndec", "Length", 0, 1, 0.3f }, { "nhits", "Hits", 1, 8, 1 }, { "ngap", "Gap", 0, 1, 0.3f }, { "ninto", "Through the object", 0, 1, 0 },
    { "slev", "Sample", 0, 1, 0 }, { "stune", "Pitch", -24, 24, 0 }, { "sstart", "Start", 0, 0.95f, 0 }, { "sdec", "Length", 0, 1, 1 }, { "srev", "Backwards", 0, 1, 0 }, { "sinto", "Through the object", 0, 1, 0 },
    { "cut", "Filter", 0, 1, 1 }, { "res", "Resonance", 0, 1, 0.1f }, { "ftype", "Filter type", 0, 2, 0 }, { "drive", "Dirt", 0, 1, 0 }, { "snap", "Snap", 0, 1, 0 },
    { "level", "Level", 0, 1.5f, 0.8f }, { "pan", "Pan", -1, 1, 0 }, { "apan", "Auto pan", 0, 1, 0 }, { "arate", "Speed", 0, 9, 4 }, { "ashape", "Path", 0, 5, 0 }, { "echo", "Echo", 0, 1, 0 }, { "room", "Room", 0, 1, 0.12f }, { "choke", "Choke group", 0, 4, 0 }, { "loose", "Loose", 0, 1, 0.15f } };
static const char* const kKind[10] = { "Skin", "Wood", "Metal", "Glass", "Tube", "Plate", "Bowl", "String", "Box", "Bell" };
static const char* const kWave[6] = { "Sine", "Triangle", "Saw", "Square", "Metal", "Pluck" }; static const char* const kNoise[7] = { "White", "Dark", "Crackle", "Shaker", "Breath", "Rust", "Digital" };
static const char* const kPath[6] = { "Swing", "Straight", "Left, right", "Anywhere", "Around you", "Flutter" };
static const char* const kRate[10] = { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/4 triplet", "1/8", "1/8 triplet", "1/16", "1/32" }; static const float kBeat[10] = { 16, 8, 4, 2, 1, 2.0f / 3, 0.5f, 1.0f / 3, 0.25f, 0.125f };
// ---- what they all share
enum { ETime, EFeed, ETone, EObj, EKind, ETune, ESwing, ELev, RSize, RDark, RLev, Glue, Dirt, Width, NG };
static const Par kGlo[NG] = { { "etime", "Echo time", 0, 9, 6 }, { "efeed", "Repeats", 0, 0.95f, 0.45f }, { "etone", "Echo tone", 0, 1, 0.6f }, { "eobj", "Object in the echo", 0, 1, 0.3f }, { "ekind", "Object", 0, 9, 1 }, { "etune", "Its pitch", 24, 96, 62 }, { "eswing", "Side to side", 0, 1, 0.7f }, { "elev", "Echo level", 0, 1, 0.6f }, { "rsize", "Room size", 0, 1, 0.4f }, { "rdark", "Room tone", 0, 1, 0.5f }, { "rlev", "Room level", 0, 1, 0.6f }, { "glue", "Glue", 0, 1, 0.25f }, { "dirt", "Dirt", 0, 1, 0 }, { "width", "Width", 0, 1, 0.7f } };
static const char* const kMacro[Macros] = { "Tune", "Ring", "Mallet", "Dirt", "Motion", "Echo", "Space", "Loose" }; static const char* const kMacroTip[Macros] = { "Every pad up or down, an octave each way", "From dead to ringing", "From fingertips to steel", "Grit on everything", "Everything starts to travel", "More of the echo", "More of the room", "Timing, pitch and strength drift like a player" };

enum { StOpen, StMuted, StSlap, StTip }; static const char* const kStroke[4] = { "Open", "Muted", "Slap", "Tip" };      // how the hand lands. On a shaker: forward, back, hard, barely
struct Step { unsigned char vel = 0, roll = 1, chance = 100; signed char pitch = 0; unsigned char art = 0; };
struct Pattern { Step s[Pads][Steps]; unsigned char len[Pads] = { 16, 16, 16, 16, 16, 16, 16, 16 }; int rate = 1; float swing = 0; unsigned seed = 1; };      // rate: 0 eighths, 1 sixteenths, 2 sixteenth triplets, 3 thirty-seconds
static const float kStep[4] = { 0.5f, 0.25f, 1.0f / 6, 0.125f };
struct State { float v[Pads][NP]; float g[NG]; float m[Macros]; float trim[Pads]; float body[Pads] = {}; float rec[3] = {}; char name[Pads][24]; unsigned char mute = 0, solo = 0; bool song = false; Pattern p; State() { for (auto& q : v) for (int i = 0; i < NP; ++i) q[i] = kPar[i].def; for (int i = 0; i < NG; ++i) g[i] = kGlo[i].def; for (int i = 0; i < Macros; ++i) m[i] = i < 3 ? 0.5f : 0; for (float& q : trim) q = 1; for (auto& q : name) for (char& c : q) c = 0; } };
// rec: how it was recorded. Speed in semitones, as if the tape were played faster or slower; tape; an old sampler
struct Sample { const float* l = nullptr; const float* r = nullptr; int n = 0; float rate = 44100; };

// how long the loop is before every lane comes round together, in whole bars. Never more than eight
inline int loopBeats (const Pattern& p) { const auto gcd = [] (int a, int b) { while (b) { const int c = a % b; a = b; b = c; } return a; }; int l = 1; for (int i = 0; i < Pads; ++i) { bool any = false; for (int k = 0; k < p.len[i]; ++k) any = any || p.s[i][k].vel; if (! any) continue; const int n = p.len[i]; l = l / gcd (l, n) * n; if (l > 4096) break; } const double b = l * (double) kStep[clampi (p.rate, 0, 3)]; int bars = 1; while (bars < 8 && (bars * 4 < b - 0.01 || (b < 32 && ((long long) (bars * 4 / b * 1000 + 0.5)) % 1000 > 3))) ++bars; return bars * 4; }

// how the parts of an object ring, against its lowest note
static const float kModes[10][Modes] = {
    { 1, 1.594f, 2.136f, 2.296f, 2.653f, 2.918f, 3.156f, 3.501f, 3.6f, 3.652f, 4.06f, 4.154f, 4.48f, 4.832f, 4.903f, 5.131f }, { 1, 3.984f, 10.668f, 17.979f, 23.679f, 33.642f, 2.03f, 5.6f, 7.9f, 13.1f, 15.2f, 20.3f, 27.5f, 30.1f, 38.2f, 44.0f },
    { 1, 2.756f, 5.404f, 8.933f, 13.345f, 18.638f, 24.81f, 31.87f, 1.004f, 2.771f, 5.43f, 8.97f, 13.4f, 18.7f, 24.9f, 32.0f }, { 1, 2.32f, 4.25f, 6.63f, 9.38f, 12.22f, 15.4f, 18.9f, 1.006f, 2.335f, 4.28f, 6.67f, 9.43f, 12.3f, 15.5f, 19.1f },
    { 1, 3.01f, 5.04f, 7.09f, 9.16f, 11.25f, 13.4f, 15.5f, 1.997f, 4.02f, 6.06f, 8.12f, 10.2f, 12.3f, 14.4f, 16.6f }, { 1, 1.66f, 2.2f, 2.71f, 3.28f, 3.72f, 4.34f, 4.96f, 5.31f, 6.02f, 6.7f, 7.25f, 8.1f, 8.84f, 9.9f, 11.2f },
    { 1, 2.77f, 5.18f, 8.16f, 11.66f, 15.64f, 19.99f, 24.7f, 1.0035f, 2.779f, 5.196f, 8.184f, 11.69f, 15.68f, 20.04f, 24.8f }, { 1, 2.001f, 3.005f, 4.012f, 5.023f, 6.04f, 7.063f, 8.094f, 9.134f, 10.18f, 11.24f, 12.31f, 13.4f, 14.5f, 15.6f, 16.8f },
    { 1, 1.5f, 1.98f, 2.44f, 2.77f, 3.1f, 3.6f, 4.15f, 4.7f, 5.3f, 6.1f, 6.9f, 7.7f, 8.9f, 10.1f, 11.6f }, { 0.5f, 1, 1.183f, 1.506f, 2, 2.514f, 2.662f, 3.011f, 4.166f, 5.433f, 6.796f, 8.215f, 9.7f, 11.2f, 12.9f, 14.6f } };
static const float kRingOf[10] = { 0.55f, 0.35f, 1.5f, 1.1f, 0.5f, 1.2f, 2.2f, 1.2f, 0.3f, 2.0f }; static const float kDamp[10] = { 0.9f, 1.25f, 0.55f, 0.75f, 0.8f, 0.7f, 0.65f, 0.7f, 1.1f, 0.75f };
inline float ringSecs (float ring, int kind) { return 0.02f * pw (300, ring) * kRingOf[kind]; }
inline float modeRatio (int kind, int m, float warp) { const float r = kModes[kind][m]; return warp == 0 ? r : pw (r, 1 + warp * 0.55f); }
inline float modeTime (float t60, float ratio, int kind, float mat) { return t60 * pw (ratio < 1 ? 1 : ratio, -kDamp[kind] * (2.1f - 1.8f * mat)); }
inline float modeGain (int kind, int m, float ratio, float pos, float hard) { const int k = kind == 2 || kind == 3 || kind == 6 ? m % 8 : m; const float at = 0.06f + 0.44f * pos, shape = absf (sn ((float) (k + 1) * kPi * at)); return (0.12f + 0.88f * shape) * pw (ratio < 1 ? 1 : ratio, -(1.5f - 1.15f * hard)) * (kind == 2 || kind == 3 || kind == 6 ? (m < 8 ? 0.75f : 0.45f) : 1); }

struct Object
{
    float re[Modes] = {}, im[Modes] = {}, c[Modes] = {}, s[Modes] = {}, r[Modes] = {}, a[Modes] = {}, w[Modes] = {}; int n = 0; float sr = 44100, norm = 1;
    void clear() { for (int i = 0; i < Modes; ++i) re[i] = im[i] = 0; }
    void set (int kind, float hz, float t60, float mat, float pos, float hard, float warp, float rate) { sr = rate; n = 0; float e = 0; for (int m = 0; m < Modes; ++m) { const float q = modeRatio (kind, m, warp), f = hz * q; if (f > sr * 0.44f || f < 16) continue; w[n] = f; r[n] = ex (-6.9078f / (maxf (0.004f, modeTime (t60, q, kind, mat)) * sr)); a[n] = modeGain (kind, m, q, pos, hard); e += a[n] * a[n]; ++n; } norm = e > 0 ? 1 / root (e) : 0; bend (1); }
    void bend (float k) { for (int i = 0; i < n; ++i) { const float f = minf (w[i] * k, sr * 0.45f) * kTau / sr; c[i] = cs (f) * r[i]; s[i] = sn (f) * r[i]; } }
    void run (const float* in, float* out, int len) { for (int i = 0; i < n; ++i) { float x = re[i], y = im[i]; const float cc = c[i], ss = s[i], g = a[i] * norm; for (int k = 0; k < len; ++k) { const float q = x * cc - y * ss + in[k]; y = x * ss + y * cc; x = q; out[k] += y * g; } re[i] = absf (x) < 1e-12f ? 0 : x; im[i] = absf (y) < 1e-12f ? 0 : y; } }
};

// one hit of one pad
struct Voice
{
    bool on = false; int pad = 0, age = 0, wait = 0, end = 0; float p[NP] = {}, vel = 1, gain = 1, sr = 44100, semis = 0, fade = 1, fadeBy = 0, loud = 0; Object ob; Svf nf, nf2, fl, b1, b2; float body = 0, bEnv = 0, bMul = 0, bPh = 0, bHz = 0; Rng rng; float ph = 0, fmph = 0, mph[6] = {}, pink = 0, brown = 0, hold = 0, holdN = 0, grain = 0, gphase = 0; double sp = 0; float mal = 0, side = 0, dropK = 0, dropT = 1, tEnv = 0, tMul = 1, nEnv = 0, nMul = 1, bendK = 0, bendT = 1, sEnv = 1, sMul = 1, hz = 440; float into = 0.3f; int malN = 1, natt = 1, gap = 1, hits = 1; float ks[1024] = {}; int kn = 2, ki = 0;
    static float secs (float v) { return 0.006f * pw (700, v); }
    void start (int which, const float* q, float v, float extra, float rate, unsigned seed, int delay, float sideAt)
    {
        on = true; pad = which; age = 0; wait = delay; sr = rate; vel = v; semis = extra; fade = 1; fadeBy = 0; side = sideAt; loud = 0; for (int i = 0; i < NP; ++i) p[i] = q[i]; rng = seeded (seed); const float ls = p[Loose]; semis += rng.n() * ls * 0.7f; vel *= 1 - rng.f() * ls * 0.35f; wait += (int) (rng.f() * ls * 0.008f * sr); gain = 0.25f + 0.75f * vel * vel;
        const int kind = clampi ((int) (p[OKind] + 0.5f), 0, 9); const float hard = clampf (p[OHard] * (0.55f + 0.45f * vel) + rng.n() * ls * 0.08f, 0, 1), pos = clampf (p[OPos] + rng.n() * ls * 0.12f, 0, 1); ob.clear(); ob.set (kind, hzOf (p[OTune] + semis), ringSecs (p[ORing], kind), p[OMat], pos, hard, p[OWarp], sr); into = 1.3f / root (1 + 260 * ringSecs (p[ORing], kind)); malN = 1 + (int) (sr * 0.006f * pw (0.03f, hard)); { const float q = (ob.n > 0 ? ob.w[0] : 200) * (float) malN / sr, z = absf (1 - 4 * q * q), h = z < 0.05f ? 0.785f : absf (cs (kPi * q)) / z; mal = p[OLev] * 1.15f / (float) malN / maxf (0.22f, h); } bendK = p[OBend] * (p[OBend] > 0 ? 14 : 10) * vel; bendT = secs (p[OBendT]) * sr;
        hz = hzOf (p[TTune] + semis); dropK = p[TDrop]; dropT = secs (p[TDropT]) * 0.35f * sr; tEnv = 1; tMul = ex (-1 / (secs (p[TDecay]) * 0.45f * sr)); ph = 0; fmph = 0; for (float& m : mph) m = rng.f(); if ((int) (p[TWave] + 0.5f) == 5) { kn = clampi ((int) (sr / hz), 2, 1023); ki = 0; for (int i = 0; i < kn; ++i) ks[i] = rng.n(); }
        nf.a = nf.b = nf2.a = nf2.b = fl.a = fl.b = b1.a = b1.b = b2.a = b2.b = 0; { const float f0 = ob.n > 0 ? ob.w[0] : hzOf (p[OTune] + semis); b1.set (clampf (f0 * 1.7f, 220, 1400), 1.4f, sr); b2.set (clampf (1500 + 2600 * hard, 1200, 5200), 0.8f, sr); bEnv = 1; bMul = ex (-1 / ((0.010f + 0.014f * (1 - hard)) * sr)); bPh = 0; bHz = clampf (f0 * 0.5f, 45, 260); } const float f = 90 * pw (170, p[NTone]), wd = 0.55f + 9 * (1 - p[NWidth]) * (1 - p[NWidth]); nf.set (f, wd, sr); nf2.set (f * 0.5f, 0.7f, sr); hits = clampi ((int) (p[NHits] + 0.5f), 1, 8); gap = (int) ((0.004f + 0.09f * p[NGap] * p[NGap]) * sr); natt = 1 + (int) (secs (p[NAtt]) * 0.25f * (p[NAtt] > 0.01f ? 1 : 0) * sr); nEnv = 0; nMul = ex (-1 / (secs (p[NDecay]) * 0.4f * sr)); pink = brown = hold = holdN = 0; grain = 0;
        sp = 0; sEnv = 1; sMul = p[SDecay] > 0.985f ? 1 : ex (-1 / (secs (p[SDecay]) * 0.5f * sr)); end = (int) (sr * 14);
    }
    float noise (int kind)
    {
        const float w = rng.n(); switch (kind)
        {
            case 1: brown += (w - brown) * 0.08f; return brown * 4.2f + w * 0.08f; case 2: return rng.f() < 90 / sr * (1 + 6 * nEnv) ? (rng.f() < 0.5f ? -4.0f : 4.0f) * (0.4f + rng.f()) : 0;
            case 3: { if (rng.f() < 2600 / sr) grain += 0.5f + rng.f(); grain *= 1 - 900 / sr; return w * grain * 1.5f; } case 4: pink += (w - pink) * 0.35f; gphase += 5.5f / sr; return pink * (1.6f + 0.8f * sn (gphase * kTau)) ;
            case 5: { float q = 0; static const float F[4] = { 2473, 3391, 4519, 6131 }; for (int i = 0; i < 4; ++i) { mph[i] += F[i] * (0.6f + 0.8f * p[NTone]) / sr; if (mph[i] >= 1) mph[i] -= 1; q += mph[i] < 0.5f ? 1.0f : -1.0f; } return q * 0.3f + q * w * 0.3f; } case 6: holdN -= 1; if (holdN <= 0) { holdN = sr / (700 + 9000 * p[NTone] * p[NTone]); hold = rng.f() < 0.5f ? -1.0f : 1.0f; } return hold; default: return w;
        }
    }
    // mono, into o. Returns false when it's finished
    bool run (float* o, int n, const Sample& sm)
    {
        float in[MaxBlock], dry[MaxBlock]; for (int i = 0; i < n; ++i) in[i] = dry[i] = o[i] = 0; int a = 0; if (wait > 0) { a = wait < n ? wait : n; wait -= a; if (a >= n) return true; }
        const int wave = (int) (p[TWave] + 0.5f), nk = (int) (p[NKind] + 0.5f); const float tl = p[TLev] * 0.9f, nl = p[NLev], sl = p[SLev] * 0.9f, ti = p[TInto], ni = p[NInto], si = p[SInto];
        if (bendK != 0) ob.bend (pw (2, bendK * ex (-(float) age / bendT) / 12)); const float dropNow = pw (2, dropK * ex (-(float) age / maxf (1, dropT)) / 12), dropNext = pw (2, dropK * ex (-(float) (age + n) / maxf (1, dropT)) / 12);
        for (int i = a; i < n; ++i)
        {
            const int t = age + i - a; if (t < malN && p[OLev] > 0) { const float q = sn (kPi * ((float) t + 0.5f) / (float) malN); in[i] += mal * q * (1 + 0.25f * rng.n() * p[OHard]); }
            if (tl > 0 && tEnv > 1e-5f)
            {
                const float f = hz * mix (dropNow, dropNext, (float) (i - a) / (float) (n - a)), d = f / sr; fmph += d * 1.4142f * (1 + 2.5f * p[TFm]); if (fmph >= 1) fmph -= (float) (int) fmph; const float fm = p[TFm] > 0 ? sn (fmph * kTau) * p[TFm] * p[TFm] * 1.3f * tEnv : 0; ph += d; if (ph >= 1) ph -= (float) (int) ph; float q = ph + fm; q -= (float) flo ((double) q); float y = 0;
                switch (wave) { case 0: y = sn (q * kTau); break; case 1: y = 4 * absf (q - 0.5f) - 1; break; case 2: y = (2 * q - 1) * 0.7f; break; case 3: y = soft (sn (q * kTau) * 6) * 0.65f; break; case 4: { static const float M[6] = { 1, 1.483f, 1.8f, 2.55f, 2.63f, 3.9f }; for (int j = 0; j < 6; ++j) { mph[j] += d * M[j]; if (mph[j] >= 1) mph[j] -= (float) (int) mph[j]; y += mph[j] < 0.5f ? 0.2f : -0.2f; } y += fm * y; break; } default: { y = ks[ki] * 1.2f; const int j = ki + 1 >= kn ? 0 : ki + 1; ks[ki] = (ks[ki] + ks[j]) * (0.4985f - 0.03f * (1 - p[TDecay])); ki = j; } }
                if (t < 24) y *= (float) t / 24; y *= tEnv * tl; if (wave != 5) tEnv *= tMul; else tEnv *= 1 - (1 - tMul) * 0.4f; in[i] += y * ti * into; dry[i] += y * (1 - ti);
            }
            if (nl > 0) { const int hit = t / gap; const int in_ = hit < hits - 1 ? t % gap : t - gap * (hits - 1); const bool last = hit >= hits - 1; if (in_ == 0) nEnv = last ? 1.0f : 0.55f + 0.35f * rng.f(); if (nEnv > 1e-5f) { float lo, bp, hi; nf.run (noise (nk), lo, bp, hi); const float w = p[NWidth]; float y = mix (bp * 1.7f, p[NTone] > 0.5f ? hi + bp : lo + bp, w * w); y *= nEnv * (in_ < natt ? (float) in_ / (float) natt : 1) * nl * 0.8f; if (in_ >= natt || ! last) nEnv *= last ? nMul : ex (-4.0f / (float) gap); in[i] += y * ni * into; dry[i] += y * (1 - ni); } }
            if (sl > 0 && sm.n > 8) { const double len = sm.n - 2, at = (double) p[SStart] * len + sp; if (at < len) { const double z = p[SRev] > 0.5f ? len - at : at; const int k = (int) z; const float f = (float) (z - k); float y = mix (sm.l[k] + sm.r[k], sm.l[k + 1] + sm.r[k + 1], f) * 0.5f * sEnv * sl; if (t < 16) y *= (float) t / 16; sEnv *= sMul; sp += (double) (sm.rate / sr) * (double) pw (2, (p[STune] + semis) / 12); in[i] += y * si * into; dry[i] += y * (1 - si); } }
        }
        ob.run (in + a, o + a, n - a);
        // the shell, the air in it, and the hand itself: what a drum does besides its notes
        if (body > 0.001f && bEnv > 1e-4f) for (int i = a; i < n; ++i) { const int t = age + i - a; float lo, bp, hi, lo2, bp2, hi2; const float x = rng.n() * bEnv * (t < 20 ? (float) t / 20 : 1); b1.run (x, lo, bp, hi); b2.run (x, lo2, bp2, hi2); bPh += bHz / sr; if (bPh >= 1) bPh -= 1; o[i] += body * (bp * 1.5f + bp2 * 0.55f + sn (bPh * kTau) * root (bEnv) * 0.35f * (t < 40 ? (float) t / 40 : 1)); bEnv *= bMul; }
        age += n - a; float pk = 0; const float dv = p[Drive], dg = 1 + dv * dv * 22, dn = 1 / (dv > 0.001f ? maxf (soft (dg * 0.5f) / 0.5f * 0.85f, 1) : 1), snp = p[Snap]; const bool filt = ((int) (p[FType] + 0.5f) != 0) || p[Cut] < 0.995f; const int ft = (int) (p[FType] + 0.5f); if (filt) fl.set (40 * pw (500, p[Cut]), 0.55f + 9 * p[Res] * p[Res], sr);
        for (int i = a; i < n; ++i) { float y = o[i] + dry[i]; const int t = age - (n - a) + i - a; if (snp > 0 && t < (int) (sr * 0.02f)) y *= 1 + snp * 2.2f * ex (-(float) t / (0.004f * sr)); if (filt) { float lo, bp, hi; fl.run (y, lo, bp, hi); y = ft == 0 ? lo : ft == 1 ? bp * 1.4f : hi; } if (dv > 0.001f) y = soft (y * dg) * dn; fade += fadeBy; if (fade <= 0) { fade = 0; on = false; } y *= gain * fade; o[i] = y; pk = maxf (pk, absf (y)); }
        loud = maxf (pk, loud * 0.995f); if (age > (int) (sr * 0.12f) && pk < 2e-5f && age > gap * hits + natt && ! (sl > 0 && sm.n > 8 && (double) p[SStart] * (sm.n - 2) + sp < sm.n - 2 && sEnv > 1e-4f)) on = false; if (age > end) on = false; return on;
    }
    void stop (float s) { fadeBy = -1 / (s * sr); }
};

struct RoomT { static constexpr int Size = 8192; float d[8][Size] = {}; int len[8] = {}, w = 0; float lp[8] = {}, g[8] = {}, damp = 0.4f; void set (float size, float dark, float sr) { static const int L[8] = { 687, 853, 1009, 1213, 1433, 1657, 1913, 2203 }; const float k = sr / 44100 * (0.45f + 1.6f * size), secs = 0.18f * pw (22, size); for (int i = 0; i < 8; ++i) { len[i] = clampi ((int) ((float) L[i] * k), 16, Size - 1); g[i] = pw (10, -3.0f * (float) len[i] / sr / secs); } damp = 0.15f + 0.7f * (1 - dark); }
    void run (float l, float r, float& ol, float& orr) { float x[8], s = 0; for (int i = 0; i < 8; ++i) { x[i] = d[i][(w - len[i]) & (Size - 1)]; lp[i] += (x[i] - lp[i]) * (1 - damp); x[i] = lp[i] * g[i]; s += x[i]; } s *= 0.25f; for (int i = 0; i < 8; ++i) d[i][w] = x[i] - s + (i & 1 ? r : l); w = (w + 1) & (Size - 1); ol = x[0] - x[2] + x[4] - x[6]; orr = x[1] - x[3] + x[5] - x[7]; } void clear() { for (auto& q : d) for (float& x : q) x = 0; for (float& x : lp) x = 0; } };

// how the sound moves, at a moment in the song: left to right, and for the last ones, how near
inline void travel (int shape, float turns, float hit, float& x, float& near_) { near_ = 1; turns -= (float) flo ((double) turns); switch (shape) { case 0: x = sn (turns * kTau); break; case 1: x = turns < 0.5f ? 4 * turns - 1 : 3 - 4 * turns; break; case 2: x = turns < 0.5f ? -1.0f : 1.0f; break; case 3: x = hit; break; case 4: x = sn (turns * kTau); near_ = 0.5f + 0.5f * cs (turns * kTau); break; default: x = sn (turns * kTau) * (0.5f + 0.5f * sn (turns * kTau * 5)); } }

class Engine
{
public:
    static constexpr int Voices = 24, Delay = 1 << 18; State s; Sample sample[Pads]; float sr = 44100; double bpm = 120, beat = 0; bool playing = false; float meter[Pads] = {}, hitAt[Pads] = {}, panAt[Pads] = {}; int stepAt[Pads] = {}; unsigned count = 1; Voice v[Voices]; float* dl = nullptr; float* dr = nullptr;      // dl and dr: Delay floats each, given by whoever owns this
    void prepare (float rate, float* a, float* b) { sr = rate; dl = a; dr = b; reset(); } void reset() { for (auto& x : v) x.on = false; if (dl != nullptr) for (int i = 0; i < Delay; ++i) dl[i] = dr[i] = 0; rm.clear(); dw = 0; eo[0].clear(); eo[1].clear(); env = 0; lp[0] = lp[1] = 0; sig = -1; last = 0; }
    float par (int pad, int i) const
    {
        float x = s.v[pad][i]; const float* m = s.m; const float sp = s.rec[0]; if (sp != 0) switch (i) { case OTune: case TTune: case STune: x += sp; break; case ORing: x = clampf (x - sp * 0.01013f, 0, 1); break; case TDecay: case NDecay: x = clampf (x - sp * 0.0088f, 0, 1); break; case NTone: x = clampf (x + sp * 0.01125f, 0, 1); break; default: break; } switch (i)
        {
            case OTune: case TTune: return x + (m[0] - 0.5f) * 24; case STune: return x + (m[0] - 0.5f) * 24; case ORing: case TDecay: case NDecay: return clampf (x + (m[1] - 0.5f) * 0.7f, 0, 1); case OHard: return clampf (x + (m[2] - 0.5f), 0, 1); case Cut: return m[2] < 0.5f && s.v[pad][FType] < 0.5f ? x * (0.55f + 0.9f * m[2]) : x;
            case Drive: return clampf (x + m[3] * 0.6f, 0, 1); case APan: return clampf (x + m[4] * (pad == 0 ? 0.25f : 0.5f + 0.07f * (float) pad), 0, 1); case ARate: return m[4] > 0 && s.v[pad][APan] < 0.01f ? (float) (2 + (pad * 5) % 7) : x; case AShape: return m[4] > 0 && s.v[pad][APan] < 0.01f ? (float) ((pad * 3) % 6) : x; case Echo: return clampf (x + m[5] * 0.6f, 0, 1); case cl::Room: return clampf (x + m[6] * 0.7f, 0, 1); case Loose: return clampf (x + m[7] * 0.9f, 0, 1); default: return x;
        }
    }
    bool heard (int pad) const { return s.solo ? (s.solo >> pad) & 1 : ! ((s.mute >> pad) & 1); }
    void hit (int pad, float vel, float semis = 0, int delay = 0, unsigned seed = 0, int art = 0)
    {
        if (pad < 0 || pad >= Pads || ! heard (pad)) return; float q[NP]; for (int i = 0; i < NP; ++i) q[i] = par (pad, i);
        if (art > 0) { const bool dry = q[OLev] < 0.1f && q[NInto] < 0.3f; const auto up = [&] (int i, float d) { q[i] = clampf (q[i] + d, kPar[i].lo, kPar[i].hi); }; if (dry) { if (art == StMuted) { up (NDecay, -0.07f); up (NTone, -0.07f); up (NAtt, 0.08f); vel *= 0.8f; } else if (art == StSlap) { up (NDecay, 0.05f); up (NTone, 0.05f); up (NAtt, -0.1f); } else { up (NDecay, -0.05f); vel *= 0.55f; } } else if (art == StMuted) { up (ORing, -0.27f); up (OHard, -0.1f); q[OPos] = mix (q[OPos], 0.45f, 0.7f); up (TDecay, -0.15f); up (NDecay, -0.05f); } else if (art == StSlap) { up (ORing, -0.1f); up (OHard, 0.35f); up (OMat, 0.3f); q[OPos] = mix (q[OPos], 0.9f, 0.8f); up (Snap, 0.25f); up (NLev, 0.22f); up (NTone, 0.12f); up (OTune, 0.4f); } else { up (ORing, -0.18f); up (OHard, -0.08f); q[OPos] = mix (q[OPos], 0.7f, 0.5f); vel *= 0.62f; } }
        const int ch = (int) (q[Choke] + 0.5f); Voice* to = nullptr; int mine = 0; Voice* oldest = nullptr; for (auto& x : v) { if (! x.on) { if (to == nullptr) to = &x; continue; } if (x.pad == pad) { ++mine; if (oldest == nullptr || x.age > oldest->age) oldest = &x; } else if (ch > 0 && (int) (x.p[Choke] + 0.5f) == ch && x.wait <= 0) x.stop (0.012f); } if (mine >= 4 && oldest != nullptr) oldest->stop (0.006f); if (to == nullptr) { to = &v[0]; for (auto& x : v) if (x.loud < to->loud) to = &x; }
        ++count; const unsigned sd = seed ? seed : count * 7919u; Rng r = seeded (sd ^ 0x55aau); to->body = s.body[pad] * (art == StSlap ? 1.25f : 1); to->start (pad, q, clampf (vel, 0.02f, 1), semis, sr, sd, delay, r.n()); hitAt[pad] = vel;
    }
    void stopAll() { for (auto& x : v) if (x.on) x.stop (0.02f); }
    // the loop, between two moments in beats. Everything lands on its own sample
    void loop (double a, double b, int n)
    {
        const Pattern& P = s.p; const double w = kStep[clampi (P.rate, 0, 3)]; const float ls = s.m[7];
        for (int pad = 0; pad < Pads; ++pad)
        {
            const int L = clampi (P.len[pad], 1, Steps); for (double k = flo (a / w) - 1; k * w < b + w; k += 1)
            {
                if (k < 0) continue; const long long K = (long long) k; const int i = (int) (K % L); const double at = k * w + ((K & 1) ? P.swing * w * 0.66 : 0); const Step& q = P.s[pad][i]; if (at >= a && at < b) stepAt[pad] = i; if (q.vel == 0) continue; const unsigned sd = (unsigned) (K * 131 + pad * 7717) ^ (P.seed * 2654435761u); Rng r = seeded (sd); if (q.chance < 100 && r.f() * 100 >= (float) q.chance) continue;
                const int R = clampi (q.roll, 1, 6); for (int j = 0; j < R; ++j) { const double t = at + w * j / R; if (t < a || t >= b) continue; const float u = (float) q.vel / 127 * (R > 1 ? 0.6f + 0.4f * (float) (j + 1) / (float) R : 1) * (1 - ls * 0.25f * r.f()); hit (pad, u, q.pitch, clampi ((int) ((t - a) / (b - a) * n), 0, n - 1), sd + (unsigned) j * 977u + 1, q.art); }
            }
        }
    }
    // adds nothing: writes n samples. beat is where the song is at the start, and it moves on by itself
    void process (float* L, float* R, int n) { while (n > 0) { const int m = n < MaxBlock ? n : MaxBlock; block (L, R, m); L += m; R += m; n -= m; } }
private:
    void block (float* L, float* R, int n)
    {
        const double b1 = beat + n * bpm / 60 / sr; if (playing) loop (beat, b1, n); float el[MaxBlock], er[MaxBlock], rl[MaxBlock], rr[MaxBlock], o[MaxBlock]; for (int i = 0; i < n; ++i) L[i] = R[i] = el[i] = er[i] = rl[i] = rr[i] = 0; for (float& x : meter) x *= 0.985f;
        for (auto& x : v)
        {
            if (! x.on) continue; const float was = x.loud; x.run (o, n, sample[x.pad]); (void) was; const int pad = x.pad; const float amt = par (pad, APan), lv = par (pad, Level) * s.trim[pad], e = par (pad, Echo), r = par (pad, cl::Room); float px = clampf (par (pad, cl::Pan), -1, 1), near_ = 1; if (amt > 0.001f) { float q, z; travel ((int) (par (pad, AShape) + 0.5f), (float) (beat / kBeat[clampi ((int) (par (pad, ARate) + 0.5f), 0, 9)]), x.side, q, z); px = clampf (px + q * amt, -1, 1); near_ = 1 - (1 - z) * amt * 0.65f; } panAt[pad] = px;
            const float an = (px + 1) * kPi * 0.25f, gl = cs (an) * 1.25f * lv * near_, gr = sn (an) * 1.25f * lv * near_; float& a0 = pg[&x - v][0]; float& a1 = pg[&x - v][1]; if (x.age <= n) { a0 = gl; a1 = gr; } const float s0 = (gl - a0) / (float) n, s1 = (gr - a1) / (float) n; for (int i = 0; i < n; ++i) { a0 += s0; a1 += s1; const float l = o[i] * a0, q = o[i] * a1; L[i] += l; R[i] += q; el[i] += l * e; er[i] += q * e; rl[i] += l * r; rr[i] += q * r; } meter[pad] = maxf (meter[pad], x.loud * lv);
        }
        // the echo, with an object inside it
        const float* g = s.g; const int kind = clampi ((int) (g[EKind] + 0.5f), 0, 9); const float key = g[ETune] + (float) kind * 1000 + g[EObj] + g[RSize] * 7 + g[RDark] * 13 + (s.m[0] - 0.5f) * 24; if (key != sig) { sig = key; const float hz = hzOf (g[ETune] + (s.m[0] - 0.5f) * 24); eo[0].set (kind, hz, 0.16f, 0.55f, 0.3f, 0.5f, 0, sr); eo[1].set (kind, hz * 1.006f, 0.16f, 0.55f, 0.42f, 0.5f, 0, sr); rm.set (g[RSize], g[RDark], sr); for (int z = 0; z < 2; ++z) { float pk = 1e-6f; for (int i = 0; i < eo[z].n; ++i) pk = maxf (pk, eo[z].a[i] * eo[z].norm / (2 * (1 - eo[z].r[i]))); eg[z] = 0.9f / pk; } }
        float wl[MaxBlock], wr[MaxBlock], ol[MaxBlock], orr[MaxBlock]; const float want = (float) minf ((float) (Delay - 70), (float) (kBeat[clampi ((int) (g[ETime] + 0.5f), 0, 9)] * 60 / bpm * sr)); if (len == 0 || want != goal) { goal = want; if (len == 0) len = want; } const float fb = g[EFeed], tone = 1 - ex (-kTau * 300 * pw (45, g[ETone]) / sr), sw = g[ESwing], ob = g[EObj];
        for (int i = 0; i < n; ++i) { len += (goal - len) * 0.0006f; const float q = len; const int k = (int) q; const float f = q - (float) k; const auto rd = [&] (const float* d) { return mix (d[(dw - k) & (Delay - 1)], d[(dw - k - 1) & (Delay - 1)], f); }; float a = rd (dl), b = rd (dr); lp[0] += (a - lp[0]) * tone; lp[1] += (b - lp[1]) * tone; wl[i] = lp[0]; wr[i] = lp[1]; ol[i] = orr[i] = 0; const float x = el[i], y = er[i], mid = (x + y) * 0.5f; dl[dw] = mix (x, mid * 1.2f, sw); dr[dw] = mix (y, 0, sw); back[0][i] = 0; dw = (dw + 1) & (Delay - 1); }
        if (ob > 0.001f) { float il[MaxBlock], ir[MaxBlock]; for (int i = 0; i < n; ++i) { il[i] = wl[i] * eg[0]; ir[i] = wr[i] * eg[1]; } eo[0].run (il, ol, n); eo[1].run (ir, orr, n); }
        for (int i = 0; i < n; ++i) { float a = mix (wl[i], ol[i], ob), b = mix (wr[i], orr[i], ob); const int at = (dw - n + i) & (Delay - 1); dl[at] += soft (mix (a, b, sw) * fb); dr[at] += soft (mix (b, a, sw) * fb); a += ol[i] * ob * 2.2f; b += orr[i] * ob * 2.2f; L[i] += a * g[ELev]; R[i] += b * g[ELev]; rl[i] += a * 0.12f; rr[i] += b * 0.12f; float p, q; rm.run (rl[i], rr[i], p, q); L[i] += p * g[RLev] * 0.5f; R[i] += q * g[RLev] * 0.5f; }
        // how it was recorded: an old sampler's rate and bits, then tape
        if (s.rec[2] > 0.01f) { const float q = s.rec[2], rate = mix (1, 11000 / sr, pw (q, 0.5f)), bits = pw (2, 15 - 8 * q); for (int i = 0; i < n; ++i) { hp += rate; if (hp >= 1) { hp -= 1; hh[0] = (float) flo ((double) (L[i] * bits + 0.5f)) / bits; hh[1] = (float) flo ((double) (R[i] * bits + 0.5f)) / bits; } L[i] = hh[0]; R[i] = hh[1]; } }
        if (s.rec[1] > 0.01f) { const float q = s.rec[1], k1 = 1 - ex (-kTau * mix (17000, 5200, q) / sr), dr = 1 + 5 * q * q, dn = 1 / root (dr); for (int i = 0; i < n; ++i) { float l = soft (L[i] * dr) * dn, r = soft (R[i] * dr) * dn; tp[0] += (l - tp[0]) * k1; tp[1] += (r - tp[1]) * k1; bm[0] += (tp[0] - bm[0]) * 0.012f; bm[1] += (tp[1] - bm[1]) * 0.012f; L[i] = tp[0] + bm[0] * 0.5f * q; R[i] = tp[1] + bm[1] * 0.5f * q; } }
        // the end of the line
        const float gl = g[Glue], dt = clampf (g[Dirt] + s.m[3] * 0.4f, 0, 1), dg = 1 + dt * dt * 9, wd = g[Width] * 1.43f, ac = 1 - ex (-1 / (0.004f * sr)), rc = 1 - ex (-1 / (0.12f * sr)), up = 1 + gl * 0.9f;
        for (int i = 0; i < n; ++i) { float m = (L[i] + R[i]) * 0.5f, d = (L[i] - R[i]) * 0.5f * wd; float l = m + d, r = m - d; const float pk = maxf (absf (l), absf (r)); env += (pk - env) * (pk > env ? ac : rc); const float over_ = env > 0.28f ? pw (env / 0.28f, -0.62f * gl) : 1; l *= over_ * up; r *= over_ * up; if (dt > 0.001f) { l = soft (l * dg) / root (dg); r = soft (r * dg) / root (dg); } const auto lim = [] (float x) { const float a = absf (x); if (a < 0.7f) return x; const float y = 0.7f + 0.28f * (1 - ex (-(a - 0.7f) / 0.28f)); return x < 0 ? -y : y; }; L[i] = lim (l); R[i] = lim (r); }
        beat = b1;
    }
    RoomT rm; Object eo[2]; float pg[Voices][2] = {}, eg[2] = {}, lp[2] = {}, len = 0, goal = 0, env = 0, sig = -1, last = 0, back[1][MaxBlock]; int dw = 0; float hp = 0, hh[2] = {}, tp[2] = {}, bm[2] = {};
};
} // namespace cl
