#include "ambience.h"

#include "bass.h"
#include "modal.h"

#define GAIN 0.22f         /* the natural sounds: an add-on under the handpan, rms about 0.009 (Frederik: -9, -4 dB) */
#define FADE_S 3.0f        /* fade in, fade out, crossfade */
#define ROOT_FADE_S 1.0f   /* PRD 0008: a drone moves to a new root with this crossfade ... */
#define ROOT_REST_S 0.5f   /* ... once the root rests this long, so a dial turn is no siren */
#define CONTROL 32         /* samples per control step: drone level, brightness, filter sweeps */
#define FOLLOW_DB 8.0f     /* PRD 0008 F4: soft playing -8 dB */
#define FOLLOW_NOTE 0.1f   /* each note moves the drone's own average by 10 % (the band: 20 %), so one soft note
                            * moves it less than 1 dB */
#define GLIDE_S 1.5f       /* the drone follows with this time constant, as the band (12 % a sixteenth at 90 BPM) */
#define DB_TO_LN 0.11512925f
#define DROPS 4            /* resonators for drops and pops */
#define STRINGS 4
#define HOT static inline __attribute__((always_inline)) /* called on every sample: no call, state stays in registers */

enum { TANPURA, SHRUTI, PAD, OVERTONE, DRIPS, WATERFALL, FIRE, NIGHT };

/* A slow random curve: a new random target every `period` samples, followed smoothly. */
struct slow {
    float v, target, lo, hi, k;
    int left, period;
};

/* An oscillator: a 32-bit phase that wraps by itself (no float compare per sample: on the M7 each one stalls the
 * FPU, test 2), its step, and 1 / step for the PolyBLEP corrections. */
struct osc {
    uint32_t ph, inc;
    float inv;
};

/* A tanpura string: a saw through a resonant low-pass whose cutoff falls after each pluck (the buzz of the flat
 * bridge), under an envelope that rises in about 4 ms and decays. */
struct string {
    struct osc o;
    float hz, env, peak, decay, sweep, f, low, band;
};

struct slot {
    int kind;
    float gain, target, step, lvl; /* lvl: the drone level from how loud you play, 1 for the natural sounds */
    uint32_t rng;
    float lp, low, band, brown, lpb, hp_x;
    float c1, c2, c3;
    struct slow s1, s2;
    struct mode drop[DROPS];
    int next_drop, wait, drops_left; /* drops_left: samples until all drop resonators are silent */
    float osc_x, osc_y, osc_w, osc_rise, osc_decay; /* drips: a pure sine (coupled form) that rises and fades */
    int osc_left, osc_rise_left;
    float crackle; /* fireside: the level of the crackle that sounds */
    int crackle_left;
    int cricket_t[2], cricket_len[2]; /* night: position in the chirp cycle and its length */
    float cricket_env[2];
    int root, next, ticks; /* the drones: MIDI root; tanpura: next string; overtone: control steps to a new target */
    float hz, wave, wave_inc, press, harm, harm_target, unit;
    float lv[8];
    struct osc o[8];
    struct string str[STRINGS];
};

/* The balance of the 8 sounds. The drones equal by ear (A-weighted, PRD 0019): rms about 0.022 at full level (near the
 * bass, 0.022 to 0.036), the soft pad 0.028 (its tones are low); about 8 dB less when you play soft. The natural
 * sounds at about 0.009, the crickets a bit lower, high chirps sound loud. */
static const float balance[AMBIENCES] = {0.117f, 0.083f, 0.118f, 0.29f, 4.0f, 0.33f, 0.34f, 5.0f};

static float rate, w_per_hz; /* w_per_hz = 2 pi / rate: no division per sample */
static float attack, glide;
static struct slot slots[2];
static int cur, root_seen, rest;
static uint32_t ticks;
static float hard, played;
static volatile float hard_target;
static volatile int request = -2; /* -2 none, -1 stop, 0..7 play */
static volatile int root_want = BASS_LOW;

HOT float noise(struct slot *s)
{
    return m_noise_from(&s->rng);
}

static float uniform(struct slot *s, float lo, float hi) /* lo..hi */
{
    return lo + (hi - lo) * (0.5f + 0.5f * noise(s));
}

static float coef(float hz) /* one-pole low-pass coefficient; fine below 7 kHz */
{
    return 1 - m_exp(-2 * PI * hz / rate);
}

