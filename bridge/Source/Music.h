// Crate Bridge - chord progressions, bass and melody lines, and a small synth to play them.
// Framework-independent C++17 so it can be tested on its own.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace mus
{
constexpr double kTwoPi = 6.283185307179586;

inline const char* noteName (int pc)
{
    static const char* n[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return n[((pc % 12) + 12) % 12];
}

inline int keyIndex (const char* s)
{
    if (s == nullptr || *s == 0) return -1;
    static const int base[7] = { 9, 11, 0, 2, 4, 5, 7 };   // A B C D E F G
    const char c = (char) (s[0] & ~0x20);
    if (c < 'A' || c > 'G') return -1;
    int k = base[c - 'A'];
    if (s[1] == '#') ++k; else if (s[1] == 'b') --k;
    return (k + 12) % 12;
}

inline const int* scale (bool minor)
{
    static const int maj[7] = { 0, 2, 4, 5, 7, 9, 11 }, mnr[7] = { 0, 2, 3, 5, 7, 8, 10 };
    return minor ? mnr : maj;
}

// semitones above the key root for scale degree d (any integer, wraps into octaves)
inline int degreeSemis (bool minor, int d)
{
    const int o = (int) std::floor (d / 7.0);
    return scale (minor)[d - o * 7] + 12 * o;
}

struct Progression { const char* name; bool minor; int n; int deg[8]; };

inline const std::vector<Progression>& progressions()
{
    static const std::vector<Progression> p = {
        { "I - V - vi - IV  (pop)",        false, 4, { 0, 4, 5, 3 } },
        { "vi - IV - I - V  (anthem)",     false, 4, { 5, 3, 0, 4 } },
        { "I - vi - IV - V  (50s)",        false, 4, { 0, 5, 3, 4 } },
        { "ii - V - I - I  (jazz)",        false, 4, { 1, 4, 0, 0 } },
        { "IV - iii - ii - I  (neo soul)", false, 4, { 3, 2, 1, 0 } },
        { "I - IV - vi - V  (house)",      false, 4, { 0, 3, 5, 4 } },
        { "i - VI - III - VII  (epic)",    true,  4, { 0, 5, 2, 6 } },
        { "i - iv - v - i  (moody)",       true,  4, { 0, 3, 4, 0 } },
        { "i - VII - VI - VII  (dark)",    true,  4, { 0, 6, 5, 6 } },
        { "i - VI - iv - v  (trap)",       true,  4, { 0, 5, 3, 4 } },
        { "i - i - VI - v  (drill)",       true,  4, { 0, 0, 5, 4 } },
        { "i - iv - VII - III  (lo-fi)",   true,  4, { 0, 3, 6, 2 } },
        { "I - iii - vi - IV  (ballad)",   false, 4, { 0, 2, 5, 3 } },
        { "I - V - IV - V  (rock)",        false, 4, { 0, 4, 3, 4 } },
        { "ii - V - I - vi  (bossa)",      false, 4, { 1, 4, 0, 5 } },
        { "I - IV - I - V  (gospel)",      false, 4, { 0, 3, 0, 4 } },
        { "IV - V - iii - vi  (j-pop)",    false, 4, { 3, 4, 2, 5 } },
        { "i - v - VI - iv  (afro)",       true,  4, { 0, 4, 5, 3 } },
        { "i - III - VII - VI  (game)",    true,  4, { 0, 2, 6, 5 } },
        { "iv - v - i - i  (cinematic)",   true,  4, { 3, 4, 0, 0 } },
        { "i - VI - VII - i  (dnb)",       true,  4, { 0, 5, 6, 0 } },
        { "ii - v - i - i  (jazz minor)",  true,  4, { 1, 4, 0, 0 } },
    };
    return p;
}

struct Note { double start = 0, len = 1; int pitch = 60; float vel = 0.8f; int part = 0; };

struct Rng
{
    uint64_t s;
    explicit Rng (uint64_t seed) : s (seed ? seed : 0x9E3779B97F4A7C15ull) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t) (s >> 32); }
    float f() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
    int below (int n) { return n > 0 ? (int) (next() % (uint32_t) n) : 0; }
};

struct ChordParams
{
    int root = 0;            // key root, 0 = C
    bool minor = true;
    int prog = 6;            // index into progressions()
    int size = 4;            // 3 triads, 4 sevenths, 5 ninths
    int style = 0;           // 0 held, 1 pulses, 2 stabs, 3 arp
    bool chords = true, bass = true, melody = false;
    uint32_t melodySeed = 1;
    int barsPerChord = 1;
    int bassStyle = 0;       // 0 follows the chords, 1 roots, 2 8th pulse, 3 octaves, 4 walking, 5 syncopated, 6 808 holds
    int melStyle = 0;        // 0 hook, 1 arpeggio, 2 sparse & long, 3 call & answer, 4 pentatonic run
};

inline const char* bassStyleName (int i) { static const char* n[] = { "Bass: follows chords", "Roots", "8th pulse", "Octaves", "Walking", "Syncopated", "808 holds" }; return n[std::clamp (i, 0, 6)]; }
inline const char* melStyleName (int i) { static const char* n[] = { "Hook", "Arpeggio", "Sparse & long", "Call & answer", "Pentatonic run" }; return n[std::clamp (i, 0, 4)]; }

