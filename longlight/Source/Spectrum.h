// Longlight's sound sources. Each of thirty materials is a spectrum: how loud every partial is, where it sits, and how blurred it is.
// Going from one to another moves the spectrum itself, so halfway is a new sound and not a mix of two. The result is turned into
// long tables (a cloud of sine waves round every partial), which play back cheaply and never repeat audibly.
#pragma once
#include "Dsp.h"

namespace high
{
inline float bumpHz (float f, float c, float w) { const float d = (f - c) / w; return fexp (-d * d); }
inline float hash01 (int a, int b) { unsigned h = (unsigned) a * 374761393u + (unsigned) b * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffffff) / 16777216.0f; }
// how loud partial h is, at f hertz
inline float matAmp (int m, int h, float f)
{
    const float n = (float) h; const bool odd = h & 1;
    switch (m)
    {
        case 0:  return 1 / n;                                                                                                        // Saw
        case 1:  return odd ? 1 / n : 0.01f / n;                                                                                      // Square
        case 2:  return odd ? 1 / (n * n) : 0.01f / (n * n);                                                                          // Triangle
        case 3:  return h == 1 ? 1.0f : h == 2 ? 0.02f : 0;                                                                           // Sine
        case 4:  return fpow (n, -1.05f) * (0.55f + 0.5f * hash01 (h, 4)) * (1 + 0.9f * bumpHz (f, 520, 220) + 0.8f * bumpHz (f, 1500, 500) + 0.7f * bumpHz (f, 2900, 900)) / (1 + fpow (f / 6500, 3));   // Strings
        case 5:  return fpow (n, -0.75f) * (1 + 1.3f * bumpHz (f, 1100, 600)) / (1 + fpow (f / 3200, 3));                               // Brass
        case 6:  return h == 1 ? 1.0f : h == 2 ? 0.8f : h == 3 ? 0.55f : h == 4 ? 0.5f : h == 6 ? 0.3f : h == 8 ? 0.32f : h == 10 ? 0.1f : h == 12 ? 0.12f : h == 16 ? 0.1f : 0.002f;                  // Organ
        case 7:  return h == 1 ? 1.0f : h == 2 ? 0.28f : h == 3 ? 0.11f : 0.09f / (n * n);                                             // Flute
        case 8:  return (odd ? 1.0f : 0.35f) * fpow (n, -0.7f) * (0.3f + bumpHz (f, 1350, 500) + 0.5f * bumpHz (f, 3000, 700)) / (1 + fpow (f / 5000, 3));                                           // Reed
        case 9:  return fpow (n, -0.55f) * (0.05f + 1.0f * bumpHz (f, 760, 170) + 0.75f * bumpHz (f, 1220, 220) + 0.32f * bumpHz (f, 2700, 340) + 0.2f * bumpHz (f, 3500, 420) + 0.35f * bumpHz (f, 260, 180));   // Choir ah
        case 10: return fpow (n, -0.6f) * (0.03f + 1.0f * bumpHz (f, 340, 130) + 0.5f * bumpHz (f, 820, 170) + 0.1f * bumpHz (f, 2600, 380));                                                          // Choir oo
        case 11: return fpow (n, -0.2f) * (0.04f + 0.6f * bumpHz (f, 1900, 500) + 0.9f * bumpHz (f, 3900, 1100) + 0.6f * bumpHz (f, 7000, 2200));                                                     // Whisper
        case 12: return (h == 1 ? 0.7f : 0) + (h == 3 ? 0.9f : 0) + (h == 5 ? 0.45f : 0) + (h == 9 ? 0.35f : 0) + (h == 14 ? 0.18f : 0) + 0.01f / n;                                                 // Glass
        case 13: return h <= 12 ? (0.35f + 0.65f * hash01 (h, 13)) * fpow (n, -0.55f) : 0.01f / n;                                     // Bell
        case 14: return h <= 30 ? (0.3f + 0.7f * hash01 (h, 14)) * fpow (n, -0.35f) : 0.01f / n;                                       // Gong
        case 15: return (h == 2 ? 0.6f : h == 7 ? 0.8f : h == 11 ? 0.7f : h == 17 ? 0.5f : h == 23 ? 0.4f : h == 1 ? 0.35f : 0.01f / fsqrt (n)) / (1 + fpow (f / 11000, 4));                           // Ice
        case 16: return fpow (n, -0.45f) * (0.25f + 0.75f * hash01 (h, 16)) * (0.5f + bumpHz (f, 900, 300) + bumpHz (f, 2400, 500)) / (1 + fpow (f / 7000, 3));                                         // Bowed metal
        case 17: return h == 1 ? 1.0f : h == 2 ? 0.5f : h == 4 ? 0.16f : h == 6 ? 0.06f : 0.002f;                                      // Wine glass
        case 18: return fpow (n, -0.65f) * (0.45f + 0.55f * hash01 (h, 18)) * (0.6f + bumpHz (f, 700, 350)) / (1 + fpow (f / 3800, 3));                                                               // Harmonium
        case 19: return odd ? fpow (n, -1.3f) * (1 + 0.8f * bumpHz (f, 950, 300)) : 0.03f / n;                                         // Hollow pipe
        case 20: return h == 1 ? 1.0f : h == 2 ? 0.25f : h == 3 ? 0.4f : h == 4 ? 0.15f : 0.005f;                                      // Kalimba
        case 21: return fpow (n, -0.5f) * (h % 3 == 1 ? 1.0f : 0.25f) / (1 + fpow (f / 4200, 3));                                      // Swarm
        case 22: return (bumpHz (f, 1400, 300) + 0.8f * bumpHz (f, 2300, 250) + 0.05f) * (0.3f + 0.7f * hash01 (h, 22));               // Radio
        case 23: return fpow (n, -1.1f) * (1 + 2 * bumpHz (f, 420, 90) + 1.2f * bumpHz (f, 980, 140)) / (1 + fpow (f / 1700, 3));       // Whale
        case 24: return fpow (n, -1.5f) * (0.5f + 0.5f * hash01 (h, 24)) / (1 + fpow (f / 700, 3));                                    // Deep sea
        case 25: return fpow (n, -0.35f) * (0.5f + 0.5f * fcos (n * 0.9f)) * (0.35f + 0.65f * hash01 (h / 3, 25)) / (1 + fpow (f / 8000, 3));                                                        // Aurora
        case 26: return fpow (n, -0.25f) * (0.1f + 0.9f * hash01 (h, 26) * hash01 (h, 27)) * (0.3f + bumpHz (f, 3000, 1500)) / (1 + fpow (f / 9000, 4));                                               // Rust
        case 27: return bumpHz (f, 4200, 500) + 0.8f * bumpHz (f, 5600, 380) + (h == 1 ? 0.15f : 0) + 0.004f;                           // Insect
        case 28: return ((h & (h - 1)) == 0 ? 1.0f : h % 3 == 0 ? 0.35f : 0.06f) * fpow (n, -0.45f) / (1 + fpow (f / 5200, 3));         // Cathedral
        case 29: return fpow (n, -0.1f) * hash01 (h, 29) * (0.15f + bumpHz (f, 2500, 2500));                                           // Dust
        // the everyday ones
        case 30: return fpow (n, -1.05f) * (0.75f + 0.5f * hash01 (h, 30)) * (h % 8 == 0 ? 0.35f : 1.0f) / (1 + fpow (f / 2600, 2));           // Piano: the hammer sits an eighth of the way along
        case 31: return h == 1 ? 1.0f : h == 2 ? 0.34f : h == 3 ? 0.13f : h == 4 ? 0.07f : h == 7 ? 0.16f : h == 14 ? 0.07f : 0.012f / n;      // Electric piano: a tine and its ring
        case 32: return fabs_ (fsin (n * 0.44f)) * fpow (n, -0.45f) * (0.35f + 1.2f * bumpHz (f, 1900, 1100)) / (1 + fpow (f / 5500, 3));     // Clav
        case 33: return fabs_ (fsin (n * 0.60f)) * fpow (n, -1.1f) * (1 + 0.8f * bumpHz (f, 210, 90) + 0.4f * bumpHz (f, 2600, 900)) / (1 + fpow (f / 4200, 3)) + 0.002f / n;     // Guitar
        case 34: return fabs_ (fsin (n * 0.36f)) * fpow (n, -0.35f) * (0.25f + bumpHz (f, 3200, 2200)) / (1 + fpow (f / 9000, 4));             // Harpsichord
        case 35: return h == 1 ? 1.0f : h == 2 ? 0.02f : h == 4 ? 0.3f : h == 10 ? 0.1f : 0.001f;                                               // Vibraphone
        case 36: return fabs_ (fsin (n * 0.47f)) / n * 1.4f;                                                                                    // Pulse: a narrow one
        default: { const float d = (n - 5.4f) / 1.7f, e = (n - 11) / 2.2f; return 0.5f / n + 0.75f * fexp (-d * d) + 0.35f * fexp (-e * e); }  // Sync
    }
}
// where partial h sits, in multiples of the note
inline float matRatio (int m, int h)
{
    const float n = (float) h;
    switch (m)
    {
        case 13: { static const float r[12] = { 0.5f, 1, 1.183f, 1.506f, 2, 2.514f, 2.662f, 3.011f, 4.166f, 5.433f, 6.796f, 8.215f }; return h <= 12 ? r[h - 1] : n; }
        case 14: return h == 1 ? 1.0f : 0.5f + 0.62f * fpow (n, 0.92f) + 0.35f * hash01 (h, 140);
        case 12: { static const float r[5] = { 1, 2.32f, 4.25f, 6.63f, 9.38f }; return h == 1 ? r[0] : h == 3 ? r[1] : h == 5 ? r[2] : h == 9 ? r[3] : h == 14 ? r[4] : n; }
        case 15: return h == 1 ? 1.0f : n * (1 + 0.012f * (hash01 (h, 150) - 0.3f) * fsqrt (n));
        case 16: return h == 1 ? 1.0f : fpow (n, 1.045f);
        case 17: return h == 2 ? 2.32f : h == 4 ? 4.25f : n;
        case 30: return n * fsqrt (1 + 0.00042f * n * n) / fsqrt (1.00042f);      // stiff strings run sharp
        case 32: case 33: case 34: return n * fsqrt (1 + 0.00012f * n * n);
        case 20: return h == 2 ? 2.0f : h == 3 ? 5.4f : h == 4 ? 8.9f : n;
        case 21: return n + 0.10f * (hash01 (h, 210) - 0.5f) * n;
        case 26: return n * (1 + 0.08f * (hash01 (h, 260) - 0.5f));
        default: return n;
    }
}
inline float matBlur (int m) { static const float b[NumMats] = { 1, 1, 1, .6f, 1.7f, 1.2f, .5f, .9f, .8f, 1.8f, 1.6f, 5, .7f, .5f, .8f, .9f, 1.6f, .45f, 1, 1, .5f, 2.6f, 3.2f, 2.2f, 2.6f, 2.4f, 2.8f, 2.2f, 1.3f, 9, .5f, .35f, .45f, .5f, .4f, .3f, 1, 1 }; return b[m]; }

