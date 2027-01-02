// Crate Score - the sounds: every instrument Crate's Score plays, made the same way, plus the room they share
#pragma once
#include <JuceHeader.h>
#include "Sounds.h"
#include <array>
#include <vector>
#include <cmath>
#include <atomic>
#include <memory>

namespace cs
{
enum Ins { Piano, Ep, Pluck, Saw, Pad, Bell, Bass, Sub, B808, Str, Strs, Pizz, Brass, Horn, Choir, Flute, Harp, Timp, Taiko, Cym, Oboe, Clar, Bsn, Organ, Kit, kNumIns,
           FxImpact = 40, FxRiser, FxSnare, FxSwell, FxSweep };
struct InsInfo { const char* id; const char* name; int family; };
enum Family { Strings, Winds, BrassF, ChoirF, PercF, Keys, Synths };
inline const InsInfo& insInfo (int i)
{
    static const InsInfo t[] = { { "piano", "Piano", Keys }, { "ep", "Electric piano", Keys }, { "pluck", "Pluck synth", Synths }, { "saw", "Saw lead", Synths }, { "pad", "Pad", Synths }, { "bell", "Bells", Winds },
        { "bass", "Synth bass", Synths }, { "sub", "Sub bass", Synths }, { "808", "808 bass", Synths }, { "str", "Strings", Strings }, { "strs", "Short strings", Strings }, { "pizz", "Pizzicato", Strings },
        { "brass", "Brass", BrassF }, { "horn", "Horns", BrassF }, { "choir", "Choir", ChoirF }, { "flute", "Flute", Winds }, { "harp", "Harp", Winds }, { "timp", "Timpani", PercF }, { "taiko", "Taiko & drums", PercF },
        { "cym", "Cymbals", PercF }, { "oboe", "Oboe", Winds }, { "clar", "Clarinet", Winds }, { "bsn", "Bassoon", Winds }, { "organ", "Pipe organ", Keys }, { "kit", "808 kit", PercF } };
    return t[juce::jlimit (0, (int) kNumIns - 1, i & 255)];
}
inline int insFrom (const juce::String& s, int fallback = Str) { return sounds().number (s, fallback); }
inline juce::String insId (int i) { return i >= FxImpact && i < 256 ? juce::String() : sounds().patch (i).id; }
inline bool insPerc (int i) { return (i & 255) == Taiko || (i & 255) == Cym || (i & 255) == Kit; }
inline int kitNote (int digit) { static const int n[] = { 36, 38, 42, 46, 39, 37, 45, 56, 49, 70 }; return n[juce::jlimit (0, 9, digit)]; }
inline int kitDrum (int n) { switch (n) { case 35: case 36: return 0; case 38: case 40: return 1; case 39: return 2; case 42: case 44: return 3; case 46: return 4; case 37: return 5; case 56: return 7; case 49: case 51: case 57: return 8; case 69: case 70: case 82: return 9; default: return n < 36 ? 0 : 6; } }
inline juce::Colour familyColour (int f) { static const juce::uint32 c[] = { 0xffffb86b, 0xff9be4c9, 0xffffd95e, 0xffd7b8ff, 0xffff7d6e, 0xff8fc7ff, 0xff6fe0ff }; return juce::Colour (c[f % 7]); }

// the browser's filters: Q is in decibels for low and high pass, plain for the others
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void norm (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0); }
    static double w (double f, double sr) { return juce::MathConstants<double>::twoPi * juce::jlimit (5.0, sr * 0.49, f) / sr; }
    void low (double f, double q, double sr)  { const double o = w (f, sr), c = std::cos (o), a = std::sin (o) / (2.0 * std::pow (10.0, q / 20.0)); norm ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a); }
    void high (double f, double q, double sr) { const double o = w (f, sr), c = std::cos (o), a = std::sin (o) / (2.0 * std::pow (10.0, q / 20.0)); norm ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a); }
    void band (double f, double q, double sr) { const double o = w (f, sr), c = std::cos (o), a = std::sin (o) / (2.0 * q); norm (a, 0, -a, 1 + a, -2 * c, 1 - a); }
    void shelf (double f, double db, double sr) { const double o = w (f, sr), c = std::cos (o), A = std::pow (10.0, db / 40.0), a = std::sin (o) / 2 * std::sqrt (2.0), s = 2 * std::sqrt (A) * a; norm (A * ((A + 1) + (A - 1) * c + s), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - s), (A + 1) - (A - 1) * c + s, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - s); }
    void peak (double f, double q, double db, double sr) { const double o = w (f, sr), c = std::cos (o), a = std::sin (o) / (2.0 * q), A = std::pow (10.0, db / 40.0); norm (1 + a * A, -2 * c, 1 - a * A, 1 + a / A, -2 * c, 1 - a / A); }
    float run (float x) noexcept { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void clear() { z1 = z2 = 0; }
};

inline double decayEnv (double t, double pk, double d, double a) { if (t < 0) return 0; if (t < a) return 1e-4 * std::pow (pk / 1e-4, t / a); if (t < a + d) return pk * std::pow (1e-4 / pk, (t - a) / d); return 0; }
inline double holdEnv (double t, double d, double pk, double a, double r) { const double e = std::max (d, a + 0.002); if (t < 0) return 0; if (t < a) return pk * t / a; if (t < e) return pk; if (t < e + r) return pk * (1 - (t - e) / r); return 0; }
inline double glide (double t, double f0, double f1, double T) { return t <= 0 ? f0 : t >= T ? f1 : f0 * std::pow (f1 / f0, t / T); }
inline double line (double t, double t0, double t1, double v) { return t <= t0 ? 0 : t >= t1 ? v : v * (t - t0) / (t1 - t0); }
inline double cents (double c) { return std::pow (2.0, c / 1200.0); }

struct Voice
{
    static constexpr int K = 16;
    bool on = false; int ins = 0, ch = 0, wait = 0; float vel = 1, lev = 1, panL = 0.7f, panR = 0.7f; double t = 0, d = 0, f = 440, end = 1, sr = 44100, bpm = 120, stop = -1;
    double ph[8] {}; Biquad q[3]; juce::uint32 rs = 1; float r1 = 0, r2 = 0; bool live = false; float bars = 1; int tag = 0;
    // pre-worked numbers for the piano's partials
    float pg[8] {}, pd[8] {}; int np = 0;
    // the recordings and the new synths
    double fadeLen = 0.25; int mode = 0; const Patch* pt = nullptr; const Zone* zn = nullptr; const std::vector<juce::int16>* pcm = nullptr; double pos = 0, rate = 1, A = 0.0025, eOff = 0, tau = 0.05, dt = 0.1; float lv = 0.1f, pl = 1, pr = 1, sus = 1; bool looped = false, ringing = false, shelfOn = false, bodyOn = false; Biquad s2[2][3]; int un = 1; double up[7] {}, ur[7] {}; float ul[7] {}, uR[7] {}; double top = 1000, F0 = 1000; bool low = false, swell = false;

