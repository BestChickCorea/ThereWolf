/* SPDX-License-Identifier: MPL-2.0 */
/* The screen, normal print: laid out as Subtract 101's and FM 101's (same author). Top to bottom: the sound; the page, and which button
 * and press it is; what PRESETS' neighbours do; a picture of the page's part of the sound; KNOB 1 to 4 as four boxes, in the knobs' own
 * order; what the page, or the knob just turned, does; where the hand is now. Large print (app.c draw_large): GLO held, or PRINT. */

/* a page's one line, and a control's: two lines of some 38 letters each */
static const char *const A_SAY[] = {"SWEEPS ONE OSCILLATOR AGAINST THE OTHER: IT TEARS AND SCREAMS.", "MOVES THROUGH THE EIGHT WAVES OF THE TABLE.", "HOW FAST ONE SINE BENDS THE OTHER: WARM, HOLLOW, METAL.",
    "WHICH DRAWBARS ARE OUT: FROM A FLUTE TO THE WHOLE ORGAN.", "HOW HARD THE STRING IS STIRRED. PUT IT ON YOUR OPEN HAND.", "HOW FAR THE SAWS SPREAD: FROM ONE TO A WHOLE HIVE.", "FROM A WIDE GUST OF AIR TO A NARROW WHISTLE."};
static const char *const B_SAY[] = {"A SQUARE WAVE AN OCTAVE BELOW YOU.", "WHICH OF THE EIGHT TABLES. BETWEEN TWO, YOU HEAR BOTH.", "THE SINE BENDS ITSELF TOO: ROUGHER AND BRIGHTER.",
    "THE SPINNING SPEAKER: STILL, SLOW OR FAST. IT TAKES A MOMENT.", "HOW TIGHT THE STRING IS: SLOW WAVES, OR QUICK ONES.", "ADDS AN OCTAVE BELOW AND ONE ABOVE.", "A PURE TONE INSIDE THE WIND, SO THE NOTE IS CLEAR."};
static const char *const PAGE_SAY[PG_N] = {
    "YOUR HAND MOVES ALONG THE LINE. THE TALL MARKS ARE YOUR KEY.", "THE SOUND ITSELF. YOUR HAND CAN MOVE ALL FOUR: SEE LFO, TWICE.",
    "A SECOND SOUND, ALONG WITH YOUR HAND, OR FOR THE ARPEGGIO OR THE KEYS.", "HOLD A CHORD ON THE KEYS, AND YOUR HAND SINGS IT.",
    "DRAW ON THE PHONE. IN HAND, HOLD REC AND DRAW IN THE AIR WITH ONE FINGER.",
    "HOW LONG THE PITCH TAKES TO FOLLOW YOU, UP AND DOWN.", "HOW YOUR PLACE BECOMES A NOTE. REC TEACHES YOUR REACH: LOWEST, THEN HIGHEST.",
    "HOW THE SOUND COMES IN AND GOES AWAY.", "RAISE FINGERS OVER THE PHONE. A PINCH IS ALL FINGERTIPS TO THE THUMB, NOT A FIST.",
    "A WAVER IN THE PITCH. PRESS LFO AGAIN FOR THE MOD MATRIX.", "", "NOT A SOUND: A SLOW MOVE THAT REPEATS. DRAW IT ON THE PHONE, OR CHOOSE.",
    "ECHO REPEATS, SPACE RINGS. SHIMMER MAKES THE SPACE CLIMB.", "DRIVE GROWLS. PUNCH HOLDS LOUD SOUNDS BACK AND BRINGS QUIET ONES FORWARD.",
    "HOLD ARP TO START OR STOP IT. A TAP TURNS THE PAGE.", "HOW ITS NOTES FALL: LONG OR SHORT, WITH RESTS, RINGING ON.", "HOW LOUD THE ARPEGGIO IS, AND WHAT YOUR HAND DOES WITH IT.",
    "A TUNE THAT REWRITES ITSELF. CHANGE OFF LOCKS IT. SO DOES A PINCH THAT HOLDS.",
    "HOLD SEQ TO START OR STOP THEM. A TAP TURNS THE PAGE.", "KNOB 1 CHOOSES A DRUM. ITS HITS ARE SPREAD EVENLY OVER ITS STEPS.",
    "SHAKE THE PHONE, OR WAVE YOUR HAND, FOR A NEW ONE. HOLD SAVE TO KEEP IT.", "A PIECE THAT WRITES ITSELF, AND THE TEMPO FOR IT, THE DRUMS AND THE ARP.",
    "HOLD GLO, ON ANY PAGE, TO SEE IT IN LARGE PRINT WHILE YOU HOLD.", "PLAY YOUR COMPUTER, OVER USB. CHOOSE THEREWOLF AS ITS MIDI INPUT.",
    "DRAG YOUR THUMB OVER THE PHONE'S STRINGS. IN HAND, SLIDE YOUR HAND.", "UP TO EIGHT CHORDS, FOR STRUM, CHOIR AND ARP. WHITE KEYS PICK ONE.", "HOLD A CHORD ON THE KEYS AND PRESS REC, AND IT IS KEPT HERE.",
};
static const char *const SAY_[P_N] = {
    [P_VOICE] = "WHAT MAKES THE SOUND. ALGORITHM TURNS IT TOO, ON EVERY PAGE.", [P_BRIGHT] = "HOW MANY OVERTONES YOU HEAR: DARK TO BRIGHT.", [P_VOWEL] = "THE SINGER'S MOUTH: A, E, I, O, U.",
    [P_DRIVE] = "PUSHES THE SOUND HARDER, UNTIL IT GROWLS.", [P_RANGE] = "HOW MANY NOTES FIT IN YOUR REACH. LESS IS EASIER TO PLAY.", [P_MRANGE] = "HOW MANY NOTES FIT OVER THE KEYS. LESS IS EASIER TO PLAY.",
    [P_KEY] = "THE NOTE THE SCALE STARTS ON. SELECT TURNS IT TOO.", [P_OCT] = "THE LOWEST NOTE, FOR HAND AND KEYS ALIKE. SAME AS OCT- AND OCT+.", [P_SCALE] = "THE NOTES THAT BELONG. FREE HAS NONE: A TRUE THEREMIN.",
    [P_PULL] = "OFF GLIDES FREELY. 50% LEANS TO THE NOTES. 100% STANDS ON THEM.", [P_GLUP] = "HOW LONG THE PITCH TAKES TO RISE TO YOUR HAND.", [P_GLDN] = "HOW LONG THE PITCH TAKES TO FALL TO YOUR HAND.",
    [P_CURVE] = "MORE ROOM FOR THE LOW NOTES, OR FOR THE HIGH ONES.", [P_DIR] = "WHICH WAY IS HIGHER.", [P_BY] = "WHO PLAYS THE NOTES. GIVE THEM TO THE KEYS, AND YOUR HAND IS FREE.",
    [P_VMODE] = "YOUR OWN WAVER, ONE THAT'S ALWAYS THERE, OR WHEN YOU HOLD STILL.", [P_VDEPTH] = "HOW FAR IT WAVERS. 100 CENTS IS ONE KEY.", [P_VRATE] = "HOW FAST IT WAVERS.", [P_VWAIT] = "HOW LONG YOU HOLD STILL BEFORE IT STARTS.",
    [P_VOLW] = "WHAT LETS THE SOUND OUT: ALWAYS, YOUR THUMB, OR A HAND ON THE KEYS.", [P_VOLH] = "WHAT LETS THE SOUND OUT: ALWAYS, AN OPEN HAND, OR ONE ON THE KEYS.", [P_RISE] = "HOW SLOWLY THE SOUND COMES IN.", [P_FALL] = "HOW SLOWLY THE SOUND GOES AWAY.",
    [P_ECHO] = "HOW LOUD THE REPEATS ARE.", [P_ETIME] = "THE TIME BETWEEN REPEATS.", [P_SPACE] = "A SMALL ROOM, UP TO A CATHEDRAL.", [P_SHIM] = "THE SPACE RINGS ON AN OCTAVE HIGHER, AGAIN AND AGAIN.", [P_KEYS] = "HOW LOUD NOTES YOU PLAY ON THE KEYS ARE.",
    [P_RESP] = "SMOOTH IS CALM. FASTEST CAN OVERSHOOT WHEN YOU STOP SHORT.",
    [P_APAT] = "THE ORDER THE CHORD'S NOTES COME IN.", [P_ASPD] = "HOW MANY NOTES TO A BEAT. THE TEMPO: SEQ, KNOB 3, OR HOLD ARP AND TAP PLAY.", [P_ACHD] = "BUILT FROM YOUR SCALE, SO IT FITS WHEREVER YOU ARE.", [P_AOCT] = "HOW MANY OCTAVES THE CHORD CLIMBS. OCT- AND OCT+ MOVE IT ALL.",
    [P_ATMP] = "BEATS A MINUTE. OR HOLD ARP AND TAP PLAY IN TIME.", [P_ALEN] = "SHORT AND DRY, UP TO NOTES THAT RUN TOGETHER.", [P_ASWG] = "LONG, SHORT, LONG, SHORT.", [P_ARHY] = "SOME STEPS REST. 3 OF 8 PLAYS THREE, SPREAD OUT EVENLY.",
    [P_AAIR] = "WITH THE SPEED, A KEY CHOOSES THE CHORD'S NOTE.", [P_ALEV] = "HOW LOUD THE ARPEGGIO IS.", [P_ALEAD] = "HOW MUCH OF THE GLIDING VOICE PLAYS ALONG.", [P_ARING] = "HOW LONG A NOTE RINGS AFTER IT IS LET GO.", [P_AACC] = "HOW MUCH THE FIRST NOTE OF A ROUND STANDS OUT.",
    [P_PRINT] = "LARGE SHOWS FEWER THINGS, MUCH BIGGER. HOLD GLO FOR A QUICK LOOK.", [P_COLOR] = "THE COLOR OF THE SCREEN. CONTRAST IS THE EASIEST TO READ.",
    [P_STEADY] = "FOR A HAND THAT TREMBLES: SMALL MOVEMENTS DON'T COUNT. OFF FOLLOWS THEM ALL.", [P_MOTION] = "CALM: THE PICTURES MOVE TWICE A SECOND, AND NOTHING BLINKS.",
    [P_HOLD] = "HOW LONG YOU HOLD ARP, SEQ, SAVE OR GLO BEFORE IT COUNTS AS HOLDING.",
    [P_FING] = "EACH FINGER LETS IN A NOTE OF THE CHORD, OR A DRUM. A FIST LETS IN NONE. LAYERS: FOR A TRACK.", [P_PINCH] = "A QUICK PINCH STAYS, UNTIL THE NEXT. OR KEEP PINCHING, AND OPEN TO LET GO.",
    [P_BUSY] = "FROM A BARE KICK UP TO FULL. AT 50% EACH DRUM PLAYS ITS OWN PATTERN.", [P_DLEV] = "HOW LOUD THE DRUMS ARE.", [P_DUCK] = "HOW FAR THE MUSIC DIPS UNDER EACH KICK. YOUR HAND DIPS A LITTLE.", [P_KIT] = "HOW THE FOUR DRUMS SOUND.", [P_DSEND] = "HOW MUCH OF THE DRUMS RINGS IN THE SPACE.",
    [P_V2] = "THE SECOND SOUND. BELLS AND PLUCK SUIT AN ARPEGGIO.", [P_V2TO] = "WHO PLAYS IT: YOUR HAND TOO, OR THE ARPEGGIO OR KEYS INSTEAD.", [P_V2LV] = "HOW LOUD THE SECOND SOUND IS.", [P_V2BR] = "ITS OWN BRIGHTNESS. WHAT MOVES BRIGHT MOVES BOTH.",
    [P_PLACE] = "WHICH OF YOUR FOUR WAVES, OR THE WOBBLE, THE PHONE DRAWS.", [P_WTO] = "WHAT THE SHAPE MOVES, OVER AND OVER.", [P_WDEP] = "HOW FAR IT MOVES IT.", [P_WTIME] = "HOW LONG THE SHAPE TAKES. IT KEEPS TIME WITH THE DRUMS, OR A CLOCK.",
#define SH_SAY "A SHAPE TO START FROM, OR YOURS. DRAWING ON ONE MAKES IT YOURS."
    [P_SH0] = SH_SAY, SH_SAY, SH_SAY, SH_SAY, SH_SAY,
    [P_MOUT] = "1 CHANNEL WORKS WITH ANYTHING. MPE: EACH NOTE SLIDES. CLOCK: OTHERS KEEP YOUR TIME.", [P_MCH] = "IN AND OUT. DRUMS GO OUT ON 10, MPE ON 1 TO 8.", [P_MOWN] = "OFF: THE FM-1 IS SILENT, AND ONLY YOUR COMPUTER SOUNDS.", [P_MSOLO] = "FOR MIDI LEARN: SEND ONE MOVEMENT, SO YOUR SOFTWARE KNOWS WHICH.",
    [P_WILD] = "FROM PLAIN, TO LOOSE, TO ROLLING, TO WILD. YOU CAN ALWAYS COME BACK.", [P_THROW] = "99 OF THEM. THE SAME NUMBER ALWAYS SOUNDS THE SAME.", [P_SHWHAT] = "WHAT GETS SHAKEN. NOTHING: SHAKING IS OFF. SEQ HELD AND REC STILL DOES IT.", [P_KEPT] = "YOURS: WHAT YOU HEAR BECOMES THE PLAIN PATTERN. PLAIN FORGETS IT.",
    [P_TCHG] = "HOW OFTEN A NOTE IS REWRITTEN AS THE LOOP COMES ROUND. OFF REPEATS IT.", [P_TLOOP] = "HOW MANY STEPS BEFORE THE TUNE COMES ROUND.",
    [P_SIZE] = "WHO SINGS: A SMALL CHILD, UP TO A GIANT. THE NOTE STAYS.", [P_WHISP] = "FROM A SUNG NOTE TO NOTHING BUT BREATH.", [P_BLEND] = "IN A CHORD, HOW DIFFERENTLY THE FOUR SINGERS HOLD THEIR MOUTHS.",
    [P_TRACK] = "EIGHT TRACKS, THEN TWELVE GENRES. EACH SHAKE WRITES A GENRE'S NEXT SONG.",
    [P_STRUM] = "HOW MANY STRINGS YOUR THUMB HAS. MORE GO HIGHER.", [P_SONG] = "READY ONES FOLLOW YOUR KEY. CHANGE A CHORD, AND THE SONG BECOMES YOURS.", [P_SNXT] = "WHAT BRINGS THE NEXT CHORD. A KEY OR THE PHONE CAN ALWAYS CHOOSE ONE.", [P_SORD] = "THE WAY THROUGH THE CHORDS. WANDERING MOSTLY GOES ON, SOMETIMES BACK.",
    [P_CPL] = "WHICH OF THE EIGHT CHORDS YOU ARE CHANGING.", [P_CRT] = "THE NOTE THE CHORD STANDS ON. IT MOVES ALONG WITH KEY.", [P_CKD] = "FROM SCALE FITS THE SCALE YOU CHOSE. LEFT OUT SKIPS IT.", [P_CLN] = "HOW MANY TURNS IT LASTS: STRUMS, OR BARS.",
    [P_PUNCH] = "GLUES IT ALL TOGETHER. MORE IS TIGHTER. OFF LEAVES ONLY THE BALANCE.", [P_HAND] = "HOW LOUD YOU ARE BESIDE THE MUSIC. IT NEVER TURNS THE MUSIC DOWN.", [P_CCHD] = "WHAT ONE KEY SINGS, FROM YOUR SCALE. TWO KEYS OR MORE SING THEMSELVES.",
    [P_CSPR] = "THE CHORD'S NOTES CLOSE TOGETHER, OR FAR APART.", [P_CHOLD] = "IT STAYS: LET GO OF THE KEYS, AND THE CHORD IS KEPT FOR YOUR HAND."};
