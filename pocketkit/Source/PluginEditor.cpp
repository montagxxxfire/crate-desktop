#include "PluginEditor.h"
#include "Kits.h"

namespace pkit
{
Editor::Editor (Processor& p)
    : AudioProcessorEditor (p), proc (p), map (p, filter), list (p, filter), rows (p), kick (p, 0), snare (p, 1),
      dragM ("Drag MIDI", [this] { return proc.dragMidi(); }), dragA ("Drag audio", [this] { return proc.dragAudio(); })
{
    setLookAndFeel (&lookAndFeel.getObject());
    for (juce::Component* c : std::initializer_list<juce::Component*> { &map, &list, &rows, &kick, &snare, &genreBox, &barsBox, &fillBox, &fillLenBox, &both, &beat, &sounds, &shuffle, &nearB, &kits, &undoB, &play, &fillB, &noFill, &clear,
                                                                       &exportB, &folders, &srcSynthB, &srcSampleB, &srcDesignB, &roll, &dragM, &dragA, &swap, &hover, &sync, &search }) addAndMakeVisible (c);

    for (int i = 0; i < pk::kNumGenres; ++i) genreBox.addItem (pk::genreProfile (i).name, i + 1);
    genreBox.setTooltip ("Pick a genre for a new kit and beat");
    genreBox.onChange = [this] { const int g = genreBox.getSelectedId() - 1; if (g < 0 || g == proc.genre) return; proc.mark(); proc.newKit (g); };
    both.setTooltip ("New sounds, beat and break in this genre"); both.onClick = [this] { proc.mark(); proc.newKit (proc.genre); };
    beat.setTooltip ("New pattern; keeps the sounds"); beat.onClick = [this] { proc.mark(); proc.newBeat(); };
    sounds.setTooltip ("New synth sounds; keeps the pattern, samples and locked pads"); sounds.onClick = [this] { proc.mark(); proc.newSounds(); };
    shuffle.setTooltip ("Fill every unlocked pad with a sound from your library that suits the genre"); shuffle.onClick = [this] { proc.shuffleFromLibrary (false); };
    nearB.setTooltip ("Move every unlocked pad to a sound close to the one it has"); nearB.onClick = [this] { proc.shuffleFromLibrary (true); };
    kits.onClick = [this] { kitsMenu(); };
    undoB.onClick = [this] { proc.undo(); };
    play.setColour (juce::TextButton::buttonColourId, look::accent.darker (0.25f)); play.setColour (juce::TextButton::buttonOnColourId, look::accent);
    play.onClick = [this] { proc.playButton = ! proc.playButton; };
    folders.onClick = [this] { foldersMenu(); };

    const char* pn[3] = { "Sound map", "Kick designer", "Snare designer" };
    for (int i = 0; i < 3; ++i) { auto* c = pages.add (new Chip (pn[i], i == 0 ? look::lilac : padColour (i - 1))); c->onClick = [this, i] { showPage (i); }; addAndMakeVisible (c); }
    for (int t = 0; t < kNumTypes; ++t)
    {
        auto* c = types.add (new Chip (typeName (t), soundColour (t)));
        c->setClickingTogglesState (true);
        c->onClick = [this, t, c] {
            // click: only this type (again: all). Shift- or Cmd/Ctrl-click: add or remove it
            const auto bit = 1u << t; const auto m = juce::ModifierKeys::currentModifiers;
            if (m.isShiftDown() || m.isCommandDown()) filter.types ^= bit; else filter.types = filter.types == bit ? 0u : bit;
            juce::ignoreUnused (c); filterChanged();
        };
        addAndMakeVisible (c);
    }
    swap.setTooltip ("Every sound you pick goes straight onto the selected pad, so you hear it in the beat");
    hover.setTooltip ("Hear sounds as you move over them");
    hover.onClick = [this] { map.hover = hover.getToggleState(); };
    search.setTextToShowWhenEmpty ("Search names and folders", look::muted); search.setFont (font (13.5f)); search.setIndents (10, 7);
    search.onTextChange = [this] { filter.text = search.getText().trim(); list.showAll(); filterChanged(); };
    map.onPick = [this] (const juce::String& s, bool put) { pick (s, put); };
    list.onPick = [this] (const juce::String& s, bool put) { proc.selectedSound = s; map.setCursor (s); map.reveal (s); pick (s, put, true); };
    rows.onSelect = [this] { syncPad(); const auto& pd = proc.pads[proc.selected]; if (pd.source == srcSample) { proc.selectedSound = pd.path; map.setCursor (pd.path); list.setCursor (pd.path); } map.repaint(); };
    rows.say = kick.say = snare.say = [this] (const juce::String& s) { say (s); };

    barsBox.addItem ("1 bar", 1); barsBox.addItem ("2 bars", 2); barsBox.addItem ("3 bars", 3); barsBox.addItem ("4 bars", 4);
    barsBox.onChange = [this] { if (barsBox.getSelectedId() != proc.engine.pattern.bars) { rows.bar = std::min (rows.bar, barsBox.getSelectedId() - 1); proc.setBars (barsBox.getSelectedId()); } };
    for (int i = 0; i < kMaxBars; ++i) { auto* c = barChips.add (new Chip (juce::String (i + 1))); c->setTooltip ("Edit bar " + juce::String (i + 1)); c->onClick = [this, i] { rows.bar = i; syncAll(); }; addAndMakeVisible (c); }
    int k = 0; for (auto* n : { "Snare roll", "Tom run", "Build", "Drop", "Stutter", "Shuffle" }) fillBox.addItem (n, ++k);
    fillLenBox.addItem ("Last beat", 4); fillLenBox.addItem ("2 beats", 8); fillLenBox.addItem ("3 beats", 12);
    fillBox.onChange = [this] { if (proc.fillType == fillBox.getSelectedId() - 1) return; proc.mark(); proc.fillType = fillBox.getSelectedId() - 1; if (proc.hasFill) proc.makeFill (false); };
    fillLenBox.onChange = [this] { if (proc.fillLen == fillLenBox.getSelectedId()) return; proc.mark(); proc.fillLen = fillLenBox.getSelectedId(); if (proc.hasFill) proc.makeFill (false); };
    fillB.setTooltip ("A fill at the end of the last bar (again for another)"); fillB.onClick = [this] { proc.mark(); rows.bar = proc.engine.pattern.bars - 1; proc.makeFill (true); };
    noFill.onClick = [this] { proc.mark(); proc.removeFill(); };
    clear.onClick = [this] { proc.clearBeat(); };
    dragM.setTooltip ("Drag onto a track: the beat as a MIDI clip (General MIDI drum notes)"); dragA.setTooltip ("Drag onto a track: the whole loop as audio at this tempo");
    exportB.setTooltip ("Save every sound, the loops, the MIDI and an Ableton Drum Rack to Music/PocketKit/Exports");
    exportB.onClick = [this] { const auto x = proc.exportKit(); x.dir.revealToUser(); say (x.rack.existsAsFile() ? "Exported with an Ableton Drum Rack" : "Exported the sounds, loop and MIDI. No Ableton Live here, so no Drum Rack"); };

    srcSynthB.onClick = [this] { proc.mark(); proc.setSource (proc.selected, srcSynth); };
    srcSampleB.onClick = [this] { proc.mark(); proc.setSource (proc.selected, srcSample); };
    srcDesignB.onClick = [this] { proc.mark(); const int w = proc.selected == 0 ? 0 : 1; proc.useDesign (w); showPage (w + 1); };
    roll.setTooltip ("A new synth sound for this pad"); roll.onClick = [this] { proc.rollPad (proc.selected); };
    const char* bn[6] = { "Swing", "Drive", "Room", "Output", "Break", "Loop" }; const char* bi[6] = { "swing", "drive", "room", "output", "break_level", "loop_level" };
    for (int i = 0; i < 6; ++i) { auto* b = busKnobs.add (new Knob (bn[i], i == 0 ? look::cyan : i < 4 ? look::violet : look::gold)); addAndMakeVisible (b); busAtt.add (new SA (proc.apvts, bi[i], *b)); b->onDragStart = [this] { proc.mark(); }; }
    const char* kn[7] = { "Level", "Tune", "Decay", "Tone", "Punch", "Grit", "Pan" };
    for (int i = 0; i < 7; ++i) { auto* b = padKnobs.add (new Knob (kn[i], look::accent)); addAndMakeVisible (b); b->onDragStart = [this] { proc.mark(); }; b->onDragEnd = [this] { if (proc.engine.playStep < 0) proc.engine.hit (proc.selected, 0.95f); }; }
    syncAtt = std::make_unique<BA> (proc.apvts, "sync", sync);
    sync.setTooltip ("On: the beat plays when your DAW plays. Off: pads only play from MIDI notes");

    proc.addChangeListener (this); proc.library->addChangeListener (this);
    setWantsKeyboardFocus (true);
    showPage (0); filterChanged(); syncAll();
    const auto size = proc.windowSize;      // the limits resize the window, so take the saved size first
    setResizable (true, true); setResizeLimits (1080, 700, 2600, 1800);
    setSize (size.x, size.y);
    startTimerHz (30);
}
Editor::~Editor() { proc.removeChangeListener (this); proc.library->removeChangeListener (this); setLookAndFeel (nullptr); }

void Editor::showPage (int i)
{
    page = i;
    for (int k = 0; k < 3; ++k) pages[k]->setToggleState (k == i, juce::dontSendNotification);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &map, &list, &search, &folders, &swap, &hover }) c->setVisible (i == 0);
    for (auto* c : types) c->setVisible (i == 0);
    kick.setVisible (i == 1); snare.setVisible (i == 2);
    if (i > 0) { proc.selected = Processor::designPad (i - 1); (i == 1 ? kick : snare).refresh(); syncPad(); }
    repaint();
}
void Editor::pick (const juce::String& path, bool put, bool fromList)
{
    proc.selectedSound = path;
    map.setCursor (path); list.setCursor (path, fromList);
    if (put || swap.getToggleState())
    {
        if (put && proc.pads[proc.selected].source == srcSample && proc.pads[proc.selected].path == path) return;
        proc.mark(); proc.loadPad (proc.selected, juce::File (path), true); syncPad();
    }
    else proc.preview (path);
}
bool Editor::shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails& d, juce::StringArray& f, bool& move)
{
    const auto s = d.description.toString(); if (! s.startsWith ("sound:")) return false;
    f.add (s.substring (6)); move = false; return true;
}
void Editor::filterChanged()
{
    for (int t = 0; t < types.size(); ++t) types[t]->setToggleState ((filter.types & (1u << t)) != 0, juce::dontSendNotification);
    map.refresh(); list.refresh(); repaint (headArea); repaint (statusArea);
}
void Editor::changeListenerCallback (juce::ChangeBroadcaster* b)
{
    if (b == &proc) { syncAll(); return; }
    const auto now = proc.library->sounds();
    if (now.get() != lastSet || ! proc.library->busy()) { lastSet = now.get(); map.refresh(); list.refresh(); rows.repaint(); }
    repaint (statusArea);
}
void Editor::timerCallback()
{
    rows.tick();
    const bool on = proc.playButton;
    if (play.getToggleState() != on) { play.setToggleState (on, juce::dontSendNotification); play.setButtonText (on ? "Stop" : "Play"); }
    if (proc.hostPlaying && on) proc.playButton = false;
    const double b = proc.bpm(); if (std::abs (b - shownBpm) > 0.01) { shownBpm = b; repaint (tempoArea); }
    if (messageAt != 0 && juce::Time::getMillisecondCounter() - messageAt > 6000) { messageAt = 0; message = {}; repaint (statusArea); }
    undoB.setEnabled (proc.canUndo());
}
void Editor::say (const juce::String& s) { message = s; messageAt = juce::Time::getMillisecondCounter(); repaint (statusArea); }

