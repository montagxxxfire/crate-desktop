// Crate Kick and Crate Snare - the instrument. Hits are worked out ahead of time on their own thread and played from memory.
#pragma once
#include "Presets.h"

namespace drum
{
constexpr bool kSnare = SNARE_PLUGIN != 0;
struct Hit : juce::ReferenceCountedObject { using Ptr = juce::ReferenceCountedObjectPtr<Hit>; juce::AudioBuffer<float> audio; int semis = 0; };

class Processor : public juce::AudioProcessor, private juce::Thread
{
public:
    Processor();
    ~Processor() override;

    // the patch belongs to the message thread. Call edited() after changing it
    Patch patch { kSnare };
    void mark();                                   // remember this moment for Undo
    void edited (bool play);
    bool undo(); bool redo(); bool canUndo() const { return ! past.empty(); } bool canRedo() const { return ! next.empty(); }
    void usePreset (int i); int presetIndex = 0; juce::String userPreset;
    bool loadInto (int layer, const juce::File&, bool keepShape);
    bool matchFrom (const juce::File&); void matchLayer (int);
    juce::File step (int layer, int by);           // the next or last sound in the same folder
    static bool read (const juce::File&, juce::AudioBuffer<float>&, double& rate);

    juce::File userFolder() const, hitFolder() const;
    juce::File savePreset (const juce::String& name); bool openPreset (const juce::File&); juce::Array<juce::File> userPresets() const;
    juce::File writeHit (bool forKeeps);           // the finished sound as a WAV

    // what the window draws
    struct Picture { juce::AudioBuffer<float> mix, part[kLayers + 1]; };
    std::shared_ptr<const Picture> picture() const { const juce::ScopedLock l (pictureLock); return pic; }
    std::atomic<int> version { 0 }, loads { 0 }; std::atomic<float> meter { 0 }; std::atomic<int> lastNote { -1 }, ask { -1 };
    void audition (int note = -1) { ask = note < 0 ? patch.home : note; }
    bool waitUntilReady (int ms, bool everyKey = false);

    juce::AudioProcessorValueTreeState params;

    void prepareToPlay (double, int) override; void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono(); }
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return "Crate"; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

private:
    void run() override;
    void noteOn (int note, float vel);
    struct Voice { Hit::Ptr hit; double pos = 0, inc = 1; float gain = 0, env = 1, decay = 1, off = 1, offStep = 0, z[2][2] {}, a = 1; int note = -1; bool on = false; } voices[12]; int turn = 0;

    juce::CriticalSection jobLock, pictureLock; Patch job { kSnare }; int jobNo = 0, doneNo = 0, allNo = 0; bool jobPlays = false;
    juce::WaitableEvent ready;
    juce::SpinLock bankLock; std::array<Hit::Ptr, 128> bank; bool bankFollow = false; int bankHome = 36;
    juce::ReferenceCountedArray<Hit> pool;         // keeps every hit alive until no voice uses it, so nothing is freed while audio runs
    std::shared_ptr<const Picture> pic;
    std::vector<Patch> past, next; double sr = 48000;
    std::atomic<float>*pTune, *pDecay, *pTone, *pVel, *pOut, *pGate, *pPoly;
    friend struct Peek;
    JUCE_DECLARE_WEAK_REFERENCEABLE (Processor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
} // namespace drum
