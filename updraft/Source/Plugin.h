#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <atomic>
#include <memory>
#include "Ui.h"

// one finished sound. The audio thread only ever reads it
struct Shot { juce::AudioBuffer<float> b; up::Info info; double rate = 44100, bpm = 120; int version = 0; };
struct OwnSample { juce::AudioBuffer<float> b; double rate = 44100; juce::String name; juce::MemoryBlock flac; };
class UpdraftProcessor : public juce::AudioProcessor, public juce::ChangeBroadcaster, private juce::Thread, private juce::Timer, private juce::AudioProcessorParameter::Listener
{
public:
    UpdraftProcessor(); ~UpdraftProcessor() override;
    void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); } void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Updraft"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 20; }
    int getNumPrograms() override { return up::NumPresets; } int getCurrentProgram() override { return current; } void setCurrentProgram (int i) override { if (i >= 0 && i < up::NumPresets) use (i); } const juce::String getProgramName (int i) override { return up::preset (i).name; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    // ---- the window's thread
    up::State state() const { const juce::ScopedLock l (lock); return s; } void setState (const up::State&); void use (int preset); juce::String title { "Hands Up" }; int current = 0, mineAt = -1, solo = -1; double tempo() const { return bpm.load(); } std::shared_ptr<const Shot> shot() const { const juce::ScopedLock l (shotLock); return newest; } bool working() const { return done.load() != wanted.load(); }
    void play (int part); void stop() { ask = 9; } float playhead() const { return head.load(); }
    bool loadSample (int layer, const juce::File&); juce::String sampleName (int layer) const { const juce::ScopedLock l (lock); return own[(size_t) layer] != nullptr ? own[(size_t) layer]->name : juce::String(); }
    juce::File write (int part); juce::File exportDir() const; static juce::File folder(); struct Mine { juce::String name; juce::File file; }; juce::Array<Mine> mine; void rescan(); void saveMine (const juce::String&); void loadMine (int); void forgetMine (int); void askRender() { ++wanted; notify(); }
    std::atomic<float> zoom { 0.95f };
    // hearing a sound from your Crate library before you use it
    bool audition (const juce::File&); static float shiftFor (int note, int root) { return (float) (juce::jlimit (24, 84, note - 12) - root); } bool noteReady (int note) const { return byNote[(size_t) (note & 127)].load() != nullptr; }
private:
    void run() override; void timerCallback() override; void parameterValueChanged (int, float) override; void parameterGestureChanged (int, bool) override {} std::unique_ptr<juce::XmlElement> toXml (bool withSamples) const; void fromXml (const juce::XmlElement&); std::shared_ptr<Shot> make (int part, double rate, double tempo, float shift = 0) const; void retire (std::shared_ptr<const Shot>);
    juce::CriticalSection lock; mutable juce::CriticalSection shotLock; up::State s; std::array<std::shared_ptr<const OwnSample>, up::Layers> own; std::array<juce::AudioParameterFloat*, up::Macros> macros {}; juce::AudioParameterFloat* volume = nullptr; std::shared_ptr<const Shot> newest; std::vector<std::pair<std::shared_ptr<const Shot>, juce::uint32>> old; std::atomic<const Shot*> live { nullptr }; std::atomic<juce::uint32> blocks { 0 };
    // following the keys: every note has its own finished sound, made in the background and kept until something changes
    std::array<std::atomic<const Shot*>, 128> byNote {}; std::array<std::shared_ptr<const Shot>, 128> noteShots; std::atomic<int> lastNote { 57 }, waitNote { -1 }; std::atomic<float> waitGain { 0 }; std::atomic<bool> follow { false }, gate { false }; std::atomic<int> plays { 0 }; std::atomic<const Shot*> demo { nullptr }; std::shared_ptr<const Shot> demoShot;
    std::atomic<int> wanted { 1 }, done { 0 }, ask { -1 }; std::atomic<double> bpm { 120 }, rate { 44100 }; std::atomic<float> head { -1 }; double madeBpm = 0, madeRate = 0; bool quiet = false;
    struct Voice { const Shot* shot = nullptr; int at = 0, end = 0, part = 0, note = -1; float gain = 0, fade = 0, step = 0; bool on = false, held = true; }; std::array<Voice, 8> voices; void start (int part, float gain, int note, const Shot*, int from, float fadeIn); float vol = 1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UpdraftProcessor)
};
