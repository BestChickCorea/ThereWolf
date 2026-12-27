/* SPDX-License-Identifier: MPL-2.0 */
/* ThereWolf 0.0.x, the measuring build. It answers one question: what can an FM-1 feel of a hand, or of a phone?
 *
 * Two ways to play, SEL switches between them:
 *   HAND  a bare hand. SEND: two of the keyboard's rows send a signal, a third floats and listens, and a hand changes what
 *         gets across. HUM: that row only listens, for the mains hum a hand brings (0.0.1, on USB: felt to 5 cm; on battery a
 *         third of it). Eleven keys are dead in both. PHONE: a phone lies still beside the
 *         FM-1, linked by Bluetooth, and the hand waves between them. ROOM: the Wi-Fi beacons already in the air.
 *   WAND  an Android phone in the hand (web/wand.html). TILT: its own motion sensors. DISTANCE: its Bluetooth strength.
 *
 * Every raw reading goes to the computer over USB (tools/therewolf-mcp records and analyses it). PLAY records a labelled
 * capture: K2 the distance, K3 how long. With no computer it keeps each capture's sums until one asks. HOME: a tone follows the reading. OCT- / OCT+ : this is far / this is near. */
#include "fastmath.h"

enum { M_HAND, M_WAND };
enum { S_SEND, S_HUM, S_PHONE, S_ROOM, S_TILT, S_DIST, S_N };
static const char *const S_NAME[S_N] = {"SEND", "HUM", "PHONE", "ROOM", "TILT", "DISTANCE"};
static const char *const S_DO[S_N] = {"HAND OVER THE KEYS", "HAND OVER THE KEYS", "HAND BY THE PHONE", "HAND BY THE FM-1",
                                      "HOLD THE PHONE", "PHONE FROM THE FM-1"};
#define D_NONE 127u                      /* nothing near: the baseline */
#define D_MOVE 126u                      /* slowly in and out */
static const uint8_t DIST[] = {D_NONE, 0, 2, 5, 10, 15, 20, 30, 40, 60, 80, 100, 120, D_MOVE};
#define ND (sizeof DIST)
#define COUNT_MS 3000u                   /* time to get the hand there */

static struct {
    uint8_t mode, src, dist, secs, tone;             /* dist: an index into DIST */
    uint8_t last[2];                                 /* each mode's source, kept when SEL switches */
    uint16_t mark;                                   /* captures so far */
    uint8_t phase;                                   /* 0 idle, 1 the countdown, 2 capturing */
    uint32_t t_phase;
    uint32_t t_host;                                 /* the computer's last word (plat_ms | 1), 0 none */
} st;

/* ------------------------------------------------------------ the readings, each a one-writer ring --- */
#define RN 64u
typedef struct { uint16_t sum; int16_t dif; } fld_t;
static volatile fld_t f_v[RN];                       /* the antenna, a round each: its 11 readings summed; those with the rows
                                                      * sending less the others */
static volatile uint32_t f_w;
static uint32_t f_r, f_r2;
typedef struct { uint32_t t; uint16_t w2, w1; uint8_t ch; } sig_t;
static volatile sig_t b_v[RN];                       /* Bluetooth packets */
static volatile uint32_t b_w;
static uint32_t b_r;
typedef struct { uint32_t t; uint8_t i; int8_t rssi; } bcn_t;
static bcn_t w_v[RN];                                /* beacons */
static uint32_t w_w, w_r;
typedef struct { uint32_t t; uint16_t tilt, roll, acc, seq, rtt; } pose_t;
static volatile pose_t p_v[RN];                      /* the wand */
static volatile uint32_t p_w;
static uint32_t p_r;
static volatile pose_t p_now;
static volatile uint16_t thumb_x, thumb_y;
static volatile uint8_t thumb_on, face_down;
static uint8_t lost;                                 /* readings overwritten before they went out */

void app_key_sample(uint32_t key, uint32_t v, uint32_t ticks, int driven) { (void)key, (void)v, (void)ticks, (void)driven; }
int app_key_drive(uint32_t key) { (void)key; return 0; }
void app_key_probe(uint32_t key, uint32_t v, uint32_t pressed) { (void)key, (void)v, (void)pressed; }
int app_key_led_ok(uint32_t key) { (void)key; return 1; }

