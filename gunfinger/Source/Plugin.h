#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <memory>
#include "Curves.h"
#include "Macros.h"

class GunfingerProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    GunfingerProcessor();
    ~GunfingerProcessor() override             { stopTimer(); }

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                     { return true; }
    const juce::String getName() const override         { return "Gunfinger"; }
    bool acceptsMidi() const override                   { return true; }
    bool producesMidi() const override                  { return false; }
    double getTailLengthSeconds() const override        { return 2.0; }

    int getNumPrograms() override                       { return gun::NumPresets; }
    int getCurrentProgram() override                    { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void applyPreset (int index);

    // ---- macros. The message thread edits these; the audio thread only reads them.
    static constexpr int MacroSlots = 6;
    struct MacroSlot { std::atomic<int> param { -1 }; std::atomic<float> amount { 0.0f }; };
    struct Macro
    {
        juce::String name;
        std::array<MacroSlot, MacroSlots> slots;
        std::atomic<int> cc { -1 };                 // MIDI controller that moves it, or -1
        std::atomic<float> fromMidi { -1.0f };      // newest controller value the host hasn't been told about yet
    };
    std::array<Macro, gun::NumMacros> macros;
    std::atomic<int> learning { -1 };               // macro waiting for a MIDI controller

    juce::RangedAudioParameter* macroParam (int m) const { return state.getParameter ("macro" + juce::String (m + 1)); }
    float macroAmount (int m, int param) const;
    bool  setMacroAmount (int m, int param, float amount);   // 0 unmaps; false when all six places are taken
    void  clearMacro (int m);
    int   macroTargets (int m) const;
    void  setMacroValue (int m, float v);
    void  rollMacros();
    void  resetMacros();
    float effectiveNorm (int param) const;          // where a control sits with the macros added, 0..1

    static std::unique_ptr<juce::PropertiesFile> openSettings();

    juce::AudioProcessorValueTreeState state;

    // engine readings for the display, written by the audio thread
    std::atomic<float> showPos[2] { 0.5f, 0.5f }, showCut[2] { 1000.0f, 1000.0f }, showHit { 0.0f }, showPhase { 1.0f }, showLevel { 0.0f };
    const gun::Wavetables& tables() const               { return engine->tables(); }

private:
    void handleMidi (const juce::MidiMessage&);

    std::unique_ptr<gun::Engine> engine = std::make_unique<gun::Engine>();
    void timerCallback() override;
    float macroValue (int m) const;
    void pushParams();

    std::array<std::atomic<float>*, gun::NumParams> raw {};
    std::array<std::atomic<float>*, gun::NumMacros> rawMacro {};
    std::atomic<bool> learned { false };
    int program = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GunfingerProcessor)
};
