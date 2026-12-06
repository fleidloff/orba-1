#include "chip.h"

#define BLOCK 64          /* the pitch moves once per block of the voice's own samples: any render size, same sound */
#define SMOOTH 0.02f      /* the level follows a volume step within about 1 ms (50 samples): a step does not click */
#define TAIL 256          /* samples after the last step until the voice is silent */
#define PHASE 4294967296.0f /* 2^32: one period of the phase */
#define PRESS_MS 30.0f    /* looper PRD 0014: the time constant of a change of the press */

float chip_pitch = 1.0f, chip_dip = 1.0f;

/* Looper PRD 0007: volume step v at 3 dB a step (15 = 0 dB). */
static const float expo[16] = {0,       0.0079f, 0.0112f, 0.0158f, 0.0224f, 0.0316f, 0.0447f, 0.0631f,
                               0.0891f, 0.1259f, 0.1778f, 0.2512f, 0.3548f, 0.5012f, 0.7079f, 1.0f};

static inline float level(const struct chip_voice *v)
{
    return v->curve ? expo[v->vol] : (float)v->vol * (1.0f / 15.0f);
}

/* The 4-bit triangle: 0..15 up, 15..0 down, as 2v - 15. */
static const int8_t wave[32] = {-15, -13, -11, -9, -7, -5, -3, -1, 1,  3,  5,  7,  9,  11,  13,  15,
                                15,  13,  11,  9,  7,  5,  3,  1,  -1, -3, -5, -7, -9, -11, -13, -15};

static uint32_t inc_of(float f)
{
    return f >= PHASE ? 0xFFFFFFFFu : (uint32_t)f;
}

static int samples(float ms, float rate)
{
    int n = (int)(ms * rate / 1000.0f);
    return n > 0 ? n : 1;
}

/* The time constant of ms as the share left after each block: m_exp needs -1..0, so short ones fall at once. */
static float per_block(float ms, float rate)
{
    float n = ms * rate / 1000.0f;
    return n > BLOCK ? m_exp(-(float)BLOCK / n) : 0;
}

void chip_start(struct chip_voice *v, const struct chip_note *n, float rate)
{
    int hold = (int)(n->hold_ms * rate / 1000.0f), was_modal = v->kind == CHIP_MODAL;
    v->kind = n->kind;
    v->duty = v->base_duty = (uint32_t)(n->duty * PHASE);
    v->f = n->hz / rate * PHASE;
    v->to = n->to_hz > 0 ? n->to_hz / rate * PHASE : v->f;
    v->k = per_block(n->glide_ms, rate);
    v->inc = inc_of(v->f);
    v->ratio = n->ratio;
    v->inc2 = inc_of(v->f * n->ratio);
    v->mix = n->index;
    v->idx = n->index;
    v->idx_k = n->index_ms > 0 ? per_block(n->index_ms, rate) : 1;
    v->wait = 0;
    v->gate = 1;
    v->arp_n = 0;
    v->next = hold > 0 ? hold : BLOCK;
    v->vib = n->vib;
    v->pwm = n->pwm;
    v->vib_wait = (int)(n->vib_ms * rate / 1000.0f) / BLOCK;
    v->lfo = 0;
    v->lfo_inc = (uint32_t)(n->lfo_hz * (float)BLOCK / rate * PHASE);
    v->down = samples(n->step_ms, rate);
    v->rel = samples(n->rel_ms > 0 ? n->rel_ms : n->step_ms, rate);
    v->top = n->vol;
    v->hold = n->sus < n->vol ? n->sus : n->vol;
    v->rising = n->rise_ms > 0 && n->vol > 1;
    v->vol = v->rising ? 1 : n->vol;
    v->step = v->step_left = v->rising ? samples(n->rise_ms, rate) : v->down;
    v->gain = n->gain;
    v->press = v->press_aim = 1;
    v->press_k = per_block(PRESS_MS, rate);
    v->curve = n->curve;
    v->steady = n->steady;
    v->aim = n->gain * level(v);
    v->tail = TAIL;
    if (v->lfsr == 0)
        v->lfsr = 1;
    v->soft = n->kind >= CHIP_SINE || n->tone > 0 || n->trem > 0 || n->breath > 0 || n->curve;
    v->lp_c = n->tone > 0 ? 1.0f - m_exp(-2 * PI * n->tone / rate) : 0;
    v->trem = n->trem;
    v->tm = 1;
    v->breath = n->breath;
    if (v->kind == CHIP_MODAL) {
        /* The resonators ring on at the same pitch: a note struck again does not click. At another pitch the ring
         * stops: retuned, it would add to or cancel the new strike by chance (looper PRD 0013, -39 to -21 dB). */
        int same = was_modal;
        for (int i = 0; i < 3; i++) {
            float hz = n->hz * n->modes->ratio[i];
            same &= v->mw[i] == 2 * PI * hz / rate;
            v->mw[i] = 2 * PI * hz / rate;
            if (hz > 0 && hz * chip_pitch < 0.45f * rate)
                mode_set(&v->m[i], hz * chip_pitch, n->modes->ms[i], n->modes->amp[i], rate);
            else
                v->m[i].g = v->m[i].a1 = v->m[i].a2 = 0;
        }
        for (int i = 0; same == 0 && i < 3; i++)
            v->m[i].y1 = v->m[i].y2 = 0;
        v->tuned = chip_pitch;
        pulse_set(&v->mallet, n->modes->mallet_ms, rate);
        pulse_start(&v->mallet);
    }
    /* phase and amp go on: a voice struck again while it sounds does not click */
}

