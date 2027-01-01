# Solstice

An FM growl synth and a vocoder in one instrument plugin (VST3 and Audio Unit).
It is built for the talking-bass drop sound of 2011 dubstep. The presets and riff are original;
nothing is sampled from any record.

## Get the plugin

It ships inside the Crate Mac app: **Preferences → Plugins → Crate's plug-ins → Solstice → Install**.

To build it yourself run `bash build.sh` (needs CMake, and Xcode's command line tools on a Mac). It gets
JUCE 8.0.15 and installs the plugin. `TESTS=1 bash build.sh` also runs the engine and plugin checks.

## Play it

The window has four pages, and **Colors** switches between five palettes.

- **Play**: the mouth, the vowel slider, the controls you reach for most, and the eight macros.
- **Sound**: build a sound from left to right: Voice, Mouth, Filter, Dirt, Output. Each step draws what it does.
- **Move**: the wobble, the bite at the start of each note, and the note's volume.
- **Matrix**: what moves what. Drag a square up or down. Wobble, bite, mod wheel, velocity and the macros can move
  any control, up to six each.

Start from **New sound** (a starting point and three questions) or click the name to browse 293 presets in 14
categories. **Save** keeps a sound in *My sounds*, in every project.

- Press **Map** on a macro, then drag any control on any page. Double-click unmaps it. Right-click a macro to learn a
  MIDI controller. The macros are the plugin's first eight automatable controls.
- Click a value to type it. Double-click a knob to reset it.
- **Mouth > Audio in** is the plugin's sidechain input. Route a vocal there and hold a note.

## Signal path

4-operator FM (2x oversampled) -> vocoder, 8 to 32 bands -> filter -> drive (2x oversampled) ->
three-band squash -> width -> space -> output. The sub is a separate clean mono sine added at the end.

## Files

- `Source/Params.h` every control, in one table
- `Source/Presets.h` every preset and its macros, by category
- `Source/Macros.h` how macro amounts are applied
- `Source/Starter.h` the New sound starting points
- `Source/Engine.h` the sound engine, with no framework in it
- `Source/Plugin.*`, `Source/Editor.*` the JUCE plugin and its window
- `Tests/` engine checks and a plugin load test
- `Web/` the browser version, built from the same engine

## Licence note

JUCE is dual licensed: AGPLv3 or a commercial JUCE licence. Making music with your own build is fine.
If you distribute the plugin, either share its source under the AGPLv3 or check JUCE's current
commercial terms at juce.com.
