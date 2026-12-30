/* SPDX-License-Identifier: GPL-3.0-only
 * The settings: Ferric's own rows, for setup.c's list. SAVE tapped keeps them, with the places. PLAY, REC, SEQ and the keys work the tape meanwhile, and the
 * header stays: its time, and REC. No crow's clock or notes here, so no second list: crow is there for W/. Part of ui.c's unit. */
static const uint8_t SU_A[] = {SU_COLOR, SU_DAY, SU_HOST, SU_KEYS, SU_CLICK, SU_PUNCH, SU_MARK, SU_EARLY, SU_ACCEL, SU_LIGHTS, SU_DARK, SU_IDLE, SU_BATT, SU_FADERS, SU_MON, SU_ABOUT}, SU_B[1] = {SU_HOST};
#define SU_NB 1
#define SU_COLORS "THE SCREEN'S INK, OR A MOSAIC: FOUR, FOR THE KNOBS, THE PLACES AND THE TAPE. ALSO SAVE + OCT+."
#define SU_SHEET ink_sheet()
#define SU_PICTURE "SHORE"
#define SU_SEL 7
#define SU_HEAD head()
#define SU_NO_MIDI_OUT
#define su_foot kp_foot
#define SU_QUIET kp_calm()
static void su_link(int y)                                     /* MONITOR: W/, in the place of MIDI OUT */
{
    text("W/", 2, y, 2); text(T.link == LINK_TAPE ? "ON TAPE" : T.link == LINK_NONE ? "NO ANSWER" : T.link == LINK_ASKING ? "ASKING" : "NOT ASKED YET", 2, y + 10, 1);
}
static const char *su_host(void) { return T.link == LINK_TAPE ? "W/ IS ON TAPE" : T.link == LINK_NONE ? "W/: NO ANSWER" : T.link == LINK_ASKING ? "W/: ASKING" : "W/: NOT ASKED YET"; }
static uint8_t su_to(int v, int d, int lo, int hi);
static const char *su_value(int r)
{
    static char b[8]; char *d;
    switch (r) {
    case SU_COLOR: return ink_name();
    case SU_DAY: return ui_day ? "DAY" : "NIGHT";
    case SU_KEYS: return KEYSN[keys_tape];
    case SU_CLICK: return S.click == CLICK_ALL ? "ALL" : S.click ? "PLAY" : "OFF";
    case SU_PUNCH: return S.punch ? "ON" : "OFF";
    case SU_MARK: return S.mark == MARK_LIVE ? "LIVE" : "PUT";
    case SU_EARLY: if (S.mark != MARK_LIVE) return "-"; d = n_(b, S.early, 1); d[0] = ' '; d[1] = 'M'; d[2] = 'S'; d[3] = 0; return b;
    default: return 0;
    }
}
static int su_change(int r, int d)
{
    switch (r) {
    case SU_COLOR: ink_step(d ? d : 1); break;
    case SU_DAY: ui_day = su_to(ui_day, d, 0, 1); break;
    case SU_KEYS: keys_tape = su_to(keys_tape, d, 0, KEYS_N - 1); break;
    case SU_CLICK: tape_cmd(C_CLICK, su_to(S.click, d, 0, CLICK_ALL)); break;
    case SU_PUNCH: tape_cmd(C_PUNCH, su_to(S.punch, d, 0, 1)); break;
    case SU_MARK: tape_cmd(C_HOW, d ? d > 0 : S.mark == MARK_LIVE); break;
    case SU_EARLY: if (S.mark == MARK_LIVE) tape_cmd(C_EARLY, d ? lim_(S.early + d, 0, 60) : S.early >= 60 ? 0 : lim_(S.early + 5, 0, 60)); break;
    case SU_ABOUT: if (d >= 0) { menu_ = 0; page = PG_ABOUT; about_n = 0; about_back = 1; } break;
    default: return 0;
    }
    return 1;
}
static int su_outs(int o, char *b) { (void)o; (void)b; return 0; }
#include "setup.c"
