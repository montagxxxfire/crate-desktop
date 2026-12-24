// PocketKit - the real-time engine. Eight pads (synth or sample), the chopped break, a percussion loop, the step
// sequencer locked to the host, room, drive and output. Nothing here allocates or waits while audio runs.
#pragma once
#include <JuceHeader.h>
#include "DrumEngine.h"
#include "Genres.h"

namespace pkit
{
constexpr int kPads = pk::kNumVoices, kSteps = pk::kNumSteps, kMaxBars = 4;

struct SampleData : public juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<SampleData>;
    juce::AudioBuffer<float> audio;
    double rate = 44100.0;
    juce::String name, path;
    double beats = 4.0;       // loops only
    float gain = 1.0f;        // loops only: brings every loop to a steady level
};

// everything the sequencer plays; written by the window, read by the audio thread
struct Pattern
{
    std::atomic<float> steps[kMaxBars][kPads][kSteps];
    std::atomic<int> bars { 1 }, slice[kSteps], breakIndex { 0 };
    std::atomic<juce::uint32> breakSeed { 1 };
    Pattern() { clear(); for (auto& s : slice) s = -1; }
    void clear() { for (auto& b : steps) for (auto& v : b) for (auto& s : v) s = 0.0f; }
    void copyFrom (const Pattern& o)
    {
        for (int b = 0; b < kMaxBars; ++b) for (int v = 0; v < kPads; ++v) for (int s = 0; s < kSteps; ++s) steps[b][v][s] = o.steps[b][v][s].load();
        bars = o.bars.load(); breakIndex = o.breakIndex.load(); breakSeed = o.breakSeed.load();
        for (int s = 0; s < kSteps; ++s) slice[s] = o.slice[s].load();
    }
};

struct Controls
{
    pk::VoiceParams pad[kPads];
    bool audible[kPads] { true, true, true, true, true, true, true, true };
    float swing = 0, drive = 0, outDb = 0, room = 0, breakLevel = 0.75f, loopLevel = 0.7f;
    bool breakOn = false, loopOn = false;
};
struct Transport { bool playing = false; double ppq = 0, bpm = 120; };

// one pad playing a sample, shaped by the same seven controls as the synth
class SampleVoice
{
public:
    void start (SampleData::Ptr s, float velocity, const pk::VoiceParams& p, float sr)
    {
        d = std::move (s);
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
    void release() { d = nullptr; on = false; }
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
    SampleData::Ptr d;
    bool on = false;
    double pos = 0, inc = 1;
    juce::int64 t = 0;
    float vel = 1, env = 1, envCoef = 1, fadeCoef = 1, fadeNow = 1, punch = 0, click = 0, clickCoef = 0, grit = 0, crush = 1, held[2] {};
    int filt = 0, hold = 1, count = 0;
    pk::Biquad bq[2];
};

class Engine
{
public:
    Pattern pattern;
    std::atomic<int> playStep { -1 };              // for the window: 0..63, -1 when stopped
    std::atomic<float> hitGlow[kPads] {};          // last velocity, faded by the window

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (int v = 0; v < kPads; ++v) synth[v].prepare (v, sr);
        brk.prepare (sr);
        seedNow = 0;
        verb.setSampleRate (sampleRate); verb.reset();
        for (auto& a : smp) for (auto& s : a) s.release();
        preview.release();
        for (auto& g : gainL) g = 0; for (auto& g : gainR) g = 0;
        loopGain = 0; lastKey = -1; expected = -1; roomNow = 0;
    }

