#include "handpan.h"
#include "modal.h"

#define PARTIALS 3
#define SHELL_MODES 5
#define GAIN 0.12f /* a hard note peaks near 0.2; 9 notes in one block reach 8 times that: the mix limits */
#define DAMP_MS 30.0f
#define CHOKE_MS 8.0f
#define DING_D3 50
#define DING_GAIN 1.4f /* +3 dB: the Ding is the root of the scale (Frederik, M7) */
#define TOP_HZ 20000.0f /* PRD 0014 F6: a partial from here on is silent; above 24 kHz it would fold back at 48 kHz */
/* PRD 0016, proposals set by ear in M1 */
#define RESONANCE 0.25f  /* F2: the peak of a resonance against the peak of the partial that drives it */
#define MATCH 0.0087f    /* F1: 15 cents, 2^(15/1200) - 1 */
#define PARTIAL_DB 0.5f  /* F6: each partial up to +-0.5 dB */
#define LEVEL_DB 0.25f   /* F6: the strike up to +-0.25 dB */
#define WIDTH_VARY 0.03f /* F6: the mallet width up to +-3 % */
#define GLIDE 0.006956f  /* F7: 12 cents sharp at strength 1, 2^(12/1200) - 1 */
#define GLIDE_MS 40.0f   /* F7: the time constant of the glide; it ends after 4 of them */
#define DB_LN 0.1151293f /* ln(10) / 20 */
#define TICK_FROM 0.7f   /* PRD 0020 F1: the strength from which a strike makes the contact tick */
#define TICK_SOUNDS (1 << 0 | 1 << 2) /* PRD 0020 F6: only the handpan and the steel pan are steel */

/* Bit s set: the scale has the step s semitones above the Ding. Order and steps as in PRD 0003, Scales: bright to
 * dark (PRD 0028). */
static const uint16_t scales[HANDPAN_SCALES] = {
    1 << 0 | 1 << 2 | 1 << 4 | 1 << 5 | 1 << 7 | 1 << 9 | 1 << 10, /* Mixolydian */
    1 << 0 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 9 | 1 << 10, /* Dorian */
    1 << 0 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 10,          /* Celtic minor */
    1 << 0 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 8 | 1 << 10, /* Kurd */
    1 << 0 | 1 << 2 | 1 << 3 | 1 << 7 | 1 << 8 | 1 << 10,          /* Equinox */
    1 << 0 | 1 << 2 | 1 << 3 | 1 << 7 | 1 << 8,                    /* Akebono */
    1 << 0 | 1 << 1 | 1 << 5 | 1 << 7 | 1 << 8,                    /* In */
    1 << 0 | 1 << 1 | 1 << 4 | 1 << 5 | 1 << 7 | 1 << 8 | 1 << 10, /* Hijaz */
};

/* PRD 0007, Sounds: per partial the frequency ratio, the decay as a share of the fundamental's (falling: the render
 * ends the partials from the last), the level in the middle and at the edge; per sound the decay of the fundamental,
 * a + b / f ms, and the mallet width, (a - b strength) (1 - 0.4 position) ms. The edge moves the sound to the upper
 * partials, which the small speaker plays best. Sound 0 is the handpan of PRD 0003; the others are set by ear (M1).
 * PRD 0018: singing bowl, bell and marimba went; their pads in the sound menu play the hand drums. */
