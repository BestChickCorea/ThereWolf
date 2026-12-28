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
#define SET_VER 2u                       /* 2, from 0.4: room for 128 values */
static struct {
    uint32_t magic;
    uint16_t ver, n;                     /* the layout's number, and how many values p has */
    float lo[2], hi[2];                  /* each way of playing: where the lowest and the highest note are (degrees, cm) */
    int16_t p[128];
    uint8_t mode, sound, same, own;      /* same: bits, SRC_ROLL's and SRC_SIDE's left does what right does. own: 1 CHOIR came with the sound, 2 TILT's job came with CHOIR */
    uint32_t kept[16];                   /* SHAKE: the pattern kept, a step each (air.h) */
    uint32_t build;                      /* which build saved it: another one starts afresh */
} set;
static const float LO_DEF[2] = {-45.0f, 18.0f}, HI_DEF[2] = {60.0f, 75.0f};   /* (under ~16 cm a hand no longer fits in the picture) */
static uint8_t set_dirty;
#define P(x) set.p[x]
#define PF(x) ((float)set.p[x] * 0.01f)
#define RANGE_P (set.mode == M_MINI ? P_MRANGE : P_RANGE)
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
    uint8_t thumb, away, hand, talks;    /* away: face down, or no hand seen; hand: the page is in HAND; talks: it knows 0.1 */
    int8_t teach;                        /* its buttons: 1 the lowest note, 2 the highest */
} ph;
static volatile uint16_t f_v[64];        /* the antenna's rounds */
static volatile uint32_t f_w;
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
static struct { uint16_t v[REC_N]; volatile uint32_t n; volatile uint8_t on; uint8_t usb, full; } rec;
void app_field_sample(uint32_t v, uint32_t col, int tx)
{
    static uint32_t sum, n;
    (void)tx;
    if (col == 0u)
        sum = 0, n = 0;
    sum += v;
    n++;
    if (col == 10u && n == 11u) {
        f_v[f_w & 63u] = (uint16_t)sum;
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
    case 0xE7: ph.vel = (uint16_t)v; break;
    case 0xE8: ph.turn = (uint16_t)v; break;
    case 0x90: ph.thumb = d2 != 0u; break;
    case 0x80: ph.thumb = 0; break;
    case 0xB0:
        if (d1 == 64u)
            ph.away = d2 >= 64u;
        else if (d1 == 102u)
            ph.hand = d2 != 0u, ph.talks = 1, ph.n = 0, ph.shapes = 0;
        else if (d1 == 105u)
            ph.shape = (uint8_t)(d2 & 7u), ph.shapes = 1;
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
static int web_link, web_mm = -1;
static int phone_on(void) { return web_link; }
static int phone_near(void) { return web_link; }
void tw_link(int on) { web_link = on; }
void tw_pkt(uint32_t pkt) { phone_msg(pkt); }
void tw_hand(int mm) { web_mm = mm; }
int tw_mode(void);
#else
static int phone_on(void) { return plat_ble_connected(); }
static int phone_near(void) { return plat_ble_linked(); }
#endif
static void to_phone(uint32_t cc, uint32_t v) { plat_midi_send(0x0Bu | 0xBFu << 8 | cc << 16 | v << 24, TO_BLE_HOST); }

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
static uint8_t playing = 1;
static air_ctl_t ctl[2];                 /* the render reads ctl[ctl_i]; the main loop writes the other, then turns it over */
static volatile uint32_t ctl_i;

static int uses(uint32_t s) { return P(P_M0 + 2 * s) != D_NONE && P(P_M0 + 2 * s + 1) != 0; }
static int choir(void) { return P(P_BY) == 2; }                           /* the keys hold a chord, and the hand sings it: in every mode */
static int by_keys(void) { return choir() || (P(P_BY) && set.mode != M_MINI); }        /* the keys play the notes. (MINI's hand is over the keys: else always by height) */
static int32_t key_note(uint32_t k) { return 53 + (int32_t)k + 12 * (P(P_OCT) - 2); }   /* OCT moves the keys with the hand's range: one octave setting for both */
/* a hand resting on the keys as a control: eleven of them can't play meanwhile, so never while the keys play the notes */
static int keys_hand(void) { return set.mode == M_MINI || ((!by_keys() || choir()) && (uses(SRC_KEYS) || (set.mode == M_WAND ? P(P_VOLW) : P(P_VOLH)) == 2)); }

#ifdef PLAT_WEB
static int on_usb(void) { return 1; }
#elif defined PLAT_HOST
#include <stdlib.h>
static int on_usb(void) { return getenv("TW_USB") != 0; }
#else
static int on_usb(void) { return plat_battery() == 4; }
#endif
static float hum_now(void)               /* the mains hum the keys pick up: 30 rounds, 0.1 s */
{
    float m = 0.0f, best = 0.0f, x[30];
    uint32_t i, w = f_w, h;
    for (i = 0; i < 30u; i++)
        m += x[i] = (float)f_v[(w - 30u + i) & 63u] / 11.0f;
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
        lg = fm_powf(lg + 1e-6f, 1.6f);  /* (evens out the centimetres) */
        if (P(P_DIR))
            lg = 1.0f - lg;
        pl.x += (lg - pl.x) * (dt / (dt + 0.012f));
        pl.src[SRC_MAIN] = pl.x;
    }
}
static void sense(float dt)
{
    static const float EASE_W[3] = {0.020f, 0.005f, 0.002f}, EASE_H[3] = {0.035f, 0.020f, 0.015f}, LEAD[3] = {0.0f, 0.0f, 0.045f};
    const uint32_t now = plat_ms();
    const float bip = (float)ph.roll / 8191.5f - 1.0f;
    float d, k;
    uint32_t want = keys_hand();
    pl.fresh = ph.n && (int32_t)(now - ph.t) < 400;
    if (want != pl.field) {
        pl.field = (uint8_t)want;
        plat_field(want ? 1 : 0);
        pl.hum = 0.0f;
        pl.cal = -1.0f;
    }
#define EASE(s, v) pl.src[s] += ((v) - pl.src[s]) * (dt / (dt + 0.03f))
    if (pl.mode != set.mode) {
        pl.mode = set.mode;
        pl.here = pl.low = 0;
        pl.cal = -1.0f;
    }
    if (set.mode == M_MINI) {
        pl.low = 0;
        sense_mini(dt);
        EASE(SRC_ROLL, 0.0f);
        EASE(SRC_SHAKE, 0.0f);
        EASE(SRC_KEYS, pl.here ? fm_clampf((pl.raw - 0.6f) / 2.4f, 0.0f, 1.0f) : 0.0f);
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
        d = fm_clampf((d - lo) / (hi - lo), 0.0f, 1.0f);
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
static int shakeable(void) { return P(P_APAT) || P(P_DRON); }
static void shake_throw(void)
{
    char t[24] = "SHAKE ";
    set.p[P_THROW] = (int16_t)(P(P_THROW) % 99 + 1);
    if (!P(P_WILD) && mods[D_WILD] < 0.05f)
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
    if (!shakeable() || !pl.here || hs.held) {
        n = 0, calm = 0.5f;
        return;
    }
    calm = calm > 0.0f ? calm - dt : 0.0f;
    if (set.mode == M_WAND && !uses(SRC_SHAKE)) {      /* (a shake with a job of its own does that) */
        if ((float)ph.third * 0.01f > 9.0f && calm <= 0.0f)
            calm = 1.0f, shake_throw();
    } else if (set.mode == M_HAND && !uses(SRC_SIDE)) {        /* three turns within a second, each a fifth of the picture or more */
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
    if (m == 1u && P(P_CCHD)) {          /* one key: a chord of the scale on it */
        static const uint8_t CH[6] = {0, CH_TRIAD, CH_SEVENTH, CH_NINTH, CH_SUS, CH_FIFTHS};
        float by[5], on_ = -1.0f, r = (scale & 0xFFFu) && P(P_SCALE) != SCALE_N - 1 ? air_pull((float)want[0], scale, key, 1.0f, &on_) : (float)want[0];
        const int c_ = air_chord(P(P_SCALE) == SCALE_N - 1 ? 0u : scale, key, r, CH[P(P_CCHD)], by);
        chord_root = (uint8_t)(r + 0.5f);
        for (n = 0; n < (uint32_t)c_ && n < AIR_KEYS; n++)
            want[n] = (uint8_t)(chord_root + (int32_t)(by[n] + 0.5f));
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
        t->held[k] = s ? (fingers() && a >= hs.n ? 0u : 0x100u) | slot[k] : t->held[k] & 0x7Fu;
    }
}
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
    int here;
    shapes(dt);
    real_x = pl.x;
    for (s = 0; s < SRC_N; s++)
        real[s] = pl.src[s];
    if (hs.held) {                         /* a pinch holds it: all is as it was, whatever the hand does now */
        pl.x = hs.hx;
        for (s = 0; s < SRC_N; s++)
            pl.src[s] = hs.hsrc[s];
    }
    here = pl.here || pl.low || hs.held;
    x = pl.x;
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
    s = (uint32_t)(set.mode == M_WAND ? P(P_VOLW) : P(P_VOLH));
    gate = set.mode == M_MINI ? fm_clampf((pl.raw - (on_usb() ? 0.45f : 0.4f)) * 2.3f, 0.0f, 1.0f) : s == 0u ? 1.0f : s == 2u ? pl.src[SRC_KEYS] : set.mode == M_WAND ? (float)ph.thumb : fingers() && choir() ? 1.0f : fm_clampf((pl.src[SRC_OPEN] - 0.15f) * 3.0f, 0.0f, 1.0f);
    vib = P(P_VMODE) == 1 ? 1.0f : P(P_VMODE) == 2 ? fm_clampf((pl.still - (float)P(P_VWAIT) * 0.001f) / 0.5f, 0.0f, 1.0f) : 0.0f;
    c->note = n;
    {   /* the drums: on their own clock, or the one from outside, and the arpeggio's with them */
        const int32_t r = choir() && chord_n ? chord_root : P(P_KEY) + 57;
        busy_now = DEST(P_BUSY, D_BUSY);
        for (s = 0; s < DR_N; s++)
            c->drum.hits[s] = drum_hits(s, busy_now), c->drum.steps[s] = P(P_D0 + 3u * s + 1u), c->drum.turn[s] = P(P_D0 + 3u * s + 2u);
        shake_look(dt);
        c->shake.seed = (uint32_t)P(P_THROW), c->shake.wild = DEST(P_WILD, D_WILD), c->shake.what = P(P_SHWHAT);
        for (s = 0; s < 16u; s++)
            c->shake.kept[s] = set.kept[s];
        c->drum.on = playing && P(P_DRON), c->drum.kit = P(P_KIT), c->drum.mask = P(P_FING) == 2 && set.mode == M_HAND ? (1u << hs.n) - 1u : 15u;
        c->drum.level = PF(P_DLEV) * PF(P_DLEV) * 1.3f, c->drum.duck = PF(P_DUCK), c->drum.send = PF(P_DSEND);
        c->drum.swing = PF(P_ASWG) * 0.34f, c->drum.key = (float)(57 + (r + 120 - 57) % 12), c->drum.step_s = 15.0f / (float)P(P_ATMP);
    }
    c->choir = choir(), c->punch = PF(P_PUNCH);
    if (choir())
        chord_find(scale);
    else
        chord_from = chord_n = 0;        /* (CHOIR always begins with no chord) */
    if (by_keys() && !choir())             /* the keys play the notes: an arpeggio sounds while one is held, hand or no hand */
        c->level = playing && P(P_APAT) && keys_held ? vol * vol : 0.0f;
    else
        c->level = playing && here && (!choir() || (chord_n && (!fingers() || hs.n))) ? gate * vol * vol : 0.0f;
    c->up_s = (float)P(P_GLUP) * 0.001f, c->down_s = (float)P(P_GLDN) * 0.001f;
    c->rise_s = (float)P(P_RISE) * 0.001f, c->fall_s = (float)P(P_FALL) * 0.001f;
    c->vib_st = vib * PF(P_VDEPTH) + fm_clampf(mods[D_VIB], 0.0f, 1.0f) * 1.0f;
    c->vib_hz = (float)P(P_VRATE) * 0.1f;
    c->bend = fm_clampf(mods[D_BEND], -1.0f, 1.0f) * 12.0f;
    c->bright = DEST(P_BRIGHT, D_BRIGHT), c->vowel = DEST(P_VOWEL, D_VOWEL), c->drive = PF(P_DRIVE);
    c->size = DEST(P_SIZE, D_SIZE), c->whisper = DEST(P_WHISP, D_WHISP), c->blend = PF(P_BLEND);
    c->echo = DEST(P_ECHO, D_ECHO), c->space = DEST(P_SPACE, D_SPACE), c->shimmer = DEST(P_SHIM, D_SHIM);
    c->echo_s = (float)P(P_ETIME) * 0.001f;
    c->keys = PF(P_KEYS) * (choir() ? 1.6f : by_keys() ? 1.6f * vol * vol : 1.0f);
    c->voice = P(P_VOICE);
    {   /* the arpeggio: its chord stands on the air's note, held to the scale; or on a key, when the air sets the speed */
        static uint8_t last_key;
        float hurry = fm_clampf(mods[D_ASPD], -1.0f, 1.0f) * 2.0f, step;
        for (s = 0; s < NKEYS; s++)
            if (keys_held >> s & 1u)
                last_key = (uint8_t)(s + 1u);
        c->arp.pat = P(P_APAT), c->arp.chord = P(P_ACHD), c->arp.octs = P(P_AOCT);
        c->arp.key = P(P_SCALE) == SCALE_N - 1 ? 0 : P(P_KEY), c->arp.scale = scale;
        if (P(P_AAIR))
            hurry += pl.x * 3.0f - 1.0f;     /* half as fast at the low end, four times at the high */
        if (P(P_AAIR) || by_keys())
            n = choir() && chord_n ? (float)chord_root : last_key ? (float)key_note(last_key - 1u) : (float)(low + 12);
        if (by_keys())
            c->note = n;                 /* (the voice under an arpeggio stays with the key, not the free hand) */
        c->arp.root = scale & 0xFFFu ? air_pull(n, scale, c->arp.key, 1.0f, &pl.arp_on) : n;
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
            c->held[s] = k && (keys_held >> (k - 1u) & 1u) ? 0x100u | (uint32_t)key_note(k - 1u) : c->held[s] & 0x7Fu;
        ctl[!w].held[s] = c->held[s];
    }
    c->freeze = hs.frozen;
    pl.x = real_x;
    for (s = 0; s < SRC_N; s++)
        pl.src[s] = real[s];
    ctl_i = w;
}

#ifdef PLAT_HOST                         /* (the simulator stamps MIDI by the wall clock, but runs by its own: AE FM1's midi_when) */
static uint32_t rendered;
static uint32_t midi_when(void) { return (uint32_t)((uint64_t)rendered * 24000000u / 44118u); }
#else
static uint32_t midi_when(void) { return plat_midi_in_t24(); }
#endif
static int tst_midi;                     /* (a test over USB may ask to hear MIDI OUT) */
#ifdef PLAT_WEB
static int plat_out_tight(void) { return 0; }
static int plat_out_full(void) { return 0; }
#else
static int plat_out_tight(void) { return plat_midi_out_room(TO_USB) < 16u; }     /* (the notes come first) */
static int plat_out_full(void) { return !plat_midi_out_room(TO_USB); }
#endif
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
        else if ((pkt >> 8 & 0xFFu) >= 0xF8u)        /* a DAW's or a box's clock, by USB or the TRS socket */
            air_clock(pkt >> 8 & 0xFFu, midi_when());
    air_render(l, r, n, &ctl[ctl_i]);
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
static void sound_load(uint32_t s)
{
    uint32_t p, i;
    if (set.own & 1u)                    /* (CHOIR came with the last sound, and goes with it. Chosen by hand it stays) */
        set.p[P_BY] = 0;
    set.own = 0;
    let_go();
    for (i = 0; i < SETS && SOUND[s].set[i][0] >= 0; i++)
        if (SOUND[s].set[i][0] == P_BY && P(P_BY) != 2)
            set.own = 1;
    for (p = 0; p < P_N; p++) {
        for (i = 0; i < sizeof MINE && MINE[i] != p; i++)
            ;
        if (i == sizeof MINE && !(p >= P_DRON && p < P_TCHG) && p < P_WILD)      /* (the drums and SHAKE are yours: a sound leaves them) */
            set.p[p] = par_def(p);
    }
    for (i = 0; i < SETS && SOUND[s].set[i][0] >= 0; i++)
        set.p[SOUND[s].set[i][0]] = SOUND[s].set[i][1];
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
    _Static_assert(P_N <= 127, "set.p has 128 places, and USB counts them in 7 bits");
    air_init();
    const int got = plat_store_load(OBJ_SET, &set, sizeof set);
    if (got != (int)sizeof set || set.magic != SET_MAGIC || set.ver != SET_VER || set.n > P_N || set.mode >= M_N || set.sound >= NSOUND || set.build != TW_BUILD) {
        /* none, or another build's: every build starts afresh. The size of the print and the color stay, for whoever needs them to read it */
        const int old = got >= 24 + 2 * (P_COLOR + 1) && set.magic == SET_MAGIC && set.n > P_COLOR && set.n <= 127u;
        const int16_t big = set.p[P_PRINT], col = set.p[P_COLOR];
        defaults();
        if (old && big >= 0 && big <= PAR[P_PRINT].hi && col >= 0 && col <= PAR[P_COLOR].hi)
            set.p[P_PRINT] = big, set.p[P_COLOR] = col;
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
    pl.on_note = pl.arp_on = -1.0f;
    ctl[0].voice = ctl[1].voice = V_VALVE;
    ctl[0].echo_s = ctl[1].echo_s = 0.3f;
    ctl[0].note = ctl[1].note = 57.0f;
}

/* ---------------------------------------------------------------------------------------- words and screens --- */
#define NONE 255u
typedef struct { const char *name; uint8_t btn, k[4]; } page_t;
enum { PG_HOME, PG_SOUND, PG_NOTES, PG_GLIDE, PG_REACH, PG_FADE, PG_VIB, PG_CTL, PG_FX, PG_PHONE, PG_ARP, PG_ATIME, PG_AMIX, PG_AAIR, PG_CHOIR, PG_OUT, PG_MOUTH, PG_FING, PG_DRUM, PG_PAT, PG_DTIME, PG_TUR, PG_SHAKE, PG_MIDI, PG_N };
static const page_t PAGE[PG_N] = {
    {"PLAY", B_HOME, {P_VOICE, P_RANGE, P_SCALE, P_PULL}}, {"SOUND", B_HOME, {P_BRIGHT, P_VOWEL, P_DRIVE, P_KEYS}},
    {"NOTES", B_EDIT, {P_KEY, P_OCT, P_SCALE, P_PULL}}, {"GLIDE", B_EDIT, {P_GLUP, P_GLDN, P_CURVE, P_DIR}}, {"REACH", B_EDIT, {P_RESP, P_BY, NONE, NONE}},
    {"FADE", B_ENV, {P_VOLW, P_RISE, P_FALL, P_KEYS}}, {"VIBRATO", B_LFO, {P_VMODE, P_VDEPTH, P_VRATE, P_VWAIT}}, {"MOD MATRIX", B_LFO, {NONE, NONE, NONE, NONE}},
    {"ECHO + SPACE", B_FX, {P_ECHO, P_ETIME, P_SPACE, P_SHIM}}, {"PHONE + SCREEN", B_GLO, {P_PRINT, P_COLOR, NONE, NONE}},
    {"ARPEGGIO", B_ARP, {P_APAT, P_ASPD, P_ACHD, P_AOCT}}, {"ARP TIME", B_ARP, {P_ATMP, P_ALEN, P_ASWG, P_ARHY}}, {"ARP MIX", B_ARP, {P_ALEV, P_ALEAD, P_ARING, P_AACC}},
    {"ARP AIR", B_ARP, {P_AAIR, NONE, NONE, NONE}}, {"CHOIR", B_HOME, {P_BY, P_CCHD, P_CSPR, P_CHOLD}}, {"PUNCH", B_FX, {P_PUNCH, NONE, NONE, NONE}}, {"MOUTH", B_HOME, {P_VOWEL, P_SIZE, P_WHISP, P_BLEND}},
    {"FINGERS", B_ENV, {P_FING, P_PINCH, NONE, NONE}},
    {"DRUMS", B_SEQ, {P_BUSY, P_DLEV, P_DUCK, P_KIT}}, {"DRUM PATTERN", B_SEQ, {NONE, P_D0, P_D0 + 1, P_D0 + 2}}, {"DRUM TIME", B_SEQ, {P_ATMP, P_ASWG, P_DSEND, P_FING}}, {"TURING", B_ARP, {P_TCHG, P_TLOOP, P_AOCT, P_APAT}}, {"SHAKE", B_SEQ, {P_WILD, P_THROW, P_SHWHAT, P_KEPT}}, {"MIDI OUT", B_GLO, {P_MOUT, P_MCH, P_MOWN, P_MSOLO}},
};
static struct {
    char msg[2][24];
    uint32_t until, btn, keys;
    uint8_t drum;                        /* PATTERN's own choice */
    uint8_t page, src, teach, big;       /* src: CONTROLS' own choice; teach: 1 asks for the low end, 2 the high */
    uint8_t big_p;                       /* the control just turned, shown large */
    uint32_t t_knob;                     /* when, | 1; and which, for the page's boxes and its line of help */
    uint8_t knob_p;
} ui;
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
    if (ann_on()) {
        cat(t, ui.msg[0]);
        cat(t, " ");
        cat(t, ui.msg[1]);
        ann_say(t, 0, ANN_NOW);
    }
}
static const char *src_name(uint32_t s) { return s == SRC_MAIN ? set.mode == M_WAND ? "TILT" : "HEIGHT" : s == SRC_ROLL && set.mode == M_HAND ? "HAND ROLL" : SRC_NAME[s]; }
static uint32_t src_next(uint32_t s, int32_t e)
{
    int32_t k = (int32_t)s;
    do
        k += e;
    while (k >= 0 && k < SRC_N && !src_has((uint32_t)k));
    return k >= 0 && k < SRC_N ? (uint32_t)k : s;
}
static uint32_t knob(uint32_t k)         /* what knob k does on this page: a parameter, or NONE */
{
    uint32_t p = PAGE[ui.page].k[k];
    if (!src_has(ui.src))
        ui.src = SRC_MAIN;
    if (ui.page == PG_CTL)
        return k == 1u ? P_M0 + 2u * ui.src : k == 2u ? P_M0 + 2u * ui.src + 1u : k == 3u && !two_way(ui.src) ? P_BY : NONE;
    if (ui.page == PG_PAT)
        return k ? P_D0 + 3u * ui.drum + k - 1u : NONE;
    if (p == P_VOLW && set.mode != M_WAND)
        return set.mode == M_HAND ? P_VOLH : NONE;
    return p == P_RANGE ? RANGE_P : p;
}
static const char *pname(uint32_t p) { return ISMOD(p) ? ((p - P_M0) & 1u ? "AMOUNT" : "TO") : PAR[p].name; }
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
            cat(t, v > 0 ? "+" : "");
            num(v, t);
            cat(t, "%");
        } else {
            cat(t, D_NAME[v]);
        }
        return;
    }
    if (p == P_OCT) {                    /* as the note it starts from, whoever plays */
        note_name((float)(by_keys() ? key_note(0) : 12 * (v + 1) + P(P_KEY)), t);
        return;
    }
    if (p == P_AOCT) {
        num(v, t), cat(t, " OCT");
        return;
    }
    if (p == P_VOWEL) {                  /* the letter it is nearest to, and where between */
        cat(t, (const char *const[]){"A", "E", "I", "O", "U"}[(v + 12) / 25]), cat(t, "  "), num(v, t);
        return;
    }
    switch (PAR[p].fmt) {
    case F_LIST: cat(t, p == P_BY && (!v || (v == 1 && set.mode == M_MINI)) ? src_name(SRC_MAIN) : PAR[p].list[v]); break;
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
static const char *idle(uint32_t p)
{
    if (p == P_KEY && P(P_DRON) && P(P_DLEV) && P(P_BUSY) && P(P_D0 + 3 * DR_PERC))
        return 0;                        /* (it tunes the fourth drum, whoever plays the notes) */
    if (p == P_FING || p == P_PINCH) {
        if (set.mode != M_HAND) return "FOR HAND ONLY";
        if (pl.here && !ph.shapes) return "RELOAD THE PHONE'S PAGE";
        if (p == P_FING && P(p) == 2 && !P(P_DRON)) return "DRUMS ARE OFF: PRESS SEQ";
        if (p == P_FING && P(p) < 2 && !choir() && !P(P_DRON)) return "FOR A CHOIR, OR DRUMS";
    }
    if (p == P_VOLH && P(p) == 1 && fingers() && choir()) return "YOUR FINGERS DO THAT";
    if ((p == P_CCHD || p == P_CSPR || p == P_CHOLD) && !choir()) return "KNOB 1: CHOOSE CHOIR";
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
    if (p == P_VOWEL && P(P_VOICE) != V_SINGER) return "ONLY SINGER HAS VOWELS";
    if ((p == P_SIZE || p == P_WHISP || p == P_BLEND) && P(P_VOICE) != V_SINGER) return "ONLY SINGER HAS A MOUTH";
    if (p == P_BLEND && P(P_APAT) && choir() && !P(P_ALEAD)) return "THE ARP PLAYS THE CHORD";
    if (p == P_BRIGHT && P(P_VOICE) == V_SINE) return "A SINE HAS NO BRIGHTNESS";
    if (p == P_PULL && P(P_SCALE) == 0) return "CHOOSE A SCALE FIRST";
    if (p == P_SHIM && !P(P_SPACE)) return "NEEDS SOME SPACE";
    if ((p == P_VDEPTH || p == P_VRATE) && !P(P_VMODE)) return "VIBRATO IS YOUR OWN";
    if (p == P_VWAIT && P(P_VMODE) != 2) return "FOR WHEN STILL ONLY";
    if (p == P_ETIME && !P(P_ECHO)) return "ECHO IS OFF";
    if (p == P_ATMP && air_clock_bpm() > 0.0f) return "A CLOCK SETS IT NOW";
    if ((p == P_ATMP || p == P_ASWG) && P(P_DRON)) return 0;
    if (p > P_APAT && p <= P_ARHY && !P(P_APAT)) return "THE ARP IS OFF";
    if (p >= P_BUSY && p < P_TCHG && !P(P_DRON)) return "DRUMS ARE OFF: PRESS SEQ";
    if (p >= P_BUSY && p < P_TCHG && p != P_DLEV && !P(P_DLEV)) return "DRUM LEVEL IS OFF";
    if ((p == P_MCH || p == P_MOWN || p == P_MSOLO) && !P(P_MOUT)) return "MIDI OUT IS OFF";
    if (p == P_MCH && P(P_MOUT) == 2) return "MPE USES 1 TO 8";
    if (p >= P_WILD && p <= P_KEPT) {
        if (!shakeable()) return "START ARP OR THE DRUMS FIRST";
        if (P(P_SHWHAT) == 1 ? !P(P_APAT) : P(P_SHWHAT) == 2 && !P(P_DRON)) return P(P_SHWHAT) == 1 ? "THE ARP IS OFF" : "DRUMS ARE OFF: PRESS SEQ";
        if ((p == P_THROW || (p == P_SHWHAT && !P(P_KEPT))) && !P(P_WILD) && mods[D_WILD] < 0.02f) return "TURN WILD UP FIRST";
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
static void turn(uint32_t p, int32_t e)
{
    int32_t lo, hi, s = ISMOD(p) ? ((p - P_M0) & 1u ? 5 : 1) : PAR[p].step;
    char t[48], v[24];
    par_range(p, &lo, &hi);
    if (ISMOD(p) && !((p - P_M0) & 1u) && P(p) == D_NONE && e > 0 && !P(p + 1u))
        set.p[p + 1u] = 40;              /* a first job starts with enough to hear */
    set.p[p] = (int16_t)clamp((P(p) / s + e) * s, lo, hi);
    if (p == P_BY && set.mode == M_MINI && P(p) == 1)
        set.p[p] = e > 0 ? 2 : 0;        /* (MINI has two: its own height, and CHOIR) */
    if (p == P_BY && ui.page == PG_CTL)
        ui.src = SRC_MAIN;               /* (the row it's about) */
    if (p == P_KEPT)
        keep(P(p));
    if (p == P_BY)
        set.own &= (uint8_t)~1u, choir_jobs();
    if (p == P_M0 || p == P_M0 + 1)
        set.own &= (uint8_t)~2u;         /* (yours now) */
    set_dirty = 1;
    ui.big = 1;
    ui.big_p = ui.knob_p = (uint8_t)p;
    ui.t_knob = plat_ms() | 1u;
    ui.until = plat_ms() + 1600u;
    if (ann_on()) {
        pval(p, v);
        t[0] = 0;
        cat(t, pname(p));
        cat(t, " ");
        cat(t, v);
        ann_say(t, 0, ANN_NOW);
    }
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
    if (ann_on())
        ann_say(PAGE[p].name, 0, ANN_NOW);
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
static void input(void)
{
    const uint32_t btn = in_btn(), hit = btn & ~ui.btn, keys = in_keys();
    uint32_t k, s;
    int32_t e;
    char t[24];
    static uint32_t arp_t, glo_t;        /* ARP, GLO are down since */
    static uint8_t arp_was, arp_last = ARP_UP, seq_was;
    static uint32_t seq_t, save_t;
    ui.btn = btn;
    if (hit >> B_GLO & 1u)
        glo_t = plat_ms() | 1u;
    if (!(btn >> B_GLO & 1u))
        glo_t = 0;
    if (glo_t && (int32_t)(plat_ms() - glo_t) >= 1500)         /* held: large print on or off, as Subtract 101's Zoom */
        glo_t = 0, set.p[P_PRINT] ^= 1, set_dirty = 1, app_say("PRINT", PRINT_NAME[P(P_PRINT)]);
    if (hit >> B_ARP & 1u)
        arp_t = plat_ms() | 1u, arp_was = P(P_APAT) != 0;
    if (!(btn >> B_ARP & 1u))
        arp_t = 0;
    if (arp_t && arp_was && (int32_t)(plat_ms() - arp_t) >= 600)   /* held: off, from any page. (A tap when it's off starts it) */
        arp_t = 0, arp_last = (uint8_t)P(P_APAT), set.p[P_APAT] = 0, set_dirty = 1, app_say("ARPEGGIO", "OFF");
    if (hit >> B_SEQ & 1u)
        seq_t = plat_ms() | 1u, seq_was = P(P_DRON) != 0;
    if (!(btn >> B_SEQ & 1u))
        seq_t = 0;
    if (seq_t && seq_was && (int32_t)(plat_ms() - seq_t) >= 600)   /* held: the drums stop, as ARP does */
        seq_t = 0, set.p[P_DRON] = 0, set_dirty = 1, app_say("DRUMS", "OFF");
    if (save_t && btn >> B_SAVE & 1u && (int32_t)(plat_ms() - save_t) >= 700) {
        save_t = 0;
        if (shakeable() && (P(P_WILD) || mods[D_WILD] > 0.02f || P(P_KEPT)))
            keep(1), app_say("KEPT", "YOUR PATTERN");
        else
            app_say("NOTHING SHAKEN", "TO KEEP");
    } else if (save_t && !(btn >> B_SAVE & 1u)) {
        save_t = 0;
        if (testing(0))
            app_say("BEING TESTED", "NOT SAVED");
        else if (plat_store_save(OBJ_SET, &set, sizeof set) == 0)
            set_dirty = 0, app_say("SAVED", "");
        else
            app_say("SAVE", "FAILED");
    }
    for (k = 0; k < NB; k++) {
        if (!(hit >> k & 1u))
            continue;
        for (s = 0; s < PG_N && PAGE[s].btn != k; s++)
            ;
        if (s < PG_N) {                  /* a page's button: its first page, then the next each press */
            uint32_t q = ui.page;
            do                           /* the next page of this button, and round again */
                q = (q + 1u) % PG_N;
            while (PAGE[q].btn != k);
            if (k == B_ARP && !arp_was) {    /* off: it starts, on its first page */
                page_set(PG_ARP);
                set.p[P_APAT] = arp_last ? arp_last : ARP_UP, set_dirty = 1;
                app_say("ARPEGGIO", "ON");
                continue;
            }
            if (k == B_SEQ && !seq_was) {
                page_set(PG_DRUM);
                set.p[P_DRON] = 1, set_dirty = 1;
                app_say("DRUMS", "ON");
                continue;
            }
            page_set(PAGE[ui.page].btn == k ? q : s);
        } else if (k == B_SEL) {
            mode_set((set.mode + 1u) % M_N, 1);
        } else if (k == B_PLAY && btn >> B_ARP & 1u) {   /* ARP held, PLAY tapped in time: the tempo (Subtract 101's) */
            static uint32_t tap_t;
            const uint32_t now = plat_ms(), dt = now - tap_t;
            arp_t = 0;                   /* (this hold isn't the one that stops it) */
            tap_t = now;
            if (dt >= 250u && dt <= 1500u)
                turn(P_ATMP, (int32_t)((60000u + dt / 2u) / dt) - P(P_ATMP));
            else
                app_say("TAP PLAY", "IN TIME");
        } else if (k == B_PLAY) {
            playing ^= 1u;
            app_say("SOUND", playing ? "ON" : "OFF");
        } else if (k == B_OCTDN || k == B_OCTUP) {
            turn(P_OCT, k == B_OCTUP ? 1 : -1);
        } else if (k == B_REC && (btn >> B_ARP & 1u || btn >> B_SEQ & 1u)) {     /* ARP or SEQ held, REC tapped: a throw, in any way of playing */
            arp_t = seq_t = 0;
            shake_throw();
        } else if (k == B_REC && ui.page == PG_PHONE && set.mode == M_MINI) {
            if (rec.on) {
                rec.on = 0;
                app_say("TEST", "STOPPED");
            } else {
                rec.n = 0, rec.full = 0, rec.usb = (uint8_t)on_usb(), rec.on = 1;
            }
        } else if (k == B_REC) {         /* the reach, shown: low, then high */
            if (!pl.here) {
                app_say(set.mode == M_MINI ? "TOUCH THE KEYS" : set.mode == M_HAND ? "SHOW IT YOUR HAND" : "LINK THE PHONE", "FIRST");
            } else if (ui.teach != 1u && ui.teach != 2u) {
                ui.teach = 1;
                if (ann_on())
                    ann_say("GO TO YOUR LOWEST NOTE AND PRESS REC", 0, ANN_NOW);
            } else if (ui.teach == 1u) {
                end_set(0, pl.raw);
                ui.teach = 2;
                if (ann_on())
                    ann_say("NOW YOUR HIGHEST AND PRESS REC", 0, ANN_NOW);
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
            if (ann_on())
                ann_say(src_name(ui.src), 0, ANN_NOW);
        } else if (ui.page == PG_PAT && k == EN_K1) {
            ui.drum = (uint8_t)clamp((int32_t)ui.drum + (e > 0 ? 1 : -1), 0, DR_N - 1);
            ui.t_knob = plat_ms() | 1u, ui.knob_p = NONE;
            if (ann_on())
                ann_say(DRUM_NAME[ui.drum], 0, ANN_NOW);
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
    (void)t;
    s = 1u << PAGE[ui.page].btn;
    plat_glow(1);
    plat_leds(btn | s | (playing && !((hs.held || hs.frozen) && plat_ms() / 300u % 2u) ? 1u << B_PLAY : 0u) | (set.mode != M_WAND ? 1u << B_SEL : 0u) | (set_dirty ? 1u << B_SAVE : 0u) | (ui.teach ? 1u << B_REC : 0u) | (P(P_APAT) ? 1u << B_ARP : 0u) | (P(P_DRON) ? 1u << B_SEQ : 0u), choir() ? keys | chord_keys() : keys);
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
    const int32_t n = (int32_t)(air_note_now() + 0.5f), use = (P(P_FING) ? 1 : 0) | (P(P_PINCH) ? 2 : 0), h = (hs.held ? 1 : hs.frozen ? 2 : 0) + ((hs.held || hs.frozen) && while_pinched() ? 2 : 0);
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
    if (by_keys() && !choir()) return "PLAY THE KEYS";
    if (choir() && !chord_n) return "PRESS A KEY FOR A CHORD";
    if (hs.held) return 0;
    if (set.mode == M_MINI) return pl.cal != 0.0f ? "HANDS OFF A MOMENT" : pl.here ? 0 : "HAND CLOSE TO THE KEYS";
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
                if (text_w(&FONT_B, t) + text_w(&FONT_XS, i == 3u ? "PULL" : pname(p)) < 106)
                    cv_text(6 + (int32_t)(i & 1u) * 122, (int32_t)(i >> 1) * 24 + 5, &FONT_XS, i == 3u ? "PULL" : pname(p), C_GRAY);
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
        const char *const NAME[4] = {"PRINT", "COLOR", set.mode == M_MINI ? "HAND / ROOM" : "PHONE", "ENGINE"};
        t[0] = 0;
        if (i < 2u)
            pval(knob(i), t);
        else
            info(i, t);
        row(0, NAME[i], t, 0);
    } else if (ui.page == PG_PAT && !i) {
        row(0, "DRUM", DRUM_NAME[ui.drum], !P(P_DRON));
    } else if ((p = knob(i)) != NONE) {
        pval(p, t);
        row(0, pname(p), t, idle(p) != 0);
    } else if (ui.page == PG_REACH && i >= 2u) {
        const float v = end_at(i == 3u) * (set.mode == M_MINI ? 10.0f : 1.0f);
        t[0] = 0;
        num((int32_t)(v + (v < 0.0f ? -0.5f : 0.5f)), t);
        cat(t, set.mode == M_MINI ? "" : set.mode ? " CM" : " DEG");
        row(0, i == 2u ? "LOWEST AT" : "HIGHEST AT", t, 0);
        if (i == 3u)
            cv_text(8, 38, &FONT_XS, "REC SETS BOTH", C_GRAY);
    }
    if (ui.page == PG_AAIR && i) {
        static const char *const SAY[3][2] = {{"YOUR HAND MOVES THE CHORD", "YOUR HAND SETS THE SPEED"}, {"UP AND DOWN THE SCALE.", "A KEY SETS THE CHORD'S NOTE."}, {"ROLL OR THUMB CAN SET THE", "SPEED TOO: LFO, TWICE."}};
        cv_text(8, i == 3u ? 14 : 12, &FONT_B, i == 3u ? SAY[2][0] : SAY[i - 1u][P(P_AAIR)], i == 3u ? C_GRAY : C_WHITE);
        if (i == 3u)
            cv_text(8, 32, &FONT_B, SAY[2][1], C_GRAY);
    }
    if (ui.page == PG_PHONE && i == 2u && set.mode == M_MINI)
        cv_text(8, 38, &FONT_XS, rec.full ? "TEST KEPT: PLUG IN USB" : "REC: A 48 SECOND TEST", C_GRAY);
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
    ann_tick(plat_ms());
}
/* ------------------------------------------- a computer reads MINI: the frames of the measuring build (docs/PROTOCOL.md) --- */
static uint8_t tx[360];
static uint32_t txn;
static struct { uint32_t t, r, at; uint8_t src, play, seq; uint16_t mark; uint32_t until; } host;   /* play: 1 the test kept, 2 as it comes */
static void p1(uint32_t v) { if (txn < sizeof tx - 1u) tx[txn++] = (uint8_t)(v & 127u); }
static void p2(uint32_t v) { p1(v), p1(v >> 7); }
static void begin(uint32_t c) { static const uint8_t H[4] = {0xF0, 0x7D, 0x54, 0x57}; for (txn = 0; txn < 4u; txn++) tx[txn] = H[txn]; p1(c); }
static int end(void) { tx[txn++] = 0xF7; return plat_sysex_send(tx, txn); }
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
        p2(host.play == 1u ? rec.v[host.at++] : f_v[host.r++ & 63u]), p2(8192u);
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
        if (p[4] == 0u && x < 6u)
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
    static uint32_t t_draw, t_hi, part, was_hand = 2;
    static int32_t print, color = -1;
    const uint32_t now = plat_ms();
    test_tick();
    input();
    play();
    phone_tell(plat_ms());
    link_fast(now);
    if (phone_on()) {          /* who we are, every 2 s until the page has said its mode */
        if (!ph.talks && (int32_t)(now - t_hi) >= 1000)
            t_hi = now, to_phone(103u, 1u);
        if (ph.talks && was_hand != ph.hand && !testing(0)) {
            if (!(set.mode == M_MINI && was_hand == 2u))   /* (linking a phone doesn't end MINI; its buttons do) */
                mode_set(ph.hand ? M_HAND : M_WAND, 0);
            was_hand = ph.hand;
        }
    } else {
        if (!testing(1))
            ph.talks = 0, ph.n = 0, ph.turn = 0;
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
        palette_set((uint32_t)(color = P(P_COLOR)));
    speak();
    if ((int32_t)(now - t_draw) >= 12) {
        t_draw = now;
        if (P(P_PRINT) != print) {       /* the other print: the whole screen anew */
            print = P(P_PRINT), part = 0;
            lcd_fill(0, 0, 240, 240, C_BLACK);
        }
        if (print) draw_large(part); else draw_page(part);
        part = (part + 1u) % 5u;
    }
}

#ifdef PLAT_HOST
#include <stdio.h>
#include <stdlib.h>
static struct { int field, near; } sim;
void plat_ble_want_fast(int slower) { (void)slower; }
void plat_field(int mode) { sim.field = mode; }
void app_host_key(uint32_t k, uint32_t vel, uint32_t press) { (void)k, (void)vel, (void)press; }
void app_host_tick(void) {}
#ifdef PLAT_WEB
int tw_mode(void) { return set.mode; }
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
    if (!sim.field)
        return;
    for (i = 0; i < 4u && web_mm >= 0; i++)
        if (m >= MM[i] && m < MM[i + 1u])
            a = HUM[i] * fm_powf(HUM[i + 1u] / HUM[i], (m - MM[i]) / (MM[i + 1u] - MM[i]));
    w = (float)(k++ % 101u) * (20.0f / 101.0f);   /* 60 Hz in rounds of 3.3 ms */
    w -= (float)(int32_t)w;
    for (n = 0; n < 11u; n++)
        app_field_sample((uint32_t)(431.0f + a * fm_sinf(w * 6.2831853f) + ((float)n + 0.5f) / 11.0f), n, 0);
}
#else
void app_host_ms(void)                   /* the hum of a hand resting on the keys while any key is down */
{
    static uint32_t acc;
    acc += 303u;
    if (acc >= 1000u && sim.field && getenv("TW_KEYS")) {   /* a real FM-1's readings played back: tests/data */
        static FILE *fp;
        int v, i;
        if (!fp && !(fp = fopen(getenv("TW_KEYS"), "r")))
            exit(2);
        if (fscanf(fp, "%d", &v) == 1)
            for (i = 0; i < 11; i++)
                app_field_sample((uint32_t)(v / 11 + (i < v % 11)), (uint32_t)i, 0);
        if (getenv("TW_TRACE") && plat_ms() % 100u < 4u)
            printf("trace %u here %d raw %.2f base %.3f cents %d level %.2f lock %.3f h %.3f\n", plat_ms(), pl.here, (double)pl.raw, (double)pl.base, (int)(air_note_now() * 100.0f), (double)ctl[ctl_i].level, (double)pl.slow, (double)pl.h);
    } else if (acc >= 1000u && sim.field) {
        uint32_t n, ms = plat_ms();
        float w = (float)(ms % 50u) * 0.06f, a = plat_keys() ? 0.8f : 0.05f;
        for (n = 0; n < 11u; n++)
            app_field_sample((uint32_t)(552.5f + a * fm_sinf((w - (float)(int32_t)w) * 6.2831853f) + (float)(n % 4u) * 0.25f + 0.1f), n, 0);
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
    else if (!strcmp(what, "chord")) *got = (int)chord_n;
    else if (!strncmp(what, "chord", 5) && what[5] >= '0' && what[5] < '4') *got = chord[what[5] - '0'];
    else if (!strncmp(what, "voice", 5) && what[5] >= '0' && what[5] < '4') *got = (int)(ctl[ctl_i].held[what[5] - '0'] & 0x17Fu);
    else if (!strcmp(what, "vib")) *got = (int)(ctl[ctl_i].vib_st * 100.0f + 0.5f);
    else if (!strcmp(what, "field")) *got = pl.field;
    else if (!strcmp(what, "sound")) *got = set.sound;
    else if (!strcmp(what, "rec")) *got = rec.full ? (int)rec.n : rec.on ? -1 : 0;
    else if (!strcmp(what, "bpm")) *got = (int)(air_clock_bpm() + 0.5f);
    else if (!strcmp(what, "arp")) *got = (int)(air_arp_now() + 0.5f);
    else if (!strcmp(what, "noteX")) *got = (int)(ctl[ctl_i].note * 100.0f + 0.5f);
    else if (!strcmp(what, "low")) *got = (int)(end_at(0) * 10.0f + (end_at(0) < 0.0f ? -0.5f : 0.5f));
    else if (!strcmp(what, "high")) *got = (int)(end_at(1) * 10.0f + 0.5f);
    else if (!strcmp(what, "dirty")) *got = set_dirty;
    else if (what[0] == 'p' && what[1] >= '0' && what[1] <= '9' && (p = (uint32_t)atoi(what + 1)) < P_N) *got = P(p);
    else return 0;
    return 1;
}
#endif
