/* PRD 0003, M2 to M7: play mode, setup mode, the dial and the band. The 8 pads and "A" play the handpan. In touch.c:
 * the larger of the first two frames sets the strength, the outer sensors against the inner one the position
 * (middle round, edge bright), a finger that stays 400 ms damps the note, and on a seam the stronger pad plays.
 * A knock on the side of the body plays the bump, a knock from below the tak (bump.c, PRD 0010). Turned over past
 * its side, the Orba plays a rain stick until its grains run out; turned back, they run back (rainstick.c, PRD 0011). "A" held plus a pad or a volume button chokes the Ding and opens
 * setup mode (controls.c, the pads of PRD 0009): 1 / 2 / 3 / 5 / 6 / 7 / 8 the settings, 4 the sound (PRD 0007);
 * "A" + Vol+ / Vol- the vibration (off at the first start; M10: each played note pulses, lower and harder notes
 * stronger and longer). The band (M7): the drum and bass patterns of the menus (drums.c, bass.c), playing while the
 * drums or the bass are on, no play button (PRD 0009); a note on beat 1 or 3 moves the bass root.
 * Settings (M6 to M9): "A" + tap on pad 1 (drums), 2 (bass), 3 (ambience), 4 (sound), 5 (scale), 6 (root), 7 (tempo) or
 * 8 (room) opens one until a tap on "A" or 4 s without a touch. The tap that opens the drum, bass or ambience menu
 * turns it off or on (PRD 0006). The menus: a tap on pad k picks pattern, scale or ambience k (the lit drum or bass
 * pattern or ambience again: off). The ambience menu (PRD 0008): 4 drones on pads 1-4 (violet), on the root and its
 * fifth, louder and brighter when you play hard; 4 natural sounds on pads 5-8 (green); one at a time, dry. The sound
 * menu (pad 4, PRD 0007, amber): pad k picks sound k for the notes and the bass and strikes a soft Ding in it; a
 * ringing note keeps its sound. Root, tempo: more taps with "A" held step it
 * (root +1, tap tempo); with "A" released, a finger turned anywhere on the ring dials it (dial.c). The tempo
 * plays the click as a preview while the band is off. Room (pad 8, M9): the tap that opens it turns it on, more
 * taps off and on; the dial sets the mix of the reverb on the handpan and the hand drum (room.c; PRD 0018: no echo).
 * Play mode lights: a warm glow that pulses lightly with the clock; a played pad lights amber and fades back.
 * Vol+ / Vol- show the volume as a ring gauge for 1.5 s; held alone, they repeat (M10).
 * Settings (M10): loaded at power-on (the volume at most 60 %), saved 5 s after the last change and at the end
 * (settings.c, flash sector 4). A save that must erase a full sector (one in 1,024) waits for the end of the run.
 * Vol+ / Vol- set the volume. power_task runs once a second (charges on USB, ADR 0005).
 * PRD 0025: a USB host (phone, Mac) plays music into the Orba (usb.c, uac.c); while it has the stream open, the
 * charger stays off (F13) and the battery counts as without USB.
 * PRD 0004 (daily.c): Vol+ and Vol- together show the charge level for 2 s (white on battery, red when low, amber
 * charging, green full). At the start the pads light up one by one in the zig-zag, from the lowest note. Below 3.75 V on battery pad 8 stays dim red. The power button,
 * 10 minutes without a touch on battery (the last 10 s fade, a touch cancels) and an empty battery turn off cleanly:
 * the sound and the lights fade, the settings are saved, then power_off. An empty battery at power-on: pad 8 blinks
 * red for 3 s, then off.
 * Builds (Makefile): play (image 30) is the test build: after 10 minutes, or both volume buttons held 2 s, into DFU
 * (off on battery); a fault jumps into DFU. orba (40) is the daily image (DAILY): no end, the watchdog restarts a
 * hang, a fault restarts the image, and after 3 restarts in a row (each within a minute of the start) it blinks
 * magenta for 5 s and stays off. orba_fault (41) and orba_hang (42) crash on purpose 20 s after each start; after the
 * third they enter DFU instead, so the status block can be read (restarts, crash, fault_pc).
 * Status block: debug[0] touches, [1] touch-to-sound max (us, first frame read to the audio out), [2] its average,
 * [3] longest main-loop pass without the battery check (us): the most a frame waits to be read, [4] longest pass
 * with the battery check (us), [5] battery (mV), [6] volume, [7] bumps from the side, [8] knocks dropped after a touch,
 * [9] largest shake without a bump or tak (mg), [10] IMU WHO_AM_I, [11] longest gap between two CapSense frames (us),
 * [12] gaps over 5 ms (the chip sends a frame every 0.5-3.9 ms, PRD 0002 M6), [13] seconds with the charger on,
 * [14] seconds on USB (F13), [15] largest dial jump between two frames (0.1 degree), [16] dial steps,
 * [17] notes that moved the bass root (M7), [18] the band level at the end (-0.1 dB, 0..80), [19..23] the cycles of
 * the slowest audio block per part (drums and bass, ambience, handpan, room, limiter), [24..28] the slowest of each
 * part on its own (M9), [29] settings saves, [30] failed saves, [31] 1 = settings loaded at power-on (M10),
 * [32] battery at the start, before the charger can run (mV, PRD 0004 F8), [33..40] the slowest ambience part while
 * only sound 1..8 of the pad 6 menu plays (cycles, PRD 0008 M4), [41] the same in a crossfade of two, [42] taks
 * (PRD 0010), [43] rains to the pad face (low 16 bits) and back (high 16 bits), [44] unused (was an angle that
 * showed only the start of each rain, PRD 0011): PRD 0025, music frames lost (underruns and overruns, low 16 bits) and
 * seconds with the music stream open (high 16 bits).
 * Log (build/device/log_30.csv): one record per touch, at the lift, and one per shake above 0.8 g (pad 10:
 * first = peak in mg, second = bump or tak strength x 1000, 0 = none; contact_ms = time above 0.8 g; at the peak,
 * the change from rest on X, Y, Z in mg: inner, o_prev, o_next, and their signs: center bit 0, 1, 2 set = negative;
 * flags bit 2 = a tak); and every 250 ms the rain stick (pad 11: first = angle in 0.1 degree, second = share of the
 * grains on the pad face x 1000, peak = grains a second). */
