# Crate (desktop)

Crate is a sample browser and song sketchpad for music producers. This repo is
the standalone desktop app. It's an Electron shell that runs the Crate page and
gives it the same `claude.use("desktop")` API it had as an installed Claude
artifact, so the page works unchanged on day one.

## Install

Download the latest installer from the repo's **Releases** page.

* **Mac:** the `.dmg` for your chip (`arm64` = Apple Silicon, `x64` = Intel),
  then drag Crate to Applications. It isn't notarized yet, so on macOS 15+ open
  it once, then System Settings → Privacy & Security → **Open Anyway**; on
  macOS 14 and earlier, right-click → **Open**.
* The Mac app includes the **Crate Bridge** plugin (VST3 + AU). On first launch
  Crate offers to install it into `~/Library/Audio/Plug-Ins`; later, use
  Crate menu → **Install Crate Bridge Plugin…**. Then rescan plug-ins in Live.
* **Windows:** the `.exe` installer. **Linux:** the `.AppImage`.

Fonts are bundled, so Crate works offline (the plugin engine and the Bridge
download their tools the first time they're set up).

## Android

`android/` is Crate for phones and tablets: the same page and fonts from `app/`,
in a WebView, so importing a new page updates both apps.

* `assets/android/shim.js` + `Host.java` answer the page's desktop calls with real
  files. Folders are read by path (Android's *All files access*), and exports go to
  `Music/Crate Exports` and then the share sheet. There is no internet permission.
* `assets/android/phone.css` + `phone.js` add the phone layout under 760 px: a bottom
  bar for Sounds, Details, Tools and Sketchpad, and Android's back button.
* Hidden, because they need a computer: Link, the Bridge, VST/AU plug-ins, and Keys
  (typing-keyboard notes).

* **PocketKit** is the whole plug-in, compiled from `pocketkit/Source` unchanged, on a
  screen of its own (`PocketKitActivity.java`, the button in the top row). In
  `android/pocketkit`, `Shell.h` fits its window to the screen and turns fingers into
  clicks (Shift, Alt and Right are buttons at the left; two fingers zoom and move), and
  `Touch.h` swaps file dialogs, menus and dragging out for phone versions. A PocketKit
  update needs no work here unless `ShellTest` or the build says so. The build gets JUCE
  itself; it needs the NDK named in `app/build.gradle`.

`android/pocketkit/ShellTest.cpp` works PocketKit with pretend fingers, on Linux:

```sh
cd android/pocketkit && ./get-juce.sh && cmake -S . -B build && cmake --build build -j4
POCKETKIT_DATA=/tmp/pk xvfb-run -a "$(find build -name ShellTest -type f)" shots
```

`node test/android-page.js` checks the page at phone size. CI builds the APK, runs it
on an emulator (`android/emulator-test.js`) and adds it to the release. The version
comes from `package.json`. The key that signs it is not in the repo: the Actions secret
`CRATE_ANDROID_KEY` holds it, so every build can update the last. Keep a copy somewhere
safe, because an APK signed with another key won't install over this one.

## iPhone and iPad

`ios/` is the same page and phone layout in a WKWebView (iOS 16.4 or later); it
shares `android/app/src/main/assets/android` with the Android app.

* **Add a folder…** → **Choose from Files…** opens Apple's picker (iCloud Drive, On My
  iPhone, Dropbox, USB drives). Crate remembers each folder. Its own folder is in the
  Files app under On My iPhone → Crate, and exports go to `Music/Crate Exports` there.
* `Host.swift` gives the page steady paths (`/Crate`, `/Folders/<name>`), because iOS
  moves an app's real folder with every update.
* Hidden as well as Android's list: MIDI input, which WebKit doesn't have.

Apple only runs signed apps, and this repo has no Apple account, so releases carry an
unsigned .ipa. To install from a Mac with Xcode: open `ios/Crate.xcodeproj`, choose the
Crate target → Signing & Capabilities → your Team (a free Apple ID works), change the
bundle identifier if Xcode says it is taken, connect the iPhone and press Run. With a
free Apple ID the app stops opening after 7 days until it is installed again; a paid
Apple Developer account lasts a year and allows TestFlight.

CI runs the app on a simulator (`ios/simulator-test.js`, `ios/smoke.js`).

## Desktop features

Added around the page by `src/main/extras.js` and `src/page/`, so `app/crate.html` stays as
imported. `hook.js` is pasted into the page's script as it is served and lists everything the
features use from it; if a new page breaks one, `test/desktop-features.js` says which.

* **Drag into other apps:** drag any sound from the list, the player or Quick Search into a DAW
  or a folder. It gets the original file, or a WAV of what you hear when Crate changes the tempo,
  key or effects. Those WAVs stay in `Music/Crate/Dragged`, because projects go on using them.
* **Quick Search:** Control+Shift+Space over any app (change it in the Crate menu, or the Desktop menu on Windows and Linux).
* **Record computer:** records what the computer plays, up to ten minutes, into
  `Music/Crate/Recordings` and opens it in the Sampler. macOS 13 or later asks for Screen &
  System Audio Recording the first time, and may ask again after an update, because the app
  isn't signed with an Apple Developer ID.
* **Open with Crate:** audio and MIDI files from Finder, or dropped on the Dock icon.

Test on Linux (real mouse, second app, virtual sound card; needs xdotool, openbox, pulseaudio):
`xvfb-run -a -s "-screen 0 1700x1000x24" node test/desktop-features.js`

## Plug-ins

The page's **Preferences → My plug-ins** lists `app/plugins/catalog.json`, copied by
`npm run import` from the `plugins/` folder beside the page. Plug-ins Crate.app builds itself
(PocketKit, Crate FX, Solstice, Gunfinger) point from there to Preferences → Plugins, so an older
copy in the page never replaces them.

Crate.app carries five plug-ins (VST3 + AU, universal), built in CI:

* **PocketKit** (`pocketkit/`): drum machine with a sound map, kick and snare designers, and Jungle.
* **Crate FX** (`crate-fx/`): every Crate effect, with presets, chains, macros and modulators. It replaces Crate Bass and Crate Dubplate.
* **Solstice** (`solstice/`): FM growl synth with a built-in vocoder.
* **Gunfinger** (`gunfinger/`): wavetable and FM stabs for drum and bass and dubstep drops. It also plays inside Crate on every platform
  (`app/plugins/gunfinger-engine.json`, made from `gunfinger/Web`).
* **Crate Bridge** (`bridge/`): plays Crate's sounds in Ableton Live.

Install, update or remove them in **Preferences → Plugins → Crate's plug-ins**
(or Crate menu → Plug-ins…). That block is added by the desktop app
(`src/preload/plugins-panel.js`), so importing a new page doesn't remove it.
`bridge/` is an exact copy of the source inside the page. `pocketkit/Shared/` has the drum
engine that came from the Bridge.

Crate Kick and Crate Snare (`drums/`) are PocketKit's kick and snare designers on their own, with samples stacked on top. They
include `pocketkit/Source/Design.h`, so a change to the designers changes them too.

Crate Kick, Crate Snare, Crate Score, Crate Instrument, Combwreck and Cinderblock are built on the user's Mac by the
page (Preferences → My plug-ins), from the sources in `app/plugins`. `app/plugins/sounds` has
the recorded instruments that the page and those plug-ins play.

## Updates

Every push to `main` with a new version in `package.json` makes GitHub Actions
publish the release `v<version>` with the installers and `SHA256SUMS.txt`.

`codemagic.yaml` builds the Apple silicon dmg and the APK on [Codemagic](https://codemagic.io)
instead, for when GitHub Actions has no minutes left. Start a build there by hand and download
the files from it. It doesn't make a GitHub release, so Crate's updater doesn't see them, and
it doesn't run the APK on an emulator.

Crate (0.1.6 and later) checks for a newer release on launch and every 6 hours,
and has **Check for Updates…** in the Crate menu. On a Mac it downloads the .dmg
for the right chip, checks its checksum, swaps the new Crate.app in place of the
old one and reopens it.

The repository is private, so Crate needs a read-only token once
(Crate menu → **GitHub Access Token…**):

1. On GitHub: Settings → Developer settings → Fine-grained tokens → Generate new token.
2. Repository access: **Only select repositories** → `crate-desktop`.
3. Permissions → Repository permissions → **Contents: Read-only**.
4. Generate, copy, paste into Crate. It's kept encrypted with the Mac keychain.

## Run it from source

```sh
npm install
npm run import -- ~/Downloads/index.html   # the Crate artifact's page → app/crate.html
npm start
```

With no page imported yet, `npm start` opens a placeholder that checks the host.

`npm run smoke` loads the page, exercises the desktop API from the renderer and
exits non-zero on any mismatch. (On a headless Linux box: `xvfb-run -a npx electron . --smoke --no-sandbox`.)

`npm run check:page` and `npm run check:folders` drive the real page with Playwright
(launch, console errors, screenshot; add a folder, scan, audition, restart and
check the library persisted). Run them under `xvfb-run -a` on headless Linux.

`npm run dist:mac` / `dist:win` / `dist:linux` build installers with electron-builder
(a `.dmg` can only be built on a Mac; CI does all three, see `.github/workflows/build.yml`).
Mac builds are ad-hoc signed by `build/after-pack.js`; for notarized builds, add a
Developer ID certificate and remove `identity: null`.

## Layout

| Path | What |
| --- | --- |
| `src/main/main.js` | App startup, window, the `crate://app/` protocol that serves `app/` |
| `src/main/host.js` | IPC handlers behind the desktop API (fs, processes, menus, tray…) |
| `src/main/window-options.js` | `window.setOptions` rules and persistence |
| `src/preload/preload.js` | Exposes `window.claude.use()` to the page |
| `app/` | The page: `crate.html` (imported) or `placeholder.html` |
| `scripts/import-artifact.js` | Imports the artifact page and lists the APIs it calls |
| `bridge/` | Crate Bridge plugin source, exactly as embedded in the page |
| `scripts/build-bridge.sh` | Builds the plugin on macOS for bundling (`npm run build:bridge`) |
| `src/main/bridge-install.js` | Installs the bundled plugin into the user's plug-in folders |
| `docs/ARCHITECTURE.md` | How it fits together and the roadmap, including the Bridge |

## Notes

* Crate keeps its settings and library index in `localStorage`, which in this
  app lives in Electron's user-data folder. Settings from the copy installed
  through Claude don't carry over, but everything Crate writes to disk
  (`~/Music/Crate`: renders, projects, the plugin engine, the Bridge) is shared.
* The plugin engine and the Bridge build are macOS-only today; see
  `docs/ARCHITECTURE.md`.
