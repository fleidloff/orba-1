/* Looper PRD 0001 M1: the looper's logic on the host. The states of "A" (tap, double tap, hold, undo, clear, a
 * press taken back), the first take (the click, the start on the click of the first note, the length rule, the
 * growth), the quantization (no note twice in the pass it was recorded), the playback, the saved block, the chords
 * of the keys and the tilt. Looper PRD 0002 M1: the menus (open, pick, close with "A" and after 4 s), a note's sound,
 * the groove rules (on an empty loop, on a playing loop, in the first take, off, undo, clear, the fill) and the load
 * of a version 1 block. Looper PRD 0003 M1: the switch of patterns in each state, its cancel, an empty pattern, the
 * settings of a pattern, undo and clear in one pattern, the bank limit, pack and unpack, the saved bank, an old
 * block as pattern 1. Looper PRD 0004 M1: a knock recorded as drum 8 (the coin) or 9 (the jump) in a take and an
 * overdub, undone with its layer, saved and loaded; the knock shapes of tools/test_bump.c on all 3 axes through
 * keys_tilt. Looper PRD 0005 M1: a held keys chord follows the tilt (the notes that end and start), recorded in a
 * take and an overdub (steps, lengths, undo), a sweep through the 8 directions. Looper PRD 0006 M1: undo and clear
 * at the release after 1,200 ms, not before. Looper PRD 0007 M1: patterns 5-8 are lofi (their grooves, the late
 * snare, the drunk table), 80 BPM for an empty lofi pattern after an 8-bit one, the swing of recorded notes, the open
 * voicing and the swap of flat and right, a held lofi chord, the saved bank. Looper PRD 0010: the lofi root on its step. Looper PRD 0008 M1: a hold clears the
 * picked instrument (all layers, a layer with no notes, drums with the groove, a stopped loop, the last one, an
 * overdub, a first take); a free groove (no length, the take, stop and start, a new groove, off, save and load, a
 * switch from and to it). Looper PRD 0011 M1: lofi voice leading (a progression, a triad after a 7th chord, pad 8,
 * the tonic after a reset, another scale or root, a held chord that tilts, the window for every chord after every
 * chord). Looper PRD 0012 M1: "A" counts only alone (a pad struck less than 60 ms before or after it cancels it, a
 * held pad does not, a cancelled "A" neither stops nor clears, a take closed late by the wait keeps its length).
 * Looper PRD 0014 M2: the press of a held lead note in the loop (one entry a 16th, a step down, played back at its
 * 16th after its note, not twice in the pass it was recorded, cleared with its instrument, saved as version 4 only
 * with a press).
 * Exit code 1 when a check fails.
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/looper -Ifirmware/shared tools/test_looper.c firmware/looper/looper.c \
 *   firmware/looper/grooves.c firmware/looper/menu.c firmware/looper/keys.c firmware/looper/chromatic.c firmware/shared/modal.c \
 *   -o build/host/test_looper -lm */
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grooves.h"
#include "keys.h"
#include "looper.h"
#include "menu.h"

#define BPM 120.0f /* a 16th is 125 ms, a beat 500 ms */
#define STEP 125u
#define BEAT 500u
#define UNDO_HOLD (LOOPER_UNDO_MS + 100u) /* a hold that clears the picked instrument */

struct looper_bank bank;
static int fail;
static int picked = INST_BASS, played = INST_BASS; /* the instrument picked in the menu, and the one note() plays */
static uint32_t now;
static int ons[128], hits[DRUMS], offs, clicks, starts, undos, clears, alloff, last_sound, switches;
static int presses, press_step[8], press_pitch;
static uint32_t press_at[8];
static uint32_t first_click, first_on, first_hit, switch_at, on_at[128], hit_at[DRUMS];

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

static void count_reset(void)
{
    memset(ons, 0, sizeof ons);
    memset(hits, 0, sizeof hits);
    offs = clicks = starts = undos = clears = alloff = switches = presses = 0;
    first_click = first_on = first_hit = switch_at = 0;
    memset(hit_at, 0, sizeof hit_at);
}

/* Runs the main loop every ms up to t. */
static void run_to(uint32_t t)
{
    for (; now <= t; now++) {
        struct lev ev[64];
        int n = looper_tick(now, ev, 64);
        for (int i = 0; i < n; i++) {
            switch (ev[i].type) {
            case LEV_ON:
                if (ev[i].inst == INST_DRUMS) {
                    hits[ev[i].pitch < DRUMS ? ev[i].pitch : 0]++;
                    if (ev[i].pitch < DRUMS && !hit_at[ev[i].pitch])
                        hit_at[ev[i].pitch] = now;
                    if (!first_hit)
                        first_hit = now;
                    break;
                }
                ons[ev[i].pitch]++;
                on_at[ev[i].pitch] = now;
                last_sound = ev[i].sound;
                if (!first_on)
                    first_on = now;
                break;
            case LEV_OFF:
                offs++;
                break;
            case LEV_CLICK:
                clicks++;
                if (!first_click)
                    first_click = now;
                break;
            case LEV_START:
                starts++;
                break;
            case LEV_UNDO:
                undos++;
                break;
            case LEV_CLEAR:
                clears++;
                break;
            case LEV_SWITCH:
                switches++;
                switch_at = now;
                break;
            case LEV_PRESS:
                if (presses < 8) {
                    press_step[presses] = (int8_t)ev[i].vel;
                    press_at[presses] = now;
                }
                press_pitch = ev[i].pitch;
                presses++;
                break;
            default:
                alloff++;
            }
        }
    }
}

static void tap(uint32_t t, uint32_t ms)
{
    run_to(t);
    looper_a_down(t, t);
    run_to(t + ms);
    looper_a_up(t + ms, 0, picked);
    run_to(t + ms + 1);
}

static void hold(uint32_t t, uint32_t ms, int menu)
{
    run_to(t);
    looper_a_down(t, t);
    run_to(t + ms);
    looper_a_up(t + ms, menu, picked);
    run_to(t + ms + 1);
}

static int note(uint32_t t, int pitch)
{
    run_to(t);
    return looper_on(played, 0, pitch, 100, 3, t);
}

static void note_len(uint32_t t, int pitch, uint32_t ms)
{
    int i = note(t, pitch);
    run_to(t + ms);
    looper_off(i, t + ms);
}

static void lengths(void)
{
    printf("the loop length (beats counted -> beats)\n");
    static const int in[] = {1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 15, 16, 48, 51, 60, 63, 64, 80};
    static const int want[] = {4, 4, 3, 4, 8, 6, 8, 9, 12, 12, 12, 16, 15, 16, 48, 52, 60, 64, 64, 64};
    int ok = 1;
    for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++)
        if (looper_beats(in[i]) != want[i]) {
            printf("    %d -> %d, want %d\n", in[i], looper_beats(in[i]), want[i]);
            ok = 0;
        }
    check(ok, "a whole number of 3/4 bars stays, the rest grows to a whole 4/4 bar, at most 16 bars");
}

/* Arms at 1000, the first note 30 ms before beat 2, 8 beats played, closed 50 ms late. */
static void first_take(void)
{
    printf("the first take\n");
    looper_init(BPM);
    now = 0;
    count_reset();
    tap(1000, 100);
    check(lp.state == LOOP_FIRST && lp.confirmed, "a tap on an empty loop records the first take");
    run_to(1900);
    check(first_click == 1500, "the click: on each beat from the tap, the first after the release");
    note(2000 - 30, 40);
    check(lp.started && fabsf(looper_pos(2000)) < 0.01f, "a note 30 ms early starts the loop on the next click");
    note(2000 + 34 * STEP / 10, 41); /* 3.4 steps: step 3 */
    note(2000 + 36 * STEP / 10, 42); /* 3.6 steps: step 4 */
    check(lp.d.notes[1].step == 3 && lp.d.notes[2].step == 4, "notes on the nearest 16th");
    note(2000 + 31 * STEP + 100, 43); /* 31.8 steps: rounds to step 32 = step 0 of the next pass */
    count_reset();
    tap(2000 + 8 * BEAT + 50, 80);
    check(lp.state == LOOP_PLAY && lp.d.length == 32, "a tap a little late closes 8 beats (2 bars of 4/4)");
    int clicks_before = clicks;
    run_to(2000 + 16 * BEAT - 10);
    check(ons[40] == 1 && ons[41] == 1 && ons[42] == 1, "the second pass plays each note once");
    check(ons[43] == 0, "the last note, rounded to step 0, sounded live: not again at once");
    check(starts == 1 && clicks == clicks_before, "one loop start, no click after the first take");
    count_reset();
    run_to(2000 + 24 * BEAT - 10);
    check(ons[40] == 1 && ons[41] == 1 && ons[42] == 1 && ons[43] == 1, "the third pass plays all 4 notes");
}

/* A take of 5 beats grows to 8; recording goes on to the end of the loop. */
static void growth(void)
{
    printf("a take grows to whole bars\n");
    looper_init(BPM);
    now = 0;
    count_reset();
    tap(1000, 100);
    note(1000, 50);
    tap(1000 + 6 * BEAT + 200, 100); /* in beat 7 */
    check(lp.d.length == 32 && lp.state == LOOP_OVERDUB && lp.extend, "7 beats grow to 8, recording goes on");
    note(1000 + 7 * BEAT, 51);
    count_reset();
    run_to(1000 + 8 * BEAT - 10);
    check(ons[50] == 0 && ons[51] == 0, "no playback before the end of the first pass");
    run_to(1000 + 8 * BEAT + 10);
    check(lp.state == LOOP_PLAY && ons[50] == 1, "the loop plays from its start");
    run_to(1000 + 16 * BEAT - 10);
    check(ons[51] == 1, "the note played in the added beats is part of the loop");
}

/* A loop of 2 bars, then overdubs. */
static void base_loop(void)
{
    looper_init(BPM);
    now = 0;
    count_reset();
    tap(1000, 100);
    note_len(1000, 60, 200);
    tap(1000 + 8 * BEAT, 100);
}

