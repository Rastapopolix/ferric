/* SPDX-License-Identifier: GPL-3.0-only
 * 120 x 120 dots in Tessera's Mono look: its face, its knobs. Part of ui.c. fb's bytes: 0 ground, 1 ink, 2 dim, 3 faint, 7 the accent;
 * MC(k), MD(k) one of four, bright and dim: a set's own colours (MOSAIC and its kind), else the ink; INKS + i the ink i itself, for COLOR's sheet (ui.c ui_rgb) */
#define MC(k) (8 + ((k) & 3))
#define MD(k) (12 + ((k) & 3))
#define INKS 16
#include "mo_font.h"
#ifdef FE_WIDE                                                 /* the site's: its first picture is wider than an FM-1 */
#define FBW fb_w
#define FBH fb_h
static int fb_w = 120, fb_h = 120;
#else
#define FBW 120
#define FBH 120
#endif
uint8_t fb[FE_FB] FE_POOL;
static float tt;                                               /* seconds, a thirtieth a picture */
static float knob_t[4];
static uint8_t save_on, save_used; static float save_t;       /* SAVE held; something done with it; for how long */
#ifdef FE_TEST                                                 /* every word drawn: the tests look for squeezed ones */
static struct { int16_t x, y, w, h; char s[24]; } tx_[64]; static int txn;
#define SEEN(s_, x_, y_, w_, h_) do { if (txn < 64) { int i_; tx_[txn].x = (int16_t)(x_); tx_[txn].y = (int16_t)(y_); tx_[txn].w = (int16_t)(w_); tx_[txn].h = (int16_t)(h_); for (i_ = 0; i_ < 23 && (s_)[i_]; i_++) tx_[txn].s[i_] = (s_)[i_]; tx_[txn++].s[i_] = 0; } } while (0)
#else
#define SEEN(s_, x_, y_, w_, h_) do { } while (0)
#endif
static int fl(float v) { int i = (int)v; return v < (float)i ? i - 1 : i; }
static int rd(float v) { return fl(v + 0.5f); }
static float fsin(float a) { return turn_sin(a * 0.15915494f); }
static float fcos(float a) { return fsin(a + 1.5707963f); }
static void px(int x, int y, int c) { if (x >= 0 && y >= 0 && x < FBW && y < FBH) fb[y * FBW + x] = (uint8_t)c; }
static void fill(int x, int y, int w, int h, int c) { int i, j; for (j = 0; j < h; j++) for (i = 0; i < w; i++) px(x + i, y + j, c); }
static void frame(int x, int y, int w, int h, int c) { fill(x, y, w, 1, c); fill(x, y + h - 1, w, 1, c); fill(x, y, 1, h, c); fill(x + w - 1, y, 1, h, c); }
static int tw(const char *s) { int n = 0; while (s[n]) n++; return n ? n * 6 - 1 : 0; }
static void big(const char *s, int x, int y, int c, int k)
{
    int r, b;
    SEEN(s, x, y, tw(s) * k, 7 * k);
    for (; *s; s++, x += 6 * k) if (*s >= 32 && *s <= 122) for (r = 0; r < 7; r++) for (b = 0; b < 5; b++) if (MO_FONT[*s - 32][r] & (16 >> b)) fill(x + b * k, y + r * k, k, k, c);
}
static void text(const char *s, int x, int y, int c) { big(s, x, y, c, 1); }
static void mid(const char *s, int y, int c) { text(s, 60 - (tw(s) >> 1), y, c); }
static void inv(const char *s, int x, int y, int c) { fill(x - 1, y - 1, tw(s) + 2, 9, c); text(s, x, y, 0); }
static void dash(int y) { int x; for (x = 0; x < 120; x += 2) px(x, y, 2); }
/* the knobs: an amount is a dial, a choice a box; the value inverted while it turns, the name bright */
#include "row.h"
static int row_n[4]; static char row_box[4], row_v[4][8];       /* the row as it is told: how wide each word is, whether it is a box, the word. row_draw() draws the boxes once all are known */
static void row_put(int i, const char *v, int n, int box) { int k = 0; for (; v[k] && k < 7; k++) row_v[i][k] = v[k]; row_v[i][k] = 0; row_n[i] = n; row_box[i] = (char)box; }
static void label(int i, const char *l, int hot) { text(l, 15 + i * 30 - (tw(l) >> 1), 12, hot ? 7 : MD(i)); }
static void dial(int i, const char *l, const char *v, int at)  /* at: 0..1000 */
{
    int cx = 15 + i * 30, hot = knob_t[i] > 0, vx = cx - (tw(v) >> 1), a, c = hot ? 7 : MC(i);
    float t = (135.f + 0.27f * (float)at) * 0.01745329f;
    row_put(i, "", 15, 0);
    label(i, l, hot);
    if (hot) inv(v, vx, 39, 7); else text(v, vx, 39, MC(i));
    for (a = 0; a < 64; a++) px(rd((float)cx + 7.f * fcos((float)a * 0.09817477f)), rd(28.f + 7.f * fsin((float)a * 0.09817477f)), c);
    for (a = 0; a <= 7; a++) px(rd((float)cx + (float)a * fcos(t)), rd(28.f + (float)a * fsin(t)), c);
}
static void list(int i, const char *l, const char *v)
{
    label(i, l, knob_t[i] > 0); row_put(i, v, tw(v), 1);
}
static void row_draw(void)
{
    int i, x[4], w[4]; row_fit(row_n, row_box, x, w);
    for (i = 0; i < 4; i++) {
        const int hot = knob_t[i] > 0;
        if (row_n[i] && row_box[i]) { if (hot) fill(x[i], 21, w[i], 15, 7); else frame(x[i], 21, w[i], 15, MC(i)); text(row_v[i], x[i] + ((w[i] - row_n[i]) >> 1), 25, hot ? 0 : MC(i)); }
        row_n[i] = 0;
    }
}
/* the foot: this page's name alone; while SAVE is held SELECT turns the pages, and it shows the ones beside it */
static void foot(int page)
{
    static const char *const N[PG_COUNT] = {"TAPE", "PLACES", "VOICE", "SHORE", "CLOCK", "ABOUT"};
    int i, x = 2, a = page / 3 * 3;
    fill(0, 109, 120, 11, 0); fill(0, 109, 120, 1, 1);
    if (!save_on) { inv(N[page], x, 112, 1); return; }
    for (i = a; i < a + 3 && i < PG_ABOUT; i++) { if (i == page) inv(N[i], x, 112, 1); else text(N[i], x, 112, 2); x += tw(N[i]) + 5; }
}
