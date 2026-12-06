#include "board.h"

#define PWR_CR1 REG(0x40007000)
#define PWR_CSR1 REG(0x40007004)
#define FLASH_ACR REG(0x40023C00)
#define SYST_CSR REG(0xE000E010)
#define SYST_RVR REG(0xE000E014)
#define SYST_CVR REG(0xE000E018)
#define SCB_VTOR REG(0xE000ED08)
#define SCB_CCR REG(0xE000ED14)
#define SCB_AIRCR REG(0xE000ED0C)
#define SCB_ICIALLU REG(0xE000EF50)
#define DEMCR REG(0xE000EDFC)
#define DWT_CTRL REG(0xE0001000)
#define DWT_LAR REG(0xE0001FB0)
#define IWDG_KR REG(0x40003000)
#define IWDG_PR REG(0x40003004)
#define IWDG_RLR REG(0x40003008)
#define IWDG_SR REG(0x4000300C)
#define SYSMEM 0x1FF00000u /* ROM bootloader, STM32F72x/F73x (AN2606) */
#define MAGIC 0x4F524241u  /* "ORBA" */

extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
int main(void);
void reset_handler(void);
void irq_default(void);
void systick_irq(void);
void dma2_stream6_irq(void) __attribute__((weak, alias("irq_default")));
void exti15_10_irq(void) __attribute__((weak, alias("irq_default")));
void otg_fs_irq(void) __attribute__((weak, alias("irq_default")));

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Woverride-init"
__attribute__((section(".vectors"), used)) static const void *vectors[16 + 98] = {
    [0] = &_estack,
    [1] = reset_handler,
    [2 ... 16 + 97] = irq_default,
    [15] = systick_irq,
    [16 + 40] = exti15_10_irq,
    [16 + 67] = otg_fs_irq,
    [16 + 69] = dma2_stream6_irq,
};
#pragma GCC diagnostic pop

static volatile uint32_t ticks;

/* The ROM's DFU "leave" may not load MSP from our table. The FPU must be on before any float code. */
__attribute__((naked)) void reset_handler(void)
{
    __asm volatile("cpsid i\n"
                   "ldr sp, =_estack\n"
                   "ldr r0, =0xE000ED88\n"
                   "ldr r1, [r0]\n"
                   "orr r1, r1, #(0xF << 20)\n"
                   "str r1, [r0]\n"
                   "dsb\n"
                   "isb\n"
                   "b start_c");
}

__attribute__((used, noreturn)) void start_c(void)
{
    for (uint32_t *s = &_sidata, *d = &_sdata; d < &_edata;)
        *d++ = *s++;
    for (uint32_t *d = &_sbss; d < &_ebss;)
        *d++ = 0;
    main();
    enter_dfu(END_TIMEOUT);
}

__attribute__((noreturn)) static void fault_exit(void)
{
    enter_dfu(END_FAULT);
}

/* Test images: return from the exception into fault_exit, so the jump into the ROM happens in thread mode.
 * The daily image (PRD 0004 F11): mute and reset; board_init counts the restart. */
void irq_default(void)
{
    uint32_t *sp;
    __asm volatile("mrs %0, msp" : "=r"(sp));
    STATUS->fault_pc = sp[6];
#ifdef DAILY
    (void)fault_exit;
    STATUS->end = END_FAULT;
    GPIO_BSRR(GPIOB) = 1u << 6 | 1u << (7 + 16); /* amplifier muted and off */
    SCB_AIRCR = 0x05FA0004u;                     /* SYSRESETREQ */
    for (;;) {
    }
#else
    sp[6] = (uint32_t)fault_exit;
    sp[7] = 1u << 24;
#endif
}

void systick_irq(void)
{
    STATUS->ms = ++ticks;
}

uint32_t millis(void)
{
    return ticks;
}

void delay_ms(uint32_t ms)
{
    uint32_t start = ticks;
    while (ticks - start < ms) {
    }
}

static int wait_set(volatile uint32_t *reg, uint32_t mask, uint32_t want)
{
    for (uint32_t n = 0; n < 2000000; n++)
        if ((*reg & mask) == want)
            return 0;
    return -1;
}

static void clock_hsi(void)
{
    RCC_CR |= 1u;
    wait_set(&RCC_CR, 2u, 2u);
    RCC_CFGR &= ~3u;
    wait_set(&RCC_CFGR, 0xCu, 0);
    RCC_CFGR = 0;
}

/* As stock SystemClock_Config (0x080005E4): HSE 25 MHz, SYSCLK 216 MHz, APB1 54 MHz, APB2 108 MHz.
 * PLLI2S 430 / Q 5 / DIVQ 7 = 12.29 MHz for SAI2 (256 x 48 kHz). */
