/* PRD 0004, daily use: the power button, the auto-off on battery, the low-battery LED and the charge gauge.
 * Portable C: tools/test_daily.c checks it. */
#pragma once
#include <stdint.h>

#define AUTO_OFF_MS 600000u /* F4 (Frederik): 10 minutes without a touch or a button, on battery */
#define FADE_MS 10000u      /* the last 10 s before the auto-off fade the sound and the lights; a touch cancels */
#define POWER_HOLD_MS 30u   /* the power button held this long turns off (after its first release) */
#define LOW_ON 3.75f        /* F5: the low-battery LED, 3 readings in a row below this, on battery */
#define LOW_OFF 3.80f       /* ... until a reading above this, or USB */

enum { DAILY_RUN, DAILY_OFF_BUTTON, DAILY_OFF_IDLE };

struct daily {
    uint32_t used_ms;  /* the last touch or button */
    uint32_t power_ms; /* the power button press started */
    int power_armed;   /* released once since the start: the press that turned the Orba on does not count */
    int power_down;
    int low, low_count;
    float fade; /* 1, falling to 0 in the last FADE_MS before the auto-off */
};

extern struct daily day;

void daily_init(uint32_t now_ms);
void daily_used(uint32_t now_ms); /* a touch or a button */
/* Every loop pass: power = the power button held. Returns DAILY_OFF_* when the Orba must turn off now. */
int daily_tick(int power, int usb, uint32_t now_ms);
/* Once a second: sets day.low. */
void daily_battery(float volts, int usb);
int daily_gauge(float volts); /* the charge level as 1..8 LEDs: 3.695 V (off) to 4.12 V (stock full) */
#define GAUGE_PULSE_MS 1000u /* PRD 0012 F2: one pulse while charging, 30 % to 100 % */
struct rgb {
    uint8_t r, g, b;
};
/* PRD 0012 F1, F2: the color is the level (green, yellow, red), a pulse is charging. */
struct rgb daily_gauge_color(int lit, int low, int charging, uint32_t now_ms);
