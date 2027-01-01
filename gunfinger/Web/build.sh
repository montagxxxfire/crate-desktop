#!/bin/sh
# Rebuilds the browser version from the shared engine. Usage: Web/build.sh outdir
set -e
mkdir -p "$1"; set -- "$(cd "$1" && pwd)"
cd "$(dirname "$0")"
clang++ --target=wasm32 -std=c++17 -O3 -msimd128 -ffreestanding -nostdlib -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-builtin-memset -fno-builtin-memcpy \
  -Wl,--no-entry -Wl,--allow-undefined -Wl,-z,stack-size=65536 wasm.cpp -o "$1/engine.wasm"
c++ -std=c++17 table.cpp -o "$1/table" && "$1/table" > "$1/table.json"
python3 - "$1" <<'P'
import base64,sys
o=sys.argv[1]; p=open('page.html').read()
p=p.replace('/*TABLE*/null',open(o+'/table.json').read().strip()).replace('/*WASM*/',base64.b64encode(open(o+'/engine.wasm','rb').read()).decode())
open(o+'/index.html','w').write(p)
P