static void clock_init(void)
{
    clock_hsi(); /* the ROM may have left the PLL on and selected */
    RCC_CR &= ~(1u << 24 | 1u << 26);
    wait_set(&RCC_CR, 1u << 25 | 1u << 27, 0);

    RCC_APB1ENR |= 1u << 28; /* PWR */
    PWR_CR1 |= 3u << 14;     /* voltage scale 1 */
    RCC_CR |= 1u << 16;      /* HSE on */
    if (wait_set(&RCC_CR, 1u << 17, 1u << 17))
        enter_dfu(END_CLOCK);
    RCC_PLLCFGR = 25u | 432u << 6 | 0u << 16 | 1u << 22 | 9u << 24;
    RCC_CR |= 1u << 24;
    if (wait_set(&RCC_CR, 1u << 25, 1u << 25))
        enter_dfu(END_CLOCK);
    PWR_CR1 |= 1u << 16; /* overdrive */
    wait_set(&PWR_CSR1, 1u << 16, 1u << 16);
    PWR_CR1 |= 1u << 17;
    wait_set(&PWR_CSR1, 1u << 17, 1u << 17);
    FLASH_ACR = 7u | 1u << 8 | 1u << 9; /* 7 wait states, prefetch, ART */
    RCC_CFGR = 5u << 10 | 4u << 13 | 2u;
    if (wait_set(&RCC_CFGR, 0xCu, 0x8u))
        enter_dfu(END_CLOCK);

    RCC_PLLI2SCFGR = 430u << 6 | 5u << 24 | 2u << 28;
    RCC_CR |= 1u << 26;
    if (wait_set(&RCC_CR, 1u << 27, 1u << 27))
        enter_dfu(END_CLOCK);
    RCC_DCKCFGR1 = (RCC_DCKCFGR1 & ~(0x1Fu | 3u << 22)) | 6u | 1u << 22; /* DIVQ 7, SAI2 from PLLI2S */
    RCC_DCKCFGR2 &= ~(3u << 20);                                        /* I2C3 from PCLK1 */

    SCB_ICIALLU = 0;
    __asm volatile("dsb\n isb");
    SCB_CCR |= 1u << 17; /* I-cache; the D-cache stays off, so DMA buffers need no maintenance */
    __asm volatile("dsb\n isb");
}

void pin_out(uint32_t port, uint32_t pin, int level, int pull)
{
    GPIO_BSRR(port) = level ? 1u << pin : 1u << (pin + 16);
    GPIO_PUPDR(port) = (GPIO_PUPDR(port) & ~(3u << 2 * pin)) | (uint32_t)pull << 2 * pin;
    GPIO_MODER(port) = (GPIO_MODER(port) & ~(3u << 2 * pin)) | 1u << 2 * pin;
}

void pin_in(uint32_t port, uint32_t pin, int pull)
{
    GPIO_PUPDR(port) = (GPIO_PUPDR(port) & ~(3u << 2 * pin)) | (uint32_t)pull << 2 * pin;
    GPIO_MODER(port) &= ~(3u << 2 * pin);
}

void pin_af(uint32_t port, uint32_t pin, uint32_t af, int open_drain, int pull, uint32_t speed)
{
    uint32_t sh = 4 * (pin & 7);
    GPIO_AFR(port, pin) = (GPIO_AFR(port, pin) & ~(0xFu << sh)) | af << sh;
    if (open_drain)
        GPIO_OTYPER(port) |= 1u << pin;
    GPIO_OSPEEDR(port) = (GPIO_OSPEEDR(port) & ~(3u << 2 * pin)) | speed << 2 * pin;
    GPIO_PUPDR(port) = (GPIO_PUPDR(port) & ~(3u << 2 * pin)) | (uint32_t)pull << 2 * pin;
    GPIO_MODER(port) = (GPIO_MODER(port) & ~(3u << 2 * pin)) | 2u << 2 * pin;
}

