// PocketKit - the kick and snare designers' page: draw the curves on top of the sound they make.
#pragma once
#include "Look.h"
#include "PluginProcessor.h"

namespace pkit
{
class DesignerView : public juce::Component, private juce::Timer
{
public:
    std::function<void (const juce::String&)> say; std::function<void()> onFull;

    DesignerView (Processor& p, int w) : proc (p), which (w), snare (w == 1)
    {
        const char* kn[3] = { "Pitch", "Volume", "" };
        const char* sn[3] = { "Body pitch", "Body volume", "Noise volume" };
        for (int e = 0; e < Design::numEnvs (snare); ++e)
        {
            auto* c = chips.add (new Chip (snare ? sn[e] : kn[e], curveColour (e)));
            c->onClick = [this, e] { active = e; syncChips(); repaint(); };
            addAndMakeVisible (c);
        }
        for (auto* b : { &play, &random, &match, &save, &down, &up, &clickMenu, &driveMenu, &use, &full }) addAndMakeVisible (b);
        full.setColour (juce::TextButton::buttonColourId, padColour (Processor::designPad (w)).darker (0.9f)); full.setTooltip (snare ? "Everything in Crate Snare: four samples stacked on this sound, the finish, macros and its presets" : "Everything in Crate Kick: four samples stacked on this sound, the finish, macros and its presets"); full.onClick = [this] { if (onFull) onFull(); };
        addAndMakeVisible (presets);
        presets.setTextWhenNothingSelected ("Presets");
        const auto& ps = snare ? snarePresets() : kickPresets();
        for (int i = 0; i < (int) ps.size(); ++i) presets.addItem (ps[(size_t) i].name, i + 1);
        presets.onChange = [this] { const int i = presets.getSelectedId() - 1; if (i < 0) return; proc.mark(); proc.designs[which] = (snare ? snarePresets() : kickPresets())[(size_t) i]; proc.designChanged (which, true); refresh(); };
        play.onClick = [this] { if (proc.pads[Processor::designPad (which)].source != srcDesign) proc.useDesign (which); proc.engine.hit (Processor::designPad (which), 0.95f); };
        random.onClick = [this] { proc.mark(); juce::Random r; proc.designs[which] = randomDesign (snare, r); proc.designChanged (which, true); refresh(); };
        match.setTooltip (snare ? "Copy the pitch, volume and noise shape of the sample on the Snare pad into these curves" : "Copy the pitch sweep and volume shape of the sample on the Kick pad into these curves");
        match.onClick = [this] { if (! proc.matchPad (which)) { if (say) say (snare ? "Put a sample on the Snare pad first, then Match follows it" : "Put a sample on the Kick pad first, then Match follows it"); } else refresh(); };
        save.setTooltip ("Save as a WAV in Music/PocketKit/Designed. It joins the sound map, so any pad can use it");
        save.onClick = [this] { const auto f = proc.saveDesign (which); if (say) say (f.existsAsFile() ? "Saved " + f.getFileNameWithoutExtension() + ". It's joining the map now" : "Couldn't save the sound"); };
        use.setTooltip ("Switch the pad between this design and what it played before");
        use.onClick = [this] { const int v = Processor::designPad (which); proc.mark(); if (proc.pads[v].source == srcDesign) proc.setSource (v, proc.pads[v].path.isNotEmpty() ? srcSample : srcSynth); else proc.useDesign (which); };
        down.onClick = [this] { shiftNote (-1); }; up.onClick = [this] { shiftNote (1); };
        down.setTooltip ("Down a semitone"); up.setTooltip ("Up a semitone");
        clickMenu.onClick = [this] { clickTypes(); };
        driveMenu.onClick = [this] { const int id = snare ? (int) sDriveType : (int) kDriveType; proc.mark(); design().p[id] = (float) (((int) design().p[id] + 1) % 3); changed (true); };
        driveMenu.setTooltip ("Warm: smooth saturation. Hard: clips. Fold: folds the wave back on itself");

        for (int i = 0; i < numDesignParams (snare); ++i)
        {
            const auto& s = designParams (snare)[i];
            const juce::String unit (s.unit);
            if (unit == "click" || unit == "drive") { knobs.add (nullptr); continue; }
            auto* k = knobs.add (new Knob (s.name, group (i)));
            juce::NormalisableRange<double> r (s.lo, s.hi);
            if (s.mid > 0) r.setSkewForCentre (s.mid);
            k->setNormalisableRange (r);
            k->setDoubleClickReturnValue (true, s.def);
            k->textFromValueFunction = [unit] (double v) {
                if (unit == "%") return juce::String (juce::roundToInt (v * 100)) + "%";
                if (unit == "deg") return juce::String (juce::roundToInt (v * 360)) + " deg";
                if (unit == "Hz") return v >= 1000 ? juce::String (v / 1000, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
                if (unit == "ms") return juce::String (juce::roundToInt (v)) + " ms";
                return juce::String (v, unit == "x" ? 2 : 1) + (unit == "x" ? "x" : " " + unit);
            };
            k->onDragStart = [this] { proc.mark(); };
            k->onValueChange = [this, i, k] {
                auto& d = design();
                const float v = (float) k->getValue();
                if (i == 0) { const float r = v / std::max (1.0f, d.p[0]); for (auto& e : d.env) for (auto& q : e.p) q.ms *= r; }     // length stretches the curves
                d.p[i] = v; changed (false);
            };
            k->onDragEnd = [this] { flush (true); };
            addAndMakeVisible (k);
        }
        refresh();
    }

    void refresh()
    {
        const auto& d = design();
        for (int i = 0; i < knobs.size(); ++i) if (auto* k = knobs[i]) k->setValue (d.p[i], juce::dontSendNotification);
        clickMenu.setButtonText ((snare ? "Snap: " : "Click: ") + juce::String (clickName ((int) d.p[snare ? (int) sSnapType : (int) kClickType])));
        driveMenu.setButtonText ("Drive: " + juce::String (driveName ((int) d.p[snare ? (int) sDriveType : (int) kDriveType])));
        const auto& ps = snare ? snarePresets() : kickPresets(); int id = 0;
        for (int i = 0; i < (int) ps.size(); ++i) if (ps[(size_t) i].name == d.name) id = i + 1;
        presets.setSelectedId (id, juce::dontSendNotification);
        if (id == 0) presets.setTextWhenNothingSelected (d.name.isEmpty() ? "Presets" : d.name);
        const bool on = proc.pads[Processor::designPad (which)].source == srcDesign;
        use.setToggleState (on, juce::dontSendNotification);
        use.setButtonText (on ? (snare ? "On the Snare pad" : "On the Kick pad") : (snare ? "Use on Snare pad" : "Use on Kick pad"));
        syncChips();
        wave = proc.designAudio (which);
        repaint();
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop (30);
        auto put = [&] (juce::Component& c, int w) { c.setBounds (top.removeFromLeft (w).reduced (0, 1)); top.removeFromLeft (6); };
        put (use, 140); put (play, 60); put (presets, 150); put (random, 74); put (match, 106);
        auto sv = top.removeFromRight (104); save.setBounds (sv.reduced (0, 1)); top.removeFromRight (6); full.setBounds (top.removeFromRight (118).reduced (0, 1));
        r.removeFromTop (6);
        // knobs in one row along the bottom, with the two choosers over their groups
        auto kr = r.removeFromBottom (r.getHeight() > 260 ? 62 : 54);
        int n = 0; for (auto* k : knobs) if (k != nullptr) ++n;
        const float w = (float) kr.getWidth() / (float) n; int i = 0;
        for (auto* k : knobs) if (k != nullptr) { k->setBounds (juce::Rectangle<float> ((float) kr.getX() + w * (float) i, (float) kr.getY(), w, (float) kr.getHeight()).toNearestInt()); ++i; }
        r.removeFromBottom (4);
        auto bar = r.removeFromBottom (26);
        for (auto* c : chips) { c->setBounds (bar.removeFromLeft (c->idealWidth() + 10)); bar.removeFromLeft (6); }
        driveMenu.setBounds (bar.removeFromRight (104)); bar.removeFromRight (6);
        clickMenu.setBounds (bar.removeFromRight (120)); bar.removeFromRight (14);
        up.setBounds (bar.removeFromRight (28)); noteBox = bar.removeFromRight (92); down.setBounds (bar.removeFromRight (28));
        r.removeFromBottom (6);
        plot = r;
    }

    void paint (juce::Graphics& g) override
    {
        const auto& d = design();
        const auto r = plot.toFloat();
        g.setColour (look::deep); g.fillRoundedRectangle (r, 10);
        g.saveState(); g.reduceClipRegion (plot);
        g.setFont (font (10.5f));
        const float T = span();
        for (float ms : { 5.0f, 10.0f, 20.0f, 50.0f, 100.0f, 200.0f, 300.0f, 500.0f, 1000.0f, 1500.0f })
            if (ms < T * 0.99f)
            {
                const float x = xOf (ms);
                g.setColour (look::line.withAlpha (0.7f)); g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
                g.setColour (look::muted.withAlpha (0.8f)); g.drawText (juce::String ((int) ms) + (ms == 5 ? " ms" : ""), juce::Rectangle<float> (x + 3, r.getBottom() - 15, 40, 13), juce::Justification::centredLeft, false);
            }
        if (active == 0)
            for (float hz : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 5000.0f })
            {
                const float y = yOf (0, hz);
                g.setColour (look::line.withAlpha (0.7f)); g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
                g.setColour (look::muted.withAlpha (0.8f)); g.drawText (hz >= 1000 ? juce::String ((int) hz / 1000) + " kHz" : juce::String ((int) hz) + " Hz", juce::Rectangle<float> (r.getRight() - 46, y - 14, 42, 13), juce::Justification::centredRight, false);
            }
        // the sound itself
        if (wave.getNumSamples() > 0)
        {
            juce::Path hi, lo; const float mid = r.getCentreY(), h = r.getHeight() * 0.44f; const float* s = wave.getReadPointer (0);
            std::vector<juce::Point<float>> under;
            hi.startNewSubPath (r.getX(), mid);
            for (float x = r.getX(); x < r.getRight(); x += 1.0f)
            {
                const int a = (int) (msOf (x) * 0.001 * kDesignRate), b = std::max (a + 1, (int) (msOf (x + 1) * 0.001 * kDesignRate));
                float mx = 0, mn = 0;
                for (int i = a; i < b && i < wave.getNumSamples(); ++i) { mx = std::max (mx, s[i]); mn = std::min (mn, s[i]); }
                hi.lineTo (x, mid - mx * h - 0.6f); under.push_back ({ x, mid - mn * h + 0.6f });
            }
            for (size_t i = under.size(); i-- > 0;) hi.lineTo (under[i]);
            hi.closeSubPath();
            g.setColour (padColour (Processor::designPad (which)).withAlpha (0.34f)); g.fillPath (hi);
        }
        for (int e = Design::numEnvs (snare); --e >= 0;) if (e != active) curve (g, d, e, false);
        curve (g, d, active, true);
        g.restoreState();

        g.setColour (look::muted); g.setFont (font (11.5f));
        g.setColour (look::panel); g.fillRoundedRectangle (noteBox.toFloat().reduced (3, 0), 8);
        g.setColour (look::ink); g.setFont (font (12.5f, true)); g.drawText (noteName (d.tailHz()), noteBox, juce::Justification::centred, false);
        if (dragging && point >= 0 && point < (int) d.env[active].p.size())
        {
            const auto& q = d.env[active].p[(size_t) point];
            const auto t = juce::String (q.ms, q.ms < 20 ? 1 : 0) + " ms   " + (active == 0 ? juce::String (juce::roundToInt (q.v)) + " Hz  " + noteName (q.v, false) : juce::String (juce::roundToInt (q.v * 100)) + "%");
            auto b = juce::Rectangle<float> (170, 24).withCentre ({ juce::jlimit (r.getX() + 90, r.getRight() - 90, xOf (q.ms)), std::max (r.getY() + 16, yOf (active, q.v) - 26) });
            g.setColour (look::panel2); g.fillRoundedRectangle (b, 7); g.setColour (look::ink); g.drawText (t, b, juce::Justification::centred, false);
        }
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        int en, i; hit (e.position, en, i);
        const bool line = i < 0 && lineAt (e.position) >= 0;
        setMouseCursor (i >= 0 ? juce::MouseCursor::DraggingHandCursor : line ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! plot.contains (e.getPosition())) return;
        int en, i; hit (e.position, en, i);
        point = -1; segment = -1;
        if (i >= 0) { active = en; point = i; syncChips(); }
        else segment = lineAt (e.position);
        dragging = point >= 0 || segment >= 0;
        if (dragging) { proc.mark(); if (segment >= 0) bend0 = design().env[active].p[(size_t) segment].curve; }
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging) return;
        auto& d = design(); auto& p = d.env[active].p;
        if (segment >= 0)
        {
            const float up = p[(size_t) segment].v > p[(size_t) segment + 1].v ? 1.0f : -1.0f;
            p[(size_t) segment].curve = juce::jlimit (-1.0f, 1.0f, bend0 + up * (float) e.getDistanceFromDragStartY() / 90.0f);
            changed (false); return;
        }
        auto& q = p[(size_t) point];
        const bool first = point == 0, last = point == (int) p.size() - 1;
        const float lo = first ? 0.0f : p[(size_t) point - 1].ms + 0.3f, hi = first ? 0.0f : last ? 1990.0f : p[(size_t) point + 1].ms - 0.3f;
        q.ms = juce::jlimit (lo, std::max (lo, hi), msOf (e.position.x));
        q.v = valueAt (active, e.position.y);
        if (active == 0 && e.mods.isShiftDown()) q.v = 440.0f * std::pow (2.0f, std::round (12.0f * std::log2 (q.v / 440.0f)) / 12.0f);     // shift: land on notes
        if (last && active > 0) { float len = 0; for (int k = 1; k < Design::numEnvs (snare); ++k) len = std::max (len, d.env[k].p.back().ms); d.p[0] = juce::jlimit (designParams (snare)[0].lo, designParams (snare)[0].hi, len); }
        changed (false);
    }
    void mouseUp (const juce::MouseEvent&) override { if (dragging) { dragging = false; frozen = 0; flush (true); } }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (! plot.contains (e.getPosition())) return;
        int en, i; hit (e.position, en, i);
        auto& d = design();
        if (i >= 0) { auto& p = d.env[en].p; if (i > 0 && i + 1 < (int) p.size()) { proc.mark(); p.erase (p.begin() + i); active = en; } }
        else
        {
            auto& p = d.env[active].p; const float ms = msOf (e.position.x);
            if (p.size() >= 12) return;
            proc.mark();
            size_t k = 0; while (k < p.size() && p[k].ms < ms) ++k;
            const EnvPoint q { ms, valueAt (active, e.position.y), 0.0f };
            if (k == p.size() && active > 0) { p.push_back ({ q.ms, 0.0f, 0.0f }); d.p[0] = juce::jlimit (designParams (snare)[0].lo, designParams (snare)[0].hi, std::max (d.p[0], q.ms)); }
            else p.insert (p.begin() + (long) k, q);
        }
        point = segment = -1; dragging = false;
        changed (true);
    }

