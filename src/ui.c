/* SPDX-License-Identifier: GPL-3.0-only
 * The panel and the screen. The main loop's: it reads the engine (S, T) and asks it through tape_cmd. */
#include "ferric.h"
#include "ui.h"
#ifndef FE_POOL
#define FE_POOL
#endif
uint8_t led_key[27], led_btn[B_COUNT], host_on, host_wants, host_cpu, ui_day, ui_ink;
enum { Z_LOOP, Z_1M, Z_10M, Z_ALL, NZOOM };
enum { NONE_ = 10, NINK = 14 };                                 /* one ink each, then the sets of four */
enum { KEYS_VOICE, KEYS_TAPE, KEYS_OFF, KEYS_N };              /* what the white keys do */
static const char *const KEYSN[KEYS_N] = {"VOICE", "TAPE", "OFF"};
static uint8_t page, sel, zoom, keys_tape, held_[27]; static int8_t oct_; static uint8_t note_, noted;
static float msg_t, boot_t; static uint8_t about_n;   /* ABOUT: 0 the words, 1 the manual's code, 2 the mark */ static char msg[16]; static uint32_t said_;
static const uint8_t WK[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26}, BK[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
static int lim_(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "draw.c"
#include "boot.c"
#include "mark.h"
#include "about_qr.h"
#include "shore.c"
static const char *const PNAME[NNAMES] = {"", "INTRO", "VERSE", "CHORUS", "BRIDGE", "BREAK", "SOLO", "OUTRO", "DRONE", "PAD", "BASS", "DRUMS", "LEAD", "KEYS", "GUITAR", "VOICE", "NOISE", "FIELD", "TAKE A", "TAKE B", "BEST", "TEST"};   /* FIXED (saved): only add to the end */
static uint8_t step_at, went_n, lit_n[4]; static float lit_t[4];     /* the chain's step under the knobs; a place gone to, for its name; crow's outputs, as they flash */
static uint8_t octu_, help_; static float octu_t;         /* OCT+ held: the card, 0 the page's; how long */
static uint8_t menu_, row_, home_on, about_back, rest_; static float hold_t, alone_;   /* the settings (menu.c), their row; HOME held; ABOUT was opened from them */
static uint32_t hk_, hb_;                               /* the keys and buttons pressed while it was: letting them go is nothing either */
#include "own.h"
static void row_set(int d);
#include "help.c"
static int h_show(void) { return octu_ && (help_ || octu_t >= .4f); }

/* ---- the colours: Tessera's inks, and its sets of four (MOSAIC and its kind: the first is the screen's ink, what is chosen is white). By day its light ones
 * on its light ground (tools/gen_ui_palettes.py); and shades of them. FIXED: ui_ink is kept, so only add at the end ---- */
static const char *const INKN[NINK] = {"PINK", "YELLOW", "WHITE", "BLUE", "TURQUOISE", "HOT PINK", "LILAC", "ORANGE", "GREEN", "RED", "MOSAIC", "SUNSET", "OCEAN", "NEON"};   /* the first is Ferric's own */
static const uint8_t INK_AS[NINK] = {0, 1, 2, 3, 4, 0, 6, 1, 8, 0, 10, 11, 12, 13};   /* on paper some are the same: the one that stands for it */
static const uint32_t INKC[2][NONE_ + 4] = {{0xFFB0D8, 0xFFD020, 0xF0F0F0, 0x88C0FF, 0x40E0D0, 0xFF58B0, 0xC096FF, 0xFF9028, 0x60FF80, 0xFF7064, 0x00E6FF, 0xFF5AE6, 0xB4FF00, 0xFF8C00},   /* (the last four: NEON's) */
                                            {0x8C102E, 0x643C08, 0x222222, 0x1E328C, 0x005054, 0x8C102E, 0x642882, 0x643C08, 0x105422, 0x8C102E, 0x005054, 0x642882, 0x105422, 0x643C08}};
static const uint8_t SETC[2][NINK - NONE_][4] = {{{1, 3, 5, 8}, {7, 5, 6, 1}, {3, 4, 8, 6}, {10, 11, 12, 13}}, {{1, 3, 0, 8}, {1, 0, 6, 2}, {3, 4, 8, 6}, {4, 6, 8, 1}}};   /* each its four, as INKC's */
static int ink_at(void) { return ui_day ? INK_AS[ui_ink % NINK] : ui_ink % NINK; }
static const char *ink_name(void) { const int i = ink_at(); return ui_day && i == 2 ? "CHARCOAL" : INKN[i]; }
static void ink_step(int d) { int i = ink_at(); do i = (i + NINK + d) % NINK; while (ui_day && INK_AS[i] != i); ui_ink = (uint8_t)i; }
static uint32_t shade(uint32_t c, uint32_t g, uint32_t pct)
{
    uint32_t o = 0; int k;
    for (k = 0; k < 24; k += 8) o |= (((c >> k & 255u) * pct + (g >> k & 255u) * (100u - pct) + 50u) / 100u) << k;
    return o;
}
uint32_t ui_rgb(int i)
{
    const int day = ui_day & 1, n = ui_ink % NINK, set = n >= NONE_; const uint32_t g = day ? 0xECE8DCu : 0u; uint32_t c;
    i &= 31;
    if (i >= INKS) return INKC[day][(i - INKS) % (NONE_ + 4)];
    if (i == 7 && set) return INKC[day][2];
    c = INKC[day][set ? SETC[day][n - NONE_][i >= 8 ? i & 3 : 0] : n];
    return !i ? g : i == 2 || i >= 12 ? shade(c, g, day ? 70 : 84) : i == 3 ? shade(c, g, day ? 35 : 42) : c;
}
/* COLOR's sheet, as Tessera's: ONE INK, a box in each; MOSAIC, a tile of four stripes for each set; the chosen one framed, its name large */
static void ink_sheet(void)
{
    int k, j, ni = 0, x, y, w; const int cur = ink_at();
    text("ONE INK", 2, 27, 2); text("MOSAIC", 2, 56, 2);
    for (k = 0; k < NINK; k++) {
        if (ui_day && INK_AS[k] != k) continue;
        if (k < NONE_) { x = 2 + 12 * ni++; y = 39; w = 8; fill(x, y, w, 9, INKS + k); }
        else { x = 2 + 29 * (k - NONE_); y = 68; w = 24; for (j = 0; j < 4; j++) fill(x + j * 6, y, 6, 9, INKS + SETC[ui_day & 1][k - NONE_][j]); }
        if (k == cur) frame(x - 2, y - 2, w + 4, 13, 7);
    }
    dash(84); big(ink_name(), 2, 90, 1, 2);
}
uint16_t ui_pal(int i) { const uint32_t c = ui_rgb(i); return (uint16_t)((c >> 19 & 31u) << 11 | (c >> 10 & 63u) << 5 | (c >> 3 & 31u)); }

/* ---- words ---- */
static void say_(const char *s) { int i; for (i = 0; i < 15 && s[i]; i++) msg[i] = s[i]; msg[i] = 0; msg_t = 1.4f; }
static char *n_(char *d, uint32_t v, int least) { char t[10]; int n = 0; do t[n++] = (char)('0' + v % 10u); while (v /= 10u); while (n < least) t[n++] = '0'; while (n) *d++ = t[--n]; *d = 0; return d; }
static char nb[4][16]; static int nbi;
static const char *num(int v) { char *b = nb[nbi++ & 3], *d = b; if (v < 0) { *d++ = '-'; v = -v; } n_(d, (uint32_t)v, 1); return b; }
static const char *semis(int v) { const char *s = num(v); char *b; if (v <= 0) return s; b = nb[nbi++ & 3]; b[0] = '+'; n_(b + 1, (uint32_t)v, 1); return b; }
static const char *clock_(int32_t tu)                          /* 1:02:14 */
{
    char *b = nb[nbi++ & 3]; const uint32_t s = (uint32_t)(tu / SEC);
    char *d = n_(b, s / 3600u, 1); *d++ = ':'; d = n_(d, s / 60u % 60u, 2); *d++ = ':'; n_(d, s % 60u, 2);
    return b;
}
static const char *secs(int32_t tu)                            /* five letters at most: 2.05, 14.6, 1:23, 1H02 */
{
    char *b = nb[nbi++ & 3], *d; const uint32_t c = (uint32_t)((tu / 64 + 10) / 20), s = c / 100u;   /* hundredths */
    if (s < 10u) { d = n_(b, s, 1); *d++ = '.'; n_(d, c % 100u, 2); }
    else if (s < 60u) { d = n_(b, s, 1); *d++ = '.'; n_(d, c / 10u % 10u, 1); }
    else if (s < 3600u) { d = n_(b, s / 60u, 1); *d++ = ':'; n_(d, s % 60u, 2); }
    else { d = n_(b, s / 3600u, 1); *d++ = 'H'; n_(d, s / 60u % 60u, 2); }
    return b;
}
static const char *len_(int32_t tu) { char *b; if (tu < 600 * SEC || tu >= 3600 * SEC) return secs(tu); b = nb[nbi++ & 3]; { char *d = n_(b, (uint32_t)(tu / SEC / 60), 1); *d++ = 'M'; *d = 0; } return b; }   /* 13M: clear of START beside it */
static const char *notename(int m)
{
    static const char *const NN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    char *b = nb[nbi++ & 3], *d = b; const char *s = NN[m % 12];
    while (*s) *d++ = *s++;
    *d++ = (char)('0' + m / 12 - 1); *d = 0;
    return b;
}
static const char *waits(void)                                 /* what waits for the bar */
{
    switch (T.wait) {
    case C_PLAY: return "STOP AT BAR";
    case C_REC: return T.rec ? "OUT AT BAR" : "REC AT BAR";
    case C_MARK: return T.marking ? "END AT BAR" : "MARK AT BAR";
    case C_REV: return "REV AT BAR";
    case C_HALF: return "HALF AT BAR";
    case C_DOUBLE: return "DBL AT BAR";
    default: return "GO AT BAR";
    }
}

static void head(void);
static const char *kp_foot(void); static int kp_calm(void);
/* what a fader sets (faders.c). FIXED: only add to the end. ERASE is not on one until you put it there: it decides what is lost */
enum { TO_OFF, TO_IN, TO_MON, TO_TONE, TO_ATK, TO_DEC, TO_SPEED, TO_ERASE, TO_BPM, TO_WOB, TO_WRATE, FD_TOP };
static const uint8_t FD_0[16] = {TO_IN, TO_MON, TO_TONE, TO_ATK, TO_DEC, TO_SPEED};
static const char *fd_name(int to); static void fd_set(int to, int v);   /* ui.c's */
#include "host.c"
#include "faders.c"
static uint8_t fd_knob;                                        /* what a knob set last, for a fader to learn */
#include "menu.c"

/* ---- the panel ---- */
/* ---- what is kept (keep.c): the places, the levels, the clock, the voice and the settings. SPD, REV and ERASE are not: a power-on always
 * starts forwards at normal speed, and its first take can't replace what is on the tape (tape.c tape_boot) ---- */
#define KP_LEN 256u
#define KP_MAGIC 0x31524546u                                   /* "FER1" */
#define KP_POOL FE_POOL
static void kp_say(const char *s) { say_(s); }
#include "keep.c"
enum { KP_SET = 1, KP_PLACE, KP_OWN, KP_PORTS, KP_FADERS, KP_MORE };
static void kp_i32(int32_t v) { int i; for (i = 0; i < 4; i++) kp_b((int)((uint32_t)v >> 8 * i & 255u)); }
static void kp_out(void)
{
    uint32_t a; int i;
    a = kp_part(KP_SET); kp_b(S.bpm); kp_b(S.snap); kp_b(S.in); kp_b(S.mon); kp_b(S.mark); kp_b(S.early); kp_b(Vo.tone); kp_b(Vo.atk); kp_b(Vo.dec); kp_b(ui_ink); kp_b(ui_day); kp_b(keys_tape); kp_b(S.bars); kp_b(S.cin); kp_b(S.click); kp_end(a);
    { uint8_t b[OWN_N]; own_out(b); a = kp_part(KP_OWN); for (i = 0; i < (int)OWN_N; i++) kp_b(b[i]); kp_end(a); }
    a = kp_part(KP_PORTS); for (i = 0; i < HOST_PORTS; i++) kp_b(pt_.id[i]); kp_end(a);
    { uint8_t b[FD_KEPT]; fd_out(b); a = kp_part(KP_FADERS); for (i = 0; i < FD_KEPT; i++) kp_b(b[i]); kp_end(a); }
    a = kp_part(KP_MORE); for (i = 0; i < NPLACE; i++) kp_b(S.p[i].name); for (i = 0; i < 4; i++) kp_b(S.out[i]); kp_b(S.glide); kp_b(S.halt); kp_b(S.wob); kp_b(S.wrate); kp_b(S.cend); kp_b(S.cn); for (i = 0; i < NCHAIN; i++) kp_b(S.chain[i]); kp_end(a);
    a = kp_part(KP_PLACE); for (i = 0; i < NPLACE; i++) if (S.p[i].set) { kp_b(i); kp_i32(S.p[i].a); kp_i32(S.p[i].b); kp_b(S.p[i].semi + 24); kp_b(S.p[i].rev); } kp_end(a);
}
static int32_t kp_time(const uint8_t *d) { const uint32_t v = kp_r32(d); return v > (uint32_t)TAPE_END ? TAPE_END : (int32_t)v; }
static void kp_in(int tag, const uint8_t *d, uint32_t n)
{
    if (tag == KP_SET && n >= 11u) {
        S.bpm = (uint8_t)lim_(d[0], 30, 240); S.snap = d[1] & 1; S.in = (uint8_t)lim_(d[2], 0, 100); S.mon = (uint8_t)lim_(d[3], 0, 100); S.mark = d[4] ? MARK_PLACED : MARK_LIVE; S.early = (uint8_t)lim_(d[5], 0, 60);
        Vo.tone = (uint8_t)lim_(d[6], 0, 100); Vo.atk = (uint8_t)lim_(d[7], 0, 100); Vo.dec = (uint8_t)lim_(d[8], 0, 100); ui_ink = (uint8_t)(d[9] % NINK); ui_day = d[10] & 1;
        if (n >= 12u && d[11] < KEYS_N) keys_tape = d[11];     /* (an older save has none: the voice) */
        if (n >= 15u) { S.bars = (uint8_t)lim_(d[12], 0, 32); S.cin = (uint8_t)lim_(d[13], 0, 2); S.click = (uint8_t)lim_(d[14], 0, CLICK_ALL); }
    }
    if (tag == KP_OWN) own_in(d, n);
    if (tag == KP_PORTS && n >= HOST_PORTS) { int i; for (i = 0; i < HOST_PORTS; i++) pt_.id[i] = d[i]; }
    if (tag == KP_FADERS) fd_in(d, (int)n);
    if (tag == KP_MORE && n >= 18u + NCHAIN) {
        int i; for (i = 0; i < NPLACE; i++) S.p[i].name = d[i] < NNAMES ? d[i] : 0;
        for (i = 0; i < 4; i++) S.out[i] = d[8 + i] < OUT_N ? d[8 + i] : 0;
        S.glide = (uint8_t)lim_(d[12], 0, 9); S.halt = (uint8_t)lim_(d[13], 0, 9); S.wob = (uint8_t)lim_(d[14], 0, 100); S.wrate = (uint8_t)lim_(d[15], 0, 100); S.cend = d[16] & 1; S.cn = (uint8_t)lim_(d[17], 0, NCHAIN);
        for (i = 0; i < NCHAIN; i++) S.chain[i] = d[18 + i] & 63;
    }
    if (tag == KP_PLACE) for (; n >= 11u; n -= 11u, d += 11) {
        place_t *p = &S.p[d[0] % NPLACE]; p->a = kp_time(d + 1); p->b = kp_time(d + 5); if (p->b < p->a) p->b = p->a; p->semi = (int8_t)(lim_(d[9], 0, 48) - 24); p->rev = d[10] & 1; p->set = 1; }
}
void ui_boot(void)
{
    int i;
    page = PG_TAPE; sel = 0; zoom = Z_LOOP; keys_tape = 0; oct_ = 0; noted = 0; msg_t = 0; said_ = T.said; save_on = 0; tt = 0; nbi = 0;
    ld_at = ld_rip = ld_quiet = ld_cov = ld_drift = fish_ = 0; went_ = T.went; ld_stars = 4; for (i = 0; i < 4; i++) { knob_t[i] = 0; gate_[i].sec = -1; }
    for (i = 0; i < 8; i++) drop_[i].r = 0;
    for (i = 0; i < 27; i++) held_[i] = 0;
    step_at = 0; went_n = T.went; for (i = 0; i < 4; i++) { lit_n[i] = T.fired[i]; lit_t[i] = 0; }
    boot_t = .001f; about_n = 0; octu_ = help_ = 0; hk_ = hb_ = 0; menu_ = row_ = home_on = about_back = 0; save_used = 1; own_boot(); alone_ = 0; rest_ = 0; fd_boot(); fd_knob = 0; for (i = 0; i < HOST_PORTS; i++) pt_.id[i] = 0;
    (void)kp_open();
}
void ui_power(int l) { if (!l && ui_batt > 0) say_("BATTERY LOW"); ui_batt = (int8_t)l; }   /* the host's: bars 0-3, 4 on USB, -1 not known */
static int rested(void) { const int r = rest_; alone_ = 0; if (!r) return 0; rest_ = 0; page = (uint8_t)(r - 1); return 1; }   /* IDLE had brought SHORE up: a knob or a page's button only takes it away. The tape's own work as ever */
static void go_(int k) { sel = (uint8_t)k; if (save_on) { tape_cmd(C_KEEP, k); if (T.link == LINK_TAPE) say_("KEPT"); } else tape_cmd(C_GO, k); }
void ui_key(int k, int down)
{
    int i;
    boot_t = 0;
    if (k < 0 || k > 26) return;
    if (down) (void)rested();
    if (down && octu_) { help_ = (uint8_t)key_card(k); hk_ |= 1u << k; return; }
    if (down) save_used = 1;
    if (!down && hk_ >> k & 1u) { hk_ &= ~(1u << k); return; }
    for (i = 0; i < 11; i++) if (BK[i] == k) {
        held_[k] = (uint8_t)down;
        if (i == 3) { if (save_on && down && T.rolling) say_("SLOWING"); tape_cmd(C_BRAKE, down ? save_on ? 2 : 1 : 0); return; }
        if (!down) return;
        if (i > 3) { go_(i - 4); return; }
        tape_cmd(i == 0 ? C_REV : i == 1 ? C_HALF : C_DOUBLE, 0);
        return;
    }
    i = 53 + k + 12 * oct_;
    if (down) { held_[k] = (uint8_t)i; if (keys_tape == KEYS_OFF) return; note_ = (uint8_t)i; noted = 1; shore_drop(i); if (keys_tape) tape_cmd(C_SEMI, lim_(53 + k - 60 + 12 * oct_, -24, 24)); else syn_key(i, 1); }
    else if (held_[k]) { syn_key(held_[k], 0); held_[k] = 0; }   /* (the note it struck, whatever the octave is now) */
}
void ui_btn(int b, int down)
{
    const int inside = menu_;
    boot_t = 0;
    if (b < 0 || b >= B_COUNT) return;
    if (down && rested() && b != B_PLAY && b != B_REC && b != B_SEQ && b != B_SEL && b != B_SAVE) return;
    if (b == B_OCTU && !save_on) {                             /* the octave when it is let go, unless it was held for help */
        if (down) { octu_ = 1; help_ = 0; octu_t = 0; return; }
        if (!octu_) return;
        down = !h_show(); octu_ = 0;
        if (menu_) { if (down) row_set(0); return; }
    }
    if (down && octu_) { help_ = (uint8_t)(10 + b); hb_ |= 1u << b; return; }
    if (!down && hb_ >> b & 1u) { hb_ &= ~(1u << b); return; }
    if (b == B_SAVE) {                                         /* tapped: kept */
        save_on = (uint8_t)down;
        if (down) { save_used = 0; save_t = 0; } else if (!save_used && save_t < .6f) kp_tap(T.rolling || T.rec);
        return;
    }
    if (down && save_on) save_used = 1;
    if (b == B_HOME) {                                         /* let go, the tape; held, the settings, or out of them (ui_draw) */
        if (down) { home_on = 1; hold_t = 0; return; }
        if (!home_on) return;
        home_on = 0; menu_ = 0; page = PG_TAPE; return;
    }
    if (!down) return;
    if (!save_on && b == B_OCTD && (menu_ || (page == PG_ABOUT && about_back))) { if (menu_) su_back(); else { page = PG_TAPE; menu_ = 1; } about_back = 0; return; }
    if (b == B_EDIT || b == B_ENV || b == B_ARP || (b == B_GLO && !save_on)) menu_ = 0;   /* (a page's button goes to its page; the tape's work as ever) */
    if (save_on) switch (b) {
        case B_OCTD: tape_cmd(C_UNDO, 0); say_("UNDO"); return;
        case B_OCTU: ink_step(1); say_(ink_name()); return;
        case B_GLO: ui_day ^= 1; say_(ui_day ? "DAY" : "NIGHT"); return;
        case B_SEL: go_(sel); return;
        case B_REC: tape_cmd(C_PUNCH, !S.punch); say_(S.punch ? "PUNCH OFF" : "PUNCH ON"); return;
        case B_PLAY: tape_cmd(C_ZERO, 0); if (T.link == LINK_TAPE) say_("TAPE START"); return;
        default: break;
    }
    switch (b) {
    case B_EDIT: page = page == PG_PLACES && !inside ? PG_CHAIN : PG_PLACES; break;   /* (again: the page behind it) */
    case B_ENV: page = page == PG_VOICE && !inside ? PG_MOTION : PG_VOICE; break;
    case B_ARP: page = PG_SHORE; break;
    case B_GLO: page = page == PG_CLOCK && !inside ? PG_CROW : PG_CLOCK; break;
    case B_SEL: if (page == PG_CHAIN && !menu_) { if (!S.cn) say_("CHAIN IS EMPTY"); else tape_cmd(C_CHAIN, 0); } else go_(sel); break;
    case B_SEQ: tape_cmd(C_MARK, 0); break;
    case B_PLAY: tape_cmd(C_PLAY, 0); break;
    case B_REC: tape_cmd(C_REC, 0); break;
    case B_FX: tape_cmd(C_UNDO, 0); say_("UNDO"); break;
    case B_LFO: keys_tape = keys_tape == KEYS_VOICE; say_(keys_tape ? "KEYS: TAPE" : "KEYS: VOICE"); break;
    case B_OCTD: oct_ = (int8_t)lim_(oct_ - 1, -2, 2); say_("OCT"); msg[3] = ' '; { const char *s = semis(oct_); int i; for (i = 0; s[i]; i++) msg[4 + i] = s[i]; msg[4 + i] = 0; } break;
    case B_OCTU: oct_ = (int8_t)lim_(oct_ + 1, -2, 2); say_("OCT"); msg[3] = ' '; { const char *s = semis(oct_); int i; for (i = 0; s[i]; i++) msg[4 + i] = s[i]; msg[4 + i] = 0; } break;
    default: break;
    }
}
/* the faders (faders.c): what each number sets */
static const char *fd_name(int to) { static const char *const N[FD_TOP] = {"OFF", "IN LEVEL", "MONITOR", "KEYS TONE", "KEYS ATTACK", "KEYS DECAY", "SPEED", "ERASE", "BPM", "WOBBLE", "WOBBLE RATE"}; return N[to >= 0 && to < FD_TOP ? to : 0]; }
static void fd_set(int to, int v)
{
    const int pc = (v * 100 + 63) / 127;
    switch (to) {
    case TO_IN: tape_cmd(C_IN, pc); break;
    case TO_MON: tape_cmd(C_MON, pc); break;
    case TO_TONE: Vo.tone = (uint8_t)pc; break;
    case TO_ATK: Vo.atk = (uint8_t)pc; break;
    case TO_DEC: Vo.dec = (uint8_t)pc; break;
    case TO_SPEED: { const int s = (v * 48 + 64) / 128 - 24; if (s != S.semi) tape_cmd(C_SEMI, s); break; }   /* its middle is normal speed */
    case TO_ERASE: tape_cmd(C_ERASE, pc); break;
    case TO_WOB: tape_cmd(C_WOB, pc); break;
    case TO_WRATE: tape_cmd(C_WRATE, pc); break;
    case TO_BPM: tape_cmd(C_BPM, 30 + (v * 210 + 63) / 127); break;
    default: break;
    }
}
static int step_(int v, int d) { return lim_(v + 2 * d * ui_spin, 0, 100); }   /* (a fast turn goes further) */
void ui_enc(int e, int d)
{
    static const char *const ZN[NZOOM] = {"CLOSE", "A MINUTE", "TEN MINUTES", "THE TAPE"};
    int k = e - K_1;
    if (!d) return;
    boot_t = 0;
    if (rested()) return;
    if (octu_) { if (e >= 0 && e < K_COUNT) help_ = (uint8_t)(1 + e); return; }
    d = lim_(d, -21, 21); save_used = 1;
    if (menu_) { menu_enc(e, d); return; }
    if (e == K_SELECT) { if (save_on) page = (uint8_t)lim_(page + d, 0, PG_CROW); else sel = (uint8_t)lim_(sel + d, 0, NPLACE - 1); return; }
    if (e == K_ALGO) { zoom = (uint8_t)lim_(zoom + d, 0, NZOOM - 1); say_(ZN[zoom]); return; }
    if (e == K_PRESETS) { if (save_on && T.loop) say_("LOOP OFF"); tape_cmd(save_on ? C_WIND : C_ALONG, d); return; }
    if (k < 0 || k > 3) return;
    if (page == PG_ABOUT) { if (!k) about_n = about_to(about_n, d); else if (k == 1 && about_n == 3) host_turn(d > 0 ? 1 : -1); return; }   /* right: the manual, then the mark; left: back */
    knob_t[k] = 0.9f;
    if (save_on && page == PG_PLACES && !k) { knob_t[0] = 0; tape_cmd(C_NAME, TO(sel, d > 0 ? 1 : -1)); return; }
    if (save_on && page == PG_TAPE && k < 2) { knob_t[k] = 0; if (T.loop) say_(k ? "LOOP END" : "LOOP START"); tape_cmd(k ? C_LB : C_LA, S.snap ? d : lim_(d * ui_spin, -32, 32)); return; }   /* the loop that plays */
    { static const uint8_t TA[4] = {TO_SPEED, TO_ERASE, TO_IN, TO_MON}; const int t = page == PG_TAPE ? TA[k] : page == PG_VOICE && k ? TO_TONE + k - 1 : page == PG_CLOCK && !k ? TO_BPM : page == PG_MOTION && k > 1 ? TO_WOB + k - 2 : 0; if (t) fd_knob = (uint8_t)t; }
    switch (page * 4 + k) {
    case PG_TAPE * 4: tape_cmd(C_SEMI, S.semi + d); break;
    case PG_TAPE * 4 + 1: tape_cmd(C_ERASE, lim_(S.erase + 2 * d, 0, 100));   /* (never faster than your hand: it decides what is lost) */ break;
    case PG_TAPE * 4 + 2: tape_cmd(C_IN, step_(S.in, d)); break;
    case PG_TAPE * 4 + 3: tape_cmd(C_MON, step_(S.mon, d)); break;
    case PG_PLACES * 4: tape_cmd(C_PA, TO(sel, lim_(d * ui_spin, -100, 100))); break;
    case PG_PLACES * 4 + 1: tape_cmd(C_PB, TO(sel, lim_(d * ui_spin, -100, 100))); break;
    case PG_PLACES * 4 + 2: tape_cmd(C_PS, TO(sel, d)); break;
    case PG_PLACES * 4 + 3: tape_cmd(C_PR, TO(sel, d)); break;
    case PG_VOICE * 4: keys_tape = (uint8_t)lim_(keys_tape + (d > 0 ? 1 : -1), 0, KEYS_N - 1); break;
    case PG_VOICE * 4 + 1: Vo.tone = (uint8_t)step_(Vo.tone, d); break;
    case PG_VOICE * 4 + 2: Vo.atk = (uint8_t)step_(Vo.atk, d); break;
    case PG_VOICE * 4 + 3: Vo.dec = (uint8_t)step_(Vo.dec, d); break;
    case PG_CLOCK * 4: tape_cmd(C_BPM, S.bpm + d * ui_spin); break;
    case PG_CLOCK * 4 + 1: tape_cmd(C_SNAP, d > 0); break;
    case PG_CLOCK * 4 + 2: { int b = S.bars; b = d > 0 ? (b ? b * 2 : 1) : b / 2; tape_cmd(C_BARS, lim_(b, 0, 32)); break; }   /* by hand, 1, 2, 4 .. 32 */
    case PG_CLOCK * 4 + 3: tape_cmd(C_CIN, lim_(S.cin + (d > 0 ? 1 : -1), 0, 2)); break;
    case PG_CHAIN * 4: step_at = (uint8_t)lim_(step_at + (d > 0 ? 1 : -1), 0, S.cn < NCHAIN ? S.cn : NCHAIN - 1); break;
    case PG_CHAIN * 4 + 1: tape_cmd(C_CP, TO(step_at, d > 0 ? 1 : -1)); break;
    case PG_CHAIN * 4 + 2: tape_cmd(C_CT, TO(step_at, d > 0 ? 1 : -1)); break;
    case PG_CHAIN * 4 + 3: tape_cmd(C_CE, d > 0); break;
    case PG_MOTION * 4: tape_cmd(C_GLIDE, lim_(S.glide + (d > 0 ? 1 : -1), 0, 9)); break;
    case PG_MOTION * 4 + 1: tape_cmd(C_HALT, lim_(S.halt + (d > 0 ? 1 : -1), 0, 9)); break;
    case PG_MOTION * 4 + 2: tape_cmd(C_WOB, step_(S.wob, d)); break;
    case PG_MOTION * 4 + 3: tape_cmd(C_WRATE, step_(S.wrate, d)); break;
    case PG_CROW * 4: case PG_CROW * 4 + 1: case PG_CROW * 4 + 2: case PG_CROW * 4 + 3: tape_cmd(C_OUT, TO(k, d > 0 ? 1 : -1)); break;
    default: knob_t[k] = 0; break;
    }
}

/* ---- the screen ---- */
static void head(void)                                         /* what it is doing, and where the tape is */
{
    const char *t = T.link == LINK_TAPE ? clock_(T.at) : "-:--:--"; const int x = 120 - tw(t); int k;
    fill(0, 0, 120, 9, 0);
    if (msg_t > 0) inv(msg, 1, 1, 1);
    else if (T.wait) { if ((int)(tt * 4.f) & 1) inv(waits(), 1, 1, 7); else text(waits(), 1, 1, 1); }
    else if (T.count) { static char b[10] = "REC IN "; *n_(b + 7, T.count, 1) = 0; inv(b, 1, 1, 7); }
    else if (T.armed) { if ((int)(tt * 4.f) & 1) inv("PUNCH IN", 1, 1, 7); else text("PUNCH IN", 1, 1, 1); }
    else if (T.rec) { static char b[8] = "REC"; b[3] = T.left ? ' ' : 0; if (T.left) *n_(b + 4, T.left, 1) = 0; inv(b, 1, 1, 7); }
    else if (T.marking) text("LOOP FROM", 1, 1, 1);
    else if (T.link == LINK_ASKING) text("ASKING W/", 1, 1, 1);
    else if (T.chain && !menu_) { static char b[12] = "CHAIN "; *n_(b + 6, T.chain, 1) = 0; text(b, 1, 1, 1); }
    else text(menu_ == 3 ? "MONITOR" : menu_ == 4 ? "FADERS" : menu_ ? "SETTINGS" : "FERRIC", 1, 1, 1);
    if (T.rolling) for (k = 0; k < 4; k++) { const int back = T.rolling && tape_rate() < 0; fill(x - 7 + (back ? 3 - k : k), 1 + k, 1, 7 - 2 * k, 1); }
    text(t, x, 1, T.link == LINK_TAPE ? 1 : 2);
    fill(0, 9, 120, 1, 1);
}
#define Y0 66
#define Y1 86
static void map_view(void)
{
    static const int32_t STEP[] = {SEC / 10, SEC / 4, SEC / 2, SEC, 5 * SEC, 10 * SEC, 30 * SEC, 60 * SEC, 300 * SEC, 600 * SEC, 1800 * SEC, 3600 * SEC};
    static const char *const ZW[NZOOM] = {"LOOP", "1 MIN", "10 MIN", "ALL"};
    int32_t tpp = zoom == Z_ALL ? 90 * SEC : zoom == Z_10M ? 5 * SEC : SEC / 2, at = T.at, t, st; int x, y, k, last = -20;
    if (zoom == Z_LOOP && T.loop && T.b - T.a < 45 * SEC) tpp = (T.b - T.a) / 90;
    if (tpp < TU) tpp = TU;
    for (x = 0; x < 120; x++) {                                /* the tape, passing the head */
        t = at / tpp + x - 60;                                 /* (a column of the tape itself, so its grain goes by with it) */
        if (t < 0 || t > TAPE_END / tpp) continue;
        { const int32_t t0 = t * tpp; const int in = !T.loop || (t0 >= T.a - tpp / 2 && t0 < T.b); int32_t s = t0 / SEC; int on = 0;
          for (k = 0; k < 90 && !on && s * SEC < t0 + tpp; k++, s++) on = tape_heard(s);
          if (!k) on = tape_heard(s);
          px(x, Y0, in ? 1 : 3); px(x, Y1, in ? 1 : 3);
          for (y = Y0 + 2; y < Y1 - 1; y++) if (on ? !((t + y) & 1) : !(t % 6) && y % 4 == 0) px(x, y, on && in ? MD(1) : 3); }
    }
    for (k = 0; k < 11 && STEP[k] < 15 * tpp; k++) {}
    st = STEP[k];
    for (t = (at - 60 * tpp) / st; t <= (at + 60 * tpp) / st; t++) if (t >= 0 && t <= TAPE_END / st) { x = 60 + (int)(t * (st / tpp) + t * (st % tpp) / tpp - at / tpp); fill(x, Y1 + 2, 1, 2, 2); }
    if (T.loop || T.marking) {
        x = 60 + (int)((T.a - at) / tpp); fill(x, Y0 - 3, 1, Y1 - Y0 + 7, MC(2)); fill(x, Y0 - 3, 4, 1, MC(2));
        if (T.loop) { x = 60 + (int)((T.b - at) / tpp); fill(x, Y0 - 3, 1, Y1 - Y0 + 7, MC(2)); fill(x - 3, Y0 - 3, 4, 1, MC(2)); }
    }
    { int o[NPLACE], n = 0, i, j, near = S.p[sel].set ? lim_(S.p[sel].a / tpp - at / tpp + 60, -99, 999) : -99;                              /* the places, in the tape's order; two too near: the one chosen, else the first */
      for (k = 0; k < NPLACE; k++) if (S.p[k].set) { for (i = n++; i && S.p[o[i - 1]].a > S.p[k].a; i--) o[i] = o[i - 1]; o[i] = k; }
      for (j = 0; j < n; j++) { char d[2]; k = o[j]; t = S.p[k].a / tpp - at / tpp + 60; if (t < 3 || t > 116) continue; x = (int)t; if (k != sel && (x - last < 9 || (x > near - 9 && x < near + 9))) continue; last = x;
        d[0] = (char)('1' + k); d[1] = 0; if (k == sel) inv(d, x - 2, 53, MC(k)); else text(d, x - 2, 53, MD(k)); fill(x, 62, 1, 3, k == sel ? MC(k) : MD(k)); } }
    fill(60, Y0 - 1, 1, Y1 - Y0 + 3, 7); fill(58, Y0 - 3, 5, 1, 7); fill(59, Y0 - 2, 3, 1, 7);   /* the head */
    if (T.rec) fill(58, Y0, 5, Y1 - Y0 + 1, 7);
    text(ZW[zoom == Z_LOOP && !(T.loop && T.b - T.a < 45 * SEC) ? Z_1M : zoom], 2, 93, 2);   /* (CLOSE with no loop: a minute) */
    if (S.punch) text("PUNCH", 46, 93, T.loop ? 7 : 2); else if (S.bars && zoom < Z_10M) { static char b[10]; char *d = n_(b, S.bars, 1); *d++ = ' '; *d++ = 'B'; *d++ = 'A'; *d++ = 'R'; if (S.bars > 1) *d++ = 'S'; *d = 0; mid(b, 93, 2); }   /* what REC will do */
    if (T.loop) { const char *s = secs(T.b - T.a); text(s, 118 - tw(s), 93, MC(2)); }
    /* all three hours: what has been recorded, the places, the window, the head */
    for (x = 0; x < 118; x++) { int on = 0; for (k = 0; k < 92 && !on; k++) on = tape_heard(x * 92 + k); if (on) px(1 + x, 105, MC(1)); else if (!(x & 1)) px(1 + x, 105, 3); }
    for (k = 0; k < NPLACE; k++) if (S.p[k].set) px(1 + (int)(S.p[k].a / SEC / 92), 103, k == sel ? MC(k) : MD(k));
    x = 1 + (int)(at / SEC / 92); fill(x, 104, 1, 3, 7);
}
static void first_words(void)                                  /* before the tape is found: what to do */
{
    const int other = (int)((tt > BOOT_S ? tt - BOOT_S : 0) * .3f) & 1;                  /* two lines under the tape, by turns */
    strip(1.f);
    if (!crow_here) { mid("NO CROW ON USB", 54, 1); mid("HOLD HOME: HOST ON", 95, 1); return; }
    mid(T.link == LINK_NONE ? "W/ DIDN'T ANSWER" : "SET W/ TO TAPE", 54, 1);
    if (T.link == LINK_NONE) mid(other ? "THEN PRESS PLAY" : "SET IT TO TAPE", 95, 1);
    else mid(other ? "CROW'S SCRIPT STOPS" : "THEN PRESS PLAY", 95, other ? 2 : 1);
}
static void places_view(void)
{
    int k;
    for (k = 0; k < NPLACE; k++) {
        const place_t *p = &S.p[k]; const int x = k < 4 ? 3 : 64, y = 54 + (k & 3) * 14; char d[2]; d[0] = (char)('1' + k); d[1] = 0;
        if (k == sel) inv(d, x, y, MC(k)); else text(d, x, y, p->set ? MC(k) : MD(k));
        if (!p->set) { text("-", x + 11, y, 3); continue; }
        text(p->name ? PNAME[p->name % NNAMES] : clock_(p->a), x + 11, y, k == T.place ? MC(k) : MD(k));
        if (p->b > p->a) { int w = (int)((p->b - p->a) / (SEC / 5)); fill(x + 11, y + 9, lim_(w, 2, 41), 1, k == T.place ? MC(k) : MD(k)); }
    }
}
static void voice_view(void)
{
    int i;
    for (i = 0; i < 16; i++) { const int x = 4 + i * 7, on = held_[WK[i]] != 0; if (on) fill(x, 86, 6, 18, MC(i)); else frame(x, 86, 6, 18, MD(i)); }
    if (keys_tape == KEYS_OFF) text("THE KEYS ARE OFF", 12, 62, 2);
    else if (keys_tape) { text("KEYS TURN THE TAPE", 6, 54, 2); if (T.link == LINK_TAPE) { const char *s = semis(S.semi); big(s, 60 - tw(s), 66, 1, 2); } }
    else if (noted) { const char *s = notename(note_); big(s, 60 - tw(s), 60, 1, 2); }
    else text("PLAY THE WHITE KEYS", 3, 62, 2);
}
static void clock_view(void)
{
    int i; const int at = T.rolling || T.bar ? T.bar >> 4 : -1;
    for (i = 0; i < 16; i++) { const int x = 4 + i * 7, h = i & 3 ? 8 : 14; if (i <= at) fill(x, 82 - h, 6, h, MC(i >> 2)); else frame(x, 82 - h, 6, h, MD(i >> 2)); }
    mid(S.snap ? "MOVES WAIT FOR 1" : "MOVES COME AT ONCE", 92, 2);
}
static void chain_view(void)                                   /* the steps: the place, and a dot for each time round */
{
    int i, j;
    for (i = 0; i < NCHAIN && i <= S.cn; i++) {
        const int x = 1 + i % 6 * 20, y = i < 6 ? 54 : 82, k = S.chain[i] & 7, on = T.chain == i + 1; char d[2]; d[0] = (char)('1' + k); d[1] = 0;
        if (i == S.cn) { if (i == step_at) frame(x, y, 18, 24, 7); text("+", x + 7, y + 8, i == step_at ? 7 : 3); break; }
        if (on) fill(x, y, 18, 24, MC(k));
        frame(x, y, 18, 24, i == step_at ? 7 : S.p[k].set ? MC(k) : 3);
        text(d, x + 7, y + 5, on ? 0 : S.p[k].set ? MC(k) : 3);
        for (j = 0; j <= S.chain[i] >> 3; j++) fill(x + 2 + j % 4 * 4, y + 16 + j / 4 * 3, 2, 2, on ? 0 : MD(k));
    }
    if (S.cn < 6) mid(S.cn ? T.chain ? "SEL LETS IT GO" : "SEL PLAYS IT" : "KNOB 2 ADDS A PLACE", 90, 2);
}
static const char *tenths(int ms) { char *b = nb[nbi++ & 3], *d; if (ms < 100) { b[0] = '.'; b[1] = '0'; b[2] = '5'; b[3] = 0; return b; } d = n_(b, (uint32_t)ms / 1000u, 1); if (ms % 1000) { *d++ = '.'; *d++ = (char)('0' + ms / 100 % 10); } *d = 0; return b; }
static void motion_view(void)                                  /* the wobble, as it goes by; flat without one */
{
    int x;
    for (x = 0; x < 120; x++) { const int y = 72 - (int)(turn_sin((float)x * .004f * (1.f + (float)S.wrate * .08f) + (T.rolling ? tt * .2f : 0)) * (float)S.wob * .14f); fill(x, y, 1, 2, MC(2)); if (!(x & 3)) px(x, 72, 3); }
    mid("SAVE + BLACK KEY 4", 90, 2); mid("SLOWS TO A STOP", 100, 2);
}
static const char *const OUTN[OUT_N] = {"OFF", "BEAT", "8TH", "16TH", "BAR", "LOOP", "GO", "PLAY", "REC", "RAMP"};
static void crow_view(void)                                    /* what each output does, flashing as it does it */
{
    static const char *const W_[OUT_N] = {"NOTHING", "A PULSE A BEAT", "TWO A BEAT", "FOUR A BEAT", "A PULSE A BAR", "AT THE LOOP'S 1", "AT A NEW PLACE", "UP WHILE IT ROLLS", "UP WHILE IT RECS", "0-5V OVER A LOOP"};
    int i;
    for (i = 0; i < 4; i++) {
        const int y = 56 + 13 * i, m = S.out[i] % OUT_N; char d[2]; d[0] = (char)('1' + i); d[1] = 0;
        if (lit_t[i] > 0) inv(d, 4, y, 7); else text(d, 4, y, m ? MC(i) : 2);
        text(W_[m], 14, y, m ? MC(i) : 3);
    }
}
static void mark_view(void)
{
    uint32_t i = 0; int n = 0, k;
    while (i < sizeof MARK && n < 120 * 120) {
        const uint8_t c = MARK[i++]; int left = c < 128 ? c + 1 : c - 126;
        for (; left; left--) { const uint8_t b = MARK[i]; for (k = 0; k < 8; k += 2) if (n < 120 * 120) fb[n++] = b >> k & 3; if (c < 128) i++; }
        if (c >= 128) i++;
    }
}
static void about(void)
{
    static const char *const BY[] = {"BY THEO DAINIS", "ON TESSERA'S", "PLATFORM, FROM", "MELODEE, FELUCCA"};
    char b[10] = "LOAD "; int i; char *d;
    big("FERRIC", 60 - tw("FERRIC"), 14, 1, 2); mid(FE_BUILD, 34, 1);
    d = n_(b + 5, host_cpu, 1); *d++ = '%'; *d = 0; mid(b, 45, 2); dash(56);
    for (i = 0; i < 4; i++) mid(BY[i], 61 + i * 10, i ? 2 : 1);
    mid((int)(tt * .3f) & 1 ? "GPL-3.0" : host_on ? "KNOB 1 > USB HOST" : "KNOB 1 > MANUAL", 101, 2);
}
static void about_qr(void)                                     /* the manual, for a phone: dark on light, day and night */
{
    const int on = ui_day ? 1 : 0, off = ui_day ? 0 : 1; int x, y;
    fill(0, 0, 120, 120, off);
    for (y = 0; y < ABOUT_QR_N; y++) for (x = 0; x < ABOUT_QR_N; x++) if (ABOUT_QR[y] >> (ABOUT_QR_N - 1 - x) & 1u) fill(16 + x * 3, 12 + y * 3, 3, 3, on);
    mid("KNOB 1 > THE MARK", 112, on);
}
static void dials(void)
{
    const place_t *p = &S.p[sel];
    switch (page) {
    case PG_TAPE: dial(0, "SPD", semis(S.semi), (S.semi + 24) * 1000 / 48); dial(1, "ERASE", num(S.erase), S.erase * 10); dial(2, "IN", num(S.in), S.in * 10); dial(3, "MON", num(S.mon), S.mon * 10); break;
    case PG_PLACES:
        if (!p->set) { char t[] = "PLACE 1 IS EMPTY"; t[6] = (char)('1' + sel); text(t, 3, 16, 1); text("HOLD SAVE, PRESS SEL", 1, 29, 2); break; }
        dial(0, "START", secs(p->a), (int)(p->a / (TAPE_END / 1000))); dial(1, "LEN", p->b > p->a ? len_(p->b - p->a) : "-", p->b > p->a ? lim_((int)((p->b - p->a) / (SEC / 50)), 0, 1000) : 0);
        dial(2, "SPD", semis(p->semi), (p->semi + 24) * 1000 / 48); list(3, "DIR", p->rev ? "REV" : "FWD"); break;
    case PG_VOICE: list(0, "KEYS", KEYSN[keys_tape]); dial(1, "TONE", num(Vo.tone), Vo.tone * 10); dial(2, "ATK", num(Vo.atk), Vo.atk * 10); dial(3, "DEC", num(Vo.dec), Vo.dec * 10); break;
    case PG_CLOCK: dial(0, "BPM", num(S.bpm), (S.bpm - 30) * 1000 / 210); list(1, "SNAP", S.snap ? "ON" : "OFF"); list(2, "REC", S.bars ? num(S.bars) : "FREE"); list(3, "COUNT", S.cin ? num(S.cin) : "OFF"); break;
    case PG_CHAIN: list(0, "STEP", num(step_at + 1)); list(1, "PLACE", step_at < S.cn ? num((S.chain[step_at] & 7) + 1) : "-"); list(2, "REPS", step_at < S.cn ? num((S.chain[step_at] >> 3) + 1) : "-"); list(3, "END", S.cend ? "STOP" : "LOOP"); break;
    case PG_MOTION: { static const uint16_t G[10] = {0, 50, 100, 200, 400, 800, 1500, 3000, 6000, 10000}, H[10] = {100, 200, 400, 800, 1200, 2000, 3000, 4000, 6000, 8000};   /* tape.c's */
        list(0, "GLIDE", S.glide ? tenths(G[S.glide % 10]) : "OFF"); list(1, "STOP", tenths(H[S.halt % 10])); dial(2, "WOB", num(S.wob), S.wob * 10); dial(3, "RATE", num(S.wrate), S.wrate * 10); break; }
    case PG_CROW: { int i; for (i = 0; i < 4; i++) { static const char *const N[4] = {"OUT1", "OUT2", "OUT3", "OUT4"}; list(i, N[i], OUTN[S.out[i] % OUT_N]); } break; }
    default: return;
    }
    dash(50);
}
static void lights(void)
{
    static const uint8_t PB[PG_COUNT] = {B_HOME, B_EDIT, B_ENV, B_ARP, B_GLO, B_EDIT, B_ENV, B_GLO, B_HOME};
    const int blink = (int)(tt * 4.f) & 1; int i;
    for (i = 0; i < 16; i++) led_key[WK[i]] = held_[WK[i]] ? 2 : (WK[i] + 5) % 12 == 0 ? 1 : 0;
    led_key[BK[0]] = S.rev ? 2 : 1; led_key[BK[1]] = led_key[BK[2]] = T.loop ? 1 : 0; led_key[BK[3]] = T.brake ? 2 : 1;
    for (i = 0; i < 7; i++) led_key[BK[4 + i]] = !S.p[i].set ? 0 : T.place == i ? 2 : 1;
    for (i = 0; i < B_COUNT; i++) led_btn[i] = 1;
    led_btn[menu_ ? B_HOME : PB[page]] = 2; led_btn[B_LFO] = keys_tape == KEYS_TAPE ? 2 : keys_tape == KEYS_OFF ? 0 : 1;
    led_btn[B_PLAY] = T.wait == C_PLAY ? blink * 2 : T.rolling ? 2 : 1;
    led_btn[B_REC] = T.wait == C_REC || T.count || T.armed ? blink * 2 : T.rec ? 2 : 1;
    led_btn[B_SEQ] = T.wait == C_MARK || T.marking ? blink * 2 : T.loop ? 2 : 1;
}
#ifdef FE_WIDE
#include "site.c"
#endif
void ui_draw(void)
{
    static const char *const SAID[] = {"", "NO CROW", "NO TAPE", "REC ENDS", "EMPTY", "TOO SHORT", "NO LOOP", "NOT WHILE REC", "REC DONE", "CHAIN DONE"};
    const float dt = 1.f / 30.f; int i;
    tt += dt; if (tt > 60000.f) tt = 0;
    if (said_ != T.said) { said_ = T.said; if (T.say < sizeof SAID / sizeof *SAID) say_(SAID[T.say]); }
    for (i = 0; i < 4; i++) if (knob_t[i] > 0) knob_t[i] -= dt;
    for (i = 0; i < 4; i++) { if (lit_n[i] != T.fired[i]) { lit_n[i] = T.fired[i]; lit_t[i] = .12f; } else if (lit_t[i] > 0) lit_t[i] -= dt; }
    if (went_n != T.went) { went_n = T.went; if (T.place >= 0 && S.p[T.place].name) say_(PNAME[S.p[T.place].name % NNAMES]); }
    if (step_at > S.cn || step_at >= NCHAIN) step_at = S.cn < NCHAIN ? S.cn : NCHAIN - 1;
    if (msg_t > 0) msg_t -= dt;
    if (save_on && save_t < 9.f) save_t += dt;
    kp_frame(dt, T.rolling || T.rec);
    if (host_on) hw_.crow = crow_here != 0;
    { const char *q = host_news(host_on); if (q) say_(q); }                /* the USB port, as a host: what came or went */
    if (about_n == 3 && !host_on) about_n = 0;
    { const int f = fd_frame(save_on, menu_ == 4, fd_knob); if (f != FD_NOTHING) { say_(fd_say); if (f != FD_MOVED) save_used = 1; } }
    if (octu_ && octu_t < 9.f) octu_t += dt;
    if (home_on && (hold_t += dt) >= .4f) { home_on = 0; if (page == PG_ABOUT) page = PG_TAPE; su_hold(); }
    alone_ = menu_ || save_on || home_on || octu_ || boot_t > 0 ? 0 : alone_ + dt;
    if (Own.idle && alone_ > 60.f && !rest_ && page != PG_SHORE) { rest_ = (uint8_t)(page + 1); page = PG_SHORE; }
#ifdef FE_TEST
    txn = 0;
#endif
    for (i = 0; i < FE_FB; i++) fb[i] = 0;
    shore_step(dt); shore_sky(dt);
    lights();
#ifdef FE_WIDE
    if (ui_view) { site_view(); return; }
#endif
    if (boot_t > 0) { boot_view(boot_t); boot_t += dt; if (boot_t >= BOOT_S) boot_t = 0; return; }
    if (h_show()) { help_view(); return; }
    if (menu_) { menu_view(); return; }
    if (page == PG_ABOUT && about_n) { if (about_n == 3) usb_view(); else if (about_n == 1) about_qr(); else mark_view(); return; }
    dials();
    switch (page) {
    case PG_TAPE: if (T.link == LINK_TAPE) map_view(); else first_words(); break;
    case PG_PLACES: places_view(); break;
    case PG_VOICE: voice_view(); break;
    case PG_SHORE: shore_view(); break;
    case PG_CLOCK: clock_view(); break;
    case PG_CHAIN: chain_view(); break;
    case PG_MOTION: motion_view(); break;
    case PG_CROW: crow_view(); break;
    default: about(); break;
    }
    head(); foot(page);
}
