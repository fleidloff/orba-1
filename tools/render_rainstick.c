/* Renders the rain stick of PRD 0011 on the Mac from angle paths into build/host/rainstick/, and the level against
 * the band and a hard handpan note (level.wav). Checks F2 to F5: thresholds, flow, run out and run back, power-on,
 * density, pitch, clicks, level; PRD 0024: the flow and the level follow the tilt;
 * and the time per sample on the Mac.
 * The playing path is synthetic (the measured tilt of hardware.md plus pad strikes) until M1 records one.
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_rainstick.c firmware/handpan/rainstick.c \
 *   firmware/handpan/drums.c firmware/handpan/bass.c firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_rainstick -lm \
 *   && build/host/render_rainstick */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "bass.h"
#include "drums.h"
#include "handpan.h"
#include "rainstick.h"
#include "wav.h"

#define RATE 48000
#define BLOCK 64
#define SECONDS 60
#define N (RATE * SECONDS)
#define IMU (RAINSTICK_HZ * SECONDS)
#define BAR 128000 /* one bar at 90 BPM */

static float out[N], other[N], s_at[IMU], grains_at[IMU];
static int fail, imu_n;

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

static float rms(const float *x, float from_s, float to_s)
{
    double e = 0;
    int from = (int)(from_s * RATE), to = (int)(to_s * RATE);
    for (int i = from; i < to; i++)
        e += (double)x[i] * (double)x[i];
    return (float)sqrt(e / (to - from));
}

static float peak(const float *x, float from_s, float to_s)
{
    float p = 0;
    for (int i = (int)(from_s * RATE); i < (int)(to_s * RATE); i++)
        p = fmaxf(p, fabsf(x[i]));
    return p;
}

static float jump(const float *x, float from_s, float to_s)
{
    float j = 0;
    for (int i = (int)(from_s * RATE) + 1; i < (int)(to_s * RATE); i++)
        j = fmaxf(j, fabsf(x[i] - x[i - 1]));
    return j;
}

static float db(float a, float b)
{
    return 20 * log10f(a / b);
}

/* A path: the angle at time t, as gravity in body axes (a roll about X), plus the movement the hands add. */
typedef void path_fn(float t, float g[3]);

static void tilt(float deg, float g[3])
{
    float r = deg * (float)M_PI / 180;
    g[0] = 0;
    g[1] = sinf(r);
    g[2] = cosf(r);
}

static float ramp(float t, float t0, float len, float from, float to)
{
    float u = fminf(fmaxf((t - t0) / len, 0), 1);
    return from + (to - from) * (0.5f - 0.5f * cosf((float)M_PI * u));
}

static void slow_turn(float t, float g[3]) /* over in 6 s, then held */
{
    tilt(ramp(t, 1, 6, 0, 180), g);
}

static void fast_flip(float t, float g[3]) /* over in 0.3 s at 1 s, the hands push 0.8 g across */
{
    tilt(ramp(t, 1, 0.3f, 0, 180), g);
    if (t > 1 && t < 1.3f)
        g[0] += 0.8f * sinf((float)M_PI * (t - 1) / 0.3f);
}

static void back_at_half(float t, float g[3]) /* the fast flip, back over at 3 s */
{
    fast_flip(t, g);
    if (t >= 3)
        tilt(ramp(t, 3, 0.3f, 180, 0), g);
}

static void start_upside_down(float t, float g[3]) /* power-on upside down, back over at 5 s */
{
    tilt(ramp(t, 5, 0.3f, 180, 0), g);
}

static void wobble(float t, float g[3]) /* onto its side, then 90 +- 4 degrees at 1.5 Hz: inside the gap */
{
    tilt(t < 2 ? ramp(t, 0, 2, 0, 90) : 90 + 4 * sinf(2 * (float)M_PI * 1.5f * (t - 2)), g);
}

static float hold_deg;
static void hold(float t, float g[3]) /* over to hold_deg in 0.5 s at 1 s */
{
    tilt(ramp(t, 1, 0.5f, 0, hold_deg), g);
}

static void pour(float t, float g[3]) /* PRD 0024: 100 degrees for 7 s, 130 for 4 s, then upside down */
{
    tilt(t < 8 ? ramp(t, 1, 0.5f, 0, 100) : t < 13 ? ramp(t, 8, 1, 100, 130) : ramp(t, 13, 1, 130, 180), g);
}

static void back_to_hold(float t, float g[3]) /* power-on upside down, then to hold_deg */
{
    tilt(ramp(t, 1, 0.5f, 180, hold_deg), g);
}

/* Playing on the lap or in the hand: roll up to +-86, pitch up to +-55 degrees (hardware.md, IMU), slow random
 * moves, and four pad strikes a second that shake the body up to 2.1 g for 7 ms (PRD 0003 M4). */