void app_field_sample(uint32_t v, uint32_t col, int tx)
{
    static uint32_t sum, n;
    static int32_t dif;
    if (col == 0u)
        sum = 0, dif = 0, n = 0;
    sum += v;
    dif += tx ? (int32_t)v : -(int32_t)v;
    n++;
    if (col == 10u && n == 11u) {                    /* (a round with a reading missing is dropped) */
        uint32_t w = f_w;
        f_v[w % RN].sum = (uint16_t)sum;
        f_v[w % RN].dif = (int16_t)dif;
        f_w = w + 1u;
    }
}
void app_ble_signal(uint32_t w2, uint32_t w1, uint32_t ch)
{
    uint32_t w = b_w;
    volatile sig_t *s = &b_v[w % RN];
    s->t = plat_ms();
    s->w2 = (uint16_t)w2;
    s->w1 = (uint16_t)w1;
    s->ch = (uint8_t)ch;
    b_w = w + 1u;
}
#define NAP 8u
static struct { uint8_t bssid[6]; uint32_t n; int16_t ema; } ap[NAP];   /* the beacons' senders, in the order heard */
static uint32_t nap;
static uint8_t listen_ch;
void app_wifi_beacon(const uint8_t *bssid, int rssi, uint32_t ms)
{
    uint32_t i, k;
    for (i = 0; i < nap; i++) {
        for (k = 0; k < 6u && ap[i].bssid[k] == bssid[k]; k++)
            ;
        if (k == 6u)
            break;
    }
    if (i == nap) {
        if (nap == NAP)
            return;
        for (k = 0; k < 6u; k++)
            ap[i].bssid[k] = bssid[k];
        ap[i].n = 0;
        ap[i].ema = (int16_t)(rssi * 16);
        nap++;
    }
    ap[i].n++;
    ap[i].ema = (int16_t)(ap[i].ema + (rssi * 16 - ap[i].ema) / 4);
    w_v[w_w % RN].t = ms;
    w_v[w_w % RN].i = (uint8_t)i;
    w_v[w_w % RN].rssi = (int8_t)rssi;
    w_w++;
}

/* the wand's messages (web/wand.html): pitch bends, 14 bits each. The sequence number comes last and closes a pose; it goes
 * straight back, so the page can time the round trip */
static void wand_msg(uint32_t pkt)
{
    uint32_t s = pkt >> 8 & 0xFFu, d1 = pkt >> 16 & 0x7Fu, d2 = pkt >> 24 & 0x7Fu, v = d1 | d2 << 7;
    switch (s) {
    case 0xE0: p_now.tilt = (uint16_t)v; break;
    case 0xE1: p_now.roll = (uint16_t)v; break;
    case 0xE2: p_now.acc = (uint16_t)v; break;
    case 0xE4: p_now.rtt = (uint16_t)v; break;
    case 0xE5: thumb_x = (uint16_t)v; break;
    case 0xE6: thumb_y = (uint16_t)v; break;
    case 0xB0:
        if (d1 == 64u)
            face_down = d2 >= 64u;
        break;
    case 0x90: thumb_on = d2 != 0u; break;
    case 0x80: thumb_on = 0; break;
    case 0xE3: {
        uint32_t w = p_w;
        volatile pose_t *p = &p_v[w % RN];
        p_now.seq = (uint16_t)v;
        p_now.t = plat_ms();
        p->t = p_now.t, p->tilt = p_now.tilt, p->roll = p_now.roll, p->acc = p_now.acc, p->seq = p_now.seq, p->rtt = p_now.rtt;
        p_w = w + 1u;
        plat_midi_send(0x0Eu | 0xEFu << 8 | d1 << 16 | d2 << 24, TO_BLE_HOST);
        break;
    }
    default: break;
    }
}

/* ------------------------------------------------------------------- what the chosen source reads now --- */
static struct {
    float level, hum, sent;                          /* the antenna: its mean, what swings at 60 Hz (or 50), what the sending adds */
    float ble;                                       /* strength units, about a dB each, more is nearer */
    float raw, pos;                                  /* the source's reading, and 0 far .. 1 near */
    float far_, near_;
    uint8_t live, set;                               /* fresh; far (1) and near (2) set by the player */
    uint32_t t_ble;
} rd;
#define FN 60u                                       /* samples: 0.2 s, 12 periods of 60 Hz */
static float fw[FN], fd[FN];
static uint32_t fwi;

static float tone_amp(float per_sample)              /* the swing of that frequency in fw */
{
    float re = 0.0f, im = 0.0f, m = rd.level;
    uint32_t i;
    for (i = 0; i < FN; i++) {
        float a = per_sample * (float)i, x = fw[(fwi + i) % FN] - m;
        a -= (float)(int32_t)a;
        re += x * fm_sinf(a * 6.2831853f);
        a += 0.25f;
        a -= (float)(int32_t)a;
        im += x * fm_sinf(a * 6.2831853f);
    }
    return 2.0f / (float)FN * fm_sqrtf(re * re + im * im);
}

