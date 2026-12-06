/* The 8-bit voices of PRD 0026, copied for the looper (looper PRD 0001) and extended: a rise (attack), a hold
 * while the finger stays (gate), a release, a vibrato and a slow pulse-width sweep. A band-limited pulse (PolyBLEP),
 * a 4-bit triangle from a 32-step wave table and 15-bit LFSR noise. The volume moves one of 15 steps at a time; the
 * pitch moves from its start to a target. Looper PRD 0002 adds two pulses at a pitch ratio (sub, organ, detuned
 * strings), 2-operator FM, a start delay (strum, echo) and an arpeggio of up to
 * 4 pitches that strikes again on each step. Looper PRD 0007 (lofi) adds a sine, 3 resonators struck by a soft mallet
 * (MODAL), a one-pole low-pass, a tremolo, breath noise, volume steps of 3 dB (a natural decay) and one pitch factor
 * for all voices (the tape's wobble and dip); a voice that uses none of them keeps the 8-bit render loop. Portable C:
 * tools/render_looper.c renders and checks them. */
#pragma once
#include <stdint.h>

#include "modal.h"

enum { CHIP_PULSE, CHIP_WAVE, CHIP_NOISE, CHIP_DUAL, CHIP_FM, CHIP_SINE, CHIP_MODAL };

/* MODAL: 3 resonators at ratio x the note's pitch (a ratio of 0: none), each with its decay and level, struck by a
 * half-sine mallet of mallet_ms (longer: softer). */
struct chip_modes {
    float ratio[3], ms[3], amp[3], mallet_ms;
};
#define CHIP_ARP 4

/* hz: the pitch at the start (noise: the clock of the shift register); to_hz: where it moves to (0 = stays), with
 * the time constant glide_ms, after hold_ms; duty: of the pulse, 0..1; step_ms: one volume step down; vol: the top
 * step, 1..15; gain: the level of step 15. rise_ms: one step up from 1 to vol (0 = starts at vol); sus: the step it
 * holds while the gate is on (0 = falls to silence); rel_ms: one step down after the release. vib: the vibrato depth
 * (a share of the pitch) after vib_ms; pwm: the duty sweep (+-); lfo_hz: the rate of both. bend: a pitched note
 * starts at bend x its pitch and glides down (0 = no bend). ratio: the pitch of the second pulse (DUAL) or of the
 * modulator (FM) over the note's; index: the level of the second pulse (DUAL), the FM index in periods (FM, at most
 * 0.5); index_ms: the FM index falls with this time constant. tone: a
 * low-pass at this Hz (0 = none); trem: the tremolo depth at lfo_hz; breath: noise mixed in; curve: 1 = each volume
 * step 3 dB (else linear). Looper PRD 0013: soft_index: the FM index at strength 0, rising to index at strength 1
 * (0 = index at every strength); steady: the voice skips the tape wobble, keeps the dip. */
struct chip_note {
    uint8_t kind, vol;
    float hz, to_hz, glide_ms, hold_ms, duty, step_ms, gain;
    float rise_ms;
    uint8_t sus;
    float rel_ms, vib, vib_ms, pwm, lfo_hz;
    float bend, ratio, index, index_ms;
    float tone, trem, breath;
    uint8_t curve;
    const struct chip_modes *modes;
    float soft_index;
    uint8_t steady;
};

struct chip_voice {
    uint32_t phase, inc, duty, base_duty, lfo, lfo_inc, ph2, inc2;
    float f, to, k; /* the pitch as a phase step, its target, the share of the distance left after each pitch block */
    float vib, pwm, ratio, idx, idx_k, mix;
    float arp[CHIP_ARP];
    int arp_n, arp_i, arp_len, arp_left;
    int next, vib_wait, wait;
    int step, step_left, down, rel, tail;
    float amp, aim, gain;
    float press, press_aim, press_k; /* looper PRD 0014: the level of a press over the strike, gliding */
    uint16_t lfsr;
    uint8_t kind, vol, top, hold, rising, gate;
    uint8_t soft, curve, steady; /* soft: the lofi render loop */
    float lp, lp_c, trem, tm, breath, tuned;
    struct mode m[3];
    float mw[3];           /* the resonators' pitch in radians a sample, before the pitch factor */
    struct pulse mallet;
};

/* Looper PRD 0007: the pitch of every voice times this (1 = none), taken once a block of 64 samples. Looper PRD 0013:
 * chip_dip, the dip alone, for a steady voice. */
extern float chip_pitch, chip_dip;

void chip_start(struct chip_voice *v, const struct chip_note *n, float rate);
/* An arpeggio: the voice steps through hz[0..n-1], one step every len samples, and strikes again at each step while
 * its gate is on. n = 0 ends it. */
void chip_arp(struct chip_voice *v, const float *hz, int n, int len, float rate);
void chip_release(struct chip_voice *v); /* the gate off: the steps fall at rel_ms */
/* Looper PRD 0014: the level times gain (1 = the strike's), reached within about 30 ms; a release falls from it. A
 * new strike starts at 1 again. */
void chip_press(struct chip_voice *v, float gain);
void chip_stop(struct chip_voice *v, float rate); /* a fast fall (20 ms), a voice taken for a new note */
void chip_render(struct chip_voice *v, float *out, int n); /* adds to out */

static inline int chip_busy(const struct chip_voice *v)
{
    return v->vol > 0 || v->tail > 0;
}
