#!/bin/bash
# Gets the JUCE version that pocketkit/build.sh names, into android/pocketkit/JUCE.
set -euo pipefail
cd "$(dirname "$0")"
COMMIT=$(sed -n 's/^JUCE_COMMIT=\([0-9a-f]\{40\}\).*/\1/p' ../../pocketkit/build.sh)
[ -n "$COMMIT" ] || { echo "No JUCE_COMMIT in pocketkit/build.sh"; exit 1; }
[ -f JUCE/CMakeLists.txt ] && [ "$(git -C JUCE rev-parse HEAD)" = "$COMMIT" ] && exit 0
rm -rf JUCE; git init -q JUCE
git -C JUCE fetch -q --depth 1 https://github.com/juce-framework/JUCE.git "$COMMIT"
git -C JUCE checkout -q FETCH_HEAD
