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

/* ---------- the current sound ---------- */
void DragStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (panel);
    g.fillRoundedRectangle (r, 12.0f);
    g.setColour (dragging ? accent : line2);
    g.drawRoundedRectangle (r, 12.0f, 1.2f);
    auto clip = proc.getShownClip();
    auto inner = getLocalBounds().reduced (12, 8);
    // a play position bar along the bottom while something sounds
    if (clip != nullptr && proc.isSounding() && clip->loop)
    {
        auto bar = getLocalBounds().reduced (12, 0).removeFromBottom (5).withTrimmedBottom (2).toFloat();
        g.setColour (line);
        g.fillRoundedRectangle (bar, 1.5f);
        g.setColour (accent);
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, proc.getPlayFrac())), 1.5f);
    }
    auto icon = inner.removeFromLeft (34).withSizeKeepingCentre (30, 30).toFloat();
    g.setColour (clip != nullptr && proc.isSounding() ? accent : line2);
    g.fillRoundedRectangle (icon, 8.0f);
    g.setColour (ink);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText (juce::CharPointer_UTF8 ("\xe2\x87\xb1"), icon.toNearestInt(), juce::Justification::centred);
    inner.removeFromLeft (8);
    auto area = inner.withTrimmedRight (juce::jmin (230, getWidth() / 3));
    g.setColour (clip != nullptr ? ink : muted);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawFittedText (clip != nullptr ? clip->name : juce::String ("Nothing playing yet"), area.removeFromTop (area.getHeight() / 2), juce::Justification::bottomLeft, 1);
    g.setFont (juce::FontOptions (12.0f));
    g.setColour (muted);
    juce::String sub = clip != nullptr ? ((clip->loop ? juce::String (clip->beats / 4.0, 1) + " bars" : juce::String ("one-shot")) + (clip->key.isNotEmpty() ? " - " + clip->key : juce::String()) + "  -  drag onto your timeline")
                                       : juce::String ("Pick a sound below, or play one in Crate");
    if (extra.isNotEmpty()) sub = extra;
    g.drawFittedText (sub, area, juce::Justification::topLeft, 1);

    // what your DAW's MIDI notes play
    auto midi = inner.removeFromRight (juce::jmin (220, getWidth() / 3));
    const auto sname = proc.getSamplerName();
    const int mode = proc.getSamplerMode();
    g.setColour (muted);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("MIDI PLAYS", midi.removeFromTop (midi.getHeight() / 2), juce::Justification::bottomRight, true);
    g.setColour (sname.isEmpty() ? muted : lilac);
    g.setFont (juce::FontOptions (12.0f));
    g.drawFittedText (sname.isEmpty() ? juce::String ("pick a sound") : sname + (mode == 1 ? " (C3 up)" : mode == 2 ? " (GM drums)" : " (keys)"), midi, juce::Justification::topRight, 1);
}

