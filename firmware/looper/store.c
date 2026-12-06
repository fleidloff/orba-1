#include "store.h"
#include "board.h"

#define FLASH_KEYR REG(0x40023C04u)
#define FLASH_SR REG(0x40023C0Cu)
#define FLASH_CR REG(0x40023C10u)
#define SR_ERR 0xF2u /* OPERR, WRPERR, PGAERR, PGPERR, ERSERR */
#define CR_PSIZE32 (2u << 8)
#define CRC_DR REG(0x40023000u)
#define CRC_CR REG(0x40023008u)

#define SNB 5u
#define SLOTS (STORE_BYTES / STORE_SLOT)
#define FORMAT 0x4C4F5032u     /* "LOP2": slots of 64 KB (looper PRD 0003) */
#define OLD_FORMAT 0x4C4F5031u /* "LOP1": slots of 16 KB (PRD 0001) */
#define OLD_SLOT 0x4000u

/* The header; the payload follows it. The magic is written last, so a torn write never looks valid. */
struct head {
    uint32_t seq, size, crc, magic;
};

struct layout {
    uint32_t slot, magic;
};

static const struct layout now = {STORE_SLOT, FORMAT}, old = {OLD_SLOT, OLD_FORMAT};

static const volatile struct head *head_in(const struct layout *l, uint32_t i)
{
    return (const volatile struct head *)(STORE_SECTOR + i * l->slot);
}

static const volatile uint32_t *payload_in(const struct layout *l, uint32_t i)
{
    return (const volatile uint32_t *)(STORE_SECTOR + i * l->slot + sizeof(struct head));
}

static const volatile struct head *head(uint32_t i)
{
    return head_in(&now, i);
}

static uint32_t crc(uint32_t seq, uint32_t size, const volatile uint32_t *data)
{
    RCC_AHB1ENR |= 1u << 12;
    (void)RCC_AHB1ENR;
    CRC_CR = 1u;
    CRC_DR = seq;
    CRC_DR = size;
    for (uint32_t i = 0; i < size / 4; i++)
        CRC_DR = data[i];
    return CRC_DR;
}

static int valid_in(const struct layout *l, uint32_t i)
{
    const volatile struct head *h = head_in(l, i);
    return h->magic == l->magic && h->size <= l->slot - sizeof *h && h->size % 4 == 0 &&
           h->crc == crc(h->seq, h->size, payload_in(l, i));
}

static int valid(uint32_t i)
{
    return valid_in(&now, i);
}

static int erased(uint32_t i)
{
    const volatile uint32_t *w = (const volatile uint32_t *)head(i);
    for (uint32_t k = 0; k < STORE_SLOT / 4; k++)
        if (w[k] != 0xFFFFFFFFu)
            return 0;
    return 1;
}

/* Newest valid slot, or -1. */
static int newest_in(const struct layout *l)
{
    int best = -1;
    for (uint32_t i = 0; i < STORE_BYTES / l->slot; i++)
        if (valid_in(l, i) && (best < 0 || head_in(l, i)->seq - head_in(l, (uint32_t)best)->seq < 0x80000000u))
            best = (int)i;
    return best;
}

static int newest(void)
{
    return newest_in(&now);
}

static uint32_t load_in(const struct layout *l, void *data, uint32_t max)
{
    int i = newest_in(l);
    if (i < 0 || head_in(l, (uint32_t)i)->size > max)
        return 0;
    uint32_t size = head_in(l, (uint32_t)i)->size, *d = data;
    for (uint32_t k = 0; k < size / 4; k++)
        d[k] = payload_in(l, (uint32_t)i)[k];
    return size;
}

uint32_t store_load(void *data, uint32_t max)
{
    return load_in(&now, data, max);
}

uint32_t store_load_old(void *data, uint32_t max)
{
    return load_in(&old, data, max);
}

static int flash_wait(uint32_t ms)
{
    for (uint32_t start = millis(); FLASH_SR & 1u << 16;)
        if (millis() - start > ms)
            return -1;
    return FLASH_SR & SR_ERR ? -1 : 0;
}

static void flash_unlock(void)
{
    if (FLASH_CR & 1u << 31) {
        FLASH_KEYR = 0x45670123u;
        FLASH_KEYR = 0xCDEF89ABu;
    }
    FLASH_SR = SR_ERR | 1u;
}

int store_erase(void)
{
    flash_unlock();
    FLASH_CR = CR_PSIZE32 | SNB << 3 | 1u << 1;
    FLASH_CR |= 1u << 16;
    __asm volatile("dsb");
    int err = flash_wait(8000);
    FLASH_CR = 1u << 31;
    return err;
}

int store_program(uint32_t addr, const uint32_t *w, uint32_t n)
{
    flash_unlock();
    FLASH_CR = CR_PSIZE32 | 1u;
    int err = 0;
    for (uint32_t i = 0; i < n && !err; i++) {
        REG(addr + 4 * i) = w[i];
        __asm volatile("dsb");
        err = flash_wait(10);
    }
    FLASH_CR = 1u << 31;
    return err;
}

static uint32_t first_free(void)
{
    uint32_t free = 0;
    while (free < SLOTS && !erased(free))
        free++;
    return free;
}

int store_full(void)
{
    return first_free() == SLOTS;
}

int store_save(const void *data, uint32_t size)
{
    if (size > STORE_MAX || size % 4)
        return -1;
    int last = newest();
    uint32_t free = first_free();
    struct head h = {.seq = last < 0 ? 1 : head((uint32_t)last)->seq + 1, .size = size, .magic = FORMAT};
    h.crc = crc(h.seq, h.size, data);

    int err = free == SLOTS ? store_erase() : 0;
    if (free == SLOTS)
        free = 0;
    uint32_t at = STORE_SECTOR + free * STORE_SLOT;
    const uint32_t *w = (const uint32_t *)&h;
    if (!err)
        err = store_program(at, w, 3) || store_program(at + sizeof h, data, size / 4) || store_program(at + 12, w + 3, 1);
    return err || !valid(free) ? -1 : 0;
}
