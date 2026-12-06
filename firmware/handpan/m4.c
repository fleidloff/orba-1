/* M4 test image (PRD 0001): the click at 100 BPM for 40 s, on the speaker or the headphones. Beat n flashes the LED
 * with logical number n - 1 (beat 1 orange), so the run also shows where LEDs 0-3 sit. Any button ends the run. */
#include "audio.h"
#include "board.h"
#include "drums.h"
#include "leds.h"

#define RUN_MS 40000u
#define VOLUME 40u
#define FLASH_MS 90u

int main(void)
{
    board_init(4);
    leds_init();
    drums_init(AUDIO_RATE);
    audio_init();
    delay_ms(50); /* silence through the DAC before the amplifier opens */
    audio_volume(VOLUME);
    audio_mute(0);
    STATUS->debug[0] = (uint32_t)audio_headphones();
    drums_play(DRUMS_CLICK, 100.0f);

    uint32_t idle = buttons(), start = millis(), next_vol = start, seen = 0, lit = 0, lit_at = 0;
    uint32_t end = END_TIMEOUT;
    while (millis() - start < RUN_MS) {
        uint32_t s = drums_steps();
        if (s != seen) {
            seen = s;
            uint32_t step = (s - 1) % 16;
            if (step % 4 == 0) {
                led_rgb((int)lit, 0, 0, 0);
                lit = step / 4;
                if (lit == 0)
                    led_rgb(0, 255, 96, 0);
                else
                    led_rgb((int)lit, 160, 160, 160);
                lit_at = millis();
                STATUS->debug[1]++;
            }
        }
        if (lit_at && millis() - lit_at > FLASH_MS) {
            led_rgb((int)lit, 8, 8, 8);
            lit_at = 0;
        }
        if (millis() >= next_vol) {
            audio_volume(VOLUME); /* follows the headphone sense, as stock every 100 ms */
            next_vol += 100;
        }
        if (buttons() != idle) {
            end = END_BUTTON;
            break;
        }
        leds_flush();
    }
    drums_stop();
    delay_ms(300);
    audio_mute(1);
    leds_shutdown();
    enter_dfu(end);
}
