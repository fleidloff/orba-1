#include "daily.h"
#include "power.h"

struct daily day;

void daily_init(uint32_t now)
{
    day = (struct daily){.used_ms = now, .fade = 1.0f};
}

void daily_used(uint32_t now)
{
    day.used_ms = now;
}

int daily_tick(int power, int usb, uint32_t now)
{
    if (!power) {
        day.power_armed = 1;
        day.power_down = 0;
    } else if (day.power_armed) {
        if (!day.power_down) {
            day.power_down = 1;
            day.power_ms = now;
        } else if (now - day.power_ms >= POWER_HOLD_MS) {
            return DAILY_OFF_BUTTON;
        }
    }
    if (usb)
        day.used_ms = now; /* no auto-off on USB; after the unplug the 10 minutes start again */
    uint32_t idle = now - day.used_ms;
    if (idle >= AUTO_OFF_MS) {
        day.fade = 0;
        return DAILY_OFF_IDLE;
    }
    day.fade = idle <= AUTO_OFF_MS - FADE_MS ? 1.0f : (float)(AUTO_OFF_MS - idle) / (float)FADE_MS;
    return DAILY_RUN;
}

void daily_battery(float volts, int usb)
{
    if (usb || volts > LOW_OFF) {
        day.low = 0;
        day.low_count = 0;
    } else if (volts < LOW_ON) {
        day.low_count++;
        day.low |= day.low_count >= 3; /* one reading can sag while the speaker plays loud */
    } else {
        day.low_count = 0;
    }
}

int daily_gauge(float volts)
{
    float lit = (volts - BATTERY_OFF) * 8.0f / (CHARGE_STOP - BATTERY_OFF);
    int n = (int)lit + (lit > (float)(int)lit);
    return n < 1 ? 1 : n > 8 ? 8 : n;
}

struct rgb daily_gauge_color(int lit, int low, int charging, uint32_t now)
{
    struct rgb c = low || lit <= 1 ? (struct rgb){255, 0, 0} : lit <= 3 ? (struct rgb){220, 170, 0} : (struct rgb){0, 220, 0};
    if (!charging)
        return c;
    float t = (float)(now % GAUGE_PULSE_MS) * 2.0f / (float)GAUGE_PULSE_MS;
    t = t > 1.0f ? 2.0f - t : t;
    float k = 0.3f + 0.7f * t * t * (3.0f - 2.0f * t);
    return (struct rgb){(uint8_t)((float)c.r * k), (uint8_t)((float)c.g * k), (uint8_t)((float)c.b * k)};
}