#include "ambience.h"
#include "audio.h"
#include "bass.h"
#include "board.h"
#include "bump.h"
#include "capsense.h"
#include "controls.h"
#include "daily.h"
#include "dial.h"
#include "drums.h"
#include "handdrum.h"
#include "handpan.h"
#include "imu.h"
#include "leds.h"
#include "power.h"
#include "rainstick.h"
#include "room.h"
#include "settings.h"
#include "touch.h"
#include "uac.h"
#include "usb.h"

#define RUN_MS (10u * 60000u)
#define HOLD_MS 2000u
#define CYCLES_PER_US 216u
#define BLOCK_US 1333u
#define LED_MS 20u
#define SHAKE_G 0.8f
#define BUMP_PAD 10
#define RAIN_PAD 11
#define RAIN_LOG_MS 250u
#define PULSE_MS 30u   /* the shortest pulse Frederik felt (PRD 0002 M7); a hard note pulses up to 50 ms */
#define PULSE_MIN 20.0f /* % duty where the motor is first felt */
#define SAVE_MS 5000u
#define SHOW_MS 1500u
#define BATTERY_SHOW_MS 2000u
#define READY_MS 250u       /* PRD 0017 F2: the flash when "A" alone is damped */
#define READY_WHITE 64.0f   /* its peak, about 25 % white over the play glow */
#define INTRO_STEP_MS 90u /* the start: one pad of the zig-zag after the other */
#define CLEAN_RUN_MS 60000u /* a run this long without a crash ends a series of restarts */
#define CRASH_LIMIT 3
#define CRASH_AT_MS 20000u
#ifndef DAILY
#define IMAGE 30
#elif defined CRASH_TEST
#define IMAGE (40 + CRASH_TEST)
#else
#define IMAGE 40
#endif

struct rec {
    uint32_t ms;
    uint16_t first, second, peak, inner, o_prev, o_next, center, contact_ms, latency_us;
    uint8_t pad;   /* 1..8, 9 = "A" */
    uint8_t flags; /* bit 0 damped, bit 1 dropped (a touch on a seam, a knock right after a touch), bit 2 tak */
    uint8_t gesture, stroke; /* PRD 0018, with a drum: the gesture (low 8 bits) and its stroke, as hd_pads */
    uint16_t area, centre;
};

struct lamp {
    int waiting;
    uint32_t t_frame, t_strike, latency_us;
    float glow; /* amber share of the pad LED */
};

static struct lamp lamp[TOUCH_PADS];
static uint32_t latency_sum, latency_count, last_touch, pulse_until;
static int drum_mode; /* PRD 0018: a hand drum is picked (the sound menu's pads 6-8) */
static struct touch_event drum_ev[TOUCH_EVENTS]; /* this frame's strikes that controls.c lets play */
static int drum_n;
static struct {
    int stroke; /* +3 muted, -1 none */
    uint32_t pads, t;
} drum_light = {-1, 0, 0};
static const uint8_t vibration_duty[4] = {0, 30, 65, 100}; /* PRD 0002 M7: felt from 20 %, three clear levels */

/* One color per scale (PRD 0003, Scales), in its order. */
static const uint8_t scale_color[8][3] = {{255, 200, 0},  {0, 160, 160}, {0, 200, 40}, {255, 120, 0},
                                          {0, 60, 255},   {255, 60, 140}, {150, 0, 255}, {255, 0, 0}};

/* weight 0..1 scales the duty from the felt minimum to the top of the vibration level. */
static void pulse(uint32_t now, uint32_t ms, float weight)
{
    if (!ctl.vibration)
        return;
    float top = vibration_duty[ctl.vibration];
    motor((uint32_t)(PULSE_MIN + (top - PULSE_MIN) * weight + 0.5f));
    pulse_until = now + ms;
}

/* A played note: harder and lower is stronger; the Ding at full strength gets the top duty, the highest tonefield
 * about half of it. */
