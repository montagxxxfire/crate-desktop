#include "Editor.h"

namespace drum
{
static const char* audioTypes = "wav;aif;aiff;flac;mp3;ogg;m4a";
static juce::File& lastFolder() { static juce::File f; return f; }

// ---- curves -----------------------------------------------------------------------------------------------------
std::vector<Plot::Line> Plot::lines() const
{
    std::vector<Line> v; auto& p = ed.proc.patch;
    if (ed.sel == 0) { v.push_back ({ &p.design.env[0], true, look::cyan, 0 }); v.push_back ({ &p.design.env[1], false, look::ink, 0 }); if (p.snare) v.push_back ({ &p.design.env[2], false, look::gold, 0 }); }
    else if (ed.sel <= kLayers && p.layer[ed.sel - 1].used()) v.push_back ({ &p.layer[ed.sel - 1].env, false, partColour (ed.sel), std::max (0.0f, p.layer[ed.sel - 1].p[lDelay]) });
    return v;
}
float Plot::span() const
{
    if (dragging && frozen > 0) return frozen; const auto& p = ed.proc.patch; float m = 60; if (p.designOn || ed.sel == 0) m = std::max (m, p.design.p[0]);
    for (int k = 0; k < kLayers; ++k) if (p.layer[k].used() && (p.layer[k].on || ed.sel == k + 1)) m = std::max (m, p.layer[k].env.p.back().ms + std::max (0.0f, p.layer[k].p[lDelay])); return m * 1.06f;
}
static constexpr float kPLo = 25.0f, kPHi = 10000.0f;
float Plot::yOf (bool pitch, float v) const { const float u = pitch ? std::log (juce::jlimit (kPLo, kPHi, v) / kPLo) / std::log (kPHi / kPLo) : juce::jlimit (0.0f, 1.0f, v); return (float) getHeight() - 22.0f - u * ((float) getHeight() - 40.0f); }
float Plot::valueAt (bool pitch, float y) const { const float u = juce::jlimit (0.0f, 1.0f, ((float) getHeight() - 22.0f - y) / ((float) getHeight() - 40.0f)); return pitch ? kPLo * std::pow (kPHi / kPLo, u) : u; }
void Plot::wave (juce::Graphics& g, const juce::AudioBuffer<float>& b, juce::Colour c, bool fill)
{
    const int n = b.getNumSamples(); if (n < 2) return; juce::Path p; std::vector<juce::Point<float>> low; const float mid = (float) getHeight() * 0.5f - 2, h = (float) getHeight() * 0.42f; bool first = true;
    for (float x = 10; x < (float) getWidth() - 10; x += 1.0f)
    {
        const int a = (int) (msOf (x) * 0.001 * kRate), e = std::min (n, std::max (a + 1, (int) (msOf (x + 1) * 0.001 * kRate))); if (a >= n) break; float mx = 0, mn = 0; const float* s = b.getReadPointer (0);
        for (int i = a; i < e; ++i) { mx = std::max (mx, s[i]); mn = std::min (mn, s[i]); }
        const juce::Point<float> t (x, mid - std::min (1.1f, mx) * h - 0.5f); if (first) p.startNewSubPath (t); else p.lineTo (t); first = false; low.push_back ({ x, mid - std::max (-1.1f, mn) * h + 0.5f });
    }
    if (first) return; for (size_t i = low.size(); i-- > 0;) p.lineTo (low[i]); p.closeSubPath(); g.setColour (c); if (fill) g.fillPath (p); else g.strokePath (p, juce::PathStrokeType (1.0f));
}
void Plot::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat(); g.setColour (look::deep); g.fillRoundedRectangle (r, 12); juce::Path cl; cl.addRoundedRectangle (r, 12); g.saveState(); g.reduceClipRegion (cl); g.setFont (font (10.5f)); const float T = span();
    for (float ms : { 2.0f, 5.0f, 10.0f, 20.0f, 50.0f, 100.0f, 200.0f, 300.0f, 500.0f, 1000.0f, 1500.0f, 2500.0f }) if (ms < T * 0.99f) { const float x = xOf (ms); g.setColour (look::line.withAlpha (0.65f)); g.drawVerticalLine ((int) x, 0, r.getBottom()); g.setColour (look::muted.withAlpha (0.8f)); g.drawText (juce::String ((int) ms) + " ms", juce::Rectangle<float> (x + 4, r.getBottom() - 16, 50, 13), juce::Justification::centredLeft, false); }
    auto ls = lines(); if (active >= (int) ls.size()) active = 0;
    if (! ls.empty() && ls[(size_t) active].pitch) for (float hz : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 5000.0f }) { const float y = yOf (true, hz); g.setColour (look::line.withAlpha (0.65f)); g.drawHorizontalLine ((int) y, 0, r.getRight()); g.setColour (look::muted.withAlpha (0.8f)); g.drawText (hz >= 1000 ? juce::String ((int) hz / 1000) + " kHz" : juce::String ((int) hz) + " Hz", juce::Rectangle<float> (r.getRight() - 54, y - 14, 46, 13), juce::Justification::centredRight, false); }
    if (ed.pic != nullptr) { wave (g, ed.pic->mix, look::lilac.withAlpha (ed.sel == 5 ? 0.55f : 0.16f), true); if (ed.sel < 5) wave (g, ed.pic->part[ed.sel], partColour (ed.sel).withAlpha (0.42f), true); }
    auto draw = [&] (const Line& q, bool on) {
        juce::Path c; bool first = true; for (float x = xOf (q.off); x <= r.getRight() - 10; x += 1.5f) { const float y = yOf (q.pitch, q.env->at (msOf (x) - q.off)); if (first) c.startNewSubPath (x, y); else c.lineTo (x, y); first = false; if (msOf (x) - q.off > q.env->p.back().ms + 4 && ! q.pitch) break; }
        g.setColour (q.colour.withAlpha (on ? 1.0f : 0.4f)); g.strokePath (c, juce::PathStrokeType (on ? 2.5f : 1.5f, juce::PathStrokeType::curved));
        for (size_t i = 0; i < q.env->p.size(); ++i) { const juce::Point<float> c2 (xOf (q.env->p[i].ms + q.off), yOf (q.pitch, q.env->p[i].v)); const float s = on ? ((int) i == point ? 8.0f : 6.0f) : 3.5f; const auto e = juce::Rectangle<float> (s * 2, s * 2).withCentre (c2); g.setColour (look::deep); g.fillEllipse (e); g.setColour (q.colour.withAlpha (on ? 1.0f : 0.55f)); g.drawEllipse (e, on ? 2.5f : 1.4f); } };
    for (int i = (int) ls.size(); --i >= 0;) if (i != active) draw (ls[(size_t) i], false); if (! ls.empty()) draw (ls[(size_t) active], true);
    if (ls.empty() && ed.sel < 5) { g.setColour (look::ink); g.setFont (font (15, true)); g.drawText (juce::String ("Drop a ") + (kSnare ? "snare, clap or any sound" : "kick, tom or any sound") + " here", getLocalBounds().translated (0, -10), juce::Justification::centred); g.setColour (look::muted); g.setFont (font (12.5f)); g.drawText ("or press Load. Built-in layers are in there too", getLocalBounds().translated (0, 14), juce::Justification::centred); }
    if (dragging && point >= 0 && ! ls.empty() && point < (int) ls[(size_t) active].env->p.size())
    {
        const auto& q = ls[(size_t) active]; const auto& e = q.env->p[(size_t) point]; const auto t = juce::String (e.ms, e.ms < 20 ? 1 : 0) + " ms   " + (q.pitch ? juce::String (juce::roundToInt (e.v)) + " Hz  " + pkit::noteName (e.v, false) : juce::String (juce::roundToInt (e.v * 100)) + "%");
        auto b = juce::Rectangle<float> (176, 24).withCentre ({ juce::jlimit (94.0f, r.getRight() - 94, xOf (e.ms + q.off)), std::max (16.0f, yOf (q.pitch, e.v) - 28) }); g.setColour (look::panel2); g.fillRoundedRectangle (b, 7); g.setColour (look::ink); g.setFont (font (12.5f, true)); g.drawText (t, b, juce::Justification::centred, false);
    }
    g.restoreState();
}
void Plot::hit (juce::Point<float> m, int& li, int& pt) const
{
    auto ls = lines(); li = active; pt = -1; float best = 14 * 14;
    for (int pass = 0; pass < 2 && pt < 0; ++pass) for (int i = 0; i < (int) ls.size(); ++i) { if ((pass == 0) != (i == active)) continue; const auto& q = ls[(size_t) i]; for (int k = 0; k < (int) q.env->p.size(); ++k) { const float d = m.getDistanceSquaredFrom ({ xOf (q.env->p[(size_t) k].ms + q.off), yOf (q.pitch, q.env->p[(size_t) k].v) }); if (d < best) { best = d; li = i; pt = k; } } }
}
int Plot::segmentAt (juce::Point<float> m) const
{
    auto ls = lines(); if (active >= (int) ls.size()) return -1; const auto& q = ls[(size_t) active]; const float ms = msOf (m.x) - q.off; if (std::abs (yOf (q.pitch, q.env->at (ms)) - m.y) > 10) return -1;
    for (int i = 0; i + 1 < (int) q.env->p.size(); ++i) if (ms >= q.env->p[(size_t) i].ms && ms < q.env->p[(size_t) i + 1].ms) return i; return -1;
}
void Plot::mouseMove (const juce::MouseEvent& e) { int l, i; hit (e.position, l, i); setMouseCursor (i >= 0 ? juce::MouseCursor::DraggingHandCursor : segmentAt (e.position) >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor); }
void Plot::mouseDown (const juce::MouseEvent& e)
{
    auto ls = lines(); if (ls.empty()) { if (ed.sel >= 1 && ed.sel <= kLayers) ed.layerMenu (ed.sel - 1, nullptr); return; }
    int l, i; hit (e.position, l, i); point = segment = -1; if (i >= 0) { active = l; point = i; } else segment = segmentAt (e.position); const float T = span(); dragging = point >= 0 || segment >= 0;
    if (dragging) { ed.proc.mark(); frozen = T; if (segment >= 0) bend0 = ls[(size_t) active].env->p[(size_t) segment].curve; } else if (e.getNumberOfClicks() == 1) ed.proc.audition(); ed.refresh();
}
static void syncLength (Patch& p, int sel)
{
    if (sel == 0) { float m = 0; for (int k = 1; k < Design::numEnvs (p.snare); ++k) m = std::max (m, p.design.env[k].p.back().ms); const auto& q = pkit::designParams (p.snare)[0]; p.design.p[0] = juce::jlimit (q.lo, q.hi, m); }
    else if (sel <= kLayers) p.layer[sel - 1].p[lLen] = juce::jlimit (5.0f, 3000.0f, p.layer[sel - 1].env.p.back().ms);
}
void Plot::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return; auto ls = lines(); if (active >= (int) ls.size()) return; auto& q = ls[(size_t) active]; auto& p = q.env->p;
    if (segment >= 0) { const float u = p[(size_t) segment].v > p[(size_t) segment + 1].v ? 1.0f : -1.0f; p[(size_t) segment].curve = juce::jlimit (-1.0f, 1.0f, bend0 + u * (float) e.getDistanceFromDragStartY() / 90.0f); ed.changed (false); return; }
    auto& t = p[(size_t) point]; const bool first = point == 0, last = point == (int) p.size() - 1; const float lo = first ? 0 : p[(size_t) point - 1].ms + 0.3f, hi = first ? 0 : last ? (ed.sel == 0 ? 1990.0f : 3000.0f) : p[(size_t) point + 1].ms - 0.3f;
    t.ms = juce::jlimit (lo, std::max (lo, hi), msOf (e.position.x) - q.off); t.v = valueAt (q.pitch, e.position.y); if (q.pitch && e.mods.isShiftDown()) t.v = 440.0f * std::exp2 (std::round (12.0f * std::log2 (t.v / 440.0f)) / 12.0f);
    if (last && ! q.pitch) syncLength (ed.proc.patch, ed.sel); ed.changed (false);
}
void Plot::mouseUp (const juce::MouseEvent&) { if (dragging) { dragging = false; frozen = 0; ed.changed (true); } }
void Plot::mouseDoubleClick (const juce::MouseEvent& e)
{
    auto ls = lines(); if (ls.empty()) return; int l, i; hit (e.position, l, i);
    if (i >= 0) { auto& p = ls[(size_t) l].env->p; if (i > 0 && i + 1 < (int) p.size()) { ed.proc.mark(); p.erase (p.begin() + i); active = l; } }
    else
    {
        auto& q = ls[(size_t) active]; auto& p = q.env->p; if (p.size() >= 14) return; const float ms = std::max (0.3f, msOf (e.position.x) - q.off); ed.proc.mark(); size_t k = 0; while (k < p.size() && p[k].ms < ms) ++k;
        if (k == p.size() && ! q.pitch) { p.push_back ({ ms, 0, 0 }); syncLength (ed.proc.patch, ed.sel); } else p.insert (p.begin() + (long) k, EnvPoint { ms, valueAt (q.pitch, e.position.y), 0 });
    }
    dragging = false; frozen = 0; point = segment = -1; ed.changed (true);
}