static void slow_set(struct slow *w, float lo, float hi, float period_s)
{
    w->lo = lo;
    w->hi = hi;
    w->period = (int)(period_s * rate);
    w->k = 3.0f / (float)w->period;
    w->v = w->target = (lo + hi) / 2;
    w->left = 1;
}

HOT float slow_tick(struct slot *s, struct slow *w)
{
    if (--w->left <= 0) {
        w->left = w->period;
        w->target = uniform(s, w->lo, w->hi);
    }
    w->v += (w->target - w->v) * w->k;
    return w->v;
}

#define TURN 4294967296.0f /* one cycle of the phase */

static void osc_set(struct osc *o, float hz)
{
    o->inc = (uint32_t)(hz / rate * TURN);
    o->inv = 1 / (float)o->inc;
}

HOT uint32_t advance(struct osc *o)
{
    return o->ph += o->inc;
}

HOT float bipolar(uint32_t ph) /* the phase as -1..1 */
{
    return (float)(int32_t)(ph - 0x80000000u) * (1.0f / 2147483648.0f);
}

HOT float blep(uint32_t ph, const struct osc *o) /* PolyBLEP: rounds off a jump at phase 0, so the waves do not alias */
{
    if (ph < o->inc) {
        float t = (float)ph * o->inv;
        return t + t - t * t - 1;
    }
    if (ph > 0u - o->inc) {
        float t = -(float)(0u - ph) * o->inv;
        return t * t + t + t + 1;
    }
    return 0;
}

HOT float saw(struct osc *o)
{
    uint32_t p = advance(o);
    return bipolar(p) - blep(p, o);
}

HOT float reed(struct osc *o, float duty) /* a pulse wave without its DC; duty is a constant */
{
    uint32_t p = advance(o), d = (uint32_t)(duty * TURN);
    return (p < d ? 2.0f : 0.0f) - 2 * duty + blep(p, o) - blep(p - d, o);
}

HOT float sine(struct osc *o) /* a parabola, refined: harmonics below -50 dB */
{
    float x = bipolar(advance(o)), y = 4 * x * (1 - __builtin_fabsf(x));
    return y + 0.225f * y * (__builtin_fabsf(y) - 1);
}

/* An impulse into the next drop resonator: hz, decay in ms, level. */
static void drop(struct slot *s, float hz, float ms, float amp)
{
    struct mode *m = &s->drop[s->next_drop];
    s->next_drop = (s->next_drop + 1) % DROPS;
    mode_set(m, hz, ms, 1, rate);
    m->y1 += amp * m->g; /* the state after one unit impulse, scaled */
    int left = (int)(9.2f * ms * rate / 1000); /* -80 dB */
    s->drops_left = left > s->drops_left ? left : s->drops_left;
}

HOT float drops(struct slot *s)
{
    if (s->drops_left == 0)
        return 0;
    float y = 0;
    for (int i = 0; i < DROPS; i++)
        y += mode_tick(&s->drop[i], 0);
    if (--s->drops_left == 0)
        for (int i = 0; i < DROPS; i++)
            s->drop[i].y1 = s->drop[i].y2 = 0;
    return y;
}

HOT float bandpass(float *low, float *band, float x, float hz, float damping)
{
    float f = hz * w_per_hz;
    *low += f * *band;
    *band += f * (x - *low - damping * *band);
    return *band;
}

static int fold(int midi) /* the range of the bass: D2..C#3 */
{
    return BASS_LOW + (midi - BASS_LOW + 120) % 12;
}

