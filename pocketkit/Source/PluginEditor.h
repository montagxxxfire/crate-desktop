// PocketKit - the window.
#pragma once
#include "BreakView.h"
#include "DesignerView.h"
#include "DrummerView.h"

namespace pkit
{
// Crate Kick or Crate Snare, over the lower part of the window
class StudioView : public juce::Component
{
public:
    std::function<void()> onClose; std::function<void (const juce::String&)> say; int which = -1;
    explicit StudioView (Processor& p) : proc (p)
    {
        for (auto* b : { &back, &use, &save }) addAndMakeVisible (b); back.onClick = [this] { if (onClose) onClose(); };
        use.setTooltip ("Switch the pad between this sound and what it played before"); use.onClick = [this] { const int v = Processor::designPad (which); proc.mark(); if (proc.pads[v].source == srcDesign) proc.setSource (v, proc.pads[v].path.isNotEmpty() ? srcSample : srcSynth); else proc.useDesign (which); sync(); };
        save.setTooltip ("Save as a WAV in Music/PocketKit/Designed. It joins the sound map, so any pad can use it"); save.onClick = [this] { const auto f = proc.saveDesign (which); if (say) say (f.existsAsFile() ? "Saved " + f.getFileNameWithoutExtension() + ". It's joining the map now" : "Couldn't save the sound"); };
    }
    void open (int w) { shut(); which = w; auto& s = proc.openStudio (w); inside = &s.window(); addAndMakeVisible (inside); setVisible (true); toFront (false); resized(); sync(); }
    void shut() { if (inside != nullptr) { removeChildComponent (inside); inside = nullptr; } if (which >= 0 && proc.studio[which] != nullptr) proc.studio[which]->closeWindow(); which = -1; setVisible (false); }
    void sync() { if (which < 0) return; const bool on = proc.pads[Processor::designPad (which)].source == srcDesign; use.setToggleState (on, juce::dontSendNotification); use.setButtonText (on ? (which ? "On the Snare pad" : "On the Kick pad") : (which ? "Use on Snare pad" : "Use on Kick pad")); }
    ~StudioView() override { shut(); }
    void paint (juce::Graphics& g) override { g.fillAll (look::deep); g.setColour (look::muted); g.setFont (font (12)); g.drawText ("The same curves as the simple page. Everything here plays on the pad as you change it", 300, 0, getWidth() - 430, 36, juce::Justification::centredLeft, true); }
    void resized() override { auto r = getLocalBounds(); auto t = r.removeFromTop (36).reduced (14, 4); back.setBounds (t.removeFromLeft (110)); t.removeFromLeft (8); use.setBounds (t.removeFromLeft (140)); save.setBounds (t.removeFromRight (104)); if (inside != nullptr) inside->setBounds (r); }
private:
    Processor& proc; juce::Component* inside = nullptr; juce::TextButton back { "Back to the kit" }, use, save { "Save to map" };
};
} // namespace pkit
#include "FacesView.h"
#include "GrowPanel.h"
#include "JungleView.h"
#include "LoopView.h"
#include "MapView.h"
#include "RowsView.h"
#include "SoundList.h"

namespace pkit
{
class Editor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::ChangeListener, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void showPage (int);              // 0 map, 1 kick designer, 2 snare designer, 3 break, 4 perc loop, 5 acoustic drummer, 6 and up: the faces (pk::Face)
    void pick (const juce::String& path, bool put, bool fromList = false);
    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails&, juce::StringArray&, bool&) override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void syncPad(); void syncAll();
    void foldersMenu(); void kitsMenu(); void soundsMenu(); void exportMenu(); void fillStyles();
    void say (const juce::String&);
    void filterChanged();

    Processor& proc;
    juce::SharedResourcePointer<KitLook> lookAndFeel;
    juce::TooltipWindow tips { this, 700 };
    Filter filter;
    MapView map; SoundList list; RowsView rows;
    DesignerView kick, snare; BreakView breaks; LoopView loops; DrummerView drums; StudioView full; FacesView facesV; JungleView jungle;
    GrowPanel grow; int growing = 0; void openGrow (int v); static constexpr int kPages = 6 + pk::kNumFaces;
    int page = 0;

    juce::ComboBox genreBox, styleBox, barsBox, fillBox, fillLenBox;
    juce::TextButton both { "Find library samples" }, beat { "New beat" }, sounds { "Sounds" }, gen { "Grow" }, kits { "Kits" }, undoB { "Undo" }, play { "Play" },
                     fillB { "Fill" }, noFill { "No fill" }, clear { "Clear" }, exportB { "Export" }, folders { "Folders" }, srcSynthB { "Synth" }, srcSampleB { "Sample" }, srcDesignB { "Design" }, srcAcousticB { "Acoustic" }, roll { "Roll" };
    DragButton dragM, dragA, dragR;
    DragFilesButton dragL;
    juce::OwnedArray<Chip> pages, types, barChips, parts;
    juce::ToggleButton swap { "Swap as I browse" }, hover { "Play on hover" }, just { "Just this page" }, sync { "Beat follows host" };
    juce::TextEditor search;
    juce::OwnedArray<Knob> padKnobs, busKnobs;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment; using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    juce::OwnedArray<SA> padAtt, busAtt;
    std::unique_ptr<BA> syncAtt;
    int attached = -1, stylesFor = -1;
    const void* lastSet = nullptr;
    juce::Rectangle<int> mainArea, padArea, tempoArea, statusArea, sideArea, headArea, partArea;
    juce::String message; juce::uint32 messageAt = 0;
    double shownBpm = 0;
    std::unique_ptr<juce::FileChooser> chooser;
};
} // namespace pkit
