// PocketKit - the Break Chop page: write a break or load one, see it cut into slices, and rebuild it over one to four bars.
// It edits the same break as the Break page, so everything there (lanes, filters, crush) works on this too.
#pragma once
#include "FacesView.h"

namespace pkit
{
class JungleView : public juce::Component, public juce::FileDragAndDropTarget, public juce::DragAndDropTarget
{
public:
    std::function<void (const juce::String&)> say; std::function<void()> onEdit;
    explicit JungleView (Processor& p) : proc (p) { addAndMakeVisible (pic); addAndMakeVisible (ctl); }
    void sync() { bar = juce::jlimit (0, proc.engine.pattern.brkBars - 1, bar); if (step >= proc.engine.pattern.brkBars * 16) step = -1; if (! ctl.busy()) build(); pic.repaint(); }
    void tick() { const double p = proc.playPos; if (p >= 0 || was >= 0) pic.repaint(); was = p; }
    bool key (const juce::KeyPress& k)
    {
        if (! rec || k.getModifiers().isCommandDown()) return false; const int i = juce::String ("1234qwerasdfzxcv").indexOfChar (juce::CharacterFunctions::toLowerCase (k.getTextCharacter())); if (i < 0 || i >= slices()) return i >= 0;
        hear (i); if (const double p = proc.playPos; p >= 0) { const int n = juce::roundToInt (p) % (proc.engine.pattern.brkBars * 16); at (n).plain (i); bar = n / 16; done(); } return true;
    }
    void leave() { rec = false; }
    void resized() override { auto r = getLocalBounds(); ctl.setBounds (r.removeFromRight (380).reduced (0, 2)); r.removeFromRight (12); pic.setBounds (r); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() > 0 && Library::isAudio (juce::File (f[0])); }
    void filesDropped (const juce::StringArray& f, int, int) override { load (juce::File (f[0])); }
    bool isInterestedInDragSource (const SourceDetails& d) override { return d.description.toString().startsWith ("sound:"); }
    void itemDropped (const SourceDetails& d) override { load (juce::File (d.description.toString().substring (6))); }

private:
    struct Pic : juce::Component { explicit Pic (JungleView& o) : v (o) {} JungleView& v; void paint (juce::Graphics& g) override { v.draw (g); } void mouseDown (const juce::MouseEvent& e) override { v.down (e); } void mouseDrag (const juce::MouseEvent& e) override { v.drag (e); } void mouseUp (const juce::MouseEvent&) override { if (v.mode) { v.mode = 0; v.sync(); } }
                                       void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { v.wheel (e, w); } } pic { *this };
    Processor& proc; Controls2 ctl; int bar = 0, step = -1, sel = 0, mode = 0, dv = 0, last = -1; char paintC = 'x'; bool rec = false; double was = -1; juce::uint32 wheelAt = 0; std::unique_ptr<juce::FileChooser> chooser;
    const void* peaksOf = nullptr; std::vector<std::array<float, 48>> peaks;

    static juce::Colour col (int k) { static const juce::uint32 c[] = { 0xffff5a4e, 0xfff5c842, 0xff7ddc6a, 0xff8d86a6 }; return juce::Colour (c[k & 3]); }
    int kind (int s) const { const auto& k = proc.sliceKinds(); return s >= 0 && s < (int) k.size() ? k[(size_t) s] : 3; }
    int slices() const { return (int) proc.brk.cuts.size(); }
    Pattern::Slice& at (int n) const { return proc.engine.pattern.brk[n / 16][n % 16]; }
    void done() { proc.set ("break_on", 1); proc.changedKit(); }
    void hear (int s) { if (proc.playPos < 0 || proc.get ("break_on") < 0.5f || rec) proc.playSlice (s); }
    void load (const juce::File& f) { proc.mark(); if (! proc.addBreak (f)) { if (say) say ("Couldn't read that file"); } else if (! proc.hostPlaying) proc.playButton = true; }
    int runs (int n) const { int k = 1; while ((n + k) % 16 && at (n + k).slice == kHold) ++k; return k; }      // steps a slice covers, to the end of its bar
    int owner (int n) const { for (int i = n; i >= n / 16 * 16; --i) { if (at (i).slice >= 0) return i; if (at (i).slice == kRest) return -1; } return -1; }

