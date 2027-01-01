// PocketKit - drums made the way sample packs are made: a real drum (AcousticKit.h) under a tuned body, a crack and a tail,
// then a room, compression in three bands, and a clipper. Modern drum & bass, neuro, dubstep, EDM, and plain good acoustic kits.
#pragma once
#include "AcousticKit.h"

namespace pkit
{
// how a style's drums are made. fxMachine is the older way: designed or drum-machine sounds
enum Flavour { fvAcoustic = 1, fvRock, fvDnb, fvNeuro, fvDubstep, fvEdm, kNumFlavours };
inline const char* flavourName (int f) { static const char* n[] = { "Machine", "Acoustic", "Rock", "Drum & bass", "Neuro", "Dubstep", "EDM" }; return n[juce::jlimit (0, kNumFlavours - 1, f)]; }
inline int flavourOf (const Style& st)
{
    const std::string n (st.name);
    switch (st.genre)
    {
        case 3: return fvEdm;                                   // House
        case 5: return n == "Jungle" ? fvRock : fvDnb; case 17: return fvDnb; case 18: return fvNeuro;
        case 8: case 11: case 13: return fvAcoustic; case 10: return fvAcoustic; case 12: return fvRock;
        case 9: return n == "Nu-skool" ? fvDnb : fvRock; case 15: return fvEdm; case 19: return fvDubstep;
        default: return fvMachine;
    }
}

namespace studio
{
using Buf = juce::AudioBuffer<float>;
constexpr float kSr = (float) kMakeRate;
inline Buf blank (float seconds) { Buf b (2, (int) (seconds * kSr)); b.clear(); return b; }
inline void add (Buf& b, const Mono& x, float g, float pan = 0, float lateMs = 0) { const int at = (int) (lateMs * 0.001f * kSr), n = std::min ((int) x.size(), b.getNumSamples() - at); if (n > 0) { b.addFrom (0, at, x.data(), n, g * std::min (1.0f, 1 - pan)); b.addFrom (1, at, x.data(), n, g * std::min (1.0f, 1 + pan)); } }
inline void add (Buf& b, const Buf& x, float g) { const int n = std::min (b.getNumSamples(), x.getNumSamples()); for (int c = 0; c < 2; ++c) b.addFrom (c, 0, x, c, 0, n, g); }
inline void filt (Buf& b, const juce::IIRCoefficients& k, int times = 1) { for (int t = 0; t < times; ++t) for (int c = 0; c < 2; ++c) { juce::IIRFilter f; f.setCoefficients (k); f.processSamples (b.getWritePointer (c), b.getNumSamples()); } }
inline float db (float d) { return juce::Decibels::decibelsToGain (d); }
inline void bell (Buf& b, float hz, float q, float d) { filt (b, juce::IIRCoefficients::makePeakFilter (kSr, hz, q, db (d))); }
inline void high (Buf& b, float hz, float d) { filt (b, juce::IIRCoefficients::makeHighShelf (kSr, hz, 0.7, db (d))); }
inline void cutLow (Buf& b, float hz, int times = 1) { filt (b, juce::IIRCoefficients::makeHighPass (kSr, hz), times); }
inline void cutHigh (Buf& b, float hz, int times = 1) { filt (b, juce::IIRCoefficients::makeLowPass (kSr, hz), times); }
inline void level (Buf& b, float to) { b.applyGain (to / std::max (1.0e-6f, b.getMagnitude (0, b.getNumSamples()))); }
inline Mono cutLow (Mono x, float hz) { juce::IIRFilter f; for (int t = 0; t < 2; ++t) { f.reset(); f.setCoefficients (juce::IIRCoefficients::makeHighPass (kSr, hz)); f.processSamples (x.data(), (int) x.size()); } return x; }

// a room or plate as its echo: a few early reflections, then thousands that fade, the top fading first. Left and right differ
inline Buf room (pk::Rng& r, float seconds, float sizeMs, float bright, float early)
{
    Buf b = blank (seconds * 1.15f); const int n = b.getNumSamples();
    for (int c = 0; c < 2; ++c)
    {
        auto* y = b.getWritePointer (c); pk::Noise nz; nz.s = r.nextU32() | 1u; pk::Biquad l, m; l.set (pk::Biquad::LowPass, 900, 0.6f, kSr); m.set (pk::Biquad::LowPass, 4200, 0.6f, kSr);
        const float a = std::exp (-6.9f / (seconds * kSr)), am = std::exp (-6.9f / (seconds * 0.72f * kSr)), ah = std::exp (-6.9f / (seconds * (0.22f + 0.4f * bright) * kSr)), build = sizeMs * 0.0016f * kSr; float e = 1, em = 1, eh = 1;
        for (int i = 0; i < n; ++i) { const float q = nz.next(), lo = l.process (q), mi = m.process (q); const float g = 1 - std::exp (-(float) i / build); y[i] = (lo * e * 1.3f + (mi - lo) * em + (q - mi) * eh * (0.35f + 0.65f * bright)) * g; e *= a; em *= am; eh *= ah; }
        for (int k = 0; k < 9; ++k) { const int at = (int) ((0.9f + (float) k * 0.62f + r.next01() * 0.8f) * sizeMs * 0.1f * 0.001f * kSr * 2.2f); const float g = early * 9.0f * std::pow (0.8f, (float) k) * (r.next01() < 0.35f ? -1.0f : 1.0f); for (int j = 0; j < 5 && at + j < n; ++j) y[at + j] += g * (j == 2 ? 1.0f : j == 1 || j == 3 ? 0.5f : 0.15f); }
    }
    float en = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) en += b.getSample (c, i) * b.getSample (c, i); b.applyGain (1 / std::sqrt (std::max (1.0e-9f, en * 0.5f))); return b;
}
inline Buf through (const Buf& x, const Buf& ir, float seconds)
{
    const int n = (int) (seconds * kSr), need = std::min (n, x.getNumSamples()) + ir.getNumSamples(); int o = 1; while ((1 << o) < need) ++o; const int N = 1 << o; juce::dsp::FFT f (o); Buf out (2, n); out.clear();
    std::vector<float> a ((size_t) N * 2), b ((size_t) N * 2);
    for (int c = 0; c < 2; ++c)
    {
        std::fill (a.begin(), a.end(), 0.0f); std::fill (b.begin(), b.end(), 0.0f); std::copy_n (x.getReadPointer (c), std::min (n, x.getNumSamples()), a.begin()); std::copy_n (ir.getReadPointer (c), ir.getNumSamples(), b.begin());
        f.performRealOnlyForwardTransform (a.data()); f.performRealOnlyForwardTransform (b.data());
        for (int k = 0; k < N; ++k) { const float re = a[(size_t) k * 2] * b[(size_t) k * 2] - a[(size_t) k * 2 + 1] * b[(size_t) k * 2 + 1], im = a[(size_t) k * 2] * b[(size_t) k * 2 + 1] + a[(size_t) k * 2 + 1] * b[(size_t) k * 2]; a[(size_t) k * 2] = re; a[(size_t) k * 2 + 1] = im; }
        f.performRealOnlyInverseTransform (a.data()); out.copyFrom (c, 0, a.data(), std::min (n, N));
    }
    return out;
}
// one compressor, on the louder of the two sides
inline void press (Buf& b, float thr, float ratio, float attMs, float relMs, float makeUp)
{
    const float a = 1 - std::exp (-1000 / (attMs * kSr)), rl = 1 - std::exp (-1000 / (relMs * kSr)); float e = 0; const int n = b.getNumSamples(); auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1);
    for (int i = 0; i < n; ++i) { const float p = std::max (std::abs (L[i]), std::abs (R[i])); e += (p - e) * (p > e ? a : rl); const float g = (e > thr ? std::pow (thr / e, 1 - 1 / ratio) : 1.0f) * makeUp; L[i] *= g; R[i] *= g; }
}
// three bands, each pushed up from below and held down from above: dense, bright and even
inline void dense (Buf& b, float depth)
{
    if (depth < 0.01f) return; level (b, 0.9f); Buf lo (b), hi (b), mid (b); cutHigh (lo, 140); cutLow (hi, 2600); for (int c = 0; c < 2; ++c) { mid.addFrom (c, 0, lo, c, 0, b.getNumSamples(), -1); mid.addFrom (c, 0, hi, c, 0, b.getNumSamples(), -1); }
    Buf* q[3] = { &lo, &mid, &hi }; const float rel[3] = { 110, 70, 45 }, thr[3] = { 0.30f, 0.20f, 0.13f }, up[3] = { 1.35f, 1.9f, 2.3f }; Buf wet (2, b.getNumSamples()); wet.clear();
    for (int k = 0; k < 3; ++k) { press (*q[k], thr[k], 5, k == 0 ? 9.0f : 3.0f, rel[k], up[k]); add (wet, *q[k], 1); }
    b.applyGain (1 - depth); add (b, wet, depth);
}
// sharper or softer attack, longer or shorter body
inline void bite (Buf& b, float att, float sus)
{
    const float fa = 1 - std::exp (-1 / (0.0003f * kSr)), fr = 1 - std::exp (-1 / (0.014f * kSr)), sa = 1 - std::exp (-1 / (0.016f * kSr)), sr = 1 - std::exp (-1 / (0.11f * kSr)); float f = 0, s = 0; const float top = std::max (1.0e-5f, b.getMagnitude (0, b.getNumSamples()));
    for (int i = 0; i < b.getNumSamples(); ++i) { const float x = std::max (std::abs (b.getSample (0, i)), std::abs (b.getSample (1, i))) / top; f += (x - f) * (x > f ? fa : fr); s += (x - s) * (x > s ? sa : sr); const float d = juce::jlimit (-1.0f, 1.0f, (f - s) * 1.8f), g = std::exp2 (d > 0 ? d * att * 1.6f : -d * sus * 1.6f); for (int c = 0; c < 2; ++c) b.getWritePointer (c)[i] *= g; }
}
template <typename F> inline void shape (Buf& b, F&& fn)
{
    juce::dsp::Oversampling<float> os (2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true); const int lat = 64, n = b.getNumSamples(); Buf x (2, n + lat); x.clear(); for (int c = 0; c < 2; ++c) x.copyFrom (c, 0, b, c, 0, n);
    os.initProcessing ((size_t) x.getNumSamples()); os.reset(); juce::dsp::AudioBlock<float> bl (x); auto up = os.processSamplesUp (bl); for (size_t c = 0; c < 2; ++c) { float* d = up.getChannelPointer (c); for (size_t i = 0; i < up.getNumSamples(); ++i) d[i] = fn (d[i]); }
    os.processSamplesDown (bl); const int l = juce::jlimit (0, lat, juce::roundToInt (os.getLatencyInSamples())); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, x, c, l, n);
}
inline void clip (Buf& b, float pushDb) { level (b, 1); const float g = db (pushDb); shape (b, [g] (float x) { x *= g; const float a = std::abs (x); return a < 0.7f ? x : std::copysign (0.7f + 0.28f * std::tanh ((a - 0.7f) / 0.28f), x); }); }
// dirt on the middle only, mixed in beside the clean sound
inline void grind (Buf& b, float amount, float lo, float hi) { if (amount < 0.01f) return; Buf w (b); cutLow (w, lo); cutHigh (w, hi); level (w, 1); shape (w, [] (float x) { x = x * 5 + 0.25f; return std::sin (1.3f * std::tanh (x)) - 0.23f; }); cutLow (w, lo); cutHigh (w, hi * 1.6f); const float p = b.getMagnitude (0, b.getNumSamples()); for (int c = 0; c < 2; ++c) { const int n = b.getNumSamples(); const auto* d = b.getReadPointer (c); auto* y = w.getWritePointer (c); float e = 0; for (int i = 0; i < n; ++i) { e = std::max (std::abs (d[i]) / std::max (1.0e-5f, p), e * 0.9994f); y[i] *= e; } } add (b, w, amount * p * 0.6f); }

