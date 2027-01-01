# Lowlife

A synth for Reese basses: two detunable stacks sliding against each other over a clean mono sub, moving notches, eight
effects, and the Performer, four lanes of movement you draw, 1 to 16 bars long. VST3 and Audio Unit. Nothing is sampled.

Build it with `bash build.sh` on a Mac (needs Xcode's command line tools; it gets CMake and JUCE 8.0.15 if they are missing).

## Signal path

Saw A and Saw B (12 waves, warp, up to 9 voices each, FM from B into A, Slip between them) + noise -> filter -> up to six
moving notches -> comb -> phaser -> grit (2x oversampled) -> vowel -> crush -> squash -> width -> space.
The sub is a separate clean mono sine with its own shape and drive. Everything wide is kept above 130 Hz.

## Files

- `Source/Params.h` every control. `Source/Engine.h` the sound. `Source/Perform.h` the Performer's shapes and patterns.
- `Source/Ui.h` the window, drawn the same way by the plug-in (`Source/Editor.cpp`) and the browser (`Web/`).
- `Source/Presets.h` is made from `Presets/bank.py` by `Presets/gen.py`. `Presets/level.py` matches the volumes.
- `Web/into_crate.py` puts a new build into the Crate page. `Tests/` the checks.

## Licence note

JUCE is dual licensed: AGPLv3 or a commercial JUCE licence. Making music with your own build is fine. If you distribute
the plug-in, share its source under the AGPLv3 or check JUCE's current commercial terms at juce.com.
The Outfit typeface is under the SIL Open Font License, see `Assets/Outfit-OFL.txt`.
