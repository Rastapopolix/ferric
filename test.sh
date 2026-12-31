#!/bin/sh
# the engine, the panel and the screens against the stand-in tape, and the rules that keep a tape safe (gcc, Python)
set -e
cd "$(dirname "$0")"; mkdir -p build
python3 tools/names.py --check
python3 tests/safe_test.py
python3 tools/lay_builds.py --test
gcc -g -O1 -Wall -Wextra -Wdouble-promotion -Wno-misleading-indentation -Isrc -fsanitize=address,undefined -c src/tape.c -o build/tape.o
gcc -g -O1 -Wall -Wextra -Wdouble-promotion -Wno-misleading-indentation -Isrc -fsanitize=address,undefined -c src/wire.c -o build/wire.o
gcc -g -O2 -w -Isrc -Iweb -fsanitize=address,undefined tests/test.c web/wtape.c build/tape.o build/wire.o -lm -o build/t
./build/t
gcc -g -O1 -Wall -Wextra -Wno-misleading-indentation -Wno-implicit-fallthrough -Isrc -fsanitize=address,undefined -c src/synth.c -o build/synth.o
gcc -g -O1 -Wall -Wno-unused-function -Wno-misleading-indentation -Wdouble-promotion -Isrc -c src/ui.c -o build/ui.o
rm -rf build/shots; mkdir -p build/shots
gcc -g -O2 -w -Isrc -Iweb -fsanitize=address,undefined tests/ui_test.c web/wtape.c build/tape.o build/wire.o build/synth.o -lm -o build/u
./build/u
python3 tests/about_qr_test.py
# then the whole firmware, with Tessera's platform (tessera/, build.sh fetches it): clang, Pillow
[ -e tessera ] || { echo "no tessera/: the whole firmware is not tested"; exit 0; }
gcc -g -O2 -w -c web/wtape.c -o build/wtape.o
python3 tests/app_host.py tests/app_test.c build/app_test build/wtape.o
./build/app_test
python3 tools/cheatsheet.py --check
