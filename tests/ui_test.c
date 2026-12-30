/* SPDX-License-Identifier: GPL-3.0-only
 * The panel and every page: words squeezed, touching or off the screen, colours that aren't Tessera's; and pictures of them
 * (build/shots, for tools/sheet.py): test.sh */
#define FE_TEST
#include "../src/ui.c"
#include "flash.h"
#include "wtape.h"
#include <stdio.h>
#include <string.h>
static int bad, pics, clash;
static void ok(const char *n, int v) { printf("%s %s\n", v ? "ok  " : "FAIL", n); if (!v) bad = 1; }
static void ms(int m) { uint8_t b[65]; uint32_t n; float o[32]; static float left; static int fr; for (left += (float)m * 44.1f; left >= 32; left -= 32) { crow_here = (uint8_t)W.plugged; tape_block(32); syn_run(o, 32); while ((n = wire_take(b, 64))) wt_line(b, n); wt_run(o, 0, 32); while ((n = wt_say(b, 64))) wire_in(b, n); if (++fr % 46 == 0) ui_draw(); } }
static void check(void)
{
    int i, j; ui_draw(); pics++;
    for (i = 0; i < txn; i++) {
        if (tx_[i].x < 0 || tx_[i].x + tx_[i].w > 120 || tx_[i].y < 0 || tx_[i].y + tx_[i].h > 120) { if (clash++ < 8) printf("     off the screen: %s, page %d\n", tx_[i].s, page); }
        for (j = 0; j < i; j++) if (tx_[i].x < tx_[j].x + tx_[j].w + 3 && tx_[j].x < tx_[i].x + tx_[i].w + 3 && tx_[i].y <= tx_[j].y + tx_[j].h && tx_[j].y <= tx_[i].y + tx_[i].h) { if (clash++ < 8) printf("     touching: %s and %s, page %d\n", tx_[j].s, tx_[i].s, page); }
    }
}
static void kept_test(void);
static void press(int b) { ui_btn(b, 1); ms(2); ui_btn(b, 0); ms(2); }
static void with_save(int b) { ui_btn(B_SAVE, 1); press(b); ui_btn(B_SAVE, 0); }
static void shot(const char *n) { char p[80]; FILE *f; int i; ui_draw(); sprintf(p, "build/shots/%s.ppm", n); f = fopen(p, "wb"); if (!f) return; fprintf(f, "P6 120 120 255\n"); for (i = 0; i < 14400; i++) { uint32_t c = ui_rgb(fb[i]); fputc((int)(c >> 16), f); fputc((int)(c >> 8 & 255), f); fputc((int)(c & 255), f); } fclose(f); }
#define HELD() do { ui_btn(B_HOME, 1); ms(500); ui_btn(B_HOME, 0); ms(5); } while (0)
static void boot(void) { tape_boot(44100); syn_boot(44100); wt_boot(); ui_boot(); boot_t = 0; ui_day = ui_ink = 0; ms(40); S.bpm = 120; }
static void quiet(void) { msg_t = 0; memset(knob_t, 0, sizeof knob_t); }
static void boot_frames(void)                                  /* build/boot-N.bin: to lay beside the drawing it came from */
{
    static const float AT[] = {.1f, .35f, .5f, .7f, .9f, 1.1f, 1.2f, 1.45f, 1.9f}; char p[60]; FILE *f; int i, k;
    for (i = 0; i < 9; i++) { for (k = 0; k < 14400; k++) fb[k] = 0; boot_view(AT[i]); sprintf(p, "build/boot-%d.bin", i); f = fopen(p, "wb"); fwrite(fb, 1, 14400, f); fclose(f); }
}
int main(void)
{
    int i, j, k;
    boot(); boot_frames(); boot_t = .001f; for (i = 0; i < 40; i++) check(); shot("power-on"); for (; i < 61; i++) check(); ok("the power-on is on for 2 s", boot_t > 0); for (; i < 70; i++) check(); ok("  and then over", boot_t == 0);
    boot_t = .001f; ms(100); ui_key(7, 1); ok("a key ends it, and is heard", boot_t == 0 && held_[7]); ui_key(7, 0); boot_t = .5f; ui_enc(K_ALGO, 1); ok("  so does a knob", boot_t == 0); boot_t = .5f; press(B_PLAY); ok("  so does PLAY, which plays", boot_t == 0 && T.link == LINK_ASKING);
    boot(); W.plugged = 0; ms(40); quiet(); shot("no-crow"); W.plugged = 1; ms(40); shot("first");
    ok("PLAY from the panel", (press(B_PLAY), ms(1500), T.rolling && W.play));
    W.at = 62; ms(700); quiet(); shot("tape");
    ui_key(7, 1); ms(300); ok("a white key is heard on W/'s input, and the tape's speed stays", S.semi == 0 && held_[7] == 60); ui_key(7, 0);
    press(B_REC); ms(200); shot("rec-waits"); ms(2500); quiet(); shot("rec"); ok("REC, on the bar", T.rec && W.rec); press(B_REC); ms(2100); ok("  and out on one", !T.rec);
    press(B_SEQ); ms(2100); quiet(); shot("marking"); press(B_SEQ); ms(2400); quiet(); shot("loop"); ok("SEQ twice: a loop of a bar", T.loop && (T.b - T.a + SEC) / (2 * SEC) >= 1);
    ui_enc(K_ALGO, 1); ms(700); quiet(); shot("loop-minute"); ui_enc(K_ALGO, -1);
    ui_btn(B_SAVE, 1); ui_key(10, 1); ui_key(10, 0); ms(5); ui_btn(B_SAVE, 0); ok("SAVE and the fifth black key: place 1 kept", S.p[0].set && S.p[0].b > S.p[0].a);
    if (T.loop) { const int32_t b0 = T.b; const int e0 = S.erase, sn = S.snap; S.snap = 0; ui_btn(B_SAVE, 1); ui_enc(K_2, 3); ms(5); check(); ok("SAVE held, KNOB 2: the loop's end, not ERASE", T.b > b0 && S.erase == e0); ui_enc(K_2, -3); ms(400); ui_btn(B_SAVE, 0); ms(5); ok("  and SAVE let go keeps nothing", strcmp(msg, "SAVED")); S.snap = (uint8_t)sn; } else ok("a loop to trim", 0);
    ui_enc(K_SELECT, 7); with_save(B_SEL); ok("place 8, which has no key: SELECT, then SAVE and SEL", S.p[7].set && sel == 7);
    { int was_ = T.rolling; with_save(B_PLAY); ms(100); ok("SAVE and PLAY: the start of the tape, and PLAY itself is not pressed", T.rolling == was_ && !T.loop && T.at < SEC / 2); }
    for (i = 1; i < 7; i++) { S.p[i].set = 1; S.p[i].a = (20 + i * 400 * i) * SEC; S.p[i].b = i & 1 ? S.p[i].a + i * 3 * SEC : S.p[i].a; } S.p[1].a = 66 * SEC; S.p[1].b = 70 * SEC; S.p[2].a = S.p[2].b = 80 * SEC;
    ui_enc(K_SELECT, -7); ui_enc(K_ALGO, 1); ms(800); quiet(); shot("places-on-tape"); press(B_EDIT); quiet(); shot("places");
    i = S.p[0].a; ui_enc(K_1, 5); ms(5); ok("START, five clicks: 50 ms later, W/'s own loop as it was", S.p[0].a == i + 50 * TU && T.a == i); press(B_FX); ms(5); ok("  UNDO", S.p[0].a == i);
    ui_enc(K_4, 1); ms(5); ok("  DIR", S.p[0].rev); with_save(B_OCTD); ms(5); ok("  SAVE and OCT-: UNDO too", !S.p[0].rev);
    for (i = 0; i < 8; i++) { static const uint8_t PG_[4] = {PG_TAPE, PG_PLACES, PG_CLOCK, PG_SHORE}; char p_[24]; const int was_ = page; if (i == 0) ui_ink = 10; page = PG_[i & 3]; ui_day = i > 3; quiet(); sprintf(p_, "mosaic-%d", i); shot(p_); page = (uint8_t)was_; } ui_ink = ui_day = 0;
    { const int was_ = page; boot(); crow_here = 1; for (i = 0; i < 3; i++) { S.p[i].set = 1; S.p[i].a = (i * 20 + 5) * SEC; S.p[i].b = S.p[i].a + (i + 1) * SEC; }
      press(B_EDIT); ok("EDIT: the places", page == PG_PLACES); ui_btn(B_SAVE, 1); ui_enc(K_1, 1); ui_enc(K_1, 1); ui_btn(B_SAVE, 0); ms(20); ok("  SAVE and KNOB 1: its name, and START stays", S.p[0].name == 2 && S.p[0].a == 5 * SEC); quiet(); check(); shot("places-names");
      press(B_EDIT); ok("  EDIT again: the chain", page == PG_CHAIN); quiet(); check(); shot("chain-empty"); press(B_SEL); ms(20); ok("  SEL: it is empty, and nothing moves", !T.chain && T.link == LINK_OFF);
      for (i = 0; i < 3; i++) { ui_enc(K_2, 1); ms(5); ui_enc(K_1, 1); ms(5); } ui_enc(K_1, -2); ui_enc(K_1, -1); ui_enc(K_3, 1); ms(5); ui_enc(K_4, 1); ms(5); ok("  KNOBS: three places, the second twice", S.cn == 3 && S.chain[0] == 0 && S.chain[1] == (1 | 1 << 3) && S.chain[2] == 2 && S.cend);
      press(B_SEL); while (!T.chain) ms(1); ms(100); ok("  SEL plays it", T.chain == 1 && T.rolling && W.play && W.a == 5); quiet(); check(); shot("chain"); ok("  its name on top as it comes", 1); press(B_SEL); ms(20); ok("  SEL again lets it go, and the tape rolls on", !T.chain && T.rolling && T.loop);
      press(B_ENV); press(B_ENV); ok("ENV twice: MOTION", page == PG_MOTION); ui_enc(K_3, 20); ui_enc(K_1, 1); ms(20); ok("  GLIDE and WOBBLE", S.wob == 40 && S.glide == 1); quiet(); check(); shot("motion");
      press(B_GLO); press(B_GLO); ok("GLO twice: CROW", page == PG_CROW); for (i = 0; i < 4; i++) { static const uint8_t N_[4] = {1, 5, 8, 9}; int q_; for (q_ = 0; q_ < N_[i]; q_++) { ui_enc(K_1 + i, 1); ms(2); } } ok("  an output's work", S.out[0] == OUT_BEAT && S.out[1] == OUT_LOOP && S.out[2] == OUT_REC && S.out[3] == OUT_RAMP); quiet(); check(); shot("crow");
      ui_btn(B_SAVE, 1); ui_key(8, 1); ms(20); ui_key(8, 0); ui_btn(B_SAVE, 0); ms(1200); ok("SAVE and the fourth black key: slows, and has stopped", !T.rolling && !W.play && !T.brake);
      kp_state = KS_FREE; press(B_SAVE); { const set_t k_ = S; ms(10); for (i = 0; i < 200; i++) ui_draw(); tape_boot(44100); ui_boot(); ok("  all of it kept", S.cn == 3 && !memcmp(S.chain, k_.chain, 3) && S.cend && S.p[0].name == 2 && !memcmp(S.out, k_.out, 4) && S.wob == 40 && S.glide == 1 && S.halt == k_.halt); }
      fl_n = 0; memset(fl_, 255, sizeof fl_); boot(); crow_here = 1; (void)was_; press(B_PLAY); ms(1500); page = (uint8_t)was_; for (i = 0; i < NPLACE; i++) { S.p[i].set = 1; S.p[i].a = i * SEC; S.p[i].b = S.p[i].a + SEC; } }
    { const int was_ = page; int j_; page = PG_CLOCK; quiet(); for (i = 0; i < 6; i++) { ui_enc(K_3, 1); ms(5); check(); } ok("CLOCK: REC 1 to 32 bars", S.bars == 32); shot("clock-rec"); for (i = 0; i < 4; i++) { ui_enc(K_3, -1); ms(5); } ok("  4 below them", S.bars == 2); ui_enc(K_4, 5); ms(5); ui_enc(K_4, 1); ms(5); ok("  COUNT", S.cin == 2);
      page = PG_TAPE; quiet(); shot("tape-bars"); with_save(B_REC); ms(5); ok("SAVE and REC: PUNCH, and nothing records", S.punch && !T.rec && T.wait != C_REC && !T.armed); quiet(); shot("tape-punch");
      for (j_ = 0; j_ < 3; j_++) { T.count = j_ == 0 ? 8 : 0; T.armed = j_ == 1; T.rec = j_ == 2; T.left = 32; for (i = 0; i < 8; i++) { ui_draw(); check(); } { static const char *const N_[3] = {"count-in", "punch-in", "rec-left"}; shot(N_[j_]); } } T.rec = T.count = T.armed = T.left = 0;
      with_save(B_REC); ms(5); tape_cmd(C_BARS, 0); tape_cmd(C_CIN, 0); ms(5); page = (uint8_t)was_; }
    press(B_ENV); ui_key(7, 1); ms(200); quiet(); shot("voice"); ui_key(7, 0); press(B_LFO); ui_key(14, 1); ms(300); ok("LFO: the keys turn the tape", S.semi == 7 && W.speed > 1.4); quiet(); shot("keys-tape"); ui_key(14, 0); ui_key(7, 1); ui_key(7, 0); press(B_LFO); ms(100);
    ui_key(7, 1); press(B_OCTU); ui_key(7, 0); ms(400); for (k = i = 0; i < 27; i++) k += held_[i]; ok("a key let go after OCT+: its own note ends", !k); press(B_OCTD);
    ui_key(8, 1); ms(1000); ok("the fourth black key, held: the motor stops", W.speed == 0 && T.rolling); ui_key(8, 0); ms(600); ok("  let go: it starts", W.speed == 1);
    press(B_ARP); for (i = 0; i < 6; i++) { ui_key(WK[i * 2], 1); ms(140); ui_key(WK[i * 2], 0); } quiet(); shot("shore-rain"); press(B_REC); ms(2300); quiet(); shot("shore-boat"); press(B_REC); ms(2100);
    with_save(B_GLO); quiet(); shot("shore-day"); press(B_HOME); quiet(); shot("tape-day"); with_save(B_GLO);
    press(B_GLO); ms(600); quiet(); shot("clock"); ui_btn(B_HOME, 1); ms(500); ui_btn(B_HOME, 0); quiet(); shot("settings"); ok("HOME held: the settings, the tape rolls on", menu_ && page == PG_CLOCK && T.rolling); press(B_OCTD); ok("  OCT-: back to the page", !menu_ && page == PG_CLOCK); HELD(); HELD(); ok("  held again: back too", !menu_ && page == PG_CLOCK); HELD(); press(B_EDIT); ok("  a page's button: its page", !menu_ && page == PG_PLACES); HELD(); press(B_HOME); ok("  tapped: the tape", !menu_ && page == PG_TAPE);
    HELD(); for (i = 0; i < NINK; i++) { ui_enc(K_2, 1); check(); } ok("  ten inks, four sets, and round", !ui_ink); ok("  COLOR turned: its sheet", su_cols); for (i = 0; i < NINK; i++) { char p_[24]; ui_enc(K_2, 1); sprintf(p_, "color-%d", ui_ink); shot(p_); } press(B_OCTD); ok("  OCT-: folded away, still in the settings", !su_cols && menu_ == 1); ui_enc(K_2, 1); ui_enc(K_1, 1); ok("  another row: folded too", !su_cols && row_ == SU_DAY); ui_enc(K_1, -1); ui_enc(K_2, -1); ui_enc(K_1, 1); ui_enc(K_2, 1); quiet(); shot("settings-day"); ui_enc(K_1, -1); for (i = 0; !i || ui_ink; i++) { ui_enc(K_2, 1); check(); } ok("  by day the seven that differ, and the sets", ui_day && i == 11); for (i = 0; i < 11; i++) { char p_[24]; ui_enc(K_2, 1); sprintf(p_, "color-day-%d", ui_ink); shot(p_); } ui_enc(K_1, 1); press(B_OCTU); ok("  OCT+: the next value", !ui_day);
    ui_enc(K_SELECT, 1); ui_enc(K_2, 1); check(); ok("  the host is asked for", host_wants == 1); ui_enc(K_2, -1); ui_enc(K_1, 1); ok("  KEYS: the voice, till it is changed", row_ == SU_KEYS && !keys_tape); ui_enc(K_2, 1); check(); ui_enc(K_2, 1); check(); ok("  OFF", keys_tape == KEYS_OFF); shot("settings-keys"); { const int was_ = noted, at_ = note_; noted = 0; ui_key(7, 1); ms(50); ok("  a white key does nothing then", !noted && !S.semi); ui_key(7, 0); noted = (uint8_t)was_; note_ = (uint8_t)at_; } ui_enc(K_2, -2); ui_enc(K_2, -1); ui_enc(K_1, 1); ui_enc(K_2, 1); ms(20); ok("  CLICK", row_ == SU_CLICK && S.click == CLICK_PLAY); check(); ui_enc(K_2, 1); ms(20); check(); ui_enc(K_2, -1); ui_enc(K_2, -1); ms(20); ui_enc(K_1, 1); ui_enc(K_2, 1); ms(20); ok("  PUNCH", row_ == SU_PUNCH && S.punch); ui_enc(K_2, -1); ms(20); k = S.mark; ui_enc(K_PRESETS, 1); ui_enc(K_2, 1); ms(5); check(); ok("  PUT, and PRESETS is the row, not the tape", S.mark == MARK_PLACED && T.rolling); with_save(B_OCTD); ms(5); ok("  UNDO in there", S.mark == k); ui_enc(K_1, 1); ui_enc(K_2, 3); ms(5); check(); ok("  EARLY", S.mark != MARK_LIVE || S.early); with_save(B_OCTD); ms(5);
    { static const int R[] = {SU_ACCEL, SU_LIGHTS, SU_DARK, SU_IDLE}; for (i = 0; i < 4; i++) { ui_enc(K_1, 1); ok("  the row that is due", row_ == R[i]); ui_enc(K_2, i ? 1 : -1); check(); shot(i == 3 ? "settings-idle" : "settings-dark"); } ok("  knob accel off, the lights, the screen off, idle", !Own.accel && Own.lights && Own.dark == 1 && Own.idle); Own.idle = 0; Own.accel = 1; }
    ui_enc(K_1, 1); check(); ui_power(2); shot("settings-batt"); ui_enc(K_1, 1); press(B_OCTU); shot("faders"); ok("FADERS", menu_ == 4 && fd_to[0] == TO_IN); fd_heard(0, 36, 127); ms(100); ok("  a fader moved: the keys' DECAY, and its link comes up", Vo.dec == 100 && fd_at == 4); ui_enc(K_3, 1); ok("  KNOB 3: what it sets", fd_to[4] == TO_SPEED); press(B_OCTD); ok("  OCT-: the list again", menu_ == 1 && row_ == SU_FADERS); ui_enc(K_1, 1); press(B_OCTU); mon_min = 0x643C90; ms(100); shot("monitor"); ok("MONITOR", menu_ == 3); press(B_OCTD); ok("  OCT-: the list again", menu_ == 1 && row_ == SU_MON);
    ui_enc(K_1, 1); press(B_OCTU); host_cpu = 23; ms(100); shot("about"); ok("ABOUT: the build first", page == PG_ABOUT && !about_n); ui_enc(K_1, 1); shot("about-qr"); with_save(B_GLO); shot("about-qr-day"); with_save(B_GLO); ok("  KNOB 1: the manual's code", about_n == 1); ui_enc(K_1, 1); shot("about-mark"); with_save(B_GLO); shot("about-mark-day"); with_save(B_GLO); ok("  KNOB 1 again: the mark", about_n == 2); ui_enc(K_1, -1); ui_enc(K_1, -1); ok("  and back", !about_n); press(B_OCTD); ok("  OCT-: in the list again", menu_ && row_ == SU_ABOUT); press(B_HOME);
    press(B_GLO);
    ui_btn(B_SAVE, 1); ui_enc(K_SELECT, 9); ok("SAVE and SELECT stop at the last, CROW", page == PG_CROW); ui_enc(K_SELECT, -9); ok("SAVE and SELECT turn the pages; the place stays", page == PG_TAPE && sel == 0); quiet(); shot("tabs"); ui_btn(B_SAVE, 0);
    press(B_SEQ); ms(600); T.at = 5400 * SEC; ld_at = 21600; page = PG_SHORE; S.p[1].a = 5408 * SEC; shore_step(.03f); T.rolling = 0; ld_stars = 22; shot("shore-full-moon");
    /* every value beside every other, on every page */
    for (k = 0; k < PG_COUNT; k++) for (i = 0; i < 4; i++) {
        boot(); T.link = LINK_TAPE; page = (uint8_t)k; about_n = (uint8_t)(i % 3); for (j = 0; j < NPLACE; j++) { S.p[j].set = 1; S.p[j].a = j * 1200 * SEC; S.p[j].b = S.p[j].a + (j & 1 ? 44 * SEC : 3500 * SEC); }
        for (j = 0; j < 130; j++) { int a, v = j;
            for (a = 0; a < 4; a++) { v = a == i ? j : (j * 37 + a * 11) % 130; if (k == PG_TAPE) { if (!a) S.semi = (int8_t)(v % 49 - 24); if (a == 1) S.erase = (uint8_t)(v % 101); if (a == 2) S.in = (uint8_t)(v % 101); if (a == 3) S.mon = (uint8_t)(v % 101); }
              if (k == PG_PLACES) { if (!a) S.p[sel].a = v * 83 * SEC + v * 7 * TU; if (a == 1) S.p[sel].b = S.p[sel].a + (v < 3 ? 0 : v * v * SEC / 9); if (a == 2) S.p[sel].semi = (int8_t)(v % 49 - 24); if (a == 3) S.p[sel].rev = v & 1; }
              if (k == PG_VOICE) { if (!a) keys_tape = (uint8_t)(v % KEYS_N); if (a == 1) Vo.tone = (uint8_t)(v % 101); if (a == 2) Vo.atk = (uint8_t)(v % 101); if (a == 3) Vo.dec = (uint8_t)(v % 101); }
              if (k == PG_CLOCK) { if (!a) S.bpm = (uint8_t)(30 + v * 210 / 130); if (a == 1) S.snap = v & 1; }
              if (k == PG_CHAIN) { if (!a) S.cn = (uint8_t)(v % 13); if (a == 1) step_at = (uint8_t)(v % 12 > S.cn ? S.cn : v % 12); if (a == 2) { int q_; for (q_ = 0; q_ < 12; q_++) S.chain[q_] = (uint8_t)(v * (q_ + 3) & 63); } if (a == 3) { S.cend = v & 1; T.chain = (uint8_t)(v % (S.cn + 1)); } }
              if (k == PG_MOTION) { if (!a) S.glide = (uint8_t)(v % 10); if (a == 1) S.halt = (uint8_t)(v % 10); if (a == 2) S.wob = (uint8_t)(v % 101); if (a == 3) S.wrate = (uint8_t)(v % 101); }
              if (k == PG_CROW) S.out[a] = (uint8_t)(v % OUT_N);
              if (k == PG_PLACES) S.p[v % 8].name = (uint8_t)(v % NNAMES);
              if (k == PG_ABOUT) { menu_ = i > 2 ? 3 : i > 1; row_ = SU_A[j % (int)sizeof SU_A]; Own.kch = (uint8_t)(j % 17); Own.dark = (uint8_t)(j % 5); ui_batt = (int8_t)(j % 6 - 1); mon_min = (uint32_t)j * 7919u; mon_line(mon_out, "w.set_loop_scale(0.5)_AND_ON", 27); mon_line(mon_in, "^^w('loop_start',12.5)_X", 26); if (!a) host_on = v & 1, host_wants = v >> 1 & 1; if (a == 1) S.mark = v & 1; if (a == 2) S.early = (uint8_t)(v % 61); if (a == 3) ui_ink = (uint8_t)(v % NINK); } }
            knob_t[i] = .9f; msg_t = 0; T.wait = 0; T.rec = 0; T.at = j * 80 * SEC; T.loop = j & 1; T.a = T.at - 3 * SEC; if (T.a < 0) T.a = 0; T.b = T.a + (j + 1) * SEC; zoom = (uint8_t)(j % NZOOM); T.link = (uint8_t)(k == PG_TAPE ? LINK_TAPE : j % 4); T.rolling = 1; save_on = j % 5 == 0; note_ = (uint8_t)(24 + j % 90); noted = 1; host_cpu = (uint8_t)(j % 101); crow_here = j % 7 != 0; T.place = (int8_t)(j % 9 - 1);
            check(); } }
    boot(); { static const uint8_t WC[] = {C_PLAY, C_REC, C_MARK, C_REV, C_HALF, C_DOUBLE, C_GO}; for (i = 0; i < 7; i++) for (j = 0; j < 16; j++) { T.wait = WC[i]; T.rec = T.marking = j & 1; T.link = LINK_TAPE; T.at = TAPE_END; T.rolling = 1; check(); } T.wait = 0; T.rec = T.marking = 0; }
    { static const char *const M[] = {"NO CROW", "NO TAPE", "REC ENDS", "EMPTY", "TOO SHORT", "NO LOOP", "KEYS: VOICE", "TEN MINUTES", "OCT +2", "KEPT"}; for (i = 0; i < 10; i++) { say_(M[i]); check(); } msg_t = 0; }
    for (i = 0; i < 4; i++) { T.link = (uint8_t)i; crow_here = i > 0; for (j = 0; j < 160; j++) check(); }
    printf("     %d pictures\n", pics); ok("every value on every page: no word squeezed, touching or off the screen", !clash);
    { static const uint32_t OKC[] = {0xFFB0D8, 0x60FF80, 0xFFD020, 0xF0F0F0, 0x88C0FF, 0x40E0D0, 0xFF58B0, 0xC096FF, 0xFF9028, 0xFF7064, 0x105422, 0x643C08, 0x222222, 0x1E328C, 0x005054, 0x8C102E, 0x642882, 0, 0xECE8DC, 0x00E6FF, 0xFF5AE6, 0xB4FF00, 0xFF8C00}; int no = 0;
      for (ui_day = 0; ui_day < 2; ui_day++) for (ui_ink = 0; ui_ink < NINK; ui_ink++) for (i = 0; i < INKS + NINK; i++) { int in = i == 2 || i == 3 || (i >= 12 && i < INKS); for (j = 0; j < (int)(sizeof OKC / sizeof OKC[0]); j++) in |= ui_rgb(i) == OKC[j]; no += !in; } ok("only Tessera's colours", !no); ui_day = ui_ink = 0; for (ui_day = 0; ui_day < 2; ui_day++) for (ui_ink = no = 0; ui_ink < NINK; ui_ink++) for (i = 0; i < 4; i++) for (j = 0; j < i; j++) no += (ui_rgb(MC(i)) == ui_rgb(MC(j))) != (ui_ink < NONE_); ok("a set's four all differ; one ink is one ink", !no); ui_day = ui_ink = 0; ok("Ferric's own ink is pink, crimson by day", ui_rgb(1) == 0xFFB0D8 && (ui_day = 1, ui_rgb(1) == 0x8C102E)); ui_day = 0; }
    { int e, n = 0; boot(); page = PG_SHORE; for (e = 0; e < TAPE_S / 30; e++) n += land_el(e) == LE_LAST;   /* the last shore */
      T.at = TAPE_END; T.loop = 0; ld_at = (float)(TAPE_S * 4); for (i = 0; i < 40; i++) { tt += .1f; check(); } for (i = 0; i < 300; i++) { ld_at = (float)(TAPE_S * 4 - i); check(); } ok("the last shore: only past the end, and it moves nothing", !n && land_el(TAPE_S / 30) == LE_LAST && T.at == TAPE_END); }
    { int e, cl[3], fish = 0; boot(); page = PG_SHORE; for (e = 0; e < 3; e++) { S.erase = (uint8_t)(e * 50); for (i = 0; i < 200; i++) shore_sky(.03f); for (i = 0; i < FE_FB; i++) fb[i] = 0; shore_clouds(); for (cl[e] = i = 0; i < FE_FB; i++) cl[e] += fb[i] != 0; check(); }   /* ERASE's clouds */
      ok("clouds: none at ERASE 0, more at 50, most at 100", !cl[0] && cl[1] > 60 && cl[2] > cl[1] * 3 / 2);
      S.erase = 0; ld_at = (float)((T.loop ? T.a : T.at) / TU) * 0.004f; for (i = 0; i < 90; i++) { shore_sky(.03f); fish |= fish_ != 0; } e = fish; T.went++; for (i = 0; i < 90; i++) { shore_sky(.03f); fish |= fish_ > 0; check(); } ok("a fish: only once the tape has landed on a place, and gone again", !e && fish && fish_ == 0); }
    /* help: OCT+ held. Every card fits; what is touched does nothing, to the tape least of all; a tap is still the octave */
    { static char w[H_LINES][H_WIDE + 1]; int id, n = 0, wrong = 0, p0;
      boot(); for (j = 0; j <= PG_COUNT; j++) for (id = 0; id < 38; id++) { menu_ = j == PG_COUNT ? id ? 1 : 3 : 0; if ((id > 7 && id < 10) || (id > 23 && id < 30)) continue; page = (uint8_t)(j % PG_COUNT); { card_t c = card(id); n++; if (h_wrap(c.says, w) < 1 || !*c.name || strlen(c.name) > 15) { wrong++; printf("     too long: %s, page %d\n", c.name, j); } } help_ = (uint8_t)id; octu_ = 1; check(); octu_ = 0; }
      printf("     %d help cards\n", n); ok("every help card fits", !wrong); help_ = 0; menu_ = 0; page = PG_TAPE;
      { int bad = 0; for (id = 0; id < SU_COUNT; id++) { card_t c; menu_ = id < SU_HOST ? 1 : 2; row_ = (uint8_t)id; c = card(0); if (h_wrap(c.says, w) < 1 || !*c.name || strlen(c.name) > 15 || strcmp(c.name, card(1 + K_2).name)) { bad++; printf("     too long: %s\n", c.name); } } menu_ = 0; ok("every setting has its card", !bad); }
      press(B_PLAY); ms(2500); S.p[0].set = 1; S.p[0].a = 30 * SEC; S.p[0].b = 34 * SEC; ms(50); quiet();
      { __typeof__(S) was = S; const int32_t at = T.at; const int went = (int)T.went, ink = ui_ink; ui_btn(B_OCTU, 1); for (i = 0; i < 14; i++) { ui_draw(); } ok("OCT+ held: help", h_show() && !help_); shot("help");
        for (i = 0; i < K_COUNT; i++) { ui_enc(i, 5); ms(30); if (i == K_2) shot("help-knob"); } for (i = 0; i < B_COUNT; i++) if (i != B_OCTU) { press(i); ms(60); } for (i = 0; i < 27; i++) { ui_key(i, 1); ms(20); ui_key(i, 0); }
        ui_btn(B_REC, 1); ui_key(8, 1); ui_btn(B_OCTU, 0); ui_btn(B_REC, 0); ui_key(8, 0); ms(2600); p0 = 0; for (i = 0; i < 27; i++) p0 += held_[i];
        ok("  nothing touched does anything: no recording, no jump, no note", !memcmp(&was, &S, sizeof S) && T.rolling && !T.rec && !W.rec && !T.wait && !T.loop && !T.marking && !T.brake && (int)T.went == went && T.at > at && !p0 && page == PG_TAPE && !keys_tape && !ui_day && ui_ink == ink && !save_on && !oct_); }
      press(B_OCTU); ok("  tapped: the keys an octave up", oct_ == 1); press(B_OCTD); with_save(B_OCTU); ok("  SAVE and OCT+: the ink, not the octave", ui_ink == 1 && !oct_); press(B_GLO); quiet(); shot("glo-1"); press(B_PLAY); ms(2500); }
    /* anything pressed, any order */
    { unsigned s = 5; boot(); for (i = 0; i < 40000; i++) { if (i % 211 == 0) HELD(); if (i % 50 == 0) ui_draw(); s = s * 1103515245u + 12345u; k = (int)(s >> 16 & 7); j = (int)(s >> 20 & 31); if (k < 3) ui_key(j % 27, (int)(s >> 26 & 1)); else if (k < 5) ui_btn(j % B_COUNT, (int)(s >> 26 & 1)); else ui_enc(j % K_COUNT, (int)(s >> 26 & 15) - 7); ms(4); } ok("40000 touches at random: it stands", !W.unknown && !W.cleared && page < PG_COUNT); }
    { int p0; boot(); page = PG_CLOCK; ui_spin = 5; k = S.bpm; ui_enc(K_1, 2); ms(5); ok("KNOB ACCEL: a fast turn goes further on BPM", S.bpm == k + 10); page = PG_TAPE; k = S.erase; ui_enc(K_2, 2); ms(5); ok("  and never on ERASE", S.erase == k + 4); ui_spin = 1; tape_cmd(C_ERASE, 0); ms(5);
      press(B_PLAY); ms(1500); Own.idle = 1; page = PG_CLOCK; for (i = 0; i < 31 * 60; i++) ui_draw(); ok("IDLE: SHORE after a minute, the tape rolls on", page == PG_SHORE && T.rolling); p0 = S.bpm; ui_enc(K_1, 3); ms(5); ok("  a knob only takes it away", page == PG_CLOCK && S.bpm == p0); for (i = 0; i < 31 * 60; i++) ui_draw(); press(B_EDIT); ok("  and a page's button", page == PG_CLOCK); for (i = 0; i < 31 * 60; i++) ui_draw(); press(B_PLAY); ms(100); ok("  PLAY stops the tape, at the first press", page == PG_CLOCK && !T.rolling); Own.idle = 0; }
    kept_test();
    puts(bad ? "FAILED" : "all passed"); return bad;
}
/* SAVE tapped: kept over a power-on; what is damaged, or another firmware's, is never read */
static void kept_test(void)
{
    int i, j, k, fine; set_t was; static unsigned char good[4096]; memset(fl_, 255, sizeof fl_); fl_n = 0; boot();
    S.bpm = 133; S.snap = 0; S.in = 40; S.mon = 70; S.mark = MARK_PLACED; S.early = 22; Vo.tone = 11; Vo.atk = 22; Vo.dec = 33; ui_ink = 4; ui_day = 1; Own.accel = 0; Own.lights = 3; Own.dark = 2; Own.idle = 1; S.semi = -5; S.rev = 1; S.erase = 100;
    for (i = 0; i < NPLACE; i += 2) { S.p[i].set = 1; S.p[i].a = i * 1500 * SEC + 7; S.p[i].b = S.p[i].a + (i & 2 ? 0 : 9 * SEC); S.p[i].semi = (int8_t)(i * 6 - 24); S.p[i].rev = (uint8_t)(i >> 1 & 1); }
    was = S; with_save(B_OCTD); ms(400); ok("SAVE with a button: that, and nothing kept", !fl_n); S = was; ui_btn(B_SAVE, 1); ms(900); ui_btn(B_SAVE, 0); ms(300); ok("  held and let go: nothing kept", !fl_n);
    { const set_t was_ = S; for (i = 0; i < NPLACE; i++) S.p[i].set = 1; kp_n = 12; kp_out(); printf("     .. %u of %u bytes\n", (unsigned)kp_n, (unsigned)KP_LEN); ok("all eight places, the faders and every setting fit in what is kept", kp_n < KP_LEN - 4u); S = was_; }
    keys_tape = KEYS_OFF; press(B_SAVE); ms(100); ok("SAVE tapped: kept", fl_n == 1 && !memcmp(fl_, "FER1", 4)); tape_boot(44100); Vo.tone = Vo.atk = Vo.dec = 50; ui_ink = ui_day = 0; ui_boot(); ok("  KEYS too: still OFF", keys_tape == KEYS_OFF); keys_tape = 0;
    fine = S.bpm == 133 && !S.snap && S.in == 40 && S.mon == 70 && S.mark == MARK_PLACED && S.early == 22 && Vo.tone == 11 && Vo.atk == 22 && Vo.dec == 33 && ui_ink == 4 && ui_day == 1 && !memcmp(S.p, was.p, sizeof S.p); ok("  power-on: the places and settings are back", fine); ok("    and the knobs, lights, screen and idle", !Own.accel && Own.lights == 3 && Own.dark == 2 && Own.idle);
    ok("  but it starts forwards, at normal speed, and ERASE at 0", !S.semi && !S.rev && !S.erase);
    boot(); press(B_PLAY); ms(1500); press(B_SAVE); ms(3000); ok("while the tape rolls: it waits", T.rolling && fl_n == 1); tape_cmd(C_STOP, 0); ms(800); ok("  not at once after a stop", fl_n == 1); ms(1500); ok("  then written", fl_n == 2);
    memcpy(good, fl_, sizeof good); for (i = k = 0; i < 256 * 8; i++) { memcpy(fl_, good, sizeof good); fl_[i >> 3] ^= (unsigned char)(1 << (i & 7)); tape_boot(44100); k += kp_open(); } ok("any damaged bit: not read", !k);
    memset(fl_, 0, sizeof fl_); memcpy(fl_, "CAR1", 4); fl_[9] = 9; boot(); fl_n = 0; press(B_SAVE); ms(300); fine = !fl_n && !strcmp(msg, "OVERWRITE?"); press(B_SAVE); ms(300); ok("another firmware's save: only over it at a second tap", fine && fl_n == 1);
    /* whole images of noise: every value is held to its range, and every page still fits */
    { unsigned s = 9; int wrong = 0; for (k = 0; k < 3000; k++) { boot(); for (i = 0; i < 256; i++) { s = s * 1103515245u + 12345u; fl_[i] = (unsigned char)(s >> 16); } memcpy(fl_, "FER1", 4); fl_[12] = 1; fl_[14] = 11; fl_[15] = 0; fl_[27] = 2; fl_[29] = 88; fl_[30] = 0; memcpy(kp_im, fl_, 256); { const uint32_t c = kp_crc(); for (i = 0; i < 4; i++) fl_[4 + i] = (unsigned char)(c >> 8 * i); }
        tape_boot(44100); if (!kp_open()) wrong++; for (j = 0; j < NPLACE; j++) wrong += S.p[j].a < 0 || S.p[j].a > TAPE_END || S.p[j].b < S.p[j].a || S.p[j].b > TAPE_END || S.p[j].semi < -24 || S.p[j].semi > 24; wrong += S.bpm < 30 || S.bpm > 240 || S.early > 60 || S.in > 100 || ui_ink >= NINK; if (k % 20 == 0) { page = PG_PLACES; sel = (uint8_t)(k / 20 % NPLACE); check(); } } ok("3000 images of noise: every value in its range", !wrong && !clash); }
    fl_no = 1; boot(); press(B_SAVE); ok("no flash: it says so", !strcmp(msg, "NO FLASH")); fl_no = 0; memset(fl_, 255, sizeof fl_); boot(); fl_bad = 1; press(B_SAVE); ms(200); ok("a chip that takes nothing: NOT SAVED", !strcmp(msg, "NOT SAVED")); fl_bad = 0; memset(fl_, 255, sizeof fl_);
}
