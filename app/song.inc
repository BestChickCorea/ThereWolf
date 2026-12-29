/* SPDX-License-Identifier: MPL-2.0 */
/* SONG: up to eight chords, one after another, for STRUM, the choir and the arpeggio alike. A ready-made one stands on KEY; turning anything in it makes
 * it one of YOURS (four of them, kept from build to build). What moves it on: a strum, the beat, a fist, the phone's chord buttons, or the keys: the white
 * ones, from the lowest, are its chords one to eight.
 * STRUM: the chord as strings, low to high, for the thumb (web/strum.js says which it crosses) or for a hand sliding over the phone */
static const uint16_t KIND[K_N] = {0, 0, 0x091, 0x089, 0x491, 0x891, 0x489, 0x095, 0x08D, 0x495, 0x895, 0x48D, 0x291, 0x289, 0x085, 0x0A1, 0x4A1, 0x049, 0x449, 0x249, 0x111, 0x081, 0};   /* bit k: k semitones above its root */
#define MA K_MAJOR
#define MI K_MINOR
static const uint8_t READY[SONG_N - SONG_READY][8][3] = {      /* semitones above KEY, the kind, how long */
    {{0, MA, 1}, {7, MA, 1}, {9, MI, 1}, {5, MA, 1}}, {{9, MI, 1}, {5, MA, 1}, {0, MA, 1}, {7, MA, 1}}, {{0, MA, 1}, {9, MI, 1}, {5, MA, 1}, {7, MA, 1}},
    {{0, MI, 1}, {8, MA, 1}, {3, MA, 1}, {10, MA, 1}}, {{0, MI, 1}, {10, MA, 1}, {8, MA, 1}, {7, MA, 1}}, {{0, K_MIN7, 1}, {5, K_7, 1}},
    {{2, K_MIN7, 1}, {7, K_7, 1}, {0, K_MAJ7, 1}, {9, K_7, 1}}, {{2, K_HALF, 1}, {7, K_7, 1}, {0, K_MIN6, 2}},
    {{9, K_MIN7, 1}, {2, K_MIN7, 1}, {7, K_7, 1}, {0, K_MAJ7, 1}, {5, K_MAJ7, 1}, {11, K_HALF, 1}, {4, K_7, 1}, {9, MI, 1}},
    {{0, K_7, 4}, {5, K_7, 2}, {0, K_7, 2}, {7, K_7, 1}, {5, K_7, 1}, {0, K_7, 1}, {7, K_7, 1}},
    {{0, MA, 1}, {0, K_7, 1}, {5, MA, 1}, {5, MI, 1}, {0, MA, 1}, {7, K_7SUS, 1}}, {{0, MA, 1}, {7, MA, 1}, {9, MI, 1}, {4, MI, 1}, {5, MA, 1}, {0, MA, 1}, {5, MA, 1}, {7, MA, 1}},
    {{5, K_MAJ7, 1}, {7, K_7, 1}, {4, K_MIN7, 1}, {9, K_MIN7, 1}}, {{0, K_MAJ9, 2}, {5, K_MAJ9, 2}}, {{0, K_SUS2, 1}, {5, K_SUS2, 1}, {10, K_SUS2, 1}, {7, K_SUS4, 1}},
    {{0, MA, 1}, {3, MA, 1}, {6, MA, 1}, {9, MA, 1}}, {{0, MI, 1}, {1, K_MAJ7, 1}, {0, MI, 1}, {11, K_DIM7, 1}}};
