#!/bin/sh
# The page to try it on, one file: build/ferric.html (clang, wasm-ld, Python)
set -e
cd "$(dirname "$0")/.."; mkdir -p build
clang --target=wasm32 -O2 -ffreestanding -fno-builtin -nostdlib -Wall -Wno-misleading-indentation -Isrc \
  -Wl,--no-entry -Wl,-z,stack-size=65536 -o build/ferric.wasm src/tape.c src/wire.c src/synth.c src/ui.c src/web.c web/wtape.c web/mini.c
python3 - <<'P'
import base64, pathlib
b = lambda p: base64.b64encode(pathlib.Path(p).read_bytes()).decode()
s = pathlib.Path("web/page.html").read_text()
sh = pathlib.Path("web/shell.js").read_text().replace("export const", "const").replace("export function", "function")
s = s.replace("@FONT@", b("web/tessera-mono.woff")).replace("/*@SHELL@*/", sh).replace("@WASM@", b("build/ferric.wasm"))
pathlib.Path("build/ferric.html").write_text(s); print(len(s) // 1024, "KB")
P
