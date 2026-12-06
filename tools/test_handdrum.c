/* Checks the hand drum strokes of PRD 0018 (F4, F7) on the Mac: hand-made cases, then a replay of 45 s of recorded
 * touches of test 1j (tools/handdrum_data.h) against the strokes that probe_drum played. Exit code 1 when a check
 * fails.
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_handdrum.c firmware/handpan/handdrum.c \
 *   firmware/shared/touch.c -o build/host/test_handdrum */
#include <stdio.h>
#include <string.h>

#include "handdrum.h"
#include "handdrum_data.h"

#define A 8
static int fail;

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

/* A pad struck now: its sensors as touch.c keeps them. */
static void touch(int p, int inner, int o_prev, int o_next, int signal)
{
    touch_pads[p] = (struct touch_pad){.on = 1, .frames = 2, .first = (uint16_t)signal, .second = (uint16_t)signal,
                                       .inner = (uint16_t)inner, .o_prev = (uint16_t)o_prev, .o_next = (uint16_t)o_next};
}

static struct hd_action act[64];
static int nact;

static void frame(const int *pads, int n, uint32_t centre, uint32_t now)
{
    struct touch_event ev[TOUCH_EVENTS];
    for (int i = 0; i < n; i++)
        ev[i] = (struct touch_event){TOUCH_STRIKE, (uint8_t)pads[i], 0.5f, 0};
    nact += handdrum_frame(ev, n, centre, 0, now, act + nact);
}

static void tick(uint32_t from, uint32_t to)
{
    for (uint32_t t = from; t <= to; t++)
        nact += handdrum_tick(t, act + nact);
}

static void start(void)
{
    memset(touch_pads, 0, sizeof touch_pads);
    handdrum_reset();
    nact = 0;
}

static int played(int i, int type, int stroke, int muted)
{
    return nact > i && act[i].type == type && act[i].stroke == stroke && act[i].muted == muted;
}

static void cases(void)
{
    printf("hand-made strokes\n");
    start();
    touch(A, 0, 0, 0, 150);
    frame((int[]){A}, 1, 150, 1000);
    tick(1000, 1010);
    check(nact == 1 && played(0, HD_STRIKE, HAND_BASS, 0), "\"A\" alone: bass");

    start();
    touch(2, 10, 100, 100, 200);
    frame((int[]){2}, 1, 0, 1000);
    tick(1000, 1003);
    check(nact == 0, "nothing before the gather window ends (4 ms)");
    tick(1004, 1004);
    check(nact == 1 && played(0, HD_STRIKE, HAND_SLAP, 0), "a pad at the very rim: slap");
    check(act[0].strength > 0.55f && act[0].strength < 0.6f, "the slap's own scale: signal 200 is 0.58");

    start();
    touch(2, 200, 60, 60, 200);
    frame((int[]){2}, 1, 0, 1000);
    tick(1000, 1010);
    check(nact == 1 && played(0, HD_STRIKE, HAND_TONE, 0), "the middle of a pad: tone");

    start();
    for (int p = 1; p <= 3; p++)
        touch(p, 10, 100, 100, 200);
    frame((int[]){1, 2, 3}, 3, 0, 1000);
    tick(1000, 1010);
    check(nact == 1 && played(0, HD_STRIKE, HAND_TONE, 0), "3 fingers at the rim: tone (a slap has at most 2)");

    start();
    touch(1, 10, 100, 100, 200);
    touch(2, 200, 60, 60, 200);
    frame((int[]){1, 2}, 2, 0, 1000);
    tick(1000, 1010);
    check(nact == 1 && played(0, HD_STRIKE, HAND_TONE, 0), "one finger at the rim among others: tone");

    start();
    touch(4, 200, 60, 60, 200);
    frame((int[]){4}, 1, 60, 1000);
    tick(1000, 1010);
    check(nact == 1 && played(0, HD_STRIKE, HAND_BASS, 0), "a hand over the centre (signal 60) without \"A\": bass");

    start();
    touch(4, 200, 60, 60, 200);
    frame((int[]){4}, 1, 0, 1000);
    tick(1000, 1010);
    touch(A, 0, 0, 0, 150);
    frame((int[]){A}, 1, 150, 1012);
    check(nact == 3 && played(1, HD_CHOKE, HAND_TONE, 0) && played(2, HD_STRIKE, HAND_BASS, 0),
          "\"A\" 12 ms after a tone: the tone is choked, the bass plays");
    tick(1012, 1050);
    check(nact == 3, "the late \"A\" plays nothing more");

    start();
    touch(0, 200, 60, 60, 200);
    frame((int[]){0}, 1, 0, 1000);
    tick(1000, 1010);
    touch(4, 200, 60, 60, 200);
    frame((int[]){4}, 1, 0, 1015);
    tick(1015, 1025);
    check(nact == 2 && played(0, HD_STRIKE, HAND_TONE, 0) && played(1, HD_STRIKE, HAND_TONE, 0),
          "pads 1 and 5, 15 ms apart: two hands, two tones");

    start();
    touch(0, 200, 60, 60, 200);
    frame((int[]){0}, 1, 0, 1000);
    tick(1000, 1010);
    touch(1, 200, 60, 60, 200);
    frame((int[]){1}, 1, 0, 1015);
    tick(1015, 1025);
    check(nact == 1, "pad 2 15 ms after pad 1: the same hand, no second stroke");

    start();
    touch(0, 200, 60, 60, 200);
    frame((int[]){0}, 1, 0, 1000);
    tick(1000, 1010);
    touch(1, 200, 60, 60, 200);
    frame((int[]){1}, 1, 0, 1040);
    tick(1040, 1050);
    check(nact == 2, "pad 2 40 ms after pad 1: a new stroke");

    start();
    touch(5, 200, 60, 60, 200);
    touch_pads[5].damped = 1;
    touch(1, 200, 60, 60, 200);
    frame((int[]){1}, 1, 0, 1000);
    tick(1000, 1010);
    check(nact == 1 && played(0, HD_STRIKE, HAND_TONE, 1), "a hand resting on pad 6: muted");

    start();
    touch(A, 0, 0, 0, 150);
    touch_pads[A].damped = 1;
    touch(1, 200, 60, 60, 200);
    frame((int[]){1}, 1, 0, 1000);
    tick(1000, 1010);
    check(nact == 1 && played(0, HD_STRIKE, HAND_TONE, 0), "a hand resting on \"A\" does not mute (the menu)");
}