// ---- parts that aren't drums ----
// a tuned thump: pitch falls from 'from' to 'hz', holds, then fades
inline Mono thump (float from, float hz, float dropMs, float holdMs, float fadeMs, float second = 0)
{
    const int n = (int) ((holdMs + fadeMs) * 0.001f * kSr) + 64; Mono x ((size_t) n); double ph = 0, p2 = 0; for (int i = 0; i < n; ++i) { const float ms = (float) i * 1000 / kSr, f = hz * std::pow (from / hz, std::exp (-ms / dropMs)); ph += f / kSr; p2 += f * 1.593 / kSr; const float u = juce::jlimit (0.0f, 1.0f, (ms - holdMs) / fadeMs), e = std::min (1.0f, ms / 0.35f) * (1 - u) * (1 - u) * (u > 0 ? std::exp (-1.2f * u) : 1.0f); x[(size_t) i] = e * ((float) std::sin (6.283185307 * ph) + second * (float) std::sin (6.283185307 * p2) * std::exp (-ms / 26)); }
    return x;
}
// noise with a shape. The loudness shivers a little, as a real burst does
inline Mono burst (pk::Rng& r, float lo, float hi, float t60, float attackMs = 0, float shiver = 0.35f)
{
    const int n = (int) ((t60 * 1.1f + attackMs * 0.001f) * kSr) + 200; Mono x ((size_t) n); pk::Noise nz; nz.s = r.nextU32() | 1u; pk::Biquad a, b, c, d; a.set (pk::Biquad::HighPass, lo, 0.7f, kSr); c.set (pk::Biquad::HighPass, lo, 0.7f, kSr); b.set (pk::Biquad::LowPass, std::min (hi, 20000.0f), 0.7f, kSr); d.set (pk::Biquad::LowPass, std::min (hi, 20000.0f), 0.7f, kSr);
    const float k = std::exp (-6.9f / (t60 * kSr)); float e = 1, sh = 1, to = 1; for (int i = 0; i < n; ++i) { if (i % 90 == 0) to = 1 + shiver * (r.next01() * 2 - 1); sh += (to - sh) * 0.03f; const float at = attackMs > 0 ? std::min (1.0f, (float) i / (attackMs * 0.001f * kSr)) : 1.0f; x[(size_t) i] = d.process (b.process (c.process (a.process (nz.next())))) * e * at * sh * 2; if (at >= 1) e *= k; }
    return x;
}
// struck metal: plates, springs, doors
inline Mono metal (pk::Rng& r, float hz, float t60, int parts, float spread) { Mono x ((size_t) (t60 * 1.3f * kSr) + 400, 0.0f); ModeBank m; for (int k = 0; k < parts; ++k) m.add (hz * std::pow (1 + (float) k * spread, 1.18f) * (0.97f + 0.06f * r.next01()), (0.5f + 0.5f * r.next01()) / (1 + 0.16f * (float) k), t60 / (1 + 0.22f * (float) k), r.next01() * 1.5f); m.render (x); normalise (x, 1); return x; }

