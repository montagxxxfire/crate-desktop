// Runs the matching on a thread of its own, and plays the sample and the patch for comparing. Lowlife and Highlife share this file.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "MatchPanel.h"

namespace match
{
template <class JobT> class Runner : private juce::Thread, private juce::AsyncUpdater
{
public:
    Runner (const juce::String& n) : juce::Thread (n + " match") {}
    ~Runner() override { cancelPendingUpdate(); stopThread (4000); }
    std::function<void (const float* v, int preset)> apply;                 // puts an answer on the plug-in's controls
    std::function<void (juce::MemoryBlock&)> keep; std::function<void (const juce::MemoryBlock&)> putBack; std::function<void (float*)> current;
    View view;                                                              // message thread only

    static bool takes (const juce::String& path) { return juce::File (path).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;m4a;caf"); }
    void over (bool on) { if (on && view.state != Over) { was = view.state; view.state = Over; } else if (! on && view.state == Over) view.state = was; }
    void open (const juce::File& f, float bpm)
    {
        stopThread (4000); cancelPendingUpdate(); playing = false; put (view.name, f.getFileNameWithoutExtension()); juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f));
        if (r == nullptr || r->lengthInSamples < 64 || r->sampleRate < 4000) { fail ("This file can't be read. Try a WAV, AIFF, FLAC or MP3."); return; }
        const int n = (int) juce::jmin (r->lengthInSamples, (juce::int64) (r->sampleRate * 12)); auto b = std::make_shared<juce::AudioBuffer<float>> (2, n); b->clear(); r->read (b.get(), 0, n, 0, true, true); if (r->numChannels < 2) b->copyFrom (1, 0, *b, 0, 0, n);
        { const juce::SpinLock::ScopedLockType l (lock); sound.swap (b); rate = r->sampleRate; } tempo = bpm; before.reset(); if (keep) keep (before); go (0);
    }
    void act (int what)
    {
        if (what == DoCancel) { stopThread (4000); cancelPendingUpdate(); view.state = job != nullptr && solved ? Done : Idle; }
        else if (what == DoClose) { playing = false; view.state = Idle; } else if (what == DoUndo) { playing = false; stopThread (4000); if (putBack && before.getSize() > 0) putBack (before); view.made[0] = 0; view.state = Idle; }
        else if (what == DoSample) { if (playing) playing = false; else { at = 0; playing = true; } } else if (what == DoPatch) { playing = false; note = job != nullptr ? job->pitch.note : 48; }
        else if (what == DoCloser && solved) { auto v = std::make_unique<float[]> ((size_t) JobT::P); current (v.get()); mine.assign (v.get(), v.get() + JobT::P); go (1); } else if (what == DoAnother && solved) go (2);
    }
    void tick() { if (view.state == Working) view.progress = told.load(); view.sample = playing.load(); }      // for the window, as it draws
    void forget() { view.made[0] = 0; }

    // ---- audio thread: a note to start or stop, and the sample mixed in
    template <class On, class Off> void audio (float* L, float* R, int n, double hostRate, On&& on, Off&& off)
    {
        const int q = note.exchange (-1); if (q >= 0) { if (held >= 0) off (held); held = q; on (q); left = (int) (juce::jlimit (0.15, 2.5, (double) gate.load()) * hostRate); } else if (held >= 0 && (left -= n) <= 0) { off (held); held = -1; }
        (void) L; (void) R;
    }
    void mix (float* L, float* R, int n, double hostRate)
    {
        if (! playing.load()) { at = 0; return; } const juce::SpinLock::ScopedTryLockType l (lock); if (! l.isLocked() || sound == nullptr) return; const double st = rate / hostRate; const int N = sound->getNumSamples(); const float *a = sound->getReadPointer (0), *b = sound->getReadPointer (1);
        double p = at.load(); for (int i = 0; i < n; ++i, p += st) { const int j = (int) p; if (j + 1 >= N) { playing = false; break; } const float f = (float) (p - j); L[i] += (a[j] + (a[j + 1] - a[j]) * f) * 0.7f; R[i] += (b[j] + (b[j + 1] - b[j]) * f) * 0.7f; } at = p;
    }
    bool idle() const { return view.state != Working; }
private:
    template <int N> static void put (char (&d)[N], const juce::String& s) { s.copyToUTF8 (d, (size_t) N); }
    void fail (const juce::String& s) { put (view.line, s); view.state = Failed; }
    void go (int how) { mode = how; told = 0; view.progress = 0; view.state = Working; playing = false; startThread (juce::Thread::Priority::normal); }
    void run() override
    {
        juce::ScopedNoDenormals nd; if (job == nullptr) job = std::make_unique<JobT>(); bool ok = true;
        if (mode == 0) { solved = false; job->syn.Tempo = tempo; std::shared_ptr<juce::AudioBuffer<float>> b; { const juce::SpinLock::ScopedLockType l (lock); b = sound; } ok = job->start (b->getReadPointer (0), b->getReadPointer (1), b->getNumSamples(), rate); }
        else if (mode == 1) job->closer (mine.data()); else job->another();
        while (ok && job->step()) { told = job->progress(); if (threadShouldExit()) return; } if (threadShouldExit()) return; good = ok; solved = ok; triggerAsyncUpdate();
    }
    void handleAsyncUpdate() override
    {
        if (! good) { fail ("There's no sound in this file."); return; } apply (job->best, job->from); gate = job->gate; static const char* N[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; const int k = job->pitch.note, like = job->likeness();
        put (view.made, "Like " + juce::String::fromUTF8 (view.name)); const juce::String key = juce::String (N[k % 12]) + juce::String (k / 12 - 2);
        put (view.line, juce::String (like >= 74 ? "Very close. " : like >= 58 ? "Close. " : like >= 42 ? "Similar. " : "Only roughly alike: this sound is hard for it. ") + (job->pitch.sure ? "Play " + key + " to hear it at your sample's pitch." : "Your sample has no clear note, so it's on " + key + ".")); view.state = Done;
    }
    std::unique_ptr<JobT> job; std::vector<float> mine; juce::MemoryBlock before; int mode = 0, was = Idle; float tempo = 120; bool good = false; std::atomic<bool> solved { false };
    std::atomic<float> told { 0 }, gate { 0.5f }; juce::SpinLock lock; std::shared_ptr<juce::AudioBuffer<float>> sound; double rate = 44100; std::atomic<bool> playing { false }; std::atomic<double> at { 0 }; std::atomic<int> note { -1 }; int held = -1, left = 0;
};
} // namespace match
