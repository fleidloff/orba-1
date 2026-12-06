#include "drums.h"

#include "bass.h"
#include "modal.h"

#define MODES 6
#define BLOCK 64
#define OUT 0.6f /* the drum level: with the bass and the handpan, the band sits below the notes (M7) */
#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* One drum: modes (decaying resonators) struck by a mallet (a half-sine pulse; its width sets the hardness) and
 * a short noise burst, plus direct noise (cajon wires, shaker) through a one-pole high-pass. */
struct voice {
    struct mode m[MODES];
    int nm;
    float gain, imp;
    struct pulse pulse;
    float exc_amt, exc_d, exc_lp, exc, exc_y;
    float nz_amt, nz_d, nz_hp, nz, nz_x1, nz_y1;
    float vel;
    uint32_t rng, rng_nz; /* its own noise for the strike and the wires: the block size does not change the sound */
    uint32_t rng_var;     /* its own noise for the variations of PRD 0005: level, delay, ghost notes */
    int wait;             /* samples until a delayed strike (PRD 0005), 0 = none */
    float pending;        /* the strength of that strike */
    int len, left;           /* samples until the voice is silent (-60 dB) */
    int exc_len, exc_left;   /* samples of the strike noise (the mallet and the noise burst, to -60 dB) */
    int nz_len, nz_left;     /* samples of the direct noise (wires, shaker, to -60 dB) */
    int mode_len[MODES], mode_left[MODES]; /* each mode to its own -60 dB: the high ones end early (M9) */
};

struct mode_def {
    float hz, ms, amp;
};

struct voice_def {
    struct mode_def m[MODES];
    float gain, imp, mallet_ms;
    float exc_amt, exc_ms, exc_lp_hz;
    float nz_amt, nz_ms, nz_hp_hz;
};

enum {
    WOOD, WOOD_HI, CAJON_BASS, CAJON_SLAP, HAND_DRUM, SHAKER, RIM,
    HAND_V, HAND_V_TONE, HAND_V_SLAP, /* the hand drum's bass, tone and slap (PRD 0018), from hand_defs */
    VOICES
};

/* WOOD and WOOD_HI are the metronome of PRD 0001. The hand percussion is a proposal of M7, set by ear. */
static const struct voice_def defs[HAND_V] = {
    [WOOD] = {{{1050, 30, 1.0f}, {2510, 14, 0.5f}, {3870, 8, 0.25f}}, 0.37f, 1.0f, 0.3f, 0.1f, 0.8f, 6000, 0, 1, 0},
    [WOOD_HI] = {{{1400, 30, 1.0f}, {3350, 13, 0.5f}, {5100, 7, 0.25f}}, 0.65f, 1.0f, 0.25f, 0.1f, 0.8f, 6000, 0, 1, 0},
    /* the front plate in the middle: low and round, a soft hand */
    [CAJON_BASS] = {{{78, 120, 1.0f}, {140, 60, 0.45f}, {226, 30, 0.2f}, {355, 15, 0.1f}},
                    0.5f, 1.0f, 3.0f, 0.1f, 3, 900, 0.02f, 5, 1500},
    /* near the top edge: short plate modes and the buzz of the wires */
    [CAJON_SLAP] = {{{310, 30, 0.5f}, {527, 20, 0.35f}, {845, 14, 0.25f}, {1290, 9, 0.15f}},
                    0.3f, 1.0f, 0.6f, 0.2f, 2, 5000, 0.5f, 70, 2500},
    /* a frame drum, open tone: the ratios of a round membrane (1, 1.59, 2.14, 2.30) */
    [HAND_DRUM] = {{{185, 170, 1.0f}, {294, 90, 0.4f}, {396, 60, 0.25f}, {425, 45, 0.2f}},
                   0.4f, 1.0f, 1.5f, 0.08f, 2, 2500, 0, 1, 0},
    [SHAKER] = {{{0, 0, 0}}, 0.18f, 0, 0.1f, 0, 1, 0, 1.0f, 30, 6000},
    /* the rim of the frame drum, a hard finger: short inharmonic modes, no pitch. It replaced the clave, whose one
     * ringing mode sounded like a high handpan note (Frederik, PRD 0005). */
    [RIM] = {{{720, 12, 0.6f}, {1150, 10, 0.8f}, {1730, 8, 0.6f}, {2600, 5, 0.35f}},
             0.25f, 1.0f, 0.2f, 0.3f, 2, 6000, 0.25f, 6, 2000},
};