/* The level, the brightness and the slow movement of a drone, once per control step. hard: 0 soft .. 1 hard. */
static void drone_control(struct slot *s)
{
    float h = hard, bright = 0.25f + 0.75f * h;
    s->lvl = m_exp(-FOLLOW_DB * DB_TO_LN * (1 - h));
    switch (s->kind) {
    case TANPURA:
        for (int i = 0; i < STRINGS; i++) {
            struct string *t = &s->str[i];
            t->sweep *= s->c1;
            float f = t->hz * (1.5f + t->sweep * bright) * w_per_hz;
            t->f = f < 0.9f ? f : 0.9f;
        }
        s->c2 = 0.1f + 0.7f * bright; /* a dark buzz rings on the strong low harmonics: less of it */
        break;
    case SHRUTI: { /* the bellows: a swell every 6-8 s, a dip as they turn; more air is louder and brighter */
        s->wave += s->wave_inc;
        if (s->wave >= 1) {
            s->wave -= 1;
            s->wave_inc = CONTROL / (uniform(s, 6, 8) * rate);
        }
        float d = 1 - m_sin(PI * s->wave);
        s->press = 1 - 0.4f * d * d;
        s->c1 = (300 + (500 + 1300 * h) * s->press) * w_per_hz;
        break;
    }
    case PAD: /* soft: the twelfth and the double octave lower */
        s->lv[6] = 0.6f * bright;
        s->lv[7] = 0.5f * bright;
        break;
    default: /* OVERTONE: a narrow filter glides from one harmonic to another, the higher ones when you play hard */
        if (--s->ticks <= 0) {
            int hi = 7 + (int)(6 * h), k = 5 + (int)uniform(s, 0, (float)(hi - 5) + 0.99f);
            s->harm_target = (float)(k == (int)s->harm_target ? (k < hi ? k + 1 : 5) : k);
            s->ticks = (int)(uniform(s, 2.5f, 5.0f) * rate / CONTROL);
        }
        s->harm += (s->harm_target - s->harm) * s->c2;
        s->c1 = s->harm * s->hz * w_per_hz;
        s->c3 = coef(150 + 350 * h);
    }
}

/* The tanpura cycle: fifth, root, root, the low root, every 4-5 s, a longer rest after the low root. */
static void pluck(struct slot *s)
{
    static const float share[STRINGS] = {1.0f, 1.0f, 1.0f, 1.4f};
    if (s->next == 0)
        s->unit = uniform(s, 4.0f, 5.0f) / 4.4f * rate;
    struct string *t = &s->str[s->next];
    t->peak = uniform(s, 0.8f, 1.0f);
    t->sweep = 24;
    s->wait = (int)(s->unit * share[s->next] * uniform(s, 0.95f, 1.05f));
    s->next = (s->next + 1) % STRINGS;
}

NOT_PER_SAMPLE static void start(struct slot *s, int kind, float fade_s) /* a new sound */
{
    float gain = s->gain;
    *s = (struct slot){0};
    s->kind = kind;
    s->gain = gain;
    s->target = 1;
    s->step = 1 / (fade_s * rate);
    s->lvl = 1;
    s->rng = 0x9E3779B9u * (uint32_t)(kind + 1) + 0x7F4A7C15u;
    s->root = fold(root_want);
    s->hz = m_midi_hz(s->root);
    float fifth = m_midi_hz(s->root + 7), octave = m_midi_hz(s->root + 12);
    for (int i = 0; i < DROPS; i++)
        mode_set(&s->drop[i], 1000, 1, 0, rate);
    switch (kind) {
    case TANPURA: {
        const float hz[STRINGS] = {fifth, octave, octave + 0.12f, s->hz}; /* the second root a hair sharp: it beats */
        for (int i = 0; i < STRINGS; i++) {
            osc_set(&s->str[i].o, hz[i]);
            s->str[i].o.ph = (uint32_t)i << 30;
            s->str[i].hz = hz[i];
            s->str[i].decay = m_decay(i == 3 ? 5000 : 3500, rate);
        }
        s->c1 = m_exp(-CONTROL / (1.2f * rate)); /* the buzz falls in about 1.2 s */
        s->wait = (int)(0.05f * rate);
        break;
    }
    case SHRUTI:
        osc_set(&s->o[0], s->hz);
        osc_set(&s->o[1], fifth);
        osc_set(&s->o[2], octave);
        s->wave_inc = CONTROL / (7 * rate);
        slow_set(&s->s1, 0.93f, 1.0f, 1.3f);
        break;
    case PAD: { /* each tone with a quieter twin a fraction of a hertz off: it beats every 3-6 s */
        const float hz[8] = {s->hz, s->hz + 0.23f, fifth, fifth + 0.17f, octave, octave - 0.29f, 3 * s->hz,
                             4 * s->hz};
        for (int i = 0; i < 8; i++)
            osc_set(&s->o[i], hz[i]);
        s->lv[0] = 0.6f; /* PRD 0019: the upper tones strong, so the ear hears the low pad as loud as the others */
        s->lv[1] = 0.3f;
        s->lv[2] = 0.6f;
        s->lv[3] = 0.3f;
        s->lv[4] = 0.8f;
        s->lv[5] = 0.4f;
        break;
    }
    case OVERTONE:
        osc_set(&s->o[0], s->hz);
        osc_set(&s->o[1], fifth);
        s->harm = s->harm_target = 6;
        s->ticks = 1;
        s->c2 = 1 - m_exp(-CONTROL / (0.35f * rate));
        break;
    case DRIPS:
        slow_set(&s->s1, 150, 250, 3.0f);
        s->osc_decay = m_decay(12, rate);
        s->wait = (int)(0.8f * rate);
        break;
    case WATERFALL:
        s->c1 = coef(2500);
        s->c2 = coef(1500);
        slow_set(&s->s1, 0.75f, 1.0f, 4.0f);
        break;
    case FIRE:
        s->c1 = coef(300);
        s->c2 = coef(2000);
        s->c3 = coef(400);
        slow_set(&s->s1, 0.7f, 1.0f, 1.5f);
        slow_set(&s->s2, 0.4f, 1.0f, 0.4f);
        break;
    case NIGHT:
        slow_set(&s->s1, 300, 500, 2.0f);
        osc_set(&s->o[0], 4400); /* the two crickets */
        osc_set(&s->o[1], 4900);
        s->next = (int)(0.025f * rate); /* a pulse, and its sounding part */
        s->ticks = (int)(0.012f * rate);
        for (int i = 0; i < 2; i++)
            s->cricket_len[i] = (int)(uniform(s, 0.5f, 0.7f) * rate);
        s->cricket_t[1] = s->cricket_len[1] / 3; /* the two crickets out of step */
        break;
    }
    if (kind < AMBIENCE_DRONES)
        drone_control(s);
}

