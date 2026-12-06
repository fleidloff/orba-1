/* Host check of firmware/handpan/controls.c (PRD 0003, M5, M6; PRD 0006; PRD 0007; PRD 0008; PRD 0009; PRD 0013; PRD 0014;
 * PRD 0017): play mode, setup mode, taps, tap tempo, the band without a play button, dial, the sound menu, the root
 * gauge, the ready flash.
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/test_controls.c firmware/handpan/controls.c \
 *   firmware/shared/touch.c firmware/shared/dial.c -o build/host/test_controls -lm && build/host/test_controls */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "controls.h"
#include "dial.h"

#define A 8

static struct action act[CONTROL_ACTIONS];
static int n, fail;
static uint32_t now = 1000;

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

/* An LED of the root gauge: off, white, blue, orange or magenta (PRD 0014 F4). */
static char hue(const uint8_t c[3])
{
    if (!c[0] && !c[1] && !c[2])
        return '.';
    if (c[0] == c[1] && c[1] == c[2])
        return 'w';
    if (!c[0] && c[2] > c[1])
        return 'b';
    if (!c[2] && c[0] > c[1] && c[1])
        return 'o';
    if (!c[1] && c[0] && c[2])
        return 'm';
    return '?';
}

static int has(int type, int note)
{
    for (int i = 0; i < n; i++)
        if (act[i].type == type && (note < 0 || act[i].note == note))
            return 1;
    return 0;
}

static void event(int type, int pad)
{
    struct touch_event e = {(uint8_t)type, (uint8_t)pad, 0.5f, 0.2f};
    if (type == TOUCH_STRIKE && !touch_pads[pad].on)
        touch_pads[pad] = (struct touch_pad){.on = 1, .frames = 2, .t_on = now};
    if (type == TOUCH_LIFT)
        touch_pads[pad].on = 0;
    n = controls_touch(&e, 1, now, act);
    n += controls_dial(now, act + n);
}

/* One CapSense frame of a finger on the ring at deg (0 = pad 1, clockwise; any value, it wraps), or none. */
static void frame(float deg, int finger)
{
    uint16_t s[8][3];
    memset(s, 0, sizeof s);
    for (int p = 0; p < 8 && finger; p++)
        for (int k = 1; k <= 2; k++) {
            float at = (float)p * 45.0f + (k == 1 ? 15.0f : -15.0f);
            float d = fmodf(fmodf(deg, 360.0f) + 720.0f - at + 180.0f, 360.0f) - 180.0f;
            s[p][k] = (uint16_t)(300.0f * expf(-d * d / 450.0f));
        }
    dial_frame(s);
    n = controls_dial(now, act);
    now += 2;
}

static void ring(float deg)
{
    frame(deg, 1);
}

static int turn(int pad, float from, float by, float deg_per_frame) /* a setup touch on pad that turns */
{
    int moves = 0;
    ring(from);
    ring(from);
    event(TOUCH_STRIKE, pad);
    for (float d = 0; d <= (by < 0 ? -by : by); d += deg_per_frame) {
        ring(from + (by < 0 ? -d : d));
        moves += n;
    }
    return moves;
}

static void idle(uint32_t ms) /* no touch for ms */
{
    now += ms;
    n = controls_dial(now, act);
}

static void release(int pad)
{
    frame(0, 0);
    event(TOUCH_LIFT, pad);
}

static void tap(int pad, uint32_t hold_ms)
{
    event(TOUCH_STRIKE, pad);
    now += hold_ms;
    event(TOUCH_LIFT, pad);
}

static void damp_a(void) /* the finger stays on "A" for 400 ms (DAMP_MS in touch.c) */
{
    if (now - touch_pads[A].t_on < 400)
        now = touch_pads[A].t_on + 400;
    touch_pads[A].damped = 1;
    event(TOUCH_DAMP, A);
}

static void hold_a(void)
{
    event(TOUCH_STRIKE, A);
    damp_a();
}

