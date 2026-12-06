/* Host check of firmware/shared/bump.c (PRD 0003, F12; PRD 0010, F6), with shapes from the PRD 0002 M7 and PRD 0003 M4 logs
 * (416 Hz, g). The directions of the PRD 0010 knocks are the axes at the peak in its M1 recording (test 1).
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_bump.c firmware/shared/bump.c \
 *   -o build/host/test_bump && build/host/test_bump */
#include <stdio.h>

#include "bump.h"

static float t_ms; /* the sample clock: 2.4 ms */
static uint32_t touch_ms = 0;
static int bumps, taks, dropped, fail;
static float strength;

static void sample(float x, float y, float z)
{
    float a[3] = {x, y, z};
    struct bump b;
    float r = bump_sample(a, (uint32_t)t_ms, touch_ms, &b);
    bumps += r > 0;
    taks += r > 0 && b.below;
    dropped += r < 0;
    if (r > 0)
        strength = r;
    t_ms += 2.4f;
}

static void rest(float ms)
{
    for (float end = t_ms + ms; t_ms < end;)
        sample(0, 0, 1);
}

static void shape(const float *g, int n) /* an event along Z, on top of gravity */
{
    for (int i = 0; i < n; i++)
        sample(0, 0, 1 + g[i]);
}

static void shape_along(const float *g, int n, float x, float y, float z) /* an event along (x, y, z), max axis 1 */
{
    for (int i = 0; i < n; i++)
        sample(x * g[i], y * g[i], 1 + z * g[i]);
}

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

static const float knock[] = {0.5f, 3.0f, 4.2f, -2.0f, 1.2f, -0.6f, 0.4f, -0.3f};
static const float soft_knock[] = {0.6f, 1.7f, 2.2f, -1.0f, 0.4f};
static const float pad_strike[] = {0.4f, 2.1f, -1.2f, 0.5f, -0.2f};
static const float handling[] = {0.5f, 1.4f, 0.9f, -0.6f, 0.3f};

int main(void)
{
    t_ms = 1000;
    rest(500);
    shape(knock, 8);
    check(bumps == 1 && dropped == 0, "a knock plays one bump");
    float hard = strength;
    rest(500);
    shape(soft_knock, 5);
    printf("  strength: knock at 4.2 g %.2f, at 2.2 g %.2f\n", (double)hard, (double)strength);
    check(bumps == 2 && hard > strength + 0.3f, "a harder knock is stronger");

    rest(500);
    for (int i = 0; i < 50; i++) { /* the touch starts 0-7 ms before the shake */
        touch_ms = (uint32_t)t_ms;
        rest((float)(i % 8));
        shape(pad_strike, 5);
        rest(200);
    }
    check(bumps == 2 && dropped == 50, "50 pad strikes at 2.1 g, each after its touch, play no bump");
    touch_ms = 0;

    for (int i = 0; i < 20; i++) {
        shape(handling, 5);
        rest(300);
    }
    check(bumps == 2, "handling shakes up to 1.4 g without a touch play no bump");

    rest(500);
    {
        float a[3] = {0, 0, 1 + knock[0]};
        struct bump b;
        bump_sample(a, (uint32_t)t_ms, touch_ms, &b);
        t_ms += 2.4f;
        a[2] = 1 + knock[1];
        bump_sample(a, (uint32_t)t_ms, touch_ms, &b); /* crossing */
        t_ms += 2.4f;
        touch_ms = (uint32_t)t_ms; /* the touch frame comes right after the crossing */
        a[2] = 1 + knock[2];
        check(bump_sample(a, (uint32_t)t_ms, touch_ms, &b) < 0, "a touch between the crossing and the peak drops it");
        t_ms += 2.4f;
        touch_ms = 0;
    }
    rest(200);

    for (int i = 0; i < 2000; i++) /* the motor at 100 %: 0.16 g */
        sample(0, 0.16f * (float)(i % 2 * 2 - 1), 1);
    check(bumps == 2, "the running motor plays no bump");

    rest(500);
    shape(knock, 8);
    rest(30);
    shape(knock, 8);
    check(bumps == 3, "a second knock within 80 ms plays nothing");
    rest(100);
    shape(knock, 8);
    check(bumps == 4, "a knock 100 ms later plays again");

    rest(500);
    int dropped_before = dropped;
    touch_ms = (uint32_t)t_ms;
    rest(5);
    shape(knock, 8);
    check(bumps == 4 && dropped == dropped_before + 1, "a knock 5 ms after a touch started is dropped");
    rest(30);
    touch_ms = 0;

    rest(500);
    for (int i = 0; i <= 416; i++) { /* tilt by 90 degrees within 1 s */
        float s = (float)i / 416.0f, x = s * (2 - s), z = 1 - x;
        sample(x, 0, z);
    }
    check(bumps == 4, "tilting the Orba by 90 degrees in 1 s plays no bump");

    printf("direction (PRD 0010):\n");
    rest(500);
    int b0 = bumps, t0 = taks;
    for (int i = 0; i < 4; i++) { /* X, Y, Z at the peak in mg, from below: in the hand, on the lap, in the groove */
        static const float below[4][3] = {{-455, -73, 3548}, {-433, 88, 2111}, {-513, 14, 1540}, {124, 809, 1966}};
        shape_along(i < 2 ? knock : soft_knock, i < 2 ? 8 : 5, below[i][0] / below[i][2], below[i][1] / below[i][2], 1);
        rest(300);
    }
    check(bumps == b0 + 4 && taks == t0 + 4, "4 taps from below (|Z| 2.4 to 7.8 times |X|, |Y|) play 4 taks");
    for (int i = 0; i < 4; i++) { /* side knocks in the hand: Y the largest; the last rocks Z most (0.25) */
        static const float side[4][3] = {{-1724, -2450, -324}, {-1242, -1893, -477}, {-1011, -1579, 58},
                                         {302, 2302, 574}};
        shape_along(i < 2 ? knock : soft_knock, i < 2 ? 8 : 5, side[i][0] / side[i][1], 1, side[i][2] / side[i][1]);
        rest(300);
    }
    shape_along(knock, 8, 0.7f, 0, 1); /* not clear: |Z| only 1.43 times |X| */
    check(bumps == b0 + 9 && taks == t0 + 4, "4 side knocks and 1 knock not clearly from below play 5 shell rings");
    rest(500);
    int d0 = dropped;
    for (int i = 0; i < 20; i++) { /* pad strikes push Z down; the largest X, Y share was 0.42 */
        touch_ms = (uint32_t)t_ms;
        rest((float)(i % 8));
        shape_along(pad_strike, 5, -0.42f, -0.41f, -1);
        rest(200);
    }
    check(bumps == b0 + 9 && dropped == d0 + 20, "20 pad strikes along Z play no tak");
    touch_ms = 0;

    printf(fail ? "FAIL\n" : "all checks passed\n");
    return fail;
}
