/* SPDX-License-Identifier: GPL-3.0-only
 * Where the tape is, what is asked of it, and when. Only the audio runs this; the main loop asks through tape_cmd.
 * The head's place is worked out from the speed and set right by asking W/ four times a second. A move waits for the bar with
 * SNAP on; the same button again does it at once. The rules that keep a tape safe:
 *   recording begins only in rec_on(), called only for C_REC; no jump is made while recording: the recording ends first;
 *   a stop, no answer or no crow ends it; and crow ends it by itself if Ferric goes quiet (wire.c). */
#include "ferric.h"
#ifndef FE_POOL
#define FE_POOL
#endif
#ifndef FE_PUBLISH
#define FE_PUBLISH() __asm__ volatile("" ::: "memory")
#endif
#define SHORTEST (50 * TU)                                     /* a loop's least */
#define RESERVE 7                                              /* ii calls kept back for a move (wire_place, recording) */
typedef struct { uint8_t c; int16_t v; } cmd_t;
set_t S;
volatile live_t T;
uint8_t crow_here;
static volatile cmd_t cq_[16]; static volatile uint32_t cw_, cr_;
static cmd_t due[16]; static uint32_t dw, dr;                  /* to be done as soon as crow has room */
static uint8_t pend[C_COUNT]; static int16_t pendv[C_COUNT];   /* waiting for the bar */
static set_t un[NUNDO] FE_POOL; static uint32_t un_n, un_at, un_t; static uint8_t un_key;
static uint8_t heard_[TAPE_S / 8];
static float rate, frac, tick_f, brk, bar_t, bar_len, ext_iv;
static int32_t sent_milli; static uint8_t sent_lv[3], sync_t, was_here, early_done;
static uint32_t pc, ext_left, ext_ms; static uint8_t ext_have;
static uint8_t trim_on; static uint32_t trim_t;                /* the loop's ends have moved here and W/ is still to be told; since it last was */
enum { BY_HAND, BY_BARS, BY_TIME, BY_LOOP };                   /* what ends the recording: REC; the bars counted; as long, begun off the bar; the loop's end */
enum { REC_NOW, REC_BAR, REC_LOOP, REC_OUT };                  /* C_REC as it is queued: begin; on the bar; from the loop's start; end it, and never begin one */
static uint8_t rec_by, rec_bars, over, count_v; static float rec_tu, count_t; static int beat_;   /* over: it has run its length; the count-in */
static cmd_t first; static uint32_t link_t;                    /* what made us look for the tape, and how long ago */
static uint8_t ask_out, miss, tried; static uint32_t ask_t, epoch, ask_epoch, alive_t, back_t, back_epoch; static int32_t ask_at;

