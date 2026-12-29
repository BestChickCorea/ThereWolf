/* SPDX-License-Identifier: MPL-2.0 */
/* GENRES: twelve more of TRACK's numbers. Each is a way of writing rather than a piece: every throw of SHAKE (1..99) chooses the tempo, the mode, the grooves,
 * a bass line, chords, the layers' voices and the song's shape anew, and the same number is always the same song. What it chooses it puts into the controls
 * themselves, so that every page shows what plays and every knob still turns it. What was yours there comes back when you leave it */
enum { oooo, Xooo, oXoo, XXoo, ooXo, XoXo, oXXo, XXXo, oooX, XooX, oXoX, XXoX, ooXX, XoXX, oXXX, XXXX };     /* a beat, in sixteenths */
#define R(a, b, c, d) (uint16_t)((a) | (b) << 4 | (c) << 8 | (d) << 12)
#define ALL 0xFFFFu
#define V1(v) (V_##v + 1)
#define M K_MAJOR
#define m K_MINOR
#define M7 K_MAJ7
#define m7 K_MIN7
#define D7 K_7
#define M9 K_MAJ9
#define m9 K_MIN9
#define A9 K_ADD9
#define S2 K_SUS2
#define S4 K_SUS4
#define P5 K_FIFTH
typedef struct {
    uint8_t lo, hi, swing, kit, lev, duck, room, echo, space, wild, tune_in;     /* tune_in: which of CELL its tune chooses from, eight on */
    uint8_t arc[2], per[2], mix[4], from[L_N];
    uint8_t pad[3], bass[2], arp[2], tune[3];
    struct { uint8_t pat, speed, rhythm, octs, len, ring; } run[2];      /* the arpeggio. ring: in 20 ms */
    uint16_t drum[3][4];                 /* kick and snare come from one of the three, the hat from one, the tuned one from one */
    struct { uint16_t on, up, fifth; } riff[3];
    uint16_t chop[2];                    /* the pad's rhythm; ALL: it holds */
    struct { uint8_t scale, c[3][4][2]; } way[2];
} genre_t;
static const genre_t GENRE[TRACK_N - GEN_1] = {
    {60, 80, 0, 0, 60, 0, 40, 40, 85, 0, 0, {0, 2}, {4, 5}, {46, 34, 60, 150}, {0, 34, 46, 200, 200, 200, 52},            /* AMBIENT */
        {V1(STRINGS), V1(GLASS), V1(WIND)}, {V1(SINE), V1(SINE)}, {V1(BELLS), V1(GLASS)}, {V1(BELLS), V1(GLASS), V1(SINE)}, {{ARP_TURING, 1, 5, 2, 60, 90}, {ARP_UPDOWN, 1, 4, 2, 60, 90}},
        {{0}}, {{ALL, 0, 0}, {ALL, 0, 0}, {ALL, 0, 0}}, {ALL, ALL},
        {{2, {{{0, M9}, {5, M9}, {9, m7}, {5, A9}}, {{5, M7}, {0, M9}, {2, m9}, {7, S4}}, {{9, m9}, {5, M7}, {0, A9}, {7, S2}}}},
         {3, {{{0, m9}, {8, M7}, {3, M7}, {10, S2}}, {{8, M7}, {3, M9}, {5, m7}, {10, A9}}, {{5, m9}, {0, m7}, {8, M9}, {7, m7}}}}}},
    {118, 126, 15, 1, 78, 45, 12, 18, 35, 0, 8, {3, 3}, {3, 4}, {85, 125, 75, 205}, {30, 24, 60, 0, 38, 46, 78},          /* HOUSE */
        {V1(ORGAN), V1(WAVES), V1(ANALOG)}, {V1(ANALOG), V1(SINE)}, {V1(PLUCK), V1(BELLS)}, {V1(SINGER), V1(ORGAN), V1(BELLS)}, {{ARP_PICK, 3, 8, 2, 40, 10}, {ARP_UP, 3, 7, 2, 40, 10}},
        {{R(Xooo, Xooo, Xooo, Xooo), R(oooo, Xooo, oooo, Xooo), R(ooXo, ooXo, ooXo, ooXo), R(oooX, oooo, ooXo, oXoo)},
         {R(Xooo, Xooo, Xooo, XooX), R(oooo, Xooo, oooo, Xooo), R(ooXo, ooXX, ooXo, ooXX), R(oooX, ooXo, oooo, oXoo)},
         {R(Xooo, Xooo, Xooo, Xooo), R(oooo, Xooo, oooX, Xooo), R(XoXX, XoXX, XoXX, XoXX), R(XooX, ooXo, ooXo, Xooo)}},
        {{R(ooXo, ooXo, ooXo, ooXX), R(oooo, ooXo, oooo, ooXo), 0}, {R(ooXX, oooX, ooXo, oXXo), R(oooX, oooo, oooo, oXoo), 0}, {R(XooX, ooXo, oooX, ooXo), R(oooo, ooXo, oooo, oooo), R(oooo, oooo, oooo, ooXo)}},
        {R(XooX, ooXo, oXoo, ooXo), R(ooXo, ooXo, ooXo, ooXo)},
        {{6, {{{0, m7}, {5, D7}, {0, m7}, {5, D7}}, {{0, m9}, {10, M}, {5, D7}, {10, M}}, {{0, m7}, {3, M7}, {5, D7}, {5, D7}}}},
         {3, {{{0, m7}, {8, M7}, {3, M7}, {10, M}}, {{5, m7}, {0, m7}, {8, M7}, {7, m7}}, {{8, M7}, {10, M}, {0, m7}, {0, m7}}}}}},
    {128, 138, 0, 1, 85, 60, 18, 28, 40, 0, 0, {3, 3}, {4, 5}, {80, 115, 95, 190}, {48, 20, 40, 0, 32, 58, 86},           /* TECHNO */
        {V1(WAVES), V1(SWARM), V1(STRINGS)}, {V1(ANALOG), V1(FM)}, {V1(FM), V1(ANALOG)}, {V1(FM), V1(GLASS), V1(WAVES)}, {{ARP_TURING, 3, 9, 2, 30, 7}, {ARP_TURING, 3, 0, 1, 30, 6}},
        {{R(Xooo, Xooo, Xooo, Xooo), R(oooo, Xooo, oooo, Xooo), R(ooXo, ooXo, ooXo, ooXo), R(oooX, oooo, oooX, oooo)},
         {R(Xooo, Xooo, Xooo, Xooo), R(oooo, oooo, oooo, Xooo), R(XXXX, XXXX, XXXX, XXXX), R(oooo, oXoo, ooXo, oooX)},
         {R(Xooo, Xooo, Xooo, XoXo), R(oooo, oooX, oooo, Xooo), R(ooXo, ooXX, ooXo, XoXo), R(XooX, ooXo, oXoo, XooX)}},
        {{R(ooXo, ooXo, ooXo, ooXo), 0, 0}, {R(oXXX, oXXX, oXXX, oXXX), 0, 0}, {R(ooXo, oXoo, XooX, ooXo), R(oooo, oooo, XooX, oooo), 0}},
        {R(ooXo, oooo, oooX, oooo), ALL},
        {{3, {{{0, m}, {0, m}, {0, m}, {0, m}}, {{0, m}, {0, m}, {8, M}, {8, M}}, {{0, m7}, {0, m7}, {3, M}, {10, M}}}},
         {6, {{{0, m7}, {0, m7}, {0, m7}, {0, m7}}, {{0, m}, {0, m}, {5, M}, {5, M}}, {{0, m}, {10, M}, {0, m}, {5, M}}}}}},
    {134, 142, 0, 1, 80, 60, 15, 32, 60, 0, 8, {3, 3}, {3, 4}, {58, 120, 82, 180}, {0, 30, 38, 24, 40, 58, 74},           /* TRANCE */
        {V1(STRINGS), V1(ANALOG), V1(SWARM)}, {V1(ANALOG), V1(ANALOG)}, {V1(ANALOG), V1(PLUCK)}, {V1(ANALOG), V1(BELLS), V1(SINGER)}, {{ARP_UP, 3, 0, 3, 45, 14}, {ARP_UPDOWN, 3, 0, 2, 45, 14}},
        {{R(Xooo, Xooo, Xooo, Xooo), R(oooo, Xooo, oooo, Xooo), R(ooXo, ooXo, ooXo, ooXo), 0},
         {R(Xooo, Xooo, Xooo, Xooo), R(oooo, Xooo, oooo, Xooo), R(XoXX, XoXX, XoXX, XoXX), R(oooo, oooo, oooX, ooXo)},
         {R(Xooo, Xooo, Xooo, Xooo), R(oooo, Xooo, oooo, XooX), R(ooXX, ooXX, ooXX, ooXX), R(ooXo, oooo, ooXo, oooo)}},
        {{R(ooXo, ooXo, ooXo, ooXo), 0, 0}, {R(oXXX, oXXX, oXXX, oXXX), R(oooX, oooX, oooX, oooX), 0}, {R(ooXX, ooXX, ooXX, ooXX), 0, 0}},
        {ALL, R(XoXX, oXXo, XoXX, oXXo)},
        {{3, {{{0, m}, {8, M}, {3, M}, {10, M}}, {{8, M}, {10, M}, {0, m}, {0, m}}, {{5, m}, {8, M}, {10, M}, {0, m}}}},
         {2, {{{9, m}, {5, M}, {0, M}, {7, M}}, {{0, M}, {7, M}, {9, m}, {5, M}}, {{5, M}, {7, M}, {9, m}, {0, M}}}}}},
    {168, 176, 0, 1, 82, 35, 14, 22, 50, 0, 0, {3, 5}, {4, 5}, {52, 108, 90, 180}, {0, 40, 48, 26, 26, 26, 68},          /* DRUM + BASS */
        {V1(STRINGS), V1(WAVES), V1(SINGER)}, {V1(ANALOG), V1(SINE)}, {V1(BELLS), V1(PLUCK)}, {V1(SINGER), V1(GLASS), V1(FM)}, {{ARP_PICK, 1, 7, 2, 50, 20}, {ARP_TURING, 3, 7, 2, 35, 12}},
        {{R(Xooo, oooo, ooXo, oooo), R(oooo, Xooo, oooo, Xooo), R(XoXo, XoXo, XoXo, XoXo), R(oooo, oooX, oXoo, oooo)},
         {R(XoXo, oooo, ooXo, oooo), R(oooo, XooX, oXoo, Xooo), R(XoXo, XoXX, XoXo, XoXX), R(oooo, oooo, oooX, oooo)},
         {R(Xooo, oooo, oXXo, oooo), R(oooo, Xooo, oooo, XooX), R(XXXX, XXXX, XXXX, XXXX), R(ooXo, oooX, oooo, ooXo)}},
        {{R(XXXX, XXoo, ooXX, XXoo), 0, 0}, {R(XXXo, ooXX, oXXX, oooo), 0, R(oooo, ooXX, oooo, oooo)}, {R(XXXX, XXXX, ooXX, oXXo), R(oooo, oooo, oooo, oXXo), 0}},
        {ALL, ALL},
        {{3, {{{0, m9}, {8, M7}, {0, m9}, {10, A9}}, {{8, M7}, {7, m7}, {5, m7}, {0, m7}}, {{5, m9}, {0, m7}, {8, M7}, {10, M}}}},
         {6, {{{0, m9}, {5, D7}, {0, m9}, {5, D7}}, {{0, m7}, {3, M7}, {10, M}, {5, M}}, {{10, M7}, {5, M}, {0, m7}, {0, m7}}}}}},
    {68, 76, 0, 0, 86, 30, 14, 22, 40, 30, 0, {5, 4}, {3, 4}, {46, 104, 65, 158}, {0, 30, 52, 28, 34, 34, 56},           /* TRAP: counted slowly, its hats run in 32nds' place */
        {V1(STRINGS), V1(WAVES), V1(SINGER)}, {V1(SINE), V1(ANALOG)}, {V1(BELLS), V1(PLUCK)}, {V1(BELLS), V1(GLASS), V1(REED)}, {{ARP_PICK, 3, 6, 2, 45, 25}, {ARP_DOWN, 1, 0, 2, 50, 25}},
        {{R(Xooo, ooXo, oooo, ooXo), R(oooo, Xooo, oooo, Xooo), R(XoXo, XXXX, XoXo, XoXX), 0},
         {R(XooX, oooo, ooXo, ooXo), R(oooo, Xooo, oooo, Xooo), R(XXXX, XoXo, XXXX, XXXX), R(oooo, oooo, oooX, oooo)},
         {R(Xooo, oooX, oXoo, oooo), R(oooo, Xooo, oooo, XooX), R(XoXX, XoXX, XXXX, XoXX), R(ooXo, oooo, oooo, oXoo)}},
        {{R(XXXX, ooXX, oooo, ooXX), 0, 0}, {R(XXoX, XXoo, ooXX, ooXX), R(oooo, oooo, oooo, ooXX), 0}, {R(XXXX, oooX, XXXo, oooo), 0, R(oooo, oooo, oXXo, oooo)}},
        {ALL, ALL},
        {{3, {{{0, m}, {8, M}, {0, m}, {7, m}}, {{0, m}, {5, m}, {8, M}, {7, m}}, {{8, M}, {8, M}, {0, m}, {10, M}}}},
         {4, {{{0, m}, {0, m}, {8, M}, {7, M}}, {{0, m}, {5, m}, {0, m}, {7, M}}, {{5, m}, {0, m}, {7, D7}, {0, m}}}}}},
    {72, 86, 45, 2, 78, 25, 14, 20, 38, 0, 8, {5, 4}, {3, 3}, {52, 88, 55, 165}, {0, 24, 74, 26, 34, 30, 52},            /* LO-FI */
        {V1(WAVES), V1(ORGAN), V1(FM)}, {V1(SINE), V1(ANALOG)}, {V1(PLUCK), V1(GLASS)}, {V1(BELLS), V1(FM), V1(REED)}, {{ARP_PICK, 1, 2, 2, 50, 25}, {ARP_RANDOM, 1, 1, 2, 50, 25}},
        {{R(Xooo, oooX, ooXo, oooo), R(oooo, Xooo, oooo, Xooo), R(XoXo, XoXo, XoXo, XoXo), 0},
         {R(XooX, oooo, oXXo, oooo), R(oooo, Xooo, oooo, Xooo), R(XoXo, XoXX, XoXo, XoXo), R(oooo, oooo, oooX, oooo)},
         {R(Xooo, ooXo, oXoo, oooo), R(oooo, Xooo, oooX, Xooo), R(ooXo, XoXo, ooXo, XoXX), R(oooo, ooXo, oooo, oooX)}},
        {{R(XXXo, ooXX, oXXo, oooo), 0, R(oooo, oooo, oXXo, oooo)}, {R(XXXX, oooX, ooXX, XXoo), R(oooo, oooX, oooo, oooo), 0}, {R(XXoo, oooo, ooXX, ooXX), 0, R(oooo, oooo, oooo, ooXX)}},
        {ALL, R(XXXX, XXoo, ooXX, XXXo)},
        {{2, {{{2, m9}, {7, D7}, {0, M9}, {9, m7}}, {{5, M7}, {4, m7}, {2, m7}, {0, M7}}, {{0, M9}, {9, m7}, {2, m9}, {7, D7}}}},
         {6, {{{0, m9}, {5, K_9}, {0, m9}, {5, K_9}}, {{3, M7}, {2, m7}, {0, m9}, {0, m7}}, {{5, m7}, {10, D7}, {3, M7}, {0, m7}}}}}},
    {84, 112, 0, 1, 80, 40, 30, 30, 58, 0, 8, {4, 3}, {3, 4}, {56, 88, 66, 145}, {0, 24, 48, 28, 40, 34, 62},            /* SYNTHWAVE */
        {V1(ANALOG), V1(STRINGS), V1(WAVES)}, {V1(ANALOG), V1(ANALOG)}, {V1(ANALOG), V1(WAVES)}, {V1(ANALOG), V1(REED), V1(FM)}, {{ARP_UPDOWN, 3, 0, 2, 45, 15}, {ARP_UP, 3, 0, 2, 45, 15}},
        {{R(Xooo, oooo, Xooo, oooo), R(oooo, Xooo, oooo, Xooo), R(XoXo, XoXo, XoXo, XoXo), 0},
         {R(Xooo, Xooo, Xooo, Xooo), R(oooo, Xooo, oooo, Xooo), R(ooXo, ooXo, ooXo, ooXo), R(oooo, oooo, oooo, oXXo)},
         {R(Xooo, ooXo, Xooo, oooo), R(oooo, Xooo, oooo, Xooo), R(XoXX, XoXX, XoXX, XoXX), R(oooo, oooX, oooo, oXoo)}},
        {{R(XoXo, XoXo, XoXo, XoXo), 0, 0}, {R(XoXo, XoXo, XoXo, XoXo), R(ooXo, ooXo, ooXo, ooXo), 0}, {R(XoXX, XoXX, XoXX, XoXX), R(oooo, oooo, oooo, ooXX), 0}},
        {ALL, ALL},
        {{3, {{{0, m}, {8, M}, {3, M}, {10, M}}, {{8, M}, {10, M}, {0, m}, {7, m}}, {{5, m}, {8, M}, {0, m}, {10, M}}}},
         {2, {{{0, M}, {9, m}, {5, M}, {7, M}}, {{5, M7}, {7, M}, {4, m7}, {9, m}}, {{9, m}, {7, M}, {5, M}, {7, S4}}}}}},
    {68, 78, 10, 0, 84, 20, 35, 60, 50, 0, 0, {5, 5}, {3, 4}, {95, 90, 60, 200}, {24, 0, 82, 30, 36, 30, 60},           /* DUB */
        {V1(ORGAN), V1(ANALOG), V1(ORGAN)}, {V1(SINE), V1(ANALOG)}, {V1(PLUCK), V1(GLASS)}, {V1(REED), V1(VALVE), V1(ORGAN)}, {{ARP_RANDOM, 1, 1, 2, 30, 10}, {ARP_PICK, 3, 6, 1, 30, 8}},
        {{R(oooo, oooo, Xooo, oooo), R(oooo, oooo, Xooo, oooo), R(XoXo, XoXo, XoXo, XoXo), R(oooo, ooXo, oooX, oooo)},
         {R(Xooo, Xooo, Xooo, Xooo), R(oooo, oooo, Xooo, oooo), R(ooXo, ooXo, ooXo, ooXo), R(oooX, oooo, oooo, oXoo)},
         {R(Xooo, oooo, Xooo, oooo), R(oooo, oooo, Xooo, ooXo), R(XoXX, XoXo, XoXX, XoXo), R(oooo, oooX, oooo, oooX)}},
        {{R(XXoo, ooXo, XXoX, XoXX), 0, R(oooo, oooo, oooX, Xooo)}, {R(ooXX, oXXo, ooXX, XXoo), 0, R(oooo, oXXo, oooo, oooo)}, {R(XXXo, oooo, XoXo, XXXo), R(oooo, oooo, ooXo, oooo), 0}},
        {R(oooo, Xooo, oooo, Xooo), R(oooo, XoXo, oooo, XoXo)},
        {{3, {{{0, m}, {0, m}, {5, m}, {5, m}}, {{0, m}, {10, M}, {0, m}, {10, M}}, {{5, m}, {5, m}, {0, m}, {7, m}}}},
         {6, {{{0, m7}, {5, M}, {0, m7}, {5, M}}, {{0, m}, {3, M}, {5, M}, {0, m}}, {{10, M}, {5, M}, {0, m}, {0, m}}}}}},
    {88, 98, 0, 1, 86, 35, 12, 18, 32, 0, 8, {4, 5}, {3, 3}, {58, 105, 65, 180}, {0, 28, 56, 24, 40, 32, 54},            /* REGGAETON */
        {V1(ORGAN), V1(STRINGS), V1(ANALOG)}, {V1(SINE), V1(ANALOG)}, {V1(PLUCK), V1(BELLS)}, {V1(BELLS), V1(REED), V1(SINGER)}, {{ARP_PICK, 3, 8, 2, 40, 14}, {ARP_UP, 1, 0, 2, 45, 14}},
        {{R(Xooo, Xooo, Xooo, Xooo), R(oooX, ooXo, oooX, ooXo), R(XoXo, XoXo, XoXo, XoXo), 0},
         {R(Xooo, Xooo, Xooo, Xooo), R(oooX, ooXo, oooX, ooXo), R(ooXo, ooXo, ooXo, ooXo), R(oooo, oooX, oooo, XoXo)},
         {R(Xooo, oooo, Xooo, oooo), R(oooX, ooXo, oooX, ooXo), R(XoXX, XoXo, XoXX, XoXo), R(oXoo, oooo, oXoo, ooXo)}},
        {{R(XXoX, ooXo, XXoX, ooXo), 0, 0}, {R(XXXo, ooXX, XXXo, ooXX), 0, R(oooo, ooXX, oooo, ooXX)}, {R(XXXX, oooX, XXoX, ooXo), R(oooo, oooo, oooX, ooXo), 0}},
        {R(XooX, ooXo, XooX, ooXo), ALL},
        {{3, {{{0, m}, {8, M}, {3, M}, {10, M}}, {{8, M}, {10, M}, {0, m}, {0, m}}, {{0, m}, {5, m}, {8, M}, {10, M}}}},
         {4, {{{0, m}, {5, m}, {7, M}, {0, m}}, {{0, m}, {10, M}, {8, M}, {7, M}}, {{5, m}, {0, m}, {7, D7}, {0, m}}}}}},
    {64, 74, 0, 2, 62, 0, 14, 12, 42, 0, 8, {4, 5}, {3, 3}, {56, 84, 50, 145}, {0, 16, 86, 26, 30, 200, 46},             /* BOSSA NOVA: two bars of eighths in one of sixteenths */
        {V1(PLUCK), V1(ORGAN), V1(WAVES)}, {V1(SINE), V1(PLUCK)}, {V1(GLASS), V1(PLUCK)}, {V1(VALVE), V1(REED), V1(BELLS)}, {{ARP_PICK, 1, 1, 2, 50, 20}, {ARP_RANDOM, 1, 2, 2, 50, 20}},
        {{R(XooX, XooX, XooX, XooX), 0, R(XXXX, XXXX, XXXX, XXXX), R(XooX, ooXo, ooXo, oXoo)},
         {R(XooX, Xooo, XooX, Xooo), 0, R(XoXo, XoXo, XoXo, XoXo), R(ooXo, Xooo, XooX, ooXo)},
         {R(Xooo, XooX, Xooo, XooX), 0, R(XoXX, XoXX, XoXX, XoXX), R(XooX, ooXo, oooX, oXoo)}},
        {{R(XXoX, XXXo, XXoX, XXXo), 0, R(oooX, XXXo, oooX, XXXo)}, {R(XXXo, XXXo, XXXo, XXXo), 0, R(oooo, XXXo, oooo, XXXo)}, {R(XXoX, XXXo, XXoX, XXoX), R(oooo, oooo, oooo, oooX), R(oooX, XXXo, oooX, XXoo)}},
        {R(XooX, ooXo, oXoo, XoXo), R(XoXo, oXoX, oooX, ooXo)},
        {{2, {{{0, M9}, {2, m9}, {7, D7}, {0, M7}}, {{5, M7}, {4, m7}, {2, m7}, {7, D7}}, {{0, M7}, {9, m7}, {2, m7}, {7, D7}}}},
         {3, {{{0, m9}, {5, m7}, {10, D7}, {3, M7}}, {{8, M7}, {7, m7}, {5, m7}, {0, m7}}, {{5, m9}, {0, m7}, {8, M7}, {7, D7}}}}}},
    {96, 114, 12, 1, 82, 20, 10, 12, 22, 0, 8, {4, 5}, {3, 4}, {90, 115, 85, 190}, {38, 20, 70, 0, 26, 16, 62},          /* FUNK */
        {V1(ORGAN), V1(PLUCK), V1(ORGAN)}, {V1(ANALOG), V1(PLUCK)}, {V1(PLUCK), V1(ANALOG)}, {V1(REED), V1(ORGAN), V1(ANALOG)}, {{ARP_PICK, 3, 7, 1, 25, 5}, {ARP_RANDOM, 3, 8, 1, 25, 5}},
        {{R(Xooo, oooo, ooXo, oooo), R(oooo, Xooo, oooo, Xooo), R(XoXo, XoXo, XoXo, XoXo), 0},
         {R(XooX, oooo, ooXo, oooo), R(oooo, XooX, oooo, Xooo), R(XXXX, XXXX, XXXX, XXXX), R(oooo, ooXo, oooX, oooo)},
         {R(XoXo, ooXo, ooXo, oXoo), R(oooo, Xooo, oXoo, Xooo), R(XoXX, XoXX, XoXX, XoXX), R(oooX, oooo, oXoo, ooXo)}},
        {{R(XooX, ooXo, oXoo, XoXX), R(oooX, oooo, oXoo, oooo), R(oooo, oooo, oooo, XoXo)}, {R(XoXo, oooX, ooXX, oXoo), R(ooXo, oooo, oooX, oooo), 0}, {R(Xooo, ooXX, oXoX, oXXo), R(oooo, oooX, oooo, ooXo), R(oooo, oooo, oXoo, oooo)}},
        {R(ooXo, oooo, oXoo, ooXo), R(oXoo, ooXo, oXoo, ooXo)},
        {{6, {{{0, K_9}, {0, K_9}, {5, K_9}, {5, K_9}}, {{0, m7}, {5, D7}, {0, m7}, {5, D7}}, {{5, K_9}, {5, K_9}, {0, m7}, {0, m7}}}},
         {7, {{{0, D7}, {0, D7}, {0, D7}, {5, D7}}, {{0, K_9}, {10, M}, {5, D7}, {0, D7}}, {{5, D7}, {5, D7}, {10, M}, {0, D7}}}}}},
};
#undef M
#undef m
#undef M7
#undef m7
#undef D7
#undef M9
#undef m9
#undef A9
#undef S2
#undef S4
#undef P5
#undef V1
#undef R
/* how each is played, from the start: the hand's voice and how it moves, and a job for the thumb (across, up) and for the opening hand. Roll is ENERGY in all */
static const struct { uint8_t voice, bright, vowel, pull, glide, rise, fall, job[3], much[3]; } LEAD[TRACK_N - GEN_1] = {     /* glide, rise, fall: in 10 ms */
    {V_SINGER, 50, 30, 65, 20, 40, 220, {D_SHIM, D_SPACE, D_VOWEL}, {60, 40, 60}}, {V_ORGAN, 50, 40, 90, 3, 1, 30, {D_BRIGHT, D_ECHO, D_BRIGHT}, {60, 50, 40}},
    {V_ANALOG, 45, 20, 85, 6, 1, 35, {D_BRIGHT, D_ECHO, D_BRIGHT}, {80, 50, 60}}, {V_ANALOG, 55, 10, 85, 8, 3, 70, {D_BRIGHT, D_SPACE, D_BRIGHT}, {60, 40, 50}},
    {V_SINGER, 50, 40, 75, 12, 6, 90, {D_VOWEL, D_ECHO, D_VOWEL}, {100, 50, 80}}, {V_REED, 40, 30, 80, 14, 4, 60, {D_VIB, D_ECHO, D_VIB}, {60, 50, 50}},
    {V_VALVE, 40, 30, 80, 9, 5, 60, {D_VIB, D_BRIGHT, D_BRIGHT}, {60, 50, 40}}, {V_ANALOG, 60, 10, 85, 9, 2, 70, {D_BRIGHT, D_SPACE, D_VIB}, {60, 40, 50}},
    {V_REED, 45, 30, 80, 6, 2, 40, {D_ECHO, D_SPACE, D_ECHO}, {80, 50, 50}}, {V_WAVES, 50, 40, 85, 7, 1, 45, {D_BRIGHT, D_ECHO, D_BRIGHT}, {60, 50, 50}},
    {V_VALVE, 45, 30, 75, 9, 6, 70, {D_VIB, D_SPACE, D_VIB}, {60, 40, 50}}, {V_ANALOG, 40, 30, 90, 4, 1, 20, {D_BRIGHT, D_BUSY, D_BRIGHT}, {100, 60, 80}}};
