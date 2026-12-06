#include "modal.h"

uint32_t m_rng = 0x12345678u;

/* No libm on the target: these run only when coefficients are set, not per sample. */
float m_exp(float x)
{
    float y = x / 16.0f;
    float e = 1.0f + y * (1.0f + y * (0.5f + y * (1.0f / 6.0f + y * (1.0f / 24.0f))));
    for (int i = 0; i < 4; i++)
        e *= e;
    return e;
}

float m_sin(float x)
{
    if (x > PI / 2)
        x = PI - x;
    float x2 = x * x;
    return x * (1 - x2 / 6 * (1 - x2 / 20 * (1 - x2 / 42 * (1 - x2 / 72))));
}

float m_cos(float x)
{
    float s = 1.0f;
    if (x > PI / 2) {
        x = PI - x;
        s = -1.0f;
    }
    float x2 = x * x;
    return s * (1 - x2 / 2 * (1 - x2 / 12 * (1 - x2 / 30 * (1 - x2 / 56 * (1 - x2 / 90)))));
}

float m_decay(float ms, float rate)
{
    return m_exp(-1000.0f / (ms * rate));
}

void mode_set(struct mode *m, float hz, float ms, float amp, float rate)
{
    float w = 2 * PI * hz / rate;
    m->c = m_cos(w);
    m->g = amp * m_sin(w);
    mode_decay(m, ms, rate);
}

void mode_decay(struct mode *m, float ms, float rate)
{
    float r = m_decay(ms, rate);
    m->a1 = 2 * r * m->c;
    m->a2 = r * r;
}

void pulse_set(struct pulse *p, float ms, float rate)
{
    p->len = (int)(ms * rate / 1000.0f) + 1;
    p->c = m_cos(PI / (float)p->len);
    p->s = m_sin(PI / (float)p->len);
    p->imp = PI / (2.0f * (float)p->len);
    p->left = 0;
}

float m_midi_hz(int midi)
{
    static const float semitone[12] = {1.0f,        1.05946309f, 1.12246205f, 1.18920712f,
                                       1.25992105f, 1.33483985f, 1.41421356f, 1.49830708f,
                                       1.58740105f, 1.68179283f, 1.78179744f, 1.88774863f};
    int d = midi - 69 + 120;
    float f = 440.0f * semitone[d % 12];
    for (int o = d / 12; o < 10; o++)
        f *= 0.5f;
    for (int o = 10; o < d / 12; o++)
        f *= 2.0f;
    return f;
}
