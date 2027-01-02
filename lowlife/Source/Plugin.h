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
#include "Macros.h"
#include "gun/Engine.h"

class LowlifeProcessor : public juce::AudioProcessor
{
public:
    LowlifeProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                 { return true; }
    const juce::String getName() const override     { return "Lowlife"; }
    bool acceptsMidi() const override               { return true; }
    bool producesMidi() const override              { return false; }
    double getTailLengthSeconds() const override    { return 2.0; }
    int getNumPrograms() override                   { return low::NumSounds; }
    int getCurrentProgram() override                { return juce::jlimit (0, low::NumSounds - 1, current); }
    void setCurrentProgram (int i) override         { if (juce::isPositiveAndBelow (i, low::NumSounds)) loadSound (i); }
    const juce::String getProgramName (int i) override { return juce::isPositiveAndBelow (i, low::NumSounds) ? juce::String (low::groupName (low::soundGroupOf (i))) + ": " + juce::String::fromUTF8 (low::soundNameOf (i)) : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::RangedAudioParameter& control (int p) const { return *controls[(size_t) p]; }
    juce::RangedAudioParameter& macro (int m) const   { return *macros[(size_t) m]; }

    // macro wiring and the drawn Performer. The window edits these; the audio thread copies them when it can
    struct Wiring { int to[low::NumMacros][6]; float amt[low::NumMacros][6]; float drawn[low::Lanes * low::LanePts]; };
    Wiring wiring;  std::array<juce::String, low::NumMacros> macroNames;

    struct Sound { juce::String name, hint; int group; juce::File file; };
    std::vector<Sound> sounds;  int current = 0;
    void loadSound (int i);  void saveSound (const juce::String& name);  void forgetSound (int i);  void rescan();
    static juce::File folder();

    match::Runner<low::MatchJob> matcher { "Lowlife" };      // makes a patch from a sound you drop in
    void useMatch (const float* v, int preset); float songBpm() const { return bpm; }

    std::atomic<bool> riff { false };
    struct Reading { float val[low::NumParams], src[low::NumSrcs], pos, lfo[2], level, scope[512]; };
    bool read (Reading& r);                         // the newest picture of the engine, for the window
    std::atomic<float> zoom { 0.9f };

private:
    juce::XmlElement* toXml() const;
    void fromXml (const juce::XmlElement&, bool withName);
    void setWiringFrom (int preset);
    void playRiff (int n);
    std::array<juce::RangedAudioParameter*, low::NumParams> controls {};
    std::array<juce::RangedAudioParameter*, low::NumMacros> macros {};
    std::unique_ptr<low::Engine> engine = std::make_unique<low::Engine>();  std::unique_ptr<gun::Engine> stab = std::make_unique<gun::Engine>();
    std::vector<float> stabL, stabR, lateL, lateR; int lateAt = 0; float lowGain = 1, stabGain = 0; bool stabSnap = true; int layerNow = 0;
    Wiring live;  std::atomic<bool> wiringDirty { true };  juce::SpinLock wiringLock, readLock;  Reading shown {};
    double riffBeat = 0; bool riffing = false; float bpm = 174; std::atomic<bool> snapSoon { true };
    juce::CriticalSection engineLock;
    void commitWiring() { const juce::SpinLock::ScopedLockType l (wiringLock); staged = wiring; wiringDirty = true; }
    Wiring staged;
public:
    void commit() { commitWiring(); }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowlifeProcessor)
};