inline void trim (Buf& b, float peak) { const int n = b.getNumSamples(); level (b, peak); int a = 0; while (a < n - 500 && std::abs (b.getSample (0, a)) < 0.012f * peak && std::abs (b.getSample (1, a)) < 0.012f * peak) ++a; a = std::max (0, a - 12); int e = n; while (e > a + 960 && b.getMagnitude (e - 240, 240) < 0.0014f) e -= 240; Buf o (2, e - a); for (int c = 0; c < 2; ++c) o.copyFrom (c, 0, b, c, a, e - a); const int f = std::min ((e - a) / 4, (int) (0.02f * kSr)); o.applyGainRamp (e - a - f, f, 1, 0); b = std::move (o); }
// shuts the tail after a while, like a gate on a reverb
inline void gate (Buf& b, float openMs, float shutMs) { const int n = b.getNumSamples(), a = (int) (openMs * 0.001f * kSr), f = (int) (shutMs * 0.001f * kSr); for (int i = a; i < n; ++i) { const float u = std::max (0.0f, 1 - (float) (i - a) / (float) f); for (int c = 0; c < 2; ++c) b.getWritePointer (c)[i] *= u * u; } }
} // namespace studio

// one finished hit for a pad. The same seed always gives the same sound
inline juce::AudioBuffer<float> producedHit (int fv, int pad, juce::uint64 seed, float tuneHz)
{
    using namespace studio; pk::Rng r (seed * 0x9E3779B97F4A7C15ull + (juce::uint64) (fv * 131 + pad * 17 + 9)); auto rn = [&] (float a, float b) { return a + (b - a) * r.next01(); }; auto maybe = [&] (float c) { return r.next01() < c; };
    float p[kNumDP]; for (int i = 0; i < kNumDP; ++i) p[i] = drummerParams()[i].def; const juce::uint32 who = r.nextU32(); const bool ac = fv == fvAcoustic, rock = fv == fvRock, dnb = fv == fvDnb, neuro = fv == fvNeuro, dub = fv == fvDubstep, edm = fv == fvEdm;
    auto real = [&] (int piece, float vel, juce::uint32 more = 0) { return pieceHit (piece, vel, p, who + more * 7919u, (int) (r.nextU32() & 1023)); };
    Buf b;
    switch (pad)
    {
        case pk::Kick:
        {
            b = blank (1.1f); const float hz = tuneHz > 0 ? tuneHz : ac ? rn (54, 66) : rock ? rn (56, 68) : dnb ? rn (52, 62) : neuro ? rn (50, 58) : dub ? rn (44, 52) : rn (47, 55);
            p[dKSize] = ac ? rn (18, 22) : rock ? rn (22, 24) : 20; p[dKTune] = 12 * std::log2 (hz / (58.0f * std::pow (20.0f / p[dKSize], 0.85f))); p[dKDamp] = ac ? rn (0.45f, 0.8f) : rock ? rn (0.6f, 0.8f) : rn (0.75f, 0.95f); p[dKBeater] = ac ? rn (0.2f, 0.6f) : rock ? rn (0.55f, 0.9f) : rn (0.7f, 1.0f); p[dKRing] = ac ? rn (0.1f, 0.5f) : 0.15f;
            Mono k = real (pcKick, ac ? rn (0.75f, 0.95f) : 1.0f);
            if (ac || rock)
            {
                add (b, k, 1); add (b, thump (hz * 2.6f, hz, 9, 25, rock ? 190.0f : 230.0f), rock ? 0.45f : 0.2f); add (b, studio::cutLow (k, 600), rock ? 2.2f : 1.1f); add (b, burst (r, 1400, 8000, rock ? 0.012f : 0.009f), (rock ? 0.5f : 0.3f) * (0.5f + p[dKBeater])); add (b, burst (r, 350, 1800, 0.03f), rock ? 0.22f : 0.14f); Buf w = through (b, room (r, ac ? rn (0.3f, 0.6f) : rn (0.5f, 0.8f), ac ? 9.0f : 14.0f, 0.45f, 0.5f), 1.1f); cutLow (w, 70); if (rock) press (w, 0.05f, 6, 4, 160, 2.4f); add (b, w, ac ? rn (0.1f, 0.22f) : rn (0.16f, 0.3f));
                bell (b, 340, 1.1f, rock ? -6.0f : -3.5f); bell (b, 72, 0.9f, 3); bell (b, rock ? 3800.0f : 2600.0f, 0.9f, rock ? 5.0f : 2.0f); bite (b, rock ? 0.5f : 0.2f, rock ? -0.1f : 0.0f); if (rock) dense (b, 0.25f); clip (b, rock ? 4.5f : 1.5f); break;
            }
            const float hold = dnb ? rn (28, 48) : neuro ? rn (34, 55) : dub ? rn (70, 110) : rn (70, 120), fade = dnb ? rn (95, 140) : neuro ? rn (80, 120) : dub ? rn (200, 300) : rn (170, 260);
            add (b, thump (neuro ? rn (420, 760) : dnb ? rn (260, 420) : rn (380, 620), hz, neuro ? rn (7, 10) : dnb ? rn (11, 16) : rn (9, 13), hold, fade), 1);
            add (b, thump (hz * 3.4f, hz * rn (1.85f, 2.1f), 9, 14, dnb ? 90.0f : 70.0f), dnb ? 0.5f : neuro ? 0.55f : 0.25f);      // the knock you feel in the chest
            add (b, studio::cutLow (k, 95), dnb ? 0.8f : neuro ? 0.55f : 0.4f); add (b, studio::cutLow (real (pcKick, 1, 3), 700), dnb ? 2.6f : neuro ? 2.2f : 1.6f); add (b, burst (r, 500, 2600, rn (0.018f, 0.032f)), dnb ? 0.5f : neuro ? 0.6f : 0.3f);
            add (b, burst (r, 2200, neuro ? 14000.0f : 9000.0f, neuro ? 0.016f : 0.011f), neuro ? 1.0f : edm ? 0.6f : 0.8f); if (neuro || (dub && maybe (0.5f))) { add (b, metal (r, rn (1300, 2300), 0.05f, 9, rn (0.4f, 0.7f)), rn (0.12f, 0.26f)); grind (b, rn (0.25f, 0.45f), 350, 2600); }
            { Buf t (b); cutLow (t, 260); Buf w = through (t, room (r, neuro ? 0.13f : 0.2f, 6, 0.6f, 0.9f), 0.6f); gate (w, 70, 50); add (b, w, dnb ? 0.2f : 0.14f); }
            bell (b, 330, 1.0f, -4.5f); bell (b, neuro ? 4200.0f : 3300.0f, 0.8f, neuro ? 4.5f : 3.0f); bite (b, 0.35f, 0); dense (b, neuro ? 0.45f : dub ? 0.35f : 0.3f); clip (b, neuro ? 8.0f : dnb ? 6.0f : 5.0f); break;
        }
        case pk::Snare:
        {
            const float hz = tuneHz > 0 ? tuneHz : ac ? rn (185, 250) : rock ? rn (170, 215) : dnb ? rn (190, 225) : neuro ? rn (182, 212) : dub ? rn (165, 195) : rn (185, 215);
            p[dSTune] = hz; p[dSDepth] = ac ? rn (4, 6.5f) : rock ? rn (6, 8) : rn (5, 6.5f); p[dSDamp] = ac ? rn (0.15f, 0.5f) : rock ? rn (0.3f, 0.55f) : rn (0.45f, 0.7f); p[dSWires] = ac ? rn (0.5f, 0.75f) : rn (0.65f, 0.9f); p[dSTight] = ac ? rn (0.4f, 0.75f) : rn (0.55f, 0.85f); p[dSShell] = rn (0.2f, 0.7f); p[dSRim] = ac ? rn (0.1f, 0.5f) : rn (0.5f, 0.9f);
            const Mono main = real (ac && maybe (0.7f) ? pcSnare : pcRimshot, ac ? rn (0.8f, 1.0f) : 1.0f); b = blank (dub || edm ? 1.3f : 1.0f);
            if (ac || rock)
            {
                add (b, main, 1); add (b, studio::cutLow (main, 380), 0.5f, 0.25f, 2.7f); add (b, studio::cutLow (main, 380), 0.45f, -0.25f, 3.3f); add (b, thump (hz * 1.3f, hz, 10, 12, rock ? 120.0f : 95.0f, 0.3f), rock ? 0.18f : 0.08f); add (b, burst (r, 900, 14000, rock ? 0.12f : 0.07f), rock ? 0.5f : 0.22f);
                Buf w = through (b, room (r, ac ? rn (0.35f, 0.75f) : rn (0.6f, 1.0f), ac ? rn (8, 14) : rn (13, 20), 0.5f, 0.55f), 1.0f); cutLow (w, 140); if (rock) press (w, 0.05f, 8, 3, 190, 2.8f); else press (w, 0.12f, 3, 8, 120, 1.3f); add (b, w, ac ? rn (0.16f, 0.34f) : rn (0.3f, 0.5f));
                cutLow (b, hz * 0.62f, 2); bell (b, 480, 1.2f, -1.5f); if (rock) bell (b, hz, 1.2f, 1); bell (b, 1500, 0.7f, rock ? 3.0f : 1.5f); bell (b, 4200, 0.8f, rock ? 3.0f : 1.5f); high (b, 9000, 1.5f); bite (b, rock ? 0.35f : 0.15f, 0); if (rock) dense (b, 0.3f); clip (b, rock ? 5.5f : 2.0f); break;
            }
            // the body everyone tunes: a quick fall on to the note, and the drum head a fifth or so above it
            add (b, thump (hz * rn (1.7f, 2.3f), hz, rn (5, 8), dub ? 34.0f : neuro ? 26.0f : 18.0f, dub ? rn (130, 190) : neuro ? rn (90, 130) : rn (75, 115), 0.35f), dub ? 0.62f : neuro ? 0.55f : 0.42f);
            add (b, main, 1); { Mono m2 (main); juce::IIRFilter f; f.setCoefficients (juce::IIRCoefficients::makeBandPass (kSr, 1100, 0.5)); f.processSamples (m2.data(), (int) m2.size()); add (b, m2, 0.9f); } { const float was = p[dSTune]; p[dSTune] = juce::jlimit (150.0f, 360.0f, hz * rn (1.35f, 1.6f)); const Mono two = studio::cutLow (real (pcRimshot, 1, 5), 750); add (b, two, 0.4f, 0.35f, 0.3f); add (b, studio::cutLow (real (pcSnare, 0.95f, 9), 900), 0.4f, -0.35f, 0.6f); p[dSTune] = was; }
            add (b, burst (r, 1300, 7500, rn (0.03f, 0.05f)), neuro ? 1.25f : 1.05f); add (b, burst (r, 550, 2600, rn (0.045f, 0.075f)), 0.75f); add (b, burst (r, 2600, 15000, 0.006f), 0.9f);                                    // crack
            { const float tl = dnb ? rn (0.13f, 0.22f) : neuro ? rn (0.14f, 0.24f) : dub ? rn (0.3f, 0.45f) : rn (0.35f, 0.6f), tg = dnb ? 0.46f : neuro ? 0.48f : 0.5f; add (b, burst (r, neuro ? 2200.0f : 3200.0f, 17000, tl, 1.2f), tg, 0.9f); add (b, burst (r, neuro ? 2200.0f : 3200.0f, 17000, tl, 1.6f), tg, -0.9f); }
            if (edm || (dub && maybe (0.6f)) || (dnb && maybe (0.3f))) { add (b, makeClap (r, 0.4f, 0.8f), edm ? 0.5f : 0.3f, 0.3f); add (b, makeClap (r, 0.4f, 0.8f), edm ? 0.5f : 0.3f, -0.3f); }
            if (neuro) { add (b, metal (r, rn (620, 1250), rn (0.07f, 0.14f), 11, rn (0.35f, 0.75f)), rn (0.12f, 0.3f)); grind (b, rn (0.25f, 0.5f), 500, 3800); }
            { Buf t (b); cutLow (t, 300); Buf w = through (t, room (r, dnb ? rn (0.25f, 0.4f) : neuro ? rn (0.2f, 0.34f) : rn (0.5f, 0.9f), dnb ? 9.0f : 12.0f, 0.75f, 0.8f), 1.0f); press (w, 0.06f, 6, 2, 90, 2.2f); gate (w, dnb ? rn (110, 170) : neuro ? rn (90, 150) : rn (220, 340), dnb || neuro ? 70.0f : 160.0f); add (b, w, dnb ? rn (0.22f, 0.34f) : neuro ? rn (0.2f, 0.34f) : rn (0.3f, 0.45f)); }
            bell (b, 480, 1.3f, -2); if (neuro || dub) bell (b, hz, 1.3f, 1.5f); bell (b, 3000, 0.6f, 2.5f); high (b, 9000, dnb ? 2.5f : 2.0f); cutLow (b, hz * 0.6f); bite (b, 0.3f, 0.05f); bite (b, -0.15f, 0.3f); dense (b, neuro ? 0.7f : dub ? 0.6f : 0.6f); clip (b, neuro ? 11.0f : dub ? 9.0f : dnb ? 10.0f : 8.0f); break;
        }
        case pk::Clap:
        {
            b = blank (1.0f); add (b, makeClap (r, 0.3f, ac ? 0.6f : 0.8f), 0.8f, 0.45f); add (b, makeClap (r, 0.3f, ac ? 0.6f : 0.8f), 0.8f, -0.45f, rn (0, 4)); add (b, makeClap (r, 0.1f, 0.4f), 0.5f); if (! ac) add (b, studio::cutLow (real (pcRimshot, 0.9f), 1100), 0.3f);
            Buf w = through (b, room (r, ac ? 0.45f : dnb || neuro ? 0.28f : 0.7f, 12, 0.6f, 0.6f), 1.0f); press (w, 0.08f, 5, 3, 110, 1.9f); if (dnb || neuro) gate (w, 140, 80); add (b, w, ac ? 0.35f : 0.4f); cutLow (b, 380); bell (b, 1300, 0.9f, 2); high (b, 8000, 2); dense (b, ac ? 0.1f : 0.4f); clip (b, ac ? 2.0f : 6.0f); break;
        }
        case pk::ClosedHat: case pk::OpenHat:
        {
            const bool open = pad == pk::OpenHat; p[dHSize] = ac ? rn (14, 15) : rn (13, 14); p[dHOpen] = open ? rn (0.3f, 0.9f) : ac ? rn (0.05f, 0.25f) : rn (0, 0.12f); p[dHBright] = ac ? rn (0.35f, 0.6f) : rn (0.55f, 0.9f); b = blank (open ? 1.2f : 0.5f);
            const Mono h = real (open ? pcOpen : pcHat, open ? 0.9f : rn (0.75f, 1.0f)); add (b, h, 1, 0.1f); add (b, studio::cutLow (real (open ? pcOpen : pcHat, 0.85f, 2), 3000), ac ? 0.3f : 0.55f, -0.3f, 0.25f);
            if (! ac && ! rock) { const float t = open ? rn (0.16f, 0.3f) : rn (0.03f, 0.06f); add (b, burst (r, 7200, 19000, t), 0.35f, 0.5f); add (b, burst (r, 7200, 19000, t), 0.35f, -0.5f); if (edm) add (b, makeCymbal (r, 1, open ? 0.14f : 0.022f, 0.4f), 0.5f); if (neuro) add (b, metal (r, rn (3000, 5200), open ? 0.12f : 0.03f, 10, 0.3f), 0.22f); }
            Buf w = through (b, room (r, ac ? 0.35f : 0.16f, 8, 0.7f, 0.7f), open ? 1.2f : 0.5f); add (b, w, ac || rock ? 0.16f : 0.1f); cutLow (b, ac ? 320.0f : 650.0f); if (! ac) bell (b, 1100, 1, -3); high (b, 9500, ac ? 1.0f : 3.0f); bite (b, ac ? -0.35f : -0.6f, ac ? 0.25f : 0.5f); dense (b, ac ? 0.2f : 0.5f); if (open && ! ac) gate (b, rn (150, 260), 120); clip (b, ac ? 3.0f : 8.0f); break;
        }
        case pk::Tom:
        {
            p[dTTune] = rn (-3, 4); p[dTDamp] = ac ? rn (0.2f, 0.45f) : rn (0.45f, 0.7f); const bool lo = maybe (0.5f); b = blank (1.2f); const float hz = (lo ? 84.0f : 142.0f) * std::pow (2.0f, p[dTTune] / 12); add (b, real (lo ? pcTomLo : pcTomHi, 1), 1); if (! ac) add (b, thump (hz * 2.1f, hz, 14, 40, neuro || dnb ? 130.0f : 220.0f), 0.6f); { const Mono t = real (lo ? pcTomLo : pcTomHi, 1, 4); add (b, studio::cutLow (t, 450), ac ? 1.6f : 2.6f); add (b, studio::cutLow (t, 1500), 2.0f); } add (b, burst (r, 1400, 9000, 0.014f), ac ? 0.3f : 0.7f); add (b, burst (r, 400, 2200, 0.035f), ac ? 0.12f : 0.3f);
            Buf w = through (b, room (r, rn (0.4f, 0.7f), 13, 0.5f, 0.6f), 1.2f); cutLow (w, 110); press (w, 0.07f, 5, 4, 150, 2); add (b, w, ac ? 0.22f : 0.28f); bell (b, 420, 1, -4); bell (b, 3800, 0.9f, 3); bite (b, 0.3f, 0); dense (b, ac ? 0.1f : 0.35f); if (neuro || dnb) gate (b, 170, 120); clip (b, ac ? 2.0f : 6.0f); break;
        }
        case pk::Rim:
        {
            b = blank (0.7f); p[dSTune] = rn (190, 260); add (b, real (pcStick, 1), 1); if (neuro) add (b, metal (r, rn (1400, 2800), 0.05f, 8, 0.55f), 0.5f); else if (! ac) add (b, studio::cutLow (real (pcRimshot, 0.8f), 700), 0.35f);
            Buf w = through (b, room (r, ac ? 0.4f : 0.22f, 9, 0.65f, 0.8f), 0.7f); add (b, w, ac ? 0.22f : 0.26f); cutLow (b, 220); bell (b, 2200, 0.9f, 2); dense (b, ac ? 0.05f : 0.3f); clip (b, ac ? 1.5f : 5.0f); break;
        }
        default:
        {
            b = blank (1.0f);
            if (neuro || dub) { add (b, metal (r, rn (380, 2600), rn (0.05f, 0.2f), 14, rn (0.25f, 0.9f)), 0.8f, rn (-0.3f, 0.3f)); add (b, burst (r, 1800, 12000, rn (0.01f, 0.05f)), 0.5f); grind (b, 0.4f, 500, 5000); }
            else { static const char* ids[6] = { "shaker", "tambourine", "conga", "bongo", "cowbell", "woodblock" }; const int i = instrumentIndex (ids[r.below (6)]); add (b, strike (i, r.nextU32(), 0, 1, rn (-3, 3), 1), 1, 0.15f); add (b, strike (i, r.nextU32(), 1, 0.8f, rn (-1, 1), 1), 0.25f, -0.4f, 7); }
            Buf w = through (b, room (r, ac ? 0.45f : 0.25f, 10, 0.6f, 0.7f), 1.0f); add (b, w, 0.25f); dense (b, ac ? 0.05f : 0.3f); clip (b, ac ? 1.5f : 4.5f);
        }
    }
    trim (b, 0.95f); return b;
}
} // namespace pkit
