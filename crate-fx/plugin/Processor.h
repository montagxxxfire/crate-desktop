#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "../engine/bass.h"
#include "../engine/corners.h"

struct Clip : juce::ReferenceCountedObject { // one generation of audio
    using Ptr = juce::ReferenceCountedObjectPtr<Clip>;
    juce::AudioBuffer<float> buf; double sr = 48000; float beats = 8; juce::String label;
    rp::Sample view() const { return { buf.getReadPointer(0), buf.getReadPointer(1), buf.getNumSamples(), (float) sr, beats }; }
};

class CrateBassProcessor : public juce::AudioProcessor, private juce::Timer {
public:
    CrateBassProcessor(); ~CrateBassProcessor() override;
    void prepareToPlay(double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return tail; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; } void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*, int) override;

    // everything below runs on the message thread unless marked
    static constexpr double maxSeconds = 24;
    juce::RangedAudioParameter *macro[rp::NMACRO], *param[rp::NPARAM], *on[rp::NMOD], *monitor, *sync;
    // the XY effect: every one of its settings is a parameter, so the DAW can draw them all
    juce::RangedAudioParameter *xyParam[cor::NP] = {}, *xyOn, *xyPost; bool xyHold = true, xyOpen = false; cor::Patch xyPatch() const; void xySet(const cor::Patch&, bool values);
    struct XySee { float px = .5f, py = .5f, am[4] = {}; } xySee; juce::SpinLock xySeeLock;
    rp::State snapshot() const;                       // maps, order and steps, plus live knob values
    void edit(std::function<void(rp::State&)>);       // change maps, order, steps or names
    void loadPatch(const juce::String& text); static juce::File crateFolder() { auto f = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Crate/Bass prints"); f.createDirectory(); return f; } juce::String patchText() const; void applyState(const rp::State&);
    void loadPreset(int, bool withSource); void loadSource(int); bool loadFile(const juce::File&); void addClip(Clip::Ptr, bool clearHistory);
    void selectGeneration(int); void clearClips() { gens.clear(); gen = -1; publish(); } void setBeats(float);
    void print(int passes, float drift, float repitch); bool printing() const { return busy; } int printDone() const { return done; }
    juce::File writeTempWav() const; bool writeWav(const juce::File&) const;
    static void set(juce::RangedAudioParameter* p, float v) { p->setValueNotifyingHost(v); }

    // a sound of your own for the convolution: kept in Crate FX's folder, so a project finds it again
    juce::String irFile; juce::AudioBuffer<float> irBuf; double irSr = 48000; bool loadIr(const juce::File&, bool keepCopy);
    std::vector<Clip::Ptr> gens; int gen = -1; juce::String status; std::atomic<int> revision{ 0 };
    std::atomic<bool> preview{ false }; std::atomic<float> playhead{ -1 }, peak{ 0 };
    std::atomic<int> capture{ 0 };                    // 0 idle, 1 waiting for the bar, 2 recording, 3 stopping on the bar
    void toggleCapture();
    // recent output, for the live display
    std::atomic<float> shown[rp::NPARAM] = {}, modAt[rp::NMODS] = {}, macAt[rp::NMACRO] = {}; std::atomic<double> modFrom{ 0 }; std::atomic<float> level{ 0 }, bpmNow{ 120 }; std::atomic<double> beatNow{ 0 }; // where every setting is with macros and movers added
    juce::int64 folded = 0; juce::int64 bypassed = 0;                         // effects switched off but still in the chain
    static juce::File library(const juce::String& kind) { auto f = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
       #if JUCE_MAC
        f = f.getChildFile("Application Support");
       #endif
        f = f.getChildFile("Crate/Crate FX/" + kind); f.createDirectory(); return f; }
    static constexpr int scopeN = 8192; std::atomic<float> scope[scopeN] = {}; std::atomic<int> scopeAt{ 0 };

private:
    static BusesProperties buses();
    void timerCallback() override; void publish(); void finishCapture();
    rp::State patch; Clip::Ptr current; juce::SpinLock lock;   // shared with the audio thread
    rp::State live; Clip::Ptr playing; std::unique_ptr<rp::Engine> engine; bool wasPreview = false, wasSynced = false; // audio thread
    juce::AudioBuffer<float> capBuf; std::atomic<int> capLen{ 0 }; std::atomic<bool> capReady{ false }; std::atomic<double> capBpm{ 0 }; double sr = 48000;
    std::vector<Clip::Ptr> keep; juce::AudioFormatManager formats;
    std::unique_ptr<rir::Conv> conv, convOld; std::atomic<bool> convBusy{ false }; void convTick(); std::atomic<float> tail{ 2 };
    std::atomic<bool> busy{ false }; std::atomic<int> done{ 0 }; juce::ThreadPool pool{ juce::ThreadPoolOptions{}.withNumberOfThreads(1) };
    JUCE_DECLARE_WEAK_REFERENCEABLE(CrateBassProcessor) JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrateBassProcessor)
    std::unique_ptr<cor::Engine> xy; juce::String xyName; cor::Patch xyLive; double xyFree = 0;
};
