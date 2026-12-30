/* SPDX-License-Identifier: MPL-2.0 */
#include "air.h"
#include "fastmath.h"
#ifndef AIR_POOL
#ifdef __APPLE__                        /* (the simulator on a Mac: no such section) */
#define AIR_POOL
#else
#define AIR_POOL __attribute__((section(".pool")))
#endif
#endif
#define LOOP static inline __attribute__((always_inline))

/* ------------------------------------------------------------------------------------------ the notes --- */
#define S(...) S_(__VA_ARGS__, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
#define S_(a, b, c, d, e, f, g, h, i, j, k, l, ...) (1u << (a) | 1u << (b) | 1u << (c) | 1u << (d) | 1u << (e) | 1u << (f) | 1u << (g) | 1u << (h) | 1u << (i) | 1u << (j) | 1u << (k) | 1u << (l))
const uint16_t AIR_SCALE[SCALE_N] = {
    0, 0xFFF, S(0, 2, 4, 5, 7, 9, 11), S(0, 2, 3, 5, 7, 8, 10), S(0, 2, 3, 5, 7, 8, 11), S(0, 2, 3, 5, 7, 9, 11),   /* free, chromatic, major, minor, harmonic, melodic */
    S(0, 2, 3, 5, 7, 9, 10), S(0, 2, 4, 5, 7, 9, 10), S(0, 2, 4, 6, 7, 9, 11), S(0, 3, 5, 6, 7, 10),               /* dorian, mixolydian, lydian, blues */
    S(0, 2, 4, 7, 9), S(0, 3, 5, 7, 10), S(0, 2, 3, 7, 8), S(0, 1, 5, 7, 10), S(0, 4, 5, 7, 11), S(0, 2, 4, 6, 8, 10),   /* major and minor pentatonic, hirajoshi, in-sen, ryukyu, whole tone */
    S(0, 7), 0,                                                                                                    /* root and fifth; the keys held */
};
LOOP float step(float now, float to, float tau, float dt) { return tau <= dt ? to : now + (to - now) * (dt / (tau + dt)); }
LOOP int32_t ifloor(float x) { int32_t i = (int32_t)x; return i - ((float)i > x); }
LOOP int in_scale(uint32_t s, int32_t n, int32_t key) { int32_t k = (n - key) % 12; return s >> (k < 0 ? k + 12 : k) & 1u; }
float air_pull(float x, uint32_t s, int32_t key, float pull, float *on)
{
    int32_t a = ifloor(x), b;
    float t, k;
    if (!(s & 0xFFFu) || pull <= 0.0f)
        return x;
    b = a + 1;
    while (!in_scale(s, a, key))
        a--;
    while (!in_scale(s, b, key))
        b++;
    t = (x - (float)a) / (float)(b - a);
    if (pull >= 0.995f) {                            /* held: it lets go a little past the middle, so it never flickers */
        float mid = 0.5f, slack = 0.25f / (float)(b - a);
        if (*on == (float)a)
            mid += slack;
        else if (*on == (float)b)
            mid -= slack;
        *on = (float)(t < mid ? a : b);
        return *on;
    }
    *on = -1.0f;
    k = 1.0f / (1.0f - pull);                        /* t^k / (t^k + (1 - t)^k): steeper in the middle, flatter on the notes */
    if (t < 1e-4f || t > 1.0f - 1e-4f)
        return x;
    k = fm_exp2f(fm_clampf(k * fm_log2f((1.0f - t) / t), -30.0f, 30.0f));
    return (float)a + (float)(b - a) / (1.0f + k);
}

/* ----------------------------------------------------------------------------------------- the voices --- */
#include "waves.h"
#define MODES 5
#define BARS 7
typedef struct { const int16_t *t[16]; float w[16]; int32_t n; } mix_t;            /* what a painted voice reads now: tables, and how much of each */
typedef struct { float p, p2, p3, inc, lv, tgt, lp1, lp2, f1[3], f2[3], t; mix_t was;
    float q[BARS], a[MODES], mw[BARS], per, lp, dc;         /* struck: each mode's place, how loud it still is and its share; the string's period, its softening, its middle */
    uint32_t w, fill, rnd; int32_t soft; uint8_t kind, hit; } vox_t;
static vox_t vox[2 * (AIR_KEYS + 1) + AIR_ARP];
#define vx vox                           /* the hand's own, and the keys' four */
#define av (vox + AIR_KEYS + 1)          /* the arpeggio's */
#define lx (vox + AIR_KEYS + 1 + AIR_ARP)            /* the second sound along with the hand and the choir */
static float a_note = 57.0f, vib_ph, k_env[AIR_KEYS], k_note[AIR_KEYS];
static float wave_now;
float air_wave_now(void) { return wave_now; }
float air_note_now(void) { return a_note; }

LOOP float wrap(float p) { return p - (float)(int32_t)p; }
LOOP float sine(float p)                             /* p 0..1: a parabola and its correction, 0.1 % */
{
    float x = 2.0f * p - 1.0f, y = -4.0f * x * (1.0f - fm_fabsf(x));
    return 0.225f * (y * fm_fabsf(y) - y) + y;
}
LOOP float blep(float p, float inc)                  /* the corner of a saw, rounded */
{
    if (p < inc) { p = p / inc; return p + p - p * p - 1.0f; }
    if (p > 1.0f - inc) { p = (p - 1.0f) / inc; return p * p + p + p + 1.0f; }
    return 0.0f;
}
LOOP float saw(float p, float inc) { return 2.0f * p - 1.0f - blep(p, inc); }
LOOP float soft(float x) { x = fm_clampf(x, -3.0f, 3.0f); return x * (27.0f + x * x) / (27.0f + 9.0f * x * x); }

/* A E I O U: the first three formants of a singing voice, Hz, and their levels */
static const float FORM[5][3] = {{730, 1090, 2440}, {530, 1840, 2480}, {290, 2250, 3010}, {500, 850, 2410}, {320, 800, 2240}};
static const float FLEV[5][3] = {{1.0f, 0.55f, 0.12f}, {1.0f, 0.40f, 0.18f}, {1.0f, 0.22f, 0.16f}, {1.0f, 0.42f, 0.06f}, {1.0f, 0.25f, 0.04f}};

typedef struct { float g, k, a1, a2, a3, fg[3], fk[3], fl[3], idx, bright, src, even, breath; int32_t voice; mix_t mix; float mr[MODES], mw[BARS], md[MODES], hz, damp, a, b; } tone_t;

/* How much each voice is turned up or down, so that they are all about as loud to the ear (measured: tests/engine/air_test.c) */
static const float EVEN[V_N] = {0.89f, 0.76f, 1.38f, 1.0f, 0.82f, 1.24f, 0.89f, 0.88f, 0.88f, 1.05f, 1.45f, 0.86f, 0.84f, 0.84f, 1.30f, 0.95f};
/* The singer's own: a note whose harmonics fall on the vowel's formants rings out, 20 dB over one whose fall between them. So its loudness is
 * worked out, harmonic by harmonic, and most of the difference taken back. f: the formants, Hz */
static float singer_even(const tone_t *t, const float *f, float hz)
{
    const float cut = t->src * AIR_SR / (6.2832f * (1.0f - 0.5f * t->src)), top = f[2] * 1.3f;
    float pw = 1e-6f, h, fh;
    int32_t i, k;
    for (i = 1, h = 1.0f; i <= 32; i++, h += 1.0f) {
        fh = h * hz;
        if (i > 1 && fh > top)
            break;
        {
            const float lo = fh / cut, a = 0.2026f / (h * h * (1.0f + lo * lo));       /* a saw's harmonic, after its softening: its power */
            float sum = 0.0f;
            for (k = 0; k < 3; k++) {
                const float d = (fh / f[k] - f[k] / fh) / t->fk[k], l = 3.2f * t->fl[k];
                sum += l * l / (1.0f + d * d);
            }
            pw += a * sum;
        }
    }
    return fm_clampf(0.5f * fm_exp2f(-0.48f * fm_log2f(pw)), 0.1f, 3.5f);
}
/* PAINTED. A wave drawn by hand has corners and jumps, which up high would fold back as harsh, wrong tones. So each is kept six times over,
 * with 31, 15, 7, 3, 2 and 1 of its overtones, and a note reads the two that suit its pitch: none it plays passes 18 kHz. Each place has
 * two banks: a new wave is made in the one not heard, and faded over to */
