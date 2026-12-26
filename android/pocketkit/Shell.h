// PocketKit's window on a touch screen. The window is the plug-in's own, scaled to the
// screen's width; this adds the strip of buttons at the left, and turns fingers into the
// clicks, right-clicks and modifier keys the plug-in expects.
#pragma once
#include "PluginEditor.h"

namespace crate
{
constexpr int kStrip = 60;
#if JUCE_ANDROID
constexpr auto kInput = juce::MouseInputSource::InputSourceType::touch;
#else
constexpr auto kInput = juce::MouseInputSource::InputSourceType::mouse;      // ShellTest: JUCE takes no touches on Linux
#endif

// ---------- choosing a file or folder ----------
class Browser : public juce::Component, private juce::ListBoxModel
{
public:
    explicit Browser (juce::Array<juce::File> places) : roots (std::move (places))
    {
        list.setModel (this); list.setRowHeight (44); addAndMakeVisible (list);
        for (auto* c : std::initializer_list<juce::Component*> { &up, &cancel, &ok, &name }) addAndMakeVisible (c);
        for (auto& r : roots) { auto* b = chips.add (new juce::TextButton (r.getParentDirectory().getFullPathName() == "/storage" ? "SD card" : r.getFileName() == "0" ? "Phone" : r.getFileName())); addAndMakeVisible (b); b->onClick = [this, r] { go (r); }; }
        up.onClick = [this] { const auto p = dir.getParentDirectory(); if (canRead (p)) go (p); };
        cancel.onClick = [this] { finish ({}); };
        ok.onClick = [this]
        {
            if (! saving()) { finish (dir); return; }
            auto n = juce::File::createLegalFileName (name.getText().trim()); if (n.isEmpty()) return;
            const auto ext = q.patterns.fromFirstOccurrenceOf ("*", false, false); if (ext.startsWithChar ('.') && ! n.endsWithIgnoreCase (ext)) n << ext;
            const auto f = dir.getChildFile (n);
            if (f.exists() && ! sure) { sure = true; ok.setButtonText ("Replace it?"); return; }
            finish (f);
        };
        name.setFont (pkit::font (16)); name.setJustification (juce::Justification::centredLeft); name.onTextChange = [this] { sure = false; ok.setButtonText ("Save"); };
    }
    void open (Browse b)
    {
        q = std::move (b); sure = false;
        const bool folders = (q.flags & juce::FileBrowserComponent::canSelectDirectories) != 0;
        name.setVisible (saving()); ok.setVisible (saving() || folders); ok.setButtonText (saving() ? "Save" : "Use this folder");
        if (saving()) name.setText (q.start.getFileNameWithoutExtension(), false);
        auto d = q.start.isDirectory() ? q.start : q.start.getParentDirectory();
        while (! canRead (d) && d != d.getParentDirectory()) d = d.getParentDirectory();
        go (canRead (d) || roots.isEmpty() ? d : roots[0]); setVisible (true); toFront (false); resized();
    }
    void finish (juce::File f) { name.giveAwayKeyboardFocus(); setVisible (false); auto done = std::move (q.done); q = {}; if (done) done (f); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (look::bg); g.setColour (look::ink); g.setFont (pkit::font (16, true)); g.drawText (q.title, 14, 6, getWidth() / 2, 32, juce::Justification::centredLeft, true);
        g.setColour (look::muted); g.setFont (pkit::font (12)); g.drawText (dir.getFullPathName(), getWidth() / 2, 6, getWidth() / 2 - 14, 32, juce::Justification::centredRight, true);
        if (items.isEmpty()) { g.setFont (pkit::font (14)); g.drawText (saving() ? "Nothing here yet" : "No folders or sounds here", list.getBounds(), juce::Justification::centred, false); }
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (12, 0); r.removeFromTop (40);
        auto t = r.removeFromTop (38); up.setBounds (t.removeFromLeft (56)); t.removeFromLeft (6); for (auto* c : chips) { c->setBounds (t.removeFromLeft (100)); t.removeFromLeft (6); }
        r.removeFromTop (6); auto b = saving() ? r.removeFromTop (46) : r.removeFromBottom (52).withTrimmedBottom (8);      // a name goes at the top, clear of the keyboard
        cancel.setBounds (b.removeFromRight (90)); b.removeFromRight (8); if (ok.isVisible()) { ok.setBounds (b.removeFromRight (150)); b.removeFromRight (8); }
        if (name.isVisible()) name.setBounds (b); r.removeFromBottom (6); list.setBounds (r);
    }
    juce::File here() const { return dir; }
private:
    bool saving() const { return (q.flags & juce::FileBrowserComponent::saveMode) != 0; }
    static bool canRead (const juce::File& f) { return f.isDirectory() && f.getNumberOfChildFiles (juce::File::findFilesAndDirectories) > 0; }
    void go (const juce::File& d)
    {
        dir = d; items = d.findChildFiles (juce::File::findDirectories | juce::File::ignoreHiddenFiles, false); items.sort(); firstFile = items.size();
        if (! saving() && (q.flags & juce::FileBrowserComponent::canSelectFiles) != 0) { auto f = d.findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, false, q.patterns); f.sort(); items.addArray (f); }
        list.updateContent(); list.scrollToEnsureRowIsOnscreen (0); list.repaint(); repaint();
    }
    int getNumRows() override { return items.size(); }
    void paintListBoxItem (int i, juce::Graphics& g, int w, int h, bool) override
    {
        if (i >= items.size()) return; const bool folder = i < firstFile;
        g.setColour (look::line2.withAlpha (0.4f)); g.fillRect (0, h - 1, w, 1);
        g.setColour (folder ? look::accent : look::muted); g.setFont (pkit::font (15)); g.drawText (folder ? juce::String::fromUTF8 ("\xe2\x96\xb8") : juce::String::fromUTF8 ("\xe2\x80\xa2"), 8, 0, 20, h, juce::Justification::centred, false);
        g.setColour (look::ink); g.drawText (items[i].getFileName(), 34, 0, w - 40, h, juce::Justification::centredLeft, true);
    }
    void listBoxItemClicked (int i, const juce::MouseEvent&) override { if (i < 0 || i >= items.size()) return; const auto f = items[i]; if (i < firstFile) go (f); else finish (f); }