// ---- the stack --------------------------------------------------------------------------------------------------
Tile::Tile (Editor& e, int i) : ed (e), idx (i)
{
    if (i == 5) return; for (auto* b : { &mute, &solo }) { addAndMakeVisible (b); b->setConnectedEdges (0); } mute.setTooltip ("Mute"); solo.setTooltip ("Hear only this");
    mute.onClick = [this] { ed.proc.mark(); auto& p = ed.proc.patch; bool& on = idx == 0 ? p.designOn : p.layer[idx - 1].on; on = ! on; ed.changed (true); };
    solo.onClick = [this] { auto& s = ed.proc.patch.solo; s = s == idx ? -1 : idx; ed.changed (true); };
    if (i > 0) for (auto* b : { &prev, &next }) { addAndMakeVisible (b); const int by = b == &prev ? -1 : 1; b->setTooltip (by < 0 ? "The sound before it in its folder" : "The next sound in its folder"); b->onClick = [this, by] { ed.select (idx); const auto f = ed.proc.step (idx - 1, by); if (f == juce::File() && ! ed.proc.patch.layer[idx - 1].path.startsWith ("builtin:")) ed.say ("That sound's folder isn't on this computer"); ed.refresh(); }; }
    refresh();
}
void Tile::refresh()
{
    if (idx == 5) { repaint(); return; } const auto& p = ed.proc.patch; const bool have = idx == 0 || p.layer[idx - 1].used(); mute.setVisible (have); solo.setVisible (have); prev.setVisible (have && idx > 0); next.setVisible (have && idx > 0);
    mute.setToggleState (have && ! (idx == 0 ? p.designOn : p.layer[idx - 1].on), juce::dontSendNotification); solo.setToggleState (p.solo == idx, juce::dontSendNotification); repaint();
}
void Tile::resized() { auto r = getLocalBounds().reduced (8).removeFromBottom (20); mute.setBounds (r.removeFromLeft (24)); r.removeFromLeft (4); solo.setBounds (r.removeFromLeft (24)); next.setBounds (r.removeFromRight (24)); r.removeFromRight (4); prev.setBounds (r.removeFromRight (24)); }
void Tile::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1); const bool on = ed.sel == idx; const auto c = partColour (idx); auto& p = ed.proc.patch; const bool have = idx == 0 || idx == 5 || p.layer[idx - 1].used();
    g.setColour (on ? look::panel2 : look::panel); g.fillRoundedRectangle (r, 11); g.setColour (over ? look::ink : on ? c : look::line2); g.drawRoundedRectangle (r, 11, on || over ? 2.0f : 1.0f); auto t = getLocalBounds().reduced (10, 7); auto head = t.removeFromTop (16);
    g.setColour (have ? c : look::line2); g.fillEllipse (head.removeFromLeft (8).toFloat().withSizeKeepingCentre (8, 8)); head.removeFromLeft (6);
    const auto name = idx == 0 ? juce::String (kSnare ? "Snare designer" : "Kick designer") : idx == 5 ? juce::String ("Finish") : have ? p.layer[idx - 1].name : "Layer " + juce::String (idx);
    if (have && idx < 5) { const float db = idx == 0 ? p.design.p[kSnare ? (int) pkit::sLevel : (int) pkit::kLevel] : p.layer[idx - 1].p[lLevel]; g.setColour (look::muted); g.setFont (font (11)); g.drawText (juce::String (db, 1), head.removeFromRight (32), juce::Justification::centredRight, false); }
    g.setColour (have ? look::ink : look::muted); g.setFont (font (12.5f, true)); g.drawText (name, head, juce::Justification::centredLeft, true);
    auto w = t.withTrimmedBottom (idx == 5 ? 0 : 20).reduced (0, 3).toFloat();
    if (! have) { g.setColour (look::muted); g.setFont (font (12)); g.drawFittedText ("Drop a sample\nor click to load", getLocalBounds().withTrimmedTop (18), juce::Justification::centred, 2); return; }
    if (ed.pic != nullptr)
    {
        const auto& b = idx == 5 ? ed.pic->mix : ed.pic->part[idx]; const int n = b.getNumSamples(); const bool mutd = idx == 0 ? ! p.designOn : idx < 5 && ! p.layer[idx - 1].on;
        if (n > 1) { juce::Path q; const float m = w.getCentreY(); std::vector<float> lo; for (float x = 0; x < w.getWidth(); ++x) { const int a = (int) ((double) n * x / w.getWidth()), e = std::max (a + 1, (int) ((double) n * (x + 1) / w.getWidth())); const auto mm = b.findMinMax (0, a, std::min (e, n) - a); const float y = m - std::min (1.0f, mm.getEnd()) * w.getHeight() * 0.5f - 0.4f; if (x == 0) q.startNewSubPath (w.getX(), y); else q.lineTo (w.getX() + x, y); lo.push_back (m - std::max (-1.0f, mm.getStart()) * w.getHeight() * 0.5f + 0.4f); } for (size_t i = lo.size(); i-- > 0;) q.lineTo (w.getX() + (float) i, lo[i]); q.closeSubPath(); g.setColour (c.withAlpha (mutd ? 0.25f : 0.9f)); g.fillPath (q); }
    }
}
void Tile::mouseDown (const juce::MouseEvent& e)
{
    ed.select (idx); moving = false; auto& p = ed.proc.patch; if (idx > 0 && idx < 5) { if (! p.layer[idx - 1].used() || e.mods.isPopupMenu()) { ed.layerMenu (idx - 1, this); return; } lev0 = p.layer[idx - 1].p[lLevel]; } else if (idx == 0) lev0 = p.design.p[kSnare ? (int) pkit::sLevel : (int) pkit::kLevel];
}
void Tile::mouseDrag (const juce::MouseEvent& e)
{
    // dragging up and down on a tile sets its level
    if (idx == 5 || (idx > 0 && ! ed.proc.patch.layer[idx - 1].used()) || e.mods.isPopupMenu()) return; if (! moving) { if (std::abs (e.getDistanceFromDragStartY()) < 4) return; moving = true; ed.proc.mark(); } auto& p = ed.proc.patch; const float v = lev0 - (float) e.getDistanceFromDragStartY() * 0.15f;
    if (idx == 0) p.design.p[kSnare ? (int) pkit::sLevel : (int) pkit::kLevel] = juce::jlimit (-24.0f, 0.0f, v); else p.layer[idx - 1].p[lLevel] = juce::jlimit (-36.0f, 12.0f, v); ed.changed (false);
}
void Tile::mouseUp (const juce::MouseEvent&) { if (moving) { moving = false; ed.changed (true); } }
void Tile::mouseDoubleClick (const juce::MouseEvent&) { if (idx > 0 && idx < 5 && ed.proc.patch.layer[idx - 1].used()) ed.layerMenu (idx - 1, this); }

