// PocketKit - the break editor: any break, cut into slices, with every step's slice, level, pitch, pan, length,
// repeats and direction to draw.
#pragma once
#include "Look.h"
#include "PluginProcessor.h"

namespace pkit
{
class BreakView : public juce::Component, public juce::FileDragAndDropTarget, public juce::DragAndDropTarget
{
public:
    std::function<void (const juce::String&)> say;
    enum Lane { lSlice, lLevel, lPitch, lPan, lLen, lRep, lRev, lStretch, lSlide, kLanes };

    explicit BreakView (Processor& p) : proc (p)
    {
        for (juce::Component* c : std::initializer_list<juce::Component*> { &source, &make, &add, &cut, &half, &twice, &save, &toPads, &original, &chopB, &jungle, &more }) addAndMakeVisible (c);
        for (int i = 0; i < 4; ++i) source.addItem (juce::String (pk::breakName (i)) + " (played by the synth)", i + 1); source.addItem ("Acoustic drummer", 5); source.addItem ("Written by you", 6);
        source.onChange = [this] { const int i = source.getSelectedId(); if (i < 1 || i > 6) return; proc.mark(); if (i == 5) proc.newTake(); else if (i == 6) proc.setOwnBreak(); else proc.setBuiltinBreak (i - 1); };
        make.setTooltip ("A brand-new break, played and recorded to suit the genre and style"); make.onClick = [this] { proc.mark(); if (! proc.makeNewBreak() && say) say ("Couldn't save the new break"); };
        add.setTooltip ("Use a break of your own. You can also drop a file here"); add.onClick = [this] { browse(); };
        cut.addItem ("Cut at the hits", 1); cut.addItem ("8 slices", 8); cut.addItem ("16 slices", 16); cut.addItem ("32 slices", 32); cut.addItem ("64 slices", 64); cut.setTextWhenNothingSelected ("Slices");
        cut.onChange = [this] { const int i = cut.getSelectedId(); if (i < 1) return; proc.mark(); proc.sliceBreak (i == 1 ? 0 : i); cut.setSelectedId (0, juce::dontSendNotification); };
        half.onClick = [this] { length (0.5); }; twice.onClick = [this] { length (2); }; half.setTooltip ("The break is half as long as shown"); twice.setTooltip ("The break is twice as long as shown");
        save.setTooltip ("Save the chopped break as a loop in Music/PocketKit/Breaks"); save.onClick = [this] { const auto f = proc.saveBreak(); if (say) say (f.existsAsFile() ? "Saved " + f.getFileNameWithoutExtension() : "Couldn't save the break"); };
        toPads.setTooltip ("Put the break's best kick, snare, hats and so on onto the pads"); toPads.onClick = [this] { proc.mark(); const int n = proc.slicesToPads(); if (say) say (n > 0 ? "Put " + juce::String (n) + " sounds from the break on the pads" : "No clear single hits in this break"); };
        original.setTooltip ("Every slice back where it was recorded"); original.onClick = [this] { proc.mark(); proc.breakOriginal(); done(); };
        chopB.setTooltip ("Rearrange it: swaps, repeats, rolls, reverses. Press again to go further"); chopB.onClick = [this] { proc.mark(); proc.chop (0.6f); done(); };
        jungle.setTooltip ("Four bars cut the way jungle cuts them: late snares, rushes, slides, stretches. Press again for another"); jungle.onClick = [this] { proc.mark(); proc.jungleEdit(); done(); };
        more.onClick = [this] { moreMenu(); };
        const char* ln[kLanes] = { "Slice", "Level", "Pitch", "Pan", "Length", "Repeat", "Reverse", "Stretch", "Slide" }; const char* lt[kLanes] = { "Which slice plays", "", "In semitones", "", "How much of the slice sounds", "Rolls: up to eight in one step", "", "Drawn out in tiny repeats, like an old sampler's time-stretch", "Pitch glides up or down while it plays" };
        for (int i = 0; i < kLanes; ++i) { auto* c = lanes.add (new Chip (ln[i])); c->setTooltip (lt[i]); c->onClick = [this, i] { lane = i; sync(); }; addAndMakeVisible (c); }
        for (int i = 0; i < 4; ++i) { auto* c = bars.add (new Chip (juce::String (i + 1))); c->onClick = [this, i] { bar = i; sync(); }; addAndMakeVisible (c); }
        const char* kn[9] = { "Level", "Tune", "Slice length", "Groove", "Punch", "Low cut", "High cut", "Drive", "Crush" }; const char* id[9] = { "break_level", "break_tune", "break_len", "break_groove", "break_punch", "break_low", "break_high", "break_drive", "break_crush" };
        for (int i = 0; i < 9; ++i) { auto* k = knobs.add (new Knob (kn[i], i < 1 ? look::ink : i < 4 ? look::cyan : i < 5 ? look::gold : look::violet)); addAndMakeVisible (k); k->onDragStart = [this] { proc.mark(); }; att.add (new juce::AudioProcessorValueTreeState::SliderAttachment (proc.apvts, id[i], *k)); }
        auto* s = knobs.add (new Knob ("Hit sensing", look::lilac)); s->setRange (0, 1); s->setTooltip ("How soft a hit still gets its own slice"); s->textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100)) + "%"; }; s->onDragStart = [this] { proc.mark(); }; s->onDragEnd = [this, s] { proc.brk.sense = (float) s->getValue(); proc.sliceBreak (0); }; addAndMakeVisible (s);
        sync();
    }
    void sync()
    {
        bar = juce::jlimit (0, proc.engine.pattern.brkBars - 1, bar);
        source.setSelectedId (proc.drummerOn() ? 5 : proc.brk.builtin == 4 ? 6 : proc.brk.builtin >= 0 ? proc.brk.builtin + 1 : 0, juce::dontSendNotification); source.setTextWhenNothingSelected (proc.brk.missing ? "Missing: " + proc.brk.name : proc.brk.name);
        for (int i = 0; i < lanes.size(); ++i) lanes[i]->setToggleState (i == lane, juce::dontSendNotification);
        for (int i = 0; i < 4; ++i) { bars[i]->setVisible (proc.engine.pattern.brkBars > 1 && i < proc.engine.pattern.brkBars); bars[i]->setToggleState (i == bar, juce::dontSendNotification); }
        knobs.getLast()->setValue (proc.brk.sense, juce::dontSendNotification);
        if (auto a = proc.breakAudio(); a != shown) { shown = a; peaks.clear(); }
        repaint();
    }
    void tick() { const int s = proc.engine.playStep; if (s != step) { step = s; repaint(); } }
    void resized() override
    {
        auto r = getLocalBounds(); auto top = r.removeFromTop (30); auto put = [] (juce::Rectangle<int>& a, juce::Component& c, int w) { c.setBounds (a.removeFromLeft (w).reduced (0, 1)); a.removeFromLeft (6); };
        save.setBounds (top.removeFromRight (56).reduced (0, 1)); top.removeFromRight (6); toPads.setBounds (top.removeFromRight (108).reduced (0, 1)); top.removeFromRight (6);
        put (top, source, 206); put (top, make, 88); put (top, add, 74); put (top, cut, 128); put (top, half, 30); lenBox = top.removeFromLeft (58); top.removeFromLeft (6); put (top, twice, 30);
        r.removeFromTop (6); auto kr = r.removeFromBottom (56); const float w = (float) kr.getWidth() / (float) knobs.size(); for (int i = 0; i < knobs.size(); ++i) knobs[i]->setBounds (juce::Rectangle<float> ((float) kr.getX() + w * (float) i, (float) kr.getY(), w, 56).toNearestInt());
        r.removeFromBottom (4); wave = r.removeFromTop (r.getHeight() * 44 / 100); r.removeFromTop (5);
        auto bar_ = r.removeFromTop (25); for (auto* c : lanes) { c->setBounds (bar_.removeFromLeft (c->idealWidth() + 2)); bar_.removeFromLeft (4); }
        for (auto* b : { &more, &jungle, &chopB, &original }) { b->setBounds (bar_.removeFromRight (b == &jungle ? 84 : b == &original ? 64 : 50)); bar_.removeFromRight (5); }
        for (int i = 4; --i >= 0;) { bars[i]->setBounds (bar_.removeFromRight (34)); bar_.removeFromRight (3); }
        r.removeFromTop (5); grid = r;
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (look::ink); g.setFont (font (12.5f, true)); const double b = proc.brk.beats / 4; g.drawText (juce::String (b, b < 1 ? 1 : 0) + (b == 1 ? " bar" : " bars"), lenBox, juce::Justification::centred, false);
        const auto w = wave.toFloat(); g.setColour (drop ? look::panel2 : look::deep); g.fillRoundedRectangle (w, 10);
        if (shown == nullptr) return;
        if ((int) peaks.size() != wave.getWidth()) { peaks.clear(); const int n = shown->audio.getNumSamples(); for (int x = 0; x < wave.getWidth(); ++x) { const int a = (int) ((juce::int64) n * x / wave.getWidth()), z = (int) ((juce::int64) n * (x + 1) / wave.getWidth()); peaks.push_back (shown->audio.getMagnitude (a, std::max (1, std::min (z, n) - a))); } top = 0.01f; for (float p : peaks) top = std::max (top, p); }
        const auto& cuts = proc.brk.cuts; const int now = current();
        for (size_t i = 0; i < cuts.size(); ++i)
        {
            const float a = xOf (cuts[i]), z = i + 1 < cuts.size() ? xOf (cuts[i + 1]) : w.getRight(); const auto col = colour ((int) i);
            if ((int) i == now || (int) i == sel) { g.setColour (col.withAlpha ((int) i == now ? 0.3f : 0.16f)); g.fillRect (a, w.getY(), z - a, w.getHeight()); }
            g.setColour (col); for (int x = (int) a; x < (int) z && x - wave.getX() < (int) peaks.size(); ++x) { const float h = peaks[(size_t) std::max (0, x - wave.getX())] / top * w.getHeight() * 0.44f; g.drawVerticalLine (x, w.getCentreY() - h - 0.5f, w.getCentreY() + h + 0.5f); }
            g.setColour (look::ink.withAlpha ((int) i == hot ? 1.0f : 0.5f)); g.drawVerticalLine ((int) a, w.getY() + 2, w.getBottom() - 2); if (z - a > 15) { g.setFont (font (10.5f, true)); g.drawText (juce::String (i + 1), juce::Rectangle<float> (a + 3, w.getY() + 2, 24, 13), juce::Justification::centredLeft, false); }
        }
        // the steps
        for (int s = 0; s < 16; ++s)
        {
            const auto c = cell (s); auto& q = proc.engine.pattern.brk[bar][s]; const int sl = q.slice; g.setColour (s % 4 == 0 ? look::panel2 : look::panel); g.fillRoundedRectangle (c, 5);
            if (sl == kHold) { const int from = holder (s); if (from >= 0) { g.setColour (colour (from).withAlpha (0.3f)); g.fillRoundedRectangle (c.withTrimmedTop (c.getHeight() * 0.42f).withTrimmedBottom (c.getHeight() * 0.42f).expanded (2, 0), 2); } }
            else if (sl >= 0)
            {
                const auto col = colour (sl); float v = 0; juce::String t; bool mid = false;
                switch (lane) { case lStretch: v = (q.stretch - 1) / 7; t = q.stretch > 1.05f ? juce::String (q.stretch, 1) + "x" : juce::String(); break; case lSlide: v = (q.slide + 12) / 24; mid = true; t = std::abs (q.slide) < 0.5f ? juce::String() : (q.slide > 0 ? "+" : "") + juce::String (juce::roundToInt (q.slide.load())); break; case lSlice: v = ((float) sl + 1) / (float) std::max<size_t> (1, cuts.size()); t = juce::String (sl + 1); break; case lLevel: v = q.level / 1.5f; t = juce::String (juce::roundToInt (q.level * 100)); break; case lPitch: v = (q.pitch + 12) / 24; mid = true; t = (q.pitch > 0 ? "+" : "") + juce::String (juce::roundToInt (q.pitch.load())); break; case lPan: v = (q.pan + 1) / 2; mid = true; t = std::abs (q.pan) < 0.02f ? juce::String ("C") : (q.pan < 0 ? "L" : "R") + juce::String (juce::roundToInt (std::abs (q.pan) * 100)); break; case lLen: v = q.len; t = juce::String (juce::roundToInt (q.len * 100)); break; case lRep: v = (float) q.rep / 8.0f; t = "x" + juce::String (q.rep.load()); break; default: v = q.rev ? 1.0f : 0.12f; t = q.rev ? "Rev" : ""; }
                g.setColour (col.withAlpha (0.22f)); g.fillRoundedRectangle (c, 5); g.setColour (col.withAlpha (0.85f)); v = juce::jlimit (0.03f, 1.0f, v);
                if (mid) { const float y = c.getBottom() - v * c.getHeight(), m = c.getCentreY(); g.fillRect (c.getX(), std::min (y, m) - 1, c.getWidth(), std::abs (y - m) + 2); } else g.fillRoundedRectangle (c.withTop (c.getBottom() - v * c.getHeight()), 5);
                g.setColour (look::ink); g.setFont (font (11.5f, true)); g.drawText (t, c.withTrimmedTop (2).withHeight (15), juce::Justification::centred, false);
                if (lane != lRep && q.rep > 1) { g.setFont (font (10)); g.drawText ("x" + juce::String (q.rep.load()), c.withTop (c.getBottom() - 14), juce::Justification::centred, false); } else if (lane != lRev && q.rev) { g.setFont (font (10)); g.drawText ("rev", c.withTop (c.getBottom() - 14), juce::Justification::centred, false); }
            }
            if (step >= 0 && step % (proc.engine.pattern.brkBars * 16) == bar * 16 + s) { g.setColour (look::ink.withAlpha (0.25f)); g.fillRoundedRectangle (c, 5); }
        }
    }
    void mouseMove (const juce::MouseEvent& e) override { const int h = wave.contains (e.getPosition()) ? marker (e.position.x) : -1; if (h != hot) { hot = h; repaint (wave); } setMouseCursor (h > 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        drag = -1; drawing = false;
        if (wave.contains (e.getPosition()))
        {
            drag = marker (e.position.x); if (drag > 0) { proc.mark(); return; } drag = -1; sel = sliceAt (e.position.x); proc.playSlice (sel); repaint();
        }
        else if (grid.contains (e.getPosition())) { proc.mark(); if (e.mods.isPopupMenu()) { menu (stepAt (e.position.x)); return; } drawing = true; apply (e, true); }
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (drag > 0) { auto& c = proc.brk.cuts; const float lo = c[(size_t) drag - 1] + 0.002f, hi = (size_t) drag + 1 < c.size() ? c[(size_t) drag + 1] - 0.002f : 0.998f; c[(size_t) drag] = juce::jlimit (lo, std::max (lo, hi), fOf (e.position.x)); repaint(); }
        else if (drawing) apply (e, false);
    }
    void mouseUp (const juce::MouseEvent&) override { if (drag > 0) proc.breakChanged(); drag = -1; if (drawing) { drawing = false; proc.set ("break_on", 1); proc.changedKit(); } }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (! wave.contains (e.getPosition())) return; auto& c = proc.brk.cuts; const int m = marker (e.position.x); proc.mark(); auto& P = proc.engine.pattern;
        int at; bool gone = m > 0; if (gone) { at = m; c.erase (c.begin() + m); } else { if (c.size() >= 64) return; const float f = fOf (e.position.x); at = 0; while (at < (int) c.size() && c[(size_t) at] < f) ++at; c.insert (c.begin() + at, f); }
        // steps keep playing the slices they had
        for (auto& b : P.brk) for (auto& s : b) if (s.slice >= at) s.slice = gone ? std::max (0, s.slice - 1) : s.slice + 1;
        proc.breakChanged();
    }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() > 0 && Library::isAudio (juce::File (f[0])); }
    void fileDragEnter (const juce::StringArray&, int, int) override { drop = true; repaint(); } void fileDragExit (const juce::StringArray&) override { drop = false; repaint(); }
    void filesDropped (const juce::StringArray& f, int, int) override { drop = false; load (juce::File (f[0])); }
    bool isInterestedInDragSource (const SourceDetails& d) override { return d.description.toString().startsWith ("sound:"); } void itemDropped (const SourceDetails& d) override { load (juce::File (d.description.toString().substring (6))); }