// The genres of Crate's Chords tab, each with the progressions, rhythm and parts it tends to use
struct ChordGenre { const char* name; bool minor; int size, style, bass, mel; int progs[4]; };
inline const std::vector<ChordGenre>& chordGenres()
{
    static const std::vector<ChordGenre> g = {
        { "Trap",       true,  3, 0, 6, 0, { 9, 6, 10, 7 } },
        { "R&B",        false, 5, 0, 1, 2, { 4, 3, 12, 1 } },
        { "Jazz",       false, 5, 2, 4, 0, { 3, 14, 4, 16 } },
        { "Lo-fi",      true,  4, 0, 1, 2, { 11, 7, 21, 6 } },
        { "Cinematic",  true,  3, 0, 1, 2, { 19, 6, 8, 18 } },
        { "Gospel",     false, 5, 1, 3, 0, { 15, 4, 0, 1 } },
        { "House",      false, 4, 2, 2, 1, { 5, 0, 1, 12 } },
        { "Afrobeats",  true,  4, 2, 5, 0, { 17, 6, 9, 11 } },
        { "Drill",      true,  3, 0, 6, 3, { 10, 9, 7, 8 } },
        { "Bossa",      false, 5, 2, 4, 2, { 14, 3, 12, 4 } },
        { "Game",       true,  3, 3, 3, 1, { 18, 6, 8, 7 } },
        { "DnB/Jungle", true,  4, 0, 1, 2, { 20, 6, 8, 11 } },
    };
    return g;
}

// the notes of one chord as semitones above the key root (unvoiced)
inline std::vector<int> chordTones (bool minor, int degree, int size)
{
    std::vector<int> t;
    for (int i = 0; i < size; ++i) t.push_back (degreeSemis (minor, degree + 2 * i));
    return t;
}

// put a chord's pitch classes near the previous voicing (smooth voice leading)
inline std::vector<int> voice (const std::vector<int>& tones, int keyRoot, const std::vector<int>& prev)
{
    const int n = (int) tones.size();
    std::vector<int> best;
    double bestScore = 1e9;
    double centre = 64.0;
    if (! prev.empty()) { centre = 0; for (int p : prev) centre += p; centre /= prev.size(); }
    for (int inv = 0; inv < n; ++inv)
        for (int oct = 3; oct <= 6; ++oct)
        {
            std::vector<int> v;
            int base = 12 * oct + keyRoot;
            for (int i = 0; i < n; ++i)
            {
                int p = base + tones[(i + inv) % n] % 12 + (tones[(i + inv) % n] >= 12 ? 12 : 0);
                while (! v.empty() && p <= v.back()) p += 12;
                v.push_back (p);
            }
            if (v.front() < 52 || v.back() > 84) continue;
            double c = 0; for (int p : v) c += p; c /= n;
            const double score = std::abs (c - centre) + (v.back() - v.front()) * 0.15;
            if (score < bestScore) { bestScore = score; best = v; }
        }
    if (best.empty()) for (int t : tones) best.push_back (60 + keyRoot % 12 + t);
    return best;
}

