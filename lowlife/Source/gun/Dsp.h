// Small DSP building blocks, shared with Solstice.
#pragma once
#ifdef GUN_WASM
extern "C" { double sin(double); double cos(double); double tan(double); double exp(double);
             double pow(double,double); double log2(double); }
#else
 #include <cmath>
#endif

namespace gun
{
constexpr float kPi = 3.14159265358979f;
inline float fsin (float x) { return (float) ::sin ((double) x); }
inline float fcos (float x) { return (float) ::cos ((double) x); }
inline float ftan (float x) { return (float) ::tan ((double) x); }
inline float fexp (float x) { return (float) ::exp ((double) x); }
inline float exp2f_ (float x) { return (float) ::pow (2.0, (double) x); }
inline float fpow (float a, float b) { return (float) ::pow ((double) a, (double) b); }
inline float flog2 (float x) { return (float) ::log2 ((double) x); }
inline float fabs_ (float x) { return x < 0 ? -x : x; }
#ifdef GUN_WASM
inline float fsqrt (float x) { return __builtin_sqrtf (x); }
#else
inline float fsqrt (float x) { return std::sqrt (x); }
#endif
template <class T> T clampv (T x, T a, T b) { return x < a ? a : (x > b ? b : x); }
inline float maxf (float a, float b) { return a > b ? a : b; }
inline float minf (float a, float b) { return a < b ? a : b; }
inline float wrap01 (float x) { int i = (int) x; x -= (float) i; return x < 0 ? x + 1.0f : x; }
inline float tanhA (float x) { x = clampv (x, -3.0f, 3.0f); return x * (27 + x * x) / (27 + 9 * x * x); }
inline float dbToGain (float d) { return fpow (10.0f, d * 0.05f); }
inline float gainToDb (float g) { return 6.0206f * flog2 (g + 1.0e-7f); }

struct Rng { unsigned s = 22222; float next() { s = s * 196314165u + 907633515u; return (float) (int) s * 4.6566129e-10f; } };

struct Biquad
{
    float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    void bandpass (float f, float q, float sr)
    {
        const float w = 2 * kPi * clampv (f, 10.0f, sr * 0.45f) / sr, al = fsin (w) / (2 * q), n = 1 / (1 + al);
        b0 = al * n; b1 = 0; b2 = -al * n; a1 = -2 * fcos (w) * n; a2 = (1 - al) * n;
    }
    void lowpass (float f, float q, float sr)
    {
        const float w = 2 * kPi * f / sr, c = fcos (w), al = fsin (w) / (2 * q), n = 1 / (1 + al);
        b1 = (1 - c) * n; b0 = b2 = b1 * 0.5f; a1 = -2 * c * n; a2 = (1 - al) * n;
    }
    void highpass (float f, float q, float sr)
    {
        const float w = 2 * kPi * f / sr, c = fcos (w), al = fsin (w) / (2 * q), n = 1 / (1 + al);
        b1 = -(1 + c) * n; b0 = b2 = -b1 * 0.5f; a1 = -2 * c * n; a2 = (1 - al) * n;
    }
};
struct BqState
{
    float z1 = 0, z2 = 0;
    float run (const Biquad& c, float x)
    {
        const float y = c.b0 * x + z1;
        z1 = c.b1 * x - c.a1 * y + z2;
        z2 = c.b2 * x - c.a2 * y;
        return y;
    }
};

// 47-tap half-band FIR for 2x over/undersampling
struct HalfBand
{
    static constexpr int T = 47, H = 23;
    float c[T];
    HalfBand()
    {
        float sum = 0;
        for (int i = 0; i < T; ++i)
        {
            const int k = i - H;
            const float s = k == 0 ? 0.5f : fsin (kPi * k * 0.5f) / (kPi * k);
            const float r = 2 * kPi * (float) i / (T - 1);
            const float win = 0.35875f - 0.48829f * fcos (r) + 0.14128f * fcos (2 * r) - 0.01168f * fcos (3 * r);
            c[i] = (k != 0 && (k & 1) == 0) ? 0.0f : s * win;
            sum += c[i];
        }
        for (auto& v : c) v /= sum;
    }
};
struct HbState
{
    float d[HalfBand::T * 2] = {}; int p = 0;
    void push (float x) { p = p == 0 ? HalfBand::T - 1 : p - 1; d[p] = d[p + HalfBand::T] = x; }
    float read (const HalfBand& h) const
    {
        const float* x = d + p; float y = h.c[HalfBand::H] * x[HalfBand::H];
        for (int i = 0; i < HalfBand::H; i += 2) y += h.c[i] * (x[i] + x[HalfBand::T - 1 - i]);
        return y;
    }
};

struct Env   // linear attack, a hold at full level, exponential decay and release
{
    enum { Idle, Att, Dec, Rel } st = Idle;
    float v = 0, held = 0;
    void on()  { st = Att; held = 0; }
    void off() { if (st != Idle) st = Rel; }
    float next (float a, float hold, float d, float s, float r)
    {
        switch (st)
        {
            case Att: v += a; if (v >= 1) { v = 1; st = Dec; } break;
            case Dec: if (held < hold) { held += 1; break; } v += (s - v) * d; break;
            case Rel: v -= v * r; if (v < 1.0e-4f) { v = 0; st = Idle; } break;
            case Idle: break;
        }
        return v;
    }
};

// the Pattern's shapes, 0..1 along
inline float patternShape (int shape, float p)
{
    auto fall = [] (float x) { x = 1 - x; return x * x; };                            // shots stay up, then drop
    auto shot = [] (float x) { return x < 0.4f ? 1.0f : (1 - x) * (1 - x) * 2.7778f; };
    switch (shape)
    {
        case 0: return fall (p);
        case 1: return p * p;
        case 2: { const float s = fsin (kPi * p); return s * s; }
        case 3: return shot (wrap01 (p * 1.9999f));
        case 4: return shot (wrap01 (p * 2.9999f));
        case 5: return shot (wrap01 (p * 7.9999f)) * (1 - 0.35f * p);
        case 6: return p < 0.5f ? shot (p * 2) : shot (wrap01 (p * 3.9999f));
        case 7: return wrap01 (p * 3.9999f) < 0.5f ? 1.0f : 0.0f;
        case 8: return 0.5f - 0.5f * fcos (2 * kPi * p);
        default: { unsigned h = (unsigned) (int) (p * 7.9999f) * 2654435761u + 0x9e3779b9u; h = (h ^ (h >> 15)) * 2246822519u; return (float) ((h >> 12) & 0xfff) / 4095.0f; }
    }
}
} // namespace gun