/* PRD 0018, M3: djembe, conga and cajon, picked by Frederik by ear from 5 (darbuka and frame drum went). Per drum bass, tone and slap; the bass a fifth below the
 * tone (Frederik, experiment PRD 0010 test 1: farther apart it is no rhythm). Round-membrane ratios: 1, 1.59, 2.14,
 * 2.30, 2.65, 3.16; a centre strike mostly 1, 2.30, 3.60, an edge strike the others. The slap: high modes, strike
 * noise and a crack. A muted stroke uses the same voice with MUTE of the decays. */
/* Compact for flash: Hz and ms whole, the level in hundredths, the mallet's impulse 1 (PRD 0018). */
struct hand_def {
    uint16_t hz[MODES], ms[MODES];
    uint8_t amp[MODES];
    float gain, mallet_ms, exc_amt, exc_ms, exc_lp_hz, nz_amt, nz_ms, nz_hp_hz;
};

static const struct hand_def hand_defs[HAND_DRUMS][HAND_STROKES] = {
    { /* djembe, as in experiment PRD 0010 test 1j */
        {{227, 362, 485, 521, 817}, {180, 90, 60, 70, 40}, {100, 30, 15, 45, 20}, 0.26f, 2.5f, 0.06f, 2, 2000, 0, 1, 0},
        {{340, 542, 726, 781, 902, 1073}, {140, 120, 90, 70, 60, 45}, {55, 100, 70, 45, 35, 25}, 0.26f, 1.2f, 0.06f, 2, 3000, 0, 1, 0},
        {{726, 1073, 1450, 2050, 2900, 3800}, {40, 35, 28, 20, 14, 9}, {45, 60, 70, 60, 45, 30}, 0.057f, 0.35f, 0.5f, 4, 7000, 0.35f, 10, 1500},
    },
    { /* conga: larger and lower, a singing open tone with a strong fundamental */
        {{155, 247, 356, 558}, {220, 80, 90, 60}, {100, 25, 35, 20}, 0.28f, 3.0f, 0.05f, 2, 1800, 0, 1, 0},
        {{233, 371, 498, 535, 618, 735}, {260, 150, 110, 90, 70, 50}, {100, 55, 40, 30, 20, 12}, 0.32f, 1.5f, 0.05f, 2, 2500, 0, 1, 0},
        {{535, 735, 1100, 1650, 2400, 3300}, {30, 28, 24, 18, 12, 8}, {40, 55, 70, 60, 45, 30}, 0.072f, 0.3f, 0.6f, 3, 7000, 0.4f, 8, 1800},
    },
    { /* cajon: a wooden box, a dry bass, the front plate, the snare wires on the slap */
        {{120, 215, 330}, {90, 50, 30}, {100, 40, 20}, 0.29f, 3.0f, 0.1f, 3, 900, 0.03f, 5, 1500},
        {{180, 310, 470, 690}, {60, 40, 30, 22}, {70, 90, 60, 40}, 0.245f, 1.2f, 0.15f, 3, 2500, 0.2f, 40, 2500},
        {{310, 527, 845, 1290}, {30, 20, 14, 9}, {50, 35, 25, 15}, 0.23f, 0.6f, 0.2f, 2, 5000, 0.5f, 70, 2500},
    },
};

struct hit {
    uint8_t step, voice;
    float vel;
};

static const struct hit click[] = {{0, WOOD_HI, 1.0f}, {4, WOOD, 0.8f}, {8, WOOD, 0.8f}, {12, WOOD, 0.8f}};

