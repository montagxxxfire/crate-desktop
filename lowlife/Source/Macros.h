// Presets and macros. At zero a macro changes nothing. Amounts are fractions of a control's full travel.
#pragma once
#include "Presets.h"
#include "gun/Presets.h"
namespace low
{
// the built-in sounds: Lowlife's own, then the Stab layer's, which came from Gunfinger
constexpr int NumSounds = NumPresets + gun::NumPresets, AllGroups = NumGroups + gun::NumPresetGroups;
inline const char* groupName (int g) { return g < NumGroups ? kGroups[g].name : (g < AllGroups ? gun::kPresetGroups[g - NumGroups].name : "My sounds"); }
inline const char* soundNameOf (int i) { return i < NumPresets ? kPresets[i].name : gun::kPresets[i - NumPresets].name; }
inline const char* soundHintOf (int i) { return i < NumPresets ? kPresets[i].hint : gun::kPresets[i - NumPresets].hint; }
inline int soundGroupOf (int i) { return i < NumPresets ? kPresets[i].group : NumGroups + gun::kPresets[i - NumPresets].group; }
inline int groupShift (int g) { return g < NumGroups ? kGroups[g].shift : (g < AllGroups ? gun::kPresetGroups[g - NumGroups].demoShift : 0); }
inline void loadPreset (int i, float* v)
{
    for (int p = 0; p < NumParams; ++p) v[p] = kParams[p].def;
    if (i < NumPresets) { for (const PV* q = kPresets[i].set; q->p >= 0; ++q) v[q->p] = q->v; return; }
    gun::loadPreset (i - NumPresets, v + P_Gun); v[P_Layer] = 1;
}
inline const char* macroNameOf (int i, int m) { return i < NumPresets ? kPresets[i].macro[m].name : gun::kPresets[i - NumPresets].macro[m].name; }
// what one macro of a sound moves, up to six controls. Returns how many
inline int macroOf (int i, int m, int* to, float* amt)
{
    int n = 0;
    if (i < NumPresets) { for (const PV* q = kPresets[i].macro[m].to; q->p >= 0 && n < 6; ++q, ++n) { to[n] = q->p; amt[n] = q->v; } }
    else for (const auto* q = gun::kPresets[i - NumPresets].macro[m].to; q->p >= 0 && n < 6; ++q, ++n) { to[n] = P_Gun + q->p; amt[n] = q->v; }
    return n;
}
} // namespace low
