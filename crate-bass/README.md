# Crate Dubplate

All-in-one bass effects. Put it on a bass track, pick a chain, and play it with eight macros. When you like what you hear, print it and process the print again.

It has Crate's 24 bass music chains, the 8 drum & bass chains made for bass, 7 originals, Crate's macro presets and sets, and its look. The effects are its own, so a chain sounds close to Crate's, not identical.

## Build it

Crate.app includes the plugin. Install it from Preferences, Plugins, Crate's plug-ins.

To build and install it yourself (Mac or Linux), run `bash build.sh`. It gets JUCE by itself. On Windows, use CMake:

    cmake -B build -DCRATE_BASS_COPY=OFF
    cmake --build build --config Release

## Find your way round

- **Top row**: pick a chain from the menu or step through with the arrows. **Menu** holds audio files, test basses, saving, macro sets and patches.
- **Print row**: length, passes, drift, repitch, which version you're on, and what you hear.
- **Macros**: click a macro's name to choose what it does, rename it, or learn a MIDI control.
- **Chain strip**: click an effect to edit it, drag it to reorder. **Add effect** puts in another. Hollow dots mark effects that stay silent until a macro moves them.
- **Below the strip**: the effect you picked on the left (its menu swaps it for another), and Sub, Motion and cuts, or Output on the right.

## Map a macro

1. Click **Map** under a macro. The button changes to **Done**.
2. Turn any knob. That sets how far the macro moves it, up or down. The coloured arc shows the range.
3. Click **Done**.

You can also drag the Map button onto a knob, or right-click a knob. To reach another effect, drag over it in the strip or click it.

Click a macro's name to load one of 18 presets (Reverb throw, Beat repeat, Tape stop and so on), set it to spring back to zero, or use MIDI learn. **Macro sets** in the main menu load eight at once. Names in italics spring back when you let go. All eight macros are host parameters, so your DAW can automate them.

## Sub

Everything below **Sub lock** skips the effects and stays mono, so the low end holds steady however hard you push the rest.

- **Sub level**: turns the sub up or down.
- **Warmth**: adds harmonics, so the sub is heard on small speakers.
- **Sub octave**: adds a note one octave lower. Best on notes from about 65 Hz up.

These three need Sub lock switched on.

## Print

Press **Capture track** to record the bass, or load audio. **Back to the live track**, in the menu, lets go of it.


- **Passes**: how many generations to print in one go.
- **Drift**: moves tone controls and raised macros a little at random on each pass. It never touches pitch, timing or spring-back macros.
- **Repitch**: prints each pass faster or slower, like re-recording tape. Up on one print and down on the next gives the old-sampler crunch.
- **Listen to**: the print on its own, or the audio through the live effects. Turning a knob switches back to the effects.
- **Version** goes back to any print. Drag the waveform into your DAW to use it. Save WAV, in the menu, opens in `Music/Crate/Bass prints`.

The effects and macros stay as they were after printing.

## MIDI

Send MIDI to the plugin to play the captured audio. C2 (note 48) plays it at its own pitch, and other notes repitch it, mono with glide. Octave names differ between DAWs, so go by the note number.

## Effects

Sampler (rate, bits, aliasing), Drive (tube, clip, fold, sine, 4x oversampled), Notch (four swept notches), Comb, Filter, Shift (frequency shifter), Squash (three-band upward and downward compression), Punch (transients, boom, clip), Space (room, optional gate), Width, Phase (phase distortion and ring mod), Gate, Glitch (beat repeat, tape stop, scattered slices), Echo, Filter 2 and Pitch (two voices). 

## Licence note

JUCE is free under the AGPLv3, or under its own licence terms for closed-source releases. Check juce.com before you sell or share a build.

## Files

`engine/bass.h` is all the sound. `engine/crate_chains.h` holds Crate's chains; remake it after changing them in Crate with `node scripts/import-crate-chains.js ../app/crate.html > engine/crate_chains.h`. `plugin/fonts` holds Inter and Sora with their licences. `plugin/` is the JUCE wrapper. `web/` is the browser version. `tests/` has the checks: `g++ -O2 -std=c++17 tests/test.cpp -o t && ./t`.
