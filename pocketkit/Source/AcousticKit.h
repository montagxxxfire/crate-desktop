// PocketKit - an acoustic drum kit worked out from how drums behave, and the room, mics, tape and sampler it goes through.
//   Skins ring at the modes of a round membrane; a drum's two heads share the air between them, which splits the lowest
//   modes into pairs. Harder hits are brighter (the stick touches for less time) and bend the pitch as the head tightens.
//   Snare wires only rattle while the lower head moves. Cymbals are a few hundred modes, the high ones arriving late.
#pragma once
#include <JuceHeader.h>
#include "Make.h"

namespace pkit
{
// ---- everything you can set -----------------------------------------------------------------------------
enum DrummerTab { tabPlayer, tabKick, tabSnare, tabCymbals, tabToms, tabMics, tabRecord, kNumTabs };
enum DP { dBusy, dGhosts, dFills, dVary, dCrash, dSwing, dLoose, dBehind, dDynamics, dGhostLev,
          dKSize, dKTune, dKDamp, dKBeater, dKRing, dKLevel,
          dSTune, dSDepth, dSDamp, dSWires, dSTight, dSShell, dSRim, dSLevel,
          dHSize, dHOpen, dHBright, dHLevel, dRSize, dRPing, dCSize, dCLength, dCLevel,
          dTTune, dTDamp, dTSymp, dTLevel,
          dMClose, dMOver, dMRoom, dMSize, dMCrush, dMBleed, dMWidth,
          dRTempo, dRTape, dRComp, dRSampler, dRVinyl, dRLow, dRTone, kNumDP };
struct DrummerParam { const char* id; const char* name; float lo, hi, def; const char* unit; int tab; const char* tip; };
inline const DrummerParam* drummerParams()
{
    static const DrummerParam p[kNumDP] = {
        { "busy", "Busy", 0, 1, 0.5f, "%", tabPlayer, "How much the kick and hats fill in. Plays a new take of the same idea" }, { "ghosts", "Ghost notes", 0, 1, 0.6f, "%", tabPlayer, "Quiet snare strokes between the backbeats. Plays a new take of the same idea" }, { "fills", "Fills", 0, 1, 0.5f, "%", tabPlayer, "How far the last bar breaks away. Plays a new take of the same idea" }, { "vary", "Variation", 0, 1, 0.5f, "%", tabPlayer, "How different each bar is. Plays a new take of the same idea" }, { "crash", "Crashes", 0, 1, 0.4f, "%", tabPlayer, "Plays a new take of the same idea" },
        { "swing", "Swing", 0, 0.5f, 0.06f, "sw", tabPlayer, "" }, { "loose", "Looseness", 0, 1, 0.4f, "%", tabPlayer, "Timing that drifts like a person's: the whole kit together, then each limb" }, { "behind", "Behind", -15, 15, 2, "ms", tabPlayer, "Snare late (+) or early (-)" }, { "dyn", "Dynamics", 0, 1, 0.65f, "%", tabPlayer, "How far apart loud and soft hits are" }, { "glev", "Ghost level", 0, 1, 0.5f, "%", tabPlayer, "" },
        { "ksize", "Size", 16, 26, 20, "in", tabKick, "" }, { "ktune", "Tuning", -7, 7, 0, "st", tabKick, "" }, { "kdamp", "Damping", 0, 1, 0.55f, "%", tabKick, "Blankets in the drum" }, { "kbeat", "Beater", 0, 1, 0.45f, "%", tabKick, "Soft felt to hard wood" }, { "kring", "Front head", 0, 1, 0.35f, "%", tabKick, "" }, { "klev", "Level", 0, 1, 0.7f, "%", tabKick, "" },
        { "stune", "Tuning", 150, 360, 215, "Hz", tabSnare, "" }, { "sdepth", "Depth", 3.5f, 8, 5.5f, "in", tabSnare, "Shallow cracks, deep thuds" }, { "sdamp", "Damping", 0, 1, 0.3f, "%", tabSnare, "" }, { "swires", "Wires", 0, 1, 0.6f, "%", tabSnare, "" }, { "stight", "Wire tension", 0, 1, 0.5f, "%", tabSnare, "Loose wires buzz for longer" }, { "sshell", "Shell", 0, 1, 0.3f, "%", tabSnare, "Wood to metal" }, { "srim", "Rim crack", 0, 1, 0.35f, "%", tabSnare, "How much the loud hits catch the rim" }, { "slev", "Level", 0, 1, 0.7f, "%", tabSnare, "" },
        { "hsize", "Hat size", 12, 16, 14, "in", tabCymbals, "" }, { "hopen", "Hat looseness", 0, 1, 0.12f, "%", tabCymbals, "How tightly the foot holds the hats" }, { "hbright", "Brightness", 0, 1, 0.5f, "%", tabCymbals, "" }, { "hlev", "Hats", 0, 1, 0.5f, "%", tabCymbals, "" }, { "rsize", "Ride size", 18, 24, 20, "in", tabCymbals, "" }, { "rping", "Ride ping", 0, 1, 0.5f, "%", tabCymbals, "Wash to stick" }, { "csize", "Crash size", 14, 20, 17, "in", tabCymbals, "" }, { "clen", "Length", 0, 1, 0.5f, "%", tabCymbals, "" }, { "clev", "Ride and crash", 0, 1, 0.5f, "%", tabCymbals, "" },
        { "ttune", "Tuning", -7, 7, 0, "st", tabToms, "" }, { "tdamp", "Damping", 0, 1, 0.35f, "%", tabToms, "" }, { "tsymp", "Sympathy", 0, 1, 0.4f, "%", tabToms, "Toms ring along with the snare, and the snare's wires buzz with the kick" }, { "tlev", "Level", 0, 1, 0.6f, "%", tabToms, "" },
        { "mclose", "Close", 0, 1, 0.6f, "%", tabMics, "" }, { "mover", "Overheads", 0, 1, 0.65f, "%", tabMics, "" }, { "mroom", "Room", 0, 1, 0.4f, "%", tabMics, "" }, { "msize", "Room size", 0, 1, 0.35f, "%", tabMics, "" }, { "mcrush", "Room crush", 0, 1, 0.5f, "%", tabMics, "Squash the room mics so they breathe between hits" }, { "mbleed", "Bleed", 0, 1, 0.45f, "%", tabMics, "Every mic hears every drum" }, { "mwidth", "Width", 0, 1, 0.35f, "%", tabMics, "0 is one mic in front of the kit" },
        { "rtempo", "Recorded at", 80, 176, 136, "bpm", tabRecord, "The tempo the drummer played at. Sped up to the song like a record, so a slower take ends up higher: the jungle sound" }, { "rtape", "Tape", 0, 1, 0.4f, "%", tabRecord, "" }, { "rcomp", "Squash", 0, 1, 0.5f, "%", tabRecord, "" }, { "rsamp", "Old sampler", 0, 1, 0.3f, "%", tabRecord, "Fewer bits and a lower rate" }, { "rvinyl", "Vinyl", 0, 1, 0.15f, "%", tabRecord, "" }, { "rlow", "Low cut", 20, 300, 35, "Hz", tabRecord, "" }, { "rtone", "Tone", 0, 1, 0.5f, "%", tabRecord, "Dark to bright" } };
    return p;
}

// ---- modes ----------------------------------------------------------------------------------------------
class ModeBank
{
public:
    void add (float hz, float amp, float t60, float phase) { if (hz > 20 && hz < 20500 && std::abs (amp) > 1.0e-6f) m.push_back ({ hz, amp, std::max (0.003f, t60), phase }); }
    // adds the ringing to x; eight modes at a time, as rotating vectors
    void render (Mono& x)
    {
        std::sort (m.begin(), m.end(), [] (const M& a, const M& b) { return a.t > b.t; });
        const float sr = (float) kMakeRate;
        for (size_t i = 0; i < m.size(); i += 8)
        {
            alignas (32) float re[8] {}, im[8] {}, c[8] {}, s[8] {}; float longest = 0;
            for (size_t k = 0; k < 8 && i + k < m.size(); ++k) { const auto& q = m[i + k]; const float w = pk::kTwoPi * q.f / sr, r = std::exp (-6.9078f / (q.t * sr)); re[k] = q.a * std::cos (q.p); im[k] = q.a * std::sin (q.p); c[k] = r * std::cos (w); s[k] = r * std::sin (w); longest = std::max (longest, q.t); }
            const int n = std::min ((int) x.size(), (int) (longest * 1.5f * sr));
            for (int j = 0; j < n; ++j)
            {
                float sum = 0; alignas (32) float a[8];
                for (int k = 0; k < 8; ++k) { sum += im[k]; a[k] = re[k] * c[k] - im[k] * s[k]; im[k] = re[k] * s[k] + im[k] * c[k]; re[k] = a[k]; }
                x[(size_t) j] += sum;
            }
        }
    }
private:
    struct M { float f, a, t, p; }; std::vector<M> m;
};
// J_m(x), by its integral: how much a hit at some spot on the skin wakes each mode
inline float bessel (int m, float x) { float s = 0; constexpr int N = 40; for (int i = 0; i < N; ++i) { const float t = juce::MathConstants<float>::pi * ((float) i + 0.5f) / (float) N; s += std::cos ((float) m * t - x * std::sin (t)); } return s / (float) N; }
struct SkinMode { int m; float z; };      // zeros of the Bessel functions
inline const std::vector<SkinMode>& skinModes()
{
    static const std::vector<SkinMode> v = { { 0, 2.4048f }, { 1, 3.8317f }, { 2, 5.1356f }, { 0, 5.5201f }, { 3, 6.3802f }, { 1, 7.0156f }, { 4, 7.5883f }, { 2, 8.4172f }, { 0, 8.6537f }, { 5, 8.7715f }, { 3, 9.7610f }, { 6, 9.9361f }, { 1, 10.1735f }, { 4, 11.0647f }, { 7, 11.0864f }, { 2, 11.6198f }, { 0, 11.7915f }, { 8, 12.2251f }, { 5, 12.3386f }, { 3, 13.0152f }, { 1, 13.3237f }, { 6, 13.5893f }, { 4, 14.3725f }, { 2, 14.7960f }, { 0, 14.9309f }, { 5, 15.7002f }, { 3, 16.2235f }, { 1, 16.4706f } };
    return v;
}
// frequencies all start sharp by 'amount' and settle, as a tightened skin does
inline void bendPitch (Mono& x, float amount, float seconds)
{
    if (amount < 0.002f) return; Mono y (x.size()); const double sr = kMakeRate; for (size_t i = 0; i < y.size(); ++i) { const double t = i / sr, p = (t + amount * seconds * (1 - std::exp (-t / seconds))) * sr; const size_t j = (size_t) p; if (j + 1 < x.size()) y[i] = x[j] + (x[j + 1] - x[j]) * (float) (p - (double) j); } x.swap (y);
}
struct SkinHit { float hz, t60, damp, contactMs, spot, split, bend, bendSec; };
inline void addSkin (Mono& x, const SkinHit& h, float gain, pk::Rng& r)
{
    ModeBank b; const float ang = r.next01() * 6.283f; int k = 0;
    for (auto& q : skinModes())
    {
        const float ratio = q.z / 2.4048f, f = h.hz * (1 + (ratio - 1) * (0.93f + 0.07f * std::min (1.0f, (float) k / 10))) * (1 + (r.next01() - 0.5f) * 0.006f);
        const float strike = bessel (q.m, q.z * h.spot), soft = std::exp (-std::pow (f * h.contactMs * 0.001f * 1.1f, 2.0f)), a = gain * strike * soft * (q.m == 0 ? 1.0f : 0.55f + 0.45f * std::cos ((float) q.m * ang)) * std::pow (ratio, 0.35f);
        // the lowest modes push the most air, so they die first; damping eats the top
        const float t = h.t60 * (k == 0 ? 0.6f : 1.0f) / (1 + h.damp * 2.6f * std::pow (ratio - 1, 1.15f)) / (1 + std::pow (f / 5200.0f, 2.0f)), ph = (r.next01() - 0.5f) * 0.5f;
        if (q.m <= 1 && k < 2 && h.split > 1) { b.add (f, a, t, ph); b.add (f * (k == 0 ? h.split : 1 + (h.split - 1) * 0.42f), a * (k == 0 ? 0.62f : 0.45f), t * 0.8f, ph + 0.4f); }
        else b.add (f, a, t, ph);
        ++k;
    }
    Mono y (x.size(), 0.0f); b.render (y); bendPitch (y, h.bend, h.bendSec); for (size_t i = 0; i < x.size(); ++i) x[i] += y[i];
}

enum Piece { pcKick, pcSnare, pcRimshot, pcStick, pcHat, pcOpen, pcPedal, pcRide, pcBell, pcCrash, pcTomHi, pcTomLo, kNumPieces };
// one hit, peak 1. 'take' makes every stroke its own
inline Mono pieceHit (int piece, float vel, const float* p, juce::uint32 seed, int take)
{
    pk::Rng who ((juce::uint64) seed * 977 + (juce::uint64) (piece == pcRimshot || piece == pcStick ? pcSnare : piece == pcOpen || piece == pcPedal ? pcHat : piece == pcBell ? pcRide : piece) * 31 + 7), r ((juce::uint64) seed * 6364136223846793005ull + (juce::uint64) (take * 131 + piece * 7919 + 17)); const float sr = (float) kMakeRate; vel = juce::jlimit (0.05f, 1.0f, vel);
    auto len = [&] (float s) { return Mono ((size_t) (s * sr), 0.0f); }; pk::Noise nz; nz.s = r.nextU32() | 1u; Mono x;
    auto hiss = [&] (float hz, float q, float g, float t60, float at = 0) { pk::Biquad bp; bp.set (pk::Biquad::BandPass, std::min (hz, 17000.0f), q, sr); const float c = std::exp (-6.9078f / (t60 * sr)); float e = g; const int a = (int) (at * sr); for (int i = a; i < (int) x.size() && e > 1.0e-5f; ++i) { x[(size_t) i] += bp.process (nz.next()) * e * 2.2f; e *= c; } };
    switch (piece)
    {
        case pcKick:
        {
            x = len (0.75f); const float hz = 58.0f * std::pow (20.0f / p[dKSize], 0.85f) * std::pow (2.0f, p[dKTune] / 12), beat = p[dKBeater], d = p[dKDamp];
            addSkin (x, { hz, 0.75f - 0.5f * d, 0.7f + 2.6f * d, 3.4f - 2.3f * beat - 0.7f * vel, 0.10f + 0.1f * r.next01(), 1.52f + 0.2f * p[dKRing], 0.10f + 0.22f * vel, 0.028f }, 1.0f, r);
            if (p[dKRing] > 0.02f) addSkin (x, { hz * 1.31f, 0.3f + 0.7f * p[dKRing] * (1 - 0.6f * d), 1.5f, 5.0f, 0.2f, 1, 0.05f, 0.03f }, 0.32f * p[dKRing], r);
            hiss (1700 + 2300 * beat, 0.8f, (0.35f + 1.3f * beat) * vel * vel, 0.02f); hiss (3600 + 1500 * beat, 0.6f, (0.1f + 0.6f * beat) * vel * vel, 0.009f); hiss (420, 0.7f, 0.4f * vel, 0.045f); break;
        }
        case pcSnare: case pcRimshot:
        {
            const float tight = p[dSTight], wires = p[dSWires], shell = p[dSShell], d = p[dSDamp]; x = len (0.55f + 0.25f * (1 - d)); const bool rim = piece == pcRimshot; const float hz = p[dSTune] * (1 + (who.next01() - 0.5f) * 0.02f), deep = (p[dSDepth] - 3.5f) / 4.5f;
            Mono body (x.size(), 0.0f); addSkin (body, { hz * (1 - 0.06f * deep), 0.34f - 0.2f * d + 0.1f * deep, 0.9f + 1.6f * d, 0.62f - 0.36f * vel - (rim ? 0.1f : 0.0f), (vel < 0.4f ? 0.5f : 0.22f) + 0.18f * r.next01(), 1.83f - 0.25f * deep, 0.02f + 0.055f * vel, 0.018f }, 1.0f, r);
            normalise (body, 1.0f);
            // the shell
            ModeBank sh; const float cr = (rim ? 0.75f : 0.0f) + p[dSRim] * std::max (0.0f, vel - 0.65f) * 1.3f; for (int k = 0; k < 9; ++k) sh.add ((560.0f + 610.0f * (float) k + 220 * who.next01()) * (1 + 0.3f * shell), (0.05f * shell + 0.13f * cr) / (1 + 0.16f * (float) k), 0.03f + 0.25f * shell * (0.4f + who.next01()), r.next01()); sh.render (body);
            // wires: noise that only sounds while the lower head is moving them, one-sidedly
            Mono w (x.size(), 0.0f); pk::Biquad f[4]; const float fc[4] = { 1500, 2900, 4700, 7600 }, fg[4] = { 0.9f + 0.4f * deep, 1.0f, 0.62f + 0.2f * vel, 0.2f + 0.25f * vel }; for (int k = 0; k < 4; ++k) f[k].set (pk::Biquad::BandPass, fc[k] * (0.9f + 0.2f * who.next01()) * (0.85f + 0.3f * tight), 0.75f, sr);
            float env = 0, slow = 0; const float rel = std::exp (-6.9078f / ((0.11f + 0.34f * (1 - tight)) * (0.75f + 0.25f * vel) * sr)), at = 1 - std::exp (-1 / (0.0012f * sr)); 
            for (size_t i = 0; i < w.size(); ++i) { const float head = body[i]; const float push = std::abs (head); env = std::max (env * rel, push * 0.0f + (i < 900 ? 1.0f - std::exp (-(float) i / 60.0f) : 0.0f)); slow += (env - slow) * at; const float n = nz.next(); float y = 0; for (int k = 0; k < 4; ++k) y += f[k].process (n) * fg[k]; w[i] = y * slow * (0.62f + 0.38f * std::max (0.0f, head) * 1.6f); }
            normalise (w, 1.0f); const float wg = wires * (vel < 0.45f ? 1.1f : 0.72f), bg = rim ? 1.0f : 0.9f; for (size_t i = 0; i < x.size(); ++i) x[i] = body[i] * bg + w[i] * wg;
            hiss (3800 + 2500 * vel, 0.7f, (0.25f + 0.35f * vel) * (rim ? 1.7f : 1.0f), 0.007f); if (cr > 0.05f) hiss (2100, 1.4f, cr * 0.8f, 0.014f); break;
        }
        case pcStick: { x = len (0.25f); ModeBank b; const float f = 1500 + 500 * who.next01(); b.add (f, 1, 0.07f, 0); b.add (f * 1.52f, 0.6f, 0.05f, 0.3f); b.add (f * 2.63f, 0.4f, 0.03f, 0.6f); b.add (p[dSTune] * 1.02f, 0.28f, 0.12f, 0.1f); b.add (p[dSTune] * 1.85f, 0.2f, 0.09f, 0.1f); b.render (x); hiss (4200, 0.8f, 0.5f, 0.008f); hiss (5200, 0.6f, 0.10f * p[dSWires], 0.09f); break; }
        case pcHat: case pcOpen: case pcPedal:
        {
            const float loose = piece == pcOpen ? 0.62f + 0.3f * p[dHOpen] : p[dHOpen], t = piece == pcPedal ? 0.055f : 0.05f + 0.09f * loose + (piece == pcOpen ? 0.55f : 0.0f), br = p[dHBright]; x = len (piece == pcOpen ? 1.1f : 0.3f); const float base = 330.0f * 14.0f / p[dHSize];
            ModeBank b; for (int k = 0; k < 120; ++k) { const float u = ((float) k + who.next01()) / 120, f = base * std::pow (15500.0f / base, std::pow (u, 0.72f)), g = std::pow (f / 6000.0f, 0.75f + 0.5f * br) / (1 + std::pow (f / (7600.0f + 5200 * br), 3.0f)) * (0.4f + 0.6f * who.next01()) * (0.75f + 0.5f * r.next01()) * std::exp (-f * 0.00005f * (1 - vel)); b.add (f, g, t * (0.5f + who.next01()) * (piece == pcOpen ? std::pow (3000.0f / std::max (900.0f, f), 0.3f) : 1.0f), r.next01() * 6.28f); } b.render (x); normalise (x, 1.0f);
            const float chat = piece == pcPedal ? 0.35f : 0.55f; hiss (7200 + 3200 * br, 0.5f, chat, t * 0.9f); hiss (10500, 0.6f, 0.25f + 0.3f * vel, piece == pcPedal ? 0.03f : 0.012f);
            if (piece == pcPedal) { for (int i = 0; i < 260 && i < (int) x.size(); ++i) x[(size_t) i] *= (float) i / 260; }
            if (loose > 0.25f) { float ph = 0; const float hz = 90 + 60 * r.next01(); for (size_t i = 0; i < x.size(); ++i) { ph += hz / sr; if (ph > 1) ph -= 1; x[i] *= 1 - 0.35f * loose * (ph < 0.5f ? ph * 2 : 2 - ph * 2) * std::exp (-(float) i / (0.12f * sr)); } }
            pk::Biquad hp; hp.set (pk::Biquad::HighPass, 420, 0.7f, sr); for (auto& s : x) s = hp.process (s); break;
        }
        case pcRide: case pcBell: case pcCrash:
        {
            const bool crash = piece == pcCrash, bell = piece == pcBell; const float size = crash ? p[dCSize] : p[dRSize], ln = 0.5f + p[dCLength], secs = (crash ? 1.5f : 1.3f) * ln, br = p[dHBright]; x = len (secs * 1.25f); const float base = (crash ? 210.0f : 190.0f) * 18 / size; const int N = crash ? 170 : 130;
            ModeBank b;
            for (int k = 0; k < N; ++k)
            {
                const float u = ((float) k + who.next01()) / (float) N, f = base * std::pow ((crash ? 15000.0f : 12500.0f) / base, std::pow (u, 0.62f)), wob = who.next01();
                float g = std::pow (f / 3000.0f, crash ? 0.55f : 0.5f) / (1 + std::pow (f / (8500.0f + 5000 * br), 2.5f)) / (1 + std::pow ((crash ? 900.0f : 700.0f) / f, 2.0f)) * (0.3f + 0.7f * wob) * (0.7f + 0.6f * r.next01()); if (! crash) g *= 0.35f + 0.65f * (1 - p[dRPing]);
                if (bell && f > 600 && f < 3800) g *= 3.5f; const float t = secs * (0.45f + 0.8f * who.next01()) * std::pow (1800.0f / std::max (500.0f, f), 0.32f), ph = r.next01() * 6.283f; b.add (f, g, t, ph);
                if (f > 2500) b.add (f, -g * (crash ? 0.92f : 0.75f), 0.02f + (crash ? 0.10f : 0.05f) * f / 9000 * (1.3f - 0.6f * vel), ph);      // the top builds up after the hit
            }
            if (! crash) for (int k = 0; k < 7; ++k) b.add ((bell ? 780.0f : 2900.0f) * (1 + 0.29f * (float) k + 0.1f * who.next01()), (bell ? 2.4f : 1.3f + 1.6f * p[dRPing]) / (1 + 0.3f * (float) k), (bell ? 0.9f : 0.28f) * ln, r.next01());
            b.render (x); normalise (x, 1.0f); hiss (crash ? 5200.0f : 7800.0f, 0.5f, crash ? 0.5f : 0.35f + 0.3f * p[dRPing], crash ? 0.16f : 0.012f); break;
        }
        default:
        {
            const bool lo = piece == pcTomLo; x = len (1.0f); const float hz = (lo ? 84.0f : 142.0f) * std::pow (2.0f, p[dTTune] / 12), d = p[dTDamp];
            addSkin (x, { hz, 1.15f - 0.8f * d, 0.6f + 1.8f * d, 0.95f - 0.45f * vel, 0.25f + 0.2f * r.next01(), 1.62f, 0.04f + 0.09f * vel, 0.05f }, 1, r); hiss (2800, 0.7f, 0.18f * vel, 0.012f);
        }
    }
    normalise (x, 1.0f); fadeEnds (x, kMakeRate); return x;
}

// ---- compression, kept seamless round a loop ----
inline void squash (juce::AudioBuffer<float>& b, float amount, float attackMs, float releaseMs, bool loop = true)
{
    if (amount < 0.01f) return; const int n = b.getNumSamples(), ch = b.getNumChannels(); const float sr = (float) kMakeRate, a = 1 - std::exp (-1000.0f / (attackMs * sr)), rl = 1 - std::exp (-1000.0f / (releaseMs * sr)); float rms = 0; for (int c = 0; c < ch; ++c) rms = std::max (rms, b.getRMSLevel (c, 0, n)); if (rms < 1.0e-6f) return;
    const float thr = rms * (1.6f - 0.9f * amount), k = 0.35f + 0.5f * amount; float e = 0; for (int pass = loop ? 0 : 1; pass < 2; ++pass) for (int i = 0; i < n; ++i) { float p = 0; for (int c = 0; c < ch; ++c) p = std::max (p, std::abs (b.getSample (c, i))); e += (p - e) * (p > e ? a : rl); if (pass) { const float g = e > thr ? std::pow (thr / e, k) : 1.0f; for (int c = 0; c < ch; ++c) b.getWritePointer (c)[i] *= g; } }
    float after = 0; for (int c = 0; c < ch; ++c) after = std::max (after, b.getRMSLevel (c, 0, n)); b.applyGain (rms / std::max (1.0e-6f, after) * (1 + 0.25f * amount));
}

// the kit in its room: what each mic hears, mixed, then taped. Works on a loop (wraps) or a single hit
class Studio
{
public:
    Studio (const float* params, int samples, bool isLoop) : p (params), n (samples), loop (isLoop), kick (1, n), snare (1, n), toms (2, n), over (2, n), room (2, n) { for (auto* b : { &kick, &snare, &toms, &over, &room }) b->clear(); }
    void put (int piece, const Mono& x, double at, float g, int chokeAt = 1 << 30)
    {
        const float bleed = p[dMBleed], w = p[dMWidth]; const bool isK = piece == pcKick, isS = piece == pcSnare || piece == pcRimshot || piece == pcStick, isT = piece == pcTomHi || piece == pcTomLo, isH = piece == pcHat || piece == pcOpen || piece == pcPedal;
        // where it stands, seen from the front: pan, and how far each mic is (in ms)
        const float pan = isK ? 0.0f : isS ? 0.12f : isH ? 0.62f : piece == pcTomHi ? 0.18f : piece == pcTomLo ? -0.6f : piece == pcCrash ? 0.4f : -0.55f, dl = 2.6f + 0.9f * (1 - pan) * w, dr = 2.6f + 0.9f * (1 + pan) * w;
        const float lev = isK ? p[dKLevel] * 1.25f : isS ? p[dSLevel] * 1.2f : isH ? p[dHLevel] * 0.62f : isT ? p[dTLevel] * 1.1f : p[dCLevel] * (piece == pcCrash ? 0.8f : 0.5f); g *= lev;
        if (isK) lay (kick, 0, x, at, g, 0, chokeAt); else lay (kick, 0, x, at, g * bleed * (isS ? 0.10f : isT ? 0.16f : 0.03f), 1.6f, chokeAt);
        if (isS) lay (snare, 0, x, at, g, 0, chokeAt); else lay (snare, 0, x, at, g * bleed * (isH ? 0.34f : isK ? 0.14f : isT ? 0.2f : 0.12f), 1.1f, chokeAt);
        if (isT) { lay (toms, 0, x, at, g * (1 + pan * 0.6f * w) * 0.8f, 0, chokeAt); lay (toms, 1, x, at, g * (1 - pan * 0.6f * w) * 0.8f, 0, chokeAt); }
        const float og = g * (isK ? 0.42f : isS ? 0.72f : 1.0f); lay (over, 0, x, at, og * (1 + pan * w), dl, chokeAt); lay (over, 1, x, at, og * (1 - pan * w), dr, chokeAt);
        const float far = 6 + 22 * p[dMSize], rg = g * (isK ? 0.9f : isH ? 0.8f : 1.0f); lay (room, 0, x, at, rg * (1 + pan * w * 0.3f), far, chokeAt); lay (room, 1, x, at, rg * (1 - pan * w * 0.3f), far * 1.07f, chokeAt);
    }
    juce::AudioBuffer<float> mix (juce::uint32 seed)
    {
        const float sr = (float) kMakeRate; pk::Rng r (seed * 3 + 1);
        // close mics: a touch of shaping, and compression that pumps their bleed up between hits
        squash (kick, 0.35f, 6, 90, loop); squash (snare, 0.4f, 5, 110, loop);
        // room: first reflections off the walls, then the tail
        juce::AudioBuffer<float> wet (2, n); wet.clear(); const float size = p[dMSize];
        for (int c = 0; c < 2; ++c) { const float* s = room.getReadPointer (c), * o = room.getReadPointer (1 - c); auto* y = wet.getWritePointer (c); for (int t = 0; t < 10; ++t) { const int d = (int) ((1.5f + (float) t * (2.2f + 5.5f * size) * (0.75f + 0.5f * r.next01())) * 0.001f * sr); const float g = 0.55f * std::pow (0.8f, (float) t) * (r.next01() < 0.3f ? -1.0f : 1.0f); const float* q = t & 1 ? o : s; for (int i = 0; i < n; ++i) { int j = i - d; if (j < 0) { if (! loop) continue; j = ((j % n) + n) % n; } y[i] += q[j] * g; } } }
        juce::Reverb v; juce::Reverb::Parameters q; q.roomSize = 0.15f + 0.65f * size; q.damping = 0.55f - 0.2f * size; q.wetLevel = 0.5f; q.dryLevel = 0.5f; q.width = 1; q.freezeMode = 0; v.setSampleRate (sr); v.setParameters (q); if (loop) { juce::AudioBuffer<float> pre; pre.makeCopyOf (wet); v.processStereo (pre.getWritePointer (0), pre.getWritePointer (1), n); } v.processStereo (wet.getWritePointer (0), wet.getWritePointer (1), n);
        squash (wet, p[dMCrush], 3, 160, loop); juce::AudioBuffer<float> out (2, n); out.clear(); const float w = p[dMWidth];
        for (int c = 0; c < 2; ++c) { out.addFrom (c, 0, kick, 0, 0, n, p[dMClose]); out.addFrom (c, 0, snare, 0, 0, n, p[dMClose] * 0.9f); out.addFrom (c, 0, toms, c, 0, n, p[dMClose] * 0.8f); out.addFrom (c, 0, over, c, 0, n, p[dMOver]); out.addFrom (c, 0, wet, c, 0, n, p[dMRoom] * 0.9f); }
        for (int i = 0; i < n; ++i) { const float l = out.getSample (0, i), rr = out.getSample (1, i), m = (l + rr) * 0.5f, s = (l - rr) * 0.5f * juce::jlimit (0.0f, 1.0f, w * 1.6f); out.setSample (0, i, m + s); out.setSample (1, i, m - s); }
        return out;
    }
    // tape, squash, tone, then an old sampler
    void record (juce::AudioBuffer<float>& b, juce::uint32 seed)
    {
        const float sr = (float) kMakeRate; const int len = b.getNumSamples(); squash (b, p[dRComp], 7, 85, loop); const float top = b.getMagnitude (0, len);
        // levels are set by loudness, not peaks: the harder it's squashed, the further the peaks go into the tape
        if (loop) { const float rms = std::max (1.0e-6f, 0.5f * (b.getRMSLevel (0, 0, len) + b.getRMSLevel (1, 0, len))); b.applyGain ((0.09f + 0.14f * p[dRComp] + 0.03f * p[dRTape]) / rms); } else if (top > 1.0e-5f) b.applyGain (0.8f / top); const float tape = p[dRTape], k = 1 + 3.2f * tape, tone = (p[dRTone] - 0.5f) * 2, sm = p[dRSampler];
        for (int c = 0; c < 2; ++c)
        {
            auto* x = b.getWritePointer (c); pk::Biquad hp, lp, bump, pres; hp.set (pk::Biquad::HighPass, p[dRLow], 0.7f, sr); lp.set (pk::Biquad::LowPass, 20000 * std::pow (0.42f, tape) * std::pow (0.4f, std::max (0.0f, -tone)), 0.65f, sr); bump.set (pk::Biquad::BandPass, 95, 0.8f, sr); pres.set (pk::Biquad::HighPass, 4200, 0.6f, sr); float held = 0, t = 0; const float rate = 44100 * std::pow (0.36f, sm), step = std::pow (2.0f, 15 - 6.0f * sm), hold = sr / rate;
            for (int pass = loop ? 0 : 1; pass < 2; ++pass) for (int i = pass ? 0 : std::max (0, len - 4800); i < len; ++i) { float s = hp.process (x[i]); s += bump.process (s) * 0.25f * tape; s = std::tanh ((s + 0.05f * tape * s * s) * k) / std::tanh (k); s += pres.process (s) * std::max (0.0f, tone) * 0.9f; s = lp.process (s); if (sm > 0.02f) { if (t <= 0) { held = std::round (s * step) / step; t += hold; } t -= 1; s = held; } if (pass) x[i] = s; }
        }
        if (p[dRVinyl] > 0.01f) { pk::Rng r (seed + 5); pk::Noise nz; nz.s = r.nextU32() | 1u; pk::Biquad bp; bp.set (pk::Biquad::BandPass, 2200, 0.4f, sr); float pop = 0; for (int i = 0; i < len; ++i) { if (r.next01() < 10 / sr * p[dRVinyl]) pop = (r.next01() - 0.5f) * 0.5f; const float s = (bp.process (nz.next()) * 0.012f + pop * 0.14f) * p[dRVinyl]; pop *= 0.8f; for (int c = 0; c < 2; ++c) b.addSample (c, i, s); } }
    }
private:
    void lay (juce::AudioBuffer<float>& b, int c, const Mono& x, double at, float g, float ms, int chokeAt)
    {
        if (std::abs (g) < 1.0e-4f) return; auto* y = b.getWritePointer (c); int o = (int) std::llround (at + ms * 0.001 * kMakeRate); const int m = std::min ((int) x.size(), chokeAt < (1 << 29) ? chokeAt + 900 : (int) x.size());
        if (loop) o = ((o % n) + n) % n;
        for (int k = 0; k < m; ++k) { if (o >= n) { if (! loop) break; o = 0; } if (o >= 0) y[o] += x[(size_t) k] * g * (k > chokeAt ? 1 - (float) (k - chokeAt) / 900.0f : 1.0f); ++o; }
    }
    const float* p; int n; bool loop; juce::AudioBuffer<float> kick, snare, toms, over, room;
};
} // namespace pkit