#define WO 6u
#define WL 512u
static AIR_POOL int16_t wt[AIR_WAVES][2][WO][WL + 1u];
static const uint8_t WH[WO] = {31, 15, 7, 3, 2, 1};
static volatile uint8_t w_new[AIR_WAVES];            /* the bank asked for: the main loop's word */
static uint8_t w_cur[AIR_WAVES];
static float w_x[AIR_WAVES];                         /* how far over to it: the render's */
static float w_a[AIR_WAVES][32], w_b[AIR_WAVES][32], w_like[AIR_WAVES][AIR_WAVES];      /* each wave's overtones as they are heard, and how alike two are: 1 the same, 0 nothing in common, -1 opposite */
int air_wave(uint32_t place, const int8_t *pts)
{
    static float a[32], b[32], y[WL];
    float ms = 0.0f, k;
    uint32_t h, i, o, bank;
    if (place >= AIR_WAVES || w_new[place] != w_cur[place])
        return 0;
    bank = w_cur[place] ^ 1u;
    for (h = 1; h < 32u; h++) {                      /* its overtones (h 0, its middle, is left out) */
        a[h] = b[h] = 0.0f;
        for (i = 0; i < AIR_PTS; i++) {
            const float t = (float)(h * i % AIR_PTS) * (6.2831853f / (float)AIR_PTS), v = (float)pts[i] * (1.0f / 127.0f);
            a[h] += v * fm_sinf(t), b[h] += v * fm_cosf(t);
        }
        a[h] *= 2.0f / (float)AIR_PTS, b[h] *= 2.0f / (float)AIR_PTS;
        ms += (a[h] * a[h] + b[h] * b[h]) * fm_sqrtf(h < 8u ? (float)h : 8.0f);      /* (the ear hears the higher ones better) */
    }
    k = ms > 1e-5f ? 1.0f / fm_sqrtf(ms) : 0.0f;     /* as loud as each other: a flat line is silent */
    for (h = 1; h < 32u; h++) {
        const float e = k * fm_sqrtf(fm_sqrtf(h < 8u ? (float)h : 8.0f));
        w_a[place][h] = a[h] * e, w_b[place][h] = b[h] * e;
    }
    for (o = 0; o < AIR_WAVES; o++) {
        float s = 0.0f;
        for (h = 1; h < 32u; h++)
            s += w_a[place][h] * w_a[o][h] + w_b[place][h] * w_b[o][h];
        w_like[place][o] = w_like[o][place] = s;
    }
    for (o = 0; o < WO; o++) {
        int16_t *t = wt[place][bank][o];
        for (i = 0; i < WL; i++)
            y[i] = 0.0f;
        for (h = 1; h <= WH[o]; h++) {
            const float c = fm_cosf(6.2831853f * (float)h / (float)WL), s = fm_sinf(6.2831853f * (float)h / (float)WL);
            float p = b[h] * k, q = a[h] * k;        /* p cos + q sin, turned a step each time */
            if (fm_fabsf(p) + fm_fabsf(q) < 1e-5f)
                continue;
            for (i = 0; i < WL; i++) {
                const float r = p * c + q * s;
                y[i] += p;
                q = q * c - p * s, p = r;
            }
        }
        for (i = 0; i < WL; i++)
            t[i] = (int16_t)(int32_t)(fm_clampf(y[i], -1.95f, 1.95f) * 16384.0f);
        t[WL] = t[0];
    }
    w_new[place] = (uint8_t)bank;
    return 1;
}
static void waves_run(float dt)
{
    uint32_t i;
    for (i = 0; i < AIR_WAVES; i++)
        if (w_new[i] != w_cur[i] && (w_x[i] += dt * (1.0f / 0.012f)) >= 1.0f)
            w_cur[i] = w_new[i], w_x[i] = 0.0f;
}
static float loud(const float *w)        /* the waves together, w of each: how strong. Two alike add up, two unlike less, two opposite cancel */
{
    float s = 0.0f;
    uint32_t i, j;
    for (i = 0; i < AIR_WAVES; i++)
        for (j = 0; j < AIR_WAVES; j++)
            s += w[i] * w[j] * w_like[i][j];
    return fm_sqrtf(s > 0.04f ? s : 0.04f);
}
static void mix_set(mix_t *m, float at, float all, float hz)    /* at: 0 the first wave .. 1 the last; all: how much of the others sounds along, 1 as much of each */
{
    const float x = fm_clampf(fm_log2f(hz * (31.0f / 18000.0f)) + 1.0f, 0.0f, (float)(WO - 1u)), g = fm_clampf(at, 0.0f, 1.0f) * (float)(AIR_WAVES - 1);
    const uint32_t o = x >= (float)(WO - 1u) ? WO - 2u : (uint32_t)x, p = g >= (float)(AIR_WAVES - 1) ? AIR_WAVES - 2u : (uint32_t)g;
    const float fo = x - (float)o, fp = g - (float)p;
    float s[AIR_WAVES] = {0};
    uint32_t q, j, k;
    s[p] = 1.0f - fp, s[p + 1u] = fp;
    if (all > 0.004f) {                  /* TOGETHER: as loud as the one was, on its way to as loud as any drawn wave */
        float l = loud(s);
        l += (1.0f - l) * all;
        for (q = 0; q < AIR_WAVES; q++)
            s[q] += (1.0f - s[q]) * all;
        l /= loud(s);
        for (q = 0; q < AIR_WAVES; q++)
            s[q] *= l;
    }
    m->n = 0;
    for (q = 0; q < AIR_WAVES; q++)
        for (k = 0; k < 2u; k++) {
            const uint32_t bk = w_cur[q] ^ k;
            const float w = s[q] * (k ? w_x[q] : 1.0f - w_x[q]);
            if (w > 0.0f)
                for (j = 0; j < 2u; j++)
                    if ((j ? fo : 1.0f - fo) > 0.0f)
                        m->t[m->n] = wt[q][bk][o + j], m->w[m->n++] = w * (j ? fo : 1.0f - fo) * (1.0f / 16384.0f);
        }
}
/* WAVES: Pleroma's tables, the same way: eight tables of eight waves, each five times over (64, 32, 16, 8 and 4 overtones). a: along a table; b: from table to table */
static void waves_set(mix_t *m, float a, float b, float hz)
{
    const float x = fm_clampf(fm_log2f(hz * (64.0f / 18000.0f)) + 1.0f, 0.0f, 4.0f), g = fm_clampf(a, 0.0f, 1.0f) * 7.0f, h = fm_clampf(b, 0.0f, 1.0f) * 7.0f;
    const uint32_t o = x >= 4.0f ? 3u : (uint32_t)x, p = g >= 7.0f ? 6u : (uint32_t)g, f = h >= 7.0f ? 6u : (uint32_t)h;
    const float w[3] = {x - (float)o, g - (float)p, h - (float)f};
    uint32_t i;
    m->n = 0;
    for (i = 0; i < 8u; i++) {
        const float k = (i & 1u ? w[0] : 1.0f - w[0]) * (i & 2u ? w[1] : 1.0f - w[1]) * (i & 4u ? w[2] : 1.0f - w[2]);
        if (k > 0.004f)
            m->t[m->n] = (const int16_t *)(const void *)WAVES[f + (i >> 2)][p + (i >> 1 & 1u)][o + (i & 1u)], m->w[m->n++] = k * (1.0f / 100.0f);
    }
}
LOOP float mix8(const mix_t *m, uint32_t i, float f)
{
    float s = 0.0f;
    int32_t k;
    for (k = 0; k < m->n; k++) {
        const int8_t *t = (const int8_t *)(const void *)m->t[k];
        const float a = (float)t[i];
        s += m->w[k] * (a + ((float)t[(i + 1u) & 255u] - a) * f);
    }
    return s;
}
LOOP float mix_at(const mix_t *m, uint32_t i, float f)
{
    float s = 0.0f;
    int32_t k;
    for (k = 0; k < m->n; k++) {
        const float a = (float)m->t[k][i];
        s += m->w[k] * (a + ((float)m->t[k][i + 1u] - a) * f);
    }
    return s;
}
/* who: the keys' voices 0..3, each with a mouth a little of its own (BLEND); 4 the others */
static const float OWN_V[5] = {0.0f, 0.20f, -0.16f, 0.36f, 0.0f}, OWN_S[5] = {0.16f, -0.05f, 0.06f, -0.16f, 0.0f};
/* BELLS: five partials, each dying away at its own rate, from wood through glass and bell to gong: how high over the note, how loud, how long (seconds) */
static const float MR[4][MODES] = {{1, 3.93f, 9.24f, 13.2f, 17.0f}, {1, 2.76f, 5.40f, 8.93f, 13.3f}, {1, 1.19f, 2.0f, 3.01f, 4.17f}, {1, 1.59f, 2.65f, 3.65f, 5.10f}};
static const float ML[4][MODES] = {{1, 0.50f, 0.30f, 0.12f, 0.08f}, {1, 0.60f, 0.45f, 0.25f, 0.12f}, {1, 0.60f, 0.90f, 0.55f, 0.40f}, {1, 0.80f, 0.70f, 0.60f, 0.50f}};
static const float MD[4][MODES] = {{0.55f, 0.18f, 0.08f, 0.04f, 0.03f}, {2.0f, 0.9f, 0.5f, 0.3f, 0.2f}, {4.0f, 2.6f, 2.0f, 1.2f, 0.7f}, {3.2f, 2.6f, 2.0f, 1.5f, 1.1f}};
static void bells_set(tone_t *t, float of, float hz)
{
    const float g = fm_clampf(of, 0.0f, 1.0f) * 3.0f, hard = (t->bright - 0.45f) * 2.4f, up = fm_sqrtf(fm_clampf(440.0f / hz, 0.25f, 4.0f));
    const int32_t a = g >= 2.999f ? 2 : (int32_t)g;
    const float f = g - (float)a;
    float pw = 0.0f;
    int32_t k;
    for (k = 0; k < (int32_t)MODES; k++) {
        const float r = MR[a][k] + (MR[a + 1][k] - MR[a][k]) * f, h = r * hz;
        t->mr[k] = r;
        t->mw[k] = (ML[a][k] + (ML[a + 1][k] - ML[a][k]) * f) * (k ? fm_exp2f(fm_clampf(hard * fm_log2f(r), -9.0f, 1.0f)) : 1.0f) * fm_clampf((15000.0f - h) * (1.0f / 3000.0f), 0.0f, 1.0f);
        pw += t->mw[k] * t->mw[k];
        t->md[k] = fm_exp2f(-1.0f / (AIR_SR * 0.30f * up * fm_exp2f(fm_log2f(MD[a][k]) + (fm_log2f(MD[a + 1][k]) - fm_log2f(MD[a][k])) * f)));
    }
    pw = 1.0f / fm_sqrtf(pw);            /* (each as loud as the next) */
    for (k = 0; k < (int32_t)MODES; k++)
        t->mw[k] *= pw;
}
/* ORGAN: seven drawbars (16', 5 1/3', 8', 4', 2 2/3', 2', 1 1/3'), five ways they are often pulled, and a rotor that all of it stands in */
static const uint8_t BAR[BARS] = {1, 3, 2, 4, 6, 8, 12};           /* in halves of the note */
static const float PULL_[5][BARS] = {{0, 0, 1, 0.35f, 0, 0, 0}, {0.9f, 0, 1, 0.8f, 0, 0.25f, 0}, {1, 0.8f, 1, 0, 0, 0, 0.25f}, {0.7f, 0.2f, 1, 0.8f, 0.6f, 0.6f, 0.35f}, {1, 1, 1, 1, 1, 1, 1}};
static float rot_ph, rot_hz;
static void organ_set(tone_t *t, float hz)
{
    const float g = t->a * 4.0f;
    const int32_t i = g >= 4.0f ? 3 : (int32_t)g;
    float pw = 0.0f;
    int32_t k;
    for (k = 0; k < (int32_t)BARS; k++) {
        const float r = 0.5f * (float)BAR[k];
        t->mw[k] = (PULL_[i][k] + (PULL_[i + 1][k] - PULL_[i][k]) * (g - (float)i)) * (r > 1.0f ? fm_exp2f(fm_clampf((t->bright - 0.5f) * 2.4f * fm_log2f(r), -8.0f, 1.2f)) : 1.0f)
            * fm_clampf((15000.0f - r * hz) * (1.0f / 3000.0f), 0.0f, 1.0f);
        pw += t->mw[k] * t->mw[k];
    }
    pw = fm_minf(t->b * 3.0f, 1.0f) * 0.22f * sine(rot_ph) + 1.0f / fm_sqrtf(pw + 0.01f);
    for (k = 0; k < (int32_t)BARS; k++)
        t->mw[k] *= pw;
}
/* SCANNED: a ring of 32 weights on springs, moving slowly, read round once a turn of the note: so the sound is never still. It is pulled to a round
 * shape, and stirred by a push that goes to and fro (one that went round would pull the note off its pitch). b: how tight */
