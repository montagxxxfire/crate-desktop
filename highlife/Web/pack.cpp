// Prints the table the page reads: every control, group and sound
#include <cstdio>
#include "../Source/Dsp.h"
#include "../Source/Presets.h"
using namespace high;
int main() { printf ("{\"params\":["); for (int i = 0; i < NumParams; ++i) { const auto& p = kParams[i]; printf ("%s{\"id\":\"%s\",\"name\":\"%s\",\"group\":\"%s\",\"min\":%g,\"max\":%g,\"def\":%g,\"mid\":%g,\"unit\":\"%s\",\"step\":%d,\"choices\":\"%s\"}", i ? "," : "", p.id, p.name, p.group, p.min, p.max, p.def, p.mid, p.unit, isStepped (i), p.choices ? p.choices : ""); }
    printf ("],\"groups\":["); for (int i = 0; i < NumGroups; ++i) printf ("%s{\"name\":\"%s\",\"shift\":%d}", i ? "," : "", kGroups[i].name, kGroups[i].shift + 24); printf ("],\"tags\":[],\"presets\":[");
    for (int i = 0; i < NumPresets; ++i) { float v[NumParams]; loadPreset (i, v); printf ("%s{\"name\":\"%s\",\"hint\":\"%s\",\"g\":%d,\"t\":0,\"v\":[", i ? "," : "", kPresets[i].name, kPresets[i].hint, kPresets[i].group); for (int p = 0; p < NumParams; ++p) printf ("%s%.6g", p ? "," : "", v[p]); printf ("],\"mc\":["); for (int m = 0; m < 8; ++m) { int to[6]; float a[6]; const int n = macroOf (i, m, to, a); printf ("%s[\"%s\"", m ? "," : "", kPresets[i].macro[m].name); for (int k = 0; k < n; ++k) printf (",[%d,%g]", to[k], a[k]); printf ("]"); } printf ("]}"); } printf ("]}\n"); }
