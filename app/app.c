/* SPDX-License-Identifier: MPL-2.0 */
/* ThereWolf: an air theremin. Two ways to play, and SEL switches between them:
 *   WAND  an Android phone in the hand (web/wand.html): tilting it is the pitch.
 *   HAND  the phone lies face up and its camera watches a bare hand over it: height is the pitch. The page sends centimetres.
 * Measured before it was built (measuring/): the wand 50 poses a second, none lost, tilt steady to 0.05 degrees; the camera right to
 * half a centimetre from 15 to 40 cm; the keys feel the other hand at 2 cm on battery, 5 on USB, and strongly on touch (KEYS HAND).
 *
 * The pipeline: the phone's messages (phone_msg, the audio interrupt) -> readings and position (sense) -> note: curve, range, scale
 * and pull (notes) -> air_ctl_t -> the render (dsp/air.c). All but the render is the main loop's, once a frame. */
#include "air.h"
#include "fastmath.h"
#include "params.inc"

enum { M_WAND, M_HAND, M_MINI, M_N };   /* MINI: a bare hand over the FM-1's own keys, no phone */
static const char *const MODE_NAME[M_N] = {"WAND", "HAND", "MINI"};
#define SET_MAGIC 0x31574F54u            /* "TOW1" */
#define SET_VER 3u                       /* 2, from 0.4: room for 128 values; 3, from 0.8: drawn waves */
typedef struct { uint8_t root, kind, len, pad; uint16_t mask; } place_t;      /* a chord of a song: semitones above KEY, K_.., how long, its notes if AS PLAYED (song.inc) */
static struct {
    uint32_t magic;
    uint16_t ver, n;                     /* the layout's number, and how many values p has */
    float lo[2], hi[2];                  /* each way of playing: where the lowest and the highest note are (degrees, cm) */
    int16_t p[128];
    uint8_t mode, sound, same, own;      /* same: bits, SRC_ROLL's and SRC_SIDE's left does what right does. own: 1 CHOIR came with the sound, 2 TILT's job came with CHOIR, 4 STRUM and its song came with the sound */
    uint32_t kept[16];                   /* SHAKE: the pattern kept, a step each (air.h) */
    uint32_t build;                      /* which build saved it: another one starts afresh */
    int8_t draw[5][AIR_PTS];             /* PAINT: what was drawn, for the four tones and the wobble (P_SH0: whether it is used) */
    place_t song[4][8];                  /* SONG: your own four */
} set;
static const float LO_DEF[2] = {-45.0f, 18.0f}, HI_DEF[2] = {60.0f, 75.0f};   /* (under ~16 cm a hand no longer fits in the picture) */
static uint8_t set_dirty;
#define P(x) set.p[x]
#define PF(x) ((float)set.p[x] * 0.01f)
static int slide(void);
#define RANGE_P (slide() ? P_SRANGE : set.mode == M_MINI ? P_MRANGE : P_RANGE)
static float end_at(int hi) { return set.mode == M_MINI ? PF(hi ? P_MHI : P_MLO) : (hi ? set.hi : set.lo)[set.mode]; }
static void end_set(int hi, float v)
{
    if (set.mode == M_MINI)
        set.p[hi ? P_MHI : P_MLO] = (int16_t)(fm_clampf(v, 0.0f, 6.0f) * 100.0f + 0.5f);
    else
        (hi ? set.hi : set.lo)[set.mode] = v;
}

/* ----------------------------------------------------------------------------- what the phone and the keys say --- */
static volatile struct {
    uint32_t t, n;                       /* the last pose: when, and how many */
    uint16_t main, roll, third, tx, ty, vel, turn;   /* HAND's speed, 0.05 cm/s from 8192; its roll, 90 degrees a side (0: a page older than 0.3) */
    uint8_t shape, shapes;               /* HAND's shape: 0 not known, 1 a fist, 2..5 one to four fingers, 6 open, 7 a pinch; shapes: the page tells it (from 0.4.1) */
    uint8_t thumb, away, hand, talks, reads, all;    /* away: face down, or no hand seen; hand: the page is in HAND; talks: it knows 0.1 */
    int8_t teach;                        /* its buttons: 1 the lowest note, 2 the highest */
} ph;
static volatile uint16_t f_v[64], f_l[64];   /* the antenna's rounds; and the left row's (PA8), while a computer measures both */
static volatile uint8_t f_both;
static volatile uint32_t f_w;
static volatile uint8_t f_low;           /* rounds in a row in which one of its keys is pressed: it reads 60 then. At rest 543, and 538 or more under a hand (measured) */
#define F_LOW (200u * 11u)
static volatile float b_str;             /* Bluetooth strength, smoothed */
static volatile uint32_t b_n;

void app_key_sample(uint32_t key, uint32_t v, uint32_t ticks, int driven) { (void)key, (void)v, (void)ticks, (void)driven; }
int app_key_drive(uint32_t key) { (void)key; return 0; }
void app_key_probe(uint32_t key, uint32_t v, uint32_t pressed) { (void)key, (void)v, (void)pressed; }
int app_key_led_ok(uint32_t key) { (void)key; return 1; }
/* MINI's test (GLO's page, REC): each round of the key row for 48 s, on battery too, while the screen says where to hold the hand. Kept until
 * the FM-1 is switched off; a computer reads it later (docs/PROTOCOL.md) */
#define REC_STEP 2424u                   /* rounds: 8 s, the first 3 to get there */
static const uint8_t REC_CM[6] = {127, 3, 2, 1, 0, 127};
#define REC_N (REC_STEP * 6u)
static struct { uint32_t t, r, at; uint8_t src, play, seq; uint16_t mark; uint32_t until; } host;   /* play: 1 the test kept, 2 as it comes */
static struct { uint16_t v[REC_N]; volatile uint32_t n; volatile uint8_t on; uint8_t usb, full; } rec;
void app_field_sample(uint32_t v, uint32_t col, int tx)
{
    static uint32_t sum, n, mid, sl, nl;
    if (tx == 2) {                       /* the left row, columns 1 .. 10, after the other's round: both kept together */
        if (col == 1u)
            sl = 0, nl = 0;
        sl += v;
        nl++;
        if (col == 10u && nl == 10u && f_both && mid) {
            f_v[f_w & 63u] = (uint16_t)mid, f_l[f_w & 63u] = (uint16_t)sl;
            mid = 0;
            f_w = f_w + 1u;
        }
        return;
    }
    if (col == 0u)
        sum = 0, n = 0;
    sum += v;
    n++;
    if (col == 10u && n == 11u && f_both) {
        mid = sum;
    } else if (col == 10u && n == 11u) {
        mid = 0;
        f_v[f_w & 63u] = (uint16_t)sum;
        f_low = sum >= F_LOW ? 0u : f_low < 9u ? (uint8_t)(f_low + 1u) : f_low;
        if (rec.on && rec.n < REC_N)
            rec.v[rec.n++] = (uint16_t)sum;
        f_w = f_w + 1u;
    }
}
void app_ble_signal(uint32_t w2, uint32_t w1, uint32_t ch)
{
    float s = 127.0f - (float)((w2 & 63u) + (w2 >> 8 & 63u));
    (void)w1, (void)ch;
    b_str = b_n ? b_str + (s - b_str) * 0.06f : s;
    b_n = b_n + 1u;
}
static int testing(int what);
static int music(void);
static int set_val(uint32_t p, int32_t to);
static int mo_clock(void);
static void par_range(uint32_t p, int32_t *lo, int32_t *hi);
static int tst_midi;                     /* (a test over USB may ask to hear MIDI OUT) */
/* PAINT: what the phone draws, a point at a time (the audio interrupt), until paint() takes it up */
static struct { volatile uint32_t w[2], t; volatile uint8_t v[AIR_PTS], down; uint32_t t_made; int8_t made[5]; uint8_t again, sent, pen; int8_t told, told_pen, said; float ph, now; } pt = {.made = {-1, -1, -1, -1, -1}, .told = -1};
/* SCAN: the phone sends all four tones, a face from top to bottom; to: which the points are for (1..4), 0 the one on the page */
/* LIVE: they go on coming, a point here and there, as the face moves. ask: 1 it begins, 2 the last is kept, 3 it's over: what was there before comes back (keep, sh, voice) */
static struct { volatile uint32_t w[4][2]; volatile uint8_t v[4][AIR_PTS], to, end, ask; uint8_t live, dirty, next; int8_t keep[4][AIR_PTS]; int16_t sh[4], voice; } sc;
static void paint_point(uint32_t i, uint32_t v)
{
    if (i < AIR_PTS && sc.to)
        sc.v[sc.to - 1u][i] = (uint8_t)v, sc.w[sc.to - 1u][i >> 5] |= 1u << (i & 31u);
    else if (i < AIR_PTS && !sc.live)
        pt.v[i] = (uint8_t)v, pt.w[i >> 5] |= 1u << (i & 31u);
}
static void strum_put(uint32_t s, uint32_t v), strum_word(uint32_t c, uint32_t v);
static void phone_msg(uint32_t pkt)      /* web/wand.html's messages: docs/PROTOCOL.md */
{
    uint32_t s = pkt >> 8 & 0xFFu, d1 = pkt >> 16 & 0x7Fu, d2 = pkt >> 24 & 0x7Fu, v = d1 | d2 << 7;
    if (testing(1))
        return;                          /* a computer's made-up phone has the word */
    switch (s) {
    case 0xE0: ph.main = (uint16_t)v; break;
    case 0xE1: ph.roll = (uint16_t)v; break;
    case 0xE2: ph.third = (uint16_t)v; break;
    case 0xE5: ph.tx = (uint16_t)v; break;
    case 0xE6: ph.ty = (uint16_t)v; break;
    case 0xA1: strum_put(d1, d2); break;
    case 0xE7: ph.vel = (uint16_t)v; break;
    case 0xE8: ph.turn = (uint16_t)v; break;
    case 0x90: ph.thumb = d2 != 0u; break;
    case 0x80: ph.thumb = 0; break;
    case 0xA0: paint_point(d1, d2); break;
    case 0xB0:
        if (d1 == 108u)
            pt.down = d2 != 0u, pt.t = plat_ms() | 1u, sc.to = 0;
        else if (d1 == 112u)
            sc.end |= (uint8_t)(sc.to && !d2), sc.to = (uint8_t)(d2 <= 4u ? d2 : 0u);
        else if (d1 == 113u)
            sc.ask = (uint8_t)(d2 == 1u ? 1u : d2 ? 2u : 3u), sc.to = 0;
        else if (d1 == 64u)
            ph.away = d2 >= 64u;
        else if (d1 == 102u)
            ph.hand = d2 != 0u, ph.talks = 1, ph.n = 0, ph.shapes = 0, sc.to = 0;
        else if (d1 == 105u)
            ph.shape = (uint8_t)(d2 & 7u), ph.shapes = 1;
        else if (d1 == 111u)             /* (its page reads the screen out: 1 from now on, 2 all of it now, 0 no more) */
            ph.reads = d2 != 0u, ph.all = d2 != 0u;
        else if (d1 >= 114u && d1 <= 116u)
            strum_word(d1, d2);
        else if (d1 == 104u)
            ph.teach = (int8_t)(d2 ? 2 : 1);
        break;
    case 0xE3:
        ph.t = plat_ms();
        ph.n = ph.n + 1u;
        if (!(d1 & 7u))                  /* (one in eight answered: the air is for the poses) */
            plat_midi_send(0x0Eu | 0xEFu << 8 | d1 << 16 | d2 << 24, TO_BLE_HOST);
        break;
    default: break;
    }
}
#ifdef PLAT_WEB                          /* the browser emulator: its page plays the phone, or holds a hand over the keys (web/emulator.html) */
static int web_link, web_mm = -1, web_x = 500;
static int phone_on(void) { return web_link; }
static int phone_near(void) { return web_link; }
void tw_link(int on) { web_link = on; }
void tw_pkt(uint32_t pkt) { phone_msg(pkt); }
void tw_hand(int mm) { web_mm = mm < 0 ? -1 : mm % 1000, web_x = mm < 0 ? web_x : mm / 1000; }      /* (thousands: where along the keys, 0 .. 1000) */
int tw_mode(void);
#else
static int phone_on(void) { return plat_ble_connected(); }
static int phone_near(void) { return plat_ble_linked(); }
#endif
static void to_phone(uint32_t cc, uint32_t v) { plat_midi_send(0x0Bu | 0xBFu << 8 | cc << 16 | v << 24, TO_BLE_HOST); }
/* what the screen says, for whoever can't read it: to a screen reader over USB (base's announce.c), and to the phone's page, which shows it large
 * and says it aloud. To the phone as EE a b: two letters at a time, 1 1 first, a 0 last; a new text cuts the old one off */
static int say_on(void) { return ann_on() || (ph.reads && phone_on()); }
static struct { char t[264]; uint16_t at, n; uint32_t when; } tl;
static void say_phone(const char *t)
{
    uint32_t i;
    if (!ph.reads || !phone_on())
        return;
    tl.t[0] = tl.t[1] = 1;
    for (i = 2; i < sizeof tl.t - 2u && t[i - 2u]; i++)
        tl.t[i] = t[i - 2u];
    tl.t[i] = tl.t[i + 1u] = 0;
    tl.n = (uint16_t)((i & 1u) ? i + 1u : i + 2u), tl.at = 0;
}
static void say_it(const char *t)
{
    if (ann_on())
        ann_say(t, 0, ANN_NOW);
    say_phone(t);
}
static void say_send(uint32_t now)       /* (8 letters every 15 ms: the poses come first) */
{
    uint32_t i;
    if (tl.at >= tl.n || now - tl.when < 15u)
        return;
    tl.when = now;
    for (i = 0; i < 4u && tl.at < tl.n; i++, tl.at += 2u)
        plat_midi_send(0x0Eu | 0xEEu << 8 | (uint32_t)(tl.t[tl.at] & 127) << 16 | (uint32_t)(tl.t[tl.at + 1u] & 127) << 24, TO_BLE_HOST);
}

/* -------------------------------------------------------------------------------------------------- playing --- */
static struct {
    float raw, x, y1;                    /* the main reading (degrees, cm); its place 0 low .. 1 high; smoothing */
    float src[SRC_N];                    /* 0..1; ROLL and SIDE -1..1 */
    float note, speed, still, on_note, arp_on;   /* the note asked for; how fast it moves (semitones a second); how long it has rested */
    uint8_t here, fresh, field, low;     /* the hand or wand is there; its last pose is new; the antenna is on; low: just lost below the picture */
    float x_was;
    uint32_t t_here;
    float hum, h, slow, base, cal;       /* the keys' hum: eased, the last look at it, slow; with no hand near; the time left to learn that */
    uint8_t power, mode;
} pl;
static uint32_t keys_held;
static uint8_t k_slot[AIR_KEYS];         /* the key each key voice plays, + 1 */
static uint8_t playing = 1;              /* anything at all is heard */
static uint8_t band = 1;                 /* the drums, a track, a genre: PLAY stops and starts them, and your hand plays on */
static air_ctl_t ctl[2];                 /* the render reads ctl[ctl_i]; the main loop writes the other, then turns it over */
static volatile uint32_t ctl_i;

static int uses(uint32_t s) { return P(P_M0 + 2 * s) != D_NONE && P(P_M0 + 2 * s + 1) != 0; }
static int slide(void) { return set.mode == M_MINI && P(P_BY) == 1; }     /* MINI's other way: a finger drawn along the keys, as on a ribbon */
static int choir(void) { return P(P_BY) == 2; }                           /* the keys hold a chord, and the hand sings it: in every mode */
static int by_keys(void) { return choir() || (P(P_BY) && set.mode != M_MINI); }        /* the keys play the notes. (MINI's hand is over the keys: else always by height) */
static int32_t key_note(uint32_t k) { return 53 + (int32_t)k + 12 * (P(P_OCT) - 2); }   /* OCT moves the keys with the hand's range: one octave setting for both */
/* a hand resting on the keys as a control: eleven of them can't play meanwhile, so never while the keys play the notes */
static uint32_t in_keys(void), in_btn(void);
static int keys_hand(void) { return !slide() && (set.mode == M_MINI || ((!by_keys() || choir()) && (uses(SRC_KEYS) || (set.mode == M_WAND ? P(P_VOLW) : P(P_VOLH)) == 2))); }

#ifdef PLAT_WEB
static int on_usb(void) { return 1; }
#elif defined PLAT_HOST
#include <stdlib.h>
static int on_usb(void) { return getenv("TW_USB") != 0; }
#else
static int on_usb(void) { return plat_battery() == 4; }
#endif
static float hum_of(const volatile uint16_t *v, float per)      /* the mains hum a row of keys picks up: 30 rounds, 0.1 s; per: readings a round */
{
    float m = 0.0f, best = 0.0f, x[30];
    uint32_t i, w = f_w, h;
    for (i = 0; i < 30u; i++)
        m += x[i] = (float)v[(w - 30u + i) & 63u] / per;
    m /= 30.0f;
    for (h = 50; h <= 60u; h += 10u) {
        float re = 0.0f, im = 0.0f, q;
        for (i = 0; i < 30u; i++) {
            float a = (float)h * 0.0033f * (float)i;
            a = (a - (float)(int32_t)a) * 6.2831853f;
            re += (x[i] - m) * fm_sinf(a);
            im += (x[i] - m) * fm_sinf(a < 4.712389f ? a + 1.5707963f : a - 4.712389f);
        }
        q = fm_sqrtf(re * re + im * im) / 15.0f;
        best = q > best ? q : best;
    }
    return best;
}
static float hum_now(void) { return hum_of(f_v, 11.0f); }
static int hum_look(void)                /* a new look at it, every 5 rounds: 17 ms */
{
    static uint32_t at;
    if (f_w - at < 5u || f_w < 40u)
        return 0;
    at = f_w;
    pl.h = hum_now();
    return 1;
}
/* The same hum followed in step with the mains, over 0.2 s and more: a steady weak hum stands out of the noise some 2.5 times better than
 * in one look, but it answers later. New rounds only; at most 40 behind */
static struct { float c[2], s[2], i[2], q[2], dc; uint32_t at, jump; uint8_t out; } lock = {.c = {1.0f, 1.0f}};
static float hum_lock(float by)          /* by: how much each round counts */
{
    static const float RC[2] = {0.5089f, 0.3207f}, RS[2] = {0.8608f, 0.9472f};   /* a turn of 50 and of 60 Hz in 3.3 ms */
    uint32_t k, w = f_w;
    float best = 0.0f;
    if (w - lock.at > 40u) {
        lock.at = w - 40u;
        lock.dc = (float)f_v[(w - 40u) & 63u] / 11.0f;
        for (k = 0; k < 2u; k++)
            lock.c[k] = 1.0f, lock.s[k] = lock.i[k] = lock.q[k] = 0.0f;
    }
    while (lock.at != w) {
        const float x = (float)f_v[lock.at++ & 63u] / 11.0f;
        float d = x - lock.dc;
        if (d > 5.0f || d < -5.0f) {     /* no hum, on battery: the row's level itself jumped. A few such: that is the level now */
            lock.jump = lock.at;
            if (++lock.out >= 4u)
                lock.dc = x, lock.out = 0;
            d = 0.0f;
        } else {
            lock.out = 0;
        }
        lock.dc += d * 0.02f;
        for (k = 0; k < 2u; k++) {
            const float c = lock.c[k], n = lock.s[k], g = 1.5f - 0.5f * (c * c + n * n);
            lock.i[k] += (2.0f * d * c - lock.i[k]) * by;
            lock.q[k] += (2.0f * d * n - lock.q[k]) * by;
            lock.c[k] = (c * RC[k] - n * RS[k]) * g;
            lock.s[k] = (n * RC[k] + c * RS[k]) * g;
        }
    }
    for (k = 0; k < 2u; k++) {
        const float a = fm_sqrtf(lock.i[k] * lock.i[k] + lock.q[k] * lock.q[k]);
        best = a > best ? a : best;
    }
    return best;
}
/* MINI. Measured (measurements/keys on usb 1, send on battery 1): over the hum with no hand near, log2: 5 cm 0.8, 2 cm 1.4 (cable) .. 1.8
 * (battery), touching 3.2; one look strays by a quarter of the resting hum and more. So: still, it is eased a lot; moving, hardly. */
/* STEADY HAND: a trembling hand, held still for it. Movements smaller than up to a twelfth of the reach each way don't count, and the rest is
 * eased. Both ends can still be reached */
