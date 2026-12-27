#include "PluginEditor.h"

namespace
{
    using namespace look;
    const char* const instruments[] = { "All", "Drums", "Percussion", "Bass", "Synth", "Keys", "Pads", "Strings", "Horns", "Vox", "FX", "Foley" };
    // quick types across instruments, as in Crate's browser
    const char* const quick[][3] = { { "FX", "Riser", "Risers" }, { "FX", "Impact", "Impacts" }, { "FX", "Downlifter", "Downlifters" }, { "FX", "Sub drop", "Sub drops" },
                                     { "FX", "Whoosh", "Whooshes" }, { "FX", "Reverse", "Reverses" }, { "FX", "Transition", "Transitions" }, { "FX", "Glitch & stutter", "Glitches" },
                                     { "Bass", "808", "808s" }, { "Drums", "Kick", "Kicks" }, { "Drums", "Snare", "Snares" }, { "Drums", "Clap", "Claps" }, { "Drums", "Hi-hat", "Hats" },
                                     { "Percussion", "Shaker", "Shakers" }, { "Vox", "Vocal chop", "Vocal chops" }, { "Foley", "Guns", "Guns" }, { "Foley", "Explosions", "Explosions" } };
    const char* const keyNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    int keyIndex (const juce::String& k) { for (int i = 0; i < 12; ++i) if (k == keyNames[i]) return i; return -1; }
}

/* ---------- the player ---------- */
void DragStrip::peaks (const BridgeClip& c)
{
    if (pkFor == &c) return;
    pkFor = &c; pk.assign (400, 0.0f);
    const int n = c.audio.getNumSamples(), ch = c.audio.getNumChannels(); if (n < 1 || ch < 1) return;
    float top = 0.001f;
    for (int i = 0; i < 400; ++i)
    {
        const int a = (int) ((juce::int64) n * i / 400), b = juce::jmax (a + 1, (int) ((juce::int64) n * (i + 1) / 400)), st = juce::jmax (1, (b - a) / 64); float m = 0.0f;
        for (int k = a; k < b && k < n; k += st) m = juce::jmax (m, std::abs (c.audio.getSample (0, k)));
        pk[(size_t) i] = m; top = juce::jmax (top, m);
    }
    for (auto& v : pk) v = std::pow (v / top, 0.7f);
}
void DragStrip::paint (juce::Graphics& g)
{
    g.fillAll (deep); g.setColour (line); g.fillRect (0, 0, getWidth(), 1);
    auto clip = proc.getShownClip(); const bool on = clip != nullptr && proc.isSounding();
    auto pb = playBox.toFloat(); g.setColour (clip != nullptr ? accent : line2); g.fillEllipse (pb); g.setColour (clip != nullptr ? juce::Colour (0xff1a0c10) : muted);
    if (on) g.fillRoundedRectangle (pb.withSizeKeepingCentre (13, 13), 2.0f); else { juce::Path tri; tri.addTriangle (pb.getCentreX() - 5, pb.getCentreY() - 8, pb.getCentreX() - 5, pb.getCentreY() + 8, pb.getCentreX() + 8.5f, pb.getCentreY()); g.fillPath (tri); }
    auto r = getLocalBounds().withTrimmedLeft (66).withTrimmedRight (rightSpace);
    auto words = r.removeFromLeft (juce::jlimit (110, 250, r.getWidth() / 2)).reduced (0, 12);
    g.setColour (clip != nullptr ? ink : muted); g.setFont (look::font (14.5f, juce::Font::bold)); g.drawText (clip != nullptr ? clip->name : juce::String ("Nothing playing yet"), words.removeFromTop (22), juce::Justification::centredLeft, true);
    juce::String sub = clip != nullptr ? (clip->loop ? juce::String (clip->beats / 4.0, clip->beats >= 4.0 && std::abs (clip->beats / 4.0 - std::round (clip->beats / 4.0)) < 0.01 ? 0 : 1) + " bars" : juce::String ("One-shot")) + (clip->key.isNotEmpty() ? "  -  " + clip->key : juce::String()) + (getWidth() < 900 ? "" : "  -  drag to your timeline") : juce::String ("Pick a sound, or play one in Crate");
    if (extra.isNotEmpty()) sub = extra;
    g.setColour (extra.isNotEmpty() ? lilac : muted); g.setFont (look::font (12.0f)); g.drawFittedText (sub, words, juce::Justification::centredLeft, 1, 0.85f);
    auto w = r.reduced (12, 10); if (w.getWidth() < 40) return;
    g.setColour (hover || dragging ? panel2 : panel); g.fillRoundedRectangle (w.toFloat(), 9.0f); g.setColour (dragging ? accent : hover ? violet : line); g.drawRoundedRectangle (w.toFloat().reduced (0.5f), 9.0f, 1.0f);
    if (clip == nullptr) { g.setColour (muted.withAlpha (0.7f)); g.setFont (look::font (12.0f)); g.drawFittedText ("What you play shows here. Drag it into your DAW", w.reduced (10, 0), juce::Justification::centred, 1); return; }
    peaks (*clip); auto in = w.reduced (9, 5).toFloat(); const float f = on && clip->loop ? juce::jlimit (0.0f, 1.0f, proc.getPlayFrac()) : -1.0f; const auto c = clip->tag != 0 ? violet : instColour (proc.uiSelected.getProperty ("i", "").toString());
    juce::RectangleList<float> done, rest; const int nb = juce::jmax (1, (int) in.getWidth() / 3);
    for (int i = 0; i < nb; ++i) { const float v = juce::jmax (0.05f, pk[(size_t) juce::jmin (399, i * 400 / nb)]) * in.getHeight(); juce::Rectangle<float> b (in.getX() + (float) i * 3.0f, in.getCentreY() - v / 2, 2.0f, v); if (f >= 0 && (float) i / (float) nb <= f) done.addWithoutMerging (b); else rest.addWithoutMerging (b); }
    g.setColour (c.withAlpha (f >= 0 ? 0.45f : 0.85f)); g.fillRectList (rest); g.setColour (c.brighter (0.2f)); g.fillRectList (done);
    if (f >= 0) { g.setColour (ink); g.fillRect (in.getX() + in.getWidth() * f, in.getY(), 1.5f, in.getHeight()); }
    if (rightSpace > 250) { const auto sn = proc.getSamplerName(); const int md = proc.getSamplerMode(); g.setFont (look::font (11.5f)); g.setColour (sn.isEmpty() ? muted : lilac); g.drawText (sn.isEmpty() ? juce::String ("MIDI plays the sound you pick") : "MIDI plays " + sn + (md == 1 ? " (C3 up)" : md == 2 ? " (GM drums)" : " (keys)"), getLocalBounds().removeFromRight (rightSpace - 6).withTrimmedRight (14).removeFromBottom (24).withTrimmedBottom (6), juce::Justification::centredLeft, true); }
    if (hover && ! dragging && w.getWidth() > 190) { auto tag = w.removeFromRight (120).reduced (8, 0).withSizeKeepingCentre (104, 22).toFloat(); g.setColour (ink); g.fillRoundedRectangle (tag, 7.0f); g.setColour (bg); g.setFont (look::font (11.5f, juce::Font::bold)); g.drawText ("Drag to DAW", tag, juce::Justification::centred, false); }
}

void DragStrip::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6 || playBox.contains (e.getMouseDownPosition())) return;
    auto f = proc.exportForDrag();
    if (! f.existsAsFile()) return;
    dragging = true;
    repaint();
    juce::Component::SafePointer<DragStrip> sp (this);
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [sp] { if (sp != nullptr) { sp->dragging = false; sp->repaint(); } });
}

/* ---------- one row of the browser ---------- */
void SoundRow::paint (juce::Graphics& g)
{
    const auto* s = owner.soundAt (row);
    if (s == nullptr) return;
    auto r = getLocalBounds().reduced (0, 1).withTrimmedRight (4);
    const bool isPlaying = owner.playingRow == row, picked = owner.isPicked (row);
    if (picked || isPlaying || hover) { g.setColour (picked ? violet.withAlpha (hover ? 0.26f : 0.2f) : hover ? panel : panel2); g.fillRoundedRectangle (r.toFloat(), 8.0f); }
    const auto inst = s->getProperty ("i", "").toString(); const auto col = instColour (inst);
    const float f = isPlaying ? owner.playFracNow() : -1.0f;

    auto play = r.removeFromLeft (42).withSizeKeepingCentre (28, 28).toFloat();
    g.setColour (f >= 0 ? accent : hover ? line2 : panel2); g.fillEllipse (play); g.setColour (f >= 0 ? juce::Colour (0xff1a0c10) : ink);
    if (f >= 0) g.fillRoundedRectangle (play.withSizeKeepingCentre (9.0f, 9.0f), 1.5f);
    else { juce::Path tri; tri.addTriangle (play.getCentreX() - 3.5f, play.getCentreY() - 5.0f, play.getCentreX() - 3.5f, play.getCentreY() + 5.0f, play.getCentreX() + 5.5f, play.getCentreY()); g.fillPath (tri); }

    // tempo, key and length in columns you can run your eye down
    const bool loop = s->getProperty ("k", "") == juce::var ("loop"), wideRow = getWidth() > 640; const double bpm = (double) s->getProperty ("b", 0.0);
    r.removeFromRight (8); auto star = r.removeFromRight (16);
    if ((bool) s->getProperty ("f", false)) { juce::Path st; st.addStar (star.toFloat().getCentre(), 5, 2.8f, 6.2f); g.setColour (gold); g.fillPath (st); }
    auto cell = [&] (int w, const juce::String& txt, juce::Colour c) { auto b = r.removeFromRight (w); if (txt.isEmpty()) return; g.setColour (c); g.setFont (look::font (12.0f)); g.drawText (txt, b, juce::Justification::centredLeft, true); };
    cell (58, owner.keyFor (*s), lilac); cell (62, loop ? (bpm > 0 ? juce::String (juce::roundToInt (bpm)) + (wideRow ? " BPM" : "") : juce::String ("loop")) : juce::String ("1-shot"), muted);

    // waveform from Crate's peaks, filling in as it plays
    const auto* pk = s->getProperty ("pk", juce::var()).getArray();
    auto wave = r.removeFromRight (juce::jlimit (60, 260, r.getWidth() * 2 / 5)).reduced (10, 9).toFloat();
    if (pk != nullptr && pk->size() > 0 && wave.getHeight() > 2)
    {
        const int nb = juce::jmax (1, (int) wave.getWidth() / 3); juce::RectangleList<float> a, b;
        for (int i = 0; i < nb; ++i) { const float v = juce::jlimit (0.06f, 1.0f, (float) (double) (*pk)[juce::jmin (pk->size() - 1, i * pk->size() / nb)] / 100.0f) * wave.getHeight(); juce::Rectangle<float> q (wave.getX() + (float) i * 3.0f, wave.getCentreY() - v / 2, 2.0f, v); (f >= 0 && (float) i / (float) nb <= f ? a : b).addWithoutMerging (q); }
        g.setColour (col.withAlpha (f >= 0 ? 0.4f : 0.8f)); g.fillRectList (b); g.setColour (col.brighter (0.25f)); g.fillRectList (a);
    }
    r.removeFromLeft (2); r = r.reduced (0, 4);
    auto top = r.removeFromTop (r.getHeight() / 2 + 1);
    g.setColour (ink); g.setFont (look::font (13.5f, juce::Font::bold)); g.drawText (s->getProperty ("n", "").toString(), top, juce::Justification::centredLeft, true);
    g.setColour (col); g.fillRoundedRectangle ((float) r.getX(), (float) r.getCentreY() - 3.5f, 7.0f, 7.0f, 2.0f);
    juce::String tags = inst; const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
    if (s->getProperty ("s", "").toString().isNotEmpty()) tags << dot << s->getProperty ("s", "").toString();
    const auto gnr = s->getProperty ("g", "").toString(); if (gnr.isNotEmpty() && gnr != "Unsorted") tags << dot << gnr;
    g.setColour (muted); g.setFont (look::font (11.5f)); g.drawText (tags, r.withTrimmedLeft (13), juce::Justification::centredLeft, true);
}

