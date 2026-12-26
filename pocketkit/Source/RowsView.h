// PocketKit - the kit: eight pads with their steps, the Break row and the Perc loop row.
#pragma once
#include "Look.h"
#include "PluginProcessor.h"

namespace pkit
{
class RowsView : public juce::Component, public juce::DragAndDropTarget, public juce::FileDragAndDropTarget, public juce::SettableTooltipClient
{
public:
    std::function<void()> onSelect;
    std::function<void (int)> onGrow;      // the leaf on a pad
    std::function<void (int)> onOpen;      // the Break or Perc loop row was clicked: open its page
    std::function<void (const juce::String&)> say;
    int bar = 0;
    explicit RowsView (Processor& p) : proc (p) { setTitle ("Pads and steps"); }

    void tick()       // called by the window's timer
    {
        bool dirty = false;
        const int st = proc.engine.playStep;
        if (st != step) { step = st; dirty = true; }
        for (int v = 0; v < kPads; ++v)
        {
            const float h = proc.engine.hitGlow[v].exchange (0.0f);
            if (h > 0) { glow[v] = 1; dirty = true; } else if (glow[v] > 0) { glow[v] = std::max (0.0f, glow[v] - 0.14f); dirty = true; }
        }
        if (dirty) repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto& P = proc.engine.pattern;
        for (int v = 0; v < 10; ++v)
        {
            const bool sel = v == proc.selected, off = v == 8 ? proc.get ("break_on") < 0.5f : v == 9 ? proc.get ("loop_on") < 0.5f || proc.loopPeaks().empty() : false;
            const auto col = v < 8 ? padColour (v) : v == 8 ? juce::Colour (0xffa9b2c9) : juce::Colour (0xffff9f43);
            auto r = rowRect (v).reduced (0, 1.5f);
            auto name = r.removeFromLeft (kName - 8);
            g.setColour (v == drop ? col.withAlpha (0.45f) : sel ? look::panel2.brighter (0.1f) : look::panel); g.fillRoundedRectangle (name, 7);
            if (sel) { g.setColour (col.withAlpha (0.8f)); g.drawRoundedRectangle (name.reduced (0.5f), 7, 1.3f); }
            if (v < 8 && glow[v] > 0) { g.setColour (col.withAlpha (glow[v] * 0.35f)); g.fillRoundedRectangle (name, 7); }
            auto tag = name.removeFromLeft (30);
            g.setColour (off ? col.withAlpha (0.3f) : col); g.fillRoundedRectangle (tag.withSizeKeepingCentre (18, 18), 5);
            g.setColour (look::deep); g.setFont (font (11.5f, true)); g.drawText (v < 8 ? juce::String (v + 1) : v == 8 ? "B" : "L", tag, juce::Justification::centred, false);
            auto text = name.withTrimmedRight (kButtons);
            const auto two = label (v);
            const float w1 = std::min (74.0f, juce::GlyphArrangement::getStringWidth (font (12.5f, true), two[0]) + 7.0f);
            g.setColour (off ? look::muted : look::ink); g.setFont (font (12.5f, true)); g.drawText (two[0], text.removeFromLeft (w1), juce::Justification::centredLeft, true);
            g.setColour (v < 8 && proc.pads[v].missing ? look::accent : look::muted); g.setFont (font (11.5f)); g.drawText (two[1], text, juce::Justification::centredLeft, true);
            paintButtons (g, v, off);

            for (int s = 0; s < kSteps; ++s)
            {
                auto c = cell (v, s);
                if (v == 9)
                {
                    if (s > 0) break;
                    c = c.withRight (cell (9, 15).getRight());
                    g.setColour (look::panel); g.fillRoundedRectangle (c, 4);
                    if (const auto& pk_ = proc.loopPeaks(); ! pk_.empty()) { g.setColour (col.withAlpha (off ? 0.25f : 0.75f)); drawPeaks (g, c.reduced (8, 3), pk_.data(), (int) pk_.size()); }
                    else { g.setColour (look::muted); g.setFont (font (11.5f)); g.drawText (proc.loop.path.isNotEmpty() ? (proc.loop.missing ? "This loop's file is missing" : proc.loop.name) : juce::String ("Press the arrows for a percussion loop, or click the name to build one"), c.reduced (10, 0), juce::Justification::centredLeft, true); }
                    break;
                }
                g.setColour (s % 4 == 0 ? look::panel2 : look::panel); g.fillRoundedRectangle (c, 4);
                const bool now = step >= 0 && step % kSteps == s && (v == 8 || step / kSteps == bar);
                if (v < 8)
                {
                    const float x = P.steps[bar][v][s];
                    if (x > 0)
                    {
                        const auto pc = audible (v) ? col : look::muted;
                        g.setColour (pc.withAlpha (0.25f)); g.fillRoundedRectangle (c, 4);
                        g.setColour (pc.withAlpha (0.45f + 0.55f * x)); g.fillRoundedRectangle (c.withTop (c.getBottom() - std::max (4.0f, c.getHeight() * x)), 4);
                        if (const int q = P.rolls[bar][v][s]; q > 1) { g.setColour (look::deep); for (int k = 1; k < q; ++k) g.fillRect (c.getX() + c.getWidth() * (float) k / (float) q - 0.8f, c.getY() + 2, 1.6f, c.getHeight() - 4); }
                    }
                }
                else
                {
                    const auto& q = P.brk[bar % P.brkBars][s]; const int sl = q.slice;
                    if (sl >= 0)
                    {
                        const bool own = sl < (int) proc.brk.cuts.size() && (int) std::round (proc.brk.cuts[(size_t) sl] * proc.breakSteps()) == (bar % P.brkBars) * kSteps + s && q.rep < 2 && ! q.rev;
                        g.setColour (col.withAlpha (off ? 0.18f : own ? 0.5f : 0.95f)); g.fillRoundedRectangle (c, 4);
                        g.setColour (off ? look::muted : look::deep); g.setFont (font (11, true)); g.drawText (juce::String (sl + 1) + (q.rev ? "r" : "") + (q.rep > 1 ? " x" + juce::String (q.rep.load()) : juce::String()), c, juce::Justification::centred, false);
                    }
                    else if (sl == kHold) { g.setColour (col.withAlpha (off ? 0.1f : 0.25f)); g.fillRect (c.withSizeKeepingCentre (c.getWidth() + 3, 3)); }
                }
                if (now) { const bool lit = v < 8 ? P.steps[bar][v][s] > 0 : P.brk[bar % P.brkBars][s].slice >= 0; g.setColour (look::ink.withAlpha (lit ? 0.45f : 0.12f)); g.fillRoundedRectangle (c, 4); }
            }
        }
    }

