// Maths and small building blocks, with no framework and no allocation.
#pragma once
#include "Params.h"
#ifdef HIL_WASM
extern "C" { double sin(double); double cos(double); double tan(double); double exp(double); double pow(double,double); double log2(double); double atan2(double,double); }
#else
 #include <cmath>
#endif

namespace hil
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

// ---- single-cycle waves, described by their harmonics. The window draws from the same recipe.
inline float bump (float h, float c, float w) { const float d = (h - c) / w; return fexp (-d * d); }
inline float waveAmp (int w, int h)
{
    const float n = (float) h; const bool odd = h & 1;
    switch (w)
    {
        case 0:  return 1 / fpow (n, 0.9f);
        case 1:  return 1 / n * fexp (-n * 0.035f);
        case 2:  return odd ? 1 / n : 0;
        case 3:  return fabs_ (fsin (n * kPi * 0.11f)) * 1.6f / n;
        case 4:  return odd ? 1 / (n * n) : 0;
        case 5:  return h == 1 ? 1.0f : 0;
        case 6:  return (h == 1 || h == 4 || h == 9 || h == 15 || h == 24) ? 0.9f / fpow (n, 0.62f) : h < 30 ? 0.05f / n : 0;
        case 7:  return (h & (h - 1)) == 0 && h < 20 ? 1 / fpow (n, 0.55f) : (h == 3 || h == 6 || h == 12) ? 0.55f / fpow (n, 0.5f) : 0;
        case 8:  return odd ? (1 / n) * (1 + 1.8f * bump (n, 7, 3)) : 0.14f / n;
        case 9:  return 0.5f / n + 0.5f * bump (n, 3, 1.1f) + 0.34f * bump (n, 11, 2.4f) + 0.16f * bump (n, 19, 4);
        case 10: return 0.8f / n * fexp (-n * 0.05f) + 0.4f * bump (n, 2, 0.8f) + 0.22f * bump (n, 9, 2.4f);
        case 11: return (n < 6 ? 0.45f + 0.11f * n : 6.0f / (n * fpow (n, 0.5f) * 0.9f)) * 0.5f;
        case 12: return (1 / n) * (0.75f + 0.35f * fsin (n * 2.4f)) * (1 + 0.6f * bump (n, 8, 4));
        case 13: return (h % 7 == 1 || h % 5 == 2) ? 0.9f / fpow (n, 0.55f) : 0.08f / n;
        case 14: return odd ? 1 / (n * fsqrt (n)) * (h == 3 ? 0.35f : 1) : 0;
        default: return (h == 2 || h == 3 || h == 5 || h == 8 || h == 13 || h == 21) ? 0.8f / fpow (n, 0.4f) : h == 1 ? 0.35f : 0;
    }
}
inline float wavePhase (int w, int h)   // in cycles
{
    if (w == 13 || w == 15) { const float x = fsin ((float) h * 78.233f) * 43758.547f; return wrap01 (x - (float) (int) x + 1); }
    if (w == 9 || w == 10 || w == 12)  return 0.13f * (float) (h * h % 11);
    if (w == 4)  return ((h >> 1) & 1) ? 0.5f : 0;
    return 0;
}

struct Waves
{
    static constexpr int N = 1024, Mips = 10;
    float sine[N + 1];
    float t[NumWaves][Mips][N + 1];
    bool ready[NumWaves] = {};
    Waves() { for (int i = 0; i <= N; ++i) sine[i] = fsin (kTau * (float) i / N); }
    void make (int w)
    {
        if (ready[w]) return;
        float acc[N]; for (auto& a : acc) a = 0;
        int h = 1;
        for (int m = Mips - 1; m >= 0; --m)
        {
            const int top = 512 >> m;
            for (; h <= top && h < 500; ++h)
            {
                const float a = waveAmp (w, h); if (a < 1.0e-6f) continue;
                int ph = (int) (wavePhase (w, h) * N) & (N - 1);
                for (int i = 0; i < N; ++i) { acc[i] += a * sine[ph]; ph = (ph + h) & (N - 1); }
            }
            for (int i = 0; i < N; ++i) t[w][m][i] = acc[i];
        }
        float e = 0; for (int i = 0; i < N; ++i) e += t[w][0][i] * t[w][0][i];
        const float g = 0.42f / fsqrt (e / N + 1.0e-9f);
        for (int m = 0; m < Mips; ++m) { for (int i = 0; i < N; ++i) t[w][m][i] *= g; t[w][m][N] = t[w][m][0]; }
        ready[w] = true;
    }
    static int mipFor (float dt) { int m = 0; while (m < Mips - 1 && (float) (512 >> m) * dt > 0.48f) ++m; return m; }
    static float read (const float* s, float ph) { if (! (ph >= 0 && ph <= 1)) ph = 0; const float x = ph * N; const int i = (int) x; const float f = x - (float) i; return s[i & (N - 1)] + f * (s[(i & (N - 1)) + 1] - s[i & (N - 1)]); }
    float sin01 (float ph) const { return read (sine, wrap01 (ph)); }
};
// bends the time inside each cycle. The ends stay put, so there is no click
inline float warpPhase (float p, float k) { return p < k ? 0.5f * p / k : 0.5f + 0.5f * (p - k) / (1 - k); }
inline float warpKnee (float w) { return 0.5f - 0.44f * w; }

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

struct Half     // 2x up or down with eight allpasses, no added latency
{
    static constexpr float A[4] = { 0.07711507983241622f, 0.4820706250610472f, 0.7968204713315797f, 0.9412514277740471f };
    static constexpr float B[4] = { 0.2659685265210946f, 0.6651041532634957f, 0.8841015085506159f, 0.9820054141886075f };
    float xa[4] = {}, ya[4] = {}, xb[4] = {}, yb[4] = {};
    static float chain (const float* c, float* x, float* y, float v) { for (int i = 0; i < 4; ++i) { const float o = x[i] + c[i] * (v - y[i]); x[i] = v; y[i] = o; v = o; } return v; }
    void up (float v, float& o0, float& o1) { o0 = chain (A, xa, ya, v); o1 = chain (B, xb, yb, v); }
    float down (float i0, float i1) { return 0.5f * (chain (A, xa, ya, i1) + chain (B, xb, yb, i0)); }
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
} // namespace hil
