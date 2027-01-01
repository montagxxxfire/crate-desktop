# Crate Kick and Crate Snare

Two plug-ins from one source: PocketKit's kick and snare designers, each in its own window, with up to four samples stacked on top.

- The designer is PocketKit's own code (`../pocketkit/Source/Design.h`), so a design sounds the same in all three.
- Each layer has level, pitch, start, nudge, length, low and high cut, drive, pan and a volume curve you draw.
- Line up slides a layer, and flips it if needed, so its low end adds to the rest. Tune pitches it to the designer's note.
- 20 built-in layers are worked out in code, so no samples ship with the plug-ins.
- Finish: tone, punch, glue, clip and mono lows over everything. Feel: six broad controls that reshape the whole drum.
- Follow keys plays the drum up and down the keyboard, each key worked out at its own pitch. Crate Kick has 11 toms made for it.
- Your samples are saved inside the song and inside presets.

Checks, on Linux: `cmake -S . -B build -DDRUM_TESTS=ON -DJUCE_DIR=<JUCE>`, build `CrateKickTests` and `CrateSnareTests`, and run each (with a folder
name to also get pictures of the window and every preset as a WAV).
