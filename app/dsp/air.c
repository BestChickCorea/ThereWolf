/* SPDX-License-Identifier: MPL-2.0 */
#include "air.h"
#include "fastmath.h"
#ifndef AIR_POOL
#define AIR_POOL __attribute__((section(".pool")))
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
typedef struct { float p, p2, p3, inc, lv, tgt, lp1, lp2, f1[3], f2[3], t; } vox_t;
static vox_t vx[AIR_KEYS + 1], av[AIR_ARP];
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

typedef struct { float g, k, a1, a2, a3, fg[3], fk[3], fl[3], idx, bright, src, even, breath; int32_t voice; } tone_t;

/* How much each voice is turned up or down, so that they are all about as loud to the ear (measured: tests/engine/air_test.c) */
static const float EVEN[V_N] = {0.89f, 0.76f, 1.38f, 1.0f, 0.82f, 1.24f};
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
/* who: the keys' voices 0..3, each with a mouth a little of its own (BLEND); 4 the others */
static const float OWN_V[5] = {0.0f, 0.20f, -0.16f, 0.36f, 0.0f}, OWN_S[5] = {0.16f, -0.05f, 0.06f, -0.16f, 0.0f};
static void tone_set(tone_t *t, const air_ctl_t *c, float hz, uint32_t who)
{
    float fc = hz * fm_exp2f(0.6f + 4.6f * c->bright), v = c->vowel + c->blend * OWN_V[who], fo[3], big;
    int32_t i, k;
    v = v > 1.0f ? 2.0f - v : v < 0.0f ? -v : v;     /* (past the last vowel: back again) */
    v *= 4.0f, i = (int32_t)v;
    if (i > 3)
        i = 3;
    v -= (float)i;
    big = fm_exp2f((0.5f - c->size) * 1.1f - c->blend * OWN_S[who]);     /* a longer throat, lower formants */
    t->breath = c->voice == V_SINGER ? fm_clampf(c->whisper, 0.0f, 1.0f) : 0.0f;
    fc = fm_clampf(fc, 60.0f, 15000.0f);
    t->voice = c->voice;
    t->bright = c->bright;
    t->g = fm_tanf(3.14159265f * fc / AIR_SR);
    t->k = 1.1f;
    t->src = fm_clampf(0.22f * fm_exp2f((c->bright - 0.6f) * 4.0f), 0.03f, 0.75f);   /* the singer's own brightness: a breathy hum to a bright call */
    t->a1 = 1.0f / (1.0f + t->g * (t->g + t->k));
    t->a2 = t->g * t->a1;
    t->a3 = t->g * t->a2;
    t->idx = c->bright * c->bright * 0.55f * fm_clampf(900.0f / hz, 0.15f, 1.0f);   /* (less FM up high: no aliasing) */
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
    t->even = c->voice == V_SINGER ? singer_even(t, fo, hz) : EVEN[c->voice];
}
/* n samples of one voice added to out; its level and pitch slide to their new places over the block */
static void vox_run(vox_t *x, const tone_t *t, float inc, float lv, float *out, uint32_t n)
{
    float p = x->p, p2 = x->p2, p3 = x->p3, ic = x->inc, l = x->lv, z1 = x->lp1, z2 = x->lp2, tl = x->t;
    const float to = lv * t->even, dn = 1.0f / (float)n, di = (inc - ic) * dn, dl = (to - l) * dn;
    const float brk = 2.6f / t->even;    /* (breath is as loud on every note already) */
    static uint32_t nz = 1;
    uint32_t i;
    int32_t k;
    if (l < 1e-5f && to < 1e-5f) {
        x->inc = inc;
        x->lv = 0.0f;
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
        } else if (t->voice == V_STRINGS || t->voice == V_REED) {
            const float v3 = s - z2, v1 = t->a1 * z1 + t->a2 * v3, v2 = z2 + t->a2 * z1 + t->a3 * v3;
            z1 = 2.0f * v1 - z1;
            z2 = 2.0f * v2 - z2;
            s = v2;
        }
        out[i] += s * l;
    }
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
/* From Pleroma's engine (same author, MPL-2.0). The hold: over THR what is loud for longer is turned down, so a chord with its echo and
 * space sits beside a single note. The limiter: each 32 frames wait 0.7 ms while the next are looked at, so its gain is down before the
 * peak comes. Between two marks it goes in a line, and each mark is low enough for the frames on both its sides: nothing passes CEIL */
