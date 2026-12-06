/* Renders the room sound of PRD 0003 (M9) on the Mac: a handpan phrase dry, at the default mix and at full mix in
 * build/host/room/, plus checks of decay, level, stability, the dry path and the stop when off (no echo since PRD 0018).
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_room.c firmware/handpan/room.c \
 *   firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_room -lm && build/host/render_room */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "handpan.h"
#include "room.h"
#include "wav.h"

#define RATE 48000
#define SECONDS 14
#define N (RATE * SECONDS)
#define DEFAULT_MIX 0.36f

static float dry[N], out[N];
static int fail;

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

static float peak(const float *x, int from, int to)
{
    float p = 0;
    for (int i = from; i < to; i++)
        p = fabsf(x[i]) > p ? fabsf(x[i]) : p;
    return p;
}

static double energy(const float *x, int from, int to)
{
    double e = 0;
    for (int i = from; i < to; i++)
        e += (double)x[i] * (double)x[i];
    return e;
}

/* A phrase at 90 BPM: eighths over 2 bars, a chord, then 6 s to ring out. */
static void phrase(void)
{
    static const int notes[16] = {0, 4, 5, 3, 6, 2, 7, 1, 0, 5, 4, 6, 3, 7, 2, 8};
    memset(dry, 0, sizeof dry);
    handpan_init(RATE);
    for (int i = 0, s = 0; i < N; i += 64) {
        if (s < 16 && i >= s * RATE / 3) {
            handpan_strike(notes[s], s % 4 == 0 ? 0.9f : 0.5f, 0.2f);
            if (s == 15)
                handpan_strike(4, 0.8f, 0.2f);
            s++;
        }
        handpan_render(dry + i, 64);
    }
}

static void run(const float *in, float *o, int n, int on, float mix)
{
    memset(o, 0, sizeof(float) * (unsigned)n);
    room_init(RATE);
    room_set(on, mix);
    for (int i = 0; i < n; i += 64)
        room_render(in + i, o + i, n - i < 64 ? n - i : 64);
}

/* Time for the wet response of an impulse to fall 60 dB (Schroeder backward integration), in seconds. */
static float rt60(float mix)
{
    static float imp[N];
    memset(imp, 0, sizeof imp);
    imp[RATE / 10] = 1;
    run(imp, out, N, 1, mix);
    out[RATE / 10] = 0;
    double total = energy(out, 0, N), left = total;
    for (int i = 0; i < N; i++) {
        left -= (double)out[i] * (double)out[i];
        if (left < total * 1e-6)
            return (float)(i - RATE / 10) / RATE;
    }
    return SECONDS;
}

int main(void)
{
    mkdir("build/host/room", 0755);

    printf("decay (impulse, wet only, to -60 dB):\n");
    float lo = rt60(0.1f), mid = rt60(DEFAULT_MIX), hi = rt60(1.0f);
    printf("  mix 10 %%: %.2f s, %.0f %%: %.2f s, 100 %%: %.2f s\n", (double)lo, (double)(DEFAULT_MIX * 100),
           (double)mid, (double)hi);
    check(lo < mid && mid < hi, "a larger mix rings longer");
    check(mid > 1.0f && mid < 4.0f && hi > 3.0f && hi < 10.0f, "default 1-4 s, full 3-10 s");

    printf("handpan phrase:\n");
    phrase();
    write_wav("build/host/room/dry.wav", dry, N, RATE);
    float pk_dry = peak(dry, 0, N);
    double e_dry = energy(dry, 0, N);
    const float mixes[2] = {DEFAULT_MIX, 1.0f};
    for (int m = 0; m < 2; m++) {
        clock_t t0 = clock();
        run(dry, out, N, 1, mixes[m]);
        double ns = 1e9 * (double)(clock() - t0) / CLOCKS_PER_SEC / N;
        float pk = peak(out, 0, N);
        double e = energy(out, 0, N);
        int nan = 0;
        for (int i = 0; i < N; i++)
            nan |= out[i] != out[i];
        printf("  mix %3.0f %%: peak %.3f (dry %.3f), energy +%.1f dB, %.0f ns a sample on the Mac\n",
               (double)(mixes[m] * 100), (double)pk, (double)pk_dry, 10 * log10(e / e_dry), ns);
        check(!nan && pk < 1.6f * pk_dry, "no runaway: the peak at most 1.6 times the dry peak");
        if (m == 0)
            check(e > 1.12 * e_dry && e < 2.5 * e_dry, "default: the room adds 0.5 to 4 dB");
        else
            check(e > 2.0 * e_dry && e < 6.0 * e_dry, "full: a wash, 3 to 8 dB over dry");
        write_wav(m ? "build/host/room/full.wav" : "build/host/room/default.wav", out, N, RATE);
    }

    printf("dry path:\n");
    run(dry, out, N, 1, 0);
    check(memcmp(dry, out, sizeof dry) == 0, "mix 0: the output is the dry sound, bit for bit");
    run(dry, out, N, 0, 1.0f);
    check(memcmp(dry, out, sizeof dry) == 0, "off from the start: dry, bit for bit");

    printf("off:\n");
    static float tail[RATE * 30];
    memset(out, 0, sizeof out);
    memset(tail, 0, sizeof tail);
    room_init(RATE);
    room_set(1, 1.0f);
    for (int i = 0; i < RATE * 30; i += 64) {
        if (i == 4 * RATE)
            room_set(0, 1.0f);
        room_render(i < N ? dry + i : tail + RATE * 29, tail + i, 64); /* silence after the phrase */
    }
    float ring = peak(tail, 4 * RATE + RATE / 2, 5 * RATE), late = peak(tail, 26 * RATE, 30 * RATE);
    printf("  0.5-1 s after off: peak %.4f; 22 s after: %.6f\n", (double)ring, (double)late);
    check(ring > 0.01f, "the tails ring out after off");
    check(late == 0, "20 s after off the room is silent and stops computing");

    printf(fail ? "FAIL\n" : "all checks passed\n");
    return fail;
}