    juce::String getTooltip() override
    {
        const auto m = getMouseXYRelative(); const int v = rowAt (m.y); if (v < 0) return {};
        switch (buttonAt (v, m.toFloat()))
        {
            case 0: return v < 8 ? "Previous sound" : v == 8 ? "Previous break (your own: back to how it was recorded)" : "Previous loop";
            case 1: return v < 8 ? "Next sound like this one" : v == 8 ? "Next break, newly chopped" : "Next loop";
            case 2: return v < 8 ? "Every sound in your library that fits this pad" : "On / off";
            case 3: return "Grow: breed new sounds from this one"; case 4: return "Lock: nothing but you changes this pad"; case 5: return "Mute"; case 6: return "Solo"; default: break;
        }
        if (m.x < kName && v > 7) return v == 8 ? "Open the break editor. Drop a break here to use it" : "Open the loop maker. Drop a loop here to use it";
        if (m.x < kName) return v < 8 ? "Click to hear and select. Drop a sound here from the map or your computer" : juce::String();
        return v < 8 ? "Click or drag to draw. Shift: soft hit. Alt-click: roll. Right-drag up or down: velocity" : v == 8 ? "Click: on / off. Right-click or scroll: pick a slice" : juce::String();
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int v = rowAt (e.y); mode = 0;
        if (v < 0) return;
        const int b = buttonAt (v, e.position);
        if (b >= 0) { press (v, b); return; }
        if (e.x < kName)
        {
            if (v < 8) { proc.selected = v; if (proc.engine.playStep < 0 || e.mods.isAltDown()) proc.engine.hit (v, 0.95f); if (onSelect) onSelect(); repaint(); }
            else if (onOpen) onOpen (v);
            return;
        }
        const int s = stepAt (e.x); auto& P = proc.engine.pattern;
        if (v < 8)
        {
            proc.mark();
            rv = v; rs = s;
            auto& x = P.steps[bar][v][s];
            if (e.mods.isAltDown()) { if (x <= 0) x = 0.75f; auto& q = P.rolls[bar][v][s]; q = q < 2 ? 2 : q == 2 ? 3 : q == 3 ? 4 : q == 4 ? 6 : 0; }
            else if (e.mods.isPopupMenu()) { mode = 2; if (x <= 0) x = 0.8f; from = x; }
            else { mode = 1; paintValue = x > 0 ? 0.0f : e.mods.isShiftDown() ? 0.45f : s % 4 == 0 || v <= pk::Clap ? 1.0f : 0.75f; x = paintValue; P.rolls[bar][v][s] = 0; if (paintValue > 0 && proc.engine.playStep < 0) proc.engine.hit (v, paintValue); }
            if (proc.selected != v) { proc.selected = v; if (onSelect) onSelect(); }
        }
        else if (v == 8)
        {
            proc.mark();
            if (e.mods.isPopupMenu()) sliceMenu (s);
            else { auto& q = P.brk[bar % P.brkBars][s]; q.plain (q.slice >= 0 ? (int) kRest : there (s)); proc.set ("break_on", 1); proc.changedKit(); }
        }
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        auto& P = proc.engine.pattern;
        if (mode == 1 && e.x >= kName) P.steps[bar][rv][stepAt (e.x)] = paintValue;
        if (mode == 2) P.steps[bar][rv][rs] = juce::jlimit (0.05f, 1.0f, from - (float) e.getDistanceFromDragStartY() / 80.0f);
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { mode = 0; }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (rowAt (e.y) != 8 || e.x < kName || std::abs (w.deltaY) < 0.01f) return;
        auto& s = proc.engine.pattern.brk[bar % proc.engine.pattern.brkBars][stepAt (e.x)].slice; const int c = s, n = std::max (1, (int) proc.brk.cuts.size()); s = c < 0 ? there (stepAt (e.x)) : (c + (w.deltaY < 0 ? 1 : n - 1)) % n; repaint();
    }

