// Eighteen wavetables, sixteen frames each, worked out from maths when the plugin loads.
// Nothing is sampled. Each frame is kept in nine versions, every one with half the
// harmonics of the one before, so high notes don't alias.
#pragma once
#include "Dsp.h"

namespace gun
{
struct Wavetables
{
    static constexpr int Num = 18, Frames = 16, N = 2048, Mips = 9;     // mip k holds 512 >> k harmonics
    short w[Num][Mips][Frames][N + 1];                                  // 16 bit, to keep the memory down

    static const Wavetables& get() { static const Wavetables t; return t; }

    // a 0..1 position in the table, an already wrapped 0..1 phase
    static float read (const short (*f)[N + 1], float pos, float ph)
    {
        const float x = ph * N; int i = (int) x; if (i >= N) i = N - 1; const float t = x - (float) i;
        const float y = pos * (Frames - 1); int k = (int) y; if (k > Frames - 2) k = Frames - 2; const float m = y - (float) k;
        const short* a = f[k]; const short* b = f[k + 1];
        const float p = (float) a[i] + t * (float) (a[i + 1] - a[i]), q = (float) b[i] + t * (float) (b[i + 1] - b[i]);
        return (p + m * (q - p)) * (1.0f / 32000.0f);
    }
    static int mipFor (float freq, float sr)          // highest harmonic stays under about 20 kHz
    {
        const float h = minf (20000.0f, sr * 0.42f) / maxf (freq, 1.0f);
        int k = 0; float top = 512; while (top > h && k < Mips - 1) { top *= 0.5f; ++k; }
        return k;
    }

private:
    static float hash (int a, int b) { unsigned h = (unsigned) a * 374761393u + (unsigned) b * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
    static float bump (float x, float c, float wd) { const float d = (x - c) / wd; return fexp (-0.5f * d * d); }
    static float s1 (float turns) { return fsin (2 * kPi * turns); }
    static float mixf (float a, float b, float t) { return a + (b - a) * t; }

    float cs[N / 2], sn[N / 2];
    void fft (float* re, float* im, bool inverse) const
    {
        for (int i = 1, j = 0; i < N; ++i)
        {
            int bit = N >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit;
            if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
        }
        for (int len = 2; len <= N; len <<= 1)
            for (int i = 0, st = N / len; i < N; i += len)
                for (int k = 0; k < len / 2; ++k)
                {
                    const float c = cs[k * st], s = inverse ? sn[k * st] : -sn[k * st];
                    float &ar = re[i + k], &ai = im[i + k], &br = re[i + k + len / 2], &bi = im[i + k + len / 2];
                    const float xr = br * c - bi * s, xi = br * s + bi * c;
                    br = ar - xr; bi = ai - xi; ar += xr; ai += xi;
                }
    }

    // tables described by their waveform. x is the position in the table, p the phase
    static bool wave (int t, float x, float p, float& y)
    {
        switch (t)
        {
            case 4:   // Gun: two stacked FM operators, brighter as you go
                y = s1 (p + (0.05f + 0.42f * x) * s1 (2 * p + (0.1f + 0.5f * x) * s1 (3 * p)) + 0.12f * x * s1 (7 * p)); return true;
            case 9:   // Machine: a sine and saw run through fewer and fewer steps
            {
                const float n = 24 - 20 * x, q = (float) (int) (p * n * 2) / (n * 2);
                const float v = 0.6f * s1 (q) + 0.5f * (2 * wrap01 (q * 3) - 1) * (0.3f + 0.7f * x), l = 9 - 6 * x;
                y = (float) (int) (v * l + (v < 0 ? -0.5f : 0.5f)) / l; return true;
            }
            case 10:  // Hollow: pulse that narrows, with a second one inside
            {
                const float d = 0.5f - 0.44f * x;
                y = (p < d ? 1.0f : -1.0f) - 0.5f * x * (wrap01 (p * 2 + 0.25f) < d ? 1.0f : -1.0f); return true;
            }
            case 11:  // Fold: a sine folded over itself again and again
            {
                const float g = 0.25f + 1.9f * x; y = s1 (g * (s1 (p) + 0.22f * x * s1 (2 * p) + 0.08f * x)); return true;
            }
            case 14:  // Riot: hard-driven FM with a saw inside, from choked to screaming
                y = clampv (2.2f * (s1 (p + (0.08f + 0.40f * x) * s1 (3 * p) + 0.10f * s1 (5 * p + 0.2f)) + 0.55f * (1 - 2 * p) + 0.5f * x * s1 (2 * p + 0.35f * s1 (7 * p))), -1.0f, 1.0f); return true;
            case 15:  // Jaw: one vocal burst per cycle, its pitch climbing with the position
            {
                const float e = (1 - p) * (1 - p * p), k = 2 + 15 * x * x + 3 * x;
                y = clampv (2.6f * (e * s1 (p * k) + 0.45f * e * s1 (p * (k * 2.3f + 3)) + 0.42f * s1 (p)), -1.0f, 1.0f); return true;
            }
            case 16:  // Rip: two saws fighting, clipped flat
                y = clampv (2.8f * ((1 - 2 * p) - 0.9f * (1 - 2 * wrap01 (p * (1.5f + 9 * x))) * (0.35f + 0.65f * x)), -1.0f, 1.0f); return true;
            case 17:  // Brute: a sine beaten into a square, then folded
            {
                const float v = s1 (p) + 0.7f * x * s1 (2 * p + 0.1f) + 0.9f * x * s1 (3 * p + 0.25f * s1 (p)) + 0.5f * x * x * s1 (9 * p);
                const float d = v * (1.4f + 2.2f * x); y = d > 1 ? 1 - 0.45f * (d - 1) : d < -1 ? -1 - 0.45f * (d + 1) : d; return true;
            }
            default: return false;
        }
    }

    // tables described by their harmonics: how loud harmonic h is, and its phase in turns
    static void harmonic (int t, float x, int h, float& a, float& ph)
    {
        const float f = (float) h, lh = flog2 (f); ph = 0; a = 0;
        switch (t)
        {
            case 0:   // Basic: sine, triangle, saw, square
            {
                const float sine = h == 1 ? 1.0f : 0.0f, tri = (h & 1) ? 1.0f / (f * f) : 0.0f, saw = 1 / f, sq = (h & 1) ? 1.27f / f : 0.0f, y = x * 3;
                a = y < 1 ? mixf (sine, tri, y) : (y < 2 ? mixf (tri, saw, y - 1) : mixf (saw, sq, y - 2)); break;
            }
            case 1:   // Growl: two throat resonances sliding in opposite directions
                a = 0.5f / f + (0.85f * bump (lh, 1.0f + 2.6f * x, 0.38f) + 0.7f * bump (lh, 5.2f - 1.4f * x, 0.3f) + 0.35f * bump (lh, 6.3f, 0.35f)) / fpow (f, 0.35f);
                ph = 0.10f * hash (h, 3); break;
            case 2:   // Tear: torn saw, moving gaps and scrambled phase
                a = fpow (f, -0.72f) * (0.12f + fabs_ (s1 (f * (0.031f + 0.055f * x) + 0.12f))) * (h > 260 ? 0.4f : 1.0f);
                ph = 0.5f * hash (h, 9) * (0.3f + 0.7f * x); break;
            case 3:   // Horn: a foghorn opening up
            {
                const float edge = 1.2f + 34 * x * x; a = (1 / f) / (1 + fpow (f / edge, 3)) * ((h & 1) ? 1.0f : 0.55f + 0.45f * x) + 0.22f * bump (lh, 1.6f + 1.8f * x, 0.4f); break;
            }
            case 5:   // Metal: clusters of far apart harmonics
                a = (h == 1 ? 0.6f : 0.0f) + (hash (h, 21) > 0.80f - 0.1f * x ? 1.0f : 0.03f) * bump (lh, 2.6f + 3.2f * x, 1.0f) / fpow (f, 0.2f);
                ph = hash (h, 5); break;
            case 6:   // Vox: sharp vowels, oo oh ah eh ee
            {
                static const float v[5][3] = { {300,870,2240}, {450,800,2540}, {730,1090,2440}, {530,1840,2480}, {270,2290,3010} };
                const float y = x * 4; const int k = clampv ((int) y, 0, 3); const float m = y - (float) k, hz = f * 55;
                static const float g[3] = { 1.0f, 0.75f, 0.5f };
                a = 0.05f / f; for (int j = 0; j < 3; ++j) { const float c = v[k][j] * fpow (v[k + 1][j] / v[k][j], m), w0 = 60 + c * 0.055f; a += g[j] / (1 + (hz - c) * (hz - c) / (w0 * w0)) / fpow (f, 0.15f); }
                break;
            }
            case 7:   // Reed: nasal, odd harmonics first
                a = ((h & 1) ? 1.0f : 0.12f + 0.5f * x) / f + 0.5f * bump (lh, 2.4f + 2.6f * x, 0.32f) / fpow (f, 0.2f); break;
            case 8:   // Razor: a thin bright band climbing over a fundamental
                a = 0.5f / (f * f) + bump (lh, 3.2f + 4.2f * x, 0.45f) / fpow (f, 0.35f); ph = 0.25f * hash (h, 2); break;
            case 12:  // Organ: drawbars pulled out one by one
            {
                static const int bar[9] = { 1, 2, 3, 4, 6, 8, 10, 12, 16 };
                for (int j = 0; j < 9; ++j) if (bar[j] == h) a = clampv (x * 9 - j + 1, 0.0f, 1.0f) / (1 + 0.3f * j);
                a += 0.03f * x / f; break;
            }
            case 13:  // Shard: a different broken spectrum in every frame
            {
                const float y = x * (Frames - 1) + 0.01f; const int k = (int) y;
                const float r = hash (h, 40 + k); a = fpow (f, -0.6f) * r * r * r * (0.4f + hash (h >> 3, 80 + k)); ph = 0.4f * hash (h, 7); break;
            }
            default: a = 1 / f; break;
        }
    }

    Wavetables()
    {
        for (int i = 0; i < N / 2; ++i) { cs[i] = fcos (2 * kPi * i / N); sn[i] = fsin (2 * kPi * i / N); }
        static float re[N], im[N], sr_[N / 2], si_[N / 2];
        for (int t = 0; t < Num; ++t)
            for (int f = 0; f < Frames; ++f)
            {
                const float x = (float) f / (Frames - 1); float y;
                for (int i = 0; i < N / 2; ++i) sr_[i] = si_[i] = 0;
                if (wave (t, x, 0, y))
                {
                    for (int i = 0; i < N; ++i) { wave (t, x, ((float) i + 0.5f) / N, y); re[i] = y; im[i] = 0; }
                    fft (re, im, false);
                    for (int h = 1; h <= 512; ++h) { sr_[h] = re[h] / N; si_[h] = im[h] / N; }
                }
                else
                    for (int h = 1; h <= 512; ++h) { float a, p; harmonic (t, x, h, a, p); if (t == 1 || t == 2 || (t >= 5 && t <= 8) || t == 13) p += 0.5f * (float) (h * h) / 46.0f;   // spread the phases: a full wave, not a spike
  sr_[h] = a * s1 (p) * 0.5f; si_[h] = -a * fcos (2 * kPi * p) * 0.5f; }
                float gain = 1;
                for (int k = 0; k < Mips; ++k)
                {
                    const int top = 512 >> k;
                    for (int i = 0; i < N; ++i) re[i] = im[i] = 0;
                    for (int h = 1; h <= top; ++h)
                    {
                        const float roll = h * 8 > top * 7 && top > 8 ? 0.5f + 0.5f * fcos (kPi * (h - top * 0.875f) / (top * 0.125f)) : 1.0f;   // no hard edge at the top
                        re[h] = sr_[h] * roll; im[h] = si_[h] * roll; re[N - h] = re[h]; im[N - h] = -im[h];
                    }
                    fft (re, im, true);
                    if (k == 0)      // every frame equally loud, none past full scale
                    {
                        float pk = 0, e = 0; for (int i = 0; i < N; ++i) { pk = maxf (pk, fabs_ (re[i])); e += re[i] * re[i]; }
                        gain = minf (0.62f / fsqrt (e / N + 1e-12f), 1.0f / maxf (pk, 1e-6f));
                    }
                    short* o = w[t][k][f];
                    for (int i = 0; i < N; ++i) { const float v = clampv (re[i] * gain, -1.02f, 1.02f) * 32000.0f; o[i] = (short) (v + (v < 0 ? -0.5f : 0.5f)); }
                    o[N] = o[0];
                }
            }
    }
};
} // namespace gun
