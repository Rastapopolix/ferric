/* SPDX-License-Identifier: GPL-3.0-only
 * The power-on, OFF THE HUB (Theo's pick, 2026-12-26): the tape comes off its hub, goes tight, turns to face you and is the
 * strip on the TAPE page. 2.1 s, silent; the keys and the sound are live under it, and any touch ends it. Part of ui.c */
#define BOOT_S 2.1f
static float cl_(float v) { return v < 0 ? 0 : v > 1.f ? 1.f : v; }
static float at_(float t, float a, float b) { const float v = cl_((t - a) / (b - a)); return v * v * (3.f - 2.f * v); }
static float lerp_(float a, float b, float v) { return a + (b - a) * v; }
static void head_mark(int y) { fill(58, y, 5, 1, 1); fill(59, y + 1, 3, 1, 1); px(60, y + 2, 1); }
static void strip(float e)                                     /* the tape seen from the front, opening from a line (0) to the TAPE page's own (1) */
{
    const int h = rd(10.f * e); int x, y;
    fill(0, 76 - h, 120, 1, 1); fill(0, 76 + h, 120, 1, 1);
    if (h > 3) for (x = 0; x < 120; x += 6) for (y = 76 - h + 2; y < 76 + h - 1; y++) if (y % 4 == 0) px(x, y, 3);
    fill(60, 75 - h, 1, 2 * h + 3, 1); head_mark(73 - h);
    if (h > 8) for (x = 0; x < 120; x += 20) fill(x, 88, 1, 2, 2);
}
static void pack(float cx, float cy, float hub, float R, float ang)   /* tape on its hub: solid, its last turn bright; three notches */
{
    float c[3], s[3]; int x, y, k;
    const float R2 = (R + .4f) * (R + .4f), T2 = (R - .8f) * (R - .8f), G2 = (R - 2.2f) * (R - 2.2f), H2 = hub * hub, I2 = (hub + 1.4f) * (hub + 1.4f), O2 = hub * hub * .1024f;
    for (k = 0; k < 3; k++) { c[k] = fcos(ang + (float)k * 2.0944f); s[k] = fsin(ang + (float)k * 2.0944f); }
    for (y = fl(cy - R - 1.f); (float)y <= cy + R + 1.f; y++) for (x = fl(cx - R - 1.f); (float)x <= cx + R + 1.f; x++) {
        const float dx = (float)x - cx, dy = (float)y - cy, d = dx * dx + dy * dy; int v = 0;
        if (d > R2) continue;
        if (d <= H2) { v = d >= O2; for (k = 0; k < 3; k++) { const float u = dx * c[k] + dy * s[k], w = dy * c[k] - dx * s[k]; if (u > 0 && u < hub * .72f && w < hub * .17f && w > -hub * .17f) v = 0; } }
        else if (d > T2) v = 1; else if (d > I2) v = d > G2 ? 0 : 2;
        px(x, y, v);
    }
}
static void boot_view(float t)
{
    const float away = at_(t, .75f, 1.3f), cx = lerp_(60.f, -34.f, away); int i;
    if (t > .2f && t < 1.35f) {                                /* the tape: slack as it runs out, then tight */
        const float sag = 16.f * (1.f - at_(t, .6f, .85f)), out = cl_((t - .2f) / .45f); const int n = (int)((122.f - cx) * 2.f);
        int ly = 76;
        for (i = 0; i <= (int)((float)n * out); i++) { const float u = (float)i / (float)n; const int x = rd(cx + (122.f - cx) * u), y = rd(76.f + sag * 4.f * u * (1.f - u)); int q; for (q = y < ly ? y : ly; q <= (y < ly ? ly : y); q++) px(x, q == ly && y != ly ? y : q, 1); ly = y; }
    }
    if (away > .6f && t < 1.35f && cx > 0) fill(0, 76, (int)cx, 1, 1);
    if (t < 1.35f) pack(cx, 48.f, 11.f, 27.f, -1.57f - 9.f * t * t);
    if (t >= 1.35f) strip(at_(t, 1.35f, 1.65f)); else if (t > .95f) head_mark(rd(lerp_(40.f, 73.f, at_(t, .95f, 1.2f))));
    if (t > 1.05f) { char s[7] = "FERRIC"; int n = (int)((t - 1.05f) / .25f * 6.f + .001f); s[n > 6 ? 6 : n] = 0; if (*s) big(s, 25, 22, 1, 2); }
    if (t > 1.4f) mid(FE_BUILD, 44, 2);
}
