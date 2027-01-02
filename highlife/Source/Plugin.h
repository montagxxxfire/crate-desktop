#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <memory>
#include <string>
#include <vector>
#include "Engine.h"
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
    int getNumPrograms() override                   { return hil::NumPresets; }
    int getCurrentProgram() override                { return juce::jlimit (0, hil::NumPresets - 1, current); }
    void setCurrentProgram (int i) override         { if (juce::isPositiveAndBelow (i, hil::NumPresets)) loadSound (i); }
    const juce::String getProgramName (int i) override { return juce::isPositiveAndBelow (i, hil::NumPresets) ? juce::String (hil::kGroups[hil::kPresets[i].group].name) + ": " + juce::String::fromUTF8 (hil::kPresets[i].name) : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::RangedAudioParameter& control (int p) const { return *controls[(size_t) p]; }
    juce::RangedAudioParameter& macro (int m) const   { return *macros[(size_t) m]; }

    // what each macro moves; the audio thread copies it when it can
    struct Wiring { int to[hil::NumMacros][6]; float amt[hil::NumMacros][6]; };
    Wiring wiring;  std::array<juce::String, hil::NumMacros> macroNames;

    struct Sound { juce::String name, hint; int group; juce::File file; };
    std::vector<Sound> sounds;  int current = 0;
    void loadSound (int i);  void saveSound (const juce::String& name);  void forgetSound (int i);  void rescan();
    static juce::File folder();

    std::atomic<bool> riff { false };
    struct Reading { float val[hil::NumParams], src[hil::NumSrcs], pos, lfo[2], level; };
    bool read (Reading& r);                         // the newest picture of the engine, for the window
    std::atomic<float> zoom { 0.85f };

private:
    juce::XmlElement* toXml() const;
    void fromXml (const juce::XmlElement&, bool withName);
    void setWiringFrom (int preset);
    void playRiff (int n);
    std::array<juce::RangedAudioParameter*, hil::NumParams> controls {};
    std::array<juce::RangedAudioParameter*, hil::NumMacros> macros {};
    std::unique_ptr<hil::Engine> engine = std::make_unique<hil::Engine>();
    Wiring live;  std::atomic<bool> wiringDirty { true };  juce::SpinLock wiringLock, readLock;  Reading shown {};
    double riffBeat = 0; bool riffing = false; float bpm = 120; std::atomic<bool> snapSoon { true };
    juce::CriticalSection engineLock;
    void commitWiring() { const juce::SpinLock::ScopedLockType l (wiringLock); staged = wiring; wiringDirty = true; }
    Wiring staged;
public:
    void commit() { commitWiring(); }
    bool tablesReady() const { return true; }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HighlifeProcessor)
};
