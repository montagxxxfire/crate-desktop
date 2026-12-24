// PocketKit - the sound map: every one-shot is a dot, and dots that sound alike sit together.
#pragma once
#include "Look.h"
#include "PluginProcessor.h"

namespace pkit
{
// what the browser shows, shared by the map and the list
struct Filter
{
    juce::uint32 types = 0;       // bit per type; 0 = all
    juce::String text;
    bool favs = false;
    bool pass (const Sound& s, const Library& l) const
    {
        if (types != 0 && (types & (1u << s.type)) == 0) return false;
        if (favs && ! l.isFav (s.path)) return false;
        if (text.isNotEmpty()) for (auto& w : juce::StringArray::fromTokens (text.toLowerCase(), " ", "")) if (w.isNotEmpty() && ! s.find.contains (w)) return false;
        return true;
    }
};

class MapView : public juce::Component
{
public:
    std::function<void (const juce::String&, bool put)> onPick;       // put: straight onto the selected pad
    bool hover = false;

    MapView (Processor& p, Filter& f) : proc (p), filter (f) { setTitle ("Sound map"); setMouseCursor (juce::MouseCursor::CrosshairCursor); }

    void refresh()
    {
        set = proc.library->sounds();
        shown.assign (set->s.size(), 0);
        count = 0;
        for (size_t i = 0; i < set->s.size(); ++i)
        {
            const auto& s = set->s[i];
            if (s.loop || std::isnan (s.x)) continue;
            shown[i] = filter.pass (s, *proc.library) ? 2 : 1;
            if (shown[i] == 2) ++count;
        }
        hot = -1;
        dirty = true; repaint();
    }
    int numShown() const { return count; }
    void setCursor (const juce::String& path) { cursor = path; repaint(); }
    // bring a sound into view if it's off to the side
    void reveal (const juce::String& path)
    {
        const int i = set->find (path);
        if (i < 0 || std::isnan (set->s[(size_t) i].x)) return;
        const auto p = toScreen (set->s[(size_t) i]);
        if (! getLocalBounds().toFloat().reduced (20).contains (p)) { cx = set->s[(size_t) i].x; cy = set->s[(size_t) i].y; clampView(); dirty = true; }
        repaint();
    }