void SoundRow::mouseDown (const juce::MouseEvent& e)
{
    dragged = false;
    if (e.mods.isPopupMenu()) { dragged = true; owner.rowMenu (row); return; }
    owner.rowPressed (row, e.mods);   // sound starts on press, not release
}

void SoundRow::mouseDrag (const juce::MouseEvent& e)
{
    if (dragged || e.getDistanceFromDragStart() < 8) return;
    const auto files = owner.dragFiles (row);
    if (files.isEmpty()) return;
    dragged = true;
    juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this);
}

/* ---------- the window ---------- */
CrateBridgeEditor::CrateBridgeEditor (CrateBridgeProcessor& p) : AudioProcessorEditor (p), selectedSound (p.uiSelected), proc (p), strip (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (strip);
    studio::setupSlider (volume, 0.0, 1.5, proc.gain->get());
    volume.onValueChange = [this] { proc.gain->setValueNotifyingHost (proc.gain->convertTo0to1 ((float) volume.getValue())); };
    addAndMakeVisible (volume);
    volLabel.setText ("Volume", juce::dontSendNotification);
    volLabel.setColour (juce::Label::textColourId, muted);
    volLabel.setFont (look::font (12.0f));
    addAndMakeVisible (volLabel);
    for (auto* t : { &sync, &matchKey }) addAndMakeVisible (*t);
    sync.setToggleState (proc.syncToHost->get(), juce::dontSendNotification);
    sync.onClick = [this] { proc.syncToHost->setValueNotifyingHost (sync.getToggleState() ? 1.0f : 0.0f); };
    matchKey.setToggleState (proc.matchKey, juce::dontSendNotification);
    matchKey.setTooltip ("Sounds you audition, and the tools, follow the session key (from Live's Crate Key device, or Crate). Loops keep their length.");
    matchKey.onClick = [this] { proc.matchKey = matchKey.getToggleState(); updateOffer(); };
    // pick the key to follow yourself, or leave it on Auto (Live's Crate Key device, then Crate)
    addAndMakeVisible (keyPick);
    keyPick.setTooltip ("The key sounds and tools follow. Auto uses Live's Crate Key device, or Crate's key. Key of my MIDI learns it from the notes you play into the Bridge (Logic, FL, Bitwig...)");
    keyPick.addItem ("Auto key", 1);
    keyPick.addItem ("Key of my MIDI", 2);
    for (int i = 0; i < 12; ++i) { keyPick.addItem (juce::String (keyNames[i]) + " minor", 100 + i * 2); keyPick.addItem (juce::String (keyNames[i]) + " major", 101 + i * 2); }
    {
        int sel = 1;
        for (int i = 0; i < 12; ++i) for (int m = 0; m < 2; ++m) if (proc.manualKey == juce::String (keyNames[i]) + (m ? " major" : " minor")) sel = 100 + i * 2 + m;
        if (proc.keyFromMidi.load()) sel = 2;
        keyPick.setSelectedId (sel, juce::dontSendNotification);
    }
    keyPick.onChange = [this]
    {
        const int id = keyPick.getSelectedId();
        proc.keyFromMidi = id == 2;   // for Logic and other DAWs that don't share their key: learn it from the notes you play
        proc.manualKey = id >= 100 ? juce::String (keyNames[(id - 100) / 2]) + ((id - 100) % 2 ? " major" : " minor") : juce::String();
        if (proc.manualKey.isNotEmpty()) { proc.matchKey = true; matchKey.setToggleState (true, juce::dontSendNotification); }
        updateOffer();
    };
    sync.setTooltip ("Loops play in time with your DAW");
    stop.setButtonText ("Stop all");
    stop.setTooltip ("Stop everything the Bridge is playing: the loop, sampler notes and MIDI out");
    stop.onClick = [this] { proc.stopAll(); playingRow = -1; list.repaint(); };
    addAndMakeVisible (tmBtn);
    tmBtn.setTooltip ("Loops at normal, half or double time. Crate follows this too.");
    tmBtn.onClick = [this]
    {
        proc.setTimeMode ((proc.getTimeMode() + 1) % 3);
        updateTimeBtn();
        if (playingRow >= 0 && proc.isSounding() && proc.currentTag() == 0) { const int r = playingRow; playingRow = -1; play (r); }
    };
    updateTimeBtn();
    addAndMakeVisible (stop);

    offerText.setColour (juce::Label::textColourId, ink);
    offerText.setFont (look::font (12.5f));
    addChildComponent (offerText);
    addChildComponent (studio::primary (&offerYes));
    addChildComponent (offerNo);
    offerYes.onClick = [this] { proc.matchKey = true; matchKey.setToggleState (true, juce::dontSendNotification); updateOffer(); };
    offerNo.onClick = [this] { proc.dismissedKey = proc.getSessionKey(); updateOffer(); };

    search.setTextToShowWhenEmpty ("Search: dark 808, shaker, impact, Am keys ...", muted);
    search.setFont (look::font (14.0f));
    search.setIndents (12, 0); search.setJustification (juce::Justification::centredLeft);
    search.onTextChange = [this] { if (! browserOn()) { showTab (0); search.grabKeyboardFocus(); } refilter(); };
    search.onReturnKey = [this] { playingRow = -1; step (1); };
    search.onEscapeKey = [this] { search.setText ({}); };
    addAndMakeVisible (search);

    for (auto* name : instruments)
    {
        const juce::String n (name);
        auto* b = instChips.add (new Chip (n == "All" ? juce::String ("All sounds") : n, instColour (n)));
        b->setToggleState (n == inst, juce::dontSendNotification);
        b->onClick = [this, n] { inst = (inst == n && n != "All") ? juce::String ("All") : n; sub = "All"; for (int i = 0; i < instChips.size(); ++i) instChips[i]->setToggleState (juce::String (instruments[i]) == inst, juce::dontSendNotification); rebuildSubChips(); refilter(); };
        addAndMakeVisible (b);
    }
    const char* kinds[] = { "All", "Loops", "One-shots" };
    for (int i = 0; i < 3; ++i)
    {
        auto* c = kindChips.add (new Chip (kinds[i]));
        c->setToggleState (i == 0, juce::dontSendNotification);
        c->onClick = [this, i] { kind = i; for (int k = 0; k < kindChips.size(); ++k) kindChips[k]->setToggleState (k == i, juce::dontSendNotification); rebuildSubChips(); refilter(); };
        addAndMakeVisible (c);
    }
    addAndMakeVisible (favBtn); addAndMakeVisible (recentBtn); recentBtn.soft = true; recentBtn.setTooltip ("Only what you have played in this Bridge"); recentBtn.onClick = [this] { recentOnly = ! recentOnly; recentBtn.setToggleState (recentOnly, juce::dontSendNotification); refilter(); }; favBtn.soft = true; for (auto* c : kindChips) c->soft = true;
    favBtn.onClick = [this] { favOnly = ! favOnly; favBtn.setToggleState (favOnly, juce::dontSendNotification); refilter(); };
    for (auto* c : { &genreBox, &vibeBox, &keyBox, &bpmBox, &sortBox }) { addAndMakeVisible (*c); c->onChange = [this] { refilter(); }; }
    genreBox.setVisible (false); vibeBox.setVisible (false);   // shown as chips instead
    addAndMakeVisible (moreBtn);
    addAndMakeVisible (fltBtn); addChildComponent (fltClear);
    for (auto* l : { &laneInst, &laneSub, &laneGenre, &laneVibe }) addChildComponent (*l);
    for (auto& b : menuBtn) { addChildComponent (b); b.onClick = [this, &b] { const int k = (int) (&b - menuBtn); auto& chips = k == 0 ? subChips : k == 1 ? genreChips : vibeChips; juce::PopupMenu m; for (auto* c : chips) { juce::PopupMenu::Item it (c->label()); it.itemID = m.getNumItems() + 1; it.shortcutKeyDescription = c->count(); it.isTicked = c->getToggleState(); m.addItem (it); }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (b).withMaximumNumColumns (3), [sp = juce::Component::SafePointer<CrateBridgeEditor> (this), k] (int i) { if (sp == nullptr || i <= 0) return; auto& ch = k == 0 ? sp->subChips : k == 1 ? sp->genreChips : sp->vibeChips; if (i <= ch.size() && ch[i - 1]->onClick) { auto f = ch[i - 1]->onClick; f(); } }); }; }
    layoutKind = juce::jlimit (0, 3, layoutFile().loadFileAsString().getIntValue()); Chip::flat = layoutKind != Original;
    addAndMakeVisible (layBtn); layBtn.setTooltip ("How the filters are laid out. Every Bridge window uses the same one");
    layBtn.onClick = [this] { juce::PopupMenu m; const char* n[] = { "Slim: each filter on its own thin line", "Columns: filters as lists side by side", "Menus: one row, with a menu for each filter", "Original: the larger buttons from before" }; for (int i = 0; i < 4; ++i) m.addItem (i + 1, n[i], true, i == layoutKind); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (layBtn), [sp = juce::Component::SafePointer<CrateBridgeEditor> (this)] (int i) { if (sp != nullptr && i > 0) sp->setLayout (i - 1); }); };
    fltBtn.setTooltip ("Fold the filters away to see more sounds, or bring them back. Filters you've set keep working");
    fltBtn.onClick = [this] { proc.showFilters = ! proc.showFilters; showFilterControls(); resized(); };
    fltClear.setTooltip ("Turn every filter off");
    fltClear.onClick = [this] { clearFilters(); };
    moreBtn.setClickingTogglesState (false);
    moreBtn.setToggleState (showMore, juce::dontSendNotification);
    moreBtn.setTooltip ("Show or hide the genre and vibe chips");
    moreBtn.onClick = [this] { showMore = ! showMore; moreBtn.setToggleState (showMore, juce::dontSendNotification); for (auto* c : genreChips) c->setVisible (showMore && tab == 0); for (auto* c : vibeChips) c->setVisible (showMore && tab == 0); resized(); };
    keyBox.addItem ("Any key", 1); keyBox.addItem ("Fits the session key", 2);
    for (int i = 0; i < 12; ++i) keyBox.addItem (juce::String (keyNames[i]) + " (either mode)", 10 + i);
    keyBox.setSelectedId (1, juce::dontSendNotification);
    const char* bpms[] = { "Any tempo", "Near the DAW tempo", "Under 90", "90 - 110", "110 - 130", "130 - 150", "150 - 180" };
    for (int i = 0; i < 7; ++i) bpmBox.addItem (bpms[i], i + 1);
    bpmBox.setSelectedId (1, juce::dontSendNotification);
    const char* sorts[] = { "Sort: name", "Sort: tempo", "Sort: key", "Sort: favourites first", "Goes with your clip" };
    for (int i = 0; i < 5; ++i) sortBox.addItem (sorts[i], i + 1);
    sortBox.setItemEnabled (5, false);
    sortBox.setSelectedId (1, juce::dontSendNotification);
    rebuildOptions();

    srcBox.setTooltip ("Look inside one source folder, or one folder inside it");
    addAndMakeVisible (srcBox);
    srcBox.onChange = [this] { refilter(); };
    rebuildSources();
    prevBtn.setButtonText (juce::String::fromUTF8 ("\xe2\x97\x80"));
    nextBtn.setButtonText (juce::String::fromUTF8 ("\xe2\x96\xb6"));
    prevBtn.setTooltip ("Previous sound in the list (or the Up arrow)");
    nextBtn.setTooltip ("Next sound in the list (or the Down arrow). Pattern and Sampler pick it up too");
    prevBtn.onClick = [this] { step (-1); };
    nextBtn.onClick = [this] { step (1); };
    dawBtn.setToggleState (proc.followDaw, juce::dontSendNotification);
    dawBtn.setTooltip ("A loop made in Pattern, Sampler, Stack or Chords starts and stops with your DAW, the way Crate's arrangement does");
    dawBtn.onClick = [this] { proc.followDaw = dawBtn.getToggleState(); };
    for (juce::Component* c : { (juce::Component*) &prevBtn, (juce::Component*) &nextBtn, (juce::Component*) &dawBtn }) addAndMakeVisible (c);
    setWantsKeyboardFocus (true);

    addChildComponent (side); addChildComponent (divider); addAndMakeVisible (splitBtn); addAndMakeVisible (digBtn); addAndMakeVisible (simBtn);
    splitBtn.setToggleState (proc.uiSplit, juce::dontSendNotification); splitBtn.setTooltip ("Keep the browser open beside the tool, so you can try sounds in it without switching back and forth");
    splitBtn.onClick = [this] { proc.uiSplit = splitBtn.getToggleState(); applyVisible(); resized(); repaint(); };
    divider.moved = [this] (int x) { proc.uiToolW = getWidth() - 14 - x - 5; resized(); repaint(); }; divider.reset = [this] { proc.uiToolW = 0; resized(); repaint(); };
    digBtn.setTooltip ("Play a random sound from the ones showing. Keep pressing it to dig"); digBtn.onClick = [this] { dig(); };
    simBtn.setTooltip ("Find sounds like the one you played last"); simBtn.onClick = [this] { if (selectedSound.isObject()) similarTo (selectedSound); else { strip.extra = "Play a sound first, then press Similar"; strip.repaint(); } };
    strip.onPlay = [this] { if (proc.isSounding()) { proc.stopSound(); playingRow = -1; list.repaint(); } else if (selectedSound.isObject()) { const int r = juce::jmax (0, anchor); playingRow = -1; if (soundAt (r) != nullptr && soundAt (r)->getProperty ("p", "") == selectedSound.getProperty ("p", "")) play (r); else proc.auditionFile (selectedSound, semisFor (selectedSound)); } };
    list.setRowHeight (46);
    list.setWantsKeyboardFocus (false);
    list.setOutlineThickness (0);
    addAndMakeVisible (list);

    const char* tabNames[] = { "Browse", "Pattern", "Sampler", "Stack", "Chords", "Sketch", "FX" };
    for (int i = 0; i < 7; ++i)
    {
        auto* b = tabs.add (new juce::TextButton (tabNames[i]));
        b->setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        b->setColour (juce::TextButton::buttonOnColourId, panel2);
        b->setColour (juce::TextButton::textColourOffId, muted);
        b->setColour (juce::TextButton::textColourOnId, ink);
        b->onClick = [this, i] { showTab (i == tab ? 0 : i); };
        addAndMakeVisible (b);
    }
    for (juce::Component* c : { (juce::Component*) &pattern, (juce::Component*) &chop, (juce::Component*) &stack, (juce::Component*) &chords, (juce::Component*) &sketch, (juce::Component*) &fxTool })
        tools.add (c);
    for (auto* t : tools) addChildComponent (t);
    auto toSketch = [sk = &sketch, ed = juce::Component::SafePointer<CrateBridgeEditor> (this)] (const studio::SketchClip& c)
    {   // no raw editor pointer: the tools outlive the window
        sk->addClip (c);
        if (ed != nullptr) { ed->tabs[5]->setButtonText ("Sketch +"); juce::Timer::callAfterDelay (1200, [ed] { if (ed != nullptr) ed->tabs[5]->setButtonText ("Sketch"); }); }
    };
    pattern.toSketch = toSketch;
    chop.toSketch = toSketch;
    stack.toSketch = toSketch;
    chords.toSketch = toSketch;

    setResizable (true, true);
    { const int t0 = proc.uiTab, w0 = proc.uiW, h0 = proc.uiH; setResizeLimits (560, 560, 2200, 1800); setSize (juce::jlimit (560, 2200, w0), juce::jlimit (560, 1800, h0)); showTab (juce::jlimit (0, 6, t0)); }
    rebuildSubChips();
    refilter();
    updateOffer();
    startTimerHz (30);   // smoother playheads and meters
}

