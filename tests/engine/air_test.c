/* SPDX-License-Identifier: MPL-2.0 */
/* The sound and the pull, on the computer: cc -O2 -DAIR_POOL= -Iapp/dsp -Ibase/include tests/engine/air_test.c app/dsp/air.c -lm */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "air.h"
static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
static air_ctl_t base(void) { air_ctl_t c; memset(&c, 0, sizeof c); c.note = 57; c.level = 1; c.up_s = c.down_s = 0.03f; c.rise_s = 0.05f; c.fall_s = 0.1f; c.vib_hz = 5; c.bright = 0.5f; c.keys = 0.7f; c.echo_s = 0.3f; c.punch = 0.5f; c.size = 0.5f; return c; }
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
    /* as loud from low to high, and as loud as each other: 4 dB over three octaves (the singer rang out by 20), 3 dB between voices */
    { float mid[V_N]; for (int v = 0; v < V_N; v++) for (int w = 0; w < (v == V_SINGER ? 5 : 1); w++) { float lo = 99, hi = -99, sum = 0; int k = 0;
        for (int m = 45; m <= 81; m += 3, k++) { c = base(); air_hush(); c.voice = v; c.vowel = w * 0.25f; c.note = (float)m; c.up_s = c.down_s = 0.01f; run(&c, 40960); float a = 20 * log10f(rms(L + 20480, 20480)); lo = fminf(lo, a), hi = fmaxf(hi, a), sum += a; }
        if (!w) mid[v] = sum / (float)k; CHECK(hi - lo < 4, "voice %d vowel %d: %f dB from its quietest note to its loudest", v, w, hi - lo); printf("voice %d vowel %d: %.1f dB, even within %.1f\n", v, w, sum / k, hi - lo); }
      for (int v = 0; v < V_N; v++) CHECK(fabsf(mid[v] - mid[0]) < 3, "voice %d is %f dB off the sine", v, mid[v] - mid[0]); }
    /* one voice alone: the limiter has nothing to do. The most there can be: it never passes the ceiling */
    for (int v = 0; v < V_N; v++) { c = base(); air_hush(); air_held_back(); c.voice = v; c.echo = 0.15f; c.space = 0.35f; run(&c, 1 << 17); CHECK(air_held_back() > 0.94f, "voice %d alone needs the limiter", v); }
    /* the singer's mouth: any size, breath or voice, about as loud, and as even */
    for (int z = 0; z < 5; z++) for (int w = 0; w < 5; w++) { float lo = 99, hi = -99, sum = 0; int k = 0; for (int m = 45; m <= 81; m += 6, k++) { c = base(); air_hush(); c.voice = V_SINGER; c.size = z * 0.25f; c.whisper = w * 0.25f; c.vowel = 0.4f; c.note = (float)m; c.up_s = c.down_s = 0.01f; run(&c, 40960); float a = 20 * log10f(rms(L + 20480, 20480)); lo = fminf(lo, a), hi = fmaxf(hi, a), sum += a; }
        CHECK(hi - lo < 5 && fabsf(sum / k + 14) < 4, "singer size %d whisper %d: %f dB, even within %f", z, w, sum / k, hi - lo); printf("mouth size %d whisper %d: %.1f dB, even within %.1f\n", z, w, sum / k, hi - lo); }
    /* the freeze: with SPACE off or on it catches the sound, about as loud as it was; holds it a minute, no louder, no quieter; no click; lets go */
    for (int v = 0; v < V_N; v++) for (int sp = 0; sp < 2; sp++) { c = base(); air_hush(); c.voice = v; c.choir = 1; c.keys = 0.96f; c.space = sp * 0.75f; for (int k = 0; k < 4; k++) c.held[k] = 0x100u | (uint32_t)(52 + 4 * k); c.rise_s = 0.1f; c.fall_s = 0.4f;
        run(&c, 1 << 17); float a = rms(L + 65536, 65536), j0 = jump(L + 65536, 65536); c.freeze = 1; run(&c, 1 << 15); c.level = 0; run(&c, 1 << 17); run(&c, 1 << 17); float f1 = rms(L, 1 << 17); CHECK(jump(L, 1 << 17) < 2 * j0 + 0.01f, "the freeze clicks, voice %d", v);
        for (int s = 0; s < 20; s++) run(&c, 1 << 17); float f2 = rms(L, 1 << 17); CHECK(20 * log10f(f1 / a) > -9 && 20 * log10f(f1 / a) < 3 && fabsf(20 * log10f(f2 / f1)) < 1.5f, "the freeze, voice %d space %d: %f dB, then %f", v, sp, 20 * log10f(f1 / a), 20 * log10f(f2 / f1));
        c.freeze = 0; c.space = 0.35f; for (int s = 0; s < 4; s++) run(&c, 1 << 17); CHECK(rms(L, 1 << 17) < 0.004f, "the freeze doesn't let go: %f", rms(L, 1 << 17)); printf("freeze voice %d space %d: %.1f dB, a minute later %.1f\n", v, sp, 20 * log10f(f1 / a), 20 * log10f(f2 / a)); }
    /* CHOIR, with every voice: silent until the hand breathes, then all four notes; no click in the swell, nor as one chord melts into another;
     * gone within the fade; and the limiter hardly needed */
    for (int v = 0; v < V_N; v++) { static const uint32_t A[4] = {57, 64, 67, 72}, B[4] = {55, 62, 65, 74}; c = base(); air_hush(); c.voice = v; c.choir = 1; c.punch = 0.5f; c.keys = 0.96f; c.level = 0; c.rise_s = 0.3f; c.fall_s = 0.5f; c.up_s = c.down_s = 0.2f; c.note = 57; c.space = 0.35f;
        for (int k = 0; k < 4; k++) c.held[k] = 0x100u | A[k];
        run(&c, 1 << 17); run(&c, 1 << 15); CHECK(rms(L, 1 << 15) < 1e-4f, "choir voice %d sounds with no hand", v);
        air_held_back(); c.level = 1; run(&c, 1 << 16); float a = rms(L + 32768, 32768), steady = jump(L + 32768, 32768), in = jump(L, 32768); CHECK(a > 0.1f && in < 1.3f * steady + 0.01f, "choir voice %d: rms %f, a click of %f in the swell (%f steady)", v, a, in, steady);
        { float g = 0; for (int k = 0; k < 4; k++) { double re = 0, im = 0, w = 2 * M_PI * 440 * pow(2, ((int)A[k] - 69) / 12.0) / AIR_SR; for (int i = 0; i < 32768; i++) re += L[32768 + i] * cos(w * i), im += L[32768 + i] * sin(w * i); g = (float)(2 * sqrt(re * re + im * im) / 32768); CHECK(g > 0.01f, "choir voice %d: note %d is missing (%f)", v, (int)A[k], g); } }
        for (int k = 0; k < 4; k++) c.held[k] = 0x100u | B[k];
        run(&c, 1 << 16); CHECK(jump(L, 1 << 16) < 1.6f * steady + 0.02f, "choir voice %d clicks between chords: %f after %f", v, jump(L, 1 << 16), steady); CHECK(air_held_back() > 0.7f, "choir voice %d leans on the limiter", v);
        c.space = 0; c.level = 0; run(&c, 1 << 17); CHECK(rms(L + 98304, 32768) < 2e-3f, "choir voice %d doesn't fade", v); printf("choir voice %d: %.1f dB\n", v, 20 * log10f(a)); }
    /* the drums: every hit where it should be, to the sample; turned; let in one by one; each about as loud in every kit */
    { static float X[1 << 18]; for (int kit = 0; kit < 3; kit++) for (int d = 0; d < 4; d++) for (int sw = 0; sw < 2; sw++) {
        c = base(); c.level = 0; c.punch = 0; air_hush(); run(&c, 1 << 14); c.drum.on = 1; c.drum.kit = kit; c.drum.step_s = 0.125f; c.drum.level = 0.8f; c.drum.key = 57; c.drum.swing = sw * 0.2f; for (int k = 0; k < 4; k++) c.drum.steps[k] = 16, c.drum.hits[k] = 5; c.drum.turn[d] = 3; c.drum.mask = 1u << d;
        for (int t = 0; t + 256 <= 1 << 18; t += 256) air_render(X + t, R, 256, &c); float pk = 0; for (int i = 0; i < 1 << 18; i++) pk = fmaxf(pk, fabsf(X[i])); CHECK(pk > 0.12f && pk < 0.891f, "drum %d kit %d peaks at %f", d, kit, pk);
        int n = 0, bad_ = 0; for (int st = 0; st < 44; st++) { int hit = air_euclid((uint32_t)(st + 16 - 3) % 16u, 16, 5); float at = 0.125f * AIR_SR * ((float)st + (st & 1 ? c.drum.swing : 0)) + 32; int a = (int)at; float before = 0, after = 0; for (int i = 1; i <= 24; i++) before = fmaxf(before, a - i >= 0 ? fabsf(X[a - i] - (a - i - 1 >= 0 ? X[a - i - 1] : 0)) : 0); for (int i = 0; i < 24; i++) after = fmaxf(after, fabsf(X[a + i] - (a + i > 0 ? X[a + i - 1] : 0))); int on = after > 3 * before + 0.004f; n += on; bad_ += on != hit; }
        CHECK(!bad_, "drum %d kit %d swing %d: %d steps wrong", d, kit, sw, bad_); if (!sw) printf("drum %d kit %d: peak %.2f\n", d, kit, pk); }
      /* let in none: silence. With the arpeggio: together on the beat, whenever the hand comes in; five minutes on, still */
      c.drum.mask = 0; run(&c, 1 << 17); run(&c, 1 << 15); CHECK(rms(L, 1 << 15) < 1e-4f, "drums let in by nobody play"); c.drum.on = 0; run(&c, 1 << 12); c.drum.on = 1; c.drum.mask = 1; c.drum.hits[0] = 4; c.drum.turn[0] = 0; c.drum.swing = 0; c.drum.step_s = 0.11f;
      c.arp.pat = ARP_UP; c.arp.chord = CH_TRIAD; c.arp.octs = 2; c.arp.scale = AIR_SCALE[3]; c.arp.key = 9; c.arp.root = 57; c.arp.step_s = 0.11f; c.arp.grid = 4; c.arp.len = 0.5f; c.arp.ring = 0.02f; c.arp.level = 1; c.rise_s = 0;
      for (int lap = 0; lap < 2; lap++) { c.level = 0; for (int t = 0; t < 70; t++) run(&c, 256); c.level = 1; uint32_t was = air_drum_step(), hw = air_arp_hits(); int apart = 0, seen = 0; for (int t = 0; t < 9000; t++) { air_render(L, R, 32, &c); int a = air_drum_step() != was, b = air_arp_hits() != hw; was = air_drum_step(), hw = air_arp_hits(); if (t > 1500 && (a || b)) seen++, apart += a != b; } CHECK(seen > 30 && apart <= seen / 8, "drums and arpeggio apart %d times of %d", apart, seen); for (int t = 0; !lap && t < 100; t++) run(&c, 1 << 17); }
      /* DUCK: the rest dips under the kick, with no click; and all of it at once passes no ceiling */
      c = base(); air_hush(); c.voice = V_SINE; c.space = 0; run(&c, 1 << 15); float full = rms(L, 1 << 15); c.drum.on = 1; c.drum.step_s = 0.125f; c.drum.level = 0; c.drum.duck = 1; c.drum.mask = 1; c.drum.steps[0] = 16; c.drum.hits[0] = 4; run(&c, 1 << 16); float lo = 9; for (int i = 22050; i < 60000; i += 512) lo = fminf(lo, rms(L + i, 512)); CHECK(lo < 0.45f * full, "DUCK goes from %f to %f", full, lo); CHECK(jump(L, 1 << 16) < 0.06f, "DUCK clicks: %f", jump(L, 1 << 16));
      c = base(); c.voice = V_STRINGS; c.choir = 1; c.keys = 0.96f; c.bright = c.echo = c.space = 1; for (int k = 0; k < 4; k++) c.held[k] = 0x100u | (uint32_t)(48 + 4 * k), c.drum.steps[k] = 16, c.drum.hits[k] = 16; c.drum.on = 1; c.drum.step_s = 0.06f; c.drum.level = c.drum.send = 1; c.drum.key = 57; c.drum.mask = 15; for (int s = 0; s < 6; s++) { run(&c, 1 << 17); float p = 0; for (int i = 0; i < 1 << 17; i++) p = fmaxf(p, fabsf(L[i])); CHECK(!bad(L, 1 << 17) && p <= 0.8901f, "drums and all: %f", p); } }
    /* SHAKE: at 0 the plain pattern to the sample, whatever was thrown; the same throw twice the same; more and more of it changed as it rises; kept, it
     * is what 0 plays; the first step always there; in time: each roll divides its step */
    { float *P0 = mmap(0, sizeof(float) << 19, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0), *P1 = P0 + (1 << 18), part[6], lvl = 1; int n = 0; fflush(stdout);
      #define SHK(out, sd, wl, wh) do { c.shake.seed = sd; c.shake.wild = wl; c.shake.what = wh; c.level = lvl; c.drum.on = 1; if (!fork()) { for (int t = 0; t + 256 <= 1 << 18; t += 256) air_render(out + t, R, 256, &c); _exit(0); } wait(0); } while (0)
      #define APART(a, b) ({ double d_ = 0, e_ = 1e-9; for (int i = 0; i < 1 << 18; i++) d_ += fabs(a[i] - b[i]), e_ += fabs(a[i]); (float)(d_ / e_); })
      c = base(); c.voice = V_GLASS; c.rise_s = 0; c.punch = 0; c.arp.pat = ARP_UP; c.arp.chord = CH_SEVENTH; c.arp.octs = 2; c.arp.scale = AIR_SCALE[3]; c.arp.key = 9; c.arp.root = 57; c.arp.step_s = 0.125f; c.arp.grid = 4; c.arp.len = 0.5f; c.arp.ring = 0.05f; c.arp.level = 0.5f; c.drum.step_s = 0.125f; c.drum.level = 0; c.drum.key = 57; c.drum.mask = 15; for (int k = 0; k < 4; k++) c.drum.steps[k] = 16, c.drum.hits[k] = 4 + k;
      c.level = 0; run(&c, 1 << 17); air_hush(); run(&c, 256);
      SHK(P0, 1, 0, 0); SHK(P1, 77, 0, 0); CHECK(APART(P0, P1) == 0, "WILD at 0 isn't the plain pattern: %f", APART(P0, P1));
      for (int w = 0; w <= 5; w++) { SHK(P1, 5, w * 0.2f, 0); part[n++] = APART(P0, P1); } for (int i = 1; i < 6; i++) CHECK(part[i] > 0.02f && part[i] > part[i - 1] * 0.7f, "WILD %d changes %f, after %f", i, part[i], part[i - 1]);
      SHK(P0, 5, 0.7f, 0); SHK(P1, 5, 0.7f, 0); CHECK(APART(P0, P1) == 0, "the same throw sounds different"); uint32_t kp[16]; for (uint32_t i = 0; i < 16; i++) kp[i] = air_keep(&c, i); memcpy(c.shake.kept, kp, sizeof kp); SHK(P1, 9, 0, 0); CHECK(APART(P0, P1) < 1e-3f, "what was kept isn't what 0 plays: %f", APART(P0, P1)); memset(c.shake.kept, 0, sizeof c.shake.kept);
      SHK(P0, 5, 0, 0); SHK(P1, 5, 1, 2); CHECK(APART(P0, P1) == 0, "DRUMS only moves the arpeggio"); c.drum.level = 0.8f; lvl = 0; SHK(P0, 5, 0, 0); SHK(P1, 5, 1, 0); CHECK(APART(P0, P1) > 0.05f, "the drums aren't shaken");
      int rests = 0, rolls = 0, octs = 0, ghosts = 0; for (uint32_t sd = 1; sd < 100; sd++) { c.shake.seed = sd; c.shake.wild = 1; CHECK(!air_dice(&c, 0, 0).rest, "throw %u loses the one", sd); for (uint32_t i = 0; i < 16; i++) { air_dice_t d = air_dice(&c, i, 0); rests += d.rest, rolls += d.reps > 1, octs += d.oct != 0, ghosts += air_dice(&c, i, 3).ghost; } } printf("shake at full: %.0f%% rests, %.0f%% rolls, %.0f%% octaves, %.0f%% ghosts\n", rests / 15.84, rolls / 15.84, octs / 15.84, ghosts / 15.84); CHECK(rests > 200 && rests < 700 && rolls > 300 && octs > 200 && ghosts > 300, "the dice: %d %d %d %d", rests, rolls, octs, ghosts); }
    /* TURING: locked, its loop comes round the same; let go, it changes; always notes of the chord */
    { int seq[96], n = 0; c = base(); air_hush(); c.level = 0; run(&c, 1 << 14); c.level = 1; c.rise_s = 0; c.arp.pat = ARP_TURING; c.arp.loop = 7; c.arp.chord = CH_RUN; c.arp.octs = 2; c.arp.scale = AIR_SCALE[3]; c.arp.key = 9; c.arp.root = 57; c.arp.step_s = 0.05f; c.arp.len = 0.5f; c.arp.ring = 0.02f; c.arp.level = 1;
      for (int part = 0; part < 2; part++) { c.arp.change = (float)part; uint32_t h = air_arp_hits(); n = 0; for (int t = 0; t < 40000 && n < 96; t++) { air_render(L, R, 32, &c); if (air_arp_hits() != h) h = air_arp_hits(), seq[n++] = (int)(air_arp_now() + 0.5f); } int same = 0, kinds = 0; for (int i = 14; i + 7 < n; i++) same += seq[i] == seq[i + 7]; for (int i = 14; i < 21; i++) { int f = 1; for (int j = 14; j < i; j++) f &= seq[j] != seq[i]; kinds += f; } for (int i = 0; i < n; i++) CHECK(AIR_SCALE[3] >> ((seq[i] - 9) % 12) & 1, "TURING plays %d", seq[i]);
        CHECK(part ? same < 60 : same == n - 21 && kinds >= 3, "TURING %s: %d of %d the same a loop later, %d notes", part ? "wild" : "locked", same, n - 21, kinds); } }
    /* everything at once stays finite and under 1, then dies away */
    c = base(); c.voice = V_STRINGS; c.bright = c.drive = c.echo = c.space = c.shimmer = 1; for (int k = 0; k < 4; k++) c.held[k] = 0x100u | (uint32_t)(48 + 4 * k);
    for (int s = 0; s < 14; s++) run(&c, 1 << 17); { float p = 0; for (int i = 0; i < 1 << 17; i++) p = fmaxf(p, fabsf(L[i])); CHECK(!bad(L, 1 << 17) && p <= 0.8901f, "all on: %f", p); }
    c.level = 0; memset(c.held, 0, sizeof c.held); for (int s = 0; s < 10; s++) run(&c, 1 << 17); CHECK(rms(L, 1 << 17) < 0.02f, "a tail that doesn't die: %f", rms(L, 1 << 17));
    /* glide: a sine moved an octave has no click; the pitch gets there */
    c = base(); air_hush(); run(&c, 32768); { float a = jump(L + 16384, 16384); c.note = 69; run(&c, 32768); CHECK(jump(L, 32768) < 2.6f * a, "a click in the glide: %f after %f", jump(L, 32768), a); CHECK(fabsf(air_note_now() - 69) < 0.05f, "glide ends at %f", air_note_now()); }
    /* the pull: free leaves it; every pull below 1 moves without a jump, forwards only, and rests on the notes; 1 stands on scale notes */
    for (int s = 1; s < SCALE_N - 1; s++) for (int q = 0; q <= 10; q++) {
        float pull = q / 10.0f; on = -1; last = -1;
        for (float x = 36; x < 84; x += 0.01f) { float y = air_pull(x, AIR_SCALE[s], 2, pull, &on); CHECK(fabsf(y - x) < 7.1f, "scale %d pull %.1f: %f -> %f", s, pull, x, y); if (last >= 0) { CHECK(y >= last - 1e-3f, "scale %d pull %.1f goes back at %f", s, pull, x); if (pull <= 0.5f) CHECK(y - last < 0.08f, "scale %d pull %.1f jumps %f at %f", s, pull, y - last, x); } last = y;
            if (q == 10) CHECK(y == floorf(y) && (AIR_SCALE[s] >> (((int)y - 2) % 12) & 1), "scale %d: %f is no note of it", s, y); if (q == 0) CHECK(y == x, "free moved"); } }
    on = -1; { int flips = 0; float was = air_pull(60.5f, 0xFFF, 0, 1, &on); srand(1); for (int i = 0; i < 3000; i++) { float y = air_pull(60.5f + 0.2f * ((float)rand() / RAND_MAX - 0.5f) * 2, 0xFFF, 0, 1, &on); flips += y != was; was = y; } CHECK(flips <= 1, "held on the edge of two notes it flickers %d times", flips); }
    /* the arpeggio: steps where they should be, to the sample; notes of the scale; each pattern's order; silent and stopped with the hand gone */
    { static const int WANT[ARP_N][8] = {{0}, {57, 60, 64, 69, 72, 76, 57, 60}, {76, 72, 69, 64, 60, 57, 76, 72}, {57, 60, 64, 69, 72, 76, 72, 69}, {57, 76, 60, 72, 64, 76, 69, 72}};
      for (int p = 1; p < ARP_N; p++) for (int sw = 0; sw < 2; sw++) {
        int got[16], g = 0, t = 0; float was = -1; c = base(); air_hush(); c.voice = V_SINE; c.level = 0; run(&c, 1 << 15); c.level = 1; c.rise_s = 0; c.space = c.echo = 0;
        c.arp.pat = p; c.arp.octs = 2; c.arp.scale = AIR_SCALE[3]; c.arp.key = 9; c.arp.root = c.note = 57; c.arp.step_s = 0.125f; c.arp.swing = sw * 0.3f; c.arp.len = 0.4f; c.arp.ring = 0.02f; c.arp.level = 1;
        static float X[1 << 17]; for (t = 0; t + 64 <= 1 << 16; t += 64) { air_render(X + t, R, 64, &c); if (air_arp_now() != was && g < 8) got[g++] = (int)(was = air_arp_now()); }
        for (int i = 0; i < 8 && p <= ARP_PICK; i++) CHECK(i < g && got[i] == WANT[p][i], "pattern %d step %d: %d for %d", p, i, i < g ? got[i] : -1, WANT[p][i]);
        for (int i = 0; i < g; i++) CHECK(AIR_SCALE[3] >> ((got[i] - 9) % 12) & 1, "pattern %d plays %d", p, got[i]);
        /* onsets: silence, then sound */
        int on[16], k = 0; for (int i = 500; i < 1 << 16 && k < 8; i++) { int quiet = 1; for (int j = i - 450; j < i && quiet; j++) quiet = fabsf(X[j]) < 3e-3f; if (quiet && fabsf(X[i]) >= 3e-3f) on[k++] = i; }
        for (int i = 2; i < k; i++) { float w = 0.125f * AIR_SR * (sw ? (i & 1 ? 0.7f : 1.3f) : 1); CHECK(fabsf((float)(on[i] - on[i - 1]) - w) < 60, "pattern %d swing %d step %d: %d samples for %f", p, sw, i, on[i] - on[i - 1], w); } CHECK(k >= 7, "pattern %d: %d onsets", p, k);
        float m = 0; for (int i = 0; i < 1 << 16; i++) m = fmaxf(m, fabsf(X[i])); CHECK(m <= 1 && m > 0.1f && jump(X, 1 << 16) < 0.12f, "pattern %d: peak %f jump %f", p, m, jump(X, 1 << 16));
        c.level = 0; run(&c, 1 << 16); run(&c, 1 << 15); CHECK(air_arp_now() == 0 && rms(L, 1 << 15) < 1e-3f, "it plays on: %f", rms(L, 1 << 15)); } }
    /* every chord on every scale and key note stays in the scale and climbs; with no scale it follows the hand between the notes */
    for (int s = 2; s < SCALE_N - 1; s++) for (int ch = 0; ch < CH_N; ch++) { float was = 0; int k = 0; c = base(); air_hush(); c.level = 0; run(&c, 1 << 14); c.level = 1; c.rise_s = 0; c.arp.pat = ARP_UP; c.arp.chord = ch; c.arp.octs = 1; c.arp.scale = AIR_SCALE[s]; c.arp.key = 2; c.arp.root = 50; c.arp.step_s = 0.02f; c.arp.len = 1; c.arp.ring = 0.02f; c.arp.level = 1;
        for (int t = 0; t < 40; t++) { run(&c, 128); float a = air_arp_now(); if (a != was) { if (k && k < (ch == CH_RUN ? 5 : ch == CH_OCTAVES ? 2 : 3)) CHECK(a > was, "scale %d chord %d goes down", s, ch); was = a; k++; if (ch != CH_FIFTHS && ch != CH_OCTAVES) CHECK(AIR_SCALE[s] >> (((int)a - 2) % 12) & 1, "scale %d chord %d: %f", s, ch, a); } } }
    c = base(); air_hush(); c.voice = V_SINE; c.level = 0; run(&c, 1 << 14); c.level = 1; c.arp.pat = ARP_UP; c.arp.octs = 1; c.arp.chord = CH_OCTAVES; c.arp.root = 57.4f; c.arp.step_s = 4; c.arp.len = 1; c.arp.ring = 0.1f; c.arp.level = 1; run(&c, 1 << 16); { float f = freq(L + 32768, 32768), w = 440 * powf(2, (57.4f - 69) / 12); CHECK(fabsf(1200 * log2f(f / w)) < 3, "free: %f for %f", f, w); c.arp.root = 58.1f; run(&c, 1 << 15); f = freq(L + 8192, 16384); w = 440 * powf(2, (58.1f - 69) / 12); CHECK(fabsf(1200 * log2f(f / w)) < 3, "free, moved: %f for %f", f, w); }
    /* a rhythm: 3 of 8 is x..x..x. */
    { char b[9] = {0}; for (int i = 0; i < 8; i++) b[i] = air_euclid((uint32_t)i, 8, 3) ? 'x' : '.'; CHECK(!strcmp(b, "x..x..x.") || !strcmp(b, "x..x.x.."), "3 of 8: %s", b); }
    /* a computer's clock, each tick up to 3 ms late, read once a block of 256 (as AE FM1's test) */
    for (int swing = 0; swing < 2; swing++) { double now = 1, next = 1, tick = 1, worst = 0, first = 0; uint32_t jr = 7; int n = 0, lastn = -1; double at[700]; float was = 0; c = base(); air_hush(); c.level = 0; run(&c, 1 << 15); c.level = 1; c.rise_s = 0; c.arp.pat = ARP_UP; c.arp.octs = 1; c.arp.scale = 0xFFF; c.arp.root = 57; c.arp.step_s = 0.5f; c.arp.grid = 4; c.arp.swing = swing * 0.3f; c.arp.len = 0.5f; c.arp.ring = 0.02f; c.arp.level = 1;
      c.level = 0; air_clock(0xFA, 0); for (int b = 0; now < 62; b++) { while (tick <= now) { air_clock(0xF8, (uint32_t)(uint64_t)(tick * 24e6)); next += 60.0 / 140 / 24; jr = jr * 1664525u + 1013904223u; tick = next + (jr >> 8) / 16777216.0 * 0.003; }
          if (now > 3) c.level = 1; for (int k = 0; k < 4; k++) { air_render(L, R, 64, &c); if (air_arp_now() != was) { was = air_arp_now(); if (n < 700) at[n++] = now + k * 64 / AIR_SR; } } now += 256 / AIR_SR; (void)b; (void)lastn; }
      CHECK(fabsf(air_clock_bpm() - 140) < 1.5f, "140 BPM read as %f", air_clock_bpm()); CHECK(abs(n - 551) <= 3, "59 s of quarter beats: %d", n);
      const double s4 = 60.0 / 140 / 4; for (int i = 9; i < n; i++) { double d = at[i] - at[i - 1] - s4, e = swing ? s4 * 0.3 : 0; d = fabs(fabs(d) - e); if (d > worst) worst = d; } CHECK(worst < 0.005, "swing %d: steps up to %.1f ms uneven", swing, worst * 1000);
      first = fmod((at[n - (((n - 1) & 1) ? 2 : 1)] - 1) / s4 + 0.5, 1) - 0.5; if (!swing) CHECK(fabs(first) < 0.12, "%.1f ms off the clock's grid at the end", first * s4 * 1000);
      for (int k = 0; k < 400; k++) run(&c, 256); CHECK(air_clock_bpm() == 0, "the clock is gone, still followed"); was = air_arp_now(); run(&c, (int)(0.8f * AIR_SR)); CHECK(air_arp_now() != was, "it goes on at its own tempo"); }
    printf(fails ? "%d FAILED\n" : "ok engine\n", fails);
    return fails != 0;
}
