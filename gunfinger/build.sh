#!/bin/bash
# Builds Gunfinger and installs it for you. Mac: VST3 + AU. Linux: VST3.
# Needs CMake, plus Xcode's command line tools (xcode-select --install) on the Mac.
set -euo pipefail
cd "$(dirname "$0")"
JUCE_COMMIT=91ad83ae34a81e0833b1a2b0866f54846370ae53     # 8.0.15
command -v cmake >/dev/null || { echo "CMake is missing. On a Mac: brew install cmake, or get it from cmake.org"; exit 1; }
if [ ! -f JUCE/CMakeLists.txt ]; then
  echo "Getting JUCE"
  [ -d JUCE ] || git init -q JUCE
  git -C JUCE fetch -q --depth 1 https://github.com/juce-framework/JUCE.git "$JUCE_COMMIT"
  git -C JUCE checkout -q -f FETCH_HEAD
fi
ARGS=(-DCMAKE_BUILD_TYPE=Release "-DJUCE_PATH=$PWD/JUCE")
[ "${INSTALL:-1}" = 1 ] || ARGS+=(-DGUNFINGER_INSTALL=OFF)
TARGETS=(Gunfinger_VST3)
if [ "$(uname)" = Darwin ]; then
  ARGS+=(-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 "-DCMAKE_OSX_ARCHITECTURES=${ARCHS:-$(uname -m)}")
  TARGETS+=(Gunfinger_AU)
fi
if [ "${TESTS:-0}" = 1 ]; then ARGS+=(-DGUNFINGER_TESTS=ON); TARGETS+=(EngineTests PluginTests); fi
cmake -S . -B build "${ARGS[@]}"
cmake --build build --config Release -j "$(getconf _NPROCESSORS_ONLN)" --target "${TARGETS[@]}"
if [ "$(uname)" = Darwin ]; then
  OUT=build/Gunfinger_artefacts/Release
  for p in "$OUT/VST3/Gunfinger.vst3" "$OUT/AU/Gunfinger.component"; do codesign --force --deep -s - "$p"; done
fi
if [ "${TESTS:-0}" = 1 ]; then
  mkdir -p build/renders
  "$(find build -type f -name EngineTests | head -1)" build/renders
  "$(find build -type f -name PluginTests | head -1)" "$PWD/build/Gunfinger_artefacts/Release/VST3/Gunfinger.vst3" build/editor.png
fi
echo "Gunfinger is built."