#define RING 32u
static AIR_POOL struct { float x[RING], o[RING], v[RING], at, k, k_was; } ring_[2 * (AIR_KEYS + 1) + AIR_ARP];
static void ring_step(uint32_t w, const tone_t *t)
{
    static float f[RING];
    const float T = 0.0015f * fm_exp2f(6.0f * t->b), push = 0.0012f + 0.030f * t->a * t->a;
    float ms = 0.0f;
    uint32_t i;
    const float at = 16.0f + 13.0f * sine(ring_[w].at = wrap(ring_[w].at + 0.0022f + 0.011f * t->a));
    for (i = 0; i < RING; i++) {
        const float *x = ring_[w].x;
        float d = (float)i - at;
        f[i] = T * (x[(i + 1u) & (RING - 1u)] + x[(i - 1u) & (RING - 1u)] - 2.0f * x[i]) + 0.0009f * (sine((float)i * (1.0f / (float)RING)) - x[i]) + (fm_fabsf(d) < 2.5f ? push * (2.5f - fm_fabsf(d)) : 0.0f) - push * 0.195f;
    }
    for (i = 0; i < RING; i++) {
        ring_[w].o[i] = ring_[w].x[i];
        ring_[w].v[i] = (ring_[w].v[i] + f[i]) * 0.992f;
        ring_[w].x[i] += ring_[w].v[i];
        ms += ring_[w].x[i] * ring_[w].x[i];
    }
    ring_[w].k_was = ring_[w].k, ring_[w].k = 0.70f / fm_sqrtf(ms * (1.0f / (float)RING) + 0.002f);
}
static void ring_new(uint32_t w)
{
    uint32_t i;
    for (i = 0; i < RING; i++)
        ring_[w].x[i] = ring_[w].o[i] = sine((float)i * (1.0f / (float)RING)), ring_[w].v[i] = 0.0f;
    ring_[w].at = 0.0f, ring_[w].k = ring_[w].k_was = 1.0f;
}
static float part_[AIR_KEYS];            /* a painted choir: which wave each of the chord's notes has for its own, 0 the first (the highest note) .. 1 the last (the lowest) */
static void parts_run(const air_ctl_t *c, float dt)
{
    uint32_t k, j;
    for (k = 0; k < AIR_KEYS; k++) {
        uint32_t n = 0, under = 0;
        if (!(c->held[k] & 0x300u))
            continue;                    /* (it fades with the one it had) */
        for (j = 0; j < AIR_KEYS; j++)
            if (c->held[j] & 0x300u)
                n++, under += (c->held[j] & 127u) < (c->held[k] & 127u) || ((c->held[j] & 127u) == (c->held[k] & 127u) && j < k);
        const float to = n > 1u && under == n - 1u ? 0.0f : 1.0f - (float)under * (1.0f / 3.0f);
        part_[k] = k_env[k] < 0.002f ? to : step(part_[k], to, 0.03f, dt);
    }
}
static void tone_set(tone_t *t, const air_ctl_t *c, float hz, uint32_t who, int32_t voice, float bright)
{
    float fc = hz * fm_exp2f(0.6f + 4.6f * bright), v = c->vowel + c->blend * OWN_V[who], fo[3], big;
    int32_t i, k;
    v = v > 1.0f ? 2.0f - v : v < 0.0f ? -v : v;     /* (past the last vowel: back again) */
    v *= 4.0f, i = (int32_t)v;
    if (i > 3)
        i = 3;
    v -= (float)i;
    big = fm_exp2f((0.5f - c->size) * 1.1f - c->blend * OWN_S[who]);     /* a longer throat, lower formants */
    t->hz = hz, t->a = fm_clampf(c->vowel, 0.0f, 1.0f), t->b = fm_clampf(c->size, 0.0f, 1.0f);
    t->breath = voice == V_SINGER ? fm_clampf(c->whisper, 0.0f, 1.0f) : 0.0f;
    if (voice == V_PAINTED)              /* (as drawn from the middle up; darker below) */
        fc *= fm_exp2f(1.4f + bright), mix_set(&t->mix, c->choir && who < AIR_KEYS ? fm_clampf(c->vowel, 0.0f, 1.0f) * (1.0f - c->blend) + part_[who] * c->blend : c->vowel + 0.5f * c->blend * OWN_V[who], fm_clampf(c->whisper, 0.0f, 1.0f), hz);
    if (voice == V_WAVES)
        fc *= fm_exp2f(1.4f + bright), waves_set(&t->mix, c->vowel + 0.4f * c->blend * OWN_V[who], c->size, hz);
    if (voice == V_SCAN || voice == V_ANALOG || voice == V_SWARM)
        fc *= fm_exp2f(voice == V_SCAN ? 1.0f + bright : 0.4f);
    fc = fm_clampf(fc, 60.0f, 15000.0f);
    t->voice = voice;
    t->bright = bright;
    if (voice == V_ORGAN)
        organ_set(t, hz);
    if (voice == V_BELLS)
        bells_set(t, c->vowel + c->blend * 0.5f * OWN_V[who], hz);
    t->damp = fm_clampf(c->vowel, 0.0f, 1.0f);
    t->g = fm_tanf(3.14159265f * fc / AIR_SR);
    t->k = voice == V_ANALOG ? 0.62f : 1.1f;
    t->src = fm_clampf(0.22f * fm_exp2f((bright - 0.6f) * 4.0f), 0.03f, 0.75f);   /* the singer's own brightness: a breathy hum to a bright call */
    t->a1 = 1.0f / (1.0f + t->g * (t->g + t->k));
    t->a2 = t->g * t->a1;
    t->a3 = t->g * t->a2;
    t->idx = bright * bright * 0.55f * fm_clampf(900.0f / hz, 0.15f, 1.0f);   /* (less FM up high: no aliasing) */
    if (voice == V_WIND) {               /* a gust is wide, a whistle narrow: its strength is worked out from its width */
        const float q = 0.55f * fm_exp2f(-4.8f * t->a);
        t->fg[0] = fm_tanf(3.14159265f * fm_minf(hz, 12000.0f) / AIR_SR), t->fk[0] = q;
        t->fl[0] = 0.60f * fm_sqrtf(AIR_SR / (hz * q)) * q;
        t->even = EVEN[voice];
        return;
    }
    for (k = 0; k < 3; k++) {
        float f = FORM[i][k] + (FORM[i + 1][k] - FORM[i][k]) * v, w;
        f *= big;
        f = f < hz ? hz : f;                         /* (a singer above the first formant opens to the note) */
        fo[k] = f;
        w = fm_tanf(3.14159265f * f / AIR_SR);
        t->fg[k] = w;
        t->fk[k] = (70.0f + 0.05f * f) / f;
        t->fl[k] = FLEV[i][k] + (FLEV[i + 1][k] - FLEV[i][k]) * v;
    }
    t->even = voice == V_SINGER ? singer_even(t, fo, hz) : EVEN[voice];
}
/* the struck ones, begun by x->hit. What rings on is only turned towards the new blow, within 3 ms, so a note struck again doesn't click */
#define PL 2048u
static AIR_POOL int16_t pl_[AIR_KEYS + 1 + AIR_ARP][PL];     /* PLUCK's strings. (The second sound along with the hand has the hand's own: they are never both PLUCK) */
static void struck_run(vox_t *x, const tone_t *t, float inc, float l, float to, float *out, uint32_t n)
{
    const float dn = 1.0f / (float)n, dl_ = (to - l) * dn, di = (inc - x->inc) * dn;
    float ic = x->inc;
    uint32_t i, k;
    if (x->kind != t->voice) {           /* it has just become one: nothing rings yet, and it is struck at once */
        x->kind = (uint8_t)t->voice, x->hit = 1, x->fill = 0, x->lp = x->dc = 0.0f, x->per = 0.0f;
        for (k = 0; k < MODES; k++)
            x->a[k] = 0.0f, x->q[k] = 0.0f, x->mw[k] = t->mw[k];
    }
    if (t->voice == V_BELLS) {
        float w[MODES], dw_[MODES];
        if (x->hit)
            x->soft = 132, x->hit = 0;
        for (k = 0; k < MODES; k++)
            w[k] = x->mw[k], dw_[k] = (t->mw[k] - w[k]) * dn, x->mw[k] = t->mw[k];
        for (i = 0; i < n; i++) {
            float s = 0.0f;
            ic += di, l += dl_;
            for (k = 0; k < MODES; k++) {
                x->q[k] = wrap(x->q[k] + fm_minf(ic * t->mr[k], 0.45f));
                x->a[k] = x->soft > 0 ? x->a[k] + (1.0f - x->a[k]) * 0.03f : x->a[k] * t->md[k];
                w[k] += dw_[k];
                s += x->a[k] * w[k] * sine(x->q[k]);
            }
            x->soft -= x->soft > 0;
            out[i] += s * l;
        }
        return;
    }
    {   /* PLUCK: a string is a line as long as a turn of the note, going round, a little softer each time (Karplus and Strong). Read between
         * its samples, so that the note can slide */
        int16_t *b = pl_[(uint32_t)(x - vox) % (AIR_KEYS + 1u + AIR_ARP)];
        const float s = 0.03f + 0.50f * (1.0f - t->bright) * (1.0f - t->bright), per = fm_clampf(1.0f / inc - s / (1.0f - s), 4.0f, (float)PL - 8.0f);
        const float ring = 4.5f * fm_exp2f(-5.5f * t->damp) * fm_sqrtf(fm_clampf(330.0f / t->hz, 0.12f, 2.0f)), g = fm_exp2f(-9.97f * per / (ring * AIR_SR));
        const float c = 0.10f + 0.70f * t->bright * t->bright, up = 0.75f * fm_sqrtf((2.0f - c) / c);
        float p = x->per > 0.0f ? x->per : per, dp = (per - p) * dn, ex = x->t;
        if (x->hit)
            x->soft = (int32_t)per, x->hit = 0, x->rnd = 0x5EED1234u, ex = 0.0f;       /* (the same pluck each time: as loud, as bright) */
        for (i = 0; i < n; i++) {
            float y = 0.0f, q;
            uint32_t j;
            l += dl_, p += dp;
            j = (uint32_t)p;
            if (x->fill > j + 3u) {
                const float f = p - (float)j, a = (float)b[(x->w - j + 1u) & (PL - 1u)], m = (float)b[(x->w - j) & (PL - 1u)], o = (float)b[(x->w - j - 1u) & (PL - 1u)], z = (float)b[(x->w - j - 2u) & (PL - 1u)];
                const float c1 = 0.5f * (o - a), c2 = a - 2.5f * m + 2.0f * o - 0.5f * z, c3 = 0.5f * (z - a) + 1.5f * (m - o);
                y = (((c3 * f + c2) * f + c1) * f + m) * (1.0f / 16000.0f);
            }
            x->lp += (1.0f - s) * (y - x->lp);
            q = x->lp * g;
            if (x->soft > 0) {           /* the pluck itself: a turn of noise, darker or brighter; what rang before is stopped by the finger */
                x->rnd = x->rnd * 1664525u + 1013904223u;
                ex += c * ((float)(int32_t)x->rnd * (1.0f / 2147483648.0f) - ex);
                q = q * 0.25f + ex * up + 1.05f * sine(fm_clampf(1.0f - (float)x->soft / per, 0.0f, 0.999f)), x->soft--;      /* (and one round turn, so that every note has its own weight) */
            }
            x->dc += 0.0015f * (q - x->dc);
            b[x->w & (PL - 1u)] = (int16_t)(int32_t)(fm_clampf(q, -2.0f, 2.0f) * 16000.0f);
            x->w++, x->fill += x->fill < PL;
            out[i] += (q - x->dc) * l;
        }
        x->per = per, x->t = ex;
    }
}
/* n samples of one voice added to out; its level and pitch slide to their new places over the block */
static void vox_run(vox_t *x, const tone_t *t, float inc, float lv, float *out, uint32_t n)
{
    float p = x->p, p2 = x->p2, p3 = x->p3, ic = x->inc, l = x->lv, z1 = x->lp1, z2 = x->lp2, tl = x->t;
    const float to = lv * t->even, dn = 1.0f / (float)n, di = (inc - ic) * dn, dl = (to - l) * dn;
    const float brk = 2.6f / t->even;    /* (breath is as loud on every note already) */
    static uint32_t nz = 1;
    const int paint = t->voice == V_PAINTED || t->voice == V_WAVES;
    const uint32_t me = (uint32_t)(x - vox);
    mix_t was;
    int same = 1;
    uint32_t i;
    int32_t k;
    if (l < 1e-5f && to < 1e-5f) {
        x->inc = inc;
        x->lv = 0.0f, x->was.n = 0, x->hit = x->kind = 0;
        return;
    }
    if (V_STRUCK(t->voice)) {
        struck_run(x, t, inc, l, to, out, n);
        x->inc = inc, x->lv = to, x->was.n = 0;
        return;
    }
    if (x->kind != t->voice) {           /* one voice becomes another: its own things begin afresh */
        x->kind = (uint8_t)t->voice;
        for (k = 0; k < (int32_t)BARS; k++)
            x->q[k] = wrap((float)k * 0.618f), x->mw[k] = t->mw[k];
        x->soft = 0, x->lp = x->dc = 0.0f;
        if (t->voice == V_SCAN)
            ring_new(me);
        if (t->voice == V_WIND)
            z1 = z2 = 0.0f, x->a[0] = t->fg[0], x->a[1] = t->fk[0], x->a[2] = t->fl[0];
    }
    if (paint) {                         /* from what it read to what it reads now, over the block: other tables, or the same in other shares */
        was = x->was.n ? x->was : t->mix;
        for (k = 0, same = was.n == t->mix.n; k < was.n && same; k++)
            same = was.t[k] == t->mix.t[k];
        x->was = t->mix;
    } else {
        x->was.n = 0;
    }
    if (t->voice == V_SWARM) {           /* six saws: four about the note, one an octave under, one over. (By far the most work: a loop of its own, nothing fetched twice) */
        const float w = 0.0008f + 0.022f * t->a * t->a, d0 = 1.0f + -1.0f * w, d1 = 1.0f + -0.37f * w, d2 = 1.0f + 0.45f * w, d3 = 1.0f + 0.93f * w;
        const float b = t->b, a1 = t->a1, a2 = t->a2, a3 = t->a3;
        float q0 = x->q[0], q1 = x->q[1], q2 = x->q[2], q3 = x->q[3], q4 = x->q[4], q5 = x->q[5];
        for (i = 0; i < n; i++) {
            float s, g, v1, v2, v3;
            ic += di;
            l += dl;
            p = wrap(p + ic);
            g = ic * d0, q0 = wrap(q0 + g), s = saw(q0, g);
            g = ic * d1, q1 = wrap(q1 + g), s += saw(q1, g);
            g = ic * d2, q2 = wrap(q2 + g), s += saw(q2, g);
            g = ic * d3, q3 = wrap(q3 + g), s += saw(q3, g);
            g = ic * 0.5f, q4 = wrap(q4 + g), v1 = 0.50f * saw(q4, g);
            g = ic * 2.004f, q5 = wrap(q5 + g), v1 += 0.26f * saw(q5, g);
            s = 0.34f * s + b * v1;
            v3 = s - z2, v1 = a1 * z1 + a2 * v3, v2 = z2 + a2 * z1 + a3 * v3;
            z1 = 2.0f * v1 - z1;
            z2 = 2.0f * v2 - z2;
            out[i] += v2 * l;
        }
        x->q[0] = q0, x->q[1] = q1, x->q[2] = q2, x->q[3] = q3, x->q[4] = q4, x->q[5] = q5;
        x->p = p, x->inc = inc, x->lv = to, x->lp1 = z1, x->lp2 = z2;
        return;
    }
    for (i = 0; i < n; i++) {
        float s;
        ic += di;
        l += dl;
        p = wrap(p + ic);
        switch (t->voice) {
        case V_SINE: s = sine(p); break;
        case V_VALVE: { float a = sine(p); s = soft(a * (1.0f + 2.5f * t->bright) + 0.35f) - 0.33f; break; }
        case V_STRINGS:
            p2 = wrap(p2 + ic * 1.0035f), p3 = wrap(p3 + ic * 0.9968f);
            s = 0.42f * (saw(p, ic) + saw(p2, ic * 1.0035f) + saw(p3, ic * 0.9968f));
            break;
        case V_SINGER:
            s = saw(p, ic); tl += t->src * (s - tl); s = tl;
            if (t->breath > 0.0f) {      /* air through the same mouth */
                nz = nz * 1664525u + 1013904223u;
                s = s * (1.0f - t->breath * t->breath) + (float)(int32_t)nz * (1.0f / 2147483648.0f) * t->breath * (2.0f - t->breath) * brk;
            }
            break;
        case V_ANALOG: {                 /* two saws a little apart, the first swept against itself (sync), and a square an octave under */
            const float r = 1.0f + 3.2f * t->a, q = p * r, u = q - (float)(int32_t)q, h = r - (float)(int32_t)r;
            float m = 2.0f * u - 1.0f;
            if (p < ic || p > 1.0f - ic)
                m -= blep(p, ic) * (t->a < 0.003f || h < 0.001f ? 1.0f : h);
            else
                m -= blep(u, ic * r);
            p2 = wrap(p2 + ic * 1.003f), p3 = wrap(p3 + ic * 0.5f);
            s = 0.55f * m + 0.40f * saw(p2, ic * 1.003f) + 0.55f * t->b * (saw(p3, ic * 0.5f) - saw(wrap(p3 + 0.5f), ic * 0.5f));
            break;
        }
        case V_WAVES: {
            const float q = p * 256.0f, u = (float)i * dn;
            const uint32_t j = (uint32_t)q & 255u;
            const float f = q - (float)(uint32_t)q;
            if (same) {
                for (s = 0.0f, k = 0; k < was.n; k++) {
                    const int8_t *b = (const int8_t *)(const void *)was.t[k];
                    const float a = (float)b[j];
                    s += (was.w[k] + (t->mix.w[k] - was.w[k]) * u) * (a + ((float)b[(j + 1u) & 255u] - a) * f);
                }
            } else {
                const float a = mix8(&was, j, f);
                s = a + (mix8(&t->mix, j, f) - a) * u;
            }
            break;
        }
        case V_FM: {                     /* one sine bends another. The ratios are halves of the note, two at a time, one fading into the next: no jump */
            static const float R[9] = {2, 3, 4, 5, 6, 7, 8, 10, 14};
            const float g = t->a * 8.0f;
            const int32_t a = g >= 8.0f ? 7 : (int32_t)g;
            const float f = g - (float)a, fb = 0.15f * t->b * x->lp, u = 0.5f * (R[a] + (R[a + 1] - R[a]) * f);
            float m;
            p2 = wrap(p2 + ic * 0.5f), p = wrap(p2 * 2.0f);
            m = sine(wrap(p2 * R[a] + 2.0f + fb)) * (1.0f - f) + sine(wrap(p2 * R[a + 1] + 2.0f + fb)) * f;
            x->lp = 0.5f * (x->lp + m);
            tl += 0.004f * (0.62f * t->bright * t->bright * fm_clampf(2400.0f / (t->hz * (u + 0.5f)), 0.05f, 1.0f) - tl);
            s = sine(wrap(p + 2.0f + tl * m));
            x->dc += 0.0015f * (s - x->dc), s -= x->dc;          /* (some ratios leave it off its middle) */
            break;
        }
        case V_ORGAN: {
            const float u = (float)i * dn;
            p2 = wrap(p2 + ic * 0.5f);
            for (s = 0.0f, k = 0; k < (int32_t)BARS; k++)
                s += (x->mw[k] + (t->mw[k] - x->mw[k]) * u) * sine(wrap(p2 * (float)BAR[k]));
            break;
        }
        case V_SCAN: {
            const float q = p * (float)RING, u = (float)x->soft * (1.0f / 128.0f);
            const uint32_t j = (uint32_t)q & (RING - 1u);
            const float f = q - (float)(uint32_t)q, *A = ring_[me].o, *B = ring_[me].x;
            float d[4], c1, c2, c3;
            for (k = 0; k < 4; k++) {
                const uint32_t w = (j + (uint32_t)k - 1u) & (RING - 1u);
                d[k] = A[w] + (B[w] - A[w]) * u;
            }
            c1 = 0.5f * (d[2] - d[0]), c2 = d[0] - 2.5f * d[1] + 2.0f * d[2] - 0.5f * d[3], c3 = 0.5f * (d[3] - d[0]) + 1.5f * (d[1] - d[2]);
            s = (((c3 * f + c2) * f + c1) * f + d[1]) * (ring_[me].k_was + (ring_[me].k - ring_[me].k_was) * u);
            x->dc += 0.002f * (s - x->dc), s -= x->dc;
            if (++x->soft >= 128)
                x->soft = 0, ring_step(me, t);
            break;
        }
        case V_WIND: {
            const float u = (float)i * dn, g = x->a[0] + (t->fg[0] - x->a[0]) * u, r = x->a[1] + (t->fk[0] - x->a[1]) * u, h = 1.0f / (1.0f + g * (g + r));
            float v3, v1, v2, w;
            nz = nz * 1664525u + 1013904223u;
            w = (float)(int32_t)nz * (1.0f / 2147483648.0f);
            v3 = w - z2, v1 = h * (z1 + g * v3), v2 = z2 + g * v1;
            z1 = 2.0f * v1 - z1, z2 = 2.0f * v2 - z2;
            s = v1 * (x->a[2] + (t->fl[0] - x->a[2]) * u) * (1.0f - 0.7f * t->b) + t->b * 0.85f * sine(p);
            s += (0.05f + 0.25f * t->bright * t->bright) * (w - x->lp) * (1.0f - t->a), x->lp += 0.3f * (w - x->lp);      /* (the hiss of it) */
            break;
        }
        case V_PAINTED: {
            const float q = p * (float)WL, u = (float)i * dn;
            const uint32_t j = (uint32_t)q & (WL - 1u);
            const float f = q - (float)(uint32_t)q;
            if (same) {
                for (s = 0.0f, k = 0; k < was.n; k++) {
                    const float a = (float)was.t[k][j];
                    s += (was.w[k] + (t->mix.w[k] - was.w[k]) * u) * (a + ((float)was.t[k][j + 1u] - a) * f);
                }
            } else {
                const float a = mix_at(&was, j, f);
                s = a + (mix_at(&t->mix, j, f) - a) * u;
            }
            break;
        }
        case V_GLASS: p2 = wrap(p2 + ic * 3.0f), s = sine(wrap(p + 4.0f + t->idx * sine(p2))); break;
        default: { float q = wrap(p + 0.5f); s = 0.5f * (saw(p, ic) - saw(q, ic)); break; }
        }
        if (t->voice == V_SINGER) {
            float y = 0.0f;
            for (k = 0; k < 3; k++) {
                const float g = t->fg[k], r = t->fk[k], h = 1.0f / (1.0f + g * (g + r));
                const float v3 = s - x->f2[k], v1 = h * (x->f1[k] + g * v3), v2 = x->f2[k] + g * v1;
                x->f1[k] = 2.0f * v1 - x->f1[k];
                x->f2[k] = 2.0f * v2 - x->f2[k];
                y += v1 * r * t->fl[k] * 3.2f;
            }
            s = y;
        } else if (t->voice == V_STRINGS || t->voice == V_REED || paint || t->voice == V_ANALOG || t->voice == V_SCAN) {
            const float v3 = s - z2, v1 = t->a1 * z1 + t->a2 * v3, v2 = z2 + t->a2 * z1 + t->a3 * v3;
            z1 = 2.0f * v1 - z1;
            z2 = 2.0f * v2 - z2;
            s = v2;
        }
        out[i] += s * l;
    }
    if (t->voice == V_WIND)
        x->a[0] = t->fg[0], x->a[1] = t->fk[0], x->a[2] = t->fl[0];
    if (t->voice == V_ORGAN)
        for (k = 0; k < (int32_t)BARS; k++)
            x->mw[k] = t->mw[k];
    x->p = p, x->p2 = p2, x->p3 = p3, x->inc = inc, x->lv = to, x->lp1 = z1, x->lp2 = z2, x->t = tl;
}

