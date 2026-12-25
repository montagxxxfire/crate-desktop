// Solstice parameter table. The plugin, the presets, the tests and the browser
// build all read this one list, so a control only has to be added here.
#pragma once

namespace sol
{
struct ParamDef
{
    const char* id; const char* name; const char* group;
    float min, max, def;
    float mid;            // value at the knob's centre (0 = linear)
    const char* unit;
    const char* choices;  // "A|B|C" for a menu, nullptr for a knob
};

// X(enum, id, name, group, min, max, default, mid, unit, choices)
#define SOL_WAVES "Sine|Saw|Square|Formant"
#define SOL_PARAMS(X) \
 X(Algo,     "algo",     "Algorithm", "FM", 0,5,1,0, "", "Stack|Y|Twin|Triple|Split|Add") \
 X(Fm,       "fm",       "Growl",     "FM", 0,1,.45f,0, "%", nullptr) \
 X(Feedback, "fb",       "Feedback",  "FM", 0,1,.25f,0, "%", nullptr) \
 X(R1,"r1","Ratio 1","FM", .25f,16,1,2,"x",nullptr) \
 X(R2,"r2","Ratio 2","FM", .25f,16,1,2,"x",nullptr) \
 X(R3,"r3","Ratio 3","FM", .25f,16,2,2,"x",nullptr) \
 X(R4,"r4","Ratio 4","FM", .25f,16,1,2,"x",nullptr) \
 X(L1,"l1","Level 1","FM", 0,1,1,0,"%",nullptr) \
 X(L2,"l2","Level 2","FM", 0,1,.7f,0,"%",nullptr) \
 X(L3,"l3","Level 3","FM", 0,1,.5f,0,"%",nullptr) \
 X(L4,"l4","Level 4","FM", 0,1,.4f,0,"%",nullptr) \
 X(W1,"w1","Wave 1","FM", 0,3,0,0,"",SOL_WAVES) \
 X(W2,"w2","Wave 2","FM", 0,3,0,0,"",SOL_WAVES) \
 X(W3,"w3","Wave 3","FM", 0,3,0,0,"",SOL_WAVES) \
 X(W4,"w4","Wave 4","FM", 0,3,0,0,"",SOL_WAVES) \
 X(Mode,     "mode",     "Voices",    "Voice", 0,2,0,0,"","Mono|Legato|Poly") \
 X(Octave,   "oct",      "Octave",    "Voice", -3,3,0,0,"oct",nullptr) \
 X(Glide,    "glide",    "Glide",     "Voice", 0,1000,25,120,"ms",nullptr) \
 X(Unison,   "uni",      "Unison",    "Voice", 1,5,1,0,"v",nullptr) \
 X(Detune,   "det",      "Detune",    "Voice", 0,60,12,0,"ct",nullptr) \
 X(Attack,   "atk",      "Attack",    "Amp", 0,2000,2,100,"ms",nullptr) \
 X(Decay,    "dec",      "Decay",     "Amp", 5,4000,400,400,"ms",nullptr) \
 X(Sustain,  "sus",      "Sustain",   "Amp", 0,1,1,0,"%",nullptr) \
 X(Release,  "rel",      "Release",   "Amp", 5,4000,60,300,"ms",nullptr) \
 X(ModDecay, "mdec",     "Decay",     "Bite", 5,3000,180,250,"ms",nullptr) \
 X(ModFm,    "mfm",      "To growl",  "Bite", -1,1,.2f,0,"%",nullptr) \
 X(ModPitch, "mpit",     "To pitch",  "Bite", -48,48,0,0,"st",nullptr) \
 X(ModVowel, "mvow",     "To vowel",  "Bite", -4,4,0,0,"",nullptr) \
 X(LfoRate,  "rate",     "Rate",      "Wobble", 0,9,5,0,"","1/1|1/2|1/2T|1/4|1/4T|1/8|1/8T|1/16|1/16T|1/32") \
 X(LfoShape, "shape",    "Shape",     "Wobble", 0,5,0,0,"","Sine|Triangle|Ramp down|Ramp up|Square|Random") \
 X(LfoFm,    "lfm",      "To growl",  "Wobble", -1,1,.4f,0,"%",nullptr) \
 X(LfoVowel, "lvow",     "To vowel",  "Wobble", -4,4,2.5f,0,"",nullptr) \
 X(LfoCut,   "lcut",     "To filter", "Wobble", -5,5,0,0,"oct",nullptr) \
 X(VocSource,"vsrc",     "Voice",     "Vocoder", 0,2,0,0,"","Throat|FM growl|Audio in") \
 X(VocMix,   "vmix",     "Vocoder",   "Vocoder", 0,1,.8f,0,"%",nullptr) \
 X(Vowel,    "vowel",    "Vowel",     "Vocoder", 0,4,.5f,0,"vowel",nullptr) \
 X(Bands,    "bands",    "Bands",     "Vocoder", 8,32,24,0,"",nullptr) \
 X(Shift,    "shift",    "Formant",   "Vocoder", -12,12,0,0,"st",nullptr) \
 X(Bite,     "artic",    "Articulate","Vocoder", 0,1,.5f,0,"%",nullptr) \
 X(VocAtk,   "vatk",     "Attack",    "Vocoder", .5f,50,3,8,"ms",nullptr) \
 X(VocRel,   "vrel",     "Release",   "Vocoder", 5,500,25,60,"ms",nullptr) \
 X(Buzz,     "buzz",     "Buzz",      "Vocoder", 0,1,.3f,0,"%",nullptr) \
 X(Noise,    "noise",    "Breath",    "Vocoder", 0,1,.08f,0,"%",nullptr) \
 X(FiltType, "ftype",    "Filter",    "Filter", 0,4,0,0,"","Off|Low-pass|Band-pass|High-pass|Notch") \
 X(Cutoff,   "cut",      "Cutoff",    "Filter", 40,18000,4000,900,"Hz",nullptr) \
 X(Reso,     "res",      "Resonance", "Filter", 0,1,.25f,0,"%",nullptr) \
 X(DriveType,"dtype",    "Drive",     "Filth", 0,3,0,0,"","Warm|Clip|Fold|Rectify") \
 X(Drive,    "drive",    "Amount",    "Filth", 0,36,12,0,"dB",nullptr) \
 X(Crush,    "crush",    "Crush",     "Filth", 0,1,0,0,"%",nullptr) \
 X(Squash,   "squash",   "Squash",    "Filth", 0,1,.6f,0,"%",nullptr) \
 X(Sub,      "sub",      "Sub",       "Output", 0,1,.5f,0,"%",nullptr) \
 X(SubOct,   "suboct",   "Sub octave","Output", -2,0,0,0,"oct",nullptr) \
 X(Width,    "width",    "Width",     "Output", 0,1,.4f,0,"%",nullptr) \
 X(Space,    "space",    "Space",     "Output", 0,1,.08f,0,"%",nullptr) \
 X(Out,      "out",      "Volume",    "Output", -36,12,0,-9,"dB",nullptr)

enum Param {
#define X(e,...) P_##e,
    SOL_PARAMS(X)
#undef X
    NumParams
};

inline const ParamDef kParams[NumParams] = {
#define X(e,...) { __VA_ARGS__ },
    SOL_PARAMS(X)
#undef X
};

inline bool isStepped (int p)
{
    return kParams[p].choices != nullptr || p == P_Octave || p == P_Unison || p == P_Bands || p == P_SubOct;
}

// ---------------------------------------------------------------- presets
struct PV { int p; float v; };
struct Preset { const char* name; const char* hint; PV v[40]; };   // unused entries: p = -1 terminated

#define END {-1,0}
inline const Preset kPresets[] = {
 { "First Drop", "The talking growl. Play low, C1 to G2.", {
   {P_Algo,1},{P_Fm,.42f},{P_Feedback,.30f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,.75f},{P_L3,.45f},{P_L4,.35f},{P_W3,3},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,.45f},{P_LfoVowel,2.9f},{P_Vowel,.3f},{P_VocMix,.92f},{P_Bite,.7f},{P_Buzz,.4f},
   {P_ModFm,.25f},{P_ModDecay,140},{P_Drive,12},{P_DriveType,0},{P_Squash,.7f},{P_Sub,.45f},{P_Width,.45f},{P_Glide,30},END}},
 { "Yoi Yoi", "One yoi per half beat; hold notes and let it chew.", {
   {P_Algo,0},{P_Fm,.35f},{P_Feedback,.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,.8f},{P_L3,.35f},{P_L4,.3f},
   {P_LfoRate,5},{P_LfoShape,3},{P_LfoFm,.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,.85f},{P_Buzz,.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,.1f},{P_Drive,12},{P_Squash,.7f},{P_Sub,.45f},END}},
 { "Metal Throat", "Vocoder fed by a second FM voice.", {
   {P_Algo,3},{P_Fm,.5f},{P_Feedback,.45f},{P_R2,2},{P_R3,3.5f},{P_R4,7},{P_L2,.6f},{P_L3,.4f},{P_L4,.35f},{P_W4,3},
   {P_VocSource,1},{P_LfoRate,6},{P_LfoShape,1},{P_LfoFm,.5f},{P_LfoVowel,3.2f},{P_Vowel,.4f},{P_VocMix,.75f},{P_Bite,.7f},{P_Shift,-3},
   {P_Drive,20},{P_DriveType,2},{P_Squash,.8f},{P_Sub,.45f},{P_Width,.6f},END}},
 { "Screech Answer", "The high reply between growls. Play C3 and up.", {
   {P_Algo,1},{P_Fm,.5f},{P_Feedback,.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,.7f},{P_L3,.35f},{P_L4,.4f},
   {P_LfoRate,7},{P_LfoShape,2},{P_LfoFm,.35f},{P_LfoVowel,1.6f},{P_Vowel,2.2f},{P_Shift,4},{P_VocMix,.7f},{P_Bite,.6f},
   {P_ModPitch,12},{P_ModDecay,90},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,.7f},
   {P_Sub,0},{P_Width,.7f},{P_Space,.2f},END}},
 { "Machine Gun", "Fast stutter for fills.", {
   {P_Algo,1},{P_Fm,.55f},{P_Feedback,.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,.75f},{P_L3,.5f},{P_L4,.3f},{P_W2,2},
   {P_LfoRate,8},{P_LfoShape,2},{P_LfoFm,.6f},{P_LfoVowel,3},{P_Vowel,.6f},{P_VocMix,.8f},{P_VocRel,8},{P_VocAtk,1},{P_Bite,.7f},
   {P_FiltType,1},{P_Cutoff,1200},{P_LfoCut,3},{P_Drive,18},{P_DriveType,1},{P_Squash,.75f},{P_Sub,.4f},END}},
 { "Robot Choir", "Poly pads with a slow vowel sweep. Play chords.", {
   {P_Mode,2},{P_Algo,2},{P_Fm,.25f},{P_Feedback,.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,.6f},{P_L3,.6f},{P_L4,.4f},
   {P_Unison,3},{P_Detune,16},{P_Attack,60},{P_Release,500},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,.15f},{P_LfoVowel,2.5f},{P_Vowel,.8f},
   {P_VocMix,1},{P_Buzz,.7f},{P_Noise,.15f},{P_Bite,.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,.4f},{P_Sub,0},{P_Width,.8f},{P_Space,.4f},END}},
 { "Talk Into It", "Route a vocal to the sidechain and hold a note.", {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,28},{P_Bite,.35f},{P_Buzz,.65f},{P_Noise,.3f},{P_VocAtk,2},{P_VocRel,20},
   {P_Algo,1},{P_Fm,.45f},{P_Feedback,.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},
   {P_Drive,10},{P_Squash,.6f},{P_Sub,.3f},{P_Width,.5f},END}},
 { "Plain FM Bass", "Vocoder off: the raw FM layer.", {
   {P_VocMix,0},{P_Algo,0},{P_Fm,.4f},{P_LfoFm,.3f},{P_LfoRate,3},{P_LfoVowel,0},{P_Drive,8},{P_Squash,.4f},{P_Sub,.5f},END}},
};
inline constexpr int NumPresets = sizeof (kPresets) / sizeof (kPresets[0]);

inline void loadPreset (int i, float* values)
{
    for (int p = 0; p < NumParams; ++p) values[p] = kParams[p].def;
    for (const PV* v = kPresets[i].v; v->p >= 0; ++v) values[v->p] = v->v;
}
} // namespace sol
