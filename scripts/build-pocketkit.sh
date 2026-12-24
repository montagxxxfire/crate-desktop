#!/bin/bash
# Builds the PocketKit plugin (VST3 + AU, universal) from pocketkit/ on macOS,
# for bundling inside Crate.app. Uses PocketKit's own build.sh with
# INSTALL=0, in a scratch copy laid out the way it expects (it includes
# ../bridge/Source), so pocketkit/ and bridge/ are never modified.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="$ROOT/.pocketkit-build"
OUT="$ROOT/dist-pocketkit"
[ "$(uname)" = Darwin ] || { echo "PocketKit's Mac plugins build on macOS only"; exit 1; }
mkdir -p "$WORK/bridge" "$WORK/pocketkit"
rsync -a --delete "$ROOT/bridge/Source/" "$WORK/bridge/Source/"
rsync -a --delete --exclude JUCE --exclude build "$ROOT/pocketkit/" "$WORK/pocketkit/"
INSTALL=0 ARCHS="arm64;x86_64" bash "$WORK/pocketkit/build.sh"
ART="$WORK/pocketkit/build/PocketKit_artefacts/Release"
rm -rf "$OUT"; mkdir -p "$OUT"
ditto "$ART/VST3/PocketKit.vst3" "$OUT/PocketKit.vst3"
ditto "$ART/AU/PocketKit.component" "$OUT/PocketKit.component"
for p in "$OUT"/*; do codesign --verify --deep --strict "$p"; lipo -info "$p/Contents/MacOS/"*; done
echo "PocketKit built into $OUT"