/* ----------------------------------------------------------------------------------------- the effects --- */
#define EN 32768u
static AIR_POOL int16_t ebuf[EN];
static uint32_t ew;
static float et = 15000.0f, elp, e_in;
#define DN 4096u
static AIR_POOL float dl[4][DN], ap[2][1024], sh[4096];
static uint32_t dw;
static float dlp[4], shp, r_mix, s_mix;
static float fz, fz_in;                  /* the freeze: how frozen, and what still flows in */
static float dk_;                        /* how far all dips under the kick now */
static uint32_t fz_t;                    /* frames since it began */
static const uint32_t DL[4] = {2129, 2647, 3203, 3881}, AP[2] = {347, 911};
LOOP int16_t s16(float x) { x = fm_clampf(x, -1.0f, 1.0f) * 32000.0f; return (int16_t)(int32_t)x; }

/* ----------------------------------------------------------------------------------------- the output --- */
/* The mix. Three sides: what you play, a track's or a genre's music, and the drums.
 *  - Balance (the evener is from Ohmblobs', same author, MPL-2.0). What you play is brought to one loudness, whichever sound it has, and the music
 *    to its own; HAND LEVEL is how loud you are beside it. Loudness as an ear has it, about: less of the lowest, more of the highs. It is measured
 *    against how far your hand lets it out: whatever moves your volume, a hand, a fade, the matrix, comes first and is never fought. The drums are
 *    as loud as they are set. None of the three turns another down.
 *  - Room. Only the kick makes it: the music, the echo and the space dip under it and swell back within the beat; what you play dips a little.
 *  - Glue (from Pleroma's), as much as PUNCH says: over THR all is turned down together, slowly enough to let a hit through first, and some is
 *    given back. With music on it listens to the music and the drums and not to you, so that you never push them down.
 * Then the limiter (Pleroma's too): each 32 frames wait 0.7 ms while the next are looked at, so its gain is down before the peak comes. Between
 * two marks it goes in a line, and each mark is low enough for the frames on both its sides: nothing passes CEIL. The sharpest peaks are rounded
 * before it, so that a drum doesn't pull all the rest down with it */