// The whole part: chords, a bass line and (optionally) a melody, in beats.
inline std::vector<Note> generate (const ChordParams& cp, double& totalBeats)
{
    const auto& pr = progressions()[(size_t) std::clamp (cp.prog, 0, (int) progressions().size() - 1)];
    const bool minor = pr.minor;
    std::vector<Note> out;
    std::vector<int> prev;
    const double barBeats = 4.0 * cp.barsPerChord;
    totalBeats = pr.n * barBeats;
    Rng mr (cp.melodySeed * 2654435761u + 7);
    int melPrev = 72 + cp.root % 12;

    for (int c = 0; c < pr.n; ++c)
    {
        const double t0 = c * barBeats;
        const auto tones = chordTones (minor, pr.deg[c], std::clamp (cp.size, 3, 5));
        const auto v = voice (tones, cp.root, prev);
        prev = v;
        int bassNote = 36 + (cp.root + degreeSemis (minor, pr.deg[c])) % 12;
        if (bassNote > 45) bassNote -= 12;
        const int fifth = bassNote + 7;

        for (int bar = 0; bar < cp.barsPerChord; ++bar)
        {
            const double b0 = t0 + bar * 4.0;
            if (cp.chords)
            {
                if (cp.style == 0)
                {
                    if (bar == 0) for (int p : v) out.push_back ({ b0, barBeats - 0.05, p, 0.72f, 0 });
                }
                else if (cp.style == 1)
                    for (int k = 0; k < 8; ++k) for (int p : v) out.push_back ({ b0 + k * 0.5, 0.42, p, k % 2 ? 0.55f : 0.75f, 0 });
                else if (cp.style == 2)
                {
                    static const double st[] = { 0.0, 0.75, 1.5, 2.5, 3.25 };
                    for (double s : st) for (int p : v) out.push_back ({ b0 + s, 0.3, p, s == 0.0 ? 0.8f : 0.62f, 0 });
                }
                else
                {
                    std::vector<int> arp = v;
                    arp.push_back (v.front() + 12);
                    for (int k = 0; k < 16; ++k)
                    {
                        const int idx = k % (int) (2 * arp.size() - 2);
                        const int a = idx < (int) arp.size() ? idx : (int) (2 * arp.size() - 2) - idx;
                        out.push_back ({ b0 + k * 0.25, 0.24, arp[(size_t) a], k % 4 == 0 ? 0.78f : 0.6f, 0 });
                    }
                }
            }
            const int bs = cp.bassStyle;
            if (cp.bass && bs > 0)
            {
                if (bs == 1) out.push_back ({ b0, 3.8, bassNote, 0.85f, 1 });
                else if (bs == 2) for (int k = 0; k < 8; ++k) out.push_back ({ b0 + k * 0.5, 0.42, bassNote, k % 2 ? 0.7f : 0.85f, 1 });
                else if (bs == 3) for (int k = 0; k < 8; ++k) out.push_back ({ b0 + k * 0.5, 0.42, k % 2 ? bassNote + 12 : bassNote, 0.8f, 1 });
                else if (bs == 4)
                {   // walking: root, a scale step, the fifth, then a step towards the next chord
                    const int nextDeg = pr.deg[(c + (bar + 1 >= cp.barsPerChord ? 1 : 0)) % pr.n];
                    int nextRoot = 36 + (cp.root + degreeSemis (minor, nextDeg)) % 12; if (nextRoot > 45) nextRoot -= 12;
                    const int third = bassNote + (degreeSemis (minor, pr.deg[c] + 2) - degreeSemis (minor, pr.deg[c]));
                    const int walk[4] = { bassNote, third, fifth, nextRoot + (nextRoot > fifth ? -1 : 1) };
                    for (int k = 0; k < 4; ++k) out.push_back ({ b0 + k, 0.9, walk[k], k ? 0.72f : 0.85f, 1 });
                }
                else if (bs == 5)
                {
                    static const double st[] = { 0.0, 0.75, 1.5, 2.25, 3.0, 3.5 };
                    for (int i = 0; i < 6; ++i) out.push_back ({ b0 + st[i], 0.45, i == 4 ? fifth : bassNote, i ? 0.75f : 0.88f, 1 });
                }
                else { out.push_back ({ b0, 2.9, bassNote, 0.9f, 1 }); out.push_back ({ b0 + 3.0, 0.9, bassNote + (bar % 2 ? 12 : 0), 0.75f, 1 }); }
            }
            else if (cp.bass)
            {
                if (cp.style == 0) { out.push_back ({ b0, 2.4, bassNote, 0.85f, 1 }); out.push_back ({ b0 + 2.5, 1.4, bassNote, 0.7f, 1 }); }
                else if (cp.style == 1) for (int k = 0; k < 8; ++k) out.push_back ({ b0 + k * 0.5, 0.4, k % 2 ? bassNote + 12 : bassNote, 0.8f, 1 });
                else if (cp.style == 2)
                {
                    static const double st[] = { 0.0, 0.75, 1.75, 2.5, 3.0 };
                    for (int i = 0; i < 5; ++i) out.push_back ({ b0 + st[i], i == 2 ? 0.7 : 0.6, i == 3 ? fifth : bassNote, 0.82f, 1 });
                }
                else for (int k = 0; k < 4; ++k) out.push_back ({ b0 + k, 0.9, k == 2 ? fifth : bassNote, 0.8f, 1 });
            }
            if (cp.melody && cp.melStyle == 1)
            {   // arpeggio up and down the chord, an octave up
                std::vector<int> a; for (int p : v) a.push_back (p + 12);
                const int n2 = (int) a.size();
                for (int k = 0; k < 8; ++k) { const int idx = k % (2 * n2 - 2); const int j = idx < n2 ? idx : 2 * n2 - 2 - idx; out.push_back ({ b0 + k * 0.5, 0.45, std::min (88, a[(size_t) j]), k % 2 ? 0.62f : 0.78f, 2 }); }
            }
            else if (cp.melody && cp.melStyle == 2)
            {   // two long notes a bar, on chord tones
                for (int k = 0; k < 2; ++k) { int t = v[(size_t) mr.below ((int) v.size())] + 12; while (t > 84) t -= 12; out.push_back ({ b0 + k * 2.0 + (k ? 0.5 : 0.0), k ? 1.4 : 1.9, t, 0.7f, 2 }); melPrev = t; }
            }
            else if (cp.melody && cp.melStyle == 4)
            {   // pentatonic run that climbs then falls
                static const int pentMin[5] = { 0, 3, 5, 7, 10 }, pentMaj[5] = { 0, 2, 4, 7, 9 };
                const int* pt = minor ? pentMin : pentMaj;
                const int base = 72 + cp.root % 12 - (cp.root % 12 > 6 ? 12 : 0);
                const int startIdx = mr.below (4);
                for (int k = 0; k < 8; ++k) { const int i2 = startIdx + (k < 5 ? k : 9 - k); out.push_back ({ b0 + k * 0.5, 0.45, base + pt[i2 % 5] + 12 * (i2 / 5), k % 2 ? 0.65f : 0.8f, 2 }); }
            }
            else if (cp.melody && cp.melStyle == 3 && bar % 2 == 1)
            {   // call & answer: every other bar answers the last with a short reply lower down
                for (int k = 0; k < 3; ++k) { const int t = std::max (64, melPrev - 2 * (k + 1)); out.push_back ({ b0 + 2.0 + k * 0.5, 0.45, t, 0.66f, 2 }); }
            }
            else if (cp.melody)
            {
                static const char* rh[] = { "x..x..x.x...x...", "x...x.x...x.x...", "..x.x..x..x.x...", "x.x...x.x.x.....", "x......xx...x.x." };
                const char* r = rh[mr.below (5)];
                for (int s = 0; s < 16; ++s)
                {
                    if (r[s] != 'x') continue;
                    int len = 1; while (s + len < 16 && r[s + len] == '.') ++len;
                    const bool strong = s % 4 == 0;
                    int target;
                    if (strong || mr.f() < 0.5f)
                    {   // a chord tone near the last note
                        int best = melPrev, bd = 99;
                        for (int p : v) for (int o = -24; o <= 24; o += 12)
                        {
                            const int q = p + o;
                            if (q < 67 || q > 86) continue;
                            const int d = std::abs (q - melPrev) + (q == melPrev ? 3 : 0) + mr.below (3);
                            if (d < bd) { bd = d; best = q; }
                        }
                        target = best;
                    }
                    else
                    {   // a step up or down the scale
                        const int dir = mr.f() < 0.5f ? -1 : 1;
                        target = melPrev;
                        for (int k = 1; k <= 2; ++k)
                        {
                            const int q = melPrev + dir * k;
                            const int pc = ((q - cp.root) % 12 + 12) % 12;
                            bool inScale = false; for (int i = 0; i < 7; ++i) if (scale (minor)[i] == pc) inScale = true;
                            if (inScale && q >= 67 && q <= 86) { target = q; break; }
                        }
                    }
                    melPrev = target;
                    out.push_back ({ b0 + s * 0.25, std::min (len, 6) * 0.25 - 0.03, target, strong ? 0.8f : 0.66f, 2 });
                }
            }
        }
    }
    return out;
}


