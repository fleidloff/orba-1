/* Host check of firmware/shared/touch.c (PRD 0003, F12), with signals from the PRD 0002 M6 and PRD 0003 M2 logs.
 * Looper PRD 0014: the press of a held pad, with 3 touches of its M1 run 2 (the sum of the 3 sensors every 20 ms).
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_touch.c firmware/shared/touch.c \
 *   -o build/host/test_touch && build/host/test_touch */
#include <stdio.h>
#include <string.h>

#include "touch.h"

static uint16_t s[8][3], center;
static struct touch_event ev[TOUCH_EVENTS];
static int n, fail;
static uint32_t now;

static void frame(void)
{
    n = touch_frame(s, center, now, ev);
    now += 2;
}

static void clear(void)
{
    memset(s, 0, sizeof s);
    center = 0;
    for (int i = 0; i < 4; i++)
        frame();
    memset(touch_pads, 0, sizeof touch_pads);
}

static const struct touch_event *find(int type, int pad)
{
    for (int i = 0; i < n; i++)
        if (ev[i].type == type && ev[i].pad == pad)
            return &ev[i];
    return NULL;
}

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

static void set(int p, uint16_t inner, uint16_t next, uint16_t prev)
{
    s[p][0] = inner;
    s[p][1] = next;
    s[p][2] = prev;
}

/* Looper PRD 0014 M1 run 2 (build/device/log_60_prd0014_m1_run2.csv): touch 1 (pad 1, firm: rest, press hard,
 * lift), 15 (pad 4, light: the smallest press of the run), 23 (pad 4, at the edge). One sum every 20 ms from 22 ms. */
static const uint16_t firm[] = {
    572, 612, 622, 634, 644, 646, 647, 650, 650, 652, 650, 655, 659, 659, 657, 658, 660, 659, 655, 658,
    659, 660, 661, 664, 661, 663, 666, 661, 666, 662, 668, 668, 668, 670, 670, 671, 672, 668, 670, 673,
    678, 682, 691, 703, 733, 758, 787, 809, 826, 833, 836, 839, 845, 848, 854, 854, 853, 858, 859, 864,
    861, 859, 863, 864, 862, 862, 865, 867, 868, 869, 870, 868, 871, 868, 870, 870, 871, 873, 877, 878,
    876, 880, 881, 880, 878, 881, 879, 879, 875, 877, 873, 872, 866, 861, 850, 837, 810, 732, 543};
static const uint16_t light[] = {
    596, 658, 684, 711, 721, 736, 752, 760, 759, 762, 765, 764, 766, 762, 768, 764, 765, 766, 767, 769,
    762, 768, 769, 768, 768, 769, 775, 785, 791, 802, 815, 825, 825, 827, 831, 835, 837, 839, 840, 854,
    851, 836, 836, 841, 864, 863, 843, 841, 843, 856, 858, 856, 855, 859, 855, 859, 856, 854, 859, 862,
    860, 853, 827, 813, 783, 751, 716, 665, 533};
static const uint16_t edge[] = {
    199, 204, 199, 189, 189, 189, 192, 199, 203, 206, 207, 214, 214, 214, 217, 224, 232, 227, 225, 228,
    228, 226, 222, 226, 221, 218, 215, 212, 220, 228, 249, 269, 286, 302, 317, 335, 350, 355, 354, 354,
    353, 343, 343, 337, 332, 336, 334, 329, 333, 327, 325, 327, 325, 327, 327, 328, 328, 328, 332, 329,
    331, 335, 342, 342, 345, 334, 304};

/* The steps of a touch: the lowest and the highest before from_ms, and the highest after it. */
static void press_run(const uint16_t *sum, int n, uint32_t from_ms, int *low, int *before, int *after)
{
    struct touch_press p = {0};
    *low = *before = *after = 0;
    for (int i = 0; i < n; i++) {
        uint32_t ms = 22u + 20u * (uint32_t)i;
        int step = touch_press(&p, (const uint16_t[3]){sum[i], 0, 0}, 0, ms);
        if (ms < from_ms) {
            *low = step < *low ? step : *low;
            *before = step > *before ? step : *before;
        } else {
            *after = step > *after ? step : *after;
        }
    }
}

/* A steady sum from 0 to 400 ms (the rest), then `sum` from 400 ms for `ms`; the step at the end. */
static int press_hold(uint16_t sum, uint32_t ms)
{
    struct touch_press p = {0};
    int step = 0;
    for (uint32_t t = 0; t < 400 + ms; t += 2)
        step = touch_press(&p, (const uint16_t[3]){t < 400 ? 700 : sum, 0, 0}, 0, t);
    return step;
}