#define STEP 32u                         /* (a render's length is a multiple of it) */
#define THR (-2.8f)                      /* log2: -17 dB */
#define CEIL 0.89f
#define LD_N 256u
#ifndef HAND_MS
#define HAND_MS 0.12f                    /* how loud what you play is brought to, fully open (a mean square); beside music; and the music */
#define SOLO_MS 0.045f
#define BED_MS 0.048f
#define OUT_MS 0.075f                    /* what you play alone, with its echo and its space */
#endif
typedef struct { float lo, hi, ms, g; } ear_t;
static ear_t ea_hand = {.g = 1.0f}, ea_bed = {.g = 1.0f}, ea_out = {.g = 1.0f}, ea_all, ea_side, ea_wet;
static float fresh, side = -1.0f;        /* seconds left of learning a new sound; how loud the music and the drums are now, -1: there are none */
static float g_you = 1.0f, g_bed = 1.0f, g_set = 1.0f, dp[LD_N];     /* the gains of the sides now; HAND LEVEL, gliding; the dip under the kick, a sample each */
static float ld[LD_N], wl[STEP], wr[STEP], c_env, c_gain = 1.0f, lim = 1.0f, l_need = 1.0f, l_low = 1.0f;
float air_held_back(void) { const float x = l_low; l_low = 1.0f; return x; }
float air_hold_now(void) { return c_gain; }
#define EAR 4u                           /* one sample in four says how loud it is, as well as all of them would */
LOOP float ear(ear_t *e, float x)        /* a sample as an ear weighs it, squared */
{
    e->lo += 0.039f * (x - e->lo), x -= e->lo;
    e->hi += 0.575f * (x - e->hi), x += 0.58f * (x - e->hi);
    return x * x;
}
LOOP float rounded(float x)              /* as it is up to 0.7, then ever less */
{
    const float a = fm_fabsf(x) - 0.7f;
    return a <= 0.0f ? x : x > 0.0f ? 0.7f + a / (1.0f + 1.4f * a) : -0.7f - a / (1.0f + 1.4f * a);
}
float air_hold(float in, float punch)    /* what the hold adds to a sound this loud (log2). PUNCH half way: 1.7 to 1. All of it: 5 to 1 */
{
    float x = in - THR;
    x = x <= -0.5f ? 0.0f : x < 0.5f ? 0.5f * (x + 0.5f) * (x + 0.5f) : x;     /* (a soft corner, 3 dB each side) */
    return punch * (0.30f + 0.90f * punch - 0.8f * x);       /* (what it takes from the loudest, it gives to all) */
}
static void level(float *l, float *r, float punch)
{
    float ms = 0.0f, top = 0.0f, to, d, need, g;
    uint32_t i;
    if (side >= 0.0f) {
        ms = side;
    } else {
        for (i = 0; i < STEP; i += EAR)
            ms += ear(&ea_all, 0.5f * (l[i] + r[i]));
        ms *= (float)EAR / (float)STEP;
    }
    c_env += (ms > c_env ? (side >= 0.0f ? 0.03f : 0.12f) : 0.003f) * (ms - c_env);  /* 24 ms up beside drums, so that a hit gets through, else 6; a quarter of a second down */
    to = fm_exp2f(air_hold(0.5f * fm_log2f(c_env + 1e-9f), punch));
    d = (to - c_gain) * (1.0f / (float)STEP);
    for (g = c_gain, i = 0; i < STEP; i++) {
        const float x = l[i] * (g += d), y = r[i] * g;
        l[i] = x, r[i] = y;
        top = fm_maxf(top, fm_maxf(fm_fabsf(x), fm_fabsf(y)));
    }
    c_gain = to;
    if (top > 0.7f && punch > 0.0f) {    /* (seldom) */
        for (i = 0; i < STEP; i++)
            l[i] = rounded(l[i]), r[i] = rounded(r[i]);
        top = rounded(top);
    }
    need = top > CEIL ? CEIL / top : 1.0f;           /* what these frames need; l_need: what the waiting ones do */
    to = fm_minf(fm_minf(l_need, need), lim + (1.0f - lim) * 0.012f);
    d = (to - lim) * (1.0f / (float)STEP);
    for (g = lim, i = 0; i < STEP; i++) {
        const float x = l[i], y = r[i];
        g += d;
        l[i] = wl[i] * g, r[i] = wr[i] * g;
        wl[i] = x, wr[i] = y;
    }
    lim = to, l_need = need, l_low = fm_minf(l_low, lim);
}

/* ------------------------------------------------------------------------------------- the arpeggio --- */
static struct { float env, note, amp, by; int32_t left, str; } an[AIR_ARP];   /* by: how far above the root; left: samples till it lets go */
static struct { int32_t to, i, last, rep, rep_to, rep_every, rep_len; float rep_by, rep_amp; uint32_t rnd; uint32_t hit; uint8_t on, odd, lost; float now; } arp = {.rnd = 1};
float air_arp_now(void) { return arp.on ? arp.now : 0.0f; }
/* A clock from outside, as AE FM1's gen_clock follows one (same author, MPL-2.0). 24 ticks to a beat, and they come unevenly: a computer
 * sends them when it gets round to it, and they are read once a block. So nothing is stepped by them. The arpeggio goes at the tempo they
 * average to over a beat, and each tick only pulls its place an eighth of the way to where it should be. Places: 2^20ths of a beat */
#define BEAT20 (1u << 20)
#define T24 24000000.0f
static struct { uint32_t t[25], nt, ticks, pos, next; int32_t idle; float beat, mine; uint8_t ext, own, fresh; } ck;   /* own: the drums run it, with no clock from outside; mine: frames to its beat */
static struct { uint8_t st[AIR_TICKS], last, going, ran, on; uint16_t at[AIR_TICKS]; uint32_t n; } co;      /* CLOCK OUT: this block's; the last tick's place in its beat; Start has gone out */
float air_beat(void) { return ck.ext || ck.own ? (float)(ck.pos >> 20) + (float)(ck.pos & (BEAT20 - 1u)) * (1.0f / (float)BEAT20) : -1.0f; }
LOOP float beat_now(void) { return ck.ext ? ck.beat : ck.mine; }
static void co_put(uint32_t st, uint32_t at)
{
    if (co.n < AIR_TICKS)
        co.st[co.n] = (uint8_t)st, co.at[co.n++] = (uint16_t)at;
}
/* the ticks in a block that goes on by `by`: 24 to a beat, none twice and none left out when an outside clock pulls our place about. Start goes
 * with the first tick of a beat, which is the first of all when the music begins by our own clock */