/* Stock MX_GPIO_Init (0x08000374) levels, except the SPI3 chip selects stay high (deselected). */
static void stock_pins(void)
{
    RCC_AHB1ENR |= 0xFu; /* GPIOA-D */
    (void)RCC_AHB1ENR;
    pin_out(GPIOC, 13, 0, PULL_NONE);
    pin_out(GPIOC, 15, 0, PULL_NONE);
    pin_out(GPIOC, 14, 1, PULL_UP);
    GPIO_OTYPER(GPIOC) |= 1u << 4;
    pin_out(GPIOC, 4, 1, PULL_UP);
    pin_out(GPIOA, 4, 1, PULL_NONE);
    pin_out(GPIOA, 10, 1, PULL_NONE);
    pin_out(GPIOA, 15, 1, PULL_NONE);
    pin_out(GPIOB, 2, 0, PULL_NONE);
    pin_out(GPIOB, 3, 1, PULL_NONE);
    pin_out(GPIOB, 6, 0, PULL_NONE);
    pin_out(GPIOB, 7, 0, PULL_NONE);
    pin_out(GPIOB, 9, 0, PULL_NONE);
    pin_out(GPIOB, 13, 0, PULL_NONE);
    pin_out(GPIOB, 14, 0, PULL_DOWN);
    pin_out(GPIOB, 15, 1, PULL_NONE);
    pin_out(GPIOD, 2, 1, PULL_DOWN); /* charger off: stock 0x08000220 drives PD2 low only to charge */
    pin_in(GPIOC, 2, PULL_NONE);
    pin_in(GPIOC, 3, PULL_NONE);
    pin_in(GPIOB, 5, PULL_UP);
    pin_in(GPIOC, 7, PULL_UP);
    pin_in(GPIOB, 8, PULL_UP);
}

/* TIM3 is shared: CH1 the haptic motor (PC6), CH3 the analog volume (PC8). Stock 0x2001510C: 54 MHz / 2 / 2048. */
static void tim3_init(void)
{
    RCC_APB1ENR |= 1u << 1;
    (void)RCC_APB1ENR;
    TIM3_PSC = 1;
    TIM3_ARR = TIM3_TOP;
    TIM3_CCR1 = 0;
    TIM3_CCR3 = 0;
    TIM3_CCMR1 = 0x68u; /* CH1 PWM mode 1, preload */
    TIM3_CCMR2 = 0x68u; /* CH3 */
    TIM3_CCER = 1u | 1u << 8;
    TIM3_EGR = 1;
    TIM3_CR1 = 1u << 7 | 1u;
    pin_af(GPIOC, 6, 2, 0, PULL_NONE, 0);
}

/* HW version strap on PA3, read as stock 0x0800B6F0 does: 0 floating, 1 tied low, 2 tied high. */
static uint32_t hw_version(void)
{
    pin_in(GPIOA, 3, PULL_UP);
    delay_ms(1);
    uint32_t up = GPIO_IDR(GPIOA) >> 3 & 1;
    pin_in(GPIOA, 3, PULL_DOWN);
    delay_ms(1);
    uint32_t down = GPIO_IDR(GPIOA) >> 3 & 1;
    pin_in(GPIOA, 3, PULL_NONE);
    return up && !down ? 0 : !up && !down ? 1 : up && down ? 2 : 0xFF;
}

void board_init(uint32_t image)
{
    /* After a reset PB15 floats: drive the power latch high first (PRD 0004 F11, a restart on battery). */
    RCC_AHB1ENR |= 1u << 1;
    (void)RCC_AHB1ENR;
    pin_out(GPIOB, 15, 1, PULL_NONE);
    SCB_VTOR = 0x08000000u;
    SYST_CSR = 0;
    for (int i = 0; i < 8; i++) {
        NVIC_ICER(i) = 0xFFFFFFFFu;
        NVIC_ICPR(i) = 0xFFFFFFFFu;
    }
    /* A crash restart: the watchdog (IWDGRSTF), or the reset of irq_default (SFTRSTF and END_FAULT). A power-on
     * or a DFU "leave" (a jump, no reset) starts the count again. */
    uint32_t csr = RCC_CSR;
    RCC_CSR = csr | 1u << 24; /* RMVF: clear the flags for the next start */
    int valid = STATUS->magic == MAGIC;
    uint32_t crash = csr & 1u << 29                                     ? END_HANG
                     : valid && csr & 1u << 28 && STATUS->end == END_FAULT ? END_FAULT
                                                                         : 0;
    uint32_t boots = valid ? STATUS->boots + 1 : 1, restarts = crash ? STATUS->restarts + 1 : 0;
    uint32_t fault_pc = crash == END_FAULT ? STATUS->fault_pc : 0;
    volatile uint32_t *st = (volatile uint32_t *)STATUS;
    for (unsigned i = 0; i < sizeof(struct status) / 4; i++)
        st[i] = 0;
    STATUS->magic = MAGIC;
    STATUS->image = image;
    STATUS->boots = boots;
    STATUS->restarts = restarts;
    STATUS->crash = crash;
    STATUS->fault_pc = fault_pc;

    clock_init();
    DEMCR |= 1u << 24;
    DWT_LAR = 0xC5ACCE55u;
    DWT_CTRL |= 1u;
    SYST_RVR = 216000 - 1;
    SYST_CVR = 0;
    SYST_CSR = 7; /* processor clock, interrupt, on */
    __asm volatile("cpsie i");

    stock_pins();
    tim3_init();
    STATUS->hw = hw_version();
}