static float steady(float d, float dt)
{
    static float y, z;
    const float s = PF(P_STEADY), band = s * 0.08f;
    if (s <= 0.0f)
        return y = z = d;
    d = d * (1.0f + 2.0f * band) - band;
    y = d > y + band ? d - band : d < y - band ? d + band : y;
    z += (y - z) * (dt / (dt + 0.12f * s));
    return z;
}
static void sense_mini(float dt)
{
    static const float BY[3] = {0.0075f, 0.0115f, 0.018f};
    static const float SLOW[2][3] = {{0.15f, 0.07f, 0.04f}, {0.22f, 0.13f, 0.08f}};   /* battery: the locked reading; cable: the looks */
    const uint32_t now = plat_ms();
    const uint8_t power = on_usb();
    const float by = BY[P(P_RESP)];
    float noise, u, tau, lg, a;
    if (pl.cal < 0.0f || power != pl.power)      /* just switched on, or the cable came or went */
        pl.cal = power ? 1.6f : 2.8f, pl.power = power, pl.base = pl.slow = 0.0f, pl.here = 0;
    if (pl.cal > 0.0f) {                 /* the first 0.6 s let the hand that pressed SEL go away */
        a = hum_lock(by);
        if (hum_look() && pl.cal < (power ? 1.0f : 1.8f))
            pl.slow += power ? pl.h : a, pl.base += 1.0f;
        pl.cal -= dt;
        if (pl.cal <= 0.0f) {
            pl.cal = 0.0f;
            pl.base = fm_clampf(pl.base > 0.0f ? pl.slow / pl.base : 0.1f, 0.03f, 1.0f);
            pl.hum = pl.slow = pl.base;
        }
        return;
    }
    if (hum_look()) {
        const float t = 0.0165f;
        noise = 0.011f + 0.23f * pl.base;
        /* the two agree: the steady one. The quick one well away from it: the hand moves, and the quick one leads */
        a = hum_lock(by);
        if (power) {                     /* (by cable the looks alone do: played on a real FM-1, and good) */
            a = pl.h;
            pl.slow += (pl.h - pl.slow) * (t / (0.15f + t));
        } else {
            pl.slow = a;
            if (f_w - lock.jump >= 34u)  /* (a look with a jump in it says nothing) */
                a += (pl.h - a) * fm_clampf(fm_fabsf(pl.h - a) / noise * 0.3f - 1.0f, 0.0f, 1.0f);
        }
        u = fm_fabsf(a - pl.hum) / noise * 0.6f;
        tau = SLOW[power][P(P_RESP)] / (1.0f + u * u);
        pl.hum += (a - pl.hum) * (t / (tau + t));
#define OVER(k, least) (pl.base + (k * pl.base > least ? k * pl.base : least))   /* (least: on battery the noise counts: 0.026 a look, 0.011 locked) */
        if (pl.slow > OVER(0.55f, 0.040f) || ((power || f_w - lock.jump >= 34u) && pl.h > OVER(1.6f, 0.11f)))
            pl.here = 1;
        else if (pl.slow < OVER(0.32f, 0.018f) && pl.h < OVER(0.8f, 0.07f))
            pl.here = 0;
        if (!pl.here)                    /* the room's own hum, followed slowly; quickly downwards (a hand was near while it learned) */
            pl.base = fm_clampf(pl.base + (pl.slow - pl.base) * (pl.slow < pl.base - (power ? 0.0f : 2.0f * noise) ? 0.02f : power ? 0.002f : pl.slow < pl.base ? 0.004f : 0.0012f), 0.03f, 1.0f);
    }
    if (pl.here) {
        const float lo = end_at(0), hi = end_at(1) - (power ? 0.0f : 0.25f);   /* (battery: weaker from the same height) */
        pl.t_here = now;
        lg = fm_log2f(pl.hum / pl.base + 0.001f);
        pl.raw = lg;
        lg = fm_clampf((lg - lo) / (hi - lo), 0.0f, 1.0f);
        lg = steady(fm_powf(lg + 1e-6f, 1.6f), dt);  /* (evens out the centimetres) */
        if (P(P_DIR))
            lg = 1.0f - lg;
        pl.x += (lg - pl.x) * (dt / (dt + 0.012f));
        pl.src[SRC_MAIN] = pl.x;
    }
}
/* MINI: a key takes over from the hand. Eleven of the keys are the antenna, and dead while it listens; but a press on one of them shows in what it
 * reads (f_low). Then the row is made keys, for as long as one of them is down, and after that it floats again. It takes 0.6 s to come to
 * rest from there (a time constant of 98 ms), and on the way it looks like a hand: until it has, nothing is made of it. (0.8.2 made the row keys
 * 15 times a second while a hand was near, and waited 13 ms: it heard itself, and droned.) Returns 1 while there's nothing to hear a hand with */
#define ROW_KEYS 0xFFE00u
static struct { uint32_t t, f; uint8_t off, rest; } tk;
static float f_mean(uint32_t from)       /* the mean of 30 rounds, whole turns of 50 and of 60 Hz, that many back */
{
    uint32_t i, m = 0, w = f_w;
    for (i = 0; i < 30u; i++)
        m += f_v[(w - from + i) & 63u];
    return (float)m / 330.0f;
}
static int mini_keys(uint32_t now)
{
    const int choosing = pl.cal != 0.0f || rec.on || host.play;      /* (nor while a computer reads it) */
    if (tk.off) {
        if (in_keys() & ROW_KEYS)
            tk.t = now + 80u;            /* (a finger on its way to the next one) */
        if ((int32_t)(now - tk.t) < 0 && !choosing)
            return 1;
        plat_field(1);
        tk.off = 0, tk.rest = 1, tk.f = f_w, f_low = 0;
        return 1;
    }
    if (f_low >= 2u && !choosing) {
        plat_field(0);
        tk.off = 1, tk.t = now + 80u;
        return 1;
    }
    if (tk.rest) {
        if (f_w - tk.f < 62u || (f_w - tk.f < 450u && fm_fabsf(f_mean(30u) - f_mean(60u)) > 1.2f))
            return 1;
        tk.rest = 0;
        lock.at = f_w - 60u;             /* (it begins anew) */
        pl.hum = pl.slow = pl.h = hum_now();
        pl.here = 0;
    }
    return 0;
}
/* SLIDE: a finger drawn along the keys, touching or just above, no need to press. Both rows listen (PA8 the left nine keys, PA7 the middle eleven).
 * Measured (measurements/two rows on usb 1, two rows pressed on usb 1), over each row's hum at rest: how much there is of both together is how near it is
 * (touching 1.5 to 2.2, just above 0.7 to 1.1), and the left row's share is where: 0.86 at the left end, 0.06 .. 0.11 over the middle, near or far. The
 * right seven keys can't listen: there it fades. A key pressed moves a row's level by 100 and more, and the hum goes on: only that jump is waited out.
 * SEL and FX are on PA8, and can't be seen while it listens. But a hand that reaches for them is felt, faintly (0.35): when that lasts, and
 * nothing sounds, the rows are keys for a moment, to look. So they work here when they are held */
static struct { float bl, bm, dl, dm, y, n, top; uint32_t at, t, weak, next, near; uint8_t off, rest; } sl;
static float row_mean(const volatile uint16_t *v, uint32_t back, float per)   /* 15 rounds, that many back: whole turns of 60 Hz */
{
    uint32_t i, m = 0, w = f_w;
    for (i = 0; i < 15u; i++)
        m += v[(w - back - 15u + i) & 63u];
    return (float)m / (15.0f * per);
}
static float row_jump(uint32_t gap)      /* how much the level of either row has moved, over 50 ms or more */
{
    const float a = fm_fabsf(row_mean(f_v, 0u, 11.0f) - row_mean(f_v, gap, 11.0f)), b = fm_fabsf(row_mean(f_l, 0u, 10.0f) - row_mean(f_l, gap, 10.0f));
    return a > b ? a : b;
}
static void sense_slide(float dt)
{
    static const float EASE[3] = {0.050f, 0.022f, 0.008f};
    const uint32_t now = plat_ms();
    float t, e;
    if (pl.cal < 0.0f) {                 /* begins: keys still, 0.7 s after the last of SEL, so that it can be tapped on past here. Then the rows settle, then a second of the room */
        pl.cal = 1.2f, sl.bl = sl.bm = sl.n = sl.dl = sl.dm = sl.top = 0.0f, sl.rest = 0, sl.weak = sl.near = 0, pl.here = 0;
        plat_field(0);
        sl.off = 1, sl.t = now + 700u;
    }
    if (sl.off) {                        /* the rows are keys: SEL and FX can be seen */
        if (in_btn() & (1u << B_SEL | 1u << B_FX))
            sl.t = now + (pl.cal > 0.0f ? 700u : 0u);
        if ((int32_t)(now - sl.t) < 50)
            return;
        plat_field(3);
        sl.off = 0, sl.rest = 1, sl.at = f_w;
        return;
    }
    if (sl.rest) {
        if (f_w - sl.at < 62u || (f_w - sl.at < 450u && row_jump(30u) > 0.8f))
            return;
        sl.rest = 0, sl.weak = 0, sl.next = now + 1200u;
    }
    if (f_w - sl.at >= 5u && row_jump(15u) < 3.0f) {      /* a new look, 60 a second; not while a key goes down or comes up */
        const float l = hum_of(f_l, 10.0f), m = hum_of(f_v, 11.0f);
        sl.at = f_w;
        if (pl.cal > 0.0f) {
            if (pl.cal < 1.0f)
                sl.bl += l, sl.bm += m, sl.n += 1.0f;
        } else {
            /* the room: soon down (a hand was there while it was learned), and else slowly, while nothing is felt */
            const float by = l - sl.bl + m - sl.bm < 0.2f ? 0.002f : 0.0f;
            sl.bl += (l - sl.bl) * (l < sl.bl - 0.12f ? 0.03f : by), sl.bm += (m - sl.bm) * (m < sl.bm - 0.12f ? 0.03f : by);
            sl.dl = l > sl.bl ? l - sl.bl : 0.0f, sl.dm = m > sl.bm ? m - sl.bm : 0.0f;
        }
    }
    if (pl.cal > 0.0f) {
        pl.cal -= dt;
        if (pl.cal <= 0.0f) {
            if (sl.n < 10.0f) {          /* (a key is held: wait for it) */
                pl.cal = 1.0f, sl.bl = sl.bm = sl.n = 0.0f;
                return;
            }
            pl.cal = 0.0f, sl.bl /= sl.n, sl.bm /= sl.n;
        }
        return;
    }
    t = sl.dl + sl.dm;
    pl.raw = t;
    sl.top += (t - sl.top) * (t > sl.top ? 1.0f : dt / 0.5f);
    sl.near = t > 0.58f ? sl.near ? sl.near : now | 1u : 0u;
    if (pl.here ? t > 0.5f && t > sl.top * 0.6f : sl.near && now - sl.near >= 25u) {      /* (a finger that leaves: the note stays where it was while it fades) */
        float x = fm_clampf((0.84f - sl.dl / t) / 0.74f, 0.0f, 1.0f);
        if (P(P_DIR))
            x = 1.0f - x;
        if (!pl.here)
            pl.x = sl.y = x;             /* (touched anew, it starts where the finger is) */
        pl.here = 1, pl.t_here = now;
        e = dt / (dt + EASE[P(P_RESP)] / fm_clampf(0.15f + fm_fabsf(x - sl.y) * 7.0f, 0.0f, 1.0f));      /* (twice: no corners; and held still, slower: a look strays by a semitone) */
        sl.y += (x - sl.y) * e;
        pl.x += (sl.y - pl.x) * (dt / (dt + EASE[P(P_RESP)]));
        pl.src[SRC_MAIN] = pl.x;
    } else if (t < 0.35f) {
        pl.here = 0;
    }
    if (t > 0.55f || t < 0.2f)           /* (a faint note counts as weak too: it is that hand, not a finger) */
        sl.weak = 0;
    else if (!sl.weak)
        sl.weak = now | 1u;
    else if (now - sl.weak > 450u && (int32_t)(now - sl.next) >= 0) {
        plat_field(0);
        sl.off = 1, sl.t = now;
    }
}
static void sense(float dt)
{
    static const float EASE_W[3] = {0.020f, 0.005f, 0.002f}, EASE_H[3] = {0.035f, 0.020f, 0.015f}, LEAD[3] = {0.0f, 0.0f, 0.045f};
    const uint32_t now = plat_ms();
    const float bip = (float)ph.roll / 8191.5f - 1.0f;
    float d, k;
    const int measured = host.play == 2u && host.src == 6u;
    uint32_t want = measured || slide() ? 3u : (uint32_t)keys_hand();
    pl.fresh = ph.n && (int32_t)(now - ph.t) < 400;
    if (want != pl.field) {
        pl.field = (uint8_t)want;
        f_both = want == 3u;
        plat_field((int)want);
        tk.off = tk.rest = 0, f_low = 0;
        pl.hum = 0.0f;
        pl.cal = -1.0f;
    }
    if (measured) {                    /* (nothing plays while both rows are measured) */
        pl.here = 0;
        return;
    }
#define EASE(s, v) pl.src[s] += ((v) - pl.src[s]) * (dt / (dt + 0.03f))
    if (pl.mode != set.mode) {
        pl.mode = set.mode;
        pl.here = pl.low = 0;
        pl.cal = -1.0f;
    }
    if (set.mode == M_MINI) {
        pl.low = 0;
        if (slide())
            sense_slide(dt);
        else if (mini_keys(now))
            return;
        else
            sense_mini(dt);
        EASE(SRC_ROLL, 0.0f);
        EASE(SRC_SHAKE, 0.0f);
        EASE(SRC_KEYS, pl.here && !slide() ? fm_clampf((pl.raw - 0.6f) / 2.4f, 0.0f, 1.0f) : 0.0f);
        ph.teach = 0;
        return;
    }
    /* the main reading */
    if (set.mode == M_HAND)
        d = (float)ph.main * 0.01f;      /* (the camera looks ~12 times a second: between looks the hand goes on as it was going) */
    else
        d = (float)ph.main * (180.0f / 16383.0f) - 90.0f;
    pl.here = pl.fresh && !ph.away && (ph.hand == (set.mode == M_HAND) || !ph.talks);
    if (pl.here)
        pl.t_here = now;
    /* a hand too near the phone falls out of the picture (measured: at 12 cm): the lowest note holds a moment before it fades */
    pl.low = !pl.here && set.mode == M_HAND && pl.fresh && (pl.raw < 22.0f || pl.raw < set.lo[M_HAND] + 4.0f) && (int32_t)(now - pl.t_here) < 1200;
    if (pl.here) {                       /* gone: everything stays where it was while the sound fades, so a phrase ends in tune */
        const float lo = set.lo[set.mode], hi = set.hi[set.mode];
        pl.raw = d;
        if (set.mode == M_HAND && P(P_RESP) && ph.vel) {
            const float v = ((float)ph.vel - 8192.0f) * 0.05f, age = (float)(now - ph.t) * 0.001f + LEAD[P(P_RESP)];
            d += v * (v * v / (v * v + 100.0f)) * (age > 0.14f ? 0.14f : age);
        }
        d = steady(fm_clampf((d - lo) / (hi - lo), 0.0f, 1.0f), dt);
        if (P(P_DIR))
            d = 1.0f - d;
        k = dt / (dt + (set.mode == M_HAND ? EASE_H : EASE_W)[P(P_RESP)]);   /* (twice) */
        pl.y1 += (d - pl.y1) * k;
        pl.x += (pl.y1 - pl.x) * k;
        pl.src[SRC_MAIN] = pl.x;
        if (set.mode == M_WAND) {
            EASE(SRC_ROLL, fm_clampf(bip * 2.0f, -1.0f, 1.0f));            /* (a quarter turn each way is all of it) */
            k = (float)ph.third * 0.01f / 12.0f;
            pl.src[SRC_SHAKE] += (fm_clampf(k, 0.0f, 1.0f) - pl.src[SRC_SHAKE]) * (dt / (dt + (k > pl.src[SRC_SHAKE] ? 0.01f : 0.35f)));
            EASE(SRC_OPEN, 1.0f);
            EASE(SRC_SIDE, 0.0f);
            if (ph.thumb) {
                EASE(SRC_TX, (float)ph.tx / 16383.0f);
                EASE(SRC_TY, (float)ph.ty / 16383.0f);
            }
        } else {
            EASE(SRC_OPEN, (float)ph.roll / 16383.0f);
            EASE(SRC_SIDE, fm_clampf(((float)ph.third / 8191.5f - 1.0f) * 1.5f, -1.0f, 1.0f));     /* (its middle can't reach the picture's edge) */
            EASE(SRC_ROLL, ph.turn ? fm_clampf(((float)ph.turn / 8192.0f - 1.0f) * 1.5f, -1.0f, 1.0f) : 0.0f);   /* (60 degrees is all of it: a wrist's reach) */
            EASE(SRC_SHAKE, 0.0f);
        }
    }
    if (!pl.here && (int32_t)(now - pl.t_here) > 500 + P(P_FALL)) {        /* gone, and faded: back to the middle, not left leaning */
        EASE(SRC_ROLL, 0.0f);
        EASE(SRC_SIDE, 0.0f);
    }
    EASE(SRC_DIST, fm_clampf((b_str - 67.0f) / 33.0f, 0.0f, 1.0f));       /* (measured: 67 at 80 cm and beyond, 100 at 2) */
    if (pl.field && f_w > 40u) {         /* against what a hand resting on them gave: 10 times the hum of none, by cable or by battery */
        const float base = on_usb() ? 0.43f : 0.065f;
        if (hum_look())
            pl.hum += (pl.h - pl.hum) * 0.35f;
        d = fm_log2f((pl.hum + 0.001f) / base) / 3.2f;
        EASE(SRC_KEYS, fm_clampf((d - 0.2f) / 0.7f, 0.0f, 1.0f));
    } else {
        pl.src[SRC_KEYS] = 0.0f;
    }
    if (ph.teach) {
        const int8_t e = ph.teach;
        ph.teach = 0;
        if (pl.here)
            end_set(e == 2, pl.raw), set_dirty = 1, app_say(e == 2 ? "HIGHEST" : "LOWEST", "SET");
    }
}
static float held_scale(void)            /* the notes the keys hold, as a scale on C */
{
    uint32_t k, s = 0;
    for (k = 0; k < NKEYS; k++)
        if (keys_held >> k & 1u)
            s |= 1u << ((53u + k) % 12u);
    return (float)s;
}
static float note_at(float x, uint32_t scale, float *on)     /* the note at place x of the reach, 0 low .. 1 high */
{
    static const float CV[5] = {2.0f, 1.4f, 1.0f, 1.4f, 2.0f};
    const int32_t c = P(P_CURVE);
    x = c < 2 ? fm_powf(x + 1e-6f, CV[c]) : c > 2 ? 1.0f - fm_powf(1.000001f - x, CV[c]) : x;
    return air_pull((float)(12 * (P(P_OCT) + 1) + P(P_KEY)) + x * (float)RANGE_ST[P(RANGE_P)], scale, P(P_SCALE) == SCALE_N - 1 ? 0 : P(P_KEY), PF(P_PULL), on);
}
/* the matrix's rows: what moves in this mode */
static int fingers(void);
static int src_has(uint32_t s)
{
    static const uint16_t HAS[M_N] = {1u << SRC_MAIN | 1u << SRC_ROLL | 1u << SRC_TX | 1u << SRC_TY | 1u << SRC_SHAKE | 1u << SRC_DIST | 1u << SRC_KEYS,
                                      1u << SRC_MAIN | 1u << SRC_ROLL | 1u << SRC_OPEN | 1u << SRC_SIDE | 1u << SRC_KEYS, 1u << SRC_MAIN};
    return (HAS[set.mode] >> s & 1u) && !(s == SRC_KEYS && by_keys() && !choir());
}
/* the hand's shape at work: how many fingers let the chord through, and the pinch. A pinch holds everything as the hand had it, or freezes the
 * sound in the space. A quick one stays, until the next lets go. One kept up for a second holds only while it lasts: opening the hand lets go. But a
 * hand taken away while pinched leaves it held */