    void common (const Patch& p, double seconds, float velocity, int waitSamples, double srate, double tempo, juce::uint32 seed) { *this = Voice(); on = true; pt = &p; ins = p.base; wait = waitSamples; sr = srate; bpm = tempo; vel = juce::jlimit (0.0f, 1.0f, velocity); lev = 0.3f + 0.7f * vel; d = std::max (0.03, seconds); rs = seed | 1u; for (int i = 0; i < 6; ++i) noise(); }
    static float shape (float x, float r) { const float g = 1 + r * r * 22; return std::tanh (juce::jlimit (-1.0f, 1.0f, x * (1 + r * 0.8f)) * g) / std::tanh (g) * (1 - 0.35f * r); }
    // a recording. note is what is wanted; the second of a doubled pair comes a little later and to one side
    bool startSample (const Patch& p, const Sounds::Use& u, Zone& z, double seconds, float velocity, int waitSamples, double srate, double tempo, juce::uint32 seed)
    {
        const auto* data = z.data.load(); if (data == nullptr || z.frames < 8) return false; common (p, seconds, velocity, waitSamples, srate, tempo, seed); const auto& I = sounds().defs[(size_t) p.base]; const auto& V = p.v; mode = 1; zn = &z; pcm = data;
        const bool dub = u.dbl >= 0, drums = u.s->name == "taiko" || u.s->name == "hands", metal = u.s->name == "cym" || u.s->name == "susp" || u.s->name == "gong" || u.s->name == "tri"; const float want = dub ? u.dbl + V[pEn] * 0.13f : u.note - (V[pEn] > 0.02f ? V[pEn] * 0.07f : 0);
        swell = u.secs > 0; rate = (swell ? z.p / u.secs : std::pow (2.0, (drums ? juce::jlimit (-5.0f, 5.0f, want - z.p) : metal ? juce::jlimit (-7.0f, 7.0f, (want - 60) * 0.5f) : want - z.p) / 12.0)) * 44100.0 / sr; looped = z.le > z.ls;
        lv = I.vol * u.g / juce::jmax (0.03f, z.rms); const double fc = 20000 * std::pow (2.0, V[pBr] < 0 ? V[pBr] * 6.2 : 0) * (I.ring ? 1.0 : 0.4 + 0.6 * vel), lf = std::min (20000.0, std::max (fc, want > 20 ? 440 * std::pow (2.0, (want - 69) / 12.0) * 1.4 : 200.0)); shelfOn = V[pBr] > 0.01f; bodyOn = std::abs (V[pBo]) > 0.01f;
        for (auto& c : s2) { c[0].low (lf, 0, sr); if (shelfOn) c[1].shelf (2600, V[pBr] * 13, sr); if (bodyOn) c[2].peak (240, 0.6, V[pBo] * 10, sr); }
        const double at = V[pAt] * V[pAt] * 1.6, len = z.frames / 44100.0 / (rate * sr / 44100.0); A = std::max (0.0025, at); eOff = std::max (d, std::min (A, d + 0.4)); ringing = I.ring;
        if (swell) end = len; else if (ringing) { end = len; if (V[pRl] < 0.85f) { eOff = A + V[pRl] * V[pRl] * 1.6; tau = 0.03 + V[pRl] * 0.35; end = std::min (end, eOff + tau * 7); } else eOff = 1e9; } else { tau = 0.018 + V[pRl] * V[pRl] * 0.95; end = eOff + tau * 7; if (! looped) end = std::min (end, len); }
        if (looped && d < 0.24 && at <= 0) pos = 0.05 * 44100; if (dub) wait += (int) ((0.012 + 0.02 * rnd()) * sr); if (dub || V[pEn] > 0.02f) { const float pan = dub ? 0.55f : -0.35f, x = pan * juce::MathConstants<float>::halfPi; pl = pan <= 0 ? 1.0f : std::cos (x); pr = pan >= 0 ? 1.0f : std::cos (x); } return true;
    }
    void startSynth (const Patch& p, float note, double seconds, float velocity, int waitSamples, double srate, double tempo, juce::uint32 seed)
    {
        common (p, seconds, velocity, waitSamples, srate, tempo, seed); const auto& V = p.v; mode = 2; f = 440.0 * std::pow (2.0, (note - 69) / 12.0); low = ins == Bass || ins == Sub || ins == B808; un = V[pUn] < 0.03f ? 1 : V[pUn] < 0.35f ? 2 : V[pUn] < 0.7f ? 5 : 7; A = 0.002 + V[pAt] * V[pAt] * 1.6; tau = 0.012 + V[pRl] * V[pRl] * 0.9; dt = 0.02 + V[pDc] * V[pDc] * 1.5; eOff = std::max (d, std::min (A, d + 0.5)); sus = V[pSu]; end = eOff + tau * 7; if (sus < 0.02f) end = std::min (end, A + dt * 7); lv = sounds().defs[(size_t) p.base].vol;
        for (int i = 0; i < un; ++i) { const float k = un > 1 ? (float) i / (float) (un - 1) * 2 - 1 : 0; up[i] = un == 1 ? 0 : rnd(); ur[i] = cents (k * V[pUn] * (un == 2 ? 9 : 26)); const float g = 0.62f / std::sqrt ((float) un) * (un == 2 ? (i ? 0.5f : 1.25f) : i == un / 2 && un > 2 ? 1.3f : 1.0f); float a = 1, b = 1; if (un > 1 && ! (low && f < 90)) { panOf ((i % 2 ? 1.0f : -1.0f) * std::abs (k) * 0.75f, a, b); } ul[i] = g * a; uR[i] = g * b; }
        top = std::min (19000.0, 60 * std::pow (2.0, V[pCt] * 8.3) * std::pow (f / 220, 0.35) * (0.72 + 0.5 * vel)); F0 = juce::jlimit (30.0, 19500.0, top * std::pow (2.0, V[pEv] * 4.6)); ph[1] = rnd();
    }
    /* the 808 kit: made from nothing, sample by sample, the same way in Crate */
    int kT = 0, kn = 0, kN = 0; double kTau = 0.1, kTune = 1, kDr = 1, kP = 0, kf0 = 65;
    void startKit (int note, float br, float bo, float rl, float dr, double seconds, float velocity, int waitSamples, double srate)
    {
        *this = Voice(); on = true; ins = Kit; mode = 3; wait = waitSamples; sr = srate; vel = juce::jlimit (0.0f, 1.0f, velocity); lev = 0.3f + 0.7f * vel; d = seconds; note = juce::jlimit (0, 127, note); kT = kitDrum (note); kTune = std::pow (2.0, bo * 0.35); const double bri = std::pow (2.0, br * 0.9), len = 0.35 + 1.3 * rl; kDr = 1 + dr * dr * 7;
        static const double T[] = { 0.2, 0.1, 0.075, 0.028, 0.17, 0.012, 0.22, 0.12, 0.7, 0.035 }; kTau = T[kT] * (kT == 5 ? 1 : len); kN = (int) std::min (std::round (sr * 3), std::round ((kTau * 7 + 0.04) * sr)); end = kN / sr; rs = ((juce::uint32) note * 2654435761u) | 1u; kf0 = 440 * std::pow (2.0, (note - 69) / 12.0); static const double p0[] = { 0, 0.13, 0.37, 0.51, 0.72, 0.9 }; for (int i = 0; i < 6; ++i) ph[i] = p0[i]; auto& f1 = q[0];
        switch (kT) { case 0: f1.high (2500 * bri, 1, sr); break; case 1: f1.high (1400 * bri, 1, sr); break; case 2: f1.band (1350 * bri, 0.9, sr); break; case 3: case 4: f1.high (7800 * bri, 1, sr); break; case 7: f1.band (2640 * bri, 1.2, sr); break; case 8: f1.high (4800 * bri, 1, sr); break; case 9: f1.band (6800 * bri, 1.2, sr); break; default: break; }
    }
    double metal() noexcept { static const double F[] = { 411, 609, 739, 1045, 1080, 1600 }; int s = 0; for (int i = 0; i < 6; ++i) { ph[i] += F[i] * kTune / sr; ph[i] -= std::floor (ph[i]); s += ph[i] < 0.5 ? 1 : -1; } return s / 6.0; }
    void kit (float* o, int m)
    {
        static const double G[] = { 1, 1.1, 1.35, 0.8, 0.72, 0.95, 0.9, 0.5, 0.5, 0.75 }; const double tw = juce::MathConstants<double>::twoPi; auto E = [] (double x) { return std::exp (x); }; auto Sn = [tw] (double x) { return std::sin (tw * x); }; auto& f1 = q[0]; const double top = std::tanh (kDr);
        for (int k = 0; k < m; ++k, ++kn)
        {
            if (kn >= kN) { o[k] = 0; continue; } const double x = kn / sr, body = E (-x / kTau); double s = 0;
            switch (kT)
            {
                case 0: kP += 48 * kTune * (1 + 3.2 * E (-x / 0.022)) / sr; s = Sn (kP) * body + f1.run (noise()) * E (-x / 0.004) * 0.35; break;
                case 1: s = 0.55 * Sn (185 * kTune * x) * E (-x / 0.06) + 0.3 * Sn (330 * kTune * x) * E (-x / 0.035) + f1.run (noise()) * body * 0.7; break;
                case 2: { const double e = x < 0.009 ? E (-x / 0.004) : x < 0.019 ? E (-(x - 0.009) / 0.004) : x < 0.028 ? E (-(x - 0.019) / 0.004) : E (-(x - 0.028) / kTau); s = f1.run (noise()) * e * 1.6; break; }
                case 3: case 4: { const double a = metal() * 0.8; s = f1.run ((float) (a + noise() * 0.35)) * body * 1.6; break; }
                case 5: s = (0.6 * Sn (1720 * kTune * x) + 0.5 * Sn (455 * kTune * x)) * body; break;
                case 6: kP += kf0 * kTune * (1 + 0.6 * E (-x / 0.03)) / sr; s = Sn (kP) * body; break;
                case 7: ph[0] += 562 * kTune / sr; ph[0] -= std::floor (ph[0]); ph[1] += 845 * kTune / sr; ph[1] -= std::floor (ph[1]); s = f1.run ((ph[0] < 0.5 ? 0.5f : -0.5f) + (ph[1] < 0.5 ? 0.5f : -0.5f)) * (0.6 * E (-x / 0.02) + 0.5 * body); break;
                case 8: { const double a = metal() * 0.5; s = f1.run ((float) (a + noise())) * body; break; }
                default: s = f1.run (noise()) * std::min (1.0, x / 0.012) * body * 1.8; break;
            }
            o[k] = (float) (std::tanh (s * kDr) / top * G[kT] * 0.55 * std::min (1.0, x / 0.0004) * std::min (1.0, (kN - kn) / 200.0));
        }
    }
    static void panOf (float p, float& l, float& r) { const float a = (p + 1) * juce::MathConstants<float>::pi * 0.25f; l = std::cos (a) * 1.0f; r = std::sin (a) * 1.0f; }
    double relEnv (double x) const { return x < eOff ? 1 : std::exp (-(x - eOff) / tau); }
    void sample (float* o, float* o2, int m)
    {
        const double h = m / sr, e = t + h, inv = 1.0 / m; const auto& V = pt->v; auto amp = [&] (double x) { double a = x < A ? x / A : 1; if (! swell) a *= relEnv (x); if (V[pTr] > 0.01f) a *= 1 - V[pTr] * 0.45 + V[pTr] * 0.45 * std::sin (juce::MathConstants<double>::twoPi * (0.4 + V[pVr] * V[pVr] * 13) * x); return a * lv; };
        double rt = rate * bend; if (V[pVb] > 0.01f) rt *= cents (V[pVb] * 48 * std::min (1.0, t / 0.35) * std::sin (juce::MathConstants<double>::twoPi * (0.4 + V[pVr] * V[pVr] * 13) * t)); const double le = zn->le * 44100, ls = zn->ls * 44100; const auto* x = pcm->data(); const int n = zn->frames; const double a0 = amp (t), a1 = amp (e); const float dr = V[pDr], sc = 1.0f / 32768.0f;
        for (int k = 0; k < m; ++k)
        {
            if (looped) { while (pos >= le) pos -= le - ls; } else if (pos >= n - 1) { o[k] = o2[k] = 0; continue; } const int i = (int) pos; const float q = (float) (pos - i); const int i0 = juce::jmax (0, i - 1), i2 = juce::jmin (n + 2, i + 1), i3 = juce::jmin (n + 3, i + 2); float y[2];
            for (int c = 0; c < 2; ++c) { const float p0 = x[i0 * 2 + c], p1 = x[i * 2 + c], p2 = x[i2 * 2 + c], p3 = x[i3 * 2 + c], c1 = 0.5f * (p2 - p0), c2 = p0 - 2.5f * p1 + 2 * p2 - 0.5f * p3, c3 = 0.5f * (p3 - p0) + 1.5f * (p1 - p2); float v = (((c3 * q + c2) * q + c1) * q + p1) * sc; v = s2[c][0].run (v); if (shelfOn) v = s2[c][1].run (v); if (bodyOn) v = s2[c][2].run (v); if (dr > 0.02f) v = shape (v, dr); y[c] = v; }
            const float g = (float) (a0 + (a1 - a0) * k * inv); o[k] = y[0] * g * pl; o2[k] = y[1] * g * pr; pos += rt;
        }
    }
    void synth (float* o, float* o2, int m)
    {
        const double h = m / sr, e = t + h, inv = 1.0 / m; const auto& V = pt->v; auto amp = [&] (double x) { double a = x < A ? x / A : sus + (1 - sus) * std::exp (-(x - A) / dt); return a * relEnv (x) * lv; }; double fr = f * bend; if (V[pGl] > 0.01f) fr = fr + fr * (std::pow (2.0, V[pGl] * 1.6) - 1) * std::exp (-std::max (0.0, t - 0.002) / (0.016 + V[pGl] * 0.022)); if (V[pVb] > 0.01f) fr *= cents (V[pVb] * 45 * std::min (1.0, t / 0.4) * std::sin (juce::MathConstants<double>::twoPi * 5.4 * t));
        const float* w = pt->wave.pick (fr * 1.02, sr); for (int k = 0; k < m; ++k) o[k] = o2[k] = 0; for (int u = 0; u < un; ++u) { const double dp = fr * ur[u] / sr * Wave::N; double p = up[u] * Wave::N; for (int k = 0; k < m; ++k) { const int i = (int) p; const float q = (float) (p - i), v = w[i] + (w[i + 1] - w[i]) * q; o[k] += v * ul[u]; o2[k] += v * uR[u]; p += dp; while (p >= Wave::N) p -= Wave::N; } up[u] = p / Wave::N; }
        const double fc = std::abs (V[pEv]) > 0.01f ? top + (F0 - top) * std::exp (-t / (0.012 + V[pDe] * V[pDe] * 1.1)) : top, Q = V[pRs] * V[pRs] * 26; for (auto& c : s2) { c[0].low (fc, Q, sr); c[1].low (fc, -3, sr); } const float dr = V[pDr], nz = V[pNz], sb = V[pSb] * 0.8f; const double a0 = amp (t), a1 = amp (e), nl = low ? nz * 2 * std::exp (-std::max (0.0, t - 0.003) / 0.012) : nz * 0.35; if (t == 0) q[0].band (std::min (9000.0, f * 5 + 900), 0.5, sr);
        for (int k = 0; k < m; ++k) { float l = s2[0][1].run (s2[0][0].run (o[k])), r = s2[1][1].run (s2[1][0].run (o2[k])); if (sb > 0.008f) { const float s = sb * sine (0, low ? fr : fr / 2); l += s; r += s; } if (nz > 0.01f) { const float s = (float) nl * q[0].run (noise()); l += s; r += s; } if (dr > 0.02f) { l = shape (l, dr); r = shape (r, dr); } const float g = (float) (a0 + (a1 - a0) * k * inv); o[k] = l * g; o2[k] = r * g; }
    }

