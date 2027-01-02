#!/bin/sh
# Builds Clatter for Crate's page
set -e; cd "$(dirname "$0")"; mkdir -p Web/out
clang++ --target=wasm32 -O3 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -fno-threadsafe-statics -nostdlib -ffreestanding -std=c++17 -fvisibility=hidden -msimd128 -Wl,--no-entry -Wl,--export-dynamic -Wl,--export=__wasm_call_ctors -Wl,-z,stack-size=1048576 -Wl,--allow-undefined -Wl,--strip-all -o Web/out/clatter.wasm Web/web.cpp
ls -la Web/out
