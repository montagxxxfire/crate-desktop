// PocketKit - the real-time engine. Eight pads (synth or sample), the chopped break, a percussion loop, the step
// sequencer locked to the host, room, drive and output. Nothing here allocates or waits while audio runs.
#pragma once
#include <JuceHeader.h>
#include "DrumEngine.h"
#include "Genres.h"
#include "Slices.h"
#include "Fills.h"

namespace pkit
{
constexpr int kPads = pk::kNumVoices, kSteps = pk::kNumSteps, kMaxBars = 4;
constexpr int kRest = -1, kHold = -2;      // break steps: silence, or let the slice before carry on
struct Cut { int from = 0, to = 0; float shift = 0; };      // a slice; shift: how far off the grid it was played, in steps

struct SampleData : public juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<SampleData>;
    juce::AudioBuffer<float> audio;
    double rate = 44100.0;
    juce::String name, path;
    double beats = 4.0;       // loops only
    float gain = 1.0f;        // loops only: brings every loop to a steady level
    std::vector<Cut> cuts;    // breaks only
    std::vector<Ptr> alts;    // pads only: the same drum hit softer and harder, several takes of each (softest first)
    int takes = 1;
    bool straight = false;    // breaks only: played on the grid, so it takes the kit's swing
};

// everything the sequencer plays; written by the window, read by the audio thread
struct Pattern
{
    std::atomic<float> steps[kMaxBars][kPads][kSteps];
    std::atomic<int> rolls[kMaxBars][kPads][kSteps];       // 0 or 1: one hit; 2 and up: that many, evenly spaced; kFlam: a grace note first
    std::atomic<float> tune[kMaxBars][kPads][kSteps];      // semitones, for this hit only: how one tom plays a whole fill
    std::atomic<float> ghost[kMaxBars][kSteps]; std::atomic<int> ghostPad[kMaxBars][kSteps];      // the ghost row: quiet hits, each on a drum of its own
    std::atomic<float> nudge[kPads];                        // ms behind (+) or ahead (-) of the beat
    std::atomic<int> bars { 1 };
    // the break: which slice each step plays, and how
    struct Slice { std::atomic<int> slice { kRest }, rep { 1 }; std::atomic<float> level { 1.0f }, pitch { 0.0f }, pan { 0.0f }, len { 1.0f }, stretch { 1.0f }, slide { 0.0f }; std::atomic<bool> rev { false };
                   void set (const Slice& o) { slice = o.slice.load(); rep = o.rep.load(); level = o.level.load(); pitch = o.pitch.load(); pan = o.pan.load(); len = o.len.load(); stretch = o.stretch.load(); slide = o.slide.load(); rev = o.rev.load(); }
                   void plain (int s) { slice = s; rep = 1; level = 1.0f; pitch = 0.0f; pan = 0.0f; len = 1.0f; stretch = 1.0f; slide = 0.0f; rev = false; } };
    Slice brk[kMaxBars][kSteps];
    std::atomic<int> brkBars { 1 };
    Pattern() { clear(); for (auto& n : nudge) n = 0.0f; }
    void clear() { for (auto& b : steps) for (auto& v : b) for (auto& s : v) s = 0.0f; for (auto& b : rolls) for (auto& v : b) for (auto& s : v) s = 0; for (auto& b : tune) for (auto& v : b) for (auto& s : v) s = 0.0f; clearGhosts(); }
    void clearGhosts() { for (auto& b : ghost) for (auto& s : b) s = 0.0f; for (auto& b : ghostPad) for (auto& s : b) s = pk::Snare; }
    void copyFrom (const Pattern& o)
    {
        for (int b = 0; b < kMaxBars; ++b) for (int v = 0; v < kPads; ++v) for (int s = 0; s < kSteps; ++s) { steps[b][v][s] = o.steps[b][v][s].load(); rolls[b][v][s] = o.rolls[b][v][s].load(); tune[b][v][s] = o.tune[b][v][s].load(); }
        for (int b = 0; b < kMaxBars; ++b) for (int s = 0; s < kSteps; ++s) { ghost[b][s] = o.ghost[b][s].load(); ghostPad[b][s] = o.ghostPad[b][s].load(); }
        for (int b = 0; b < kMaxBars; ++b) for (int s = 0; s < kSteps; ++s) brk[b][s].set (o.brk[b][s]);
        for (int v = 0; v < kPads; ++v) nudge[v] = o.nudge[v].load();
        bars = o.bars.load(); brkBars = o.brkBars.load();
    }
};

