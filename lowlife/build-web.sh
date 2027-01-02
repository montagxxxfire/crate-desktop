#!/bin/sh
# Builds Lowlife for the browser: the engine, the window, and the part that makes patches from sounds, as WebAssembly
set -e; cd "$(dirname "$0")"; mkdir -p Web/out
F="--target=wasm32 -O3 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -fno-threadsafe-statics -nostdlib -ffreestanding -std=c++17 -DLOW_WASM -DGUN_WASM -fvisibility=hidden -msimd128 -Wl,--no-entry -Wl,--export-dynamic -Wl,--export=__wasm_call_ctors -Wl,-z,stack-size=262144 -Wl,--allow-undefined"
for m in engine ui match; do clang++ $F -o Web/out/$m.wasm Web/$m.cpp; done
ls -la Web/out
