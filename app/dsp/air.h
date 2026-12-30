/* SPDX-License-Identifier: MPL-2.0 */
/* ThereWolf's sound: one air voice that glides, four key voices, echo, and a space with shimmer. No platform here: tests/engine runs it on
 * the computer. The main loop writes air_ctl; the render reads it once a block. */
#pragma once
#include <stdint.h>
#define AIR_SR 44117.6f
#define AIR_KEYS 4
#define AIR_ARP 6                        /* the arpeggio's own voices: notes ring over each other. It uses four; STRUM, in its place, all six */
#define ARP_V 4
enum { V_SINE, V_VALVE, V_STRINGS, V_SINGER, V_GLASS, V_REED, V_PAINTED, V_BELLS, V_PLUCK, V_ANALOG, V_WAVES, V_FM, V_ORGAN, V_SCAN, V_SWARM, V_WIND, V_N };
/* two controls are each voice's own: `vowel` and `size`.
 *            vowel                                   size
 * SINGER     A E I O U                               a child .. a giant
 * PAINTED    which wave                              -
 * BELLS      wood, glass, bell, gong                 -
 * PLUCK      how damped                              -
 * ANALOG     sync, swept                             the sub oscillator
 * WAVES      which of the eight in a table           which of the eight tables
 * FM         the modulator's ratio                   its feedback
 * ORGAN      the drawbars                            the rotor: still, slow, fast
 * SCANNED    how hard the string is stirred          how tight it is
 * SWARM      how far its saws spread                 an octave under and one over
 * WIND       from a gust to a whistle                a pure tone in it */
#define V_STRUCK(v) ((v) == V_BELLS || (v) == V_PLUCK)     /* these are struck, and die away: at each new note. BELLS: `vowel` is what they are made of; PLUCK: how damped */
enum { TWO_HAND, TWO_ARP, TWO_KEYS };
#define AIR_WAVES 4                      /* the painted voice's waves: `vowel` moves through them, 0 the first .. 1 the last */
#define AIR_PTS 64
typedef struct {
    float note, level;                   /* the air voice: where it is going (MIDI note, fractions too) and how loud, 0..1 */
    float up_s, down_s, rise_s, fall_s;  /* glide and swell, seconds */
    float vib_st, vib_hz, bend;          /* semitones */
    float bright, vowel, drive;          /* 0..1 */
    float size, whisper, blend;          /* (PAINTED: whisper is TOGETHER, how much of the other three waves sounds along; blend, in a choir, gives each note a wave of its own) the singer's: 0 small, 0.5 as sung, 1 a giant; from voice to breath; how differently the keys' four sing */
    float echo, echo_s, space, shimmer, keys;
    float punch;                         /* the glue: 0 none, 0.5 gentle, 1 hard */
    float hand;                          /* how loud what you play is beside the music and the drums: 1 as it is brought to */
    int32_t raw;                         /* (the tests' own: every voice as it is, nothing brought to one loudness) */
    int32_t freeze;                      /* the space holds what it has just heard, for as long as this is on */
    int32_t choir;                       /* the keys' voices are the choir: `level` is their breath, and they glide */
    int32_t voice;
    struct {                             /* TWO SOUNDS: a second voice, + 1 (0: none), and whose: along with the hand's own, or the arpeggio's or the keys' in its place */
        int32_t voice, to, keys;         /* keys: the hand plays by the keys, so what goes along with it goes along with them */
        float level, bright;
    } two;
    struct {                             /* the arpeggio: a chord of the scale on the air's note, a step at a time (0: off) */
        int32_t pat, chord, octs, key;
        int32_t steps, hits, grid;       /* the rhythm: hits spread over steps (0: every step). grid: steps a beat, to keep with a clock; 0 leaves it */
        uint32_t scale;                  /* 0 free, 0xFFF chromatic: then the chord is a major one, and moves with the air between the notes */
        float root, step_s, swing, len, ring, level, lead, accent, change;   /* change: how often TURING rewrites a step, 0..1; loop: its length */
        int32_t n;                       /* a song's chord in place of `chord`: how many notes (0: none), and each above the root */
        float tone[5];
        int32_t loop;                    /* lead: how much of the gliding voice stays */
    } arp;
    struct {                             /* the drums, on sixteenths: kick, snare, hat, tuned */
        int32_t on, kit, hits[4], steps[4], turn[4];
        uint32_t pat[4];                 /* a genre's groove, a bit a step, in place of hits spread evenly; 0: none */
        uint32_t mask;                   /* a bit a drum: let in */
        float level, duck, send, swing, key, step_s;     /* duck: how far the rest dips under the kick; send: into the space; key: the tuned one's note; step_s: a sixteenth */
    } drum;
    struct {                             /* SHAKE: a throw of dice for each of 16 steps, and how much of it is heard */
        uint32_t seed;
        float wild;                      /* 0 the plain pattern .. 1 all of it */
        int32_t what;                    /* 0 both, 1 the arpeggio, 2 the drums */
        uint32_t kept[16];               /* what was kept, a step each: its seed | its wildness (0..255) << 16; 0 plain */
    } shake;
    uint8_t run, clock;                  /* the music goes (drums, a track); our clock goes out, so all keeps to one grid */
    int32_t strum;                       /* STRUM is on: air_pluck's notes, and the hand's voice as an arpeggio's `lead` */
    float pluck;                         /* how loud they are now, 0..1 */
    struct {                             /* a track's layers (app/track.inc): the keys' voices are its bass (the first) and its pad, and the arpeggio plays with no hand there */
        int32_t on, pad, bass, arpv, tune;       /* whose voice each has, + 1; 0 the sound's own */
        int32_t chop;                    /* a genre's: 2, its bass lets go sooner; + 1, its pad is struck, short, rather than swelling */
        float arp, part[AIR_KEYS];       /* how loud, 0..1 */
    } bed;
    uint32_t held[AIR_KEYS];             /* a key voice: its MIDI note | 0x100 while held | 0x200 in the choir's chord, let in or not */
} air_ctl_t;
void air_init(void);
void air_render(float *l, float *r, uint32_t n, const air_ctl_t *c);   /* n: a multiple of 32 */
void air_pluck(float note, float amp, int tune);   /* a string, in the next block. The render's own: before air_render, two a block at most */
float air_hold_now(void);                /* what the hold does now: a gain */
float air_hold(float in, float punch);   /* the hold's curve, for the screen */
float air_held_back(void);               /* the limiter's lowest gain since the last call: 1, it had nothing to do */
void air_hush(void);
enum { ARP_OFF, ARP_UP, ARP_DOWN, ARP_UPDOWN, ARP_PICK, ARP_RANDOM, ARP_ALL, ARP_TURING, ARP_N };
enum { CH_TRIAD, CH_SEVENTH, CH_NINTH, CH_SUS, CH_FIFTHS, CH_OCTAVES, CH_RUN, CH_N };
void air_clock(uint32_t st, uint32_t t24);   /* MIDI's F8 tick and FA start, and when (24 MHz). The audio interrupt */
#define AIR_TICKS 9
uint32_t air_clock_out(uint8_t st[AIR_TICKS], uint16_t at[AIR_TICKS]);   /* CLOCK OUT, after air_render: F8, FA and FC of this block, and in which frame each falls */
float air_clock_bpm(void);               /* the clock's tempo, 0 without one */
int air_chord(uint32_t scale, int32_t key, float root, int32_t chord, float *by);     /* a chord of the scale on root: semitones above it, up to 5; how many */
/* what the engine began or ended, for MIDI OUT. The render's own: read them after air_render */
enum { AIR_EV_ON, AIR_EV_OFF, AIR_EV_DRUM };
typedef struct { uint8_t kind, lane, note, vel; } air_ev_t;      /* lane: the arpeggio's voice; or the drum, | 128 an open hat */
int air_event(air_ev_t *e);              /* the next one; 0 no more */
float air_wave_now(void);                /* the vibrato now, semitones */
/* a painted wave, one turn of it: -127..127. The main loop's: it makes it ready for every pitch, about 1 ms, and the render fades over to it.
 * 0: the last one is still fading in (12 ms), try again */
