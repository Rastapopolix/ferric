/* SPDX-License-Identifier: GPL-3.0-only
 * SHORE, to watch while it plays: Tessera's LANDSCAPE (firmware/src/ui_land.c), its shores, landmarks, moon and boat as they are
 * there. Part of ui.c. What moves says something:
 *   the coast     the tape: half a minute of it is one shore, and it goes by as the tape does. The same place, the same shore
 *   a landmark    a place you have kept stands there: 1 the torii, then the Buddha, pagoda, lantern, pine, cherry, bridge; 8 is bare
 *   the boat      across the water once each time round the loop, the coast still. Its lantern is lit while W/ records
 *   the moon      how far along the three hours: its arc and its phase. By day the sun
 *   rain          a drop for each key you play, low notes at the left
 *   stars         out when nothing has been played or recorded for a while
 *   clouds        ERASE: none at 0, where a take is laid over what is there; overcast at 100, where it replaces it
 *   a fish        leaps when the tape lands on a place you went to
 * Left out, as nothing here would move it: mist. It changes no sound and no setting. */
enum { LE_NONE, LE_TORII, LE_BUDDHA, LE_PAGODA, LE_LANTERN, LE_PINE, LE_CHERRY, LE_BRIDGE, LE_LAST };
static const uint16_t LAND_PICS[] = {                          /* bit w - 1 the left column; the bridge: its left half */
    0x401, 0x7FF, 0x3FE, 0x124, 0x7FF, 0x104, 0x104, 0x104, 0x104, 0x38E, 0x1FC, 0x272, 0x4F9, 0x4F9, 0x471, 0x5FD, 0x376, 0x7FF, 0x7FF, 0x3FE,
    0x20, 0x20, 0x70, 0x104, 0xF8, 0x50, 0x202, 0x1FC, 0x88, 0x401, 0x3FE, 0x104, 0x104, 0x3FE, 0x20, 0xF8, 0x3FE, 0x18C, 0x1FC, 0x70, 0x70, 0x70, 0x1FC, 0x3FE,
    0x78, 0x1FE, 0x20, 0x3E0, 0x7F7, 0x5F, 0x60, 0x20, 0x20, 0x70, 0x2A0, 0x5D4, 0xBEA, 0x15F4, 0xAEA, 0x4A8, 0xC0, 0x40, 0x40, 0xE0,
    0x5, 0x17, 0x58, 0x60, 0x187, 0x118, 0x220, 0x440, 0x40, 0x80, 0x80, 0x80};
#define LASTW 34                                               /* LAND_LAST's size */
#define LASTH 34
static const uint8_t LAND_PIC[9][3] = {{0, 0, 0}, {0, 11, 10}, {10, 11, 10}, {20, 11, 14}, {34, 11, 10}, {44, 11, 10}, {54, 13, 10}, {64, 21, 12}, {0, LASTW, LASTH}};
static const int8_t LAND_SIN[64] = {0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 126, 127, 126, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12,
    0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122, -125, -126, -127, -126, -125, -122, -117, -112, -106, -98, -90, -81, -71, -60, -49, -37, -25, -12};
/* the boat, Tessera MIDI's: a boatman in his kasa poling a roofed wasen */
static const char LAND_BOAT[7][22] = {
    "................p....",
    "..hhh...........p....",
    ".hhhhh.....rrrr.cc...",
    "..mm......rrrrrrcc...",
    "..mm......r....r...##",
    "#####################",
    ".##################..",
};
/* who waits on the shore after the last, where the three hours end: # ink, o dim, x dark. Ferric's maker's mark, small */
static const char LAND_LAST[LASTH][LASTW + 1] = {
    "..............ooo.................",
    ".............ooooo................",
    ".............o###o................",
    "..............###.................",
    ".#################................",
    "........#..##.##..................",
    "........##.##oooo.................",
    ".......ooo.ooooooo................",
    ".......ooooooooooo................",
    ".......ooo.oooooooo...............",
    "........oo.oooooooo...............",
    "...........ooooooooo..............",
    "...........oooooooo.##............",
    "......####xoooooooo.###...........",
    "....######xxxxxxxxxx####.#....#...",
    "...#######x###x#########.##..##...",
    "...#######x###x##########.####.oo.",
    "..########x###x#############x###..",
    "..#.######x###x#####x###########..",
    "..#.######x###x#####x############.",
    "..#.######xxxxxx####x############.",
    "..#.######x####x#####x#######.##..",
    "..#.######x####x#####x####........",
    "..#.######xxxxxx######x###........",
    "..######oo.############x#.........",
    "..######ooo...##########..........",
    "..#####.ooo......#######..........",
    ".#####...oo.......o#####..........",
    ".####....ooo......o.####..........",
    ".###.....ooo.....oo..####.........",
    ".###......oo.....oo...###.........",
    "..##......oo.....oo....###........",
    "..##......ooo....ooo....###.......",
    "..###.....ooo....ooo....####......"};
