/* SPDX-License-Identifier: MPL-2.0 */
/* Every control, in one table: its name, its range, what it starts at. The pages, the screen reader and the saved settings share it.
 * Saved in this order: add new ones at the end, before P_N, and nothing else moves. */
enum { P_VOICE, P_BRIGHT, P_VOWEL, P_DRIVE, P_RANGE, P_KEY, P_OCT, P_SCALE, P_PULL, P_GLUP, P_GLDN, P_CURVE, P_DIR, P_BY, P_VMODE,
       P_VDEPTH, P_VRATE, P_VWAIT, P_VOLW, P_VOLH, P_RISE, P_FALL, P_ECHO, P_ETIME, P_SPACE, P_SHIM, P_KEYS,
       P_M0, P_RESP = P_M0 + 18, P_MRANGE, P_MLO, P_MHI,
       P_APAT, P_ASPD, P_ACHD, P_AOCT, P_ATMP, P_ALEN, P_ASWG, P_AAIR, P_ALEV, P_ALEAD, P_ARING, P_AACC, P_ARHY, P_PRINT, P_COLOR,
       P_PUNCH, P_CCHD, P_CSPR, P_CHOLD, P_SIZE, P_WHISP, P_BLEND, P_FING, P_PINCH,
       P_DRON, P_BUSY, P_DLEV, P_DUCK, P_KIT, P_DSEND, P_D0, P_TCHG = P_D0 + 12, P_TLOOP,
       P_WILD, P_THROW, P_SHWHAT, P_KEPT,
       P_MOUT, P_MCH, P_MOWN, P_MSOLO,
       P_PLACE, P_SH0, P_WTO = P_SH0 + 5, P_WDEP, P_WTIME,
       P_V2, P_V2TO, P_V2LV, P_V2BR,
       P_STEADY, P_MOTION, P_HOLD, P_SRANGE,
       P_STRUM, P_SONG, P_SNXT, P_SORD, P_CPL, P_CRT, P_CKD, P_CLN, P_TRACK, P_HAND, P_N };  /* P_CRT, KD, LN: the chord P_CPL is on, as set.song has it (song.inc) */
        /* P_SH0: the shape in each of the four places, and the wobble's */    /* from P_D0: each drum's hits, steps and turn */          /* from P_M0: each control's job and how much, SRC_N pairs. MRANGE, MLO, MHI: MINI's own range and ends (x 100) */
#define ISMOD(p) ((p) >= P_M0 && (p) < P_RESP)
enum { SRC_MAIN, SRC_ROLL, SRC_DIST, SRC_TX, SRC_TY, SRC_SHAKE, SRC_OPEN, SRC_SIDE, SRC_KEYS, SRC_N };
enum { D_NONE, D_VOL, D_BRIGHT, D_VOWEL, D_VIB, D_BEND, D_ECHO, D_SPACE, D_SHIM, D_ASPD, D_ALEN, D_SIZE, D_WHISP, D_BUSY, D_TCHG, D_WILD, D_ENERGY, D_N };
/* SONG's chords (song.inc). KIND_SHORT: after the note's name */
enum { K_NONE, K_SCALE, K_MAJOR, K_MINOR, K_7, K_MAJ7, K_MIN7, K_ADD9, K_MINADD9, K_9, K_MAJ9, K_MIN9, K_6, K_MIN6, K_SUS2, K_SUS4, K_7SUS, K_DIM, K_HALF, K_DIM7, K_AUG, K_FIFTH, K_PLAYED, K_N };
static const char *const KIND_NAME[K_N] = {"LEFT OUT", "FROM SCALE", "MAJOR", "MINOR", "SEVENTH", "MAJOR 7", "MINOR 7", "ADD 9", "MINOR ADD 9", "NINTH", "MAJOR 9", "MINOR 9", "SIXTH", "MINOR 6", "SUS 2", "SUS 4", "7 SUS 4", "DIMINISHED", "MINOR 7 B5", "DIM 7", "AUGMENTED", "ROOT + 5TH", "AS PLAYED"};
static const char *const KIND_SHORT[K_N] = {"", "", "", " MIN", " 7", " MAJ7", " MIN7", " ADD9", " MIN ADD9", " 9", " MAJ9", " MIN9", " 6", " MIN6", " SUS2", " SUS4", " 7SUS4", " DIM", " MIN7B5", " DIM7", " AUG", " 5", " *"};
enum { SONG_READY = 5, SONG_N = 22 };
static const char *const SONG_NAME[SONG_N] = {"OFF", "YOURS 1", "YOURS 2", "YOURS 3", "YOURS 4", "FOUR CHORDS", "HEARTBREAK", "FIFTIES", "MOONRISE", "FLAMENCO", "DORIAN", "JAZZ TURN", "MINOR JAZZ", "AUTUMN", "BLUES", "GOSPEL", "CANON", "ROYAL ROAD", "FLOATING", "OPEN SKY", "DEEP SPACE", "DARK WOODS"};
static const char *const STRUM_NAME[] = {"OFF", "5 STRINGS", "6 STRINGS", "8 STRINGS", "10 STRINGS", "12 STRINGS", "16 STRINGS"}, *const SNXT_NAME[] = {"YOU CHOOSE", "EACH STRUM", "HALF A BAR", "ONE BAR", "TWO BARS", "FOUR BARS", "A FIST"}, *const SORD_NAME[] = {"FORWARD", "BACKWARD", "THERE + BACK", "RANDOM", "WANDERING"};
static const char *const SHWHAT_NAME[] = {"BOTH", "ARPEGGIO", "DRUMS", "NOTHING"}, *const KEPT_NAME[] = {"PLAIN", "YOURS"};
static const char *const MOUT_NAME[] = {"OFF", "ONE CHANNEL", "MPE", "CLOCK ONLY", "1 CH + CLOCK", "MPE + CLOCK"}, *const MOWN_NAME[] = {"ON", "OFF"}, *const MSOLO_NAME[] = {"ALL", "NOTES", "BREATH", "BRIGHT", "VOWEL", "HEIGHT", "ROLL", "HAND OPEN", "HAND SLIDE"};
enum { DR_KICK, DR_SNARE, DR_HAT, DR_PERC, DR_N };
static const char *const DRUM_NAME[DR_N] = {"KICK", "SNARE", "HAT", "TUNED"}, *const KIT_NAME[] = {"DEEP", "TIGHT", "DUST"}, *const DRON_NAME[] = {"OFF", "ON"};
static const char *const SRC_NAME[SRC_N] = {"TILT/HEIGHT", "ROLL", "PHONE NEAR", "THUMB ACROSS", "THUMB UP", "SHAKE", "HAND OPEN", "HAND SLIDE", "KEYS HAND"};
static const char *const D_NAME[D_N] = {"NOTHING", "VOLUME", "BRIGHT", "VOWEL", "VIBRATO", "BEND", "ECHO", "SPACE", "SHIMMER", "ARP SPEED", "ARP LENGTH", "SIZE", "WHISPER", "BUSY", "CHANGE", "WILD", "ENERGY"};
enum { GEN_1 = 9, TRACK_N = GEN_1 + 12 };      /* eight tracks, then the genres (genre.inc) */
static const char *const TRACK_NAME[TRACK_N] = {"OFF", "MOONLIT LAKE", "PACK HUNT", "NIGHT TRAIN", "GLASS RAIN", "DEEP DEN", "FACE DANCE", "SNOWED IN", "HOWL AT DAWN",
    "AMBIENT", "HOUSE", "TECHNO", "TRANCE", "DRUM + BASS", "TRAP", "LO-FI", "SYNTHWAVE", "DUB", "REGGAETON", "BOSSA NOVA", "FUNK"};