static struct {
    float x[8], src[8][SRC_N], hx, hsrc[SRC_N], t, kept;       /* kept: how long this pinch has gone on, seconds; 0 it doesn't count */
         /* a third of a second of where it was: a hand changes as it closes to pinch */
    uint32_t w, t_said;
    uint8_t n, was, held, frozen;        /* n: fingers up, 4 for an open hand */
} hs = {.n = 4};
static int fingers(void) { return P(P_FING) == 1 && set.mode == M_HAND; }
/* BUSY, for all four at once: at half each plays the hits it is given; down, they thin out to a bare kick; up, they fill in, the hat most */
static int32_t drum_hits(uint32_t d, float busy)
{
    static const float FILL[DR_N] = {0.15f, 0.2f, 0.9f, 0.5f};
    const float h = (float)P(P_D0 + 3u * d), st = (float)P(P_D0 + 3u * d + 1u), e = 2.0f * busy - 1.0f, room_ = st > h ? st - h : 0.0f;
    const int32_t v = (int32_t)((e < 0.0f ? h * (1.0f + (d ? 1.0f : 0.75f) * e) : h + e * FILL[d] * room_) + 0.5f);
    return !d && h > 0.0f && v < 1 ? 1 : v > (int32_t)st ? (int32_t)st : v;
}
static void num(int32_t v, char *b);
static float mods[D_N];
static float busy_now;
/* SHAKE: a new throw of the dice, by shaking the phone, by waving the hand from side to side, or ARP or SEQ held and REC tapped. The first one turns WILD up */
static int arp_on(void);
static int strings(void);
static int shakeable(void) { return arp_on() || P(P_DRON) || P(P_TRACK); }
static void shake_throw(void)
{
    char t[24] = "SHAKE ";
    set.p[P_THROW] = (int16_t)(P(P_THROW) % 99 + 1);
    if (!P(P_WILD) && mods[D_WILD] < 0.05f && !P(P_TRACK))      /* (a track writes itself anew: that is its throw) */
        set.p[P_WILD] = 50;
    set_dirty = 1;
    num(P(P_THROW), t);
    app_say(t, "");
    if (phone_on() && !testing(0))
        to_phone(106u, 2u);
}
static void shake_look(float dt)
{
    static float was, turn_, calm = 1.0f;
    static uint32_t n, t;
    static int8_t dir;
    static uint32_t seen;
    if (!shakeable() || !pl.here || hs.held || P(P_SHWHAT) == 3) {      /* (SHAKES: NOTHING. The buttons still throw) */
        n = 0, calm = 0.5f;
        return;
    }
    calm = calm > 0.0f ? calm - dt : 0.0f;
    if (set.mode == M_WAND && !uses(SRC_SHAKE)) {      /* (a shake with a job of its own does that) */
        if ((float)ph.third * 0.01f > 12.0f && calm <= 0.0f)
            calm = 1.0f, shake_throw();
    } else if (set.mode == M_HAND && !uses(SRC_SIDE) && !strings()) {      /* (sideways it strums.) Three turns within a second, each a fifth of the picture or more */
        const float x = (float)ph.third / 16383.0f;
        if (ph.n == seen)
            return;
        seen = ph.n;
        if (plat_ms() - t > 1100u)
            n = 0;
        if (dir >= 0 ? x > turn_ : x < turn_)
            turn_ = x;                   /* the farthest it has gone this way */
        else if (fm_fabsf(x - turn_) > 0.10f) {
            if (fm_fabsf(turn_ - was) > 0.17f) {
                if (!n++)
                    t = plat_ms();
            } else {
                n = 0;
            }
            was = turn_, turn_ = x, dir = dir >= 0 ? -1 : 1;
            if (n >= 3u && calm <= 0.0f)
                n = 0, calm = 1.2f, shake_throw();
        }
    }
}
static void let_go(void) { hs.held = hs.frozen = 0, hs.kept = 0.0f; }
static int while_pinched(void) { return hs.kept > 1.0f; }
void app_say(const char *a, const char *b);
static void shapes(float dt)
{
    uint32_t s, k;
    const uint8_t sh = set.mode == M_HAND && pl.here ? ph.shape : 0;
    if (set.mode != M_HAND || !P(P_PINCH))
        let_go();
    if (P(P_PINCH) == 1)
        hs.frozen = 0;
    else
        hs.held = 0;
    if ((hs.t += dt) >= 0.045f && pl.here && sh != 7u) {
        hs.t = 0.0f, k = hs.w++ & 7u, hs.x[k] = pl.x;
        for (s = 0; s < SRC_N; s++)
            hs.src[k][s] = pl.src[s];
    }
    if (sh && sh != 7u && !hs.held)
        hs.n = sh == 1u ? 0u : sh >= 5u ? 4u : (uint8_t)(sh - 1u);
    if (hs.kept > 0.0f && !pl.here)
        hs.kept = 0.0f;                  /* (taken away: it stays) */
    else if (hs.kept > 0.0f && sh == 7u)
        hs.kept += dt;
    else if (hs.kept > 0.0f && sh) {
        if (while_pinched())
            let_go(), app_say(P(P_PINCH) == 1 ? "LET GO" : "MELTING", "");
        hs.kept = 0.0f;
    }
    if (sh == 7u && hs.was != 7u && P(P_PINCH)) {
        uint8_t *f = P(P_PINCH) == 1 ? &hs.held : &hs.frozen;
        *f ^= 1u;
        hs.kept = *f ? 0.001f : 0.0f;
        if (hs.held) {
            k = hs.w >= 6u ? (hs.w - 5u) & 7u : 0u;
            hs.hx = hs.w ? hs.x[k] : pl.x;
            for (s = 0; s < SRC_N; s++)
                hs.hsrc[s] = hs.w ? hs.src[k][s] : pl.src[s];
        }
        app_say(P(P_PINCH) == 1 ? hs.held ? "HELD" : "LET GO" : hs.frozen ? "FROZEN" : "MELTING", "");
    }
    if (sh)                              /* (a hand that leaves pinched and comes back pinched hasn't pinched again) */
        hs.was = sh;
}
static uint32_t chord_n;                 /* CHOIR's chord: its notes, low to high; the key it stands on */
static uint8_t chord[AIR_KEYS], chord_root;
static uint32_t chord_from;              /* and the keys that made it */
static void cat(char *d, const char *s);
#include "song.inc"
#include "track.inc"
static void strum_word(uint32_t c, uint32_t v)       /* from the phone: 114 a chord chosen (127 the next), 115 a strum begins, 116 its page has strings */
{
    if (c == 114u) sg.want = (uint8_t)v;
    else if (c == 115u) st_when = plat_ms(), sg.stroke = 1, sg.hold = P(P_SNXT) == 1;
    else sg.knows = 1;
}
static void chord_find(uint32_t scale)
{
    static uint32_t was, newest, t_new;
    static uint8_t alone;
    const uint32_t now = plat_ms();
    static uint8_t slot[AIR_KEYS];       /* each voice's note, and whether it sings */
    static uint8_t on;
    uint8_t want[AIR_KEYS], best[AIR_KEYS] = {0};
    const int32_t key = P(P_SCALE) == SCALE_N - 1 ? 0 : P(P_KEY);
    uint32_t k, n = 0, m = 0, cost, least = ~0u, a, b, c, d;
    air_ctl_t *t = &ctl[!ctl_i];
    if (keys_held & ~was)                /* (which key came last, and was it on its own?) */
        newest = keys_held & ~was, alone = (int32_t)(now - t_new) > 150, t_new = now;
    if ((keys_held & ~was) || !P(P_CHOLD) || (keys_held != was && keys_held == newest && alone))
        chord_from = keys_held;          /* a new key makes a new chord, of all that are down. Letting go leaves it, if IT STAYS; but played one
                                          * after another, overlapping, each key is its own chord once the one before is up */
    was = keys_held;
    for (k = 0; k < NKEYS; k++)
        m += chord_from >> k & 1u;
    for (k = 0; k < NKEYS && n < AIR_KEYS; k++)
        if (chord_from >> k & 1u)
            want[n++] = (uint8_t)key_note(k);
    if (n)
        chord_root = want[0];
    if (song_on()) {                     /* the song's: spread as one key's are. Of five notes the fifth above the root is left out */
        const int32_t full = sg.n > (int32_t)AIR_KEYS;
        chord_root = (uint8_t)(key_note(0) + (int32_t)((sg.root + 7u) % 12u));
        for (n = 0, k = 0; k < (uint32_t)sg.n && n < AIR_KEYS; k++)
            if (!(full && sg.by[k] == 7.0f))
                want[n++] = (uint8_t)(chord_root + (int32_t)sg.by[k]);
    } else if (!choir() && !P(P_BY)) {   /* STRUM, and the hand has the notes: its chord stands on the hand's own */
        static float on_ = -1.0f;
        float by[5];
        chord_root = (uint8_t)(air_pull(pl.note, scale & 0xFFFu ? scale : 0xFFFu, key, 1.0f, &on_) + 0.5f);
        n = (uint32_t)air_chord(scale, key, (float)chord_root, CH_TRIAD, by);
        for (k = 0; k < n; k++)
            want[k] = (uint8_t)(chord_root + (int32_t)(by[k] + 0.5f));
        chord_n = 0, m = 0;
    } else if (!choir() && !n) {         /* STRUM by the keys, and none pressed yet: the key's own chord */
        m = 1u, want[0] = (uint8_t)(key_note(0) + (P(P_KEY) + 7) % 12);
    }
    if (!song_on() && m == 1u && (P(P_CCHD) || !choir())) {      /* one key: a chord of the scale on it */
        static const uint8_t CH[6] = {0, CH_TRIAD, CH_SEVENTH, CH_NINTH, CH_SUS, CH_FIFTHS};
        float by[5], on_ = -1.0f, r = (scale & 0xFFFu) && P(P_SCALE) != SCALE_N - 1 ? air_pull((float)want[0], scale, key, 1.0f, &on_) : (float)want[0];
        const int c_ = air_chord(P(P_SCALE) == SCALE_N - 1 ? 0u : scale, key, r, CH[P(P_CCHD) ? P(P_CCHD) : 1], by);
        chord_root = (uint8_t)(r + 0.5f);
        for (n = 0; n < (uint32_t)c_ && n < AIR_KEYS; n++)
            want[n] = (uint8_t)(chord_root + (int32_t)(by[n] + 0.5f));
    }
    if (choir() && (song_on() || (m == 1u && P(P_CCHD)))) {
        if (P(P_CSPR) && n > 2u)
            want[1] = (uint8_t)(want[1] + 12u);
        if (P(P_CSPR) == 2 && n > 3u)
            want[3] = (uint8_t)(want[3] + 12u);
        if (n < AIR_KEYS)                /* three notes: the fourth voice sings the root below */
            want[n++] = (uint8_t)(chord_root - 12u);
        else if (P(P_CSPR) == 2)
            want[0] = (uint8_t)(want[0] - 12u);
    }
    chord_n = n;
    for (k = 0; k < n; k++) {            /* (kept low to high, to be named and drawn) */
        for (a = k; a && chord[a - 1u] > want[k]; a--)
            chord[a] = chord[a - 1u];
        chord[a] = want[k];
    }
    if (!choir())
        return;                          /* (STRUM's: no voice holds it) */
    /* each voice goes to the note nearest to it: of the 24 ways, the one with the least moving */
    for (a = 0; a < 4u && n; a++) for (b = 0; b < 4u; b++) for (c = 0; c < 4u; c++) {
        uint32_t w[4];
        d = 6u - a - b - c;
        if (a == b || a == c || b == c)
            continue;
        w[0] = a, w[1] = b, w[2] = c, w[3] = d;
        for (cost = 0, k = 0; k < 4u; k++) {
            const int32_t mv = w[k] < n && (on >> k & 1u) ? (int32_t)want[w[k]] - slot[k] : 0;
            cost += (uint32_t)(mv * mv);
        }
        if (cost < least)
            for (least = cost, k = 0; k < 4u; k++)
                best[k] = (uint8_t)w[k];
    }
    for (k = 0; k < AIR_KEYS; k++) {
        const int s = n && best[k] < n;
        if (s)
            slot[k] = want[best[k]];
        on = (uint8_t)(s ? on | 1u << k : on & ~(1u << k));
        for (a = 0; a + 1u < chord_n && chord[a] != slot[k]; a++)
            ;                            /* (its place in the chord, from below: the first finger lets in the lowest) */
        t->held[k] = s ? 0x200u | (fingers() && a >= hs.n ? 0u : 0x100u) | slot[k] : t->held[k] & 0x7Fu;
    }
}
static const char *jname(uint32_t d);
static int hears(int32_t v) { return P(P_VOICE) == v || P(P_V2) == v + 1; }
static uint32_t in_btn(void);
#include "paint.inc"
static float mods[D_N];
/* roll and side go two ways from the middle. Left does the opposite of right, or the same: chosen, or where there's no less to have */
static int two_way(uint32_t s) { return s == SRC_ROLL || s == SRC_SIDE; }
static int room(uint32_t d)              /* the control a job moves, where that is a level of 0 to 100%; or -1 */
{
    return d == D_BRIGHT ? P_BRIGHT : d == D_VOWEL ? P_VOWEL : d == D_ECHO ? P_ECHO : d == D_SPACE ? P_SPACE : d == D_SHIM ? P_SHIM : d == D_SIZE ? P_SIZE : d == D_WHISP ? P_WHISP : d == D_BUSY ? P_BUSY : d == D_TCHG ? P_TCHG : d == D_WILD ? P_WILD : -1;
}
static int same_forced(uint32_t s)
{
    const uint32_t d = (uint32_t)P(P_M0 + 2 * s);
    return d == D_VIB || (room(d) >= 0 && P(P_M0 + 2 * s + 1) > 0 && !P((uint32_t)room(d)));
}
static int same_way(uint32_t s) { return (set.same >> (s == SRC_SIDE) & 1u) || same_forced(s); }
#define DEST(p, d) fm_clampf(PF(p) + mods[d], 0.0f, 1.0f)
static void notes(float dt)
{
    const int32_t low = 12 * (P(P_OCT) + 1) + P(P_KEY);
    uint32_t s, scale = P(P_SCALE) == SCALE_N - 1 ? (uint32_t)held_scale() : AIR_SCALE[P(P_SCALE)], w = !ctl_i;
    air_ctl_t *c = &ctl[w];
    float x, n, vib, vol = 1.0f, gate, real[SRC_N], real_x;
    int quick = 0;
    int here;
    shapes(dt);
    paint(dt);
    real_x = pl.x;
    for (s = 0; s < SRC_N; s++)
        real[s] = pl.src[s];
    if (hs.held) {                         /* a pinch holds it: all is as it was, whatever the hand does now */
        pl.x = hs.hx;
        for (s = 0; s < SRC_N; s++)
            pl.src[s] = hs.hsrc[s];
    }
    here = pl.here || pl.low || hs.held || painting();         /* (a drawing is heard as it is drawn, hand or no hand) */
    x = painting() && !pl.t_here ? 0.5f : pl.x;       /* (nobody has played yet: a drawing is heard at the middle) */
    n = note_at(x, scale, &pl.on_note);
    pl.speed += (fm_fabsf(by_keys() ? (x - pl.x_was) * 24.0f : n - pl.note) / dt - pl.speed) * (dt / (dt + 0.08f));
    pl.still = pl.speed < 3.0f ? pl.still + dt : 0.0f;
    pl.note = n, pl.x_was = x;
    for (s = 0; s < D_N; s++)
        mods[s] = 0.0f;
    for (s = 0; s < SRC_N; s++) {
        const uint32_t d = (uint32_t)P(P_M0 + 2 * s);
        const float a = PF(P_M0 + 2 * s + 1), v = two_way(s) && same_way(s) ? fm_fabsf(pl.src[s]) : pl.src[s];
        if (d == D_NONE || a == 0.0f || !src_has(s))     /* (a job kept for another way of playing waits for it) */
            continue;
        if (s == SRC_MAIN && !pl.t_here)
            continue;                    /* (no hand or phone yet: the keys play as if it had no job) */
        if (s == SRC_OPEN && d == D_VOL && fingers() && choir())
            continue;                    /* (the fingers do that) */
        if (d == D_VOL) {                /* volume is taken away, never added: all of it at 1, or at 0 when the amount is negative */
            const float u = two_way(s) && !same_way(s) ? 0.5f + 0.5f * v : v;
            vol *= 1.0f - fm_fabsf(a) * (a > 0.0f ? 1.0f - u : u);
        } else if (room(d) >= 0) {       /* all of the movement is of use: its far end is the amount, or the end of the scale if that's nearer */
            const float m = a * v, b = PF((uint32_t)room(d)), top = m > 0.0f ? 1.0f - b : b, full = fm_fabsf(a);
            mods[d] += full > top ? (m > 0.0f ? 1.0f : -1.0f) * fm_fabsf(v) * top : m;
        } else {
            mods[d] += a * (s == SRC_MAIN && d == D_BEND ? 2.0f * v - 1.0f : v);   /* (the middle of the reach is in tune) */
        }
    }
    if (P(P_WTO) && P(P_WDEP)) {         /* the wobble: a slow shape, drawn or chosen, as one more movement */
        const uint32_t d = (uint32_t)P(P_WTO);
        const float a = PF(P_WDEP), u = 0.5f + 0.5f * pt.now, r = room(d) >= 0 ? PF((uint32_t)room(d)) : 0.5f;
        if (d == D_VOL)
            vol *= 1.0f - a * (1.0f - u);
        else if (room(d) >= 0)           /* around where the control stands, moved over so that all of it fits */
            mods[d] += fm_clampf(r - 0.5f * a, 0.0f, 1.0f - a) + a * u - r;
        else
            mods[d] += d == D_VIB ? a * u : a * pt.now * (d == D_BEND ? 0.25f : 0.5f);
    }
    s = (uint32_t)(set.mode == M_WAND ? P(P_VOLW) : P(P_VOLH));
    gate = painting() ? 1.0f : slide() ? fm_clampf((pl.raw - 0.35f) * 4.0f, 0.0f, 1.0f) : set.mode == M_MINI ? fm_clampf((pl.raw - (on_usb() ? 0.45f : 0.4f)) * 2.3f, 0.0f, 1.0f) : s == 0u ? 1.0f : s == 2u ? pl.src[SRC_KEYS] : set.mode == M_WAND ? (float)ph.thumb : fingers() && choir() ? 1.0f : fm_clampf((pl.src[SRC_OPEN] - 0.15f) * 3.0f, 0.0f, 1.0f);
    vib = P(P_VMODE) == 1 ? 1.0f : P(P_VMODE) == 2 ? fm_clampf((pl.still - (float)P(P_VWAIT) * 0.001f) / 0.5f, 0.0f, 1.0f) : 0.0f;
    c->note = n;
    {   /* the drums: on their own clock, or the one from outside, and the arpeggio's with them */
        const int32_t r = choir() && chord_n ? chord_root : P(P_KEY) + 57;
        busy_now = DEST(P_BUSY, D_BUSY);
        for (s = 0; s < DR_N; s++)
            c->drum.hits[s] = drum_hits(s, busy_now), c->drum.pat[s] = drum_pat(s, busy_now), c->drum.steps[s] = P(P_D0 + 3u * s + 1u), c->drum.turn[s] = P(P_D0 + 3u * s + 2u);
        shake_look(dt);
        c->shake.seed = (uint32_t)P(P_THROW), c->shake.wild = DEST(P_WILD, D_WILD), c->shake.what = P(P_SHWHAT);
        for (s = 0; s < 16u; s++)
            c->shake.kept[s] = set.kept[s];
        c->run = playing && band && music(), c->clock = mo_clock() && (!testing(0) || tst_midi);
        c->drum.on = playing && band && P(P_DRON), c->drum.kit = P(P_KIT), c->drum.mask = P(P_FING) == 2 && set.mode == M_HAND ? (1u << hs.n) - 1u : 15u;
        c->drum.level = PF(P_DLEV) * PF(P_DLEV) * 1.45f, c->drum.duck = PF(P_DUCK), c->drum.send = PF(P_DSEND);
        c->drum.swing = PF(P_ASWG) * 0.34f, c->drum.key = (float)(57 + (r + 120 - 57) % 12), c->drum.step_s = 15.0f / (float)P(P_ATMP);
    }
    c->choir = choir(), c->punch = PF(P_PUNCH), c->hand = 2.0f * PF(P_HAND);
    track_run(dt);
    song_run(dt, c->level > 0.01f || tr.now);
    if (P(P_SCALE) == SCALE_N - 1 && song_on())
        scale = sg.mask;
    if (choir() || strings())
        chord_find(scale);
    else
        chord_from = chord_n = 0;        /* (CHOIR always begins with no chord) */
    c->strum = strings() != 0, c->pluck = playing ? vol * vol : 0.0f;
    if (strings())
        strum_hand(dt), strings_tune(!song_on() && !P(P_BY));
    if (!sg.stroke)
        sg.hold = 0;
    if (set.mode == M_MINI && !choir() && !slide() && !arp_on()) {        /* a key pressed is a new note of its own: the hand's fades out under it, and waits a moment after it, so that a finger lifting isn't heard */
        static float took;
        if (keys_held)
            took = 0.25f;
        if (took > 0.0f || tk.off || tk.rest)
            took -= dt, gate = 0.0f, quick = 1;
    }
    if (by_keys() && !choir())             /* the keys play the notes: an arpeggio sounds while one is held, hand or no hand */
        c->level = !playing ? 0.0f : arp_on() && (keys_held || song_on()) ? vol * vol : strings() && here ? gate * vol * vol : 0.0f;
    else
        c->level = playing && here && (!choir() || (chord_n && (!fingers() || hs.n))) ? gate * vol * vol : 0.0f;
    c->up_s = (float)P(P_GLUP) * 0.001f, c->down_s = (float)P(P_GLDN) * 0.001f;
    c->rise_s = (float)P(P_RISE) * 0.001f, c->fall_s = (float)P(P_FALL) * 0.001f;
    if (quick)
        c->fall_s = fm_minf(c->fall_s, 0.09f);
    c->vib_st = vib * PF(P_VDEPTH) + fm_clampf(mods[D_VIB], 0.0f, 1.0f) * 1.0f;
    c->vib_hz = (float)P(P_VRATE) * 0.1f;
    c->bend = fm_clampf(mods[D_BEND], -1.0f, 1.0f) * 12.0f;
    c->bright = DEST(P_BRIGHT, D_BRIGHT), c->vowel = DEST(P_VOWEL, D_VOWEL), c->drive = PF(P_DRIVE);
    c->size = DEST(P_SIZE, D_SIZE), c->whisper = DEST(P_WHISP, D_WHISP), c->blend = PF(P_BLEND);
    c->echo = DEST(P_ECHO, D_ECHO), c->space = DEST(P_SPACE, D_SPACE), c->shimmer = DEST(P_SHIM, D_SHIM);
    c->echo_s = (float)P(P_ETIME) * 0.001f;
    c->keys = PF(P_KEYS) * (choir() ? 1.6f : by_keys() ? 1.6f * vol * vol : 1.0f);
    c->voice = P(P_VOICE), c->two.voice = P(P_V2), c->two.to = P(P_V2TO), c->two.keys = by_keys() && !choir(), c->two.level = PF(P_V2LV);
    c->two.bright = fm_clampf(PF(P_V2BR) + mods[D_BRIGHT], 0.0f, 1.0f);
    {   /* the arpeggio: its chord stands on the air's note, held to the scale; or on a key, when the air sets the speed */
        static uint8_t last_key;
        float hurry = fm_clampf(mods[D_ASPD], -1.0f, 1.0f) * 2.0f, step;
        for (s = 0; s < NKEYS; s++)
            if (keys_held >> s & 1u)
                last_key = (uint8_t)(s + 1u);
        c->arp.pat = strings() ? 0 : P(P_APAT), c->arp.chord = P(P_ACHD), c->arp.octs = P(P_AOCT);
        c->arp.key = P(P_SCALE) == SCALE_N - 1 ? 0 : P(P_KEY), c->arp.scale = scale;
        if (P(P_AAIR) && !strings())
            hurry += pl.x * 3.0f - 1.0f;     /* half as fast at the low end, four times at the high */
        if ((P(P_AAIR) && !strings()) || by_keys())
            n = choir() && chord_n ? (float)chord_root : last_key && !song_on() ? (float)key_note(last_key - 1u) : (float)(low + 12);
        if (by_keys())
            c->note = n;                 /* (the voice under an arpeggio stays with the key, not the free hand) */
        c->arp.root = scale & 0xFFFu ? air_pull(n, scale, c->arp.key, 1.0f, &pl.arp_on) : n;
        c->arp.n = song_on() ? sg.n : 0;
        if (c->arp.n) {                  /* the song's chord, in the octave nearest to the hand */
            const float up = (float)sg.root - n;
            c->arp.root = (float)sg.root - 12.0f * (float)(int32_t)(up / 12.0f + (up < 0.0f ? -0.5f : 0.5f));
            for (s = 0; s < 5u; s++)
                c->arp.tone[s] = sg.by[s];
            if (by_keys() && !choir())
                c->note = c->arp.root;   /* (the keys choose its chords: the voice under them has their roots) */
        }
        step = 60.0f / ((air_clock_bpm() > 0.0f ? air_clock_bpm() : (float)P(P_ATMP)) * (float)ASPD_N[P(P_ASPD)]) * fm_exp2f(-hurry);
        c->arp.step_s = fm_clampf(step, 0.02f, 4.0f);
        c->arp.grid = fm_fabsf(hurry) < 0.02f && !P(P_AAIR) ? ASPD_N[P(P_ASPD)] : 0;   /* (a hand on the speed leaves a clock's grid) */
        c->arp.hits = ARHY[P(P_ARHY)][0], c->arp.steps = ARHY[P(P_ARHY)][1];
        c->arp.swing = PF(P_ASWG) * 0.34f, c->arp.len = fm_clampf(PF(P_ALEN) + mods[D_ALEN], 0.05f, 2.0f);
        c->arp.ring = (float)P(P_ARING) * 0.001f, c->arp.level = PF(P_ALEV) * 1.1f, c->arp.lead = PF(P_ALEAD), c->arp.accent = PF(P_AACC);
        c->arp.change = hs.held ? 0.0f : DEST(P_TCHG, D_TCHG), c->arp.loop = P(P_TLOOP);      /* (a pinch locks it) */
    }
    for (s = 0; s < AIR_KEYS; s++) {
        const uint32_t k = k_slot[s];
        if (!choir())
            c->held[s] = k && !slide() && !((song_on() || (strings() && P(P_BY))) && !song_page()) && (keys_held >> (k - 1u) & 1u) ? 0x100u | (uint32_t)key_note(k - 1u) : c->held[s] & 0x7Fu;
        ctl[!w].held[s] = c->held[s];
    }
    track_play(c);
    for (s = 0; s < AIR_KEYS; s++)
        ctl[!w].held[s] = c->held[s];
    c->freeze = hs.frozen;
    pl.x = real_x;
    for (s = 0; s < SRC_N; s++)
        pl.src[s] = real[s];
    ctl_i = w;
}