static const char *const SRC_SAY[SRC_N] = {"", "TURN YOUR WRIST, LEFT OR RIGHT.", "BRING THE PHONE NEAR THE FM-1. IT'S A ROUGH GUESS.", "YOUR THUMB, LEFT TO RIGHT ON THE PAD.", "YOUR THUMB, DOWN TO UP ON THE PAD.",
    "SHAKE THE PHONE.", "OPEN YOUR HAND, OR CLOSE IT.", "SLIDE YOUR HAND, LEFT TO RIGHT.", "YOUR OTHER HAND, RESTING ON THE FM-1'S KEYS."};
static const char *short_name(uint32_t p)
{
    return p == P_PULL ? "PULL" : p == P_GLDN ? "GLIDE DN" : p == P_DIR ? "WHICH WAY" : p == P_KEYS ? "KEYS" : p == P_STEADY ? "STEADY" : p == P_DLEV ? "LEVEL" : p == P_DSEND ? "DRUM ROOM" : p == P_HAND ? "HAND" : pname(p);
}
/* which control a matrix job moves, so its box can show it */
static const char *always(uint32_t s)    /* what a movement does by a setting outside its row */
{
    const int32_t by = set.mode == M_WAND ? P(P_VOLW) : P(P_VOLH);
    return s == SRC_MAIN ? arp_on() && P(P_AAIR) ? "ARP SPEED" : by_keys() ? 0 : "THE NOTES" : (!by_keys() || choir()) && ((s == SRC_KEYS && by == 2) || (set.mode == M_HAND && s == SRC_OPEN && by == 1)) ? "THE SOUND" : 0;
}
static const char *where_set(uint32_t s) { return s != SRC_MAIN ? "SEE ENV" : arp_on() && P(P_AAIR) ? "ARP" : "HOME"; }
static uint32_t dest_p(uint32_t d)
{
    static const uint8_t DP[D_N] = {NONE, NONE, P_BRIGHT, P_VOWEL, P_VDEPTH, NONE, P_ECHO, P_SPACE, P_SHIM, P_ASPD, P_ALEN, P_SIZE, P_WHISP, P_BUSY, P_TCHG, P_WILD, NONE};
    return DP[d];
}
static int moved_by(uint32_t p)          /* the first movement sent to p, or -1 */
{
    uint32_t s;
    for (s = 0; s < SRC_N; s++)
        if (src_has(s) && P(P_M0 + 2u * s + 1u) && P(P_M0 + 2u * s) && dest_p((uint32_t)P(P_M0 + 2u * s)) == p)
            return (int)s;
    return -1;
}
static int old_page(void) { return set.mode == M_HAND && pl.here && !ph.turn; }        /* the phone's page is from before 0.3: it doesn't tell a hand's roll */
static const char *dead(uint32_t s)      /* why movement s's job can't be heard now, or 0 */
{
    if (s == SRC_ROLL && old_page() && P(P_M0 + 2u * s) && P(P_M0 + 2u * s + 1u))
        return "RELOAD THE PHONE'S PAGE";
    if (s == SRC_OPEN && P(P_M0 + 2u * s) == D_VOL && P(P_M0 + 2u * s + 1u) && fingers() && choir())
        return "YOUR FINGERS DO THAT";
    if (P(P_M0 + 2u * s) == D_ENERGY && P(P_M0 + 2u * s + 1u) && !P(P_TRACK))
        return "TURN ON A TRACK FIRST";
    const uint32_t p = dest_p((uint32_t)P(P_M0 + 2u * s));
    return p == NONE || p == P_VDEPTH || !P(P_M0 + 2u * s + 1u) ? 0 : idle(p);     /* (a movement's vibrato is its own) */
}
static int shares(uint32_t s)            /* another movement with the same job, or -1 */
{
    uint32_t k;
    for (k = 0; k < SRC_N; k++)
        if (k != s && src_has(k) && P(P_M0 + 2u * k + 1u) && P(P_M0 + 2u * k) && P(P_M0 + 2u * k) == P(P_M0 + 2u * s))
            return (int)k;
    return -1;
}
static float live(uint32_t p)            /* p as it sounds now, moved: 0..1 of its box's bar, or -1 */
{
    const air_ctl_t *c = &ctl[ctl_i];
    return p == P_BRIGHT ? c->bright : p == P_VOWEL ? c->vowel : p == P_ECHO ? c->echo : p == P_SPACE ? c->space : p == P_SHIM ? c->shimmer : p == P_VDEPTH ? c->vib_st * 0.5f : p == P_SIZE ? c->size : p == P_WHISP ? c->whisper : p == P_BUSY ? busy_now : p == P_TCHG ? c->arp.change : p == P_WILD ? c->shake.wild : p == P_WDEP ? 0.5f + 0.5f * pt.now * PF(P_WDEP) : p == P_ALEN ? c->arp.len * 0.5f : -1.0f;
}
static void info(uint32_t i, char *t)    /* GLO's two boxes that only tell */
{
    if (i == 2u && set.mode == M_MINI) {
        if (pl.cal != 0.0f) cat(t, "HANDS OFF");
        else num((int32_t)(pl.slow * 1000.0f), t), cat(t, " / "), num((int32_t)(pl.base * 1000.0f), t);
    } else if (i == 2u) {
        if (phone_on() && link_iv) num((int32_t)((link_iv * 5u + 2u) / 4u), t), cat(t, " MS LINK");
        else cat(t, phone_on() ? "LINKED" : phone_near() ? "LINKING" : "NOT LINKED");
    } else {
        num((int32_t)plat_cpu_pct(), t), cat(t, "%");
    }
}
static int32_t wrapped(int32_t x, int32_t y, int32_t w, const felucca_font_t *f, int32_t lh, const char *s, uint16_t c)   /* in lines of w; how many */
{
    char t[48];
    int32_t lines = 0;
    while (*s) {
        int32_t n = 0, cut = 0;
        for (t[0] = 0; s[n] && n < 46; n++) {
            t[n] = s[n], t[n + 1] = 0;
            if (text_w(f, t) > w)
                break;
            if (!s[n + 1] || s[n + 1] == ' ')
                cut = n + 1;
        }
        n = cut ? cut : n ? n : 1;
        t[n] = 0;
        cv_text(x, y + lines++ * lh, f, t, c);
        for (s += n; *s == ' '; s++)
            ;
    }
    return lines;
}
/* a knob's box: its name, its value (two lines where it needs them), a bar for where it stands. A gold corner: a movement works it, and
 * the bar's white mark is where that has it now */