static void restrike(struct chip_voice *v)
{
    v->f = v->to = v->arp[v->arp_i];
    v->inc = inc_of(v->f);
    v->inc2 = inc_of(v->f * v->ratio);
    if (!v->gate)
        return;
    v->vol = v->top;
    v->rising = 0;
    v->step = v->step_left = v->down;
    v->aim = v->gain * v->press * level(v);
}

void chip_arp(struct chip_voice *v, const float *hz, int n, int len, float rate)
{
    v->arp_n = n < CHIP_ARP ? n : CHIP_ARP;
    if (!n)
        return;
    for (int i = 0; i < v->arp_n; i++)
        v->arp[i] = hz[i] / rate * PHASE;
    v->arp_len = len > 1 ? len : 1;
    if (v->arp_i >= v->arp_n || v->arp_left <= 0) {
        v->arp_i = 0;
        v->arp_left = v->arp_len;
        restrike(v);
    }
}

void chip_release(struct chip_voice *v)
{
    v->gate = 0;
    v->hold = 0;
    v->rising = 0;
    v->step = v->rel;
    if (v->step_left > v->step)
        v->step_left = v->step;
}

void chip_press(struct chip_voice *v, float gain)
{
    v->press_aim = gain;
}

void chip_stop(struct chip_voice *v, float rate)
{
    chip_release(v);
    v->step = v->step_left = samples(20.0f / 15.0f, rate);
}

/* PolyBLEP: the rounded edge of a jump from -1 to +1 at phase 0, t in periods of the phase step; 0 away from it. */
static inline float blep(uint32_t ph, uint32_t inc)
{
    if (ph < inc) {
        float t = (float)ph / (float)inc;
        return t + t - t * t - 1;
    }
    if (0u - ph < inc) {
        float t = -(float)(0u - ph) / (float)inc;
        return t * t + t + t + 1;
    }
    return 0;
}

/* sin(2 pi p / 2^32): a parabola with one correction, within 0.1 %. No float compares: on the M7 each costs a vmrs
 * and a branch (looper PRD 0007, test 2). */
static inline float sine(uint32_t p)
{
    float x = (float)(int32_t)(p - 0x80000000u) * (1.0f / 2147483648.0f);
    float y = 4 * x * (1 - __builtin_fabsf(x));
    return -(0.775f * y + 0.225f * y * __builtin_fabsf(y));
}

/* 2-operator FM: the carrier's phase moved by idx (at most 0.5 periods) times the modulator. */
static inline float fm(uint32_t ph, uint32_t ph2, float idx)
{
    return sine(ph + 2u * (uint32_t)(int32_t)(idx * sine(ph2) * 2147483648.0f));
}

static inline float pulse(uint32_t ph, uint32_t inc, uint32_t duty)
{
    float dc = (float)duty * (2.0f / PHASE) - 1; /* the mean of the pulse */
    return (ph < duty ? 1.0f : -1.0f) - dc + blep(ph, inc) - blep(ph - duty, inc);
}

/* A triangle from the LFO phase, -1..1. */
static float tri(uint32_t ph)
{
    float t = (float)(ph >> 8) * (1.0f / 8388608.0f); /* 0..2 */
    return t < 1 ? 2 * t - 1 : 3 - 2 * t;
}

