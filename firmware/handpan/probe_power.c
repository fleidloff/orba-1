/* PRD 0002 M2-M4: battery, charger and power latch. Once a second it measures the battery, runs the stock charger
 * rule (power.c) and logs one record (tools/read_status.py writes it to build/device/log_21.csv).
 * LEDs: pad 1 green = USB power (PC2), pad 2 orange = charging (PC3), pad 3 blue = charger enabled (PD2 low),
 * pad 8 blinks every second. Vol+ ends the run (into DFU on USB). A short Vol- press (under 1 s) holds the charger
 * off for 60 s (test only: does PD2 high stop the charge?). Vol- held 2 s sets PB15 low (power off).
 * On USB it runs up to 2 hours. Without USB it turns off after 10 minutes (PRD 0002, F4) or on low battery. */
#include "board.h"
#include "leds.h"
#include "power.h"

#define USB_MS (120u * 60000u)
#define BATTERY_MS (10u * 60000u)
#define HOLD_MS 2000u
#define BLOCK_MS 60000u

struct rec {
    uint16_t mv, pb0, pb1;
    uint8_t pins;  /* levels: 0 PC2, 1 PC3, 2 PB9, 3 PA9, 4 PB4, 5 PB8, 6 PD2, 7 PB15 */
    uint8_t flags; /* 0 USB, 1 charging, 2 charger on, 3 low-battery off, 4 Vol- power off tried, 5 charger held off */
};

static uint8_t pins(void)
{
    uint32_t a = GPIO_IDR(GPIOA), b = GPIO_IDR(GPIOB), c = GPIO_IDR(GPIOC), d = GPIO_IDR(GPIOD);
    return (uint8_t)((c >> 2 & 1) | (c >> 3 & 1) << 1 | (b >> 9 & 1) << 2 | (a >> 9 & 1) << 3 | (b >> 4 & 1) << 4 |
                     (b >> 8 & 1) << 5 | (d >> 2 & 1) << 6 | (b >> 15 & 1) << 7);
}

int main(void)
{
    board_init(21);
    leds_init();
    power_init();
    log_init(sizeof(struct rec));

    uint32_t start = millis(), next = start, battery_since = start, held = 0, tried = 0, end = END_TIMEOUT;
    uint32_t block_until = 0;
    int blink = 0;
    for (;;) {
        uint32_t now = millis(), b = buttons();
        if (b & 1u) {
            end = END_BUTTON;
            break;
        }
        if (!(b & 2u) && held && now - held < 1000)
            block_until = now + BLOCK_MS;
        held = b & 2u ? (held ? held : now) : 0;
        if (held && now - held > HOLD_MS && !tried) {
            tried = 1;
            leds_bar(8, 40, 0, 0);
            power_off(); /* returns only while USB keeps the Orba on */
        }
        if (now < next)
            continue;
        next += 1000;

        float v = power_battery();
        int off = power_task(v, 0);
        int blocked = (int32_t)(block_until - now) > 0;
        if (blocked)
            GPIO_BSRR(GPIOD) = 1u << 2; /* test only: charger off, overriding power_task */
        int usb = power_usb();
        if (usb)
            battery_since = now;
        struct rec r = {(uint16_t)(v * 1000.0f), (uint16_t)power_adc(8), (uint16_t)power_adc(9), pins(),
                        (uint8_t)(usb | power_charging() << 1 | power_charger_on() << 2 | off << 3 | tried << 4 | blocked << 5)};
        log_add(&r);
        STATUS->debug[0] = r.mv;
        STATUS->debug[1] = LOG->count;

        led_rgb(0, 0, usb ? 120 : 0, 0);
        led_rgb(1, power_charging() ? 255 : 0, power_charging() ? 80 : 0, 0);
        led_rgb(2, 0, 0, power_charger_on() ? 160 : 0);
        led_rgb(7, blink ? 30 : 0, blink ? 30 : 0, blink ? 30 : 0);
        blink = !blink;
        leds_flush();

        if (off || now - battery_since > BATTERY_MS) {
            leds_shutdown();
            power_off();
        }
        if (now - start > USB_MS)
            break;
    }
    leds_shutdown();
    if (!power_usb())
        power_off();
    enter_dfu(end);
}
