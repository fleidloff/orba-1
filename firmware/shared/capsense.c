#include "capsense.h"
#include "board.h"

#define SPI1 0x40013000u
#define SPI_CR1 REG(SPI1 + 0x00)
#define SPI_CR2 REG(SPI1 + 0x04)
#define SPI_SR REG(SPI1 + 0x08)
#define SPI_DR8 (*(volatile uint8_t *)(SPI1 + 0x0C))
#define FRAME 100

#define SYSCFG_EXTICR4 REG(0x40013800u + 0x14)
#define EXTI 0x40013C00u
#define EXTI_IMR REG(EXTI + 0x00)
#define EXTI_RTSR REG(EXTI + 0x08)
#define EXTI_PR REG(EXTI + 0x14)

static volatile uint32_t edges;

/* Stock 0x20013E48: sensor group g (3 sensors) belongs to logical pad pad_of_group[g] (table 0x0800DAEF). */
static const uint8_t pad_of_group[8] = {5, 6, 7, 0, 1, 2, 3, 4};

void capsense_init(void)
{
    RCC_APB2ENR |= 1u << 12;
    (void)RCC_APB2ENR;
    pin_out(GPIOB, 2, 1, PULL_NONE);
    pin_in(GPIOB, 12, PULL_DOWN);
    pin_af(GPIOA, 5, 5, 0, PULL_NONE, 2);
    pin_af(GPIOA, 6, 5, 0, PULL_NONE, 2);
    pin_af(GPIOA, 7, 5, 0, PULL_NONE, 2);
    /* Stock MX_SPI1_Init: master, mode 3, 8 bit, software NSS, APB2 / 32 = 3.4 MHz. */
    SPI_CR1 = 0;
    SPI_CR2 = 7u << 8 | 1u << 12; /* 8-bit data, RXNE at 8 bits */
    SPI_CR1 = 4u << 3 | 1u << 9 | 1u << 8 | 1u << 2 | 1u << 1 | 1u << 0;
    SPI_CR1 |= 1u << 6;

    /* Stock 0x20013F04: reset pulse on PC4 (open drain), then wait for the chip to start. */
    GPIO_BSRR(GPIOC) = 1u << (4 + 16);
    delay_ms(10);
    GPIO_BSRR(GPIOC) = 1u << 4;
    delay_ms(100);

    /* Stock 0x20014064 reads on an interrupt at the PB12 rising edge. PB12 is high most of the time and dips low only
     * briefly before a new frame: polled once per main-loop pass (up to 1.6 ms), 4 % of the edges were missed and
     * frames came up to 15 ms apart (PRD 0003, M5). EXTI line 12 on port B, rising edge, IRQ 40. */
    RCC_APB2ENR |= 1u << 14; /* SYSCFG */
    (void)RCC_APB2ENR;
    SYSCFG_EXTICR4 = (SYSCFG_EXTICR4 & ~0xFu) | 1u;
    EXTI_RTSR |= 1u << 12;
    EXTI_PR = 1u << 12;
    EXTI_IMR |= 1u << 12;
    NVIC_ISER(40 / 32) = 1u << (40 % 32);

    /* The chip still starts after that: the first frame showed a false 250 on one sensor, then no frame for 50 ms,
     * at every start (PRD 0003, M2). Drop the frames of the first 500 ms. */
    struct cap_frame f;
    for (uint32_t t0 = millis(); millis() - t0 < 500;)
        capsense_read(&f);
}

static int xfer(uint8_t *rx)
{
    for (int i = 0; i < FRAME; i++) {
        uint32_t start = millis();
        while (!(SPI_SR & 2u))
            if (millis() - start > 2)
                return -1;
        SPI_DR8 = 0; /* the stock firmware sends zeros: command 0 = read */
        while (!(SPI_SR & 1u))
            if (millis() - start > 2)
                return -1;
        rx[i] = SPI_DR8;
    }
    while (SPI_SR & 1u << 7) { /* BSY */
    }
    return 0;
}

int capsense_frame(struct cap_frame *f)
{
    uint8_t rx[FRAME];
    GPIO_BSRR(GPIOB) = 1u << (2 + 16);
    int err = xfer(rx);
    GPIO_BSRR(GPIOB) = 1u << 2;
    if (err) {
        STATUS->cap_err++;
        return 0;
    }
    for (int i = 0; i < CAP_SENSORS; i++) {
        uint16_t s = (uint16_t)(rx[2 * i] << 8 | rx[2 * i + 1]);
        f->signal[i] = s > 9 && s - 10 < 1200 ? (uint16_t)(s - 10) : 0;
        f->raw[i] = (uint16_t)(rx[50 + 2 * i] << 8 | rx[51 + 2 * i]);
    }
    STATUS->cap_frames++;
    return 1;
}

void exti15_10_irq(void)
{
    EXTI_PR = 1u << 12;
    edges++;
}

/* Stock 0x20014064: read after a PB12 rising edge, and every 50 ms. */
int capsense_read(struct cap_frame *f)
{
    static uint32_t seen, last;
    uint32_t e = edges;
    if (e == seen && millis() - last < 50)
        return 0;
    seen = e;
    last = millis();
    return capsense_frame(f);
}

int capsense_pad(int sensor)
{
    return sensor >= 24 ? CAP_CENTER : pad_of_group[sensor / 3];
}