private:
    static juce::Colour colour (int i) { return padColour ((i * 3) % 8).interpolatedWith (look::lilac, 0.25f); }
    void done() { proc.set ("break_on", 1); proc.changedKit(); }
    template <typename F> void each (F&& f) { const int n = proc.engine.pattern.brkBars * 16; for (int i = 0; i < n; ++i) { auto& s = proc.engine.pattern.brk[i / 16][i % 16]; if (s.slice >= 0) f (s, i); } done(); }
    void load (const juce::File& f) { proc.mark(); if (! proc.addBreak (f) && say) say ("Couldn't read that file"); }
    void length (double k) { const double b = proc.brk.beats * k; if (b < 1 || b > 64) return; proc.mark(); proc.brk.beats = b; proc.breakChanged(); proc.breakOriginal(); done(); }
    void browse() { chooser = std::make_unique<juce::FileChooser> ("Choose a drum break", juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3"); juce::Component::SafePointer<BreakView> sp (this); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp] (const juce::FileChooser& c) { if (sp != nullptr && c.getResult().existsAsFile()) sp->load (c.getResult()); }); }
    float xOf (float f) const { return (float) wave.getX() + f * (float) wave.getWidth(); }
    float fOf (float x) const { return juce::jlimit (0.002f, 0.998f, (x - (float) wave.getX()) / (float) std::max (1, wave.getWidth())); }
    int marker (float x) const { int b = -1; float d = 5; for (size_t i = 1; i < proc.brk.cuts.size(); ++i) if (std::abs (xOf (proc.brk.cuts[i]) - x) < d) { d = std::abs (xOf (proc.brk.cuts[i]) - x); b = (int) i; } return b; }
    int sliceAt (float x) const { const float f = fOf (x); int s = 0; for (size_t i = 0; i < proc.brk.cuts.size(); ++i) if (proc.brk.cuts[i] <= f) s = (int) i; return s; }
    juce::Rectangle<float> cell (int s) const { const float w = (float) grid.getWidth() / 16; return juce::Rectangle<float> ((float) grid.getX() + w * (float) s, (float) grid.getY(), w, (float) grid.getHeight()).reduced (1.5f, 0); }
    int stepAt (float x) const { return juce::jlimit (0, 15, (int) ((x - (float) grid.getX()) * 16 / (float) std::max (1, grid.getWidth()))); }
    int holder (int s) const { for (int i = bar * 16 + s; i >= 0; --i) { const int q = proc.engine.pattern.brk[i / 16][i % 16].slice; if (q == kRest) return -1; if (q >= 0) return q; } return -1; }
    int current() const { if (step < 0 || proc.get ("break_on") < 0.5f) return -1; for (int i = step % (proc.engine.pattern.brkBars * 16); i >= 0; --i) { const int q = proc.engine.pattern.brk[i / 16][i % 16].slice; if (q == kRest) return -1; if (q >= 0) return q; } return -1; }
    void apply (const juce::MouseEvent& e, bool first)
    {
        const int s = stepAt (e.position.x); auto& q = proc.engine.pattern.brk[bar][s]; const float v = juce::jlimit (0.0f, 1.0f, 1 - (e.position.y - (float) grid.getY()) / (float) grid.getHeight()); const int n = (int) proc.brk.cuts.size();
        if (lane != lSlice && q.slice < 0) return;
        switch (lane)
        {
            case lSlice: { const int was = q.slice; const int to = first && was < 0 && sel >= 0 ? sel : juce::jlimit (0, n - 1, (int) (v * (float) n)); if (was < 0) q.plain (to); else q.slice = to; if (first) proc.playSlice (q.slice); break; }
            case lStretch: q.stretch = v < 0.05f ? 1.0f : 1 + 7 * v; break; case lSlide: q.slide = std::abs (v * 24 - 12) < 0.8f ? 0.0f : std::round (v * 24 - 12); break; case lLevel: q.level = v * 1.5f; break; case lPitch: q.pitch = std::round (v * 24 - 12); break; case lPan: q.pan = std::abs (v * 2 - 1) < 0.08f ? 0.0f : v * 2 - 1; break; case lLen: q.len = std::max (0.05f, v); break; case lRep: q.rep = juce::jlimit (1, 8, 1 + (int) (v * 7.99f)); break;
            default: if (first) paintRev = ! q.rev; q.rev = paintRev; }
        repaint();
    }
    void moreMenu()
    {
        juce::PopupMenu m; m.addItem (1, "Reverse a few"); m.addItem (2, "Roll a few"); m.addItem (3, "Stretch a few"); m.addItem (4, "Slide a few"); m.addSeparator(); m.addItem (5, "Clear the effects, keep the order"); m.addItem (6, "Silence every step"); juce::Component::SafePointer<BreakView> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&more), [sp] (int r) { if (sp == nullptr || r <= 0) return; auto& me = *sp; me.proc.mark(); if (r == 6) { for (auto& b : me.proc.engine.pattern.brk) for (auto& s : b) s.plain (kRest); me.done(); return; } me.each ([&me, r] (Pattern::Slice& s, int) { const bool go = me.rnd.nextFloat() < 0.18f; if (r == 5) s.plain (s.slice); else if (! go) return; else if (r == 1) s.rev = ! s.rev; else if (r == 2) s.rep = 2 + me.rnd.nextInt (3); else if (r == 3) s.stretch = (float) (2 + me.rnd.nextInt (3)); else s.slide = (float) (me.rnd.nextInt (19) - 9); }); });
    }
    void menu (int s)
    {
        juce::PopupMenu m; auto& q = proc.engine.pattern.brk[bar][s]; m.addItem (1, "Silence this step", true, q.slice == kRest); m.addItem (2, "Let the slice before carry on", true, q.slice == kHold); if (sel >= 0) m.addItem (3, "Play slice " + juce::String (sel + 1) + " (selected)"); m.addItem (4, "Reset this step", q.slice >= 0);
        juce::Component::SafePointer<BreakView> sp (this); const int b = bar; m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [sp, b, s] (int r) { if (sp == nullptr || r <= 0) return; auto& k = sp->proc.engine.pattern.brk[b][s]; if (r == 1) k.plain (kRest); else if (r == 2) k.plain (kHold); else if (r == 3) k.plain (sp->sel); else k.plain (k.slice); sp->done(); });
    }
    Processor& proc; int bar = 0, lane = 0, sel = -1, hot = -1, drag = -1, step = -1; bool drawing = false, drop = false, paintRev = false; float top = 1; juce::Random rnd;
    SampleData::Ptr shown; std::vector<float> peaks; juce::Rectangle<int> wave, grid, lenBox;
    juce::ComboBox source, cut; juce::TextButton make { "New break" }, add { "Add file" }, half { "/2" }, twice { "x2" }, save { "Save" }, toPads { "Slices to pads" }, original { "Original" }, chopB { "Chop" }, jungle { "Jungle edit" }, more { "More" };
    juce::OwnedArray<Chip> lanes, bars; juce::OwnedArray<Knob> knobs; juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> att; std::unique_ptr<juce::FileChooser> chooser;
};
} // namespace pkit
