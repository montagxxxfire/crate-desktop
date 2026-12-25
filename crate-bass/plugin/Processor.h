#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "../engine/bass.h"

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
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; } void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*, int) override;

    // everything below runs on the message thread unless marked
    static constexpr double maxSeconds = 24;
    juce::RangedAudioParameter *macro[rp::NMACRO], *param[rp::NPARAM], *on[rp::NMOD], *monitor, *sync;
    rp::State snapshot() const;                       // maps, order and steps, plus live knob values
    void edit(std::function<void(rp::State&)>);       // change maps, order, steps or names
    void loadPatch(const juce::String& text); static juce::File crateFolder() { auto f = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Crate/Bass prints"); f.createDirectory(); return f; } juce::String patchText() const; void applyState(const rp::State&);
    void loadPreset(int, bool withSource); void loadSource(int); bool loadFile(const juce::File&); void addClip(Clip::Ptr, bool clearHistory);
    void selectGeneration(int); void clearClips() { gens.clear(); gen = -1; publish(); } void setBeats(float);
    void print(int passes, float drift, float repitch); bool printing() const { return busy; } int printDone() const { return done; }
    juce::File writeTempWav() const; bool writeWav(const juce::File&) const;
    static void set(juce::RangedAudioParameter* p, float v) { p->setValueNotifyingHost(v); }

    std::vector<Clip::Ptr> gens; int gen = -1; juce::String status; std::atomic<int> revision{ 0 };
    std::atomic<bool> preview{ false }; std::atomic<float> playhead{ -1 }, peak{ 0 };
    std::atomic<int> capture{ 0 };                    // 0 idle, 1 waiting for the bar, 2 recording, 3 stopping on the bar
    std::atomic<int> learn{ -1 }, uiNote{ -1 }; std::atomic<int> cc[128]; void toggleCapture();
    // recent output, for the live display
    static constexpr int scopeN = 8192; std::atomic<float> scope[scopeN] = {}; std::atomic<int> scopeAt{ 0 };

private:
    static BusesProperties buses();
    void timerCallback() override; void publish(); void finishCapture();
    rp::State patch; Clip::Ptr current; juce::SpinLock lock;   // shared with the audio thread
    rp::State live; Clip::Ptr playing; std::unique_ptr<rp::Engine> engine; bool wasPreview = false, wasSynced = false; int lastUi = -1; // audio thread
    juce::AudioBuffer<float> capBuf; std::atomic<int> capLen{ 0 }; std::atomic<bool> capReady{ false }; std::atomic<double> capBpm{ 0 }; double sr = 48000;
    std::atomic<float> ccVal[rp::NMACRO]; std::vector<Clip::Ptr> keep; juce::AudioFormatManager formats;
    std::atomic<bool> busy{ false }; std::atomic<int> done{ 0 }; juce::ThreadPool pool{ juce::ThreadPoolOptions{}.withNumberOfThreads(1) };
    JUCE_DECLARE_WEAK_REFERENCEABLE(CrateBassProcessor) JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrateBassProcessor)
};