static void readings(void)
{
    uint32_t now = plat_ms(), i, w;
    float r = rd.raw, lo, hi;
    static uint32_t b_seen;
    int got = 0;
    w = f_w;
    if (w - f_r2 > RN)
        f_r2 = w - RN;
    if (w != f_r2) {
        float s = 0.0f, h50, h60;
        for (; f_r2 != w; f_r2++, fwi = (fwi + 1u) % FN) {
            fw[fwi] = (float)f_v[f_r2 % RN].sum / 11.0f;
            fd[fwi] = (float)f_v[f_r2 % RN].dif / 5.5f;
        }
        for (i = 0; i < FN; i++)
            s += fw[i];
        rd.level = s / (float)FN;
        for (s = 0.0f, i = 0; i < FN; i++)           /* (an even number of rounds: the slots' own offsets cancel) */
            s += fd[i];
        rd.sent = s / (float)FN;
        h60 = tone_amp(60.0f * 33.0f / 10000.0f);
        h50 = tone_amp(50.0f * 33.0f / 10000.0f);
        rd.hum = h60 > h50 ? h60 : h50;
        got |= 1;
    }
    w = b_w;
    if (w - b_seen > RN)
        b_seen = w - RN;
    for (; b_seen != w; b_seen++) {                  /* strength: docs/bt/BLE-HW-FACTS.md 0x138, its gain table unknown */
        uint32_t v = b_v[b_seen % RN].w2;
        rd.ble += (127.0f - (float)((v & 63u) + (v >> 8 & 63u)) - rd.ble) * 0.08f;
        rd.t_ble = now;
        got |= 2;
    }
    switch (st.src) {
    case S_SEND:
    case S_HUM:
        r = st.src == S_HUM ? rd.hum : rd.sent;
        rd.live = (uint8_t)((got & 1) != 0);
        break;
    case S_PHONE:
    case S_DIST:
        r = rd.ble;
        rd.live = b_w && (int32_t)(now - rd.t_ble) < 500;
        break;
    case S_ROOM: {
        uint32_t best = 0;
        for (i = 1; i < nap; i++)
            if (ap[i].n > 20u && ap[i].ema > ap[best].ema)
                best = i;
        rd.live = nap && w_w && (int32_t)(now - w_v[(w_w - 1u) % RN].t) < 1000;
        r = nap ? (float)ap[best].ema / 16.0f : 0.0f;
        break;
    }
    default:
        r = (float)p_now.tilt * (180.0f / 16383.0f) - 90.0f;
        rd.live = p_w && (int32_t)(now - p_now.t) < 500;
        break;
    }
    rd.raw = r;
    if (st.src == S_TILT && !rd.set)
        rd.far_ = -45.0f, rd.near_ = 60.0f;
    lo = rd.far_, hi = rd.near_;
    if (rd.set || st.src == S_TILT) {
        float d = hi - lo;
        rd.pos = fm_fabsf(d) < 0.01f ? 0.0f : fm_clampf((r - lo) / d, 0.0f, 1.0f);
    } else {
        rd.pos = 0.0f;
    }
}

/* ------------------------------------------------------------------------------------------ the sound --- */
static volatile float v_hz = 220.0f, v_amp;          /* the tone: two octaves up from A2 */
static float v_ph, v_inc, v_now, v_gain;
static volatile uint32_t beep_n;                     /* samples of a beep left, and its pitch */
static volatile float beep_inc;
static float beep_ph, beep_env;

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, pkt;
    int port;
    float gain = (float)master_q12 / 4096.0f * 6000000.0f, inc = v_hz / 44117.6f, amp = v_amp;
    while (plat_midi_in(&pkt, &port))
        if (port == PORT_BLE)
            wand_msg(pkt);
    for (i = 0; i < n; i++) {
        float s;
        v_inc += (inc - v_inc) * 0.002f;             /* ~11 ms: no steps between frames */
        v_now += (amp - v_now) * 0.001f;
        v_gain += (gain - v_gain) * 0.004f;
        v_ph += v_inc;
        if (v_ph >= 1.0f)
            v_ph -= 1.0f;
        beep_env += ((beep_n ? 0.35f : 0.0f) - beep_env) * 0.01f;
        if (beep_n)
            beep_n--;
        beep_ph += beep_inc;
        if (beep_ph >= 1.0f)
            beep_ph -= 1.0f;
        s = (fm_sinf(v_ph * 6.2831853f) * v_now * 0.5f + fm_sinf(beep_ph * 6.2831853f) * beep_env) * v_gain;
        lr[2 * i] = lr[2 * i + 1] = (int32_t)s;
    }
}
static void beep(float hz, uint32_t ms)
{
    beep_inc = hz / 44117.6f;
    beep_n = ms * 44u;
}
void app_panic(void) { v_amp = 0.0f; v_now = 0.0f; beep_n = 0; beep_env = 0.0f; }
void app_init(void)
{
    st.mode = M_HAND;
    st.last[M_WAND] = S_TILT;
    st.secs = 5;
}

/* -------------------------------------------------------------------------------------- words and screen --- */
static struct { char msg[2][24]; uint32_t until; uint32_t btn; float graph[120]; uint32_t gi, gn; } ui;   /* gn: points since the source changed */
static void cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}
static void num(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}
static void num2(float v, char *b)                   /* two decimals */
{
    char d[4];
    int32_t t = (int32_t)(v * 100.0f + (v < 0.0f ? -0.5f : 0.5f)), a = t < 0 ? -t : t;
    b[0] = 0;
    if (t < 0)
        cat(b, "-");
    num(a / 100, b + (t < 0));
    cat(b, a % 100 < 10 ? ".0" : ".");
    num(a % 100, d);
    cat(b, d);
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
    ui.until = plat_ms() + 1500u;
    if (ann_on()) {
        cat(t, ui.msg[0]);
        cat(t, " ");
        cat(t, ui.msg[1]);
        ann_say(t, 0, ANN_NOW);
    }
}
static void dist_text(char *t)
{
    uint32_t d = DIST[st.dist];
    t[0] = 0;
    if (d == D_NONE)
        cat(t, "NOTHING NEAR");
    else if (d == D_MOVE)
        cat(t, "MOVE IN AND OUT");
    else {
        num((int32_t)d, t);
        cat(t, " CM");
    }
}

