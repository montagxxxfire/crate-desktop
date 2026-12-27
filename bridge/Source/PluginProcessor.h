#pragma once
#include <JuceHeader.h>
#include "BridgeFx.h"

// A sound sent from Crate: decoded audio plus how to play it.
struct BridgeClip : public juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<BridgeClip>;
    juce::AudioBuffer<float> audio;
    juce::String name, key, file;
    bool loop = false;
    double beats = 0.0;   // length in beats (loops only)
    int seq = 0;
    double rate = 1.0;    // playback speed when not locked to the DAW (pitch for one-shots)
    int tag = 0;          // which tool made it (studio::Tag), 0 for a file
    bool keepPhase = false;
};

// What MIDI notes from the DAW play: one sound across the keyboard, slices from C3 up, or a drum kit (General MIDI).
struct CrateSampler : public juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<CrateSampler>;
    enum Mode { Chromatic = 0, Slices = 1, Kit = 2 };
    juce::OwnedArray<juce::AudioBuffer<float>> zones;
    juce::String name;
    int root = 60;
    int mode = Chromatic;
};

// notes a tool sends out as MIDI, looped in time with the DAW (for an instrument plugin on another track)
struct MidiLoop : public juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<MidiLoop>;
    struct N { int pitch = 60; double start = 0.0, len = 1.0; float vel = 0.8f; };
    std::vector<N> notes;
    double beats = 16.0;
    juce::String name;
};

class CrateBridgeProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    CrateBridgeProcessor();
    ~CrateBridgeProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Crate Bridge"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // shared with the editor (message thread)
    juce::AudioParameterFloat* gain = nullptr;
    juce::AudioParameterBool* syncToHost = nullptr;
    BridgeClip::Ptr getShownClip() const { return shown; }
    bool isCrateConnected() const;
    double getHostBpm() const { return hostBpm.load(); }
    bool isHostPlaying() const { return hostPlaying.load(); }
    bool isSounding() const { return sounding.load(); }
    juce::File exportForDrag();          // copies the current sound to Music/Crate Exports/Bridge
    void stopSound();
    static juce::File bridgeDir();
    // the library Crate shares, for the in-plugin browser
    const juce::var& getLibrary() const { return library; }
    int getLibraryVersion() const { return libVersion; }
    // loops at normal (0), half (1) or double (2) time; shared with Crate
    int getTimeMode() const { return timeMode.load(); }
    void setTimeMode (int m) { timeMode = juce::jlimit (0, 2, m); timeModeT = juce::Time::currentTimeMillis(); }
    static double timeFactorOf (int m) { return m == 1 ? 2.0 : m == 2 ? 0.5 : 1.0; }
    // a clip dropped on the window: Crate ranks your library by how well each sound goes with it
    void requestMatch (const juce::File& clip);
    int getMatchVersion() const { return matchVersion; }
    juce::StringArray matchPaths;
    juce::String matchName;
    // sounds dragged into the DAW count as used in Crate's "Never used"
    void noteUsed (const juce::StringArray& files);
    juce::String getProjectKey() const { return projectKey; }
    void auditionFile (const juce::var& sound, double semis);
    void prefetch (const juce::var& sound, double semis);   // decode in the background so the next click plays at once
    float getPlayFrac() const { return playFrac.load(); }    // where the playing loop is, 0..1
    juce::String getLastCommandFile() const { return lastCommandFile; }
    // the session key as a root (0-11, or -1) and mode
    bool sessionKey (int& root, bool& major) const;
    // the tools in the plugin (Pattern, Chop, Stack) render a loop and play it here
    void playRendered (juce::AudioBuffer<float>&& audio, const juce::String& name, bool loop, double beats, int tag = 0);
    int currentTag() const;                    // the tool whose loop is sounding, or 0
    // the sampler your DAW's MIDI plays
    void setSampler (CrateSampler::Ptr s, int owner);
    void samplerFromSound (const juce::var& sound);
    juce::String getSamplerName() const { return samplerShown != nullptr ? samplerShown->name : juce::String(); }
    int getSamplerMode() const { return samplerShown != nullptr ? samplerShown->mode : 0; }
    int samplerOwner = 0;                      // 0 follows the browser, otherwise the tool that set it
    std::atomic<int> lastNote { -1 };
    // the session key: from Live (Crate Key device) or Crate
    juce::String getSessionKey (juce::String* source = nullptr) const;
    bool matchKey = true;
    bool followDaw = true, showFilters = true;
    // MIDI out: a tool's notes, played while the DAW plays (route them to an instrument on another track)
    void setMidiOut (MidiLoop::Ptr m);
    void disarm (int tag) { const juce::SpinLock::ScopedLockType lock (swapLock); if (armed != nullptr && armed->tag == tag) armed = nullptr; }
    MidiLoop::Ptr midiOutShown() const { return midiShown; }                     // tool loops start and stop with the DAW's transport
    juce::String manualKey;                    // a key chosen in the plugin ("A minor"); empty follows Live or Crate
    std::atomic<int> timeMode { 0 };
    juce::int64 timeModeT = 0;
    int matchVersion = 0, matchSeq = -1;
    juce::String lastMatchStamp;
    juce::String dismissedKey;
    bool readSound (const juce::File& f, juce::AudioBuffer<float>& out);   // stereo, at the plugin's sample rate
    double renderBpm() const;
    double loopBeats (const juce::var& sound) const;
    double renderRate() const { return sr; }
    // effects on everything the plugin plays, and 8 automatable macros that drive them
    bfx::State fx;
    juce::AudioParameterFloat* macro[bfx::NM] = {};
    // what a finished file should sound like: the plugin's volume and effects printed in, never clipping
    void printAudio (juce::AudioBuffer<float>& b, bool loop);
    // the sampler, like Simpler: how a note plays (0 one-shot, 1 gate, 2 loop), envelope, voices and glide
    std::atomic<int> smpPlay { 1 }, smpVoices { 16 };
    std::atomic<float> smpA { 0.002f }, smpD { 0.3f }, smpS { 1.0f }, smpR { 0.12f }, smpGlide { 0.0f }, smpStart { 0.0f }, smpLoopA { 0.0f }, smpLoopB { 1.0f };
    std::atomic<bool> smpLegato { true };
    juce::MidiKeyboardState keyState;   // the on-screen keyboard in the Sampler tab; it also shows the notes your DAW sends
    void stopAll();                    // the loop, every sampler voice and the MIDI out, at once
    // the key of what you play: learned from the MIDI coming in (for DAWs like Logic that don't share their key)
    std::atomic<bool> keyFromMidi { false };
    juce::String getMidiKey() const { return midiKey; }
    // the tools (Pattern, Sampler, Stack, Chords, Sketch, FX) live here, so closing the window keeps them playing and editable
    int uiTab = 0, uiW = 1180, uiH = 780, uiToolW = 0; bool uiSplit = true;   // the window, as you left it
    juce::StringArray recents;   // files played here, newest first
    juce::var uiSelected;   // the sound picked in the browser

