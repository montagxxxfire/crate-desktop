// PocketKit - the list beside the map: sounds like the chosen one, everything that matches, or favourites.
#pragma once
#include "MapView.h"

namespace pkit
{
class SoundList : public juce::Component, private juce::ListBoxModel
{
public:
    std::function<void (const juce::String&, bool put)> onPick;
    SoundList (Processor& p, Filter& f) : proc (p), filter (f)
    {
        const char* n[3] = { "Similar", "All", "Favourites" };
        for (int i = 0; i < 3; ++i) { auto* c = tabs.add (new Chip (n[i])); c->onClick = [this, i] { mode = i; refresh(); }; addAndMakeVisible (c); }
        list.setModel (this); list.setRowHeight (34); list.setTitle ("Sounds");
        addAndMakeVisible (list);
    }
    void setCursor (const juce::String& p, bool fromList = false) { cursor = p; if (mode == 0 && ! fromList) refresh(); else list.repaint(); }
    void refresh()
    {
        set = proc.library->sounds(); rows.clear();
        for (int i = 0; i < 3; ++i) tabs[i]->setToggleState (i == mode, juce::dontSendNotification);
        if (mode == 0)
        {
            const int c = set->find (cursor);
            if (c >= 0) { rows.push_back (c); for (int i : Library::similar (*set, c, 60, false)) rows.push_back (i); }
        }
        else for (int i = 0; i < (int) set->s.size(); ++i)
        {
            const auto& s = set->s[(size_t) i];
            if (mode == 2 ? proc.library->isFav (s.path) : (! s.loop && filter.pass (s, *proc.library))) rows.push_back (i);
        }
        if (mode != 0) std::sort (rows.begin(), rows.end(), [this] (int a, int b) { const auto &x = set->s[(size_t) a], &y = set->s[(size_t) b]; return x.type != y.type ? x.type < y.type : x.name.compareNatural (y.name) < 0; });
        list.updateContent(); if (mode == 0) list.scrollToEnsureRowIsOnscreen (0); list.repaint(); repaint();
    }
    void showAll() { if (mode == 0) { mode = 1; refresh(); } }
    void resized() override
    {
        auto r = getLocalBounds(); auto t = r.removeFromTop (28);
        for (auto* c : tabs) { c->setBounds (t.removeFromLeft (c->idealWidth() + 8)); t.removeFromLeft (5); }
        r.removeFromTop (6); list.setBounds (r);
    }
    void paint (juce::Graphics& g) override
    {
        if (! rows.empty()) return;
        g.setColour (look::muted); g.setFont (font (13));
        g.drawFittedText (mode == 0 ? "Click a sound on the map to see the ones most like it." : mode == 2 ? "Star a sound to keep it here." : "No sounds match.", list.getBounds().reduced (12), juce::Justification::centred, 3);
    }
private:
    int getNumRows() override { return (int) rows.size(); }
    juce::String getNameForRow (int r) override { return r >= 0 && r < (int) rows.size() ? set->s[(size_t) rows[(size_t) r]].name : juce::String(); }
    void paintListBoxItem (int r, juce::Graphics& g, int w, int h, bool) override
    {
        if (r < 0 || r >= (int) rows.size()) return;
        const auto& s = set->s[(size_t) rows[(size_t) r]];
        auto b = juce::Rectangle<float> (0, 1, (float) w - 6, (float) h - 2);
        if (s.path == cursor) { g.setColour (look::panel2.brighter (0.1f)); g.fillRoundedRectangle (b, 7); }
        const auto c = soundColour (s.type);
        auto st = b.removeFromRight (28);
        const bool fav = proc.library->isFav (s.path);
        const auto sp = starPath (juce::Rectangle<float> (15, 15).withCentre (st.getCentre()));
        g.setColour (fav ? look::gold : look::line2.brighter (0.2f)); if (fav) g.fillPath (sp); else g.strokePath (sp, juce::PathStrokeType (1.2f));
        g.setColour (c); drawPeaks (g, b.removeFromLeft (52).reduced (6, 6), s.peaks, kPeaks);
        b.removeFromLeft (4);
        g.setColour (look::ink); g.setFont (font (12.5f, s.path == cursor)); g.drawText (s.name, b.removeFromTop (b.getHeight() * 0.56f), juce::Justification::bottomLeft, true);
        g.setColour (look::muted); g.setFont (font (11)); g.drawText (juce::String (typeName (s.type)) + "  " + juce::File (s.path).getParentDirectory().getFileName(), b, juce::Justification::topLeft, true);
    }
    void listBoxItemClicked (int r, const juce::MouseEvent& e) override
    {
        if (r < 0 || r >= (int) rows.size()) return;
        const auto path = set->s[(size_t) rows[(size_t) r]].path;
        if (e.x > list.getVisibleRowWidth() - 34) { proc.library->toggleFav (path); return; }
        cursor = path; if (onPick) onPick (path, false); list.repaint();
    }
    void listBoxItemDoubleClicked (int r, const juce::MouseEvent& e) override { if (r >= 0 && r < (int) rows.size() && e.x <= list.getVisibleRowWidth() - 34 && onPick) onPick (set->s[(size_t) rows[(size_t) r]].path, true); }
    void selectedRowsChanged (int r) override
    {
        // arrow keys walk the list and play each sound
        if (r < 0 || r >= (int) rows.size() || juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) return;
        const auto path = set->s[(size_t) rows[(size_t) r]].path;
        if (path != cursor) { cursor = path; if (onPick) onPick (path, false); list.repaint(); }
    }
    void returnKeyPressed (int r) override { if (r >= 0 && r < (int) rows.size() && onPick) onPick (set->s[(size_t) rows[(size_t) r]].path, true); }
    juce::var getDragSourceDescription (const juce::SparseSet<int>& r) override { return r.isEmpty() || r[0] >= (int) rows.size() ? juce::var() : juce::var ("sound:" + set->s[(size_t) rows[(size_t) r[0]]].path); }

    Processor& proc; Filter& filter;
    std::shared_ptr<const SoundSet> set = std::make_shared<SoundSet>();
    std::vector<int> rows;
    int mode = 0;
    juce::String cursor;
    juce::OwnedArray<Chip> tabs;
    juce::ListBox list;
};
} // namespace pkit
