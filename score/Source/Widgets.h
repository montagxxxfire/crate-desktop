// Crate Score and Crate Instrument - the look, buttons and sliders
#pragma once
#include <JuceHeader.h>
#include "CrateLook.h"

namespace cs
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::Font font (float size, bool bold = false) { return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain)); }

class ScoreLook : public CrateLook
{
public:
    ScoreLook(); ~ScoreLook() override { juce::LookAndFeel::setDefaultLookAndFeel (nullptr); } juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override; juce::Font titleFont (float h) const { return juce::Font (juce::FontOptions (title).withHeight (h)); } juce::Font getPopupMenuFont() override { return font (14.0f); }
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, const juce::Slider::SliderStyle, juce::Slider&) override;
    void fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor& e) override { if (dynamic_cast<juce::Label*> (e.getParentComponent()) != nullptr) return; g.setColour (look::panel2); g.fillRoundedRectangle (0, 0, (float) w, (float) h, 9); }
    void drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& e) override { if (dynamic_cast<juce::Label*> (e.getParentComponent()) != nullptr) return; g.setColour (e.hasKeyboardFocus (true) ? look::accent : look::line2); g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 9, 1); }
private:
    juce::Typeface::Ptr regular, semi, title;
};

// a row of choices, one of them on
class Seg : public juce::Component, public juce::SettableTooltipClient
{
public:
    void set (juce::StringArray n, int on) { names = std::move (n); sel = on; repaint(); } void select (int i, int w = -1) { if (i != sel || w != wait) { sel = i; wait = w; repaint(); } }
    int ideal() const { int w = 4; for (auto& s : names) w += juce::GlyphArrangement::getStringWidthInt (font (13, true), s) + 24; return w; }
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent& e) override { const int i = at (e.x); if (i != over) { over = i; repaint(); } } void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    std::function<void (int)> pick; juce::StringArray names; int sel = 0, wait = -1;
private:
    int at (int x) const; juce::Rectangle<int> cell (int) const; int over = -1;
};
class Btn : public juce::TextButton { public: Btn (const juce::String& t = {}, const juce::String& tip = {}, bool main = false) : juce::TextButton (t) { if (tip.isNotEmpty()) setTooltip (tip); if (main) setColour (juce::TextButton::buttonColourId, look::accent); setWantsKeyboardFocus (false); } int ideal() const { return juce::GlyphArrangement::getStringWidthInt (font (13, true), getButtonText()) + 26; } };
class Bar : public juce::Slider { public: Bar (double lo, double hi, double step) : juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox) { setRange (lo, hi, step); setScrollWheelEnabled (false); setWantsKeyboardFocus (false); } };
// drum pads, for the kit
struct PadDef { int note; const char* name; };
inline const PadDef& padOf (int i) { static const PadDef P[] = { { 36, "Kick" }, { 38, "Snare" }, { 39, "Clap" }, { 37, "Rim" }, { 45, "Tom" }, { 42, "Closed hat" }, { 46, "Open hat" }, { 70, "Shaker" }, { 56, "Cowbell" }, { 49, "Crash" } }; return P[juce::jlimit (0, 9, i)]; }
// drag it into the DAW, or click it to save the files
class DragOutBtn : public Btn { public: using Btn::Btn; std::function<juce::StringArray()> make; std::function<void (juce::StringArray)> saved; void mouseDrag (const juce::MouseEvent& e) override { if (going || e.getDistanceFromDragStart() < 6) return; going = true; juce::MouseCursor::showWaitCursor(); const auto f = make(); juce::MouseCursor::hideWaitCursor(); if (! f.isEmpty()) juce::DragAndDropContainer::performExternalDragDropOfFiles (f, false, this); } void mouseUp (const juce::MouseEvent& e) override { const bool was = going; going = false; juce::TextButton::mouseUp (e); if (! was && getLocalBounds().contains (e.getPosition())) { juce::MouseCursor::showWaitCursor(); const auto f = make(); juce::MouseCursor::hideWaitCursor(); if (saved) saved (f); } } private: bool going = false; };
} // namespace cs
