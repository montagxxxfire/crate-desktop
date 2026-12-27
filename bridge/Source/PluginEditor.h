#pragma once
#include "PluginProcessor.h"
#include "Studio.h"

// The player along the bottom: what's playing, its waveform, and the handle you drag onto your DAW's timeline.
class DragStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit DragStrip (CrateBridgeProcessor& p) : proc (p) { setTooltip ("Drag this onto your timeline"); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (playBox.contains (e.getPosition()) && onPlay) onPlay(); }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; repaint(); }
    void mouseMove (const juce::MouseEvent& e) override { setMouseCursor (playBox.contains (e.getPosition()) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::DraggingHandCursor); if (! hover) { hover = true; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
    juce::String extra;   // e.g. "3 selected"
    int rightSpace = 0;   // the volume and buttons sit here
    std::function<void()> onPlay;
private:
    void peaks (const BridgeClip&);
    CrateBridgeProcessor& proc;
    juce::Rectangle<int> playBox { 14, 13, 40, 40 };
    std::vector<float> pk; const void* pkFor = nullptr;
    bool dragging = false, hover = false;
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

// Sources and instruments down the left side, like Crate's sidebar
class SideList : public juce::Component
{
public:
    struct Item { juce::String text, count; juce::Colour dot { 0 }; bool on = false, head = false, dim = false; int indent = 0; std::function<void()> go; };
    void set (std::vector<Item> v) { items = std::move (v); clamp(); repaint(); }
    void paint (juce::Graphics& g) override
    {
        int y = off;
        for (int i = 0; i < (int) items.size(); ++i)
        {
            const auto& it = items[(size_t) i]; const int h = heightOf (it); juce::Rectangle<int> r (0, y, getWidth() - 6, h); y += h;
            if (r.getBottom() < 0 || r.getY() > getHeight()) continue;
            if (it.head) { g.setColour (look::muted); g.setFont (look::font (10.5f, juce::Font::bold)); g.drawText (it.text, r.withTrimmedLeft (8).withTrimmedTop (8), juce::Justification::centredLeft, true); continue; }
            if (it.on || i == over) { g.setColour (it.on ? look::panel2 : look::panel); g.fillRoundedRectangle (r.reduced (0, 1).toFloat(), 7.0f); }
            auto t = r.reduced (9, 0); t.removeFromLeft (it.indent * 12);
            if (! it.dot.isTransparent()) { g.setColour (it.dot.withMultipliedAlpha (it.dim ? 0.45f : 1.0f)); g.fillRoundedRectangle ((float) t.getX(), (float) t.getCentreY() - 4.0f, 8.0f, 8.0f, 2.0f); t.removeFromLeft (17); }
            g.setColour (look::muted.withMultipliedAlpha (it.dim ? 0.5f : 1.0f)); g.setFont (look::font (11.5f)); g.drawText (it.count, t.removeFromRight (40), juce::Justification::centredRight, false);
            g.setColour ((it.on ? look::ink : look::ink.withAlpha (0.82f)).withMultipliedAlpha (it.dim ? 0.5f : 1.0f)); g.setFont (look::font (13.0f, it.on ? juce::Font::bold : juce::Font::plain)); g.drawText (it.text, t, juce::Justification::centredLeft, true);
        }
        const int tot = total(); if (tot > getHeight() && getHeight() > 0) { const float h = (float) getHeight(), b = h * h / (float) tot; g.setColour (look::line2); g.fillRoundedRectangle ((float) getWidth() - 4, (h - b) * (float) -off / (float) (tot - getHeight()), 3, b, 1.5f); }
    }
    void resized() override { clamp(); }
    void mouseMove (const juce::MouseEvent& e) override { const int i = at (e.y); if (i != over) { over = i; setMouseCursor (i >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { const int i = at (e.y); if (i >= 0 && items[(size_t) i].go) { auto f = items[(size_t) i].go; f(); } }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { off += juce::roundToInt (w.deltaY * 260); clamp(); repaint(); }
    const std::vector<Item>& all() const { return items; }
private:
    static int heightOf (const Item& i) { return i.head ? 30 : 27; }
    int total() const { int t = 6; for (auto& i : items) t += heightOf (i); return t; }
    void clamp() { off = juce::jlimit (juce::jmin (0, getHeight() - total()), 0, off); }
    int at (int y) const { int p = off; for (int i = 0; i < (int) items.size(); ++i) { const int h = heightOf (items[(size_t) i]); if (y >= p && y < p + h) return items[(size_t) i].head ? -1 : i; p += h; } return -1; }
    std::vector<Item> items; int off = 0, over = -1;
};

// the line between the browser and the tool: drag it to share the room, double-click for half and half
class Divider : public juce::Component
{
public:
    Divider() { setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); setRepaintsOnMouseActivity (true); }
    std::function<void (int)> moved; std::function<void()> reset;
    void paint (juce::Graphics& g) override { g.setColour (isMouseOverOrDragging() ? look::violet : look::line); g.fillRect (getWidth() / 2, 0, 1, getHeight()); g.fillRoundedRectangle ((float) getWidth() / 2 - 1.5f, (float) getHeight() / 2 - 18, 4, 36, 2); }
    void mouseDrag (const juce::MouseEvent& e) override { if (moved) moved (e.getEventRelativeTo (getParentComponent()).x); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (reset) reset(); }
};

// the tools, owned by the processor so they outlive the window
struct ToolSet
{
    explicit ToolSet (CrateBridgeProcessor& p)
        : pattern (p, [pp = &p] { return pp->uiSelected; }), chop (p, [pp = &p] { return pp->uiSelected; }), stack (p, [pp = &p] { return pp->uiSelected; }),
          chords (p, [pp = &p] { return pp->uiSelected; }), sketch (p, [pp = &p] { return pp->uiSelected; }), fx (p, [pp = &p] { return pp->uiSelected; }) {}
    studio::PatternTool pattern;
    studio::ChopTool chop;
    studio::StackTool stack;
    studio::ChordsTool chords;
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
    void rowMenu (int row);
    void useIn (int toolTab, const juce::var& s);
    void similarTo (const juce::var& s);
    void dig();
    float playFracNow() const { return proc.isSounding() ? proc.getPlayFrac() : -1.0f; }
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
    void showFilterControls();   // the whole filter area, open or folded away
    int filtersOn() const;
    void clearFilters();
    void rebuildSources();
    void step (int d);
    bool keyPressed (const juce::KeyPress&) override;
    void updateOffer();
    void syncWithCrate();

    CrateLook look;   // first, so it outlives every component that uses it
    CrateBridgeProcessor& proc;
    DragStrip strip;
    juce::Slider volume;
    Pill sync { "Sync" }, matchKey { "Follow key" };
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
    Chip fltBtn { "Hide filters" };
    juce::TextButton fltClear { "Clear" };
    bool showMore = true;
    juce::Rectangle<int> genreLbl, vibeLbl;
    // how the browser's filters are laid out: Slim, Columns, Menus, Original. Kept for every Bridge, like Crate's own View menu
    enum { Slim, Columns, Menus, Original };
    int layoutKind = Slim; ChipLane laneInst, laneSub, laneGenre, laneVibe; juce::TextButton layBtn { "Layout" }, menuBtn[3]; juce::Rectangle<int> colBox;
    static juce::File layoutFile(); void setLayout (int k); void menusUI();
    void rebuildFacetChips();
    void pickFacet (juce::ComboBox& box, const juce::String& v);
    struct FilterCtx { juce::StringArray words; juce::String genre, srcDir, vibe; int keySel = 1, bpmSel = 1, root = -1; bool major = false, hasKey = false; double hostBpm = 120.0; };
    // skip: 0 none, 1 instrument and type, 2 genre, 3 vibe (to count what each chip would show)
    bool passes (const juce::var& s, const FilterCtx& c, int skip) const;
    juce::StringArray srcPaths;   // the folder each srcBox item stands for (item id - 2)
    juce::TextButton prevBtn, nextBtn;
    Pill dawBtn { "DAW play" }, splitBtn { "Side by side" };
    // the window: browser on the left, the open tool beside it when there's room
    SideList side; Divider divider; bool shownBrowse = true, sideOn = false; juce::Rectangle<int> statusBox, trayBox, infoBox;
    bool split() const { return tab > 0 && proc.uiSplit && getWidth() >= 1000; }
    bool browserOn() const { return tab == 0 || split(); }
    void rebuildSide(); void applyVisible();
    juce::String lastStrip, lastStatus;
    juce::TextButton digBtn { "Surprise me" }, simBtn { "Similar" };
    Chip recentBtn { "Recent", look::cyan }; bool recentOnly = false;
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
    studio::SketchTool& sketch { ts.sketch };
    studio::FxTool& fxTool { ts.fx };
    juce::Array<juce::Component*> tools;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrateBridgeEditor)
};