struct Controls
{
    pk::VoiceParams pad[kPads];
    bool audible[kPads] { true, true, true, true, true, true, true, true };
    float swing = 0, drive = 0, outDb = 0, room = 0, breakLevel = 0.75f, loopLevel = 0.7f;
    float ghostLevel = 0.6f; bool ghostOn = true, padsOn = true, breakOn = false, loopOn = false, separate = false;      // separate: each pad on its own output instead of the main one
    float brTune = 0, brLen = 1, brLow = 20, brHigh = 20000, brDrive = 0, brCrush = 0, brPunch = 0.5f, brGroove = 1;
};
struct Transport { bool playing = false; double ppq = 0, bpm = 120; };

// one pad playing a sample, shaped by the same seven controls as the synth
class SampleVoice
{
public:
    // 'alt' picks one of its layers; the voice holds on to the whole set, so nothing is freed while audio runs
    void start (SampleData::Ptr s, float velocity, const pk::VoiceParams& p, float sr, int alt = -1)
    {
        owner = std::move (s); d = owner.get(); if (d != nullptr && alt >= 0 && alt < (int) d->alts.size()) d = d->alts[(size_t) alt].get();
        if (d == nullptr || d->audio.getNumSamples() < 2) { on = false; return; }
        on = true; pos = 0; t = 0; vel = velocity;
        inc = d->rate / sr * std::pow (2.0, p.tune / 12.0);
        fadeCoef = 1.0f; env = 1.0f;
        const float secs = std::min (1.5f, (float) (d->audio.getNumSamples() / d->rate));
        envCoef = p.decay < 0.995f ? pk::decayCoef (std::max (0.01f, p.decay * p.decay * secs), sr) : 1.0f;      // full length from 1 up
        const float tone = juce::jlimit (0.0f, 1.0f, p.tone);
        filt = tone < 0.49f ? 1 : tone > 0.51f ? 2 : 0;
        for (auto& f : bq)
        {
            f.reset();
            if (filt == 1) f.set (pk::Biquad::LowPass, 18000.0f * std::pow (2.0f, -(0.5f - tone) * 14.0f), 0.7f, sr);
            if (filt == 2) f.set (pk::Biquad::HighPass, 20.0f * std::pow (2.0f, (tone - 0.5f) * 16.0f), 0.7f, sr);
        }
        punch = (juce::jlimit (0.0f, 1.0f, p.punch) - 0.5f) * 2.0f; click = 1.0f; clickCoef = pk::decayCoef (0.03f, sr);
        grit = juce::jlimit (0.0f, 1.0f, p.grit);
        hold = 1 + (int) (grit * grit * 12.0f * sr / 44100.0f); count = 0; held[0] = held[1] = 0;
        crush = std::pow (2.0f, 15.0f - 11.0f * grit);
    }
    void fade (float seconds, float sr) { if (on) fadeCoef = std::min (fadeCoef, pk::decayCoef (seconds, sr)); }
    bool active() const { return on; }
    void release() { owner = nullptr; d = nullptr; on = false; }
    void render (float& l, float& r)
    {
        const int n = d->audio.getNumSamples(), i = (int) pos;
        if (i >= n) { on = false; return; }
        const float f = (float) (pos - i);
        float o[2];
        const int ch = d->audio.getNumChannels();
        for (int c = 0; c < 2; ++c)
        {
            if (c >= ch) { o[1] = o[0]; break; }
            const float* x = d->audio.getReadPointer (c);
            const float a = i > 0 ? x[i - 1] : 0.0f, b = x[i], e = i + 1 < n ? x[i + 1] : 0.0f, g = i + 2 < n ? x[i + 2] : 0.0f;
            const float k0 = (e - a) * 0.5f, k1 = a - 2.5f * b + 2.0f * e - 0.5f * g, k2 = 0.5f * (g - a) + 1.5f * (b - e);
            o[c] = ((k2 * f + k1) * f + k0) * f + b;
        }
        if (filt != 0) { o[0] = bq[0].process (o[0]); o[1] = bq[1].process (o[1]); }
        const float shape = 1.0f + punch * click;
        if (grit > 0.001f)
        {
            const float k = 1.0f + 3.0f * grit, norm = (1.0f + 0.3f * grit) / std::tanh (k);
            if (++count >= hold) { count = 0; held[0] = o[0] * shape; held[1] = o[1] * shape; }
            for (int c = 0; c < 2; ++c) o[c] = std::tanh (std::round (held[c] * crush) / crush * k) * norm;
        }
        else { o[0] *= shape; o[1] *= shape; }
        const float g = env * fadeEnv() * vel;
        l += o[0] * g; r += o[1] * g;
        env *= envCoef; click *= clickCoef; pos += inc; ++t;
        if (env < 1.0e-4f || fadeNow < 1.0e-3f) on = false;
    }
private:
    float fadeEnv() { if (t == 0) fadeNow = 1.0f; fadeNow *= fadeCoef; return fadeNow; }
    SampleData::Ptr owner; const SampleData* d = nullptr;
    bool on = false;
    double pos = 0, inc = 1;
    juce::int64 t = 0;
    float vel = 1, env = 1, envCoef = 1, fadeCoef = 1, fadeNow = 1, punch = 0, click = 0, clickCoef = 0, grit = 0, crush = 1, held[2] {};
    int filt = 0, hold = 1, count = 0;
    pk::Biquad bq[2];
};

