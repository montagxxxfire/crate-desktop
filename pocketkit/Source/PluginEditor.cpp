#include "PluginEditor.h"
#include "Kits.h"

namespace pkit
{
Editor::Editor (Processor& p)
    : AudioProcessorEditor (p), proc (p), map (p, filter), list (p, filter), rows (p), kick (p, 0), snare (p, 1), breaks (p), loops (p), drums (p), full (p), facesV (p), jungle (p),
      dragM ("Drag MIDI", [this] { return proc.dragMidi(); }), dragA ("Drag audio", [this] { proc.atTempo(); return proc.dragAudio(); }),
      dragR ("Drag rack", [this] { proc.atTempo(); const auto f = proc.dragRack(); if (! f.existsAsFile()) say ("The rack needs Ableton Live on this computer. The sounds and MIDI are in Music/PocketKit/Exports"); return f; }),
      dragL ("Drag to Logic", [this] { proc.atTempo(); const auto x = proc.exportLogic(); proc.logicNotes = true; say ("Drop it below the last track in Logic and choose Drum Machine Designer. Then drag the MIDI onto that track"); return x.sounds; })
{
    setLookAndFeel (&lookAndFeel.getObject());
    for (juce::Component* c : std::initializer_list<juce::Component*> { &map, &list, &rows, &kick, &snare, &breaks, &loops, &drums, &facesV, &jungle, &genreBox, &styleBox, &barsBox, &fillBox, &fillLenBox, &both, &beat, &sounds, &gen, &kits, &undoB, &play, &fillB, &noFill, &clear,
                                                                       &exportB, &folders, &srcSynthB, &srcSampleB, &srcDesignB, &srcAcousticB, &roll, &dragM, &dragA, &dragR, &dragL, &swap, &hover, &sync, &search }) addAndMakeVisible (c);

    for (int i = 0; i < pk::kNumGenres; ++i) genreBox.addItem (pk::genreProfile (i).name, i + 1);
    genreBox.setTooltip ("Pick a genre for a new kit and beat");
    genreBox.onChange = [this] { const int g = genreBox.getSelectedId() - 1; if (g < 0 || g == proc.genre) return; proc.mark(); proc.newKit (g); const auto& st = styles()[(size_t) proc.style]; say (juce::String (st.name) + ": " + st.about); };
    styleBox.setTooltip ("Which kind of it: each style has its own grooves, feel and drum sound"); styleBox.onChange = [this] { const int k = styleBox.getSelectedId() - 1; if (k < 0 || k == proc.style) return; proc.mark(); proc.newKit (proc.genre, k); say (juce::String (styles()[(size_t) k].name) + ": " + styles()[(size_t) k].about); };
    both.setTooltip ("A kit from your own sounds that suits this genre. Locked pads and the beat stay. Press again for others"); both.onClick = [this] { say (proc.findFromLibrary()); };
    beat.setTooltip ("New pattern; keeps the sounds"); beat.onClick = [this] { proc.mark(); proc.newBeat(); };
    gen.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2f5a2b)); gen.setTooltip ("Breed new sounds from the selected pad. Also the leaf on each row"); gen.onClick = [this] { openGrow (proc.selected); };
    sounds.setTooltip ("Other ways to change the kit's sounds"); sounds.onClick = [this] { soundsMenu(); };
    kits.onClick = [this] { kitsMenu(); };
    undoB.onClick = [this] { proc.undo(); };
    play.setColour (juce::TextButton::buttonColourId, look::accent.darker (0.25f)); play.setColour (juce::TextButton::buttonOnColourId, look::accent);
    play.onClick = [this] { proc.playButton = ! proc.playButton; };
    { static const char* n[] = { "Pads", "Ghosts", "Break", "Perc loop" }; static const char* h[] = { "The pads you write on the grid, Rings, Genre map, Bounce, Words and Tap", "The quiet notes between the hits", "The break: the recording, the drummer's take or your chop of it", "The percussion loop" }; static const juce::uint32 pc[] = { 0xffff5a4e, 0xffb58cff, 0xff7ddc6a, 0xffff9f43 };
      for (int i = 0; i < 4; ++i) { auto* c = parts.add (new Chip (n[i], juce::Colour (pc[i]))); c->setTooltip (juce::String (h[i]) + ". Lit: it plays in your song. Click to switch it on or off"); c->onClick = [this, i] { proc.mark(); proc.setPart (i, ! proc.partOn (i)); }; addAndMakeVisible (c); } }
    just.setClickingTogglesState (true); just.setToggleState (proc.justPage, juce::dontSendNotification); just.setTooltip ("On: Play in this window plays only the page you're on. Off: everything that's lit. Your DAW always plays everything that's lit"); just.onClick = [this] { proc.justPage = just.getToggleState(); repaint (partArea); }; addAndMakeVisible (just);
    folders.onClick = [this] { foldersMenu(); };

    const char* fn[pk::kNumFaces]; for (int i = 0; i < pk::kNumFaces; ++i) fn[i] = pk::faceName (i);
    const char* pn[6] = { "Sound map", "Kick", "Snare", "Break", "Perc loop", "Acoustic drummer" };
    for (int i = 0; i < 6; ++i) { auto* c = pages.add (new Chip (pn[i], i == 0 ? look::lilac : i == 3 ? juce::Colour (0xffa9b2c9) : i == 4 ? juce::Colour (0xffff9f43) : i == 5 ? juce::Colour (0xffd9a066) : padColour (i - 1))); c->onClick = [this, i] { showPage (i); }; addAndMakeVisible (c); }
    for (int i = 0; i < pk::kNumFaces; ++i) { static const juce::uint32 fc[] = { 0xff9b7bff, 0xff3ed6b5, 0xffff9f43, 0xffea6fcf, 0xff7ddc6a, 0xff46a8ff }; auto* c = pages.add (new Chip (fn[i], juce::Colour (fc[i]))); c->setTooltip (faceTip (i)); c->onClick = [this, i] { showPage (6 + i); }; addAndMakeVisible (c); }
    facesV.bar = [this] { return rows.bar; }; facesV.onSelect = [this] { syncPad(); }; facesV.say = jungle.say = [this] (const juce::String& s) { say (s); }; jungle.onEdit = [this] { showPage (3); }; rows.onGrow = [this] (int v) { openGrow (v); };
    addChildComponent (grow); grow.onClose = [this] { grow.setVisible (false); }; grow.onPlay = [this] (const std::vector<float>& a) { SampleData::Ptr s = new SampleData(); s->audio.setSize (1, (int) a.size()); s->audio.copyFrom (0, 0, a.data(), (int) a.size()); s->rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 44100.0; proc.engine.playPreview (s); };
    grow.onUse = [this] (const pk::Gene& g, const std::vector<float>& a) { proc.mark(); proc.useGrown (growing, g, a, proc.getSampleRate() > 0 ? proc.getSampleRate() : 44100.0); grow.setVisible (false); say (juce::String (pk::voiceName (growing)) + " grown and put on its pad"); };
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
    rows.onOpen = [this] (int v) { showPage (v == 8 ? 3 : 4); };
    rows.say = kick.say = snare.say = breaks.say = loops.say = drums.say = [this] (const juce::String& s) { say (s); };

    drums.onEdit = [this] { showPage (3); };
    addChildComponent (full); full.say = [this] (const juce::String& t) { say (t); }; full.onClose = [this] { const int w = full.which; full.shut(); if (w >= 0) { (w == 0 ? kick : snare).refresh(); syncAll(); } }; kick.onFull = [this] { full.open (0); resized(); }; snare.onFull = [this] { full.open (1); resized(); };
    barsBox.addItem ("1 bar", 1); barsBox.addItem ("2 bars", 2); barsBox.addItem ("3 bars", 3); barsBox.addItem ("4 bars", 4);
    barsBox.onChange = [this] { if (barsBox.getSelectedId() != proc.engine.pattern.bars) { rows.bar = std::min (rows.bar, barsBox.getSelectedId() - 1); proc.setBars (barsBox.getSelectedId()); } };
    for (int i = 0; i < kMaxBars; ++i) { auto* c = barChips.add (new Chip (juce::String (i + 1))); c->setTooltip ("Edit bar " + juce::String (i + 1)); c->onClick = [this, i] { rows.bar = i; syncAll(); }; addAndMakeVisible (c); }
    for (auto* group : { "Toms", "Snare", "Whole kit", "Electronic" }) { fillBox.addSectionHeading (group); for (int k = 0; k < kNumFills; ++k) if (juce::String (pkit::fillStyles()[(size_t) k].group) == group) fillBox.addItem (pkit::fillStyles()[(size_t) k].name, k + 1); }
    fillBox.addSeparator(); fillBox.addItem ("Surprise me", 90);
    fillLenBox.addItem ("Last beat", 4); fillLenBox.addItem ("2 beats", 8); fillLenBox.addItem ("3 beats", 12); fillLenBox.addItem ("Whole bar", 16);
    fillBox.onChange = [this] { const int was = fillBox.getSelectedId() == 90 ? 1 + juce::Random::getSystemRandom().nextInt (kNumFills) : 0; if (was > 0) fillBox.setSelectedId (was, juce::dontSendNotification); if (fillBox.getSelectedId() < 1) return; say (pkit::fillStyles()[(size_t) fillBox.getSelectedId() - 1].about); if (proc.fillType == fillBox.getSelectedId() - 1) return; proc.mark(); proc.fillType = fillBox.getSelectedId() - 1; if (proc.hasFill) proc.makeFill (false); };
    fillLenBox.onChange = [this] { if (proc.fillLen == fillLenBox.getSelectedId()) return; proc.mark(); proc.fillLen = fillLenBox.getSelectedId(); if (proc.hasFill) proc.makeFill (false); };
    fillB.setTooltip ("A fill at the end of the last bar (again for another)"); fillB.onClick = [this] { proc.mark(); rows.bar = proc.engine.pattern.bars - 1; proc.makeFill (true); };
    noFill.onClick = [this] { proc.mark(); proc.removeFill(); };
    clear.onClick = [this] { proc.clearBeat(); };
    dragM.setTooltip ("Drag onto a track: the beat as a MIDI clip (General MIDI drum notes)"); dragA.setTooltip ("Drag onto a track: the whole loop as audio at this tempo");
    dragR.setTooltip ("Drag onto a MIDI track in Ableton Live: this kit as a Drum Rack");
    dragL.setTooltip ("Drag below the last track in Logic Pro and choose Drum Machine Designer: a pad for every sound");
    exportB.setTooltip ("Drum Rack, MIDI, or everything as files"); exportB.onClick = [this] { exportMenu(); };

    srcSynthB.onClick = [this] { proc.mark(); proc.setSource (proc.selected, srcSynth); };
    srcSampleB.onClick = [this] { proc.mark(); proc.setSource (proc.selected, srcSample); };
    srcDesignB.onClick = [this] { proc.mark(); const int w = proc.selected == 0 ? 0 : 1; proc.useDesign (w); showPage (w + 1); };
    srcAcousticB.setTooltip ("This drum of the acoustic kit, soft to hard, never the same hit twice"); srcAcousticB.onClick = [this] { proc.mark(); proc.setSource (proc.selected, srcAcoustic); };
    roll.setTooltip ("A new sound for this pad: a generated sample if it plays samples, a synth sound if not"); roll.onClick = [this] { if (proc.pads[proc.selected].source == srcSample) { proc.mark(); proc.generateSamples (proc.selected); } else proc.rollPad (proc.selected); };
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
    setResizable (true, true); setResizeLimits (1160, 760, 2600, 1800);
    setSize (size.x, size.y);
    startTimerHz (30);
}
Editor::~Editor() { proc.removeChangeListener (this); proc.library->removeChangeListener (this); setLookAndFeel (nullptr); }

