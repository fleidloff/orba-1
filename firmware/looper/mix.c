#include "audio.h"
#include "board.h"
#include "voices.h"

volatile uint32_t audio_lofi_max;

int audio_mix(float *mono, uint32_t *t, const float **l, const float **r)
{
    (void)l;
    (void)r;
    voices_render(mono, AUDIO_BLOCK);
    t[1] = DWT_CYCCNT;
    if (voices_lofi() && t[1] - t[0] > audio_lofi_max)
        audio_lofi_max = t[1] - t[0];
    return 0;
}
