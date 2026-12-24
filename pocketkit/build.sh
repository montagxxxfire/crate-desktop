#!/bin/bash
# Builds PocketKit and installs it for you. Mac: VST3 + AU. Linux: VST3.
# Needs CMake, plus Xcode's command line tools (xcode-select --install) on the Mac.
set -euo pipefail
cd "$(dirname "$0")"
JUCE_COMMIT=2c30378c68f3a28774cb91b27bd2321992767d96     # the version PocketKit was tested with (9.0.7)
command -v cmake >/dev/null || { echo "CMake is missing. On a Mac: brew install cmake, or get it from cmake.org"; exit 1; }
if [ ! -f JUCE/CMakeLists.txt ]; then
  echo "Getting JUCE"
  rm -rf JUCE; git init -q JUCE
  git -C JUCE fetch -q --depth 1 https://github.com/juce-framework/JUCE.git "$JUCE_COMMIT"
  git -C JUCE checkout -q FETCH_HEAD
fi
ARGS=(-DCMAKE_BUILD_TYPE=Release)
if [ "$(uname)" = Darwin ]; then ARGS+=(-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 "-DCMAKE_OSX_ARCHITECTURES=${ARCHS:-$(uname -m)}"); fi
cmake -S . -B build "${ARGS[@]}"
cmake --build build --config Release -j "$(getconf _NPROCESSORS_ONLN)" --target PocketKit_All
OUT=build/PocketKit_artefacts/Release
if [ "$(uname)" = Darwin ]; then
  for p in "$OUT/VST3/PocketKit.vst3" "$OUT/AU/PocketKit.component"; do codesign --force --deep -s - "$p"; done
  [ "${INSTALL:-1}" = 1 ] || exit 0
  V="$HOME/Library/Audio/Plug-Ins/VST3"; A="$HOME/Library/Audio/Plug-Ins/Components"; mkdir -p "$V" "$A"
  rm -rf "$V/PocketKit.vst3" "$A/PocketKit.component"
  ditto "$OUT/VST3/PocketKit.vst3" "$V/PocketKit.vst3"; ditto "$OUT/AU/PocketKit.component" "$A/PocketKit.component"
  killall -9 AudioComponentRegistrar 2>/dev/null || true
else
  [ "${INSTALL:-1}" = 1 ] || exit 0
  mkdir -p "$HOME/.vst3"; rm -rf "$HOME/.vst3/PocketKit.vst3"; cp -r "$OUT/VST3/PocketKit.vst3" "$HOME/.vst3/"
fi
echo "PocketKit is installed. Rescan plug-ins in your DAW."