// one slice of a break
class SliceVoice
{
public:
    void start (SampleData::Ptr s, const Cut& c, float gl, float gr, double ratio, bool reverse, int samples, float punchAmt, float sr, float stretchBy = 1, float slideBy = 0)
    {
        d = std::move (s); if (d == nullptr) { on = false; return; }
        cut = c; l = gl; r = gr; inc = ratio * d->rate / sr; rev = reverse; left = std::max (32, samples); pos = 0; t = 0; on = true; fadeNow = 1; fadeCoef = 1; click = 1; clickCoef = pk::decayCoef (0.03f, sr); punch = punchAmt; stretch = std::max (1.0f, stretchBy); grain = 0.042 * d->rate; bend = std::abs (slideBy) > 0.01f ? std::pow (2.0, slideBy / 12.0 / left) : 1.0;
    }
    void fade (float sr) { if (on) fadeCoef = pk::decayCoef (0.008f, sr); }
    bool active() const { return on; }
    void release() { d = nullptr; on = false; }
    void render (float& L, float& R)
    {
        const int n = d->audio.getNumSamples(), ch = d->audio.getNumChannels(); const double len = cut.to - cut.from;
        if (rev && pos >= len * stretch) { on = false; return; }
        float g = std::min (1.0f, (float) (t + 1) / 24.0f) * std::min (1.0f, (float) left / 96.0f) * fadeNow * (1.0f + punch * click);
        // stretched the way an old sampler did it: short pieces repeated, so it grinds instead of changing pitch
        double at = pos, next = 0; float mix = 0;
        if (stretch > 1.01f) { const double k = std::floor (pos / grain), o = pos - k * grain; at = k * grain / stretch + o; if (o > grain * 0.75) { next = (k + 1) * grain / stretch + (o - grain); mix = (float) ((o / grain - 0.75) * 4); } }
        for (int c = 0; c < 2; ++c)
        {
            const float* x = d->audio.getReadPointer (std::min (c, ch - 1));
            auto read = [&] (double p) { return rev ? readSlice (x, len - 1 - p, cut.from, cut.to, n) : readSlice (x, p, cut.from, cut.to, n); };
            float q = read (at); if (mix > 0) q += (read (std::max (0.0, next)) - q) * mix;
            (c ? R : L) += q * g * (c ? r : l);
        }
        pos += inc; inc *= bend; ++t; fadeNow *= fadeCoef; click *= clickCoef;
        if (--left <= 0 || fadeNow < 1.0e-3f) on = false;
    }
private:
    SampleData::Ptr d; Cut cut; bool on = false, rev = false; double pos = 0, inc = 1, grain = 2000, bend = 1; float stretch = 1, l = 1, r = 1, fadeNow = 1, fadeCoef = 1, click = 0, clickCoef = 0, punch = 0; int left = 0, t = 0;
};

