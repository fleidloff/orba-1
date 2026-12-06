/* The looper's mix (mix.c): the voices (voices.c). */
#pragma once
#include <stdint.h>

/* The parts of a block fill: 0 the voices, 1 limiter and output. */
#define AUDIO_PARTS 2

extern volatile uint32_t audio_lofi_max; /* looper PRD 0007: the slowest voices part in the lofi world */