#ifdef PLAT_WEB
int tw_paint(void), tw_wave(int i), tw_song(int i);
int tw_song(int i)                       /* 0: strings, + 64 with a song; 1: the chord now; then a root and a kind for each of the eight, 0 left out */
{
    const place_t e = i > 1 && song_on() ? place_at((uint32_t)(i - 2) >> 1 & 7u) : (place_t){0, 0, 0, 0, 0};
    return i == 0 ? strings() | (song_on() ? 64 : 0) : i == 1 ? (song_on() ? sg.at + 1 : 0) : !e.kind ? 0 : i & 1 ? (int)kind_of(place_mask(&e)) : e.root;
}
int tw_paint(void) { return paint_page(); }
int tw_wave(int i) { return ((int)shape_pt((uint32_t)(paint_page() ? paint_page() - 1 : 0), (uint32_t)i & 63u) + 128) >> 1; }
#endif
#ifdef PLAT_HOST                         /* (the simulator stamps MIDI by the wall clock, but runs by its own: AE FM1's midi_when) */
static uint32_t rendered;
static uint32_t midi_when(void) { return (uint32_t)((uint64_t)rendered * 24000000u / 44118u); }
#else
static uint32_t midi_when(void) { return plat_midi_in_t24(); }
#endif
#ifdef PLAT_WEB
static int plat_out_tight(void) { return 0; }
static int plat_out_full(void) { return 0; }
#else
static int plat_out_tight(void) { return plat_midi_out_room(TO_USB) < 16u; }     /* (the notes come first) */
static int plat_out_full(void) { return !plat_midi_out_room(TO_USB); }
#endif
#include "midi_in.inc"
#include "midi_out.inc"
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float l[APP_BLOCK], r[APP_BLOCK], g;
    const float to = mo_own() ? (float)master_q12 / 4096.0f * 8000000.0f : 0.0f;
    uint32_t i, pkt;
    int port;
    while (plat_midi_in(&pkt, &port))
        if (port == PORT_BLE)
            phone_msg(pkt);
        else
            midi_msg(pkt, port);
    for (i = st_w - st_r > 5u ? 2u : 1u; i && st_r != st_w && !(sg.hold && ctl[ctl_i].strum); i--) {      /* one string a block, 6 ms: those that came in one packet are still heard one by one */
        const uint32_t q = st_q[st_r & 31u];
        if (ctl[ctl_i].strum && playing && st_note[q])
            air_pluck((float)st_note[q], (float)st_v[st_r & 31u] / 127.0f, 0), st_t[q] = plat_ms() | 1u;
        st_r = st_r + 1u;
    }
    if (tr.ping_v) {
        if (playing)
            air_pluck((float)tr.ping, (float)tr.ping_v / 127.0f * (float)tr.ping_mix * 0.01f, 1);
        tr.ping_v = 0;
    }
    air_render(l, r, n, &ctl[ctl_i]);
    clock_out(n);
    midi_out(n, &ctl[ctl_i]);
#ifdef PLAT_HOST
    rendered += n;
#endif
    for (i = 0; i < n; i++) {
        g += (to - g) * 0.004f;
        lr[2 * i] = (int32_t)(l[i] * g);
        lr[2 * i + 1] = (int32_t)(r[i] * g);
    }
}
void app_panic(void) { ctl[0].level = ctl[1].level = 0.0f; air_hush(); }

/* ------------------------------------------------------------------------------------------------- settings --- */
static void par_range(uint32_t p, int32_t *lo, int32_t *hi)
{
    if (ISMOD(p))
        *lo = (p - P_M0) & 1u ? -100 : 0, *hi = (p - P_M0) & 1u ? 100 : D_N - 1;
    else
        *lo = PAR[p].lo, *hi = PAR[p].hi;
}
static int16_t par_def(uint32_t p) { return ISMOD(p) ? MOD_DEF[(p - P_M0) / 2u][(p - P_M0) & 1u] : PAR[p].def; }
static void choir_jobs(void)             /* CHOIR leaves tilt or height free: it starts with a job, to be heard at once */
{
    const uint32_t vol = set.mode == M_HAND ? SRC_OPEN : SRC_MAIN;
    if (choir() && !P(P_M0) && !P(P_M0 + 1)) {
        const int bright = vol != SRC_MAIN && P(P_M0 + 2 * vol) == D_VOL && P(P_VOICE) != V_SINE;
        set.p[P_M0] = bright ? D_BRIGHT : D_VOL, set.p[P_M0 + 1] = bright ? 60 : 70, set.own |= 2u;
    } else if (!choir() && set.own & 2u) {
        set.p[P_M0] = D_NONE, set.p[P_M0 + 1] = 0, set.own &= (uint8_t)~2u;
    }
}
/* a track brings its own drums, tempo and fingers, which are otherwise yours: they come back with the next sound that is none */
static int lent(uint32_t p) { return (p >= P_DRON && p < P_TCHG) || p == P_KEYS || p == P_ATMP || p == P_FING || p == P_PINCH || p == P_WILD || p == P_PUNCH || p == P_TRACK; }
static int16_t yours[P_N];
static uint8_t have;
static void sound_load(uint32_t s)
{
    uint32_t p, i;
    int track = 0;
    const int16_t genre = is_genre() ? P(P_TRACK) : 0;
    gen_leave();
    for (i = 0; i < SETS && SOUND[s].set[i][0] >= 0; i++)
        track |= SOUND[s].set[i][0] == P_TRACK;
    for (p = 0; p < P_N; p++)
        if (lent(p)) {
            if (track && !(set.own & 8u))
                yours[p] = P(p);
            else if (set.own & 8u)       /* (switched off meanwhile, only their starts are known) */
                set.p[p] = have ? yours[p] : par_def(p);
        }
    have = (uint8_t)track;
    if (genre)                           /* (it plays on, under the next sound) */
        set.p[P_TRACK] = genre;
    if (track)
        set.p[P_BY] = 0;
    if (set.own & 1u)                    /* (CHOIR came with the last sound, and goes with it. Chosen by hand it stays) */
        set.p[P_BY] = 0;
    if (set.own & 4u)                    /* (so do STRUM and its song) */
        set.p[P_STRUM] = 0, set.p[P_SONG] = 0, set.p[P_SNXT] = PAR[P_SNXT].def;
    set.own = track ? 8u : 0u;
    let_go();
    for (i = 0; i < SETS && SOUND[s].set[i][0] >= 0; i++)
        if (SOUND[s].set[i][0] == P_STRUM && !P(P_STRUM) && !P(P_SONG))
            set.own |= 4u;
    for (i = 0; i < SETS && SOUND[s].set[i][0] >= 0; i++)
        if (SOUND[s].set[i][0] == P_BY && P(P_BY) != 2)
            set.own |= 1u;
    for (p = 0; p < P_N; p++) {
        for (i = 0; i < sizeof MINE && MINE[i] != p; i++)
            ;
        if (i == sizeof MINE && !(p >= P_DRON && p < P_TCHG) && (p < P_WILD || (p >= P_WTO && p < P_STEADY)))      /* (the drums, SHAKE, MIDI OUT and what you drew are yours: a sound leaves them) */
            set.p[p] = par_def(p);
    }
    for (i = 0; i < SETS && SOUND[s].set[i][0] >= 0; i++)
        if ((SOUND[s].set[i][0] != P_SONG && SOUND[s].set[i][0] != P_SNXT) || set.own & 4u || !P(P_SONG))      /* (a song you chose stays) */
            set.p[SOUND[s].set[i][0]] = SOUND[s].set[i][1];
    if (is_genre())
        gen_enter(0);
    else if (P(P_TRACK))
        tr.now = 0;                      /* (from its beginning) */
    song_show();
    set.sound = (uint8_t)s;
    choir_jobs();
    set_dirty = 1;
}
static void defaults(void)
{
    uint32_t p;
    for (p = 0; p < P_N; p++)
        set.p[p] = par_def(p);
    for (p = 0; p < 2u; p++)
        set.lo[p] = LO_DEF[p], set.hi[p] = HI_DEF[p];
    set.magic = SET_MAGIC, set.ver = SET_VER, set.n = P_N, set.mode = M_WAND, set.same = 0, set.own = 0, set.build = TW_BUILD;
    for (p = 0; p < 16u; p++)
        set.kept[p] = 0;
    sound_load(0);
    set_dirty = 0;
}
void app_init(void)
{
    uint32_t p;
    int32_t lo, hi;
    _Static_assert(P_N <= 128, "set.p has 128 places, and USB counts them in 7 bits: this was the last");
    air_init();
    const int got = plat_store_load(OBJ_SET, &set, sizeof set);
    if (got != (int)sizeof set || set.magic != SET_MAGIC || set.ver != SET_VER || set.n > P_N || set.mode >= M_N || set.sound >= NSOUND || set.build != TW_BUILD) {
        /* none, or another build's: every build starts afresh. What makes it easier to read or to play stays, for whoever needs it */
        const int old = got >= 24 + 2 * (P_COLOR + 1) && set.magic == SET_MAGIC && set.n > P_COLOR && set.n <= 128u;
        const uint16_t set_was = got > 0 ? set.ver : 0u;    /* (drawings are kept too, from build to build: SHAPE, YOURS) */
        static const uint8_t STAY[6] = {P_PRINT, P_COLOR, P_STEADY, P_MOTION, P_HOLD, P_SHWHAT};
        const uint32_t had = old ? set.n : 0u;
        int16_t was[6];
        for (p = 0; p < 6u; p++)
            was[p] = STAY[p] < had ? set.p[STAY[p]] : -1;
        defaults();
        if (got < (int)sizeof set || set_was != 3u)
            memset(set.draw, 0, sizeof set.draw), memset(set.song, 0, sizeof set.song);
        for (p = 0; p < 6u; p++)
            if (was[p] >= 0 && was[p] <= PAR[STAY[p]].hi)
                set.p[STAY[p]] = was[p];
    } else {
        for (p = 0; p < P_N; p++) {      /* a control newer than the save, or a value out of its range: its start */
            par_range(p, &lo, &hi);
            if (p >= set.n || set.p[p] < lo || set.p[p] > hi)
                set.p[p] = par_def(p);
        }
        set.n = P_N;
        for (p = 0; p < 2u; p++)
            if (!(fm_fabsf(set.hi[p] - set.lo[p]) > 2.0f) || !(fm_fabsf(set.hi[p]) < 200.0f) || !(fm_fabsf(set.lo[p]) < 200.0f))
                set.lo[p] = LO_DEF[p], set.hi[p] = HI_DEF[p];
    }
    song_show();
    pl.on_note = pl.arp_on = -1.0f;
    ctl[0].voice = ctl[1].voice = V_VALVE;
    ctl[0].echo_s = ctl[1].echo_s = 0.3f;
    ctl[0].note = ctl[1].note = 57.0f;
}

/* ---------------------------------------------------------------------------------------- words and screens --- */
#define NONE 255u
typedef struct { const char *name; uint8_t btn, k[4]; } page_t;
/* every control has one page, and what has its own knob or buttons on the panel (ALGORITHM, SELECT, OCT) has none. In the order a button turns them.
 * Each button asks one thing: HOME how you play, EDIT what it sounds like, ENV how a note begins, slides and ends, SEQ what plays along. (The numbers
 * are what USB says: they stay, whatever the order.) */
enum { PG_HOME, PG_SOUND, PG_TWO, PG_CHOIR, PG_PAINT, PG_GLIDE, PG_REACH, PG_FADE, PG_FING, PG_VIB, PG_CTL, PG_WOB, PG_FX, PG_OUT, PG_ARP, PG_FEEL, PG_AMIX, PG_TUR, PG_DRUM, PG_PAT, PG_SHAKE, PG_TRACK, PG_PHONE, PG_MIDI, PG_STRUM, PG_SONG, PG_CHORDS, PG_N };
static const page_t PAGE[PG_N] = {
    {"PLAY", B_HOME, {P_RANGE, P_SCALE, P_PULL, P_BY}}, {"SOUND", B_EDIT, {P_BRIGHT, P_VOWEL, P_SIZE, P_WHISP}}, {"TWO SOUNDS", B_EDIT, {P_V2, P_V2TO, P_V2LV, P_V2BR}},
    {"CHOIR", B_HOME, {P_CCHD, P_CSPR, P_CHOLD, P_BLEND}}, {"PAINT", B_EDIT, {P_PLACE, P_SH0, NONE, NONE}},
    {"GLIDE", B_ENV, {P_GLUP, P_GLDN, NONE, NONE}}, {"REACH", B_HOME, {P_CURVE, P_DIR, P_RESP, P_STEADY}},
    {"FADE", B_ENV, {P_VOLW, P_RISE, P_FALL, P_KEYS}}, {"FINGERS", B_HOME, {P_FING, P_PINCH, NONE, NONE}},
    {"VIBRATO", B_LFO, {P_VMODE, P_VDEPTH, P_VRATE, P_VWAIT}}, {"MOD MATRIX", B_LFO, {NONE, NONE, NONE, NONE}}, {"WOBBLE", B_LFO, {P_WTO, P_WDEP, P_WTIME, P_SH0 + 4}},
    {"ECHO + SPACE", B_FX, {P_ECHO, P_ETIME, P_SPACE, P_SHIM}}, {"DRIVE + PUNCH", B_FX, {P_DRIVE, P_PUNCH, P_DSEND, P_HAND}},
    {"ARPEGGIO", B_ARP, {P_APAT, P_ASPD, P_ACHD, P_AOCT}}, {"ARP FEEL", B_ARP, {P_ALEN, P_ARHY, P_ARING, P_AACC}}, {"ARP MIX", B_ARP, {P_ALEV, P_ALEAD, P_AAIR, NONE}}, {"TURING", B_ARP, {P_TCHG, P_TLOOP, NONE, NONE}},
    {"DRUMS", B_SEQ, {P_BUSY, P_DLEV, P_DUCK, P_KIT}}, {"DRUM PATTERN", B_SEQ, {NONE, P_D0, P_D0 + 1, P_D0 + 2}}, {"SHAKE", B_SEQ, {P_WILD, P_THROW, P_SHWHAT, P_KEPT}}, {"TRACK + TIME", B_SEQ, {P_TRACK, NONE, P_ATMP, P_ASWG}},
    {"PHONE + SCREEN", B_GLO, {P_PRINT, P_COLOR, P_MOTION, P_HOLD}}, {"MIDI OUT", B_GLO, {P_MOUT, P_MCH, P_MOWN, P_MSOLO}},
    {"STRUM", B_HOME, {P_STRUM, P_ALEV, P_ARING, P_ALEAD}}, {"SONG", B_SEQ, {P_SONG, P_SNXT, P_SORD, NONE}}, {"SONG CHORDS", B_SEQ, {P_CPL, P_CRT, P_CKD, P_CLN}},
};
/* the order a button turns them in. Those that come and go are last of their button, so the others keep their places */
static const uint8_t ORDER[PG_N] = {PG_HOME, PG_REACH, PG_STRUM, PG_FING, PG_CHOIR, PG_SOUND, PG_TWO, PG_PAINT, PG_FADE, PG_GLIDE, PG_VIB, PG_CTL, PG_WOB, PG_FX, PG_OUT,
    PG_ARP, PG_FEEL, PG_AMIX, PG_TUR, PG_TRACK, PG_DRUM, PG_PAT, PG_SHAKE, PG_SONG, PG_CHORDS, PG_PHONE, PG_MIDI};
