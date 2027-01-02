// Crate Drop - the window
#pragma once
#include "Look.h"
#include "Processor.h"

namespace drp
{
using juce::Graphics; using juce::MouseEvent; using juce::Rectangle; using juce::Colour; namespace Colours = juce::Colours; using pkit::font; using pkit::Knob;
class Page;

// drag it into a DAW, or click it to save the same thing and show where it went
class DragOut : public juce::TextButton
{
public:
    DragOut (const String& t, const String& tip, std::function<StringArray()> f) : juce::TextButton (t, tip), make (std::move (f)) { onClick = [this] { if (going) return; busy ([this] { const auto x = make(); if (! x.isEmpty()) juce::File (x[0]).revealToUser(); }); }; }
    void mouseDrag (const MouseEvent& e) override { if (going || e.getDistanceFromDragStart() < 6) return; going = true; StringArray f; busy ([&] { f = make(); }); if (! f.isEmpty()) juce::DragAndDropContainer::performExternalDragDropOfFiles (f, false, this); }
    void mouseUp (const MouseEvent& e) override { juce::TextButton::mouseUp (e); going = false; }
private:
    template <class F> void busy (F f) { juce::MouseCursor::showWaitCursor(); f(); juce::MouseCursor::hideWaitCursor(); } std::function<StringArray()> make; bool going = false;
};

class Map : public juce::Component, public juce::SettableTooltipClient { public: explicit Map (Page& p) : pg (p) { setTitle ("Who plays when"); } void paint (Graphics&) override; void mouseDown (const MouseEvent&) override; void mouseDoubleClick (const MouseEvent&) override; void mouseDrag (const MouseEvent&) override; void mouseUp (const MouseEvent&) override; Rectangle<float> cell (int i) const; private: Page& pg; int from = -1, to = -1; };

class Notes : public juce::Component
{
public:
    explicit Notes (Page& p) : pg (p) { setTitle ("Notes of this phrase"); setWantsKeyboardFocus (true); } void paint (Graphics&) override; void mouseDown (const MouseEvent&) override; void mouseDrag (const MouseEvent&) override; void mouseUp (const MouseEvent&) override; void mouseDoubleClick (const MouseEvent&) override; void mouseMove (const MouseEvent&) override; bool keyPressed (const juce::KeyPress&) override;
    bool all = false; double grid = 1; int pick = -1;
private:
    std::vector<int> rows() const; int hit (juce::Point<float>, bool& edge) const; double stepAt (float x) const; int rowAt (float y) const; Page& pg; Line N; int mode = 0; Note was; float x0 = 0; bool moved = false; double lastLen = 2;
};
// a rhythm you can see before you choose it
class Rhythm : public juce::Button { public: explicit Rhythm (Page& p) : juce::Button ("Rhythm"), pg (p) { setWantsKeyboardFocus (false); } void paintButton (Graphics&, bool over, bool down) override; String steps; private: Page& pg; };
// one lane in the mixer
class Strip : public juce::Component
{
public:
    Strip (Page&, int v); void paint (Graphics&) override; void resized() override; void refresh(); float meter = 0, shownPeak = 0; const int v;
private:
    Page& pg; juce::Slider fader; juce::TextButton mute { "M" }, solo { "S" }; std::unique_ptr<Knob> pan;
};
class CurveBox : public juce::Component { public: explicit CurveBox (Page& p) : pg (p) { setTitle ("Draw a curve across this phrase"); } void paint (Graphics&) override; void mouseDown (const MouseEvent&) override; void mouseDrag (const MouseEvent&) override; void mouseUp (const MouseEvent&) override; int param = 0; private: void put (const MouseEvent&); Page& pg; std::vector<float> draw; int lastK = -1; float lastV = 0; };
class Grid : public juce::Component { public: explicit Grid (Page& p) : pg (p) { setTitle ("Drum pattern, one bar"); } void paint (Graphics&) override; void mouseDown (const MouseEvent&) override; void mouseDrag (const MouseEvent&) override; void mouseUp (const MouseEvent&) override; int rowAt (juce::Point<int>) const; int over = -1; private: Rectangle<float> box (int r, int c) const; Page& pg; int mode = -1, lev = -1; float l0 = 0; };

class Card : public juce::Component
{
public:
    Card (Page&, int v); void paint (Graphics&) override; void resized() override; void refresh(); void mouseDown (const MouseEvent&) override; bool over = false; float meter = 0; const int v;
private:
    void soundMenu(); void shape(); void tone(); Page& pg; juce::TextButton lock { "Lock" }, name, prev { "<" }, next { ">" }, hear { "Hear" }, edit { "Shape" }, toneB { "Tone" }, rhythm { "New rhythm" }, oct; std::unique_ptr<DragOut> drag; juce::OwnedArray<Knob> knobs; StringArray shown;
};

class Page : public juce::Component, public juce::FileDragAndDropTarget, private juce::ChangeListener, private juce::Timer
{
public:
    static constexpr int W = 1140, H = 826; explicit Page (Processor&); ~Page() override; void paint (Graphics&) override; void resized() override; void refresh(); bool keyPressed (const juce::KeyPress&) override; bool keyStateChanged (bool) override; void say (const String&);
    bool isInterestedInFileDrag (const StringArray&) override; void fileDragMove (const StringArray&, int, int) override; void fileDragExit (const StringArray&) override; void filesDropped (const StringArray&, int, int) override;
    void edit (std::function<void (Drop&)> f) { proc.mark(); f (proc.d); proc.push(); } void select (int i) { sel = i; notes.pick = -1; refresh(); } int phrase() const { return juce::jlimit (0, proc.d.cells() - 1, sel); } void keep (Line N); StringArray files (const std::function<juce::File()>&); void hearSoon(); void hitMenu (int row); void crateMenu (juce::PopupMenu&, const String& instrument, std::function<void (juce::File)>); void chooseFile (std::function<void (juce::File)>);
    Processor& proc; int sel = 0, tab = 0; bool one = false, drumsFx = false, logic = false;
private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); } void timerCallback() override; void styleMenu(); void transform (const String&); void buildMoves(); void tabsLayout();
    juce::TextButton play { "Play" }, styleB, fresh { "New drop" }, vary { "Vary" }, second { "Second drop" }, undo { "Undo" }, redo { "Redo" }, follow { "Play with the DAW" }; juce::ComboBox key, mode, len, unit, form, from, gridBox, param, kit; struct Tempo : juce::Slider { void paint (Graphics& g) override { auto r = getLocalBounds().toFloat().reduced (0.5f); g.setColour (isMouseOverOrDragging() ? look::panel2 : look::panel); g.fillRoundedRectangle (r, 9); g.setColour (look::line2); g.drawRoundedRectangle (r, 9, 1); } } bpm; juce::OwnedArray<Knob> dials; juce::TextButton snare { "Clear the snare" }, drumsB { "Drums" }, loop { "Loop this phrase" };
    Map map; juce::OwnedArray<Chip> who; juce::TextButton tabs[4], blank { "Blank" }, answer { "Answer it" }, rec { "Record" }, evenOut { "Level everything" }, relisten { "Listen again" }; juce::OwnedArray<Rhythm> rhythms; juce::OwnedArray<juce::TextButton> tunes; juce::OwnedArray<Strip> strips; juce::OwnedArray<Knob> mixKnobs; int keyHeld[10] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, keyOct = 0; juce::TextButton every, just { "Just this one" }, allNotes { "Every note" }, crates { "Use Crate's notes" }; juce::OwnedArray<juce::TextButton> tools; Notes notes; CurveBox curve; Grid grid; juce::TextButton bass { "Bass" }, drumsW { "Drums" }, ideas { "New ideas" }, unDraw { "Clear curve" }; juce::OwnedArray<Chip> moveChips; juce::OwnedArray<juce::Component> rows; juce::TextButton newHits { "New sounds" }, newBeat { "New beat" }, crateBeat { "Use Crate's drums" }; std::unique_ptr<Knob> swing;
    juce::OwnedArray<Card> cards; juce::TextButton ableton { "Ableton" }, logicB { "Logic" }; juce::OwnedArray<DragOut> outs; juce::TextButton toLogic { "Put the sounds in Logic" }; std::unique_ptr<juce::FileChooser> chooser; std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> att; std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> satt; String message; juce::uint32 messageAt = 0; int rowSig = -1, hearIn = -1; double shownBeat = -2; var library; juce::int64 libraryAt = 0; juce::TooltipWindow tips { this, 600 }; bool filling = false;
};

class Editor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer
{
public:
    explicit Editor (Processor& p) : juce::AudioProcessorEditor (p), page (p) { setLookAndFeel (&look_); addAndMakeVisible (page); page.setSize (Page::W, Page::H); setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) Page::W / Page::H); setResizeLimits (Page::W * 6 / 10, Page::H * 6 / 10, Page::W * 2, Page::H * 2); setSize (Page::W, Page::H); setWantsKeyboardFocus (true); }
    ~Editor() override { setLookAndFeel (nullptr); } void resized() override { page.setTransform (juce::AffineTransform::scale ((float) getWidth() / Page::W)); } void paint (Graphics& g) override { g.fillAll (look::bg); } bool keyPressed (const juce::KeyPress& k) override { return page.keyPressed (k); }
private:
    pkit::KitLook look_; public: Page page;
};
} // namespace drp
