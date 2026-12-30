/* SPDX-License-Identifier: MPL-2.0 */
/* The FM-1 tested from a computer, over USB or in the simulator (docs/PROTOCOL.md): its buttons pressed, its knobs turned, a made-up phone or
 * hand, and what comes of it read back. Only in a test: TEST 1 keeps a copy of everything set, and TEST 0, or 5 s without a word from the
 * computer, puts it back. SAVE does nothing meanwhile. Main loop only */
static struct {
    uint32_t btn, keys, until;           /* held by the computer; let go by themselves */
    int8_t enc[NE];
    uint8_t on, pose, page, dirty, playing, band, src;
    uint8_t hand;
    __typeof__(set) keep;
    __typeof__(gn) gn;                   /* the genre's song, and what was yours before a genre or a track */
    int16_t gen_was[sizeof GEN_P], yours[P_N];
    uint8_t gen_had, have;
} tst;
#ifdef PLAT_HOST
static int sim_ant;
#ifdef PLAT_WEB
#define UNSEEN 0u                         /* (the browser version is kinder: SEL works there with a click) */
#else
#define UNSEEN (sim_ant == 3 ? 3u : 0u)
#endif
static uint32_t in_btn(void) { return (plat_buttons() & ~UNSEEN) | (tst.on ? tst.btn : 0u); }     /* (FX and SEL are on row PA8: not seen while it listens) */
#define DEAD_KEYS (sim_ant ? 0xFFE00u : 0u)   /* row PA7's eleven, while it is the antenna: as on the FM-1 */
#else
static uint32_t in_btn(void) { return plat_buttons() | (tst.on ? tst.btn : 0u); }
#define DEAD_KEYS 0u                     /* (the FM-1 sees to it itself) */
#endif
static uint32_t in_keys(void) { return (plat_keys() & ~DEAD_KEYS) | (tst.on ? tst.keys : 0u); }
static int32_t in_enc(int k)
{
    int32_t e = plat_enc(k);
    if (tst.on && !e)
        e = tst.enc[k], tst.enc[k] = 0;
    return e;
}
static void test_set(int on)
{
    uint32_t i;
    if (on == tst.on)
        return;
    if (on) {
        tst.keep = set, tst.hand = ph.hand;
        tst.gn = gn, tst.gen_had = gen_had, tst.have = have, memcpy(tst.gen_was, gen_was, sizeof gen_was), memcpy(tst.yours, yours, sizeof yours);
        tst.page = ui.page, tst.dirty = set_dirty, tst.playing = playing, tst.band = band, tst.src = ui.src;
    } else {
        set = tst.keep, ph.hand = tst.hand;
        gn = tst.gn, gen_had = tst.gen_had, have = tst.have, memcpy(gen_was, tst.gen_was, sizeof gen_was), memcpy(yours, tst.yours, sizeof yours);
        tr.now = 0;                      /* (a track begins again) */
        ui.page = tst.page, set_dirty = tst.dirty, playing = tst.playing, band = tst.band, ui.src = tst.src, ui.teach = 0;
        pt.again |= 15u;                 /* the drawn tones are the owner's again: to be heard as such too */
        ph.n = 0, ph.away = 0, ph.thumb = 0;     /* the real phone's next word counts again */
    }
    tst.btn = tst.keys = 0, tst.pose = 0, tst_midi = 0;
    for (i = 0; i < NE; i++)
        tst.enc[i] = 0;
    tst.on = (uint8_t)on;
}
static void test_tick(void)              /* each frame */
{
    if (tst.on && (!host.t || (int32_t)(plat_ms() - host.t) >= 5000))
        test_set(0);
    if ((tst.btn || tst.keys) && (int32_t)(plat_ms() - tst.until) >= 0)
        tst.btn = tst.keys = 0;
}
static void ps(const char *s) { for (; *s; s++) p1((uint32_t)*s); p1(0); }
static void pf(float v) { p1((uint32_t)(int32_t)(fm_clampf(v, -1.0f, 1.0f) * 63.0f + 64.0f)); }    /* -1 .. 1 as 1 .. 127 */
static void t_box(uint32_t k)            /* one box: its parameter, name, value, and why it's dim */
{
    const uint32_t p = knob(k);
    char t[48];
    t[0] = 0;
    if (ui.page == PG_TRACK && k == 1u) {
        p1(127), ps("PART"), ps(part_name()), ps("");
        return;
    }
    if (p == NONE) {
        p1(127), ps(""), ps(""), ps("");
        return;
    }
    pval(p, t);
    p1(p), ps(pname(p)), ps(t), ps(idle(p) ? idle(p) : "");
}
static int from_computer(const uint8_t *q, uint32_t n)   /* q: the command and what follows it. 1: known */
{
#define U2(k) ((k) + 1u < n ? (uint32_t)(q[k] | q[(k) + 1u] << 7) : 0u)
    const uint32_t c = q[0], a = n > 1u ? q[1] : 0u;
    const air_ctl_t *ct = &ctl[ctl_i];
    uint32_t i;
    int32_t lo, hi;
    if (c < 0x10u || c > 0x1Fu || (c > 0x12u && c != 0x14u && c != 0x19u && c != 0x1Au && !tst.on && c != 0x1Bu && c != 0x1Cu && c != 0x1Fu))
        return 0;
    begin(c | 0x40u);
    switch (c) {
    case 0x10: test_set(a != 0u), p1(tst.on), p1(TW_BUILD); break;
    case 0x11:
        p1(ui.page), p1(set.mode), p1(set.sound);
        p1((uint32_t)playing | 2u * set_dirty | 4u * (pl.here != 0) | 8u * pl.field | 16u * tst.on | 32u * (uint32_t)(phone_on() != 0) | 64u * (uint32_t)by_keys());
        p1(plat_cpu_pct() > 127u ? 127u : plat_cpu_pct()), p2(link_iv), p1((uint32_t)(ct->level * 127.0f)), p2((uint32_t)(ct->note * 100.0f)), p1(P_N > 127 ? 127 : P_N), p1(TW_BUILD), p1(ui.src), p1(set.same), p1(band);
        break;
    case 0x12: for (i = 0; i < P_N; i++) p2((uint32_t)(P(i) + 8192)); break;
    case 0x13:
        if (a >= P_N)
            break;
        par_range(a, &lo, &hi), P(a) = (int16_t)clamp((int32_t)U2(2) - 8192, lo, hi), song_set(a), p1(a), p2((uint32_t)(P(a) + 8192));
        break;
    case 0x14:
        if (a < P_N) {
            char t[48];
            par_range(a, &lo, &hi), pval(a, t), p1(a), p2((uint32_t)(lo + 8192)), p2((uint32_t)(hi + 8192)), ps(pname(a)), ps(t), ps(idle(a) ? idle(a) : "");
        }
        break;
    case 0x15: tst.btn = U2(1) & ~(1u << B_SAVE), tst.until = plat_ms() + 3000u, p2(tst.btn); break;
    case 0x16: if (a < NE && n > 2u) tst.enc[a] = (int8_t)((int32_t)q[2] - 64), p1(a); break;
    case 0x17: tst.keys = n > 4u ? U2(1) | U2(3) << 14 : 0u, tst.until = plat_ms() + 3000u, p1(1); break;
    case 0x18:                           /* a pose: main, roll, third, turn, thumb across, up; 1 away, 2 the thumb on */
        if (n < 14u)
            break;
        tst.pose = 1;
        ph.main = (uint16_t)U2(1), ph.roll = (uint16_t)U2(3), ph.third = (uint16_t)U2(5), ph.turn = (uint16_t)U2(7), ph.tx = (uint16_t)U2(9), ph.ty = (uint16_t)U2(11);
        ph.away = q[13] & 1u, ph.thumb = q[13] >> 1 & 1u, ph.shape = q[13] >> 2 & 7u, ph.shapes = 1, ph.hand = set.mode == M_HAND, ph.talks = 1, ph.vel = 8192, ph.t = plat_ms(), ph.n = ph.n + 1u;
        return 1;                        /* (no answer: they come often) */
    case 0x19:
        p1(ui.page), ps(PAGE[ui.page].name);
        for (i = 0; i < 4u; i++)
            t_box(i);
        ps(advice() ? advice() : "");
        break;
    case 0x1E:                           /* PAINT, as the phone draws: pairs of a point and its height; 127 1 the pen down, 127 0 up; 126 1..4 SCAN: the next are for that tone, 126 0 its end; 125 1 LIVE, 2 kept, 0 as before */
        for (i = 1; i + 1u < n; i += 2u)
            if (q[i] == 127u)
                pt.down = q[i + 1u] != 0u, pt.t = plat_ms() | 1u;
            else if (q[i] == 125u)
                sc.ask = (uint8_t)(q[i + 1u] == 1u ? 1u : q[i + 1u] ? 2u : 3u), sc.to = 0;
            else if (q[i] == 124u)
                strum_put(q[i + 1u] & 15u, 100u);
            else if (q[i] == 123u)
                strum_word(q[i + 1u] ? 114u : 115u, q[i + 1u]);
            else if (q[i] == 126u)
                sc.end |= (uint8_t)(sc.to && !q[i + 1u]), sc.to = (uint8_t)(q[i + 1u] <= 4u ? q[i + 1u] : 0u);
            else
                paint_point(q[i], q[i + 1u]);
        i = (uint32_t)paint_page(), p1(i), p1(i ? (uint32_t)P(P_SH0 + i - 1u) : 0u), pf(i ? shape_at(i - 1u, 0.0f) : 0.0f), pf(i ? shape_at(i - 1u, 0.5f) : 0.0f), pf(pt.now), p1((uint32_t)painting());
        break;
    case 0x1D: tst_midi = a != 0u, p1(tst_midi), p2(mo_count & 16383u); break;
    case 0x1A: for (i = 0; i < SRC_N; i++) pf(pl.src[i]); break;
    case 0x1B: pf(ct->bright), pf(ct->vowel), pf(ct->echo), pf(ct->space), pf(ct->shimmer), pf(ct->vib_st), pf(ct->bend / 12.0f), pf(ct->keys), pf(ct->arp.len * 0.5f), p2((uint32_t)(ct->arp.step_s * 1000.0f)), p1(P(P_APAT) ? (uint32_t)(air_arp_now() + 0.5f) : 0u), pf(ct->size), pf(ct->whisper), p1(choir() ? chord_n : 0u), p1(hs.n | 8u * hs.held | 16u * hs.frozen), p1(ct->drum.on ? 64u | ct->drum.mask : 0u), p1(air_drum_step() & 127u), pf(busy_now), pf(ct->arp.change), pf(ct->shake.wild), p1(ct->shake.seed & 127u),
        p1(song_on() ? sg.at + 1u : 0u), p1(st_r & 127u), p1((uint32_t)strings()), p1(st_note[0]),
        p1(tr.now ? tr.sec + 1u : 0u), p1((uint32_t)(tr.e * 100.0f)), p1((layer(L_PAD) ? 1u : 0u) | (layer(L_BASS) ? 2u : 0u) | (layer(L_ARP) ? 4u : 0u) | (layer(L_TUNE) ? 8u : 0u)), p1(tr.round & 127u); break;     /* (build 30: the song's chord, the strings struck, how many there are, the lowest) */
    case 0x1F:                           /* a computer's page of controls: as the knobs and buttons do it, for good. Not while it is tested */
        p1(a), p1(!tst.on);
        i = n > 2u ? q[2] : 0u;
        if (a == 6u && i < P_N) {        /* what a control can be, one after another (none: it is a number) */
            p1(i), par_range(i, &lo, &hi);
            const int job = (ISMOD(i) && !((i - P_M0) & 1u)) || i == P_WTO;
            if (job || (!ISMOD(i) && PAR[i].fmt == F_LIST))
                for (; lo <= hi; lo++)
                    ps(job ? jname((uint32_t)lo) : i == P_BY && !lo ? "TILT OR HEIGHT" : PAR[i].list[lo]);
        } else if (a == 7u) {
            for (i = 0; i < NSOUND; i++)
                ps(SOUND[i].name);
        } else if (a == 0u && i < P_N && n > 4u) {
            if (!tst.on)
                set_to(i, (int32_t)U2(3) - 8192);
            p1(i), p2((uint32_t)(P(i) + 8192));
        } else if (tst.on) {
            ;
        } else if (a == 1u && i < NSOUND) {
            sound_load(i), app_say(SOUND[i].name, "");
        } else if (a == 2u && i < M_N) {
            mode_set(i, 1);
        } else if (a == 3u) {
            playing = i != 0u, app_say("SOUND", i ? "ON" : "OFF");
        } else if (a == 4u) {
            save_it(), p1(set_dirty);
        } else if (a == 5u && i < SRC_N && two_way(i) && n > 3u) {      /* left does the same as right, or the opposite */
            const uint8_t b = (uint8_t)(1u << (i == SRC_SIDE));
            set.same = (uint8_t)(q[3] ? set.same | b : set.same & ~b), set_dirty = 1;
        }
        break;
    default: if (a < SRC_N) p1(a), p1(src_has(a)), ps(src_name(a)), ps(dead(a) ? dead(a) : ""), ps(always(a) ? always(a) : ""); break;
    }
    (void)end();
    return 1;
}