static const struct sound {
    float ratio[PARTIALS], decay_share[PARTIALS], level_mid[PARTIALS], level_edge[PARTIALS];
    float decay_a, decay_b, pulse_a, pulse_b;
} sounds[HANDPAN_SOUNDS] = {
    /* handpan: the fundamental, the octave, the fifth above the octave */
    {{1, 2, 3}, {1, 0.55f, 0.35f}, {1, 0.3f, 0.12f}, {0.55f, 1.0f, 0.8f}, 250, 90000, 2.4f, 1.8f},
    /* kalimba: a clamped tine, the overtone a short plink */
    {{1, 6.27f, 17.55f}, {1, 0.12f, 0.05f}, {1, 0.3f, 0.1f}, {0.8f, 0.6f, 0.3f}, 150, 45000, 1.2f, 0.6f},
    /* steel pan: tuned like the handpan but octave and double octave, a rubber stick, shorter, bright */
    {{1, 2, 4}, {1, 0.6f, 0.3f}, {0.8f, 0.5f, 0.25f}, {0.5f, 0.8f, 0.5f}, 100, 40000, 1.4f, 0.9f},
    /* santur: a hammered pair of strings a little apart (a fast shimmer), the octave, a hard hammer */
    {{1, 1.006f, 2}, {1, 1, 0.4f}, {0.51f, 0.42f, 0.3f}, {0.38f, 0.34f, 0.51f}, 400, 100000, 0.8f, 0.4f},
    /* acoustic guitar: plucked near the bridge, the harmonics fade first; with 3 partials a thin guitar */
    {{1, 2, 3}, {1, 0.5f, 0.3f}, {0.58f, 0.46f, 0.32f}, {0.36f, 0.52f, 0.46f}, 200, 150000, 0.5f, 0.25f},
};
static volatile int sound;

/* A knock on the shell: inharmonic, short modes (hz, ms, amp; the first rings longest), a mallet pulse and a noise
 * burst into the modes (ms), the low-pass of the noise (Hz), the noise also straight to the out (the dry click), the
 * gain. */
struct shell_def {
    float mode[SHELL_MODES][3], pulse_ms, noise_ms, noise_hz, click, gain;
};
static const struct shell_def shell_def[3] = {
    /* a knock on the side (PRD 0003) */
    {{{165, 60, 1.0f}, {415, 40, 0.7f}, {780, 30, 0.5f}, {1240, 20, 0.35f}, {1990, 14, 0.25f}}, 3.0f, 3.0f, 3000, 0,
     0.25f},
    /* a tak from below (PRD 0010): high, very short, dry */
    {{{640, 25, 0.5f}, {1170, 18, 0.8f}, {1930, 13, 1.0f}, {3080, 9, 0.8f}, {4650, 6, 0.6f}}, 0.15f, 0.7f, 7000,
     0.1f, 0.15f},
    /* the contact tick of a hard strike (PRD 0020): the hand on the steel, high and very short */
    {{{2650, 10, 0.6f}, {3720, 8, 1.0f}, {4910, 6, 0.8f}, {6380, 4, 0.6f}, {8270, 3, 0.4f}}, 0.1f, 0.8f, 9000,
     0.017f, 0.0085f},
};

/* The main loop sets a flag after the values; the audio interrupt reads and clears it. A second strike of the
 * same note inside one audio block (1.33 ms) can mix the values of both. */
struct note {
    struct handpan_voice v;
    int midi;
    float hz;
    volatile uint8_t strike, damp, choke;
    volatile float strength, position;
    uint8_t damped;         /* a finger damped it (or "A" choked it): no resonance until its next strike (F4) */
    uint8_t resonance_only; /* it rings only because another note drives it */
    int8_t src[PARTIALS];   /* the note that drives each partial, -1 = none */
};

static struct note notes[HANDPAN_NOTES];
static float keep[HANDPAN_NOTES][PARTIALS][HANDPAN_BLOCK];
static uint32_t rng;
/* Each knock restarts its shell; a tak, a side knock and a tick ring over each other. */
static struct shell {
    struct mode m[SHELL_MODES];
    struct pulse pulse;
    float vel, exc, exc_d, exc_lp, exc_y, click, gain;
    int left, len;
    volatile uint8_t go, ring; /* ring: a side knock rings the Ding softly */
    volatile float strength;
} shells[3];
static float rate;

static int samples(float ms)
{
    return (int)(ms * rate / 1000.0f);
}

