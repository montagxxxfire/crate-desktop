// Crate Score - the engine: plays the live ensemble or a written-out piece, and bounces it to files
#pragma once
#include "Model.h"

namespace cs
{
// everything the audio thread needs to play the live Score: made on the message thread, then handed over whole
struct LiveSet { std::vector<Part> parts; std::vector<Chord> line; std::vector<Chord> pads; int col = 0, key = 0; bool maj = false, write = false; };
struct TEv { double t; float d; int ch, ins, p; float v; };
struct Timeline { std::vector<TEv> ev; std::vector<PartEv> parts; std::vector<float> g, pan; double len = 0, ownBpm = 0; bool loop = true; int tag = 0; };
struct KeySet;
struct Program { std::shared_ptr<KeySet> keys; std::shared_ptr<LiveSet> live; std::shared_ptr<Timeline> tl; bool perform = false; };

// a list of parts as one line of events
inline std::shared_ptr<Timeline> makeTimeline (std::vector<PartEv> P, double beats, bool loop, int tag)
{
    auto t = std::make_shared<Timeline>(); t->len = beats; t->loop = loop; t->tag = tag; int c = 0;
    for (auto& p : P) { t->g.push_back (p.g); t->pan.push_back (p.pan); for (auto& e : p.ev) t->ev.push_back ({ e.t, (float) e.d, c, p.ins, e.p, (float) e.v / 127.0f }); ++c; }
    std::stable_sort (t->ev.begin(), t->ev.end(), [] (auto& a, auto& b) { return a.t < b.t; }); t->parts = std::move (P); return t;
}
// The parts as the app shows them: one track each for Melody, Harmony, Bass and Pulse. Some pieces of music carry a role on two or three staves.
// Harmony always goes together. The others do when they share an instrument. "from" says which of the old parts went into each new one.
inline std::shared_ptr<Timeline> asShown (const Timeline& t, std::vector<std::vector<int>>& from)
{
    std::vector<PartEv> out; std::vector<std::vector<PartEv>> in; from.clear();
    for (int i = 0; i < (int) t.parts.size(); ++i)
    {
        const auto& p = t.parts[(size_t) i]; int to = -1; const auto role = p.key.substring (0, 1);
        if (t.tag == 2 && ! p.perc) for (int k = 0; k < (int) out.size() && to < 0; ++k) if (out[(size_t) k].key.substring (0, 1) == role && ! out[(size_t) k].perc && (role == "h" || out[(size_t) k].ins == p.ins)) to = k;
        if (to < 0) { out.push_back (p); in.push_back ({ p }); from.push_back ({ i }); } else { in[(size_t) to].push_back (p); from[(size_t) to].push_back (i); }
    }
    for (size_t k = 0; k < out.size(); ++k) if (in[k].size() > 1)
    {
        auto& o = out[k]; double most = -1, all = 0, pan = 0; o.ev.clear();
        for (auto& p : in[k]) { double held = 0; for (auto& e : p.ev) { held += e.d; o.ev.push_back (e); } if (held > most) { most = held; o.ins = p.ins; } o.g = std::max (o.g, p.g); all += held; pan += held * p.pan; } o.pan = all > 0 ? (float) (pan / all) : 0;
        std::stable_sort (o.ev.begin(), o.ev.end(), [] (auto& a, auto& b) { return std::abs (a.t - b.t) > 1e-6 ? a.t < b.t : a.p < b.p; }); std::vector<Ev> ev; std::map<int, size_t> last;   // one key can only be down once
        for (auto& e : o.ev) { auto l = last.find (e.p); if (l != last.end()) { auto& q = ev[l->second]; if (std::abs (q.t - e.t) < 0.02) { q.d = std::max (q.d, e.d); q.v = std::max (q.v, e.v); continue; } if (q.t + q.d > e.t) q.d = std::max (0.05, e.t - q.t); } last[e.p] = ev.size(); ev.push_back (e); } o.ev = std::move (ev);
    }
    int n[4] = {}; for (auto& o : out) if (t.tag == 2) { const int r = juce::jmax (0, String (kRoles).indexOf (o.key.substring (0, 1))); o.nm = String (roleName (r)) + (n[r]++ ? " " + String (n[r]) : String()); }
    auto r = makeTimeline (std::move (out), t.len, t.loop, t.tag); r->ownBpm = t.ownBpm; for (auto& e : t.ev) if (e.ch < 0) r->ev.push_back (e); std::stable_sort (r->ev.begin(), r->ev.end(), [] (auto& x, auto& y) { return x.t < y.t; }); return r;
}
// a whole piece: every section's players and the transitions between them. A player keeps one channel throughout
inline std::shared_ptr<Timeline> makePiece (const Model& m)
{
    std::vector<PartEv> all; std::map<String, size_t> at; std::vector<TEv> fx; double a = 0;
    for (auto& q : m.piece)
    {
        for (auto& p : m.pcNotes (q)) { auto it = at.find (p.key); if (it == at.end()) { it = at.insert ({ p.key, all.size() }).first; auto n = p; n.ev.clear(); all.push_back (n); } for (auto e : p.ev) { e.t += a; all[it->second].ev.push_back (e); } }
        for (auto& f : Model::fx (q)) fx.push_back ({ a + f.at * 4, (float) f.bars * 4, -1, f.ins, 60, 1 });
        a += q.bars * 4;
    }
    auto t = makeTimeline (std::move (all), a, m.pieceLoop, 3); for (auto& f : fx) t->ev.push_back (f); std::stable_sort (t->ev.begin(), t->ev.end(), [] (auto& x, auto& y) { return x.t < y.t; }); return t;
}

// bounces a timeline. Loops play twice and keep the second time round, so tails wrap; pieces keep their last ring
inline juce::AudioBuffer<float> bounce (const Timeline& t, double bpm, double sr, int roomIdx, int only = -2, float vol = 1)
{
    for (auto& e : t.ev) if (e.ch >= 0) sounds().ask (e.ins, (float) e.p, e.d * 60 / bpm, e.v); sounds().finish(); const double sp = 60 / bpm; const bool loop = t.loop; const int one = (int) std::llround (t.len * sp * sr), tail = loop ? 0 : (int) (juce::jmin (6.0, room (roomIdx).secs + 1.0) * sr), total = loop ? one * 2 : one + tail;
    auto E = std::make_unique<Ensemble>(); const int B = 512; E->prepare (sr, B, roomIdx); juce::AudioBuffer<float> out (2, total); out.clear(); size_t k = 0; int pass = 0;
    for (int i = 0; i < total; i += B)
    {
        const int n = juce::jmin (B, total - i);
        for (;;)
        {
            if (k >= t.ev.size()) { if (loop && pass == 0) { pass = 1; k = 0; } else break; }
            if (t.ev.empty()) break; const auto& e = t.ev[k]; const int at = (int) std::llround ((e.t + pass * t.len) * sp * sr); if (at >= i + n) break;
            if (only == -2 || only == e.ch) E->start (e.ins, e.p, e.d * sp, e.v, e.ch < 0 ? 1 : t.g[(size_t) e.ch], e.ch < 0 ? 0 : t.pan[(size_t) e.ch], juce::jmax (0, e.ch), false, juce::jmax (0, at - i), bpm); ++k;
        }
        E->process (out.getWritePointer (0, i), out.getWritePointer (1, i), n);
    }
    if (loop) { juce::AudioBuffer<float> o (2, one); for (int c = 0; c < 2; ++c) o.copyFrom (c, 0, out, c, one, one); o.applyGain (vol); return o; }
    out.applyGain (vol); return out;
}
} // namespace cs
