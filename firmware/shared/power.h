/* Battery, charger and power latch, as the stock firmware 0.15.13 uses them. See hardware.md, Power and charger. */
#pragma once
#include <stdint.h>

#define BATTERY_OFF 3.695f    /* stock: power off below this, without USB */
#define CHARGE_START 3.92f    /* stock: charger on below this, at most every 5 minutes */
#define CHARGE_STOP 4.12f     /* stock: charger off at or above this */

void power_init(void);        /* stock 0x080090CC, 0x20012E68, the ADC setup of 0x200220B8 (on ADC1) */
float power_battery(void);    /* volts: PC1 on ADC1, 480 cycles, 16 samples (0.5 ms) */
uint32_t power_adc(uint32_t channel); /* raw 0..4095 on ADC1, 16 samples: 8 = PB0, 9 = PB1, 11 = PC1 */
int power_usb(void);          /* external power: PC2 low and PB9 low (stock 0x20022094) */
int power_charging(void);     /* PC3 low (stock 0x08009138) */
int power_charger_on(void);   /* PD2 low */
/* Charger rule and low-battery count, about once a second; 1 = turn off now. hold: as without USB (charger off, the
 * low-battery cut counts), PRD 0025 F13 while the music stream is open. */
int power_task(float volts, int hold);
void power_off(void);         /* PB15 low: off, also on USB; returns only if that fails */
