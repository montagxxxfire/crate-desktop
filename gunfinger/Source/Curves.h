// What the displays draw: how loud a filter lets each frequency through.
#pragma once
#include "Engine.h"
namespace gun
{
inline float filterGain (int type, float fc, float res, float f)
{
    const float w = f / maxf (fc, 1.0f), k = 2 - 1.88f * res, d = fsqrt ((1 - w * w) * (1 - w * w) + k * k * w * w) + 1e-6f;
    switch (type)
    {
        case 1: return 1 / d;
        case 2: return w * (0.6f + 0.4f * k) / d;
        case 3: return w * w / d;
        case 4: return fabs_ (1 - w * w) / d;
        case 5: case 6: { const float fb = (0.35f + 0.6f * res) * (type == 5 ? 1.0f : -1.0f); return 1 / fsqrt (1 + fb * fb - 2 * fb * fcos (2 * kPi * w)) / (1 + 0.6f * fabs_ (fb)); }
        case 7:
        {
            static const float v[5][3] = { {300,870,2240}, {450,800,2540}, {730,1090,2440}, {530,1840,2480}, {270,2290,3010} };
            const float y = clampv (flog2 (fc / 100) / flog2 (60.0f), 0.0f, 1.0f) * 4; const int j = clampv ((int) y, 0, 3); const float m = y - (float) j, q = 1 / (2.5f + 11 * res);
            float s = 0.12f;
            for (int n = 0; n < 3; ++n) { const float u = f / (v[j][n] * fpow (v[j + 1][n] / v[j][n], m)); s += 1.2f * u * q / fsqrt ((1 - u * u) * (1 - u * u) + q * q * u * u) * (1 + 0.6f * res); }
            return s;
        }
        case 8:      // six all-pass stages against the straight signal, with feedback
        {
            // each stage turns the phase by -2 atan(w); six make -12 atan(w)
            const float t = w < 1 ? w : 1 / w, a0 = t * (0.9724f + t * t * (-0.1919f)), at = w < 1 ? a0 : kPi / 2 - a0, p = -12 * at, fb = 0.85f * res;
            const float c = fcos (p), s = fsin (p), dr = 1 - fb * c, di = -fb * s, nr = 1 + (1 - fb) * c, ni = (1 - fb) * s;
            return 0.62f * fsqrt ((nr * nr + ni * ni) / (dr * dr + di * di + 1e-6f));
        }
        case 9: { static const float at[4] = { 0.5f, 1.0f, 2.1f, 4.3f }; const float q = 0.9f - 0.65f * res; float g = 1; for (float a : at) { const float u = w / a; g *= fabs_ (1 - u * u) / fsqrt ((1 - u * u) * (1 - u * u) + q * q * u * u); } return g; }
        case 10: { const float q = 1.4f - 1.36f * res; return (1 + 0.55f * res * w) / fsqrt ((1 - w * w) * (1 - w * w) + q * q * w * w + 1e-6f); }
        default: return 1;
    }
}
} // namespace gun