int air_wave(uint32_t place, const int8_t *pts);
float air_beat(void);                    /* the beat the drums or a clock are at, counted from 0; -1 with neither */
uint32_t air_drum_step(void);            /* the step the drums played last */
uint32_t air_turing(void);               /* TURING's loop, a bit a step */
/* what the dice make of step i (0..15) of lane 0, the arpeggio, or 1..4, a drum: at 0 wildness amp 1, len 1, reps 1 and the rest 0 */
typedef struct { float amp, len; int8_t oct, reps; uint8_t rest, ghost; } air_dice_t;
air_dice_t air_dice(const air_ctl_t *c, uint32_t i, uint32_t lane);
uint32_t air_keep(const air_ctl_t *c, uint32_t i);       /* step i as it is heard now, for shake.kept */
int air_euclid(uint32_t i, uint32_t steps, uint32_t hits);
int air_arp_view(const air_ctl_t *c, float *by, int max);   /* a round of it, in the order played (random: upwards): semitones above the root; how many */
int air_arp_place(void);                 /* the note of that round sounding now, -1 none */
uint32_t air_arp_hits(void);             /* steps begun, for the rhythm's picture */
float air_arp_now(void);                 /* the arpeggio's note as it sounds, 0 while it doesn't */
float air_note_now(void);                /* the air voice's pitch as it sounds (vibrato left out) */

/* scales and the pull towards them */
#define SCALE_FREE 0
#define SCALE_N 18                       /* CHROMATIC .. ; the last follows the keys held */
extern const uint16_t AIR_SCALE[SCALE_N];
/* note x drawn to the scale (bit k: k semitones above the key): pull 0 leaves it, 1 holds it on a note, between them it leans, with
 * no jump anywhere below 1. *on: the note it is held on, for the stickiness at 1 */
float air_pull(float x, uint32_t scale, int32_t key, float pull, float *on);
