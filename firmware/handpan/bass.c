#include "bass.h"

#include "drums.h"
#include "handpan.h"
#include "modal.h"

#define GAIN 0.11f     /* proposal, set by ear */
#define POSITION 0.2f  /* struck like a normal tap, so it sounds like the handpan of the notes (Frederik, test 13) */
#define DAMP_MS 60.0f  /* only when the bass stops */
#define VOICES 6       /* one per pitch, like a tonefield: the root, the fifth, the octave, scale tones */
#define HIGH 24        /* PRD 0021 F2: in drum mode every note but the root plays in D4..C#5, two octaves up */
#define HIGH_GAIN 0.63f /* F9: D4..C#5 are 8-9 dB(A) above D2, D2..C#3 0-5 dB; -4 dB (Frederik: -6 dB a bit quiet) */

/* A pattern note: step in two bars (0..31), length in steps (the rest before the next strike; a struck note rings
 * out like the handpan notes), degree: 0..12 semitones above the root, or -k = the k-th tone of the scale above the
 * root. PRD 0003, Bass (proposals). */
struct note {
    uint8_t step, len;
    int8_t degree;
};

#define R 0
#define F 7
#define O 12

static const struct note b1[] = {{0, 6, R}, {16, 6, R}};
static const struct note b2[] = {{0, 3, R}, {8, 3, R}, {16, 3, R}};
static const struct note b3[] = {{0, 4, R}, {8, 3, F}, {16, 4, R}, {28, 2, F}};
static const struct note b4[] = {{0, 3, R}, {8, 2, F}, {12, 2, O}, {16, 3, R}, {24, 3, F}};
static const struct note b5[] = {{0, 3, R}, {6, 1, R}, {8, 3, F}, {16, 3, R}, {22, 2, F}};
static const struct note b6[] = {{0, 2, R}, {6, 2, R}, {12, 2, R}, {16, 2, R}, {22, 2, R}, {28, 2, F}}; /* tresillo */
static const struct note b7[] = {{0, 2, R},  {2, 1, F},  {4, 2, O},  {8, 2, F},  {10, 1, R},
                                 {12, 2, O}, {14, 1, F}, {16, 2, R}, {18, 1, F}, {22, 2, O},
                                 {24, 2, F}, {28, 2, R}, {30, 1, -1}};
static const struct note b8[] = {{0, 2, R},   {2, 2, -1},  {4, 2, -2},  {6, 2, F},  {10, 2, O}, {12, 1, F},
                                 {14, 2, -2}, {16, 3, R},  {20, 1, -1}, {22, 2, F}, {26, 2, -2}, {28, 2, -1}};

#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* PRD 0005: every second time through (bars 3-4 and 7-8 of the phrase), this note of each pattern becomes the
 * octave (a root or a fifth, never on beat 4 of bar 8, where the bass rests under the fill). Proposals. */
static const int8_t vary[BASS_PATTERNS] = {1, 1, 1, 4, 4, 4, 6, 9};

#define LATE_MS 4.0f /* each note 0 to 4 ms late, as the drums */

static const struct {
    const struct note *n;
    int count;
} patterns[BASS_PATTERNS] = {
    {b1, N(b1)}, {b2, N(b2)}, {b3, N(b3)}, {b4, N(b4)}, {b5, N(b5)}, {b6, N(b6)}, {b7, N(b7)}, {b8, N(b8)},
};

static float rate;
static volatile int pattern = -1, root = BASS_LOW, ding = BASS_LOW + 12, drum;
static int walk[2]; /* PRD 0021: the roots of bars 3-4 and 5-6, in semitones above the Ding */
static volatile uint16_t steps_mask;
static uint32_t rng = 0x2545F491u;
static struct handpan_voice voices[VOICES];
static int pitch[VOICES];         /* the MIDI note of each voice, 0 = none */
static uint32_t struck[VOICES], strikes;
static int wait[VOICES];             /* samples until a delayed strike, 0 = none */
static float wait_hz[VOICES], wait_strength[VOICES], wait_gain[VOICES];

NOT_PER_SAMPLE void bass_init(float sample_rate)
{
    rate = sample_rate;
    for (int i = 0; i < VOICES; i++) {
        for (int k = 0; k < 3; k++)
            voices[i].m[k].y1 = voices[i].m[k].y2 = voices[i].part[k] = 0;
        voices[i].left = 0;
        pitch[i] = 0;
        struck[i] = 0;
        wait[i] = 0;
    }
    strikes = 0;
    pattern = -1;
    drum = 0;
    rng = 0x2545F491u;
}

static int fold(int midi)
{
    return BASS_LOW + (midi - BASS_LOW + 120) % 12;
}

NOT_PER_SAMPLE void bass_key(int ding_midi, uint16_t scale_steps)
{
    ding = ding_midi;
    steps_mask = scale_steps;
    root = fold(ding_midi);
}

int bass_root(void)
{
    return root;
}

static int note_of(int deg)
{
    if (deg >= 0)
        return root + deg;
    int m = root;
    for (int k = -deg; k > 0;) {
        m++;
        if (steps_mask >> ((m - ding + 120) % 12) & 1)
            k--;
    }
    return m;
}

