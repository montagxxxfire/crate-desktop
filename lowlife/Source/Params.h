// Lowlife's controls. The engine, the presets, the plug-in, the window and the browser version all read this one list.
#pragma once
#include "gun/Params.h"

namespace low
{
struct ParamDef
{
    const char* id; const char* name; const char* group;
    float min, max, def;
    float mid;            // value at the knob's centre (0 = linear)
    const char* unit;
    const char* choices;  // "A|B|C" for a menu, nullptr for a knob
};

#define LOW_WAVES  "Saw|Square|Triangle|Sine|Hoover|Hollow|Reed|Growl|Glass|Organ|Gnarl|Bite"
#define LOW_RATES  "Free|8 bars|4 bars|2 bars|1 bar|1/2|1/2T|1/4|1/4T|1/8|1/8T|1/16|1/16T|1/32"
#define LOW_SHAPES "Sine|Triangle|Fall|Rise|Square|Random|Drift"
#define LOW_SRCS   "None|Perform 1|Perform 2|Perform 3|Perform 4|LFO 1|LFO 2|Mod env|Amp env|Velocity|Mod wheel|Key|Note random"
#define LOW_ONOFF  "Off|On"
#define LOW_PATS   "Drawn|Long fall|Call and answer|Roller|Two step|Half time|Chopper|Triplets|Gallop|Slow open|Slow close|Breathing|Stutter build|Dive bomb|Ping|Stairs down|Stairs up|Off beat|Push|Switchback|Machine|Sixteenths|Wub quarter|Wub eighth|Wub mix|Long story|Eight bar rise|Tear down|Question|Lurch|Swing|Warehouse|Flat"
#define LOW_DESTS  "None|Pitch|A warp|A detune|A level|B warp|B detune|B level|Slip|FM|Noise|Sub level|Sub drive|Cutoff|Peak|Filter drive|Notch|Notch depth|Notch spread|Phase|Phase rate|Grit|Comb|Comb tune|Vowel|Vowel shape|Crush|Crush rate|Wide|Squash|Space|LFO 1 rate|LFO 2 rate|A width|B width|Volume|Stab table A|Stab table B|Stab FM|Stab filter 1|Stab filter 2|Stab drive|Stab mangle|Stab tear"

#define LOW_OSC(X, U, l, G, oct, lev) \
 X(U##Wave, l "wav", "Wave",   G, 0,11,0,0, "", LOW_WAVES) \
 X(U##Warp, l "wrp", "Warp",   G, 0,1,0,0, "%", nullptr) \
 X(U##Oct,  l "oct", "Octave", G, -2,3,oct,0, "oct", nullptr) \
 X(U##Semi, l "sem", "Pitch",  G, -12,12,0,0, "st", nullptr) \
 X(U##Det,  l "det", "Detune", G, 0,100,14,20, "ct", nullptr) \
 X(U##Uni,  l "uni", "Voices", G, 1,9,2,0, "v", nullptr) \
 X(U##Wid,  l "wid", "Width",  G, 0,1,.4f,0, "%", nullptr) \
 X(U##Lev,  l "lev", "Level",  G, 0,1,lev,0, "%", nullptr)

#define LOW_LFO(X, U, l, G, r) \
 X(U##Shape, l "sh", "Shape", G, 0,6,0,0, "", LOW_SHAPES) \
 X(U##Sync,  l "sy", "Rate",  G, 0,13,r,0, "", LOW_RATES) \
 X(U##Hz,    l "hz", "Free rate", G, .02f,20,1,2, "Hz2", nullptr) \
 X(U##Trig,  l "tr", "Start", G, 0,1,0,0, "", "Song|Note")

// matrix rows are added after the list, see P_Mod1

#define LOW_PARAMS(X) \
 X(Mode,  "mode", "Mode",   "Voice", 0,2,1,0, "", "Mono|Legato|Poly") \
 X(Glide, "glide","Glide",  "Voice", 0,1000,60,120, "ms", nullptr) \
 X(Pitch, "pit",  "Pitch",  "Voice", -24,24,0,0, "st", nullptr) \
 X(Drift, "drft", "Drift",  "Voice", 0,1,.25f,0, "%", nullptr) \
 X(Bend,  "bend", "Bend range", "Voice", 0,24,12,0, "st1", nullptr) \
 X(VelAmt,"vel",  "Velocity", "Voice", 0,1,.3f,0, "%", nullptr) \
 X(Vol,   "vol",  "Volume", "Voice", -36,12,0,0, "dB", nullptr) \
 LOW_OSC(X, A, "a", "Saw A", 0, .8f) \
 LOW_OSC(X, B, "b", "Saw B", 0, .8f) \
 X(Slip,  "slip", "Slip",   "Mix", 0,12,.8f,2, "Hz2", nullptr) \
 X(Fm,    "fm",   "FM",     "Mix", 0,1,0,0, "%", nullptr) \
 X(Noise, "nois", "Noise",  "Mix", 0,1,0,0, "%", nullptr) \
 X(SOct,  "soct", "Octave", "Sub", -2,1,0,0, "oct", nullptr) \
 X(SShape,"sshp", "Shape",  "Sub", 0,1,0,0, "%", nullptr) \
 X(SDrive,"sdrv", "Drive",  "Sub", 0,1,.1f,0, "%", nullptr) \
 X(SLev,  "slev", "Level",  "Sub", 0,1,.8f,0, "%", nullptr) \
 X(Split, "splt", "Split",  "Sub", 20,400,90,120, "Hz", nullptr) \
 X(FType, "ftyp", "Type",   "Filter", 0,3,0,0, "", "Low 24|Low 12|Band|High") \
 X(Cut,   "fcut", "Cutoff", "Filter", 30,18000,900,700, "Hz", nullptr) \
 X(Res,   "fres", "Peak",   "Filter", 0,1,.15f,0, "%", nullptr) \
 X(FDrive,"fdrv", "Drive",  "Filter", 0,1,.1f,0, "%", nullptr) \
 X(Track, "ftrk", "Key track", "Filter", 0,1,.3f,0, "%", nullptr) \
 X(NPos,  "npos", "Notch",  "Notches", 60,8000,600,600, "Hz", nullptr) \
 X(NAmt,  "namt", "Depth",  "Notches", 0,1,0,0, "%", nullptr) \
 X(NSpr,  "nspr", "Spread", "Notches", 0,1,.4f,0, "%", nullptr) \
 X(NCnt,  "ncnt", "Count",  "Notches", 1,6,3,0, "n", nullptr) \
 X(PhOn,  "phon", "Phase",  "Effects", 0,1,1,0, "", LOW_ONOFF) \
 X(PhAmt, "pham", "Phase amount", "Effects", 0,1,0,0, "%", nullptr) \
 X(PhRate,"phrt", "Phase rate", "Effects", .02f,8,.3f,.6f, "Hz2", nullptr) \
 X(GrOn,  "gron", "Grit",   "Effects", 0,1,1,0, "", LOW_ONOFF) \
 X(GrAmt, "gram", "Grit amount", "Effects", 0,1,0,0, "%", nullptr) \
 X(GrType,"grty", "Grit type", "Effects", 0,4,0,0, "", "Warm|Hard|Fold|Tear|Rectify") \
 X(CoOn,  "coon", "Comb",   "Effects", 0,1,1,0, "", LOW_ONOFF) \
 X(CoAmt, "coam", "Comb amount", "Effects", 0,1,0,0, "%", nullptr) \
 X(CoTune,"cotn", "Comb tune", "Effects", -12,36,12,0, "st", nullptr) \
 X(VoOn,  "voon", "Vowel",  "Effects", 0,1,1,0, "", LOW_ONOFF) \
 X(VoAmt, "voam", "Vowel amount", "Effects", 0,1,0,0, "%", nullptr) \
 X(VoPos, "vopo", "Vowel shape", "Effects", 0,4,1,0, "vowel", nullptr) \
 X(CrOn,  "cron", "Crush",  "Effects", 0,1,1,0, "", LOW_ONOFF) \
 X(CrAmt, "cram", "Crush amount", "Effects", 0,1,0,0, "%", nullptr) \
 X(CrRate,"crrt", "Crush rate", "Effects", 1000,24000,9000,7000, "Hz", nullptr) \
 X(SqOn,  "sqon", "Squash", "Effects", 0,1,1,0, "", LOW_ONOFF) \
 X(SqAmt, "sqam", "Squash amount", "Effects", 0,1,0,0, "%", nullptr) \
 X(SqTilt,"sqtl", "Squash tilt", "Effects", -1,1,0,0, "%", nullptr) \
 X(WiOn,  "won",  "Wide",   "Effects", 0,1,1,0, "", LOW_ONOFF) \
 X(WiAmt, "wam",  "Wide amount", "Effects", 0,1,0,0, "%", nullptr) \
 X(WiRate,"wrt",  "Wide rate", "Effects", .05f,6,.4f,.8f, "Hz2", nullptr) \
 X(SpOn,  "spon", "Space",  "Effects", 0,1,1,0, "", LOW_ONOFF) \
 X(SpAmt, "spam", "Space amount", "Effects", 0,1,0,0, "%", nullptr) \
 X(SpSize,"spsz", "Space size", "Effects", 0,1,.35f,0, "%", nullptr) \
 X(AAtk,  "aatk", "Attack", "Amp env", 0,2000,2,120, "ms", nullptr) \
 X(ADec,  "adec", "Decay",  "Amp env", 5,4000,400,400, "ms", nullptr) \
 X(ASus,  "asus", "Sustain","Amp env", 0,1,1,0, "%", nullptr) \
 X(ARel,  "arel", "Release","Amp env", 5,3000,60,200, "ms", nullptr) \
 X(EAtk,  "eatk", "Attack", "Mod env", 0,4000,1,200, "ms", nullptr) \
 X(EDec,  "edec", "Decay",  "Mod env", 5,4000,300,300, "ms", nullptr) \
 X(ESus,  "esus", "Sustain","Mod env", 0,1,0,0, "%", nullptr) \
 X(ERel,  "erel", "Release","Mod env", 5,3000,100,200, "ms", nullptr) \
 LOW_LFO(X, L1, "l1", "LFO 1", 9) \
 LOW_LFO(X, L2, "l2", "LFO 2", 4) \
 X(PPat,  "ppat", "Pattern", "Performer", 0,32,32,0, "", LOW_PATS) \
 X(PBars, "pbar", "Length",  "Performer", 0,4,2,0, "", "1 bar|2 bars|4 bars|8 bars|16 bars") \
 X(PTrig, "ptrg", "Start",   "Performer", 0,1,0,0, "", "Song|Note") \
 X(PSmo,  "psmo", "Smooth",  "Performer", 0,200,8,40, "ms", nullptr)

enum Param
{
#define X(e, ...) P_##e,
    LOW_PARAMS(X)
#undef X
    P_Mod1                                  // sixteen rows of source, target, amount
};
constexpr int NumMods = 16, NumLow = P_Mod1 + NumMods * 3, NumMacros = 8, OscStride = P_BWave - P_AWave;
// after the Reese's own controls: which layer plays, and the Stab layer, which is Gunfinger's engine with all of its controls
constexpr int P_Layer = NumLow, P_Blend = NumLow + 1, P_Gun = NumLow + 2, NumParams = P_Gun + gun::NumParams;

#define LOW_M(N) { "x" #N "s", "Source", "Mod " #N, 0,12,0,0, "", LOW_SRCS }, { "x" #N "d", "Goes to", "Mod " #N, 0,43,0,0, "", LOW_DESTS }, { "x" #N "a", "Amount", "Mod " #N, -1,1,0,0, "%", nullptr },
inline const ParamDef kParams[NumParams] = {
#define X(e, ...) { __VA_ARGS__ },
    LOW_PARAMS(X)
#undef X
    LOW_M(1) LOW_M(2) LOW_M(3) LOW_M(4) LOW_M(5) LOW_M(6) LOW_M(7) LOW_M(8) LOW_M(9) LOW_M(10) LOW_M(11) LOW_M(12) LOW_M(13) LOW_M(14) LOW_M(15) LOW_M(16)
    { "layer", "Layer", "Layers", 0,2,0,0, "", "Reese|Stab|Both" }, { "blend", "Blend", "Layers", 0,1,.5f,0, "%", nullptr },
#define X(e, ...) { __VA_ARGS__ },
    GUN_PARAMS(X)
#undef X
};
// where each matrix target lands, in the order of LOW_DESTS
constexpr int NumDests = 44;
inline const int kDest[NumDests] = { -1, P_Pitch, P_AWarp, P_ADet, P_ALev, P_BWarp, P_BDet, P_BLev, P_Slip, P_Fm, P_Noise, P_SLev, P_SDrive, P_Cut, P_Res, P_FDrive,
    P_NPos, P_NAmt, P_NSpr, P_PhAmt, P_PhRate, P_GrAmt, P_CoAmt, P_CoTune, P_VoAmt, P_VoPos, P_CrAmt, P_CrRate, P_WiAmt, P_SqAmt, P_SpAmt, P_L1Hz, P_L2Hz, P_AWid, P_BWid, P_Vol,
    P_Gun + gun::P_APos, P_Gun + gun::P_BPos, P_Gun + gun::P_Fm, P_Gun + gun::P_F1Cut, P_Gun + gun::P_F2Cut, P_Gun + gun::P_Drive, P_Gun + gun::P_Mangle, P_Gun + gun::P_Tear };
inline int destOf (int p) { for (int i = 1; i < NumDests; ++i) if (kDest[i] == p) return i; return 0; }
enum Src { S_None, S_P1, S_P2, S_P3, S_P4, S_L1, S_L2, S_Env, S_Amp, S_Vel, S_Wheel, S_Key, S_Rand, NumSrcs };

inline bool isStepped (int p)
{
    if (p >= P_Gun) return gun::isStepped (p - P_Gun);
    return kParams[p].choices != nullptr || p == P_AOct || p == P_BOct || p == P_AUni || p == P_BUni || p == P_SOct || p == P_NCnt || p == P_Bend;
}
} // namespace low