/* --------------------------------------------------------------------------------------------- choices --- */
static void capture(uint32_t secs)
{
    if (!secs) {
        st.phase = 0;
        app_say("STOPPED", "");
        return;
    }
    st.secs = (uint8_t)clamp((int32_t)secs, 1, 60);
    st.phase = 1;
    st.t_phase = plat_ms();
    beep(660.0f, 60);
}
static void source(uint32_t s)
{
    if (s >= S_N)
        return;
    if (st.phase)
        st.phase = 0;
    st.src = (uint8_t)s;
    st.mode = s >= S_TILT ? M_WAND : M_HAND;
    st.last[st.mode] = (uint8_t)s;
    rd.set = 0;
    st.dist = 0;
    plat_field(s == S_SEND ? 2 : s == S_HUM ? 1 : 0);
    plat_wifi_mode(s == S_ROOM ? WIFI_MODE_MAN : WIFI_MODE_OFF);
    if (s != S_ROOM) {
        plat_wifi_listen(0);
        listen_ch = 0;
    }
    nap = 0;
    ui.gn = 0;
    app_say(st.mode ? "WAND" : "HAND", S_NAME[s]);
}
static void room(void)                               /* ROOM: a scan, then the strongest network's channel, and stay there */
{
    static uint32_t scans, asked;
    struct plat_wifi_ap a;
    if (st.src != S_ROOM || listen_ch || plat_wifi_state() < WIFI_ON)
        return;
    if (plat_wifi_scans() != scans && asked) {
        scans = plat_wifi_scans();
        if (plat_wifi_found_ap(0, &a)) {
            listen_ch = a.ch;
            plat_wifi_listen(a.ch);
        }
        asked = 0;
    } else if (!asked && plat_wifi_scan() == 0) {
        asked = 1;
        scans = plat_wifi_scans();
    }
}
static void teach(int near)
{
    if (near)
        rd.near_ = rd.raw;
    else
        rd.far_ = rd.raw;
    if (!rd.set && st.src != S_TILT) {               /* the other end not taught yet: no jump */
        if (near)
            rd.far_ = rd.raw;
        else
            rd.near_ = rd.raw;
    }
    rd.set |= near ? 2u : 1u;
    app_say("THIS IS", near ? "NEAR" : "FAR");
}
static void tone(int on)
{
    st.tone = (uint8_t)on;
    app_say("TONE", on ? "ON" : "OFF");
}

static void input(void)
{
    uint32_t btn = plat_buttons(), hit = btn & ~ui.btn, k;
    int32_t e;
    ui.btn = btn;
    if (hit >> B_SEL & 1u)
        source(st.last[!st.mode]);
    if (hit >> B_HOME & 1u)
        tone(!st.tone);
    if (hit >> B_PLAY & 1u)
        capture(st.phase ? 0u : st.secs);
    if (hit >> B_OCTDN & 1u)
        teach(0);
    if (hit >> B_OCTUP & 1u)
        teach(1);
    for (k = 0; k < NE; k++) {
        char t[24];
        if ((e = plat_enc((int)k)) == 0)
            continue;
        if (k == EN_ALGO || k == EN_K1) {            /* the source, within HAND or WAND */
            int32_t lo = st.mode ? S_TILT : S_SEND, hi = st.mode ? S_DIST : S_ROOM;
            source((uint32_t)clamp((int32_t)st.src + (e > 0 ? 1 : -1), lo, hi));
        } else if (k == EN_K2) {
            st.dist = (uint8_t)clamp((int32_t)st.dist + e, 0, (int32_t)ND - 1);
            dist_text(t);
            app_say(t, "");
        } else if (k == EN_K3) {
            st.secs = (uint8_t)clamp((int32_t)st.secs + e, 1, 60);
            num(st.secs, t);
            app_say(t, "SECONDS");
        }
    }
    plat_glow(1);
    plat_leds(btn | (st.phase ? 1u << B_PLAY : 0u) | (st.tone ? 1u << B_HOME : 0u) | (st.mode ? 1u << B_SEL : 0u), plat_keys());
}
void app_input_only(void) { input(); }

