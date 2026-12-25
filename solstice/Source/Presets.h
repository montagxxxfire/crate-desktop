// Every factory preset, grouped the way the preset menu shows them.
// A preset lists only what differs from the defaults in Params.h.
#pragma once
#include "Params.h"

namespace sol
{
struct PV { int p; float v; };
struct PresetGroup { const char* name; int first; int demoShift; };   // demoShift: semitones the test riff moves up
struct Macro { const char* name; PV to[7]; };   // each target: control and how far it moves, list ends at p = -1
struct Preset { const char* name; const char* hint; int group; PV v[48]; Macro macro[8]; };   // list ends at p = -1

inline constexpr int NumMacros = 8;

inline const PresetGroup kPresetGroups[] = {
 { "Growls", 0, 0 },
 { "Talking", 52, 0 },
 { "Foghorns", 65, 0 },
 { "Metal", 107, 0 },
 { "Screeches", 118, 24 },
 { "Fills and Stutters", 129, 0 },
 { "Reese and Neuro", 140, 0 },
 { "Subs and 808s", 188, 0 },
 { "Leads", 198, 24 },
 { "Robots and Choirs", 208, 24 },
 { "Stabs and Plucks", 218, 24 },
 { "Effects", 266, 12 },
 { "Your Voice", 276, 0 },
 { "Building Blocks", 286, 0 },
};
inline constexpr int NumPresetGroups = sizeof (kPresetGroups) / sizeof (kPresetGroups[0]);

inline const Preset kPresets[] = {

 // ---- Growls
 { "First Drop", "The talking growl. Play low, C1 to G2.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_W3,3},{P_Out,-2.2f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Gravel Pit", "Rough and low, with a slow chew.", 0, {
   {P_Algo,0},{P_Fm,0.55f},{P_Feedback,0.55f},{P_R2,1},{P_R3,0.5f},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,18},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_DriveType,1},{P_Crush,0.15f},{P_Shift,-3},{P_Out,-0.6f},
   {P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.85f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.375f},{-1,0}}}, {"Filth",{{P_Drive,0.5f},{P_Crush,0.352f},{P_Squash,0.3f},{P_Feedback,0.24f},{-1,0}}},
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Concrete Mixer", "Folded triplet growl.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.45f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,6},{P_LfoFm,0.6f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,19},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_DriveType,2},{P_Bands,16},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.083f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Swamp Mouth", "Wet, dark vowels, oo to ah.", 0, {
   {P_Algo,1},{P_Fm,0.3f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,2},{P_Vowel,0},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.6f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,9},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,1},{P_Shift,-5},{P_FiltType,1},{P_Cutoff,2600},
   {P_Reso,0.35f},{P_Out,-2.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Tiny",{{P_Shift,0.45f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.144f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Chainsaw Choir", "Square teeth and wide unison.", 0, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,7},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,17},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.7f},{P_Glide,30},{P_W2,2},{P_W3,1},{P_Unison,3},{P_Detune,18},
   {P_DriveType,1},{P_Out,0.7f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.06f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.3f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Angry Uncle", "One grumpy word per beat.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.5f},{P_R2,1},{P_R3,2},{P_R4,2},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.5f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,3.6f},{P_Vowel,0.2f},{P_VocMix,0.92f},{P_Bite,0.9f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,14},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,2},{P_Out,-2.2f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.05f},{P_Bite,0.1f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Low Tide", "Smooth rolling growl for verses.", 0, {
   {P_Algo,1},{P_Fm,0.24f},{P_Feedback,0.12f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.25f},{P_LfoVowel,2.2f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.25f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,6},{P_Squash,0.45f},{P_Sub,0.6f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,1},{P_Out,-4},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.225f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.051f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Bone Grinder", "Metal ratios, tight and nasty.", 0, {
   {P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.3f},{P_R2,1.41f},{P_R3,2.76f},{P_R4,5.19f},{P_L2,0.6f},{P_L3,0.45f},{P_L4,0.4f},
   {P_LfoRate,7},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,20},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,2},{P_DriveType,2},{P_VocRel,12},{P_Out,-0.7f},
   {P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.07f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Double Dare", "Two carriers a fifth apart.", 0, {
   {P_Algo,4},{P_Fm,0.4f},{P_Feedback,0.3f},{P_R2,1.5f},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,14},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,3},{P_Out,-0.6f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.043f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Sleepwalker", "Half-time growl that wakes up late.", 0, {
   {P_Algo,1},{P_Fm,0.15f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,1},{P_LfoFm,0.7f},{P_LfoVowel,3.6f},{P_Vowel,0},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,13},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,3},{P_Out,-1.9f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.05f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Broken Radio", "Crushed, narrow and rude.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,6},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,16},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.2f},{P_Glide,30},{P_Crush,0.45f},{P_FiltType,2},{P_Cutoff,1100},{P_Reso,0.35f},
   {P_LfoCut,1.5f},{P_Bands,12},{P_Out,-1.2f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.55f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.524f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Basilisk", "Formant waves pushed hard.", 0, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,16},{P_Squash,0.85f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_W2,3},{P_W3,3},{P_LfoShape,1},{P_Shift,2},
   {P_DriveType,0},{P_Out,-0.6f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.5f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.15f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Hellhound", "Snapping eighths with a deep throat.", 0, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.5f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.85f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,17},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,2},{P_Shift,-4},{P_Out,-1.2f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.15f},{P_Shift,0.12f},{-1,0}}}, {"Tiny",{{P_Shift,0.45f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Tar Pit", "Sticky, slow and very low.", 0, {
   {P_Algo,1},{P_Fm,0.35f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,1},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.65f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,9},{P_Squash,0.7f},{P_Sub,0.6f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,1},{P_Shift,-8},{P_Cutoff,1500},{P_FiltType,1},
   {P_Out,-2.4f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Tiny",{{P_Shift,0.45f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.564f},{P_Reso,0.25f},{P_Out,0.089f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Diesel", "Engine idle under your fingers.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.6f},{P_R2,1},{P_R3,0.5f},{P_R4,1},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,9},{P_LfoFm,0.5f},{P_LfoVowel,0.8f},{P_Vowel,0.6f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,15},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,2},{P_Out,-1},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Diesel Rev", "The same engine, revving up.", 0, {
   {P_Algo,1},{P_Fm,0.15f},{P_Feedback,0.6f},{P_R2,1},{P_R3,0.5f},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,1},{P_LfoFm,0.9f},{P_LfoVowel,2.4f},{P_Vowel,0.4f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,16},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,3},{P_Out,-1.2f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.05f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.2f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Junkyard Dog", "Three rough barks per beat.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,6},{P_LfoFm,0.45f},{P_LfoVowel,2},{P_Vowel,0.8f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.5f},{P_ModDecay,140},
   {P_Drive,20},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,2},{P_DriveType,1},{P_Out,-0.6f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.192f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Barking Mad", "Short bark, quick decay.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,0},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.6f},{P_ModDecay,110},
   {P_Drive,16},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_Decay,190},{P_Sustain,0.1f},{P_Release,60},{P_LfoShape,2},
   {P_ModVowel,1.8f},{P_Out,0.7f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Throat Singer", "One low note, whistling vowels.", 0, {
   {P_Algo,1},{P_Fm,0.2f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,1},{P_LfoFm,0.45f},{P_LfoVowel,3.6f},{P_Vowel,0.3f},{P_VocMix,1},{P_Bite,1},{P_Buzz,0.8f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,7},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_Bands,32},{P_LfoShape,0},{P_Out,-2},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_LfoVowel,0.05f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Lizard King", "Quick tongue flicks.", 0, {
   {P_Algo,1},{P_Fm,0.4f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,7},{P_LfoFm,0.45f},{P_LfoVowel,3.4f},{P_Vowel,0.4f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,13},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,3},{P_Shift,3},{P_VocRel,9},{P_Out,-2.2f},
   {P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.075f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Dragon Cough", "Folded, smoky and random.", 0, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,21},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,5},{P_DriveType,2},{P_Noise,0.4f},{P_Shift,-3},
   {P_Out,0.9f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.375f},{-1,0}}}, {"Filth",{{P_Drive,0.417f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.062f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.042f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Mud Wrestler", "Low vowels and a fat clip.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,1.6f},{P_Vowel,0},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,22},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_DriveType,1},{P_Shift,-6},{P_Cutoff,2200},{P_FiltType,1},
   {-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.3f},{P_Bite,0.3f},{P_Shift,0.192f},{-1,0}}}, {"Tiny",{{P_Shift,0.45f},{-1,0}}}, {"Filth",{{P_Drive,0.389f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.077f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.029f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Teeth First", "Bright and biting.", 0, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.6f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,15},{P_Squash,0.7f},{P_Sub,0.4f},{P_Width,0.45f},{P_Glide,30},{P_Shift,6},{P_W3,3},{P_W4,3},{P_LfoShape,1},
   {P_Out,-1.3f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Gut Punch", "Pitch smack at the front.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,2.6f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.6f},{P_ModDecay,70},
   {P_Drive,15},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_ModPitch,12},{P_LfoShape,2},{P_Out,-2},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.175f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Velvet Growl", "Smooth enough for a verse.", 0, {
   {P_Algo,1},{P_Fm,0.2f},{P_Feedback,0.05f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.2f},{P_L4,0.15f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,1.8f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.2f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,3},{P_Squash,0.35f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,0},{P_Out,-2.3f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.058f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.063f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Sixteenth Goblin", "Busy little creature.", 0, {
   {P_Algo,1},{P_Fm,0.45f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,7},{P_LfoFm,0.45f},{P_LfoVowel,2.6f},{P_Vowel,0.8f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,1},{P_Shift,7},{P_Out,-2.5f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.175f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Ogre", "Not a busy creature.", 0, {
   {P_Algo,1},{P_Fm,0.45f},{P_Feedback,0.3f},{P_R2,1},{P_R3,1},{P_R4,0.5f},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,0},{P_LfoFm,0.45f},{P_LfoVowel,3},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,15},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,0},{P_Shift,-11},{P_Bands,20},{P_Out,-1.7f},
   {P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.125f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Tiny",{{P_Shift,0.45f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.043f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Square Dance", "Square flips, two moods.", 0, {
   {P_Algo,1},{P_Fm,0.25f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.6f},{P_LfoVowel,2.4f},{P_Vowel,0.4f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,4},{P_VocAtk,4},{P_Out,-1.8f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.2f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Swing Beast", "Triplet quarters that lean.", 0, {
   {P_Algo,1},{P_Fm,0.4f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,4},{P_LfoFm,0.45f},{P_LfoVowel,3.2f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,14},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,3},{P_Out,-1.9f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.1f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Shredder", "Paper-thin top, violent mids.", 0, {
   {P_Algo,0},{P_Fm,0.6f},{P_Feedback,0.6f},{P_R2,2},{P_R3,3},{P_R4,5},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,7},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,22},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_FiltType,3},{P_Cutoff,240},{P_DriveType,2},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.96f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Filth",{{P_Drive,0.389f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.068f},{-1,0}}},
   {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.034f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Gargle", "Fast wet flutter.", 0, {
   {P_Algo,1},{P_Fm,0.3f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,8},{P_LfoFm,0.45f},{P_LfoVowel,1.6f},{P_Vowel,0.4f},{P_VocMix,1},{P_Bite,0.7f},{P_Buzz,0.6f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,10},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,0},{P_Shift,-2},{P_Out,-1.8f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.417f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Werewolf", "Climbs from oo to ee over a beat.", 0, {
   {P_Algo,1},{P_Fm,0.35f},{P_Feedback,0.45f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,160},
   {P_Drive,15},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,3},{P_ModPitch,-3},{P_Out,-1.8f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Tin Can Troll", "Small speaker, big attitude.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,19},{P_Squash,0.7f},{P_Sub,0.35f},{P_Width,0.1f},{P_Glide,30},{P_FiltType,2},{P_Cutoff,900},{P_Reso,0.3f},{P_Bands,10},
   {P_DriveType,1},{P_Out,-0.5f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Metal",{{P_R3,0.368f},{P_R4,0.423f},{P_L3,0.55f},{P_Fm,0.192f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.5f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Blender", "Stir until smooth. It never is.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,9},{P_LfoFm,0.8f},{P_LfoVowel,3},{P_Vowel,0.5f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,16},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,5},{P_Out,-1.7f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.1f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.125f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Tractor Beam", "Steady ripple with rising notes.", 0, {
   {P_Algo,1},{P_Fm,0.4f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,8},{P_LfoFm,0.45f},{P_LfoVowel,1.4f},{P_Vowel,0.9f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,420},
   {P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_ModPitch,-12},{P_LfoShape,0},{P_Out,-2.1f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Predator Click", "Clicky resonant throat.", 0, {
   {P_Algo,2},{P_Fm,0.3f},{P_Feedback,0.3f},{P_R2,1},{P_R3,7},{P_R4,3},{P_L2,0.75f},{P_L3,0.6f},{P_L4,0.35f},
   {P_LfoRate,7},{P_LfoFm,0.45f},{P_LfoVowel,2.8f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.9f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,11},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_W3,3},{P_LfoShape,2},{P_Out,1.1f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.15f},{P_Bite,0.1f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.071f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Doom Choir Growl", "Five growls at once.", 0, {
   {P_Algo,1},{P_Fm,0.35f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,11},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.85f},{P_Glide,30},{P_Unison,5},{P_Detune,30},{P_Shift,-5},{P_LfoShape,0},
   {P_Space,0.25f},{P_Out,-1.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Tiny",{{P_Shift,0.45f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.038f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.15f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Rubber Mouth", "Bouncy vowels, no gravel.", 0, {
   {P_Algo,1},{P_Fm,0.12f},{P_Feedback,0},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,3.4f},{P_Vowel,0.2f},{P_VocMix,1},{P_Bite,0.9f},{P_Buzz,0.8f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,5},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,1},{P_Out,-1.1f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_LfoVowel,0.075f},{P_Bite,0.1f},{P_Shift,0.192f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.032f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Sandpaper", "Grain and hiss on every wobble.", 0, {
   {P_Algo,1},{P_Fm,0.4f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,14},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_Noise,0.9f},{P_Crush,0.2f},{P_LfoShape,2},{P_Out,-1.5f},
   {P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.037f},{-1,0}}},
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Power Tool", "Tight buzz, hard clip.", 0, {
   {P_Algo,5},{P_Fm,0.5f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,9},{P_LfoFm,0.45f},{P_LfoVowel,1},{P_Vowel,1},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,20},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_W1,1},{P_W2,2},{P_LfoShape,4},{P_DriveType,1},
   {P_Out,0.6f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.052f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Slow Chew", "Takes a whole bar to swallow.", 0, {
   {P_Algo,1},{P_Fm,0.45f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,0},{P_LfoFm,0.45f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,0.92f},{P_Bite,0.8f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,13},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,0},{P_Out,-2.1f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_Bite,0.2f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Nightmare Fuel", "Falling formants and folded edges.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,7},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,18},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,2},{P_Shift,-7},{P_DriveType,2},{P_Space,0.3f},
   {P_Out,-0.7f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Tiny",{{P_Shift,0.45f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.074f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Cartoon Monster", "Big silly mouth.", 0, {
   {P_Algo,1},{P_Fm,0.18f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.7f},{P_Buzz,0.75f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,6},{P_Squash,0.7f},{P_Sub,0.35f},{P_Width,0.45f},{P_Glide,30},{P_Shift,4},{P_LfoShape,1},{P_Out,-0.7f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Iron Lung", "Breathes in, breathes out.", 0, {
   {P_Algo,1},{P_Fm,0.1f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,1},{P_LfoFm,0.7f},{P_LfoVowel,2},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_Noise,0.6f},{P_LfoShape,0},{P_Cutoff,700},{P_LfoCut,2.4f},
   {P_FiltType,1},{P_Reso,0.4f},{P_Out,-2},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.039f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Cement Lungs", "Heavy squeeze, little movement.", 0, {
   {P_Algo,1},{P_Fm,0.6f},{P_Feedback,0.7f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,0.8f},{P_Vowel,1.4f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,23},{P_Squash,1},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,0},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.361f},{P_Crush,0.22f},{P_Feedback,0.15f},{-1,0}}},
   {"Vowel",{{P_Vowel,0.65f},{P_Bite,0.2f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Stutter Fiend", "Square sixteenths, wide open.", 0, {
   {P_Algo,1},{P_Fm,0.2f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,7},{P_LfoFm,0.7f},{P_LfoVowel,2},{P_Vowel,1},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,14},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,4},{P_VocAtk,1},{P_VocRel,7},{P_Out,-1.2f},
   {P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Subway Beast", "Rumble first, words later.", 0, {
   {P_Algo,1},{P_Fm,0.25f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,1},{P_LfoFm,0.45f},{P_LfoVowel,3.4f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,14},{P_Squash,0.7f},{P_Sub,0.75f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,3},{P_Cutoff,500},{P_LfoCut,2.6f},{P_FiltType,1},
   {P_Out,-1.9f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.075f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.071f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Feedback Fury", "The fourth operator on the edge.", 0, {
   {P_Algo,1},{P_Fm,0.38f},{P_Feedback,1},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.9f},
   {P_LfoRate,5},{P_LfoFm,0.3f},{P_LfoVowel,2.2f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,11},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,0},{P_Out,-2.2f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.225f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Half Human", "Clear vowels with a dirty shadow.", 0, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,3},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.95f},{P_Buzz,0.75f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,9},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_Bands,32},{P_LfoShape,1},{P_Out,-2.6f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.25f},{P_LfoVowel,0.125f},{P_Bite,0.05f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Hornet Growl", "Ring-like upper partials.", 0, {
   {P_Algo,4},{P_Fm,0.45f},{P_Feedback,0.3f},{P_R2,3},{P_R3,2.02f},{P_R4,1},{P_L2,0.5f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,7},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,13},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,0},{P_Shift,5},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.137f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.049f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Bulldozer", "Everything forward, no finesse.", 0, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,2},{P_Vowel,0.2f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,28},{P_Squash,1},{P_Sub,0.5f},{P_Width,0.45f},{P_Glide,30},{P_DriveType,1},{P_LfoShape,2},{P_Out,0.5f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.5f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Filth",{{P_Drive,0.222f},{P_Crush,0.352f},{P_Feedback,0.24f},{-1,0}}},
   {"Bit rot",{{P_Crush,0.96f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.048f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Last Boss", "Wide, slow, folded and huge.", 0, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,1},{P_LfoFm,0.45f},{P_LfoVowel,3.8f},{P_Vowel,0.1f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,20},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.8f},{P_Glide,30},{P_Unison,4},{P_Detune,20},{P_LfoShape,2},{P_DriveType,2},
   {P_Shift,-6},{P_Space,0.35f},{P_Out,2},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.08f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Tiny",{{P_Shift,0.45f},{-1,0}}}, {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.064f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.2f},{P_Release,0.15f},{-1,0}}},
 }},

 // ---- Talking
 { "Yoi Yoi", "One yoi per half beat. Hold notes and let it chew.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,3},{P_LfoFm,0.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-1},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Talk",{{P_Bite,0.15f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.15f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.45f},{P_Bite,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Slow Yoi", "One long yoi per beat.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,3},{P_LfoShape,3},{P_LfoFm,0.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-1},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Talk",{{P_Bite,0.15f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.15f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.45f},{P_Bite,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Triplet Yoi", "Yoi in eighth triplets.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,6},{P_LfoShape,3},{P_LfoFm,0.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,14},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-0.8f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Talk",{{P_Bite,0.15f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.15f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.45f},{P_Bite,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Backwards Yoi", "Ee down to oo.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,2},{P_LfoFm,0.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-1},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Talk",{{P_Bite,0.15f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.15f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.45f},{P_Bite,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Wah Wah Baby", "Oo to ah and back.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,2},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.6f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Shift,5},{P_Out,-0.8f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Talk",{{P_LfoVowel,0.25f},{P_Bite,0.15f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.15f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.4f},{P_Bite,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Yeah Yeah", "Ee, eh, ah: an attitude.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,3},{P_LfoShape,2},{P_LfoFm,0.2f},{P_LfoVowel,2.1f},{P_Vowel,1.9f},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.3f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-1.3f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Talk",{{P_LfoVowel,0.238f},{P_Bite,0.15f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.525f},{P_Bite,0.15f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.45f},{P_Bite,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Oh No", "Ah falling to oo on every beat.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,3},{P_LfoShape,2},{P_LfoFm,0.2f},{P_LfoVowel,2},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.95f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Shift,-1},{P_Out,-1.1f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Talk",{{P_LfoVowel,0.25f},{P_Bite,0.05f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.05f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.45f},{P_Bite,0.05f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Alien Phone Call", "Tiny throat, fast chatter.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,8},{P_LfoShape,5},{P_LfoFm,0.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.8f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,9},{P_Squash,0.7f},{P_Sub,0.2f},{P_Shift,9},{P_FiltType,3},{P_Cutoff,350},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.15f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.062f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.2f},{P_Bite,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Giant", "A huge throat speaking slowly.", 1, {
   {P_Algo,0},{P_Fm,0.25f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.7f},{P_Bands,32},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,10},{P_Squash,0.7f},{P_Sub,0.6f},{P_Shift,-10},{P_Out,-0.5f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Talk",{{P_Bite,0.15f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.15f},{-1,0}}}, {"Tiny",{{P_Shift,0.45f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.3f},{P_Bite,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Mumbler", "Random vowels, never the same twice.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,7},{P_LfoShape,5},{P_LfoFm,0.2f},{P_LfoVowel,3.4f},{P_Vowel,0.3f},{P_VocMix,1},{P_Bite,0.75f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-1},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Talk",{{P_LfoVowel,0.075f},{P_Bite,0.25f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.45f},{P_Bite,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Two Word Reply", "Square flip between oh and ee.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,3},{P_LfoShape,4},{P_LfoFm,0.2f},{P_LfoVowel,3},{P_Vowel,1},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_VocAtk,5},{P_Out,-2},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Talk",{{P_LfoVowel,0.125f},{P_Bite,0.15f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.75f},{P_Bite,0.15f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.043f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.45f},{P_Bite,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Bite The Vowel", "Each hit says ow. No wobble.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,3},{P_LfoFm,0},{P_LfoVowel,0},{P_Vowel,0.2f},{P_VocMix,1},{P_Bite,0.8f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.35f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_ModVowel,2.6f},{P_ModDecay,420},{P_Out,-1.6f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Talk",{{P_LfoVowel,0.25f},{P_Bite,0.2f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}},
   {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.45f},{P_Bite,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Wheel Talker", "No wobble: open the vowel with your mod wheel.", 1, {
   {P_Algo,0},{P_Fm,0.4f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,3},{P_LfoFm,0},{P_LfoVowel,0},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.8f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-1.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Talk",{{P_LfoVowel,0.25f},{P_Bite,0.2f},{P_Shift,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}},
   {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.45f},{P_Bite,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},

 // ---- Foghorns
 { "Harbour Horn", "The classic foghorn. Long notes, F0 to F2.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,900},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_Out,0.7f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.044f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.5f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.056f},{-1,0}}},
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Lighthouse", "Slow swell and a big dark room.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,220},{P_Release,900},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,700},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,600},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.6f},{P_Out,0.7f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.4f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.049f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.057f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.107f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Ship Leaving", "Falls away at the front of each note.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,600},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,0.1f},{P_ModDecay,600},{P_ModPitch,5},{P_Glide,60},{P_FiltType,1},{P_Cutoff,900},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.35f},{P_Out,-2.3f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.044f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.5f},{P_Reso,0.25f},{P_Out,0.059f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.094f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Ship Arriving", "Scoops up a fifth into the note.", 2, {
   {P_Algo,0},{P_Fm,0.15f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,420},{P_ModPitch,-7},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1700},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,17},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_W1,1},{P_Out,2.5f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.044f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.581f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.084f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Jungle Foghorn", "Rude rolling horn for breaks.", 2, {
   {P_Algo,0},{P_Fm,0.18f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,12},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,140},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,700},{P_Reso,0.45f},{P_LfoCut,0.6f},
   {P_Drive,16},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_W1,1},{P_DriveType,1},{P_Out,1.3f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.06f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Rewind Horn", "Loud, bright and shameless.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,15},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,2600},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,18},{P_Squash,0.8f},{P_Sub,0.6f},{P_Width,0.4f},{P_Space,0.15f},{P_W1,1},{P_W2,1},{P_Unison,2},{P_Detune,10},
   {P_Out,2.6f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.135f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{P_Out,0.056f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Tanker", "As low and heavy as it gets.", 2, {
   {P_Algo,0},{P_Fm,0.15f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,60},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.1f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-1},{P_Glide,60},{P_FiltType,1},{P_Cutoff,320},{P_Reso,0.2f},{P_LfoCut,0.6f},
   {P_Drive,9},{P_Squash,0.55f},{P_Sub,0.85f},{P_Width,0.25f},{P_Space,0.15f},{P_Out,-1},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.556f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.076f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.101f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.85f},{P_Cutoff,0.2f},{P_Drive,0.12f},{P_Out,0.073f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Two Tone Horn", "Rocks between two colors every beat.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,3},{P_LfoShape,4},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.2f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,500},{P_Reso,0.5f},{P_LfoCut,1.8f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.061f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.06f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Wobbling Horn", "Foghorn with an eighth-note shake.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.3f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,600},{P_Reso,0.4f},{P_LfoCut,1.7f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_Out,-1},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.037f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Triplet Horn", "Swung triplet pulses.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,6},{P_Release,260},{P_LfoRate,4},{P_LfoShape,2},{P_LfoFm,0.35f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,450},{P_Reso,0.3f},{P_LfoCut,2.2f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_Out,-1.2f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.055f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Bass House Horn", "Short, dry and bouncy.", 2, {
   {P_Algo,0},{P_Fm,0.12f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,4},{P_Release,70},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,90},{P_ModPitch,-4},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1300},{P_Reso,0.45f},{P_LfoCut,0.6f},
   {P_Drive,15},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0},{P_Decay,260},{P_Sustain,0.25f},{P_W1,2},{P_Out,4.1f},
   {-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.079f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.546f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.081f},{-1,0}}},
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Speed Garage Horn", "Organ bass that learned to honk.", 2, {
   {P_Algo,0},{P_Fm,0.1f},{P_Feedback,0.1f},{P_R2,2},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,3},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.2f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,70},{P_ModPitch,-3},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1500},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,11},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_W1,2},{P_W2,2},{P_Decay,340},{P_Sustain,0.4f},
   {P_Out,2.3f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.066f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.564f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.072f},{-1,0}}},
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Warehouse Horn", "Clipped hard with concrete echo.", 2, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,200},{P_ModPitch,-5},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1400},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,24},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.5f},{P_DriveType,1},{P_Out,2.3f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.029f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.555f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.084f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.333f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.5f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Folded Horn", "Wavefolder snarl over a clean sub.", 2, {
   {P_Algo,0},{P_Fm,0.2f},{P_Feedback,0.3f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,2000},{P_Reso,0.2f},{P_LfoCut,0.6f},
   {P_Drive,20},{P_Squash,0.55f},{P_Sub,0.7f},{P_Width,0.25f},{P_Space,0.15f},{P_DriveType,2},{P_Out,1.1f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.054f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.11f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.7f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Brass Giant", "Tuba the size of a building.", 2, {
   {P_Algo,0},{P_Fm,0.2f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,70},{P_Release,260},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.15f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,800},{P_Reso,0.3f},{P_LfoCut,1.4f},
   {P_Drive,7},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_W1,1},{P_Unison,2},{P_Detune,8},{P_Out,2.4f},
   {-1,0}
 }, {
   {"Swell",{{P_Attack,0.54f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.072f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.172f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Bwah", "Opens like a mouth: oo to ah.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,1},{P_LfoShape,3},{P_LfoFm,0},{P_LfoVowel,2.2f},{P_Vowel,0},{P_VocMix,0.95f},{P_Bite,0.75f},
   {P_Buzz,0.5f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,3000},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_ModVowel,0},{P_Out,0.5f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.068f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.046f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.072f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Bwoop", "Closes again: ah to oo.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,1},{P_LfoShape,2},{P_LfoFm,0.1f},{P_LfoVowel,2.2f},{P_Vowel,0},{P_VocMix,0.95f},{P_Bite,0.75f},
   {P_Buzz,0.5f},{P_ModFm,0.2f},{P_ModDecay,260},{P_ModPitch,3},{P_Glide,60},{P_FiltType,1},{P_Cutoff,3000},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_Out,-1.5f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.096f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.064f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.081f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Sea Monster", "The horn is alive.", 2, {
   {P_Algo,0},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,3},{P_Vowel,0.2f},{P_VocMix,0.9f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,2200},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,17},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.3f},{P_Shift,-8},{P_Bands,32},{P_Out,-1.1f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.053f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.06f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Rusty Hull", "Metal groan behind the note.", 2, {
   {P_Algo,3},{P_Fm,0.25f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.72f},{P_R4,0.5f},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.5f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1300},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,16},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_VocSource,1},{P_Out,-1.6f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.546f},{P_Reso,0.25f},{P_Out,0.044f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.04f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Distant Storm", "Far away, mostly air and reverb.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,400},{P_Release,1400},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.6f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,380},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,4},{P_Squash,0.55f},{P_Sub,0.4f},{P_Width,0.25f},{P_Space,0.95f},{P_Noise,0.8f},{P_Out,-1.7f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.311f},{P_Release,0.244f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.059f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.093f},{-1,0}}},
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.4f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}},
 }},
 { "Double Horn", "Two horns a fifth apart.", 2, {
   {P_Algo,4},{P_Fm,0.18f},{P_Feedback,0.1f},{P_R2,1.5f},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.15f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1100},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,9},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_R1,1},{P_W1,1},{P_W2,1},{P_Out,1.3f},
   {-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.524f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.08f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Octave Horn", "Honks an octave up over the sub.", 2, {
   {P_Algo,0},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,2},{P_R3,2},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-3},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1500},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,13},{P_Squash,0.55f},{P_Sub,0.75f},{P_Width,0.25f},{P_Space,0.15f},{P_R1,2},{P_Out,-1.8f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.04f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.564f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.074f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.75f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Detuned Fleet", "Five ships drifting apart.", 2, {
   {P_Algo,0},{P_Fm,0.1f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.1f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,750},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.75f},{P_Space,0.3f},{P_Unison,5},{P_Detune,36},{P_W1,1},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.071f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.121f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.25f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Glide Horn", "Hollow horn. Overlap notes for long slides.", 2, {
   {P_Algo,0},{P_Fm,0.16f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,20},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.15f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,0},{P_Glide,320},{P_FiltType,1},{P_Cutoff,1500},{P_Reso,0.45f},{P_LfoCut,0.6f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_Mode,1},{P_W1,2},{P_Out,1.7f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.093f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.564f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.087f},{-1,0}}},
   {"Slide",{{P_Glide,0.311f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Siren Horn", "Sinks an octave while you hold.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,0.1f},{P_ModDecay,1300},{P_ModPitch,12},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1200},{P_Reso,0.4f},{P_LfoCut,0.6f},
   {P_Drive,14},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_Out,-3.9f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.091f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.535f},{P_Reso,0.25f},{P_Out,0.074f},{-1,0}}}, {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.2f},{P_Out,0.088f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{P_Out,0.043f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Rising Tide", "Climbs an octave while you hold.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,1300},{P_ModPitch,-12},{P_Glide,60},{P_FiltType,1},{P_Cutoff,900},{P_Reso,0.45f},{P_LfoCut,0.6f},
   {P_Drive,14},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_Out,2.9f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.088f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.042f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.5f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.089f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Vapour Horn", "Soft and round, for deep rollers.", 2, {
   {P_Algo,0},{P_Fm,0.08f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,80},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.1f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,500},{P_Reso,0.1f},{P_LfoCut,0.6f},
   {P_Drive,3},{P_Squash,0.25f},{P_Sub,0.7f},{P_Width,0.25f},{P_Space,0.15f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.525f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.088f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.059f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.05f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.7f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Acid Horn", "Resonant sweep on every bar.", 2, {
   {P_Algo,0},{P_Fm,0.05f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,1},{P_LfoShape,0},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,260},{P_Reso,0.85f},{P_LfoCut,3},
   {P_Drive,15},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_W1,1},{P_Out,1.9f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.037f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.069f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{P_Out,0.044f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Crushed Horn", "Old sampler, old ship.", 2, {
   {P_Algo,0},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.25f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1600},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,11},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.05f},{P_Space,0.15f},{P_Crush,0.45f},{P_Out,1.3f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.053f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.573f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.051f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Radio Horn", "Narrow band, midrange only.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,2},{P_Cutoff,520},{P_Reso,0.4f},{P_LfoCut,0.5f},
   {P_Drive,20},{P_Squash,0.55f},{P_Sub,0.2f},{P_Width,0.1f},{P_Space,0.15f},{P_DriveType,1},{P_Out,2.5f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.03f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{P_Out,0.2f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.031f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Weight",{{P_Sub,0.5f},{P_Cutoff,-0.1f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Rectifier Horn", "Octave-up fuzz.", 2, {
   {P_Algo,0},{P_Fm,0.15f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,15},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1700},{P_Reso,0.25f},{P_LfoCut,0.6f},
   {P_Drive,20},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_DriveType,3},{P_Out,2.9f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.581f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.102f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{P_Out,0.097f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Panic Horn", "Fast tremble for the last drop.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,7},{P_LfoShape,0},{P_LfoFm,0.4f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-5},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1000},{P_Reso,0.3f},{P_LfoCut,1.2f},
   {P_Drive,17},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.513f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.047f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Doppler", "Passes you by.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,300},{P_Release,700},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,1800},{P_ModPitch,4},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1000},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.9f},{P_Space,0.4f},{P_Decay,1500},{P_Sustain,0.35f},{P_Out,0.9f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.355f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.057f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.067f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.513f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.132f},{P_Out,-0.195f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Steam Whistle", "Two octaves up with breath.", 2, {
   {P_Algo,0},{P_Fm,0.15f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,1},{P_VocMix,0.6f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,120},{P_ModPitch,-4},{P_Glide,60},{P_FiltType,1},{P_Cutoff,3500},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.3f},{P_Width,0.25f},{P_Space,0.4f},{P_Octave,2},{P_Noise,0.6f},{P_Out,-3.8f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.071f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Weight",{{P_Sub,0.5f},{P_Cutoff,-0.1f},{P_Out,-0.071f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Neuro Horn", "Tight foghorn with teeth.", 2, {
   {P_Algo,0},{P_Fm,0.5f},{P_Feedback,0.35f},{P_R2,1},{P_R3,3},{P_R4,2},{P_L2,0.8f},{P_L3,0.5f},{P_L4,0.2f},
   {P_Attack,6},{P_Release,260},{P_LfoRate,3},{P_LfoShape,2},{P_LfoFm,0.1f},{P_LfoVowel,2.4f},{P_Vowel,0.2f},{P_VocMix,0.6f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,2600},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,19},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_VocSource,1},{P_DriveType,2},{P_Out,-0.8f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.056f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.056f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.041f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Half Time Horn", "One slow opening per half bar.", 2, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,1},{P_LfoShape,3},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,180},{P_Reso,0.5f},{P_LfoCut,3.4f},
   {P_Drive,13},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.051f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.086f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Horn Stab", "One hit, then gone.", 2, {
   {P_Algo,0},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,2},{P_Release,160},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,80},{P_ModPitch,-5},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1800},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,14},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.35f},{P_Decay,420},{P_Sustain,0},{P_W1,1},{P_Out,3.7f},
   {-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.049f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.589f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.063f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Reese Horn", "Detuned saws with a horn's swell.", 2, {
   {P_Algo,2},{P_Fm,0.12f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.8f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,480},{P_Reso,0.3f},{P_LfoCut,1.4f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.55f},{P_Space,0.15f},{P_W1,1},{P_W3,1},{P_Unison,4},{P_Detune,24},
   {P_Out,0.8f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.065f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.046f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Notch Horn", "Hollow, phasing and strange.", 2, {
   {P_Algo,0},{P_Fm,0.2f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.35f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,4},{P_Cutoff,400},{P_Reso,0.1f},{P_LfoCut,3},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.15f},{P_W1,1},{P_Out,1.9f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.044f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.05f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.068f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Abyss", "Descends forever. Hold one note.", 2, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,35},{P_Release,1200},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.3f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,3000},{P_ModPitch,24},{P_Glide,60},{P_FiltType,1},{P_Cutoff,700},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,12},{P_Squash,0.55f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.7f},{P_Octave,-1},{P_Out,-3},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.06f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Lift",{{P_ModPitch,-0.3f},{P_Out,0.098f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{P_Out,0.068f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Morning Fog", "Gentle hum with a vowel inside.", 2, {
   {P_Algo,0},{P_Fm,0.05f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,150},{P_Release,700},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.6f},{P_VocMix,0.8f},{P_Bite,0.4f},
   {P_Buzz,0.7f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,1200},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,2},{P_Squash,0.2f},{P_Sub,0.6f},{P_Width,0.25f},{P_Space,0.45f},{P_Out,2.1f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.451f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.072f},{-1,0}}}, {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{P_Out,-0.114f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.535f},{P_Reso,0.25f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.123f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Dread Horn", "Dark, half-rectified, slow.", 2, {
   {P_Algo,0},{P_Fm,0.4f},{P_Feedback,0.5f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.3f},{P_L4,0.2f},
   {P_Attack,120},{P_Release,260},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,0.2f},{P_VocMix,0.6f},{P_Bite,0.4f},
   {P_Buzz,0.3f},{P_ModFm,-0.25f},{P_ModDecay,260},{P_ModPitch,-2},{P_Glide,60},{P_FiltType,1},{P_Cutoff,550},{P_Reso,0.3f},{P_LfoCut,0.6f},
   {P_Drive,14},{P_Squash,0.55f},{P_Sub,0.7f},{P_Width,0.25f},{P_Space,0.15f},{P_DriveType,3},{P_Shift,-6},{P_Out,1.1f},{-1,0}
 }, {
   {"Swell",{{P_Attack,0.478f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.039f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.072f},{-1,0}}},
   {"Slide",{{P_Glide,0.601f},{P_ModPitch,-0.16f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.7f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},

 // ---- Metal
 { "Metal Throat", "The vocoder is fed by a second FM voice.", 3, {
   {P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.45f},{P_R2,2},{P_R3,3.5f},{P_R4,7},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,6},{P_LfoShape,1},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,20},{P_DriveType,2},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_W4,3},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Metal",{{P_R3,0.23f},{P_R4,0.235f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.25f},{P_LfoVowel,0.1f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{P_Out,0.059f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Bit rot",{{P_Crush,0.96f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.034f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Anvil", "Bell strike on every note, growl behind it.", 3, {
   {P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.45f},{P_R2,3.5f},{P_R3,7.1f},{P_R4,11},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,3},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,14},{P_DriveType,1},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_ModFm,0.7f},{P_ModDecay,90},{P_Out,-0.6f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Metal",{{P_R3,0.23f},{P_R4,0.114f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.25f},{P_LfoVowel,0.1f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.047f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Scrap Yard", "Clashing ratios and sample crush.", 3, {
   {P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.45f},{P_R2,1.73f},{P_R3,4.21f},{P_R4,9.3f},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,7},{P_LfoShape,5},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,17},{P_DriveType,2},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_Crush,0.35f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Metal",{{P_R3,0.23f},{P_R4,0.16f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Growl",{{P_Fm,0.5f},{P_Feedback,0.55f},{P_LfoFm,0.192f},{-1,0}}}, {"Talk",{{P_VocMix,0.25f},{P_LfoVowel,0.1f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.031f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Tin Snake", "Thin, bright and slithering.", 3, {
   {P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.45f},{P_R2,4},{P_R3,5.5f},{P_R4,7},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.9f},{P_Bite,0.7f},{P_Shift,7},
   {P_Drive,20},{P_DriveType,2},{P_Squash,0.8f},{P_Sub,0.3f},{P_Width,0.6f},{P_Buzz,0.1f},{P_LfoCut,1.5f},{P_FiltType,2},{P_Cutoff,1800},
   {P_Reso,0.3f},{-1,0}
 }, {
   {"Metal",{{P_R3,0.23f},{P_R4,0.235f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.1f},{P_LfoVowel,0.1f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{P_Out,0.047f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Submarine Door", "Slow groan through a big pipe.", 3, {
   {P_Algo,3},{P_Fm,0.4f},{P_Feedback,0.45f},{P_R2,0.5f},{P_R3,1.5f},{P_R4,3.02f},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,-9},
   {P_Drive,12},{P_DriveType,0},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_Space,0.35f},{P_Out,-1.2f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.25f},{P_LfoVowel,0.1f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{P_Out,-0.037f},{-1,0}}},
 }},
 { "Circuit Bend", "Rectified and unstable.", 3, {
   {P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.8f},{P_R2,1},{P_R3,2.5f},{P_R4,7},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,8},{P_LfoShape,5},{P_LfoFm,0.7f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,22},{P_DriveType,3},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_Out,3.9f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Metal",{{P_R3,0.23f},{P_R4,0.235f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Growl",{{P_Fm,0.5f},{P_Feedback,0.2f},{P_LfoFm,0.15f},{-1,0}}}, {"Talk",{{P_VocMix,0.25f},{P_LfoVowel,0.1f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.389f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.09f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Knife Sharpener", "Sixteenth scrapes.", 3, {
   {P_Algo,3},{P_Fm,0.65f},{P_Feedback,0.45f},{P_R2,5},{P_R3,8},{P_R4,13},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,7},{P_LfoShape,2},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,4},
   {P_Drive,15},{P_DriveType,2},{P_Squash,0.8f},{P_Sub,0.4f},{P_Width,0.6f},{P_VocRel,8},{P_Out,-0.9f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Metal",{{P_R3,0.2f},{P_R4,0.064f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.25f},{P_LfoVowel,0.1f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{P_Out,0.058f},{-1,0}}},
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Robot Stomach", "Digestive triplets.", 3, {
   {P_Algo,3},{P_Fm,0.6f},{P_Feedback,0.45f},{P_R2,1},{P_R3,1.5f},{P_R4,2.5f},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,4},{P_LfoShape,0},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.95f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,16},{P_DriveType,0},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_Bands,14},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.05f},{P_LfoVowel,0.1f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.064f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Rust", "Dirty noise riding the bass.", 3, {
   {P_Algo,3},{P_Fm,0.45f},{P_Feedback,0.45f},{P_R2,2},{P_R3,3.5f},{P_R4,7},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,5},{P_LfoShape,1},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,1},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,18},{P_DriveType,1},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_Noise,0.7f},{P_Buzz,0.2f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Metal",{{P_R3,0.368f},{P_R4,0.235f},{P_L3,0.56f},{P_Fm,0.192f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_LfoVowel,0.1f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.048f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Foundry", "Heavy fold with a square wobble.", 3, {
   {P_Algo,3},{P_Fm,0.35f},{P_Feedback,0.45f},{P_R2,2},{P_R3,3},{P_R4,5},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,5},{P_LfoShape,4},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,24},{P_DriveType,2},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_W1,2},{P_Out,0.9f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.25f},{P_LfoVowel,0.1f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.333f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{P_Out,0.037f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.037f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Glass Jaw", "Clean FM glass, hardly any dirt.", 3, {
   {P_Algo,3},{P_Fm,0.28f},{P_Feedback,0.1f},{P_R2,3},{P_R3,7},{P_R4,9},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,3},{P_LfoShape,1},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.35f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,3},{P_DriveType,0},{P_Squash,0.55f},{P_Sub,0.45f},{P_Width,0.6f},{P_Out,-3.9f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Metal",{{P_R3,0.23f},{P_R4,0.169f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.65f},{P_LfoVowel,0.1f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.039f},{-1,0}}},
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.048f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},

 // ---- Screeches
 { "Screech Answer", "The high reply between growls. Play C3 and up.", 4, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,7},{P_LfoShape,2},{P_LfoFm,0.35f},{P_LfoVowel,1.6f},{P_Vowel,2.2f},{P_Shift,4},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,12},
   {P_ModDecay,90},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_Out,-0.5f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.038f},{-1,0}}}, {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.3f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.3f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Kettle", "Rising whistle on every note.", 4, {
   {P_Algo,1},{P_Fm,0.35f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,9},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,1},{P_Vowel,2.2f},{P_Shift,4},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,-24},
   {P_ModDecay,500},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.038f},{-1,0}}}, {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.3f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.3f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Seagull Attack", "Falling cry with a fast flutter.", 4, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,8},{P_LfoShape,0},{P_LfoFm,0.35f},{P_LfoVowel,2},{P_Vowel,1.8f},{P_Shift,7},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,19},
   {P_ModDecay,380},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.038f},{-1,0}}}, {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.3f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.3f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Tyre Marks", "Long slide between notes. Play legato.", 4, {
   {P_Algo,1},{P_Fm,0.6f},{P_Feedback,0.65f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,9},{P_LfoShape,2},{P_LfoFm,0.35f},{P_LfoVowel,1.6f},{P_Vowel,2.2f},{P_Shift,4},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,0},
   {P_ModDecay,90},{P_Glide,260},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_Mode,1},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Slide",{{P_Glide,0.356f},{P_ModPitch,-0.1f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.3f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.3f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Dentist", "Thin, bright drill.", 4, {
   {P_Algo,1},{P_Fm,0.35f},{P_Feedback,0.5f},{P_R2,1},{P_R3,8},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,9},{P_LfoShape,4},{P_LfoFm,0.35f},{P_LfoVowel,1.6f},{P_Vowel,2.2f},{P_Shift,9},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,5},
   {P_ModDecay,90},{P_Glide,45},{P_Unison,1},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.35f},
   {P_Space,0.2f},{P_FiltType,3},{P_Cutoff,900},{P_Out,-1.5f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.046f},{-1,0}}}, {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Baby Dragon", "A small throat with a big temper.", 4, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,6},{P_LfoShape,1},{P_LfoFm,0.35f},{P_LfoVowel,2.6f},{P_Vowel,1.2f},{P_Shift,8},{P_VocMix,0.95f},{P_Bite,0.8f},{P_ModPitch,7},
   {P_ModDecay,90},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.3f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.3f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Siren Call", "Pitch falls and the vowel opens.", 4, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.35f},{P_LfoVowel,0.5f},{P_Vowel,3.4f},{P_Shift,4},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,24},
   {P_ModDecay,900},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.35f},{P_ModVowel,-2},{P_Out,-0.6f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.039f},{-1,0}}}, {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.3f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.3f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Modem", "Square flips and sample crush.", 4, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,8},{P_LfoShape,4},{P_LfoFm,0.8f},{P_LfoVowel,3},{P_Vowel,0.8f},{P_Shift,4},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,0},
   {P_ModDecay,90},{P_Glide,45},{P_Unison,1},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.4f},
   {P_Space,0.2f},{P_Crush,0.4f},{P_Bands,12},{P_Out,-0.8f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.1f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Hot Wire", "Feedback right at the edge.", 4, {
   {P_Algo,1},{P_Fm,0.4f},{P_Feedback,0.95f},{P_R2,1},{P_R3,4},{P_R4,2},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.8f},
   {P_LfoRate,7},{P_LfoShape,0},{P_LfoFm,0.35f},{P_LfoVowel,1.6f},{P_Vowel,2.2f},{P_Shift,4},{P_VocMix,0.4f},{P_Bite,0.6f},{P_ModPitch,12},
   {P_ModDecay,90},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,20},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_Out,0.9f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.05f},{P_LfoFm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{P_VocMix,0.6f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}},
   {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.05f},{P_Out,0.038f},{-1,0}}}, {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.3f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.3f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Laser Hen", "Two-octave blip, sixteenth clucks.", 4, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,7},{P_LfoShape,3},{P_LfoFm,0.35f},{P_LfoVowel,3},{P_Vowel,0.8f},{P_Shift,4},{P_VocMix,0.9f},{P_Bite,0.6f},{P_ModPitch,24},
   {P_ModDecay,45},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_Decay,160},{P_Sustain,0.4f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.3f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.3f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Tin Whistle Riot", "Hollow squares in unison.", 4, {
   {P_Algo,1},{P_Fm,0.22f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,8},{P_LfoShape,2},{P_LfoFm,0.35f},{P_LfoVowel,1.6f},{P_Vowel,2.2f},{P_Shift,4},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,3},
   {P_ModDecay,90},{P_Glide,45},{P_Unison,5},{P_Detune,26},{P_Drive,9},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_W1,2},{P_W2,2},{P_Out,-1.5f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.049f},{-1,0}}}, {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Fatter",{{P_Detune,0.35f},{P_Width,0.3f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.3f},{P_Release,0.15f},{-1,0}}},
 }},

 // ---- Fills and Stutters
 { "Machine Gun", "Fast stutter for fills.", 5, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,8},{P_LfoShape,2},{P_LfoFm,0.6f},{P_LfoVowel,3},{P_Vowel,0.6f},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,1200},{P_LfoCut,3},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{-1,0}
 }, {
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.535f},{P_Reso,0.25f},{P_Out,0.044f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.18f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Snare Roll Bass", "Thirty-second chatter.", 5, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,9},{P_LfoShape,2},{P_LfoFm,0.8f},{P_LfoVowel,1.2f},{P_Vowel,2},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,900},{P_LfoCut,4},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{-1,0}
 }, {
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.5f},{P_Reso,0.25f},{-1,0}}}, {"Vowel",{{P_Vowel,-0.5f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.2f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.158f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Triplet Trip", "Triplet gate with a hollow middle.", 5, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,0},{P_LfoRate,6},{P_LfoShape,4},{P_LfoFm,0.6f},{P_LfoVowel,3},{P_Vowel,0.6f},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,4},{P_Cutoff,700},{P_LfoCut,2.5f},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Reso,0.6f},
   {P_Out,-0.7f},{-1,0}
 }, {
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.2f},{P_LfoVowel,0.125f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.186f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Dice Roll", "Random every sixteenth.", 5, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,7},{P_LfoShape,5},{P_LfoFm,0.6f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,500},{P_LfoCut,4},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{-1,0}
 }, {
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.2f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.179f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Helicopter", "Slow blades, chopped low end.", 5, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,6},{P_LfoShape,2},{P_LfoFm,0.6f},{P_LfoVowel,1},{P_Vowel,0.6f},{P_VocMix,0.4f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,220},{P_LfoCut,4.5f},{P_Drive,14},{P_DriveType,0},{P_Squash,0.75f},{P_Sub,0.4f},{P_Reso,0.45f},
   {-1,0}
 }, {
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.6f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.185f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Zipper", "Upward sixteenth zips.", 5, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,1},{P_LfoRate,7},{P_LfoShape,3},{P_LfoFm,0.6f},{P_LfoVowel,3},{P_Vowel,0.6f},{P_VocMix,0.5f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,300},{P_LfoCut,5},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Reso,0.7f},
   {P_Out,-0.6f},{-1,0}
 }, {
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Vowel",{{P_Vowel,0.85f},{P_Bite,0.3f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.166f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Broken Clock", "Quarter triplets that lurch.", 5, {
   {P_Algo,1},{P_Fm,0.2f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,0},{P_LfoRate,4},{P_LfoShape,5},{P_LfoFm,0.9f},{P_LfoVowel,3.6f},{P_Vowel,0.2f},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Out,-0.9f},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.05f},{-1,0}}}, {"Talk",{{P_VocMix,0.2f},{P_LfoVowel,0.05f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.174f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Turbine", "Constant fast ripple under held notes.", 5, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,9},{P_LfoShape,0},{P_LfoFm,0.6f},{P_LfoVowel,1.5f},{P_Vowel,1.2f},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,1600},{P_LfoCut,1.5f},{P_Drive,18},{P_DriveType,0},{P_Squash,0.75f},{P_Sub,0.4f},{P_Unison,3},
   {P_Detune,20},{P_Width,0.7f},{P_Out,0.6f},{-1,0}
 }, {
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.573f},{P_Reso,0.25f},{P_Out,0.089f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.2f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.216f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.3f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Popcorn", "Short bursts. Play fast notes.", 5, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,7},{P_LfoShape,2},{P_LfoFm,0.6f},{P_LfoVowel,3},{P_Vowel,0.6f},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,2000},{P_LfoCut,2},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Decay,90},
   {P_Sustain,0},{P_Release,30},{P_ModFm,0.6f},{P_ModDecay,50},{P_ModPitch,12},{P_Space,0.12f},{P_Attack,0},{P_Out,4.2f},{-1,0}
 }, {
   {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.152f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Talk",{{P_VocMix,0.2f},{P_LfoVowel,0.125f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.07f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Bit Rattle", "Crushed gate, eight-bit edges.", 5, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,8},{P_LfoShape,4},{P_LfoFm,0.6f},{P_LfoVowel,3},{P_Vowel,0.6f},{P_VocMix,0.6f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Crush,0.6f},
   {P_Unison,1},{P_Width,0.2f},{P_Reso,0.1f},{-1,0}
 }, {
   {"Octave up",{{P_Octave,0.17f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Giant",{{P_Shift,-0.5f},{-1,0}}}, {"Talk",{{P_VocMix,0.4f},{P_LfoVowel,0.125f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}},
   {"Filth",{{P_Drive,0.5f},{P_Crush,0.352f},{P_Squash,0.25f},{P_Feedback,0.24f},{-1,0}}}, {"Metal",{{P_R3,0.368f},{P_R4,0.315f},{P_L3,0.5f},{P_Fm,0.192f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.164f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Brake Check", "A stutter that slows the vowel down.", 5, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,3},{P_LfoShape,2},{P_LfoFm,0.9f},{P_LfoVowel,1},{P_Vowel,0.6f},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,2},{P_Cutoff,600},{P_LfoCut,2.5f},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_ModVowel,3},
   {P_ModDecay,600},{P_Out,-1.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{P_Out,0.099f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Talk",{{P_VocMix,0.2f},{P_LfoVowel,0.25f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}},
   {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.271f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},

 // ---- Reese and Neuro
 { "Dark Reese", "Wide detuned saws with a slow filter.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,22},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,900},{P_LfoCut,1.6f},{P_Reso,0.2f},
   {P_Drive,10},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,2.4f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.5f},{P_Reso,0.25f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Tunnel Reese", "Notch sweep, drum and bass style.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,28},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,4},{P_Cutoff,600},{P_LfoCut,3},{P_Reso,0.15f},
   {P_Drive,14},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,2},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Neuro Snap", "Tight, modern and mid-heavy.", 6, {
   {P_Algo,2},{P_Fm,0.5f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,2},{P_Detune,9},{P_LfoRate,5},{P_LfoShape,2},{P_LfoFm,0.2f},{P_LfoVowel,2.6f},
   {P_Vowel,1},{P_VocMix,0.6f},{P_Buzz,0.5f},{P_Bite,0.7f},{P_ModFm,0.4f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {P_Drive,18},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_ModDecay,80},{P_DriveType,2},{P_Out,2.8f},{-1,0}
 }, {
   {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.4f},{P_LfoVowel,0.175f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Techstep", "Hard-clipped Reese, no mercy.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,30},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,1600},{P_LfoCut,0.8f},{P_Reso,0.2f},
   {P_Drive,24},{P_Squash,0.8f},{P_Sub,0.5f},{P_Width,0.6f},{P_DriveType,1},{P_Out,2.9f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.573f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.333f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Liquid Floor", "Soft and warm for rollers.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,3},{P_Detune,14},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,420},{P_LfoCut,0.8f},{P_Reso,0.2f},
   {P_Drive,4},{P_Squash,0.3f},{P_Sub,0.65f},{P_Width,0.35f},{P_Out,1.6f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.65f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Phase Worm", "Vocoder combing a wide saw.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,18},{P_LfoRate,3},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,3},
   {P_Vowel,0.2f},{P_VocMix,0.85f},{P_Buzz,0.5f},{P_Bite,0.5f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {P_Drive,10},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_VocSource,1},{P_Bands,32},{P_Out,-1.7f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_VocMix,0.15f},{P_LfoVowel,0.125f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Hoover Bass", "Pitch dip and stacked squares.", 6, {
   {P_Algo,5},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,2},{P_W3,1},{P_R2,2},{P_R3,0.5f},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.7f},{P_L3,0.6f},{P_L4,0.3f},{P_Unison,5},{P_Detune,34},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,3000},{P_LfoCut,0.5f},{P_Reso,0.2f},
   {P_Drive,9},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_W2,2},{P_ModPitch,-7},{P_ModDecay,130},{P_Glide,70},{P_Out,2.1f},
   {-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.039f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Night Bus", "Low-pass rumble, slow triplets.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,22},{P_LfoRate,2},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,260},{P_LfoCut,2.6f},{P_Reso,0.4f},
   {P_Drive,13},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,2.5f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Wasp Nest", "Buzzing high mids on a steady sub.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,2},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,40},{P_LfoRate,7},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,3},{P_Cutoff,450},{P_LfoCut,1.2f},{P_Reso,0.2f},
   {P_Drive,17},{P_Squash,0.6f},{P_Sub,0.6f},{P_Width,0.6f},{P_DriveType,2},{P_Out,2.6f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Fuller",{{P_Cutoff,-0.4f},{P_Reso,0.25f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.6f},{P_Cutoff,0.2f},{P_Drive,0.12f},{P_Out,0.231f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Data Stream", "Random filter steps in sixteenths.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,3},{P_Detune,22},{P_LfoRate,7},{P_LfoShape,5},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,2},{P_Cutoff,500},{P_LfoCut,3},{P_Reso,0.55f},
   {P_Drive,16},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,4.3f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{P_Out,0.161f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Rolling Fog", "Dark rolling bass, quarter breathing.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,22},{P_LfoRate,3},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,350},{P_LfoCut,1.8f},{P_Reso,0.3f},
   {P_Drive,12},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,2.5f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Two Step Reese", "Moves every half beat.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,20},{P_LfoRate,5},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,500},{P_LfoCut,1.5f},{P_Reso,0.2f},
   {P_Drive,11},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,2.4f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Razor Wire", "High-passed Reese that cuts through.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,34},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,3},{P_Cutoff,700},{P_LfoCut,0.8f},{P_Reso,0.2f},
   {P_Drive,21},{P_Squash,0.6f},{P_Sub,0.65f},{P_Width,0.6f},{P_DriveType,1},{P_Out,2.4f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Fuller",{{P_Cutoff,-0.4f},{P_Reso,0.25f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.417f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.65f},{P_Cutoff,0.2f},{P_Drive,0.12f},{P_Out,0.236f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Black Ice", "Cold, smooth and slightly wide.", 6, {
   {P_Algo,2},{P_Fm,0.08f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,3},{P_Detune,11},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,650},{P_LfoCut,0.6f},{P_Reso,0.2f},
   {P_Drive,3},{P_Squash,0.3f},{P_Sub,0.5f},{P_Width,0.45f},{P_Out,4.1f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Tectonic", "A detune so slow it feels like weather.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,5},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,280},{P_LfoCut,2},{P_Reso,0.2f},
   {P_Drive,15},{P_Squash,0.6f},{P_Sub,0.75f},{P_Width,0.6f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.56f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.75f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Swarm", "Sixty cents of chaos.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,60},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,2400},{P_LfoCut,0.5f},{P_Reso,0.2f},
   {P_Drive,13},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,1},{P_Out,1.7f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Neuro Zip", "Upward zips in sixteenths.", 6, {
   {P_Algo,2},{P_Fm,0.45f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,1},{P_Detune,22},{P_LfoRate,7},{P_LfoShape,3},{P_LfoFm,0.2f},{P_LfoVowel,3},
   {P_Vowel,0.2f},{P_VocMix,0.5f},{P_Buzz,0.5f},{P_Bite,0.7f},{P_ModFm,0},{P_FiltType,2},{P_Cutoff,500},{P_LfoCut,3},{P_Reso,0.5f},
   {P_Drive,17},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_VocSource,1},{P_DriveType,2},{P_Out,3.4f},{-1,0}
 }, {
   {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Talk",{{P_VocMix,0.5f},{P_LfoVowel,0.125f},{P_Bite,0.3f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.034f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{P_Out,0.116f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Neuro Growler", "Talking neuro with a fat middle.", 6, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.4f},{P_W1,0},{P_W3,1},{P_R2,1},{P_R3,3},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.75f},{P_L3,0.4f},{P_L4,0.3f},{P_Unison,2},{P_Detune,8},{P_LfoRate,5},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,3},
   {P_Vowel,0.3f},{P_VocMix,0.8f},{P_Buzz,0.5f},{P_Bite,0.75f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {P_Drive,17},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_DriveType,2},{P_Out,1.7f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.2f},{P_LfoVowel,0.125f},{P_Bite,0.25f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Neuro Lead Pipe", "Hollow metal tube.", 6, {
   {P_Algo,3},{P_Fm,0.4f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,2.01f},{P_R3,5.03f},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,1},{P_Detune,22},{P_LfoRate,3},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,2.4f},
   {P_Vowel,1},{P_VocMix,0.7f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,4},{P_Cutoff,900},{P_LfoCut,2},{P_Reso,0.2f},
   {P_Drive,15},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_VocSource,1},{P_Bands,32},{P_Shift,-4},{P_DriveType,2},{P_Out,-0.7f},
   {-1,0}
 }, {
   {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Bit rot",{{P_Crush,0.96f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_VocMix,0.3f},{P_LfoVowel,0.2f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Cyborg Walk", "Eighths that change color each step.", 6, {
   {P_Algo,2},{P_Fm,0.4f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,2},{P_Detune,22},{P_LfoRate,5},{P_LfoShape,5},{P_LfoFm,0.2f},{P_LfoVowel,3.6f},
   {P_Vowel,0.1f},{P_VocMix,0.7f},{P_Buzz,0.5f},{P_Bite,0.6f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {P_Drive,16},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_VocSource,1},{P_DriveType,2},{P_Out,2.2f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_VocMix,0.3f},{P_LfoVowel,0.05f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Spinal Tap Out", "Tight stab-like neuro.", 6, {
   {P_Algo,2},{P_Fm,0.35f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,2},{P_Detune,22},{P_LfoRate,5},{P_LfoShape,1},{P_LfoFm,0},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.55f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0.6f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {P_Drive,18},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Decay,200},{P_Sustain,0.2f},{P_Release,60},{P_ModDecay,90},{P_DriveType,1},
   {P_Out,5.6f},{-1,0}
 }, {
   {"Fatter",{{P_Unison,0.75f},{P_Detune,0.56f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.448f},{P_Cutoff,-0.48f},{P_LfoFm,0.192f},{P_Drive,0.16f},{-1,0}}}, {"Talk",{{P_VocMix,0.45f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Drive,0.192f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Bandpass Bully", "All midrange, all the time.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,22},{P_LfoRate,3},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,2},{P_Cutoff,480},{P_LfoCut,2.2f},{P_Reso,0.6f},
   {P_Drive,22},{P_Squash,0.85f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,3.8f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.389f},{P_Crush,0.22f},{P_Squash,0.15f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{P_Out,0.106f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Comb Over", "Vocoder bands as a comb filter.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,24},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,4},
   {P_Vowel,0},{P_VocMix,1},{P_Buzz,1},{P_Bite,0.9f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {P_Drive,10},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_VocSource,1},{P_Bands,14},{P_Out,-1.2f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_Bite,0.1f},{P_Shift,0.12f},{-1,0}}},
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Phase Cannon", "Notch sweep every beat.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,26},{P_LfoRate,3},{P_LfoShape,2},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,4},{P_Cutoff,300},{P_LfoCut,4},{P_Reso,0},
   {P_Drive,15},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,2.1f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Half Step Reese", "Big gaps, long notes.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,30},{P_LfoRate,1},{P_LfoShape,2},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,240},{P_LfoCut,3.2f},{P_Reso,0.35f},
   {P_Drive,16},{P_Squash,0.6f},{P_Sub,0.65f},{P_Width,0.6f},{P_Out,1.1f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.65f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Subterranean", "Barely opens at all.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,16},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,160},{P_LfoCut,1.2f},{P_Reso,0.25f},
   {P_Drive,18},{P_Squash,0.6f},{P_Sub,0.8f},{P_Width,0.3f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.8f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Paranoia", "Trembling and restless.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,27},{P_LfoRate,8},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,800},{P_LfoCut,1.4f},{P_Reso,0.4f},
   {P_Drive,14},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,1.6f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Hollow Point", "Square-wave Reese with no top.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,2},{P_W3,2},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,17},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,700},{P_LfoCut,1.6f},{P_Reso,0.15f},
   {P_Drive,10},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,1.2f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Octave Reese", "Saw plus its lower octave.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,0.5f},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.9f},{P_L4,0.3f},{P_Unison,5},{P_Detune,19},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,1100},{P_LfoCut,1.2f},{P_Reso,0.2f},
   {P_Drive,12},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,1.7f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.524f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Fifth Column", "A fifth hidden in the detune.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1.5f},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.6f},{P_L4,0.3f},{P_Unison,5},{P_Detune,14},{P_LfoRate,1},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,1000},{P_LfoCut,1.6f},{P_Reso,0.2f},
   {P_Drive,11},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,2.3f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.513f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Minor Threat", "Tight detune, clipped to bits.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,3},{P_Detune,9},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,1900},{P_LfoCut,0.4f},{P_Reso,0.2f},
   {P_Drive,30},{P_Squash,0.9f},{P_Sub,0.5f},{P_Width,0.6f},{P_DriveType,1},{P_Out,4.5f},{-1,0}
 }, {
   {"Fatter",{{P_Unison,0.5f},{P_Detune,0.56f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.596f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.167f},{P_Crush,0.22f},{P_Squash,0.1f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Fold Reese", "Wavefolded saws, complex top.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,21},{P_LfoRate,3},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,1300},{P_LfoCut,1.2f},{P_Reso,0.2f},
   {P_Drive,22},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_DriveType,2},{P_Out,3.4f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.546f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.389f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Rectified Reese", "Octave fuzz over a clean sub.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,23},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,1500},{P_LfoCut,1.6f},{P_Reso,0.2f},
   {P_Drive,19},{P_Squash,0.6f},{P_Sub,0.7f},{P_Width,0.6f},{P_DriveType,3},{P_Out,1.6f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.564f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.7f},{P_Cutoff,0.2f},{P_Drive,0.12f},{P_Out,0.077f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Lo-Fi Roller", "Sampled in 1994.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,25},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,900},{P_LfoCut,1.6f},{P_Reso,0.2f},
   {P_Drive,8},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.2f},{P_Crush,0.42f},{P_Out,2},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.58f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.5f},{P_Reso,0.25f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Rave Reese", "Bright, wide and hopeful.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,38},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,4500},{P_LfoCut,0.4f},{P_Reso,0.2f},
   {P_Drive,6},{P_Squash,0.6f},{P_Sub,0.35f},{P_Width,0.9f},{P_Space,0.3f},{P_Out,2.6f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.053f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Weight",{{P_Sub,0.5f},{P_Cutoff,-0.1f},{P_Out,-0.061f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.1f},{P_Release,0.15f},{P_Out,-0.032f},{-1,0}}},
 }},
 { "Sine Neuro", "FM sines only, very clean edges.", 6, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.2f},{P_W1,0},{P_W3,0},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.8f},{P_L3,0.5f},{P_L4,0.3f},{P_Unison,2},{P_Detune,7},{P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.4f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {P_Drive,9},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,0.6f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Glitch Vertebrae", "Random thirty-seconds.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,2},{P_Detune,22},{P_LfoRate,9},{P_LfoShape,5},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.3f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,2},{P_Cutoff,350},{P_LfoCut,4},{P_Reso,0.65f},
   {P_Drive,17},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_DriveType,2},{P_Out,4.6f},{-1,0}
 }, {
   {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{P_Out,0.183f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Liquid Metal", "Vocoder ripples across saws.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,15},{P_LfoRate,7},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,2},
   {P_Vowel,0.8f},{P_VocMix,0.9f},{P_Buzz,0.8f},{P_Bite,0.5f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {P_Drive,8},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Bands,32},{P_Out,1.5f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.1f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{P_Out,-0.031f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Vowel Reese", "Oo to ah over a whole bar.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,22},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,2.2f},
   {P_Vowel,0},{P_VocMix,0.85f},{P_Buzz,1},{P_Bite,0.65f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {P_Drive,11},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,-0.9f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.15f},{P_LfoVowel,0.225f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Dive Bomber", "Each note falls from an octave up.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,24},{P_LfoRate,3},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,1200},{P_LfoCut,1.6f},{P_Reso,0.2f},
   {P_Drive,16},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_ModPitch,12},{P_ModDecay,260},{P_Out,1},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.535f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Creeping Reese", "Slides between every note.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,20},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,520},{P_LfoCut,1.3f},{P_Reso,0.2f},
   {P_Drive,13},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Mode,1},{P_Glide,240},{P_Out,2.2f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Reactor", "Fast pulse at the core.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,18},{P_LfoRate,7},{P_LfoShape,4},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,300},{P_LfoCut,2.6f},{P_Reso,0.45f},
   {P_Drive,17},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,2.3f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Torque", "Rising sixteenths, clipped.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,2},{P_Detune,12},{P_LfoRate,7},{P_LfoShape,3},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,280},{P_LfoCut,3},{P_Reso,0.3f},
   {P_Drive,21},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_DriveType,1},{P_Out,4.1f},{-1,0}
 }, {
   {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Filth",{{P_Drive,0.417f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Overcast", "Reese as a pad. Long and sad.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,26},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,700},{P_LfoCut,1.6f},{P_Reso,0.2f},
   {P_Drive,3},{P_Squash,0.3f},{P_Sub,0.3f},{P_Width,0.95f},{P_Attack,300},{P_Release,1400},{P_Space,0.7f},{P_Out,1.6f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Weight",{{P_Sub,0.5f},{P_Cutoff,-0.1f},{-1,0}}}, {"Giant",{{P_Shift,-0.5f},{P_VocMix,0.75f},{-1,0}}},
 }},
 { "Titanium", "Hard, bright, FM on saws.", 6, {
   {P_Algo,2},{P_Fm,0.55f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,3},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.7f},{P_Unison,3},{P_Detune,13},{P_LfoRate,5},{P_LfoShape,1},{P_LfoFm,0.3f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,3200},{P_LfoCut,1.6f},{P_Reso,0.2f},
   {P_Drive,18},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_DriveType,2},{P_Out,1.7f},{-1,0}
 }, {
   {"Fatter",{{P_Unison,0.5f},{P_Detune,0.56f},{P_Width,0.4f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Snake Charmer", "Resonant line weaving through.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,16},{P_LfoRate,1},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,380},{P_LfoCut,2.6f},{P_Reso,0.88f},
   {P_Drive,11},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,1.2f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.12f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Machine Funk", "Swung and percussive.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,14},{P_LfoRate,6},{P_LfoShape,2},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,260},{P_LfoCut,3.4f},{P_Reso,0.4f},
   {P_Drive,14},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Decay,300},{P_Sustain,0.5f},{P_Release,70},{P_Out,3.3f},{-1,0}
 }, {
   {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Talk",{{P_VocMix,0.7f},{P_LfoVowel,0.25f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Event Horizon", "Notches, vowels and slow drift.", 6, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,32},{P_LfoRate,0},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,3},
   {P_Vowel,0.2f},{P_VocMix,0.6f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,4},{P_Cutoff,700},{P_LfoCut,2.5f},{P_Reso,0.2f},
   {P_Drive,14},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Space,0.35f},{P_Out,1.3f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Talk",{{P_VocMix,0.4f},{P_LfoVowel,0.125f},{P_Bite,0.35f},{P_Shift,0.12f},{-1,0}}},
   {"Breath",{{P_Noise,0.92f},{P_Buzz,-0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Lift off",{{P_Sub,-0.5f},{P_Cutoff,0.2f},{P_Drive,0.12f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},

 // ---- Subs and 808s
 { "Pure Sub", "A clean sine and nothing else.", 7, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,0},{P_Squash,0},{P_Sub,1},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_L1,0},
   {P_Out,-1.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.319f},{-1,0}}}, {"Octave up",{{P_Octave,0.17f},{P_Out,-0.057f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.102f},{-1,0}}},
   {"Slide",{{P_Glide,0.88f},{P_ModPitch,-0.16f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{P_VocMix,0.6f},{-1,0}}}, {"Breath",{{P_Noise,0.92f},{P_Buzz,-0.3f},{P_VocMix,0.7f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
 }},
 { "Warm Sub", "Sine with enough edge for small speakers.", 7, {
   {P_Algo,0},{P_Fm,0.12f},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,8},{P_Squash,0.2f},{P_Sub,0.8f},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_L1,0.7f},
   {P_Out,-0.9f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.293f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.056f},{-1,0}}},
   {"Slide",{{P_Glide,0.88f},{P_ModPitch,-0.16f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.96f},{P_Reso,0.4f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
 }},
 { "Long 808", "Punch, then a long tail.", 7, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,6},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_L1,0.9f},
   {P_ModPitch,24},{P_ModDecay,45},{P_Decay,2600},{P_Sustain,0},{P_Release,700},{P_Out,0.9f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Choke",{{P_Decay,-0.45f},{P_Release,-0.3f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.05f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.047f},{-1,0}}}, {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.2f},{-1,0}}},
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.96f},{P_Reso,0.4f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
 }},
 { "Dirty 808", "Clipped tail with harmonics.", 7, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,20},{P_Squash,0.3f},{P_Sub,0},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_L1,1},
   {P_ModPitch,24},{P_ModDecay,50},{P_Decay,1800},{P_Sustain,0},{P_Release,500},{P_DriveType,1},{P_Out,4.9f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Choke",{{P_Decay,-0.45f},{P_Release,-0.3f},{-1,0}}}, {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.102f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.051f},{-1,0}}}, {"Lift",{{P_ModPitch,-0.48f},{P_ModDecay,0.32f},{P_Out,0.053f},{-1,0}}},
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.96f},{P_Reso,0.4f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
 }},
 { "Glide 808", "Overlap notes to slide.", 7, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,11},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,180},{P_Mode,1},
   {P_L1,1},{P_ModPitch,12},{P_ModDecay,40},{P_Decay,3200},{P_Sustain,0.25f},{P_Release,400},{P_Out,1.1f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Choke",{{P_Sustain,-0.25f},{P_Decay,-0.45f},{P_Release,-0.3f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.107f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.056f},{-1,0}}}, {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.2f},{-1,0}}},
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.96f},{P_Reso,0.4f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
 }},
 { "Short Kick Bass", "Tight thump for busy patterns.", 7, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,9},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_L1,1},
   {P_ModPitch,36},{P_ModDecay,28},{P_Decay,260},{P_Sustain,0},{P_Release,60},{P_Out,3.8f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.033f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.053f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.2f},{-1,0}}},
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.96f},{P_Reso,0.4f},{P_Out,0.097f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
 }},
 { "Sub Drop", "One note, falling two octaves. Hold it.", 7, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,4},{P_Squash,0},{P_Sub,0.8f},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_ModPitch,24},
   {P_ModDecay,2600},{P_L1,0.5f},{P_Decay,4000},{P_Sustain,0.6f},{P_Release,900},{P_Out,-7},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Choke",{{P_Sustain,-0.6f},{P_Decay,-0.45f},{P_Release,-0.3f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Lift",{{P_ModPitch,-0.3f},{P_Out,0.137f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{P_Out,0.035f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.96f},{P_Reso,0.4f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
 }},
 { "Wobble Sub", "Quarter-note breathing low end.", 7, {
   {P_Algo,0},{P_Fm,0.05f},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0.35f},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,10},{P_Squash,0.3f},{P_Sub,0.8f},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_LfoRate,3},
   {P_LfoShape,0},{P_L1,0.7f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.293f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.074f},{-1,0}}},
   {"Slide",{{P_Glide,0.88f},{P_ModPitch,-0.16f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.96f},{P_Reso,0.4f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
 }},
 { "Tape 808", "Soft, rounded and slightly crushed.", 7, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,13},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_L1,1},
   {P_ModPitch,19},{P_ModDecay,60},{P_Decay,1500},{P_Sustain,0},{P_Release,350},{P_Crush,0.2f},{P_FiltType,1},{P_Cutoff,900},{P_Out,2.1f},
   {-1,0}
 }, {
   {"Choke",{{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.045f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.086f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.067f},{-1,0}}}, {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.2f},{-1,0}}},
   {"Slide",{{P_Glide,0.88f},{P_ModPitch,-0.16f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.5f},{P_Reso,0.25f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
 }},
 { "Garage Bass", "Short, hollow and bouncy.", 7, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,5},{P_Squash,0},{P_Sub,0.6f},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_W1,2},
   {P_Decay,220},{P_Sustain,0.15f},{P_Release,70},{P_FiltType,1},{P_Cutoff,600},{P_Reso,0.3f},{P_L1,0.6f},{P_Out,5.4f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.07f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.15f},{-1,0}}},
   {"Slide",{{P_Glide,0.88f},{P_ModPitch,-0.16f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,-0.047f},{-1,0}}},
 }},

 // ---- Leads
 { "Talkbox Lead", "A singing lead. Bend it and slide.", 8, {
   {P_Algo,1},{P_Fm,0.3f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0},{P_LfoVowel,0},{P_Vowel,1.4f},{P_VocMix,1},{P_Buzz,0.9f},{P_Bite,0.6f},{P_ModFm,0.15f},
   {P_Glide,90},{P_Unison,1},{P_Detune,12},{P_Drive,8},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.25f},{P_Mode,1},
   {P_ModVowel,1.8f},{P_ModDecay,260},{P_Bands,32},{P_Out,-4.6f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,0.65f},{P_Bite,0.2f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}},
   {"Slide",{{P_Glide,0.545f},{P_ModPitch,-0.1f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.067f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Laser Lead", "Bright unison with a sharp front.", 8, {
   {P_Algo,1},{P_Fm,0.25f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.1f},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0.1f},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0.5f},
   {P_Glide,60},{P_Unison,5},{P_Detune,20},{P_Drive,8},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.3f},{P_W1,1},
   {P_ModDecay,120},{P_Out,-2.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.049f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{P_Out,-0.037f},{-1,0}}},
 }},
 { "Square Hero", "Chiptune body, stadium tail.", 8, {
   {P_Algo,1},{P_Fm,0},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0},
   {P_Glide,60},{P_Unison,2},{P_Detune,8},{P_Drive,4},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.4f},{P_W1,2},
   {P_Out,-5.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.055f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.24f},{P_Out,-0.073f},{-1,0}}},
 }},
 { "Hyper Saw", "Five wide saws for the hook.", 8, {
   {P_Algo,5},{P_Fm,0},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0},{P_L3,0.7f},{P_L4,0},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.1f},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0.15f},
   {P_Glide,60},{P_Unison,5},{P_Detune,32},{P_Drive,5},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.9f},{P_Space,0.35f},{P_W1,1},
   {P_W3,1},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.068f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Fatter",{{P_Detune,0.35f},{P_Width,0.1f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.65f},{P_Width,0.1f},{P_Release,0.24f},{P_Out,-0.042f},{-1,0}}},
 }},
 { "Whistle Lead", "Pure tone with a slow vowel.", 8, {
   {P_Algo,1},{P_Fm,0.05f},{P_Feedback,0},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.05f},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0.2f},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0.15f},
   {P_Glide,120},{P_Unison,1},{P_Detune,12},{P_Drive,0},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.45f},{P_Mode,1},
   {P_Out,-3.5f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}},
   {"Slide",{{P_Glide,0.5f},{P_ModPitch,-0.1f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.033f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.55f},{P_Width,0.4f},{P_Release,0.24f},{P_Out,-0.046f},{-1,0}}},
 }},
 { "Vowel Violin", "Soft attack and singing mids.", 8, {
   {P_Algo,1},{P_Fm,0.3f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,1.8f},{P_VocMix,0.9f},{P_Buzz,0.8f},{P_Bite,0.4f},{P_ModFm,0.15f},
   {P_Glide,60},{P_Unison,3},{P_Detune,12},{P_Drive,3},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.4f},{P_Attack,90},
   {P_Release,260},{P_W1,1},{P_Out,-2.3f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,0.55f},{P_Bite,0.2f},{P_Out,-0.031f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.029f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{P_Out,-0.032f},{-1,0}}},
 }},
 { "Acid Tongue", "Resonant squelch with vowels.", 8, {
   {P_Algo,1},{P_Fm,0.3f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,7},{P_LfoShape,2},{P_LfoFm,0.1f},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0.3f},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0.15f},
   {P_Glide,80},{P_Unison,1},{P_Detune,12},{P_Drive,14},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.25f},{P_W1,1},
   {P_FiltType,1},{P_Cutoff,500},{P_Reso,0.85f},{P_ModPitch,0},{P_LfoCut,2.5f},{P_Out,-2.6f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.15f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.065f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Festival Horn", "Big brassy stab lead.", 8, {
   {P_Algo,0},{P_Fm,0.18f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.1f},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0.3f},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0.4f},
   {P_Glide,60},{P_Unison,4},{P_Detune,18},{P_Drive,8},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.35f},{P_W1,1},
   {P_W2,1},{P_ModDecay,200},{P_Attack,12},{P_Out,-2.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Fatter",{{P_Unison,0.25f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.041f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{P_Out,-0.055f},{-1,0}}},
 }},
 { "Crying Robot", "Every note sobs downwards.", 8, {
   {P_Algo,1},{P_Fm,0.3f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,6},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,0},{P_Vowel,3.2f},{P_VocMix,1},{P_Buzz,0.6f},{P_Bite,0.4f},{P_ModFm,0.15f},
   {P_Glide,60},{P_Unison,3},{P_Detune,12},{P_Drive,8},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.3f},{P_ModPitch,5},
   {P_ModDecay,700},{P_ModVowel,-2.4f},{P_Out,-3.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,-0.7f},{P_Bite,0.2f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.061f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Glass Lead", "Clean FM bell with bite.", 8, {
   {P_Algo,3},{P_Fm,0.2f},{P_Feedback,0.2f},{P_R2,3},{P_R3,7},{P_R4,5},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0.35f},
   {P_Glide,60},{P_Unison,3},{P_Detune,12},{P_Drive,1},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.25f},{P_ModDecay,300},
   {P_Decay,900},{P_Sustain,0.4f},{P_Release,300},{P_Out,-0.5f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.03f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}},
   {"Slide",{{P_Glide,0.55f},{P_ModPitch,-0.1f},{-1,0}}}, {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{P_Out,-0.056f},{-1,0}}},
 }},

 // ---- Robots and Choirs
 { "Robot Choir", "Pads with a slow vowel sweep. Play chords.", 9, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,60},{P_Release,500},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.15f},{P_LfoVowel,2.5f},
   {P_Vowel,0.8f},{P_VocMix,1},{P_Buzz,0.7f},{P_Noise,0.15f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.4f},{P_Out,-6.4f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Breath",{{P_Noise,0.85f},{P_Buzz,-0.4f},{-1,0}}}, {"Swell",{{P_Attack,0.556f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.077f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.2f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Cathedral Machine", "Huge, dark and slow.", 9, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,350},{P_Release,1600},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.15f},{P_LfoVowel,2},
   {P_Vowel,0},{P_VocMix,1},{P_Buzz,0.7f},{P_Noise,0.25f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.9f},{P_Shift,-4},{P_Out,-8.5f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Tiny",{{P_Shift,0.45f},{-1,0}}}, {"Breath",{{P_Noise,0.75f},{P_Buzz,-0.4f},{-1,0}}}, {"Swell",{{P_Attack,0.332f},{P_Release,0.217f},{P_ModFm,-0.2f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
 }},
 { "Angel Factory", "Bright ahs with air.", 9, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,180},{P_Release,900},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.15f},{P_LfoVowel,0.8f},
   {P_Vowel,1.8f},{P_VocMix,1},{P_Buzz,0.85f},{P_Noise,0.5f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.7f},{P_Shift,5},{P_Out,-6.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Vowel",{{P_Vowel,0.55f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Breath",{{P_Noise,0.5f},{P_Buzz,-0.4f},{-1,0}}}, {"Swell",{{P_Attack,0.427f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.091f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.08f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.2f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.039f},{-1,0}}},
 }},
 { "Android Chant", "Rhythmic oh-ah chords.", 9, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,5},{P_Release,160},{P_LfoRate,3},{P_LfoShape,4},{P_LfoFm,0.15f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,1},{P_Buzz,0.7f},{P_Noise,0.15f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,8},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.25f},{P_Out,-4.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Breath",{{P_Noise,0.85f},{P_Buzz,-0.4f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.2f},{P_Release,0.15f},{P_Out,-0.03f},{-1,0}}},
 }},
 { "Computer Says Ah", "Flat, steady and synthetic.", 9, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,1},{P_Detune,6},{P_Attack,5},{P_Release,80},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0},{P_LfoVowel,0},
   {P_Vowel,2},{P_VocMix,1},{P_Buzz,0.7f},{P_Noise,0},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.1f},{P_Bands,12},{P_Out,-6.5f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Vowel",{{P_Vowel,-0.5f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Breath",{{P_Noise,1},{P_Buzz,-0.4f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Wobble",{{P_LfoRate,0.556f},{P_LfoCut,0.448f},{P_Cutoff,-0.48f},{P_LfoFm,0.192f},{P_Drive,0.16f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.2f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Ghost Protocol", "Whispered chords, mostly breath.", 9, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.1f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,220},{P_Release,1200},{P_LfoRate,0},{P_LfoShape,0},{P_LfoFm,0.15f},{P_LfoVowel,3},
   {P_Vowel,0.5f},{P_VocMix,1},{P_Buzz,0.15f},{P_Noise,1},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.8f},{P_Out,-6.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{P_Out,-0.042f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}}, {"Swell",{{P_Attack,0.4f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.046f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.059f},{-1,0}}},
 }},
 { "Vocal Stack", "Five-voice unison ee to ah.", 9, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,5},{P_Detune,24},{P_Attack,15},{P_Release,500},{P_LfoRate,1},{P_LfoShape,2},{P_LfoFm,0.15f},{P_LfoVowel,2},
   {P_Vowel,2},{P_VocMix,1},{P_Buzz,0.9f},{P_Noise,0.15f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.4f},{P_Out,-6.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,-0.5f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Breath",{{P_Noise,0.85f},{P_Buzz,-0.4f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.2f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Broken Hymn", "Crushed choir with random vowels.", 9, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,60},{P_Release,500},{P_LfoRate,3},{P_LfoShape,5},{P_LfoFm,0.15f},{P_LfoVowel,3.5f},
   {P_Vowel,0.2f},{P_VocMix,1},{P_Buzz,0.7f},{P_Noise,0.15f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,9},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.5f},{P_Crush,0.4f},{P_Out,-5.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Breath",{{P_Noise,0.85f},{P_Buzz,-0.64f},{-1,0}}}, {"Swell",{{P_Attack,0.556f},{P_Release,0.25f},{P_ModFm,-0.2f},{P_Out,0.036f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Space",{{P_Space,0.5f},{P_Width,0.2f},{P_Release,0.15f},{P_Out,-0.028f},{-1,0}}},
 }},
 { "Trance Gate Choir", "Sixteenth gate feel for builds.", 9, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,5},{P_Release,120},{P_LfoRate,7},{P_LfoShape,4},{P_LfoFm,0.15f},{P_LfoVowel,0.6f},
   {P_Vowel,1.8f},{P_VocMix,1},{P_Buzz,0.7f},{P_Noise,0.15f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.35f},{P_FiltType,1},{P_Cutoff,350},{P_LfoCut,4.5f},{P_Out,-4.3f},{-1,0}
 }, {
   {"Vowel",{{P_Vowel,0.55f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Breath",{{P_Noise,0.85f},{P_Buzz,-0.64f},{-1,0}}}, {"Swell",{{P_Attack,0.6f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
   {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.2f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Cold Machines", "Metallic choir from the FM voice.", 9, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.35f},{P_Feedback,0.1f},{P_R2,1},{P_R3,3.5f},{P_R4,5},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,60},{P_Release,500},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.15f},{P_LfoVowel,2.6f},
   {P_Vowel,0.4f},{P_VocMix,1},{P_Buzz,0.3f},{P_Noise,0.15f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.6f},{P_VocSource,1},{P_Out,-7.7f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Breath",{{P_Noise,0.85f},{P_Buzz,-0.3f},{-1,0}}}, {"Swell",{{P_Attack,0.556f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Space",{{P_Space,0.4f},{P_Width,0.2f},{P_Release,0.24f},{-1,0}}},
 }},

 // ---- Stabs and Plucks
 { "FM Pluck", "Snappy and clean.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,2},{P_Detune,10},{P_Attack,0},{P_Decay,240},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,1},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_Out,7.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.141f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.042f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{P_Out,-0.044f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.058f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{P_Out,-0.041f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Vowel Pluck", "Every note says wow.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,2},{P_Detune,10},{P_Attack,0},{P_Decay,420},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,220},{P_VocMix,1},{P_Vowel,0.3f},{P_Buzz,0.7f},{P_Drive,6},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_ModVowel,2.4f},{P_Bite,0.8f},{P_Out,-0.8f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.029f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.044f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Rave Stab", "Minor chords at 140. You know the one.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,5},{P_Detune,26},{P_Attack,0},{P_Decay,320},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.2f},{P_ModDecay,90},{P_VocMix,0.15f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,10},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.4f},{P_W1,1},{P_W2,1},{P_Out,2.3f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.073f},{-1,0}}}, {"Bite",{{P_ModFm,0.4f},{P_ModDecay,0.24f},{P_Fm,0.096f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.037f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "House Organ", "Round drawbar thump.", 10, {
   {P_Mode,2},{P_Algo,5},{P_Fm,0},{P_Feedback,0.1f},{P_R2,2},{P_R3,3},{P_R4,4},{P_L2,0.6f},{P_L3,0.35f},
   {P_L4,0.25f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,300},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,5},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.2f},
   {P_Space,0.1f},{P_Out,1.4f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.079f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.081f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.5f},{P_Out,0.057f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Marimba Bot", "Woody hit with a robot ring.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.16f},{P_Feedback,0.1f},{P_R2,4},{P_R3,10},{P_R4,3},{P_L2,0.6f},{P_L3,0.25f},
   {P_L4,0},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,380},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.3f},{P_ModDecay,40},{P_VocMix,0.2f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,0},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.071f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.14f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Steel Bell", "Long metallic ring.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.22f},{P_Feedback,0.1f},{P_R2,3.5f},{P_R3,1.41f},{P_R4,7},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,2},{P_Detune,10},{P_Attack,0},{P_Decay,2200},{P_Sustain,0},{P_Release,1200},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.3f},{P_ModDecay,500},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,0},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.55f},{P_Out,-2.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Choke",{{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.117f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.235f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.041f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Garage Chord", "Swung organ stab with bite.", 10, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.5f},
   {P_L4,0.3f},{P_Unison,2},{P_Detune,10},{P_Attack,0},{P_Decay,190},{P_Sustain,0},{P_Release,90},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,90},{P_VocMix,0.1f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,7},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_W1,2},{P_FiltType,1},{P_Cutoff,2200},{P_Out,4.6f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.097f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.3f},{P_Reso,0.125f},{P_Out,0.183f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Zap", "Fast pitch drop for ear candy.", 10, {
   {P_Mode,0},{P_Algo,3},{P_Fm,0.2f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,170},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,60},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,8},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_ModPitch,48},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.077f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.045f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.029f},{-1,0}}}, {"Fatter",{{P_Unison,1},{P_Detune,0.56f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Orchestra Hit Bot", "Big, wide and rude.", 10, {
   {P_Mode,2},{P_Algo,5},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,0.5f},{P_R3,2},{P_R4,1.5f},{P_L2,0.7f},{P_L3,0.4f},
   {P_L4,0.4f},{P_Unison,5},{P_Detune,30},{P_Attack,0},{P_Decay,380},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,90},{P_VocMix,0.5f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,13},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.5f},{P_W1,1},{P_W3,2},{P_Noise,0.4f},{P_Out,0.8f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.03f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.5f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Kalimba Circuit", "Small plucks with a soft echo of a voice.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.12f},{P_Feedback,0.1f},{P_R2,5},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.2f},
   {P_L4,0},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,520},{P_Sustain,0},{P_Release,300},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.2f},{P_ModDecay,70},{P_VocMix,0.4f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,0},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.45f},{P_Out,-2.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.041f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.6f},{P_Bite,0.2f},{P_Out,-0.032f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.55f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Warehouse Stab", "Detuned saws in a concrete room.", 10, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,1},{P_R4,3},{P_L2,0.6f},{P_L3,0.8f},
   {P_L4,0.3f},{P_Unison,4},{P_Detune,22},{P_Attack,0},{P_Decay,280},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.15f},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,14},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.6f},{P_W1,1},{P_W3,1},{P_DriveType,1},{P_Out,2.7f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.059f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.2f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.25f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.4f},{P_Width,0.4f},{P_Release,0.24f},{-1,0}}},
 }},
 { "Hardcore Stab", "Hoover-toned hit with a pitch dip.", 10, {
   {P_Mode,2},{P_Algo,5},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,0.5f},{P_R3,2},{P_R4,3},{P_L2,0.7f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,5},{P_Detune,38},{P_Attack,0},{P_Decay,420},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,70},{P_VocMix,0.1f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,16},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.35f},{P_W1,1},{P_W2,2},{P_ModPitch,-5},{P_Out,1.3f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.042f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Dub Chord", "Filtered and drowned in echo.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,3},{P_Detune,10},{P_Attack,0},{P_Decay,260},{P_Sustain,0},{P_Release,500},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.1f},{P_ModDecay,90},{P_VocMix,0.15f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,3},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.95f},{P_W1,1},{P_FiltType,1},{P_Cutoff,700},{P_Reso,0.4f},{P_Out,2.7f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.103f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.066f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Dub Siren Stab", "One rising chirp.", 10, {
   {P_Mode,0},{P_Algo,3},{P_Fm,0.08f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,300},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,130},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,7},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.8f},{P_ModPitch,-14},{P_Out,-2.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.108f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.039f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Techno Tick", "Barely there, all attack.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.1f},{P_Feedback,0.1f},{P_R2,3.5f},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,60},{P_Sustain,0},{P_Release,40},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.8f},{P_ModDecay,25},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,5},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_Out,6.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.209f},{-1,0}}}, {"Bite",{{P_ModFm,0.1f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.06f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Detroit Chord", "Warm, slightly hollow minor hits.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.1f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,3},{P_Detune,12},{P_Attack,0},{P_Decay,360},{P_Sustain,0},{P_Release,240},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,4},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.4f},{P_W1,2},{P_W2,1},{P_FiltType,1},{P_Cutoff,1500},{P_Out,2.2f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.133f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.3f},{P_Reso,0.125f},{P_Out,0.241f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.56f},{P_Width,0.4f},{P_Out,-0.041f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Acid Stab", "Resonant squelch, very short.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,230},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,13},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_W1,1},{P_FiltType,1},{P_Cutoff,350},{P_LfoRate,3},{P_LfoShape,2},{P_LfoCut,4},{P_Reso,0.85f},{P_Out,1.2f},
   {-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.061f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Brass Stab", "Fat synth brass.", 10, {
   {P_Mode,2},{P_Algo,0},{P_Fm,0.15f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,4},{P_Detune,14},{P_Attack,8},{P_Decay,380},{P_Sustain,0.2f},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.35f},{P_ModDecay,140},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,6},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_W1,1},{P_W2,1},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.058f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{P_Out,-0.034f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.25f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Bass House Pluck", "Rubbery and low.", 10, {
   {P_Mode,0},{P_Algo,3},{P_Fm,0.2f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,210},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.6f},{P_ModDecay,70},{P_VocMix,0.25f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,12},{P_Squash,0.4f},{P_Sub,0.5f},{P_Width,0.6f},
   {P_Space,0.05f},{P_Octave,-1},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.044f},{-1,0}}}, {"Bite",{{P_ModFm,0.2f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{P_Out,-0.033f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Donk", "You know what this is.", 10, {
   {P_Mode,0},{P_Algo,0},{P_Fm,0.12f},{P_Feedback,0.1f},{P_R2,2},{P_R3,1},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,170},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.45f},{P_ModDecay,55},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,7},{P_Squash,0.4f},{P_Sub,0.3f},{P_Width,0.6f},
   {P_Space,0.05f},{P_Octave,-1},{P_Out,0.6f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.082f},{-1,0}}}, {"Bite",{{P_ModFm,0.275f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{P_Out,-0.03f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Tech House Bongo", "Tuned skin and thumb.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.1f},{P_Feedback,0.1f},{P_R2,1.6f},{P_R3,2.3f},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,150},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.3f},{P_ModDecay,35},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,3},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.12f},{P_ModPitch,5},{P_Out,2.7f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.142f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.078f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{P_Out,0.046f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Talking Stab", "Chord that says ya.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,3},{P_Detune,10},{P_Attack,0},{P_Decay,340},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,130},{P_VocMix,1},{P_Vowel,2},{P_Buzz,0.85f},{P_Drive,8},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_ModVowel,2},{P_Bite,0.85f},{P_W1,1},{P_Out,-1.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.368f},{P_R4,0.423f},{P_L3,0.56f},{P_Fm,0.192f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_Bite,0.15f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.051f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Yow Pluck", "Bass pluck with a full vowel.", 10, {
   {P_Mode,0},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,2},{P_Detune,10},{P_Attack,0},{P_Decay,420},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,260},{P_VocMix,1},{P_Vowel,0},{P_Buzz,0.5f},{P_Drive,11},{P_Squash,0.4f},{P_Sub,0.4f},{P_Width,0.6f},
   {P_Space,0.25f},{P_Octave,-1},{P_ModVowel,3.6f},{P_Bite,0.9f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.034f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.1f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Robot Cough", "Noise burst through a throat.", 10, {
   {P_Mode,0},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,120},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.3f},{P_ModDecay,90},{P_VocMix,1},{P_Vowel,2.2f},{P_Buzz,0.3f},{P_Drive,12},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_Noise,1},{P_Out,2.6f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.075f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.041f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.55f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Glass Drop", "Tiny crystal ping.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.08f},{P_Feedback,0.1f},{P_R2,7},{P_R3,11},{P_R4,3},{P_L2,0.6f},{P_L3,0.3f},
   {P_L4,0},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,700},{P_Sustain,0},{P_Release,500},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.3f},{P_ModDecay,60},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,0},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.6f},{P_Octave,1},{P_Out,-3},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.05f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.114f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Music Box", "Clockwork and slightly sad.", 10, {
   {P_Mode,2},{P_Algo,5},{P_Fm,0},{P_Feedback,0.1f},{P_R2,4},{P_R3,6.3f},{P_R4,9.2f},{P_L2,0.35f},{P_L3,0.2f},
   {P_L4,0.12f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,900},{P_Sustain,0},{P_Release,600},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,0},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.35f},{P_Octave,1},{P_Out,0.6f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Choke",{{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.276f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.163f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.071f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Electric Piano", "Soft tines, plays chords well.", 10, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.12f},{P_Feedback,0.1f},{P_R2,14},{P_R3,1},{P_R4,1},{P_L2,0.25f},{P_L3,0.7f},
   {P_L4,0.4f},{P_Unison,2},{P_Detune,5},{P_Attack,0},{P_Decay,1600},{P_Sustain,0.05f},{P_Release,280},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.15f},{P_ModDecay,200},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,2},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_Out,-2.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Choke",{{P_Sustain,-0.05f},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.245f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.3f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.055f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{P_Out,-0.035f},{-1,0}}},
 }},
 { "Clav Bot", "Funky, thin and percussive.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.18f},{P_Feedback,0.1f},{P_R2,2},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,280},{P_Sustain,0},{P_Release,50},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.3f},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,8},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.08f},{P_W1,2},{P_W2,1},{P_FiltType,2},{P_Cutoff,1600},{P_Reso,0.3f},{P_Out,2.7f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.069f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{P_Out,-0.038f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.573f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{P_Out,-0.048f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.041f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Harpsichord Droid", "Bright plectrum, long body.", 10, {
   {P_Mode,2},{P_Algo,5},{P_Fm,0},{P_Feedback,0.1f},{P_R2,2},{P_R3,4},{P_R4,3},{P_L2,0.6f},{P_L3,0.35f},
   {P_L4,0},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,800},{P_Sustain,0},{P_Release,140},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,1},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_W1,1},{P_FiltType,3},{P_Cutoff,500},{P_Out,2.5f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.383f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.029f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Fuller",{{P_Cutoff,-0.2f},{P_Reso,0.125f},{P_Out,-0.052f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Pizzicato Bit", "Eight-bit strings.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,160},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.1f},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,2},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.3f},{P_Crush,0.5f},{P_W1,1},{P_Out,7.4f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.149f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{P_Out,-0.046f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.086f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Arcade Blip", "Square and cheerful.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,110},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0},{P_ModDecay,20},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,0},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.1f},{P_W1,2},{P_ModPitch,12},{P_Crush,0.25f},{P_Out,4.4f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.181f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.11f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{P_Out,0.122f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Coin Slot", "Jumps up a fifth.", 10, {
   {P_Mode,0},{P_Algo,3},{P_Fm,0},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,420},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0},{P_ModDecay,60},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,0},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.15f},{P_W1,2},{P_ModPitch,-7},{P_Octave,1},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.052f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.133f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Trance Pluck", "Endless delay not included.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,5},{P_Detune,18},{P_Attack,0},{P_Decay,260},{P_Sustain,0},{P_Release,220},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,2},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.9f},
   {P_Space,0.5f},{P_W1,1},{P_FiltType,1},{P_Cutoff,900},{P_LfoRate,3},{P_LfoShape,2},{P_LfoCut,2.5f},{P_Reso,0.25f},{P_Out,6.2f},
   {-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.167f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.3f},{P_Reso,0.125f},{P_Out,0.135f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{P_Out,-0.035f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.128f},{-1,0}}}, {"Fatter",{{P_Detune,0.35f},{P_Width,0.1f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.5f},{P_Width,0.1f},{P_Release,0.24f},{-1,0}}},
 }},
 { "Future Chord", "Wide saws that bloom.", 10, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.05f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.3f},{P_Unison,5},{P_Detune,30},{P_Attack,25},{P_Decay,700},{P_Sustain,0.35f},{P_Release,300},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0},{P_ModDecay,90},{P_VocMix,0.1f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,5},{P_Squash,0.4f},{P_Sub,0},{P_Width,1},
   {P_Space,0.45f},{P_W1,1},{P_W3,1},{P_Out,-1.7f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.036f},{-1,0}}}, {"Fatter",{{P_Detune,0.35f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.55f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Colour Chop", "Vocal-like chord chop.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,5},{P_Detune,24},{P_Attack,0},{P_Decay,300},{P_Sustain,0},{P_Release,110},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,180},{P_VocMix,0.9f},{P_Vowel,1.6f},{P_Buzz,0.9f},{P_Drive,5},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.9f},
   {P_Space,0.25f},{P_ModVowel,-1.4f},{P_W1,1},{P_Out,-0.8f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.053f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,0.6f},{P_Bite,0.2f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.1f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Drill Slide Pluck", "Dark bell that slides.", 10, {
   {P_Mode,1},{P_Algo,3},{P_Fm,0.15f},{P_Feedback,0.1f},{P_R2,2},{P_R3,5},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,800},{P_Sustain,0},{P_Release,400},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.2f},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,2},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.45f},{P_Glide,140},{P_Out,-3.5f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.383f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.041f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.06f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Trap Bell", "Icy and minor.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.14f},{P_Feedback,0.1f},{P_R2,3.51f},{P_R3,8.2f},{P_R4,3},{P_L2,0.6f},{P_L3,0.2f},
   {P_L4,0.1f},{P_Unison,2},{P_Detune,6},{P_Attack,0},{P_Decay,1500},{P_Sustain,0},{P_Release,800},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.12f},{P_ModDecay,400},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,0},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.5f},{P_Octave,1},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Choke",{{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.214f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.194f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.094f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Gamelan Circuit", "Beating bronze.", 10, {
   {P_Mode,2},{P_Algo,4},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1.02f},{P_R3,2.76f},{P_R4,5.4f},{P_L2,0.8f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,2},{P_Detune,10},{P_Attack,0},{P_Decay,1800},{P_Sustain,0},{P_Release,900},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.2f},{P_ModDecay,350},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,1},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.5f},{P_Out,-1.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Choke",{{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.116f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.297f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.08f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Kitchen Sink", "Pots, pans and voltage.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.7f},{P_R2,4.7f},{P_R3,9.1f},{P_R4,13.3f},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,240},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.4f},{P_ModDecay,60},{P_VocMix,0.2f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,9},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_DriveType,2},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.045f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.073f},{-1,0}}}, {"Metal",{{P_R3,0.166f},{P_R4,0.058f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.046f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Laser Pluck", "Small zap on each note.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.1f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,2},{P_Detune,10},{P_Attack,0},{P_Decay,200},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,35},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,4},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.3f},{P_ModPitch,24},{P_Out,5.8f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.166f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{P_Out,-0.033f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.092f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{P_Out,-0.041f},{-1,0}}},
 }},
 { "Rim Shot Synth", "Click, crack, done.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,2.7f},{P_R3,6.4f},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,45},{P_Sustain,0},{P_Release,30},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,1},{P_ModDecay,20},{P_VocMix,0.4f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,14},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.2f},{P_Noise,0.6f},{P_DriveType,1},{P_Out,6.9f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.168f},{-1,0}}}, {"Bit rot",{{P_Crush,0.96f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.6f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.039f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Dungeon Stab", "Low, folded and echoing.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,3},{P_Detune,16},{P_Attack,0},{P_Decay,360},{P_Sustain,0},{P_Release,300},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.4f},{P_ModDecay,90},{P_VocMix,0.2f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,18},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.7f},{P_Octave,-1},{P_W1,1},{P_DriveType,2},{P_Out,2.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.083f},{-1,0}}}, {"Space",{{P_Space,0.3f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Neuro Stab", "Tight metallic punch.", 10, {
   {P_Mode,0},{P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.1f},{P_R2,2},{P_R3,3.5f},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,2},{P_Detune,10},{P_Attack,0},{P_Decay,180},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,60},{P_VocMix,0.7f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,20},{P_Squash,0.4f},{P_Sub,0.4f},{P_Width,0.6f},
   {P_Space,0.05f},{P_Octave,-1},{P_VocSource,1},{P_DriveType,2},{P_Out,3.6f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.052f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.24f},{P_Fm,0.096f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_Bite,0.2f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Growl Stab", "One bite from the growl.", 10, {
   {P_Mode,0},{P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,260},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,150},{P_VocMix,0.95f},{P_Vowel,0.2f},{P_Buzz,0.4f},{P_Drive,15},{P_Squash,0.4f},{P_Sub,0.45f},{P_Width,0.6f},
   {P_Space,0.05f},{P_Octave,-1},{P_ModVowel,2.8f},{P_Bite,0.8f},{P_Out,-1.3f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.035f},{-1,0}}}, {"Bite",{{P_ModFm,0.25f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Jazz Organ Jab", "Short drawbars with a click.", 10, {
   {P_Mode,2},{P_Algo,5},{P_Fm,0},{P_Feedback,0.1f},{P_R2,1},{P_R3,1.5f},{P_R4,4},{P_L2,0.8f},{P_L3,0.6f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,200},{P_Sustain,0.3f},{P_Release,60},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,8},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.2f},{P_R1,0.5f},{P_L1,0.8f},{P_Noise,0},{P_Out,-1.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.039f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Water Drop", "Bloop.", 10, {
   {P_Mode,0},{P_Algo,3},{P_Fm,0},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,130},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0},{P_ModDecay,45},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,0},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.55f},{P_ModPitch,-18},{P_Octave,1},{P_Out,4.6f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{P_Out,-0.125f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.058f},{-1,0}}}, {"Fatter",{{P_Unison,1},{P_Detune,0.56f},{P_Width,0.4f},{P_Out,0.117f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Reverse Stab", "Swells in instead of hitting.", 10, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,5},{P_Detune,22},{P_Attack,420},{P_Decay,200},{P_Sustain,0},{P_Release,60},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0},{P_ModDecay,90},{P_VocMix,0.3f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,6},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.5f},{P_W1,1},{P_Out,-1.9f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{-1,0}}}, {"Bite",{{P_ModFm,0.3f},{P_ModDecay,0.15f},{P_Fm,0.06f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{P_Out,-0.035f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Detune,0.35f},{P_Width,0.4f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.038f},{-1,0}}}, {"Space",{{P_Space,0.5f},{P_Width,0.4f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Super Stab", "Everything on, all at once.", 10, {
   {P_Mode,2},{P_Algo,5},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,2},{P_R3,0.5f},{P_R4,3},{P_L2,0.8f},{P_L3,0.8f},
   {P_L4,0.5f},{P_Unison,5},{P_Detune,28},{P_Attack,0},{P_Decay,340},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,90},{P_VocMix,0.2f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,15},{P_Squash,0.8f},{P_Sub,0},{P_Width,1},
   {P_Space,0.4f},{P_W1,1},{P_W2,1},{P_W3,1},{P_W4,1},{P_Out,2.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Longer",{{P_Decay,0.4f},{P_Release,0.35f},{P_Sustain,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.2f},{P_Fm,0.12f},{-1,0}}},
   {"Vowel",{{P_Vowel,-0.5f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Fatter",{{P_Detune,0.35f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.2f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Release,0.15f},{-1,0}}},
 }},

 // ---- Effects
 { "Falling Star", "Four-octave dive. Hold one note.", 11, {
   {P_Algo,3},{P_Fm,0.4f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,1500},{P_ModFm,0},{P_VocMix,0.2f},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,0.6f},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.3f},{P_ModPitch,48},{P_ModDecay,2400},{P_LfoRate,8},{P_LfoShape,0},{P_Out,-3.8f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.06f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.302f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{P_VocMix,0.6f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.06f},{-1,0}}}, {"Breath",{{P_Noise,0.92f},{P_Buzz,-0.3f},{P_VocMix,0.7f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}},
 }},
 { "Riser", "Climbs for two bars. Hold one note.", 11, {
   {P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,2000},{P_Release,700},{P_ModFm,-0.4f},{P_VocMix,0.6f},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,0.6f},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.3f},{P_ModPitch,-36},{P_ModDecay,3000},{P_LfoRate,7},{P_LfoShape,0},{P_LfoVowel,1.5f},{P_Vowel,1},
   {P_Out,4.2f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_Out,-0.085f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.302f},{P_L3,0.35f},{P_Fm,0.12f},{P_Out,-0.109f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Breath",{{P_Noise,0.92f},{P_Buzz,-0.3f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{P_Out,-0.074f},{-1,0}}},
 }},
 { "Haunted Lift", "Creaking slow vowels in a big room.", 11, {
   {P_Algo,3},{P_Fm,0.4f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,500},{P_Release,700},{P_ModFm,0},{P_VocMix,0.6f},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,1},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.3f},{P_LfoRate,0},{P_LfoShape,0},{P_LfoVowel,4},{P_Vowel,0},{P_Shift,-6},{P_Noise,0.3f},
   {P_Out,-4.5f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.302f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Tiny",{{P_Shift,0.45f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.051f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}},
 }},
 { "Steam Vent", "Breath and hiss.", 11, {
   {P_Algo,3},{P_Fm,0.7f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,150},{P_Release,700},{P_ModFm,0},{P_VocMix,1},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,0.5f},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.3f},{P_Noise,1},{P_Buzz,0},{P_Vowel,3},{P_LfoVowel,1},{P_LfoRate,5},{P_L1,0.4f},
   {P_Shift,6},{P_Out,-1.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Vowel",{{P_Vowel,-0.7f},{P_Bite,0.2f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Choke",{{P_Sustain,-1},{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.036f},{-1,0}}}, {"Swell",{{P_Attack,0.451f},{P_Release,0.25f},{P_ModFm,-0.2f},{-1,0}}},
 }},
 { "Warp Core", "Pulsing engine room.", 11, {
   {P_Algo,3},{P_Fm,0.2f},{P_Feedback,0.4f},{P_R2,0.5f},{P_R3,0.25f},{P_R4,1},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,700},{P_ModFm,0},{P_VocMix,0.6f},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.4f},{P_Width,0.9f},{P_Space,0.6f},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.3f},{P_LfoRate,5},{P_LfoShape,0},{P_FiltType,1},{P_Cutoff,500},{P_LfoCut,2},{P_Reso,0.6f},
   {P_Octave,-1},{P_Out,3.9f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{P_Out,-0.135f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{P_Out,-0.121f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}},
   {"Open up",{{P_Cutoff,0.45f},{P_Reso,0.25f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Breath",{{P_Noise,0.92f},{P_Buzz,-0.3f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Robot Panic", "Random everything.", 11, {
   {P_Algo,3},{P_Fm,0.1f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,700},{P_ModFm,0},{P_VocMix,1},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,0.3f},
   {P_Unison,1},{P_Detune,30},{P_LfoFm,1},{P_LfoRate,8},{P_LfoShape,5},{P_LfoVowel,4},{P_Vowel,0},{P_Shift,4},{P_Out,-3.1f},
   {P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.302f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.037f},{-1,0}}}, {"Breath",{{P_Noise,0.92f},{P_Buzz,-0.3f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
 }},
 { "Impact", "One hit with a long tail.", 11, {
   {P_Algo,3},{P_Fm,0.4f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,1800},{P_ModFm,0},{P_VocMix,0.6f},{P_Drive,18},{P_Squash,0.6f},{P_Sub,0.6f},{P_Width,0.9f},{P_Space,1},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0},{P_ModPitch,36},{P_ModDecay,120},{P_Decay,900},{P_Sustain,0},{P_Noise,0.6f},{P_Octave,-1},
   {P_Out,-2.9f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Lift",{{P_ModPitch,-0.3f},{P_ModDecay,0.2f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.302f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Choke",{{P_Decay,-0.45f},{P_Release,-0.3f},{P_Out,0.127f},{-1,0}}},
 }},
 { "Radar", "Ping, wait, ping.", 11, {
   {P_Algo,0},{P_Fm,0.03f},{P_Feedback,0},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,1500},{P_ModFm,0},{P_VocMix,0},{P_Drive,0},{P_Squash,0.2f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,1},
   {P_Unison,1},{P_Detune,30},{P_LfoFm,0},{P_Decay,500},{P_Sustain,0},{P_Octave,1},{P_Out,-1.7f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.302f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{P_VocMix,0.6f},{P_Out,-0.077f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,-0.063f},{-1,0}}}, {"Breath",{{P_Noise,0.92f},{P_Buzz,-0.3f},{P_VocMix,0.7f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,-0.076f},{-1,0}}},
 }},
 { "Tape Start", "Spins up from a dead stop. Hold one note.", 11, {
   {P_Algo,3},{P_Fm,0.4f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,700},{P_ModFm,0},{P_VocMix,0.4f},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,0.2f},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.3f},{P_ModPitch,-48},{P_ModDecay,900},{P_Mode,0},{P_LfoRate,7},{P_LfoShape,2},{P_Crush,0.25f},
   {P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.302f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{P_VocMix,0.6f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.043f},{-1,0}}}, {"Breath",{{P_Noise,0.92f},{P_Buzz,-0.3f},{P_VocMix,0.6f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.6f},{P_Bite,0.2f},{-1,0}}},
 }},
 { "Insects", "Tiny random chirps.", 11, {
   {P_Algo,3},{P_Fm,0.05f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,700},{P_ModFm,0},{P_VocMix,0.3f},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0},{P_Width,0.9f},{P_Space,0.45f},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.9f},{P_Octave,2},{P_LfoRate,9},{P_LfoShape,5},{P_Decay,400},{P_Sustain,0.5f},{P_FiltType,3},
   {P_Cutoff,2500},{P_Out,0.6f},{-1,0}
 }, {
   {"Dive",{{P_ModPitch,0.25f},{P_ModDecay,0.2f},{-1,0}}}, {"Slower",{{P_LfoRate,-0.45f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.302f},{P_L3,0.35f},{P_Fm,0.28f},{-1,0}}}, {"Giant",{{P_Shift,-0.42f},{P_VocMix,0.6f},{P_Out,0.051f},{-1,0}}},
   {"Fuller",{{P_Cutoff,-0.4f},{P_Reso,0.25f},{P_Out,-0.046f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Breath",{{P_Noise,0.92f},{P_Buzz,-0.3f},{P_VocMix,0.7f},{-1,0}}}, {"Space",{{P_Space,0.55f},{P_Width,0.1f},{P_Release,0.24f},{-1,0}}},
 }},

 // ---- Your Voice
 { "Talk Into It", "Route a vocal to the sidechain and hold a note.", 12, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,28},{P_Bite,0.35f},{P_Buzz,0.65f},{P_Noise,0.3f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},{P_Drive,10},{P_Squash,0.6f},
   {P_Sub,0.3f},{P_Width,0.5f},{P_Out,2.1f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Giant",{{P_Shift,-0.42f},{P_Out,0.039f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.35f},{P_Bite,0.2f},{-1,0}}}, {"Breath",{{P_Noise,0.7f},{P_Buzz,-0.4f},{-1,0}}}, {"Smear",{{P_VocRel,0.6f},{P_VocAtk,0.3f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Clear Speech", "The easiest one to understand.", 12, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,32},{P_Bite,0.15f},{P_Buzz,0.95f},{P_Noise,0.45f},{P_VocAtk,1},{P_VocRel,12},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},{P_Drive,3},{P_Squash,0.35f},
   {P_Sub,0.1f},{P_Width,0.5f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Giant",{{P_Shift,-0.42f},{P_Out,0.047f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.05f},{P_Bite,0.2f},{-1,0}}}, {"Breath",{{P_Noise,0.55f},{P_Buzz,-0.4f},{-1,0}}}, {"Smear",{{P_VocRel,0.6f},{P_VocAtk,0.3f},{-1,0}}},
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.039f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Classic Robot", "One flat note, hard edges.", 12, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,16},{P_Bite,0.35f},{P_Buzz,1},{P_Noise,0.2f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,1},{P_Detune,10},{P_Drive,5},{P_Squash,0.6f},
   {P_Sub,0},{P_Width,0.1f},{P_Octave,1},{P_Out,-0.8f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Robot",{{P_Bands,-0.333f},{P_Bite,0.2f},{-1,0}}}, {"Breath",{{P_Noise,0.8f},{P_Buzz,-0.4f},{-1,0}}}, {"Smear",{{P_VocRel,0.6f},{P_VocAtk,0.3f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Chord Singer", "Poly. Hold a chord while you talk.", 12, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,32},{P_Bite,0.35f},{P_Buzz,0.9f},{P_Noise,0.4f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,14},{P_Drive,3},{P_Squash,0.6f},
   {P_Sub,0},{P_Width,0.5f},{P_Mode,2},{P_Octave,1},{P_Space,0.35f},{P_Out,-1.3f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Giant",{{P_Shift,-0.42f},{P_Out,0.038f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.1f},{P_Bite,0.2f},{-1,0}}}, {"Breath",{{P_Noise,0.6f},{P_Buzz,-0.4f},{-1,0}}}, {"Smear",{{P_VocRel,0.6f},{P_VocAtk,0.3f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.048f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{P_Out,-0.029f},{-1,0}}},
 }},
 { "Demon Voice", "Formants down, dirt up.", 12, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,28},{P_Bite,0.35f},{P_Buzz,0.4f},{P_Noise,0.3f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.6f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},{P_Drive,18},{P_Squash,0.6f},
   {P_Sub,0.5f},{P_Width,0.5f},{P_Shift,-8},{P_DriveType,2},{P_Space,0.25f},{P_Out,4.4f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Tiny",{{P_Shift,0.45f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.5f},{P_Bite,0.2f},{-1,0}}}, {"Breath",{{P_Noise,0.7f},{P_Buzz,-0.4f},{-1,0}}}, {"Smear",{{P_VocRel,0.6f},{P_VocAtk,0.3f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Helium", "Formants up, very small robot.", 12, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,28},{P_Bite,0.35f},{P_Buzz,0.85f},{P_Noise,0.3f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,1},{P_Detune,10},{P_Drive,6},{P_Squash,0.6f},
   {P_Sub,0},{P_Width,0.5f},{P_Shift,10},{P_Octave,1},{P_Out,-1.9f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.15f},{P_Bite,0.2f},{-1,0}}}, {"Breath",{{P_Noise,0.7f},{P_Buzz,-0.4f},{-1,0}}}, {"Smear",{{P_VocRel,0.6f},{P_VocAtk,0.3f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.062f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Drum Vocoder", "Feed it a drum loop: rhythmic bass.", 12, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,20},{P_Bite,0.5f},{P_Buzz,0.65f},{P_Noise,0.15f},{P_VocAtk,0.5f},{P_VocRel,45},{P_Algo,1},
   {P_Fm,0.55f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},{P_Drive,14},{P_Squash,0.6f},
   {P_Sub,0.45f},{P_Width,0.5f},{P_Out,1.3f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Robot",{{P_Bands,-0.5f},{P_Buzz,0.35f},{P_Bite,0.2f},{-1,0}}}, {"Breath",{{P_Noise,0.85f},{P_Buzz,-0.4f},{-1,0}}}, {"Smear",{{P_VocRel,0.548f},{P_VocAtk,0.3f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Frozen Words", "Long release smears every syllable.", 12, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,28},{P_Bite,0.35f},{P_Buzz,0.65f},{P_Noise,0.3f},{P_VocAtk,10},{P_VocRel,450},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,5},{P_Detune,20},{P_Drive,2},{P_Squash,0.6f},
   {P_Sub,0},{P_Width,0.5f},{P_Space,0.7f},{P_Mode,2},{P_Release,1200},{P_Octave,1},{P_Out,-3.5f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.35f},{P_Bite,0.2f},{-1,0}}}, {"Breath",{{P_Noise,0.7f},{P_Buzz,-0.4f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.042f},{-1,0}}}, {"Fatter",{{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Vowel",{{P_Vowel,0.875f},{P_Bite,0.32f},{-1,0}}},
 }},
 { "Megaphone", "Narrow, crushed and shouting.", 12, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,18},{P_Bite,0.35f},{P_Buzz,0.65f},{P_Noise,0.3f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},{P_Drive,20},{P_Squash,0.6f},
   {P_Sub,0},{P_Width,0},{P_FiltType,2},{P_Cutoff,1400},{P_Reso,0.3f},{P_Crush,0.35f},{P_DriveType,1},{P_Octave,1},{P_Out,5.6f},
   {-1,0}
 }, {
   {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Robot",{{P_Bands,-0.417f},{P_Buzz,0.35f},{P_Bite,0.2f},{-1,0}}}, {"Breath",{{P_Noise,0.7f},{P_Buzz,-0.64f},{-1,0}}}, {"Smear",{{P_VocRel,0.6f},{P_VocAtk,0.3f},{P_Out,-0.032f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.444f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Fatter",{{P_Unison,0.5f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Growl Reader", "Your words, spoken by the growl.", 12, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,28},{P_Bite,0.55f},{P_Buzz,0.2f},{P_Noise,0.1f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.6f},{P_Feedback,0.5f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},{P_Drive,16},{P_Squash,0.6f},
   {P_Sub,0.45f},{P_Width,0.5f},{P_R3,3},{P_R4,5},{P_Out,2},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},
   {-1,0}
 }, {
   {"Giant",{{P_Shift,-0.42f},{-1,0}}}, {"Robot",{{P_Bands,-0.8f},{P_Buzz,0.5f},{P_Bite,0.2f},{-1,0}}}, {"Breath",{{P_Noise,0.9f},{P_Buzz,-0.2f},{-1,0}}}, {"Smear",{{P_VocRel,0.6f},{P_VocAtk,0.3f},{-1,0}}},
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},

 // ---- Building Blocks
 { "Blank Sine", "Everything off. Start from here.", 13, {
   {P_VocMix,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Drive,0},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},
   {P_Feedback,0},{P_Fm,0},{P_Unison,1},{P_Out,3.6f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.114f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{P_Out,-0.156f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{P_Out,0.111f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{P_Out,-0.112f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.96f},{P_Reso,0.4f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.5f},{P_Out,-0.048f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Plain FM Bass", "Vocoder off: the raw FM layer.", 13, {
   {P_VocMix,0},{P_LfoFm,0.3f},{P_LfoVowel,0},{P_ModFm,0.2f},{P_Drive,8},{P_Squash,0.4f},{P_Sub,0.5f},{P_Width,0.4f},{P_Space,0.08f},
   {P_Feedback,0.25f},{P_Fm,0.4f},{P_Unison,1},{P_Algo,0},{P_LfoRate,3},{P_Out,-3.9f},{P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},
   {P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Wobble",{{P_LfoRate,0.222f},{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,0.055f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Two Operator", "One modulator, one carrier. Turn Growl.", 13, {
   {P_VocMix,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Drive,0},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},
   {P_Feedback,0},{P_Fm,0.15f},{P_Unison,1},{P_Algo,0},{P_L2,1},{P_L3,0},{P_L4,0},{P_Out,2.3f},{P_FiltType,1},
   {P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.109f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{P_Out,-0.132f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{P_Out,-0.123f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.96f},{P_Reso,0.4f},{P_Out,0.238f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Four Stack", "All four operators in a chain.", 13, {
   {P_VocMix,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Drive,0},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},
   {P_Feedback,0},{P_Fm,0.2f},{P_Unison,1},{P_Algo,0},{P_L2,0.8f},{P_L3,0.6f},{P_L4,0.5f},{P_R3,2},{P_R4,3},
   {P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.08f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.12f},{P_Out,-0.078f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.28f},{P_Cutoff,-0.3f},{P_LfoFm,0.12f},{P_Drive,0.1f},{P_Out,-0.128f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Bare Vocoder", "Saw through the throat. Turn Vowel.", 13, {
   {P_VocMix,1},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Drive,0},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},
   {P_Feedback,0},{P_Fm,0},{P_Unison,1},{P_Buzz,1},{P_Vowel,2},{P_Noise,0},{P_Out,4.9f},{P_FiltType,1},{P_Cutoff,18000},
   {P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.512f},{P_Feedback,0.56f},{P_LfoFm,0.192f},{P_Out,-0.118f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{P_Out,-0.116f},{-1,0}}}, {"Vowel",{{P_Vowel,-0.5f},{P_Bite,0.2f},{P_Out,-0.095f},{-1,0}}}, {"Wobble",{{P_LfoCut,0.448f},{P_Cutoff,-0.48f},{P_LfoFm,0.192f},{P_Drive,0.16f},{P_Out,-0.065f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.115f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{P_Out,-0.053f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Vowel Sweep", "Bare vocoder with one slow sweep.", 13, {
   {P_VocMix,1},{P_LfoFm,0},{P_LfoVowel,4},{P_ModFm,0},{P_Drive,0},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},
   {P_Feedback,0},{P_Fm,0},{P_Unison,1},{P_Buzz,1},{P_Vowel,0},{P_LfoRate,1},{P_LfoShape,1},{P_Noise,0},{P_Out,0.6f},
   {P_FiltType,1},{P_Cutoff,18000},{P_LfoCut,0},{P_Reso,0.1f},{-1,0}
 }, {
   {"Bit rot",{{P_Crush,0.6f},{-1,0}}}, {"Metal",{{P_R3,0.368f},{P_R4,0.496f},{P_L3,0.5f},{P_Fm,0.448f},{P_Out,-0.033f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Faster",{{P_LfoRate,0.34f},{-1,0}}},
   {"Muffle",{{P_Cutoff,-0.6f},{P_Reso,0.25f},{P_Out,0.036f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
 { "Wobble Only", "A filter wobble with no vowels.", 13, {
   {P_VocMix,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Drive,4},{P_Squash,0},{P_Sub,0.4f},{P_Width,0},{P_Space,0},
   {P_Feedback,0},{P_Fm,0},{P_Unison,1},{P_W1,1},{P_FiltType,1},{P_Cutoff,250},{P_LfoCut,4},{P_Reso,0.4f},{P_LfoRate,5},
   {P_LfoShape,0},{P_Out,1.2f},{-1,0}
 }, {
   {"Growl",{{P_Fm,0.32f},{P_Feedback,0.35f},{P_LfoFm,0.12f},{P_Out,-0.112f},{-1,0}}}, {"Metal",{{P_R3,0.23f},{P_R4,0.31f},{P_L3,0.35f},{P_Fm,0.28f},{P_Out,-0.125f},{-1,0}}}, {"Vowel",{{P_Vowel,0.7f},{P_VocMix,0.7f},{P_Bite,0.2f},{-1,0}}}, {"Bit rot",{{P_Crush,0.6f},{-1,0}}},
   {"Giant",{{P_Shift,-0.42f},{P_VocMix,0.6f},{-1,0}}}, {"Fatter",{{P_Unison,0.75f},{P_Detune,0.35f},{P_Width,0.5f},{-1,0}}}, {"Filth",{{P_Drive,0.45f},{P_Crush,0.22f},{P_Squash,0.25f},{P_Feedback,0.15f},{-1,0}}}, {"Space",{{P_Space,0.6f},{P_Width,0.45f},{P_Release,0.15f},{-1,0}}},
 }},
};
inline constexpr int NumPresets = sizeof (kPresets) / sizeof (kPresets[0]);

inline void loadPreset (int i, float* values)
{
    for (int p = 0; p < NumParams; ++p) values[p] = kParams[p].def;
    for (const PV* v = kPresets[i].v; v->p >= 0; ++v) values[v->p] = v->v;
}

// ---- what the preset browser filters by, worked out from each preset's own settings
inline const char* const kTagNames[] = { "Talking", "Wobble", "Fast", "Dirty", "Clean", "Wide", "Poly", "Long tail" };
inline constexpr int NumTags = 8;

inline float absf (float x) { return x < 0 ? -x : x; }

inline unsigned presetTags (const float* v)
{
    const bool wob = absf (v[P_LfoFm]) >= .3f || absf (v[P_LfoVowel]) >= 1.5f || absf (v[P_LfoCut]) >= 1.5f;
    const bool on[NumTags] = {
        v[P_VocMix] >= .6f && (absf (v[P_LfoVowel]) >= 1.5f || absf (v[P_ModVowel]) >= 1.5f || v[P_VocSource] == 2),
        wob, wob && v[P_LfoRate] >= 7, v[P_Drive] >= 14 || v[P_Crush] >= .3f, v[P_Drive] <= 5 && v[P_Crush] < .05f,
        v[P_Width] >= .6f, v[P_Mode] == 2, v[P_Release] >= 500 || v[P_Space] >= .5f };
    unsigned bits = 0;
    for (int t = 0; t < NumTags; ++t) if (on[t]) bits |= 1u << t;
    return bits;
}

inline const char* const kMeterNames[] = { "Growl", "Talk", "Dirt", "Size" };
inline float presetMeter (const float* v, int k)   // 0..1
{
    float x = 0;
    if (k == 0) x = v[P_Fm] + .5f * absf (v[P_LfoFm]) + .3f * absf (v[P_ModFm]);
    if (k == 1) x = v[P_VocMix] * (.25f + .22f * (absf (v[P_LfoVowel]) + absf (v[P_ModVowel])));
    if (k == 2) x = v[P_Drive] / 26 + .6f * v[P_Crush];
    if (k == 3) x = .5f * v[P_Width] + .6f * v[P_Space];
    return x > 1 ? 1 : x;
}
} // namespace sol
