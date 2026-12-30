/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef FERRIC_UI_H
#define FERRIC_UI_H
#include <stdint.h>
#ifndef FE_BUILD
#define FE_BUILD "V0.1-DEV"
#endif
enum { B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC, B_OCTD, B_OCTU, B_COUNT };
enum { K_SELECT, K_ALGO, K_PRESETS, K_1, K_2, K_3, K_4, K_COUNT };
enum { PG_TAPE, PG_PLACES, PG_VOICE, PG_SHORE, PG_CLOCK, PG_CHAIN, PG_MOTION, PG_CROW, PG_ABOUT, PG_COUNT };
#ifdef FE_WIDE                                                 /* the browser's alone: the site's pictures (src/site.c) */
#define FE_FB (240 * 120)
enum { UV_PANEL, UV_WIDE, UV_INSTALL, UV_HUB };
extern uint8_t ui_view, ui_fail, ui_calm;                      /* calm: nothing moves by itself */
extern float ui_prog;                                          /* the install: 0 .. 1 */
#else
#define FE_FB (120 * 120)
#endif
extern uint8_t fb[FE_FB], led_key[27], led_btn[B_COUNT], host_on, host_wants, host_cpu, ui_day, ui_ink;
void ui_boot(void);
void ui_key(int k, int down);                                  /* 0..26, F3 up */
void ui_btn(int b, int down);
void ui_enc(int e, int d);
void ui_power(int bars);                                       /* 0-3, 4 on USB, -1 not known */
void ui_draw(void);                                            /* a picture, 30 a second */
uint32_t ui_rgb(int i);                                        /* 0xRRGGBB of an fb byte */
uint16_t ui_pal(int i);
#endif
