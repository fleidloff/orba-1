/* PRD 0023: chromatic mode on scale 8. The outer zone of a pad plays the major scale from the root, the inner zone
 * (toward "A") one semitone lower; a tilt toward the player or away moves the pads and "A" one octave. Portable C:
 * tools/render_chromatic.c checks it. */
#pragma once

#include "touch.h"

#define CHROMATIC_SCALE 7

int chromatic_inner(const struct touch_pad *t); /* 1: the strike was near the centre */
/* The low-passed gravity (rain.g, body axes as rainstick_gravity): the octave -1, 0, 1 after it. */
int chromatic_tilt(int octave, const float g[3]);
float chromatic_tilt_deg(const float g[3]); /* for the log: the tilt toward the player in degrees */
