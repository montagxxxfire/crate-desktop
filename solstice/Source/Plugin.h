#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <memory>
#include "Engine.h"
#include "Macros.h"
#include "Starter.h"
#include <vector>

class SolsticeProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    SolsticeProcessor();
    ~SolsticeProcessor() override             { stopTimer(); }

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
    std::array<Macro, sol::NumMacros> macros;
    std::atomic<int> learning { -1 };               // macro waiting for a MIDI controller

    juce::RangedAudioParameter* macroParam (int m) const { return state.getParameter ("macro" + juce::String (m + 1)); }
    float macroAmount (int m, int param) const;
    bool  setMacroAmount (int m, int param, float amount);   // 0 unmaps; false when all six places are taken
    void  clearMacro (int m);

    // ---- the matrix. Rows are the four movers, then the eight macros.
    static constexpr int MatrixRows = sol::Engine::NumMovers + sol::NumMacros;
    static constexpr int MoverSlots = sol::Engine::MaxMods / sol::Engine::NumMovers;
    std::array<std::array<MacroSlot, MoverSlots>, sol::Engine::NumMovers> movers;
    float matrixAmount (int row, int param) const;             // -1..1
    bool  setMatrixAmount (int row, int param, float amount);  // false when the row is full
    static int dedicatedControl (int mover, int param);        // wobble and bite have knobs of their own for some targets, or -1

    // ---- sounds: the factory presets, then the ones you saved
    struct Sound { juce::String name, hint, category; int group = -1; unsigned tags = 0; juce::File file; };
    std::vector<Sound> sounds;
    int  currentSound() const { return current; }              // -1 after New sound
    juce::String soundName() const;
    juce::String soundCategory() const;
    void loadSound (int index);
    bool saveSound (const juce::String& name);
    void deleteSound (int index);
    void newSound (int kind, int dirty, int moves, int talks);
    void rescanSounds();
    static juce::File soundFolder();

    int   macroTargets (int m) const;
    void  setMacroValue (int m, float v);
    void  rollMacros();
    void  resetMacros();
    float effectiveNorm (int param) const;          // where a control sits with the macros added, 0..1

    static std::unique_ptr<juce::PropertiesFile> openSettings();

    juce::AudioProcessorValueTreeState state;

    // engine readings for the display, written by the audio thread
    std::atomic<float> showVowel { 0.0f }, showLevel { 0.0f };
    std::atomic<int>   showBands { 24 };
    std::atomic<float> showPhase { 0.0f }, showWobble { 0.0f }, showBite { 0.0f };
    std::array<std::atomic<float>, sol::Engine::MaxBands> showGain {};

private:
    void handleMidi (const juce::MidiMessage&);

    std::unique_ptr<sol::Engine> engine = std::make_unique<sol::Engine>();
    void timerCallback() override;
    float macroValue (int m) const;
    void pushParams();

    std::array<std::atomic<float>*, sol::NumParams> raw {};
    std::array<std::atomic<float>*, sol::NumMacros> rawMacro {};
    std::atomic<bool> learned { false };
    juce::AudioBuffer<float> voiceIn;
    void setValues (const float* values, int macrosFrom);
    void resetMovers();
    juce::ValueTree makeState();
    void readState (juce::ValueTree, bool keepControllers);

    int program = 0, current = 0;
    juce::String newName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SolsticeProcessor)
};