static void overdubs(void)
{
    printf("overdub, skip, undo, stop, clear\n");
    base_loop();
    uint32_t t = 1000 + 8 * BEAT + 2 * BEAT; /* pass 2, step 8 */
    tap(t, 100);
    check(lp.state == LOOP_OVERDUB && lp.d.layers == 2, "a tap while it plays: overdub, a new layer");
    count_reset();
    note(1000 + 8 * BEAT + 106 * STEP / 10, 61); /* 10.6 steps: step 11, ahead of the playback */
    run_to(1000 + 16 * BEAT - 10);
    check(ons[61] == 0, "a note rounded ahead is not played again in its own pass");
    run_to(1000 + 24 * BEAT - 10);
    check(ons[61] == 1, "it plays in the next pass");
    tap(1000 + 24 * BEAT + 100, 100);
    check(lp.state == LOOP_PLAY && lp.d.layers == 2, "a tap while overdubbing: play, the layer stays");

    uint32_t s = 1000 + 26 * BEAT;
    tap(s, 100); /* overdub */
    run_to(s + 150);
    looper_a_down(s + 150, s + 150); /* the second tap: stop */
    check(lp.state == LOOP_STOP && lp.d.layers == 2, "a double tap stops; the empty overdub is gone");
    run_to(s + 250);
    looper_a_up(s + 250, 0, picked);
    count_reset();
    tap(s + 2000, 120);
    check(lp.state == LOOP_PLAY, "a tap on a stopped loop plays it");
    run_to(s + 2000 + 120 + 5);
    check(starts == 1 && first_on - (s + 2120) <= 1, "it starts from its beginning at the release");

    uint32_t u = s + 3000;
    hold(u, 600, 0);
    check(lp.state == LOOP_PLAY && lp.d.layers == 2, "a hold released before 1,200 ms does nothing");
    hold(u + 2000, UNDO_HOLD, 1);
    check(lp.d.layers == 2 && undos == 0, "a hold with a menu pad does nothing to the loop");
    picked = INST_LEAD;
    hold(u + 4000, UNDO_HOLD, 0);
    check(lp.state == LOOP_PLAY && lp.d.layers == 2 && undos == 0, "a clear of an instrument with no notes: nothing");
    picked = INST_BASS;

    uint32_t c = u + 6000;
    tap(c, 100);
    looper_a_down(c + 250, c + 250);
    run_to(c + 250 + 500);
    looper_a_up(c + 250 + 500, 0, picked);
    check(lp.state == LOOP_STOP && lp.d.layers == 2, "double tap, the second held 500 ms: stop");
    tap(c + 2000, 100);
    looper_a_down(c + 2200, c + 2200);
    run_to(c + 2200 + UNDO_HOLD);
    looper_a_up(c + 2200 + UNDO_HOLD, 0, picked);
    run_to(c + 2200 + UNDO_HOLD + 2);
    check(lp.state == LOOP_EMPTY && clears == 1, "double tap, the second held 1,300 ms: the loop is cleared");
}

static void take_back(void)
{
    printf("a press that turns into a hold is taken back\n");
    base_loop();
    uint32_t t = 1000 + 9 * BEAT;
    run_to(t);
    looper_a_down(t, t);
    check(lp.state == LOOP_OVERDUB && lp.d.layers == 2, "the press starts an overdub at once");
    run_to(t + 450);
    check(lp.state == LOOP_PLAY && lp.d.layers == 1, "at 400 ms it is taken back");
    looper_a_up(t + 500, 1, picked);
    check(lp.state == LOOP_PLAY && lp.d.layers == 1, "the menu hold leaves the loop as it was");

    looper_init(BPM);
    now = 0;
    hold(1000, 500, 1);
    check(lp.state == LOOP_EMPTY, "a menu hold on an empty loop records nothing");

    base_loop();
    uint32_t o = 1000 + 9 * BEAT;
    tap(o, 100); /* overdub */
    note(o + 500, 70);
    run_to(o + 1000);
    looper_a_down(o + 1000, o + 1000);
    note(o + 1050, 71); /* between the press and the release of the tap that ends the overdub */
    run_to(o + 1100);
    looper_a_up(o + 1100, 0, picked);
    check(lp.state == LOOP_PLAY && lp.d.count == 2 && lp.d.notes[1].pitch == 70,
          "the tap that ends an overdub counts from its press");

    base_loop();
    uint32_t h = 1000 + 9 * BEAT;
    tap(h, 100);
    played = picked = INST_KEYS;
    note(h + 300, 72);
    count_reset();
    hold(h + 1000, UNDO_HOLD, 0);
    check(lp.state == LOOP_OVERDUB && lp.d.layers == 2 && lp.d.count == 1 && undos == 1 && alloff > 0,
          "a clear of keys while overdubbing: the keys go, the overdub goes on (PRD 0008)");
    played = picked = INST_BASS;
    tap(h + 3000, 100);
    check(lp.state == LOOP_PLAY && lp.d.layers == 1, "it ends with no notes: its layer goes");

    looper_init(BPM);
    now = 0;
    tap(1000, 100);
    note(1500, 73);
    hold(2000, UNDO_HOLD, 0);
    check(lp.state == LOOP_EMPTY, "a clear in the first take: the take goes, empty");

    looper_init(BPM);
    now = 0;
    tap(1000, 100);
    tap(3000, 100);
    check(lp.state == LOOP_EMPTY, "no note in the first take: empty again");
}

static void limits(void)
{
    printf("limits, tempo, save\n");
    looper_init(BPM);
    now = 0;
    tap(1000, 100);
    note(1000, 80);
    run_to(1000 + 64 * BEAT + 10);
    check(lp.d.length == 256 && lp.state != LOOP_FIRST, "the first take closes itself at 16 bars of 4/4");

    base_loop();
    uint32_t t = 1000 + 10 * BEAT + 30;
    run_to(t);
    float before = looper_pos(t);
    looper_tempo(90.0f, t);
    check(fabsf(looper_pos(t) - before) < 0.001f && fabsf(looper_pos(t + 1000) - before - 6.0f) < 0.01f,
          "a new tempo keeps the position and changes the speed");

    base_loop();
    tap(1000 + 9 * BEAT, 100);
    note_len(1000 + 10 * BEAT, 62, 300);
    tap(1000 + 12 * BEAT, 100);
    lp.d.format = LOOPER_FORMAT;
    uint32_t size = looper_size();
    struct looper_data copy = lp.d;
    looper_init(BPM);
    lp.d = copy;
    check(looper_load(size) && lp.state == LOOP_STOP && lp.d.count == 2 && lp.d.layers == 2,
          "a saved loop loads, stopped");
    lp.d = copy;
    check(!looper_load(size - 8), "a wrong size does not load");
    lp.d = copy;
    lp.d.notes[1].step = 40;
    check(!looper_load(size) && lp.state == LOOP_EMPTY, "a note past the end does not load");
}

static int same_set(const int *a, int n, const int *b, int m)
{
    if (n != m)
        return 0;
    for (int i = 0; i < n; i++) {
        int found = 0;
        for (int j = 0; j < m; j++)
            found |= a[i] == b[j];
        if (!found)
            return 0;
    }
    return 1;
}

static int chord_is(int scale, int d, int dir, const int *want, int m)
{
    int out[KEYS_MAX], n = keys_chord(scale, d, dir, 50, 0, out);
    if (!same_set(out, n, want, m)) {
        printf("    scale %d step %d tilt %d:", scale, d, dir);
        for (int i = 0; i < n; i++)
            printf(" %d", out[i]);
        printf("\n");
        return 0;
    }
    return 1;
}

static void chords(void)
{
    printf("the keys\n");
    int ok = chord_is(1, 0, 0, (int[]){50, 54, 57}, 3) && chord_is(1, 1, 0, (int[]){52, 55, 59}, 3) &&
             chord_is(1, 6, 0, (int[]){61, 64, 67}, 3) && chord_is(1, 7, 0, (int[]){62, 66, 57}, 3);
    check(ok, "D Ionian: D, Em, C#dim, the octave inverted");
    ok = chord_is(6, 0, 0, (int[]){50, 53, 57}, 3) && chord_is(6, 1, 0, (int[]){52, 55, 58}, 3) &&
         chord_is(6, 2, 0, (int[]){53, 57, 61}, 3) && chord_is(6, 4, 0, (int[]){57, 61, 64}, 3);
    check(ok, "D harmonic minor: Dm, Edim, Faug, A");
    ok = chord_is(1, 0, TILT_AWAY, (int[]){50, 53, 57}, 3) &&
         chord_is(1, 0, TILT_AWAY_RIGHT, (int[]){50, 54, 57, 60}, 4) &&
         chord_is(1, 0, TILT_RIGHT, (int[]){50, 54, 57, 61}, 4) &&
         chord_is(1, 0, TILT_TOWARD_RIGHT, (int[]){50, 54, 61, 64}, 4) &&
         chord_is(1, 0, TILT_TOWARD, (int[]){50, 55, 57}, 3) &&
         chord_is(1, 0, TILT_TOWARD_LEFT, (int[]){50, 54, 57, 59}, 4) &&
         chord_is(1, 0, TILT_LEFT, (int[]){50, 53, 56}, 3) && chord_is(1, 0, TILT_AWAY_LEFT, (int[]){50, 54, 58}, 3);
    check(ok, "D major and the 8 tilts: Dm D7 Dmaj7 Dmaj9 Dsus4 D6 Ddim Daug");
    ok = chord_is(1, 1, TILT_AWAY, (int[]){52, 56, 59}, 3) && chord_is(1, 1, TILT_RIGHT, (int[]){52, 55, 59, 62}, 4) &&
         chord_is(1, 1, TILT_TOWARD_RIGHT, (int[]){52, 55, 62, 66}, 4) &&
         chord_is(1, 1, TILT_TOWARD_LEFT, (int[]){52, 54, 59}, 3) &&
         chord_is(1, 1, TILT_LEFT, (int[]){52, 55, 58}, 3) && chord_is(1, 6, TILT_LEFT, (int[]){61, 64, 56}, 3);
    check(ok, "E minor: E Em7 Em9 Esus2 Edim; C#dim to the left: C#m");
    int inside = 1;
    for (int s = 0; s < 7; s++)
        for (int d = 0; d < 8; d++)
            for (int t = 0; t <= TILT_AWAY_LEFT; t++) {
                int out[KEYS_MAX], n = keys_chord(s, d, t, 50, 0, out);
                for (int i = 0; i < n; i++)
                    inside &= out[i] >= 50 && out[i] <= 67;
                for (int i = 0; i < n; i++)
                    for (int j = i + 1; j < n; j++)
                        inside &= out[i] != out[j];
            }
    check(inside, "every chord within an octave and a half above the root, no note twice");
    check(keys_step(KEYS_CHROMATIC, 2, 0) == 4 && keys_step(KEYS_CHROMATIC, 2, 1) == 3 &&
              keys_step(KEYS_IONIAN, 7, 0) == 12 && keys_step(0, 3, 0) == 6,
          "chromatic: the inner zone a semitone lower; step 8 the octave; Lydian #4");
    check(keys_degree_of_pad[3] == 0 && keys_degree_of_pad[4] == 1 && keys_degree_of_pad[2] == 2 &&
              keys_degree_of_pad[7] == 7,
          "the zig-zag: pad 4 the root, then 5, 3, ..., pad 8 the octave");
}