static const char *const VOICE_NAME[V_N] = {"SINE", "VALVE", "STRINGS", "SINGER", "GLASS", "REED", "PAINTED", "BELLS", "PLUCK", "ANALOG", "WAVES", "FM", "ORGAN", "SCANNED", "SWARM", "WIND"};
/* two controls are each voice's own (air.h). What they are called for it; 0: it has no such thing */
static const char *const VA_NAME[V_N] = {0, 0, 0, "VOWEL", 0, 0, "MORPH", "MADE OF", "DAMPED", "SYNC", "WAVE", "RATIO", "DRAWBARS", "STIRRED", "SPREAD", "FOCUS"};
static const char *const VC_NAME[V_N] = {[V_SINGER] = "WHISPER", [V_PAINTED] = "TOGETHER"};
static const char *const VB_NAME[V_N] = {0, 0, 0, "SIZE", 0, 0, 0, 0, 0, "SUB", "TABLE", "FEEDBACK", "ROTOR", "TIGHTNESS", "LAYERS", "TONE"};
static const char *const TABLE_NAME[8] = {"HOLLOW", "VOCAL", "CHANT", "STRING", "REED", "PHASE", "FOLD", "CHIP"};
static const char *const V2_NAME[V_N + 1] = {"OFF", "SINE", "VALVE", "STRINGS", "SINGER", "GLASS", "REED", "PAINTED", "BELLS", "PLUCK", "ANALOG", "WAVES", "FM", "ORGAN", "SCANNED", "SWARM", "WIND"}, *const V2TO_NAME[] = {"YOUR HAND", "ARPEGGIO", "THE KEYS"};
static const char *const PLACE_NAME[] = {"TONE 1", "TONE 2", "TONE 3", "TONE 4", "WOBBLE"};
enum { SH_YOURS, SH_HILL, SH_RAMP, SH_SQUARE, SH_TWO, SH_RIPPLE, SH_SPIKE, SH_STEPS, SH_N };
static const char *const SHAPE_NAME[SH_N] = {"YOURS", "HILL", "RAMP", "SQUARE", "TWO HILLS", "RIPPLES", "SPIKE", "STEPS"};
static const char *const WTIME_NAME[] = {"1/4 BEAT", "1/2 BEAT", "1 BEAT", "2 BEATS", "4 BEATS", "8 BEATS", "16 BEATS"};
static const char *const RANGE_NAME[] = {"2 ST", "5 ST", "7 ST", "1 OCT", "2 OCT", "3 OCT", "4 OCT"};
static const uint8_t RANGE_ST[] = {2, 5, 7, 12, 24, 36, 48};
static const char *const NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const SCALE_NAME[SCALE_N] = {"FREE", "CHROMATIC", "MAJOR", "MINOR", "HARM MINOR", "MELO MINOR", "DORIAN", "MIXOLYDIAN", "LYDIAN",
    "BLUES", "MAJOR PENTA", "MINOR PENTA", "HIRAJOSHI", "IN-SEN", "RYUKYU", "WHOLE TONE", "ROOT + 5TH", "KEYS HELD"};
