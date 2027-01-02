#pragma once
#include "PluginProcessor.h"
#include "Widgets.h"

namespace cs
{
// chords in a row: click one to change its length, or its cross to take it out
class Strip : public juce::Component, public juce::SettableTooltipClient { public: struct It { juce::String a, b; }; std::vector<It> items; int now = -1; std::function<void (int)> length, remove; void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; int cellW() const { return items.empty() ? 80 : juce::jlimit (44, 84, getWidth() / (int) items.size()); } };

class Editor; class InstrumentPanel; class PartDesk;
struct View : public juce::Component { explicit View (Editor& e) : ed (e) {} virtual void refresh() = 0; virtual void tick() {} Editor& ed; };

class Editor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::ChangeListener, private juce::Timer
{
public:
    explicit Editor (Processor&); ~Editor() override; void paint (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override; bool keyStateChanged (bool) override;
    void instrument (int n, const juce::String& where, std::function<void (int)> apply);   // opens the instrument page on a sound
    void show (int v); perf::Ui* performUi(); PartDesk& partDesk(); void say (const juce::String&); void changed (bool sound = true); Model& m() { return *proc.model; }
    // every change to the music goes through here, so saving a song at the same moment is safe
    template <typename F> void edit (F fn, bool sound = true) { { const juce::ScopedLock l (proc.modelLock); fn (*proc.model); } changed (sound); }
    Processor& proc; juce::SharedResourcePointer<ScoreLook> looks; ScoreLook& lookNFeel { *looks }; std::unique_ptr<View> views[4]; int view = -1; std::unique_ptr<InstrumentPanel> panel;
private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override; void timerCallback() override; void options(); void sync();
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment; using SA = juce::AudioProcessorValueTreeState::SliderAttachment; using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    Seg tabs; juce::ComboBox key, mode, room; Bar vol { 0, 1, 0.01 }; juce::Slider bpm; juce::ToggleButton follow { "Follow the DAW" }; Btn playBtn { u8 ("\xe2\x96\xb6 Play"), "Space bar", true }, opts { "Options" }, insBtn { "Instruments", "Presets and controls for every instrument" }; DragOutBtn dAudio { "Drag audio", "Drag it onto a track: what this page plays, as one audio file. Click to save it instead" }, dStems { "Drag stems", "One audio file for each part" }, dMidi { "Drag MIDI", "Every part on its own MIDI track. Put Crate Instrument on a track and it works out which part it is, or use your own instruments" }, dLive { "Drag to Live", "For Ableton Live: every part on its own track, with Crate Instrument already playing its sound. Drop it in the empty space beside your tracks. Click to save it as a Live Set" };
    std::unique_ptr<CA> aKey, aMode, aRoom; std::unique_ptr<SA> aVol, aBpm; std::unique_ptr<BA> aFollow; juce::TooltipWindow tips { this, 500 }; juce::String note; juce::uint32 noteAt = 0; int lastKey = -1; bool wasRun = false; double lastTempo = 0; int lastIns = 0;
};
} // namespace cs