static const uint8_t LEAD_SRC[3] = {SRC_TX, SRC_TY, SRC_OPEN};
static const uint8_t CELL[16] = {0x01, 0x11, 0x09, 0x41, 0x05, 0x91, 0x21, 0x49, 0x55, 0x2D, 0x5B, 0x69, 0xB5, 0x6D, 0xDB, 0x95};     /* a bar of the tune, in eighths: calm ones, then lively ones */
static const uint8_t GEN_P[] = {P_ATMP, P_ASWG, P_DRON, P_BUSY, P_DLEV, P_DUCK, P_KIT, P_DSEND, P_D0, P_D0 + 1, P_D0 + 2, P_D0 + 3, P_D0 + 4, P_D0 + 5, P_D0 + 6, P_D0 + 7, P_D0 + 8, P_D0 + 9, P_D0 + 10,
    P_D0 + 11, P_WILD, P_APAT, P_ASPD, P_ACHD, P_AOCT, P_ARHY, P_ALEN, P_ARING, P_AACC, P_ALEV, P_ALEAD, P_AAIR, P_TCHG, P_TLOOP, P_SNXT, P_SORD, P_SCALE, P_ECHO, P_ETIME, P_SPACE, P_KEYS, P_FING, P_PINCH,
    P_M0 + 2 * SRC_ROLL, P_M0 + 2 * SRC_ROLL + 1, P_M0 + 2 * SRC_TX, P_M0 + 2 * SRC_TX + 1, P_M0 + 2 * SRC_TY, P_M0 + 2 * SRC_TY + 1, P_M0 + 2 * SRC_OPEN, P_M0 + 2 * SRC_OPEN + 1,
    P_VOICE, P_BRIGHT, P_VOWEL, P_PULL, P_GLUP, P_GLDN, P_RISE, P_FALL, P_VMODE, P_VDEPTH};       /* what a genre writes: yours is kept meanwhile */