static int32_t lim(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static void say(int w) { T.say = (uint8_t)w; T.said++; }
void tape_cmd(int c, int v) { if (cw_ - cr_ < 16u) { cq_[cw_ & 15u].c = (uint8_t)c; cq_[cw_ & 15u].v = (int16_t)v; FE_PUBLISH(); cw_++; } }
int tape_heard(int s) { return s >= 0 && s < TAPE_S && heard_[s >> 3] >> (s & 7) & 1; }
/* ---- gestures: the speed slides, wobbles, and the motor stops slowly ---- */
static const uint16_t GLIDE_MS[10] = {0, 50, 100, 200, 400, 800, 1500, 3000, 6000, 10000}, HALT_MS[10] = {100, 200, 400, 800, 1200, 2000, 3000, 4000, 6000, 8000};
static float gl_, wph_, wob_; static uint8_t sp_last;          /* the speed as it slides, thousandths; the wobble; the speed was told last, not a level */
enum { E_16 = 1, E_8 = 2, E_BEAT = 4, E_BAR = 8, E_LOOP = 16, E_GO = 32, E_ROLL = 64 };
static uint8_t ev_, out_is[4], out_hi[4]; static int s16_; static int32_t ramp_at; static uint32_t ramp_t;   /* what crow's outputs are to be told; what each was made */
static int32_t base_milli(void)                                /* what it is to be, without them */
{
    static const uint16_t R[12] = {1000, 1059, 1122, 1189, 1260, 1335, 1414, 1498, 1587, 1682, 1782, 1888};
    int n = S.semi + 48; int32_t r = R[n % 12]; n = n / 12 - 4;
    r = n < 0 ? r >> -n : r << n;
    return S.rev ? -r : r;
}
static int32_t want_milli(void) { const float f = gl_ * brk * (1.f + wob_); return (int32_t)(f + (f < 0 ? -0.5f : 0.5f)); }
static int swaying(void) { return S.wob || (int32_t)gl_ != base_milli(); }
static void sway(float tu)
{
    const float to = (float)base_milli(), by = S.glide ? 1000.f * tu / ((float)GLIDE_MS[S.glide] * TU) : 1e9f; float x;
    gl_ = !T.rolling || (to - gl_ < by && gl_ - to < by) ? to : gl_ + (to > gl_ ? by : -by);   /* (to backwards it goes through a stop) */
    wph_ += tu * (0.1f + 0.059f * (float)S.wrate) / (1000.f * TU); if (wph_ >= 1.f) wph_ -= 1.f;
    x = wph_ * 2.f - 1.f; wob_ = S.wob && T.rolling ? 4.f * x * (1.f - (x < 0 ? -x : x)) * 0.0006f * (float)S.wob : 0;   /* six hundredths at most: a semitone */
}
int32_t tape_rate(void) { return sent_milli; }
void tape_boot(float sr)
{
    uint32_t i; uint8_t *p = (uint8_t *)&S;
    for (i = 0; i < sizeof S; i++) p[i] = 0;
    for (i = 0; i < sizeof heard_; i++) heard_[i] = 0;
    for (i = 0; i < C_COUNT; i++) pend[i] = 0;
    S.bpm = 90; S.snap = 1; S.in = 100; S.mon = 100;           /* ERASE 0: the first take can't replace anything */
    S.mark = MARK_LIVE; S.early = 0; S.halt = 3; S.wrate = 30;
    gl_ = 1000.f; wph_ = wob_ = 0; sp_last = ev_ = 0; s16_ = -1; ramp_at = 0; ramp_t = 0; T.chain = T.turns = 0; for (i = 0; i < 4; i++) out_is[i] = out_hi[i] = T.fired[i] = 0;
    T.link = LINK_OFF; T.rolling = T.rec = T.loop = T.marking = T.brake = T.wait = T.say = T.bar = 0; T.place = -1; T.at = T.a = T.b = 0; T.said = 0;
    rate = sr; frac = tick_f = bar_t = ext_iv = 0; brk = 1.f; bar_len = 1.f; sent_milli = 1000;
    cw_ = cr_ = dw = dr = un_n = un_at = un_t = pc = ext_left = ext_ms = link_t = ask_t = epoch = alive_t = back_t = 0;
    trim_on = 0; trim_t = 0; T.count = T.armed = T.left = T.tick = T.strong = 0; rec_by = rec_bars = over = count_v = 0; rec_tu = count_t = 0; beat_ = -1;
    un_key = ext_have = was_here = early_done = ask_out = miss = sync_t = 0; first.c = C_NONE;
    for (i = 0; i < 3; i++) sent_lv[i] = 255;
    wire_boot();
}

/* ---- UNDO: settings and places. It never touches the recording, and can't bring back what the tape has recorded over ---- */
static void change(int key)                                    /* before a change; one knob's turn is one step */
{
    if (key && key == un_key && un_t < 1000u * TU) { un_t = 0; return; }
    un[un_at] = S; un_at = (un_at + 1u) % NUNDO; if (un_n < NUNDO) un_n++;
    un_key = (uint8_t)key; un_t = 0;
}
static void undo(void) { if (!un_n) return; un_n--; un_at = (un_at + NUNDO - 1u) % NUNDO; S = un[un_at]; un_key = 0; }

/* ---- what W/ is told ---- */
static void moved(void) { epoch++; ask_out = 0; }              /* the head jumped: an answer on its way is about the old place */
static void read_back(void) { back_t = 120u * TU; back_epoch = epoch; }   /* W/'s own idea of the loop, once it has settled */
static void rec_off(void) { over = T.left = 0; rec_by = BY_HAND; if (T.rec) { T.rec = 0; wire_rec(0); } }
static void rec_on(void) { T.rec = 1; alive_t = 0; wire_rec(1); }
static void roll(int on) { if (on == T.rolling) return; if (!on) { rec_off(); T.brake = 0; } else ev_ |= T.loop && T.at - T.a < 20 * TU ? E_ROLL | E_LOOP : E_ROLL; T.rolling = (uint8_t)on; wire_play(on); if (on && !ext_left) { bar_t = 0; early_done = 0; } }
static int levels_set(void) { return sent_lv[LV_ERASE] == S.erase && sent_lv[LV_IN] == S.in && sent_lv[LV_MON] == S.mon && (swaying() || sent_milli == want_milli()); }
static void to_loop(int32_t a, int32_t b) { T.a = a; T.b = b; T.loop = 1; T.marking = 0; T.at = a; frac = 0; ev_ |= E_LOOP; moved(); read_back(); }
static void mark(void)
{
    const int32_t at = lim(T.at + (S.mark == MARK_LIVE && S.snap ? (int32_t)((float)S.early * TU * (float)sent_milli / 1000.f) : 0), 0, TAPE_END);
    int32_t a = T.a, b = at;
    if (T.loop) { T.loop = 0; wire_loop(0); moved(); return; }
    if (!T.marking) { T.a = at; T.marking = 1; if (S.mark == MARK_LIVE && !S.rev) wire_start(); return; }
    if (S.mark == MARK_LIVE && !S.rev && b - a >= SHORTEST) wire_end();
    else {                                                     /* put there: or marked while it ran backwards, so the ends are swapped */
        if (b < a) { b = a; a = at; }
        if (b - a < SHORTEST) { say(SAY_SHORT); return; }
        wire_place(a, b, T.rec);
    }
    to_loop(a, b);
}
static void scale(int up)
{
    int32_t len = T.b - T.a;
    if (!T.loop) { say(SAY_NO_LOOP); return; }
    if (up ? len > (TAPE_END - T.a) / 2 : len / 2 < SHORTEST) { say(SAY_SHORT); return; }
    wire_scale(up ? 2 : -2);
    T.b = T.a + (up ? len * 2 : len / 2);
    if (T.at >= T.b) T.at = T.a + (T.at - T.a) % (T.b - T.a);
    moved(); read_back();
}
static void go(int k, int chained)                             /* chained: its speed is no step for UNDO */
{
    const place_t *p = &S.p[k];
    if (!p->set) { say(SAY_EMPTY); return; }
    if (T.rec) { rec_off(); say(SAY_REC_ENDS); }
    if (S.semi != p->semi || S.rev != p->rev) { if (!chained) change(0); S.semi = p->semi; S.rev = p->rev; }
    wire_place(p->a, p->b, 0);
    if (p->b > p->a) to_loop(p->a, p->b); else { T.loop = T.marking = 0; T.at = p->a; frac = 0; moved(); }
    T.place = (int8_t)k; T.went++; ev_ |= E_GO;
}
/* ---- the chain: places one after another, each a number of times round (or bars, for one without a loop) ---- */
static int chain_from(int i)                                   /* the step at i or the next one that can play; -1: the end */
{
    int n;
    for (n = 0; n < S.cn; n++, i++) { if (i >= S.cn) { if (S.cend) return -1; i %= S.cn; } if (S.p[S.chain[i] & 7].set) return i; }
    return -1;
}
static void chain_go(int from)
{
    const int i = chain_from(from);
    if (i < 0) { T.chain = 0; if (from) { roll(0); say(SAY_CHAIN); } else say(SAY_EMPTY); return; }
    go(S.chain[i] & 7, 1); T.chain = (uint8_t)(i + 1); T.turns = (uint8_t)((S.chain[i] >> 3) + 1);
    if (from && !ext_left) { bar_t = 0; early_done = 0; beat_ = s16_ = -1; }   /* (the bar starts with it) */
}
static void chain_edit(int c, int k, int d)
{
    int i, p; const int s = d > 0 ? 1 : -1;
    if (!d || k > S.cn || k >= NCHAIN) return;
    if (c == C_CT) { if (k < S.cn) { change(216 + k); S.chain[k] = (uint8_t)((S.chain[k] & 7) | lim((S.chain[k] >> 3) + d, 0, 7) << 3); } return; }
    if (k == S.cn) {                                           /* a new one: the next place after the last step's */
        if (d < 0) return;
        for (i = 0, p = k ? (S.chain[k - 1] & 7) + 1 : 0; i < NPLACE && !S.p[p % NPLACE].set; i++) p++;
        if (i == NPLACE) { say(SAY_EMPTY); return; }
        change(200 + k); S.chain[k] = (uint8_t)(p % NPLACE); S.cn++; return;
    }
    for (p = (S.chain[k] & 7) + s; p >= 0 && p < NPLACE && !S.p[p].set; p += s) {}
    if (p >= NPLACE) return;
    change(200 + k);
    if (p >= 0) { S.chain[k] = (uint8_t)((S.chain[k] & ~7) | p); return; }
    for (i = k; i < S.cn - 1; i++) S.chain[i] = S.chain[i + 1];    /* below the first: the step goes */
    S.cn--;
    if (T.chain == k + 1) T.chain = 0; else if (T.chain > k + 1) T.chain--;
}
static void keep(int k)
{
    place_t *p = &S.p[k];
    change(0);
    p->set = 1; p->a = T.loop ? T.a : T.at; p->b = T.loop ? T.b : p->a; p->semi = S.semi; p->rev = S.rev; T.place = (int8_t)k;
}
static void along(int d)                                       /* one step of it: a loop's length, or a second */
{
    int32_t len = T.b - T.a;
    if (T.rec) { rec_off(); say(SAY_REC_ENDS); }
    if (!T.loop) { T.at = lim(T.at + d * SEC, 0, TAPE_END); wire_seek(d * SEC); moved(); return; }
    if (d < 0 ? T.a < len : T.b > TAPE_END - len) return;
    wire_next(d); T.a += d * len; T.b += d * len; T.at += d * len; moved(); read_back();
}
static void wind(int v)                                        /* minutes, out of any loop */
{
    const int32_t m = 60 * SEC, up = (TAPE_END - T.at) / m, down = T.at / m;
    if (T.rec) { rec_off(); say(SAY_REC_ENDS); }
    T.at = v > up ? TAPE_END : -v > down ? 0 : T.at + v * m;
    wire_place(T.at, 0, 0);
    T.loop = T.marking = 0; frac = 0; T.place = -1; moved();
}
static void zero(void)                                         /* to the start of the tape, out of any loop */
{
    if (T.rec) { rec_off(); say(SAY_REC_ENDS); }
    wire_place(0, 0, 0);
    T.loop = T.marking = 0; T.at = 0; frac = 0; T.place = -1; moved();
}
/* the loop's ends, moved while it plays. W/ can only mark where the head is, so the head goes to both and back: a skip you may hear.
 * So a knob's turn is told at most eight times a second. Never while it records */
static void trim(int c, int d)
{
    int32_t by, v;
    if (!T.loop) { say(SAY_NO_LOOP); return; }
    if (T.rec) { say(SAY_REC_ON); return; }
    by = S.snap ? (int32_t)(bar_len * .25f * (float)(base_milli() < 0 ? -base_milli() : base_milli()) / 1000.f) : 10 * TU;   /* a beat, as long as it is on the tape at this speed */
    if (by < 10 * TU) by = 10 * TU;
    for (; d; d += d < 0 ? 1 : -1) {                           /* (whole steps only: at a limit it stays on the beat) */
        v = (c == C_LA ? T.a : T.b) + (d < 0 ? -by : by);
        if (c == C_LA ? v < 0 || v > T.b - SHORTEST : v > TAPE_END || v < T.a + SHORTEST) { say(SAY_SHORT); break; }
        if (c == C_LA) T.a = v; else T.b = v;
        trim_on = 1;
    }
    if (trim_on) { back_t = 0; moved(); }
}
static int trim_sent(void)                                     /* 0: crow has no room yet */
{
    int32_t len = T.b - T.a, in;
    if (!trim_on) return 1;
    if (!wire_room(6)) return 0;
    in = (T.at - T.a) % len; if (in < 0) in += len;            /* the head stays where it is, or as far into the loop as it would be */
    T.at = T.a + in; frac = 0;
    wire_trim(T.a, T.b, T.at); trim_on = 0; trim_t = 0; moved(); read_back();
    return 1;
}
static int calls(int c) { return c == C_ZERO || c == C_WIND ? 4 : c == C_MARK || c == C_CHAIN ? 7 : c == C_GO ? 6 : c == C_REC || c == C_PLAY || c == C_ALONG ? 2 : 1; }
static int act(cmd_t *q)                                       /* 0: not yet */
{
    if (!trim_sent() || !wire_room(calls(q->c))) return 0;
    if (q->c == C_GO || q->c == C_MARK || q->c == C_ALONG || q->c == C_ZERO || q->c == C_WIND) T.chain = 0;   /* (your hand on the tape: the chain lets go) */
    switch (q->c) {
    case C_PLAY: roll(q->v ? q->v == 1 : !T.rolling); break;   /* (0 the other way; 1 roll, 2 stop: twice is once) */
    case C_REC:
        if (T.rec || q->v == REC_OUT) { rec_off(); break; }
        if (q->v == REC_LOOP && !T.loop) break;                /* (the loop went meanwhile) */
        if (!levels_set() || !wire_room(q->v == REC_LOOP && !T.rolling ? 7 : 2)) return 0;   /* (ERASE must have arrived before the tape is touched) */
        { const int bar = q->v == REC_BAR || (!T.rolling && !ext_left);
          if (q->v == REC_LOOP && !T.rolling) { wire_place(T.a, T.b, 0); to_loop(T.a, T.b); }
          roll(1); rec_on(); over = 0;
          rec_by = q->v == REC_LOOP ? BY_LOOP : !S.bars ? BY_HAND : bar ? BY_BARS : BY_TIME;
          rec_bars = T.left = q->v == REC_LOOP ? 0 : S.bars; rec_tu = (float)S.bars * bar_len; }
        break;
    case C_MARK: mark(); break;
    case C_REV: change(C_REV); S.rev ^= 1; break;
    case C_HALF: scale(0); break;
    case C_DOUBLE: scale(1); break;
    case C_GO: go(q->v, 0); break;
    case C_CHAIN: if (q->v) { if (T.chain) chain_go(T.chain); } else if (T.chain) T.chain = 0; else { chain_go(0); if (T.chain) roll(1); } break;
    case C_KEEP: keep(q->v); break;
    case C_ZERO: zero(); break;
    case C_WIND: wind(q->v); break;
    case C_ALONG: if (!T.loop) { along(q->v); break; } { int d = q->v < 0 ? -1 : 1; along(d); q->v = (int16_t)(q->v - d); return !q->v; }
    default: break;
    }
    return 1;
}
static void later(int c, int v)
{
    const int most = c != C_ALONG ? 180 : T.loop ? 4 : 120;     /* (a fast turn is one jump: only a loop goes a length at a time) */
    if ((c == C_ALONG || c == C_WIND) && dw != dr && due[(dw - 1u) & 15u].c == c) { cmd_t *q = &due[(dw - 1u) & 15u]; q->v = (int16_t)lim(q->v + v, -most, most); if (!q->v) dw--; return; }
    if (dw - dr < 16u) { due[dw & 15u].c = (uint8_t)c; due[dw & 15u].v = (int16_t)(c == C_ALONG || c == C_WIND ? lim(v, -most, most) : v); dw++; }
}
static void on_bar(int marks)                                  /* marks: only a live mark, sent EARLY */
{
    static const uint8_t ORDER[] = {C_GO, C_CHAIN, C_REV, C_MARK, C_HALF, C_DOUBLE, C_REC, C_PLAY};
    uint32_t i;
    if (!marks && T.rec && rec_by == BY_BARS) { if (rec_bars) rec_bars--; T.left = rec_bars; if (!rec_bars) over = 1; }
    if (!marks && T.chain && T.rolling && !T.loop && T.turns && !--T.turns) later(C_CHAIN, 1);
    for (i = 0; i < sizeof ORDER; i++) { const uint8_t c = ORDER[i]; if (pend[c] && (!marks || c == C_MARK)) { pend[c] = 0; later(c, c == C_REC && pendv[c] != REC_OUT ? REC_BAR : pendv[c]); } }
    T.wait = 0; for (i = 0; i < sizeof ORDER; i++) if (pend[ORDER[i]]) T.wait = ORDER[i];
}
static void click(int strong) { T.strong = (uint8_t)strong; T.tick++; }
/* REC with the tape stopped, or PUNCH on: the only ways to begin that don't wait for the bar in pend[] */
static void rec_ask(void)
{
    int v = REC_NOW;
    if (S.punch) {
        if (!T.loop) { say(SAY_NO_LOOP); return; }
        if (T.rolling) { T.armed = 1; return; }
        v = REC_LOOP;
    }
    if (S.cin && !T.rolling && !ext_left) { count_v = (uint8_t)(v == REC_LOOP ? v : REC_BAR); count_t = 0; T.count = (uint8_t)(S.cin * 4); click(1); return; }
    later(C_REC, v);
}
static void place_edit(int c, int v)
{
    const int k = (v >> 8) & 7, d = (v & 255) - 128; place_t *p = &S.p[k]; const int loop = p->b > p->a;
    if (!p->set) { say(SAY_EMPTY); return; }
    if (c == C_PB && !loop) { say(SAY_NO_LOOP); return; }
    change(c * 8 + k);
    if (c == C_PA) { int32_t by = lim(d * 10 * TU, -p->a, (loop ? p->b - SHORTEST : TAPE_END) - p->a); p->a += by; if (!loop) p->b = p->a; }
    else if (c == C_PB) p->b = lim(p->b + d * 10 * TU, p->a + SHORTEST, TAPE_END);
    else if (c == C_PS) p->semi = (int8_t)lim(p->semi + d, -24, 24);
    else p->rev = d > 0;
}
static int value(int c, int v)                                 /* the settings: they need no tape */
{
    uint8_t *p; int hi = 100, lo = 0;
    switch (c) {
    case C_SEMI: v = lim(v, -24, 24); if (v != S.semi) { change(c); S.semi = (int8_t)v; } return 1;
    case C_ERASE: p = &S.erase; break;
    case C_IN: p = &S.in; break;
    case C_MON: p = &S.mon; break;
    case C_BPM: p = &S.bpm; lo = 30; hi = 240; break;
    case C_SNAP: p = &S.snap; hi = 1; break;
    case C_HOW: p = &S.mark; hi = 1; break;
    case C_EARLY: p = &S.early; hi = 60; break;
    case C_BARS: p = &S.bars; hi = 32; break;
    case C_CIN: p = &S.cin; hi = 2; break;
    case C_CLICK: p = &S.click; hi = CLICK_ALL; break;
    case C_PUNCH: p = &S.punch; hi = 1; if (!v) T.armed = 0; break;
    case C_CE: p = &S.cend; hi = 1; break;
    case C_GLIDE: p = &S.glide; hi = 9; break;
    case C_HALT: p = &S.halt; hi = 9; break;
    case C_WOB: p = &S.wob; break;
    case C_WRATE: p = &S.wrate; break;
    case C_OUT: p = &S.out[(v >> 8) & 3]; v = *p + (v & 255) - 128; hi = OUT_N - 1; break;
    case C_NAME: { place_t *q = &S.p[(v >> 8) & 7]; const int d = (v & 255) - 128; if (!q->set) { say(SAY_EMPTY); return 1; } change(232 + ((v >> 8) & 7)); q->name = (uint8_t)lim(q->name + d, 0, NNAMES - 1); return 1; }
    case C_CP: case C_CT: chain_edit(c, (v >> 8) & 15, (v & 255) - 128); return 1;
    case C_PA: case C_PB: case C_PS: case C_PR: place_edit(c, v); return 1;
    case C_UNDO: undo(); return 1;
    default: return 0;
    }
    v = lim(v, lo, hi); if (v != *p) { change(c); *p = (uint8_t)v; }
    return 1;
}
static void lost(int why)                                      /* no crow, or no tape: nothing rolls that we know of */
{
    uint32_t i;
    T.rolling = T.rec = T.loop = T.marking = T.wait = T.count = T.armed = T.left = T.chain = T.brake = 0; over = 0; rec_by = BY_HAND; dr = dw; first.c = C_NONE; ask_out = miss = trim_on = 0; back_t = 0;
    for (i = 0; i < C_COUNT; i++) pend[i] = 0;
    for (i = 0; i < 3; i++) sent_lv[i] = 255;
    say(why);
}
static void take(int c, int v)
{
    if (c <= C_NONE || c >= C_COUNT || value(c, v)) return;
    if (c == C_STOP) { uint32_t i; for (i = 0; i < C_COUNT; i++) pend[i] = 0; T.wait = T.count = T.armed = 0; dr = dw; first.c = C_NONE; if (T.link == LINK_TAPE && T.rolling) later(C_PLAY, 2); return; }
    if (c == C_BRAKE) { if (v || T.brake != 2) T.brake = (uint8_t)(T.rolling ? v : 0); return; }
    if ((c == C_GO || c == C_KEEP) && (v < 0 || v >= NPLACE)) return;
    if (c == C_ALONG && !v) return;
    if (!crow_here) { say(SAY_NO_CROW); return; }
    if (c == C_LA || c == C_LB) { trim(c, lim(v, -32, 32)); return; }
    if (T.link == LINK_ASKING) { if (c == first.c) first.c = C_NONE; return; }   /* (pressed again: never mind) */
    if (T.link != LINK_TAPE) { if (T.link == LINK_NONE) wire_again(0); tried = 0; T.link = LINK_ASKING; link_t = 0; ask_out = 0; miss = 0; first.c = (uint8_t)c; first.v = (int16_t)v; return; }
    if (T.count && (c == C_REC || c == C_PLAY)) { T.count = 0; return; }   /* (never mind) */
    if (c == C_REC) {
        if (T.armed) { T.armed = 0; return; }
        v = T.rec ? REC_OUT : REC_NOW;
        if (!T.rec && !pend[c] && (S.punch || (!T.rolling && !ext_left))) { rec_ask(); return; }
    }
    if (S.snap && (T.rolling || ext_left) && c != C_KEEP && c != C_ALONG && c != C_WIND && c != C_ZERO && !pend[c] && !(c == C_MARK && T.loop) && !(c == C_CHAIN && T.chain)) {
        pend[c] = 1; pendv[c] = (int16_t)v; T.wait = (uint8_t)c; return;
    }
    if (c == C_GO && pend[c] && pendv[c] != v) { pendv[c] = (int16_t)v; return; }   /* another place: still at the bar */
    if (pend[c]) { pend[c] = 0; T.wait = 0; }
    later(c, v);
}

/* ---- what W/ says ---- */
void tape_answer(int what, int32_t v)
{
    int32_t e, len = T.b - T.a, mid;
    if (what != A_AT) {
        if (!T.loop || back_epoch != epoch) return;
        if (what == A_START && v < T.b) T.a = v; else if (what == A_END && v > T.a) T.b = v;
        return;
    }
    miss = 0; if (!ask_out) return;
    ask_out = 0;
    if (T.link == LINK_ASKING) { T.link = LINK_TAPE; T.at = lim(v, 0, TAPE_END); frac = 0; if (first.c == C_REC) rec_ask(); else if (first.c) later(first.c, first.v); first.c = C_NONE; return; }
    if (ask_epoch != epoch) return;
    mid = ask_at + (T.at - ask_at) / 2;
    if (T.loop && (sent_milli > 0 ? T.at < ask_at : T.at > ask_at)) return;   /* (the loop went round meanwhile: the next one) */
    e = v - mid;
    if (T.loop && len > 0) { if (e > len / 2) e -= len; else if (e < -len / 2) e += len; }
    T.at = lim(T.at + (e > 60 * TU || e < -60 * TU ? e : e / 4), 0, TAPE_END);
}
static void link(uint32_t tu)
{
    if (T.link != LINK_ASKING && T.link != LINK_TAPE) return;
    if (T.link == LINK_ASKING) {
        if (!wire_setup()) return;
        link_t += tu;
        if (link_t > 1500u * TU && !tried) { tried = 1; link_t = 0; ask_out = 0; wire_again(1); return; }   /* its other address, then */
        if (link_t > 1500u * TU) { wire_again(1); T.link = LINK_NONE; lost(SAY_NO_TAPE); return; }
    }
    ask_t += tu;
    /* a real ii line hangs for a second or more now and then, and W/ plays on: so eight seconds of patience, asking slowly (crow holds
     * 16 calls). Not while it records: then under two, and the recording ends */
    if (ask_out && ask_t > 400u * TU) { ask_out = 0; if (T.link == LINK_TAPE && ++miss >= (T.rec ? 4u : 10u)) { wire_rec(0); T.link = LINK_NONE; lost(SAY_NO_TAPE); return; } }
    if (!ask_out && ask_t > (miss < 4u && (T.rolling || T.link == LINK_ASKING) ? 250u : 1000u) * TU && wire_room(T.link == LINK_ASKING ? 1 : RESERVE + 1)) { wire_ask(A_AT); ask_out = 1; ask_t = 0; ask_at = T.at; ask_epoch = epoch; }
    if (back_t) { if (back_t > tu) back_t -= tu; else if (!wire_room(RESERVE + 2)) back_t = tu; else { back_t = 0; if (T.loop && back_epoch == epoch) { wire_ask(A_START); wire_ask(A_END); } } }
    if (T.rec) { alive_t += tu; if (alive_t > 500u * TU) { alive_t = 0; wire_alive(); } }
    if (T.link == LINK_TAPE && ++sync_t >= 28u) {              /* every 20 ms or so, one thing that has changed: a knob's turn is not a flood */
        const uint8_t w[3] = {S.erase, S.in, S.mon}; const int32_t m = want_milli(); int i;
        sync_t = 0;
        if (!wire_room(RESERVE + 1) && !(dr != dw && wire_room(1))) return;
        { const int32_t by = m > sent_milli ? m - sent_milli : sent_milli - m; const int go_ = by > (S.wob && T.rolling && m ? 1 : 0);   /* by turns with the levels: a wobble must not keep ERASE waiting */
          if (go_ && !sp_last) { wire_speed(m); sent_milli = m; sp_last = 1; return; }
          for (i = 0; i < 3; i++) if (w[i] != sent_lv[i]) { wire_level(i, w[i]); sent_lv[i] = w[i]; sp_last = 0; return; }
          sp_last = 0; if (go_) { wire_speed(m); sent_milli = m; } }
    }
}

/* ---- the clock: a bar is four quarters, Ferric's own or MIDI clock's while it comes ---- */
void tape_pulse_in(uint32_t ms)
{
    uint32_t d = ms - ext_ms;
    if (ext_have && d && d < 300u) ext_iv = ext_iv > 0 ? ext_iv + ((float)d - ext_iv) * 0.1f : (float)d; else ext_iv = 0;
    ext_have = 1; ext_ms = ms;
    if (!ext_left) pc = 95;
    ext_left = 500u * TU;
    if (ext_iv > 0) bar_len = ext_iv * 96.f * TU;
    if (++pc >= 96u) { pc = 0; on_bar(0); early_done = 0; }
    bar_t = bar_len / 96.f * (float)pc;
}
/* a machine's Start rolls the tape and its Stop stops it, once the tape is in use. Neither ever records */
void tape_start_in(int rewind) { if (rewind) pc = 95; if (T.link == LINK_TAPE && !T.rolling) later(C_PLAY, 1); }
void tape_stop_in(void) { if (T.link == LINK_TAPE && T.rolling) later(C_PLAY, 2); }
static void clock(float tu)
{
    if (ext_left) { ext_left = ext_left > (uint32_t)tu ? ext_left - (uint32_t)tu : 0; if (!ext_left) { ext_have = 0; bar_t = 0; } }
    else bar_len = 240000.f * TU / (float)(S.bpm ? S.bpm : 90);
    if (T.count) {                                             /* the count-in: the tape is still */
        int left;
        if (T.rolling || ext_left) { T.count = 0; return; }    /* (something else rolled it: never mind) */
        count_t += tu; left = S.cin * 4 - (int)(count_t * 4.f / bar_len); beat_ = s16_ = -1;
        for (bar_t = count_t; bar_t >= bar_len;) bar_t -= bar_len;
        if (left <= 0) { T.count = 0; bar_t = 0; later(C_REC, count_v); }
        else if (left != T.count) { T.count = (uint8_t)left; click(!(left & 3)); }
        return;
    }
    if (!T.rolling && !ext_left) { bar_t = 0; early_done = 0; beat_ = s16_ = -1; if (T.wait) on_bar(0); return; }
    bar_t += tu;
    if (S.early && S.mark == MARK_LIVE && !early_done && bar_len - bar_t <= (float)S.early * TU) { early_done = 1; on_bar(1); }
    if (!ext_left && bar_t >= bar_len) { bar_t -= bar_len; early_done = 0; on_bar(0); }
    { const int b = ext_left ? (int)(pc / 24u) : (int)lim((int32_t)(bar_t * 4.f / bar_len), 0, 3);
      if (!T.rolling) beat_ = -1; else if (b != beat_) { beat_ = b; if (S.click == CLICK_ALL || (S.click == CLICK_PLAY && !T.rec)) click(!b); } }
}
/* ---- crow's four outputs: only while the tape is in use, and never an ii call ---- */
static void outs(uint32_t t)
{
    static const uint8_t ON[OUT_N] = {0, E_BEAT, E_8, E_16, E_BAR, E_LOOP, E_GO, 0, 0, 0};
    const int32_t v = sent_milli < 0 ? -sent_milli : sent_milli; int i, again;
    if (T.rolling) {
        const int s = ext_left ? (int)(pc / 6u) : (int)lim((int32_t)(bar_t * 16.f / bar_len), 0, 15);
        if (s != s16_) { s16_ = s; ev_ |= (uint8_t)(E_16 | (s & 1 ? 0 : E_8) | (s & 3 ? 0 : E_BEAT) | (s ? 0 : E_BAR)); }
    }
    ramp_t += ramp_t < 1u << 30 ? t : 0;
    if (T.link != LINK_TAPE) { for (i = 0; i < 4; i++) { if (out_hi[i] && crow_here && wire_room(0)) wire_gate(i, 0); out_hi[i] = 0; out_is[i] = OUT_OFF; } ev_ = 0; return; }   /* (crow made ready again: crow.reset()) */
    if (!wire_room(0)) return;
    for (i = 0; i < 4; i++) if (S.out[i] != out_is[i]) { wire_out(i); out_is[i] = S.out[i]; out_hi[i] = 0; ev_ |= E_ROLL; return; }
    again = (ev_ & (E_LOOP | E_ROLL)) || ((sent_milli - ramp_at > 20 || ramp_at - sent_milli > 20) && ramp_t > 100u * TU);
    for (i = 0; i < 4; i++) {
        const int m = out_is[i], on = m == OUT_PLAY ? T.rolling : m == OUT_REC ? T.rec : m == OUT_RAMP ? T.rolling && T.loop && v : 0;
        if (T.rolling && (ev_ & ON[m])) { wire_pulse(i); T.fired[i]++; }
        if (m == OUT_RAMP && on && (again || !out_hi[i])) {    /* from where the head is in the loop to its end */
            const int32_t len = T.b - T.a, in = lim(T.at - T.a, 0, len), left = sent_milli < 0 ? in : len - in;
            wire_ramp(i, (int32_t)((float)in * 5000.f / (float)len), sent_milli < 0 ? 0 : 5000, (uint32_t)((float)left / TU * 1000.f / (float)v)); out_hi[i] = 1; T.fired[i]++;
        } else if (on != out_hi[i]) { wire_gate(i, m == OUT_RAMP ? 0 : on); out_hi[i] = (uint8_t)on; T.fired[i]++; }
    }
    if (again) { ramp_at = sent_milli; ramp_t = 0; }
    ev_ = 0;
}
void tape_block(uint32_t n)
{
    const float tu = (float)n * (1000.f * TU) / rate; uint32_t t; int32_t i; int round = 0, leaves;
    tick_f += tu; t = (uint32_t)tick_f; tick_f -= (float)t;
    if (was_here && !crow_here) { T.link = LINK_OFF; lost(SAY_NO_CROW); }
    was_here = crow_here;
    un_t += un_t < 1u << 30 ? t : 0;
    if (T.rolling) {                                           /* the head */
        frac += tu * (float)sent_milli / 1000.f; i = (int32_t)frac; frac -= (float)i;
        if (T.rec) { int32_t s = lim(T.at / SEC, 0, TAPE_S - 1); heard_[s >> 3] |= (uint8_t)(1u << (s & 7)); }
        i += T.at;
        if (T.loop) { if (i >= T.b && sent_milli > 0) { i = T.a + (i - T.b); round = 1; } else if (i < T.a && sent_milli < 0) { i = T.b - (T.a - i); round = 1; } }
        T.at = lim(i, 0, TAPE_END);
    }
    if (T.armed && (!T.loop || !T.rolling)) T.armed = 0;
    if (round) ev_ |= E_LOOP;
    leaves = round && T.chain && T.turns && !--T.turns; if (leaves) later(C_CHAIN, 1);
    if (round && T.armed && !leaves) { T.armed = 0; later(C_REC, REC_LOOP); }   /* PUNCH: in at the loop's start, out as it comes round, or if the loop goes */
    else if (T.rec && rec_by == BY_LOOP && (round || !T.loop)) over = 1;
    if (T.rec && rec_by == BY_TIME) { rec_tu -= tu; T.left = (uint8_t)(1 + (int)(rec_tu > 0 ? rec_tu / bar_len : 0)); if (rec_tu <= 0) over = 1; }
    brk += T.brake ? -tu / ((float)HALT_MS[S.halt] * TU) : tu / ((float)HALT_MS[S.halt] * .5f * TU); if (brk < 0) brk = 0; if (brk > 1.f || !T.rolling) brk = 1.f;
    if (T.brake == 2 && brk <= 0) later(C_PLAY, 2), T.brake = 1;   /* (held there till it has stopped) */
    sway(tu);
    while (cr_ != cw_) { const int c = cq_[cr_ & 15u].c, v = cq_[cr_ & 15u].v; FE_PUBLISH(); cr_++; take(c, v); }
    clock(tu); T.bar = (uint8_t)lim((int32_t)(bar_t * 256.f / bar_len), 0, 255);
    wire_tick(t);
    if (over && wire_room(1)) { rec_off(); say(SAY_DONE); }     /* before what comes next: its length has run */
    while (dr != dw && T.link == LINK_TAPE && act(&due[dr & 15u])) dr++;
    outs(t);
    trim_t += trim_t < 1u << 30 ? t : 0; if (trim_on && T.link == LINK_TAPE && trim_t > 125u * TU) trim_sent();
    link(t);
}
