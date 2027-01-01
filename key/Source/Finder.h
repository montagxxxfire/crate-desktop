// Crate Key - works out the key from sound or from MIDI notes. Nothing here runs on the audio thread except push() and note(), which only pass things on.
#pragma once
#include <JuceHeader.h>
#include <array>
#include <complex>

namespace ckey
{
static const char* const kNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static const char* const kFlats[12] = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
struct Key { int root = 0; bool minor = true; bool operator== (const Key& o) const { return root == o.root && minor == o.minor; } };
// written the way a musician would write it: E flat major, not D sharp major
inline bool flats (Key k) { const int maj = k.minor ? (k.root + 3) % 12 : k.root; return maj == 5 || maj == 10 || maj == 3 || maj == 8 || maj == 1; }
inline juce::String noteOf (int pc, bool flat) { return (flat ? kFlats : kNames)[((pc % 12) + 12) % 12]; }
inline juce::String nameOf (Key k) { return noteOf (k.root, flats (k)); }
inline Key relative (Key k) { return k.minor ? Key { (k.root + 3) % 12, false } : Key { (k.root + 9) % 12, true }; }
// round the clock of fifths: neighbours mix well
inline juce::String wheelOf (Key k) { const int maj = k.minor ? (k.root + 3) % 12 : k.root; return juce::String ((maj * 7 + 7) % 12 + 1) + (k.minor ? "A" : "B"); }
inline std::array<bool, 12> scaleOf (Key k) { static const int M[7] = { 0, 2, 4, 5, 7, 9, 11 }, m[7] = { 0, 2, 3, 5, 7, 8, 10 }; std::array<bool, 12> s {}; for (int i = 0; i < 7; ++i) s[(size_t) ((k.root + (k.minor ? m : M)[i]) % 12)] = true; return s; }

struct Guess { Key key; float fit = 0; };
struct Result { std::array<float, 12> notes {}; std::array<Guess, 4> best {}; float sure = 0, cents = 0, heard = 0; bool any = false; };     // sure: 0 to 1. heard: seconds of music so far

class Finder
{
public:
    static constexpr int Order = 13, N = 1 << Order, Hop = N / 4; static constexpr double Rate = 11025;
    void prepare (double rate) { sr = rate; step = std::max (1, juce::roundToInt (rate / Rate)); low = rate / step; for (auto& b : lp) b = {}; acc = 0; count = 0; fifo.reset(); notes.reset(); clear(); }
    void clear() { chroma.fill (0); bass.fill (0); midi.fill (0); first.fill (0); start = 0; fill = 0; heard = 0; tuneRe = tuneIm = 0; window.fill (0.0f); wantClear = false; for (auto& h : on) h = 0; midiHeard = 0; }
    void forget() { wantClear = true; }
    std::atomic<float> memory { 45 };                    // seconds before old music counts for half. 0: never forgets

    // ---- the audio thread
    void push (const float* l, const float* r, int n)
    {
        const double k = std::tan (juce::MathConstants<double>::pi * 0.38 / step), norm = 1 / (1 + k * 1.41421356 + k * k);
        for (int i = 0; i < n; ++i)
        {
            double x = 0.5 * (l[i] + r[i]); for (auto& b : lp) { const double w = x - b.a * (2 * (k * k - 1) * norm) - b.b * ((1 - k * 1.41421356 + k * k) * norm); x = k * k * norm * (w + 2 * b.a + b.b); b.b = b.a; b.a = w; if (! (std::abs (b.a) < 1e12)) b = {}; }
            if (++count < step) continue; count = 0; int a, na, b, nb; fifo.prepareToWrite (1, a, na, b, nb); if (na > 0) { in[a] = (float) x; fifo.finishedWrite (1); }
        }
    }
    void note (int n, float vel, bool down) { int a, na, b, nb; notes.prepareToWrite (1, a, na, b, nb); if (na > 0) { evs[a] = { n, down ? vel : 0, juce::Time::getMillisecondCounterHiRes() }; notes.finishedWrite (1); } }

    // ---- a background thread. True when there's something new to show
    bool work()
    {
        if (wantClear.exchange (false)) { fifo.reset(); notes.reset(); clear(); return true; } bool fresh = false;
        while (notes.getNumReady() > 0) { int a, na, b, nb; notes.prepareToRead (1, a, na, b, nb); if (na > 0) { const auto e = evs[a]; notes.finishedRead (1); ring (e.ms); if (e.vel > 0) on[e.n & 127] = e.vel; else on[e.n & 127] = 0; fresh = true; } } bool held = false; for (auto h : on) held = held || h > 0; if (held) { ring (juce::Time::getMillisecondCounterHiRes()); fresh = true; }
        while (fifo.getNumReady() >= Hop) { int a, na, b, nb; fifo.prepareToRead (Hop, a, na, b, nb); std::copy (window.begin() + Hop, window.end(), window.begin()); std::copy (in + a, in + a + na, window.end() - Hop); std::copy (in + b, in + b + nb, window.end() - Hop + na); fifo.finishedRead (na + nb); frame(); fresh = true; }
        return fresh;
    }
    // a whole file at once
    void hear (const juce::AudioBuffer<float>& b, double rate) { prepare (rate); const float *l = b.getReadPointer (0), *r = b.getReadPointer (std::min (1, b.getNumChannels() - 1)); for (int i = 0; i < b.getNumSamples(); i += 4096) { push (l + i, r + i, std::min (4096, b.getNumSamples() - i)); work(); } }