void DragStrip::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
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
    auto r = getLocalBounds().reduced (2, 2);
    const bool isPlaying = owner.playingRow == row, picked = owner.isPicked (row);
    if (picked || isPlaying || hover)
    {
        g.setColour (picked ? violet.withAlpha (0.18f) : hover ? panel : panel2);
        g.fillRoundedRectangle (r.toFloat(), 10.0f);
        if (picked) { g.setColour (violet.withAlpha (0.6f)); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 10.0f, 1.0f); }
    }
    const auto inst = s->getProperty ("i", "").toString();
    const auto col = instColour (inst);

    auto play = r.removeFromLeft (44).withSizeKeepingCentre (30, 30).toFloat();
    g.setColour (isPlaying ? accent : line2);
    g.fillEllipse (play);
    g.setColour (isPlaying ? juce::Colour (0xff1a0c10) : ink);
    if (isPlaying) g.fillRect (play.withSizeKeepingCentre (9.0f, 9.0f));
    else { juce::Path tri; tri.addTriangle (play.getCentreX() - 3.5f, play.getCentreY() - 5.0f, play.getCentreX() - 3.5f, play.getCentreY() + 5.0f, play.getCentreX() + 5.5f, play.getCentreY()); g.fillPath (tri); }

    auto right = r.removeFromRight (78);
    g.setColour (muted);
    g.setFont (juce::FontOptions (11.0f));
    const double bpm = (double) s->getProperty ("b", 0.0);
    const bool loop = s->getProperty ("k", "") == juce::var ("loop");
    g.drawFittedText (loop ? (bpm > 0 ? juce::String (juce::roundToInt (bpm)) + " BPM" : juce::String ("loop")) : juce::String ("one-shot"), right.removeFromTop (right.getHeight() / 2), juce::Justification::bottomRight, 1);
    g.setColour (lilac);
    g.drawFittedText (owner.keyFor (*s), right, juce::Justification::topRight, 1);

    // waveform from Crate's peaks
    const auto* pk = s->getProperty ("pk", juce::var()).getArray();
    auto wave = r.removeFromRight (juce::jmin (150, r.getWidth() / 3)).reduced (6, 12);
    if (pk != nullptr && pk->size() > 0 && wave.getHeight() > 2)
    {
        const float bw = (float) wave.getWidth() / (float) pk->size();
        g.setColour (col.withAlpha (0.8f));
        for (int i = 0; i < pk->size(); ++i)
        {
            const float v = juce::jlimit (0.06f, 1.0f, (float) (double) (*pk)[i] / 100.0f);
            const float h = v * (float) wave.getHeight();
            g.fillRect ((float) wave.getX() + (float) i * bw, (float) wave.getCentreY() - h / 2.0f, juce::jmax (1.0f, bw - 1.0f), h);
        }
    }

    r.removeFromLeft (4);
    auto top = r.removeFromTop (r.getHeight() / 2);
    g.setColour (ink);
    g.setFont (juce::FontOptions (13.5f, juce::Font::bold));
    g.drawFittedText (s->getProperty ("n", "").toString(), top, juce::Justification::bottomLeft, 1);
    // tags: instrument dot, type, genre
    g.setColour (col);
    g.fillEllipse ((float) r.getX(), (float) r.getY() + 6.0f, 7.0f, 7.0f);
    g.setColour (muted);
    g.setFont (juce::FontOptions (11.0f));
    juce::String tags = inst;
    if (s->getProperty ("s", "").toString().isNotEmpty()) tags << " - " << s->getProperty ("s", "").toString();
    const auto gnr = s->getProperty ("g", "").toString();
    if (gnr.isNotEmpty() && gnr != "Unsorted") tags << " - " << gnr;
    if ((bool) s->getProperty ("f", false)) tags << "  *";
    g.drawFittedText (tags, r.withTrimmedLeft (12), juce::Justification::topLeft, 1);
}