static int page_open(uint32_t page)      /* a page is there when it can do something */
{
    return page == PG_STRUM ? set.mode != M_MINI : page == PG_FING ? set.mode == M_HAND : page == PG_CHOIR ? choir() : page == PG_TUR ? P(P_APAT) == ARP_TURING : page == PG_CHORDS ? P(P_SONG) != 0 : 1;
}
static uint32_t page_at(uint32_t btn, uint32_t n, uint32_t *all)     /* a button's page n (0 the first), and how many it has now */
{
    uint32_t i, k = 0, g = PG_HOME;
    for (i = 0; i < PG_N; i++)
        if (PAGE[ORDER[i]].btn == btn && page_open(ORDER[i])) {
            if (k == n)
                g = ORDER[i];
            k++;
        }
    if (all)
        *all = k;
    return g;
}
static uint32_t page_no(uint32_t page)   /* which of its button's it is, from 0 */
{
    uint32_t n, all;
    for (n = 0, page_at(PAGE[page].btn, 0, &all); n < all && page_at(PAGE[page].btn, n, 0) != page; n++)
        ;
    return n;
}
static struct {
    char msg[2][24];
    uint32_t until, btn, keys;
    uint8_t drum;                        /* PATTERN's own choice */
    uint8_t page, src, teach, big;       /* src: CONTROLS' own choice; teach: 1 asks for the low end, 2 the high */
    uint8_t big_p;                       /* the control just turned, shown large */
    uint32_t t_knob;                     /* when, | 1; and which, for the page's boxes and its line of help */
    uint8_t knob_p, zoom;                /* zoom: GLO is held, for a look in the other print */
} ui;
static int song_page(void) { return ui.page == PG_CHORDS; }
static int paint_page(void) { return ui.page == PG_WOB ? 5 : ui.page == PG_PAINT ? 1 + P(P_PLACE) : 0; }
static void cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }
static void num(int32_t v, char *b)      /* appended */
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    while (*b)
        b++;
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}
void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[52] = "";
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.until = plat_ms() + 1600u;
    ui.big = 0;
    if (say_on()) {
        cat(t, ui.msg[0]);
        cat(t, " ");
        cat(t, ui.msg[1]);
        say_it(t);
    }
}
static const char *src_name(uint32_t s) { return s == SRC_MAIN ? slide() ? "SLIDE" : set.mode == M_WAND ? "TILT" : "HEIGHT" : s == SRC_ROLL && set.mode == M_HAND ? "HAND ROLL" : SRC_NAME[s]; }
static uint32_t src_next(uint32_t s, int32_t e)
{
    int32_t k = (int32_t)s;
    do
        k += e;
    while (k >= 0 && k < SRC_N && !src_has((uint32_t)k));
    return k >= 0 && k < SRC_N ? (uint32_t)k : s;
}
/* movement s sent to a control that goes from 0 to 100%: from where to where it takes it, in that control's own numbers. 0: its job is no such control */
static int takes(uint32_t s, int32_t *from, int32_t *to)
{
    const uint32_t d = (uint32_t)P(P_M0 + 2u * s);
    const int32_t a = P(P_M0 + 2u * s + 1u), up = a > 0 ? a : 0, dn = a < 0 ? -a : 0, n = up + dn;
    int32_t r;
    if (d == D_VOL) {
        *from = 100 - up, *to = 100 - dn;
        return 1;
    }
    if (d != D_ALEN && room(d) < 0)
        return 0;
    r = d == D_ALEN ? P(P_ALEN) : P((uint32_t)room(d));
#define LIM_(v) ((v) < 0 ? 0 : d != D_ALEN && (v) > 100 ? 100 : (v))
    *from = two_way(s) && !same_way(s) ? LIM_(r - (a > 0 ? n : -n)) : r, *to = LIM_(r + a);
    return 1;
}
static uint32_t knob(uint32_t k)         /* what knob k does on this page: a parameter, or NONE */
{
    uint32_t p = PAGE[ui.page].k[k];
    if (!src_has(ui.src))
        ui.src = SRC_MAIN;
    if (ui.page == PG_CTL)
        return k == 1u ? P_M0 + 2u * ui.src : k == 2u ? P_M0 + 2u * ui.src + 1u : NONE;
    if (ui.page == PG_PAT)
        return k ? P_D0 + 3u * ui.drum + k - 1u : NONE;
    if (ui.page == PG_PAINT && p == P_SH0)
        return P_SH0 + (uint32_t)P(P_PLACE);
    if (p == P_VOLW && set.mode != M_WAND)
        return set.mode == M_HAND ? P_VOLH : NONE;
    return p == P_RANGE ? RANGE_P : p;
}
/* the VOWEL control is each voice's own: the singer's mouth, the way through the drawn waves, what bells are made of, how damped a string is. Whose
 * it is now: the first sound's, or the second's if the first has no such thing */
static int32_t whose(const char *const *n)     /* the first sound's, or the second's if the first has no such control, or one of the track's layers'; -1 none */
{
    const int32_t a = P(P_VOICE), b = P(P_V2) - 1;
    if (n[a] || (b >= 0 && n[b]) || !P(P_TRACK))
        return n[a] ? a : b >= 0 && n[b] ? b : -1;
    const track_t *t = track_of((uint32_t)P(P_TRACK));
    const uint8_t v[4] = {choir() ? 0 : t->pad, choir() ? 0 : t->bass, arp_on() ? t->arp : 0, t->tune};
    uint32_t i;
    for (i = 0; i < 4u; i++)
        if (v[i] && n[v[i] - 1u])
            return v[i] - 1;
    return -1;
}
static int32_t vowel_of(void) { return whose(VA_NAME); }
static int32_t size_of(void) { return whose(VB_NAME); }
static int32_t whisp_of(void) { return whose(VC_NAME); }
static const char *whisp_name(void) { const int32_t v = whisp_of(); return v < 0 ? "WHISPER" : VC_NAME[v]; }
static const char *vowel_name(void) { const int32_t v = vowel_of(); return v < 0 ? "VOWEL" : VA_NAME[v]; }
static const char *size_name(void) { const int32_t v = size_of(); return v < 0 ? "SIZE" : VB_NAME[v]; }
static const char *pname(uint32_t p) { return p == P_ALEV && strings() ? "STRUM LEVEL" : ISMOD(p) ? ((p - P_M0) & 1u ? "AMOUNT" : "TO") : p == P_VOWEL ? vowel_name() : p == P_SIZE ? size_name() : p == P_WHISP ? whisp_name() : p == P_BLEND && P(P_VOICE) == V_PAINTED ? "PARTS" : PAR[p].name; }
static const char *jname(uint32_t d) { return d == D_VOWEL ? vowel_name() : d == D_SIZE ? size_name() : d == D_WHISP ? whisp_name() : D_NAME[d]; }      /* (the painted voice has no vowels: it melts from wave to wave) */
static void note_name(float n, char *t)
{
    int32_t i = (int32_t)(n + 0.5f);
    t[0] = 0;
    cat(t, NOTE[i % 12]);
    num(i / 12 - 1, t);
}
static void pval(uint32_t p, char *t)
{
    const int32_t v = P(p);
    t[0] = 0;
    if (ISMOD(p)) {
        if ((p - P_M0) & 1u) {
            const uint32_t s = (p - P_M0) / 2u, d = (uint32_t)P(p - 1u);
            int32_t from, to;
            if (!v || !d)
                cat(t, "0%");
            else if (takes(s, &from, &to))       /* in the control's own numbers, as on its own page */
                num(from, t), cat(t, "-"), num(to, t), cat(t, "%");
            else if (d == D_BEND)
                cat(t, two_way(s) || s == SRC_MAIN ? "+/-" : v > 0 ? "+" : "-"), num(((v < 0 ? -v : v) * 12 + 50) / 100, t), cat(t, " KEYS");
            else if (d == D_VIB)
                cat(t, v > 0 ? "+" : ""), num(v, t), cat(t, " CENTS");
            else                         /* ARP SPEED: how many times as fast */
                cat(t, v > 0 ? "X" : "1/"), num((int32_t)(fm_exp2f(fm_fabsf((float)v) * 0.02f) * 10.0f + 0.5f) / 10, t), cat(t, "."), num((int32_t)(fm_exp2f(fm_fabsf((float)v) * 0.02f) * 10.0f + 0.5f) % 10, t);
        } else {
            cat(t, jname((uint32_t)v));
        }
        return;
    }
    if (p == P_OCT) {                    /* as the note it starts from, whoever plays */
        note_name((float)(by_keys() ? key_note(0) : 12 * (v + 1) + P(P_KEY)), t);
        return;
    }
    if (p == P_CLN) {
        num(v, t), cat(t, v == 1 ? " TURN" : " TURNS");
        return;
    }
    if (p == P_AOCT) {
        num(v, t), cat(t, " OCT");
        return;
    }
    if (p == P_VOWEL && vowel_of() == V_BELLS) {
        cat(t, (const char *const[]){"WOOD", "GLASS", "BELL", "GONG"}[(v * 3 + 50) / 100]), cat(t, " "), num(v, t);
        return;
    }
    if (p == P_VOWEL && vowel_of() == V_WAVES) {
        num(1 + v * 7 / 100, t), cat(t, "."), num(v * 70 / 100 % 10, t);
        return;
    }
    if (p == P_SIZE && size_of() == V_WAVES) {
        cat(t, TABLE_NAME[(v * 7 + 50) / 100]);
        return;
    }
    if (p == P_SIZE && size_of() == V_ORGAN) {
        cat(t, v < 5 ? "STILL" : v < 55 ? "SLOW" : "FAST"), cat(t, " "), num(v, t);
        return;
    }
    if (p == P_VOWEL && vowel_of() != V_SINGER && vowel_of() != V_PAINTED && vowel_of() >= 0) {
        num(v, t), cat(t, "%");
        return;
    }
    if (p == P_VOWEL && vowel_of() == V_PAINTED) {             /* which of the four, and how far to the next */
        num(1 + v * 3 / 100, t), cat(t, "."), num(v * 30 / 100 % 10, t);
        return;
    }
    if (p == P_WTO) {
        cat(t, jname((uint32_t)v));
        return;
    }
    if (p == P_VOWEL) {                  /* the letter it is nearest to, and where between */
        cat(t, (const char *const[]){"A", "E", "I", "O", "U"}[(v + 12) / 25]), cat(t, "  "), num(v, t);
        return;
    }
    switch (PAR[p].fmt) {
    case F_LIST: cat(t, p == P_BY && !v ? set.mode == M_WAND ? "TILT" : "HEIGHT" : p == P_BY && slide() ? "SLIDE" : PAR[p].list[v]); break;
    case F_PCT: if (v) { num(v, t); cat(t, "%"); } else cat(t, "OFF"); break;
    case F_MS:
        if (v >= 1000) { num(v / 1000, t); cat(t, "."); num(v % 1000 / 100, t); cat(t, " S"); }
        else { num(v, t); cat(t, " MS"); }
        break;
    case F_HZ: num(v / 10, t); cat(t, "."); num(v % 10, t); cat(t, " HZ"); break;
    case F_CENT: num(v, t); cat(t, " CENTS"); break;
    case F_BPM: num(air_clock_bpm() > 0.0f ? (int32_t)(air_clock_bpm() + 0.5f) : v, t); cat(t, " BPM"); break;
    default: num(v, t); break;
    }
}
/* a control turned: large, for a moment, wherever it is; and why it can't be heard now, if it can't */
static uint32_t dest_p(uint32_t d);
static const char LATER[] = "IT COMES IN LATER";
static const char *idle(uint32_t p)
{
    if (p == P_KEY && P(P_DRON) && P(P_DLEV) && P(P_BUSY) && P(P_D0 + 3 * DR_PERC))
        return 0;                        /* (it tunes the fourth drum, whoever plays the notes) */
    if (p == P_FING || p == P_PINCH) {
        if (set.mode != M_HAND) return "FOR HAND ONLY";
        if (pl.here && !ph.shapes) return "RELOAD THE PHONE'S PAGE";
        if (p == P_FING && P(p) == 2 && !P(P_DRON)) return "DRUMS ARE OFF: PRESS SEQ";
        if (p == P_FING && P(p) < 2 && !choir() && !P(P_DRON) && !P(P_TRACK)) return "FOR A CHOIR, OR DRUMS";
        if (p == P_FING && P(p) == 3 && !P(P_TRACK)) return "TURN ON A TRACK FIRST";
    }
    if (tr.now) {                        /* a track's layers: what they have, and what isn't in yet */
        if (p == P_KEYS && !choir()) return layer(L_PAD) || layer(L_BASS) ? 0 : LATER;
        if (p >= P_APAT && p <= P_ARHY && p != P_ATMP && p != P_ALEAD && p != P_AAIR && arp_on() && !layer(L_ARP) && !(p == P_ASWG && P(P_DRON)) && !(p == P_ALEV && layer(L_TUNE))) return p == P_APAT ? 0 : LATER;
        if (p == P_ATMP && air_clock_bpm() <= 0.0f) return 0;
        if ((p == P_ALEV || p == P_ARING) && !arp_on() && !strings()) return layer(L_TUNE) ? 0 : LATER;
        if (p == P_THROW) return 0;
        if (by_keys() && !choir() && !arp_on() && !strings() && ((p >= P_VMODE && p <= P_VWAIT) || p == P_V2)) return "THE KEYS PICK THE CHORDS";
        if (p >= P_WILD && p <= P_KEPT && p != P_SHWHAT && !arp_on() && !P(P_DRON)) return "START ARP OR THE DRUMS FIRST";
    }
    if (p == P_STRUM) return set.mode == M_MINI ? "FOR WAND OR HAND" : 0;
    if (p == P_SONG) return song_used() ? 0 : "NEEDS STRUM, CHOIR OR ARP";
    if (p == P_SNXT || p == P_SORD || (p >= P_CPL && p <= P_CLN)) {
        if (!has_song()) return "CHOOSE A SONG FIRST";
        if (p == P_SORD && !P(P_SNXT)) return "YOU CHOOSE EACH CHORD";
        if (p == P_CLN && (!P(P_SNXT) || P(P_SNXT) == 6)) return "FOR STRUMS OR BARS";
        return song_used() ? 0 : "NEEDS STRUM, CHOIR OR ARP";
    }
    if (strings()) {                     /* STRUM has the arpeggio's voices, and its level, its ring and AIR VOICE */
        if (p == P_ALEV || p == P_ARING || p == P_ALEAD) return 0;
        if (p >= P_APAT && p <= P_ARHY && p != P_ATMP && !(p == P_ASWG && P(P_DRON))) return "STRUM PLAYS INSTEAD";
        if ((p == P_TCHG || p == P_TLOOP)) return "STRUM PLAYS INSTEAD";
    }
    if ((song_on() || (strings() && P(P_BY))) && !choir() && p == P_KEYS) return "THE KEYS PICK THE CHORDS";
    if (song_on() && (p == P_CCHD || p == P_CHOLD) && (choir() || strings())) return "THE SONG HAS THE CHORDS";
    if (song_on() && by_keys() && p == P_SCALE && !(is_genre() && layer(L_TUNE)) && P(p) != SCALE_N - 1 && !song_scale()) return "THE SONG HAS THE CHORDS";
    if (song_on() && by_keys() && !choir() && arp_on() && p == P_FALL) return "THE SONG PLAYS ON";
    if (strings() && by_keys() && !choir()) {
        if (p == P_RANGE || p == P_PULL || p == P_CURVE) return "THE KEYS PLAY THE NOTES";
        if (p == P_GLUP || p == P_GLDN || p == P_VOLW || p == P_VOLH || p == P_RISE || p == P_FALL) return P(P_ALEAD) ? 0 : "AIR VOICE IS OFF: SEE STRUM";
        if (p == P_SCALE || p == P_KEY || ((p == P_CCHD || p == P_CHOLD) && !song_on())) return 0;
    }
    if (song_on() && by_keys() && !choir() && arp_on() && (p == P_GLUP || p == P_GLDN)) return P(P_ALEAD) ? 0 : "THE ARP HIDES YOUR HAND";
    if (p == P_ACHD && song_on()) return "THE SONG HAS THE CHORDS";
    if (slide() && p == P_STEADY) return "NOT FOR SLIDE";
    if (slide() && (p == P_KEYS || p == P_BLEND)) return "THE KEYS ARE THE SLIDE";
    if (p == P_VOLH && P(p) == 1 && fingers() && choir()) return "YOUR FINGERS DO THAT";
    if ((p == P_CCHD || p == P_CSPR || p == P_CHOLD) && !choir()) return "FIRST: HOME, PLAY, KNOB 4: CHOIR";
    if (p == P_CSPR && !P(P_CCHD)) return "FOR ONE KEY CHORDS";
    if (choir()) {
        if (p == P_RANGE || p == P_MRANGE || p == P_PULL || p == P_CURVE) return "THE KEYS PLAY THE NOTES";
        if ((p == P_SCALE || p == P_KEY) && !P(P_CCHD) && !P(P_APAT)) return "THE KEYS PLAY THE NOTES";
        if (p == P_KEY && (P(P_SCALE) < 2 || P(P_SCALE) == SCALE_N - 1)) return "CHOOSE A SCALE FIRST";
        if ((p == P_KEYS || p == P_CCHD || p == P_CSPR || p == P_GLUP || p == P_GLDN) && P(P_APAT) && !P(P_ALEAD)) return "THE ARP PLAYS THE CHORD";
    }
    if (by_keys() && !choir()) {         /* what only the hand's own notes use; the scale and the fades serve an arpeggio too */
        if (p == P_RANGE || p == P_PULL || p == P_CURVE || p == P_GLUP || p == P_GLDN || p == P_VOLW || p == P_VOLH)
            return "THE KEYS PLAY THE NOTES";
        if (!P(P_APAT) && (p == P_SCALE || p == P_KEY || p == P_RISE || p == P_FALL)) return "THE KEYS PLAY THE NOTES";
    }
    if (P(P_V2) && P(P_V2TO) == TWO_KEYS && by_keys() && !choir() && !P(P_APAT)) {         /* the keys are all there is, and they have the second sound */
        if (p == P_VOICE || p == P_WHISP || p == P_BLEND) return "YOU HEAR ONLY THE SECOND";
        if ((p == P_VOWEL && !VA_NAME[P(P_V2) - 1]) || (p == P_SIZE && !VB_NAME[P(P_V2) - 1])) return "YOU HEAR ONLY THE SECOND";
    }
    if (p == P_V2TO || p == P_V2LV || p == P_V2BR) {
        if (!P(P_V2)) return "KNOB 1: CHOOSE A SOUND";
    }
    if ((p == P_V2 && P(p)) || p == P_V2LV || p == P_V2BR) {
        const char *const s = P(P_V2TO) == TWO_ARP ? (P(P_APAT) || strings() ? 0 : "TURN ON THE ARPEGGIO") : P(P_V2TO) == TWO_KEYS ? (choir() ? "A CHOIR IS THE HAND'S" : slide() ? "THE KEYS ARE THE SLIDE" : !P(P_KEYS) ? "KEYS LEVEL IS OFF" : 0)
            : strings() && !P(P_ALEAD) ? "AIR VOICE IS OFF: SEE STRUM" : P(P_APAT) && !P(P_ALEAD) ? "THE ARP HIDES YOUR HAND" : p != P_V2 && P(P_V2) - 1 == P(P_VOICE) ? "SAME AS YOUR FIRST" : 0;
        if (s) return s;
        if (p != P_V2 && p != P_V2LV && P(P_V2) - 1 == V_SINE) return "A SINE HAS NO BRIGHTNESS";
        if (p == P_V2BR && !P(P_V2LV)) return "ITS LEVEL IS OFF";
    }
    if (p >= P_SH0 && p < P_SH0 + 4) {
        const float at = fm_clampf(PF(P_VOWEL) + mods[D_VOWEL], 0.0f, 1.0f) * 3.0f - (float)(p - P_SH0);
        if (!hears(V_PAINTED)) return "TURN ALGORITHM TO PAINTED";
        if (P(P_VOICE) != V_PAINTED && idle(P_V2)) return idle(P_V2);
        if (fm_fabsf(at) >= 1.0f && !(choir() && P(P_BLEND)) && PF(P_WHISP) + mods[D_WHISP] < 0.01f) return "MORPH IS NOT ON IT NOW";
    }
    if ((p == P_WDEP || p == P_WTIME || p == P_SH0 + 4) && !P(P_WTO)) return "KNOB 1: WHAT IT MOVES";
    if ((p == P_WTIME || p == P_SH0 + 4) && !P(P_WDEP)) return "DEPTH IS OFF";
    if ((p == P_WDEP || p == P_WTIME || p == P_SH0 + 4) && dest_p((uint32_t)P(P_WTO)) != NONE && P(P_WTO) != D_VIB) return idle(dest_p((uint32_t)P(P_WTO)));
    if (p == P_VOWEL && P(P_VOICE) == V_PAINTED && !P(P_V2) && fm_clampf(PF(P_WHISP) + mods[D_WHISP], 0.0f, 1.0f) >= 0.99f) return "ALL FOUR SOUND NOW";
    if (p == P_VOWEL && P(P_VOICE) == V_PAINTED && !P(P_V2) && choir() && P(P_BLEND) >= 100) return "EACH NOTE HAS ITS OWN TONE";
    if (p == P_VOWEL || p == P_SIZE) {
        const int32_t v = p == P_VOWEL ? vowel_of() : size_of();
        if (v < 0) return "THIS SOUND HAS NONE";
        return v == P(P_VOICE) || v != P(P_V2) - 1 ? 0 : idle(P_V2);
    }
    if ((p == P_WHISP && whisp_of() < 0) || (p == P_BLEND && P(P_VOICE) != V_SINGER && P(P_VOICE) != V_PAINTED && P(P_VOICE) != V_BELLS && P(P_VOICE) != V_WAVES)) return "ONLY SINGER HAS A MOUTH";
    if (p == P_BLEND && P(P_APAT) && choir() && !P(P_ALEAD)) return "THE ARP PLAYS THE CHORD";
    if (p == P_WHISP && whisp_of() != P(P_VOICE) && whisp_of() == P(P_V2) - 1) return idle(P_V2);
    if (p == P_BRIGHT && P(P_VOICE) == V_SINE) return "A SINE HAS NO BRIGHTNESS";
    if (p == P_PULL && P(P_SCALE) == 0) return "CHOOSE A SCALE FIRST";
    if (p == P_SHIM && !P(P_SPACE)) return "NEEDS SOME SPACE";
    if ((p == P_VDEPTH || p == P_VRATE) && !P(P_VMODE)) return "VIBRATO IS YOUR OWN";
    if (p == P_VWAIT && P(P_VMODE) != 2) return "FOR WHEN STILL ONLY";
    if (p == P_ETIME && !P(P_ECHO)) return "ECHO IS OFF";
    if (p == P_ATMP && air_clock_bpm() > 0.0f) return "A CLOCK SETS IT NOW";
    if (p == P_ATMP && mo_clock()) return 0;
    if ((p == P_ATMP || p == P_ASWG) && P(P_DRON)) return 0;
    if (p == P_ATMP && song_on() && P(P_SNXT) > 1 && P(P_SNXT) < 6) return 0;
    if (p > P_APAT && p <= P_ARHY && !P(P_APAT)) return "THE ARP IS OFF";
    if (p >= P_BUSY && p < P_TCHG && !P(P_DRON)) return "DRUMS ARE OFF: PRESS SEQ";
    if (p == P_HAND && P(P_TRACK) && by_keys() && !choir() && !strings() && !P(P_APAT)) return "THE KEYS STEER THE TRACK";
    if (p >= P_BUSY && p < P_TCHG && p != P_DLEV && !P(P_DLEV)) return "DRUM LEVEL IS OFF";
    if ((p == P_MOWN || p == P_MSOLO) && !mo_plays()) return P(P_MOUT) ? "ONLY THE CLOCK GOES OUT" : "MIDI OUT IS OFF";
    if (p == P_SHWHAT) return 0;         /* (it switches shaking off: always at hand) */
    if (p >= P_WILD && p <= P_KEPT) {
        if (!shakeable()) return "START ARP OR THE DRUMS FIRST";
        if (P(P_SHWHAT) == 1 ? !arp_on() : P(P_SHWHAT) == 2 && !P(P_DRON)) return P(P_SHWHAT) == 1 ? "THE ARP IS OFF" : "DRUMS ARE OFF: PRESS SEQ";
        if (p == P_THROW && !P(P_WILD) && mods[D_WILD] < 0.02f) return "TURN WILD UP FIRST";
    }
    if ((p == P_TCHG || p == P_TLOOP) && P(P_APAT) != ARP_TURING) return "FOR THE TURING PATTERN";
    return 0;
}
static void keep(int on)                 /* what is heard now becomes the plain pattern; or the plain one comes back */
{
    uint32_t i;
    const air_ctl_t *c = &ctl[ctl_i];
    for (i = 0; i < 16u; i++)
        set.kept[i] = on ? air_keep(c, i) : 0u;
    set.p[P_KEPT] = 0;
    for (i = 0; i < 16u; i++)
        if (set.kept[i])
            set.p[P_KEPT] = 1;
    if (on)
        set.p[P_WILD] = 0;               /* (it sounds as it did: turn WILD up for more) */
    set_dirty = 1;
}
static int set_val(uint32_t p, int32_t to)      /* all that a change brings with it, and not a word on the screen (MIDI IN's). 1: it has said something */
{
    int32_t lo, hi;
    par_range(p, &lo, &hi);
    if (ISMOD(p) && !((p - P_M0) & 1u) && P(p) == D_NONE && to > 0 && !P(p + 1u))
        set.p[p + 1u] = 40;              /* a first job starts with enough to hear */
    set.p[p] = (int16_t)clamp(to, lo, hi);
    if (p == P_KEPT)
        keep(P(p));
    if (p == P_PLACE && hears(V_PAINTED))
        paint_hear((uint32_t)P(p));
    if (p == P_BY)
        set.own &= (uint8_t)~1u, choir_jobs();
    if (p == P_M0 || p == P_M0 + 1)
        set.own &= (uint8_t)~2u;         /* (yours now) */
    if (p == P_STRUM)
        set.own &= (uint8_t)~4u;
    const int said = song_set(p) == 2;
    set_dirty = 1;
    return said;
}
static void set_to(uint32_t p, int32_t to)      /* by a knob, or by a computer's page of controls */
{
    char t[48], v[24];
    if (set_val(p, to))
        return;
    ui.big = 1;
    ui.big_p = ui.knob_p = (uint8_t)p;
    ui.t_knob = plat_ms() | 1u;
    ui.until = plat_ms() + 1600u;
    if (say_on()) {
        pval(p, v);
        t[0] = 0;
        cat(t, pname(p));
        cat(t, " ");
        cat(t, v);
        say_it(t);
    }
}
static void turn(uint32_t p, int32_t e)
{
    const int32_t s = ISMOD(p) ? ((p - P_M0) & 1u ? 5 : 1) : PAR[p].step;
    set_to(p, (P(p) / s + e) * s);
}
static void mode_set(uint32_t m, int tell)
{
    if (m == set.mode)
        return;
    set.mode = (uint8_t)m;
    let_go();
    ui.teach = 0;
    set_dirty = 1;
    if (tell && m != M_MINI && !testing(0))      /* (a test leaves the real phone alone) */
        to_phone(102u, m == M_HAND);
    app_say(MODE_NAME[m], m == M_MINI ? "OVER THE KEYS" : m == M_HAND ? "OVER THE PHONE" : "TILT THE PHONE");
}
static void page_set(uint32_t p)
{
    ui.page = (uint8_t)p;
    ui.until = 0;
    ui.t_knob = 0;
    ui.teach = 0;
    if (say_on())
        say_it(PAGE[p].name);
}