    Result result() const
    {
        // Major and minor shapes: how much each note of a key usually turns up. From Ibrahim Shaath's study of dance music (KeyFinder, 2011)
        static const float M[12] = { 6.6f, 2.0f, 3.5f, 2.3f, 4.6f, 4.0f, 2.5f, 5.2f, 2.4f, 3.7f, 2.3f, 3.4f }, m[12] = { 6.5f, 2.7f, 3.5f, 5.4f, 2.6f, 3.5f, 2.5f, 5.2f, 4.0f, 2.7f, 4.3f, 3.2f };
        Result o; std::array<double, 12> c {}, bs {}; double t = 0, tb = 0; for (size_t i = 0; i < 12; ++i) { c[i] = chroma[i] + midi[i]; bs[i] = bass[i] + midi[i] * 0.4; t += c[i]; tb += bs[i]; } o.heard = (float) std::max (heard, midiHeard); if (t <= 1e-9 || o.heard < 0.7) return o; o.any = true; double top = 0; for (auto& x : c) { x /= t; top = std::max (top, x); } for (size_t i = 0; i < 12; ++i) { o.notes[i] = (float) (c[i] / top); bs[i] = tb > 0 ? bs[i] / tb : 0; }
        double tf = 0; for (auto x : first) tf += x; struct S { Key k; double v; }; std::array<S, 24> s; const double mean = 1.0 / 12; double sd = 0; for (auto x : c) sd += (x - mean) * (x - mean);
        for (int q = 0; q < 24; ++q) { const bool mi = q >= 12; const int r = q % 12; const float* P = mi ? m : M; double pm = 0, pp = 0, cp = 0; for (int i = 0; i < 12; ++i) pm += P[i] / 12; for (int i = 0; i < 12; ++i) { const double d = P[i] - pm; pp += d * d; cp += d * (c[(size_t) ((r + i) % 12)] - mean); } s[(size_t) q] = { { r, mi }, cp / std::sqrt (pp * sd + 1e-12) + 0.35 * bs[(size_t) r] + 0.08 * bs[(size_t) ((r + 7) % 12)] + (tf > 0 ? 0.16 * first[(size_t) r] / tf : 0) + 0.25 * (c[(size_t) ((r + (mi ? 3 : 4)) % 12)] - c[(size_t) ((r + (mi ? 4 : 3)) % 12)]) }; }
        std::sort (s.begin(), s.end(), [] (auto& a, auto& b) { return a.v > b.v; }); for (size_t i = 0; i < 4; ++i) o.best[i] = { s[i].k, (float) s[i].v };
        // sure: how well the best one fits, and how far ahead it is. The same notes read as major or minor are close relatives, so that one counts for less
        const bool kin = relative (s[0].k) == s[1].k; const double rival = s[1].v, clear = juce::jlimit (0.0, 1.0, (std::sqrt (sd) - 0.06) / 0.05); const double fit = juce::jlimit (0.0, 1.0, (s[0].v - 0.45) / 0.4), lead = juce::jlimit (0.0, 1.0, (s[0].v - rival) / (kin ? 0.3 : 0.16)), time = juce::jlimit (0.0, 1.0, o.heard / 6.0); o.sure = (float) (std::sqrt (fit * (0.25 + 0.75 * lead)) * (0.4 + 0.6 * time) * clear); if (clear <= 0) o.any = false; o.cents = heard > 1 ? (float) (std::atan2 (tuneIm, tuneRe) / juce::MathConstants<double>::twoPi * 100) : 0; return o;
    }
private:
    struct Bq { double a = 0, b = 0; }; struct Ev { int n; float vel; double ms; };
    void ring (double ms) { const double d = std::min (0.5, (ms - lastMs) / 1000); lastMs = ms; if (d <= 0) return; bool any = false; for (int n = 0; n < 128; ++n) if (on[n] > 0) { any = true; midi[(size_t) (n % 12)] += d * on[n] * 2 * (n < 52 ? 1.3 : 1); } if (any) { midiHeard += d; if (start < 1.2) { start += d; for (int n = 0; n < 128; ++n) if (on[n] > 0) { first[(size_t) (n % 12)] += d * on[n]; break; } } } }
    void frame()
    {
        fill = std::min (N, fill + Hop); double e = 0; for (float x : window) e += x * x; e /= N; loud = std::max (e, loud * 0.9985); if (e < 1e-7 || e < loud * 0.004) return;
        static const std::vector<float> win = [] { std::vector<float> w ((size_t) N); for (int i = 0; i < N; ++i) w[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / N); return w; }(); for (int i = 0; i < N; ++i) spec[(size_t) i] = window[(size_t) i] * win[(size_t) i]; std::fill (spec.begin() + N, spec.end(), 0.0f); fft.performFrequencyOnlyForwardTransform (spec.data(), true);
        const double bin = low / N; const int a = (int) (50 / bin), z = std::min (N / 2 - 2, (int) (2100 / bin)); double mx = 0; run[0] = 0; for (int i = 0; i < N / 2; ++i) run[(size_t) i + 1] = run[(size_t) i] + spec[(size_t) i]; for (int i = a; i < z; ++i) mx = std::max (mx, (double) spec[(size_t) i]); if (mx <= 0) return;
        std::array<double, 12> c {}, b {}; double tot = 0; const double tune = std::atan2 (tuneIm, tuneRe) / juce::MathConstants<double>::twoPi;
        for (int i = a; i < z; ++i)
        {
            const double v = spec[(size_t) i], p = spec[(size_t) i - 1], q = spec[(size_t) i + 1]; if (v <= p || v < q || v < mx * 0.012) continue; const int w = std::max (6, i / 8), i0 = std::max (1, i - w), i1 = std::min (N / 2 - 1, i + w); const double around = (run[(size_t) i1] - run[(size_t) i0]) / (i1 - i0); if (v < around * 2.2) continue;      // noise and drums have no peaks that stand out
            const double la = std::log (p + 1e-12), lb = std::log (v), lc = std::log (q + 1e-12), off = 0.5 * (la - lc) / (la - 2 * lb + lc), f = (i + juce::jlimit (-0.5, 0.5, off)) * bin, n = 69 + 12 * std::log2 (f / 440); const double weight = std::pow (v / mx, 0.6) * juce::jlimit (0.0, 1.0, (v / around - 2.2) / 4);
            if (f > 110) { const double ph = (n - std::floor (n)) * juce::MathConstants<double>::twoPi; tuneRe = tuneRe * 0.9998 + weight * std::cos (ph); tuneIm = tuneIm * 0.9998 + weight * std::sin (ph); } tot += weight;
            // a partial may belong to a lower note, so it also counts a little for the notes it could be the third or fifth partial of
            static const double H[5] = { 1, 0, 0.35, 0, 0.16 }; for (int h = 0; h < 5; ++h) { if (H[h] <= 0) continue; const double m = n - tune - 12 * std::log2 (h + 1.0); if (m < 26) continue; const int near = (int) std::floor (m + 0.5); const double d = m - near, g = std::exp (-d * d / 0.045); c[(size_t) (((near % 12) + 12) % 12)] += weight * H[h] * g; if (h == 0 && f < 190) b[(size_t) (((near % 12) + 12) % 12)] += weight * g; }
        }
        if (tot <= 0) return; double s = 0, sb = 0; for (auto x : c) s += x; for (auto x : b) sb += x; if (s <= 0) return; const double d = Hop / low, half = memory.load(), keep = half > 0 ? std::exp2 (-d / half) : 1, k = d * std::pow (std::min (1.0, e / (loud + 1e-12)), 0.25) * std::min (1.0, tot / 1.5); for (size_t i = 0; i < 12; ++i) { chroma[i] = chroma[i] * keep + c[i] / s * k; bass[i] = bass[i] * keep + (sb > 0 ? b[i] / sb * k : 0); } if (start < 1.2 && sb > 0) { start += d; for (size_t i = 0; i < 12; ++i) first[i] += b[i] / sb * d; } heard += d;
    }
    double sr = 44100, low = Rate, acc = 0, heard = 0, midiHeard = 0, lastMs = 0, loud = 1e-6, tuneRe = 0, tuneIm = 0; int step = 4, count = 0, fill = 0; Bq lp[3]; juce::AbstractFifo fifo { 1 << 17 }, notes { 512 }; float in[1 << 17] = {}; Ev evs[512] = {}; float on[128] = {}; std::array<float, N> window {}; std::vector<float> spec = std::vector<float> (2 * N); std::array<double, N / 2 + 1> run {}; std::array<double, 12> chroma {}, bass {}, midi {}, first {}; double start = 0; juce::dsp::FFT fft { Order }; std::atomic<bool> wantClear { false };
};
} // namespace ckey