/* ---------- drum fills ---------- */
struct FStep { float v = 0.0f; int roll = 1; int pitch = 0; };

inline const char* fillName (int t)
{
    static const char* n[] = { "Snare roll", "Build-up", "Triplets", "Stutter", "Tom run down", "Tom run up", "Flams", "Broken", "Gap and hit", "Surprise me" };
    return n[std::clamp (t, 0, 9)];
}
constexpr int kNumFills = 10;

// Writes a fill of len steps (16ths) into out. intensity 0..1 sets how busy it gets.
inline void makeFill (int type, int len, float intensity, uint32_t seed, FStep* out)
{
    Rng r (seed * 2246822519u + 3);
    if (type == 9) type = r.below (9);
    const float k = std::clamp (intensity, 0.0f, 1.0f);
    for (int i = 0; i < len; ++i) out[i] = {};
    for (int i = 0; i < len; ++i)
    {
        const float t = len > 1 ? (float) i / (float) (len - 1) : 1.0f;   // 0 at the start of the fill, 1 at the end
        auto& s = out[i];
        switch (type)
        {
            case 0:   // roll that tightens and gets louder
                s.v = 0.35f + 0.6f * t;
                if (t > 0.5f) s.roll = t > 0.85f ? 2 + (int) std::round (2 * k) : 1 + (int) std::round (k);
                if (t < 0.5f && i % 2 == 1 && r.f() > k) s.v = 0;
                break;
            case 1:   // quarters, then 8ths, then 16ths
            {
                const int every = t < 0.34f ? 4 : t < 0.67f ? 2 : 1;
                if (i % every == 0) s.v = 0.5f + 0.5f * t;
                if (t > 0.9f && k > 0.5f) s.roll = 2;
                break;
            }
            case 2:   // triplet feel: rolls of three on every other step
                if (i % 2 == 0) { s.v = 0.6f + 0.35f * t; s.roll = 3; }
                else if (k > 0.6f) s.v = 0.3f;
                break;
            case 3:   // stutter on one hit, then accents
                if (t < 0.75f) { s.v = 0.7f; s.roll = k > 0.5f ? 4 : 2; }
                else s.v = 1.0f;
                break;
            case 4: case 5:   // toms rolling down or up
            {
                const int span = 5 + (int) (7 * k);
                const float p = type == 4 ? 1.0f - t : t;
                if (i % (k > 0.5f ? 1 : 2) == 0 || i == len - 1) { s.v = 0.7f + 0.25f * t; s.pitch = (int) std::round ((p - 0.5f) * 2.0f * span); }
                break;
            }
            case 6:   // flams on the 8ths
                if (i % 2 == 0) { s.v = i % 4 == 0 ? 0.95f : 0.7f; s.roll = 2; }
                break;
            case 7:   // broken, syncopated
                if (r.f() < 0.3f + 0.5f * k || i == len - 1) { s.v = r.f() < 0.3f ? 0.4f : 0.85f; if (r.f() < 0.25f * k) s.roll = 2 + r.below (3); }
                break;
            case 8:   // silence, then one big hit
                if (i == len - 1) s.v = 1.0f;
                else if (k > 0.5f && i == len - 2) s.v = 0.5f;
                break;
        }
    }
}


/* ---------- time-stretch and pitch-shift, for loops ----------
   The same engine as Crate's. The sound is split at its attacks; each attack plays untouched at its own speed, and only what
   rings after it is stretched, with a phase-locked spectrum so tones stay solid. Nothing before an attack smears into it. */