static void feed(struct tilt *t, float away_deg, float right_deg, int samples)
{
    float a = away_deg * 3.14159265f / 180, r = right_deg * 3.14159265f / 180;
    float g[3] = {sinf(a), -sinf(r), cosf(a) * cosf(r)};
    for (int i = 0; i < samples; i++)
        keys_tilt(t, g);
}

static void tilts(void)
{
    printf("the tilt\n");
    struct tilt t = {0};
    feed(&t, 0, 0, 400);
    check(t.dir == TILT_FLAT && t.octave == 0, "flat");
    feed(&t, 30, 0, 400);
    check(t.dir == TILT_AWAY && t.octave == -1, "30 degrees away: up on the joystick, an octave down");
    feed(&t, 22, 0, 400);
    check(t.dir == TILT_AWAY, "22 degrees: it holds");
    feed(&t, 15, 0, 400);
    check(t.dir == TILT_FLAT, "15 degrees: flat again");
    feed(&t, 0, 30, 400);
    check(t.dir == TILT_RIGHT, "30 degrees right");
    feed(&t, 21, 21, 400);
    check(t.dir == TILT_AWAY_RIGHT, "away and right");
    feed(&t, -30, 0, 400);
    check(t.dir == TILT_TOWARD && t.octave == 1, "30 degrees toward: down on the joystick, an octave up");
    feed(&t, 0, -30, 400);
    check(t.dir == TILT_LEFT, "30 degrees left");
}

static void menus(void)
{
    printf("the menus (PRD 0002)\n");
    menu_init();
    looper_init(BPM);
    now = 0;
    menu_tap(MENU_BASS, 1000);
    check(menu.open == MENU_BASS && menu.inst == INST_BASS, "A held + pad 2: the bass menu opens, bass is picked");
    check(menu_tap(3, 1500) && menu.sound[INST_BASS] == 3 && menu.open == MENU_BASS,
          "pad 4 picks sound 4 and plays it; the menu stays");
    check(menu_a() && menu.open < 0 && !menu_a(), "a tap on A closes it, and only that tap");
    check(lp.state == LOOP_EMPTY, "the loop did not change");
    menu_tap(MENU_KEYS, 2000);
    menu_tick(1, 5000);
    check(menu.open == MENU_KEYS, "a finger on a pad keeps it open");
    menu_tick(0, 8000);
    check(menu.open == MENU_KEYS, "under 4 s without a touch it stays");
    menu_tick(0, 9001);
    check(menu.open < 0, "4 s without a touch close it");
    menu_tap(MENU_SCALE, 10000);
    menu_tap(6, 10100);
    check(menu.scale == 6 && menu.inst == INST_KEYS, "the scale menu as before; the instrument stays");
    menu_a();
    menu_tap(MENU_DRUMS, 11000);
    check(menu.open == MENU_DRUMS && menu.inst == INST_DRUMS, "pad 1: the drum menu");
    check(!menu_tap(2, 11100) && lp.d.groove == 3 && lp.state == LOOP_PLAY, "pad 3 picks groove 3, it plays");
    check(looper_groove_shown() == 3, "the menu shows it");
    menu_a();
    menu_tap(MENU_PATTERN, 12000);
    check(menu.open == MENU_PATTERN, "pad 8: the pattern menu (PRD 0003)");
    menu_tap(2, 12100);
    check(lp.pattern == 0 && lp.next == 2, "pad 3 picks pattern 3; it waits for the end of the one that plays");
    menu_tap(0, 12200);
    check(lp.next == -1, "the current one cancels it");
}

static void sounds(void)
{
    printf("a note keeps its sound (PRD 0002)\n");
    looper_init(BPM);
    now = 0;
    count_reset();
    tap(1000, 100);
    run_to(1000);
    int i = looper_on(INST_BASS, 4, 45, 100, 3, 1000);
    run_to(1200);
    looper_off(i, 1200);
    looper_on(INST_KEYS, 7, 62, 100, 3, 1500);
    tap(1000 + 8 * BEAT, 100);
    check(lp.d.notes[0].inst == (INST_BASS | 4 << 2) && lp.d.notes[1].inst == (INST_KEYS | 7 << 2),
          "the sound is in the note's inst (instrument | sound << 2)");
    run_to(1000 + 16 * BEAT - 10);
    count_reset();
    run_to(1000 + 24 * BEAT - 10);
    check(ons[45] == 1 && ons[62] == 1 && last_sound == 7, "each plays back with its own sound");
}

/* Groove 1 (rock): kick on 16ths 0, 8 and 10, snare on 4 and 12. */
static void grooves_(void)
{
    printf("the grooves (PRD 0002)\n");
    int ok = 1;
    for (int g = 0; g < GROOVES; g++) {
        for (int d = 0; d < 8; d++)
            ok &= !grooves[g].line[d] || (int)strlen(grooves[g].line[d]) == grooves[g].steps;
        ok &= strlen(grooves[g].fill) == 4 && grooves[g].steps % grooves[g].bar == 0;
    }
    check(ok, "every line has a character a 16th, every fill 4");

    looper_init(BPM);
    now = 0;
    count_reset();
    run_to(999);
    looper_groove(1, 1000);
    run_to(1000 + 4 * BEAT - 10);
    check(lp.state == LOOP_PLAY && first_hit == 1000 && hits[0] == 3 && hits[1] == 2,
          "on an empty loop: it plays at once, from beat 1");

    base_loop(); /* 2 bars, playing from 5000 */
    uint32_t p2 = 1000 + 8 * BEAT;
    count_reset();
    run_to(p2 + BEAT + STEP);
    looper_groove(4, now);
    run_to(p2 + 4 * BEAT - 10);
    check(hits[0] == 0, "on a playing loop: nothing before the next bar");
    run_to(p2 + 4 * BEAT + 10);
    check(lp.d.groove == 4 && hits[0] == 1 && first_hit == p2 + 4 * BEAT, "it starts on beat 1 of the bar");
    count_reset();
    run_to(p2 + 8 * BEAT - 10);
    check(hits[4] + hits[5] >= 2, "the fill on the last count of the loop (toms)");
    count_reset();
    run_to(p2 + 8 * BEAT + 10);
    check(hits[7] == 1, "the crash on beat 1 after the fill");
    count_reset();
    run_to(p2 + 8 * BEAT + 4 * BEAT - 10);
    check(hits[0] == 1 && hits[1] == 1, "the 2-bar groove starts again with the loop: its first bar");
    hold(p2 + 13 * BEAT, UNDO_HOLD, 0);
    check(lp.state == LOOP_PLAY && lp.d.groove == 4 && lp.d.layers == 0 && lp.d.length == 32,
          "a clear of the bass, the last instrument with notes: the groove and the length stay (PRD 0008)");
    tap(p2 + 16 * BEAT, 100);
    looper_a_down(p2 + 16 * BEAT + 250, p2 + 16 * BEAT + 250);
    run_to(p2 + 16 * BEAT + 250 + UNDO_HOLD);
    looper_a_up(p2 + 16 * BEAT + 250 + UNDO_HOLD, 0, picked);
    check(lp.state == LOOP_EMPTY && !lp.d.groove, "clear turns it off");

    looper_init(BPM); /* a loop of 1 bar fills every 4th pass: a take of 1 bar over the groove, from 3000 */
    now = 0;
    tap(1000, 100);
    looper_groove(1, 1100);
    note_len(3000, 50, 100);
    tap(5000, 100);
    int fills = 0, crashes = 0;
    for (int pass = 0; pass < 8; pass++) {
        count_reset();
        run_to(5000 + (uint32_t)pass * 4 * BEAT + 4 * BEAT - 10);
        fills += hits[5] > 0; /* the high tom of the rock fill */
        crashes += hits[7] > 0;
    }
    check(fills == 2 && crashes == 1, "a loop of 1 bar: a fill every 4th pass");

    looper_init(BPM); /* in the first take, the groove in place of the click */
    now = 0;
    count_reset();
    tap(1000, 100);
    run_to(1000 + 2 * BEAT + 3 * STEP);
    looper_groove(3, now);
    run_to(1000 + 6 * BEAT);
    check(lp.d.groove == 3 && hits[0] > 0 && clicks == 2, "in the first take: the groove plays at once, no click");
    note(1000 + 13 * BEAT + 10, 52); /* beat 2 of the groove's second bar, its third pass */
    check(lp.started && fabsf(looper_pos(now) - 20) < 0.1f, "the first note: the loop starts on the groove's start");
    tap(1000 + 8 * BEAT + 16 * BEAT, 100);
    check(lp.d.length == 64 && lp.d.groove == 3, "the take sets the length (4 bars), the groove stays");
}

static void version1(void)
{
    printf("a block of PRD 0001 (PRD 0002)\n");
    base_loop();
    tap(1000 + 9 * BEAT, 100);
    note_len(1000 + 10 * BEAT, 62, 300);
    tap(1000 + 12 * BEAT, 100);
    lp.d.format = LOOPER_FORMAT_1;
    lp.d.groove = 7; /* the spare word of version 1 */
    uint32_t size = looper_size();
    struct looper_data copy = lp.d;
    looper_init(BPM);
    lp.d = copy;
    check(looper_load(size) && lp.state == LOOP_STOP && lp.d.count == 2 && lp.d.groove == 0 &&
              lp.d.notes[1].inst >> 2 == 0,
          "version 1 loads: sound 1, no groove");
    lp.d = copy;
    lp.d.format = LOOPER_FORMAT;
    lp.d.layers = 0;
    lp.d.groove = 2;
    lp.d.count = 0;
    check(looper_load(looper_size()) && lp.state == LOOP_STOP, "version 2: a loop of only a groove loads");
}

