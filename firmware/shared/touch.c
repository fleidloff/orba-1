#include "touch.h"

#define ON 75u  /* stock center hysteresis: on above 75, off below 66 */
#define OFF 66u
#define DAMP_MS 400u /* longer than a hard tap (335 ms, PRD 0002 M6) */
#define SOFT 100.0f  /* strength 0 and 1: taps gave 102-336 over the first two frames, 80 % within 142-286 */
#define HARD 310.0f  /* (PRD 0003 M4) */
#define A_SOFT 75.0f /* "A" has one sensor and reads lower: its taps gave about 105-150 (PRD 0003 M6 run 8) */
#define A_HARD 170.0f
#define REST_MS 300u    /* looper PRD 0014 M1: the sum still rises 25-240 in the first 0.5 s of a touch */
#define REST_END_MS 400u
#define FULL_SUM 720u   /* a full press: half the presses of the logs of looper PRD 0014 reached 778, 3 in 4 685 */
#define LIGHT_SUM 220u  /* a finger made lighter went down to 129-556 */
#define MIN_WAY 30u     /* % of the rest at least, each way: a resting finger has a noise of 0.4-2.6 % (sd) */
#define RELAX 25u       /* % under the rest that do not count: after a hard strike the finger relaxed 18-30 %
                         * (looper PRD 0014 test 3), made lighter on purpose it went 35-78 % (test 2) */
#define PRESS_MARGIN 50 /* per mille of the way */
#define LIGHTER_MS 100u /* a lift takes the sum down within about 100 ms (M1 and M4 logs) */

struct touch_pad touch_pads[TOUCH_PADS];

/* Inner sensors also see a touch on "A" (up to 0.6 of the center signal, PRD 0002 M6), outer sensors do not. */
static uint32_t level_of(const uint16_t *s, uint16_t center)
{
    int inner = (int)s[0] - (int)center;
    uint32_t outer = s[1] > s[2] ? s[1] : s[2];
    return inner > (int)outer ? (uint32_t)inner : outer;
}

/* A finger on the seam reaches the facing outer sensor of the neighbour pad: the stronger side wins. */
static int seam(int p, const uint16_t s[8][3], const uint32_t *level)
{
    int prev = (p + 7) % 8, next = (p + 1) % 8;
    if (level[p] == s[p][2] && level[prev] > ON && s[prev][1] > s[p][2])
        return 1;
    return level[p] == s[p][1] && level[next] > ON && s[next][2] > s[p][1];
}

static float position(const struct touch_pad *t)
{
    float d = t->o_next > t->o_prev ? (float)(t->o_next - t->o_prev) : (float)(t->o_prev - t->o_next);
    float x = 1.5f * d / ((float)t->o_next + (float)t->o_prev + (float)t->inner + 1.0f);
    return x > 1 ? 1 : x;
}

static void keep_sensors(struct touch_pad *t, int p, const uint16_t s[8][3], uint16_t center)
{
    t->inner = p < 8 ? s[p][0] : 0;
    t->o_next = p < 8 ? s[p][1] : 0;
    t->o_prev = p < 8 ? s[p][2] : 0;
    t->center = center;
}

int touch_frame(const uint16_t s[8][3], uint16_t center, uint32_t now, struct touch_event *ev)
{
    uint32_t level[TOUCH_PADS];
    for (int p = 0; p < 8; p++)
        level[p] = level_of(s[p], center);
    level[8] = center;

    int n = 0;
    for (int p = 0; p < TOUCH_PADS; p++) {
        struct touch_pad *t = &touch_pads[p];
        uint32_t v = level[p];
        if (!t->on) {
            if (v > ON) {
                *t = (struct touch_pad){.on = 1, .frames = 1, .t_on = now, .first = (uint16_t)v, .peak = (uint16_t)v};
                keep_sensors(t, p, s, center);
            }
            continue;
        }
        if (v > t->peak)
            t->peak = (uint16_t)v;
        if (++t->frames == 2) {
            t->second = (uint16_t)v;
            if (v > t->first)
                keep_sensors(t, p, s, center);
            if (p < 8 && seam(p, s, level)) {
                t->seam = 1;
            } else {
                float lo = p == 8 ? A_SOFT : SOFT, hi = p == 8 ? A_HARD : HARD;
                float strength = ((float)(v > t->first ? v : t->first) - lo) / (hi - lo);
                ev[n++] = (struct touch_event){TOUCH_STRIKE, (uint8_t)p, strength > 1 ? 1 : strength < 0 ? 0 : strength,
                                               p < 8 ? position(t) : 0};
            }
        }
        if (v < OFF) {
            t->on = 0;
            ev[n++] = (struct touch_event){TOUCH_LIFT, (uint8_t)p, 0, 0};
        } else if (t->frames > 2 && !t->seam && !t->damped && now - t->t_on >= DAMP_MS) {
            t->damped = 1;
            ev[n++] = (struct touch_event){TOUCH_DAMP, (uint8_t)p, 0, 0};
        }
    }
    return n;
}

/* The border between step k and k + 1, in per mille of the way: the middle of each third. */
static int border(int k)
{
    return (2 * k + 1) * 1000 / (2 * TOUCH_PRESS_STEPS);
}

int touch_press(struct touch_press *p, const uint16_t s[3], uint16_t center, uint32_t ms)
{
    uint32_t sum = (s[0] > center ? (uint32_t)(s[0] - center) : 0u) + s[1] + s[2];
    if (ms < REST_END_MS) {
        if (ms >= REST_MS) {
            p->sum += sum;
            p->n++;
        }
        return p->step;
    }
    if (!p->rest) {
        p->rest = p->n ? p->sum / p->n : sum;
        uint32_t least = p->rest * MIN_WAY / 100u + 1u;
        p->up = p->rest + least < FULL_SUM ? FULL_SUM - p->rest : least;
        p->top = p->rest * (100u - RELAX) / 100u;
        p->down = p->top > LIGHT_SUM + least ? p->top - LIGHT_SUM : least;
    }
    int32_t d = (int32_t)sum - (int32_t)p->rest, below = (int32_t)sum - (int32_t)p->top;
    int x = d >= 0 ? (int)(d * 1000 / (int32_t)p->up) : below < 0 ? (int)(below * 1000 / (int32_t)p->down) : 0;
    int k = p->step;
    while (k < TOUCH_PRESS_STEPS && x >= border(k) + PRESS_MARGIN)
        k++;
    while (k > -TOUCH_PRESS_STEPS && x <= border(k - 1) - PRESS_MARGIN)
        k--;
    if (k < p->step && k < 0) {
        if (!p->down_ms)
            p->down_ms = ms;
        if (ms - p->down_ms < LIGHTER_MS)
            return p->step;
    }
    p->down_ms = 0;
    return p->step = k;
}