/* PRD 0003, Drums: 8 patterns, sparse to dense (proposals, set by ear in M7). Step 0 is beat 1, 4 beat 2, ... */
static const struct hit p1[] = {{0, RIM, 0.5f}};
static const struct hit p2[] = {{0, CAJON_BASS, 0.9f}, {8, RIM, 0.45f}};
static const struct hit p3[] = {{0, CAJON_BASS, 0.9f}, {8, CAJON_SLAP, 0.7f}};
static const struct hit p4[] = {
    {0, CAJON_BASS, 0.9f}, {4, CAJON_SLAP, 0.7f}, {8, CAJON_BASS, 0.8f}, {12, CAJON_SLAP, 0.7f},
};
static const struct hit p5[] = {
    {0, CAJON_BASS, 0.9f}, {4, CAJON_SLAP, 0.7f}, {8, CAJON_BASS, 0.8f}, {12, CAJON_SLAP, 0.7f},
    {0, SHAKER, 0.45f},    {2, SHAKER, 0.3f},     {4, SHAKER, 0.4f},     {6, SHAKER, 0.3f},
    {8, SHAKER, 0.45f},    {10, SHAKER, 0.3f},    {12, SHAKER, 0.4f},    {14, SHAKER, 0.3f},
};
static const struct hit p6[] = {
    {0, CAJON_BASS, 0.9f}, {4, CAJON_SLAP, 0.7f}, {8, CAJON_BASS, 0.8f}, {12, CAJON_SLAP, 0.7f},
    {14, HAND_DRUM, 0.6f}, {0, SHAKER, 0.4f},     {1, SHAKER, 0.22f},    {2, SHAKER, 0.3f},
    {3, SHAKER, 0.22f},    {4, SHAKER, 0.35f},    {5, SHAKER, 0.22f},    {6, SHAKER, 0.3f},
    {7, SHAKER, 0.22f},    {8, SHAKER, 0.4f},     {9, SHAKER, 0.22f},    {10, SHAKER, 0.3f},
    {11, SHAKER, 0.22f},   {12, SHAKER, 0.35f},   {13, SHAKER, 0.22f},   {14, SHAKER, 0.3f},
    {15, SHAKER, 0.22f},
};
static const struct hit p7[] = { /* the cajon bass in a tresillo (3-3-2 in eighths: steps 0, 6, 12) */
    {0, CAJON_BASS, 0.9f}, {6, CAJON_BASS, 0.75f}, {12, CAJON_BASS, 0.8f}, {4, CAJON_SLAP, 0.7f},
    {12, CAJON_SLAP, 0.6f}, {0, SHAKER, 0.45f},    {2, SHAKER, 0.3f},      {4, SHAKER, 0.4f},
    {6, SHAKER, 0.3f},     {8, SHAKER, 0.45f},     {10, SHAKER, 0.3f},     {12, SHAKER, 0.4f},
    {14, SHAKER, 0.3f},
};
static const struct hit p8[] = {
    {0, CAJON_BASS, 0.9f}, {6, CAJON_BASS, 0.75f}, {12, CAJON_BASS, 0.8f}, {2, HAND_DRUM, 0.55f},
    {7, HAND_DRUM, 0.5f},  {10, HAND_DRUM, 0.6f},  {4, CAJON_SLAP, 0.65f}, {3, RIM, 0.5f},
    {11, RIM, 0.5f},     {0, SHAKER, 0.4f},      {1, SHAKER, 0.2f},      {2, SHAKER, 0.3f},
    {3, SHAKER, 0.2f},     {4, SHAKER, 0.35f},     {5, SHAKER, 0.2f},      {6, SHAKER, 0.3f},
    {7, SHAKER, 0.2f},     {8, SHAKER, 0.4f},      {9, SHAKER, 0.2f},      {10, SHAKER, 0.3f},
    {11, SHAKER, 0.2f},    {12, SHAKER, 0.35f},    {13, SHAKER, 0.2f},     {14, SHAKER, 0.3f},
    {15, SHAKER, 0.2f},
};

static const struct {
    const struct hit *h;
    int n;
} patterns[1 + DRUMS_PATTERNS] = {
    {click, N(click)}, {p1, N(p1)}, {p2, N(p2)}, {p3, N(p3)}, {p4, N(p4)},
    {p5, N(p5)},       {p6, N(p6)}, {p7, N(p7)}, {p8, N(p8)},
};

/* PRD 0005 (proposals, set by ear in M2 and M3). The phrase is A B A B A B A F, 8 bars from the band start.
 * B bar: the A bar with these changes; a hit with strength 0 leaves out that hit of A, the others are added. */
static const struct hit b1[] = {{10, RIM, 0.3f}};
static const struct hit b2[] = {{10, CAJON_BASS, 0.55f}};
static const struct hit b3[] = {{14, CAJON_BASS, 0.5f}};
static const struct hit b4[] = {{12, CAJON_SLAP, 0}, {12, HAND_DRUM, 0.65f}};
static const struct hit b5[] = {{10, CAJON_BASS, 0.55f}};
static const struct hit b6[] = {{14, HAND_DRUM, 0}, {15, HAND_DRUM, 0.6f}};
static const struct hit b7[] = {{12, CAJON_SLAP, 0}, {12, HAND_DRUM, 0.6f}};
static const struct hit b8[] = {{11, RIM, 0}, {14, HAND_DRUM, 0.5f}};

