# PocketKit

Crate's Pocket Kit as a plugin of its own: VST3 on Mac and Windows, and AU on
the Mac. It doesn't need Crate running or installed.

* **Kit:** the same drum synth, 17 genres, 10 classic kits, chopped breaks,
  fills and perc loop as in Crate, in time with the DAW.
* **Sound map:** add folders of samples. PocketKit listens to each one-shot and
  puts the ones that sound alike next to each other.
* **Kick and snare designers:** draw the pitch and volume curves, then add
  harmonics, clicks, noise and drive.

## Install

**Mac, from source** (Xcode command line tools and CMake): `./build.sh`

**Windows, from source** (Visual Studio 2022 with C++, CMake, Git), in this folder:

```bat
git clone https://github.com/juce-framework/JUCE.git
git -C JUCE checkout 2c30378c68f3a28774cb91b27bd2321992767d96
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target PocketKit_VST3
```

Copy `build\PocketKit_artefacts\Release\VST3\PocketKit.vst3` to
`C:\Program Files\Common Files\VST3`.

**From GitHub:** Actions → *PocketKit plugin* → the latest run → Artifacts.
The Mac download isn't notarized, so after copying the plugins to
`~/Library/Audio/Plug-Ins/VST3` and `.../Components`, clear the download flag:

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/PocketKit.vst3 ~/Library/Audio/Plug-Ins/Components/PocketKit.component
```

## Using it

| To | Do this |
| --- | --- |
| Hear sounds | Click a dot, or press and sweep across the map |
| Put one on the selected pad | Double-click it, or press Return |
| Put one on another pad | Click it, then drag it from the dot (or the list) onto the pad's row |
| Try sounds inside the beat | Turn on **Swap as I browse** |
| Find ones like it | The **Similar** list, or the arrows on a pad's row |
| Move round the map | Scroll to zoom, right-drag to move, double-click a gap to reset |
| Draw steps | Click or drag. Shift for soft hits, right-drag up or down for velocity |
| Chop the break | Right-click a Break step, or scroll over it |
| Use a sample as the designer's click | Select it on the map, then designer → Click → Sample |
| Get it into the DAW | **Drag MIDI**, **Drag audio**, or **Export kit** (with an Ableton Drum Rack when Live is installed) |

MIDI notes follow General MIDI: C1 kick, C#1 rim, D1 snare, D#1 clap,
F#1 closed hat, A1 tom, A#1 open hat, G#2 cowbell. Each pad also has its own
stereo output.

Kits, designs and exports are saved in `Music/PocketKit`.

## Code

`DrumEngine.h`, `Genres.h`, `DrumRack.h` and `CrateLook.h` come from
`../bridge/Source`, so the drums are the same in Crate, the Bridge and here.

| File | What |
| --- | --- |
| `Engine.h` | Real-time audio: pads, sequencer, break, loop, room, drive |
| `Design.h` | Kick and snare designers: curves, rendering, matching a sample |
| `Analysis.h`, `SoundTypes.h` | What a sound is like, and what kind of drum it is |
| `MapLayout.h` | Neighbours and the 2-D layout |
| `Library.*` | Folders, background scan, cache, favourites |
| `PluginProcessor.*` | Parameters, state, undo, export |
| `PluginEditor.*`, `*View.h`, `SoundList.h`, `Look.h` | The window |
| `Tests/Main.cpp` | Checks (`-DPOCKETKIT_TESTS=ON`) |