const juce::var* CrateBridgeEditor::soundAt (int row) const
{
    const auto* arr = proc.getLibrary().getProperty ("sounds", juce::var()).getArray();
    const int idx = libIndexAt (row);
    return arr != nullptr && idx >= 0 && idx < arr->size() ? &arr->getReference (idx) : nullptr;
}

juce::String CrateBridgeEditor::keyFor (const juce::var& s) const
{
    const auto k = s.getProperty ("key", "").toString();
    if (k.isEmpty()) return {};
    if ((bool) s.getProperty ("nt", false)) return k + " note";
    return k + ((int) s.getProperty ("m", 0) ? " maj" : " min");
}

// how far to move a sound to sit in the session key (the same relative-key rule as Crate)
double CrateBridgeEditor::semisFor (const juce::var& s) const
{
    int root = -1; bool major = false;
    if (! proc.matchKey || ! proc.sessionKey (root, major)) return 0.0;
    const int from = keyIndex (s.getProperty ("key", "").toString());
    if (from < 0) return 0.0;
    return mus::semisToKey (from, (int) s.getProperty ("m", 0) != 0, (bool) s.getProperty ("nt", false), root, major);
}

void CrateBridgeEditor::rowPressed (int row, const juce::ModifierKeys& mods)
{
    grabKeyboardFocus();
    const int idx = libIndexAt (row);
    if (idx < 0) return;
    if (mods.isCommandDown()) { if (picked.contains (idx)) picked.removeFirstMatchingValue (idx); else picked.add (idx); anchor = row; }
    else if (mods.isShiftDown() && anchor >= 0)
    {
        picked.clearQuick();
        for (int r = juce::jmin (anchor, row); r <= juce::jmax (anchor, row); ++r) picked.add (libIndexAt (r));
    }
    else { picked.clearQuick(); picked.add (idx); anchor = row; }
    strip.extra = picked.size() > 1 ? juce::String (picked.size()) + " selected: drag any of them to bring them all into your DAW" : juce::String();
    if (mods.isCommandDown() || mods.isShiftDown()) { list.repaint(); strip.repaint(); return; }
    play (row);
}

void CrateBridgeEditor::paintOverChildren (juce::Graphics& g)
{
    if (dropHover)
        {   // drop target: the whole window
            g.setColour (violet.withAlpha (0.12f));
            g.fillRoundedRectangle (getLocalBounds().reduced (6).toFloat(), 14.0f);
            g.setColour (violet);
            g.drawRoundedRectangle (getLocalBounds().reduced (6).toFloat(), 14.0f, 2.0f);
            g.setFont (look::font (15.0f, juce::Font::bold));
            g.drawText ("Drop to find sounds that go with this clip", getLocalBounds().removeFromBottom (60), juce::Justification::centred);
        }
}

void CrateBridgeEditor::updateTimeBtn()
{
    const int m = proc.getTimeMode();
    tmBtn.setButtonText (m == 1 ? "1/2x" : m == 2 ? "2x" : "1x");
    tmBtn.setToggleState (m != 0, juce::dontSendNotification);
}

bool CrateBridgeEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (juce::File (f).hasFileExtension ("wav;aif;aiff;mp3;flac;ogg;m4a")) return true;
    return false;
}

void CrateBridgeEditor::filesDropped (const juce::StringArray& files, int x, int y)
{
    dropHover = false;
    if (tab >= 1 && tab <= 3 && tools[tab - 1]->getBounds().contains (x, y))   // one of your own sounds, dropped on the open tool
        if (const auto* arr = proc.getLibrary().getProperty ("sounds", juce::var()).getArray())
        {
            juce::Array<juce::var> in; for (auto& s : *arr) if (files.contains (s.getProperty ("p", "").toString())) in.add (s);
            if (! in.isEmpty()) { for (auto& s : in) useIn (tab, s); repaint(); return; }
        }
    for (auto& f : files)
    {
        juce::File file (f);
        if (! file.hasFileExtension ("wav;aif;aiff;mp3;flac;ogg;m4a")) continue;
        if (! proc.isCrateConnected()) { strip.extra = "Open Crate (with Bridge on) to find sounds that go with " + file.getFileName(); break; }
        proc.requestMatch (file);
        strip.extra = "Crate is finding sounds that go with " + file.getFileNameWithoutExtension() + "...";
        break;
    }
    repaint();
}

