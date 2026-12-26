// PocketKit - the face pages: rings, a genre map, bouncing balls, words and tapping. They all write the steps below.
#pragma once
#include "Look.h"
#include "PluginProcessor.h"

namespace pkit
{
// a column of controls that wraps: labels, buttons, sliders and menus, rebuilt to suit what's on the page
class Controls2 : public juce::Component
{
public:
    void clear() { items.clear(); }
    juce::TextButton* button (const juce::String& t, const juce::String& tip, std::function<void()> f, bool on = false)
    {
        auto b = std::make_unique<juce::TextButton> (t); auto* r = b.get(); b->setTooltip (tip); b->setToggleState (on, juce::dontSendNotification);
        // pressing it may rebuild this very button, so do that once the click is over
        b->onClick = [this, f] { juce::Component::SafePointer<Controls2> me (this); juce::MessageManager::callAsync ([me, f] { if (me) f(); }); };
        add (std::move (b), 20 + (int) juce::GlyphArrangement::getStringWidth (font (13.0f, true), t)); return r;
    }
    void label (const juce::String& t, juce::Colour c = look::muted, bool bold = false) { auto l = std::make_unique<juce::Label> (juce::String(), t); l->setColour (juce::Label::textColourId, c); l->setFont (font (12.5f, bold)); l->setBorderSize ({ 0, 1, 0, 1 }); add (std::move (l), 6 + (int) juce::GlyphArrangement::getStringWidth (font (12.5f, bold), t)); }
    void text (const juce::String& t) { newLine(); auto l = std::make_unique<juce::Label> (juce::String(), t); l->setColour (juce::Label::textColourId, look::muted); l->setFont (font (12.0f)); l->setBorderSize ({ 0, 1, 0, 1 }); l->setJustificationType (juce::Justification::topLeft); l->setMinimumHorizontalScale (1.0f); add (std::move (l), -1); newLine(); }
    juce::Slider* slider (const juce::String& t, double lo, double hi, double st, double v, std::function<void (double)> f, std::function<void()> begin, std::function<void()> end)
    {
        newLine(); label (t); items.back().w = 74; auto s = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox); auto* r = s.get();
        s->setRange (lo, hi, st); s->setValue (v, juce::dontSendNotification); s->onDragStart = std::move (begin); s->onValueChange = [f, r] { f (r->getValue()); }; s->onDragEnd = std::move (end); add (std::move (s), -2); newLine(); return r;
    }
    void add (std::unique_ptr<juce::Component> c, int w) { addAndMakeVisible (*c); items.push_back ({ std::move (c), w, false }); }
    void newLine() { if (! items.empty()) items.back().brk = true; }
    bool busy() const { for (auto& i : items) if (i.c->isMouseButtonDown (true) || i.c->hasKeyboardFocus (true)) return true; return false; }
    void resized() override
    {
        int x = 0, y = 0, high = 26; bool brk = false; const int W = getWidth();
        for (auto& i : items)
        {
            const int w = i.w == -1 ? W : i.w == -2 ? W - x : std::min (W, i.w); int h = 26;
            if (auto* l = i.w == -1 ? dynamic_cast<juce::Label*> (i.c.get()) : nullptr) { juce::AttributedString a; a.append (l->getText(), l->getFont()); juce::TextLayout q; q.createLayout (a, (float) W - 4); h = (int) q.getHeight() + 6; }
            if (x > 0 && (brk || x + w > W)) { x = 0; y += high + 5; high = 26; }
            i.c->setBounds (x, y, w, h); high = std::max (high, h); x += w + 5; brk = i.brk;
        }
    }
private:
    struct Item { std::unique_ptr<juce::Component> c; int w; bool brk; };
    std::vector<Item> items;
};
inline juce::String faceTip (int f) { static const char* t[] = { "Turn each drum's circle against the others", "Drag between genres to blend their beats", "Drop balls; every bounce is a hit", "Type a phrase and hear it as a beat", "Write a break, cut it up and rebuild it", "Tap the beat in with the mouse, keys or MIDI" }; return t[f]; }

