#!/usr/bin/env python3
"""build/sheet.png: every picture tests/ui_test.c took, side by side, to look over (Pillow)."""
import pathlib
from PIL import Image, ImageDraw
R = pathlib.Path(__file__).resolve().parents[1]; F = sorted((R / "build/shots").glob("*.ppm")); N = 6
s = Image.new("RGB", (N * 250, (len(F) + N - 1) // N * 262), (60, 60, 60)); d = ImageDraw.Draw(s)
for k, f in enumerate(F): s.paste(Image.open(f).resize((240, 240), 0), (k % N * 250 + 5, k // N * 262 + 5)); d.text((k % N * 250 + 8, k // N * 262 + 248), f.stem, fill=(255, 255, 255))
s.save(R / "build/sheet.png"); print(len(F), "pictures")
