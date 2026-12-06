/* Looper PRD 0002: the menus of setup. "A" held past the white flash plus pad p: 1-4 pick the instrument and open
 * its menu (drums: the grooves; bass, keys, lead: the 8 sounds), 5 the scale, 6 the root, 7 the tempo (both in
 * loop.c, with the dial), 8 the patterns (looper PRD 0003). In a menu that picks, pad k picks item k. A tap on "A"
 * or 4 s without a touch closes it. Portable C: tools/test_looper.c checks it. */
#pragma once
#include <stdint.h>

#include "looper.h"

#define MENU_MS 4000u

enum { MENU_DRUMS, MENU_BASS, MENU_KEYS, MENU_LEAD, MENU_SCALE, MENU_ROOT, MENU_TEMPO, MENU_PATTERN };

struct menu {
    int open; /* MENU_, -1 = none */
    int inst, scale;
    uint8_t sound[INSTRUMENTS]; /* 0..7; drums: always 0 */
    uint32_t touched;
};

extern struct menu menu;

void menu_init(void);
int menu_picks(void); /* the open menu picks an item with a pad tap */
/* A tap on pad p with "A" held, or in a menu that picks (root and tempo are loop.c's). Returns 1 when it picked a
 * sound, to play a short note of it. */
int menu_tap(int p, uint32_t now_ms);
int menu_a(void); /* a strike of "A": closes the open menu; 1 if one was open (the tap does nothing else) */
void menu_tick(int touched, uint32_t now_ms); /* touched: a finger on a pad, the ring or "A" */