class FacesView : public juce::Component
{
public:
    std::function<void (const juce::String&)> say; std::function<void()> onSelect; std::function<int()> bar;
    explicit FacesView (Processor& p) : proc (p) { addAndMakeVisible (pic); addAndMakeVisible (ctl); }
    void show (int f) { proc.face = f; proc.recording = false; sync(); }
    void sync() { proc.pull (bar()); if (! ctl.busy()) build(); pic.repaint(); }
    void tick()
    {
        const double p = proc.playPos; if (p >= 0 || was >= 0) pic.repaint(); was = p;
        for (int v = 0; v < kPads; ++v) if (lit[v] > 0) { lit[v] -= 0.2f; pic.repaint(); }
        if (proc.recorded.exchange (false)) proc.changedKit();
    }
    bool key (const juce::KeyPress& k)
    {
        const auto c = k.getTextCharacter(); if (proc.face != pk::Tap || c < '1' || c > '8' || k.getModifiers().isCommandDown()) return false;
        tap ((int) (c - '1')); return true;
    }
    void resized() override { auto r = getLocalBounds(); ctl.setBounds (r.removeFromRight (kSide).reduced (0, 2)); r.removeFromRight (12); pic.setBounds (r); }
    static constexpr int kSide = 268;

private:
    struct Pic : juce::Component { explicit Pic (FacesView& o) : v (o) {} FacesView& v; void paint (juce::Graphics& g) override { v.draw (g); } void mouseDown (const juce::MouseEvent& e) override { v.down (e); } void mouseDrag (const juce::MouseEvent& e) override { v.move (e); } void mouseUp (const juce::MouseEvent&) override { v.up(); }
                                       void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { v.wheel (e, w); } } pic { *this };
    Controls2 ctl; Processor& proc; double was = -1; float lit[kPads] {}; bool dragging = false, moved = false; int dv = 0; float a0 = 0, da = 0; juce::uint32 wheelAt = 0;

    bool locked() { if (! proc.pads[proc.selected].locked) return false; if (say) say (name (proc.selected) + " is locked. Click its lock to change it"); return true; }
    static juce::String name (int v) { return pk::voiceName (v); }
    void pick (int v) { if (proc.selected == v) return; proc.selected = v; if (onSelect) onSelect(); }
    void put (int v, const pk::Row& r) { proc.mark(); proc.pull (bar()); proc.faces.set (v, r); proc.push (bar()); }
    void tap (int v) { lit[v] = 1; pick (v); proc.tap (v, 0.95f); pic.repaint(); }
    int stepNow() const { const double p = proc.playPos; return p < 0 ? -1 : (int) p % 16; }
    float W() const { return (float) pic.getWidth(); } float H() const { return (float) pic.getHeight(); }