private:
    Design& design() { return proc.designs[which]; }
    const Design& design() const { return proc.designs[which]; }
    juce::Colour curveColour (int e) const { return e == 0 ? look::cyan : e == 1 ? look::ink : look::gold; }
    juce::Colour group (int i) const
    {
        if (snare) return i == 0 || i == sLevel ? look::ink : i <= sTone2 ? padColour (1) : i <= sWidth ? look::gold : i <= sSnapDec ? look::cyan : look::violet;
        return i == 0 || i == kLevel ? look::ink : i <= kPhase ? padColour (0) : i <= kClickHP ? look::cyan : i <= kTone ? look::gold : look::violet;
    }
    void syncChips() { for (int i = 0; i < chips.size(); ++i) chips[i]->setToggleState (i == active, juce::dontSendNotification); }
    // time runs on a square-root scale: the first few milliseconds get the room they need
    float span() const { return dragging && frozen > 0 ? frozen : std::max (80.0f, design().p[0] * 1.06f); }
    float xOf (float ms) const { return (float) plot.getX() + 8 + (float) (plot.getWidth() - 16) * std::sqrt (std::max (0.0f, ms) / span()); }
    float msOf (float x) const { const float u = std::max (0.0f, (x - (float) plot.getX() - 8) / (float) (plot.getWidth() - 16)); return u * u * span(); }
    static constexpr float kLo = 25.0f, kHi = 10000.0f;
    float yOf (int e, float v) const
    {
        const float h = (float) plot.getHeight() - 28, u = e == 0 ? std::log (juce::jlimit (kLo, kHi, v) / kLo) / std::log (kHi / kLo) : juce::jlimit (0.0f, 1.0f, v);
        return (float) plot.getBottom() - 14 - u * h;
    }
    float valueAt (int e, float y) const
    {
        const float u = juce::jlimit (0.0f, 1.0f, ((float) plot.getBottom() - 14 - y) / ((float) plot.getHeight() - 28));
        return e == 0 ? kLo * std::pow (kHi / kLo, u) : u;
    }
    void curve (juce::Graphics& g, const Design& d, int e, bool on)
    {
        const auto& p = d.env[e].p; if (p.empty()) return;
        juce::Path c; bool first = true;
        for (float x = (float) plot.getX() + 8; x <= (float) plot.getRight() - 8; x += 1.5f) { const float y = yOf (e, d.env[e].at (msOf (x))); if (first) c.startNewSubPath (x, y); else c.lineTo (x, y); first = false; }
        g.setColour (curveColour (e).withAlpha (on ? 1.0f : 0.4f)); g.strokePath (c, juce::PathStrokeType (on ? 2.4f : 1.5f, juce::PathStrokeType::curved));
        for (size_t i = 0; i < p.size(); ++i)
        {
            const juce::Point<float> q (xOf (p[i].ms), yOf (e, p[i].v)); const float s = on ? ((int) i == point ? 7.5f : 6.0f) : 3.5f;
            g.setColour (look::deep); g.fillEllipse (juce::Rectangle<float> (s * 2, s * 2).withCentre (q));
            g.setColour (curveColour (e).withAlpha (on ? 1.0f : 0.55f)); g.drawEllipse (juce::Rectangle<float> (s * 2, s * 2).withCentre (q), on ? 2.4f : 1.4f);
        }
    }
    // the point under the mouse: the active curve first, then the others
    void hit (juce::Point<float> m, int& env, int& i) const
    {
        env = active; i = -1; float best = 13 * 13;
        for (int pass = 0; pass < 2 && i < 0; ++pass)
            for (int e = 0; e < Design::numEnvs (snare); ++e)
            {
                if ((pass == 0) != (e == active)) continue;
                const auto& p = design().env[e].p;
                for (int k = 0; k < (int) p.size(); ++k) { const float q = m.getDistanceSquaredFrom ({ xOf (p[(size_t) k].ms), yOf (e, p[(size_t) k].v) }); if (q < best) { best = q; env = e; i = k; } }
            }
    }
    int lineAt (juce::Point<float> m) const
    {
        if (! plot.toFloat().contains (m)) return -1;
        const auto& e = design().env[active]; const float ms = msOf (m.x);
        if (std::abs (yOf (active, e.at (ms)) - m.y) > 9) return -1;
        for (int i = 0; i + 1 < (int) e.p.size(); ++i) if (ms >= e.p[(size_t) i].ms && ms < e.p[(size_t) i + 1].ms) return i;
        return -1;
    }
    void shiftNote (int by)
    {
        proc.mark();
        auto& d = design();
        d.setTail (440.0f * std::pow (2.0f, (std::round (12.0f * std::log2 (d.tailHz() / 440.0f)) + (float) by) / 12.0f));
        changed (true);
    }
    void clickTypes()
    {
        juce::PopupMenu m; const int id = snare ? (int) sSnapType : (int) kClickType, now = (int) design().p[id];
        for (int i = 0; i < 4; ++i) m.addItem (i + 1, clickName (i), true, now == i);
        m.addSeparator();
        const auto cur = proc.selectedSound;
        m.addItem (5, cur.isNotEmpty() ? "Sample: " + juce::File (cur).getFileNameWithoutExtension() + " (selected on the map)" : juce::String ("Sample: select a sound on the map first"), cur.isNotEmpty(), now == 4);
        juce::Component::SafePointer<DesignerView> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&clickMenu), [sp, id, cur] (int r) {
            if (sp == nullptr || r <= 0) return;
            sp->proc.mark(); auto& d = sp->design(); d.p[id] = (float) (r - 1); if (r == 5) d.clickPath = cur; sp->changed (true);
        });
    }
    // edits are heard within a few hundredths of a second; the hit itself plays when you let go
    void changed (bool now)
    {
        if (dragging && frozen <= 0) frozen = std::max (80.0f, design().p[0] * 1.06f);
        pendingEdit = true;
        if (now) flush (true); else if (! isTimerRunning()) startTimer (35);
        repaint();
    }
    void flush (bool audition) { stopTimer(); pendingEdit = false; proc.designChanged (which, audition); refresh(); }
    void timerCallback() override { stopTimer(); if (pendingEdit) { pendingEdit = false; proc.designChanged (which, false); wave = proc.designAudio (which); for (int i = 0; i < knobs.size(); ++i) if (auto* k = knobs[i]) if (! k->isMouseButtonDown()) k->setValue (design().p[i], juce::dontSendNotification); repaint(); } }

    Processor& proc;
    const int which; const bool snare;
    int active = 0, point = -1, segment = -1;
    bool dragging = false, pendingEdit = false;
    float bend0 = 0, frozen = 0;
    juce::Rectangle<int> plot, noteBox;
    juce::AudioBuffer<float> wave;
    juce::OwnedArray<Chip> chips;
    juce::OwnedArray<Knob> knobs;
    juce::ComboBox presets;
    juce::TextButton use, play { "Play" }, random { "Random" }, match { "Match sample" }, save { "Save to map" }, full { "Full designer" }, down { "-" }, up { "+" }, clickMenu, driveMenu;
};
} // namespace pkit