    float noise() noexcept { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (float) (juce::int32) rs * 4.6566e-10f; }
    float rnd() noexcept { return noise() * 0.5f + 0.5f; }
    static double blep (double p, double dt) { if (p < dt) { p /= dt; return p + p - p * p - 1; } if (p > 1 - dt) { p = (p - 1) / dt; return p * p + p + p + 1; } return 0; }
    float saw (int i, double fr) noexcept { const double dt = std::min (0.45, fr / sr); double p = ph[i] + 0.5; if (p >= 1) p -= 1; const double v = 2 * p - 1 - blep (p, dt); ph[i] += dt; if (ph[i] >= 1) ph[i] -= 1; return (float) v; }
    float square (int i, double fr) noexcept { const double dt = std::min (0.45, fr / sr), p = ph[i]; double p2 = p + 0.5; if (p2 >= 1) p2 -= 1; const double v = (p < 0.5 ? 1 : -1) + blep (p, dt) - blep (p2, dt); ph[i] += dt; if (ph[i] >= 1) ph[i] -= 1; return (float) v; }
    float tri (int i, double fr) noexcept { double p = ph[i] + 0.25; if (p >= 1) p -= 1; const double v = 1 - 4 * std::abs (p - 0.5); ph[i] += fr / sr; if (ph[i] >= 1) ph[i] -= 1; return (float) v; }
    float sine (int i, double fr) noexcept { const double v = std::sin (ph[i] * juce::MathConstants<double>::twoPi); ph[i] += fr / sr; if (ph[i] >= 1) ph[i] -= 1; else if (ph[i] < 0) ph[i] += 1; return (float) v; }