static float tanpura(struct slot *s)
{
    if (--s->wait <= 0)
        pluck(s);
    float y = 0, buzz = s->c2;
    for (int i = 0; i < STRINGS; i++) {
        struct string *t = &s->str[i];
        float x = saw(&t->o);
        t->low += t->f * t->band;
        t->band += t->f * (x - t->low - 0.5f * t->band);
        t->env += (t->peak - t->env) * attack;
        t->peak *= t->decay;
        y += t->env * (t->low + buzz * t->band);
    }
    return y;
}

/* Three reeds (root, fifth, octave) through a soft low-pass that opens with the bellows. */
static float shruti(struct slot *s)
{
    float x = reed(&s->o[0], 0.3f) + 0.75f * reed(&s->o[1], 0.36f) + 0.5f * reed(&s->o[2], 0.26f);
    s->low += s->c1 * s->band;
    s->band += s->c1 * (x - s->low - 1.1f * s->band);
    return s->low * (0.45f + 0.55f * s->press) * slow_tick(s, &s->s1);
}

static float pad(struct slot *s)
{
    float y = 0;
    for (int i = 0; i < 8; i++)
        y += s->lv[i] * sine(&s->o[i]);
    return y;
}

/* A low saw: its dark body, and one harmonic at a time sung out by a narrow band-pass; the fifth very quiet. */
static float overtone(struct slot *s)
{
    float x = saw(&s->o[0]);
    s->lp += s->c3 * (x - s->lp);
    s->low += s->c1 * s->band;
    s->band += s->c1 * (x - s->low - 0.05f * s->band);
    return 0.6f * s->lp + 0.08f * s->band + 0.1f * sine(&s->o[1]);
}

/* Water drops (Frederik: the brook was not recognizable; drops with a cave echo sounded artificial). A drop falls
 * every 1.5-5 s, now and then two close together; it is a tiny noise click (the drop hits the water) and a pure sine
 * that rises an octave in about 12 ms while it fades. No echo. */