class StretchFFT
{
public:
    explicit StretchFFT (int size) : n (size), c ((size_t) size / 2), s ((size_t) size / 2), rv ((size_t) size)
    {
        for (int i = 0; i < n / 2; ++i) { c[(size_t) i] = std::cos (kTwoPi * i / n); s[(size_t) i] = -std::sin (kTwoPi * i / n); }
        int lg = 0; while ((1 << lg) < n) ++lg;
        for (int i = 0; i < n; ++i) { int r = 0; for (int b = 0; b < lg; ++b) if ((i >> b) & 1) r |= 1 << (lg - 1 - b); rv[(size_t) i] = r; }
    }
    void run (std::vector<double>& re, std::vector<double>& im) const
    {
        for (int i = 0; i < n; ++i) { const int j = rv[(size_t) i]; if (i < j) { std::swap (re[(size_t) i], re[(size_t) j]); std::swap (im[(size_t) i], im[(size_t) j]); } }
        for (int h = 1, st = n >> 1; h < n; h <<= 1, st >>= 1)
            for (int i = 0; i < n; i += h << 1)
                for (int k = 0, q = 0; k < h; ++k, q += st)
                {
                    const size_t a = (size_t) (i + k), b = a + (size_t) h;
                    const double wr = c[(size_t) q], wi = s[(size_t) q], tr = re[b] * wr - im[b] * wi, ti = re[b] * wi + im[b] * wr;
                    re[b] = re[a] - tr; im[b] = im[a] - ti; re[a] += tr; im[a] += ti;
                }
    }
private:
    int n; std::vector<double> c, s; std::vector<int> rv;
};

// where attacks begin: a jump in level or brightness within a few milliseconds
inline std::vector<int> stretchOnsets (const std::vector<float>& x, double sr)
{
    std::vector<int> on;
    const int H = (int) std::lround (sr * 0.003), nf = (int) x.size() / std::max (1, H);
    if (nf < 12) return on;
    std::vector<double> e ((size_t) nf), d ((size_t) nf), r ((size_t) nf, 0.0);
    double pk = 0, pd = 0, pv = 0;
    for (int f = 0; f < nf; ++f)
    {
        double a = 0, h = 0;
        for (int i = f * H; i < (f + 1) * H; ++i) { const double v = x[(size_t) i], q = v - pv; pv = v; a += v * v; h += q * q; }
        e[(size_t) f] = a / H; d[(size_t) f] = h / H; pk = std::max (pk, e[(size_t) f]); pd = std::max (pd, d[(size_t) f]);
    }
    const double fe = pk * 3e-4 + 1e-12, fd = pd * 3e-4 + 1e-12;
    for (int f = 1; f < nf - 2; ++f)
    {
        double a = 0, b = 0; int n = 0;
        for (int k = std::max (0, f - 5); k < f; ++k) { a += e[(size_t) k]; b += d[(size_t) k]; ++n; }
        const double u = (e[(size_t) f] + e[(size_t) f + 1] + e[(size_t) f + 2]) / 3, v = (d[(size_t) f] + d[(size_t) f + 1] + d[(size_t) f + 2]) / 3;
        r[(size_t) f] = std::max (std::log ((u + fe) / (a / n + fe)), std::log ((v + fd) / (b / n + fd)));
    }
    int last = -99;
    for (int f = 1; f < nf - 2; ++f)
    {
        if (r[(size_t) f] < 1.4 || f - last < 14) continue;
        int m = f;
        for (int k = f; k < std::min (nf - 2, f + 5); ++k) if (r[(size_t) k] > r[(size_t) m]) m = k;
        const int i0 = std::max (0, (m - 1) * H), i1 = std::min ((int) x.size(), (m + 4) * H);
        double pre = 0, top = 0;
        for (int i = std::max (0, i0 - 2 * H); i < i0; ++i) pre = std::max (pre, (double) std::abs (x[(size_t) i]));
        for (int i = i0; i < i1; ++i) top = std::max (top, (double) std::abs (x[(size_t) i]));
        const double th = top > pre * 1.3 ? pre + (top - pre) * 0.12 : top * 0.5;
        int at = i0;
        while (at < i1 && std::abs (x[(size_t) at]) < th) ++at;
        on.push_back (at); last = m; f = m;
    }
    return on;
}

