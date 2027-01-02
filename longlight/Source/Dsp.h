// Maths and small building blocks, with no framework and no allocation.
#pragma once
#include "Params.h"
#ifdef HIGH_WASM
extern "C" { double sin(double); double cos(double); double tan(double); double exp(double); double pow(double,double); double log2(double); double atan2(double,double); }
#else
 #include <cmath>
#endif

namespace high
{
constexpr float kPi = 3.14159265358979f, kTau = 2 * kPi;
inline float fsin (float x) { return (float) ::sin ((double) x); }
inline float fcos (float x) { return (float) ::cos ((double) x); }
inline float ftan (float x) { return (float) ::tan ((double) x); }
inline float fexp (float x) { return (float) ::exp ((double) x); }
inline float fpow (float a, float b) { return (float) ::pow ((double) a, (double) b); }
inline float exp2_ (float x) { return (float) ::pow (2.0, (double) x); }
inline float flog2 (float x) { return (float) ::log2 ((double) x); }
inline float fabs_ (float x) { return __builtin_fabsf (x); }
inline float fsqrt (float x) { return __builtin_sqrtf (x); }
template <class T> T clampv (T x, T a, T b) { return x < a ? a : (x > b ? b : x); }
inline float maxf (float a, float b) { return a > b ? a : b; }
inline float minf (float a, float b) { return a < b ? a : b; }
inline float wrap01 (float x) { const int i = (int) x; x -= (float) i; return x < 0 ? x + 1.0f : x; }
inline float tanhA (float x) { x = clampv (x, -3.0f, 3.0f); return x * (27 + x * x) / (27 + 9 * x * x); }
inline float dbToGain (float d) { return fpow (10.0f, d * 0.05f); }

inline float skewOf (const ParamDef& d) { return d.mid != 0 ? (float) (-1.0 / ::log2 ((double) ((d.mid - d.min) / (d.max - d.min)))) : 1.0f; }
inline float toNorm (int p, float v)
{
    const auto& d = kParams[p]; const float t = clampv ((v - d.min) / (d.max - d.min), 0.0f, 1.0f);
    return d.mid != 0 && t > 0 ? fpow (t, skewOf (d)) : t;
}
inline float fromNorm (int p, float n)
{
    const auto& d = kParams[p]; n = clampv (n, 0.0f, 1.0f);
    if (d.mid != 0 && n > 0) n = fpow (n, 1.0f / skewOf (d));
    const float v = d.min + n * (d.max - d.min);
    return isStepped (p) ? (float) (int) (v + (v < 0 ? -0.5f : 0.5f)) : v;
}

struct Rng { unsigned s = 22222; float next() { s = s * 196314165u + 907633515u; return (float) (int) s * 4.6566129e-10f; } };

struct Svf      // trapezoidal state variable filter
{
    float a = 0, b = 0;
    struct C { float g, k, a1, a2, a3; };
    static C coef (float f, float q, float sr) { C c; c.g = ftan (kPi * clampv (f, 8.0f, sr * 0.46f) / sr); c.k = 1 / q; c.a1 = 1 / (1 + c.g * (c.g + c.k)); c.a2 = c.g * c.a1; c.a3 = c.g * c.a2; return c; }
    void run (const C& c, float x, float& lp, float& bp) { const float v3 = x - b, v1 = c.a1 * a + c.a2 * v3, v2 = b + c.a2 * a + c.a3 * v3; a = 2 * v1 - a; b = 2 * v2 - b; lp = v2; bp = v1; }
    float low (const C& c, float x) { float l, p; run (c, x, l, p); return l; }
    float high (const C& c, float x) { float l, p; run (c, x, l, p); return x - c.k * p - l; }
    float band (const C& c, float x) { float l, p; run (c, x, l, p); return c.k * p; }
};

struct Env      // linear attack, exponential decay and release
{
    enum { Off, Attack, Decay, Release };
    int stage = Off; float v = 0;
    void on (bool fromZero) { if (fromZero) v = 0; stage = Attack; }
    void off() { if (stage != Off) stage = Release; }
    float run (float atkInc, float decC, float sus, float relC)
    {
        if (stage == Attack) { v += atkInc; if (v >= 1) { v = 1; stage = Decay; } }
        else if (stage == Decay) v = sus + (v - sus) * decC;
        else if (stage == Release) { v *= relC; if (v < 1.0e-5f) { v = 0; stage = Off; } }
        return v;
    }
};
inline float timeCoef (float ms, float sr) { return fexp (-4.6f / maxf (1.0f, ms * 0.001f * sr)); }
} // namespace high
