/* The bump of PRD 0003: a knock on the body, from the accelerometer, and its direction (PRD 0010). Portable C:
 * tools/test_bump.c checks it. */
#pragma once
#include <stdint.h>

struct bump {
    float d[3];   /* this sample's change from rest on each axis, in g; X and Y in the plane of the pads, Z across */
    float change; /* the largest of |d| */
    int below;    /* with a bump: it came along Z, from below (a tak, PRD 0010); else from the side */
};

/* One accelerometer sample in g (416 Hz). last_touch_ms: when the newest pad or "A" touch started; a knock within
 * 20 ms after it is a pad strike.
 * Returns the strength of a bump (0.3..1), -1 for a knock dropped because a touch started just before, else 0. */
float bump_sample(const float a[3], uint32_t now_ms, uint32_t last_touch_ms, struct bump *b);
