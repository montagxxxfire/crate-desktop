// PocketKit - the window.
#pragma once
#include "BreakView.h"
#include "DesignerView.h"
#include "DrummerView.h"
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
    DesignerView kick, snare; BreakView breaks; LoopView loops; DrummerView drums; FacesView facesV; JungleView jungle;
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
