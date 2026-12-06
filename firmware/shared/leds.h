/* The 8 pad LEDs on the IS31FL3236 (I2C3, 0x3C). See spec/hardware/hardware.md, LED driver. */
#pragma once
#include <stdint.h>

void leds_init(void);
void led_rgb(int pad, uint8_t r, uint8_t g, uint8_t b); /* pad 0..7 */
void leds_off(void);
void leds_bar(int n, uint8_t r, uint8_t g, uint8_t b); /* pads 1..n lit, the rest off, then flush */
/* Test images: blinks pads 1..n until Vol+ is pressed (at most 2 min), flashes white, returns when Vol+ is released. */
void leds_ready(int n, uint8_t r, uint8_t g, uint8_t b);
void leds_flush(void); /* sends changed channels, then the update register */
void leds_flush_max(int n); /* the same, at most n channels: each blocks about 0.3 ms (100 kHz I2C) */
void leds_gain(float g); /* 0..1, scales every LED at the next flushes (the fade before an auto-off) */
void leds_shutdown(void);
