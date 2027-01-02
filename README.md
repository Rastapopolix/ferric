# Ferric, v0.1-dev

The FM-1 as the remote, the map and the memory of a W/ in its Tape engine, over a monome crow. For the M-VAVE FM-1.

Part of **[the Tessera family](https://rastapopolix.github.io/)**, free instruments for the M-VAVE FM-1. Not sure which one? [Pick by what you want to do](https://rastapopolix.github.io/#pick).

By Theo Dainis. Coded by Claude; designed with love and an obsessive attention to detail.

GPL-3.0-only. To go on Tessera's platform (Theo Dainis), itself from Melodee (keremimo) and Felucca (Leo Kuroshita, Hügelton
Instruments). W/ is by Whimsical Raps (Mannequins), crow by monome and Whimsical Raps; none of their code is here.

**Status: v0.1-dev, a test build. It works with a real crow and W/.** The whole
firmware is booted and played on a PC by its tests. A tap of SAVE keeps the places and the settings.

    ./test.sh             the tests; python3 tools/sheet.py then lays out every screen in build/sheet.png
    ./build.sh            the FM-1 package (JieLi's toolchain and SDK, or let GitHub build it: Actions, the run's artifact)
    web/build.sh          the site, build/site: project page, install, simulator, manual (clang, wasm-ld)
    tools/site.py         its pages, from web/pages/; tools/screens.py its pictures, drawn by the firmware's own code
    tests/page_test.py    the site in a browser (Playwright)

| File | |
| --- | --- |
| `src/tape.c` | where the head is, loops, places, SNAP, UNDO, the clock |
| `src/wire.c` | the lines to crow, their ration, crow's answers |
| `src/ui.c`, `draw.c`, `shore.c`, `boot.c` | the panel, the screens, SHORE (the tape as Tessera's landscape), the power-on |
| `src/keep.c` | what SAVE keeps, in one flash sector; the same file as Carpincho's |
| `src/menu.c`, `src/setup.c`, `src/own.h`, `src/wires.c` | the settings, HOME held: Ferric's own rows, and the list, MONITOR and the FM-1's own settings, which Carpincho and Insular have the same files for |
| `app/device.c` | the knobs' speed, the lights, the screen off, the battery |
| `src/mark.h` | the maker's mark, on ABOUT |
| `src/synth.c` | the white keys' voice, to play and record |
| `src/web.c`, `src/site.c` | the browser; the site's own pictures, never in the FM-1 |
| `docs/`, `web/pages/` | the site. `docs/shell.js` is the same file in Rinse, Insular and Carpincho |
| `src/about_qr.h` | ABOUT's code, the manual's address (`tools/about_qr.py`) |
| `app/app.c` | the FM-1: the hooks of Tessera's platform (`tessera/`, a pinned commit) |
| `web/wtape.c` | the stand-in crow and W/, for the browser and the tests, and the tape itself on Andamento (no crow there yet); never in the FM-1 |

`.github/workflows/build.yml` tests and builds it all on every push. On `main` it also puts the site and the newest package live, once
Settings > Pages > Source is GitHub Actions.

The audio owns the engine and all output. The panel asks through `tape_cmd`.

## What keeps a tape safe
- The call that wipes a tape is nowhere in the firmware; a test looks for it.
- Recording begins only with REC. UNDO, PLAY, a place, power-on or a machine's Start never begin it.
- A jump ends the recording first. A placed loop turns it off for the jump and on again.
- REC waits until ERASE has reached W/. ERASE is 0 at power-on: the first take is laid over what is there, not in place of it.
- STOP ends it. If the cable comes out, crow ends it by itself within about two seconds. An update stops it at once.

## The panel
| | |
| --- | --- |
| PLAY, REC, SEQ | roll or stop; record; mark a loop (start, end, off). With SNAP they wait for the bar, pressed twice they don't |
| KNOB 1-4 | SPD, ERASE, IN, MON on TAPE; else what the page shows |
| SELECT, SEL | choose a place, go to it. SAVE held: turn the pages, keep the place |
| ALGORITHM, PRESETS | how much tape is shown; along it, a second or a loop's length a click |
| Black keys 1-4 | REVERSE, HALF, DOUBLE (the loop's length), STOP while held |
| Black keys 5-11 | places 1-7; SAVE held: keep. Place 8 has no key: SELECT and SEL |
| White keys, OCT | the voice; LFO: they turn the tape's speed, C4 normal. Naturals only: the black keys are taken |
| HOME, EDIT, ENV, ARP, GLO | TAPE, PLACES, VOICE, SHORE, CLOCK |
| HOME held | the settings: color, day or night, USB host, how a loop is marked, knob acceleration, lights, screen off, idle, battery, monitor, about |
| FX, or SAVE + OCT- | UNDO. SAVE + FX: REDO. SAVE + OCT+ the ink, SAVE + GLO day or night |

## Not known yet
- How a loop is best marked on a real W/: LIVE, as the head passes, or PUT there after, which jumps. Both are built (settings, LOOP MARK).
- Whether `loop_scale` counts from the loop's first length or its last. Ferric asks W/ for the loop after, so it is right either way.
- STOP pressed on W/'s own panel isn't noticed: the place stays right, PLAY's light would not.

Identity `FM-1_337` ("FER" on a phone's keys), USB bcdDevice `0x0901`. No SysEx mark. Flash sector `0xF9000` (`FER1`), shared with Reel, Tessera MIDI, Achuma, Insular and
Carpincho: each overwrites the others'. Ferric asks before it writes over what isn't its own.

## To put it on an FM-1
It goes on with any installer that takes a file for the FM-1, such as Tessera's, and Tessera or any other firmware goes back the same way.
OCT- and OCT+ held for 5 s open the update entry if nothing else answers. USB HOST is off at power-on: hold HOME, KNOB 1 to USB HOST, KNOB 2. **PLAY stops the script on crow
until crow's next power-on. Try it on tape you don't mind losing.**