/* Records a loop of the given beats in the current (empty) pattern from t: a note on each beat. */
static void record(uint32_t t, int beats, int pitch, float bpm)
{
    looper_tempo(bpm, t);
    uint32_t beat = (uint32_t)(60000.0f / bpm);
    tap(t, 100);
    for (int b = 0; b < beats; b++)
        note_len(t + (uint32_t)b * beat, pitch, 100);
    tap(t + (uint32_t)beats * beat, 100);
}

static void patterns(void)
{
    printf("8 patterns (PRD 0003)\n");
    base_loop(); /* pattern 1: 2 bars from 1000, playing from 5000, the second pass */
    lp.scale = 1;
    lp.root = 0;
    uint32_t end = 1000 + 16 * BEAT;
    run_to(end - 1500);
    looper_pattern(1, now);
    check(lp.next == 1 && lp.pattern == 0, "a switch from a pattern that plays waits");
    count_reset();
    run_to(end + 5);
    check(switches == 1 && switch_at == end && lp.pattern == 1 && lp.state == LOOP_EMPTY && alloff,
          "at its end: pattern 2, empty, the music stops");
    check(fabsf(lp.bpm - BPM) < 0.01f && lp.scale == 1, "an empty pattern keeps the tempo and the scale in use");
    lp.scale = 4;
    lp.root = 7;
    uint32_t t = end + 1000;
    record(t, 4, 70, 100.0f); /* a bar at 100 BPM: 2400 ms */
    check(lp.state == LOOP_PLAY && lp.d.length == 16 && lp.d.count == 4, "its first take, as on an empty loop");
    uint32_t p2 = t + 2400; /* pass 2 of pattern 2 */
    run_to(p2 + 600);
    looper_pattern(0, now);
    count_reset();
    run_to(p2 + 2400 + 2);
    check(switches == 1 && switch_at == p2 + 2400 && lp.pattern == 0 && lp.state == LOOP_PLAY,
          "back to pattern 1 at the end of pattern 2, playing");
    check(fabsf(lp.bpm - BPM) < 0.01f && lp.scale == 1 && lp.root == 0, "with its own tempo, scale and root");
    check(starts == 1 && ons[60] == 1 && on_at[60] == switch_at, "from its beat 1, with no gap");
    check(bank.p[1].count == 4 && bank.p[1].bpm10 == 1000 && bank.p[1].scale == 4 && bank.p[1].root == 7,
          "pattern 2 kept its notes, tempo, scale and root in the bank");

    uint32_t q = switch_at; /* pattern 1 plays from q, 4000 ms a pass */
    run_to(q + 1000);
    looper_pattern(1, now);
    run_to(q + 1500);
    looper_pattern(2, now);
    check(lp.next == 2, "another pattern replaces a waiting switch");
    looper_pattern(0, now);
    count_reset();
    run_to(q + 4000 + 10);
    check(switches == 0 && lp.pattern == 0 && ons[60] == 1, "the current one cancels it: pattern 1 goes on");

    q += 4000;
    tap(q + 500, 100); /* overdub */
    note_len(q + 1000, 61, 200);
    int held = note(q + 3800, 62); /* a finger still down at the switch */
    looper_pattern(1, now);
    count_reset();
    run_to(q + 4000 + 10);
    check(switches == 1 && lp.pattern == 1 && bank.p[0].layers == 2 && bank.p[0].count == 3,
          "a switch while overdubbing: at the end, the overdub stays");
    check(bank.notes[2].len > 0, "a note held at the switch ends there");
    looper_off(held, now);
    check(lp.d.notes[held].len == 1, "its lift does not change a note of the new pattern");

    hold(now + 500, UNDO_HOLD, 0); /* a clear of the bass in pattern 2 */
    check(lp.d.layers == 0 && lp.state == LOOP_EMPTY && bank.p[0].layers == 2,
          "a clear of the bass changes the current pattern only");
    looper_pattern(0, now);
    run_to(now + 2);
    check(lp.pattern == 0 && lp.state == LOOP_STOP && switches == 2, "from an empty pattern: at once, stopped");
    check(!looper_pattern_used(1) && looper_pattern_used(0), "pattern 2 is empty again (dark in the menu)");
    looper_pattern(3, now);
    run_to(now + 2);
    check(lp.pattern == 3 && lp.state == LOOP_EMPTY, "from a stopped pattern: at once");

    uint32_t f = now + 1000; /* a first take, and a switch picked in it */
    tap(f, 100);
    note_len(f + 500, 64, 100);
    looper_pattern(0, f + 600);
    count_reset();
    tap(f + 8 * BEAT - 30, 100); /* closes 2 bars (from f + 500): recording goes on to the end */
    uint32_t s0 = f + 500;
    run_to(s0 + 8 * BEAT + 10);
    check(switches == 0 && lp.pattern == 3, "in the first take: no switch at its end");
    run_to(s0 + 16 * BEAT + 10);
    check(switches == 1 && switch_at == s0 + 16 * BEAT && lp.pattern == 0 && ons[64] == 1,
          "the new loop plays once, then the switch");

    uint32_t c = now + 500; /* clear pattern 1 */
    tap(c, 100);
    looper_a_down(c + 250, c + 250);
    run_to(c + 250 + UNDO_HOLD);
    looper_a_up(c + 250 + UNDO_HOLD, 0, picked);
    run_to(c + 252 + UNDO_HOLD);
    check(lp.state == LOOP_EMPTY && bank.p[3].count == 1, "clear empties the current pattern only");
}

static void bank_limit(void)
{
    printf("the bank (PRD 0003)\n");
    looper_init(BPM);
    now = 0;
    int ok = 1;
    for (int k = 0; k < 4; k++) {
        looper_pattern(k, now);
        run_to(now + 2);
        tap(now + 100, 100);
        int recorded = 0;
        for (int i = 0; i < LOOPER_NOTES; i++)
            recorded += looper_on(INST_KEYS, 1, 40 + i % 60, 90, i % 8, now) >= 0;
        tap(now + 4 * BEAT, 100);
        int want = k < 3 ? LOOPER_NOTES : 0;
        if (recorded != want) {
            printf("    pattern %d: %d notes\n", k + 1, recorded);
            ok = 0;
        }
        tap(now + 600, 80); /* a double tap: stop */
        tap(now + 150, 80);
    }
    check(ok, "2,000 notes a pattern; when the bank is full (6,000), a new note is not recorded");
    looper_pattern(1, now);
    run_to(now + 2);
    struct lnote n = lp.d.notes[1999];
    check(lp.d.count == LOOPER_NOTES && n.pitch == 40 + 1999 % 60 && n.pad == 1999 % 8 && n.inst == (INST_KEYS | 4),
          "pack and unpack keep every note");
    looper_pattern(3, now);
    run_to(now + 2);
    check(lp.state == LOOP_EMPTY && lp.others == 6000, "the empty pattern 4 counts the 6,000 of the others");

    looper_pattern(1, now);
    run_to(now + 2);
    lp.d.notes[5].pitch = 99; /* a change in the current pattern, saved with the bank */
    uint32_t size = looper_bank_size();
    check(size == offsetof(struct looper_bank, notes) + 6000 * sizeof(struct lnote) && bank.current == 1,
          "the saved bank: its header and 6,000 notes, the current pattern");
    static struct looper_bank copy;
    copy = bank;
    looper_init(BPM);
    bank = copy;
    check(looper_bank_load(size) && lp.pattern == 1 && lp.state == LOOP_STOP && lp.d.notes[5].pitch == 99 &&
              lp.others == 4000,
          "it loads: the current pattern, stopped");
    bank = copy;
    bank.p[2].count = 1999;
    check(!looper_bank_load(size) && lp.state == LOOP_EMPTY && lp.d.count == 0, "a wrong count does not load");

    base_loop(); /* a block of PRD 0002 becomes pattern 1 */
    lp.d.format = LOOPER_FORMAT;
    struct looper_data old = lp.d;
    looper_init(BPM);
    lp.d = old;
    check(looper_load(looper_size()) && lp.pattern == 0 && lp.others == 0 && !looper_pattern_used(1),
          "a block of PRD 0001 or 0002: pattern 1, the others empty");
    looper_pattern(4, now);
    run_to(now + 2);
    looper_pattern(0, now);
    run_to(now + 2);
    check(lp.pattern == 0 && lp.d.count == 1 && lp.d.notes[0].pitch == 60, "and it comes back after a switch");
}


/* Looper PRD 0004: a knock is drum 8 (the coin) or 9 (the jump), recorded as a drum strike on a pad. */
static void knocks(void)
{
    printf("the coin and the jump (PRD 0004)\n");
    looper_init(BPM);
    now = 0;
    run_to(500);
    check(looper_on(INST_DRUMS, 0, DRUM_COIN, 90, 0, 500) < 0 && lp.d.count == 0, "an empty loop: a knock plays live only");
    tap(1000, 100);
    run_to(1500);
    looper_on(INST_DRUMS, 0, DRUM_JUMP, 60, 0, 1500);
    tap(1500 + 4 * BEAT, 100);
    check(lp.state == LOOP_PLAY && lp.d.length == 16 && lp.d.notes[0].pitch == DRUM_JUMP && lp.d.notes[0].step == 0 &&
              lp.d.notes[0].vel == 60,
          "the first take: a jump starts the loop, with its strength");
    uint32_t p2 = 1500 + 4 * BEAT; /* pass 2 */
    count_reset();
    run_to(p2 + 8 * BEAT - 10);
    check(hits[DRUM_JUMP] == 1 && hits[0] == 0, "it plays back as the jump");
    uint32_t p3 = p2 + 8 * BEAT; /* pass 4 */
    tap(p3 + 100, 100);
    run_to(p3 + 3 * BEAT + 20);
    looper_on(INST_DRUMS, 0, DRUM_COIN, 100, 0, now);
    tap(p3 + 4 * BEAT - 200, 100);
    check(lp.d.layers == 2 && lp.d.count == 2 && lp.d.notes[1].pitch == DRUM_COIN && lp.d.notes[1].step == 12,
          "an overdub: a coin on beat 4, in the new layer");
    count_reset();
    run_to(p3 + 8 * BEAT - 10);
    check(hits[DRUM_COIN] == 1 && hits[DRUM_JUMP] == 1, "both play back");

    tap(p3 + 16 * BEAT + 100, 100);
    run_to(p3 + 17 * BEAT);
    looper_on(INST_DRUMS, 0, DRUM_COIN, 70, 0, now);
    tap(p3 + 18 * BEAT, 100);
    uint32_t size = looper_bank_size();
    static struct looper_bank copy;
    copy = bank;
    looper_init(BPM);
    bank = copy;
    check(looper_bank_load(size) && lp.d.count == 3 && lp.d.notes[0].pitch == DRUM_JUMP &&
              lp.d.notes[1].pitch == DRUM_COIN && lp.d.notes[2].pitch == DRUM_COIN,
          "a saved loop with knocks loads with its knocks");
    picked = INST_DRUMS;
    hold(now + 500, UNDO_HOLD, 0);
    check(lp.state == LOOP_EMPTY, "a clear of the drums takes the knocks (PRD 0008)");
    picked = INST_BASS;
}

