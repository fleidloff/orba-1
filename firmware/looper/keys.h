/* Looper PRD 0001: the notes of the pads, the chords of the keys and the tilt. Scales 1-7 are modes, scale 8 is
 * chromatic (the outer zone of a pad the major scale, the inner zone a semitone lower, PRD 0023). Portable C:
 * tools/test_looper.c checks it. */
#pragma once
#include <stdint.h>

#define KEYS_SCALES 8
#define KEYS_IONIAN 1 /* the first scale */
#define KEYS_CHROMATIC 7
#define KEYS_MAX 4 /* notes in a chord */

/* The 8 tilt directions of the keys, after the HiChord joystick: away from the player is up. */
enum {
    TILT_FLAT, TILT_AWAY, TILT_AWAY_RIGHT, TILT_RIGHT, TILT_TOWARD_RIGHT, TILT_TOWARD, TILT_TOWARD_LEFT, TILT_LEFT,
    TILT_AWAY_LEFT
};

struct tilt {
    float g[3];     /* the gravity, low-passed (100 ms), body axes */
    int octave;     /* -1, 0, 1: toward the player is up (PRD 0023) */
    int dir;        /* TILT_ */
    float away, right; /* the sine of the tilt away from the player and to the right, for the log */
    int started;
    float last[3]; /* the sample before */
    int quiet;     /* samples left that a knock or a strike shakes (looper PRD 0004) */
};

/* Looper PRD 0005: a held keys chord, step d of the scale on the root base, at the tilt dir. */
struct held {
    int n, scale, d, dir, base, lofi;
    int pitch[KEYS_MAX];
};

extern const uint8_t keys_degree_of_pad[8]; /* pads 1..8 (0..7): the step of the scale, the zig-zag 4 5 3 6 2 7 1 8 */

/* Semitones above the root of scale step d (0..7, 7 = the octave); inner: a strike near the centre on scale 8. */
int keys_step(int scale, int d, int inner);
/* The chord of step d, changed by the tilt dir, as MIDI notes in out; base: the MIDI note of the root. The notes stay
 * within base .. base + 17 (inversions), so chords do not jump. Looper PRD 0007, lofi: flat and right swap (flat the
 * 7th chord); the root on its step, base .. base + 12 (PRD 0010); PRD 0015: the upper notes take the octaves within
 * base + 7 .. base + 24, above the root, nearest the anchor (the semitones from each note to the nearest anchor note,
 * plus from each anchor note to the nearest note; a tie: the lower). The anchor: the I of the same tilt in 1st
 * inversion, its upper notes a close stack from the 3rd in the octave over base (Dmaj7 on D3: F#4 A4 C#5).
 * Returns the number of notes, 3 or 4. */
int keys_chord(int scale, int d, int dir, int base, int lofi, int out[KEYS_MAX]);
/* One accelerometer sample in g (416 Hz). A jump from the sample before (a knock, a strike) and the 80 ms after it
 * do not count. */
void keys_tilt(struct tilt *t, const float g[3]);
/* Looper PRD 0005: a held chord follows a new tilt direction: its notes become the chord of dir (all start again) and
 * it returns 1. The same direction, no notes or scale 8 (single notes): 0. */
int keys_follow(struct held *h, int dir);
