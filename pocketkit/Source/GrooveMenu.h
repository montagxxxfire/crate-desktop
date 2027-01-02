// PocketKit - the list of grooves: search and character across the top, groups with counts down the left, every groove with a picture of
// its first bar and a heart, and the one you're pointing at described on the right. Laid out like Cinderblock's preset menu.
#pragma once
#include "Look.h"
#include "PluginProcessor.h"

namespace pkit
{
struct GrooveCard { juce::String name; juce::uint8 v[4][16] {}; int family = 0, mine = -1, tags = 0; };      // v: kick, snare, hats, toms and cymbals, how hard
class GrooveMenu : public juce::Component
{
public:
    std::function<void (const DrumSpec&)> onUse; std::function<void (const juce::File&)> onMine; std::function<void()> onClose; juce::String now;
    explicit GrooveMenu (Processor& p) : proc (p)
    {
        setWantsKeyboardFocus (true); search.setTextToShowWhenEmpty ("Search grooves", look::muted); search.setFont (font (14)); search.setIndents (10, 8); search.onTextChange = [this] { text = search.getText().trim().toLowerCase(); scroll = 0; sift(); }; search.onEscapeKey = [this] { if (search.isEmpty()) { if (onClose) onClose(); } else { search.clear(); text = {}; sift(); } }; addAndMakeVisible (search);
        for (int i = 0; i < kTags; ++i) { auto* c = tags.add (new Chip (tagName (i))); c->onClick = [this, i] { want ^= 1 << i; scroll = 0; sift(); }; addAndMakeVisible (c); } close.onClick = [this] { if (onClose) onClose(); }; addAndMakeVisible (close);
        favs.addLines (favFile().loadFileAsString()); favs.removeEmptyStrings();
    }
    void open() { build(); int g = -1; for (auto& c : cards) if (c.name == now) g = c.mine >= 0 ? kMine : families()[(size_t) c.family].group; group = g; text = {}; search.setText ({}, false); want = 0; scroll = 0; sift(); setVisible (true); toFront (true); }
    // the next one along, in the list as it's narrowed now
    void step (int d) { build(); if (shown.empty()) { want = 0; text = {}; group = kAll; sift(); } if (shown.empty()) return; int at = -1; for (int i = 0; i < (int) shown.size(); ++i) if (cards[(size_t) shown[(size_t) i]].name == now) at = i; const int n = (int) shown.size(); use (shown[(size_t) (at < 0 ? (d > 0 ? 0 : n - 1) : (at + d + n) % n)]); }
    void surprise() { build(); if (! cards.empty()) use (juce::Random::getSystemRandom().nextInt ((int) grooves().size())); }
    int count() const { return (int) cards.size(); } int showing() const { return (int) shown.size(); } void pick (int i) { use (shown[(size_t) i]); } void find (const juce::String& t) { text = t.toLowerCase(); group = kAll; sift(); }
    void changed() { built = false; if (isVisible()) { build(); sift(); } }

