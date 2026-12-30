/* SPDX-License-Identifier: MPL-2.0 */
/* TRACK: a piece that writes itself, for one pair of hands. Its conductor goes through eight parts, of eight bars each: it writes their chords and a small
 * tune, and lets the layers in as the ENERGY rises: a pad, a bass, the arpeggio, the drums, the tune, strings nobody strums. You play the solo over it, and
 * the tune makes room while you do. What moves the energy: the part itself; a movement (the job ENERGY); in HAND the fingers (FINGERS: LAYERS). A shake
 * throws the dice: other chords, another tune, from the next bar. Once round, it writes itself anew. The same throw is always the same piece.
 * It uses no control twice: TEMPO, KEY, the drums' and the arpeggio's own pages, KEYS LEVEL for pad and bass, and a SONG of yours in place of its chords */
enum { L_PAD, L_BASS, L_ARP, L_KICK, L_HAT, L_SNARE, L_TUNE, L_N };
typedef struct {
    uint8_t mood, arc, pad, bass, arp, tune;     /* the voices of each, + 1; 0 the sound's own */
    uint8_t mix[4];                      /* how loud the pad, the bass, the arpeggio and the tune are, against each other: 100 as they come */
    uint16_t riff;                       /* the bass, a bit a sixteenth: neighbours are one long note */
    uint8_t from[L_N];                   /* the energy each layer needs, 0..100; 200 never */
    const char *wand, *hand;             /* how to play it */
} track_t;
#define V1(v) (V_##v + 1)
static const track_t TRACK[TRACK_N - 1] = {
    {0, 0, V1(STRINGS), V1(SINE), 0, V1(BELLS), {34, 34, 100, 200}, 0xFFFF, {0, 34, 200, 200, 200, 200, 44}, "TILT SINGS. ROLL RAISES THE TIDE. SHAKE FOR NEW CHORDS.", "HEIGHT SINGS. FINGERS LET LAYERS IN. PINCH FREEZES."},
    {1, 1, V1(SWARM), V1(ANALOG), V1(PLUCK), V1(ANALOG), {60, 95, 85, 190}, 0x3636, {0, 24, 42, 50, 60, 70, 82}, "TILT HOWLS. ROLL RIGHT FOR THE CHASE, LEFT TO HIDE.", "FINGERS LET THE PACK IN. A FIST HIDES. PINCH FREEZES."},
    {2, 2, V1(STRINGS), V1(ANALOG), V1(WAVES), V1(GLASS), {44, 72, 62, 150}, 0x7777, {0, 22, 10, 200, 62, 200, 80}, "THE TUNE REWRITES ITSELF. ROLL: ENERGY. THUMB: BRIGHT.", "FINGERS LET LAYERS IN. SLIDE SIDEWAYS TO CHANGE THE TUNE."},
    {3, 0, V1(WIND), V1(SINE), 0, V1(GLASS), {40, 36, 100, 170}, 0xFFFF, {0, 40, 200, 200, 200, 200, 62}, "DRAW YOUR THUMB OVER THE STRINGS. TILT SINGS ALONG.", "SLIDE YOUR HAND OVER THE STRINGS. A FIST THINS IT OUT."},
    {1, 1, V1(ORGAN), V1(SINE), 0, V1(VALVE), {55, 105, 100, 150}, 0x0CE7, {0, 20, 200, 38, 56, 48, 72}, "TILT LEADS. THUMB UP: MORE ECHO. ROLL: ENERGY.", "FINGERS LET LAYERS IN. PINCH, AND THE DEN FREEZES."},
    {2, 1, V1(PAINTED), V1(PAINTED), V1(PAINTED), V1(PAINTED), {62, 115, 90, 180}, 0x3333, {0, 26, 40, 48, 58, 68, 76}, "ALL OF IT IS YOUR FACE: PAINT PAGE, THEN SCAN ON THE PHONE.", "ALL OF IT IS YOUR FACE: PAINT PAGE, THEN SCAN ON THE PHONE."},
    {3, 2, V1(WAVES), V1(SINE), 0, V1(BELLS), {42, 72, 100, 170}, 0x00FF, {0, 28, 200, 36, 46, 42, 60}, "TILT HUMS. SHAKE FOR OTHER CHORDS. ROLL: ENERGY.", "HEIGHT HUMS. FINGERS LET LAYERS IN. PINCH FREEZES."},
    {0, 2, V1(SINGER), V1(SWARM), 0, V1(STRINGS), {44, 40, 100, 160}, 0xFFFF, {0, 38, 200, 58, 200, 80, 70}, "SLOW AND WIDE: ONE LONG HOWL. ROLL CALLS THE DRUMS.", "OPEN YOUR HAND SLOWLY AND THE DAY BREAKS. PINCH FREEZES."},
};
#undef V1
static const uint8_t ARC[6][8] = {{18, 42, 60, 84, 30, 66, 90, 40}, {28, 56, 74, 96, 26, 76, 100, 48}, {15, 30, 45, 60, 34, 74, 100, 52},
    {26, 50, 68, 98, 30, 74, 100, 44}, {32, 54, 68, 90, 56, 92, 40, 100}, {34, 52, 66, 80, 42, 72, 90, 48}};      /* (the last three are the genres') */
