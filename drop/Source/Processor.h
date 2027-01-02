// Crate Drop - the plug-in itself: keeps the drop, its sounds and your undo, plays in time with the DAW, and makes the files you drag out
#pragma once
#include "Rack.h"
#include "Plugins.h"

namespace drp
{
enum Lvl { lA, lB, lC, lD, lDrums, lMaster, kLevels };
class Processor : public juce::AudioProcessor, private juce::Timer
{
public:
    Processor(); ~Processor() override;
    void prepareToPlay (double, int) override; void releaseResources() override {} void processBlock (Buffer&, juce::MidiBuffer&) override; using juce::AudioProcessor::processBlock; bool isBusesLayoutSupported (const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const String getName() const override { return "Crate Drop"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 4; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const String getProgramName (int) override { return "Drop"; } void changeProgramName (int, const String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    // ---- the drop. All of this belongs to the window's thread
    Drop d; juce::AudioProcessorValueTreeState params; juce::ChangeBroadcaster changed; int version = 0;
    enum SoundsFrom { both, lowOnly, solOnly, highOnly, hilOnly }; int soundsFrom = both;
    void fresh (const String& style); void blank(); void vary(); void second(); void mark(); bool canUndo() const { return ! past.empty(); } bool canRedo() const { return ! future.empty(); } void undo(); void redo();
    void push();                                                     // after changing d: the audio side gets the new drop
    void setSource (int v, const Source&); void setMacro (int v, int m, float x); void stepSound (int v, int by); Source rollSource (int v) const; void stepHit (int row, int by); void undoableKit() { loadKit(); }
    bool loadSample (int v, const juce::File&); void hostPlugin (int v, const Found&, const String& crateSound = {}); void openWindow (int v); void closeWindow (int v); bool hasWindow (int v) const; String loading[4]; std::function<void (const String&)> say;
    String sourceName (int v) const; String sourceHint (int v) const; SamplePtr sampleOf (int v) const { return samples[v]; } Kit kitNow() const { return kit != nullptr ? *kit : Kit(); }
    const std::vector<Found>& instruments(); void rescan() { found.clear(); looked = false; }
    struct CrateSound { String name, id, group; }; const std::vector<CrateSound>& crateSounds(); const Found* crateInstrument();

    // ---- playing
    void play (bool); bool isPlaying() const { return running.load(); } void hear (int lane, int phrase); void hearHit (int row); void loopPhrase (int phrase); int looping = -1; std::atomic<int> keysTo { 0 }; std::atomic<double> beatNow { -1 }; std::atomic<float> meters[5]; double tempo() const { return bpmNow.load(); } bool hostRuns() const { return hosted.load(); } void setTempo (double b) { ownBpm = b; if (! hosted.load()) bpmNow = b; push(); }

    // ---- getting it out. lanes: a bit for each
    juce::File liveFile (int lanes); juce::File midiFile (int lanes); juce::File audioFile (int lanes); StringArray stemFiles(); juce::File rackFile(); int logicSounds(); juce::File exportDir() const; String fileName (int lanes) const; Buffer bounce (int lanes, double sr, double tail); String problem; static juce::File& exportRoot();
    std::vector<LiveTrack> tracks (int lanes, const juce::File& dir);
    int used() const;

    // ---- playing it in. While this is on, what you play goes into the phrase that's looping
    void record (bool); bool isRecording() const { return recording.load(); } juce::MidiKeyboardState typed; void listenAgain() { known.clear(); earsReady = 0; } double recordGrid = 1; bool recordOne = false; int recorded = 0;
    Trim trimNow (int v) const { return progKept != nullptr ? progKept->trim[v] : Trim(); }
private:
    static BusesProperties buses(); void timerCallback() override; std::shared_ptr<Player> playerFor (int v, bool forFile = false); void rebuild (int v); void loadKit(); void remember(); String snapshot(); void restore (const String&); void setLatencies(); void finishHost (int v, int ticket, std::unique_ptr<juce::AudioPluginInstance>, const String& error, Source);
    juce::File keepWav (const Sample&, const juce::File& dir, const String& name);
    juce::AudioPluginFormatManager formats; std::vector<Found> found; bool looked = false, lookedCrate = false; std::vector<CrateSound> crate;
    // what the audio side reads. An old one is only let go once the audio side has moved past it
    std::atomic<const Program*> prog { nullptr }; std::shared_ptr<const Program> progKept; std::atomic<Player*> players[4]; std::shared_ptr<Player> playerKept[4]; std::atomic<const Kit*> kitNowA { nullptr }; std::shared_ptr<const Kit> kit; struct Old { std::shared_ptr<const void> p; juce::uint32 at, ms; }; std::vector<Old> old; std::atomic<juce::uint32> blocks { 0 }; void retire (std::shared_ptr<const void> p);
    SamplePtr samples[4]; int tickets[4] = {}; juce::ThreadPool pool { 2 }; std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true); std::atomic<int> kitTicket { 0 };
    std::vector<std::unique_ptr<juce::DocumentWindow>> windows; Rack rack; std::atomic<bool> running { false }, hosted { false }; std::atomic<double> bpmNow { 174 }; double ownBpm = 174, pos = 0; std::atomic<double> seek { -1 }, loA { 0 }, hiA { 32 }; std::atomic<int> only { 31 }; std::atomic<bool> once { false }; std::atomic<int> tap { -1 }; std::atomic<float>* lev[kLevels] = {}; std::atomic<float>* follow = nullptr; double sr = 44100; int blockSize = 512; bool ready = false; std::vector<String> past, future;
    // how loud each sound is by itself, so the mix can set them level. Worked out away from the window's thread, once for each sound
    String loudKey (int v) const; void fillTrims (Program&); void listen(); void hearNow(); static Loud measure (const Drop&, int v, std::shared_ptr<Player>, std::shared_ptr<const Kit>, double bpm); std::map<String, Loud> known; std::set<String> asked; String wasKey[5]; Loud last[5]; bool hasLast[5] = {}; Probe ears[4]; std::atomic<int> earsReady { 0 }; const Player* heardAs[4] = {};
    struct Played { double beat; int note; float vel; bool on; }; void take(); juce::AbstractFifo fifo { 256 }; Played played[256]; std::map<int, Played> held; std::atomic<bool> recording { false }; Limiter limiter;
    std::map<String, juce::File> bounced;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
} // namespace drp
