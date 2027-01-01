// Crate Key - the window: the key, the twelve notes as they're heard, and everything you need to correct it
#pragma once
#include "Plugin.h"
#include "Look.h"

namespace ckey
{
using juce::Graphics; using juce::Rectangle; using juce::MouseEvent; using pkit::font;
class Window : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::ChangeListener
{
public:
    static constexpr int W = 560, H = 462;
    explicit Window (Processor& q) : juce::AudioProcessorEditor (q), p (q)
    {
        setLookAndFeel (&look_); auto add = [this] (juce::Button& b, const juce::String& tip, std::function<void()> f) { addAndMakeVisible (b); b.setTooltip (tip); b.onClick = [this, f] { f(); sync(); }; };
        add (minor, "Call it minor", [this] { p.setKey ({ p.key().root, true }); }); add (major, "Call it major", [this] { p.setKey ({ p.key().root, false }); }); add (down, "Down a half step", [this] { p.setKey ({ (p.key().root + 11) % 12, p.key().minor }); }); add (up, "Up a half step", [this] { p.setKey ({ (p.key().root + 1) % 12, p.key().minor }); }); add (rel, "The same seven notes, heard from a different home note", [this] { p.setKey (relative (p.key())); });
        add (hear, "Play this key's chord. If it sounds like home over your track, it's right", [this] { p.playChord(); }); add (again, "Forget everything and start listening from now", [this] { p.hold = false; p.listenAgain(); }); add (hold, "Stop listening and keep what it has", [this] { p.hold = ! p.hold; }); add (back, "Use what it hears instead of what you set", [this] { p.backToListening(); });
        add (share, "Crate's key follows this one", [this] { p.share = ! p.share; if (p.share) p.tell (true); }); add (follow, "When you change the key in Crate, it changes here too", [this] { p.follow = ! p.follow; }); share.setButtonText ("Share with Crate"); follow.setButtonText ("Follow Crate");
        for (int i = 0; i < 3; ++i) add (other[i], "It could also be this. Click to use it", [this, i] { const auto r = p.result(); if (const int k = pick (r, i); k >= 0) p.setKey (r.best[(size_t) k].key); });
        addAndMakeVisible (mem); mem.addItemList ({ "Last 15 seconds", "Last minute or so", "The whole song" }, 1); mem.setTooltip ("How far back it listens. Shorter follows key changes"); mem.onChange = [this] { static const float M[3] = { 12, 45, 0 }; p.setMemory (M[juce::jlimit (0, 2, mem.getSelectedItemIndex())]); };
        p.changed.addChangeListener (this); setSize (W, H); sync();
    }
    ~Window() override { p.changed.removeChangeListener (this); setLookAndFeel (nullptr); }
    void resized() override
    {
        const int x = 322, w = W - x - 20; down.setBounds (x, 128, 44, 34); up.setBounds (x + 50, 128, 44, 34); minor.setBounds (x + 104, 128, 57, 34); major.setBounds (x + 165, 128, w - 165, 34); rel.setBounds (x, 170, w - 92, 30); hear.setBounds (x + w - 86, 170, 86, 30); for (int i = 0; i < 3; ++i) other[i].setBounds (x + i * ((w + 6) / 3), 238, (w - 12) / 3, 30); back.setBounds (x, 282, w, 30);
        int y = H - 92; mem.setBounds (20, y, 160, 30); hold.setBounds (186, y, 84, 30); again.setBounds (276, y, 110, 30); y += 42; share.setBounds (20, y, 148, 30); follow.setBounds (174, y, 120, 30);
    }
    void paint (Graphics& g) override
    {
        g.fillAll (look::bg); g.setColour (look::ink); g.setFont (look_.titleFont (19)); g.drawText ("Crate Key", 20, 14, 200, 26, juce::Justification::centredLeft); const auto r = p.result(); const auto k = p.key(); const bool on = p.known(), flat = flats (k); g.setFont (font (12.5f)); g.setColour (look::muted);
        g.drawText (p.fileName.isNotEmpty() ? p.fileName : p.hold ? "Held. It has stopped listening" : r.any ? "Listening" : "Play your track, or drop a file here", 130, 14, W - 150, 26, juce::Justification::centredRight, true);
        // the twelve notes
        const auto S = scaleOf (k); for (int i = 0; i < 12; ++i) { const auto q = petal (i); const float v = r.any ? r.notes[(size_t) i] : 0; const bool in = on && S[(size_t) i], root = on && i == k.root; juce::Path a; const float a0 = ang (i) - 0.235f, a1 = ang (i) + 0.235f, r0 = 74, r1 = 132; a.addPieSegment (q.cx - r1, q.cy - r1, 2 * r1, 2 * r1, a0, a1, r0 / r1); g.setColour (over == i ? look::line2 : look::panel); g.fillPath (a); juce::Path b; const float rr = r0 + (r1 - r0) * (float) v; if (v > 0.01f) { b.addPieSegment (q.cx - rr, q.cy - rr, 2 * rr, 2 * rr, a0, a1, r0 / rr); g.setColour (root ? look::accent : in ? look::violet : look::line2.brighter (0.25f)); g.fillPath (b); } if (root) { g.setColour (look::accent); g.strokePath (a, juce::PathStrokeType (2)); } g.setColour (root || in ? look::ink : look::muted); g.setFont (font (14, root)); const float x = q.cx + std::sin (ang (i)) * 148, y = q.cy - std::cos (ang (i)) * 148; g.drawText (noteOf (i, flat), Rectangle<float> (x - 18, y - 10, 36, 20), juce::Justification::centred); }
        // the answer
        const float cx = 164, cy = 204; if (on) { const auto n = nameOf (k); g.setColour (look::ink); g.setFont (look_.titleFont (50)); g.drawText (n, Rectangle<float> (cx - 66, cy - 46, 132, 54), juce::Justification::centred); g.setFont (font (16, true)); g.setColour (look::ink.withAlpha (0.85f)); g.drawText (k.minor ? "minor" : "major", Rectangle<float> (cx - 60, cy + 6, 120, 20), juce::Justification::centred); g.setFont (font (12)); g.setColour (look::muted); g.drawText (wheelOf (k), Rectangle<float> (cx - 60, cy + 27, 120, 16), juce::Justification::centred); } else { g.setColour (look::muted); g.setFont (font (14)); g.drawFittedText ("No key\nyet", Rectangle<int> ((int) cx - 50, (int) cy - 24, 100, 48), juce::Justification::centred, 2); }
        const int x = 322, w = W - x - 20; g.setFont (font (15, true)); g.setColour (look::ink); const juce::String how = p.isYours() ? "You set this" : ! on ? "Listening..." : r.sure > 0.62f ? "Sure" : r.sure > 0.36f ? "Fairly sure" : "Not sure yet"; g.drawText (how, x, 52, w, 20, juce::Justification::centredLeft); g.setFont (font (12.5f)); g.setColour (look::muted);
        juce::String why; if (p.isYours()) why = r.any && ! (p.heardKey() == k) ? "It hears " + nameOf (p.heardKey()) + (p.heardKey().minor ? " minor" : " major") + ". Yours is the one that counts." : "It stays until you change it."; else if (! on) why = "A few seconds of chords or bass is enough."; else why = "Wrong? Click a note on the circle, or use these."; g.drawFittedText (why, x, 72, w, 32, juce::Justification::topLeft, 2); if (! p.isYours() && on) { const Rectangle<float> b ((float) x, 110, (float) w, 5); g.setColour (look::panel2); g.fillRoundedRectangle (b, 2.5f); g.setColour (r.sure > 0.62f ? look::green : r.sure > 0.36f ? look::gold : look::accent); g.fillRoundedRectangle (b.withWidth (std::max (5.0f, b.getWidth() * std::min (1.0f, r.sure / 0.85f))), 2.5f); }
        g.setColour (look::muted); g.setFont (font (12.5f)); if (other[0].isVisible()) g.drawText ("It could also be", x, 216, w, 18, juce::Justification::centredLeft); if (r.any && std::abs (r.cents) > 12 && r.heard > 4) g.drawFittedText ("The music is tuned " + juce::String (juce::roundToInt (std::abs (r.cents))) + " cents " + (r.cents > 0 ? "sharp" : "flat"), x, 318, w, 18, juce::Justification::centredLeft, 1);
        g.drawFittedText (! p.share ? juce::String ("Crate isn't told about this") : p.otherOpen ? juce::String ("Another Crate Key is talking to Crate") : on ? "Crate gets " + nameOf (k) + (k.minor ? " minor" : " major") : juce::String(), 306, H - 50, W - 326, 30, juce::Justification::centredRight, 1);
    }
    void mouseMove (const MouseEvent& e) override { const int o = at (e.position); if (o != over) { over = o; repaint(); } setMouseCursor (o >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); } void mouseExit (const MouseEvent&) override { over = -1; repaint(); }
    void mouseDown (const MouseEvent& e) override { const int o = at (e.position); if (o < 0) return; p.setKey ({ o, p.key().minor }); p.playChord(); sync(); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() > 0 && juce::File (f[0]).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;m4a"); } void filesDropped (const juce::StringArray& f, int, int) override { p.hearFile (juce::File (f[0])); sync(); }
private:
    struct C { float cx, cy; }; static C petal (int) { return { 164, 204 }; } static float ang (int i) { return (float) i * juce::MathConstants<float>::twoPi / 12; }
    static int at (juce::Point<float> q) { const float x = q.x - 164, y = q.y - 204, d = std::sqrt (x * x + y * y); if (d < 72 || d > 164) return -1; float a = std::atan2 (x, -y); if (a < 0) a += juce::MathConstants<float>::twoPi; return (int) (a / juce::MathConstants<float>::twoPi * 12 + 0.5f) % 12; }
    int pick (const Result& r, int i) const { int n = 0; for (int k = 0; k < 4; ++k) if (! (r.best[(size_t) k].key == p.key())) { if (n == i) return k; ++n; } return -1; }
    void changeListenerCallback (juce::ChangeBroadcaster*) override { sync(); }
    void sync()
    {
        const auto k = p.key(); const auto r = p.result(); minor.setToggleState (p.known() && k.minor, juce::dontSendNotification); major.setToggleState (p.known() && ! k.minor, juce::dontSendNotification); hold.setToggleState (p.hold, juce::dontSendNotification); hold.setButtonText (p.hold ? "Held" : "Hold"); share.setToggleState (p.share, juce::dontSendNotification); follow.setToggleState (p.follow, juce::dontSendNotification); back.setVisible (p.isYours()); const auto q = relative (k); rel.setButtonText ("Relative: " + nameOf (q) + (q.minor ? " minor" : " major"));
        for (int i = 0; i < 3; ++i) { const int b = pick (r, i); other[i].setVisible (r.any && b >= 0); if (b >= 0) { const auto z = r.best[(size_t) b].key; other[i].setButtonText (nameOf (z) + (z.minor ? " min" : " maj")); } } mem.setSelectedItemIndex (p.memory <= 0 ? 2 : p.memory < 20 ? 0 : 1, juce::dontSendNotification); repaint();
    }
    pkit::KitLook look_; Processor& p; juce::TextButton minor { "Minor" }, major { "Major" }, down { "-" }, up { "+" }, rel, hear { "Hear it" }, again { "Listen again" }, hold { "Hold" }, back { "Go back to listening" }, share, follow, other[3]; juce::ComboBox mem; int over = -1; juce::TooltipWindow tips { this, 600 };
};
} // namespace ckey