static const float knock_shape[] = {0.5f, 3.0f, 4.2f, -2.0f, 1.2f, -0.6f, 0.4f, -0.3f}; /* tools/test_bump.c */
static const float soft_shape[] = {0.6f, 1.7f, 2.2f, -1.0f, 0.4f};

/* A knock along an axis on a tilt held at away/right degrees: no sample changes the direction or the octave. */
static int knock_keeps(float away_deg, float right_deg, const float *shape, int n, int axis, float sign)
{
    struct tilt t = {0};
    feed(&t, away_deg, right_deg, 800);
    float a = away_deg * 3.14159265f / 180, r = right_deg * 3.14159265f / 180;
    int dir = t.dir, octave = t.octave, same = 1;
    for (int i = 0; i < n + 100; i++) {
        float g[3] = {sinf(a), -sinf(r), cosf(a) * cosf(r)};
        if (i < n)
            g[axis] += sign * shape[i];
        keys_tilt(&t, g);
        same &= t.dir == dir && t.octave == octave;
    }
    return same;
}

static void knock_tilts(void)
{
    static const float at[][2] = {{0, 0}, {30, 0}, {-30, 0}, {0, 30}, {0, -30}, {21, 21}, {-21, -21}, {-35, 0}};
    int bad = 0;
    for (unsigned k = 0; k < sizeof at / sizeof at[0]; k++)
        for (int axis = 0; axis < 3; axis++)
            for (int s = -1; s <= 1; s += 2) {
                int ok = knock_keeps(at[k][0], at[k][1], knock_shape, 8, axis, (float)s) &&
                         knock_keeps(at[k][0], at[k][1], soft_shape, 5, axis, (float)s);
                if (!ok)
                    printf("    tilt %.0f away %.0f right, axis %d sign %d\n", (double)at[k][0], (double)at[k][1],
                           axis, s);
                bad += !ok;
            }
    check(!bad, "a knock on any axis changes neither the chord direction nor the octave");
    struct tilt t = {0};
    feed(&t, 0, 0, 400);
    feed(&t, 0, 30, 60);
    feed(&t, 0, 30, 400);
    check(t.dir == TILT_RIGHT, "a tilt by hand still turns the direction");
}

/* Looper PRD 0005: what loop.c does with a held keys pad: the strike, each new tilt direction, the lift. */
static struct held held;
static int held_idx[KEYS_MAX];

static void chord_on(uint32_t t, int d, int dir)
{
    run_to(t);
    held = (struct held){.scale = KEYS_IONIAN, .d = d, .dir = dir, .base = 50};
    held.n = keys_chord(KEYS_IONIAN, d, dir, 50, 0, held.pitch);
    for (int i = 0; i < held.n; i++)
        held_idx[i] = looper_on(INST_KEYS, 0, held.pitch[i], 90, 3, t);
}

static int chord_tilt(uint32_t t, int dir)
{
    run_to(t);
    int n = held.n;
    if (!keys_follow(&held, dir))
        return 0;
    for (int i = 0; i < n; i++)
        looper_off(held_idx[i], t);
    for (int i = 0; i < held.n; i++)
        held_idx[i] = looper_on(INST_KEYS, 0, held.pitch[i], 90, 3, t);
    return 1;
}

static void chord_lift(uint32_t t)
{
    run_to(t);
    for (int i = 0; i < held.n; i++)
        looper_off(held_idx[i], t);
    held.n = 0;
}

/* The notes from index i on: n of them, all on step and of length len. */
static int notes_at(int i, int n, int step, int len)
{
    int ok = lp.d.count >= i + n;
    for (int k = i; ok && k < i + n; k++)
        ok = lp.d.notes[k].step == step && lp.d.notes[k].len == len;
    return ok;
}

static void chord_follows(void)
{
    printf("a held chord follows the tilt (PRD 0005)\n");
    looper_init(BPM);
    now = 0;
    chord_on(100, 0, TILT_FLAT);
    check(!chord_tilt(200, TILT_FLAT), "the same direction: no change");
    check(chord_tilt(300, TILT_RIGHT) && same_set(held.pitch, held.n, (int[]){50, 54, 57, 61}, 4),
          "D held, tilted right: Dmaj7 at once");
    check(chord_tilt(400, TILT_TOWARD) && same_set(held.pitch, held.n, (int[]){50, 55, 57}, 3), "toward: Dsus4");
    check(lp.d.count == 0, "an empty loop records nothing");
    chord_lift(500);
    check(!chord_tilt(600, TILT_LEFT), "after the lift a tilt changes nothing");
    struct held c = {.scale = KEYS_CHROMATIC, .d = 0, .dir = TILT_FLAT, .base = 50, .n = 1, .pitch = {50}};
    check(!keys_follow(&c, TILT_RIGHT) && c.pitch[0] == 50, "scale 8 (single notes): no change");

    looper_init(BPM); /* the first take: D on beats 1 and 2, Dmaj7 on beats 3 and 4 */
    now = 0;
    tap(1000, 100);
    chord_on(1500, 0, TILT_FLAT);
    chord_tilt(1500 + 2 * BEAT + 30, TILT_RIGHT);
    chord_lift(1500 + 4 * BEAT - 40);
    tap(1500 + 4 * BEAT, 100);
    check(lp.d.length == 16 && lp.d.count == 7 && notes_at(0, 3, 0, 8) && notes_at(3, 4, 8, 8),
          "the first take: the old chord ends and the new one starts on the nearest 16th");

    base_loop(); /* 2 bars, the second pass from 5000 */
    uint32_t p2 = 1000 + 8 * BEAT;
    tap(p2 - 300, 100); /* overdub from the end of pass 1 */
    chord_on(p2 + 10, 0, TILT_FLAT);
    chord_tilt(p2 + 2 * BEAT + 20, TILT_RIGHT);
    chord_lift(p2 + 4 * BEAT - 20);
    tap(p2 + 6 * BEAT, 100);
    check(lp.d.layers == 2 && lp.d.count == 8 && notes_at(1, 3, 0, 8) && notes_at(4, 4, 8, 8),
          "an overdub: C on beats 1 and 2, Cmaj7 on 3 and 4, in the new layer");
    count_reset();
    run_to(p2 + 16 * BEAT - 10);
    check(ons[50] == 2 && ons[61] == 1 && on_at[61] == p2 + 8 * BEAT + 2 * BEAT, "it plays back as you heard it");
    picked = INST_KEYS;
    hold(p2 + 16 * BEAT + 100, LOOPER_UNDO_MS + 100, 0);
    picked = INST_BASS;
    check(lp.d.layers == 1 && lp.d.count == 1, "a clear of the keys removes the change, its layer goes");

    looper_init(BPM); /* a sweep: one strike, 8 directions and flat again */
    now = 0;
    static const float at[9][2] = {{30, 0}, {21, 21}, {0, 30}, {-21, 21}, {-30, 0}, {-21, -21}, {0, -30}, {21, -21},
                                   {0, 0}};
    static const int want[9] = {TILT_AWAY, TILT_AWAY_RIGHT, TILT_RIGHT, TILT_TOWARD_RIGHT, TILT_TOWARD,
                                TILT_TOWARD_LEFT, TILT_LEFT, TILT_AWAY_LEFT, TILT_FLAT};
    struct tilt t = {0};
    feed(&t, 0, 0, 400);
    chord_on(100, 0, t.dir);
    int changes = 0, ok = 1;
    for (int k = 0; k < 9; k++) {
        float a = at[k][0] * 3.14159265f / 180, r = at[k][1] * 3.14159265f / 180;
        float g[3] = {sinf(a), -sinf(r), cosf(a) * cosf(r)};
        for (int i = 0; i < 400; i++) {
            keys_tilt(&t, g);
            changes += chord_tilt(now, t.dir);
        }
        int out[KEYS_MAX], n = keys_chord(KEYS_IONIAN, 0, want[k], 50, 0, out);
        ok &= held.dir == want[k] && same_set(held.pitch, held.n, out, n);
    }
    check(ok && changes == 9, "one strike, a sweep: the chord of each of the 8 directions, then flat again");
}

/* Looper PRD 0006: undo and clear at the release after 1.2 s; before it, nothing (or, after a double tap, a stop). */
static void long_press(void)
{
    printf("a calmer long press (PRD 0006)\n");
    base_loop();
    tap(1000 + 9 * BEAT, 100);
    played = picked = INST_KEYS;
    note_len(1000 + 10 * BEAT, 62, 200);
    tap(1000 + 12 * BEAT, 100);
    count_reset();
    hold(1000 + 14 * BEAT, 1199, 0);
    check(lp.state == LOOP_PLAY && lp.d.layers == 2 && undos == 0, "a hold released at 1,199 ms does nothing");
    hold(1000 + 18 * BEAT, 1200, 0);
    check(lp.state == LOOP_PLAY && lp.d.layers == 1 && undos == 1, "at 1,200 ms it clears the picked instrument");
    played = picked = INST_BASS;
    uint32_t c = 1000 + 24 * BEAT;
    tap(c, 100);
    looper_a_down(c + 250, c + 250);
    run_to(c + 250 + 1199);
    looper_a_up(c + 250 + 1199, 0, picked);
    run_to(c + 250 + 1200);
    check(lp.state == LOOP_STOP && lp.d.layers == 1 && clears == 0, "double tap, the second held 1,199 ms: stop");
    tap(c + 3000, 100);
    looper_a_down(c + 3250, c + 3250);
    run_to(c + 3250 + 1200);
    looper_a_up(c + 3250 + 1200, 0, picked);
    run_to(c + 3250 + 1201);
    check(lp.state == LOOP_EMPTY && clears == 1, "held 1,200 ms: the loop is cleared");
}