static void ticks(uint32_t by, uint32_t n, int run)
{
    const uint32_t from = ck.pos & (BEAT20 - 1u), i = ((ck.pos + by - 1u) & (BEAT20 - 1u)) * 24u >> 20;
    uint32_t d = (i + 24u - co.last) % 24u;
    if (d > 6u) {                        /* pulled back a little: they wait. Or a jump: on from there */
        if (d < 19u)
            co.last = (uint8_t)i;
        return;
    }
    for (; d; d--) {
        const uint32_t k = (co.last + 1u) % 24u, to = ((k * BEAT20 + 23u) / 24u - from) & (BEAT20 - 1u);
        const uint32_t at = to < by ? (uint32_t)((float)to * (float)n / (float)by) : 0u;
        if (!k && run && !co.going)
            co.going = 1, co_put(0xFAu, at);
        co_put(0xF8u, at);
        co.last = (uint8_t)k;
    }
}
uint32_t air_clock_out(uint8_t st[AIR_TICKS], uint16_t at[AIR_TICKS])
{
    uint32_t i;
    for (i = 0; i < co.n; i++)
        st[i] = co.st[i], at[i] = co.at[i];
    return co.n;
}
static air_ev_t ev[64];
static uint32_t ev_w, ev_r;
static void ev_put(uint32_t kind, uint32_t lane, float note, float vel)
{
    const float v = fm_clampf(vel, 0.0f, 1.0f) * 126.0f + 1.0f;
    if (ev_w - ev_r < 64u)
        ev[ev_w++ & 63u] = (air_ev_t){(uint8_t)kind, (uint8_t)lane, (uint8_t)(fm_clampf(note, 0.0f, 127.0f) + 0.5f), (uint8_t)v};
}
int air_event(air_ev_t *e)
{
    if (ev_r == ev_w)
        return 0;
    *e = ev[ev_r++ & 63u];
    return 1;
}
static uint32_t reg = 0xB2D5u;           /* TURING's loop */
uint32_t air_turing(void) { return reg; }
float air_clock_bpm(void) { return ck.ext && ck.beat > 0.0f ? 60.0f * AIR_SR / ck.beat : 0.0f; }
void air_clock(uint32_t st, uint32_t t24)
{
    uint32_t at, k;
    int32_t off;
    if (st == 0xFAu)
        ck.fresh = 1;                    /* the next tick is a downbeat */
    if (st != 0xF8u)
        return;
    if (ck.nt && t24 - ck.t[(ck.nt - 1u) % 25u] > (uint32_t)(T24 * 0.25f))
        ck.nt = 0;                       /* (it had stopped: a new count) */
    ck.t[ck.nt % 25u] = t24;
    k = ck.nt < 24u ? ck.nt : 24u;
    if (k >= 6u) {
        const float beat = (float)(t24 - ck.t[(ck.nt - k) % 25u]) * (24.0f / T24) / (float)k * AIR_SR;
        if (beat > AIR_SR * 0.18f && beat < AIR_SR * 3.1f)   /* 20 to 330 BPM */
            ck.beat = beat;
    }
    ck.nt++;
    if (ck.nt >= 250u)
        ck.nt -= 200u;                   /* (25 goes into 200: the ring stays as it is) */
    ck.idle = 0;
    if (ck.fresh) {
        ck.fresh = 0, ck.ticks = 0, ck.pos = ck.next = 0, arp.i = 0, arp.hit = 0, arp.odd = 0;
        co.last = 23, co.going = 0;      /* (theirs began again: so does ours) */
        ck.ext = ck.beat > 0.0f;
        return;
    }
    ck.ticks++;
    at = ck.ticks / 24u * BEAT20 + ck.ticks % 24u * BEAT20 / 24u;
    off = (int32_t)(at - ck.pos);
    if (ck.own && !ck.ext && ck.beat <= 0.0f)
        return;                          /* (ours goes on until theirs is known) */
    if (!ck.ext || off > (int32_t)(BEAT20 / 4u) || off < -(int32_t)(BEAT20 / 4u))
        ck.pos = at, arp.lost = 1;       /* (the next step is found again) */
    else
        ck.pos += (uint32_t)(off / 8);
    ck.ext = ck.beat > 0.0f;
}
int air_euclid(uint32_t i, uint32_t steps, uint32_t hits) { return !steps || i % steps * hits % steps < hits; }
LOOP float hash01(uint32_t seed, uint32_t a, uint32_t b)
{
    uint32_t x = seed * 0x9E3779B1u ^ (a + 1u) * 0x85EBCA77u ^ (b + 1u) * 0xC2B2AE3Du;
    x ^= x >> 15, x *= 0x2C1B3C6Du, x ^= x >> 12, x *= 0x297A2D39u, x ^= x >> 15;
    return (float)(x >> 8) * (1.0f / 16777216.0f);
}
/* each step changes over at a place of its own as the wildness rises, so the pattern goes from plain to loose to rolling to wild with no jump */
uint32_t air_keep(const air_ctl_t *c, uint32_t i)
{
    const float w = c->shake.wild;
    if (w > 0.005f && hash01(c->shake.seed, i, 99u) < w * 1.25f)
        return (c->shake.seed & 0xFFFFu) | (uint32_t)(fm_clampf(w, 0.0f, 1.0f) * 255.0f) << 16;
    return c->shake.kept[i & 15u];
}
air_dice_t air_dice(const air_ctl_t *c, uint32_t i, uint32_t lane)
{
    air_dice_t d = {1.0f, 1.0f, 0, 1, 0, 0};
    uint32_t k, s;
    float w, r;
    i &= 15u;
    if (c->shake.what == (lane ? 1 : 2))
        return d;
    k = air_keep(c, i), s = k & 0xFFFFu, w = (float)(k >> 16) * (1.0f / 255.0f);
    if (w <= 0.0f)
        return d;
    lane *= 8u;
#define DICE(n) hash01(s, i, lane + (n))
    d.amp = 1.0f - 0.65f * w * DICE(0u);
    d.len = fm_exp2f((2.0f * DICE(1u) - 1.0f) * 1.4f * w);
    r = DICE(2u);
    if (r < (w - 0.15f) * 0.55f)         /* rolls: this step twice, three or four times over */
        d.reps = (int8_t)(r < (w - 0.55f) * 0.25f ? 4 : r < (w - 0.35f) * 0.35f ? 3 : 2);
    r = DICE(3u);
    if (r < (w - 0.30f) * 0.50f)
        d.oct = DICE(4u) < 0.7f ? 1 : -1;
    d.rest = i && DICE(5u) < (w - 0.35f) * 0.45f;    /* (the first step always plays: the beat isn't lost) */
    d.ghost = DICE(6u) < (w - 0.10f) * 0.45f;        /* a drum's soft extra hit */
    return d;
}
static const int8_t CHORD[CH_N][5] = {{0, 2, 4, -1}, {0, 2, 4, 6, -1}, {0, 2, 4, 8, -1}, {0, 3, 4, -1}, {0, 4, 7, -1}, {0, 7, -1}, {0, 1, 2, 3, 4}};
/* the i-th note up: a chord counted in steps of the scale, then the same an octave higher. As semitones above the root */
static float arp_by(const air_ctl_t *c, int32_t i, int32_t cn)
{
    static const int8_t MAJ[9] = {0, 2, 4, 5, 7, 9, 11, 12, 14};
    const int32_t d = CHORD[c->arp.chord][c->arp.n ? 0 : i % cn], r = (int32_t)(c->arp.root + 0.5f);
    const uint32_t s = c->arp.scale & 0xFFFu;
    int32_t n = r, k = d, size = 0, j;
    if (c->arp.n)
        return c->arp.tone[i % cn] + 12.0f * (float)(i / cn);
    for (j = 0; j < 12; j++)
        size += (int32_t)(s >> j & 1u);
    if (!s || s == 0xFFFu)
        n += MAJ[d];
    else if (c->arp.chord == CH_OCTAVES || (c->arp.chord == CH_FIFTHS && size < 7))
        n += d == 4 ? 7 : d == 7 ? 12 : 0;           /* (in a small scale seven steps are no octave) */
    else
        while (k > 0)
            if (in_scale(s, ++n, c->arp.key))
                k--;
    return (float)(n - r + 12 * (i / cn));
}
int air_chord(uint32_t scale, int32_t key, float root, int32_t chord, float *by)
{
    air_ctl_t t;
    int32_t i, n;
    t.arp.n = 0, t.arp.chord = chord, t.arp.scale = scale, t.arp.key = key, t.arp.root = root;
    for (n = 0; n < 5 && CHORD[chord][n] >= 0; n++)
        ;
    for (i = 0; i < n; i++)
        by[i] = arp_by(&t, i, n);
    return n;
}
LOOP int32_t arp_all(const air_ctl_t *c, int32_t *cn)
{
    const int8_t *h = CHORD[c->arp.chord];
    *cn = c->arp.n ? c->arp.n : h[2] < 0 ? 2 : h[3] < 0 ? 3 : h[4] < 0 ? 4 : 5;
    return *cn * c->arp.octs;
}
LOOP int32_t arp_round(int32_t pat, int32_t all) { return pat == ARP_UPDOWN && all > 1 ? 2 * all - 2 : pat == ARP_PICK ? 2 * all : all; }
LOOP int32_t arp_at(int32_t pat, int32_t at, int32_t all, int32_t round)   /* the at-th step of a round: which note, counted upwards */
{
    return pat == ARP_DOWN ? all - 1 - at : pat == ARP_UPDOWN ? (at < all ? at : round - at)
         : pat == ARP_PICK ? (at & 1 ? all - 1 - (at >> 1) % (all > 2 ? 2 : 1) : (at >> 1) % (all > 1 ? all - 1 : 1)) : at;
}
int air_arp_view(const air_ctl_t *c, float *by, int max)
{
    int32_t cn, i, all = arp_all(c, &cn), round = arp_round(c->arp.pat, all);
    for (i = 0; i < round && i < max; i++)
        by[i] = arp_by(c, arp_at(c->arp.pat, i, all, round), cn);
    return i;
}
int air_arp_place(void) { return arp.on ? arp.last : -1; }
uint32_t air_arp_hits(void) { return arp.hit; }
static void arp_note(const air_ctl_t *c, float by, float amp, int32_t left, uint32_t *used)
{
    int32_t v, k;
    for (v = -1, k = 0; k < ARP_V; k++)              /* the quietest voice this step hasn't taken */
        if (!(*used >> k & 1u) && (v < 0 || an[k].env < an[v].env))
            v = k;
    *used |= 1u << v;
    an[v].by = by;
    an[v].note = c->arp.root + by;
    while (an[v].note > 108.0f)
        an[v].note -= 12.0f, an[v].by -= 12.0f;
    while (an[v].note < 24.0f)
        an[v].note += 12.0f, an[v].by += 12.0f;
    an[v].amp = amp, an[v].left = left, an[v].str = 0;
    ev_put(AIR_EV_ON, (uint32_t)v, an[v].note, 0.25f + 0.75f * amp);
    av[v].hit = 1;
    if (an[v].env < 0.05f)
        av[v].inc = 440.0f * fm_exp2f((an[v].note - 69.0f) / 12.0f) / AIR_SR;
    if (!(*used & (*used - 1u)))
        arp.now = an[v].note;
}
static void arp_step(const air_ctl_t *c)
{
    const air_dice_t dice = air_dice(c, arp.hit, 0u);
    const int sync = (ck.ext || ck.own) && c->arp.grid;
    int32_t cn;
    const int32_t all = arp_all(c, &cn), i = arp.i, round = arp_round(c->arp.pat, all);
    const float half = sync ? beat_now() / (float)c->arp.grid : c->arp.step_s * AIR_SR, st = half * (arp.odd ? 1.0f - c->arp.swing : 1.0f + c->arp.swing);
    uint32_t used = 0;
    const int hit = air_euclid(arp.hit, (uint32_t)c->arp.steps, (uint32_t)c->arp.hits);   /* (a rest takes no note of the pattern) */
    int32_t j, k, at = i % round, first = at == 0, many = c->arp.pat == ARP_ALL ? (cn > ARP_V ? ARP_V : cn) : 1;
    arp.hit++;
    arp.rep = 0;
    if (!hit || dice.rest)               /* (a rest the dice made: the pattern goes on underneath) */
        many = 0;
    switch (c->arp.pat) {
    case ARP_RANDOM:
        arp.rnd = arp.rnd * 1664525u + 1013904223u;
        k = (int32_t)((arp.rnd >> 16) % (uint32_t)all);
        at = all > 1 && k == arp.i ? (k + 1) % all : k;   /* (never the same twice) */
        first = 1;
        break;
    case ARP_TURING: {                   /* a loop of bits; as each comes round it may turn over. Eight of them choose the note */
        const uint32_t len = (uint32_t)(c->arp.loop < 2 ? 2 : c->arp.loop > 16 ? 16 : c->arp.loop);
        uint32_t bit = reg >> (len - 1u) & 1u, b, q = 0;
        arp.rnd = arp.rnd * 1664525u + 1013904223u;
        if ((float)(arp.rnd >> 16) < c->arp.change * c->arp.change * 32768.0f)
            bit ^= 1u;                   /* (all the way up: half the time, so nothing is left of what it was) */
        reg = (reg << 1 | bit) & 0xFFFFu;
        for (b = 0; b < 8u; b++)
            q |= (reg >> (b % len) & 1u) << b;
        at = (int32_t)(q * (uint32_t)all >> 8);
        first = arp.hit % len == 1u;
        break;
    }
    case ARP_ALL: at = cn * (i % c->arp.octs); break;
    default: arp.last = at, at = arp_at(c->arp.pat, at, all, round); break;
    }
    if (c->arp.pat >= ARP_RANDOM)
        arp.last = at;
    for (j = 0; j < many; j++) {
        const float amp = (first ? 1.0f : 1.0f - 0.75f * c->arp.accent) * (many > 1 ? 0.6f : 1.0f) * dice.amp, by = arp_by(c, at + j, cn) + 12.0f * (float)dice.oct;
        const int32_t reps = many > 1 || st < 2600.0f ? 1 : st < 5200.0f && dice.reps > 2 ? 2 : dice.reps;     /* (none so quick that it's a buzz) */
        const float one = st / (float)reps;
        arp_note(c, by, amp, (int32_t)(one * fm_minf(c->arp.len * dice.len, reps > 1 ? 0.8f : 4.0f)) + 1, &used);
        if (reps > 1)
            arp.rep = reps - 1, arp.rep_every = arp.rep_to = (int32_t)one, arp.rep_len = (int32_t)(one * fm_minf(c->arp.len, 0.8f)) + 1, arp.rep_by = by, arp.rep_amp = amp * 0.85f;
    }
    if (hit)
        arp.i = c->arp.pat == ARP_RANDOM ? at : i + 1 >= round * 64 ? 0 : i + 1;
    if (sync)                            /* (arp_run turns the place into samples, each block) */
        ck.next += (uint32_t)(st / beat_now() * (float)BEAT20 + 0.5f), arp.to = 1 + (int32_t)st;
    else
        arp.to += (int32_t)st < 200 ? 200 : (int32_t)st;
    arp.odd ^= 1u;
}
static struct { float note, amp; int32_t who; } pk[3];
static uint32_t pk_n;
void air_pluck(float note, float amp, int tune) { if (pk_n < 3u) pk[pk_n].note = note, pk[pk_n].amp = amp, pk[pk_n].who = tune ? 2 : 1, pk_n++; }
static void plucks(const air_ctl_t *c)   /* STRUM's strings: one that rings already is struck again; else the quietest voice */
{
    uint32_t i;
    int32_t v, k;
    for (i = 0; i < pk_n; i++) {
        for (v = -1, k = 0; k < AIR_ARP; k++)
            if (an[k].str == pk[i].who && an[k].env > 0.0f && an[k].note == pk[i].note)
                v = k;
        for (k = 0; k < AIR_ARP && (v < 0 || !(an[v].note == pk[i].note && an[v].str)); k++)
            if (v < 0 || an[k].env * an[k].amp < an[v].env * an[v].amp)
                v = k;
        if (an[v].left > 0)
            ev_put(AIR_EV_OFF, (uint32_t)v, 0.0f, 0.0f);
        an[v].note = pk[i].note, an[v].by = 0.0f, an[v].amp = pk[i].amp, an[v].str = pk[i].who;
        an[v].left = 1 + (int32_t)(fm_clampf(c->arp.ring * 0.3f, 0.05f, 1.0f) * AIR_SR);
        av[v].hit = 1;
        if (an[v].env < 0.05f)
            av[v].inc = 440.0f * fm_exp2f((an[v].note - 69.0f) / 12.0f) / AIR_SR;
        ev_put(AIR_EV_ON, (uint32_t)v, an[v].note, pk[i].amp);
    }
    pk_n = 0;
}
static void arp_run(float *l, uint32_t n, const air_ctl_t *c, float v, float lev)
{
    const int32_t free_ = !(c->arp.scale & 0xFFFu), two = c->two.voice && c->two.to == TWO_ARP;
    uint32_t at = 0, k;
    int32_t seg;
    tone_t t;
    plucks(c);
    if (c->arp.pat == ARP_OFF || lev < 0.004f)
        arp.on = 0;
    else if (!arp.on)
        arp.on = 1, arp.to = 0, arp.i = 0, arp.odd = 0, arp.hit = 0, arp.lost = 1;   /* a hand comes in: the first note at once */
    if (ck.ext && (ck.idle += (int32_t)n) > (int32_t)(AIR_SR * 0.5f))
        ck.ext = 0, ck.nt = 0, ck.beat = 0.0f;       /* the clock is gone: on by itself, from here */
    if ((ck.ext || ck.own) && c->arp.grid && arp.on) {           /* with a clock: on its grid. This step if it has only just gone, else the next */
        const uint32_t g = BEAT20 / (uint32_t)c->arp.grid;
        if (arp.lost) {
            ck.next = ck.pos / g * g;
            if (ck.pos - ck.next > g / 5u)
                ck.next += g;
            arp.odd = (uint8_t)(ck.next / g & 1u), arp.lost = 0;
            arp.hit = ck.next / g;       /* (the rhythm stands on the clock's own bars) */
        }
        arp.to = (int32_t)((float)(int32_t)(ck.next - ck.pos) * beat_now() * (1.0f / (float)BEAT20));
        if (arp.to < 0)
            arp.to = 0;
    }
    while (at < n) {
        seg = (int32_t)(n - at);
        if (arp.on) {
            if (arp.to <= 0)
                arp_step(c);
            if (arp.rep > 0 && arp.rep_to <= 0) {    /* a roll: the same note again */
                uint32_t used = 0;
                arp_note(c, arp.rep_by, arp.rep_amp, arp.rep_len, &used);
                arp.rep--, arp.rep_to += arp.rep_every, arp.rep_amp *= 0.85f;
            }
            seg = arp.to < seg ? arp.to : seg;
            if (arp.rep > 0 && arp.rep_to < seg)
                seg = arp.rep_to;
        } else {
            arp.rep = 0;
        }
        for (k = 0; k < AIR_ARP; k++)
            if (an[k].left > 0 && an[k].left < seg)
                seg = an[k].left;
        for (k = 0; k < AIR_ARP; k++) {
            const float dt = (float)seg / AIR_SR;
            float hz;
            const int32_t kind = an[k].str == 2 ? c->bed.tune : !an[k].str && c->bed.on ? c->bed.arpv : 0, alive = an[k].str == 2 ? c->bed.on : an[k].str ? c->strum : arp.on, on = an[k].left > 0 && alive;
            if (an[k].left > 0 && (an[k].left <= seg || !alive))
                ev_put(AIR_EV_OFF, k, 0.0f, 0.0f);
            an[k].left -= an[k].left > 0 ? seg : 0;
            if (!alive)
                an[k].left = 0;
            an[k].env = on ? step(an[k].env, 1.0f, 0.003f, dt) : step(an[k].env, 0.0f, c->arp.ring * 0.33f, dt);
            if (!on && an[k].env < 0.0005f) {
                an[k].env = 0.0f;
                if (av[k].lv <= 0.0f)
                    continue;
            }
            if (free_ && on && !an[k].str && !c->arp.n)                         /* no scale: the chord slides with the hand */
                an[k].note = c->arp.root + an[k].by;
            hz = fm_clampf(440.0f * fm_exp2f((an[k].note + (c->bed.on && an[k].str != 1 ? 0.0f : v) - 69.0f) / 12.0f), 16.0f, 9000.0f);
            tone_set(&t, c, hz, 4u, kind ? kind - 1 : two ? c->two.voice - 1 : c->voice, two && !kind ? c->two.bright : c->bright);
            vox_run(&av[k], &t, hz / AIR_SR, an[k].env * an[k].amp * (an[k].str ? c->pluck : lev) * c->arp.level * (two && !kind ? c->two.level : 1.0f) * 0.5f, l + at, (uint32_t)seg);
        }
        arp.to -= seg, arp.rep_to -= seg;
        at += (uint32_t)seg;
    }
}