static const char *const PART_NAME[6][8] = {{"OPENING", "DRIFTING", "RISING", "FULL MOON", "STILL", "RISING", "FULL MOON", "SETTING"},
    {"FIRST TRACKS", "ON THE MOVE", "BUILDING", "THE CHASE", "HIDING", "BUILDING", "THE CHASE", "CATCHING BREATH"}, {"WAKING", "STIRRING", "WALKING", "RUNNING", "LISTENING", "CLIMBING", "THE TOP", "COMING HOME"},
    {"INTRO", "GROOVE", "BUILD", "DROP", "BREAK", "BUILD", "DROP", "OUTRO"}, {"INTRO", "VERSE", "LIFT", "CHORUS", "VERSE", "CHORUS", "BRIDGE", "LAST CHORUS"},
    {"INTRO", "THE LOOP", "LAYERS", "ALL OF IT", "STRIPPED", "LAYERS", "ALL OF IT", "FADING"}};
#define MOOD_N 7u
static const uint8_t MOOD[4][MOOD_N][2] = {      /* the chords each kind of piece chooses from: the first is home, the last two lead back to it */
    {{0, K_MIN9}, {8, K_MAJ7}, {3, K_MAJ7}, {5, K_MIN7}, {8, K_ADD9}, {10, K_ADD9}, {7, K_MIN7}}, {{0, K_MINOR}, {8, K_MAJOR}, {5, K_MINOR}, {3, K_MAJOR}, {1, K_MAJ7}, {10, K_MAJOR}, {7, K_MINOR}},
    {{0, K_MIN7}, {5, K_MIN7}, {3, K_MAJ7}, {8, K_MAJ7}, {0, K_SUS2}, {10, K_MAJOR}, {7, K_MIN7}}, {{0, K_MAJ9}, {9, K_MIN7}, {5, K_MAJ7}, {4, K_MIN7}, {2, K_MIN9}, {7, K_7SUS}, {5, K_MAJ9}}};
