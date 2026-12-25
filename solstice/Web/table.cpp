// Prints the parameter and preset table as JSON for the browser page.
#include "../Source/Params.h"
#include <cstdio>
int main() { using namespace sol; printf ("{\"params\":[");
 for (int p = 0; p < NumParams; ++p) { auto& d = kParams[p]; printf ("%s{\"id\":\"%s\",\"name\":\"%s\",\"group\":\"%s\",\"min\":%g,\"max\":%g,\"def\":%g,\"mid\":%g,\"unit\":\"%s\",\"step\":%d,\"choices\":\"%s\"}", p ? "," : "", d.id, d.name, d.group, d.min, d.max, d.def, d.mid, d.unit, isStepped (p), d.choices ? d.choices : ""); }
 printf ("],\"presets\":["); for (int i = 0; i < NumPresets; ++i) { float v[NumParams]; loadPreset (i, v); printf ("%s{\"name\":\"%s\",\"hint\":\"%s\",\"v\":[", i ? "," : "", kPresets[i].name, kPresets[i].hint); for (int p = 0; p < NumParams; ++p) printf ("%s%g", p ? "," : "", v[p]); printf ("]}"); }
 printf ("]}\n"); }