    juce::Array<juce::File> roots, items; int firstFile = 0; Browse q; juce::File dir; bool sure = false;
    juce::ListBox list; juce::TextButton up { "Up" }, cancel { "Cancel" }, ok { "Save" }; juce::TextEditor name; juce::OwnedArray<juce::TextButton> chips;
};

// ---------- the strip ----------
class StripButton : public juce::Button
{
public:
    StripButton (const juce::String& big, const juce::String& little) : juce::Button (big), small (little) { setButtonText (big); }
    juce::String small; bool lit = false;
    void paintButton (juce::Graphics& g, bool, bool down) override
    {
        const auto r = getLocalBounds().toFloat().reduced (3, 2);
        g.setColour (lit ? look::accent : down ? look::line2 : look::panel2); g.fillRoundedRectangle (r, 8);
        g.setColour (lit ? look::bg : look::ink.withAlpha (isEnabled() ? 1.0f : 0.4f)); g.setFont (pkit::font (13, true));
        g.drawText (getButtonText(), r.withTrimmedBottom (small.isEmpty() ? 0 : r.getHeight() * 0.36f), juce::Justification::centred, false);
        if (small.isNotEmpty()) { g.setFont (pkit::font (10)); g.setColour (lit ? look::bg : look::muted); g.drawText (small, r.withTrimmedTop (r.getHeight() * 0.52f).withTrimmedBottom (3), juce::Justification::centred, false); }
    }
};

