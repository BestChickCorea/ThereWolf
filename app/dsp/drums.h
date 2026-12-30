/* SPDX-License-Identifier: MPL-2.0 */
/* ThereWolf's drums, made from scratch, no samples: a kick, a snare, a hat and a tuned one, each with a rhythm of its own (hits spread evenly over
 * its steps, turned). Part of air.c: they stand on its clock. Steps are sixteenths; each begins on its own sample. */
static struct { float ph, ph2, f, a, n, lp, lp2, vel; } dv[4];
static struct { uint32_t next, step, rnd; float duck; uint8_t on; struct { int32_t n, to, every; float vel; } roll[4]; } dr = {.rnd = 7};
static float dbuf[256];
/* how each kit sounds: DEEP, TIGHT, DUST. Hz, and seconds to fall by 60 dB */
static const struct { float kick, kick_t, bend, snare, snare_t, hat_t, open_t, perc_t, grit; } KIT[3] = {
    {46.0f, 0.75f, 3.2f, 175.0f, 0.24f, 0.07f, 0.40f, 0.30f, 0.0f}, {55.0f, 0.32f, 4.5f, 205.0f, 0.15f, 0.045f, 0.20f, 0.16f, 0.1f},
    {50.0f, 0.45f, 2.4f, 160.0f, 0.30f, 0.10f, 0.32f, 0.24f, 0.55f}};