    void build()
    {
        ctl.clear(); auto& k = proc.faces; const int v = proc.selected, b = bar(); auto mark = [this] { proc.mark(); }; auto done = [this] { proc.changedKit(); };
        ctl.button ("Inspire me", "Throw this page somewhere new. Locked pads stay", [this] { proc.inspire (bar()); if (! proc.hostPlaying) proc.playButton = true; });
        if (proc.engine.pattern.bars > 1) ctl.button (proc.allBars ? "Every bar" : "Bar " + juce::String (b + 1) + " only", "Whether this page writes every bar, or only the one shown below", [this] { proc.allBars = ! proc.allBars; sync(); });
        ctl.newLine();
        auto swing = [&] { ctl.slider ("Swing", 0, 0.5, 0.01, proc.get ("swing"), [this] (double x) { proc.set ("swing", (float) x); }, mark, done); };
        if (proc.face == pk::Rings)
        {
            const auto r = k.row[v]; ctl.label (name (v), padColour (v), true); ctl.label (juce::String (pk::hits (r)) + " hits"); ctl.newLine();
            auto n = [this, v] (int d) { if (locked()) return; const auto q = proc.faces.row[v]; put (v, pk::even (juce::jlimit (0, 16, pk::hits (q) + d), pk::firstHit (q))); };
            ctl.button ("Fewer", "One hit fewer, spread evenly", [n] { n (-1); }); ctl.button ("More", "One hit more, spread evenly", [n] { n (1); }); ctl.button ("Even out", "Space the hits as evenly as they go", [n] { n (0); }); ctl.newLine();
            ctl.button ("Turn left", "Every hit a step earlier", [this, v] { if (! locked()) put (v, pk::turned (proc.faces.row[v], -1)); }); ctl.button ("Turn right", "Every hit a step later", [this, v] { if (! locked()) put (v, pk::turned (proc.faces.row[v], 1)); });
            swing(); ctl.text ("Drag a ring to turn it. Click a dot to add or remove a hit. Scroll over a ring for more or fewer.");
        }
        else if (proc.face == pk::GenreMap)
        {
            ctl.slider ("Busy", 0, 1, 0.02, k.busy, [this] (double x) { proc.pull (bar()); proc.faces.busy = (float) x; pk::writeMap (proc.faces); proc.push (bar()); }, mark, done);
            ctl.button ("Beat " + juce::String (k.take + 1) + " of 3", "Each genre has three beats to blend", [this] { proc.mark(); proc.pull (bar()); proc.faces.take = (proc.faces.take + 1) % 3; pk::writeMap (proc.faces); proc.push (bar()); }); swing();
            ctl.text ("Drag the white dot between genres. Slower genres sit left and faster ones right; steady beats at the top, broken-up ones below.");
        }
        else if (proc.face == pk::Bounce)
        {
            const bool mine = k.row[v] == pk::ballRow (k.bo[v]) && pk::hits (k.row[v]) > 0; ctl.label (name (v), padColour (v), true); ctl.newLine();
            ctl.slider ("Bounciness", 0.5, 1, 0.01, k.bo[v].b, [this, v] (double x) { if (proc.pads[v].locked) return; proc.pull (bar()); proc.faces.bo[v].b = (float) x; proc.faces.set (v, pk::ballRow (proc.faces.bo[v])); proc.push (bar()); }, mark, done);
            ctl.button (mine ? "Take it away" : "Drop this ball", mine ? "Clear this drum's steps" : "Let this ball write the drum's steps", [this, v, mine] { if (! locked()) put (v, mine ? pk::Row {} : pk::ballRow (proc.faces.bo[v])); });
            ctl.text ("Drag the ball: sideways for where it lands, up for how far apart the hits are. " + juce::String (k.bo[v].b > 0.985f ? "At full bounciness it lands evenly." : "It loses height, so it speeds up into a roll."));
        }
        else if (proc.face == pk::Words)
        {
            auto e = std::make_unique<juce::TextEditor>(); auto* t = e.get(); e->setText (juce::String::fromUTF8 (k.word.c_str()), false); e->setFont (font (14)); e->setInputRestrictions (90); e->setTitle ("Phrase");
            e->onTextChange = [this, t] { if (! typing) { proc.mark(); typing = true; } proc.pull (bar()); proc.faces.word = t->getText().toStdString(); pk::writeWords (proc.faces); proc.push (bar()); }; e->onFocusLost = [this] { typing = false; }; e->onReturnKey = [this] { typing = false; giveAwayKeyboardFocus(); if (! proc.hostPlaying) proc.playButton = true; };
            ctl.add (std::move (e), -1); ctl.newLine(); swing();
            ctl.text ("The first sound of each syllable picks the drum: B or M kick, K or C snare, P clap, T or H hat, S or F open hat, D or L tom, R rim, G cowbell. A comma leaves a gap.");
        }
        else
        {
            const bool on = proc.recording; ctl.button (on ? "Recording" : "Record", "What you tap is written to the nearest step", [this] { if (proc.recording) { proc.recording = false; proc.changedKit(); } else { proc.mark(); proc.recording = true; if (! proc.hostPlaying) proc.playButton = true; } sync(); }, on);
            ctl.button ("Clear " + name (v), "Empty this drum's steps", [this, v] { if (! locked()) put (v, {}); }); ctl.newLine(); swing(); ctl.text ("Click the pads, press 1 to 8, or play MIDI drum notes. With Record on, hits land on the nearest step.");
        }
        ctl.resized();
    }

