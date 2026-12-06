/* PRD 0002 M6: audio load and CapSense rate. The rock groove plays the whole time (volume 30), so isr_max_cycles is
 * the audio interrupt with voices in DTCM and silent voices skipped. Each part waits for a Vol+ press (at most 2 min):
 * the LEDs blink while it waits, flash white when you press, and the part starts when you let go.
 * Part 0 (all 8 LEDs blink white, then 10 s hands off): 5 s reads whenever PB12 is high (the old way), 5 s reads on
 * the PB12 rising edge. Steps 1-7 (n LEDs blink blue for step n, 6 s each) log every frame (at most one per 10 ms) to
 * build/device/log_23.csv; the n blue LEDs stay on and pad 1 lights red while touched:
 * 1 soft taps on pad 1, 2 hard taps on pad 1, 3 a finger resting lightly on pad 1, 4 pressing pad 1 firmly,
 * 5 taps on the left edge of pad 1, then on its right edge, 6 one slow slide around the ring from pad 1 to pad 8,
 * 7 taps on the center. Status block: debug[0..1] old-way frames and repeated frames, debug[2..3] the same on the
 * rising edge, debug[4..5] shortest and longest rising-edge frame interval in us, debug[6] PB12 low share in the old
 * way (per mille). */
#include "audio.h"
#include "board.h"
#include "capsense.h"
#include "drums.h"
#include "leds.h"

#define VOLUME 30u
#define TEST_MS 5000u
#define STEP_MS 6000u
#define STEPS 7

struct rec {
    uint16_t ms;
    uint8_t step;
    uint8_t sig[CAP_SENSORS];
};

static struct cap_frame last;

static int repeated(const struct cap_frame *f)
{
    int same = 1;
    for (int i = 0; i < CAP_SENSORS; i++)
        same &= f->signal[i] == last.signal[i] && f->raw[i] == last.raw[i];
    last = *f;
    return same;
}

int main(void)
{
    board_init(23);
    leds_init();
    capsense_init();
    drums_init(AUDIO_RATE);
    audio_init();
    delay_ms(50);
    audio_volume(VOLUME);
    audio_mute(0);
    drums_play(8, 100.0f); /* was the rock groove; since PRD 0003 M7 the densest hand pattern */
    log_init(sizeof(struct rec));

    struct cap_frame f;
    leds_ready(8, 40, 40, 40);
    uint32_t start = millis(), polls = 0, low = 0;
    while (millis() - start < TEST_MS) {
        polls++;
        if (!(GPIO_IDR(GPIOB) & 1u << 12)) {
            low++;
            continue;
        }
        if (capsense_frame(&f)) {
            STATUS->debug[0]++;
            STATUS->debug[1] += (uint32_t)repeated(&f);
        }
    }
    STATUS->debug[6] = low * 1000u / polls;

    uint32_t prev = 0, lo = 0xFFFFFFFFu, hi = 0;
    start = millis();
    while (millis() - start < TEST_MS) {
        if (!capsense_read(&f))
            continue;
        uint32_t t = DWT_CYCCNT;
        if (prev) {
            uint32_t us = (t - prev) / 216;
            lo = us < lo ? us : lo;
            hi = us > hi ? us : hi;
        }
        prev = t;
        STATUS->debug[2]++;
        STATUS->debug[3] += (uint32_t)repeated(&f);
    }
    STATUS->debug[4] = lo;
    STATUS->debug[5] = hi;

    for (int step = 1; step <= STEPS; step++) {
        leds_ready(step, 0, 0, 60);
        leds_bar(step, 0, 0, 60);
        uint32_t t0 = millis(), logged = 0;
        while (millis() - t0 < STEP_MS) {
            if (!capsense_read(&f))
                continue;
            int touched = 0;
            for (int i = 0; i < CAP_SENSORS; i++)
                touched |= capsense_pad(i) == 0 && f.signal[i] > 75;
            led_rgb(0, touched ? 255 : 0, 0, touched ? 0 : 60);
            leds_flush();
            if (millis() - logged < 10)
                continue;
            logged = millis();
            struct rec r = {(uint16_t)(millis() - t0), (uint8_t)step, {0}};
            for (int i = 0; i < CAP_SENSORS; i++)
                r.sig[i] = (uint8_t)(f.signal[i] >> 2 > 255 ? 255 : f.signal[i] >> 2);
            log_add(&r);
        }
    }
    drums_stop();
    delay_ms(300);
    audio_mute(1);
    leds_shutdown();
    enter_dfu(END_TIMEOUT);
}
