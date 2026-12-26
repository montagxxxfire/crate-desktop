#pragma once
#include "PluginProcessor.h"
#include "CrateLook.h"
#include "Music.h"
#include <map>
#include <regex>
#include "Genres.h"
#include "Presets.h"
#include "Styles.h"
#include "DrumRack.h"
#include "GrowPanel.h"
#include <cstring>
#include <regex>

// Pattern, Chop, Stack, Chords, Kit and Sketch: Crate's tools, inside the plugin.
// Each renders a loop at the DAW's tempo and plays it through the plugin, in time.
namespace studio
{
    using namespace look;
    enum Tag { tagNone = 0, tagPattern = 1, tagChop, tagStack, tagChords, tagKit, tagSketch };

    // linear resample to a new length (changes speed and pitch together)
    inline void resampleTo (const juce::AudioBuffer<float>& in, int outLen, juce::AudioBuffer<float>& out)
    {
        const int n = in.getNumSamples();
        out.setSize (2, juce::jmax (1, outLen));
        out.clear();
        if (n < 2) return;
        const double step = (double) n / (double) juce::jmax (1, outLen);
        for (int c = 0; c < 2; ++c)
        {
            const float* x = in.getReadPointer (juce::jmin (c, in.getNumChannels() - 1));
            float* y = out.getWritePointer (c);
            for (int i = 0; i < outLen; ++i)
            {
                const double t = i * step;
                const int j = (int) t;
                if (j >= n - 1) { y[i] = x[n - 1]; continue; }
                const float f = (float) (t - j);
                y[i] = x[j] + (x[j + 1] - x[j]) * f;
            }
        }
    }

    // add src[from .. from+len) into dst at 'at', with a short fade at both ends (backwards if reverse)
    inline void addSegment (juce::AudioBuffer<float>& dst, const juce::AudioBuffer<float>& src, int at, int from, int len, float gain, bool reverse = false)
    {
        len = juce::jmin (len, src.getNumSamples() - from, dst.getNumSamples() - at);
        if (len <= 0 || at < 0 || from < 0) return;
        const int fade = juce::jmin (64, len / 4);
        for (int c = 0; c < 2; ++c)
        {
            const float* x = src.getReadPointer (juce::jmin (c, src.getNumChannels() - 1)) + from;
            float* y = dst.getWritePointer (c) + at;
            for (int i = 0; i < len; ++i)
            {
                float e = 1.0f;
                if (i < fade) e = (float) i / (float) fade;
                else if (i > len - fade) e = (float) (len - i) / (float) fade;
                y[i] += x[reverse ? len - 1 - i : i] * gain * e;
            }
        }
    }

    inline void limit (juce::AudioBuffer<float>& b)
    {
        const float m = b.getMagnitude (0, b.getNumSamples());
        if (m > 0.98f) b.applyGain (0.98f / m);
    }

    inline bool isLoop (const juce::var& s) { return s.getProperty ("k", "") == juce::var ("loop"); }
    inline double beatsOf (const juce::var& s)
    {
        double bt = (double) s.getProperty ("bt", 0.0);
        if (bt <= 0.0) { const double b = (double) s.getProperty ("b", 0.0), d = (double) s.getProperty ("d", 0.0); if (b > 0.0 && d > 0.0) bt = std::round (d * b / 60.0); }
        return bt;
    }
    // the same, counted at half or double when that is nearer the session (unless you chose the count yourself in Crate)
    inline double beatsAt (const juce::var& s, double bpm)
    {
        const double bt = beatsOf (s);
        return (int) s.getProperty ("ex", 0) != 0 || ! isLoop (s) ? bt : mus::foldBeats (bt, (double) s.getProperty ("b", 0.0), bpm);
    }
    inline bool isDrums (const juce::String& inst) { return inst == "Drums" || inst == "Percussion"; }

    inline juce::TextButton* primary (juce::TextButton* b)
    {
        b->setColour (juce::TextButton::buttonColourId, accent);
        b->setColour (juce::TextButton::textColourOffId, juce::Colour (0xff1a0c10));
        return b;
    }

    inline void setupSlider (juce::Slider& s, double lo, double hi, double v)
    {
        s.setSliderStyle (juce::Slider::LinearHorizontal);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRange (lo, hi, 0.01);
        s.setValue (v, juce::dontSendNotification);
    }

    // lay components out left to right, wrapping; returns the y below the last line
    inline int flow (juce::Rectangle<int> area, std::initializer_list<std::pair<juce::Component*, int>> items, int h = 30, int gap = 6)
    {
        int x = area.getX(), y = area.getY();
        for (auto& it : items)
        {
            if (it.first == nullptr || ! it.first->isVisible()) continue;
            const int w = juce::jmin (it.second, area.getWidth());
            if (x + w > area.getRight() && x > area.getX()) { x = area.getX(); y += h + gap; }
            it.first->setBounds (x, y, w, h);
            x += w + gap;
        }
        return y + h;
    }

    // the library's sounds as a list (from library.json)
    inline const juce::Array<juce::var>* librarySounds (CrateBridgeProcessor& p) { return p.getLibrary().getProperty ("sounds", juce::var()).getArray(); }

    // a loop or clip made by one of the tools, ready to go in the Sketch
    struct SketchClip { juce::String name; juce::AudioBuffer<float> audio; double beats = 4.0, bpm = 120.0; juce::Colour colour { 0xffff5d73 }; };