class Engine
{
public:
    Pattern pattern;
    std::atomic<int> playStep { -1 };              // for the window: 0..63, -1 when stopped
    std::atomic<float> ghostGlow { 0 };
    std::atomic<float> hitGlow[kPads] {};          // last velocity, faded by the window
    // the pads that fired in the block just done, for sending on as MIDI (audio thread only)
    template <typename F> void eachHit (F&& f) const { for (int i = 0; i < numEvents; ++i) if (events[i].v < kPads && events[i].vel > 0) f (events[i].at, events[i].v, events[i].vel); }

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (int v = 0; v < kPads; ++v) { synth[v].prepare (v, sr); gsyn[v].prepare (v, sr); }
        for (auto& s : gsmp) s.release();
        for (auto& s : slices) s.release();
        for (auto& f : brF) f.reset();
        for (auto& s : since) s = 1 << 28;
        lowNow = highNow = -1; heldN = 0;
        verb.setSampleRate (sampleRate); verb.reset();
        for (auto& a : smp) for (auto& s : a) s.release();
        preview.release();
        for (auto& g : gainL) g = 0; for (auto& g : gainR) g = 0;
        loopGain = 0; expected = -1; roomNow = 0;
    }

    // hand over sounds (from any thread but the audio one)
    void setPad (int v, SampleData::Ptr s)     { keep (s); const juce::SpinLock::ScopedLockType l (swap); padNext[v] = s; }
    void setLoop (SampleData::Ptr s)           { keep (s); const juce::SpinLock::ScopedLockType l (swap); loopNext = s; }
    void setBreak (SampleData::Ptr s)          { keep (s); const juce::SpinLock::ScopedLockType l (swap); breakNext = s; }
    void playPreview (SampleData::Ptr s)       { keep (s); const juce::SpinLock::ScopedLockType l (swap); previewNext = s; previewGo = true; }
    void hit (int v, float velocity)           { pending[v] = velocity; }
    // drop sounds nothing plays any more; call now and then from the message thread
    void tidy() { const juce::ScopedLock l (poolLock); for (int i = pool.size(); --i >= 0;) if (pool.getObjectPointerUnchecked (i)->getReferenceCount() == 1) pool.remove (i); }

    // 'out' is the main pair; padOut[v] is null, or a pair of its own for that pad
    void process (float* const* out, float* (*padOut)[2], int n, const Controls& c, const Transport& tr, const juce::MidiBuffer* midi)
    {
        takeSounds();
        const int bars = juce::jlimit (1, kMaxBars, pattern.bars.load());

        // what happens in this block, in order
        numEvents = 0;
        for (int v = 0; v < kPads; ++v) { const float vel = pending[v].exchange (0.0f); if (vel > 0) add (0, v, vel); }
        if (midi != nullptr)
            for (const auto m : *midi)
            {
                const auto msg = m.getMessage();
                if (msg.isNoteOn()) { const int v = pk::voiceForNote (msg.getNoteNumber()); if (v >= 0) add (juce::jlimit (0, n - 1, m.samplePosition), v, msg.getFloatVelocity()); }
            }
        const double perSample = tr.bpm / 60.0 / sr;
        double ppq = tr.ppq;
        if (tr.playing)
        {
            // hosts report a position that wobbles by a hair; carry on from where the last block ended unless it really moved
            const bool jumped = ! (expected >= 0 && std::abs (ppq - expected) < 0.002); if (! jumped) ppq = expected;
            const double end = ppq + n * perSample;
            // steps can land early or late (feel, swing, a break's own groove) or split into rolls, so look a little either side
            const long long k0 = (long long) std::floor (ppq * 4.0) - 2, k1 = (long long) std::floor (end * 4.0) + 2;
            const double from = jumped ? ppq - 0.12 : ppq, msBeat = tr.bpm / 60000.0;
            auto place = [&] (double at, int v, float vel, int step, float tune = 0, bool ghost = false) {
                if (at < from || at >= end || at < 0 - 0.12) return;
                const int who = ghost ? kPads + 1 : v < kPads ? v : kPads; if (at < ppq && since[who] < (int) (0.05f * sr)) return;      // the host looped just as this hit was played early
                const int off = juce::jlimit (0, n - 1, (int) ((at - ppq) / perSample));
                add (off, v, vel, step, tune, ghost); since[who] = -off;
            };
            const int bb = juce::jlimit (1, kMaxBars, pattern.brkBars.load()), len = bars * kSteps, blen = bb * kSteps;
            for (long long k = k0; k <= k1; ++k)
            {
                const double sw = (k & 1) ? c.swing : 0.0; const int i = (int) (((k % len) + len) % len), s = i % kSteps;
                for (int v = 0; v < kPads; ++v)
                {
                    const float vel = pattern.steps[i / kSteps][v][s].load (std::memory_order_relaxed); if (vel <= 0 || ! c.padsOn) continue;
                    const double at = ((double) k + sw) * 0.25, nd = pattern.nudge[v].load (std::memory_order_relaxed) * msBeat;
                    const int rl = pattern.rolls[i / kSteps][v][s].load (std::memory_order_relaxed), reps = rl == kFlam ? 1 : juce::jlimit (1, 8, rl); const float tn = pattern.tune[i / kSteps][v][s].load (std::memory_order_relaxed);
                    if (rl == kFlam && (at >= ppq - 1.0e-9 || at + nd >= ppq)) place (at + nd - 27.0 * msBeat, v, vel * 0.4f, 0, tn);
                    for (int q = 0; q < reps; ++q) if (const double grid = at + 0.25 * q / reps; grid >= ppq - 1.0e-9 || grid + nd >= ppq) place (grid + nd, v, reps == 1 ? vel : vel * (0.7f + 0.3f * (float) (q + 1) / (float) reps), 0, tn);
                }
                if (c.ghostOn) if (const float vel = pattern.ghost[i / kSteps][s].load (std::memory_order_relaxed); vel > 0) { const int v = pattern.ghostPad[i / kSteps][s].load (std::memory_order_relaxed) & 7; const double at = ((double) k + sw) * 0.25, nd = (double) pattern.nudge[v].load (std::memory_order_relaxed) * msBeat; if (at >= ppq - 1.0e-9 || at + nd >= ppq) place (at + nd, v, vel, 0, 0, true); }
                if (! c.breakOn || breakData == nullptr) continue;
                const int bi = (int) (((k % blen) + blen) % blen); const auto& b = pattern.brk[bi / kSteps][bi % kSteps]; const int sl = b.slice;
                if (sl == kRest) { place ((double) k * 0.25, 200, 1, 0); continue; }
                if (sl < 0 || sl >= (int) breakData->cuts.size()) continue;
                const double shift = breakData->straight ? sw : (double) breakData->cuts[(size_t) sl].shift * c.brGroove + sw * (1.0 - c.brGroove);
                const int reps = juce::jlimit (1, 8, b.rep.load());
                for (int q = 0; q < reps; ++q) { const double at = ((double) k + shift + (double) q / reps) * 0.25; if (at >= ppq || ((double) k + (double) q / reps) * 0.25 >= ppq - 1.0e-9) place (at, 100, b.level, bi); }
            }
            expected = end;
            const int st = (int) std::floor (end * 4.0);
            playStep = ((st % len) + len) % len;
        }
        else { if (expected >= 0) for (auto& s : slices) s.fade (sr); expected = -1; playStep = -1; }
        for (auto& s : since) s = std::min (1 << 28, s + n);
        stepSamples = 0.25 / perSample; brTuneNow = c.brTune; brLenNow = c.brLen; brPunchNow = (juce::jlimit (0.0f, 1.0f, c.brPunch) - 0.5f) * 2.0f;
        if (std::abs (c.brLow - lowNow) > 0.5f) { lowNow = c.brLow; for (int q = 0; q < 2; ++q) brF[q].set (pk::Biquad::HighPass, lowNow, 0.7f, sr); }
        if (std::abs (c.brHigh - highNow) > 0.5f) { highNow = c.brHigh; for (int q = 2; q < 4; ++q) brF[q].set (pk::Biquad::LowPass, std::min (highNow, 0.45f * sr), 0.7f, sr); }
        const float bk = 1.0f + c.brDrive * 7.0f, bn = 1.0f / std::tanh (bk), bits = std::pow (2.0f, 15.0f - 11.0f * c.brCrush); const int hold = 1 + (int) (c.brCrush * c.brCrush * 14.0f * sr / 44100.0f);
        for (int i = 1; i < numEvents; ++i) { const Ev x = events[i]; int j = i; while (j > 0 && events[j - 1].at > x.at) { events[j] = events[j - 1]; --j; } events[j] = x; }   // in place: std::stable_sort can allocate

        float tl[kPads], trr[kPads];
        for (int v = 0; v < kPads; ++v)
        {
            const float a = (juce::jlimit (-1.0f, 1.0f, c.pad[v].pan) + 1.0f) * juce::MathConstants<float>::pi * 0.25f, lv = c.audible[v] ? c.pad[v].level * 1.41421356f * 0.8f : 0.0f;
            tl[v] = std::cos (a) * lv; trr[v] = std::sin (a) * lv;
        }
        const float smooth = 1.0f - std::exp (-1.0f / (0.008f * sr));
        const float room = juce::jlimit (0.0f, 1.0f, c.room);
        if (std::abs (room - roomNow) > 1.0e-4f)
        {
            juce::Reverb::Parameters p;
            p.roomSize = 0.35f + room * 0.5f; p.damping = 0.55f; p.wetLevel = room * 0.45f; p.dryLevel = 1.0f; p.width = 1.0f; p.freezeMode = 0.0f;
            verb.setParameters (p);
            if (roomNow < 0.005f && room >= 0.005f) verb.reset();
            roomNow = room;
        }

        int e = 0;
        for (int i = 0; i < n; ++i)
        {
            while (e < numEvents && events[e].at <= i) fire (events[e++], c);
            float L = 0, R = 0;
            for (int v = 0; v < kPads; ++v)
            {
                gainL[v] += (tl[v] - gainL[v]) * smooth; gainR[v] += (trr[v] - gainR[v]) * smooth;
                float l = 0, r = 0;
                if (synth[v].isActive()) l = r = synth[v].render();
                for (auto& s : smp[v]) if (s.active()) s.render (l, r);
                if (gsyn[v].isActive()) { const float q = gsyn[v].render() * gvel[v]; l += q; r += q; }
                for (int q = 0; q < 4; ++q) if (gsmpPad[q] == v && gsmp[q].active()) gsmp[q].render (l, r);
                l *= gainL[v]; r *= gainR[v];
                if (c.separate && padOut != nullptr && padOut[v][0] != nullptr) { padOut[v][0][i] = l; padOut[v][1][i] = r; }
                else { L += l; R += r; }
            }
            {
                float q[2] = { 0, 0 };
                for (auto& s : slices) if (s.active()) s.render (q[0], q[1]);
                if (c.brCrush > 0.005f) { if (++heldN >= hold) { heldN = 0; heldB[0] = std::round (q[0] * bits) / bits; heldB[1] = std::round (q[1] * bits) / bits; } q[0] = heldB[0]; q[1] = heldB[1]; }
                for (int w = 0; w < 2; ++w) { if (c.brDrive > 0.005f) q[w] = std::tanh (q[w] * bk) * bn; if (lowNow > 21.0f) q[w] = brF[w].process (q[w]); if (highNow < 19500.0f) q[w] = brF[w + 2].process (q[w]); }
                L += q[0] * c.breakLevel * 0.8f; R += q[1] * c.breakLevel * 0.8f;
            }
            loop (L, R, ppq + i * perSample, tr.playing && c.loopOn, c.loopLevel * 0.8f, smooth);
            out[0][i] = L; out[1][i] = R;
        }
        if (roomNow >= 0.005f) verb.processStereo (out[0], out[1], n);
        const float g = juce::Decibels::decibelsToGain (c.outDb), k = 1.0f + c.drive * 5.0f, norm = 1.0f / std::tanh (k);
        for (int i = 0; i < n; ++i)
        {
            float l = out[0][i], r = out[1][i];
            if (c.drive > 0.001f) { l = std::tanh (l * k) * norm; r = std::tanh (r * k) * norm; }
            outGain += (g - outGain) * smooth;
            l *= outGain; r *= outGain;
            if (preview.active()) { float a = 0, b = 0; preview.render (a, b); l += a * 0.8f; r += b * 0.8f; }
            out[0][i] = ceiling (l); out[1][i] = ceiling (r);
        }
    }