uint32_t air_drum_step(void) { return dr.step; }
static void drum_hit(uint32_t d, float vel, int open)
{
    ev_put(AIR_EV_DRUM, d | (open ? 128u : 0u), 0.0f, vel);
    dv[d].vel = vel, dv[d].a = 1.0f, dv[d].n = 1.0f, dv[d].f = 1.0f;
    if (d != 2u)
        dv[d].ph = dv[d].ph2 = 0.0f;
}
static void drum_run(const air_ctl_t *c, float *o, uint32_t n)
{
    const uint32_t kit = (uint32_t)c->drum.kit % 3u;
    const float fall = -9.966f / AIR_SR;     /* log2(0.001) */
    const float ka = fm_exp2f(fall / KIT[kit].kick_t), kf = fm_exp2f(fall / 0.16f), sa = fm_exp2f(fall / (KIT[kit].snare_t * 0.6f)), sn = fm_exp2f(fall / KIT[kit].snare_t);
    const float ha = fm_exp2f(fall / (dv[2].f > 1.5f ? KIT[kit].open_t : KIT[kit].hat_t)), pa = fm_exp2f(fall / KIT[kit].perc_t), kn = fm_exp2f(fall / 0.02f), kd = fm_exp2f(fall / fm_clampf(5.0f * c->drum.step_s, 0.3f, 1.0f));     /* (kd: the rest swells back within a beat) */
    const float pf = 440.0f * fm_exp2f((c->drum.key - 69.0f) / 12.0f) / AIR_SR, g = c->drum.level, dust = KIT[kit].grit;
    uint32_t i, rnd = dr.rnd;
    for (i = 0; i < n; i++) {
        float s = 0.0f, w, x;
        rnd = rnd * 1664525u + 1013904223u;
        w = (float)(int32_t)rnd * (1.0f / 2147483648.0f);
        dr.duck *= kd;
        if (dv[0].a > 0.0005f) {             /* the kick: a sine that drops, with a click at its front */
            dv[0].ph = wrap(dv[0].ph + KIT[kit].kick / AIR_SR * (1.0f + KIT[kit].bend * dv[0].f));
            x = soft(1.5f * sine(wrap(dv[0].ph + 0.0f))) * dv[0].a + 0.22f * w * dv[0].n;
            dv[0].a *= ka, dv[0].f *= kf, dv[0].n *= kn;
            s += 0.82f * x * dv[0].vel;
        }
        if (dv[1].n > 0.0005f) {             /* the snare: two tones and a rush of noise */
            dv[1].ph = wrap(dv[1].ph + KIT[kit].snare / AIR_SR * (1.0f + 0.6f * dv[1].f)), dv[1].ph2 = wrap(dv[1].ph2 + 1.83f * KIT[kit].snare / AIR_SR);
            dv[1].lp += 0.18f * (w - dv[1].lp);
            x = (0.55f * sine(dv[1].ph) + 0.3f * sine(dv[1].ph2)) * dv[1].a + 0.62f * (w - dv[1].lp) * dv[1].n;
            dv[1].a *= sa, dv[1].n *= sn, dv[1].f *= kf;
            s += 0.52f * x * dv[1].vel;
        }
        if (dv[2].a > 0.0005f) {             /* the hat: only the top of the noise; now and then open */
            dv[2].lp += 0.62f * (w - dv[2].lp), x = w - dv[2].lp;
            dv[2].lp2 += 0.55f * (x - dv[2].lp2), x -= dv[2].lp2;
            s += 0.62f * x * dv[2].a * dv[2].vel;
            dv[2].a *= ha;
        }
        if (dv[3].a > 0.0005f) {             /* the tuned one: a small struck bar in your key */
            dv[3].ph = wrap(dv[3].ph + pf), dv[3].ph2 = wrap(dv[3].ph2 + 2.76f * pf);
            s += 0.40f * (sine(wrap(dv[3].ph + 4.0f + 0.25f * dv[3].n * sine(dv[3].ph2)))) * dv[3].a * dv[3].vel;
            dv[3].a *= pa, dv[3].n *= kf;
        }
        if (dust > 0.0f)
            s = s + dust * (soft(3.0f * s) * 0.5f - s) * 0.6f;
        o[i] = s * g;
    }
    dr.rnd = rnd;
}
/* n frames of them into dbuf; the clock stands at ck.pos when they begin */
static void drums(const air_ctl_t *c, uint32_t n)
{
    const uint32_t G = BEAT20 / 4u;
    const float per = beat_now() * (1.0f / (float)BEAT20);       /* frames to a tick of the clock */
    uint32_t at = 0, d, guard = 0;
    if (!c->drum.on) {
        dr.on = 0;
        for (d = 0; d < 4u; d++)
            dr.roll[d].n = 0;
    } else if (!dr.on || (int32_t)(dr.next * G - ck.pos) > (int32_t)(3u * G) || (int32_t)(dr.next * G - ck.pos) < -(int32_t)(2u * G)) {
        dr.on = 1, dr.next = ck.pos / G;                         /* they begin, or the clock has jumped: the step it stands on, if it has only just gone */
        if (ck.pos - dr.next * G > G / 5u)
            dr.next++;
    }
    while (at < n) {
        uint32_t seg = n - at;
        if (dr.on) {
            const float to = ((float)(int32_t)(dr.next * G - ck.pos) + (dr.next & 1u ? c->drum.swing * (float)G : 0.0f)) * per - (float)at;
            if (to < 1.0f && guard++ < 4u) {
                const uint32_t q = dr.next & 15u;
                dr.step = dr.next++;
                for (d = 0; d < 4u; d++) {
                    const uint32_t st = c->drum.steps[d] > 0 ? (uint32_t)c->drum.steps[d] : 1u, k = (dr.step + st * 16u - (uint32_t)c->drum.turn[d]) % st;
                    const air_dice_t di = air_dice(c, q, d + 1u);
                    const int hit = c->drum.hits[d] > 0 && (c->drum.pat[d] ? (int)(c->drum.pat[d] >> (k & 15u) & 1u) : air_euclid(k, st, (uint32_t)c->drum.hits[d]));
                    const float vel = (!(q & 3u) ? 1.0f : !(q & 1u) ? 0.80f : 0.62f) * (d == 0u ? 1.0f : 0.9f) * (0.4f + 0.6f * di.amp);
                    const int32_t reps = d == 0u ? di.reps > 3 ? 2 : 1 : di.reps;
                    dr.roll[d].n = 0;
                    if (!(c->drum.mask >> d & 1u) || c->drum.hits[d] <= 0)
                        continue;
                    if (hit ? d && di.rest : !(d && di.ghost))         /* (the kick keeps the beat: it is never taken away, and has no ghosts) */
                        continue;
                    drum_hit(d, hit ? vel : 0.30f * vel, d == 2u && (q == 14u || (q == 6u && dr.step & 16u)));
                    if (hit && reps > 1)
                        dr.roll[d].n = reps - 1, dr.roll[d].every = dr.roll[d].to = (int32_t)(per * (float)G / (float)reps), dr.roll[d].vel = vel * 0.72f;
                    if (d == 2u && (q == 14u || (q == 6u && dr.step & 16u)))
                        dv[2].f = 2.0f;      /* (open) */
                    if (d == 0u)
                        dr.duck = 1.0f;
                }
                continue;
            }
            if (to >= 1.0f && to < (float)seg)
                seg = (uint32_t)to;
            for (d = 0; d < 4u; d++) {
                if (dr.roll[d].n > 0 && dr.roll[d].to <= 0) {
                    drum_hit(d, dr.roll[d].vel, 0);
                    dr.roll[d].n--, dr.roll[d].to += dr.roll[d].every, dr.roll[d].vel *= 0.9f;
                }
                if (dr.roll[d].n > 0 && dr.roll[d].to < (int32_t)seg)
                    seg = (uint32_t)dr.roll[d].to;
            }
            for (d = 0; d < 4u; d++)
                dr.roll[d].to -= (int32_t)seg;
        }
        drum_run(c, dbuf + at, seg);
        at += seg;
    }
}