// ---- keys -------------------------------------------------------------------------------------------------------
static bool black (int n) { const int k = n % 12; return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; }
juce::Rectangle<float> Keys::keyBox (int n) const { int w = 0; for (int i = kLow; i < n; ++i) if (! black (i)) ++w; const float s = (float) getWidth() / (float) kWhites; return black (n) ? juce::Rectangle<float> (s * (float) w - s * 0.3f, 0, s * 0.6f, (float) getHeight() * 0.6f) : juce::Rectangle<float> (s * (float) w, 0, s, (float) getHeight()); }
int Keys::noteAt (juce::Point<float> p) const { for (int pass = 0; pass < 2; ++pass) for (int n = kLow; n < kLow + 36; ++n) if (black (n) == (pass == 0) && keyBox (n).contains (p)) return n; return -1; }
void Keys::paint (juce::Graphics& g)
{
    const auto& p = ed.proc.patch; for (int pass = 0; pass < 2; ++pass) for (int n = kLow; n < kLow + 36; ++n) { if (black (n) != (pass == 1)) continue; const auto r = keyBox (n).reduced (0.8f); const bool lit = n == held; g.setColour (lit ? partColour (0) : pass == 1 ? look::deep : look::lilac.withAlpha (p.follow || n == p.home ? 0.9f : 0.5f)); g.fillRoundedRectangle (r, 3); if (n == p.home) { g.setColour (partColour (0)); g.fillEllipse (juce::Rectangle<float> (7, 7).withCentre ({ r.getCentreX(), r.getBottom() - 8 })); } }
}
void Keys::mouseDown (const juce::MouseEvent& e)
{
    const int n = noteAt (e.position); if (n < 0) return; if (e.mods.isPopupMenu()) { juce::PopupMenu m; m.addItem (1, "Play the drum as designed on " + juce::MidiMessage::getMidiNoteName (n, true, true, 3)); juce::Component::SafePointer<Keys> s (this); m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [s, n] (int r) { if (s != nullptr && r == 1) { s->ed.proc.mark(); s->ed.proc.patch.home = n; s->ed.changed (true); } }); return; }
    held = n; ed.proc.audition (n); repaint();
}
void Keys::mouseDrag (const juce::MouseEvent& e) { if (held < 0) return; const int n = noteAt (e.position); if (n >= 0 && n != held) { held = n; ed.proc.audition (n); repaint(); } }

