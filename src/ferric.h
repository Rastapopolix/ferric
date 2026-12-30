/* SPDX-License-Identifier: GPL-3.0-only
 * Ferric: the FM-1 as the remote, the map and the memory of a W/ in its Tape engine, over a monome crow's ii bus.
 * W/ holds the sound, one three-hour tape; this knows where things are on it and keeps loops to the bar.
 * Portable C11: no libm, no malloc, no double, no 64-bit division. The host calls the functions below. */
#ifndef FERRIC_H
#define FERRIC_H
#include <stdint.h>
/* a place on the tape: int32, 1/128 ms. Three hours are 1.38e9 of them: it fits, and a float would not hold them */
#define TU 128
#define SEC (1000 * TU)
#define TAPE_S 10800
#define TAPE_END (TAPE_S * SEC)
#define NPLACE 8
#define NUNDO 8
enum { MARK_LIVE, MARK_PLACED };                               /* how a loop's ends are set: as the head passes, or put there after.
                                                                * Which is better on a real W/ is not known: both work */
enum { LINK_OFF, LINK_ASKING, LINK_TAPE, LINK_NONE };          /* W/: not used yet; asked; it answers; NO TAPE */
#define NCHAIN 12
#define NNAMES 22                                              /* the words a place can be called (ui.c PNAME) */
typedef struct { int32_t a, b; int8_t semi; uint8_t set, rev, name; } place_t;   /* b > a: a loop */
typedef struct {                                               /* what is yours: UNDO's, and one day a save's */
    uint8_t bpm, snap;
    int8_t semi;                                               /* SPEED: semitones from normal, -24 .. 24 */
    uint8_t rev, erase, in, mon;                               /* 0 .. 100. ERASE 0 keeps what is there, 100 replaces it */
    uint8_t mark, early;                                       /* MARK_*; early: ms a live mark is sent ahead of the beat */
    uint8_t bars, cin, click, punch;                           /* a recording's length, 0 by hand; the count-in's bars, 0..2; CLICK_*; 1: only from the loop's start to its end */
    uint8_t chain[NCHAIN], cn, cend;                           /* the places in a row: the place, and its times - 1 in the bits above; how many steps; 1: it stops at the end */
    uint8_t out[4];                                            /* crow's outputs, an OUT_ each */
    uint8_t glide, halt, wob, wrate;                           /* how a change of speed slides, 0..9; how slowly the motor stops, 0..9; the wobble's depth and rate, 0..100 */
    place_t p[NPLACE];
} set_t;
enum { OUT_OFF, OUT_BEAT, OUT_8TH, OUT_16TH, OUT_BAR, OUT_LOOP, OUT_GO, OUT_PLAY, OUT_REC, OUT_RAMP, OUT_N };   /* FIXED (saved): pulses; from PLAY gates; 0 to 5 V over the loop */
enum { CLICK_OFF, CLICK_PLAY, CLICK_ALL };                     /* never; while it rolls but not while it records (W/ may hear it); always */
typedef struct {                                               /* the engine's, for the screen to read */
    uint8_t link, rolling, rec, loop, marking, brake;          /* marking: a loop's start is set, its end not yet */
    uint8_t wait;                                              /* a move waits for the bar (its command's number) */
    uint8_t bar;                                               /* 0 .. 255 through the bar */
    int8_t place;                                              /* the place last gone to, -1 none */
    uint8_t went;                                              /* counts the goings: SHORE's fish */
    int32_t at, a, b;                                          /* the head; the loop */
    uint8_t count, armed, left;                                /* beats till the recording begins; it begins at the loop's start; bars left of it, 0 by hand */
    uint8_t tick, strong;                                      /* counts the clicks, for synth.c; this one is the bar's first */
    uint8_t chain, turns;                                      /* the chain's step that plays + 1, 0 none; times still to go of it */
    uint8_t fired[4];                                          /* counts what each of crow's outputs has sent */
    uint8_t say; uint32_t said;                                /* a word for the screen, and how many there have been */
} live_t;
enum { SAY_NONE, SAY_NO_CROW, SAY_NO_TAPE, SAY_REC_ENDS, SAY_EMPTY, SAY_SHORT, SAY_NO_LOOP, SAY_REC_ON, SAY_DONE, SAY_CHAIN };
enum { C_NONE, C_PLAY, C_REC, C_MARK, C_REV, C_HALF, C_DOUBLE, C_BRAKE, C_GO, C_KEEP, C_ALONG, C_SEMI, C_ERASE, C_IN, C_MON, C_BPM, C_SNAP, C_HOW, C_EARLY, C_UNDO,
       C_PA, C_PB, C_PS, C_PR, C_LA, C_LB, C_STOP, C_ZERO, C_WIND, C_BARS, C_CIN, C_CLICK, C_PUNCH,
       C_CHAIN, C_CP, C_CT, C_CE, C_NAME, C_GLIDE, C_HALT, C_WOB, C_WRATE, C_OUT, C_COUNT };