static void pulse_note(uint32_t now, int note, float strength)
{
    float low = 1.0f - 0.02f * (float)(handpan_midi(note) - handpan_midi(0));
    pulse(now, PULSE_MS + (uint32_t)(20.0f * strength), strength * low);
}

/* The settings of the last save and the last change (PRD 0003 F9). */
static struct controls_saved saved, seen;
static uint32_t seen_ms;

/* A full sector needs an erase: a stall without flash reads (ADR 0011), so the audio would repeat one block as a buzz.
 * While playing that save waits for the end of the run, which is muted. */
static void save_settings(int muted)
{
    if (!memcmp(&seen, &saved, sizeof seen) || (!muted && settings_full()))
        return;
    int err = settings_save(&seen, sizeof seen);
    STATUS->debug[29]++;
    STATUS->debug[30] += err != 0;
    if (!err)
        saved = seen;
}

static void watch_settings(uint32_t now)
{
    struct controls_saved s;
    controls_save(&s);
    if (memcmp(&s, &seen, sizeof s)) {
        seen = s;
        seen_ms = now;
    }
    if (now - seen_ms >= SAVE_MS)
        save_settings(0);
}

/* The band: the drum pattern (or none, so the clock runs for the bass) and the bass pattern that are on; off while
 * both are off. A start or a tapped tempo (ctl.beat_ms set to now) restarts it at beat 1; a pattern change does not.
 * While the tempo setting is open and the band is off, the click plays as a preview. */
static int band_on; /* 0 off, 1 the band, 2 the tempo preview */

static void band(uint32_t now)
{
    int want = ctl.drums || ctl.bass ? 1 : ctl.edit == 6 ? 2 : 0;
    if (!want) {
        drums_stop();
        band_on = 0;
        return;
    }
    int drums = want == 2 ? DRUMS_CLICK : ctl.drums ? ctl.drum_pattern + 1 : DRUMS_SILENT;
    if (want != band_on || ctl.beat_ms == now) {
        drums_play(drums, ctl.bpm);
        ctl.beat_ms = now;
    } else {
        drums_pattern(drums);
        drums_tempo(ctl.bpm);
    }
    bass_pattern(want == 1 && ctl.bass ? ctl.bass_pattern : -1);
    band_on = want;
}

/* PRD 0018 F2, F12: pads 6-8 of the sound menu are the hand drums; the band's bass then plays the handpan sound,
 * low roots and high notes that walk the scale (PRD 0021). */
static void set_sound(void)
{
    drum_mode = ctl.sound >= HANDPAN_SOUNDS;
    handpan_sound(drum_mode ? 0 : ctl.sound);
    bass_drum_mode(drum_mode);
    if (drum_mode)
        drums_hand_drum(ctl.sound - HANDPAN_SOUNDS);
}

/* PRD 0018 F9, F10: a stroke pulses (the bass soft and long, the slap short and hard) and lights its pads. */
static void apply_drum(const struct hd_action *a, int n, uint32_t now)
{
    static const float weight[HAND_STROKES] = {0.6f, 0.8f, 1.0f}, ms[HAND_STROKES] = {60, 40, 25};
    for (int i = 0; i < n; i++) {
        if (a[i].type == HD_CHOKE) {
            drums_hand_choke(a[i].stroke);
            continue;
        }
        drums_hand(a[i].stroke, a[i].muted, a[i].strength);
        struct lamp *l = &lamp[a[i].pad];
        l->waiting = 1;
        l->t_strike = DWT_CYCCNT;
        l->latency_us = 0;
        pulse(now, (uint32_t)ms[a[i].stroke],
              weight[a[i].stroke] * (0.4f + 0.6f * a[i].strength) * (a[i].muted ? 0.6f : 1.0f));
        drum_light.stroke = a[i].stroke + 3 * a[i].muted;
        drum_light.pads = a[i].stroke == HAND_BASS ? 0xFFu : a[i].pads & 0xFFu;
        drum_light.t = now;
    }
}

