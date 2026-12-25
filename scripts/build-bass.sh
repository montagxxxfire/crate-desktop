#!/bin/bash
# Builds the Crate Dubplate plugin (VST3 + AU, universal) from crate-bass/ on
# macOS, for bundling inside Crate.app. Uses its own build.sh with INSTALL=0,
# in a scratch copy, so crate-bass/ is never modified.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="$ROOT/.bass-build"
OUT="$ROOT/dist-bass"
[ "$(uname)" = Darwin ] || { echo "Crate Dubplate's Mac plugins build on macOS only"; exit 1; }
mkdir -p "$WORK"
rsync -a --delete --exclude JUCE --exclude build "$ROOT/crate-bass/" "$WORK/"
INSTALL=0 ARCHS="arm64;x86_64" bash "$WORK/build.sh"
ART="$WORK/build/CrateBass_artefacts/Release"
rm -rf "${ROOT:?}/dist-bass"
mkdir -p "$OUT"
ditto "$ART/VST3/Crate Dubplate.vst3" "$OUT/Crate Dubplate.vst3"
ditto "$ART/AU/Crate Dubplate.component" "$OUT/Crate Dubplate.component"
for p in "$OUT"/*; do codesign --verify --deep --strict "$p"; lipo -info "$p/Contents/MacOS/"*; done
echo "Crate Dubplate built into $OUT"
