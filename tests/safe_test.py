#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The call that wipes a W/'s tape is nowhere in the firmware, not even in pieces, and recording begins in one place only."""
import re, sys
from pathlib import Path
R = Path(__file__).resolve().parents[1]
src = {p: p.read_text() for d in ("src", "app") for p in (R / d).glob("*.[ch]")}
bad = [f"{p.name}: {w}" for p, s in src.items() for w in ("WARNING_", "clear_tape", "ii.raw", "ii_lead") if w.lower() in s.lower()]
code = {p.name: re.sub(r"/\*.*?\*/", "", s, flags=re.S) for p, s in src.items()}
if sum(s.count("rec_on()") for s in code.values()) != 1 or sum(s.count("wire_rec(1)") for s in code.values()) != 1:
    bad.append("recording begins somewhere else than C_REC")
# crow takes ^^ and a letter, even inside a string, for a command of its own: ^^f wipes the script it keeps
setup = re.search(r"L\[\] = \{(.*?)\};", code["wire.c"], re.S)
if not setup or "^^" in setup.group(1): bad.append("wire.c: ^^ in a line to crow")
if not src: bad.append("no sources")
print("\n".join("FAIL " + b for b in bad) or "safe_test: no line that wipes a tape; one place begins a recording")
sys.exit(bool(bad))
