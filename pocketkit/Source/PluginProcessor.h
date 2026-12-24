// PocketKit - the plugin: parameters, the kit's state, and everything the window's buttons do.
#pragma once
#include <JuceHeader.h>
#include "Design.h"
#include "Engine.h"
#include "Library.h"

namespace pkit
{
enum Source { srcSynth, srcSample, srcDesign };

struct PadState
{
    int source = srcSynth;
    juce::String path, name;          // the sample
    bool missing = false, locked = false;
    pk::VoiceParams kept[3];          // each source remembers its own knob settings
    bool has[3] {};
};
struct LoopState { juce::String path, name; double beats = 4; bool missing = false; };

class Processor : public juce::AudioProcessor, public juce::ChangeBroadcaster, private juce::Timer
{
public:
    Processor();
    ~Processor() override;

    // ---- AudioProcessor ----
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "PocketKit"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- the kit ----
    juce::AudioProcessorValueTreeState apvts;
    Engine engine;
    juce::SharedResourcePointer<Library> library;
    PadState pads[kPads];
    LoopState loop;
    Design designs[2];                // kick, snare
    int genre = 1, selected = 0;
    juce::String selectedSound;       // the sound chosen on the map (not saved)
    double genreBpm = 90;
    bool hasFill = false;
    int fillType = 0, fillLen = 8;
    juce::Point<int> windowSize { 1240, 820 };

    static juce::String padId (int v, const char* what) { return "p" + juce::String (v + 1) + "_" + what; }
    float get (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    void set (const juce::String& id, float v);
    pk::VoiceParams padParams (int v) const;
    void setPadParams (int v, const pk::VoiceParams&);
    Controls controls() const;

    void newSounds(); void newBeat(); void newBreak();
    void newKit (int g);              // sounds, beat and break for this genre
    void classicKitSounds (int i);
    void rollPad (int v);
    bool loadPad (int v, const juce::File&, bool audition = true);
    void setSource (int v, int source);
    void shuffleFromLibrary (bool nearby);
    void stepPad (int v, int dir);    // walk to the next sound like this one
    void stepLoop (int dir);
    void clearBeat();
    void setBars (int n);
    void makeFill (bool another); void removeFill();
    juce::String canWalk (int v) const;

    void designChanged (int which, bool audition);      // re-render the kick (0) or snare (1) designer
    void useDesign (int which);
    juce::AudioBuffer<float> renderedDesign (int which) const;
    juce::AudioBuffer<float> designAudio (int which) const { const int v = designPad (which); return pads[v].source == srcDesign && held[v] != nullptr ? held[v]->audio : renderedDesign (which); }
    bool matchPad (int which);        // follow the pad's current sample
    juce::File saveDesign (int which);
    static int designPad (int which) { return which == 0 ? (int) pk::Kick : (int) pk::Snare; }

    void preview (const juce::String& path);
    SampleData::Ptr readSound (const juce::File&, double maxSeconds) const;

    // ---- undo ----
    void mark();                      // remember the kit as it is now, before a change
    void undo();
    bool canUndo() const { return ! undoStack.empty(); }

    // ---- saved kits and export ----
    static juce::File kitDir() { return Library::musicDir().getChildFile ("Kits"); }
    bool saveKit (const juce::String& name);
    bool loadKit (const juce::File&);
    juce::AudioBuffer<float> renderLoop (double sampleRate, double bpm, int onlyPad = -1) const;
    juce::File dragMidi() const, dragAudio() const;
    struct Exported { juce::File dir, rack, midi; };
    Exported exportKit() const;

    // ---- transport ----
    std::atomic<bool> hostPlaying { false }, playButton { false };
    std::atomic<double> hostBpm { 0 };
    double bpm() const { const double h = hostBpm; return h > 0 ? h : (double) get ("tempo"); }
    void changedKit() { sendChangeMessage(); }

private:
    void timerCallback() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    static BusesProperties buses();
    juce::ValueTree toTree() const;
    void fromTree (const juce::ValueTree&, bool soundsOnly);
    void refreshPad (int v);
    void refreshLoop();
    std::vector<int> candidates (const SoundSet&, int pad) const;
    int genreFit (const Sound&) const;
    void writeMidi (const juce::File&, bool withLoops, int breakNote, int loopNote) const;
    juce::File tempDir() const;

    std::atomic<float>*raw[kPads][9] {}, *rSwing, *rDrive, *rOut, *rRoom, *rBreak, *rBreakLev, *rLoop, *rLoopLev, *rSync, *rTempo;
    double freePpq = 0;
    bool wasFree = false;
    float fillBackup[kPads][kSteps] {};
    juce::uint32 fillSeed = 1;
    juce::Random random;
    SampleData::Ptr held[kPads], heldLoop;
    struct Walk { juce::StringArray paths; int at = 0; } walk[kPads];
    juce::StringArray loopWalk;
    std::vector<juce::ValueTree> undoStack;
    juce::CriticalSection model;
};
} // namespace pkit