// ---- window ----------------------------------------------------------------------------------------------------
Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p), plot (*this), keys (*this), drag (kSnare ? "Drag snare out" : "Drag kick out", [this] { return proc.writeHit (false); })
{
    setLookAndFeel (&look_); setWantsKeyboardFocus (true); addAndMakeVisible (plot); addAndMakeVisible (keys);
    for (int i = 0; i < 6; ++i) addAndMakeVisible (tiles.add (new Tile (*this, i)));
    for (auto* b : std::initializer_list<juce::Button*> { &preset, &pPrev, &pNext, &bSave, &bNew, &bVary, &bUndo, &bRedo, &bWav, &drag, &follows, &gate, &poly }) addAndMakeVisible (b);
    for (auto* b : std::initializer_list<juce::Button*> { &click, &drive, &down, &up, &match, &rClickB, &rBodyB, &rTailB, &rWholeB, &flip, &line, &tune, &copy, &follow, &clear, &load }) addChildComponent (b);
    preset.onClick = [this] { presetMenu(); }; preset.setTooltip ("Presets");
    auto go = [this] (int by) { proc.usePreset (proc.presetIndex < 0 ? 0 : proc.presetIndex + by); refresh(); }; pPrev.onClick = [go] { go (-1); }; pNext.onClick = [go] { go (1); };
    bSave.onClick = [this] { save(); }; bSave.setTooltip ("Save this drum as a preset, samples and all");
    bNew.onClick = [this] { proc.mark(); juce::Random r; fresh (proc.patch, r); proc.presetIndex = -1; proc.userPreset = {}; changed (true); }; bNew.setTooltip (kSnare ? "A brand new snare. Your own samples stay" : "A brand new kick, or a tom when Follow keys is on. Your own samples stay");
    bVary.onClick = [this] { proc.mark(); juce::Random r; vary (proc.patch, r); changed (true); }; bVary.setTooltip ("A close relative of this sound, with the same tuning");
    bUndo.onClick = [this] { proc.undo(); refresh(); }; bRedo.onClick = [this] { proc.redo(); refresh(); };
    bWav.onClick = [this] { const auto f = proc.writeHit (true); say (f.existsAsFile() ? "Saved " + f.getFileName() + " in Music/" + JucePlugin_Name + "/Hits" : juce::String ("Couldn't save the sound")); };
    drag.setTooltip ("Drag from here to a track, a sampler or a folder"); drag.setColour (juce::TextButton::buttonColourId, partColour (0).withAlpha (0.85f)); drag.onClick = [this] { proc.audition(); };
    click.onClick = [this] { clickMenu(); }; drive.onClick = [this] { proc.mark(); auto& v = proc.patch.design.p[kSnare ? (int) pkit::sDriveType : (int) pkit::kDriveType]; v = (float) (((int) v + 1) % 3); changed (true); }; drive.setTooltip ("Warm: smooth. Hard: clips. Fold: folds the wave back on itself");
    auto shift = [this] (int by) { proc.mark(); auto& d = proc.patch.design; d.setTail (440.0f * std::exp2 ((std::round (12.0f * std::log2 (d.tailHz() / 440.0f)) + (float) by) / 12.0f)); changed (true); }; down.onClick = [shift] { shift (-1); }; up.onClick = [shift] { shift (1); }; down.setTooltip ("Down a semitone"); up.setTooltip ("Up a semitone");
    match.setTooltip ("Pick a recording: the curves copy its pitch and volume, and you take it from there");
    match.onClick = [this] { chooser = std::make_unique<juce::FileChooser> ("Pick a drum to copy the shape of", lastFolder(), juce::String ("*.") + juce::String (audioTypes).replace (";", ";*.")); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { const auto f = c.getResult(); if (f == juce::File()) return; lastFolder() = f.getParentDirectory(); loadFile (0, f); }); };
    auto role = [this] (int r) { proc.mark(); setRole (proc.patch, sel - 1, r); changed (true); }; rClickB.onClick = [role] { role (rClick); }; rBodyB.onClick = [role] { role (rBody); }; rTailB.onClick = [role] { role (rTail); }; rWholeB.onClick = [role] { role (rWhole); };
    rClickB.setTooltip ("Keep only its attack"); rBodyB.setTooltip ("Keep only its middle"); rTailB.setTooltip ("Keep only what comes after the hit"); rWholeB.setTooltip ("Use all of it");
    flip.onClick = [this] { proc.mark(); auto& l = proc.patch.layer[sel - 1]; l.flip = ! l.flip; changed (true); }; flip.setTooltip ("Turn the wave upside down. Try it when a layer makes the hit thinner");
    line.onClick = [this] { proc.mark(); if (lineUp (proc.patch, sel - 1)) { const auto& l = proc.patch.layer[sel - 1]; say ("Moved " + juce::String (l.p[lDelay], 1) + " ms" + (l.flip ? " and flipped" : "") + ", so the low ends add up"); changed (true); } else say ("There's nothing else playing to line it up with"); }; line.setTooltip ("Slide it, and flip it if needed, so its low end adds to the rest");
    tune.onClick = [this] { proc.mark(); tuneLayer (proc.patch, sel - 1); say ("Tuned " + juce::String (proc.patch.layer[sel - 1].p[lPitch], 1) + " semitones to match the designer"); changed (true); }; tune.setTooltip ("Pitch it to the designer's note");
    copy.onClick = [this] { proc.matchLayer (sel - 1); say ("The designer now follows this sample's pitch and volume"); refresh(); }; copy.setTooltip ("Draw this sample's pitch and volume into the designer");
    follow.onClick = [this] { proc.mark(); auto& l = proc.patch.layer[sel - 1]; l.follow = ! l.follow; changed (false); }; follow.setTooltip ("Whether this layer moves with the keys you play");
    clear.onClick = [this] { proc.mark(); proc.patch.layer[sel - 1].clear(); changed (true); }; load.onClick = [this] { layerMenu (sel - 1, &load); };
    follows.setTooltip ("Play it up and down the keyboard, for toms and tuned hits. Off: every key plays the same drum"); follows.onClick = [this] { proc.mark(); proc.patch.follow = ! proc.patch.follow; changed (true); };
    gate.setClickingTogglesState (true); poly.setClickingTogglesState (true); gate.setTooltip ("The drum stops when the note ends"); poly.setTooltip ("Hits ring over each other instead of cutting the last one off");
    for (int i = 0; i < kNumFeelP; ++i)
    {
        auto* k = feel.add (new Knob (feelName (i, kSnare), look::lilac)); k->setRange (-1, 1); k->setDoubleClickReturnValue (true, 0); k->textFromValueFunction = [] (double v) { return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v * 100)); };
        k->onDragStart = [this] { proc.mark(); }; k->onValueChange = [this, i, k] { proc.patch.feel[i] = (float) k->getValue(); changed (false); }; k->onDragEnd = [this] { changed (true); }; addAndMakeVisible (k);
    }
    for (auto* id : { "tune", "decay", "tone", "vel", "out" }) { auto* k = live.add (new Knob (proc.params.getParameter (id)->getName (20), look::gold)); addAndMakeVisible (k); att.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, id, *k)); }
    batt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.params, "gate", gate)); batt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.params, "poly", poly));
    pic = proc.picture(); seen = proc.version; seenLoads = proc.loads; build(); setResizable (true, true); setResizeLimits (960, 620, 1700, 1150); setSize (1040, 700); refresh(); startTimerHz (30);
}
Editor::~Editor() { setLookAndFeel (nullptr); }

