// PocketKit - the plugin: parameters, the kit's state, and everything the window's buttons do.
#pragma once
#include <JuceHeader.h>
#include "Design.h"
#include "Engine.h"
#include "Library.h"
#include "Produced.h"
#include "Drummer.h"
#include "Studio.h"
#include "Faces.h"
#include "Grow.h"

namespace pkit
{
constexpr int kGhostMix = 8;      // the ghost row writes for several drums at once
enum Source { srcSynth, srcSample, srcDesign, srcAcoustic, kNumSources };

struct PadState
{ bool auto_ = false;      // auto_: its sample came with the kit, not from you
       
    int source = srcSynth;
    juce::String path, name;          // the sample
    bool missing = false, locked = false;
    pk::VoiceParams kept[kNumSources];          // each source remembers its own knob settings
    bool has[kNumSources] {};
};
struct LoopState { juce::String path, name; double beats = 4; bool missing = false, made = false; };      // made: PocketKit's own, from 'spec'
struct BreakState { int builtin = 0; juce::uint32 seed = 1; juce::String path, name; double beats = 4; std::vector<float> cuts; float sense = 0.55f; bool missing = false; char own[4][17] = { "x.x.......xx....", "....x..g.g..x..g", "x.x.x.x.x.x.x.x.", "..........x....." }; };      // builtin -1: a recording, -2: the acoustic drummer, 4: your own steps in 'own'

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
    bool producesMidi() const override { return true; }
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
    // the full designers. While one is on, its finished sound is the design on the pad, and its curves and the simple page's are the same
    std::unique_ptr<DrumStudio> studio[2]; bool studioOn[2] {}; juce::AudioBuffer<float> studioHit[2]; DrumStudio& openStudio (int which); void pollStudio();
    int genre = 1, selected = 0;
    juce::String selectedSound;       // the sound chosen on the map (not saved)
    double genreBpm = 90;
    std::atomic<bool> logicNotes { false };      // number MIDI by pad, 36 up, the way Logic's Drum Machine Designer lays out dropped sounds
    bool hasFill = false;
    int ghostDrum = kGhostMix; float ghostAmount = 0.5f;      // the ghost row: which drum it writes for, and how much
    void makeGhosts(); void useGhost (int drum); int liftGhosts();
    int fillType = 0, fillLen = 8;
    juce::Point<int> windowSize { 1260, 860 };

