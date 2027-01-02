#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <memory>
#include <string>
#include <vector>
#include "Engine.h"
#include "MatchRun.h"
#include "MatchSynth.h"
#include "Presets.h"

class HighlifeProcessor : public juce::AudioProcessor
{
public:
    HighlifeProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                 { return true; }
    const juce::String getName() const override     { return "Highlife"; }
    bool acceptsMidi() const override               { return true; }
    bool producesMidi() const override              { return false; }
    double getTailLengthSeconds() const override    { return 12.0; }
    int getNumPrograms() override                   { return high::NumPresets; }
    int getCurrentProgram() override                { return juce::jlimit (0, high::NumPresets - 1, current); }
    void setCurrentProgram (int i) override         { if (juce::isPositiveAndBelow (i, high::NumPresets)) loadSound (i); }
    const juce::String getProgramName (int i) override { return juce::isPositiveAndBelow (i, high::NumPresets) ? juce::String (high::kGroups[high::kPresets[i].group].name) + ": " + juce::String::fromUTF8 (high::kPresets[i].name) : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::RangedAudioParameter& control (int p) const { return *controls[(size_t) p]; }
    juce::RangedAudioParameter& macro (int m) const   { return *macros[(size_t) m]; }

    // what each macro moves; the audio thread copies it when it can
    struct Wiring { int to[high::NumMacros][6]; float amt[high::NumMacros][6]; };
    Wiring wiring;  std::array<juce::String, high::NumMacros> macroNames;

    struct Sound { juce::String name, hint; int group; juce::File file; };
    std::vector<Sound> sounds;  int current = 0;
    void loadSound (int i);  void saveSound (const juce::String& name);  void forgetSound (int i);  void rescan();
    static juce::File folder();

    match::Runner<high::MatchJob> matcher { "Highlife" };      // makes a patch from a sound you drop in
    void useMatch (const float* v, int preset); float songBpm() const { return bpm; }

    std::atomic<bool> riff { false };
    struct Reading { float val[high::NumParams], src[high::NumSrcs], pos, lfo[2], level; };
    bool read (Reading& r);                         // the newest picture of the engine, for the window
    std::atomic<float> zoom { 0.9f };

private:
    juce::XmlElement* toXml() const;
    void fromXml (const juce::XmlElement&, bool withName);
    void setWiringFrom (int preset);
    void playRiff (int n);
    std::array<juce::RangedAudioParameter*, high::NumParams> controls {};
    std::array<juce::RangedAudioParameter*, high::NumMacros> macros {};
    std::unique_ptr<high::Engine> engine = std::make_unique<high::Engine>();
    // the tables behind the sound take a fifth of a second to work out, so a thread of its own makes them and hands them over
    struct Maker : juce::Thread { explicit Maker (HighlifeProcessor& q) : juce::Thread ("Highlife tables"), p (q) {} ~Maker() override { stopThread (4000); } void run() override; HighlifeProcessor& p; };
    std::unique_ptr<high::Bank> banks[2]; int inUse = 0; high::Recipe made; float madeRate = 0; std::atomic<int> wantA { 4 }, wantB { 9 }; std::atomic<float> wantBlur { 0 }, wantStretch { 0 }; juce::WaitableEvent ask; std::atomic<bool> making { false };
    Wiring live;  std::atomic<bool> wiringDirty { true };  juce::SpinLock wiringLock, readLock;  Reading shown {};
    double riffBeat = 0; bool riffing = false; float bpm = 120; std::atomic<bool> snapSoon { true };
    juce::CriticalSection engineLock;
    void commitWiring() { const juce::SpinLock::ScopedLockType l (wiringLock); staged = wiring; wiringDirty = true; }
    Wiring staged; Maker maker { *this };
public:
    ~HighlifeProcessor() override { maker.stopThread (4000); }
    void commit() { commitWiring(); }
    bool tablesReady() const { return ! making.load(); }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HighlifeProcessor)
};
