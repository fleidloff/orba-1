/* The saved patterns in internal flash sector 5 (0x08020000, 128 KB, not tested by ST; looper PRD 0001, PRD 0003):
 * 2 slots of 64 KB, append-only, each with a sequence number and a CRC. Erased only when both slots are used (every
 * second save). The 8 slots of 16 KB of PRD 0001 (and 0002) are read by store_load_old until the first erase. The
 * handpan settings in sector 4 are never touched. */
#pragma once
#include <stdint.h>

#define STORE_SECTOR 0x08020000u
#define STORE_BYTES 0x20000u
#define STORE_SLOT 0x10000u
#define STORE_MAX (STORE_SLOT - 16u) /* payload bytes, a multiple of 4 */

/* The size in bytes of the newest valid record, copied into data; 0 when there is none or it is larger than max. */
uint32_t store_load(void *data, uint32_t max);
uint32_t store_load_old(void *data, uint32_t max); /* the same in the 16 KB slots of PRD 0001 */
/* 1 when every slot is used: the next save erases the sector first (about 1-2 s without flash reads). */
int store_full(void);
/* 0 on success. Stalls flash reads (code and interrupts) while it programs, and for the erase when the sector is full. */
int store_save(const void *data, uint32_t size);
/* For probe_store: erase the whole sector; program n words at addr. 0 on success. */
int store_erase(void);
int store_program(uint32_t addr, const uint32_t *w, uint32_t n);