void Editor::showPage (int i)
{
    if (full.isVisible()) full.shut(); const bool tall = i >= 6, wasTall = page >= 6; page = i; proc.recording = false; jungle.leave();
    for (int k = 0; k < kPages; ++k) pages[k]->setToggleState (k == i, juce::dontSendNotification);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &map, &list, &search, &folders, &swap, &hover }) c->setVisible (i == 0);
    for (auto* c : types) c->setVisible (i == 0);
    kick.setVisible (i == 1); snare.setVisible (i == 2);
    breaks.setVisible (i == 3); loops.setVisible (i == 4); drums.setVisible (i == 5); if (i == 5) drums.sync(); if (i == 3) breaks.sync(); if (i == 4) loops.sync();
    const bool jg = i == 6 + pk::JungleFace; facesV.setVisible (tall && ! jg); jungle.setVisible (jg); if (tall) { proc.face = i - 6; if (jg) jungle.sync(); else facesV.show (i - 6); }
    proc.pagePart = i == 3 || i == 5 || jg ? 1 : i == 4 ? 2 : 0;
    if (tall != wasTall) resized();
    if (i == 1 || i == 2) { proc.selected = Processor::designPad (i - 1); (i == 1 ? kick : snare).refresh(); syncPad(); }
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
    if (b == &proc) { syncAll(); full.sync(); return; }
    const auto now = proc.library->sounds();
    if (now.get() != lastSet || ! proc.library->busy()) { lastSet = now.get(); map.refresh(); list.refresh(); rows.repaint(); }
    repaint (statusArea);
}
void Editor::timerCallback()
{
    rows.tick(); if (page == 3) breaks.tick(); if (page == 4) loops.tick(); if (page == 5) drums.tick(); if (page >= 6) { if (jungle.isVisible()) jungle.tick(); else facesV.tick(); }
    const bool on = proc.playButton;
    for (int i = 0; i < 4; ++i) { const bool k = proc.partOn (i); if (parts[i]->getToggleState() != k) parts[i]->setToggleState (k, juce::dontSendNotification); }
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
    srcSampleB.setEnabled (proc.pads[v].path.isNotEmpty()); srcDesignB.setVisible (v < 2); srcAcousticB.setToggleState (s == srcAcoustic, juce::dontSendNotification);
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
    fillStyles(); if (page == 3) breaks.sync(); else if (page == 4) loops.sync(); else if (page == 5) drums.sync(); else if (page >= 6) { if (jungle.isVisible()) jungle.sync(); else facesV.sync(); } else if (page > 0) (page == 1 ? kick : snare).refresh();
    map.repaint(); repaint();
}

