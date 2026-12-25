// PocketKit - listens to a one-shot: what it sounds like (a fingerprint for the map) and what kind of drum it is.
#pragma once
#include <JuceHeader.h>
#include "SoundTypes.h"

namespace pkit
{
constexpr int kFeat = 40;     // length of a sound's fingerprint (a multiple of 8, so distances vectorise)
constexpr int kPeaks = 48;

struct Listened
{
    float f[kFeat] {};
    juce::uint8 peaks[kPeaks] {};
    float length = 0;          // seconds to -40 dB
    int type = tOther;
    bool ok = false;
};

class Ear
{
public:
    Ear() : fft (11), window ((size_t) N, 0.0f)
    {
        for (int i = 0; i < N; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) N);
    }

    // 'x' is mono. 'nameType' is what the file name says (-1 when it says nothing)
    Listened listen (const float* x, int n, double sr, int nameType)
    {
        Listened r;
        float top = 0;
        for (int i = 0; i < n; ++i) if (std::isfinite (x[i])) top = std::max (top, std::abs (x[i]));
        if (n < 32 || top < 1.0e-5f) return r;

        int start = 0;
        while (start < n && ! (std::abs (x[start]) > top * 0.02f)) ++start;
        const float* s = x + start;
        const int len = n - start;

        // loudness over time, in 2 ms steps
        const int hop = std::max (1, (int) (0.002 * sr));
        std::vector<float> env;
        for (int i = 0; i < len; i += hop)
        {
            float e = 0; const int m = std::min (hop, len - i);
            for (int k = 0; k < m; ++k) e += s[i + k] * s[i + k];
            env.push_back (std::sqrt (e / (float) m));
        }
        float eTop = 1.0e-9f; int eAt = 0, last = 0;
        for (int i = 0; i < (int) env.size(); ++i) if (env[(size_t) i] > eTop) { eTop = env[(size_t) i]; eAt = i; }
        for (int i = 0; i < (int) env.size(); ++i) if (env[(size_t) i] > eTop * 0.01f) last = i;
        r.length = (float) (last + 1) * 0.002f;
        const float attack = (float) eAt * 0.002f;

        // spectrum, in mel bands
        constexpr int B = 20;
        float mean[B] {}, early[B] {}, late[B] {}, tot = 0, low = 0, body = 0, cen = 0, logSum = 0, linSum = 0;
        int flatN = 0;
        std::vector<float> buf ((size_t) N * 2), avg ((size_t) N / 2, 0.0f);
        const int span = std::min (len, (int) (std::min (1.5f, r.length + 0.02f) * sr)), fh = N / 4;
        const float hz = (float) sr / (float) N;
        auto mel = [] (float f) { return 2595.0f * std::log10 (1.0f + f / 700.0f); };
        const float m0 = mel (35.0f), m1 = mel (std::min (17000.0f, (float) sr * 0.48f));
        int frames = 0;
        for (int o = 0; o == 0 || o + N / 2 < span; o += fh)
        {
            std::fill (buf.begin(), buf.end(), 0.0f);
            // the first frame is centred on the attack so clicks count
            for (int i = 0; i < N; ++i) { const int p = o + i - N / 4; if (p >= 0 && p < len) buf[(size_t) i] = s[p] / top * window[(size_t) i]; }
            fft.performFrequencyOnlyForwardTransform (buf.data(), true);
            const bool isEarly = (float) o / (float) sr < 0.04f;
            for (int k = 1; k < N / 2; ++k)
            {
                const float f = (float) k * hz, p = buf[(size_t) k] * buf[(size_t) k];
                avg[(size_t) k] += p;
                const int b = (int) ((mel (f) - m0) / (m1 - m0) * (float) B);
                if (b < 0 || b >= B) continue;
                mean[b] += p; (isEarly ? early : late)[b] += p;
            }
            ++frames;
            if (frames > 200) break;
        }
        int peakBin = 1;
        for (int k = 1; k < N / 2; ++k)
        {
            const float f = (float) k * hz, p = avg[(size_t) k];
            tot += p; cen += p * f;
            if (f < 160.0f) low += p;
            if (f >= 160.0f && f < 450.0f) body += p;
            if (f > 300.0f && f < 16000.0f) { logSum += std::log (p + 1.0e-12f); linSum += p; ++flatN; }
            if (f < 1500.0f && p > avg[(size_t) peakBin]) peakBin = k;
        }
        tot = std::max (tot, 1.0e-12f);
        cen /= tot; low /= tot; body /= tot;
        const float flat = flatN > 0 ? std::exp (logSum / (float) flatN) / std::max (1.0e-12f, linSum / (float) flatN) : 0.0f;
        float peakAt = (float) peakBin;       // between bins, from the bins either side
        {
            const float a = std::log (avg[(size_t) peakBin - 1] + 1.0e-12f), b = std::log (avg[(size_t) peakBin] + 1.0e-12f), c = std::log (avg[(size_t) peakBin + 1] + 1.0e-12f), q = a - 2 * b + c;
            if (q < -1.0e-6f) peakAt += juce::jlimit (-0.5f, 0.5f, 0.5f * (a - c) / q);
        }
        const float peakHz = peakAt * hz;

        auto norm = [] (const float* a, float* o, int m) {
            float t = 1.0e-12f; for (int i = 0; i < m; ++i) t = std::max (t, a[i]);
            for (int i = 0; i < m; ++i) o[i] = std::max (0.0f, 1.0f + 10.0f * std::log10 (a[i] / t + 1.0e-9f) / 50.0f);
        };
        float nm[B], ne[B], nl[B];
        norm (mean, nm, B); norm (early, ne, B); norm (late, nl, B);
        int j = 0;
        for (int b = 0; b < B; ++b) r.f[j++] = nm[b];
        for (int b = 0; b < 4; ++b) { float d = 0; for (int k = 0; k < 5; ++k) d += (nl[b * 5 + k] - ne[b * 5 + k]) * 0.2f; r.f[j++] = d; }
        static const float at[8] = { 0.004f, 0.012f, 0.03f, 0.06f, 0.12f, 0.25f, 0.5f, 1.0f };
        for (float t : at)
        {
            const int i = eAt + (int) (t / 0.002f);
            const float e = i < (int) env.size() ? env[(size_t) i] : 0.0f;
            r.f[j++] = std::max (0.0f, 1.0f + 20.0f * std::log10 (e / eTop + 1.0e-6f) / 50.0f);
        }
        r.f[j++] = 1.6f * std::log2 (std::max (0.01f, r.length) / 0.01f) / 8.0f;
        r.f[j++] = 1.8f * std::log2 (std::max (50.0f, cen) / 50.0f) / 8.0f;
        r.f[j++] = 1.2f * std::sqrt (std::min (1.0f, flat));
        r.f[j++] = 1.2f * std::sqrt (low);
        r.f[j++] = 1.0f * std::sqrt (body);
        r.f[j++] = 0.8f * std::min (1.0f, attack / 0.05f);
        r.f[j++] = 1.2f * std::log2 (std::max (30.0f, peakHz) / 30.0f) / 5.7f;
        r.f[j++] = 0.0f;
        jassert (j == kFeat);
        for (auto& v : r.f) if (! std::isfinite (v)) v = 0;

        // picture of the first part of the sound
        const int shown = std::max (kPeaks, std::min (len, (int) ((r.length * 1.1f + 0.01f) * sr)));
        for (int p = 0; p < kPeaks; ++p)
        {
            float m = 0;
            for (int i = (int) ((juce::int64) shown * p / kPeaks); i < (int) ((juce::int64) shown * (p + 1) / kPeaks) && i < len; ++i) m = std::max (m, std::abs (s[i]));
            r.peaks[p] = (juce::uint8) juce::jlimit (0, 255, (int) (255.0f * m / top));
        }

        r.type = nameType >= 0 ? nameType : typeFromSound (low, body, cen, flat, peakHz, r.length);
        r.ok = true;
        return r;
    }

    static int typeFromSound (float low, float body, float cen, float flat, float peakHz, float len)
    {
        if (low + body > 0.6f && cen < 1500.0f)
        {
            if (len > 3.0f) return tOther;
            if (peakHz < 78.0f) return tKick;
            if (peakHz < 260.0f) return flat > 0.12f ? tSnare : tTom;
            return tPerc;
        }
        if (cen > 5500.0f && body > 0.03f && len > 0.08f) return tSnare;      // bright, but with a drum under it
        if (cen > 5500.0f) return len < 0.22f ? tHat : len < 0.9f ? tOpenHat : tCymbal;
        if (len < 0.07f) return tRim;
        if (flat > 0.05f && cen > 1200.0f) return low + body > 0.05f ? tSnare : tClap;
        return tPerc;
    }

private:
    static constexpr int N = 2048;
    juce::dsp::FFT fft;
    std::vector<float> window;
};
} // namespace pkit