static uint32_t dice_of(uint32_t a, uint32_t b) { uint32_t h = (uint32_t)P(P_THROW) * 7919u + tr.round * 104729u + (uint32_t)P(P_TRACK) * 1299709u + a * 15485863u + b * 32452843u; h ^= h >> 15, h *= 0x2C1B3C6Du, h ^= h >> 12, h *= 0x297A2D39u; return h ^ h >> 15; }
static int16_t par_def(uint32_t p);
#include "genre.inc"
static void track_write(void)            /* this part's chords and tune */
{
    static const uint8_t FORM[3][8] = {{0, 0, 1, 2, 0, 1, 2, 0}, {0, 0, 1, 2, 0, 2, 1, 2}, {0, 0, 0, 2, 0, 0, 2, 0}};     /* (three sets of chords, that come back) */
    const track_t *k = track_of((uint32_t)P(P_TRACK));
    const uint32_t f = FORM[k->arc < 4u ? 0u : k->arc - 3u][tr.sec];
    uint32_t i, was = 0, at;
    memset(tr.pl, 0, sizeof tr.pl);
    if (is_genre())
        gen_write(f);
    for (i = 0; i < 4u && !is_genre(); i++) {
        const uint32_t d = dice_of(f + 1u, i) >> 4;
        at = !i ? (f == 1u ? 1u + d % 3u : 0u) : i == 3u ? MOOD_N - 1u - d % 2u : 1u + d % (MOOD_N - 1u);
        if (i && at == was)
            at = 1u + at % (MOOD_N - 1u);
        tr.pl[i].root = MOOD[k->mood][at][0], tr.pl[i].kind = MOOD[k->mood][at][1], tr.pl[i].len = 1, was = at;
    }
    for (i = 0, at = 2u + dice_of(f, 40u) % 3u, tr.hits = is_genre() ? tr.hits : 1u; i < 16u && !is_genre(); i++) {    /* two bars of eighths: when, and how high */
        const uint32_t d = dice_of(f + 20u, i);
        if ((d & 255u) < (i % 4u == 0u ? 150u : i % 2u ? 50u : 100u))
            tr.hits |= 1u << i;
        at = (uint32_t)clamp((int32_t)at + (int32_t)(d >> 8 & 3u) - 1 - (at > 4u) + (at < 1u), 0, 7);
        tr.high[i] = (uint8_t)at;
    }
    tr.thrown = (uint8_t)P(P_THROW);
    if (!P(P_SONG))
        song_show();
}
static int layer(uint32_t l) { return tr.lv[l] > 0.02f; }
static const char *part_name(void) { return tr.now ? PART_NAME[track_of(tr.now)->arc][tr.sec + tr.jump] : "-"; }
static void track_part(uint32_t s, int32_t bar)
{
    tr.sec = (uint8_t)s, tr.sec0 = bar, tr.jump = 0;
    sg.due = -1.0f, sg.strokes = 0;
    track_write();
}
static void track_run(float dt)          /* before the song: which part it is, and how much energy there is */
{
    static const float FEW[5] = {0.0f, 0.3f, 0.52f, 0.76f, 1.0f}, SLOW[L_N] = {1.2f, 0.25f, 0.5f, 0.02f, 0.02f, 0.02f, 0.1f};
    const uint32_t t = (uint32_t)P(P_TRACK);
    const float b = air_beat();
    float e;
    uint32_t i;
    gen_watch();
    {   /* another track, or the drums switched on, begins at once, stopped or not; and with no music there is nothing to be stopped */
        static int16_t t_, d_;
        if (t != (uint32_t)t_ || P(P_DRON) > d_ || (!t && !P(P_DRON)))
            band = 1;
        if (!t && t_ && !P(P_SONG))
            song_show();                 /* (the track's chord is no longer the one shown) */
        t_ = (int16_t)t, d_ = P(P_DRON);
    }
    if (!t || !playing || !band) {
        tr.now = 0;
        for (i = 0; i < L_N; i++)
            tr.lv[i] = 0.0f;
        return;
    }
    if (t != tr.now) {                   /* it begins */
        tr.now = (uint8_t)t, tr.round = 0, tr.base = tr.bar = -1, tr.e = 0.0f;
        track_part(0, 0);
    }
    if (b >= 0.0f) {
        int32_t bar = (int32_t)(b * 0.25f);
        if (tr.base < 0 || bar < tr.base)
            tr.base = bar + (b - 4.0f * (float)bar > 1.0f), tr.bar = -1, tr.sec0 = 0, sg.due = -1.0f;
        bar = bar < tr.base ? 0 : bar - tr.base;
        if (bar != tr.bar) {
            tr.bar = bar;
            if (tr.jump || bar - tr.sec0 >= 8) {
                const int32_t s = (int32_t)tr.sec + (tr.jump ? tr.jump : 1);
                if (s > 7)
                    tr.round++;          /* round again, and everything is new. (The opening is only for the beginning) */
                if (is_genre() && gn.made != P(P_THROW))
                    gen_put();
                track_part(s > 7 ? 1u : s < 0 ? 0u : (uint32_t)s, bar);
            } else if (tr.thrown != P(P_THROW)) {
                if (is_genre())
                    gen_put();
                track_part(tr.sec, tr.sec0);
            }
        }
    }
    e = (float)ARC[track_of(t)->arc][tr.sec] * 0.01f + (tr.sec ? ((float)(dice_of(60u, tr.sec) & 255u) / 255.0f - 0.5f) * 0.1f : 0.0f);
#ifdef PLAT_HOST
    if (tr.force)
        e = 1.0f;
#endif
    if (P(P_FING) == 3 && set.mode == M_HAND && pl.here)
        e = 0.35f * e + 0.65f * FEW[hs.n > 4u ? 4u : hs.n];
    e = fm_clampf(e + mods[D_ENERGY], 0.0f, 1.0f);
    tr.e += (e - tr.e) * (tr.e <= 0.0f ? 1.0f : dt / (dt + 0.25f));
    for (i = 0; i < L_N; i++) {
        const float at = (float)track_of(t)->from[i] * 0.01f;
        const int on = tr.e >= at - (tr.lv[i] > 0.5f ? 0.03f : 0.0f);
        tr.lv[i] += ((on ? 1.0f : 0.0f) - tr.lv[i]) * (dt / (dt + SLOW[i]));
    }
}
static void track_play(air_ctl_t *c)     /* after the song: the layers' notes */
{
    const track_t *k;
    const float b = air_beat(), more = 0.65f + 0.45f * tr.e;     /* (more energy is louder, too) */
    uint32_t i, n = 0;
    c->bed.on = tr.now != 0;
    if (!tr.now)
        return;
    k = track_of(tr.now);
    c->bed.chop = is_genre() ? 2 | (gn.chop != ALL) : 0;
    c->bed.arp = tr.lv[L_ARP] * c->pluck * (float)k->mix[2] * 0.01f;
    c->bed.pad = k->pad, c->bed.bass = k->bass, c->bed.arpv = k->arp, c->bed.tune = k->tune;
    c->bright = fm_clampf(c->bright + (tr.e - 0.6f) * 0.2f, 0.0f, 1.0f);
    c->drum.on = 1;                      /* (they carry the clock, heard or not) */
    if (!P(P_DRON))
        c->drum.mask = 0;
    else
        c->drum.mask &= (tr.lv[L_KICK] > 0.5f ? 1u : 0u) | (tr.lv[L_SNARE] > 0.5f ? 2u : 0u) | (tr.lv[L_HAT] > 0.5f ? 4u : 0u) | (tr.lv[L_HAT] > 0.5f && (tr.e > 0.8f || is_genre()) ? 8u : 0u);
    if (tr.bar - tr.sec0 == 7 && b >= 0.0f && b * 0.25f - (float)(int32_t)(b * 0.25f) > 0.5f)
        c->shake.wild = fm_maxf(c->shake.wild, 0.55f), c->shake.seed += tr.sec;      /* the last half bar before the next part: a fill */
    if (!choir() && !(song_page() && keys_held)) {       /* the pad and the bass have the keys' voices. (On SONG CHORDS a key held is yours to hear) */
        const uint32_t q = b < 0.0f ? 0u : is_genre() ? gen_step(b) : (uint32_t)(b * 4.0f) & 15u;
        const int struck = !is_genre() || gn.chop >> q & 1u;
        const int32_t low = 40 + (int32_t)((sg.root + 8u) % 12u) + (!is_genre() ? 0 : gn.up >> q & 1u ? 12 : gn.fifth >> q & 1u ? ((sg.mask >> ((sg.root + 6u) % 12u) & 1u) ? 6 : 7) : 0);
        c->keys = PF(P_KEYS) * 1.25f * c->pluck;
        c->held[0] = layer(L_BASS) && k->riff >> q & 1u ? 0x100u | (uint32_t)low : c->held[0] & 0x7Fu;
        c->bed.part[0] = tr.lv[L_BASS] * more * (float)k->mix[1] * 0.0115f;
        for (i = 0; i < (uint32_t)sg.n && n < 3u; i++)
            if (sg.n <= 3 || (sg.by[i] != 0.0f && !(sg.n > 4 && sg.by[i] == 7.0f)))      /* (the bass has the root, if there is no room for it) */
                n++, c->held[n] = (struck ? 0x100u : 0u) | (uint32_t)(57 + (int32_t)((sg.root + (uint32_t)sg.by[i] + 3u) % 12u)), c->bed.part[n] = tr.lv[L_PAD] * more * (float)k->mix[0] * 0.0072f;
        for (; n < 3u; n++)
            c->held[n + 1u] &= 0x7Fu;
        for (i = 1; i < 4u; i++)
            if (!layer(L_PAD))
                c->held[i] &= 0x7Fu;
    }
    if (b >= 0.0f) {                     /* the tune, in eighths: it plays less while you do; and strings that nobody has touched for a while */
        const int32_t q = (int32_t)(b * 2.0f), at = q & (is_genre() ? 31 : 15);
        if (q != tr.eighth) {
            const uint32_t d = dice_of(90u + (uint32_t)q, 3u);
            const int busy = c->level > 0.05f && pl.still < 0.7f;
            tr.eighth = q;
            if (tr.lv[L_TUNE] > 0.5f && tr.hits >> at & 1u && !(busy && d & 3u) && sg.n > 0 && !tr.ping_v) {
                const int32_t h = tr.high[at] + ((tr.bar & 3) == 3 && at > 8);
                tr.ping = (uint8_t)(69 + (int32_t)((sg.root + 3u) % 12u) + (int32_t)sg.by[h % sg.n] + 12 * (h / sg.n > 1 ? 1 : h / sg.n));
                if (is_genre())
                    tr.ping = (uint8_t)gen_tune((uint32_t)at);
                tr.ping_mix = k->mix[3];
                tr.ping_v = (uint8_t)(45 + (at & 3 ? 0 : 25) + (int32_t)(d >> 8 & 15u));
            }
            if (strings() && !(q & 7) && tr.e > 0.3f && plat_ms() - st_when > 5000u) {
                sg.stroke = 1, sg.hold = P(P_SNXT) == 1;
                for (i = 0; i < 7u && i < (uint32_t)strings(); i++)
                    strum_put(i, 50u + 4u * i);
            }
        }
    }
}
