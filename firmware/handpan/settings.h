/* Settings in internal flash sector 4 (0x08010000, 64 KB, not tested by ST: ADR 0011): append-only 64-byte slots with
 * a sequence number and a CRC. Erased only when full. See architecture.md, Settings. */
#pragma once
#include <stdint.h>

#define SETTINGS_SECTOR 0x08010000u
#define SETTINGS_BYTES 0x10000u

#define SETTINGS_MAX 48u /* payload bytes, a multiple of 4 */

/* 1 when a valid record of exactly `size` bytes was found and copied into `data`. */
int settings_load(void *data, uint32_t size);
/* 1 when the sector is full: the next save erases it first (a stall without flash reads, see ADR 0011). */
int settings_full(void);
/* 0 on success. Stalls flash reads (code and interrupts) for about 20 us, or for the erase when the sector is full. */
int settings_save(const void *data, uint32_t size);
/* For probe_settings: erase the whole sector; program n words at addr. 0 on success. */
int settings_erase(void);
int settings_program(uint32_t addr, const uint32_t *w, uint32_t n);
