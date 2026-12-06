#include "room.h"

#include <stdint.h>

#include "modal.h"

#ifdef __arm__
#define SRAM __attribute__((section(".sram"))) /* 55 KB: too large for DTCM next to the stack */
#else
#define SRAM
#endif

#define BLOCK 64
#define COMBS 8
#define ALLPASSES 4
#define COMB_TOTAL 12000
#define AP_TOTAL 1701
#define IN_GAIN 0.015f      /* Freeverb's input gain */
#define WET 1.0f
#define DAMP 0.3f
#define SEND_MS 20.0f
#define MIX_BLOCKS 20.0f    /* the mix follows the dial in about 25 ms */
#define QUIET_S 20.0f       /* off this long: the tails are below -80 dB, the room stops computing */

/* Freeverb's tuning at 44.1 kHz, scaled to 48 kHz. */
static const int comb_len[COMBS] = {1215, 1293, 1390, 1476, 1548, 1623, 1695, 1760};
static const int ap_len[ALLPASSES] = {605, 480, 371, 245};

SRAM static float comb_buf[COMB_TOTAL], ap_buf[AP_TOTAL];

static struct {
    float *buf;
    int len, i;
    float store;
} comb[COMBS];
static struct {
    float *buf;
    int len, i;
} ap[ALLPASSES];

static volatile int want_on;
static volatile float want_mix;
static float rate, send, mix;
static int quiet;

NOT_PER_SAMPLE void room_init(float sample_rate)
{
    rate = sample_rate;
    float *b = comb_buf;
    for (int c = 0; c < COMBS; c++) {
        comb[c].buf = b;
        comb[c].len = comb_len[c];
        comb[c].i = 0;
        comb[c].store = 0;
        b += comb_len[c];
    }
    b = ap_buf;
    for (int a = 0; a < ALLPASSES; a++) {
        ap[a].buf = b;
        ap[a].len = ap_len[a];
        ap[a].i = 0;
        b += ap_len[a];
    }
    for (int i = 0; i < COMB_TOTAL; i++)
        comb_buf[i] = 0;
    for (int i = 0; i < AP_TOTAL; i++)
        ap_buf[i] = 0;
    want_on = 0;
    want_mix = mix = 0;
    send = 0;
    quiet = (int)(QUIET_S * rate);
}

NOT_PER_SAMPLE void room_set(int on, float mix_)
{
    want_mix = mix_ < 0 ? 0 : mix_ > 1 ? 1 : mix_;
    want_on = on;
}

static void block(const float *restrict in, float *restrict out, int n)
{
    int on = want_on;
    mix += (want_mix - mix) / MIX_BLOCKS;
    if (!on && send == 0 && quiet >= (int)(QUIET_S * rate)) {
        for (int j = 0; j < n; j++)
            out[j] += in[j];
        return;
    }
    quiet = on || send > 0 ? 0 : quiet + n;

    float s0 = send, max_ds = (float)n * 1000.0f / (SEND_MS * rate), ds = (on ? 1.0f : 0.0f) - s0;
    ds = ds > max_ds ? max_ds : ds < -max_ds ? -max_ds : ds;
    send = s0 + ds;
    ds /= (float)n;

    float ease = mix * (2.0f - mix); /* the low half of the dial is audible too */
    /* PRD 0018: without the echo the reverb is up to 1.3 times louder at full mix, as loud as both were (+3.3 dB) */
    float fb = 0.74f + 0.22f * mix, wet = WET * ease * (1.0f + 0.3f * mix);
    float rev[BLOCK];
    for (int j = 0; j < n; j++)
        rev[j] = IN_GAIN * (s0 + ds * (float)j) * in[j];

    float acc[BLOCK] = {0};
    for (int c = 0; c < COMBS; c++) {
        float *restrict b = comb[c].buf, st = comb[c].store;
        int i = comb[c].i, len = comb[c].len;
        for (int j = 0; j < n; j++) {
            float y = b[i];
            st = y * (1.0f - DAMP) + st * DAMP;
            b[i] = rev[j] + st * fb;
            acc[j] += y;
            if (++i == len)
                i = 0;
        }
        comb[c].i = i;
        comb[c].store = st;
    }
    for (int a = 0; a < ALLPASSES; a++) {
        float *restrict b = ap[a].buf;
        int i = ap[a].i, len = ap[a].len;
        for (int j = 0; j < n; j++) {
            float y = b[i], x = acc[j];
            b[i] = x + 0.5f * y;
            acc[j] = y - x;
            if (++i == len)
                i = 0;
        }
        ap[a].i = i;
    }
    for (int j = 0; j < n; j++)
        out[j] += in[j] + wet * acc[j];
}

void room_render(const float *restrict in, float *restrict out, int n)
{
    for (int k = 0; k < n; k += BLOCK)
        block(in + k, out + k, n - k < BLOCK ? n - k : BLOCK);
}
