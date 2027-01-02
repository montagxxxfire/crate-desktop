// Crate Score - one part of a score up close: its notes on a grid, and a list of every part in every score to swap it for
#pragma once
#include "PluginEditor.h"
#include "../Perform/NotesUi.h"
#include "PresetMenu.h"

namespace cs
{
struct NoteCanvas : perf::Canvas
{
    juce::Graphics* g = nullptr; static juce::Colour c (perf::Col x) { return juce::Colour ((juce::uint8) (x >> 24), (juce::uint8) (x >> 16), (juce::uint8) (x >> 8), (juce::uint8) x); }
    void rect (float x, float y, float w, float h, float r, perf::Col k) override { if (w <= 0 || h <= 0) return; g->setColour (c (k)); if (r > 0.5f) g->fillRoundedRectangle (x, y, w, h, juce::jmin (r, w / 2, h / 2)); else g->fillRect (x, y, w, h); } void frame (float x, float y, float w, float h, float r, float lw, perf::Col k) override { g->setColour (c (k)); g->drawRoundedRectangle (x, y, w, h, r, lw); }
    void poly (const float* v, int n, bool fill, float lw, perf::Col a, perf::Col, float, float, float, float) override { juce::Path p; p.startNewSubPath (v[0], v[1]); for (int i = 1; i < n; ++i) p.lineTo (v[2 * i], v[2 * i + 1]); g->setColour (c (a)); if (fill) { p.closeSubPath(); g->fillPath (p); } else g->strokePath (p, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    void arc (float x, float y, float r, float a, float b, float lw, perf::Col k) override { juce::Path p; p.addCentredArc (x, y, r, r, 0, juce::jmin (a, b), juce::jmax (a, b), true); g->setColour (c (k)); g->strokePath (p, juce::PathStrokeType (lw)); } void dot (float x, float y, float r, perf::Col k) override { g->setColour (c (k)); g->fillEllipse (x - r, y - r, 2 * r, 2 * r); }
    void text (const char* s, float x, float y, float w, int al, float size, int bold, perf::Col k) override { g->setColour (c (k)); g->setFont (font (size * 1.08f, bold != 0)); g->drawText (juce::String::fromUTF8 (s), juce::Rectangle<float> (x, y - size, w + 1, size * 2), al < 0 ? juce::Justification::centredLeft : al ? juce::Justification::centredRight : juce::Justification::centred, true); }
    void clip (float x, float y, float w, float h) override { g->saveState(); g->reduceClipRegion (juce::Rectangle<float> (x, y, w, h).toNearestInt()); } void unclip() override { g->restoreState(); }
};

// every part of every score
struct PartShelf
{
    struct It { std::string name, hint, sound, when; juce::String src; int fam; unsigned tags; std::vector<std::array<float, 3>> pic; }; std::vector<It> L; std::set<juce::String> favs; juce::File favFile; std::function<void (const juce::String&)> pick; juce::String now; NoteCanvas* cv = nullptr;
    void fill (const Model& m, const juce::File& dir)
    {
        favFile = dir.getChildFile ("part-favorites.txt"); juce::StringArray f; f.addLines (favFile.loadFileAsString()); for (auto& x : f) if (x.isNotEmpty()) favs.insert (x); Chord ch; ch.q = 'm';
        for (auto& s : m.lib.scores) for (auto& p : s.parts)
        {
            It t; t.name = p.nm.toStdString(); t.hint = ("From " + s.n + ", " + s.cat + ". " + s.mood).toStdString(); t.src = s.n + "|" + juce::String (p.i); t.sound = sounds().label (p.ins).toStdString(); t.fam = insInfo (p.ins).family; static const char* S[4] = { "intro", "main A", "main B", "outro" }; juce::StringArray w; for (int k = 0; k < 4; ++k) if (! p.pat[k].empty()) w.add (S[k]); t.when = (w.joinIntoString (", ")).toStdString();
            { int same = 0; for (auto& z : m.lib.scores) for (auto& w2 : z.parts) same += w2.nm == p.nm; if (same > 1) t.name = (p.nm + ", " + s.n).toStdString(); }
            const int sec = ! p.pat[1].empty() ? 1 : ! p.pat[2].empty() ? 2 : 0; const int n = juce::jmax (32, rollBars (p.pat[sec]) * 16); Hit h; float notes = 0, len = 0, per = 0; for (int k = 0; k < n; ++k) if (stepHit (p, sec, k, ch, 0, 9, false, h)) { ++per; for (int j = 0; j < h.n; ++j) { const float l = h.own ? h.l[j] : (float) h.len; t.pic.push_back ({ ((float) k + (h.own ? h.at[j] : 0)) / (float) n, l / (float) n, (float) h.p[j] }); ++notes; len += l; } }
            const float a = notes > 0 ? len / notes : 0, d = per / (float) n * 16; t.tags = (p.lo < 48 ? 1u : 0) | (p.lo >= 62 ? 2u : 0) | (d >= 6 ? 4u : 0) | (a >= 8 ? 8u : 0) | (notes > per * 1.8f ? 16u : 0) | (rollBars (p.pat[sec]) >= 4 ? 32u : 0); L.push_back (std::move (t));
        }
    }
    static int famOf (int g) { static const int F[] = { Strings, Winds, BrassF, ChoirF, Keys, Synths }; return F[g]; }
    int mCount() const { return (int) L.size(); } const char* mName (int i) const { return L[(size_t) i].name.c_str(); } const char* mHint (int i) const { return L[(size_t) i].hint.c_str(); } int mGroup (int i) const { for (int g = 0; g < 6; ++g) if (famOf (g) == L[(size_t) i].fam) return g; return 5; } int mGroups() const { return 6; } const char* mGroupName (int g) const { static const char* n[] = { "Strings", "Winds and bells", "Brass", "Choir", "Keys", "Synths and bass" }; return n[g]; }
    bool mMine (int) const { return false; } void mForget (int) {} bool mFav (int i) const { return favs.count (L[(size_t) i].src) > 0; } void mSetFav (int i, bool on) { if (on) favs.insert (L[(size_t) i].src); else favs.erase (L[(size_t) i].src); juce::StringArray a; for (auto& x : favs) a.add (x); favFile.getParentDirectory().createDirectory(); favFile.replaceWithText (a.joinIntoString ("\n")); }
    int mTags() const { return 6; } const char* mTagName (int k) const { static const char* n[] = { "Low", "High", "Busy", "Long notes", "Chords", "Melodies" }; return n[k]; } bool mTagged (int i, int k) const { return (L[(size_t) i].tags >> k) & 1; }
    int mCurrent() const { for (int i = 0; i < (int) L.size(); ++i) if (L[(size_t) i].src == now) return i; return -1; } void mLoad (int i) { now = L[(size_t) i].src; if (pick) pick (now); }
    void mArt (int i, float x, float y, float w, float h, perf::Col k, bool big) { float lo = 127, hi = 0; auto& P = L[(size_t) i].pic; for (auto& p : P) { lo = juce::jmin (lo, p[2]); hi = juce::jmax (hi, p[2]); } const float n = juce::jmax (big ? 14.0f : 9.0f, hi - lo + 1), q = h / n, mid = (n - (hi - lo + 1)) / 2; for (auto& p : P) cv->rect (x + p[0] * w, y + (hi - p[2] + mid) * q, juce::jmax (big ? 2.0f : 1.4f, p[1] * w - (big ? 1.0f : 0.5f)), juce::jmax (big ? 2.6f : 1.5f, q - 0.5f), big ? 1.0f : 0, k); }
    bool mFact (int i, int k, const char*& title, char* o) const { auto& x = L[(size_t) i]; if (k == 0) { title = "Sound"; menu::add (x.sound.c_str(), o); return true; } if (k == 1) { title = "Plays in"; menu::add (x.when.c_str(), o); return true; } return false; }
};

class PartDesk : public juce::Component, public notes::Host, public juce::FileDragAndDropTarget
{
public:
    explicit PartDesk (Editor& e) : ed (e), list (shelf) { setVisible (false); setOpaque (true); shelf.cv = &cv; shelf.fill (ed.m(), ed.proc.shared->file.getParentDirectory()); shelf.pick = [this] (const juce::String& s) { ed.edit ([&] (Model& m) { if (adding) { part = m.addPart (s); adding = false; if (part < 0) part = 0; } else m.swapPart (part, s); }); ed.say (ed.m().parts()[(size_t) part].nm + " is in. Press Done, or Edit its notes"); if (! ed.proc.running() && ! ed.proc.hostRolling()) ed.proc.play(); }; }
    bool open() const { return isVisible(); } bool choosing() const { return isVisible() && pick; }
    void notesFor (int i) { if (! isVisible()) { was = ed.m().write; } part = i; pick = false; adding = false; setVisible (true); toFront (false); if (! ed.m().write) ed.edit ([] (Model& m) { m.write = true; }); load (true); }
    void swap (int i) { if (! isVisible()) was = ed.m().write; part = i; adding = i < 0; if (adding) part = 0; pick = true; const auto& M = ed.m(); auto it = M.mods.find (M.score); shelf.now = adding ? juce::String() : M.score + "|" + juce::String (i); if (! adding && it != M.mods.end()) { auto q = it->second.find (i); if (q != it->second.end() && q->second.src.isNotEmpty()) shelf.now = q->second.src; } list.open(); if (adding) list.group = -1; setVisible (true); toFront (false); repaint(); }
    void close() { pick = false; setVisible (false); if (ed.m().write != was) ed.edit ([this] (Model& m) { m.write = was; }); else ed.changed (false); }
    // what's on the grid comes from the music
    void load (bool fit)
    {
        auto& m = ed.m(); const auto P = m.parts(); if (P.empty()) { close(); return; } part = juce::jlimit (0, (int) P.size() - 1, part); const int sec = (int) ed.proc.par ("sec"); const auto& p = P[(size_t) part]; const auto x = m.notesOf (part, sec); ui.clear(); for (auto& n : x.n) ui.add (n.s, n.l, n.p, n.v); ui.sec = sec; ui.bars = x.bars; ui.mine = x.mine; ui.drums = p.perc; ui.scale = m.maj ? 0xab5 : 0x5ad; ui.tonic = m.key; const auto col = familyColour (insInfo (p.ins).family); ui.col = ((perf::Col) col.getRed() << 24) | ((perf::Col) col.getGreen() << 16) | ((perf::Col) col.getBlue() << 8) | 255u;
        p.nm.copyToUTF8 (ui.title, sizeof (ui.title)); (sounds().label (p.ins) + "  in  " + m.score).copyToUTF8 (ui.from, sizeof (ui.from)); for (int b = 0; b < x.bars && b < 8; ++b) { m.chordName (x.chords[(size_t) b]).copyToUTF8 (ui.chord[b], sizeof (ui.chord[b])); ui.chordBits[b] = roll::chordMask (m.key + x.chords[(size_t) b].d, chordBits (x.chords[(size_t) b])); }
        for (auto& q : P) if (q.i != part && ! q.off && ! q.perc) for (auto& n : m.notesOf (q.i, sec, x.bars).n) ui.addGhost (n.s, n.l, n.p, q.i); if (fit) ui.fit(); sig = { part, sec, m.key, m.maj }; repaint();
    }
    void tick()
    {
        if (! isVisible()) return; if (pick) { if (list.searching) repaint(); return; } const int sec = (int) ed.proc.par ("sec"); if (std::make_tuple (part, sec, ed.m().key, ed.m().maj) != sig) load (true); const bool r = ed.proc.running(); float h = -1; if (r) { const double b = ed.proc.beatNow.load() * 4, n = ui.bars * 16; h = (float) (b - std::floor (b / n) * n); } if (r != ui.playing || std::abs (h - ui.head) > 0.01f) { ui.playing = r; ui.head = h; repaint(); }
    }
    bool readMidi (const juce::File& f)
    {
        juce::FileInputStream in (f); juce::MidiFile mf; if (! in.openedOk() || ! mf.readFrom (in, true) || mf.getTimeFormat() <= 0) { ed.say ("That file couldn't be read as MIDI"); return false; } const double tk = mf.getTimeFormat() / 4.0; std::vector<notes::Note> N; double a = 1e9, z = 0;
        for (int t = 0; t < mf.getNumTracks(); ++t) for (auto* e : *mf.getTrack (t)) if (e->message.isNoteOn() && e->message.getChannel() != 10) { const double s = e->message.getTimeStamp() / tk, l = e->noteOffObject != nullptr ? e->noteOffObject->message.getTimeStamp() / tk - s : 1; N.push_back ({ (float) s, (float) juce::jmax (0.2, l), (short) e->message.getNoteNumber(), (short) e->message.getVelocity(), false }); a = juce::jmin (a, s); z = juce::jmax (z, s + l); }
        if (N.empty()) { ed.say ("There are no notes in that file"); return false; } const double at = std::floor (a / 16 + 0.01) * 16; const int bars = juce::jlimit (1, 128, (int) std::ceil ((z - at) / 16 - 0.05)); const int B = bars <= 1 ? 1 : bars <= 2 ? 2 : bars <= 4 ? 4 : 8; Model::Shown x; x.bars = B; x.chords = ed.m().over (B); for (auto& n : N) { const float s = n.s - (float) at; if (s < (float) (B * 16) && x.n.size() < 700) x.n.push_back ({ s, n.l, n.p, n.v }); }
        const int sec = (int) ed.proc.par ("sec"); ed.edit ([&] (Model& m) { m.setNotes (part, sec, x); }); load (true); ed.say (f.getFileNameWithoutExtension() + " is in " + juce::String (secName (sec)) + (bars > 8 ? ". A part holds 8 bars, so the rest was left out" : "")); return true;
    }
    bool keys (const juce::KeyPress& k)
    {
        const bool cmd = k.getModifiers().isCommandDown(); const int c = k.getKeyCode(); if (pick) { if (cmd && (c == 'F' || c == 'f')) { list.key (6); repaint(); return true; } if (k == juce::KeyPress::escapeKey) { if (list.searching || list.typedN) list.key (27); else done(); repaint(); return true; } if (list.searching) { if (k == juce::KeyPress::backspaceKey) list.key (8); else if (k == juce::KeyPress::returnKey) list.key (13); else if (k.getTextCharacter() >= 32 && k.getTextCharacter() < 127) list.key (k.getTextCharacter()); repaint(); return true; } if (c == juce::KeyPress::downKey || c == juce::KeyPress::upKey) { const int i = list.step (c == juce::KeyPress::downKey ? 1 : -1); if (i >= 0) shelf.mLoad (i); repaint(); return true; } return false; }
        int q = 0; if (k == juce::KeyPress::escapeKey) { close(); return true; } if (c == juce::KeyPress::deleteKey || c == juce::KeyPress::backspaceKey) q = 8; else if (cmd && (c == 'A' || c == 'a')) q = 1; else if (cmd && (c == 'D' || c == 'd')) q = 4; else if (cmd && (c == 'Z' || c == 'z')) q = 26; else if (c == juce::KeyPress::leftKey) q = 37; else if (c == juce::KeyPress::upKey) q = 38; else if (c == juce::KeyPress::rightKey) q = 39; else if (c == juce::KeyPress::downKey) q = 40; if (q == 0) return false; const bool r = ui.key (q, k.getModifiers().isShiftDown()); repaint(); return r;
    }
    // the grid talks back
    void changed() override { Model::Shown x; x.bars = ui.bars; x.chords = ed.m().over (ui.bars); for (int i = 0; i < ui.N; ++i) x.n.push_back ({ ui.n[i].s, ui.n[i].l, ui.n[i].p, ui.n[i].v }); const int sec = ui.sec; ed.edit ([&] (Model& m) { m.setNotes (part, sec, x); }); repaint(); }
    void hear (int p, int v) override { const auto P = ed.m().parts(); if (part >= (int) P.size() || ed.proc.running()) return; Processor::Touch t; t.kind = 1; t.ins = P[(size_t) part].ins; t.note = p; t.vel = (float) v / 127; t.secs = 0.5; ed.proc.touch (t); } void say (const char* s) override { ed.say (juce::String::fromUTF8 (s)); }
    void cmd (notes::Cmd c, int a) override
    {
        const int n = (int) ed.m().parts().size(); if (c == notes::Done) { close(); return; } if (c == notes::Prev || c == notes::Next) { part = (part + (c == notes::Next ? 1 : n - 1)) % n; load (true); return; } if (c == notes::Section) { ed.proc.setParam ("sec", (float) a); load (true); return; }
        if (c == notes::Bars) { auto x = ed.m().notesOf (part, ui.sec, a); ed.edit ([&] (Model& m) { m.setNotes (part, ui.sec, x); }); load (false); return; } if (c == notes::AsWritten) { ed.edit ([&] (Model& m) { m.mod (part).rl[ui.sec].clear(); }); load (true); ed.say ("Back to the notes as written"); return; }
        if (c == notes::Play) { ed.proc.running() ? ed.proc.stop() : ed.proc.play(); return; } if (c == notes::Swap) { swap (part); return; }
        if (c == notes::Import) { chooser = std::make_unique<juce::FileChooser> ("Choose a MIDI file", juce::File(), "*.mid;*.midi"); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& f) { if (f.getResult().existsAsFile()) readMidi (f.getResult()); }); }
    }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return ! pick && f.size() == 1 && (f[0].endsWithIgnoreCase (".mid") || f[0].endsWithIgnoreCase (".midi")); } void filesDropped (const juce::StringArray& f, int, int) override { readMidi (juce::File (f[0])); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (look::bg); g.addTransform (juce::AffineTransform::scale (k())); cv.g = &g; if (! pick) { ui.tall ((float) getHeight() / k()); ui.draw (cv, 0); return; }
        const float w = notes::Ui::W, h = (float) getHeight() / k(); static const menu::Look L { 0x1a1726ff, 0x26223aff, 0x3d3658ff, 0xf3f0faff, 0xa7a0bfff, 0xffb86bff, 0x1a1219ff, 0x322d4aff }; list.draw (cv, L, 0, 46, w, h - 46, at.x, at.y, (float) (juce::Time::getMillisecondCounter() % 100000) / 1000.0f);
        cv.text (adding ? "Add a part from any score" : "Swap for a part from any score", 6, 21, 600, -1, 18, 1, 0xf3f0faff); bar = { w - 92, 5, 92, 32 }; cv.rect (bar.getX(), bar.getY(), bar.getWidth(), bar.getHeight(), 7, 0xff5d73ff); cv.text ("Done", bar.getX(), 21, bar.getWidth(), 0, 13, 1, 0xffffffff); edit = { w - 206, 5, 106, 32 }; if (! adding) { cv.rect (edit.getX(), edit.getY(), edit.getWidth(), edit.getHeight(), 7, 0x2c2840ff); cv.text ("Edit its notes", edit.getX(), 21, edit.getWidth(), 0, 13, 1, 0xf3f0faff); }
    }
    void mouseMove (const juce::MouseEvent& e) override { at = e.position / k(); if (! pick) { ui.hover (at.x, at.y); static const juce::MouseCursor::StandardCursorType C[] = { juce::MouseCursor::NormalCursor, juce::MouseCursor::PointingHandCursor, juce::MouseCursor::CrosshairCursor, juce::MouseCursor::LeftRightResizeCursor, juce::MouseCursor::DraggingHandCursor }; setMouseCursor (C[ui.cursor (at.x, at.y)]); } else setMouseCursor (juce::MouseCursor::NormalCursor); repaint(); } void mouseExit (const juce::MouseEvent&) override { at = { -1, -1 }; ui.hover (-1, -1); repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { at = e.position / k(); ed.grabKeyboardFocus(); if (pick) { if (bar.contains (at)) { done(); return; } if (! adding && edit.contains (at)) { notesFor (part); return; } list.click (at.x, at.y); } else ui.down (at.x, at.y, (e.mods.isShiftDown() ? 1 : 0) | (e.mods.isAltDown() ? 2 : 0) | (e.mods.isPopupMenu() ? 4 : 0) | (e.mods.isCommandDown() ? 8 : 0), e.getNumberOfClicks()); repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override { at = e.position / k(); if (! pick) { ui.move (at.x, at.y, e.mods.isAltDown() ? 2 : 0); repaint(); } } void mouseUp (const juce::MouseEvent&) override { if (! pick && isVisible()) { ui.up (at.x, at.y); repaint(); } }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { const auto p = e.position / k(); if (pick) list.wheel (w.deltaY * 260); else ui.wheel (p.x, p.y, w.deltaY * 60, e.mods.isCommandDown()); repaint(); }
    Editor& ed; notes::Ui ui { *this }; PartShelf shelf; menu::Menu<PartShelf> list; int part = 0; bool pick = false, adding = false, was = false;
private:
    void done() { if (adding) { adding = false; } close(); } float k() const { return (float) juce::jmax (1, getWidth()) / notes::Ui::W; }
    NoteCanvas cv; juce::Point<float> at { -1, -1 }; juce::Rectangle<float> bar, edit; std::tuple<int, int, int, bool> sig; std::unique_ptr<juce::FileChooser> chooser;
};
} // namespace cs