void Editor::fillStyles()
{
    if (stylesFor != proc.genre) { stylesFor = proc.genre; styleBox.clear (juce::dontSendNotification); for (int i : stylesOf (proc.genre)) styleBox.addItem (styles()[(size_t) i].name, i + 1); }
    styleBox.setSelectedId (proc.style + 1, juce::dontSendNotification);
}
void Editor::soundsMenu()
{
    juce::PopupMenu m; m.addItem (7, "New kit, beat and break"); m.addItem (1, "New synth sounds"); m.addItem (2, "Make brand-new samples for this style"); m.addSeparator(); m.addItem (3, "Find library samples"); m.addItem (8, "Grow the whole kit a little"); m.addItem (9, "Grow the whole kit a lot"); m.addItem (4, "Move each pad to a nearby sound"); m.addItem (5, "Take the drums from the break"); m.addItem (6, "Acoustic kit");
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&sounds), [sp] (int r) { if (sp == nullptr || r <= 0) return; auto& p = sp->proc; if (r == 1) { p.mark(); for (int v = 0; v < kPads; ++v) if (! p.pads[v].locked) p.setSource (v, srcSynth); p.newSounds(); } else if (r == 7) { p.mark(); p.newKit (p.genre, p.style); } else if (r == 8 || r == 9) { p.growKit (r == 8 ? 0.2f : 0.6f); sp->say ("The kit has grown. Lock pads you like and grow the rest again"); } else if (r == 3) sp->both.triggerClick();
        else if (r == 2) { p.mark(); sp->say (p.generateSamples() ? "New samples for " + juce::String (pk::genreProfile (p.genre).name) + " " + styles()[(size_t) p.style].name + ", saved in Music/PocketKit/Generated" : "Couldn't save the new samples"); } else if (r == 6) { p.mark(); p.kitToPads(); } else if (r == 5) { p.mark(); sp->say ("Put " + juce::String (p.slicesToPads()) + " sounds from the break on the pads"); } else p.shuffleFromLibrary (r == 4); });
}
void Editor::exportMenu()
{
    juce::PopupMenu m; m.addItem (1, "Ableton Drum Rack (.adg)"); m.addItem (6, "Logic Drum Machine Designer kit"); m.addItem (2, "MIDI file (.mid)..."); m.addItem (3, "Everything: rack, samples, loop and MIDI"); m.addSeparator(); m.addItem (4, "Send each pad to its own output", true, proc.get ("separate") > 0.5f); m.addItem (5, "Send the beat out as MIDI", true, proc.get ("midi_out") > 0.5f); m.addItem (7, "Number MIDI for Logic's pads (C1 up)", true, proc.logicNotes.load());
    juce::Component::SafePointer<Editor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&exportB), [sp] (int r)
    {
        if (sp == nullptr || r <= 0) return; auto& p = sp->proc;
        if (r == 1 || r == 3)
        {
            p.atTempo(); const auto x = p.exportKit(); const bool rack = x.rack.existsAsFile(); (r == 1 && rack ? x.rack : x.dir).revealToUser();
            sp->say (rack ? "Saved the Drum Rack with its samples and MIDI. Drag the .adg onto a MIDI track" : "Saved the samples and MIDI. No Drum Rack: Ableton Live wasn't found on this computer");
        }
        else if (r == 6)
        {
            p.atTempo(); const auto x = p.exportLogic(); p.logicNotes = true; if (! x.sounds.isEmpty()) juce::File (x.sounds[0]).revealToUser();
            sp->say ("Select the numbered sounds, drag them below the last track in Logic and choose Drum Machine Designer. The MIDI file beside them plays that kit");
        }
        else if (r == 7) { p.logicNotes = ! p.logicNotes.load(); sp->say (p.logicNotes.load() ? "MIDI now counts up from C1, one note for each pad, to match Drum Machine Designer" : "MIDI is back to standard drum notes"); }
        else if (r == 2)
        {
            sp->chooser = std::make_unique<juce::FileChooser> ("Save the beat as MIDI", juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile (juce::File::createLegalFileName ("PocketKit " + juce::String (pk::genreProfile (p.genre).name).replace ("&", "and")) + ".mid"), "*.mid");
            sp->chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [sp] (const juce::FileChooser& c) { if (sp == nullptr || c.getResult() == juce::File()) return; const auto f = c.getResult().withFileExtension ("mid"); sp->say (sp->proc.exportMidi (f) ? "Saved " + f.getFileName() : "Couldn't save the MIDI file"); });
        }
        else if (r == 5) { p.set ("midi_out", p.get ("midi_out") > 0.5f ? 0.0f : 1.0f); sp->say (p.get ("midi_out") > 0.5f ? "Every hit is also sent as a MIDI drum note, for another track to play" : "The beat stays inside PocketKit"); }
        else { p.set ("separate", p.get ("separate") > 0.5f ? 0.0f : 1.0f); sp->say (p.get ("separate") > 0.5f ? "Pads now play from outputs 2 to 9 and leave the main output" : "Everything plays from the main output"); }
    });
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
void Editor::openGrow (int v)
{
    growing = v; grow.setVisible (true); grow.toFront (false); grow.start (proc.geneOf (v), pk::voiceName (v), proc.getSampleRate() > 0 ? proc.getSampleRate() : 44100.0);
}
bool Editor::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)) { proc.undo(); return true; }
    if (k == juce::KeyPress (juce::KeyPress::returnKey) && proc.selectedSound.isNotEmpty() && page == 0) { pick (proc.selectedSound, true); return true; }
    if (page >= 6 && (jungle.isVisible() ? jungle.key (k) : facesV.key (k))) return true;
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
    g.setFont (font (11)); g.drawText (juce::String ("Suits ") + juce::String (juce::roundToInt (proc.genreBpm)), tempoArea.withTrimmedTop (tempoArea.getHeight() / 2 + 1), juce::Justification::centredRight, false);

    g.setColour (look::muted); g.setFont (font (12)); g.drawText ("In the kit", partArea, juce::Justification::centredRight, false);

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
        else if (page == 3) t = "Drag the lines to move cuts, double-click to add or remove one. Draw in the steps below; right-click a step for silence or hold.";
        else if (page == 5) t = "Click a drum to hear and change it. New take plays it again differently. Notes shows every stroke.";
        else if (page == 6 + pk::JungleFace) t = "The same break as on the Break page, cut into slices. Drop a loop of yours here. If its tempo is counted wrong, press /2 or x2.";
        else if (page >= 6) t = faceTip (page - 6) + ". It writes the steps below" + (proc.engine.pattern.bars > 1 && ! proc.allBars ? ", on bar " + juce::String (rows.bar + 1) : juce::String()) + ".";
        else if (page == 4) t = "Click a name to change the instrument, draw the hits, right-drag for velocity. Drop a sample of yours on any layer.";
        else t = juce::String (page == 1 ? "Plays from the Kick pad." : "Plays from the Snare pad.") + " Drag points or bend the lines. Double-click adds or removes a point. Shift while dragging pitch lands on notes.";
    }
    g.setColour (message.isNotEmpty() ? look::gold : look::muted); g.drawText (t, statusArea, juce::Justification::centredLeft, true);
}