static void apply(const struct action *a, int n, uint32_t now)
{
    for (int i = 0; i < n; i++) {
        int note = a[i].note, p = note == 0 ? CAP_CENTER : note - 1;
        struct lamp *l = &lamp[p];
        switch (a[i].type) {
        case DO_STRIKE:
            if (drum_mode && touch_pads[p].on && touch_pads[p].frames == 2) { /* handdrum.c makes the stroke */
                if (drum_n < TOUCH_EVENTS)
                    drum_ev[drum_n++] = (struct touch_event){TOUCH_STRIKE, (uint8_t)p, a[i].strength, 0};
                drums_follow(a[i].strength);
                ambience_follow(a[i].strength);
                STATUS->pads_seen |= 1u << p;
                break;
            }
            if (drum_mode && ctl.edit == 3) { /* F11: a new drum strikes a soft tone */
                drums_hand(HAND_TONE, 0, a[i].strength);
                break;
            }
            handpan_strike(note, a[i].strength, a[i].position);
            if (touch_pads[p].on && touch_pads[p].frames == 2) { /* a touch, not the soft Ding of the root dial */
                l->waiting = 1;
                l->t_strike = DWT_CYCCNT;
                l->latency_us = 0;
                drums_follow(a[i].strength); /* the band follows the rolling average of how loud you play */
                ambience_follow(a[i].strength); /* the drone too, more slowly (PRD 0008 F4) */
                pulse_note(now, note, a[i].strength);
                if (band_on == 1 && ctl.bass) {
                    int before = bass_root();
                    bass_follow(drums_position(), handpan_midi(note));
                    STATUS->debug[17] += (uint32_t)(bass_root() != before);
                }
            }
            l->glow = 0.3f + 0.7f * a[i].strength;
            STATUS->pads_seen |= 1u << p;
            break;
        case DO_DAMP:
            if (!drum_mode)
                handpan_damp(note);
            break;
        case DO_CHOKE:
            handpan_choke(0);
            for (int k = 0; drum_mode && k < HAND_STROKES; k++) /* F12: setup opens */
                drums_hand_choke(k);
            break;
        case DO_TUNE:
            handpan_tune(ctl.scale, ctl.root);
            bass_key(handpan_midi(0), handpan_steps(ctl.scale));
            ambience_root(handpan_midi(0));
            break;
        case DO_TEMPO:
            drums_tempo(ctl.bpm);
            break;
        case DO_ROOM:
            room_set(ctl.room, (float)ctl.room_mix / 100.0f);
            break;
        case DO_SOUND:
            set_sound();
            break;
        case DO_AMBIENCE:
            if (ctl.ambience)
                ambience_play(ctl.ambience_pick);
            else
                ambience_stop();
            break;
        default: /* DO_BAND, DO_PATTERN */
            band(now);
        }
    }
}

static struct {
    int on, dropped, tak;
    uint32_t t, last;
    float peak, strength, d[3];
} shake;

static void read_pads(const struct cap_frame *f, uint32_t now, uint32_t t_frame)
{
    uint16_t s[8][3];
    struct touch_event ev[TOUCH_EVENTS];
    for (int i = 0; i < 24; i++)
        s[capsense_pad(i)][i % 3] = f->signal[i];
    static uint32_t last_frame;
    uint32_t gap = (t_frame - last_frame) / CYCLES_PER_US;
    last_frame = t_frame;
    if (gap < 50000 && gap > STATUS->debug[11]) /* below the 50 ms timeout read */
        STATUS->debug[11] = gap;
    STATUS->debug[12] += gap > 5000 && gap < 50000;
    int n = touch_frame(s, f->signal[24], now, ev);
    dial_frame(s);
    for (int p = 0; p < TOUCH_PADS; p++)
        if (touch_pads[p].on && touch_pads[p].frames == 1) {
            lamp[p].t_frame = t_frame; /* touch-to-sound counts from the first frame */
            last_touch = now;
        }
    struct action act[CONTROL_ACTIONS];
    drum_n = 0;
    apply(act, controls_touch(ev, n, now, act), now);
    int k = controls_dial(now, act);
    STATUS->debug[16] += (uint32_t)(k > 0);
    if ((uint32_t)(dial.jump * 10.0f) > STATUS->debug[15])
        STATUS->debug[15] = (uint32_t)(dial.jump * 10.0f);
    apply(act, k, now);
    if (drum_mode) { /* PRD 0018: the strikes controls.c let play, the centre signal, the contact area */
        uint32_t area = 0;
        for (int i = 0; i < CAP_SENSORS; i++)
            area += f->signal[i];
        struct hd_action hd[HD_ACTIONS];
        apply_drum(hd, handdrum_frame(drum_ev, drum_n, f->signal[24], area, now, hd), now);
    }
    for (int i = 0; i < n; i++) {
        int p = ev[i].pad, note = p == CAP_CENTER ? 0 : p + 1;
        struct touch_pad *t = &touch_pads[p];
        struct lamp *l = &lamp[p];
        if (ev[i].type == TOUCH_LIFT) {
            const struct hd_pad *h = &hd_pads[p];
            struct rec r = {t->t_on, t->first, t->second, t->peak, t->inner, t->o_prev, t->o_next, t->center,
                            (uint16_t)(now - t->t_on), (uint16_t)l->latency_us, (uint8_t)(note == 0 ? 9 : note),
                            (uint8_t)(t->damped | t->seam << 1), drum_mode ? h->gesture : 0,
                            drum_mode ? h->stroke : 0, drum_mode ? h->area : 0, drum_mode ? h->centre : 0};
            log_add(&r);
            STATUS->debug[0]++;
        }
    }
}

static void measure_latency(void)
{
    uint32_t fill = audio_fill_cycles;
    for (int p = 0; p < TOUCH_PADS; p++) {
        struct lamp *l = &lamp[p];
        if (!l->waiting || (int32_t)(fill - l->t_strike) <= 0)
            continue;
        l->waiting = 0;
        l->latency_us = (fill - l->t_frame) / CYCLES_PER_US + BLOCK_US;
        latency_sum += l->latency_us;
        latency_count++;
        if (l->latency_us > STATUS->debug[1])
            STATUS->debug[1] = l->latency_us;
        STATUS->debug[2] = latency_sum / latency_count;
    }
}