static float drips(struct slot *s)
{
    float w = noise(s);
    float air = bandpass(&s->low, &s->band, w, slow_tick(s, &s->s1), 0.5f);
    if (--s->wait <= 0) {
        int close = noise(s) > 0.7f;
        s->wait = (int)((close ? uniform(s, 0.12f, 0.3f) : uniform(s, 1.5f, 5.0f)) * rate);
        float amp = uniform(s, 0.4f, 1.0f);
        s->osc_x = 0;
        s->osc_y = amp;
        s->osc_w = 2 * PI * uniform(s, 700, 1600) / rate;
        s->osc_rise = 1 + 0.6931f / (0.012f * rate); /* about one octave in 12 ms */
        s->osc_left = (int)(0.06f * rate);
        s->osc_rise_left = (int)(0.012f * rate); /* it rises an octave, then holds */
        s->crackle = 0.3f * amp;
        s->crackle_left = (int)(0.001f * rate);
    }
    float drop = 0;
    if (s->osc_left > 0) {
        s->osc_left--;
        s->osc_x -= s->osc_w * s->osc_y;
        s->osc_y += s->osc_w * s->osc_x;
        s->osc_x *= s->osc_decay;
        s->osc_y *= s->osc_decay;
        if (s->osc_rise_left > 0) {
            s->osc_rise_left--;
            s->osc_w *= s->osc_rise;
        }
        drop = s->osc_y;
    }
    float click = 0;
    if (s->crackle_left > 0) {
        s->crackle_left--;
        click = s->crackle * w;
    }
    return 0.05f * (drop + click) + 0.01f * air;
}

static float waterfall(struct slot *s)
{
    float w = noise(s);
    s->brown = 0.995f * s->brown + 0.05f * w;
    s->lp += s->c1 * (s->brown - s->lp);
    s->lpb += s->c2 * (w - s->lpb);
    return (0.45f * s->lp + 0.12f * s->lpb) * slow_tick(s, &s->s1);
}

static float fire(struct slot *s)
{
    float w = noise(s);
    s->brown = 0.995f * s->brown + 0.05f * w;
    s->lp += s->c1 * (s->brown - s->lp); /* the low rumble of the fire */
    s->low += s->c2 * (w - s->low);
    s->lpb += s->c3 * (w - s->lpb);
    float flame = (s->low - s->lpb) * slow_tick(s, &s->s2);
    if (--s->wait <= 0) { /* crackles, about 6 a second; now and then a pop of the wood */
        s->wait = (int)uniform(s, 0.02f * rate, 0.3f * rate);
        s->crackle = uniform(s, 0.2f, 1.0f);
        s->crackle_left = (int)uniform(s, 20, 120);
        if (noise(s) > 0.6f)
            drop(s, uniform(s, 150, 400), 15, uniform(s, 0.5f, 1.0f));
    }
    float hp = w - s->hp_x;
    s->hp_x = w;
    float crack = 0;
    if (s->crackle_left > 0) {
        s->crackle_left--;
        crack = s->crackle * hp;
        s->crackle *= 0.97f;
    }
    return 0.5f * s->lp * slow_tick(s, &s->s1) + 0.05f * flame + 0.12f * crack + 0.08f * drops(s);
}

/* Two crickets: a chirp of 3 pulses (12 ms on, 13 ms off) every 0.5-0.7 s, on 4.4 and 4.9 kHz. */
static float night(struct slot *s)
{
    float w = noise(s);
    float air = bandpass(&s->low, &s->band, w, slow_tick(s, &s->s1), 0.6f);
    float c = 0;
    static const float level[2] = {1.0f, 0.7f};
    for (int i = 0; i < 2; i++) {
        int t = s->cricket_t[i]++, pulse = s->next;
        if (s->cricket_t[i] >= s->cricket_len[i]) {
            s->cricket_t[i] = 0;
            s->cricket_len[i] = (int)(uniform(s, 0.5f, 0.7f) * rate);
        }
        float gate = t < 3 * pulse && t % pulse < s->ticks ? 1.0f : 0.0f;
        s->cricket_env[i] += (gate - s->cricket_env[i]) * 0.01f; /* 2 ms edges: no clicks */
        float x = bipolar(advance(&s->o[i]));
        c += level[i] * s->cricket_env[i] * 4 * x * (1 - __builtin_fabsf(x));
    }
    return 0.03f * air + 0.02f * c;
}

NOT_PER_SAMPLE void ambience_init(float sample_rate)
{
    rate = sample_rate;
    w_per_hz = 2 * PI / rate;
    attack = 1 - m_exp(-1 / (0.004f * rate));
    glide = 1 - m_exp(-CONTROL / (GLIDE_S * rate));
    slots[0] = slots[1] = (struct slot){0};
    cur = 0;
    ticks = 0;
    rest = 0;
    root_seen = root_want;
    played = 0.75f; /* the first start: full level, as the band */
    hard = hard_target = 1;
    request = -2;
}

