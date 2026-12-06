/* M5 test image (PRD 0001): the rock groove at 100 BPM, quiet (night: headphones). A touched pad lights its LED, the
 * center lights all LEDs blue, a held button lights all LEDs red, green or blue. Runs 60 s. Status block: debug[0..24]
 * the strongest signal of every sensor, debug[25..33] the pads (1..9, 9 = center) in the order of their first touch,
 * debug[40..42] the buttons (1..3) in the order of their first press. */
#include "audio.h"
#include "board.h"
#include "capsense.h"
#include "drums.h"
#include "leds.h"

#define RUN_MS 60000u
#define VOLUME 30u
#define TOUCH_ON 75u /* stock hysteresis of the center "button": on above 75, off below 66 */
#define TOUCH_OFF 66u

static const uint8_t color[8][3] = {{255, 0, 0},   {255, 96, 0}, {255, 224, 32}, {0, 255, 0},
                                    {0, 255, 127}, {80, 208, 255}, {0, 0, 255}, {255, 0, 127}};

int main(void)
{
    board_init(5);
    leds_init();
    capsense_init();
    drums_init(AUDIO_RATE);
    audio_init();
    delay_ms(50);
    audio_volume(VOLUME);
    audio_mute(0);
    drums_play(8, 100.0f); /* was the rock groove; since PRD 0003 M7 the densest hand pattern */

    struct cap_frame f;
    uint32_t touched = 0, start = millis(), next_vol = start, order = 0, border = 0, seen_buttons = 0;
    while (millis() - start < RUN_MS) {
        if (capsense_read(&f)) {
            uint16_t level[9] = {0};
            for (int i = 0; i < CAP_SENSORS; i++) {
                int p = capsense_pad(i);
                if (f.signal[i] > level[p])
                    level[p] = f.signal[i];
                if (f.signal[i] > STATUS->debug[i])
                    STATUS->debug[i] = f.signal[i];
            }
            for (int p = 0; p < 9; p++) {
                if (level[p] > TOUCH_ON)
                    touched |= 1u << p;
                else if (level[p] < TOUCH_OFF)
                    touched &= ~(1u << p);
            }
            for (int p = 0; p < 9; p++)
                if (touched & ~STATUS->pads_seen & 1u << p)
                    STATUS->debug[25 + order++] = (uint32_t)p + 1;
            STATUS->pads_seen |= touched;
        }
        uint32_t b = buttons();
        for (int k = 0; k < 3; k++)
            if (b & ~seen_buttons & 1u << k)
                STATUS->debug[40 + border++] = (uint32_t)k + 1;
        seen_buttons |= b;
        for (int p = 0; p < 8; p++) {
            if (b)
                led_rgb(p, b & 1 ? 200 : 0, b & 2 ? 200 : 0, b & 4 ? 200 : 0);
            else if (touched & 1u << p)
                led_rgb(p, color[p][0], color[p][1], color[p][2]);
            else if (touched & 1u << CAP_CENTER)
                led_rgb(p, 0, 0, 40);
            else
                led_rgb(p, 4, 4, 4);
        }
        leds_flush();
        if (millis() >= next_vol) {
            audio_volume(VOLUME);
            next_vol += 100;
        }
    }
    drums_stop();
    delay_ms(300);
    audio_mute(1);
    leds_shutdown();
    enter_dfu(END_TIMEOUT);
}