class Shell : public juce::Component, private juce::Timer
{
public:
    enum Phase { Down, Move, Up, Cancel };
    Shell (pkit::Processor& p, juce::Array<juce::File> places, std::function<void()> leave)
        : proc (p), editor (dynamic_cast<pkit::Editor*> (p.createEditorIfNeeded())), files (std::move (places))
    {
        setOpaque (true); addAndMakeVisible (*editor); editor->setResizable (false, false);
        strip.setOpaque (false); addAndMakeVisible (stripBack); addChildComponent (files);
        for (auto* b : { &crateB, &playB, &undoB, &viewB, &shiftB, &altB, &rightB }) stripBack.addAndMakeVisible (b);
        crateB.onClick = std::move (leave);
        playB.onClick = [this] { proc.playButton = ! proc.playButton; tick(); };
        undoB.onClick = [this] { proc.undo(); };
        viewB.onClick = [this] { zoom = 1; ox = 0; oy = atTop() ? maxY() : 0; place(); };
        for (auto* b : { &shiftB, &altB, &rightB }) b->onClick = [this, b] { const bool on = ! b->lit; for (auto* o : { &shiftB, &altB, &rightB }) { o->lit = o == b && on; o->repaint(); } };
        for (auto* c : editor->getChildren()) if (auto* b = dynamic_cast<juce::TextButton*> (c)) if (isShare (b)) b->setButtonText (b->getButtonText() == "Drag to Logic" ? "Share Logic kit" : b->getButtonText().replace ("Drag ", "Share "));
        browse = [this] (Browse q) { files.open (std::move (q)); };
        startTimerHz (20);
    }
    ~Shell() override { stopTimer(); browse = nullptr; removeChildComponent (editor.get()); editor = nullptr; }

    // Android's back button: false means there is nothing left to close
    bool back()
    {
        if (juce::PopupMenu::dismissAllActiveMenus()) return true;
        if (files.isVisible()) { files.finish ({}); return true; }
        for (auto* c : editor->getChildren()) if (auto* g = dynamic_cast<GrowPanel*> (c)) if (g->isVisible()) { if (g->onClose) g->onClose(); else g->setVisible (false); return true; }
        if (zoom > 1.01f) { zoom = 1; place(); return true; }
        return false;
    }

    void paint (juce::Graphics& g) override { g.fillAll (look::bg); }
    void resized() override
    {
        const float aw = (float) std::max (1, getWidth() - kStrip), ah = (float) std::max (1, getHeight());
        fit = std::min (1.15f, aw / 1160.0f);
        editor->setSize (juce::jlimit (1160, 2600, juce::roundToInt (aw / fit)), juce::jlimit (760, 1800, juce::roundToInt (ah / fit)));
        stripBack.setBounds (0, 0, kStrip, getHeight()); files.setBounds (getLocalBounds());
        const bool whole = maxY() < 24; viewB.setVisible (! whole);
        auto r = stripBack.getLocalBounds().reduced (0, 2); std::vector<juce::Component*> b; for (auto* c : { &crateB, &playB, &undoB, &viewB, &shiftB, &altB, &rightB }) if (c->isVisible()) b.push_back (c);
        const int h = std::min (68, r.getHeight() / (int) b.size()); for (auto* c : b) c->setBounds (r.removeFromTop (h));
        place();
    }

    // Every finger comes through here, in this component's own coordinates.
    void touch (int id, Phase ph, juce::Point<float> p, juce::int64 time)
    {
        if (id < 0 || id >= kFingers) return;
        auto& f = finger[id];
        if (ph == Down)
        {
            f = { true, false, p, p };
            const int n = numDown();
            if (n == 1) mode = isPads (p) ? Pads : One;
            if (mode == Pads) { press (id, p, time); return; }
            if (n == 1)
            {
                // wait a moment for a second finger, so a pinch doesn't also draw a step
                if (p.x < kStrip || files.isVisible()) press (id, p, time); else { waiting = id; waitUntil = juce::Time::getMillisecondCounter() + 55; startTimer (15); }
            }
            else if (n == 2 && mode == One) { if (waiting >= 0) waiting = -1; else for (int i = 0; i < kFingers; ++i) if (finger[i].sent) release (i, finger[i].at, time); if (! files.isVisible()) beginTwo(); else mode = Idle; }
            return;
        }
        if (! f.down) return;
        if (ph == Move)
        {
            f.at = p;
            if (mode == Two) { moveTwo (time); return; }
            if (waiting == id) { if (p.getDistanceFrom (f.from) > 7) flush (time); else return; }
            if (f.sent) send (id, p, buttons(), time);
            return;
        }
        f.down = false; f.at = p;
        if (waiting == id) flush (time);
        if (f.sent) release (id, p, time);
        if (mode == Two) endTwo (time);
        if (numDown() == 0) mode = Idle;
    }