/* Ghost notes: about 18 dB below a normal slap (0.7) or hand drum tone (0.6), on sixteenths without a hit of A or B
 * other than the shaker. */
#define GS 0.09f  /* a ghost slap */
#define GH 0.075f /* a ghost hand drum tone */
static const struct hit g4[] = {{7, CAJON_SLAP, GS}, {10, CAJON_SLAP, GS}, {15, CAJON_SLAP, GS}};
static const struct hit g5[] = {{7, CAJON_SLAP, GS}, {11, CAJON_SLAP, GS}, {15, CAJON_SLAP, GS}};
static const struct hit g6[] = {{3, CAJON_SLAP, GS}, {7, CAJON_SLAP, GS}, {10, CAJON_SLAP, GS}};
static const struct hit g7[] = {{2, CAJON_SLAP, GS}, {10, CAJON_SLAP, GS}, {15, CAJON_SLAP, GS}};
static const struct hit g8[] = {{5, HAND_DRUM, GH}, {9, CAJON_SLAP, GS}, {15, CAJON_SLAP, GS}};

/* Fills: beat 4 of bar 8 (steps 12..15), in place of the hits of A there; small for a sparse pattern. */
static const struct hit f1[] = {{14, RIM, 0.35f}};
static const struct hit f2[] = {{12, CAJON_BASS, 0.6f}, {14, RIM, 0.4f}};
static const struct hit f3[] = {{12, CAJON_SLAP, 0.6f}, {14, CAJON_BASS, 0.55f}, {15, CAJON_SLAP, 0.45f}};
static const struct hit f4[] = {{12, CAJON_SLAP, 0.7f}, {13, HAND_DRUM, 0.45f},
                              {14, HAND_DRUM, 0.55f}, {15, HAND_DRUM, 0.65f}};
static const struct hit f6[] = {{12, HAND_DRUM, 0.6f}, {13, HAND_DRUM, 0.45f},
                              {14, HAND_DRUM, 0.55f}, {15, CAJON_SLAP, 0.7f}};
static const struct hit f7[] = {{12, CAJON_BASS, 0.8f}, {13, HAND_DRUM, 0.45f},
                              {14, HAND_DRUM, 0.55f}, {15, HAND_DRUM, 0.65f}};
static const struct hit f8[] = {{12, CAJON_BASS, 0.8f}, {13, HAND_DRUM, 0.5f},
                              {14, HAND_DRUM, 0.55f}, {15, CAJON_SLAP, 0.7f}};

static const struct {
    const struct hit *b, *ghost, *fill;
    int nb, ng, nf;
} vars[1 + DRUMS_PATTERNS] = {
    [1] = {b1, 0, f1, N(b1), 0, N(f1)},
    [2] = {b2, 0, f2, N(b2), 0, N(f2)},
    [3] = {b3, 0, f3, N(b3), 0, N(f3)},
    [4] = {b4, g4, f4, N(b4), N(g4), N(f4)},
    [5] = {b5, g5, f4, N(b5), N(g5), N(f4)},
    [6] = {b6, g6, f6, N(b6), N(g6), N(f6)},
    [7] = {b7, g7, f7, N(b7), N(g7), N(f7)},
    [8] = {b8, g8, f8, N(b8), N(g8), N(f8)},
};

#define LEVEL_UP 1.1885022f  /* +1.5 dB: each hit within +-1.5 dB */
#define LEVEL_DB 3.0f
#define LATE_MS 4.0f         /* each hit 0 to 4 ms late, the cajon bass on beat 1 0 to 2 ms (the anchor) */
#define GHOST_CHANCE (-0.5f) /* a noise value in -1..1 below this: 25 % */
#define GHOSTS 2             /* at most in one bar */

/* The band follows how loud you play (Frederik, test 14): a rolling average of the played strengths (each note moves
 * it by 20 %, about the last 5 notes) sets a target from -8 dB (soft, 0.15 and below) to 0 dB (hard, 0.75 and
 * above); the band level glides to it by 12 % a sixteenth, about 1.5 s at 90 BPM. Not note by note. */
#define FOLLOW_DB 8.0f
#define DB_TO_LN 0.11512925f /* ln(10) / 20 */

static volatile float played = 0.75f, target_db;
static float level_db;