/* the sums of the captures made with no computer listening (on battery): kept in RAM until it asks, lost at power-off */
#define NK 48u
typedef struct { uint8_t src, dist, usb, n; uint16_t mark, mv; float m[3], v[3]; } kept_t;   /* hum, sent, level: mean, sum of squares */
static kept_t kept[NK];
static uint32_t nkept;
static kept_t kn;
static int host_on(void) { return st.t_host && (int32_t)(plat_ms() - st.t_host) < 5000; }
static void keep_begin(void)
{
    uint32_t i;
    kn.src = st.src, kn.dist = DIST[st.dist], kn.usb = plat_battery() == 4, kn.n = 0, kn.mark = st.mark, kn.mv = (uint16_t)plat_battery_mv();
    for (i = 0; i < 3u; i++)
        kn.m[i] = kn.v[i] = 0.0f;
}
static void keep_add(void)                           /* one 0.2 s reading */
{
    const float x[3] = {rd.hum, rd.sent, rd.level};
    uint32_t i;
    kn.n++;
    for (i = 0; i < 3u; i++) {
        float d = x[i] - kn.m[i];
        kn.m[i] += d / (float)kn.n;
        kn.v[i] += d * (x[i] - kn.m[i]);
    }
}
static void keep_end(void)
{
    if (!host_on() && (st.src == S_SEND || st.src == S_HUM) && nkept < NK && kn.n > 1u)
        kept[nkept++] = kn;
}

static void phases(void)
{
    uint32_t now = plat_ms(), el = now - st.t_phase;
    static uint32_t ticked, t_keep;
    if (st.phase == 2u && (int32_t)(now - t_keep) >= 0 && kn.n < 250u) {
        t_keep += 200u;
        keep_add();
    }
    if (st.phase == 1u) {
        uint32_t s = el / 1000u;
        if (s != ticked && s < 3u && s)
            beep(660.0f, 60);
        ticked = s;
        if ((int32_t)el >= (int32_t)COUNT_MS) {
            st.phase = 2;
            st.t_phase = now;
            st.mark++;
            keep_begin();
            t_keep = now + 500u;                     /* (the hand settles, and the window fills) */
            beep(990.0f, 120);
        }
    } else if (st.phase == 2u && (int32_t)el >= (int32_t)st.secs * 1000) {
        st.phase = 0;
        keep_end();
        beep(1320.0f, 200);
        if (st.src != S_TILT && st.dist + 1u < ND)   /* on to the next distance */
            st.dist++;
        app_say("DONE", host_on() ? "" : "KEPT");
    }
}

/* ---------------------------------------------------------------------------- the computer (docs/PROTOCOL.md) --- */
#define PV 2u
static uint8_t tx[340];                              /* (the ring to the computer holds 384 bytes: a frame must fit whole) */
static uint32_t tn;
static void p1(uint32_t v) { if (tn < sizeof tx - 1u) tx[tn++] = (uint8_t)(v & 0x7Fu); }
static void p2(uint32_t v) { p1(v); p1(v >> 7); }
static void p3(uint32_t v) { p2(v); p1(v >> 14); }
static void begin(uint32_t cmd) { tn = 0; tx[tn++] = 0xF0; p1(0x7D); p1(0x54); p1(0x57); p1(cmd); }
static int end(void) { tx[tn++] = 0xF7; return plat_sysex_room() >= tn ? plat_sysex_send(tx, tn) : -1; }
static uint32_t ago(uint32_t now, uint32_t t) { int32_t d = (int32_t)(now - t); return d < 0 ? 0u : d > 127 ? 127u : (uint32_t)d; }