struct Recipe { int a = 4, b = 9; float blur = 0.35f, stretch = 0; bool operator== (const Recipe& o) const { return a == o.a && b == o.b && blur == o.blur && stretch == o.stretch; } };

// five steps from one material to the other, for each octave. Made when first needed, or all at once off the audio thread
struct Bank
{
    static constexpr int Bits = 16, N = 1 << Bits, Steps = 5, Zones = 8;
    float t[Steps][Zones][N + 1]; bool ready[Steps][Zones]; float hz[Zones]; Recipe r; float sr = 48000; int serial = 0;
    float re[N], im[N];

    void start (const Recipe& q, float rate) { r = q; sr = rate; ++serial; for (auto& s : ready) for (auto& z : s) z = false; for (int z = 0; z < Zones; ++z) { const int k = (int) (32.703f * (float) (1 << z) * (float) N / sr + 0.5f); hz[z] = (float) k * sr / (float) N; } }
    static int zoneFor (float f) { const int z = (int) (flog2 (f / 32.703f) + 0.5f + 8) - 8; return clampv (z, 0, Zones - 1); }
    void make (int s, int z)
    {
        if (ready[s][z]) return;
        for (int i = 0; i < N; ++i) re[i] = im[i] = 0;
        const float mix = (float) s / (float) (Steps - 1), f0 = hz[z], bin = sr / (float) N, top = minf (sr * 0.47f / 1.42f, 17000);
        const float wide = (0.6f + 95 * r.blur * r.blur) * (matBlur (r.a) + (matBlur (r.b) - matBlur (r.a)) * mix);
        float loud = 0;
        for (int h = 1; h <= 400; ++h)
        {
            const float ra = matRatio (r.a, h), rb = matRatio (r.b, h); float ratio = ra + (rb - ra) * mix; ratio = fpow (ratio, 1 + 0.16f * r.stretch);
            const float f = f0 * ratio; if (f > top * 1.3f && h > 40) break;
            const float la = flog2 (matAmp (r.a, h, f0 * ra) + 2.0e-4f), lb = flog2 (matAmp (r.b, h, f0 * rb) + 2.0e-4f); const float a = exp2_ (la + (lb - la) * mix) - 2.0e-4f;
            if (a < 2.0e-4f || f > top || f < 14) continue;
            // a cloud of sines round the partial; narrow ones are a single sine, right in tune
            const float bw = (exp2_ (wide / 1200) - 1) * f0 * fpow (ratio, 0.85f) / bin, at = f / bin; loud += a * a / (1 + fpow (f / 9000, 2)) * (f < 90 ? 0.5f : 1.0f);
            if (bw < 0.7f) { const int k = (int) (at + 0.5f); const float p = kTau * hash01 (h * 131 + z, 0); re[k] += a * fcos (p); im[k] += a * fsin (p); continue; }
            const int span = (int) (bw * 2.6f) + 1, k0 = (int) at; float e = 0; for (int k = -span; k <= span; ++k) { const float d = ((float) k) / bw; e += fexp (-2 * d * d); } const float n = a / fsqrt (e);
            for (int k = -span; k <= span; ++k) { const int b = k0 + k; if (b < 1 || b >= N / 2) continue; const float d = ((float) k) / bw, v = n * fexp (-d * d), p = kTau * hash01 (h * 131 + z, k); re[b] += v * fcos (p); im[b] += v * fsin (p); }
        }
        fft();
        float* o = t[s][z]; const float k = loud > 0 ? 0.24f / fsqrt (loud) : 0; for (int i = 0; i < N; ++i) o[i] = re[i] * k; o[N] = o[0];
        ready[s][z] = true;
    }
    void makeAll() { for (int s = 0; s < Steps; ++s) for (int z = 0; z < Zones; ++z) make (s, z); }
private:
    void fft()      // in place, radix 2
    {
        for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { float q = re[i]; re[i] = re[j]; re[j] = q; q = im[i]; im[i] = im[j]; im[j] = q; } }
        for (int len = 2; len <= N; len <<= 1)
        {
            const float a = kTau / (float) len; const float wr = fcos (a), wi = fsin (a); const int half = len / 2;
            if (len <= 64) { for (int i = 0; i < N; i += len) { float cr = 1, ci = 0; for (int k = 0; k < half; ++k) { bf (i + k, i + k + half, cr, ci); const float n = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = n; } } }
            else for (int k = 0; k < half; ++k) { const float cr = fcos (a * (float) k), ci = fsin (a * (float) k); for (int i = k; i < N; i += len) bf (i, i + half, cr, ci); }
        }
    }
    void bf (int a, int b, float cr, float ci) { const float xr = re[b] * cr - im[b] * ci, xi = re[b] * ci + im[b] * cr; re[b] = re[a] - xr; im[b] = im[a] - xi; re[a] += xr; im[a] += xi; }
};
} // namespace high
