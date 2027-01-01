// Crate Drop - plays a drop: four voices and the drums, their effects and levels. The same code plays it live and writes it to files.
#pragma once
#include "Sound.h"

namespace drp
{
class Rack
{
public:
    Buffer out[5]; Effects fx[5]; DrumPlayer drums; int maxLatency = 0; float peak[5] = {};
    void prepare (double r, int block) { sr = r; size = block; for (auto& b : out) b.setSize (2, block); for (auto& x : fx) x.prepare (r); drums.prepare (r); for (auto& d : late) { d.b.setSize (2, 8192 + block); d.b.clear(); d.w = 0; } for (auto& m : midi) m.ensureSize (4096); reset(); }
    void reset() { for (auto& x : fx) x.reset(); for (int i = 0; i < 4; ++i) { on[i].clear(); on[i].reserve (256); bent[i] = false; } expect = -1; }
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
        for (int v = 0; v < 4; ++v) if (pl[v] != nullptr) { pl[v]->render (out[v], midi[v], n, bpm); }
        if (kit != nullptr) { std::sort (hits, hits + nh, [] (const Hit& a, const Hit& b) { return a.at < b.at; }); int at = 0; for (int k = 0; k < nh; ++k) { if (hits[k].at > at) { drums.render (*kit, out[4], at, hits[k].at - at); at = hits[k].at; } if (hits[k].row >= 0) drums.play (*kit, P.row, hits[k].row, hits[k].vel); } drums.render (*kit, out[4], at, n - at); }
        for (int v = 0; v < 5; ++v)
        {
            delay (v, n, maxLatency - (v < 4 && pl[v] != nullptr ? pl[v]->latency() : 0)); float *l = out[v].getWritePointer (0), *r = out[v].getWritePointer (1); const double at = play ? beat - maxLatency * per : -1; if (at >= 0 || ! play) fx[v].process (P.lane[v], l, r, n, at, per, bpm); else fx[v].process (P.lane[v], l, r, n, hi - lo + at >= 0 ? at + hi - lo : 0, per, bpm);
            const float g = P.level[v] * (v < 4 ? 0.62f : 0.9f), a = v < 4 ? P.pan[v] : 0, gl = g * std::min (1.0f, 1 - a), gr = g * std::min (1.0f, 1 + a); out[v].applyGainRamp (0, 0, n, was[v][0], gl); out[v].applyGainRamp (1, 0, n, was[v][1], gr); was[v][0] = gl; was[v][1] = gr; peak[v] = std::max (peak[v] * 0.9f, out[v].getMagnitude (0, n));
        }
        return ended;
    }
private:
    void wheel (int v, Player* p, float semis, int at) { const float u = p != nullptr && p->plugin() != nullptr ? semis / 2 : semis / 24; midi[v].addEvent (juce::MidiMessage::pitchWheel (1, juce::jlimit (0, 16383, 8192 + juce::roundToInt (8191 * juce::jlimit (-1.0f, 1.0f, u)))), at); bent[v] = true; }
    void drumsOff() { for (auto& a : drums.h) for (auto& x : a) x.stop = true; }
    void delay (int v, int n, int d) { auto& q = late[v]; d = juce::jlimit (0, 8191, d); const int N = q.b.getNumSamples(); if (d == 0) { for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) q.b.setSample (c, q.w, out[v].getSample (c, i)); q.w = (q.w + 1) % N; } return; } for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) { q.b.setSample (c, q.w, out[v].getSample (c, i)); out[v].setSample (c, i, q.b.getSample (c, (q.w - d + N) % N)); } q.w = (q.w + 1) % N; } }
    struct On { double at; int note; }; struct Late { Buffer b; int w = 0; }; double sr = 44100, expect = -1; int size = 512; juce::MidiBuffer midi[4]; std::vector<On> on[4]; bool bent[4] = {}; Late late[5]; float was[5][2] = {};
};
} // namespace drp
