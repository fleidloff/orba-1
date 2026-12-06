/* PRD 0002 M7: IMU and haptic motor. Self-paced: before each step n, n blue LEDs blink; press and release Vol+ to
 * start it (all LEDs flash white). The n LEDs stay on during the step.
 * 1 (5 s) the Orba lies still, pads up. 2 (10 s) knock on the body (not the pads), about once a second.
 * 3 (10 s) play the pads, soft and hard. 4 (5 s) the motor runs at 100 %, hands off.
 * 5 (15 s) tilt forward and back, then roll left and right, as far as you would play.
 * 6 motor ramp, 5 % more every 1.5 s: press Vol+ when you first feel it.
 * 7 three strengths (low, medium, high), 1 s on, 1 s off, two rounds: only feel.
 * 8 pulses at 100 % of 5, 10, 20, 30, 50, 80 ms, 2 s apart: press Vol+ at the first one you feel.
 * Steps 2-4 log every accelerometer sample to build/device/log_24.csv. Status block: debug[0] WHO_AM_I,
 * [1..3] resting X, Y, Z (mg + 10000), [4] resting noise (largest change, mg), [5..7] largest change from rest (mg) in
 * steps 2, 3, 4, [8..10] single taps the chip counted in steps 2, 3, 4, [11..14] smallest and largest pitch, smallest
 * and largest roll (0.1 degree + 10000), [15] motor start duty (%), [16] shortest felt pulse (ms). */
#include "board.h"
#include "imu.h"
#include "leds.h"

struct rec {
    uint16_t ms;
    uint8_t step, tap;
    int16_t a[3];
};

static int32_t rest[3];
static uint32_t vol_up_was;

static void flash(int step)
{
    leds_ready(step, 0, 0, 60);
    leds_bar(step, 0, 0, 60);
}

static int vol_up_pressed(void)
{
    uint32_t b = buttons() & 1u;
    int pressed = b && !vol_up_was;
    vol_up_was = b;
    return pressed;
}

static uint32_t change(const int16_t a[3])
{
    uint32_t m = 0;
    for (int i = 0; i < 3; i++) {
        int32_t d = a[i] - rest[i];
        uint32_t u = (uint32_t)(d < 0 ? -d : d);
        m = u > m ? u : m;
    }
    return (uint32_t)((float)m * IMU_MG_PER_LSB);
}

/* Steps 2-4: largest change from rest, single taps (rising edges of TAP_SRC bit 5), every sample logged. */
static void watch(int step, uint32_t ms, uint32_t *peak, uint32_t *taps)
{
    uint32_t t0 = millis();
    int was = 0;
    int16_t a[3];
    while (millis() - t0 < ms) {
        if (!imu_accel(a))
            continue;
        int src = imu_tap();
        int single = (src >> 5) & 1;
        *taps += (uint32_t)(single && !was);
        was = single;
        uint32_t c = change(a);
        *peak = c > *peak ? c : *peak;
        struct rec r = {(uint16_t)(millis() - t0), (uint8_t)step, (uint8_t)src, {a[0], a[1], a[2]}};
        log_add(&r);
    }
}

int main(void)
{
    board_init(24);
    leds_init();
    int who = imu_init();
    STATUS->debug[0] = (uint32_t)who;
    log_init(sizeof(struct rec));
    if (!who) {
        leds_bar(8, 200, 0, 0);
        delay_ms(2000);
        leds_shutdown();
        enter_dfu(END_TIMEOUT);
    }

    int16_t a[3];
    flash(1);
    int32_t sum[3] = {0, 0, 0}, n = 0;
    for (uint32_t t0 = millis(); millis() - t0 < 5000;)
        if (imu_accel(a) && millis() - t0 > 1000) {
            for (int i = 0; i < 3; i++)
                sum[i] += a[i];
            n++;
        }
    for (int i = 0; i < 3; i++) {
        rest[i] = n ? sum[i] / n : 0;
        STATUS->debug[1 + i] = (uint32_t)((int32_t)((float)rest[i] * IMU_MG_PER_LSB) + 10000);
    }
    uint32_t noise = 0;
    for (uint32_t t0 = millis(); millis() - t0 < 500;)
        if (imu_accel(a)) {
            uint32_t c = change(a);
            noise = c > noise ? c : noise;
        }
    STATUS->debug[4] = noise;

    uint32_t peak[3] = {0, 0, 0}, taps[3] = {0, 0, 0};
    flash(2);
    watch(2, 10000, &peak[0], &taps[0]);
    flash(3);
    watch(3, 10000, &peak[1], &taps[1]);
    flash(4);
    motor(100);
    watch(4, 5000, &peak[2], &taps[2]);
    motor(0);
    for (int i = 0; i < 3; i++) {
        STATUS->debug[5 + i] = peak[i];
        STATUS->debug[8 + i] = taps[i];
    }

    flash(5);
    float pmin = 1000, pmax = -1000, rmin = 1000, rmax = -1000;
    for (uint32_t t0 = millis(); millis() - t0 < 15000;)
        if (imu_accel(a)) {
            float p, r;
            imu_angles(a, &p, &r);
            pmin = p < pmin ? p : pmin;
            pmax = p > pmax ? p : pmax;
            rmin = r < rmin ? r : rmin;
            rmax = r > rmax ? r : rmax;
        }
    STATUS->debug[11] = (uint32_t)(int32_t)(pmin * 10.0f + 10000.0f);
    STATUS->debug[12] = (uint32_t)(int32_t)(pmax * 10.0f + 10000.0f);
    STATUS->debug[13] = (uint32_t)(int32_t)(rmin * 10.0f + 10000.0f);
    STATUS->debug[14] = (uint32_t)(int32_t)(rmax * 10.0f + 10000.0f);

    flash(6);
    vol_up_was = buttons() & 1u;
    uint32_t start_duty = 0;
    for (uint32_t duty = 5; duty <= 100 && !start_duty; duty += 5) {
        motor(duty);
        leds_bar((int)(duty * 8 / 100), 0, 60, 0);
        for (uint32_t t0 = millis(); millis() - t0 < 1500 && !start_duty;)
            if (vol_up_pressed())
                start_duty = duty;
    }
    motor(0);
    STATUS->debug[15] = start_duty;

    flash(7);
    uint32_t low = start_duty ? start_duty + 10 : 50, levels[3] = {low > 100 ? 100 : low, (low + 100) / 2, 100};
    for (int round = 0; round < 2; round++)
        for (int k = 0; k < 3; k++) {
            leds_bar(k + 1, 0, 60, 0);
            motor(levels[k]);
            delay_ms(1000);
            motor(0);
            delay_ms(1000);
        }

    flash(8);
    static const uint16_t pulse[] = {5, 10, 20, 30, 50, 80};
    vol_up_was = buttons() & 1u;
    uint32_t felt = 0;
    for (int k = 0; k < 6 && !felt; k++) {
        leds_bar(k + 1, 0, 60, 0);
        motor(100);
        delay_ms(pulse[k]);
        motor(0);
        for (uint32_t t0 = millis(); millis() - t0 < 2000 && !felt;)
            if (vol_up_pressed())
                felt = pulse[k];
    }
    STATUS->debug[16] = felt;

    leds_shutdown();
    enter_dfu(END_TIMEOUT);
}
