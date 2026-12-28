#!/bin/bash
# Builds the Gunfinger plugin (VST3 + AU, universal) from gunfinger/ on macOS,
# for bundling inside Crate.app. Uses its own build.sh with INSTALL=0, in a
# scratch copy, so gunfinger/ is never modified. TESTS=1 also runs its checks.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="$ROOT/.gunfinger-build"
OUT="$ROOT/dist-gunfinger"
[ "$(uname)" = Darwin ] || { echo "Gunfinger's Mac plugins build on macOS only"; exit 1; }
mkdir -p "$WORK"
rsync -a --delete --exclude JUCE --exclude build "$ROOT/gunfinger/" "$WORK/"
INSTALL=0 ARCHS="arm64;x86_64" bash "$WORK/build.sh"
ART="$WORK/build/Gunfinger_artefacts/Release"
rm -rf "${ROOT:?}/dist-gunfinger"
mkdir -p "$OUT"
ditto "$ART/VST3/Gunfinger.vst3" "$OUT/Gunfinger.vst3"
ditto "$ART/AU/Gunfinger.component" "$OUT/Gunfinger.component"
for p in "$OUT"/*; do codesign --verify --deep --strict "$p"; lipo -info "$p/Contents/MacOS/"*; done
echo "Gunfinger built into $OUT"
