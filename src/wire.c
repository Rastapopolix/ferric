/* SPDX-License-Identifier: GPL-3.0-only
 * What Ferric says to a monome crow, and what it hears back. The queue is Carpincho's and Insular's, after Soft Wax's sw_crow.c
 * (Theo Dainis, GPL-3.0): short Lua lines, each ending in a newline. crow keeps 256 bytes until it reads them and about 16 ii
 * calls until they are sent, so both are rationed here.
 * The line that would wipe a tape is not in this program: tests/safe_test.py. */
#include "ferric.h"
#include "wires.c"
#ifndef FE_POOL
#define FE_POOL
#endif
#ifndef FE_PUBLISH
#define FE_PUBLISH() __asm__ volatile("" ::: "memory")
#endif
#define CQ 1024u
#define II_MAX 12
static char cq[CQ] FE_POOL;
static volatile uint32_t cqw, cqr;
static int32_t ii_left, ii_t;
static uint32_t set_at, set_t_; static uint8_t second_;        /* second_: W/ is spoken to at its second ii address */
static char ln_[48]; static uint32_t lnn;
static volatile struct { int32_t v; uint8_t what; } an_[8]; static volatile uint32_t anw, anr;

void wire_boot(void) { cqw = cqr = 0; ii_left = II_MAX; ii_t = 0; set_at = set_t_ = second_ = 0; lnn = 0; anw = anr = 0; }
int wire_wants(void) { return cqw != cqr; }
uint32_t wire_take(uint8_t *b, uint32_t max)                   /* whole lines, as many as fit; a long one in pieces */
{
    uint32_t r = cqr, w = cqw, n = 0, end = 0;
    FE_PUBLISH();
    while (r + n != w && n < max) { char c = cq[(r + n) & (CQ - 1u)]; b[n++] = (uint8_t)c; if (c == '\n') end = n; }
    if (!end && n == max) end = n;
    cqr = r + end;
    return end;
}
static char *s_(char *d, const char *s) { while (*s) *d++ = *s++; return d; }
static char *u_(char *d, uint32_t v) { char t[10]; int n = 0; do t[n++] = (char)('0' + v % 10u); while (v /= 10u); while (n) *d++ = t[--n]; return d; }
static char *v_(char *d, int32_t mv)                           /* thousandths: "-1.25", "5", "0.083" */
{
    uint32_t a = (uint32_t)(mv < 0 ? -mv : mv), f = a % 1000u;
    if (mv < 0) *d++ = '-';
    d = u_(d, a / 1000u);
    if (f) { *d++ = '.'; *d++ = (char)('0' + f / 100u); if (f % 100u) { *d++ = (char)('0' + f / 10u % 10u); if (f % 10u) *d++ = (char)('0' + f % 10u); } }
    return d;
}
static int32_t ms_(int32_t tu) { return tu < 0 ? -((-tu + TU / 2) / TU) : (tu + TU / 2) / TU; }
static void line_(const char *b, char *e, int calls)
{
    uint32_t n, i;
    *e++ = '\n'; n = (uint32_t)(e - b);
    if (b[0] != 'o') mon_line(mon_out, b, n);                  /* (not the outputs': they would hide the rest) */
    if (CQ - (cqw - cqr) < n) return;                          /* (never, for who asked wire_room first) */
    for (i = 0; i < n; i++) cq[(cqw + i) & (CQ - 1u)] = b[i];
    FE_PUBLISH();
    cqw += n; ii_left -= calls;
}
int wire_room(int calls) { return ii_left >= calls && cqw - cqr < 256u; }
void wire_tick(uint32_t tu)
{
    ii_t += (int32_t)tu; while (ii_t >= 5 * TU) { ii_t -= 5 * TU; if (ii_left < II_MAX) ii_left++; }
    if (set_t_) set_t_ = set_t_ > tu ? set_t_ - tu : 0;
    if (!crow_here) { set_at = 0; cqr = cqw; ii_left = II_MAX; }
    while (anr != anw) { uint8_t w = an_[anr & 7u].what; int32_t v = an_[anr & 7u].v; FE_PUBLISH(); anr++; tape_answer(w, v); }
}
void wire_again(int other) { set_at = 0; if (other) second_ ^= 1u; }
/* crow made ready. Its own script stops until its next power-on. fw is the watchdog: if Ferric falls silent while it records (the
 * cable out, the FM-1 off), crow ends the recording by itself two seconds later. An answer is printed to the millisecond:
 * Lua's own way of writing a number would round late places on the tape to a hundredth. Never two ^ together in a line to crow: it takes ^^ and a
 * letter anywhere in a packet for a command of its own (^^f: forget the user's script, load First). \94 is Lua's ^ */
