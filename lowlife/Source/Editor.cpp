// The window: Ui.h drawn with JUCE
#include "Plugin.h"
#include "Ui.h"
#include <BinaryData.h>
using namespace juce;

namespace
{
Colour col (low::Col c) { return Colour ((uint8) (c >> 24), (uint8) (c >> 16), (uint8) (c >> 8), (uint8) c); }

struct JuceCanvas : low::Canvas
{
    Graphics* g = nullptr; Typeface::Ptr face[2]; Rectangle<float> need; bool out (float x, float y, float w, float h) const { return ! need.intersects (Rectangle<float> (x, y, jmax (0.1f, w), jmax (0.1f, h))); }
    JuceCanvas() { face[0] = Typeface::createSystemTypefaceFor (BinaryData::OutfitRegular_ttf, BinaryData::OutfitRegular_ttfSize); face[1] = Typeface::createSystemTypefaceFor (BinaryData::OutfitBold_ttf, BinaryData::OutfitBold_ttfSize); }
    void rect (float x, float y, float w, float h, float r, low::Col c) override { if (w <= 0 || h <= 0 || out (x, y, w, h)) return; g->setColour (col (c)); if (r > 0.5f) g->fillRoundedRectangle (x, y, w, h, jmin (r, w / 2, h / 2)); else g->fillRect (x, y, w, h); }
    void frame (float x, float y, float w, float h, float r, float lw, low::Col c) override { if (out (x, y, w, h)) return; g->setColour (col (c)); g->drawRoundedRectangle (x, y, w, h, r, lw); }
    void poly (const float* v, int n, bool fill, float lw, low::Col a, low::Col b, float x0, float y0, float x1, float y1) override
    {
        float lo = v[1], hi = v[1], le = v[0], ri = v[0]; for (int i = 1; i < n; ++i) { le = jmin (le, v[2 * i]); ri = jmax (ri, v[2 * i]); lo = jmin (lo, v[2 * i + 1]); hi = jmax (hi, v[2 * i + 1]); } if (out (le - lw, lo - lw, ri - le + 2 * lw, hi - lo + 2 * lw)) return;
        Path p; p.preallocateSpace (n * 3 + 4); p.startNewSubPath (v[0], v[1]); for (int i = 1; i < n; ++i) p.lineTo (v[2 * i], v[2 * i + 1]);
        if (a == b) g->setColour (col (a)); else g->setGradientFill (ColourGradient (col (a), x0, y0, col (b), x1, y1, false));
        if (fill) { p.closeSubPath(); g->fillPath (p); } else g->strokePath (p, PathStrokeType (lw, n > 40 ? PathStrokeType::beveled : PathStrokeType::curved, n > 40 ? PathStrokeType::butt : PathStrokeType::rounded));
    }
    void arc (float x, float y, float r, float a, float b, float lw, low::Col c) override { if (out (x - r - lw, y - r - lw, 2 * (r + lw), 2 * (r + lw))) return; Path p; p.addCentredArc (x, y, r, r, 0, a, b, true); g->setColour (col (c)); g->strokePath (p, PathStrokeType (lw, PathStrokeType::curved, PathStrokeType::rounded)); }
    void dot (float x, float y, float r, low::Col c) override { if (out (x - r, y - r, 2 * r, 2 * r)) return; g->setColour (col (c)); g->fillEllipse (x - r, y - r, 2 * r, 2 * r); }
    void text (const char* s, float x, float y, float w, int al, float size, int bold, low::Col c) override
    {
        if (out (x, y - size, w + 1, size * 2)) return; g->setColour (col (c)); g->setFont (Font (FontOptions (face[bold ? 1 : 0]).withPointHeight (size)));
        g->drawText (String::fromUTF8 (s), Rectangle<float> (x, y - size, w + 1, size * 2), al < 0 ? Justification::centredLeft : al ? Justification::centredRight : Justification::centred, true);
    }
    void clip (float x, float y, float w, float h) override { g->saveState(); g->reduceClipRegion (Rectangle<float> (x, y, w, h).getSmallestIntegerContainer()); }
    void unclip() override { g->restoreState(); }
};

struct PluginHost : low::Host
{
    LowlifeProcessor& p; Component& owner; LowlifeProcessor::Reading r {}; std::string nm, hn, mn; Random rnd;
    PluginHost (LowlifeProcessor& q, Component& o) : p (q), owner (o) {}
    float get (int i) override { return p.control (i).getValue(); }
    void set (int i, float n) override { n = jlimit (0.0f, 1.0f, n); if (n != p.control (i).getValue()) p.control (i).setValueNotifyingHost (n); }
    void grab (int i, bool d) override { d ? p.control (i).beginChangeGesture() : p.control (i).endChangeGesture(); }
    float live (int i) override { return low::toNorm (i, r.val[i]); }
    float macro (int m) override { return p.macro (m).getValue(); }
    void setMacro (int m, float v) override { p.macro (m).setValueNotifyingHost (v); }
    void grabMacro (int m, bool d) override { d ? p.macro (m).beginChangeGesture() : p.macro (m).endChangeGesture(); }
    const char* macroName (int m) override { mn = p.macroNames[(size_t) m].toStdString(); return mn.c_str(); }
    int macroSlot (int m, int s, float& a) override { a = p.wiring.amt[m][s]; return p.wiring.to[m][s]; }
    void setMacroSlot (int m, int s, int q, float a) override { p.wiring.to[m][s] = q; p.wiring.amt[m][s] = a; p.commit(); }
    float src (int s) override { return r.src[s]; }
    float perfPos() override { return r.pos; }
    float lfoPos (int l) override { return r.lfo[l]; }
    float level() override { return r.level; }
    const float* scope() override { return r.scope; }
    float* drawn() override { return p.wiring.drawn; }
    void drawnChanged() override { p.commit(); }
    int sounds() override { return (int) p.sounds.size(); }
    const char* soundName (int i) override { nm = p.sounds[(size_t) i].name.toStdString(); return nm.c_str(); }
    const char* soundHint (int i) override { hn = p.sounds[(size_t) i].hint.toStdString(); return hn.c_str(); }
    int soundGroup (int i) override { return p.sounds[(size_t) i].group; }
    int current() override { return p.current; }
    void load (int i) override { p.loadSound (i); }
    void forget (int i) override { p.forgetSound (i); }
    bool riff() override { return p.riff; }
    void setRiff (bool o) override { p.riff = o; }
    unsigned random() override { return (unsigned) rnd.nextInt (1 << 30); }
    void save() override
    {
        auto* w = new AlertWindow ("Save this sound", "It stays in My sounds, in every project.", MessageBoxIconType::NoIcon, &owner);
        w->addTextEditor ("name", "My " + (p.current >= 0 && p.current < low::NumSounds ? p.sounds[(size_t) p.current].name : String ("sound")));
        w->addButton ("Save", 1, KeyPress (KeyPress::returnKey)); w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
        Component::SafePointer<Component> safe (&owner); auto& proc = p;
        w->enterModalState (true, ModalCallbackFunction::create ([w, safe, &proc] (int ok) { if (ok == 1 && safe != nullptr) proc.saveSound (w->getTextEditorContents ("name")); }), true);
    }
};
}

