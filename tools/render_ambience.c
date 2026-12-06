/* Renders the pad 6 menu of PRD 0003 (M8) and PRD 0008 (M1) on the Mac into build/host/ambience/: the 4 drones on D
 * (<k>_<name>.wav), on C# (_csharp), after soft playing (_soft) and with a root change at 8 s (_root), and the 4
 * natural sounds (25 s each, with the fade in). Checks: level, pitch, how the drones follow, root changes, fades,
 * crossfade, block size; and the time per sample on the Mac.
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_ambience.c firmware/handpan/ambience.c \
 *   firmware/shared/modal.c -o build/host/render_ambience -lm && build/host/render_ambience */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "ambience.h"
#include "wav.h"

#define RATE 48000
#define SECONDS 25
#define N (RATE * SECONDS)
#define BLOCK 64
#define D 50      /* the Ding D3: the drones on D2 */
#define CSHARP 61 /* the highest root: C#3 */
#define FIRESIDE 6

static float out[N], other[N], soft[N], w[N];
static int fail;
static const char *const names[AMBIENCES] = {"tanpura", "shruti", "pad",      "overtone",
                                              "drips",   "waterfall", "fireside", "night"};

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

static float rms(const float *x, float from_s, float to_s)
{
    int from = (int)(from_s * RATE), to = (int)(to_s * RATE);
    double e = 0;
    for (int i = from; i < to; i++)
        e += (double)x[i] * (double)x[i];
    return (float)sqrt(e / (to - from));
}

/* The rms after the A-weighting of IEC 61672 (the ear at a low level): 2 high-passes at 20.6 Hz, one at 107.7 Hz and
 * one at 737.9 Hz, 2 low-passes at 12194 Hz, each one-pole by the bilinear transform; 0 dB at 1 kHz. */
static double a_pass(const float *x, int from, int to)
{
    static const double hz[6] = {20.6, 20.6, 107.7, 737.9, 12194, 12194};
    double x1[6] = {0}, y1[6] = {0}, e = 0;
    for (int i = from; i < to; i++) {
        double v = (double)x[i];
        for (int s = 0; s < 6; s++) {
            double k = tan(M_PI * hz[s] / RATE), b = s < 4 ? 1 / (1 + k) : k / (1 + k), a = (k - 1) / (1 + k);
            double y = s < 4 ? b * (v - x1[s]) - a * y1[s] : b * (v + x1[s]) - a * y1[s];
            x1[s] = v;
            y1[s] = y;
            v = y;
        }
        if (i >= from + RATE / 2) /* the filters settle */
            e += v * v;
    }
    return sqrt(e / (to - from - RATE / 2));
}

static float a_weighted(const float *x, float from_s, float to_s)
{
    static double norm;
    if (norm == 0) {
        for (int i = 0; i < 2 * RATE; i++)
            w[i] = (float)sin(2 * M_PI * 1000 * i / RATE);
        norm = a_pass(w, 0, 2 * RATE) / (double)rms(w, 0.5f, 2);
    }
    return (float)(a_pass(x, (int)(from_s * RATE), (int)(to_s * RATE)) / norm);
}

static float db(float a, float b)
{
    return 20 * log10f(a / b);
}

static float peak(const float *x, float from_s, float to_s)
{
    float p = 0;
    for (int i = (int)(from_s * RATE); i < (int)(to_s * RATE); i++)
        p = fabsf(x[i]) > p ? fabsf(x[i]) : p;
    return p;
}

static float jump(const float *x, float from_s, float to_s) /* the largest step between two samples: a click */
{
    float j = 0;
    for (int i = (int)(from_s * RATE) + 1; i < (int)(to_s * RATE); i++)
        j = fabsf(x[i] - x[i - 1]) > j ? fabsf(x[i] - x[i - 1]) : j;
    return j;
}

static float brightness(const float *x, float from_s, float to_s) /* rms of the slope against the rms */
{
    double e = 0, d = 0;
    for (int i = (int)(from_s * RATE) + 1; i < (int)(to_s * RATE); i++) {
        e += (double)x[i] * (double)x[i];
        d += (double)(x[i] - x[i - 1]) * (double)(x[i] - x[i - 1]);
    }
    return (float)sqrt(d / e);
}

