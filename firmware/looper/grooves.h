/* Looper PRD 0002: 8 drum grooves for the 8-bit kit, and a small fill on the last count of the loop. The time is in
 * ticks of a 24th of a beat (6 a 16th), so a groove can swing. Looper PRD 0007: 8 laid-back grooves for the lofi kit
 * (grooves 8..15): swung 16ths, a late snare, and a fixed table of uneven delays (drunk). Portable C:
 * tools/test_looper.c checks the rules of a groove in the loop, tools/render_looper.c renders them. */
#pragma once
#include <stdint.h>

#define GROOVES 8 /* a world: 8-bit 0..7, lofi 8..15 */
#define GROOVE_TICK 6 /* ticks a 16th */

struct groove {
    uint8_t steps, bar;     /* 16ths in the groove and in its bar (16, or 12 for 3/4) */
    uint8_t swing8, swing16; /* ticks late: the 8th after each beat, every second 16th */
    const char *line[8];    /* per drum, one character a 16th: . none, o ghost, x a hit, X an accent */
    const char *fill;       /* the last beat of the loop: one drum letter a 16th (k s h o l t c x), upper case an accent */
    uint8_t snare;          /* ticks more for the snare and the rimshot (drums 1, 5) */
    const char *drunk;      /* per 16th of the groove, ticks more (0..2) for the snare and the hi-hats; 0 = none */
};

extern const struct groove grooves[2 * GROOVES];

/* The hits of groove g (0..15) at tick t of the groove (fill: t from the start of the last beat). Returns their
 * number; drum 0..7 and velocity 1..127 in out. */
int groove_hits(int g, int t, int fill, uint8_t drum[8], uint8_t vel[8]);
