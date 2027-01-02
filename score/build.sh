#!/bin/bash
# Builds Crate Score on this Mac and installs it for this user, keeping a copy of any version that was there.
set -e
E="$HOME/Music/Crate/.engine"; B="$E/crate-score"; T="$E/bridge"; J="$E/juce-8.0.15"; mkdir -p "$T"; cd "$B"
V="$HOME/Library/Audio/Plug-Ins/VST3/Crate Score.vst3"; A="$HOME/Library/Audio/Plug-Ins/Components/Crate Score.component"
echo "STEP Checking Apple's developer tools"
if ! xcode-select -p >/dev/null 2>&1 || ! xcrun --find clang >/dev/null 2>&1; then xcode-select --install >/dev/null 2>&1 || true; echo "NEEDXCODE"; exit 3; fi
echo "STEP Checking CMake"
CM="$(command -v cmake || true)"
if [ -z "$CM" ] && [ -x "$T/cmake/CMake.app/Contents/bin/cmake" ]; then CM="$T/cmake/CMake.app/Contents/bin/cmake"; fi
if [ -z "$CM" ]; then echo "STEP Downloading CMake"; curl -fL --retry 2 -o "$T/cmake.tgz" https://github.com/Kitware/CMake/releases/download/v3.31.6/cmake-3.31.6-macos-universal.tar.gz; mkdir -p "$T/cmake"; tar -xzf "$T/cmake.tgz" -C "$T/cmake" --strip-components 1; CM="$T/cmake/CMake.app/Contents/bin/cmake"; fi
echo "STEP Getting JUCE"
if [ ! -f "$J/CMakeLists.txt" ]; then git clone --depth 1 --branch 8.0.15 https://github.com/juce-framework/JUCE.git "$J"; fi
# Pro Tools: an AAX plug-in is made as well when Music/Crate has a folder called "AAX SDK" (or AAX_SDK names one). Avid's SDK goes in it.
# It can also be left empty: JUCE comes with a copy of the SDK, and that one is used
AX=""
for d in "${AAX_SDK:-}" "$HOME/Music/Crate/AAX SDK"; do
  if [ -n "$d" ] && [ -d "$d" ]; then
    for s in "$d" "$d"/* "$J/modules/juce_audio_plugin_client/AAX/SDK"; do
      if [ -z "$AX" ] && [ -f "$s/Interfaces/AAX.h" ] && [ -d "$s/Interfaces/ACF" ]; then AX="$s"; fi
    done
  fi
done
for f in Assets/*.b64; do base64 -D -i "$f" -o "${f%.b64}"; done
# one set of recordings for every Crate plug-in. The copies inside the plug-ins are clones, which take no extra space
S="$HOME/Library/Application Support/Crate/Sounds"; mkdir -p "$S" Sounds
clone() { rm -f "$2"; cp -c "$1" "$2" 2>/dev/null || cp "$1" "$2"; }
for f in Sounds/*.pack; do if [ -s "$f" ]; then clone "$f" "$S/$(basename "$f").new"; mv -f "$S/$(basename "$f").new" "$S/$(basename "$f")"; fi; done
if [ "$(ls "$S"/*.pack 2>/dev/null | wc -l)" -lt 40 ]; then echo "fatal: the instrument recordings are missing. Quit Crate, open it again, then press the button again"; exit 5; fi
echo "STEP Configuring"
"$CM" -S . -B build -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR="$J" -DCMAKE_OSX_ARCHITECTURES="$(uname -m)" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 "-DAAX_SDK_PATH=$AX"
echo "STEP Building: a few minutes the first time"
"$CM" --build build --config Release -j "$(sysctl -n hw.ncpu)" --target CrateScore_VST3 CrateScore_AU
NV="$(find build -type d -name "Crate Score.vst3" | head -1)"; NA="$(find build -type d -name "Crate Score.component" | head -1)"
if [ -z "$NV" ] || [ -z "$NA" ]; then echo "fatal: the built plug-ins were not found"; exit 4; fi
if [ -d "$V" ] || [ -d "$A" ]; then
  echo "STEP Keeping a copy of the version you have"
  K="$HOME/Music/Crate/Plug-in backups/$(date +%Y-%m-%d_%H%M%S)"; mkdir -p "$K"
  for p in "$V" "$A"; do if [ -d "$p" ]; then cp -Rc "$p" "$K/" 2>/dev/null || ditto "$p" "$K/$(basename "$p")"; fi; done
fi
echo "STEP Installing"
mkdir -p "$(dirname "$V")" "$(dirname "$A")"
ditto "$NV" "$V"; ditto "$NA" "$A"
echo "STEP Adding the recordings"
for p in "$V" "$A"; do mkdir -p "$p/Contents/Resources/Sounds"; for f in "$S"/*.pack; do clone "$f" "$p/Contents/Resources/Sounds/$(basename "$f")"; done; done
codesign --force --deep -s - "$V"; codesign --force --deep -s - "$A"
killall -9 AudioComponentRegistrar 2>/dev/null || true
# the Pro Tools version comes last, so if anything goes wrong here the VST3 and Audio Unit are already in
aax_put() { # puts it in folder $1. One that was there moves to Plug-in backups
  mkdir -p "$1" 2>/dev/null; [ -d "$1" ] && [ -w "$1" ] || return 1
  if [ -d "$1/Crate Score.aaxplugin" ]; then K="$HOME/Music/Crate/Plug-in backups/$(date +%Y-%m-%d_%H%M%S)"; mkdir -p "$K" && mv "$1/Crate Score.aaxplugin" "$K/" || return 1; fi
  ditto "$NX" "$1/Crate Score.aaxplugin"
}
if [ -n "$AX" ]; then
  echo "STEP Building the Pro Tools version"
  NX=""; X="/Library/Application Support/Avid/Audio/Plug-Ins"; L="It opens in Pro Tools Developer. Ordinary Pro Tools will not open it until it is signed with PACE's tools"
  if "$CM" --build build --config Release -j "$(sysctl -n hw.ncpu)" --target CrateScore_AAX > build/aax.log 2>&1; then NX="$(find build -type d -name "Crate Score.aaxplugin" | head -1)"; fi
  if [ -n "$NX" ]; then mkdir -p "$NX/Contents/Resources/Sounds"; for f in "$S"/*.pack; do clone "$f" "$NX/Contents/Resources/Sounds/$(basename "$f")"; done; fi
  if [ -z "$NX" ] || ! codesign --force --deep -s - "$NX"; then echo "NOTE The Pro Tools version did not build. The VST3 and Audio Unit are fine. $(grep -i -m1 'error' build/aax.log || true)"
  elif [ -d "$X" ] && aax_put "$X"; then echo "NOTE The Pro Tools version is in $X. $L"
  elif aax_put "$HOME/Music/Crate/AAX plug-ins"; then echo "NOTE The Pro Tools version is in Music/Crate/AAX plug-ins. In Finder, drag it to $X (your Mac asks for your password). $L"
  else echo "NOTE The Pro Tools version was built, but could not be copied to Music/Crate/AAX plug-ins"; fi
fi
echo "DONE"