void Editor::syncPad()
{
    const int v = proc.selected;
    if (attached != v)
    {
        padAtt.clear(); attached = v;
        const char* id[7] = { "level", "tune", "decay", "tone", "punch", "grit", "pan" };
        for (int i = 0; i < 7; ++i) { padKnobs[i]->colour = padColour (v); padAtt.add (new SA (proc.apvts, Processor::padId (v, id[i]), *padKnobs[i])); }
    }
    const int s = proc.pads[v].source;
    srcSynthB.setToggleState (s == srcSynth, juce::dontSendNotification); srcSampleB.setToggleState (s == srcSample, juce::dontSendNotification); srcDesignB.setToggleState (s == srcDesign, juce::dontSendNotification);
    srcSampleB.setEnabled (proc.pads[v].path.isNotEmpty()); srcDesignB.setVisible (v < 2);
    repaint (padArea); rows.repaint();
}
void Editor::syncAll()
{
    const auto& P = proc.engine.pattern;
    genreBox.setSelectedId (proc.genre + 1, juce::dontSendNotification);
    barsBox.setSelectedId (P.bars, juce::dontSendNotification);
    fillBox.setSelectedId (proc.fillType + 1, juce::dontSendNotification); fillLenBox.setSelectedId (proc.fillLen, juce::dontSendNotification);
    rows.bar = juce::jlimit (0, P.bars - 1, rows.bar);
    for (int i = 0; i < kMaxBars; ++i) { barChips[i]->setVisible (P.bars > 1 && i < P.bars); barChips[i]->setToggleState (i == rows.bar, juce::dontSendNotification); }
    fillB.setToggleState (proc.hasFill, juce::dontSendNotification); noFill.setEnabled (proc.hasFill);
    syncPad();
    if (page > 0) (page == 1 ? kick : snare).refresh();
    map.repaint(); repaint();
}

