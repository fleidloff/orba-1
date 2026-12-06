#include "rainstick.h"

#include "modal.h"

#define SMOOTH 0.0238f /* the angle filter: a time constant of 100 ms at 416 Hz */
#define BACK 85.0f     /* below: the grains run back to the bottom face (70 until PRD 0024) */
#define OVER 95.0f     /* above: they run to the pad face; between: the friction of the grains, nothing runs (110 until PRD 0024) */
#define EMPTY_S 4.0f   /* a full face empties in about this time upside down; all of it in 5 s (Frederik, test 1) */
#define SLOW 0.16f     /* the flow at the threshold, as a share of the flow upside down; it rises with d^2 (PRD 0024) */
#define HIT_SLOW 0.4f  /* the level of a grain at the threshold: it rolls a short way; rises with d (PRD 0024) */
#define TAIL 0.1f      /* in the last 10 % the flow scales with the share still to run, */
#define TAIL_MIN 0.1f  /* down to 10 %, so the rain ends */
#define FULL_GRAINS 900.0f /* grains a second at the full flow: few enough to hear each one */
#define TICKS 4        /* the grain ticks; each grain retunes the next one */
#define TICK_LO 2500.0f
#define TICK_HI 8000.0f
#define TICK_CYCLES 1.0f /* each grain rings about one cycle, to 1.5 times that: a click, not a drop of water */
#define WOOD 2         /* the wooden tube: a low, damped knock; each grain retunes the next one */
#define WOOD_LO 400.0f
#define WOOD_HI 1000.0f
#define WOOD_CYCLES 1.0f
#define WOOD_LEVEL 0.4f
#define CLICK_MS 0.06f /* the time constant of the hard impact, up to this */
#define CLICK 0.6f     /* the impact itself, high-passed, straight to the out */
#define GAIN 0.40f     /* 7 dB under the band's peak at full flow (Frederik, by ear); a crackle peaks at 20 times its rms */
#define SETS 64        /* random tunings for the ticks and the wood */
#define RING_S 0.03f   /* the longest mode to -60 dB: then the voice stops computing */

/* A resonator in the rotated form: (x, y) turns by the angle w and shrinks by r each sample. Its amplitude does not
 * jump when a grain retunes it. */
struct res {
    float c, s, x, y; /* r cos w, r sin w, the state */
};

struct tune {
    float c, s;
};

struct rain rain;

static float rate, v[3];
static int started;
static volatile uint32_t chance; /* per sample, of 2^32: a grain starts */
static struct res res[TICKS + WOOD];
static struct tune tick_set[SETS], wood_set[SETS];
static float e, ed, xp, wt, ww;
static int nt, ct, nw, cw, left, ring;
static uint32_t rng = 0x2545F491u;

static float unit(uint32_t *r) /* 0..1 */
{
    return 0.5f + 0.5f * m_noise_from(r);
}

static void tune_set(struct tune *t, float hz, float ms)
{
    float r = m_decay(ms, rate), w = 2 * PI * hz / rate;
    t->c = r * m_cos(w);
    t->s = r * m_sin(w);
}

NOT_PER_SAMPLE void rainstick_init(float sample_rate)
{
    rate = sample_rate;
    uint32_t r = 0x9E3779B9u;
    for (int i = 0; i < SETS; i++) {
        float u = unit(&r);
        float hz = TICK_LO + (TICK_HI - TICK_LO) * u, wood = WOOD_LO + (WOOD_HI - WOOD_LO) * unit(&r);
        tune_set(&tick_set[i], hz, TICK_CYCLES * (1 + 0.5f * unit(&r)) * 1000 / hz);
        tune_set(&wood_set[i], wood, WOOD_CYCLES * (1 + 0.5f * unit(&r)) * 1000 / wood);
    }
    for (int k = 0; k < TICKS + WOOD; k++)
        res[k] = (struct res){tick_set[k].c, tick_set[k].s, 0, 0};
    e = ed = xp = wt = ww = 0;
    nt = ct = left = 0;
    nw = cw = TICKS;
    ring = (int)(RING_S * rate);
    started = 0;
    chance = 0;
    rain = (struct rain){0};
}

