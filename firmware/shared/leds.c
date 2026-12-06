#include "leds.h"
#include "board.h"

#define I2C3 0x40005C00u
#define I2C_CR1 REG(I2C3 + 0x00)
#define I2C_CR2 REG(I2C3 + 0x04)
#define I2C_TIMINGR REG(I2C3 + 0x10)
#define I2C_ISR REG(I2C3 + 0x18)
#define I2C_ICR REG(I2C3 + 0x1C)
#define I2C_TXDR REG(I2C3 + 0x28)
#define LED_ADDR 0x78

/* Pad -> physical LED. Stock maps pad n to LED (n + 1) % 8 (0x0800AE3A), then through table 0x0800DC26
 * {0, 7, 6, 5, 4, 3, 2, 1}: together 7 - n. All LEDs are RGB (0x0800DC2E). Checked on the Orba (M5). */
static const uint8_t phys[8] = {7, 6, 5, 4, 3, 2, 1, 0};
static uint8_t want[24], sent[24];
static float gain = 1.0f;

static int i2c_wait(uint32_t flag)
{
    for (uint32_t start = millis(); millis() - start < 3;) {
        uint32_t isr = I2C_ISR;
        if (isr & flag)
            return 0;
        if (isr & 1u << 4) { /* NACK */
            I2C_ICR = 1u << 4 | 1u << 5;
            STATUS->i2c_err++;
            return -1;
        }
    }
    STATUS->i2c_err++;
    I2C_CR1 = 0; /* PE off resets the state machine */
    I2C_CR1 = 1;
    return -1;
}

static void led_write(uint8_t reg, uint8_t val)
{
    I2C_CR2 = LED_ADDR | 2u << 16 | 1u << 25 | 1u << 13; /* 2 bytes, AUTOEND, START */
    if (i2c_wait(1u << 1))
        return;
    I2C_TXDR = reg;
    if (i2c_wait(1u << 1))
        return;
    I2C_TXDR = val;
    if (i2c_wait(1u << 5))
        return;
    I2C_ICR = 1u << 5;
    STATUS->i2c_ok++;
}

void leds_init(void)
{
    RCC_APB1ENR |= 1u << 23;
    (void)RCC_APB1ENR;
    pin_af(GPIOA, 8, 4, 1, PULL_UP, 3);
    pin_af(GPIOC, 9, 4, 1, PULL_UP, 3);
    I2C_CR1 = 0;
    I2C_TIMINGR = 0x20404768u; /* stock: 100 kHz at PCLK1 54 MHz */
    I2C_CR1 = 1;

    led_write(0x4F, 0); /* reset */
    led_write(0x00, 1); /* normal operation */
    led_write(0x4A, 0); /* global enable */
    led_write(0x4B, 1); /* 22 kHz PWM */
    for (uint8_t r = 0x2A; r <= 0x41; r++)
        led_write(r, 7); /* channel on, Imax/4, as stock */
    for (int i = 0; i < 24; i++) {
        want[i] = 0;
        sent[i] = 0xFF;
    }
    leds_flush();
    GPIO_BSRR(GPIOC) = 1u << 15; /* stock sets PC15 high after the LED init */
}

void led_rgb(int pad, uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t *c = &want[3 * phys[pad & 7]];
    c[0] = r;
    c[1] = g;
    c[2] = b;
}

void leds_off(void)
{
    for (int i = 0; i < 24; i++)
        want[i] = 0;
}

void leds_bar(int n, uint8_t r, uint8_t g, uint8_t b)
{
    for (int p = 0; p < 8; p++)
        led_rgb(p, p < n ? r : 0, p < n ? g : 0, p < n ? b : 0);
    leds_flush();
}

static void wait_release(void)
{
    for (uint32_t t0 = millis(); buttons() & 1u && millis() - t0 < 10000;) {
    }
}

void leds_ready(int n, uint8_t r, uint8_t g, uint8_t b)
{
    wait_release();
    for (uint32_t t0 = millis(); !(buttons() & 1u) && millis() - t0 < 120000;) {
        int on = (millis() - t0) / 400 % 2 == 0;
        leds_bar(n, on ? r : 0, on ? g : 0, on ? b : 0);
    }
    leds_bar(8, 120, 120, 120);
    wait_release();
    delay_ms(300);
    leds_bar(0, 0, 0, 0);
}

void leds_gain(float g)
{
    gain = g < 0 ? 0 : g > 1 ? 1 : g;
}

void leds_flush_max(int n)
{
    static int from;
    int changed = 0;
    for (int k = 0; k < 24 && changed < n; k++) {
        int i = (from + k) % 24;
        uint8_t v = (uint8_t)((float)want[i] * gain);
        if (v != sent[i]) {
            led_write((uint8_t)(0x05 + i), v);
            sent[i] = v;
            changed++;
            from = i + 1;
        }
    }
    if (changed)
        led_write(0x25, 0);
}

void leds_flush(void)
{
    leds_flush_max(24);
}

void leds_shutdown(void)
{
    leds_off();
    leds_flush();
    led_write(0x00, 0);
}