#undef MA
#undef MI
static struct {
    uint8_t at, moved, was_on, strokes, fist;
    int8_t dir;
    volatile uint8_t want, stroke, hold, knows;      /* want: a chord asked for, 1..8, 127 the next; stroke: a strum begins; hold: its strings wait until its chord is there; knows: the phone's page has strings */
    float own, beat, due, quiet, by[5];
    int32_t n;                           /* the chord now: its notes above its root, */
    uint32_t mask, keys, rnd;            /* and as notes of the octave, from C */
    uint8_t root;
} sg = {.dir = 1, .rnd = 7};
static struct {                          /* TRACK's conductor (track.inc) */
    uint8_t now, sec, thrown, force, high[32];
    volatile uint8_t ping, ping_v, ping_mix;       /* the tune's next note, for the sound's side: ping_v, how hard, last */
    int8_t jump;                         /* parts to go on or back, at the next bar */
    int32_t base, bar, sec0, eighth;     /* the bar it began on; the bar now and the one this part began on, from there */
    uint32_t round, hits;
    float e, lv[7];                      /* the energy, and how far in each layer is */
    place_t pl[8];
} tr;
static volatile uint32_t st_when;        /* when somebody last touched a string */
static volatile uint8_t st_note[16];     /* STRUM's strings now, low to high */
static volatile uint8_t st_q[32], st_v[32];
static volatile uint32_t st_w, st_r, st_t[16];
static void strum_put(uint32_t s, uint32_t v)
{
    if (s < 16u && st_w - st_r < 32u)
        st_q[st_w & 31u] = (uint8_t)s, st_v[st_w & 31u] = (uint8_t)v, st_w = st_w + 1u;
}
static int song_page(void);
static int strings(void) { static const uint8_t N[] = {0, 5, 6, 8, 10, 12, 16}; return set.mode == M_MINI ? 0 : N[P(P_STRUM)]; }
static int arp_on(void) { return P(P_APAT) && !strings(); }      /* (they share their voices: STRUM comes first) */
static int song_used(void) { return strings() || choir() || P(P_APAT) || P(P_SCALE) == SCALE_N - 1 || P(P_TRACK); }
static int has_song(void) { return P(P_SONG) || P(P_TRACK); }    /* (a track without one writes its own) */
static int song_on(void) { return has_song() && song_used(); }
static place_t place_at(uint32_t i)
{
    const int32_t s = P(P_SONG);
    place_t e = {0, 0, 1, 0, 0};
    if (s >= SONG_READY)
        e.root = (uint8_t)((READY[s - SONG_READY][i][0] + P(P_KEY)) % 12), e.kind = READY[s - SONG_READY][i][1], e.len = READY[s - SONG_READY][i][2];
    else if (s)
        e = set.song[s - 1][i], e.root = (uint8_t)((e.root + P(P_KEY)) % 12);
    else if (P(P_TRACK))
        e = tr.pl[i], e.root = (uint8_t)((e.root + P(P_KEY)) % 12);
    e.len = e.len ? e.len : 1u;
    return e;
}
static int song_scale(void)              /* one of its chords comes from the scale */
{
    uint32_t i;
    for (i = 0; i < 8u; i++)
        if (place_at(i).kind == K_SCALE)
            return 1;
    return 0;
}
static uint32_t turned(uint32_t m, uint32_t by) { return ((m << by) | (m >> (12u - by))) & 0xFFFu; }     /* by 0..11 semitones up */
static uint32_t place_mask(const place_t *e)     /* its notes above its root */
{
    if (e->kind == K_SCALE) {
        const uint32_t sc = P(P_SCALE) == SCALE_N - 1 ? 0u : AIR_SCALE[P(P_SCALE)];
        float by[5];
        int32_t i, n = air_chord(sc, P(P_KEY), (float)(60 + e->root), CH_TRIAD, by);
        uint32_t m = 0;
        for (i = 0; i < n; i++)
            m |= 1u << ((uint32_t)(by[i] + 0.5f) % 12u);
        return m;
    }
    return e->kind == K_PLAYED ? e->mask : KIND[e->kind];
}
static uint32_t kind_of(uint32_t m)      /* what a set of notes above a root is called; K_PLAYED: nothing we know */
{
    uint32_t k;
    for (k = K_MAJOR; k < K_PLAYED; k++)
        if (KIND[k] == m)
            return k;
    return K_PLAYED;
}
static void place_name(uint32_t root, uint32_t mask, char *t)
{
    const uint32_t k = kind_of(mask);
    cat(t, NOTE[root % 12u]), cat(t, KIND_SHORT[k]);
}
static void song_show(void)              /* the three knobs of the chord chosen say what it is */
{
    const uint32_t i = (uint32_t)P(P_CPL) - 1u;
    const place_t e = place_at(i);
    set.p[P_CRT] = e.root, set.p[P_CKD] = e.kind, set.p[P_CLN] = e.len;
}
static int song_free(void)               /* an empty one of YOURS, 1..4; 0 none */
{
    uint32_t s, i;
    for (s = 0; s < SONG_READY - 1u; s++) {
        for (i = 0; i < 8u && !set.song[s][i].kind; i++)
            ;
        if (i == 8u)
            return (int)s + 1;
    }
    return 0;
}
static int song_yours(void)              /* about to be changed: a ready one is copied to one of yours first. 0: it can't be */
{
    place_t e[8];
    uint32_t i;
    const int to = song_free();
    char t[12] = "YOURS ";
    if (!has_song())
        return app_say("CHOOSE A SONG", "FIRST"), 0;
    if (P(P_SONG) && P(P_SONG) < SONG_READY)
        return 1;
    if (!to)
        return app_say("ALL FOUR ARE FULL", "CHANGE ONE OF YOURS"), 0;
    for (i = 0; i < 8u; i++)
        e[i] = place_at(i), e[i].root = (uint8_t)((e[i].root + 12 - P(P_KEY)) % 12);
    for (i = 0; i < 8u; i++)
        set.song[to - 1][i] = e[i];
    set.p[P_SONG] = (int16_t)to;
    num(to, t), app_say("NOW IT IS", t);
    return 2;
}
static int song_edit(uint32_t p, int32_t v)      /* 2: a message was shown, that should stay */
{
    const uint32_t i = (uint32_t)P(P_CPL) - 1u;
    const place_t was = place_at(i);
    int ok;
    place_t *e;
    if (has_song() && v == (p == P_CRT ? was.root : p == P_CKD ? was.kind : was.len))
        return 0;                        /* (as it is: a ready one stays one) */
    ok = song_yours();
    if (!ok)
        return song_show(), 2;
    e = &set.song[P(P_SONG) - 1][i];
    if (p == P_CRT) {
        e->root = (uint8_t)((v + 12 - P(P_KEY)) % 12);
        if (!e->kind)
            e->kind = K_SCALE;
    } else if (p == P_CKD) {
        if (v == K_PLAYED && !e->mask)
            e->mask = 0x091;
        e->kind = (uint8_t)v;
    } else {
        e->len = (uint8_t)v;
    }
    if (e->kind)
        sg.at = (uint8_t)i;              /* (heard at once) */
    song_show();
    return ok;
}
static int song_set(uint32_t p)          /* a control was set, by a knob or over USB: what goes along with it. 2: a message was shown */
{
    if (p == P_SONG || p == P_CPL || p == P_KEY || p == P_SCALE)
        song_show();
    return p >= P_CRT && p <= P_CLN ? song_edit(p, P(p)) : 0;
}
static void song_keep(uint32_t keys)     /* REC on its page: the keys held become this chord, and on to the next */
{
    const uint32_t i = (uint32_t)P(P_CPL) - 1u;
    uint32_t k, low = 0, m = 0, r, best = K_PLAYED;
    place_t *e;
    if (!keys) {
        app_say("HOLD A CHORD", "AND PRESS REC");
        return;
    }
    if (!has_song())
        set.p[P_SONG] = (int16_t)(song_free() ? song_free() : 0);
    if (!song_yours())
        return;
    for (k = NKEYS; k--;)
        if (keys >> k & 1u)
            low = k, m |= 1u << ((53u + k) % 12u);
    low = (53u + low) % 12u;
    for (k = 0, r = low; k < 12u && best == K_PLAYED; k++)       /* from the lowest key first, then from each of the others */
        if (m >> ((low + k) % 12u) & 1u)
            best = kind_of(turned(m, (12u - (low + k) % 12u) % 12u)), r = best == K_PLAYED ? low : (low + k) % 12u;
    e = &set.song[P(P_SONG) - 1][i];
    e->mask = (uint16_t)turned(m, (12u - r) % 12u), e->root = (uint8_t)((r + 12u - (uint32_t)P(P_KEY)) % 12u);
    e->kind = (uint8_t)(e->mask == 1u ? K_SCALE : best), e->len = e->len ? e->len : 1u;
    sg.at = (uint8_t)i;
    {
        char t[24] = "";
        place_name(r, place_mask(e), t);
        app_say(t, "KEPT");
    }
    set.p[P_CPL] = (int16_t)(i < 7u ? i + 2u : 1u);
    song_show();
    set_dirty = 1;
}
static void song_next(void)
{
    uint32_t i, n = 0, on[8], me = 0;
    for (i = 0; i < 8u; i++)
        if (place_at(i).kind) {
            if (i <= sg.at) me = n;
            on[n++] = i;
        }
    if (n < 2u) {
        sg.at = (uint8_t)(n ? on[0] : 0u);
        return;
    }
    sg.rnd = sg.rnd * 1664525u + 1013904223u;
    i = sg.rnd >> 16;
    switch (P(P_SORD)) {
    case 1: me = (me + n - 1u) % n; break;
    case 2:
        if ((int32_t)me + sg.dir < 0 || (int32_t)me + sg.dir >= (int32_t)n) sg.dir = (int8_t)-sg.dir;
        me = (uint32_t)((int32_t)me + sg.dir);
        break;
    case 3: me = (me + 1u + i % (n - 1u)) % n; break;      /* (never the same twice) */
    case 4: me = (me + (i % 10u < 6u ? 1u : i % 10u < 8u ? n - 1u : 2u)) % n; break;   /* mostly on, now and then back, or over one */
    default: me = (me + 1u) % n; break;
    }
    sg.at = (uint8_t)on[me];
}
static void song_first(void)
{
    uint32_t i;
    for (i = 0; i < 7u && !place_at(i).kind; i++)
        ;
    sg.at = (uint8_t)(place_at(i).kind ? i : 0u), sg.dir = 1, sg.strokes = 0;
}
static void song_run(float dt, int sounds)       /* sounds: something is being played */
{
    static const uint8_t BEATS[] = {0, 0, 2, 4, 8, 16, 0};
    static int16_t was_song = -1;
    const uint32_t new_ = keys_held & ~sg.keys, stroke = sg.stroke;
    const float bpm = air_clock_bpm() > 0.0f ? air_clock_bpm() : (float)P(P_ATMP), b = air_beat(), len = (float)BEATS[P(P_SNXT)];
    uint32_t want = sg.want, k;
    place_t e;
    sg.want = 0, sg.stroke = 0, sg.keys = keys_held;
    if (P(P_SONG) != was_song)
        was_song = P(P_SONG), song_first(), sg.due = -1.0f;
    if (!song_on()) {
        sg.was_on = 0;
        return;
    }
    if (!sg.was_on)
        sg.was_on = 1, song_first(), sg.due = -1.0f;
    if (new_ && !song_page())
        for (k = 0; k < NKEYS; k++)
            if (new_ >> k & 1u) {
                static const int8_t W[12] = {0, -1, 1, -1, 2, -1, 3, 4, -1, 5, -1, 6};     /* the keys begin on F */
                if (W[k % 12u] >= 0)
                    want = 1u + ((uint32_t)W[k % 12u] + 7u * (k / 12u)) % 8u;
            }
    if (len > 0.0f) {                    /* on the beat: the drums', a clock's, or its own, from when you begin */
        const int ext = b >= 0.0f;
        sg.quiet = sounds || stroke ? 0.0f : sg.quiet + dt;
        sg.own += dt * bpm * (1.0f / 60.0f);
        if (ext ? b < sg.beat - 0.5f : sg.quiet > 2.0f + len * (float)place_at(sg.at).len * 60.0f / bpm)
            sg.due = -1.0f;
        sg.beat = ext ? b : sg.own;
        if (sg.due < 0.0f && !want)
            song_first();
        if (sg.due < 0.0f && !ext)
            sg.own = sg.beat = 0.0f;
        if (sg.due < 0.0f || want)       /* (a chord chosen by hand begins a turn of its own) */
            sg.due = (ext && !want ? (float)(int32_t)(sg.beat * 0.25f) * 4.0f : ext ? (float)(int32_t)(sg.beat + 0.5f) : sg.beat) + len * (float)place_at(want && want < 9u ? want - 1u : sg.at).len;
        else if (sg.beat + 0.02f * bpm * (1.0f / 60.0f) >= sg.due) {       /* (a moment early, so that the arpeggio's note on the beat is the new chord's) */
            song_next(), sg.due += len * (float)place_at(sg.at).len;
            if (sg.due < sg.beat)
                sg.due = sg.beat + len;
        }
    } else if (P(P_SNXT) == 1 && stroke) {
        if (sg.strokes >= place_at(sg.at).len)
            song_next(), sg.strokes = 0;
        sg.strokes++;
    } else if (P(P_SNXT) == 6 && set.mode == M_HAND) {
        const int f = pl.here && ph.shape == 1u;
        if (f && !sg.fist)
            song_next();
        if (pl.here && ph.shape)
            sg.fist = (uint8_t)f;
    }
    if (want == 127u)
        song_next();
    else if (want && want < 9u) {
        if (place_at(want - 1u).kind)
            sg.at = (uint8_t)(want - 1u), sg.strokes = 0;
    }
    e = place_at(sg.at);
    sg.root = e.root, k = place_mask(&e);
    sg.mask = turned(k, e.root);
    if (!k)
        k = 1u, sg.mask = 1u << e.root;  /* (an empty song: one note) */
    {   /* its notes above the root: a ninth goes over the top */
        uint32_t i, n = 0, top = 0, all = 0;
        for (i = 0; i < 12u; i++)
            all += k >> i & 1u;
        for (i = 0; i < 12u && n < 5u; i++)
            if (k >> i & 1u) {
                if (i == 2u && k & 0x18u) { top = 1; continue; }
                sg.by[n++] = (float)i;
            }
        if (top && n < 5u)
            sg.by[n++] = 14.0f;
        sg.n = (int32_t)n;
        (void)all;
    }
}
static void strings_tune(int air)        /* the chord, from its root up, as many strings as there are. air: from where the hand is */
{
    const int32_t N = strings(), low = 12 * (P(P_OCT) + 1) + P(P_KEY);
    int32_t i, q = low - 5;
    uint32_t mask = sg.mask, root = sg.root;
    if (!song_on()) {
        for (mask = 0, i = 0; i < (int32_t)chord_n; i++)
            mask |= 1u << (chord[i] % 12u);
        root = chord_root % 12u;
    }
    if (!mask)
        mask = 1u << root;
    if (air)
        q = (int32_t)chord_root - 12;
    for (; (uint32_t)(q % 12) != root; q++)
        ;
    for (i = 0; i < N; q++)
        if (mask >> (q % 12) & 1u)
            st_note[i++] = (uint8_t)(q > 108 ? 97 + (q - 97) % 12 : q);
}
static void strum_hand(float dt)         /* HAND: it slides over the strings */
{
    static float was = -1.0f, rest;
    static int8_t dir;
    const int32_t N = strings();
    const float u = fm_clampf(0.5f + 0.5f * pl.src[SRC_SIDE], 0.0f, 0.999f);
    int32_t a, z;
    if (!N || set.mode != M_HAND || !pl.here) {
        was = -1.0f;
        return;
    }
    if (was < 0.0f) {
        was = u, dir = 0;
        return;
    }
    a = (int32_t)(was * (float)N), z = (int32_t)(u * (float)N);
    rest += dt;
    if (a != z && fm_fabsf(u - was) * (float)N > 0.3f) {
        const int8_t d = z > a ? 1 : -1;
        const float v = fm_clampf(fm_fabsf(u - was) / dt * 0.5f, 0.25f, 1.0f);
        if (d != dir || rest > 0.4f)
            sg.stroke = 1, sg.hold = P(P_SNXT) == 1, st_when = plat_ms();
        dir = d, rest = 0.0f;
        for (; a != z; a += d)
            strum_put((uint32_t)(a + d), (uint32_t)(v * 127.0f));
        was = u;
    } else if (a == z) {
        was = u;
    }
}
static void song_tell(uint32_t now)      /* to the phone: how many strings, the chords' names, which is on now (docs/PROTOCOL.md) */
{
    static uint32_t t;
    static int16_t told[9], n_told, at_told;
    const int told_ = song_on() && (!P(P_TRACK) || strings());      /* (a track without strings leaves the thumb its own page) */
    const int16_t n = (int16_t)(strings() | (told_ ? 64 : 0)), at = (int16_t)(told_ ? sg.at + 1 : 0);
    uint32_t i;
    if (!phone_on() || testing(0)) {
        n_told = at_told = -1, sg.knows = 0;
        for (i = 0; i < 9u; i++)
            told[i] = -1;
        return;
    }
    if (now - t < 12u || (!n && n_told <= 0))
        return;
    t = now;
    if (n != n_told) {
        to_phone(114u, (uint32_t)n), n_told = n;
        return;
    }
    for (i = 0; i < 9u; i++) {
        uint32_t root = 0, kind = 0;
        if (i ? told_ : !song_on() && chord_n) {
            place_t e = i ? place_at(i - 1u) : (place_t){chord_root % 12u, K_PLAYED, 1, 0, 0};
            if (!i) {
                uint32_t k;
                for (k = 0; k < chord_n; k++)
                    e.mask |= (uint16_t)(1u << ((chord[k] + 120u - chord_root) % 12u));
            }
            root = e.root, kind = e.kind ? kind_of(place_mask(&e)) : 0u;
        }
        if (told[i] != (int16_t)(root | kind << 4)) {
            told[i] = (int16_t)(root | kind << 4);
            to_phone(116u, i), to_phone(117u, root), to_phone(118u, kind);
            return;
        }
    }
    if (at != at_told)
        to_phone(115u, (uint32_t)at), at_told = at;
}