NOT_PER_SAMPLE void rainstick_gravity(const float g[3]) /* the main loop */
{
    for (int i = 0; i < 3; i++)
        v[i] = started ? v[i] + (g[i] - v[i]) * SMOOTH : g[i];
    float a = m_atan2_deg(m_sqrt(v[0] * v[0] + v[1] * v[1]), v[2]);
    rain.angle = a;
    if (!started) { /* the grains lie on the face that is down: no rain at power-on */
        started = 1;
        rain.s = a > 90 ? 1.0f : 0.0f;
    }
    float d = 0, run = 0, dir = 0, f = 0;
    if (a > OVER) {
        d = (a - OVER) / (180 - OVER);
        run = 1 - rain.s;
        dir = 1;
    } else if (a < BACK) {
        d = (BACK - a) / BACK;
        run = rain.s;
        dir = -1;
    }
    if (run > 0) {
        f = (SLOW + (1 - SLOW) * d * d) / EMPTY_S;
        rain.hit = HIT_SLOW + (1 - HIT_SLOW) * d;
        if (run < TAIL)
            f *= run / TAIL > TAIL_MIN ? run / TAIL : TAIL_MIN;
        float step = f / RAINSTICK_HZ;
        rain.s = step >= run ? (dir > 0 ? 1.0f : 0.0f) : rain.s + dir * step;
    }
    rain.to_face += dir > 0 && f > 0 && rain.flow <= 0;
    rain.back += dir < 0 && f > 0 && rain.flow >= 0;
    rain.flow = dir * f;
    rain.grains = f * EMPTY_S * FULL_GRAINS;
    chance = (uint32_t)(rain.grains * (4294967296.0f / rate));
}

/* A grain: a hard click at a random level (most grains soft, a few loud: it crackles) into one tick and one wood
 * resonator, each retuned. Both ring out within a few ms, so nothing glides. */
static void grain(void)
{
    ct = nt;
    nt = (nt + 1) % TICKS;
    cw = nw;
    nw = nw + 1 < TICKS + WOOD ? nw + 1 : TICKS;
    m_noise_from(&rng);
    res[ct].c = tick_set[rng >> 26].c;
    res[ct].s = tick_set[rng >> 26].s;
    m_noise_from(&rng);
    res[cw].c = wood_set[rng >> 26].c;
    res[cw].s = wood_set[rng >> 26].s;
    wt = 0.5f + 0.5f * unit(&rng);
    ww = WOOD_LEVEL * unit(&rng);
    float u = unit(&rng);
    e += rain.hit * (0.05f + 0.95f * u * u * u);
    float t = (0.25f + 0.75f * unit(&rng)) * CLICK_MS * rate / 1000; /* time constant in samples */
    ed = t / (t + 1); /* about exp(-1 / t), and below 1 for any t */
    left = ring;
}

void rainstick_render(float *out, int n)
{
    uint32_t ch = chance;
    if (ch == 0) {
        if (left == 0)
            return;
        left = left > n ? left - n : 0;
        if (left == 0) {
            for (int k = 0; k < TICKS + WOOD; k++)
                res[k].x = res[k].y = 0;
            e = xp = 0;
            return;
        }
    }
    for (int j = 0; j < n; j++) {
        float x = m_noise_from(&rng);
        if (rng < ch)
            grain();
        e *= ed;
        float xe = x * e, sum = CLICK * (xe - xp);
        xp = xe;
        res[ct].x += wt * xe;
        res[cw].x += ww * xe;
        for (int k = 0; k < TICKS + WOOD; k++) {
            struct res *q = &res[k];
            float x1 = q->c * q->x - q->s * q->y;
            q->y = q->s * q->x + q->c * q->y;
            q->x = x1;
            sum += q->y;
        }
        out[j] += GAIN * sum;
    }
}