static int lofi_chord_is(int d, int dir, const int *want, int m)
{
    int out[KEYS_MAX], n = keys_chord(KEYS_IONIAN, d, dir, 50, 1, out);
    if (!same_set(out, n, want, m)) {
        printf("    lofi step %d tilt %d:", d, dir);
        for (int i = 0; i < n; i++)
            printf(" %d", out[i]);
        printf("\n");
        return 0;
    }
    return 1;
}

/* Looper PRD 0007: patterns 5-8 (index 4-7) are lofi. */
static void lofi(void)
{
    printf("lofi mode on patterns 5-8 (PRD 0007)\n");
    int ok = 1;
    for (int g = GROOVES; g < 2 * GROOVES; g++) {
        for (int d = 0; d < 8; d++)
            ok &= !grooves[g].line[d] || (int)strlen(grooves[g].line[d]) == grooves[g].steps;
        ok &= strlen(grooves[g].fill) == 4 && grooves[g].steps % grooves[g].bar == 0;
        ok &= grooves[g].swing16 + grooves[g].swing8 > 0 &&
              grooves[g].swing16 + grooves[g].snare + (grooves[g].drunk ? 2 : 0) < GROOVE_TICK;
        ok &= !grooves[g].drunk || strlen(grooves[g].drunk) == 16;
    }
    check(ok, "8 lofi grooves: a character a 16th, a fill of 4, all swing, no hit past its 16th");
    uint8_t drum[8], vel[8];
    int n0 = groove_hits(GROOVES, 4 * GROOVE_TICK, 0, drum, vel), snare0 = 0;
    for (int i = 0; i < n0; i++)
        snare0 |= drum[i] == 1;
    int n1 = groove_hits(GROOVES, 4 * GROOVE_TICK + 1, 0, drum, vel);
    check(!snare0 && n1 == 1 && drum[0] == 1, "boom bap: the snare on beat 2 a tick late, the hi-hat on time");
    int late = GROOVE_TICK * 3 + grooves[GROOVES + 5].swing16 + grooves[GROOVES + 5].drunk[3] - '0', hat = 0;
    for (int t = GROOVE_TICK * 3; t < GROOVE_TICK * 4; t++) {
        int n = groove_hits(GROOVES + 5, t, 0, drum, vel);
        for (int i = 0; i < n; i++)
            hat |= drum[i] == 2 ? (t == late ? 1 : 2) : 0;
    }
    check(hat == 1, "drunk: a hi-hat late by its swing and its entry in the table");

    looper_init(BPM);
    now = 0;
    check(!looper_lofi(), "pattern 1: 8-bit");
    looper_pattern(4, 10);
    run_to(20);
    check(lp.pattern == 4 && looper_lofi() && fabsf(lp.bpm - LOOPER_LOFI_BPM) < 0.01f,
          "an empty pattern 5 after an 8-bit one: lofi, 80 BPM");
    looper_tempo(BPM, now);
    looper_pattern(5, now);
    run_to(now + 2);
    check(lp.pattern == 5 && fabsf(lp.bpm - BPM) < 0.01f, "from lofi to an empty lofi pattern: the tempo in use");
    looper_pattern(1, now);
    run_to(now + 2);
    check(!looper_lofi() && fabsf(lp.bpm - BPM) < 0.01f, "to an empty 8-bit pattern: the tempo in use");

    looper_pattern(4, now);
    run_to(now + 2);
    looper_tempo(BPM, now);
    count_reset();
    uint32_t g0 = now + 100;
    run_to(g0 - 1);
    looper_groove(1, g0);
    run_to(g0 + 4 * BEAT);
    check(!lp.d.length && lp.d.groove == 1 && hit_at[1] > 0 && hit_at[1] - g0 >= BEAT + 20 &&
              hit_at[1] - g0 <= BEAT + 22,
          "a groove in a lofi pattern is the lofi one: the snare 21 ms late");
    looper_groove(1, now);

    uint32_t worst = 0;
    for (int world = 0; world < 2; world++) { /* the same loop in pattern 1 and in pattern 5 */
        looper_pattern(world ? 4 : 0, now);
        run_to(now + 2);
        looper_tempo(BPM, now);
        uint32_t t = now + 1000;
        tap(t, 100);
        note_len(t, 60, 100);
        note_len(t + STEP, 61, 50);
        note_len(t + 2 * STEP, 62, 50);
        tap(t + 4 * BEAT, 100);
        count_reset();
        run_to(t + 8 * BEAT - 10);
        int p = (int)on_at[60], want = world ? (int)(STEP + STEP * LOOPER_SWING / GROOVE_TICK) : (int)STEP;
        int d1 = (int)on_at[61] - p - want, d2 = (int)on_at[62] - p - 2 * (int)STEP;
        worst |= ons[61] != 1 || ons[62] != 1 || p - (int)(t + 4 * BEAT) > 2 || d1 * d1 > 1 || d2 * d2 > 1;
        if (worst)
            printf("    world %d: %d %d ons, at %u %u %u from %u\n", world, ons[61], ons[62], on_at[60], on_at[61],
                   on_at[62], t + 4 * BEAT);
        tap(t + 8 * BEAT + 100, 100);
        looper_a_down(t + 8 * BEAT + 350, t + 8 * BEAT + 350);
        run_to(t + 8 * BEAT + 350 + UNDO_HOLD);
        looper_a_up(t + 8 * BEAT + 350 + UNDO_HOLD, 0, picked);
        run_to(now + 2);
    }
    check(!worst, "a recorded note on an odd 16th: on time in pattern 1, 2 ticks (42 ms) late in pattern 5");

    looper_pattern(4, now); /* a note played just after its odd 16th sounded live: not again in this pass */
    run_to(now + 2);
    looper_tempo(BPM, now);
    uint32_t t = now + 1000;
    record(t, 4, 60, BPM);
    uint32_t p = t + 8 * BEAT; /* pass 3 */
    tap(p - 2 * BEAT, 100);
    count_reset();
    note_len(p + 5 * STEP + 30, 63, 50); /* step 5 + 30 ms: before its late playback */
    run_to(p + 4 * BEAT - 10);
    check(ons[63] == 0, "an overdub on a swung 16th does not play twice in its pass");
    run_to(p + 8 * BEAT - 10);
    int late63 = (int)on_at[63] - (int)(p + 4 * BEAT + 5 * STEP);
    check(ons[63] == 1 && late63 >= 40 && late63 <= 44, "it plays from the next pass, swung");
    if (ons[63] != 1 || late63 < 40 || late63 > 44)
        printf("    %d ons, %d ms late\n", ons[63], late63);

    ok = lofi_chord_is(0, TILT_FLAT, (int[]){50, 66, 69, 73}, 4) && lofi_chord_is(1, TILT_FLAT, (int[]){52, 67, 71, 74}, 4) &&
         lofi_chord_is(4, TILT_FLAT, (int[]){57, 64, 68, 73}, 4) && lofi_chord_is(7, TILT_FLAT, (int[]){62, 66, 69, 73}, 4);
    check(ok, "lofi keys, flat: Dmaj7 D3 F#4 A4 C#5, Em7, Amaj7 from A3, Dmaj7 from D4 (PRD 0010, 0015)");
    int inside = 1;
    for (int sc = 0; sc < 7; sc++)
        for (int d = 0; d < 8; d++)
            for (int dir = 0; dir <= TILT_AWAY_LEFT; dir++) {
                int out[KEYS_MAX], n = keys_chord(sc, d, dir, 50, 1, out);
                inside &= out[0] == 50 + keys_step(sc, d, 0);
                for (int i = 1; i < n; i++)
                    inside &= out[i] > out[0] && out[i] - out[0] <= 24;
                for (int i = 0; i < n; i++)
                    for (int j = i + 1; j < n; j++)
                        inside &= out[i] != out[j];
            }
    check(inside, "every lofi chord: the root on its step, D3 to D4 (PRD 0010), the rest within 2 octaves above it, no note twice");
    struct held h = {.scale = KEYS_IONIAN, .d = 0, .dir = TILT_FLAT, .base = 50, .lofi = 1};
    h.n = keys_chord(KEYS_IONIAN, 0, TILT_FLAT, 50, 1, h.pitch);
    check(keys_follow(&h, TILT_RIGHT) && same_set(h.pitch, h.n, (int[]){50, 66, 69}, 3),
          "a held lofi chord tilted right: the triad, F#4 A4 (PRD 0015)");

    uint32_t size = looper_bank_size(); /* the bank keeps the lofi pattern */
    int cur = lp.pattern, count = lp.d.count;
    static struct looper_bank copy;
    copy = bank;
    looper_init(BPM);
    bank = copy;
    check(looper_bank_load(size) && lp.pattern == cur && looper_lofi() && lp.d.count == count,
          "saved and loaded: pattern 5 with its notes, lofi");
}