    float scale() const { return fit * zoom; }
    bool atTop() const { return oy < maxY() * 0.5f; }
    juce::Point<float> toShell (juce::Component& c, juce::Point<float> p) { return getLocalPoint (&c, p); }
    pkit::Editor& window() { return *editor; }
    Browser& browser() { return files; }
    StripButton crateB { juce::String::fromUTF8 ("\xe2\x80\xb9 Crate"), "" }, playB { "Play", "" }, undoB { "Undo", "" }, viewB { "Beat", "go to" }, shiftB { "Shift", "soft hits" }, altB { "Alt", "rolls" }, rightB { "Right", "level, menu" };

private:
    static constexpr int kFingers = 10;
    enum Mode { Idle, One, Two, Pads };
    struct Finger { bool down = false, sent = false; juce::Point<float> from, at; };

    static bool isShare (juce::Component* c) { return dynamic_cast<pkit::DragButton*> (c) != nullptr || dynamic_cast<pkit::DragFilesButton*> (c) != nullptr; }
    template <class T> T* under (juce::Point<float> p) { for (auto* c = getComponentAt (p); c != nullptr; c = c->getParentComponent()) if (auto* t = dynamic_cast<T*> (c)) return t; return nullptr; }
    bool isPads (juce::Point<float> p) { return p.x >= kStrip && proc.face == pk::Tap && ! files.isVisible() && under<pkit::FacesView>(p) != nullptr; }
    int numDown() const { int n = 0; for (auto& f : finger) n += f.down; return n; }
    juce::ModifierKeys buttons() const
    {
        if (toolless) return juce::ModifierKeys::leftButtonModifier;
        return juce::ModifierKeys ((rightB.lit ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier) | (shiftB.lit ? juce::ModifierKeys::shiftModifier : 0) | (altB.lit ? juce::ModifierKeys::altModifier : 0));
    }
    void send (int id, juce::Point<float> p, juce::ModifierKeys m, juce::int64 time)
    {
        juce::ModifierKeys::currentModifiers = m;
        if (auto* peer = getPeer()) peer->handleMouseEvent (kInput, p, m, juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation, time, {}, id);
    }
    void press (int id, juce::Point<float> p, juce::int64 time)
    {
        auto& f = finger[id]; f.sent = true;
        // the strip, buttons, menus and sliders always get a plain tap; only the drawing areas see Shift, Alt and Right
        toolless = p.x < kStrip || files.isVisible() || under<juce::Button> (p) != nullptr || under<juce::ComboBox> (p) != nullptr || under<juce::TextEditor> (p) != nullptr;
        send (id, p, buttons().withoutMouseButtons(), time); send (id, p, buttons(), time);
    }
    void release (int id, juce::Point<float> p, juce::int64 time)
    {
        auto& f = finger[id]; f.sent = false;
        // a tap on a Share button does what dragging it out does on a computer
        if (p.getDistanceFrom (f.from) < 8) if (auto* b = under<juce::TextButton> (p)) if (isShare (b)) send (id, p.translated (14, 0), buttons(), time);
        const auto none = juce::ModifierKeys(); const juce::Component::SafePointer<Shell> self (this);
        send (id, p, buttons().withoutMouseButtons(), time);
        if (self != nullptr) send (id, juce::MouseInputSource::offscreenMousePos, none, time);
    }
    void flush (juce::int64 time) { const int id = std::exchange (waiting, -1); if (id >= 0) { press (id, finger[id].from, time); if (finger[id].at != finger[id].from) send (id, finger[id].at, buttons(), time); } }

