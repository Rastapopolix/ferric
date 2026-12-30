/* SPDX-License-Identifier: GPL-3.0-only
 * A stand-in for a crow with a W/ in its Tape engine, for the browser and the tests: it takes the lines the FM-1 sends and
 * answers as they would. Written from crow's list of commands and W/'s manual, not from W/ itself: what it can't know is an
 * option below. Not part of the FM-1 firmware; Andamento (andamento-fw, platform/family/ferric.c) plays it as its tape. The tape is WT_SECS long. */
#ifndef WTAPE_H
#define WTAPE_H
#include <stdint.h>
#ifndef WT_SECS
#define WT_SECS 180
#endif
typedef struct {
    double at, speed, a, b, scale;                             /* seconds; scale: the loop's, of its first length */
    int play, rec, loop, tape;                                 /* tape: W/ is on TAPE (0: it answers nothing) */
    float erase, in, mon;
    double fw; int cleared, resets, unknown, ii, ii_most;      /* fw: the watchdog's seconds left; ii: calls waiting, and the most there were */
    double late, jitter;                                       /* the options: seconds a call takes to arrive, and how much that wavers */
    int scale_abs;                                             /* loop_scale counts from the loop's first length (1) or the last (0): not known */
    double clock;                                              /* how fast its clock runs beside the FM-1's: 1, near enough */
    int plugged;
    int addr, sel, lose;                                       /* W/'s ii address, 1 or 2, and the one crow speaks to; lose: lines crow misses first */
    double stuck;                                              /* seconds the ii line still hangs: calls wait at crow, W/ plays on */
    int w, event;                                              /* crow knows w, and prints W/'s answers our way: without them it says nothing we'd know */
    int o_set[4], o_pulse[4], o_ramp[4]; double o_v[4], o_from[4], o_s[4];   /* crow's own outputs: made ready, pulses, ramps; where each is going, from where, in how many seconds */
} wtape_t;
extern wtape_t W;
void wt_boot(void);
void wt_line(const uint8_t *b, uint32_t n);                    /* from the FM-1 */
void wt_run(const float *in, float *out, uint32_t n);          /* n samples at WT_SR (44100); in and out may be 0 */
uint32_t wt_say(uint8_t *b, uint32_t max);                     /* to the FM-1 */
#endif
