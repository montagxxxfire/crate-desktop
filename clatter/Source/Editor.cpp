// The window: Ui.h drawn with JUCE
#include "Plugin.h"
#include <BinaryData.h>
using namespace juce;
namespace
{
Colour col (cl::Col c) { return Colour ((uint8) (c >> 24), (uint8) (c >> 16), (uint8) (c >> 8), (uint8) c); }
struct JuceCanvas : cl::Canvas
{
    Graphics* g = nullptr; Typeface::Ptr face[2]; Rectangle<float> need; bool out (float x, float y, float w, float h) const { return ! need.intersects (Rectangle<float> (x, y, jmax (0.1f, w), jmax (0.1f, h))); }
    JuceCanvas() { face[0] = Typeface::createSystemTypefaceFor (BinaryData::OutfitRegular_ttf, BinaryData::OutfitRegular_ttfSize); face[1] = Typeface::createSystemTypefaceFor (BinaryData::OutfitBold_ttf, BinaryData::OutfitBold_ttfSize); }
    void rect (float x, float y, float w, float h, float r, cl::Col c) override { if (w <= 0 || h <= 0 || out (x, y, w, h)) return; g->setColour (col (c)); if (r > 0.5f) g->fillRoundedRectangle (x, y, w, h, jmin (r, w / 2, h / 2)); else g->fillRect (x, y, w, h); }
    void frame (float x, float y, float w, float h, float r, float lw, cl::Col c) override { if (out (x, y, w, h)) return; g->setColour (col (c)); g->drawRoundedRectangle (x, y, w, h, r, lw); }
    void poly (const float* v, int n, bool fill, float lw, cl::Col a, cl::Col b, float x0, float y0, float x1, float y1) override
    {
        float lo = v[1], hi = v[1], le = v[0], ri = v[0]; for (int i = 1; i < n; ++i) { le = jmin (le, v[2 * i]); ri = jmax (ri, v[2 * i]); lo = jmin (lo, v[2 * i + 1]); hi = jmax (hi, v[2 * i + 1]); } if (out (le - lw, lo - lw, ri - le + 2 * lw, hi - lo + 2 * lw)) return;
        Path p; p.preallocateSpace (n * 3 + 4); p.startNewSubPath (v[0], v[1]); for (int i = 1; i < n; ++i) p.lineTo (v[2 * i], v[2 * i + 1]);
        if (a == b) g->setColour (col (a)); else g->setGradientFill (ColourGradient (col (a), x0, y0, col (b), x1, y1, false));
        if (fill) { p.closeSubPath(); g->fillPath (p); } else g->strokePath (p, PathStrokeType (lw, n > 40 ? PathStrokeType::beveled : PathStrokeType::curved, n > 40 ? PathStrokeType::butt : PathStrokeType::rounded));
    }
    void arc (float x, float y, float r, float a, float b, float lw, cl::Col c) override { if (out (x - r - lw, y - r - lw, 2 * (r + lw), 2 * (r + lw))) return; Path p; p.addCentredArc (x, y, r, r, 0, a, b, true); g->setColour (col (c)); g->strokePath (p, PathStrokeType (lw, PathStrokeType::curved, PathStrokeType::rounded)); }
    void dot (float x, float y, float r, cl::Col c) override { if (out (x - r, y - r, 2 * r, 2 * r)) return; g->setColour (col (c)); g->fillEllipse (x - r, y - r, 2 * r, 2 * r); }
    void text (const char* s, float x, float y, float w, int al, float size, int bold, cl::Col c) override
    {
        if (out (x, y - size, w + 1, size * 2)) return; g->setColour (col (c)); g->setFont (Font (FontOptions (face[bold ? 1 : 0]).withPointHeight (size)));
        g->drawText (String::fromUTF8 (s), Rectangle<float> (x, y - size, w + 1, size * 2), al < 0 ? Justification::centredLeft : al ? Justification::centredRight : Justification::centred, true);
    }
    void clip (float x, float y, float w, float h) override { g->saveState(); g->reduceClipRegion (Rectangle<float> (x, y, w, h).getSmallestIntegerContainer()); }
    void unclip() override { g->restoreState(); }
};
}
class ClatterEditor : public AudioProcessorEditor, public DragAndDropContainer, public FileDragAndDropTarget, private ChangeListener, private cl::Host
{
public:
    explicit ClatterEditor (ClatterProcessor& q) : AudioProcessorEditor (q), p (q), ui (*this) { setOpaque (true); setWantsKeyboardFocus (true); take(); ui.pad = p.pad; p.addChangeListener (this); setResizable (true, true); getConstrainer()->setFixedAspectRatio (cl::Ui::W / (double) cl::Ui::H); setResizeLimits (868, 599, 2480, 1712); setSize (roundToInt (cl::Ui::W * p.zoom), roundToInt (cl::Ui::H * p.zoom)); }
    ~ClatterEditor() override { p.removeChangeListener (this); }
    void paint (Graphics& g) override { const auto now = Time::getMillisecondCounterHiRes(); g.addTransform (AffineTransform::scale ((float) getWidth() / cl::Ui::W)); canvas.g = &g; canvas.need = g.getClipBounds().toFloat().expanded (2); ui.draw (canvas, (float) jlimit (0.0, 0.1, (now - last) / 1000)); last = now; }
    void resized() override { p.zoom = (float) getWidth() / cl::Ui::W; }
    static int mods (const MouseEvent& e) { return (e.mods.isShiftDown() ? 1 : 0) | (e.mods.isAltDown() || e.mods.isPopupMenu() ? 2 : 0); }
    void mouseMove (const MouseEvent& e) override { const auto q = at (e); ui.hover (q.x, q.y); setMouseCursor (ui.hit (q.x, q.y) ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor); repaint(); } void mouseExit (const MouseEvent&) override { ui.hover (-1, -1); repaint(); } void mouseDown (const MouseEvent& e) override { const auto q = at (e); ui.down (q.x, q.y, mods (e), e.getNumberOfClicks()); p.pad = ui.pad; repaint(); } void mouseDrag (const MouseEvent& e) override { const auto q = at (e); ui.move (q.x, q.y, mods (e)); repaint(); } void mouseUp (const MouseEvent& e) override { const auto q = at (e); ui.up (q.x, q.y); repaint(); } void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) override { const auto q = at (e); ui.wheel (q.x, q.y, w.deltaY * 8); repaint(); }
    // The computer keyboard stays with the DAW, so it can play notes and start the song. Only undo, Command+F, and typing in the search box are ours
    bool keyPressed (const KeyPress& k) override
    {
        if (k.getModifiers().isCommandDown() && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z')) { ui.undo(); repaint(); return true; } if (k == KeyPress ('f', ModifierKeys::commandModifier, 0)) { ui.key (6); repaint(); return true; } if (ui.sheet && ! ui.wantsKeys() && (k == KeyPress::upKey || k == KeyPress::downKey || k == KeyPress::escapeKey)) { ui.key (k == KeyPress::upKey ? 1 : k == KeyPress::downKey ? 2 : 27); repaint(); return true; }
        if (! ui.wantsKeys()) return false; const auto ch = k.getTextCharacter(); const int c = k == KeyPress::escapeKey ? 27 : k == KeyPress::returnKey ? 13 : k == KeyPress::backspaceKey ? 8 : ch >= 32 && ch < 127 ? (int) ch : 0; if (! c) return false; ui.key (c); repaint(); return true;
    }
    StringArray favs; bool favsRead = false; File favFile() const { return ClatterProcessor::folder().getChildFile ("favorites.txt"); } bool fav (const char* n) override { if (! favsRead) { favsRead = true; favs.addLines (favFile().loadFileAsString()); } return favs.contains (String::fromUTF8 (n)); } void setFav (const char* c, bool o) override { fav (c); const auto n = String::fromUTF8 (c); if (o) favs.addIfNotAlreadyThere (n); else favs.removeString (n); favFile().getParentDirectory().createDirectory(); favFile().replaceWithText (favs.joinIntoString ("\n")); repaint(); }
    bool isInterestedInFileDrag (const StringArray& f) override { return f.size() > 0 && File (f[0]).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;m4a"); } void filesDropped (const StringArray& f, int x, int y) override { const float k = cl::Ui::W / (float) getWidth(), a = (float) x * k, b = (float) y * k; int l = ui.pad; if (a > 16 && a < 282 && b > 60 && b < 440) l = jlimit (0, 7, (int) ((a - 16) / 133) + 2 * (int) ((b - 60) / 95)); else if (b > 584 && a < 1130) l = jlimit (0, 7, (int) ((b - 584) / 30.5f)); for (int i = 0; i < f.size() && l < cl::Pads; ++i, ++l) if (p.loadSample (l, File (f[i]))) { ui.pad = l; p.pad = l; take(); p.hit (l, 0.95f); } }
    cl::Ui& window() { return ui; } bool dragging = false;
private:
    void frame() { const bool was = ui.v.playing; p.live (ui.v); bool on = ui.v.playing || was; for (int i = 0; i < cl::Pads; ++i) on = on || ui.v.meter[i] > 0.002f || ui.v.hit[i] < 1.5f; if (on || ui.sheet == 2 || p.state().v[ui.pad][cl::APan] > 0.01f) repaint(); }
    void take() { const auto was = ui.s; ui.s = p.state(); ui.kit = p.kit; ui.mineAt = p.mineAt; ui.name (p.title.toRawUTF8()); (void) was; } void changeListenerCallback (ChangeBroadcaster*) override { if (! isMouseButtonDown (true)) take(); repaint(); } Point<float> at (const MouseEvent& e) const { return e.position * (cl::Ui::W / (float) getWidth()); }
    void changed() override { p.title = String::fromUTF8 (ui.title); p.kit = ui.kit; p.mineAt = ui.mineAt; p.setState (ui.s); } void hit (int i, float v) override { p.hit (i, v); } void play (bool on) override { p.play (on); }
    void dragOut (int w, int i) override { if (dragging) return; dragging = true; MouseCursor::showWaitCursor(); const auto f = p.write (w, i); MouseCursor::hideWaitCursor(); if (! f.isEmpty()) performExternalDragDropOfFiles (f, false, this); dragging = false; } void keep (int w, int i) override { const auto f = p.write (w, i); if (! f.isEmpty()) File (f[0]).revealToUser(); }
    void pickSample (int l) override { chooser = std::make_unique<FileChooser> ("Choose a sound", File::getSpecialLocation (File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.m4a"); chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [s = SafePointer<ClatterEditor> (this), l] (const FileChooser& c) { if (s != nullptr && c.getResult().existsAsFile() && s->p.loadSample (l, c.getResult())) { s->take(); s->p.hit (l, 0.95f); } }); } const char* sampleName (int l) override { const auto o = p.sample (l); nm = o != nullptr ? o->name.toStdString() : std::string(); return nm.c_str(); } int peaks (int l, float* to, int n) override { const auto o = p.sample (l); if (o == nullptr) return 0; n = jmin (n, 100); for (int i = 0; i < n; ++i) to[i] = o->look[(size_t) i]; return n; }
    int mine() override { return p.mine.size(); } const char* mineName (int i) override { mn = p.mine[i].name.toStdString(); return mn.c_str(); } void loadMine (int i) override { p.loadMine (i); ui.s = p.state(); } void forgetMine (int i) override { p.forgetMine (i); } unsigned random() override { return (unsigned) Random::getSystemRandom().nextInt(); }
    void save() override { auto* w = new AlertWindow ("Save this kit", "The sounds, the loop and your samples stay under Mine, in every project.", MessageBoxIconType::NoIcon, this); w->addTextEditor ("name", p.mineAt >= 0 ? p.title : "My " + p.title); w->addButton ("Save", 1, KeyPress (KeyPress::returnKey)); w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey)); w->enterModalState (true, ModalCallbackFunction::create ([w, s = SafePointer<ClatterEditor> (this)] (int k) { if (k == 1 && s != nullptr) s->p.saveMine (w->getTextEditorContents ("name")); }), true); }
    ClatterProcessor& p; cl::Ui ui; JuceCanvas canvas; double last = 0; std::string nm, mn; std::unique_ptr<FileChooser> chooser; VBlankAttachment blank { this, [this] { const auto n = Time::getMillisecondCounterHiRes(); if (n - ticked > 24) { ticked = n; frame(); } } }; double ticked = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClatterEditor)
};
AudioProcessorEditor* ClatterProcessor::createEditor() { return new ClatterEditor (*this); }
#ifdef CLATTER_TESTS
cl::Ui& windowOf (AudioProcessorEditor* e) { return static_cast<ClatterEditor*> (e)->window(); }
void tickOf (ClatterProcessor& p, cl::Ui& u) { p.live (u.v); }
#endif
