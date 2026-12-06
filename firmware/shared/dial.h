/* The dial of PRD 0003: a finger turning on the ring of pads. Uses the 16 outer sensors only: the inner ones also
 * see "A", which is held while you dial. Portable C: tools/test_dial.c checks it. */
#pragma once
#include <stdint.h>

#define DIAL_MOVED_DEG 15.0f /* less is a tap (and noise at the seams) */

struct dial {
    int on;       /* a finger is on the ring */
    int moved;    /* it turned DIAL_MOVED_DEG or more since it landed: a dial, not a tap */
    float angle;  /* where the finger is: 0 = pad 1, clockwise in degrees */
    float turned; /* degrees since the second frame of the touch, clockwise positive */
    float jump;   /* the largest change between two frames of this touch, in degrees */
};

extern struct dial dial;

/* s[p] = inner, outer toward the next pad, outer toward the previous pad (logical pad p = label p + 1). */
void dial_frame(const uint16_t s[8][3]);

/* Detent steps of step_deg since the last call: a step counts when the finger passes the next mark, and going back
 * needs a full step, so jitter at a mark does not flip the value. Starts again with each touch. */
int dial_steps(float step_deg);
