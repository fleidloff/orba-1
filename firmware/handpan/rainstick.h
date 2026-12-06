/* The rain stick of PRD 0011: the angle of the Orba from gravity, a grain model (past the side, the grains run to
 * the face that is down, and they run out) and a voice of grains that hit pins inside a tube. The main loop calls
 * rainstick_gravity with each accelerometer sample; the audio interrupt renders at the grain rate it set.
 * Portable C: tools/render_rainstick.c renders and checks it. */
#pragma once
#include <stdint.h>

#define RAINSTICK_HZ 416 /* accelerometer samples a second */

struct rain {
    float angle;    /* degrees, low-passed: 0 pads up, 90 on its side, 180 upside down, in any direction */
    float s;        /* share of the grains on the pad face, 0..1 */
    float flow;     /* share a second, > 0 to the pad face, < 0 back; 0 while no rain runs */
    float grains;   /* grains a second */
    float hit;      /* the level of a grain: softer at a slight tilt (PRD 0024) */
    uint32_t to_face, back; /* rains started in each direction */
};
extern struct rain rain;

void rainstick_init(float rate);
void rainstick_gravity(const float g[3]); /* one sample in g, body axes: Z across the pads, +1 g with the pads up */
void rainstick_render(float *out, int n);  /* adds */