juce::StringArray CrateBridgeEditor::dragFiles (int row)
{
    juce::StringArray files;
    const auto* arr = proc.getLibrary().getProperty ("sounds", juce::var()).getArray();
    if (arr == nullptr) return files;
    const int idx = libIndexAt (row);
    if (picked.size() > 1 && picked.contains (idx))
    {
        for (int i : picked) if (i >= 0 && i < arr->size()) { juce::File f (arr->getReference (i).getProperty ("p", "").toString()); if (f.existsAsFile()) files.add (f.getFullPathName()); }
    }
    else if (idx >= 0 && idx < arr->size())
    {
        juce::File f (arr->getReference (idx).getProperty ("p", "").toString());
        if (f.existsAsFile()) files.add (f.getFullPathName());
    }
    if (! files.isEmpty()) proc.noteUsed (files);
    return files;
}

void CrateBridgeEditor::play (int row)
{
    const auto* s = soundAt (row);
    if (s == nullptr) return;
    if (playingRow == row && proc.isSounding() && proc.currentTag() == 0) { proc.stopSound(); playingRow = -1; list.repaint(); return; }
    selectedSound = *s;
    playingRow = row; strip.extra = picked.size() > 1 ? strip.extra : juce::String();
    { const auto p = s->getProperty ("p", "").toString(); proc.recents.removeString (p); proc.recents.insert (0, p); proc.recents.removeRange (200, 1000); }
    if (proc.samplerOwner == 0) proc.samplerFromSound (*s);   // your DAW's MIDI plays what you pick

    // Pattern and Sampler use what you pick (unless locked); a pattern or sampler that's playing carries on with the new sound
    pattern.onSelection (*s);
    chop.onSelection (*s);
    if ((pattern.isFollowing() && proc.currentTag() == studio::tagPattern && ! studio::isLoop (*s))
        || (chop.isFollowing() && proc.currentTag() == studio::tagChop)) { list.repaint(); return; }

    const double semis = semisFor (*s);
    const bool loop = s->getProperty ("k", "") == juce::var ("loop");

    // with a Sketch lane active, sounds play through that lane's effects (and the master's)
    if (sketch.hasActiveLane())
    {
        juce::AudioBuffer<float> b;
        if (proc.readSound (juce::File (s->getProperty ("p", "").toString()), b))
        {
            if (semis != 0.0) { juce::AudioBuffer<float> t; studio::resampleTo (b, (int) (b.getNumSamples() / std::pow (2.0, semis / 12.0)), t); b = std::move (t); }
            const double beats = loop ? studio::beatsAt (*s, proc.renderBpm()) : 0.0;
            sketch.previewThroughLane (b, loop && beats > 0.0);
            proc.playRendered (std::move (b), s->getProperty ("n", "").toString() + " (" + sketch.activeName() + ")", loop && beats > 0.0, beats, 0);
            list.repaint();
            return;
        }
    }
    proc.auditionFile (*s, semis);
    // get the neighbours ready so arrowing or clicking down the list is instant
    for (int d : { 1, 2, -1 })
        if (const auto* n = soundAt (row + d)) proc.prefetch (*n, semisFor (*n));
    list.repaint();
}

void CrateBridgeEditor::updateOffer()
{
    juce::String src;
    const auto key = proc.getSessionKey (&src);
    offerShown = key.isNotEmpty() && ! proc.matchKey && key != proc.dismissedKey;
    offerText.setText ("Your session is in " + key + " (from " + src + "). Play sounds in that key?", juce::dontSendNotification);
    for (juce::Component* c : { (juce::Component*) &offerText, (juce::Component*) &offerYes, (juce::Component*) &offerNo }) c->setVisible (offerShown);
    matchKey.setTooltip ((key.isNotEmpty() ? "Your session is in " + key + (src.isNotEmpty() ? " (from " + src + "). " : ". ") : juce::String()) + "On: sounds you play, and the tools, follow the session key. Loops keep their length.");
    resized();
}

void CrateBridgeEditor::showTab (int t)
{
    tab = t; proc.uiTab = t;
    for (int i = 0; i < tabs.size(); ++i) tabs[i]->setToggleState (i == t, juce::dontSendNotification);
    applyVisible();
    for (int i = 0; i < tools.size(); ++i) tools[i]->setVisible (t == i + 1);
    if (t == 5) sketch.refreshFromLibrary();
    resized();
    repaint();
}

void CrateBridgeEditor::applyVisible()
{
    const bool b = browserOn(); shownBrowse = b;
    list.setVisible (b); fltBtn.setVisible (b); digBtn.setVisible (b); simBtn.setVisible (b);
    showFilterControls();
}

void CrateBridgeEditor::rebuildSide()
{
    if (! sideOn) return;
    std::vector<SideList::Item> v; auto head = [&] (const char* h) { SideList::Item i; i.text = h; i.head = true; v.push_back (i); };
    head ("SOURCES"); const juce::String cur = srcBox.getSelectedId() > 1 && srcBox.getSelectedId() - 2 < srcPaths.size() ? srcPaths[srcBox.getSelectedId() - 2] : juce::String();
    for (int k = 0; k < srcBox.getNumItems(); ++k)
    {
        const auto raw = srcBox.getItemText (k); const int id = srcBox.getItemId (k), depth = (raw.length() - raw.trimStart().length()) / 4; const auto path = id >= 2 ? srcPaths[id - 2] : juce::String();
        // folders inside a source open when you're in it
        if (depth > 0) { const auto up = path.upToLastOccurrenceOf ("/", false, false); if (! (cur == up || cur.startsWith (up + "/"))) continue; }
        SideList::Item i; i.text = raw.trim().upToLastOccurrenceOf ("  (", false, false); if (id == 1) i.text = "Everything"; else i.count = raw.fromLastOccurrenceOf ("(", false, false).upToFirstOccurrenceOf (")", false, false);
        i.indent = depth; i.on = srcBox.getSelectedId() == id; i.dot = depth == 0 ? (id == 1 ? ink : accent) : line2; i.go = [this, id] { srcBox.setSelectedId (srcBox.getSelectedId() == id ? 1 : id, juce::sendNotificationSync); }; v.push_back (i);
    }
    head ("INSTRUMENTS");
    for (auto* c : instChips) { SideList::Item i; i.text = c->label(); i.count = c->count(); i.dot = c->dot.isTransparent() ? ink : c->dot; i.on = c->getToggleState(); i.dim = c->getAlpha() < 0.9f; i.go = [c] { if (c->onClick) c->onClick(); }; v.push_back (i); }
    side.set (std::move (v));
}

void CrateBridgeEditor::dig()
{
    if (filtered.isEmpty()) return;
    int r = juce::Random::getSystemRandom().nextInt (filtered.size()); if (filtered.size() > 1 && r == playingRow) r = (r + 1) % filtered.size();
    playingRow = -1; picked.clearQuick(); picked.add (libIndexAt (r)); anchor = r; list.scrollToEnsureRowIsOnscreen (r); play (r);
}

// how alike two sounds are: what they are, how they're tagged, their tempo, and the shape of the sound
void CrateBridgeEditor::similarTo (const juce::var& s0)
{
    const auto* arr = proc.getLibrary().getProperty ("sounds", juce::var()).getArray(); if (arr == nullptr) return;
    const juce::var s = s0; auto str = [] (const juce::var& v, const char* k) { return v.getProperty (k, "").toString(); };
    auto shape = [] (const juce::var& v) { std::array<float, 24> o {}; if (const auto* p = v.getProperty ("pk", juce::var()).getArray()) if (p->size() > 0) { float m = 0; for (int i = 0; i < 24; ++i) { o[(size_t) i] = (float) (double) (*p)[i * p->size() / 24]; m += o[(size_t) i]; } m /= 24; float e = 1e-6f; for (auto& x : o) { x -= m; e += x * x; } e = std::sqrt (e); for (auto& x : o) x /= e; } return o; };
    const auto sh = shape (s); juce::StringArray vb; vb.addTokens (str (s, "vb").toLowerCase(), " ,", ""); vb.removeEmptyStrings(); const double b0 = (double) s.getProperty ("b", 0.0);
    std::vector<std::pair<float, juce::String>> r;
    for (auto& t : *arr)
    {
        const auto p = str (t, "p"); if (p == str (s, "p")) continue; float sc = 0;
        if (str (t, "i") == str (s, "i")) sc += 4; if (str (t, "s").isNotEmpty() && str (t, "s") == str (s, "s")) sc += 4; if (str (t, "k") == str (s, "k")) sc += 2; if (str (t, "g") == str (s, "g")) sc += 1.5f;
        const auto tv = str (t, "vb").toLowerCase(); int c = 0; for (auto& w : vb) if (tv.contains (w)) ++c; sc += (float) juce::jmin (3, c) * 0.8f;
        const double b = (double) t.getProperty ("b", 0.0); if (b0 > 0 && b > 0 && std::abs (b - b0) / b0 < 0.06) sc += 1; if (str (s, "key").isNotEmpty() && str (t, "key") == str (s, "key")) sc += 0.7f;
        const auto q = shape (t); float d = 0; for (size_t i = 0; i < 24; ++i) d += sh[i] * q[i]; sc += 3.0f * juce::jmax (0.0f, d); r.push_back ({ sc, p });
    }
    std::stable_sort (r.begin(), r.end(), [] (auto& a, auto& b) { return a.first > b.first; });
    matchRank.clear(); for (int i = 0; i < juce::jmin (60, (int) r.size()); ++i) matchRank.set (r[(size_t) i].second, i);
    clearFilters(); sortBox.setItemEnabled (5, true); sortBox.setSelectedId (5, juce::dontSendNotification); refilter(); list.scrollToEnsureRowIsOnscreen (0);
    strip.extra = "Like " + str (s, "n") + ", closest first. Choose another sort to go back"; strip.repaint();
}

void CrateBridgeEditor::useIn (int toolTab, const juce::var& s)
{
    selectedSound = s; showTab (toolTab);
    if (toolTab == 1) pattern.onSelection (s); else if (toolTab == 2) chop.onSelection (s); else if (toolTab == 3) stack.addLayer (s);
}