/* C_STOP: at once, whatever SNAP says. C_ZERO: to the start of the tape, at once too; it rolls on if it rolled. C_BRAKE: held 1, let go 0, 2 slows down and stops; C_GO, C_KEEP: the place; C_ALONG: a loop's length each, or a second; C_SEMI .. C_EARLY: the value.
 * C_PA .. C_PR change a place that is kept, not the tape: its start and end (10 ms each), speed, direction; TO(place, by).
 * C_WIND: minutes along the tape, out of any loop. C_BARS .. C_PUNCH: the value.
 * C_CHAIN: plays the chain, or lets it go. C_CP, C_CT: a step's place and times, C_NAME a place's name, C_OUT an output's work: TO(which, by). C_CE .. C_WRATE: the value.
 * C_LA, C_LB move the start and end of the loop that plays: a beat each with SNAP, else 10 ms */
#define TO(k, d) ((k) * 256 + (d) + 128)
extern set_t S;
extern volatile live_t T;
extern uint8_t crow_here;                                      /* the host's: a crow is connected */
/* tape.c: from the audio, but tape_cmd, from the main loop */
void tape_boot(float sr);
void tape_cmd(int c, int v);
void tape_block(uint32_t frames);
void tape_pulse_in(uint32_t ms), tape_start_in(int rewind), tape_stop_in(void);   /* MIDI clock */
int tape_heard(int second);                                    /* recorded this session: all it may draw as recorded */
int32_t tape_rate(void);                                       /* thousandths, negative backwards, the brake in it */
void tape_answer(int what, int32_t v);                         /* wire.c's: A_*, tu or a number */
enum { A_AT, A_START, A_END };
/* synth.c: a plain voice, to play over the tape and record on it */
typedef struct { uint8_t tone, atk, dec; } voice_t;            /* 0 .. 100 */
extern voice_t Vo;
void syn_boot(float sr);
void syn_key(int midi, int on);                                /* from the main loop */
void syn_run(float *out, uint32_t n);
float turn_sin(float turns);
/* wire.c: the lines to crow, and its answers. One writer (the audio), one reader (the USB's interrupt) */
void wire_boot(void);
int wire_room(int calls);                                      /* may this many ii calls go now, in one go? */
void wire_tick(uint32_t tu);
int wire_setup(void);                                          /* crow made ready, a line a call: 1 when it is */
void wire_again(int other);                                    /* make it ready anew; other: for W/'s other ii address */
void wire_ask(int what), wire_speed(int32_t milli), wire_level(int which, int pc), wire_play(int on);
void wire_rec(int on), wire_alive(void);                       /* alive: while recording, or crow stops W/ by itself */
void wire_start(void), wire_end(void), wire_loop(int on), wire_scale(int by), wire_next(int d), wire_seek(int32_t tu);
void wire_trim(int32_t a, int32_t b, int32_t at);              /* the loop's new ends, and the head back to where it was */
void wire_out(int i), wire_pulse(int i), wire_gate(int i, int on), wire_ramp(int i, int32_t from, int32_t to, uint32_t ms);   /* crow's own outputs, 0-3: made ready; mV */
void wire_place(int32_t a, int32_t b, int rec);                /* a loop from its ends; b <= a: only go there */
int wire_wants(void);
uint32_t wire_take(uint8_t *b, uint32_t max);
void wire_in(const uint8_t *b, uint32_t n);
enum { LV_ERASE, LV_IN, LV_MON };
#endif