    void resized() override { dirty = true; }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const float scale = std::max (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        if (dirty || std::abs (scale - drawnScale) > 0.01f) draw (scale);
        g.drawImage (dots, r);

        // the pads: a ring round each sound that's in the kit
        for (int v = 0; v < kPads; ++v)
        {
            const auto& pd = proc.pads[v];
            if (pd.source != srcSample) continue;
            const int i = set->find (pd.path);
            if (i < 0 || std::isnan (set->s[(size_t) i].x)) continue;
            const auto p = toScreen (set->s[(size_t) i]);
            const bool sel = v == proc.selected;
            const float rad = sel ? 12.0f : 9.0f;
            g.setColour (look::deep.withAlpha (0.85f)); g.fillEllipse (juce::Rectangle<float> (rad * 2, rad * 2).withCentre (p));
            g.setColour (padColour (v)); g.drawEllipse (juce::Rectangle<float> (rad * 2, rad * 2).withCentre (p), sel ? 2.5f : 1.6f);
            g.setFont (font (sel ? 12.5f : 10.5f, true)); g.drawText (juce::String (v + 1), juce::Rectangle<float> (24, 16).withCentre (p), juce::Justification::centred, false);
        }
        const int c = set->find (cursor);
        if (c >= 0 && ! std::isnan (set->s[(size_t) c].x))
        {
            const auto p = toScreen (set->s[(size_t) c]);
            g.setColour (look::ink); g.drawEllipse (juce::Rectangle<float> (15, 15).withCentre (p), 2.0f);
        }
        const int tip = hot >= 0 ? hot : -1;
        if (tip >= 0)
        {
            const auto& s = set->s[(size_t) tip];
            const auto p = toScreen (s);
            g.setColour (soundColour (s.type)); g.fillEllipse (juce::Rectangle<float> (11, 11).withCentre (p));
            g.setFont (font (13.0f, true));
            const float w = std::min (320.0f, juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), s.name) + 24.0f);
            auto b = juce::Rectangle<float> (w, 40).withCentre ({ p.x, p.y - 34.0f });
            b.setX (juce::jlimit (4.0f, std::max (4.0f, r.getRight() - w - 4), b.getX())); if (b.getY() < 4) b.setY (p.y + 14);
            g.setColour (look::panel2.withAlpha (0.97f)); g.fillRoundedRectangle (b, 8); g.setColour (look::line2); g.drawRoundedRectangle (b.reduced (0.5f), 8, 1);
            b.reduce (12, 5);
            g.setColour (look::ink); g.drawText (s.name, b.removeFromTop (16), juce::Justification::centredLeft, true);
            g.setColour (look::muted); g.setFont (font (11.5f)); g.drawText (juce::String (typeName (s.type)) + "  " + juce::String (juce::roundToInt (s.length * 1000)) + " ms", b, juce::Justification::centredLeft, true);
        }
        if (count == 0 && ! set->s.empty())
        {
            g.setColour (look::muted); g.setFont (font (14.0f));
            g.drawText ("No sounds match. Clear the search or the filters.", r, juce::Justification::centred, false);
        }
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        const int h = nearest (e.position, 16);
        if (h == hot) return;
        hot = h; repaint();
        if (hover && h >= 0) proc.preview (set->s[(size_t) h].path);
    }
    void mouseExit (const juce::MouseEvent&) override { hot = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        panning = e.mods.isPopupMenu() || e.mods.isMiddleButtonDown() || e.mods.isAltDown();
        panFrom = { cx, cy }; carry = false;
        if (panning) return;
        const int h = nearest (e.position, 18);
        if (h < 0) return;
        const auto& path = set->s[(size_t) h].path;
        carry = path == cursor;            // pressing the chosen sound again picks it up
        hot = h;
        if (onPick) onPick (path, false);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (panning)
        {
            cx = panFrom.x - (float) e.getDistanceFromDragStartX() / (spanX()); cy = panFrom.y - (float) e.getDistanceFromDragStartY() / (spanY());
            clampView(); dirty = true; repaint(); return;
        }
        if (carry)
        {
            if (e.getDistanceFromDragStart() > 5) if (auto* d = juce::DragAndDropContainer::findParentDragContainerFor (this)) if (! d->isDragAndDropActive()) d->startDragging ("sound:" + cursor, this, juce::ScaledImage (dragPicture (cursor)));
            return;
        }
        // sweep across the map to hear each sound on the way
        const int h = nearest (e.position, 14);
        if (h >= 0 && h != hot) { hot = h; if (onPick) onPick (set->s[(size_t) h].path, false); }
    }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int h = nearest (e.position, 18);
        if (h >= 0) { if (onPick) onPick (set->s[(size_t) h].path, true); }
        else { zoom = 1; cx = cy = 0.5f; dirty = true; repaint(); }
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { zoomAt (e.position, std::exp (w.deltaY * 1.2f)); }
    void mouseMagnify (const juce::MouseEvent& e, float f) override { zoomAt (e.position, f); }

    juce::Image dragPicture (const juce::String& path) const
    {
        const auto name = juce::File (path).getFileNameWithoutExtension();
        juce::Image im (juce::Image::ARGB, 200, 28, true);
        juce::Graphics g (im);
        g.setColour (look::panel2); g.fillRoundedRectangle (im.getBounds().toFloat().reduced (1), 8);
        g.setColour (look::accent); g.drawRoundedRectangle (im.getBounds().toFloat().reduced (1), 8, 1.5f);
        g.setColour (look::ink); g.setFont (font (13, true)); g.drawText (name, im.getBounds().reduced (10, 0), juce::Justification::centredLeft, true);
        return im;
    }

