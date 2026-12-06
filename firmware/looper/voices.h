/* Looper PRD 0001: the 4 instruments of the looper in 8-bit voices (chip.c): drums (8 sounds, one voice each; looper PRD 0004:
 * the coin and the jump of a knock),
 * bass (mono), keys (12 voices), lead (mono); and the click, the undo and the clear sounds. Looper PRD 0002: bass,
 * keys and lead have 8 sounds each, and a note plays with its own sound. The main loop sends commands through a
 * queue; the audio interrupt takes them at the start of each block. Portable C: tools/render_looper.c renders and
 * checks it. Looper PRD 0007: in the lofi world (patterns 5-8) new notes take the lofi kit and sounds, a side knock
 * plays wind chimes and a knock from below the tape dip, and a texture goes over the mix (a low-pass, the wobble of a
 * tape), fading in and out in 200 ms. Looper PRD 0009: the side knock in lofi is a wood rattle; the click and the
 * clears are wood (a block, a thud, two thuds). */
#pragma once
#include <stdint.h>

#define VOICES_KEYS 12
#define VOICES_LOFI_KEYS 8 /* looper PRD 0007: the lofi keys cost more a voice; two chords of 4 */
#define VOICES_SOUNDS 8

/* Sounds (0-based) that need more than one voice setting. */
enum { BASS_OCTAVE = 7, KEYS_ARP = 1, KEYS_STRUM = 3, LEAD_GLIDE = 3, LEAD_ECHO = 4 };
enum { LOFI_BASS_808 = 3, LOFI_BASS_FRETLESS = 6, LOFI_KEYS_STRUM = 6, LOFI_LEAD_WHISTLE = 2 };

void voices_init(float rate);
void voices_tempo(float bpm); /* the arpeggio, the octave bass and the echo follow the loop's tempo */
/* pitch: MIDI (bass, keys, lead) or the drum 0..9 (kick, snare, closed hi-hat, open hi-hat, low tom, high tom, clap,
 * crash; the coin and the jump of looper PRD 0004); sound 0..7 (drums: 0); strength 0..1. A loop note (loop = 1) and a live note of a mono instrument stop
 * each other. */
void voices_on(int inst, int sound, int pitch, float strength, int loop);
void voices_off(int inst, int pitch);
/* Looper PRD 0014: the press step (-3..3) of a held lofi lead note: from its strike, 3 steps up to full volume (a
 * strike of strength 1), 3 steps down to -36 dB under it. loop: a note of the loop (1) or a live one (0). */
void voices_press(int pitch, int step, int loop);
void voices_loop_off(void); /* every held note of the loop */
void voices_click(void);
void voices_undo(void);
void voices_clear(void);
void voices_render(float *out, int n); /* adds to out */
void voices_world(int lofi);  /* the world of the notes that start after it, and the texture */
int voices_lofi(void);        /* the world the audio interrupt plays in */

#ifdef VOICES_AUDITION
/* Looper PRD 0009, host only (tools/render_looper.c): def replaces sound `sound` of `inst` in a world (NULL: back to
 * the table); inst 4 is the looper's own sounds (0 the click, 1 the thud of a clear). */
struct chip_note;
void voices_audition(int world, int inst, int sound, const struct chip_note *def);
void voices_audition_wobble(float depth); /* looper PRD 0013: the wobble's depth (WOBBLE: +-10 cents) */
const struct chip_note *voices_def(int world, int inst, int sound);
#endif