    // writes notes to a MIDI file in the exports folder (for dragging into the DAW)
    inline juce::File writeMidi (const juce::String& name, const juce::Array<juce::Array<mus::Note>>& tracks, double bpm, int channelForDrums = 0)
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Crate Exports").getChildFile ("Bridge");
        dir.createDirectory();
        auto f = dir.getNonexistentChildFile (juce::File::createLegalFileName (name), ".mid", false);
        juce::MidiFile mf;
        mf.setTicksPerQuarterNote (960);
        bool first = true;
        for (auto& tr : tracks)
        {
            juce::MidiMessageSequence seq;
            if (first) { auto t = juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (20.0, bpm))); t.setTimeStamp (0); seq.addEvent (t); first = false; }
            const int ch = channelForDrums > 0 ? channelForDrums : 1;
            for (auto& n : tr)
            {
                auto on = juce::MidiMessage::noteOn (ch, juce::jlimit (0, 127, n.pitch), juce::jlimit (0.05f, 1.0f, n.vel));
                on.setTimeStamp (n.start * 960.0);
                auto off = juce::MidiMessage::noteOff (ch, juce::jlimit (0, 127, n.pitch));
                off.setTimeStamp ((n.start + juce::jmax (0.05, n.len)) * 960.0);
                seq.addEvent (on);
                seq.addEvent (off);
            }
            seq.updateMatchedPairs();
            mf.addTrack (seq);
        }
        juce::FileOutputStream os (f);
        if (! os.openedOk()) return {};
        mf.writeTo (os);
        os.flush();
        return f;
    }

    // a button you drag out of: makes a file and hands it to the DAW
    class DragOut : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        DragOut (const juce::String& t, std::function<juce::File()> m) : text (t), make (std::move (m)) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
        DragOut (const juce::String& t, std::function<juce::StringArray()> m) : text (t), makeMany (std::move (m)) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced (0.5f);
            g.setColour (busy ? violet.withAlpha (0.4f) : panel);
            g.fillRoundedRectangle (r, 10.0f);
            g.setColour (lilac);
            g.drawRoundedRectangle (r, 10.0f, 1.0f);
            g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
            g.drawText (text, getLocalBounds(), juce::Justification::centred);
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (busy || e.getDistanceFromDragStart() < 6) return;
            juce::StringArray files;
            if (makeMany) files = makeMany();
            else { auto f = make(); if (f.existsAsFile()) files.add (f.getFullPathName()); }
            if (files.isEmpty()) return;
            busy = true;
            repaint();
            juce::Component::SafePointer<DragOut> self (this);
            juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this, [self] { if (self != nullptr) { self->busy = false; self->repaint(); } });
        }
        juce::String text;
    private:
        std::function<juce::File()> make;
        std::function<juce::StringArray()> makeMany;
        bool busy = false;
    };

    // base for the tool panels: knows the processor and which sound is selected in the browser
    class Tool : public juce::Component
    {
    public:
        Tool (CrateBridgeProcessor& p, std::function<juce::var()> sel) : proc (p), selected (std::move (sel))
        {
            addAndMakeVisible (sketchBtn);
            sketchBtn.setTooltip ("Add this loop to the Sketch tab");
            sketchBtn.onClick = [this] { if (last.audio.getNumSamples() > 0 && toSketch) { toSketch (last); sketchBtn.setButtonText ("Added"); juce::Timer::callAfterDelay (900, [sp = juce::Component::SafePointer<Tool> (this)] { if (sp != nullptr) sp->sketchBtn.setButtonText ("+ Sketch"); }); } };
        }
        std::function<void (const SketchClip&)> toSketch;
        virtual void refreshFromLibrary() {}
        virtual void onSelection (const juce::var&) {}
    protected:
        CrateBridgeProcessor& proc;
        std::function<juce::var()> selected;
        SketchClip last;
        juce::TextButton sketchBtn { "+ Sketch" };

        void emit (juce::AudioBuffer<float>&& out, const juce::String& name, double beats, int tag, juce::Colour col)
        {
            last.name = name;
            last.audio.makeCopyOf (out);
            last.beats = beats;
            last.bpm = proc.renderBpm();
            last.colour = col;
            proc.playRendered (std::move (out), name, true, beats, tag);
        }
        // the tool's name big, like Crate ("Pattern"), and what it's working on beside it, quieter
        void title (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t, const juce::String& sub = {})
        {
            auto line = r.removeFromTop (24);
            const auto head = t.upToFirstOccurrenceOf (" - ", false, false), rest = t.fromFirstOccurrenceOf (" - ", false, false);
            g.setColour (ink);
            g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
            const int hw = juce::jmin (line.getWidth(), head.length() * 11 + 14);
            g.drawText (head, line.removeFromLeft (hw), juce::Justification::centredLeft, true);
            if (rest.isNotEmpty())
            {
                g.setColour (muted);
                g.setFont (juce::FontOptions (13.0f));
                g.drawText (rest, line, juce::Justification::centredLeft, true);
            }
            if (sub.isNotEmpty()) note (g, r.removeFromTop (34), sub);
        }
        void note (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text)
        {
            g.setColour (muted);
            g.setFont (juce::FontOptions (12.5f));
            g.drawFittedText (text, r, juce::Justification::topLeft, 3);
        }
        void label (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text)
        {
            g.setColour (muted);
            g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
            g.drawText (text.toUpperCase(), r, juce::Justification::centredLeft, true);
        }
    };

    // a small "-  Pitch +2  +" control, the same on every tool. Shift-click moves an octave, double-click resets.
    class PitchStepper : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        std::function<void()> onChange;
        int value = 0;
        PitchStepper()
        {
            for (auto* b : { &down, &up }) addAndMakeVisible (*b);
            down.setTooltip ("Down a semitone (Shift: an octave)");
            up.setTooltip ("Up a semitone (Shift: an octave)");
            down.onClick = [this] { set (value - (juce::ModifierKeys::currentModifiers.isShiftDown() ? 12 : 1)); };
            up.onClick = [this] { set (value + (juce::ModifierKeys::currentModifiers.isShiftDown() ? 12 : 1)); };
            setTooltip ("Pitch in semitones. Double-click to reset, or scroll");
        }
        void set (int v, bool notify = true)
        {
            v = juce::jlimit (-24, 24, v);
            if (v == value) return;
            value = v;
            repaint();
            if (notify && onChange) onChange();
        }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced (0.5f);
            g.setColour (panel);
            g.fillRoundedRectangle (r, 8.0f);
            g.setColour (value != 0 ? lilac : line);
            g.drawRoundedRectangle (r, 8.0f, 1.0f);
            g.setColour (value != 0 ? ink : muted);
            g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
            g.drawText ("Pitch " + (value > 0 ? "+" + juce::String (value) : juce::String (value)), getLocalBounds().reduced (26, 0), juce::Justification::centred);
        }
        void resized() override { auto r = getLocalBounds(); down.setBounds (r.removeFromLeft (26)); up.setBounds (r.removeFromRight (26)); }
        void mouseDoubleClick (const juce::MouseEvent&) override { set (0); }
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (w.deltaY != 0.0f) set (value + (w.deltaY > 0 ? 1 : -1)); }
    private:
        juce::TextButton down { "-" }, up { "+" };
    };

    /* ======================================================================
       Pattern: one sound on a step grid, like Crate's Pattern tab:
       179 presets, Hits / Pitch / Rolls / Chance rows, a rhythm maker and a fill builder
       ====================================================================== */
    struct PStep { float v = 0.0f; int roll = 1; int pitch = 0; int chance = 100; };

    class PatternTool : public Tool
    {
    public:
        static constexpr int maxSteps = 64;
        PatternTool (CrateBridgeProcessor& p, std::function<juce::var()> sel) : Tool (p, std::move (sel))
        {
            addAndMakeVisible (useSel);
            useSel.onClick = [this] { auto s = selected(); if (s.isObject()) setSound (s); };
            addAndMakeVisible (prevSnd); addAndMakeVisible (nextSnd);
            prevSnd.setTooltip ("Previous similar sound, keeping the pattern");
            nextSnd.setTooltip ("Next similar sound, keeping the pattern");
            prevSnd.onClick = [this] { cycleSound (-1); };
            nextSnd.onClick = [this] { cycleSound (1); };
            addAndMakeVisible (primary (&playBtn));
            playBtn.onClick = [this] { if (proc.currentTag() == tagPattern) proc.stopSound(); else render(); };
            addAndMakeVisible (follow);
            follow.setToggleState (true, juce::dontSendNotification);
            follow.setTooltip ("Uses the one-shot you pick in Browse (swapped in live while the pattern plays). Turn off to keep this sound");
            addAndMakeVisible (pitchStep);
            pitchStep.onChange = [this] { if (hit.getNumSamples() > 0) render(); };
            addAndMakeVisible (choke);
            choke.setToggleState (true, juce::dontSendNotification);
            choke.setTooltip ("Each hit cuts the one before it, like a closed hi-hat");
            choke.onClick = [this] { render(); };

            int nc = 0;
            auto* cats = presets::categories (nc);
            for (int i = 0; i < nc; ++i)
            {
                auto* c = catChips.add (new Chip (cats[i]));
                c->onClick = [this, i] { cat = i; for (int k = 0; k < catChips.size(); ++k) catChips[k]->setToggleState (k == i, juce::dontSendNotification); fillPresetBox(); };
                addAndMakeVisible (c);
            }
            catChips[0]->setToggleState (true, juce::dontSendNotification);
            addAndMakeVisible (presetBox);
            presetBox.onChange = [this] { const int id = presetBox.getSelectedId(); if (id > 0) applyPreset (id - 1); };
            addAndMakeVisible (prevBtn); addAndMakeVisible (nextBtn);
            prevBtn.onClick = [this] { stepPreset (-1); };
            nextBtn.onClick = [this] { stepPreset (1); };

            const char* modes[] = { "Hits", "Pitch", "Rolls", "Chance" };
            for (int i = 0; i < 4; ++i)
            {
                auto* c = modeChips.add (new Chip (modes[i]));
                c->onClick = [this, i] { mode = i; for (int k = 0; k < modeChips.size(); ++k) modeChips[k]->setToggleState (k == i, juce::dontSendNotification); repaint(); };
                addAndMakeVisible (c);
            }
            modeChips[0]->setToggleState (true, juce::dontSendNotification);

            // rhythm maker
            addAndMakeVisible (rmStyle);
            const char* rs[] = { "Hats", "Trap hats & rolls", "Percussion groove", "Shuffled 16ths", "Euclidean", "Melodic arp" };
            for (int i = 0; i < 6; ++i) rmStyle.addItem (rs[i], i + 1);
            rmStyle.setSelectedId (1, juce::dontSendNotification);
            for (auto* s : { &rmDens, &rmRolls, &rmAcc, &rmVar }) { setupSlider (*s, 0.0, 1.0, 0.5); addAndMakeVisible (*s); }
            rmDens.setValue (0.6, juce::dontSendNotification); rmRolls.setValue (0.4, juce::dontSendNotification); rmVar.setValue (0.2, juce::dontSendNotification);
            addAndMakeVisible (primary (&rmGo));
            rmGo.onClick = [this] { rhythmMake (true); };
            addAndMakeVisible (rmMut);
            rmMut.setTooltip ("Change a few steps at random");
            rmMut.onClick = [this] { mutate(); };
            addAndMakeVisible (rmDice);
            rmDice.setTooltip ("A new roll of the dice for steps with a chance below 100%");
            rmDice.onClick = [this] { ++diceSeed; render(); };

            // fill builder
            for (auto* c : { &barsBox, &fillType, &fillLen, &myFills }) addAndMakeVisible (*c);
            barsBox.addItem ("1 bar", 1); barsBox.addItem ("2 bars", 2); barsBox.addItem ("4 bars", 4);
            barsBox.setSelectedId (1, juce::dontSendNotification);
            barsBox.onChange = [this] { setBars (barsBox.getSelectedId()); };
            for (int i = 0; i < mus::kNumFills; ++i) fillType.addItem (mus::fillName (i), i + 1);
            fillType.setSelectedId (1, juce::dontSendNotification);
            fillLen.addItem ("Last beat", 4); fillLen.addItem ("Last 2 beats", 8); fillLen.addItem ("Whole bar", 16);
            fillLen.setSelectedId (8, juce::dontSendNotification);
            addAndMakeVisible (fillBtn);
            fillBtn.onClick = [this] { fillSeed = (juce::uint32) juce::Random::getSystemRandom().nextInt(); makeFill(); };
            setupSlider (intensity, 0.0, 1.0, 0.6);
            intensity.onDragEnd = [this] { if (hasFill) makeFill(); };
            addAndMakeVisible (intensity);
            addAndMakeVisible (saveFill);
            saveFill.onClick = [this] { saveMyFill(); };
            addAndMakeVisible (clearFill);
            clearFill.onClick = [this] { if (hasFill) { for (int i = 0; i < 16; ++i) grid[steps - 16 + i] = backup[i]; hasFill = false; repaint(); render(); } };
            myFills.setTextWhenNothingSelected ("My fills");
            myFills.onChange = [this] { const int id = myFills.getSelectedId(); if (id > 0) applyMyFill (id - 1); myFills.setSelectedId (0, juce::dontSendNotification); };
            setupSlider (swing, 0.0, 0.5, 0.0);
            swing.onDragEnd = [this] { render(); };
            addAndMakeVisible (swing);
            fillPresetBox();
            loadMyFills();
            int n = 0;
            presets::all (n);
            applyPreset (0, false);
        }

        bool isFollowing() const { return follow.getToggleState(); }
        // melodic one-shots with a key move into the session key
        int keyOffset() const
        {
            int root = -1; bool major = false;
            if (! proc.matchKey || ! sound.isObject() || ! proc.sessionKey (root, major)) return 0;
            const int from = mus::keyIndex (sound.getProperty ("key", "").toString().toRawUTF8());
            return mus::semisToKey (from, (int) sound.getProperty ("m", 0) != 0, (bool) sound.getProperty ("nt", false), root, major);
        }
        void sessionKeyChanged() { const int k = keyOffset(); if (k != keySemis) { keySemis = k; if (proc.currentTag() == tagPattern) render(); } }

        // a one-shot picked in Browse becomes the pattern's sound (quietly, unless the pattern is playing)
        void onSelection (const juce::var& s) override
        {
            if (! follow.getToggleState() || ! s.isObject() || isLoop (s)) return;
            if (sound.isObject() && s.getProperty ("p", "") == sound.getProperty ("p", "")) return;
            setSound (s, proc.currentTag() == tagPattern);
        }
        void setSound (const juce::var& s, bool playNow = true)
        {
            juce::AudioBuffer<float> b;
            if (! proc.readSound (juce::File (s.getProperty ("p", "").toString()), b)) return;
            const int maxLen = (int) (4.0 * proc.renderRate());
            if (b.getNumSamples() > maxLen) b.setSize (2, maxLen, true, false, true);
            hit = std::move (b);
            sound = s;
            soundName = s.getProperty ("n", "").toString();
            pitchCache.clear();
            keySemis = keyOffset();
            resized();
            repaint();
            if (playNow) render();
        }

        void paint (juce::Graphics& g) override
        {
            title (g, getLocalBounds(), soundName.isEmpty() ? juce::String ("Pattern") : "Pattern - " + soundName,
                   soundName.isEmpty() ? juce::String ("Pick a one-shot in Browse (a hat, shaker, perc, kick or note): it's used here straight away.") : juce::String());
            label (g, presetLabel, "Presets");
            label (g, editLabel, "Edit");
            label (g, rmLabel, "Rhythm maker");
            label (g, fillLabel, "Fill builder");
            label (g, swingLabel, "Swing");
            for (auto& l : sliderLabels) label (g, l.first, l.second);
            const auto gr = gridArea();
            const int rows = (steps + 15) / 16;
            const int fillFrom = steps - fillLen.getSelectedId();
            const char* laneNames[] = { "Hits", "Pitch", "Rolls", "Chance" };
            g.setFont (juce::FontOptions (10.5f));
            for (int row = 0; row < rows; ++row)
                for (int ln = 0; ln < 4; ++ln)
                {
                    const auto c = cellRect (row * 16, ln);
                    g.setColour (muted);
                    g.drawText (laneNames[ln], juce::Rectangle<float> (4.0f, c.getY(), (float) laneLabelW - 8.0f, c.getHeight()), juce::Justification::centredLeft, false);
                }
            for (int i = 0; i < steps; ++i)
            {
                const int col = i % 16;
                const auto& st = grid[i];
                const bool inFill = hasFill && i >= fillFrom;
                const juce::Colour base = inFill ? gold : accent;
                // hits: the bar fills from the bottom, higher is louder
                auto cell = cellRect (i, 0);
                g.setColour (col % 4 == 0 ? panel2 : panel);
                g.fillRoundedRectangle (cell, 5.0f);
                if (inFill) { g.setColour (gold.withAlpha (0.5f)); g.drawRoundedRectangle (cell, 5.0f, 1.0f); }
                if (i == nowStep) { g.setColour (ink.withAlpha (0.6f)); g.drawRoundedRectangle (cell, 5.0f, 1.5f); }
                if (st.v > 0.0f)
                {
                    g.setColour (base.withAlpha (st.chance < 100 ? 0.55f : 1.0f));
                    g.fillRoundedRectangle (cell.withTrimmedTop (cell.getHeight() * (1.0f - st.v)), 5.0f);
                    if (st.roll > 1)
                    {   // roll ticks across the top
                        g.setColour (ink.withAlpha (0.85f));
                        for (int k = 0; k < st.roll; ++k) g.fillRect (cell.getX() + 3.0f + (cell.getWidth() - 6.0f) * (float) k / (float) st.roll, cell.getY() + 3.0f, juce::jmax (2.0f, (cell.getWidth() - 6.0f) / (float) st.roll - 2.0f), 2.0f);
                    }
                }
                // the small lanes, only meaningful on steps that play
                for (int ln = 1; ln < 4; ++ln)
                {
                    auto c = cellRect (i, ln);
                    g.setColour ((col % 4 == 0 ? panel2 : panel).withAlpha (0.7f));
                    g.fillRoundedRectangle (c, 3.0f);
                    if (st.v <= 0.0f) continue;
                    juce::String t;
                    bool on = false;
                    if (ln == 1) { on = st.pitch != 0; t = st.pitch == 0 ? juce::String ("0") : (st.pitch > 0 ? "+" : "") + juce::String (st.pitch); }
                    else if (ln == 2) { on = st.roll > 1; t = st.roll > 1 ? "x" + juce::String (st.roll) : juce::String ("-"); }
                    else { on = st.chance < 100; t = juce::String (st.chance) + "%"; }
                    if (on) { g.setColour (base.withAlpha (0.35f)); g.fillRoundedRectangle (c, 3.0f); }
                    g.setColour (on ? ink : muted);
                    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
                    g.drawFittedText (t, c.toNearestInt(), juce::Justification::centred, 1);
                }
            }
            note (g, juce::Rectangle<int> (laneLabelW, gr.getBottom() + 2, gr.getWidth(), 30),
                  "Click a step to turn it on (higher in the cell is louder) and drag across to paint. Pitch: click up, right-click down, or drag up and down. Rolls and Chance: click to cycle. Gold steps are the fill.");
        }

        void resized() override
        {
            auto r = getLocalBounds();
            r.removeFromTop (soundName.isEmpty() ? 58 : 30);
            int y = flow (r, { { &follow, 150 }, { &useSel, 110 }, { &prevSnd, 30 }, { &nextSnd, 30 }, { &playBtn, 74 }, { &pitchStep, 124 }, { &choke, 80 }, { &sketchBtn, 86 } });
            r.setTop (y + 10);
            presetLabel = r.removeFromTop (16);
            r.removeFromTop (4);
            int x = r.getX(); y = r.getY();
            for (auto* c : catChips) { const int w = c->idealWidth(); if (x + w > r.getRight()) { x = r.getX(); y += 32; } c->setBounds (x, y, w, 26); x += w + 6; }
            r.setTop (y + 32);
            y = flow (r, { { &prevBtn, 30 }, { &nextBtn, 30 }, { &presetBox, 220 }, { &barsBox, 90 } });
            auto row = juce::Rectangle<int> (r.getX(), y + 6, r.getWidth(), 24);
            swingLabel = row.removeFromLeft (46);
            swing.setBounds (row.removeFromLeft (juce::jmin (140, row.getWidth())));
            r.setTop (row.getBottom() + 10);
            // the grid comes next, right under the presets, like Crate's Pattern
            editLabel = {};
            for (auto* c : modeChips) c->setVisible (false);   // every lane is on screen at once now, like Crate
            gridTop = r.getY() + 2;
            {
                const int rows = (steps + 15) / 16;
                gridH = rows * rowH();
                r.setTop (gridTop + gridH + 34);
            }
            // rhythm maker
            rmLabel = r.removeFromTop (16);
            r.removeFromTop (4);
            y = flow (r, { { &rmStyle, 160 }, { &rmGo, 70 }, { &rmMut, 70 }, { &rmDice, 96 } });
            r.setTop (y + 6);
            sliderLabels.clear();
            const juce::Slider* ss[] = { &rmDens, &rmRolls, &rmAcc, &rmVar };
            const char* names[] = { "Density", "Rolls", "Accent", "Variation" };
            const int cw = juce::jmax (110, r.getWidth() / 4);
            int sx = r.getX(), sy = r.getY();
            for (int i = 0; i < 4; ++i)
            {
                if (sx + cw > r.getRight() + 2) { sx = r.getX(); sy += 38; }
                sliderLabels.push_back ({ juce::Rectangle<int> (sx, sy, cw - 10, 14), names[i] });
                const_cast<juce::Slider*> (ss[i])->setBounds (sx, sy + 14, cw - 12, 20);
                sx += cw;
            }
            r.setTop (sy + 44);
            // fill builder
            fillLabel = r.removeFromTop (16);
            r.removeFromTop (4);
            y = flow (r, { { &fillType, 130 }, { &fillLen, 116 }, { &fillBtn, 86 }, { &saveFill, 82 }, { &clearFill, 70 }, { &myFills, 110 } });
            row = juce::Rectangle<int> (r.getX(), y + 6, r.getWidth(), 20);
            sliderLabels.push_back ({ row.removeFromLeft (70), "Intensity" });
            intensity.setBounds (row.removeFromLeft (juce::jmin (160, row.getWidth())));
            r.setTop (row.getBottom() + 10);
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            int i = 0, ln = 0; float yf = 0.0f;
            dragLane = -1;
            if (! cellAt (e.getPosition(), i, ln, yf)) return;
            auto& st = grid[i];
            const bool rc = e.mods.isPopupMenu();
            if (ln == 0)
            {
                if (rc) { if (st.v <= 0.0f) return; static const int rl[] = { 1, 2, 3, 4, 6 }; int k = 0; while (k < 5 && rl[k] != st.roll) ++k; st.roll = rl[(k + 1) % 5]; }
                else if (e.mods.isAltDown()) { if (st.v <= 0.0f) return; st.pitch = juce::jlimit (-12, 24, st.pitch + (e.mods.isShiftDown() ? -1 : 1)); }
                else if (e.mods.isCommandDown()) { if (st.v <= 0.0f) return; st.chance = st.chance <= 25 ? 100 : st.chance - 25; }
                else
                {   // click: on at the height you clicked (Shift: soft), or off; then drag paints the same way
                    dragOn = st.v <= 0.0f || std::abs (st.v - velFrom (yf, e.mods.isShiftDown())) > 0.2f;
                    st.v = dragOn ? velFrom (yf, e.mods.isShiftDown()) : 0.0f;
                    dragLane = 0; dragStep = i;
                }
            }
            else if (st.v <= 0.0f) return;
            else if (ln == 1) { st.pitch = juce::jlimit (-12, 24, st.pitch + (rc || e.mods.isShiftDown() ? -1 : 1)); dragLane = 1; dragStep = i; pitchY = e.y; pitchStart = st.pitch; }
            else if (ln == 2) { static const int rl[] = { 1, 2, 3, 4, 6 }; int k = 0; while (k < 5 && rl[k] != st.roll) ++k; st.roll = rl[(k + (rc ? 4 : 1)) % 5]; }
            else { st.chance = rc ? (st.chance >= 100 ? 25 : st.chance + 25) : (st.chance <= 25 ? 100 : st.chance - 25); }
            repaint (gridArea());
            if (dragLane != 0) render();
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (dragLane == 1 && dragStep >= 0)
            {   // drag up and down to set the pitch
                auto& st = grid[dragStep];
                const int np = juce::jlimit (-12, 24, pitchStart + (pitchY - e.y) / 6);
                if (np != st.pitch) { st.pitch = np; repaint (gridArea()); }
                return;
            }
            if (dragLane != 0) return;
            int i = 0, ln = 0; float yf = 0.0f;
            if (! cellAt (e.getPosition(), i, ln, yf) || ln != 0 || i == dragStep) return;
            dragStep = i;
            grid[i].v = dragOn ? velFrom (yf, e.mods.isShiftDown()) : 0.0f;
            repaint (gridArea());
        }
        void mouseUp (const juce::MouseEvent&) override
        {
            if (dragLane == 0 || dragLane == 1) render();   // hear the painted steps once you let go
            dragLane = -1; dragStep = -1;
        }
        static float velFrom (float yFrac, bool soft) { return soft ? 0.4f : juce::jlimit (0.25f, 1.0f, 0.2f + yFrac * 0.85f); }

        void showStep (float frac) { const int st = frac < 0.0f ? -1 : juce::jlimit (0, steps - 1, (int) (frac * (float) steps)); if (st != nowStep) { nowStep = st; repaint (gridArea()); } }

    private:
        juce::Rectangle<int> gridArea() const
        {
            const int rows = (steps + 15) / 16;
            return { laneLabelW, gridTop, getWidth() - laneLabelW, gridH > 0 ? gridH : rows * rowH() };
        }
        // each bar is a block of lanes: Hits (tall, louder is higher), then Pitch, Rolls and Chance
        static constexpr int laneLabelW = 58, hitsH = 46, subH = 18, rowGap = 10;
        static int rowH() { return hitsH + 3 * subH + rowGap; }
        // which step and lane a point is on: lane 0 hits, 1 pitch, 2 rolls, 3 chance (-1: none)
        bool cellAt (juce::Point<int> p, int& step, int& lane, float& yFrac) const
        {
            const auto gr = gridArea();
            if (p.x < gr.getX() || p.x >= gr.getRight() || p.y < gr.getY() || p.y >= gr.getBottom()) return false;
            const int row = (p.y - gr.getY()) / rowH(), in = (p.y - gr.getY()) % rowH();
            const int col = juce::jlimit (0, 15, (p.x - gr.getX()) * 16 / juce::jmax (1, gr.getWidth()));
            step = row * 16 + col;
            if (step >= steps) return false;
            if (in < hitsH) { lane = 0; yFrac = 1.0f - (float) in / (float) hitsH; }
            else if (in < hitsH + 3 * subH) { lane = 1 + (in - hitsH) / subH; yFrac = 0.0f; }
            else return false;
            return true;
        }
        juce::Rectangle<float> cellRect (int i, int lane) const
        {
            const auto gr = gridArea();
            const float w = (float) gr.getWidth() / 16.0f;
            const int row = i / 16, col = i % 16;
            const float y0 = (float) gr.getY() + (float) (row * rowH()) + (lane == 0 ? 0.0f : (float) (hitsH + (lane - 1) * subH));
            const float h = lane == 0 ? (float) hitsH : (float) subH;
            return { (float) gr.getX() + (float) col * w + 1.5f, y0 + 1.5f, w - 3.0f, h - 3.0f };
        }
        int dragLane = -1, dragStep = -1, pitchY = 0, pitchStart = 0; bool dragOn = false;

        // presets
        void fillPresetBox()
        {
            presetBox.clear (juce::dontSendNotification);
            int n = 0, nc = 0;
            auto* all = presets::all (n);
            auto* cats = presets::categories (nc);
            for (int i = 0; i < n; ++i)
                if (juce::String (all[i].cat) == cats[cat]) presetBox.addItem (all[i].name, i + 1);
            presetBox.setTextWhenNothingSelected (juce::String (presetBox.getNumItems()) + " " + juce::String (cats[cat]).toLowerCase() + " presets");
        }
        void stepPreset (int dir)
        {
            const int count = presetBox.getNumItems();
            if (count == 0) return;
            int idx = presetBox.getSelectedItemIndex();
            idx = idx < 0 ? (dir > 0 ? 0 : count - 1) : (idx + dir + count) % count;
            presetBox.setSelectedItemIndex (idx, juce::sendNotification);
        }
        static void parseStep (char c, PStep& s)
        {
            s = PStep();
            switch (c)
            {
                case 'g': s.v = 0.32f; break;
                case 'o': s.v = 0.6f; break;
                case 'x': s.v = 0.9f; break;
                case 'X': s.v = 1.0f; break;
                case '2': case '3': case '4': s.v = 0.8f; s.roll = c - '0'; break;
                default: break;
            }
        }
        void applyPreset (int i, bool go = true)
        {
            int n = 0;
            auto* all = presets::all (n);
            if (i < 0 || i >= n) return;
            const auto& p = all[i];
            const int len = juce::jmax (1, (int) std::strlen (p.steps)), rl = (int) std::strlen (p.rolls), cl = (int) std::strlen (p.chance);
            juce::Array<int> pl;
            for (auto& t : juce::StringArray::fromTokens (p.pitch, ",", "")) if (t.trim().isNotEmpty()) pl.add (t.getIntValue());
            int k = 0;
            for (int s = 0; s < maxSteps; ++s)
            {
                const int j = s % len;
                parseStep (p.steps[j], grid[s]);
                if (grid[s].v <= 0.0f) continue;
                if (j < rl && p.rolls[j] >= '2' && p.rolls[j] <= '9') grid[s].roll = p.rolls[j] - '0';
                if (! pl.isEmpty()) grid[s].pitch = pl[k++ % pl.size()];
                if (j < cl) { const char c = p.chance[j]; grid[s].chance = c == 'b' ? 75 : c == 'c' ? 50 : c == 'd' ? 25 : 100; }
            }
            if (len > steps || len == 32) setBarsInternal (juce::jmax (1, len / 16));
            hasFill = false;
            swing.setValue (p.swing, juce::dontSendNotification);
            presetName = p.name;
            repaint();
            if (go) render();
        }
        void setBarsInternal (int bars)
        {
            bars = juce::jlimit (1, 4, bars);
            const int old = steps;
            steps = bars * 16;
            for (int i = old; i < steps; ++i) grid[i] = grid[i % old];
            barsBox.setSelectedId (bars, juce::dontSendNotification);
            resized();
        }
        void setBars (int bars) { setBarsInternal (bars); resized(); if (hasFill) makeFill(); else { repaint(); render(); } }

        // similar sounds, keeping the pattern
        void cycleSound (int dir)
        {
            const auto* lib = librarySounds (proc);
            if (lib == nullptr || ! sound.isObject()) return;
            const auto inst = sound.getProperty ("i", "").toString(), sub = sound.getProperty ("s", "").toString();
            const bool loop = isLoop (sound);
            juce::Array<juce::var> same, all;
            for (auto& s : *lib)
            {
                if (s.getProperty ("mi", false) || s.getProperty ("i", "").toString() != inst || isLoop (s) != loop) continue;
                all.add (s);
                if (sub.isNotEmpty() && s.getProperty ("s", "").toString() == sub) same.add (s);
            }
            auto& c = same.size() >= 2 ? same : all;
            if (c.size() < 2) return;
            int idx = 0;
            for (int i = 0; i < c.size(); ++i) if (c.getReference (i).getProperty ("p", "") == sound.getProperty ("p", "")) idx = i;
            setSound (c[(idx + dir + c.size()) % c.size()]);
        }

        // rhythm maker, the same recipes as Crate's
        void rhythmMake (bool go)
        {
            const int n = steps, style = rmStyle.getSelectedId() - 1;
            juce::Random R ((juce::int64) juce::Random::getSystemRandom().nextInt64());
            const float D = (float) rmDens.getValue(), RL = (float) rmRolls.getValue(), A = (float) rmAcc.getValue(), V = (float) rmVar.getValue();
            PStep st[maxSteps];
            auto on = [&] (int i, float v) { st[i].v = juce::jlimit (0.2f, 1.0f, juce::jmax (st[i].v, v)); };
            auto pick = [&] (std::initializer_list<int> l) { const int k = R.nextInt ((int) l.size()); return *(l.begin() + k); };
            const bool minorKey = proc.getSessionKey().containsIgnoreCase ("minor") || proc.getSessionKey().isEmpty();
            const int scale[7] = { 0, 2, minorKey ? 3 : 4, 5, 7, minorKey ? 8 : 9, minorKey ? 10 : 11 };
            float sw = (float) swing.getValue();
            if (style <= 1 || style == 3)
            {
                const int step = style == 3 ? 1 : D > 0.66f ? 1 : D > 0.33f ? 2 : 4;
                for (int i = 0; i < n; i += step) on (i, (i % 4 == 2 ? 0.9f : 0.6f) * (1.0f - A * 0.4f) + (i % 4 == 2 ? A * 0.3f : 0.0f));
                if (style == 3) { for (int i = 1; i < n; i += 2) if (R.nextFloat() < 0.6f) on (i, 0.3f); sw = 0.16f; }
                const int rolls = (int) (style == 1 ? 1 + RL * 5 : RL * 3);
                for (int k = 0; k < rolls; ++k)
                {
                    const int i = R.nextInt (n);
                    if (st[i].v <= 0.0f) on (i, 0.7f);
                    st[i].roll = style == 1 ? pick ({ 2, 3, 4, 4, 6 }) : pick ({ 2, 3, 2 });
                    if (style == 1 && R.nextFloat() < 0.5f)
                    {
                        const int len = 1 + R.nextInt (3);
                        for (int q = 1; q <= len && i + q < n; ++q) { on (i + q, 0.7f); st[i + q].roll = st[i].roll; st[i + q].pitch = q * (R.nextFloat() < 0.5f ? 1 : 2); }
                    }
                }
            }
            else if (style == 2)
            {
                static const int bases[3][16] = { { 1,0,0,1,0,0,1,0,1,0,0,1,0,0,1,0 }, { 1,0,0,1,0,0,1,0,0,0,1,0,1,0,0,0 }, { 0,0,1,0,0,1,0,0,1,0,1,0,0,1,0,0 } };
                const int* base = bases[R.nextInt (3)];
                for (int i = 0; i < n; ++i)
                {
                    if (base[i % 16] || R.nextFloat() < D * 0.35f) on (i, base[i % 16] ? 0.85f : 0.45f);
                    if (st[i].v > 0.0f && R.nextFloat() < 0.5f) st[i].pitch = pick ({ 0, 0, 5, 7, -5, 12, 3 });
                }
                for (int k = 0; k < (int) (RL * 3); ++k) { const int i = R.nextInt (n); if (st[i].v > 0.0f) st[i].roll = 2; }
            }
            else if (style == 4)
            {
                const int k = juce::jmax (2, (int) std::round (2 + D * 10)), rot = R.nextInt (16), k2 = juce::jmax (1, (int) std::round (k / 3.0)), rot2 = R.nextInt (16);
                auto euclid = [] (int kk, int i, int r) { const int j = (i + r) % 16; return ((j * kk) % 16) < kk; };
                for (int i = 0; i < n; ++i) if (euclid (k, i % 16, rot)) on (i, euclid (k2, i % 16, rot2) ? 0.95f : 0.55f + (1.0f - A) * 0.3f);
                for (int q = 0; q < (int) (RL * 3); ++q) { const int i = R.nextInt (n); if (st[i].v > 0.0f) st[i].roll = pick ({ 2, 3 }); }
            }
            else
            {
                const int ch[4] = { scale[0], scale[2], scale[4], 12 };
                const int step = D > 0.6f ? 1 : 2, dir = R.nextInt (4);
                juce::Array<int> seq;
                if (dir == 0) seq = { ch[0], ch[1], ch[2], ch[3] };
                else if (dir == 1) seq = { ch[3], ch[2], ch[1], ch[0] };
                else seq = { ch[0], ch[1], ch[2], ch[3], ch[2], ch[1] };
                int k = 0;
                for (int i = 0; i < n; i += step)
                {
                    on (i, i % 4 == 0 ? 0.9f : 0.65f);
                    st[i].pitch = dir == 3 ? pick ({ ch[0], ch[1], ch[2], ch[3], ch[1] + 12 }) : seq[k % seq.size()];
                    ++k;
                }
                for (int q = 0; q < (int) (RL * 2); ++q) { const int i = R.nextInt (juce::jmax (1, n / step)) * step; if (st[i].v > 0.0f) st[i].roll = 2; }
            }
            if (V > 0.0f)
                for (int i = 0; i < n; ++i)
                {
                    if (st[i].v > 0.0f && R.nextFloat() < V * 0.4f) st[i].chance = pick ({ 50, 75, 75 });
                    if (st[i].v <= 0.0f && R.nextFloat() < V * 0.15f) { on (i, 0.3f); st[i].chance = 50; }
                }
            for (int i = 0; i < maxSteps; ++i) grid[i] = i < n ? st[i] : st[i % n];
            swing.setValue (sw, juce::dontSendNotification);
            hasFill = false;
            presetName = "Rhythm maker";
            repaint();
            if (go) render();
        }
        void mutate()
        {
            juce::Random R ((juce::int64) juce::Random::getSystemRandom().nextInt64());
            for (int i = 0; i < steps; ++i)
            {
                auto& s = grid[i];
                if (R.nextFloat() < 0.18f)
                {
                    if (s.v > 0.0f) s.v = R.nextFloat() < 0.3f ? 0.0f : juce::jlimit (0.25f, 1.0f, s.v + (R.nextFloat() - 0.5f) * 0.4f);
                    else if (R.nextFloat() < 0.4f) s.v = 0.4f;
                }
                if (s.v > 0.0f && R.nextFloat() < 0.1f) s.roll = 1 + R.nextInt (3);
            }
            repaint();
            render();
        }

        // fills
        void makeFill()
        {
            const int len = juce::jmin (fillLen.getSelectedId(), steps);
            if (hasFill) for (int i = 0; i < 16; ++i) grid[steps - 16 + i] = backup[i];
            for (int i = 0; i < 16; ++i) backup[i] = grid[steps - 16 + i];
            mus::FStep f[16];
            mus::makeFill (fillType.getSelectedId() - 1, len, (float) intensity.getValue(), fillSeed, f);
            for (int i = 0; i < len; ++i)
            {
                auto& s = grid[steps - len + i];
                s = PStep();
                s.v = f[i].v; s.roll = f[i].roll; s.pitch = f[i].pitch;
            }
            hasFill = true;
            repaint();
            render();
        }
        static juce::File fillsFile() { return CrateBridgeProcessor::bridgeDir().getChildFile ("fills.json"); }
        void loadMyFills()
        {
            myFills.clear (juce::dontSendNotification);
            myFills.setTextWhenNothingSelected ("My fills");
            saved = juce::JSON::parse (fillsFile().loadFileAsString());
            if (auto* a = saved.getArray())
                for (int i = 0; i < a->size(); ++i) myFills.addItem (a->getReference (i).getProperty ("name", "Fill").toString(), i + 1);
        }
        void saveMyFill()
        {
            const int len = juce::jmin (fillLen.getSelectedId(), steps);
            juce::String st;
            juce::Array<juce::var> pitches;
            for (int i = steps - len; i < steps; ++i)
            {
                const auto& s = grid[i];
                const char c = s.v <= 0.0f ? '.' : s.roll > 1 ? (char) ('0' + juce::jmin (4, s.roll)) : s.v < 0.45f ? 'g' : s.v < 0.75f ? 'o' : s.v < 0.95f ? 'x' : 'X';
                st << juce::String::charToString ((juce::juce_wchar) c);
                pitches.add (s.pitch);
            }
            saved = juce::JSON::parse (fillsFile().loadFileAsString());   // Crate may have added some
            if (! saved.isArray()) saved = juce::var (juce::Array<juce::var>());
            juce::DynamicObject::Ptr o = new juce::DynamicObject();
            o->setProperty ("name", "Fill " + juce::String (saved.getArray()->size() + 1) + " (" + juce::String (mus::fillName (fillType.getSelectedId() - 1)) + ")");
            o->setProperty ("steps", st);
            o->setProperty ("pitch", pitches);
            saved.getArray()->add (juce::var (o.get()));
            fillsFile().replaceWithText (juce::JSON::toString (saved, true));
            loadMyFills();
            saveFill.setButtonText ("Saved");
            juce::Timer::callAfterDelay (900, [sp = juce::Component::SafePointer<PatternTool> (this)] { if (sp != nullptr) sp->saveFill.setButtonText ("Save fill"); });
        }
        void applyMyFill (int i)
        {
            saved = juce::JSON::parse (fillsFile().loadFileAsString());
            auto* a = saved.getArray();
            if (a == nullptr || i < 0 || i >= a->size()) return;
            const auto st = a->getReference (i).getProperty ("steps", "").toString();
            const auto* pit = a->getReference (i).getProperty ("pitch", juce::var()).getArray();
            const int len = juce::jmin (st.length(), steps);
            if (len <= 0) return;
            if (! hasFill) for (int k = 0; k < 16; ++k) backup[k] = grid[steps - 16 + k];
            for (int k = 0; k < len; ++k)
            {
                auto& s = grid[steps - len + k];
                parseStep ((char) st[k], s);
                if (pit != nullptr && k < pit->size()) s.pitch = (int) (*pit)[k];
            }
            fillLen.setSelectedId (len <= 4 ? 4 : len <= 8 ? 8 : 16, juce::dontSendNotification);
            hasFill = true;
            repaint();
            render();
        }

        const juce::AudioBuffer<float>& pitched (int semis)
        {
            if (semis == 0) return hit;
            if (auto* b = pitchCache.find (semis)) return *b;
            auto& out = pitchCache.add (semis);
            resampleTo (hit, (int) (hit.getNumSamples() / std::pow (2.0, semis / 12.0)), out);
            return out;
        }
        void render()
        {
            if (hit.getNumSamples() == 0) return;
            const double bpm = proc.renderBpm(), sr = proc.renderRate(), sd = 15.0 / bpm * sr;
            const int len = (int) std::round (steps * sd);
            juce::AudioBuffer<float> out (2, len);
            out.clear();
            struct Hit { int at; float v; int pitch; };
            juce::Array<Hit> hits;
            juce::Random rnd ((juce::int64) diceSeed * 7919 + 13);
            for (int i = 0; i < steps; ++i)
            {
                const auto& st = grid[i];
                if (st.v <= 0.0f) continue;
                if (st.chance < 100 && rnd.nextInt (100) >= st.chance) continue;
                const double t0 = i * sd + ((i & 1) ? swing.getValue() * sd : 0.0);
                for (int q = 0; q < st.roll; ++q) hits.add (Hit { (int) std::round (t0 + q * sd / st.roll), st.v * (st.roll > 1 && q > 0 ? 0.8f : 1.0f), st.pitch });
            }
            const bool cut = choke.getToggleState();
            for (int k = 0; k < hits.size(); ++k)
            {
                const auto& h = hits.getReference (k);
                const auto& src = pitched (h.pitch + keySemis + pitchStep.value);
                const int full = src.getNumSamples();
                const int untilNext = cut && k + 1 < hits.size() ? juce::jmax (64, hits.getReference (k + 1).at - h.at) : full;
                const int ring = juce::jmin (full, untilNext);
                addSegment (out, src, h.at, 0, ring, h.v);
                // what spills past the end wraps to the start, so the loop is seamless
                const int spill = h.at + ring - len;
                if (spill > 0) addSegment (out, src, 0, len - h.at, spill, h.v);
            }
            limit (out);
            emit (std::move (out), soundName + " " + (presetName.isEmpty() ? juce::String ("pattern") : presetName), steps / 4.0, tagPattern, accent);
        }
        struct PitchCache { juce::HashMap<int, int> idx; juce::OwnedArray<juce::AudioBuffer<float>> bufs;
            juce::AudioBuffer<float>* find (int k) { return idx.contains (k) ? bufs[idx[k]] : nullptr; }
            juce::AudioBuffer<float>& add (int k) { idx.set (k, bufs.size()); return *bufs.add (new juce::AudioBuffer<float>()); }
            void clear() { idx.clear(); bufs.clear(); } } pitchCache;

        juce::AudioBuffer<float> hit;
        juce::var sound;
        juce::String soundName, presetName;
        PStep grid[maxSteps], backup[16];
        int steps = 16, gridTop = 420, gridH = 0, cat = 0, mode = 0, nowStep = -1, keySemis = 0;
        bool hasFill = false;
        juce::uint32 fillSeed = 1, diceSeed = 1;
        juce::var saved;
        juce::TextButton useSel { "Use selected" }, prevSnd { "<" }, nextSnd { ">" }, playBtn { "Play" }, prevBtn { "<" }, nextBtn { ">" },
                         rmGo { "Make" }, rmMut { "Mutate" }, rmDice { "New dice" }, fillBtn { "Make fill" }, saveFill { "Save fill" }, clearFill { "Remove" };
        juce::ToggleButton follow { "Follow the browser" }, choke { "Choke" };
        PitchStepper pitchStep;
        juce::OwnedArray<Chip> catChips, modeChips;
        juce::ComboBox presetBox, barsBox, fillType, fillLen, myFills, rmStyle;
        juce::Slider swing, intensity, rmDens, rmRolls, rmAcc, rmVar;
        juce::Rectangle<int> presetLabel, fillLabel, swingLabel, editLabel, rmLabel;
        std::vector<std::pair<juce::Rectangle<int>, juce::String>> sliderLabels;
    };

    /* ======================================================================
       Sampler: any sound from Browse, played whole (Unchopped) or cut into
       slices (Chopped: at the transients or on a grid). Pitch, reverse, tone,
       level, loop, and play it from your DAW's MIDI.
       ====================================================================== */
    class ChopTool : public Tool, private juce::MidiKeyboardState::Listener
    {
    public:
        ChopTool (CrateBridgeProcessor& p, std::function<juce::var()> sel) : Tool (p, std::move (sel))
        {
            addAndMakeVisible (follow);
            follow.setToggleState (true, juce::dontSendNotification);
            follow.setTooltip ("Loads the sound you pick in Browse. Turn off to keep this one");
            addAndMakeVisible (useSel);
            useSel.setTooltip ("Load the sound selected in Browse");
            useSel.onClick = [this] { auto s = selected(); if (s.isObject()) setSound (s, true); };
            addAndMakeVisible (primary (&playBtn));
            playBtn.onClick = [this] { if (proc.currentTag() == tagChop) proc.stopSound(); else { if (pending.isObject()) { auto s = pending; pending = juce::var(); setSound (s, false); } render(); } };
            addAndMakeVisible (pitch);
            pitch.onChange = [this] { rebuild(); afterEdit(); };
            addAndMakeVisible (revBtn);
            revBtn.onClick = [this] { rebuild(); afterEdit(); };
            addAndMakeVisible (loopBtn);
            loopBtn.setTooltip ("Play it round and round (loops always do)");
            loopBtn.onClick = [this] { afterEdit(); };
            addAndMakeVisible (midiBtn);
            midiBtn.setClickingTogglesState (false);
            midiBtn.setTooltip ("Play it from your DAW: Unchopped plays it across the keys (C3 is the original pitch), Chopped puts slice 1 on C3, slice 2 on C#3 ...");
            midiBtn.onClick = [this] { toMidi(); };
            addAndMakeVisible (dragOut);
            dragOut.setTooltip ("Drag what the sampler plays into your DAW as audio");
            initPlayControls();
            // a keyboard to play it right here, like Crate's Sampler
            addAndMakeVisible (keys);
            keys.setAvailableRange (24, 96);
            keys.setLowestVisibleKey (48);
            keys.setKeyWidth (22.0f);
            keys.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, accent);
            keys.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, lilac.withAlpha (0.35f));
            proc.keyState.addListener (this);

            const char* modes[] = { "Unchopped", "Chopped" };
            for (int i = 0; i < 2; ++i)
            {
                auto* c = modeChips.add (new Chip (modes[i]));
                c->onClick = [this, i] { setMode (i); };
                addAndMakeVisible (c);
            }
            modeChips[0]->setToggleState (true, juce::dontSendNotification);
            const char* cutNames[] = { "At transients", "On a grid" };
            for (int i = 0; i < 2; ++i)
            {
                auto* c = cutChips.add (new Chip (cutNames[i]));
                c->onClick = [this, i] { onHits = i == 0; for (int k = 0; k < cutChips.size(); ++k) cutChips[k]->setToggleState (k == i, juce::dontSendNotification); computeCuts(); repaint(); afterEdit(); };
                addChildComponent (c);
            }
            cutChips[0]->setToggleState (true, juce::dontSendNotification);
            addChildComponent (sliceBtn);
            sliceBtn.setTooltip ("How many slices");
            sliceBtn.onClick = [this] { const int old = sliceN; sliceN = sliceN >= 32 ? 4 : sliceN * 2; sliceBtn.setButtonText (juce::String (sliceN) + " slices"); for (auto& s : seq) if (s >= 0) s = juce::jmin (sliceN - 1, s * sliceN / old); computeCuts(); repaint(); afterEdit(); };
            const char* names[] = { "Straight", "Shuffle", "Reverse order", "Stutter", "Half-time", "Glitch", "Skip", "Backspin" };
            for (int i = 0; i < 8; ++i)
            {
                auto* b = presets.add (new Chip (names[i]));
                b->onClick = [this, i] { applyPreset (i); };
                addChildComponent (b);
            }
            setupSlider (tone, 0.0, 1.0, 1.0);
            tone.setTooltip ("Tone: turn down to darken it (a low-pass filter)");
            tone.onDragEnd = [this] { rebuild(); afterEdit(); };
            setupSlider (level, 0.0, 1.0, 0.8);
            level.setTooltip ("Level");
            level.onDragEnd = [this] { afterEdit(); };
            for (auto* s : { &tone, &level }) addAndMakeVisible (*s);
            for (auto* l : { &toneLbl, &levelLbl }) { l->setColour (juce::Label::textColourId, muted); l->setFont (juce::FontOptions (11.0f, juce::Font::bold)); addAndMakeVisible (*l); }
            for (int i = 0; i < 16; ++i) { seq[i] = i; rev[i] = false; }
        }

        bool isFollowing() const { return follow.getToggleState(); }
        // a sound picked in Browse loads here (quietly, unless the sampler is playing)
        void onSelection (const juce::var& s) override
        {
            if (! follow.getToggleState() || ! s.isObject()) return;
            if (sound.isObject() && s.getProperty ("p", "") == sound.getProperty ("p", "")) return;
            if (proc.currentTag() == tagChop || isShowing()) { pending = juce::var(); setSound (s, proc.currentTag() == tagChop); return; }
            pending = s;   // loaded when you open the Sampler (no waiting while you browse)
        }
        void visibilityChanged() override { if (isVisible() && pending.isObject()) { auto s = pending; pending = juce::var(); setSound (s, false); } }
        void sessionKeyChanged() { const int k = keyOffset(); if (k != keySemis && raw.getNumSamples() > 0) { keySemis = k; rebuild(); afterEdit(); } }

        void setSound (const juce::var& s, bool playNow)
        {
            juce::AudioBuffer<float> b;
            if (! proc.readSound (juce::File (s.getProperty ("p", "").toString()), b) || b.getNumSamples() < 64) return;
            sound = s;
            soundName = s.getProperty ("n", "").toString();
            loopSrc = isLoop (s);
            const double sr = proc.renderRate();
            if (! loopSrc && b.getNumSamples() > (int) (20.0 * sr)) b.setSize (b.getNumChannels(), (int) (20.0 * sr), true, false, true);
            raw = std::move (b);
            loopBtn.setToggleState (loopSrc, juce::dontSendNotification);
            loopBtn.setEnabled (! loopSrc);
            keySemis = keyOffset();
            fitBpm = 0.0;
            rebuild();
            resized();
            repaint();
            if (playNow) render();
            if (proc.samplerOwner == tagChop) toMidi (true);
        }

        ~ChopTool() override { proc.keyState.removeListener (this); }
        void paint (juce::Graphics& g) override
        {
            title (g, getLocalBounds(), soundName.isEmpty() ? juce::String ("Sampler") : "Sampler - " + soundName,
                   source.getNumSamples() == 0 ? juce::String ("Pick any sound in Browse and it loads here. Play it whole, pitch it, reverse it, or switch to Chopped to cut it into slices and play them in a new order.") : juce::String());
            midiBtn.setToggleState (proc.samplerOwner == tagChop, juce::dontSendNotification);
            if (source.getNumSamples() == 0) return;
            const auto pads = padArea();
            g.setColour (deep);
            g.fillRoundedRectangle (pads.toFloat(), 8.0f);
            const int n = source.getNumSamples(), w = pads.getWidth();
            for (int x = 0; x < w; ++x)
            {
                const int a = (int) ((juce::int64) x * n / w), b = (int) ((juce::int64) (x + 1) * n / w);
                const float m = source.getMagnitude (0, a, juce::jmax (1, b - a));
                const float h = juce::jmin (1.0f, m) * pads.getHeight() * 0.86f;
                g.setColour ((chopped && sliceAt (a) % 2 ? violet : lilac).withAlpha (0.9f));
                g.fillRect ((float) (pads.getX() + x), pads.getCentreY() - h / 2.0f, 1.0f, h);
            }
            if (playFrac >= 0.0f)
            {
                g.setColour (ink.withAlpha (0.7f));
                g.fillRect ((float) pads.getX() + playFrac * (float) w, (float) pads.getY(), 1.5f, (float) pads.getHeight());
            }
            if (! chopped)
            {   // where notes start, and the loop, drawn on the wave: drag them
                auto mark = [&] (float f, juce::Colour c, const juce::String& t)
                {
                    const float x = (float) pads.getX() + f * (float) w;
                    g.setColour (c);
                    g.fillRect (x - 0.75f, (float) pads.getY(), 1.5f, (float) pads.getHeight());
                    g.fillRoundedRectangle (x - 4.0f, (float) pads.getY(), 8.0f, 8.0f, 2.0f);
                    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
                    g.drawText (t, (int) x + 5, pads.getY() + 1, 50, 12, juce::Justification::left);
                };
                mark (proc.smpStart.load(), ink, "Start");
                if (proc.smpPlay.load() == 2)
                {
                    const float a = proc.smpLoopA.load(), b = proc.smpLoopB.load();
                    g.setColour (gold.withAlpha (0.12f));
                    g.fillRect ((float) pads.getX() + a * (float) w, (float) pads.getY(), (b - a) * (float) w, (float) pads.getHeight());
                    mark (a, gold, "Loop");
                    mark (b, gold, "");
                }
                note (g, keys.getBounds().translated (0, keys.getHeight() + 6).withHeight (32), juce::String (loopSrc ? "A loop, fitted to your DAW's tempo." : "A one-shot.") + " Click the wave to hear it, drag the markers to set where notes start (and the loop). Play it on the keys.");
                return;
            }
            g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
            for (int i = 0; i < sliceN; ++i)
            {
                g.setColour (bg);
                const int px = pads.getX() + (int) ((juce::int64) sStart (i) * w / juce::jmax (1, n));
                if (i) g.fillRect (px, pads.getY(), 1, pads.getHeight());
                g.setColour (muted);
                if (sliceN <= 16) g.drawText (juce::String (i + 1), px + 3, pads.getY() + 2, 20, 12, juce::Justification::left);
            }
            const auto steps = stepArea();
            const float sw = (float) steps.getWidth() / 16.0f;
            for (int i = 0; i < 16; ++i)
            {
                auto cell = juce::Rectangle<float> ((float) steps.getX() + i * sw + 1.5f, (float) steps.getY(), sw - 3.0f, (float) steps.getHeight());
                g.setColour (seq[i] < 0 ? panel : rev[i] ? gold.withAlpha (0.55f) : (seq[i] == i * sliceN / 16 ? panel2 : violet.withAlpha (0.55f)));
                g.fillRoundedRectangle (cell, 5.0f);
                if (playFrac >= 0.0f && (int) (playFrac * 16.0f) == i) { g.setColour (ink.withAlpha (0.5f)); g.drawRoundedRectangle (cell, 5.0f, 1.5f); }
                g.setColour (ink);
                g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
                g.drawText (seq[i] < 0 ? juce::String ("-") : juce::String (seq[i] + 1) + (rev[i] ? "R" : ""), cell.toNearestInt(), juce::Justification::centred);
            }
            note (g, steps.translated (0, steps.getHeight() + 6).withHeight (32), "Click a slice above to hear it. Click a step to step through slices, Shift-click to reverse it, right-click to silence it.");
        }
        void showPlayhead (float f) { if (std::abs (f - playFrac) > 0.004f) { playFrac = f; repaint(); } }
        void resized() override
        {
            auto r = getLocalBounds();
            r.removeFromTop (source.getNumSamples() == 0 ? 62 : 30);
            int y = flow (r, { { &follow, 150 }, { &useSel, 110 }, { &playBtn, 70 }, { &pitch, 124 }, { &revBtn, 86 }, { &loopBtn, 66 }, { &midiBtn, 124 }, { &sketchBtn, 86 }, { &dragOut, 104 } });
            r.setTop (y + 8);
            y = flow (r, { { modeChips[0], modeChips[0]->idealWidth() }, { modeChips[1], modeChips[1]->idealWidth() }, { &toneLbl, 40 }, { &tone, 130 }, { &levelLbl, 44 }, { &level, 120 } }, 28);
            r.setTop (y + 8);
            {   // how MIDI notes play it, like Simpler
                int x = r.getX(); y = r.getY();
                auto put = [&] (juce::Component& c, int w) { if (x + w > r.getRight()) { x = r.getX(); y += 30; } c.setBounds (x, y, w, 26); x += w + 6; };
                put (playMode, 110); put (voicesBox, 96); put (legatoBtn, 80);
                for (int i = 0; i < pcSl.size(); ++i) { put (*pcLb[i], 52); put (*pcSl[i], 86); }
                r.setTop (y + 34);
            }
            for (auto* c : cutChips) c->setVisible (chopped);
            sliceBtn.setVisible (chopped);
            for (auto* b : presets) b->setVisible (chopped);
            if (chopped)
            {
                y = flow (r, { { cutChips[0], cutChips[0]->idealWidth() }, { cutChips[1], cutChips[1]->idealWidth() }, { &sliceBtn, 90 } }, 28);
                r.setTop (y + 8);
                int x = r.getX(); y = r.getY();
                for (auto* b : presets) { const int w = b->idealWidth(); if (x + w > r.getRight()) { x = r.getX(); y += 32; } b->setBounds (x, y, w, 26); x += w + 6; }
                r.setTop (y + 34);
            }
            top = r.getY() + 4;
            keys.setVisible (! chopped && source.getNumSamples() > 0);
            keys.setBounds (0, top + 128, getWidth(), 64);
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (source.getNumSamples() == 0) return;
            const auto pads = padArea(), steps = stepArea();
            markerDrag = -1;
            if (pads.contains (e.getPosition()) && ! chopped)
            {   // grab a marker if the click is near one
                const float f = (float) (e.x - pads.getX()) / (float) juce::jmax (1, pads.getWidth()), tol = 8.0f / (float) juce::jmax (1, pads.getWidth());
                if (std::abs (f - proc.smpStart.load()) < tol) markerDrag = 0;
                else if (proc.smpPlay.load() == 2 && std::abs (f - proc.smpLoopA.load()) < tol) markerDrag = 1;
                else if (proc.smpPlay.load() == 2 && std::abs (f - proc.smpLoopB.load()) < tol) markerDrag = 2;
                if (markerDrag >= 0) return;
            }
            if (pads.contains (e.getPosition()))
            {
                if (! chopped) { proc.playRendered (scaled (source), soundName, false, 0.0); return; }
                const int i = sliceAt ((int) ((juce::int64) (e.x - pads.getX()) * source.getNumSamples() / juce::jmax (1, pads.getWidth())));
                const int sl = sLen (i);
                juce::AudioBuffer<float> one (2, sl);
                one.clear();
                addSegment (one, source, 0, sStart (i), sl, (float) level.getValue());
                proc.playRendered (std::move (one), soundName + " slice " + juce::String (i + 1), false, 0.0);
                return;
            }
            if (chopped && steps.contains (e.getPosition()))
            {
                const int i = juce::jlimit (0, 15, (e.x - steps.getX()) * 16 / juce::jmax (1, steps.getWidth()));
                if (e.mods.isPopupMenu()) seq[i] = seq[i] < 0 ? i * sliceN / 16 : -1;
                else if (e.mods.isShiftDown()) { if (seq[i] >= 0) rev[i] = ! rev[i]; }
                else seq[i] = seq[i] < 0 ? i * sliceN / 16 : (seq[i] + 1) % sliceN;
                repaint();
                render();
            }
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (markerDrag < 0) return;
            const auto pads = padArea();
            const float f = juce::jlimit (0.0f, 1.0f, (float) (e.x - pads.getX()) / (float) juce::jmax (1, pads.getWidth()));
            if (markerDrag == 0) proc.smpStart = juce::jmin (f, 0.95f);
            else if (markerDrag == 1) proc.smpLoopA = juce::jmin (f, proc.smpLoopB.load() - 0.02f);
            else proc.smpLoopB = juce::jmax (f, proc.smpLoopA.load() + 0.02f);
            syncMarkerSliders();
            repaint (pads);
        }
        void mouseUp (const juce::MouseEvent&) override { markerDrag = -1; }
    private:
        juce::Rectangle<int> padArea() const { return { 0, top, getWidth(), 120 }; }
        juce::Rectangle<int> stepArea() const { return { 0, top + 130, getWidth(), 36 }; }
        juce::MidiKeyboardComponent keys { proc.keyState, juce::MidiKeyboardComponent::horizontalKeyboard };
        int markerDrag = -1;   // 0 start, 1 loop start, 2 loop end
        // a note from the on-screen keyboard: make sure the sampler is the one listening
        void handleNoteOn (juce::MidiKeyboardState*, int, int, float) override
        {
            if (! juce::MessageManager::existsAndIsCurrentThread()) return;   // the DAW's notes arrive on the audio thread: nothing to do
            if (proc.samplerOwner != tagChop && source.getNumSamples() > 0) toMidi (true);
        }
        void handleNoteOff (juce::MidiKeyboardState*, int, int, float) override {}
        void syncMarkerSliders()
        {
            if (pcSl.size() >= 8) { pcSl[5]->setValue (proc.smpStart.load(), juce::dontSendNotification); pcSl[6]->setValue (proc.smpLoopA.load(), juce::dontSendNotification); pcSl[7]->setValue (proc.smpLoopB.load(), juce::dontSendNotification); }
        }
        int keyOffset() const
        {
            int root = -1; bool major = false;
            if (! proc.matchKey || ! sound.isObject() || ! proc.sessionKey (root, major)) return 0;
            const int from = mus::keyIndex (sound.getProperty ("key", "").toString().toRawUTF8());
            if (from < 0) return 0;
            return mus::semisToKey (from, (int) sound.getProperty ("m", 0) != 0, (bool) sound.getProperty ("nt", false), root, major);
        }
        void setMode (int m)
        {
            chopped = m == 1;
            for (int k = 0; k < modeChips.size(); ++k) modeChips[k]->setToggleState (k == m, juce::dontSendNotification);
            if (chopped) computeCuts();
            resized();
            repaint();
            afterEdit();
        }
        // after a change: what's playing (and what MIDI plays) catches up
        void afterEdit()
        {
            if (proc.currentTag() == tagChop) render();
            if (proc.samplerOwner == tagChop) toMidi (true);
        }
        juce::AudioBuffer<float> scaled (const juce::AudioBuffer<float>& b) const
        {
            juce::AudioBuffer<float> o;
            o.makeCopyOf (b);
            o.applyGain ((float) level.getValue());
            return o;
        }
        // raw -> fitted to the tempo (loops) -> pitched, reversed, toned: 'source'
        void rebuild()
        {
            if (raw.getNumSamples() == 0) return;
            const double sr = proc.renderRate(), bpm = proc.renderBpm();
            juce::AudioBuffer<float> fit;
            if (loopSrc)
            {
                beats = beatsAt (sound, bpm);
                if (beats <= 0.0) beats = juce::jmax (1.0, std::round (raw.getNumSamples() / sr * bpm / 60.0));
                const int len = (int) std::round (beats * 60.0 / bpm * sr);
                fit.setSize (2, raw.getNumSamples());
                for (int ch = 0; ch < 2; ++ch) fit.copyFrom (ch, 0, raw, juce::jmin (ch, raw.getNumChannels() - 1), 0, raw.getNumSamples());
                // only stretch when the tempo really differs, and keep left and right locked together
                if (std::abs (len - raw.getNumSamples()) > (int) (0.002 * raw.getNumSamples())) mus::stretchBuffer (fit, len, sr, isDrums (sound.getProperty ("i", "").toString()));
                else if (fit.getNumSamples() != len) { juce::AudioBuffer<float> t; resampleTo (fit, len, t); fit = std::move (t); }
                fitBpm = bpm;
            }
            else
            {
                fit.setSize (2, raw.getNumSamples());
                for (int ch = 0; ch < 2; ++ch) fit.copyFrom (ch, 0, raw, juce::jmin (ch, raw.getNumChannels() - 1), 0, raw.getNumSamples());
            }
            const int semis = pitch.value + keySemis;
            if (semis != 0)
            {
                if (loopSrc)
                {   // loops keep their length (and groove); only the pitch moves
                    mus::pitchBuffer (fit, semis, sr);
                }
                else
                {   // one-shots play faster or slower, like a classic sampler
                    juce::AudioBuffer<float> t;
                    resampleTo (fit, juce::jmax (64, (int) (fit.getNumSamples() / std::pow (2.0, semis / 12.0))), t);
                    fit = std::move (t);
                }
            }
            if (revBtn.getToggleState()) fit.reverse (0, fit.getNumSamples());
            const double tv = tone.getValue();
            if (tv < 0.98)
            {   // two one-pole low-passes: gentle and click-free
                const double fc = 150.0 * std::pow (120.0, tv), a = 1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi * fc / sr);
                for (int ch = 0; ch < 2; ++ch)
                {
                    float* x = fit.getWritePointer (ch);
                    double s1 = x[0], s2 = x[0];
                    for (int i = 0; i < fit.getNumSamples(); ++i) { s1 += a * (x[i] - s1); s2 += a * (s1 - s2); x[i] = (float) s2; }
                }
            }
            source = std::move (fit);
            computeCuts();
        }
        void applyPreset (int k)
        {
            juce::Random rnd;
            for (int i = 0; i < 16; ++i)
            {
                const int straight = i * sliceN / 16;
                rev[i] = false;
                switch (k)
                {
                    case 1: seq[i] = rnd.nextInt (sliceN); break;
                    case 2: seq[i] = (15 - i) * sliceN / 16; break;
                    case 3: seq[i] = (i % 4 < 2) ? (i / 4) * 4 * sliceN / 16 : straight; break;
                    case 4: seq[i] = (i / 2) * sliceN / 16; break;
                    case 5: seq[i] = rnd.nextFloat() < 0.4f ? rnd.nextInt (sliceN) : straight; rev[i] = rnd.nextFloat() < 0.2f; if (rnd.nextFloat() < 0.12f) seq[i] = -1; break;
                    case 6: seq[i] = (i % 4 == 3) ? -1 : straight; break;
                    case 7: seq[i] = straight; rev[i] = i >= 12; break;
                    default: seq[i] = straight;
                }
            }
            if (k == 1 || k == 5) { seq[0] = 0; rev[0] = false; }
            repaint();
            render();
        }
    public:
        void render()
        {
            if (raw.getNumSamples() == 0) return;
            if (loopSrc && std::abs (proc.renderBpm() - fitBpm) > 0.01) rebuild();   // the DAW's tempo moved
            if (source.getNumSamples() == 0) return;
            const double sr = proc.renderRate(), bpm = proc.renderBpm();
            const int n = source.getNumSamples();
            const bool loop = loopSrc || loopBtn.getToggleState() || chopped;
            const double bts = loopSrc ? beats : n / sr * bpm / 60.0;
            juce::AudioBuffer<float> out;
            if (! chopped) out = scaled (source);
            else
            {
                const int st = n / 16;
                out.setSize (2, n);
                out.clear();
                for (int i = 0; i < 16; ++i)
                {
                    if (seq[i] < 0) continue;
                    int len = st;
                    for (int j = i + 1; j < 16 && seq[j] < 0; ++j) len += st;   // a slice rings on through silent steps
                    len = juce::jmin (len, rev[i] ? sLen (seq[i]) : n - sStart (seq[i]));
                    addSegment (out, source, i * st, sStart (seq[i]), len, (float) level.getValue(), rev[i]);
                }
                limit (out);
            }
            last.name = soundName + (chopped ? " chop" : "");
            last.audio.makeCopyOf (out);
            last.beats = bts;
            last.bpm = bpm;
            last.colour = violet;
            proc.playRendered (std::move (out), last.name, loop, bts, tagChop);
        }
    private:
        juce::File audioFile()
        {
            if (last.audio.getNumSamples() == 0) render();
            if (last.audio.getNumSamples() == 0) return {};
            auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Crate Exports").getChildFile ("Bridge");
            dir.createDirectory();
            auto f = dir.getNonexistentChildFile (juce::File::createLegalFileName (last.name + " " + juce::String ((int) std::round (last.bpm)) + " BPM"), ".wav", false);
            // exactly what plays: same samples, the plugin's volume and effects printed in, 32-bit float so nothing is lost
            juce::AudioBuffer<float> b;
            b.makeCopyOf (last.audio);
            // a loop at whole beats is tagged with its tempo; anything else goes out as a one-shot, so the DAW doesn't warp (and smear) it
            const bool wholeBeats = loopSrc && last.beats > 0.0 && std::abs (last.beats - std::round (last.beats)) < 0.01;
            proc.printAudio (b, wholeBeats);
            return adg::writeWav (f, b, proc.renderRate(), wholeBeats ? last.beats : 0.0, last.bpm, ! wholeBeats) ? f : juce::File();
        }
        void toMidi (bool refresh = false)
        {
            if (! refresh && proc.samplerOwner == tagChop) { proc.samplerOwner = 0; auto s = selected(); if (s.isObject()) proc.samplerFromSound (s); repaint(); return; }
            if (source.getNumSamples() == 0) return;
            CrateSampler::Ptr s = new CrateSampler();
            const float g = (float) level.getValue();
            if (! chopped)
            {
                s->mode = CrateSampler::Chromatic;
                s->name = soundName;
                s->root = 60;
                auto* b = s->zones.add (new juce::AudioBuffer<float>());
                b->makeCopyOf (source);
                b->applyGain (g);
            }
            else
            {
                s->mode = CrateSampler::Slices;
                s->name = soundName + " slices";
                for (int i = 0; i < sliceN; ++i)
                {
                    const int sl = sLen (i);
                    auto* b = s->zones.add (new juce::AudioBuffer<float> (2, sl));
                    b->clear();
                    addSegment (*b, source, 0, sStart (i), sl, g);
                }
            }
            proc.setSampler (s, tagChop);
            repaint();
        }
        juce::AudioBuffer<float> raw, source;
        juce::var sound, pending;
        juce::String soundName;
        double beats = 4.0, fitBpm = 0.0;
        bool loopSrc = false, chopped = false, onHits = true;
        int seq[16];
        bool rev[16];
        int sliceN = 16, top = 200, keySemis = 0;
        float playFrac = -1.0f;
        juce::Array<int> cuts;   // where each slice starts
        int sStart (int i) const { return i >= 0 && i < cuts.size() ? cuts[i] : 0; }
        int sLen (int i) const { const int n = source.getNumSamples(); return juce::jmax (64, (i + 1 < cuts.size() ? cuts[i + 1] : n) - sStart (i)); }
        int sliceAt (int sample) const { int k = 0; for (int i = 0; i < cuts.size(); ++i) if (cuts[i] <= sample) k = i; return k; }
        // equal slices, or cuts on the strongest hits (energy jumps), as many as there are slices
        void computeCuts()
        {
            cuts.clear();
            const int n = source.getNumSamples();
            if (n <= 0) return;
            if (onHits)
            {
                const int hop = 256, frames = n / hop;
                std::vector<float> en ((size_t) juce::jmax (1, frames)), flux ((size_t) juce::jmax (1, frames));
                for (int f = 0; f < frames; ++f) { float e = 0; for (int c = 0; c < 2; ++c) { const float* x = source.getReadPointer (c) + f * hop; for (int i = 0; i < hop; ++i) e += x[i] * x[i]; } en[(size_t) f] = std::log (1e-6f + e); }
                for (int f = 1; f < frames; ++f) flux[(size_t) f] = juce::jmax (0.0f, en[(size_t) f] - en[(size_t) f - 1]);
                const int minGap = juce::jmax (2, frames / (sliceN * 3));
                std::vector<std::pair<float, int>> peaks;
                for (int f = 1; f + 1 < frames; ++f) if (flux[(size_t) f] > 0.5f && flux[(size_t) f] >= flux[(size_t) f - 1] && flux[(size_t) f] >= flux[(size_t) f + 1]) peaks.push_back ({ flux[(size_t) f], f });
                std::sort (peaks.begin(), peaks.end(), [] (const std::pair<float, int>& a, const std::pair<float, int>& b) { return a.first > b.first; });
                juce::Array<int> picked;
                picked.add (0);
                for (auto& p : peaks)
                {
                    if (picked.size() >= sliceN) break;
                    bool ok = true;
                    for (int q : picked) if (std::abs (q - p.second) < minGap) { ok = false; break; }
                    if (ok) picked.add (p.second);
                }
                picked.sort();
                for (int f : picked) cuts.add (juce::jmax (0, f * hop - hop / 2));
                if (cuts.size() > 0) cuts.set (0, 0);
                // too few hits found: fill in with equal cuts
                for (int i = 0; cuts.size() < sliceN && i < sliceN; ++i) { const int c2 = (int) ((juce::int64) i * n / sliceN); bool near = false; for (int q : cuts) if (std::abs (q - c2) < n / (sliceN * 4)) near = true; if (! near) cuts.add (c2); }
                cuts.sort();
            }
            else
                for (int i = 0; i < sliceN; ++i) cuts.add ((int) ((juce::int64) i * n / sliceN));
        }
        juce::ToggleButton follow { "Follow the browser" }, revBtn { "Reverse" }, loopBtn { "Loop" };
        juce::TextButton useSel { "Use selected" }, playBtn { "Play" }, sliceBtn { "16 slices" }, midiBtn { "Play from MIDI" };
        PitchStepper pitch;
        juce::Slider tone, level;
        // Simpler-style note playback: one-shot / gate / loop, envelope, voices and glide (stored in the processor)
        juce::ComboBox playMode, voicesBox;
        juce::ToggleButton legatoBtn { "Legato" };
        juce::OwnedArray<juce::Slider> pcSl;
        juce::OwnedArray<juce::Label> pcLb;
        void initPlayControls()
        {
            addAndMakeVisible (playMode);
            playMode.addItem ("One-shot", 1); playMode.addItem ("Gate", 2); playMode.addItem ("Loop", 3);
            playMode.setSelectedId (proc.smpPlay.load() + 1, juce::dontSendNotification);
            playMode.setTooltip ("One-shot: each note plays the whole sound. Gate: it stops when you let go. Loop: it loops between Loop start and Loop end while held");
            playMode.onChange = [this] { proc.smpPlay = playMode.getSelectedId() - 1; repaint(); };
            addAndMakeVisible (voicesBox);
            const int vs[] = { 1, 2, 4, 6, 8, 16 };
            for (int v : vs) voicesBox.addItem (v == 1 ? juce::String ("Mono") : juce::String (v) + " voices", v);
            voicesBox.setSelectedId (proc.smpVoices.load(), juce::dontSendNotification);
            voicesBox.setTooltip ("How many notes can sound at once. Mono plays one at a time and can glide");
            voicesBox.onChange = [this] { proc.smpVoices = voicesBox.getSelectedId(); };
            addAndMakeVisible (legatoBtn);
            legatoBtn.setToggleState (proc.smpLegato.load(), juce::dontSendNotification);
            legatoBtn.setTooltip ("In Mono: a new note slides from the held one without restarting the sound");
            legatoBtn.onClick = [this] { proc.smpLegato = legatoBtn.getToggleState(); };
            struct D { const char* n; std::atomic<float>* a; double lo, hi; const char* tip; };
            const D ds[] = { { "Attack", &proc.smpA, 0.001, 2.0, "Fade-in time" }, { "Decay", &proc.smpD, 0.005, 4.0, "Time to fall to Sustain" }, { "Sustain", &proc.smpS, 0.0, 1.0, "Level while held" },
                             { "Release", &proc.smpR, 0.01, 4.0, "Fade-out after you let go" }, { "Glide", &proc.smpGlide, 0.0, 1.0, "Portamento: time to slide between notes (Mono)" },
                             { "Start", &proc.smpStart, 0.0, 0.95, "Where in the sound a note starts" }, { "Loop A", &proc.smpLoopA, 0.0, 0.98, "Loop start (Loop mode)" }, { "Loop B", &proc.smpLoopB, 0.02, 1.0, "Loop end (Loop mode)" } };
            for (const auto& d : ds)
            {
                auto* l = pcLb.add (new juce::Label ({}, d.n));
                l->setFont (juce::FontOptions (11.0f, juce::Font::bold));
                l->setColour (juce::Label::textColourId, muted);
                addAndMakeVisible (l);
                auto* s = pcSl.add (new juce::Slider());
                setupSlider (*s, d.lo, d.hi, d.a->load());
                s->setRange (d.lo, d.hi, 0.0);
                if (d.hi > 1.5) s->setSkewFactorFromMidPoint (0.25);
                s->setTooltip (d.tip);
                auto* at = d.a;
                s->onValueChange = [this, s, at] { *at = (float) s->getValue(); repaint(); };
                addAndMakeVisible (s);
            }
        }
        juce::Label toneLbl { {}, "TONE" }, levelLbl { {}, "LEVEL" };
        juce::OwnedArray<Chip> modeChips, cutChips, presets;
        DragOut dragOut { "Drag audio", [this] { return audioFile(); } };
    };

    /* ======================================================================
       Stack: up to eight layers in time and in key, like Crate's Stack tab:
       33 genre styles, energy, variation, locks, mute/solo, cycling and generators
       ====================================================================== */
    class StackTool : public Tool
    {
    public:
        StackTool (CrateBridgeProcessor& p, std::function<juce::var()> sel) : Tool (p, std::move (sel))
        {
            addAndMakeVisible (primary (&buildBtn));
            buildBtn.setTooltip ("Build a stack in the chosen genre. Locked layers stay");
            buildBtn.onClick = [this] { build (juce::var()); };
            addAndMakeVisible (buildSel);
            buildSel.setTooltip ("Build around the sound selected in Browse");
            buildSel.onClick = [this] { auto s = selected(); if (s.isObject()) build (s); };
            addAndMakeVisible (addSel);
            addSel.onClick = [this] { auto s = selected(); if (s.isObject() && ! s.getProperty ("mi", false)) addLayer (s); };
            addAndMakeVisible (playBtn);
            playBtn.onClick = [this] { if (proc.currentTag() == tagStack) proc.stopSound(); else render(); };
            addAndMakeVisible (clearBtn);
            clearBtn.onClick = [this] { layers.clear(); rebuildRows(); proc.stopSound(); };

            addAndMakeVisible (genreBox);
            genreBox.addItem ("Any genre", 1);
            int n = 0;
            auto* st = styles::all (n);
            for (int i = 0; i < n; ++i) genreBox.addItem (st[i].name, i + 2);
            genreBox.setSelectedId (1, juce::dontSendNotification);
            genreBox.onChange = [this] { repaint(); };
            addAndMakeVisible (dragMix);
            dragMix.setTooltip ("Drag the whole stack into your DAW as one file, with the plugin's effects printed in");
            addAndMakeVisible (dragStems);
            dragStems.setTooltip ("Drag every layer into your DAW as its own file. In Live, hold Cmd (Ctrl) as you drop to put each on its own track");
            addAndMakeVisible (layersBox);
            for (int i = 3; i <= 8; ++i) layersBox.addItem (juce::String (i) + " layers", i);
            layersBox.setSelectedId (6, juce::dontSendNotification);
            const char* en[] = { "Chill", "Normal", "Hype" };
            for (int i = 0; i < 3; ++i) { auto* c = energy.add (new Chip (en[i])); c->onClick = [this, i] { setSeg (energy, i); }; addAndMakeVisible (c); }
            const char* va[] = { "Best match", "Balanced", "Surprise me" };
            for (int i = 0; i < 3; ++i) { auto* c = variation.add (new Chip (va[i])); c->onClick = [this, i] { setSeg (variation, i); }; addAndMakeVisible (c); }
            setSeg (energy, 1); setSeg (variation, 1);
            for (auto* name : { "Drums", "Percussion", "Bass", "Keys", "Synth", "Pads", "Strings", "Horns", "Vox", "FX" })
            {
                auto* c = instAdd.add (new Chip (juce::String ("+ ") + name, instColour (name)));
                const juce::String inst (name);
                c->onClick = [this, inst] { auto s = pickFor (inst, true); if (s.isObject()) addLayer (s); };
                addAndMakeVisible (c);
            }
            const char* gn[] = { "+ Chords", "+ Bass line", "+ Melody" };
            for (int i = 0; i < 3; ++i) { auto* c = genAdd.add (new Chip (gn[i], i == 0 ? gold : i == 1 ? violet : cyan)); c->onClick = [this, i] { addGen (i); }; addAndMakeVisible (c); }
        }

        void paint (juce::Graphics& g) override
        {
            title (g, getLocalBounds(), "Stack - " + juce::String (layers.size()) + " of 8 layers");
            label (g, optLabel, "Genre and feel");
            label (g, addLabel, "Add a part");
            if (const auto* st = style())
                note (g, styleNote, juce::String (st->name) + " - " + juce::String (st->lo) + "-" + juce::String (st->hi) + " BPM - " + st->note + " - usually " + juce::String (st->roles).replace (",", ", ").toLowerCase());
            if (layers.isEmpty()) note (g, rowArea (0).withHeight (60), "Pick a genre and press Build, or build around the sound selected in Browse. Use < > on a layer to cycle through other sounds of that kind, and the lock to keep it when you build again.");
            for (int i = 0; i < layers.size(); ++i)
            {
                auto row = rowArea (i);
                auto* L = layers[i];
                const bool dim = L->mute_ || (anySolo() && ! L->solo_);
                g.setColour (panel);
                g.fillRoundedRectangle (row.withHeight (roomy() ? 68 : 42).toFloat(), 10.0f);
                const juce::Colour c = L->gen >= 0 ? (L->gen == 0 ? gold : L->gen == 1 ? violet : cyan) : instColour (L->inst);
                g.setColour (c.withAlpha (dim ? 0.35f : 1.0f));
                g.fillRoundedRectangle ((float) row.getX() + 6.0f, (float) row.getY() + 8.0f, 4.0f, (float) row.getHeight() - 16.0f, 2.0f);
                auto t = row.withTrimmedLeft (18).withWidth (juce::jmax (80, row.getWidth() - 330));
                g.setColour (dim ? muted : ink);
                g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
                g.drawFittedText (L->name, t.removeFromTop (row.getHeight() / 2).withTrimmedTop (4), juce::Justification::bottomLeft, 1);
                g.setColour (muted);
                g.setFont (juce::FontOptions (11.0f));
                juce::String sub = L->gen >= 0 ? L->detail : L->inst + (L->loop ? " loop" : " one-shot") + (L->sound.getProperty ("g", "").toString().isNotEmpty() ? " - " + L->sound.getProperty ("g", "").toString() : juce::String());
                if (L->of > 0) sub << "  -  " << L->at << " of " << L->of;
                g.drawFittedText (sub, t, juce::Justification::topLeft, 1);
                if (! roomy()) continue;
                const auto chip = [&] (juce::Rectangle<int> b, const juce::String& text, juce::Colour col)
                {
                    g.setColour (panel2); g.fillRoundedRectangle (b.toFloat(), 6.0f);
                    g.setColour (dim ? muted : col); g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
                    g.drawFittedText (text, b.reduced (8, 0), juce::Justification::centredLeft, 1);
                };
                chip (turnArea (i), L->turn == 1 ? "Call: bars 1-2" : L->turn == 2 ? "Answer: bars 3-4" : "Always on", L->turn == 1 ? gold : L->turn == 2 ? cyan : muted);
                if (! patArea (i).isEmpty()) chip (patArea (i), L->pat.empty() ? juce::String ("Once a bar") : L->patName, L->pat.empty() ? muted : ink);
                const auto sa = stepArea (i);
                for (int k = 0; k < (int) L->pat.size() && ! sa.isEmpty(); ++k)
                {
                    const float w = (float) sa.getWidth() / (float) L->pat.size(), v = L->pat[(size_t) k].v;
                    juce::Rectangle<float> cell ((float) sa.getX() + k * w + 0.75f, (float) sa.getY(), w - 1.5f, (float) sa.getHeight());
                    g.setColour (k % 4 == 0 ? panel2 : panel2.withAlpha (0.55f)); g.fillRoundedRectangle (cell, 2.5f);
                    if (v > 0.0f) { g.setColour (c.withAlpha (dim ? 0.4f : 1.0f)); g.fillRoundedRectangle (cell.withTrimmedTop (cell.getHeight() * (1.0f - v)), 2.5f); }
                }
            }
        }

        void resized() override
        {
            auto r = getLocalBounds();
            r.removeFromTop (30);
            int y = flow (r, { { &buildBtn, 80 }, { &buildSel, 150 }, { &addSel, 110 }, { &playBtn, 70 }, { &clearBtn, 66 }, { &sketchBtn, 86 }, { &dragMix, 110 }, { &dragStems, 100 } });
            r.setTop (y + 10);
            optLabel = r.removeFromTop (16);
            r.removeFromTop (4);
            y = flow (r, { { &genreBox, 160 }, { &layersBox, 100 } });
            int x = r.getX(); y += 6;
            auto place = [&] (juce::OwnedArray<Chip>& cs, int gap)
            {
                for (auto* c : cs) { const int w = c->idealWidth(); if (x + w > r.getRight()) { x = r.getX(); y += 32; } c->setBounds (x, y, w, 26); x += w + 2; }
                x += gap;
            };
            place (energy, 12);
            place (variation, 0);
            styleNote = { r.getX(), y + 32, r.getWidth(), 32 };
            r.setTop (y + 66);
            addLabel = r.removeFromTop (16);
            r.removeFromTop (4);
            x = r.getX(); y = r.getY();
            place (instAdd, 4);
            place (genAdd, 0);
            rowsTop = y + 40;
            for (int i = 0; i < layers.size(); ++i)
            {
                auto rr = rowArea (i).reduced (6, 8);
                auto* L = layers[i];
                L->remove.setBounds (rr.removeFromRight (28)); rr.removeFromRight (4);
                L->vol.setBounds (rr.removeFromRight (juce::jmin (110, rr.getWidth() / 5))); rr.removeFromRight (6);
                L->solo.setBounds (rr.removeFromRight (28)); rr.removeFromRight (3);
                L->mute.setBounds (rr.removeFromRight (28)); rr.removeFromRight (3);
                L->lock.setBounds (rr.removeFromRight (44)); rr.removeFromRight (3);
                L->tmBtn.setBounds (rr.removeFromRight (36)); rr.removeFromRight (6);
                L->next.setBounds (rr.removeFromRight (28)); rr.removeFromRight (3);
                L->prev.setBounds (rr.removeFromRight (28));
            }
        }

    private:
        struct Layer
        {
            juce::var sound; juce::String name, inst, detail; juce::AudioBuffer<float> audio;
            bool loop = false, ready = false, mute_ = false, solo_ = false, locked = false; double beats = 0.0, genBpm = 0.0; int at = 0, of = 0;
            double tm = 1.0;   // 0.5 half time (twice as long, same pitch), 2 double time
            juce::AudioBuffer<float> fit; int fitLen = -1, fitSemis = 99;   // stretched to the tempo and key, kept until those change
            int gen = -1; juce::uint32 seed = 1;   // generators: 0 chords, 1 bass, 2 melody
            struct Step { float v = 0.0f; int pitch = 0, roll = 1, chance = 100; };
            std::vector<Step> pat; juce::String patName, patCat; float patSwing = 0.0f; bool patCut = true;   // a one-shot's rhythm (empty: once a bar)
            int turn = 0;   // call and response: 0 always, 1 calls, 2 answers
            juce::Slider vol; juce::TextButton remove { "x" }, prev { "<" }, next { ">" }, mute { "M" }, solo { "S" }, lock { "Lock" }, tmBtn { "1x" };
        };
        // rows show their pattern and turn when there is room for it
        bool roomy() const { return rowsTop + layers.size() * 72 <= getHeight(); }
        juce::Rectangle<int> rowArea (int i) const { return { 0, rowsTop + i * (roomy() ? 72 : 48), getWidth(), 42 }; }
        juce::Rectangle<int> extraArea (int i) const { return roomy() ? juce::Rectangle<int> (18, rowsTop + i * 72 + 40, getWidth() - 26, 22) : juce::Rectangle<int>(); }
        juce::Rectangle<int> turnArea (int i) const { return extraArea (i).withWidth (extraArea (i).isEmpty() ? 0 : 118); }
        juce::Rectangle<int> patArea (int i) const { auto e = extraArea (i); return e.isEmpty() || layers[i]->loop ? juce::Rectangle<int>() : e.withTrimmedLeft (124).withWidth (170); }
        juce::Rectangle<int> stepArea (int i) const { auto e = extraArea (i); return e.isEmpty() || layers[i]->loop || layers[i]->pat.empty() ? juce::Rectangle<int>() : e.withTrimmedLeft (300); }
        static constexpr int turnBars = 2;

        // what a one-shot is for, so its rhythm makes sense in the stack
        juce::String shotKind (const Layer& L) const
        {
            const auto sub = L.sound.getProperty ("s", "").toString(), all = sub + " " + L.name;
            const double secs = L.audio.getNumSamples() / proc.renderRate(), bar = 240.0 / proc.renderBpm();
            auto has = [&] (const char* re, const juce::String& t) { return std::regex_search (t.toStdString(), std::regex (re, std::regex::icase)); };
            if (has ("808", sub)) return "Bass lines";
            if (has ("riser|uplift|reverse", all)) return "rise";
            if (has ("crash|impact|sub drop|downlifter|explo", all)) return "one";
            if (has ("hat|cymbal|ride", all)) return "Hats";
            if (has ("kick", all)) return "Kicks";
            if (has ("snare|clap", all)) return "Snares & claps";
            if (has ("shaker|tamb", all)) return "Shakers";
            if (L.inst == "Percussion" || L.inst == "Drums") return "Percussion";
            if (L.inst == "Bass") return "Bass lines";
            if (L.inst == "Vox") return secs > bar * 0.75 ? "hold" : "Vocal chops";
            if (L.inst == "Pads" || L.inst == "Atmosphere") return secs < bar * 0.3 ? "Stabs & chords" : "hold";
            if (L.inst == "FX" || L.inst == "Foley") return secs > bar * 0.75 ? "hold" : "one";
            if (secs > bar * 0.8) return "hold";
            return has ("arp|pluck|bell|lead", all) ? "Melodic" : "Stabs & chords";
        }
        static void usePreset (Layer& L, const presets::Preset& p)
        {
            const int n = juce::jlimit (1, 64, (int) std::strlen (p.steps)), rl = (int) std::strlen (p.rolls), cl = (int) std::strlen (p.chance);
            juce::Array<int> pl;
            for (auto& t : juce::StringArray::fromTokens (p.pitch, ",", "")) if (t.trim().isNotEmpty()) pl.add (t.getIntValue());
            L.pat.assign ((size_t) n, Layer::Step());
            int k = 0;
            for (int i = 0; i < n; ++i)
            {
                auto& st = L.pat[(size_t) i];
                const char c = p.steps[i];
                st.v = c == 'X' ? 1.0f : c == 'x' ? 0.9f : c == 'o' ? 0.6f : c == 'g' ? 0.32f : 0.0f;
                if (st.v <= 0.0f) continue;
                if (i < rl && p.rolls[i] >= '2' && p.rolls[i] <= '9') st.roll = p.rolls[i] - '0';
                if (i < cl && p.chance[i] >= 'a' && p.chance[i] <= 'd') st.chance = 100 - 25 * (p.chance[i] - 'a');
                if (! pl.isEmpty()) st.pitch = pl[k++ % pl.size()];
            }
            L.patName = p.name; L.patCat = p.cat; L.patSwing = p.swing;
            L.patCut = L.patCat != "Percussion" && L.patCat != "Stabs & chords" && L.patCat != "Held & placed";
        }
        // picks a rhythm for the sound, the genre and what the other one-shots already play. Press again for another
        void fitPattern (Layer& L, bool another)
        {
            if (L.loop || L.gen >= 0) return;
            const auto kind = shotKind (L);
            const double secs = L.audio.getNumSamples() / proc.renderRate(), bar = 240.0 / proc.renderBpm();
            if (! another && (kind == "hold" || kind == "one" || kind == "rise"))
            {
                const int n = kind == "hold" ? (secs <= bar * 1.15 ? 16 : secs <= bar * 2.3 ? 32 : 64) : kind == "one" && secs <= bar * 1.6 ? 32 : 64;
                L.pat.assign ((size_t) n, Layer::Step());
                const int at = kind == "rise" ? juce::jlimit (0, n - 1, n - juce::jmax (1, (int) std::lround (secs / (bar / 16.0)))) : 0;
                L.pat[(size_t) at].v = 1.0f;
                L.patName = kind == "rise" ? "Rises into the loop" : kind == "hold" ? "Held" : "Hit on the one";
                L.patCat = "Held & placed"; L.patSwing = 0.0f; L.patCut = false;
                return;
            }
            const auto cat = kind == "hold" || kind == "one" || kind == "rise" ? juce::String ("Stabs & chords") : kind;
            const auto* st = style();
            const auto gn = (st != nullptr ? juce::String (st->name) + " " + st->related : juce::String()).toLowerCase();
            static const char* words[][2] = { { "trap|rage", "trap|hip|drill|rage|future" }, { "drill", "drill" }, { "jump up", "jump up" }, { "neuro", "neuro" }, { "dnb|jungle|amen", "drum & bass|jungle|dnb" },
                { "garage|2-step|ukg", "garage|drum & bass|house" }, { "house|disco", "house|disco|dance|amapiano|edm" }, { "techno|rumble", "techno|trance" }, { "afro|conga", "afro|amapiano|dancehall" }, { "jersey|footwork", "jersey|club|footwork" },
                { "baile|dembow|reggaeton", "baile|reggaeton|dancehall|latin" }, { "lo-?fi|boom bap|soul|gospel", "lo-?fi|boom|hip|soul|r&b|gospel|jazz" }, { "half.?time", "dubstep|trap|hip|bass|r&b|phonk" }, { "phonk|cowbell", "phonk|trap" } };
            float busy[32] {};
            for (auto* o : layers) if (o != &L && ! o->pat.empty()) for (int i = 0; i < 32; ++i) busy[i] = juce::jmax (busy[i], o->pat[(size_t) i % o->pat.size()].v);
            int n = 0; const auto* all = presets::all (n);
            auto& R = juce::Random::getSystemRandom();
            std::vector<std::pair<float, int>> c;
            for (int i = 0; i < n; ++i)
            {
                if (cat != all[i].cat || (another && L.patName == all[i].name)) continue;
                const std::string nm (all[i].name);
                float sc = R.nextFloat() * 0.4f, tot = 0.0f, gap = 0.0f;
                if (st != nullptr && std::regex_search (nm, std::regex (st->pat, std::regex::icase))) sc += 0.9f;
                if (gn.isNotEmpty()) for (auto& w : words) if (std::regex_search (nm, std::regex (w[0], std::regex::icase))) sc += std::regex_search (gn.toStdString(), std::regex (w[1], std::regex::icase)) ? 0.7f : -1.3f;
                const int len = (int) std::strlen (all[i].steps);
                for (int k = 0; k < 32; ++k) { const float v = all[i].steps[k % len] == '.' ? 0.0f : 1.0f; tot += v; gap += v * (1.0f - busy[k]); }
                if (tot > 0.0f && cat != "Kicks" && cat != "Snares & claps") sc += gap / tot;
                c.push_back ({ sc, i });
            }
            if (c.empty()) return;
            std::sort (c.begin(), c.end(), [] (const std::pair<float, int>& a, const std::pair<float, int>& b) { return a.first > b.first; });
            usePreset (L, all[c[(size_t) (another ? R.nextInt (juce::jmin (4, (int) c.size())) : 0)].second]);
        }
        void patMenu (int i)
        {
            auto* L = layers[i];
            juce::PopupMenu m;
            if (! L->loop && L->gen < 0)
            {
                m.addSectionHeader ("Pattern");
                m.addItem (1, "Fit to the stack");
                m.addItem (2, "Play once a bar", true, L->pat.empty());
                int n = 0, nc = 0; const auto* all = presets::all (n); auto* cats = presets::categories (nc);
                for (int c = 0; c < nc; ++c) { juce::PopupMenu sub; for (int k = 0; k < n; ++k) if (juce::String (all[k].cat) == cats[c]) sub.addItem (1000 + k, all[k].name, true, L->patName == all[k].name); m.addSubMenu (cats[c], sub); }
            }
            m.addSectionHeader ("Call and response");
            m.addItem (10, "Plays all the time", true, L->turn == 0);
            m.addItem (11, "It calls: bars 1-2", true, L->turn == 1);
            m.addItem (12, "It answers: bars 3-4", true, L->turn == 2);
            m.addItem (13, "Find an answer for it", L->gen < 0);
            juce::Component::SafePointer<StackTool> self (this);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (roomy() ? extraArea (i) : rowArea (i))), [self, L] (int r)
            {
                if (self == nullptr || r == 0 || ! self->layers.contains (L)) return;
                if (r == 1) self->fitPattern (*L, ! L->pat.empty());
                else if (r == 2) { L->pat.clear(); L->patName = {}; }
                else if (r >= 1000) { int n = 0; const auto* all = presets::all (n); if (r - 1000 < n) usePreset (*L, all[r - 1000]); }
                else if (r >= 10 && r <= 12) L->turn = r - 10;
                else if (r == 13) self->findAnswer (L);
                self->repaint(); self->render();
            });
        }
        // the best partner for a phrase: same instrument, key and pack, a different sound
        bool findAnswer (Layer* L)
        {
            const auto* lib = librarySounds (proc);
            if (lib == nullptr) return false;
            auto dir = [] (const juce::String& p) { return p.replaceCharacter ('\\', '/').upToLastOccurrenceOf ("/", false, false); };
            const auto key = L->sound.getProperty ("key", "").toString(), path = L->sound.getProperty ("p", "").toString(), sub = L->sound.getProperty ("s", "").toString();
            const double bpm = (double) L->sound.getProperty ("b", 0.0);
            std::vector<std::pair<float, int>> c;
            for (int i = 0; i < lib->size(); ++i)
            {
                const auto& s = lib->getReference (i);
                if (s.getProperty ("i", "").toString() != L->inst || isLoop (s) != L->loop || (bool) s.getProperty ("mi", false) || used (s)) continue;
                float sc = juce::Random::getSystemRandom().nextFloat() * 0.5f;
                if (dir (s.getProperty ("p", "").toString()) == dir (path)) sc += 1.5f;
                if (key.isNotEmpty() && s.getProperty ("key", "").toString() == key) sc += 1.2f;
                const double b = (double) s.getProperty ("b", 0.0);
                if (bpm > 0.0 && b > 0.0) sc += std::abs (std::log2 (b / bpm)) < 0.05 ? 1.0f : -1.0f;
                if (s.getProperty ("s", "").toString() != sub) sc += 0.4f;
                if (s.getProperty ("g", "").toString() == L->sound.getProperty ("g", "").toString()) sc += 0.7f;
                if (std::regex_search (s.getProperty ("n", "").toString().toStdString(), std::regex ("response|answer|reply", std::regex::icase))) sc += 1.5f;
                c.push_back ({ sc, i });
            }
            if (c.empty()) return false;
            std::sort (c.begin(), c.end(), [] (const std::pair<float, int>& a, const std::pair<float, int>& b) { return a.first > b.first; });
            auto* N = new Layer();
            if (! load (*N, lib->getReference (c[0].second))) { delete N; return false; }
            for (int i = layers.size(); --i >= 0;) if (layers[i] != L && layers[i]->turn != 0 && ! layers[i]->locked) layers.remove (i);
            if (layers.size() >= 8) { delete N; return false; }
            fitPattern (*N, false);
            L->turn = 1; N->turn = 2;
            layers.insert (layers.indexOf (L) + 1, N);
            countCandidates (*N);
            rebuildRows();
            return true;
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            for (int i = 0; i < layers.size(); ++i)
            {
                if (e.mods.isPopupMenu() && (rowArea (i).contains (e.getPosition()) || extraArea (i).contains (e.getPosition()))) { patMenu (i); return; }
                const auto sa = stepArea (i);
                if (sa.contains (e.getPosition()))
                {
                    auto& P = layers[i]->pat;
                    const int k = juce::jlimit (0, (int) P.size() - 1, (e.x - sa.getX()) * (int) P.size() / juce::jmax (1, sa.getWidth()));
                    P[(size_t) k].v = P[(size_t) k].v > 0.0f ? 0.0f : 0.9f;
                    if (! layers[i]->patName.endsWith ("(edited)")) layers[i]->patName << " (edited)";
                    repaint(); render(); return;
                }
                if (turnArea (i).contains (e.getPosition()) || patArea (i).contains (e.getPosition())) { patMenu (i); return; }
            }
        }
        bool anySolo() const { for (auto* L : layers) if (L->solo_) return true; return false; }
        static void setSeg (juce::OwnedArray<Chip>& cs, int i) { for (int k = 0; k < cs.size(); ++k) cs[k]->setToggleState (k == i, juce::dontSendNotification); }
        static int segOf (const juce::OwnedArray<Chip>& cs) { for (int k = 0; k < cs.size(); ++k) if (cs[k]->getToggleState()) return k; return 1; }
        const styles::Style* style() const { int n = 0; auto* st = styles::all (n); const int i = genreBox.getSelectedId() - 2; return i >= 0 && i < n ? &st[i] : nullptr; }

        bool load (Layer& L, const juce::var& s)
        {
            juce::AudioBuffer<float> b;
            if (! proc.readSound (juce::File (s.getProperty ("p", "").toString()), b)) return false;
            L.audio = std::move (b);
            L.sound = s;
            L.gen = -1;
            L.fitLen = -1;
            L.name = s.getProperty ("n", "").toString();
            L.inst = s.getProperty ("i", "Other").toString();
            L.loop = isLoop (s);
            L.beats = L.loop ? juce::jmax (1.0, beatsAt (s, proc.renderBpm())) : 0.0;
            return true;
        }
        void addLayer (const juce::var& s)
        {
            if (layers.size() >= 8) return;
            auto* L = new Layer();
            if (! load (*L, s)) { delete L; return; }
            fitPattern (*L, false);
            layers.add (L);
            countCandidates (*L);
            rebuildRows();
            render();
        }

        // how well a library sound fits the stack: genre, tempo, key, energy and the genre's vibes
        float fitScore (const juce::var& s, juce::Random& R)
        {
            const int var = segOf (variation), en = segOf (energy);
            float sc = R.nextFloat() * (var == 2 ? 2.4f : var == 0 ? 0.5f : 1.2f);
            const auto g = s.getProperty ("g", "").toString();
            if (auto* st = style())
            {
                juce::StringArray rel; rel.addTokens (st->related, ",", "");
                if (g.equalsIgnoreCase (st->name)) sc += 3.0f;
                else if (rel.contains (g, true)) sc += rel.indexOf (g, true) == 0 ? 2.6f : 1.8f;
                else if (g.isNotEmpty() && g != "Unsorted") sc -= 1.0f;
                juce::StringArray vb; vb.addTokens (st->vibes, ",", "");
                for (auto& v : vb) if (s.getProperty ("vb", "").toString().containsIgnoreCase (v)) sc += 1.2f;
            }
            const double bpm = (double) s.getProperty ("b", 0.0);
            if (bpm > 0.0 && isLoop (s)) { const double d = std::abs (bpm - proc.renderBpm()) / proc.renderBpm(); sc += d < 0.04 ? 2.0f : d < 0.12 ? 1.0f : d < 0.25 ? 0.0f : -2.0f; }
            const auto key = s.getProperty ("key", "").toString(), sk = proc.getSessionKey().upToFirstOccurrenceOf (" ", false, false);
            if (key.isNotEmpty() && sk.isNotEmpty()) sc += key == sk ? 1.5f : -0.3f;
            const auto vb = s.getProperty ("vb", "").toString();
            if (en == 0) { if (vb.containsIgnoreCase ("Mellow") || vb.containsIgnoreCase ("Warm") || vb.containsIgnoreCase ("Airy")) sc += 0.8f; if (vb.containsIgnoreCase ("Energetic")) sc -= 0.8f; }
            if (en == 2) { if (vb.containsIgnoreCase ("Energetic") || vb.containsIgnoreCase ("Punchy") || vb.containsIgnoreCase ("Gritty")) sc += 0.8f; if (vb.containsIgnoreCase ("Mellow")) sc -= 0.6f; }
            if ((bool) s.getProperty ("f", false)) sc += 0.8f;
            return sc;
        }
        bool used (const juce::var& s) const { for (auto* L : layers) if (L->gen < 0 && L->sound.getProperty ("p", "") == s.getProperty ("p", "")) return true; return false; }
        juce::var pickFor (const juce::String& inst, bool allowShots)
        {
            const auto* lib = librarySounds (proc);
            if (lib == nullptr) return {};
            juce::Random R ((juce::int64) juce::Random::getSystemRandom().nextInt64());
            std::vector<std::pair<float, int>> c;
            for (int pass = 0; pass < 2 && c.empty(); ++pass)
                for (int i = 0; i < lib->size(); ++i)
                {
                    const auto& s = lib->getReference (i);
                    if (s.getProperty ("i", "").toString() != inst || (bool) s.getProperty ("mi", false) || used (s)) continue;
                    if (isLoop (s) != (pass == 0)) continue;
                    if (pass == 1 && ! allowShots) continue;
                    c.push_back ({ fitScore (s, R), i });
                }
            if (c.empty()) return {};
            std::sort (c.begin(), c.end(), [] (const std::pair<float, int>& a, const std::pair<float, int>& b) { return a.first > b.first; });
            const int var = segOf (variation), n = (int) c.size();
            const int top = juce::jmax (1, var == 0 ? 1 : var == 2 ? (n + 1) / 2 : juce::jmin (4, (n + 3) / 4));
            return lib->getReference (c[(size_t) R.nextInt (top)].second);
        }

        // sounds of the same instrument and kind; same genre first, so cycling stays genre-accurate
        juce::Array<juce::var> candidates (const juce::var& like, const juce::String& inst, bool loop)
        {
            juce::Array<juce::var> all, same;
            const auto* lib = librarySounds (proc);
            if (lib == nullptr) return all;
            const auto genre = like.getProperty ("g", "").toString();
            for (auto& s : *lib)
            {
                if (s.getProperty ("i", "").toString() != inst || isLoop (s) != loop || (bool) s.getProperty ("mi", false)) continue;
                all.add (s);
                if (genre.isNotEmpty() && genre != "Unsorted" && s.getProperty ("g", "").toString() == genre) same.add (s);
            }
            return same.size() >= 2 ? same : all;
        }
        void countCandidates (Layer& L)
        {
            if (L.gen >= 0) { L.of = 0; return; }
            auto c = candidates (L.sound, L.inst, L.loop);
            L.of = c.size();
            L.at = 0;
            for (int i = 0; i < c.size(); ++i) if (c.getReference (i).getProperty ("p", "") == L.sound.getProperty ("p", "")) L.at = i + 1;
        }
        void cycle (Layer* L, int dir)
        {
            if (L->gen >= 0) { L->seed += (juce::uint32) (dir > 0 ? 1 : 7); renderGen (*L); repaint(); render(); return; }
            auto c = candidates (L->sound, L->inst, L->loop);
            if (c.size() < 2) return;
            int idx = 0;
            for (int i = 0; i < c.size(); ++i) if (c.getReference (i).getProperty ("p", "") == L->sound.getProperty ("p", "")) idx = i;
            for (int tries = 0; tries < c.size(); ++tries)
            {
                idx = (idx + dir + c.size()) % c.size();
                if (load (*L, c.getReference (idx))) break;
            }
            countCandidates (*L);
            repaint();
            render();
        }

        // generator layers: chords, a bass line or a melody in the session key, in the stack's genre
        void addGen (int which)
        {
            if (layers.size() >= 8) return;
            auto* L = new Layer();
            L->gen = which;
            L->seed = (juce::uint32) juce::Random::getSystemRandom().nextInt();
            L->inst = which == 0 ? "Keys" : which == 1 ? "Bass" : "Synth";
            renderGen (*L);
            layers.add (L);
            rebuildRows();
            render();
        }
        void renderGen (Layer& L)
        {
            const auto& cg = mus::chordGenres()[(size_t) juce::jlimit (0, (int) mus::chordGenres().size() - 1, style() != nullptr ? style()->chords : 6)];
            mus::ChordParams cp;
            const auto sk = proc.getSessionKey();
            const int k = mus::keyIndex (sk.upToFirstOccurrenceOf (" ", false, false).toRawUTF8());
            cp.root = k < 0 ? 9 : k;
            const bool minor = sk.isEmpty() ? cg.minor : sk.containsIgnoreCase ("minor");
            juce::Random R ((juce::int64) L.seed);
            // a progression from the genre's favourites that fits the key's mode
            juce::Array<int> ok;
            for (int p : cg.progs) if (mus::progressions()[(size_t) p].minor == minor) ok.add (p);
            if (ok.isEmpty()) for (int i = 0; i < (int) mus::progressions().size(); ++i) if (mus::progressions()[(size_t) i].minor == minor) ok.add (i);
            cp.prog = ok[R.nextInt (ok.size())];
            cp.minor = minor;
            cp.size = cg.size;
            cp.style = cg.style;
            cp.bassStyle = cg.bass;
            cp.melStyle = cg.mel;
            cp.chords = L.gen == 0; cp.bass = L.gen == 1; cp.melody = L.gen == 2;
            cp.melodySeed = L.seed;
            double total = 16.0;
            const auto notes = mus::generate (cp, total);
            const double sr = proc.renderRate(), spb = 60.0 / proc.renderBpm() * sr;
            const int len = (int) std::round (total * spb);
            L.audio.setSize (2, len);
            L.audio.clear();
            for (auto& n : notes)
                mus::renderNote (L.audio.getWritePointer (0), L.audio.getWritePointer (1), len, sr, (int) std::round (n.start * spb), (int) std::round (n.len * spb), n.pitch,
                                 n.vel * (n.part == 0 ? 0.45f : 0.8f), n.part == 0 ? mus::Keys : n.part == 1 ? mus::Bass : mus::Bell);
            limit (L.audio);
            L.fitLen = -1;
            L.loop = true;
            L.beats = total;
            L.name = juce::String (L.gen == 0 ? "Chord generator" : L.gen == 1 ? "Bass generator" : "Melody generator");
            L.detail = juce::String (cg.name) + " style - " + mus::progressions()[(size_t) cp.prog].name + " - " + mus::noteName (cp.root) + (minor ? " minor" : " major");
            L.genBpm = proc.renderBpm();
        }

        void build (const juce::var& seed)
        {
            const auto* st = style();
            const int maxL = layersBox.getSelectedId() > 0 ? layersBox.getSelectedId() : 6;
            // locked layers stay put
            for (int i = layers.size(); --i >= 0;) if (! layers[i]->locked) layers.remove (i);
            if (seed.isObject() && ! used (seed) && ! (bool) seed.getProperty ("mi", false)) { auto* L = new Layer(); if (load (*L, seed)) { fitPattern (*L, false); layers.add (L); countCandidates (*L); } else delete L; }
            juce::StringArray roles;
            if (st != nullptr) roles.addTokens (st->roles, ",", "");
            for (auto r : { "Drums", "Bass", "Keys", "Pads", "Percussion" }) if (! roles.contains (r)) roles.add (r);
            if (segOf (energy) == 2 && ! roles.contains ("FX")) roles.insert (juce::jmin (4, roles.size()), "FX");
            if (segOf (energy) == 0) { roles.removeString ("FX"); roles.removeString ("Percussion"); }
            for (auto& r : roles)
            {
                if (layers.size() >= maxL) break;
                bool have = false;
                for (auto* L : layers) if (L->inst == r) have = true;
                if (have) continue;
                auto s = pickFor (r, r == "Drums" || r == "Percussion" || r == "FX");
                if (! s.isObject()) continue;
                auto* L = new Layer();
                if (load (*L, s)) { fitPattern (*L, false); layers.add (L); countCandidates (*L); } else delete L;
            }
            // drum & bass talks: a second bass answers the first
            if (st != nullptr && std::regex_search (std::string (st->name) + " " + st->related, std::regex ("drum & bass|jungle|jump up|neuro|dubstep|garage", std::regex::icase)) && layers.size() < 8)
            {
                bool turns = false;
                for (auto* L : layers) turns = turns || L->turn != 0;
                if (! turns) for (auto* L : layers) if (L->inst == "Bass" && L->gen < 0) { findAnswer (L); break; }
            }
            // no harmony in the stack yet: add the chord generator in the genre's style
            bool harmonic = false;
            for (auto* L : layers) if (L->gen == 0 || ((L->inst == "Keys" || L->inst == "Synth" || L->inst == "Pads") && L->sound.getProperty ("key", "").toString().isNotEmpty())) harmonic = true;
            if (! harmonic && layers.size() < juce::jmin (8, maxL + 1)) { auto* L = new Layer(); L->gen = 0; L->seed = (juce::uint32) juce::Random::getSystemRandom().nextInt(); L->inst = "Keys"; renderGen (*L); layers.add (L); }
            rebuildRows();
            render();
        }

        void rebuildRows()
        {
            for (int i = 0; i < layers.size(); ++i)
            {
                auto* L = layers[i];
                setupSlider (L->vol, 0.0, 1.2, L->ready ? L->vol.getValue() : (L->inst == "Drums" ? 0.85 : 0.75));
                L->ready = true;
                L->vol.onDragEnd = [this] { render(); };
                L->remove.onClick = [this, L] { juce::Component::SafePointer<StackTool> self (this); juce::MessageManager::callAsync ([self, L] { if (self == nullptr) return; self->layers.removeObject (L); self->rebuildRows(); self->render(); }); };
                L->prev.onClick = [this, L] { cycle (L, -1); };
                L->next.onClick = [this, L] { cycle (L, 1); };
                L->prev.setTooltip (L->gen >= 0 ? "Generate again" : "Previous sound of this kind");
                L->next.setTooltip (L->gen >= 0 ? "Generate again" : "Next sound of this kind");
                L->mute.setClickingTogglesState (true); L->solo.setClickingTogglesState (true); L->lock.setClickingTogglesState (true);
                L->mute.setToggleState (L->mute_, juce::dontSendNotification);
                L->mute.onClick = [this, L] { L->mute_ = L->mute.getToggleState(); repaint(); render(); };
                L->solo.onClick = [this, L] { L->solo_ = L->solo.getToggleState(); repaint(); render(); };
                L->lock.onClick = [this, L] { L->locked = L->lock.getToggleState(); };
                L->lock.setTooltip ("Locked layers stay when you build again");
                L->tmBtn.setTooltip ("Really slow it down or speed it up: half time (twice as long, same pitch), normal or double time. Loops at half or double the DAW's tempo already play at their own speed");
                L->tmBtn.setButtonText (L->tm < 0.75 ? "1/2x" : L->tm > 1.5 ? "2x" : "1x");
                L->tmBtn.onClick = [this, L] { L->tm = L->tm > 1.5 ? 1.0 : L->tm < 0.75 ? 2.0 : 0.5; L->tmBtn.setButtonText (L->tm < 0.75 ? "1/2x" : L->tm > 1.5 ? "2x" : "1x"); render(); };
                for (juce::Component* c : { (juce::Component*) &L->vol, (juce::Component*) &L->remove, (juce::Component*) &L->prev, (juce::Component*) &L->next,
                                            (juce::Component*) &L->mute, (juce::Component*) &L->solo, (juce::Component*) &L->lock, (juce::Component*) &L->tmBtn }) addAndMakeVisible (c);
            }
            resized();
            repaint();
        }
        // how far a layer moves to sit in the session key (none when matching is off, or for generators)
        int layerSemis (const Layer& L) const
        {
            int root = -1; bool major = false;
            if (L.gen >= 0 || ! proc.matchKey || ! proc.sessionKey (root, major)) return 0;
            const int from = mus::keyIndex (L.sound.getProperty ("key", "").toString().toRawUTF8());
            return mus::semisToKey (from, (int) L.sound.getProperty ("m", 0) != 0, (bool) L.sound.getProperty ("nt", false), root, major);
        }
        // a loop stretched (not resampled) to its length at the DAW tempo, and moved into key: pitch and groove stay right
        const juce::AudioBuffer<float>& fitted (Layer& L, int len)
        {
            const int semis = layerSemis (L);
            if (L.fitLen == len && L.fitSemis == semis) return L.fit;
            const double sr = proc.renderRate();
            juce::AudioBuffer<float> f (2, L.audio.getNumSamples());
            for (int ch = 0; ch < 2; ++ch) f.copyFrom (ch, 0, L.audio, juce::jmin (ch, L.audio.getNumChannels() - 1), 0, L.audio.getNumSamples());
            if (L.gen >= 0 || std::abs (len - f.getNumSamples()) <= (int) (0.002 * f.getNumSamples())) { juce::AudioBuffer<float> t; resampleTo (f, len, t); f = std::move (t); }
            else mus::stretchBuffer (f, len, sr, isDrums (L.inst));   // stereo-locked, and skipped when the tempo already matches
            if (semis != 0) mus::pitchBuffer (f, semis, sr, isDrums (L.inst));
            L.fit.setSize (2, len);
            L.fit.clear();
            for (int ch = 0; ch < 2; ++ch) L.fit.copyFrom (ch, 0, f, ch, 0, juce::jmin (len, f.getNumSamples()));
            L.fitLen = len; L.fitSemis = semis;
            return L.fit;
        }
        void render()
        {
            if (layers.isEmpty()) { proc.stopSound(); return; }
            double beats = 4.0;
            auto out = mixLayers (-1, beats);
            limit (out);
            emit (std::move (out), "Stack", beats, tagStack, cyan);
        }
        // all audible layers (only < 0), or just one, at the DAW's tempo
        juce::AudioBuffer<float> mixLayers (int only, double& beatsOut)
        {
            const double bpm = proc.renderBpm(), sr = proc.renderRate(), beat = 60.0 / bpm * sr;
            double beats = 4.0;
            for (auto* L : layers) { if (L->loop) beats = juce::jmax (beats, L->beats / L->tm); else if (! L->pat.empty()) beats = juce::jmax (beats, (double) L->pat.size() / 4.0 / L->tm); if (L->turn != 0) beats = juce::jmax (beats, turnBars * 8.0); }
            beats = juce::jmin (beats, 32.0);
            const int len = (int) std::round (beats * beat);
            juce::AudioBuffer<float> out (2, len);
            out.clear();
            const bool solo = anySolo();
            for (int li = 0; li < layers.size(); ++li)
            {
                auto* L = layers[li];
                if (only >= 0 && li != only) continue;
                if (L->mute_ || (solo && ! L->solo_)) continue;
                if (L->gen >= 0 && std::abs (L->genBpm - bpm) > 0.01) { renderGen (*L); L->fitLen = -1; }
                const float g = (float) L->vol.getValue() * 0.7f;
                juce::AudioBuffer<float> turnBuf;
                if (L->turn != 0) { turnBuf.setSize (2, len); turnBuf.clear(); }
                auto& dst = L->turn != 0 ? turnBuf : out;
                if (L->loop)
                {
                    const int one = juce::jmax (64, (int) std::round (L->beats / L->tm * beat));
                    const auto& f = fitted (*L, one);
                    for (int at = 0; at < len; at += one) addSegment (dst, f, at, 0, juce::jmin (one, len - at), g);
                }
                else
                {
                    // one-shots: once a bar (every two in half time, twice in double time), pitched into key
                    const int semis = layerSemis (*L);
                    juce::AudioBuffer<float> hitBuf;
                    if (semis != 0) resampleTo (L->audio, (int) (L->audio.getNumSamples() / std::pow (2.0, semis / 12.0)), hitBuf); else hitBuf.makeCopyOf (L->audio);
                    if (L->pat.empty())
                    {
                        const int every = juce::jmax (64, (int) std::round (4 * beat / L->tm));
                        for (int at = 0; at < len; at += every) addSegment (dst, hitBuf, at, 0, juce::jmin (hitBuf.getNumSamples(), juce::jmin (every, len - at)), g);
                    }
                    else
                    {   // its pattern: pitch, rolls and chance included. Tails past the end come round to the start
                        const double sd = beat / 4.0 / L->tm;
                        struct Hit { int at; float v; int pitch; };
                        std::vector<Hit> hits;
                        juce::Random rnd (977 + li);
                        for (int k = 0; k * sd < len - 1; ++k)
                        {
                            const auto& stp = L->pat[(size_t) k % L->pat.size()];
                            if (stp.v <= 0.0f || (stp.chance < 100 && rnd.nextInt (100) >= stp.chance)) continue;
                            const double t0 = k * sd + ((k & 1) ? L->patSwing * sd : 0.0);
                            for (int q = 0; q < stp.roll; ++q) hits.push_back ({ (int) std::round (t0 + q * sd / stp.roll), stp.v * (q > 0 ? 0.8f : 1.0f), stp.pitch });
                        }
                        std::map<int, juce::AudioBuffer<float>> tuned;
                        for (size_t k = 0; k < hits.size(); ++k)
                        {
                            const auto& h = hits[k];
                            const juce::AudioBuffer<float>* src = &hitBuf;
                            if (h.pitch != 0) { auto& t = tuned[h.pitch]; if (t.getNumSamples() == 0) resampleTo (hitBuf, (int) (hitBuf.getNumSamples() / std::pow (2.0, h.pitch / 12.0)), t); src = &t; }
                            int ring = src->getNumSamples();
                            if (L->patCut && k + 1 < hits.size()) ring = juce::jmin (ring, juce::jmax (64, hits[k + 1].at - h.at));
                            ring = juce::jmin (ring, len);
                            if (h.at >= len) continue;
                            addSegment (dst, *src, h.at, 0, juce::jmin (ring, len - h.at), g * h.v);
                            if (h.at + ring > len) addSegment (dst, *src, 0, len - h.at, h.at + ring - len, g * h.v);
                        }
                    }
                }
                if (L->turn != 0)
                {   // the phrase plays only on its own turns, picking up where it stopped, and skips bars where it says nothing
                    const int w = juce::jmax (64, (int) std::round (turnBars * 4 * beat)), n = juce::jmax (1, len / w), fade = juce::jmax (8, (int) (0.004 * sr));
                    std::vector<int> say; float top = 0.0f; std::vector<float> lv;
                    for (int k = 0; k < n; ++k) { const float v = turnBuf.getRMSLevel (0, k * w, juce::jmin (w, len - k * w)) + turnBuf.getRMSLevel (1, k * w, juce::jmin (w, len - k * w)); lv.push_back (v); top = juce::jmax (top, v); }
                    for (int k = 0; k < n; ++k) if (lv[(size_t) k] > top * 0.12f) say.push_back (k);
                    if (say.empty()) say.push_back (0);
                    for (int k = L->turn - 1, j = 0; k < n; k += 2, ++j)
                    {
                        const int at = k * w, from = say[(size_t) j % say.size()] * w, m = juce::jmin (w, juce::jmin (len - at, len - from));
                        for (int ch = 0; ch < 2; ++ch) for (int x = 0; x < m; ++x) out.addSample (ch, at + x, turnBuf.getSample (ch, from + x) * juce::jmin (1.0f, juce::jmin ((float) x / fade + (j == 0 ? 1.0f : 0.0f), (float) (m - x) / fade)));
                    }
                }
            }
            beatsOut = beats;
            return out;
        }
        static juce::File exportDir()
        {
            auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Crate Exports").getChildFile ("Bridge");
            d.createDirectory();
            return d;
        }
        // the whole stack as one file, printed through the plugin's effects
        juce::File mixFile()
        {
            if (layers.isEmpty()) return {};
            double beats = 4.0;
            auto out = mixLayers (-1, beats);
            limit (out);
            proc.printAudio (out, true);
            auto f = exportDir().getNonexistentChildFile (juce::File::createLegalFileName ("Stack " + juce::String ((int) std::round (proc.renderBpm())) + " BPM"), ".wav", false);
            return adg::writeWav (f, out, proc.renderRate(), beats, proc.renderBpm()) ? f : juce::File();
        }
        // one file per layer, each at the level it has in the mix (drop them with Cmd/Ctrl held in Live to get a track each)
        juce::StringArray stemFiles()
        {
            juce::StringArray files;
            if (layers.isEmpty()) return files;
            double beats = 4.0;
            auto all = mixLayers (-1, beats);
            const float m = all.getMagnitude (0, all.getNumSamples()), k = m > 0.98f ? 0.98f / m : 1.0f;
            const auto stamp = juce::Time::getCurrentTime().formatted ("%H%M%S");
            for (int i = 0; i < layers.size(); ++i)
            {
                auto* L = layers[i];
                if (L->mute_ || (anySolo() && ! L->solo_)) continue;
                double b2 = beats;
                auto one = mixLayers (i, b2);
                one.applyGain (k * proc.gain->get());
                auto f = exportDir().getChildFile (juce::File::createLegalFileName (juce::String (i + 1).paddedLeft ('0', 2) + " " + L->name + " " + juce::String ((int) std::round (proc.renderBpm())) + " BPM " + stamp) + ".wav");
                if (adg::writeWav (f, one, proc.renderRate(), beats, proc.renderBpm())) files.add (f.getFullPathName());
            }
            return files;
        }
        DragOut dragMix { "Drag printed", [this] { return mixFile(); } };
        DragOut dragStems { "Drag stems", [this] { return stemFiles(); } };
        juce::OwnedArray<Layer> layers;
        juce::OwnedArray<Chip> instAdd, genAdd, energy, variation;
        juce::ComboBox genreBox, layersBox;
        juce::Rectangle<int> addLabel, optLabel, styleNote;
        int rowsTop = 200;
    public:
        void sessionKeyChanged() { for (auto* L : layers) L->fitLen = -1; if (proc.currentTag() == tagStack) render(); }
    private:
        juce::TextButton buildBtn { "Build" }, buildSel { "Build from selected" }, addSel { "Add selected" }, playBtn { "Play" }, clearBtn { "Clear" };
    };

    // a row of choices in one outline, like Crate's: the lit one is on. Answers to the same calls as a ComboBox
    class SegBox : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        std::function<void()> onChange;
        void addItem (const juce::String& t, int id) { items.push_back ({ t, id }); }
        void setSelectedId (int id, juce::NotificationType = juce::dontSendNotification) { sel = id; repaint(); }
        int getSelectedId() const { return sel; }
        int width() const { int w = 4; for (auto& i : items) w += cell (i.first); return w; }
        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced (0.5f);
            g.setColour (panel); g.fillRoundedRectangle (r, 9.0f);
            g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
            for (int i = 0; i < (int) items.size(); ++i)
            {
                const auto c = area (i);
                const bool on = items[(size_t) i].second == sel;
                if (on) { g.setColour (violet.withAlpha (0.5f)); g.fillRoundedRectangle (c.toFloat().reduced (2.0f), 7.0f); }
                else if (i == over) { g.setColour (line); g.fillRoundedRectangle (c.toFloat().reduced (2.0f), 7.0f); }
                g.setColour (on ? ink : muted);
                g.drawText (items[(size_t) i].first, c, juce::Justification::centred, false);
            }
            g.setColour (line2); g.drawRoundedRectangle (r, 9.0f, 1.0f);
        }
        void mouseMove (const juce::MouseEvent& e) override { const int o = at (e.x); if (o != over) { over = o; repaint(); } }
        void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
        void mouseDown (const juce::MouseEvent& e) override { const int i = at (e.x); if (i < 0 || items[(size_t) i].second == sel) return; sel = items[(size_t) i].second; repaint(); if (onChange) onChange(); }
    private:
        static int cell (const juce::String& t) { return juce::GlyphArrangement::getStringWidthInt (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)), t) + 14; }
        juce::Rectangle<int> area (int i) const
        {
            const float k = (float) getWidth() / (float) juce::jmax (1, width());
            float x = 2.0f * k; for (int j = 0; j < i; ++j) x += cell (items[(size_t) j].first) * k;
            return juce::Rectangle<float> (x, 0.0f, cell (items[(size_t) i].first) * k, (float) getHeight()).toNearestInt();
        }
        int at (int x) const { for (int i = 0; i < (int) items.size(); ++i) if (area (i).contains (x, getHeight() / 2)) return i; return -1; }
        std::vector<std::pair<juce::String, int>> items;
        int sel = 0, over = -1;
    };

    // the progression as cards, as in Crate: number, name in its colour, length, and Lock, Vary, + (passing chord) and ? (ideas)
    class ChordCards : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        struct Card { juce::String name, num; double beats = 4.0; int root = 0; bool minor = false, locked = false; };
        std::vector<Card> cards;
        int playing = -1;
        std::function<void (const juce::String&, int, juce::Rectangle<int>)> onAct;   // "lock", "vary", "pass", "sug", "hear", "menu"
        std::function<void (int, int)> onResize;                                    // card, beats it gains from the next
        static juce::Colour hue (int root, bool minor) { const int w = ((((minor ? root + 3 : root) % 12 + 12) % 12) * 7) % 12; return juce::Colour::fromHSL ((float) ((w * 30 + 352) % 360) / 360.0f, 0.70f, 0.62f, 1.0f); }
        juce::Rectangle<int> area (int i) const
        {
            double tot = 0, a = 0; for (int j = 0; j < (int) cards.size(); ++j) { tot += beats (j); if (j < i) a += beats (j); }
            if (tot <= 0) return {};
            const double w = getWidth() / tot;
            const int x0 = (int) std::round (a * w), x1 = (int) std::round ((a + beats (i)) * w);
            return { x0, 0, x1 - x0 - (i + 1 < (int) cards.size() ? 5 : 0), getHeight() };
        }
        void paint (juce::Graphics& g) override
        {
            for (int i = 0; i < (int) cards.size(); ++i)
            {
                const auto& c = cards[(size_t) i];
                const auto r = area (i);
                const auto col = hue (c.root, c.minor);
                juce::Path clip; clip.addRoundedRectangle (r.toFloat(), 10.0f);
                {
                    juce::Graphics::ScopedSaveState s (g);
                    g.reduceClipRegion (clip);
                    g.fillAll (i == playing ? juce::Colour (0xff2c2640) : panel);
                    g.setColour (col); g.fillRect (r.withHeight (4));
                    auto t = r.reduced (r.getWidth() < 62 ? 4 : 9, 0).withTrimmedTop (getHeight() < 95 ? 6 : 10);
                    g.setColour (muted); g.setFont (juce::FontOptions (11.5f)); g.drawText (c.num, t.removeFromTop (14), juce::Justification::left, true);
                    const auto nameArea = t.removeFromTop (24);
                    float size = 18.0f; while (size > 9.0f && juce::GlyphArrangement::getStringWidthInt (juce::Font (juce::FontOptions (size, juce::Font::bold)), c.name) > nameArea.getWidth()) size -= 0.5f;
                    g.setColour (col); g.setFont (juce::FontOptions (size, juce::Font::bold)); g.drawFittedText (c.name, nameArea, juce::Justification::centredLeft, 1, 0.7f);
                    g.setColour (muted); g.setFont (juce::FontOptions (11.5f)); g.drawText (juce::String (juce::roundToInt (beats (i))) + (r.getWidth() < 62 ? "" : beats (i) == 1.0 ? " beat" : " beats"), t.removeFromTop (15), juce::Justification::left, true);
                    g.setColour (line2); g.fillRect (r.getX(), foot(), r.getWidth(), 1);
                    if (narrow (r)) { g.setColour (hot == i * 8 + 7 ? ink : muted); g.setFont (juce::FontOptions (13.0f, juce::Font::bold)); g.drawText ("...", r.withTop (foot()), juce::Justification::centred); }
                    else for (int b = 0; b < 4; ++b)
                    {
                        const auto q = button (r, b);
                        if (hot == i * 8 + b) { g.setColour (line); g.fillRect (q); }
                        static const char* n[] = { "Lock", "Vary", "+", "?" };
                        g.setColour (b == 0 && c.locked ? gold : hot == i * 8 + b ? ink : muted);
                        g.setFont (juce::FontOptions (b < 2 ? 11.5f : 14.0f, b < 2 && ! (b == 0 && c.locked) ? juce::Font::plain : juce::Font::bold));
                        g.drawText (b == 0 && c.locked ? "Locked" : n[b], q, juce::Justification::centred, false);
                    }
                }
                g.setColour (i == playing ? col : c.locked ? juce::Colours::white.withAlpha (0.45f) : line2);
                g.strokePath (clip, juce::PathStrokeType (c.locked ? 1.6f : 1.0f));
            }
        }
        void mouseMove (const juce::MouseEvent& e) override
        {
            const int h = find (e.getPosition()), ed = edge (e.getPosition());
            setMouseCursor (ed >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::PointingHandCursor);
            static const char* tips[] = { "Keep this chord when you generate", "Swap for a related chord", "Add a passing chord that leads into the next one", "What could go here?" };
            setTooltip (ed >= 0 ? "Drag to change the lengths" : h >= 0 && h % 8 < 4 ? tips[h % 8] : "Click to hear it, right-click for more");
            if (h != hot) { hot = h; repaint(); }
        }
        void mouseExit (const juce::MouseEvent&) override { hot = -1; repaint(); }
        void mouseDown (const juce::MouseEvent& e) override
        {
            drag = e.mods.isPopupMenu() ? -1 : edge (e.getPosition()); moved = 0;
            if (drag >= 0) { base = cards; return; }
            const int h = find (e.getPosition());
            if (h < 0 || ! onAct) return;
            const int i = h / 8, b = h % 8;
            static const char* act[] = { "lock", "vary", "pass", "sug", "hear", "hear", "hear", "menu" };
            const auto where = localAreaToGlobal (b < 4 ? button (area (i), b) : area (i));
            onAct (e.mods.isPopupMenu() ? "menu" : act[b], i, where);
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (drag < 0) return;
            double tot = 0; for (auto& c : base) tot += c.beats;
            const int lo = 1 - (int) base[(size_t) drag].beats, hi = (int) base[(size_t) drag + 1].beats - 1;
            const int d = juce::jlimit (juce::jmin (0, lo), juce::jmax (0, hi), (int) std::round (e.getDistanceFromDragStartX() * tot / juce::jmax (1, getWidth())));
            if (d == moved) return;
            moved = d; cards = base; cards[(size_t) drag].beats += d; cards[(size_t) drag + 1].beats -= d; repaint();
        }
        void mouseUp (const juce::MouseEvent&) override { if (drag >= 0 && moved != 0 && onResize) onResize (drag, moved); drag = -1; }
    private:
        double beats (int i) const { return juce::jmax (0.25, cards[(size_t) i].beats); }
        int foot() const { return getHeight() - 27; }
        static bool narrow (juce::Rectangle<int> r) { return r.getWidth() < 118; }
        juce::Rectangle<int> button (juce::Rectangle<int> r, int b) const
        {
            const int w = r.getWidth(), x[] = { 0, w * 34 / 100, w * 62 / 100, w * 81 / 100, w };
            return { r.getX() + x[b], foot(), x[b + 1] - x[b], getHeight() - foot() };
        }
        int find (juce::Point<int> p) const
        {
            for (int i = 0; i < (int) cards.size(); ++i)
            {
                const auto r = area (i);
                if (! r.contains (p)) continue;
                if (p.y < foot()) return i * 8 + 5;
                if (narrow (r)) return i * 8 + 7;
                for (int b = 0; b < 4; ++b) if (button (r, b).contains (p)) return i * 8 + b;
            }
            return -1;
        }
        int edge (juce::Point<int> p) const { if (p.y >= foot()) return -1; for (int i = 0; i + 1 < (int) cards.size(); ++i) if (std::abs (p.x - (area (i).getRight() + 2)) < 6) return i; return -1; }
        std::vector<Card> base;
        int hot = -1, drag = -1, moved = 0;
    };

    // one page of buttons drawn in a grid: presets, chord pads, favourites
    class ButtonGrid : public juce::Component
    {
    public:
        struct Item { juce::String a, b; bool on = false, dim = false; juce::Colour col { 0 }; };
        std::vector<Item> items;
        int cellW = 150, cellH = 40;
        std::function<void (int, bool)> onPress;   // which, right-click
        std::function<void()> onRelease;
        void paint (juce::Graphics& g) override
        {
            for (int i = 0; i < (int) items.size(); ++i)
            {
                const auto r = area (i); if (r.getBottom() > getHeight() + 2) break;
                const auto& t = items[(size_t) i];
                g.setColour (t.on || i == held ? violet.withAlpha (0.45f) : i == hot ? panel2 : panel); g.fillRoundedRectangle (r.toFloat(), 8.0f);
                g.setColour (t.on ? violet : line2); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 8.0f, 1.0f);
                auto q = r.reduced (9, 4);
                if (t.b.isNotEmpty()) { g.setColour (muted); g.setFont (juce::FontOptions (10.5f)); g.drawText (t.b, q.removeFromBottom (13), juce::Justification::left, true); }
                g.setColour (t.dim ? muted : t.col.getAlpha() ? t.col : ink); g.setFont (juce::FontOptions (13.0f, juce::Font::bold)); g.drawText (t.a, q, juce::Justification::centredLeft, true);
            }
        }
        static int heightFor (int n, int w, int cw, int ch) { const int per = juce::jmax (1, (w + 6) / (cw + 6)); return ((n + per - 1) / per) * (ch + 6); }
        void mouseMove (const juce::MouseEvent& e) override { const int o = at (e.getPosition()); if (o != hot) { hot = o; repaint(); } }
        void mouseExit (const juce::MouseEvent&) override { hot = -1; repaint(); }
        void mouseDown (const juce::MouseEvent& e) override { held = at (e.getPosition()); if (held >= 0 && onPress) onPress (held, e.mods.isPopupMenu()); repaint(); }
        void mouseUp (const juce::MouseEvent&) override { if (held >= 0 && onRelease) onRelease(); held = -1; repaint(); }
    private:
        juce::Rectangle<int> area (int i) const
        {
            const int n = juce::jmax (1, (getWidth() + 6) / (cellW + 6)); const float w = (float) (getWidth() + 6) / (float) n;
            return { (int) (w * (float) (i % n)), (i / n) * (cellH + 6), (int) w - 6, cellH };
        }
        int at (juce::Point<int> p) const { for (int i = 0; i < (int) items.size(); ++i) if (area (i).contains (p)) return i; return -1; }
        int hot = -1, held = -1;
    };

    /* ======================================================================
       Chords: progressions in the session key, with bass and melody
       ====================================================================== */
    class ChordsTool : public Tool, private juce::Timer
    {
    public:
        ChordsTool (CrateBridgeProcessor& p, std::function<juce::var()> sel) : Tool (p, std::move (sel))
        {
            addAndMakeVisible (modeBox); modeBox.onChange = [this] { if (useCrate()) ask ("generate"); else changed(); };
            for (auto* c : { &keyBox, &progBox, &sizeBox, &styleBox, &soundBox, &bassBox, &melBox, &barsBox }) { addAndMakeVisible (*c); c->onChange = [this] { changed(); }; }
            addAndMakeVisible (genreBox);
            for (int i = 0; i < (int) mus::chordGenres().size(); ++i) genreBox.addItem (mus::chordGenres()[(size_t) i].name, i + 1);
            genreBox.setTextWhenNothingSelected ("Genre");
            genreBox.onChange = [this] { applyGenre(); };
            for (int i = 0; i < 7; ++i) bassBox.addItem (mus::bassStyleName (i), i + 1);
            bassBox.setSelectedId (1, juce::dontSendNotification);
            for (int i = 0; i < 5; ++i) melBox.addItem (juce::String ("Melody: ") + mus::melStyleName (i), i + 1);
            melBox.setSelectedId (1, juce::dontSendNotification);
            barsBox.addItem ("1 bar per chord", 1); barsBox.addItem ("2 bars per chord", 2);
            barsBox.setSelectedId (1, juce::dontSendNotification);
            addAndMakeVisible (newProg);
            newProg.setTooltip ("Another progression that suits the genre and mode");
            newProg.onClick = [this] { randomProg(); };
            keyBox.addItem ("Session key", 100);
            for (int i = 0; i < 12; ++i) keyBox.addItem (mus::noteName (i), i + 1);
            keyBox.setSelectedId (100, juce::dontSendNotification);
            modeBox.addItem ("Major", 2); modeBox.addItem ("Minor", 1);
            modeBox.setSelectedId (1, juce::dontSendNotification);
            sizeBox.addItem ("Triads", 3); sizeBox.addItem ("7ths", 4); sizeBox.addItem ("9ths", 5);
            sizeBox.setSelectedId (4, juce::dontSendNotification);
            styleBox.addItem ("Held", 1); styleBox.addItem ("Pulses", 2); styleBox.addItem ("Stabs", 3); styleBox.addItem ("Arp", 4);
            styleBox.setSelectedId (1, juce::dontSendNotification);
            for (int i = 0; i < 4; ++i) soundBox.addItem (mus::voiceName (i == 3 ? mus::Bell : i), i + 1);
            soundBox.addItem ("Selected sound", 10);
            soundBox.setSelectedId (1, juce::dontSendNotification);
            fillProgs();
            for (auto* t : { &chordsOn, &bassOn, &melodyOn }) { addAndMakeVisible (*t); t->onClick = [this] { changed(); }; }
            chordsOn.setToggleState (true, juce::dontSendNotification);
            bassOn.setToggleState (true, juce::dontSendNotification);
            addAndMakeVisible (newMel);
            newMel.onClick = [this] { melodyOn.setToggleState (true, juce::dontSendNotification); ++seed; changed(); };
            addAndMakeVisible (primary (&playBtn));
            playBtn.onClick = [this] { if (proc.currentTag() == tagChords) proc.stopSound(); else render(); };
            addAndMakeVisible (dragMidi);
            // Crate's own chord engine (the desktop Chords tab), used whenever Crate is open
            addAndMakeVisible (engineBox);
            engineBox.addItem ("Crate's engine", 1); engineBox.addItem ("Built-in", 2);
            engineBox.setSelectedId (1, juce::dontSendNotification);
            engineBox.setTooltip ("Crate's engine is the same one as Crate's Chords tab: 12 styles, voice leading, colour, rhythm, bass and melody. It needs Crate open with Bridge on. Built-in works on its own.");
            engineBox.onChange = [this] { layoutMode(); changed(); };
            static const char* hs[] = { "Trap", "R&B", "Jazz", "Lo-fi", "Cinematic", "Gospel", "House", "Afrobeats", "Drill", "Bossa", "Game", "DnB/Jungle" };
            for (int i = 0; i < 12; ++i) hcStyle.addItem (hs[i], i + 1);
            static const char* hc[] = { "Triad", "7th", "9th", "Lush", "Out" };
            for (int i = 0; i < 5; ++i) hcColor.addItem (hc[i], i + 1);
            static const char* hv[] = { "Close", "Spread", "Drop 2", "Rootless" };
            for (int i = 0; i < 4; ++i) hcVoicing.addItem (hv[i], i + 1);
            static const char* hr[] = { "Sustain", "Stabs", "Sync", "Pulse", "Arp" };
            for (int i = 0; i < 5; ++i) hcRhythm.addItem (hr[i], i + 1);
            hcBars.addItem ("4 bars", 4); hcBars.addItem ("8 bars", 8);
            hcStyle.setSelectedId (2, juce::dontSendNotification); hcColor.setSelectedId (4, juce::dontSendNotification);
            hcVoicing.setSelectedId (1, juce::dontSendNotification); hcRhythm.setSelectedId (1, juce::dontSendNotification); hcBars.setSelectedId (4, juce::dontSendNotification);
            static const int defColour[] = { 1, 3, 4, 2, 1, 3, 2, 1, 0, 3, 2, 3 };
            hcStyle.onChange = [this] { hcColor.setSelectedId (defColour[juce::jlimit (0, 11, hcStyle.getSelectedId() - 1)] + 1, juce::dontSendNotification); ask ("generate"); };
            static const char* ht[] = { "Smooth", "Melody", "Rise", "Fall", "Pedal" };
            for (int i = 0; i < 5; ++i) hcTop.addItem (ht[i], i + 1);
            hcTop.setSelectedId (1);
            for (auto* c : { &hcColor, &hcVoicing, &hcRhythm, &hcTop }) { c->onChange = [this] { ask ("update"); }; addChildComponent (*c); }
            hcBars.onChange = [this] { ask ("generate"); };
            addChildComponent (hcStyle); addChildComponent (hcBars);
            addChildComponent (primary (&hcNew));
            hcNew.setTooltip ("A new progression in this style. Locked chords stay");
            // cards
            addChildComponent (cards);
            cards.onAct = [this] (const juce::String& a, int i, juce::Rectangle<int> w) { cardAct (a, i, w); };
            cards.onResize = [this] (int i, int d) { ask ("resize", i, d); };
            addChildComponent (passBtn);
            passBtn.setTooltip ("Short chords that lead from each chord to the next");
            passBtn.onClick = [this] { passAll(); };
            // the pages under the roll
            static const char* pn[] = { "Parts", "Feel", "Presets", "Play chords", "Favourites" };
            for (int i = 0; i < 5; ++i) pages.addItem (pn[i], i + 1);
            pages.setSelectedId (1); pages.onChange = [this] { layoutMode(); };
            addChildComponent (pages);
            for (int q = 0; q < 2; ++q)
            {
                auto& G = gens[q];
                G.mode.addItem ("Engine", 1); G.mode.addItem ("Generator", 2); G.mode.setSelectedId (1);
                G.mode.setTooltip ("Engine follows the chords as Crate wrote them. Generator writes a new line in the style beside it");
                const juce::StringArray st = q == 0 ? juce::StringArray { "Roots", "8th pulse", "Octaves", "Walking", "Syncopated", "808 holds" } : juce::StringArray { "Hook", "Arpeggio", "Sparse & long", "Call & answer", "Pentatonic run" };
                for (int i = 0; i < st.size(); ++i) G.style.addItem (st[i], i + 1);
                G.style.setSelectedId (1, juce::dontSendNotification);
                setupSlider (G.busy, 0.0, 1.0, 0.5); G.busy.setTooltip ("Busy: how many notes");
                G.mode.onChange = [this, q] { partOn (q); layoutMode(); ask ("update"); };
                G.style.onChange = [this, q] { gens[q].mode.setSelectedId (2); partOn (q); layoutMode(); ask ("update"); };
                G.busy.onDragEnd = [this] { ask ("update"); };
                G.take.onClick = [this, q] { gens[q].mode.setSelectedId (2); gens[q].seed = 1 + juce::Random::getSystemRandom().nextInt (99999); partOn (q); layoutMode(); ask ("update"); };
                for (auto* c : { (juce::Component*) &G.mode, (juce::Component*) &G.style, (juce::Component*) &G.busy, (juce::Component*) &G.take, (juce::Component*) &G.sound }) addChildComponent (*c);
                for (int i = 0; i < 5; ++i) G.sound.addItem (mus::voiceName (i), i + 1);
                G.sound.setSelectedId (q == 0 ? mus::Bass + 1 : mus::Bell + 1, juce::dontSendNotification);
                G.sound.onChange = [this] { render(); };
            }
            for (auto* b : { &bassNote, &ghosts }) { addChildComponent (*b); b->onClick = [this] { ask ("update"); }; }
            bassNote.setToggleState (true, juce::dontSendNotification);
            bassNote.setTooltip ("Put the root under each chord"); ghosts.setTooltip ("Quiet extra hits between the chords");
            addChildComponent (grid);
            grid.onPress = [this] (int i, bool right) { gridPress (i, right); };
            addChildComponent (favBtn); favBtn.onClick = [this] { ask ("fav"); };
            hcNew.onClick = [this] { ask ("generate"); };
            addChildComponent (simpleBtn);
            simpleBtn.setTooltip ("Plain chords from the key, easy to play over (Crate's Simple mode)");
            simpleBtn.onClick = [this] { ask ("generate"); };
            struct SP { juce::Slider* s; double lo, hi, v; const char* tip; };
            for (auto& sp : { SP { &mood, -100, 100, 0, "Mood: darker to the left, brighter to the right" }, SP { &hcSwing, 0, 100, 0, "Swing" },
                              SP { &accentS, 0, 100, 50, "Accent: how much louder the strong beats are" }, SP { &strum, 0, 80, 0, "Strum: roll the notes of each chord" }, SP { &human, 0, 100, 0, "Humanise: loosen timing and velocity" } })
            {
                setupSlider (*sp.s, sp.lo, sp.hi, sp.v);
                sp.s->setTooltip (sp.tip);
                sp.s->onDragEnd = [this] { ask ("update"); };
                sp.s->onValueChange = [this] { feelText(); };
                addChildComponent (*sp.s);
            }
            feelText();
            for (auto* l : { &moodLbl, &swingLbl, &strumLbl, &humanLbl, &accentLbl }) { l->setColour (juce::Label::textColourId, muted); l->setFont (juce::FontOptions (11.0f, juce::Font::bold)); addChildComponent (*l); }
            addAndMakeVisible (trStep);
            trStep.onChange = [this] { render(); };
            addAndMakeVisible (undoBtn); addAndMakeVisible (redoBtn);
            undoBtn.setTooltip ("Back to the chords before");
            redoBtn.setTooltip ("Forward again");
            undoBtn.onClick = [this] { goHistory (-1); };
            redoBtn.onClick = [this] { goHistory (1); };
            addAndMakeVisible (midiOut);
            midiOut.setTooltip ("Send the chords as MIDI while your DAW plays, to any instrument plugin: on that instrument's track, set MIDI From to this track (Crate Bridge)");
            midiOut.onClick = [this] { playBtn.setButtonText (midiOut.getToggleState() ? "Send" : "Play"); if (! midiOut.getToggleState()) proc.setMidiOut (nullptr); render(); };
            layoutMode();
            regenerate();
            if (useCrate()) ask ("generate");
        }
        ~ChordsTool() override { stopTimer(); }
        void refreshFromLibrary() override
        {
            // Crate opened or closed: switch between its engine and the built-in one
            if (useCrate() != shownCrate) { layoutMode(); if (useCrate()) ask ("generate"); else { fromCrate = false; regenerate(); } }
            // follow the session key when it changes
            if (keyBox.getSelectedId() != 100) return;
            const auto k = proc.getSessionKey();
            if (k == lastKey) return;
            lastKey = k;
            const bool minor = k.containsIgnoreCase ("minor");
            if (k.isNotEmpty() && (modeBox.getSelectedId() == 1) != minor) { modeBox.setSelectedId (minor ? 1 : 2, juce::dontSendNotification); fillProgs(); }
            if (useCrate()) { ask ("update"); return; }
            regenerate();
            if (proc.currentTag() == tagChords) render();
            repaint();
        }
        void mouseDown (const juce::MouseEvent& e) override
        {   // click a chord in the roll to swap just that chord (Crate's engine)
            const auto roll = rollArea();
            if (useCrate() || ! fromCrate || stale || ! roll.contains (e.getPosition()) || totalBeats <= 0.0) return;
            const double beat = (e.x - roll.getX()) * totalBeats / juce::jmax (1, roll.getWidth());
            double a0 = 0.0;
            for (int i = 0; i < (int) chordBeats.size(); ++i) { if (beat < a0 + chordBeats[(size_t) i]) { ask ("vary", i); return; } a0 += chordBeats[(size_t) i]; }
        }
        void paint (juce::Graphics& g) override
        {
            title (g, getLocalBounds(), "Chords - " + keyText());
            if (shownCrate)
            {
                g.setColour (muted); g.setFont (juce::FontOptions (11.5f));
                const char* t[] = { "Colour", "Voicing", "Rhythm", "Top line" };
                for (int i = 0; i < 4; ++i) g.drawText (t[i], labSeg[i], juce::Justification::centredLeft, true);
                if (pages.getSelectedId() == 1) for (int q = 0; q < 2; ++q) { g.drawText ("Busy", labBusy[q], juce::Justification::centredRight, true); }
            }
            else { label (g, labKey, "Key"); label (g, labProg, "Progression"); label (g, labSound, "Sound"); label (g, labParts, "Parts and feel"); }
            const auto roll = rollArea();
            if (shownCrate && rollH == 1) return;
            g.setColour (deep);
            g.fillRoundedRectangle (roll.toFloat(), 8.0f);
            if (notes.empty() || totalBeats <= 0.0) return;
            int lo = 127, hi = 0;
            for (auto& n : notes) { lo = juce::jmin (lo, n.pitch); hi = juce::jmax (hi, n.pitch); }
            lo -= 1; hi += 1;
            const int head = shownCrate ? 20 : 0, footH = shownCrate ? 4 : 20;
            const float rows = (float) juce::jmax (12, hi - lo + 1), rh = (float) (roll.getHeight() - head - footH) / rows;
            const float bw = (float) roll.getWidth() / (float) totalBeats;
            g.setColour (line);
            for (int k = 0; k < (int) rows; ++k) if (juce::MidiMessage::isMidiNoteBlack (lo + k)) { g.setColour (juce::Colour (0xff0a0911)); g.fillRect ((float) roll.getX(), (float) roll.getBottom() - footH - (k + 1) * rh, (float) roll.getWidth(), rh); }
            g.setColour (line);
            for (int b = 1; b < (int) totalBeats; ++b) { g.setColour (line.withAlpha (b % 4 ? 0.35f : 1.0f)); g.fillRect ((float) roll.getX() + b * bw, (float) roll.getY() + head, 1.0f, (float) roll.getHeight() - head); }
            for (auto& n : notes)
            {
                const juce::Colour c = n.part == 0 ? gold : n.part == 1 ? violet : accent;
                g.setColour (c.withAlpha (0.4f + 0.6f * n.vel));
                g.fillRoundedRectangle ((float) roll.getX() + (float) n.start * bw, (float) roll.getBottom() - footH - (n.pitch - lo + 1) * rh, juce::jmax (2.0f, (float) n.len * bw - 1.0f), juce::jmax (2.0f, rh - 1.0f), 2.0f);
            }
            g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
            g.setColour (ink);
            if (fromCrate)
            {
                double a0 = 0.0;
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                for (int i = 0; i < names.size() && i < (int) chordBeats.size(); ++i)
                {
                    const int x = (int) (roll.getX() + a0 * bw), w = (int) (chordBeats[(size_t) i] * bw);
                    if (i) { g.setColour (line2); g.fillRect (x, roll.getY(), 1, roll.getHeight()); }
                    g.setColour (i < (int) cards.cards.size() ? ChordCards::hue (cards.cards[(size_t) i].root, cards.cards[(size_t) i].minor) : ink);
                    g.drawFittedText (names[i], x + 6, roll.getY() + 3, juce::jmax (4, w - 9), 15, juce::Justification::left, 1, 0.75f);
                    a0 += chordBeats[(size_t) i];
                }
            }
            else
                for (int i = 0; i < names.size(); ++i)
                    g.drawText (names[i], (int) (roll.getX() + i * 4 * bw) + 6, roll.getBottom() - 18, (int) (4 * bw) - 8, 16, juce::Justification::left);
            if (waiting) { g.setColour (muted); g.setFont (juce::FontOptions (11.0f)); g.drawText ("Asking Crate...", roll.reduced (8), juce::Justification::bottomRight); }
        }
        void resized() override
        {
            auto r = getLocalBounds();
            r.removeFromTop (30);
            if (shownCrate) { layoutCrate (r); return; }
            auto row = r.removeFromTop (16);
            labKey = row.removeFromLeft (310); labProg = row.removeFromLeft (290); labSound = row;
            r.removeFromTop (4);
            int y = flow (r, { { &engineBox, 130 }, { &genreBox, 116 }, { &keyBox, 112 }, { &modeBox, modeBox.width() }, { &progBox, 240 }, { &newProg, 46 }, { &soundBox, 150 } });
            r.setTop (y + 8);
            labParts = r.removeFromTop (16);
            r.removeFromTop (4);
            y = flow (r, { { &sizeBox, 90 }, { &styleBox, 90 }, { &barsBox, 140 }, { &chordsOn, 86 }, { &bassOn, 70 }, { &bassBox, 150 }, { &melodyOn, 86 }, { &melBox, 170 }, { &newMel, 100 } });
            r.setTop (y + 8);
            y = flow (r, { { &playBtn, 80 }, { &undoBtn, 56 }, { &redoBtn, 56 }, { &trStep, 124 }, { &midiOut, 120 }, { &sketchBtn, 86 }, { &dragMidi, 110 } });
            rollTop = y + 12; rollH = 0;
        }
    private:
        // Crate's page: settings, cards, transport, roll, then a page of parts, feel, presets, pads or favourites
        void layoutCrate (juce::Rectangle<int> r)
        {
            int y = flow (r, { { &hcStyle, 108 }, { &keyBox, 104 }, { &modeBox, modeBox.width() }, { &simpleBtn, 78 }, { &hcBars, hcBars.width() }, { &hcNew, 82 } });
            engineBox.setBounds (juce::jmax (0, getWidth() - 126), 0, 126, 26);
            if (y > r.getY() + 30) { hcNew.setBounds (juce::jmax (0, getWidth() - 214), 0, 82, 26); y = r.getY() + 30; }
            r.setTop (y + 6);
            // two labelled rows of choices, side by side when they fit
            SegBox* s[] = { &hcColor, &hcVoicing, &hcRhythm, &hcTop };
            int x = r.getX(), yy = r.getY(), all = 36; for (auto* q : s) all += q->width();
            const bool one = all <= r.getWidth();
            for (int i = 0; i < 4; ++i)
            {
                const int w = juce::jmin (s[i]->width(), r.getWidth());
                if ((x + w > r.getRight() || (i == 2 && ! one)) && x > r.getX()) { x = r.getX(); yy += 50; }
                labSeg[i] = { x + 2, yy, w, 15 }; s[i]->setBounds (x, yy + 16, w, 29); x += w + 12;
            }
            r.setTop (yy + 54);
            cards.setBounds (r.removeFromTop (r.getHeight() < 330 ? 86 : 100));
            r.removeFromTop (8);
            y = flow (r, { { &playBtn, 66 }, { &undoBtn, 50 }, { &redoBtn, 50 }, { &passBtn, 126 }, { &trStep, 108 }, { &midiOut, 92 }, { &sketchBtn, 74 }, { &dragMidi, 84 } });
            r.setTop (y + 8);
            const int page = pages.getSelectedId(), need = 36 + (page == 1 ? 112 : page == 2 ? (r.getWidth() < 640 ? 100 : 96) : page == 4 ? ButtonGrid::heightFor (12, r.getWidth(), 96, 42) : page == 5 ? ButtonGrid::heightFor (8, r.getWidth(), 150, 38) : ButtonGrid::heightFor (juce::jmax (1, (int) presets.size()), r.getWidth(), 112, 38));
            rollTop = r.getY(); rollH = juce::jmin (210, r.getHeight() - need - 8); if (rollH < 44) rollH = 1;   // no room: the cards say it all
            r.setTop (rollTop + (rollH > 1 ? rollH + 8 : 0));
            pages.setBounds (r.getX(), r.getY(), juce::jmin (r.getWidth(), pages.width()), 29);
            favBtn.setBounds (r.getRight() - 150, r.getY(), 150, 29);
            r.removeFromTop (36);
            if (page == 1)
            {
                const int nameW = 92, sndW = juce::jlimit (96, 150, r.getWidth() / 5);
                auto line1 = r.removeFromTop (30); chordsOn.setBounds (line1.removeFromLeft (nameW)); soundBox.setBounds (line1.removeFromLeft (sndW)); line1.removeFromLeft (8); bassNote.setBounds (line1.removeFromLeft (170));
                juce::ToggleButton* t[] = { &bassOn, &melodyOn };
                for (int q = 0; q < 2; ++q)
                {
                    r.removeFromTop (6);
                    auto l = r.removeFromTop (30); auto& G = gens[q];
                    t[q]->setBounds (l.removeFromLeft (nameW)); G.sound.setBounds (l.removeFromLeft (sndW)); l.removeFromLeft (8);
                    G.mode.setBounds (l.removeFromLeft (juce::jmin (G.mode.width(), l.getWidth() / 2))); l.removeFromLeft (6);
                    G.take.setBounds (l.removeFromRight (76)); l.removeFromRight (6);
                    G.style.setBounds (l.removeFromLeft (juce::jmin (140, juce::jmax (80, l.getWidth() - 110)))); labBusy[q] = l.removeFromLeft (juce::jmin (38, l.getWidth())); l.removeFromLeft (2); G.busy.setBounds (l);
                }
            }
            else if (page == 2)
            {
                struct F { juce::Label* l; juce::Slider* s; } f[] = { { &strumLbl, &strum }, { &humanLbl, &human }, { &swingLbl, &hcSwing }, { &accentLbl, &accentS }, { &moodLbl, &mood } };
                const int w = r.getWidth() / 3;
                for (int i = 0; i < 5; ++i) { const juce::Rectangle<int> c (r.getX() + (i % 3) * w, r.getY() + (i / 3) * 46, w - 12, 42); f[i].l->setBounds (c.withHeight (18)); f[i].s->setBounds (c.withTrimmedTop (18).withHeight (22)); }
                ghosts.setBounds (r.getX() + 2 * w, r.getY() + 54, 110, 28);
            }
            else { grid.cellH = page == 4 ? 42 : 38; grid.cellW = page == 4 ? 96 : page == 5 ? 150 : 112; grid.setBounds (r); }
        }
        void partOn (int q) { (q == 0 ? bassOn : melodyOn).setToggleState (true, juce::dontSendNotification); }
        void feelText()
        {
            auto pc = [] (juce::Slider& s) { return juce::String (juce::roundToInt (s.getValue())) + "%"; };
            strumLbl.setText ("Strum  " + juce::String (juce::roundToInt (strum.getValue())) + " ms", juce::dontSendNotification);
            humanLbl.setText ("Humanize  " + pc (human), juce::dontSendNotification);
            swingLbl.setText ("Swing  " + pc (hcSwing), juce::dontSendNotification);
            accentLbl.setText ("Accent  " + pc (accentS), juce::dontSendNotification);
            const int m = juce::roundToInt (mood.getValue());
            moodLbl.setText (juce::String ("Mood  ") + (m < -10 ? "Dark " + juce::String (-m) : m > 10 ? "Bright " + juce::String (m) : juce::String ("Neutral")), juce::dontSendNotification);
        }
        // what the cards ask for
        void cardAct (const juce::String& a, int i, juce::Rectangle<int> where)
        {
            if (a == "hear") { hear (i); return; }
            if (a == "lock" || a == "vary") { ask (a, i); return; }
            if (a == "sug") { sugAt = where; ask ("suggest", i); return; }
            const juce::String nm = i < (int) cards.cards.size() ? cards.cards[(size_t) i].name : juce::String();
            juce::PopupMenu p, m;
            if (i < (int) passes.size())
                for (int b = 1; b <= 2; ++b)
                {
                    juce::PopupMenu sub;
                    auto& t = b == 1 ? p : sub;
                    int k = 0; for (auto& o : passes[(size_t) i]) { t.addItem (100 * b + k++, o.chords + "   " + o.name); }
                    if (b == 2) { p.addSeparator(); p.addSubMenu ("Two beats long", sub); }
                }
            if (a == "menu")
            {
                m.addItem (1, "Hear it"); m.addItem (2, "Lock or unlock"); m.addItem (3, "Swap for a related chord"); m.addItem (4, "What could go here?");
                m.addSubMenu ("Passing chord after it", p); m.addSeparator(); m.addItem (5, "Remove " + nm, cards.cards.size() > 1);
            }
            else { m.addSectionHeader (nm + " to the next chord"); juce::PopupMenu::MenuItemIterator it (p); while (it.next()) m.addItem (it.getItem()); m.addSeparator(); m.addItem (5, "Remove " + nm, cards.cards.size() > 1); }
            m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (where).withTargetComponent (this), [sp = juce::Component::SafePointer<ChordsTool> (this), i, where] (int id)
            {
                if (sp == nullptr || id <= 0) return;
                if (id == 1) sp->hear (i); else if (id == 2) sp->ask ("lock", i); else if (id == 3) sp->ask ("vary", i); else if (id == 4) { sp->sugAt = where; sp->ask ("suggest", i); } else if (id == 5) sp->ask ("remove", i);
                else if (id >= 100 && i < (int) sp->passes.size() && id % 100 < (int) sp->passes[(size_t) i].size()) sp->ask ("passing", i, id / 100, sp->passes[(size_t) i][(size_t) (id % 100)].id);
            });
        }
        void passAll()
        {
            juce::PopupMenu m;
            m.addItem (1, "Choose for me, before every change"); m.addItem (2, "Choose for me, every other change"); m.addSeparator();
            if (! passes.empty()) { int k = 0; for (auto& o : passes[0]) m.addItem (10 + k++, o.name + ": " + o.about); }
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&passBtn), [sp = juce::Component::SafePointer<ChordsTool> (this)] (int id)
            {
                if (sp == nullptr || id <= 0) return;
                if (id < 3) sp->ask ("passall", id, 1, "auto"); else if (! sp->passes.empty() && id - 10 < (int) sp->passes[0].size()) sp->ask ("passall", 1, 1, sp->passes[0][(size_t) (id - 10)].id);
            });
        }
        void showSuggestions (const juce::var& v)
        {
            auto* l = v.getProperty ("sug", juce::var()).getArray();
            if (l == nullptr || l->isEmpty()) return;
            static const char* g[] = { "Lifts the mood", "Sadder, moodier", "Feels like home", "Unexpected, still works" };
            juce::PopupMenu m;
            for (int k = 0; k < 4; ++k)
            {
                bool head = false;
                for (int i = 0; i < l->size(); ++i) if ((int) (*l)[i].getProperty ("g", 0) == k) { if (! head) m.addSectionHeader (g[k]); head = true; m.addItem (i + 1, (*l)[i].getProperty ("name", "").toString() + "   " + (*l)[i].getProperty ("label", "").toString()); }
            }
            m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (sugAt).withTargetComponent (this), [sp = juce::Component::SafePointer<ChordsTool> (this)] (int id) { if (sp != nullptr && id > 0) sp->ask ("sugpick", id - 1); });
        }
        void fillGrid()
        {
            grid.items.clear();
            const int page = pages.getSelectedId();
            if (page == 3) for (auto& x : presets) grid.items.push_back ({ x.first, x.second });
            if (page == 4) for (auto& x : pads) grid.items.push_back ({ x.name, x.num, false, false, ChordCards::hue (x.root, x.minor) });
            if (page == 5) for (int i = 0; i < favs.size(); ++i) grid.items.push_back ({ favs[i].isEmpty() ? juce::String ("Empty") : favs[i], "Slot " + juce::String (i + 1) + (favs[i].isEmpty() ? "" : ", right-click to clear"), false, favs[i].isEmpty() });
            grid.repaint();
        }
        void gridPress (int i, bool right)
        {
            const int page = pages.getSelectedId();
            if (page == 3) ask ("preset", i);
            else if (page == 4 && i < (int) pads.size()) once (pads[(size_t) i].notes, pads[(size_t) i].name);
            else if (page == 5 && i < favs.size() && favs[i].isNotEmpty()) ask (right ? "clearslot" : "recall", i);
        }
        void hear (int i)
        {
            double a = 0.0; for (int j = 0; j < i && j < (int) chordBeats.size(); ++j) a += chordBeats[(size_t) j];
            if (i >= (int) chordBeats.size()) return;
            juce::Array<int> p; for (auto& n : allChordNotes) if (n.start >= a - 0.01 && n.start < a + chordBeats[(size_t) i] - 0.01) p.addIfNotAlreadyThere (n.pitch);
            once (p, names[i]);
        }
        // one chord, now, through the chords' sound
        void once (const juce::Array<int>& p, const juce::String& nm)
        {
            if (p.isEmpty()) return;
            const double sr = proc.renderRate(); const int total = (int) (sr * 1.8), len = (int) (sr * 1.3);
            juce::AudioBuffer<float> out (2, total); out.clear();
            for (int n : p) chordNote (out, total, sr, 0, len, n, 0.8f);
            limit (out);
            proc.playRendered (std::move (out), nm, false, 0.0, 0);
        }
        void chordNote (juce::AudioBuffer<float>& out, int total, double sr, int st, int ln, int pitch, float vel)
        {
            const int snd = soundBox.getSelectedId();
            const float gain = 0.9f / std::sqrt ((float) juce::jmax (3, sizeBox.getSelectedId()));
            if (snd == 10 && sample.getNumSamples() > 1)
                mus::renderSampleNote (out.getWritePointer (0), out.getWritePointer (1), total, sample.getReadPointer (0), sample.getReadPointer (juce::jmin (1, sample.getNumChannels() - 1)), sample.getNumSamples(),
                                       st, ln, std::pow (2.0, (pitch + trStep.value - sampleRoot) / 12.0), vel * gain, (int) (0.1 * sr));
            else mus::renderNote (out.getWritePointer (0), out.getWritePointer (1), total, sr, st, ln, pitch + trStep.value, vel * gain, snd == 10 ? (int) mus::Keys : snd == 4 ? (int) mus::Bell : snd - 1);
        }
        bool useCrate() const { return engineBox.getSelectedId() == 1 && proc.isCrateConnected(); }
        void layoutMode()
        {
            const bool c = useCrate();
            for (auto* x : { (juce::Component*) &hcStyle, (juce::Component*) &hcColor, (juce::Component*) &hcVoicing, (juce::Component*) &hcRhythm, (juce::Component*) &hcBars, (juce::Component*) &hcNew,
                             (juce::Component*) &simpleBtn, (juce::Component*) &hcTop, (juce::Component*) &cards, (juce::Component*) &passBtn, (juce::Component*) &pages }) x->setVisible (c);
            const int page = c ? pages.getSelectedId() : 0;
            for (auto* x : { (juce::Component*) &mood, (juce::Component*) &hcSwing, (juce::Component*) &strum, (juce::Component*) &human, (juce::Component*) &accentS, (juce::Component*) &ghosts,
                             (juce::Component*) &moodLbl, (juce::Component*) &swingLbl, (juce::Component*) &strumLbl, (juce::Component*) &humanLbl, (juce::Component*) &accentLbl }) x->setVisible (page == 2);
            for (auto& G : gens) { for (auto* x : { (juce::Component*) &G.mode, (juce::Component*) &G.style, (juce::Component*) &G.busy, (juce::Component*) &G.take, (juce::Component*) &G.sound }) x->setVisible (page == 1); G.style.setAlpha (G.mode.getSelectedId() == 2 ? 1.0f : 0.5f); G.busy.setAlpha (G.mode.getSelectedId() == 2 ? 1.0f : 0.5f); }
            bassNote.setVisible (page == 1); grid.setVisible (page >= 3); favBtn.setVisible (page == 5);
            for (auto* x : { (juce::Component*) &chordsOn, (juce::Component*) &bassOn, (juce::Component*) &melodyOn, (juce::Component*) &soundBox }) x->setVisible (! c || page == 1);
            bassOn.setButtonText (c ? "Bass line" : "Bass"); hcNew.setButtonText (c ? "Generate" : "New");
            fillGrid();
            for (auto* x : { (juce::Component*) &genreBox, (juce::Component*) &progBox, (juce::Component*) &newProg, (juce::Component*) &sizeBox, (juce::Component*) &styleBox,
                             (juce::Component*) &barsBox, (juce::Component*) &bassBox, (juce::Component*) &melBox, (juce::Component*) &newMel }) x->setVisible (! c);
            shownCrate = c;
            resized();
            repaint();
        }
        // ask Crate's engine for a progression; the answer comes back in chords-res.json
        void ask (const juce::String& action, int index = -1, int amount = 0, const juce::String& kind = {})
        {
            if (! useCrate()) { if (shownCrate) layoutMode(); fromCrate = false; regenerate(); render(); return; }
            juce::DynamicObject::Ptr o = new juce::DynamicObject();
            reqSeq = (int) (juce::Time::getMillisecondCounter() % 1000000000u);
            o->setProperty ("seq", reqSeq);
            o->setProperty ("action", action);
            if (index >= 0) o->setProperty ("index", index);
            if (amount != 0) o->setProperty ("amount", amount);
            if (kind.isNotEmpty()) o->setProperty ("kind", kind);
            o->setProperty ("top", hcTop.getSelectedId() - 1);
            o->setProperty ("accent", (int) accentS.getValue());
            o->setProperty ("ghosts", ghosts.getToggleState() ? 1 : 0);
            o->setProperty ("bass", bassNote.getToggleState() ? 1 : 0);
            juce::Array<juce::var> gv;
            for (auto& G : gens) { juce::DynamicObject::Ptr q = new juce::DynamicObject(); q->setProperty ("on", G.mode.getSelectedId() == 2 ? 1 : 0); q->setProperty ("style", G.style.getSelectedId() - 1); q->setProperty ("dens", G.busy.getValue()); q->setProperty ("seed", G.seed); gv.add (juce::var (q.get())); }
            o->setProperty ("gen", gv);
            o->setProperty ("style", hcStyle.getSelectedId() - 1);
            o->setProperty ("color", hcColor.getSelectedId() - 1);
            o->setProperty ("voicing", hcVoicing.getSelectedId() - 1);
            o->setProperty ("rhythm", hcRhythm.getSelectedId() - 1);
            o->setProperty ("bars", hcBars.getSelectedId());
            o->setProperty ("root", rootPc());
            o->setProperty ("minor", minor());
            o->setProperty ("bpm", proc.renderBpm());
            o->setProperty ("simple", simpleBtn.getToggleState() ? 1 : 0);
            o->setProperty ("mood", (int) mood.getValue());
            o->setProperty ("swing", (int) hcSwing.getValue());
            o->setProperty ("strum", (int) strum.getValue());
            o->setProperty ("human", (int) human.getValue());
            auto dir = CrateBridgeProcessor::bridgeDir();
            auto tmp = dir.getChildFile ("chords-req.tmp");
            tmp.replaceWithText (juce::JSON::toString (juce::var (o.get()), true));
            tmp.moveFileTo (dir.getChildFile ("chords-req.json"));
            waiting = true; waitedMs = 0;
            startTimer (60);
            repaint();
        }
        void timerCallback() override
        {
            waitedMs += 60;
            auto f = CrateBridgeProcessor::bridgeDir().getChildFile ("chords-res.json");
            if (f.existsAsFile())
            {
                auto v = juce::JSON::parse (f.loadFileAsString());
                if (v.isObject() && (int) v.getProperty ("seq", -1) == reqSeq) { stopTimer(); waiting = false; takeCrate (v); return; }
            }
            if (waitedMs > 2500)
            {   // Crate didn't answer: use the built-in generator
                stopTimer(); waiting = false; fromCrate = false;
                regenerate(); render();
            }
        }
        void takeCrate (const juce::var& v)
        {
            if (v.getProperty ("sug", juce::var()).isArray()) { showSuggestions (v); return; }
            notes.clear(); names.clear(); numerals.clear(); chordBeats.clear(); cards.cards.clear(); allChordNotes.clear();
            if (auto* ch0 = v.getProperty ("chords", juce::var()).getArray())
                for (auto& c : *ch0) cards.cards.push_back ({ c.getProperty ("name", "").toString(), c.getProperty ("num", "").toString(), (double) c.getProperty ("beats", 4.0), (int) c.getProperty ("root", 0), (bool) c.getProperty ("min", false), (bool) c.getProperty ("lock", false) });
            if (auto* a = v.getProperty ("pass", juce::var()).getArray())
            {
                passes.clear();
                for (auto& c : *a) { std::vector<Pass> l; if (auto* q = c.getArray()) for (auto& o : *q) l.push_back ({ o.getProperty ("id", "").toString(), o.getProperty ("name", "").toString(), o.getProperty ("about", "").toString(), o.getProperty ("chords", "").toString() }); passes.push_back (std::move (l)); }
            }
            if (auto* a = v.getProperty ("presets", juce::var()).getArray()) { presets.clear(); for (auto& c : *a) presets.push_back ({ c[0].toString(), c[1].toString() }); }
            if (auto* a = v.getProperty ("favs", juce::var()).getArray()) { favs.clear(); for (auto& c : *a) favs.add (c.toString()); }
            if (auto* a = v.getProperty ("pads", juce::var()).getArray())
            {
                pads.clear();
                for (auto& c : *a) { PadChord q { c.getProperty ("name", "").toString(), c.getProperty ("num", "").toString(), (int) c.getProperty ("root", 0), (bool) c.getProperty ("min", false), {} }; if (auto* n = c.getProperty ("notes", juce::var()).getArray()) for (auto& x : *n) q.notes.add ((int) x); pads.push_back (std::move (q)); }
            }
            if (v.hasProperty ("bars")) hcBars.setSelectedId ((int) v.getProperty ("bars", 4));
            fillGrid(); cards.repaint();
            if (auto* ch = v.getProperty ("chords", juce::var()).getArray())
                for (auto& c : *ch) { names.add (c.getProperty ("name", "").toString()); numerals.add (c.getProperty ("num", "").toString()); chordBeats.push_back ((double) c.getProperty ("beats", 4.0)); }
            totalBeats = juce::jmax (1.0, (double) v.getProperty ("total", 16.0));
            const bool on[] = { chordsOn.getToggleState(), bassOn.getToggleState(), melodyOn.getToggleState() };
            if (auto* parts = v.getProperty ("ev", juce::var()).getArray())
                for (int p = 0; p < juce::jmin (3, parts->size()); ++p)
                {
                    if (! on[p] && p > 0) continue;
                    if (auto* ev = (*parts)[p].getArray())
                        for (auto& e : *ev)
                            if (auto* a = e.getArray(); a != nullptr && a->size() >= 4)
                            {
                                mus::Note n;
                                n.pitch = juce::jlimit (0, 127, (int) (*a)[0]);
                                n.start = (double) (*a)[1];
                                n.len = juce::jmax (0.05, (double) (*a)[2]);
                                n.vel = juce::jlimit (0.05f, 1.0f, (float) (double) (*a)[3] / 127.0f);
                                n.part = p;
                                if (p == 0) allChordNotes.push_back (n);
                                if (on[p]) notes.push_back (n);
                            }
                }
            fromCrate = true;
            stale = false;
            remember();
            repaint();
            render();
        }
        // undo / redo: every progression you've had
        struct Snap { std::vector<mus::Note> notes; juce::StringArray names, numerals; std::vector<double> beats; double total = 16.0; bool crate = false; std::vector<ChordCards::Card> cards; };
        std::vector<Snap> hist;
        int hpos = -1;
        void remember()
        {
            if (restoring) return;
            if (hpos + 1 < (int) hist.size()) hist.erase (hist.begin() + hpos + 1, hist.end());
            hist.push_back ({ notes, names, numerals, chordBeats, totalBeats, fromCrate, cards.cards });
            if (hist.size() > 40) hist.erase (hist.begin());
            hpos = (int) hist.size() - 1;
            undoBtn.setEnabled (hpos > 0 || fromCrate); redoBtn.setEnabled (fromCrate);
        }
        void goHistory (int d)
        {
            if (useCrate() && fromCrate) { ask (d < 0 ? "undo" : "redo"); return; }   // Crate keeps its own history, so the cards stay live
            const int to = hpos + d;
            if (to < 0 || to >= (int) hist.size()) return;
            hpos = to;
            const auto& h = hist[(size_t) hpos];
            notes = h.notes; names = h.names; numerals = h.numerals; chordBeats = h.beats; totalBeats = h.total; fromCrate = h.crate;
            stale = true;   // Crate's engine has moved on: clicking a chord to swap it waits for the next new one
            undoBtn.setEnabled (hpos > 0); redoBtn.setEnabled (hpos + 1 < (int) hist.size());
            restoring = true;
            repaint();
            render();
            restoring = false;
        }
        // MIDI out: the same notes, for an instrument plugin on another track
        void pushMidi()
        {
            if (! midiOut.getToggleState()) return;
            MidiLoop::Ptr m = new MidiLoop();
            for (auto& n : notes) m->notes.push_back ({ n.pitch + trStep.value, n.start, n.len, n.vel });
            m->beats = totalBeats;
            m->name = "Chords";
            proc.setMidiOut (m);
        }
        juce::Rectangle<int> rollArea() const { return { 0, rollTop, getWidth(), rollH > 0 ? rollH : juce::jlimit (90, 220, getHeight() - rollTop - 4) }; }
        bool minor() const { return modeBox.getSelectedId() == 1; }
        int rootPc() const
        {
            if (keyBox.getSelectedId() != 100) return keyBox.getSelectedId() - 1;
            const auto k = proc.getSessionKey().upToFirstOccurrenceOf (" ", false, false);
            const int i = mus::keyIndex (k.toRawUTF8());
            return i < 0 ? 9 : i;   // A minor when there's no session key
        }
        juce::String keyText() const
        {
            juce::String src;
            const bool session = keyBox.getSelectedId() == 100 && proc.getSessionKey (&src).isNotEmpty();
            return juce::String (mus::noteName (rootPc())) + (minor() ? " minor" : " major") + (session ? " (from " + src + ")" : juce::String());
        }
        void fillProgs()
        {
            const int prev = progBox.getSelectedId();
            progBox.clear (juce::dontSendNotification);
            const auto& p = mus::progressions();
            int first = 0;
            for (int i = 0; i < (int) p.size(); ++i)
                if (p[(size_t) i].minor == minor()) { progBox.addItem (p[(size_t) i].name, i + 1); if (! first) first = i + 1; }
            progBox.setSelectedId (progBox.indexOfItemId (prev) >= 0 ? prev : first, juce::dontSendNotification);
        }
        void changed()
        {
            if ((progBox.getSelectedId() > 0) && mus::progressions()[(size_t) progBox.getSelectedId() - 1].minor != minor()) fillProgs();
            if (soundBox.getSelectedId() == 10)
            {
                auto s = selected();
                if (s.isObject() && s.getProperty ("p", "") != samplePath)
                {
                    juce::AudioBuffer<float> b;
                    if (proc.readSound (juce::File (s.getProperty ("p", "").toString()), b))
                    {
                        sample = std::move (b);
                        samplePath = s.getProperty ("p", "").toString();
                        const int k = mus::keyIndex (s.getProperty ("key", "").toString().toRawUTF8());
                        sampleRoot = 60 + (k < 0 ? 0 : k);
                    }
                }
            }
            if (useCrate()) { ask ("update"); return; }
            if (shownCrate) layoutMode();
            fromCrate = false;
            regenerate();
            render();
        }
        void regenerate()
        {
            mus::ChordParams cp;
            cp.root = rootPc();
            cp.minor = minor();
            cp.prog = juce::jmax (0, progBox.getSelectedId() - 1);
            cp.size = sizeBox.getSelectedId();
            cp.style = styleBox.getSelectedId() - 1;
            cp.chords = chordsOn.getToggleState();
            cp.bass = bassOn.getToggleState();
            cp.melody = melodyOn.getToggleState();
            cp.melodySeed = seed;
            cp.bassStyle = bassBox.getSelectedId() - 1;
            cp.melStyle = melBox.getSelectedId() - 1;
            cp.barsPerChord = juce::jmax (1, barsBox.getSelectedId());
            notes = mus::generate (cp, totalBeats);
            stale = false;
            // chord names, one per bar
            names.clear();
            const auto& pr = mus::progressions()[(size_t) cp.prog];
            for (int i = 0; i < pr.n; ++i)
            {
                const auto t = mus::chordTones (pr.minor, pr.deg[i], 4);
                const int third = (t[1] - t[0] + 12) % 12, fifth = (t[2] - t[0] + 12) % 12, sev = (t[3] - t[0] + 12) % 12;
                juce::String q = third == 3 ? (fifth == 6 ? "dim" : "m") : "";
                if (cp.size >= 4) q = third == 3 ? (fifth == 6 ? "m7b5" : "m7") : (sev == 11 ? "maj7" : "7");
                if (cp.size == 5) q = q.replace ("7", "9");
                names.add (juce::String (mus::noteName (cp.root + t[0])) + q);
                for (int pad = 1; pad < cp.barsPerChord; ++pad) names.add ("");
            }
            remember();
            repaint();
        }
        void render()
        {
            if (notes.empty()) { proc.stopSound(); return; }
            pushMidi();
            if (midiOut.getToggleState())
            {   // the instrument plays it: the Bridge stays quiet so the two don't double up
                proc.disarm (tagChords);
                if (proc.currentTag() == tagChords) proc.stopSound();
                return;
            }
            const double bpm = proc.renderBpm(), sr = proc.renderRate(), spb = 60.0 / bpm * sr;
            const int total = (int) std::round (totalBeats * spb);
            juce::AudioBuffer<float> out (2, total);
            out.clear();
            for (auto& n : notes)
            {
                const int st = (int) std::round (n.start * spb), ln = (int) std::round (n.len * spb);
                if (n.part == 0) chordNote (out, total, sr, st, ln, n.pitch, n.vel);
                else mus::renderNote (out.getWritePointer (0), out.getWritePointer (1), total, sr, st, ln, n.pitch + trStep.value, n.vel * 0.8f, gens[n.part - 1].sound.getSelectedId() - 1);
            }
            limit (out);
            emit (std::move (out), "Chords " + (names.isEmpty() ? juce::String() : names[0]), totalBeats, tagChords, gold);
        }
        juce::File midiFile()
        {
            juce::Array<juce::Array<mus::Note>> tracks;
            tracks.resize (3);
            for (auto n : notes) { n.pitch += trStep.value; tracks.getReference (juce::jlimit (0, 2, n.part)).add (n); }
            juce::Array<juce::Array<mus::Note>> used;
            for (auto& t : tracks) if (! t.isEmpty()) used.add (t);
            return writeMidi ("Crate chords " + juce::String (mus::noteName (rootPc())) + (minor() ? "m" : ""), used, proc.renderBpm());
        }
        std::vector<mus::Note> notes;
        double totalBeats = 16.0;
        juce::StringArray names, numerals;
        std::vector<double> chordBeats;
        struct Pass { juce::String id, name, about, chords; };
        struct PadChord { juce::String name, num; int root = 0; bool minor = false; juce::Array<int> notes; };
        struct Gen { SegBox mode; juce::ComboBox style, sound; juce::Slider busy; juce::TextButton take { "New take" }; int seed = 1; };
        std::vector<std::vector<Pass>> passes;
        std::vector<std::pair<juce::String, juce::String>> presets;
        std::vector<PadChord> pads;
        juce::StringArray favs;
        std::vector<mus::Note> allChordNotes;
        Gen gens[2];
        ChordCards cards;
        ButtonGrid grid;
        SegBox pages, hcTop, hcColor, hcVoicing, hcRhythm, hcBars, modeBox;
        juce::TextButton passBtn { "+ Passing chords" }, favBtn { "Save to favourites" };
        juce::ToggleButton bassNote { "Bass note in chords" }, ghosts { "Ghost hits" };
        juce::Slider accentS;
        juce::Label accentLbl;
        juce::Rectangle<int> labSeg[4], labBusy[2], sugAt;
        int rollH = 0;
        juce::ComboBox engineBox, hcStyle;
        juce::TextButton hcNew { "New" };
        bool fromCrate = false, waiting = false, shownCrate = false, stale = false, restoring = false;
        juce::ToggleButton simpleBtn { "Simple" }, midiOut { "MIDI out" };
        juce::Slider mood, hcSwing, strum, human;
        juce::Label moodLbl { {}, "MOOD" }, swingLbl { {}, "SWING" }, strumLbl { {}, "STRUM" }, humanLbl { {}, "HUMAN" };
        PitchStepper trStep;
        juce::TextButton undoBtn { "Undo" }, redoBtn { "Redo" };
        int reqSeq = -1, waitedMs = 0;
        juce::uint32 seed = 1;
        juce::String lastKey = "-", samplePath;
        juce::AudioBuffer<float> sample;
        int sampleRoot = 60, rollTop = 200;
        juce::ComboBox keyBox, progBox, sizeBox, styleBox, soundBox, bassBox, melBox, barsBox, genreBox;
        juce::TextButton newProg { "New" };
        juce::Rectangle<int> labParts;
        // a genre sets the progression, voicing, rhythm and parts it usually has
        void applyGenre()
        {
            const int gi = genreBox.getSelectedId() - 1;
            if (gi < 0) return;
            const auto& g = mus::chordGenres()[(size_t) gi];
            if (keyBox.getSelectedId() != 100 || proc.getSessionKey().isEmpty()) { modeBox.setSelectedId (g.minor ? 1 : 2, juce::dontSendNotification); fillProgs(); }
            sizeBox.setSelectedId (juce::jlimit (3, 5, g.size), juce::dontSendNotification);
            styleBox.setSelectedId (g.style + 1, juce::dontSendNotification);
            bassBox.setSelectedId (g.bass + 1, juce::dontSendNotification);
            melBox.setSelectedId (g.mel + 1, juce::dontSendNotification);
            randomProg();
        }
        void randomProg()
        {
            juce::Array<int> ok;
            const int gi = genreBox.getSelectedId() - 1;
            if (gi >= 0) for (int p : mus::chordGenres()[(size_t) gi].progs) if (mus::progressions()[(size_t) p].minor == minor() && p + 1 != progBox.getSelectedId()) ok.add (p);
            if (ok.isEmpty()) for (int i = 0; i < (int) mus::progressions().size(); ++i) if (mus::progressions()[(size_t) i].minor == minor() && i + 1 != progBox.getSelectedId()) ok.add (i);
            if (ok.isEmpty()) return;
            progBox.setSelectedId (ok[juce::Random::getSystemRandom().nextInt (ok.size())] + 1, juce::dontSendNotification);
            changed();
        }
        juce::ToggleButton chordsOn { "Chords" }, bassOn { "Bass" }, melodyOn { "Melody" };
        juce::TextButton newMel { "New melody" }, playBtn { "Play" };
        DragOut dragMidi { "Drag MIDI", [this] { return midiFile(); } };
        juce::Rectangle<int> labKey, labProg, labSound;
    };

    /* ======================================================================
       Kit: PocketKit's drum machine, like a drum lane in Crate: sound controls per drum,
       library one-shots you can cycle (genre-accurate), and drops from Browse or Finder
       ====================================================================== */
    class KitTool : public Tool, public juce::FileDragAndDropTarget
    {
    public:
        KitTool (CrateBridgeProcessor& p, std::function<juce::var()> sel) : Tool (p, std::move (sel))
        {
            addAndMakeVisible (genreBox);
            for (int i = 0; i < pk::kNumGenres; ++i) genreBox.addItem (pk::genreProfile (i).name, i + 1);
            genreBox.setSelectedId (2, juce::dontSendNotification);
            genreBox.onChange = [this] { newBoth(); };
            addAndMakeVisible (beatBtn); beatBtn.onClick = [this] { newBeat(); render(); };
            addAndMakeVisible (kitBtn); kitBtn.onClick = [this] { newKit(); loadVoiceControls(); render(); };
            addAndMakeVisible (bothBtn); bothBtn.onClick = [this] { newBoth(); };
            addAndMakeVisible (libBtn);
            libBtn.setTooltip ("Fill every row with one-shots from your library that fit the genre");
            libBtn.onClick = [this] { fromLibrary(); };
            addAndMakeVisible (clearBtn);
            clearBtn.onClick = [this] { for (auto& r : steps) for (auto& s : r) s = 0.0f; repaint(); render(); };
            // length, bars and fills
            addAndMakeVisible (barsBox);
            barsBox.addItem ("1 bar", 1); barsBox.addItem ("2 bars", 2); barsBox.addItem ("4 bars", 4);
            barsBox.setSelectedId (1, juce::dontSendNotification);
            barsBox.setTooltip ("How long the beat is before it repeats");
            barsBox.onChange = [this] { setKitBars (barsBox.getSelectedId()); };
            for (int i = 0; i < 4; ++i)
            {
                auto* c = barChips.add (new Chip ("Bar " + juce::String (i + 1)));
                c->onClick = [this, i] { showBar (i); };
                addChildComponent (c);
            }
            barChips[0]->setToggleState (true, juce::dontSendNotification);
            for (auto* c : { &fillType, &fillLen }) addAndMakeVisible (*c);
            const char* ft[] = { "Snare roll", "Tom run", "Build", "Drop", "Stutter", "Shuffle" };
            for (int i = 0; i < 6; ++i) fillType.addItem (ft[i], i + 1);
            fillType.setSelectedId (1, juce::dontSendNotification);
            fillLen.addItem ("Last beat", 4); fillLen.addItem ("Last 2 beats", 8); fillLen.addItem ("Last half", 12);
            fillLen.setSelectedId (8, juce::dontSendNotification);
            fillType.onChange = [this] { if (hasFill) makeFill(); };
            fillLen.onChange = [this] { if (hasFill) makeFill(); };
            addAndMakeVisible (fillBtn);
            fillBtn.setTooltip ("A fill at the end of the last bar (press again for another)");
            fillBtn.onClick = [this] { fillSeed = (juce::uint32) juce::Random::getSystemRandom().nextInt(); makeFill(); };
            addAndMakeVisible (noFillBtn);
            noFillBtn.onClick = [this] { removeFill(); };
            addAndMakeVisible (primary (&playBtn));
            playBtn.onClick = [this] { if (proc.currentTag() == tagKit) proc.stopSound(); else render(); };
            addAndMakeVisible (midiBtn);
            midiBtn.setTooltip ("Play this kit from your DAW (General MIDI drum notes: C1 kick, D1 snare, F#1 hat ...)");
            midiBtn.onClick = [this] { toMidi(); };
            setupSlider (swing, 0.0, 0.5, 0.0);
            swing.onDragEnd = [this] { render(); };
            addAndMakeVisible (swing);

            // the selected drum
            for (auto* b : { &prevS, &nextS, &optsBtn, &useSelBtn, &synthBtn, &rollBtn, &growBtn }) addAndMakeVisible (*b);
            growBtn.setTooltip ("Breed new sounds from the one on this drum, like Grow in Crate");
            growBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2f5a2b));
            growBtn.onClick = [this] { openGrow (selV); };
            addChildComponent (growPanel);
            growPanel.onClose = [this] { growPanel.setVisible (false); };
            growPanel.onPlay = [this] (const std::vector<float>& x) { proc.playRendered (stereo (x), "Grow", false, 0.0); };
            growPanel.onUse = [this] (const pk::Gene& g, const std::vector<float>& x) { useGrown (g, x); };
            prevS.setTooltip ("Previous one-shot from your library for this drum");
            nextS.setTooltip ("Next one-shot from your library for this drum");
            prevS.onClick = [this] { cycle (selV, -1); };
            nextS.onClick = [this] { cycle (selV, 1); };
            optsBtn.onClick = [this] { showOptions (selV); };
            useSelBtn.onClick = [this] { useSelectedOn (selV); };
            synthBtn.onClick = [this] { samples[selV] = nullptr; sampleNames.set (selV, {}); afterChange (selV); };
            rollBtn.setTooltip ("A new synth sound for this drum, in the genre");
            rollBtn.onClick = [this] { juce::Random r; pk::Rng rng ((juce::uint64) r.nextInt64()); pk::VoiceParams tmp[pk::kNumVoices]; pk::generateKit (pk::genreProfile (genre), rng, tmp); params[selV] = tmp[selV]; samples[selV] = nullptr; sampleNames.set (selV, {}); loadVoiceControls(); afterChange (selV); };
            // the Break row, the Perc loop row, the kit folder and the Drum Rack
            for (auto* b : { &brPrev, &brNext, &brNew, &lpPrev, &lpNext, &saveKitBtn }) addAndMakeVisible (*b);
            addAndMakeVisible (dragRack);
            brPrev.setTooltip ("Previous break (Amen, Funky, Think, Boogie)");
            brNext.setTooltip ("Next break");
            brPrev.onClick = [this] { brIdx = (brIdx + 3) % 4; brOn = true; render(); repaint(); };
            brNext.onClick = [this] { brIdx = (brIdx + 1) % 4; brOn = true; render(); repaint(); };
            brNew.setTooltip ("A new chop of the break, with new break drums");
            brNew.onClick = [this] { newBreak(); render(); repaint(); };
            lpPrev.setTooltip ("Previous percussion loop from your library that suits the genre");
            lpNext.setTooltip ("Next percussion loop from your library that suits the genre");
            lpPrev.onClick = [this] { cycleLoop (-1); };
            lpNext.onClick = [this] { cycleLoop (1); };
            saveKitBtn.setTooltip ("Save the kit's sounds, loops, MIDI and an Ableton Drum Rack to Music/Crate/PocketKit kits, then show the folder");
            saveKitBtn.onClick = [this] { auto r = exportKit(); if (r.dir.isDirectory()) r.dir.revealToUser(); repaint(); };
            const char* kn[] = { "Level", "Tune", "Decay", "Tone", "Punch", "Grit", "Pan", "Drive", "Output", "Break", "Perc loop", "Room" };
            const double lo[] = { 0, -12, 0.1, 0, 0, 0, -1, 0, -24, 0, 0, 0 }, hi[] = { 1, 12, 4, 1, 1, 1, 1, 1, 6, 1.2, 1.2, 1 };
            for (int i = 0; i < 12; ++i)
            {
                auto* s = knobs.add (new juce::Slider());
                setupSlider (*s, lo[i], hi[i], 0.0);
                s->setColour (juce::Slider::trackColourId, i >= 9 ? gold : i >= 7 ? violet : accent);
                s->onValueChange = [this, i] { storeKnob (i); };
                s->onDragEnd = [this] { if (proc.currentTag() == tagKit) render(); };
                addAndMakeVisible (s);
                knobNames.add (kn[i]);
            }
            newBoth (false);
            loadVoiceControls();
        }

        // drop a sample (from Browse or Finder) on a row
        bool isInterestedInFileDrag (const juce::StringArray& files) override
        {
            for (auto& f : files) if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".aif") || f.endsWithIgnoreCase (".aiff") || f.endsWithIgnoreCase (".flac") || f.endsWithIgnoreCase (".mp3")) return true;
            return false;
        }
        void fileDragMove (const juce::StringArray&, int, int y) override { int v = rowAt (y); if (v > 7) v = -1; if (v != dropRow) { dropRow = v; repaint(); } }
        void fileDragExit (const juce::StringArray&) override { dropRow = -1; repaint(); }
        void filesDropped (const juce::StringArray& files, int, int y) override
        {
            const int v = rowAt (y);
            dropRow = -1;
            if (v >= 0 && v < 8) loadSample (v, juce::File (files[0]), juce::File (files[0]).getFileNameWithoutExtension());
            repaint();
        }
        void useSelectedOn (int v)
        {
            auto s = selected();
            if (s.isObject()) loadSample (v, juce::File (s.getProperty ("p", "").toString()), s.getProperty ("n", "").toString());
        }

        void paint (juce::Graphics& g) override
        {
            title (g, getLocalBounds(), juce::String ("Pocket Kit - ") + pk::genreProfile (genre).name + (kitBars > 1 ? "  (editing bar " + juce::String (editBar + 1) + " of " + juce::String (kitBars) + (hasFill && editBar == kitBars - 1 ? ", with the fill" : "") + ")" : juce::String (hasFill ? "  (with a fill)" : "")));
            label (g, swingLabel, "Swing");
            label (g, selLabel, juce::String ("Selected: ") + pk::voiceName (selV) + (samples[selV] != nullptr ? " - " + sampleNames[selV] : juce::String (" - synth")) + (cands > 0 ? " (" + juce::String (candAt) + " of " + juce::String (cands) + ")" : juce::String()));
            for (int i = 0; i < knobs.size(); ++i) { g.setColour (muted); g.setFont (juce::FontOptions (10.5f)); g.drawText (knobNames[i], knobs[i]->getBounds().translated (0, -13).withHeight (13), juce::Justification::centredLeft, true); }
            midiBtn.setToggleState (proc.samplerOwner == tagKit, juce::dontSendNotification);
            const auto gr = gridArea();
            const float rh = (float) gr.getHeight() / 10.0f, sw = (float) (gr.getWidth() - nameW) / 16.0f;
            paintExtraRows (g, gr, rh, sw);
            for (int v = 0; v < 8; ++v)
            {
                auto nameR = juce::Rectangle<float> ((float) gr.getX(), (float) gr.getY() + (float) v * rh + 2.0f, (float) nameW - 6.0f, rh - 4.0f);
                const bool sampled = samples[v] != nullptr;
                g.setColour (dropRow == v ? violet.withAlpha (0.5f) : v == selV ? panel2 : panel);
                g.fillRoundedRectangle (nameR, 6.0f);
                if (dropRow == v || v == selV) { g.setColour (dropRow == v ? lilac : accent.withAlpha (0.8f)); g.drawRoundedRectangle (nameR, 6.0f, 1.5f); }
                g.setColour (sampled ? gold : ink);
                g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
                g.drawFittedText (sampled ? sampleNames[v] : juce::String (pk::voiceName (v)), nameR.toNearestInt().reduced (8, 0), juce::Justification::centredLeft, 1);
                for (int s = 0; s < 16; ++s)
                {
                    auto cell = juce::Rectangle<float> ((float) gr.getX() + (float) nameW + (float) s * sw + 1.5f, (float) gr.getY() + (float) v * rh + 2.0f, sw - 3.0f, rh - 4.0f);
                    g.setColour (s % 4 == 0 ? panel2 : panel);
                    g.fillRoundedRectangle (cell, 4.0f);
                    if (steps[v][s] > 0.0f)
                    {
                        g.setColour (instColour (v >= pk::ClosedHat && v != pk::Tom ? "Percussion" : "Drums").withAlpha (0.45f + 0.55f * steps[v][s]));
                        g.fillRoundedRectangle (cell.reduced (1.0f), 4.0f);
                    }
                }
            }
            note (g, gr.translated (0, gr.getHeight() + 4).withHeight (48), "Click a row name to select and hear it. Drop a sample on a row name, or double-click it to use the sound selected in Browse. Shift-click a step for a soft hit. Break: click a step to turn its slice on or off, shift-click to change the slice. Click Break or Perc loop to switch it on or off."
                  + (rackNote.isNotEmpty() ? "\n" + rackNote : juce::String()));
        }
        void resized() override
        {
            auto r = getLocalBounds();
            r.removeFromTop (30);
            int y = flow (r, { { &genreBox, 140 }, { &bothBtn, 90 }, { &beatBtn, 84 }, { &kitBtn, 94 }, { &libBtn, 130 }, { &clearBtn, 60 } });
            r.setTop (y + 8);
            y = flow (r, { { &playBtn, 74 }, { &midiBtn, 120 }, { &sketchBtn, 86 }, { &dragRack, 150 }, { &saveKitBtn, 120 } });
            r.setTop (y + 8);
            y = flow (r, { { &brPrev, 30 }, { &brNext, 30 }, { &brNew, 96 }, { &lpPrev, 30 }, { &lpNext, 30 } });
            r.setTop (y + 8);
            {
                std::vector<std::pair<juce::Component*, int>> items { { &barsBox, 84 } };
                if (kitBars > 1) for (int i = 0; i < kitBars; ++i) items.push_back ({ barChips[i], barChips[i]->idealWidth() });
                for (auto it : std::initializer_list<std::pair<juce::Component*, int>> { { &fillType, 110 }, { &fillLen, 110 }, { &fillBtn, 76 }, { &noFillBtn, 70 } }) items.push_back (it);
                int x = r.getX(); y = r.getY();
                for (auto& it : items) { if (x + it.second > r.getRight()) { x = r.getX(); y += 34; } it.first->setBounds (x, y, it.second, 28); x += it.second + 6; }
                r.setTop (y + 36);
            }
            auto row = r.removeFromTop (22);
            swingLabel = row.removeFromLeft (50);
            swing.setBounds (row.removeFromLeft (juce::jmin (160, row.getWidth())));
            r.removeFromTop (10);
            selLabel = r.removeFromTop (16);
            r.removeFromTop (4);
            y = flow (r, { { &prevS, 30 }, { &nextS, 30 }, { &optsBtn, 84 }, { &useSelBtn, 120 }, { &synthBtn, 64 }, { &rollBtn, 60 }, { &growBtn, 64 } }, 28);
            r.setTop (y + 18);
            const int cols = juce::jlimit (3, 5, getWidth() / 120), cw = getWidth() / cols;
            for (int i = 0; i < knobs.size(); ++i) knobs[i]->setBounds ((i % cols) * cw, r.getY() + (i / cols) * 36, cw - 12, 20);
            gridTop = r.getY() + ((knobs.size() + cols - 1) / cols) * 36 + 6;
            if (growPanel.isVisible()) placeGrow();
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            const auto gr = gridArea();
            if (! gr.contains (e.getPosition())) return;
            const int v = rowAt (e.y);
            if (v < 0) return;
            if (v == 8 || v == 9)
            {
                if (e.x < gr.getX() + nameW) { if (v == 8) brOn = ! brOn; else { if (lpPath.isEmpty()) { cycleLoop (1); return; } lpOn = ! lpOn; } render(); repaint(); return; }
                if (v == 9) return;
                const int s = juce::jlimit (0, 15, (e.x - gr.getX() - nameW) * 16 / juce::jmax (1, gr.getWidth() - nameW));
                if (e.mods.isShiftDown()) brSl[s] = (juce::jmax (0, brSl[s]) + 1) % 16; else brSl[s] = brSl[s] >= 0 ? -1 : s;
                brOn = true;
                repaint();
                render();
                return;
            }
            if (e.x < gr.getX() + nameW)
            {
                if (e.getNumberOfClicks() == 2) { useSelectedOn (v); return; }
                selV = juce::jmin (7, v);
                loadVoiceControls();
                if (e.mods.isPopupMenu()) { showOptions (v); return; }
                if (proc.currentTag() != tagKit) audition (v);
                repaint();
                return;
            }
            const int s = juce::jlimit (0, 15, (e.x - gr.getX() - nameW) * 16 / juce::jmax (1, gr.getWidth() - nameW));
            steps[v][s] = steps[v][s] > 0.0f ? 0.0f : (e.mods.isShiftDown() ? 0.45f : 1.0f);
            repaint();
            render();
        }
    private:
        juce::Rectangle<int> gridArea() const { return { 0, gridTop, getWidth(), juce::jlimit (10 * 22, 10 * 32, getHeight() - gridTop - 56) }; }
        // rows 0-7 are the drums, 8 the Break, 9 the Perc loop
        int rowAt (int y) const { const auto gr = gridArea(); if (y < gr.getY() || y >= gr.getBottom()) return -1; return juce::jlimit (0, 9, (y - gr.getY()) * 10 / juce::jmax (1, gr.getHeight())); }

        // Grow: a synth drum grows by its own knobs, a sample by a model of it
        static juce::AudioBuffer<float> stereo (const std::vector<float>& x)
        {
            juce::AudioBuffer<float> b (2, (int) x.size());
            for (int c = 0; c < 2; ++c) for (int i = 0; i < (int) x.size(); ++i) b.setSample (c, i, x[(size_t) i]);
            return b;
        }
        void placeGrow()
        {
            // over the part of the tool that is on screen
            auto area = getLocalBounds();
            if (auto* vp = findParentComponentOfClass<juce::Viewport>()) if (vp->getViewedComponent() == this) area = area.getIntersection (vp->getViewArea());
            growPanel.setBounds (area.withHeight (juce::jmin (640, area.getHeight())));
        }
        void openGrow (int v)
        {
            selV = growV = v;
            loadVoiceControls();
            pk::Gene g;
            g.voice = v;
            g.synth = params[v];
            if (samples[v] != nullptr)
            {
                const auto& b = *samples[v];
                std::vector<float> x ((size_t) b.getNumSamples());
                for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) x[(size_t) i] += b.getSample (c, i) / (float) b.getNumChannels();
                g.sampled = true;
                g.model = pk::analyseDrum (x, (float) proc.renderRate());
            }
            placeGrow();
            growPanel.setVisible (true);
            growPanel.toFront (false);
            growPanel.start (g, pk::voiceName (v), proc.renderRate());
        }
        void useGrown (const pk::Gene& g, const std::vector<float>& x)
        {
            const auto keep = params[growV];
            if (g.sampled)
            {
                const auto name = sampleNames[growV];
                setSample (growV, stereo (x), name.endsWith (" (grown)") ? name : name + " (grown)", {});
                params[growV] = keep;
                params[growV].tune = 0.0f;
            }
            else
            {
                params[growV] = g.synth;
                params[growV].level = keep.level;
                params[growV].pan = keep.pan;
            }
            growPanel.setVisible (false);
            selV = growV;
            afterChange (growV);
        }

        // the selected drum's controls
        void loadVoiceControls()
        {
            const auto& p = params[selV];
            const double v[] = { p.level, p.tune, p.decay, p.tone, p.punch, p.grit, p.pan, drive, outDb, brLevel, lpLevel, room };
            for (int i = 0; i < 12; ++i) knobs[i]->setValue (v[i], juce::dontSendNotification);
            // samples only use level, tune and pan
            for (int i = 2; i < 6; ++i) knobs[i]->setEnabled (samples[selV] == nullptr);
            countCands();
            repaint();
        }
        void storeKnob (int i)
        {
            auto& p = params[selV];
            const float x = (float) knobs[i]->getValue();
            switch (i)
            {
                case 0: p.level = x; break; case 1: p.tune = x; break; case 2: p.decay = x; break; case 3: p.tone = x; break;
                case 4: p.punch = x; break; case 5: p.grit = x; break; case 6: p.pan = x; break; case 7: drive = x; break; case 8: outDb = x; break;
                case 9: brLevel = x; break; case 10: lpLevel = x; break; default: room = x; break;
            }
        }
        void afterChange (int v)
        {
            loadVoiceControls();
            if (proc.currentTag() == tagKit) render(); else audition (v);
            if (proc.samplerOwner == tagKit) toMidi (true);
            repaint();
        }

        // library one-shots for a drum: matching type, in the kit's genre where your library has them
        juce::Array<juce::var> candidatesFor (int v, bool& genreOk)
        {
            static const char* subs[8] = { "Kick", "Snare", "Clap,Snap", "Hi-hat", "Open hat,Cymbal", "Tom,Conga & bongo", "Rim,Cowbell & clave", "Cowbell & clave,Shaker,Tambourine,Rim" };
            static const char* kw[8] = { "kick|kik|\\bbd\\b|808", "snare|snr|\\bsd\\b", "clap|clp|snap", "closed|\\bch\\b|hat|hh", "open|\\boh\\b|crash|ride|cymbal", "tom|conga|bongo", "rim|stick|clave|block", "cowbell|bell|shaker|tamb|perc" };
            static const char* gmap[] = { "Trap,Hip Hop,Drill", "Hip Hop,Boom Bap,Lo-fi", "Lo-fi,Hip Hop,Jazz", "House,Deep House,Tech House", "Techno,Tech House", "DnB,Drum & Bass,Jungle", "Reggaeton,Dancehall,Latin,Trap", "Synthwave,Retro,Pop", "Soul,Funk,Motown", "Breakbeat,DnB,Hip Hop",
                                          "Acoustic,Pop,Rock", "Funk,Soul,Disco", "Rock,Indie", "Jazz,Lo-fi,Soul", "Afro,Afrobeats,Amapiano", "UK Garage,Garage,House", "Footwork,Juke,Jersey Club,Trap", "Jump Up,DnB,Drum & Bass", "Neurofunk,DnB,Drum & Bass" };
            juce::Array<juce::var> c, inGenre;
            genreOk = true;
            const auto* lib = librarySounds (proc);
            if (lib == nullptr) return c;
            juce::StringArray sb; sb.addTokens (subs[v], ",", "");
            const std::regex re (kw[v], std::regex::icase);
            juce::StringArray gs; gs.addTokens (gmap[juce::jlimit (0, 18, genre)], ",", "");
            for (auto& s : *lib)
            {
                if ((bool) s.getProperty ("mi", false) || isLoop (s)) continue;
                const auto inst = s.getProperty ("i", "").toString();
                if (inst != "Drums" && inst != "Percussion") continue;
                const auto sub = s.getProperty ("s", "").toString(), name = s.getProperty ("n", "").toString();
                if (sub.isNotEmpty() ? ! sb.contains (sub) : ! std::regex_search (name.toStdString(), re)) continue;
                if (v == 3 && (name.containsIgnoreCase ("open") || std::regex_search (name.toStdString(), std::regex ("\\boh\\b", std::regex::icase)))) continue;
                c.add (s);
                if (gs.contains (s.getProperty ("g", "").toString(), true)) inGenre.add (s);
            }
            struct ByName { static int compareElements (const juce::var& a, const juce::var& b) { return a.getProperty ("n", "").toString().compareNatural (b.getProperty ("n", "").toString()); } };
            ByName cmp;
            if (! inGenre.isEmpty()) { inGenre.sort (cmp); return inGenre; }
            genreOk = c.isEmpty();
            c.sort (cmp);
            return c;
        }
        void countCands()
        {
            bool ok = true;
            auto c = candidatesFor (selV, ok);
            cands = c.size();
            candAt = 0;
            for (int i = 0; i < c.size(); ++i) if (c.getReference (i).getProperty ("p", "").toString() == samplePaths[selV]) candAt = i + 1;
        }
        void cycle (int v, int dir)
        {
            bool ok = true;
            auto c = candidatesFor (v, ok);
            if (c.isEmpty()) return;
            int i = -1;
            for (int k = 0; k < c.size(); ++k) if (c.getReference (k).getProperty ("p", "").toString() == samplePaths[v]) i = k;
            i = i < 0 ? (dir > 0 ? 0 : c.size() - 1) : (i + dir + c.size()) % c.size();
            const auto& s = c.getReference (i);
            loadSample (v, juce::File (s.getProperty ("p", "").toString()), s.getProperty ("n", "").toString());
        }
        void showOptions (int v)
        {
            bool ok = true;
            auto c = candidatesFor (v, ok);
            juce::PopupMenu m;
            m.addSectionHeader (juce::String (pk::voiceName (v)) + (c.isEmpty() ? " - no one-shots in your library" : ok ? " - " + juce::String (c.size()) + " in this genre" : " - " + juce::String (c.size()) + " (none tagged with this genre)"));
            for (int i = 0; i < juce::jmin (24, c.size()); ++i)
                m.addItem (i + 1, c.getReference (i).getProperty ("n", "").toString(), true, c.getReference (i).getProperty ("p", "").toString() == samplePaths[v]);
            m.addSeparator();
            m.addItem (900, "Use the sound selected in Browse", selected().isObject());
            m.addItem (901, "Back to the synth", samples[v] != nullptr);
            m.addItem (902, "Grow new sounds from this one...");
            juce::Component::SafePointer<KitTool> sp (this);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&optsBtn), [sp, v, c] (int r)
            {
                if (sp == nullptr || r <= 0) return;
                if (r == 900) { sp->useSelectedOn (v); return; }
                if (r == 902) { sp->openGrow (v); return; }
                if (r == 901) { sp->samples[v] = nullptr; sp->sampleNames.set (v, {}); sp->samplePaths.set (v, {}); sp->afterChange (v); return; }
                const auto& s = c.getReference (r - 1);
                sp->loadSample (v, juce::File (s.getProperty ("p", "").toString()), s.getProperty ("n", "").toString());
            });
        }
        void fromLibrary()
        {
            int n = 0;
            juce::Random r;
            for (int v = 0; v < 8; ++v)
            {
                bool ok = true;
                auto c = candidatesFor (v, ok);
                if (c.isEmpty()) continue;
                const auto& s = c.getReference (r.nextInt (c.size()));
                juce::AudioBuffer<float> b;
                if (! proc.readSound (juce::File (s.getProperty ("p", "").toString()), b)) continue;
                setSample (v, std::move (b), s.getProperty ("n", "").toString(), s.getProperty ("p", "").toString());
                ++n;
            }
            loadVoiceControls();
            render();
        }

        void setSample (int v, juce::AudioBuffer<float>&& b, const juce::String& name, const juce::String& path)
        {
            const int maxLen = (int) (3.0 * proc.renderRate());
            if (b.getNumSamples() > maxLen) b.setSize (2, maxLen, true, false, true);
            samples[v] = std::make_unique<juce::AudioBuffer<float>> (std::move (b));
            sampleNames.set (v, name);
            samplePaths.set (v, path);
            params[v].tune = 0.0f; params[v].pan = 0.0f; params[v].level = 0.8f;
        }
        void loadSample (int v, const juce::File& f, const juce::String& name)
        {
            juce::AudioBuffer<float> b;
            if (! proc.readSound (f, b)) return;
            setSample (v, std::move (b), name, f.getFullPathName());
            selV = v;
            afterChange (v);
        }
        void newKit() { juce::Random r; pk::Rng rng ((juce::uint64) r.nextInt64()); pk::VoiceParams keep[pk::kNumVoices]; for (int v = 0; v < 8; ++v) keep[v] = params[v]; pk::generateKit (pk::genreProfile (genre), rng, params); for (int v = 0; v < 8; ++v) if (samples[v] != nullptr) params[v] = keep[v]; }
        void newBeat()
        {
            juce::Random r;
            pk::Rng rng ((juce::uint64) r.nextInt64());
            bool b[pk::kNumVoices][pk::kNumSteps];
            pk::generateBeat (pk::genreProfile (genre), rng, b);
            for (int v = 0; v < 8; ++v) for (int s = 0; s < 16; ++s) steps[v][s] = b[v][s] ? ((s % 4 == 0 || v <= pk::Clap) ? 1.0f : 0.75f) : 0.0f;
            for (int bb = 0; bb < 4; ++bb) std::memcpy (pat[bb], steps, sizeof (steps));
            // later bars vary a little: a ghost or a missing hat here and there
            for (int bb = 1; bb < kitBars; ++bb)
                for (int s = 0; s < 16; ++s)
                {
                    if (s % 2 == 1 && pat[bb][pk::Snare][s] <= 0.0f && rng.below (10) == 0) pat[bb][pk::Snare][s] = 0.4f;
                    if (pat[bb][pk::ClosedHat][s] > 0.0f && s % 4 != 0 && rng.below (12) == 0) pat[bb][pk::ClosedHat][s] = 0.0f;
                }
            std::memcpy (steps, pat[editBar], sizeof (steps));
            if (hasFill) { hasFill = false; makeFill(); }
            swing.setValue (rng.in (pk::genreProfile (genre).swing), juce::dontSendNotification);
        }
        void newBoth (bool go = true)
        {
            genre = juce::jmax (0, genreBox.getSelectedId() - 1);
            newKit();
            newBeat();
            newBreak();
            loadVoiceControls();
            repaint();
            if (go) render();
        }
        // one hit of a drum, synthesized or sampled (with its tune, level and pan)
        void voiceHit (int v, juce::AudioBuffer<float>& out, double sr)
        {
            if (samples[v] != nullptr)
            {
                const auto& p = params[v];
                if (std::abs (p.tune) > 0.01f) resampleTo (*samples[v], (int) (samples[v]->getNumSamples() / std::pow (2.0, p.tune / 12.0)), out);
                else { out.setSize (2, samples[v]->getNumSamples()); for (int c = 0; c < 2; ++c) out.copyFrom (c, 0, *samples[v], juce::jmin (c, samples[v]->getNumChannels() - 1), 0, samples[v]->getNumSamples()); }
                const float a = (p.pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
                out.applyGain (0, 0, out.getNumSamples(), std::cos (a) * 1.414f * p.level);
                out.applyGain (1, 0, out.getNumSamples(), std::sin (a) * 1.414f * p.level);
                return;
            }
            pk::DrumEngine e;
            e.prepare (sr);
            for (int i = 0; i < 8; ++i) e.params[i] = params[i];
            const int len = (int) ((v == pk::OpenHat || v == pk::Kick ? 1.6 : 0.9) * sr);
            out.setSize (2, len);
            out.clear();
            e.trigger (v, 1.0f);
            for (int i = 0; i < len; ++i) { float l, r; e.renderDry (l, r); out.setSample (0, i, l); out.setSample (1, i, r); }   // the engine applies level and pan
        }
        void audition (int v)
        {
            juce::AudioBuffer<float> b;
            voiceHit (v, b, proc.renderRate());
            proc.playRendered (std::move (b), pk::voiceName (v), false, 0.0);
        }
        // the bar being edited is in 'steps'; every bar lives in 'pat'
        void syncBar() { std::memcpy (pat[editBar], steps, sizeof (steps)); }
        void showBar (int b)
        {
            syncBar();
            editBar = juce::jlimit (0, kitBars - 1, b);
            std::memcpy (steps, pat[editBar], sizeof (steps));
            for (int k = 0; k < barChips.size(); ++k) barChips[k]->setToggleState (k == editBar, juce::dontSendNotification);
            repaint();
        }
        void setKitBars (int n)
        {
            syncBar();
            const bool hadFill = hasFill;
            if (hasFill) { std::memcpy (pat[kitBars - 1], fillBackup, sizeof (fillBackup)); hasFill = false; }
            for (int b = kitBars; b < n; ++b) std::memcpy (pat[b], pat[0], sizeof (steps));   // new bars start as copies of bar 1
            kitBars = n;
            if (editBar >= kitBars) editBar = kitBars - 1;
            std::memcpy (steps, pat[editBar], sizeof (steps));
            if (hadFill) makeFill();
            for (int k = 0; k < barChips.size(); ++k) barChips[k]->setVisible (k < kitBars && kitBars > 1);
            showBar (juce::jmin (editBar, kitBars - 1));
            resized();
            render();
        }
        // a fill on the last bar: replaces its last beat, two beats or half bar
        void makeFill()
        {
            syncBar();
            auto& L = pat[kitBars - 1];
            if (! hasFill) std::memcpy (fillBackup, L, sizeof (fillBackup));
            else std::memcpy (L, fillBackup, sizeof (fillBackup));
            const int len = fillLen.getSelectedId(), from = 16 - len, type = fillType.getSelectedId() - 1;
            juce::Random R ((juce::int64) fillSeed);
            for (int s = from; s < 16; ++s)
            {
                const float ramp = 0.45f + 0.55f * (float) (s - from + 1) / (float) len;
                switch (type)
                {
                    case 0:   // snare roll, getting louder
                        for (int v : { (int) pk::ClosedHat, (int) pk::OpenHat }) L[v][s] = 0.0f;
                        L[pk::Snare][s] = ramp;
                        if (s == from) L[pk::Kick][s] = 1.0f;
                        break;
                    case 1:   // tom run, toms and snare taking turns
                        for (int v : { (int) pk::ClosedHat, (int) pk::OpenHat, (int) pk::Clap }) L[v][s] = 0.0f;
                        L[pk::Tom][s] = (s - from) % 2 == 0 ? ramp : 0.0f;
                        L[pk::Snare][s] = (s - from) % 2 == 1 ? ramp : 0.0f;
                        if (s == from) L[pk::Kick][s] = 1.0f;
                        break;
                    case 2:   // build: 16th hats and claps stacking up
                        L[pk::ClosedHat][s] = ramp;
                        if (s >= 12) { L[pk::Clap][s] = ramp; L[pk::Snare][s] = ramp; }
                        break;
                    case 3:   // drop: everything out but a last kick
                        for (int v = 0; v < 8; ++v) L[v][s] = 0.0f;
                        if (s == 15) L[pk::Kick][s] = 0.8f;
                        break;
                    case 4:   // stutter: the first beat of the bar, again and again
                        for (int v = 0; v < 8; ++v) L[v][s] = L[v][(s - from) % 4];
                        break;
                    default:  // shuffle: hits of the bar, moved round
                    {
                        const int src = R.nextInt (16);
                        for (int v = 0; v < 8; ++v) L[v][s] = fillBackup[v][src];
                        if (R.nextFloat() < 0.35f) L[pk::Snare][s] = 0.6f + 0.4f * R.nextFloat();
                    }
                }
            }
            hasFill = true;
            if (editBar == kitBars - 1) std::memcpy (steps, L, sizeof (steps));
            repaint();
            render();
        }
        void removeFill()
        {
            if (! hasFill) return;
            syncBar();
            std::memcpy (pat[kitBars - 1], fillBackup, sizeof (fillBackup));
            hasFill = false;
            if (editBar == kitBars - 1) std::memcpy (steps, pat[editBar], sizeof (steps));
            repaint();
            render();
        }
        // how many bars the whole thing runs: the kit's bars and the perc loop's, both fitting
        int totalBars() const
        {
            const int K = kitBars, L = loopBars();
            return (K % L == 0) ? K : (L % K == 0 ? L : K * L);
        }
        // bus drive and output level, the same for the loop and for each exported sound
        void busFx (juce::AudioBuffer<float>& b) const
        {
            if (drive > 0.001f) { const float kd = 1.0f + drive * 5.0f, norm = 1.0f / std::tanh (kd); for (int c = 0; c < b.getNumChannels(); ++c) { float* x = b.getWritePointer (c); for (int i = 0; i < b.getNumSamples(); ++i) x[i] = std::tanh (x[i] * kd) * norm; } }
            b.applyGain (juce::Decibels::decibelsToGain (outDb));
        }
        void render()
        {
            syncBar();
            const double bpm = proc.renderBpm(), sr = proc.renderRate(), sd = 15.0 / bpm * sr;
            const int K = kitBars, bar = (int) std::round (16 * sd), span = bar * K;
            juce::AudioBuffer<float> out (2, span), brk (2, bar);
            out.clear(); brk.clear();
            pk::DrumEngine e, be;
            e.prepare (sr);
            be.prepare (sr);
            for (int i = 0; i < 8; ++i) { e.params[i] = params[i]; if (samples[i] != nullptr) e.params[i].level = 0.0f; }
            pk::breakKit (brSeed, be.params);
            struct Trig { int at, v; float vel; };
            std::vector<Trig> trig, btrig;
            const double sw = swing.getValue();
            for (int rep = 0; rep < 2; ++rep)
                for (int b = 0; b < K; ++b)
                    for (int s = 0; s < 16; ++s)
                    {
                        const int at = rep * span + b * bar + (int) std::round ((s + ((s & 1) ? sw : 0.0)) * sd);
                        for (int v = 0; v < 8; ++v)
                            if (pat[b][v][s] > 0.0f) trig.push_back ({ at, v, pat[b][v][s] });
                    }
            // the break is one bar, the same in every bar
            for (int rep = 0; rep < 2; ++rep)
                for (int s = 0; s < 16; ++s)
                    if (brOn && brSl[s] >= 0)
                    {
                        const int at = rep * bar + (int) std::round ((s + ((s & 1) ? sw : 0.0)) * sd);
                        int vs[4]; float vl[4];
                        const int n = pk::breakHits (brIdx, brSl[s], vs, vl);
                        for (int h = 0; h < n; ++h) btrig.push_back ({ at, vs[h], vl[h] * (s % 4 == 0 ? 1.0f : 0.85f) });
                    }
            std::stable_sort (trig.begin(), trig.end(), [] (const Trig& a, const Trig& b) { return a.at < b.at; });
            std::stable_sort (btrig.begin(), btrig.end(), [] (const Trig& a, const Trig& b) { return a.at < b.at; });
            // play everything twice and keep the second time, so tails from the end wrap to the start
            size_t k = 0;
            for (int i = 0; i < 2 * span; ++i)
            {
                while (k < trig.size() && trig[k].at <= i) { e.trigger (trig[k].v, trig[k].vel); ++k; }
                float l, r;
                e.renderDry (l, r);
                if (i >= span) { out.addSample (0, i - span, l * 0.8f); out.addSample (1, i - span, r * 0.8f); }
            }
            k = 0;
            for (int i = 0; i < 2 * bar; ++i)
            {
                while (k < btrig.size() && btrig[k].at <= i) { be.trigger (btrig[k].v, btrig[k].vel); ++k; }
                float l, r;
                be.renderDry (l, r);
                if (i >= bar) { brk.addSample (0, i - bar, l * brLevel * 0.8f); brk.addSample (1, i - bar, r * brLevel * 0.8f); }
            }
            const int n16 = 16 * K;
            for (int v = 0; v < 8; ++v)
            {
                if (samples[v] == nullptr) continue;
                juce::AudioBuffer<float> hitBuf;
                voiceHit (v, hitBuf, sr);
                for (int p = 0; p < n16; ++p)
                {
                    const int b = p / 16, s = p % 16;
                    if (pat[b][v][s] <= 0.0f) continue;
                    const int at = b * bar + (int) std::round ((s + ((s & 1) ? sw : 0.0)) * sd);
                    int until = span - at;   // a sample rings until its next hit (choke), wrapping round the loop
                    for (int n = 1; n <= n16; ++n) { const int q = (p + n) % n16; if (pat[q / 16][v][q % 16] > 0.0f) { until = (int) std::round (n * sd); break; } }
                    const int len = juce::jmin (hitBuf.getNumSamples(), until);
                    const int first = juce::jmin (len, span - at);
                    addSegment (out, hitBuf, at, 0, first, pat[b][v][s]);
                    if (len > first) addSegment (out, hitBuf, 0, first, len - first, pat[b][v][s]);
                }
            }
            lastBreak.makeCopyOf (brk);
            // the whole thing: the kit's bars, the break every bar, the perc loop over its own bars
            const int nb = totalBars(), L = loopBars();
            juce::AudioBuffer<float> full (2, bar * nb);
            full.clear();
            for (int b = 0; b < nb; b += K) for (int c = 0; c < 2; ++c) full.copyFrom (c, b * bar, out, c, 0, span);
            if (brOn) for (int b = 0; b < nb; ++b) for (int c = 0; c < 2; ++c) full.addFrom (c, b * bar, brk, c, 0, bar);
            lastPerc.setSize (2, 0);
            if (lpOn && lpBuf.getNumSamples() > 0)
            {
                resampleTo (lpBuf, bar * L, lastPerc);
                lastPerc.applyGain (lpLevel * 0.8f);
                for (int b = 0; b < nb; b += L) for (int c = 0; c < 2; ++c) full.addFrom (c, b * bar, lastPerc, c, 0, bar * L);
            }
            // room: run the reverb twice round the loop so its tail wraps to the start
            if (room > 0.01f)
            {
                juce::Reverb rv;
                rv.setSampleRate (sr);
                juce::Reverb::Parameters p;
                p.roomSize = 0.35f + room * 0.5f; p.damping = 0.55f; p.wetLevel = room * 0.45f; p.dryLevel = 1.0f; p.width = 1.0f; p.freezeMode = 0.0f;
                rv.setParameters (p);
                juce::AudioBuffer<float> warm (full);
                rv.processStereo (warm.getWritePointer (0), warm.getWritePointer (1), warm.getNumSamples());
                rv.processStereo (full.getWritePointer (0), full.getWritePointer (1), full.getNumSamples());
            }
            busFx (full);
            limit (full);
            emit (std::move (full), juce::String ("Pocket Kit ") + pk::genreProfile (genre).name, 4.0 * nb, tagKit, accent);
        }
        void toMidi (bool refresh = false)
        {
            if (! refresh && proc.samplerOwner == tagKit) { proc.samplerOwner = 0; auto s = selected(); if (s.isObject()) proc.samplerFromSound (s); repaint(); return; }
            CrateSampler::Ptr s = new CrateSampler();
            s->mode = CrateSampler::Kit;
            s->name = juce::String ("Pocket Kit ") + pk::genreProfile (genre).name;
            for (int v = 0; v < 8; ++v)
            {
                auto* b = s->zones.add (new juce::AudioBuffer<float>());
                voiceHit (v, *b, proc.renderRate());
            }
            proc.setSampler (s, tagKit);
            repaint();
        }
        juce::File midiFile (bool withLoops = false)
        {
            syncBar();
            juce::Array<mus::Note> t;
            const int nb = withLoops ? totalBars() : kitBars;
            for (int b = 0; b < nb; ++b)
                for (int v = 0; v < 8; ++v)
                    for (int s = 0; s < 16; ++s)
                        if (pat[b % kitBars][v][s] > 0.0f)
                        {
                            mus::Note n;
                            n.start = b * 4.0 + s * 0.25 + ((s & 1) ? swing.getValue() * 0.25 : 0.0);
                            n.len = 0.2;
                            n.pitch = padNote (v);
                            n.vel = pat[b % kitBars][v][s];
                            t.add (n);
                        }
            // the Break and Perc loop pads: one note where each loop starts
            if (withLoops)
            {
                if (brOn && lastBreak.getNumSamples() > 0) for (int b = 0; b < nb; ++b) { mus::Note n; n.start = b * 4.0; n.len = 0.25; n.pitch = loopNote (0); n.vel = 1.0f; t.add (n); }
                if (lpOn && lastPerc.getNumSamples() > 0) for (int b = 0; b < nb; b += loopBars()) { mus::Note n; n.start = b * 4.0; n.len = 0.25; n.pitch = loopNote (1); n.vel = 1.0f; t.add (n); }
            }
            juce::Array<juce::Array<mus::Note>> tracks;
            tracks.add (t);
            return writeMidi (juce::String ("Crate beat ") + pk::genreProfile (genre).name, tracks, proc.renderBpm(), 10);
        }

        int padNote (int v) const { return rackConsec ? 36 + v : pk::voiceMidiNote (v); }
        int loopNote (int i) const { return rackConsec ? 44 + i : 48 + i; }   // Break on C2, Perc loop on C#2
        int loopBars() const { if (! lpOn || lpBuf.getNumSamples() == 0) return 1; return juce::jlimit (1, 4, (int) std::round (lpBeats / 4.0)); }
        void newBreak()
        {
            juce::Random r;
            pk::Rng rng ((juce::uint64) r.nextInt64());
            brIdx = (brIdx + 1 + rng.below (3)) % 4;
            brSeed = (rng.nextU32() | 1u);
            static const float amount[] = { 0.25f, 0.8f, 0.6f, 0.3f, 0.25f, 1.0f, 0.3f, 0.25f, 0.4f, 1.0f, 0.3f, 0.5f, 0.3f, 0.4f, 0.4f, 0.6f, 0.8f };
            pk::chopBreak (rng, amount[juce::jlimit (0, 16, genre)], brSl);
        }
        void paintExtraRows (juce::Graphics& g, juce::Rectangle<int> gr, float rh, float sw)
        {
            for (int v = 8; v < 10; ++v)
            {
                auto nameR = juce::Rectangle<float> ((float) gr.getX(), (float) gr.getY() + (float) v * rh + 2.0f, (float) nameW - 6.0f, rh - 4.0f);
                const bool on = v == 8 ? brOn : (lpOn && lpPath.isNotEmpty());
                g.setColour (panel);
                g.fillRoundedRectangle (nameR, 6.0f);
                g.setColour (on ? gold : muted);
                g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
                g.drawFittedText (v == 8 ? juce::String ("Break: ") + pk::breakName (brIdx) : (lpPath.isEmpty() ? juce::String ("Perc loop") : lpName), nameR.toNearestInt().reduced (8, 0), juce::Justification::centredLeft, 1);
                if (v == 9)
                {
                    auto bar = juce::Rectangle<float> ((float) gr.getX() + (float) nameW + 1.5f, nameR.getY(), sw * 16.0f - 3.0f, rh - 4.0f);
                    g.setColour (panel);
                    g.fillRoundedRectangle (bar, 4.0f);
                    if (lpPath.isNotEmpty())
                    {
                        g.setColour (instColour ("Percussion").withAlpha (on ? 0.75f : 0.25f));
                        g.fillRoundedRectangle (bar.reduced (1.0f), 4.0f);
                        g.setColour (ink);
                        g.setFont (juce::FontOptions (11.0f));
                        g.drawText (juce::String (loopBars()) + (loopBars() > 1 ? " bars" : " bar") + (lpCands > 0 ? "  ·  " + juce::String (lpAt) + " of " + juce::String (lpCands) : juce::String()) + (on ? "" : "  ·  off"), bar.toNearestInt().reduced (8, 0), juce::Justification::centredLeft, true);
                    }
                    else { g.setColour (muted); g.setFont (juce::FontOptions (11.0f)); g.drawText ("< > picks real percussion loops from your library that suit the genre", bar.toNearestInt().reduced (8, 0), juce::Justification::centredLeft, true); }
                    continue;
                }
                for (int s = 0; s < 16; ++s)
                {
                    auto cell = juce::Rectangle<float> ((float) gr.getX() + (float) nameW + (float) s * sw + 1.5f, nameR.getY(), sw - 3.0f, rh - 4.0f);
                    g.setColour (s % 4 == 0 ? panel2 : panel);
                    g.fillRoundedRectangle (cell, 4.0f);
                    if (brSl[s] >= 0)
                    {
                        g.setColour (gold.withAlpha (brOn ? (brSl[s] == s ? 0.55f : 0.9f) : 0.2f));
                        g.fillRoundedRectangle (cell.reduced (1.0f), 4.0f);
                        if (brSl[s] != s) { g.setColour (juce::Colour (0xff1a0c10)); g.setFont (juce::FontOptions (10.0f, juce::Font::bold)); g.drawText (juce::String (brSl[s] + 1), cell.toNearestInt(), juce::Justification::centred, false); }
                    }
                }
            }
        }
        // percussion loops from the library: tops, shakers, congas... ranked by genre, then tempo
        juce::Array<juce::var> loopCandidates()
        {
            static const char* gmap[] = { "Trap,Hip Hop,Drill", "Hip Hop,Boom Bap,Lo-fi", "Lo-fi,Hip Hop,Jazz", "House,Deep House,Tech House", "Techno,Tech House", "DnB,Drum & Bass,Jungle", "Reggaeton,Dancehall,Latin,Trap", "Synthwave,Retro,Pop", "Soul,Funk,Motown", "Breakbeat,DnB,Hip Hop",
                                          "Acoustic,Pop,Rock", "Funk,Soul,Disco", "Rock,Indie", "Jazz,Lo-fi,Soul", "Afro,Afrobeats,Amapiano,Afro House", "UK Garage,Garage,House", "Footwork,Juke,Jersey Club,Trap", "Jump Up,DnB,Drum & Bass", "Neurofunk,DnB,Drum & Bass" };
            juce::StringArray gs; gs.addTokens (gmap[juce::jlimit (0, 18, genre)], ",", "");
            juce::Array<juce::var> c;
            const auto* lib = librarySounds (proc);
            if (lib == nullptr) return c;
            const std::regex re ("top|shaker|hat|perc|conga|bongo|tamb|groove", std::regex::icase);
            std::vector<std::pair<double, juce::var>> sc;
            const double bpm = proc.renderBpm();
            for (auto& s : *lib)
            {
                if ((bool) s.getProperty ("mi", false) || ! isLoop (s)) continue;
                const auto inst = s.getProperty ("i", "").toString(), text = s.getProperty ("n", "").toString() + " " + s.getProperty ("s", "").toString();
                if (! (inst == "Percussion" || (inst == "Drums" && std::regex_search (text.toStdString(), re)))) continue;
                const double b = (double) s.getProperty ("b", 0.0);
                double score = gs.contains (s.getProperty ("g", "").toString(), true) ? 2.0 : 0.0;
                if (b > 0.0) score += juce::jmax (0.0, 1.0 - std::abs (b - bpm) / 40.0);
                sc.push_back ({ score, s });
            }
            std::stable_sort (sc.begin(), sc.end(), [] (const auto& a, const auto& b) { return a.first > b.first; });
            for (auto& p : sc) c.add (p.second);
            return c;
        }
        void cycleLoop (int dir)
        {
            auto c = loopCandidates();
            lpCands = c.size();
            if (c.isEmpty()) { lpName = "No percussion loops in your library yet"; repaint(); return; }
            int i = -1;
            for (int k = 0; k < c.size(); ++k) if (c.getReference (k).getProperty ("p", "").toString() == lpPath) i = k;
            i = i < 0 ? (dir > 0 ? 0 : c.size() - 1) : (i + dir + c.size()) % c.size();
            const auto& s = c.getReference (i);
            juce::AudioBuffer<float> b;
            if (! proc.readSound (juce::File (s.getProperty ("p", "").toString()), b)) return;
            lpBuf = std::move (b);
            lpPath = s.getProperty ("p", "").toString();
            lpName = s.getProperty ("n", "").toString();
            lpBeats = beatsAt (s, proc.renderBpm());
            if (lpBeats <= 0.0) lpBeats = 4.0;
            lpAt = i + 1;
            lpOn = true;
            render();
            repaint();
        }
        // the kit as files: one-shots, break and perc loops, the full loop, MIDI, and an Ableton Drum Rack
        struct KitExport { juce::File dir, rack, midi; juce::StringArray pads; };
        KitExport exportKit()
        {
            KitExport r;
            const double sr = proc.renderRate();
            const auto gname = juce::String (pk::genreProfile (genre).name);
            auto root = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Crate/PocketKit kits");
            root.createDirectory();
            r.dir = root.getNonexistentChildFile (juce::File::createLegalFileName ("PocketKit " + gname + " Kit"), {}, true);
            r.dir.createDirectory();
            auto smp = r.dir.getChildFile ("Samples");
            smp.createDirectory();
            std::vector<adg::Pad> pads;
            render();   // so the break and perc loop are current
            for (int v = 0; v < 8; ++v)
            {
                // each sound exactly as it is in the loop: its level and pan, the kit's drive and output
                juce::AudioBuffer<float> b;
                voiceHit (v, b, sr);
                if (samples[v] == nullptr) b.applyGain (0.8f);
                busFx (b);
                const auto name = samples[v] != nullptr ? sampleNames[v] : juce::String (pk::voiceName (v));
                auto f = smp.getChildFile (juce::File::createLegalFileName (juce::String (v + 1).paddedLeft ('0', 2) + " " + gname + " " + pk::voiceName (v) + ".wav"));
                if (! adg::writeWav (f, b, sr)) continue;
                pads.push_back ({ name, f, pk::voiceMidiNote (v), b.getNumSamples(), sr });
                r.pads.add (f.getFullPathName());
            }
            // the Break and the Perc loop as one-shot pads, triggered where each loop starts
            const auto bpmTxt = juce::String ((int) std::round (proc.renderBpm())) + " BPM";
            if (brOn && lastBreak.getNumSamples() > 0)
            {
                juce::AudioBuffer<float> b (lastBreak);
                busFx (b);
                auto f = smp.getChildFile (juce::File::createLegalFileName ("09 " + gname + " Break " + pk::breakName (brIdx) + " " + bpmTxt + ".wav"));
                if (adg::writeWav (f, b, sr)) { pads.push_back ({ juce::String ("Break ") + pk::breakName (brIdx), f, 48, b.getNumSamples(), sr }); r.pads.add (f.getFullPathName()); }
            }
            if (lpOn && lastPerc.getNumSamples() > 0)
            {
                juce::AudioBuffer<float> b (lastPerc);
                busFx (b);
                auto f = smp.getChildFile (juce::File::createLegalFileName ("10 " + lpName + " " + bpmTxt + ".wav"));
                if (adg::writeWav (f, b, sr)) { pads.push_back ({ lpName, f, 49, b.getNumSamples(), sr }); r.pads.add (f.getFullPathName()); }
            }
            const auto rackName = "PocketKit " + gname;
            r.rack = r.dir.getChildFile (juce::File::createLegalFileName (rackName) + ".adg");
            rackConsec = ! adg::write (r.rack, pads, rackName);
            if (rackConsec) { r.rack = juce::File(); rackNote = "No Ableton Drum Rack found on this computer to copy, so the samples and MIDI come out on their own: drop the samples on a Drum Rack (pads from C1)."; }
            else rackNote = "Drum Rack made from Live's own " + adg::findTemplate().getFileNameWithoutExtension() + " kit with your sounds on its pads, each at the level it has here." + juce::String (brOn || lpOn ? " The Break (C2) and Perc loop (C#2) are pads too, started by the MIDI." : "") + (room > 0.01f ? " The Room reverb isn't in the rack." : "") + " Saved in Music/Crate/PocketKit kits.";
            // loops: the whole kit, the break alone and the perc loop at this tempo
            if (last.audio.getNumSamples() > 0) adg::writeWav (r.dir.getChildFile (juce::File::createLegalFileName (rackName + " Loop " + juce::String ((int) std::round (proc.renderBpm())) + " BPM.wav")), last.audio, sr);
            if (lpOn && lpBuf.getNumSamples() > 0)
            {
                juce::AudioBuffer<float> lp;
                const int bar = (int) std::round (16 * 15.0 / proc.renderBpm() * sr);
                resampleTo (lpBuf, bar * loopBars(), lp);
                adg::writeWav (r.dir.getChildFile (juce::File::createLegalFileName (lpName + " " + juce::String ((int) std::round (proc.renderBpm())) + " BPM.wav")), lp, sr);
            }
            auto mid = midiFile (true);
            if (mid.existsAsFile()) { r.midi = r.dir.getChildFile (juce::File::createLegalFileName (rackName) + ".mid"); mid.copyFileTo (r.midi); }
            return r;
        }
        // one drag: the Drum Rack and its MIDI clip together (or the samples and the MIDI without a rack)
        juce::StringArray rackFiles()
        {
            auto r = exportKit();
            repaint();
            juce::StringArray f;
            if (r.rack.existsAsFile()) f.add (r.rack.getFullPathName()); else f = r.pads;
            if (r.midi.existsAsFile()) f.add (r.midi.getFullPathName());
            return f;
        }

        pk::VoiceParams params[pk::kNumVoices];
        float steps[8][16] {}, pat[4][8][16] {}, fillBackup[8][16] {};
        int kitBars = 1, editBar = 0;
        bool hasFill = false;
        juce::uint32 fillSeed = 1;
        juce::AudioBuffer<float> lastBreak, lastPerc;
        juce::ComboBox barsBox, fillType, fillLen;
        juce::OwnedArray<Chip> barChips;
        juce::TextButton fillBtn { "Fill" }, noFillBtn { "No fill" };
        float drive = 0.0f, outDb = 0.0f, brLevel = 0.75f, lpLevel = 0.7f, room = 0.0f;
        int brIdx = 0, brSl[16] { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, lpCands = 0, lpAt = 0;
        juce::uint32 brSeed = 1;
        bool brOn = false, lpOn = false, rackConsec = false;
        juce::AudioBuffer<float> lpBuf;
        juce::String lpPath, lpName, rackNote;
        double lpBeats = 4.0;
        juce::TextButton brPrev { "<" }, brNext { ">" }, brNew { "New break" }, lpPrev { "<" }, lpNext { ">" }, saveKitBtn { "Save kit folder" };
        DragOut dragRack { "Drag kit + MIDI", [this] { return rackFiles(); } };
        std::unique_ptr<juce::AudioBuffer<float>> samples[8];
        juce::StringArray sampleNames { "", "", "", "", "", "", "", "" }, samplePaths { "", "", "", "", "", "", "", "" };
        int genre = 1, gridTop = 300, nameW = 110, dropRow = -1, selV = 0, cands = 0, candAt = 0;
        juce::ComboBox genreBox;
        juce::TextButton beatBtn { "New beat" }, kitBtn { "New sounds" }, bothBtn { "New both" }, libBtn { "From my sounds" }, clearBtn { "Clear" }, playBtn { "Play" }, midiBtn { "Play from MIDI" },
                         prevS { "<" }, nextS { ">" }, optsBtn { "Options..." }, useSelBtn { "Use selected" }, synthBtn { "Synth" }, rollBtn { "Roll" }, growBtn { "Grow" };
        GrowPanel growPanel;
        int growV = 0;
        juce::Slider swing;
        juce::OwnedArray<juce::Slider> knobs;
        juce::StringArray knobNames;
        juce::Rectangle<int> swingLabel, selLabel;
    };

    /* ---------- effects for Sketch lanes and the master ---------- */
    struct FxSettings
    {
        float lowpass = 1.0f, highpass = 0.0f, drive = 0.0f, crush = 0.0f, delay = 0.0f, reverb = 0.0f, pan = 0.0f;
        int delayTime = 1;   // 0 1/16, 1 dotted 1/8, 2 1/4
        bool any() const { return lowpass < 0.999f || highpass > 0.001f || drive > 0.001f || crush > 0.001f || delay > 0.001f || reverb > 0.001f || std::abs (pan) > 0.01f; }
    };

    // Processes a buffer in place. A loop is processed twice through so tails wrap round seamlessly.
    inline void applyFx (juce::AudioBuffer<float>& b, const FxSettings& f, double sr, double bpm, bool loop)
    {
        if (! f.any() || b.getNumSamples() < 2) return;
        const int n = b.getNumSamples();
        juce::AudioBuffer<float> work (2, loop ? n * 2 : n + (int) ((f.delay > 0.001f || f.reverb > 0.001f) ? 0 : 0));
        for (int c = 0; c < 2; ++c)
        {
            const float* x = b.getReadPointer (juce::jmin (c, b.getNumChannels() - 1));
            work.copyFrom (c, 0, x, n);
            if (loop) work.copyFrom (c, n, x, n);
        }
        const int len = work.getNumSamples();
        for (int c = 0; c < 2; ++c)
        {
            float* y = work.getWritePointer (c);
            if (f.highpass > 0.001f) { juce::IIRFilter h; h.setCoefficients (juce::IIRCoefficients::makeHighPass (sr, 20.0 * std::pow (60.0, (double) f.highpass))); h.processSamples (y, len); }
            if (f.lowpass < 0.999f) { juce::IIRFilter l; l.setCoefficients (juce::IIRCoefficients::makeLowPass (sr, 150.0 * std::pow (130.0, (double) f.lowpass))); l.processSamples (y, len); }
            if (f.drive > 0.001f) { const float k = 1.0f + f.drive * 9.0f, norm = 1.0f / std::tanh (k); for (int i = 0; i < len; ++i) y[i] = std::tanh (y[i] * k) * norm; }
            if (f.crush > 0.001f)
            {
                const float levels = std::pow (2.0f, 14.0f - 11.0f * f.crush);
                const int hold = 1 + (int) (f.crush * f.crush * 14.0f);
                float held = 0.0f;
                for (int i = 0; i < len; ++i) { if (i % hold == 0) held = std::round (y[i] * levels) / levels; y[i] = held; }
            }
        }
        if (f.delay > 0.001f)
        {
            const double beatsD = f.delayTime == 0 ? 0.25 : f.delayTime == 1 ? 0.75 : 1.0;
            const int d = juce::jmax (1, (int) std::round (beatsD * 60.0 / bpm * sr));
            const float fb = 0.35f + 0.25f * f.delay, mix = 0.55f * f.delay;
            juce::AudioBuffer<float> line (2, d);
            line.clear();
            int w = 0;
            for (int i = 0; i < len; ++i)
            {
                const float l = line.getSample (0, w), r = line.getSample (1, w);
                const float inL = work.getSample (0, i), inR = work.getSample (1, i);
                line.setSample (0, w, inL + r * fb);   // ping-pong: each side feeds the other
                line.setSample (1, w, inR + l * fb);
                work.setSample (0, i, inL + l * mix);
                work.setSample (1, i, inR + r * mix);
                if (++w >= d) w = 0;
            }
        }
        if (f.reverb > 0.001f)
        {
            juce::Reverb rv;
            rv.setSampleRate (sr);
            juce::Reverb::Parameters p;
            p.roomSize = 0.55f + 0.4f * f.reverb;
            p.damping = 0.45f;
            p.wetLevel = 0.5f * f.reverb;
            p.dryLevel = 1.0f - 0.35f * f.reverb;
            p.width = 1.0f;
            rv.setParameters (p);
            rv.processStereo (work.getWritePointer (0), work.getWritePointer (1), len);
        }
        if (std::abs (f.pan) > 0.01f) { work.applyGain (0, 0, len, juce::jmin (1.0f, 1.0f - f.pan)); work.applyGain (1, 0, len, juce::jmin (1.0f, 1.0f + f.pan)); }
        b.setSize (2, n, false, false, true);
        for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, work, c, loop ? n : 0, n);
    }

    /* ======================================================================
       Sketch: a small arrangement of what you made in the other tabs
       ====================================================================== */
    class SketchTool : public Tool
    {
    public:
        SketchTool (CrateBridgeProcessor& p, std::function<juce::var()> sel) : Tool (p, std::move (sel))
        {
            sketchBtn.setVisible (false);
            addAndMakeVisible (primary (&playBtn));
            playBtn.onClick = [this] { if (proc.currentTag() == tagSketch) proc.stopSound(); else render(); };
            addAndMakeVisible (barsBtn);
            barsBtn.onClick = [this] { bars = bars == 4 ? 8 : bars == 8 ? 16 : 4; barsBtn.setButtonText (juce::String (bars) + " bars"); for (auto* L : lanes) for (int b = 0; b < 16; ++b) if (b >= bars) L->on[b] = false; repaint(); rerender(); };
            addAndMakeVisible (crateBtn);
            crateBtn.onClick = [this] { addCrateSketch(); };
            addAndMakeVisible (clearBtn);
            clearBtn.onClick = [this] { lanes.clear(); active = -1; fxTarget = -1; rebuild(); proc.stopSound(); };
            addAndMakeVisible (masterBtn);
            masterBtn.onClick = [this] { fxTarget = -1; loadFxControls(); repaint(); };
            addAndMakeVisible (putSel);
            putSel.setTooltip ("Replace this lane's part with the sound selected in Browse");
            putSel.onClick = [this] { putSelectedInLane(); };
            const char* names[] = { "Low-pass", "High-pass", "Drive", "Crush", "Delay", "Reverb", "Pan" };
            for (int i = 0; i < 7; ++i)
            {
                auto* sl = fxSliders.add (new juce::Slider());
                setupSlider (*sl, i == 6 ? -1.0 : 0.0, 1.0, i == 0 ? 1.0 : 0.0);
                sl->setColour (juce::Slider::trackColourId, i == 6 ? line : violet);
                sl->onValueChange = [this] { storeFxControls(); };
                sl->onDragEnd = [this] { rerender(); };
                sl->setDoubleClickReturnValue (true, i == 0 ? 1.0 : 0.0);
                addAndMakeVisible (sl);
                fxNames.add (names[i]);
            }
            addAndMakeVisible (delayBox);
            delayBox.addItem ("1/16", 1); delayBox.addItem ("Dotted 1/8", 2); delayBox.addItem ("1/4", 3);
            delayBox.setSelectedId (2, juce::dontSendNotification);
            delayBox.onChange = [this] { storeFxControls(); rerender(); };
        }

        // a lane you click becomes active: sounds you audition in Browse play through its effects
        bool hasActiveLane() const { return active >= 0 && active < lanes.size(); }
        juce::String activeName() const { return hasActiveLane() ? lanes[active]->clip.name : juce::String(); }
        void previewThroughLane (juce::AudioBuffer<float>& b, bool loop)
        {
            if (! hasActiveLane()) return;
            applyFx (b, lanes[active]->fx, proc.renderRate(), proc.renderBpm(), loop);
            applyFx (b, master, proc.renderRate(), proc.renderBpm(), loop);
            limit (b);
        }
        void addClip (const SketchClip& c)
        {
            if (lanes.size() >= 8) lanes.remove (0);
            auto* L = new Lane();
            L->clip.name = c.name;
            L->clip.audio.makeCopyOf (c.audio);
            L->clip.beats = c.beats;
            L->clip.bpm = c.bpm;
            L->clip.colour = c.colour;
            for (int b = 0; b < 16; ++b) L->on[b] = b < bars;
            makePeaks (*L);
            lanes.add (L);
            rebuild();
            rerender();
        }
        void putSelectedInLane()
        {
            if (! hasActiveLane()) return;
            auto s = selected();
            if (! s.isObject()) return;
            juce::AudioBuffer<float> b;
            if (! proc.readSound (juce::File (s.getProperty ("p", "").toString()), b)) return;
            auto& c = lanes[active]->clip;
            c.name = s.getProperty ("n", "").toString();
            c.colour = instColour (s.getProperty ("i", "").toString());
            c.bpm = proc.renderBpm();
            if (isLoop (s)) { c.beats = juce::jmax (1.0, beatsAt (s, proc.renderBpm())); c.audio = std::move (b); }
            else
            {   // a one-shot plays once at the top of each bar
                c.beats = 4.0;
                const int bar = (int) std::round (4.0 * 60.0 / proc.renderBpm() * proc.renderRate());
                c.audio.setSize (2, bar);
                c.audio.clear();
                addSegment (c.audio, b, 0, 0, juce::jmin (bar, b.getNumSamples()), 1.0f);
            }
            makePeaks (*lanes[active]);
            repaint();
            rerender();
        }
        void refreshFromLibrary() override
        {
            auto f = CrateBridgeProcessor::bridgeDir().getChildFile ("sketch.json");
            if (! f.existsAsFile()) { info = juce::var(); crateBtn.setEnabled (false); return; }
            const auto mod = f.getLastModificationTime().toMilliseconds();
            if (mod == lastMod) return;
            lastMod = mod;
            info = juce::JSON::parse (f.loadFileAsString());
            crateBtn.setEnabled (info.isObject());
            repaint();
        }
        void paint (juce::Graphics& g) override
        {
            title (g, getLocalBounds(), "Sketch - " + juce::String (lanes.size()) + (lanes.size() == 1 ? " part" : " parts") + " - " + juce::String (bars) + " bars");
            if (info.isObject()) note (g, crateInfo, "Crate's sketch: " + info.getProperty ("name", "").toString() + ", " + info.getProperty ("bars", 0).toString() + " bars");
            label (g, fxLabel, fxTarget >= 0 && fxTarget < lanes.size() ? "Effects on " + lanes[fxTarget]->clip.name : juce::String ("Effects on the master"));
            for (int i = 0; i < fxSliders.size(); ++i)
            {
                g.setColour (muted);
                g.setFont (juce::FontOptions (11.0f));
                g.drawText (fxNames[i], fxSliders[i]->getBounds().translated (0, -14).withHeight (14), juce::Justification::centredLeft, true);
            }
            // the arrangement: a ruler, lane headers on the left, clips on a bar grid
            const auto tl = timeline();
            const float bw = (float) tl.getWidth() / (float) bars;
            auto ruler = juce::Rectangle<int> (tl.getX(), lanesTop - 22, tl.getWidth(), 20);
            g.setColour (deep);
            g.fillRoundedRectangle (ruler.toFloat(), 6.0f);
            g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
            for (int b = 0; b < bars; ++b)
            {
                g.setColour (muted);
                g.drawText (juce::String (b + 1), (int) ((float) tl.getX() + (float) b * bw) + 5, ruler.getY(), 30, ruler.getHeight(), juce::Justification::centredLeft);
            }
            if (lanes.isEmpty())
            {
                g.setColour (deep);
                g.fillRoundedRectangle (juce::Rectangle<float> ((float) tl.getX(), (float) lanesTop, (float) tl.getWidth(), 90.0f), 8.0f);
                note (g, juce::Rectangle<int> (12, lanesTop + 10, getWidth() - 24, 80), "Press + Sketch in Pattern, Chop, Stack, Chords or Kit to add what you made here. Click or drag across bars to say where each part plays. Click a lane's name to make it active: sounds you try in Browse then play through its effects.");
                return;
            }
            const auto body = juce::Rectangle<int> (tl.getX(), lanesTop, tl.getWidth(), lanes.size() * laneH);
            g.setColour (deep);
            g.fillRoundedRectangle (body.toFloat(), 8.0f);
            for (int b = 0; b <= bars; ++b)
            {
                const float x = (float) tl.getX() + (float) b * bw;
                g.setColour (b % 4 == 0 ? line2 : line);
                g.fillRect (x, (float) body.getY(), 1.0f, (float) body.getHeight());
                if (b < bars) for (int q = 1; q < 4; ++q) { g.setColour (line.withAlpha (0.45f)); g.fillRect (x + bw * (float) q / 4.0f, (float) body.getY(), 1.0f, (float) body.getHeight()); }
            }
            const bool solo = anySolo();
            for (int i = 0; i < lanes.size(); ++i)
            {
                auto* L = lanes[i];
                const bool dim = L->mute_ || (solo && ! L->solo_);
                // header
                auto hr = header (i);
                g.setColour (i == active ? panel2 : panel);
                g.fillRoundedRectangle (hr.toFloat(), 8.0f);
                if (i == active) { g.setColour (L->clip.colour); g.drawRoundedRectangle (hr.toFloat().reduced (0.5f), 8.0f, 1.5f); }
                auto badge = juce::Rectangle<float> ((float) hr.getX() + 6.0f, (float) hr.getY() + 6.0f, 18.0f, 18.0f);
                g.setColour (L->clip.colour.withAlpha (dim ? 0.4f : 1.0f));
                g.fillRoundedRectangle (badge, 5.0f);
                g.setColour (bg);
                g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
                g.drawText (juce::String (i + 1), badge.toNearestInt(), juce::Justification::centred);
                g.setColour (dim ? muted : ink);
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.drawFittedText (L->clip.name, juce::Rectangle<int> (hr.getX() + 30, hr.getY() + 5, hr.getWidth() - 36, 20), juce::Justification::centredLeft, 1);
                // clips: each run of bars that are on is one block, with the part's waveform
                const int ly = lanesTop + i * laneH + 4, lh = laneH - 8;
                for (int b = 0; b < bars;)
                {
                    if (! L->on[b]) { ++b; continue; }
                    int e2 = b;
                    while (e2 + 1 < bars && L->on[e2 + 1]) ++e2;
                    auto blk = juce::Rectangle<float> ((float) tl.getX() + (float) b * bw + 1.5f, (float) ly, (float) (e2 - b + 1) * bw - 3.0f, (float) lh);
                    g.setColour (L->clip.colour.withAlpha (dim ? 0.25f : 0.78f));
                    g.fillRoundedRectangle (blk, 6.0f);
                    g.setColour (L->clip.colour.brighter (0.3f).withAlpha (dim ? 0.3f : 0.9f));
                    g.drawRoundedRectangle (blk, 6.0f, 1.0f);
                    // waveform: the part loops along the block from where the block starts
                    if (! L->peaks.empty())
                    {
                        const int pw = (int) blk.getWidth();
                        const double perBar = 4.0 / juce::jmax (0.25, L->clip.beats);
                        g.setColour (bg.withAlpha (dim ? 0.3f : 0.55f));
                        for (int x = 0; x < pw; x += 2)
                        {
                            const double pos = std::fmod (((double) b + (double) x / (double) bw) * perBar, 1.0);
                            const float v = L->peaks[(size_t) juce::jlimit (0, (int) L->peaks.size() - 1, (int) (pos * (double) L->peaks.size()))];
                            const float h = juce::jmax (1.0f, v * (blk.getHeight() - 16.0f));
                            g.fillRect (blk.getX() + (float) x, blk.getCentreY() + 5.0f - h / 2.0f, 1.2f, h);
                        }
                    }
                    g.setColour (bg);
                    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
                    g.drawText (L->clip.name, blk.toNearestInt().reduced (6, 2).removeFromTop (14), juce::Justification::centredLeft, true);
                    b = e2 + 1;
                }
                if (i < lanes.size() - 1) { g.setColour (line); g.fillRect ((float) tl.getX(), (float) (lanesTop + (i + 1) * laneH), (float) tl.getWidth(), 1.0f); }
            }
            // playhead
            if (playFrac >= 0.0f)
            {
                const float x = (float) tl.getX() + playFrac * (float) tl.getWidth();
                g.setColour (accent);
                g.fillRect (x - 1.0f, (float) ruler.getY(), 2.0f, (float) (body.getBottom() - ruler.getY()));
            }
        }
        void showPlayhead (float f) { if (std::abs (f - playFrac) > 0.002f) { playFrac = f; repaint (0, lanesTop - 24, getWidth(), lanes.size() * laneH + 28); } }
        void resized() override
        {
            auto r = getLocalBounds();
            r.removeFromTop (30);
            int y = flow (r, { { &playBtn, 110 }, { &barsBtn, 80 }, { &crateBtn, 150 }, { &clearBtn, 70 } });
            crateInfo = { 0, y + 6, getWidth(), 18 };
            lanesTop = y + (info.isObject() ? 54 : 34);
            for (int i = 0; i < lanes.size(); ++i)
            {
                auto h = header (i).reduced (6, 0);
                auto row = juce::Rectangle<int> (h.getX() + 24, h.getBottom() - 24, h.getWidth() - 24, 20);
                auto* L = lanes[i];
                L->remove.setBounds (row.removeFromRight (22)); row.removeFromRight (3);
                L->fxBtn.setBounds (row.removeFromRight (30)); row.removeFromRight (3);
                L->solo.setBounds (row.removeFromRight (22)); row.removeFromRight (3);
                L->mute.setBounds (row.removeFromRight (22)); row.removeFromRight (4);
                L->vol.setBounds (row);
            }
            // the effects panel below the lanes
            auto fr = juce::Rectangle<int> (0, lanesTop + juce::jmax (1, lanes.size()) * laneH + 16 + (lanes.isEmpty() ? 50 : 0), getWidth(), 200);
            fxLabel = fr.removeFromTop (18);
            fr.removeFromTop (4);
            auto top = fr.removeFromTop (28);
            masterBtn.setBounds (top.removeFromLeft (120)); top.removeFromLeft (6);
            putSel.setBounds (top.removeFromLeft (200)); top.removeFromLeft (6);
            delayBox.setBounds (top.removeFromLeft (110));
            putSel.setVisible (hasActiveLane());
            fr.removeFromTop (20);
            const int cols = juce::jmax (2, juce::jmin (4, getWidth() / 150)), cw = getWidth() / cols;
            for (int i = 0; i < fxSliders.size(); ++i)
                fxSliders[i]->setBounds ((i % cols) * cw, fr.getY() + (i / cols) * 40, cw - 14, 22);
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            paintLane = -1;
            const auto tl = timeline();
            for (int i = 0; i < lanes.size(); ++i)
            {
                const auto lr = juce::Rectangle<int> (tl.getX(), lanesTop + i * laneH, tl.getWidth(), laneH);
                if (lr.contains (e.getPosition()))
                {   // click a bar to turn it on or off; drag across to paint more bars the same way
                    const int b = juce::jlimit (0, bars - 1, (e.x - tl.getX()) * bars / juce::jmax (1, tl.getWidth()));
                    paintLane = i; paintOn = ! lanes[i]->on[b];
                    lanes[i]->on[b] = paintOn;
                    repaint();
                    return;
                }
                if (header (i).withHeight (28).contains (e.getPosition()))
                {   // click a lane's name to make it the active lane (click again to let go)
                    active = active == i ? -1 : i;
                    if (active >= 0) fxTarget = active;
                    loadFxControls();
                    resized();
                    repaint();
                    return;
                }
            }
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (paintLane < 0 || paintLane >= lanes.size()) return;
            const auto tl = timeline();
            const int b = juce::jlimit (0, bars - 1, (e.x - tl.getX()) * bars / juce::jmax (1, tl.getWidth()));
            if (lanes[paintLane]->on[b] != paintOn) { lanes[paintLane]->on[b] = paintOn; repaint(); }
        }
        void mouseUp (const juce::MouseEvent&) override { if (paintLane >= 0) rerender(); paintLane = -1; }
    private:
        struct Lane { SketchClip clip; bool on[16] {}; juce::Slider vol; juce::TextButton remove { "x" }, fxBtn { "FX" }, mute { "M" }, solo { "S" }; bool ready = false, mute_ = false, solo_ = false; FxSettings fx; std::vector<float> peaks; };
        static constexpr int laneH = 58, headW = 190;
        juce::Rectangle<int> timeline() const { return { headW + 8, lanesTop, juce::jmax (80, getWidth() - headW - 8), 0 }; }
        juce::Rectangle<int> header (int i) const { return { 0, lanesTop + i * laneH + 2, headW, laneH - 4 }; }
        bool anySolo() const { for (auto* L : lanes) if (L->solo_) return true; return false; }
        static void makePeaks (Lane& L)
        {
            const int n = L.clip.audio.getNumSamples(), bins = 240;
            L.peaks.assign ((size_t) bins, 0.0f);
            if (n <= 0) return;
            float mx = 1e-4f;
            for (int i = 0; i < bins; ++i) { const int a = (int) ((juce::int64) i * n / bins), e = (int) ((juce::int64) (i + 1) * n / bins); L.peaks[(size_t) i] = L.clip.audio.getMagnitude (a, juce::jmax (1, e - a)); mx = juce::jmax (mx, L.peaks[(size_t) i]); }
            for (auto& v : L.peaks) v /= mx;
        }
        void loadFxControls()
        {
            const auto& f = fxTarget >= 0 && fxTarget < lanes.size() ? lanes[fxTarget]->fx : master;
            const float v[] = { f.lowpass, f.highpass, f.drive, f.crush, f.delay, f.reverb, f.pan };
            for (int i = 0; i < 7; ++i) fxSliders[i]->setValue (v[i], juce::dontSendNotification);
            delayBox.setSelectedId (f.delayTime + 1, juce::dontSendNotification);
            for (int i = 0; i < lanes.size(); ++i) lanes[i]->fxBtn.setToggleState (i == fxTarget, juce::dontSendNotification);
            masterBtn.setToggleState (fxTarget < 0, juce::dontSendNotification);
        }
        void storeFxControls()
        {
            auto& f = fxTarget >= 0 && fxTarget < lanes.size() ? lanes[fxTarget]->fx : master;
            f.lowpass = (float) fxSliders[0]->getValue(); f.highpass = (float) fxSliders[1]->getValue(); f.drive = (float) fxSliders[2]->getValue();
            f.crush = (float) fxSliders[3]->getValue(); f.delay = (float) fxSliders[4]->getValue(); f.reverb = (float) fxSliders[5]->getValue();
            f.pan = (float) fxSliders[6]->getValue(); f.delayTime = juce::jmax (0, delayBox.getSelectedId() - 1);
            repaint();
        }

        void rerender() { if (proc.currentTag() == tagSketch) render(); }
        void rebuild()
        {
            for (auto* L : lanes)
            {
                setupSlider (L->vol, 0.0, 1.2, L->ready ? L->vol.getValue() : 0.8);
                L->ready = true;
                L->vol.onDragEnd = [this] { rerender(); };
                L->remove.onClick = [this, L] { juce::Component::SafePointer<SketchTool> self (this); juce::MessageManager::callAsync ([self, L] { if (self == nullptr) return; self->active = -1; self->fxTarget = -1; self->lanes.removeObject (L); self->rebuild(); self->loadFxControls(); self->rerender(); }); };
                L->fxBtn.onClick = [this, L] { fxTarget = lanes.indexOf (L); loadFxControls(); repaint(); };
                addAndMakeVisible (L->vol);
                addAndMakeVisible (L->remove);
                L->mute.setClickingTogglesState (true); L->solo.setClickingTogglesState (true);
                L->mute.setToggleState (L->mute_, juce::dontSendNotification); L->solo.setToggleState (L->solo_, juce::dontSendNotification);
                L->mute.onClick = [this, L] { L->mute_ = L->mute.getToggleState(); repaint(); rerender(); };
                L->solo.onClick = [this, L] { L->solo_ = L->solo.getToggleState(); repaint(); rerender(); };
                addAndMakeVisible (L->mute);
                addAndMakeVisible (L->solo);
                addAndMakeVisible (L->fxBtn);
            }
            resized();
            repaint();
        }
        void addCrateSketch()
        {
            auto f = CrateBridgeProcessor::bridgeDir().getChildFile ("sketch.wav");
            if (! f.existsAsFile() || ! info.isObject()) return;
            SketchClip c;
            if (! proc.readSound (f, c.audio)) return;
            c.name = "Crate: " + info.getProperty ("name", "Sketch").toString();
            c.beats = (double) info.getProperty ("bars", 8) * 4.0;
            c.bpm = (double) info.getProperty ("bpm", 120.0);
            c.colour = lilac;
            addClip (c);
        }
        void render()
        {
            if (lanes.isEmpty()) { proc.stopSound(); return; }
            const double bpm = proc.renderBpm(), sr = proc.renderRate(), beat = 60.0 / bpm * sr;
            const int barLen = (int) std::round (4 * beat), total = barLen * bars;
            juce::AudioBuffer<float> out (2, total);
            out.clear();
            const bool solo = anySolo();
            for (auto* L : lanes)
            {
                if (L->mute_ || (solo && ! L->solo_)) continue;
                juce::AudioBuffer<float> fit;
                const int one = juce::jmax (64, (int) std::round (L->clip.beats * beat));
                if (one == L->clip.audio.getNumSamples()) fit.makeCopyOf (L->clip.audio);
                else resampleTo (L->clip.audio, one, fit);
                const float g = (float) L->vol.getValue();
                juce::AudioBuffer<float> lane (2, total);
                lane.clear();
                for (int b = 0; b < bars; ++b)
                {
                    if (! L->on[b]) continue;
                    for (int c = 0; c < 2; ++c)
                    {
                        const float* x = fit.getReadPointer (juce::jmin (c, fit.getNumChannels() - 1));
                        float* y = lane.getWritePointer (c) + b * barLen;
                        const int from = (int) ((juce::int64) b * barLen % one);
                        for (int j = 0; j < barLen; ++j) y[j] = x[(from + j) % one] * g;
                    }
                }
                applyFx (lane, L->fx, sr, bpm, true);
                for (int c = 0; c < 2; ++c) out.addFrom (c, 0, lane, c, 0, total);
            }
            applyFx (out, master, sr, bpm, true);
            limit (out);
            proc.playRendered (std::move (out), "Sketch", true, bars * 4.0, tagSketch);
        }
        juce::OwnedArray<Lane> lanes;
        int bars = 8, lanesTop = 80, active = -1, fxTarget = -1, paintLane = -1;
        bool paintOn = true;
        float playFrac = -1.0f;
        FxSettings master;
        juce::OwnedArray<juce::Slider> fxSliders;
        juce::StringArray fxNames;
        juce::ComboBox delayBox;
        juce::Rectangle<int> fxLabel;
        juce::TextButton masterBtn { "Master FX" }, putSel { "Put selected sound here" };
        juce::var info;
        juce::int64 lastMod = 0;
        juce::Rectangle<int> crateInfo;
        juce::TextButton playBtn { "Play sketch" }, barsBtn { "8 bars" }, crateBtn { "Add Crate's sketch" }, clearBtn { "Clear" };
    };

    /* ======================================================================
       FX: a chain of effects on everything the Bridge plays, with 8 macros
       (Macro 1-8 are plugin parameters: automate them in your DAW)
       ====================================================================== */
    class FxTool : public Tool, private juce::Timer
    {
    public:
        FxTool (CrateBridgeProcessor& p, std::function<juce::var()> sel) : Tool (p, std::move (sel))
        {
            sketchBtn.setVisible (false);
            addAndMakeVisible (presetBox);
            presetBox.setTooltip ("Ready-made chains, with macros set up for them");
            fillPresets();
            presetBox.onChange = [this] { const int i = presetBox.getSelectedId() - 1; const auto& P = bfx::presets(); if (i >= 0 && i < (int) P.size()) { bfx::loadPreset (proc.fx, P[(size_t) i]); resetMacros(); syncFromState(); } };
            for (auto* b : { &prevBtn, &nextBtn }) addAndMakeVisible (b);
            prevBtn.onClick = [this] { stepPreset (-1); };
            nextBtn.onClick = [this] { stepPreset (1); };
            addAndMakeVisible (bypass);
            bypass.onClick = [this] { proc.fx.bypass = bypass.getToggleState(); };
            addAndMakeVisible (clearAll);
            clearAll.onClick = [this] { proc.fx.clearAll(); syncFromState(); };
            addAndMakeVisible (addBtn);
            addBtn.onClick = [this] { const int s = proc.fx.firstFree(); if (s >= 0) { proc.fx.slots[s].type = bfx::Filter; proc.fx.presetName = "Custom"; syncFromState(); } };
            for (int s = 0; s < bfx::NS; ++s)
            {
                auto* r = rows.add (new Row());
                for (int t = 0; t < bfx::NumTypes; ++t) r->type.addItem (bfx::typeName (t), t + 1);
                r->type.onChange = [this, s] { proc.fx.slots[s].type = rows[s]->type.getSelectedId() - 1; proc.fx.presetName = "Custom"; syncFromState(); };
                r->on.onClick = [this, s] { proc.fx.slots[s].on = rows[s]->on.getToggleState(); };
                r->del.onClick = [this, s] { proc.fx.clearSlot (s); syncFromState(); };
                r->del.setTooltip ("Remove this effect");
                for (int k = 0; k < 5; ++k)
                {
                    auto& sl = r->p[k];
                    setupSlider (sl, 0.0, 1.0, 0.5);
                    sl.setRange (0.0, 1.0, 0.0);
                    sl.onValueChange = [this, s, k]
                    {
                        const float v = (float) rows[s]->p[k].getValue();
                        if (k < 4) proc.fx.slots[s].p[k] = v; else proc.fx.slots[s].mix = v;
                        if (learn >= 0) { proc.fx.mapTo (learn, s, k < 4 ? k : 5, learnFrom, v); }
                    };
                    sl.onDragStart = [this, s, k] { learnFrom = (float) rows[s]->p[k].getValue(); };
                    sl.onDragEnd = [this] { if (learn >= 0) { macroBtn[learn]->setToggleState (false, juce::dontSendNotification); learn = -1; repaint(); } };
                    addChildComponent (sl);
                    addChildComponent (r->lb[k]);
                    r->lb[k].setFont (juce::FontOptions (10.5f));
                    r->lb[k].setColour (juce::Label::textColourId, muted);
                }
                for (juce::Component* c : { (juce::Component*) &r->type, (juce::Component*) &r->on, (juce::Component*) &r->del }) addChildComponent (c);
            }
            for (int m = 0; m < bfx::NM; ++m)
            {
                auto* k = knobs.add (new juce::Slider());
                k->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                k->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                k->setRange (0.0, 1.0, 0.0);
                k->onDragStart = [this, m] { if (proc.macro[m] != nullptr) proc.macro[m]->beginChangeGesture(); };
                k->onDragEnd = [this, m] { if (proc.macro[m] != nullptr) proc.macro[m]->endChangeGesture(); };
                k->onValueChange = [this, m] { if (proc.macro[m] != nullptr) proc.macro[m]->setValueNotifyingHost ((float) knobs[m]->getValue()); };
                k->setTooltip ("Macro " + juce::String (m + 1) + ": automate it in your DAW");
                addAndMakeVisible (k);
                auto* n = names.add (new juce::Label());
                n->setEditable (true);
                n->setJustificationType (juce::Justification::centred);
                n->setFont (juce::FontOptions (11.0f, juce::Font::bold));
                n->onTextChange = [this, m] { proc.fx.macroName[m] = names[m]->getText(); };
                addAndMakeVisible (n);
                auto* b = macroBtn.add (new juce::TextButton ("Map"));
                b->setClickingTogglesState (true);
                b->setTooltip ("Then move any effect control: this macro takes it over, from where it was to where you leave it");
                b->onClick = [this, m] { learn = macroBtn[m]->getToggleState() ? m : -1; for (int i = 0; i < macroBtn.size(); ++i) if (i != m) macroBtn[i]->setToggleState (false, juce::dontSendNotification); repaint(); };
                addAndMakeVisible (b);
                auto* c = macroClr.add (new juce::TextButton ("x"));
                c->setTooltip ("Clear this macro");
                c->onClick = [this, m] { proc.fx.clearMacro (m); syncFromState(); };
                addAndMakeVisible (c);
            }
            addAndMakeVisible (clearMacros);
            clearMacros.onClick = [this] { for (int m = 0; m < bfx::NM; ++m) proc.fx.clearMacro (m); syncFromState(); };
            syncFromState();
            startTimerHz (15);
        }
        void paint (juce::Graphics& g) override
        {
            title (g, getLocalBounds(), "Effects", "On everything the Bridge plays: sounds, tools and the sampler. Drag-outs print them in. Macro 1-8 are plugin parameters you can automate.");
            label (g, chainLbl, "Chain");
            label (g, macroLbl, learn >= 0 ? "Macros - now move an effect control to map Macro " + juce::String (learn + 1) : juce::String ("Macros"));
            for (int s = 0; s < rows.size(); ++s)
                if (rows[s]->type.isVisible())
                {
                    g.setColour (panel);
                    g.fillRoundedRectangle (rows[s]->area.toFloat(), 10.0f);
                    // a little picture of what the macros do to this effect
                    int n = 0;
                    for (int m = 0; m < bfx::NM; ++m) for (auto& t : proc.fx.maps[m]) if (t.slot.load() == s) ++n;
                    if (n > 0) { g.setColour (gold.withAlpha (0.8f)); { auto ar = rows[s]->area; g.drawText (juce::String (n) + " macro" + (n > 1 ? "s" : ""), ar.removeFromRight (110).withTrimmedRight (40).withHeight (36), juce::Justification::centredRight, false); } }
                }
        }
        void resized() override
        {
            auto r = getLocalBounds();
            r.removeFromTop (62);
            int y = flow (r, { { &presetBox, 220 }, { &prevBtn, 30 }, { &nextBtn, 30 }, { &bypass, 90 }, { &clearAll, 80 } });
            r.setTop (y + 10);
            macroLbl = r.removeFromTop (16);
            {
                auto mr = r.removeFromTop (96);
                const int w = mr.getWidth() / bfx::NM;
                for (int m = 0; m < bfx::NM; ++m)
                {
                    auto c = mr.removeFromLeft (w).reduced (3, 0);
                    names[m]->setBounds (c.removeFromTop (18));
                    knobs[m]->setBounds (c.removeFromTop (46).reduced (juce::jmax (0, (c.getWidth() - 46) / 2), 0));
                    auto br = c.removeFromTop (22);
                    macroClr[m]->setBounds (br.removeFromRight (22));
                    macroBtn[m]->setBounds (br.reduced (1, 0));
                }
            }
            clearMacros.setBounds (r.removeFromTop (26).removeFromRight (120));
            r.removeFromTop (8);
            chainLbl = r.removeFromTop (16);
            r.removeFromTop (4);
            for (int s = 0; s < rows.size(); ++s)
            {
                auto* row = rows[s];
                if (! row->type.isVisible()) continue;
                auto a = r.removeFromTop (58);
                r.removeFromTop (6);
                row->area = a;
                auto top = a.reduced (8, 6).removeFromTop (24);
                row->type.setBounds (top.removeFromLeft (170));
                top.removeFromLeft (6);
                row->on.setBounds (top.removeFromLeft (54));
                row->del.setBounds (top.removeFromRight (28));
                auto bot = a.reduced (8, 6).removeFromBottom (20);
                const int w = bot.getWidth() / 5;
                for (int k = 0; k < 5; ++k)
                {
                    auto c = bot.removeFromLeft (w);
                    row->lb[k].setBounds (c.removeFromLeft (juce::jmin (70, c.getWidth() / 2)));
                    row->p[k].setBounds (c.reduced (2, 2));
                }
            }
            addBtn.setBounds (r.removeFromTop (28).removeFromLeft (140));
        }
    private:
        struct Row { juce::ComboBox type; juce::ToggleButton on { "On" }; juce::TextButton del { "x" }; juce::Slider p[5]; juce::Label lb[5]; juce::Rectangle<int> area; };
        juce::OwnedArray<Row> rows;
        juce::OwnedArray<juce::Slider> knobs;
        juce::OwnedArray<juce::Label> names;
        juce::OwnedArray<juce::TextButton> macroBtn, macroClr;
        juce::ComboBox presetBox;
        juce::TextButton prevBtn { "<" }, nextBtn { ">" }, clearAll { "Clear all" }, addBtn { "+ Add effect" }, clearMacros { "Clear all macros" };
        juce::ToggleButton bypass { "Bypass" };
        juce::Rectangle<int> chainLbl, macroLbl;
        int learn = -1; float learnFrom = 0.0f;

        void fillPresets()
        {
            presetBox.clear (juce::dontSendNotification);
            juce::String cat;
            const auto& P = bfx::presets();
            for (int i = 0; i < (int) P.size(); ++i)
            {
                if (cat != P[(size_t) i].cat) { cat = P[(size_t) i].cat; presetBox.addSectionHeading (cat); }
                presetBox.addItem (P[(size_t) i].name, i + 1);
            }
        }
        void stepPreset (int d)
        {
            const int n = (int) bfx::presets().size();
            int id = presetBox.getSelectedId();
            id = id <= 0 ? (d > 0 ? 1 : n) : ((id - 1 + d + n) % n) + 1;
            presetBox.setSelectedId (id, juce::sendNotificationSync);
        }
        void resetMacros() { for (int m = 0; m < bfx::NM; ++m) if (proc.macro[m] != nullptr) proc.macro[m]->setValueNotifyingHost (0.0f); }
        void syncFromState()
        {
            auto& st = proc.fx;
            bool shownEmpty = false;
            for (int s = 0; s < rows.size(); ++s)
            {
                auto* r = rows[s];
                const int t = st.slots[s].type.load();
                const bool show = t != bfx::None;
                r->type.setSelectedId (t + 1, juce::dontSendNotification);
                r->on.setToggleState (st.slots[s].on.load(), juce::dontSendNotification);
                for (juce::Component* c : { (juce::Component*) &r->type, (juce::Component*) &r->on, (juce::Component*) &r->del }) c->setVisible (show);
                for (int k = 0; k < 5; ++k)
                {
                    const juce::String nm = k < 4 ? juce::String (bfx::paramName (t, k)) : (bfx::usesMix (t) ? juce::String ("Mix") : juce::String());
                    const bool vis = show && nm.isNotEmpty();
                    r->p[k].setVisible (vis); r->lb[k].setVisible (vis);
                    r->lb[k].setText (nm, juce::dontSendNotification);
                    r->p[k].setValue (k < 4 ? st.slots[s].p[k].load() : st.slots[s].mix.load(), juce::dontSendNotification);
                }
                juce::ignoreUnused (shownEmpty);
            }
            addBtn.setVisible (st.firstFree() >= 0);
            bypass.setToggleState (st.bypass.load(), juce::dontSendNotification);
            for (int m = 0; m < bfx::NM; ++m)
            {
                names[m]->setText (st.macroName[m].isNotEmpty() ? st.macroName[m] : "Macro " + juce::String (m + 1), juce::dontSendNotification);
                int n = 0; for (auto& t : st.maps[m]) if (t.slot.load() >= 0) ++n;
                knobs[m]->setAlpha (n > 0 ? 1.0f : 0.45f);
            }
            int id = 0; const auto& P = bfx::presets();
            for (int i = 0; i < (int) P.size(); ++i) if (st.presetName == P[(size_t) i].name) id = i + 1;
            presetBox.setSelectedId (id, juce::dontSendNotification);
            if (id == 0) presetBox.setText (st.presetName, juce::dontSendNotification);
            resized();
            repaint();
        }
        void timerCallback() override
        {   // knobs follow DAW automation
            for (int m = 0; m < bfx::NM; ++m)
                if (proc.macro[m] != nullptr && ! knobs[m]->isMouseButtonDown())
                {
                    const double v = proc.macro[m]->get();
                    if (std::abs (knobs[m]->getValue() - v) > 1.0e-4) knobs[m]->setValue (v, juce::dontSendNotification);
                }
        }
    };
}
