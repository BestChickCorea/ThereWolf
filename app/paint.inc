/* SPDX-License-Identifier: MPL-2.0 */
/* PAINT: waves drawn on the phone, or in the air over it, a point at a time (docs/PROTOCOL.md). Four are the painted voice's tones, the fifth a slow
 * WOBBLE. Each place shows a ready-made shape, or what was drawn; drawing on a ready-made one begins from it */
static float shape_of(int32_t kind, float t)     /* t 0..1 */
{
    const float s = fm_sinf(6.2831853f * t), d = t - 0.5f;
    switch (kind) {
    case SH_RAMP: return 2.0f * t - 1.0f;
    case SH_SQUARE: return t < 0.5f ? 1.0f : -1.0f;
    case SH_TWO: return 0.5f * s + 0.5f * fm_sinf(12.5663706f * t);
    case SH_RIPPLE: return 0.62f * s + 0.38f * fm_sinf(6.2831853f * (t * 8.0f - (float)(int32_t)(t * 8.0f)));
    case SH_SPIKE: return 1.9f * fm_exp2f(-300.0f * d * d) - 0.9f;
    case SH_STEPS: return (float)(int32_t)(t * 5.99f) * 0.4f - 1.0f;
    default: return s;
    }
}
static int8_t shape_pt(uint32_t w, uint32_t i)
{
    const int32_t k = P(P_SH0 + w);
    return k == SH_YOURS ? set.draw[w][i] : (int8_t)(int32_t)(shape_of(k, (float)i * (1.0f / (float)AIR_PTS)) * 127.0f);
}
static float shape_at(uint32_t w, float t)       /* place w's shape at t 0..1, -1..1 */
{
    const float q = t * (float)AIR_PTS;
    const uint32_t i = (uint32_t)q;
    const float a = (float)shape_pt(w, i % AIR_PTS), b = (float)shape_pt(w, (i + 1u) % AIR_PTS);
    return (a + (b - a) * (q - (float)i)) * (1.0f / 127.0f);
}
static int paint_page(void);             /* which one the phone draws: 1..5; 0 none */
static int painting(void) { return sc.live || (pt.t && paint_page() && (pt.down || plat_ms() - pt.t < 1200u) && plat_ms() - pt.t < 20000u); }
static void paint_hear(uint32_t place)   /* MORPH to it: the one you draw is the one you hear */
{
    if (place < 4u)
        set.p[P_VOWEL] = (int16_t)((place * 100u + 1u) / 3u);
}
static void paint_put(uint32_t place, const uint32_t *got, const volatile uint8_t *v)     /* the points that came, into a place: from now on it is YOURS */
{
    uint32_t i;
    if (P(P_SH0 + place) != SH_YOURS) {
        for (i = 0; i < AIR_PTS; i++)
            set.draw[place][i] = shape_pt(place, i);
        set.p[P_SH0 + place] = SH_YOURS;
    }
    for (i = 0; i < AIR_PTS; i++)
        if (got[i >> 5] >> (i & 31u) & 1u)
            set.draw[place][i] = (int8_t)(((int32_t)v[i] - 64) * 2 < -127 ? -127 : ((int32_t)v[i] - 64) * 2);
    pt.again |= (uint8_t)(1u << place), set_dirty = 1;
    if (place < 4u && sc.live)
        return;                          /* (MORPH, and whose voice it is, stay the player's) */
    pt.t = plat_ms() | 1u;
    if (place < 4u && !hears(V_PAINTED))
        set.p[P_VOICE] = V_PAINTED, app_say("ALGORITHM", "PAINTED");
    paint_hear(place);
}
static void live_ask(uint32_t ask)       /* LIVE begins, or ends */
{
    uint32_t i, k;
    if (ask == 1u && !sc.live) {
        for (i = 0; i < 4u; i++)
            for (sc.sh[i] = set.p[P_SH0 + i], k = 0; k < AIR_PTS; k++)
                sc.keep[i][k] = set.draw[i][k];
        sc.voice = -1, sc.dirty = set_dirty, sc.live = 1;
        if (!hears(V_PAINTED))
            sc.voice = set.p[P_VOICE], set.p[P_VOICE] = V_PAINTED;
        app_say("SCAN", "LIVE");
    } else if (ask > 1u && sc.live) {
        sc.live = 0, pt.said = -1;       /* (the phone's pad gets what is there now) */
        if (ask == 3u) {
            for (i = 0; i < 4u; i++)
                for (set.p[P_SH0 + i] = sc.sh[i], k = 0; k < AIR_PTS; k++)
                    set.draw[i][k] = sc.keep[i][k];
            if (sc.voice >= 0 && P(P_VOICE) == V_PAINTED)
                set.p[P_VOICE] = sc.voice;
            pt.again |= 15u, set_dirty = sc.dirty;
        }
        app_say("SCAN", ask == 2u ? "KEPT" : "AS BEFORE");
    }
}
static void paint(float dt)
{
    const uint32_t now = plat_ms(), ask = sc.ask;       /* (read before the points: those sent ahead of it are all here) */
    const float beats = (float)(1u << P(P_WTIME)) * 0.25f, at = air_beat();
    uint32_t i, got[2], place = (uint32_t)paint_page();
    /* the wobble's place in its turn: on the drums' beat or a clock's, or by itself */
    if (at >= 0.0f)
        pt.ph = at / beats;
    else
        pt.ph += dt * (air_clock_bpm() > 0.0f ? air_clock_bpm() : (float)P(P_ATMP)) / (60.0f * beats);
    pt.ph -= (float)(int32_t)pt.ph;
    pt.now = shape_at(4u, pt.ph);
    got[0] = pt.w[0], got[1] = pt.w[1];
    if ((got[0] | got[1]) != 0u) {
        const uint32_t f = plat_lock();
        got[0] = pt.w[0], got[1] = pt.w[1], pt.w[0] = pt.w[1] = 0u;
        plat_unlock(f);
        if (place) {
            place--;
            paint_put(place, got, pt.v);
            if (place == 4u && !P(P_WTO))
                set.p[P_WTO] = D_BRIGHT, app_say("IT MOVES", jname(D_BRIGHT));
        }
    }
    if (ask == 1u)                       /* (the copy is made before the first of its points goes in) */
        sc.ask = 0, live_ask(1u);
    if (ask == 3u)                       /* (what came just before the end is not wanted) */
        for (i = 0; i < 4u; i++)
            sc.w[i][0] = sc.w[i][1] = 0u;
    for (i = 0; i < 4u; i++)             /* SCAN's tones, each as it comes: heard from the top of the face to the bottom */
        if ((sc.w[i][0] | sc.w[i][1]) != 0u) {
            const uint32_t f = plat_lock();
            got[0] = sc.w[i][0], got[1] = sc.w[i][1], sc.w[i][0] = sc.w[i][1] = 0u;
            plat_unlock(f);
            paint_put(i, got, sc.v[i]);
        }
    if (ask > 1u)
        sc.ask = 0, live_ask(ask);
    else if (sc.live && !testing(0) && !phone_on())
        live_ask(3u);                    /* the phone is gone */
    if (sc.end)
        sc.end = 0, pt.said = -1, set.p[P_VOWEL] = 0, app_say("SCAN", "KEPT");       /* (the phone's pad gets the new one; MORPH at the first, with room above it for a hand) */
    for (uint32_t j = 0; j < 4u; j++) {  /* a wave the engine hasn't got yet: made here, one at a time, in turn, and while drawing 12 a second at most, LIVE 40 */
        i = (sc.next + j) & 3u;
        if (pt.made[i] != P(P_SH0 + i) || (pt.again >> i & 1u && now - pt.t_made >= (sc.live ? 25u : 80u))) {
            int8_t w[AIR_PTS];
            uint32_t k;
            for (k = 0; k < AIR_PTS; k++)
                w[k] = shape_pt(i, k);
            if (air_wave(i, w))
                pt.made[i] = (int8_t)P(P_SH0 + i), pt.again &= (uint8_t)~(1u << i), pt.t_made = now, sc.next = (uint8_t)(i + 1u);
            break;
        }
    }
}
static void paint_tell(void)             /* to the phone, each frame: which one it draws, the wave as it is, and whether REC is held */
{
    const int p = paint_page(), k = p ? P(P_SH0 + p - 1) : 0;
    pt.pen = (uint8_t)(p && in_btn() >> B_REC & 1u);
    if (testing(0) || !phone_on()) {
        pt.told = -1, pt.told_pen = 0;
        return;
    }
    if (pt.told != p || (p && k != pt.said && !(k == SH_YOURS && pt.down))) {
        if (pt.told != p)
            to_phone(109u, (uint32_t)p);
        pt.told = (int8_t)p, pt.said = (int8_t)k, pt.sent = p ? 0u : AIR_PTS;
        return;
    }
    if (pt.pen != pt.told_pen)
        pt.told_pen = (int8_t)pt.pen, to_phone(110u, pt.pen);
    if (pt.down)
        pt.sent = AIR_PTS;               /* (it knows what it draws) */
    for (int n = 0; n < 2 && pt.sent < AIR_PTS; n++, pt.sent++)
        plat_midi_send(0x0Au | 0xAFu << 8 | (uint32_t)pt.sent << 16 | (uint32_t)(((int32_t)shape_pt((uint32_t)p - 1u, pt.sent) + 128) >> 1) << 24, TO_BLE_HOST);
}
