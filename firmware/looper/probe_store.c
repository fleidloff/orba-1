/* Looper PRD 0001 M0: the saved loop in flash sector 5, which ST does not test. Loads the record and counts the
 * boot. Then two pattern passes over all 128 KB (an address hash, then its complement, so every bit is 0 once) and a
 * last erase, each read back. Then it saves a record of 16,368 bytes (a pattern from the boot count) and 17 more
 * saves force erases (2 with the 16 KB slots of PRD 0001, 8 with the 64 KB slots of looper PRD 0003); the load must
 * return the last record, byte for byte. All LEDs green = all checks passed,
 * red = a check failed; the number of lit LEDs is the boot count (1..8, then it wraps). Dim blue while it runs (about
 * 15 s); DFU after 4 s of lights.
 * Status block: debug[0] loaded, [1] boot count, [2] first save error, [3] first save us, [4] wrap errors,
 * [5] slowest save with an erase us, [6] reload after the wraps equal, [7] all checks passed, [8] pattern erase and
 * program errors, [9] bad words in the pattern and erase reads, [10] slowest pattern erase us, [11] mean save without
 * an erase us, [12] pattern program of 128 KB us, [13] load us, [14] saves with an erase. */
#include "board.h"
#include "leds.h"
#include "store.h"

#define WORDS (STORE_BYTES / 4)
#define SAVES 17
#define RECORD 16368u

static struct {
    uint32_t boots, fill[RECORD / 4 - 1];
} rec, back;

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
    return *(const volatile uint32_t *)(STORE_SECTOR + 4 * i);
}

static void fill(uint32_t boots)
{
    rec.boots = boots;
    for (uint32_t i = 0; i < sizeof rec.fill / 4; i++)
        rec.fill[i] = pattern(i, boots & 1) ^ boots;
}

static int same_as_rec(void)
{
    return memcmp(&back, &rec, sizeof rec) == 0;
}

static uint32_t erase_check(uint32_t *errs, uint32_t *slowest)
{
    uint32_t t0 = DWT_CYCCNT;
    *errs += store_erase() != 0;
    uint32_t us = us_since(t0);
    *slowest = us > *slowest ? us : *slowest;
    uint32_t bad = 0;
    for (uint32_t i = 0; i < WORDS; i++)
        bad += word(i) != 0xFFFFFFFFu;
    return bad;
}

int main(void)
{
    board_init(62);
    leds_init();
    leds_bar(8, 0, 0, 60);

    uint32_t t0 = DWT_CYCCNT;
    uint32_t size = store_load(&back, sizeof back);
    STATUS->debug[13] = us_since(t0);
    fill(back.boots);
    int loaded = size == sizeof back && same_as_rec();
    STATUS->debug[0] = (uint32_t)loaded;
    fill((loaded ? back.boots : 0) + 1);
    STATUS->debug[1] = rec.boots;

    uint32_t errs = 0, bad = 0, slowest_erase = 0;
    for (uint32_t pass = 0; pass < 2; pass++) {
        bad += erase_check(&errs, &slowest_erase);
        t0 = DWT_CYCCNT;
        for (uint32_t i = 0; i < WORDS; i++) {
            uint32_t v = pattern(i, pass);
            errs += store_program(STORE_SECTOR + 4 * i, &v, 1) != 0;
        }
        STATUS->debug[12] = us_since(t0);
        for (uint32_t i = 0; i < WORDS; i++)
            bad += word(i) != pattern(i, pass);
    }
    bad += erase_check(&errs, &slowest_erase);
    STATUS->debug[8] = errs;
    STATUS->debug[9] = bad;
    STATUS->debug[10] = slowest_erase;

    t0 = DWT_CYCCNT;
    int err = store_save(&rec, sizeof rec);
    STATUS->debug[3] = us_since(t0);
    STATUS->debug[2] = (uint32_t)err;

    uint32_t wrap_err = 0, slowest = 0, total = 0, erases = 0;
    for (int i = 0; i < SAVES; i++) {
        int full = store_full();
        t0 = DWT_CYCCNT;
        wrap_err += store_save(&rec, sizeof rec) != 0;
        uint32_t us = us_since(t0);
        if (full) {
            erases++;
            slowest = us > slowest ? us : slowest;
        } else {
            total += us;
        }
    }
    STATUS->debug[4] = wrap_err;
    STATUS->debug[5] = slowest;
    STATUS->debug[11] = total / (SAVES - erases);
    STATUS->debug[14] = erases;

    int same = store_load(&back, sizeof back) == sizeof back && same_as_rec();
    STATUS->debug[6] = (uint32_t)same;
    int ok = !err && !wrap_err && erases == SAVES / (STORE_BYTES / STORE_SLOT) && same && !errs && !bad;
    STATUS->debug[7] = (uint32_t)ok;

    leds_bar((int)((rec.boots - 1) % 8 + 1), ok ? 0 : 200, ok ? 160 : 0, 0);
    delay_ms(4000);
    leds_shutdown();
    enter_dfu(END_TIMEOUT);
}