NOT_PER_SAMPLE void handpan_init(float sample_rate)
{
    rate = sample_rate;
    rng = 0x9E3779B9u;
    for (int i = 0; i < HANDPAN_NOTES; i++) {
        struct note *n = &notes[i];
        for (int k = 0; k < PARTIALS; k++) {
            n->v.m[k].y1 = n->v.m[k].y2 = n->v.part[k] = 0;
            n->v.drive[k] = 0;
            n->v.keep[k] = 0;
            n->src[k] = -1;
        }
        n->v.left = n->v.glide_left = 0;
        n->v.pulse.left = 0;
        n->strike = n->damp = n->choke = n->damped = n->resonance_only = 0;
    }
    for (int i = 0; i < 3; i++) {
        struct shell *s = &shells[i];
        const struct shell_def *d = &shell_def[i];
        for (int k = 0; k < SHELL_MODES; k++) {
            mode_set(&s->m[k], d->mode[k][0], d->mode[k][1], d->mode[k][2], rate);
            s->m[k].y1 = s->m[k].y2 = 0;
        }
        pulse_set(&s->pulse, d->pulse_ms, rate);
        s->exc_d = m_decay(d->noise_ms, rate);
        s->exc_lp = 1 - m_exp(-2 * PI * d->noise_hz / rate);
        s->click = d->click;
        s->gain = d->gain;
        s->len = samples(9.2f * d->mode[0][1]) + s->pulse.len; /* -80 dB */
        s->left = 0;
        s->go = 0;
    }
    handpan_tune(3, 0); /* Kurd */
}

/* Zig-zag like a real handpan (Frederik, PRD 0003): the lowest tonefield on pad 4, near the player, then alternating
 * sides up to the highest on pad 8. Scale note r (0 = lowest) sits on pad handpan_pad_of_note[r]. */
const uint8_t handpan_pad_of_note[HANDPAN_NOTES - 1] = {4, 5, 3, 6, 2, 7, 1, 8};

NOT_PER_SAMPLE void handpan_tune(int scale, int root)
{
    int ding = DING_D3 + root;
    notes[0].midi = ding;
    int r = 0;
    for (int m = ding + 7; r < HANDPAN_NOTES - 1; m++)
        if (scales[scale] >> ((m - ding) % 12) & 1)
            notes[handpan_pad_of_note[r++]].midi = m;
    for (int i = 0; i < HANDPAN_NOTES; i++)
        notes[i].hz = m_midi_hz(notes[i].midi);
}

int handpan_midi(int note)
{
    return notes[note].midi;
}

uint16_t handpan_steps(int scale)
{
    return scales[scale];
}

void handpan_sound(int s)
{
    sound = s >= 0 && s < HANDPAN_SOUNDS ? s : 0;
}

void handpan_strike(int note, float strength, float position)
{
    struct note *n = &notes[note];
    n->strength = strength;
    n->position = position;
    n->strike = 1;
}

void handpan_damp(int note)
{
    notes[note].damp = 1;
}

void handpan_choke(int note)
{
    notes[note].choke = 1;
}

void handpan_bump(float strength, int ring)
{
    shells[0].ring = (uint8_t)ring;
    shells[0].strength = strength;
    shells[0].go = 1;
}

void handpan_tak(float strength)
{
    shells[1].strength = strength;
    shells[1].go = 1;
}

static float vary(float db) /* a random factor within +-db */
{
    return m_exp(db * DB_LN * m_noise_from(&rng));
}

static float decay_ms(const struct sound *d, float f) /* the handpan Ding rings about 6 s, A4 about 3 s (to -60 dB) */
{
    return d->decay_a + d->decay_b / f;
}