static struct voice voices[VOICES];
/* The main loop sets them, the next block applies them. */
static volatile float hand_pending[HAND_STROKES]; /* the strength of a strike; -1 none */
static volatile uint8_t hand_muted[HAND_STROKES], hand_choke[HAND_STROKES];
static volatile int hand_next = -1; /* a new drum */
static int hand_drum;
#define CHOKE_MS 3.0f
#define MUTE 0.3f /* the decays of a muted stroke; experiment PRD 0010 had tables with 0.25-0.35 */
#define MUTE_MS 45.0f /* and at most this: a hand stops a long ring too (the djembe's muted bass was 45 ms) */

static float muted_ms(float ms)
{
    return ms * MUTE < MUTE_MS ? ms * MUTE : MUTE_MS;
}

void drums_hand(int stroke, int muted, float strength)
{
    hand_muted[stroke] = (uint8_t)muted;
    hand_pending[stroke] = strength;
}

void drums_hand_choke(int stroke)
{
    hand_choke[stroke] = 1;
}

void drums_hand_drum(int drum)
{
    hand_next = drum;
}

static float rate, step_len;
static volatile float phase;
static volatile uint32_t steps;
static volatile int playing, pattern;

NOT_PER_SAMPLE static void voice_init(struct voice *v, const struct voice_def *d, int i)
{
    v->nm = 0;
    for (int k = 0; k < MODES && d->m[k].hz > 0; k++) {
        mode_set(&v->m[k], d->m[k].hz, d->m[k].ms, d->m[k].amp, rate);
        v->m[k].y1 = v->m[k].y2 = 0;
        v->mode_left[k] = 0;
        v->nm = k + 1;
    }
    v->gain = d->gain;
    pulse_set(&v->pulse, d->mallet_ms, rate);
    v->imp = d->imp;
    v->exc_amt = d->exc_amt;
    v->exc_d = m_decay(d->exc_ms, rate);
    v->exc_lp = d->exc_lp_hz > 0 ? 1 - m_exp(-2 * PI * d->exc_lp_hz / rate) : 1;
    v->nz_amt = d->nz_amt;
    v->nz_d = m_decay(d->nz_ms, rate);
    v->nz_hp = m_exp(-2 * PI * d->nz_hp_hz / rate);
    float ms = d->exc_ms > d->nz_ms ? d->exc_ms : d->nz_ms;
    for (int k = 0; k < v->nm; k++)
        ms = d->m[k].ms > ms ? d->m[k].ms : ms;
    /* -60 dB (ln 1000 = 6.9 time constants) is below the mix: the ambience alone sits about 30 dB down (M9). */
    v->len = (int)(6.9f * ms * rate / 1000.0f) + v->pulse.len;
    v->exc_len = (int)(6.9f * d->exc_ms * rate / 1000.0f) + v->pulse.len;
    v->nz_len = d->nz_amt > 0 ? (int)(6.9f * d->nz_ms * rate / 1000.0f) : 0;
    for (int k = 0; k < v->nm; k++) { /* a mode rings at least as long as the strike noise feeds it */
        int len = (int)(6.9f * d->m[k].ms * rate / 1000.0f) + v->pulse.len;
        v->mode_len[k] = len > v->exc_len ? len : v->exc_len;
    }
    v->exc_left = v->nz_left = 0;
    v->left = 0;
    v->rng = 0x12345678u + 0x9E3779B9u * (uint32_t)i;
    v->rng_nz = 0x87654321u + 0x9E3779B9u * (uint32_t)i;
    v->rng_var = 0x2F6B4C1Du + 0x9E3779B9u * (uint32_t)i;
    v->wait = 0;
    v->exc_y = v->nz_x1 = v->nz_y1 = 0;
}

NOT_PER_SAMPLE static void hand_voice_init(int k)
{
    const struct hand_def *h = &hand_defs[hand_drum][k];
    struct voice_def d = {{{0}}, h->gain, 1, h->mallet_ms, h->exc_amt, h->exc_ms, h->exc_lp_hz, h->nz_amt, h->nz_ms,
                          h->nz_hp_hz};
    for (int j = 0; j < MODES; j++)
        d.m[j] = (struct mode_def){h->hz[j], h->ms[j], (float)h->amp[j] / 100.0f};
    voice_init(&voices[HAND_V + k], &d, HAND_V + k);
}