static struct { track_t t; uint16_t drum[4], up, fifth, chop; uint8_t way, g, made; } gn;    /* the song it wrote; made: from which throw */
static int is_genre(void) { return P(P_TRACK) >= GEN_1; }
static const track_t *track_of(uint32_t t) { return t >= GEN_1 ? &gn.t : &TRACK[t ? t - 1u : 0u]; }
static uint32_t gen_dice(uint32_t a, uint32_t n)
{
    uint32_t h = (uint32_t)gn.made * 7919u + (uint32_t)gn.g * 1299709u + (a + 1u) * 15485863u;
    h ^= h >> 15, h *= 0x2C1B3C6Du, h ^= h >> 12, h *= 0x297A2D39u, h ^= h >> 15;
    return (h >> 5) % n;
}
static const genre_t *gen_make(void)     /* the song of this number: always the same */
{
    const genre_t *g = &GENRE[P(P_TRACK) - GEN_1];
    uint32_t i, k;
    gn.g = (uint8_t)P(P_TRACK), gn.made = (uint8_t)P(P_THROW);
    gn.t.mood = 0, gn.t.arc = g->arc[gen_dice(0, 2)], gn.way = (uint8_t)gen_dice(1, 2);
    gn.t.pad = g->pad[gen_dice(2, 3)], gn.t.bass = g->bass[gen_dice(3, 2)], gn.t.arp = g->arp[gen_dice(4, 2)], gn.t.tune = g->tune[gen_dice(5, 3)];
    for (i = 0; i < 4u; i++)
        gn.t.mix[i] = g->mix[i];
    k = gen_dice(6, 3), gn.t.riff = g->riff[k].on, gn.up = g->riff[k].up, gn.fifth = g->riff[k].fifth;
    k = gen_dice(7, 3), gn.drum[0] = g->drum[k][0], gn.drum[1] = g->drum[k][1], gn.drum[2] = g->drum[gen_dice(8, 3)][2], gn.drum[3] = g->drum[gen_dice(9, 3)][3];
    gn.chop = g->chop[gen_dice(10, 2)];
    for (i = 0; i < L_N; i++)            /* (each comes in a little sooner or later) */
        gn.t.from[i] = (uint8_t)(g->from[i] && g->from[i] < 100u ? g->from[i] - 5u + gen_dice(20u + i, 11) : g->from[i]);
    return g;
}
static uint32_t bits(uint32_t v) { uint32_t n = 0; for (; v; v &= v - 1u) n++; return n; }
static void gen_put(void)                /* and into the controls */
{
    const genre_t *g = gen_make();
    const uint32_t r = gen_dice(11, 2), bpm = g->lo + gen_dice(12, g->hi - g->lo + 1u);
    uint32_t i;
    set.p[P_ATMP] = (int16_t)bpm, set.p[P_ASWG] = g->swing, set.p[P_SCALE] = g->way[gn.way].scale, set.p[P_SNXT] = g->per[gen_dice(13, 2)], set.p[P_SORD] = 0;
    set.p[P_DRON] = gn.drum[0] || gn.drum[1] || gn.drum[2], set.p[P_KIT] = g->kit, set.p[P_DLEV] = g->lev, set.p[P_BUSY] = 50, set.p[P_DUCK] = g->duck, set.p[P_DSEND] = g->room, set.p[P_WILD] = g->wild;
    for (i = 0; i < DR_N; i++)
        set.p[P_D0 + 3u * i] = (int16_t)bits(gn.drum[i]), set.p[P_D0 + 3u * i + 1u] = 16, set.p[P_D0 + 3u * i + 2u] = 0;
    set.p[P_APAT] = g->run[r].pat, set.p[P_ASPD] = g->run[r].speed, set.p[P_ARHY] = g->run[r].rhythm, set.p[P_AOCT] = g->run[r].octs, set.p[P_ALEN] = g->run[r].len, set.p[P_ARING] = (int16_t)(20 * g->run[r].ring);
    set.p[P_ACHD] = 0, set.p[P_AACC] = 40, set.p[P_ALEV] = 70, set.p[P_ALEAD] = 100, set.p[P_AAIR] = 0, set.p[P_TCHG] = 8, set.p[P_TLOOP] = 8;
    set.p[P_ECHO] = g->echo, set.p[P_SPACE] = g->space, set.p[P_ETIME] = (int16_t)(bpm < 65u ? 30000u / bpm : 45000u / bpm);       /* (a dotted eighth) */
    song_show(), set_dirty = 1;
}
static int16_t gen_was[sizeof GEN_P];
static uint8_t gen_had;
/* the hand's part. all: the genre was chosen, and it is ready to play. Else a sound was, over the genre: it keeps its voice and its movements, and only those
 * left free, and roll, are given a job. (A throw changes none of this: what you set up stays from song to song) */
