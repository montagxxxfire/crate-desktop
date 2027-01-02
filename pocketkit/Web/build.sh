#!/bin/sh
# Builds PocketKit's sound code for Crate's page
set -e; cd "$(dirname "$0")"; mkdir -p out; GCC=$(ls /usr/include/c++ | sort -n | tail -1); CL=$(clang++ -print-resource-dir)
clang++ --target=wasm32 -O3 -msimd128 -ffast-math -fno-finite-math-only -std=c++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fvisibility=hidden -D_GLIBCXX_EXTERN_TEMPLATE=0 -Ishim -I../Shared -I/usr/include/c++/$GCC -I/usr/include/x86_64-linux-gnu/c++/$GCC -isystem $CL/include -idirafter /usr/include/x86_64-linux-gnu -idirafter /usr/include -nostdlib -Wl,--no-entry -Wl,--export-dynamic -Wl,--export=__wasm_call_ctors -Wl,-z,stack-size=1048576 -Wl,--allow-undefined -Wl,--strip-all -o out/pocketkit.wasm dsp.cpp
ls -la out