static int two_lines(const felucca_font_t *f, const char *s, int32_t w)      /* it fits on two, broken at a space */
{
    char a[24];
    uint32_t i, k;
    for (i = 1; s[i] && i < 23u; i++) {
        if (s[i] != ' ')
            continue;
        for (k = 0; k < i; k++)
            a[k] = s[k];
        a[i] = 0;
        if (text_w(f, a) <= w && text_w(f, s + i + 1) <= w)
            return 1;
    }
    return 0;
}
static void cell(int32_t x, int32_t w, int32_t h, const char *name, const char *val, int32_t v, int32_t lo, int32_t hi, int lit, int dim, float now_, int by)
{
    /* as large as it fits: its name; its value on one line, or on two */
    static const felucca_font_t *const F[3] = {&FONT_M, &FONT_B, &FONT_XS};
    static const uint8_t LH[4] = {23, 16, 13, 12}, TOP[3] = {15, 17, 19};
    const uint16_t c = dim ? C_GRAY : C_WHITE;
    const int32_t in = w - 5, room = hi > lo ? 28 : 34;
    char num_[8];
    uint32_t k = 0, u = 0;
    cv_rect(x, 0, w, h, lit ? P(P_COLOR) == 5 ? C_HI : C_DIM : C_LINE);
    if (lit && P(P_COLOR) == 5)          /* (CONTRAST: a frame, so that the words keep their black) */
        cv_rect(x + 2, 2, w - 4, h - 4, C_LINE);
    cv_text(x + 3, 1, text_w(&FONT_XS, name) <= in - (by ? 3 : 0) ? &FONT_XS : &FONT_T, name, lit ? C_WHITE : C_GRAY);
    if (by)
        cv_rect(x + w - 4, 0, 4, 4, C_HI);
    while (k < 3u && text_w(F[k], val) > in)
        k++;
    while (u < 7u && (val[u] >= '-' && val[u] <= '9'))      /* a number and its unit: the number large, the unit small beside it */
        num_[u] = val[u], u++;
    num_[u] = 0;
    if (k && u && val[u] == ' ' && text_w(&FONT_M, num_) + 2 + text_w(&FONT_T, val + u + 1) <= in + 1) {
        const int32_t y = TOP[0] + (hi > lo ? 0 : 3);
        cv_text(x + 3, y, &FONT_M, num_, c), cv_text(x + 5 + text_w(&FONT_M, num_), y + 9, &FONT_T, val + u + 1, c);
    } else if (k < 3u)
        cv_text(x + 3, TOP[k] + (hi > lo ? 0 : 3), F[k], val, c);
    else {
        for (k = 1; k < 3u && !(2 * LH[k] <= room && two_lines(F[k], val, in)); k++)
            ;
        wrapped(x + 3, 16, in, k < 3u ? F[k] : &FONT_T, LH[k], val, c);
    }
    if (hi > lo) {
        const int32_t W = w - 6, z = lo < 0 ? W / 2 : 0, e = (v - lo) * W / (hi - lo);
        cv_rect(x + 3, h - 6, W, 3, lit ? C_LINE : C_BLACK);
        cv_rect(x + 3 + (e < z ? e : z), h - 6, e < z ? z - e : e - z, 3, dim ? C_DIM : C_HI);
        if (now_ >= 0.0f)
            cv_rect(x + 2 + (int32_t)(fm_clampf(now_, 0.0f, 1.0f) * (float)W), h - 9, 3, 8, C_WHITE);
    }
}
static void ribbon(int32_t y, int32_t h)  /* the reach as a line: the scale's notes, the key's tall; the hand; the arpeggio's note */
{
    const uint32_t sc = P(P_SCALE) == SCALE_N - 1 ? (uint32_t)held_scale() : AIR_SCALE[P(P_SCALE)];
    const int32_t key = P(P_SCALE) == SCALE_N - 1 ? 0 : P(P_KEY), span = RANGE_ST[P(RANGE_P)], low = 12 * (P(P_OCT) + 1) + P(P_KEY);
    int32_t n, x;
    cv_rect(8, y + h / 2, 224, 1, C_DIM);
    for (n = 0; n <= span; n++) {
        const int32_t q = low + n, home = (q - P(P_KEY)) % 12 == 0;
        if (!home && sc && !(sc >> ((q - key) % 12) & 1u))
            continue;
        x = 8 + n * 224 / span;
        cv_rect(x - (home ? 1 : 0), home ? y + 2 : y + h / 3, home ? 3 : 1, home ? h - 4 : h - 2 * (h / 3), home ? C_AMB : C_GRAY);
    }
    if (choir()) {
        for (n = 0; n < (int32_t)chord_n; n++)
            if ((x = in_reach(chord[n])) >= 0)
                cv_rect(x - 2, y, 5, h, C_WHITE);
    } else if (by_keys()) {                /* the keys play: the notes they hold */
        for (n = 0; n < (int32_t)NKEYS; n++) {
            int32_t q = key_note((uint32_t)n);
            for (; q > low + span; q -= 12)
                ;
            for (; q < low; q += 12)
                ;
            if (keys_held >> n & 1u && q <= low + span)
                cv_rect(8 + (q - low) * 224 / span - 2, y, 5, h, C_WHITE);
        }
    } else if (pl.here || pl.low) {
        float q = air_arp_now();
        for (; q > (float)(low + span) + 0.5f; q -= 12.0f)
            ;
        if (q > (float)low - 0.5f)
            cv_rect(8 + (int32_t)((q - (float)low) * 224.0f / (float)span) - 4, y + h - 4, 9, 4, C_HI);
        x = 8 + (int32_t)(fm_clampf(air_note_now() - (float)low, 0.0f, (float)span) * 224.0f / (float)span);
        cv_rect(x - 2, y, 5, h, C_WHITE);
    }
}
static void where(char *t)               /* "C#4 -22" */
{
    const float n = air_note_now();
    const int32_t c = (int32_t)((n - (float)(int32_t)(n + 0.5f)) * 100.0f);
    note_name(n, t);
    if (c <= -8 || c >= 8)
        cat(t, c > 0 ? " +" : " "), num(c, t);
}
static void box(int32_t x, int32_t y, int32_t w, const char *a, const char *b, int on)
{
    cv_rect(x, y, w, 32, on ? C_HI : C_DIM);
    cv_rect(x + 1, y + 1, w - 2, 30, C_BLACK);
    cv_text(x + 4, y + 3, &FONT_T, a, on ? C_WHITE : C_GRAY);
    cv_text(x + 4, y + 16, &FONT_T, b, on ? C_HI : C_GRAY);
}
static void path(int fx)                 /* the sound's way through: SOUND lights its first half, FX its second */
{
    char v[24];
    box(4, 20, 54, "VOICE", PAR[P_VOICE].list[P(P_VOICE)], !fx);
    cv_rect(58, 35, 6, 2, C_GRAY);
    pval(P_DRIVE, v), box(64, 20, 44, "DRIVE", v, !fx);
    cv_rect(108, 35, 6, 2, C_GRAY);
    pval(P_ECHO, v), box(114, 20, 42, "ECHO", v, fx);
    cv_rect(156, 35, 6, 2, C_GRAY);
    pval(P_SPACE, v), box(162, 20, 44, "SPACE", v, fx);
    cv_rect(206, 35, 6, 2, C_GRAY);
    cv_text(214, 30, &FONT_T, "OUT", C_GRAY);
}
static void curve_c(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c) { cv_line(x0, y0, x1, y1, c), cv_line(x0, y0 + 1, x1, y1 + 1, c); }
static void curve(int32_t x0, int32_t y0, int32_t x1, int32_t y1) { curve_c(x0, y0, x1, y1, C_HI); }
static void picture(int32_t H)
{
    const float W = 224.0f;
    char t[40];
    int32_t i, x, y, px = 0, py = 0;
    switch (ui.page) {
    case PG_HOME: {
        const char *a = advice();
        if (a) {
            mid(8, text_w(&FONT_M, a) <= 236 ? &FONT_M : &FONT_B, a, C_AMB);
        } else if (choir()) {
            t[0] = 0, chord_name(t);
            mid(text_w(&FONT_L, t) <= 236 ? 0 : 6, text_w(&FONT_L, t) <= 236 ? &FONT_L : &FONT_M, t, C_WHITE);
        } else {
            where(t);
            for (i = 0; t[i] && t[i] != ' '; i++)
                ;
            t[t[i] ? i++ : i] = 0;
            cv_text(120 - text_w(&FONT_L, t) / 2, 0, &FONT_L, t, C_WHITE);
            if (t[0])
                cv_text(168, 12, &FONT_XS, t + i, C_GRAY);
        }
        ribbon(36, H - 38);
        break;
    }
    case PG_FX: path(1); break;
    case PG_GLIDE: {                     /* a leap up and a leap down, and how the pitch follows */
        const int32_t b = H - 14, up = P(P_GLUP), dn = P(P_GLDN), t0 = up > dn ? up : dn, span = t0 > 150 ? t0 * 4 : 600;
        cv_rect(8, b, 6, 1, C_DIM), cv_rect(14, 8, 106, 1, C_DIM), cv_rect(120, b, 112, 1, C_DIM);
        for (i = 0, px = 14, py = b; i <= 26; i++) {
            x = 14 + i * 4, y = b - (int32_t)((float)(b - 8) * (1.0f - fm_exp2f(-3.0f * (float)(i * span) / 26.0f / (float)(up + 1))));
            curve(px, py, x, y), px = x, py = y;
        }
        for (i = 1; i <= 26; i++) {
            x = 118 + i * 4, y = b - (int32_t)((float)(b - 8) * fm_exp2f(-3.0f * (float)(i * span) / 26.0f / (float)(dn + 1)));
            curve(px, py, x, y), px = x, py = y;
        }
        cv_text(8, H - 12, &FONT_T, "GOING UP", C_GRAY), cv_text(232 - text_w(&FONT_T, "GOING DOWN"), H - 12, &FONT_T, "GOING DOWN", C_GRAY);
        break;
    }
    case PG_REACH: {                     /* the note for each place of the hand, and the two ends REC taught it */
        const uint32_t sc = P(P_SCALE) == SCALE_N - 1 ? (uint32_t)held_scale() : AIR_SCALE[P(P_SCALE)];
        const float lo = (float)(12 * (P(P_OCT) + 1) + P(P_KEY)), sp = (float)RANGE_ST[P(RANGE_P)];
        float on = -1.0f;
        cv_rect(8, H - 14, 224, 1, C_DIM);
        for (i = 0; i <= 56; i++) {
            const float u = (float)i / 56.0f;
            x = 8 + i * 4, y = H - 16 - (int32_t)((note_at(P(P_DIR) ? 1.0f - u : u, sc, &on) - lo) / sp * (float)(H - 20));
            if (i)
                curve(px, py, x, y);
            px = x, py = y;
        }
        for (i = 0; i < 2; i++) {
            const float v = end_at(i) * (set.mode == M_MINI ? 10.0f : 1.0f);
            t[0] = 0;
            cat(t, set.mode == M_WAND ? i ? "NOSE UP  " : "NOSE DOWN  " : i ? "HAND HIGH  " : "HAND LOW  ");
            num((int32_t)(v + (v < 0.0f ? -0.5f : 0.5f)), t), cat(t, set.mode == M_MINI ? "" : set.mode ? " CM" : " DEG");
            cv_text(i ? 232 - text_w(&FONT_T, t) : 8, H - 12, &FONT_T, t, C_GRAY);
        }
        if (pl.here) {
            const float u = P(P_DIR) ? 1.0f - pl.x : pl.x;
            x = 8 + (int32_t)(u * W), y = H - 16 - (int32_t)((pl.note - lo) / sp * (float)(H - 20));
            cv_rect(x - 3, y - 3, 7, 7, C_WHITE);
        }
        break;
    }
    case PG_FADE: {
        const int32_t r_ = 10 + P(P_RISE) * 70 / 2000, f_ = 10 + P(P_FALL) * 90 / 3000, b = H - 14;
        curve(8, b, 8 + r_, 8), curve(8 + r_, 8, 232 - f_, 8);
        for (i = 0, px = 232 - f_, py = 8; i <= 12; i++) {
            x = 232 - f_ + f_ * i / 12, y = b - (int32_t)((float)(b - 8) * fm_exp2f(-(float)i * 0.45f));
            curve(px, py, x, y), px = x, py = y;
        }
        cv_text(8, H - 12, &FONT_T, "HAND IN", C_GRAY), cv_text(232 - text_w(&FONT_T, "HAND GONE"), H - 12, &FONT_T, "HAND GONE", C_GRAY);
        break;
    }
    case PG_VIB: {
        const float d = (float)P(P_VDEPTH) / 200.0f * 0.92f + 0.08f, w8 = P(P_VMODE) == 2 ? (float)P(P_VWAIT) * 0.001f : 0.0f;
        for (i = 0; i <= 112; i++) {     /* two seconds */
            const float s = (float)i / 56.0f, a = P(P_VMODE) ? fm_clampf((s - w8) * (P(P_VMODE) == 2 ? 2.0f : 100.0f), 0.0f, 1.0f) : 0.0f, p = s * (float)P(P_VRATE) * 0.1f;
            x = 8 + i * 2, y = H / 2 - (int32_t)(fm_sinf((p - (float)(int32_t)p) * 6.2831853f) * d * a * (float)(H / 2 - 4));
            if (i)
                curve(px, py, x, y);
            px = x, py = y;
        }
        if (P(P_VMODE) == 0)
            mid(H / 2 - 22, &FONT_XS, "ONLY WHAT YOUR HAND DOES", C_GRAY);
        else if (P(P_VMODE) == 2)
            cv_text(8, 0, &FONT_T, "YOU HOLD STILL", C_GRAY);
        break;
    }
    case PG_CTL: {                       /* the matrix: each movement, how it moves now, where it goes, how much */
        uint32_t s, k = 0, sel = 0, n = 0, top;
        for (s = 0; s < SRC_N; s++)
            if (src_has(s))
                sel = s == ui.src ? n : sel, n++;
        top = sel > 4u ? sel - 4u : 0u;
        for (s = 0; s < SRC_N; s++) {
            const int32_t d = P(P_M0 + 2u * s), a = P(P_M0 + 2u * s + 1u), on = d && a && !dead(s), tied = on || always(s), me = s == ui.src;
            const float v = pl.src[s];
            if (!src_has(s) || k++ < top || k > top + 5u)
                continue;
            y = (int32_t)(k - 1u - top) * 15;
            if (me)
                cv_rect(4, y, 232, 15, C_DIM);
            cv_text(8, y + 1, &FONT_T, src_name(s), me ? C_WHITE : C_GRAY);
            cv_rect(88, y + 5, 40, 5, me ? C_LINE : C_LINE);
            if (s == SRC_ROLL || s == SRC_SIDE)
                cv_rect(108 + (v < 0.0f ? (int32_t)(v * 20.0f) : 0), y + 5, (int32_t)(fm_fabsf(v) * 20.0f) + 1, 5, tied || me ? C_HI : C_GRAY);
            else
                cv_rect(88, y + 5, (int32_t)(v * 40.0f), 5, tied || me ? C_HI : C_GRAY);
            cv_line(134, y + 7, 144, y + 7, tied ? C_HI : me ? C_GRAY : C_DIM), cv_line(141, y + 4, 144, y + 7, tied ? C_HI : me ? C_GRAY : C_DIM), cv_line(141, y + 10, 144, y + 7, tied ? C_HI : me ? C_GRAY : C_DIM);
            if (always(s) && !(d && a)) {      /* (and where that is changed) */
                cv_text(150, y + 1, &FONT_T, always(s), C_WHITE);
                cv_text(234 - text_w(&FONT_T, where_set(s)), y + 1, &FONT_T, where_set(s), me ? C_WHITE : C_GRAY);
                continue;
            }
            cv_text(150, y + 1, &FONT_T, jname((uint32_t)d), on ? C_HI : C_GRAY);
            if (d) {
                t[0] = 0;
                pval(P_M0 + 2u * s + 1u, t);
                cv_text(234 - text_w(&FONT_T, t), y + 1, &FONT_T, t, on ? me ? C_WHITE : C_HI : C_GRAY);
            }
        }
        if (n > 5u)
            cv_rect(237, (int32_t)top * 75 / (int32_t)n, 2, 5 * 75 / (int32_t)n, C_AMB);
        break;
    }
    case PG_PHONE:
        cv_text(8, 2, &FONT_XS, set.mode == M_MINI ? "HAND / ROOM" : "PHONE", C_GRAY);
        t[0] = 0, info(2, t), cv_text(232 - text_w(&FONT_B, t), 1, &FONT_B, t, C_HI);
        cv_text(8, 20, &FONT_XS, set.mode == M_MINI ? "TEST" : "ITS PAGE SAYS", C_GRAY);
        t[0] = 0;
        cat(t, set.mode == M_MINI ? rec.full ? "KEPT: PLUG IN USB" : "REC: 48 SECONDS" : !pl.fresh ? "NOTHING" : ph.talks ? ph.hand ? "HAND" : "WAND" : "OLD PAGE");
        cv_text(232 - text_w(&FONT_B, t), 19, &FONT_B, t, C_HI);
        cv_text(8, 38, &FONT_XS, "THEREWOLF", C_GRAY), cv_text(232 - text_w(&FONT_B, TW_SHOWN), 37, &FONT_B, TW_SHOWN, C_HI);
        cv_text(8, 56, &FONT_XS, "PAGE FOR YOUR PHONE: SEE THE GUIDE", C_GRAY);
        break;
    case PG_ARP: {
        float by[48], top = 1.0f;
        const air_ctl_t *c = &ctl[ctl_i];
        const int32_t n = c->arp.pat ? air_arp_view(c, by, 48) : 0, at = air_arp_place(), all = c->arp.pat == ARP_ALL;
        if (!n) {
            mid(H / 2 - 24, &FONT_M, "OFF", C_GRAY), mid(H / 2 + 8, &FONT_B, "HOLD ARP TO START", C_WHITE);
            break;
        }
        for (i = 0; i < n; i++)
            top = by[i] > top ? by[i] : top;
        for (i = 0; i < n; i++) {
            const int32_t w = 224 / n, h = 8 + (int32_t)(by[i] / top * (float)(H - 14)), k = c->arp.chord == CH_OCTAVES ? 2 : 1;
            const int lit = at >= 0 && (all ? i / (n / c->arp.octs) == at / (n / c->arp.octs) : i == at);
            (void)k;
            cv_rect(8 + i * 224 / n, H - 2 - h, w > 3 ? w - 2 : 2, h, lit ? C_WHITE : C_HI);
        }
        break;
    }
    case PG_FEEL: {                      /* the rhythm: the steps, those that play, the one now */
        const int32_t n = ARHY[P(P_ARHY)][1] ? ARHY[P(P_ARHY)][1] : 8, at = air_arp_place() >= 0 ? (int32_t)((air_arp_hits() - 1u) % (uint32_t)n) : -1, w = 224 / n;
        const float sw = P(P_ASWG) * 0.0034f * (float)w;
        t[0] = 0;
        pval(P_ARHY, t);
        cv_text(8, 0, &FONT_XS, t, C_WHITE);
        for (i = 0; i < n; i++) {
            const int hit = air_euclid((uint32_t)i, ARHY[P(P_ARHY)][1], ARHY[P(P_ARHY)][0]);
            const int32_t l = (int32_t)((float)(w - 2) * fm_clampf(PF(P_ALEN), 0.15f, 1.0f));
            x = 8 + i * w + (i & 1 ? (int32_t)sw : 0);
            cv_rect(x, 22, w - 2 - (i & 1 ? (int32_t)sw : 0), H - 28, C_LINE);
            if (hit)
                cv_rect(x, 22, l, H - 28, i == at ? C_WHITE : C_HI);
            else if (i == at)
                cv_rect(x, H - 9, w - 2, 3, C_WHITE);
        }
        break;
    }
    case PG_AMIX: {                      /* three notes, dying away */
        const float acc = 1.0f - 0.75f * PF(P_AACC);
        for (i = 0; i < 3; i++) {
            const int32_t b = H - 4, x0 = 8 + i * 75, h = (int32_t)((float)(b - 4) * (0.15f + 0.85f * PF(P_ALEV)) * (i ? acc : 1.0f)), hold = 8 + P(P_ALEN) * 26 / 200;
            int32_t k;
            curve(x0, b, x0 + 2, b - h), curve(x0 + 2, b - h, x0 + hold, b - h);
            for (k = 0, px = x0 + hold, py = b - h; k <= 12; k++) {
                x = x0 + hold + k * 3, y = b - (int32_t)((float)h * fm_exp2f(-(float)k * 260.0f / (float)P(P_ARING)));
                curve(px, py, x, y), px = x, py = y;
            }
        }
        break;
    }
    case PG_TRACK: {                     /* its eight parts, as high as their energy; what plays now, and its chord */
        static const char *const LN[4] = {"PAD", "BASS", "ARP", "TUNE"};
        const uint32_t n_ = (uint32_t)P(P_TRACK);
        if (!n_) {
            const float at = air_beat();  /* no track: how fast, and the beat now */
            t[0] = 0;
            num(air_clock_bpm() > 0.0f ? (int32_t)(air_clock_bpm() + 0.5f) : P(P_ATMP), t);
            x = cv_text(8, 2, &FONT_M, t, C_WHITE);
            cv_text(x + 6, 10, &FONT_XS, air_clock_bpm() > 0.0f ? "BEATS A MINUTE, FROM MIDI" : "BEATS A MINUTE", C_GRAY);
            for (i = 0; i < 4; i++)
                cv_rect(8 + i * 57, 36, 52, 12, at >= 0.0f && ((int32_t)at & 3) == i ? C_WHITE : C_LINE);
            mid(H - 17, &FONT_XS, "NO TRACK: KNOB 1 CHOOSES ONE", C_GRAY);
            break;
        }
        t[0] = 0;
        if (tr.now) place_name(sg.root, turned(sg.mask, (12u - sg.root) % 12u), t);
        mid(0, text_w(&FONT_M, t) <= 236 ? &FONT_M : &FONT_B, t, C_WHITE);
        for (i = 0; i < 8; i++) {
            const int32_t h = 4 + ARC[track_of(n_)->arc][i] * (H - 52) / 100, x = 8 + i * 28;
            const int me = tr.now && tr.sec == i;
            cv_rect(x, H - 20 - h, 25, h, me ? C_AMB : C_LINE);
            if (me && tr.bar >= tr.sec0)
                cv_rect(x, H - 18, clamp((tr.bar - tr.sec0 + 1) * 25 / 8, 1, 25), 3, C_WHITE);
        }
        for (i = 0; i < 5; i++) {
            const int on = i < 4 ? layer(i < 3 ? (uint32_t)i : (uint32_t)L_TUNE) && (i != 2 || arp_on()) : P(P_DRON) && ctl[ctl_i].drum.mask;
            cv_text(8 + i * 46, H - 13, &FONT_XS, i < 4 ? LN[i] : "DRUMS", on ? C_WHITE : C_GRAY);
        }
        break;
    }
    case PG_STRUM: {                     /* the strings, shaking as they are struck; the chord */
        const int32_t N_ = strings();
        t[0] = 0;
        if (!N_) {
            mid(H / 2 - 24, &FONT_M, "OFF", C_GRAY), mid(H / 2 + 8, &FONT_B, set.mode == M_MINI ? "FOR WAND OR HAND" : "TURN KNOB 1", C_WHITE);
            break;
        }
        if (song_on()) place_name(sg.root, turned(sg.mask, (12u - sg.root) % 12u), t); else chord_name(t);
        mid(0, text_w(&FONT_M, t) <= 236 ? &FONT_M : &FONT_B, t, C_WHITE);
        for (i = 0; i < N_; i++) {
            const uint32_t ago = st_t[i] ? plat_ms() - st_t[i] : 9999u;
            const int32_t x = 8 + (2 * i + 1) * 112 / N_, y = 28, h = H - 30;
            if (ago < 260u)
                cv_rect(x - 2, y, 5, h, C_WHITE);
            else
                cv_rect(x, y, 2, h, st_note[i] % 12u == (song_on() ? sg.root : chord_root % 12u) ? C_AMB : C_HI);
        }
        break;
    }
    case PG_SONG: case PG_CHORDS: {      /* the eight chords; the one now, and the one being changed */
        for (i = 0; i < 8; i++) {
            const place_t e = place_at((uint32_t)i);
            const int32_t x = 4 + (i & 3) * 59, y = (i >> 2) * (H / 2), h = H / 2 - 3;
            const int now_ = song_on() && sg.at == i, me = ui.page == PG_CHORDS && P(P_CPL) == i + 1;
            const felucca_font_t *f = &FONT_B;
            if (me) cv_rect(x - 2, y, 59, h + 2, C_AMB);
            cv_rect(x, y + 2, 55, h - 2, now_ ? C_HI : C_LINE);
            t[0] = 0;
            if (e.kind) place_name(e.root, place_mask(&e), t); else cat(t, "-");
            if (text_w(f, t) > 52) f = text_w(&FONT_XS, t) <= 52 ? &FONT_XS : &FONT_T;
            cv_text(x + 28 - text_w(f, t) / 2, y + h / 2 - (f == &FONT_B ? 8 : 6), f, t, now_ ? C_BLACK : e.kind ? C_WHITE : C_GRAY);
            for (int32_t j = 0; e.kind && j < e.len && e.len > 1; j++)       /* a dot a turn */
                cv_rect(x + 3 + j * 6, y + h - 5, 4, 2, now_ ? C_BLACK : C_AMB);
        }
        break;
    }
    case PG_CHOIR: {                     /* the chord, its notes, and the hand's breath */
        const float v = fm_clampf(ctl[ctl_i].level, 0.0f, 1.0f);
        t[0] = 0;
        if (!choir() || !chord_n) {
            mid(10, &FONT_M, choir() ? "PRESS A KEY" : "OFF", choir() ? C_AMB : C_GRAY);
        } else {
            chord_name(t);
            mid(0, text_w(&FONT_M, t) <= 236 ? &FONT_M : &FONT_B, t, C_WHITE);
            for (t[0] = 0, i = 0; i < (int32_t)chord_n; i++) {
                char u[8];
                note_name((float)chord[i], u);
                cat(t, i ? "   " : ""), cat(t, u);
            }
            mid(30, &FONT_XS, t, C_HI);
        }
        cv_text(8, 50, &FONT_T, "BREATH", C_GRAY);
        cv_rect(56, 54, 176, 7, C_LINE);
        cv_rect(56, 54, (int32_t)(fm_sqrtf(v) * 176.0f), 7, C_HI);
        break;
    }
    case PG_SOUND:
        if (vowel_of() != V_SINGER) {    /* any other sound: the controls it has, and where the hand has them now */
            const air_ctl_t *c = &ctl[ctl_i];
            const struct { const char *n; float at; } B_[4] = {{"BRIGHT", c->bright}, {vowel_of() < 0 ? 0 : VA_NAME[vowel_of()], c->vowel},
                {size_of() < 0 ? 0 : VB_NAME[size_of()], c->size}, {idle(P_WHISP) ? 0 : whisp_name(), c->whisper}};
            for (y = 0, i = 0; i < 4; i++)
                y += B_[i].n != 0;
            for (y = H / 2 - y * 9, i = 0; i < 4; i++) {
                if (!B_[i].n)
                    continue;
                cv_text(8, y, &FONT_XS, B_[i].n, C_WHITE);
                cv_rect(100, y + 3, 132, 9, C_LINE);
                cv_rect(100, y + 3, (int32_t)(fm_clampf(B_[i].at, 0.0f, 1.0f) * 132.0f), 9, C_HI);
                y += 18;
            }
            break;
        }
        {                                /* a mouth, as it sings now: how open, how wide, how big */
        static const float OPEN_[5] = {1.0f, 0.55f, 0.18f, 0.62f, 0.22f}, WIDE_[5] = {0.75f, 0.95f, 1.0f, 0.45f, 0.24f};
        static const char *const V_[5] = {"A", "E", "I", "O", "U"};
        const air_ctl_t *c = &ctl[ctl_i];
        const float v = fm_clampf(c->vowel, 0.0f, 1.0f) * 4.0f, big = 0.55f + 0.45f * c->size;
        const int32_t k = v >= 3.0f ? 3 : (int32_t)v;
        const float f = v - (float)k, w = (WIDE_[k] + (WIDE_[k + 1] - WIDE_[k]) * f) * big * 50.0f, h = (OPEN_[k] + (OPEN_[k + 1] - OPEN_[k]) * f) * big * (float)(H / 2 - 6);
        const uint16_t col = P(P_VOICE) == V_SINGER ? C_HI : C_DIM;
        for (y = -(int32_t)h - 4; y <= (int32_t)h + 4; y++) {      /* the lips, and what's between them */
            const float a = (float)y / (h + 4.0f), b = (float)y / h, o = a * a < 1.0f ? fm_sqrtf(1.0f - a * a) * (w + 5.0f) : 0.0f, n = b * b < 1.0f ? fm_sqrtf(1.0f - b * b) * w : 0.0f;
            cv_rect(66 - (int32_t)o, H / 2 + y, 2 * (int32_t)o + 1, 1, col);
            if (n > 0.0f)
                cv_rect(66 - (int32_t)n, H / 2 + y, 2 * (int32_t)n + 1, 1, C_BLACK);
        }
        for (i = 0; i < 5; i++) {
            const int now_ = (int32_t)(v + 0.5f) == i;
            cv_text(136 + i * 20, 8, &FONT_B, V_[i], now_ ? C_WHITE : C_GRAY);
        }
        cv_text(136, 32, &FONT_XS, c->size < 0.3f ? "SMALL" : c->size > 0.7f ? "BIG" : "AS SUNG", col);
        cv_text(136, 50, &FONT_XS, c->whisper < 0.05f ? "SINGING" : c->whisper < 0.8f ? "BREATHY" : "WHISPERING", col);
        break;
    }
    case PG_DRUM: case PG_PAT: {      /* the four rhythms, a row each: its steps, its hits, where it is now */
        const air_ctl_t *c = &ctl[ctl_i];
        const uint32_t now_ = air_drum_step();
        uint32_t d, k;
        for (d = 0; d < DR_N; d++) {
            const uint32_t st = (uint32_t)P(P_D0 + 3u * d + 1u), in = c->drum.mask >> d & 1u, me = ui.page != PG_PAT || ui.drum == d;
            const int32_t w = 188 / (int32_t)st;
            y = 1 + (int32_t)d * 18;
            cv_text(6, y + 2, &FONT_T, DRUM_NAME[d], me ? C_WHITE : C_GRAY);
            for (k = 0; k < st; k++) {
                const int hit = drum_at(d, k, busy_now), at = c->drum.on && now_ % st == k;
                cv_rect(48 + (int32_t)k * w, y + (hit ? 0 : 5), w - 2, hit ? 15 : 5, !c->drum.on || !in ? hit ? C_GRAY : C_LINE : at ? C_WHITE : hit ? me ? C_HI : C_AMB : C_LINE);
            }
        }
        break;
    }
    case PG_TUR: {                       /* the loop, a box a step, the newest first; and what it plays now */
        const uint32_t st = (uint32_t)P(P_TLOOP), r = air_turing();
        const int32_t w = 224 / (int32_t)st;
        const uint16_t c = P(P_APAT) == ARP_TURING ? C_HI : C_GRAY;
        for (i = 0; i < (int32_t)st; i++)
            cv_rect(8 + i * w, r >> i & 1u ? 8 : 26, w - 3, r >> i & 1u ? 28 : 10, i ? c : P(P_APAT) == ARP_TURING ? C_WHITE : C_GRAY);
        t[0] = 0;
        if (air_arp_now() > 0.0f && P(P_APAT) == ARP_TURING)
            note_name(air_arp_now(), t);
        cv_text(8, 48, &FONT_M, t, C_WHITE);
        cv_text(80, 54, &FONT_XS, P(P_APAT) != ARP_TURING ? "CHOOSE IT AS THE PATTERN FIRST" : ctl[ctl_i].arp.change < 0.02f ? "LOCKED" : ctl[ctl_i].arp.change > 0.8f ? "ALWAYS NEW" : "DRIFTING", c);
        break;
    }
    case PG_MIDI: {                      /* what goes out now: the notes on, and the movements */
        static const char *const N_[6] = {"BREATH 11", "BRIGHT 74", "VOWEL 70", "HEIGHT 16", "ROLL 17", "OPEN 18"};
        static const uint8_t C_[6] = {11, 74, 70, 16, 17, 18};
        const uint16_t c = mo_plays() ? C_HI : C_GRAY;
        for (t[0] = 0, i = 0; i < MO_ALL; i++)
            if (mo.on[i] && text_w(&FONT_B, t) < 190) {
                char u[8];
                note_name((float)(mo.on[i] - 1), u);
                cat(t, t[0] ? "  " : ""), cat(t, u);
            }
        if (ci_t && plat_ms() - ci_t < 1500u) {      /* a controller comes in: which, and what it turns */
            const uint32_t cc = ci_cc - 1u, p = cc_param(cc);
            t[0] = 0, cat(t, "IN: CC "), num((int32_t)cc, t + 7), cat(t, "  "), cat(t, p < P_N ? pname(p) : "NOT USED");
        } else if (!t[0]) {
            if (mo_clock())
                cat(t, "CLOCK "), num((int32_t)(air_clock_bpm() > 0.0f ? air_clock_bpm() + 0.5f : (float)P(P_ATMP)), t + 6), cat(t, playing && band && music() ? "  STARTED" : "  STOPPED");
            else
                cat(t, P(P_MOUT) ? "READY" : "OFF: TURN KNOB 1");
        }
        cv_text(8, 0, text_w(&FONT_B, t) < 226 ? &FONT_B : &FONT_T, t, P(P_MOUT) || ci_t ? C_WHITE : C_GRAY);
        for (i = 0; i < 6; i++) {
            const uint8_t v = mo.cc[C_[i]];
            x = 8 + i % 2 * 116, y = 24 + i / 2 * 17;
            cv_text(x, y, &FONT_T, set.mode == M_WAND && i == 3 ? "TILT 16" : set.mode == M_WAND && i == 5 ? "THUMB 18" : N_[i], C_GRAY);
            cv_rect(x + 58, y + 5, 48, 5, C_LINE);
            if (mo_plays() && v != 255u)
                cv_rect(x + 58, y + 5, v * 48 / 127, 5, c);
        }
        break;
    }
    case PG_SHAKE: {                     /* sixteen steps as the dice have them: how loud, an octave up or down, a gap for a rest, split for a roll */
        const air_ctl_t *c = &ctl[ctl_i];
        const uint32_t lane = P(P_SHWHAT) == 2 || !arp_on() ? 3u : 0u, now_ = lane ? air_drum_step() & 15u : (air_arp_hits() - 1u) & 15u;
        const int live_ = shakeable() && playing;
        for (i = 0; i < 16; i++) {
            const air_dice_t d = air_dice(c, (uint32_t)i, lane);
            const uint16_t col = !live_ ? C_GRAY : now_ == (uint32_t)i ? C_WHITE : air_keep(c, (uint32_t)i) ? C_HI : C_DIM;
            const int32_t h = (int32_t)(d.amp * 40.0f), b = 58 - d.oct * 12;
            int32_t k;
            x = 8 + i * 14;
            if (d.rest) {
                cv_rect(x, 60, 11, 3, C_LINE);
                continue;
            }
            for (k = 0; k < d.reps; k++)
                cv_rect(x + k * 12 / d.reps, b - h + k * 3, 12 / d.reps - 1, h - k * 3, col);
        }
        break;
    }
    case PG_TWO: {                       /* who plays what: a row each */
        static const char *const WHO[] = {"HAND", "ARPEGGIO", "KEYS"};
        const int32_t two = P(P_V2), to = P(P_V2TO), k_ = P(P_VOICE);
        for (i = 0; i < 3; i++) {
            const int own = two && i == to && !(i == TWO_KEYS && choir()), dim = i == TWO_ARP ? !P(P_APAT) && !strings() : i == TWO_KEYS ? choir() : 0;
            y = 2 + i * (H - 2) / 3;
            cv_text(8, y + 2, &FONT_XS, WHO[i], dim ? C_DIM : C_GRAY);
            x = 78;
            if (i == TWO_HAND || !own) {
                const int32_t w = text_w(&FONT_XS, PAR[P_VOICE].list[k_]) + 10;
                cv_rect(x, y, w, 18, dim ? C_DIM : C_LINE), cv_text(x + 5, y + 2, &FONT_XS, PAR[P_VOICE].list[k_], dim ? C_GRAY : C_WHITE), x += w + 5;
            }
            if (own && two - 1 != (i == TWO_HAND ? k_ : -1)) {
                const int32_t w = text_w(&FONT_XS, V2_NAME[two]) + 10;
                if (i == TWO_HAND)
                    cv_text(x, y + 2, &FONT_XS, "+", C_GRAY), x += 14;
                cv_rect(x, y, w, 18, dim ? C_DIM : C_HI), cv_text(x + 5, y + 2, &FONT_XS, V2_NAME[two], dim ? C_GRAY : C_BLACK);
            }
        }
        break;
    }
    case PG_PAINT: case PG_WOB: {        /* the wave drawn, and, light behind it, what is heard: morphed, or where the wobble is now */
        const uint32_t w = ui.page == PG_WOB ? 4u : (uint32_t)P(P_PLACE);
        const int on = w < 4u ? hears(V_PAINTED) : P(P_WTO) != 0, half = H / 2 - 9;
        cv_rect(8, 8 + half, 224, 1, C_LINE);
        if (w < 4u && on) {
            const float m = fm_clampf(ctl[ctl_i].vowel, 0.0f, 1.0f) * 3.0f;
            const uint32_t a = m >= 3.0f ? 2u : (uint32_t)m;
            for (i = 0; i < 64; i++) {
                const float at = (float)i * (1.0f / 64.0f), q = shape_at(a, at), o = q + (shape_at(a + 1u, at) - q) * (m - (float)a), all = fm_clampf(ctl[ctl_i].whisper, 0.0f, 1.0f),
                    z = all > 0.0f ? o + (0.25f * (shape_at(0u, at) + shape_at(1u, at) + shape_at(2u, at) + shape_at(3u, at)) - o) * all : o;
                x = 8 + i * 224 / 63, y = 8 + half - (int32_t)(z * (float)half);
                if (i)
                    cv_line(px, py, x, y, C_AMB);
                px = x, py = y;
            }
        }
        for (i = 0; i < 64; i++) {
            x = 8 + i * 224 / 63, y = 8 + half - (int32_t)(shape_at(w, (float)i * (1.0f / 64.0f)) * (float)half);
            if (i)
                curve_c(px, py, x, y, w == 4u ? C_WHITE : C_HI);       /* (a movement is white, a sound is not) */
            px = x, py = y;
        }
        if (w == 4u && on)
            x = 8 + (int32_t)(pt.ph * 224.0f), cv_rect(x - 3, 5 + half - (int32_t)(pt.now * (float)half), 7, 7, C_HI);
        cv_text(8, H - 12, &FONT_T, sc.live && w < 4u ? "LIVE" : pt.pen || pt.down ? "DRAWING" : w < 4u ? PLACE_NAME[w] : on ? "IT MOVES" : "IT MOVES NOTHING YET", pt.pen || pt.down ? C_WHITE : C_GRAY);
        if (w == 4u && on && !pt.pen && !pt.down)
            cv_text(8 + text_w(&FONT_T, "IT MOVES "), H - 12, &FONT_T, jname((uint32_t)P(P_WTO)), C_WHITE);
        if (w < 4u && on)
            cv_text(120 - text_w(&FONT_T, "THIN: HEARD NOW") / 2, H - 12, &FONT_T, "THIN: HEARD NOW", C_AMB);
        cv_text(232 - text_w(&FONT_T, SHAPE_NAME[P(P_SH0 + w)]), H - 12, &FONT_T, SHAPE_NAME[P(P_SH0 + w)], C_GRAY);
        break;
    }
    case PG_FING: {                      /* the hand as the phone sees it, and what the pinch holds */
        static const char *const SHAPE[8] = {"", "FIST", "1 FINGER", "2 FINGERS", "3 FINGERS", "4 FINGERS", "OPEN", "PINCH"};
        const uint32_t sh = set.mode == M_HAND && pl.here ? ph.shape : 0u, up = sh >= 2u && sh <= 5u ? sh - 1u : sh == 6u ? 4u : 0u;
        const uint16_t c = P(P_FING) || P(P_PINCH) ? C_HI : C_GRAY;
        cv_rect(26, 38, 46, 34, sh ? c : C_DIM);
        for (i = 0; i < 4; i++) {
            const int32_t h = i < (int32_t)up ? 32 : sh == 7u ? 18 : 6;
            cv_rect(26 + i * 12, 38 - h, 10, h + 2, !sh ? C_DIM : i < (int32_t)up ? C_WHITE : c);
        }
        cv_rect(sh == 6u ? 6 : 14, sh == 7u ? 28 : 46, sh == 6u ? 20 : 12, sh == 7u ? 28 : 9, !sh ? C_DIM : sh == 6u ? C_WHITE : c);
        cv_text(92, 6, text_w(&FONT_M, sh ? SHAPE[sh] : "NO HAND") <= 144 ? &FONT_M : &FONT_B, sh ? SHAPE[sh] : set.mode == M_HAND ? "NO HAND" : "FOR HAND", sh ? C_WHITE : C_GRAY);
        cv_text(92, 40, &FONT_B, hs.held ? "HELD" : hs.frozen ? "FROZEN" : "", C_AMB);
        break;
    }
    case PG_OUT: {                       /* what goes in, left to right; what comes out */
        cv_line(8, H - 4, 132, 4, C_DIM);
        for (i = 0; i <= 31; i++) {      /* 36 dB up to full */
            const float in = -6.0f + (float)i * 6.0f / 31.0f, out = fm_clampf(in + air_hold(in, PF(P_PUNCH)), -6.0f, 0.0f);
            x = 8 + i * 4, y = H - 4 - (int32_t)((out + 6.0f) / 6.0f * (float)(H - 8));
            if (i)
                curve(px, py, x, y);
            px = x, py = y;
        }
        cv_text(146, 8, &FONT_T, "NOW", C_GRAY);
        t[0] = 0;
        i = (int32_t)(6.02f * fm_log2f(air_hold_now() + 1e-6f) + (air_hold_now() > 1.0f ? 0.5f : -0.5f));
        cat(t, i > 0 ? "+" : ""), num(i, t), cat(t, " DB");
        cv_text(146, 22, &FONT_M, t, i ? C_HI : C_WHITE);
        cv_text(146, 52, &FONT_T, i < 0 ? "TURNED DOWN" : i > 0 ? "LIFTED" : "AS PLAYED", C_GRAY);
        break;
    }
    default: break;
    }
}
static void help(void)                   /* what was just turned, or what the page is */
{
    const uint32_t now = plat_ms();
    char t[120];
    const char *s = tr.now && (ui.page == PG_TRACK || ui.page == PG_HOME) ? set.mode == M_MINI ? "YOUR HAND SINGS OVER THE KEYS. WHITE KEYS PICK CHORDS." : is_genre() ? genre_say() : set.mode == M_HAND ? track_of(tr.now)->hand : track_of(tr.now)->wand
        : ui.page == PG_PAT && is_genre() && ctl[ctl_i].drum.pat[ui.drum] ? "THE GENRE'S OWN GROOVE. TURN HITS, AND IT IS SPREAD EVENLY."
        : !by_keys() || (ui.page >= PG_STRUM && ui.page <= PG_CHORDS) ? PAGE_SAY[ui.page]
        : choir() && ui.page == PG_HOME ? "THE KEYS HOLD THE CHORD. YOUR HAND SINGS."
        : choir() && ui.page == PG_GLIDE ? "GLIDE IS HOW CHORDS MELT INTO EACH OTHER. YOUR SCALE SHAPES THEM."
        : choir() && ui.page != PG_ARP ? PAGE_SAY[ui.page]
        : ui.page == PG_ARP && P(P_APAT) ? "HOLD A KEY, AND ITS CHORD PLAYS. HOLD ARP TO STOP IT."
        : ui.page == PG_HOME || ui.page == PG_REACH ? "THE KEYS PLAY THE NOTES. YOUR HAND'S JOB: MOD MATRIX (LFO, TWICE)." : PAGE_SAY[ui.page];
    uint16_t c = C_GRAY;
    const int msg = ui.until && (int32_t)(ui.until - now) > 0, own = msg && (ui.msg[0][0] == 'H' || ui.msg[0][0] == 'F') && !ui.msg[1][0];
    if ((hs.held || hs.frozen) && (!msg || (!ui.big && own)) && !(ui.t_knob && (int32_t)(now - ui.t_knob) < 2500)) {      /* it can't be missed, on every page, for as long as it lasts */
        cv_rect(4, 1, 232, 27, C_AMB);
        mid(6, &FONT_B, hs.held ? while_pinched() ? "HELD.  OPEN TO LET GO" : "HELD.  PINCH TO LET GO" : while_pinched() ? "FROZEN.  OPEN TO MELT IT" : "FROZEN.  PINCH TO MELT IT", C_BLACK);
        return;
    }
    if (ui.until && (int32_t)(ui.until - now) > 0 && !ui.big) {      /* a message */
        t[0] = 0;
        cat(t, ui.msg[0]), cat(t, ui.msg[1][0] ? "  " : ""), cat(t, ui.msg[1]);
        mid(6, text_w(&FONT_B, t) <= 236 ? &FONT_B : &FONT_XS, t, C_WHITE);
        return;
    }
    if (ui.page == PG_CTL) {             /* the row, as a sentence */
        const int32_t d = P(P_M0 + 2u * ui.src), a = P(P_M0 + 2u * ui.src + 1u);
        t[0] = 0;
        const char *fix = always(ui.src);
        if (ui.src == SRC_ROLL && old_page()) cat(t, "THE PHONE'S PAGE IS OLD. RELOAD IT TO USE HAND ROLL.");
        else if (!d && fix) cat(t, src_name(ui.src)), cat(t, " PLAYS "), cat(t, fix), cat(t, ". KNOB 2 GIVES IT A SECOND JOB.");
        else if (!d && ui.src == SRC_MAIN && by_keys()) cat(t, src_name(SRC_MAIN)), cat(t, " IS FREE: THE KEYS PLAY THE NOTES. KNOB 2 GIVES IT A JOB.");
        else if (!d && two_way(ui.src)) cat(t, ui.src == SRC_SIDE ? "SLIDE YOUR HAND LEFT AND RIGHT" : set.mode == M_HAND ? "ROLL YOUR FLAT HAND LEFT AND RIGHT" : "ROLL THE PHONE LEFT AND RIGHT"), cat(t, ". KNOB 2 GIVES IT A JOB.");
        else if (!d) cat(t, SRC_SAY[ui.src]), cat(t, " KNOB 2 GIVES IT A JOB.");
        else if (!a) cat(t, "KNOB 3 SETS HOW MUCH "), cat(t, src_name(ui.src)), cat(t, " MOVES "), cat(t, jname((uint32_t)d)), cat(t, ".");
        else if (dead(ui.src)) cat(t, jname((uint32_t)d)), cat(t, " CAN'T BE HEARD NOW: "), cat(t, dead(ui.src)), cat(t, ".");
        else if (shares(ui.src) >= 0) cat(t, src_name(ui.src)), cat(t, " AND "), cat(t, src_name((uint32_t)shares(ui.src))), cat(t, " BOTH MOVE "), cat(t, jname((uint32_t)d)), cat(t, ". THEY ADD UP.");
        else if (ui.src == SRC_KEYS && !pl.field) cat(t, SRC_SAY[ui.src]);
        else if (two_way(ui.src)) {
            cat(t, ui.src == SRC_SIDE ? "SLIDE HAND " : set.mode == M_HAND ? "ROLL HAND " : "ROLL "), cat(t, same_way(ui.src) ? "EITHER WAY: " : "RIGHT: "), cat(t, a > 0 ? "MORE " : "LESS "), cat(t, jname((uint32_t)d));
            cat(t, same_way(ui.src) ? "." : a > 0 ? ". LEFT: LESS." : ". LEFT: MORE."), cat(t, same_forced(ui.src) ? "" : " KNOB 4 CHANGES THE LEFT.");
        } else cat(t, src_name(ui.src)), cat(t, a > 0 ? " MORE, " : " MORE, LESS "), cat(t, a > 0 ? "MORE " : ""), cat(t, jname((uint32_t)d)), cat(t, ". "), cat(t, SRC_SAY[ui.src]);
        s = t, c = C_AMB;
    } else if (ui.t_knob && (int32_t)(now - ui.t_knob) < 4000 && ui.knob_p != NONE) {
        const uint32_t p = ui.knob_p;
        const int by = moved_by(p);
        const char *no = idle(p);
        s = no ? no : ISMOD(p) ? s : p == P_VOWEL && vowel_of() >= V_ANALOG ? A_SAY[vowel_of() - V_ANALOG] : p == P_SIZE && size_of() >= V_ANALOG ? B_SAY[size_of() - V_ANALOG] :
            p == P_VOWEL && vowel_of() == V_BELLS ? "FROM WOOD THROUGH GLASS AND BELL TO GONG. IT GOES WELL ON YOUR ROLL." : p == P_VOWEL && vowel_of() == V_PLUCK ? "FROM RINGING ON TO A SHORT, MUTED PLUCK." :
            p == P_BY && slide() ? "DRAW A FINGER ALONG THE KEYS. TO LEAVE, HOLD SEL FOR A SECOND." :
            p == P_BY && choir() ? "THE KEYS HOLD A CHORD, YOUR HAND SINGS IT. ITS PAGE: HOME, THE LAST ONE." :
            p == P_APAT && P(p) == ARP_TURING ? "A TUNE THAT REWRITES ITSELF. ITS OWN PAGE: ARP, THE LAST ONE." : p == P_SONG && P(p) ? "ITS CHORDS HAVE A PAGE: SEQ, THE LAST ONE. CHANGE ONE, AND THE SONG IS YOURS." :
            p == P_WHISP && whisp_of() == V_PAINTED ? "BRINGS IN THE OTHER THREE TONES: AT 100% ALL FOUR SOUND AS ONE." : p == P_BLEND && P(P_VOICE) == V_PAINTED ? "AT 100% EACH NOTE HAS A TONE OF ITS OWN: THE LOWEST TONE 4, THE HIGHEST TONE 1." :
            p == P_VOWEL && vowel_of() == V_PAINTED ? "MELTS ONE WAVE INTO THE NEXT, 1 TO 4. IT GOES WELL ON YOUR ROLL." : SAY_[p] ? SAY_[p] : s, c = C_AMB;
        if (by >= 0 && !no) {
            int32_t from, to;
            t[0] = 0;
            if (takes((uint32_t)by, &from, &to))
                cat(t, "THIS IS WHERE IT RESTS. "), cat(t, src_name((uint32_t)by)), cat(t, " TAKES IT FROM "), num(from, t), cat(t, " TO "), num(to, t), cat(t, "%: MOD MATRIX, LFO TWICE.");
            else
                cat(t, src_name((uint32_t)by)), cat(t, " MOVES THIS TOO: SEE MOD MATRIX (LFO, TWICE).");
            s = t;
        }
    }
    wrapped(6, 0, 230, &FONT_XS, 15, s, c);
}
static void draw_page(uint32_t part)     /* one strip a frame */
{
    static const int32_t Y[5] = {0, 47, 124, 176, 208}, H[5] = {47, 77, 52, 32, 32};
    const uint32_t now = plat_ms(), lit = ui.t_knob && (int32_t)(now - ui.t_knob) < 900 ? 1u : 0u;
    char t[48];
    uint32_t i, k, n, p;
    int32_t lo, hi, x;
    cv_begin(240, (uint32_t)H[part], C_BLACK);
    if (part == 0u) {
        cv_text(6, 1, &FONT_B, SOUND[set.sound].name, C_WHITE);
        for (i = M_N, x = 236; i-- > 0u;) {
            const int32_t w = text_w(&FONT_T, MODE_NAME[i]) + 8;
            x -= w;
            cv_rect(x, 1, w - 2, 15, set.mode == i ? C_HI : C_LINE);
            cv_text(x + 3, 2, &FONT_T, MODE_NAME[i], set.mode == i ? C_BLACK : C_GRAY);
        }
        cv_text(6, 18, &FONT_XS, PAGE[ui.page].name, C_HI);
        t[0] = 0;
        cat(t, PAGE[ui.page].btn == B_HOME ? "HOME" : PAGE[ui.page].btn == B_EDIT ? "EDIT" : PAGE[ui.page].btn == B_ENV ? "ENV" : PAGE[ui.page].btn == B_LFO ? "LFO" : PAGE[ui.page].btn == B_FX ? "FX" : PAGE[ui.page].btn == B_GLO ? "GLO" : PAGE[ui.page].btn == B_SEQ ? "SEQ" : "ARP");
        k = page_no(ui.page) + 1u, page_at(PAGE[ui.page].btn, 0, &n);
        if (n > 1u)
            cat(t, " "), num((int32_t)k, t), cat(t, "/"), num((int32_t)n, t);
        cv_text(234 - text_w(&FONT_XS, t), 18, &FONT_XS, t, C_GRAY);
        x = cv_text(6, 33, &FONT_T, "ALGORITHM ", C_GRAY), x = cv_text(x, 33, &FONT_T, PAR[P_VOICE].list[P(P_VOICE)], C_WHITE);
        pval(P_OCT, t), cv_text(234 - text_w(&FONT_T, t), 33, &FONT_T, t, C_WHITE), cv_text(234 - text_w(&FONT_T, t) - text_w(&FONT_T, "OCT "), 33, &FONT_T, "OCT ", C_GRAY);
        cv_text(112, 33, &FONT_T, "SELECT ", C_GRAY), t[0] = 0, cat(t, "KEY "), cat(t, NOTE[P(P_KEY)]);
        cv_text(112 + text_w(&FONT_T, "SELECT "), 33, &FONT_T, t, C_WHITE);
    } else if (part == 1u) {
        if (rec.on) {
            const uint32_t r = rec.n < REC_N ? rec.n : REC_N - 1u, st = r / REC_STEP, in = r % REC_STEP;
            t[0] = 0;
            if (REC_CM[st] == 127u) cat(t, "HANDS OFF"); else if (REC_CM[st]) num(REC_CM[st], t), cat(t, " CM UP"); else cat(t, "REST ON THE KEYS");
            mid(8, &FONT_M, t, C_WHITE);
            t[0] = 0;
            cat(t, in < 909u ? "GET THERE " : "KEEP STILL "), num((int32_t)(((in < 909u ? 909u : REC_STEP) - in + 302u) / 303u), t);
            mid(40, &FONT_M, t, in < 909u ? C_AMB : C_HI);
        } else if (ui.teach) {
            mid(0, &FONT_B, ui.teach == 1u ? "GO TO YOUR" : "NOW GO TO YOUR", C_GRAY);
            mid(20, &FONT_M, ui.teach == 1u ? "LOWEST NOTE" : "HIGHEST NOTE", C_WHITE);
            mid(52, &FONT_B, "THEN PRESS REC", C_AMB);
        } else {
            picture(H[1] - 2);
        }
    } else if (part == 2u) {
        for (i = 0; i < 4u; i++) {
            x = 4 + (int32_t)i * 58;
            t[0] = 0;
            if (ui.page == PG_CTL && i == 0u) {
                cell(x, 57, 50, "FROM", src_name(ui.src), 0, 0, 0, lit && ui.knob_p == NONE, 0, -1.0f, 0);
            } else if (ui.page == PG_CTL && i == 3u && two_way(ui.src)) {
                cell(x, 57, 50, "LEFT DOES", same_way(ui.src) ? "THE SAME" : "OPPOSITE", 0, 0, 0, 0, same_forced(ui.src), -1.0f, 0);
            } else if (ui.page == PG_TRACK && i == 1u) {
                cell(x, 57, 50, "PART", part_name(), 0, 0, 0, lit && ui.knob_p == NONE, !tr.now, -1.0f, 0);
            } else if (ui.page == PG_PAT && i == 0u) {
                cell(x, 57, 50, "DRUM", DRUM_NAME[ui.drum], 0, 0, 0, lit && ui.knob_p == NONE, !P(P_DRON), -1.0f, 0);
            } else if ((p = knob(i)) == NONE) {
                cv_rect(x, 0, 57, 50, C_LINE);
            } else {
                const int by = moved_by(p);
                par_range(p, &lo, &hi), pval(p, t);
                cell(x, 57, 50, short_name(p), t, P(p), lo, (ISMOD(p) ? !((p - P_M0) & 1u) : PAR[p].fmt == F_LIST && p != P_ASPD) ? lo : hi, lit && ui.knob_p == p, idle(p) != 0, by >= 0 ? live(p) : -1.0f, by >= 0);
                {   int32_t from, to;    /* how far the movement takes it, as a line under its level */
                    if (by >= 0 && !idle(p) && takes((uint32_t)by, &from, &to) && hi == 100) {
                        const int32_t l = from < to ? from : to, r = from < to ? to : from;
                        cv_rect(x + 3 + l * 50 / 100, 47, (r - l) * 50 / 100 + 1, 2, C_WHITE);
                    }
                }
            }
        }
    } else if (part == 3u) {
        help();
    } else {                             /* the hand, on every page */
        if (ui.page != PG_HOME)
            ribbon(0, 15);
        t[0] = 0;
        if (choir())
            chord_name(t), cat(t, chord_n ? "" : "NO CHORD");
        else if (by_keys())
            cat(t, "KEYS");
        else if (pl.here || pl.low)
            where(t);
        else
            cat(t, "NO HAND");
        cv_text(6, 18, &FONT_T, t, C_WHITE);
        t[0] = 0;
        if (pl.here && set.mode != M_MINI)
            num((int32_t)(pl.raw + (pl.raw < 0.0f ? -0.5f : 0.5f)), t), cat(t, set.mode ? " CM" : " DEG");
        cv_text(choir() ? 96 : 72, 18, &FONT_T, t, C_GRAY);
        t[0] = 0;
        cat(t, !playing ? "SOUND OFF: PRESS PLAY" : !band && music() ? "MUSIC STOPPED" : pl.field && set.mode != M_MINI ? "11 KEYS REST" : hs.held ? "HELD" : hs.frozen ? "FROZEN" : !mo_own() ? "OWN SOUND OFF" : P(P_APAT) ? "ARP ON" : set_dirty ? "NOT SAVED" : "");
        cv_text(choir() ? 136 : 120, 18, &FONT_T, t, !playing ? C_AMB : C_GRAY);
        t[0] = 0;
        cat(t, "CPU "), num((int32_t)plat_cpu_pct(), t), cat(t, "%");
        cv_text(234 - text_w(&FONT_T, t), 18, &FONT_T, t, C_GRAY);
    }
    cv_blit(0, (uint32_t)Y[part]);
}