static void press(void)
{
    printf("the press of a held pad (looper PRD 0014)\n");
    int low, before, after;
    press_run(firm, (int)(sizeof firm / sizeof firm[0]), 800, &low, &before, &after);
    check(low == 0 && before == 0 && after == TOUCH_PRESS_STEPS,
          "a firm finger: no step at rest, all steps up at a hard press, none down at its lift");
    press_run(light, (int)(sizeof light / sizeof light[0]), 520, &low, &before, &after);
    check(low == 0 && before == 0 && after >= 1, "a light finger: no step while it settles, a step up at its small press");
    press_run(edge, (int)(sizeof edge / sizeof edge[0]), 600, &low, &before, &after);
    check(low == 0 && before == 0 && after >= 1, "at the edge: no step at rest, a step up at a press");

    struct touch_press p = {0};
    int most = 0, least = 0;
    for (uint32_t ms = 0; ms < 4000; ms += 2) { /* a rest that creeps 5 % from 300 ms to 2 s, with +-2 % noise */
        uint32_t creep = ms < 300 ? 0 : ms < 2000 ? (ms - 300) * 35 / 1700 : 35;
        uint16_t sum = (uint16_t)(700 + creep + (ms % 6 == 0 ? 14 : ms % 6 == 2 ? 0 : 7) - 7);
        int step = touch_press(&p, (const uint16_t[3]){sum, 0, 0}, 0, ms);
        most = step > most ? step : most;
        least = step < least ? step : least;
    }
    check(most == 0 && least == 0, "a finger that only rests (a creep of 5 %, noise of 2 %) changes nothing");

    /* rest 700: the way up is 30 % of it (210, FULL_SUM is near); the way down from 525 (25 % under it) to LIGHT_SUM */
    check(press_hold(560, 300) == 0 && press_hold(500, 300) == 0,
          "a finger that relaxes 20 % or 29 % after a hard strike: no step (looper PRD 0014 test 3)");
    check(press_hold(400, 90) == 0 && press_hold(400, 110) == -1, "a lighter finger (-43 %): a step down after 100 ms");
    check(press_hold(250, 110) == -TOUCH_PRESS_STEPS, "a finger about to lift (250): all steps down");
    check(press_hold(800, 2) == 1 && press_hold(900, 2) == TOUCH_PRESS_STEPS,
          "harder: a step up at once, all steps at 30 % over a firm rest");
    p = (struct touch_press){0};
    for (uint32_t t = 300; t < 400; t += 2)
        touch_press(&p, (const uint16_t[3]){250, 0, 0}, 0, t);
    int one = touch_press(&p, (const uint16_t[3]){400, 0, 0}, 0, 400), all = touch_press(&p, (const uint16_t[3]){700, 0, 0}, 0, 402);
    check(one == 1 && all == TOUCH_PRESS_STEPS,
          "a light rest (250): +60 % is only a step, a full press (700) all steps");

    p = (struct touch_press){0};
    for (uint32_t t = 300; t < 400; t += 2)
        touch_press(&p, (const uint16_t[3]){400, 150, 150}, 0, t);
    int up = touch_press(&p, (const uint16_t[3]){500, 150, 150}, 100, 420); /* "A" adds 100 to the inner sensor */
    check(up == 0, "the center signal does not count as a press (the inner sensor sees a touch on \"A\")");
    up = touch_press(&p, (const uint16_t[3]){500, 200, 200}, 0, 440);
    int down = touch_press(&p, (const uint16_t[3]){400, 150, 150}, 0, 460);
    check(up == TOUCH_PRESS_STEPS && down == 0, "easing off a press goes back to no step at once");
}

int main(void)
{
    clear();
    set(0, 50, 60, 100); /* pad 1: first frame 100, second 300 */
    frame();
    check(n == 0, "no strike on the first frame");
    set(0, 80, 150, 300);
    frame();
    const struct touch_event *e = find(TOUCH_STRIKE, 0);
    check(e && e->strength > 0.94f && e->strength < 0.96f, "the strike takes the larger of two frames (300 = 0.95)");

    clear();
    center = 224; /* a tap on "A": inner sensors of pads 4 and 5 at 124 and 116 */
    set(3, 124, 4, 3);
    set(4, 116, 4, 4);
    frame();
    frame();
    check(find(TOUCH_STRIKE, 8) && n == 1, "a tap on \"A\" plays the Ding only");

    clear();
    center = 90; /* a normal tap on "A": 90, then 125 (M6 run 8) */
    frame();
    center = 125;
    frame();
    e = find(TOUCH_STRIKE, 8);
    check(e && e->strength > 0.45f && e->strength < 0.6f, "a normal tap on \"A\" (125) is a medium strike");

    clear();
    set(0, 37, 5, 100); /* pad 1 at its edge toward pad 8; pad 8 reaches 76 on its sensor toward pad 1 */
    set(7, 0, 76, 0);
    frame();
    set(0, 37, 5, 195);
    set(7, 0, 86, 0);
    frame();
    check(find(TOUCH_STRIKE, 0) && !find(TOUCH_STRIKE, 7), "a finger on the seam plays the stronger pad only");

    clear();
    set(0, 50, 150, 160); /* two fingers on pads 1 and 2 */
    set(1, 50, 140, 150);
    frame();
    frame();
    check(find(TOUCH_STRIKE, 0) && find(TOUCH_STRIKE, 1), "two fingers on neighbour pads play both");

    clear();
    set(0, 37, 5, 100);
    frame();
    frame();
    e = find(TOUCH_STRIKE, 0);
    float edge = e ? e->position : 0;
    clear();
    set(0, 197, 132, 50);
    frame();
    frame();
    e = find(TOUCH_STRIKE, 0);
    float middle = e ? e->position : 1;
    printf("  position: edge %.2f, middle %.2f\n", (double)edge, (double)middle);
    check(edge > 0.9f && middle < 0.4f, "an edge touch is near 1, a middle touch below 0.4");

    clear();
    set(2, 50, 150, 150);
    int damped = 0;
    for (int i = 0; i < 300 && !damped; i++) {
        frame();
        damped = find(TOUCH_DAMP, 2) != NULL;
    }
    check(damped && touch_pads[2].t_on + 400 <= now, "a finger that stays damps the note after 400 ms");
    set(2, 0, 0, 0);
    frame();
    check(find(TOUCH_LIFT, 2) != NULL, "the lift ends the touch");

    clear();
    set(5, 50, 150, 150); /* a tap of 100 ms */
    for (int i = 0; i < 50; i++)
        frame();
    set(5, 0, 0, 0);
    frame();
    check(find(TOUCH_LIFT, 5) && !touch_pads[5].damped, "a tap is not damped");

    press();

    printf(fail ? "FAIL\n" : "all checks passed\n");
    return fail;
}