// ch: one or two channels of the same length. drum: hits only move, they are never squeezed
inline std::vector<std::vector<float>> stretchChannels (const std::vector<std::vector<float>>& ch, int outLen, double sr, bool drum)
{
    const int n = (int) ch[0].size(), nc = (int) ch.size();
    std::vector<std::vector<float>> out ((size_t) nc, std::vector<float> ((size_t) std::max (1, outLen), 0.0f));
    if (n < 4096 || outLen < 64 || std::abs (n - outLen) < 3)
    {
        for (int c = 0; c < nc; ++c) for (int i = 0; i < outLen && i < n; ++i) out[(size_t) c][(size_t) i] = ch[(size_t) c][(size_t) i];
        return out;
    }
    const double q = (double) outLen / n;
    const auto& L = ch[0]; const bool st2 = nc > 1; const auto& R = ch[st2 ? 1u : 0u];
    double dot = 0;
    if (st2) for (int i = 0; i < n; i += 7) dot += L[(size_t) i] * R[(size_t) i];
    const double sg = dot < 0 ? -1.0 : 1.0;
    std::vector<float> mid ((size_t) n);
    for (int i = 0; i < n; ++i) mid[(size_t) i] = st2 ? (float) ((L[(size_t) i] + sg * R[(size_t) i]) * 0.5) : L[(size_t) i];
    const int F = (int) std::lround (sr * 0.006), F2 = F >> 1, PRE = F2 + (int) std::lround (sr * 0.001);
    std::vector<int> cut { 0 };
    for (int a : stretchOnsets (mid, sr)) { a -= PRE; if (a > sr * 0.02 && a < n - sr * 0.01) cut.push_back (a); }
    cut.push_back (n);
    double fa = 0, fb = 0;
    for (int i = 0; i < std::min (n, (int) (sr * 0.03)); ++i) fa = std::max (fa, (double) std::abs (mid[(size_t) i]));
    for (int i = 0; i < n; i += 3) fb = std::max (fb, (double) std::abs (mid[(size_t) i]));
    const bool atk0 = fa > fb * 0.25;
    const int N = drum ? 2048 : 4096, H = N >> 2, K = N / 2, G = (int) cut.size() - 1;
    const StretchFFT fft (N);
    using V = std::vector<double>;
    V w ((size_t) N), zr ((size_t) N), zi ((size_t) N), ar ((size_t) N), ai ((size_t) N), pr ((size_t) K + 1), pi ((size_t) K + 1), mr ((size_t) K + 1), mi ((size_t) K + 1), mg ((size_t) K + 1), rr ((size_t) K + 1), ri ((size_t) K + 1);
    for (int i = 0; i < N; ++i) w[(size_t) i] = 0.5 - 0.5 * std::cos (kTwoPi * i / N);
    auto src = [&] (int c, int i) -> float { return i >= 0 && i < n ? ch[(size_t) c][(size_t) i] : 0.0f; };
    for (int g = 0; g < G; ++g)
    {
        const bool lastSeg = g == G - 1;
        const int S = cut[(size_t) g], E = cut[(size_t) g + 1];
        const int o0 = g ? (int) std::lround ((S + PRE) * q) - PRE : 0, o1 = lastSeg ? outLen : (int) std::lround ((E + PRE) * q) - PRE, lS = E - S, lO = o1 - o0;
        if (lO < 2) continue;
        const int a0 = g ? S - F2 : S, e0 = lastSeg ? n : E + F2, b0 = std::max (0, g ? o0 - F2 : o0), b1 = lastSeg ? o1 : std::min (outLen, o1 + F2);
        auto put = [&] (int c, int i, double v)
        {
            double k = 1;
            if (g && i < o0 + F2) k = (double) (i - (o0 - F2)) / F;
            if (! lastSeg && i > o1 - F2) k *= std::max (0.0, (double) (o1 + F2 - i) / F);
            out[(size_t) c][(size_t) i] += (float) (v * k);
        };
        if (std::abs (lO - lS) < 3) { for (int c = 0; c < nc; ++c) for (int i = b0; i < b1; ++i) put (c, i, src (c, S + i - o0)); continue; }
        if (drum && lO < lS)
        {   // squeezed drums: hits sit closer together at their own speed, and the tail rings under the next one
            const int T = ! lastSeg ? std::min ((int) std::lround (sr * 0.07), lS - lO - F2) : 0, z1 = T > F2 ? std::min (outLen, o1 + T) : b1;
            for (int c = 0; c < nc; ++c)
                for (int i = b0; i < z1; ++i)
                {
                    const double v = src (c, S + i - o0);
                    if (T <= F2) { put (c, i, v); continue; }
                    double k = 1;
                    if (g && i < o0 + F2) k = (double) (i - (o0 - F2)) / F;
                    if (i > o1 - F2) { const double z = (double) (o1 + T - i) / (T + F2); k *= z * z; }
                    out[(size_t) c][(size_t) i] += (float) (v * k);
                }
            continue;
        }
        const double h = (g || atk0) ? std::min ({ lS * 0.5, lO * 0.5, sr * (drum ? 0.055 : 0.04) }) : 0.0, sl = (lS - h) / (lO - h);
        const int len = b1 - b0;
        std::vector<std::vector<float>> acc ((size_t) nc, std::vector<float> ((size_t) len, 0.0f));
        std::vector<float> nm ((size_t) len, 0.0f);
        bool first = true;
        for (int t = -H; t < lO + F2 + H; t += H)
        {
            const int p = S + (int) std::lround (t < h ? (double) t : h + (t - h) * sl) - K, o = o0 + t - K - b0;
            for (int i = 0; i < N; ++i) { const int j = p + i; const bool in = j >= a0 && j < e0 && j >= 0 && j < n; zr[(size_t) i] = in ? L[(size_t) j] * w[(size_t) i] : 0; zi[(size_t) i] = in && st2 ? R[(size_t) j] * w[(size_t) i] : 0; }
            fft.run (zr, zi);
            for (int k = 0; k <= K; ++k)
            {
                const size_t kk = (size_t) k, m = (size_t) ((N - k) % N);
                const double lr = (zr[kk] + zr[m]) / 2, li = (zi[kk] - zi[m]) / 2, r1 = (zi[kk] + zi[m]) / 2, i1 = (zr[m] - zr[kk]) / 2;
                mr[kk] = lr + sg * r1; mi[kk] = li + sg * i1; mg[kk] = lr * lr + li * li + r1 * r1 + i1 * i1;
            }
            if (first) { std::fill (rr.begin(), rr.end(), 1.0); std::fill (ri.begin(), ri.end(), 0.0); first = false; }
            else if (t > h - H)
            {
                for (int i = 0; i < N; ++i) { const int j = p - H + i; const bool in = j >= a0 && j < e0 && j >= 0 && j < n; ar[(size_t) i] = in ? (L[(size_t) j] + (st2 ? sg * R[(size_t) j] : 0.0)) * w[(size_t) i] : 0; ai[(size_t) i] = 0; }
                fft.run (ar, ai);
                int stp = 0, pk = -1;
                auto setR = [&] (int k, int a, int b)
                {
                    const size_t kk = (size_t) k;
                    const double xr = pr[kk] * ar[kk] + pi[kk] * ai[kk], xi = pi[kk] * ar[kk] - pr[kk] * ai[kk], m = std::hypot (xr, xi), cr = m > 1e-14 ? xr / m : 1, ci = m > 1e-14 ? xi / m : 0;
                    for (int z = a; z < b; ++z) { rr[(size_t) z] = cr; ri[(size_t) z] = ci; }
                };
                for (int k = 2; k < K - 1; ++k)
                {
                    const double* M = mg.data() + k;
                    if (! (M[0] > M[-1] && M[0] >= M[1] && M[0] > M[-2] && M[0] >= M[2])) continue;
                    if (pk >= 0) { int v = pk; for (int z = pk + 1; z < k; ++z) if (mg[(size_t) z] < mg[(size_t) v]) v = z; setR (pk, stp, v); stp = v; }
                    pk = k;
                }
                if (pk >= 0) setR (pk, stp, K + 1); else { std::fill (rr.begin(), rr.end(), 1.0); std::fill (ri.begin(), ri.end(), 0.0); }
            }
            for (int k = 0; k <= K; ++k)
            {
                const size_t kk = (size_t) k, m = (size_t) ((N - k) % N);
                const double cs = rr[kk], sn = ri[kk];
                pr[kk] = mr[kk] * cs - mi[kk] * sn; pi[kk] = mr[kk] * sn + mi[kk] * cs;
                if (k == 0 || k == K) continue;
                double a = zr[kk], b = zi[kk]; zr[kk] = a * cs - b * sn; zi[kk] = a * sn + b * cs;
                a = zr[m]; b = zi[m]; zr[m] = a * cs + b * sn; zi[m] = b * cs - a * sn;
            }
            for (int i = 0; i < N; ++i) zi[(size_t) i] = -zi[(size_t) i];
            fft.run (zr, zi);
            for (int i = 0; i < N; ++i)
            {
                const int j = o + i;
                if (j < 0 || j >= len) continue;
                acc[0][(size_t) j] += (float) (zr[(size_t) i] / N * w[(size_t) i]);
                if (st2) acc[1][(size_t) j] -= (float) (zi[(size_t) i] / N * w[(size_t) i]);
                nm[(size_t) j] += (float) (w[(size_t) i] * w[(size_t) i]);
            }
        }
        for (int c = 0; c < nc; ++c) for (int i = 0; i < len; ++i) if (nm[(size_t) i] > 1e-3f) put (c, b0 + i, acc[(size_t) c][(size_t) i] / nm[(size_t) i]);
    }
    return out;
}

