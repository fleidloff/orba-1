/* Orba 1 board support: registers, clock, pins, time, status block, way back to DFU. See spec/hardware/hardware.md. */
#pragma once
#include <stdint.h>

#define REG(addr) (*(volatile uint32_t *)(addr))

#define RCC 0x40023800u
#define RCC_CR REG(RCC + 0x00)
#define RCC_PLLCFGR REG(RCC + 0x04)
#define RCC_CFGR REG(RCC + 0x08)
#define RCC_AHB2RSTR REG(RCC + 0x14)
#define RCC_AHB1ENR REG(RCC + 0x30)
#define RCC_APB1ENR REG(RCC + 0x40)
#define RCC_APB2ENR REG(RCC + 0x44)
#define RCC_CSR REG(RCC + 0x74)
#define RCC_PLLI2SCFGR REG(RCC + 0x84)
#define RCC_DCKCFGR1 REG(RCC + 0x8C)
#define RCC_DCKCFGR2 REG(RCC + 0x90)

#define GPIOA 0x40020000u
#define GPIOB 0x40020400u
#define GPIOC 0x40020800u
#define GPIOD 0x40020C00u
#define GPIO_MODER(p) REG((p) + 0x00)
#define GPIO_OTYPER(p) REG((p) + 0x04)
#define GPIO_OSPEEDR(p) REG((p) + 0x08)
#define GPIO_PUPDR(p) REG((p) + 0x0C)
#define GPIO_IDR(p) REG((p) + 0x10)
#define GPIO_BSRR(p) REG((p) + 0x18)
#define GPIO_AFR(p, pin) REG((p) + 0x20 + 4 * ((pin) >> 3))

#define TIM3 0x40000400u
#define TIM3_CR1 REG(TIM3 + 0x00)
#define TIM3_EGR REG(TIM3 + 0x14)
#define TIM3_CCMR1 REG(TIM3 + 0x18)
#define TIM3_CCMR2 REG(TIM3 + 0x1C)
#define TIM3_CCER REG(TIM3 + 0x20)
#define TIM3_PSC REG(TIM3 + 0x28)
#define TIM3_ARR REG(TIM3 + 0x2C)
#define TIM3_CCR1 REG(TIM3 + 0x34)
#define TIM3_CCR3 REG(TIM3 + 0x3C)
#define TIM3_TOP 2047u

#define NVIC_ISER(n) REG(0xE000E100 + 4 * (n))
#define NVIC_ICER(n) REG(0xE000E180 + 4 * (n))
#define NVIC_ICPR(n) REG(0xE000E280 + 4 * (n))
#define DWT_CYCCNT REG(0xE0001004)

enum { PULL_NONE, PULL_UP, PULL_DOWN };
/* END_HANG: the watchdog reset a hung image. END_CRASHES: a crash test build after 3 restarts in a row. */
enum { END_TIMEOUT = 1, END_BUTTON = 2, END_FAULT = 3, END_CLOCK = 4, END_HANG = 5, END_CRASHES = 6 };

/* Top 256 bytes of RAM. It survives the jump into the ROM and a reset (not a power cycle):
 * python3 tools/read_status.py. restarts: crash restarts in a row (PRD 0004 F11), crash: END_FAULT or END_HANG of
 * the last one, fault_pc its address (a fault only). */
struct status {
    uint32_t magic, image, end, fault_pc, boots, ms;
    uint32_t i2c_ok, i2c_err, audio_blocks, audio_err, isr_max_cycles, hw;
    uint32_t hp_seen, buttons_seen, pads_seen, cap_frames, cap_err, restarts, crash;
    uint32_t debug[45];
};
#define STATUS ((volatile struct status *)0x2003FF00u)

/* Test log in SRAM1 below the status block; it also survives the jump into the ROM. tools/read_status.py reads it. */
struct log {
    uint32_t magic, image, rec_size, count;
    uint8_t data[];
};
#define LOG ((volatile struct log *)0x20020000u)
#define LOG_BYTES (0x2003FF00u - 0x20020000u - 16u)

void board_init(uint32_t image);
uint32_t millis(void);
void delay_ms(uint32_t ms);
uint32_t buttons(void);
void motor(uint32_t percent); /* haptic motor, TIM3 CH1 PWM: 0 = off */
void log_init(uint32_t rec_size);
int log_add(const void *rec); /* 0 when the log is full */
void pin_out(uint32_t port, uint32_t pin, int level, int pull);
void pin_in(uint32_t port, uint32_t pin, int pull);
void pin_af(uint32_t port, uint32_t pin, uint32_t af, int open_drain, int pull, uint32_t speed);
__attribute__((noreturn)) void enter_dfu(uint32_t why);
/* The independent watchdog (PRD 0004 F11): about 2 s, it cannot be stopped. Never start it in an image that
 * enters DFU afterwards: the ROM would be reset. */
void watchdog_start(void);
void watchdog_feed(void);
void *memcpy(void *d, const void *s, unsigned n);
int memcmp(const void *a, const void *b, unsigned n);