    void build()
    {
        ctl.clear(); auto& P = proc.engine.pattern; const int bars = P.brkBars, b = bar; const bool on = proc.get ("break_on") > 0.5f;
        auto go = [this] (std::function<void()> f) { return [this, f] { proc.mark(); f(); done(); if (! proc.hostPlaying) proc.playButton = true; }; };
        ctl.button ("Inspire me", "A new edit of this break", go ([this] { step = -1; proc.inspire (bar); })); ctl.button (on ? "Break is on" : "Break is off", "Whether the break plays with the kit", [this, on] { proc.set ("break_on", on ? 0.0f : 1.0f); sync(); }, on); ctl.newLine();
        auto s = std::make_unique<juce::ComboBox>(); auto* sb = s.get(); s->addItem ("Write my own", 6); for (int i = 0; i < 4; ++i) s->addItem (juce::String (pk::breakName (i)) + " (synth)", i + 1); s->addItem ("Acoustic drummer", 5); s->addItem ("Load a break...", 9); if (proc.brk.builtin == -1) s->addItem (proc.brk.name, 8);
        s->setSelectedId (proc.drummerOn() ? 5 : proc.brk.builtin == 4 ? 6 : proc.brk.builtin >= 0 ? proc.brk.builtin + 1 : 8, juce::dontSendNotification); s->setTooltip ("The break to cut up. You can also drop a loop on the picture");
        s->onChange = [this, sb] { const int id = sb->getSelectedId(); juce::Component::SafePointer<JungleView> me (this); juce::MessageManager::callAsync ([me, id] { if (me) me->source (id); }); }; ctl.add (std::move (s), -1); ctl.newLine();
        if (proc.brk.builtin == -1)
        {
            const double t = breakBpm(); auto len = [this] (double k) { return [this, k] { const double b = proc.brk.beats * k; if (b < 1 || b > 64) return; proc.mark(); proc.brk.beats = b; proc.breakChanged(); proc.breakOriginal(); bar = 0; step = -1; done(); }; };
            ctl.label ("Its tempo"); ctl.button ("/2", "The break is really half this fast", len (0.5)); ctl.label (juce::String (t, 1), look::ink, true); ctl.button ("x2", "The break is really twice this fast", len (2)); ctl.newLine();
        }
        ctl.label ("Bars"); for (int n : { 1, 2, 3, 4 }) ctl.button (juce::String (n), "Bars of edit", go ([this, n] { proc.breakBars (n); }), bars == n);
        ctl.newLine(); auto c = std::make_unique<juce::ComboBox>(); auto* cb = c.get(); for (int i = 0; i < 8; ++i) c->addItem (pk::cuts()[(size_t) i].name, i + 1); c->setTextWhenNothingSelected ("Cut bar " + juce::String (b + 1) + " as");
        c->onChange = [this, cb, b] { const int i = cb->getSelectedId() - 1; juce::Component::SafePointer<JungleView> me (this); juce::MessageManager::callAsync ([me, i, b] { if (me && i >= 0) { me->proc.mark(); me->proc.breakCut (b, i); if (! me->proc.hostPlaying) me->proc.playButton = true; } }); }; ctl.add (std::move (c), 128);
        ctl.button ("Chop it up", "Rearrange every bar: swaps, repeats, rolls, reverses", go ([this] { proc.chop (0.6f); })); ctl.newLine();
        ctl.label ("Moves on bar " + juce::String (b + 1), look::ink, true); ctl.newLine(); for (int m = 0; m < pk::kNumMoves; ++m) ctl.button (pk::moveName (m), pk::moveHelp (m), go ([this, m, b] { proc.breakMove (b, m); }));
        if (bars > 1) ctl.button ("Copy to next bar", "", go ([this, b, bars] { for (int i = 0; i < 16; ++i) at ((b + 1) % bars * 16 + i).set (at (b * 16 + i)); bar = (b + 1) % bars; }));
        ctl.newLine();
        if (step >= 0 && at (step).slice >= 0)
        {
            const int n = step; auto& q = at (n); auto ch = [this, go, n] (std::function<void (Pattern::Slice&)> f) { return go ([this, f, n] { f (at (n)); }); };
            ctl.label ("Step " + juce::String (n % 16 + 1) + ": slice " + juce::String (q.slice + 1), look::ink, true); ctl.newLine();
            ctl.label ("Pitch " + juce::String (q.pitch > 0 ? "+" : "") + juce::String (juce::roundToInt (q.pitch.load()))); ctl.button ("-", "A semitone down", ch ([] (Pattern::Slice& x) { x.pitch = std::max (-24.0f, x.pitch - 1); })); ctl.button ("+", "A semitone up", ch ([] (Pattern::Slice& x) { x.pitch = std::min (24.0f, x.pitch + 1); }));
            ctl.button ("Reverse", "Play it backwards", ch ([] (Pattern::Slice& x) { x.rev = ! x.rev; }), q.rev); ctl.button ("Ghost", "Play it quietly", ch ([] (Pattern::Slice& x) { x.level = x.level < 0.5f ? 1.0f : 0.28f; }), q.level < 0.5f); ctl.newLine();
            ctl.label ("Roll"); for (int r : { 2, 3, 4, 6 }) ctl.button (juce::String (r), "Repeat it inside the step", ch ([r] (Pattern::Slice& x) { x.rep = x.rep == r ? 1 : r; }), q.rep == r); ctl.label ("Stretch"); for (int x : { 2, 4 }) ctl.button ("x" + juce::String (x), "Grind it out over " + juce::String (x) + " steps, long and metallic", go ([this, n, x] { auto& t = at (n); const bool off = std::abs (t.stretch - (float) x) < 0.1f; t.stretch = off ? 1.0f : (float) x; for (int i = 1; ! off && i < x && (n + i) % 16; ++i) at (n + i).plain (kHold); }), std::abs (q.stretch - (float) x) < 0.1f);
            ctl.button ("Clear", "Empty this step", go ([this, n] { at (n).plain (kRest); step = -1; }));
        }
        else ctl.text ("Pick a slice, then click steps to place it. Click a filled step to change it, right-click to clear it, scroll to swap its slice.");
        ctl.newLine(); ctl.button (rec ? "Recording" : "Play it in", "Play slices with the keys 1234 QWER ASDF ZXCV; they land on the nearest step", [this] { rec = ! rec; if (rec) { proc.mark(); proc.set ("break_on", 1); if (! proc.hostPlaying) proc.playButton = true; if (auto* p = getParentComponent()) p->grabKeyboardFocus(); } sync(); }, rec); ctl.button ("Fine-tune", "Open this edit on the Break page: every step's level, pan, length and slide, and the break's filters and crush", [this] { if (onEdit) onEdit(); });
        ctl.resized();
    }
    double breakBpm() const { const auto a = proc.breakAudio(); return a == nullptr || a->rate <= 0 || a->audio.getNumSamples() < 1 ? 0 : proc.brk.beats * 60.0 * a->rate / a->audio.getNumSamples(); }
    void source (int id)
    {
        if (id == 8) return; if (id == 9)
        {
            chooser = std::make_unique<juce::FileChooser> ("Choose a drum break", juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3"); juce::Component::SafePointer<JungleView> sp (this);
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp] (const juce::FileChooser& c) { if (sp == nullptr) return; if (c.getResult().existsAsFile()) sp->load (c.getResult()); sp->sync(); }); return;
        }
        proc.mark(); step = -1; if (id == 5) proc.newTake(); else if (id == 6) proc.setOwnBreak(); else proc.setBuiltinBreak (id - 1); if (! proc.hostPlaying) proc.playButton = true;
    }