/* PB5, PC7, PB8: power, volume up, volume down (order unknown), active low. */
uint32_t buttons(void)
{
    uint32_t b = (!(GPIO_IDR(GPIOB) & 1u << 5)) | (!(GPIO_IDR(GPIOC) & 1u << 7)) << 1 |
                 (!(GPIO_IDR(GPIOB) & 1u << 8)) << 2;
    STATUS->buttons_seen |= b;
    return b;
}

/* Stock 0x2002DCF8 uses 1000 + 20 x velocity (of 2047) for 50 ms, and 2047 for other events. */
void motor(uint32_t percent)
{
    TIM3_CCR1 = (percent > 100 ? 100 : percent) * TIM3_TOP / 100;
}

void log_init(uint32_t rec_size)
{
    LOG->magic = 0;
    LOG->image = STATUS->image;
    LOG->rec_size = rec_size;
    LOG->count = 0;
    LOG->magic = MAGIC;
}

int log_add(const void *rec)
{
    uint32_t n = LOG->count, size = LOG->rec_size;
    if ((n + 1) * size > LOG_BYTES)
        return 0;
    memcpy((void *)&LOG->data[n * size], rec, size);
    LOG->count = n + 1;
    return 1;
}

/* A reset would boot flash again (BOOT0 is high): jump into the ROM, as after a reset. RAM stays intact. */
__attribute__((noreturn)) void enter_dfu(uint32_t why)
{
    __asm volatile("cpsid i");
    STATUS->end = why;
    SYST_CSR = 0;
    GPIO_BSRR(GPIOB) = 1u << 6 | 1u << (7 + 16); /* amplifier muted and off, as stock power-off */
    motor(0);
    REG(0x40015C24) &= ~(1u << 16);  /* SAI2 B off */
    REG(0x400264A0) &= ~1u;          /* DMA2 stream 6 off */
    clock_hsi();
    RCC_CR &= ~(1u << 24 | 1u << 26 | 1u << 28 | 1u << 16); /* PLL, PLLI2S, PLLSAI, HSE off */
    RCC_PLLCFGR = 0x24003010u;
    PWR_CR1 &= ~(1u << 17); /* overdrive off: switch first, then the regulator */
    PWR_CR1 &= ~(1u << 16);
    RCC_AHB2RSTR |= 1u << 7;           /* USB OTG FS back to reset state */
    RCC_AHB2RSTR &= ~(1u << 7);
    for (int i = 0; i < 8; i++) {
        NVIC_ICER(i) = 0xFFFFFFFFu;
        NVIC_ICPR(i) = 0xFFFFFFFFu;
    }
    SCB_VTOR = SYSMEM;
    __asm volatile("msr msp, %0\n cpsie i\n bx %1" : : "r"(REG(SYSMEM)), "r"(REG(SYSMEM + 4)));
    __builtin_unreachable();
}

/* LSI (17-47 kHz, typical 32 kHz) / 64, 1000 counts: 2 s, 1.4 s at the least. A settings erase stalls the CPU
 * for 0.47 s (measured, ADR 0011), so the main loop can feed it before and after. */
void watchdog_start(void)
{
    IWDG_KR = 0xCCCCu;
    IWDG_KR = 0x5555u;
    IWDG_PR = 4u;
    IWDG_RLR = 999u;
    for (uint32_t start = millis(); IWDG_SR && millis() - start < 100;) {
    }
    IWDG_KR = 0xAAAAu;
}

void watchdog_feed(void)
{
    IWDG_KR = 0xAAAAu;
}

/* GCC may emit calls to these even with -ffreestanding (zero-initialised arrays, struct copies). used: LTO (ADR 0010)
 * emits such calls after it has dropped the functions nobody called yet. */
__attribute__((used)) void *memset(void *d, int c, unsigned n)
{
    uint8_t *p = d;
    while (n--)
        *p++ = (uint8_t)c;
    return d;
}

__attribute__((used)) int memcmp(const void *a, const void *b, unsigned n)
{
    const uint8_t *p = a, *q = b;
    for (; n--; p++, q++)
        if (*p != *q)
            return *p < *q ? -1 : 1;
    return 0;
}

__attribute__((used)) void *memcpy(void *d, const void *s, unsigned n)
{
    uint8_t *p = d;
    const uint8_t *q = s;
    while (n--)
        *p++ = *q++;
    return d;
}

/* Looper PRD 0003: the bank of patterns moves its notes. */
__attribute__((used)) void *memmove(void *d, const void *s, unsigned n)
{
    uint8_t *p = d;
    const uint8_t *q = s;
    if (p <= q)
        return memcpy(d, s, n);
    while (n--)
        p[n] = q[n];
    return d;
}