void Editor::resized()
{
    proc.windowSize = { getWidth(), getHeight() }; full.setBounds (getLocalBounds().withTrimmedTop (50));
    auto r = getLocalBounds();
    auto put = [] (juce::Rectangle<int>& a, juce::Component& c, int w, int gap = 6) { c.setBounds (a.removeFromLeft (w)); a.removeFromLeft (gap); };
    auto putR = [] (juce::Rectangle<int>& a, juce::Component& c, int w, int gap = 6) { c.setBounds (a.removeFromRight (w)); a.removeFromRight (gap); };

    auto top = r.removeFromTop (50).withTrimmedLeft (132).withTrimmedRight (14).reduced (0, 10);
    put (top, genreBox, 118); put (top, styleBox, 134, 10); put (top, both, 144); put (top, gen, 56); put (top, beat, 74); put (top, sounds, 66); put (top, kits, 48); put (top, undoB, 52);
    putR (top, play, 62, 10); tempoArea = top.removeFromRight (std::min (120, top.getWidth())).expanded (0, 5);
    r.reduce (14, 8);

    // lower half: pads and steps, with the selected pad beside them
    auto low = r.removeFromBottom (page >= 6 ? 318 : juce::jlimit (318, 430, r.getHeight() * 46 / 100));
    r.removeFromBottom (8);
    auto foot = low.removeFromBottom (54); low.removeFromBottom (8);
    auto side = low.removeFromRight (236); low.removeFromRight (10);
    rows.setBounds (low);
    padArea = side;
    {
        auto p = side.reduced (12, 9); p.removeFromTop (24);
        auto s = p.removeFromTop (24);
        put (s, srcSynthB, 46, 3); put (s, srcSampleB, 52, 3); srcAcousticB.setBounds (s.removeFromRight (58)); srcDesignB.setBounds (s.withTrimmedRight (3));
        p.removeFromTop (6);
        const int kh = std::min (72, p.getHeight() / 2);
        roll.setBounds (juce::Rectangle<int> (p.getX() + p.getWidth() / 4 * 3, p.getY() + kh + 2, p.getWidth() / 4, kh).withSizeKeepingCentre (44, 26));
        for (int i = 0; i < 7; ++i) { const int row = i / 4, col = i % 4, w = p.getWidth() / 4; padKnobs[i]->setBounds (p.getX() + col * w, p.getY() + row * (kh + 2), w, kh); }
    }
    {
        auto a = foot; auto kn = a.removeFromLeft (6 * 56);
        for (int i = 0; i < 6; ++i) busKnobs[i]->setBounds (kn.removeFromLeft (56));
        a.removeFromLeft (10);
        auto b1 = a.removeFromTop (25); a.removeFromTop (4); auto b2 = a.removeFromTop (25);
        put (b1, barsBox, 82); for (auto* c : barChips) put (b1, *c, 32, 3);
        putR (b1, exportB, 64); putR (b1, dragL, 104); putR (b1, dragR, 80); putR (b1, dragA, 86); putR (b1, dragM, 80);
        put (b2, fillB, 46); put (b2, fillBox, 128); put (b2, fillLenBox, 92); put (b2, noFill, 62); put (b2, clear, 54);
        sync.setBounds (b2.removeFromRight (150));
    }

    // upper half: pages
    auto tabs = r.removeFromTop (28); for (int i : { 0, 1, 2, 5, 3, 4 }) put (tabs, *pages[i], pages[i]->idealWidth() + 8);
    sideArea = tabs.removeFromRight (0);
    folders.setBounds (tabs.removeFromRight (74)); tabs.removeFromRight (10);
    hover.setBounds (tabs.removeFromRight (124)); swap.setBounds (tabs.removeFromRight (148));
    r.removeFromTop (5); auto tabs2 = r.removeFromTop (26); for (int i = 6; i < kPages; ++i) put (tabs2, *pages[i], pages[i]->idealWidth() + 8);
    partArea = tabs2; putR (tabs2, just, 128, 12); for (int i = 3; i >= 0; --i) putR (tabs2, *parts[i], parts[i]->idealWidth() + 6, 4); partArea = tabs2.removeFromRight (std::min (74, tabs2.getWidth()));
    r.removeFromTop (6);
    statusArea = r.removeFromBottom (18); r.removeFromBottom (4);
    kick.setBounds (r); snare.setBounds (r); breaks.setBounds (r); loops.setBounds (r); drums.setBounds (r); facesV.setBounds (r); jungle.setBounds (r);
    grow.setBounds (getLocalBounds().withSizeKeepingCentre (std::min (780, getWidth() - 60), std::min (580, getHeight() - 60)));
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
