#!/bin/bash
set -e
B="$HOME/Music/Crate/.engine/bridge"; cd "$B"
echo "STEP Checking Apple's developer tools"
if ! xcode-select -p >/dev/null 2>&1 || ! xcrun --find clang >/dev/null 2>&1; then xcode-select --install >/dev/null 2>&1 || true; echo "NEEDXCODE"; exit 3; fi
echo "STEP Checking CMake"
CM="$(command -v cmake || true)"
if [ -z "$CM" ] && [ -x "$B/cmake/CMake.app/Contents/bin/cmake" ]; then CM="$B/cmake/CMake.app/Contents/bin/cmake"; fi
if [ -z "$CM" ]; then echo "STEP Downloading CMake"; curl -fL --retry 2 -o cmake.tgz https://github.com/Kitware/CMake/releases/download/v3.31.6/cmake-3.31.6-macos-universal.tar.gz; mkdir -p cmake; tar -xzf cmake.tgz -C cmake --strip-components 1; rm -f cmake.tgz; CM="$B/cmake/CMake.app/Contents/bin/cmake"; fi
echo "STEP Getting JUCE"
if [ ! -f JUCE/CMakeLists.txt ]; then rm -rf JUCE; git clone --depth 1 https://github.com/juce-framework/JUCE.git JUCE; fi
echo "STEP Configuring"
"$CM" -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="$(uname -m)" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
echo "STEP Building: a few minutes the first time"
"$CM" --build build --config Release -j "$(sysctl -n hw.ncpu)" --target CrateBridge_VST3 CrateBridge_AU
echo "STEP Installing"
for p in "$HOME/Library/Audio/Plug-Ins/VST3/Crate Bridge.vst3" "$HOME/Library/Audio/Plug-Ins/Components/Crate Bridge.component"; do if [ -d "$p" ]; then codesign --force --deep -s - "$p"; fi; done
killall -9 AudioComponentRegistrar 2>/dev/null || true
echo "DONE"