/* PRD 0021 F4: a root of the walk is a scale tone (s semitones above the Ding, not the Ding) whose fifth is in the
 * scale too (the patterns play the fifth as +7 semitones). */
NOT_PER_SAMPLE static int usable(int s)
{
    return s && (steps_mask >> s & 1) && (steps_mask >> (s + 7) % 12 & 1);
}

NOT_PER_SAMPLE static int pick(int n)
{
    m_noise_from(&rng);
    return (int)(rng % (uint32_t)n);
}

/* F5, F6: at the start of each pass, the home root in bars 1-2 and 7-8; in bars 3-4 and 5-6 two usable roots,
 * not the home root, not the same, not the walk before. Every scale has at least 2 (render_drums checks it). */
NOT_PER_SAMPLE static void walk_to(int pass)
{
    if (pass == 0) {
        int a, b;
        do {
            do
                a = pick(12);
            while (!usable(a));
            do
                b = pick(12);
            while (!usable(b) || b == a);
        } while (a == walk[0] && b == walk[1]);
        walk[0] = a;
        walk[1] = b;
    }
    root = fold(ding + ((pass == 1 || pass == 2) && usable(walk[pass - 1]) ? walk[pass - 1] : 0));
}

NOT_PER_SAMPLE void bass_drum_mode(int on)
{
    if (drum && !on)
        bass_key(ding, steps_mask);
    drum = on;
}

/* PRD 0003, Bass: a note on beat 1 or 3, within a sixteenth on either side, becomes the root of the next bass note
 * (a struck note keeps its pitch). */
void bass_follow(float pos16, int midi)
{
    if (pos16 < 0)
        return;
    float d = pos16 - 8.0f * (float)(int)(pos16 / 8.0f);
    d = d > 4.0f ? 8.0f - d : d;
    if (d <= 1.0f)
        root = fold(midi);
}

static void damp_all(void)
{
    for (int i = 0; i < VOICES; i++) {
        handpan_voice_fade(&voices[i], DAMP_MS, rate);
        wait[i] = 0;
    }
}

/* The voice of this pitch (struck again, as on a real tonefield), else the one struck longest ago. */
static struct handpan_voice *voice_for(int midi)
{
    int pick = 0;
    for (int i = 0; i < VOICES; i++) {
        if (pitch[i] == midi) {
            pick = i;
            break;
        }
        if (struck[i] < struck[pick])
            pick = i;
    }
    pitch[pick] = midi; /* a new pitch takes over the quiet tail of the oldest voice: continuous, no click */
    struck[pick] = ++strikes;
    return &voices[pick];
}

void bass_pattern(int p)
{
    pattern = p;
    if (p < 0)
        damp_all();
}

void bass_stop(void)
{
    damp_all();
}

static void strike(int i)
{
    handpan_voice_strike(&voices[i], wait_hz[i], wait_strength[i], POSITION, rate);
    voices[i].vel *= wait_gain[i]; /* the band follows how loud you play (drums.c) */
}

void bass_step(uint32_t phrase_step, float gain, int fill)
{
    int p = pattern;
    if (p < 0 || fill)
        return;
    uint32_t step = phrase_step % 32;
    int second = phrase_step / 32 % 2 == 1;
    if (drum && step == 0)
        walk_to((int)(phrase_step / 32 % 4));
    for (int k = 0; k < patterns[p].count; k++) {
        const struct note *n = &patterns[p].n[k];
        if (n->step != step)
            continue;
        /* An accent on beat 1 of each bar, and no two strikes alike: the strength within 8 %. */
        float strength = (step % 16 == 0 ? 0.75f : 0.55f) * (1 + 0.08f * m_noise_from(&rng));
        int degree = second && k == vary[p] ? O : n->degree;
        int both = drum && degree == R && step % 8 == 0; /* PRD 0021 F2: on beats 1 and 3 the root low and high */
        for (int h = 0; h <= both; h++) {
            int midi = note_of(degree);
            float g = gain;
            if (drum && (degree != R || h)) { /* F2: above the drums, in the range of a handpan's tone fields */
                midi = fold(midi) + HIGH;
                g *= HIGH_GAIN;
            }
            int i = (int)(voice_for(midi) - voices);
            int d = (int)(LATE_MS * rate / 1000.0f * 0.5f * (m_noise_from(&rng) + 1));
            BAND_TRACE(BAND_BASS, midi, phrase_step, strength * g, strength * g, d);
            wait_hz[i] = m_midi_hz(midi);
            wait_strength[i] = strength;
            wait_gain[i] = g;
            wait[i] = d;
            if (d == 0)
                strike(i);
        }
    }
}

void bass_render(float *out, int n)
{
    for (int i = 0; i < VOICES; i++) {
        int w = 0;
        if (wait[i] > 0) {
            w = wait[i] < n ? wait[i] : n;
            handpan_voice_render(&voices[i], out, w, GAIN);
            if ((wait[i] -= w) > 0)
                continue;
            strike(i);
        }
        handpan_voice_render(&voices[i], out + w, n - w, GAIN);
    }
}