// stretches b to outLen samples without changing its pitch. Left and right share every decision, so the image holds still
template <class Buf> inline void stretchBuffer (Buf& b, int outLen, double sr, bool drum = false)
{
    const int n = b.getNumSamples(), nc = std::min (2, b.getNumChannels());
    if (n == 0 || std::abs (outLen - n) <= 1) return;
    std::vector<std::vector<float>> ch;
    for (int c = 0; c < nc; ++c) ch.emplace_back (b.getReadPointer (c), b.getReadPointer (c) + n);
    const auto y = stretchChannels (ch, outLen, sr, drum);
    Buf t (b.getNumChannels(), outLen);
    for (int c = 0; c < b.getNumChannels(); ++c) t.copyFrom (c, 0, y[(size_t) std::min (c, nc - 1)].data(), std::min (outLen, (int) y[0].size()));
    b = std::move (t);
}
// moves b by semis without changing its length: resample, then stretch back
template <class Buf> inline void pitchBuffer (Buf& b, double semis, double sr, bool drum = false)
{
    if (std::abs (semis) < 0.01 || b.getNumSamples() == 0) return;
    const int n = b.getNumSamples(), nc = std::min (2, b.getNumChannels());
    const double r = std::pow (2.0, semis / 12.0);
    const int mid = std::max (1, (int) std::lround (n / r));
    std::vector<std::vector<float>> ch;
    for (int c = 0; c < nc; ++c)
    {
        const float* x = b.getReadPointer (c);
        std::vector<float> s ((size_t) mid);
        for (int i = 0; i < mid; ++i) { const double t = i * r; const int j = (int) t; const float f = (float) (t - j), a = j < n ? x[j] : 0.0f, d = j + 1 < n ? x[j + 1] : a; s[(size_t) i] = a + (d - a) * f; }
        ch.push_back (std::move (s));
    }
    const auto y = stretchChannels (ch, n, sr, drum);
    for (int c = 0; c < b.getNumChannels(); ++c) b.copyFrom (c, 0, y[(size_t) std::min (c, nc - 1)].data(), std::min (n, (int) y[0].size()));
}
// 87 and 174 are the same recording: count a loop at half or double when that is nearer the session, so it isn't stretched for nothing
inline double foldBeats (double beats, double natBpm, double sessionBpm)
{
    if (beats <= 0.0 || natBpm <= 0.0 || sessionBpm <= 0.0) return beats;
    const double r = sessionBpm / natBpm;
    if (r >= 0.667 && r <= 1.5) return beats;
    double best = 1.0, bd = 1e9;
    for (double o : { 1.0, 0.5, 2.0 })
    {
        const double v = natBpm * o;
        if (o != 1.0 && (v < 40.0 || v > 220.0)) continue;
        const double d = std::abs (std::log (sessionBpm / v));
        if (d < bd - 1e-6) { bd = d; best = o; }
    }
    return std::max (1.0, std::round (beats * best));
}

