#include "bump.h"

#define THRESHOLD 1.5f /* knocks 1.5-3.9 g, handling up to 1.4 g, the motor 0.16 g (PRD 0003 M4, PRD 0002 M7) */
#define FULL 4.0f      /* strength 1 */
#define REST 0.0048f   /* rest filter: a time constant of 0.5 s at 416 Hz, so tilting is no knock */
#define GAP_MS 80u     /* the body shakes for 38-52 ms after a knock */
#define TOUCH_MS 20u   /* pad strikes shake the body up to 2.1 g, but their touch starts 0-7 ms before (M4) */
#define BELOW 1.5f     /* from below: |Z| over the larger of |X|, |Y| at the peak; PRD 0010 M1: 2.4+, side 0.25 */

static float rest[3], first, first_d[3];
static int started, pending;
static uint32_t last;

static float abs_f(float x)
{
    return x < 0 ? -x : x;
}

static int from_below(const float d[3])
{
    float side = abs_f(d[0]) > abs_f(d[1]) ? abs_f(d[0]) : abs_f(d[1]);
    return abs_f(d[2]) > BELOW * side;
}

float bump_sample(const float a[3], uint32_t now, uint32_t last_touch, struct bump *b)
{
    if (!started) {
        for (int i = 0; i < 3; i++)
            rest[i] = a[i];
        started = 1;
        last = now - GAP_MS;
    }
    float c = 0;
    for (int i = 0; i < 3; i++) {
        b->d[i] = a[i] - rest[i];
        c = abs_f(b->d[i]) > c ? abs_f(b->d[i]) : c;
        rest[i] += (a[i] - rest[i]) * REST;
    }
    b->change = c;
    if (pending) { /* the peak comes a sample after the crossing: take the larger of the two */
        pending = 0;
        if (now - last_touch < TOUCH_MS)
            return -1;
        b->below = from_below(c > first ? b->d : first_d);
        float x = ((c > first ? c : first) - THRESHOLD) / (FULL - THRESHOLD);
        return 0.3f + 0.7f * (x > 1 ? 1 : x < 0 ? 0 : x);
    }
    if (c <= THRESHOLD || now - last < GAP_MS)
        return 0;
    last = now;
    if (now - last_touch < TOUCH_MS)
        return -1;
    pending = 1;
    first = c;
    for (int i = 0; i < 3; i++)
        first_d[i] = b->d[i];
    return 0;
}
