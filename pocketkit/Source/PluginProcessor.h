// PocketKit - the plugin: parameters, the kit's state, and everything the window's buttons do.
#pragma once
#include <JuceHeader.h>
#include "Design.h"
#include "Engine.h"
#include "Library.h"
#include "Make.h"
#include "Drummer.h"

namespace pkit
{
enum Source { srcSynth, srcSample, srcDesign, srcAcoustic, kNumSources };

struct PadState
{
    int source = srcSynth;
    juce::String path, name;          // the sample
    bool missing = false, locked = false;
    pk::VoiceParams kept[kNumSources];          // each source remembers its own knob settings
    bool has[kNumSources] {};
};
struct LoopState { juce::String path, name; double beats = 4; bool missing = false, made = false; };      // made: PocketKit's own, from 'spec'
struct BreakState { int builtin = 0; juce::uint32 seed = 1; juce::String path, name; double beats = 4; std::vector<float> cuts; float sense = 0.55f; bool missing = false; };      // builtin -1: a recording, -2: the acoustic drummer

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
    LoopSpec spec;                    // the perc loop PocketKit makes itself
    BreakState brk;
    int style = 3;
    DrumSpec drummer; bool haveDrummer = false;      // haveDrummer: there is a take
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
    void newKit (int g, int newStyle = -1);      // sounds, beat and break for this genre (style -1: one of its styles)
    bool generateSamples (int pad = -1);         // brand-new samples to suit the style, for one pad or all unlocked ones
    bool isGenerated (int v) const { return pads[v].source == srcSample && pads[v].path.contains ("Generated"); }
    // ---- perc loop ----
    void newLoop();                   // weave a new one from the style's rhythms
    void loopChanged();               // the layers were edited
    void loadLoop (const juce::File&);
    juce::File saveLoop();
    const std::vector<juce::uint8>& loopPeaks() const { return peaksOfLoop; }
    // ---- break ----
    void setBuiltinBreak (int i);
    bool makeNewBreak();              // a new performance to suit the style
    bool addBreak (const juce::File&);
    void sliceBreak (int even);       // 0: at the hits, else that many equal parts
    void breakOriginal();             // the steps play the break as it was recorded
    void chop (float amount);
    void breakChanged();              // slices or length were edited
    int slicesToPads();
    juce::File saveBreak();
    void playSlice (int i);
    void jungleEdit();                // cuts it up the way jungle does: moved snares, rushes, slides, stretches
    // ---- acoustic drummer ----
    bool drummerOn() const { return brk.builtin == -2; }
    void newTake (int family = -1);   // a new performance; -1: the way of playing that suits the style
    void retake();                    // the same take again, with the player's settings as they are now
    void drummerChanged (bool parts = true, bool sound = true);      // worked out in the background; heard as soon as it's ready
    void drummerNow();                // the same, at once
    bool drummerBusy() const { return worker.busy; }
    void kitToPads();                 // play the acoustic kit from the pads
    juce::File drummerMidi() const;
    static int padPiece (int v) { static const int m[kPads] = { pcKick, pcSnare, pcRimshot, pcHat, pcOpen, pcTomLo, pcStick, pcRide }; return m[v & 7]; }
    static const char* padPieceName (int v) { static const char* n[kPads] = { "kick", "snare", "rimshot", "hi-hat", "open hat", "floor tom", "side stick", "ride" }; return n[v & 7]; }
    SampleData::Ptr breakAudio() const { return heldBreak; }
    double breakSteps() const { return brk.beats * 4.0; }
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
    juce::File dragMidi() const, dragAudio() const, dragRack() const;
    void atTempo();                   // make sure the loop is worked out for the tempo right now
    struct Exported { juce::File dir, rack, midi; };
    Exported exportKit() const;
    bool exportMidi (const juce::File& f) const { writeMidi (f, false, 48, 49); return f.existsAsFile(); }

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
    void refreshLoop(); void refreshBreak();
    std::vector<int> candidates (const SoundSet&, int pad) const;
    int genreFit (const Sound&) const;
    int songBars (int bars, const Controls&) const;
    void writeMidi (const juce::File&, bool withLoops, int breakNote, int loopNote) const;
    juce::File tempDir() const;

    std::atomic<float>*raw[kPads][9] {}, *rSwing, *rDrive, *rOut, *rRoom, *rBreak, *rBreakLev, *rLoop, *rLoopLev, *rSync, *rTempo, *rBr[8], *rSeparate;
    SampleData::Ptr heldBreak, loopRaw; std::vector<float> loopCuts; std::vector<juce::uint8> peaksOfLoop; double loopBpm = 0;
    std::map<juce::String, Mono> layerCache; StrikeCache strikes;
    double freePpq = 0;
    bool wasFree = false;
    float fillBackup[kPads][kSteps] {};
    int fillRolls[kPads][kSteps] {};
    juce::uint32 fillSeed = 1;
    juce::Random random;
    SampleData::Ptr held[kPads], heldLoop;
    struct Walk { juce::StringArray paths; int at = 0; } walk[kPads];
    juce::StringArray loopWalk;
    std::vector<juce::ValueTree> undoStack;
    juce::CriticalSection model;
    // works out the drummer's part away from the window and the audio
    struct DrumResult { Played take; SampleData::Ptr pad[kPads]; bool hasTake = false, hasPads = false; };
    class Worker : public juce::Thread
    {
    public:
        Worker() : juce::Thread ("PocketKit drummer") {}
        ~Worker() override { quit(); }
        void quit() { stop = true; stopThread (5000); }
        void ask (const DrumSpec&, bool take, bool pads);
        bool collect (DrumResult&);
        DrumResult now (const DrumSpec&, bool take, bool pads);
        std::atomic<bool> busy { false };
    private:
        void run() override; static DrumResult work (const DrumSpec&, bool take, bool pads, HitCache&, const std::function<bool()>& stop);
        juce::CriticalSection lock, cacheLock; DrumSpec spec; bool wantTake = false, wantPads = false, ready = false; int round = 0;      // round: anything started before it is out of date
        std::atomic<bool> stop { false }; DrumResult done; HitCache cache;
    } worker;
    void takeResult (DrumResult&); bool acousticPads() const { for (auto& p : pads) if (p.source == srcAcoustic) return true; return false; }
    SampleData::Ptr drumTake, drumPads[kPads]; std::vector<float> takeCuts; int ticks = 0; bool keepCuts = false;      // opening a project or undoing: the slicing is already as you left it
};
} // namespace pkit