// The relative-key rule Crate uses: a minor sound in a major key goes to the relative minor and the other way round.
// Single-note one-shots go to the key's root. Returns semitones, -6..+6.
inline int semisToKey (int soundRoot, bool soundMajor, bool soundIsNote, int keyRoot, bool keyMajor)
{
    if (soundRoot < 0 || keyRoot < 0) return 0;
    int t = keyRoot;
    if (! soundIsNote && soundMajor != keyMajor) t = (t + (keyMajor ? -3 : 3) + 12) % 12;
    int d = ((t - soundRoot) % 12 + 12) % 12;
    return d > 6 ? d - 12 : d;
}

/* ---------- synth ---------- */
enum Voice { Keys = 0, Pad, Pluck, Bass, Bell };

inline const char* voiceName (int v)
{
    static const char* n[] = { "Electric piano", "Warm pad", "Pluck", "Bass", "Bell" };
    return n[std::clamp (v, 0, 4)];
}

inline double mtof (double m) { return 440.0 * std::pow (2.0, (m - 69.0) / 12.0); }

// Renders one note into L/R (length total), wrapping past the end so a loop is seamless.
inline void renderNote (float* L, float* R, int total, double sr, int start, int len, int midi, float vel, int voice, float pan = 0.0f)
{
    if (total <= 0 || len <= 0) return;
    const double f = mtof (midi);
    double att = 0.004, rel = 0.12;
    if (voice == Pad) { att = 0.25; rel = 0.6; }
    if (voice == Bass) { att = 0.003; rel = 0.06; }
    if (voice == Bell) rel = 0.8;
    if (voice == Pluck) rel = 0.15;
    const int relN = (int) (rel * sr);
    const int n = std::min (len + relN, total);
    const float gl = (float) std::cos ((pan + 1.0) * kTwoPi / 8.0) * 1.414f, gr = (float) std::sin ((pan + 1.0) * kTwoPi / 8.0) * 1.414f;
    double ph = 0, ph2 = 0, ph3 = 0, lp = 0, lp2 = 0;
    uint32_t seed = (uint32_t) (midi * 7919 + start);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr;
        double env = t < att ? t / att : 1.0;
        if (i >= len) env *= std::max (0.0, 1.0 - (double) (i - len) / std::max (1, relN));
        double s = 0;
        switch (voice)
        {
            case Keys:
            {
                const double idx = 1.6 * std::exp (-t * 6.0) + 0.25;
                const double mod = std::sin (kTwoPi * ph2) * idx;
                s = std::sin (kTwoPi * ph + mod) * std::exp (-t * 1.1) * 0.55 + std::sin (kTwoPi * ph * 2.0) * 0.06 * std::exp (-t * 8.0);
                ph2 += f / sr;
                break;
            }
            case Pad:
            {
                const double a = 2.0 * (ph - std::floor (ph + 0.5)), b = 2.0 * (ph2 - std::floor (ph2 + 0.5)), c = 2.0 * (ph3 - std::floor (ph3 + 0.5));
                const double raw = (a + b + c) / 3.0;
                const double k = 1.0 - std::exp (-kTwoPi * (900.0 + 500.0 * std::sin (t * 0.7)) / sr);
                lp += (raw - lp) * k; lp2 += (lp - lp2) * k;
                s = lp2 * 0.55;
                ph2 += f * 1.006 / sr; ph3 += f * 0.995 / sr;
                break;
            }
            case Pluck:
            {
                const double raw = 2.0 * (ph - std::floor (ph + 0.5));
                const double cut = 400.0 + 5000.0 * std::exp (-t * 14.0);
                const double k = 1.0 - std::exp (-kTwoPi * cut / sr);
                lp += (raw - lp) * k;
                s = lp * std::exp (-t * 3.5) * 0.6;
                break;
            }
            case Bass:
            {
                const double sub = std::sin (kTwoPi * ph);
                const double tri = 1.0 - 4.0 * std::abs (ph2 - std::floor (ph2 + 0.5));
                s = std::tanh ((sub * 0.9 + tri * 0.25) * 1.6) * 0.62;
                ph2 += f / sr;
                break;
            }
            default:
            {
                s = (std::sin (kTwoPi * ph) * 0.5 + std::sin (kTwoPi * ph * 3.01) * 0.18 * std::exp (-t * 6.0)) * std::exp (-t * 2.2);
                seed = seed * 1664525u + 1013904223u;
                break;
            }
        }
        ph += f / sr;
        if (ph > 1e6) { ph -= std::floor (ph); ph2 -= std::floor (ph2); ph3 -= std::floor (ph3); }
        const float v = (float) (s * env) * vel;
        const int at = (start + i) % total;
        L[at] += v * gl;
        R[at] += v * gr;
    }
}

// Plays a recorded sound at a new pitch (ratio), same wrap rules.
inline void renderSampleNote (float* L, float* R, int total, const float* srcL, const float* srcR, int srcLen,
                              int start, int len, double ratio, float vel, int relN)
{
    if (total <= 0 || srcLen < 2) return;
    const int n = std::min (len + relN, total);
    double pos = 0;
    for (int i = 0; i < n; ++i)
    {
        const int j = (int) pos;
        if (j >= srcLen - 1) break;
        const float fr = (float) (pos - j);
        float env = i < 32 ? i / 32.0f : 1.0f;
        if (i >= len) env *= std::max (0.0f, 1.0f - (float) (i - len) / (float) std::max (1, relN));
        const int at = (start + i) % total;
        L[at] += (srcL[j] + (srcL[j + 1] - srcL[j]) * fr) * env * vel;
        R[at] += (srcR[j] + (srcR[j + 1] - srcR[j]) * fr) * env * vel;
        pos += ratio;
    }
}
} // namespace mus
