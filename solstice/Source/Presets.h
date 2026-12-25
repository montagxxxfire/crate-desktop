// Every factory preset, grouped the way the preset menu shows them.
// A preset lists only what differs from the defaults in Params.h.
#pragma once
#include "Params.h"

namespace sol
{
struct PV { int p; float v; };
struct PresetGroup { const char* name; int first; int demoShift; };   // demoShift: semitones the test riff moves up
struct Preset { const char* name; const char* hint; int group; PV v[48]; };   // list ends at p = -1

inline const PresetGroup kPresetGroups[] = {
 { "Growls", 0, 0 },
 { "Talking", 12, 0 },
 { "Metal", 25, 0 },
 { "Screeches", 36, 24 },
 { "Fills and Stutters", 47, 0 },
 { "Reese and Neuro", 58, 0 },
 { "Subs and 808s", 68, 0 },
 { "Leads", 78, 24 },
 { "Robots and Choirs", 88, 24 },
 { "Stabs and Plucks", 98, 24 },
 { "Effects", 108, 12 },
 { "Your Voice", 118, 0 },
 { "Building Blocks", 128, 0 },
};
inline constexpr int NumPresetGroups = sizeof (kPresetGroups) / sizeof (kPresetGroups[0]);

inline const Preset kPresets[] = {

 // ---- Growls
 { "First Drop", "The talking growl. Play low, C1 to G2.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_W3,3},{P_Out,-2.2f},{-1,0}
 }},
 { "Gravel Pit", "Rough and low, with a slow chew.", 0, {
   {P_Algo,0},{P_Fm,0.55f},{P_Feedback,0.55f},{P_R2,1},{P_R3,0.5f},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,18},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_DriveType,1},{P_Crush,0.15f},{P_Shift,-3},{P_Out,-0.5f},
   {-1,0}
 }},
 { "Concrete Mixer", "Folded triplet growl.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.45f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,6},{P_LfoFm,0.6f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,19},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_DriveType,2},{P_Bands,16},{P_Out,-0.7f},{-1,0}
 }},
 { "Swamp Mouth", "Wet, dark vowels, oo to ah.", 0, {
   {P_Algo,1},{P_Fm,0.3f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,2},{P_Vowel,0},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.6f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,9},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,1},{P_Shift,-5},{P_FiltType,1},{P_Cutoff,2600},
   {P_Reso,0.35f},{P_Out,-2.2f},{-1,0}
 }},
 { "Chainsaw Choir", "Square teeth and wide unison.", 0, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,7},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,17},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.7f},{P_Glide,30},{P_W2,2},{P_W3,1},{P_Unison,3},{P_Detune,18},
   {P_DriveType,1},{P_Out,0.8f},{-1,0}
 }},
 { "Angry Uncle", "One grumpy word per beat.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.5f},{P_R2,1},{P_R3,2},{P_R4,2},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.5f},
   {P_LfoRate,3},{P_LfoFm,0.45f},{P_LfoVowel,3.6f},{P_Vowel,0.2f},{P_VocMix,0.92f},{P_Bite,0.9f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,14},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,2},{P_Out,-2.1f},{-1,0}
 }},
 { "Low Tide", "Smooth rolling growl for verses.", 0, {
   {P_Algo,1},{P_Fm,0.24f},{P_Feedback,0.12f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,3},{P_LfoFm,0.25f},{P_LfoVowel,2.2f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.25f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,6},{P_Squash,0.45f},{P_Sub,0.6f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,1},{P_Out,-4},{-1,0}
 }},
 { "Bone Grinder", "Metal ratios, tight and nasty.", 0, {
   {P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.3f},{P_R2,1.41f},{P_R3,2.76f},{P_R4,5.19f},{P_L2,0.6f},{P_L3,0.45f},{P_L4,0.4f},
   {P_LfoRate,7},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,20},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,2},{P_DriveType,2},{P_VocRel,12},{-1,0}
 }},
 { "Double Dare", "Two carriers a fifth apart.", 0, {
   {P_Algo,4},{P_Fm,0.4f},{P_Feedback,0.3f},{P_R2,1.5f},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,14},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,3},{P_Out,-0.6f},{-1,0}
 }},
 { "Sleepwalker", "Half-time growl that wakes up late.", 0, {
   {P_Algo,1},{P_Fm,0.15f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,1},{P_LfoFm,0.7f},{P_LfoVowel,3.6f},{P_Vowel,0},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,13},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_LfoShape,3},{P_Out,-1.9f},{-1,0}
 }},
 { "Broken Radio", "Crushed, narrow and rude.", 0, {
   {P_Algo,1},{P_Fm,0.42f},{P_Feedback,0.3f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,6},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,16},{P_Squash,0.7f},{P_Sub,0.45f},{P_Width,0.2f},{P_Glide,30},{P_Crush,0.45f},{P_FiltType,2},{P_Cutoff,1100},{P_Reso,0.35f},
   {P_LfoCut,1.5f},{P_Bands,12},{P_Out,-1.1f},{-1,0}
 }},
 { "Basilisk", "Formant waves pushed hard.", 0, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.45f},{P_L4,0.35f},
   {P_LfoRate,5},{P_LfoFm,0.45f},{P_LfoVowel,2.9f},{P_Vowel,0.3f},{P_VocMix,0.92f},{P_Bite,0.7f},{P_Buzz,0.4f},{P_ModFm,0.25f},{P_ModDecay,140},
   {P_Drive,16},{P_Squash,0.85f},{P_Sub,0.45f},{P_Width,0.45f},{P_Glide,30},{P_W2,3},{P_W3,3},{P_LfoShape,1},{P_Shift,2},
   {P_DriveType,0},{P_Out,-1},{-1,0}
 }},

 // ---- Talking
 { "Yoi Yoi", "One yoi per half beat. Hold notes and let it chew.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,3},{P_LfoFm,0.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-1},{-1,0}
 }},
 { "Slow Yoi", "One long yoi per beat.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,3},{P_LfoShape,3},{P_LfoFm,0.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-1.1f},{-1,0}
 }},
 { "Triplet Yoi", "Yoi in eighth triplets.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,6},{P_LfoShape,3},{P_LfoFm,0.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,14},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-0.9f},{-1,0}
 }},
 { "Backwards Yoi", "Ee down to oo.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,2},{P_LfoFm,0.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-1},{-1,0}
 }},
 { "Wah Wah Baby", "Oo to ah and back.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,2},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.6f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Shift,5},{P_Out,-0.9f},{-1,0}
 }},
 { "Yeah Yeah", "Ee, eh, ah: an attitude.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,3},{P_LfoShape,2},{P_LfoFm,0.2f},{P_LfoVowel,2.1f},{P_Vowel,1.9f},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.3f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-1.4f},{-1,0}
 }},
 { "Oh No", "Ah falling to oo on every beat.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,3},{P_LfoShape,2},{P_LfoFm,0.2f},{P_LfoVowel,2},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.95f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Shift,-1},{P_Out,-1.2f},{-1,0}
 }},
 { "Alien Phone Call", "Tiny throat, fast chatter.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,8},{P_LfoShape,5},{P_LfoFm,0.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.8f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,9},{P_Squash,0.7f},{P_Sub,0.2f},{P_Shift,9},{P_FiltType,3},{P_Cutoff,350},{P_Out,0.8f},
   {-1,0}
 }},
 { "Giant", "A huge throat speaking slowly.", 1, {
   {P_Algo,0},{P_Fm,0.25f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.7f},{P_Bands,32},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,10},{P_Squash,0.7f},{P_Sub,0.6f},{P_Shift,-10},{P_Out,-0.5f},{-1,0}
 }},
 { "Mumbler", "Random vowels, never the same twice.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,7},{P_LfoShape,5},{P_LfoFm,0.2f},{P_LfoVowel,3.4f},{P_Vowel,0.3f},{P_VocMix,1},{P_Bite,0.75f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-1},{-1,0}
 }},
 { "Two Word Reply", "Square flip between oh and ee.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,3},{P_LfoShape,4},{P_LfoFm,0.2f},{P_LfoVowel,3},{P_Vowel,1},{P_VocMix,1},{P_Bite,0.85f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_VocAtk,5},{P_Out,-2},{-1,0}
 }},
 { "Bite The Vowel", "Each hit says ow. No wobble.", 1, {
   {P_Algo,0},{P_Fm,0.35f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,3},{P_LfoFm,0},{P_LfoVowel,0},{P_Vowel,0.2f},{P_VocMix,1},{P_Bite,0.8f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.35f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_ModVowel,2.6f},{P_ModDecay,420},{P_Out,-1.6f},{-1,0}
 }},
 { "Wheel Talker", "No wobble: open the vowel with your mod wheel.", 1, {
   {P_Algo,0},{P_Fm,0.4f},{P_Feedback,0.15f},{P_R2,1},{P_R3,1},{P_R4,2},{P_L2,0.8f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,3},{P_LfoFm,0},{P_LfoVowel,0},{P_Vowel,0},{P_VocMix,1},{P_Bite,0.8f},{P_Buzz,0.55f},{P_Bands,28},
   {P_VocRel,14},{P_ModFm,0.1f},{P_Drive,12},{P_Squash,0.7f},{P_Sub,0.45f},{P_Out,-1.1f},{-1,0}
 }},

 // ---- Metal
 { "Metal Throat", "The vocoder is fed by a second FM voice.", 2, {
   {P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.45f},{P_R2,2},{P_R3,3.5f},{P_R4,7},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,6},{P_LfoShape,1},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,20},{P_DriveType,2},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_W4,3},{-1,0}
 }},
 { "Anvil", "Bell strike on every note, growl behind it.", 2, {
   {P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.45f},{P_R2,3.5f},{P_R3,7.1f},{P_R4,11},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,3},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,14},{P_DriveType,1},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_ModFm,0.7f},{P_ModDecay,90},{P_Out,-0.7f},{-1,0}
 }},
 { "Scrap Yard", "Clashing ratios and sample crush.", 2, {
   {P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.45f},{P_R2,1.73f},{P_R3,4.21f},{P_R4,9.3f},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,7},{P_LfoShape,5},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,17},{P_DriveType,2},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_Crush,0.35f},{-1,0}
 }},
 { "Tin Snake", "Thin, bright and slithering.", 2, {
   {P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.45f},{P_R2,4},{P_R3,5.5f},{P_R4,7},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.9f},{P_Bite,0.7f},{P_Shift,7},
   {P_Drive,20},{P_DriveType,2},{P_Squash,0.8f},{P_Sub,0.3f},{P_Width,0.6f},{P_Buzz,0.1f},{P_LfoCut,1.5f},{P_FiltType,2},{P_Cutoff,1800},
   {P_Reso,0.3f},{P_Out,0.5f},{-1,0}
 }},
 { "Submarine Door", "Slow groan through a big pipe.", 2, {
   {P_Algo,3},{P_Fm,0.4f},{P_Feedback,0.45f},{P_R2,0.5f},{P_R3,1.5f},{P_R4,3.02f},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,-9},
   {P_Drive,12},{P_DriveType,0},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_Space,0.35f},{P_Out,-1.1f},{-1,0}
 }},
 { "Circuit Bend", "Rectified and unstable.", 2, {
   {P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.8f},{P_R2,1},{P_R3,2.5f},{P_R4,7},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,8},{P_LfoShape,5},{P_LfoFm,0.7f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,22},{P_DriveType,3},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_Out,3.9f},{-1,0}
 }},
 { "Knife Sharpener", "Sixteenth scrapes.", 2, {
   {P_Algo,3},{P_Fm,0.65f},{P_Feedback,0.45f},{P_R2,5},{P_R3,8},{P_R4,13},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,7},{P_LfoShape,2},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,4},
   {P_Drive,15},{P_DriveType,2},{P_Squash,0.8f},{P_Sub,0.4f},{P_Width,0.6f},{P_VocRel,8},{P_Out,-0.9f},{-1,0}
 }},
 { "Robot Stomach", "Digestive triplets.", 2, {
   {P_Algo,3},{P_Fm,0.6f},{P_Feedback,0.45f},{P_R2,1},{P_R3,1.5f},{P_R4,2.5f},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,4},{P_LfoShape,0},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.95f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,16},{P_DriveType,0},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_Bands,14},{P_Out,-0.6f},{-1,0}
 }},
 { "Rust", "Dirty noise riding the bass.", 2, {
   {P_Algo,3},{P_Fm,0.45f},{P_Feedback,0.45f},{P_R2,2},{P_R3,3.5f},{P_R4,7},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,5},{P_LfoShape,1},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,1},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,18},{P_DriveType,1},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_Noise,0.7f},{P_Buzz,0.2f},{P_Out,0.6f},{-1,0}
 }},
 { "Foundry", "Heavy fold with a square wobble.", 2, {
   {P_Algo,3},{P_Fm,0.35f},{P_Feedback,0.45f},{P_R2,2},{P_R3,3},{P_R4,5},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,5},{P_LfoShape,4},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.75f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,24},{P_DriveType,2},{P_Squash,0.8f},{P_Sub,0.45f},{P_Width,0.6f},{P_W1,2},{P_Out,1},{-1,0}
 }},
 { "Glass Jaw", "Clean FM glass, hardly any dirt.", 2, {
   {P_Algo,3},{P_Fm,0.28f},{P_Feedback,0.1f},{P_R2,3},{P_R3,7},{P_R4,9},{P_L2,0.6f},{P_L3,0.4f},{P_L4,0.35f},
   {P_VocSource,1},{P_LfoRate,3},{P_LfoShape,1},{P_LfoFm,0.5f},{P_LfoVowel,3.2f},{P_Vowel,0.4f},{P_VocMix,0.35f},{P_Bite,0.7f},{P_Shift,-3},
   {P_Drive,3},{P_DriveType,0},{P_Squash,0.55f},{P_Sub,0.45f},{P_Width,0.6f},{P_Out,-3.8f},{-1,0}
 }},

 // ---- Screeches
 { "Screech Answer", "The high reply between growls. Play C3 and up.", 3, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,7},{P_LfoShape,2},{P_LfoFm,0.35f},{P_LfoVowel,1.6f},{P_Vowel,2.2f},{P_Shift,4},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,12},
   {P_ModDecay,90},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{-1,0}
 }},
 { "Kettle", "Rising whistle on every note.", 3, {
   {P_Algo,1},{P_Fm,0.35f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,9},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,1},{P_Vowel,2.2f},{P_Shift,4},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,-24},
   {P_ModDecay,500},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_Out,-0.7f},{-1,0}
 }},
 { "Seagull Attack", "Falling cry with a fast flutter.", 3, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,8},{P_LfoShape,0},{P_LfoFm,0.35f},{P_LfoVowel,2},{P_Vowel,1.8f},{P_Shift,7},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,19},
   {P_ModDecay,380},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_Out,-0.6f},{-1,0}
 }},
 { "Tyre Marks", "Long slide between notes. Play legato.", 3, {
   {P_Algo,1},{P_Fm,0.6f},{P_Feedback,0.65f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,9},{P_LfoShape,2},{P_LfoFm,0.35f},{P_LfoVowel,1.6f},{P_Vowel,2.2f},{P_Shift,4},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,0},
   {P_ModDecay,90},{P_Glide,260},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_Mode,1},{-1,0}
 }},
 { "Dentist", "Thin, bright drill.", 3, {
   {P_Algo,1},{P_Fm,0.35f},{P_Feedback,0.5f},{P_R2,1},{P_R3,8},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,9},{P_LfoShape,4},{P_LfoFm,0.35f},{P_LfoVowel,1.6f},{P_Vowel,2.2f},{P_Shift,9},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,5},
   {P_ModDecay,90},{P_Glide,45},{P_Unison,1},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.35f},
   {P_Space,0.2f},{P_FiltType,3},{P_Cutoff,900},{P_Out,-1.6f},{-1,0}
 }},
 { "Baby Dragon", "A small throat with a big temper.", 3, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,6},{P_LfoShape,1},{P_LfoFm,0.35f},{P_LfoVowel,2.6f},{P_Vowel,1.2f},{P_Shift,8},{P_VocMix,0.95f},{P_Bite,0.8f},{P_ModPitch,7},
   {P_ModDecay,90},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_Out,-0.7f},{-1,0}
 }},
 { "Siren Call", "Pitch falls and the vowel opens.", 3, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.35f},{P_LfoVowel,0.5f},{P_Vowel,3.4f},{P_Shift,4},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,24},
   {P_ModDecay,900},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.35f},{P_ModVowel,-2},{P_Out,-0.5f},{-1,0}
 }},
 { "Modem", "Square flips and sample crush.", 3, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,8},{P_LfoShape,4},{P_LfoFm,0.8f},{P_LfoVowel,3},{P_Vowel,0.8f},{P_Shift,4},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,0},
   {P_ModDecay,90},{P_Glide,45},{P_Unison,1},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.4f},
   {P_Space,0.2f},{P_Crush,0.4f},{P_Bands,12},{P_Out,-0.8f},{-1,0}
 }},
 { "Hot Wire", "Feedback right at the edge.", 3, {
   {P_Algo,1},{P_Fm,0.4f},{P_Feedback,0.95f},{P_R2,1},{P_R3,4},{P_R4,2},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.8f},
   {P_LfoRate,7},{P_LfoShape,0},{P_LfoFm,0.35f},{P_LfoVowel,1.6f},{P_Vowel,2.2f},{P_Shift,4},{P_VocMix,0.4f},{P_Bite,0.6f},{P_ModPitch,12},
   {P_ModDecay,90},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,20},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_Out,0.9f},{-1,0}
 }},
 { "Laser Hen", "Two-octave blip, sixteenth clucks.", 3, {
   {P_Algo,1},{P_Fm,0.5f},{P_Feedback,0.5f},{P_R2,1},{P_R3,4},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,7},{P_LfoShape,3},{P_LfoFm,0.35f},{P_LfoVowel,3},{P_Vowel,0.8f},{P_Shift,4},{P_VocMix,0.9f},{P_Bite,0.6f},{P_ModPitch,24},
   {P_ModDecay,45},{P_Glide,45},{P_Unison,3},{P_Detune,14},{P_Drive,16},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_Decay,160},{P_Sustain,0.4f},{P_Out,0.6f},{-1,0}
 }},
 { "Tin Whistle Riot", "Hollow squares in unison.", 3, {
   {P_Algo,1},{P_Fm,0.22f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.7f},{P_L3,0.35f},{P_L4,0.4f},
   {P_LfoRate,8},{P_LfoShape,2},{P_LfoFm,0.35f},{P_LfoVowel,1.6f},{P_Vowel,2.2f},{P_Shift,4},{P_VocMix,0.7f},{P_Bite,0.6f},{P_ModPitch,3},
   {P_ModDecay,90},{P_Glide,45},{P_Unison,5},{P_Detune,26},{P_Drive,9},{P_DriveType,1},{P_Squash,0.7f},{P_Sub,0},{P_Width,0.7f},
   {P_Space,0.2f},{P_W1,2},{P_W2,2},{P_Out,-1.5f},{-1,0}
 }},

 // ---- Fills and Stutters
 { "Machine Gun", "Fast stutter for fills.", 4, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,8},{P_LfoShape,2},{P_LfoFm,0.6f},{P_LfoVowel,3},{P_Vowel,0.6f},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,1200},{P_LfoCut,3},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Out,-0.6f},
   {-1,0}
 }},
 { "Snare Roll Bass", "Thirty-second chatter.", 4, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,9},{P_LfoShape,2},{P_LfoFm,0.8f},{P_LfoVowel,1.2f},{P_Vowel,2},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,900},{P_LfoCut,4},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Out,-0.6f},
   {-1,0}
 }},
 { "Triplet Trip", "Triplet gate with a hollow middle.", 4, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,0},{P_LfoRate,6},{P_LfoShape,4},{P_LfoFm,0.6f},{P_LfoVowel,3},{P_Vowel,0.6f},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,4},{P_Cutoff,700},{P_LfoCut,2.5f},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Reso,0.6f},
   {P_Out,-0.6f},{-1,0}
 }},
 { "Dice Roll", "Random every sixteenth.", 4, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,7},{P_LfoShape,5},{P_LfoFm,0.6f},{P_LfoVowel,4},{P_Vowel,0},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,500},{P_LfoCut,4},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Out,-0.5f},
   {-1,0}
 }},
 { "Helicopter", "Slow blades, chopped low end.", 4, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,6},{P_LfoShape,2},{P_LfoFm,0.6f},{P_LfoVowel,1},{P_Vowel,0.6f},{P_VocMix,0.4f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,220},{P_LfoCut,4.5f},{P_Drive,14},{P_DriveType,0},{P_Squash,0.75f},{P_Sub,0.4f},{P_Reso,0.45f},
   {P_Out,-0.7f},{-1,0}
 }},
 { "Zipper", "Upward sixteenth zips.", 4, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,1},{P_LfoRate,7},{P_LfoShape,3},{P_LfoFm,0.6f},{P_LfoVowel,3},{P_Vowel,0.6f},{P_VocMix,0.5f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,300},{P_LfoCut,5},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Reso,0.7f},
   {P_Out,-0.6f},{-1,0}
 }},
 { "Broken Clock", "Quarter triplets that lurch.", 4, {
   {P_Algo,1},{P_Fm,0.2f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,0},{P_LfoRate,4},{P_LfoShape,5},{P_LfoFm,0.9f},{P_LfoVowel,3.6f},{P_Vowel,0.2f},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,0},{P_Cutoff,1200},{P_LfoCut,3},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Out,-1},
   {-1,0}
 }},
 { "Turbine", "Constant fast ripple under held notes.", 4, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,9},{P_LfoShape,0},{P_LfoFm,0.6f},{P_LfoVowel,1.5f},{P_Vowel,1.2f},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,1600},{P_LfoCut,1.5f},{P_Drive,18},{P_DriveType,0},{P_Squash,0.75f},{P_Sub,0.4f},{P_Unison,3},
   {P_Detune,20},{P_Width,0.7f},{P_Out,0.7f},{-1,0}
 }},
 { "Popcorn", "Short bursts. Play fast notes.", 4, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,7},{P_LfoShape,2},{P_LfoFm,0.6f},{P_LfoVowel,3},{P_Vowel,0.6f},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,1},{P_Cutoff,2000},{P_LfoCut,2},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Decay,90},
   {P_Sustain,0},{P_Release,30},{P_ModFm,0.6f},{P_ModDecay,50},{P_ModPitch,12},{P_Space,0.12f},{P_Attack,0},{P_Out,4.2f},{-1,0}
 }},
 { "Bit Rattle", "Crushed gate, eight-bit edges.", 4, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,8},{P_LfoShape,4},{P_LfoFm,0.6f},{P_LfoVowel,3},{P_Vowel,0.6f},{P_VocMix,0.6f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,0},{P_Cutoff,1200},{P_LfoCut,3},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_Crush,0.6f},
   {P_Unison,1},{P_Width,0.2f},{P_Out,0.7f},{-1,0}
 }},
 { "Brake Check", "A stutter that slows the vowel down.", 4, {
   {P_Algo,1},{P_Fm,0.55f},{P_Feedback,0.4f},{P_R2,1},{P_R3,2},{P_R4,5},{P_L2,0.75f},{P_L3,0.5f},{P_L4,0.3f},
   {P_W2,2},{P_LfoRate,3},{P_LfoShape,2},{P_LfoFm,0.9f},{P_LfoVowel,1},{P_Vowel,0.6f},{P_VocMix,0.8f},{P_VocAtk,1},{P_VocRel,8},
   {P_Bite,0.7f},{P_FiltType,2},{P_Cutoff,600},{P_LfoCut,2.5f},{P_Drive,18},{P_DriveType,1},{P_Squash,0.75f},{P_Sub,0.4f},{P_ModVowel,3},
   {P_ModDecay,600},{P_Out,-1.1f},{-1,0}
 }},

 // ---- Reese and Neuro
 { "Dark Reese", "Wide detuned saws with a slow filter.", 5, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,22},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,900},{P_LfoCut,1.6f},{P_Reso,0.2f},
   {P_Drive,10},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,2.4f},{-1,0}
 }},
 { "Tunnel Reese", "Notch sweep, drum and bass style.", 5, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,28},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,4},{P_Cutoff,600},{P_LfoCut,3},{P_Reso,0.15f},
   {P_Drive,14},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,2.1f},{-1,0}
 }},
 { "Neuro Snap", "Tight, modern and mid-heavy.", 5, {
   {P_Algo,2},{P_Fm,0.5f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,2},{P_Detune,9},{P_LfoRate,5},{P_LfoShape,2},{P_LfoFm,0.2f},{P_LfoVowel,2.6f},
   {P_Vowel,1},{P_VocMix,0.6f},{P_Buzz,0.5f},{P_Bite,0.7f},{P_ModFm,0.4f},{P_FiltType,0},{P_Cutoff,900},{P_LfoCut,1.6f},{P_Reso,0.2f},
   {P_Drive,18},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_ModDecay,80},{P_DriveType,2},{P_Out,2.7f},{-1,0}
 }},
 { "Techstep", "Hard-clipped Reese, no mercy.", 5, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,30},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,1600},{P_LfoCut,0.8f},{P_Reso,0.2f},
   {P_Drive,24},{P_Squash,0.8f},{P_Sub,0.5f},{P_Width,0.6f},{P_DriveType,1},{P_Out,3},{-1,0}
 }},
 { "Liquid Floor", "Soft and warm for rollers.", 5, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,3},{P_Detune,14},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,420},{P_LfoCut,0.8f},{P_Reso,0.2f},
   {P_Drive,4},{P_Squash,0.3f},{P_Sub,0.65f},{P_Width,0.35f},{P_Out,1.6f},{-1,0}
 }},
 { "Phase Worm", "Vocoder combing a wide saw.", 5, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,18},{P_LfoRate,3},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,3},
   {P_Vowel,0.2f},{P_VocMix,0.85f},{P_Buzz,0.5f},{P_Bite,0.5f},{P_ModFm,0},{P_FiltType,0},{P_Cutoff,900},{P_LfoCut,1.6f},{P_Reso,0.2f},
   {P_Drive,10},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_VocSource,1},{P_Bands,32},{P_Out,-1.6f},{-1,0}
 }},
 { "Hoover Bass", "Pitch dip and stacked squares.", 5, {
   {P_Algo,5},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,2},{P_W3,1},{P_R2,2},{P_R3,0.5f},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.7f},{P_L3,0.6f},{P_L4,0.3f},{P_Unison,5},{P_Detune,34},{P_LfoRate,1},{P_LfoShape,1},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,3000},{P_LfoCut,0.5f},{P_Reso,0.2f},
   {P_Drive,9},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_W2,2},{P_ModPitch,-7},{P_ModDecay,130},{P_Glide,70},{P_Out,2},
   {-1,0}
 }},
 { "Night Bus", "Low-pass rumble, slow triplets.", 5, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,22},{P_LfoRate,2},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,1},{P_Cutoff,260},{P_LfoCut,2.6f},{P_Reso,0.4f},
   {P_Drive,13},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,2.4f},{-1,0}
 }},
 { "Wasp Nest", "Buzzing high mids on a steady sub.", 5, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,2},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,5},{P_Detune,40},{P_LfoRate,7},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,3},{P_Cutoff,450},{P_LfoCut,1.2f},{P_Reso,0.2f},
   {P_Drive,17},{P_Squash,0.6f},{P_Sub,0.6f},{P_Width,0.6f},{P_DriveType,2},{P_Out,2.6f},{-1,0}
 }},
 { "Data Stream", "Random filter steps in sixteenths.", 5, {
   {P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.2f},{P_W1,1},{P_W3,1},{P_R2,1},{P_R3,1},{P_R4,2},{P_L1,0.9f},
   {P_L2,0.4f},{P_L3,0.8f},{P_L4,0.3f},{P_Unison,3},{P_Detune,22},{P_LfoRate,7},{P_LfoShape,5},{P_LfoFm,0.2f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,0.25f},{P_Buzz,0.5f},{P_Bite,0.3f},{P_ModFm,0},{P_FiltType,2},{P_Cutoff,500},{P_LfoCut,3},{P_Reso,0.55f},
   {P_Drive,16},{P_Squash,0.6f},{P_Sub,0.5f},{P_Width,0.6f},{P_Out,4.2f},{-1,0}
 }},

 // ---- Subs and 808s
 { "Pure Sub", "A clean sine and nothing else.", 6, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,0},{P_Squash,0},{P_Sub,1},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_L1,0},
   {P_Out,-1.1f},{-1,0}
 }},
 { "Warm Sub", "Sine with enough edge for small speakers.", 6, {
   {P_Algo,0},{P_Fm,0.12f},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,8},{P_Squash,0.2f},{P_Sub,0.8f},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_L1,0.7f},
   {-1,0}
 }},
 { "Long 808", "Punch, then a long tail.", 6, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,6},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_L1,0.9f},
   {P_ModPitch,24},{P_ModDecay,45},{P_Decay,2600},{P_Sustain,0},{P_Release,700},{P_Out,0.9f},{-1,0}
 }},
 { "Dirty 808", "Clipped tail with harmonics.", 6, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,20},{P_Squash,0.3f},{P_Sub,0},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_L1,1},
   {P_ModPitch,24},{P_ModDecay,50},{P_Decay,1800},{P_Sustain,0},{P_Release,500},{P_DriveType,1},{P_Out,5},{-1,0}
 }},
 { "Glide 808", "Overlap notes to slide.", 6, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,11},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,180},{P_Mode,1},
   {P_L1,1},{P_ModPitch,12},{P_ModDecay,40},{P_Decay,3200},{P_Sustain,0.25f},{P_Release,400},{P_Out,1.2f},{-1,0}
 }},
 { "Short Kick Bass", "Tight thump for busy patterns.", 6, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,9},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_L1,1},
   {P_ModPitch,36},{P_ModDecay,28},{P_Decay,260},{P_Sustain,0},{P_Release,60},{P_Out,3.8f},{-1,0}
 }},
 { "Sub Drop", "One note, falling two octaves. Hold it.", 6, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,4},{P_Squash,0},{P_Sub,0.8f},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_ModPitch,24},
   {P_ModDecay,2600},{P_L1,0.5f},{P_Decay,4000},{P_Sustain,0.6f},{P_Release,900},{P_Out,-7},{-1,0}
 }},
 { "Wobble Sub", "Quarter-note breathing low end.", 6, {
   {P_Algo,0},{P_Fm,0.05f},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0.35f},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,10},{P_Squash,0.3f},{P_Sub,0.8f},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_LfoRate,3},
   {P_LfoShape,0},{P_L1,0.7f},{P_Out,-0.7f},{-1,0}
 }},
 { "Tape 808", "Soft, rounded and slightly crushed.", 6, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,13},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_L1,1},
   {P_ModPitch,19},{P_ModDecay,60},{P_Decay,1500},{P_Sustain,0},{P_Release,350},{P_Crush,0.2f},{P_FiltType,1},{P_Cutoff,900},{P_Out,2.1f},
   {-1,0}
 }},
 { "Garage Bass", "Short, hollow and bouncy.", 6, {
   {P_Algo,0},{P_Fm,0},{P_Feedback,0},{P_L2,0.4f},{P_L3,0},{P_L4,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},
   {P_VocMix,0},{P_Drive,5},{P_Squash,0},{P_Sub,0.6f},{P_Width,0},{P_Space,0},{P_Unison,1},{P_Glide,0},{P_W1,2},
   {P_Decay,220},{P_Sustain,0.15f},{P_Release,70},{P_FiltType,1},{P_Cutoff,600},{P_Reso,0.3f},{P_L1,0.6f},{P_Out,5.5f},{-1,0}
 }},

 // ---- Leads
 { "Talkbox Lead", "A singing lead. Bend it and slide.", 7, {
   {P_Algo,1},{P_Fm,0.3f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0},{P_LfoVowel,0},{P_Vowel,1.4f},{P_VocMix,1},{P_Buzz,0.9f},{P_Bite,0.6f},{P_ModFm,0.15f},
   {P_Glide,90},{P_Unison,1},{P_Detune,12},{P_Drive,8},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.25f},{P_Mode,1},
   {P_ModVowel,1.8f},{P_ModDecay,260},{P_Bands,32},{P_Out,-4.5f},{-1,0}
 }},
 { "Laser Lead", "Bright unison with a sharp front.", 7, {
   {P_Algo,1},{P_Fm,0.25f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.1f},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0.1f},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0.5f},
   {P_Glide,60},{P_Unison,5},{P_Detune,20},{P_Drive,8},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.3f},{P_W1,1},
   {P_ModDecay,120},{P_Out,-2.1f},{-1,0}
 }},
 { "Square Hero", "Chiptune body, stadium tail.", 7, {
   {P_Algo,1},{P_Fm,0},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0},
   {P_Glide,60},{P_Unison,2},{P_Detune,8},{P_Drive,4},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.4f},{P_W1,2},
   {P_Out,-5.1f},{-1,0}
 }},
 { "Hyper Saw", "Five wide saws for the hook.", 7, {
   {P_Algo,5},{P_Fm,0},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0},{P_L3,0.7f},{P_L4,0},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.1f},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0.15f},
   {P_Glide,60},{P_Unison,5},{P_Detune,32},{P_Drive,5},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.9f},{P_Space,0.35f},{P_W1,1},
   {P_W3,1},{P_Out,-0.9f},{-1,0}
 }},
 { "Whistle Lead", "Pure tone with a slow vowel.", 7, {
   {P_Algo,1},{P_Fm,0.05f},{P_Feedback,0},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.05f},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0.2f},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0.15f},
   {P_Glide,120},{P_Unison,1},{P_Detune,12},{P_Drive,0},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.45f},{P_Mode,1},
   {P_Out,-3.6f},{-1,0}
 }},
 { "Vowel Violin", "Soft attack and singing mids.", 7, {
   {P_Algo,1},{P_Fm,0.3f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.1f},{P_LfoVowel,0.8f},{P_Vowel,1.8f},{P_VocMix,0.9f},{P_Buzz,0.8f},{P_Bite,0.4f},{P_ModFm,0.15f},
   {P_Glide,60},{P_Unison,3},{P_Detune,12},{P_Drive,3},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.4f},{P_Attack,90},
   {P_Release,260},{P_W1,1},{P_Out,-2.2f},{-1,0}
 }},
 { "Acid Tongue", "Resonant squelch with vowels.", 7, {
   {P_Algo,1},{P_Fm,0.3f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,7},{P_LfoShape,2},{P_LfoFm,0.1f},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0.3f},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0.15f},
   {P_Glide,80},{P_Unison,1},{P_Detune,12},{P_Drive,14},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.25f},{P_W1,1},
   {P_FiltType,1},{P_Cutoff,500},{P_Reso,0.85f},{P_ModPitch,0},{P_LfoCut,2.5f},{P_Out,-2.5f},{-1,0}
 }},
 { "Festival Horn", "Big brassy stab lead.", 7, {
   {P_Algo,0},{P_Fm,0.18f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0.1f},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0.3f},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0.4f},
   {P_Glide,60},{P_Unison,4},{P_Detune,18},{P_Drive,8},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.35f},{P_W1,1},
   {P_W2,1},{P_ModDecay,200},{P_Attack,12},{P_Out,-2.2f},{-1,0}
 }},
 { "Crying Robot", "Every note sobs downwards.", 7, {
   {P_Algo,1},{P_Fm,0.3f},{P_Feedback,0.2f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,6},{P_LfoShape,0},{P_LfoFm,0.2f},{P_LfoVowel,0},{P_Vowel,3.2f},{P_VocMix,1},{P_Buzz,0.6f},{P_Bite,0.4f},{P_ModFm,0.15f},
   {P_Glide,60},{P_Unison,3},{P_Detune,12},{P_Drive,8},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.3f},{P_ModPitch,5},
   {P_ModDecay,700},{P_ModVowel,-2.4f},{P_Out,-3.3f},{-1,0}
 }},
 { "Glass Lead", "Clean FM bell with bite.", 7, {
   {P_Algo,3},{P_Fm,0.2f},{P_Feedback,0.2f},{P_R2,3},{P_R3,7},{P_R4,5},{P_L2,0.6f},{P_L3,0.35f},{P_L4,0.3f},
   {P_LfoRate,5},{P_LfoShape,0},{P_LfoFm,0},{P_LfoVowel,0.6f},{P_Vowel,2},{P_VocMix,0},{P_Buzz,0.5f},{P_Bite,0.4f},{P_ModFm,0.35f},
   {P_Glide,60},{P_Unison,3},{P_Detune,12},{P_Drive,1},{P_Squash,0.5f},{P_Sub,0},{P_Width,0.6f},{P_Space,0.25f},{P_ModDecay,300},
   {P_Decay,900},{P_Sustain,0.4f},{P_Release,300},{P_Out,-0.6f},{-1,0}
 }},

 // ---- Robots and Choirs
 { "Robot Choir", "Pads with a slow vowel sweep. Play chords.", 8, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,60},{P_Release,500},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.15f},{P_LfoVowel,2.5f},
   {P_Vowel,0.8f},{P_VocMix,1},{P_Buzz,0.7f},{P_Noise,0.15f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.4f},{P_Out,-6.3f},{-1,0}
 }},
 { "Cathedral Machine", "Huge, dark and slow.", 8, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,350},{P_Release,1600},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.15f},{P_LfoVowel,2},
   {P_Vowel,0},{P_VocMix,1},{P_Buzz,0.7f},{P_Noise,0.25f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.9f},{P_Shift,-4},{P_Out,-8.5f},{-1,0}
 }},
 { "Angel Factory", "Bright ahs with air.", 8, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,180},{P_Release,900},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.15f},{P_LfoVowel,0.8f},
   {P_Vowel,1.8f},{P_VocMix,1},{P_Buzz,0.85f},{P_Noise,0.5f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.7f},{P_Shift,5},{P_Out,-6.1f},{-1,0}
 }},
 { "Android Chant", "Rhythmic oh-ah chords.", 8, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,5},{P_Release,160},{P_LfoRate,3},{P_LfoShape,4},{P_LfoFm,0.15f},{P_LfoVowel,1},
   {P_Vowel,1},{P_VocMix,1},{P_Buzz,0.7f},{P_Noise,0.15f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,8},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.25f},{P_Out,-4.2f},{-1,0}
 }},
 { "Computer Says Ah", "Flat, steady and synthetic.", 8, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,1},{P_Detune,6},{P_Attack,5},{P_Release,80},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0},{P_LfoVowel,0},
   {P_Vowel,2},{P_VocMix,1},{P_Buzz,0.7f},{P_Noise,0},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.1f},{P_Bands,12},{P_Out,-6.5f},{-1,0}
 }},
 { "Ghost Protocol", "Whispered chords, mostly breath.", 8, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.1f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,220},{P_Release,1200},{P_LfoRate,0},{P_LfoShape,0},{P_LfoFm,0.15f},{P_LfoVowel,3},
   {P_Vowel,0.5f},{P_VocMix,1},{P_Buzz,0.15f},{P_Noise,1},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.8f},{P_Out,-6.2f},{-1,0}
 }},
 { "Vocal Stack", "Five-voice unison ee to ah.", 8, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,5},{P_Detune,24},{P_Attack,15},{P_Release,500},{P_LfoRate,1},{P_LfoShape,2},{P_LfoFm,0.15f},{P_LfoVowel,2},
   {P_Vowel,2},{P_VocMix,1},{P_Buzz,0.9f},{P_Noise,0.15f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.4f},{P_Out,-6.2f},{-1,0}
 }},
 { "Broken Hymn", "Crushed choir with random vowels.", 8, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,60},{P_Release,500},{P_LfoRate,3},{P_LfoShape,5},{P_LfoFm,0.15f},{P_LfoVowel,3.5f},
   {P_Vowel,0.2f},{P_VocMix,1},{P_Buzz,0.7f},{P_Noise,0.15f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,9},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.5f},{P_Crush,0.4f},{P_Out,-5.2f},{-1,0}
 }},
 { "Trance Gate Choir", "Sixteenth gate feel for builds.", 8, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.25f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,1},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,5},{P_Release,120},{P_LfoRate,7},{P_LfoShape,4},{P_LfoFm,0.15f},{P_LfoVowel,0.6f},
   {P_Vowel,1.8f},{P_VocMix,1},{P_Buzz,0.7f},{P_Noise,0.15f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.35f},{P_FiltType,1},{P_Cutoff,350},{P_LfoCut,4.5f},{P_Out,-4.3f},{-1,0}
 }},
 { "Cold Machines", "Metallic choir from the FM voice.", 8, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.35f},{P_Feedback,0.1f},{P_R2,1},{P_R3,3.5f},{P_R4,5},{P_L2,0.6f},{P_L3,0.6f},
   {P_L4,0.4f},{P_Unison,3},{P_Detune,16},{P_Attack,60},{P_Release,500},{P_LfoRate,0},{P_LfoShape,1},{P_LfoFm,0.15f},{P_LfoVowel,2.6f},
   {P_Vowel,0.4f},{P_VocMix,1},{P_Buzz,0.3f},{P_Noise,0.15f},{P_Bite,0.45f},{P_VocRel,60},{P_ModFm,0},{P_Drive,4},{P_Squash,0.4f},
   {P_Sub,0},{P_Width,0.8f},{P_Space,0.6f},{P_VocSource,1},{P_Out,-7.7f},{-1,0}
 }},

 // ---- Stabs and Plucks
 { "FM Pluck", "Snappy and clean.", 9, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,2},{P_Detune,10},{P_Attack,0},{P_Decay,240},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,1},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_Out,7.2f},{-1,0}
 }},
 { "Vowel Pluck", "Every note says wow.", 9, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,2},{P_Detune,10},{P_Attack,0},{P_Decay,420},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,220},{P_VocMix,1},{P_Vowel,0.3f},{P_Buzz,0.7f},{P_Drive,6},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_ModVowel,2.4f},{P_Bite,0.8f},{P_Out,-0.8f},{-1,0}
 }},
 { "Rave Stab", "Minor chords at 140. You know the one.", 9, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,5},{P_Detune,26},{P_Attack,0},{P_Decay,320},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.2f},{P_ModDecay,90},{P_VocMix,0.15f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,10},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.4f},{P_W1,1},{P_W2,1},{P_Out,2.3f},{-1,0}
 }},
 { "House Organ", "Round drawbar thump.", 9, {
   {P_Mode,2},{P_Algo,5},{P_Fm,0},{P_Feedback,0.1f},{P_R2,2},{P_R3,3},{P_R4,4},{P_L2,0.6f},{P_L3,0.35f},
   {P_L4,0.25f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,300},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0},{P_ModDecay,90},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,5},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.2f},
   {P_Space,0.1f},{P_Out,1.5f},{-1,0}
 }},
 { "Marimba Bot", "Woody hit with a robot ring.", 9, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.16f},{P_Feedback,0.1f},{P_R2,4},{P_R3,10},{P_R4,3},{P_L2,0.6f},{P_L3,0.25f},
   {P_L4,0},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,380},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.3f},{P_ModDecay,40},{P_VocMix,0.2f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,0},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_Out,-1},{-1,0}
 }},
 { "Steel Bell", "Long metallic ring.", 9, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.22f},{P_Feedback,0.1f},{P_R2,3.5f},{P_R3,1.41f},{P_R4,7},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,2},{P_Detune,10},{P_Attack,0},{P_Decay,2200},{P_Sustain,0},{P_Release,1200},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.3f},{P_ModDecay,500},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,0},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.55f},{P_Out,-2},{-1,0}
 }},
 { "Garage Chord", "Swung organ stab with bite.", 9, {
   {P_Mode,2},{P_Algo,2},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.5f},
   {P_L4,0.3f},{P_Unison,2},{P_Detune,10},{P_Attack,0},{P_Decay,190},{P_Sustain,0},{P_Release,90},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,90},{P_VocMix,0.1f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,7},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_W1,2},{P_FiltType,1},{P_Cutoff,2200},{P_Out,4.6f},{-1,0}
 }},
 { "Zap", "Fast pitch drop for ear candy.", 9, {
   {P_Mode,0},{P_Algo,3},{P_Fm,0.2f},{P_Feedback,0.1f},{P_R2,1},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.4f},
   {P_L4,0.3f},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,170},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,60},{P_VocMix,0},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,8},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.25f},{P_ModPitch,48},{-1,0}
 }},
 { "Orchestra Hit Bot", "Big, wide and rude.", 9, {
   {P_Mode,2},{P_Algo,5},{P_Fm,0.3f},{P_Feedback,0.1f},{P_R2,0.5f},{P_R3,2},{P_R4,1.5f},{P_L2,0.7f},{P_L3,0.4f},
   {P_L4,0.4f},{P_Unison,5},{P_Detune,30},{P_Attack,0},{P_Decay,380},{P_Sustain,0},{P_Release,120},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.5f},{P_ModDecay,90},{P_VocMix,0.5f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,13},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.5f},{P_W1,1},{P_W3,2},{P_Noise,0.4f},{P_Out,0.8f},{-1,0}
 }},
 { "Kalimba Circuit", "Small plucks with a soft echo of a voice.", 9, {
   {P_Mode,2},{P_Algo,3},{P_Fm,0.12f},{P_Feedback,0.1f},{P_R2,5},{P_R3,2},{P_R4,3},{P_L2,0.6f},{P_L3,0.2f},
   {P_L4,0},{P_Unison,1},{P_Detune,10},{P_Attack,0},{P_Decay,520},{P_Sustain,0},{P_Release,300},{P_LfoFm,0},{P_LfoVowel,0},
   {P_ModFm,0.2f},{P_ModDecay,70},{P_VocMix,0.4f},{P_Vowel,2},{P_Buzz,0.4f},{P_Drive,0},{P_Squash,0.4f},{P_Sub,0},{P_Width,0.6f},
   {P_Space,0.45f},{P_Out,-2.2f},{-1,0}
 }},

 // ---- Effects
 { "Falling Star", "Four-octave dive. Hold one note.", 10, {
   {P_Algo,3},{P_Fm,0.4f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,1500},{P_ModFm,0},{P_VocMix,0.2f},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,0.6f},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.3f},{P_ModPitch,48},{P_ModDecay,2400},{P_LfoRate,8},{P_LfoShape,0},{P_Out,-3.7f},{-1,0}
 }},
 { "Riser", "Climbs for two bars. Hold one note.", 10, {
   {P_Algo,3},{P_Fm,0.5f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,2000},{P_Release,700},{P_ModFm,-0.4f},{P_VocMix,0.6f},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,0.6f},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.3f},{P_ModPitch,-36},{P_ModDecay,3000},{P_LfoRate,7},{P_LfoShape,0},{P_LfoVowel,1.5f},{P_Vowel,1},
   {P_Out,4.2f},{-1,0}
 }},
 { "Haunted Lift", "Creaking slow vowels in a big room.", 10, {
   {P_Algo,3},{P_Fm,0.4f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,500},{P_Release,700},{P_ModFm,0},{P_VocMix,0.6f},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,1},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.3f},{P_LfoRate,0},{P_LfoShape,0},{P_LfoVowel,4},{P_Vowel,0},{P_Shift,-6},{P_Noise,0.3f},
   {P_Out,-4.4f},{-1,0}
 }},
 { "Steam Vent", "Breath and hiss.", 10, {
   {P_Algo,3},{P_Fm,0.7f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,150},{P_Release,700},{P_ModFm,0},{P_VocMix,1},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,0.5f},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.3f},{P_Noise,1},{P_Buzz,0},{P_Vowel,3},{P_LfoVowel,1},{P_LfoRate,5},{P_L1,0.4f},
   {P_Shift,6},{P_Out,-1.1f},{-1,0}
 }},
 { "Warp Core", "Pulsing engine room.", 10, {
   {P_Algo,3},{P_Fm,0.2f},{P_Feedback,0.4f},{P_R2,0.5f},{P_R3,0.25f},{P_R4,1},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,700},{P_ModFm,0},{P_VocMix,0.6f},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.4f},{P_Width,0.9f},{P_Space,0.6f},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.3f},{P_LfoRate,5},{P_LfoShape,0},{P_FiltType,1},{P_Cutoff,500},{P_LfoCut,2},{P_Reso,0.6f},
   {P_Octave,-1},{P_Out,3.9f},{-1,0}
 }},
 { "Robot Panic", "Random everything.", 10, {
   {P_Algo,3},{P_Fm,0.1f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,700},{P_ModFm,0},{P_VocMix,1},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,0.3f},
   {P_Unison,1},{P_Detune,30},{P_LfoFm,1},{P_LfoRate,8},{P_LfoShape,5},{P_LfoVowel,4},{P_Vowel,0},{P_Shift,4},{P_Out,-3},
   {-1,0}
 }},
 { "Impact", "One hit with a long tail.", 10, {
   {P_Algo,3},{P_Fm,0.4f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,1800},{P_ModFm,0},{P_VocMix,0.6f},{P_Drive,18},{P_Squash,0.6f},{P_Sub,0.6f},{P_Width,0.9f},{P_Space,1},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0},{P_ModPitch,36},{P_ModDecay,120},{P_Decay,900},{P_Sustain,0},{P_Noise,0.6f},{P_Octave,-1},
   {P_Out,-2.8f},{-1,0}
 }},
 { "Radar", "Ping, wait, ping.", 10, {
   {P_Algo,0},{P_Fm,0.03f},{P_Feedback,0},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,1500},{P_ModFm,0},{P_VocMix,0},{P_Drive,0},{P_Squash,0.2f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,1},
   {P_Unison,1},{P_Detune,30},{P_LfoFm,0},{P_Decay,500},{P_Sustain,0},{P_Octave,1},{P_Out,-1.7f},{-1,0}
 }},
 { "Tape Start", "Spins up from a dead stop. Hold one note.", 10, {
   {P_Algo,3},{P_Fm,0.4f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,700},{P_ModFm,0},{P_VocMix,0.4f},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0.1f},{P_Width,0.9f},{P_Space,0.2f},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.3f},{P_ModPitch,-48},{P_ModDecay,900},{P_Mode,0},{P_LfoRate,7},{P_LfoShape,2},{P_Crush,0.25f},
   {P_Out,0.5f},{-1,0}
 }},
 { "Insects", "Tiny random chirps.", 10, {
   {P_Algo,3},{P_Fm,0.05f},{P_Feedback,0.4f},{P_R2,1.41f},{P_R3,2.7f},{P_R4,5.3f},{P_L2,0.6f},{P_L3,0.5f},{P_L4,0.4f},
   {P_Attack,5},{P_Release,700},{P_ModFm,0},{P_VocMix,0.3f},{P_Drive,9},{P_Squash,0.6f},{P_Sub,0},{P_Width,0.9f},{P_Space,0.45f},
   {P_Unison,3},{P_Detune,30},{P_LfoFm,0.9f},{P_Octave,2},{P_LfoRate,9},{P_LfoShape,5},{P_Decay,400},{P_Sustain,0.5f},{P_FiltType,3},
   {P_Cutoff,2500},{P_Out,0.7f},{-1,0}
 }},

 // ---- Your Voice
 { "Talk Into It", "Route a vocal to the sidechain and hold a note.", 11, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,28},{P_Bite,0.35f},{P_Buzz,0.65f},{P_Noise,0.3f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},{P_Drive,10},{P_Squash,0.6f},
   {P_Sub,0.3f},{P_Width,0.5f},{P_Out,2},{-1,0}
 }},
 { "Clear Speech", "The easiest one to understand.", 11, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,32},{P_Bite,0.15f},{P_Buzz,0.95f},{P_Noise,0.45f},{P_VocAtk,1},{P_VocRel,12},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},{P_Drive,3},{P_Squash,0.35f},
   {P_Sub,0.1f},{P_Width,0.5f},{-1,0}
 }},
 { "Classic Robot", "One flat note, hard edges.", 11, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,16},{P_Bite,0.35f},{P_Buzz,1},{P_Noise,0.2f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,1},{P_Detune,10},{P_Drive,5},{P_Squash,0.6f},
   {P_Sub,0},{P_Width,0.1f},{P_Octave,1},{P_Out,-0.9f},{-1,0}
 }},
 { "Chord Singer", "Poly. Hold a chord while you talk.", 11, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,32},{P_Bite,0.35f},{P_Buzz,0.9f},{P_Noise,0.4f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,14},{P_Drive,3},{P_Squash,0.6f},
   {P_Sub,0},{P_Width,0.5f},{P_Mode,2},{P_Octave,1},{P_Space,0.35f},{P_Out,-1.3f},{-1,0}
 }},
 { "Demon Voice", "Formants down, dirt up.", 11, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,28},{P_Bite,0.35f},{P_Buzz,0.4f},{P_Noise,0.3f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.6f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},{P_Drive,18},{P_Squash,0.6f},
   {P_Sub,0.5f},{P_Width,0.5f},{P_Shift,-8},{P_DriveType,2},{P_Space,0.25f},{P_Out,4.3f},{-1,0}
 }},
 { "Helium", "Formants up, very small robot.", 11, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,28},{P_Bite,0.35f},{P_Buzz,0.85f},{P_Noise,0.3f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,1},{P_Detune,10},{P_Drive,6},{P_Squash,0.6f},
   {P_Sub,0},{P_Width,0.5f},{P_Shift,10},{P_Octave,1},{P_Out,-1.9f},{-1,0}
 }},
 { "Drum Vocoder", "Feed it a drum loop: rhythmic bass.", 11, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,20},{P_Bite,0.5f},{P_Buzz,0.65f},{P_Noise,0.15f},{P_VocAtk,0.5f},{P_VocRel,45},{P_Algo,1},
   {P_Fm,0.55f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},{P_Drive,14},{P_Squash,0.6f},
   {P_Sub,0.45f},{P_Width,0.5f},{P_Out,1.4f},{-1,0}
 }},
 { "Frozen Words", "Long release smears every syllable.", 11, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,28},{P_Bite,0.35f},{P_Buzz,0.65f},{P_Noise,0.3f},{P_VocAtk,10},{P_VocRel,450},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,5},{P_Detune,20},{P_Drive,2},{P_Squash,0.6f},
   {P_Sub,0},{P_Width,0.5f},{P_Space,0.7f},{P_Mode,2},{P_Release,1200},{P_Octave,1},{P_Out,-3.5f},{-1,0}
 }},
 { "Megaphone", "Narrow, crushed and shouting.", 11, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,18},{P_Bite,0.35f},{P_Buzz,0.65f},{P_Noise,0.3f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.45f},{P_Feedback,0.35f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},{P_Drive,20},{P_Squash,0.6f},
   {P_Sub,0},{P_Width,0},{P_FiltType,2},{P_Cutoff,1400},{P_Reso,0.3f},{P_Crush,0.35f},{P_DriveType,1},{P_Octave,1},{P_Out,5.6f},
   {-1,0}
 }},
 { "Growl Reader", "Your words, spoken by the growl.", 11, {
   {P_VocSource,2},{P_VocMix,1},{P_Bands,28},{P_Bite,0.55f},{P_Buzz,0.2f},{P_Noise,0.1f},{P_VocAtk,2},{P_VocRel,20},{P_Algo,1},
   {P_Fm,0.6f},{P_Feedback,0.5f},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Unison,3},{P_Detune,10},{P_Drive,16},{P_Squash,0.6f},
   {P_Sub,0.45f},{P_Width,0.5f},{P_R3,3},{P_R4,5},{P_Out,2.1f},{-1,0}
 }},

 // ---- Building Blocks
 { "Blank Sine", "Everything off. Start from here.", 12, {
   {P_VocMix,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Drive,0},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},
   {P_Feedback,0},{P_Fm,0},{P_Unison,1},{P_Out,3.6f},{-1,0}
 }},
 { "Plain FM Bass", "Vocoder off: the raw FM layer.", 12, {
   {P_VocMix,0},{P_LfoFm,0.3f},{P_LfoVowel,0},{P_ModFm,0.2f},{P_Drive,8},{P_Squash,0.4f},{P_Sub,0.5f},{P_Width,0.4f},{P_Space,0.08f},
   {P_Feedback,0.25f},{P_Fm,0.4f},{P_Unison,1},{P_Algo,0},{P_LfoRate,3},{P_Out,-3.9f},{-1,0}
 }},
 { "Two Operator", "One modulator, one carrier. Turn Growl.", 12, {
   {P_VocMix,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Drive,0},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},
   {P_Feedback,0},{P_Fm,0.15f},{P_Unison,1},{P_Algo,0},{P_L2,1},{P_L3,0},{P_L4,0},{P_Out,2.3f},{-1,0}
 }},
 { "Four Stack", "All four operators in a chain.", 12, {
   {P_VocMix,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Drive,0},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},
   {P_Feedback,0},{P_Fm,0.2f},{P_Unison,1},{P_Algo,0},{P_L2,0.8f},{P_L3,0.6f},{P_L4,0.5f},{P_R3,2},{P_R4,3},
   {P_Out,-0.5f},{-1,0}
 }},
 { "Bare Vocoder", "Saw through the throat. Turn Vowel.", 12, {
   {P_VocMix,1},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Drive,0},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},
   {P_Feedback,0},{P_Fm,0},{P_Unison,1},{P_Buzz,1},{P_Vowel,2},{P_Noise,0},{P_Out,4.9f},{-1,0}
 }},
 { "Vowel Sweep", "Bare vocoder with one slow sweep.", 12, {
   {P_VocMix,1},{P_LfoFm,0},{P_LfoVowel,4},{P_ModFm,0},{P_Drive,0},{P_Squash,0},{P_Sub,0},{P_Width,0},{P_Space,0},
   {P_Feedback,0},{P_Fm,0},{P_Unison,1},{P_Buzz,1},{P_Vowel,0},{P_LfoRate,1},{P_LfoShape,1},{P_Noise,0},{P_Out,0.6f},
   {-1,0}
 }},
 { "Wobble Only", "A filter wobble with no vowels.", 12, {
   {P_VocMix,0},{P_LfoFm,0},{P_LfoVowel,0},{P_ModFm,0},{P_Drive,4},{P_Squash,0},{P_Sub,0.4f},{P_Width,0},{P_Space,0},
   {P_Feedback,0},{P_Fm,0},{P_Unison,1},{P_W1,1},{P_FiltType,1},{P_Cutoff,250},{P_LfoCut,4},{P_Reso,0.4f},{P_LfoRate,5},
   {P_LfoShape,0},{P_Out,1.2f},{-1,0}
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