void CrateBridgeEditor::rowMenu (int row)
{
    const auto* sp = soundAt (row); if (sp == nullptr) return; const juce::var s = *sp; const bool loop = s.getProperty ("k", "") == juce::var ("loop"); if (! isPicked (row)) { picked.clearQuick(); picked.add (libIndexAt (row)); anchor = row; list.repaint(); }
    juce::PopupMenu m; m.addSectionHeader (s.getProperty ("n", "").toString());
    m.addItem (1, "Play"); m.addItem (2, "Find similar sounds"); m.addSeparator(); m.addItem (3, "Make a pattern with it", ! loop); m.addItem (4, "Open it in the Sampler"); m.addItem (5, "Add it to the Stack"); m.addSeparator(); m.addItem (6, "Only show " + s.getProperty ("i", "").toString().toLowerCase()); m.addItem (7, "Show the file in Finder", juce::File (s.getProperty ("p", "").toString()).existsAsFile());
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [sp2 = juce::Component::SafePointer<CrateBridgeEditor> (this), s, row] (int i)
    {
        if (sp2 == nullptr || i <= 0) return; auto& e = *sp2;
        if (i == 1) { e.playingRow = -1; e.play (row); } else if (i == 2) e.similarTo (s); else if (i <= 5) e.useIn (i - 2, s);
        else if (i == 6) { for (int k = 0; k < e.instChips.size(); ++k) if (juce::String (instruments[k]) == s.getProperty ("i", "").toString() && e.inst != juce::String (instruments[k])) { e.instChips[k]->onClick(); break; } }
        else juce::File (s.getProperty ("p", "").toString()).revealToUser();
    });
}

juce::File CrateBridgeEditor::layoutFile() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Crate Bridge/layout.txt"); }
void CrateBridgeEditor::setLayout (int k)
{
    layoutKind = juce::jlimit (0, 3, k); Chip::flat = layoutKind != Original; layoutFile().getParentDirectory().createDirectory(); layoutFile().replaceWithText (juce::String (layoutKind));
    if (layoutKind == Original) for (auto* a : { &instChips, &subChips, &genreChips, &vibeChips }) for (auto* c : *a) { c->wide = false; if (c->getParentComponent() != this) addChildComponent (c); }
    showFilterControls(); resized(); repaint();
}
void CrateBridgeEditor::menusUI()
{
    const char* n[] = { "Type", "Genre", "Vibe" };
    for (int k = 0; k < 3; ++k) { juce::String v = "Any"; for (auto* c : k == 0 ? subChips : k == 1 ? genreChips : vibeChips) if (c->getToggleState()) v = c->label(); if (k == 0 && inst == "All") v = "Quick picks"; const bool set = k == 0 ? sub != "All" : k == 1 ? genreBox.getSelectedId() > 1 : vibeBox.getSelectedId() > 1;
        menuBtn[k].setButtonText (juce::String (n[k]) + ": " + v + juce::String::fromUTF8 (" \xe2\x96\xbe")); menuBtn[k].setToggleState (set, juce::dontSendNotification); }
}
void CrateBridgeEditor::showFilterControls()
{
    const bool on = browserOn() && proc.showFilters; recentBtn.setVisible (on);
    for (juce::Component* c : { (juce::Component*) &favBtn, (juce::Component*) &moreBtn, (juce::Component*) &keyBox, (juce::Component*) &bpmBox, (juce::Component*) &sortBox, (juce::Component*) &srcBox }) c->setVisible (on);
    for (auto* b : instChips) b->setVisible (on);
    for (auto* b : kindChips) b->setVisible (on);
    for (auto* b : subChips) b->setVisible (on);
    for (auto* b : genreChips) b->setVisible (on && showMore);
    for (auto* b : vibeChips) b->setVisible (on && showMore);
    genreBox.setVisible (false); vibeBox.setVisible (false);
    if (layoutKind != Original)
    {
        moreBtn.setVisible (false); for (auto* a : { &genreChips, &vibeChips }) for (auto* c : *a) c->setVisible (true);
        const bool lanes = on && layoutKind != Menus; laneInst.setVisible (on); for (auto* l : { &laneSub, &laneGenre, &laneVibe }) l->setVisible (lanes); for (auto& b : menuBtn) b.setVisible (on && layoutKind == Menus);
    }
    else { for (auto* l : { &laneInst, &laneSub, &laneGenre, &laneVibe }) l->setVisible (false); for (auto& b : menuBtn) b.setVisible (false); }
    const int n = filtersOn();
    fltBtn.setButtonText ((proc.showFilters ? "Hide filters" : "Show filters") + (n > 0 ? " (" + juce::String (n) + " on)" : juce::String()));
    fltBtn.setToggleState (n > 0, juce::dontSendNotification);
    fltClear.setVisible (browserOn() && n > 0); if (sideOn) { laneInst.setVisible (false); srcBox.setVisible (false); } side.setVisible (sideOn && browserOn());
}
int CrateBridgeEditor::filtersOn() const
{
    return (inst != "All" ? 1 : 0) + (sub != "All" ? 1 : 0) + (kind != 0 ? 1 : 0) + (favOnly ? 1 : 0) + (recentOnly ? 1 : 0) + (genreBox.getSelectedId() > 1 ? 1 : 0) + (vibeBox.getSelectedId() > 1 ? 1 : 0)
         + (keyBox.getSelectedId() > 1 ? 1 : 0) + (bpmBox.getSelectedId() > 1 ? 1 : 0) + (srcBox.getSelectedId() > 1 ? 1 : 0);
}
void CrateBridgeEditor::clearFilters()
{
    inst = "All"; sub = "All"; kind = 0; favOnly = false; favBtn.setToggleState (false, juce::dontSendNotification); recentOnly = false; recentBtn.setToggleState (false, juce::dontSendNotification);
    for (auto* b : { &genreBox, &vibeBox, &keyBox, &bpmBox, &srcBox }) b->setSelectedId (1, juce::dontSendNotification);
    for (int i = 0; i < instChips.size(); ++i) instChips[i]->setToggleState (i == 0, juce::dontSendNotification);
    for (int i = 0; i < kindChips.size(); ++i) kindChips[i]->setToggleState (i == 0, juce::dontSendNotification);
    for (auto* c : genreChips) c->setToggleState (c->getProperties()["facet"].toString().isEmpty(), juce::dontSendNotification);
    for (auto* c : vibeChips) c->setToggleState (c->getProperties()["facet"].toString().isEmpty(), juce::dontSendNotification);
    rebuildSubChips(); refilter();
}

// genre and vibe choices come from what's in the library
void CrateBridgeEditor::rebuildOptions()
{
    const auto g0 = genreBox.getText(), v0 = vibeBox.getText();
    genreBox.clear (juce::dontSendNotification);
    vibeBox.clear (juce::dontSendNotification);
    genreBox.addItem ("Any genre", 1);
    vibeBox.addItem ("Any vibe", 1);
    juce::StringArray gs, vs;
    if (const auto* arr = proc.getLibrary().getProperty ("sounds", juce::var()).getArray())
        for (auto& s : *arr)
        {
            const auto g = s.getProperty ("g", "").toString();
            if (g.isNotEmpty() && g != "Unsorted" && ! gs.contains (g)) gs.add (g);
            juce::StringArray more; more.addTokens (s.getProperty ("gs", "").toString(), "|", "");
            for (auto& x : more) if (x.isNotEmpty() && x != "Unsorted" && ! gs.contains (x)) gs.add (x);
            juce::StringArray v; v.addTokens (s.getProperty ("vb", "").toString(), " ,", "");
            for (auto& x : v) if (x.trim().isNotEmpty() && ! vs.contains (x)) vs.add (x);
        }
    gs.sort (true); vs.sort (true);
    for (int i = 0; i < gs.size(); ++i) genreBox.addItem (gs[i], i + 2);
    for (int i = 0; i < vs.size(); ++i) vibeBox.addItem (vs[i], i + 2);
    genreBox.setSelectedId (1, juce::dontSendNotification);
    vibeBox.setSelectedId (1, juce::dontSendNotification);
    for (int i = 0; i < genreBox.getNumItems(); ++i) if (gs[i] == g0) genreBox.setSelectedId (i + 2, juce::dontSendNotification);
    for (int i = 0; i < vibeBox.getNumItems(); ++i) if (vs[i] == v0) vibeBox.setSelectedId (i + 2, juce::dontSendNotification);
    rebuildFacetChips();
}

void CrateBridgeEditor::rebuildFacetChips()
{
    genreChips.clear(); vibeChips.clear();
    auto make = [this] (juce::ComboBox& box, juce::OwnedArray<Chip>& chips)
    {
        for (int i = 0; i < box.getNumItems(); ++i)
        {
            const auto t = box.getItemText (i);
            auto* c = chips.add (new Chip (i == 0 ? juce::String ("Any") : t));
            c->getProperties().set ("facet", i == 0 ? juce::String() : t);
            c->setToggleState (box.getSelectedId() == box.getItemId (i), juce::dontSendNotification);
            c->onClick = [this, &box, v = i == 0 ? juce::String() : t] { pickFacet (box, v); };
            addChildComponent (c);
            c->setVisible (showMore && proc.showFilters && browserOn());
        }
    };
    make (genreBox, genreChips);
    make (vibeBox, vibeChips);
    if (layoutKind != Original && getWidth() > 0) resized();
}

// clicking a chip picks it; clicking the picked one again goes back to Any
void CrateBridgeEditor::pickFacet (juce::ComboBox& box, const juce::String& v)
{
    int id = 1;
    if (v.isNotEmpty() && box.getText() != v)
        for (int i = 0; i < box.getNumItems(); ++i) if (box.getItemText (i) == v) id = box.getItemId (i);
    box.setSelectedId (id, juce::dontSendNotification);
    auto& chips = &box == &genreBox ? genreChips : vibeChips;
    for (auto* c : chips) c->setToggleState (c->getProperties()["facet"].toString() == (id == 1 ? juce::String() : v), juce::dontSendNotification);
    refilter();
}

