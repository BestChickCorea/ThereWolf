/* SPDX-License-Identifier: MPL-2.0 */
/* ThereWolf's sound: one air voice that glides, four key voices, echo, and a space with shimmer. No platform here: tests/engine runs it on
 * the computer. The main loop writes air_ctl; the render reads it once a block. */
#pragma once
#include <stdint.h>
#define AIR_SR 44117.6f
#define AIR_KEYS 4
enum { V_SINE, V_VALVE, V_STRINGS, V_SINGER, V_GLASS, V_REED, V_N };
typedef struct {
    float note, level;                   /* the air voice: where it is going (MIDI note, fractions too) and how loud, 0..1 */
    float up_s, down_s, rise_s, fall_s;  /* glide and swell, seconds */
    float vib_st, vib_hz, bend;          /* semitones */
    float bright, vowel, drive;          /* 0..1 */
    float echo, echo_s, space, shimmer, keys;
    int32_t voice;
    uint32_t held[AIR_KEYS];             /* a key voice: its MIDI note | 0x100 while held */
} air_ctl_t;
void air_init(void);
void air_render(float *l, float *r, uint32_t n, const air_ctl_t *c);
void air_hush(void);
float air_note_now(void);                /* the air voice's pitch as it sounds (vibrato left out) */

/* scales and the pull towards them */
#define SCALE_FREE 0
#define SCALE_N 18                       /* CHROMATIC .. ; the last follows the keys held */
extern const uint16_t AIR_SCALE[SCALE_N];
/* note x drawn to the scale (bit k: k semitones above the key): pull 0 leaves it, 1 holds it on a note, between them it leans, with
 * no jump anywhere below 1. *on: the note it is held on, for the stickiness at 1 */
float air_pull(float x, uint32_t scale, int32_t key, float pull, float *on);
