/* The pad 6 menu of PRD 0003 (M8) and PRD 0008: 4 drones on the root (pads 1-4) and 4 synthesized natural sounds
 * (pads 5-8), one at a time. The drones hold the root and the fifth in the range of the bass, follow a new root after
 * it rests, and follow how loud you play. The natural sounds: noise through slowly moving filters, small random
 * events (drops, crackles, chirps) and slow random curves: it never repeats.
 * The main loop calls ambience_play, ambience_stop, ambience_root and ambience_follow; the audio interrupt applies
 * them. Portable C: tools/render_ambience.c renders and checks it. */
#pragma once

#define AMBIENCES 8       /* pad 1..8: tanpura, shruti box, soft pad, overtone drone, water drops, waterfall, fireside,
                           * night */
#define AMBIENCE_DRONES 4 /* pads 1..4 */

void ambience_init(float rate);
void ambience_play(int k);               /* fades sound k in (3 s); one that plays crosses over to it */
void ambience_stop(void);                /* fades out (3 s) */
void ambience_root(int ding_midi);       /* the drones move to it after it rests 0.5 s, with a 1 s crossfade */
void ambience_follow(float strength);    /* a played note (0..1): the drone level and brightness follow */
void ambience_render(float *restrict out, int n); /* adds to out */
int ambience_playing(void); /* for the load counters: the sound that plays alone (0..7), AMBIENCES in a crossfade,
                             * -1 none */
