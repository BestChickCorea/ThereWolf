/* SPDX-License-Identifier: MPL-2.0 */
/* MIDI OUT: what ThereWolf plays, as MIDI over USB (docs/PROTOCOL.md). All of it is the render's, a block at a time, so there is one count of
 * what sounds, and every note that went on goes off: at a change of anything here, SOUND OFF, another way of playing or another sound.
 *   ONE CHANNEL  every voice on the chosen channel. The gliding voice steps from note to note, the finer slide as pitch bend (2 semitones)
 *   MPE          each voice on its own channel, 2 to 8, its slide as bend (48 semitones), its breath as pressure; channel 1 for all of them
 * The drums are on channel 10, General MIDI's notes. Movements are controllers, sent when they change, 90 times a second at most */
enum { MO_VOICE = 5, MO_ALL = MO_VOICE + AIR_ARP };      /* the gliding voice, the keys' or choir's four, the arpeggio's or STRUM's six */
enum { SO_ALL, SO_NOTES, SO_BREATH, SO_BRIGHT, SO_VOWEL, SO_MAIN, SO_ROLL, SO_OPEN, SO_SIDE, SO_N };
static struct {
    uint8_t on[MO_ALL];                  /* the note each voice has on, + 1 */
    uint8_t ch[MO_ALL];                  /* and on which channel */
    int16_t bend[16];
    uint8_t press[16], drum[4], cc[128];
    uint8_t mode, chan, solo, was;
    uint32_t n, t_cc;                    /* frames since the start; the last movements */
} mo = {.n = 1};
#ifdef PLAT_WEB
static uint32_t mo_q[64];
static volatile uint32_t mo_w, mo_r;
static void mo_pkt(uint32_t p) { if (mo_w - mo_r < 64u) mo_q[mo_w++ & 63u] = p; }
uint32_t tw_midi(void);
uint32_t tw_midi(void) { return mo_r == mo_w ? 0u : mo_q[mo_r++ & 63u]; }      /* (the emulator's page takes them, to Web MIDI) */
#else
static void mo_pkt(uint32_t p) { plat_midi_send(p, TO_USB); }
#endif
static uint32_t mo_count, mo_owe[32], mo_owes;       /* the ends of notes that found the way out full: first in line when it clears */
static void mo_send(uint32_t st, uint32_t a, uint32_t b)
{
    if (st >> 4 == 8u && plat_out_full()) {
        if (mo_owes < 32u)
            mo_owe[mo_owes++] = 8u | st << 8 | (a & 127u) << 16;
        return;
    }
    mo_pkt(st >> 4 | st << 8 | (a & 127u) << 16 | (b & 127u) << 24);
    mo_count++;
}
static void mo_bend(uint32_t ch, float semis, float range)
{
    const int32_t v = (int32_t)(8192.0f + fm_clampf(semis / range, -1.0f, 1.0f) * 8191.0f);
    if (v == mo.bend[ch] || plat_out_tight())
        return;
    mo.bend[ch] = (int16_t)v;
    mo_send(0xE0u | ch, (uint32_t)v & 127u, (uint32_t)v >> 7);
}
static void mo_off(uint32_t v)
{
    if (mo.on[v])
        mo_send(0x80u | mo.ch[v], mo.on[v] - 1u, 0u);
    mo.on[v] = 0;
}
static void mo_on(uint32_t v, int32_t note, uint32_t vel)      /* the new one before the old one's end, so a mono synth slides */
{
    const uint32_t had = mo.on[v], ch = mo.mode == 2u ? 1u + (v < MO_VOICE ? v : 5u + (v & 1u)) : mo.chan;
    uint32_t k;
    note = note < 0 ? 0 : note > 127 ? 127 : note;
    if (had == (uint32_t)note + 1u && mo.ch[v] == ch)
        return;
    for (k = 0; k < MO_ALL; k++)         /* two voices on one note of one channel: it is the first one's, struck again for an arpeggio's */
        if (k != v && mo.on[k] == (uint32_t)note + 1u && mo.ch[k] == ch) {
            if (v >= MO_VOICE)
                mo_send(0x80u | ch, (uint32_t)note, 0u), mo_send(0x90u | ch, (uint32_t)note, vel < 1u ? 1u : vel > 127u ? 127u : vel);
            mo_off(v);
            return;
        }
    mo_send(0x90u | ch, (uint32_t)note, vel < 1u ? 1u : vel > 127u ? 127u : vel);
    if (had)
        mo_send(0x80u | mo.ch[v], had - 1u, 0u);
    mo.on[v] = (uint8_t)(note + 1), mo.ch[v] = (uint8_t)ch;
}
static void mo_cc(uint32_t cc, float v, uint32_t solo)
{
    const uint8_t x = (uint8_t)(fm_clampf(v, 0.0f, 1.0f) * 127.0f + 0.5f);
    if ((mo.solo != SO_ALL && mo.solo != solo) || mo.cc[cc] == x)
        return;
    mo.cc[cc] = x;
    mo_send(0xB0u | (mo.mode == 2u ? 0u : mo.chan), cc, x);
}
static void mo_quiet(void)
{
    uint32_t k;
    for (k = 0; k < MO_ALL; k++)
        mo_off(k);
    for (k = 0; k < 4u; k++)
        if (mo.drum[k])
            mo_send(0x89u, mo.drum[k] - 1u, 0u), mo.drum[k] = 0;
}
static void mo_start(void)               /* it is switched on, or changed: everything is said anew */
{
    uint32_t k;
    for (k = 0; k < 16u; k++)
        mo.bend[k] = -1, mo.press[k] = 255;
    for (k = 0; k < 128u; k++)
        mo.cc[k] = 255;
    if (mo.mode == 2u) {                 /* an MPE zone of seven, and each one's bend: 48 semitones */
        mo_send(0xB0u, 101u, 0u), mo_send(0xB0u, 100u, 6u), mo_send(0xB0u, 6u, 7u);
        for (k = 1; k <= 7u; k++)
            mo_send(0xB0u | k, 101u, 0u), mo_send(0xB0u | k, 100u, 0u), mo_send(0xB0u | k, 6u, 48u);
    } else {
        mo_send(0xB0u | mo.chan, 101u, 0u), mo_send(0xB0u | mo.chan, 100u, 0u), mo_send(0xB0u | mo.chan, 6u, 2u);
    }
}
static int mo_own(void) { return !mo_plays() || P(P_MOWN) == 0; }       /* its own sound is heard */
static void midi_out(uint32_t n, const air_ctl_t *c)
{
    static const uint8_t GM[4] = {36, 38, 42, 47};
    const uint32_t mode = testing(0) && !tst_midi ? 0u : (uint32_t)P(P_MOUT) % 3u, chan = (uint32_t)P(P_MCH) - 1u, solo = (uint32_t)P(P_MSOLO), sig = 1u + set.mode + 4u * (uint32_t)choir();
    const int notes_ = solo == SO_ALL || solo == SO_NOTES;
    const float mod = c->bend + (air_note_now() > 0.0f ? air_wave_now() : 0.0f), breath = fm_sqrtf(fm_clampf(c->level, 0.0f, 1.0f));
    const uint32_t vel = 100u;
    air_ev_t e;
    uint32_t k;
    mo.n += n;
    while (mo_owes && !plat_out_full())
        mo_pkt(mo_owe[--mo_owes]);
    if (mode != mo.mode || chan != mo.chan || solo != mo.solo || sig != mo.was) {
        const int anew = mode != mo.mode || chan != mo.chan || solo != mo.solo;
        mo_quiet();
        if (anew && mo.mode) {               /* and it is left as it was found: the bends in the middle, no MPE */
            for (k = mo.mode == 2u ? 1u : mo.chan; k <= (mo.mode == 2u ? 7u : mo.chan); k++)
                mo_bend(k, 0.0f, 1.0f);
            if (mo.mode == 2u && mode != 2u)
                mo_send(0xB0u, 101u, 0u), mo_send(0xB0u, 100u, 6u), mo_send(0xB0u, 6u, 0u);
        }
        mo.mode = (uint8_t)mode, mo.chan = (uint8_t)chan, mo.solo = (uint8_t)solo, mo.was = (uint8_t)sig;
        if (mode && anew)
            mo_start();
    }
    if (!mode) {
        while (air_event(&e))
            ;
        return;
    }
    for (k = 0; k < 4u; k++)             /* last block's drums are over: a drum's note has no length */
        if (mo.drum[k])
            mo_send(0x89u, mo.drum[k] - 1u, 0u), mo.drum[k] = 0;
    /* the gliding voice. (With an arpeggio only as much as it plays along; in CHOIR and NOTES BY THE KEYS there is none) */
    if (notes_ && c->level > 0.0f && !c->choir && !(by_keys() && !(c->arp.pat || c->strum)) && (!(c->arp.pat || c->strum) || c->arp.lead > 0.02f)) {
        if (mo.mode == 2u) {
            const float at = air_note_now();
            const int32_t base = mo.on[0] ? mo.on[0] - 1 : (int32_t)(at + 0.5f);
            if (!mo.on[0])
                mo_bend(1u, at - (float)base + mod, 48.0f), mo_on(0u, base, vel);
            else
                mo_bend(1u, at - (float)base + mod, 48.0f);
        } else {
            const int32_t had = mo.on[0] ? mo.on[0] - 1 : -1;
            const float off = c->note - (float)had;
            const int32_t want = had >= 0 && off < 0.6f && off > -0.6f ? had : (int32_t)(c->note + 0.5f);
            mo_on(0u, want, vel);
            mo_bend(mo.chan, c->note - (float)want + mod, 2.0f);
        }
    } else {
        mo_off(0u);
        if (mo.mode == 1u)
            mo_bend(mo.chan, c->choir || c->arp.pat || by_keys() ? mod : 0.0f, 2.0f);
    }
    for (k = 0; k < AIR_KEYS; k++) {     /* the keys' four, or the choir's */
        const uint32_t h = c->held[k], v = k + 1u;
        const int sings = (h >> 8 & 1u) && (!c->choir || (c->level > 0.0f && (!(c->arp.pat || c->strum) || c->arp.lead > 0.02f))) && playing;
        if (!notes_ || !sings) {
            mo_off(v);
            continue;
        }
        if (mo.mode == 2u && !mo.on[v])
            mo_bend(1u + v, c->bed.on ? 0.0f : mod, 48.0f);
        mo_on(v, (int32_t)(h & 127u), vel);
        if (mo.mode == 2u)
            mo_bend(1u + v, (float)(int32_t)(h & 127u) - (float)(mo.on[v] - 1) + (c->bed.on ? 0.0f : mod), 48.0f);
    }
    while (air_event(&e)) {              /* the arpeggio's notes and the drums, as the engine began or ended them */
        if (e.kind == AIR_EV_DRUM) {
            if (!notes_ || !playing)
                continue;
            k = e.lane & 3u;
            if (mo.drum[k])
                mo_send(0x89u, mo.drum[k] - 1u, 0u);
            mo.drum[k] = (uint8_t)((e.lane & 128u ? 46u : GM[k]) + 1u);
            mo_send(0x99u, mo.drum[k] - 1u, e.vel);
        } else if (e.kind == AIR_EV_ON && notes_ && playing) {
            k = MO_VOICE + e.lane % AIR_ARP;
            mo_off(k);
            if (mo.mode == 2u)
                mo_bend(6u + (k & 1u), c->bed.on ? 0.0f : mod, 48.0f);
            mo_on(k, e.note, e.vel);
        } else {
            mo_off(MO_VOICE + e.lane % AIR_ARP);
        }
    }
    if ((mo.n - mo.t_cc) < 490u || plat_out_tight())
        return;
    mo.t_cc = mo.n;
    mo_cc(11u, breath, SO_BREATH);
    mo_cc(74u, c->bright, SO_BRIGHT);
    mo_cc(70u, c->vowel, SO_VOWEL);
    mo_cc(16u, pl.src[SRC_MAIN], SO_MAIN);
    mo_cc(17u, 0.5f + 0.5f * pl.src[SRC_ROLL], SO_ROLL);
    if (set.mode == M_HAND) {
        mo_cc(18u, pl.src[SRC_OPEN], SO_OPEN);
        mo_cc(19u, 0.5f + 0.5f * pl.src[SRC_SIDE], SO_SIDE);
    } else if (set.mode == M_WAND) {
        mo_cc(18u, pl.src[SRC_TY], SO_OPEN);
        mo_cc(19u, pl.src[SRC_TX], SO_SIDE);
    }
    if (mo.mode == 2u && (mo.solo == SO_ALL || mo.solo == SO_BREATH))
        for (k = 0; k < MO_ALL; k++) {
            const uint32_t ch = mo.ch[k];
            const uint8_t x = (uint8_t)(breath * 127.0f + 0.5f);
            if (mo.on[k] && mo.press[ch] != x)
                mo.press[ch] = x, mo_send(0xD0u | ch, x, 0u);
        }
}