/* The 3 modes of the current sound at f, glide above it; each level varies within +-spread dB (0: none). */
static void voice_set(struct handpan_voice *v, float f, float position, float glide, float spread, float sample_rate)
{
    const struct sound *d = &sounds[sound];
    float ms = decay_ms(d, f);
    for (int k = 0; k < PARTIALS; k++) {
        float hz = f * d->ratio[k], level = d->level_mid[k] + (d->level_edge[k] - d->level_mid[k]) * position;
        v->w[k] = 2 * PI * hz / sample_rate;
        mode_set(&v->m[k], hz * (1 + glide), ms * d->decay_share[k], spread > 0 ? level * vary(spread) : level,
                 sample_rate);
    }
}

static int longest(const struct handpan_voice *v)
{
    int n = v->part[0];
    for (int k = 1; k < PARTIALS; k++)
        n = v->part[k] > n ? v->part[k] : n;
    return n;
}

/* Strength sets the level and the mallet width (a narrow pulse is bright); the edge is brighter and sharper. */
void handpan_voice_strike(struct handpan_voice *v, float f, float strength, float position, float sample_rate)
{
    const struct sound *d = &sounds[sound];
    float ms = decay_ms(d, f), glide = GLIDE * strength * strength;
    voice_set(v, f, position, glide, PARTIAL_DB, sample_rate);
    pulse_set(&v->pulse,
              (d->pulse_a - d->pulse_b * strength) * (1.0f - 0.4f * position) * (1 + WIDTH_VARY * m_noise_from(&rng)),
              sample_rate);
    pulse_start(&v->pulse);
    /* the soft tenth of real taps about 20 dB below the hard tenth */
    v->vel = (0.06f + 0.94f * strength * strength) * vary(LEVEL_DB);
    v->glide = glide;
    v->glide_rate = 1000.0f / (GLIDE_MS * sample_rate);
    v->glide_left = glide > 0 ? (int)(4 * GLIDE_MS * sample_rate / 1000.0f) : 0;
    v->glide_next = HANDPAN_BLOCK;
    for (int k = 0; k < PARTIALS; k++) { /* ln(1000) = 6.9 time constants: -60 dB */
        v->part[k] = (int)(6.9f * ms * d->decay_share[k] * sample_rate / 1000.0f) + v->pulse.len;
        if (f * d->ratio[k] >= TOP_HZ) { /* the ratios rise, so the silent partials are the last ones */
            v->part[k] = 0;
            v->m[k].y1 = v->m[k].y2 = 0;
        }
    }
    v->left = longest(v);
}

void handpan_voice_fade(struct handpan_voice *v, float ms, float sample_rate)
{
    for (int k = 0; k < PARTIALS; k++)
        mode_decay(&v->m[k], ms, sample_rate);
    if (v->left == 0) /* a silent voice stays silent */
        return;
    int left = (int)(6.9f * ms * sample_rate / 1000.0f);
    for (int k = 0; k < PARTIALS; k++)
        v->part[k] = v->part[k] > left ? left : v->part[k];
    v->left = longest(v);
}

/* F7: the glide falls in steps of HANDPAN_BLOCK samples of the voice's own time, so the size of the render calls
 * does not change the sound (bass.c splits its blocks). A new c moves the frequency while the mode rings on. */
static void glide(struct handpan_voice *v)
{
    v->glide *= m_exp(-(float)HANDPAN_BLOCK * v->glide_rate);
    if ((v->glide_left -= HANDPAN_BLOCK) <= 0) {
        v->glide_left = 0;
        v->glide = 0;
    }
    for (int k = 0; k < PARTIALS; k++) {
        struct mode *m = &v->m[k];
        if (v->part[k] == 0)
            continue;
        float r = m_sqrt(m->a2);
        m->c = m_cos(v->w[k] * (1 + v->glide));
        m->a1 = 2 * r * m->c;
    }
}

/* Samples from to to of the block, each partial on its own (a driven or a driving voice); e holds the mallet pulse
 * up to np. */
