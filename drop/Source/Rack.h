// Crate Drop - plays a drop: four voices and the drums, their effects and levels. The same code plays it live and writes it to files.
#pragma once
#include "Sound.h"

namespace drp
{
// ---- the mix: every voice as loud as the next, one clean low end in the middle, and room for the kick -------------------------------
struct Split { Low2 a[2], b[2]; void set (double sr) { for (auto& x : a) x.set (105, sr); for (auto& x : b) x.set (105, sr); } void clear() { for (auto* p : { a, b }) for (int i = 0; i < 2; ++i) p[i].clear(); }
    // two slopes each way, so the halves add back up
    void run (float l, float r, float& lo, float& hl, float& hr) { double x, y, p, q; a[0].run (l, x, y); hl = (float) y; double lm = x; a[1].run (r, x, y); hr = (float) y; lm = (lm + x) * 0.5; b[0].run (lm, p, q); lo = (float) p; } };
// the high halves get their second slope here
struct Split4 { Split s; Low2 h[2]; void set (double sr) { s.set (sr); for (auto& x : h) x.set (105, sr); } void clear() { s.clear(); for (auto& x : h) x.clear(); } void run (float l, float r, float& lo, float& hl, float& hr) { s.run (l, r, lo, hl, hr); double x, y; h[0].run (hl, x, y); hl = (float) y; h[1].run (hr, x, y); hr = (float) y; } };
// how loud something is while it's making sound, above and below 105 Hz
struct Probe
{
    Split4 s; double sr = 44100, eh = 0, el = 0; int n = 0; std::vector<std::pair<double, double>> e;
    void prepare (double r) { sr = r; s.set (r); s.clear(); e.clear(); e.reserve (1200); eh = el = 0; n = 0; }
    void add (const float* l, const float* r, int m) { const int H = (int) (sr * 0.05); for (int i = 0; i < m; ++i) { float lo, a, b; s.run (l[i], r[i], lo, a, b); eh += (a * a + b * b) * 0.5; el += lo * lo; if (++n >= H) { if (e.size() < 1200) e.push_back ({ eh / H, el / H }); eh = el = 0; n = 0; } } }
    static double mean (const std::vector<std::pair<double, double>>& e, bool low) { double mx = 0, t = 0; int k = 0; for (auto& x : e) mx = std::max (mx, low ? x.second : x.first); for (auto& x : e) { const double v = low ? x.second : x.first; if (v > mx * 0.003) { t += v; ++k; } } return k ? 10 * std::log10 (t / k + 1e-12) : -120; }
};
struct Loud { double hi = -120, lo = -120; };
// wide: a pad, which wants to sit behind and needs no sub under it
inline Trim trimFor (const Loud& q, float sub, bool wide) { Trim t; const double want = -27 + 18 * sub; t.hi = q.hi > -70 ? (float) std::pow (10, juce::jlimit (-14.0, 14.0, (wide ? -19.0 : -15.5) - q.hi) / 20) : 1.0f; const double low = q.lo + 20 * std::log10 ((double) t.hi); if (wide) t.lo = std::min (t.hi, 1.0f) * 0.5f; else if (low > want - 7 || sub <= 0.001f) t.lo = t.hi * (float) std::pow (10, juce::jlimit (-16.0, 7.0, want - low) / 20) * (sub <= 0.001f ? 0.0f : 1.0f); else { t.lo = 1; t.sine = (float) (std::pow (10, want / 20) * 1.41421356); } return t; }
inline Trim drumTrim (const Loud& q, float push) { Trim t; const double both = 10 * std::log10 (std::pow (10, q.hi / 10) + std::pow (10, q.lo / 10)); t.hi = t.lo = both > -70 ? (float) std::pow (10, juce::jlimit (-12.0, 12.0, -16.5 + 12 * (push - 0.5) - both) / 20) : 1.0f; return t; }
inline float knee (float v, float a) { const float m = std::abs (v); return m <= a ? v : std::copysign (a + (1 - a) * std::tanh ((m - a) / (1 - a)), v); }
// the last thing before the speakers. It turns down what would clip, quickly, and comes back gently
struct Limiter { float g = 1; double sr = 44100; void prepare (double r) { sr = r; g = 1; } void process (float* l, float* r, int n) { const float dn = 1 - (float) std::exp (-1 / (0.0004 * sr)), up = 1 - (float) std::exp (-1 / (0.09 * sr)); for (int i = 0; i < n; ++i) { const float p = std::max (std::abs (l[i]), std::abs (r[i])), want = p > 0.86f ? 0.86f / p : 1; g += (want - g) * (want < g ? dn : up); l[i] = knee (l[i] * g, 0.86f); r[i] = knee (r[i] * g, 0.86f); } } };
// a clean sine under a sound that hasn't got a low end of its own
struct Sine { double ph = 0, f = 0, sr = 44100; float a = 0; int note = -1; bool on = false; float bend = 0;
    void event (const juce::MidiMessage& m, float perBend) { if (m.isNoteOn()) { note = m.getNoteNumber(); on = true; } else if (m.isNoteOff() && m.getNoteNumber() == note) on = false; else if (m.isPitchWheel()) bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * perBend; else if (m.isAllNotesOff() || m.isAllSoundOff()) on = false; }
    void render (float* o, int n) { if (! on && a <= 0) { std::fill (o, o + n, 0.0f); return; } int p = note; while (p > 40) p -= 12; while (p < 28) p += 12; const double want = 440 * std::exp2 ((p - 69 + bend) / 12.0) / sr; if (a <= 0) { f = want; ph = 0; } const float up = (float) (1 / (0.005 * sr)), dn = (float) (1 / (0.018 * sr)); for (int i = 0; i < n; ++i) { a = on ? std::min (1.0f, a + up) : std::max (0.0f, a - dn); f += (want - f) * 0.01; ph += f; if (ph >= 1) ph -= 1; const float v = std::sin ((float) ph * juce::MathConstants<float>::twoPi); o[i] = a * (v + 0.12f * v * v * v); } } };

class Rack
{
public:
    Buffer out[5]; Effects fx[5]; DrumPlayer drums; int maxLatency = 0; float peak[5] = {}; Probe* probe[5] = {}; bool ducks = true;
    void prepare (double r, int block) { sr = r; size = block; for (auto& b : out) b.setSize (2, block); for (auto& x : fx) x.prepare (r); drums.prepare (r); for (auto& d : late) { d.b.setSize (2, 8192 + block); d.b.clear(); d.w = 0; } for (auto& m : midi) m.ensureSize (4096); for (auto& x : pre) x.set (r); for (auto& x : post) x.set (r); for (auto& x : sine) { x = Sine(); x.sr = r; } low.assign ((size_t) block + 16, 0.0f); for (auto& x : lateLow) x.assign (8192, 0.0f); reset(); }
    void reset() { for (auto& x : fx) x.reset(); for (auto& x : pre) x.clear(); for (auto& x : post) x.clear(); for (int i = 0; i < 4; ++i) { on[i].clear(); on[i].reserve (256); bent[i] = false; } expect = -1; }
    void stopNotes (int at) { for (int i = 0; i < 4; ++i) { for (auto& a : on[i]) midi[i].addEvent (juce::MidiMessage::noteOff (1, a.note), at); on[i].clear(); if (bent[i]) { midi[i].addEvent (juce::MidiMessage::pitchWheel (1, 8192), at); bent[i] = false; } } }
    // beat: where the block starts inside the drop, or below 0 when it isn't playing. lo and hi: the part that loops. only: a bit for each lane that plays
    // returns the beat it got to, or -1 when it reached the end of something that plays once
    double block (const Program& P, Player* const* pl, const Kit* kit, int n, double beat, double lo, double hi, bool once, double bpm, const juce::MidiBuffer* keys, int keysTo, int only)
    {
        const double per = bpm / 60 / sr; double ended = beat; for (auto& m : midi) m.clear(); for (auto& b : out) b.clear (0, n);
        if (beat < 0 || (expect >= 0 && std::abs (beat - expect) > 4 * per * size && std::abs (std::abs (beat - expect) - (hi - lo)) > 4 * per * size)) stopNotes (0); if (beat < 0 && expect >= 0) drumsOff(); const bool play = beat >= 0;
        struct Hit { int at, row; float vel; }; Hit hits[256]; int nh = 0;
        if (play)
        {
            if (beat >= hi || beat < lo) beat = lo; int at = 0; double b = beat;
            while (at < n)
            {
                const int len = std::min (n - at, std::max (1, (int) std::ceil ((hi - b) / per - 1e-6))); const double e = std::min (b + len * per, hi);
                for (int v = 0; v < 4; ++v)
                {
                    for (size_t k = 0; k < on[v].size();) { if (on[v][k].at < e) { midi[v].addEvent (juce::MidiMessage::noteOff (1, on[v][k].note), at + juce::jlimit (0, len - 1, (int) ((on[v][k].at - b) / per))); on[v].erase (on[v].begin() + (long) k); } else ++k; } if (! (only >> v & 1)) continue;
                    const auto& E = P.lane[v].ev; for (auto i = std::lower_bound (E.begin(), E.end(), b - 1e-9, [] (const Ev& q, double x) { return q.at < x; }); i != E.end() && i->at < e - 1e-9; ++i)
                    { const int s = at + juce::jlimit (0, len - 1, (int) ((i->at - b) / per)); for (size_t k = 0; k < on[v].size();) { midi[v].addEvent (juce::MidiMessage::noteOff (1, on[v][k].note), s); on[v].erase (on[v].begin() + (long) k); } midi[v].addEvent (juce::MidiMessage::noteOn (1, i->note, (juce::uint8) i->vel), s); const double end = i->at + i->len * 0.98; if (end < e) midi[v].addEvent (juce::MidiMessage::noteOff (1, i->note), at + juce::jlimit (0, len - 1, std::max ((int) ((i->at - b) / per) + 1, (int) ((end - b) / per)))); else on[v].push_back ({ end, i->note }); }
                    // rising at the end of a phrase is a real pitch bend
                    float semis = 0; bool any = false; for (auto& q : P.lane[v].wins) if (q.t == wBend && q.y > 0 && e > q.a && b < q.b) { any = true; for (int s = 0; s < len; s += 64) { const double t = b + s * per; if (t < q.a || t >= q.b) continue; semis = (float) (q.y * std::min (1.0, (t - q.a) / std::max (0.01, q.x * 4.0))); wheel (v, pl[v], semis, at + s); } } if (! any && bent[v]) { midi[v].addEvent (juce::MidiMessage::pitchWheel (1, 8192), at); bent[v] = false; }
                }
                if (only >> 4 & 1) { const auto& E = P.lane[4].ev; for (auto i = std::lower_bound (E.begin(), E.end(), b - 1e-9, [] (const Ev& q, double x) { return q.at < x; }); i != E.end() && i->at < e - 1e-9; ++i) if (nh < 256) hits[nh++] = { at + juce::jlimit (0, len - 1, (int) ((i->at - b) / per)), DrumPlayer::rowOf (i->note), (float) i->vel / 127.0f }; }
                at += len; b = e; if (b >= hi - 1e-9) { stopNotes (std::min (n - 1, at)); if (once) { b = -1; break; } b = lo; }
            }
            ended = b;
        }
        expect = play ? ended : -1;
        if (keys != nullptr) for (const auto q : *keys) { const auto m = q.getMessage(); if (keysTo < 4) { if (m.isNoteOnOrOff() || m.isPitchWheel() || m.isController() || m.isAllNotesOff()) midi[keysTo].addEvent (m, std::min (n - 1, q.samplePosition)); } else if (m.isNoteOn()) { const int r = DrumPlayer::rowOf (m.getNoteNumber()); if (r >= 0 && nh < 256) hits[nh++] = { std::min (n - 1, q.samplePosition), r, m.getFloatVelocity() }; } }
        for (int v = 0; v < 4; ++v) if (pl[v] != nullptr) { if (P.mix) keepNotes (v, midi[v], pl[v]->plugin() != nullptr ? 2.0f : 24.0f, n); pl[v]->render (out[v], midi[v], n, bpm); }
        if (kit != nullptr) { std::sort (hits, hits + nh, [] (const Hit& a, const Hit& b) { return a.at < b.at; }); int at = 0; for (int k = 0; k < nh; ++k) { if (hits[k].at > at) { drums.render (*kit, out[4], at, hits[k].at - at); at = hits[k].at; } if (hits[k].row >= 0) drums.play (*kit, P.row, hits[k].row, hits[k].vel); } drums.render (*kit, out[4], at, n - at); }
        for (int v = 0; v < 5; ++v)
        {
            delay (v, n, maxLatency - (v < 4 && pl[v] != nullptr ? pl[v]->latency() : 0)); float *l = out[v].getWritePointer (0), *r = out[v].getWritePointer (1); if (probe[v] != nullptr && v < 4 && pl[v] != nullptr && pl[v]->plugin() != nullptr) probe[v]->add (l, r, n); if (v < 4 && P.mix && pl[v] != nullptr) underneath (v, l, r, n, P.trim[v].sine); const double at = play ? beat - maxLatency * per : -1; if (at >= 0 || ! play) fx[v].process (P.lane[v], l, r, n, at, per, bpm); else fx[v].process (P.lane[v], l, r, n, hi - lo + at >= 0 ? at + hi - lo : 0, per, bpm);
            if (probe[v] != nullptr && (v == 4 || (pl[v] != nullptr && pl[v]->plugin() == nullptr))) probe[v]->add (l, r, n);
            if (P.mix) { level (P, v, l, r, n, play ? beat - maxLatency * per : -1, per, lo, hi); peak[v] = std::max (peak[v] * 0.9f, out[v].getMagnitude (0, n)); continue; }
            const float g = P.level[v] * (v < 4 ? 0.62f : 0.9f), a = v < 4 ? P.pan[v] : 0, gl = g * std::min (1.0f, 1 - a), gr = g * std::min (1.0f, 1 + a); out[v].applyGainRamp (0, 0, n, was[v][0], gl); out[v].applyGainRamp (1, 0, n, was[v][1], gr); was[v][0] = gl; was[v][1] = gr; peak[v] = std::max (peak[v] * 0.9f, out[v].getMagnitude (0, n));
        }
        return ended;
    }
private:
    // the sine follows the same notes, and waits as long as the voice does
    void keepNotes (int v, const juce::MidiBuffer& m, float perBend, int n) { if ((int) low.size() < n) return; int at = 0; auto& q = sine[v]; for (const auto x : m) { const int s = juce::jlimit (at, n, x.samplePosition); q.render (low.data() + at, s - at); at = s; q.event (x.getMessage(), perBend); } q.render (low.data() + at, n - at); auto& L = lateLow[v]; const int N = (int) L.size(); for (int i = 0; i < n; ++i) L[(size_t) ((lowAt[v] + i) % N)] = low[(size_t) i]; lowAt[v] = (lowAt[v] + n) % N; }
    void underneath (int v, float* l, float* r, int n, float a)
    {
        auto& w = subNow[v]; if (a <= 0 && w <= 0.0001f) { w = 0; return; } auto& L = lateLow[v]; const int N = (int) L.size(), d = juce::jlimit (0, N - 1, maxLatency); const float dw = (a - w) / (float) n; int q = (lowAt[v] - n - d + 4 * N) % N;
        for (int i = 0; i < n; ++i) { w += dw; float lo, x, y; pre[v].run (l[i], r[i], lo, x, y); const float k = a > 0 ? 1.0f : juce::jlimit (0.0f, 1.0f, w * 8), s = L[(size_t) q] * w; l[i] = l[i] * (1 - k) + k * x + s; r[i] = r[i] * (1 - k) + k * y + s; if (++q >= N) q = 0; }
    }
    void level (const Program& P, int v, float* l, float* r, int n, double at, double per, double lo, double hi)
    {
        const auto& t = P.trim[v]; const float g = v < 4 ? P.level[v] / 0.8f * 0.78f : P.level[v] * 0.9f, a = v < 4 ? P.pan[v] : 0, want[3] = { t.hi * std::min (1.0f, 1 - a), t.hi * std::min (1.0f, 1 + a), t.lo }; float* k = mixNow[v]; if (k[3] < 0) { for (int i = 0; i < 3; ++i) k[i] = want[i]; k[3] = g; } float dk[4]; for (int i = 0; i < 4; ++i) dk[i] = ((i < 3 ? want[i] : g) - k[i]) / (float) n;
        if (at < lo && at >= 0) at += hi - lo; const bool push = v < 4 && ducks && P.duck > 0.001f && at >= 0 && ! P.hits.empty(); float dq = duckNow[v], top = v < 4 ? 0.82f : 0.72f;
        for (int i = 0; i < n;)
        {
            const int m = std::min (16, n - i); const float to = push ? room (P, at + (i + m) * per, per, lo, hi) : 1.0f, step = (to - dq) / (float) m;
            for (int j = 0; j < m; ++j, ++i) { for (int q = 0; q < 4; ++q) k[q] += dk[q]; dq += step; if (v == 4) { l[i] = knee (l[i] * k[0], top) * k[3]; r[i] = knee (r[i] * k[1], top) * k[3]; continue; } float b, x, y; post[v].run (l[i], r[i], b, x, y); b *= k[2]; l[i] = knee ((x * k[0] + b) * dq, top) * k[3]; r[i] = knee ((y * k[1] + b) * dq, top) * k[3]; }
        } duckNow[v] = dq;
    }
    // how far a voice stands back at a given beat, for the kick and the snare
    float room (const Program& P, double b, double per, double lo, double hi) const
    {
        const double s = 1 / (per * sr), hold = 0.035, rel = 0.11, ahead = 0.003; if (b >= hi) b -= hi - lo; float g = 1; auto look = [&] (double t) { const auto& H = P.hits; for (auto i = std::upper_bound (H.begin(), H.end(), t + ahead / s, [] (double x, const std::pair<double, float>& q) { return x < q.first; }); i != H.begin();) { --i; const double d = (t - i->first) * s + ahead; if (d > hold + rel) break; const float dep = P.duck * i->second, f = d < ahead ? (float) (d / ahead) : d < hold ? 1.0f : 0.5f + 0.5f * (float) std::cos (juce::MathConstants<double>::pi * (d - hold) / rel); g = std::min (g, 1 - dep * f); } }; look (b); if (b - lo < (hold + rel) / s) look (b + hi - lo); return g;
    }
    Split4 pre[4], post[4]; Sine sine[4]; std::vector<float> low, lateLow[4]; int lowAt[4] = {}; float subNow[4] = {}, duckNow[5] = { 1, 1, 1, 1, 1 }, mixNow[5][4] = { { 0, 0, 0, -1 }, { 0, 0, 0, -1 }, { 0, 0, 0, -1 }, { 0, 0, 0, -1 }, { 0, 0, 0, -1 } };
    void wheel (int v, Player* p, float semis, int at) { const float u = p != nullptr && p->plugin() != nullptr ? semis / 2 : semis / 24; midi[v].addEvent (juce::MidiMessage::pitchWheel (1, juce::jlimit (0, 16383, 8192 + juce::roundToInt (8191 * juce::jlimit (-1.0f, 1.0f, u)))), at); bent[v] = true; }
    void drumsOff() { for (auto& a : drums.h) for (auto& x : a) x.stop = true; }
    void delay (int v, int n, int d) { auto& q = late[v]; d = juce::jlimit (0, 8191, d); const int N = q.b.getNumSamples(); if (d == 0) { for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) q.b.setSample (c, q.w, out[v].getSample (c, i)); q.w = (q.w + 1) % N; } return; } for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) { q.b.setSample (c, q.w, out[v].getSample (c, i)); out[v].setSample (c, i, q.b.getSample (c, (q.w - d + N) % N)); } q.w = (q.w + 1) % N; } }
    struct On { double at; int note; }; struct Late { Buffer b; int w = 0; }; double sr = 44100, expect = -1; int size = 512; juce::MidiBuffer midi[4]; std::vector<On> on[4]; bool bent[4] = {}; Late late[5]; float was[5][2] = {};
};
} // namespace drp
