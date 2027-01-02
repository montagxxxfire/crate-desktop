// The window: Ui.h drawn with JUCE
#include "Plugin.h"
#include <BinaryData.h>
using namespace juce;
namespace
{
Colour col (up::Col c) { return Colour ((uint8) (c >> 24), (uint8) (c >> 16), (uint8) (c >> 8), (uint8) c); }
struct JuceCanvas : up::Canvas
{
    Graphics* g = nullptr; Typeface::Ptr face[2]; Rectangle<float> need; bool out (float x, float y, float w, float h) const { return ! need.intersects (Rectangle<float> (x, y, jmax (0.1f, w), jmax (0.1f, h))); }
    JuceCanvas() { face[0] = Typeface::createSystemTypefaceFor (BinaryData::OutfitRegular_ttf, BinaryData::OutfitRegular_ttfSize); face[1] = Typeface::createSystemTypefaceFor (BinaryData::OutfitBold_ttf, BinaryData::OutfitBold_ttfSize); }
    void rect (float x, float y, float w, float h, float r, up::Col c) override { if (w <= 0 || h <= 0 || out (x, y, w, h)) return; g->setColour (col (c)); if (r > 0.5f) g->fillRoundedRectangle (x, y, w, h, jmin (r, w / 2, h / 2)); else g->fillRect (x, y, w, h); }
    void frame (float x, float y, float w, float h, float r, float lw, up::Col c) override { if (out (x, y, w, h)) return; g->setColour (col (c)); g->drawRoundedRectangle (x, y, w, h, r, lw); }
    void poly (const float* v, int n, bool fill, float lw, up::Col a, up::Col b, float x0, float y0, float x1, float y1) override
    {
        float lo = v[1], hi = v[1], le = v[0], ri = v[0]; for (int i = 1; i < n; ++i) { le = jmin (le, v[2 * i]); ri = jmax (ri, v[2 * i]); lo = jmin (lo, v[2 * i + 1]); hi = jmax (hi, v[2 * i + 1]); } if (out (le - lw, lo - lw, ri - le + 2 * lw, hi - lo + 2 * lw)) return;
        Path p; p.preallocateSpace (n * 3 + 4); p.startNewSubPath (v[0], v[1]); for (int i = 1; i < n; ++i) p.lineTo (v[2 * i], v[2 * i + 1]);
        if (a == b) g->setColour (col (a)); else g->setGradientFill (ColourGradient (col (a), x0, y0, col (b), x1, y1, false));
        if (fill) { p.closeSubPath(); g->fillPath (p); } else g->strokePath (p, PathStrokeType (lw, n > 40 ? PathStrokeType::beveled : PathStrokeType::curved, n > 40 ? PathStrokeType::butt : PathStrokeType::rounded));
    }
    void arc (float x, float y, float r, float a, float b, float lw, up::Col c) override { if (out (x - r - lw, y - r - lw, 2 * (r + lw), 2 * (r + lw))) return; Path p; p.addCentredArc (x, y, r, r, 0, a, b, true); g->setColour (col (c)); g->strokePath (p, PathStrokeType (lw, PathStrokeType::curved, PathStrokeType::rounded)); }
    void dot (float x, float y, float r, up::Col c) override { if (out (x - r, y - r, 2 * r, 2 * r)) return; g->setColour (col (c)); g->fillEllipse (x - r, y - r, 2 * r, 2 * r); }
    void text (const char* s, float x, float y, float w, int al, float size, int bold, up::Col c) override
    {
        if (out (x, y - size, w + 1, size * 2)) return; g->setColour (col (c)); g->setFont (Font (FontOptions (face[bold ? 1 : 0]).withPointHeight (size)));
        g->drawText (String::fromUTF8 (s), Rectangle<float> (x, y - size, w + 1, size * 2), al < 0 ? Justification::centredLeft : al ? Justification::centredRight : Justification::centred, true);
    }
    void clip (float x, float y, float w, float h) override { g->saveState(); g->reduceClipRegion (Rectangle<float> (x, y, w, h).getSmallestIntegerContainer()); }
    void unclip() override { g->restoreState(); }
};
}
class UpdraftEditor : public AudioProcessorEditor, public DragAndDropContainer, public FileDragAndDropTarget, private Timer, private ChangeListener, private up::Host
{
public:
    explicit UpdraftEditor (UpdraftProcessor& q) : AudioProcessorEditor (q), p (q), ui (*this) { setOpaque (true); setWantsKeyboardFocus (true); take(); p.addChangeListener (this); setResizable (true, true); getConstrainer()->setFixedAspectRatio (up::Ui::W / (double) up::Ui::H); setResizeLimits (760, 487, 2320, 1488); setSize (roundToInt (up::Ui::W * p.zoom), roundToInt (up::Ui::H * p.zoom)); startTimerHz (40); }
    ~UpdraftEditor() override { p.removeChangeListener (this); }
    void paint (Graphics& g) override { const auto now = Time::getMillisecondCounterHiRes(); g.addTransform (AffineTransform::scale ((float) getWidth() / up::Ui::W)); canvas.g = &g; canvas.need = g.getClipBounds().toFloat().expanded (2); ui.draw (canvas, (float) jlimit (0.0, 0.1, (now - last) / 1000)); last = now; }
    void resized() override { p.zoom = (float) getWidth() / up::Ui::W; }
    void mouseMove (const MouseEvent& e) override { const auto q = at (e); ui.hover (q.x, q.y); setMouseCursor (ui.hit (q.x, q.y) ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor); repaint(); } void mouseExit (const MouseEvent&) override { ui.hover (-1, -1); repaint(); } void mouseDown (const MouseEvent& e) override { const auto q = at (e); ui.down (q.x, q.y, e.mods.isShiftDown() ? 1 : 0, e.getNumberOfClicks()); repaint(); } void mouseDrag (const MouseEvent& e) override { const auto q = at (e); ui.move (q.x, q.y, e.mods.isShiftDown() ? 1 : 0); repaint(); } void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) override { const auto q = at (e); ui.wheel (q.x, q.y, w.deltaY * (w.isReversed ? -1.0f : 1.0f) * 4); repaint(); } void mouseUp (const MouseEvent& e) override { const auto q = at (e); ui.up (q.x, q.y); repaint(); }
    // The computer keyboard stays with the DAW, so it can play notes and start the song. Only undo, Command+F, and typing in the search box are ours
    bool keyPressed (const KeyPress& k) override
    {
        if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z')) { ui.undo(); repaint(); return true; } if (k == KeyPress ('f', ModifierKeys::commandModifier, 0)) { ui.key (6); repaint(); return true; }
        if (! ui.wantsKeys()) return false; const auto ch = k.getTextCharacter(); const int c = k == KeyPress::escapeKey ? 27 : k == KeyPress::returnKey ? 13 : k == KeyPress::backspaceKey ? 8 : k == KeyPress::upKey ? 1 : k == KeyPress::downKey ? 2 : ch >= 32 && ch < 127 ? (int) ch : 0; if (! c) return false; ui.key (c); repaint(); return true;
    }
    StringArray favs; bool favsRead = false; File favFile() const { return UpdraftProcessor::folder().getChildFile ("favorites.txt"); }
    bool fav (int i) override { if (! favsRead) { favsRead = true; favs.addLines (favFile().loadFileAsString()); } return favs.contains (String::fromUTF8 (ui.mName (i))); }
    void setFav (int i, bool o) override { fav (i); const auto n = String::fromUTF8 (ui.mName (i)); if (o) favs.addIfNotAlreadyThere (n); else favs.removeString (n); favFile().getParentDirectory().createDirectory(); favFile().replaceWithText (favs.joinIntoString ("\n")); repaint(); }
    bool isInterestedInFileDrag (const StringArray& f) override { return f.size() > 0 && File (f[0]).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;m4a"); } void filesDropped (const StringArray& f, int x, int y) override { const float k = up::Ui::W / (float) getWidth(); int l = ui.sel; if ((float) y * k < 366) l = (float) x * k > up::Ui::W * 0.7f ? up::Rises : 0; if (p.loadSample (l, File (f[0]))) { take(); p.play (l < up::Rises ? 1 : 2); } }
    up::Ui& window() { return ui; } bool dragging = false;
private:
    void take() { const auto s = p.state(); ui.s = s; ui.current = p.current; ui.mineAt = p.mineAt; ui.solo = p.solo; ui.name (p.title.toRawUTF8()); if (auto k = p.shot()) { ui.info = k->info; seen = k->version; } }
    void changeListenerCallback (ChangeBroadcaster*) override { if (! isMouseButtonDown (true)) take(); else if (auto k = p.shot()) ui.info = k->info; repaint(); }
    void timerCallback() override { const float a = p.playhead(); const bool b = p.working(); const float t = (float) p.tempo(); if (a != ui.at || b != ui.busy || std::abs (t - ui.bpm) > 0.01f) { ui.at = a; ui.playing = a >= 0; ui.busy = b; ui.bpm = t; repaint(); } }
    Point<float> at (const MouseEvent& e) const { return e.position * (up::Ui::W / (float) getWidth()); }
    void changed() override { p.title = String::fromUTF8 (ui.title); p.current = ui.current; p.mineAt = ui.mineAt; p.solo = ui.solo; p.setState (ui.s); } void play (int i) override { Timer::callAfterDelay (70, [s = SafePointer<UpdraftEditor> (this), i] { if (s != nullptr) s->p.play (i); }); } void stop() override { p.stop(); }
    void dragOut (int i) override { if (dragging) return; dragging = true; MouseCursor::showWaitCursor(); const auto f = p.write (i); MouseCursor::hideWaitCursor(); if (f.existsAsFile()) performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); dragging = false; } void keep (int i) override { const auto f = p.write (i); if (f.existsAsFile()) f.revealToUser(); }
    void pickSample (int l) override { chooser = std::make_unique<FileChooser> ("Choose a sound", File::getSpecialLocation (File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.m4a"); chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [s = SafePointer<UpdraftEditor> (this), l] (const FileChooser& c) { if (s != nullptr && c.getResult().existsAsFile() && s->p.loadSample (l, c.getResult())) { s->take(); s->p.play (l < up::Rises ? 1 : 2); } }); } const char* sampleName (int l) override { nm = p.sampleName (l).toStdString(); return nm.c_str(); }
    int mine() override { return p.mine.size(); } const char* mineName (int i) override { mn = p.mine[i].name.toStdString(); return mn.c_str(); } void loadMine (int i) override { p.loadMine (i); ui.s = p.state(); } void forgetMine (int i) override { p.forgetMine (i); } int bank() override { readBank(); return (int) lib.size(); } const char* bankName (int i) override { return lib[(size_t) i].n.c_str(); } int bankGroup (int i) override { return lib[(size_t) i].g; } int bankGroups() override { return libGroups.size(); } const char* bankGroupName (int i) override { gn = libGroups[i].toStdString(); return gn.c_str(); } const char* bankAbout (int i) override { return lib[(size_t) i].a.c_str(); }
    void bankHear (int i) override { const File f (lib[(size_t) i].p); if (! p.audition (f)) bubble ("That file isn't there any more. Open Crate to refresh the list."); } void bankUse (int l, int i) override { p.setState (ui.s); if (p.loadSample (l, File (lib[(size_t) i].p))) { take(); p.play (l < up::Rises ? 1 : 2); } } const char* bankEmpty() override { return "Your Crate sounds show up here. Open the Crate app once with your folders added, and they stay here even when Crate is closed."; } const char* fileLabel() override { return "Open a file"; }
    void bubble (const String& t) { AlertWindow::showMessageBoxAsync (MessageBoxIconType::NoIcon, "Updraft", t, "OK", this); }
    // what Crate keeps for its plug-ins: every sound, sorted the way Crate sorts it
    struct LibSound { std::string n, a; String p; int g = 0; }; std::vector<LibSound> lib; StringArray libGroups; int64 libTime = 0; uint32 libLook = 0; std::string gn;
    void readBank()
    {
        const auto now_ = Time::getMillisecondCounter(); if (libLook != 0 && now_ - libLook < 3000) return; libLook = now_ | 1; const auto over = SystemStats::getEnvironmentVariable ("CRATE_LIBRARY", {}); const File f = over.isNotEmpty() ? File (over) : File::getSpecialLocation (File::userMusicDirectory).getChildFile ("Crate/.bridge/library.json"); const auto t = f.getLastModificationTime().toMilliseconds(); if (! f.existsAsFile() || t == libTime) return; libTime = t; const auto v = JSON::parse (f); auto* a = v.getProperty ("sounds", {}).getArray(); if (a == nullptr) return; lib.clear(); libGroups = StringArray { "FX", "Atmosphere", "Vox", "Drums", "Percussion", "Synth", "Pads", "Keys", "Strings", "Horns", "Bass", "Foley", "Other" };
        for (auto& x : *a) { LibSound q; q.p = x["p"].toString(); if (! File::isAbsolutePath (q.p)) continue; q.n = x["n"].toString().toStdString(); const auto i = x["i"].toString(); q.g = libGroups.indexOf (i); if (q.g < 0) q.g = libGroups.size() - 1; String s = x["s"].toString(); if (s.isEmpty()) s = i; if (x["key"].toString().isNotEmpty()) s << "  " << x["key"].toString() << ((int) x["m"] ? " major" : " minor"); if (x["k"].toString() == "loop" && (double) x["b"] > 0) s << "  " << roundToInt ((double) x["b"]) << " BPM"; q.a = s.toStdString(); lib.push_back (std::move (q)); if (lib.size() >= 12000) break; }
    }
    unsigned random() override { return (unsigned) Random::getSystemRandom().nextInt(); } const char* dragHint() override { return "Drag one into your song, or click it to save the file"; }
    void save() override { auto* w = new AlertWindow ("Save this sound", "It stays under Mine, in every project.", MessageBoxIconType::NoIcon, this); w->addTextEditor ("name", p.mineAt >= 0 ? p.title : "My " + p.title); w->addButton ("Save", 1, KeyPress (KeyPress::returnKey)); w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey)); w->enterModalState (true, ModalCallbackFunction::create ([w, s = SafePointer<UpdraftEditor> (this)] (int k) { if (k == 1 && s != nullptr) s->p.saveMine (w->getTextEditorContents ("name")); }), true); }
    UpdraftProcessor& p; up::Ui ui; JuceCanvas canvas; double last = 0; int seen = 0; std::string nm, mn; std::unique_ptr<FileChooser> chooser;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UpdraftEditor)
};
AudioProcessorEditor* UpdraftProcessor::createEditor() { return new UpdraftEditor (*this); }
#ifdef UPDRAFT_TESTS
up::Ui& windowOf (AudioProcessorEditor* e) { return static_cast<UpdraftEditor*> (e)->window(); }
#endif