NOT_PER_SAMPLE void drums_init(float sample_rate)
{
    rate = sample_rate;
    played = 0.75f;
    target_db = level_db = 0;
    for (int i = 0; i < VOICES; i++)
        if (i < HAND_V)
            voice_init(&voices[i], &defs[i], i);
        else
            hand_voice_init(i - HAND_V);
    playing = 0;
    for (int k = 0; k < HAND_STROKES; k++)
        hand_pending[k] = -1;
    hand_next = -1;
}

static void strike(struct voice *v, float vel)
{
    v->vel = vel;
    pulse_start(&v->pulse);
    v->exc = 1;
    v->nz = 1;
    v->left = v->len;
    v->exc_left = v->exc_len;
    v->nz_left = v->nz_len;
    for (int k = 0; k < v->nm; k++)
        v->mode_left[k] = v->mode_len[k];
}

/* A voice over up to BLOCK samples: the excitation first, then each resonator on its own over the block, so its
 * state stays in registers (through pointers, every store to out would reload it). */
__attribute__((noinline)) /* PRD 0018: shared by the band and the hand drum, one copy (flash) */
static void ring(struct voice *v, float *out, int n)
{
    if (v->left == 0)
        return;
    if (n > v->left)
        n = v->left;
    /* The strike noise and the direct noise last a few ms; after that the resonators ring on alone (M9: they had run
     * for the whole tail, the main load of the band). */
    float e[BLOCK], acc[BLOCK];
    float imp = v->imp * v->vel, ea = v->exc_amt * v->vel, exc = v->exc, ey = v->exc_y;
    struct pulse pl = v->pulse;
    uint32_t rng = v->rng;
    int ne = n < v->exc_left ? n : v->exc_left;
    for (int j = 0; j < ne; j++) {
        ey += v->exc_lp * (m_noise_from(&rng) - ey);
        e[j] = imp * pulse_tick(&pl) + ea * exc * ey;
        exc *= v->exc_d;
    }
    for (int j = ne; j < n; j++)
        e[j] = 0;
    for (int j = 0; j < n; j++)
        acc[j] = 0;
    v->exc_left -= ne;
    v->pulse = pl;
    v->exc = exc;
    v->exc_y = ey;
    int nn = n < v->nz_left ? n : v->nz_left;
    if (nn > 0) {
        float nz = v->nz, x1 = v->nz_x1, y1 = v->nz_y1, a = v->nz_amt * v->vel;
        uint32_t r2 = v->rng_nz;
        for (int j = 0; j < nn; j++) {
            float x = m_noise_from(&r2);
            y1 = v->nz_hp * (y1 + x - x1);
            x1 = x;
            acc[j] += a * nz * y1;
            nz *= v->nz_d;
        }
        v->nz = nz;
        v->nz_x1 = x1;
        v->nz_y1 = y1;
        v->rng_nz = r2;
        v->nz_left -= nn;
    }
    v->rng = rng;
    for (int k = 0; k < v->nm; k++) {
        int nk = n < v->mode_left[k] ? n : v->mode_left[k];
        if (nk == 0)
            continue;
        struct mode m = v->m[k];
        for (int j = 0; j < nk; j++)
            acc[j] += mode_tick(&m, e[j]);
        if ((v->mode_left[k] -= nk) == 0)
            m.y1 = m.y2 = 0;
        v->m[k] = m;
    }
    float g = v->gain * OUT;
    for (int j = 0; j < n; j++)
        out[j] += g * acc[j];
    v->left -= n;
    if (v->left == 0)
        for (int k = 0; k < v->nm; k++)
            v->m[k].y1 = v->m[k].y2 = 0;
}

/* A delayed strike lands inside the block: the voice rings to that sample, then it is struck. */
static void render_voice(struct voice *v, float *out, int n)
{
    if (v->wait > 0) {
        int w = v->wait < n ? v->wait : n;
        ring(v, out, w);
        if ((v->wait -= w) > 0)
            return;
        strike(v, v->pending);
        out += w;
        n -= w;
    }
    ring(v, out, n);
}

/* PRD 0005: a random level within +-1.5 dB and a random delay, from the noise of the voice. The longest delay
 * (192 samples) is far below a step (3000 samples at 240 BPM), so a delayed strike lands before the next step. */
