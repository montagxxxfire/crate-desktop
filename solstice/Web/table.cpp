// Prints the parameter and preset table as JSON for the browser page.
#include <cmath>
#include "../Source/Macros.h"
#include <cstdio>
int main() { using namespace sol; printf ("{\"params\":[");
 for (int p = 0; p < NumParams; ++p) { auto& d = kParams[p]; printf ("%s{\"id\":\"%s\",\"name\":\"%s\",\"group\":\"%s\",\"min\":%g,\"max\":%g,\"def\":%g,\"mid\":%g,\"unit\":\"%s\",\"step\":%d,\"choices\":\"%s\"}", p ? "," : "", d.id, d.name, d.group, d.min, d.max, d.def, d.mid, d.unit, isStepped (p), d.choices ? d.choices : ""); }
 printf ("],\"groups\":["); for (int g = 0; g < NumPresetGroups; ++g) printf ("%s{\"name\":\"%s\",\"shift\":%d}", g ? "," : "", kPresetGroups[g].name, kPresetGroups[g].demoShift);
 printf ("],\"tags\":["); for (int t = 0; t < NumTags; ++t) printf ("%s\"%s\"", t ? "," : "", kTagNames[t]);
 printf ("],\"presets\":["); for (int i = 0; i < NumPresets; ++i) { float v[NumParams]; loadPreset (i, v); printf ("%s{\"name\":\"%s\",\"hint\":\"%s\",\"g\":%d,\"t\":%u,\"m\":[%.2f,%.2f,%.2f,%.2f],\"v\":[", i ? "," : "", kPresets[i].name, kPresets[i].hint, kPresets[i].group, presetTags (v), presetMeter (v, 0), presetMeter (v, 1), presetMeter (v, 2), presetMeter (v, 3)); for (int p = 0; p < NumParams; ++p) printf ("%s%g", p ? "," : "", v[p]); printf ("],\"mc\":["); for (int m = 0; m < NumMacros; ++m) { printf ("%s[\"%s\"", m ? "," : "", kPresets[i].macro[m].name); for (const PV* q = kPresets[i].macro[m].to; q->p >= 0; ++q) printf (",[%d,%g]", q->p, q->v); printf ("]"); } printf ("]}"); }
 printf ("]}\n"); }