static void read_imu(uint32_t now)
{
    int16_t raw[3];
    if (!imu_accel(raw))
        return;
    float g[3];
    struct bump b;
    for (int i = 0; i < 3; i++)
        g[i] = (float)raw[i] * (IMU_MG_PER_LSB / 1000.0f);
    rainstick_gravity(g);
    STATUS->debug[43] = rain.to_face | rain.back << 16;
    static uint32_t next_rain_log;
    if (now >= next_rain_log) {
        next_rain_log = now + RAIN_LOG_MS;
        struct rec rec = {.ms = now, .first = (uint16_t)(rain.angle * 10.0f), .second = (uint16_t)(rain.s * 1000.0f),
                          .peak = (uint16_t)rain.grains, .pad = RAIN_PAD};
        log_add(&rec);
    }
    float r = bump_sample(g, now, last_touch, &b);
    if (b.change > SHAKE_G) {
        if (!shake.on) {
            shake.on = 1;
            shake.dropped = shake.tak = 0;
            shake.t = now;
            shake.peak = shake.strength = 0;
        }
        shake.last = now;
        if (b.change > shake.peak) {
            shake.peak = b.change;
            for (int i = 0; i < 3; i++)
                shake.d[i] = b.d[i];
        }
    }
    if (r > 0) {
        if (b.below)
            handpan_tak(r);
        else
            handpan_bump(r, !drum_mode);
        shake.strength = r;
        shake.tak = b.below;
        STATUS->debug[b.below ? 42 : 7]++;
    } else if (r < 0) {
        shake.dropped = 1;
        STATUS->debug[8]++;
    }
    if (shake.on && now - shake.last > 40) {
        shake.on = 0;
        uint16_t mg = (uint16_t)(shake.peak * 1000.0f), axis[3], sign = 0;
        for (int i = 0; i < 3; i++) {
            axis[i] = (uint16_t)(__builtin_fabsf(shake.d[i]) * 1000.0f);
            sign |= (uint16_t)((shake.d[i] < 0) << i);
        }
        struct rec rec = {shake.t, mg, (uint16_t)(shake.strength * 1000.0f), mg, axis[0], axis[1], axis[2], sign,
                          (uint16_t)(shake.last - shake.t), 0, BUMP_PAD,
                          (uint8_t)(shake.dropped << 1 | shake.tak << 2), 0, 0, 0, 0};
        log_add(&rec);
        if (shake.strength == 0 && !shake.dropped && mg > STATUS->debug[9])
            STATUS->debug[9] = mg;
    }
}

/* 1 on the beat, falling to 0 within 120 ms: the tempo pulse of the lights. */
static float beat(uint32_t now)
{
    uint32_t len = (uint32_t)(60000.0f / ctl.bpm), t = (now - ctl.beat_ms) % len;
    return t < 120 ? 1.0f - (float)t / 120.0f : 0;
}

static void flash_red_twice(uint32_t t)
{
    int on = t < 200 || (t >= 400 && t < 600);
    for (int p = 0; p < 8; p++)
        led_rgb(p, on ? 255 : 0, 0, 0);
}

/* Root: up from D clockwise from pad 1 in orange, down counterclockwise in blue, 1.5 semitones an LED; D = pad 1
 * white. */
static void root_gauge(void)
{
    for (int p = 0; p < 8; p++) {
        uint8_t c[3];
        controls_root_light(p, c);
        led_rgb(p, c[0], c[1], c[2]);
    }
}

/* The tempo: a gauge from 40 to 240 BPM, clockwise from pad 1 (25 BPM an LED), that blinks with the clock; its tip
 * flashes on each dial step, so a step of 1 BPM shows too. */
static void tempo_gauge(uint32_t now, float b)
{
    float lit = (ctl.bpm - TEMPO_MIN) * 8.0f / (TEMPO_MAX - TEMPO_MIN);
    int tip = lit >= 8.0f ? 7 : (int)lit;
    float on = 0.35f + 0.65f * b;
    for (int p = 0; p < 8; p++) {
        float v = lit - (float)p;
        v = (v > 1 ? 1 : v < 0.15f ? (p == 0 ? 0.15f : 0) : v) * on;
        if (p == tip && now - ctl.step_ms < 80)
            v = 1;
        led_rgb(p, (uint8_t)(220.0f * v), (uint8_t)(220.0f * v), (uint8_t)(220.0f * v));
    }
}

/* The room mix: a ring gauge from blue to purple, one LED per 12.5 %; at 0 % one dim blue LED; off: all dim. */
static void room_gauge(void)
{
    float lit = (float)ctl.room_mix * 8.0f / 100.0f, dim = ctl.room ? 1.0f : 0.12f;
    for (int p = 0; p < 8; p++) {
        float v = lit - (float)p, t = (float)p / 7.0f;
        v = (v > 1 ? 1 : v < 0 ? 0 : v) * dim;
        led_rgb(p, (uint8_t)(170.0f * t * v), (uint8_t)(60.0f * (1.0f - t) * v), (uint8_t)(255.0f * v));
    }
    if (ctl.room_mix == 0)
        led_rgb(0, 0, 0, ctl.room ? 60 : 10);
}

