/* SPDX-License-Identifier: GPL-3.0-only
 * The site's own pictures, for the browser alone (FE_WIDE): nothing of it is in the FM-1. Part of ui.c.
 *   the install   PACK TO PACK (Theo's pick, 2026-12-26): the tape goes from the full pack to the empty one. How full they are is
 *                 how much is written; cut off, it hangs slack
 *   the wide one  a loop: a taken piece of tape goes by the head, the motor stops, runs back and plays it again */
uint8_t ui_view, ui_fail, ui_calm; float ui_prog;
static float in_at;
static float root_(float v) { float g = v > 1.f ? v * .5f : 1.f; int i; for (i = 0; i < 12; i++) g = .5f * (g + v / g); return g; }
static void slack(float x0, float x1, int y, float sag)        /* tape between two points */
{
    const int n = (int)((x1 - x0) * 2.f) + 2; int i, ly = y;
    for (i = 0; i <= n; i++) { const float u = (float)i / (float)n; const int x = rd(lerp_(x0, x1, u)), v = rd((float)y + sag * 4.f * u * (1.f - u)); int q; for (q = v < ly ? v : ly; q <= (v < ly ? ly : v); q++) px(x, q == ly && v != ly ? v : q, 1); ly = v; }
}
static void two_packs(float xl, float xr, float hx, int cy, int y, float hub, float RL, float RR, float turn, float sag)
{
    int i;
    for (i = cy; i <= y; i++) { px(rd(xl - RL), i, 1); px(rd(xr + RR), i, 1); }
    slack(xl - RL, hx, y, sag); slack(hx, xr + RR, y, sag * .6f);
    pack(xl, (float)cy, hub, RL, -1.57f + turn); pack(xr, (float)cy, hub, RR, -1.57f + turn * 1.1f);
}
static void the_head(int x, int y, int k) { fill(x - 3 * k, y - 5 * k, 7 * k, 11 * k, 0); fill(x - 2 * k, y - 5 * k, 5 * k, 11 * k, 1); fill(x, y - 3 * k, k, 7 * k, 0); }
static void install_view(int hub)
{
    const int run = !hub && !ui_fail && ui_prog > 0 && ui_prog < 1.f, n = (int)(ui_prog * 100.f); char b[20]; int i; float p, RL, RR, x;
    if (hub || ui_calm || ui_prog <= 0 || ui_prog < in_at - .02f) in_at = hub ? .4f : ui_prog;
    if (!ui_fail) in_at += (ui_prog - in_at) * .12f * (float)!hub;
    p = in_at > .998f ? 1.f : in_at; RL = root_(lerp_(676.f, 121.f, p)); RR = root_(lerp_(121.f, 676.f, p));
    two_packs(30.f, 90.f, 60.f, 38, 82, 8.f, RL, RR, p >= 1.f ? 0 : p * 40.f, ui_fail ? 7.f : 0);
    if (run) for (x = 30.f - RL + (ui_calm ? 0 : (tt * 40.f) - 10.f * (float)(int)(tt * 4.f)); x < 90.f + RR; x += 10.f) if (x < 56.f || x > 64.f) fill(rd(x), 84, 1, 2, 2);
    the_head(60, 82, 1);
    if (hub) { big("FERRIC", 25, 97, 1, 2); return; }
    if (ui_fail) { static const char W[] = "STOPPED AT "; for (i = 0; W[i]; i++) b[i] = W[i]; { char *d = n_(b + i, (uint32_t)n, 1); *d++ = '%'; *d = 0; } mid(b, 101, 1); return; }
    if (ui_prog <= 0) { big("READY", 31, 97, 1, 2); return; }
    if (ui_prog >= 1.f) { big("DONE", 37, 97, 1, 2); return; }
    { char *d = n_(b, (uint32_t)n, 1); *d++ = '%'; *d = 0; big(b, 60 - tw(b), 97, 1, 2); }
}
static void wide_view(void)
{
    /* four seconds of loop, 30 dots a second; then back to its start in six tenths */
    const float len = 120.f; float t = tt - 4.6f * (float)(int)(tt / 4.6f), at = t < 4.f ? t * 30.f : len * (1.f - at_(t, 4.f, 4.6f)), RL, RR, x0, x1, x; int i;
    if (ui_calm) at = 70.f;
    RL = root_(lerp_(1500.f, 1050.f, at / len)); RR = root_(lerp_(700.f, 1150.f, at / len));
    two_packs(56.f, 184.f, 120.f, 44, 90, 12.f, RL, RR, -at * .035f, 0);
    x0 = 56.f - RL; x1 = 184.f + RR;
    for (x = 120.f - at; x < 120.f - at + len; x += 1.f) if (x >= x0 && x <= x1) { fill(rd(x), 88, 1, 5, 1); }   /* the loop, on its way over the head */
    for (i = 0; i < 2; i++) { const int e = rd(120.f - at + (float)i * len); if ((float)e >= x0 && (float)e <= x1) { fill(e, 83, 1, 14, 1); fill(i ? e - 4 : e, 83, 5, 1, 1); } }
    for (i = 0; i < 24; i++) { x = 120.f - at + (float)(i - 8) * 20.f; if (x >= x0 && x <= x1) fill(rd(x), 97, 1, 2, 2); }
    the_head(120, 90, 1);
}
static void site_view(void)
{
    if (ui_view == UV_WIDE) { fb_w = 240; fb_h = 100; wide_view(); fb_w = fb_h = 120; } else install_view(ui_view == UV_HUB);
}
