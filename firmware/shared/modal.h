/* Parts of the modal synths (drums, handpan): decaying resonators, a half-sine mallet pulse, noise, and float math
 * without libm. Portable C: it also builds on the host. */
#pragma once
#include <stdint.h>

#define PI 3.14159265f

/* ADR 0009, PRD 0018: a function in an audio file that does not run per sample or per strike (start-up, a new sound,
 * the main loop) is built for size; the per-sample code stays -O2. Clang (the host builds) has no optimize. */
#if defined(__GNUC__) && !defined(__clang__)
#define NOT_PER_SAMPLE __attribute__((noinline, optimize("Os")))
#else
#define NOT_PER_SAMPLE
#endif

float m_exp(float x); /* x in [-1, 0] */
float m_sin(float x); /* x in [0, PI] */
float m_cos(float x); /* x in [0, PI] */
float m_decay(float ms, float rate); /* per-sample factor for a time constant of ms */
float m_midi_hz(int midi);           /* equal temperament, A4 = 440 Hz */

static inline float m_sqrt(float x)
{
#ifdef __arm__
    float r;
    __asm("vsqrt.f32 %0, %1" : "=t"(r) : "t"(x)); /* __builtin_sqrtf calls libm sqrtf for errno */
    return r;
#else
    return __builtin_sqrtf(x);
#endif
}

/* atan2 in degrees, -180..180, within 0.1 degree: the polynomial atan approximation on [-1, 1], then the octant. */
static inline float m_atan2_deg(float y, float x)
{
    float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
    if (ax == 0 && ay == 0)
        return 0;
    float t = ax > ay ? ay / ax : ax / ay;
    float r = t * (0.7853982f + (1 - t) * (0.2447f + 0.0663f * t));
    if (ay > ax)
        r = PI / 2 - r;
    if (x < 0)
        r = PI - r;
    r *= 57.29578f;
    return y < 0 ? -r : r;
}

extern uint32_t m_rng;

static inline float m_noise_from(uint32_t *rng) /* xorshift32 on its own state */
{
    *rng ^= *rng << 13;
    *rng ^= *rng >> 17;
    *rng ^= *rng << 5;
    return (float)(int32_t)*rng * (1.0f / 2147483648.0f);
}

static inline float m_noise(void)
{
    return m_noise_from(&m_rng);
}

/* A two-pole resonator. An impulse of area 1 rings with amplitude amp at any frequency. */
struct mode {
    float a1, a2, g, c, y1, y2;
};

void mode_set(struct mode *m, float hz, float ms, float amp, float rate);
void mode_decay(struct mode *m, float ms, float rate); /* a new decay; the ringing goes on without a jump */

static inline float mode_tick(struct mode *m, float e)
{
    float y = m->g * e + m->a1 * m->y1 - m->a2 * m->y2;
    m->y2 = m->y1;
    m->y1 = y;
    return y;
}

/* A half-sine pulse of area 1; its width sets the hardness of the strike. */
struct pulse {
    int len, left;
    float c, s, x, y, imp;
};

void pulse_set(struct pulse *p, float ms, float rate);

static inline void pulse_start(struct pulse *p)
{
    p->left = p->len;
    p->x = 1;
    p->y = 0;
}

static inline float pulse_tick(struct pulse *p)
{
    if (p->left == 0)
        return 0;
    float x = p->x * p->c - p->y * p->s; /* rotation: (x, y) = (cos, sin) of the pulse phase */
    p->y = p->y * p->c + p->x * p->s;
    p->x = x;
    p->left--;
    return p->imp * p->y;
}