    // ---- the picture
    float W() const { return (float) pic.getWidth(); } float H() const { return (float) pic.getHeight(); }
    float ownH() const { return proc.brk.builtin == 4 ? 82.0f : 0.0f; }
    juce::Rectangle<float> waveR() const { return { 0, ownH(), W(), juce::jlimit (46.0f, 84.0f, H() * 0.24f) }; }
    juce::Rectangle<float> seqR() const { const float y = waveR().getBottom() + 3; return { 0, y, W(), H() - y }; }
    static constexpr float kM = 22;
    float cellW() const { return (W() - kM) / 16; }
    void look_()
    {
        const auto a = proc.breakAudio(); if (a == nullptr || peaksOf == a.get()) return; peaksOf = a.get(); peaks.clear(); float mx = 0.01f;
        for (auto& c : a->cuts) { std::array<float, 48> p {}; const int len = std::min (c.to, a->audio.getNumSamples()) - c.from; for (int i = 0; i < 48 && len > 48; ++i) { p[(size_t) i] = a->audio.getMagnitude (0, c.from + len * i / 48, std::max (1, len / 48)); mx = std::max (mx, p[(size_t) i]); } peaks.push_back (p); }
        for (auto& p : peaks) for (auto& x : p) x /= mx;
    }
    void wave (juce::Graphics& g, juce::Rectangle<float> r, int s, const Pattern::Slice* t, juce::Colour c) const
    {
        if (s < 0 || s >= (int) peaks.size() || r.getWidth() < 3 || r.getHeight() < 3) return; const int n = std::max (1, (int) (r.getWidth() / 2.4f)); g.setColour (c);
        for (int i = 0; i < n; ++i) { float u = (float) i / (float) n; if (t) { if (t->rep > 1) u = std::fmod (u * (float) t->rep, 1.0f); if (t->stretch > 1.05f) { const float k = t->stretch * 6; u = std::floor (u * k) / k * 0.8f; } if (t->rev) u = 1 - u; } const float v = std::max (0.04f, peaks[(size_t) s][(size_t) juce::jlimit (0, 47, (int) (u * 48))]) * (t ? std::max (0.35f, std::min (1.0f, t->level.load())) : 1.0f); g.fillRect (r.getX() + (float) i * r.getWidth() / (float) n, r.getCentreY() - v * r.getHeight() / 2, 1.6f, v * r.getHeight()); }
    }
    void draw (juce::Graphics& g)
    {
        { juce::Path p; p.addRoundedRectangle (pic.getLocalBounds().toFloat(), 10); g.reduceClipRegion (p); } g.fillAll (look::deep); look_(); const auto& P = proc.engine.pattern; const int bars = P.brkBars; const bool on = proc.get ("break_on") > 0.5f;
        if (proc.brk.builtin == 4)
        {
            const char* n[] = { "Kick", "Snare", "Hat", "Open hat" }; const int c[] = { 0, 1, 2, 2 }; const float w = (W() - 66) / 16;
            for (int r = 0; r < 4; ++r) { g.setColour (look::muted); g.setFont (font (11.5f)); g.drawText (n[r], 8, 3 + r * 19, 56, 18, juce::Justification::centredLeft, false); for (int s = 0; s < 16; ++s) { const char x = proc.brk.own[r][s]; g.setColour (x == 'x' ? col (c[r]) : x == 'g' ? col (c[r]).withAlpha (0.38f) : s % 4 ? look::panel : look::panel2); g.fillRoundedRectangle (juce::Rectangle<float> (64 + (float) s * w, 3 + (float) r * 19, w, 18).reduced (1.5f), 3); } }
        }
        { const auto r = waveR(); const int n = std::max (1, slices()); const float w = r.getWidth() / (float) n; for (int s = 0; s < n; ++s) { const auto c = col (kind (s)); const bool pick = s == sel; juce::Rectangle<float> q (r.getX() + (float) s * w, r.getY(), w, r.getHeight()); if (pick) { g.setColour (c.withAlpha (0.22f)); g.fillRect (q); } wave (g, q.reduced (std::min (3.0f, w * 0.1f), 12), s, nullptr, pick ? juce::Colours::white : c); if (w > 15 || s % 4 == 0) { g.setColour (pick ? juce::Colours::white : look::muted); g.setFont (font (10.5f, pick)); g.drawText (juce::String (s + 1), q.reduced (3, 1).withWidth (24), juce::Justification::topLeft, false); } g.setColour (c); g.fillRect (q.getX() + 1, q.getBottom() - 3, w - 2, pick ? 3.0f : 1.6f); } }
        const auto A = seqR(); const float h = A.getHeight() / (float) bars, w = cellW(); const double pp = proc.playPos, ps = pp < 0 || ! on ? -1 : std::fmod (pp, bars * 16.0);
        for (int b = 0; b < bars; ++b)
        {
            const float y = A.getY() + (float) b * h; if (b == bar) { g.setColour (look::gold.withAlpha (0.07f)); g.fillRect (0.0f, y, W(), h); } g.setColour (b == bar ? look::gold : look::muted); g.setFont (font (13, true)); g.drawText (juce::String (b + 1), juce::Rectangle<float> (0, y, kM, h), juce::Justification::centred, false);
            for (int i = 0; i < 16; ++i) { g.setColour (i % 4 ? look::panel : look::panel2); g.fillRoundedRectangle (juce::Rectangle<float> (kM + (float) i * w, y, w, h).reduced (1.5f, 2.5f), 4); }
            for (int i = 0; i < 16; ++i)
            {
                const int n = b * 16 + i; const auto& t = at (n); const int s = t.slice; if (s < 0) continue; const int len = runs (n); const bool now = ps >= n && ps < n + len; const auto c = col (kind (s)); const float al = (t.level < 0.5f ? 0.55f : 1.0f) * (on ? 1.0f : 0.45f); const auto q = juce::Rectangle<float> (kM + (float) i * w, y, w * (float) len, h).reduced (1.5f, 2.5f); const auto fg = now ? look::deep : look::ink;
                g.setColour (now ? c : c.withAlpha (0.24f * al)); g.fillRoundedRectangle (q, 4); const bool tall = h > 46; wave (g, tall ? q.reduced (3, 0).withTrimmedTop (14).withTrimmedBottom (12) : q.reduced (3, 5).withTrimmedLeft (16), s, &t, now ? look::deep : c.withAlpha (al)); g.setColour (fg.withAlpha (al)); g.setFont (font (11.5f, true)); g.drawText (juce::String (s + 1), q.reduced (4, 1), juce::Justification::topLeft, false);
                juce::String x; if (std::abs (t.pitch) > 0.4f) x << (t.pitch > 0 ? "+" : "") << juce::roundToInt (t.pitch.load()) << " "; if (t.rep > 1) x << "x" << t.rep.load() << " "; if (t.rev) x << "rev "; if (t.stretch > 1.05f) x << "stretch "; if (std::abs (t.slide) > 0.4f) x << "slide"; if (tall) { g.setFont (font (10.5f)); g.drawText (x, q.reduced (4, 1), juce::Justification::bottomLeft, false); } if (step == n) { g.setColour (look::ink); g.drawRoundedRectangle (q, 4, 1.8f); }
            }
        }
        if (ps >= 0) { g.setColour (look::ink); g.fillRect (kM + (float) std::fmod (ps, 16.0) * w - 1, A.getY() + std::floor ((float) ps / 16) * h + 2, 2.0f, h - 4); }
    }
    int stepAt (juce::Point<float> q) const { const auto A = seqR(); if (! A.contains (q)) return -1; const int b = juce::jlimit (0, proc.engine.pattern.brkBars - 1, (int) ((q.y - A.getY()) / A.getHeight() * (float) proc.engine.pattern.brkBars)); if (q.x < kM) return -2 - b; return b * 16 + juce::jlimit (0, 15, (int) ((q.x - kM) / cellW())); }
    void down (const juce::MouseEvent& e)
    {
        if (auto* p = getParentComponent()) p->grabKeyboardFocus(); const auto q = e.position; mode = 0;
        if (q.y < ownH()) { if (q.x < 64) return; const int s = juce::jlimit (0, 15, (int) ((q.x - 64) / ((W() - 66) / 16))), r = juce::jlimit (0, 3, (int) ((q.y - 3) / 19)); proc.mark(); char& c = proc.brk.own[r][s]; paintC = c = c == '.' ? 'x' : c == 'x' ? 'g' : '.'; dv = r; last = s; mode = 3; proc.ownChanged(); return; }
        if (waveR().contains (q)) { sel = juce::jlimit (0, slices() - 1, (int) (q.x / W() * (float) slices())); hear (sel); pic.repaint(); return; }
        const int n = stepAt (q); if (n == -1) return; if (n < -1) { bar = -2 - n; sync(); return; } bar = n / 16;
        if (e.mods.isPopupMenu()) { proc.mark(); at (n).plain (kRest); step = -1; mode = 2; done(); return; }
        if (at (n).slice >= 0) { step = n; sel = at (n).slice; hear (sel); sync(); return; }
        proc.mark(); at (n).plain (std::min (sel, slices() - 1)); step = n; mode = 1; hear (sel); done();
    }
    void drag (const juce::MouseEvent& e)
    {
        if (mode == 3) { const int s = juce::jlimit (0, 15, (int) ((e.position.x - 64) / ((W() - 66) / 16))); if (s != last) { last = s; proc.brk.own[dv][s] = paintC; proc.ownChanged(); } return; }
        if (mode == 0) return; const int n = stepAt (e.position); if (n < 0) return;
        if (mode == 2 && at (n).slice != kRest) { at (n).plain (kRest); done(); } else if (mode == 1 && at (n).slice < 0) { at (n).plain (n % 16 && at (n - 1).slice >= 0 ? (at (n - 1).slice + 1) % slices() : sel); step = n; done(); }
    }
    void wheel (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
    {
        const auto now = juce::Time::getMillisecondCounter(); if (now - wheelAt < 90 || std::abs (w.deltaY) < 0.01f) return; int n = stepAt (e.position); if (n < 0) return; n = owner (n); if (n < 0) return; if (now - wheelAt > 900) proc.mark(); wheelAt = now;
        at (n).slice = (at (n).slice + (w.deltaY > 0 ? 1 : slices() - 1)) % slices(); sel = at (n).slice; step = n; done();
    }
};
} // namespace pkit
