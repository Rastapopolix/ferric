/* SPDX-License-Identifier: GPL-3.0-only
 * The browser's host: the firmware's own code, its voice patched into the stand-in W/ (web/wtape.c) as you would patch it, and
 * the lines between them. What you hear is W/'s output. */
#include "ferric.h"
#include "ui.h"
#include "../web/wtape.h"
#define X(n) __attribute__((export_name(#n), used))
static float o_[2048], v_buf[32];
static uint8_t say_b[2048]; static uint32_t say_n;
/* the FM-1's flash sector, here: the page fills it before boot and keeps it when saved() moves on */
static uint8_t sector[4096]; static uint32_t saves;
int kp_read(uint8_t *b, uint32_t n) { uint32_t i; for (i = 0; i < n; i++) b[i] = sector[i]; return 1; }
int kp_write(const uint8_t *b, uint32_t n) { uint32_t i; for (i = 0; i < n; i++) sector[i] = b[i]; saves++; return 1; }
X(store) uint8_t *store(void) { return sector; }
X(saved) uint32_t saved(void) { return saves; }
X(rate) void rate_(float r) { (void)r; }
X(boot) void boot(void) { tape_boot(44100.f); syn_boot(44100.f); wt_boot(); W.plugged = 0; ui_boot(); say_n = 0; }
X(render) void render(uint32_t n)
{
    uint32_t at, k, i; uint8_t b[64];
    for (at = 0; at + 32u <= n && at < 2048u; at += 32u) {
        crow_here = (uint8_t)W.plugged;
        tape_block(32); syn_run(v_buf, 32);
        while ((k = wire_take(b, 64))) { wt_line(b, k); for (i = 0; i < k && say_n < sizeof say_b; i++) say_b[say_n++] = b[i]; }
        wt_run(v_buf, o_ + at, 32);
        while ((k = wt_say(b, 64))) wire_in(b, k);
    }
}
X(key) void key(int k, int d) { ui_key(k, d); }
X(btn) void btn(int b, int d) { ui_btn(b, d); }
X(enc) void enc(int e, int d) { ui_enc(e, d); host_on = host_wants; }
X(crow) void crow(int on) { W.plugged = on; host_on = host_wants = (uint8_t)on; }
X(engine) void engine(int on) { W.tape = on; }
X(draw) void draw(void) { ui_draw(); }
X(rgb) uint32_t rgb(int i) { return ui_rgb(i); }
X(day) void day(int d) { ui_day = (uint8_t)d; }
X(is_day) int is_day(void) { return ui_day; }
X(out) float *out(void) { return o_; }
X(screen) uint8_t *screen(void) { return fb; }
X(keys) uint8_t *keys(void) { return led_key; }
X(btns) uint8_t *btns(void) { return led_btn; }
X(view) void view(int v) { ui_view = (uint8_t)v; }              /* the site's pictures (src/site.c) */
X(prog) void prog(float p, int fail) { ui_prog = p; ui_fail = (uint8_t)fail; }
X(calm) void calm(int c) { ui_calm = (uint8_t)c; }

X(lines) uint32_t lines(void) { uint32_t n = say_n; say_n = 0; return n; }
X(lines_at) uint8_t *lines_at(void) { return say_b; }
X(wrec) int wrec(void) { return W.rec && W.play; }
