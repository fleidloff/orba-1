/* Touch features of PRD 0003 from the CapSense signals: the touch of each pad and "A", strength, position, the
 * hold that damps, and the seam rule. Portable C: tools/test_touch.c checks it on the host. */
#pragma once
#include <stdint.h>

#define TOUCH_PADS 9 /* 0..7 = pads 1..8, 8 = "A" */
#define TOUCH_EVENTS (2 * TOUCH_PADS)

enum { TOUCH_STRIKE = 1, TOUCH_DAMP, TOUCH_LIFT };

struct touch_event {
    uint8_t type, pad;
    float strength, position; /* TOUCH_STRIKE: 0..1, position 0 = middle, 1 = edge */
};

/* Per pad: the touch so far. Sensors from the frame that set the strength. */
struct touch_pad {
    int on, frames, damped, seam;
    uint32_t t_on;
    uint16_t first, second, peak, inner, o_prev, o_next, center;
};

extern struct touch_pad touch_pads[TOUCH_PADS];

/* s[p] = inner, outer toward the next pad, outer toward the previous pad. Returns the number of events in ev
 * (at most TOUCH_EVENTS). A strike comes with the second frame of a touch. */
int touch_frame(const uint16_t s[8][3], uint16_t center, uint32_t now_ms, struct touch_event *ev);

/* Looper PRD 0014: the press of a held pad (aftertouch). A finger covers each sensor fully near 350, so the press is
 * the sum of the 3 sensors against its rest, the mean sum from 300 to 400 ms after the touch began (the finger
 * settles first). The steps up are thirds of the way from the rest to a full press, the steps down from a quarter
 * under the rest (a finger relaxes after a hard strike) to a finger about to lift. A step under 0 counts after
 * 100 ms, so a lift does not. ms: since the touch began. Returns the step, -TOUCH_PRESS_STEPS..TOUCH_PRESS_STEPS. */
#define TOUCH_PRESS_STEPS 3
struct touch_press {
    uint32_t rest, sum, n, down_ms, up, top, down; /* the ways to a full press, and from top to a light finger */
    int step;
};
int touch_press(struct touch_press *p, const uint16_t s[3], uint16_t center, uint32_t ms);
