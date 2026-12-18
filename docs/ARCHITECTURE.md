# Architecture and roadmap

## Today: phase 1, the compatible shell

```
┌──────────── Electron main ─────────────┐        ┌──────── renderer ────────┐
│ host.js: fs, child processes, pty,     │  IPC   │ preload.js               │
│ os, shell, window, menus, dock, tray,  │◀──────▶│  window.claude.use()     │
│ global shortcuts, notifications        │        │ app/crate.html (Crate)   │
└────────────────────────────────────────┘        └──────────────────────────┘
```

* The page is served from `crate://app/`, a privileged standard scheme, so
  `fetch`, Web Audio decoding and workers behave as on https.
* The API follows the runtime contract 0.2.x `desktop.d.ts`: same names, same
  shapes, and errors whose message starts with an errno-style code. Permissions
  read `"granted"` because the standalone app is the user's own program.
* `pty` needs `node-pty`, which isn't installed yet. It answers `ENOSYS` until it is.
* Child processes, terminals, shortcuts and the tray are torn down when the page
  reloads or the window closes, as in the Claude runtime.

## Phase 2: split the page into modules

The page is one 5,800-line HTML file. Move it into `app/src/` as ES modules
(constants, synthesis, library/scanner, arrangement, each tool tab, player,
preferences) with no behaviour change, behind a small build step (esbuild). Add
Playwright tests on the main flows (scan a folder, audition, drop onto a lane,
export WAV/MIDI) before refactoring further.

## Phase 3: native engine sidecar

Web Audio is fine for previews and sketching. Plugin hosting (VST3/AU), low
latency output device choice and Ableton Link need native code. Plan: a
**crate-engine** process (C++/JUCE) started by the main process. It speaks a
small message protocol over a local socket (JSON control and shared-memory
audio). It owns:

* the plugin scanner and host (replaces the page's "plugin engine" setup),
* offline renders (plugin FX/instrument bounces to WAV),
* Ableton Link (tempo, phase, start/stop),
* the audio device, when Crate plays through it instead of Web Audio.

## What the page already does natively (found on import)

* **Plugins:** creates a private Python venv under `~/Music/Crate/.engine` and
  uses Spotify's `pedalboard` to scan and render VST3/AU plugins.
* **Ableton Link:** runs `crate_link.py` from the same venv.
* **Crate Bridge v0:** the page embeds JUCE sources for a VST3/AU plugin and a
  `build.sh` (macOS only: Xcode CLT, CMake, JUCE from GitHub), built from
  Preferences → DAW & Ableton and installed to `~/Library/Audio/Plug-Ins`.
  Crate and the plugin talk through files in `~/Music/Crate/.bridge`
  (`crate.json`, `host.json`, `now.json` + `clip-*.wav`, `match.json`,
  `chords-req.json`/`chords-res.json`, `used.json`), polled every 300 ms.

All of this runs as-is in the Electron shell, because it only needs `fs` and
`childProcess`. Phases 3 and 4 replace the Python and file-polling parts.

## Phase 4: Crate Bridge (DAW plugin)

Starting point is the existing v0 plugin. The redesign moves it onto the
engine's socket protocol (no file polling, no WAV-per-clip handoff), adds
Windows (VST3) builds, and ships prebuilt, signed binaries instead of
compiling on the user's machine.


A VST3/AU/AAX plugin (JUCE, sharing code with crate-engine) that runs inside
Ableton Live, Logic Pro and Pro Tools. It connects to the running Crate app
through the same local protocol:

* **Audio in the DAW:** Crate's previews and the arrangement stream into the
  plugin's outputs, sample-accurate to the host transport.
* **Sync:** the host's tempo, key and transport flow back to Crate (the page
  already has a "DAW key" / "from Live" path and a Bridge button waiting).
* **Drag-out:** rendered WAV/MIDI land in the DAW from the plugin's window.

The protocol gets designed in phase 3 so the Bridge is a second client of it,
not a separate integration.
