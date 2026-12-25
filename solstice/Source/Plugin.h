#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <memory>
#include "Engine.h"

class SolsticeProcessor : public juce::AudioProcessor
{
public:
    SolsticeProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                     { return true; }
    const juce::String getName() const override         { return "Solstice"; }
    bool acceptsMidi() const override                   { return true; }
    bool producesMidi() const override                  { return false; }
    double getTailLengthSeconds() const override        { return 2.0; }

    int getNumPrograms() override                       { return sol::NumPresets; }
    int getCurrentProgram() override                    { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void applyPreset (int index);

    juce::AudioProcessorValueTreeState state;

    // engine readings for the display, written by the audio thread
    std::atomic<float> showVowel { 0.0f }, showLevel { 0.0f };
    std::atomic<int>   showBands { 24 };
    std::array<std::atomic<float>, sol::Engine::MaxBands> showGain {};

private:
    void handleMidi (const juce::MidiMessage&);

    std::unique_ptr<sol::Engine> engine = std::make_unique<sol::Engine>();
    std::array<std::atomic<float>*, sol::NumParams> raw {};
    juce::AudioBuffer<float> voiceIn;
    int program = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SolsticeProcessor)
};
