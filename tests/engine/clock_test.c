/* SPDX-License-Identifier: MPL-2.0 */
/* CLOCK OUT, on the computer: cc -O2 -DAIR_POOL= -Iapp/dsp -Ibase/include tests/engine/clock_test.c app/dsp/air.c -lm
 * Every tick is there once, evenly, Start with the first beat's and with the kick; and a clock followed is a clock passed on */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "air.h"
static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
#define B 256
static float L[B], R[B];
static double at[1 << 16], start_at, stop_at, kick_at;       /* seconds, by the frames rendered */
static int n, starts, stops, order;      /* order: a Start that is not just before its tick */
static double now;
static air_ctl_t base(void)
{
    air_ctl_t c;
    int k;
    memset(&c, 0, sizeof c);
    c.note = 57, c.up_s = c.down_s = 0.03f, c.rise_s = 0.05f, c.fall_s = 0.1f, c.vib_hz = 5, c.bright = 0.5f, c.keys = 0.7f, c.echo_s = 0.3f, c.hand = 1;
    c.drum.level = 1, c.drum.mask = 1, c.drum.step_s = 0.125f, c.clock = 1;
    for (k = 0; k < 4; k++)
        c.drum.steps[k] = 16;
    c.drum.hits[0] = 4;
    return c;
}
static void zero(void) { n = starts = stops = order = 0, start_at = stop_at = kick_at = -1; }
static void block(air_ctl_t *c)
{
    uint8_t st[AIR_TICKS];
    uint16_t fr[AIR_TICKS];
    uint32_t i, k;
    air_render(L, R, B, c);
    k = air_clock_out(st, fr);
    for (i = 0; i < k; i++) {
        const double t = now + fr[i] / (double)AIR_SR;
        CHECK(fr[i] < B, "a tick in frame %d", fr[i]);
        if (st[i] == 0xFA)
            starts++, start_at = t, order += i + 1 >= k || st[i + 1] != 0xF8 || fr[i + 1] != fr[i];
        else if (st[i] == 0xFC)
            stops++, stop_at = t;
        else if (n < 1 << 16)
            at[n++] = t;
    }
    for (i = 0; i < B && kick_at < 0; i++)
        if (fabsf(L[i]) > 0.01f)
            kick_at = now + i / (double)AIR_SR;
    now += B / (double)AIR_SR;
}
static void go(air_ctl_t *c, double s) { const double to = now + s; while (now < to) block(c); }
static double uneven(double want) { double w = 0; for (int i = 1; i < n; i++) w = fmax(w, fabs(at[i] - at[i - 1] - want)); return w * 1000; }
int main(void)
{
    static const int BPM[] = {40, 87, 120, 174, 240};
    for (int k = 0; k < 5; k++) {
        const double tick = 60.0 / BPM[k] / 24;
        air_ctl_t c = base();
        c.drum.step_s = 15.0f / (float)BPM[k];
        go(&c, 1), zero(), go(&c, 60);   /* stopped, it runs all the same */
        CHECK(abs(n - (int)(60 / tick + 0.5)) <= 1, "%d BPM: %d ticks a minute, not %d", BPM[k], n, BPM[k] * 24);
        CHECK(uneven(tick) < 0.05, "%d BPM: ticks %.3f ms uneven", BPM[k], uneven(tick)); CHECK(!starts && !stops, "%d BPM: a Start or Stop with no music", BPM[k]);
        zero(), c.run = 1, c.drum.on = 1, go(&c, 20);
        CHECK(starts == 1 && !stops && !order, "%d BPM: %d Starts, %d Stops, %d out of place", BPM[k], starts, stops, order);
        int i = 0; while (i < n && at[i] < start_at) i++;
        CHECK(i < n && at[i] == start_at, "%d BPM: no tick with Start", BPM[k]);
        CHECK(kick_at >= start_at && kick_at - start_at < 0.009, "%d BPM: the kick %.1f ms after Start", BPM[k], 1000 * (kick_at - start_at));
        CHECK(abs((n - i) - (int)(20 / tick + 0.5)) <= 1, "%d BPM: %d ticks in 20 s of music", BPM[k], n - i);
        zero(), c.run = 0, c.drum.on = 0, go(&c, 2);
        CHECK(stops == 1 && !starts, "%d BPM: %d Stops", BPM[k], stops);
    }
    {   /* the arpeggio and a layer of drums come and go under one song: the ticks don't mind */
        air_ctl_t c = base();
        go(&c, 1), zero(), c.run = 1, c.level = 1, c.arp.pat = ARP_UP, c.arp.octs = 1, c.arp.scale = 0xFFF, c.arp.root = 57, c.arp.step_s = 0.125f, c.arp.grid = 4, c.arp.len = 0.5f, c.arp.ring = 0.05f, c.arp.level = 1;
        go(&c, 0.5);
        const int from = n;
        for (int i = 0; i < 30; i++) c.drum.on = i & 1, c.level = i % 3 ? 1 : 0, go(&c, 0.37);
        double w = 0; for (int i = from; i < n; i++) w = fmax(w, fabs(at[i] - at[i - 1] - 60.0 / 120 / 24));
        CHECK(w * 1000 < 0.05 && starts == 1 && !stops, "drums in and out: ticks %.3f ms uneven, %d Starts", w * 1000, starts);
    }
    {   /* switched on in the middle of the music: Start waits for the beat, and nothing begins again */
        air_ctl_t c = base();
        c.clock = 0, c.run = 0, go(&c, 1), c.run = 1, c.drum.on = 1, go(&c, 3.3), zero();
        const float b = air_beat();
        c.clock = 1, go(&c, 2);
        CHECK(air_beat() > b + 3 && starts == 1 && !order, "switched on: beat %f after %f, %d Starts", air_beat(), b, starts); CHECK(uneven(60.0 / 120 / 24) < 0.05, "switched on: %.3f ms uneven", uneven(60.0 / 120 / 24));
        zero(), c.clock = 0, go(&c, 1); CHECK(stops == 1 && !n, "switched off: %d Stops, %d ticks", stops, n);
    }
    for (int late = 0; late < 2; late++) {   /* a box's clock by the small jack, uneven: as many ticks out as in, and its Start */
        air_ctl_t c = base();
        double next = now + 1, tick = next; int in = 0, started = 0; uint32_t jr = 7;
        c.clock = 0, c.run = c.drum.on = 0, go(&c, 1), c.clock = 1, zero();
        const double from = now;
        while (now < from + 60) {
            while (tick <= now) {
                if (!started && in == 96) air_clock(0xFA, (uint32_t)(uint64_t)(tick * 24e6)), started = 1, c.run = 1, c.drum.on = 1;
                air_clock(0xF8, (uint32_t)(uint64_t)(tick * 24e6)), in++;
                if (in == 96) zero();
                next += 60.0 / 133 / 24, jr = jr * 1664525u + 1013904223u, tick = next + (late ? (jr >> 8) / 16777216.0 * 0.004 : 0);
            }
            block(&c);
        }
        int early = 0; while (early < n && at[early] < start_at) early++;      /* (one may slip out just before their Start: whoever listens counts from Start) */
        CHECK(early <= 1, "followed: %d ticks before Start", early);
        n -= early; memmove(at, at + early, (size_t)n * sizeof at[0]);
        CHECK(abs(n - (in - 96)) <= 1, "followed: %d ticks out for %d in", n, in - 96); CHECK(starts == 1 && !order, "followed: %d Starts", starts);
        CHECK(uneven(60.0 / 133 / 24) < (late ? 3.5 : 2.0), "followed: ticks up to %.2f ms uneven", uneven(60.0 / 133 / 24));
        printf("a clock %s, passed on up to %.2f ms uneven\n", late ? "up to 4 ms late" : "on time", uneven(60.0 / 133 / 24));
        for (int k = 0; k < 400; k++) block(&c);
    }
    printf(fails ? "%d FAILED\n" : "ok clock\n", fails);
    return fails != 0;
}