static void render_parts(struct handpan_voice *v, float *out, const float *e, int np, int from, int to)
{
    static float scratch[HANDPAN_BLOCK];
    for (int k = 0; k < PARTIALS; k++) {
        struct mode m = v->m[k];
        float *keep = v->keep[k] ? v->keep[k] : scratch;
        const float *d = v->drive[k];
        int n = to - from < v->part[k] ? to : from + v->part[k], p = np < n ? np : n, j = from;
        if (d) {
            float kd = v->drive_k[k];
            for (; j < p; j++)
                out[j] += keep[j] = mode_tick(&m, e[j] + kd * d[j]);
            for (; j < n; j++)
                out[j] += keep[j] = mode_tick(&m, kd * d[j]);
        } else {
            for (; j < p; j++)
                out[j] += keep[j] = mode_tick(&m, e[j]);
            for (; j < n; j++)
                out[j] += keep[j] = mode_tick(&m, 0);
        }
        if (v->keep[k]) /* a note it drives reads silence once this partial ends */
            for (; j < to; j++)
                keep[j] = 0;
        if (v->part[k] > 0 && (v->part[k] -= n - from) == 0) {
            m.y1 = m.y2 = 0;
            v->drive[k] = 0;
        }
        v->m[k] = m;
    }
}

/* The fast path for a voice that drives nothing and is not driven, with part[0] >= part[1] >= part[2] (every struck
 * voice, the bass): the 3 partials in one loop, as before PRD 0016. Test 2 ran at 39.0 % of the 40 % budget with
 * every voice in render_parts. */
static void render_fused(struct handpan_voice *v, float *out, const float *e, int np, int from, int to)
{
    /* Locals for the block: through the pointers, every store to out would reload the state from memory. */
    struct mode a = v->m[0], b = v->m[1], c = v->m[2];
    int n[PARTIALS], j = from;
    for (int k = 0; k < PARTIALS; k++)
        n[k] = to - from < v->part[k] ? to : from + v->part[k];
    int p = np < n[2] ? np : n[2];
    for (; j < p; j++)
        out[j] += mode_tick(&a, e[j]) + mode_tick(&b, e[j]) + mode_tick(&c, e[j]);
    for (; j < n[2]; j++)
        out[j] += mode_tick(&a, 0) + mode_tick(&b, 0) + mode_tick(&c, 0);
    p = np < n[1] ? np : n[1];
    for (; j < p; j++)
        out[j] += mode_tick(&a, e[j]) + mode_tick(&b, e[j]);
    for (; j < n[1]; j++)
        out[j] += mode_tick(&a, 0) + mode_tick(&b, 0);
    p = np < n[0] ? np : n[0];
    for (; j < p; j++)
        out[j] += mode_tick(&a, e[j]);
    for (; j < n[0]; j++)
        out[j] += mode_tick(&a, 0);
    struct mode *m[PARTIALS] = {&a, &b, &c};
    for (int k = 0; k < PARTIALS; k++) {
        if (v->part[k] > 0 && (v->part[k] -= n[k] - from) == 0)
            m[k]->y1 = m[k]->y2 = 0;
        v->m[k] = *m[k];
    }
}

static void render_span(struct handpan_voice *v, float *out, const float *e, int np, int from, int to)
{
    if (v->drive[0] || v->drive[1] || v->drive[2] || v->keep[0] || v->keep[1] || v->keep[2] ||
        v->part[0] < v->part[1] || v->part[1] < v->part[2])
        render_parts(v, out, e, np, from, to);
    else
        render_fused(v, out, e, np, from, to);
}

