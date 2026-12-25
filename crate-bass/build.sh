#!/bin/bash
# Builds Crate Dubplate and installs it for you. Mac: VST3 + AU. Linux: VST3.
# Needs CMake, plus Xcode's command line tools (xcode-select --install) on the Mac.
set -euo pipefail
cd "$(dirname "$0")"
JUCE_COMMIT=2c30378c68f3a28774cb91b27bd2321992767d96     # 9.0.7, the same version PocketKit uses
command -v cmake >/dev/null || { echo "CMake is missing. On a Mac: brew install cmake, or get it from cmake.org"; exit 1; }
if [ ! -f JUCE/CMakeLists.txt ]; then
  echo "Getting JUCE"
  [ -d JUCE ] || git init -q JUCE
  git -C JUCE fetch -q --depth 1 https://github.com/juce-framework/JUCE.git "$JUCE_COMMIT"
  git -C JUCE checkout -q -f FETCH_HEAD
fi
ARGS=(-DCMAKE_BUILD_TYPE=Release -DCRATE_BASS_COPY=OFF)
TARGETS=(CrateBass_VST3)
if [ "$(uname)" = Darwin ]; then
  ARGS+=(-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 "-DCMAKE_OSX_ARCHITECTURES=${ARCHS:-$(uname -m)}")
  TARGETS+=(CrateBass_AU)
fi
cmake -S . -B build "${ARGS[@]}"
cmake --build build --config Release -j "$(getconf _NPROCESSORS_ONLN)" --target "${TARGETS[@]}"
OUT=build/CrateBass_artefacts/Release
if [ "$(uname)" = Darwin ]; then
  for p in "$OUT/VST3/Crate Dubplate.vst3" "$OUT/AU/Crate Dubplate.component"; do codesign --force --deep -s - "$p"; done
  [ "${INSTALL:-1}" = 1 ] || exit 0
  PLUG="${HOME:?}/Library/Audio/Plug-Ins"
  mkdir -p "$PLUG/VST3" "$PLUG/Components"
  rm -rf "${PLUG:?}/VST3/Crate Dubplate.vst3" "${PLUG:?}/Components/Crate Dubplate.component"
  ditto "$OUT/VST3/Crate Dubplate.vst3" "$PLUG/VST3/Crate Dubplate.vst3"
  ditto "$OUT/AU/Crate Dubplate.component" "$PLUG/Components/Crate Dubplate.component"
  killall -9 AudioComponentRegistrar 2>/dev/null || true
else
  [ "${INSTALL:-1}" = 1 ] || exit 0
  mkdir -p "${HOME:?}/.vst3"
  rm -rf "${HOME:?}/.vst3/Crate Dubplate.vst3"
  cp -r "$OUT/VST3/Crate Dubplate.vst3" "$HOME/.vst3/"
fi
echo "Crate Dubplate is installed. Rescan plug-ins in your DAW."
