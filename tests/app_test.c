/* SPDX-License-Identifier: GPL-3.0-only
 * The whole FM-1 firmware on the PC (tests/app_host.py): booted, played from the matrix, its crow port wired to the stand-in
 * tape, its audio and screen read back: test.sh */
#include <stdio.h>
#include <sys/mman.h>
#define _STDINT_H 1
#define _GCC_STDINT_H 1
#define _GCC_WRAP_STDINT_H 1                              /* (the platform has its own) */
#include "../web/wtape.h"
enum { CTL_ = sizeof fea_o / sizeof *fea_o, MQ_ = sizeof midi_out_q / sizeof *midi_out_q };
static unsigned char chip[1 << 20]; static unsigned writes; unsigned sim_room = 100000;
static unsigned outside;
int sim_erase(unsigned o) { writes++; if (o != 0xF9000u) { outside++; return 0; } memset(chip + o, 255, 4096); return 0; }
int sim_prog(unsigned o, const unsigned char *s, unsigned n) { unsigned i; writes++; if (o < 0xF9000u || o + n > 0xFA000u) { outside++; return 0; } for (i = 0; i < n; i++) chip[o + i] &= s[i]; return 0; }
int sim_read(unsigned o, unsigned char *d, unsigned n) { unsigned i; for (i = 0; i < n; i++) d[i] = chip[(o + i) & 0xFFFFF]; return 0; }
static unsigned short scr[240 * 240]; static unsigned blits;
void sim_blit(unsigned x, unsigned y, unsigned w, unsigned h, const unsigned short *px)
{ unsigned i, j; blits++; for (j = 0; j < h; j++) for (i = 0; i < w; i++) scr[(y + j) * 240 + x + i] = px[j * w + i]; }
static char lg[40000]; static int bad; static unsigned strlen_(const char *s) { unsigned n = 0; while (s[n]) n++; return n; }
static int has(const char *w) { unsigned i, j; for (i = 0; lg[i]; i++) { for (j = 0; w[j] && lg[i + j] == w[j]; j++) {} if (!w[j]) return 1; } return 0; }
static void ok(const char *n, int v) { printf("%s %s\n", v ? "ok  " : "FAIL", n); if (!v) bad = 1; }
static float peak;
static void audio(unsigned ms_)                          /* the interrupt's blocks for so long; the cable; crow and W/, FM-1's output in its input */
{
    int32_t o[2 * CTL_]; float in[CTL_]; uint8_t b[64]; unsigned n = ms_ * 441u / (10u * CTL_), i, k, m;
    for (k = 0; k < n; k++) {
        app_audio_block(o, CTL_, 0);
        for (i = 0; i < CTL_; i++) { float a = (float)o[2 * i] / 32768.f; in[i] = a; if (a < 0) a = -a; if (a > peak) peak = a; if (o[2 * i] != o[2 * i + 1]) bad = 1; }
        if (uh_crow) while (crow_wants() && (m = crow_take(b, 64))) { wt_line(b, m); if (strlen_(lg) + m < sizeof lg - 1) { unsigned z = strlen_(lg); memcpy(lg + z, b, m); lg[z + m] = 0; } }
        W.plugged = uh_crow != 0; wt_run(in, 0, CTL_);
        while ((m = wt_say(b, 64))) crow_in(b, m);
    }
    fm1_ms += ms_;
}
static void run(unsigned ms_) { unsigned k; for (k = 0; k < ms_; k += 40) { audio(40); app_frame(fm1_ms); } }
static void hold(unsigned id) { fm1_in.pressed |= 1u << id; fm1_in.buttons |= 1u << id; app_frame(fm1_ms += 40); }
static void let(unsigned id) { fm1_in.buttons &= ~(1u << id); app_frame(fm1_ms += 40); }
static void btn(unsigned id) { hold(id); let(id); }
static void key(unsigned k, int d) { if (d) fm1_in.notes_pressed |= 1u << k, fm1_in.notes |= 1u << k; else fm1_in.notes &= ~(1u << k); app_frame(fm1_ms += 40); }
static void enc(unsigned id, int d) { fm1_in.enc_steps[id] = (int16_t)d; app_frame(fm1_ms += 40); }
enum { FX_, SEL_, ENV_, LFO_, EDIT_, GLO_, HOME_, SAVE_, ARP_, SEQ_, PLAY_, REC_, OD_, OU_ };
static const unsigned ID[14] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};   /* the matrix's own numbers */
#define BK_OK(w, t) ok(w, t)
#define BK_SECTOR (chip + 0xF9000)
#define BK_TURN() app_service(fm1_ms)
#define BK_PLAY() (fe_T.rolling = 1)
#define BK_STOP() (fe_T.rolling = 0)
#define BK_SAME() (fe_S.p[0].a == 4321)
#define BK_CHANGE() (fe_S.p[0].a = 5)
#define BK_AGAIN() app_boot_state()
#include "backup_check.h"
#define HC_T fe_set_t
#define HC_GET(p) memcpy(p, &fe_S, sizeof(fe_set_t))
#define HC_EDIT(r) do { fe_change(0); fe_S.bpm = (uint8_t)(30 + (r) % 200); fe_S.erase = (uint8_t)((r) / 7 % 100); } while (0)
#define HC_CLEAR() (fe_un_n = fe_un_at = 0, fe_T.undos = fe_T.redos = 0)
#define HC_UNDO() do { hold(ID[SAVE_]); btn(ID[OD_]); let(ID[SAVE_]); audio(3); } while (0)
#define HC_REDO() do { hold(ID[SAVE_]); btn(ID[FX_]); let(ID[SAVE_]); audio(3); } while (0)
#define HC_DEPTH 8
#include "hist_check.h"
int main(void)
{
    unsigned i, lit = 0, other = 0;
    /* the chip's registers: plain memory at their addresses, the SPI always done */
    if (mmap((void *)0x10000, 0x200000, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) { puts("no low memory"); return 1; }
    memset((void *)0x10000, 0xFF, 0x200000);
    memset(chip, 255, sizeof chip); app_boot_settings(); app_boot_storage(); app_boot_state(); wt_boot(); app_master(1024);
    ok("the identity is Ferric's", !strcmp(MELODEE_ID, "FM-1_337"));
    for (i = 0; i < 12; i++) app_frame(fm1_ms += 34);
    for (i = 0; i < 240 * 240; i++) { unsigned c = swap16(scr[i]); if (c == fe_ui_pal(1) || c == fe_ui_pal(2)) lit++; else if (c && c != fe_ui_pal(3)) other++; }
    ok("the power-on is drawn, in the ink and its dims only", blits >= 2 && lit > 3000 && !other);
    key(7, 1); ok("a key ends it", fe_boot_t == 0); audio(300); key(7, 0); ok("  and is heard, with no crow", peak > .05f && peak < 1.f); audio(3000); peak = 0; audio(300); ok("  let go: silence", peak < .001f);
    btn(ID[PLAY_]); audio(50); ok("PLAY with no crow: it says so", fe_T.fe_say == fe_SAY_NO_CROW && !lg[0]);
    hold(ID[HOME_]); run(600); let(ID[HOME_]); ok("HOME held: the settings", fe_menu_ == 1); enc(2, 1); enc(2, 1); enc(3, 1); app_usb_host(); ok("  USB HOST asks the platform for the port", uh.want == 1);
    uh_crow = 1; run(2000); ok("a crow is there: still nothing is sent to it", !lg[0]);
    btn(ID[HOME_]); btn(ID[PLAY_]); run(1500); ok("PLAY: the tape is found and rolls", W.play && fe_T.rolling && !W.rec && W.resets == 1);
    ok("  PLAY lit", fe_led_btn[PLAY_] == 2);
    btn(ID[REC_]); run(3200); ok("REC: on the bar", W.rec && fe_T.rec); key(7, 1); run(600); key(7, 0); run(300); btn(ID[REC_]); run(3000); ok("  and out", !W.rec);
    btn(ID[SEQ_]); run(3000); btn(ID[SEQ_]); run(3000); ok("SEQ twice: a loop of whole bars", W.loop && fe_T.loop);
    hold(ID[SAVE_]); key(10, 1); key(10, 0); let(ID[SAVE_]); audio(20); ok("SAVE held, the fifth black key: place 1", fe_S.p[0].set); enc(2, 5); run(200); ok("KNOB 1: SPD", fe_S.semi == 5 && W.speed > 1.3);
    fm1_in.notes_pressed |= 1u << 8; run(80); ok("a tap on STOP shorter than a frame: down and up again", !fe_T.brake);
    hold(ID[SAVE_]); btn(ID[OD_]); let(ID[SAVE_]); audio(20); ok("SAVE held, OCT-: undone", fe_S.semi == 0);
    midi_in_q[mi_w % (sizeof midi_in_q / sizeof *midi_in_q)] = 0xFC00u | 0xFu; midi_in_time[mi_w % (sizeof midi_in_q / sizeof *midi_in_q)] = 0; mi_w++; audio(60); ok("MIDI Stop stops the tape", !W.play && !fe_T.rolling);
    btn(ID[REC_]); run(300); ok("REC from a stop", W.rec); app_quiet(); audio(60); ok("an update begins: W/ stops recording at once", !W.rec && !W.play);
    btn(ID[REC_]); run(300); ok("recording again", W.rec); uh_crow = 0; run(400); ok("the cable out: Ferric knows", !fe_T.rec && !fe_T.rolling); run(2200); ok("  and crow ended it by itself", !W.rec);
    ok("no line crow wouldn't know, none too many", !W.unknown && !W.cleared && W.ii_most <= 14 && has("fw=metro.init"));
    { unsigned k, c0; static const uint8_t D[11] = {1, 2, 1, 0, 0, 0, 0, 48, 0, 0xB5, 10}; uh_crow = 1; run(2500); btn(ID[PLAY_]); run(1500); btn(ID[REC_]); run(3200); ok("recording, for the dark", fe_T.rec); fe_own_in(D, 11); for (k = 0; k < 400; k++) { audio(40); app_frame(fm1_ms += 1000); } ok("SCREEN OFF: never while it records", dev_st == DEV_ON && fe_T.rec); btn(ID[REC_]); run(3200); ok("  one press ends it", !fe_T.rec);
      for (k = 0; k < 310; k++) app_frame(fm1_ms += 1000); c0 = blits; run(1000); ok("  after it, dark in five minutes, and the tape rolls on", dev_st == DEV_OFF && blits == c0 && fe_T.rolling); hold(ID[REC_]); run(600); let(ID[REC_]); run(200); ok("  a touch only wakes it: no REC", dev_st == DEV_ON && !fe_T.rec && !fe_T.wait);
      usb.config = 0; dev_batt = 600; run(1200); k = fe_ui_batt == 3; dev_batt = 500; run(1200); ok("BATTERY: three bars, then low", k && fe_ui_batt == 0); fe_own_boot(); btn(ID[PLAY_]); run(2400); }
    /* the USB port as a host: a MIDI device on a hub, through the platform's own tables */
    { char w[2400]; int k, crow = uh_crow; const unsigned pg = fe_page; uh_crow = 0; fe_host_wants = 1; app_usb_host(); uh.on = 1; app_usb_host(); run(80); ok("USB HOST, nothing there", !strcmp(fe_host_words(), "NOTHING PLUGGED IN"));
      uh_dg.root = UH_R_HUB; uh_dg.root_cls = 9; uh_dg.ports[0] = 4; uh_dg.nbr[0] = 4; uh_dg.res[0][0] = UH_R_MIDI; uh_dg.res[0][1] = UH_R_EMPTY; uh_dg.res[0][2] = UH_R_NOMIDI; uh_dg.cls[0][2] = 8; uh_dg.st[0][0] = 0x103; uh_d[0].addr = 2; uh_d[0].id = 0x23670104u; strcpy(uh_d[0].name, "EP-40 RIDDIM");
      app_usb_host(); run(80); ok("  a device: its name", !strcmp(fe_host_words(), "EP-40 RIDDIM READY") && !strcmp(fe_msg, "EP-40 READY")); { FILE *f = fopen("build/usb-0.raw", "wb"); fwrite(fe_fb, 1, 14400, f); fclose(f); }
      fe_page = fe_PG_ABOUT; fe_about_n = 0; run(80); { FILE *f = fopen("build/usb-1.raw", "wb"); fwrite(fe_fb, 1, 14400, f); fclose(f); } enc(2, 1); ok("  ABOUT: KNOB 1 to the scan", fe_about_n == 3); run(80); { FILE *f = fopen("build/usb-2.raw", "wb"); fwrite(fe_fb, 1, 14400, f); fclose(f); }
      for (w[0] = 0, k = 0; fe_host_line(k, w + strlen(w)); k++) strcat(w, "|"); ok("  the scan, port by port", strstr(w, "1 EP-40 RIDDIM||ROOT FS HUB 09|") && strstr(w, "|P1 0103 MIDI ") && strstr(w, "ID 2367:0104"));
      enc(3, 1); enc(3, 1); enc(3, 1); run(80); ok("  KNOB 2 scrolls", fe_hw_.top == 1); enc(2, 1); ok("  then the code, then the mark, and back", fe_about_n == 1); enc(2, 1); ok("  the mark", fe_about_n == 2); enc(2, -1); enc(2, -1); ok("  the scan again", fe_about_n == 3);
      fe_menu_ = 3; run(80); { FILE *f = fopen("build/usb-3.raw", "wb"); fwrite(fe_fb, 1, 14400, f); fclose(f); } fe_menu_ = 2; fe_row_ = fe_SU_HOST; run(80); { FILE *f = fopen("build/usb-4.raw", "wb"); fwrite(fe_fb, 1, 14400, f); fclose(f); } fe_menu_ = 0; uh_crow = 1; app_usb_host(); ok("  a crow beside it", !strcmp(fe_host_words(), "CROW, EP-40 RIDDIM"));
      uh_d[0].addr = 0; uh_crow = 0; uh_dg.res[0][0] = 0; app_usb_host(); run(80); ok("  gone, and what is left has no MIDI", !strcmp(fe_host_words(), "NOT A MIDI DEVICE"));
      memset(&uh_dg, 0, sizeof uh_dg); fe_host_wants = 0; uh.on = 0; app_usb_host(); run(80); ok("  off: ABOUT without it", fe_about_n == 0); fe_page = pg; uh_crow = crow; run(80); }
    /* a hub with a crow, a USB to MIDI cable, a Rytm and a Digitone (Theo's), and then a 16n */
    { static const char *const N[4] = {"CROW", "DOREMIDI", "ANALOG RYTM", "DIGITONE"}; static const uint32_t USBID[4] = {0x04835740u, 0x19990001u, 0x19350006u, 0x1935000Eu}; unsigned k; const unsigned pg = fe_page;
      fe_host_wants = 1; uh.on = 1; for (k = 0; k < 4; k++) { uh_d[k].addr = (uint8_t)(k + 1); uh_d[k].id = uh_mid[k] = USBID[k]; uh_d[k].lp = (uint8_t)k; uh_d[k].cdc = !k; strcpy(uh_d[k].name, N[k]); } uh_crow = 1; app_usb_host(); run(80);
      ok("four on a hub: three to hear from, and crow", !fe_pt_.name[0][0] && !strcmp(fe_pt_.name[1], "DOREMIDI") && !strcmp(fe_pt_.name[2], "RYTM") && !strcmp(fe_pt_.name[3], "DIGITONE") && !strcmp(fe_host_words(), "CROW, 3 DEVICES"));
      uh_d[3].addr = 4; uh_d[3].lp = 0; uh_mid[0] = USBID[3]; uh_d[0].lp = 3; uh_mid[3] = USBID[0]; for (k = 0; k < 6; k++) app_usb_host(); ok("  back in another place: its own port again", !strcmp(fe_pt_.name[3], "DIGITONE") && !fe_pt_.name[0][0]);
      /* the faders */
      #define CC_(from, c, v) midi_enqueue(0x0Bu | (unsigned)(from) << 4 | 0xB000u | (unsigned)(c) << 16 | (unsigned)(v) << 24, (from) == 9 ? 2u : 1u), audio(10), app_frame(fm1_ms += 40)
      CC_(2, 35, 127); ok("a 16n's CC 35 on the hub: the keys' ATTACK", fe_Vo.atk == 100); CC_(9, 34, 0); ok("  by TRS too", !fe_Vo.tone); CC_(3, 99, 1); CC_(3, 38, 90); ok("  an NRPN's CC 38 is no fader", !fe_fd_v[6]); CC_(2, 38, 90); ok("  ERASE is on none of them", !fe_S.erase);
      CC_(2, 32, 0); run(200); ok("  IN LEVEL", !fe_S.in); fe_menu_ = fe_rest_ = 0; fe_page = fe_PG_VOICE; enc(3, 1); hold(ID[SAVE_]); CC_(2, 70, 10); CC_(2, 70, 11); ok("SAVE held, a knob turned, a fader moved: learnt", !strcmp(fe_msg, "LEARNT CC70")); let(ID[SAVE_]); ok("  and SAVE let go keeps nothing", !fe_kp_due); CC_(2, 70, 127); ok("  it moves that", fe_Vo.tone == 100);
      for (k = 0; k < 4; k++) uh_d[k].addr = 0; uh_crow = 0; fe_host_wants = 0; uh.on = 0; app_usb_host(); run(80); fe_page = pg; run(2000); }
    #define STEP_ ((int)(fe_pc / 6u))
    {   /* one clock at a time, and in step after a Stop inside a 16th (the audit of 2026-12-31) */
        #define RT_(st, from) midi_enqueue(0xFu | (unsigned)(st) << 8, from)
        #define PULSES_(n, both) do { int z_; for (z_ = 0; z_ < (n); z_++) { RT_(0xF8, 2u); audio(10); if (both) RT_(0xF8, 1u); audio(10); if (STEP_ != was_) { was_ = STEP_; got_++; } } } while (0)
        int was_, got_ = 0, cut; audio(1000); RT_(0xFA, 2u); was_ = STEP_; PULSES_(48, 0); got_ = 0; PULSES_(96, 0); ok("a clock by TRS: 16 steps in 96 pulses", got_ == 16);
        got_ = 0; PULSES_(96, 1); ok("  one by USB as well: still 16", got_ == 16); RT_(0xFA, 1u); RT_(0xFC, 1u); audio(5); got_ = 0; PULSES_(96, 0); ok("  its Start and Stop change nothing meanwhile", got_ == 16);
        for (cut = 1; cut < 6; cut++) { int k, at = -1; RT_(0xFA, 2u); audio(5); PULSES_(48 + cut, 0); RT_(0xFC, 2u); audio(10); was_ = STEP_; RT_(0xFB, 2u); for (k = 0; k < 12 && at < 0; k++) { got_ = 0; PULSES_(1, 0); if (got_) at = k; } if (at != 6 - cut) { printf("     cut at %d: the next step on pulse %d\n", cut, at); break; } } ok("  Continue after a Stop inside a 16th: in step", cut == 6);
        midi_enqueue(0x3u | 0xF2u << 8 | 37u << 16, 2u); audio(5); RT_(0xFB, 2u); audio(5); PULSES_(1, 0); ok("  Song Position: the bar's own sixteenth", STEP_ == 37 % 16);
        RT_(0xFC, 2u); audio(2000);
    }
    hist_check();
    app_uboot_screen("UPDATE", 0); ok("nothing written to flash without SAVE", writes == 0);
    i = fe_S.p[0].a; btn(ID[SAVE_]); run(2500); ok("SAVE tapped: written, in its own sector alone", writes > 1 && !outside && !memcmp(chip + 0xF9000, "FER1", 4) && chip[0xF9FFF] == 255);
    app_boot_state(); ok("  power-on: the place is back, ERASE at 0", fe_S.p[0].set && fe_S.p[0].a == (int)i && !fe_S.erase); ok("the driver refuses the sectors beside it", st_erase(0xF8000u) && st_erase(0xFA000u) && !outside);
    fe_S.p[0].a = 4321; fe_S.p[0].set = 1; btn(ID[SAVE_]); run(2500); { int out_ = outside; bk_checks(); ok("  all of it in its own sector", outside == out_); }
    printf("     .. %u ii calls waiting at most\n", (unsigned)W.ii_most); printf(bad ? "FAILED\n" : "all passed\n"); return bad;
}
