#include "settings.h"
#include "board.h"

#define FLASH_KEYR REG(0x40023C04u)
#define FLASH_SR REG(0x40023C0Cu)
#define FLASH_CR REG(0x40023C10u)
#define SR_ERR 0xF2u /* OPERR, WRPERR, PGAERR, PGPERR, ERSERR */
#define CR_PSIZE32 (2u << 8)
#define CRC_DR REG(0x40023000u)
#define CRC_CR REG(0x40023008u)

#define SNB 4u
#define SLOT_BYTES 64u
#define SLOTS (SETTINGS_BYTES / SLOT_BYTES)
#define WORDS (SLOT_BYTES / 4)
#define FORMAT 0x53455431u /* "SET1": slot layout version 1 */

/* Written in word order; the magic goes last, so a torn write never looks valid. */
struct slot {
    uint32_t seq, size, crc, magic;
    uint32_t data[SETTINGS_MAX / 4];
};
_Static_assert(sizeof(struct slot) == SLOT_BYTES, "slot size");

static const volatile struct slot *slot(uint32_t i)
{
    return (const volatile struct slot *)(SETTINGS_SECTOR + i * SLOT_BYTES);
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

static int valid(const volatile struct slot *s)
{
    return s->magic == FORMAT && s->size <= SETTINGS_MAX && s->size % 4 == 0 && s->crc == crc(s->seq, s->size, s->data);
}

static int erased(const volatile struct slot *s)
{
    const volatile uint32_t *w = (const volatile uint32_t *)s;
    for (uint32_t i = 0; i < WORDS; i++)
        if (w[i] != 0xFFFFFFFFu)
            return 0;
    return 1;
}

/* Newest valid slot, or -1. */
static int newest(void)
{
    int best = -1;
    for (uint32_t i = 0; i < SLOTS; i++)
        if (valid(slot(i)) && (best < 0 || slot(i)->seq - slot((uint32_t)best)->seq < 0x80000000u))
            best = (int)i;
    return best;
}

int settings_load(void *data, uint32_t size)
{
    int i = newest();
    if (i < 0 || slot((uint32_t)i)->size != size)
        return 0;
    uint32_t *d = data;
    for (uint32_t k = 0; k < size / 4; k++)
        d[k] = slot((uint32_t)i)->data[k];
    return 1;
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

int settings_erase(void)
{
    flash_unlock();
    FLASH_CR = CR_PSIZE32 | SNB << 3 | 1u << 1;
    FLASH_CR |= 1u << 16;
    __asm volatile("dsb");
    int err = flash_wait(8000);
    FLASH_CR = 1u << 31;
    return err;
}

int settings_program(uint32_t addr, const uint32_t *w, uint32_t n)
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
    while (free < SLOTS && !erased(slot(free)))
        free++;
    return free;
}

int settings_full(void)
{
    return first_free() == SLOTS;
}

int settings_save(const void *data, uint32_t size)
{
    if (size > SETTINGS_MAX || size % 4)
        return -1;
    int last = newest();
    uint32_t free = first_free();

    struct slot s = {.seq = last < 0 ? 1 : slot((uint32_t)last)->seq + 1, .size = size, .magic = FORMAT};
    memcpy(s.data, data, size);
    s.crc = crc(s.seq, s.size, s.data);

    int err = free == SLOTS ? settings_erase() : 0;
    if (free == SLOTS)
        free = 0;
    const uint32_t *w = (const uint32_t *)&s;
    uint32_t at = SETTINGS_SECTOR + free * SLOT_BYTES;
    if (!err)
        err = settings_program(at, w, 3) || settings_program(at + 16, w + 4, size / 4) ||
              settings_program(at + 12, w + 3, 1);
    return err || !valid(slot(free)) ? -1 : 0;
}
