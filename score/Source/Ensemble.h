// Crate Score and Crate Instrument - the voices, the room they share and how loud they add up to
#pragma once
#include "Synth.h"

namespace cs
{
struct Room { const char* id; const char* name; float send; double secs; };
inline const Room& room (int i) { static const Room r[] = { { "dry", "Close", 0.06f, 1 }, { "stage", "Stage", 0.2f, 1.6 }, { "hall", "Hall", 0.34f, 2.8 }, { "vast", "Vast", 0.55f, 4.8 } }; return r[juce::jlimit (0, 3, i)]; }
inline void panGains (float p, float& l, float& r) { const float a = (juce::jlimit (-1.0f, 1.0f, p) + 1) * juce::MathConstants<float>::pi * 0.25f; l = std::cos (a); r = std::sin (a); }

class Ensemble
{
public:
    static constexpr int kVoices = 192, kCh = 64;
    void prepare (double rate, int block, int roomIdx) { sr = rate; for (auto& v : voices) v.on = false; const int n = juce::jmax (64, block); for (auto* b : { &bus, &wet }) { b->setSize (2, n); b->clear(); } hall.prepare (sr); setRoom (roomIdx); glue.prepare (sr); for (auto& f : hp) { f.clear(); f.high (160, 1, sr); } for (auto& c : cur) c = 1; for (auto& c : tgt) c = 1; }
    void setRoom (int i) { hall.set (Hall::make (room (i).secs, sr, hall.fftOrder())); send = room (i).send; }
    std::shared_ptr<Hall::IR> makeRoom (int i) const { return Hall::make (room (i).secs, sr, hall.fftOrder()); }
    void takeRoom (std::shared_ptr<Hall::IR> ir, float s) { hall.set (std::move (ir)); send = s; }
    int hallOrder() const { return hall.fftOrder(); }
    void start (int ins, int note, double secs, float vel, float gain, float pan, int ch, bool live, int wait, double bpm, int tag = 0)
    {
        auto place = [&] (Voice& v) { v.ch = ch & (kCh - 1); v.live = live; float a, b; panGains (pan * 0.8f, a, b); if (v.mode > 0 && v.mode != 3) { a *= 1.41421f; b *= 1.41421f; } v.panL = a * gain; v.panR = b * gain; if (v.mode == 0 && ins >= FxImpact && ins < 256) { v.lev = 0.55f; v.panL = v.panR = gain; } v.tag = tag; v.bend = bend; };
        auto free = [&] () -> Voice& { for (auto& x : voices) if (! x.on) return x; Voice* v = &voices[0]; double best = -1; for (auto& x : voices) { const double a = x.t / x.end; if (a > best) { best = a; v = &x; } } return *v; }; auto dice = [&] { seed = seed * 1664525u + 1013904223u; return seed; };
        if (ins >= FxImpact && ins < 256) { auto& v = free(); v.start (ins, note, secs, vel, wait, sr, bpm, dice()); place (v); return; }
        const auto& P = sounds().patch (ins); if (! P.old && P.base == Kit) { auto& v = free(); v.startKit (note, P.v[pBr], P.v[pBo], P.v[pRl], P.v[pDr], secs, vel, wait, sr); place (v); return; } if (! P.old && sounds().defs[(size_t) P.base].arts.empty()) { auto& v = free(); v.startSynth (P, (float) note, secs, vel, wait, sr, bpm, dice()); place (v); return; }
        Sounds::Use u[4]; const int n = sounds().uses (P, (float) note, secs, u); bool any = false; ++turn;
        for (int i = 0; i < n; ++i) { if (u[i].s == nullptr) continue; auto* z = Sounds::pick (*u[i].s, u[i].note, vel, turn, false); if (z == nullptr) continue; if (z->data.load() == nullptr) { z->wanted = true; z = Sounds::pick (*u[i].s, u[i].note, vel, turn, true); if (z == nullptr || std::abs (z->n - u[i].note) > 9) continue; } auto& v = free(); if (v.startSample (P, u[i], *z, secs, vel, wait, sr, bpm, dice())) { place (v); any = true; } else v.on = false; }
        if (! any) { auto& v = free(); v.start (P.base, note, secs, vel, wait, sr, bpm, dice()); place (v); }   // no recording to hand yet: the synth it had before
    }
    void releaseAll (double secs = 0.25) { for (auto& v : voices) v.release (secs); }
    void releaseLive (int ch) { for (auto& v : voices) if (v.live && v.ch == ch) v.release (0.12); }
    void releaseTag (int tag, double secs) { for (auto& v : voices) if (v.on && v.tag == tag) v.release (secs); }
    // a key came up: the note ends the way it would have if its length had been known
    void letGo (int tag) { for (auto& v : voices) if (v.on && v.tag == tag) v.letGo(); }
    void setBend (double b) { bend = b; for (auto& v : voices) v.bend = b; }
    double bend = 1; bool glued = true;   // glued: the light compression that holds a whole ensemble together
    int sounding() const { int n = 0; for (auto& v : voices) n += v.on; return n; }
    void setPart (int ch, float g, bool now = false) { ch &= kCh - 1; tgt[(size_t) ch] = g; if (now) cur[(size_t) ch] = g; }
    // writes n samples (n no longer than the block it was prepared for)
    void process (float* l, float* r, int n)
    {
        while (n > 0) { const int m = juce::jmin (n, bus.getNumSamples()); part (l, r, m); l += m; r += m; n -= m; }
    }
    double sr = 44100;
private:
    void part (float* l, float* r, int n)
    {
        bus.clear(); float* a = bus.getWritePointer (0); float* b = bus.getWritePointer (1); const float k = 1 - std::exp (-(float) n / (0.09f * (float) sr)); std::array<float, kCh> nx; for (size_t c = 0; c < kCh; ++c) nx[c] = cur[c] + (tgt[c] - cur[c]) * k;
        for (auto& v : voices) if (v.on) { if (v.live) v.render (a, b, n, cur[(size_t) v.ch], nx[(size_t) v.ch]); else v.render (a, b, n, 1, 1); }
        cur = nx; bus.applyGain (0, n, 0.8f); float* w0 = wet.getWritePointer (0); float* w1 = wet.getWritePointer (1); juce::FloatVectorOperations::copy (w0, a, n); juce::FloatVectorOperations::copy (w1, b, n);
        for (float* w : { w0, w1 }) juce::FloatVectorOperations::multiply (w, send, n); hall.process (w0, w1, n);
        for (int i = 0; i < n; ++i) { l[i] = a[i] + hp[0].run (w0[i]); r[i] = b[i] + hp[1].run (w1[i]); }
        if (glued) glue.process (l, r, n); const float out = glued ? 0.9f : 1.031f;   /* what the compression adds, so a part is as loud either way */ juce::FloatVectorOperations::multiply (l, out, n); juce::FloatVectorOperations::multiply (r, out, n);
        auto soft = [] (float x) { const float a = std::abs (x); return a < 0.85f ? x : std::copysign (0.85f + 0.14f * std::tanh ((a - 0.85f) / 0.14f), x); }; for (int i = 0; i < n; ++i) { l[i] = soft (l[i]); r[i] = soft (r[i]); }   // the loudest hits round off instead of clipping
    }
    std::array<Voice, kVoices> voices; std::array<float, kCh> cur, tgt; juce::AudioBuffer<float> bus, wet; Hall hall; Glue glue; Biquad hp[2]; float send = 0.3f; juce::uint32 seed = 77; int turn = 0;
};

} // namespace cs