void Editor::foldersMenu()
{
    juce::PopupMenu m; const auto f = proc.library->folders();
    m.addItem (1, "Add a folder of sounds...");
    const auto crate = Library::crateFolders();
    if (! crate.isEmpty()) m.addItem (2, "Add the folders Crate knows (" + juce::String (crate.size()) + ")");
    m.addSeparator();
    for (int i = 0; i < f.size(); ++i) { juce::PopupMenu s; s.addItem (100 + i * 2, "Remove from the map"); s.addItem (101 + i * 2, "Show it"); m.addSubMenu (juce::File (f[i]).getFileName(), s); }
    if (f.size() > 0) m.addSeparator();
    m.addItem (3, "Look for new files", f.size() > 0);
    m.addItem (4, "Include PocketKit's own sounds", true, proc.library->factoryOn());
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&folders), [sp, f, crate] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        auto& lib = *sp->proc.library;
        if (r == 1)
        {
            sp->chooser = std::make_unique<juce::FileChooser> ("Choose a folder of drum sounds", juce::File::getSpecialLocation (juce::File::userMusicDirectory));
            sp->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [sp] (const juce::FileChooser& c) { if (sp != nullptr && c.getResult().isDirectory()) sp->proc.library->addFolders ({ c.getResult().getFullPathName() }); });
        }
        else if (r == 2) lib.addFolders (crate);
        else if (r == 3) lib.rescan();
        else if (r == 4) lib.setFactory (! lib.factoryOn());
        else if (r >= 100) { const auto p = f[(r - 100) / 2]; if (r % 2 == 0) lib.removeFolder (p); else juce::File (p).revealToUser(); }
    });
}
void Editor::kitsMenu()
{
    juce::PopupMenu m, classic;
    for (int i = 0; i < kNumClassicKits; ++i) classic.addItem (10 + i, classicKit (i).name);
    m.addItem (1, "Save this kit..."); m.addSubMenu ("Classic kits", classic); m.addSeparator();
    auto files = Processor::kitDir().findChildFiles (juce::File::findFiles, false, "*.pocketkit"); files.sort();
    m.addSectionHeader (files.isEmpty() ? "Kits you save appear here" : "Your kits");
    for (int i = 0; i < files.size(); ++i) m.addItem (100 + i, files[i].getFileNameWithoutExtension());
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&kits), [sp, files] (int r)
    {
        if (sp == nullptr || r <= 0) return;
        if (r >= 100) { if (! sp->proc.loadKit (files[r - 100])) sp->say ("Couldn't read that kit"); else sp->say ("Loaded " + files[r - 100].getFileNameWithoutExtension() + ". The beat stays as it was"); return; }
        if (r >= 10) { sp->proc.classicKitSounds (r - 10); return; }
        Processor::kitDir().createDirectory();
        sp->chooser = std::make_unique<juce::FileChooser> ("Save this kit", Processor::kitDir().getChildFile (juce::File::createLegalFileName (juce::String (pk::genreProfile (sp->proc.genre).name) + " kit") + ".pocketkit"), "*.pocketkit");
        sp->chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [sp] (const juce::FileChooser& c) {
            if (sp == nullptr || c.getResult() == juce::File()) return;
            const auto n = c.getResult().getFileNameWithoutExtension(); sp->say (sp->proc.saveKit (n) ? "Saved " + n + " under Kits" : "Couldn't save the kit"); });
    });
}
bool Editor::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)) { proc.undo(); return true; }
    if (k == juce::KeyPress (juce::KeyPress::returnKey) && proc.selectedSound.isNotEmpty() && page == 0) { pick (proc.selectedSound, true); return true; }
    return false;      // everything else (space above all) belongs to the DAW
}

