#!/bin/sh
# Builds Perform for Crate's page
set -e; cd "$(dirname "$0")"; mkdir -p out
clang++ --target=wasm32 -Oz -ffast-math -fno-exceptions -fno-rtti -fno-threadsafe-statics -nostdlib -ffreestanding -std=c++17 -fvisibility=hidden -Wl,--no-entry -Wl,--export-dynamic -Wl,--export=__wasm_call_ctors -Wl,-z,stack-size=393216 -Wl,--allow-undefined -Wl,--strip-all -o out/perform.wasm web.cpp
ls -la out
