#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The site's pictures, drawn by the firmware's own code: docs/img/screen-*.png night and day, the maker's mark, the hub's card, the
link preview and the icons (tools/logo.svg); and build/site-sheet.png, all of them to look over. Pillow, cairosvg."""
import io, pathlib, subprocess
import cairosvg
from PIL import Image
R = pathlib.Path(__file__).resolve().parents[1]; B = R / "build/site-shots"; B.mkdir(parents=True, exist_ok=True); D = R / "docs/img"; D.mkdir(parents=True, exist_ok=True)
C = r"""
#include "../src/ui.c"
#include "../tests/flash.h"
#include "wtape.h"
#include <stdio.h>
static int day;
static void ms(int m) { uint8_t b[65]; uint32_t n; float o[32]; static float left; static int fr; for (left += (float)m * 44.1f; left >= 32; left -= 32) { crow_here = (uint8_t)W.plugged; tape_block(32); syn_run(o, 32); while ((n = wire_take(b, 64))) wt_line(b, n); wt_run(o, 0, 32); while ((n = wt_say(b, 64))) wire_in(b, n); if (++fr % 46 == 0) ui_draw(); } }
static void press(int b) { ui_btn(b, 1); ms(2); ui_btn(b, 0); ms(2); }
static void keep(int k) { ui_btn(B_SAVE, 1); ui_key(k, 1); ui_key(k, 0); ms(5); ui_btn(B_SAVE, 0); }
static void shot(const char *n) { char p[99]; FILE *f; int i, w = ui_view == UV_WIDE ? 240 : 120, h = ui_view == UV_WIDE ? 100 : 120; msg_t = 0; for (i = 0; i < 4; i++) knob_t[i] = 0; ui_draw(); sprintf(p, "build/site-shots/%s%s.ppm", n, day ? "-day" : ""); f = fopen(p, "wb"); fprintf(f, "P6 %d %d 255\n", w, h); for (i = 0; i < w * h; i++) { uint32_t c = ui_rgb(fb[i]); fputc((int)(c >> 16), f); fputc((int)(c >> 8 & 255), f); fputc((int)(c & 255), f); } fclose(f); }
int main(int argc, char **argv)
{
    int i; static const uint8_t T_[] = {7, 11, 14, 19, 14, 11};
    (void)argv; day = argc > 1; tape_boot(44100); syn_boot(44100); wt_boot(); W.plugged = 1; host_on = host_wants = 1; ui_boot(); ui_day = (uint8_t)day; host_cpu = 9; ms(3000);
    press(B_PLAY); ms(2000); press(B_REC); ms(3000); for (i = 0; i < 6; i++) { ui_key(T_[i], 1); ms(400); ui_key(T_[i], 0); ms(260); } press(B_SEQ); ms(5400); press(B_REC); ms(2700); press(B_SEQ); ms(4200); shot("screen-tape");
    keep(10); press(B_SEQ); for (i = 0; i < 5; i++) ui_enc(K_PRESETS, 4), ms(900); keep(13); for (i = 0; i < 6; i++) ui_enc(K_PRESETS, 4), ms(900); keep(15); ui_enc(K_1, -5); for (i = 0; i < 4; i++) ui_enc(K_PRESETS, 4), ms(900); keep(17); ui_key(10, 1); ui_key(10, 0); ms(3500);
    ui_btn(B_OCTU, 1); ms(600); shot("screen-help"); ui_btn(B_OCTU, 0); press(B_EDIT); ms(300); shot("screen-places"); press(B_ENV); ui_key(11, 1); ms(300); shot("screen-voice"); ui_key(11, 0);
    press(B_ARP); ms(1500); for (i = 0; i < 4; i++) { ui_key(T_[i], 1); ms(150); ui_key(T_[i], 0); } shot("screen-shore");
    press(B_GLO); ms(700); shot("screen-clock"); ui_btn(B_HOME, 1); ms(500); ui_btn(B_HOME, 0); ui_power(3); ms(300); shot("screen-setup"); for (i = 0; i < 10; i++) ui_enc(K_1, 1); press(B_OCTU); fd_heard(0, 33, 64); fd_heard(0, 34, 50); ms(3000); shot("screen-faders"); fd_boot(); press(B_OCTD); ui_enc(K_1, 1); press(B_OCTU); ms(200); shot("screen-monitor"); press(B_OCTD); ui_enc(K_1, 1); press(B_OCTU); ms(200); about_n = 2; shot("mark"); about_n = 0; tt = 0; shot("screen-about");
    ui_view = UV_WIDE; tt = 2.3f; shot("wide"); ui_view = UV_HUB; shot("hub"); ui_view = UV_INSTALL; shot("install-0"); ui_prog = .45f; for (i = 0; i < 90; i++) ui_draw(); shot("install-1"); ui_fail = 1; shot("install-2"); ui_fail = 0; ui_prog = 1; for (i = 0; i < 90; i++) ui_draw(); shot("install-3");
    return 0;
}
"""
(R / "build/site-shots.c").write_text(C)
subprocess.run(["gcc", "-g", "-O1", "-w", "-DFE_WIDE", "-Isrc", "-Iweb", "-fsanitize=address,undefined", "build/site-shots.c", "src/tape.c", "src/wire.c", "src/synth.c", "web/wtape.c", "-lm", "-o", "build/site-shots_"], check=True, cwd=R)
for a in ([], ["day"]): subprocess.run([str(R / "build/site-shots_"), *a], check=True, cwd=R)
im = {p.stem: Image.open(p).convert("RGB") for p in sorted(B.glob("*.ppm"))}
big = lambda i, k: i.resize((i.width * k, i.height * k), 0)
for n, i in im.items():
    if n.startswith(("screen-", "mark")): i.quantize(8).save(D / f"{n}.png")
big(im["hub"], 8).quantize(8).save(D / "hub-card.png")
o = Image.new("RGB", (1200, 630)); o.paste(big(im["wide"], 5), (0, 65)); o.quantize(8).save(D / "og.png")
L = (R / "tools/logo.svg").read_text(); (D / "icon.svg").write_text(L)            # the logo: on black; on the page's own ground
(D / "brand.svg").write_text(L.replace("#000", "#111")); (D / "brand-day.svg").write_text(L.replace("#000", "#ece4d0").replace("#FFB0D8", "#8C102E"))
for n, k in (("icon", 32), ("icon-180", 180)): Image.open(io.BytesIO(cairosvg.svg2png(bytestring=L.encode(), output_width=k, output_height=k))).convert("RGB").save(D / f"{n}.png")
s = Image.new("RGB", (8 * 250, (len(im) + 7) // 8 * 262), (60, 60, 60))
for k, (n, i) in enumerate(im.items()): s.paste(i.resize((240, 240 * i.height // i.width), 0), (k % 8 * 250 + 5, k // 8 * 262 + 5))
s.save(R / "build/site-sheet.png"); print(" ".join(im))