    // ---- pictures
    void back (juce::Graphics& g, juce::uint32 a, juce::uint32 b) { juce::Path p; p.addRoundedRectangle (pic.getLocalBounds().toFloat(), 10); g.reduceClipRegion (p); g.setGradientFill (juce::ColourGradient (juce::Colour (a), 0, 0, juce::Colour (b), 0, H(), false)); g.fillAll(); }
    void draw (juce::Graphics& g) { switch (proc.face) { case pk::Rings: rings (g); break; case pk::GenreMap: map (g); break; case pk::Bounce: bounce (g); break; case pk::Words: words (g); break; default: pads (g); } }
    static constexpr float PI = juce::MathConstants<float>::pi, TAU = juce::MathConstants<float>::twoPi;
    float ringR() const { return std::min (W(), H()) / 2 - 12; }
    int ringAt (juce::Point<float> q, float* a = nullptr) const { const auto d = q - juce::Point<float> (W() / 2, H() / 2); if (a) *a = std::atan2 (d.y, d.x); const float R = ringR(), gap = R * 0.76f / 7; const int v = juce::roundToInt ((R - d.getDistanceFromOrigin()) / gap); return v < 0 || v > 7 ? -1 : v; }
    void rings (juce::Graphics& g)
    {
        back (g, 0xff0f0d18, 0xff16121f); const auto& k = proc.faces; const float cx = W() / 2, cy = H() / 2, R = ringR(), r0 = R * 0.24f, gap = (R - r0) / 7; const double p = proc.playPos; const double ps = p < 0 ? -1 : std::fmod (p, 16.0) / 16; const int now = stepNow(); auto pt = [&] (float a, float r) { return juce::Point<float> (cx + std::cos (a) * r, cy + std::sin (a) * r); };
        g.setColour (juce::Colours::white.withAlpha (0.08f)); for (int s = 0; s < 16; s += 4) { const float a = (float) s / 16 * TAU - PI / 2; g.drawLine (juce::Line<float> (pt (a, r0 * 0.8f), pt (a, R + 6)), 1); }
        if (ps >= 0) { const float a = (float) ps * TAU; for (int i = 0; i < 12; ++i) { juce::Path w; w.addPieSegment (cx - R - 6, cy - R - 6, 2 * R + 12, 2 * R + 12, a - (float) (i + 1) * 0.06f, a - (float) i * 0.06f + 0.004f, r0 * 0.8f / (R + 6)); g.setColour (juce::Colours::white.withAlpha (0.12f * (1 - (float) i / 12))); g.fillPath (w); } g.setColour (juce::Colours::white); g.drawLine (juce::Line<float> (pt (a - PI / 2, r0 * 0.8f), pt (a - PI / 2, R + 6)), 2); }
        for (int v = 0; v < 8; ++v)
        {
            const float r = R - (float) v * gap, al = k.lock[v] ? 0.45f : 1.0f, tn = dragging && dv == v ? da : 0; const bool sel = v == proc.selected; const auto c = padColour (v); g.setColour (c.withAlpha ((sel ? 0.5f : 0.2f) * al)); g.drawEllipse (cx - r, cy - r, 2 * r, 2 * r, sel ? 2.0f : 1.0f);
            juce::Path poly; int n = 0; for (int s = 0; s < 16; ++s) if (k.row[v][(size_t) s]) { const auto q = pt ((float) s / 16 * TAU - PI / 2 + tn, r); if (n++) poly.lineTo (q); else poly.startNewSubPath (q); } poly.closeSubPath(); if (n > 1 && n < 9) { g.setColour (c.withAlpha ((sel ? 0.13f : 0.045f) * al)); g.fillPath (poly); }
            for (int s = 0; s < 16; ++s) { const bool on = k.row[v][(size_t) s], hit = on && s == now; const auto q = pt ((float) s / 16 * TAU - PI / 2 + tn, r); const float z = on ? std::min (8.0f, gap * 0.38f) * (sel ? 1.15f : 1) * (hit ? 1.5f : 1) : 1.6f; if (hit) { g.setColour (c.withAlpha (0.3f)); g.fillEllipse (q.x - z * 2, q.y - z * 2, z * 4, z * 4); } g.setColour ((on ? (hit ? juce::Colours::white : c) : c.withAlpha (0.35f)).withMultipliedAlpha (al)); g.fillEllipse (q.x - z, q.y - z, 2 * z, 2 * z); }
        }
        g.setColour (look::ink); g.setFont (font (13.5f, true)); g.drawText (name (proc.selected), juce::Rectangle<float> (cx - 50, cy - 16, 100, 16), juce::Justification::centred, false); g.setColour (look::muted); g.setFont (font (11.5f)); g.drawText (juce::String (pk::hits (k.row[proc.selected])) + " in 16", juce::Rectangle<float> (cx - 50, cy, 100, 15), juce::Justification::centred, false);
    }
    void map (juce::Graphics& g)
    {
        back (g, 0xff0c1a1e, 0xff10252c); const auto& k = proc.faces; const auto& S = pk::mapSpots(); const auto w4 = pk::mapWeights (k.mapX, k.mapY); const juce::Point<float> me (k.mapX * W(), k.mapY * H()); auto wt = [&] (int i) { for (auto& w : w4) if (w.g == i) return w.w; return 0.0f; };
        for (int i = 0; i < pk::kNumGenres; ++i) { const float w = wt (i), r = 50 + 56 * w, x = S[(size_t) i].x * W(), y = S[(size_t) i].y * H(); const auto c = padColour (i); g.setGradientFill (juce::ColourGradient (c.withAlpha (0.16f + 0.4f * w), x, y, c.withAlpha (0.0f), x + r, y, true)); g.fillEllipse (x - r, y - r, 2 * r, 2 * r); }
        for (auto& w : w4) if (w.w > 0.03f) { g.setColour (juce::Colours::white.withAlpha (0.15f + 0.7f * w.w)); g.drawLine (me.x, me.y, S[(size_t) w.g].x * W(), S[(size_t) w.g].y * H(), 1 + 5 * w.w); }
        for (int i = 0; i < pk::kNumGenres; ++i) { const float w = wt (i), x = S[(size_t) i].x * W(), y = S[(size_t) i].y * H(), r = 4 + 7 * w; g.setColour (padColour (i)); g.fillEllipse (x - r, y - r, 2 * r, 2 * r); g.setColour (w > 0.03f ? look::ink : look::ink.withAlpha (0.7f)); g.setFont (font (12.5f, w > 0.2f)); g.drawText (juce::String (pk::genreProfile (i).name) + (w > 0.05f ? "  " + juce::String (juce::roundToInt (w * 100)) + "%" : juce::String()), juce::Rectangle<float> (x - 90, y - 23 - 6 * w, 180, 16), juce::Justification::centred, false); }
        const int s = stepNow(); const float pu = s >= 0 && k.row[0][(size_t) s] ? 1.25f : 1.0f; auto dot = [&] (float r, juce::Colour c) { g.setColour (c); g.fillEllipse (me.x - r, me.y - r, 2 * r, 2 * r); }; dot (22 * pu, juce::Colours::white.withAlpha (0.18f)); dot (10 * pu, juce::Colours::white); dot (4, juce::Colour (0xff10252c));
    }
    juce::Point<float> ballAt (const pk::Ball& o) const { const float gy = H() - 32, w = (W() - 40) / 16; return { 20 + ((float) o.s + 0.5f) * w, gy - std::min (gy - 14, (float) o.h / 8 * (gy - 14)) }; }
    void bounce (juce::Graphics& g)
    {
        back (g, 0xff1f1228, 0xff4a2430); const auto& k = proc.faces; const float gy = H() - 32, L = 20, w = (W() - 2 * L) / 16; auto X = [&] (float t) { return L + t * w + w / 2; }; auto hy = [&] (float q) { return std::min (gy - 14, q / 8 * (gy - 14)); }; const double p = proc.playPos; const int now = stepNow();
        g.setColour (juce::Colours::black.withAlpha (0.28f)); g.fillRect (0.0f, gy, W(), H() - gy); for (int s = 0; s < 16; ++s) { g.setColour (juce::Colours::white.withAlpha (s % 4 ? 0.16f : 0.45f)); g.fillRect (X ((float) s) - 0.75f, gy, 1.5f, s % 4 ? 5.0f : 9.0f); if (s % 4 == 0) { g.setFont (font (11.5f)); g.drawText (juce::String (s / 4 + 1), juce::Rectangle<float> (X ((float) s) - 10, gy + 11, 20, 15), juce::Justification::centred, false); } }
        for (int n = 0; n < 8; ++n)
        {
            const int v = n == 7 ? proc.selected : n < proc.selected ? n : n + 1; const auto& o = k.bo[v]; const bool sel = v == proc.selected, mine = k.row[v] == pk::ballRow (o); if (! mine && ! sel) continue; const float al = (sel ? 1.0f : 0.4f) * (k.lock[v] ? 0.5f : 1); const auto c = padColour (v).withMultipliedAlpha (al); const auto T = pk::bounces (o); if (T.empty()) continue;
            juce::Path q; q.startNewSubPath (X (T[0].first), gy - hy ((float) o.h)); q.lineTo (X (T[0].first), gy); for (size_t i = 0; i + 1 < T.size(); ++i) { const float a = X (T[i].first), b = X (T[i + 1].first); q.quadraticTo ((a + b) / 2, gy - 2 * hy (T[i].second), b, gy); }
            g.setColour (c); juce::PathStrokeType st (sel ? 2.4f : 1.3f); if (mine) g.strokePath (q, st); else { juce::Path d; const float ds[] = { 4, 6 }; st.createDashedStroke (d, q, ds, 2); g.fillPath (d); }
            for (auto& t : T) { const int s = (int) std::floor (t.first + 0.5f); if (s > 15) continue; g.setColour (mine && s == now ? juce::Colours::white : c); const float r = sel ? 6.5f : 4; g.fillEllipse (X ((float) s) - r, gy + 2 - r / 2, 2 * r, r); }
            auto b = ballAt (o); if (p >= 0 && mine) { const float t = (float) std::fmod (p, 16.0); int i = -1; for (int j = 0; j < (int) T.size(); ++j) if (T[(size_t) j].first <= t) i = j; if (i >= 0 && i + 1 < (int) T.size()) { const auto a = T[(size_t) i], z = T[(size_t) i + 1]; const float u = (t - a.first) / (z.first - a.first); b = { X (a.first) + (X (z.first) - X (a.first)) * u, gy - 4 * hy (a.second) * u * (1 - u) }; } else if (i >= 0) b = { X (T[(size_t) i].first), gy }; }
            const float r = sel ? 11 : 6.5f; g.setColour (c.withMultipliedAlpha (0.3f)); g.fillEllipse (b.x - r * 1.8f, b.y - r * 2.5f, r * 3.6f, r * 3.6f); g.setColour (c); g.fillEllipse (b.x - r, b.y - r * 1.7f, 2 * r, 2 * r); g.setColour (juce::Colours::white.withAlpha (0.75f * al)); g.fillEllipse (b.x - r * 0.6f, b.y - r * 1.35f, r * 0.55f, r * 0.55f);
        }
    }
    void words (juce::Graphics& g)
    {
        back (g, 0xff1a1626, 0xff13101d); const auto& k = proc.faces; const auto P = pk::wordPlan (k.word); const float L = 20, w = (W() - 2 * L) / 16, cy = H() * 0.42f; const double p = proc.playPos; const int now = stepNow(); g.setColour (look::line2); for (int s = 0; s < 16; ++s) g.fillRect (L + (float) s * w, cy + 38, w - 3, s % 4 ? 2.0f : 4.0f); if (p >= 0) { g.setColour (look::accent); g.fillRect (L + (float) std::fmod (p, 16.0) / 16 * (W() - 2 * L), cy - 50, 2.0f, 100.0f); }
        for (size_t i = 0; i < P.size(); ++i) { const auto& x = P[i]; const float X = L + (float) x.s * w; const bool hot = x.s == now && k.row[x.v][(size_t) x.s]; const int nx = (i + 1 < P.size() ? P[i + 1].s : 16) - x.s; const float fs = juce::jlimit (13.0f, 38.0f, w * (float) nx * 1.05f / std::max (1.6f, (float) x.t.size() * 0.56f)), up = hot ? -6.0f : 0.0f; g.setColour (hot ? padColour (x.v) : look::ink); g.setFont (font (fs, true)); g.drawText (juce::String (x.t), juce::Rectangle<float> (X, cy - 28 + up, 240, 56), juce::Justification::centredLeft, false); const float r = hot ? 8 : 6; g.setColour (padColour (x.v)); g.fillEllipse (X + 7 - r, cy + 53 - r + up, 2 * r, 2 * r); g.setColour (look::muted); g.setFont (font (11.5f)); if (w * (float) nx > 46 || i % 2 == 0) g.drawText (name (x.v), juce::Rectangle<float> (X, cy + 66, std::max (70.0f, w * (float) nx), 15), juce::Justification::left, false); }
        if (P.empty()) { g.setColour (look::muted); g.setFont (font (15)); g.drawText ("Type something with a few syllables on the right", pic.getLocalBounds(), juce::Justification::centred, false); }
    }
    juce::Rectangle<float> padRect (int v) const { const float w = (W() - 8) / 4, h = (H() - 8) / 2; return juce::Rectangle<float> (4 + (float) (v % 4) * w, 4 + (float) (v / 4) * h, w, h).reduced (5); }
    void pads (juce::Graphics& g)
    {
        back (g, 0xff16121f, 0xff100d17); const int now = stepNow();
        for (int v = 0; v < 8; ++v) { const auto r = padRect (v); const auto c = padColour (v); const bool on = lit[v] > 0 || (now >= 0 && proc.faces.row[v][(size_t) now]); g.setColour (c.withAlpha (on ? 0.85f : 0.2f)); g.fillRoundedRectangle (r, 14); g.setColour (c); g.drawRoundedRectangle (r, 14, v == proc.selected ? 2.4f : 1.1f); g.setColour (on ? look::deep : look::ink); g.setFont (font (16, true)); g.drawText (name (v), r, juce::Justification::centred, false); g.setFont (font (12)); g.drawText (juce::String (v + 1), r.reduced (11, 8), juce::Justification::topLeft, false); }
    }