static void playing(float t, float g[3])
{
    float roll = 86 * sinf(0.31f * t) * sinf(0.07f * t + 1), pitch = 55 * sinf(0.23f * t + 2) * sinf(0.05f * t);
    float r = roll * (float)M_PI / 180, p = pitch * (float)M_PI / 180;
    g[0] = -sinf(p);
    g[1] = cosf(p) * sinf(r);
    g[2] = cosf(p) * cosf(r);
    float u = fmodf(t, 0.25f);
    if (u < 0.007f) {
        int k = (int)(t * 4);
        g[k % 3] += (k % 2 ? 2.1f : -2.1f) * (0.5f + 0.5f * (float)(k * 7 % 10) / 10);
    }
}

/* The model and the voice along a path, in audio blocks; the accelerometer runs at its own 416 Hz. */

static void render(path_fn *path, float seconds, float *x)
{
    int n = (int)(seconds * RATE), k = 0;
    memset(x, 0, sizeof(float) * (unsigned)n);
    rainstick_init(RATE);
    for (int i = 0; i < n; i += BLOCK) {
        for (; (double)k * RATE / RAINSTICK_HZ <= i && k < IMU; k++) {
            float g[3];
            path((float)k / RAINSTICK_HZ, g);
            rainstick_gravity(g);
            s_at[k] = rain.s;
            grains_at[k] = rain.grains;
        }
        rainstick_render(x + i, n - i < BLOCK ? n - i : BLOCK);
    }
    imu_n = k;
}

static float rain_start(void) /* the first grain, in seconds */
{
    for (int k = 0; k < imu_n; k++)
        if (grains_at[k] > 0)
            return (float)k / RAINSTICK_HZ;
    return -1;
}

static float when_s(float level) /* seconds from the first grain until s passes level, -1 never */
{
    for (int k = 1; k < imu_n; k++)
        if ((s_at[k - 1] < level) != (s_at[k] < level))
            return (float)k / RAINSTICK_HZ - rain_start();
    return -1;
}

static float rain_time(float from_s, float to_s) /* seconds with grains in [from_s, to_s) */
{
    int c = 0;
    for (int k = (int)(from_s * RAINSTICK_HZ); k < (int)(to_s * RAINSTICK_HZ) && k < imu_n; k++)
        c += grains_at[k] > 0;
    return (float)c / RAINSTICK_HZ;
}

static float grains_where(float s) /* the grain rate where s first passes s */
{
    for (int k = 1; k < imu_n; k++)
        if ((s_at[k - 1] < s) != (s_at[k] < s))
            return grains_at[k];
    return 0;
}

static void wav(const char *name, const float *x, float seconds)
{
    char path[96];
    snprintf(path, sizeof path, "build/host/rainstick/%s.wav", name);
    write_wav(path, x, (int)(seconds * RATE), RATE);
}

/* The largest bin of the spectrum (Welch, 20 Hz bins, Hann) against the median of the bins within a third of an
 * octave around it, 200 Hz to 8 kHz: a pitch shows as a peak. */
static float tonal_peak_db(const float *x, float from_s, float to_s)
{
    enum { LEN = RATE / 20, BINS = 391 }; /* 200 + 20 k Hz */
    static double p[BINS];
    static float win[LEN];
    memset(p, 0, sizeof p);
    for (int i = (int)(from_s * RATE); i + LEN <= (int)(to_s * RATE); i += LEN / 2) {
        for (int j = 0; j < LEN; j++)
            win[j] = x[i + j] * (0.5f - 0.5f * cosf(2 * (float)M_PI * (float)j / LEN));
        for (int b = 0; b < BINS; b++) {
            double k = 2 * cos(2 * M_PI * (200.0 + 20.0 * b) / RATE), s1 = 0, s2 = 0;
            for (int j = 0; j < LEN; j++) {
                double s0 = (double)win[j] + k * s1 - s2;
                s2 = s1;
                s1 = s0;
            }
            p[b] += s1 * s1 + s2 * s2 - k * s1 * s2;
        }
    }
    float worst = 0;
    for (int b = 0; b < BINS; b++) {
        double hz = 200.0 + 20.0 * b, near[BINS];
        int m = 0;
        for (int c = 0; c < BINS; c++) {
            double f = 200.0 + 20.0 * c;
            if (f > hz / 1.122 && f < hz * 1.122)
                near[m++] = p[c];
        }
        for (int i = 1; i < m; i++) /* insertion sort: a few dozen bins */
            for (int j = i; j > 0 && near[j - 1] > near[j]; j--) {
                double t = near[j];
                near[j] = near[j - 1];
                near[j - 1] = t;
            }
        worst = fmaxf(worst, (float)(10 * log10(p[b] / near[m / 2])));
    }
    return worst;
}