    // hand over sounds (from any thread but the audio one)
    void setPad (int v, SampleData::Ptr s)     { keep (s); const juce::SpinLock::ScopedLockType l (swap); padNext[v] = s; }
    void setLoop (SampleData::Ptr s)           { keep (s); const juce::SpinLock::ScopedLockType l (swap); loopNext = s; }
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
            if (expected >= 0 && std::abs (ppq - expected) < 0.002) ppq = expected; else lastKey = std::numeric_limits<long long>::min();
            const double end = ppq + n * perSample;
            const long long k0 = (long long) std::floor (ppq * 4.0) - 1, k1 = (long long) std::floor (end * 4.0);
            for (long long k = k0; k <= k1; ++k)
            {
                const double at = ((double) k + ((k & 1) ? c.swing : 0.0)) * 0.25;
                if (at < ppq || at >= end || k <= lastKey) continue;
                lastKey = k;
                const int off = juce::jlimit (0, n - 1, (int) ((at - ppq) / perSample)), len = bars * kSteps, i = (int) (((k % len) + len) % len), s = i % kSteps;
                for (int v = 0; v < kPads; ++v) { const float vel = pattern.steps[i / kSteps][v][s].load (std::memory_order_relaxed); if (vel > 0) add (off, v, vel); }
                const int sl = pattern.slice[s];
                if (c.breakOn && sl >= 0)
                {
                    int vs[4]; float vl[4];
                    const int h = pk::breakHits (pattern.breakIndex, sl, vs, vl);
                    for (int q = 0; q < h; ++q) add (off, 100 + vs[q], vl[q] * (s % 4 == 0 ? 1.0f : 0.85f));
                }
            }
            expected = end;
            const int len = bars * kSteps, st = (int) std::floor (end * 4.0);
            playStep = ((st % len) + len) % len;
        }
        else { expected = -1; lastKey = std::numeric_limits<long long>::min(); playStep = -1; }
        for (int i = 1; i < numEvents; ++i) { const Ev x = events[i]; int j = i; while (j > 0 && events[j - 1].at > x.at) { events[j] = events[j - 1]; --j; } events[j] = x; }   // in place: std::stable_sort can allocate

        if (const auto seed = pattern.breakSeed.load(); seed != seedNow) { seedNow = seed; pk::breakKit (seed, brk.params); }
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
                l *= gainL[v]; r *= gainR[v];
                if (padOut != nullptr && padOut[v][0] != nullptr) { padOut[v][0][i] = l; padOut[v][1][i] = r; }
                else { L += l; R += r; }
            }
            if (brk.anyActive()) { float l, r; brk.renderDry (l, r); L += l * c.breakLevel * 0.8f; R += r * c.breakLevel * 0.8f; }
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
    struct Ev { int at, v; float vel; };
    void add (int at, int v, float vel) { if (numEvents < (int) std::size (events)) events[numEvents++] = { at, v, vel }; }
    static float ceiling (float x) { const float a = std::abs (x); if (a <= 0.9f) return x; const float y = 0.9f + 0.1f * std::tanh ((a - 0.9f) * 10.0f); return x < 0 ? -y : y; }

    void fire (const Ev& ev, const Controls& c)
    {
        if (ev.v >= 100) { brk.trigger (ev.v - 100, ev.vel); return; }
        const int v = ev.v;
        hitGlow[v] = ev.vel;
        if (v == pk::ClosedHat) { synth[pk::OpenHat].choke(); for (auto& s : smp[pk::OpenHat]) s.fade (0.03f, sr); }
        if (pad[v] == nullptr) { for (auto& s : smp[v]) s.fade (0.01f, sr); synth[v].trigger (ev.vel, c.pad[v]); return; }
        synth[v].choke();
        for (auto& s : smp[v]) s.fade (0.01f, sr);     // the last hit gives way to this one without a click
        turn[v] ^= 1;
        smp[v][turn[v]].start (pad[v], ev.vel, c.pad[v], sr);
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
        loopData = loopNext;
        if (previewGo) { previewGo = false; pk::VoiceParams p; p.level = 1; preview.release(); if (previewNext != nullptr) preview.start (previewNext, 1.0f, p, sr); }
    }
    // the pool holds every sound, so the audio thread never frees one
    void keep (SampleData::Ptr s) { if (s != nullptr) { const juce::ScopedLock l (poolLock); pool.addIfNotAlreadyThere (s); } }

    float sr = 44100.0f;
    pk::DrumVoice synth[kPads];
    SampleVoice smp[kPads][2], preview;
    int turn[kPads] {};
    pk::DrumEngine brk;
    juce::uint32 seedNow = 0;
    juce::Reverb verb;
    float gainL[kPads] {}, gainR[kPads] {}, loopGain = 0, roomNow = 0, outGain = 1.0f;
    double expected = -1;
    long long lastKey = -1;
    Ev events[1024];
    int numEvents = 0;
    std::atomic<float> pending[kPads] {};

    juce::SpinLock swap;
    SampleData::Ptr padNext[kPads], loopNext, previewNext, pad[kPads], loopData;
    bool previewGo = false;
    juce::CriticalSection poolLock;
    juce::ReferenceCountedArray<SampleData> pool;
};
} // namespace pkit