void SoundRow::mouseDown (const juce::MouseEvent& e)
{
    dragged = false;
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
    volLabel.setFont (juce::FontOptions (12.0f));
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
    offerText.setFont (juce::FontOptions (12.5f));
    addChildComponent (offerText);
    addChildComponent (studio::primary (&offerYes));
    addChildComponent (offerNo);
    offerYes.onClick = [this] { proc.matchKey = true; matchKey.setToggleState (true, juce::dontSendNotification); updateOffer(); };
    offerNo.onClick = [this] { proc.dismissedKey = proc.getSessionKey(); updateOffer(); };

    search.setTextToShowWhenEmpty ("Search: dark 808, shaker, impact, Am keys ...", muted);
    search.setFont (juce::FontOptions (14.0f));
    search.setIndents (12, 9);
    search.onTextChange = [this] { refilter(); };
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
    addAndMakeVisible (favBtn);
    favBtn.onClick = [this] { favOnly = ! favOnly; favBtn.setToggleState (favOnly, juce::dontSendNotification); refilter(); };
    for (auto* c : { &genreBox, &vibeBox, &keyBox, &bpmBox, &sortBox }) { addAndMakeVisible (*c); c->onChange = [this] { refilter(); }; }
    genreBox.setVisible (false); vibeBox.setVisible (false);   // shown as chips instead
    addAndMakeVisible (moreBtn);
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
    dawBtn.setTooltip ("A loop made in Pattern, Sampler, Stack, Chords or Kit starts and stops with your DAW, the way Crate's arrangement does");
    dawBtn.onClick = [this] { proc.followDaw = dawBtn.getToggleState(); };
    for (juce::Component* c : { (juce::Component*) &prevBtn, (juce::Component*) &nextBtn, (juce::Component*) &dawBtn }) addAndMakeVisible (c);
    setWantsKeyboardFocus (true);

    list.setRowHeight (54);
    list.setWantsKeyboardFocus (false);
    list.setOutlineThickness (0);
    addAndMakeVisible (list);

    const char* tabNames[] = { "Browse", "Pattern", "Sampler", "Stack", "Chords", "Kit", "Sketch", "FX" };
    for (int i = 0; i < 8; ++i)
    {
        auto* b = tabs.add (new juce::TextButton (tabNames[i]));
        b->setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        b->setColour (juce::TextButton::buttonOnColourId, panel2);
        b->setColour (juce::TextButton::textColourOffId, muted);
        b->setColour (juce::TextButton::textColourOnId, ink);
        b->onClick = [this, i] { showTab (i); };
        addAndMakeVisible (b);
    }
    for (juce::Component* c : { (juce::Component*) &pattern, (juce::Component*) &chop, (juce::Component*) &stack, (juce::Component*) &chords, (juce::Component*) &kit, (juce::Component*) &sketch, (juce::Component*) &fxTool })
        tools.add (c);
    for (auto* t : tools) addChildComponent (t);
    auto toSketch = [sk = &sketch, ed = juce::Component::SafePointer<CrateBridgeEditor> (this)] (const studio::SketchClip& c)
    {   // no raw editor pointer: the tools outlive the window
        sk->addClip (c);
        if (ed != nullptr) { ed->tabs[6]->setButtonText ("Sketch +"); juce::Timer::callAfterDelay (1200, [ed] { if (ed != nullptr) ed->tabs[6]->setButtonText ("Sketch"); }); }
    };
    pattern.toSketch = toSketch;
    chop.toSketch = toSketch;
    stack.toSketch = toSketch;
    chords.toSketch = toSketch;
    kit.toSketch = toSketch;

    setResizable (true, true);
    setResizeLimits (560, 640, 1600, 1800);
    setSize (740, 980);
    showTab (0);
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
            g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
            g.drawText ("Drop to find sounds that go with this clip", getLocalBounds().removeFromBottom (60), juce::Justification::centred);
        }
}

void CrateBridgeEditor::updateTimeBtn()
{
    const int m = proc.getTimeMode();
    tmBtn.setButtonText (m == 1 ? "Loops 1/2x" : m == 2 ? "Loops 2x" : "Loops 1x");
    tmBtn.setToggleState (m != 0, juce::dontSendNotification);
}

bool CrateBridgeEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (juce::File (f).hasFileExtension ("wav;aif;aiff;mp3;flac;ogg;m4a")) return true;
    return false;
}

void CrateBridgeEditor::filesDropped (const juce::StringArray& files, int, int)
{
    dropHover = false;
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
    playingRow = row;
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
    matchKey.setButtonText (key.isNotEmpty() ? "Follow " + key + (src == "Ableton Live" ? " (Live)" : src == "Crate" ? " (Crate)" : "") : juce::String ("Follow the session key"));
    resized();
}