static const char *const CURVE_NAME[] = {"FINE LOW", "LEAN LOW", "EVEN", "LEAN HIGH", "FINE HIGH"};
static const char *const DIR_NAME[] = {"UP IS HIGH", "UP IS LOW"};
static const char *const BY_NAME[] = {"AIR", "THE KEYS", "CHOIR"};
static const char *const FING_NAME[] = {"OFF", "NOTES", "DRUMS", "LAYERS"}, *const PINCH_NAME[] = {"OFF", "HOLDS IT", "FREEZES IT"};
static const char *const CCHD_NAME[] = {"ITS NOTE", "TRIAD", "SEVENTH", "ADD NINE", "SUS 4", "FIFTHS"}, *const CSPR_NAME[] = {"CLOSE", "OPEN", "WIDE"}, *const CHOLD_NAME[] = {"WHILE HELD", "IT STAYS"};
static const char *const VMODE_NAME[] = {"MY OWN", "ALWAYS", "WHEN STILL"};
static const char *const VOLW_NAME[] = {"ALWAYS ON", "THUMB", "KEYS HAND"};
static const char *const VOLH_NAME[] = {"ALWAYS ON", "OPEN HAND", "KEYS HAND"};
enum { F_LIST, F_PCT, F_MS, F_INT, F_HZ, F_AMT, F_CENT, F_BPM };
typedef struct { const char *name, *const *list; int16_t lo, hi, def; uint8_t fmt, step; } par_t;
static const char *const RESP_NAME[] = {"SMOOTH", "QUICK", "FASTEST"};
static const char *const APAT_NAME[ARP_N] = {"OFF", "UP", "DOWN", "UP + DOWN", "PICKED", "RANDOM", "ALL AT ONCE", "TURING"};
static const char *const ASPD_NAME[] = {"1/4", "1/8", "1/8 TRIPLET", "1/16", "1/16 TRIP", "1/32"};
static const uint8_t ASPD_N[] = {1, 2, 3, 4, 6, 8};                       /* steps a beat */
static const char *const ACHD_NAME[CH_N] = {"TRIAD", "SEVENTH", "ADD NINE", "SUS 4", "FIFTHS", "OCTAVES", "5 NOTE RUN"};
static const char *const ARHY_NAME[] = {"EVERY STEP", "3 OF 8", "5 OF 8", "7 OF 8", "2 OF 5", "3 OF 7", "5 OF 16", "7 OF 16", "9 OF 16", "11 OF 16"};
static const uint8_t ARHY[][2] = {{0, 0}, {3, 8}, {5, 8}, {7, 8}, {2, 5}, {3, 7}, {5, 16}, {7, 16}, {9, 16}, {11, 16}};   /* hits spread evenly over steps, as Subtract 101's Euclid */
static const char *const PRINT_NAME[] = {"NORMAL", "LARGE"}, *const COLOR_NAME[] = {"GREEN", "AMBER", "CYAN", "RED", "MONO", "CONTRAST"};   /* (gfx.c's PALETTES; the last is app.c's own) */
static const char *const MOTION_NAME[] = {"MOVING", "CALM"}, *const HOLD_NAME[] = {"SHORT", "NORMAL", "LONG"};
static const char *const AAIR_NAME[] = {"THE NOTES", "THE SPEED"};
static const par_t PAR[P_N] = {
    [P_VOICE] = {"VOICE", VOICE_NAME, 0, V_N - 1, V_VALVE, F_LIST, 1}, [P_BRIGHT] = {"BRIGHT", 0, 0, 100, 40, F_PCT, 2},
    [P_VOWEL] = {"VOWEL", 0, 0, 100, 0, F_PCT, 2}, [P_DRIVE] = {"DRIVE", 0, 0, 100, 0, F_PCT, 2},
    [P_RANGE] = {"RANGE", RANGE_NAME, 0, 6, 4, F_LIST, 1}, [P_KEY] = {"KEY", NOTE, 0, 11, 9, F_LIST, 1}, [P_OCT] = {"OCTAVE", 0, 1, 5, 2, F_INT, 1},
    [P_SCALE] = {"SCALE", SCALE_NAME, 0, SCALE_N - 1, 0, F_LIST, 1}, [P_PULL] = {"PULL TO NOTES", 0, 0, 100, 50, F_PCT, 5},
    [P_GLUP] = {"GLIDE UP", 0, 0, 1000, 40, F_MS, 10}, [P_GLDN] = {"GLIDE DOWN", 0, 0, 1000, 40, F_MS, 10},
    [P_CURVE] = {"CURVE", CURVE_NAME, 0, 4, 2, F_LIST, 1}, [P_DIR] = {"DIRECTION", DIR_NAME, 0, 1, 0, F_LIST, 1}, [P_BY] = {"NOTES BY", BY_NAME, 0, 2, 0, F_LIST, 1},
    [P_VMODE] = {"VIBRATO", VMODE_NAME, 0, 2, 0, F_LIST, 1}, [P_VDEPTH] = {"DEPTH", 0, 0, 200, 35, F_CENT, 5}, [P_VRATE] = {"RATE", 0, 20, 90, 55, F_HZ, 1},
    [P_VWAIT] = {"WAIT", 0, 0, 1500, 300, F_MS, 50},
    [P_VOLW] = {"SOUND BY", VOLW_NAME, 0, 2, 0, F_LIST, 1}, [P_VOLH] = {"SOUND BY", VOLH_NAME, 0, 2, 0, F_LIST, 1},
    [P_RISE] = {"FADE IN", 0, 0, 2000, 60, F_MS, 20}, [P_FALL] = {"FADE OUT", 0, 0, 3000, 250, F_MS, 20},
    [P_ECHO] = {"ECHO", 0, 0, 100, 15, F_PCT, 2}, [P_ETIME] = {"ECHO TIME", 0, 60, 700, 380, F_MS, 10}, [P_SPACE] = {"SPACE", 0, 0, 100, 35, F_PCT, 2},
    [P_SHIM] = {"SHIMMER", 0, 0, 100, 0, F_PCT, 2}, [P_KEYS] = {"KEYS LEVEL", 0, 0, 100, 60, F_PCT, 2},
    [P_RESP] = {"RESPONSE", RESP_NAME, 0, 2, 1, F_LIST, 1}, [P_MRANGE] = {"RANGE", RANGE_NAME, 0, 6, 3, F_LIST, 1},
    [P_MLO] = {"", 0, 0, 600, 310, F_INT, 1}, [P_MHI] = {"", 0, 0, 600, 75, F_INT, 1},   /* (measured: touching, and at 5 cm) */
    [P_APAT] = {"PATTERN", APAT_NAME, 0, ARP_N - 1, 0, F_LIST, 1}, [P_ASPD] = {"STEPS", ASPD_NAME, 0, 5, 1, F_LIST, 1},
    [P_ACHD] = {"CHORD", ACHD_NAME, 0, CH_N - 1, 0, F_LIST, 1}, [P_AOCT] = {"ARP SPAN", 0, 1, 3, 2, F_INT, 1},
    [P_ATMP] = {"TEMPO", 0, 40, 240, 120, F_BPM, 1}, [P_ALEN] = {"LENGTH", 0, 5, 200, 60, F_PCT, 5}, [P_ASWG] = {"SWING", 0, 0, 100, 0, F_PCT, 5},
    [P_AAIR] = {"AIR SETS", AAIR_NAME, 0, 1, 0, F_LIST, 1},
    [P_ALEV] = {"ARP LEVEL", 0, 0, 100, 70, F_PCT, 2}, [P_ALEAD] = {"AIR VOICE", 0, 0, 100, 0, F_PCT, 2}, [P_ARING] = {"RING", 0, 20, 3000, 250, F_MS, 20},
    [P_AACC] = {"ACCENT", 0, 0, 100, 30, F_PCT, 5}, [P_ARHY] = {"RHYTHM", ARHY_NAME, 0, 9, 0, F_LIST, 1},
    [P_PRINT] = {"PRINT", PRINT_NAME, 0, 1, 0, F_LIST, 1}, [P_COLOR] = {"COLOR", COLOR_NAME, 0, 5, 1, F_LIST, 1},
    [P_STEADY] = {"STEADY HAND", 0, 0, 100, 0, F_PCT, 5}, [P_MOTION] = {"PICTURES", MOTION_NAME, 0, 1, 0, F_LIST, 1}, [P_HOLD] = {"HOLDING", HOLD_NAME, 0, 2, 1, F_LIST, 1}, [P_SRANGE] = {"RANGE", RANGE_NAME, 0, 6, 4, F_LIST, 1},
    [P_FING] = {"FINGERS", FING_NAME, 0, 3, 0, F_LIST, 1}, [P_PINCH] = {"PINCH", PINCH_NAME, 0, 2, 0, F_LIST, 1},
    [P_DRON] = {"DRUMS", DRON_NAME, 0, 1, 0, F_LIST, 1}, [P_BUSY] = {"BUSY", 0, 0, 100, 50, F_PCT, 5}, [P_DLEV] = {"DRUM LEVEL", 0, 0, 100, 70, F_PCT, 5}, [P_DUCK] = {"DUCK", 0, 0, 100, 30, F_PCT, 5},
    [P_KIT] = {"KIT", KIT_NAME, 0, 2, 0, F_LIST, 1}, [P_DSEND] = {"DRUM ROOM", 0, 0, 100, 10, F_PCT, 5},
#define DRUM_(d, h, s, t) [P_D0 + 3 * (d)] = {"HITS", 0, 0, 16, h, F_INT, 1}, [P_D0 + 3 * (d) + 1] = {"OUT OF", 0, 2, 16, s, F_INT, 1}, [P_D0 + 3 * (d) + 2] = {"TURN", 0, 0, 15, t, F_INT, 1}
    DRUM_(DR_KICK, 4, 16, 0), DRUM_(DR_SNARE, 2, 16, 4), DRUM_(DR_HAT, 7, 16, 2), DRUM_(DR_PERC, 5, 16, 3),
    [P_V2] = {"SECOND", V2_NAME, 0, V_N, 0, F_LIST, 1}, [P_V2TO] = {"GOES WITH", V2TO_NAME, 0, 2, 0, F_LIST, 1}, [P_V2LV] = {"ITS LEVEL", 0, 0, 150, 80, F_PCT, 5}, [P_V2BR] = {"ITS BRIGHT", 0, 0, 100, 50, F_PCT, 2},
    [P_PLACE] = {"PAINTS", PLACE_NAME, 0, 4, 0, F_LIST, 1},
#define SHAPE_(i, d) [P_SH0 + (i)] = {"SHAPE", SHAPE_NAME, 0, SH_N - 1, d, F_LIST, 1}
    SHAPE_(0, SH_HILL), SHAPE_(1, SH_TWO), SHAPE_(2, SH_RIPPLE), SHAPE_(3, SH_RAMP), SHAPE_(4, SH_HILL),
    [P_WTO] = {"WOBBLES", D_NAME, 0, D_N - 1, D_NONE, F_LIST, 1}, [P_WDEP] = {"DEPTH", 0, 0, 100, 60, F_PCT, 5}, [P_WTIME] = {"ONE TURN", WTIME_NAME, 0, 6, 3, F_LIST, 1},
    [P_MOUT] = {"MIDI OUT", MOUT_NAME, 0, 5, 0, F_LIST, 1}, [P_MCH] = {"CHANNEL", 0, 1, 16, 1, F_INT, 1}, [P_MOWN] = {"OWN SOUND", MOWN_NAME, 0, 1, 0, F_LIST, 1}, [P_MSOLO] = {"SEND ONLY", MSOLO_NAME, 0, 8, 0, F_LIST, 1},
    [P_WILD] = {"WILD", 0, 0, 100, 0, F_PCT, 5}, [P_THROW] = {"SHAKE", 0, 1, 99, 1, F_INT, 1}, [P_SHWHAT] = {"SHAKES", SHWHAT_NAME, 0, 3, 0, F_LIST, 1}, [P_KEPT] = {"KEEP", KEPT_NAME, 0, 1, 0, F_LIST, 1},
    [P_TCHG] = {"CHANGE", 0, 0, 100, 25, F_PCT, 5}, [P_TLOOP] = {"LOOP", 0, 2, 16, 8, F_INT, 1},
    [P_SIZE] = {"SIZE", 0, 0, 100, 50, F_PCT, 2}, [P_WHISP] = {"WHISPER", 0, 0, 100, 0, F_PCT, 2}, [P_BLEND] = {"BLEND", 0, 0, 100, 30, F_PCT, 5},
    [P_STRUM] = {"STRUM", STRUM_NAME, 0, 6, 0, F_LIST, 1}, [P_SONG] = {"SONG", SONG_NAME, 0, SONG_N - 1, 0, F_LIST, 1}, [P_SNXT] = {"NEXT CHORD", SNXT_NAME, 0, 6, 3, F_LIST, 1}, [P_SORD] = {"ORDER", SORD_NAME, 0, 4, 0, F_LIST, 1},
    [P_CPL] = {"CHORD NO.", 0, 1, 8, 1, F_INT, 1}, [P_CRT] = {"ROOT", NOTE, 0, 11, 9, F_LIST, 1}, [P_CKD] = {"KIND", KIND_NAME, 0, K_N - 1, 0, F_LIST, 1}, [P_CLN] = {"LASTS", 0, 1, 8, 1, F_INT, 1},
    [P_TRACK] = {"TRACK", TRACK_NAME, 0, TRACK_N - 1, 0, F_LIST, 1},
    [P_PUNCH] = {"PUNCH", 0, 0, 100, 50, F_PCT, 5}, [P_HAND] = {"HAND LEVEL", 0, 0, 100, 50, F_PCT, 2}, [P_CCHD] = {"ONE KEY", CCHD_NAME, 0, 5, 1, F_LIST, 1}, [P_CSPR] = {"SPREAD", CSPR_NAME, 0, 2, 1, F_LIST, 1}, [P_CHOLD] = {"KEYS UP", CHOLD_NAME, 0, 1, 1, F_LIST, 1},
};
static const int16_t MOD_DEF[SRC_N][2] = {{D_NONE, 0}, {D_BRIGHT, 40}, {D_NONE, 0}, {D_NONE, 0}, {D_NONE, 0}, {D_NONE, 0}, {D_VOL, 100}, {D_NONE, 0}, {D_NONE, 0}};