class LowlifeEditor : public AudioProcessorEditor, private Timer
{
public:
    explicit LowlifeEditor (LowlifeProcessor& q) : AudioProcessorEditor (q), proc (q), host (q, *this), ui (host)
    {
        setOpaque (true); setWantsKeyboardFocus (true); proc.read (host.r);
        bool empty = true; for (float v : host.r.val) { if (v != 0) empty = false; } if (empty) for (int i = 0; i < low::NumParams; ++i) host.r.val[i] = low::fromNorm (i, host.get (i));
        setResizable (true, true); getConstrainer()->setFixedAspectRatio (1280.0 / 840.0); setResizeLimits (760, 499, 2560, 1680);
        const float z = proc.zoom; setSize (roundToInt (1280 * z), roundToInt (840 * z)); last = Time::getMillisecondCounterHiRes(); startTimerHz (30);
    }
    ~LowlifeEditor() override { proc.riff = false; }
    void paint (Graphics& g) override
    {
        const auto now = Time::getMillisecondCounterHiRes(); const float s = (float) getWidth() / ui.W; g.addTransform (AffineTransform::scale (s)); canvas.g = &g; canvas.need = g.getClipBounds().toFloat().expanded (2); ui.draw (canvas, (float) (now - last) / 1000); last = now; cost += (Time::getMillisecondCounterHiRes() - now - cost) * 0.3; doneAt = Time::getMillisecondCounterHiRes();
    }
    void resized() override { proc.zoom = (float) getWidth() / 1280.0f; }
    void mouseDown (const MouseEvent& e) override { const auto q = at (e); ui.down (q.x, q.y, mods (e), e.getNumberOfClicks()); }
    void mouseDrag (const MouseEvent& e) override { const auto q = at (e); ui.move (q.x, q.y, mods (e)); }
    void mouseUp (const MouseEvent& e) override { const auto q = at (e); ui.up (q.x, q.y); touched = Time::getMillisecondCounterHiRes(); }
    void mouseMove (const MouseEvent& e) override { const auto q = at (e); ui.move (q.x, q.y, 0); touched = Time::getMillisecondCounterHiRes(); setMouseCursor (ui.hit (q.x, q.y) ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor); }
    void mouseExit (const MouseEvent&) override { ui.hover (-1, -1); touched = Time::getMillisecondCounterHiRes(); }
    void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& d) override { const auto q = at (e); ui.wheel (q.x, q.y, ui.wantsKeys() ? d.deltaY * 6 : (d.deltaY > 0 ? 1.0f : -1.0f)); }
    bool keyPressed (const KeyPress& k) override
    {
        if (! ui.wantsKeys()) return false;
        if (k == KeyPress::escapeKey) ui.key (27); else if (k == KeyPress::backspaceKey) ui.key (8); else if (k == KeyPress::upKey) ui.key (1); else if (k == KeyPress::downKey) ui.key (2); else if (k.getTextCharacter() >= 32 && k.getTextCharacter() < 127) ui.key ((int) k.getTextCharacter()); else return false;
        return true;
    }