int main(void)
{
    mkdir("build/host/rainstick", 0755);

    printf("paths (WAVs):\n");
    clock_t t0 = clock();
    render(fast_flip, 16, out);
    double ns = 1e9 * (double)(clock() - t0) / CLOCKS_PER_SEC / (16.0 * RATE);
    wav("fast_flip", out, 16);
    float full = rms(out, 2, 4), full_peak = peak(out, 1, 16), full_jump = jump(out, 2, 4);
    float t90 = when_s(0.9f), first = rain_time(0, 16), end = when_s(1.0f - 1e-6f);
    float tail = grains_where(0.95f) / grains_where(0.5f);
    float tone = tonal_peak_db(out, 2, 4);
    int first_grain = 0;
    while (out[first_grain] == 0)
        first_grain++;
    float start_jump = jump(out, (float)first_grain / RATE, (float)first_grain / RATE + 0.1f);
    int last = N - 1;
    while (last > 0 && out[last] == 0)
        last--;
    float stop = rain_start() + end + 1.0f / RAINSTICK_HZ, dry = peak(out, stop + 0.02f, stop + 0.5f);
    printf("  fast flip: rms %.4f, peak %.3f; from the first grain: 90 %% fell at %.2f s, all at %.2f s; rain %.2f s; "
           "%.1f ns a sample\n",
           (double)full, (double)full_peak, (double)t90, (double)end, (double)first, ns);

    render(slow_turn, 25, other);
    wav("slow_turn", other, 25);
    float slow_start = rain_start();
    printf("  slow turn: rain starts at %.2f s (95 degrees at %.2f s), 90 %% %.2f s later\n", (double)slow_start,
           1 + 6 * acos(1 - 2 * 95.0 / 180) / M_PI, (double)when_s(0.9f));

    render(back_at_half, 16, other);
    wav("back_at_half", other, 16);
    float s_back = s_at[3 * RAINSTICK_HZ], second = rain_time(3, 16);
    printf("  back at 3 s with %.0f %% fallen: rain back %.2f s, the first rain %.2f s\n", (double)(100 * s_back),
           (double)second, (double)first);

    render(start_upside_down, 16, other);
    wav("start_upside_down", other, 16);
    float quiet = peak(other, 0, 5), back_full = rms(other, 6, 8);
    printf("  power-on upside down: peak %.4f until 5 s, back over: rms %.4f\n", (double)quiet, (double)back_full);

    render(wobble, 20, other);
    wav("wobble", other, 20);
    float wobble_peak = peak(other, 0, 20);
    render(playing, SECONDS, other);
    wav("playing", other, SECONDS);
    float playing_peak = peak(other, 0, SECONDS);
    printf("  wobble on the side (86-94 degrees): peak %.4f; %d s of playing tilt: peak %.4f\n",
           (double)wobble_peak, SECONDS, (double)playing_peak);

    printf("F2 (the grains):\n");
    check(t90 > 3.4f && t90 < 3.9f, "upside down, 90 % of a full face falls in about 3.6 s (4 s x 0.9)");
    check(end > 0 && end < 5.5f, "the rain ends: all grains on the pad face in about 5 s");
    check(tail > 0.4f && tail < 0.6f, "in the last 10 % the flow thins out (at 95 % about half the flow)");
    float steps[] = {92, 100, 88, 80};
    float at[4], t[4];
    for (int i = 0; i < 4; i++) {
        hold_deg = steps[i];
        render(i < 2 ? hold : back_to_hold, 40, other);
        at[i] = s_at[39 * RAINSTICK_HZ];
        t[i] = when_s(i < 2 ? 0.9f : 0.1f);
        printf("  held at %.0f degrees for 38 s: %.0f %% on the pad face, 90 %% ran %.1f s after the first grain\n",
               (double)steps[i], (double)(100 * at[i]), (double)t[i]);
    }
    check(at[0] == 0 && at[2] == 1, "between 85 and 95 degrees nothing runs");
    check(t[1] > 20 && t[1] < 25 && t[3] > 20 && t[3] < 25,
          "PRD 0024 F1: 5 degrees past 95 or below 85, 90 % runs in 20-25 s (a slow trickle)");
    check(wobble_peak == 0 && playing_peak == 0, "a wobble on the side and the playing tilt start no rain");

    printf("F3 (run back, power-on):\n");
    check(second / first > 0.45f && second / first < 0.7f, "back after half the rain: about half as long");
    check(quiet == 0, "power-on upside down: no rain");
    check(back_full > 0.5f * full, "power-on upside down, then back over: a full rain");

    printf("F4 (the voice):\n");
    hold_deg = 100;
    render(hold, 35, other);
    wav("hold_100", other, 35);
    float thin = db(rms(other, 3, 10), full);
    hold_deg = 135;
    render(hold, 25, other);
    wav("hold_135", other, 25);
    float mid = db(rms(other, 3, 10), full);
    printf("  held at 100 degrees: %.1f dB, at 135: %.1f dB against the full flow; largest bin over its third octave "
           "%.1f dB\n",
           (double)thin, (double)mid, (double)tone);
    check(thin < -13 && thin > -17 && mid < -6 && mid > -10,
          "PRD 0024 F2: fewer and softer grains at a slight tilt: 100 degrees 13-17 dB, 135 degrees 6-10 dB under");
    check(tone < 6, "no pitch: no bin 6 dB over the median of its third octave");
    check(start_jump <= full_jump, "the rain starts without a click");
    printf("  20 ms after the last grain: %.1f dB under the full peak\n", (double)db(dry, full_peak));
    check(db(dry, full_peak) < -40, "dry, like rice or chickpeas in wood: 20 ms after the last grain, 40 dB down");
    check(fabsf(out[last]) < 1e-3f * full_peak, "it rings out below -60 dB before it stops computing");

    printf("PRD 0024 (the tilt):\n");
    render(pour, 30, other);
    wav("pour", other, 30);
    float p1 = rms(other, 3, 7.5f), p2 = rms(other, 9.5f, 12.5f), p3 = rms(other, 14, 15), left_13 = 1 - s_at[13 * RAINSTICK_HZ];
    printf("  pour: 100 degrees %.1f dB, 130 %.1f dB, upside down %.1f dB against the full flow; %.0f %% left at 13 s\n",
           (double)db(p1, full), (double)db(p2, full), (double)db(p3, full), (double)(100 * left_13));
    check(left_13 > 0.2f && p1 < p2 && p2 < p3, "F4: the pour gets louder at each step, grains left for upside down");
    printf("  upside down: rms %.4f (PRD 0011: 0.0125), peak %.3f (0.26)\n", (double)full, (double)full_peak);
    check(fabsf(db(full, 0.0125f)) < 1 && fabsf(db(full_peak, 0.26f)) < 1,
          "F3: upside down as before PRD 0024, rms and peak within 1 dB");

    printf("F5 (level):\n");
    memset(out, 0, sizeof(float) * 4 * BAR);
    drums_init(RATE);
    bass_init(RATE);
    bass_key(50, handpan_steps(3)); /* Kurd */
    bass_pattern(3);
    drums_play(4, 90);
    for (int i = 0; i < 4 * BAR; i += BLOCK)
        drums_render(out + i, out + i, BLOCK);
    float band = rms(out, 0, 4.0f * BAR / RATE);
    handpan_init(RATE);
    memset(other, 0, sizeof(float) * 3 * RATE);
    handpan_strike(handpan_pad_of_note[0], 1, 0);
    for (int i = 0; i < 3 * RATE; i += BLOCK)
        handpan_render(other + i, BLOCK);
    float note = rms(other, 0, 0.5f);
    printf("  rain at full flow rms %.4f (peak %.3f); band (drums 4, bass 4) rms %.4f (peak %.3f): %.1f dB; hard note on "
           "the lowest tonefield, first 0.5 s, rms %.4f: %.1f dB\n",
           (double)full, (double)full_peak, (double)band, (double)peak(out, 0, 4.0f * BAR / RATE), (double)db(full, band),
           (double)note, (double)db(full, note));
    float band_peak = peak(out, 0, 4.0f * BAR / RATE);
    check(full_peak <= band_peak, "at full flow its peak at most the band's peak, far under the limiter");
    check(db(full, band) >= -15, "at full flow its rms at most 15 dB under the band, not lost in it");
    check(db(full, note) <= -3, "at least 3 dB below a hard handpan note (rms of its first 0.5 s)");

    render(fast_flip, 16, other); /* the level: the band, the flip at 1 s, a hard note at 3 s and 7 s */
    for (int i = 0; i < 4 * BAR; i++)
        other[i] += out[i];
    handpan_init(RATE);
    float *note_at[2] = {other + 3 * RATE, other + 7 * RATE};
    for (int k = 0; k < 2; k++) {
        handpan_strike(handpan_pad_of_note[0], 1, 0);
        for (int i = 0; i < 3 * RATE; i += BLOCK)
            handpan_render(note_at[k] + i, BLOCK);
    }
    wav("level", other, 16);

    printf(fail ? "FAIL\n" : "all checks passed\n");
    return fail;
}
