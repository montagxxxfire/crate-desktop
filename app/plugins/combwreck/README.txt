COMBWRECK 1.3.1  -  dual comb and filter effect for bass music (VST3 and Audio Unit)

INSTALL
Mac: press Install in Crate, under Preferences > My plug-ins, then rescan plug-ins in your DAW.
  It takes the place of the 1.1 Audio Unit, which has no Wreck knob, and opens its songs.
  If your DAW still opens the old one, move these to the Trash in Finder and rescan:
  /Library/Audio/Plug-Ins/Components/Combwreck.component
  /Library/Audio/Plug-Ins/VST3/Combwreck.vst3
Windows 64-bit: press Install in Crate. It is still version 1.2.0 there.

The 1.1 Audio Unit also had a second entry, "Combwreck (MIDI Key Track)". This version is one plug-in, and it takes MIDI itself.

It is an effect: put it on a bass channel, not on an instrument track.

CONTROLS
Drag knobs up or down. Shift = fine. Mouse wheel works. Double-click or right-click = reset.
Click a filter's name for the full list; the arrows step through it.
Drag the A and B dots on the display for cutoff and resonance.
The third small knob changes job with the filter type; its label tells you what it does.
Vowel mode works on any type: Cutoff morphs from the first vowel to the second.
Wobble Speed snaps to note values and can be modulated, so the wobble can change gear mid-bar.
Steps: draw across the bars, then turn up a knob beside them to choose what they move.

The top half is the everyday controls. The tabs hold the rest:
  Shape & Vowel    tone, stereo spread, key track, level, distortion type, vowel mode
  LFO 1 to Envelope  one modulator per tab, with knobs for how much it moves each control
  Wreck Map        everything the Wreck knob moves
  Output & Sub     routing, sub guard, clipper, levels, oversampling
A tab name turns dark, with a moving line under it, when that modulator is in use.

THE WRECK KNOB
The big yellow knob moves many controls at once. Every preset comes with it mapped.
To make your own: click Map, drag any control on any tab to set how far Wreck moves it, click Done mapping.
Drag up for more, down for less. Right-click or double-click removes one. The Wreck Map tab lists them all.
Yellow rings show the range; the black dot shows where Wreck has pushed the control.
In your DAW, automate or MIDI-map the parameter called "Wreck".

MORE
Key Track + MIDI: send notes to the plug-in to play the combs in tune.
  At 100% key track, set Cutoff to 261.6 Hz for true pitch.
Sub guard keeps everything under the crossover clean, and mono if you like.

PRO TOOLS
Pro Tools only opens AAX plug-ins. Crate can build this one as AAX too, on a Mac.
1. In Finder, make a folder called AAX SDK inside Music/Crate.
2. Avid's AAX SDK goes in it. You can leave the folder empty, because the tools Crate downloads come with a copy. To use your own, sign in at developer.avid.com/aax, download the AAX SDK (2.6.1 or later), unzip it and put it in there.
3. In Crate, open Preferences > My plug-ins and press Install or Reinstall. It takes longer than before.
4. If Crate says the Pro Tools version is in Music/Crate/AAX plug-ins, drag it to /Library/Application Support/Avid/Audio/Plug-Ins. Your Mac asks for your password.
It isn't signed, so it only opens in Pro Tools Developer, Avid's version for testing, which you get with an Avid developer account. Ordinary Pro Tools won't open it until it's signed with PACE's tools. They're free, but you apply through Avid, PACE has to approve you, and you need an iLok USB key.

Lettering uses outlines from Roboto (SIL Open Font License 1.1).
VST is a registered trademark of Steinberg Media Technologies GmbH.