void ambience_play(int k)
{
    request = k;
}

void ambience_stop(void)
{
    request = -1;
}

void ambience_root(int ding_midi)
{
    root_want = ding_midi;
}

/* PRD 0008 F4: the rolling average of the band (soft 0.15 and below, hard 0.75 and above), but slower. */
void ambience_follow(float strength)
{
    played += (strength - played) * FOLLOW_NOTE;
    float x = (played - 0.15f) / 0.6f;
    hard_target = x > 1 ? 1 : x < 0 ? 0 : x;
}

static void cross(int kind, float fade_s)
{
    slots[cur].target = 0;
    slots[cur].step = 1 / (fade_s * rate);
    cur ^= 1;
    start(&slots[cur], kind, fade_s);
}

static void apply(int r)
{
    struct slot *c = &slots[cur];
    if (r < 0) {
        for (int i = 0; i < 2; i++) {
            slots[i].target = 0;
            slots[i].step = 1 / (FADE_S * rate);
        }
        return;
    }
    if (c->target > 0 && c->kind == r)
        return;
    if (c->gain == 0 && c->target == 0) { /* nothing plays here: start in this slot */
        start(c, r, FADE_S);
        return;
    }
    cross(r, FADE_S);
}

static int silent(const struct slot *s)
{
    return s->gain == 0 && s->target == 0;
}

int ambience_playing(void)
{
    int a = silent(&slots[0]) ? -1 : slots[0].kind, b = silent(&slots[1]) ? -1 : slots[1].kind;
    return a < 0 ? b : b < 0 ? a : AMBIENCES;
}

/* Every CONTROL samples, counted from the start, so the block size does not change the sound. */
static void control(void)
{
    hard += (hard_target - hard) * glide;
    int want = root_want;
    if (want != root_seen) {
        root_seen = want;
        rest = 0;
    } else if (rest < (int)(ROOT_REST_S * rate)) {
        rest += CONTROL;
    }
    struct slot *c = &slots[cur];
    if (rest >= (int)(ROOT_REST_S * rate) && c->kind < AMBIENCE_DRONES && c->target > 0 && c->root != fold(want) &&
        silent(&slots[cur ^ 1]))
        cross(c->kind, ROOT_FADE_S);
    for (int i = 0; i < 2; i++)
        if (slots[i].kind < AMBIENCE_DRONES && !silent(&slots[i]))
            drone_control(&slots[i]);
}

/* One loop per sound, chosen once per control step. out is restrict: the slot state does not live there, so a store
 * to out does not force a reload of the state (the cause of the high load in M2 and M7). The fade moves the gain by
 * d and holds it in lo..hi, so it stops at the target: vmaxnm and vminnm, no compare (test 2). */
#define RUN(fn)                                                                                                      \
    for (int j = 0; j < m; j++) {                                                                                    \
        float y = fn(s);                                                                                             \
        gain = __builtin_fminf(__builtin_fmaxf(gain + d, lo), hi);                                                   \
        out[j] += level * gain * gain * y; /* squared: a fade that sounds even */                                   \
    }                                                                                                                \
    break

void ambience_render(float *restrict out, int n)
{
    int r = request;
    if (r != -2) {
        request = -2;
        apply(r);
    }
    while (n > 0) {
        if (ticks % CONTROL == 0)
            control();
        int m = CONTROL - (int)(ticks % CONTROL);
        m = m < n ? m : n;
        for (int i = 0; i < 2; i++) {
            struct slot *s = &slots[i];
            if (silent(s))
                continue;
            float gain = s->gain, target = s->target, level = GAIN * balance[s->kind] * s->lvl;
            float d = gain < target ? s->step : gain > target ? -s->step : 0;
            float lo = d > 0 ? 0 : target, hi = d > 0 ? target : 1;
            switch (s->kind) {
            case TANPURA: RUN(tanpura);
            case SHRUTI: RUN(shruti);
            case PAD: RUN(pad);
            case OVERTONE: RUN(overtone);
            case DRIPS: RUN(drips);
            case WATERFALL: RUN(waterfall);
            case FIRE: RUN(fire);
            default: RUN(night);
            }
            s->gain = gain;
        }
        out += m;
        n -= m;
        ticks += (uint32_t)m;
    }
}