private:
    float spanX() const { return (float) getWidth() * 0.96f * zoom; }
    float spanY() const { return (float) getHeight() * 0.94f * zoom; }
    juce::Point<float> toScreen (const Sound& s) const { return { (float) getWidth() * 0.5f + (s.x - cx) * spanX(), (float) getHeight() * 0.5f + (s.y - cy) * spanY() }; }
    void clampView() { cx = juce::jlimit (0.0f, 1.0f, cx); cy = juce::jlimit (0.0f, 1.0f, cy); if (zoom <= 1.001f) cx = cy = 0.5f; }
    void zoomAt (juce::Point<float> p, float f)
    {
        const float wx = cx + (p.x - (float) getWidth() * 0.5f) / spanX(), wy = cy + (p.y - (float) getHeight() * 0.5f) / spanY();
        zoom = juce::jlimit (1.0f, 40.0f, zoom * f);
        cx = wx - (p.x - (float) getWidth() * 0.5f) / spanX(); cy = wy - (p.y - (float) getHeight() * 0.5f) / spanY();
        clampView(); dirty = true; hot = -1; repaint();
    }
    int nearest (juce::Point<float> p, float within) const
    {
        int best = -1; float bd = within * within;
        for (size_t i = 0; i < shown.size(); ++i)
        {
            if (shown[i] != 2) continue;
            const float d = toScreen (set->s[i]).getDistanceSquaredFrom (p);
            if (d < bd) { bd = d; best = (int) i; }
        }
        return best;
    }
    // all the dots go into one picture, redrawn only when the view or the filters change
    void draw (float scale)
    {
        dirty = false; drawnScale = scale;
        dots = juce::Image (juce::Image::ARGB, std::max (1, (int) ((float) getWidth() * scale)), std::max (1, (int) ((float) getHeight() * scale)), true);
        juce::Graphics g (dots);
        g.addTransform (juce::AffineTransform::scale (scale));
        const auto r = getLocalBounds().toFloat();
        const float crowd = std::sqrt (std::max (1.0f, (float) shown.size()) / 1500.0f);
        const float rad = juce::jlimit (2.0f, 6.5f, 4.2f * std::sqrt (zoom) / std::pow (crowd, 0.55f));
        for (int pass = 1; pass <= 2; ++pass)
        {
            if (pass == 2)       // a soft glow behind each region
            {
                for (size_t i = 0; i < shown.size(); ++i)
                    if (shown[i] == 2) { const auto p = toScreen (set->s[i]); if (r.expanded (20).contains (p)) { g.setColour (soundColour (set->s[i].type).withAlpha (0.05f)); g.fillEllipse (juce::Rectangle<float> (rad * 7, rad * 7).withCentre (p)); } }
            }
            for (size_t i = 0; i < shown.size(); ++i)
            {
                if (shown[i] != pass) continue;
                const auto p = toScreen (set->s[i]);
                if (! r.expanded (8).contains (p)) continue;
                const float q = pass == 1 ? std::max (1.2f, rad * 0.55f) : rad;
                g.setColour (pass == 1 ? look::line2.withAlpha (0.75f) : soundColour (set->s[i].type).withAlpha (0.92f));
                g.fillEllipse (p.x - q, p.y - q, q * 2, q * 2);
            }
        }
    }

    Processor& proc;
    Filter& filter;
    std::shared_ptr<const SoundSet> set = std::make_shared<SoundSet>();
    std::vector<char> shown;            // 0 not on the map, 1 filtered out, 2 showing
    int count = 0, hot = -1;
    juce::String cursor;
    float cx = 0.5f, cy = 0.5f, zoom = 1, drawnScale = 0;
    juce::Point<float> panFrom;
    bool panning = false, carry = false, dirty = true;
    juce::Image dots;
};
} // namespace pkit
