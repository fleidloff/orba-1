#include "imu.h"
#include "board.h"
#include "modal.h"

#define SPI3 0x40003C00u
#define SPI_CR1 REG(SPI3 + 0x00)
#define SPI_CR2 REG(SPI3 + 0x04)
#define SPI_SR REG(SPI3 + 0x08)
#define SPI_DR8 (*(volatile uint8_t *)(SPI3 + 0x0C))

#define WHO_AM_I 0x0F
#define CTRL1_XL 0x10
#define CTRL2_G 0x11
#define CTRL3_C 0x12
#define TAP_SRC 0x1C
#define STATUS_REG 0x1E
#define OUTX_L_XL 0x28
#define TAP_CFG 0x58
#define TAP_THS_6D 0x59
#define INT_DUR2 0x5A

static int byte(uint8_t out, uint8_t *in)
{
    uint32_t start = millis();
    while (!(SPI_SR & 2u))
        if (millis() - start > 2)
            return -1;
    SPI_DR8 = out;
    while (!(SPI_SR & 1u))
        if (millis() - start > 2)
            return -1;
    *in = SPI_DR8;
    return 0;
}

static int xfer(uint8_t reg, uint8_t *data, int n, int read)
{
    uint8_t in;
    GPIO_BSRR(GPIOA) = 1u << (4 + 16);
    int err = byte((uint8_t)(reg | (read ? 0x80 : 0)), &in);
    for (int i = 0; i < n && !err; i++) {
        err = byte(read ? 0 : data[i], &in);
        if (read)
            data[i] = in;
    }
    for (uint32_t start = millis(); SPI_SR & 1u << 7 && millis() - start < 2;) { /* BSY */
    }
    GPIO_BSRR(GPIOA) = 1u << 4;
    return err;
}

static uint8_t get(uint8_t reg)
{
    uint8_t v = 0;
    xfer(reg, &v, 1, 1);
    return v;
}

static void set(uint8_t reg, uint8_t v)
{
    xfer(reg, &v, 1, 0);
}

int imu_init(void)
{
    /* SPI3 as stock MX_SPI3_Init: mode 3, 8 bit; APB1 / 8 = 6.75 MHz (the chip allows 10 MHz). The flash (PA15) and
     * the PCM1748E (PB3) stay deselected. Pins PC10 SCK, PC11 MISO, PC12 MOSI, AF6. */
    RCC_APB1ENR |= 1u << 15;
    (void)RCC_APB1ENR;
    pin_out(GPIOA, 4, 1, PULL_NONE);
    pin_af(GPIOC, 10, 6, 0, PULL_NONE, 2);
    pin_af(GPIOC, 11, 6, 0, PULL_NONE, 2);
    pin_af(GPIOC, 12, 6, 0, PULL_NONE, 2);
    SPI_CR1 = 0;
    SPI_CR2 = 7u << 8 | 1u << 12;
    SPI_CR1 = 2u << 3 | 1u << 9 | 1u << 8 | 1u << 2 | 1u << 1 | 1u << 0;
    SPI_CR1 |= 1u << 6;

    set(CTRL3_C, 0x81); /* BOOT, SW_RESET */
    delay_ms(10);
    int who = 0;
    for (int i = 0; i < 10 && who != 0x69 && who != 0x6A; i++)
        who = get(WHO_AM_I);
    if (who != 0x69 && who != 0x6A)
        return 0;
    set(CTRL1_XL, 0x6F); /* 416 Hz, +-8 g (stock) */
    set(CTRL2_G, 0x64);  /* 416 Hz, 500 dps (stock) */
    set(CTRL3_C, get(CTRL3_C) | 4u);
    /* Not stock: the built-in tap detector on X, Y, Z. Threshold 8 x 0.25 g = 2 g; shock 2 x 8 / ODR, quiet
     * 1 x 4 / ODR. Bit 7 is INTERRUPTS_ENABLE on the DSL and TIMER_EN on the DS3; harmless on both. */
    set(TAP_CFG, 0x8E);
    set(TAP_THS_6D, 0x08);
    set(INT_DUR2, 0x06);
    return who;
}

int imu_accel(int16_t a[3])
{
    if (!(get(STATUS_REG) & 1u))
        return 0;
    uint8_t b[6];
    if (xfer(OUTX_L_XL, b, 6, 1))
        return 0;
    for (int i = 0; i < 3; i++)
        a[i] = (int16_t)(b[2 * i] | b[2 * i + 1] << 8);
    return 1;
}

int imu_tap(void)
{
    return get(TAP_SRC);
}

void imu_angles(const int16_t a[3], float *pitch, float *roll)
{
    float x = a[0], y = a[1], z = a[2];
    *pitch = m_atan2_deg(-x, m_sqrt(y * y + z * z));
    *roll = m_atan2_deg(y, z);
}
