#include "audio.h"
#include "ambience.h"
#include "board.h"
#include "drums.h"
#include "handpan.h"
#include "rainstick.h"
#include "room.h"
#include "uac.h"

static float hand[AUDIO_BLOCK], music_l[AUDIO_BLOCK], music_r[AUDIO_BLOCK];

int audio_mix(float *mono, uint32_t *t, const float **l, const float **r)
{
    for (int i = 0; i < AUDIO_BLOCK; i++)
        hand[i] = 0;
    drums_render(mono, hand, AUDIO_BLOCK); /* the drums dry, the bass into the room (PRD 0021) */
    t[1] = DWT_CYCCNT;
    ambience_render(mono, AUDIO_BLOCK);
    t[2] = DWT_CYCCNT;
    int k = ambience_playing();
    if (k >= 0 && t[2] - t[1] > STATUS->debug[33 + k]) /* PRD 0008 M4: the cost of each sound */
        STATUS->debug[33 + k] = t[2] - t[1];
    handpan_render(hand, AUDIO_BLOCK);
    drums_hand_render(hand, AUDIO_BLOCK); /* PRD 0018 F16: the hand drum into the room too */
    rainstick_render(hand, AUDIO_BLOCK);
    t[3] = DWT_CYCCNT;
    room_render(hand, mono, AUDIO_BLOCK); /* the bass, the handpan, the hand drum, the bump and the rain stick, dry and in the room */
    t[4] = DWT_CYCCNT;
    *l = music_l;
    *r = music_r;
    return uac_take(music_l, music_r, AUDIO_BLOCK);
}
