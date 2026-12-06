/* The README's sound sample (PRD 0022): 12 bars at 90 BPM in D Kurd, mixed as audio.c mixes them.
 * Bars 1-4 the handpan alone; 5-8 drums (pattern 3), the tanpura and the handpan; 9-12 drums 8, bass 8 and the
 * handpan. Writes build/host/sample.wav; afconvert makes docs/orba-sample.m4a (command in docs/development.md). */
#include <stdio.h>
#include "ambience.h"
#include "bass.h"
#include "drums.h"
#include "handpan.h"
#include "room.h"
#include "wav.h"

#define RATE 48000
#define BPM 90.0f
#define STEP 8000 /* a sixteenth at 90 BPM: RATE * 60 / BPM / 4 */
#define BARS 12
#define TAIL (3 * RATE)
#define LEN (BARS * 16 * STEP + TAIL)

struct hit {
    int step;  /* sixteenth in the bar */
    int deg;   /* 0 = the Ding, 1..8 = scale note, lowest first */
    float strength, position;
};

static const struct hit calm[2][7] = {
    {{0, 0, 0.75f, 0.1f}, {3, 4, 0.40f, 0.3f}, {6, 5, 0.50f, 0.2f}, {8, 3, 0.60f, 0.4f},
     {10, 4, 0.40f, 0.3f}, {12, 1, 0.55f, 0.2f}, {14, 2, 0.35f, 0.5f}},
    {{0, 0, 0.70f, 0.1f}, {3, 6, 0.45f, 0.3f}, {6, 5, 0.50f, 0.2f}, {8, 4, 0.60f, 0.4f},
     {11, 3, 0.40f, 0.5f}, {12, 5, 0.50f, 0.3f}, {14, 8, 0.45f, 0.2f}},
};

static const struct hit busy[2][10] = {
    {{0, 0, 0.85f, 0.1f}, {2, 5, 0.45f, 0.3f}, {3, 4, 0.35f, 0.5f}, {4, 6, 0.60f, 0.2f}, {6, 5, 0.45f, 0.4f},
     {8, 7, 0.80f, 0.6f}, {10, 6, 0.45f, 0.3f}, {11, 5, 0.35f, 0.5f}, {12, 4, 0.60f, 0.2f}, {14, 3, 0.45f, 0.4f}},
    {{0, 0, 0.80f, 0.1f}, {2, 3, 0.45f, 0.3f}, {3, 4, 0.35f, 0.5f}, {4, 5, 0.60f, 0.2f}, {6, 8, 0.70f, 0.6f},
     {8, 7, 0.55f, 0.3f}, {10, 5, 0.45f, 0.4f}, {11, 4, 0.35f, 0.5f}, {12, 2, 0.60f, 0.2f}, {14, 1, 0.50f, 0.3f}},
};

static float out[LEN];

static void strike(const struct hit *h, int band)
{
    int note = h->deg ? handpan_pad_of_note[h->deg - 1] : 0;
    handpan_strike(note, h->strength, h->position);
    drums_follow(h->strength);
    ambience_follow(h->strength);
    if (band)
        bass_follow(drums_position(), handpan_midi(note));
}

int main(void)
{
    handpan_init(RATE);
    handpan_tune(3, 0); /* Kurd */
    drums_init(RATE);
    bass_init(RATE);
    bass_key(handpan_midi(0), handpan_steps(3));
    ambience_init(RATE);
    ambience_root(handpan_midi(0));
    room_init(RATE);
    room_set(1, 0.36f); /* the default of controls.c */

    float mono[HANDPAN_BLOCK], hand[HANDPAN_BLOCK], limit = 1.0f, top = 0;
    for (int i = 0; i < LEN; i += HANDPAN_BLOCK) {
        int s = i / STEP, bar = s / 16;
        if (i % STEP < HANDPAN_BLOCK && s < BARS * 16) {
            if (s == 3 * 16 + 4)
                ambience_play(0); /* fades in over 3 s: full on bar 5 */
            if (s == 4 * 16) {
                drums_play(3, BPM);
                bass_pattern(-1);
            }
            if (s == 7 * 16 + 8)
                ambience_stop();
            if (s == 8 * 16) {
                drums_pattern(8);
                bass_pattern(7);
            }
            if (bar < 8) {
                for (int k = 0; k < 7; k++)
                    if (calm[bar % 2][k].step == s % 16)
                        strike(&calm[bar % 2][k], bar >= 4);
            } else {
                for (int k = 0; k < 10; k++)
                    if (busy[bar % 2][k].step == s % 16)
                        strike(&busy[bar % 2][k], 1);
            }
        }
        if (s == BARS * 16 && i % STEP < HANDPAN_BLOCK) {
            drums_stop();
            bass_pattern(-1);
            handpan_strike(0, 0.7f, 0.1f);
        }
        for (int k = 0; k < HANDPAN_BLOCK; k++)
            mono[k] = hand[k] = 0;
        drums_render(mono, hand, HANDPAN_BLOCK);
        ambience_render(mono, HANDPAN_BLOCK);
        handpan_render(hand, HANDPAN_BLOCK);
        room_render(hand, mono, HANDPAN_BLOCK);
        for (int k = 0; k < HANDPAN_BLOCK && i + k < LEN; k++) { /* the peak limiter of audio.c */
            float x = mono[k], a = x < 0 ? -x : x;
            if (a * limit > 0.95f)
                limit = 0.95f / a;
            out[i + k] = x * limit;
            limit += (1.0f - limit) * 0.0005f;
            top = a > top ? a : top;
        }
    }
    for (int i = 0; i < LEN; i++) /* to a peak of 0.9: the Orba's volume does this on the device */
        out[i] *= 0.9f / top;
    write_wav("build/host/sample.wav", out, LEN, RATE);
    printf("sample: %.1f s, peak before the limiter %.2f, gain %.1f\n", (double)LEN / RATE, (double)top,
           (double)(0.9f / top));
    return 0;
}
