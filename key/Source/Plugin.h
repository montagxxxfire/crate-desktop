// Crate Key - the plug-in: passes audio through, listens, and shares the key with Crate through a small file both can read
#pragma once
#include "Finder.h"

namespace ckey
{
class Processor : public juce::AudioProcessor, private juce::Thread, private juce::Timer
{
public:
    Processor(); ~Processor() override;
    void prepareToPlay (double, int) override; void releaseResources() override {} void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; using juce::AudioProcessor::processBlock;
    bool isBusesLayoutSupported (const BusesLayout& l) const override { const auto o = l.getMainOutputChannelSet(); return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet() == o; }
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Crate Key"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return "Key"; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    // ---- the key. Heard: what it works out. Yours: what you set, which wins until you hand it back
    Key key() const { return yours ? mine : heard; } bool known() const { return yours || haveHeard; } bool isYours() const { return yours; }
    void setKey (Key k); void backToListening(); void listenAgain(); Result result() const { const juce::ScopedLock l (lock); return shown; } Key heardKey() const { return heard; }
    bool share = true, follow = true, hold = false; void setMemory (float s) { memory = s; finder.memory = s; } float memory = 45; void playChord() { chord = true; } void hearFile (const juce::File&); juce::String fileName; juce::ChangeBroadcaster changed; void settle(); bool crateSeen() const { return crateAt != 0; } bool otherOpen = false;
    static juce::File& folder(); void tell (bool now);
private:
    void run() override; void timerCallback() override; void readCrate();
    Finder finder; juce::CriticalSection lock, finding; Result shown; bool yours = false, haveHeard = false; Key mine, heard; int agree = 0; Key next; std::atomic<bool> chord { false }, busy { false }; double ph[4] = {}; float env = 0, hz[4] = {}; juce::int64 told = 0, lastSeq = -1, touched = 0, crateAt = 0; juce::String toldAs; const juce::String id = juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()); juce::ThreadPool pool { 1 }; std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true); std::atomic<int> chordKey { 0 }; double sr = 44100; int tick = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
} // namespace ckey