    void start (int instrument, int note, double seconds, float velocity, int waitSamples, double rate, double tempo, juce::uint32 seed)
    {
        if (instrument == Kit) { startKit (note, 0, 0, 0.5f, 0.15f, seconds, velocity, waitSamples, rate); return; }
        *this = Voice(); on = true; ins = instrument; wait = waitSamples; sr = rate; bpm = tempo; vel = juce::jlimit (0.0f, 1.0f, velocity); lev = 0.3f + 0.7f * vel; d = std::max (0.03, seconds);
        f = 440.0 * std::pow (2.0, (note - 69) / 12.0); rs = seed | 1u; for (int i = 0; i < 6; ++i) noise();
        r1 = rnd(); r2 = rnd();
        switch (ins)
        {
            case Piano: { const double T = tPiano(), br = 0.5 + vel * 0.8; end = d + 0.7; for (int k = 1; k <= 8; ++k) { const double fk = k * f * std::sqrt (1 + 0.0004 * k * k); if (fk > 10000 || fk > sr * 0.45) break; pg[k - 1] = (float) std::pow ((double) k, -(1.6 - br * 0.6)); pd[k - 1] = (float) (T / (1 + k * 0.9) / 2); np = k; } q[0].band (std::min (8000.0, f * 6), 1, sr); break; }
            case Ep: end = std::max (d, 0.3) + 0.65; break;
            case Pluck: end = 0.5; break;
            case Saw: end = d + 0.2; break;
            case Pad: end = std::max (d, 0.502) + 0.92; q[0].low (1100, 0.7, sr); break;
            case Bell: end = std::max (d, 0.3) + 1.55; break;
            case Bass: end = d + 0.1; break;
            case Sub: end = d + 0.08; break;
            case B808: end = std::max (d, 0.3) + 0.37; break;
            case Str: end = std::max (d, 0.09 + 0.16 * (1 - vel) + 0.02) + 0.42; q[0].low (900 + vel * 4200, 0.5, sr); break;
            case Strs: end = 0.45; q[1].band (std::min (6000.0, f * 6), 1.5, sr); break;
            case Pizz: end = 0.2 + std::min (0.3, 60 / f) + 0.03; break;
            case Brass: end = std::max (d, 0.08) + 0.2; break;
            case Horn: end = std::max (d, 0.12) + 0.35; q[0].low (f * 2 + vel * 1300, 0.7, sr); break;
            case Choir: { end = std::max (d, 0.4) + 0.75; static const double a[] = { 800, 1150, 2900 }, o[] = { 450, 800, 2830 }; for (int i = 0; i < 3; ++i) q[i].band (f > 420 ? a[i] : o[i], 6, sr); break; }
            case Flute: end = std::max (d, 0.07) + 0.2; q[0].band (f * 2, 3, sr); break;
            case Harp: end = std::min (2.4, 0.7 + 180 / f) + 0.05; break;
            case Timp: end = 1.0; q[0].low (900, 1, sr); break;
            case Taiko: { f = juce::jlimit (48.0, 220.0, f); end = 0.32 + 26 / f + 0.05; q[0].band (f * 6, 0.7, sr); q[1].high (2500, 1, sr); break; }
            case Cym: end = d > 1 ? d + 0.95 : 1.95; q[0].high (3800, 1, sr); q[1].peak (7000, 1, 0, sr); break;
            case Oboe: case Clar: case Bsn: { end = std::max (d, 0.07) + 0.2; const double lp = ins == Oboe ? 6 : ins == Clar ? 4 : 5; q[0].low (std::min (9000.0, f * lp * (0.6 + vel * 0.7)), 0.8, sr); q[1].peak (ins == Oboe ? 1150 : ins == Clar ? 700 : 480, ins == Oboe ? 1.6 : ins == Clar ? 0.9 : 1.4, 8, sr); break; }
            case Organ: end = std::max (d, 0.08) + 0.25; break;
            default: end = seconds; break;   // transitions last as many bars as they were given
        }
    }
    double tPiano() const { return std::max (0.6, 4.5 - std::log2 (f / 55) * 0.6); }
    double gPiano (double x) const { const double T = tPiano() / 3, D = std::max (d, 0.01); if (x < 0.004) return 0.22 * x / 0.004; const double a = 0.22 * std::exp (-std::max (0.0, std::min (x, D) - 0.005) / T); return x > D ? a * std::exp (-(x - D) / 0.09) : a; }
    double bend = 1;
    void letGo()
    {
        if (! on || stop >= 0 || mode == 3 || (mode == 1 && ringing)) return; if (wait > 0) d = 0.03; else if (mode == 1 && swell) { release (0.6); return; } else d = std::max (0.03, t);
        if (mode == 0) { if (ins != Pluck && ins != Pizz && ins != Harp && ins != Timp && ins != Taiko && ins != Strs && ins != Cym) release (ins == Pad || ins == Choir ? 0.8 : 0.22); return; }
        eOff = std::max (d, std::min (A, d + (mode == 1 ? 0.4 : 0.5))); double x = eOff + tau * 7; if (mode == 2) { if (pt->v[pSu] < 0.02f) x = std::min (x, A + dt * 7); } else if (! looped) x = std::min (x, zn->frames / 44100.0 / (rate * sr / 44100.0)); end = x;
    }
    void release (double secs) { if (on && stop < 0) { if (wait > 0) on = false; else { stop = t + secs; fadeLen = secs; } } }

