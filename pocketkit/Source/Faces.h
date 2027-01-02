// PocketKit - the faces: other ways to write the same steps. Plain C++17, no JUCE.
#pragma once
#include "DrumEngine.h"
#include "Genres.h"
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace pk
{
using Row = std::array<bool, 16>;

struct Ball { int s = 0, h = 4; float b = 1.0f; };                         // step, height, bounciness

struct Faces
{
    Row row[kNumVoices] {};
    bool lock[kNumVoices] {};
    float swing = 0.0f, mapX = 0.5f, mapY = 0.5f, busy = 0.5f;
    int genre = 5, take = 0;
    Ball bo[kNumVoices] = { { 0, 4, 1 }, { 4, 8, 1 }, { 12, 2, 0.7f }, { 0, 2, 1 }, { 2, 4, 1 }, { 10, 3, 0.66f }, { 3, 3, 1 }, { 7, 5, 0.8f } };
    std::string word = "Boots and cats and boots and cats and";
    bool set (int v, const Row& r) { if (lock[v]) return false; row[v] = r; return true; }
};

inline int hits (const Row& r) { int n = 0; for (bool b : r) n += b; return n; }
inline int firstHit (const Row& r) { for (int i = 0; i < 16; ++i) if (r[(size_t) i]) return i; return 0; }
inline Row turned (const Row& r, int by) { Row o {}; for (int i = 0; i < 16; ++i) o[(size_t) (((i + by) % 16 + 16) % 16)] = r[(size_t) i]; return o; }
inline Row even (int n, int turn = 0) { Row o {}; for (int i = 0; i < 16; ++i) o[(size_t) i] = n > 0 && (i * n) % 16 < n; return turned (o, turn); }

// ---- genre map
struct MapSpot { float x = 0, y = 0; };
inline float chance (char c) { return c == 'x' ? 1.0f : c >= '1' && c <= '9' ? (float) (c - '0') / 10.0f : 0.0f; }
inline const std::array<MapSpot, kNumGenres>& mapSpots()
{
    static const auto spots = []
    {
        std::array<MapSpot, kNumGenres> o;
        float bx[kNumGenres], by[kNumGenres];
        for (int i = 0; i < kNumGenres; ++i)
        {
            const auto& g = genreProfile (i);
            float off = 0, all = 0.01f;
            for (int t = 0; t < 3; ++t) for (int s = 0; s < 16; ++s)
            {
                const float k = chance (g.patterns[t][0][s]), sn = std::max (chance (g.patterns[t][1][s]), chance (g.patterns[t][2][s]));
                all += k + sn;
                off += (s % 4 ? k : 0.0f) + (s != 4 && s != 12 ? sn * 0.6f : 0.0f);
            }
            bx[i] = (g.bpm.lo + g.bpm.hi) / 2; by[i] = off / all;
        }
        auto rank = [] (const float* a, int i) { int r = 0; for (int j = 0; j < kNumGenres; ++j) if (a[j] < a[i] || (a[j] == a[i] && j < i)) ++r; return 0.09f + 0.82f * (float) r / (float) (kNumGenres - 1); };
        for (int i = 0; i < kNumGenres; ++i) o[(size_t) i] = { rank (bx, i), rank (by, i) };
        for (int it = 0; it < 160; ++it) for (auto& a : o) for (auto& b : o) if (&a != &b)
        {
            const float dx = (a.x - b.x) * 1.7f, dy = a.y - b.y, d = std::max (0.01f, std::hypot (dx, dy));
            if (d < 0.21f) { a.x += dx / d * (0.21f - d) * 0.04f; a.y += dy / d * (0.21f - d) * 0.07f; }
            a.x = std::clamp (a.x, 0.08f, 0.92f); a.y = std::clamp (a.y, 0.09f, 0.90f);
        }
        return o;
    }();
    return spots;
}
struct MapWeight { int g = 0; float w = 0; };
inline std::array<MapWeight, 4> mapWeights (float x, float y)
{
    const auto& S = mapSpots();
    std::array<std::pair<float, int>, kNumGenres> d;
    for (int i = 0; i < kNumGenres; ++i) d[(size_t) i] = { std::hypot ((S[(size_t) i].x - x) * 1.7f, S[(size_t) i].y - y), i };
    std::sort (d.begin(), d.end());
    std::array<MapWeight, 4> o; float t = 0;
    for (size_t i = 0; i < 4; ++i) { o[i] = { d[i].second, std::exp (-d[i].first * d[i].first / (2 * 0.11f * 0.11f)) + 1e-4f }; t += o[i].w; }
    for (auto& w : o) w.w /= t;
    return o;
}
inline float hash01 (uint32_t a, uint32_t b) { uint32_t h = a * 0x9E3779B1u ^ (b + 1) * 0x85EBCA77u; h ^= h >> 15; h *= 0xC2B2AE3Du; h ^= h >> 13; return (float) (h >> 8) / 16777216.0f; }
inline void writeMap (Faces& k)
{
    const auto W = mapWeights (k.mapX, k.mapY);
    for (int v = 0; v < kNumVoices; ++v)
    {
        Row r {};
        for (int s = 0; s < 16; ++s)
        {
            float p = 0;
            for (auto& w : W) p += w.w * chance (genreProfile (w.g).patterns[k.take % 3][v][s]);
            r[(size_t) s] = p > 0.62f - k.busy * 0.56f + (hash01 ((uint32_t) k.take, (uint32_t) (v * 16 + s)) - 0.5f) * 0.14f;
        }
        if (v == 0 && hits (r) == 0) r[0] = true;
        k.set (v, r);
    }
    k.swing = 0;
    for (auto& w : W) k.swing += w.w * (genreProfile (w.g).swing.lo + genreProfile (w.g).swing.hi) / 2;
    k.genre = W[0].g;
}

// ---- bounce
inline std::vector<std::pair<float, float>> bounces (const Ball& o)
{
    std::vector<std::pair<float, float>> L;
    float t = (float) o.s, g = (float) o.h;
    for (int n = 0; n < 40 && t < 15.6f; ++n) { L.push_back ({ t, g }); if (g < 0.5f) break; t += g; g *= o.b; }
    return L;
}
inline Row ballRow (const Ball& o) { Row r {}; for (auto& t : bounces (o)) { const int s = (int) std::floor (t.first + 0.5f); if (s < 16) r[(size_t) s] = true; } return r; }

// ---- words: the first sound of a syllable picks the drum, the way beatboxers do it
struct Syl { std::string t; int s = 0, v = 6; bool rest = false, end = false, shout = false; };
inline bool vowel (char c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'y'; }
inline int sylDrum (const std::string& t)
{
    auto is = [&] (const char* p) { return t.rfind (p, 0) == 0; };
    if (is ("b") || is ("m") || is ("gw")) return Kick;
    if (is ("sh") || is ("ch") || is ("s") || is ("z") || is ("f") || is ("v") || is ("th") || is ("ts")) return OpenHat;
    if (is ("c") || is ("k") || is ("q") || is ("x")) return Snare;
    if (is ("p")) return Clap;
    if (is ("t") || is ("j") || is ("h") || is ("wh")) return ClosedHat;
    if (is ("d") || is ("l") || is ("w") || is ("n")) return Tom;
    if (is ("g")) return Cowbell;
    return Rim;
}
inline std::vector<Syl> syllables (const std::string& text)
{
    std::vector<Syl> out;
    auto rest = [&] { Syl r; r.rest = true; out.push_back (r); };
    size_t i = 0;
    while (i < text.size())
    {
        while (i < text.size() && std::isspace ((unsigned char) text[i])) ++i;
        std::string raw, x;
        while (i < text.size() && ! std::isspace ((unsigned char) text[i])) raw += text[i++];
        if (raw.empty()) break;
        for (char c : raw) { const char l = (char) std::tolower ((unsigned char) c); if ((l >= 'a' && l <= 'z') || l == '\'') x += l; }
        const bool punct = std::string (",.;:?!-").find (raw.back()) != std::string::npos;
        if (x.empty()) { if (punct) rest(); continue; }
        std::vector<std::string> m;
        size_t p = 0;
        while (p < x.size())
        {
            size_t a = p;
            while (a < x.size() && ! vowel (x[a])) ++a;
            if (a >= x.size()) break;
            while (a < x.size() && vowel (x[a])) ++a;
            size_t e = a;
            while (e < x.size() && ! vowel (x[e])) ++e;
            if (e == x.size()) a = e; else if (e - a >= 2) ++a;
            m.push_back (x.substr (p, a - p));
            p = a;
        }
        if (m.empty()) m.push_back (x);
        if (m.size() > 1)
        {
            const auto& l = m.back();
            bool silent = l.back() == 'e' && ! (x.size() > 1 && x[x.size() - 2] == 'l');
            for (size_t j = 0; j + 1 < l.size(); ++j) if (vowel (l[j])) silent = false;
            if (silent) { m[m.size() - 2] += l; m.pop_back(); }
        }
        for (size_t j = 0; j < m.size(); ++j)
        {
            Syl s; s.t = m[j]; s.v = sylDrum (m[j]);
            const bool last = j + 1 == m.size();
            const char c = m[j].back();
            s.end = last && (c == 's' || c == 'z' || c == 'x' || (m[j].size() > 1 && m[j].substr (m[j].size() - 2) == "sh"));
            s.shout = last && raw.find ('!') != std::string::npos;
            out.push_back (s);
        }
        if (punct && raw.back() != '-') rest();
    }
    return out;
}
inline std::vector<Syl> wordPlan (const std::string& text)
{
    auto L = syllables (text);
    if (L.size() > 20) L.resize (20);
    while (! L.empty() && L.back().rest) L.pop_back();
    int said = 0; for (auto& s : L) said += ! s.rest;
    if (said > 16 || L.size() > 16) { std::vector<Syl> k; for (auto& s : L) if (! s.rest && k.size() < 16) k.push_back (s); L = k; }
    std::vector<Syl> out;
    const int n = (int) L.size(); int last = -1;
    for (int i = 0; i < n; ++i)
    {
        int s = std::max (last + 1, (int) std::floor ((float) i * 16.0f / (float) n + 0.5f));
        if (n < 3) s = i * 4;
        if (s > 15) break;
        last = s;
        if (L[(size_t) i].rest) continue;
        L[(size_t) i].s = s; out.push_back (L[(size_t) i]);
    }
    if (! out.empty() && out.back().s < 8 && out.size() < 9) { auto c = out; for (auto& s : c) { s.s += 8; out.push_back (s); } }
    return out;
}
inline void writeWords (Faces& k)
{
    const auto P = wordPlan (k.word);
    if (P.empty()) return;
    Row R[kNumVoices] {};
    for (auto& x : P) { R[x.v][(size_t) x.s] = true; if (x.end && x.s < 15) R[ClosedHat][(size_t) x.s + 1] = true; if (x.shout) R[Clap][(size_t) x.s] = true; }
    if (hits (R[Kick]) == 0) R[Kick][(size_t) P[0].s] = true;
    for (int v = 0; v < kNumVoices; ++v) k.set (v, R[v]);
}

// ---- jungle: ready cuts; each number is where in the bar the slice comes from
struct Cut { const char* name; int s[16]; };
inline const std::array<Cut, 8>& cuts()
{
    static const std::array<Cut, 8> c { {
        { "Straight", { 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 } }, { "Roller", { 0,1,2,3,4,5,6,7,2,3,2,3,12,13,14,15 } },
        { "Tumble", { 0,1,2,3,4,5,2,3,4,5,10,11,12,13,14,15 } }, { "Turnaround", { 0,1,2,3,4,5,10,11,4,5,10,11,4,5,12,13 } },
        { "Stepper", { 0,1,2,-1,4,5,6,7,10,-1,10,11,12,13,14,4 } }, { "Double snare", { 0,1,4,5,4,5,2,3,10,11,4,5,12,13,4,7 } },
        { "Kick push", { 0,0,2,3,4,5,10,11,0,1,10,11,12,13,14,15 } }, { "Edit", { 0,1,2,3,12,13,14,15,10,11,2,3,4,12,4,12 } } } };
    return c;
}
// ---- throw a face somewhere new
enum Face { Rings = 0, GenreMap, Bounce, Words, JungleFace, Tap, kNumFaces };
enum Move { Rush = 0, Drop, Stretch, Rewind, Ghosts, Gap, Stutter, kNumMoves };
inline const char* moveName (int m) { static const char* n[] = { "Snare rush", "Pitch drop", "Time-stretch", "Rewind", "Ghosts", "Drop-out", "Stutter" }; return n[m]; }
inline const char* moveHelp (int m)
{
    static const char* n[] = { "The last beat rolls up faster and faster", "The last beat falls away in pitch", "A snare ground out long and metallic", "The last beat played backwards",
                               "Quiet snares tucked between the hits", "Silence just before the next bar", "The first kick repeats" };
    return n[m];
}
inline const char* faceName (int f) { static const char* n[] = { "Rings", "Genre map", "Bounce", "Words", "Break Chop", "Tap" }; return n[f]; }
inline const std::array<const char*, 8>& sayings()
{
    static const std::array<const char*, 8> s { "Boots and cats and boots and cats and", "Tick tock, big clock", "Pick up the pocket kit", "Bring the bass back, bring it back",
        "Down by the docks at dusk", "Take a cookie, take a break", "Boom goes the kick, clap goes the crowd!", "Nobody gets out of here till six" };
    return s;
}
inline void inspire (Faces& k, int face, Rng& r)
{
    if (face == Rings)
    {
        const int K[8][2] = { { 2, 5 }, { 1, 3 }, { 0, 3 }, { 4, 11 }, { 1, 5 }, { 0, 5 }, { 2, 7 }, { 0, 5 } };
        for (int v = 0; v < 8; ++v) { const int n = K[v][0] + r.below (K[v][1] - K[v][0] + 1); k.set (v, even (n, v == 0 ? 0 : v < 3 ? 4 : r.below (4))); }
    }
    else if (face == GenreMap) { k.mapX = r.in ({ 0.1f, 0.9f }); k.mapY = r.in ({ 0.1f, 0.9f }); k.take = r.below (3); writeMap (k); }
    else if (face == Bounce)
    {
        for (int v = 0; v < 8; ++v)
        {
            if (k.lock[v]) continue;
            const bool roll = r.next01() < 0.35f;
            const int at[] = { 0, 4, 12, 0, 2, 8 + r.below (6), r.below (8), r.below (8) };
            k.bo[v] = { at[v], v == 3 ? 2 : roll ? 3 + r.below (3) : 2 + r.below (7), roll ? r.in ({ 0.6f, 0.8f }) : 1.0f };
            const bool skip = (v == 5 || v == 7 || (v == 2 && r.next01() < 0.5f)) && r.next01() < 0.5f;
            k.set (v, skip ? Row {} : ballRow (k.bo[v]));
        }
    }
    else if (face == Words) { std::string w; do w = sayings()[(size_t) r.below (8)]; while (w == k.word); k.word = w; writeWords (k); }
    else for (int v = 0; v < 8; ++v) { auto o = k.row[v]; for (int s = 0; s < 16; ++s) if (s % 4 && r.next01() < 0.12f) o[(size_t) s] = ! o[(size_t) s]; k.set (v, o); }
}
} // namespace pk