static uint32_t chord_keys(void)         /* the chord's notes as keys, to light: a note past either end by octaves */
{
    uint32_t i, m = 0;
    for (i = 0; i < chord_n && (!fingers() || i < hs.n); i++) {
        int32_t k = (int32_t)chord[i] - key_note(0);
        for (; k < 0; k += 12)
            ;
        for (; k >= (int32_t)NKEYS; k -= 12)
            ;
        m |= 1u << k;
    }
    return m;
}
static void chord_name(char *t)          /* "A MIN 7"; or its notes, "C D G" */
{
    static const struct { uint16_t s; const char *n; } SH[] = {{0x091, ""}, {0x089, " MIN"}, {0x049, " DIM"}, {0x111, " AUG"}, {0x0A1, " SUS 4"}, {0x085, " SUS 2"}, {0x081, " 5"}, {0x001, ""},
        {0x891, " MAJ 7"}, {0x491, " 7"}, {0x489, " MIN 7"}, {0x449, " MIN 7 B5"}, {0x889, " MIN MAJ7"}, {0x249, " DIM 7"}, {0x095, " ADD 9"}, {0x08D, " MIN ADD9"}, {0x08B, " MIN ADDB9"}, {0x04B, " DIM ADDB9"}, {0x911, " AUG MAJ7"}, {0x291, " 6"}};
    uint32_t i, k, r, s;
    for (k = 0; k < chord_n + 1u; k++) {
        r = k ? chord[k - 1u] : chord_root;      /* (from the key pressed first; then from each of the others) */
        for (s = 0, i = 0; i < chord_n; i++)
            s |= 1u << ((chord[i] + 120u - r) % 12u);
        for (i = 0; i < sizeof SH / sizeof SH[0]; i++)
            if (SH[i].s == s) {
                cat(t, NOTE[r % 12u]), cat(t, SH[i].n);
                return;
            }
    }
    for (i = 0; i < chord_n; i++)
        cat(t, i ? " " : ""), cat(t, NOTE[chord[i] % 12u]);
}
static uint32_t in_btn(void), in_keys(void);      /* the panel, or a computer testing it (remote.inc) */
static int32_t in_enc(int k);
static int testing(int what);
static void page_next(uint32_t btn)      /* a page's button: its first page, then the next each press, and round again */
{
    uint32_t all;
    page_at(btn, 0, &all);
    page_set(page_at(btn, PAGE[ui.page].btn == btn ? (page_no(ui.page) + 1u) % all : 0u, 0));
}
static void hold_do(uint32_t btn)        /* ARP, SEQ and GLO, held */
{
    static uint8_t last = ARP_UP;        /* the pattern it had */
    if (btn == B_ARP) {
        if (P(P_APAT))
            last = (uint8_t)P(P_APAT), set.p[P_APAT] = 0;
        else
            set.p[P_APAT] = last;
        app_say("ARPEGGIO", P(P_APAT) ? "ON" : "OFF");
    } else if (btn == B_SEQ) {
        set.p[P_DRON] ^= 1, app_say("DRUMS", P(P_DRON) ? "ON" : "OFF");
    } else {
        ui.zoom = 1;                     /* the other print, for as long as it is held (as in Pleroma); PRINT keeps it */
        return;
    }
    set_dirty = 1;
}
static int music(void) { return P(P_TRACK) || P(P_DRON); }
static int32_t hold_ms(void) { return P(P_HOLD) == 0 ? 300 : P(P_HOLD) == 1 ? 500 : 1100; }      /* HOLDING: how long a button is down before it counts as held */
static void save_it(void)
{
    if (testing(0))
        app_say("BEING TESTED", "NOT SAVED");
    else if (plat_store_save(OBJ_SET, &set, sizeof set) == 0)
        set_dirty = 0, app_say("SAVED", "");
    else
        app_say("SAVE", "FAILED");
}
static void input(void)
{
    const uint32_t btn = in_btn(), hit = btn & ~ui.btn, keys = in_keys();
    uint32_t k, s;
    int32_t e;
    char t[24];
    static uint32_t hold_t[3], save_t, play_t;   /* ARP, SEQ, GLO are down since */
    static uint8_t held_[3], band_was;
    ui.btn = btn;
    /* ARP, SEQ and GLO: a tap, as it is let go, turns the page and nothing else; held, it starts or stops what it is for (GLO: large print), and
     * the page stays. With another button pressed meanwhile it is neither */
    for (k = 0; k < 3u; k++) {
        static const uint8_t HB[3] = {B_ARP, B_SEQ, B_GLO};
        const uint32_t b = HB[k];
        if (hit >> b & 1u)
            hold_t[k] = plat_ms() | 1u, held_[k] = 0;
        if (btn >> b & 1u) {
            if (hold_t[k] && !held_[k] && (int32_t)(plat_ms() - hold_t[k]) >= (b == B_GLO ? hold_ms() * 7 / 10 : hold_ms()))
                held_[k] = 1, hold_do(b);
        } else if (hold_t[k]) {
            if (b == B_GLO)
                ui.zoom = 0;
            if (!held_[k])
                page_next(b);
            hold_t[k] = 0;
        }
    }
    if (!(btn >> B_PLAY & 1u)) {
        play_t = 0;
    } else if (play_t && (int32_t)(plat_ms() - play_t) >= hold_ms()) {
        play_t = 0, playing = 0, band = band_was;    /* (the music is as it was when the sound comes back) */
        app_say("SILENCE", "PRESS PLAY");
    }
    if (save_t && btn >> B_SAVE & 1u && (int32_t)(plat_ms() - save_t) >= hold_ms() + 200) {
        save_t = 0;
        if (shakeable() && (P(P_WILD) || mods[D_WILD] > 0.02f || P(P_KEPT)))
            keep(1), app_say("KEPT", "YOUR PATTERN");
        else
            app_say("NOTHING SHAKEN", "TO KEEP");
    } else if (save_t && !(btn >> B_SAVE & 1u)) {
        save_t = 0;
        save_it();
    }
    for (k = 0; k < NB; k++) {
        if (!(hit >> k & 1u))
            continue;
        if (k == B_ARP || k == B_SEQ || k == B_GLO) {
            continue;                    /* (above) */
        } else if (k == B_HOME || k == B_EDIT || k == B_ENV || k == B_LFO || k == B_FX) {
            page_next(k);
        } else if (k == B_SEL) {
            mode_set((set.mode + 1u) % M_N, 1);
        } else if (k == B_PLAY && btn >> B_ARP & 1u) {   /* ARP held, PLAY tapped in time: the tempo (Subtract 101's) */
            static uint32_t tap_t;
            const uint32_t now = plat_ms(), dt = now - tap_t;
            if (held_[0] == 1u)
                hold_do(B_ARP);          /* (this hold wasn't to start or stop it: put it back) */
            held_[0] = 2;
            tap_t = now;
            if (dt >= 250u && dt <= 1500u)
                turn(P_ATMP, (int32_t)((60000u + dt / 2u) / dt) - P(P_ATMP));
            else
                app_say("TAP PLAY", "IN TIME");
        } else if (k == B_PLAY) {        /* a tap: the music, and with none of it, or in silence, the sound. Held: silence */
            play_t = plat_ms() | 1u, band_was = band;
            if (!playing)
                playing = 1, app_say("SOUND", "ON");
            else if (music())
                band ^= 1u, app_say("MUSIC", band ? "ON" : "STOPPED");
            else
                playing = 0, play_t = 0, app_say("SOUND", "OFF");
        } else if (k == B_OCTDN || k == B_OCTUP) {
            turn(P_OCT, k == B_OCTUP ? 1 : -1);
        } else if (k == B_REC && (btn >> B_ARP & 1u || btn >> B_SEQ & 1u)) {     /* ARP or SEQ held, REC tapped: a throw, in any way of playing */
            for (s = 0; s < 2u; s++) {
                if (hold_t[s] && held_[s] == 1u)
                    hold_do(s ? B_SEQ : B_ARP);
                held_[s] = 2;
            }
            shake_throw();
        } else if (k == B_REC && (ui.page == PG_PAINT || ui.page == PG_WOB)) {   /* held: the pen is down (paint.inc) */
            if (!phone_on())
                app_say("LINK THE PHONE", "TO DRAW");
            else if (set.mode == M_HAND)
                app_say("DRAW IN THE AIR", "WITH ONE FINGER");
            else
                app_say("DRAW", "ON THE PHONE");
        } else if (k == B_REC && ui.page == PG_CHORDS) {
            song_keep(keys);
        } else if (k == B_REC && ui.page == PG_PHONE && set.mode == M_MINI && !slide()) {
            if (rec.on) {
                rec.on = 0;
                app_say("TEST", "STOPPED");
            } else {
                rec.n = 0, rec.full = 0, rec.usb = (uint8_t)on_usb(), rec.on = 1;
            }
        } else if (k == B_REC) {         /* the reach, shown: low, then high */
            if (slide()) {
                app_say("SLIDE NEEDS", "NO REACH");
            } else if (!pl.here) {
                app_say(set.mode == M_MINI ? "TOUCH THE KEYS" : set.mode == M_HAND ? "SHOW IT YOUR HAND" : "LINK THE PHONE", "FIRST");
            } else if (ui.teach != 1u && ui.teach != 2u) {
                ui.teach = 1;
                if (say_on())
                    say_it("GO TO YOUR LOWEST NOTE AND PRESS REC");
            } else if (ui.teach == 1u) {
                end_set(0, pl.raw);
                ui.teach = 2;
                if (say_on())
                    say_it("NOW YOUR HIGHEST AND PRESS REC");
            } else if (fm_fabsf(pl.raw - end_at(0)) < (set.mode == M_MINI ? 0.6f : set.mode == M_HAND ? 5.0f : 10.0f)) {
                app_say("TOO CLOSE", "TO THE LOWEST");
            } else {
                end_set(1, pl.raw);
                ui.teach = 0;
                set_dirty = 1;
                app_say("REACH", "SET");
            }
        } else if (k == B_SAVE) {
            save_t = plat_ms() | 1u;     /* (let go soon: it saves. Held: it keeps what SHAKE made) */
        }
    }
    for (k = 0; k < NE; k++) {
        if ((e = in_enc((int)k)) == 0)
            continue;
        if (k == EN_PRESET) {
            sound_load((uint32_t)clamp((int32_t)set.sound + (e > 0 ? 1 : -1), 0, (int32_t)NSOUND - 1));
            app_say(SOUND[set.sound].name, "");
        } else if (k == EN_ALGO) {
            turn(P_VOICE, e > 0 ? 1 : -1);
        } else if (k == EN_SELECT) {
            turn(P_KEY, e > 0 ? 1 : -1);
        } else if (ui.page == PG_CTL && k == EN_K1) {
            ui.src = (uint8_t)src_next(ui.src, e > 0 ? 1 : -1);
            ui.t_knob = plat_ms() | 1u, ui.knob_p = NONE;
            if (say_on())
                say_it(src_name(ui.src));
        } else if (ui.page == PG_PAT && k == EN_K1) {
            ui.drum = (uint8_t)clamp((int32_t)ui.drum + (e > 0 ? 1 : -1), 0, DR_N - 1);
            ui.t_knob = plat_ms() | 1u, ui.knob_p = NONE;
            if (say_on())
                say_it(DRUM_NAME[ui.drum]);
        } else if (ui.page == PG_TRACK && k == EN_K1 + 1u && tr.now) {     /* the part: the next bar goes there */
            tr.jump = (int8_t)clamp(tr.jump + (e > 0 ? 1 : -1), -(int32_t)tr.sec, 7 - (int32_t)tr.sec);
            ui.t_knob = plat_ms() | 1u, ui.knob_p = NONE;
            if (say_on())
                say_it(PART_NAME[track_of(tr.now)->arc][tr.sec + tr.jump]);
        } else if (ui.page == PG_CTL && k == EN_K4 && two_way(ui.src)) {
            const uint8_t b = (uint8_t)(1u << (ui.src == SRC_SIDE));
            set.same = (uint8_t)(e > 0 ? set.same | b : set.same & ~b), set_dirty = 1;
            app_say("LEFT DOES", same_way(ui.src) ? "THE SAME" : "OPPOSITE");
        } else if ((s = knob(k - EN_K1)) != NONE) {
            turn(s, !ISMOD(s) && PAR[s].fmt == F_LIST ? (e > 0 ? 1 : -1) : e);
        }
    }
    for (k = 0; k < NKEYS; k++) {        /* the keys: up to four voices, the oldest gives way */
        static uint8_t turn_;
        if (!((keys & ~ui.keys) >> k & 1u))
            continue;
        for (s = 0; s < AIR_KEYS && k_slot[s] && (keys >> (k_slot[s] - 1u) & 1u); s++)
            ;
        if (s == AIR_KEYS)
            s = turn_++ % AIR_KEYS;
        k_slot[s] = (uint8_t)(k + 1u);
    }
    ui.keys = keys_held = keys;
    if (!page_open(ui.page))             /* what it was for is gone (another way of playing, another sound): its button's first page */
        ui.page = (uint8_t)page_at(PAGE[ui.page].btn, 0, 0), ui.t_knob = 0, ui.teach = 0;
    (void)t;
    s = 1u << PAGE[ui.page].btn;
    plat_glow(1);
    plat_leds(btn | s | (playing && (band || !music()) && !((hs.held || hs.frozen) && !P(P_MOTION) && plat_ms() / 300u % 2u) ? 1u << B_PLAY : 0u) | (set.mode != M_WAND ? 1u << B_SEL : 0u) | (set_dirty ? 1u << B_SAVE : 0u) | (ui.teach ? 1u << B_REC : 0u) | (P(P_APAT) ? 1u << B_ARP : 0u) | (P(P_DRON) ? 1u << B_SEQ : 0u), choir() ? keys | chord_keys() : keys);
}
static void play(void)                   /* the phone or the keys to the pitch: every 4 ms and more, between the frames too */
{
    static uint32_t t_last;
    const uint32_t now = plat_ms();
    float dt = (float)(now - t_last) * 0.001f;
    if (now - t_last < 4u)
        return;
    t_last = now;
    dt = dt > 0.1f ? 0.1f : dt;
    sense(dt);
    notes(dt);
}
void app_input_only(void) { input(); play(); }
static uint32_t link_iv;                 /* the phone's link: 1.25 ms units between its turns */
static void phone_tell(uint32_t now)     /* what the phone can buzz for: a new note under the wand, two for the key's own; and whether shapes count */
{
    static uint32_t t_tick, t_told;
    static int32_t was = -1, told = -1, told_h = -1;
    const int32_t n = (int32_t)(air_note_now() + 0.5f), use = (P(P_FING) || (P(P_SNXT) == 6 && song_on()) ? 1 : 0) | (P(P_PINCH) ? 2 : 0), h = (hs.held ? 1 : hs.frozen ? 2 : 0) + ((hs.held || hs.frozen) && while_pinched() ? 2 : 0);
    if (testing(0) || !phone_on())
        told = told_h = -1;
    else if (h != told_h)
        told_h = h, to_phone(107u, (uint32_t)h);
    else if (use != told && now - t_told > 300u)
        told = use, t_told = now, to_phone(105u, (uint32_t)use);
    if (set.mode != M_WAND || by_keys() || !P(P_SCALE) || P(P_PULL) < 50 || ctl[ctl_i].level < 0.02f) {
        was = -1;
        return;
    }
    if (n != was && now - t_tick >= 60u && fm_fabsf(air_note_now() - (float)n) < 0.3f) {
        if (was >= 0 && !testing(0) && phone_on())
            to_phone(106u, (n - P(P_KEY)) % 12 == 0 ? 2u : 1u);
        was = n, t_tick = now;
    }
}
static void link_fast(uint32_t now)      /* Android goes back to 30 ms once it has found the services (measured): ask again, a few times */
{
    static uint32_t t_ask, tries;
    uint32_t v[7];
    if (!phone_on()) {
        tries = 0, link_iv = 0, t_ask = now;
        return;
    }
    plat_ble_link_info(v);
    link_iv = v[2];
    if (link_iv > 12u && tries < 8u && now - t_ask >= 1500u) {
        t_ask = now;
        plat_ble_want_fast((int)(tries & 1u));
        tries++;
    }
}

