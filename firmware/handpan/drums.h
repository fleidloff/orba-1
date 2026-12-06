/* The band clock and the drums of PRD 0003: hand percussion voices (modal synthesis: decaying resonators plus
 * filtered noise) and a 16-step sequencer that also drives the bass (bass.c). Portable C: it also builds on the host
 * (tools/render_drums.c). */
#pragma once
#include <stdint.h>

#define DRUMS_SILENT (-1) /* the clock runs, no drum plays: the bass alone */
#define DRUMS_CLICK 0     /* the metronome: wood high on beat 1, wood on 2, 3 and 4 */
#define DRUMS_PATTERNS 8  /* patterns 1..8, sparse to dense (PRD 0003, Drums) */

void drums_init(float rate);
void drums_play(int pattern, float bpm); /* starts at step 0 with the next sample */
void drums_pattern(int pattern);          /* another pattern from the next step on, no restart */
void drums_stop(void);
void drums_tempo(float bpm);              /* a new tempo without a restart */
void drums_render(float *out, float *bass, int n); /* adds the drums to out, the bass (bass.c) to bass; may be out */
uint32_t drums_steps(void);               /* 16th steps played since drums_play; step % 4 == 0 is a beat */
float drums_position(void);               /* the same with its fraction, for the bass rule */
void drums_follow(float strength);        /* a played note (0..1): the band follows the rolling average, to -8 dB */
float drums_level_db(void);               /* the band level now, 0 to -8 dB */

/* The strokes of a hand drum (PRD 0018). */
enum { HAND_BASS, HAND_TONE, HAND_SLAP, HAND_STROKES };

/* PRD 0018: a stroke of the hand drum from the main loop, struck at the start of the next block. strength 0..1; muted:
 * a hand rests on a pad, the stroke is short and dry. */
void drums_hand(int stroke, int muted, float strength);
void drums_hand_choke(int stroke); /* the stroke stops within about 3 ms: it became a bass, or setup opened */
#define HAND_DRUMS 3
void drums_hand_drum(int drum); /* 0 djembe, 1 conga, 2 cajon; from the next block */
void drums_hand_render(float *out, int n); /* adds the hand drum to out; n at most 64 */

/* PRD 0005: each strike of the band, for the host check (tools/render_drums.c builds with -DBAND_TRACE=band_trace).
 * who: the drum voice, or the MIDI note of the bass; step: drum steps since drums_play, bass steps in the 8-bar
 * phrase; nominal: the strength before the random level; delay: samples late. */
enum { BAND_HIT, BAND_ANCHOR, BAND_GHOST, BAND_FILL, BAND_BASS };
#ifdef BAND_TRACE
void BAND_TRACE(int kind, int who, uint32_t step, float nominal, float vel, int delay);
#else
#define BAND_TRACE(kind, who, step, nominal, vel, delay) ((void)0)
#endif