int wire_setup(void)
{
    static const char *const L[] = {
        "crow.reset()",
        "ii.pullup(true) w=ii.wtape",
        "w=w[1]",                                              /* its address: crow keeps the last one, so always said. A crow too old for it keeps w as it is */
        "w.event=function(e,v) print(string.format('^\\94fe(%s,%.3f)',e.name,v)) end",
        "fw=metro.init{event=function() w.record(0) end,time=2,count=1}",
        "w.record(0) w.play(0) w.loop_active(0) w.echo_mode(0)"};
    char b[96];
    if (set_at >= sizeof L / sizeof *L) return 1;
    if (set_t_ || !wire_room(4)) return 0;
    line_(b, s_(b, set_at == 2u && second_ ? "w=w[2]" : L[set_at]), set_at == 5u ? 4 : 0);
    set_at++; set_t_ = 20 * TU;                                /* (a line at a time: crow's 256 bytes) */
    return 0;
}
void wire_ask(int what) { static const char *const W[] = {"timestamp", "loop_start", "loop_end"}; char b[40]; line_(b, s_(s_(s_(b, "w.get('"), W[what]), "')"), 1); }
void wire_speed(int32_t milli) { char b[40]; line_(b, s_(v_(s_(b, "w.speed("), milli), ",1)"), 1); }
void wire_level(int which, int pc)
{
    static const char *const W[] = {"erase_strength", "rec_level", "monitor_level"};
    char b[48]; line_(b, s_(v_(s_(s_(s_(b, "w."), W[which]), "("), pc * 10), ")"), 1);
}
void wire_play(int on) { char b[24]; line_(b, s_(b, on ? "w.play(1)" : "w.play(0)"), 1); }
void wire_rec(int on) { char b[40]; line_(b, s_(b, on ? "fw:start() w.record(1)" : "w.record(0) fw:stop()"), 1); }
void wire_alive(void) { char b[24]; line_(b, s_(b, "fw:start()"), 0); }
void wire_start(void) { char b[24]; line_(b, s_(b, "w.loop_start()"), 1); }
void wire_end(void) { char b[24]; line_(b, s_(b, "w.loop_end()"), 1); }
void wire_loop(int on) { char b[32]; line_(b, s_(b, on ? "w.loop_active(1)" : "w.loop_active(0)"), 1); }
void wire_scale(int by) { char b[32]; line_(b, s_(v_(s_(b, "w.loop_scale("), by * 1000), ")"), 1); }
void wire_next(int d) { char b[32]; line_(b, s_(v_(s_(b, "w.loop_next("), d * 1000), ")"), 1); }
void wire_seek(int32_t tu) { char b[32]; line_(b, s_(v_(s_(b, "w.seek("), ms_(tu)), ")"), 1); }
/* never while W/ records: the head jumps, and would record where it lands. The loop off first, or a jump out of it may be pulled back */
void wire_place(int32_t a, int32_t b_, int rec)
{
    char b[160], *d = b;
    if (rec) d = s_(d, "w.record(0) ");
    d = s_(v_(s_(d, "w.loop_active(0) w.timestamp("), ms_(a)), ")");
    if (b_ > a) d = s_(v_(s_(d, " w.loop_start() w.timestamp("), ms_(b_)), ") w.loop_end()");
    if (rec) d = s_(d, " w.record(1)");
    line_(b, d, (rec ? 2 : 0) + (b_ > a ? 5 : 2));
}
void wire_trim(int32_t a, int32_t b_, int32_t at)
{
    char b[160], *d = s_(v_(s_(b, "w.loop_active(0) w.timestamp("), ms_(a)), ") w.loop_start() w.timestamp(");
    d = s_(v_(d, ms_(b_)), ") w.loop_end() w.timestamp(");
    line_(b, s_(v_(d, ms_(at)), ")"), 6);
}
static char *o_(char *d, int i) { d = s_(d, "output["); *d++ = (char)('1' + i); *d++ = ']'; return d; }
void wire_out(int i) { char b[96], *d = s_(o_(b, i), ".slew=0 "); d = s_(o_(d, i), ".volts=0 "); line_(b, s_(o_(d, i), ".action=pulse(0.01,5)"), 0); }   /* (.volts= is an action too, so the pulse is said last) */
void wire_pulse(int i) { char b[24]; line_(b, s_(o_(b, i), "()"), 0); }
void wire_gate(int i, int on) { char b[32]; line_(b, s_(o_(b, i), on ? ".volts=5" : ".volts=0"), 0); }
void wire_ramp(int i, int32_t from, int32_t to, uint32_t ms)
{
    char b[64], *d = s_(v_(s_(o_(b, i), "{to("), from), ",0),to(");
    d = v_(d, to); *d++ = ','; line_(b, s_(v_(d, (int32_t)ms), ")}"), 0);
}
/* crow's text as it comes: ^^fe(timestamp,12.345) */
static void heard(void)
{
    static const char *const W[] = {"timestamp,", "loop_start,", "loop_end,"};
    uint32_t i, k, w; int32_t s = 0, m = 0, f = 100; int neg = 0;
    if (lnn < 6u || ln_[0] != '^' || ln_[1] != '^' || ln_[2] != 'f' || ln_[3] != 'e' || ln_[4] != '(') return;
    ln_[lnn] = 0;
    for (w = 0; w < 3u; w++) {
        for (k = 0; W[w][k] && ln_[5 + k] == W[w][k]; k++) {}
        if (!W[w][k]) break;
    }
    if (w == 3u) return;
    i = 5 + k;
    if (ln_[i] == '-') { neg = 1; i++; }
    if (ln_[i] < '0' || ln_[i] > '9') return;                  /* (nan, inf) */
    for (; ln_[i] >= '0' && ln_[i] <= '9' && s < 100000; i++) s = s * 10 + ln_[i] - '0';
    if (ln_[i] == '.') for (i++; ln_[i] >= '0' && ln_[i] <= '9'; i++) { m += (ln_[i] - '0') * f; f /= 10; }
    if (ln_[i] != ')' || s > TAPE_S + 60 || anw - anr >= 8u) return;
    s = (s * 1000 + m) * TU;
    an_[anw & 7u].what = (uint8_t)w; an_[anw & 7u].v = neg ? -s : s;
    FE_PUBLISH(); anw++;
}
void wire_in(const uint8_t *b, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        char c = (char)b[i];
        if (c == '\n' || c == '\r') { if (lnn && lnn < sizeof ln_) mon_line(mon_in, (const char *)ln_, lnn); if (lnn < sizeof ln_) heard(); lnn = 0; }
        else if (lnn < sizeof ln_ - 1u) ln_[lnn++] = c; else lnn = sizeof ln_;
    }
}
