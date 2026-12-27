/* SPDX-License-Identifier: MPL-2.0 */
/* The sound and the pull, on the computer: cc -O2 -DAIR_POOL= -Iapp/dsp -Ibase/include tests/engine/air_test.c app/dsp/air.c -lm */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "air.h"
static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
static air_ctl_t base(void) { air_ctl_t c; memset(&c, 0, sizeof c); c.note = 57; c.level = 1; c.up_s = c.down_s = 0.03f; c.rise_s = 0.05f; c.fall_s = 0.1f; c.vib_hz = 5; c.bright = 0.5f; c.keys = 0.7f; c.echo_s = 0.3f; return c; }
static float L[1 << 17], R[1 << 17];
static void run(air_ctl_t *c, int n) { for (int i = 0; i + 128 <= n; i += 128) air_render(L + i, R + i, 128, c); }
static float freq(const float *x, int n) { int k = 0, a = -1, b = 0; for (int i = 1; i < n; i++) if (x[i - 1] < 0 && x[i] >= 0) { if (a < 0) a = i; b = i; k++; } return k > 1 ? AIR_SR * (float)(k - 1) / (float)(b - a) : 0; }
static int bad(const float *x, int n) { for (int i = 0; i < n; i++) if (!isfinite(x[i])) return 1; return 0; }
static float rms(const float *x, int n) { double s = 0; for (int i = 0; i < n; i++) s += (double)x[i] * x[i]; return (float)sqrt(s / n); }
static float jump(const float *x, int n) { float m = 0; for (int i = 1; i < n; i++) if (fabsf(x[i] - x[i - 1]) > m) m = fabsf(x[i] - x[i - 1]); return m; }
int main(void)
{
    air_ctl_t c = base();
    float on = -1, last;
    /* in tune, low to high */
    for (int n = 36; n <= 96; n += 12) { c.note = (float)n; run(&c, 88064); float f = freq(L + 44032, 44032), w = 440 * powf(2, (n - 69) / 12.0f); CHECK(fabsf(1200 * log2f(f / w)) < 2, "note %d: %f Hz for %f", n, f, w); }
    /* every voice: heard, never over full, no step at a block's edge */
    for (int v = 0; v < V_N; v++) for (int m = 0; m < 3; m++) {
        c = base(); c.voice = v; c.bright = m * 0.5f; c.vowel = m * 0.5f; c.note = 45 + 12 * m; run(&c, 65536);
        float a = rms(L + 32768, 32768), p = 0; for (int i = 0; i < 65536; i++) p = fmaxf(p, fmaxf(fabsf(L[i]), fabsf(R[i])));
        CHECK(a > 0.05f && a < 0.6f && p <= 1.0001f && isfinite(a), "voice %d at %d: rms %f peak %f", v, m, a, p);
        printf("voice %d bright %.1f: %.1f dB\n", v, c.bright, 20 * log10f(a)); }
    /* everything at once stays finite and under 1, then dies away */
    c = base(); c.voice = V_STRINGS; c.bright = c.drive = c.echo = c.space = c.shimmer = 1; for (int k = 0; k < 4; k++) c.held[k] = 0x100u | (uint32_t)(48 + 4 * k);
    for (int s = 0; s < 14; s++) run(&c, 1 << 17); { float p = 0; for (int i = 0; i < 1 << 17; i++) p = fmaxf(p, fabsf(L[i])); CHECK(!bad(L, 1 << 17) && p <= 1.0001f, "all on: %f", p); }
    c.level = 0; memset(c.held, 0, sizeof c.held); for (int s = 0; s < 10; s++) run(&c, 1 << 17); CHECK(rms(L, 1 << 17) < 0.02f, "a tail that doesn't die: %f", rms(L, 1 << 17));
    /* glide: a sine moved an octave has no click; the pitch gets there */
    c = base(); air_hush(); run(&c, 32768); { float a = jump(L + 16384, 16384); c.note = 69; run(&c, 32768); CHECK(jump(L, 32768) < 2.6f * a, "a click in the glide: %f after %f", jump(L, 32768), a); CHECK(fabsf(air_note_now() - 69) < 0.05f, "glide ends at %f", air_note_now()); }
    /* the pull: free leaves it; every pull below 1 moves without a jump, forwards only, and rests on the notes; 1 stands on scale notes */
    for (int s = 1; s < SCALE_N - 1; s++) for (int q = 0; q <= 10; q++) {
        float pull = q / 10.0f; on = -1; last = -1;
        for (float x = 36; x < 84; x += 0.01f) { float y = air_pull(x, AIR_SCALE[s], 2, pull, &on); CHECK(fabsf(y - x) < 7.1f, "scale %d pull %.1f: %f -> %f", s, pull, x, y); if (last >= 0) { CHECK(y >= last - 1e-3f, "scale %d pull %.1f goes back at %f", s, pull, x); if (pull <= 0.5f) CHECK(y - last < 0.08f, "scale %d pull %.1f jumps %f at %f", s, pull, y - last, x); } last = y;
            if (q == 10) CHECK(y == floorf(y) && (AIR_SCALE[s] >> (((int)y - 2) % 12) & 1), "scale %d: %f is no note of it", s, y); if (q == 0) CHECK(y == x, "free moved"); } }
    on = -1; { int flips = 0; float was = air_pull(60.5f, 0xFFF, 0, 1, &on); srand(1); for (int i = 0; i < 3000; i++) { float y = air_pull(60.5f + 0.2f * ((float)rand() / RAND_MAX - 0.5f) * 2, 0xFFF, 0, 1, &on); flips += y != was; was = y; } CHECK(flips <= 1, "held on the edge of two notes it flickers %d times", flips); }
    printf(fails ? "%d FAILED\n" : "ok engine\n", fails);
    return fails != 0;
}
