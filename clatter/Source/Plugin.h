#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>
#include "Ui.h"

struct OwnSample { juce::AudioBuffer<float> b; double rate = 44100; juce::String name; juce::MemoryBlock flac; std::array<float, 100> look {}; cl::Sample view() const { return { b.getReadPointer (0), b.getReadPointer (1), b.getNumSamples(), (float) rate }; } };
struct Box { cl::Engine e; std::vector<float> l, r; Box() : l ((size_t) cl::Engine::Delay), r ((size_t) cl::Engine::Delay) {} void prepare (double sr) { e.prepare ((float) sr, l.data(), r.data()); } };      // an engine and the memory its echo needs
class ClatterProcessor : public juce::AudioProcessor, public juce::ChangeBroadcaster, private juce::Timer, private juce::AudioProcessorParameter::Listener
{
public:
    ClatterProcessor(); ~ClatterProcessor() override;
    void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); } void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "Clatter"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return cl::NumKits; } int getCurrentProgram() override { return kit; } void setCurrentProgram (int i) override { if (i >= 0 && i < cl::NumKits) use (i); } const juce::String getProgramName (int i) override { return cl::kKit[juce::jlimit (0, cl::NumKits - 1, i)].name; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    // ---- the window's thread
    cl::State state() const { const juce::SpinLock::ScopedLockType l (lock); return s; } void setState (const cl::State&); void use (int kit); juce::String title { juce::String::fromUTF8 (cl::kKit[0].name) }; int kit = 0, mineAt = -1; std::atomic<int> pad { 0 }; double tempo() const { return bpm.load(); } void hit (int p, float v) { const int k = asks.fetch_add (1) & 15; askVel[(size_t) k] = v; askPad[(size_t) k] = p + 1; } void play (bool on) { wantPlay = on ? 1 : 2; } void live (cl::Live&); bool playing() const { return rolling.load(); }
    bool loadSample (int pad, const juce::File&); void dropSample (int pad); std::shared_ptr<const OwnSample> sample (int p) const { const juce::SpinLock::ScopedLockType l (lock); return own[(size_t) p]; }
    juce::StringArray write (int what, int pad); juce::AudioBuffer<float> bounce (int pad, bool loop) const; juce::File exportDir() const; static juce::File folder(); struct Mine { juce::String name; juce::File file; }; juce::Array<Mine> mine; void rescan(); void saveMine (const juce::String&); void loadMine (int); void forgetMine (int); std::atomic<float> zoom { 0.95f };
private:
    void timerCallback() override; void parameterValueChanged (int, float) override; void parameterGestureChanged (int, bool) override {} std::unique_ptr<juce::XmlElement> toXml() const; void fromXml (const juce::XmlElement&); void take();
    mutable juce::SpinLock lock; cl::State s; std::array<std::shared_ptr<const OwnSample>, cl::Pads> own; std::vector<std::shared_ptr<const OwnSample>> old; std::atomic<bool> fresh { true }; std::array<juce::AudioParameterFloat*, cl::Macros> macros {}; juce::AudioParameterFloat* volume = nullptr; std::unique_ptr<Box> box { std::make_unique<Box>() };
    std::atomic<int> wantPlay { 0 }, asks { 0 }; std::array<std::atomic<int>, 16> askPad {}; std::array<std::atomic<float>, 16> askVel {}; std::atomic<double> bpm { 120 }, rate { 44100 }, beatNow { 0 }; std::atomic<bool> rolling { false }; std::array<std::atomic<float>, cl::Pads> meters {}, pans {}, hits {}; std::array<std::atomic<int>, cl::Pads> steps {}; bool mineOn = false, keyOn = false, wasHost = false, quiet = false; float vol = 1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClatterProcessor)
};
