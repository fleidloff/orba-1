#include "menu.h"

#include "keys.h"

struct menu menu;

void menu_init(void)
{
    menu = (struct menu){.open = -1, .inst = INST_DRUMS, .scale = KEYS_IONIAN};
}

int menu_picks(void)
{
    return (menu.open >= MENU_DRUMS && menu.open <= MENU_SCALE) || menu.open == MENU_PATTERN;
}

int menu_tap(int p, uint32_t now)
{
    menu.touched = now;
    if (!menu_picks()) {
        if (p < INSTRUMENTS)
            menu.inst = p;
        menu.open = p;
        return 0;
    }
    if (menu.open == MENU_DRUMS)
        looper_groove(p + 1, now);
    else if (menu.open == MENU_SCALE)
        menu.scale = p;
    else if (menu.open == MENU_PATTERN)
        looper_pattern(p, now);
    else {
        menu.sound[menu.open] = (uint8_t)p;
        return 1;
    }
    return 0;
}

int menu_a(void)
{
    int was = menu.open >= 0;
    menu.open = -1;
    return was;
}

void menu_tick(int touched, uint32_t now)
{
    if (menu.open < 0 || touched)
        menu.touched = now;
    else if (now - menu.touched > MENU_MS)
        menu.open = -1;
}