#include "drums.h"
void air_init(void) { a_note = 57.0f; }
void air_hush(void)
{
    uint32_t i, k;
    for (i = 0; i < sizeof vox / sizeof vox[0]; i++)
        vox[i].lv = 0.0f, vox[i].kind = vox[i].hit = 0;
    for (i = 0; i < AIR_KEYS; i++)
        k_env[i] = 0.0f;
    for (i = 0; i < AIR_ARP; i++)
        an[i].env = av[i].lv = 0.0f, an[i].left = an[i].str = 0;
    arp.on = 0;
    for (i = 0; i < 4u; i++)
        dv[i].a = dv[i].n = 0.0f;
    dr.on = 0, dr.duck = dk_ = 0.0f;
    for (i = 0; i < EN; i++)
        ebuf[i] = 0;
    for (k = 0; k < 4u; k++)
        for (i = 0; i < DN; i++)
            dl[k][i] = 0.0f;
    for (i = 0; i < 4096u; i++)
        sh[i] = 0.0f;
    for (i = 0; i < STEP; i++)
        wl[i] = wr[i] = 0.0f;
    fz = fz_in = 0.0f, fz_t = 0;
    c_env = 0.0f, c_gain = lim = l_need = 1.0f;
    ea_hand = ea_bed = ea_out = ea_all = ea_side = ea_wet = (ear_t){.g = 1.0f}, side = -1.0f, g_you = g_bed = g_set = 1.0f;
}

/* ms: how loud it is now, for a hand fully open; e->ms follows it, quickly up and slowly down, so a string that rings away isn't chased */
static float even_to(ear_t *e, float ms, float want, float by, float lo, float hi, float up_s, float down_s, float dt)
{
    e->ms += (ms - e->ms) * (dt / ((ms > e->ms ? up_s : down_s) + dt));
    return fm_exp2f(by * fm_clampf(0.5f * fm_log2f(want / (e->ms + 1e-7f)), lo, hi));
}
/* split: what you play is in ld, and l has the rest: a track's music (bed), or your own keys and arpeggio */
static void even(float *l, uint32_t n, const air_ctl_t *c, float open, int split, int bed, float dt)
{
    static uint8_t voice = 255;
    const int struck = V_STRUCK(c->voice) || c->strum;       /* (a string: known by its blow, not by how it rings away) */
    const float under = c->drum.on && c->drum.duck > 0.0f ? 0.95f * fm_exp2f(0.7f * fm_log2f(c->drum.duck)) : 0.0f, mine = c->choir ? 0.6f : 0.3f;
    float a = 0.0f, b = 0.0f, to, d, e, q;
    uint32_t i;
    if (voice != c->voice)
        voice = (uint8_t)c->voice, fresh = 0.5f;    /* another sound: it is learnt anew, and quickly */
    if (bed) {
        for (i = 0; i < n; i += EAR)
            a += ear(&ea_hand, ld[i]), b += ear(&ea_bed, l[i]);
    } else {
        for (i = 0; i < n; i += EAR)
            a += ear(&ea_hand, split ? l[i] + ld[i] : l[i]);
    }
    a *= (float)EAR / (float)n, b *= (float)EAR / (float)n;
    to = ea_hand.g;
    if (c->raw)
        to = 1.0f;
    else if (open > 0.12f && a > 1e-7f)
        to = even_to(&ea_hand, a / (open * open), bed ? SOLO_MS : HAND_MS, 1.0f, -2.2f, struck ? 1.0f : 2.0f, struck ? 0.01f : fresh > 0.0f ? 0.03f : 0.2f, struck ? 4.0f : fresh > 0.0f ? 0.06f : 0.7f, dt), fresh -= dt;
    ea_hand.g = step(ea_hand.g, to, to < ea_hand.g ? 0.015f : fresh > 0.0f ? 0.04f : 0.2f, dt);      /* (down at once, up in its own time) */
    if (bed)
        ea_bed.g = step(ea_bed.g, c->raw ? 1.0f : b > 1e-7f && c->pluck > 0.12f ? even_to(&ea_bed, b / (c->pluck * c->pluck), BED_MS, 1.0f, -1.8f, 2.0f, 0.3f, 3.0f, dt) : ea_bed.g, 0.4f, dt);
    g_set = step(g_set, c->hand, 0.02f, dt);
    a = ea_hand.g * g_set, d = (a - g_you) / (float)n;
    e = (step(g_bed, bed ? ea_bed.g : a, 0.01f, dt) - g_bed) / (float)n;
    q = dr.duck * under, b = 0.0f, a = g_bed;
    if (split) {
        for (i = 0; i < n; i++) {
            const float k = dk_ += (q - dk_) * 0.012f;       /* (without a click) */
            g_you += d, a += e, dp[i] = 1.0f - k;
            l[i] *= a * (1.0f - k);
            if (!(i & (EAR - 1u)))
                b += ear(&ea_side, 0.82f * l[i] + dbuf[i]);
            l[i] += ld[i] * g_you * (1.0f - mine * k);
        }
    } else {
        for (i = 0; i < n; i++) {
            const float k = dk_ += (q - dk_) * 0.012f;
            g_you += d, dp[i] = 1.0f - k;
            l[i] *= g_you * (1.0f - mine * k);
            if (!(i & (EAR - 1u)) && c->drum.on)
                b += ear(&ea_side, dbuf[i]);
        }
        a = g_you;
    }
    g_bed = a;
    side = bed || c->drum.on ? b * (float)EAR / (float)n : -1.0f;
}

