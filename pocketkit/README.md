# PocketKit

Crate's Pocket Kit as a plugin of its own: VST3 on Mac and Windows, and AU on
the Mac. It doesn't need Crate running or installed.

* **Genres:** 19 genres, 57 styles (Atlanta trap, dusty boom bap, amapiano,
  2-step...). Each has its own grooves, swing, ghost notes, hat rolls, timing
  and drum sound. **Generate samples** makes new WAVs to suit the style.
* **Sound map:** add folders of samples. PocketKit listens to each one-shot and
  puts the ones that sound alike next to each other.
* **Kick and snare designers:** draw the pitch and volume curves, then add
  harmonics, clicks, noise and drive.
* **Acoustic drummer:** a modelled drum kit and someone to play it. Twelve ways
  of playing, from jungle and drumfunk to halftime and jazz funk, with ghost
  notes, flams, drags, buzzes and rimshots. Redraw any stroke; tune the drums;
  move the mics; choose the tape, sampler and record speed. **Chop it** opens the
  take in the break editor, **Kit to pads** plays the kit from the pads.
* **Break editor:** generate a break, add your own or use a built-in one. Cut
  it at the hits or evenly, then draw each step's slice, level, pitch, pan,
  length, repeats, direction, stretch and slide. **Jungle edit** cuts four bars
  for you. Tune, groove, punch, filters, drive and crush
  for the whole break. **Slices to pads** turns it into a kit.
* **Perc loop:** loops of up to eight players, woven from rhythms that belong
  to the style. Change instruments, redraw parts, or use your own samples.

* **More ways to write a beat:** Rings, Genre map, Bounce, Words, Jungle and Tap,
  in the second row of buttons. **Jungle** cuts a break you write or load into 16
  slices and rebuilds it across bars.
* **Grow and Find library samples:** breed new versions of any drum, or fill the
  kit from the folders on the sound map.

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

**With Crate on a Mac:** Preferences → Plugins installs and updates PocketKit.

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
| Split a step into a roll | Alt-click it |
| Draw the drummer's part | Click. Shift for ghost notes, right-drag for how hard, Alt-click for flams, drags, doubles, buzzes and rimshots |
| Edit the break or perc loop | Click its name, or drop a file of yours on its row |
| Use a sample as the designer's click | Select it on the map, then designer → Click → Sample |
| Get it into the DAW | **Drag MIDI**, **Drag audio**, **Drag rack**, **Drag to Logic**, or **Export** (Drum Rack, MIDI file, or everything) |

MIDI notes follow General MIDI: C1 kick, C#1 rim, D1 snare, D#1 clap,
F#1 closed hat, A1 tom, A#1 open hat, G#2 cowbell. 

Each pad can have its own stereo output: turn on **Export → Send each pad to its
own output**. It is off to begin with, so everything plays from the main one.

Drum Racks are built from a kit that comes with Ableton Live, so Live has to be
installed on the same computer.

For Logic Pro, drop **Drag to Logic** below the last track and choose Drum Machine
Designer: one pad for each sound, in order from C1. MIDI is numbered to match from
then on (Export → Number MIDI for Logic's pads).

Kits, designs, generated samples, loops, breaks and exports are saved in
`Music/PocketKit`.

## Code

`DrumEngine.h`, `Genres.h`, `DrumRack.h`, `Grow.h`, `GrowPanel.h` and `CrateLook.h` come from
`../bridge/Source`, so the drums are the same in Crate, the Bridge and here.

| File | What |
| --- | --- |
| `Engine.h` | Real-time audio: pads, sequencer, break, loop, room, drive |
| `Design.h` | Kick and snare designers: curves, rendering, matching a sample |
| `Styles.h` | What each genre and style is: grooves, feel, sound, percussion |
| `Make.h` | Makes samples, percussion loops and breaks |
| `AcousticKit.h` | The modelled drums, cymbals, mics, room, tape and sampler |
| `Drummer.h` | Ways of playing, kits and recordings; plays a part |
| `Faces.h`, `FacesView.h`, `JungleView.h` | The other ways to write a beat, and Jungle |
| `Slices.h` | Finds hits; changes a loop's tempo without its pitch |
| `Analysis.h`, `SoundTypes.h` | What a sound is like, and what kind of drum it is |
| `MapLayout.h` | Neighbours and the 2-D layout |
| `Library.*` | Folders, background scan, cache, favourites |
| `PluginProcessor.*` | Parameters, state, undo, export |
| `PluginEditor.*`, `*View.h`, `SoundList.h`, `Look.h` | The window |
| `Tests/Main.cpp` | Checks (`-DPOCKETKIT_TESTS=ON`) |