static void hit(const struct hit *h, float gain, int kind)
{
    struct voice *v = &voices[h->voice];
    float nominal = h->vel * gain;
    float vel = nominal * LEVEL_UP * m_exp(LEVEL_DB * DB_TO_LN * (m_noise_from(&v->rng_var) - 1) * 0.5f);
    float late = (kind == BAND_ANCHOR ? LATE_MS / 2 : LATE_MS) * rate / 1000.0f;
    int d = (int)(late * 0.5f * (m_noise_from(&v->rng_var) + 1));
    BAND_TRACE(kind, h->voice, steps, nominal, vel, d);
    if (d == 0) {
        strike(v, vel);
    } else {
        v->wait = d;
        v->pending = vel;
    }
}

static int left_out(const struct hit *b, int nb, const struct hit *h)
{
    for (int i = 0; i < nb; i++)
        if (b[i].vel == 0 && b[i].step == h->step && b[i].voice == h->voice)
            return 1;
    return 0;
}

static int ghosts;

/* PRD 0005: bar B on bars 2, 4, 6; bar 8 is A with the fill on beat 4. The click stays exact (F5). */
static void band_step(int p, uint32_t step, uint32_t bar, float gain)
{
    const struct hit *a = patterns[p].h;
    if (step == 0)
        ghosts = 0;
    if (bar == 7 && step >= 12) {
        for (int i = 0; i < vars[p].nf; i++)
            if (vars[p].fill[i].step == step)
                hit(&vars[p].fill[i], gain, BAND_FILL);
        return;
    }
    int b = bar % 2 == 1 && bar != 7;
    for (int i = 0; i < patterns[p].n; i++)
        if (a[i].step == step && !(b && left_out(vars[p].b, vars[p].nb, &a[i])))
            hit(&a[i], gain, a[i].voice == CAJON_BASS && step == 0 ? BAND_ANCHOR : BAND_HIT);
    for (int i = 0; b && i < vars[p].nb; i++)
        if (vars[p].b[i].step == step && vars[p].b[i].vel > 0)
            hit(&vars[p].b[i], gain, BAND_HIT);
    for (int i = 0; i < vars[p].ng && ghosts < GHOSTS; i++)
        if (vars[p].ghost[i].step == step &&
            m_noise_from(&voices[vars[p].ghost[i].voice].rng_var) < GHOST_CHANCE) {
            hit(&vars[p].ghost[i], gain, BAND_GHOST);
            ghosts++;
        }
}

static void fire(void)
{
    uint32_t step = steps % 16, bar = steps / 16 % 8;
    int p = pattern;
    level_db += (target_db - level_db) * 0.12f;
    float gain = m_exp(level_db * DB_TO_LN);
    if (p == DRUMS_CLICK) {
        for (int h = 0; h < N(click); h++)
            if (click[h].step == step) {
                BAND_TRACE(BAND_HIT, click[h].voice, steps, click[h].vel * gain, click[h].vel * gain, 0);
                strike(&voices[click[h].voice], click[h].vel * gain);
            }
    } else if (p > 0) {
        band_step(p, step, bar, gain);
    }
    bass_step(steps % 128, gain, p > 0 && bar == 7 && step >= 12);
    steps = steps + 1;
}

static int ceil_i(float x)
{
    int k = (int)x;
    return (float)k < x ? k + 1 : k;
}

/* After test 1 (Frederik: how you strike did not change the sound): a hard strike is a narrower mallet and more
 * crack, so brighter; a soft one rounder. Each strike varies a little, as the handpan of PRD 0016: the level up to
 * +-0.5 dB, the mallet width up to +-3 %. Test 1b: the level is linear in the strength (the handpan's square made
 * "A", median strength 0.92 against 0.57 on a pad, 7.3 dB louder); the bass gain is 3.6 dB lower for the rest. */
