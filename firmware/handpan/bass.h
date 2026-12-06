/* The bass of PRD 0003: a low handpan an octave below the Ding (the voice of handpan.c, struck like a tap,
 * ringing out, one voice per pitch), 8 two-bar patterns, from simple to complex, and the rule that lets it follow
 * what you play. The drum clock (drums.c) calls bass_step on each sixteenth, and bass_render from its own render.
 * Portable C: tools/render_drums.c renders and checks it. */
#pragma once
#include <stdint.h>

#define BASS_PATTERNS 8
#define BASS_LOW 38 /* D2: every root folds into D2..C#3 */

void bass_init(float rate);
void bass_key(int ding_midi, uint16_t scale_steps); /* the scale (bit s = s semitones above the Ding); root = Ding */
void bass_pattern(int pattern);                      /* 0..7, -1 = off (the ringing notes are damped) */
void bass_follow(float pos16, int midi);             /* a note played at pos16 sixteenths of the band clock */
int bass_root(void);                                 /* MIDI note number */
void bass_step(uint32_t step, float gain, int fill); /* 0..127 (the 8-bar phrase), the band level, the drums play
                                                       * a fill (the bass rests); from the drum clock */
void bass_drum_mode(int on);                         /* PRD 0021: a hand drum is picked: low roots, high notes, the
                                                       * root walks the scale */
void bass_stop(void);
void bass_render(float *out, int n);                 /* adds to out; drums_render calls it */
