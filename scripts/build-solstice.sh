#!/bin/bash
# Builds the Solstice plugin (VST3 + AU, universal) from solstice/ on macOS,
# for bundling inside Crate.app. Uses its own build.sh with INSTALL=0, in a
# scratch copy, so solstice/ is never modified. TESTS=1 also runs its checks.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="$ROOT/.solstice-build"
OUT="$ROOT/dist-solstice"
[ "$(uname)" = Darwin ] || { echo "Solstice's Mac plugins build on macOS only"; exit 1; }
mkdir -p "$WORK"
rsync -a --delete --exclude JUCE --exclude build "$ROOT/solstice/" "$WORK/"
INSTALL=0 ARCHS="arm64;x86_64" bash "$WORK/build.sh"
ART="$WORK/build/Solstice_artefacts/Release"
rm -rf "${ROOT:?}/dist-solstice"
mkdir -p "$OUT"
ditto "$ART/VST3/Solstice.vst3" "$OUT/Solstice.vst3"
ditto "$ART/AU/Solstice.component" "$OUT/Solstice.component"
for p in "$OUT"/*; do codesign --verify --deep --strict "$p"; lipo -info "$p/Contents/MacOS/"*; done
echo "Solstice built into $OUT"