#define STEP 32u                         /* (a render's length is a multiple of it) */
#define THR (-1.83f)                     /* log2: -11 dB */
#define CEIL 0.89f
static float wl[STEP], wr[STEP], c_env, c_gain = 1.0f, lim = 1.0f, l_need = 1.0f, l_low = 1.0f;
float air_held_back(void) { const float x = l_low; l_low = 1.0f; return x; }
float air_hold_now(void) { return c_gain; }
static void level(float *l, float *r, float punch)
{
    const float by = 0.9f * fm_clampf(punch * 1.111f, 0.0f, 1.0f), thr = THR - (punch > 0.5f ? (punch - 0.5f) * 4.0f : 0.0f);
    float ms = 0.0f, top = 0.0f, to, d, need;
    uint32_t i;
    for (i = 0; i < STEP; i++)
        ms += l[i] * l[i] + r[i] * r[i];
    ms *= 0.5f / (float)STEP;
    c_env += (ms > c_env ? 0.06f : 0.004f) * (ms - c_env);           /* 12 ms up, 180 ms down */
    to = 0.5f * fm_log2f(c_env + 1e-9f) - thr;       /* over thr it is turned down; what that takes at THR is given back to all */
    to = fm_exp2f(by * ((THR - thr) - (to > 0.0f ? to : 0.0f)));
    d = (to - c_gain) * (1.0f / (float)STEP);
    for (i = 0; i < STEP; i++) {
        c_gain += d;
        l[i] *= c_gain, r[i] *= c_gain;
        top = fm_maxf(top, fm_maxf(fm_fabsf(l[i]), fm_fabsf(r[i])));
    }
    c_gain = to;
    need = top > CEIL ? CEIL / top : 1.0f;           /* what these frames need; l_need: what the waiting ones do */
    to = fm_minf(fm_minf(l_need, need), lim + (1.0f - lim) * 0.012f);
    d = (to - lim) * (1.0f / (float)STEP);
    for (i = 0; i < STEP; i++) {
        const float x = l[i], y = r[i];
        lim += d;
        l[i] = wl[i] * lim, r[i] = wr[i] * lim;
        wl[i] = x, wr[i] = y;
    }
    lim = to, l_need = need, l_low = fm_minf(l_low, lim);
}

/* ------------------------------------------------------------------------------------- the arpeggio --- */
static struct { float env, note, amp, by; int32_t left; } an[AIR_ARP];   /* by: how far above the root; left: samples till it lets go */
static struct { int32_t to, i, last, rep, rep_to, rep_every, rep_len; float rep_by, rep_amp; uint32_t rnd; uint32_t hit; uint8_t on, odd, lost; float now; } arp = {.rnd = 1};
float air_arp_now(void) { return arp.on ? arp.now : 0.0f; }
/* A clock from outside, as AE FM1's gen_clock follows one (same author, MPL-2.0). 24 ticks to a beat, and they come unevenly: a computer
 * sends them when it gets round to it, and they are read once a block. So nothing is stepped by them. The arpeggio goes at the tempo they
 * average to over a beat, and each tick only pulls its place an eighth of the way to where it should be. Places: 2^20ths of a beat */
