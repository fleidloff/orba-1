/* Audio out: SAI2 block B to the DAC, DMA2 stream 6, amplifier on PB7, mute on PB6, analog volume on PC8. */
#pragma once
#include <stdint.h>
#include "mix.h" /* the firmware's own: AUDIO_PARTS */

#define AUDIO_RATE 48000
#define AUDIO_BLOCK 64 /* frames per half buffer: 1.33 ms */

void audio_init(void);         /* amplifier on and muted, SAI running with silence */
void audio_mute(int on);
void audio_volume(uint32_t v); /* 0..100, through the stock speaker or headphone table */
int audio_headphones(void);    /* PB4, as stock 0x200150AC */

/* The firmware's mix (mix.c), in each block fill: adds the block to mono (zeroed) and sets t[1] .. t[AUDIO_PARTS - 1] to
 * DWT_CYCCNT after each of its parts. Returns 1 with music in *l and *r (PRD 0025), added after the peak limiter, else 0. */
int audio_mix(float *mono, uint32_t *t, const float **l, const float **r);

/* DWT_CYCCNT at the start of the last block fill; the block plays one block (1.33 ms) later. */
extern volatile uint32_t audio_fill_cycles;

/* The load per part of a block fill, in cycles: the parts of mix.h, the last one the limiter and output. audio_worst:
 * the parts of the slowest block; audio_part_max: the slowest of each part. */
extern volatile uint32_t audio_worst[AUDIO_PARTS], audio_part_max[AUDIO_PARTS];