    // ---- mouse
    void down (const juce::MouseEvent& e)
    {
        if (auto* p = getParentComponent()) p->grabKeyboardFocus();
        const auto q = e.position; dragging = moved = false; proc.pull (bar()); const int f = proc.face;
        if (f == pk::Rings) { const int v = ringAt (q, &a0); if (v < 0) return; pick (v); dv = v; da = 0; dragging = true; }
        else if (f == pk::GenreMap) { proc.mark(); proc.hasFill = false; dragging = true; move (e); }
        else if (f == pk::Bounce) { int best = -1; float bd = 28; for (int v = 0; v < 8; ++v) { const auto& o = proc.faces.bo[v]; if (v != proc.selected && proc.faces.row[v] != pk::ballRow (o)) continue; const float d = ballAt (o).getDistanceFrom (q); if (d < bd) { bd = d; best = v; } } if (best >= 0) pick (best); if (locked()) return; proc.mark(); dv = proc.selected; dragging = true; move (e); }
        else if (f == pk::Tap) for (int v = 0; v < 8; ++v) if (padRect (v).contains (q)) tap (v);
    }
    void move (const juce::MouseEvent& e)
    {
        if (! dragging) return; const auto q = e.position; auto& k = proc.faces;
        if (proc.face == pk::Rings) { if (! moved && e.getDistanceFromDragStart() < 6) return; moved = true; float a; ringAt (q, &a); a -= a0; while (a > PI) a -= TAU; while (a < -PI) a += TAU; da = proc.pads[dv].locked ? 0 : a; pic.repaint(); }
        else if (proc.face == pk::GenreMap) { k.mapX = juce::jlimit (0.03f, 0.97f, q.x / W()); k.mapY = juce::jlimit (0.04f, 0.96f, q.y / H()); pk::writeMap (k); proc.push (bar()); }
        else if (proc.face == pk::Bounce) { const float gy = H() - 32, w = (W() - 40) / 16; auto& o = k.bo[dv]; o.s = juce::jlimit (0, 15, juce::roundToInt ((q.x - 20) / w - 0.5f)); o.h = juce::jlimit (1, 8, juce::roundToInt ((gy - q.y) / (gy - 14) * 8)); k.set (dv, pk::ballRow (o)); proc.push (bar()); pic.repaint(); }
    }
    void up()
    {
        if (! dragging) return; dragging = false; if (proc.face != pk::Rings) { sync(); return; }
        if (locked()) { pic.repaint(); return; } auto r = proc.faces.row[dv]; bool on = false; if (moved) r = pk::turned (r, juce::roundToInt (da / TAU * 16)); else { const int s = ((juce::roundToInt ((a0 + PI / 2) / TAU * 16) % 16) + 16) % 16; on = r[(size_t) s] = ! r[(size_t) s]; } da = 0; put (dv, r); if (on && proc.playPos < 0) proc.engine.hit (dv, 0.9f);
    }
    void wheel (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
    {
        const auto now = juce::Time::getMillisecondCounter(); if (proc.face != pk::Rings || now - wheelAt < 110 || std::abs (w.deltaY) < 0.01f) return; const int v = ringAt (e.position); if (v < 0 || proc.pads[v].locked) return; if (now - wheelAt > 900) proc.mark(); wheelAt = now; pick (v);
        proc.pull (bar()); const auto r = proc.faces.row[v]; proc.faces.set (v, pk::even (juce::jlimit (0, 16, pk::hits (r) + (w.deltaY > 0 ? 1 : -1)), pk::firstHit (r))); proc.push (bar());
    }
    bool typing = false;
};
} // namespace pkit
