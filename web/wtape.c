/* SPDX-License-Identifier: GPL-3.0-only */
#include "wtape.h"
#include <stddef.h>
double strtod(const char *, char **); double fmod(double, double);
void *memset(void *, int, size_t), *memcpy(void *, const void *, size_t), *memmove(void *, const void *, size_t);
int strcmp(const char *, const char *), strncmp(const char *, const char *, size_t); size_t strlen(const char *);
char *strcpy(char *, const char *), *strncpy(char *, const char *, size_t), *strstr(const char *, const char *);   /* (web/mini.c in the browser) */
/* its rate (WT_SR) and where its tape lives (WT_MEM) are the host's: the browser and the tests run at 44100; Andamento,
 * which has no crow and plays Ferric with this as its tape, at 48000 with the tape in its SDRAM */
#ifndef WT_SR
#define WT_SR 44100
#endif
#ifndef WT_MEM
#define WT_MEM
#endif
#define SR WT_SR
#define NT ((uint32_t)WT_SECS * SR)
#define NQ 256
wtape_t W;
static int16_t tape[NT] WT_MEM;
static char ln[400]; static uint32_t nln;
static char say_[2048]; static uint32_t nsay;
typedef struct { double t; char f[24]; double v[2]; int to; } call_t;
static call_t q[NQ]; static uint32_t qw, qr; static double now, last_t; static uint32_t seed;