void Editor::paint (juce::Graphics& g)
{
    g.fillAll (look::bg);
    g.setColour (look::deep); g.fillRect (0, 0, getWidth(), 50);
    g.setColour (look::ink); g.setFont (lookAndFeel->titleFont (19.0f)); g.drawText ("PocketKit", 16, 0, 116, 50, juce::Justification::centredLeft, false);
    if (page == 0) { g.setColour (look::deep); g.fillRoundedRectangle (mainArea.toFloat(), 10); }

    // tempo: the DAW's, or our own when there isn't one
    g.setColour (look::muted); g.setFont (font (12.5f));
    const double b = proc.bpm();
    g.drawText (juce::String (b, std::abs (b - std::round (b)) < 0.01 ? 0 : 1) + " BPM", tempoArea.withTrimmedBottom (tempoArea.getHeight() / 2 - 2), juce::Justification::centredRight, false);
    g.setFont (font (11)); g.drawText (juce::String (pk::genreProfile (proc.genre).name) + ": " + juce::String (juce::roundToInt (proc.genreBpm)), tempoArea.withTrimmedTop (tempoArea.getHeight() / 2 + 1), juce::Justification::centredRight, false);

    // the selected pad
    const int v = proc.selected; const auto l = rows.label (v);
    auto r = padArea; g.setColour (look::deep); g.fillRoundedRectangle (r.toFloat(), 10);
    r = r.reduced (12, 9).removeFromTop (18);
    g.setColour (padColour (v)); g.fillEllipse (juce::Rectangle<float> (9, 9).withCentre ({ (float) r.getX() + 5, (float) r.getCentreY() }));
    g.setColour (look::ink); g.setFont (font (13.5f, true)); g.drawText (l[0], r.withTrimmedLeft (18), juce::Justification::centredLeft, true);
    g.setColour (look::muted); g.setFont (font (11.5f)); g.drawText (l[1], r.withTrimmedLeft (18 + (int) juce::GlyphArrangement::getStringWidth (font (13.5f, true), l[0]) + 8), juce::Justification::centredRight, true);

    // status line
    g.setFont (font (12));
    const auto& lib = *proc.library;
    juce::String t = message;
    if (t.isEmpty())
    {
        if (lib.busy()) { t = lib.status(); if (lib.numToDo() > 0) t << "  " << juce::roundToInt (lib.progress() * 100) << "% of " << lib.numToDo(); }
        else if (page == 0) t = juce::String (map.numShown()) + " sounds. Click to hear, double-click to put on the pad, sweep to audition, scroll to zoom, right-drag to move.";
        else t = juce::String (page == 1 ? "Plays from the Kick pad." : "Plays from the Snare pad.") + " Drag points or bend the lines. Double-click adds or removes a point. Shift while dragging pitch lands on notes.";
    }
    g.setColour (message.isNotEmpty() ? look::gold : look::muted); g.drawText (t, statusArea, juce::Justification::centredLeft, true);
}