/* Looper PRD 0008: a long hold of "A" clears the picked instrument from the pattern, in all its layers. */
static void clear_instrument(void)
{
    printf("a hold of A clears the picked instrument (PRD 0008)\n");
    base_loop(); /* bass 60 in layer 1; pass 2 from p2, 4,000 ms a pass */
    uint32_t p2 = 1000 + 8 * BEAT;
    tap(p2 + 500, 100);
    played = INST_KEYS;
    note_len(p2 + 1000, 70, 200);
    run_to(p2 + 1500);
    looper_on(INST_DRUMS, 0, 1, 90, 1, p2 + 1500);
    tap(p2 + 3000, 100);
    tap(p2 + 4500, 100);
    note_len(p2 + 5000, 71, 200);
    tap(p2 + 6000, 100);
    played = INST_BASS;
    check(lp.d.layers == 3 && lp.d.count == 4, "bass; keys and a snare; keys: 3 layers");
    picked = INST_KEYS;
    count_reset();
    hold(p2 + 7000, UNDO_HOLD, 0);
    check(lp.state == LOOP_PLAY && lp.d.count == 2 && lp.d.layers == 2 && lp.d.layer_start[1] == 1 && undos == 1 &&
              alloff > 0,
          "keys: gone from all layers, the layer of only keys goes, the sound, the loop notes off");
    run_to(p2 + 12000 - 10);
    count_reset();
    run_to(p2 + 16000 - 10);
    check(ons[60] == 1 && !ons[70] && !ons[71] && hits[1] == 1, "bass and the snare play on");
    count_reset();
    hold(p2 + 16500, UNDO_HOLD, 0);
    check(undos == 0 && lp.d.count == 2, "keys again: nothing, no sound");

    run_to(p2 + 20500);
    looper_groove(4, now);
    picked = INST_DRUMS;
    hold(p2 + 20600, UNDO_HOLD, 0); /* released before the bar the groove waits for */
    check(lp.state == LOOP_PLAY && lp.d.count == 1 && lp.d.layers == 1 && !lp.d.groove && !looper_groove_shown(),
          "drums: the snare and the groove that waits");
    uint32_t q = p2 + 24000;
    tap(q, 100);
    looper_a_down(q + 250, q + 250);
    run_to(q + 350);
    looper_a_up(q + 350, 0, picked);
    looper_groove(2, now);
    hold(q + 1000, UNDO_HOLD, 0);
    check(lp.state == LOOP_STOP && !lp.d.groove && lp.d.count == 1, "a stopped loop: the groove goes, it stays stopped");
    picked = INST_BASS;
    hold(q + 3000, UNDO_HOLD, 0);
    check(lp.state == LOOP_EMPTY && !lp.d.length, "the last instrument: the pattern is empty");
}

/* Looper PRD 0008: a groove on an empty pattern plays with no length; the next take sets it. */
static void free_grooves(void)
{
    printf("a free groove (PRD 0008)\n");
    looper_init(BPM);
    now = 0;
    run_to(999);
    looper_groove(1, 1000);
    check(lp.state == LOOP_PLAY && !lp.d.length && !lp.d.layers, "on an empty pattern: it plays, no length");
    run_to(1000 + 8 * BEAT - 1);
    count_reset();
    run_to(1000 + 12 * BEAT - 10);
    check(hits[0] == 3 && hits[1] == 2 && starts == 1, "it repeats: bar 3 as bar 1, with the start flash");
    count_reset();
    tap(1000 + 13 * BEAT + 2 * STEP, 100);
    check(lp.state == LOOP_FIRST && lp.d.groove == 1, "a tap on A: the first take, the groove goes on");
    played = INST_KEYS;
    int i = note(1000 + 17 * BEAT + 10, 52); /* beat 2 of the groove's bar from 1000 + 16 beats */
    check(lp.started && fabsf(looper_pos(1000 + 17 * BEAT + 10) - 4.08f) < 0.01f,
          "the first note: the loop starts on the groove's start");
    run_to(1000 + 17 * BEAT + 110);
    looper_off(i, now);
    played = INST_BASS;
    tap(1000 + 32 * BEAT, 100);
    check(lp.state == LOOP_PLAY && lp.d.length == 64 && lp.d.groove == 1 && !clicks && hits[0] > 0,
          "the take sets the length (4 bars); the groove in place of the click");

    looper_init(BPM);
    now = 0;
    looper_groove(2, 1000);
    uint32_t s = 1000 + 5 * BEAT;
    tap(s, 100);
    run_to(s + 250);
    looper_a_down(s + 250, s + 250);
    run_to(s + 350);
    looper_a_up(s + 350, 0, picked);
    check(lp.state == LOOP_STOP && lp.d.groove == 2 && !lp.d.length && !lp.d.layers, "a double tap stops it");
    count_reset();
    tap(s + 2000, 100);
    run_to(s + 2100 + 5);
    check(lp.state == LOOP_PLAY && first_hit - (s + 2100) <= 1, "a tap starts it again, from its first beat");
    tap(s + 3000, 100);
    tap(s + 5000, 100);
    check(lp.state == LOOP_PLAY && lp.d.groove == 2 && !lp.d.length, "a take with no note: the free groove again");

    looper_init(BPM);
    now = 0;
    looper_groove(1, 1000);
    run_to(1000 + BEAT + STEP);
    looper_groove(4, now);
    check(lp.d.groove == 1 && looper_groove_shown() == 4, "a new groove waits for the end of the bar");
    run_to(1000 + 4 * BEAT - 1);
    count_reset();
    run_to(1000 + 8 * BEAT - 10);
    check(lp.d.groove == 4 && first_hit == 1000 + 4 * BEAT && hits[0] == 2 && hits[1] == 1,
          "then the new one, from its first bar");
    looper_groove(4, now);
    check(lp.state == LOOP_EMPTY && !lp.d.groove, "the same groove again: off, the pattern is empty");

    looper_init(BPM);
    now = 0;
    looper_tempo(100.0f, 0); /* a bar is 2,400 ms */
    looper_groove(3, 1000);
    check(looper_pattern_used(0), "it counts as used (dim in the pattern menu)");
    uint32_t size = looper_bank_size();
    static struct looper_bank copy;
    copy = bank;
    looper_init(BPM);
    bank = copy;
    check(looper_bank_load(size) && lp.state == LOOP_STOP && lp.d.groove == 3 && !lp.d.length &&
              fabsf(lp.bpm - 100.0f) < 0.01f,
          "saved and loaded: stopped, with its tempo");
    tap(2000, 100);
    run_to(3100);
    looper_pattern(1, now);
    check(lp.next == 1 && lp.pattern == 0, "a switch from it waits");
    count_reset();
    run_to(2100 + 2400 + 5);
    check(switches == 1 && switch_at == 2100 + 2400 && lp.pattern == 1 && lp.state == LOOP_EMPTY,
          "at the end of its bar");
    uint32_t t = now + 1000;
    record(t, 4, 70, 100.0f);
    run_to(t + 3000);
    looper_pattern(0, now);
    count_reset();
    run_to(t + 4800 + 5);
    check(switches == 1 && switch_at == t + 4800 && lp.pattern == 0 && lp.state == LOOP_PLAY &&
              first_hit - switch_at <= 1,
          "a switch to it at the end of the loop: it plays from its first beat");

    picked = INST_KEYS;
    count_reset();
    hold(now + 500, UNDO_HOLD, 0);
    check(lp.state == LOOP_PLAY && lp.d.groove == 3 && !undos, "a clear of the keys on a free groove: nothing");
    picked = INST_DRUMS;
    hold(now + 500, UNDO_HOLD, 0);
    check(lp.state == LOOP_EMPTY && !looper_pattern_used(0), "a clear of the drums: the pattern is empty");

    looper_groove(1, now);
    tap(now + 1000, 100);
    played = picked = INST_KEYS;
    note_len(now + 500, 60, 100);
    hold(now + 500, UNDO_HOLD, 0);
    check(lp.state == LOOP_PLAY && lp.d.groove == 1 && !lp.d.count && !lp.d.length,
          "a clear in the first take: the take goes, the free groove plays on");
    played = picked = INST_BASS;
}

/* Looper PRD 0015: the movement of the upper notes, each to the nearest upper note of the chord before, over 6
 * progressions of 7th chords (flat). */
static int moved_in(int scale)
{
    static const int prog[6][6] = {{0, 7, 5, 3, 4, 0}, {1, 4, 0, 5}, {0, 5, 3, 4}, {5, 3, 0, 4}, {0, 3, 4, 0}, {1, 4, 0}};
    static const int len[6] = {6, 4, 4, 4, 4, 3};
    int sum = 0;
    for (int k = 0; k < 6; k++) {
        int prev[KEYS_MAX], pn = keys_chord(scale, prog[k][0], TILT_FLAT, 50, 1, prev);
        for (int c = 1; c < len[k]; c++) {
            int out[KEYS_MAX], n = keys_chord(scale, prog[k][c], TILT_FLAT, 50, 1, out);
            for (int i = 1; i < n; i++) {
                int near = 99;
                for (int j = 1; j < pn; j++)
                    near = abs(out[i] - prev[j]) < near ? abs(out[i] - prev[j]) : near;
                sum += near;
            }
            memcpy(prev, out, sizeof out);
            pn = n;
        }
    }
    return sum;
}

/* Looper PRD 0015: a lofi chord is voiced towards the I of its tilt in 1st inversion, with no memory. */
static void voice_leading(void)
{
    printf("lofi voice leading towards the I in 1st inversion (PRD 0015)\n");
    int ok = lofi_chord_is(0, TILT_FLAT, (int[]){50, 66, 69, 73}, 4) && lofi_chord_is(7, TILT_FLAT, (int[]){62, 66, 69, 73}, 4) &&
             lofi_chord_is(5, TILT_FLAT, (int[]){59, 66, 69, 74}, 4) && lofi_chord_is(3, TILT_FLAT, (int[]){55, 66, 71, 74}, 4) &&
             lofi_chord_is(4, TILT_FLAT, (int[]){57, 64, 68, 73}, 4);
    check(ok, "D Ionian I I' vi IV V: D3 F#4 A4 C#5, D4 F#4 A4 C#5, B3 F#4 A4 D5, G3 F#4 B4 D5, A3 E4 G#4 C#5");
    ok = lofi_chord_is(0, TILT_RIGHT, (int[]){50, 66, 69}, 3) && lofi_chord_is(3, TILT_RIGHT, (int[]){55, 62, 71}, 3);
    check(ok, "triads (right) towards the D triad F#4 A4: D3 F#4 A4, G3 D4 B4");
    struct held h = {.scale = KEYS_IONIAN, .d = 3, .dir = TILT_FLAT, .base = 50, .lofi = 1};
    h.n = keys_chord(KEYS_IONIAN, 3, TILT_FLAT, 50, 1, h.pitch);
    ok = keys_follow(&h, TILT_TOWARD_RIGHT) && same_set(h.pitch, h.n, (int[]){55, 66, 69, 71}, 4);
    ok &= keys_follow(&h, TILT_FLAT) && same_set(h.pitch, h.n, (int[]){55, 66, 71, 74}, 4);
    check(ok, "a held Gmaj7 tilted toward-right: Gmaj9 G3 F#4 A4 B4; flat again: G3 F#4 B4 D5, as struck");

    int inside = 1, anchor = 1;
    for (int sc = 0; sc < 7; sc++)
        for (int dir = 0; dir <= TILT_AWAY_LEFT; dir++) {
            int tonic[KEYS_MAX], tn = keys_chord(sc, 0, dir, 50, 1, tonic), tones[KEYS_MAX];
            for (int i = 1; i < tn; i++)
                anchor &= tonic[i] >= 62 && tonic[i] <= 73;
            for (int d = 0; d < 8; d++) {
                int out[KEYS_MAX], n = keys_chord(sc, d, dir, 50, 1, out);
                int m = keys_chord(sc, d, dir == TILT_FLAT ? TILT_RIGHT : dir == TILT_RIGHT ? TILT_FLAT : dir, 50, 0, tones);
                inside &= n == m && out[0] == 50 + keys_step(sc, d, 0);
                for (int i = 1; i < n; i++) {
                    int tone = 0;
                    for (int j = 1; j < m; j++)
                        tone |= (out[i] - tones[j]) % 12 == 0;
                    inside &= tone && out[i] > out[0] && out[i] >= 57 && out[i] <= 74;
                    for (int j = i + 1; j < n; j++)
                        inside &= out[i] != out[j];
                }
                if (d == 7)
                    for (int i = 1; i < n; i++)
                        anchor &= out[0] == 62 && out[i] == tonic[i];
            }
        }
    check(inside, "every lofi chord: the root on its step, its tones once each, above the root, A3 to D5");
    check(anchor, "every scale and tilt: the I is its anchor, its upper notes in D4..C#5; pad 8 the same over D4");
    int ionian = moved_in(KEYS_IONIAN), dorian = moved_in(3);
    printf("    upper notes to the nearest note before, 6 progressions: Ionian %d (PRD 0011: 61), Dorian %d (66)\n", ionian,
           dorian);
    check(ionian <= 61 && dorian <= 66, "the chords move no more than with PRD 0011");
}

