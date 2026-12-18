#!/bin/bash
# Builds the Crate Bridge plugin (VST3 + AU) from bridge/ on macOS, for
# bundling inside Crate.app. Same steps as bridge/build.sh (the page's own
# build), but universal (arm64 + x86_64) and it leaves the result in
# dist-bridge/ instead of installing it. bridge/ itself is never modified:
# the build runs in a copy.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="$ROOT/.bridge-build"
OUT="$ROOT/dist-bridge"
[ "$(uname)" = Darwin ] || { echo "The Bridge plugin builds on macOS only"; exit 1; }

mkdir -p "$WORK"
rsync -a --delete --exclude JUCE --exclude build "$ROOT/bridge/" "$WORK/"
cd "$WORK"
if [ ! -f JUCE/CMakeLists.txt ]; then rm -rf JUCE; git clone --depth 1 https://github.com/juce-framework/JUCE.git JUCE; fi
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build --config Release -j "$(sysctl -n hw.ncpu)" --target CrateBridge_VST3 CrateBridge_AU

rm -rf "$OUT"; mkdir -p "$OUT"
VST3="$(find build -type d -name 'Crate Bridge.vst3' -path '*_artefacts*' | head -1)"
AU="$(find build -type d -name 'Crate Bridge.component' -path '*_artefacts*' | head -1)"
[ -n "$VST3" ] && [ -n "$AU" ] || { echo "Built plugins not found"; exit 1; }
ditto "$VST3" "$OUT/Crate Bridge.vst3"
ditto "$AU" "$OUT/Crate Bridge.component"
for p in "$OUT/Crate Bridge.vst3" "$OUT/Crate Bridge.component"; do
  codesign --force --deep -s - "$p"
  codesign --verify --deep --strict "$p"
  lipo -info "$(find "$p/Contents/MacOS" -type f | head -1)"
done
echo "Bridge plugins in $OUT"
