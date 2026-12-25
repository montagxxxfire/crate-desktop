COMBWRECK 1.2  -  dual comb and filter effect for bass music (VST3)

INSTALL
Windows 64-bit: copy the "Combwreck.vst3" folder from Windows to
  C:\Program Files\Common Files\VST3
then rescan plug-ins in your DAW.

macOS 11 or later (EXPERIMENTAL, not yet run on a real Mac): copy "Combwreck.vst3" from macOS to
  /Library/Audio/Plug-Ins/VST3
It is not notarized by Apple. If macOS blocks it, run this in Terminal:
  xattr -dr com.apple.quarantine /Library/Audio/Plug-Ins/VST3/Combwreck.vst3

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

BUILD FROM SOURCE
source/build.sh needs clang and lld (LLVM 18). No SDK or framework is required.

Lettering uses outlines from Roboto (SIL Open Font License 1.1).
VST is a registered trademark of Steinberg Media Technologies GmbH.