    static juce::String padId (int v, const char* what) { return "p" + juce::String (v + 1) + "_" + what; }
    float get (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    void set (const juce::String& id, float v);
    pk::VoiceParams padParams (int v) const;
    void setPadParams (int v, const pk::VoiceParams&);
    Controls controls() const;

    void newSounds(); void newBeat(); void newBreak(); void setLevel (bool up); bool settingKit = false;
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
    void setOwnBreak();               // a break written step by step: kick, snare, hat, open hat
    void ownChanged();                // its steps were edited
    const std::vector<int>& sliceKinds();                       // what each slice mostly is: 0 kick, 1 snare, 2 hat, 3 quiet
    void breakBars (int n);           // how many bars the edit runs
    void breakCut (int bar, int which);                         // one of the ready cuts (pk::cuts)
    void breakMove (int bar, int move);                         // pk::Move, on this bar
    // ---- faces ----
    pk::Faces faces;                  // each face's own settings; its rows are a copy of the steps, see pull and push
    int face = pk::Rings; bool allBars = true;
    void pull (int bar);              // the steps, as the faces see them
    void push (int bar);              // and back: only rows that changed, keeping how hard each hit is
    void inspire (int bar);
    std::atomic<double> playPos { -1.0 };                       // where the beat is, in steps
    std::atomic<bool> recording { false }, recorded { false };  // recording: taps and MIDI notes are written into the steps
    void tap (int v, float vel) { engine.hit (v, vel); if (recording) tapped[v] = vel; }
    // ---- finding and growing sounds ----
    juce::String findFromLibrary();   // a kit from your own sounds, to suit the genre; says what happened
    std::vector<int> options (int v) const { const auto s = library->sounds(); auto c = candidates (*s, v); std::stable_sort (c.begin(), c.end(), [&] (int a, int b) { return genreFit (s->s[(size_t) a]) > genreFit (s->s[(size_t) b]); }); return c; }
    pk::Gene geneOf (int v);
    void useGrown (int v, const pk::Gene&, const std::vector<float>& audio, double rate);
    int growKit (float amount);       // every unlocked pad moves a little from where it is
    // ---- acoustic drummer ----
    bool drummerOn() const { return brk.builtin == -2; }
    void newTake (int family = -1);   // a new performance; -1: the way of playing that suits the style
    void useGroove (const DrumSpec&); // one from the list, or one of yours
    struct MyGroove { juce::String name; juce::File file; }; juce::Array<MyGroove> myGrooves() const; static juce::File grooveDir() { return Library::musicDir().getChildFile ("Grooves"); } juce::File saveGroove (const juce::String& name); bool loadGroove (const juce::File&);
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
    struct LogicKit { juce::File dir; juce::StringArray sounds; juce::File midi; };
    LogicKit exportLogic() const;                // a sound for each pad, in pad order, and the beat to match
    int padNote (int v) const { return logicNotes ? 36 + v : pk::voiceMidiNote (v); }
    void atTempo();                   // make sure the loop is worked out for the tempo right now
    struct Exported { juce::File dir, rack, midi; };
    Exported exportKit() const;
    bool exportMidi (const juce::File& f) const { writeMidi (f, false, 48, 49); return f.existsAsFile(); }

    // ---- transport ----
    std::atomic<bool> hostPlaying { false }, playButton { false };
    // the window's own Play can play one part alone: 0 pads and ghosts, 1 the break, 2 the perc loop, -1 everything that is on
    std::atomic<bool> justPage { true }; std::atomic<int> pagePart { 0 }; bool partOn (int) const; void setPart (int, bool);
    std::atomic<double> hostBpm { 0 };
    double bpm() const { const double h = hostBpm; return h > 0 ? h : (double) get ("tempo"); }
    void changedKit() { sendChangeMessage(); }

private:
    void timerCallback() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    static BusesProperties buses();
    juce::ValueTree toTree (bool whole = false) const;
    void fromTree (const juce::ValueTree&, bool soundsOnly);
    void refreshPad (int v);
    void refreshLoop(); void refreshBreak();
    std::vector<int> candidates (const SoundSet&, int pad) const;
    int genreFit (const Sound&) const;
    int songBars (int bars, const Controls&) const;
    // the break as separate hits: each different slice (with its pitch, length, direction...) is one sound, and 'hits' says when they play
    struct BreakHits { struct Hit { double beat; int sound; float vel; double len; }; struct Sound { int step, steps, reps; juce::String name; }; std::vector<Sound> sounds; std::vector<Hit> hits; int bars = 1; };
    BreakHits breakHits() const;
    juce::AudioBuffer<float> renderSlice (double sr, double tempo, const BreakHits::Sound&) const;
    static std::vector<int> spareNotes (int n);                   // notes for a rack's extra pads, clear of the eight drums
    void writeMidi (const juce::File&, bool withLoops, int breakNote, int loopNote) const;
    juce::File tempDir() const;

    std::atomic<float>*raw[kPads][9] {}, *rSwing, *rDrive, *rOut, *rRoom, *rBreak, *rGhost, *rGhostLev, *rBreakLev, *rLoop, *rLoopLev, *rSync, *rTempo, *rBr[8], *rSeparate, *rMidi;
    SampleData::Ptr heldBreak, loopRaw; std::vector<float> loopCuts; std::vector<juce::uint8> peaksOfLoop; double loopBpm = 0;
    std::vector<int> kinds; const void* kindsOf = nullptr; std::array<pk::Row, kPads> pulled {};
    std::atomic<float> tapped[kPads] {}; struct Rec { double at; int v; float vel; } rec[64]; int numRec = 0;      // rec: audio thread only
    struct Off { int in, note; } offs[128]; int numOffs = 0;
    std::map<juce::String, Mono> layerCache; StrikeCache strikes;
    double freePpq = 0;
    std::atomic<bool> wasFree { false }; std::atomic<float>* rPads = nullptr;
    float fillBackup[kPads][kSteps] {};
    int fillRolls[kPads][kSteps] {}, fillGhostPad[kSteps] {}; float fillTune[kPads][kSteps] {}, fillGhosts[kSteps] {};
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