void Editor::build()
{
    // knobs for whatever is picked
    const bool have = sel == 0 || sel == 5 || proc.patch.layer[sel - 1].used(); const int key = sel * 2 + (have ? 1 : 0); if (key == built) return; built = key; knobs.clear(); chips.clear();
    const int n = sel == 0 ? pkit::numDesignParams (kSnare) : sel == 5 ? (int) kNumFinishP : have ? (int) kNumLayerP : 0;
    for (int i = 0; i < n; ++i)
    {
        const DesignParam q = sel == 0 ? pkit::designParams (kSnare)[i] : sel == 5 ? finishParam (i) : layerParam (i); const juce::String unit (q.unit); if (unit == "click" || unit == "drive") { knobs.add (nullptr); continue; }
        juce::Colour c = partColour (sel); if (sel == 0) { using namespace pkit; c = kSnare ? (i == 0 || i == sLevel ? look::ink : i <= sTone2 ? padColour (1) : i <= sWidth ? look::gold : i <= sSnapDec ? look::cyan : look::violet) : (i == 0 || i == kLevel ? look::ink : i <= kPhase ? padColour (0) : i <= kClickHP ? look::cyan : i <= kTone ? look::gold : look::violet); }
        juce::String nm (q.name); if (sel == 0 && kSnare) for (auto& r : { std::pair<const char*, const char*> { "Noise high cut", "High cut" }, { "Noise low cut", "Low cut" }, { "Noise ring", "Ring" }, { "Noise width", "Width" }, { "Tone 2 ratio", "Ratio" }, { "Snap level", "Snap" }, { "Snap pitch", "Pitch" }, { "Snap decay", "Decay" }, { "Crack pitch", "Crack Hz" }, { "Tail length", "Tail end" } }) if (nm == r.first) nm = r.second;      // there are 19 of them, so the names are short
        auto* k = knobs.add (new Knob (nm, c)); juce::NormalisableRange<double> r (q.lo, q.hi); if (juce::String (q.id) == "delay") r.setSkewForCentre (20); else if (q.mid != 0 && unit != "dB") r.setSkewForCentre (q.mid); k->setNormalisableRange (r); k->setDoubleClickReturnValue (true, q.def); k->textFromValueFunction = [unit] (double v) { return valueText (unit, v); };
        k->onDragStart = [this] { proc.mark(); }; k->onDragEnd = [this] { changed (true); };
        k->onValueChange = [this, i, k] {
            auto& p = proc.patch; const float v = (float) k->getValue();
            if (sel == 0) { if (i == 0) { const float s = v / std::max (1.0f, p.design.p[0]); for (auto& e : p.design.env) for (auto& t : e.p) t.ms *= s; } p.design.p[i] = v; }
            else if (sel == 5) p.fin[i] = v; else { auto& l = p.layer[sel - 1]; if (i == lLen) { const float s = v / std::max (0.5f, l.env.p.back().ms); for (auto& t : l.env.p) t.ms *= s; } l.p[i] = v; }
            changed (false); };
        addAndMakeVisible (k);
    }
    if (sel == 0) { const char* kn[] = { "Pitch", "Volume" }; const char* sn[] = { "Body pitch", "Body volume", "Noise volume" }; const juce::Colour c[] = { look::cyan, look::ink, look::gold }; for (int i = 0; i < Design::numEnvs (kSnare); ++i) { auto* h = chips.add (new Chip (kSnare ? sn[i] : kn[i], c[i])); h->onClick = [this, i] { plot.active = i; refresh(); }; addAndMakeVisible (h); } }
    resized();
}
void Editor::select (int i) { if (sel != i) { sel = i; plot.active = 0; } refresh(); }
void Editor::changed (bool play) { proc.edited (play); refresh(); }
void Editor::refresh()
{
    build(); auto& p = proc.patch; const bool synth = sel == 0, lay = sel >= 1 && sel <= kLayers, used = lay && p.layer[sel - 1].used();
    for (int i = 0; i < knobs.size(); ++i) if (auto* k = knobs[i]) if (! k->isMouseButtonDown()) k->setValue (synth ? p.design.p[i] : sel == 5 ? p.fin[i] : p.layer[sel - 1].p[i], juce::dontSendNotification);
    for (int i = 0; i < feel.size(); ++i) if (! feel[i]->isMouseButtonDown()) feel[i]->setValue (p.feel[i], juce::dontSendNotification);
    for (auto* b : std::initializer_list<juce::Button*> { &click, &drive, &down, &up, &match }) b->setVisible (synth); for (auto* b : std::initializer_list<juce::Button*> { &rClickB, &rBodyB, &rTailB, &rWholeB, &flip, &line, &tune, &copy, &follow, &clear }) b->setVisible (used); load.setVisible (lay);
    load.setButtonText (used ? "Swap" : "Load"); if (used) { flip.setToggleState (p.layer[sel - 1].flip, juce::dontSendNotification); follow.setToggleState (p.layer[sel - 1].follow, juce::dontSendNotification); follow.setEnabled (p.follow); }
    click.setButtonText ((kSnare ? "Snap: " : "Click: ") + juce::String (pkit::clickName ((int) p.design.p[kSnare ? (int) pkit::sSnapType : (int) pkit::kClickType]))); drive.setButtonText ("Drive: " + juce::String (pkit::driveName ((int) p.design.p[kSnare ? (int) pkit::sDriveType : (int) pkit::kDriveType])));
    for (int i = 0; i < chips.size(); ++i) chips[i]->setToggleState (i == plot.active, juce::dontSendNotification); follows.setToggleState (p.follow, juce::dontSendNotification); preset.setButtonText (p.name.isEmpty() ? juce::String ("Presets") : p.name); bUndo.setEnabled (proc.canUndo()); bRedo.setEnabled (proc.canRedo());
    for (auto* t : tiles) t->refresh(); plot.repaint(); keys.repaint(); repaint();
}
void Editor::say (const juce::String& s) { message = s; messageAt = juce::Time::getMillisecondCounter(); repaint(); }
void Editor::timerCallback()
{
    if (const int v = proc.version; v != seen) { seen = v; pic = proc.picture(); plot.repaint(); for (auto* t : tiles) t->repaint(); }
    if (const int l = proc.loads; l != seenLoads) { seenLoads = l; refresh(); }
    const float m = proc.meter.exchange (0); const float now = std::max (m, meter * 0.86f); if (std::abs (now - meter) > 0.002f) { meter = now; repaint (getWidth() - 20, playBox.getY(), 14, playBox.getHeight()); }
    if (message.isNotEmpty() && juce::Time::getMillisecondCounter() - messageAt > 5000) { message = {}; repaint(); }
}
void Editor::paint (juce::Graphics& g)
{
    g.fillAll (look::bg); g.setColour (look::ink); g.setFont (look_.titleFont (21)); const juce::String title (kSnare ? "Crate Snare" : "Crate Kick"); g.drawText (title, 16, 10, 140, 30, juce::Justification::centredLeft, false);
    g.setColour (look::panel); g.fillRoundedRectangle (knobBox.toFloat(), 11); g.fillRoundedRectangle (feelBox.toFloat(), 11); g.fillRoundedRectangle (playBox.toFloat(), 11);
    g.setColour (look::muted); g.setFont (font (11.5f, true)); g.drawText ("Feel", feelBox.withHeight (20).reduced (12, 0), juce::Justification::centredLeft, false); g.drawText ("Play", playBox.withHeight (20).reduced (12, 0), juce::Justification::centredLeft, false);
    if (sel == 0) { g.setColour (look::panel); g.fillRoundedRectangle (noteBox.toFloat().reduced (3, 0), 8); g.setColour (look::ink); g.setFont (font (12.5f, true)); g.drawText (pkit::noteName (proc.patch.design.tailHz()), noteBox, juce::Justification::centred, false); }
    const bool empty = sel >= 1 && sel <= kLayers && ! proc.patch.layer[sel - 1].used(); if (empty) { g.setColour (look::muted); g.setFont (font (12.5f)); g.drawText ("This layer is empty", knobBox, juce::Justification::centred, false); }
    if (sel == 5) { g.setColour (look::muted); g.setFont (font (12.5f)); g.drawText ("Everything together, after the stack", plot.getX() + 4, plot.getBottom() + 6, 400, 26, juce::Justification::centredLeft, false); }
    if (message.isNotEmpty()) { const auto b = juce::Rectangle<int> (std::min (getWidth() - 40, 90 + message.length() * 7), 28).withCentre ({ getWidth() / 2, plot.getY() + 22 }); juce::ignoreUnused (b); g.setColour (look::gold); g.setFont (font (12.5f, true)); g.drawText (message, plot.getX() + 8, plot.getY() - 22, plot.getWidth() - 16, 18, juce::Justification::centredRight, true); }
    auto mt = juce::Rectangle<float> ((float) getWidth() - 20, (float) playBox.getY() + 8, 6, (float) playBox.getHeight() - 16); g.setColour (look::line); g.fillRoundedRectangle (mt, 3); const float db = juce::jlimit (0.0f, 1.0f, 1.0f + juce::Decibels::gainToDecibels (meter, -48.0f) / 48.0f); g.setColour (meter > 0.995f ? look::accent : look::green); g.fillRoundedRectangle (mt.removeFromBottom (mt.getHeight() * db), 3);
}
void Editor::resized()
{
    auto r = getLocalBounds().reduced (12, 10); auto top = r.removeFromTop (30); top.removeFromLeft (140); auto put = [] (juce::Rectangle<int>& a, juce::Component& c, int w, int gap = 6) { c.setBounds (a.removeFromLeft (w)); a.removeFromLeft (gap); };
    put (top, pPrev, 28, 4); put (top, preset, std::min (200, getWidth() / 5), 4); put (top, pNext, 28, 10); put (top, bSave, 56, 14); put (top, bNew, 54); put (top, bVary, 54, 14); put (top, bUndo, 56); put (top, bRedo, 56);
    drag.setBounds (top.removeFromRight (128)); top.removeFromRight (6); bWav.setBounds (top.removeFromRight (86)); r.removeFromTop (getHeight() > 640 ? 22 : 20);
    auto bottom = r.removeFromBottom (96); r.removeFromBottom (8); knobBox = r.removeFromBottom (74); r.removeFromBottom (8); auto rail = r.removeFromBottom (juce::jlimit (84, 120, getHeight() / 7)); r.removeFromBottom (8); auto bar = r.removeFromBottom (28); r.removeFromBottom (6); plot.setBounds (r);
    const int tw = (rail.getWidth() - 5 * 6) / 6; for (int i = 0; i < 6; ++i) { tiles[i]->setBounds (i == 5 ? rail : rail.removeFromLeft (tw)); rail.removeFromLeft (6); }
    int n = 0; for (auto* k : knobs) if (k != nullptr) ++n; if (n > 0) { const auto kb = knobBox.reduced (6, 5); const float w = std::min (92.0f, (float) kb.getWidth() / (float) n); int i = 0; for (auto* k : knobs) if (k != nullptr) { k->setBounds (juce::Rectangle<float> ((float) kb.getX() + w * (float) i, (float) kb.getY(), w, (float) kb.getHeight()).toNearestInt()); ++i; } }
    if (sel == 0) { auto b = bar; for (auto* c : chips) put (b, *c, c->idealWidth() + 10); drive.setBounds (b.removeFromRight (108)); b.removeFromRight (6); click.setBounds (b.removeFromRight (120)); b.removeFromRight (6); match.setBounds (b.removeFromRight (112)); b.removeFromRight (12); up.setBounds (b.removeFromRight (28)); noteBox = b.removeFromRight (92); down.setBounds (b.removeFromRight (28)); }
    else if (sel < 5) { auto b = bar; put (b, load, 58, 12); put (b, rWholeB, 60, 4); put (b, rClickB, 54, 4); put (b, rBodyB, 54, 4); put (b, rTailB, 48, 12); put (b, line, 74, 4); put (b, tune, 54, 4); put (b, flip, 48, 4); put (b, copy, 92); clear.setBounds (b.removeFromRight (76)); b.removeFromRight (6); follow.setBounds (b.removeFromRight (110)); }
    feelBox = bottom.removeFromLeft (juce::jlimit (320, 460, getWidth() * 36 / 100)); bottom.removeFromLeft (8); playBox = bottom; { auto f = feelBox.reduced (8, 0).withTrimmedTop (22).withTrimmedBottom (6); const int w = f.getWidth() / 6; for (auto* k : feel) k->setBounds (f.removeFromLeft (w)); }
    
   #ifdef CRATE_EMBEDDED
    for (auto* b : { &follows, &poly, &gate }) b->setVisible (false); live[3]->setVisible (false);      // the kit decides these
   #endif
    auto q = playBox.reduced (8, 0).withTrimmedRight (14); auto head = q.removeFromTop (26).withTrimmedTop (4).withTrimmedLeft (44); put (head, follows, 96); put (head, poly, 70); put (head, gate, 124); q.removeFromBottom (6); auto lk = q.removeFromLeft (std::min (280, q.getWidth() / 2)); const int w = lk.getWidth() / 5; for (auto* k : live) k->setBounds (lk.removeFromLeft (w)); q.removeFromLeft (8); keys.setBounds (q.withTrimmedTop (4));
}
bool Editor::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::spaceKey) { proc.audition(); return true; } if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)) { proc.undo(); refresh(); return true; } if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0)) { proc.redo(); refresh(); return true; }
    if ((k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) && sel >= 1 && sel <= kLayers && proc.patch.layer[sel - 1].used()) { clear.triggerClick(); return true; } return false;
}