bool CrateBridgeEditor::passes (const juce::var& s, const FilterCtx& c, int skip) const
{
    if (skip != 1 && inst != "All" && s.getProperty ("i", "").toString() != inst) return false;
    if (skip != 1 && sub != "All" && s.getProperty ("s", "").toString() != sub && ! ("|" + s.getProperty ("ss", "").toString() + "|").contains ("|" + sub + "|")) return false;
    if (c.srcDir.isNotEmpty() && ! s.getProperty ("p", "").toString().startsWith (c.srcDir)) return false;
    const bool loop = s.getProperty ("k", "") == juce::var ("loop");
    if ((kind == 1 && ! loop) || (kind == 2 && loop)) return false;
    if (recentOnly && ! proc.recents.contains (s.getProperty ("p", "").toString())) return false;
    if (favOnly && ! (bool) s.getProperty ("f", false)) return false;
    if (skip != 2 && c.genre.isNotEmpty() && ! s.getProperty ("g", "").toString().equalsIgnoreCase (c.genre) && ! ("|" + s.getProperty ("gs", "").toString().toLowerCase() + "|").contains ("|" + c.genre.toLowerCase() + "|")) return false;
    if (skip != 3 && c.vibe.isNotEmpty() && ! s.getProperty ("vb", "").toString().containsIgnoreCase (c.vibe)) return false;
    const auto key = s.getProperty ("key", "").toString();
    if (c.keySel == 2)
    {
        if (key.isNotEmpty() && c.hasKey && mus::semisToKey (keyIndex (key), (int) s.getProperty ("m", 0) != 0, (bool) s.getProperty ("nt", false), c.root, c.major) != 0) return false;
    }
    else if (c.keySel >= 10 && key != keyNames[c.keySel - 10]) return false;
    const double b = (double) s.getProperty ("b", 0.0);
    if (c.bpmSel > 1)
    {
        if (! loop || b <= 0.0) return false;
        const double hb = c.hostBpm;
        if (c.bpmSel == 2 && std::abs (b - hb) / hb > 0.08 && std::abs (b * 2 - hb) / hb > 0.04 && std::abs (b / 2 - hb) / hb > 0.04) return false;
        const double lo[] = { 0, 0, 0, 90, 110, 130, 150 }, hi[] = { 999, 999, 90, 110, 130, 150, 180 };
        if (c.bpmSel >= 3 && (b < lo[c.bpmSel - 1] || b >= hi[c.bpmSel - 1])) return false;
    }
    if (! c.words.isEmpty())
    {
        juce::String hay = (s.getProperty ("n", "").toString() + " " + s.getProperty ("i", "").toString() + " " + s.getProperty ("s", "").toString() + " " + s.getProperty ("g", "").toString() + " "
                            + s.getProperty ("vb", "").toString() + " " + key + ((int) s.getProperty ("m", 0) ? " maj major" : " min minor") + (loop ? " loop" : " one-shot oneshot")).toLowerCase();
        for (auto& w : c.words)
        {
            juce::String ww = w;
            if (ww.endsWithChar ('s') && ww.length() > 3 && ! hay.contains (ww)) ww = ww.dropLastCharacters (1);
            if (! hay.contains (ww)) return false;
        }
    }
    return true;
}

// source folders (from Crate) and the folders inside them, two levels down, for digging
void CrateBridgeEditor::rebuildSources()
{
    const juce::String keep = srcBox.getSelectedId() > 1 && srcBox.getSelectedId() - 2 < srcPaths.size() ? srcPaths[srcBox.getSelectedId() - 2] : juce::String();
    srcBox.clear (juce::dontSendNotification);
    srcPaths.clearQuick();
    srcBox.addItem ("All folders", 1);
    const auto* arr = proc.getLibrary().getProperty ("sounds", juce::var()).getArray();
    juce::StringArray roots;
    if (const auto* rs = proc.getLibrary().getProperty ("roots", juce::var()).getArray())
        for (auto& r : *rs) { auto p = r.toString().trimCharactersAtEnd ("/"); if (p.isNotEmpty()) roots.addIfNotAlreadyThere (p); }
    if (arr == nullptr) { srcBox.setSelectedId (1, juce::dontSendNotification); return; }
    if (roots.isEmpty())
    {   // an older library.json: the folders that hold the sounds
        for (auto& s : *arr) { const auto p = juce::File (s.getProperty ("p", "").toString()).getParentDirectory().getParentDirectory().getFullPathName(); if (p.length() > 1) roots.addIfNotAlreadyThere (p); if (roots.size() > 40) break; }
    }
    roots.sort (true);
    // count the sounds under each folder, one and two levels below a source
    juce::HashMap<juce::String, int> counts;
    for (auto& s : *arr)
    {
        const auto p = s.getProperty ("p", "").toString();
        for (auto& r : roots)
        {
            if (! p.startsWith (r + "/")) continue;
            counts.set (r, counts[r] + 1);
            juce::StringArray parts; parts.addTokens (p.substring (r.length() + 1), "/", "");
            if (parts.size() > 1) { const auto a = r + "/" + parts[0]; counts.set (a, counts[a] + 1); }
            if (parts.size() > 2) { const auto b = r + "/" + parts[0] + "/" + parts[1]; counts.set (b, counts[b] + 1); }
            break;
        }
    }
    juce::StringArray all;
    for (juce::HashMap<juce::String, int>::Iterator it (counts); it.next();) all.add (it.getKey());
    all.sort (true);
    int id = 2, sel = 1;
    for (auto& r : roots)
    {
        if (counts[r] == 0) continue;
        srcBox.addItem (juce::File (r).getFileName() + "  (" + juce::String (counts[r]) + ")", id); srcPaths.add (r); if (r == keep) sel = id; ++id;
        for (auto& a : all)
        {
            if (! a.startsWith (r + "/")) continue;
            const int depth = juce::StringArray::fromTokens (a.substring (r.length() + 1), "/", "").size();
            srcBox.addItem (juce::String::repeatedString ("    ", depth) + juce::File (a).getFileName() + "  (" + juce::String (counts[a]) + ")", id);
            srcPaths.add (a); if (a == keep) sel = id; ++id;
        }
    }
    srcBox.setSelectedId (sel, juce::dontSendNotification);
}

// the next or previous sound in the list: selected and heard (and picked up by Pattern and Sampler)
void CrateBridgeEditor::step (int d)
{
    if (filtered.isEmpty()) return;
    int row = playingRow >= 0 ? playingRow : anchor;
    row = row < 0 ? (d > 0 ? 0 : filtered.size() - 1) : juce::jlimit (0, filtered.size() - 1, row + d);
    if (row == playingRow && proc.isSounding()) return;
    picked.clearQuick(); picked.add (libIndexAt (row)); anchor = row;
    list.scrollToEnsureRowIsOnscreen (row);
    play (row);
}

bool CrateBridgeEditor::keyPressed (const juce::KeyPress& k)
{
    if (search.hasKeyboardFocus (false) && (k == juce::KeyPress::leftKey || k == juce::KeyPress::rightKey)) return false;
    if (k == juce::KeyPress::downKey || k == juce::KeyPress::rightKey) { step (1); return true; }
    if (k == juce::KeyPress::upKey || k == juce::KeyPress::leftKey) { step (-1); return true; }
    return false;
}

// type chips for the chosen instrument, or quick types across instruments
void CrateBridgeEditor::rebuildSubChips()
{
    subChips.clear();
    const auto* arr = proc.getLibrary().getProperty ("sounds", juce::var()).getArray();
    if (arr == nullptr) { resized(); return; }
    auto count = [&] (const juce::String& i, const juce::String& sb) { int n = 0; for (auto& s : *arr) if (s.getProperty ("i", "").toString() == i && (s.getProperty ("s", "").toString() == sb || ("|" + s.getProperty ("ss", "").toString() + "|").contains ("|" + sb + "|"))) ++n; return n; };
    if (inst == "All")
    {
        for (auto& q : quick)
        {
            const int n = count (q[0], q[1]);
            if (n == 0) continue;
            auto* c = subChips.add (new Chip (juce::String (q[2]) + "  " + juce::String (n), instColour (q[0])));
            const juce::String qi (q[0]), qs (q[1]);
            c->onClick = [this, qi, qs] { inst = qi; sub = qs; for (int i = 0; i < instChips.size(); ++i) instChips[i]->setToggleState (juce::String (instruments[i]) == inst, juce::dontSendNotification); rebuildSubChips(); refilter(); };
            addAndMakeVisible (c);
        }
    }
    else
    {
        juce::StringArray subs;
        for (auto& s : *arr) if (s.getProperty ("i", "").toString() == inst)
        {
            const auto sb = s.getProperty ("s", "").toString(); if (sb.isNotEmpty() && ! subs.contains (sb)) subs.add (sb);
            juce::StringArray more; more.addTokens (s.getProperty ("ss", "").toString(), "|", "");
            for (auto& x : more) if (x.isNotEmpty() && ! subs.contains (x)) subs.add (x);
        }
        subs.sort (true);
        if (! subs.isEmpty())
        {
            auto* all = subChips.add (new Chip ("All " + inst.toLowerCase()));
            all->setToggleState (sub == "All", juce::dontSendNotification);
            all->onClick = [this] { sub = "All"; rebuildSubChips(); refilter(); };
            addAndMakeVisible (all);
            for (auto& sb : subs)
            {
                auto* c = subChips.add (new Chip (sb + "  " + juce::String (count (inst, sb))));
                c->setToggleState (sub == sb, juce::dontSendNotification);
                c->onClick = [this, sb] { sub = (sub == sb ? juce::String ("All") : sb); rebuildSubChips(); refilter(); };
                addAndMakeVisible (c);
            }
        }
    }
    for (auto* c : subChips) c->setVisible (browserOn() && proc.showFilters);
    resized();
}

