// Gunfinger parameter table. The plugin, the presets, the tests and the browser
// build all read this one list, so a control only has to be added here.
#pragma once

namespace gun
{
struct ParamDef
{
    const char* id; const char* name; const char* group;
    float min, max, def;
    float mid;            // value at the knob's centre (0 = linear)
    const char* unit;
    const char* choices;  // "A|B|C" for a menu, nullptr for a knob
};

#define GUN_TABLES "Basic|Growl|Tear|Horn|Gun|Metal|Vox|Reed|Razor|Machine|Hollow|Fold|Organ|Shard|Riot|Jaw|Rip|Brute"
#define GUN_WARPS  "Off|Sync|Bend|Squeeze|Mirror|Fold|Steps|Ripple"
#define GUN_FILTERS "Off|Low|Band|High|Notch|Comb +|Comb -|Vowel|Phaser|Notches|Rage"

// X(enum, id, name, group, min, max, default, mid, unit, choices)
#define GUN_OSC(X, U, l, G, lev) \
 X(U##Table, l "tbl", "Table",    G, 0,17,0,0, "", GUN_TABLES) \
 X(U##Pos,   l "pos", "Position", G, 0,1,.5f,0, "%", nullptr) \
 X(U##Warp,  l "wrp", "Warp type", G, 0,7,0,0, "", GUN_WARPS) \
 X(U##Amt,   l "amt", "Warp", G, 0,1,0,0, "%", nullptr) \
 X(U##Oct,   l "oct", "Octave",   G, -3,3,0,0, "oct", nullptr) \
 X(U##Semi,  l "sem", "Pitch",    G, -12,12,0,0, "st", nullptr) \
 X(U##Uni,   l "uni", "Unison",   G, 1,7,1,0, "v", nullptr) \
 X(U##Det,   l "det", "Detune",   G, 0,100,14,0, "ct", nullptr) \
 X(U##Lev,   l "lev", "Level",    G, 0,1,lev,0, "%", nullptr)

#define GUN_PARAMS(X) \
 GUN_OSC(X, A, "a", "Osc A", 1) \
 GUN_OSC(X, B, "b", "Osc B", 0) \
 X(FmSrc,  "fsrc", "Source",  "FM", 0,3,0,0, "", "Sine|Osc B|Noise|Itself") \
 X(FmRatio,"frat", "Ratio",   "FM", .25f,16,1,2, "x", nullptr) \
 X(Fm,     "fm",   "Amount",  "FM", 0,1,0,0, "%", nullptr) \
 X(Mode,   "mode", "Voices",  "Voice", 0,2,0,0, "", "Mono|Legato|Poly") \
 X(Chord,  "chrd", "Chord",   "Voice", 0,7,0,0, "", "Off|Octave|Fifth|Minor|Major|Minor 7|Minor 9|Sus 4") \
 X(Glide,  "glid", "Glide",   "Voice", 0,1000,0,120, "ms", nullptr) \
 X(Attack, "atk",  "Attack",  "Amp", 0,2000,1,100, "ms", nullptr) \
 X(Decay,  "dec",  "Decay",   "Amp", 5,4000,400,400, "ms", nullptr) \
 X(Sustain,"sus",  "Sustain", "Amp", 0,1,1,0, "%", nullptr) \
 X(Release,"rel",  "Release", "Amp", 5,4000,60,300, "ms", nullptr) \
 X(HitDec, "hdec", "Decay",     "Hit", 5,3000,150,250, "ms", nullptr) \
 X(HitPos, "hpos", "To table",  "Hit", -1,1,0,0, "%", nullptr) \
 X(HitFm,  "hfm",  "To FM",     "Hit", -1,1,0,0, "%", nullptr) \
 X(HitPit, "hpit", "To pitch",  "Hit", -48,48,0,0, "st", nullptr) \
 X(HitCut, "hcut", "To filter", "Hit", -6,6,0,0, "oct", nullptr) \
 X(PatShape,"psh", "Shape",     "Pattern", 0,9,0,0, "", "Fall|Rise|Swell|Double|Triple|Gun|Gallop|Stutter|Wobble|Random") \
 X(PatRate, "prt", "Length",    "Pattern", 0,9,3,0, "", "2/1|1/1|1/2|1/2T|1/4|1/4T|1/8|1/8T|1/16|1/16T") \
 X(PatLoop, "plp", "Play",      "Pattern", 0,1,0,0, "", "Once|Loop") \
 X(PatPos, "ppos", "To table",  "Pattern", -1,1,0,0, "%", nullptr) \
 X(PatFm,  "pfm",  "To FM",     "Pattern", -1,1,0,0, "%", nullptr) \
 X(PatPit, "ppit", "To pitch",  "Pattern", -48,48,0,0, "st", nullptr) \
 X(PatCut, "pcut", "To filter", "Pattern", -6,6,0,0, "oct", nullptr) \
 X(PatAmp, "pamp", "To volume", "Pattern", 0,1,0,0, "%", nullptr) \
 X(F1Type, "f1",   "Type",      "Filter 1", 0,10,0,0, "", GUN_FILTERS) \
 X(F1Cut,  "c1",   "Cutoff",    "Filter 1", 40,18000,4000,900, "Hz", nullptr) \
 X(F1Res,  "q1",   "Resonance", "Filter 1", 0,1,.2f,0, "%", nullptr) \
 X(F2Type, "f2",   "Type",      "Filter 2", 0,10,0,0, "", GUN_FILTERS) \
 X(F2Cut,  "c2",   "Cutoff",    "Filter 2", 40,18000,4000,900, "Hz", nullptr) \
 X(F2Res,  "q2",   "Resonance", "Filter 2", 0,1,.2f,0, "%", nullptr) \
 X(F2Follow,"fol", "Follow",    "Filter 2", -1,1,0,0, "%", nullptr) \
 X(DriveType,"dt", "Type",   "Filth", 0,4,0,0, "", "Warm|Clip|Fold|Rectify|Tear") \
 X(Drive,  "drv",  "Drive",  "Filth", 0,36,8,0, "dB", nullptr) \
 X(Crush,  "crsh", "Crush",  "Filth", 0,1,0,0, "%", nullptr) \
 X(Squash, "sq",   "Squash", "Filth", 0,1,.5f,0, "%", nullptr) \
 X(Sub,    "sub",  "Sub",        "Weight", 0,1,.4f,0, "%", nullptr) \
 X(SubOct, "soct", "Sub octave", "Weight", -2,0,0,0, "oct", nullptr) \
 X(Punch,  "pnch", "Punch",      "Weight", 0,1,.2f,0, "%", nullptr) \
 X(Noise,  "nois", "Noise",      "Weight", 0,1,0,0, "%", nullptr) \
 X(NoiseDec,"ndec","Noise decay","Weight", 5,3000,80,150, "ms", nullptr) \
 X(Width,  "wid",  "Width",  "Output", 0,1,.3f,0, "%", nullptr) \
 X(Space,  "spc",  "Space",  "Output", 0,1,0,0, "%", nullptr) \
 X(Out,    "out",  "Volume", "Output", -36,12,0,-9, "dB", nullptr) \
 X(Hold,   "hold", "Hold",   "Amp", 0,2000,0,200, "ms", nullptr) \
 X(Ring,   "ring", "Ring A by B", "FM", 0,1,0,0, "%", nullptr) \
 X(Tear,   "tear", "Tear",       "Tear", 0,1,0,0, "%", nullptr) \
 X(TearHz, "trat", "Tear speed", "Tear", 8,240,45,50, "Hz", nullptr) \
 X(PatDrive,"pdrv","To drive",   "Pattern", -1,1,0,0, "%", nullptr) \
 X(Body,   "body", "Body",       "Filth", 0,1,0,0, "%", nullptr) \
 X(Bands,  "bnds", "Split",      "Filth", 0,1,0,0, "", "Whole|3 bands") \
 X(Disp,   "disp", "Disperse",   "Filth", 0,1,0,0, "%", nullptr) \
 X(DispHz, "dfrq", "Disperse at","Filth", 40,4000,180,300, "Hz", nullptr) \
 X(Mangle, "mngl", "Mangle",     "Filth", 0,1,0,0, "%", nullptr) \
 X(Answer, "ans",  "Answer",     "Voice", 0,3,0,0, "", "Off|Every 2nd hit|Soft notes|Notes above C3") \
 X(AnswerSt,"anst","Answer pitch","Voice", -12,12,0,0, "st", nullptr) \
 X(Slam,   "slam", "Slam",       "Weight", 0,1,0,0, "%", nullptr)

enum Param {
#define X(e,...) P_##e,
    GUN_PARAMS(X)
#undef X
    NumParams
};

inline const ParamDef kParams[NumParams] = {
#define X(e,...) { __VA_ARGS__ },
    GUN_PARAMS(X)
#undef X
};

inline bool isStepped (int p)
{
    return kParams[p].choices != nullptr || p == P_AOct || p == P_BOct || p == P_AUni || p == P_BUni || p == P_SubOct;
}
inline constexpr int OscStride = P_BTable - P_ATable;
} // namespace gun
