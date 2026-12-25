// PocketKit - the window.
#pragma once
#include "BreakView.h"
#include "DesignerView.h"
#include "LoopView.h"
#include "MapView.h"
#include "RowsView.h"
#include "SoundList.h"

namespace pkit
{
// a button you drag out of: into the DAW's timeline, a pad, or a folder
class DragButton : public juce::TextButton
{
public:
    DragButton (const juce::String& t, std::function<juce::File()> f) : juce::TextButton (t), make (std::move (f)) {}
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (going || e.getDistanceFromDragStart() < 6) return;
        going = true;
        const auto f = make();
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
    }
    void mouseUp (const juce::MouseEvent& e) override { going = false; juce::TextButton::mouseUp (e); }
private:
    std::function<juce::File()> make; bool going = false;
};

class Editor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::ChangeListener, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void showPage (int);              // 0 map, 1 kick designer, 2 snare designer, 3 break, 4 perc loop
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
    DesignerView kick, snare; BreakView breaks; LoopView loops;
    int page = 0;

    juce::ComboBox genreBox, styleBox, barsBox, fillBox, fillLenBox;
    juce::TextButton both { "New kit" }, beat { "New beat" }, sounds { "Sounds" }, gen { "Generate samples" }, kits { "Kits" }, undoB { "Undo" }, play { "Play" },
                     fillB { "Fill" }, noFill { "No fill" }, clear { "Clear" }, exportB { "Export" }, folders { "Folders" }, srcSynthB { "Synth" }, srcSampleB { "Sample" }, srcDesignB { "Designer" }, roll { "Roll" };
    DragButton dragM, dragA, dragR;
    juce::OwnedArray<Chip> pages, types, barChips;
    juce::ToggleButton swap { "Swap as I browse" }, hover { "Play on hover" }, sync { "Beat follows host" };
    juce::TextEditor search;
    juce::OwnedArray<Knob> padKnobs, busKnobs;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment; using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    juce::OwnedArray<SA> padAtt, busAtt;
    std::unique_ptr<BA> syncAtt;
    int attached = -1, stylesFor = -1;
    const void* lastSet = nullptr;
    juce::Rectangle<int> mainArea, padArea, tempoArea, statusArea, sideArea, headArea;
    juce::String message; juce::uint32 messageAt = 0;
    double shownBpm = 0;
    std::unique_ptr<juce::FileChooser> chooser;
};
} // namespace pkit
