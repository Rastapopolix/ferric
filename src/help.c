/* SPDX-License-Identifier: GPL-3.0-only
 * OCT+ held: what this does. Alone, the page; with a knob turned, a button or a key pressed, that one, and it changes nothing
 * meanwhile: nothing goes to the tape. Part of ui.c's unit. A card holds nine lines of nineteen letters (tests/ui_test.c reads
 * them all); the words follow web/pages/manual.html. */
typedef struct { const char *name, *says; } card_t;
enum { H_LINES = 9, H_WIDE = 19 };
#define NO_KNOB {"NO KNOB", "NOTHING ON THIS PAGE."}
static const card_t HPG[PG_COUNT] = {
    {"TAPE", "THE TAPE IN W/, PASSING THE HEAD IN THE MIDDLE. DOTTED: RECORDED ON SINCE YOU SWITCHED ON. THE LINE BELOW IS ALL THREE HOURS."},
    {"PLACES", "UP TO EIGHT KEPT LOOPS. SELECT CHOOSES, SEL GOES THERE. SAVE + SEL KEEPS WHERE YOU ARE. THE KNOBS CHANGE WHAT IS KEPT, NOT THE TAPE."},
    {"VOICE", "THE FM-1'S OWN VOICE, ON THE WHITE KEYS. PATCH THE FM-1'S OUTPUT INTO W/ TO RECORD IT."},
    {"SHORE", "TO WATCH. THE COAST IS THE TAPE, A LANDMARK EACH KEPT PLACE. THE BOAT CROSSES ONCE A LOOP, ITS LANTERN LIT WHILE YOU RECORD."},
    {"CLOCK", "THE TEMPO, AND WHETHER MOVES WAIT FOR THE BAR. PRESSED TWICE, A MOVE COMES AT ONCE."},
    {"ABOUT", "THE BUILD AND THE LOAD. KNOB 1 RIGHT: A CODE THAT OPENS THE MANUAL ON A PHONE, THEN THE MAKER'S MARK."}};
static const card_t HKN[PG_COUNT][4] = {
    {{"SPEED", "THE TAPE'S SPEED IN SEMITONES, SO ITS PITCH TOO."}, {"ERASE", "WHAT RECORDING DOES TO THE SOUND THERE. 0 KEEPS IT AND ADDS. 100 REPLACES IT."}, {"IN", "HOW LOUD IT RECORDS."}, {"MONITOR", "HOW MUCH OF THE INPUT YOU HEAR THROUGH W/."}},
    {{"START", "WHERE THE CHOSEN PLACE BEGINS. 10 MS A CLICK."}, {"LENGTH", "HOW LONG ITS LOOP IS. 10 MS A CLICK."}, {"SPEED", "THE SPEED IT COMES BACK WITH."}, {"DIRECTION", "THE WAY IT PLAYS WHEN YOU GO THERE."}},
    {{"KEYS", "VOICE: THE KEYS PLAY IT. TAPE: THEY TURN THE TAPE'S SPEED, LIKE A SAMPLER, WITH C4 AS NORMAL. OFF: NOTHING."}, {"TONE", "DARK TO BRIGHT."}, {"ATTACK", "HOW SLOWLY A NOTE COMES IN."}, {"DECAY", "HOW LONG A NOTE RINGS."}},
    {NO_KNOB, NO_KNOB, NO_KNOB, NO_KNOB},
    {{"BPM", "THE TEMPO. A MIDI CLOCK COMING IN TAKES OVER."}, {"SNAP", "ON: MOVES WAIT FOR THE BAR. OFF: THEY COME AT ONCE."}, {"RECORD", "HOW MANY BARS REC RECORDS BEFORE IT ENDS BY ITSELF. THE TAPE ROLLS ON. FREE: UNTIL YOU PRESS REC AGAIN."}, {"COUNT-IN", "BARS OF CLICKS BEFORE REC BEGINS, WHEN THE TAPE IS STOPPED."}},
    {{"KNOB 1", "THE BUILD, THE MANUAL'S CODE, THEN THE MARK."}, NO_KNOB, NO_KNOB, NO_KNOB}};