static void late(uint32_t w, uint32_t *r)            /* a ring that ran over: its oldest are gone */
{
    if (w - *r > RN - 4u) {
        lost = (uint8_t)(lost + (w - *r - (RN - 4u)));
        *r = w - (RN - 4u);
    }
}
static void stream(void)                             /* one frame of everything read since the last, 25 a second */
{
    static uint32_t t_last;
    static uint8_t seq;
    uint32_t now = plat_ms(), i, n, fw_ = f_w, bw = b_w, pw = p_w, pos;
    if (!st.t_host || (int32_t)(now - st.t_host) >= 5000 || (int32_t)(now - t_last) < 40) {
        if (!st.t_host)
            f_r = fw_, b_r = bw, w_r = w_w, p_r = pw;
        return;
    }
    if (plat_sysex_room() < sizeof tx)
        return;                                      /* the computer is behind: the rings hold about 0.2 s */
    t_last = now;
    late(fw_, &f_r), late(bw, &b_r), late(w_w, &w_r), late(pw, &p_r);
    begin(0x40);
    p1(seq++);
    p3(now), p2(now >> 21);
    p1((uint32_t)st.mode | (uint32_t)(st.phase == 2u) << 1 | (uint32_t)(st.phase == 1u) << 2 | (uint32_t)(plat_battery() == 4) << 3 |
       (uint32_t)plat_ble_linked() << 4 | (uint32_t)plat_ble_connected() << 5 | (uint32_t)st.tone << 6);
    p1(st.src), p1(DIST[st.dist]), p2(st.mark), p2((uint32_t)plat_battery_mv() / 4u);
    pos = (uint32_t)(rd.pos * 16383.0f);
    p2(pos);
    p1(lost);
    n = fw_ - f_r > 30u ? 30u : fw_ - f_r;
    for (p1(n), i = 0; i < n; i++, f_r++)
        p2(f_v[f_r % RN].sum), p2((uint32_t)clamp((int32_t)f_v[f_r % RN].dif + 8192, 0, 16383));
    n = bw - b_r > 12u ? 12u : bw - b_r;
    for (p1(n), i = 0; i < n; i++, b_r++) {
        volatile sig_t *s = &b_v[b_r % RN];
        p1(ago(now, s->t)), p3(s->w2), p3(s->w1), p1(s->ch);
    }
    n = w_w - w_r > 12u ? 12u : w_w - w_r;
    for (p1(n), i = 0; i < n; i++, w_r++)
        p1(ago(now, w_v[w_r % RN].t)), p1(w_v[w_r % RN].i), p1((uint32_t)-w_v[w_r % RN].rssi);
    n = pw - p_r > 4u ? 4u : pw - p_r;
    for (p1(n), i = 0; i < n; i++, p_r++) {
        volatile pose_t *p = &p_v[p_r % RN];
        p1(ago(now, p->t)), p2(p->tilt), p2(p->roll), p2(p->acc), p2(p->seq), p2(p->rtt);
    }
    p1((uint32_t)thumb_on | (uint32_t)face_down << 1), p2(thumb_x), p2(thumb_y);
    if (end() != 0)
        lost++;
}
static void tell_who(void)
{
    const char *v = APP_VERSION;
    begin(0x41);
    p1(PV);
    while (*v)
        p1((uint32_t)*v++);
    (void)end();
}
static void tell_rooms(void)                         /* the networks a beacon index means */
{
    uint32_t i, k;
    int j;
    struct plat_wifi_ap a;
    for (i = 0; i < nap; i++) {
        begin(0x43);
        p1(i), p1(listen_ch), p1((uint32_t)(-ap[i].ema / 16)), p2(ap[i].n);
        for (j = 0; plat_wifi_found_ap(j, &a); j++) {
            for (k = 0; k < 6u && a.bssid[k] == ap[i].bssid[k]; k++)
                ;
            if (k == 6u) {
                for (k = 0; k < a.ssid_len && k < 32u; k++)
                    p1(a.ssid[k] >= 32u && a.ssid[k] < 127u ? a.ssid[k] : '?');
                break;
            }
        }
        (void)end();
    }
    begin(0x44);
    p1(nap), p1(listen_ch);
    (void)end();
}
static void p_f(float x) { p3((uint32_t)clamp((int32_t)(x * 500.0f + (x < 0.0f ? -0.5f : 0.5f)) + 1048576, 0, 2097151)); }
static void tell_kept(uint32_t i)                    /* one at a time: the ring holds one */
{
    uint32_t k;
    begin(0x45);
    p1(i), p1(nkept);
    if (i < nkept) {
        const kept_t *q = &kept[i];
        p1(q->src), p1(q->dist), p1(q->usb), p2(q->n), p2(q->mark), p2(q->mv / 4u);
        for (k = 0; k < 3u; k++)
            p_f(q->m[k]), p_f(fm_sqrtf(q->v[k] / (float)(q->n - 1u)) * 10.0f);
    }
    (void)end();
}
#ifdef PLAT_HOST
static void sim_set(uint32_t what, uint32_t v);
#endif
int app_sysex(const uint8_t *p, uint32_t n)
{
    uint32_t v;
    if (n < 4u || p[0] != 0x7Du || p[1] != 0x54u || p[2] != 0x57u)
        return 0;
    st.t_host = plat_ms() | 1u;                      /* (compared signed: the stamp may be 1 ms ahead) */
    if (p[3] == 0x01u)
        tell_who();
    else if (p[3] == 0x03u)
        tell_rooms();
    else if (p[3] == 0x04u && n >= 5u)
        tell_kept(p[4]);
    else if (p[3] == 0x05u)
        nkept = 0;
    else if (p[3] == 0x02u && n >= 7u) {
        v = p[5] | (uint32_t)p[6] << 7;
        switch (p[4]) {
        case 0: source(v); break;
        case 1:
            for (uint32_t i = 0; i < ND; i++)
                if (DIST[i] == v)
                    st.dist = (uint8_t)i;
            break;
        case 2: capture(v); break;
        case 3: tone(v != 0u); break;
        case 4: teach(v != 0u); break;
        default: break;
        }
    }
#ifdef PLAT_HOST
    else if (p[3] == 0x7Eu && n >= 7u)
        sim_set(p[4], p[5] | (uint32_t)p[6] << 7);
#endif
    return 1;
}

