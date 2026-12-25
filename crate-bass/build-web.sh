#!/bin/sh
# Compiles the engine to WebAssembly and packs it into web/engine.js
set -e; cd "$(dirname "$0")"
clang++ --target=wasm32 -O3 -ffast-math -fno-finite-math-only -std=c++17 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fvisibility=hidden -nostdlib -Wl,--no-entry -Wl,--export-dynamic -Wl,--export=__wasm_call_ctors -Wl,-z,stack-size=262144 -o web/engine.wasm web/wasm.cpp
node -e "const f=require('fs');f.writeFileSync('web/engine.js','window.CRATE_BASS_WASM=\"'+f.readFileSync('web/engine.wasm').toString('base64')+'\";\n')"
ls -l web/engine.wasm