static const card_t HBT[B_COUNT] = {
    {"FX", "UNDO, EIGHT STEPS, FOR SETTINGS AND PLACES. WITH SAVE HELD: REDO. IT CAN'T BRING BACK SOUND THAT WAS RECORDED OVER."},
    {"SEL", "GOES TO THE CHOSEN PLACE. WITH SAVE HELD: KEEPS WHERE YOU ARE IN IT."}, {"ENV", "THE VOICE."}, {"LFO", "WHAT THE WHITE KEYS DO: PLAY THE VOICE, OR TURN THE TAPE'S SPEED."},
    {"EDIT", "THE PLACES."}, {"GLO", "THE CLOCK. WITH SAVE HELD: DAY OR NIGHT."}, {"HOME", "THE TAPE. HELD: THE SETTINGS."},
    {"SAVE", "TAPPED: PLACES AND SETTINGS KEPT FOR THE NEXT POWER-ON. HELD: SELECT TURNS THE PAGES, SEL OR A PLACE'S KEY KEEPS ONE, OCT- UNDOES, OCT+ THE INK, GLO DAY."},
    {"ARP", "THE SHORE, TO WATCH."}, {"SEQ", "MARKS A LOOP: ITS START, THEN ITS END. A THIRD PRESS: LOOP OFF. SAVE HELD, KNOB 1 AND 2 MOVE THEM."}, {"PLAY", "ROLLS THE TAPE OR STOPS IT. STOPPING ENDS A RECORDING. WITH SAVE HELD: BACK TO THE START. THE FIRST PLAY STOPS CROW'S SCRIPT."},
    {"REC", "RECORDS ON THE TAPE, FROM THE BAR. AGAIN: ENDS. WITH SAVE HELD: PUNCH, ONLY FROM THE LOOP'S START TO ITS END. UNDO CAN'T BRING BACK WHAT WAS THERE."},
    {"OCT-", "THE WHITE KEYS AN OCTAVE DOWN. WITH SAVE HELD: UNDO."}, {"OCT+", "TAPPED, THE WHITE KEYS AN OCTAVE UP. HELD, THIS HELP. WITH SAVE HELD: THE NEXT INK."}};
static const card_t HLF[3] = {{"SELECT", "CHOOSES A PLACE, 1 TO 8. SEL GOES TO IT. WITH SAVE HELD: TURNS THE PAGES."}, {"ALGORITHM", "HOW MUCH TAPE YOU SEE: THE LOOP, A MINUTE, TEN MINUTES, ALL THREE HOURS."},
    {"PRESETS", "ALONG THE TAPE, A SECOND A CLICK. WITH A LOOP, A LOOP'S LENGTH. WITH SAVE HELD, A MINUTE, AND THE LOOP GOES OFF. IT ENDS A RECORDING."}};
static const card_t HKY[8] = {{"REVERSE", "THE TAPE RUNS THE OTHER WAY."}, {"HALF", "HALF THE LOOP'S LENGTH. THE SPEED STAYS."}, {"DOUBLE", "TWICE THE LOOP'S LENGTH. THE SPEED STAYS."},
    {"STOP", "HELD: THE MOTOR SLOWS TO A STOP. LET GO AND IT STARTS."}, {"PLACES 1 TO 7", "GOES TO THAT PLACE. WITH SAVE HELD: KEEPS WHERE YOU ARE THERE."},
    {"WHITE KEYS", "PLAY THE VOICE. LFO TURNS THEM TO THE TAPE'S SPEED."}, {"WHITE KEYS", "TURN THE TAPE'S SPEED. C4 IS NORMAL. LFO TURNS THEM BACK TO THE VOICE."}, {"WHITE KEYS", "OFF, SO THEY DO NOTHING. LFO TURNS THE VOICE BACK ON."}};
