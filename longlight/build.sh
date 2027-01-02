#!/bin/bash
# Builds Longlight on this Mac and installs it for this user, keeping a copy of any version that was there.
set -e
E="$HOME/Music/Crate/.engine"; B="$E/longlight"; T="$E/bridge"; J="$E/juce-8.0.15"; mkdir -p "$T"; cd "$B"
V="$HOME/Library/Audio/Plug-Ins/VST3/Longlight.vst3"; A="$HOME/Library/Audio/Plug-Ins/Components/Longlight.component"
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
echo "STEP Configuring"
"$CM" -S . -B build -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH="$J" -DLONGLIGHT_INSTALL=OFF -DCMAKE_OSX_ARCHITECTURES="$(uname -m)" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 "-DAAX_SDK_PATH=$AX"
echo "STEP Building: a few minutes the first time"
"$CM" --build build --config Release -j "$(sysctl -n hw.ncpu)" --target Longlight_VST3 Longlight_AU
NV="$(find build -type d -name Longlight.vst3 | head -1)"; NA="$(find build -type d -name Longlight.component | head -1)"
if [ -z "$NV" ] || [ -z "$NA" ]; then echo "fatal: the built plug-ins were not found"; exit 4; fi
if [ -d "$V" ] || [ -d "$A" ]; then
  echo "STEP Keeping a copy of the version you have"
  K="$HOME/Music/Crate/Plug-in backups/$(date +%Y-%m-%d_%H%M%S)"; mkdir -p "$K"
  for p in "$V" "$A"; do if [ -d "$p" ]; then ditto "$p" "$K/$(basename "$p")"; fi; done
fi
# this synth was called Highlife until January 2027. Two copies of the same plug-in confuse a DAW, so the old one goes to the backups
for p in "$HOME/Library/Audio/Plug-Ins/VST3/Highlife.vst3" "$HOME/Library/Audio/Plug-Ins/Components/Highlife.component"; do
  if [ -d "$p" ] && grep -q "com.crate.highlife<" "$p/Contents/Info.plist" 2>/dev/null; then O="$HOME/Music/Crate/Plug-in backups/$(date +%Y-%m-%d_%H%M%S)"; mkdir -p "$O"; mv "$p" "$O/"; fi
done
echo "STEP Installing"
mkdir -p "$(dirname "$V")" "$(dirname "$A")"
ditto "$NV" "$V"; ditto "$NA" "$A"
codesign --force --deep -s - "$V"; codesign --force --deep -s - "$A"
killall -9 AudioComponentRegistrar 2>/dev/null || true
# the Pro Tools version comes last, so if anything goes wrong here the VST3 and Audio Unit are already in
aax_put() { # puts it in folder $1. One that was there moves to Plug-in backups
  mkdir -p "$1" 2>/dev/null; [ -d "$1" ] && [ -w "$1" ] || return 1
  if [ -d "$1/Longlight.aaxplugin" ]; then K="$HOME/Music/Crate/Plug-in backups/$(date +%Y-%m-%d_%H%M%S)"; mkdir -p "$K" && mv "$1/Longlight.aaxplugin" "$K/" || return 1; fi
  ditto "$NX" "$1/Longlight.aaxplugin"
}
if [ -n "$AX" ]; then
  echo "STEP Building the Pro Tools version"
  NX=""; X="/Library/Application Support/Avid/Audio/Plug-Ins"; L="It opens in Pro Tools Developer. Ordinary Pro Tools will not open it until it is signed with PACE's tools"
  if "$CM" --build build --config Release -j "$(sysctl -n hw.ncpu)" --target Longlight_AAX > build/aax.log 2>&1; then NX="$(find build -type d -name "Longlight.aaxplugin" | head -1)"; fi
  if [ -z "$NX" ] || ! codesign --force --deep -s - "$NX"; then echo "NOTE The Pro Tools version did not build. The VST3 and Audio Unit are fine. $(grep -i -m1 'error' build/aax.log || true)"
  elif [ -d "$X" ] && aax_put "$X"; then echo "NOTE The Pro Tools version is in $X. $L"
  elif aax_put "$HOME/Music/Crate/AAX plug-ins"; then echo "NOTE The Pro Tools version is in Music/Crate/AAX plug-ins. In Finder, drag it to $X (your Mac asks for your password). $L"
  else echo "NOTE The Pro Tools version was built, but could not be copied to Music/Crate/AAX plug-ins"; fi
fi
echo "DONE"
