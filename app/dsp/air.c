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
static vox_t vx[AIR_KEYS + 1];
static float a_note = 57.0f, vib_ph, k_env[AIR_KEYS], k_note[AIR_KEYS];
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

typedef struct { float g, k, a1, a2, a3, fg[3], fk[3], fl[3], idx, bright; int32_t voice; } tone_t;

static void tone_set(tone_t *t, const air_ctl_t *c, float hz)
{
    float fc = hz * fm_exp2f(0.6f + 4.6f * c->bright), v = fm_clampf(c->vowel, 0.0f, 1.0f) * 4.0f;
    int32_t i = (int32_t)v, k;
    if (i > 3)
        i = 3;
    v -= (float)i;
    fc = fm_clampf(fc, 60.0f, 15000.0f);
    t->voice = c->voice;
    t->bright = c->bright;
    t->g = fm_tanf(3.14159265f * fc / AIR_SR);
    t->k = 1.1f;
    t->a1 = 1.0f / (1.0f + t->g * (t->g + t->k));
    t->a2 = t->g * t->a1;
    t->a3 = t->g * t->a2;
    t->idx = c->bright * c->bright * 0.55f * fm_clampf(900.0f / hz, 0.15f, 1.0f);   /* (less FM up high: no aliasing) */
    for (k = 0; k < 3; k++) {
        float f = FORM[i][k] + (FORM[i + 1][k] - FORM[i][k]) * v, w;
        f = f < hz ? hz : f;                         /* (a singer above the first formant opens to the note) */
        w = fm_tanf(3.14159265f * f / AIR_SR);
        t->fg[k] = w;
        t->fk[k] = (70.0f + 0.05f * f) / f;
        t->fl[k] = FLEV[i][k] + (FLEV[i + 1][k] - FLEV[i][k]) * v;
    }
}
/* n samples of one voice added to out; its level and pitch slide to their new places over the block */
static void vox_run(vox_t *x, const tone_t *t, float inc, float lv, float *out, uint32_t n)
{
    float p = x->p, p2 = x->p2, p3 = x->p3, ic = x->inc, l = x->lv, z1 = x->lp1, z2 = x->lp2, tl = x->t;
    const float dn = 1.0f / (float)n, di = (inc - ic) * dn, dl = (lv - l) * dn;
    uint32_t i;
    int32_t k;
    if (l < 1e-5f && lv < 1e-5f) {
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
        case V_SINGER: s = saw(p, ic); tl += 0.22f * (s - tl); s = tl; break;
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
    x->p = p, x->p2 = p2, x->p3 = p3, x->inc = inc, x->lv = lv, x->lp1 = z1, x->lp2 = z2, x->t = tl;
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
static const uint32_t DL[4] = {2129, 2647, 3203, 3881}, AP[2] = {347, 911};
LOOP int16_t s16(float x) { x = fm_clampf(x, -1.0f, 1.0f) * 32000.0f; return (int16_t)(int32_t)x; }

void air_init(void) { a_note = 57.0f; }
void air_hush(void)
{
    uint32_t i, k;
    for (i = 0; i <= AIR_KEYS; i++)
        vx[i].lv = 0.0f;
    for (i = 0; i < AIR_KEYS; i++)
        k_env[i] = 0.0f;
    for (i = 0; i < EN; i++)
        ebuf[i] = 0;
    for (k = 0; k < 4u; k++)
        for (i = 0; i < DN; i++)
            dl[k][i] = 0.0f;
    for (i = 0; i < 4096u; i++)
        sh[i] = 0.0f;
}
LOOP float step(float now, float to, float tau, float dt) { return tau <= dt ? to : now + (to - now) * (dt / (tau + dt)); }

void air_render(float *l, float *r, uint32_t n, const air_ctl_t *c)
{
    const float dt = (float)n / AIR_SR;
    static float lev;
    float hz, v;
    tone_t t;
    uint32_t i, k;
    for (i = 0; i < n; i++)
        l[i] = 0.0f;
    /* the air voice. A silent one starts at its note: it doesn't slide in from the last */
    if (lev < 0.003f && c->level > 0.0f)
        a_note = c->note;
    a_note = step(a_note, c->note, (c->note > a_note ? c->up_s : c->down_s) * 0.33f, dt);
    lev = step(lev, c->level, (c->level > lev ? c->rise_s : c->fall_s) * 0.33f, dt);
    vib_ph = wrap(vib_ph + c->vib_hz * dt);
    v = c->bend + c->vib_st * sine(vib_ph);
    hz = fm_clampf(440.0f * fm_exp2f((a_note + v - 69.0f) / 12.0f), 16.0f, 9000.0f);
    tone_set(&t, c, hz);
    vox_run(&vx[0], &t, hz / AIR_SR, lev * 0.5f, l, n);
    for (k = 0; k < AIR_KEYS; k++) {
        const uint32_t h = c->held[k], on = h >> 8 & 1u;
        if (on && k_env[k] < 0.002f)
            vx[k + 1u].inc = 440.0f * fm_exp2f(((float)(h & 127u) - 69.0f) / 12.0f) / AIR_SR;
        if (on)
            k_note[k] = (float)(h & 127u);
        k_env[k] = step(k_env[k], on ? 1.0f : 0.0f, on ? 0.012f : 0.12f, dt);
        if (k_env[k] < 0.0005f && !on) {
            k_env[k] = 0.0f;
            if (vx[k + 1u].lv <= 0.0f)
                continue;
        }
        hz = fm_clampf(440.0f * fm_exp2f((k_note[k] + v - 69.0f) / 12.0f), 16.0f, 9000.0f);
        tone_set(&t, c, hz);
        vox_run(&vx[k + 1u], &t, hz / AIR_SR, k_env[k] * c->keys * 0.32f, l, n);
    }
    {   /* drive, echo, space */
        const float dg = 1.0f + 7.0f * c->drive * c->drive, dk = 1.0f / (1.0f + 1.6f * c->drive);
        const float e1 = c->echo, tt = fm_clampf(c->echo_s, 0.04f, 0.70f) * AIR_SR, fb = 0.25f + 0.45f * c->echo;
        const float dec = 0.72f + 0.25f * fm_sqrtf(fm_clampf(c->space, 0.0f, 1.0f)), sm = c->space * 0.75f, shg = 0.7f * (1.02f - dec);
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
            eR = (a + (b - a) * f) * (1.0f / 32000.0f);
            eL = (float)ebuf[(ew - (j >> 1)) & (EN - 1u)] * (1.0f / 32000.0f);
            elp += 0.35f * (eR - elp);
            ebuf[ew & (EN - 1u)] = s16(x * e_in + elp * fb);
            ew++;
            in = x + 0.5f * (eL + eR);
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
            in = in * r_mix * 0.5f + soft(s1) * s_mix * shg;   /* (soft: whatever is asked, it can't run away) */
            for (k = 0; k < 2u; k++) {
                const float z = ap[k][(dw - AP[k]) & 1023u], q = in - 0.6f * z;
                ap[k][dw & 1023u] = q;
                in = z + 0.6f * q;
            }
            for (k = 0; k < 4u; k++) {
                const float z = dl[k][(dw - DL[k]) & (DN - 1u)];
                dlp[k] += 0.42f * (z - dlp[k]);
                d[k] = dlp[k] * dec;
            }
            a = d[0] + d[1], b = d[0] - d[1], s1 = d[2] + d[3], s2 = d[2] - d[3];
            dl[0][dw & (DN - 1u)] = in + 0.5f * (a + s1);
            dl[1][dw & (DN - 1u)] = in + 0.5f * (b + s2);
            dl[2][dw & (DN - 1u)] = in + 0.5f * (a - s1);
            dl[3][dw & (DN - 1u)] = in + 0.5f * (b - s2);
            sh[dw & 4095u] = 0.5f * (d[0] + d[2]);
            dw++;
            l[i] = soft(0.95f * (x + 0.8f * eL + 0.9f * (d[0] + d[2])));
            r[i] = soft(0.95f * (x + 0.8f * eR + 0.9f * (d[1] + d[3])));
        }
    }
}