// ---- menus and files --------------------------------------------------------------------------------------------
void Editor::presetMenu()
{
    juce::PopupMenu m; const auto& ps = presets (kSnare); juce::String g; juce::PopupMenu sub; auto flush = [&] { if (g.isNotEmpty()) m.addSubMenu (g, sub); sub = {}; };
    for (int i = 0; i < (int) ps.size(); ++i) { if (ps[(size_t) i].group != g) { flush(); g = ps[(size_t) i].group; } sub.addItem (i + 1, ps[(size_t) i].name, true, proc.presetIndex == i); } flush();
    const auto us = proc.userPresets(); juce::PopupMenu u; for (int i = 0; i < us.size(); ++i) u.addItem (5000 + i, us[i].getFileNameWithoutExtension(), true, proc.userPreset == us[i].getFileNameWithoutExtension()); m.addSeparator(); m.addSubMenu ("Your presets", u, ! us.isEmpty()); m.addItem (4999, "Open the presets folder");
    juce::Component::SafePointer<Editor> s (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (preset), [s, us] (int r) { if (s == nullptr || r <= 0) return; if (r == 4999) { s->proc.userFolder().createDirectory(); s->proc.userFolder().revealToUser(); return; } if (r >= 5000) { if (! s->proc.openPreset (us[r - 5000])) s->say ("Couldn't open that preset"); } else s->proc.usePreset (r - 1); s->refresh(); });
}
void Editor::save()
{
    ask = std::make_unique<juce::AlertWindow> ("Save preset", "Your samples are saved inside it.", juce::MessageBoxIconType::NoIcon, this); ask->addTextEditor ("name", proc.patch.name); ask->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey)); ask->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<Editor> s (this); ask->enterModalState (true, juce::ModalCallbackFunction::create ([s] (int r) { if (s == nullptr) return; const auto n = s->ask->getTextEditorContents ("name"); s->ask->setVisible (false); if (r == 1) { const auto f = s->proc.savePreset (n); s->say (f.existsAsFile() ? "Saved " + f.getFileNameWithoutExtension() : juce::String ("Couldn't save the preset")); s->refresh(); } }));
}
void Editor::clickMenu()
{
    juce::PopupMenu m; const int id = kSnare ? (int) pkit::sSnapType : (int) pkit::kClickType; for (int i = 0; i < 4; ++i) m.addItem (i + 1, pkit::clickName (i), true, (int) proc.patch.design.p[id] == i);
    juce::Component::SafePointer<Editor> s (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (click), [s, id] (int r) { if (s == nullptr || r <= 0) return; s->proc.mark(); s->proc.patch.design.p[id] = (float) (r - 1); s->changed (true); });
}
void Editor::layerMenu (int k, juce::Component* at)
{
    select (k + 1); juce::PopupMenu m, b; m.addItem (1, "Choose a sample..."); const auto now = proc.patch.layer[k].path; const auto& ex = extras(); juce::PopupMenu st; for (int i = 0; i < (int) ex.size(); ++i) if (kSnare ? ex[(size_t) i].snare : ex[(size_t) i].kick) (ex[(size_t) i].flavour > 0 ? st : b).addItem (100 + i, ex[(size_t) i].name, true, now == "builtin:" + ex[(size_t) i].name); m.addSubMenu (kSnare ? "Studio snares" : "Studio kicks", st); m.addSubMenu ("Extra layers", b);
    if (proc.patch.layer[k].used()) { m.addSeparator(); m.addItem (2, "Show the file", juce::File::isAbsolutePath (now)); m.addItem (3, "Remove"); }
    juce::Component::SafePointer<Editor> s (this); auto o = juce::PopupMenu::Options(); m.showMenuAsync (at != nullptr ? o.withTargetComponent (at) : o.withMousePosition(), [s, k, now] (int r) {
        if (s == nullptr || r <= 0) return; if (r == 1) s->choose (k); else if (r == 2) juce::File (now).revealToUser(); else if (r == 3) { s->proc.mark(); s->proc.patch.layer[k].clear(); s->changed (true); }
        else if (r >= 100) { const juce::String n (extras()[(size_t) (r - 100)].name); s->proc.mark(); auto& l = s->proc.patch.layer[k]; const bool had = l.used(); l.setAudio (makeExtra (n), kRate, n, "builtin:" + n, had); if (! had) { l.p[lLevel] = -6; lineUp (s->proc.patch, k); } s->changed (true); } });
}
void Editor::choose (int k)
{
    auto from = lastFolder(); const auto now = proc.patch.layer[k].path; if (juce::File::isAbsolutePath (now) && juce::File (now).existsAsFile()) from = juce::File (now);
    chooser = std::make_unique<juce::FileChooser> ("Pick a sample for this layer", from, juce::String ("*.") + juce::String (audioTypes).replace (";", ";*.")); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, k] (const juce::FileChooser& c) { const auto f = c.getResult(); if (f != juce::File()) loadFile (k + 1, f); });
}
void Editor::loadFile (int tile, const juce::File& f)
{
    lastFolder() = f.getParentDirectory(); if (tile == 0) { if (proc.matchFrom (f)) say ("The designer now follows " + f.getFileNameWithoutExtension()); else say ("Couldn't read " + f.getFileName()); select (0); return; }
    if (! proc.loadInto (tile - 1, f, true)) say ("Couldn't read " + f.getFileName()); select (tile);
}
int Editor::tileAt (juce::Point<int> p) const { for (int i = 0; i < 5; ++i) if (tiles[i]->getBounds().expanded (3).contains (p)) return i; return -1; }
bool Editor::isInterestedInFileDrag (const juce::StringArray& a) { for (auto& f : a) if (juce::File (f).hasFileExtension (audioTypes) || f.endsWithIgnoreCase (".cratedrum")) return true; return false; }
void Editor::fileDragMove (const juce::StringArray&, int x, int y) { const int t = tileAt ({ x, y }); if (t != dropTile) { dropTile = t; for (int i = 0; i < 6; ++i) { tiles[i]->over = i == t; tiles[i]->repaint(); } } }
void Editor::fileDragExit (const juce::StringArray&) { dropTile = -1; for (auto* t : tiles) { t->over = false; t->repaint(); } }
void Editor::filesDropped (const juce::StringArray& a, int x, int y)
{
    int t = tileAt ({ x, y }); fileDragExit (a); if (t < 0 && plot.getBounds().contains (x, y) && sel >= 1 && sel <= kLayers) t = sel;
    for (auto& s : a)
    {
        const juce::File f (s); if (f.hasFileExtension ("cratedrum")) { proc.openPreset (f); refresh(); return; } if (! f.hasFileExtension (audioTypes)) continue;
        if (t < 0) for (int k = 0; k < kLayers && t < 0; ++k) if (! proc.patch.layer[k].used()) t = k + 1; if (t < 0) { say ("All four layers are full. Drop it on the one to replace"); return; } loadFile (t, f); t = -1;
    }
}
} // namespace drum