/* The strongest frequency within 12 cents of hz (Goertzel on a Hann window, 0.2 cent steps), in cents off hz. */
static float cents_off(const float *x, float from_s, float to_s, float hz)
{
    int from = (int)(from_s * RATE), len = (int)(to_s * RATE) - from;
    for (int i = 0; i < len; i++)
        w[i] = x[from + i] * (0.5f - 0.5f * cosf(2 * (float)M_PI * (float)i / (float)(len - 1)));
    double best = -1;
    int at = 0;
    for (int c = -60; c <= 60; c++) {
        double f = (double)hz * pow(2, c / 6000.0), k = 2 * cos(2 * M_PI * f / RATE), s1 = 0, s2 = 0;
        for (int i = 0; i < len; i++) {
            double s0 = (double)w[i] + k * s1 - s2;
            s2 = s1;
            s1 = s0;
        }
        double p = s1 * s1 + s2 * s2 - k * s1 * s2;
        if (p > best) {
            best = p;
            at = c;
        }
    }
    return (float)at / 5;
}

static float midi_hz(int midi)
{
    return 440.0f * powf(2, (float)(midi - 69) / 12);
}

typedef void hook_fn(int i); /* called before the block at sample i */

/* Sound k on the Ding `ding` from t = 0 in blocks of `block`; `softly` notes of 0.1 played before it starts. */
static void render(float *x, int k, int n, int block, int ding, int softly, hook_fn *hook)
{
    memset(x, 0, sizeof(float) * (unsigned)n);
    ambience_init(RATE);
    ambience_root(ding);
    for (int j = 0; j < softly; j++)
        ambience_follow(0.1f);
    ambience_play(k);
    for (int i = 0; i < n; i += block) {
        if (hook)
            hook(i);
        ambience_render(x + i, n - i < block ? n - i : block);
    }
}

static void soft_at_10(int i) /* hard playing, then soft from 10 s on */
{
    if (i == 10 * RATE)
        for (int j = 0; j < 30; j++)
            ambience_follow(0.1f);
}

static void one_note_at_10(int i) /* one soft note (0.15) after hard playing */
{
    if (i == 10 * RATE)
        ambience_follow(0.15f);
}

static void dial_at_8(int i) /* the root dialed up a semitone every 0.2 s, from 8 s to 9.8 s: Eb ... C */
{
    if (i >= 8 * RATE && i <= 9 * RATE + RATE * 4 / 5 && (i - 8 * RATE) % (RATE / 5) == 0)
        ambience_root(D + 1 + (i - 8 * RATE) / (RATE / 5));
}

static void fire_at_10_stop_at_20(int i)
{
    if (i == 10 * RATE)
        ambience_play(FIRESIDE);
    if (i == 20 * RATE)
        ambience_stop();
}

static void wav(const float *x, int k, const char *what)
{
    char path[96];
    snprintf(path, sizeof path, "build/host/ambience/%d_%s%s.wav", k + 1, names[k], what);
    write_wav(path, x, N, RATE);
}

