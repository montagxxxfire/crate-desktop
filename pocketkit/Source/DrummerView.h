// PocketKit - the acoustic drummer's page. Choose how they play, the kit and the recording along the top; click a drum in the
// picture to change it; the five knobs underneath are the performance. Every stroke is on the Notes side, for when you want it.
#pragma once
#include "Look.h"
#include "PluginProcessor.h"
#include "GrooveMenu.h"

namespace pkit
{
// a choice with its name in plain sight: arrows step through, the name opens the list
class Stepper : public juce::Component, public juce::SettableTooltipClient
{
public:
    Stepper (const juce::String& c, juce::Colour col) : caption (c), colour (col) { setTitle (c); }
    juce::String caption; juce::Colour colour; juce::StringArray names, about; int value = -1; std::function<void (int)> onPick, onStep; std::function<void()> onOpen; juce::String shown; std::function<juce::String (int)> groupOf;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f); g.setColour (look::deep); g.fillRoundedRectangle (r, 9); g.setColour (isMouseOver (true) ? look::line2.brighter (0.25f) : look::line2); g.drawRoundedRectangle (r, 9, 1);
        for (int d : { -1, 1 }) { const auto a = arrow (d); const auto c = a.getCentre(); g.setColour (hot == d ? look::ink : look::lilac); juce::Path p; p.startNewSubPath (c.x - 3.0f * (float) d, c.y - 5.5f); p.lineTo (c.x + 3.0f * (float) d, c.y); p.lineTo (c.x - 3.0f * (float) d, c.y + 5.5f); g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        auto t = getLocalBounds().reduced (30, 5); g.setColour (colour); g.setFont (font (10.5f, true)); g.drawText (caption, t.removeFromTop (13), juce::Justification::centred, false);
        g.setColour (value >= 0 || shown.isNotEmpty() ? look::ink : look::muted); g.setFont (font (14, true)); g.drawFittedText (shown.isNotEmpty() ? shown : value >= 0 && value < names.size() ? names[value] : juce::String ("Choose"), t, juce::Justification::centred, 1, 0.85f);
    }
    void mouseMove (const juce::MouseEvent& e) override { const int h = arrow (-1).contains (e.position) ? -1 : arrow (1).contains (e.position) ? 1 : 0; if (h != hot) { hot = h; repaint(); } }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hot = 0; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int n = names.size(); if (! isEnabled()) return; const int d = arrow (-1).contains (e.position) ? -1 : arrow (1).contains (e.position) ? 1 : 0; if (d != 0 && onStep) { onStep (d); return; } if (d == 0 && onOpen) { onOpen(); return; } if (n == 0) return;
        if (d != 0) { if (onPick) onPick (value < 0 ? 0 : (value + d + n) % n); return; }
        juce::PopupMenu m; if (groupOf) { juce::String was; juce::PopupMenu sub; bool tick = false; std::vector<std::pair<juce::String, int>> o; for (int i = 0; i < n; ++i) o.push_back ({ groupOf (i), i }); juce::StringArray gs; for (auto& x : o) gs.addIfNotAlreadyThere (x.first); for (auto& gn : gs) { juce::PopupMenu q; tick = false; for (auto& x : o) if (x.first == gn) { q.addItem (x.second + 1, names[x.second] + "   " + about[x.second], true, x.second == value); tick = tick || x.second == value; } m.addSubMenu (gn, q, true, nullptr, tick); } } else for (int i = 0; i < n; ++i) m.addItem (i + 1, names[i] + (about[i].isNotEmpty() ? "   " + about[i] : juce::String()), true, i == value);
        juce::Component::SafePointer<Stepper> sp (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp] (int r) { if (sp != nullptr && r > 0 && sp->onPick) sp->onPick (r - 1); });
    }
private:
    juce::Rectangle<float> arrow (int d) const { const auto r = getLocalBounds().toFloat(); return d < 0 ? r.withWidth (30) : r.withLeft (r.getRight() - 30); }
    int hot = 0;
};

