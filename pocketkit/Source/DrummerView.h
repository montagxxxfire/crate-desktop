// PocketKit - the acoustic drummer's page: who plays, on what, recorded how, and every stroke on a grid.
#pragma once
#include "Look.h"
#include "PluginProcessor.h"

namespace pkit
{
class DrummerView : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    std::function<void (const juce::String&)> say; std::function<void()> onEdit;
    explicit DrummerView (Processor& p) : proc (p)
    {
        for (juce::Component* c : std::initializer_list<juce::Component*> { &take, &family, &kit, &tape, &barsBox, &toPads, &edit, &midi, &save }) addAndMakeVisible (c);
        take.setTooltip ("Another performance in the same way of playing, on the same kit"); take.onClick = [this] { proc.mark(); proc.newTake(); };
        int i = 0; for (auto& f : families()) family.addItem (f.name, ++i); i = 0; for (auto& k : kitPresets()) kit.addItem (k.name, ++i); i = 0; for (auto& k : tapePresets()) tape.addItem (k.name, ++i);
        family.setTextWhenNothingSelected ("Way of playing"); kit.setTextWhenNothingSelected ("Kit"); tape.setTextWhenNothingSelected ("Recording");
        family.onChange = [this] { const int f = family.getSelectedId() - 1; if (f < 0) return; proc.mark(); proc.newTake (f); tell (families()[(size_t) f].name, families()[(size_t) f].about); };
        kit.onChange = [this] { const int k = kit.getSelectedId() - 1; if (k < 0 || ! ready()) return; proc.mark(); usePreset (proc.drummer, true, k); proc.drummerChanged(); tell (kitPresets()[(size_t) k].name, kitPresets()[(size_t) k].about); sync(); };
        tape.onChange = [this] { const int k = tape.getSelectedId() - 1; if (k < 0 || ! ready()) return; proc.mark(); usePreset (proc.drummer, false, k); proc.drummerChanged(); tell (tapePresets()[(size_t) k].name, tapePresets()[(size_t) k].about); sync(); };
        for (int b : { 1, 2, 4 }) barsBox.addItem (juce::String (b) + (b == 1 ? " bar" : " bars"), b); barsBox.onChange = [this] { const int b = barsBox.getSelectedId(); if (b < 1 || ! ready() || b == proc.drummer.bars) return; proc.mark(); proc.drummer.bars = b; proc.retake(); sync(); };
        toPads.setTooltip ("Play this kit from the pads: soft to hard, never the same hit twice"); toPads.onClick = [this] { proc.mark(); proc.kitToPads(); if (say) say ("The acoustic kit is on the pads. Program it below like any other"); };
        edit.setTooltip ("Cut this take up in the break editor"); edit.onClick = [this] { if (! proc.drummerOn()) { proc.mark(); proc.newTake(); } if (onEdit) onEdit(); };
        midi.setTooltip ("The drummer's part as MIDI, in the standard drum layout");
        save.setTooltip ("Save as a loop in Music/PocketKit/Breaks"); save.onClick = [this] { if (! proc.drummerOn()) return; const auto f = proc.saveBreak(); if (say) say (f.existsAsFile() ? "Saved " + f.getFileNameWithoutExtension() : "Couldn't save it"); };
        const char* tn[kNumTabs] = { "Player", "Kick", "Snare", "Cymbals", "Toms", "Mics and room", "Tape and sampler" }; for (int t = 0; t < kNumTabs; ++t) { auto* c = tabs.add (new Chip (tn[t], tabColour (t))); c->onClick = [this, t] { tab = t; resized(); sync(); }; addAndMakeVisible (c); }
        for (int b = 0; b < 4; ++b) { auto* c = bars.add (new Chip (juce::String (b + 1))); c->onClick = [this, b] { bar = b; sync(); }; addAndMakeVisible (c); }
        for (int k = 0; k < kNumDP; ++k)
        {
            const auto& q = drummerParams()[k]; auto* n = knobs.add (new Knob (q.name, tabColour (q.tab))); n->setRange (q.lo, q.hi); n->setDoubleClickReturnValue (true, q.def); if (*q.tip) n->setTooltip (q.tip); const juce::String u (q.unit);
            n->textFromValueFunction = [u] (double v) { return u == "%" ? juce::String (juce::roundToInt (v * 100)) + "%" : u == "sw" ? juce::String (juce::roundToInt (50 + v * 50)) + "%" : u == "in" ? juce::String (v, 1) + "\"" : u == "Hz" ? juce::String (juce::roundToInt (v)) + " Hz" : juce::String (v, u == "bpm" ? 0 : 1) + " " + u; };
            n->onDragStart = [this] { proc.mark(); }; n->onValueChange = [this, k, n] { if (! ready()) return; proc.drummer.p[k] = (float) n->getValue(); dirtyParts = dirtyParts || k <= dCrash; dirty = true; if (! isTimerRunning()) startTimer (k <= dCrash ? 160 : 90); }; n->onDragEnd = [this] { if (dirty) timerCallback(); }; addChildComponent (n);
        }
        sync();
    }
    void sync()
    {
        const auto& d = proc.drummer; const bool h = proc.haveDrummer; bar = juce::jlimit (0, std::max (0, d.bars - 1), bar);
        family.setSelectedId (h ? d.family + 1 : 0, juce::dontSendNotification); kit.setSelectedId (h ? d.kit + 1 : 0, juce::dontSendNotification); tape.setSelectedId (h ? d.tape + 1 : 0, juce::dontSendNotification); barsBox.setSelectedId (d.bars, juce::dontSendNotification);
        for (auto* c : std::initializer_list<juce::Component*> { &kit, &tape, &barsBox, &midi, &save }) c->setEnabled (h);
        for (int i = 0; i < 4; ++i) { bars[i]->setVisible (h && d.bars > 1 && i < d.bars); bars[i]->setToggleState (i == bar, juce::dontSendNotification); } for (int i = 0; i < tabs.size(); ++i) tabs[i]->setToggleState (i == tab, juce::dontSendNotification);
        for (int i = 0; i < knobs.size(); ++i) { knobs[i]->setVisible (drummerParams()[i].tab == tab); knobs[i]->setEnabled (h); if (! knobs[i]->isMouseButtonDown()) knobs[i]->setValue (d.p[i], juce::dontSendNotification); } repaint();
    }
    void tick() { const int s = proc.engine.playStep; const bool b = proc.drummerBusy(); if (s != step || b != wasBusy) { step = s; wasBusy = b; repaint(); } }
    void resized() override
    {
        auto r = getLocalBounds(); auto top = r.removeFromTop (30); auto put = [] (juce::Rectangle<int>& a, juce::Component& c, int w) { c.setBounds (a.removeFromLeft (w).reduced (0, 1)); a.removeFromLeft (6); };
        save.setBounds (top.removeFromRight (52).reduced (0, 1)); top.removeFromRight (6); edit.setBounds (top.removeFromRight (74).reduced (0, 1)); top.removeFromRight (6); toPads.setBounds (top.removeFromRight (88).reduced (0, 1)); top.removeFromRight (6);
        midi.setBounds (top.removeFromRight (78).reduced (0, 1)); top.removeFromRight (6);
        put (top, take, 82); put (top, family, 158); put (top, kit, 118); put (top, tape, 130); put (top, barsBox, 78); for (auto* c : bars) put (top, *c, 34);
        r.removeFromTop (6); auto kr = r.removeFromBottom (56); int n = 0; for (int i = 0; i < kNumDP; ++i) n += drummerParams()[i].tab == tab; const float w = std::min (112.0f, (float) kr.getWidth() / (float) std::max (1, n)); int k = 0; for (int i = 0; i < kNumDP; ++i) if (drummerParams()[i].tab == tab) knobs[i]->setBounds (juce::Rectangle<float> ((float) kr.getX() + w * (float) k++, (float) kr.getY(), w, 56).toNearestInt());
        r.removeFromBottom (3); auto tr = r.removeFromBottom (25); for (auto* c : tabs) { c->setBounds (tr.removeFromLeft (c->idealWidth() + 4)); tr.removeFromLeft (5); } r.removeFromBottom (5); area = r;
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (look::deep); g.fillRoundedRectangle (area.toFloat(), 10);
        if (! proc.haveDrummer)
        {
            auto a = area.withSizeKeepingCentre (area.getWidth() - 40, 64); g.setColour (look::ink); g.setFont (font (15, true)); g.drawText ("Press New take", a.removeFromTop (26), juce::Justification::centred, false);
            g.setColour (look::muted); g.setFont (font (13)); g.drawFittedText ("A drummer plays a four-bar break on a modelled acoustic kit. You can change the player, the drums, the mics and the tape, and redraw every stroke.", a, juce::Justification::centredTop, 2); return;
        }
        const auto& d = proc.drummer; const bool live = proc.drummerOn();
        for (int l = 0; l < kNumLanes; ++l)
        {
            const auto rr = row (l); const auto col = laneColour (l); g.setColour (col.withAlpha (live ? 1.0f : 0.5f)); g.fillRoundedRectangle (rr.getX() + 2, rr.getY() + 3, 4, rr.getHeight() - 6, 2); g.setColour (look::ink); g.setFont (font (12, true)); g.drawText (laneName (l), rr.withTrimmedLeft (13).withWidth (kName - 14), juce::Justification::centredLeft, true);
            for (int k = 0; k < 16; ++k)
            {
                const auto c = cell (l, k); const float v = d.v[l][bar * 16 + k]; g.setColour (k % 4 == 0 ? look::panel2 : look::panel); g.fillRoundedRectangle (c, 3);
                if (v > 0) { g.setColour (col.withAlpha (0.22f)); g.fillRoundedRectangle (c, 3); g.setColour (col.withAlpha ((live ? 0.45f : 0.25f) + 0.5f * v)); g.fillRoundedRectangle (c.withTop (c.getBottom() - std::max (3.0f, c.getHeight() * v)), 3); if (const int a = d.art[l][bar * 16 + k]) { g.setColour (look::ink); g.setFont (font (10.5f, true)); g.drawText (artName (a), c, juce::Justification::centred, false); } }
                if (live && step >= 0 && step % (d.bars * 16) == bar * 16 + k) { g.setColour (look::ink.withAlpha (0.16f)); g.fillRoundedRectangle (c, 3); }
            }
        }
        if (proc.drummerBusy()) { g.setColour (look::gold); g.setFont (font (11.5f, true)); g.drawText ("Playing it in...", getLocalBounds().withTop (area.getBottom() + 5).withHeight (25).withTrimmedRight (6), juce::Justification::centredRight, false); }
    }
    juce::String getTooltip() override { const auto m = getMouseXYRelative(); if (! area.contains (m)) return {}; return m.x < area.getX() + kName ? "Click to hear it" : "Click or drag to draw. Shift: ghost note. Right-drag: how hard. Alt-click: flam, drag, double, buzz, rimshot"; }
    void mouseDown (const juce::MouseEvent& e) override
    {
        mode = 0; if (! proc.haveDrummer || ! area.contains (e.getPosition())) return; lane = juce::jlimit (0, kNumLanes - 1, (int) ((e.position.y - row (0).getY()) / row (0).getHeight())); auto& d = proc.drummer;
        if (e.position.x < (float) area.getX() + kName) { hear (lane); return; }
        proc.mark(); at = stepAt (e.position.x); const int s = bar * 16 + at; auto& v = d.v[lane][s];
        if (e.mods.isAltDown()) { if (v <= 0) v = 0.8f; int a = d.art[lane][s]; do a = (a + 1) % kNumArts; while (! allowed (lane, a)); d.art[lane][s] = (juce::uint8) a; mode = 3; }
        else if (e.mods.isPopupMenu()) { mode = 2; if (v <= 0) v = 0.8f; from = v; } else { mode = 1; paintV = v > 0 ? 0.0f : e.mods.isShiftDown() ? 0.22f : at % 4 == 0 || lane >= lnSnare ? 0.92f : 0.7f; v = paintV; d.art[lane][s] = 0; } repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (mode == 1) { const int s = bar * 16 + stepAt (e.position.x); proc.drummer.v[lane][s] = paintV; proc.drummer.art[lane][s] = 0; } else if (mode == 2) proc.drummer.v[lane][bar * 16 + at] = juce::jlimit (0.06f, 1.0f, from - (float) e.getDistanceFromDragStartY() / 80.0f); repaint(); }
    void mouseUp (const juce::MouseEvent&) override { if (mode == 0) return; mode = 0; live(); proc.drummerChanged (true, false); }
private:
    static constexpr int kName = 92;
    static bool allowed (int l, int a) { return a == aPlain || l == lnSnare || (a == aRim && l == lnRide) || (a != aRim && (l == lnTomHi || l == lnTomLo || l == lnHat)) || (a == aDouble && l == lnKick); }
    static juce::Colour laneColour (int l) { static const juce::uint32 c[kNumLanes] = { 0xff62d3f5, 0xff7fc4ff, 0xff3ed6b5, 0xff7ddc6a, 0xff9ac07a, 0xff46a8ff, 0xff4a7cff, 0xff9b7bff, 0xffffa03a, 0xffff5a4e }; return juce::Colour (c[l]); }
    static juce::Colour tabColour (int t) { static const juce::uint32 c[kNumTabs] = { 0xffc9bcff, 0xffff5a4e, 0xffffa03a, 0xff7ddc6a, 0xff46a8ff, 0xff3ed6b5, 0xfff5c842 }; return juce::Colour (c[t]); }
    bool ready() { return proc.haveDrummer; }
    void live() { if (! proc.drummerOn()) { proc.brk = {}; proc.brk.builtin = -2; proc.brk.beats = proc.drummer.bars * 4; proc.set ("break_on", 1); } }
    void tell (const juce::String& n, const juce::String& about) { if (say) say (n + ": " + about); }
    void hear (int l) { const auto& d = proc.drummer; HitCache c; SampleData::Ptr s = new SampleData(); s->rate = kMakeRate; s->audio = padHit (d, c, pieceFor (l, 0), 0.85f, juce::Random::getSystemRandom().nextInt (5)); proc.engine.playPreview (s); }
    void timerCallback() override { stopTimer(); if (! dirty) return; dirty = false; if (dirtyParts) { dirtyParts = false; live(); proc.retake(); } else proc.drummerChanged(); repaint(); }
    juce::Rectangle<float> row (int l) const { const float h = ((float) area.getHeight() - 8) / (float) kNumLanes; return { (float) area.getX() + 5, (float) area.getY() + 4 + h * (float) l, (float) area.getWidth() - 10, h }; }
    juce::Rectangle<float> cell (int l, int k) const { const auto r = row (l); const float x = r.getX() + kName, w = (r.getRight() - x) / 16; return juce::Rectangle<float> (x + w * (float) k, r.getY(), w, r.getHeight()).reduced (1.5f, 1); }
    int stepAt (float x) const { const auto r = row (0); const float a = r.getX() + kName; return juce::jlimit (0, 15, (int) ((x - a) * 16 / std::max (1.0f, r.getRight() - a))); }
    Processor& proc; int tab = 0, bar = 0, lane = 0, at = 0, mode = 0, step = -1; float from = 0, paintV = 1; bool dirty = false, dirtyParts = false, wasBusy = false; juce::Rectangle<int> area;
    juce::TextButton take { "New take" }, toPads { "Kit to pads" }, edit { "Chop it" }, save { "Save" }; DragButton midi { "Drag MIDI", [this] { return proc.haveDrummer ? proc.drummerMidi() : juce::File(); } }; juce::ComboBox family, kit, tape, barsBox; juce::OwnedArray<Chip> tabs, bars; juce::OwnedArray<Knob> knobs;
};
} // namespace pkit
