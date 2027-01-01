#!/bin/sh
# Builds Highlife for the browser: the engine and the window as WebAssembly, and a table of controls and sounds
set -e; cd "$(dirname "$0")"; mkdir -p Web/out
F="--target=wasm32 -O3 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -fno-threadsafe-statics -nostdlib -ffreestanding -std=c++17 -DHIGH_WASM -fvisibility=hidden -msimd128 -Wl,--no-entry -Wl,--export-dynamic -Wl,--export=__wasm_call_ctors -Wl,-z,stack-size=262144 -Wl,--allow-undefined"
clang++ $F -o Web/out/engine.wasm Web/engine.cpp
clang++ $F -o Web/out/ui.wasm Web/ui.cpp
ls -la Web/out
