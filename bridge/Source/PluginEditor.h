#pragma once
#include "PluginProcessor.h"
#include "Studio.h"

// The current sound: drag it onto your DAW's timeline.
class DragStrip : public juce::Component
{
public:
    explicit DragStrip (CrateBridgeProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
    juce::String extra;   // e.g. "3 selected"
private:
    CrateBridgeProcessor& proc;
    bool dragging = false;
};

class CrateBridgeEditor;

// One sound in the browser: press to hear it, drag it (or every selected sound) into the DAW.
class SoundRow : public juce::Component
{
public:
    explicit SoundRow (CrateBridgeEditor& e) : owner (e) {}
    void set (int index, bool isSelected) { row = index; selected = isSelected; repaint(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragged = false; }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
private:
    CrateBridgeEditor& owner;
    int row = -1;
    bool selected = false, dragged = false, hover = false;
};

// the tools, owned by the processor so they outlive the window
struct ToolSet
{
    explicit ToolSet (CrateBridgeProcessor& p)
        : pattern (p, [pp = &p] { return pp->uiSelected; }), chop (p, [pp = &p] { return pp->uiSelected; }), stack (p, [pp = &p] { return pp->uiSelected; }),
          chords (p, [pp = &p] { return pp->uiSelected; }), kit (p, [pp = &p] { return pp->uiSelected; }), sketch (p, [pp = &p] { return pp->uiSelected; }), fx (p, [pp = &p] { return pp->uiSelected; }) {}
    studio::PatternTool pattern;
    studio::ChopTool chop;
    studio::StackTool stack;
    studio::ChordsTool chords;
    studio::KitTool kit;
    studio::SketchTool sketch;
    studio::FxTool fx;
};
inline ToolSet& toolsOf (CrateBridgeProcessor& p)
{
    if (p.toolSet == nullptr) p.toolSet = std::make_shared<ToolSet> (p);
    return *static_cast<ToolSet*> (p.toolSet.get());
}

class CrateBridgeEditor : public juce::AudioProcessorEditor, private juce::Timer, private juce::ListBoxModel, public juce::FileDragAndDropTarget
{
public:
    // drop a clip from your DAW: Crate finds sounds that go with it
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;
    void fileDragMove (const juce::StringArray&, int, int) override { if (! dropHover) { dropHover = true; repaint(); } }
    void fileDragExit (const juce::StringArray&) override { dropHover = false; repaint(); }
    explicit CrateBridgeEditor (CrateBridgeProcessor&);
    void paintOverChildren (juce::Graphics&) override;
    ~CrateBridgeEditor() override { stopTimer(); for (auto* t : tools) removeChildComponent (t); setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void resized() override;

    // used by SoundRow
    const juce::var* soundAt (int row) const;
    int libIndexAt (int row) const { return row >= 0 && row < filtered.size() ? filtered[row] : -1; }
    void rowPressed (int row, const juce::ModifierKeys& mods);
    juce::StringArray dragFiles (int row);
    bool isPicked (int row) const { return picked.contains (libIndexAt (row)); }
    juce::String keyFor (const juce::var& s) const;
    int playingRow = -1;
    juce::var& selectedSound;   // the processor's, so the tools see it after the window closes

private:
    void timerCallback() override;
    int getNumRows() override { return filtered.size(); }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override {}
    juce::Component* refreshComponentForRow (int row, bool selected, juce::Component* existing) override;
    void play (int row);
    double semisFor (const juce::var& s) const;
    void refilter();
    void rebuildOptions();
    void rebuildSubChips();
    void showTab (int t);
    void rebuildSources();
    void step (int d);
    bool keyPressed (const juce::KeyPress&) override;
    void updateOffer();
    void syncWithCrate();

    CrateLook look;   // first, so it outlives every component that uses it
    CrateBridgeProcessor& proc;
    DragStrip strip;
    juce::Slider volume;
    juce::ToggleButton sync { "Sync loops to the DAW" }, matchKey { "Match the session key" };
    juce::TextButton stop { "Stop" }, tmBtn { "Loops 1x" };
    bool dropHover = false;
    int seenMatch = 0, shownTm = -1;
    juce::HashMap<juce::String, int> matchRank;
    void updateTimeBtn();
    juce::Label volLabel;
    // "Your session is in A minor. Match it?"
    juce::Label offerText;
    juce::TextButton offerYes { "Match" }, offerNo { "Not now" };
    juce::Rectangle<int> offerArea;
    bool offerShown = false;
    juce::TextEditor search;
    juce::OwnedArray<Chip> instChips, subChips, kindChips;
    Chip favBtn { "Favourites", juce::Colour (0xfff5c84b) };
    juce::ComboBox genreBox, vibeBox, keyBox, bpmBox, sortBox, keyPick, srcBox;
    // genre and vibe as chips with counts, like Crate (the boxes above still hold the choice)
    juce::OwnedArray<Chip> genreChips, vibeChips;
    Chip moreBtn { "Genre & vibe" };
    bool showMore = true;
    juce::Rectangle<int> genreLbl, vibeLbl;
    void rebuildFacetChips();
    void pickFacet (juce::ComboBox& box, const juce::String& v);
    struct FilterCtx { juce::StringArray words; juce::String genre, srcDir, vibe; int keySel = 1, bpmSel = 1, root = -1; bool major = false, hasKey = false; double hostBpm = 120.0; };
    // skip: 0 none, 1 instrument and type, 2 genre, 3 vibe (to count what each chip would show)
    bool passes (const juce::var& s, const FilterCtx& c, int skip) const;
    juce::StringArray srcPaths;   // the folder each srcBox item stands for (item id - 2)
    juce::TextButton prevBtn, nextBtn;
    juce::ToggleButton dawBtn { "Tools follow DAW play" };
    juce::ListBox list { "Sounds", this };
    juce::Array<int> filtered, picked;
    int anchor = -1;
    juce::String inst { "All" }, sub { "All" }, lastSyncFile, lastKeySeen;
    int kind = 0;           // 0 all, 1 loops, 2 one-shots
    bool favOnly = false;
    int seenLibVersion = -1;
    int tab = 0;
    juce::Rectangle<int> filterLabel;
    juce::OwnedArray<juce::TextButton> tabs;
    ToolSet& ts { toolsOf (proc) };
    studio::PatternTool& pattern { ts.pattern };
    studio::ChopTool& chop { ts.chop };
    studio::StackTool& stack { ts.stack };
    studio::ChordsTool& chords { ts.chords };
    studio::KitTool& kit { ts.kit };
    studio::SketchTool& sketch { ts.sketch };
    studio::FxTool& fxTool { ts.fx };
    juce::Array<juce::Component*> tools;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrateBridgeEditor)
};
