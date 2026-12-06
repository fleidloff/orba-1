/* PRD 0018: the hand drum strokes from the touches (experiment PRD 0010, tests 1 to 1j). Strikes within HD_GATHER_MS
 * are one gesture: the bass when the hand is over the centre ("A" touched, or the centre signal reaches
 * HD_CENTRE_BASS); else the slap when at most 2 pads, all at the very rim; else the tone. Pad strikes up to
 * HD_LANDING_MS after a stroke, of the same hand, play nothing, but can turn it into a bass. A pad held 400 ms (the
 * touch.c damp) mutes the strokes. Portable C: tools/test_handdrum.c checks it, with recorded touches. */
#pragma once
#include <stdint.h>

#include "drums.h"
#include "touch.h"

#define HD_GATHER_MS 4u   /* a flat hand reaches its pads within two frames (2.2 ms each) */
#define HD_LANDING_MS 30u /* tests 1b and 1d: the pads of a flat hand land up to 20 ms apart, "A" up to 17 ms late */
#define HD_CENTRE_BASS 50u /* test 1f: under a hand mostly 80-190, under single strokes mostly 0-20 */
#define HD_NONE 255u

enum { HD_STRIKE = 1, HD_CHOKE };

/* HD_STRIKE: play stroke (muted or open) at strength; pad is the strongest pad, pads all pads of the gesture.
 * HD_CHOKE: stop the stroke that is ringing, it became a bass. */
struct hd_action {
    uint8_t type, stroke, muted, pad;
    float strength;
    uint32_t pads;
};
#define HD_ACTIONS 4 /* the most that one call returns */

/* Per pad and "A", for the log: the gesture of its last strike (a counter, low 8 bits, 0 none), its stroke (+3
 * muted, HD_NONE none), the largest contact area (the sum of all 25 sensors) and centre signal of the gesture. */
struct hd_pad {
    uint8_t gesture, stroke;
    uint16_t area, centre;
};
extern struct hd_pad hd_pads[TOUCH_PADS];

void handdrum_reset(void);
/* After touch_frame: its events, the centre signal and the sum of all 25 sensors of the frame. */
int handdrum_frame(const struct touch_event *ev, int n, uint32_t centre, uint32_t area, uint32_t now,
                   struct hd_action *out);
/* Each main-loop pass: plays a gesture HD_GATHER_MS after its first strike. */
int handdrum_tick(uint32_t now, struct hd_action *out);