/* The resonators at the pitch factor: a new pitch, the same decay. */
static void retune(struct chip_voice *v)
{
    for (int i = 0; i < 3; i++) {
        struct mode *m = &v->m[i];
        float w = v->mw[i] * chip_pitch;
        if (m->g == 0 || w >= PI)
            continue;
        m->c = m_cos(w);
        m->a1 = 2 * m_sqrt(m->a2) * m->c;
    }
    v->tuned = chip_pitch;
}

/* Once per block: the glide, the vibrato, the tremolo, the pulse-width sweep and the pitch factor (the resonators:
 * render_soft). */
static void block(struct chip_voice *v)
{
    v->f = v->to + (v->f - v->to) * v->k;
    float f = v->f * (v->steady ? chip_dip : chip_pitch);
    if (v->vib_wait > 0) {
        v->vib_wait--;
    } else if (v->vib > 0 || v->pwm > 0 || v->trem > 0) {
        v->lfo += v->lfo_inc;
        float l = tri(v->lfo);
        f *= 1 + v->vib * l;
        v->tm = 1 + v->trem * l;
        if (v->pwm > 0)
            v->duty = v->base_duty + (uint32_t)(int32_t)(v->pwm * l * PHASE);
    }
    v->inc = inc_of(f);
    v->inc2 = inc_of(f * v->ratio);
    v->idx *= v->idx_k;
    if (v->press != v->press_aim) {
        v->press = v->press_aim + (v->press - v->press_aim) * v->press_k;
        if (__builtin_fabsf(v->press - v->press_aim) < 0.002f)
            v->press = v->press_aim;
        v->aim = v->gain * v->press * level(v);
    }
    v->next = BLOCK;
}

/* Each sample: the arpeggio, the block, the volume steps. 0: the voice has ended. */
static inline __attribute__((always_inline)) int tick(struct chip_voice *v)
{
    if (v->arp_n && --v->arp_left <= 0) {
        v->arp_i = (v->arp_i + 1) % v->arp_n;
        v->arp_left = v->arp_len;
        restrike(v);
    }
    if (--v->next == 0)
        block(v);
    if (v->vol > 0) {
        if (--v->step_left == 0) {
            if (v->rising) {
                if (++v->vol >= v->top) {
                    v->rising = 0;
                    v->step = v->down;
                }
            } else if (v->vol > v->hold) {
                v->vol--;
            }
            v->aim = v->gain * v->press * level(v);
            v->step_left = v->step;
        }
    } else if (--v->tail == 0) {
        return 0;
    }
    return 1;
}

/* Looper PRD 0007: one lofi voice of a kind into buf, its amplitude included; kind and breath are constants after
 * inlining, so each kind gets its own loop. The resonators and the mallet stay in locals. Returns the samples done. */
static inline __attribute__((always_inline)) int soft_loop(struct chip_voice *v, float *buf, int n, int kind,
                                                           int breath)
{
    uint32_t ph = v->phase, ph2 = v->ph2;
    float amp = v->amp, br = v->breath;
    uint16_t lfsr = v->lfsr;
    struct mode m0 = v->m[0], m1 = v->m[1], m2 = v->m[2];
    struct pulse ml = v->mallet;
    int j = 0;
    for (; j < n; j++) {
        if (!tick(v)) {
            amp = 0;
            break;
        }
        uint32_t inc = v->inc;
        amp += (v->aim - amp) * SMOOTH;
        float y;
        if (kind == CHIP_SINE) {
            y = sine(ph);
        } else if (kind == CHIP_MODAL) {
            float e = pulse_tick(&ml);
            y = mode_tick(&m0, e) + mode_tick(&m1, e) + mode_tick(&m2, e);
        } else if (kind == CHIP_FM) {
            y = fm(ph, ph2, v->idx);
            ph2 += v->inc2;
        } else if (kind == CHIP_DUAL) {
            y = pulse(ph, inc, v->duty) + v->mix * pulse(ph2, v->inc2, 0x80000000u);
            ph2 += v->inc2;
        } else if (kind == CHIP_PULSE) {
            y = pulse(ph, inc, v->duty);
        } else if (kind == CHIP_NOISE) {
            if (ph + inc < ph) {
                unsigned b = (lfsr ^ lfsr >> 1) & 1u;
                lfsr = (uint16_t)(lfsr >> 1 | b << 14);
            }
            y = lfsr & 1u ? 1.0f : -1.0f;
        } else {
            y = (float)wave[ph >> 27] * (1.0f / 15.0f);
        }
        if (breath) {
            unsigned b = (lfsr ^ lfsr >> 1) & 1u;
            lfsr = (uint16_t)(lfsr >> 1 | b << 14);
            y += lfsr & 1u ? br : -br;
        }
        buf[j] = amp * y;
        ph += inc;
    }
    v->phase = ph;
    v->ph2 = ph2;
    v->amp = amp;
    v->lfsr = lfsr;
    if (kind == CHIP_MODAL) {
        v->m[0] = m0;
        v->m[1] = m1;
        v->m[2] = m2;
        v->mallet = ml;
    }
    return j;
}

