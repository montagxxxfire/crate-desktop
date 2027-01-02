// Highlife's controls. The engine, the presets, the plug-in, the window and the browser version all read this one list.
#pragma once

namespace hil
{
struct ParamDef
{
    const char* id; const char* name; const char* group;
    float min, max, def;
    float mid;            // value at the knob's centre (0 = linear)
    const char* unit;
    const char* choices;  // "A|B|C" for a menu, nullptr for a knob
};
#define HL_WAVES  "Bright saw|Soft saw|Square|Thin pulse|Triangle|Sine|Glass|Organ|Reed|Voice|Choir|Brass|Strings|Digital|Hollow|Ring"
#define HL_STRIKE "Mallet|Plectrum|Glass|Wood|Breath|Click|Bow|Tine|Coin|Hammer"
#define HL_RATES  "Free|8 bars|4 bars|2 bars|1 bar|1/2|1/4|1/4T|1/8|1/8T|1/16|1/32"
#define HL_SHAPES "Sine|Triangle|Fall|Rise|Square|Steps|Drift"
#define HL_SRCS   "None|LFO 1|LFO 2|Movement|Velocity|Mod wheel|Key|Note random|Phrase accent|Held time"
#define HL_DESTS  "None|Pitch|A level|B level|Detune|Width|Bend A|Bend B|Strike level|Strike pitch|Brightness|Peak|Air|Drive|Crush|Chorus|Echo|Shimmer|Space|Vibrato|Noise|Volume|LFO 1 rate|LFO 2 rate"
#define HL_STEPS  "1/4|1/8|1/8T|1/16|1/16T|1/32"

#define HL_OSC(X, U, l, G, w, lev) \
 X(U##Wave, l "wav", "Wave",   G, 0,15,w,0, "", HL_WAVES) \
 X(U##Uni,  l "uni", "Voices", G, 1,7,3,0, "v", nullptr) \
 X(U##Det,  l "det", "Detune", G, 0,80,12,18, "ct", nullptr) \
 X(U##Wid,  l "wid", "Width",  G, 0,1,.7f,0, "%", nullptr) \
 X(U##Oct,  l "oct", "Octave", G, -2,3,0,0, "oct", nullptr) \
 X(U##Semi, l "sem", "Pitch",  G, -12,12,0,0, "st", nullptr) \
 X(U##Bend, l "bnd", "Bend",   G, 0,1,0,0, "%", nullptr) \
 X(U##Lev,  l "lev", "Level",  G, 0,1,lev,0, "%", nullptr)
#define HL_LFO(X, U, l, G, r, hz) \
 X(U##Shape, l "sh", "Shape", G, 0,6,0,0, "", HL_SHAPES) \
 X(U##Sync,  l "sy", "Rate",  G, 0,11,r,0, "", HL_RATES) \
 X(U##Hz,    l "hz", "Free rate", G, .02f,20,hz,2, "Hz2", nullptr) \
 X(U##Trig,  l "tr", "Start", G, 0,1,0,0, "", "Song|Note")
// one step of the phrase: which note of the chord you hold (0 rests), how long, how hard. Lengths past 8 slide into the next note
#define HL_STEP(X, N, n, l, v) X(S##N, "s" #N, "Step " #N, "Phrase", 0,12,n,0, "", nullptr) X(L##N, "g" #N, "Length " #N, "Phrase", 1,16,l,0, "", nullptr) X(V##N, "v" #N, "Force " #N, "Phrase", 0,1,v,0, "%", nullptr)

#define HL_PARAMS(X) \
 X(Mode,  "mode", "Mode",   "Voice", 0,2,2,0, "", "Mono|Legato|Poly") \
 X(Glide, "glid", "Glide",  "Voice", 0,1000,60,120, "ms", nullptr) \
 X(Pitch, "pit",  "Pitch",  "Voice", -24,24,0,0, "st", nullptr) \
 X(Oct,   "oct",  "Octave", "Voice", -2,2,0,0, "oct", nullptr) \
 X(Bend,  "bend", "Bend range", "Voice", 0,24,2,0, "st1", nullptr) \
 X(VelAmt,"vel",  "Velocity", "Voice", 0,1,.4f,0, "%", nullptr) \
 X(Vol,   "vol",  "Volume", "Voice", -36,12,0,0, "dB", nullptr) \
 HL_OSC(X, A, "a", "Wave A", 0, .8f) \
 HL_OSC(X, B, "b", "Wave B", 6, .5f) \
 X(Noise, "nois", "Noise",  "Mix", 0,1,0,0, "%", nullptr) \
 X(KType, "ktyp", "Strike", "Strike", 0,9,0,0, "", HL_STRIKE) \
 X(KHard, "khrd", "Hard",   "Strike", 0,1,.5f,0, "%", nullptr) \
 X(KPit,  "kpit", "Pitch",  "Strike", -24,36,12,0, "st", nullptr) \
 X(KRing, "krng", "Ring",   "Strike", 0,1,.35f,0, "%", nullptr) \
 X(KLev,  "klev", "Level",  "Strike", 0,1,0,0, "%", nullptr) \
 X(FType, "ftyp", "Type",   "Shine", 0,4,0,0, "", "Low 24|Low 12|Band|High|Vowel") \
 X(Cut,   "fcut", "Brightness", "Shine", 60,18000,4200,1600, "Hz", nullptr) \
 X(Res,   "fres", "Peak",   "Shine", 0,1,.12f,0, "%", nullptr) \
 X(FEnv,  "fenv", "Movement", "Shine", -1,1,.2f,0, "%", nullptr) \
 X(Track, "ftrk", "Follows keys", "Shine", 0,1,.5f,0, "%", nullptr) \
 X(AirF,  "airf", "Air from", "Shine", 2000,12000,6000,5000, "Hz", nullptr) \
 X(AirA,  "aira", "Air",    "Shine", 0,1,0,0, "%", nullptr) \
 X(Atk,   "atk",  "Attack", "Shape", 0,4000,2,150, "ms", nullptr) \
 X(Dec,   "dec",  "Decay",  "Shape", 10,8000,900,700, "ms", nullptr) \
 X(Sus,   "sus",  "Sustain","Shape", 0,1,.6f,0, "%", nullptr) \
 X(Rel,   "rel",  "Release","Shape", 10,8000,250,500, "ms", nullptr) \
 X(EAtk,  "eatk", "Attack", "Movement", 0,4000,1,150, "ms", nullptr) \
 X(EDec,  "edec", "Decay",  "Movement", 10,8000,350,400, "ms", nullptr) \
 X(ESus,  "esus", "Sustain","Movement", 0,1,0,0, "%", nullptr) \
 X(ERel,  "erel", "Release","Movement", 10,8000,250,500, "ms", nullptr) \
 X(Vib,   "vib",  "Vibrato","Hands", 0,1,0,0, "%", nullptr) \
 X(VibR,  "vibr", "Vibrato speed", "Hands", .5f,12,5.4f,4, "Hz2", nullptr) \
 X(VibD,  "vibd", "Vibrato waits", "Hands", 0,2000,350,400, "ms", nullptr) \
 X(Scoop, "scop", "Scoop",  "Hands", -12,12,0,0, "st", nullptr) \
 X(ScoopT,"sctm", "Scoop time", "Hands", 5,600,60,90, "ms", nullptr) \
 X(Harm,  "harm", "Harmony", "Hands", 0,7,0,0, "", "Off|Third above|Third below|Sixth|Fifth|Octave|Fourth|Two octaves") \
 X(KeyR,  "keyr", "Key",    "Hands", 0,11,9,0, "", "C|C#|D|D#|E|F|F#|G|G#|A|A#|B") \
 X(Scale, "scal", "Scale",  "Hands", 0,1,1,0, "", "Major|Minor") \
 HL_LFO(X, L1, "l1", "LFO 1", 8, 3) \
 HL_LFO(X, L2, "l2", "LFO 2", 4, .4f) \
 X(Shim,  "shim", "Shimmer","Effects", 0,1,0,0, "%", nullptr) \
 X(Echo,  "echo", "Echo",   "Effects", 0,1,0,0, "%", nullptr) \
 X(EchoT, "echt", "Echo time", "Effects", 0,7,3,0, "", "1/16|1/8T|1/8|1/8D|1/4|1/4D|1/2|1 bar") \
 X(EchoF, "echf", "Echo repeats", "Effects", 0,.92f,.4f,0, "%", nullptr) \
 X(Chor,  "chor", "Chorus", "Effects", 0,1,.15f,0, "%", nullptr) \
 X(ChorR, "chrt", "Chorus speed", "Effects", .05f,5,.6f,.8f, "Hz2", nullptr) \
 X(Driv,  "driv", "Drive",  "Effects", 0,1,0,0, "%", nullptr) \
 X(DrivT, "drvt", "Drive type", "Effects", 0,2,0,0, "", "Warm|Hard|Fold") \
 X(Crsh,  "crsh", "Crush",  "Effects", 0,1,0,0, "%", nullptr) \
 X(CrshR, "crsr", "Crush rate", "Effects", 1500,24000,11000,8000, "Hz", nullptr) \
 X(Duck,  "duck", "Duck",   "Effects", 0,1,0,0, "%", nullptr) \
 X(DuckR, "dckr", "Duck every", "Effects", 0,3,1,0, "", "1/8|1/4|1/2|1 bar") \
 X(Spac,  "spac", "Space",  "Effects", 0,1,.2f,0, "%", nullptr) \
 X(SpacS, "spsz", "Space size", "Effects", 0,1,.45f,0, "%", nullptr) \
 X(LoCut, "locu", "Low cut","Effects", 20,1000,90,160, "Hz", nullptr) \
 X(Phr,   "phr",  "Phrase", "Phrase", 0,1,0,0, "", "Off|On") \
 X(PRate, "prat", "Step",   "Phrase", 0,5,3,0, "", HL_STEPS) \
 X(PLen,  "plen", "Steps",  "Phrase", 1,16,16,0, "n", nullptr) \
 X(PSwing,"pswg", "Swing",  "Phrase", 0,1,0,0, "%", nullptr) \
 X(PGate, "pgat", "Gate",   "Phrase", .1f,1.5f,.85f,0, "%", nullptr) \
 X(PTrig, "ptrg", "Start",  "Phrase", 0,1,1,0, "", "Song|Key") \
 X(PLatch,"plat", "Hold",   "Phrase", 0,1,0,0, "", "Off|On") \
 HL_STEP(X, 1, 1,1,1) HL_STEP(X, 2, 2,1,.6f) HL_STEP(X, 3, 3,1,.8f) HL_STEP(X, 4, 4,1,.6f) HL_STEP(X, 5, 5,1,.9f) HL_STEP(X, 6, 4,1,.6f) HL_STEP(X, 7, 3,1,.8f) HL_STEP(X, 8, 2,1,.6f) \
 HL_STEP(X, 9, 1,1,1) HL_STEP(X, 10, 2,1,.6f) HL_STEP(X, 11, 3,1,.8f) HL_STEP(X, 12, 4,1,.6f) HL_STEP(X, 13, 5,1,.9f) HL_STEP(X, 14, 6,1,.6f) HL_STEP(X, 15, 5,1,.8f) HL_STEP(X, 16, 4,1,.6f)

enum Param
{
#define X(e, ...) P_##e,
    HL_PARAMS(X)
#undef X
    P_Mod1                                  // eight rows of source, target, amount
};
constexpr int NumMods = 8, NumParams = P_Mod1 + NumMods * 3, NumMacros = 8, NumWaves = 16, NumStrikes = 10, Steps = 16, OscStride = P_BWave - P_AWave, Rows = 12;
#define HL_M(N) { "x" #N "s", "Source", "Mod " #N, 0,9,0,0, "", HL_SRCS }, { "x" #N "d", "Goes to", "Mod " #N, 0,23,0,0, "", HL_DESTS }, { "x" #N "a", "Amount", "Mod " #N, -1,1,0,0, "%", nullptr },
inline const ParamDef kParams[NumParams] = {
#define X(e, ...) { __VA_ARGS__ },
    HL_PARAMS(X)
#undef X
    HL_M(1) HL_M(2) HL_M(3) HL_M(4) HL_M(5) HL_M(6) HL_M(7) HL_M(8)
};
constexpr int NumDests = 24;
inline const int kDest[NumDests] = { -1, P_Pitch, P_ALev, P_BLev, P_ADet, P_AWid, P_ABend, P_BBend, P_KLev, P_KPit, P_Cut, P_Res, P_AirA, P_Driv, P_Crsh, P_Chor, P_Echo, P_Shim, P_Spac, P_Vib, P_Noise, P_Vol, P_L1Hz, P_L2Hz };
enum Src { S_None, S_L1, S_L2, S_Env, S_Vel, S_Wheel, S_Key, S_Rand, S_Acc, S_Held, NumSrcs };
inline int destOf (int p) { for (int i = 1; i < NumDests; ++i) if (kDest[i] == p) return i; return 0; }
inline bool isPhraseStep (int p) { return p >= P_S1 && p <= P_V16; }
inline bool isStepped (int p) { return kParams[p].choices != nullptr || p == P_Oct || p == P_Bend || p == P_AUni || p == P_BUni || p == P_AOct || p == P_BOct || p == P_ASemi || p == P_BSemi || p == P_PLen || (isPhraseStep (p) && (p - P_S1) % 3 != 2); }
} // namespace hil