void CrateBridgeEditor::showTab (int t)
{
    tab = t;
    for (int i = 0; i < tabs.size(); ++i) tabs[i]->setToggleState (i == t, juce::dontSendNotification);
    const bool browse = t == 0;
    for (juce::Component* c : { (juce::Component*) &search, (juce::Component*) &list, (juce::Component*) &favBtn, (juce::Component*) &genreBox, (juce::Component*) &vibeBox,
                                (juce::Component*) &keyBox, (juce::Component*) &bpmBox, (juce::Component*) &sortBox, (juce::Component*) &srcBox }) c->setVisible (browse);
    for (auto* b : instChips) b->setVisible (browse);
    for (auto* b : kindChips) b->setVisible (browse);
    for (auto* b : subChips) b->setVisible (browse);
    for (auto* b : genreChips) b->setVisible (browse && showMore);
    for (auto* b : vibeChips) b->setVisible (browse && showMore);
    moreBtn.setVisible (browse);
    genreBox.setVisible (false); vibeBox.setVisible (false);
    for (int i = 0; i < tools.size(); ++i) tools[i]->setVisible (t == i + 1);
    if (t == 6) sketch.refreshFromLibrary();
    resized();
    repaint();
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
            c->setVisible (showMore && tab == 0);
        }
    };
    make (genreBox, genreChips);
    make (vibeBox, vibeChips);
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
            auto* c = subChips.add (new Chip (juce::String (q[2]) + " " + juce::String (n), instColour (q[0])));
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
                auto* c = subChips.add (new Chip (sb + " " + juce::String (count (inst, sb))));
                c->setToggleState (sub == sb, juce::dontSendNotification);
                c->onClick = [this, sb] { sub = (sub == sb ? juce::String ("All") : sb); rebuildSubChips(); refilter(); };
                addAndMakeVisible (c);
            }
        }
    }
    for (auto* c : subChips) c->setVisible (tab == 0);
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
    if (tab == 0 && getWidth() > 0) resized();   // chip labels carry counts now, so their widths change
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
    // the tab bar sits in a rounded tray, like Crate's view switch
    if (! tabs.isEmpty())
    {
        auto tray = tabs.getFirst()->getBounds().getUnion (tabs.getLast()->getBounds()).expanded (4).toFloat();
        g.setColour (deep);
        g.fillRoundedRectangle (tray, 12.0f);
        g.setColour (line);
        g.drawRoundedRectangle (tray, 12.0f, 1.0f);
    }
    if (offerShown)
    {
        g.setColour (violet.withAlpha (0.16f));
        g.fillRoundedRectangle (offerArea.toFloat(), 10.0f);
        g.setColour (violet.withAlpha (0.6f));
        g.drawRoundedRectangle (offerArea.toFloat().reduced (0.5f), 10.0f, 1.0f);
    }
    auto top = getLocalBounds().reduced (16).removeFromTop (30);
    g.setColour (accent);
    g.fillRoundedRectangle (top.removeFromLeft (30).toFloat(), 8.0f);
    g.setColour (bg);
    const int h[] = { 8, 18, 12, 22 };
    for (int i = 0; i < 4; ++i)
        g.fillRoundedRectangle ((float) (16 + 6 + i * 5), (float) (16 + 15 - h[i] / 2), 3.0f, (float) h[i], 1.5f);
    top.removeFromLeft (10);
    g.setColour (ink);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("Crate", top, juce::Justification::centredLeft);
    g.setColour (lilac);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("Bridge", top.withTrimmedLeft (62), juce::Justification::centredLeft);

    const bool on = proc.isCrateConnected();
    juce::String status = on ? "Connected to Crate" : "Crate is closed: browsing your saved library";
    if (proc.getHostBpm() > 0.0) status << "  -  " << juce::String (proc.getHostBpm(), 2) << " BPM";
    juce::String src;
    const auto sk = proc.getSessionKey (&src);
    if (sk.isNotEmpty()) status << "  -  " << sk << (src == "Ableton Live" ? " (Live)" : "");
    auto st = getLocalBounds().reduced (16).removeFromTop (30).withTrimmedLeft (190).withTrimmedRight (270);
    g.setColour (on ? green : muted);
    g.fillEllipse ((float) st.getX(), (float) st.getCentreY() - 4.0f, 8.0f, 8.0f);
    g.setFont (juce::FontOptions (12.0f));
    g.setColour (muted);
    g.drawFittedText (status, st.withTrimmedLeft (14), juce::Justification::centredLeft, 2);

    if (tab == 0)
    {
        g.setColour (muted);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        if (! genreLbl.isEmpty()) g.drawText ("Genre", genreLbl, juce::Justification::centredLeft, false);
        if (! vibeLbl.isEmpty()) g.drawText ("Vibe", vibeLbl, juce::Justification::centredLeft, false);
        g.drawText (juce::String (filtered.size()) + " SOUNDS" + (picked.size() > 1 ? "  -  " + juce::String (picked.size()) + " SELECTED (CMD/SHIFT-CLICK)" : juce::String ("  -  CMD/SHIFT-CLICK TO PICK SEVERAL")), filterLabel, juce::Justification::centredLeft, true);
        if (filtered.isEmpty())
        {
            g.setFont (juce::FontOptions (13.0f));
            const bool none = proc.getLibrary().getProperty ("sounds", juce::var()).getArray() == nullptr;
            g.drawFittedText (none ? "Open Crate and turn on Bridge once: your library then shows up here, even when Crate is closed."
                                   : "No sounds match. Try another word, type or filter.",
                              list.getBounds().reduced (24), juce::Justification::centredTop, 3);
        }
    }
}