void handpan_voice_render(struct handpan_voice *v, float *out, int count, float gain)
{
    float e[HANDPAN_BLOCK];
    if (v->left == 0)
        return;
    struct pulse pulse = v->pulse;
    float vel = v->vel * gain;
    int np = count < pulse.left ? count : pulse.left, from = 0;
    for (int j = 0; j < np; j++)
        e[j] = vel * pulse_tick(&pulse);
    v->pulse = pulse;
    if (v->glide_left > 0) {
        if (v->glide_next < count) { /* count <= HANDPAN_BLOCK: at most one step in a call */
            from = v->glide_next;
            render_span(v, out, e, np, 0, from);
            glide(v);
            v->glide_next += HANDPAN_BLOCK;
        }
        v->glide_next -= count;
    }
    render_span(v, out, e, np, from, count);
    v->left = longest(v);
}

static void start(struct note *n, float strength, float position)
{
    handpan_voice_strike(&n->v, n->hz, strength, position, rate);
    if (n == notes)
        n->v.vel *= DING_GAIN;
    n->damped = n->resonance_only = 0;
    for (int k = 0; k < PARTIALS; k++) { /* struck, it rings on its own: nothing drives it (no loop, F13) */
        n->v.drive[k] = 0;
        n->src[k] = -1;
    }
}

static void fade(struct note *n, float ms)
{
    handpan_voice_fade(&n->v, ms, rate);
    for (int k = 0; k < PARTIALS; k++) {
        n->v.drive[k] = 0;
        n->src[k] = -1;
    }
}

/* PRD 0016, F1-F5: each partial of the struck note s drives each partial of another note within 15 cents of it, one
 * block late, so the resonance grows and fades with the source and has no attack. A mode with level amp, driven at
 * its frequency by a partial of amplitude A, has an envelope that peaks near k amp A P / 2, with P = ts tt / (ts + tt)
 * of the two time constants (exact when one is much longer, 2.7 dB high when they are equal); k sets that peak to
 * RESONANCE A. Only struck notes drive, and only silent notes or notes that ring by resonance alone are driven: two
 * struck notes never drive each other, so no loop holds the sound (PRD 0016, test 1: it sounded like feedback). */
static void resonate(int s)
{
    const struct sound *d = &sounds[sound];
    struct note *src = &notes[s];
    float fs = src->hz;
    for (int t = 0; t < HANDPAN_NOTES; t++) {
        struct note *n = &notes[t];
        if (t == s || n->damped || (n->v.left > 0 && !n->resonance_only))
            continue;
        float ft = n->hz;
        for (int kt = 0; kt < PARTIALS; kt++)
            for (int ks = 0; ks < PARTIALS; ks++) {
                float a = fs * d->ratio[ks], b = ft * d->ratio[kt];
                if (src->v.part[ks] == 0 || b >= TOP_HZ || a > b * (1 + MATCH) || b > a * (1 + MATCH))
                    continue;
                if (n->v.left == 0) { /* a silent note rings in the current sound and tuning, from rest */
                    voice_set(&n->v, ft, 0, 0, 0, rate);
                    for (int k = 0; k < PARTIALS; k++)
                        n->v.m[k].y1 = n->v.m[k].y2 = n->v.part[k] = 0;
                    n->v.pulse.left = n->v.glide_left = 0;
                    n->resonance_only = 1;
                }
                float ts = decay_ms(d, fs) * d->decay_share[ks] * rate / 1000;
                float tt = decay_ms(d, ft) * d->decay_share[kt] * rate / 1000;
                float amp = n->v.m[kt].g / m_sin(n->v.w[kt]);
                n->v.drive[kt] = keep[s][ks];
                src->v.keep[ks] = keep[s][ks]; /* s renders next, before any note reads it */
                n->v.drive_k[kt] = 2 * RESONANCE * (ts + tt) / (amp * ts * tt);
                n->src[kt] = (int8_t)s;
                int need = src->v.part[ks] + (int)(6.9f * tt);
                n->v.part[kt] = n->v.part[kt] > need ? n->v.part[kt] : need;
                n->v.left = longest(&n->v);
            }
    }
}

