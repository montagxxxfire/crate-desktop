// Longlight's controls. The engine, the presets, the plug-in, the window and the browser version all read this one list.
#pragma once

namespace high
{
struct ParamDef
{
    const char* id; const char* name; const char* group;
    float min, max, def;
    float mid;            // value at the knob's centre (0 = linear)
    const char* unit;
    const char* choices;  // "A|B|C" for a menu, nullptr for a knob
};
#define HI_MATS   "Saw|Square|Triangle|Sine|Strings|Brass|Organ|Flute|Reed|Choir ah|Choir oo|Whisper|Glass|Bell|Gong|Ice|Bowed metal|Wine glass|Harmonium|Hollow pipe|Kalimba|Swarm|Radio|Whale|Deep sea|Aurora|Rust|Insect|Cathedral|Dust|Piano|Electric piano|Clav|Guitar|Harpsichord|Vibraphone|Pulse|Sync"
#define HI_AIR    "Breath|Wind|Rain|Sparkle|Crackle|Radio|Ghost choir|Undertow"
#define HI_RATES  "Free|32 bars|16 bars|8 bars|4 bars|2 bars|1 bar|1/2|1/4|1/8|1/8T|1/16"
#define HI_JRATES "32 bars|16 bars|8 bars|4 bars|2 bars|1 bar|1/2"
#define HI_SHAPES "Sine|Triangle|Fall|Rise|Square|Steps|Drift"
#define HI_SRCS   "None|Journey|LFO 1|LFO 2|Wander|Envelope|Velocity|Mod wheel|Key|Note random"
#define HI_DESTS  "None|Morph|Pitch|Cutoff|Peak|Spread|Width|Sub|Air|Air tone|Air density|Tape|Ensemble|Resonance|Echo|Hall|Shimmer|Volume|LFO 1 rate|LFO 2 rate"
#define HI_KEYS   "C|C#|D|D#|E|F|F#|G|G#|A|A#|B"
#define HI_ONEKEY "Off|Octave|Power|Triad|Open|Sus|Seventh|Ninth|Add 9|Wide"
#define HI_CHORDS "Unison|Octaves|Fifths|Minor|Major|Suspended|Cluster|Bell"

#define HI_LFO(X, U, l, G, r, hz) \
 X(U##Shape, l "sh", "Shape", G, 0,6,0,0, "", HI_SHAPES) \
 X(U##Sync,  l "sy", "Rate",  G, 0,11,r,0, "", HI_RATES) \
 X(U##Hz,    l "hz", "Free rate", G, .01f,12,hz,.6f, "Hz2", nullptr)

#define HI_PARAMS(X) \
 X(Mode,  "mode", "Mode",   "Voice", 0,2,2,0, "", "Mono|Legato|Poly") \
 X(Glide, "glid", "Glide",  "Voice", 0,3000,80,300, "ms", nullptr) \
 X(Pitch, "pit",  "Pitch",  "Voice", -24,24,0,0, "st", nullptr) \
 X(Oct,   "oct",  "Octave", "Voice", -2,2,0,0, "oct", nullptr) \
 X(Bend,  "bend", "Bend range", "Voice", 0,24,2,0, "st1", nullptr) \
 X(VelAmt,"vel",  "Velocity", "Voice", 0,1,.35f,0, "%", nullptr) \
 X(Vol,   "vol",  "Volume", "Voice", -36,12,0,0, "dB", nullptr) \
 X(MatA,  "mata", "From",   "Sound", 0,37,4,0, "", HI_MATS) \
 X(MatB,  "matb", "To",     "Sound", 0,37,9,0, "", HI_MATS) \
 X(Morph, "mrph", "Morph",  "Sound", 0,1,0,0, "%", nullptr) \
 X(Blur,  "blur", "Blur",   "Sound", 0,1,.35f,0, "%", nullptr) \
 X(Strch, "strc", "Stretch","Sound", -1,1,0,0, "%", nullptr) \
 X(Layers,"lay",  "Layers", "Sound", 1,4,2,0, "n", nullptr) \
 X(Spread,"sprd", "Spread", "Sound", 0,60,9,14, "ct", nullptr) \
 X(Width, "wid",  "Width",  "Sound", 0,1,.8f,0, "%", nullptr) \
 X(Sub,   "sub",  "Sub",    "Sound", 0,1,0,0, "%", nullptr) \
 X(AirT,  "airt", "Air",    "Air", 0,7,0,0, "", HI_AIR) \
 X(AirL,  "airl", "Level",  "Air", 0,1,0,0, "%", nullptr) \
 X(AirC,  "airc", "Tone",   "Air", 0,1,.5f,0, "%", nullptr) \
 X(AirD,  "aird", "Density","Air", 0,1,.5f,0, "%", nullptr) \
 X(FType, "ftyp", "Type",   "Filter", 0,4,0,0, "", "Low 24|Low 12|Band|High|Vowel") \
 X(Cut,   "fcut", "Cutoff", "Filter", 30,18000,6000,1000, "Hz", nullptr) \
 X(Res,   "fres", "Peak",   "Filter", 0,1,.08f,0, "%", nullptr) \
 X(Track, "ftrk", "Key track", "Filter", 0,1,.3f,0, "%", nullptr) \
 X(FEnv,  "fenv", "Envelope","Filter", -1,1,0,0, "%", nullptr) \
 X(Atk,   "atk",  "Attack", "Shape", 0,12000,900,900, "ms", nullptr) \
 X(Dec,   "dec",  "Decay",  "Shape", 10,12000,2500,1500, "ms", nullptr) \
 X(Sus,   "sus",  "Sustain","Shape", 0,1,.9f,0, "%", nullptr) \
 X(Rel,   "rel",  "Release","Shape", 10,16000,2200,2000, "ms", nullptr) \
 X(J1, "j1", "Point 1", "Journey", 0,1,0,0, "%", nullptr) X(J2, "j2", "Point 2", "Journey", 0,1,.3f,0, "%", nullptr) \
 X(J3, "j3", "Point 3", "Journey", 0,1,.7f,0, "%", nullptr) X(J4, "j4", "Point 4", "Journey", 0,1,1,0, "%", nullptr) \
 X(J5, "j5", "Point 5", "Journey", 0,1,.8f,0, "%", nullptr) X(J6, "j6", "Point 6", "Journey", 0,1,.5f,0, "%", nullptr) \
 X(J7, "j7", "Point 7", "Journey", 0,1,.25f,0, "%", nullptr) X(J8, "j8", "Point 8", "Journey", 0,1,.1f,0, "%", nullptr) \
 X(JLen,  "jlen", "Length",  "Journey", 0,6,2,0, "", HI_JRATES) \
 X(JMode, "jmod", "Travel",  "Journey", 0,2,1,0, "", "Once|Round and round|There and back") \
 X(JTrig, "jtrg", "Start",   "Journey", 0,1,1,0, "", "Song|Note") \
 X(JAmt,  "jamt", "Moves Morph", "Journey", 0,1,.8f,0, "%", nullptr) \
 X(JSmo,  "jsmo", "Curve",   "Journey", 0,1,1,0, "%", nullptr) \
 HI_LFO(X, L1, "l1", "LFO 1", 0, .12f) \
 HI_LFO(X, L2, "l2", "LFO 2", 0, .31f) \
 X(WRate, "wrat", "Wander",  "Wander", .02f,8,.25f,.5f, "Hz2", nullptr) \
 X(Tape,  "tape", "Tape",    "Space", 0,1,.1f,0, "%", nullptr) \
 X(Ens,   "ens",  "Ensemble","Space", 0,1,.25f,0, "%", nullptr) \
 X(EnsR,  "ensr", "Rate",    "Space", .05f,4,.45f,.6f, "Hz2", nullptr) \
 X(Str,   "str",  "Resonance", "Space", 0,1,0,0, "%", nullptr) \
 X(StrC,  "strc2","Tuned to","Space", 0,7,2,0, "", HI_CHORDS) \
 X(StrD,  "strd", "Ring",    "Space", 0,1,.6f,0, "%", nullptr) \
 X(Echo,  "echo", "Echo",    "Space", 0,1,0,0, "%", nullptr) \
 X(EchoT, "echt", "Time",    "Space", 0,7,4,0, "", "1/16|1/8T|1/8|1/8D|1/4|1/4D|1/2|1 bar") \
 X(EchoF, "echf", "Repeats", "Space", 0,.95f,.45f,0, "%", nullptr) \
 X(Hall,  "hall", "Hall",    "Space", 0,1,.4f,0, "%", nullptr) \
 X(HallS, "hals", "Size",    "Space", 0,1,.6f,0, "%", nullptr) \
 X(Shim,  "shim", "Shimmer", "Space", 0,1,0,0, "%", nullptr) \
 X(HallD, "hald", "Darkness","Space", 0,1,.4f,0, "%", nullptr) \
 X(Freeze,"frz",  "Freeze",  "Space", 0,1,0,0, "", "Off|On") \
 X(LoCut, "locu", "Low cut", "Space", 20,600,35,120, "Hz", nullptr) \
 X(Chord, "chrd", "One-key chord", "Play", 0,9,0,0, "", HI_ONEKEY) \
 X(KeyR,  "keyr", "Key",    "Play", 0,11,9,0, "", HI_KEYS) \
 X(Scale, "scal", "Scale",  "Play", 0,1,1,0, "", "Major|Minor") \
 X(Strum, "strm", "Strum",  "Play", 0,300,0,60, "ms", nullptr) \
 X(Pump,  "pump", "Pump",   "Play", 0,1,0,0, "%", nullptr) \
 X(PumpR, "pmpr", "Every",  "Play", 0,3,1,0, "", "1/8|1/4|1/2|1 bar")

enum Param
{
#define X(e, ...) P_##e,
    HI_PARAMS(X)
#undef X
    P_Mod1                                  // eight rows of source, target, amount
};
constexpr int NumMods = 8, NumParams = P_Mod1 + NumMods * 3, NumMacros = 8, NumMats = 38, NumAirs = 8;
#define HI_M(N) { "x" #N "s", "Source", "Mod " #N, 0,9,0,0, "", HI_SRCS }, { "x" #N "d", "Goes to", "Mod " #N, 0,19,0,0, "", HI_DESTS }, { "x" #N "a", "Amount", "Mod " #N, -1,1,0,0, "%", nullptr },
inline const ParamDef kParams[NumParams] = {
#define X(e, ...) { __VA_ARGS__ },
    HI_PARAMS(X)
#undef X
    HI_M(1) HI_M(2) HI_M(3) HI_M(4) HI_M(5) HI_M(6) HI_M(7) HI_M(8)
};
constexpr int NumDests = 20;
inline const int kDest[NumDests] = { -1, P_Morph, P_Pitch, P_Cut, P_Res, P_Spread, P_Width, P_Sub, P_AirL, P_AirC, P_AirD, P_Tape, P_Ens, P_Str, P_Echo, P_Hall, P_Shim, P_Vol, P_L1Hz, P_L2Hz };
enum Src { S_None, S_Journey, S_L1, S_L2, S_Wander, S_Env, S_Vel, S_Wheel, S_Key, S_Rand, NumSrcs };
inline int destOf (int p) { for (int i = 1; i < NumDests; ++i) if (kDest[i] == p) return i; return 0; }
inline bool isStepped (int p) { return kParams[p].choices != nullptr || p == P_Oct || p == P_Layers || p == P_Bend; }
} // namespace high