/* ------------------------------------------------------------------------------------------- the screen --- */
static void mid(int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { cv_text((240 - text_w(f, s)) / 2, y, f, s, c); }
static void draw(uint32_t part)                      /* one strip a frame: the whole screen takes 80 ms on a newer FM-1 */
{
    char t[40], u[16];
    uint32_t i, now = plat_ms();
    float lo = 1e9f, hi = -1e9f;
    int say = ui.until && (int32_t)(ui.until - now) > 0;
    /* HAND | WAND, the one in use lit; the message for a moment */
    if (part == 0u) {
    cv_begin(240, 36, C_BLACK);
    for (i = 0; i < 2u; i++) {
        int on = st.mode == i;
        cv_rect(6 + (int32_t)i * 116, 4, 112, 28, on ? C_HI : C_LINE);
        cv_text(6 + (int32_t)i * 116 + (112 - text_w(&FONT_B, i ? "WAND" : "HAND")) / 2, 8, &FONT_B, i ? "WAND" : "HAND", on ? C_BLACK : C_GRAY);
    }
    cv_blit(0, 0);
    } else if (part == 1u) {
    /* the source and its reading */
    cv_begin(240, 48, C_BLACK);
    if (say) {
        t[0] = 0;
        cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            cat(t, " ");
            cat(t, ui.msg[1]);
        }
        mid(14, &FONT_B, t, C_WHITE);
    } else {
        cv_text(8, 2, &FONT_B, S_NAME[st.src], C_HI);
        if (rd.live) {
            num2(rd.raw, u);
            cv_text(232 - text_w(&FONT_B, u), 2, &FONT_B, u, C_WHITE);
        } else {
            cv_text(232 - text_w(&FONT_B, "WAITING"), 2, &FONT_B, "WAITING", C_GRAY);
        }
        t[0] = 0;
        if (st.src == S_SEND || st.src == S_HUM) {
            cat(t, "HUM ");
            num2(rd.hum, u);
            cat(t, u);
            cat(t, "  LEVEL ");
            num2(rd.level, u);
            cat(t, u);
            if (nkept) {
                cat(t, "  KEPT ");
                num((int32_t)nkept, u);
                cat(t, u);
            }
        } else if (st.src == S_ROOM) {
            cat(t, listen_ch ? "NETWORKS HEARD " : "LOOKING FOR NETWORKS");
            if (listen_ch) {
                num((int32_t)nap, u);
                cat(t, u);
            }
        } else {
            cat(t, plat_ble_connected() ? "PHONE LINKED" : plat_ble_linked() ? "PHONE LINKING" : "OPEN THE WAND PAGE");
        }
        cv_text(8, 28, &FONT_XS, t, C_GRAY);
    }
    cv_blit(0, 38);
    } else if (part == 2u) {
    /* the last few seconds, scaled to itself */
    cv_begin(240, 70, C_BLACK);
    for (i = 120u - ui.gn; i < 120u; i++) {
        float g = ui.graph[(ui.gi + i) % 120u];
        lo = g < lo ? g : lo;
        hi = g > hi ? g : hi;
    }
    if (hi - lo < (st.src == S_SEND || st.src == S_HUM ? 0.3f : 2.0f))
        hi = lo + (st.src == S_SEND || st.src == S_HUM ? 0.3f : 2.0f);
    for (i = 121u - ui.gn; i < 120u; i++) {
        float a = ui.graph[(ui.gi + i - 1u) % 120u], b = ui.graph[(ui.gi + i) % 120u];
        cv_line((int32_t)i * 2 - 2, 66 - (int32_t)((a - lo) / (hi - lo) * 62.0f), (int32_t)i * 2, 66 - (int32_t)((b - lo) / (hi - lo) * 62.0f), C_HI);
    }
    cv_blit(0, 88);
    } else if (part == 3u) {
    /* what to do now */
    cv_begin(240, 60, C_BLACK);
    if (st.phase) {
        uint32_t el = now - st.t_phase, left = (st.phase == 1u ? COUNT_MS : st.secs * 1000u);
        left = el >= left ? 0u : (left - el + 999u) / 1000u;
        t[0] = 0;
        cat(t, st.phase == 1u ? "GET READY " : DIST[st.dist] == D_MOVE ? "KEEP MOVING " : "HOLD STILL ");
        num((int32_t)left, u);
        cat(t, u);
        mid(2, &FONT_M, t, st.phase == 2u ? C_WHITE : C_HI);
    } else {
        mid(2, &FONT_M, "PLAY TO RECORD", C_HI);
    }
    if (st.src == S_TILT)
        t[0] = 0, cat(t, S_DO[st.src]);
    else
        dist_text(t);
    mid(31, &FONT_M, t, C_WHITE);
    cv_blit(0, 160);
    } else {
    cv_begin(240, 20, C_BLACK);
    mid(3, &FONT_XS, st.src == S_TILT ? "SEL SWITCHES  K1 SOURCE  K3 SECONDS" : DIST[st.dist] == D_NONE ? "HANDS AWAY  K1 SOURCE  K2 DISTANCE" : S_DO[st.src], C_GRAY);
    cv_blit(0, 220);
    }
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    plat_sense(1);
    source(S_SEND);
}
static void speak(void)
{
    char t[96] = "", d[24];
    if (ann_on() && ann_where()) {
        cat(t, st.mode ? "WAND. " : "HAND. ");
        cat(t, S_NAME[st.src]);
        cat(t, rd.live ? ". READING. " : ". WAITING. ");
        dist_text(d);
        cat(t, d);
        cat(t, ". PLAY RECORDS.");
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}
void app_frame(void)
{
    static uint32_t t_draw, t_graph, part;
    uint32_t now = plat_ms();
    input();
    room();
    readings();
    phases();
    stream();
    speak();
    v_hz = 110.0f * fm_exp2f(rd.pos * 2.0f);
    v_amp = st.tone && rd.live && (rd.set || st.src == S_TILT) && !(st.mode && face_down) ? 0.6f : 0.0f;
    if ((int32_t)(now - t_graph) >= 60) {
        t_graph = now;
        if (rd.live) {
            ui.graph[ui.gi] = rd.raw;
            ui.gi = (ui.gi + 1u) % 120u;
            ui.gn += ui.gn < 120u;
        }
    }
    if ((int32_t)(now - t_draw) >= 16) {
        t_draw = now;
        draw(part);
        part = (part + 1u) % 5u;
    }
}

static uint32_t wifi_rec[(PLAT_WIFI_STORE_SIZE + 3u) / 4u];
uint8_t *app_wifi_store(void) { return (uint8_t *)wifi_rec; }
void app_wifi_store_dirty(void) {}

/* ------------------------------------------------------------------------------------ in the simulator --- */
#ifdef PLAT_HOST
/* A made-up hand and phone, for testing the recorder and its sums. NOT a model of an FM-1: the sizes are invented */
static struct { uint32_t cm10, noise, link, rnd; int field; } sim = {1270, 10, 0, 1, 0};
void plat_field(int mode) { sim.field = mode; }
void app_host_key(uint32_t k, uint32_t vel, uint32_t press) { (void)k, (void)vel, (void)press; }
void app_host_tick(void) {}
static float sim_noise(void)                         /* about -1 .. 1, bell-shaped */
{
    float s = 0.0f;
    for (int i = 0; i < 4; i++) {
        sim.rnd = sim.rnd * 1664525u + 1013904223u;
        s += (float)(sim.rnd >> 16) / 65536.0f - 0.5f;
    }
    return s;
}
static void sim_set(uint32_t what, uint32_t v)
{
    if (what == 0u) sim.cm10 = v;                    /* the hand's or the phone's distance, mm */
    if (what == 1u) sim.noise = v;                   /* tenths */
    if (what == 2u) sim.link = v;
}
void app_host_ms(void)
{
    uint32_t ms = plat_ms();
    float cm = (float)sim.cm10 / 10.0f, nz = (float)sim.noise / 10.0f;
    static uint32_t acc, seq;
    acc += 303u;
    if (acc >= 1000u) {
        static uint32_t cyc;
        acc -= 1000u;
        cyc ^= 1u;
        if (sim.field) {
            float a = 4.0f / (1.0f + cm / 2.0f), w = (float)(ms % 50u) * 0.06f, h = a * fm_sinf((w - (float)(int32_t)w) * 6.2831853f);
            uint32_t n;
            for (n = 0; n < 11u; n++) {
                int tx = sim.field == 2 && ((n ^ cyc) & 1u);
                app_field_sample((uint32_t)fm_clampf(431.5f + (float)(n % 3u) + h + (tx ? -120.0f + 6.0f / (1.0f + cm / 5.0f) : 0.0f) + nz * sim_noise(), 0.0f, 1023.0f), n, tx);
            }
        }
    }
    if (sim.link && ms % 10u == 0u) {
        float s = 14.0f + 6.6f * fm_log2f((cm < 5.0f ? 5.0f : cm) / 5.0f) + nz * 4.0f * sim_noise() + (float)(ms / 10u * 7u % 37u % 5u);
        uint32_t u = (uint32_t)fm_clampf(s, 0.0f, 100.0f), g = u > 40u ? u - 40u : 0u;
        app_ble_signal(g << 8 | (u - g), 900u, ms / 10u * 7u % 37u);
    }
    if (sim.link && ms % 20u == 5u) {
        uint32_t v[4], k;
        v[0] = 8192u + (uint32_t)(int32_t)(20.0f * sim_noise()), v[1] = 8192u, v[2] = 100u, v[3] = ++seq & 16383u;
        wand_msg(0x0Eu | 0xE4u << 8 | 24u << 16);
        for (k = 0; k < 4u; k++)
            wand_msg(0x0Eu | (0xE0u + k) << 8 | (v[k] & 127u) << 16 | (v[k] >> 7) << 24);
    }
}
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "mode")) *got = st.mode;
    else if (!strcmp(what, "source")) *got = st.src;
    else if (!strcmp(what, "phase")) *got = st.phase;
    else if (!strcmp(what, "mark")) *got = st.mark;
    else if (!strcmp(what, "dist")) *got = DIST[st.dist];
    else if (!strcmp(what, "tone")) *got = st.tone;
    else if (!strcmp(what, "kept")) *got = (int)nkept;
    else if (!strcmp(what, "listen")) *got = listen_ch;
    else if (!strcmp(what, "beacons")) *got = (int)w_w;
    else return 0;
    return 1;
}
#endif
