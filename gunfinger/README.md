# Gunfinger

A wavetable and FM synth for the first hit of the drop: tear-out guns, growls, foghorn stabs, neuro
stabs and everything short and rude. VST3 and Audio Unit. Nothing is sampled; every wave is worked out
from maths when the plugin loads.

Build it with `bash build.sh` (needs CMake, and Xcode's command line tools on a Mac). It gets JUCE 8.0.15
and installs the plugin. `TESTS=1 bash build.sh` also runs the engine and plugin checks.

## Play it

- Start with **First Finger**, **Tear Gun** or **Dockside**, notes C1 to G2. 174 BPM for drum and bass, 140 for dubstep.
- 293 presets in 14 categories, matched in loudness. Click the preset name to browse, search, filter by tag and keep favorites.
- **Play** is all you need: the preset, the waves and eight macros. Dice throws the macros somewhere new, Reset puts them back.
- The other tabs open the sound up, one part at a time.
  - Orange is Osc A, blue is Osc B. Drag a wave up and down to move through its table.
  - **Hit** (yellow) is a quick decay on every note. **Pattern** (green) is a shape in time with the song: *Gun* is eight
    shots, *Double* and *Triple* are bursts. Each has a knob for everything it can move.
  - **Map** on a macro, then drag any control, sets how far the macro moves it. Double-click unmaps.
- Right-click a macro to learn a MIDI controller, map or rename it.
- Mod wheel opens the sound up. Pitch bend is 12 semitones. **Amp > Chord** plays a whole chord from one key.

## Signal path

Two wavetable oscillators (14 tables, 7 warps, up to 7 voices of unison) with FM, 2x oversampled -> filter 1 -> drive
(2x oversampled) -> filter 2 -> three-band squash -> punch -> width -> space. The sub is a separate clean mono sine.

## Files

- `Source/Params.h` every control. `Source/Wavetables.h` the tables. `Source/Engine.h` the sound. `Source/Curves.h` the pictures.
- `Presets/bank.txt` the presets, one line each. After editing: `python3 Presets/gen.py`. To match volumes again, build
  `Tests/measure.cpp`, save what it prints, run `python3 Presets/level.py that-file`, then `gen.py`; repeat two or three times.
- `Source/Plugin.*`, `Source/Editor.*` the JUCE plugin and its window. `Tests/` the checks. `Web/` the browser version.

## Licence note

JUCE is dual licensed: AGPLv3 or a commercial JUCE licence. Making music with your own build is fine. If you distribute
the plugin, share its source under the AGPLv3 or check JUCE's current commercial terms at juce.com.