static void gen_job(uint32_t s, uint32_t d, uint32_t a, int all)
{
    const uint32_t p = P_M0 + 2u * s;
    if (all || !P(p) || !P(p + 1u) || (P(p) == par_def(p) && P(p + 1u) == par_def(p + 1u)))
        set.p[P_M0 + 2u * s] = (int16_t)d, set.p[P_M0 + 2u * s + 1u] = (int16_t)a;
}
static void gen_lead(int all)
{
    const uint32_t g = (uint32_t)P(P_TRACK) - GEN_1;
    uint32_t i;
    gen_job(SRC_ROLL, D_ENERGY, 60, 1);
    for (i = 0; i < 3u; i++)
        gen_job(LEAD_SRC[i], LEAD[g].job[i], LEAD[g].much[i], all);
    if (all) {
        set.p[P_VOICE] = LEAD[g].voice, set.p[P_BRIGHT] = LEAD[g].bright, set.p[P_VOWEL] = LEAD[g].vowel, set.p[P_PULL] = LEAD[g].pull, set.p[P_VMODE] = 2, set.p[P_VDEPTH] = 25;
        set.p[P_GLUP] = set.p[P_GLDN] = (int16_t)(10 * LEAD[g].glide), set.p[P_RISE] = (int16_t)(10 * LEAD[g].rise), set.p[P_FALL] = (int16_t)(10 * LEAD[g].fall);
    }
}
static void gen_enter(int all)
{
    uint32_t i;
    for (i = 0; i < sizeof GEN_P; i++)
        gen_was[i] = P(GEN_P[i]);
    gen_had = 1, set.own |= 16u;
    set.p[P_KEYS] = 60, set.p[P_FING] = 3, set.p[P_PINCH] = 2;
    gen_lead(all);
    gen_put();
}
static void gen_leave(void)
{
    uint32_t i;
    if (!(set.own & 16u))
        return;
    for (i = 0; i < sizeof GEN_P; i++)   /* (switched off meanwhile, only their starts are known) */
        set.p[GEN_P[i]] = gen_had ? gen_was[i] : par_def(GEN_P[i]);
    gen_had = 0, set.own &= (uint8_t)~16u, set_dirty = 1;
    song_show();
}
static void gen_watch(void)              /* whoever turned TRACK or SHAKE: a knob, a wave, USB. While it plays, a throw waits for the bar (track_run) */
{
    if (!is_genre())
        gen_leave();
    else if (!(set.own & 16u))
        gen_enter(1);
    else if (!gn.made)
        gen_make();                      /* (switched on again: as it was left) */
    else if (gn.g != P(P_TRACK))
        gen_lead(1), gen_put();
    else if ((gn.made != P(P_THROW) && !(tr.now && playing)))
        gen_put();
}
/* a drum's pattern: the groove, as long as you leave its HITS and OUT OF alone. BUSY thins it from the weakest step up, or fills it. 0: hits, spread evenly */
static uint32_t drum_pat(uint32_t d, float busy)
{
    static const uint8_t BY[16] = {0, 8, 4, 12, 2, 10, 6, 14, 3, 11, 7, 15, 1, 9, 5, 13};
    uint32_t v = gn.drum[d], n, i;
    int32_t want;
    if (!is_genre() || !v || P(P_D0 + 3u * d) != (int32_t)bits(v) || P(P_D0 + 3u * d + 1u) != 16)
        return 0;
    want = drum_hits(d, busy), n = bits(v);
    for (i = 16; i-- && (int32_t)n > want;)
        if (v >> BY[i] & 1u)
            v &= ~(1u << BY[i]), n--;
    for (i = 0; i < 16u && (int32_t)n < want; i++)
        if (!(v >> BY[i] & 1u))
            v |= 1u << BY[i], n++;
    return v;
}
static int drum_at(uint32_t d, uint32_t step_, float busy)      /* does it play there: for the pictures */
{
    const uint32_t st = (uint32_t)P(P_D0 + 3u * d + 1u), k = (step_ + st * 16u - (uint32_t)P(P_D0 + 3u * d + 2u)) % st, v = drum_pat(d, busy);
    return drum_hits(d, busy) > 0 && (v ? (int)(v >> k & 1u) : air_euclid(k, st, (uint32_t)drum_hits(d, busy)));
}
/* the tune: one bar's figure, with a leap of its own; asked, answered higher, asked again, and brought home. The chorus sings it higher */
static void gen_write(uint32_t f)
{
    const genre_t *g = &GENRE[gn.g - GEN_1];
    const uint32_t c = CELL[g->tune_in + dice_of(1u, 200u) % 8u], turn_ = dice_of(2u, 200u) % 4u, leap = 1u + dice_of(3u, 200u) % 3u, wide = 5u + 2u * (dice_of(4u, 200u) % 3u), at = (f + dice_of(5u, 200u)) % 3u;
    uint32_t b, i, n;
    for (i = 0; i < 4u; i++)
        tr.pl[i].root = g->way[gn.way].c[at][i][0], tr.pl[i].kind = g->way[gn.way].c[at][i][1], tr.pl[i].len = 1;
    tr.hits = 0;
    for (b = 0; b < 4u; b++) {
        uint32_t cell = b == 3u ? c & 0x1Fu : b == 1u ? c ^ (dice_of(6u, 200u) & 1u ? 0x40u : 0x20u) : c;
        for (i = 0, n = 0; i < 8u; i++) {
            static const int8_t WAY[4][8] = {{0, 2, 4, 5, 7, 5, 4, 2}, {7, 5, 4, 2, 0, 2, 4, 5}, {4, 5, 4, 2, 4, 7, 5, 4}, {0, 4, 2, 5, 4, 7, 5, 9}};
            if (!(cell >> i & 1u))
                continue;
            tr.hits |= 1u << (8u * b + i);
            tr.high[8u * b + i] = (uint8_t)clamp(WAY[turn_][n & 7u] + (n == leap ? (int32_t)wide : 0) + (b == 1u ? 4 : 0) - (b == 3u ? 2 : 0) + (f == 2u ? 4 : 0), 0, 19);
            n++;
        }
    }
}
static uint32_t gen_near(uint32_t note, uint32_t mask)       /* the note of these nearest to it */
{
    uint32_t i;
    for (i = 0; mask && i < 7u; i++) {
        if (mask >> ((note + i) % 12u) & 1u)
            return note + i;
        if (mask >> ((note - i) % 12u) & 1u)
            return note - i;
    }
    return note;
}
static uint32_t gen_tune(uint32_t at)    /* on the beat a note of the chord, between them one of the scale */
{
    const uint32_t sc = P(P_SCALE) < 2 || P(P_SCALE) == SCALE_N - 1 ? 0u : AIR_SCALE[P(P_SCALE)];
    return gen_near(67u + tr.high[at], !(at & 1u) || !sc ? sg.mask : turned(sc, (uint32_t)P(P_KEY) % 12u));
}
static uint32_t gen_step(float b)        /* the sixteenth it is, SWING and all */
{
    const uint32_t q = (uint32_t)(b * 4.0f);
    return (q & 1u && b * 4.0f - (float)q < PF(P_ASWG) * 0.34f ? q - 1u : q) & 15u;
}
static void cat(char *t, const char *s);
static const char *jname(uint32_t d);
static const char *genre_say(void)       /* what each movement does now, as it is set */
{
    static char t[120];
    const int hand = set.mode == M_HAND;
    uint32_t i, n = 0;
    t[0] = 0;
    if (hand)
        cat(t, P(P_FING) == 3 ? "FINGERS: LAYERS. " : "");
    else if (P(P_M0 + 2 * SRC_ROLL) && P(P_M0 + 2 * SRC_ROLL + 1))
        cat(t, "ROLL: "), cat(t, jname((uint32_t)P(P_M0 + 2 * SRC_ROLL))), cat(t, ". ");
    for (i = hand ? 2u : 0u; i < (hand ? 3u : 2u); i++) {
        const uint32_t p = P_M0 + 2u * LEAD_SRC[i];
        if (P(p) && P(p + 1u))
            cat(t, n++ ? " + " : hand ? "OPEN IT: " : "THUMB: "), cat(t, jname((uint32_t)P(p)));
    }
    cat(t, n ? ". " : ""), cat(t, P(P_SHWHAT) == 3 ? "SEQ + REC: NEW SONG." : hand ? "WAVE: NEW SONG." : "SHAKE: NEW SONG.");
    return t;
}