void CrateBridgeEditor::refilter()
{
    filtered.clearQuick();
    const auto* arr = proc.getLibrary().getProperty ("sounds", juce::var()).getArray();
    if (arr != nullptr)
    {
        FilterCtx c;
        c.words.addTokens (search.getText().toLowerCase(), " ,", "");
        c.words.removeEmptyStrings();
        c.genre = genreBox.getSelectedId() > 1 ? genreBox.getText() : juce::String();
        const int si = srcBox.getSelectedId() - 2;
        c.srcDir = si >= 0 && si < srcPaths.size() ? srcPaths[si] + "/" : juce::String();
        c.vibe = vibeBox.getSelectedId() > 1 ? vibeBox.getText() : juce::String();
        c.keySel = keyBox.getSelectedId(); c.bpmSel = bpmBox.getSelectedId();
        c.hostBpm = proc.renderBpm();
        c.hasKey = proc.sessionKey (c.root, c.major);
        juce::HashMap<juce::String, int> instN, genreN, vibeN;
        int allN = 0;
        for (int i = 0; i < arr->size(); ++i)
        {
            const auto& s = arr->getReference (i);
            if (passes (s, c, 1)) { ++allN; const auto in = s.getProperty ("i", "").toString(); instN.set (in, instN[in] + 1); }
            if (passes (s, c, 2))
            {
                juce::StringArray gs; gs.add (s.getProperty ("g", "").toString()); gs.addTokens (s.getProperty ("gs", "").toString(), "|", "");
                gs.removeEmptyStrings(); gs.removeDuplicates (true);
                for (auto& g : gs) genreN.set (g.toLowerCase(), genreN[g.toLowerCase()] + 1);
            }
            if (passes (s, c, 3))
            {
                juce::StringArray vs; vs.addTokens (s.getProperty ("vb", "").toString().toLowerCase(), " ,", ""); vs.removeEmptyStrings(); vs.removeDuplicates (true);
                for (auto& v : vs) vibeN.set (v, vibeN[v] + 1);
            }
            if (sortBox.getSelectedId() == 5 && ! matchRank.contains (s.getProperty ("p", "").toString())) continue;
            if (passes (s, c, 0)) filtered.add (i);
        }
        // counts on the chips, like Crate: what you'd get if you clicked it
        for (int i = 0; i < instChips.size() && instruments[i] != nullptr; ++i)
        {
            const juce::String n (instruments[i]);
            const int k = n == "All" ? allN : instN[n];
            instChips[i]->setButtonText ((n == "All" ? juce::String ("All sounds") : n) + "  " + juce::String (k));
            instChips[i]->setAlpha (k > 0 || n == "All" || n == inst ? 1.0f : 0.45f);
        }
        for (auto* ch : genreChips) { const auto f = ch->getProperties()["facet"].toString(); if (f.isNotEmpty()) { const int k = genreN[f.toLowerCase()]; ch->setButtonText (f + "  " + juce::String (k)); ch->setAlpha (k > 0 || ch->getToggleState() ? 1.0f : 0.4f); } }
        if (layoutKind != Original) juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<CrateBridgeEditor> (this)] { if (sp != nullptr) { for (auto* l : { &sp->laneInst, &sp->laneSub, &sp->laneGenre, &sp->laneVibe }) l->layout(); sp->menusUI(); } });
        for (auto* ch : vibeChips) { const auto f = ch->getProperties()["facet"].toString(); if (f.isNotEmpty()) { const int k = vibeN[f.toLowerCase()]; ch->setButtonText (f + "  " + juce::String (k)); ch->setAlpha (k > 0 || ch->getToggleState() ? 1.0f : 0.4f); } }
        const int sort = sortBox.getSelectedId();
        struct Cmp
        {
            const juce::Array<juce::var>* a; int mode; const juce::HashMap<juce::String, int>* rank;
            int compareElements (int x, int y) const
            {
                const auto& s = a->getReference (x); const auto& t = a->getReference (y);
                if (mode == 5) return (*rank)[s.getProperty ("p", "").toString()] - (*rank)[t.getProperty ("p", "").toString()];
                if (mode == 2) { const double d = (double) s.getProperty ("b", 0.0) - (double) t.getProperty ("b", 0.0); if (std::abs (d) > 0.01) return d < 0 ? -1 : 1; }
                if (mode == 3) { const int c = s.getProperty ("key", "").toString().compare (t.getProperty ("key", "").toString()); if (c != 0) return c; }
                if (mode == 4) { const int f = (int) (bool) t.getProperty ("f", false) - (int) (bool) s.getProperty ("f", false); if (f != 0) return f; }
                return s.getProperty ("n", "").toString().compareNatural (t.getProperty ("n", "").toString());
            }
        };
        Cmp cmp { arr, sort, &matchRank };
        filtered.sort (cmp);
    }
    playingRow = -1;
    list.updateContent();
    list.repaint();
    showFilterControls();
    rebuildSide();
    if (browserOn() && getWidth() > 0) resized();   // chip labels carry counts now, so their widths change
}

juce::Component* CrateBridgeEditor::refreshComponentForRow (int row, bool selected, juce::Component* existing)
{
    auto* r = dynamic_cast<SoundRow*> (existing);
    if (r == nullptr) { delete existing; r = new SoundRow (*this); }
    r->set (row, selected);
    return r;
}

void CrateBridgeEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (deep); g.fillRoundedRectangle (trayBox.toFloat(), 9.0f); g.setColour (line); g.drawRoundedRectangle (trayBox.toFloat().reduced (0.5f), 9.0f, 1.0f);
    if (! colBox.isEmpty() && browserOn())
    {
        g.setColour (panel.withAlpha (0.55f)); g.fillRoundedRectangle (colBox.toFloat(), 9.0f); g.setColour (line); g.drawRoundedRectangle (colBox.toFloat().reduced (0.5f), 9.0f, 1.0f);
        const int nc = sideOn ? 3 : 4; for (int i = 1; i < nc; ++i) g.fillRect (colBox.getX() + colBox.getWidth() / nc * i, colBox.getY() + 1, 1, colBox.getHeight() - 2);
    }
    if (offerShown) { g.setColour (violet.withAlpha (0.16f)); g.fillRoundedRectangle (offerArea.toFloat(), 9.0f); g.setColour (violet.withAlpha (0.6f)); g.drawRoundedRectangle (offerArea.toFloat().reduced (0.5f), 9.0f, 1.0f); }
    // the mark and the name
    g.setColour (accent); g.fillRoundedRectangle (14.0f, 11.0f, 28.0f, 28.0f, 8.0f); g.setColour (bg);
    const int h[] = { 8, 17, 11, 20 }; for (int i = 0; i < 4; ++i) g.fillRoundedRectangle ((float) (19 + i * 5), (float) (25 - h[i] / 2), 3.0f, (float) h[i], 1.5f);
    if (getWidth() >= 700) { g.setColour (ink); g.setFont (look::font (17.0f, juce::Font::bold)); g.drawText ("Crate", 51, 11, 60, 28, juce::Justification::centredLeft); g.setColour (lilac); g.setFont (look::font (12.5f, juce::Font::bold)); g.drawText ("Bridge", 101, 12, 60, 28, juce::Justification::centredLeft); }
    // tempo and key, as your DAW has them
    juce::String src; const auto sk = proc.getSessionKey (&src);
    if (! infoBox.isEmpty())
    {
        g.setColour (panel); g.fillRoundedRectangle (infoBox.toFloat(), 8.0f); g.setColour (line2); g.drawRoundedRectangle (infoBox.toFloat().reduced (0.5f), 8.0f, 1.0f);
        const double hb = proc.getHostBpm(); g.setColour (hb > 0 ? ink : muted); g.setFont (look::font (12.5f, juce::Font::bold)); g.drawText (hb > 0 ? juce::String (hb, std::abs (hb - std::round (hb)) < 0.005 ? 0 : 2) + " BPM" : juce::String ("No tempo"), infoBox, juce::Justification::centred, false);
    }
    const bool on = proc.isCrateConnected();
    if (! statusBox.isEmpty())
    {
        juce::String st = on ? "Connected to Crate" : "Crate is closed: your saved library"; if (sk.isNotEmpty()) st << "   " << sk << (src.isNotEmpty() ? " from " + src : juce::String());
        auto s = statusBox; g.setFont (look::font (12.0f)); const int tw = juce::jmin (s.getWidth() - 14, (int) Chip::width (st, 12.5f, false) + 6); s = s.removeFromRight (tw + 14); g.setColour (on ? green : muted); g.fillEllipse ((float) s.getX(), (float) s.getCentreY() - 3.5f, 7, 7); g.setColour (muted); g.drawText (st, s.withTrimmedLeft (14), juce::Justification::centredLeft, true);
    }
    if (browserOn())
    {
        g.setColour (muted); g.setFont (look::font (11.0f, juce::Font::bold));
        if (! genreLbl.isEmpty()) g.drawText ("Genre", genreLbl, juce::Justification::centredLeft, false);
        if (! vibeLbl.isEmpty()) g.drawText ("Vibe", vibeLbl, juce::Justification::centredLeft, false);
        g.setFont (look::font (12.5f)); g.drawText (juce::String (filtered.size()) + (filtered.size() == 1 ? " sound" : " sounds") + (picked.size() > 1 ? ", " + juce::String (picked.size()) + " selected" : juce::String()), filterLabel, juce::Justification::centredLeft, true);
        if (filtered.isEmpty())
        {
            g.setFont (look::font (13.5f)); const bool none = proc.getLibrary().getProperty ("sounds", juce::var()).getArray() == nullptr;
            g.drawFittedText (none ? "Open Crate and turn on Bridge once. Your library then shows up here, even when Crate is closed." : recentOnly && proc.recents.isEmpty() ? "Nothing played yet. Sounds you play here collect under Recent." : "No sounds match. Try another word, or press Clear to turn the filters off.", list.getBounds().reduced (24), juce::Justification::centredTop, 3);
        }
    }
}