int main(void)
{
    controls_init(now);

    event(TOUCH_STRIKE, 2);
    check(has(DO_STRIKE, 3) && n == 1, "a pad in play mode plays its note (pad 3)");
    now += 80;
    event(TOUCH_LIFT, 2);
    check(n == 0, "its lift does nothing");

    event(TOUCH_STRIKE, A);
    check(has(DO_STRIKE, 0), "\"A\" plays the Ding at once");
    damp_a();
    event(TOUCH_STRIKE, 4);
    check(has(DO_CHOKE, 0) && !has(DO_STRIKE, -1) && ctl.setup, "a pad while \"A\" is held chokes the Ding, no note");
    now += 80;
    event(TOUCH_LIFT, 4);
    check(ctl.edit == 4 && ctl.scale == 3 && ctl.shown == SHOW_SCALE, "its lift is a tap: pad 5 opens the scale");
    tap(5, 60);
    check(ctl.scale == 5 && has(DO_TUNE, -1) && !has(DO_CHOKE, -1), "in the scale menu pad 6 picks scale 6 (Akebono)");
    int drums0 = ctl.drums;
    tap(0, 60);
    check(ctl.scale == 0 && ctl.drums == drums0, "pad 1 picks Mixolydian, not the drums");
    event(TOUCH_LIFT, A);
    check(ctl.edit == 4, "the scale menu stays open after \"A\" is released");
    tap(4, 60);
    check(ctl.scale == 4 && !has(DO_STRIKE, -1), "without \"A\" too: pad 5 picks Equinox, no note");
    event(TOUCH_STRIKE, A);
    check(ctl.edit == -1 && !has(DO_STRIKE, 0), "a tap on \"A\" closes the scale menu, without a Ding");
    tap(5, 60);
    check(ctl.edit == 5 && ctl.root == 0 && n == 0, "pad 6: opens the root, no change");
    tap(5, 60);
    check(ctl.root == 12 && has(DO_TUNE, -1) && has(DO_STRIKE, 0),
          "PRD 0014 F2: pad 6 again: root +1 octave (D4) and a soft Ding");
    event(TOUCH_DAMP, A);
    check(n == 0, "no damp of the choked Ding");
    event(TOUCH_LIFT, A);
    check(!ctl.setup && ctl.edit == 5, "lifting \"A\" ends setup mode, the root stays open");
    tap(4, 60);
    check(!has(DO_STRIKE, -1) && ctl.edit == 5 && n == 0, "in the open setting a pad plays no note and is no setup tap");
    idle(4100);
    check(ctl.edit == -1, "4 s without a touch close the setting");
    event(TOUCH_STRIKE, 5);
    check(has(DO_STRIKE, 6), "pad 6 plays its note");
    event(TOUCH_LIFT, 5);

    hold_a(); /* PRD 0009: no play button, the drums or the bass on is the band */
    now += 1000;
    event(TOUCH_STRIKE, 0);
    now += 60;
    event(TOUCH_LIFT, 0);
    check(ctl.edit == 0 && ctl.drums == 1 && ctl.drum_pattern == 0 && ctl.shown == SHOW_DRUMS && ctl.beat_ms == now &&
              has(DO_PATTERN, -1),
          "story 1, F4, F5: pad 1 opens the drum menu, the drums start, the lift is beat 1");
    tap(2, 60);
    check(ctl.drums == 1 && ctl.drum_pattern == 2 && has(DO_PATTERN, -1), "in it, pad 3: drum pattern 3, drums on");
    tap(2, 60);
    check(ctl.drums == 0 && ctl.drum_pattern == 2, "pad 3 again (the lit pattern): drums off, the band is silent");
    uint32_t beat = ctl.beat_ms;
    now += 300;
    tap(5, 60);
    check(ctl.drums == 1 && ctl.drum_pattern == 5 && ctl.beat_ms == now, "F5: pad 6 in the open menu: pattern 6, beat 1");
    event(TOUCH_LIFT, A);
    hold_a(); /* a tap on "A" closes the menu, "A" stays held */
    beat = ctl.beat_ms;
    now += 300;
    tap(1, 60);
    check(ctl.edit == 1 && ctl.bass == 1 && ctl.drums == 1 && ctl.beat_ms == beat && has(DO_PATTERN, -1),
          "story 2, F6: pad 2: the bass joins the running bar, no restart");
    tap(4, 60);
    check(ctl.bass == 1 && ctl.bass_pattern == 4 && ctl.beat_ms == beat, "in it, pad 5: bass pattern 5, no restart");
    event(TOUCH_LIFT, A);
    hold_a();
    now += 1000;
    tap(4, 70);
    now += 150;
    tap(4, 70);
    check(ctl.edit == 4 && ctl.scale == 4 && ctl.drums && ctl.bass, "F7: a double tap on pad 5 is no panic stop");
    event(TOUCH_LIFT, A);
    hold_a();
    tap(0, 60);
    check(!ctl.drums && ctl.bass && ctl.beat_ms == beat, "story 3: pad 1: the drums stop, the bass plays on");
    event(TOUCH_LIFT, A);
    hold_a();
    tap(1, 60);
    check(!ctl.drums && !ctl.bass && ctl.beat_ms == beat && has(DO_PATTERN, -1),
          "story 3, F4: pad 2: the band is silent, the clock counts on");
    event(TOUCH_LIFT, A);
    hold_a();

    now += 3000;
    for (int i = 0; i < 3; i++) {
        tap(6, 80);
        now += 420; /* a tap every 500 ms */
    }
    printf("  tap tempo: %.1f BPM\n", (double)ctl.bpm);
    check(ctl.bpm > 119.9f && ctl.bpm < 120.1f, "three taps 500 ms apart: 120 BPM");
    now += 3000;
    tap(6, 80);
    now += 920;
    tap(6, 80);
    check(ctl.bpm > 119.9f && ctl.bpm < 120.1f, "a pause of 3 s starts a new count: two taps change nothing");

    event(TOUCH_LIFT, A);
    idle(4100);
    event(TOUCH_STRIKE, A);
    n = controls_buttons(1, now, act);
    check(has(DO_CHOKE, 0) && ctl.vibration == 1 && ctl.volume == 40, "\"A\" + Vol+: vibration up, not the volume");
    n = controls_buttons(2, now, act);
    check(ctl.vibration == 0, "\"A\" + Vol-: vibration down");
    event(TOUCH_LIFT, A);
    n = controls_buttons(1, now, act);
    check(ctl.volume == 45 && ctl.vibration == 0 && n == 0 && ctl.shown == SHOW_VOLUME, "Vol+ alone: volume up, shown");
    n = controls_buttons(0, now, act);
    for (uint32_t t = 0; t <= 390; t += 10) /* M10: a held button repeats after 400 ms, every 100 ms */
        n = controls_buttons(1, now + t, act);
    check(ctl.volume == 50, "Vol+ held 390 ms: one step");
    for (uint32_t t = 400; t <= 690; t += 10)
        n = controls_buttons(1, now + t, act);
    check(ctl.volume == 65, "held 690 ms: repeats at 400, 500 and 600 ms");
    n = controls_buttons(0, now + 710, act);
    for (uint32_t t = 720; t <= 4000; t += 10)
        n = controls_buttons(2, now + t, act);
    check(ctl.volume == 0, "Vol- held 3.3 s goes down to 0");
    for (uint32_t t = 4010; t <= 6000; t += 10)
        n = controls_buttons(3, now + t, act);
    check(ctl.volume == 0 && ctl.shown == SHOW_BATTERY, "Vol+ joins a held Vol-: the charge level, no step, no repeat");
    n = controls_buttons(0, now + 6010, act);
    ctl.volume = 40;
    n = controls_buttons(1, now + 6100, act);
    n = controls_buttons(3, now + 6250, act);
    check(ctl.volume == 40 && ctl.shown == SHOW_BATTERY, "Vol+ then Vol- within 300 ms: the level, the volume as before");
    n = controls_buttons(0, now + 6400, act);
    ctl.volume = 100;
    n = controls_buttons(3, now + 6500, act);
    check(ctl.volume == 100 && ctl.shown == SHOW_BATTERY, "both in the same pass: the level, the volume as before");
    n = controls_buttons(0, now + 6600, act);
    n = controls_buttons(2, now + 6700, act);
    check(ctl.volume == 95 && ctl.shown == SHOW_VOLUME, "then Vol- alone: a volume step again");
    n = controls_buttons(0, now + 6800, act);
    ctl.volume = 40;
    now += 6900;
    idle(4100);

    event(TOUCH_STRIKE, 6);
    event(TOUCH_STRIKE, A);
    check(has(DO_STRIKE, 0), "a pad held before \"A\": \"A\" still plays the Ding");
    event(TOUCH_LIFT, 6);
    check(n == 0 && !ctl.setup, "the lift of that pad is no setup tap");
    event(TOUCH_LIFT, A);

    printf("PRD 0013:\n");
    event(TOUCH_STRIKE, A);
    event(TOUCH_STRIKE, 2);
    check(has(DO_STRIKE, 3) && !has(DO_CHOKE, -1) && !ctl.setup, "story 1, F2: \"A\" and pad 3 together: both notes");
    now += 60;
    event(TOUCH_LIFT, 2);
    check(n == 0 && ctl.edit == -1, "F2: its lift is no setup tap");
    now += 40;
    event(TOUCH_STRIKE, 4);
    check(has(DO_STRIKE, 5) && !ctl.setup, "story 2, F2: pad 5 100 ms after \"A\", \"A\" held: its note, no setup");
    event(TOUCH_LIFT, 4);
    damp_a();
    check(has(DO_DAMP, 0), "400 ms on \"A\" damp the Ding");
    tap(0, 60);
    check(ctl.setup && ctl.edit == 0, "story 3, F1: then pad 1 opens the drum menu");
    ctl.drums = 0;
    event(TOUCH_LIFT, A);
    event(TOUCH_STRIKE, A);
    tap(1, 60);
    check(ctl.edit == 1, "story 4, F1: the tap on \"A\" that closes a menu, then pad 2: the bass menu opens at once");
    event(TOUCH_LIFT, A);
    idle(4100);
    event(TOUCH_STRIKE, A);
    n = controls_buttons(1, now, act);
    n = controls_buttons(0, now, act);
    tap(4, 60);
    check(ctl.edit == 4 && !has(DO_STRIKE, -1), "F1: after \"A\" + Vol+, pad 5 at once opens the scale menu");
    ctl.vibration = 0;
    event(TOUCH_LIFT, A);
    idle(4100);

    hold_a(); /* M6: the dial, with "A" held */
    int scale = ctl.scale;
    turn(4, 180, 100, 1);
    release(4);
    check(ctl.scale == scale && ctl.edit == -1 && !ctl.dialing && ctl.dial_pad == -1,
          "the scale has no dial: pad 5 turned changes nothing and opens nothing");

    int root = ctl.root, strikes = turn(5, 225, 135 * 3, 1);
    check(ctl.root == root + 9 && strikes > 0, "F1: pad 6 turned 405 degrees: root +9, and a soft Ding plays");
    release(5);
    turn(5, 225, 45 * 6, 1);
    release(5);
    check(ctl.root == 24, "PRD 0014 F1: the root stops at +24 (D5)");
    ctl.root = -11;
    turn(5, 225, -45 * 3, 1);
    release(5);
    check(ctl.root == -12, "PRD 0014 F1: the root stops at -12 (D2)");
    ctl.root = 0;

    float bpm = ctl.bpm;
    turn(6, 270, 90, 1); /* slow: 1 degree a frame of 2 ms, 30 ms for 15 degrees */
    release(6);
    printf("  tempo dial: slow 90 degrees %.0f -> %.0f BPM\n", (double)bpm, (double)ctl.bpm);
    check(ctl.bpm > bpm + 5.5f && ctl.bpm < bpm + 6.5f, "pad 7 slow: 90 degrees = 6 BPM");
    bpm = ctl.bpm;
    turn(6, 270, 182, 15); /* fast: 15 degrees a frame of 2 ms */
    release(6);
    printf("  fast 180 degrees %.0f -> %.0f BPM\n", (double)bpm, (double)ctl.bpm);
    check(ctl.bpm > bpm + 40.0f && ctl.bpm < bpm + 50.0f,
          "pad 7 fast: 180 degrees = 3 slow steps, then 9 fast (5 BPM): about +48 BPM");

    scale = ctl.scale;
    ring(180);
    ring(180);
    event(TOUCH_STRIKE, 4);
    ring(182); /* a tap with a small move */
    release(4);
    check(ctl.edit == 4 && ctl.scale == scale, "a tap that moves under 15 degrees is still a tap (it opens the scale)");
    turn(0, 0, 60, 1);
    release(0);
    check(!ctl.drums && ctl.edit == 4, "pad 1 turned is no tap: the drums do not start");
    event(TOUCH_LIFT, A);
    check(!ctl.setup, "the end of setup mode");

    /* "Select, then dial free": "A" + tap opens a setting, then turn anywhere without "A". */
    idle(4100);
    hold_a();
    tap(5, 60);
    event(TOUCH_LIFT, A);
    root = ctl.root;
    turn(2, 90, -100, 1);
    check(ctl.root == root - 2 && ctl.edit == 5, "without \"A\": a turn from pad 3 dials the open root");
    release(2);
    int drums = ctl.drums;
    tap(0, 60);
    check(ctl.drums == drums && !has(DO_STRIKE, -1), "a tap in the open setting does nothing, plays no note");
    event(TOUCH_STRIKE, A);
    check(ctl.edit == -1 && !has(DO_STRIKE, 0), "a tap on \"A\" closes the setting, without a Ding");
    event(TOUCH_DAMP, A);
    check(n == 0, "and does not damp");
    event(TOUCH_LIFT, A);
    event(TOUCH_STRIKE, 0);
    check(has(DO_STRIKE, 1), "after it, pad 1 plays its note");
    event(TOUCH_LIFT, 0);

    hold_a();
    tap(5, 60);
    static const int octave_taps[][2] = {{24, -12}, {23, -1}, {14, -10}, {-10, 2}, {-12, 0}};
    for (int k = 0; k < 5; k++) {
        ctl.root = octave_taps[k][0];
        tap(5, 60);
        check(ctl.root == octave_taps[k][1],
              "PRD 0014 F2: a tap goes up one octave, above D5 to the lowest octave of the note (D5 > D2, C#5 > C#3, "
              "E4 > E2, E2 > E3, D2 > D3)");
    }
    tap(6, 60);
    check(ctl.edit == 6 && has(DO_BAND, -1), "pad 7 opens the tempo: the click preview starts (DO_BAND)");
    event(TOUCH_LIFT, A);
    idle(4100);
    check(ctl.edit == -1 && has(DO_BAND, -1), "closing the tempo stops the preview (DO_BAND)");

    /* M8: the ambience menu on pad 3 (PRD 0009), like the drum menu. */
    idle(4100);
    hold_a();
    tap(2, 60);
    check(ctl.edit == 2 && ctl.ambience == 1 && ctl.ambience_pick == 0 && ctl.shown == SHOW_AMBIENCE,
          "story 5, F1: pad 3: opens the ambience menu, the tanpura fades in (PRD 0006)");
    tap(3, 60);
    check(ctl.ambience == 1 && ctl.ambience_pick == 3 && has(DO_AMBIENCE, -1), "in it, pad 4: the overtone drone fades in");
    tap(0, 60);
    check(ctl.ambience == 1 && ctl.ambience_pick == 0 && has(DO_AMBIENCE, -1), "pad 1: crosses over to the tanpura");
    tap(0, 60);
    check(ctl.ambience == 0 && has(DO_AMBIENCE, -1), "pad 1 again (the lit one): fades out");
    tap(6, 60);
    check(ctl.ambience == 1 && ctl.ambience_pick == 6 && ctl.edit == 2, "pad 7: fireside, the menu stays open");
    event(TOUCH_LIFT, A);

    idle(4100); /* M9: the room on pad 8 */
    check(ctl.room == 1 && ctl.room_mix == 36, "the room starts on, at 36 %");
    hold_a();
    tap(7, 60);
    check(ctl.edit == 7 && ctl.room == 1 && has(DO_ROOM, -1) && ctl.shown == SHOW_ROOM, "pad 8 opens the room, on");
    tap(7, 60);
    check(ctl.room == 0 && has(DO_ROOM, -1), "pad 8 again: off");
    tap(7, 60);
    check(ctl.room == 1 && ctl.edit == 7, "and on again, the setting stays open");
    tap(7, 60); /* off */
    event(TOUCH_LIFT, A);
    turn(2, 90, 46, 1);
    check(ctl.room == 1 && ctl.room_mix == 48,
          "without \"A\": a turn of 45 degrees adds 3 steps of 4 % and turns the room on");
    release(2);
    ctl.room_mix = 96;
    turn(2, 90, 46, 1);
    check(ctl.room_mix == 100, "the mix stops at 100 %");
    release(2);

    idle(4100); /* test 19: a chord on pads 2 and 5 moves the ring angle, but in play mode that is no dial */
    ring(45);
    event(TOUCH_STRIKE, 1);
    for (float d = 45; d <= 180; d += 15)
        ring(d);
    event(TOUCH_STRIKE, 4);
    check(!ctl.dialing && has(DO_STRIKE, 5) && ctl.edit == -1, "a chord in play mode is no dial (no setup lights)");
    release(1);
    event(TOUCH_LIFT, 4);

    /* M10: the settings over a power cycle. */
    ctl.scale = 5, ctl.root = -7, ctl.bpm = 123.4f, ctl.room = 0, ctl.room_mix = 72, ctl.vibration = 2, ctl.sound = 3;
    ctl.drums = 1, ctl.drum_pattern = 6, ctl.bass = 1, ctl.bass_pattern = 3, ctl.ambience = 1, ctl.ambience_pick = 7;
    ctl.volume = 55;
    struct controls_saved sv, bad;
    controls_save(&sv);
    controls_init(now);
    check(controls_restore(&sv, now) && sv.version == 2 && sv.drums && sv.bass && sv.ambience && ctl.scale == 5 &&
              ctl.root == -7 && ctl.bpm > 123.35f && ctl.bpm < 123.45f && ctl.room == 0 && ctl.room_mix == 72 &&
              ctl.vibration == 2 && ctl.drums == 0 && ctl.drum_pattern == 6 && ctl.bass == 0 && ctl.bass_pattern == 3 &&
              ctl.ambience == 0 && ctl.ambience_pick == 7 && ctl.volume == 55 && ctl.sound == 3,
          "F8: saved and restored: every setting comes back; drums, bass and ambience off, their picks stay");
    hold_a();
    tap(0, 60);
    check(ctl.drums == 1 && ctl.drum_pattern == 6 && ctl.beat_ms == now, "story 8: \"A\" + pad 1: the last drum pattern");
    event(TOUCH_LIFT, A);
    hold_a();
    tap(2, 60);
    check(ctl.ambience == 1 && ctl.ambience_pick == 7 && has(DO_AMBIENCE, -1), "story 9: \"A\" + pad 3: the night again");
    event(TOUCH_LIFT, A);
    event(TOUCH_STRIKE, A);
    event(TOUCH_LIFT, A);
    ctl.volume = 100;
    controls_save(&sv);
    controls_restore(&sv, now);
    check(ctl.volume == VOLUME_START_MAX, "a saved volume of 100 % comes back at 60 %");
    bad = sv;
    bad.version = CONTROLS_SAVED_VERSION + 1;
    controls_init(now);
    check(!controls_restore(&bad, now) && ctl.scale == 3 && ctl.room == 1 && ctl.sound == 0,
          "an unknown version: the defaults stay (Kurd, PRD 0028 F14)");
    memset(&bad, 0xFF, sizeof bad);
    bad.version = CONTROLS_SAVED_VERSION;
    bad.root = 100;
    controls_restore(&bad, now);
    check(ctl.scale == 7 && ctl.root == 24 && ctl.bpm == TEMPO_MAX && ctl.room_mix == 100 && ctl.vibration == 3 &&
              ctl.drum_pattern == 7 && ctl.ambience_pick == 7 && ctl.volume == VOLUME_START_MAX && ctl.sound == 0,
          "values out of range are clamped; a sound out of range is the handpan (PRD 0007 F7)");
    bad.root = -100;
    controls_restore(&bad, now);
    check(ctl.root == -12, "PRD 0014 F3: a root below D2 loads as D2");
    ctl.root = 24;
    controls_save(&sv);
    ctl.root = 0;
    controls_restore(&sv, now);
    check(ctl.root == 24, "PRD 0014 F3: a root of +24 (D5) comes back");

    /* PRD 0006: the tap that opens the drum, bass or ambience menu turns that sound off or on. */
    controls_init(now);
    ctl.bass = 1, ctl.bass_pattern = 2;
    scale = ctl.scale, root = ctl.root, bpm = ctl.bpm;
    int room = ctl.room, room_mix = ctl.room_mix;
    hold_a();
    tap(1, 60);
    check(ctl.edit == 1 && ctl.bass == 0 && ctl.bass_pattern == 2 && has(DO_PATTERN, -1) && ctl.shown == SHOW_BASS,
          "story 1, F2: \"A\" + pad 2 opens the bass menu and turns the bass off");
    check(ctl.scale == scale && ctl.root == root && ctl.bpm == bpm && ctl.room == room && ctl.room_mix == room_mix,
          "F5: the scale, root, tempo and room do not change");
    tap(4, 60);
    check(ctl.bass == 1 && ctl.bass_pattern == 4 && has(DO_PATTERN, -1), "story 1, F4: then pad 5 plays bass pattern 5");
    tap(4, 60);
    check(ctl.bass == 0 && ctl.edit == 1, "F4: pad 5 again (the lit one): off, the menu stays open");
    tap(1, 60);
    check(ctl.bass == 1 && ctl.bass_pattern == 1 && ctl.edit == 1, "F4: in the open menu pad 2 picks pattern 2");
    event(TOUCH_LIFT, A);
    event(TOUCH_STRIKE, A);
    check(ctl.edit == -1, "a tap on \"A\" closes the menu");
    ctl.bass_pattern = 2;
    tap(1, 60);
    check(ctl.edit == 1 && ctl.bass == 0, "\"A\" + pad 2 again: it toggles again (off)");
    event(TOUCH_LIFT, A);
    event(TOUCH_STRIKE, A);
    check(ctl.edit == -1 && ctl.bass == 0, "story 2: the menu closes, the bass stays off");
    tap(1, 60);
    check(ctl.bass == 1 && ctl.bass_pattern == 2 && has(DO_PATTERN, -1), "F2: off to on brings back bass pattern 3");
    event(TOUCH_LIFT, A);
    hold_a();

    ctl.drums = 0, ctl.drum_pattern = 3;
    uint32_t beat0 = ctl.beat_ms;
    now += 300;
    tap(0, 60);
    check(ctl.edit == 0 && ctl.drums == 1 && ctl.drum_pattern == 3 && has(DO_PATTERN, -1) && ctl.shown == SHOW_DRUMS,
          "story 3, F1: \"A\" + pad 1 turns the drums on with their last pattern 4");
    check(ctl.beat_ms == beat0, "PRD 0009 F6: the bass plays, the drums join without a restart");
    tap(3, 60);
    check(ctl.drums == 0 && ctl.drum_pattern == 3 && has(DO_PATTERN, -1), "story 3, F4: pad 4 (the lit one): off");
    event(TOUCH_LIFT, A);
    hold_a();

    ctl.ambience = 1, ctl.ambience_pick = 0;
    tap(2, 60);
    check(ctl.edit == 2 && ctl.ambience == 0 && has(DO_AMBIENCE, -1) && ctl.shown == SHOW_AMBIENCE,
          "story 4, F3: \"A\" + pad 3 fades the tanpura out");
    tap(3, 60);
    check(ctl.ambience == 1 && ctl.ambience_pick == 3 && has(DO_AMBIENCE, -1), "story 4: pad 4 fades the overtone drone in");
    event(TOUCH_LIFT, A);
    hold_a();
    tap(2, 60);
    check(ctl.ambience == 0 && ctl.ambience_pick == 3, "F3: \"A\" + pad 3 again: the overtone drone fades out");
    tap(5, 60);
    check(ctl.ambience == 1 && ctl.ambience_pick == 5, "F4: in the open menu pad 6 picks ambience 6");
    event(TOUCH_LIFT, A);
    hold_a();

    scale = ctl.scale;
    tap(4, 60);
    check(ctl.edit == 4 && ctl.scale == scale && n == 0, "F5: \"A\" + pad 5 opens the scale menu, no change");
    event(TOUCH_LIFT, A);
    hold_a();
    tap(6, 60);
    drums = ctl.drums;
    tap(0, 60);
    check(ctl.edit == 0 && ctl.drums == !drums && has(DO_BAND, -1) && has(DO_PATTERN, -1),
          "from the open tempo, \"A\" + pad 1 stops the click preview and toggles the drums");
    event(TOUCH_LIFT, A);

    /* PRD 0008: drones on pads 1-4, natural sounds on 5-8, one at a time; the lights; old saves. */
    controls_init(now);
    uint8_t rgb[3];
    int violet = 1, green = 1;
    hold_a();
    tap(2, 60);
    check(ctl.edit == 2 && ctl.ambience == 1 && ctl.ambience_pick == 0 && has(DO_AMBIENCE, -1),
          "story 1, F1: \"A\" + pad 3, then the tanpura (pad 1) fades in");
    for (int p = 0; p < 8; p++) {
        controls_menu_light(SHOW_AMBIENCE, p, rgb);
        int bright = rgb[0] + rgb[1] + rgb[2] > 200;
        if (p < 4)
            violet &= rgb[2] > rgb[1] && rgb[0] > rgb[1] && bright == (p == 0);
        else
            green &= rgb[1] > rgb[0] && rgb[1] > rgb[2] && !bright;
    }
    check(violet && green, "F6: pads 1-4 violet, 5-8 green, dim; the tanpura (pad 1) bright");
    tap(6, 60);
    check(ctl.ambience == 1 && ctl.ambience_pick == 6 && has(DO_AMBIENCE, -1) && ctl.edit == 2,
          "story 2, F2: pad 7 crosses over from the tanpura to the fireside");
    controls_menu_light(SHOW_AMBIENCE, 6, rgb);
    int lit = rgb[1] > 200 && rgb[1] > rgb[0] && rgb[1] > rgb[2];
    controls_menu_light(SHOW_AMBIENCE, 0, rgb);
    check(lit && rgb[0] + rgb[1] + rgb[2] < 60, "story 2, F6: pad 7 bright green, pad 1 dim violet");
    tap(6, 60);
    int dim = 1;
    for (int p = 0; p < 8; p++) {
        controls_menu_light(SHOW_AMBIENCE, p, rgb);
        dim &= rgb[0] + rgb[1] + rgb[2] < 60;
    }
    check(ctl.ambience == 0 && dim, "F6: pad 7 again: off, all pads dim");
    event(TOUCH_LIFT, A);
    hold_a();
    ctl.ambience = 1, ctl.ambience_pick = 7;
    tap(2, 60);
    check(ctl.ambience == 0 && ctl.ambience_pick == 7, "story 6: \"A\" + pad 3: the night fades out");
    event(TOUCH_LIFT, A);
    hold_a();
    tap(2, 60);
    check(ctl.ambience == 1 && ctl.ambience_pick == 7 && has(DO_AMBIENCE, -1), "story 6: and in again");
    event(TOUCH_LIFT, A);
    hold_a();

    ctl.ambience = 1, ctl.ambience_pick = 1;
    controls_save(&sv);
    controls_init(now);
    check(sv.version == 2 && controls_restore(&sv, now) && ctl.ambience == 0 && ctl.ambience_pick == 1,
          "F7, PRD 0009 F8: the shruti box is saved (layout version 2) and comes back as the pick, off");
    static const int old_to_new[8] = {4, 4, 5, 5, 7, 6, 7, 7}; /* rain, drops, waterfall, ocean, wind, fire, night, forest */
    int mapped = 1;
    for (int k = 0; k < 8; k++)
        for (int on = 0; on < 2; on++) {
            bad = sv;
            bad.version = 1;
            bad.ambience = (uint8_t)on;
            bad.ambience_pick = (uint8_t)k;
            controls_init(now);
            mapped &= controls_restore(&bad, now) && ctl.ambience_pick == old_to_new[k] && ctl.ambience == 0;
        }
    check(mapped, "story 8, F7: an old save maps to the new pads (rain to water drops), off at power-on");

    /* PRD 0007: the sound menu on pad 4. */
    printf("PRD 0007:\n");
    controls_init(now);
    check(ctl.sound == 0, "the first start: sound 1, the handpan");
    hold_a();
    event(TOUCH_STRIKE, 3);
    check(has(DO_CHOKE, 0) && ctl.setup, "\"A\" + pad 4 chokes the Ding");
    now += 60;
    event(TOUCH_LIFT, 3);
    check(ctl.edit == 3 && ctl.sound == 0 && n == 0 && ctl.shown == SHOW_SOUND,
          "story 1, F1: \"A\" + pad 4 opens the sound menu and changes nothing");
    tap(1, 60);
    check(ctl.sound == 1 && n == 2 && act[0].type == DO_SOUND && act[1].type == DO_STRIKE && act[1].note == 0 &&
              act[1].strength == 0.3f && ctl.edit == 3,
          "story 1, F2: pad 2 picks the singing bowl, then a soft Ding (0.3) in it; the menu stays open");
    tap(1, 60);
    check(ctl.sound == 1 && has(DO_STRIKE, 0), "F2: a tap on the lit pad plays the preview again");
    tap(3, 60);
    check(ctl.sound == 3 && ctl.edit == 3, "pad 4 in the open menu picks sound 4 (the kalimba)");
    event(TOUCH_LIFT, A);
    tap(4, 60);
    check(ctl.sound == 4 && has(DO_STRIKE, 0) && ctl.edit == 3, "story 2, F2: without \"A\", pad 5 picks the marimba");
    int mix = ctl.room_mix, moved = turn(6, 270, 90, 1);
    check(moved == 0 && ctl.sound == 4 && ctl.room_mix == mix && ctl.edit == 3,
          "F1: a turn in the open sound menu does nothing");
    release(6);
    event(TOUCH_STRIKE, A);
    check(ctl.edit == -1 && !has(DO_STRIKE, -1), "F3: a tap on \"A\" closes the menu, no Ding");
    now += 60;
    event(TOUCH_LIFT, A);
    hold_a();
    tap(3, 60);
    event(TOUCH_LIFT, A);
    idle(4100);
    check(ctl.edit == -1 && ctl.sound == 4, "story 2, F3: 4 s without a touch close the sound menu");
    hold_a();
    moved = turn(3, 135, 90, 1);
    check(moved == 0 && ctl.edit == -1, "F1: \"A\" held and a turn from pad 4: no dial");
    release(3);
    event(TOUCH_LIFT, A);
    idle(4100);

    controls_save(&sv);
    check(sv.version == 2 && sv.sound == 4, "F7: the sound in the spare byte, layout version 2");
    controls_init(now);
    check(controls_restore(&sv, now) && ctl.sound == 4, "story 5, F7: the sound comes back after a power cycle");
    bad = sv;
    bad.sound = 0;
    bad.version = 1;
    controls_init(now);
    check(controls_restore(&bad, now) && ctl.sound == 0, "story 3, F7: an old save (spare byte 0) gives the handpan");

    /* PRD 0014 F4: the root gauge, one color an octave, white on each D. */
    static const struct {
        int root;
        const char *ring;
    } gauge[] = {{-12, "w......."}, {-6, "bbbb...."}, {0, "wbbbbbbb"}, {6, "oooobbbb"},
                 {12, "wooooooo"}, {21, "mmmmmmoo"}, {24, "wmmmmmmm"}};
    for (int k = 0; k < (int)(sizeof gauge / sizeof gauge[0]); k++) {
        char ring[9] = {0};
        ctl.root = gauge[k].root;
        for (int p = 0; p < 8; p++) {
            uint8_t c[3];
            controls_root_light(p, c);
            ring[p] = hue(c);
        }
        char what[96];
        snprintf(what, sizeof what, "PRD 0014 F4: root %+d: %s (got %s)", gauge[k].root, gauge[k].ring, ring);
        check(strcmp(ring, gauge[k].ring) == 0, what);
    }

    printf(fail ? "FAIL\n" : "all checks passed\n");
    printf("PRD 0017:\n");
    for (int p = 0; p <= A; p++)
        touch_pads[p] = (struct touch_pad){0};
    controls_init(now);
    hold_a();
    check(ctl.ready && ctl.ready_ms == now, "story 1, F1: \"A\" alone, damped: the flash");
    tap(0, 60);
    check(ctl.edit == 0, "story 1: then pad 1 opens the drum menu");
    event(TOUCH_LIFT, A);
    check(!ctl.ready, "F2: one flash per touch on \"A\": its lift ends it");
    ctl.drums = 0;
    event(TOUCH_STRIKE, A);
    damp_a();
    check(!ctl.ready, "F3: the touch on \"A\" that closed a menu: no flash (setup was ready at once)");
    event(TOUCH_LIFT, A);
    event(TOUCH_STRIKE, A);
    event(TOUCH_STRIKE, 2);
    damp_a();
    check(!ctl.ready, "story 3, F3: \"A\" and pad 3 held: no flash");
    event(TOUCH_LIFT, 2);
    event(TOUCH_LIFT, A);
    event(TOUCH_STRIKE, A);
    n = controls_buttons(1, now, act);
    damp_a();
    check(!ctl.ready, "story 4, F3: \"A\" and Vol+ held: no flash");
    n = controls_buttons(0, now, act);
    event(TOUCH_LIFT, A);
    ctl.vibration = 0;

    return fail;
}