/* CLOCK OUT: the engine says in which frame of a block each tick falls (air_clock_out); a block is 5.8 ms, so they wait here for their moment and
 * the 10 kHz timer sends each at it, by the way round the queue. One block later than it is reckoned: as it is heard */
#ifndef PLAT_HOST
static volatile uint32_t co_due[16], co_w, co_r;
static volatile uint8_t co_st[16];
void app_tick_fast(void)
{
    if (co_r != co_w && (int32_t)(plat_ticks24() - co_due[co_r & 15u]) >= 0)
        plat_midi_rt(0x0Fu | (uint32_t)co_st[co_r & 15u] << 8), co_r = co_r + 1u;
}
#else
void app_tick_fast(void) {}
#endif
static void clock_out(uint32_t n)
{
    uint8_t st[AIR_TICKS];
    uint16_t at[AIR_TICKS];
    const uint32_t k = air_clock_out(st, at);
    uint32_t i;
#ifndef PLAT_HOST
    const uint32_t now = plat_ticks24();
    for (i = 0; i < k && co_w - co_r < 16u; i++) {      /* (Start a millisecond before its tick, for those that want to get ready) */
        co_st[co_w & 15u] = st[i], co_due[co_w & 15u] = now + (n + at[i]) * 544u - (st[i] == 0xFAu ? 24000u : 0u);
        co_w = co_w + 1u;
    }
#else
    (void)n;
    for (i = 0; i < k; i++)
        mo_pkt(0x0Fu | (uint32_t)st[i] << 8);
#endif
}