void CrateBridgeEditor::resized()
{
    proc.uiW = getWidth(); proc.uiH = getHeight();
    const int W = getWidth(); const bool fl = layoutKind != Original, big = W >= 1000;
    if (shownBrowse != browserOn()) applyVisible();
    auto full = getLocalBounds();
    {   // the player
        auto p = full.removeFromBottom (66); const int rs = big ? 330 : W >= 700 ? 262 : 190; strip.rightSpace = rs; strip.setBounds (p);
        auto c = p.removeFromRight (rs).withTrimmedRight (14).withTrimmedTop (big || W >= 700 ? 9 : 18).withHeight (30); stop.setBounds (c.removeFromRight (70)); c.removeFromRight (6);
        prevBtn.setBounds (c.removeFromLeft (30)); c.removeFromLeft (4); nextBtn.setBounds (c.removeFromLeft (30)); c.removeFromLeft (8);
        volLabel.setVisible (big); if (big) volLabel.setBounds (c.removeFromLeft (52)); volume.setVisible (c.getWidth() > 40); volume.setBounds (c);
    }
    auto r = full.reduced (14, 0); r.removeFromTop (10);
    {   // top bar
        auto h = r.removeFromTop (30); h.removeFromLeft (W >= 700 ? 140 : 38);
        layBtn.setBounds (h.removeFromRight (64)); h.removeFromRight (6);
        dawBtn.setBounds (h.removeFromRight (72)); h.removeFromRight (4); tmBtn.setBounds (h.removeFromRight (44)); h.removeFromRight (4); sync.setBounds (h.removeFromRight (50)); h.removeFromRight (8);
        matchKey.setBounds (h.removeFromRight (82)); h.removeFromRight (4); keyPick.setBounds (h.removeFromRight (juce::jmin (124, juce::jmax (60, h.getWidth())))); h.removeFromRight (4);
        infoBox = h.getWidth() >= 78 ? h.removeFromRight (big ? 88 : 78) : juce::Rectangle<int>(); h.removeFromRight (12);
        search.setVisible (big || browserOn()); if (big) search.setBounds (h);
    }
    r.removeFromTop (8);
    {   // the tools
        auto t = r.removeFromTop (32); splitBtn.setVisible (big); if (big) { splitBtn.setBounds (t.removeFromRight (100).reduced (0, 2)); t.removeFromRight (12); }
        trayBox = big ? t.removeFromLeft (juce::jmin (t.getWidth(), 7 * 82 + 6)) : t; statusBox = big && t.getWidth() > 120 ? t : juce::Rectangle<int>();
        auto k = trayBox.reduced (3); const int w = k.getWidth() / juce::jmax (1, tabs.size()); for (auto* b : tabs) b->setBounds (k.removeFromLeft (w).reduced (1, 0));
    }
    r.removeFromTop (8);
    if (offerShown)
    {
        offerArea = r.removeFromTop (38); r.removeFromTop (8); auto o = offerArea.reduced (10, 5); offerNo.setBounds (o.removeFromRight (80)); o.removeFromRight (6); offerYes.setBounds (o.removeFromRight (70)); offerText.setBounds (o);
    }
    r.removeFromBottom (8);
    if (split())
    {
        const int tw = juce::jlimit (500, juce::jmax (500, r.getWidth() - 440), proc.uiToolW > 0 ? proc.uiToolW : r.getWidth() * 52 / 100); auto tr = r.removeFromRight (tw); divider.setBounds (r.removeFromRight (18)); for (auto* c : tools) c->setBounds (tr);
    }
    else for (auto* c : tools) c->setBounds (r);
    divider.setVisible (split());
    if (! browserOn()) { colBox = {}; side.setVisible (false); return; }

    const bool wasSide = sideOn; sideOn = fl && r.getWidth() >= 780; if (sideOn) { side.setBounds (r.removeFromLeft (184)); r.removeFromLeft (14); } side.setVisible (sideOn);
    if (sideOn != wasSide) { showFilterControls(); rebuildSide(); }
    if (! big) { search.setBounds (r.removeFromTop (30)); r.removeFromTop (6); }
    genreLbl = {}; vibeLbl = {}; colBox = {};
    auto info = [&]   // how many sounds, and what to do with them
    {
        auto b = r.removeFromTop (28).reduced (0, 2); fltBtn.soft = false; const int fw = juce::roundToInt (Chip::width (fltBtn.getButtonText(), 12.5f, true)) + 26; fltBtn.setBounds (b.removeFromRight (fw)); b.removeFromRight (5);
        if (fltClear.isVisible()) { fltClear.setBounds (b.removeFromRight (56)); b.removeFromRight (5); }
        simBtn.setBounds (b.removeFromRight (68)); b.removeFromRight (5); digBtn.setBounds (b.removeFromRight (100)); b.removeFromRight (8); filterLabel = b.withTrimmedLeft (4); r.removeFromTop (3); list.setBounds (r); repaint();
    };
    if (! proc.showFilters) { info(); return; }
    if (fl)
    {
        const bool cols = layoutKind == Columns; const juce::String ty = inst == "All" ? "Quick" : "Type";
        if (cols) { colBox = r.removeFromTop (18 + 5 * 22 + 6); const int w = colBox.getWidth() / (sideOn ? 3 : 4); auto c = colBox; if (! sideOn) laneInst.setBounds (c.removeFromLeft (w)); laneSub.setBounds (c.removeFromLeft (w)); laneGenre.setBounds (c.removeFromLeft (w)); laneVibe.setBounds (c); }
        else { if (! sideOn) { laneInst.setBounds (r.removeFromTop (25)); r.removeFromTop (3); } if (layoutKind == Slim) for (auto* l : { &laneSub, &laneGenre, &laneVibe }) { const bool any = l != &laneSub || ! subChips.isEmpty(); l->setBounds (r.removeFromTop (any ? 25 : 0)); } }
        laneInst.take (instChips, cols, cols ? "Instrument" : ""); laneSub.take (subChips, cols, ty); laneGenre.take (genreChips, cols, "Genre"); laneVibe.take (vibeChips, cols, "Vibe"); menusUI();
        r.removeFromTop (4); int cx = r.getX(), cy = r.getY(); auto put = [&] (juce::Component& c, int w, int after) { if (cx + w > r.getRight()) { cx = r.getX(); cy += 29; } c.setBounds (cx, cy, w, 25); cx += w + after; };
        if (layoutKind == Menus) for (auto& b : menuBtn) put (b, juce::jlimit (84, 180, juce::roundToInt (Chip::width (b.getButtonText(), 12.5f, true)) + 26), 5);
        for (auto* c : kindChips) put (*c, c->idealWidth(), 1); cx += 5; put (favBtn, favBtn.idealWidth(), 1); put (recentBtn, recentBtn.idealWidth(), 6); if (! sideOn) put (srcBox, 132, 5); put (keyBox, 112, 5); put (bpmBox, 118, 5); put (sortBox, 118, 5);
        r.setTop (cy + 29); info(); return;
    }

    // chips flow onto as many lines as they need
    int x = r.getX(), y = r.getY();
    const int chipH = 28, gap = 6;
    auto place = [&] (juce::Component& c, int w)
    {
        if (x + w > r.getRight()) { x = r.getX(); y += chipH + gap; }
        c.setBounds (x, y, w, chipH);
        x += w + gap;
    };
    for (auto* b : instChips) place (*b, b->idealWidth());
    if (! subChips.isEmpty())
    {
        x = r.getX(); y += chipH + gap + 2;
        for (auto* b : subChips) place (*b, b->idealWidth());
    }
    x = r.getX(); y += chipH + gap + 4;
    for (auto* b : kindChips) place (*b, b->idealWidth());
    place (favBtn, favBtn.idealWidth());
    place (recentBtn, recentBtn.idealWidth());
    place (moreBtn, moreBtn.idealWidth());
    place (srcBox, 190);
    place (keyBox, 170);
    place (bpmBox, 150);
    place (sortBox, 170);
    if (showMore)
    {   // Genre and Vibe rows, each led by its label, like Crate
        auto row = [&] (juce::OwnedArray<Chip>& chips, juce::Rectangle<int>& lbl)
        {
            x = r.getX(); y += chipH + gap;
            lbl = { x, y, 46, chipH };
            x += 50;
            const int left = x;
            for (auto* b : chips)
            {
                const int w = b->idealWidth();
                if (x + w > r.getRight()) { x = left; y += 24 + gap; }
                b->setBounds (x, y + 2, w, 24);
                x += w + gap;
            }
        };
        row (genreChips, genreLbl);
        row (vibeChips, vibeLbl);
    }
    else { genreLbl = {}; vibeLbl = {}; }
    r.setTop (y + chipH + 8);
    info();
}

// When you play a sound in Crate, the plugin's browser jumps to it too
void CrateBridgeEditor::syncWithCrate()
{
    const auto f = proc.getLastCommandFile();
    if (f == lastSyncFile) return;
    lastSyncFile = f;
    if (f.isEmpty()) return;
    for (int row = 0; row < filtered.size(); ++row)
        if (const auto* s = soundAt (row))
            if (s->getProperty ("p", "").toString() == f)
            {
                selectedSound = *s;
                playingRow = row;
                picked.clearQuick(); picked.add (libIndexAt (row)); anchor = row;
                if (auto* vp = list.getViewport())
                {   // bring the row into view without changing what's selected
                    const int rh = list.getRowHeight(), y = row * rh, top = vp->getViewPositionY(), h = vp->getViewHeight();
                    if (y < top) vp->setViewPosition (0, y);
                    else if (y + rh > top + h) vp->setViewPosition (0, y + rh - h);
                }
                list.repaint();
                return;
            }
}

void CrateBridgeEditor::timerCallback()
{
    if (seenMatch != proc.getMatchVersion())
    {   // Crate ranked the library against the clip you dropped
        seenMatch = proc.getMatchVersion();
        matchRank.clear();
        for (int i = 0; i < proc.matchPaths.size(); ++i) matchRank.set (proc.matchPaths[i], i);
        sortBox.setItemEnabled (5, true);
        inst = "All"; sub = "All";
        sortBox.setSelectedId (5, juce::dontSendNotification);
        if (! browserOn()) showTab (0);
        refilter();
        strip.extra = "Best fits for " + proc.matchName + " first. Choose another sort to go back.";
    }
    {   // Crate changed the loop tempo mode
        if (shownTm != proc.getTimeMode()) { shownTm = proc.getTimeMode(); updateTimeBtn(); }
    }
    if (seenLibVersion != proc.getLibraryVersion()) { seenLibVersion = proc.getLibraryVersion(); rebuildOptions(); rebuildSources(); rebuildSubChips(); refilter(); repaint(); }
    syncWithCrate();
    if (tab == 5) sketch.refreshFromLibrary();
    chords.refreshFromLibrary();
    {   // the session key moved: tools that follow it catch up
        const auto k = proc.getSessionKey() + (proc.matchKey ? "+" : "-");
        if (k != lastKeySeen) { lastKeySeen = k; pattern.sessionKeyChanged(); stack.sessionKeyChanged(); chop.sessionKeyChanged(); }
    }
    {
        juce::String src;
        const auto key = proc.getSessionKey (&src);
        const bool want = key.isNotEmpty() && ! proc.matchKey && key != proc.dismissedKey;
        if (want != offerShown || (want && ! offerText.getText().contains (key))) updateOffer();
    }
    // playheads: the strip, the pattern's current step, the sketch's position
    const int tag = proc.currentTag();
    if (tag == studio::tagPattern) pattern.showStep (proc.getPlayFrac());
    else pattern.showStep (-1.0f);
    sketch.showPlayhead (tag == studio::tagSketch ? proc.getPlayFrac() : -1.0f);
    if (tab == 2) chop.showPlayhead (tag == studio::tagChop ? proc.getPlayFrac() : -1.0f);
    if (dawBtn.getToggleState() != proc.followDaw) dawBtn.setToggleState (proc.followDaw, juce::dontSendNotification);
    // only what moved is drawn again
    if (proc.isSounding()) { strip.repaint(); if (playingRow >= 0 && browserOn()) if (auto* c = list.getComponentForRowNumber (playingRow)) c->repaint(); }
    const juce::String now = juce::String ((int) proc.isSounding()) + juce::String::toHexString ((juce::pointer_sized_int) proc.getShownClip().get()) + strip.extra; if (now != lastStrip) { lastStrip = now; strip.repaint(); list.repaint(); }
    const juce::String st = juce::String (proc.getHostBpm(), 2) + proc.getSessionKey() + juce::String ((int) proc.isCrateConnected()); if (st != lastStatus) { lastStatus = st; repaint (getLocalBounds().removeFromTop (90)); }
}
