/* SPDX-License-Identifier: MPL-2.0 */
/* MIDI IN: controllers from a computer or the small jack, on the channel chosen, turn ThereWolf's own controls (the table is in docs/guide.html
 * and docs/PROTOCOL.md). The render reads the messages and keeps each one's newest value; the main loop sets them, so a fast sweep costs one
 * change a frame. A clock's Start, Continue and Stop are PLAY's: the music, and your hand plays on */
typedef struct { uint8_t cc, p; } cc_t;
static const cc_t CC_IN[] = {
    {1, P_VDEPTH}, {5, P_GLUP}, {7, P_HAND}, {12, P_ETIME}, {14, P_DRIVE}, {15, P_SHIM}, {20, P_VOICE}, {21, P_SCALE}, {22, P_KEY}, {23, P_PULL},
    {24, P_APAT}, {25, P_ASPD}, {26, P_ALEV}, {27, P_DRON}, {28, P_BUSY}, {29, P_DLEV}, {30, P_DUCK}, {31, P_PUNCH}, {70, P_VOWEL}, {72, P_FALL},
    {73, P_RISE}, {74, P_BRIGHT}, {75, P_SIZE}, {76, P_VRATE}, {78, P_VWAIT}, {85, P_WILD}, {86, P_KEYS}, {87, P_ATMP}, {88, P_BRIGHT}, {89, P_VOWEL},
    {91, P_SPACE}, {94, P_ECHO}};
#define CC_N (sizeof CC_IN / sizeof CC_IN[0])
static volatile uint8_t ci_v[CC_N], ci_new[CC_N], ci_go, ci_cc, ci_x, ci_n;      /* ci_new: a value waits; ci_go: 1 the music started, 2 stopped, to be said; the last controller, + 1 with ci_cc */
static uint32_t ci_t;                    /* when it came (MIDI's page shows it) */
static uint8_t ci_start;                 /* Start or Continue came: the music goes with the next tick, as MIDI has it */
static int mo_plays(void) { return P(P_MOUT) % 3 != 0; }      /* notes and movements go out */
static int mo_clock(void) { return P(P_MOUT) >= 3; }          /* the clock does */
static void midi_go(int on)              /* the render's */
{
    if (!music() || band == on)
        return;
    band = (uint8_t)on, ci_go = on ? 1u : 2u;
    ctl[ctl_i].run = on && playing;
    if (P(P_DRON) && playing)
        ctl[ctl_i].drum.on = on;         /* (with this very tick: the main loop would be a frame late) */
}
static void midi_msg(uint32_t pkt, int port)
{
    const uint32_t st = pkt >> 8 & 0xFFu, cc = pkt >> 16 & 127u;
    uint32_t i;
    if (st >= 0xF8u) {                   /* a DAW's or a box's clock. While ours goes to the computer, one from there is not followed: it could be our own, sent back */
        if (mo_clock() && port == PORT_USB)
            return;
        air_clock(st, midi_when());
        if (st == 0xFAu || st == 0xFBu)
            ci_start = 1;
        else if (st == 0xFCu)
            ci_start = 0, midi_go(0);
        else if (st == 0xF8u && ci_start)
            ci_start = 0, midi_go(1);
        return;
    }
    if (st != (0xB0u | (uint32_t)(P(P_MCH) - 1)) || cc >= 120u)
        return;
    if ((cc == 74u || cc == 70u) && port == PORT_USB && mo_plays())
        return;                          /* (we send these: software that echoes them would turn the knob your hand is moving. 88 and 89 do the same, always) */
    ci_cc = (uint8_t)(cc + 1u), ci_x = (uint8_t)(pkt >> 24 & 127u), ci_n++;
    for (i = 0; i < CC_N; i++)
        if (CC_IN[i].cc == cc)
            ci_v[i] = ci_x, ci_new[i] = 1;
}
static int32_t cc_value(uint32_t p, uint32_t v)      /* 0..127 over all a control has: a list in equal parts, a number from end to end */
{
    int32_t lo, hi;
    par_range(p, &lo, &hi);
    return PAR[p].fmt == F_LIST ? lo + (int32_t)v * (hi - lo + 1) / 128 : lo + ((int32_t)v * (hi - lo) + 63) / 127;
}
static uint32_t cc_param(uint32_t cc)
{
    uint32_t i;
    for (i = 0; i < CC_N; i++)
        if (CC_IN[i].cc == cc)
            return CC_IN[i].p;
    return P_N;
}
static void midi_in_frame(void)
{
    static uint8_t seen;
    uint32_t i;
    if (ci_go)
        app_say("MUSIC", ci_go == 1u ? "ON" : "STOPPED"), ci_go = 0;
    if (ci_n != seen)
        seen = ci_n, ci_t = plat_ms() | 1u;
    for (i = 0; i < CC_N; i++)
        if (ci_new[i]) {
            const uint32_t p = CC_IN[i].p;
            ci_new[i] = 0;               /* (first: one that comes now waits for the next frame) */
            const int32_t v = cc_value(p, ci_v[i]);
            if (P(p) != v)
                set_val(p, v);
            if (p == P_GLUP && P(P_GLDN) != v)
                set_val(P_GLDN, v);      /* (one glide, both ways) */
            if (p == P_VDEPTH && v && !P(P_VMODE))
                set_val(P_VMODE, 1);     /* (a mod wheel is to be heard) */
        }
}
