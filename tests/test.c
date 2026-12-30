/* SPDX-License-Identifier: GPL-3.0-only
 * The engine and its lines against the stand-in tape: test.sh */
#include "ferric.h"
#include "wtape.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char lg[60000]; static int bad;
static void ok(const char *n, int v) { printf("%s %s\n", v ? "ok  " : "FAIL", n); if (!v) bad = 1; }
static float tone_f; static double worst; static int track;
static void ms(double m)                                       /* the FM-1 and the rack, a block at a time */
{
    static double left; static uint32_t t; float in[32]; uint8_t b[65]; uint32_t n; int i;
    for (left += m * 44.1; left >= 32; left -= 32) {
        crow_here = (uint8_t)W.plugged;
        tape_block(32);
        while ((n = wire_take(b, 64))) { if (W.plugged) wt_line(b, n); b[n] = 0; if (strlen(lg) + n < sizeof lg) strcat(lg, (char *)b); }
        for (i = 0; i < 32; i++) in[i] = tone_f > 0 ? .5f * sinf((float)(t++ % 44100) * tone_f * 6.2831853f / 44100.f) : 0;
        wt_run(in, 0, 32);
        while ((n = wt_say(b, 64))) wire_in(b, n);
        if (track && W.play) { double e = fabs(T.at / (double)SEC - W.at); if (W.loop && W.b > W.a) e = fmin(e, fabs(e - (W.b - W.a))); if (e > worst) worst = e; }
    }
}
static void fresh(void) { tape_boot(44100); wt_boot(); lg[0] = 0; track = 0; worst = 0; tone_f = 0; ms(20); S.bpm = 120; }   /* a bar: 2 s */
static void c(int k, int v) { tape_cmd(k, v); ms(1); }
static int near_(double a, double b, double e) { return fabs(a - b) <= e; }
static double at(void) { return T.at / (double)SEC; }
static int count(const char *w) { int n = 0; const char *p = lg; while ((p = strstr(p, w))) { n++; p++; } return n; }
int main(void)
{
    int i, m; char t[120];
    /* nothing until it is used, and what comes first */
    fresh(); ms(3000); c(C_SEMI, 3); c(C_ERASE, 50); c(C_UNDO, 0); ms(500); ok("nothing is sent to crow until the tape is used", !lg[0] && S.erase == 0 && S.semi == 3);
    fresh(); W.at = 100; c(C_PLAY, 0); ms(1500); ok("PLAY: crow made ready, the tape found where it was, and rolling", W.resets == 1 && T.link == LINK_TAPE && W.play && T.rolling && near_(W.at, at(), .005) && W.at > 100.5);
    ok("  not recording", !W.rec && !T.rec && !count("record(1)"));
    ok("  its levels as they are here", W.erase == 0 && W.in == 1 && W.mon == 1 && !W.unknown);
    fresh(); W.plugged = 0; ms(10); c(C_PLAY, 0); ok("no crow: it says so", T.say == SAY_NO_CROW && !T.rolling); W.plugged = 1;
    fresh(); W.tape = 0; c(C_REC, 0); ms(4000); ok("W/ not on TAPE: NO TAPE, nothing rolls or records", T.say == SAY_NO_TAPE && T.link == LINK_NONE && !T.rolling && !T.rec && !count("record(1)"));
    W.tape = 1; c(C_PLAY, 0); ms(2500); ok("  switched to TAPE and asked again: it plays", T.link == LINK_TAPE && W.play);
    fresh(); W.lose = 5; c(C_PLAY, 0); ms(5000); c(C_PLAY, 0); ms(5000); ok("crow missed its setup: made ready again when asked again, and it plays", T.link == LINK_TAPE && W.play && T.rolling);
    fresh(); W.addr = 2; c(C_PLAY, 0); ms(5000); ok("W/ on its second ii address: found there, and it plays", T.link == LINK_TAPE && W.play && T.rolling && !W.rec && !W.unknown);
    fresh(); W.sel = 2; c(C_PLAY, 0); ms(1500); ok("  crow left on the second, W/ on the first: found", T.link == LINK_TAPE && W.play);
    /* as filmed on a real W/: it plays on, but nothing is heard from it for a while */
    fresh(); W.at = 90; c(C_SEMI, 10); c(C_PLAY, 0); ms(1500); W.stuck = 5; ms(4900); ok("the ii line hangs for 5 s while it plays: still on tape", T.link == LINK_TAPE && T.rolling && W.play);
    ms(1600); ok("  then the place is right again, and nothing was dropped", near_(W.at, at(), .03) && !W.unknown && T.link == LINK_TAPE); c(C_SNAP, 0); c(C_PLAY, 0); ms(100); ok("  and STOP stops it", !W.play && !T.rolling);
    fresh(); c(C_PLAY, 0); ms(1500); W.tape = 0; ms(9000); ok("  silent for good: NO TAPE", T.link == LINK_NONE && T.say == SAY_NO_TAPE);
    /* the place, for ten minutes of fuss */
    fresh(); W.late = .002; W.jitter = .004; c(C_SNAP, 0); c(C_PLAY, 0); ms(1500); track = 1; ms(5000); sprintf(t, "the head's place, played straight: within %.1f ms", worst * 1000); ok(t, worst < .012);
    c(C_SEMI, 7); ms(2000); c(C_SEMI, -12); ms(3000); c(C_REV, 0); ms(1500); ok("SPEED and REVERSE reach W/", near_(W.speed, -.5, .001)); c(C_REV, 0); c(C_SEMI, 0); ms(500); sprintf(t, "  and the place through them: within %.1f ms", worst * 1000); ok(t, worst < .03);
    fresh(); W.clock = 1.002; c(C_PLAY, 0); ms(1500); worst = 0; track = 1; ms(20000); sprintf(t, "  and with W/'s clock 0.2 %% off for 20 s: within %.1f ms", worst * 1000); ok(t, worst < .008);
    W.at = 60; ms(600); track = 1; worst = 0; ms(1000); ok("moved on W/'s own panel: found again", worst < .015);
    fresh(); W.at = 0; c(C_PLAY, 0); ms(1000); c(C_BRAKE, 1); ms(1000); ok("STOP held: the motor slows to nothing", near_(W.speed, 0, .001) && T.rolling); c(C_BRAKE, 0); ms(700); ok("  let go: up to speed", near_(W.speed, 1, .001));
    ok("  a slowing motor is not a flood of ii calls", W.ii_most <= 12 && !W.unknown);
    /* SNAP: 120 BPM, a bar is 2 s */
    fresh(); c(C_PLAY, 0); while (!T.rolling) ms(1); ms(500); c(C_REC, 0); ms(1300); ok("SNAP: REC waits for the bar", !T.rec && T.wait == C_REC); ms(300); ok("  and comes in on it", T.rec && W.rec && near_(at(), 2.08, .03));
    c(C_REC, 0); c(C_REC, 0); ms(30); ok("  pressed twice: at once", !W.rec && !T.rec);
    ok("  what was recorded can be drawn, the rest not", tape_heard(2) && !tape_heard(0) && !tape_heard(5));
    c(C_PLAY, 0); ms(100); ok("  PLAY waits too", W.play); ms(2000); ok("  and stops on the bar", !W.play && !T.rolling);
    /* loops, each way of marking, with a line that wavers */
    for (m = 0; m < 2; m++) {
        double e, w = 0; static const char *const N[] = {"live", "placed"};
        for (i = 0; i < 6; i++) { fresh(); W.jitter = .003; S.mark = (uint8_t)m; c(C_PLAY, 0); ms(1000 + 137 * i); c(C_MARK, 0); ms(2200); c(C_MARK, 0); ms(2300); e = fabs(W.b - W.a - 2 * floor((W.b - W.a) / 2 + .5)); if (e > w) w = e; if (!W.loop || !T.loop || W.b - W.a < 1.9) w = 9; }
        sprintf(t, "a loop marked %s over a 3 ms waver: whole bars to %.1f ms", N[m], w * 1000); ok(t, w < (m ? .0015 : .0045));
        ms(400); ok("  Ferric's idea of it is W/'s", near_(T.a / (double)SEC, W.a, .002) && near_(T.b / (double)SEC, W.b, .002));
        c(C_MARK, 0); ms(50); ok("  a third press: the loop off, at once", !W.loop && !T.loop && W.play);
    }
    fresh(); W.late = .020; S.early = 20; c(C_PLAY, 0); while (!W.play) ms(1); ms(500); {   /* in time, not on the tape: PLAY itself arrived 20 ms late, so the bar is 1.98 s along the tape */
        double a0 = 1.98, e; c(C_MARK, 0); ms(2000); e = fabs(W.a - a0); sprintf(t, "EARLY 20 on a line 20 ms late: the start is %.1f ms off the bar", e * 1000); ok(t, e < .004); }
    fresh(); W.late = .020; c(C_PLAY, 0); while (!W.play) ms(1); ms(500); c(C_MARK, 0); ms(2000); ok("  and without it, 20 ms late", near_(W.a, 2.0, .004));
    fresh(); W.at = 50; c(C_PLAY, 0); ms(1000); c(C_REV, 0); ms(2100); c(C_MARK, 0); ms(2000); c(C_MARK, 0); ms(2300); ok("marked while it runs backwards: a loop, its ends the right way round", W.loop && W.b - W.a > 1.9 && W.b - W.a < 2.1 && W.speed < 0 && T.b > T.a);
    fresh(); c(C_SNAP, 0); c(C_PLAY, 0); ms(1000); c(C_MARK, 0); c(C_MARK, 0); ms(20); ok("two marks at once: too short, and it says so", T.say == SAY_SHORT && !T.loop);
    /* the ends moved while it plays */
    fresh(); W.at = 20; c(C_SNAP, 0); c(C_LA, 1); ok("trim before the tape is in use: it says so, nothing is sent", T.say == SAY_NO_LOOP && !lg[0]);
    c(C_PLAY, 0); ms(1000); c(C_MARK, 0); ms(2000); c(C_MARK, 0); ms(700); { double a = W.a, b = W.b, h = W.at;
      c(C_LB, 10); ms(300); ok("trim, SNAP off: the end 100 ms later, the start as it was", near_(W.b, b + .1, .006) && near_(W.a, a, .006) && W.loop && W.play);
      ok("  the head goes on from where it was", near_(W.at, h + .301, .03) && near_(W.at, at(), .02));
      c(C_LA, -20); ms(300); ok("  the start 200 ms sooner", near_(W.a, a - .2, .008) && near_(W.b, b + .1, .008) && near_(T.a / (double)SEC, W.a, .004) && near_(T.b / (double)SEC, W.b, .004)); }
    c(C_SNAP, 1); { double b = W.b; c(C_LB, 1); ms(300); ok("  SNAP on: a beat, at once", near_(W.b, b + .5, .008)); c(C_SEMI, 12); ms(300); b = W.b; c(C_LB, 1); ms(300); ok("  an octave up: a beat is twice the tape", near_(W.b, b + 1, .01)); c(C_SEMI, 0); }
    c(C_LB, -32); ms(300); ok("  never shorter than a loop can be, and it says so", T.say == SAY_SHORT && W.b > W.a && T.b > T.a && W.loop); c(C_LA, -32); ms(300); ok("  the start can go before", near_(T.a / (double)SEC, W.a, .01));
    i = count("w.loop_end()"); lg[0] = 0; c(C_SNAP, 0); for (i = 0; i < 100; i++) c(C_LB, 1), ms(9); ms(300); sprintf(t, "  a second of turning: W/ told %d times, crow never full", count("w.loop_end()")); ok(t, count("w.loop_end()") <= 10 && W.ii_most <= 13 && !W.unknown && near_(T.b / (double)SEC, W.b, .006));
    { double b = W.b; c(C_SNAP, 0); c(C_REC, 0); ms(300); c(C_LB, 5); ms(300); ok("  not while it records: the loop and the recording stay", T.rec && W.rec && T.say == SAY_REC_ON && near_(W.b, b, .001)); c(C_REC, 0); ms(50); lg[0] = 0;
      c(C_LB, 5); c(C_REC, 0); ms(400); ok("  trimmed, then REC straight after: the loop first, then it records", W.rec && near_(W.b, b + .05, .006) && !strstr(strstr(lg, "record(1)"), "loop_end()")); }
    fresh(); W.at = 50; c(C_SNAP, 0); c(C_PLAY, 0); ms(1000); c(C_REV, 0); ms(500); c(C_MARK, 0); ms(2000); c(C_MARK, 0); ms(500); { double a = W.a; c(C_LA, -10); ms(300); ok("  backwards too", near_(W.a, a - .1, .008) && W.speed < 0 && near_(W.at, at(), .03)); }
    /* HALF, DOUBLE, along: whichever way loop_scale counts */
    for (m = 0; m < 2; m++) {
        fresh(); W.scale_abs = m; W.at = 20; c(C_SNAP, 0); c(C_PLAY, 0); ms(1000); c(C_MARK, 0); ms(2000); c(C_MARK, 0); ms(300);
        c(C_HALF, 0); ms(300); ok("HALF: the loop is", near_(W.b - W.a, 1, .01)); c(C_HALF, 0); ms(400);
        sprintf(t, "  and again, loop_scale counting from %s: Ferric knows what W/ made of it (%.2f s)", m ? "the first length" : "the last", W.b - W.a); ok(t, near_((T.b - T.a) / (double)SEC, W.b - W.a, .003));
    }
    fresh(); W.at = 20; c(C_SNAP, 0); c(C_PLAY, 0); ms(1000); c(C_ALONG, 1); c(C_ALONG, 1); ms(100); ok("along, no loop: a second a click", near_(W.at, at(), .01) && W.at > 22.5 && W.at < 23.2);
    /* the chain: 1 once, 2 twice, 3 (a point, no loop) for a bar */
    { int q_, seen; 
#define PL(k, A, B) (S.p[k].set = 1, S.p[k].a = (int32_t)((A) * SEC), S.p[k].b = (int32_t)((B) * SEC))
      fresh(); PL(0, 10, 12); PL(1, 40, 41); PL(2, 70, 70); S.p[1].semi = 12; for (q_ = 0; q_ < 3; q_++) { c(C_CP, TO(q_, 1)); } c(C_CT, TO(1, 1)); ok("CHAIN: three steps", S.cn == 3 && S.chain[1] == 9);
      c(C_CHAIN, 0); while (!T.rolling) ms(1); ms(300); ok("  from a stop: the first place, rolling", T.chain == 1 && W.a == 10 && W.b == 12 && near_(W.at, at(), .03) && !W.rec); ms(1500); i = T.chain == 1; ms(400); ok("  as it comes round: the next, at its speed", i && T.chain == 2 && W.a == 40 && W.speed == 2);
      ms(600); i = T.chain == 2 && T.turns == 1; ms(500); ok("  twice round, then the point", i && T.chain == 3 && !W.loop && W.at >= 70 && W.at < 71.2 && W.speed == 1); ms(2100); ok("  a bar of it, and from the top", T.chain == 1 && W.a == 10 && !W.unknown);
      seen = 0; for (q_ = 0; q_ < 30000; q_++) { ms(1); if (T.chain) seen |= 1 << T.chain; } ok("  half a minute on: still in step", seen == 14 && T.rolling && near_(W.at, at(), .05) && !W.rec);
      c(C_SNAP, 0); c(C_GO, 1); ok("  your hand on a place: the chain lets go", !T.chain && T.rolling); c(C_CHAIN, 0); ms(100); c(C_REC, 0); while (!T.rec) ms(1); while (T.chain == 1) ms(1); ms(50); ok("  it goes on: a recording ends before the jump", !W.rec && !T.rec && T.chain == 2);
      c(C_CE, 1); while (T.rolling) ms(1); ms(100); ok("  END at STOP: it stops", !W.play && !T.chain && T.say == SAY_CHAIN); S.p[0].set = S.p[2].set = 0; c(C_CHAIN, 0); ms(200); ok("  an empty place is passed over", T.chain == 2); S.p[1].set = 0; while (T.rolling) ms(1); ok("  none left: it stops", !T.chain); c(C_CHAIN, 0); ms(50); ok("  nor does it start", !T.chain && !T.rolling && T.say == SAY_EMPTY);
      fresh(); PL(0, 10, 14); PL(1, 40, 44); c(C_CP, TO(0, 1)); c(C_CP, TO(1, 1)); c(C_CP, TO(0, -1)); ok("  a step turned below the first place goes", S.cn == 1 && S.chain[0] == 1);
      fresh(); PL(0, 10, 12); PL(1, 40, 42); c(C_CP, TO(0, 1)); c(C_CP, TO(1, 1)); c(C_PUNCH, 1); c(C_CHAIN, 0); while (!T.rolling) ms(1); ms(500); c(C_REC, 0); i = T.armed; while (T.chain == 1) ms(1); ms(100); ok("  PUNCH waits past a jump", i && T.armed && !W.rec); while (T.chain == 2) ms(1); ms(200); ok("  and never records across one", !W.rec); }
    /* gestures */
    fresh(); c(C_GLIDE, 6); c(C_PLAY, 0); while (!T.rolling) ms(1); ms(100); c(C_SEMI, 12); ms(750); ok("GLIDE 1.5 s: an octave, half way", W.speed > 1.4 && W.speed < 1.6 && near_(W.at, at(), .05)); ms(1000); ok("  there", W.speed == 2); c(C_REV, 0); c(C_REV, 0); i = 0; { int z; for (z = 0; z < 7000; z++) { ms(1); if (W.speed > -.1 && W.speed < .1) i = 1; } } ok("  REVERSE goes through a stop", i && W.speed == -2);
    fresh(); W.at = 20; c(C_WOB, 100); c(C_WRATE, 20); c(C_PLAY, 0); while (!T.rolling) ms(1); { double lo = 9, hi = 0; int z; for (z = 0; z < 6000; z++) { ms(1); if (W.speed < lo) lo = W.speed; if (W.speed > hi) hi = W.speed; } ok("WOBBLE 100: a semitone each way", lo > .93 && lo < .95 && hi > 1.05 && hi < 1.07); } ok("  the head is still known", near_(W.at, at(), .03));
    c(C_ERASE, 70); ms(100); ok("  the levels still get through", W.erase > .69f && W.erase < .71f); c(C_REC, 0); ms(2100); ok("  and it records", W.rec && T.rec); c(C_WOB, 0); ms(100); ok("  off: normal speed exactly", W.speed == 1);
    fresh(); c(C_HALT, 5); c(C_PLAY, 0); while (!T.rolling) ms(1); ms(500); c(C_REC, 0); while (!T.rec) ms(1); c(C_BRAKE, 2); c(C_BRAKE, 0); ms(1000); ok("SLOW STOP: half way in a second", W.speed > .4 && W.speed < .6 && W.play); ms(1200); ok("  stopped, the recording ended", !W.play && !T.rolling && !W.rec && !T.brake); c(C_PLAY, 0); ms(200); ok("  PLAY: normal speed", W.play && W.speed == 1);
    /* crow's outputs */
    fresh(); c(C_PLAY, 0); while (!T.rolling) ms(1); ms(2500); ok("OUTPUTS OFF: not a word about them", !count("output[")); c(C_PLAY, 0); c(C_PLAY, 0); ms(50); c(C_OUT, TO(0, OUT_BEAT)); c(C_OUT, TO(1, OUT_16TH)); c(C_OUT, TO(2, OUT_PLAY)); c(C_OUT, TO(3, OUT_BAR)); ms(300); ok("  made ready, still low", W.o_set[0] == 1 && W.o_set[3] == 1 && !W.o_pulse[0] && !W.o_v[2]);
    c(C_PLAY, 0); ms(3990); ok("  two bars: 8 beats, 32 sixteenths, 2 bars, PLAY up", W.o_pulse[0] == 8 && W.o_pulse[1] == 32 && W.o_pulse[3] == 2 && W.o_v[2] == 5); c(C_PLAY, 0); c(C_PLAY, 0); ms(50); i = W.o_pulse[1]; ms(1000); ok("  stopped: quiet, PLAY down", W.o_v[2] == 0 && W.o_pulse[1] == i && !W.unknown);
    fresh(); W.at = 10; c(C_OUT, TO(0, OUT_LOOP)); c(C_OUT, TO(1, OUT_RAMP)); c(C_OUT, TO(2, OUT_REC)); c(C_OUT, TO(3, OUT_GO)); c(C_SNAP, 0); c(C_PLAY, 0); ms(1500); c(C_MARK, 0); ms(2000); c(C_MARK, 0); ms(50); ok("  RAMP: up over the loop", W.o_v[1] == 5 && W.o_s[1] > 1.9 && W.o_s[1] < 2.1 && W.o_from[1] < .1); i = W.o_pulse[0]; m = W.o_ramp[1]; ms(6000); ok("  LOOP: one each time round, and the ramp again", W.o_pulse[0] - i == 3 && W.o_ramp[1] - m == 3);
    c(C_REC, 0); ms(100); ok("  REC up", W.o_v[2] == 5); c(C_REC, 0); ms(50); ok("  and down", W.o_v[2] == 0); c(C_KEEP, 0); c(C_GO, 0); ms(50); ok("  GO at a place", W.o_pulse[3] == 1); c(C_MARK, 0); ms(50); ok("  no loop: the ramp rests at 0", W.o_v[1] == 0);
    fresh(); for (i = 0; i < 4; i++) c(C_OUT, TO(i, i < 3 ? OUT_16TH : OUT_RAMP)); S.bpm = 240; c(C_WOB, 100); c(C_WRATE, 100); c(C_PLAY, 0); ms(1500); c(C_REC, 0); while (!T.rec) ms(1); ms(20000); ok("  everything at once, at 240: it still records, asks and knows the head", W.rec && T.rec && T.link == LINK_TAPE && near_(W.at, at(), .06) && !W.unknown && W.ii_most <= 16);
    c(C_REC, 0); c(C_REC, 0); ms(100); ok("  and ends at once", !W.rec);
    /* a recording's length: 120 BPM, a bar is 2 s */
    fresh(); W.at = 30; c(C_BARS, 2); c(C_REC, 0); while (!T.rec) ms(1); { double a0 = at(); ms(3950); i = T.rec && W.rec && T.left == 1; ms(100); ok("REC 2 bars, from a stop: on for four seconds", i && !T.rec && !W.rec && T.say == SAY_DONE); ok("  and the tape rolls on", T.rolling && W.play && near_(at(), a0 + 4.05, .05)); }
    ms(500); c(C_REC, 0); ms(100); i = !T.rec; while (!T.rec) ms(1); ms(3950); m = T.rec; ms(100); ok("  again, rolling: from the bar, for two", i && m && !W.rec);
    c(C_REC, 0); while (!T.rec) ms(1); ms(500); c(C_REC, 0); c(C_REC, 0); ms(30); ok("  REC twice ends it early", !W.rec); ms(6000); ok("  and nothing begins later", !W.rec && !T.rec && T.rolling);
    c(C_REC, 0); while (!T.rec) ms(1); ms(3000); c(C_REC, 0); ok("  OUT asked for in its last bar", T.wait == C_REC); ms(5000); ok("  it ends, and doesn't begin again", !W.rec && !T.rec);
    { int j, bad_ = 0; for (j = 0; j < 40; j++) { while (T.rec || T.wait) ms(1); c(C_REC, 0); while (!T.rec) ms(1); ms(3980 + j); tape_cmd(C_REC, 0); tape_cmd(C_REC, 0); ms(2300); bad_ += j < 15 && (T.rec || W.rec); if (T.rec) { c(C_REC, 0); c(C_REC, 0); ms(50); } } ok("  REC pressed as it ends: never a new one", !bad_); }
    fresh(); c(C_SNAP, 0); c(C_BARS, 1); c(C_PLAY, 0); ms(1700); c(C_REC, 0); ms(1900); i = T.rec; ms(200); ok("  SNAP off: as long, from where it began", i && !T.rec && !W.rec);
    /* the count-in */
    fresh(); W.at = 10; c(C_CIN, 1); c(C_REC, 0); while (!T.count) ms(1); m = T.tick; ms(1900); ok("COUNT: a bar of four clicks, the tape still, nothing recorded", T.count == 1 && (uint8_t)(T.tick - m) == 3 && !W.play && !W.rec && !count("record(1)")); ms(200); ok("  then it rolls and records", W.play && W.rec && T.rec && near_(W.at, at(), .02));
    c(C_PLAY, 0); c(C_PLAY, 0); ms(100); c(C_REC, 0); ms(600); c(C_REC, 0); ms(4000); ok("  REC again: never mind", !T.count && !W.rec && !W.play); c(C_REC, 0); ms(600); c(C_PLAY, 0); ms(4000); ok("  or PLAY", !T.count && !W.rec && !W.play); c(C_REC, 0); ms(600); c(C_STOP, 0); ms(4000); ok("  or STOP", !W.rec && !W.play);
    c(C_CIN, 2); c(C_REC, 0); ms(3900); i = !T.rec; ms(200); ok("  two bars", i && W.rec);
    /* PUNCH */
    fresh(); W.at = 20; c(C_SNAP, 0); c(C_PLAY, 0); ms(1000); c(C_MARK, 0); ms(3000); c(C_MARK, 0); ms(1000); c(C_PUNCH, 1); c(C_REC, 0); ms(500); ok("PUNCH: REC waits for the loop's start", T.armed && !W.rec && !T.rec); while (T.armed) ms(1); ms(20); ok("  in there", W.rec && near_(at(), T.a / (double)SEC, .05)); ms(2900); i = W.rec; ms(150); ok("  out as it comes round, and the loop plays on", i && !W.rec && !T.rec && W.play && W.loop && T.loop); ms(7000); ok("  once only", !W.rec && count("w.record(1)") == 1);
    c(C_REC, 0); c(C_REC, 0); ms(7000); ok("  REC while it waits: never mind", !T.armed && !W.rec);
    c(C_REC, 0); while (!T.rec) ms(1); ms(300); c(C_MARK, 0); ms(50); ok("  the loop taken off meanwhile: it ends", !W.rec && !T.rec); c(C_REC, 0); ok("  no loop: it says so, and nothing records", T.say == SAY_NO_LOOP && !T.armed && !T.rec);
    fresh(); W.at = 20; c(C_SNAP, 0); c(C_PLAY, 0); ms(1000); c(C_MARK, 0); ms(3000); c(C_MARK, 0); ms(1000); c(C_PLAY, 0); ms(100); c(C_PUNCH, 1); c(C_CIN, 1); c(C_REC, 0); ms(1900); i = !W.play; ms(250); ok("  stopped, with a count: it goes to the loop's start first", i && W.rec && near_(W.at, W.a, .2) && !W.unknown); ms(3200); ok("  and ends at its end", !W.rec && W.play);
    ok("  never a jump while it records", W.ii_most <= 16);
    /* the click */
    fresh(); c(C_CLICK, CLICK_PLAY); c(C_PLAY, 0); while (!T.rolling) ms(1); ms(100); m = T.tick; ms(4000); ok("CLICK: four a bar", (uint8_t)(T.tick - m) == 8); c(C_REC, 0); while (!T.rec) ms(1); m = T.tick; ms(3000); ok("  PLAY: none while it records", T.tick == m); c(C_CLICK, CLICK_ALL); m = T.tick; ms(4000); ok("  ALL: then too", (uint8_t)(T.tick - m) == 8);
    /* minutes */
    fresh(); W.at = 170; c(C_PLAY, 0); ms(1500); { double a0 = at(); for (i = 0; i < 2; i++) tape_cmd(C_WIND, -1); ms(300); ok("SAVE and PRESETS: a minute a click, two are two", near_(at(), a0 - 119.7, .05) && near_(W.at, at(), .03)); } tape_cmd(C_WIND, -21); ms(300); ok("  no further than the start", at() < .5 && W.at < .5); c(C_REC, 0); while (!T.rec) ms(1); c(C_WIND, 1); ms(200); ok("  it ends a recording first", !W.rec && !T.rec && W.at > 60);
    c(C_WIND, 0); T.at = TAPE_END - 30 * SEC; c(C_WIND, 180); ok("  nor than the end", T.at <= TAPE_END && T.at >= TAPE_END - SEC);
    fresh(); W.at = 100; c(C_PLAY, 0); ms(1500); c(C_PLAY, 0); c(C_PLAY, 0); ms(300); { double a0 = at(); for (i = 0; i < 5; i++) tape_cmd(C_ALONG, -7); ms(300); ok("  PRESETS alone, fast: no click is lost", near_(at(), a0 - 35, .05) && near_(W.at, at(), .03)); }
    fresh(); W.at = 40; c(C_PLAY, 0); ms(3000); c(C_ZERO, 0); ms(500); ok("to the start, rolling: at once, though SNAP is on, and it rolls on", T.rolling && W.play && W.at < .7 && near_(W.at, at(), .02));
    c(C_PLAY, 0); ms(2100); W.at = 50; ms(1200); c(C_ZERO, 0); ms(300); ok("  stopped: it stays stopped, at zero", !T.rolling && !W.play && W.at == 0 && T.at == 0);
    fresh(); W.at = 20; c(C_SNAP, 0); c(C_PLAY, 0); ms(1000); c(C_MARK, 0); ms(2000); c(C_MARK, 0); ms(300); c(C_REC, 0); ms(300); i = W.rec && W.loop; c(C_ZERO, 0); ms(300); ok("  out of a loop, and the recording ends before the jump", i && !W.rec && !T.rec && !W.loop && !T.loop && W.at < .5 && T.say == SAY_REC_ENDS && !W.unknown);
    { char *z = strstr(lg, "w.timestamp(0"), *q = lg, *l = 0; while (z && (q = strstr(q, "w.record(0)")) && q < z) l = q++; ok("  (record off is sent first)", z && l && l > strstr(lg, "w.record(1)")); }
    fresh(); W.at = 20; c(C_SNAP, 0); c(C_PLAY, 0); ms(1000); c(C_MARK, 0); ms(4000); c(C_MARK, 0); ms(300); tape_cmd(C_LB, -5); tape_cmd(C_ZERO, 0); ms(1200); ok("  just after a loop's end is moved: still the start, and no loop comes back", !T.loop && !W.loop && W.at < 1.3 && near_(W.at, at(), .02) && !W.unknown);
    fresh(); W.at = 60; c(C_ZERO, 0); ms(1500); ok("  as the first press: it finds the tape, then goes there", T.link == LINK_TAPE && !T.rolling && W.at == 0);
    fresh(); W.at = 20; c(C_SNAP, 0); c(C_PLAY, 0); ms(1000);
    c(C_MARK, 0); ms(2000); c(C_MARK, 0); ms(300); { double a0 = W.a; c(C_ALONG, 2); ms(400); ok("  with one: its length a click", near_(W.a - a0, 4, .02) && near_(T.a / (double)SEC, W.a, .003)); }
    for (i = 0; i < 60; i++) tape_cmd(C_ALONG, 1), ms(3); ms(500); ok("  spun hard: crow is never asked for more than it can hold", W.ii_most <= 12 && !W.unknown);
    /* the ration: everything at once, and ii calls that take 12 ms to go */
    fresh(); W.late = .012; S.mark = MARK_PLACED; c(C_SNAP, 0); c(C_PLAY, 0); ms(1000); c(C_KEEP, 1); for (i = 0; i < 12; i++) { tape_cmd(C_REC, 0); tape_cmd(C_GO, 1); tape_cmd(C_MARK, 0); ms(1); } ms(1500);
    sprintf(t, "36 moves in 12 ms: %d ii calls waiting at most", W.ii_most); ok(t, W.ii_most > 5 && W.ii_most <= 15 && !W.unknown);
    /* places */
    fresh(); W.at = 30; c(C_PLAY, 0); ms(800); c(C_MARK, 0); ms(2000); c(C_MARK, 0); ms(2300); c(C_KEEP, 2); ms(20); c(C_MARK, 0); c(C_SEMI, -5); ms(100); { double a = W.a, b = W.b; W.at = 90; ms(700); c(C_GO, 2); ms(30); ok("a place waits for the bar", W.at > 80); ms(2000);
      ok("  then its loop is there again, and its speed", W.loop && near_(W.a, a, .003) && near_(W.b, b, .003) && near_(W.speed, 1, .001) && T.place == 2); }
    c(C_GO, 5); c(C_GO, 5); ms(30); ok("an empty one says so", T.say == SAY_EMPTY && T.loop);
    c(C_KEEP, 5); ms(10); ok("KEEP", S.p[5].set); c(C_UNDO, 0); ok("  UNDO: gone again, the other still there", !S.p[5].set && S.p[2].set);
    c(C_ERASE, 10); c(C_ERASE, 20); c(C_ERASE, 30); c(C_IN, 80); c(C_UNDO, 0); ok("a knob's turn is one step of UNDO", S.in == 100 && S.erase == 30); c(C_UNDO, 0); ms(300); ok("  and it reaches W/", S.erase == 0 && W.erase == 0);
    /* the tape's safety */
    fresh(); W.at = 10; W.erase = .3f; c(C_ERASE, 100); c(C_REC, 0); { float e = -1; for (i = 0; i < 1500 && !W.rec; i++) { ms(1); if (W.rec) e = W.erase; } ok("REC on a stopped tape: it rolls and records, ERASE there before it", W.rec && W.play && e == 1); }
    c(C_KEEP, 0); c(C_SNAP, 0); c(C_GO, 0); ms(50); ok("a jump ends the recording first, and says so", !W.rec && !T.rec && T.say == SAY_REC_ENDS); { const char *g = strstr(lg, "w.timestamp("), *r = strstr(lg, "w.record(0) fw:stop()"); ok("  in that order", g && r && r < g); }
    c(C_REC, 0); ms(100); c(C_ALONG, 1); ms(50); ok("  along: the same", !W.rec);
    c(C_REC, 0); ms(100); c(C_UNDO, 0); c(C_UNDO, 0); ms(50); ok("UNDO doesn't touch the recording", W.rec && T.rec); S.snap = 0; c(C_PLAY, 0); ms(50); ok("STOP ends it", !W.rec && !W.play);
    i = count("record(1)"); c(C_UNDO, 0); c(C_PLAY, 0); c(C_GO, 0); ms(500); tape_stop_in(); ms(50); tape_start_in(1); ms(500); ok("UNDO, PLAY, a place, a machine's Start: none begins one", !W.rec && count("record(1)") == i && T.rolling);
    S.snap = 0; S.mark = MARK_PLACED; c(C_REC, 0); ms(50); c(C_MARK, 0); ms(1000); c(C_MARK, 0); ms(50); ok("a placed loop while recording: off for the jump, then on", W.rec && T.rec && W.loop && strstr(lg, "w.record(0) w.loop_active(0) w.timestamp("));
    ms(10000); ok("ten seconds on, still recording: the watchdog is fed", W.rec);
    W.plugged = 0; ms(1000); ok("the cable out: Ferric knows", !T.rec && !T.rolling && T.link == LINK_OFF && T.say == SAY_NO_CROW); ms(1500); ok("  and crow ends the recording by itself", !W.rec);
    W.plugged = 1; ms(50); c(C_PLAY, 0); ms(1500); ok("  back in: it plays, and does not record", W.play && !W.rec && T.rolling);
    c(C_REC, 0); ms(100); W.tape = 0; ms(3000); ok("W/ stops answering: NO TAPE, and it is told to stop recording", T.say == SAY_NO_TAPE && !T.rec && !strcmp(strrchr(lg, 'f') - 12, "w.record(0) fw:stop()\n"));
    /* MIDI clock: 100 BPM, 25 ms a pulse */
    fresh(); c(C_PLAY, 0); ms(1500); { double p = 0; uint32_t k; int pulses = 0, when = -1; tape_stop_in(); ms(50); tape_start_in(1); for (k = 0; k < 400; k++) { tape_pulse_in((uint32_t)p); pulses++; ms(25); p += 25; if (k == 120) tape_cmd(C_REC, 0); if (when < 0 && T.rec) when = (int)k; } sprintf(t, "MIDI clock: REC comes in on its bar (pulse %d)", when); ok(t, when == 192); }
    fresh(); c(C_PLAY, 0); ms(1500); tape_stop_in(); tape_stop_in(); ms(100); ok("two Stops together: one stop", !T.rolling && !W.play); tape_start_in(1); tape_start_in(1); ms(100); ok("  two Starts: one start", T.rolling && W.play);
    c(C_REC, 0); c(C_REC, 0); ms(50); c(C_MARK, 0); i = T.rec; c(C_STOP, 0); ms(50); ok("STOP at once, for an update: SNAP or not, and nothing left waiting", i && !W.rec && !W.play && !T.rolling && !T.wait);
    /* late on the tape: the sums, without the stand-in */
    fresh(); W.plugged = 1; { static const char *const L = "^^fe(timestamp,10799.500)\n\r"; c(C_PLAY, 0); W.tape = 0; while (T.link != LINK_TAPE) { ms(5); if (count("w.get(")) wire_in((const uint8_t *)L, (uint32_t)strlen(L)); } ok("three hours fit", T.at >= 10799 * SEC + SEC / 2 && T.at < 10799 * SEC + SEC / 2 + 10 * TU); ms(1200); ok("  and it stops at the end of them", T.at == TAPE_END); }
    /* any buttons at all, for an hour of tape: never lost, never flooded, never recording unasked */
    { unsigned s = 7; int wrong = 0, recs = 0; fresh(); W.late = .012; W.jitter = .003; S.mark = MARK_PLACED; W.at = 40; c(C_PLAY, 0); ms(1500); m = 0;
      for (i = 0; i < 6000; i++) { static const uint8_t K[] = {C_PLAY, C_REC, C_MARK, C_REV, C_HALF, C_DOUBLE, C_BRAKE, C_GO, C_KEEP, C_ALONG, C_SEMI, C_ERASE, C_IN, C_MON, C_BPM, C_SNAP, C_UNDO, C_LA, C_LB}; int k, v; s = s * 1103515245u + 12345u; k = K[(s >> 16) % sizeof K]; s = s * 1103515245u + 12345u; v = (int)(s >> 16) % 100;
        if (k == C_GO || k == C_KEEP) v %= 8; if (k == C_ALONG) v = v % 5 - 2; if (k == C_LA || k == C_LB) v = v % 21 - 10; if (k == C_SEMI) v = v % 49 - 24; if (k == C_BRAKE) v &= 1; if (k == C_REC) recs++; if (k == C_PLAY) v = 0; if (k == C_BPM) v += 60;
        c(k, v); ms(v * 3); if (strlen(lg) > 50000) lg[0] = 0; if (!T.rec && !T.wait && T.link == LINK_TAPE) { ms(60); if (!T.rec && W.rec) wrong++; } }
      c(C_BRAKE, 0); c(C_SNAP, 0); if (T.rec) c(C_REC, 0); if (!T.rolling) c(C_PLAY, 0); ms(2500);
      printf("     %d presses, %d of REC; most ii calls waiting %d\n", i, recs, W.ii_most);
      ok("6000 presses at random: W/ never records when Ferric says it doesn't", !wrong && W.rec == T.rec); ok("  no line crow wouldn't know, none dropped", !W.unknown && W.ii_most <= 14 && !W.cleared); ok("  and both agree at the end", near_(W.at, at(), .04) && W.play == T.rolling && W.loop == T.loop && T.link == LINK_TAPE); }
    puts(bad ? "FAILED" : "all passed"); return bad;
}
