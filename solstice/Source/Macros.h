// Macros: eight knobs that each move several controls at once.
// At zero a macro changes nothing. Amounts are fractions of a control's full
// travel, so +0.5 moves a knob half a turn from wherever the preset has it.
#pragma once
#include "Presets.h"
#ifndef SOL_WASM
 #include <cmath>
#endif

namespace sol
{
inline float skewOf (const ParamDef& d)
{
    return d.mid != 0 ? (float) (-1.0 / ::log2 ((double) ((d.mid - d.min) / (d.max - d.min)))) : 1.0f;
}
inline float toNorm (int p, float v)
{
    const auto& d = kParams[p];
    const float t = (v - d.min) / (d.max - d.min);
    return d.mid != 0 && t > 0 ? (float) ::pow ((double) t, (double) skewOf (d)) : t;
}
inline float fromNorm (int p, float n)
{
    const auto& d = kParams[p];
    n = n < 0 ? 0 : (n > 1 ? 1 : n);
    if (d.mid != 0 && n > 0) n = (float) ::pow ((double) n, 1.0 / (double) skewOf (d));
    const float v = d.min + n * (d.max - d.min);
    if (! isStepped (p)) return v;
    return (float) (int) (v + (v < 0 ? -0.5f : 0.5f));
}
} // namespace sol
