#!/bin/sh
# The site in build/site: docs/ and the firmware's own code, with the stand-in tape, as WebAssembly (clang and wasm-ld, LLVM 14 or later)
set -e
cd "$(dirname "$0")/.."
python3 tools/site.py --check
mkdir -p build; rm -rf build/site
clang --target=wasm32 -O2 -ffreestanding -fno-builtin -nostdlib -DFE_WIDE -Wall -Wno-misleading-indentation -Isrc \
  -Wl,--no-entry -Wl,-z,stack-size=65536 -o build/ferric.wasm src/tape.c src/wire.c src/synth.c src/ui.c src/web.c web/wtape.c web/mini.c
cp -r docs build/site
cp build/ferric.wasm build/site/
ls -l build/ferric.wasm
