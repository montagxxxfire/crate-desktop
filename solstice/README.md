# Solstice

An FM growl synth and a vocoder in one instrument plugin (VST3 and Audio Unit).
It is built for the talking-bass drop sound of 2011 dubstep. The presets and riff are original;
nothing is sampled from any record.

## Get the plugin

It ships inside the Crate Mac app: **Preferences → Plugins → Crate's plug-ins → Solstice → Install**.

To build it yourself run `bash build.sh` (needs CMake, and Xcode's command line tools on a Mac). It gets
JUCE 8.0.15 and installs the plugin. `TESTS=1 bash build.sh` also runs the engine and plugin checks.

## Play it

- Start with **First Drop** or **Yoi Yoi**, notes C1 to G2, 140 BPM.
- There are 293 presets in 14 categories: Growls, Talking, Foghorns, Metal, Screeches, Fills and Stutters,
  Reese and Neuro, Subs and 808s, Leads, Robots and Choirs, Stabs and Plucks, Effects, Your Voice (needs a vocal
  on the sidechain) and Building Blocks. They are matched in loudness.
- Every preset has eight **macros**. At zero they change nothing. They are the plugin's first eight automatable
  controls, so controllers that map a plugin's first eight pick them up.
  - Press **Map** on a macro, then drag any control to set how far the macro moves it. Double-click unmaps it.
    A macro can move six controls. Double-click a macro's name to rename it.
  - Right-click a macro knob to learn a MIDI controller. Learned controllers carry over to new instances.
  - **Dice** throws the macros somewhere new, **Reset** puts them back to zero.
- Click the preset name to open the browser: categories, search, tags and favorites. Sounds load as you click or arrow through them.
- **Wobble > Rate** is the main performance control. Automate it: 1/8, then 1/16T, then 1/4.
- Drag the mouth: across changes the vowel, up and down changes growl.
- Mod wheel pushes the vowel towards "ee". Pitch bend is 12 semitones.
- Answer the growls with **Screech Answer** two octaves up.
- **Vocoder > Voice**: *Throat* is a built-in synthetic voice, *FM growl* is a second FM voice,
  *Audio in* is the plugin's sidechain input. Route a vocal there and hold a note.

## Signal path

4-operator FM (2x oversampled) -> vocoder, 8 to 32 bands -> filter -> drive (2x oversampled) ->
three-band squash -> width -> space -> output. The sub is a separate clean mono sine added at the end.

## Files

- `Source/Params.h` every control, in one table
- `Source/Presets.h` every preset and its macros, by category
- `Source/Macros.h` how macro amounts are applied
- `Source/Engine.h` the sound engine, with no framework in it
- `Source/Plugin.*`, `Source/Editor.*` the JUCE plugin and its window
- `Tests/` engine checks and a plugin load test
- `Web/` the browser version, built from the same engine

## Licence note

JUCE is dual licensed: AGPLv3 or a commercial JUCE licence. Making music with your own build is fine.
If you distribute the plugin, either share its source under the AGPLv3 or check JUCE's current
commercial terms at juce.com.