static void setup_lights(uint32_t now)
{
    uint32_t t = now - ctl.shown_ms;
    float b = beat(now);
    int what = t < SHOW_MS ? ctl.shown : SHOW_NONE;
    if (ctl.edit >= 0 && (what == SHOW_NONE || what == SHOW_SCALE || what == SHOW_ROOT || what == SHOW_TEMPO ||
                          what == SHOW_DRUMS || what == SHOW_BASS || what == SHOW_AMBIENCE || what == SHOW_ROOM ||
                          what == SHOW_SOUND)) {
        what = controls_show_of(ctl.edit); /* an open setting stays shown */
        t = 0;
    }
    if (what == SHOW_DRUMS || what == SHOW_BASS || what == SHOW_AMBIENCE) {
        for (int p = 0; p < 8; p++) {
            uint8_t c[3];
            controls_menu_light(what, p, c);
            led_rgb(p, c[0], c[1], c[2]);
        }
    } else if (what == SHOW_SCALE) { /* the scale menu: pad k in the color of scale k, the current one bright */
        for (int p = 0; p < 8; p++) {
            const uint8_t *c = scale_color[p];
            int div = p == ctl.scale ? 1 : 8;
            led_rgb(p, (uint8_t)(c[0] / div), (uint8_t)(c[1] / div), (uint8_t)(c[2] / div));
        }
    } else if (what == SHOW_SOUND) { /* PRD 0007 F8: dim amber, the current sound bright; PRD 0018: the drums wood */
        for (int p = 0; p < 8; p++) {
            int div = p == ctl.sound ? 1 : 10, drum = p >= HANDPAN_SOUNDS;
            led_rgb(p, (uint8_t)(255 / div), (uint8_t)((drum ? 90 : 190) / div), 0);
        }
    } else if (what == SHOW_ROOT) {
        root_gauge();
    } else if (what == SHOW_TEMPO) {
        tempo_gauge(now, b);
    } else if (what == SHOW_ROOM) {
        room_gauge();
    } else if (what == SHOW_VIBRATION) {
        if (ctl.vibration == 0) {
            flash_red_twice(t);
        } else {
            uint8_t v = (uint8_t)(ctl.vibration * (t / 250 % 2 ? 30 : 80));
            for (int p = 0; p < 8; p++)
                led_rgb(p, 0, v, 0);
        }
    } else {
        const uint8_t *c = scale_color[ctl.scale];
        uint8_t pulse = (uint8_t)(40.0f + 200.0f * b), tempo = (uint8_t)(10.0f + 150.0f * b);
        uint8_t root = ctl.root == 0 ? 60 : 160;
        led_rgb(0, ctl.drums ? 0 : 40, ctl.drums ? pulse : 0, 0);
        led_rgb(1, ctl.bass ? 0 : 40, ctl.bass ? pulse : 0, 0);
        led_rgb(2, 6, 6, 6);
        led_rgb(3, 25, 19, 0); /* the sound menu, dim amber */
        led_rgb(4, c[0] / 2, c[1] / 2, c[2] / 2);
        led_rgb(5, root, root, root);
        led_rgb(6, tempo, tempo, tempo);
        float t = (float)ctl.room_mix / 100.0f;
        if (ctl.room)
            led_rgb(7, (uint8_t)(100.0f * t), (uint8_t)(36.0f - 36.0f * t), 160);
        else
            led_rgb(7, 40, 0, 0);
    }
}

/* A ring gauge: one LED per 12.5 %, the last one partly lit; at 0 one dim red LED. */
static void volume_gauge(void)
{
    float lit = (float)ctl.volume * 8.0f / 100.0f;
    for (int p = 0; p < 8; p++) {
        float v = lit - (float)p;
        v = v > 1 ? 1 : v < 0 ? 0 : v;
        led_rgb(p, (uint8_t)(60.0f * v), (uint8_t)(140.0f * v), (uint8_t)(200.0f * v));
    }
    if (ctl.volume == 0)
        led_rgb(0, 40, 0, 0);
}

static float battery_v;

/* PRD 0004 F7: the charge level, 1..8 LEDs clockwise from pad 1; PRD 0012: the color is the level, a pulse is charging. */
static void battery_gauge(uint32_t now)
{
    int n = daily_gauge(battery_v);
    struct rgb c = daily_gauge_color(n, day.low, power_usb() && (power_charging() || power_charger_on()), now);
    for (int p = 0; p < 8; p++)
        led_rgb(p, p < n ? c.r : 0, p < n ? c.g : 0, p < n ? c.b : 0);
}

static uint8_t light(float v)
{
    return (uint8_t)(v > 255.0f ? 255.0f : v);
}