private:
    void timerCallback() override;
    void readCommand();
    void writeHostState();
    BridgeClip::Ptr loadClip (const juce::var& cmd);
    BridgeClip::Ptr makeAudition (const juce::var& sound, double semis);
    // decoded sounds, so auditioning is instant the second time (and the first, when prefetched)
    juce::CriticalSection cacheLock;
    juce::HashMap<juce::String, BridgeClip::Ptr> cache;
    juce::StringArray cacheOrder;
    juce::ThreadPool loader { 1 };
    juce::ThreadPool auditioner { 1 };   // clicks get their own thread, never stuck behind prefetching
    std::atomic<int> auditionSeq { 0 };
    void startClip (BridgeClip::Ptr clip);
    std::atomic<float> playFrac { 0.0f };
    juce::String lastCommandFile;

    double sr = 44100.0;
    juce::AudioFormatManager formats;

    juce::SpinLock swapLock;
    BridgeClip::Ptr pending, playing, shown, armed;   // armed: the last tool loop, started again when the DAW plays
    juce::Array<BridgeClip::Ptr> keepAlive;   // released on the message thread, never the audio thread
    std::atomic<bool> pendingStop { false }, pendingStart { false };

    // audio-thread state
    double readPos = 0.0;
    bool freeRunning = false;

    std::atomic<double> hostBpm { 0.0 }, hostPpq { 0.0 };
    std::atomic<bool> hostPlaying { false }, sounding { false };
    juce::Time lastCommandTime, lastCrateBeat;
    int lastSeq = -1;
    juce::int64 lastNowMod = 0;
    juce::String instanceId;
    juce::var library;
    int libVersion = 0;
    juce::int64 lastLibMod = 0, lastCrateMod = 0;
    std::atomic<bool> libParsing { false };
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);
    void takeLibrary (const juce::var& v, juce::int64 mod);
    juce::File libCache() const { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Crate Bridge").getChildFile ("library-last.json"); }
    juce::String projectKey, liveKey;
    juce::int64 liveT = 0, lastLiveMod = 0;
    void readLibrary();
    void renderClip (juce::AudioBuffer<float>&, double bpm, double ppq, bool havePpq, bool hostIsPlaying, bool wasPlaying, bool fresh, int oldN, bool oldLoop);

    // sampler (audio thread)
    struct SVoice { bool on = false, rel = false; const juce::AudioBuffer<float>* buf = nullptr; double pos = 0.0, rate = 1.0, target = 1.0, glide = 0.0, endPos = 0.0, la = 0.0, lb = 0.0; float gain = 0.0f, env = 0.0f, attInc = 1.0f, decInc = 0.0f, sus = 1.0f, relCoef = 0.999f; int note = -1, zone = -1, stage = 0, mode = 1; bool loopOn = false; juce::uint32 age = 0; };
    int heldStack[16] = {}; int heldN = 0;
    std::atomic<float> pcWeight[12] {};
    juce::String midiKey;
    bfx::Engine fxEngine;
    std::atomic<bool> stopAllReq { false };
    void updateMidiKey();
    SVoice voices[16];
    juce::uint32 voiceAge = 0;
    CrateSampler::Ptr pendingSampler, activeSampler, samplerShown;
    juce::Array<CrateSampler::Ptr> samplerKeep;
    std::atomic<bool> samplerSwap { false };
    MidiLoop::Ptr midiPending, midiLoop, midiShown;
    juce::Array<MidiLoop::Ptr> midiKeep;
    std::atomic<bool> midiSwap { false };
    bool midiActive[128] = {};
    void renderMidiOut (juce::MidiBuffer& out, int numSamples, double bpm, double ppq, bool havePpq, bool hostIsPlaying);
    void renderSampler (juce::AudioBuffer<float>&, const juce::MidiBuffer&);
    void renderVoice (SVoice&, juce::AudioBuffer<float>&, int from, int to, float g);
    void noteOn (int note, float vel);
    void noteOff (int note);
    int tick = 0;

public:
    std::shared_ptr<void> toolSet;   // last member: destroyed first, while everything the tools use still exists
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrateBridgeProcessor)
};