static void mid(int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { cv_text((240 - text_w(f, s)) / 2, y, f, s, c); }
static void fit(int32_t xr, int32_t y, int32_t w, const char *s, uint16_t c)   /* the largest face it fits in, ending at xr */
{
    const felucca_font_t *f = text_w(&FONT_L, s) <= w ? &FONT_L : text_w(&FONT_M, s) <= w ? &FONT_M : &FONT_B;
    cv_text(xr - text_w(f, s), y + (f == &FONT_L ? 0 : f == &FONT_M ? 5 : 9), f, s, c);
}
static int32_t in_reach(int32_t q)       /* where note q stands on the ribbon, brought into it by octaves; -1 nowhere */
{
    const int32_t span = RANGE_ST[P(RANGE_P)], low = 12 * (P(P_OCT) + 1) + P(P_KEY);
    for (; q > low + span; q -= 12)
        ;
    for (; q < low; q += 12)
        ;
    return q <= low + span ? 8 + (q - low) * 224 / span : -1;
}
static const char *advice(void)          /* what to do now, when nothing sounds */
{
    const uint32_t s = (uint32_t)(set.mode == M_WAND ? P(P_VOLW) : P(P_VOLH));
    if (!playing) return "SOUND IS OFF: PRESS PLAY";
    if (strings() && phone_on() && !sg.knows && !testing(0) && ph.talks) return "RELOAD THE PHONE'S PAGE";
    if (by_keys() && !choir() && !strings()) return song_on() && arp_on() ? 0 : "PLAY THE KEYS";
    if (choir() && !chord_n) return "PRESS A KEY FOR A CHORD";
    if (hs.held) return 0;
    if (slide()) return !on_usb() ? "SLIDE NEEDS A USB CABLE" : pl.cal != 0.0f ? "HANDS OFF THE KEYS" : pl.here ? 0 : "TOUCH THE KEYS. TO LEAVE, HOLD SEL";
    if (set.mode == M_MINI) return tk.off || tk.rest ? 0 : pl.cal != 0.0f ? "HANDS OFF A MOMENT" : pl.here ? 0 : "HAND CLOSE TO THE KEYS";
    if (!phone_near()) return "OPEN THE PHONE PAGE";
    if (!phone_on() || !pl.fresh) return "WAITING FOR THE PHONE";
    if (ph.talks && ph.hand != (set.mode == M_HAND)) return ph.hand ? "PHONE IS SET TO HAND" : "TAP HAND ON THE PHONE";
    if (ph.away && !pl.low) return set.mode == M_HAND ? "HOLD A HAND OVER IT" : "PHONE IS FACE DOWN";
    if (s == 2u && pl.src[SRC_KEYS] < 0.05f) return "REST A HAND ON THE KEYS";
    if (choir() && fingers() && !hs.n) return "RAISE A FINGER";
    if (s == 1u) return set.mode == M_HAND ? "OPEN YOUR HAND" : "TOUCH THE THUMB PAD";
    return 0;
}
static void row(int32_t y, const char *name, const char *val, int dim)
{
    cv_text(8, y + 12, &FONT_B, name, C_GRAY);
    fit(232, y + 4, 222 - text_w(&FONT_B, name), val, dim ? C_DIM : C_HI);
}
#include "screen.inc"
static void draw_large(uint32_t part)    /* large print, one strip a frame */
{
    const uint32_t now = plat_ms();
    const int say = ui.until && (int32_t)(ui.until - now) > 0;
    char t[40], u[24];
    uint32_t i, p;
    if (part == 0u) {
        cv_begin(240, 34, C_BLACK);
        if (ui.page == PG_HOME) {
            for (i = 0; i < M_N; i++) {
                cv_rect(4 + (int32_t)i * 78, 3, 76, 28, set.mode == i ? C_HI : C_LINE);
                cv_text(4 + (int32_t)i * 78 + (76 - text_w(&FONT_M, MODE_NAME[i])) / 2, 5, &FONT_M, MODE_NAME[i], set.mode == i ? C_BLACK : C_GRAY);
            }
        } else {
            cv_text(8, 5, &FONT_M, PAGE[ui.page].name, C_WHITE);
            {
                const char *m = hs.held ? "HELD" : hs.frozen ? "FROZEN" : MODE_NAME[set.mode];
                cv_text(232 - text_w(&FONT_B, m), 10, &FONT_B, m, hs.held || hs.frozen ? C_AMB : C_GRAY);
            }
        }
        cv_blit(0, 0);
        return;
    }
    if (rec.on && !say) {
        const uint32_t n = rec.n < REC_N ? rec.n : REC_N - 1u, st = n / REC_STEP, in = n % REC_STEP;
        cv_begin(240, 51, C_BLACK);
        t[0] = 0;
        if (part == 1u) {
            mid(22, &FONT_M, REC_CM[st] == 127u ? "HANDS" : REC_CM[st] ? "HOLD A HAND" : "REST A HAND", C_GRAY);
        } else if (part == 2u) {
            if (REC_CM[st] == 127u) cat(t, "OFF");
            else if (REC_CM[st]) num(REC_CM[st], t), cat(t, " CM UP");
            else cat(t, "ON THE KEYS");
            mid(8, text_w(&FONT_L, t) <= 236 ? &FONT_L : &FONT_M, t, C_WHITE);
        } else if (part == 3u) {
            cat(t, in < 909u ? "GET THERE " : "KEEP STILL "), num((int32_t)(((in < 909u ? 909u : REC_STEP) - in + 302u) / 303u), t);
            mid(8, &FONT_M, t, in < 909u ? C_AMB : C_HI);
        } else {
            num((int32_t)st + 1, t), cat(t, " OF 6");
            mid(8, &FONT_B, t, C_GRAY);
        }
        cv_blit(0, 36 + 51 * (part - 1u));
        return;
    }
    if (say || ui.teach) {               /* one thing, large, over the page */
        cv_begin(240, 51, C_BLACK);
        if (part <= 3u) {
            const char *a, *b, *c = 0;
            if (ui.teach && !say) {
                a = ui.teach == 1u ? "GO TO YOUR" : "NOW GO TO YOUR", b = ui.teach == 1u ? "LOWEST NOTE" : "HIGHEST NOTE", c = "THEN PRESS REC";
            } else if (ui.big) {
                pval(ui.big_p, t);
                a = pname(ui.big_p), b = t, c = idle(ui.big_p);
            } else {
                a = ui.msg[1][0] ? ui.msg[0] : "", b = ui.msg[1][0] ? ui.msg[1] : ui.msg[0];
            }
            if (part == 1u) mid(22, &FONT_M, a, C_GRAY);
            if (part == 2u) mid(8, text_w(&FONT_L, b) <= 236 ? &FONT_L : &FONT_M, b, C_WHITE);
            if (part == 3u && c) mid(8, &FONT_B, c, C_AMB);
        }
        cv_blit(0, 36 + 51 * (part - 1u));
        return;
    }
    if (ui.page == PG_HOME) {
        static const int32_t Y[4] = {36, 92, 148, 190};
        static const uint32_t H[4] = {56, 56, 42, 50};
        const char *a = advice();
        const int32_t span = RANGE_ST[P(RANGE_P)], low = 12 * (P(P_OCT) + 1) + P(P_KEY);
        cv_begin(240, H[part - 1u], C_BLACK);
        if (part == 1u) {                /* the note as it sounds */
            if (a) {
                mid(16, text_w(&FONT_M, a) <= 236 ? &FONT_M : &FONT_B, a, C_AMB);
            } else if (choir()) {
                t[0] = 0, chord_name(t);
                mid(12, text_w(&FONT_L, t) <= 236 ? &FONT_L : &FONT_M, t, C_WHITE);
            } else {
                float n = air_note_now();
                int32_t c = (int32_t)((n - (float)(int32_t)(n + 0.5f)) * 100.0f);
                note_name(n, t);
                mid(12, &FONT_L, t, c > -12 && c < 12 ? C_WHITE : C_HI);
                u[0] = 0;
                if (c <= -12 || c >= 12)
                    cat(u, c > 0 ? "+" : ""), num(c, u);
                cv_text(172, 24, &FONT_B, u, C_GRAY);
            }
        } else if (part == 2u) {         /* the ribbon: the scale's notes, the key's tall; the cursor */
            const uint32_t sc = P(P_SCALE) == SCALE_N - 1 ? (uint32_t)held_scale() : AIR_SCALE[P(P_SCALE)];
            const int32_t key = P(P_SCALE) == SCALE_N - 1 ? 0 : P(P_KEY);
            int32_t n, x;
            cv_rect(8, 30, 224, 2, C_LINE);
            for (n = 0; n <= span; n++) {
                const int32_t q = low + n, home = (q - P(P_KEY)) % 12 == 0;
                if (!home && sc && !(sc >> ((q - key) % 12) & 1u))
                    continue;
                x = 8 + n * 224 / span;
                cv_rect(x - (home ? 1 : 0), home ? 14 : 22, home ? 3 : 2, home ? 34 : 18, home ? C_AMB : C_DIM);
            }
            {   /* the arpeggio's note as it sounds, brought into the ribbon by octaves */
                float q = air_arp_now();
                for (; q > (float)(low + span) + 0.5f; q -= 12.0f)
                    ;
                if (q > (float)low - 0.5f && !a)
                    cv_rect(8 + (int32_t)((q - (float)low) * 224.0f / (float)span) - 5, 50, 11, 6, C_AMB);
            }
            x = 8 + (int32_t)(fm_clampf(air_note_now() - (float)low, 0.0f, (float)span) * 224.0f / (float)span);
            if (!a && !choir())
                cv_rect(x - 3, 6, 7, 48, C_WHITE);
            if (choir())
                for (i = 0; i < chord_n; i++)
                    if ((x = in_reach(chord[i])) >= 0)
                        cv_rect(x - 3, 10, 6, 40, C_WHITE);
        } else if (part == 3u && (hs.held || hs.frozen)) {
            cv_rect(4, 2, 232, 38, C_AMB);
            mid(8, &FONT_M, hs.held ? "HELD" : "FROZEN", C_BLACK);
        } else if (part == 3u) {
            cv_text(8, 0, &FONT_XS, "SOUND", C_GRAY);
            cv_text(8, 14, &FONT_M, SOUND[set.sound].name, C_HI);
            t[0] = 0;
            if (pl.here && set.mode != M_MINI)
                num((int32_t)(pl.raw + (pl.raw < 0.0f ? -0.5f : 0.5f)), t), cat(t, set.mode ? " CM" : " DEG");
            cv_text(232 - text_w(&FONT_B, t), 20, &FONT_B, t, C_GRAY);
        } else {
            for (i = 0; i < 4u; i++) {
                p = knob(i);
                pval(p, t);
                if (text_w(&FONT_B, t) + text_w(&FONT_XS, p == P_PULL ? "PULL" : pname(p)) < 106)
                    cv_text(6 + (int32_t)(i & 1u) * 122, (int32_t)(i >> 1) * 24 + 5, &FONT_XS, p == P_PULL ? "PULL" : pname(p), C_GRAY);
                cv_text(112 + (int32_t)(i & 1u) * 122 - text_w(&FONT_B, t), (int32_t)(i >> 1) * 24 + 2, &FONT_B, t, idle(p) ? C_DIM : C_HI);
            }
        }
        cv_blit(0, (uint32_t)Y[part - 1u]);
        return;
    }
    i = part - 1u;
    cv_begin(240, 51, C_BLACK);
    if (ui.page == PG_CTL) {
        p = knob(i);
        if (i == 0u) {
            cv_text(8, 0, &FONT_XS, "K1  FROM", C_GRAY);
            if (always(ui.src))
                cv_text(232 - text_w(&FONT_XS, "ALSO MOVES"), 4, &FONT_XS, "ALSO MOVES", C_GRAY), cv_text(232 - text_w(&FONT_B, always(ui.src)), 24, &FONT_B, always(ui.src), C_WHITE);
            cv_text(8, 15, text_w(&FONT_L, src_name(ui.src)) <= 226 ? &FONT_L : &FONT_M, src_name(ui.src), C_WHITE);
        } else if (i < 3u) {
            pval(p, t);
            row(0, pname(p), t, i == 2u && P(p - 1u) == D_NONE);
        } else {                         /* what it reads now */
            const float v = pl.src[ui.src];
            const int two = ui.src == SRC_ROLL || ui.src == SRC_SIDE;
            const int hand = ui.src == SRC_OPEN || ui.src == SRC_SIDE, off = ui.src != SRC_MAIN && ui.src != SRC_ROLL && ui.src != SRC_DIST && ui.src != SRC_KEYS && set.mode != (hand ? M_HAND : M_WAND);
            if (off) {
                mid(14, &FONT_B, hand ? "FOR HAND ONLY" : "FOR WAND ONLY", C_AMB);
            } else if (ui.src == SRC_KEYS && !pl.field) {
                mid(14, &FONT_B, "GIVE IT A JOB TO TURN IT ON", C_AMB);
            } else {
                const int32_t x0 = two ? 120 : 8, w = (int32_t)(v * (two ? 112.0f : 224.0f));
                cv_rect(8, 18, 224, 16, C_LINE);
                cv_rect(w < 0 ? x0 + w : x0, 18, w < 0 ? -w : w, 16, C_HI);
            }
        }
    } else if (ui.page == PG_PHONE) {
        pval(knob(i), t);
        row(0, pname(knob(i)), t, 0);
    } else if (ui.page == PG_TRACK && i == 1u) {
        row(0, "PART", part_name(), !tr.now);
    } else if (ui.page == PG_PAT && !i) {
        row(0, "DRUM", DRUM_NAME[ui.drum], !P(P_DRON));
    } else if ((p = knob(i)) != NONE) {
        pval(p, t);
        row(0, pname(p), t, idle(p) != 0);
    }
    cv_blit(0, 36 + 51 * i);
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    plat_sense(1);
}
static void speak(void)
{
    char t[120] = "", v[24];
    if (ann_on() && ann_where()) {
        const char *a = advice();
        uint32_t i, p;
        cat(t, PAGE[ui.page].name);
        cat(t, ". "), cat(t, MODE_NAME[set.mode]), cat(t, ". ");
        if (a)
            cat(t, a), cat(t, ". ");
        for (i = 0; i < 4u && ui.page != PG_PHONE; i++)
            if ((p = knob(i)) != NONE && t[90] == 0) {
                pval(p, v);
                cat(t, pname(p)), cat(t, " "), cat(t, v), cat(t, ". ");
            }
        ann_say(t, 0, ANN_NOW);
    }
    if (ph.all && phone_on()) {          /* the whole screen, for the phone: with what the page is for */
        char w[260] = "";
        const char *a = advice();
        uint32_t i, p;
        ph.all = 0;
        cat(w, PAGE[ui.page].name), cat(w, ". ");
        if (a)
            cat(w, a), cat(w, ". ");
        for (i = 0; i < 4u; i++)
            if ((p = knob(i)) != NONE)
                pval(p, v), cat(w, "KNOB "), num((int32_t)i + 1, w), cat(w, ", "), cat(w, pname(p)), cat(w, " "), cat(w, v), cat(w, ". ");
        cat(w, PAGE_SAY[ui.page]);
        say_phone(w);
    }
    say_send(plat_ms());
    ann_tick(plat_ms());
}
/* ------------------------------------------- a computer reads MINI: the frames of the measuring build (docs/PROTOCOL.md) --- */
static uint8_t tx[360];
static uint32_t txn;
static void p1(uint32_t v) { if (txn < sizeof tx - 1u) tx[txn++] = (uint8_t)(v & 127u); }
static void p2(uint32_t v) { p1(v), p1(v >> 7); }
static void begin(uint32_t c) { static const uint8_t H[4] = {0xF0, 0x7D, 0x54, 0x57}; for (txn = 0; txn < 4u; txn++) tx[txn] = H[txn]; p1(c); }
#ifdef PLAT_WEB
/* the emulator's page of controls: it puts a frame's bytes (between F0 and F7) in tw_sx_buf and calls tw_sx; the answers wait in tw_sxo_buf */
static uint8_t wx_in[360], wx_out[16384];
static uint32_t wx_n;
uint8_t *tw_sx_buf(void), *tw_sxo_buf(void);
uint32_t tw_sxo_len(void);
void tw_sx(uint32_t n);
int app_sysex(const uint8_t *p, uint32_t n);
uint8_t *tw_sx_buf(void) { return wx_in; }
uint8_t *tw_sxo_buf(void) { return wx_out; }
uint32_t tw_sxo_len(void) { const uint32_t n = wx_n; wx_n = 0; return n; }
void tw_sx(uint32_t n) { app_sysex(wx_in, n > sizeof wx_in ? sizeof wx_in : n); }
static int end(void)
{
    uint32_t i;
    tx[txn++] = 0xF7;
    if (tx[4] == 0x40u || wx_n + txn > sizeof wx_out)
        return -1;
    for (i = 0; i < txn; i++)
        wx_out[wx_n++] = tx[i];
    return 0;
}
#else
static int end(void) { tx[txn++] = 0xF7; return plat_sysex_send(tx, txn); }
#endif
static void stream(void)
{
    static uint32_t t_last;
    const uint32_t now = plat_ms();
    const uint32_t w = f_w;
    uint32_t n, i, cm = 127;
    if (!host.t || (int32_t)(now - host.t) >= 5000) {
        host.t = 0, host.r = w, host.play = 0;
        return;
    }
    if (now - t_last < 40u || plat_sysex_room() < sizeof tx)
        return;
    t_last = now;
    if (host.play == 2u && (int32_t)(now - host.until) >= 0)
        host.play = 0;
    if (host.play == 1u && host.at >= rec.n)
        host.play = 0;
    if (w - host.r > 60u)
        host.r = w - 60u;
    begin(0x40);
    p1(host.seq++), p2(now), p1(now >> 14), p2(now >> 21);
    p1(1u * (set.mode == M_WAND) | 2u * (host.play != 0u) | 8u * (uint32_t)(host.play == 1u ? rec.usb : on_usb()) | 16u * (uint32_t)(phone_near() != 0) | 32u * (uint32_t)(phone_on() != 0));
    if (host.play == 1u) {
        n = rec.n - host.at < 24u ? rec.n - host.at : 24u;
        if (host.at % REC_STEP + n > REC_STEP)
            n = REC_STEP - host.at % REC_STEP;
        cm = host.at % REC_STEP < 909u ? 126u : REC_CM[host.at / REC_STEP];   /* (126: on the way there) */
    } else {
        n = w - host.r < 24u ? w - host.r : 24u;
    }
    p1(host.src), p1(cm), p2(host.mark), p2(0), p2((uint32_t)(pl.src[SRC_MAIN] * 16383.0f)), p1(0);
    for (p1(n), i = 0; i < n; i++)
        {
        const uint32_t at = host.r & 63u;
        if (host.play == 1u)
            p2(rec.v[host.at++]), p2(8192u);
        else
            p2(f_v[at]), p2(f_both ? f_l[at] : 8192u), host.r++;
    }
    for (i = 0; i < 8u; i++)             /* no packets, beacons, poses; no thumb */
        p1(0);
    (void)end();
}
#include "remote.inc"
static int testing(int what) { return what ? tst.on && tst.pose : tst.on; }
int app_sysex(const uint8_t *p, uint32_t n)
{
    const char *v = APP_VERSION;
    if (n < 4u || p[0] != 0x7Du || p[1] != 0x54u || p[2] != 0x57u)
        return 0;
    host.t = plat_ms() | 1u;
    if (from_computer(p + 3, n - 3u))
        return 1;
    if (p[3] == 0x01u) {
        for (begin(0x41), p1(2); *v; v++)
            p1((uint32_t)*v);
        (void)end();
    } else if (p[3] == 0x02u && n >= 7u) {
        const uint32_t x = p[5] | (uint32_t)p[6] << 7;
        if (p[4] == 0u && x < 7u)            /* (6: both rows, 0.8.3 build 22) */
            host.src = (uint8_t)x;
        if (p[4] == 2u) {                /* SEND: the test kept. Anything else: the row as it is read now */
            host.mark++;
            host.at = 0;
            host.play = !x ? 0u : host.src == 0u ? 1u : 2u;
            host.until = plat_ms() + 1000u * x;
        }
    }
    return 1;
}
void app_frame(void)
{
    static uint32_t t_draw, t_hi, t_pic, was_page, was_knob, part, was_hand = 2;
    static int32_t print, color = -1;
    const uint32_t now = plat_ms();
    test_tick();
    midi_in_frame();
    input();
    play();
    phone_tell(plat_ms());
    paint_tell();
    song_tell(now);
    link_fast(now);
    if (phone_on()) {          /* who we are, every 2 s until the page has said its mode */
        if (!ph.talks && (int32_t)(now - t_hi) >= 1000)
            t_hi = now, to_phone(103u, 3u);        /* (2: it takes SCAN's four tones; 3: LIVE too) */
        if (ph.talks && was_hand != ph.hand && !testing(0)) {
            if (!(set.mode == M_MINI && was_hand == 2u))   /* (linking a phone doesn't end MINI; its buttons do) */
                mode_set(ph.hand ? M_HAND : M_WAND, 0);
            was_hand = ph.hand;
        }
    } else {
        if (!testing(1))
            ph.talks = 0, ph.n = 0, ph.turn = 0, ph.reads = 0;
        was_hand = 2;
    }
    if (rec.on && rec.n >= REC_N) {
        rec.on = 0, rec.full = 1;
        app_say("TEST KEPT", "PLUG IN USB");
    }
    if (rec.on && (set.mode != M_MINI || !pl.field))
        rec.on = 0;
    stream();
    if (P(P_COLOR) != color)
    {
        static const uint16_t HIGH[5] = {RGB(24, 24, 24), RGB(140, 140, 140), RGB(212, 212, 212), RGB(255, 196, 40), RGB(255, 232, 0)};
        uint32_t k;
        palette_set((uint32_t)(color = P(P_COLOR)));
        for (k = 0; k < 5u && color == 5; k++)
            pal[k] = HIGH[k];
    }
    speak();
    if ((int32_t)(now - t_draw) >= 12) {
        t_draw = now;
        if ((P(P_PRINT) ^ ui.zoom) != print) {       /* the other print: the whole screen anew */
            print = P(P_PRINT) ^ ui.zoom, part = 0;
            lcd_fill(0, 0, 240, 240, C_BLACK);
        }
        if (part == 1u && !print && P(P_MOTION) && now - t_pic < 500u && was_page == ui.page && ui.t_knob == was_knob)
            part = 2u;                   /* (CALM: the picture moves twice a second, and at once when you change something) */
        if (part == 1u)
            t_pic = now, was_page = ui.page, was_knob = ui.t_knob;
        if (print) draw_large(part); else draw_page(part);
        part = (part + 1u) % 5u;
    }
}

#ifdef PLAT_HOST
#include <stdio.h>
#include <stdlib.h>
static struct { int field, near, was; } sim;
void plat_ble_want_fast(int slower) { (void)slower; }
void plat_field(int mode) { sim.field = sim_ant = mode; }   /* (sim.was: MINI had it) */
void app_host_key(uint32_t k, uint32_t vel, uint32_t press) { (void)k, (void)vel, (void)press; }
/* The antenna row's level as a real FM-1's moves (measured by cable, December 2026): 543 at rest; about 938 when it has just been keys, a key pressed
 * holds it at 60, and either way it is back with a time constant of 98 ms, not at once */
static float row_off;
static uint32_t row_level(float at)      /* a round is due: at, what it would read at rest */
{
    if (plat_keys() & 0xFFE00u)
        row_off = 60.0f - at;
    else
        row_off *= 0.9669f;
    return (uint32_t)(at + row_off + 0.01f);
}
static uint32_t row_look(float at) { return (uint32_t)((plat_keys() & 0xFFE00u ? 60.0f : at + row_off) + 0.01f); }
void app_host_tick(void) {}
#ifdef PLAT_WEB
int tw_mode(void) { return set.mode | (slide() ? 8 : 0); }
void app_host_ms(void)                   /* the hum measured on a real FM-1 by cable, a hand web_mm over the keys (-1 none) */
{
    static uint32_t acc, k;
    static const float MM[5] = {0, 20, 50, 100, 200}, HUM[5] = {4.25f, 1.13f, 0.75f, 0.51f, 0.43f};
    uint32_t n, i;
    float a = 0.43f, w, m = (float)web_mm;
    acc += 303u;
    if (acc < 1000u)
        return;
    acc -= 1000u;
    if (!sim.field) {
        row_off = 395.0f;
        return;
    }
    for (i = 0; i < 4u && web_mm >= 0; i++)
        if (m >= MM[i] && m < MM[i + 1u])
            a = HUM[i] * fm_powf(HUM[i + 1u] / HUM[i], (m - MM[i]) / (MM[i + 1u] - MM[i]));
    w = (float)(k++ % 101u) * (20.0f / 101.0f);   /* 60 Hz in rounds of 3.3 ms */
    w -= (float)(int32_t)w;
    if (sim.field == 3) {                /* both rows (measurements/two rows on usb 1): the share goes over around key 9, and past key 19 it fades. A key held is a finger there */
        const uint32_t held = plat_keys();
        float at = (float)web_x * 0.026f, t = fm_clampf(a - 0.43f, 0.0f, 2.2f), sh, b = fm_sinf(w * 6.2831853f);
        for (i = 0; i < NKEYS; i++)
            if (held >> i & 1u)
                at = (float)i, t = 2.2f;
        sh = 0.85f - 0.78f * fm_clampf((at - 3.0f) / 11.0f, 0.0f, 1.0f);
        t *= fm_clampf(1.0f - (at - 18.0f) / 4.0f, 0.0f, 1.0f);
        row_off *= 0.9669f;
        for (n = 0; n < 11u; n++)
            app_field_sample((uint32_t)(151.0f + row_off + (0.64f + t * (1.0f - sh)) * b + ((float)n + 0.5f) / 11.0f), n, 0);
        for (n = 0; n < 10u; n++)
            app_field_sample((uint32_t)(178.0f + row_off + (0.65f + t * sh) * b + ((float)n + 0.5f) / 10.0f), n + 1u, 2);
        return;
    }
    for (n = 0; n < 11u; n++)
        app_field_sample(n ? row_look(431.0f + a * fm_sinf(w * 6.2831853f) + ((float)n + 0.5f) / 11.0f) : row_level(431.0f + a * fm_sinf(w * 6.2831853f) + 0.5f / 11.0f), n, 0);
}
#else
static void left_row(uint32_t ms)        /* (invented: a hand is over it while one of its keys is down) */
{
    uint32_t n;
    float w = (float)(ms % 50u) * 0.06f;
    for (n = 1; n < 11u && sim.field == 3; n++)
        app_field_sample((uint32_t)(500.5f + (plat_keys() & 0x1FFu ? 8.0f : 0.5f) * fm_sinf((w - (float)(int32_t)w) * 6.2831853f)), n, 2);
}
void app_host_ms(void)                   /* the hum of a hand resting on the keys while any key is down */
{
    static uint32_t acc;
    acc += 303u;
    if (acc >= 1000u && getenv("TW_ROWS") && set.mode == M_MINI) {     /* both rows as a real FM-1 read them, a pair a round. Time goes on while they are keys */
        static FILE *fp;
        static uint32_t since;
        int m, l, i;
        if (!fp && !(fp = fopen(getenv("TW_ROWS"), "r")))
            exit(2);
        since = sim.field ? since + 1u : 0u;
        if (sim.field == 3 && fscanf(fp, "%d %d", &m, &l) == 2) {
            const float off = 780.0f * fm_powf(0.9669f, (float)(since > 400u ? 400u : since));      /* (it comes back from keys as a real one does) */
            for (i = 0; i < 11; i++)
                app_field_sample((uint32_t)(m / 11 + (i < m % 11)) + (uint32_t)off, (uint32_t)i, 0);
            for (i = 0; i < 10; i++)
                app_field_sample((uint32_t)(l / 10 + (i < l % 10)) + (uint32_t)off, (uint32_t)i + 1u, 2);
        }
        if (getenv("TW_TRACE") && plat_ms() % 100u < 4u)
            printf("trace %u here %d t %.2f l %.2f m %.2f x %.3f cents %d level %.2f off %d rest %d\n", plat_ms(), pl.here, (double)pl.raw, (double)sl.dl, (double)sl.dm, (double)pl.x, (int)(air_note_now() * 100.0f), (double)ctl[ctl_i].level, sl.off, sl.rest);
    } else if (acc >= 1000u && getenv("TW_KEYS") && (sim.field || sim.was)) {   /* a real FM-1's readings played back: tests/data */
        static FILE *fp;
        int v, i;
        if (!sim.field)                  /* (time goes on while the row is keys; and it comes back with a jump) */
            row_off = 395.0f;
        sim.was = set.mode == M_MINI;
        if (!fp && !(fp = fopen(getenv("TW_KEYS"), "r")))
            exit(2);
        if (fscanf(fp, "%d", &v) == 1 && sim.field)
            for (i = 0; i < 11; i++)
                app_field_sample(i ? row_look((float)(v / 11 + (i < v % 11))) : row_level((float)(v / 11 + (0 < v % 11))), (uint32_t)i, 0);
        left_row(plat_ms());
        if (getenv("TW_TRACE") && plat_ms() % 100u < 4u)
            printf("trace %u here %d raw %.2f base %.3f cents %d level %.2f lock %.3f h %.3f\n", plat_ms(), pl.here, (double)pl.raw, (double)pl.base, (int)(air_note_now() * 100.0f), (double)ctl[ctl_i].level, (double)pl.slow, (double)pl.h);
    } else if (acc >= 1000u && sim.field) {
        uint32_t n, ms = plat_ms();
        float w = (float)(ms % 50u) * 0.06f, a = plat_keys() ? 0.8f : 0.05f;
        for (n = 0; n < 11u; n++)
            app_field_sample((uint32_t)(552.5f + a * fm_sinf((w - (float)(int32_t)w) * 6.2831853f) + (float)(n % 4u) * 0.25f + 0.1f), n, 0);
        left_row(ms);
    }
    if (acc >= 1000u)
        acc -= 1000u;
}
#endif
#include <stdio.h>
#include <string.h>
#ifndef PLAT_WEB
#include "tests/audit.inc"
#else
static int audit(void) { return 0; }
#endif
int app_expect(const char *what, int *got)
{
    uint32_t p;
    if (!strcmp(what, "audit")) *got = audit();
    else if (!strcmp(what, "fresh")) {   /* what is saved, by which build, and what a start makes of it: 0 all as it should be */
        *got = 0;
        defaults(), P(P_APAT) = 2, P(P_VOLH) = 2, P(P_PRINT) = 1, P(P_COLOR) = 3, set.hi[1] = 50.0f;
        plat_store_save(OBJ_SET, &set, sizeof set), app_init();
        *got |= P(P_APAT) == 2 && P(P_VOLH) == 2 && set.hi[1] == 50.0f ? 0 : 1;      /* this one's own: kept */
        set.build = TW_BUILD - 1, plat_store_save(OBJ_SET, &set, sizeof set), app_init();
        *got |= !P(P_APAT) && !P(P_VOLH) && set.hi[1] == HI_DEF[1] && P(P_PRINT) == 1 && P(P_COLOR) == 3 && set.build == TW_BUILD ? 0 : 2;       /* another's: afresh, but print and color */
        P(P_APAT) = 2, P(P_COLOR) = 2, set.ver = 1, set.n = 64, plat_store_save(OBJ_SET, &set, 156u), app_init();
        *got |= !P(P_APAT) && P(P_CCHD) == 1 && P(P_PRINT) == 1 && P(P_COLOR) == 2 ? 0 : 4;        /* 0.3's */
        defaults(), plat_store_save(OBJ_SET, &set, sizeof set);
    }
    else if (!strcmp(what, "mode")) *got = set.mode;
    else if (!strncmp(what, "in:", 3)) p = (uint32_t)strtoul(what + 3, 0, 16), midi_msg(p >> 20 | (p >> 16 & 0xFFu) << 8 | (p >> 8 & 127u) << 16 | (p & 127u) << 24, PORT_USB), *got = 0;      /* (a message by the simulated cable) */
    else if (!strcmp(what, "band")) *got = band;
    else if (!strcmp(what, "sounding")) *got = playing;
    else if (!strcmp(what, "page")) *got = ui.page;
    else if (!strcmp(what, "cents")) *got = (int)(air_note_now() * 100.0f + 0.5f);
    else if (!strcmp(what, "level")) *got = (int)(ctl[ctl_i].level * 100.0f + 0.5f);
    else if (!strcmp(what, "bright")) *got = (int)(ctl[ctl_i].bright * 100.0f + 0.5f);
    else if (!strcmp(what, "vowel")) *got = (int)(ctl[ctl_i].vowel * 100.0f + 0.5f);
    else if (!strcmp(what, "size")) *got = (int)(ctl[ctl_i].size * 100.0f + 0.5f);
    else if (!strcmp(what, "bend")) *got = (int)(ctl[ctl_i].bend * 100.0f + (ctl[ctl_i].bend < 0.0f ? -0.5f : 0.5f));
    else if (!strcmp(what, "space")) *got = (int)(ctl[ctl_i].space * 100.0f + 0.5f);
    else if (!strcmp(what, "roll")) *got = (int)(pl.src[SRC_ROLL] * 100.0f);
    else if (!strcmp(what, "side")) *got = (int)(pl.src[SRC_SIDE] * 100.0f);
    else if (!strcmp(what, "key0")) *got = (int)(ctl[ctl_i].held[0] & 0x7Fu);
    else if (!strcmp(what, "bykeys")) *got = by_keys();
    else if (!strcmp(what, "drums")) *got = ctl[ctl_i].drum.on ? (int)ctl[ctl_i].drum.mask : -1;
    else if (!strcmp(what, "wild")) *got = (int)(ctl[ctl_i].shake.wild * 100.0f + 0.5f);
    else if (!strcmp(what, "kept")) { for (*got = 0, p = 0; p < 16u; p++) *got += set.kept[p] != 0; }
    else if (!strcmp(what, "busy")) *got = (int)(busy_now * 100.0f + 0.5f);
    else if (!strncmp(what, "hits", 4) && what[4] >= '0' && what[4] < '4') *got = ctl[ctl_i].drum.hits[what[4] - '0'];
    else if (!strcmp(what, "step")) *got = (int)air_drum_step();
    else if (!strcmp(what, "fingers")) *got = hs.n;
    else if (!strcmp(what, "held")) *got = hs.held;
    else if (!strcmp(what, "frozen")) *got = ctl[ctl_i].freeze;
    else if (!strcmp(what, "sings")) { *got = 0; for (p = 0; p < AIR_KEYS; p++) *got += (int)(ctl[ctl_i].held[p] >> 8 & 1u); }
    else if (!strcmp(what, "part")) *got = tr.now ? tr.sec + 1 : 0;
    else if (!strcmp(what, "energy")) *got = (int)(tr.e * 100.0f + 0.5f);
    else if (!strncmp(what, "layer", 5)) *got = tr.lv[atoi(what + 5) % L_N] > 0.5f;
    else if (!strcmp(what, "wrote")) *got = is_genre() ? gn.made : 0;
    else if (!strncmp(what, "pat", 3) && what[3] >= '0' && what[3] < '4') *got = (int)ctl[ctl_i].drum.pat[what[3] - '0'];
    else if (!strcmp(what, "round")) *got = (int)tr.round;
    else if (!strncmp(what, "held", 4)) *got = (int)(ctl[ctl_i].held[atoi(what + 4) & 3] >> 8 & 1u);
    else if (!strcmp(what, "place")) *got = song_on() ? sg.at + 1 : 0;
    else if (!strcmp(what, "mask")) *got = (int)sg.mask;
    else if (!strcmp(what, "plucked")) *got = (int)st_r;
    else if (!strncmp(what, "string", 6)) *got = st_note[atoi(what + 6) & 15];
    else if (!strcmp(what, "chord")) *got = (int)chord_n;
    else if (!strncmp(what, "chord", 5) && what[5] >= '0' && what[5] < '4') *got = chord[what[5] - '0'];
    else if (!strncmp(what, "voice", 5) && what[5] >= '0' && what[5] < '4') *got = (int)(ctl[ctl_i].held[what[5] - '0'] & 0x17Fu);
    else if (!strcmp(what, "vib")) *got = (int)(ctl[ctl_i].vib_st * 100.0f + 0.5f);
    else if (!strcmp(what, "field")) *got = pl.field;
    else if (!strcmp(what, "large")) *got = P(P_PRINT) ^ ui.zoom;
    else if (!strcmp(what, "told")) *got = tl.at >= tl.n ? tl.n : -1;
    else if (!strcmp(what, "sound")) *got = set.sound;
    else if (!strcmp(what, "rec")) *got = rec.full ? (int)rec.n : rec.on ? -1 : 0;
    else if (!strcmp(what, "bpm")) *got = (int)(air_clock_bpm() + 0.5f);
    else if (!strcmp(what, "arp")) *got = (int)(air_arp_now() + 0.5f);
    else if (!strcmp(what, "wobble")) *got = (int)(pt.now * 100.0f);
    else if (!strcmp(what, "vowel")) *got = (int)(ctl[ctl_i].vowel * 100.0f + 0.5f);
    else if (!strncmp(what, "draw", 4) && what[4] >= '0' && what[4] < '5' && what[5] == '.') *got = set.draw[what[4] - '0'][atoi(what + 6) & 63];
    else if (!strcmp(what, "noteX")) *got = (int)(ctl[ctl_i].note * 100.0f + 0.5f);
    else if (!strcmp(what, "low")) *got = (int)(end_at(0) * 10.0f + (end_at(0) < 0.0f ? -0.5f : 0.5f));
    else if (!strcmp(what, "high")) *got = (int)(end_at(1) * 10.0f + 0.5f);
    else if (!strcmp(what, "dirty")) *got = set_dirty;
    else if (what[0] == 'p' && what[1] >= '0' && what[1] <= '9' && (p = (uint32_t)atoi(what + 1)) < P_N) *got = P(p);
    else return 0;
    return 1;
}
#endif
