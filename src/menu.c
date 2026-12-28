/* SPDX-License-Identifier: GPL-3.0-only
 * The settings: HOME held, Tessera's list, as Achuma's: what is set once and left alone. KNOB 1, SELECT or PRESETS a row, KNOB 2 its value, OCT+ the
 * next value or in, OCT- back, SAVE tapped keeps them, with the places. PLAY, REC, SEQ and the keys work the tape meanwhile. Part of ui.c's unit. To add a row: an M_, its line in ROW,
 * row_value, row_set. */
enum { M_COLOR, M_DAY, M_HOST, M_MARK, M_EARLY, M_ABOUT, ROWS };
static const struct { const char *name, *a, *b; } ROW[ROWS] = {
    {"COLOR", "THE SCREEN'S INK.", "ALSO SAVE + OCT+"}, {"DAY OR NIGHT", "ON PAPER, OR ON", "BLACK. SAVE + GLO"}, {"USB HOST", 0, 0}, {"LOOP MARK", 0, 0},
    {"MARK EARLY", "FOR LIVE: SENT THIS", "FAR AHEAD"}, {"ABOUT", "WHO MADE IT, THE", "BUILD, THE MANUAL"}};
static const char *row_value(int i)
{
    static char b[8];
    switch (i) {
    case M_COLOR: return ink_name();
    case M_DAY: return ui_day ? "DAY" : "NIGHT";
    case M_HOST: return host_on ? "ON" : host_wants ? "..." : "OFF";
    case M_MARK: return S.mark == MARK_LIVE ? "LIVE" : "PUT";
    case M_EARLY: { char *d; if (S.mark != MARK_LIVE) return "-"; d = n_(b, S.early, 1); d[0] = ' '; d[1] = 'M'; d[2] = 'S'; d[3] = 0; return b; }
    default: return ">";
    }
}
static void row_set(int d)                                     /* d 0: OCT+, the next one round */
{
    switch (row_) {
    case M_COLOR: ink_step(d ? d > 0 ? 1 : -1 : 1); break;
    case M_DAY: ui_day = d ? d > 0 : !ui_day; break;
    case M_HOST: host_wants = d ? d > 0 : !host_wants; break;
    case M_MARK: tape_cmd(C_HOW, d ? d > 0 : S.mark == MARK_LIVE); break;
    case M_EARLY: if (S.mark == MARK_LIVE) tape_cmd(C_EARLY, d ? lim_(S.early + d, 0, 60) : S.early >= 60 ? 0 : lim_(S.early + 5, 0, 60)); break;
    default: if (d >= 0) { menu_ = 0; page = PG_ABOUT; about_t = 0; about_n = 0; about_back = 1; } break;
    }
}
static void menu_enc(int e, int d)
{
    if (e == K_1 || e == K_SELECT || e == K_PRESETS) row_ = (uint8_t)lim_(row_ + (d > 0 ? 1 : -1), 0, ROWS - 1);
    else if (e == K_2) row_set(d);
}
static void menu_view(void)
{
    const int live = S.mark == MARK_LIVE; int i;
    head();                                                    /* the tape rolls on: its time, and REC, stay in sight */
    for (i = 0; i < ROWS; i++) {
        const char *v = row_value(i); const int y = 12 + 11 * i, on = i == row_;
        if (on) fill(0, y, 120, 10, 7);
        text(ROW[i].name, 2, y + 2, on ? 0 : 1); text(v, 118 - tw(v), y + 2, on ? 0 : 2);
    }
    dash(80);
    if (row_ == M_HOST) { text(crow_here ? "CROW IS HERE" : host_on ? "CROW: NOT FOUND" : "OFF AT POWER-ON", 2, 85, 1); text(T.link == LINK_TAPE ? "W/ IS ON TAPE" : T.link == LINK_NONE ? "W/: NO ANSWER" : T.link == LINK_ASKING ? "W/: ASKING" : "W/: NOT ASKED YET", 2, 96, 1); }
    else if (row_ == M_MARK) { text(live ? "ENDS ARE SET AS THE" : "ENDS ARE PUT THERE", 2, 85, 1); text(live ? "HEAD PASSES" : "AFTER: IT JUMPS", 2, 96, 1); }
    else { text(ROW[row_].a, 2, 85, 1); text(ROW[row_].b, 2, 96, 1); }
    fill(0, 109, 120, 1, 1); text(kp_foot(), 2, 112, 2);
}