    // adds n samples to l and r; the two gains ramp from g0 to g1 (the part's level, which Dynamics moves)
    void render (float* l, float* r, int n, float g0, float g1)
    {
        int i = 0;
        if (wait > 0) { const int w = std::min (wait, n); wait -= w; i = w; }
        const float dg = (g1 - g0) / (float) std::max (1, n);
        float buf[K], bufR[K];
        while (i < n && on)
        {
            const int m = std::min (K, n - i); bool st = mode > 0 && mode != 3;
            if (mode == 1) sample (buf, bufR, m); else if (mode == 2) synth (buf, bufR, m); else if (mode == 3) kit (buf, m); else chunk (buf, bufR, m, st);
            float fd = 1.0f, fdn = 1.0f;
            if (stop >= 0) { fd = (float) std::max (0.0, (stop - t) / fadeLen); fdn = (float) std::max (0.0, (stop - t - m / sr) / fadeLen); if (fdn <= 0) on = false; fd = std::min (1.0f, fd); fdn = std::min (1.0f, fdn); }
            for (int k = 0; k < m; ++k)
            {
                const float g = (g0 + dg * (float) (i + k)) * lev * (fd + (fdn - fd) * (float) k / (float) m), a = buf[k] * g, b = st ? bufR[k] * g : a;
                l[i + k] += a * panL; r[i + k] += b * panR;
            }
            i += m; t += m / sr;
            if (t >= end) on = false;
        }
    }