static void lights(uint32_t now)
{
    if (ctl.shown == SHOW_BATTERY && now - ctl.shown_ms < BATTERY_SHOW_MS) {
        battery_gauge(now);
        return;
    }
    if (ctl.shown == SHOW_VOLUME && now - ctl.shown_ms < SHOW_MS) {
        volume_gauge();
    } else if (ctl.setup || ctl.dialing || ctl.edit >= 0) {
        setup_lights(now);
    } else {
        float b = 1.0f + 0.25f * beat(now); /* the glow pulses very lightly with the clock */
        uint32_t t = now - ctl.ready_ms;  /* PRD 0017 F2: the soft white flash, 40 ms in, 210 ms out */
        float w = !ctl.ready || t >= READY_MS ? 0 : t < 40 ? (float)t / 40.0f : (float)(READY_MS - t) / 210.0f;
        w *= READY_WHITE;
        /* PRD 0018 F10, PRD 0027: a drum stroke lights its pads for 150 ms: bass amber on all, tone amber, slap white,
         * muted half */
        static const uint8_t drum_color[2 * HAND_STROKES][3] = {{255, 160, 0}, {255, 160, 0}, {255, 255, 255},
                                                                {128, 80, 0}, {128, 80, 0}, {128, 128, 128}};
        float d = drum_light.stroke < 0 || now - drum_light.t >= 150 ? 0 : 1.0f - (float)(now - drum_light.t) / 150.0f;
        for (int p = 0; p < 8; p++) {
            float g = lamp[p].glow;
            if (d > 0 && drum_light.pads & 1u << p) {
                const uint8_t *c = drum_color[drum_light.stroke];
                led_rgb(p, light((float)c[0] * d + w), light((float)c[1] * d + w), light((float)c[2] * d + w));
            } else {
                led_rgb(p, light((30.0f + 225.0f * g) * b + w), light((18.0f + 142.0f * g) * b + w),
                        light((6.0f - 6.0f * g) * b + w));
            }
        }
    }
    for (int p = 0; p < 8; p++) /* about 60 ms damped, 600 ms ringing */
        lamp[p].glow *= touch_pads[p].on && touch_pads[p].damped ? 0.7f : 0.967f;
    if (day.low && lamp[7].glow < 0.1f) /* F5 (Frederik): pad 8 dim red, also while playing */
        led_rgb(7, 70, 0, 0);
}

static void blink(uint32_t ms, int pad, uint8_t r, uint8_t g, uint8_t b)
{
    for (uint32_t t0 = millis(); millis() - t0 < ms;) {
        int on = (millis() - t0) / 250 % 2 == 0;
        for (int p = 0; p < 8; p++)
            led_rgb(p, on && (pad < 0 || p == pad) ? r : 0, on && (pad < 0 || p == pad) ? g : 0,
                    on && (pad < 0 || p == pad) ? b : 0);
        leds_flush();
    }
    leds_shutdown();
}

/* power_off returns only if the latch fails: stay dark and silent. */
__attribute__((noreturn)) static void stay_off(void)
{
    for (;;) {
#ifdef DAILY
        watchdog_feed();
#endif
        power_off();
    }
}

/* PRD 0004 F3: the sound and the lights fade out (0.3 s), the settings are saved, then off. */
__attribute__((noreturn)) static void turn_off(void)
{
    for (int i = 9; i >= 0; i--) {
        float f = day.fade * (float)i / 10.0f;
        audio_volume((uint32_t)((float)ctl.volume * f));
        leds_gain(f);
        leds_flush();
        delay_ms(30);
    }
    motor(0);
    audio_mute(1);
#ifdef DAILY
    watchdog_feed(); /* an erase stalls the code (ADR 0011: must stay well under the 2 s of the watchdog) */
#endif
    watch_settings(millis());
    save_settings(1);
    leds_shutdown();
    stay_off();
}