void air_render(float *l, float *r, uint32_t n, const air_ctl_t *c)
{
    const float dt = (float)n / AIR_SR;
    static float lev, blow = -1.0f, blow_on = -1.0f, lev2;       /* blow: the note struck last, -1 none; lev2: lev, up at once, for what is struck */
    static float wet, t_out = 1.0f;                              /* how loud all but the drums was in the last block; its trim now */
    float t_by;
    static uint8_t was[AIR_KEYS], last2;                         /* last2: the second sound along with the hand, while it fades */
    const int32_t with = c->two.voice && c->two.to == TWO_HAND && c->two.voice - 1 != c->voice, own = c->two.voice && c->two.to == TWO_KEYS && !c->choir;
    const int32_t kv = own ? c->two.voice - 1 : c->voice;
    float hz, v, h1, h2;
    const int bed_ = c->bed.on && !c->choir;
    int struck = 0, split;
    tone_t t;
    uint32_t i, k;
    for (i = 0; i < n; i++)
        l[i] = 0.0f;
    waves_run(dt);
    ck.mine = fm_clampf(c->drum.step_s, 0.02f, 1.0f) * 4.0f * AIR_SR;
    if (c->clock && !co.on)
        co.last = (uint8_t)(((ck.pos - 1u) & (BEAT20 - 1u)) * 24u >> 20);      /* (it begins to go out: from where we are) */
    co.on = c->clock;
    if (!ck.ext && (c->clock ? c->run && !co.ran : c->drum.on && !ck.own))
        ck.pos = 0, arp.lost = 1, co.last = 23;      /* the drums begin (with CLOCK OUT, the music): on the one */
    co.ran = c->run;
    if (!c->drum.on && !c->clock && ck.own && !ck.ext && arp.on)
        arp.to = arp.to < 1 ? 1 : arp.to;
    if (c->clock && !ck.own)
        arp.lost = 1;                    /* (onto the grid that goes out) */
    ck.own = c->drum.on || c->clock;
    /* the air voice. A silent one starts at its note: it doesn't slide in from the last */
    if (lev < 0.003f && c->level > 0.0f)
        a_note = c->note;
    a_note = step(a_note, c->note, (c->note > a_note ? c->up_s : c->down_s) * 0.33f, dt);
    lev = step(lev, c->level, (c->level > lev ? c->rise_s : c->fall_s) * 0.33f, dt);
    lev2 = step(lev2, c->level, (c->level > lev2 ? 0.004f : c->fall_s) * 0.33f, dt);
    /* when the hand strikes: as it comes in, and at each new note of the scale it reaches, or with no scale every two semitones: a harp in the air */
    if (c->level < 0.01f) {
        blow = -1.0f;
    } else {
        const float at = c->arp.scale & 0xFFFu ? air_pull(c->note, c->arp.scale, c->arp.key, 1.0f, &blow_on) : c->note;
        if (blow < 0.0f || fm_fabsf(at - blow) > (c->arp.scale & 0xFFFu ? 0.5f : 2.0f))
            blow = at, struck = 1;
    }
    if (struck)
        vx[0].hit = lx[0].hit = 1;
    vib_ph = wrap(vib_ph + c->vib_hz * dt);
    rot_hz = step(rot_hz, c->size < 0.05f ? 0.0f : c->size < 0.55f ? 0.8f : 6.6f, 0.5f, dt), rot_ph = wrap(rot_ph + rot_hz * dt);     /* (it takes a second to change speed, as they do) */
    wave_now = c->vib_st * sine(vib_ph);
    v = c->bend + wave_now;
    hz = fm_clampf(440.0f * fm_exp2f((a_note + v - 69.0f) / 12.0f), 16.0f, 9000.0f);
    h1 = 0.5f * (c->choir ? 0.0f : c->arp.pat || c->strum ? c->arp.lead : 1.0f), h2 = h1 * c->two.level * (V_STRUCK(c->two.voice - 1) ? lev2 : lev);
    tone_set(&t, c, hz, 4u, c->voice, c->bright);
    vox_run(&vx[0], &t, hz / AIR_SR, (V_STRUCK(c->voice) ? lev2 : lev) * h1, l, n);
    if (with)
        last2 = (uint8_t)(c->two.voice - 1);
    if (with || lx[0].lv > 0.0f) {
        tone_set(&t, c, hz, 4u, last2, c->two.bright);
        vox_run(&lx[0], &t, hz / AIR_SR, with ? h2 : 0.0f, l, n);
    }
    split = (c->bed.on || c->drum.on || dk_ > 0.001f) && !c->choir;
    if (split && !c->strum) {
        for (i = 0; i < n; i++)
            ld[i] = l[i], l[i] = 0.0f;
    }
    arp_run(l, n, c, v, c->bed.on ? c->bed.arp : lev);
    if (split && c->strum) {             /* (your strings are your hand) */
        for (i = 0; i < n; i++)
            ld[i] = l[i], l[i] = 0.0f;
    }
    parts_run(c, dt);
    for (k = 0; k < AIR_KEYS; k++) {
        const uint32_t h = c->held[k], on = h >> 8 & 1u;
        const float want = (float)(h & 127u);
        const int32_t bed = c->bed.on && !c->choir, kv_ = bed ? (k ? c->bed.pad : c->bed.bass) : 0, own_ = own && !kv_;
        if (on && (k_env[k] < 0.002f || (c->choir && lev < 0.003f)))
            vx[k + 1u].inc = 440.0f * fm_exp2f((want - 69.0f) / 12.0f) / AIR_SR, k_note[k] = want;
        if (on)                          /* (a choir that is singing slides from chord to chord) */
            k_note[k] = c->choir ? step(k_note[k], want, (want > k_note[k] ? c->up_s : c->down_s) * 0.33f, dt) : bed && k ? step(k_note[k], want, 0.03f, dt) : want;
        k_env[k] = c->choir ? step(k_env[k], on ? 1.0f : 0.0f, on ? 0.05f : c->fall_s * 0.33f, dt) : step(k_env[k], on ? 1.0f : 0.0f, bed && k && !(c->bed.chop & 1) ? 0.35f : on ? 0.012f : bed && c->bed.chop ? (k ? 0.08f : 0.05f) : 0.12f, dt);
        if ((on && (h & 127u) != was[k]) || (c->choir && blow >= 0.0f && struck && lev < 0.05f))      /* a key goes down, or the choir's hand comes in */
            vx[k + 1u].hit = lx[k + 1u].hit = 1;
        was[k] = (uint8_t)(on ? h & 127u : 0u);
        if (k_env[k] < 0.0005f && !on) {
            k_env[k] = 0.0f;
            if (vx[k + 1u].lv <= 0.0f && lx[k + 1u].lv <= 0.0f)
                continue;
        }
        hz = fm_clampf(440.0f * fm_exp2f((k_note[k] + (bed ? 0.0f : v) - 69.0f) / 12.0f), 16.0f, 9000.0f);
        h1 = k_env[k] * c->keys * (c->choir ? 0.34f * (c->arp.pat || c->strum ? c->arp.lead : 1.0f) : bed ? 0.32f * c->bed.part[k] : 0.32f);
        tone_set(&t, c, hz, k, kv_ ? kv_ - 1 : kv, own_ ? c->two.bright : c->bright);
        vox_run(&vx[k + 1u], &t, hz / AIR_SR, h1 * (own_ ? c->two.level : 1.0f) * (!c->choir ? 1.0f : V_STRUCK(kv) ? lev2 : lev), l, n);
        if ((with && !bed && (c->choir || c->two.keys)) || lx[k + 1u].lv > 0.0f) {
            tone_set(&t, c, hz, k, last2, c->two.bright);
            vox_run(&lx[k + 1u], &t, hz / AIR_SR, with && c->choir ? h1 * c->two.level * (V_STRUCK(c->two.voice - 1) ? lev2 : lev) : with && !bed && c->two.keys ? h1 * c->two.level : 0.0f, l, n);
        }
    }
    drums(c, n);
    even(l, n, c, c->strum ? c->pluck : V_STRUCK(c->voice) ? lev2 : lev, split, bed_, dt);
    co.n = 0;
    if (co.going && !(c->clock && c->run))
        co.going = 0, co_put(0xFCu, 0);
    if (ck.ext || ck.own) {
        const uint32_t by = (uint32_t)((float)n * (float)BEAT20 / beat_now() + 0.5f);
        if (c->clock)
            ticks(by, n, c->run);
        ck.pos += by;
    }
    {   /* what the echo, the space and the drive make of what you play alone: brought back, slowly. Beside music all is as it was mixed */
        const float open = c->strum ? c->pluck : V_STRUCK(c->voice) ? lev2 : lev;
        float to = ea_out.g;
        if (c->raw || bed_)
            to = 1.0f;
        else if (open > 0.12f && wet > 1e-7f && g_set > 0.05f && dk_ < 0.05f)
            to = even_to(&ea_out, wet / (open * open * g_set * g_set), OUT_MS, 1.0f, -1.3f, 1.0f, fresh > 0.0f ? 0.1f : 0.8f, fresh > 0.0f ? 0.15f : V_STRUCK(c->voice) || c->strum ? 4.0f : 1.2f, dt);
        ea_out.g = step(ea_out.g, to, fresh > 0.0f ? 0.08f : 0.4f, dt);
        t_by = (ea_out.g - t_out) / (float)n, wet = 0.0f;
    }
    {   /* drive, echo, space */
        const float dg = 1.0f + 7.0f * c->drive * c->drive, dk = 1.0f / (1.0f + 1.6f * c->drive);
        const float e1 = c->echo, tt = fm_clampf(c->echo_s, 0.04f, 0.70f) * AIR_SR, fb = 0.25f + 0.45f * c->echo;
        const float dec = 0.72f + 0.25f * fm_sqrtf(fm_clampf(c->space, 0.0f, 1.0f)), sm = c->space * 0.75f, shg = 0.7f * (1.02f - dec);
        /* the freeze: what sounds now flows into the space for a third of a second, whatever SPACE is set to; then nothing more goes in and nothing
         * is lost: the lines go round for ever. What you play on goes over it. Let go, it dies away as the space does */
        const float fz_to = c->freeze ? fz_t < 11000u ? 0.55f : 1.0f : 0.0f, fi_to = c->freeze ? fz_t < 14000u ? 0.50f : 0.0f : 0.0f;
        fz_t = c->freeze ? fz_t + (fz_t < 1000000u ? n : 0u) : 0u;
        for (i = 0; i < n; i++) {
            float x = l[i], a, b, eL, eR, w, d[4], in, s1, s2, f;
            uint32_t j;
            if (c->drive > 0.001f)
                x = soft(x * dg) * dk;
            e_in += (e1 - e_in) * 0.0008f;           /* the send glides: a control moved makes no click */
            r_mix += (sm - r_mix) * 0.0008f;
            s_mix += (c->shimmer * 0.62f - s_mix) * 0.0008f;
            et += (tt - et) * 0.00015f;              /* (as tape: the pitch bends while the time moves) */
            j = (uint32_t)et;
            f = et - (float)j;
            a = (float)ebuf[(ew - j) & (EN - 1u)], b = (float)ebuf[(ew - j - 1u) & (EN - 1u)];
            eR = (a + (b - a) * f) * (2.0f / 32000.0f);                /* (kept at half: loud sounds and their repeats have room) */
            eL = (float)ebuf[(ew - (j >> 1)) & (EN - 1u)] * (2.0f / 32000.0f);
            elp += 0.35f * (eR - elp);
            ebuf[ew & (EN - 1u)] = s16(0.5f * (x * e_in + elp * fb));
            ew++;
            in = x + 0.5f * (eL + eR) + dbuf[i] * c->drum.send * 1.4f;
            /* the space: two allpasses, four crossed lines; the shimmer is their sound an octave up, fed back in */
            w = shp;
            shp += 1.0f;
            if (shp >= 2048.0f)
                shp -= 2048.0f;
            {   /* reading at twice the speed: two readers half a turn apart, each silent as it jumps */
                float p2 = w + 1024.0f, g1, g2;
                if (p2 >= 2048.0f)
                    p2 -= 2048.0f;
                g1 = 1.0f - fm_fabsf(w - 1024.0f) * (1.0f / 1024.0f), g2 = 1.0f - g1;
                s1 = sh[(dw - 2050u + (uint32_t)w) & 4095u] * g1 + sh[(dw - 2050u + (uint32_t)p2) & 4095u] * g2;
            }
            fz += (fz_to - fz) * 0.0006f, fz_in += (fi_to - fz_in) * 0.0006f;
            in = in * ((1.0f - fz) * r_mix + fz_in) * 0.5f + (1.0f - fz) * soft(s1) * s_mix * shg;   /* (soft: whatever is asked, it can't run away) */
            for (k = 0; k < 2u; k++) {
                const float z = ap[k][(dw - AP[k]) & 1023u], q = in - 0.6f * z;
                ap[k][dw & 1023u] = q;
                in = z + 0.6f * q;
            }
            for (k = 0; k < 4u; k++) {
                const float z = dl[k][(dw - DL[k]) & (DN - 1u)];
                dlp[k] += 0.42f * (z - dlp[k]);
                d[k] = dlp[k] * dec;
                d[k] += fz * (z - d[k]);
            }
            a = d[0] + d[1], b = d[0] - d[1], s1 = d[2] + d[3], s2 = d[2] - d[3];
            dl[0][dw & (DN - 1u)] = in + 0.5f * (a + s1);
            dl[1][dw & (DN - 1u)] = in + 0.5f * (b + s2);
            dl[2][dw & (DN - 1u)] = in + 0.5f * (a - s1);
            dl[3][dw & (DN - 1u)] = in + 0.5f * (b - s2);
            sh[dw & 4095u] = 0.5f * (d[0] + d[2]);
            dw++;
            w = 0.9f - 0.36f * fz;           /* (frozen, a little under what is played over it) */
            t_out += t_by, w *= dp[i], f = 0.8f * dp[i];     /* (the echo and the space dip under the kick as the music does) */
            a = 0.82f * (x + f * eL + w * (d[0] + d[2])), b = 0.82f * (x + f * eR + w * (d[1] + d[3]));
            if (!(i & (EAR - 1u)))
                wet += ear(&ea_wet, 0.5f * (a + b));
            l[i] = t_out * a + dbuf[i];
            r[i] = t_out * b + dbuf[i];
        }
        wet *= (float)EAR / (float)n;
    }
    for (i = 0; i + STEP <= n; i += STEP)
        level(l + i, r + i, c->punch);
}