/* the built-in sounds: what each sets; everything it doesn't name goes to its start, but how the player reaches (range, key, octave,
 * direction, curve, what makes sound) stays the player's */
#define SETS 56
typedef struct { const char *name; int16_t set[SETS][2]; } snd_t;
#define END {-1, 0}
static const snd_t SOUND[] = {
    {"CLASSIC", {{P_VOICE, V_VALVE}, {P_VMODE, 2}, END}},
    {"SMOOTH SINE", {{P_VOICE, V_SINE}, {P_ECHO, 0}, {P_SPACE, 20}, END}},
    {"SINGER", {{P_VOICE, V_SINGER}, {P_BRIGHT, 60}, {P_VMODE, 2}, {P_VDEPTH, 45}, {P_SPACE, 45}, {P_M0 + 2 * SRC_ROLL, D_VOWEL}, {P_M0 + 2 * SRC_ROLL + 1, 100}, {P_M0 + 2 * SRC_OPEN, D_VOWEL}, {P_VOWEL, 0}, END}},   /* (an opening hand is the mouth: the maker's find) */
    {"AIR HARP", {{P_VOICE, V_GLASS}, {P_BRIGHT, 55}, {P_SCALE, 11}, {P_PULL, 100}, {P_GLUP, 0}, {P_GLDN, 0}, {P_ECHO, 40}, {P_SPACE, 55}, END}},
    {"STRING HALL", {{P_VOICE, V_STRINGS}, {P_BRIGHT, 45}, {P_SCALE, 3}, {P_PULL, 60}, {P_GLUP, 120}, {P_GLDN, 160}, {P_RISE, 300}, {P_FALL, 900}, {P_VMODE, 2}, {P_SPACE, 70}, END}},
    {"MOONLIGHT", {{P_VOICE, V_SINE}, {P_SCALE, 10}, {P_PULL, 70}, {P_GLUP, 150}, {P_GLDN, 250}, {P_FALL, 1500}, {P_ECHO, 35}, {P_SPACE, 90}, {P_SHIM, 70}, END}},
    {"GROWL", {{P_VOICE, V_REED}, {P_BRIGHT, 35}, {P_DRIVE, 60}, {P_GLUP, 60}, {P_GLDN, 60}, {P_ECHO, 20}, {P_SPACE, 15}, {P_M0 + 2 * SRC_ROLL + 1, 80}, END}},
    {"MOON STEPS", {{P_VOICE, V_GLASS}, {P_BRIGHT, 50}, {P_SCALE, 11}, {P_PULL, 100}, {P_APAT, ARP_UPDOWN}, {P_ASPD, 1}, {P_AOCT, 2}, {P_ALEN, 60}, {P_ARING, 900}, {P_ECHO, 40}, {P_ETIME, 375}, {P_SPACE, 70}, {P_SHIM, 40}, END}},
    {"PACK RUN", {{P_VOICE, V_REED}, {P_BRIGHT, 35}, {P_DRIVE, 25}, {P_SCALE, 3}, {P_PULL, 100}, {P_APAT, ARP_PICK}, {P_ASPD, 3}, {P_AOCT, 2}, {P_ALEN, 45}, {P_ARING, 120}, {P_AACC, 40}, {P_ALEV, 100}, {P_ARHY, 8}, {P_ECHO, 25}, {P_ETIME, 375}, {P_SPACE, 25}, END}},
    {"SLOW HOWL", {{P_VOICE, V_SINGER}, {P_BRIGHT, 55}, {P_VOWEL, 40}, {P_SCALE, 10}, {P_PULL, 60}, {P_GLUP, 120}, {P_GLDN, 160}, {P_APAT, ARP_UP}, {P_ACHD, CH_NINTH}, {P_ALEV, 45}, {P_ALEAD, 70}, {P_ARING, 1500}, {P_ALEN, 100}, {P_ECHO, 35}, {P_SPACE, 80}, {P_SHIM, 30}, END}},
    {"MOON CHOIR", {{P_BY, 2}, {P_VOICE, V_SINGER}, {P_WHISP, 12}, {P_BLEND, 50}, {P_BRIGHT, 50}, {P_CCHD, 2}, {P_SCALE, 3}, {P_GLUP, 180}, {P_GLDN, 220}, {P_RISE, 300}, {P_FALL, 1600}, {P_VMODE, 1}, {P_VDEPTH, 15}, {P_ECHO, 10}, {P_SPACE, 75}, {P_SHIM, 20}, {P_M0 + 2 * SRC_OPEN, D_VOWEL}, END}},
    {"TIDE", {{P_BY, 2}, {P_VOICE, V_STRINGS}, {P_BRIGHT, 35}, {P_CCHD, 3}, {P_CSPR, 2}, {P_SCALE, 2}, {P_GLUP, 350}, {P_GLDN, 350}, {P_RISE, 700}, {P_FALL, 2600}, {P_ECHO, 20}, {P_SPACE, 85}, END}},
    {"SLEEPWALK", {{P_VOICE, V_GLASS}, {P_BRIGHT, 45}, {P_SCALE, 11}, {P_PULL, 100}, {P_APAT, ARP_TURING}, {P_ACHD, CH_RUN}, {P_ASPD, 3}, {P_AOCT, 2}, {P_ALEN, 60}, {P_ARING, 700}, {P_AACC, 40}, {P_ALEV, 85}, {P_TCHG, 20}, {P_TLOOP, 8}, {P_ECHO, 40}, {P_ETIME, 375}, {P_SPACE, 60}, {P_M0 + 2 * SRC_ROLL, D_TCHG}, {P_M0 + 2 * SRC_ROLL + 1, 100}, END}},
    {"CAVE PAINTING", {{P_VOICE, V_PAINTED}, {P_BRIGHT, 55}, {P_SCALE, 11}, {P_PULL, 60}, {P_GLUP, 100}, {P_GLDN, 140}, {P_RISE, 150}, {P_FALL, 1200}, {P_WTO, D_BRIGHT}, {P_WDEP, 40}, {P_WTIME, 3}, {P_ECHO, 30}, {P_SPACE, 65}, {P_M0 + 2 * SRC_ROLL, D_VOWEL}, {P_M0 + 2 * SRC_ROLL + 1, 100}, END}},   /* (your wrist melts one drawn wave into the next) */
    {"WOLF HARP", {{P_VOICE, V_PLUCK}, {P_BRIGHT, 55}, {P_VOWEL, 10}, {P_SCALE, 11}, {P_PULL, 100}, {P_GLUP, 0}, {P_GLDN, 0}, {P_FALL, 1500}, {P_ECHO, 30}, {P_SPACE, 60}, {P_V2, V_BELLS + 1}, {P_V2TO, TWO_HAND}, {P_V2LV, 35}, {P_V2BR, 45}, END}},
    {"BELL WOODS", {{P_VOICE, V_SINE}, {P_VOWEL, 30}, {P_SCALE, 10}, {P_PULL, 70}, {P_GLUP, 120}, {P_GLDN, 160}, {P_FALL, 900}, {P_APAT, ARP_UPDOWN}, {P_ACHD, CH_NINTH}, {P_ASPD, 1}, {P_AOCT, 2}, {P_ALEN, 100}, {P_ARING, 2500}, {P_ALEV, 80}, {P_ALEAD, 70}, {P_V2, V_BELLS + 1}, {P_V2TO, TWO_ARP}, {P_V2LV, 100}, {P_V2BR, 45}, {P_ECHO, 35}, {P_ETIME, 375}, {P_SPACE, 75}, {P_M0 + 2 * SRC_ROLL, D_VOWEL}, {P_M0 + 2 * SRC_ROLL + 1, 60}, END}},   /* (your hand sings, and the arpeggio is wood, glass, bell or gong by your wrist) */
    {"SYNC FANG", {{P_VOICE, V_ANALOG}, {P_BRIGHT, 45}, {P_VOWEL, 10}, {P_SIZE, 50}, {P_SCALE, 11}, {P_PULL, 60}, {P_GLUP, 70}, {P_GLDN, 90}, {P_VMODE, 2}, {P_DRIVE, 15}, {P_ECHO, 25}, {P_ETIME, 375}, {P_SPACE, 30}, {P_M0 + 2 * SRC_ROLL, D_VOWEL}, {P_M0 + 2 * SRC_ROLL + 1, 80}, END}},   /* (your wrist tears it open) */
    {"DEEP WAVES", {{P_VOICE, V_WAVES}, {P_BRIGHT, 50}, {P_SIZE, 14}, {P_SCALE, 3}, {P_PULL, 60}, {P_GLUP, 120}, {P_GLDN, 160}, {P_RISE, 200}, {P_FALL, 1200}, {P_WTO, D_VOWEL}, {P_WDEP, 60}, {P_WTIME, 5}, {P_ECHO, 30}, {P_SPACE, 65}, END}},
    {"NIGHT CHAPEL", {{P_BY, 2}, {P_VOICE, V_ORGAN}, {P_BRIGHT, 45}, {P_VOWEL, 30}, {P_SIZE, 40}, {P_CCHD, 1}, {P_SCALE, 3}, {P_GLUP, 60}, {P_GLDN, 60}, {P_RISE, 120}, {P_FALL, 700}, {P_SPACE, 80}, {P_V2, V_SINGER + 1}, {P_V2TO, TWO_HAND}, {P_V2LV, 45}, {P_V2BR, 45}, END}},
    {"HIVE MOON", {{P_BY, 2}, {P_VOICE, V_SWARM}, {P_BRIGHT, 35}, {P_VOWEL, 45}, {P_SIZE, 50}, {P_CCHD, 3}, {P_CSPR, 1}, {P_SCALE, 3}, {P_GLUP, 300}, {P_GLDN, 300}, {P_RISE, 500}, {P_FALL, 2000}, {P_SPACE, 70}, END}},
    {"NORTH WIND", {{P_VOICE, V_WIND}, {P_BRIGHT, 40}, {P_VOWEL, 65}, {P_SIZE, 30}, {P_SCALE, 11}, {P_PULL, 40}, {P_GLUP, 200}, {P_GLDN, 300}, {P_RISE, 400}, {P_FALL, 1800}, {P_WTO, D_VOWEL}, {P_WDEP, 30}, {P_WTIME, 5}, {P_ECHO, 20}, {P_SPACE, 80}, {P_M0 + 2 * SRC_ROLL, D_VOWEL}, {P_M0 + 2 * SRC_ROLL + 1, 60}, END}},
    {"FACE CHOIR", {{P_BY, 2}, {P_VOICE, V_PAINTED}, {P_BLEND, 100}, {P_VOWEL, 0}, {P_BRIGHT, 50}, {P_CCHD, 1}, {P_SCALE, 3}, {P_GLUP, 150}, {P_GLDN, 180}, {P_RISE, 250}, {P_FALL, 1400}, {P_VMODE, 1}, {P_VDEPTH, 12}, {P_ECHO, 10}, {P_SPACE, 60}, {P_M0 + 2 * SRC_OPEN, D_WHISP}, END}},   /* (your four tones, a note each; an opening hand brings in the rest) */
    {"HARP RUN", {{P_VOICE, V_PLUCK}, {P_BRIGHT, 60}, {P_VOWEL, 5}, {P_SCALE, 3}, {P_ARING, 2500}, {P_ALEV, 90}, {P_ECHO, 20}, {P_SPACE, 65}, {P_SHIM, 15}, {P_STRUM, 4}, {P_SONG, 8}, {P_SNXT, 1}, {P_M0, D_BRIGHT}, {P_M0 + 1, 35}, {P_M0 + 2 * SRC_ROLL, D_SPACE}, {P_M0 + 2 * SRC_ROLL + 1, 30}, END}},
    /* the tracks (track.inc), each with its sound and its movements */
#define JOB(s, d, a) {P_M0 + 2 * (s), d}, {P_M0 + 2 * (s) + 1, a}
#define TK(t, bpm) {P_TRACK, t}, {P_ATMP, bpm}, {P_FING, 3}, {P_PINCH, 2}, {P_KEYS, 60}, {P_WILD, 0}, JOB(SRC_ROLL, D_ENERGY, 60)
#define DR(kit, lev, busy, a, b, c, d, e, f, g, h, i) {P_DRON, 1}, {P_KIT, kit}, {P_DLEV, lev}, {P_BUSY, busy}, {P_D0, a}, {P_D0 + 1, b}, {P_D0 + 2, c}, {P_D0 + 3, d}, {P_D0 + 4, e}, {P_D0 + 5, f}, {P_D0 + 6, g}, {P_D0 + 7, h}, {P_D0 + 8, i}
    {"MOONLIT LAKE", {TK(1, 64), {P_VOICE, V_SINGER}, {P_BRIGHT, 50}, {P_VOWEL, 30}, {P_SCALE, 3}, {P_PULL, 65}, {P_GLUP, 180}, {P_GLDN, 240}, {P_RISE, 400}, {P_FALL, 2200}, {P_VMODE, 2}, {P_SNXT, 4}, {P_ECHO, 30}, {P_ETIME, 470}, {P_SPACE, 85}, {P_SHIM, 35}, JOB(SRC_TX, D_SHIM, 60), JOB(SRC_OPEN, D_VOWEL, 60), END}},
    {"PACK HUNT", {TK(2, 126), DR(1, 75, 50, 4, 16, 0, 2, 16, 4, 8, 16, 2), {P_VOICE, V_REED}, {P_BRIGHT, 45}, {P_DRIVE, 25}, {P_SCALE, 3}, {P_PULL, 80}, {P_GLUP, 60}, {P_GLDN, 80}, {P_APAT, ARP_PICK}, {P_ASPD, 3}, {P_AOCT, 2}, {P_ALEN, 50}, {P_ARING, 250}, {P_ARHY, 8}, {P_ALEV, 70}, {P_ALEAD, 100}, {P_ECHO, 25}, {P_ETIME, 357}, {P_SPACE, 25}, JOB(SRC_TX, D_BRIGHT, 60), JOB(SRC_OPEN, D_BRIGHT, 40), END}},
    {"NIGHT TRAIN", {TK(3, 112), DR(1, 62, 40, 0, 16, 0, 0, 16, 0, 11, 16, 0), {P_VOICE, V_WAVES}, {P_BRIGHT, 45}, {P_VOWEL, 30}, {P_SCALE, 3}, {P_PULL, 80}, {P_GLUP, 140}, {P_GLDN, 180}, {P_RISE, 150}, {P_FALL, 900}, {P_SNXT, 4}, {P_APAT, ARP_TURING}, {P_ASPD, 3}, {P_AOCT, 2}, {P_ALEN, 60}, {P_ARING, 350}, {P_AACC, 40}, {P_ALEV, 75}, {P_ALEAD, 100}, {P_TCHG, 12}, {P_TLOOP, 8}, {P_ECHO, 40}, {P_ETIME, 402}, {P_SPACE, 50}, JOB(SRC_TX, D_BRIGHT, 80), JOB(SRC_SIDE, D_TCHG, 60), END}},
    {"GLASS RAIN", {TK(4, 80), {P_VOICE, V_GLASS}, {P_BRIGHT, 55}, {P_SCALE, 2}, {P_PULL, 80}, {P_GLUP, 60}, {P_GLDN, 80}, {P_FALL, 1500}, {P_STRUM, 4}, {P_SNXT, 3}, {P_ARING, 2200}, {P_ALEV, 50}, {P_ALEAD, 80}, {P_ECHO, 35}, {P_ETIME, 375}, {P_SPACE, 75}, {P_SHIM, 30}, END}},
    {"DEEP DEN", {TK(5, 72), DR(0, 85, 45, 3, 16, 0, 1, 16, 8, 6, 16, 2), {P_VOICE, V_VALVE}, {P_BRIGHT, 45}, {P_SCALE, 11}, {P_PULL, 70}, {P_GLUP, 120}, {P_GLDN, 200}, {P_FALL, 700}, {P_SNXT, 4}, {P_DSEND, 45}, {P_ECHO, 50}, {P_ETIME, 417}, {P_SPACE, 45}, JOB(SRC_TY, D_ECHO, 60), JOB(SRC_OPEN, D_ECHO, 40), END}},
    {"FACE DANCE", {TK(6, 104), DR(2, 78, 50, 4, 16, 0, 2, 16, 4, 7, 16, 2), {P_VOICE, V_PAINTED}, {P_VOWEL, 0}, {P_BRIGHT, 55}, {P_SCALE, 11}, {P_PULL, 80}, {P_GLUP, 70}, {P_GLDN, 90}, {P_APAT, ARP_UPDOWN}, {P_ASPD, 3}, {P_AOCT, 2}, {P_ALEN, 45}, {P_ARING, 250}, {P_ARHY, 7}, {P_ALEV, 65}, {P_ALEAD, 100}, {P_ECHO, 25}, {P_ETIME, 432}, {P_SPACE, 35}, JOB(SRC_TX, D_VOWEL, 100), JOB(SRC_OPEN, D_VOWEL, 100), END}},
    {"SNOWED IN", {TK(7, 78), DR(2, 80, 45, 3, 16, 0, 2, 16, 4, 8, 16, 0), {P_ASWG, 40}, {P_VOICE, V_SINE}, {P_VOWEL, 25}, {P_SCALE, 2}, {P_PULL, 80}, {P_GLUP, 90}, {P_GLDN, 120}, {P_FALL, 800}, {P_VMODE, 2}, {P_PUNCH, 60}, {P_ECHO, 25}, {P_ETIME, 385}, {P_SPACE, 40}, JOB(SRC_TX, D_VIB, 60), END}},
    {"HOWL AT DAWN", {TK(8, 88), DR(0, 80, 40, 2, 16, 0, 1, 16, 12, 0, 16, 0), {P_VOICE, V_SINGER}, {P_BRIGHT, 60}, {P_VOWEL, 45}, {P_SCALE, 3}, {P_PULL, 25}, {P_GLUP, 260}, {P_GLDN, 340}, {P_RISE, 300}, {P_FALL, 1800}, {P_VMODE, 2}, {P_VDEPTH, 45}, {P_SNXT, 4}, {P_DSEND, 60}, {P_ECHO, 20}, {P_SPACE, 85}, {P_SHIM, 20}, JOB(SRC_OPEN, D_VOWEL, 100), END}},
#undef JOB
#undef TK
#undef DR
};
#define NSOUND (sizeof SOUND / sizeof SOUND[0])
static const uint8_t MINE[] = {P_RANGE, P_KEY, P_OCT, P_CURVE, P_DIR, P_BY, P_VOLW, P_VOLH, P_KEYS, P_RESP, P_MRANGE, P_MLO, P_MHI, P_ATMP, P_PRINT, P_COLOR, P_PUNCH, P_CHOLD, P_FING, P_PINCH, P_PLACE};   /* (the player's: a sound leaves them) */
