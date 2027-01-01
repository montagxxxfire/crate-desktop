// "New sound": a starting point plus three plain questions.
#pragma once
#include "Presets.h"

namespace sol
{
struct StarterKind { const char* name; const char* does; const char* from; };
inline const StarterKind kStarters[] = {
    { "Blank",   "One plain wave. Nothing else on.", "Blank Sine" },
    { "Growl",   "Gritty bass that talks",           "First Drop" },
    { "Foghorn", "Slow swell, low and round",        "Harbour Horn" },
    { "Reese",   "Wide, drifting saws",              "Dark Reese" },
    { "Sub",     "Clean low end",                    "Warm Sub" },
    { "Screech", "High answer to a growl",           "Screech Answer" },
    { "Stab",    "One short hit",                    "FM Pluck" },
    { "Choir",   "Chords with vowels",               "Robot Choir" } };
inline constexpr int NumStarters = 8;

struct StarterQuestion { const char* ask; const char* answers[3]; };
inline const StarterQuestion kStarterQuestions[] = {
    { "How dirty?",             { "Clean", "Some",   "Filthy" } },
    { "How much does it move?", { "Still", "Steady", "Busy" } },
    { "Does it talk?",          { "No",    "A bit",  "Clearly" } } };

inline int presetNamed (const char* name)
{
    for (int i = 0; i < NumPresets; ++i)
    {
        const char* a = kPresets[i].name; const char* b = name;
        while (*a != 0 && *a == *b) { ++a; ++b; }
        if (*a == *b) return i;
    }
    return 0;
}

// Blank ignores the questions. Returns the preset whose macros go with the sound.
inline int makeStarter (int kind, int dirty, int moves, int talks, float* v)
{
    const int from = presetNamed (kStarters[kind].from);
    loadPreset (from, v);
    if (kind == 0) return from;

    const bool low = kind != 5 && kind != 6 && kind != 7;
    if (dirty == 0) { v[P_Drive] = 2;  v[P_Crush] = 0; v[P_Squash] = .3f; v[P_Feedback] *= .4f; }
    if (dirty == 1) { v[P_Drive] = 11; v[P_Crush] = 0; v[P_Squash] = .6f; }
    if (dirty == 2) { v[P_Drive] = 22; v[P_Squash] = .8f; v[P_DriveType] = 1; v[P_Feedback] += .2f; if (v[P_Feedback] > 1) v[P_Feedback] = 1; }

    v[P_LfoFm] = moves == 0 ? 0.0f : (moves == 1 ? .3f : .45f);
    v[P_LfoRate] = moves == 2 ? 7.0f : 3.0f;
    v[P_LfoCut] = 0;
    if (kind == 3 || kind == 2 || kind == 4) v[P_LfoCut] = moves == 0 ? 0.0f : (moves == 1 ? 1.2f : 2.2f);
    if (moves == 2 && kind != 7) v[P_LfoShape] = 2;
    if (kind == 7 && moves > 0) v[P_LfoRate] = moves == 1 ? 0.0f : 3.0f;

    v[P_VocSource] = 0;
    v[P_VocMix] = talks == 0 ? 0.0f : (talks == 1 ? .5f : 1.0f);
    v[P_LfoVowel] = moves == 0 || talks == 0 ? 0.0f : (talks == 1 ? 2.0f : 3.2f);
    v[P_Bite] = talks == 2 ? .8f : .5f;
    if (moves == 0) v[P_Vowel] = low ? 1.5f : 2.2f;
    if (talks == 2 && v[P_Buzz] < .5f) v[P_Buzz] = .5f;
    // dirt squeezes stabs louder and chords quieter; even that out
    if (kind == 6 && talks + moves > 0) v[P_Out] -= 4;
    if (kind == 7) v[P_Out] += dirty == 0 ? 2.0f : (dirty == 1 ? 5.0f : 8.5f);
    if (v[P_Out] > 12) v[P_Out] = 12;
    return from;
}
} // namespace sol
