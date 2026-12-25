// PocketKit - the percussion loop maker: up to eight players, each with an instrument (or a sample of yours), a place
// in the room and a part you can redraw.
#pragma once
#include "Look.h"
#include "PluginProcessor.h"

namespace pkit
{
class LoopView : public juce::Component, public juce::DragAndDropTarget, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    std::function<void (const juce::String&)> say;
    explicit LoopView (Processor& p) : proc (p)
    {
        for (juce::Component* c : std::initializer_list<juce::Component*> { &make, &vary, &addL, &save, &barsBox, &on }) addAndMakeVisible (c);
        make.setTooltip ("A new loop, woven from rhythms that belong to this genre and style"); make.onClick = [this] { proc.mark(); proc.newLoop(); };
        vary.setTooltip ("Keep the loop, change some of the hits"); vary.onClick = [this] { proc.mark(); variation(); };
        addL.setTooltip ("Add another player"); addL.onClick = [this] { if ((int) proc.spec.layers.size() >= kMaxLayers) { if (say) say ("Eight layers is the most a loop holds"); return; } proc.mark(); addLayer(); };
        save.setTooltip ("Save as a loop in Music/PocketKit/Loops"); save.onClick = [this] { const auto f = proc.saveLoop(); if (say) say (f.existsAsFile() ? "Saved " + f.getFileNameWithoutExtension() : juce::String ("Make a loop first")); };
        for (int i : { 1, 2, 4 }) barsBox.addItem (juce::String (i) + (i == 1 ? " bar" : " bars"), i);
        barsBox.onChange = [this] { const int n = barsBox.getSelectedId(); auto& s = proc.spec; if (n < 1 || n == s.bars) return; proc.mark(); if (n > s.bars) for (auto& l : s.layers) for (int i = s.bars * 16; i < n * 16; ++i) l.v[i] = l.v[i % (s.bars * 16)]; s.bars = n; proc.loopChanged(); };
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "loop_on", on);
        for (int i = 0; i < 4; ++i) { auto* c = bars.add (new Chip (juce::String (i + 1))); c->onClick = [this, i] { bar = i; sync(); }; addAndMakeVisible (c); }
        struct K { const char* n; float lo, hi; bool layer; }; static const K k[11] = { { "Complexity", 0, 1, false }, { "Swing", 0, 0.5f, false }, { "Looseness", 0, 1, false }, { "Room", 0, 1, false }, { "Dirt", 0, 1, false }, { "Tone", 0, 1, false }, { "Level", 0, 1, true }, { "Pan", -1, 1, true }, { "Tune", -24, 24, true }, { "Decay", 0.2f, 3, true }, { "Late", -40, 40, true } };
        for (int i = 0; i < 11; ++i)
        {
            auto* q = knobs.add (new Knob (k[i].n, k[i].layer ? juce::Colour (0xffff9f43) : look::cyan)); q->setRange (k[i].lo, k[i].hi); addAndMakeVisible (q);
            q->textFromValueFunction = [i] (double v) { return i == 7 ? (std::abs (v) < 0.02 ? juce::String ("C") : (v < 0 ? "L" : "R") + juce::String (juce::roundToInt (std::abs (v) * 100))) : i == 8 ? juce::String (v, 1) + " st" : i == 9 ? juce::String (v, 2) + "x" : i == 10 ? juce::String (juce::roundToInt (v)) + " ms" : juce::String (juce::roundToInt (v * 100)) + "%"; };
            q->onDragStart = [this] { proc.mark(); }; q->onValueChange = [this, i, q] { if (auto* f = value (i)) { *f = (float) q->getValue(); if (i > 0) startTimer (60); } }; q->onDragEnd = [this, i] { if (i > 0) flush(); };
        }
        knobs[0]->setTooltip ("How many players and how busy. Takes effect on the next New loop");
        sync();
    }
    void sync()
    {
        const auto& s = proc.spec; bar = juce::jlimit (0, s.bars - 1, bar); sel = juce::jlimit (0, std::max (0, (int) s.layers.size() - 1), sel);
        barsBox.setSelectedId (s.bars, juce::dontSendNotification); for (int i = 0; i < 4; ++i) { bars[i]->setVisible (s.bars > 1 && i < s.bars); bars[i]->setToggleState (i == bar, juce::dontSendNotification); }
        for (int i = 0; i < knobs.size(); ++i) { auto* f = value (i); knobs[i]->setEnabled (f != nullptr); if (f != nullptr && ! knobs[i]->isMouseButtonDown()) knobs[i]->setValue (*f, juce::dontSendNotification); }
        repaint();
    }
    void tick() { const int s = proc.engine.playStep; if (s != step) { step = s; repaint(); } }
    void resized() override
    {
        auto r = getLocalBounds(); auto top = r.removeFromTop (30); auto put = [] (juce::Rectangle<int>& a, juce::Component& c, int w) { c.setBounds (a.removeFromLeft (w).reduced (0, 1)); a.removeFromLeft (6); };
        put (top, make, 86); put (top, vary, 70); put (top, addL, 84); put (top, barsBox, 86); for (auto* c : bars) put (top, *c, 34); save.setBounds (top.removeFromRight (56).reduced (0, 1)); top.removeFromRight (8); on.setBounds (top.removeFromRight (110));
        r.removeFromTop (6); auto kr = r.removeFromBottom (56); const float w = (float) kr.getWidth() / (float) knobs.size(); for (int i = 0; i < knobs.size(); ++i) knobs[i]->setBounds (juce::Rectangle<float> ((float) kr.getX() + w * (float) i, (float) kr.getY(), w, 56).toNearestInt()); r.removeFromBottom (4); area = r;
    }
    void paint (juce::Graphics& g) override
    {
        const auto& s = proc.spec; g.setColour (look::deep); g.fillRoundedRectangle (area.toFloat(), 10);
        if (s.layers.empty())
        {
            g.setColour (look::ink); g.setFont (font (15, true)); auto a = area.withSizeKeepingCentre (area.getWidth(), 60); g.drawText ("Press New loop", a.removeFromTop (26), juce::Justification::centred, false); g.setColour (look::muted); g.setFont (font (13)); g.drawText ("PocketKit weaves one from rhythms that belong to " + juce::String (pk::genreProfile (proc.genre).name) + ", then you can redraw every part.", a, juce::Justification::centredTop, true); return;
        }
        for (int i = 0; i < (int) s.layers.size(); ++i)
        {
            const auto& l = s.layers[(size_t) i]; auto r = row (i).reduced (2, 1.5f); auto n = r.removeFromLeft (kName); const auto col = colour (l).withAlpha (l.on ? 1.0f : 0.35f);
            g.setColour (i == sel ? look::panel2.brighter (0.1f) : look::panel); g.fillRoundedRectangle (n, 6); g.setColour (col); g.fillRoundedRectangle (n.removeFromLeft (6).reduced (0, 3), 2); n.removeFromLeft (7);
            for (int b = 0; b < 3; ++b) { const auto q = button (i, b); if (b == 1) { g.setColour (l.on ? look::panel2 : look::accent); g.fillRoundedRectangle (q.withSizeKeepingCentre (17, std::min (17.0f, q.getHeight())), 5); } g.setColour (b == 1 && ! l.on ? look::deep : look::lilac); g.setFont (font (11, true)); if (b == 0) { auto d = q.withSizeKeepingCentre (12, 12); g.drawRoundedRectangle (d, 3, 1.4f); for (auto o : { juce::Point<float> (3.2f, 3.2f), juce::Point<float> (6, 6), juce::Point<float> (8.8f, 8.8f) }) g.fillEllipse (d.getX() + o.x - 1.1f, d.getY() + o.y - 1.1f, 2.2f, 2.2f); } else if (b == 1) g.drawText ("M", q, juce::Justification::centred, false); else { const auto c = q.getCentre(); g.drawLine (c.x - 3.5f, c.y - 3.5f, c.x + 3.5f, c.y + 3.5f, 1.6f); g.drawLine (c.x + 3.5f, c.y - 3.5f, c.x - 3.5f, c.y + 3.5f, 1.6f); } }
            g.setColour (l.on ? look::ink : look::muted); g.setFont (font (12.5f, true)); g.drawText (l.path.isNotEmpty() ? juce::File (l.path).getFileNameWithoutExtension() : juce::String (instruments()[(size_t) l.inst].name), n.withTrimmedRight (74), juce::Justification::centredLeft, true);
            for (int k = 0; k < 16; ++k) { const auto c = cell (i, k); g.setColour (k % 4 == 0 ? look::panel2 : look::panel); g.fillRoundedRectangle (c, 3); const float v = l.v[bar * 16 + k]; if (v > 0) { g.setColour (col.withMultipliedAlpha (0.25f)); g.fillRoundedRectangle (c, 3); g.setColour (col.withMultipliedAlpha (0.45f + 0.55f * v)); g.fillRoundedRectangle (c.withTop (c.getBottom() - std::max (3.0f, c.getHeight() * v)), 3); } if (step >= 0 && step % (s.bars * 16) == bar * 16 + k) { g.setColour (look::ink.withAlpha (0.16f)); g.fillRoundedRectangle (c, 3); } }
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        mode = 0; const int i = rowAt (e.position.y); if (i < 0) return; auto& l = proc.spec.layers[(size_t) i]; sel = i;
        for (int b = 0; b < 3; ++b) if (button (i, b).contains (e.position)) { proc.mark(); if (b == 0) { l.seed = (juce::uint32) rnd.nextInt() | 1u; l.path = {}; } else if (b == 1) l.on = ! l.on; else proc.spec.layers.erase (proc.spec.layers.begin() + i); proc.loopChanged(); return; }
        if (e.position.x < (float) area.getX() + kName) { pickInstrument (i); sync(); return; }
        proc.mark(); const int k = stepAt (e.position.x); auto& v = l.v[bar * 16 + k]; from = v; at = k; if (e.mods.isPopupMenu()) { mode = 2; if (v <= 0) v = from = 0.8f; } else { mode = 1; paintV = v > 0 ? 0.0f : e.mods.isShiftDown() ? 0.4f : k % 4 == 0 ? 1.0f : 0.75f; v = paintV; } sync();
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (mode == 0 || sel >= (int) proc.spec.layers.size()) return; auto& l = proc.spec.layers[(size_t) sel]; if (mode == 1) l.v[bar * 16 + stepAt (e.position.x)] = paintV; else l.v[bar * 16 + at] = juce::jlimit (0.05f, 1.0f, from - (float) e.getDistanceFromDragStartY() / 80.0f); repaint(); }
    void mouseUp (const juce::MouseEvent&) override { if (mode) { mode = 0; flush(); } }
    bool isInterestedInDragSource (const SourceDetails& d) override { return d.description.toString().startsWith ("sound:"); } void itemDropped (const SourceDetails& d) override { own (rowAt ((float) d.localPosition.y), d.description.toString().substring (6)); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() > 0 && Library::isAudio (juce::File (f[0])); } void filesDropped (const juce::StringArray& f, int, int y) override { own (rowAt ((float) y), f[0]); }
private:
    static constexpr int kName = 236;
    juce::Colour colour (const Layer& l) const { const auto b = instruments()[(size_t) l.inst].body; return l.path.isNotEmpty() ? look::lilac : b == bSkin ? juce::Colour (0xffff9f43) : b == bShake ? juce::Colour (0xffb9d95a) : b == bMetal ? look::gold : b == bWood ? juce::Colour (0xff9b7bff) : b == bLog ? juce::Colour (0xff4a94ff) : juce::Colour (0xffea6fcf); }
    float* value (int i) { auto& s = proc.spec; if (i < 6) { float* g[6] = { &s.complexity, &s.swing, &s.human, &s.room, &s.dirt, &s.tone }; return g[i]; } if (sel < 0 || sel >= (int) s.layers.size()) return nullptr; auto& l = s.layers[(size_t) sel]; float* q[5] = { &l.vol, &l.pan, &l.tune, &l.decay, &l.late }; return q[i - 6]; }
    juce::Rectangle<float> row (int i) const { const float h = std::min (30.0f, ((float) area.getHeight() - 6) / (float) std::max (5, (int) proc.spec.layers.size())); return { (float) area.getX() + 4, (float) area.getY() + 3 + h * (float) i, (float) area.getWidth() - 8, h }; }
    int rowAt (float y) const { for (int i = 0; i < (int) proc.spec.layers.size(); ++i) if (y >= row (i).getY() && y < row (i).getBottom()) return i; return -1; }
    juce::Rectangle<float> button (int i, int b) const { const auto r = row (i); return { r.getX() + kName - 70 + (float) b * 23, r.getY(), 23, r.getHeight() }; }
    juce::Rectangle<float> cell (int i, int k) const { const auto r = row (i); const float x = r.getX() + kName + 8, w = (r.getRight() - x) / 16; return juce::Rectangle<float> (x + w * (float) k, r.getY(), w, r.getHeight()).reduced (1.5f); }
    int stepAt (float x) const { const auto a = cell (0, 0), b = cell (0, 1); return juce::jlimit (0, 15, (int) ((x - a.getX()) / (b.getX() - a.getX()))); }
    void own (int i, const juce::String& path) { if (! Library::isAudio (juce::File (path))) return; proc.mark(); if (i < 0) { if ((int) proc.spec.layers.size() >= kMaxLayers) return; addLayer (false); i = (int) proc.spec.layers.size() - 1; } proc.spec.layers[(size_t) i].path = path; sel = i; proc.loopChanged(); }
    void addLayer (bool render = true) { Layer l; const auto ids = splitText (styles()[(size_t) proc.style].perc, ','); l.inst = instrumentIndex (ids[(size_t) rnd.nextInt ((int) ids.size())]); l.seed = (juce::uint32) rnd.nextInt() | 1u; l.vol = 0.5f; l.pan = rnd.nextFloat() - 0.5f; const int h = 3 + rnd.nextInt (4), rot = rnd.nextInt (16); for (int i = 0; i < kLoopSteps; ++i) if ((((i + rot) % 16) * h) % 16 < h) l.v[i] = 0.6f + 0.3f * rnd.nextFloat(); if (proc.spec.layers.empty()) { proc.spec.style = proc.style; proc.spec.name = juce::String (styles()[(size_t) proc.style].name) + " perc"; } proc.spec.layers.push_back (l); sel = (int) proc.spec.layers.size() - 1; if (render) proc.loopChanged(); }
    void variation() { const int n = proc.spec.bars * 16; if (proc.spec.layers.empty()) { proc.newLoop(); return; } for (auto& l : proc.spec.layers) for (int i = 0; i < n; ++i) { if (rnd.nextFloat() > 0.12f) { if (l.v[i] > 0) l.v[i] = juce::jlimit (0.1f, 1.0f, l.v[i] * (0.85f + 0.3f * rnd.nextFloat())); continue; } if (l.v[i] > 0.85f) continue; l.v[i] = l.v[i] > 0 ? 0.0f : 0.3f + 0.35f * rnd.nextFloat(); } proc.loopChanged(); }
    void pickInstrument (int i)
    {
        juce::PopupMenu m; const auto& l = proc.spec.layers[(size_t) i]; for (int k = 0; k < (int) instruments().size(); ++k) m.addItem (k + 1, instruments()[(size_t) k].name, true, l.path.isEmpty() && l.inst == k);
        m.addSeparator(); const auto cur = proc.selectedSound; m.addItem (900, cur.isNotEmpty() ? "Your sample: " + juce::File (cur).getFileNameWithoutExtension() : juce::String ("Your sample: select one on the map, or drop a file here"), cur.isNotEmpty(), l.path.isNotEmpty());
        juce::Component::SafePointer<LoopView> sp (this); m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [sp, i, cur] (int r) { if (sp == nullptr || r <= 0 || i >= (int) sp->proc.spec.layers.size()) return; sp->proc.mark(); auto& q = sp->proc.spec.layers[(size_t) i]; if (r == 900) q.path = cur; else { q.inst = r - 1; q.path = {}; } sp->proc.loopChanged(); });
    }
    void flush() { stopTimer(); proc.loopChanged(); } void timerCallback() override { flush(); }
    Processor& proc; int bar = 0, sel = 0, mode = 0, at = 0, step = -1; float from = 0, paintV = 1; juce::Random rnd; juce::Rectangle<int> area;
    juce::TextButton make { "New loop" }, vary { "Vary" }, addL { "Add layer" }, save { "Save" }; juce::ToggleButton on { "Play it" }; juce::ComboBox barsBox; juce::OwnedArray<Chip> bars; juce::OwnedArray<Knob> knobs; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};
} // namespace pkit
