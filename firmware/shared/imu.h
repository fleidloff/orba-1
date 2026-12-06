/* The IMU (LSM6DS3 or LSM6DSL) on SPI3, CS PA4. Setup as stock 0x20010124. See hardware.md, IMU. */
#pragma once
#include <stdint.h>

#define IMU_MG_PER_LSB 0.244f /* accelerometer at +-8 g */

int imu_init(void);                /* WHO_AM_I (0x69 or 0x6A) on success, 0 when the chip does not answer */
int imu_accel(int16_t a[3]);       /* 1 when a new sample was read (416 Hz) */
int imu_tap(void);                 /* TAP_SRC: bit 5 single tap, bit 6 any tap event */
void imu_angles(const int16_t a[3], float *pitch, float *roll); /* degrees, from gravity */
