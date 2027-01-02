#pragma once
#include "Engine.h"
#include "Keys.h"
#include "Parts.h"
#include "../Perform/PerformUi.h"

namespace cs
{
// read once and shared by every Crate Score in the song
struct Shared { juce::SharedResourcePointer<Sounds> keep; Shared(); Library lib; juce::File file; };

class Processor : public juce::AudioProcessor, private juce::Timer, private juce::AudioProcessorValueTreeState::Listener
{
public:
    Processor(); ~Processor() override;
    const juce::String getName() const override { return "Crate Score"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return true; } bool isMidiEffect() const override { return false; } double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return "Crate Score"; } void changeProgramName (int, const juce::String&) override {}
    void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    using juce::AudioProcessor::processBlock; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool hasEditor() const override { return true; } juce::AudioProcessorEditor* createEditor() override;
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    juce::AudioProcessorValueTreeState params; juce::SharedResourcePointer<Shared> shared; std::unique_ptr<Model> model; juce::CriticalSection modelLock;
    juce::ChangeBroadcaster changed;   // the editor redraws when the music changes from outside it

    // message thread: change the music, then hand it to the audio thread
    void edited(); void push(); void setParam (const char* id, float value); float par (const char* id) const { return params.getRawParameterValue (id)->load(); }
    void play(); void stop(); void playPassage (int i); void playFrom (double beat); bool running() const { return runningNow.load(); } int hearing() const { return previewing.load(); }
    void padChord (const Chord&); void warm();   // asks for the recordings this music needs
    // playing a sound by hand, from the instrument page. Each note has a tag, so it can be let go
    struct Touch { int kind = 0, ins = 0, note = 60, tag = 0; float vel = 0.8f; double secs = 8; }; void touch (const Touch&);
    double tempo() const { return hostBpm.load() > 0 && par ("follow") > 0.5f ? hostBpm.load() : par ("bpm"); } bool hosted() const { return hostBpm.load() > 0 && par ("follow") > 0.5f; } bool hostRolling() const { return rolling.load(); }
    std::shared_ptr<Timeline> currentTimeline() const;   // what the files are made from
    std::shared_ptr<Timeline> exportTimeline() const; juce::File exportDir() const; juce::File audioFile(); juce::StringArray stemFiles(); juce::File midiFile(); juce::File liveFile(); PartList partList (const Timeline&) const; static bool hasInstrument(); juce::String fileName() const; std::pair<juce::File, juce::String> lastBounce;
    // ---- Perform: packs of players with phrases on the keys. The engine is shared with Crate's own page. Hold perfLock to touch it
    perf::Engine perfE; mutable juce::SpinLock perfLock; void performChanged(); void performPress (const perf::Chord&); void performLift(); void performRecord (bool); void performUseChords(); void performStop() { stripOn = false; push(); stop(); const juce::SpinLock::ScopedLockType l (perfLock); perfPadAsk = 4; } void performHold() { const juce::SpinLock::ScopedLockType l (perfLock); perfPad = perfE.chord.n > 0 ? perfE.chord : perf::triad (perfE.s, perfE.s.key); perfPadAsk = 1; } int takeSlot() { return perfSlotAsked.exchange (-1); } void performPlayStrip (bool); bool stripPlays() const { return stripOn; } void performLive (perf::Live&) const; std::shared_ptr<Timeline> performTimeline() const; juce::String performText() const; void performLoad (const juce::String&);
    // ---- Classics under your hands: see Keys.h
    KeyPlay kp; std::shared_ptr<KeySet> keySet; std::vector<Answer> answers; int answerAt = 0; std::vector<Played> lastPlayed; void key (int note, float vel); void answer (int i); bool keepPlayed(); void keysTop() { key (KeyPlay::kLow + cTop, 1); } struct Lit { std::atomic<int> p { 0 }, role { 0 }; std::atomic<double> at { -100 }, len { 0 }; }; std::array<Lit, 128> lits; std::atomic<unsigned> litN { 0 };
    void saveShared(); void loadShared();
    // for the stage and the playheads
    std::array<std::atomic<double>, 64> hitAt; std::array<std::atomic<float>, 64> hitV, hitL; std::atomic<double> clock { 0 }, beatNow { 0 }; std::atomic<int> secNow { 1 }, chordNow { -1 }; std::atomic<float> dynNow { 0.7f };
    std::vector<Chord> learned;   // chords played in while writing, taken by the editor or the timer
private:
    void keysTimer(); void keysBlock (juce::MidiBuffer&, int n, bool roll, double ppq, double bpm); juce::AbstractFifo keyFifo { 128 }; std::array<int, 128> keyIn; std::atomic<bool> goAnswer { false }; Matcher matcher;
    void performBlock (juce::MidiBuffer&, int n, bool roll, bool wasRoll, double ppq, double bpm); int perfIns[perf::MaxP][3] = {}; bool stripOn = false; std::atomic<int> perfSlotAsked { -1 }; bool padHeld = false; perf::Chord perfPad; int perfPadAsk = 0; bool perfRoll = false;
    void timerCallback() override; void parameterChanged (const juce::String&, float) override;
    void hold (int note, bool on); void applyHeld(); void setChord (const Chord&, int wait); void step (LiveSet&, int k, int wait, double bpm, bool redo); void send (juce::MidiBuffer&, int ch, int note, float vel, int at, double secs); void flushOffs (juce::MidiBuffer&, int from, int n, bool all);
    void seg (LiveSet*, Timeline*, juce::MidiBuffer&, int at, int n, double& beat, double bpm); void hit (int ch, float v, double secs, int wait);
    Ensemble ens; juce::SpinLock progLock; Program prog; std::vector<Program> old; juce::CriticalSection oldLock; 
    std::atomic<int> cmd { 0 }, previewing { -1 }; std::atomic<bool> runningNow { false }, rolling { false }, dirty { false }, dynFromWheel { false }; std::atomic<double> hostBpm { 0 }, seekTo { -1 };
    juce::AbstractFifo touchFifo { 256 }; std::array<Touch, 256> touches; double touchTail = 0;
    juce::SpinLock padLock; Chord padWait; bool padNew = false; std::atomic<bool> learnReady { false }; juce::SpinLock learnLock; Chord learnt;
    bool internal = false, wasRolling = false, haveChord = false, chordFromMidi = false; int curSec = 1; long lastStep = -1; Chord chord; bool held[128] {}, peak[128] {}; int nHeld = 0; double beat = 0; juce::int64 samples = 0; Timeline* lastTl = nullptr; LiveSet* lastLive = nullptr;
    struct Off { bool on = false; int ch = 1, note = 0; juce::int64 at = 0; }; std::array<Off, 256> offs; struct Later { bool on = false; int ch = 0, note = 0; float vel = 0; juce::int64 at = 0; double secs = 0; }; std::array<Later, 128> later;   // the hits of a roll that fall in a later block
    void sendAt (juce::MidiBuffer&, int ch, int note, float vel, int at, double secs, bool now); juce::MidiBuffer out; float volNow = 0.8f; int roomNow = -1, keyWas = -1; bool majWas = false, writeWas = false; double srWas = 0;
};
} // namespace cs