/* Each recorded touch strikes on its second frame (about 2 ms), lifts after its contact time, and a resting hand is
 * damped after 400 ms. At its lift, its stroke is compared with the one probe_drum played. */
static void replay(void)
{
    enum { N = sizeof recorded / sizeof recorded[0] };
    printf("replay: %d touches of test 1j\n", N);
    start();
    int same = 0, compared = 0, lifted[N] = {0};
    uint32_t end = 0;
    for (int i = 0; i < N; i++)
        end = recorded[i].ms + recorded[i].contact_ms + 2 > end ? recorded[i].ms + recorded[i].contact_ms + 2 : end;
    for (uint32_t t = 0; t <= end + HD_LANDING_MS; t++) {
        struct touch_event ev[TOUCH_EVENTS];
        int n = 0;
        uint32_t centre = 0, area = 0;
        for (int i = 0; i < N; i++) {
            int p = recorded[i].pad - 1;
            uint32_t up = recorded[i].ms + (recorded[i].contact_ms > 2 ? recorded[i].contact_ms : 3);
            if (t == recorded[i].ms + 2) {
                touch(p, recorded[i].inner, recorded[i].o_prev, recorded[i].o_next, 0);
                touch_pads[p].first = recorded[i].first;
                touch_pads[p].second = recorded[i].second;
                touch_pads[p].center = recorded[i].center;
                float lo = p == A ? 75 : 100, hi = p == A ? 170 : 310, v = recorded[i].first > recorded[i].second
                                                                                ? recorded[i].first
                                                                                : recorded[i].second;
                float s = (v - lo) / (hi - lo);
                if (n < TOUCH_EVENTS)
                    ev[n++] = (struct touch_event){TOUCH_STRIKE, (uint8_t)p, s > 1 ? 1 : s < 0 ? 0 : s, 0};
                centre = recorded[i].centre > centre ? recorded[i].centre : centre;
                area = recorded[i].area > area ? recorded[i].area : area;
            }
            if (recorded[i].damped && t == recorded[i].ms + 400 && t < up)
                touch_pads[p].damped = 1;
            if (t == up && !lifted[i]) {
                lifted[i] = 1;
                touch_pads[p].on = touch_pads[p].damped = 0;
                if (recorded[i].stroke != HD_NONE) {
                    compared++;
                    same += hd_pads[p].stroke == recorded[i].stroke;
                }
            }
        }
        if (n)
            nact = handdrum_frame(ev, n, centre, area, t, act);
        handdrum_tick(t, act);
    }
    printf("  %d of %d touches got the stroke that probe_drum played (%.1f %%)\n", same, compared,
           100.0 * same / compared);
    check(same == compared, "every one: a change of the rules shows here");
}

int main(void)
{
    cases();
    replay();
    printf(fail ? "FAILED\n" : "all checks passed\n");
    return fail;
}
