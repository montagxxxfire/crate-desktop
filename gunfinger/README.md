# Gunfinger

A wavetable and FM synth for heavy, quick calls and responses in drum and bass, jump-up and dubstep: guns, growls,
foghorns, neuro stabs and reeses. VST3 and Audio Unit. Nothing is sampled; every wave is worked out
from maths when the plugin loads.

Build it with `bash build.sh` (needs CMake, and Xcode's command line tools on a Mac). It gets JUCE 8.0.15
and installs the plugin. `TESTS=1 bash build.sh` also runs the engine and plugin checks.

## Play it

- Built for quick, heavy calls and responses. Start with First Finger, Tear Gun or Dockside, notes C1 to G2, at 174 BPM.
- 293 presets in 14 categories, matched in loudness. Calls and Responses are made to trade bars with each other.
- Answer, on the Play tab, makes a sound reply to itself: every second hit, soft notes, or notes above C3 come back turned around.
- Rip tears a sound in tune with the note, Mangle distorts it a second time, Zap smears each cycle into a laser. Dice throws all eight macros.
- The other tabs open the sound up, one part at a time. Hit (yellow) is a decay on every note. Pattern (green) is a shape in time with the song.
- Hold, on the Amp tab, is how long a hit stays at full level before it stops.
- Map on a macro, then drag any control, sets how far the macro moves it. Right-click a macro for MIDI learn or to rename it.
- Mod wheel opens the sound up. Pitch bend is 12 semitones.

## Signal path

Two wavetable oscillators (18 tables, 7 warps, up to 7 voices each) with FM and ring modulation -> tear -> filter 1 -> body boost ->
three-band drive -> disperser -> multiband squash -> mangle (a second distortion) -> filter 2 -> squash -> punch -> width -> space.
Filter 2 comes after the distortion, so its movement stays clear. The sub is a separate clean mono sine.

## Files

- `Source/Params.h` every control. `Source/Wavetables.h` the tables. `Source/Engine.h` the sound. `Source/Curves.h` the pictures.
- `Presets/bank.txt` the presets, one line each. After editing: `python3 Presets/gen.py`. To match volumes again, build
  `Tests/measure.cpp`, save what it prints, run `python3 Presets/level.py that-file`, then `gen.py`; repeat two or three times.
- `Source/Plugin.*`, `Source/Editor.*` the JUCE plugin and its window. `Tests/` the checks. `Web/` the browser version.

## Licence note

JUCE is dual licensed: AGPLv3 or a commercial JUCE licence. Making music with your own build is fine. If you distribute
the plugin, share its source under the AGPLv3 or check JUCE's current commercial terms at juce.com.