#define BEAT20 (1u << 20)
#define T24 24000000.0f
static struct { uint32_t t[25], nt, ticks, pos, next; int32_t idle; float beat, mine; uint8_t ext, own, fresh; } ck;   /* own: the drums run it, with no clock from outside; mine: frames to its beat */
LOOP float beat_now(void) { return ck.ext ? ck.beat : ck.mine; }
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
    const int32_t d = CHORD[c->arp.chord][i % cn], r = (int32_t)(c->arp.root + 0.5f);
    const uint32_t s = c->arp.scale & 0xFFFu;
    int32_t n = r, k = d, size = 0, j;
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
    t.arp.chord = chord, t.arp.scale = scale, t.arp.key = key, t.arp.root = root;
    for (n = 0; n < 5 && CHORD[chord][n] >= 0; n++)
        ;
    for (i = 0; i < n; i++)
        by[i] = arp_by(&t, i, n);
    return n;
}
LOOP int32_t arp_all(const air_ctl_t *c, int32_t *cn)
{
    const int8_t *h = CHORD[c->arp.chord];
    *cn = h[2] < 0 ? 2 : h[3] < 0 ? 3 : h[4] < 0 ? 4 : 5;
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
    for (v = -1, k = 0; k < AIR_ARP; k++)            /* the quietest voice this step hasn't taken */
        if (!(*used >> k & 1u) && (v < 0 || an[k].env < an[v].env))
            v = k;
    *used |= 1u << v;
    an[v].by = by;
    an[v].note = c->arp.root + by;
    while (an[v].note > 108.0f)
        an[v].note -= 12.0f, an[v].by -= 12.0f;
    while (an[v].note < 24.0f)
        an[v].note += 12.0f, an[v].by += 12.0f;
    an[v].amp = amp, an[v].left = left;
    ev_put(AIR_EV_ON, (uint32_t)v, an[v].note, 0.25f + 0.75f * amp);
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
    int32_t j, k, at = i % round, first = at == 0, many = c->arp.pat == ARP_ALL ? (cn > AIR_ARP ? AIR_ARP : cn) : 1;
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
static void arp_run(float *l, uint32_t n, const air_ctl_t *c, float v, float lev)
{
    const int32_t free_ = !(c->arp.scale & 0xFFFu);
    uint32_t at = 0, k;
    int32_t seg;
    tone_t t;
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
            const int32_t on = an[k].left > 0 && arp.on;
            if (an[k].left > 0 && (an[k].left <= seg || !arp.on))
                ev_put(AIR_EV_OFF, k, 0.0f, 0.0f);
            an[k].left -= an[k].left > 0 ? seg : 0;
            if (!arp.on)
                an[k].left = 0;
            an[k].env = on ? step(an[k].env, 1.0f, 0.003f, dt) : step(an[k].env, 0.0f, c->arp.ring * 0.33f, dt);
            if (!on && an[k].env < 0.0005f) {
                an[k].env = 0.0f;
                if (av[k].lv <= 0.0f)
                    continue;
            }
            if (free_ && on)                         /* no scale: the chord slides with the hand */
                an[k].note = c->arp.root + an[k].by;
            hz = fm_clampf(440.0f * fm_exp2f((an[k].note + v - 69.0f) / 12.0f), 16.0f, 9000.0f);
            tone_set(&t, c, hz, 4u);
            vox_run(&av[k], &t, hz / AIR_SR, an[k].env * an[k].amp * lev * c->arp.level * 0.5f, l + at, (uint32_t)seg);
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
    for (i = 0; i <= AIR_KEYS; i++)
        vx[i].lv = 0.0f;
    for (i = 0; i < AIR_KEYS; i++)
        k_env[i] = 0.0f;
    for (i = 0; i < AIR_ARP; i++)
        an[i].env = av[i].lv = 0.0f, an[i].left = 0;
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
}

void air_render(float *l, float *r, uint32_t n, const air_ctl_t *c)
{
    const float dt = (float)n / AIR_SR;
    static float lev;
    float hz, v;
    tone_t t;
    uint32_t i, k;
    for (i = 0; i < n; i++)
        l[i] = 0.0f;
    ck.mine = fm_clampf(c->drum.step_s, 0.02f, 1.0f) * 4.0f * AIR_SR;
    if (c->drum.on && !ck.own && !ck.ext)
        ck.pos = 0, arp.lost = 1;        /* the drums begin: on the one */
    if (!c->drum.on && ck.own && !ck.ext && arp.on)
        arp.to = arp.to < 1 ? 1 : arp.to;
    ck.own = c->drum.on != 0;
    /* the air voice. A silent one starts at its note: it doesn't slide in from the last */
    if (lev < 0.003f && c->level > 0.0f)
        a_note = c->note;
    a_note = step(a_note, c->note, (c->note > a_note ? c->up_s : c->down_s) * 0.33f, dt);
    lev = step(lev, c->level, (c->level > lev ? c->rise_s : c->fall_s) * 0.33f, dt);
    vib_ph = wrap(vib_ph + c->vib_hz * dt);
    wave_now = c->vib_st * sine(vib_ph);
    v = c->bend + wave_now;
    hz = fm_clampf(440.0f * fm_exp2f((a_note + v - 69.0f) / 12.0f), 16.0f, 9000.0f);
    tone_set(&t, c, hz, 4u);
    vox_run(&vx[0], &t, hz / AIR_SR, lev * 0.5f * (c->choir ? 0.0f : c->arp.pat ? c->arp.lead : 1.0f), l, n);
    arp_run(l, n, c, v, lev);
    for (k = 0; k < AIR_KEYS; k++) {
        const uint32_t h = c->held[k], on = h >> 8 & 1u;
        const float want = (float)(h & 127u);
        if (on && (k_env[k] < 0.002f || (c->choir && lev < 0.003f)))
            vx[k + 1u].inc = 440.0f * fm_exp2f((want - 69.0f) / 12.0f) / AIR_SR, k_note[k] = want;
        if (on)                          /* (a choir that is singing slides from chord to chord) */
            k_note[k] = c->choir ? step(k_note[k], want, (want > k_note[k] ? c->up_s : c->down_s) * 0.33f, dt) : want;
        k_env[k] = c->choir ? step(k_env[k], on ? 1.0f : 0.0f, on ? 0.05f : c->fall_s * 0.33f, dt) : step(k_env[k], on ? 1.0f : 0.0f, on ? 0.012f : 0.12f, dt);
        if (k_env[k] < 0.0005f && !on) {
            k_env[k] = 0.0f;
            if (vx[k + 1u].lv <= 0.0f)
                continue;
        }
        hz = fm_clampf(440.0f * fm_exp2f((k_note[k] + v - 69.0f) / 12.0f), 16.0f, 9000.0f);
        tone_set(&t, c, hz, k);
        vox_run(&vx[k + 1u], &t, hz / AIR_SR, k_env[k] * c->keys * (c->choir ? 0.34f * lev * (c->arp.pat ? c->arp.lead : 1.0f) : 0.32f), l, n);
    }
    drums(c, n);
    if (ck.ext || ck.own)
        ck.pos += (uint32_t)((float)n * (float)BEAT20 / beat_now() + 0.5f);
    {   /* drive, echo, space */
        const float dg = 1.0f + 7.0f * c->drive * c->drive, dk = 1.0f / (1.0f + 1.6f * c->drive);
        const float e1 = c->echo, tt = fm_clampf(c->echo_s, 0.04f, 0.70f) * AIR_SR, fb = 0.25f + 0.45f * c->echo;
        const float dec = 0.72f + 0.25f * fm_sqrtf(fm_clampf(c->space, 0.0f, 1.0f)), sm = c->space * 0.75f, shg = 0.7f * (1.02f - dec);
        /* the freeze: what sounds now flows into the space for a third of a second, whatever SPACE is set to; then nothing more goes in and nothing
         * is lost: the lines go round for ever. What you play on goes over it. Let go, it dies away as the space does */
        const float fz_to = c->freeze ? fz_t < 11000u ? 0.55f : 1.0f : 0.0f, fi_to = c->freeze ? fz_t < 14000u ? 0.50f : 0.0f : 0.0f;
        fz_t = c->freeze ? fz_t + (fz_t < 1000000u ? n : 0u) : 0u;
        for (i = 0; i < n; i++) {
            float x = l[i], a, b, eL, eR, w, d[4], in, s1, s2, f, dip;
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
            dk_ += (c->drum.duck * dr.duck - dk_) * 0.012f, dip = 1.0f - 0.8f * dk_;     /* (the rest dips under the kick, without a click) */
            l[i] = 0.82f * dip * (x + 0.8f * eL + w * (d[0] + d[2])) + dbuf[i];
            r[i] = 0.82f * dip * (x + 0.8f * eR + w * (d[1] + d[3])) + dbuf[i];
        }
    }
    for (i = 0; i + STEP <= n; i += STEP)
        level(l + i, r + i, c->punch);
}