void Editor::resized()
{
    proc.windowSize = { getWidth(), getHeight() };
    auto r = getLocalBounds();
    auto put = [] (juce::Rectangle<int>& a, juce::Component& c, int w, int gap = 6) { c.setBounds (a.removeFromLeft (w)); a.removeFromLeft (gap); };
    auto putR = [] (juce::Rectangle<int>& a, juce::Component& c, int w, int gap = 6) { c.setBounds (a.removeFromRight (w)); a.removeFromRight (gap); };

    auto top = r.removeFromTop (50).withTrimmedLeft (132).withTrimmedRight (14).reduced (0, 10);
    put (top, genreBox, 122); put (top, both, 74); put (top, beat, 78); put (top, sounds, 90, 14); put (top, shuffle, 120); put (top, nearB, 92); put (top, kits, 52); put (top, undoB, 56);
    putR (top, play, 62, 10); tempoArea = top.removeFromRight (106).expanded (0, 5);
    r.reduce (14, 8);

    // lower half: pads and steps, with the selected pad beside them
    auto low = r.removeFromBottom (juce::jlimit (318, 430, r.getHeight() * 46 / 100));
    r.removeFromBottom (8);
    auto foot = low.removeFromBottom (54); low.removeFromBottom (8);
    auto side = low.removeFromRight (236); low.removeFromRight (10);
    rows.setBounds (low);
    padArea = side;
    {
        auto p = side.reduced (12, 9); p.removeFromTop (24);
        auto s = p.removeFromTop (24);
        put (s, srcSynthB, 50, 4); put (s, srcSampleB, 56, 4); put (s, srcDesignB, 66, 4); roll.setBounds (s.removeFromRight (36));
        p.removeFromTop (6);
        const int kh = std::min (72, p.getHeight() / 2);
        for (int i = 0; i < 7; ++i) { const int row = i / 4, col = i % 4, w = p.getWidth() / 4; padKnobs[i]->setBounds (p.getX() + col * w, p.getY() + row * (kh + 2), w, kh); }
    }
    {
        auto a = foot; auto kn = a.removeFromLeft (6 * 56);
        for (int i = 0; i < 6; ++i) busKnobs[i]->setBounds (kn.removeFromLeft (56));
        a.removeFromLeft (10);
        auto b1 = a.removeFromTop (25); a.removeFromTop (4); auto b2 = a.removeFromTop (25);
        put (b1, barsBox, 82); for (auto* c : barChips) put (b1, *c, 32, 3);
        putR (b1, exportB, 88); putR (b1, dragA, 88); putR (b1, dragM, 84);
        put (b2, fillB, 46); put (b2, fillBox, 106); put (b2, fillLenBox, 92); put (b2, noFill, 62); put (b2, clear, 54);
        sync.setBounds (b2.removeFromRight (150));
    }

    // upper half: pages
    auto tabs = r.removeFromTop (28); for (auto* c : pages) put (tabs, *c, c->idealWidth() + 14);
    sideArea = tabs.removeFromRight (0);
    folders.setBounds (tabs.removeFromRight (74)); tabs.removeFromRight (10);
    hover.setBounds (tabs.removeFromRight (124)); swap.setBounds (tabs.removeFromRight (148));
    r.removeFromTop (6);
    statusArea = r.removeFromBottom (18); r.removeFromBottom (4);
    kick.setBounds (r); snare.setBounds (r);
    headArea = r;
    auto right = r.removeFromRight (juce::jlimit (240, 330, r.getWidth() / 4)); r.removeFromRight (10);
    search.setBounds (right.removeFromTop (30)); right.removeFromTop (8); list.setBounds (right);
    // the type filters wrap if the window is narrow
    int x = r.getX(), y = r.getY();
    for (auto* c : types) { const int w = c->idealWidth() + 4; if (x + w > r.getRight()) { x = r.getX(); y += 28; } c->setBounds (x, y, w, 24); x += w + 5; }
    r.setTop (y + 30);
    mainArea = r; map.setBounds (r);
}
} // namespace pkit