    void chunk (float* o, float* o2, int m, bool& stereo)
    {
        const double h = m / sr, e = t + h, inv = 1.0 / m;
        auto env = [&] (auto fn, auto body) { const double a = fn (t), b = fn (e); for (int k = 0; k < m; ++k) o[k] = (float) ((a + (b - a) * k * inv) * body (k)); };
        auto add = [&] (auto fn, auto body) { const double a = fn (t), b = fn (e); for (int k = 0; k < m; ++k) o[k] += (float) ((a + (b - a) * k * inv) * body (k)); };
        switch (ins)
        {
            case Piano:
            {
                for (int k = 0; k < m; ++k) o[k] = 0;
                for (int p = 0; p < np; ++p)
                {
                    const int kk = p + 1; const double fk = kk * f * std::sqrt (1 + 0.0004 * kk * kk);
                    const double a = pg[p] * std::exp (-std::max (0.0, t - 0.001) / pd[p]); if (a < 1e-5) { ph[p] += fk * h; ph[p] -= std::floor (ph[p]); continue; }
                    const double b = pg[p] * std::exp (-std::max (0.0, e - 0.001) / pd[p]);
                    for (int k = 0; k < m; ++k) o[k] += (float) (a + (b - a) * k * inv) * sine (p, fk);
                }
                const double a = gPiano (t), b = gPiano (e); for (int k = 0; k < m; ++k) o[k] *= (float) (a + (b - a) * k * inv);
                if (t < 0.06) add ([&] (double x) { return decayEnv (x, 0.04 * vel + 0.005, 0.03, 0.002); }, [&] (int) { return q[0].run (noise()); });
                break;
            }
            case Ep: case Bell:
            {
                const bool bl = ins == Bell; const double mg = bl ? glide (t, f * 2.5, f * 0.05, 0.6) : glide (t, f * 1.8, f * 0.08, 0.9), L = std::max (d, 0.3) + (bl ? 1.5 : 0.6), mf = bl ? f * 3.5 : f;
                env ([&] (double x) { return decayEnv (x, bl ? 0.12 : 0.2, L, bl ? 0.003 : 0.004); }, [&] (int) { const double mo = sine (1, mf); return sine (0, f + mo * mg); });
                break;
            }
            case Pluck: q[0].low (glide (t, 4000, 260, 0.28), 3, sr); env ([&] (double x) { return decayEnv (x, 0.2, 0.45, 0.002); }, [&] (int) { return q[0].run (saw (0, f) + square (1, f * 1.005)); }); break;
            case Saw: q[0].low (glide (t, 3500, 1050, std::max (d, 0.05)), 2, sr); env ([&] (double x) { return holdEnv (x, d, 0.18, 0.005, 0.12); }, [&] (int) { return q[0].run (saw (0, f * 0.99539) + saw (1, f * 1.00463)); }); break;
            case Pad: env ([&] (double x) { return holdEnv (x, d, 0.09, 0.5, 0.9); }, [&] (int) { return q[0].run (saw (0, f * 0.991946) + saw (1, f) + saw (2, f * 1.00812)); }); break;
            case Bass: q[0].low (glide (t, 1400, 400, 0.15), 2, sr); env ([&] (double x) { return holdEnv (x, d, 0.22, 0.005, 0.06); }, [&] (int) { return q[0].run (saw (0, f)) + sine (1, f); }); break;
            case Sub: env ([&] (double x) { return holdEnv (x, d, 0.4, 0.006, 0.04); }, [&] (int) { return sine (0, f); }); break;
            case B808: { const double fr = glide (t, f * 2.2, f, 0.05), L = std::max (d, 0.3) + 0.35; env ([&] (double x) { return decayEnv (x, 0.55, L - 0.004, 0.004); }, [&] (int) { return std::tanh (2.5f * sine (0, fr)); }); break; }
            case Str:
            {
                const double a = 0.09 + 0.16 * (1 - vel), vib = 11 * std::sin (juce::MathConstants<double>::twoPi * (5.1 + r1 * 0.6) * t) * line (t, 0, 0.5, 1), f0 = f * cents (-11 + vib + (r1 - 0.5) * 4), f1 = f * cents (vib + (r2 - 0.5) * 4), f2 = f * cents (9 + vib + (r1 + r2 - 1) * 2);
                env ([&] (double x) { return holdEnv (x, std::max (d, a + 0.02), 0.075, a, 0.38); }, [&] (int) { return q[0].run (saw (0, f0) + saw (1, f1) + saw (2, f2)); });
                break;
            }
            case Strs:
            {
                const double L = 0.13 + std::min (0.16, 40 / f); q[0].low (glide (t, 1500 + vel * 5200, 700, L), 1, sr);
                env ([&] (double x) { return decayEnv (x, 0.24, L, 0.006); }, [&] (int) { return q[0].run (saw (0, f * 0.994815) + saw (1, f * 1.004632)); });
                if (t < 0.05) add ([&] (double x) { return decayEnv (x, 0.05, 0.03, 0.002); }, [&] (int) { return q[1].run (noise()); });
                break;
            }
            case Pizz: { const double L = 0.2 + std::min (0.3, 60 / f); q[0].low (glide (t, 3200, 500, 0.09), 1, sr); env ([&] (double x) { return decayEnv (x, 0.32, L, 0.002); }, [&] (int) { return q[0].run (tri (0, f) + 0.25f * saw (1, f)); }); break; }
            case Brass:
            {
                const double pk = std::min (9000.0, f * 2 + vel * vel * 5200), lo = f * 1.2, hi = std::max (f * 1.5, pk * 0.55), fr = t < 0.055 ? lo + (pk - lo) * t / 0.055 : glide (t - 0.055, pk, hi, 0.245), b = -35 + line (t, 0, 0.05, 35);
                q[0].low (fr, 1.4, sr);
                env ([&] (double x) { return holdEnv (x, std::max (d, 0.08), 0.13, 0.028, 0.14); }, [&] (int) { return q[0].run (saw (0, f * cents (-7 + b)) + saw (1, f * cents (6 + b))); });
                break;
            }
            case Horn: env ([&] (double x) { return holdEnv (x, std::max (d, 0.12), 0.15, 0.075, 0.28); }, [&] (int) { return q[0].run (saw (0, f) + 0.9f * tri (1, f * 1.002)); }); break;
            case Choir:
            {
                const double vib = 9 * std::sin (juce::MathConstants<double>::twoPi * (4.7 + r1 * 0.7) * t), f0 = f * cents (-13 + vib), f1 = f * cents (4 + vib), f2 = f * cents (12 + vib);
                env ([&] (double x) { return holdEnv (x, std::max (d, 0.4), 0.42, 0.32, 0.65); }, [&] (int) { const float s = saw (0, f0) + saw (1, f1) + saw (2, f2); return 0.85f * q[0].run (s) + 0.45f * q[1].run (s) + 0.12f * q[2].run (s); });
                break;
            }
            case Flute:
            {
                const double fr = f + std::sin (juce::MathConstants<double>::twoPi * 5.4 * t) * line (t, 0.12, 0.45, f * 0.007);
                env ([&] (double x) { return holdEnv (x, std::max (d, 0.07), 0.2, 0.045, 0.13); }, [&] (int) { return sine (0, fr) + 0.12f * tri (1, f * 2) + 0.05f * q[0].run (noise()); });
                break;
            }
            case Harp: { const double L = std::min (2.4, 0.7 + 180 / f), a = decayEnv (t, 0.3, 0.12, 0.002), b = decayEnv (e, 0.3, 0.12, 0.002); env ([&] (double x) { return decayEnv (x, 0.27, L, 0.003); }, [&] (int k) { return tri (0, f) + (a + (b - a) * k * inv) * sine (1, f * 2.001); }); break; }
            case Timp:
            {
                const double fr = glide (t, f * 1.12, f, 0.09);
                env ([&] (double x) { return decayEnv (x, 0.75, 0.9, 0.003); }, [&] (int) { return sine (0, fr); });
                add ([&] (double x) { return decayEnv (x, 0.22, 0.35, 0.002); }, [&] (int) { return sine (1, f * 1.5); });
                if (t < 0.1) add ([&] (double x) { return decayEnv (x, 0.2, 0.05, 0.002); }, [&] (int) { return q[0].run (noise()); });
                break;
            }
            case Taiko:
            {
                const double L = 0.32 + 26 / f, fr = glide (t, f * 1.9, f, 0.055);
                env ([&] (double x) { return decayEnv (x, 0.95, L, 0.002); }, [&] (int) { return sine (0, fr); });
                if (t < 0.2) add ([&] (double x) { return decayEnv (x, 0.4, 0.09, 0.002); }, [&] (int) { return q[0].run (noise()); });
                if (t < 0.05) add ([&] (double x) { return decayEnv (x, 0.12, 0.02, 0.001); }, [&] (int) { return q[1].run (noise()); });
                break;
            }
            case Cym: env ([&] (double x) { return d > 1 ? (x < d ? 1e-4 * std::pow (3000.0, x / d) : 0.3 * std::pow (1.0 / 3000.0, std::min (1.0, (x - d) / 0.9))) : decayEnv (x, 0.34, 1.9, 0.004); }, [&] (int) { return q[1].run (q[0].run (noise())); }); break;
            case Oboe: case Clar: case Bsn:
            {
                const double dep = ins == Oboe ? 9 : ins == Clar ? 3 : 5, vib = std::sin (juce::MathConstants<double>::twoPi * 5.2 * t) * line (t, 0.15, 0.5, dep), f0 = f * cents (vib), f1 = f * cents (5 + vib); const bool sq = ins == Clar;
                env ([&] (double x) { return holdEnv (x, std::max (d, 0.07), 0.085, 0.03, 0.12); }, [&] (int) { return q[1].run (q[0].run (sq ? square (0, f0) + square (1, f1) : saw (0, f0) + saw (1, f1))); });
                break;
            }
            case Organ: env ([&] (double x) { return holdEnv (x, std::max (d, 0.08), 0.36, 0.018, 0.16); }, [&] (int) { return 0.34f * sine (0, f) + 0.2f * sine (1, f * 2) + 0.16f * sine (2, f * 0.5) + 0.08f * sine (3, f * 3) + 0.09f * sine (4, f * 4); }); break;
            case FxRiser: case FxSweep:
            {
                const double T = end; const bool rs2 = ins == FxRiser; q[0].band (glide (t, 250, rs2 ? 9000 : 12000, T), rs2 ? 2.5 : 1.2, sr);
                auto up = [T] (double x, double pk) { return x < T * 0.97 ? 1e-4 * std::pow (pk / 1e-4, x / (T * 0.97)) : pk * std::max (0.0, 1 - (x - T * 0.97) / (T * 0.03)); };
                env ([&] (double x) { return up (x, 0.55); }, [&] (int) { return q[0].run (noise()); });
                stereo = true; for (int k = 0; k < m; ++k) o2[k] = o[k];
                if (rs2) { const double fr = glide (t, 110, 880, T), a = up (t, 0.12); q[1].low (glide (t, 400, 7000, T), 1, sr); q[2].low (glide (t, 400, 7000, T), 1, sr); for (int k = 0; k < m; ++k) { const float x = saw (0, fr * 0.99539), y = saw (1, fr * 1.00463), z = saw (2, fr) * 0.7f; o[k] += (float) a * q[1].run (x + 0.3f * y + z); o2[k] += (float) a * q[2].run (y + 0.3f * x + z); } }
                break;
            }
            case FxImpact:
            {
                const double T = end; const double fr = glide (t, 70, 32, std::min (T, 1.6)); q[0].low (glide (t, 9000, 600, std::min (T, 2.0)), 1, sr);
                env ([&] (double x) { return 0.9 * std::pow (0.001 / 0.9, std::min (1.0, x / std::min (T, 2.4))); }, [&] (int) { return sine (0, fr); });
                add ([&] (double x) { return 0.6 * std::pow (0.001 / 0.6, std::min (1.0, x / std::min (T, 1.2))); }, [&] (int) { return q[0].run (noise()); });
                break;
            }
            case FxSwell: { const double T = end; q[0].high (4500, 1, sr); env ([&] (double x) { return x < T * 0.98 ? 1e-4 * std::pow (5000.0, x / (T * 0.98)) : 0.5 * std::max (0.0, 1 - (x - T * 0.98) / (T * 0.02)); }, [&] (int) { return q[0].run (noise()); }); break; }
            case FxSnare:
            {
                // a roll that speeds up: quarters, eighths, sixteenths, thirty-seconds
                q[0].band (2200, 0.8, sr); const double beats = std::max (1.0, end * bpm / 60);
                for (int k = 0; k < m; ++k)
                {
                    const double b = (t + k / sr) * bpm / 60, fr = std::floor (b) / beats, st = fr < 0.25 ? 1 : fr < 0.5 ? 0.5 : fr < 0.75 ? 0.25 : 0.125, at = std::floor (b / st) * st, x = (b - at) * 60 / bpm, v = 0.25 + 0.75 * at / beats;
                    o[k] = (float) (x < 0.15 ? v * 0.7 * std::pow (0.001 / (v * 0.7), x / 0.15) : 0.0) * q[0].run (noise());
                    if (x < 1.5 / sr) ph[0] = 0; if (x < 0.12) o[k] += (float) (v * 0.5 * std::pow (0.001 / (v * 0.5), std::min (1.0, x / 0.1))) * sine (0, glide (x, 220, 140, 0.08));
                }
                break;
            }
            default: for (int k = 0; k < m; ++k) o[k] = 0; break;
        }
    }
};

