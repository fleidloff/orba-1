/* Host check of firmware/shared/dial.c (PRD 0003, M6, F12): the recorded slide of PRD 0002 and a synthetic finger.
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_dial.c firmware/shared/dial.c \
 *   -o build/host/test_dial && build/host/test_dial */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "dial.h"
#include "slide_data.h"

static uint16_t s[8][3];
static int fail;

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

static void lift(void)
{
    memset(s, 0, sizeof s);
    dial_frame(s);
}

/* A finger at deg (0 = pad 1, clockwise): each outer sensor sees it by distance, about 30 degrees wide, plus noise. */
static void finger(float deg, int noise)
{
    static unsigned rng = 1;
    for (int p = 0; p < 8; p++)
        for (int k = 1; k <= 2; k++) {
            float at = (float)p * 45.0f + (k == 1 ? 15.0f : -15.0f), d = fmodf(deg - at + 540.0f, 360.0f) - 180.0f;
            float v = 300.0f * expf(-d * d / (2.0f * 15.0f * 15.0f));
            rng = rng * 1103515245u + 12345u;
            s[p][k] = (uint16_t)(v + (float)(int)((rng >> 16) % (2 * (unsigned)noise + 1)) - (float)noise + 8.0f);
        }
    s[0][0] = 0;
    dial_frame(s);
}

int main(void)
{
    lift();
    int steps = 0;
    float worst_back = 0;
    for (unsigned i = 0; i < sizeof slide / sizeof slide[0]; i++) {
        for (int p = 0; p < 8; p++) {
            s[p][1] = slide[i][p][0];
            s[p][2] = slide[i][p][1];
        }
        float before = dial.turned;
        dial_frame(s);
        if (dial.turned - before < worst_back)
            worst_back = dial.turned - before;
        steps += dial_steps(45.0f);
    }
    printf("  recorded slide: turned %.0f degrees, %d steps of 45, largest jump %.1f, largest step back %.1f\n",
           (double)dial.turned, steps, (double)dial.jump, (double)worst_back);
    check(dial.turned > 270.0f && dial.turned < 345.0f, "the slide from pad 1 to pad 8 turns about 315 degrees");
    check(steps == 6 || steps == 7, "it gives 6 or 7 steps of 45 degrees");
    check(dial.jump < 30.0f && worst_back > -5.0f, "no jump and no step back while sliding");
    lift();

    for (int i = 0; i < 40; i++) /* a tap: the finger stays on pad 3 with noise */
        finger(90.0f, 6);
    check(dial.on && !dial.moved && dial_steps(45.0f) == 0, "a resting finger with noise is no dial");
    lift();
    check(!dial.on, "the lift ends the touch");

    steps = 0;
    for (int i = 0; i < 3; i++) /* the finger lands, then turns */
        finger(90.0f, 6);
    for (int i = 0; i <= 360; i++) { /* one slow turn clockwise from pad 3 */
        finger(90.0f + (float)i, 6);
        steps += dial_steps(45.0f);
    }
    printf("  one turn: turned %.0f degrees, %d steps\n", (double)dial.turned, steps);
    check(dial.moved && steps == 8, "one turn clockwise: 8 steps of 45 degrees");
    for (int i = 0; i < 20; i++) { /* jitter of 10 degrees around a mark */
        finger(90.0f + 360.0f + (i % 2 ? 5.0f : -5.0f), 6);
        steps += dial_steps(45.0f);
    }
    check(steps == 8, "jitter around a mark does not flip the value");
    for (int i = 0; i <= 95; i++) {
        finger(90.0f - (float)i, 6);
        steps += dial_steps(45.0f);
    }
    check(steps == 6, "back 95 degrees: two steps back");
    lift();

    steps = 0;
    for (int i = 0; i < 3; i++)
        finger(337.0f, 6);
    for (int i = 0; i <= 50; i += 2) { /* the 15-degree dial (tempo) across the seam of pads 8 and 1 */
        finger(337.0f + (float)i, 6);
        steps += dial_steps(15.0f);
    }
    check(steps == 3, "50 degrees across the seam of pads 8 and 1: three steps of 15");
    lift();

    printf(fail ? "FAIL\n" : "all checks passed\n");
    return fail;
}