void wt_boot(void)
{
    memset(&W, 0, sizeof W); memset(tape, 0, sizeof tape); nln = nsay = qw = qr = 0; now = last_t = 0; seed = 1;
    W.speed = 1; W.scale = 1; W.tape = W.plugged = 1; W.erase = 1; W.in = 1; W.mon = 1; W.late = 0.001; W.clock = 1; W.addr = W.sel = 1;
}
static double rnd(void) { seed = seed * 1103515245u + 12345u; return (double)(seed >> 16 & 0x7fff) / 32768.; }
static int said(char *b, const char *n, double v)             /* as crow's string.format('^^fe(%s,%.3f)') */
{
    char *d = b, t[12]; const char *s; uint32_t m, i; int k = 0;
    for (s = "^^fe("; *s;) *d++ = *s++;
    for (s = n; *s;) *d++ = *s++;
    *d++ = ','; if (v < 0) { *d++ = '-'; v = -v; }
    m = (uint32_t)(v * 1000 + 0.5); i = m / 1000; m %= 1000;
    do t[k++] = (char)('0' + i % 10); while (i /= 10);
    while (k) *d++ = t[--k];
    *d++ = '.'; *d++ = (char)('0' + m / 100); *d++ = (char)('0' + m / 10 % 10); *d++ = (char)('0' + m % 10);
    for (s = ")\n\r"; *s;) *d++ = *s++;
    return (int)(d - b);
}
static void tell(const char *n, double v) { char b[64]; if (!W.event) return; int k = said(b, n, (double)(float)v); if (nsay + (uint32_t)k < sizeof say_) { memcpy(say_ + nsay, b, (size_t)k); nsay += (uint32_t)k; } }
static void put(const char *f, double a, double b)             /* an ii call, on its way to W/: in order, whatever the jitter */
{
    call_t *c;
    if (qw - qr >= 16) { W.unknown++; return; }                /* (crow drops it: Ferric must never let it come to this) */
    c = &q[qw++ % NQ]; strncpy(c->f, f, 23); c->f[23] = 0; c->v[0] = a; c->v[1] = b; c->to = W.sel;
    c->t = now + W.late + W.jitter * rnd(); if (c->t < last_t) c->t = last_t; last_t = c->t;
    if ((int)(qw - qr) > W.ii_most) W.ii_most = (int)(qw - qr);
}
static void do_(const call_t *c)
{
    const char *f = c->f; const double v = c->v[0];
    double len0 = W.scale > 0 ? (W.b - W.a) / W.scale : 0;
    if (!W.tape || c->to != W.addr) return;
    if (!strcmp(f, "record")) W.rec = v != 0;
    else if (!strcmp(f, "play")) W.play = v != 0;
    else if (!strcmp(f, "speed")) W.speed = c->v[1] != 0 ? v / c->v[1] : 0;
    else if (!strcmp(f, "erase_strength")) W.erase = (float)v;
    else if (!strcmp(f, "rec_level")) W.in = (float)v;
    else if (!strcmp(f, "monitor_level")) W.mon = (float)v;
    else if (!strcmp(f, "echo_mode")) {}
    else if (!strcmp(f, "loop_start")) W.a = W.at;
    else if (!strcmp(f, "loop_end")) { W.b = W.at; W.scale = 1; W.at = W.a; W.loop = 1; }
    else if (!strcmp(f, "loop_active")) W.loop = v != 0;
    else if (!strcmp(f, "loop_scale")) { double k = v > 0 ? v : v < 0 ? -1 / v : 1; W.scale = v == 0 ? 1 : W.scale_abs ? k : W.scale * k; W.b = W.a + len0 * W.scale; if (W.at > W.b) W.at = W.a + fmod(W.at - W.a, W.b - W.a); }
    else if (!strcmp(f, "loop_next")) { double l = W.b - W.a; if (v == 0) W.at = W.a; else { l *= v < 0 ? -1 : 1; W.a += l; W.b += l; W.at += l; } }
    else if (!strcmp(f, "timestamp")) W.at = v;
    else if (!strcmp(f, "seek")) W.at += v;
    else if (!strcmp(f, "?timestamp")) tell("timestamp", W.at);
    else if (!strcmp(f, "?loop_start")) tell("loop_start", W.a);
    else if (!strcmp(f, "?loop_end")) tell("loop_end", W.b);
    if (W.at < 0) W.at = 0;
    if (W.at > WT_SECS) W.at = WT_SECS;
}
static void lua(char *s)                                       /* one line: only the words Ferric uses, or it is counted as unknown */
{
    char *p = s;
    if (strstr(s, "clear_tape")) { W.cleared = 1; return; }
    if (W.lose > 0) { W.lose--; return; }
    if (!strcmp(s, "w=w[1]") || !strcmp(s, "w=w[2]")) { if (W.w) W.sel = s[4] - '0'; return; }   /* (crow keeps it, over crow.reset() too) */
    if (!strcmp(s, "crow.reset()")) { W.resets++; W.fw = 0; return; }
    if (!strncmp(s, "ii.pullup", 9)) { W.w = 1; return; }
    if (!strncmp(s, "w.event=", 8)) { W.event = W.w; return; }
    if (!strncmp(s, "output[", 7)) {
        const int i = s[7] - '1'; char *e; if (i < 0 || i > 3 || s[8] != ']') { W.unknown++; return; }
        if (strstr(s, ".action=pulse(")) { W.o_set[i]++; W.o_v[i] = 0; }
        else if (!strcmp(s + 9, "()")) W.o_pulse[i]++;
        else if (!strncmp(s + 9, ".volts=", 7)) W.o_v[i] = strtod(s + 16, &e);
        else if (!strncmp(s + 9, "{to(", 4) && (p = strstr(s, ",0),to("))) { W.o_ramp[i]++; W.o_from[i] = strtod(s + 13, &e); W.o_v[i] = strtod(p + 7, &e); W.o_s[i] = strtod(e + 1, &e); if (strcmp(e, ")}")) W.unknown++; }
        else W.unknown++;
        return;
    }
    if (!strncmp(s, "fw=metro.init", 13)) return;
    while (*p) {
        char f[24]; int k = 0; double a[2] = {0, 1}; char *e;
        while (*p == ' ') p++;
        if (!*p) break;
        if (!strncmp(p, "fw:start()", 10)) { W.fw = 2; p += 10; continue; }
        if (!strncmp(p, "fw:stop()", 9)) { W.fw = 0; p += 9; continue; }
        if (strncmp(p, "w.", 2)) { W.unknown++; return; }
        if (!W.w) return;                                      /* (w is nil) */
        for (p += 2; *p && *p != '(' && k < 22; p++) f[k++] = *p;
        f[k] = 0; if (*p++ != '(') { W.unknown++; return; }
        if (*p == '\'') { char g[24] = "?"; k = 1; for (p++; *p && *p != '\'' && k < 22; p++) g[k++] = *p; g[k] = 0; strcpy(f, g); if (*p) p++; }
        else if (*p != ')') { a[0] = strtod(p, &e); p = e; if (*p == ',') { a[1] = strtod(p + 1, &e); p = e; } }
        if (*p++ != ')') { W.unknown++; return; }
        put(f, (double)(float)a[0], a[1]);
    }
}
void wt_line(const uint8_t *b, uint32_t n)
{
    if (!W.plugged) return;
    for (; n; n--, b++) if (*b == '\n') { ln[nln] = 0; nln = 0; lua(ln); } else if (nln < sizeof ln - 1) ln[nln++] = (char)*b;
}
uint32_t wt_say(uint8_t *b, uint32_t max) { uint32_t n = nsay < max ? nsay : max; if (!W.plugged) { nsay = 0; return 0; } memcpy(b, say_, n); memmove(say_, say_ + n, nsay - n); nsay -= n; return n; }
void wt_run(const float *in, float *out, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float x = in ? in[i] : 0, y = 0;
        now += 1. / SR;
        if (W.stuck > 0) W.stuck -= 1. / SR;
        else while (qr != qw && q[qr % NQ].t <= now) do_(&q[qr++ % NQ]);
        if (W.fw > 0 && (W.fw -= 1. / SR) <= 0) { W.fw = 0; put("record", 0, 1); }
        if (W.play) {
            uint32_t k = (uint32_t)(W.at * SR); float g = (float)(W.at * SR - k);
            if (k >= NT - 1) k = NT - 2;
            y = ((1 - g) * tape[k] + g * tape[k + 1]) / 32768.f;
            if (W.rec) { float z = (float)tape[k] * (1 - W.erase) + x * W.in * 32767.f; tape[k] = (int16_t)(z > 32767 ? 32767 : z < -32768 ? -32768 : z); }
            W.at += W.speed * W.clock / SR;
            if (W.loop && W.b > W.a) { if (W.speed > 0 && W.at >= W.b) W.at = W.a + (W.at - W.b); else if (W.speed < 0 && W.at < W.a) W.at = W.b - (W.a - W.at); }
            if (W.at < 0) W.at = 0;
            if (W.at > WT_SECS) W.at = WT_SECS;
        }
        if (out) out[i] = y + x * W.mon;
    }
}