// the kit, seen from the front. Click a drum to choose it; each lights up as it's played
class KitPicture : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum Group { gKick, gSnare, gHats, gToms, gCymbals, kNumGroups };
    static const char* groupName (int g) { static const char* n[] = { "Kick", "Snare", "Hi-hats", "Toms", "Ride and crash" }; return n[juce::jlimit (0, kNumGroups - 1, g)]; }
    static juce::Colour groupColour (int g) { static const juce::uint32 c[] = { 0xffff5a4e, 0xffffa03a, 0xff7ddc6a, 0xff46a8ff, 0xff62d3f5 }; return juce::Colour (c[juce::jlimit (0, kNumGroups - 1, g)]); }
    int chosen = gSnare; bool lit = true; float glow[kNumLanes] {}; std::function<void (int, int)> onPick, onMenu; int kept = 0;      // group, lane
    void decay() { for (auto& x : glow) x = std::max (0.0f, x - 0.13f); }
    void paint (juce::Graphics& g) override
    {
        const auto f = frame(); { juce::ColourGradient c (juce::Colour (0xff1a1726), f.getCentreX(), f.getBottom() - f.getHeight() * 0.25f, look::deep, f.getCentreX(), f.getY() - 20, true); g.setGradientFill (c); g.fillRoundedRectangle (getLocalBounds().toFloat(), 10); }
        const float u = f.getHeight(); auto X = [&] (float x) { return f.getCentreX() + x * u; }; auto Y = [&] (float y) { return f.getY() + y * u; };
        // stands first, then back to front
        g.setColour (juce::Colour (0xff3a3650)); auto stand = [&] (float x, float y0, float y1, float foot) { g.drawLine (X (x), Y (y0), X (x), Y (y1), 1.6f); g.drawLine (X (x), Y (y1 - 0.06f), X (x - foot), Y (y1 + 0.03f), 1.3f); g.drawLine (X (x), Y (y1 - 0.06f), X (x + foot), Y (y1 + 0.03f), 1.3f); };
        stand (-0.83f, 0.36f, 0.93f, 0.09f); stand (-0.60f, 0.14f, 0.5f, 0); stand (0.66f, 0.18f, 0.5f, 0); stand (-0.52f, 0.7f, 0.93f, 0.1f);
        cymbal (g, lnCrash, { X (-0.60f), Y (0.14f) }, u * 0.27f, -0.16f); cymbal (g, lnRide, { X (0.68f), Y (0.2f) }, u * 0.31f, 0.17f);
        shell (g, lnTomHi, { X (-0.215f), Y (0.24f) }, u * 0.175f, u * 0.15f, -0.07f); shell (g, lnTomMid, { X (0.215f), Y (0.24f) }, u * 0.195f, u * 0.16f, 0.07f);
        kick (g, { X (0), Y (0.67f) }, u * 0.285f);
        shell (g, lnTomLo, { X (0.60f), Y (0.56f) }, u * 0.235f, u * 0.3f, 0); g.setColour (juce::Colour (0xff3a3650)); g.drawLine (X (0.385f), Y (0.62f), X (0.375f), Y (0.96f), 1.6f); g.drawLine (X (0.815f), Y (0.62f), X (0.825f), Y (0.96f), 1.6f);
        shell (g, lnSnare, { X (-0.52f), Y (0.58f) }, u * 0.2f, u * 0.1f, 0);
        cymbal (g, lnHat, { X (-0.83f), Y (0.385f) }, u * 0.19f, 0.02f); cymbal (g, lnOpen, { X (-0.83f), Y (0.355f) }, u * 0.19f, -0.03f);
        g.setFont (font (11, true)); auto tag = [&] (int group, const char* n, float x, float y) { const bool on = group == chosen; g.setColour (on ? groupColour (group) : over == group ? look::ink : look::muted); g.drawText (n, juce::Rectangle<float> (100, 14).withCentre ({ X (x), Y (y) }), juce::Justification::centred, false); };
        tag (gHats, "Hi-hats", -1.0f, 0.475f); tag (gCymbals, "Crash", -0.60f, 0.045f); tag (gToms, "High tom", -0.215f, 0.045f); tag (gToms, "Mid tom", 0.215f, 0.045f); tag (gCymbals, "Ride", 0.68f, 0.07f); tag (gSnare, "Snare", -0.52f, 0.76f); tag (gToms, "Floor tom", 0.60f, 0.72f); tag (gKick, "Kick", 0, 0.67f);
        for (int q = 0; q < 4; ++q) if ((kept >> q) & 1) { static const float at[4][2] = { { 0, 0.76f }, { -0.52f, 0.84f }, { -1.0f, 0.55f }, { 0.60f, 0.80f } }; lock (g, { X (at[q][0]), Y (at[q][1]) }); }
    }
    static void lock (juce::Graphics& g, juce::Point<float> c) { g.setColour (look::gold); g.fillRoundedRectangle (c.x - 5, c.y - 1, 10, 8, 2); juce::Path p; p.addCentredArc (c.x, c.y - 1, 3.4f, 4.2f, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true); g.strokePath (p, juce::PathStrokeType (1.7f)); }
    void mouseMove (const juce::MouseEvent& e) override { int l = -1; const int o = at (e.position, l); setMouseCursor (o >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); if (o != over) { over = o; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { int l = -1; const int o = at (e.position, l); if (o < 0) return; if (e.mods.isPopupMenu() && onMenu) { chosen = o; onMenu (o, l); repaint(); return; } chosen = o; glow[l] = 1; if (onPick) onPick (o, l); repaint(); }
    juce::Point<float> where (int lane) const { const auto f = frame(); const float u = f.getHeight(); auto P = [&] (float x, float y) { return juce::Point<float> (f.getCentreX() + x * u, f.getY() + y * u); }; switch (lane) { case lnKick: return P (0, 0.67f); case lnSnare: return P (-0.52f, 0.6f); case lnHat: return P (-0.83f, 0.38f); case lnTomHi: return P (-0.215f, 0.25f); case lnTomMid: return P (0.215f, 0.25f); case lnTomLo: return P (0.6f, 0.65f); case lnCrash: return P (-0.6f, 0.14f); default: return P (0.68f, 0.2f); } }
private:
    int over = -1;
    juce::Rectangle<float> frame() const { auto r = getLocalBounds().toFloat().reduced (10, 6); const float h = std::min (r.getHeight(), r.getWidth() / 2.12f); return r.withSizeKeepingCentre (h * 2.12f, h); }
    static int groupOf (int l) { switch (l) { case lnKick: return gKick; case lnSnare: case lnStick: return gSnare; case lnHat: case lnOpen: case lnPedal: return gHats; case lnCrash: case lnRide: return gCymbals; default: return gToms; } }
    int at (juce::Point<float> p, int& lane) const
    {
        const float u = frame().getHeight(); auto in = [&] (int l, float w, float h) { const auto d = p - where (l); return std::abs (d.x) < w * u && std::abs (d.y) < h * u; };
        struct Z { int l; float w, h; }; for (auto z : { Z { lnSnare, 0.2f, 0.12f }, Z { lnHat, 0.2f, 0.09f }, Z { lnTomHi, 0.18f, 0.15f }, Z { lnTomMid, 0.2f, 0.15f }, Z { lnCrash, 0.27f, 0.08f }, Z { lnRide, 0.31f, 0.1f }, Z { lnTomLo, 0.24f, 0.24f }, Z { lnKick, 0.28f, 0.28f } }) if (in (z.l, z.w, z.h)) { lane = z.l; return groupOf (z.l); } return -1;
    }
    float heat (int l) const { return l == lnSnare ? std::max (glow[lnSnare], glow[lnStick]) : l == lnHat ? std::max (glow[lnHat], glow[lnPedal]) : glow[l]; }
    juce::Colour line (int l) const { const int q = groupOf (l); const auto c = q == chosen ? groupColour (q) : over == q ? juce::Colour (0xffb9b3d6) : juce::Colour (0xff77718f); return (lit ? c : c.withMultipliedAlpha (0.5f)).interpolatedWith (juce::Colours::white, heat (l) * 0.75f); }
    void cymbal (juce::Graphics& g, int l, juce::Point<float> c, float rx, float tilt) const
    {
        const float ry = rx * 0.17f, h = heat (l); juce::Path p; p.addEllipse (-rx, -ry, rx * 2, ry * 2); const auto t = juce::AffineTransform::rotation (tilt * (1 + 0.5f * h)).translated (c.x, c.y); g.setColour (juce::Colour (0xff15121f)); g.fillPath (p, t); g.setColour (groupColour (groupOf (l)).withAlpha (0.05f + 0.35f * h)); g.fillPath (p, t); g.setColour (line (l)); g.strokePath (p, juce::PathStrokeType (1.5f), t);
        g.setColour (line (l).withMultipliedAlpha (0.35f)); for (float k : { 0.72f, 0.46f }) { juce::Path q; q.addEllipse (-rx * k, -ry * k, rx * 2 * k, ry * 2 * k); g.strokePath (q, juce::PathStrokeType (0.8f), t); } juce::Path b; b.addEllipse (-rx * 0.16f, -ry * 0.9f, rx * 0.32f, ry * 1.1f); g.setColour (line (l)); g.strokePath (b, juce::PathStrokeType (1.1f), t);
    }
    void shell (juce::Graphics& g, int l, juce::Point<float> c, float rx, float deep, float tilt) const
    {
        const float ry = rx * 0.27f, h = heat (l); const auto t = juce::AffineTransform::rotation (tilt).translated (c.x, c.y); juce::Path s; s.startNewSubPath (-rx, 0); s.lineTo (-rx * 0.97f, deep); s.cubicTo (-rx * 0.9f, deep + ry * 1.25f, rx * 0.9f, deep + ry * 1.25f, rx * 0.97f, deep); s.lineTo (rx, 0); s.closeSubPath();
        g.setColour (juce::Colour (0xff14111d)); g.fillPath (s, t); g.setColour (groupColour (groupOf (l)).withAlpha (groupOf (l) == chosen ? 0.10f : 0.03f)); g.fillPath (s, t); g.setColour (line (l).withMultipliedAlpha (0.8f)); g.strokePath (s, juce::PathStrokeType (1.3f), t);
        g.setColour (line (l).withMultipliedAlpha (0.4f)); for (float k : { -0.72f, -0.28f, 0.28f, 0.72f }) { const float y = ry * std::sqrt (1 - k * k); juce::Path q; q.startNewSubPath (rx * k, y + 2); q.lineTo (rx * k * 0.97f, y + deep * 0.94f); g.strokePath (q, juce::PathStrokeType (1.0f), t); }
        juce::Path e; e.addEllipse (-rx, -ry, rx * 2, ry * 2); g.setColour (juce::Colour (0xff221e31)); g.fillPath (e, t); g.setColour (groupColour (groupOf (l)).withAlpha (0.06f + 0.6f * h)); g.fillPath (e, t); g.setColour (line (l)); g.strokePath (e, juce::PathStrokeType (1.6f), t); juce::Path n; n.addEllipse (-rx * 0.9f, -ry * 0.86f, rx * 1.8f, ry * 1.72f); g.setColour (line (l).withMultipliedAlpha (0.3f)); g.strokePath (n, juce::PathStrokeType (0.8f), t);
    }
    void kick (juce::Graphics& g, juce::Point<float> c, float r) const
    {
        const float h = heat (lnKick); const auto o = juce::Rectangle<float> (r * 2, r * 2).withCentre (c); g.setColour (juce::Colour (0xff15121f)); g.fillEllipse (o); { juce::ColourGradient q (groupColour (gKick).withAlpha (0.05f + 0.5f * h), c.x, c.y, groupColour (gKick).withAlpha (0.02f), c.x, c.y - r, true); g.setGradientFill (q); g.fillEllipse (o); }
        g.setColour (line (lnKick)); g.drawEllipse (o, 2.0f); g.setColour (line (lnKick).withMultipliedAlpha (0.55f)); g.drawEllipse (o.reduced (r * 0.085f), 1.1f); g.setColour (line (lnKick).withMultipliedAlpha (0.18f)); g.drawEllipse (o.reduced (r * (0.42f - 0.05f * h)), 0.9f);
        for (int k = 0; k < 8; ++k) { const float a = juce::MathConstants<float>::twoPi * ((float) k + 0.5f) / 8; g.setColour (line (lnKick).withMultipliedAlpha (0.8f)); g.drawLine (juce::Line<float> (c.getPointOnCircumference (r * 0.93f, a), c.getPointOnCircumference (r * 1.05f, a)), 2.4f); }
    }
};

class DrummerView : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    Processor& proc; std::function<void (const juce::String&)> say; std::function<void()> onEdit;
    explicit DrummerView (Processor& p) : proc (p)
    {
        for (juce::Component* c : std::initializer_list<juce::Component*> { &take, &groove, &family, &kit, &tape, &picture, &seeKit, &seeNotes, &barsBox, &fillBox, &toPads, &edit, &midi, &save }) addAndMakeVisible (c); addChildComponent (menu);
        take.setTooltip ("Another performance in the same style, on the same kit. Parts you keep stay as they are: right-click a drum"); take.setColour (juce::TextButton::buttonColourId, look::green.darker (1.1f)); take.onClick = [this] { proc.mark(); proc.newTake(); };
        for (auto& f : families()) { family.names.add (f.name); family.about.add (f.about); } for (auto& k : kitPresets()) { kit.names.add (k.name); kit.about.add (k.about); } for (auto& k : tapePresets()) { tape.names.add (k.name); tape.about.add (k.about); }
        family.onPick = [this] (int f) { proc.mark(); proc.newTake (f); tell (families()[(size_t) f].name, families()[(size_t) f].about); };
        kit.onPick = [this] (int k) { if (! ready()) return; proc.mark(); usePreset (proc.drummer, true, k); proc.drummerChanged(); tell (kitPresets()[(size_t) k].name, kitPresets()[(size_t) k].about); sync(); };
        tape.onPick = [this] (int k) { if (! ready()) return; proc.mark(); usePreset (proc.drummer, false, k); proc.drummerChanged(); tell (tapePresets()[(size_t) k].name, tapePresets()[(size_t) k].about); sync(); };
        family.groupOf = [] (int i) { return juce::String (grooveGroups()[families()[(size_t) i].group]); };
        groove.setTooltip ("Ready-made grooves. Arrows for the next one, click the name to see them all"); groove.onOpen = [this] { menu.now = proc.drummer.groove; menu.setVisible (! menu.isVisible()); if (menu.isVisible()) menu.open(); }; groove.onStep = [this] (int d) { menu.now = proc.drummer.groove; menu.step (d); };
        menu.onClose = [this] { menu.setVisible (false); }; menu.onUse = [this] (const DrumSpec& d) { proc.mark(); proc.useGroove (d); tell (d.groove, families()[(size_t) d.family].about); sync(); }; menu.onMine = [this] (const juce::File& f) { proc.mark(); if (proc.loadGroove (f)) tell (proc.drummer.groove, "one of yours"); sync(); };
        picture.onMenu = [this] (int, int l) { if (ready()) laneMenu (l, -1); };
        for (int k = 0; k < 4; ++k) { auto* c = keeps.add (new Chip (juce::String ("Keep ") + juce::String (k == 2 ? "hats" : k == 3 ? "toms" : partName (k)).toLowerCase())); c->setTooltip (juce::String (partName (k)) + ": lit, it stays as it is when you press New take or choose another groove"); c->onClick = [this, k] { if (! ready()) return; proc.mark(); proc.drummer.keep ^= 1 << k; sync(); }; addAndMakeVisible (c); }
        barTools.setTooltip ("Copy this bar to others, clear it, or play it busier or barer"); barTools.onClick = [this] { if (ready()) barMenu(); }; addAndMakeVisible (barTools);
        family.setTooltip ("Who plays it: every drummer has their own habits. Arrows for the next one, click the name for the list"); kit.setTooltip ("Which drums they play on"); tape.setTooltip ("The room, the microphones and the tape");
        picture.onPick = [this] (int g, int l) { if (ready()) hear (l); tab = tDrum; juce::ignoreUnused (g); resized(); sync(); };
        seeKit.onClick = [this] { showNotes (false); }; seeNotes.onClick = [this] { showNotes (true); }; seeKit.setTooltip ("The kit: click a drum to change it"); seeNotes.setTooltip ("Every stroke, to redraw");
        for (int b : { 1, 2, 4 }) barsBox.addItem (juce::String (b) + (b == 1 ? " bar" : " bars"), b); barsBox.onChange = [this] { const int b = barsBox.getSelectedId(); if (b < 1 || ! ready() || b == proc.drummer.bars) return; proc.mark(); proc.drummer.bars = b; proc.retake(); sync(); };
        fillBox.addItem ("Any fill", 1); for (auto* group : { "Toms", "Snare", "Whole kit" }) { fillBox.addSectionHeading (group); for (int k = 0; k < kNumFills; ++k) if (! fillStyles()[(size_t) k].beat.empty() && juce::String (fillStyles()[(size_t) k].group) == group) fillBox.addItem (fillStyles()[(size_t) k].name, k + 2); }
        fillBox.setTooltip ("What the last bar's fill is made of"); fillBox.onChange = [this] { const int k = fillBox.getSelectedId() - 2; if (k < -1 || ! ready() || k == proc.drummer.fill) return; proc.mark(); proc.drummer.fill = k; if (k >= 0) { proc.drummer.p[dFills] = std::max (proc.drummer.p[dFills], 0.9f); tell (fillStyles()[(size_t) k].name, fillStyles()[(size_t) k].about); } live(); proc.retake(); sync(); };
        toPads.setTooltip ("Play this kit from the eight pads below: soft to hard, never the same hit twice"); toPads.onClick = [this] { proc.mark(); proc.kitToPads(); if (say) say ("The acoustic kit is on the pads. Program it below like any other"); };
        edit.setTooltip ("Cut this take into slices on the Break page"); edit.onClick = [this] { if (! proc.drummerOn()) { proc.mark(); proc.newTake(); } if (onEdit) onEdit(); };
        midi.setTooltip ("The drummer's part as MIDI, in the standard drum layout");
        save.setTooltip ("Keep this groove in your list, or save it as a loop"); save.onClick = [this] { juce::PopupMenu m; m.addItem ("Save to my grooves...", [this] { keepIt(); }); m.addItem ("Save as a loop in Music/PocketKit/Breaks", proc.drummerOn(), false, [this] { const auto f = proc.saveBreak(); if (say) say (f.existsAsFile() ? "Saved " + f.getFileNameWithoutExtension() : "Couldn't save it"); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (save)); };
        const char* tn[kNumPanels] = { "Snare", "Room", "Tape", "Feel" }; const juce::uint32 tc[kNumPanels] = { 0xffffa03a, 0xff3ed6b5, 0xfff5c842, 0xffc9bcff }; for (int t = 0; t < kNumPanels; ++t) { auto* c = tabs.add (new Chip (tn[t], juce::Colour (tc[t]))); c->onClick = [this, t] { tab = t; resized(); sync(); }; addAndMakeVisible (c); }
        tabs[tRoom]->setTooltip ("The microphones and the room"); tabs[tTape]->setTooltip ("What it was recorded to"); tabs[tFeel]->setTooltip ("More about how they play");
        for (int b = 0; b < 4; ++b) { auto* c = bars.add (new Chip (juce::String (b + 1))); c->onClick = [this, b] { bar = b; sync(); }; addAndMakeVisible (c); }
        for (int k = 0; k < kNumDP; ++k)
        {
            const auto& q = drummerParams()[k]; auto* n = knobs.add (new Knob (q.name, knobColour (k))); n->setRange (q.lo, q.hi); n->setDoubleClickReturnValue (true, q.def); if (*q.tip) n->setTooltip (q.tip); const juce::String u (q.unit);
            n->textFromValueFunction = [u] (double v) { return u == "%" ? juce::String (juce::roundToInt (v * 100)) + "%" : u == "sw" ? juce::String (juce::roundToInt (50 + v * 50)) + "%" : u == "in" ? juce::String (v, 1) + "\"" : u == "Hz" ? juce::String (juce::roundToInt (v)) + " Hz" : juce::String (v, u == "bpm" ? 0 : 1) + " " + u; };
            n->onDragStart = [this] { proc.mark(); }; n->onValueChange = [this, k, n] { if (! ready()) return; proc.drummer.p[k] = (float) n->getValue(); dirtyParts = dirtyParts || k <= dCrash; dirty = true; if (! isTimerRunning()) startTimer (k <= dCrash ? 160 : 90); }; n->onDragEnd = [this] { if (dirty) timerCallback(); }; addChildComponent (n);
        }
        sync();
    }
    void showNotes (bool on) { notes = on; resized(); sync(); }
    void sync()
    {
        const auto& d = proc.drummer; const bool h = proc.haveDrummer; bar = juce::jlimit (0, std::max (0, d.bars - 1), bar);
        groove.shown = h ? (d.groove.isNotEmpty() ? d.groove : juce::String ("Your own")) : juce::String(); menu.now = d.groove; picture.kept = h ? d.keep : 0; for (int k = 0; k < keeps.size(); ++k) { keeps[k]->setVisible (notes && h); keeps[k]->setToggleState ((d.keep >> k) & 1, juce::dontSendNotification); } barTools.setVisible (notes && h); groove.repaint(); family.value = h ? d.family : -1; kit.value = h ? d.kit : -1; tape.value = h ? d.tape : -1; barsBox.setSelectedId (d.bars, juce::dontSendNotification); fillBox.setSelectedId (d.fill + 2, juce::dontSendNotification);
        for (auto* c : std::initializer_list<juce::Component*> { &kit, &tape, &barsBox, &fillBox, &midi, &save }) c->setEnabled (h);
        picture.setVisible (! notes); picture.lit = h; seeKit.setToggleState (! notes, juce::dontSendNotification); seeNotes.setToggleState (notes, juce::dontSendNotification); barsBox.setVisible (notes && h);
        tabs[tDrum]->setButtonText (KitPicture::groupName (picture.chosen)); tabs[tDrum]->dot = KitPicture::groupColour (picture.chosen);
        for (int i = 0; i < 4; ++i) { bars[i]->setVisible (notes && h && d.bars > 1 && i < d.bars); bars[i]->setToggleState (i == bar, juce::dontSendNotification); } for (int i = 0; i < tabs.size(); ++i) { tabs[i]->setVisible (! notes); tabs[i]->setToggleState (i == tab, juce::dontSendNotification); }
        for (int i = 0; i < knobs.size(); ++i) { knobs[i]->setVisible (isMain (i) || (! notes && placeOf (i) == tab)); knobs[i]->setEnabled (h); if (! knobs[i]->isMouseButtonDown()) knobs[i]->setValue (d.p[i], juce::dontSendNotification); } repaint(); picture.repaint();
    }
    void tick()
    {
        const int s = proc.engine.playStep; const bool b = proc.drummerBusy(), fade = std::any_of (std::begin (picture.glow), std::end (picture.glow), [] (float x) { return x > 0; }); if (! notes && fade) { picture.decay(); picture.repaint(); }
        if (s == step && b == wasBusy) return; if (s != step && s >= 0 && proc.haveDrummer && proc.drummerOn()) { const int k = s % (proc.drummer.bars * 16); for (int l = 0; l < kNumLanes; ++l) if (proc.drummer.v[l][k] > 0) picture.glow[l] = std::max (picture.glow[l], 0.35f + 0.65f * proc.drummer.v[l][k]); if (! notes) picture.repaint(); } step = s; wasBusy = b; repaint();
    }
    void resized() override
    {
        auto r = getLocalBounds(); auto top = r.removeFromTop (40); take.setBounds (top.removeFromLeft (96).reduced (0, 3)); top.removeFromLeft (10);
        auto view = top.removeFromRight (150).reduced (0, 6); seeKit.setBounds (view.removeFromLeft (70)); view.removeFromLeft (5); seeNotes.setBounds (view); top.removeFromRight (10);
        menu.setBounds (getLocalBounds().withTrimmedTop (44)); const int w3 = (top.getWidth() - 24) / 4; groove.setBounds (top.removeFromLeft (w3)); top.removeFromLeft (8); family.setBounds (top.removeFromLeft (w3)); top.removeFromLeft (8); kit.setBounds (top.removeFromLeft (w3)); top.removeFromLeft (8); tape.setBounds (top);
        r.removeFromTop (7); auto foot = r.removeFromBottom (58); r.removeFromBottom (5);
        { int k = 0; for (int i : mains) knobs[i]->setBounds (foot.getX() + 84 * k++, foot.getY(), 84, 58); auto f = foot.withTrimmedLeft (84 * 5 + 8); fillBox.setBounds (f.removeFromLeft (132).withSizeKeepingCentre (132, 27)); auto a = f.withSizeKeepingCentre (f.getWidth(), 28); save.setBounds (a.removeFromRight (54)); a.removeFromRight (6); midi.setBounds (a.removeFromRight (86)); a.removeFromRight (6); edit.setBounds (a.removeFromRight (82)); a.removeFromRight (6); toPads.setBounds (a.removeFromRight (100)); }
        if (notes) { auto tr = r.removeFromTop (28); barsBox.setBounds (tr.removeFromLeft (82).reduced (0, 1)); tr.removeFromLeft (6); for (auto* c : bars) { c->setBounds (tr.removeFromLeft (34).reduced (0, 1)); tr.removeFromLeft (5); } tr.removeFromLeft (6); barTools.setBounds (tr.removeFromLeft (84).reduced (0, 1)); tr.removeFromLeft (14); for (auto* c : keeps) { c->setBounds (tr.removeFromLeft (c->idealWidth() + 4).reduced (0, 1)); tr.removeFromLeft (5); } r.removeFromTop (3); area = r; panel = {}; strip = {}; return; }
        panel = r.removeFromRight (juce::jlimit (330, 460, r.getWidth() * 36 / 100)); r.removeFromRight (8); strip = r.removeFromBottom (34); r.removeFromBottom (5); picture.setBounds (r); area = {};
        auto q = panel.reduced (10, 9); auto tr = q.removeFromTop (24); for (auto* c : tabs) { c->setBounds (tr.removeFromLeft (c->idealWidth() + 2)); tr.removeFromLeft (5); } q.removeFromTop (22);
        std::vector<int> show; for (int i = 0; i < kNumDP; ++i) if (! isMain (i) && placeOf (i) == tab) show.push_back (i); const int cols = show.size() > 6 ? 4 : 3, rows = std::max (1, ((int) show.size() + cols - 1) / cols), kw = q.getWidth() / cols, kh = std::min (82, q.getHeight() / rows); for (size_t i = 0; i < show.size(); ++i) knobs[show[i]]->setBounds (q.getX() + kw * ((int) i % cols), q.getY() + kh * ((int) i / cols), kw, kh - 2);
    }
    void paint (juce::Graphics& g) override
    {
        const auto& d = proc.drummer; const bool h = proc.haveDrummer, on = h && proc.drummerOn();
        if (! notes)
        {
            g.setColour (look::deep); g.fillRoundedRectangle (panel.toFloat(), 10); g.fillRoundedRectangle (strip.toFloat(), 8); static const char* what[kNumPanels] = { "Click another drum in the picture to change it", "How close the mics are, and how big the room is", "How it was recorded, and how worn it is", "How steady, how loud, how different each bar is" };
            g.setColour (look::muted); g.setFont (font (11.5f)); g.drawText (what[tab], panel.reduced (12, 9).withTrimmedTop (26).withHeight (16), juce::Justification::centredLeft, true);
            // the whole take at a glance
            const auto s = strip.toFloat().reduced (8, 4); const int n = d.bars * 16; if (! h) { g.drawText ("Pick a way of playing, or press New take", strip, juce::Justification::centred, false); return; }
            for (int b = 0; b < d.bars; ++b) { g.setColour (b & 1 ? look::panel : look::panel2.withAlpha (0.7f)); g.fillRoundedRectangle (s.getX() + s.getWidth() * (float) b / (float) d.bars + 1, s.getY(), s.getWidth() / (float) d.bars - 2, s.getHeight(), 3); }
            for (int q = 0; q < kNumLanes; ++q) { const int l = laneAt (q); for (int k = 0; k < n; ++k) if (d.v[l][k] > 0) { g.setColour (laneColour (l).withAlpha ((on ? 0.35f : 0.2f) + 0.6f * d.v[l][k])); g.fillRect (s.getX() + s.getWidth() * ((float) k + 0.15f) / (float) n, s.getY() + 1 + (s.getHeight() - 2) * (float) q / (float) kNumLanes, s.getWidth() / (float) n * 0.6f, 1.9f); } }
            if (on && step >= 0) { g.setColour (look::ink.withAlpha (0.8f)); g.fillRect (s.getX() + s.getWidth() * (float) (step % n) / (float) n, s.getY(), 1.5f, s.getHeight()); } busy (g, panel.withTrimmedRight (12).withTrimmedTop (9).withHeight (24)); return;
        }
        g.setColour (look::deep); g.fillRoundedRectangle (area.toFloat(), 10); g.setColour (look::muted); g.setFont (font (11.5f)); if (! h) { g.drawText ("Press New take", area, juce::Justification::centred, false); return; }
        for (int q = 0; q < kNumLanes; ++q)
        {
            const int l = laneAt (q); const auto rr = row (q); const auto col = laneColour (l); g.setColour (col.withAlpha (on ? 1.0f : 0.5f)); g.fillRoundedRectangle (rr.getX() + 2, rr.getY() + 3, 4, rr.getHeight() - 6, 2); g.setColour (look::ink); g.setFont (font (12, true)); if ((d.keep >> partOf (l)) & 1) KitPicture::lock (g, { rr.getX() + kName - 9, rr.getCentreY() - 2 }); g.drawText (laneName (l), rr.withTrimmedLeft (13).withWidth (kName - 14), juce::Justification::centredLeft, true);
            for (int k = 0; k < 16; ++k)
            {
                const auto c = cell (q, k); const float v = d.v[l][bar * 16 + k]; g.setColour (k % 4 == 0 ? look::panel2 : look::panel); g.fillRoundedRectangle (c, 3);
                if (v > 0) { g.setColour (col.withAlpha (0.22f)); g.fillRoundedRectangle (c, 3); g.setColour (col.withAlpha ((on ? 0.45f : 0.25f) + 0.5f * v)); g.fillRoundedRectangle (c.withTop (c.getBottom() - std::max (3.0f, c.getHeight() * v)), 3); if (const int a = d.art[l][bar * 16 + k]) { g.setColour (look::ink); g.setFont (font (10.5f, true)); g.drawText (artName (a), c, juce::Justification::centred, false); } }
                if (on && step >= 0 && step % (d.bars * 16) == bar * 16 + k) { g.setColour (look::ink.withAlpha (0.16f)); g.fillRoundedRectangle (c, 3); }
            }
        }
        busy (g, area.withY (area.getY() - 31).withHeight (28));
    }
    juce::String getTooltip() override { const auto m = getMouseXYRelative(); if (strip.contains (m)) return "The whole take. Click to see and redraw every stroke"; if (! area.contains (m)) return {}; return m.x < area.getX() + kName ? "Click to hear it. Right-click for ideas, and to borrow it from another drummer" : "Click or drag to draw. Shift: ghost note. Right-drag: how hard. Alt-click: flam, drag, double, buzz, rimshot"; }
    void mouseDown (const juce::MouseEvent& e) override
    {
        mode = 0; if (! proc.haveDrummer) return; if (strip.contains (e.getPosition())) { bar = juce::jlimit (0, proc.drummer.bars - 1, (e.x - strip.getX()) * proc.drummer.bars / std::max (1, strip.getWidth())); showNotes (true); return; } if (! area.contains (e.getPosition())) return;
        lane = laneAt (juce::jlimit (0, kNumLanes - 1, (int) ((e.position.y - row (0).getY()) / row (0).getHeight()))); auto& d = proc.drummer;
        if (e.position.x < (float) area.getX() + kName) { if (e.mods.isPopupMenu()) laneMenu (lane, bar); else hear (lane); return; }
        proc.mark(); at = stepAt (e.position.x); const int s = bar * 16 + at; auto& v = d.v[lane][s];
        if (e.mods.isAltDown()) { if (v <= 0) v = 0.8f; int a = d.art[lane][s]; do a = (a + 1) % kNumArts; while (! allowed (lane, a)); d.art[lane][s] = (juce::uint8) a; mode = 3; }
        else if (e.mods.isPopupMenu()) { mode = 2; if (v <= 0) v = 0.8f; from = v; } else { mode = 1; paintV = v > 0 ? 0.0f : e.mods.isShiftDown() ? 0.22f : at % 4 == 0 || lane >= lnSnare ? 0.92f : 0.7f; v = paintV; d.art[lane][s] = 0; } repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (mode == 1) { const int s = bar * 16 + stepAt (e.position.x); proc.drummer.v[lane][s] = paintV; proc.drummer.art[lane][s] = 0; } else if (mode == 2) proc.drummer.v[lane][bar * 16 + at] = juce::jlimit (0.06f, 1.0f, from - (float) e.getDistanceFromDragStartY() / 80.0f); repaint(); }
    void mouseUp (const juce::MouseEvent&) override { if (mode == 0) return; mode = 0; proc.drummer.keep |= 1 << partOf (lane); live(); proc.drummerChanged (true, false); sync(); }
    // everything you can do to one drum's part. bar -1: every bar
    void laneMenu (int l, int b)
    {
        juce::PopupMenu m; const int part = partOf (l); const auto& d = proc.drummer; const bool kept = (d.keep >> part) & 1; m.addSectionHeader (juce::String (laneName (l)) + (b < 0 || d.bars == 1 ? "" : ", bar " + juce::String (b + 1))); m.addItem (juce::String ("Keep the ") + juce::String (partName (part)).toLowerCase() + " while the rest changes", true, kept, [this, part] { proc.mark(); proc.drummer.keep ^= 1 << part; sync(); });
        { juce::PopupMenu q; for (int g = 0; g < kGrooveGroups; ++g) { juce::PopupMenu w; for (int f = 0; f < (int) families().size(); ++f) if (families()[(size_t) f].group == g) w.addItem (families()[(size_t) f].name, [this, f, part] { proc.mark(); auto& x = proc.drummer; auto from = makeDrummer (f, x.bars, x.bpm, (juce::uint32) juce::Random::getSystemRandom().nextInt() | 1u); takePart (x, from, part); x.keep |= 1 << part; live(); proc.drummerChanged (true, false); tell (juce::String ("The ") + juce::String (partName (part)).toLowerCase() + " from " + families()[(size_t) f].name, "kept until you let it go"); sync(); }); q.addSubMenu (grooveGroups()[g], w); } m.addSubMenu (juce::String ("Borrow the ") + juce::String (partName (part)).toLowerCase() + " from", q); }
        m.addSeparator(); auto tool = [&] (const char* n, int t) { m.addItem (n, [this, l, b, t] { proc.mark(); laneTool (proc.drummer, l, b, t, (juce::uint32) juce::Random::getSystemRandom().nextInt()); proc.drummer.keep |= 1 << partOf (l); live(); proc.drummerChanged (true, false); sync(); }); }; tool ("Busier", ltMore); tool ("Barer", ltThin); tool ("Louder", ltLouder); tool ("Softer", ltSofter); tool ("Less even", ltHuman); tool ("A step earlier", ltEarlier); tool ("A step later", ltLater); tool ("Backwards", ltMirror); m.addSeparator(); tool ("On every beat", ltBeats); tool ("On the offbeats", ltOffbeats); tool ("Eighths", ltEighths); tool ("Sixteenths", ltSixteenths); tool ("Nothing", ltClear); m.showMenuAsync (juce::PopupMenu::Options());
    }
    void barMenu()
    {
        juce::PopupMenu m; const int n = proc.drummer.bars; auto go = [this] (std::function<void (DrumSpec&)> f) { proc.mark(); f (proc.drummer); proc.drummer.keep = 15; live(); proc.drummerChanged (true, false); sync(); }; if (n > 1) m.addItem ("Copy this bar to every bar", [this, go, n] { go ([this, n] (DrumSpec& d) { for (int i = 0; i < n; ++i) if (i != bar) copyBar (d, bar, i); }); }); for (int i = 0; i < n; ++i) if (i != bar) m.addItem ("Copy this bar to bar " + juce::String (i + 1), [this, go, i] { go ([this, i] (DrumSpec& d) { copyBar (d, bar, i); }); }); m.addSeparator();
        for (auto& x : { std::pair<const char*, int> { "Busier", ltMore }, { "Barer", ltThin }, { "Less even", ltHuman }, { "Backwards", ltMirror }, { "Empty it", ltClear } }) m.addItem (x.first, [this, go, t = x.second] { go ([this, t] (DrumSpec& d) { for (int l = 0; l < kNumLanes; ++l) if (t != ltMore || l == lnKick || l == lnSnare || l == lnHat) laneTool (d, l, bar, t, (juce::uint32) juce::Random::getSystemRandom().nextInt()); }); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (barTools));
    }
    void keepIt()
    {
        auto* w = new juce::AlertWindow ("Save this groove", "It goes under Mine in the groove list, with its kit and its recording, in every project.", juce::MessageBoxIconType::NoIcon, this); w->addTextEditor ("name", proc.drummer.groove.isNotEmpty() ? "My " + proc.drummer.groove : juce::String ("My groove")); w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([w, me = juce::Component::SafePointer<DrummerView> (this)] (int k) { if (k == 1 && me != nullptr) { const auto f = me->proc.saveGroove (w->getTextEditorContents ("name")); if (me->say) me->say (f.existsAsFile() ? "Saved under Mine: " + f.getFileNameWithoutExtension() : "Couldn't save it"); me->menu.changed(); me->sync(); } }), true);
    }
    GrooveMenu menu { proc }; 
    juce::Point<float> stroke (int l, int k) const { for (int q = 0; q < kNumLanes; ++q) if (laneAt (q) == l) return cell (q, k).getCentre(); return {}; }      // where a stroke is drawn on the Notes side
    KitPicture picture;
private:
    enum { tDrum, tRoom, tTape, tFeel, kNumPanels };
    static constexpr int kName = 92; static constexpr int mains[5] = { dBusy, dGhosts, dFills, dSwing, dLoose };
    static bool isMain (int i) { for (int m : mains) if (m == i) return true; return false; }
    int placeOf (int i) const
    {
        const int t = drummerParams()[i].tab; if (t == tabPlayer) return tFeel; if (t == tabMics) return tRoom; if (t == tabRecord) return tTape;
        const int g = i <= dKLevel ? KitPicture::gKick : i <= dSLevel ? KitPicture::gSnare : i <= dHLevel ? KitPicture::gHats : i <= dCLevel ? KitPicture::gCymbals : KitPicture::gToms; return g == picture.chosen ? (int) tDrum : -1;
    }
    static juce::Colour knobColour (int i) { const int t = drummerParams()[i].tab; if (t == tabPlayer) return juce::Colour (0xffc9bcff); if (t == tabMics) return juce::Colour (0xff3ed6b5); if (t == tabRecord) return juce::Colour (0xfff5c842); return KitPicture::groupColour (i <= dKLevel ? KitPicture::gKick : i <= dSLevel ? KitPicture::gSnare : i <= dHLevel ? KitPicture::gHats : i <= dCLevel ? KitPicture::gCymbals : KitPicture::gToms); }
    static bool isTom (int l) { return l == lnTomHi || l == lnTomMid || l == lnTomLo; }
    static bool allowed (int l, int a) { return a == aPlain || l == lnSnare || (a == aRim && l == lnRide) || (a != aRim && (isTom (l) || l == lnHat)) || (a == aDouble && l == lnKick); }
    static juce::Colour laneColour (int l) { static const juce::uint32 c[kNumLanes] = { 0xff62d3f5, 0xff7fc4ff, 0xff3ed6b5, 0xff7ddc6a, 0xff9ac07a, 0xff46a8ff, 0xff4a7cff, 0xff9b7bff, 0xffffa03a, 0xffff5a4e, 0xff4892ff }; return juce::Colour (c[l]); }
    bool ready() { return proc.haveDrummer; }
    void busy (juce::Graphics& g, juce::Rectangle<int> r) const { if (! proc.drummerBusy()) return; g.setColour (look::gold); g.setFont (font (11.5f, true)); g.drawText ("Playing it in...", r, juce::Justification::centredRight, false); }
    void live() { if (! proc.drummerOn()) { proc.brk = {}; proc.brk.builtin = -2; proc.brk.beats = proc.drummer.bars * 4; proc.set ("break_on", 1); } }
    void tell (const juce::String& n, const juce::String& about) { if (say) say (n + ": " + about); }
    void hear (int l) { const auto& d = proc.drummer; HitCache c; SampleData::Ptr s = new SampleData(); s->rate = kMakeRate; s->audio = padHit (d, c, pieceFor (l, 0), 0.85f, juce::Random::getSystemRandom().nextInt (5)); proc.engine.playPreview (s); }
    void timerCallback() override { stopTimer(); if (! dirty) return; dirty = false; if (dirtyParts) { dirtyParts = false; live(); proc.retake(); } else proc.drummerChanged(); repaint(); }
    juce::Rectangle<float> row (int q) const { const float h = ((float) area.getHeight() - 8) / (float) kNumLanes; return { (float) area.getX() + 5, (float) area.getY() + 4 + h * (float) q, (float) area.getWidth() - 10, h }; }
    juce::Rectangle<float> cell (int q, int k) const { const auto r = row (q); const float x = r.getX() + kName, w = (r.getRight() - x) / 16; return juce::Rectangle<float> (x + w * (float) k, r.getY(), w, r.getHeight()).reduced (1.5f, 1); }
    int stepAt (float x) const { const auto r = row (0); const float a = r.getX() + kName; return juce::jlimit (0, 15, (int) ((x - a) * 16 / std::max (1.0f, r.getRight() - a))); }
    int tab = tDrum, bar = 0, lane = 0, at = 0, mode = 0, step = -1; float from = 0, paintV = 1; bool notes = false, dirty = false, dirtyParts = false, wasBusy = false; juce::Rectangle<int> area, panel, strip;
    juce::TextButton take { "New take" }, toPads { "Use on pads" }, edit { "Chop it up" }, save { "Save" }; DragButton midi { "Drag MIDI", [this] { return proc.haveDrummer ? proc.drummerMidi() : juce::File(); } }; Chip seeKit { "The kit" }, seeNotes { "Notes" }; juce::ComboBox barsBox, fillBox;
    juce::OwnedArray<Chip> keeps; juce::TextButton barTools { "This bar" }; Stepper groove { "GROOVE", juce::Colour (0xfff5c842) }, family { "PLAYED BY", juce::Colour (0xffc9bcff) }, kit { "DRUM KIT", juce::Colour (0xffffa03a) }, tape { "RECORDED", juce::Colour (0xfff5c842) }; juce::OwnedArray<Chip> tabs, bars; juce::OwnedArray<Knob> knobs;
};
} // namespace pkit
