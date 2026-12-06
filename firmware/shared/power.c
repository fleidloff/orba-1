#include "power.h"
#include "board.h"

#define ADC1 0x40012000u
#define ADC_SR(a) REG((a) + 0x00)
#define ADC_CR2(a) REG((a) + 0x08)
#define ADC_SMPR1(a) REG((a) + 0x0C)
#define ADC_SMPR2(a) REG((a) + 0x10)
#define ADC_SQR3(a) REG((a) + 0x34)
#define ADC_DR(a) REG((a) + 0x4C)
#define ADC_CCR REG(0x40012304u)
#define RESTART_MS 300000u

static uint32_t charge_at, low_count;
static int charged_once;

static void analog(uint32_t port, uint32_t pin)
{
    GPIO_PUPDR(port) &= ~(3u << 2 * pin);
    GPIO_MODER(port) |= 3u << 2 * pin;
}

void power_init(void)
{
    /* 0x080090CC: PD2 output with pull-down (board_init keeps it high: charger off), PC2 and PC3 inputs with pull-up.
     * 0x20012E68: PA9 input, PA10 output high, PB9 output low. PB1 is the USB-C CC line (PRD 0025 test 3c). */
    pin_in(GPIOC, 2, PULL_UP);
    pin_in(GPIOC, 3, PULL_UP);
    pin_in(GPIOA, 9, PULL_DOWN); /* PRD 0025: drains the USB power line when we leave the bus; stock has no pull */
    pin_out(GPIOA, 10, 1, PULL_UP);
    pin_out(GPIOB, 9, 0, PULL_DOWN);

    /* 0x200220B8: PC1 analog, ADC3 channel 11, 12 bit, PCLK2 / 6, 3 cycles; PC13 high (divider on), then 3 ms.
     * 0x20012FBC: PB0 (ADC1 channel 8), PB1 (ADC2 channel 9) analog. We read all three on ADC1 with 480 cycles:
     * with 3 cycles PC1 reads about 7 % low, the divider is slow (PRD 0015). */
    analog(GPIOC, 1);
    analog(GPIOB, 0);
    analog(GPIOB, 1);
    RCC_APB2ENR |= 1u << 8;
    (void)RCC_APB2ENR;
    ADC_CCR = 2u << 16;
    ADC_SMPR1(ADC1) = 7u << 3;
    ADC_SMPR2(ADC1) = 7u << 24 | 7u << 27;
    ADC_CR2(ADC1) = 1u;
    GPIO_BSRR(GPIOC) = 1u << 13;
    delay_ms(3);
}

uint32_t power_adc(uint32_t channel)
{
    ADC_SQR3(ADC1) = channel;
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) {
        ADC_SR(ADC1) = 0;
        ADC_CR2(ADC1) |= 1u << 30; /* SWSTART */
        for (uint32_t start = millis(); !(ADC_SR(ADC1) & 2u);)
            if (millis() - start > 2)
                return 0;
        sum += ADC_DR(ADC1);
    }
    return sum / 16u;
}

float power_battery(void)
{
    return (float)power_adc(11) * 0.0016125f;
}

int power_usb(void)
{
    return !(GPIO_IDR(GPIOC) & 1u << 2) && !(GPIO_IDR(GPIOB) & 1u << 9);
}

int power_charging(void)
{
    return !(GPIO_IDR(GPIOC) & 1u << 3);
}

int power_charger_on(void)
{
    return !(GPIO_IDR(GPIOD) & 1u << 2);
}

static void charger(int on)
{
    GPIO_BSRR(GPIOD) = on ? 1u << (2 + 16) : 1u << 2;
}

/* Stock 0x20022230. The stock firmware also waits until the USB state is known (a few seconds) before it
 * charges, and has an overtemperature flag that no code sets in 0.15.13. */
int power_task(float volts, int hold)
{
    int usb = power_usb() && !hold; /* PRD 0025 F13: as unplugged, so it charges at once when the hold ends */
    if (!usb || volts >= CHARGE_STOP) {
        charger(0);
        if (!usb)
            charged_once = 0; /* 0.15.13: charge at once after a new plug-in */
    } else if (volts < CHARGE_START && (!charged_once || millis() - charge_at > RESTART_MS)) {
        charger(1);
        charge_at = millis();
        charged_once = 1;
    }
    if (volts < BATTERY_OFF && !usb)
        low_count += 3;
    else
        low_count = low_count < 2 ? 0 : low_count - 1;
    return low_count > 30;
}

/* As stock 0x2002CB90 (it leaves the charger alone). PB15 low turns the Orba off also on USB, charging or not
 * (measured), so this returns only if the latch fails. */
void power_off(void)
{
    motor(0);
    GPIO_BSRR(GPIOB) = 1u << 6 | 1u << (7 + 16); /* amplifier muted and off, as stock 0x2002CB90 */
    GPIO_BSRR(GPIOB) = 1u << (15 + 16);
    delay_ms(2000);
}
