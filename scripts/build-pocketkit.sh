#!/bin/bash
# Builds the PocketKit plugin (VST3 + AU, universal) from pocketkit/ on macOS,
# for bundling inside Crate.app. Uses PocketKit's own build.sh with
# INSTALL=0, in a scratch copy, so pocketkit/ is never modified.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="$ROOT/.pocketkit-build"
OUT="$ROOT/dist-pocketkit"
[ "$(uname)" = Darwin ] || { echo "PocketKit's Mac plugins build on macOS only"; exit 1; }
mkdir -p "$WORK/pocketkit"
rsync -a --delete --exclude JUCE --exclude build "$ROOT/pocketkit/" "$WORK/pocketkit/"
mkdir -p "$WORK/drums"   # its Full designer compiles from these sources. Crate Kick and Crate Snare themselves are not built here
rsync -a --delete --exclude JUCE --exclude build "$ROOT/drums/" "$WORK/drums/"
INSTALL=0 ARCHS="arm64;x86_64" bash "$WORK/pocketkit/build.sh"
ART="$WORK/pocketkit/build/PocketKit_artefacts/Release"
rm -rf "$OUT"; mkdir -p "$OUT"
ditto "$ART/VST3/PocketKit.vst3" "$OUT/PocketKit.vst3"
ditto "$ART/AU/PocketKit.component" "$OUT/PocketKit.component"
for p in "$OUT"/*; do codesign --verify --deep --strict "$p"; lipo -info "$p/Contents/MacOS/"*; done
echo "PocketKit built into $OUT"