/* The lofi voices: the kind's loop, then the low-pass and the tremolo. */
static void render_soft(struct chip_voice *v, float *out, int n)
{
    float buf[64];
    int done = 0, b = v->breath > 0;
    if (v->kind == CHIP_MODAL && v->tuned != chip_pitch)
        retune(v);
    while (done < n) {
        int k = n - done < 64 ? n - done : 64, m;
        switch (v->kind) {
        case CHIP_SINE:
            m = b ? soft_loop(v, buf, k, CHIP_SINE, 1) : soft_loop(v, buf, k, CHIP_SINE, 0);
            break;
        case CHIP_MODAL:
            m = soft_loop(v, buf, k, CHIP_MODAL, 0);
            break;
        case CHIP_FM:
            m = b ? soft_loop(v, buf, k, CHIP_FM, 1) : soft_loop(v, buf, k, CHIP_FM, 0);
            break;
        case CHIP_DUAL:
            m = soft_loop(v, buf, k, CHIP_DUAL, 0);
            break;
        case CHIP_PULSE:
            m = soft_loop(v, buf, k, CHIP_PULSE, 0);
            break;
        case CHIP_NOISE:
            m = soft_loop(v, buf, k, CHIP_NOISE, 0);
            break;
        default:
            m = soft_loop(v, buf, k, CHIP_WAVE, 0);
        }
        float lp = v->lp, c = v->lp_c, tm = v->tm;
        if (c > 0)
            for (int j = 0; j < m; j++) {
                lp += (buf[j] - lp) * c;
                buf[j] = lp;
            }
        v->lp = lp;
        for (int j = 0; j < m; j++)
            out[done + j] += tm * buf[j];
        if (m < k)
            return;
        done += k;
    }
}

void chip_render(struct chip_voice *v, float *out, int n)
{
    if (!chip_busy(v))
        return;
    if (v->wait > 0) {
        int w = v->wait < n ? v->wait : n;
        v->wait -= w;
        out += w;
        n -= w;
    }
    if (v->soft) {
        render_soft(v, out, n);
        return;
    }
    uint32_t ph = v->phase, ph2 = v->ph2;
    float amp = v->amp;
    uint16_t lfsr = v->lfsr;
    for (int j = 0; j < n; j++) {
        if (!tick(v)) {
            amp = 0;
            break;
        }
        uint32_t inc = v->inc, duty = v->duty;
        amp += (v->aim - amp) * SMOOTH;
        float y;
        if (v->kind == CHIP_PULSE) {
            y = pulse(ph, inc, duty);
        } else if (v->kind == CHIP_DUAL) {
            y = pulse(ph, inc, duty) + v->mix * pulse(ph2, v->inc2, 0x80000000u);
            ph2 += v->inc2;
        } else if (v->kind == CHIP_FM) {
            y = fm(ph, ph2, v->idx);
            ph2 += v->inc2;
        } else if (v->kind == CHIP_WAVE) {
            y = (float)wave[ph >> 27] * (1.0f / 15.0f);
        } else {
            if (ph + inc < ph) { /* the shift register steps once per period of its clock */
                unsigned b = (lfsr ^ lfsr >> 1) & 1u;
                lfsr = (uint16_t)(lfsr >> 1 | b << 14);
            }
            y = lfsr & 1u ? 1.0f : -1.0f;
        }
        out[j] += amp * y;
        ph += inc;
    }
    v->phase = ph;
    v->ph2 = ph2;
    v->amp = amp;
    v->lfsr = lfsr;
}