#define H_ROW "WHICH SETTING."
#define H_NIL "NOTHING IN THE SETTINGS."
static const card_t HMN[11] = {{"SETTINGS", "WHAT YOU SET ONCE. PLAY, REC AND SEQ WORK THE TAPE AS EVER. HOLD HOME AGAIN, OR PRESS OCT-, TO GO BACK. A TAP OF SAVE KEEPS IT."},
    {"SELECT", H_ROW}, {"ALGORITHM", H_NIL}, {"PRESETS", H_ROW}, {"KNOB 1", H_ROW}, {"KNOB 2", "THE SETTING'S VALUE."}, {"KNOB 3", H_NIL}, {"KNOB 4", H_NIL}, {"", ""},
    {"OCT-", "BACK. WITH SAVE HELD: UNDO."}, {"OCT+", "THE NEXT VALUE. ON ABOUT, IT GOES IN. HELD, HELP."}};
static const char *su_name(int r); static const char *su_says(int r);   /* setup.c's: a row of the settings */
/* a card by its number: 0 the page, 1-7 the knobs from SELECT, 10-23 the buttons, 30-37 the keys */
static const card_t HFD[5] = {{"FADERS", "MOVE A FADER AND ITS LINK COMES UP. SAVE HELD, IT IS LEARNT: HERE, BY THIS LINK. ON ANOTHER PAGE, FOR THE KNOB YOU TURNED LAST."}, {"LINK", "WHICH OF THE 24. THE LAST EIGHT ARE FREE, FOR WHAT YOU LEARN."}, {"CC", "THE CC IT LISTENS TO, ON ANY CHANNEL. A 16N SENDS 32 TO 47."},
    {"SETS", "WHAT IT MOVES. OFF: NOTHING. ERASE DECIDES WHAT IS LOST, SO IT IS ON NO FADER UNTIL YOU PUT IT ON ONE."}, {"FROM", "WHOSE CCS COUNT: ANY, ONE DEVICE'S, OR THE TRS JACK'S."}};   /* setup.c's FADERS */
static card_t card(int id)
{
    if (id >= 30) return HKY[id - 30];
    if ((menu_ == 1 || menu_ == 2) && (!id || id == 1 + K_2)) return (card_t){su_name(row_), su_says(row_)};   /* (KNOB 2 is its value) */
    if (menu_ == 4 && (id == 0 || (id >= 1 + K_1 && id <= 1 + K_4))) return HFD[id ? id - K_1 : 0];
    if (menu_ == 3 && !id) return (card_t){"MONITOR", "THE LAST MIDI MESSAGE IN, W/ AND CROW AS THEY ARE, AND THE LAST LINE TO CROW AND FROM IT."};
    if (menu_ && (id < 8 || id == 10 + B_OCTD || id == 10 + B_OCTU)) return HMN[id < 8 ? id : id - 10 - B_OCTD + 9];
    if (id >= 10) return HBT[id - 10];
    if (id > 3) return HKN[page][id - 4];
    return id ? HLF[id - 1] : HPG[page];
}
static int key_card(int k)
{
    int i;
    for (i = 0; i < 11; i++) if (BK[i] == k) return 30 + (i < 4 ? i : 4);
    return 35 + keys_tape;
}
static int h_wrap(const char *s, char w[H_LINES][H_WIDE + 1])  /* whole words; the lines, or -1: too long */
{
    int n, l, cut, i;
    for (n = 0; *s && n < H_LINES; n++) {
        for (l = cut = 0; l < H_WIDE && s[l];) { l++; if (!s[l] || s[l] == ' ') cut = l; }
        for (i = 0; i < cut; i++) w[n][i] = s[i];
        w[n][cut] = 0; s += cut;
        while (*s == ' ') s++;
    }
    return *s ? -1 : n;
}
static void help_view(void)
{
    static char w[H_LINES][H_WIDE + 1];
    const card_t c = card(help_);
    int i, n = h_wrap(c.says, w);
    inv(c.name, 2, 1, 1); text("OCT+", 120 - tw("OCT+"), 1, 2); fill(0, 9, 120, 1, 1); fill(0, 109, 120, 1, 1);
    for (i = 0; i < n; i++) text(w[i], 3, 14 + 10 * i, 1);
    text(help_ ? "LET GO TO GO BACK" : "TOUCH A CONTROL", 3, 112, 2);
}