int main(void)
{
    board_init(IMAGE);
    leds_init();
    power_init();
#ifndef DAILY
    { /* PRD 0015 F3: VDDA in mV from VREFINT (RM0431: VREFINT_CAL measured at 3.3 V) */
        REG(0x40012304u) |= 1u << 23;   /* ADC_CCR TSVREFE */
        REG(0x4001200Cu) |= 7u << 21;   /* ADC1 SMPR1: channel 17 at 480 cycles */
        delay_ms(1);
        uint32_t vref = power_adc(17);
        STATUS->debug[35] = vref ? 3300u * *(volatile uint16_t *)0x1FF07A2Au / vref : 0;
    }
#endif
#ifdef DAILY
    if (STATUS->restarts >= CRASH_LIMIT) { /* F11: a firmware that crashes at once must not loop for ever */
        blink(5000, -1, 255, 0, 120);
#ifdef CRASH_TEST
        enter_dfu(END_CRASHES);
#else
        stay_off();
#endif
    }
#endif
    if (!power_usb() && power_battery() < BATTERY_OFF) { /* as stock: an empty battery blinks, then off */
        blink(3000, 7, 255, 0, 0);
        stay_off();
    }
    capsense_init();
    STATUS->debug[10] = (uint32_t)imu_init();
    handpan_init(AUDIO_RATE);
    drums_init(AUDIO_RATE);
    bass_init(AUDIO_RATE);
    ambience_init(AUDIO_RATE);
    room_init(AUDIO_RATE);
    rainstick_init(AUDIO_RATE);
    controls_init(millis());
    handdrum_reset();
    daily_init(millis());
    if (settings_load(&saved, sizeof saved) && controls_restore(&saved, millis())) {
        STATUS->debug[31] = 1;
        handpan_tune(ctl.scale, ctl.root);
        set_sound();
    }
    controls_save(&seen);
    room_set(ctl.room, (float)ctl.room_mix / 100.0f);
    bass_key(handpan_midi(0), handpan_steps(ctl.scale));
    ambience_root(handpan_midi(0));
    log_init(sizeof(struct rec));
    audio_init();
    delay_ms(50);
    audio_volume((uint32_t)ctl.volume);
    audio_mute(0);
    usb_init();
#ifdef DAILY
    watchdog_start();
#endif

    struct cap_frame f;
    uint32_t start = millis(), next_vol = start, next_power = start, next_led = start, last_b = 0;
    uint32_t loop_t = DWT_CYCCNT;
    int power_pass = 0, intro = 0;
#ifndef DAILY
    uint32_t held = 0, end = END_TIMEOUT;
#endif
    for (;;) {
        uint32_t c = DWT_CYCCNT, us = (c - loop_t) / CYCLES_PER_US;
        loop_t = c;
        if (us > STATUS->debug[power_pass ? 4 : 3])
            STATUS->debug[power_pass ? 4 : 3] = us;
        power_pass = 0;

        uint32_t now = millis();
#ifdef DAILY
        watchdog_feed();
        if (STATUS->restarts && now - start > CLEAN_RUN_MS)
            STATUS->restarts = 0;
#ifdef CRASH_TEST
        if (now - start > CRASH_AT_MS) {
            if (CRASH_TEST == 1)
                __asm volatile("udf #0"); /* a fault: irq_default resets */
            for (;;)
                __asm volatile(""); /* a hang: the watchdog resets */
        }
#endif
#else
        if (now - start >= RUN_MS)
            break;
#endif
        usb_poll();
        if (intro < 8 && now - start >= (uint32_t)intro * INTRO_STEP_MS)
            lamp[handpan_pad_of_note[intro++] - 1].glow = 1.0f; /* fades as a played note does */
        if (capsense_read(&f))
            read_pads(&f, now, DWT_CYCCNT);
        if (drum_mode) {
            struct hd_action hd[HD_ACTIONS];
            apply_drum(hd, handdrum_tick(now, hd), now);
        }
        measure_latency();
        read_imu(now);
        if (last_touch == now)
            daily_used(now);

        uint32_t all = buttons(), b = all & 3u, pressed = b & ~last_b;
        last_b = b;
        if (pressed)
            daily_used(now);
        struct action act[1];
        apply(act, controls_buttons(b, now, act), now);
        if (pressed && touch_pads[CAP_CENTER].on)
            pulse(now, 2 * PULSE_MS, 1.0f); /* feel the new vibration level */
#ifndef DAILY
        held = b == 3u && !touch_pads[CAP_CENTER].on ? (held ? held : now) : 0;
        if (held && now - held > HOLD_MS) {
            end = END_BUTTON;
            break;
        }
#endif
        if (daily_tick((int)(all >> 2 & 1u), power_usb(), now) != DAILY_RUN)
            turn_off();
        leds_gain(day.fade);
        if (pulse_until && now >= pulse_until) {
            motor(0);
            pulse_until = 0;
        }
        if (now >= next_vol) {
            for (int p = 0; p < AUDIO_PARTS; p++) {
                STATUS->debug[19 + p] = audio_worst[p];
                STATUS->debug[19 + AUDIO_PARTS + p] = audio_part_max[p];
            }
                    watch_settings(now);
            audio_volume((uint32_t)((float)ctl.volume * day.fade));
            STATUS->debug[6] = (uint32_t)ctl.volume;
            next_vol += 100;
        }
        if (now >= next_led) {
            lights(now);
            next_led += LED_MS;
        }
        leds_flush_max(2);
        if (now >= next_power) {
            next_power += 1000;
            power_pass = 1;
            float v = power_battery();
            battery_v = v;
            STATUS->debug[5] = (uint32_t)(v * 1000.0f);
            if (!STATUS->debug[32])
                STATUS->debug[32] = STATUS->debug[5];
            if (!STATUS->debug[36] || STATUS->debug[5] < STATUS->debug[36])
                STATUS->debug[36] = STATUS->debug[5];
            if (STATUS->debug[5] > STATUS->debug[37])
                STATUS->debug[37] = STATUS->debug[5];
            STATUS->debug[13] += (uint32_t)power_charger_on();
            STATUS->debug[14] += (uint32_t)power_usb();
            uint32_t lost = uac.underruns + uac.overruns, open = (STATUS->debug[44] >> 16) + usb.alt;
            STATUS->debug[44] = (lost < 0xFFFFu ? lost : 0xFFFFu) | (open < 0xFFFFu ? open : 0xFFFFu) << 16;
            int empty = power_task(v, usb.alt);
            daily_battery(v, power_usb() && !usb.alt);
            if (empty)
                turn_off();
        }
    }
#ifndef DAILY
    STATUS->debug[18] = (uint32_t)(-10.0f * drums_level_db());
    motor(0);
    drums_stop();
    audio_mute(1);
    watch_settings(millis());
    save_settings(1);
    leds_shutdown();
    if (!power_usb())
        power_off();
    enter_dfu(end);
#endif
}