#define NO_PAD 100000

/* Looper PRD 0012: a tap on "A" through the gate, as firmware/looper/loop.c does it, with a pad struck at t + pad (pad may
 * be negative, NO_PAD for none). Returns what the gate returned for the cancel: the gap in ms + 1, or 0. */
static int gate_tap(uint32_t t, uint32_t ms, int pad)
{
    int on = 0, gap = 0;
    if (pad < 0) {
        run_to(t + (uint32_t)pad);
        gap = looper_pad_strike(now - 1);
    }
    run_to(t);
    gap |= looper_a_strike(t);
    while (now < t + ms) {
        if (pad >= 0 && pad != NO_PAD && now == t + (uint32_t)pad)
            gap |= looper_pad_strike(now);
        if (looper_a_due(now, 0)) {
            looper_a_down(lp.a_tap, now);
            on = 1;
        }
        run_to(now);
    }
    if (looper_a_due(t + ms, 1)) {
        looper_a_down(lp.a_tap, t + ms);
        on = 1;
    }
    if (on)
        looper_a_up(t + ms, 0, picked);
    run_to(t + ms + 1);
    return gap;
}

static void a_alone(void)
{
    printf("\"A\" counts only alone (PRD 0012)\n");
    looper_init(BPM);
    now = 0;
    count_reset();
    gate_tap(1000, 100, NO_PAD);
    check(lp.state == LOOP_FIRST && lp.a_ms == 1000, "\"A\" alone records, from the time of its strike");
    looper_init(BPM);
    now = 0;
    int gap = gate_tap(1000, 100, -30);
    check(lp.state == LOOP_EMPTY && gap == 31, "a pad struck 30 ms before \"A\" cancels it");
    gap = gate_tap(2000, 100, 30);
    check(lp.state == LOOP_EMPTY && gap == 31, "a pad struck 30 ms after \"A\" cancels it");
    gap = gate_tap(3000, 100, -59);
    check(lp.state == LOOP_EMPTY && gap == 60, "59 ms before: cancelled");
    gap = gate_tap(4000, 100, 59);
    check(lp.state == LOOP_EMPTY && gap == 60, "59 ms after: cancelled");
    gap = gate_tap(5000, 100, -60);
    check(lp.state == LOOP_FIRST && !gap, "60 ms before: \"A\" counts");
    looper_init(BPM);
    now = 0;
    gap = gate_tap(1000, 100, 60);
    check(lp.state == LOOP_FIRST && !gap, "60 ms after: \"A\" counts");
    looper_init(BPM);
    now = 0;
    gate_tap(1000, 100, -500);
    check(lp.state == LOOP_FIRST, "a pad held 500 ms (a chord) does not cancel \"A\"");
    gate_tap(1000 + 2 * BEAT, 30, NO_PAD);
    check(lp.state == LOOP_EMPTY, "a tap of 30 ms, lifted before the wait ends, counts (the take goes, no note)");

    base_loop();
    gate_tap(1000 + 9 * BEAT, 100, NO_PAD);
    check(lp.state == LOOP_OVERDUB, "a tap overdubs");
    gate_tap(1000 + 9 * BEAT + 300, 100, 20);
    check(lp.state == LOOP_OVERDUB, "a cancelled second tap does not stop");
    count_reset();
    gate_tap(1000 + 12 * BEAT, UNDO_HOLD, -10);
    check(lp.state == LOOP_OVERDUB && lp.d.count == 1 && undos == 0 && clears == 0,
          "a cancelled hold of 1.3 s clears nothing");

    looper_init(BPM);
    now = 0;
    count_reset();
    gate_tap(1000, 100, NO_PAD);
    note(2000, 40);
    count_reset();
    gate_tap(2000 + 8 * BEAT + 100, 80, NO_PAD);
    check(lp.state == LOOP_PLAY && lp.d.length == 32,
          "a close 100 ms late gives 8 beats, though \"A\" acts 160 ms late");
    check(ons[40] == 1 && on_at[40] == 2000 + 8 * BEAT + 160, "the second pass starts when \"A\" acts");
    run_to(2000 + 16 * BEAT - 10);
    check(ons[40] == 1, "the second pass plays the note once");
}

/* Looper PRD 0014: an overdub of a lead note at 1000 + 10 beats, held 6 16ths, pressed in its 3rd 16th and lighter
 * in its 5th. */
static void pressed_note(void)
{
    base_loop();
    tap(1000 + 9 * BEAT, 100);
    played = INST_LEAD;
    uint32_t t = 1000 + 10 * BEAT;
    int i = note(t, 64);
    run_to(t + 2 * STEP + 10);
    looper_press(i, 2, now);
    run_to(t + 2 * STEP + 40);
    looper_press(i, 3, now);
    run_to(t + 4 * STEP);
    looper_press(i, -2, now);
    run_to(t + 6 * STEP);
    looper_off(i, now);
    played = INST_BASS;
}

static void press(void)
{
    printf("the press in the loop (PRD 0014)\n");
    count_reset();
    pressed_note();
    check(lp.d.count == 4 && (lp.d.notes[2].inst & LOOPER_PRESS) && lp.d.notes[2].vel == 3 &&
              (int8_t)lp.d.notes[3].vel == -2,
          "two changes in one 16th keep the last; one entry a 16th");
    check(presses == 0, "the pass it was recorded in does not play the press again");
    uint32_t t = 1000 + 18 * BEAT; /* the note in the next pass */
    run_to(t - 10);
    count_reset();
    run_to(t + 7 * STEP);
    check(ons[64] == 1 && presses == 2 && press_pitch == 64 && press_step[0] == 3 && press_step[1] == -2,
          "the next pass plays the press: step 3, then -2");
    check(press_at[0] == t + 2 * STEP && press_at[1] == t + 4 * STEP, "at the 16ths it was played in");
    check(offs == 1, "a press entry ends no note");

    looper_init(BPM);
    now = 0;
    tap(1000, 100);
    played = INST_LEAD;
    int i = note(1000, 52);
    looper_press(i, 1, 1000 + STEP);
    run_to(1000 + 2 * STEP);
    looper_off(i, now);
    played = INST_BASS;
    tap(1000 + 8 * BEAT, 100);
    count_reset();
    run_to(1000 + 8 * BEAT + 3 * STEP);
    check(presses == 1 && press_step[0] == 1 && press_at[0] == 1000 + 8 * BEAT + STEP,
          "a press in the first take plays in the second pass");
    int c = lp.d.count;
    looper_press(i, 2, now);
    check(lp.d.count == c, "no entry while the loop plays (not recording)");

    pressed_note();
    tap(1000 + 13 * BEAT, 100); /* play */
    picked = INST_LEAD;
    hold(1000 + 14 * BEAT, UNDO_HOLD, 0);
    picked = INST_BASS;
    int left = 0;
    for (int k = 0; k < lp.d.count; k++)
        left += (lp.d.notes[k].inst & 3) == INST_LEAD;
    check(lp.d.count == 1 && !left, "a clear of the lead takes its press entries too");

    pressed_note();
    tap(1000 + 13 * BEAT, 100);
    uint32_t size = looper_bank_size();
    check(bank.format == LOOPER_BANK4, "a bank with a press is saved as version 4");
    struct lnote saved = bank.notes[2];
    static struct looper_bank copy;
    copy = bank;
    looper_init(BPM);
    bank = copy;
    check(looper_bank_load(size) && lp.d.count == 4 && lp.d.notes[2].inst == saved.inst && lp.d.notes[2].vel == 3,
          "version 4 loads with its press entries");
    bank = copy;
    bank.format = LOOPER_BANK;
    check(!looper_bank_load(size), "a version 3 bank with a press entry does not load (as before looper PRD 0014)");
    bank = copy;
    bank.notes[2].inst = (uint8_t)(INST_KEYS | LOOPER_PRESS);
    check(!looper_bank_load(size), "a press entry of another instrument than the lead does not load");
    base_loop();
    size = looper_bank_size();
    check(bank.format == LOOPER_BANK && looper_bank_load(size) && lp.d.count == 1,
          "a bank with no press stays version 3 (a looper from before reads it)");
}

int main(void)
{
    lengths();
    first_take();
    growth();
    overdubs();
    take_back();
    limits();
    chords();
    tilts();
    menus();
    sounds();
    grooves_();
    version1();
    patterns();
    bank_limit();
    knocks();
    knock_tilts();
    chord_follows();
    long_press();
    lofi();
    clear_instrument();
    free_grooves();
    voice_leading();
    a_alone();
    press();
    printf(fail ? "FAILED\n" : "all passed\n");
    return fail;
}