int main(void)
{
    mkdir("build/host/ambience", 0755);
    printf("all 8 (%d s, fade in over 3 s):\n", SECONDS);
    for (int k = 0; k < AMBIENCES; k++) {
        clock_t t0 = clock();
        render(out, k, N, BLOCK, D, 0, NULL);
        double ns = 1e9 * (double)(clock() - t0) / CLOCKS_PER_SEC / N;
        float level = rms(out, 5, SECONDS), pk = peak(out, 0, SECONDS), start = rms(out, 0, 0.5f);
        printf("  %d %-9s rms %.3f, peak %.3f, first 0.5 s %.3f, %.0f ns a sample on the Mac\n", k + 1, names[k],
               (double)level, (double)pk, (double)start, ns);
        if (k < AMBIENCE_DRONES)
            check(pk < 0.15f, "a drone: peak below 0.15");
        else
            check(pk > 0.015f && pk < 0.1f && level < 0.012f, "an add-on: peak 0.015 to 0.1, rms at most 0.012");
        check(start < 0.2f * level, "the fade in starts quiet");
        wav(out, k, "");
    }

    printf("drones (PRD 0008):\n");
    float on_d[AMBIENCE_DRONES], on_csharp[AMBIENCE_DRONES], softly[AMBIENCE_DRONES];
    for (int k = 0; k < AMBIENCE_DRONES; k++) {
        printf(" %d %s\n", k + 1, names[k]);
        render(out, k, N, BLOCK, D, 0, NULL);
        float r = cents_off(out, 5, SECONDS, midi_hz(38)), f = cents_off(out, 5, SECONDS, midi_hz(45));
        render(other, k, N, BLOCK, CSHARP, 0, NULL);
        float r2 = cents_off(other, 5, SECONDS, midi_hz(49)), f2 = cents_off(other, 5, SECONDS, midi_hz(56));
        wav(other, k, "_csharp");
        on_d[k] = 20 * log10f(a_weighted(out, 5, SECONDS));
        on_csharp[k] = 20 * log10f(a_weighted(other, 5, SECONDS));
        printf("  on D: D2 %+.1f, A2 %+.1f cents; on C#: C#3 %+.1f, G#3 %+.1f cents\n", (double)r, (double)f,
               (double)r2, (double)f2);
        check(fabsf(r) <= 1 && fabsf(f) <= 1 && fabsf(r2) <= 1 && fabsf(f2) <= 1,
              "F3: root and fifth within 1 cent, in the range of the bass");

        render(soft, k, N, BLOCK, D, 30, NULL);
        wav(soft, k, "_soft");
        softly[k] = 20 * log10f(a_weighted(soft, 5, SECONDS));
        float lv = db(rms(soft, 5, SECONDS), rms(out, 5, SECONDS));
        float br = brightness(soft, 5, SECONDS) / brightness(out, 5, SECONDS);
        printf("  soft against hard: %.1f dB, brightness %.2f\n", (double)lv, (double)br);
        check(lv < -7.5f && lv > -11, "F4: soft playing about -8 dB");
        check(br < 0.85f, "F4: soft playing darker");

        render(other, k, N, BLOCK, D, 0, dial_at_8);
        wav(other, k, "_root");
        int same = 1, moved = 0;
        for (int i = 0; i < (int)(10.29f * RATE); i++)
            same &= other[i] == out[i];
        for (int i = (int)(10.4f * RATE); i < (int)(10.6f * RATE); i++)
            moved |= other[i] != out[i];
        float c = cents_off(other, 12, SECONDS, midi_hz(48));
        float j = jump(other, 10.2f, 12), j0 = fmaxf(jump(out, 5, 10), jump(other, 13, SECONDS));
        printf("  dialed D to C: C3 %+.1f cents; largest step in the crossfade %.4f, before or after %.4f\n", (double)c,
               (double)j, (double)j0);
        check(same && moved, "F3: it moves only after the root rests 0.5 s");
        check(fabsf(c) <= 1, "F3: then on the new root within 1 cent");
        check(j < 1.5f * j0, "F3: no click in the root crossfade");
    }

    printf("level by ear (PRD 0019, dB(A)FS):\n");
    float mean_d = 0, mean_csharp = 0, worst = 0;
    for (int k = 0; k < AMBIENCE_DRONES; k++) {
        mean_d += on_d[k] / AMBIENCE_DRONES;
        mean_csharp += on_csharp[k] / AMBIENCE_DRONES;
    }
    for (int k = 0; k < AMBIENCE_DRONES; k++) {
        printf("  %d %-9s on D %.1f, on C# %.1f, soft playing on D %.1f\n", k + 1, names[k], (double)on_d[k],
               (double)on_csharp[k], (double)softly[k]);
        worst = fmaxf(worst, fmaxf(fabsf(on_d[k] - mean_d), fabsf(on_csharp[k] - mean_csharp)));
    }
    float pad_d = on_d[2] - (mean_d * AMBIENCE_DRONES - on_d[2]) / (AMBIENCE_DRONES - 1);
    float pad_csharp = on_csharp[2] - (mean_csharp * AMBIENCE_DRONES - on_csharp[2]) / (AMBIENCE_DRONES - 1);
    printf("  the farthest from the mean of the 4: %.1f dB; the soft pad against the other 3: D %+.1f, C# %+.1f dB\n",
           (double)worst, (double)pad_d, (double)pad_csharp);
    check(fabsf(pad_d) <= 2 && fabsf(pad_csharp) <= 2, "PRD 0019 F1: the soft pad within 2 dB of the other 3, by ear");
    check(worst <= 3, "PRD 0019 F6: each drone within 3 dB of the mean of the 4, by ear, on D and on C#");

    printf("follow (the soft pad):\n");
    render(out, 2, N, BLOCK, D, 0, NULL);
    render(soft, 2, N, BLOCK, D, 30, NULL);
    render(other, 2, N, BLOCK, D, 0, soft_at_10);
    float first = db(rms(other, 10, 10.3f), rms(out, 10, 10.3f)), glide = db(rms(other, 15, 20), rms(soft, 15, 20));
    float kept = db(rms(other, 20, SECONDS), rms(soft, 20, SECONDS));
    printf("  soft from 10 s: %.2f dB in the first 0.3 s, %.2f dB off the soft level from 15 s, %.2f dB from 20 s\n",
           (double)first, (double)glide, (double)kept);
    check(first > -1, "F4: not with each note, it glides");
    check(fabsf(glide) < 0.5f, "F4: at the soft level after a few seconds (a time constant of 1.5 s)");
    check(fabsf(kept) < 0.5f, "F4: it keeps its level when you stop playing");
    render(other, 2, N, BLOCK, D, 0, one_note_at_10);
    float one = db(rms(other, 14, SECONDS), rms(out, 14, SECONDS));
    printf("  one soft note (0.15) after hard playing: %.2f dB\n", (double)one);
    check(one > -1 && one < 0, "F4: one soft note moves it by less than 1 dB");

    printf("fades:\n");
    render(out, 0, N, BLOCK, D, 0, fire_at_10_stop_at_20);
    float before = rms(out, 9, 10), after = rms(out, 14, 20), gap = 1;
    for (float t = 10; t < 13; t += 0.25f)
        gap = fminf(gap, rms(out, t, t + 0.25f));
    printf("  tanpura %.3f, fireside %.3f, quietest 0.25 s of the crossfade %.4f, 3.5 s after the stop: peak %.5f\n",
           (double)before, (double)after, (double)gap, (double)peak(out, 23.5f, SECONDS));
    check(gap > 0.3f * fminf(before, after), "F2: no gap in the crossfade from a drone to a natural sound");
    check(jump(out, 10, 13) < 1.5f * fmaxf(jump(out, 5, 10), jump(out, 14, 20)), "F2: no click in it");
    check(peak(out, 23.5f, SECONDS) == 0, "the fade out ends in silence after 3 s");
    for (int k = 0; k < AMBIENCES; k++) {
        render(out, k, RATE / 100, BLOCK, D, 0, NULL);
        if (jump(out, 0, 0.01f) >= 0.001f) {
            check(0, names[k]);
            break;
        }
        if (k == AMBIENCES - 1)
            check(1, "each fade in starts without a click");
    }

    printf("block size:\n");
    float diff = 0;
    for (int k = 0; k < AMBIENCES; k++) {
        render(out, k, 6 * RATE, 64, D, 0, NULL);
        render(other, k, 6 * RATE, 37, D, 0, NULL);
        for (int i = 0; i < 6 * RATE; i++)
            diff = fabsf(out[i] - other[i]) > diff ? fabsf(out[i] - other[i]) : diff;
    }
    printf("  all 8, blocks of 64 against 37 samples: largest difference %.2g\n", (double)diff);
    check(diff == 0, "the block size does not change the sound");

    printf(fail ? "FAIL\n" : "all checks passed\n");
    return fail;
}