/* The choke of s also ends the notes that ring only because s drives them: setup mode opens in silence. */
static void choke_resonance(int s)
{
    for (int t = 0; t < HANDPAN_NOTES; t++) {
        struct note *n = &notes[t];
        if (n->resonance_only && (n->src[0] == s || n->src[1] == s || n->src[2] == s))
            fade(n, CHOKE_MS);
    }
}

static void knock(struct shell *s)
{
    s->vel = s->strength;
    pulse_start(&s->pulse);
    s->exc = 1;
    s->left = s->len;
}

static void shell_render(struct shell *s, float *out, int count)
{
    for (int j = 0; j < count && s->left > 0; j++) {
        s->exc_y += s->exc_lp * (m_noise() - s->exc_y);
        float noise = s->exc * s->exc_y, e = s->vel * (pulse_tick(&s->pulse) + 0.3f * noise);
        s->exc *= s->exc_d;
        float sum = 0;
        for (int k = 0; k < SHELL_MODES; k++)
            sum += mode_tick(&s->m[k], e);
        out[j] += s->gain * sum + s->click * s->vel * noise;
        if (--s->left == 0)
            for (int k = 0; k < SHELL_MODES; k++)
                s->m[k].y1 = s->m[k].y2 = 0;
    }
}

/* A knock on the side: the shell makes the Ding, the fifth above it (the lowest tonefield) and its octave ring softly.
 * A tak stays dry. */
static void side_knock(float strength)
{
    int ding = notes[0].midi;
    for (int i = 0; i < HANDPAN_NOTES; i++)
        if (i == 0 || notes[i].midi == ding + 7 || notes[i].midi == ding + 12) {
            start(&notes[i], 0, 0);
            notes[i].v.vel = 0.25f * strength;
        }
}

void handpan_render(float *out, int count)
{
    uint8_t read[HANDPAN_NOTES][PARTIALS] = {{0}};
    for (int t = 0; t < HANDPAN_NOTES; t++) /* a partial writes its block only while another note reads it */
        for (int k = 0; k < PARTIALS; k++)
            if (notes[t].v.drive[k]) {
                int i = (int)(notes[t].v.drive[k] - keep[0][0]) / HANDPAN_BLOCK;
                read[i / PARTIALS][i % PARTIALS] = 1;
            }
    for (int s = 0; s < HANDPAN_NOTES; s++)
        for (int k = 0; k < PARTIALS; k++)
            if (!read[s][k])
                notes[s].v.keep[k] = 0;
    if (shells[0].go) {
        shells[0].go = 0;
        knock(&shells[0]);
        if (shells[0].ring) /* PRD 0018 F8: a hand drum's side knock is the shell alone */
            side_knock(shells[0].strength);
    }
    if (shells[1].go) {
        shells[1].go = 0;
        knock(&shells[1]);
    }
    float hard = TICK_FROM;
    for (int i = 0; i < HANDPAN_NOTES; i++) {
        struct note *n = &notes[i];
        if (n->strike) {
            n->strike = 0;
            start(n, n->strength, n->position);
            resonate(i);
            hard = __builtin_fmaxf(hard, n->strength);
        }
        if (n->damp) {
            n->damp = 0;
            fade(n, DAMP_MS);
            n->damped = 1;
        }
        if (n->choke) {
            n->choke = 0;
            fade(n, CHOKE_MS);
            n->damped = 1;
            choke_resonance(i);
        }
        handpan_voice_render(&n->v, out, count, GAIN);
    }
    /* PRD 0020 F2, F4: one tick per block, at the hardest strike, from 0 at TICK_FROM */
    if (hard > TICK_FROM && TICK_SOUNDS >> sound & 1) {
        float x = (hard - TICK_FROM) / (1 - TICK_FROM);
        shells[2].strength = x * x;
        knock(&shells[2]);
    }
    shell_render(&shells[0], out, count);
    shell_render(&shells[1], out, count);
    shell_render(&shells[2], out, count);
}
