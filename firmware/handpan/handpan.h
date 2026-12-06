/* The handpan voice of PRD 0003: 9 notes of 3 decaying partials (fundamental, octave, fifth above the octave),
 * the bump (a knock on the side of the body) and the tak (a knock from below, PRD 0010). A struck note makes the
 * notes with a matching partial resonate (PRD 0016). Portable C: it also builds
 * on the host (tools/render_handpan.c). The main loop calls the play functions; the audio interrupt applies them at
 * its next block. */
#pragma once
#include <stdint.h>

#include "modal.h"

#define HANDPAN_NOTES 9 /* 0 = the Ding ("A"), 1..8 = the tonefields of pads 1..8 (zig-zag, see handpan_tune) */
extern const uint8_t handpan_pad_of_note[HANDPAN_NOTES - 1]; /* the zig-zag: scale note r (0 = lowest) on pad 1..8 */
#define HANDPAN_SCALES 8
/* PRD 0007, PRD 0018: 0 handpan, kalimba, steel pan, santur, acoustic guitar; the sound menu's pads 6-8 are drums */
#define HANDPAN_SOUNDS 5

void handpan_init(float rate);
void handpan_tune(int scale, int root); /* scale 0..7 as in PRD 0003, root in semitones from D3, -12..24 */
int handpan_midi(int note);             /* MIDI note number under the current tuning */
uint16_t handpan_steps(int scale);      /* bit s set: the scale has the step s semitones above the Ding */
void handpan_sound(int sound);          /* out of range = 0; the next strikes use it, the bass too (PRD 0007) */
void handpan_strike(int note, float strength, float position); /* both 0..1; position 0 = middle, 1 = edge */
void handpan_damp(int note);            /* a finger stays on the pad: the note fades in about 150 ms */
void handpan_choke(int note);           /* setup mode opens: the Ding fades fast, without a click */
void handpan_bump(float strength, int ring); /* 0..1: the shell ring; ring: the Ding rings softly (not for a drum) */
void handpan_tak(float strength);       /* 0..1: short, dry, bright */
#define HANDPAN_BLOCK 64                /* the largest n of the render functions */
void handpan_render(float *out, int n); /* adds the sound to out */

/* One struck voice: 3 decaying partials of the current sound. The notes use it, and the bass (bass.c) an octave
 * below the Ding. A strike varies a little and starts a little sharp (PRD 0016). */
struct handpan_voice {
    struct mode m[3];
    struct pulse pulse;
    float vel;
    int left;     /* samples until silent (-60 dB): the longest part */
    int part[3];  /* samples of each partial to its own -60 dB: the octave and the fifth end earlier (M9) */
    float w[3];   /* the tuned angle per sample of each partial, without the glide */
    float glide, glide_rate; /* the pitch offset (ratio - 1) and its decay per sample */
    int glide_left, glide_next; /* samples until the glide ends at the tuned pitch, until its next step */
    const float *drive[3];   /* the last block of a partial of another note that drives this partial, or 0 */
    float drive_k[3];
    float *keep[3]; /* where each partial writes its last block (HANDPAN_BLOCK floats), or 0 */
};

void handpan_voice_strike(struct handpan_voice *v, float hz, float strength, float position, float rate);
void handpan_voice_fade(struct handpan_voice *v, float ms, float rate); /* a hand on the tonefield */
void handpan_voice_render(struct handpan_voice *v, float *out, int n, float gain); /* adds to out */