// the room: noise that dies away, played back by splitting it into blocks. Its delay hides inside the 18 ms before a hall answers.
// The work for the next block is done a little at a time, so no single buffer has to do it all, and a room that has gone quiet rests
class Hall
{
public:
    void prepare (double rate) { sr = rate; order = sr > 100000 ? 12 : sr > 50000 ? 11 : 10; N = 1 << order; B = N / 2; fft = std::make_unique<juce::dsp::FFT> (order); for (auto& c : ch) { c.in.assign ((size_t) N, 0.0f); c.out.assign ((size_t) N, 0.0f); c.ola.assign ((size_t) B, 0.0f); c.acc.assign ((size_t) N + 2, 0.0f); }
        work.assign ((size_t) N * 2, 0.0f); pre.setSize (2, juce::jmax (1, (int) (0.018 * sr) - B + 1)); pre.clear(); pp = 0; pos = 0; done = 1; still = 1 << 30; }
    struct IR { std::vector<float> h[2]; int parts = 0; };      // each part: B + 1 real numbers, then B + 1 imaginary ones
    static std::shared_ptr<IR> make (double seconds, double sr, int order)
    {
        auto ir = std::make_shared<IR>(); const int N = 1 << order, B = N / 2, n = (int) std::ceil (seconds * sr); ir->parts = (n + B - 1) / B;
        juce::Random R (4711); std::vector<float> x[2]; double e = 0;
        for (auto& c : x) { c.resize ((size_t) n); for (int i = 0; i < n; ++i) { const double k = 1.0 - (double) i / n; c[(size_t) i] = (float) ((R.nextDouble() * 2 - 1) * k * k * k); e += c[(size_t) i] * c[(size_t) i]; } }
        const double power = std::max (0.000125, std::sqrt (e / (2.0 * n))); const float scale = (float) (0.00125 / power * 44100.0 / sr);
        juce::dsp::FFT f (order); std::vector<float> b;
        for (int c = 0; c < 2; ++c) { ir->h[c].assign ((size_t) (ir->parts * (N + 2)), 0.0f); for (int p = 0; p < ir->parts; ++p) { b.assign ((size_t) N * 2, 0.0f); for (int i = 0; i < B && p * B + i < n; ++i) b[(size_t) i] = x[c][(size_t) (p * B + i)] * scale; f.performRealOnlyForwardTransform (b.data(), true); split (b.data(), ir->h[c].data() + p * (N + 2), B + 1); } }
        return ir;
    }
    int fftOrder() const { return order; }
    // call before audio, or swap while running: the old tail is let go
    void set (std::shared_ptr<IR> i) { ir = std::move (i); hist = 0; done = 1; still = 1 << 30; for (auto& c : ch) { c.X.assign ((size_t) ((ir ? ir->parts : 0) * (N + 2)), 0.0f); std::fill (c.acc.begin(), c.acc.end(), 0.0f); std::fill (c.out.begin(), c.out.end(), 0.0f); std::fill (c.ola.begin(), c.ola.end(), 0.0f); } }
    void reset() { for (auto& c : ch) for (auto* v : { &c.in, &c.out, &c.ola, &c.X, &c.acc }) std::fill (v->begin(), v->end(), 0.0f); pre.clear(); pos = 0; done = 1; still = 1 << 30; }
    void process (float* l, float* r, int n)
    {
        if (ir == nullptr || ir->parts == 0) { juce::FloatVectorOperations::clear (l, n); juce::FloatVectorOperations::clear (r, n); return; }
        float* d[2] = { l, r }; const int P = pre.getNumSamples();
        { const auto a = juce::FloatVectorOperations::findMinAndMax (l, n), b = juce::FloatVectorOperations::findMinAndMax (r, n); const float pk = juce::jmax (-a.getStart(), a.getEnd(), -b.getStart(), b.getEnd()); if (pk > 1.0e-9f) { still = 0; } else if (still > tail()) { juce::FloatVectorOperations::clear (l, n); juce::FloatVectorOperations::clear (r, n); return; } else still += n; }
        for (int i = 0; i < n;)
        {
            const int m = juce::jmin (n - i, B - pos);
            for (int k = 0; k < m; ++k, ++i, ++pos)
            {
                for (int c = 0; c < 2; ++c) { auto& q = ch[c]; float* pb = pre.getWritePointer (c); const float x = pb[pp]; pb[pp] = d[c][i]; q.in[(size_t) pos] = x; d[c][i] = q.out[(size_t) pos]; }
                if (++pp >= P) pp = 0;
            }
            ahead (1 + (int) ((juce::int64) (ir->parts - 1) * pos / B));
            if (pos >= B) { pos = 0; block(); }
        }
    }
private:
    int tail() const { return ir->parts * B + N * 2 + pre.getNumSamples(); }
    static void split (const float* a, float* o, int n) { for (int k = 0; k < n; ++k) { o[k] = a[2 * k]; o[n + k] = a[2 * k + 1]; } }
    static void mac (const float* __restrict x, const float* __restrict h, float* __restrict o, int n)
    {
        const float* __restrict xi = x + n; const float* __restrict hi = h + n; float* __restrict oi = o + n;
        for (int k = 0; k < n; ++k) { o[k] += x[k] * h[k] - xi[k] * hi[k]; oi[k] += x[k] * hi[k] + xi[k] * h[k]; }
    }
    // the parts of the next block that only need what has already been heard. In the block to come, today's newest is one older
    void ahead (int to) { const int parts = ir->parts, M = N + 2; for (; done < to; ++done) for (int c = 0; c < 2; ++c) mac (ch[c].X.data() + ((hist + done - 1) % parts) * M, ir->h[c].data() + done * M, ch[c].acc.data(), B + 1); }
    void block()
    {
        const int parts = ir->parts, M = N + 2; ahead (parts); hist = (hist + parts - 1) % parts;
        for (int c = 0; c < 2; ++c)
        {
            auto& q = ch[c]; std::fill (work.begin(), work.end(), 0.0f); std::copy (q.in.begin(), q.in.begin() + B, work.begin());
            fft->performRealOnlyForwardTransform (work.data(), true); float* x = q.X.data() + hist * M; split (work.data(), x, B + 1); mac (x, ir->h[c].data(), q.acc.data(), B + 1);
            for (int k = 0; k <= B; ++k) { work[(size_t) (2 * k)] = q.acc[(size_t) k]; work[(size_t) (2 * k + 1)] = q.acc[(size_t) (B + 1 + k)]; } std::fill (work.begin() + M, work.end(), 0.0f); std::fill (q.acc.begin(), q.acc.end(), 0.0f);
            fft->performRealOnlyInverseTransform (work.data());
            for (int i = 0; i < B; ++i) { q.out[(size_t) i] = work[(size_t) i] + q.ola[(size_t) i]; q.ola[(size_t) i] = work[(size_t) (B + i)]; }
        }
        done = 1;
    }
    struct Ch { std::vector<float> in, out, ola, acc, X; } ch[2];
    std::unique_ptr<juce::dsp::FFT> fft; std::shared_ptr<IR> ir; std::vector<float> work; juce::AudioBuffer<float> pre;
    double sr = 44100; int order = 10, N = 1024, B = 512, pos = 0, pp = 0, hist = 0, done = 1, still = 1 << 30;
};

