/* PRD 0025 M1 (ADR 0011): settings in flash sector 4, which ST does not test. Loads the record and counts the boot.
 * Then two pattern passes over all 64 KB (an address hash, then its complement, so every bit is 0 once) and a last
 * erase, each read back. Then it saves the boot count and 1,100 more saves force one full sector and one erase, and
 * the load must still return the last record. All LEDs green = all checks passed, red = a check failed; the number of
 * lit LEDs is the boot count (1..8, then it wraps). Dim blue while it runs (about 10 s); DFU after 4 s of lights.
 * Status block: debug[0] loaded, [1] boot count, [2] first save error, [3] first save us, [4] wrap errors,
 * [5] slowest save us (the erase), [6] reload after the wrap equal, [7] all checks passed, [8] pattern erase and
 * program errors, [9] bad words in the pattern and erase reads, [10] slowest pattern erase us, [11] mean save us
 * without the erase. */
#include "board.h"
#include "leds.h"
#include "settings.h"

#define WORDS (SETTINGS_BYTES / 4)
#define SAVES 1100

struct cfg {
    uint32_t boots, check;
};

static uint32_t us_since(uint32_t t0)
{
    return (DWT_CYCCNT - t0) / 216;
}

static uint32_t pattern(uint32_t i, uint32_t pass)
{
    uint32_t v = (i + 1) * 2654435761u;
    return pass ? ~v : v;
}

static uint32_t word(uint32_t i)
{
    return *(const volatile uint32_t *)(SETTINGS_SECTOR + 4 * i);
}

static uint32_t erase_check(uint32_t *errs, uint32_t *slowest)
{
    uint32_t t0 = DWT_CYCCNT;
    *errs += settings_erase() != 0;
    uint32_t us = us_since(t0);
    *slowest = us > *slowest ? us : *slowest;
    uint32_t bad = 0;
    for (uint32_t i = 0; i < WORDS; i++)
        bad += word(i) != 0xFFFFFFFFu;
    return bad;
}

int main(void)
{
    board_init(22);
    leds_init();
    leds_bar(8, 0, 0, 60);

    struct cfg c = {0, 0};
    int loaded = settings_load(&c, sizeof c) && c.check == ~c.boots;
    STATUS->debug[0] = (uint32_t)loaded;
    c.boots = (loaded ? c.boots : 0) + 1;
    c.check = ~c.boots;
    STATUS->debug[1] = c.boots;

    uint32_t errs = 0, bad = 0, slowest_erase = 0;
    for (uint32_t pass = 0; pass < 2; pass++) {
        bad += erase_check(&errs, &slowest_erase);
        for (uint32_t i = 0; i < WORDS; i++) {
            uint32_t v = pattern(i, pass);
            errs += settings_program(SETTINGS_SECTOR + 4 * i, &v, 1) != 0;
        }
        for (uint32_t i = 0; i < WORDS; i++)
            bad += word(i) != pattern(i, pass);
    }
    bad += erase_check(&errs, &slowest_erase);
    STATUS->debug[8] = errs;
    STATUS->debug[9] = bad;
    STATUS->debug[10] = slowest_erase;

    uint32_t t0 = DWT_CYCCNT;
    int err = settings_save(&c, sizeof c);
    STATUS->debug[3] = us_since(t0);
    STATUS->debug[2] = (uint32_t)err;

    uint32_t wrap_err = 0, slowest = 0, total = 0;
    for (int i = 0; i < SAVES; i++) {
        t0 = DWT_CYCCNT;
        wrap_err += settings_save(&c, sizeof c) != 0;
        uint32_t us = us_since(t0);
        total += us;
        slowest = us > slowest ? us : slowest;
    }
    STATUS->debug[4] = wrap_err;
    STATUS->debug[5] = slowest;
    STATUS->debug[11] = (total - slowest) / (SAVES - 1);

    struct cfg back = {0, 0};
    int same = settings_load(&back, sizeof back) && back.boots == c.boots && back.check == c.check;
    STATUS->debug[6] = (uint32_t)same;
    int ok = !err && !wrap_err && same && !errs && !bad;
    STATUS->debug[7] = (uint32_t)ok;

    leds_bar((int)((c.boots - 1) % 8 + 1), ok ? 0 : 200, ok ? 160 : 0, 0);
    delay_ms(4000);
    leds_shutdown();
    enter_dfu(END_TIMEOUT);
}