    void resized() override
    {
        auto r = getLocalBounds(); auto top = r.removeFromTop (48).reduced (10, 9); search.setBounds (top.removeFromLeft (220)); top.removeFromLeft (10); close.setBounds (top.removeFromRight (64)); for (auto* c : tags) { const int w = c->idealWidth() + 6; c->setVisible (top.getWidth() > w + 8); c->setBounds (top.removeFromLeft (w)); top.removeFromLeft (5); }
        left = r.removeFromLeft (176).reduced (8, 6); right = r.getWidth() > 620 ? r.removeFromRight (236) : juce::Rectangle<int>(); mid = r.reduced (6, 4); cols = juce::jlimit (1, 4, mid.getWidth() / 200);
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (look::deep); g.setColour (look::panel); g.fillRect (getLocalBounds().withHeight (48)); g.setColour (look::line2); g.fillRect (left.getRight() + 8, 48, 1, getHeight()); if (! right.isEmpty()) g.fillRect (right.getX(), 48, 1, getHeight());
        // groups
        const float gh = groupH(); for (int i = 0; i < kGrooveGroups + 3; ++i) { const int id = groupAt (i); const auto b = juce::Rectangle<float> ((float) left.getX(), (float) left.getY() + gh * (float) i, (float) left.getWidth(), gh - 2); const bool on = group == id && text.isEmpty(), o = b.contains (mouse); if (on || o) { g.setColour (on ? look::ink : look::panel2); g.fillRoundedRectangle (b, 5); } g.setColour (on ? look::deep : look::ink); g.setFont (font (13.5f, on)); g.drawText (groupName (id), b.reduced (10, 0), juce::Justification::centredLeft, true); g.setColour (on ? look::deep : look::muted); g.setFont (font (11.5f)); g.drawText (juce::String (counts[(size_t) i]), b.reduced (9, 0), juce::Justification::centredRight, false); }
        // the grooves
        {
            juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (mid); for (auto& h : heads) { const float y = (float) mid.getY() + h.y - scroll; if (y > (float) mid.getBottom() || y < (float) mid.getY() - 30) continue; g.setColour (look::muted); g.setFont (font (12.5f, true)); g.drawText (h.name, juce::Rectangle<float> ((float) mid.getX() + 6, y, 400, 26), juce::Justification::centredLeft, false); g.setFont (font (11.5f)); g.drawText (h.about, juce::Rectangle<float> ((float) mid.getX() + 14 + juce::GlyphArrangement::getStringWidth (font (12.5f, true), h.name), y, (float) mid.getWidth(), 26), juce::Justification::centredLeft, true); }
            over = -1; for (size_t i = 0; i < shown.size(); ++i) { const auto b = cell (i); if (b.getBottom() < (float) mid.getY() || b.getY() > (float) mid.getBottom()) continue; const auto& c = cards[(size_t) shown[i]]; const bool on = c.name == now, o = b.contains (mouse) && mid.toFloat().contains (mouse); if (o) over = shown[i]; if (on || o) { g.setColour (on ? look::gold : look::panel2); g.fillRoundedRectangle (b, 6); } picture (g, c, b.withTrimmedLeft (7).withWidth (46).reduced (0, 8), on ? look::deep : look::lilac, on); g.setColour (on ? look::deep : look::ink); g.setFont (font (13.5f, on)); g.drawText (c.name, b.withTrimmedLeft (62).withTrimmedRight (c.mine >= 0 ? 44.0f : 24.0f), juce::Justification::centredLeft, true); const bool f = favs.contains (c.name); if (f || o || on) heart (g, { b.getRight() - 14, b.getCentreY() }, f, on ? look::deep : look::ink); if (c.mine >= 0 && (o || on)) { g.setColour (on ? look::deep : look::ink); const float x = b.getRight() - 34, y = b.getCentreY(); g.drawLine (x - 4, y - 4, x + 4, y + 4, 1.6f); g.drawLine (x - 4, y + 4, x + 4, y - 4, 1.6f); } }
            if (shown.empty()) { g.setColour (look::muted); g.setFont (font (13.5f)); g.drawFittedText (text.isNotEmpty() || want ? "Nothing matches." : group == kFavs ? "No favorites yet. Press the heart beside a groove to keep it here." : "Nothing saved yet. Press Save to keep your own groove here.", mid.reduced (8).withHeight (40), juce::Justification::topLeft, 2); }
        }
        if (full > (float) mid.getHeight()) { const float h = (float) mid.getHeight(), bh = std::max (24.0f, h * h / full); g.setColour (look::line2.brighter (0.2f)); g.fillRoundedRectangle ((float) mid.getRight() - 1, (float) mid.getY() + (h - bh) * scroll / (full - h), 4, bh, 2); }
        // what it is
        int d = over; if (d < 0) for (size_t i = 0; i < cards.size(); ++i) if (cards[i].name == now) d = (int) i; if (right.isEmpty() || d < 0) return; auto q = right.reduced (14, 14); const auto& c = cards[(size_t) d]; auto pic = q.removeFromTop (96).toFloat(); g.setColour (look::panel); g.fillRoundedRectangle (pic, 9); picture (g, c, pic.reduced (10, 12), look::gold, false); q.removeFromTop (12); g.setColour (look::ink); g.setFont (font (18, true)); g.drawFittedText (c.name, q.removeFromTop (26), juce::Justification::centredLeft, 1, 0.8f);
        const auto& F = families()[(size_t) c.family]; g.setColour (look::muted); g.setFont (font (12.5f)); g.drawText (c.mine >= 0 ? "Mine" : grooveGroups()[F.group], q.removeFromTop (18), juce::Justification::centredLeft, true); q.removeFromTop (8); g.setColour (look::ink); g.setFont (font (13)); g.drawFittedText (F.about, q.removeFromTop (54), juce::Justification::topLeft, 3, 1); auto fact = [&] (const char* t, const juce::String& v) { if (v.isEmpty() || q.getHeight() < 36) return; g.setColour (look::muted); g.setFont (font (11.5f, true)); g.drawText (t, q.removeFromTop (16), juce::Justification::centredLeft, false); g.setColour (look::ink); g.setFont (font (13)); g.drawFittedText (v, q.removeFromTop (20), juce::Justification::topLeft, 1, 0.8f); q.removeFromTop (6); };
        fact ("Played by", F.name); if (c.mine < 0) { const auto& G = grooves()[(size_t) d]; fact ("Kit", kitPresets()[(size_t) (G.kit >= 0 ? G.kit : F.kit)].name); juce::String t; for (int i = 0; i < kTags; ++i) if ((c.tags >> i) & 1) t << (t.isEmpty() ? "" : ", ") << tagName (i); fact ("Character", t); }
    }
    void mouseMove (const juce::MouseEvent& e) override { mouse = e.position; repaint(); } void mouseExit (const juce::MouseEvent&) override { mouse = { -1, -1 }; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { dragFrom = scroll; } void mouseDrag (const juce::MouseEvent& e) override { if (mid.contains (e.getMouseDownPosition()) && std::abs (e.getDistanceFromDragStartY()) > 5) { scroll = dragFrom - (float) e.getDistanceFromDragStartY(); clampScroll(); } }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (std::abs (e.getDistanceFromDragStartY()) > 5) return; mouse = e.position; if (left.contains (e.getPosition())) { const int i = (int) ((e.position.y - (float) left.getY()) / groupH()); if (i >= 0 && i < kGrooveGroups + 3) { group = groupAt (i); text = {}; search.setText ({}, false); scroll = 0; sift(); } return; } if (! mid.contains (e.getPosition())) return;
        for (size_t i = 0; i < shown.size(); ++i) if (const auto b = cell (i); b.contains (e.position)) { const auto c = cards[(size_t) shown[i]]; if (e.position.x > b.getRight() - 26) { if (favs.contains (c.name)) favs.removeString (c.name); else favs.add (c.name); favFile().replaceWithText (favs.joinIntoString ("\n")); sift(); return; } if (c.mine >= 0 && e.position.x > b.getRight() - 46) { proc.myGrooves()[c.mine].file.moveToTrash(); built = false; build(); sift(); return; } use (shown[i]); return; }
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { scroll -= w.deltaY * 260; clampScroll(); }
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; } if (k == juce::KeyPress::upKey || k == juce::KeyPress::downKey) { step (k == juce::KeyPress::upKey ? -1 : 1); return true; } return false; }
private:
    enum { kAll = -1, kFavs = -2, kMine = -3, kTags = 8 }; static const char* tagName (int i) { static const char* n[kTags] = { "Busy", "Sparse", "Swung", "Straight", "Ghost notes", "Ride", "Open hats", "Side stick" }; return n[i]; }
    static juce::File favFile() { return Library::dataDir().getChildFile ("groove favorites.txt"); } float groupH() const { return std::min (34.0f, (float) left.getHeight() / (float) (kGrooveGroups + 3)); } static int groupAt (int i) { return i == 0 ? kAll : i == 1 ? kFavs : i == 2 ? kMine : i - 3; } static juce::String groupName (int id) { return id == kAll ? "All" : id == kFavs ? "Favorites" : id == kMine ? "Mine" : grooveGroups()[id]; }
    static GrooveCard card (const DrumSpec& d)
    {
        GrooveCard c; c.family = juce::jlimit (0, (int) families().size() - 1, d.family); int hits = 0, ghosts = 0, open = 0, stick = 0, ride = 0; for (int l = 0; l < kNumLanes; ++l) for (int s = 0; s < 16; ++s) if (const float v = d.v[l][s]; v > 0) { const int q = partOf (l); c.v[q][s] = std::max (c.v[q][s], (juce::uint8) (40 + 215 * v)); ++hits; ghosts += l == lnSnare && v < 0.4f; open += l == lnOpen; stick += l == lnStick && v > 0.5f; ride += l == lnRide; }
        c.tags = (hits > 27 ? 1 : 0) | (hits < 18 ? 2 : 0) | (d.p[dSwing] > 0.11f ? 4 : 0) | (d.p[dSwing] < 0.035f ? 8 : 0) | (ghosts >= 4 ? 16 : 0) | (ride > 3 ? 32 : 0) | (open > 1 ? 64 : 0) | (stick > 0 ? 128 : 0); return c;
    }
    void build()
    {
        if (built) return; built = true; static const std::vector<GrooveCard> made = [] { std::vector<GrooveCard> v; for (auto& q : grooves()) { const auto d = grooveSpec (q, 120); v.push_back (card (d)); v.back().name = d.groove; } return v; }(); cards = made; int i = 0; for (auto& m : proc.myGrooves()) { GrooveCard c; if (auto x = juce::parseXML (m.file)) c = card (DrumSpec::fromTree (juce::ValueTree::fromXml (*x))); c.name = m.name; c.mine = i++; cards.push_back (c); } sift();
    }
    void sift()
    {
        for (int i = 0; i < tags.size(); ++i) tags[i]->setToggleState ((want >> i) & 1, juce::dontSendNotification); shown.clear(); heads.clear(); pos.clear(); counts.assign (kGrooveGroups + 3, 0); for (auto& c : cards) { ++counts[0]; counts[1] += favs.contains (c.name); if (c.mine >= 0) ++counts[2]; else ++counts[(size_t) (3 + families()[(size_t) c.family].group)]; }
        // under a heading for each player, in the order of the groups
        std::vector<int> order; for (int i = 0; i < (int) cards.size(); ++i) order.push_back (i); std::stable_sort (order.begin(), order.end(), [&] (int a, int b) { const auto key = [&] (int i) { const auto& c = cards[(size_t) i]; return c.mine >= 0 ? -1 : families()[(size_t) c.family].group * 1000 + c.family; }; return key (a) < key (b); });
        float y = 0; int col = 0, was = -99; for (int i : order)
        {
            const auto& c = cards[(size_t) i]; const auto& F = families()[(size_t) c.family]; if ((c.tags & want) != want) continue; if (text.isNotEmpty() ? ! (c.name + " " + F.name + " " + F.about + " " + grooveGroups()[F.group]).toLowerCase().contains (text) : ! (group == kAll || (group == kFavs ? favs.contains (c.name) : group == kMine ? c.mine >= 0 : c.mine < 0 && F.group == group))) continue;
            const int h = c.mine >= 0 ? -1 : c.family; if (h != was) { if (col) { y += 40; col = 0; } heads.push_back ({ h < 0 ? juce::String ("Mine") : juce::String (F.name), h < 0 ? juce::String() : juce::String (F.about), y }); y += 27; was = h; } shown.push_back (i); pos.push_back ({ col, y }); if (++col >= cols) { col = 0; y += 40; }
        }
        full = y + (col ? 40.0f : 0.0f) + 8; clampScroll(); repaint();
    }
    void clampScroll() { scroll = juce::jlimit (0.0f, std::max (0.0f, full - (float) mid.getHeight()), scroll); repaint(); }
    juce::Rectangle<float> cell (size_t i) const { const float w = (float) (mid.getWidth() - 6) / (float) cols; return { (float) mid.getX() + w * (float) pos[i].first, (float) mid.getY() + pos[i].second - scroll, w - 4, 38 }; }
    void use (int i) { const auto c = cards[(size_t) i]; now = c.name; if (c.mine >= 0) { if (onMine) onMine (proc.myGrooves()[c.mine].file); } else if (onUse) onUse (grooveSpec (grooves()[(size_t) i], proc.bpm())); repaint(); }
    static void picture (juce::Graphics& g, const GrooveCard& c, juce::Rectangle<float> r, juce::Colour k, bool flat) { static const int order[4] = { 3, 2, 1, 0 }; static const juce::uint32 pc[4] = { 0xffff5a4e, 0xffffa03a, 0xff7ddc6a, 0xff46a8ff }; const float w = r.getWidth() / 16, h = r.getHeight() / 4; for (int q = 0; q < 4; ++q) for (int s = 0; s < 16; ++s) if (const int v = c.v[order[q]][s]) { g.setColour ((flat ? k : juce::Colour (pc[order[q]])).withAlpha (0.25f + 0.75f * (float) v / 255)); g.fillRoundedRectangle (r.getX() + w * (float) s, r.getY() + h * (float) q + h * 0.12f, std::max (1.6f, w - 1), std::max (1.6f, h * 0.76f), std::min (1.5f, w * 0.2f)); } }
    static void heart (juce::Graphics& g, juce::Point<float> c, bool on, juce::Colour k) { juce::Path p; p.startNewSubPath (c.x, c.y + 5); p.cubicTo (c.x - 9, c.y - 1, c.x - 5, c.y - 8, c.x, c.y - 2.5f); p.cubicTo (c.x + 5, c.y - 8, c.x + 9, c.y - 1, c.x, c.y + 5); p.closeSubPath(); g.setColour (k); if (on) g.fillPath (p); else g.strokePath (p, juce::PathStrokeType (1.3f)); }
    struct Head { juce::String name, about; float y; }; Processor& proc; juce::TextEditor search; juce::OwnedArray<Chip> tags; juce::TextButton close { "Done" }; std::vector<GrooveCard> cards; std::vector<int> shown, counts; std::vector<std::pair<int, float>> pos; std::vector<Head> heads; juce::StringArray favs; juce::String text; juce::Rectangle<int> left, right, mid; juce::Point<float> mouse { -1, -1 }; int group = kAll, want = 0, cols = 3, over = -1; float scroll = 0, full = 0, dragFrom = 0; bool built = false;
};
} // namespace pkit
