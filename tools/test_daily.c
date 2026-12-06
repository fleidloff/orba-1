/* Host check of firmware/shared/daily.c (PRD 0004, F10): the power button, the auto-off, the low-battery LED, the gauge
 * and its colors (PRD 0012, F4).
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_daily.c firmware/shared/daily.c \
 *   -o build/host/test_daily && build/host/test_daily */
#include <stdio.h>

#include "daily.h"

static int fail;

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

/* The loop passes every ms from `from` to `to`; returns the first result that is not DAILY_RUN. */
static int run(int power, int usb, uint32_t from, uint32_t to)
{
    for (uint32_t t = from; t <= to; t++) {
        int r = daily_tick(power, usb, t);
        if (r != DAILY_RUN)
            return r;
    }
    return DAILY_RUN;
}

int main(void)
{
    puts("power button");
    daily_init(0);
    check(run(1, 0, 0, 5000) == DAILY_RUN, "held from the power-on: no turn-off");
    check(run(0, 0, 5001, 5100) == DAILY_RUN, "released");
    check(run(1, 0, 5101, 5120) == DAILY_RUN && run(0, 0, 5121, 5130) == DAILY_RUN, "a 20 ms bounce: no turn-off");
    check(run(1, 0, 5131, 5200) == DAILY_OFF_BUTTON, "a press: turn-off");
    daily_init(0);
    check(run(0, 1, 0, 10) == DAILY_RUN && run(1, 1, 11, 100) == DAILY_OFF_BUTTON, "a press on USB: turn-off");

    puts("auto-off (10 minutes, the last 10 s fade)");
    daily_init(0);
    check(run(0, 0, 0, AUTO_OFF_MS - FADE_MS) == DAILY_RUN && day.fade == 1.0f, "9:50 idle: full sound and lights");
    check(run(0, 0, AUTO_OFF_MS - FADE_MS + 1, AUTO_OFF_MS - FADE_MS / 2) == DAILY_RUN && day.fade > 0.49f &&
              day.fade < 0.51f,
          "9:55: half");
    daily_used(AUTO_OFF_MS - FADE_MS / 2);
    daily_tick(0, 0, AUTO_OFF_MS - FADE_MS / 2);
    check(day.fade == 1.0f, "a touch cancels the fade");
    check(run(0, 0, AUTO_OFF_MS - FADE_MS / 2, 2 * AUTO_OFF_MS - FADE_MS / 2 - 1) == DAILY_RUN, "...and restarts the time");
    check(daily_tick(0, 0, 2 * AUTO_OFF_MS - FADE_MS / 2) == DAILY_OFF_IDLE && day.fade == 0, "10 minutes: turn-off");
    daily_init(0);
    check(run(0, 1, 0, 3 * AUTO_OFF_MS) == DAILY_RUN, "on USB: never");
    check(run(0, 0, 3 * AUTO_OFF_MS + 1, 4 * AUTO_OFF_MS - 1) == DAILY_RUN &&
              daily_tick(0, 0, 4 * AUTO_OFF_MS + 1) == DAILY_OFF_IDLE,
          "unplugged: 10 minutes from the unplug");
    daily_init(4000000000u);
    check(run(0, 0, 4000000000u, 4000000000u + AUTO_OFF_MS - 1) == DAILY_RUN, "millis() wraps: no early turn-off");

    puts("low battery (3 readings below 3.75 V, until above 3.80 V or USB)");
    daily_init(0);
    daily_battery(3.80f, 0);
    check(!day.low, "3.80 V: no warning");
    daily_battery(3.74f, 0);
    daily_battery(3.74f, 0);
    check(!day.low, "two readings below: not yet");
    daily_battery(3.76f, 0);
    daily_battery(3.74f, 0);
    daily_battery(3.74f, 0);
    check(!day.low, "a reading in between starts the count again");
    daily_battery(3.74f, 0);
    check(day.low, "three in a row: pad 8 red");
    daily_battery(3.79f, 0);
    check(day.low, "3.79 V (the speaker stops): still red");
    daily_battery(3.74f, 1);
    check(!day.low, "USB plugged in: not red");

    puts("charge gauge");
    check(daily_gauge(3.60f) == 1 && daily_gauge(3.695f) == 1, "empty: 1 LED");
    check(daily_gauge(3.75f) == 2, "3.75 V (the warning): 2 LEDs");
    check(daily_gauge(3.90f) == 4 && daily_gauge(3.92f) == 5, "3.90 V: 4 LEDs, 3.92 V (charge start): 5");
    check(daily_gauge(4.12f) == 8 && daily_gauge(4.3f) == 8, "full: 8 LEDs");

    puts("gauge colors (PRD 0012: the color is the level, a pulse is charging)");
    struct rgb green = daily_gauge_color(8, 0, 0, 0), yellow = daily_gauge_color(3, 0, 0, 0),
               red = daily_gauge_color(1, 0, 0, 0);
    check(green.g > 2 * green.r && green.g > 2 * green.b && daily_gauge_color(4, 0, 0, 0).g == green.g, "4 to 8 LEDs: green");
    check(yellow.r > 100 && yellow.g > 100 && yellow.b < 40 && daily_gauge_color(2, 0, 0, 0).r == yellow.r,
          "2 and 3 LEDs: yellow");
    check(red.r > 2 * red.g && red.r > 2 * red.b, "1 LED: red");
    check(daily_gauge_color(6, 1, 0, 0).r == red.r && daily_gauge_color(6, 1, 0, 0).g == red.g, "low battery: red");
    int far = 1;
    for (int n = 1; n <= 8; n++) {
        struct rgb c = daily_gauge_color(n, 0, 0, 0);
        far &= c.b < c.r || c.b < c.g / 2; /* the volume ring is 60, 140, 200: blue leads */
        far &= !(c.r > 100 && c.g > 100 && c.b > 100); /* not white */
    }
    check(far, "no color near the volume blue or white");
    struct rgb lo = daily_gauge_color(8, 0, 1, 0), hi = daily_gauge_color(8, 0, 1, GAUGE_PULSE_MS / 2),
               mid = daily_gauge_color(8, 0, 1, GAUGE_PULSE_MS / 4), again = daily_gauge_color(8, 0, 1, GAUGE_PULSE_MS);
    check(hi.g == green.g && lo.g > green.g / 4 && lo.g < green.g * 4 / 10, "charging: 30 % to 100 %");
    check(mid.g > lo.g && mid.g < hi.g && again.g == lo.g, "...one pulse a second");
    check(daily_gauge_color(8, 0, 0, GAUGE_PULSE_MS / 4).g == green.g, "not charging (full or on battery): steady");

    puts(fail ? "FAILED" : "all ok");
    return fail;
}