// gentle glue on the whole ensemble, with the same make-up level Crate's has
struct Glue
{
    double sr = 44100; float env = 0, look[2][512] {}; int lp = 0, la = 264;
    static float curve (float db) { const float T = -14, W = 30, R = 2.5f; if (db <= T) return 0; const float x = db - T, s = 1 - 1 / R; if (x < W) return -s * x * x / (2 * W); return -s * (x - W / 2); }
    void prepare (double r) { sr = r; env = 0; la = 0; lp = 0; juce::zeromem (look, sizeof (look)); }
    void process (float* l, float* r, int n)
    {
        const float at = 1 - std::exp (-1.0f / (0.01f * (float) sr)), rl = 1 - std::exp (-1.0f / (0.2f * (float) sr)), mk = std::pow (10.0f, -curve (0) * 0.6f / 20);
        for (int i = 0; i < n; ++i)
        {
            const float p = std::max (std::abs (l[i]), std::abs (r[i])), t = p < 1e-5f ? 0.0f : curve (20 * std::log10 (p));
            env += (t < env ? at : rl) * (t - env);
            const float g = std::pow (10.0f, env * 0.05f) * mk; const int rd = (lp + 512 - la) & 511;
            look[0][lp] = l[i]; look[1][lp] = r[i]; l[i] = look[0][rd] * g; r[i] = look[1][rd] * g; lp = (lp + 1) & 511;
        }
    }
};
} // namespace cs
