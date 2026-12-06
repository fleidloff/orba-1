/* The pads: the CapSense chip (stock firmware) on SPI1, CS PB2, data ready PB12, reset PC4. See hardware.md. */
#pragma once
#include <stdint.h>

#define CAP_SENSORS 25 /* 8 pads x 3 sensors, then the center */
#define CAP_CENTER 8

struct cap_frame {
    uint16_t signal[CAP_SENSORS]; /* touch signal: the stock code uses value - 10, valid up to 1199 */
    uint16_t raw[CAP_SENSORS];    /* second block of the frame (raw counts or baseline, not checked) */
};

void capsense_init(void);
int capsense_read(struct cap_frame *f);  /* 1 when a frame was read: on the PB12 rising edge, or after 50 ms */
int capsense_frame(struct cap_frame *f); /* reads one frame now */
int capsense_pad(int sensor);           /* logical pad 0..7 of a sensor, CAP_CENTER for sensor 24 */