    // two fingers: over the sound map they zoom and move the map, elsewhere the window
    void pair (juce::Point<float>& a, juce::Point<float>& b) const { bool one = false; for (auto& f : finger) if (f.down) { if (! one) { a = f.at; one = true; } else { b = f.at; return; } } }
    void beginTwo()
    {
        mode = Two; juce::Point<float> a, b; pair (a, b); mid0 = midLast = (a + b) * 0.5f; dist0 = distLast = std::max (20.0f, a.getDistanceFrom (b));
        zoom0 = zoom; anchor = { (mid0.x - kStrip) / scale() + ox, mid0.y / scale() + oy };
        onMap = under<pkit::MapView> (mid0) != nullptr; rings = proc.face == pk::Rings && under<pkit::FacesView> (mid0) != nullptr; what = 0;
    }
    void moveTwo (juce::int64 time)
    {
        juce::Point<float> a, b; if (numDown() < 2) return; pair (a, b);
        const auto mid = (a + b) * 0.5f; const float d = std::max (20.0f, a.getDistanceFrom (b));
        if (what == 0) { if (std::abs (d / dist0 - 1) > 0.12f) what = 1; else if (mid.getDistanceFrom (mid0) > 10) what = 2; else return; }
        auto* peer = getPeer();
        if (onMap && peer != nullptr)
        {
            if (what == 1) peer->handleMagnifyGesture (kInput, mid, time, d / distLast, 0);
            else { const juce::ModifierKeys r (juce::ModifierKeys::rightButtonModifier); if (! panning) { panning = true; send (0, mid0, {}, time); send (0, mid0, r, time); } send (0, mid, r, time); }
        }
        else if (rings && what == 2 && peer != nullptr)       // on Rings, up and down adds and removes hits, as the wheel does
        {
            if (std::abs (mid.y - midLast.y) < 22) return;
            juce::MouseWheelDetails w; w.deltaX = 0; w.deltaY = mid.y < midLast.y ? 0.2f : -0.2f; w.isReversed = w.isSmooth = w.isInertial = false; peer->handleMouseWheel (kInput, mid0, time, w, 0);
        }
        else
        {
            if (what == 1) zoom = juce::jlimit (1.0f, 2.6f, zoom0 * d / dist0);
            ox = anchor.x - (mid.x - kStrip) / scale(); oy = anchor.y - mid.y / scale(); place();
        }
        midLast = mid; distLast = d;
    }
    void endTwo (juce::int64 time) { if (panning) { panning = false; send (0, midLast, {}, time); send (0, juce::MouseInputSource::offscreenMousePos, {}, time); } onMap = rings = false; what = 0; }

    float maxX() const { return std::max (0.0f, (float) editor->getWidth() - (float) (getWidth() - kStrip) / scale()); }
    float maxY() const { return std::max (0.0f, (float) editor->getHeight() - (float) getHeight() / scale()); }
    void place()
    {
        ox = juce::jlimit (0.0f, maxX(), ox); oy = juce::jlimit (0.0f, maxY(), oy);
        editor->setTransform (juce::AffineTransform::scale (scale()).translated ((float) kStrip - ox * scale(), -oy * scale()));
        viewB.setButtonText (atTop() ? "Beat" : "Top"); viewB.repaint();
    }
    void tick() { const bool on = proc.playButton; if (playB.lit != on) { playB.lit = on; playB.setButtonText (on ? "Stop" : "Play"); playB.repaint(); } if (undoB.isEnabled() != proc.canUndo()) undoB.setEnabled (proc.canUndo()); }
    void timerCallback() override
    {
        if (waiting >= 0) { if ((int) (juce::Time::getMillisecondCounter() - waitUntil) >= 0) flush (juce::Time::currentTimeMillis()); return; }
        if (getTimerInterval() != 50) startTimer (50);
        tick();
    }

    struct Back : juce::Component { void paint (juce::Graphics& g) override { g.fillAll (look::deep); } } stripBack; juce::Component strip;
    pkit::Processor& proc; std::unique_ptr<pkit::Editor> editor; Browser files;
    Finger finger[kFingers]; Mode mode = Idle; int waiting = -1; juce::uint32 waitUntil = 0; bool toolless = false;
    float fit = 1, zoom = 1, ox = 0, oy = 0;      // ox, oy: the window's corner on the screen, in the window's own units
    juce::Point<float> mid0, midLast, anchor; float dist0 = 1, distLast = 1, zoom0 = 1; bool onMap = false, rings = false, panning = false; int what = 0;
};
} // namespace crate