private:
    void timerCallback() override
    {
        // The picture at the top moves while it plays. Everything under it is redrawn a few times a second, or when you touch it. And drawing
        // never gets more than about a fifth of the time, whatever the computer: a busy DAW slows the picture down instead of the other way round
        const auto now = Time::getMillisecondCounterHiRes(); if (! isShowing() || now - doneAt < cost * 4) return;
        proc.read (host.r); const bool busy = isMouseButtonDown (true); if (host.r.level > 1.0e-4f || proc.riff) awake = now;
        if (proc.current != seen || busy) { seen = proc.current; touched = now; } const bool full = busy || now - touched < 250 || now - wholeAt > (now - awake < 1500 ? 160 : 700);
        if (full) { wholeAt = now; repaint(); } else if (now - awake < 1500) repaint (0, 0, getWidth(), roundToInt (212.0f * (float) getWidth() / ui.W));
    }
    Point<float> at (const MouseEvent& e) const { return e.position * (ui.W / (float) getWidth()); }
    static int mods (const MouseEvent& e) { return (e.mods.isShiftDown() ? 1 : 0) | (e.mods.isAltDown() ? 2 : 0); }
    LowlifeProcessor& proc; PluginHost host; low::Ui ui; JuceCanvas canvas; double last = 0, awake = 0, cost = 0, doneAt = 0, wholeAt = 0, touched = 0; int seen = -99;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowlifeEditor)
};
AudioProcessorEditor* LowlifeProcessor::createEditor() { return new LowlifeEditor (*this); }
