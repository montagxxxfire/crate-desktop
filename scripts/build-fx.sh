#!/bin/bash
# Builds the Crate FX plugin (VST3 + AU, universal) from crate-fx/ on
# macOS, for bundling inside Crate.app. Uses its own build.sh with INSTALL=0,
# in a scratch copy, so crate-fx/ is never modified.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="$ROOT/.fx-build"
OUT="$ROOT/dist-fx"
[ "$(uname)" = Darwin ] || { echo "Crate FX's Mac plugins build on macOS only"; exit 1; }
mkdir -p "$WORK"
rsync -a --delete --exclude JUCE --exclude build "$ROOT/crate-fx/" "$WORK/"
INSTALL=0 ARCHS="arm64;x86_64" bash "$WORK/build.sh"
ART="$WORK/build/CrateBass_artefacts/Release"
rm -rf "${ROOT:?}/dist-fx"
mkdir -p "$OUT"
ditto "$ART/VST3/Crate FX.vst3" "$OUT/Crate FX.vst3"
ditto "$ART/AU/Crate FX.component" "$OUT/Crate FX.component"
for p in "$OUT"/*; do codesign --verify --deep --strict "$p"; lipo -info "$p/Contents/MacOS/"*; done
echo "Crate FX built into $OUT"
