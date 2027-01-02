// Crate Kick and Crate Snare - the window. Curves on top of the sound they make, the stack under them, knobs for whatever is picked.
#pragma once
#include "Look.h"
#include "Processor.h"

namespace drum
{
using pkit::Knob; using pkit::font;
inline juce::Colour partColour (int i) { static const juce::uint32 c[6] = { 0xffff5a4e, 0xff3ec7e0, 0xfff5c84b, 0xff7ddc6a, 0xffea6fcf, 0xffc9bfff }; return juce::Colour (c[juce::jlimit (0, 5, i)]); }
inline juce::String valueText (const juce::String& unit, double v)
{
    if (unit == "%") return juce::String (juce::roundToInt (v * 100)) + "%"; if (unit == "deg") return juce::String (juce::roundToInt (v * 360)) + " deg";
    if (unit == "Hz") return v >= 1000 ? juce::String (v / 1000, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
    if (unit == "ms") return juce::String (v, std::abs (v) < 20 ? 1 : 0) + " ms"; if (unit == "x") return juce::String (v, 2) + "x";
    if (unit == "pan") return std::abs (v) < 0.01 ? juce::String ("Middle") : juce::String (juce::roundToInt (std::abs (v) * 100)) + (v < 0 ? " L" : " R"); return juce::String (v, 1) + " " + unit;
}

class Editor;

// the curves, drawn over the waveform
class Plot : public juce::Component
{
public:
    explicit Plot (Editor& e) : ed (e) { setTitle ("Curves"); }
    void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
    int active = 0;
private:
    struct Line { Env* env; bool pitch; juce::Colour colour; float off; };
    std::vector<Line> lines() const; float span() const;
    float xOf (float ms) const { return 10.0f + (float) (getWidth() - 20) * std::sqrt (std::max (0.0f, ms) / span()); }
    float msOf (float x) const { const float u = std::max (0.0f, (x - 10.0f) / (float) (getWidth() - 20)); return u * u * span(); }
    float yOf (bool pitch, float v) const; float valueAt (bool pitch, float y) const;
    void hit (juce::Point<float>, int& line, int& point) const; int segmentAt (juce::Point<float>) const; void wave (juce::Graphics&, const juce::AudioBuffer<float>&, juce::Colour, bool fill);
    Editor& ed; int point = -1, segment = -1; bool dragging = false; float bend0 = 0, frozen = 0;
};

// one thing in the stack: the designer, a sample, or the finish
class Tile : public juce::Component
{
public:
    Tile (Editor& e, int i); void paint (juce::Graphics&) override; void resized() override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void refresh();
    bool over = false;
private:
    Editor& ed; const int idx; float lev0 = 0; bool moving = false; juce::TextButton mute { "M" }, solo { "S" }, prev { "<" }, next { ">" };
};

class Keys : public juce::Component
{
public:
    explicit Keys (Editor& e) : ed (e) { setTitle ("Keyboard"); } void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override { held = -1; repaint(); }
private:
    static constexpr int kLow = 24, kWhites = 21; juce::Rectangle<float> keyBox (int note) const; int noteAt (juce::Point<float>) const; Editor& ed; int held = -1;
};

class Editor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit Editor (Processor&); ~Editor() override;
    void paint (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override; void fileDragMove (const juce::StringArray&, int, int) override; void fileDragExit (const juce::StringArray&) override; void filesDropped (const juce::StringArray&, int, int) override;
    void select (int i); void changed (bool play); void refresh(); void say (const juce::String&); void layerMenu (int k, juce::Component*); void choose (int k); void loadFile (int tile, const juce::File&);
    Processor& proc; int sel = 0; std::shared_ptr<const Processor::Picture> pic;
    std::function<void()> rename;
private:
    void timerCallback() override; void build(); void presetMenu(); void clickMenu(); void save(); int tileAt (juce::Point<int>) const;
    pkit::KitLook look_;
   #ifndef CRATE_EMBEDDED
    juce::TooltipWindow tips { this, 600 };
   #endif
   
    Plot plot; Keys keys; juce::OwnedArray<Tile> tiles; juce::OwnedArray<Knob> knobs, feel, live; juce::OwnedArray<Chip> chips;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> att; std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> batt;
    juce::TextButton preset, pPrev { "<" }, pNext { ">" }, bSave { "Save" }, bNew { "New" }, bVary { "Vary" }, bUndo { "Undo" }, bRedo { "Redo" }, bWav { "Save WAV" }, click, drive, down { "-" }, up { "+" }, match { "Match sample" };
    juce::TextButton rClickB { "Click" }, rBodyB { "Body" }, rTailB { "Tail" }, rWholeB { "Whole" }, flip { "Flip" }, line { "Line up" }, tune { "Tune" }, copy { "Copy shape" }, follow { "Follows keys" }, clear { "Remove" }, load { "Load" };
    juce::TextButton follows { "Follow keys" }, gate { "Stop at note end" }, poly { "Overlap" }; pkit::DragButton drag; std::unique_ptr<juce::FileChooser> chooser; std::unique_ptr<juce::AlertWindow> ask;
    juce::Rectangle<int> noteBox, feelBox, playBox, knobBox; juce::String message; juce::uint32 messageAt = 0; int seen = -1, seenLoads = 0, built = -1, dropTile = -1; float meter = 0; int shownNote = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};
} // namespace drum