void CrateBridgeEditor::resized()
{
    auto r = getLocalBounds().reduced (16);
    {
        auto hdr = r.removeFromTop (30);
        nextBtn.setBounds (hdr.removeFromRight (34).reduced (0, 2));
        hdr.removeFromRight (4);
        prevBtn.setBounds (hdr.removeFromRight (34).reduced (0, 2));
        hdr.removeFromRight (10);
        dawBtn.setBounds (hdr.removeFromRight (176));
    }
    r.removeFromTop (10);
    strip.setBounds (r.removeFromTop (62));
    r.removeFromTop (10);
    auto row = r.removeFromTop (28);
    stop.setBounds (row.removeFromRight (70));
    row.removeFromRight (10);
    volLabel.setBounds (row.removeFromLeft (52));
    volume.setBounds (row.removeFromLeft (juce::jmax (80, row.getWidth() - 642)));
    row.removeFromLeft (8);
    sync.setBounds (row.removeFromLeft (180));
    tmBtn.setBounds (row.removeFromLeft (84).reduced (0, 1));
    row.removeFromLeft (8);
    keyPick.setBounds (row.removeFromRight (124).reduced (0, 1));
    row.removeFromRight (6);
    matchKey.setBounds (row);
    if (offerShown)
    {
        r.removeFromTop (8);
        offerArea = r.removeFromTop (40);
        auto o = offerArea.reduced (10, 6);
        offerNo.setBounds (o.removeFromRight (80));
        o.removeFromRight (6);
        offerYes.setBounds (o.removeFromRight (70));
        offerText.setBounds (o);
    }
    r.removeFromTop (14);
    {
        auto tr = r.removeFromTop (32).reduced (4, 0);
        const int w = tr.getWidth() / juce::jmax (1, tabs.size());
        for (auto* b : tabs) b->setBounds (tr.removeFromLeft (w).reduced (2, 0));
    }
    r.removeFromTop (14);
    for (auto* c : tools) c->setBounds (r);
    search.setBounds (r.removeFromTop (38));
    r.removeFromTop (10);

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
    place (moreBtn, moreBtn.idealWidth());
    place (srcBox, 190);
    place (keyBox, 170);
    place (bpmBox, 150);
    place (sortBox, 170);
    if (showMore && tab == 0)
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
    filterLabel = r.removeFromTop (18);
    list.setBounds (r);
    repaint();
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
        if (tab != 0) showTab (0);
        refilter();
        strip.extra = "Best fits for " + proc.matchName + " first. Choose another sort to go back.";
    }
    {   // Crate changed the loop tempo mode
        if (shownTm != proc.getTimeMode()) { shownTm = proc.getTimeMode(); updateTimeBtn(); }
    }
    if (seenLibVersion != proc.getLibraryVersion()) { seenLibVersion = proc.getLibraryVersion(); rebuildOptions(); rebuildSources(); rebuildSubChips(); refilter(); repaint(); }
    syncWithCrate();
    if (tab == 6) sketch.refreshFromLibrary();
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
    strip.repaint();
    repaint (getLocalBounds().removeFromTop (60));
}