NOT_PER_SAMPLE static void strike_hand(int k, float strength, int muted)
{
    const struct hand_def *d = &hand_defs[hand_drum][k];
    struct voice *v = &voices[HAND_V + k];
    float crack = 0.4f + 1.2f * strength;
    for (int j = 0; j < v->nm; j++) /* muted, or a choke shortened them */
        mode_decay(&v->m[j], muted ? muted_ms(d->ms[j]) : d->ms[j], rate);
    v->nz_d = m_decay(muted ? muted_ms(d->nz_ms) : d->nz_ms, rate); /* the cajon's wires */
    v->rng = 0x12345678u + 0x9E3779B9u * (uint32_t)k; /* the same noise each strike: its level would vary +-3 dB */
    v->rng_nz = 0x87654321u + 0x9E3779B9u * (uint32_t)k;
    pulse_set(&v->pulse, d->mallet_ms * (1.6f - strength) * (1 + 0.03f * m_noise_from(&v->rng_var)), rate);
    v->exc_amt = d->exc_amt * crack;
    v->exc_lp = 1 - m_exp(-2 * PI * d->exc_lp_hz * (0.35f + 0.65f * strength) / rate); /* the strike noise darker when soft */
    v->nz_amt = d->nz_amt * (0.2f + 1.8f * strength * strength); /* the slap's crack: soft a pop, hard a crack */
    strike(v, (0.1f + 0.9f * strength) * (1 + 0.06f * m_noise_from(&v->rng_var)));
    if (muted) { /* stop computing a mode once it is silent */
        int left = v->nz_len;
        for (int j = 0; j < v->nm; j++) {
            int l = (int)(6.9f * muted_ms(d->ms[j]) * rate / 1000.0f) + v->pulse.len;
            v->mode_left[j] = l > v->exc_len ? l : v->exc_len;
            left = v->mode_left[j] > left ? v->mode_left[j] : left;
        }
        v->left = left;
    }
}

/* Per sample, as before the block form: phase += 1, and a step fires when phase reaches step_len. The block is cut
 * at each firing sample, so the hits stay sample-exact. */
void drums_render(float *out, float *bass, int n)
{
    for (int i = 0; i < n;) {
        int seg = n - i < BLOCK ? n - i : BLOCK;
        if (playing) {
            int quiet = ceil_i(step_len - phase) - 1; /* samples before the one that fires */
            if (quiet <= 0) {
                phase = phase + 1.0f - step_len;
                fire();
                int k = ceil_i(step_len - phase);
                seg = seg < k ? seg : k;
                phase = phase + (float)(seg - 1);
            } else {
                seg = seg < quiet ? seg : quiet;
                phase = phase + (float)seg;
            }
        }
        for (int v = 0; v < HAND_V; v++)
            render_voice(&voices[v], out + i, seg);
        bass_render(bass + i, seg); /* per segment: a bass note starts on the sample of its step */
        i += seg;
    }
}

NOT_PER_SAMPLE static void choke_hand(struct voice *v)
{
    int left = (int)(6.9f * CHOKE_MS * rate / 1000.0f);
    for (int j = 0; j < v->nm; j++) {
        mode_decay(&v->m[j], CHOKE_MS, rate);
        v->mode_left[j] = v->mode_left[j] < left ? v->mode_left[j] : left;
    }
    v->exc_left = v->nz_left = 0;
    v->left = v->left < left ? v->left : left;
}

/* The hand drum (PRD 0018): its own output, so it can go into the room as the handpan; the band stays dry. */
void drums_hand_render(float *out, int n)
{
    if (hand_next >= 0) {
        hand_drum = hand_next;
        hand_next = -1;
        for (int k = 0; k < HAND_STROKES; k++)
            hand_voice_init(k);
    }
    for (int k = 0; k < HAND_STROKES; k++)
        if (hand_choke[k]) {
            choke_hand(&voices[HAND_V + k]);
            hand_choke[k] = 0;
        }
    for (int k = 0; k < HAND_STROKES; k++)
        if (hand_pending[k] >= 0) {
            strike_hand(k, hand_pending[k], hand_muted[k]);
            hand_pending[k] = -1;
        }
    for (int k = 0; k < HAND_STROKES; k++)
        ring(&voices[HAND_V + k], out, n);
}

NOT_PER_SAMPLE void drums_play(int p, float bpm)
{
    playing = 0;
    pattern = p;
    step_len = rate * 60.0f / bpm / 4.0f;
    phase = step_len; /* the first sample plays step 0 */
    steps = 0;
    playing = 1;
}

void drums_pattern(int p)
{
    pattern = p;
}

void drums_tempo(float bpm)
{
    step_len = rate * 60.0f / bpm / 4.0f;
}

void drums_stop(void)
{
    playing = 0;
    bass_stop();
}

void drums_follow(float strength)
{
    played += (strength - played) * 0.2f;
    float x = (played - 0.15f) / 0.6f;
    x = x > 1 ? 1 : x < 0 ? 0 : x;
    target_db = -FOLLOW_DB * (1 - x);
}

float drums_level_db(void)
{
    return level_db;
}

uint32_t drums_steps(void)
{
    return steps;
}

float drums_position(void)
{
    if (!playing)
        return -1;
    return (float)steps - 1.0f + phase / step_len;
}
