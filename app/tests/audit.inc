/* SPDX-License-Identifier: MPL-2.0 */
/* The simulator's conflict check (expect audit 0): in many states of the instrument, is each lit control heard when it is turned, and each
 * dim one not? And each movement's job, against what the matrix says of it? Sound, not settings: two renders are compared. */
#define AU_N 16
static float au_l[256], au_r[256], au_ref[AU_N * 420], au_rr[AU_N * 420];
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdlib.h>
/* a render in a process of its own, so that every one starts from the very same engine */
static void au_play(float *out, float *outr)      /* 2.4 s: nothing, the hand low, then high, gone; two keys along with it */
{
    uint32_t b, i, k, at = 0;
    const float was = pl.x;
    air_init();
    pl.still = 0.0f, pl.note = 57.0f, memset(&sg, 0, sizeof sg), sg.dir = 1, sg.rnd = 7, memset(&tr, 0, sizeof tr), tr.force = 1;
    memset(&hs, 0, sizeof hs), hs.n = 4;
    memset(ctl, 0, sizeof ctl), ctl_i = 0;
    for (i = 0; i < AIR_KEYS; i++)
        k_slot[i] = 0;
    for (b = 0; b < 420u; b++) {
        const float t = (float)b / 172.0f;
        pl.here = t > 0.15f && t < 1.7f, pl.t_here = 1u;
        pl.x = t < 0.9f ? 0.3f : 0.62f;
        pl.src[SRC_MAIN] = pl.x;
        keys_held = t > 0.2f && t < 1.6f ? 1u << 4 | 1u << 11 : 0u;
        if (set.mode == M_MINI && !choir() && !P(P_APAT) && t > 0.5f)      /* (there a key silences the hand) */
            keys_held = 0u;
        if (choir() || (strings() && by_keys()))      /* (one key, then another: two chords) */
            keys_held = t > 0.2f && t < 1.5f ? t < 0.7f ? 1u << 4 : t < 1.1f ? 1u << 11 : 1u << 6 : 0u;
        k_slot[0] = 5, k_slot[1] = 12;
        ph.shapes = 1, ph.shape = t < 0.5f ? 6 : t < 0.8f ? 3 : t > 1.2f && t < 1.45f ? 7 : 5;      /* fingers; and a pinch */
        notes(256.0f / 44118.0f);
        if (b % 40u == 30u)
            sg.stroke = 1;
        if (strings() && b % 40u >= 32u && st_note[b % 40u - 32u] && b % 40u - 32u < (uint32_t)strings())
            air_pluck((float)st_note[b % 40u - 32u], 0.8f, 0);
        if (tr.ping_v)
            air_pluck((float)tr.ping, (float)tr.ping_v / 127.0f, 1), tr.ping_v = 0;
        air_render(au_l, au_r, 256u, &ctl[ctl_i]);
        for (k = 0; k < AU_N; k++, at++) {
            float s = 0.0f, r = 0.0f;
            for (i = 0; i < 16u; i++)
                s += au_l[k * 16u + i] * (i & 1 ? 0.5f : 1.0f), r += au_r[k * 16u + i];
            out[at] = s, outr[at] = r;
        }
    }
    pl.x = was;
}
static float *au_sh;
static void au_ref_take(void)
{
    if (!fork()) {
        au_play(au_sh, au_sh + AU_N * 420), _exit(0);
    }
    wait(0);
    memcpy(au_ref, au_sh, sizeof au_ref), memcpy(au_rr, au_sh + AU_N * 420, sizeof au_rr);
}
static float au_diff(void)               /* how unlike the reference it is now: 0 the same */
{
    float d = 0.0f, e = 1e-6f, *now_ = au_sh, *nr = au_sh + AU_N * 420;
    uint32_t i;
    if (!fork()) {
        au_play(au_sh, au_sh + AU_N * 420), _exit(0);
    }
    wait(0);
    for (i = 0; i < AU_N * 420u; i++)
        d += fm_fabsf(now_[i] - au_ref[i]) + fm_fabsf(nr[i] - au_rr[i]), e += fm_fabsf(au_ref[i]) + fm_fabsf(au_rr[i]);
    return d / e;
}
static void au_state(char *t)
{
    sprintf(t, "%s notes by %s, arp %s%s, voice %s, scale %s", MODE_NAME[set.mode], P(P_BY) == 2 ? "choir" : P(P_BY) ? "keys" : "hand", P(P_APAT) ? "on" : "off", P(P_AAIR) ? " (air=speed)" : "", PAR[P_VOICE].list[P(P_VOICE)], PAR[P_SCALE].list[P(P_SCALE)]);
}
static int audit(void)
{
    static uint8_t seen[3][P_N][2];
    int bad = 0, n = 0;
    uint32_t m, by, arp, air_, v, g, k, s, d;
    char t[200];
    const uint8_t page = ui.page;
    static uint8_t keep[sizeof set];
    memcpy(keep, &set, sizeof set);
    memset(seen, 0, sizeof seen);
    au_sh = mmap(0, 2u * AU_N * 420u * sizeof(float), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    fflush(stdout);
    defaults();                          /* (the painted voice's waves are made once here, not in each of thousands of renders) */
    for (s = 0; s < 64u; s++)
        paint(0.005f), air_render(au_l, au_r, 256u, &ctl[ctl_i]);
    for (m = 0; m < M_N; m++) if (!getenv("TW_MODE") || (uint32_t)atoi(getenv("TW_MODE")) == m) for (by = 0; by < 3u; by++) if (!getenv("TW_BY") || (uint32_t)atoi(getenv("TW_BY")) == by) for (arp = 0; arp < 2u; arp++) if (!getenv("TW_ARP") || (uint32_t)atoi(getenv("TW_ARP")) == arp) for (air_ = 0; air_ <= arp; air_++) for (v = 0; v < (arp ? air_ ? 2u : 5u : 6u); v++) {      /* v 2: the painted voice, with a wobble */
        defaults();
        set.mode = (uint8_t)m;
        P(P_BY) = (int16_t)by, P(P_APAT) = (int16_t)(arp ? ARP_UP : 0), P(P_AAIR) = (int16_t)air_, P(P_VOICE) = v == 2u ? V_PAINTED : v ? V_SINGER : V_SINE, P(P_SCALE) = (int16_t)(v ? 3 : 0), P(P_VMODE) = (int16_t)(v ? 2 : 0), P(P_ECHO) = (int16_t)(v ? 30 : 0), P(P_ATMP) = 180, P(P_ALEAD) = 50, P(P_DRON) = (int16_t)v, P(P_DLEV) = 30, P(P_DUCK) = 20, P(P_WILD) = (int16_t)(v ? 40 : 0), P(P_FING) = (int16_t)(m == M_HAND && v && by != 2u ? 2 : 0);
        if (v == 2u)
            P(P_VOWEL) = 40, P(P_PLACE) = 1, P(P_WTO) = D_BRIGHT, P(P_WDEP) = 40, P(P_WTIME) = 1, P(P_V2) = V_SWARM + 1, P(P_V2TO) = TWO_HAND;
        if (v == 1u)                     /* (a second sound of another kind, for the arpeggio or the keys) */
            P(P_V2) = arp ? V_ORGAN + 1 : V_WAVES + 1, P(P_V2TO) = arp ? TWO_ARP : TWO_KEYS;
        const int track = v == (arp ? 4u : 5u), songs = !track && (v > 2u || (arp && v == 2u));      /* a song; and STRUM with it, or without */
        if (songs) {
            P(P_VOICE) = V_ANALOG, P(P_SCALE) = 3, P(P_VMODE) = 0, P(P_ARING) = 900, P(P_ATMP) = 240, P(P_SNXT) = v == 3u ? 1 : 2, P(P_SONG) = v == 4u ? 0 : 5, P(P_STRUM) = v > 2u ? 3 : 0;
            P(P_WTO) = 0, P(P_V2) = v == 3u ? V_ORGAN + 1 : 0, P(P_V2TO) = v == 3u ? TWO_ARP : TWO_HAND, P(P_CPL) = 1;
            song_show();
        }
        if (arp && v == 1u)
            P(P_APAT) = ARP_TURING, P(P_TCHG) = 50, P(P_ASPD) = 5;
        if (track)                       /* a track: all its layers in (tr.force); with drums, or with an arpeggio and none */
            P(P_TRACK) = arp ? 3 : m == M_HAND ? GEN_1 + 1 : 2, P(P_VOICE) = V_REED, P(P_SCALE) = 3, P(P_ATMP) = 240, P(P_DRON) = !arp, P(P_KEYS) = 60, P(P_FING) = 0, P(P_ARING) = 300, P(P_SNXT) = 2, P(P_V2) = 0, P(P_WTO) = 0;
        if (track && is_genre()) {       /* (it has written its song before the first look; then as the track is) */
            gen_watch();
            for (s = 1; s < SRC_N; s++)
                P(P_M0 + 2u * s) = 0;
            P(P_ATMP) = 240, P(P_SNXT) = 2, P(P_FING) = 0, P(P_BRIGHT) = 40, P(P_VOICE) = V_REED, P(P_SCALE) = 3;
        }
        ph.shapes = 1, ph.turn = 8192, pl.here = 1, pl.raw = m == M_MINI ? 3.0f : 40.0f, playing = 1;
        for (s = 0; s < SRC_N; s++)
            pl.src[s] = 0.7f;
        memset(&tr, 0, sizeof tr), tr.now = (uint8_t)P(P_TRACK);
        for (s = 0; s < L_N; s++)
            tr.lv[s] = tr.now ? 1.0f : 0.0f;
        au_state(t), ui.page = PG_HOME;
        au_ref_take();
        for (g = 0; g < PG_N; g++) for (k = 0; k < 4u; k++) {      /* every box on every page */
            uint32_t p;
            int32_t lo, hi, was;
            float best = 0.0f;
            ui.page = (uint8_t)g;
            if ((g == PG_CHORDS || g == PG_CHORDS + 1) && !k)      /* (there the keys sound, and pick no chord) */
                au_ref_take();
            if ((songs || track) && g == PG_FX) continue;
            if (v == 2u && !songs && g != PG_PAINT && g != PG_WOB && g != PG_TWO && g != PG_SOUND && g != PG_CHOIR)
                continue;
            if (g == PG_CTL || g == PG_PHONE || g == PG_MIDI || (p = knob(k)) == NONE || p == P_PLACE || p == P_CPL || p == P_RESP || p == P_STEADY || p == P_DIR || p == P_KEPT || p == P_SHWHAT)
                continue;
            par_range(p, &lo, &hi), was = P(p);
            {
                const char *why = idle(p);
                const int32_t to[6] = {lo, hi, lo + 1, (lo + hi) / 2, lo + 2 < hi ? lo + 2 : hi, lo + 3 < hi ? lo + 3 : hi};
                uint32_t q;
                for (q = 0; q < 6u && best < 0.02f; q++)
                    if (to[q] != was) {
                        static uint8_t all[sizeof set];
                        memcpy(all, &set, sizeof set);
                        P(p) = (int16_t)to[q];
                        if (p >= P_CRT && p <= P_CLN)
                            song_edit(p, to[q]);
                        best = fm_clampf(au_diff(), best, 9.0f);
                        memcpy(&set, all, sizeof set);
                        if (is_genre())
                            gen_make();
                    }
                P(p) = (int16_t)was, n++;
                if ((!why && best < 0.002f) || (why && best > 0.02f)) {
                    if (!seen[m][p][why != 0])
                        printf("AUDIT %s: %s (%s page) %s [%.4f] %s\n", t, pname(p), PAGE[g].name, why ? "is DIM but changes the sound:" : "is LIT but changes nothing", (double)best, why ? why : "");
                    seen[m][p][why != 0] = 1, bad++;
                }
            }
        }
        if (air_ == 0u && v < 2u) for (s = 0; s < SRC_N; s++) for (d = 1; d < D_N; d++) {     /* every movement to every job */
            const int16_t a0 = P(P_M0 + 2 * s), a1 = P(P_M0 + 2 * s + 1);
            float diff;
            int lit;
            P(P_M0 + 2 * s) = (int16_t)d, P(P_M0 + 2 * s + 1) = 0;
            au_ref_take();
            P(P_M0 + 2 * s + 1) = -60, diff = au_diff();
            P(P_M0 + 2 * s + 1) = 60, diff = fm_clampf(diff + au_diff(), 0.0f, 9.0f);
            lit = src_has(s) && !dead(s);
            n++;
            if (lit ? diff < 0.002f : diff > 0.02f) {
                static uint8_t sm[3][SRC_N][D_N];
                if (!sm[m][s][d])
                    printf("AUDIT %s: matrix %s to %s %s [%.4f] %s\n", t, src_name(s), D_NAME[d], lit ? "is LIT but changes nothing" : src_has(s) ? "is DIM but changes the sound" : "isn't listed but changes the sound", (double)diff, dead(s) ? dead(s) : "");
                sm[m][s][d] = 1, bad++;
            }
            P(P_M0 + 2 * s) = a0, P(P_M0 + 2 * s + 1) = a1;
        }
    }
    memcpy(&set, keep, sizeof set), ui.page = page;
    air_init();
    printf("audit: %d checks, %d wrong\n", n, bad);
    return bad;
}