private:
    struct Ev { int at, v; float vel; int step; float tune; bool ghost; };
    void add (int at, int v, float vel, int step = 0, float tune = 0, bool ghost = false) { if (numEvents < (int) std::size (events)) events[numEvents++] = { at, v, vel, step, tune, ghost }; }
    static float ceiling (float x) { const float a = std::abs (x); if (a <= 0.9f) return x; const float y = 0.9f + 0.1f * std::tanh ((a - 0.9f) * 10.0f); return x < 0 ? -y : y; }

    void fire (const Ev& ev, const Controls& c)
    {
        if (ev.v == 200) { for (auto& s : slices) s.fade (sr); return; }
        if (ev.v == 100) { fireSlice (ev); return; }
        const int v = ev.v; auto P = c.pad[v]; P.tune += ev.tune;
        if (ev.ghost) { fireGhost (v, juce::jlimit (0.0f, 1.0f, ev.vel * c.ghostLevel / 0.6f), P); return; }
        hitGlow[v] = ev.vel;
        if (v == pk::ClosedHat) { synth[pk::OpenHat].choke(); for (auto& s : smp[pk::OpenHat]) s.fade (0.03f, sr); }
        if (pad[v] == nullptr) { for (auto& s : smp[v]) s.fade (0.01f, sr); synth[v].trigger (ev.vel, P); return; }
        synth[v].choke();
        for (auto& s : smp[v]) s.fade (0.01f, sr);     // the last hit gives way to this one without a click
        turn[v] ^= 1;
        int alt = -1;
        if (const int have = (int) pad[v]->alts.size(); have > 0) { const int t = std::max (1, pad[v]->takes), levels = std::max (1, have / t); alt = juce::jlimit (0, levels - 1, (int) (ev.vel * (float) levels)) * t + (take[v]++ % t); }
        smp[v][turn[v]].start (pad[v], ev.vel, P, sr, alt);
    }
    // the same drum barely touched: on voices of its own, so it never cuts the main hit short; darker, shorter and softer at the front
    void fireGhost (int v, float vel, pk::VoiceParams P)
    {
        ghostGlow = vel; vel *= 0.8f; P.punch *= 0.6f; P.tone = juce::jlimit (0.0f, 1.0f, P.tone - 0.05f); P.tune += ((ghostTake * 7) % 5 - 2) * 0.08f; ++ghostTake;
        if (pad[v] == nullptr) { P.decay = std::max (0.1f, P.decay * 0.7f); gvel[v] = 1; gsyn[v].trigger (vel, P); return; }
        P.decay = std::min (P.decay, 0.86f); int alt = -1; if (const int have = (int) pad[v]->alts.size(); have > 0) { const int t = std::max (1, pad[v]->takes), levels = std::max (1, have / t); alt = juce::jlimit (0, levels - 1, (int) (vel * (float) levels)) * t + (take[v]++ % t); }
        for (int q = 0; q < 4; ++q) if (gsmpPad[q] == v) gsmp[q].fade (0.012f, sr); turnG = (turnG + 1) & 3; gsmpPad[turnG] = v; gsmp[turnG].start (pad[v], vel, P, sr, alt);
    }
    void fireSlice (const Ev& ev)
    {
        if (breakData == nullptr) return;
        const auto& b = pattern.brk[ev.step / kSteps][ev.step % kSteps]; const int sl = b.slice; if (sl < 0 || sl >= (int) breakData->cuts.size()) return;
        // it lasts until the next step that isn't a hold
        const int blen = juce::jlimit (1, kMaxBars, pattern.brkBars.load()) * kSteps; int steps = 1;
        while (steps < blen) { const int i = (ev.step + steps) % blen; if (pattern.brk[i / kSteps][i % kSteps].slice != kHold) break; ++steps; }
        const int reps = juce::jlimit (1, 8, b.rep.load()); const float a = (juce::jlimit (-1.0f, 1.0f, b.pan.load()) + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        for (auto& s : slices) s.fade (sr);
        turnB ^= 1;
        slices[turnB].start (breakData, breakData->cuts[(size_t) sl], std::cos (a) * 1.41421356f * ev.vel, std::sin (a) * 1.41421356f * ev.vel, std::pow (2.0, (b.pitch + brTuneNow) / 12.0), b.rev, (int) (stepSamples * (reps > 1 ? 1.0 / reps : steps + 0.25) * juce::jlimit (0.05f, 1.0f, b.len * brLenNow)), brPunchNow, sr, b.stretch, b.slide);
    }
    // the loop follows the song position, so it's always in time (its pitch moves with the tempo)
    void loop (float& L, float& R, double ppq, bool on, float level, float smooth)
    {
        const bool have = loopData != nullptr && loopData->audio.getNumSamples() > 8;
        loopGain += ((on && have ? level * loopData->gain : 0.0f) - loopGain) * smooth;
        if (! have || loopGain < 1.0e-5f) return;
        const int n = loopData->audio.getNumSamples();
        double ph = ppq / loopData->beats; ph -= std::floor (ph);
        const double p = ph * n; const int i = std::min (n - 1, (int) p), j = i + 1 < n ? i + 1 : 0;
        const float f = (float) (p - i);
        for (int c = 0; c < 2; ++c)
        {
            const float* x = loopData->audio.getReadPointer (std::min (c, loopData->audio.getNumChannels() - 1));
            (c == 0 ? L : R) += (x[i] + (x[j] - x[i]) * f) * loopGain;
        }
    }
    void takeSounds()
    {
        const juce::SpinLock::ScopedTryLockType l (swap);
        if (! l.isLocked()) return;
        for (int v = 0; v < kPads; ++v) pad[v] = padNext[v];
        loopData = loopNext; breakData = breakNext;
        if (previewGo) { previewGo = false; pk::VoiceParams p; p.level = 1; preview.release(); if (previewNext != nullptr) preview.start (previewNext, 1.0f, p, sr); }
    }
    // the pool holds every sound, so the audio thread never frees one
    void keep (SampleData::Ptr s) { if (s != nullptr) { const juce::ScopedLock l (poolLock); pool.addIfNotAlreadyThere (s); } }

    float sr = 44100.0f;
    pk::DrumVoice synth[kPads];
    SampleVoice smp[kPads][2], preview;
    pk::DrumVoice gsyn[kPads]; SampleVoice gsmp[4]; int gsmpPad[4] { -1, -1, -1, -1 }, turnG = 0, ghostTake = 0; float gvel[kPads] {};
    int turn[kPads] {}, take[kPads] {};
    SliceVoice slices[2]; int turnB = 0, since[kPads + 2] {}, heldN = 0;
    pk::Biquad brF[4]; float lowNow = -1, highNow = -1, brTuneNow = 0, brLenNow = 1, brPunchNow = 0, heldB[2] {}; double stepSamples = 5000;
    juce::Reverb verb;
    float gainL[kPads] {}, gainR[kPads] {}, loopGain = 0, roomNow = 0, outGain = 1.0f;
    double expected = -1;
    Ev events[1024];
    int numEvents = 0;
    std::atomic<float> pending[kPads] {};

    juce::SpinLock swap;
    SampleData::Ptr padNext[kPads], loopNext, breakNext, previewNext, pad[kPads], loopData, breakData;
    bool previewGo = false;
    juce::CriticalSection poolLock;
    juce::ReferenceCountedArray<SampleData> pool;
};
} // namespace pkit