#define LH 62                                                  /* the shore's row */
#define LSEED 0xF3221CB5u
static float ld_at, ld_rip, ld_stars, ld_quiet, ld_cov, ld_drift, fish_; static uint8_t went_;   /* fish_: 0 none, < 0 waiting for the coast, else 0 .. 1 in the air */
static uint8_t hill[120];
static struct { int16_t sec; uint8_t el, x, p; } gate_[4];
static struct { float r; int16_t x, y; } drop_[8]; static uint32_t dropn;

static int32_t land_sin(int32_t a) { uint32_t u = (uint32_t)a & 255u, i = u >> 2, f = u & 3u; return (LAND_SIN[i] * (int32_t)(4u - f) + LAND_SIN[(i + 1u) & 63u] * (int32_t)f) / 4; }
static int32_t land_sky0(int32_t x, uint32_t sec)              /* Tessera's hills, its plain kind of shore */
{
    uint32_t h = (LSEED ^ (sec + 1u) * 0x9E3779B1u) * 0x2C1B3C6Du; int32_t pk, hh; h ^= h >> 15;
    hh = (2 + (int32_t)(h >> 16 & 3u) + (land_sin(x * (2 + (int32_t)(h & 3u)) + (int32_t)(h >> 5 & 255u)) + land_sin(x * (5 + (int32_t)(h >> 2 & 7u)) + (int32_t)(h >> 5 & 255u) * 3) / 2) * (5 + (int32_t)(h >> 13 & 3u) * 2)) >> 7;
    pk = (land_sin(x * 2 + (int32_t)(h >> 20 & 255u)) * (4 + (int32_t)(h >> 28 & 7u)) >> 7) - 2;
    if (!(h >> 18 & 3u) && pk > 0) hh += pk;
    return hh > 15 ? 15 : hh;
}
static int land_el(int sec)                                    /* the landmark of the place kept on this shore */
{
    int k;
    if (sec == TAPE_S / 30) return LE_LAST;
    for (k = 0; k < NPLACE - 1; k++) if (S.p[k].set && S.p[k].a / (30 * SEC) == sec) return k + 1;
    return LE_NONE;
}
static int gate(int sec)                                       /* the flattest land as wide as it: found once a shore */
{
    int el = land_el(sec), g = sec & 3; int32_t x, c, h, lo, hi, sc, best = 0x7FFFFFFF, w = LAND_PIC[el][1];
    if (gate_[g].sec == sec && gate_[g].el == el) return g;
    gate_[g].sec = (int16_t)sec; gate_[g].el = (uint8_t)el;
    if (el) for (x = 24; x <= 96 - w; x++) {
        for (lo = 99, hi = -99, c = 0; c < w; c++) { h = land_sky0(x + c, (uint32_t)sec); lo = h < lo ? h : lo; hi = h > hi ? h : hi; }
        sc = (hi - lo) * 64 + (lo < 3 ? 512 : 0) + (x > 50 ? x - 50 : 50 - x);
        if (sc < best) { best = sc; gate_[g].x = (uint8_t)x; gate_[g].p = (uint8_t)(hi < 3 ? 3 : hi); }
    }
    return g;
}
static int32_t land_sky(int32_t x, int sec)                    /* with its terrace, only ever above the land */
{
    int32_t h = land_sky0(x, (uint32_t)sec), d, q, w; int g = gate(sec);
    if (!gate_[g].el || gate_[g].el == LE_LAST) return h;
    q = gate_[g].x; w = LAND_PIC[gate_[g].el][1]; d = x < q ? q - x : x > q + w - 1 ? x - q - w + 1 : 0;
    return d > 3 || h > (int32_t)gate_[g].p - d ? h : (int32_t)gate_[g].p - d;
}
/* a set of four: each part of the scene the one that suits it, as in Tessera's (ui_land.c LAND_INKS); 4: the white. One ink: the ink */
enum { LI_MOON, LI_HILLS, LI_WATER, LI_GATE };
static int land_ink(int part, int dim)
{
    static const uint8_t L[4][5] = {{0, 3, 1, 2, 0}, {3, 2, 0, 1, 1}, {4, 2, 1, 3, 4}, {3, 2, 0, 1, 3}};   /* MOSAIC, SUNSET, OCEAN, NEON; the last: the sun, in the moon's place */
    const int n = ui_ink % NINK, k = n < NONE_ ? 0 : L[n - NONE_][ui_day && part == LI_MOON ? 4 : part];
    return k > 3 ? dim ? 2 : 7 : dim ? MD(k) : MC(k);
}
static int land_top(int x) { return LH - ((unsigned)x < 120u ? hill[x] : 0); }
static void shore_drop(int midi)                               /* a key: rain */
{
    int k = (int)(dropn++ & 7u);
    drop_[k].x = (int16_t)(8 + (midi - 36) * 104 / 60); drop_[k].y = (int16_t)(76 + (dropn * 13u) % 24u); drop_[k].r = 0.1f; ld_quiet = 0;
}
static void shore_step(float dt)
{
    float want = (float)((T.loop ? T.a : T.at) / TU) * 0.004f, d; int i;   /* four dots a second: a shore each half minute */
    d = want - ld_at; if (d > 240.f) ld_at = want - 240.f; if (d < -240.f) ld_at = want + 240.f;   /* (a far jump: the last two shores of the way) */
    ld_at += (want - ld_at) * 0.07f;
    ld_quiet = T.rec ? 0 : ld_quiet < 99.f ? ld_quiet + dt : ld_quiet;
    d = ld_quiet > 8.f ? 22.f : 4.f; ld_stars += (d - ld_stars) * (d > ld_stars ? 0.02f : 0.08f);
    ld_rip += dt * (T.rolling ? 12.5f : 2.5f); if (ld_rip > 3000.f) ld_rip -= 3000.f;
    for (i = 0; i < 8; i++) if (drop_[i].r > 0) { drop_[i].r += dt * 9.f; if (drop_[i].r > 13.f) drop_[i].r = 0; }
}
static void shore_splash(int x, int y) { int k = (int)(dropn++ & 7u); drop_[k].x = (int16_t)x; drop_[k].y = (int16_t)y; drop_[k].r = 1.f; }
#define FISHX 64
#define FISHY 92
static void shore_sky(float dt)                                /* the clouds and the fish, as in Tessera's LANDSCAPE */
{
    const float want = (float)((T.loop ? T.a : T.at) / TU) * 0.004f - ld_at;
    ld_cov += ((float)S.erase * 0.01f - ld_cov) * (dt * 2.2f > 1.f ? 1.f : dt * 2.2f); ld_drift += dt * 1.6f; if (ld_drift > 1500.f) ld_drift -= 1500.f;
    if (went_ != T.went) { went_ = T.went; fish_ = -1.f; }
    if (fish_ < 0 && want < 3.f && want > -3.f) { fish_ = 0.001f; shore_splash(FISHX, FISHY + 1); }
    else if (fish_ > 0 && (fish_ += dt * 1.1f) >= 1.f) { fish_ = 0; shore_splash(FISHX + 20, FISHY + 1); }
}
static void shore_clouds(void)                                 /* bands of dashes: more, wider and lower as ERASE goes up */
{
    int i, j, x, n = rd(ld_cov * 9.f), cov = rd(ld_cov * 15.f);
    if (!n && ld_cov > 0.02f) n = 1;
    for (i = 0; i < n; i++) {
        int w = 18 + cov + i * 7 % 9, cy = 14 + i * 11 % 23 + cov / 4, cx = (i * 59 + rd(ld_drift * (1.f + (float)(i % 3) * 0.25f))) % 160 - 20;
        for (j = 0; j < 3; j++) { int rw = w * (2 + j) / 4, rx = cx - rw / 2; fill(rx, cy + j * 2 - 1, rw, 2, 0); for (x = rx + (j & 1); x < rx + rw; x += 2) px(x, cy + j * 2, 2); }
    }
}
static void shore_fish(void)                                   /* out, over and back, nose first */
{
    int x, y, s; if (fish_ <= 0) return;
    x = FISHX + rd(fish_ * 20.f); y = FISHY - rd(15.f * fsin(fish_ * 3.1415927f)); s = fish_ < 0.5f ? -1 : 1;
    fill(x - 1, y - 1, 4, 3, 0); fill(x, y - 1, 2, 3, 1); px(x + 2, y + s, 1); px(x + 2, y, 1); px(x + 3, y + s, 1); px(x - 1, y, 1); px(x - 1, y - s, 1);
    px(x - 2, y - s, 1); px(x - 3, y - s - 1, 1); px(x - 3, y - s, 1); px(x - 3, y - s + 1, 1);
}
static void land_disc(int cx, int cy, int r, int c)
{
    int x, y, w;
    for (y = -r; y <= r; y++) { for (w = 0; (w + 1) * (w + 1) + y * y <= r * r + r; w++) {} for (x = cx - w; x <= cx + w; x++) if (cy + y < land_top(x)) px(x, cy + y, c); }
}
static void land_thing(int el, int gx)
{
    const uint16_t *p = LAND_PICS + LAND_PIC[el][0];
    int w = LAND_PIC[el][1], h = LAND_PIC[el][2], pw = w > 16 ? 11 : w, r, c, gy = el == LE_BRIDGE ? LH - 1 : land_top(gx + w / 2), lamp = el == LE_LANTERN;
    if (gx <= -w || gx >= 120) return;
    if (gy > LH - 1) gy = LH - 1;
    gy += 1 - h;
    for (r = 0; r < h; r++) for (c = 0; c < w; c++) if (p[r] >> (w - 1 - c) & 1 && pw == w) fill(gx + c - 1, gy + r - 1, 3, 3, 0);   /* (a dark dot round it, clear of the hill) */
    for (r = 0; r < h; r++) {
        int sh = ((int)ld_rip + (h - 1 - r) / 2) % 3 - 1, y = LH + h - r;
        for (c = 0; c < w; c++) if (p[r] >> (pw - 1 - (c < pw ? c : w - 1 - c)) & 1) { px(gx + c, gy + r, land_ink(LI_GATE, 0)); if (!((gx + c + y) & 1)) px(gx + c + sh, y, 3); }
    }
    if (lamp) fill(gx + 4, gy + 3, 3, 1, 7);
}
static float land_walk;                                        /* how far he has ridden along the bank, in dots: the tape's own place */
static void land_leg(float hx, int gy, float ph, int fore, int c)   /* one leg: planted for two thirds of its round, then lifted forward */
{
    float f, up = 0, fx, kx; int y, y1; ph -= (float)(int)ph; if (ph < 0) ph += 1.f;
    if (ph < 0.66f) f = 5.f - ph * 15.1f; else { f = (ph - 0.66f) * 2.94f; up = 3.2f * fsin(f * 3.1415927f); f = -5.f + 10.f * f; }
    fx = hx + f; y1 = 33 - rd(up); kx = hx + f * 0.45f + (fore ? up * 0.7f : -1.2f + up * 0.3f);
    for (y = c == 1 ? 21 : 25; y <= y1; y++) {   /* (a far one: from under the belly) */
        float t = y < 28 ? (float)(y - 21) / 7.f : (float)(y - 28) / (float)(y1 - 28 > 0 ? y1 - 28 : 1), x = y < 28 ? hx + (kx - hx) * t : kx + (fx - kx) * t;
        int w = y < 24 ? 5 : y < 27 ? 4 : y < y1 - 1 ? 2 : 3;
        fill(rd(x) - w / 2, gy + y, w, 1, c);
    }
}
static void land_last(int at)                                  /* on the near bank, so the hills are far behind him. The tape walks him in, and back */
{
    static const char BELLY[3][LASTW + 1] = {"..######################x#........", "...######################.........", ".........##############..........."};
    int r, c, x, y, end = TAPE_S * 4, gx = 47 - 2 * (end - at), gy, there = end - at < 1, bob; float ph = land_walk / 16.f + 0.62f; char k; const char *q;
    if (at < end - 250) return;
    for (x = 0; x < 120; x++) {                                /* the bank */
        int d = x + at - end + 130, h = d < 0 ? 0 : d < 15 ? d / 3 : 5, y0 = 108 - h;
        if (!h) continue;
        fill(x, y0 - 1, 1, 109 - y0, 0); px(x, y0, 1); for (y = y0 + 2; y < 108; y++) if (!((d + y * 2) & 3)) px(x, y, 2);
        if (d > 8 && (d * 7) % 23 < 2) px(x, y0 - 1, 2);
    }
    if (gx <= -LASTW) return;
    bob = !there && ((int)(ph * 4.f + 400.f) & 1); gy = 104 - LASTH;
    for (r = 0; r < (there ? LASTH : 27); r++) { q = there || r < 24 ? LAND_LAST[r] : BELLY[r - 24]; for (c = 0; c < LASTW; c++) if (q[c] != '.') fill(gx + c - 1, gy - bob + r - 1, 3, r < LASTH - 1 ? 3 : 1, 0); }
    if (!there) { land_leg((float)gx + 9.f, gy, ph + .5f, 0, 2); land_leg((float)gx + 20.f, gy, ph + .75f, 1, 2); }
    for (r = 0; r < (there ? LASTH : 27); r++) { q = there || r < 24 ? LAND_LAST[r] : BELLY[r - 24]; for (c = 0; c < LASTW; c++) if ((k = q[c]) == '#' || k == 'o') px(gx + c, gy - bob + r, k == 'o' ? 2 : 1); }
    if (!there) { land_leg((float)gx + 5.f, gy, ph, 0, 1); land_leg((float)gx + 22.f, gy, ph + .25f, 1, 1); }
    c = there ? (int)(tt * 3.f) % 14 : (int)(ph * 4.f + 400.f) & 3; if (c == 1 || c == 3) for (r = 0; r < 3; r++) px(gx + 1 - r, gy - bob + 21 + (r > 1), 1);
}
static void shore_view(void)
{
    int i, x, y, at = rd(ld_at), p = (int)((float)(T.at / TU) * (1024.f / 1000.f / (float)TAPE_S)), mx = 8 + p * 104 / 1024, my, stars = rd(ld_stars);
    uint32_t s = LSEED;
    my = 38 - (int)(21.f * fsin((float)p * (3.1415927f / 1024.f)));
    for (x = 0; x < 120; x++) {                                /* the coast, one shore running into the next */
        int32_t w = at + x, t, h; int q; w = w < 0 ? 0 : w; q = w / 120; t = w % 120;
        if (t >= 20 && t < 100) h = land_sky(t, q);
        else { int up = t < 20, qa = up ? (q ? q - 1 : 0) : q; int32_t k = up ? t + 20 : t - 100, o = land_sky(up ? t + 120 : t, qa), n = land_sky(up ? t : t - 120, up ? q : q + 1); h = (o * (40 - k) + n * k) / 40; }
        hill[x] = (uint8_t)(h < 0 ? 0 : h);
    }
    for (i = 0; i < 25 && !ui_day; i++) {
        s = s * 1103515245u + 12345u; x = 2 + (int)((s >> 8) % 116u); y = 12 + (int)((s >> 20) % 36u);
        if (i < stars + 3 && (x - mx) * (x - mx) + (y - my) * (y - my) > 81) px(x, y, i < stars && s >> 30 && ((s >> 23 ^ (uint32_t)(tt * 2.f)) & 7u) ? 1 : 2);
    }
    shore_clouds();
    if (ui_day) {
        land_disc(mx, my, 4, land_ink(LI_MOON, 0)); land_disc(mx, my, 3, 0);
        for (i = 0; i < 16; i++) { int r = 6 + (i & 1), a = (i >> 1) * 32; x = mx + r * land_sin(a + 64) / 127; y = my + r * land_sin(a) / 127; if (y > 10 && y < land_top(x)) px(x, y, land_ink(LI_MOON, 0)); }
    } else {                                                   /* thin, full half way, thin */
        int wax = p < 512, ph = (wax ? p : 1023 - p) * 64;
        land_disc(mx, my, 5, land_ink(LI_MOON, 0));
        if (ph < 31784) land_disc(mx + (wax ? -1 : 1) * (1 + ((ph * 9 + 16384) >> 15)), my - (ph < 16384), 4, 0);
    }
    for (x = 0; x < 120; x++) {                                /* low hills, dithered, their edge solid */
        int y0 = land_top(x), l = x ? land_top(x - 1) : y0, r = x < 119 ? land_top(x + 1) : y0, e = l > r ? l : r;
        for (y = y0; y < e && y < LH; y++) px(x, y, land_ink(LI_HILLS, 1));
        if (y0 < LH) px(x, y0, land_ink(LI_HILLS, 1));
        for (y = y0 + 1 + (((x + at) ^ y0) & 1); y < LH; y += 2) px(x, y, land_ink(LI_HILLS, 1));
    }
    for (i = 0; i < 2; i++) { int q = at / 120 + i, g = gate(q); if (gate_[g].el && gate_[g].el != LE_LAST) land_thing(gate_[g].el, gate_[g].x + i * 120 - at % 120); }
    fill(0, LH, 120, 1, land_ink(LI_WATER, 0));
    for (i = 0, y = LH + 3; i < 6; i++, y += 4) { int w = 7 - i, sh = ((int)ld_rip + i) % 3 - 1; for (x = 0; x < w; x += 2) px(mx - w / 2 + x + sh, y, land_ink(LI_WATER, 1)); }
    for (i = 0; i < 8; i++) if (drop_[i].r > 0) {
        float r = drop_[i].r; int a, n = 12 + (int)(r * 5.f);
        if (r < 1.f) { fill(drop_[i].x, drop_[i].y - 6 + (int)(r * 6.f), 1, 3, 1); continue; }
        for (a = 0; a < n; a++) { float t = (float)a * 6.2831853f / (float)n; y = rd((float)drop_[i].y + r * 0.4f * fsin(t)); if (y > LH) px(rd((float)drop_[i].x + r * fcos(t)), y, r < 5.f ? land_ink(LI_WATER, 0) : r < 9.f ? land_ink(LI_WATER, 1) : 3); }
    }
    if (T.loop && T.b > T.a) {                                 /* the boat: how far round */
        int bx = 2 + (int)((float)(T.at - T.a) / (float)(T.b - T.a) * 97.f), r, c; const int by = LH + 14;
        bx = bx < 2 ? 2 : bx > 99 ? 99 : bx;
        for (r = 0; r < 7; r++) for (c = 0; c < 21; c++) {
            char ch = LAND_BOAT[r][c];
            if (ch == '.') continue;
            px(bx + c, by + r, ch == 'h' || ch == 'm' ? 1 : ch == 'c' ? T.rec ? 7 : 2 : 2);
            if (r >= 5 && !((bx + c + r) & 1)) px(bx + c, by + 12 - r, 3);
        }
        if (T.rec) { for (r = 0; r < 3; r++) px(bx + 16 + (r & 1), by + 8 + r * 2, 7); }
    }
    shore_fish();
    land_walk = (ld_at - (float)(TAPE_S * 4)) * 3.f; land_last(at);
}