    bool isInterestedInDragSource (const SourceDetails& d) override { return d.description.toString().startsWith ("sound:"); }
    void itemDragMove (const SourceDetails& d) override { setDrop (rowAt (d.localPosition.y)); }
    void itemDragExit (const SourceDetails&) override { setDrop (-1); }
    void itemDropped (const SourceDetails& d) override { put (rowAt (d.localPosition.y), d.description.toString().substring (6)); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { for (auto& x : f) if (Library::isAudio (juce::File (x))) return true; return false; }
    void fileDragMove (const juce::StringArray&, int, int y) override { setDrop (rowAt (y)); }
    void fileDragExit (const juce::StringArray&) override { setDrop (-1); }
    void filesDropped (const juce::StringArray& f, int, int y) override { int v = rowAt (y); for (auto& x : f) if (Library::isAudio (juce::File (x))) { put (v, x); if (v > 6) break; ++v; } }

    juce::StringArray label (int v) const
    {
        if (v == 8) return { "Break", proc.brk.missing ? "Missing: " + proc.brk.name : proc.brk.name };
        if (v == 9) return { "Perc loop", proc.loop.path.isEmpty() && ! proc.loop.made ? juce::String ("none yet") : proc.loop.name };
        const auto& p = proc.pads[v];
        const auto n = juce::String (pk::voiceName (v));
        if (p.source == srcSample) { const auto w = proc.canWalk (v); return { n, p.missing ? "Missing: " + p.name : p.name + (w.isNotEmpty() ? "  " + w : juce::String()) }; }
        if (p.source == srcAcoustic) return { n, "Acoustic " + juce::String (Processor::padPieceName (v)) };
        return { n, p.source == srcDesign ? "Designed: " + proc.designs[v == 0 ? 0 : 1].name : juce::String ("Synth") };
    }

private:
    static constexpr int kName = 352, kButtons = 156;
    juce::Rectangle<float> rowRect (int v) const { const float h = (float) getHeight() / 10.0f; return { 0, h * (float) v, (float) getWidth(), h }; }
    juce::Rectangle<float> cell (int v, int s) const { const auto r = rowRect (v); const float w = (r.getWidth() - (float) kName) / 16.0f; return juce::Rectangle<float> ((float) kName + w * (float) s, r.getY(), w, r.getHeight()).reduced (1.5f); }
    int rowAt (int y) const { return y < 0 || y >= getHeight() ? -1 : juce::jlimit (0, 9, y * 10 / std::max (1, getHeight())); }
    int stepAt (int x) const { return juce::jlimit (0, 15, (x - kName) * 16 / std::max (1, getWidth() - kName)); }
    bool audible (int v) const { bool any = false; for (int i = 0; i < kPads; ++i) any = any || proc.get (Processor::padId (i, "solo")) > 0.5f; return proc.get (Processor::padId (v, "mute")) < 0.5f && (! any || proc.get (Processor::padId (v, "solo")) > 0.5f); }
    juce::Rectangle<float> button (int v, int b) const { const auto r = rowRect (v); return { (float) (kName - 8 - kButtons + b * 22), r.getY() + 2, 22, r.getHeight() - 4 }; }
    int buttonAt (int v, juce::Point<float> p) const { for (int b = 0; b < (v < 8 ? 7 : 3); ++b) if (button (v, b).contains (p)) return b; return -1; }
    void paintButtons (juce::Graphics& g, int v, bool off)
    {
        for (int b = 0; b < (v < 8 ? 7 : 3); ++b)
        {
            const auto r = button (v, b); const auto c = r.getCentre();
            if (b < 2)
            {
                juce::Path p; const float d = b == 0 ? -1.0f : 1.0f; p.startNewSubPath (c.x - 2.5f * d, c.y - 5); p.lineTo (c.x + 2.5f * d, c.y); p.lineTo (c.x - 2.5f * d, c.y + 5);
                g.setColour (look::lilac); g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            else if (b == 2 && v < 8) { g.setColour (look::lilac); for (float d : { -5.0f, 0.0f, 5.0f }) g.fillEllipse (c.x + d - 1.5f, c.y - 1.5f, 3, 3); }
            else if (b == 3 && v < 8) { g.setColour (look::green); juce::Path q; q.startNewSubPath (c.x, c.y + 7); q.lineTo (c.x, c.y - 1); g.strokePath (q, juce::PathStrokeType (1.7f)); juce::Path l; l.startNewSubPath (c.x, c.y); l.quadraticTo (c.x - 8, c.y, c.x - 7, c.y - 7); l.quadraticTo (c.x, c.y - 6, c.x, c.y); l.startNewSubPath (c.x, c.y - 1); l.quadraticTo (c.x + 7, c.y - 2, c.x + 7, c.y - 8); l.quadraticTo (c.x, c.y - 7, c.x, c.y - 1); g.fillPath (l); }
            else if (b == 4 && v < 8) { g.setColour (proc.pads[v].locked ? look::gold : look::line2.brighter (0.25f)); drawLock (g, juce::Rectangle<float> (10, 12).withCentre (c), proc.pads[v].locked); }
            else if (b == 2) { auto s = juce::Rectangle<float> (18, 10).withCentre (c); g.setColour (off ? look::line2 : look::accent); g.fillRoundedRectangle (s, 5); g.setColour (look::ink); g.fillEllipse (off ? s.getX() + 1 : s.getRight() - 9, s.getY() + 1, 8, 8); }
            else
            {
                const bool on = proc.get (Processor::padId (v, b == 5 ? "mute" : "solo")) > 0.5f;
                g.setColour (on ? (b == 5 ? look::accent : look::gold) : look::panel2); g.fillRoundedRectangle (juce::Rectangle<float> (18, 18).withCentre (c), 5);
                g.setColour (on ? look::deep : look::muted); g.setFont (font (11, true)); g.drawText (b == 5 ? "M" : "S", r, juce::Justification::centred, false);
            }
        }
    }
    void press (int v, int b)
    {
        if (v < 8)
        {
            if (b < 2)
            {
                const auto before = proc.pads[v].path; const int src = proc.pads[v].source;
                proc.selected = v; proc.stepPad (v, b == 0 ? -1 : 1);
                if (before == proc.pads[v].path && src == proc.pads[v].source && say) say ("No " + juce::String (pk::voiceName (v)).toLowerCase() + " sounds in your library yet. Add a folder first");
                if (onSelect) onSelect();
            }
            else if (b == 2) { proc.selected = v; if (onSelect) onSelect(); moreMenu (v); }
            else if (b == 3) { proc.selected = v; if (onSelect) onSelect(); if (onGrow) onGrow (v); }
            else if (b == 4) { proc.pads[v].locked = ! proc.pads[v].locked; proc.changedKit(); }
            else { const auto id = Processor::padId (v, b == 5 ? "mute" : "solo"); proc.set (id, proc.get (id) > 0.5f ? 0.0f : 1.0f); }
        }
        else if (v == 8)
        {
            if (b == 0) { proc.mark(); if (proc.brk.builtin >= 0) proc.setBuiltinBreak (proc.brk.builtin + 3); else { proc.breakOriginal(); proc.changedKit(); } proc.set ("break_on", 1); }
            else if (b == 1) { proc.mark(); proc.newBreak(); proc.set ("break_on", 1); }
            else proc.set ("break_on", proc.get ("break_on") > 0.5f ? 0.0f : 1.0f);
        }
        else
        {
            if (b == 2 && ! proc.loopPeaks().empty()) proc.set ("loop_on", proc.get ("loop_on") > 0.5f ? 0.0f : 1.0f);
            else proc.stepLoop (b == 0 ? -1 : 1);
        }
        repaint();
    }
    // the sounds that fit this pad, the genre's first
    void moreMenu (int v)
    {
        juce::PopupMenu m; const auto set = proc.library->sounds(); auto o = proc.options (v); if (o.size() > 60) o.resize (60); juce::StringArray paths; for (int i : o) paths.add (set->s[(size_t) i].path);
        m.addItem (1, "Load a file..."); m.addItem (2, "Back to the synth", proc.pads[v].source != srcSynth); m.addItem (3, "Grow from this sound"); m.addSeparator(); m.addSectionHeader (paths.isEmpty() ? "Add a folder to see sounds that fit here" : "Sounds that fit, " + juce::String (pk::genreProfile (proc.genre).name) + " first");
        for (int i = 0; i < paths.size(); ++i) { if (i > 0 && i % 20 == 0) m.addColumnBreak(); m.addItem (100 + i, set->s[(size_t) o[(size_t) i]].name.substring (0, 44), true, proc.pads[v].source == srcSample && proc.pads[v].path == paths[i]); }
        juce::Component::SafePointer<RowsView> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [sp, v, paths] (int r)
        {
            if (sp == nullptr || r <= 0) return; auto& p = sp->proc;
            if (r >= 100) sp->put (v, paths[r - 100]); else if (r == 2) { p.mark(); p.setSource (v, srcSynth); } else if (r == 3) { if (sp->onGrow) sp->onGrow (v); }
            else { sp->chooser = std::make_unique<juce::FileChooser> ("Choose a sound", juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3"); sp->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp, v] (const juce::FileChooser& c) { if (sp != nullptr && c.getResult().existsAsFile()) sp->put (v, c.getResult().getFullPathName()); }); }
        });
    }
    std::unique_ptr<juce::FileChooser> chooser;
    void sliceMenu (int s)
    {
        juce::PopupMenu m; m.addSectionHeader ("Step " + juce::String (s + 1) + " plays");
        const int b = bar % proc.engine.pattern.brkBars, now = proc.engine.pattern.brk[b][s].slice; for (int i = 0; i < (int) proc.brk.cuts.size(); ++i) { if (i > 0 && i % 16 == 0) m.addColumnBreak(); m.addItem (i + 3, "Slice " + juce::String (i + 1), true, now == i); }
        m.addSeparator(); m.addItem (2, "Silence", true, now == kRest); m.addItem (1, "Let the last slice carry on", true, now == kHold);
        juce::Component::SafePointer<RowsView> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [sp, s, b] (int r) { if (sp != nullptr && r > 0) { sp->proc.engine.pattern.brk[b][s].plain (r - 3); sp->proc.set ("break_on", 1); sp->proc.changedKit(); } });
    }
    int there (int s) const { const int at = (bar % proc.engine.pattern.brkBars) * kSteps + s; int best = 0; for (int i = 0; i < (int) proc.brk.cuts.size(); ++i) if (std::round (proc.brk.cuts[(size_t) i] * proc.breakSteps()) <= at) best = i; return best; }      // the slice recorded at this step
    void setDrop (int v) { if (v != drop) { drop = v; repaint(); } }
    void put (int v, const juce::String& path)
    {
        setDrop (-1);
        if (v == 8) { proc.mark(); if (! proc.addBreak (juce::File (path)) && say) say ("Couldn't read that file"); if (onOpen) onOpen (8); return; }
        if (v == 9) { proc.mark(); proc.loadLoop (juce::File (path)); return; }
        if (v < 0 || v > 7) return;
        proc.mark(); proc.selected = v;
        if (! proc.loadPad (v, juce::File (path)) && say) say ("Couldn't read that file");
        if (onSelect) onSelect();
    }
    Processor& proc;
    float glow[kPads] {}, paintValue = 1, from = 0;
    int step = -1, drop = -1, mode = 0, rv = 0, rs = 0;
};
} // namespace pkit
