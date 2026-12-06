/* Looper PRD 0001: the looper, a second firmware. "A" is the loop button (looper.c): a tap records the first take
 * (all pads red, a click on each beat), closes it (green: it plays), then overdubs (red) and plays again; a double
 * tap stops; a hold past the white flash and its release after 1.2 s (all pads red, looper PRD 0006) clears the
 * picked instrument from the pattern (looper PRD 0008, in place of undo); a double tap with the second tap held 1.2 s clears the loop. "A" held until the white flash (400 ms) plus a pad: 1 drums, 2 bass, 3 keys,
 * 4 lead, each opening its menu (looper PRD 0002, menu.c: pad k picks groove k of the drums, or sound k of the
 * others, with a short note of it), 5 the scale menu (pad k picks scale k), 6 the root, 7 the tempo (as in
 * firmware/handpan: more taps with "A" held step the root an octave or tap the tempo; with "A" released a finger turned on
 * the ring dials them), 8 the pattern menu (looper PRD 0003: pad k picks pattern k; it starts at the end of the one
 * that plays; dark empty, dim white used, bright white the current one, the next one blinks). A tap on "A" or 4 s
 * without a touch closes a menu. A note keeps its sound; a groove is the drum track of the loop (looper.c,
 * grooves.c); a pattern keeps its tempo, scale, root and groove. Pads 1-8 play the instrument (voices.c): drums one sound a pad,
 * bass and lead mono, keys the chord of the pad's note (keys.c); the scale goes up the zig-zag 4 5 3 6 2 7 1 8. A tilt
 * toward the player or away moves bass and lead an octave; on keys 8 tilt directions change the chord (HiChord), also
 * of a held chord (PRD 0005).
 * Scale 8 is chromatic: the inner zone of a pad a semitone lower; keys play single notes. The lights: empty dim
 * white, recording red, playing green, stopped dim green; a played pad amber; each loop start flashes.
 * Daily use as play.c (PRD 0004): power button, auto-off on battery (a playing loop counts as use), the charge gauge
 * (Vol+ and Vol- together), volume, low battery, the charger rule (ADR 0005), the crash restart. The 8 patterns and
 * the settings are saved in flash sector 5 at power-off (store.c) and the current pattern comes back stopped at the
 * next start; a loop saved by PRD 0001 or 0002 becomes pattern 1.
 * Looper PRD 0004: a knock on the side plays the coin, a knock from below the jump (bump.c, as 8-bit mode of
 * firmware/handpan); while the loop records, a knock is recorded as drum 8 or 9. A knock leaves the instrument, the menus and
 * the tilt as they are. Looper PRD 0005: on keys (scales 1-7) a held chord follows the tilt at once; while the loop
 * records, the old chord ends and the new one starts there.
 * Looper PRD 0007: patterns 5-8 are lofi (amber in the pattern menu): the voices take the lofi kit and sounds, a
 * side knock plays wind chimes in the scale (looper PRD 0009: a wood rattle), a knock from below the tape dip; keys
 * play open chords (flat the 7th chord). Looper PRD 0015: a lofi chord is voiced towards the I in 1st inversion
 * (keys_chord), with no memory of the chord before.
 * Looper PRD 0012: "A" counts only alone. It acts 60 ms after its strike (or at its lift, if sooner); a pad struck
 * less than 60 ms before or after it cancels its whole touch (logged as kind 6). A pad held longer does not.
 * Looper PRD 0014: aftertouch on the lofi lead (8-bit stays without). A press step up (touch_press, -3..3) takes a
 * held lead note a third of the way to full volume, a step down a third of the way to -36 dB under full; the loop
 * records the steps.
 * Builds (Makefile): loop (image 60) is the test build: after 20 minutes, or both volume buttons held 2 s, it saves
 * and enters DFU (off on battery); a fault jumps into DFU. looper (61) is the daily image (DAILY): no end, the
 * watchdog restarts a hang, after 3 crash restarts in a row it blinks magenta for 5 s and stays off.
 * Status block: debug[0] touches, [1] presses of "A", [2] taps, [3] holds, [4] clears of an instrument, [5] clears, [6] longest main
 * loop pass (us), [7] battery (mV), [8] volume, [9] saves, [10] failed saves, [11] loaded at the start (bit 0
 * settings, bit 1 a loop), [12] notes in the loop, [13] layers, [14] length in 16ths, [15] notes not recorded (full),
 * [16..17] the parts of the slowest audio block (voices, limiter, cycles), [18..19] the slowest of each part,
 * [20] IMU WHO_AM_I, [21] seconds with the charger on, [22] seconds on USB, [23] the slowest save (us),
 * [24] the state at the end, [25] the battery at the start (mV), [26] the slowest switch of patterns (us), [27] the
 * current pattern, [28] the notes of all patterns, [29] switches, [30] loaded at the start: 3 the bank, 1 a block of
 * PRD 0001 or 0002, 0 none, [31] side knocks (coins), [32] knocks from below (jumps), [33] knocks dropped after a
 * touch, [34] the slowest voices part of a block in the lofi world (cycles), [35] of the side knocks the rattles (lofi),
 * [36] of the knocks from below the dips (lofi), [37] the load test at the start (ms, loop only).
 * Looper PRD 0007 M4, loop only: before the audio starts, a load test renders each sound alone and the busiest mix of
 * each sound in both worlds, and logs each as kind 8.
 * Log (build/device/log_60.csv): kind 1 a strike (pad, instrument, strength, first note, the tilt), 2 "A" down
 * (the state before), 3 "A" up (hold = ms held, the state after, the loop length), 4 the tilt every 250 ms,
 * 5 a switch of patterns (pad = the new pattern, the state after, its length), 6 a shake above 0.8 g, at its start
 * (pad: bit 0 a knock, bit 1 dropped after a touch, bit 2 from below; vel = the knock's strength x 127; pitch = its
 * drum, 8 coin, 9 jump; hold = the peak in mg; away, right = the change on X, Y in mg at the peak; length = |Z| in mg;
 * dir bit 2 set = Z negative), 7 a held chord changed (pad, dir = the new direction, vel = the old one, pitch = its
 * first note), 8 the load test (inst: 0 drums, 1 bass, 2 keys, 3 lead, 4 the knocks, 5 nothing, 6 the busiest mix;
 * pad = the sound, state = the world (1 lofi), vel = the voices, away = the block that starts the notes / 8,
 * hold = the slowest block after it / 4, length = the mean block / 4, in cycles), 9 a held note of bass, keys or lead
 * every 20 ms for the first 4 s of its touch (looper PRD 0014 M1, loop only: inst, vel = its strength x 127, pitch
 * = its first note, hold = ms since the touch began, away = the inner sensor, right = the outer one toward the next
 * pad, length = the outer one toward the previous pad, dir = the center signal up to 255, octave = the press step). */
#include <stddef.h>

#include "audio.h"
#include "board.h"
#include "bump.h"
#include "capsense.h"
#include "chromatic.h"
#include "daily.h"
#include "dial.h"
#include "imu.h"
#include "keys.h"
#include "leds.h"
#include "looper.h"
#include "menu.h"
#include "power.h"
#include "store.h"
#include "touch.h"
#include "voices.h"

#define RUN_MS (20u * 60000u)
#define HOLD_MS 2000u
#define CYCLES_PER_US 216u
#define LED_MS 20u
#define SHOW_MS 1500u
#define BATTERY_SHOW_MS 2000u
#define TAP_GAP_MS 2000u /* tap tempo: a longer gap starts a new count */
#define FAST_MS 80u      /* tempo dial: under 80 ms from pad to pad is fast, 5 BPM a step */
#define REPEAT_MS 400u
#define REPEAT_EVERY_MS 100u
#define BOTH_MS 300u
#define READY_MS 250u     /* the white flash when "A" is held 400 ms */
#define READY_WHITE 64.0f
#define TILT_FLASH_MS 150u
#define START_MS 120u     /* the flash on each start of the loop */
#define PREVIEW_MS 300u   /* the soft note of a new root, the short note of a picked sound */
#define INTRO_STEP_MS 90u
#define TILT_LOG_MS 250u
#define SHAKE_G 0.8f /* a shake in the log, as firmware/handpan/play.c */
#define SHAKE_END_MS 40u
#define PRESS_LOG_MS 20u
#define PRESS_LOG_FOR_MS 4000u
#define CLEAN_RUN_MS 60000u
#define CRASH_LIMIT 3
#define ROOT_LOW (-12) /* semitones from D: the keys' root from D2 to D5, as the Ding of firmware/handpan */
#define ROOT_HIGH 24
#define TEMPO_MIN 40.0f
#define TEMPO_MAX 240.0f
#define VOLUME_START_MAX 60
#define CENTER 8
#define SETTINGS_VERSION 1
#ifndef DAILY
#define IMAGE 60
#else
#define IMAGE 61
#endif

enum { SHOW_NONE, SHOW_VOLUME, SHOW_BATTERY };

struct rec {
    uint32_t ms;
    uint8_t kind, pad, inst, state;
    int16_t away, right; /* the sine of the tilt x 1000 */
    uint8_t dir, octave, vel, pitch;
    uint16_t hold, length;
};

/* Kept in the saved block (struct looper_data, user): 16 bytes. */
struct settings {
    uint8_t version, inst, scale, volume;
    int8_t root;
    uint8_t sound[INSTRUMENTS]; /* PRD 0002; 0 in a block of PRD 0001: sound 1 */
    uint8_t spare[5];
    uint16_t bpm10;
};
_Static_assert(sizeof(struct settings) == 16, "settings layout");

static struct {
    int root, volume;
    float bpm;
    int dialing, dial_pad, a_on, a_closer, menu, ready;
    uint32_t step_ms, ready_ms, shown_ms;
    int shown;
} ui = {.volume = 40, .bpm = 90.0f, .dial_pad = -1};

struct play {
    struct held h; /* its notes; on keys the chord, which follows the tilt while held (PRD 0005) */
    uint8_t inst, sound;
    float strength;
    int idx[KEYS_MAX];
    struct touch_press press; /* looper PRD 0014 */
};

__attribute__((section(".sram"))) struct looper_bank bank; /* 49 KB, too much for DTCM next to lp.d */
static struct play playing[8];
static int setup_touch[8]; /* 1: tapped with "A" held, acts at its lift; 2: in an open menu */
static float glow[8];
static struct tilt tilt;
static int octave_shown;
static uint32_t tilt_ms, start_ms, last_touch, taps[3], tempo_steps[3], preview_off, preview_beat;
static int tap_count, tempo_count, preview_inst, preview_n, preview_pitch[KEYS_MAX];
static uint32_t buttons_down, repeat_at, first_ms;
static int volume_before;
static float battery_v;
static uint32_t saved_changes;
static struct settings saved_settings;
#ifndef DAILY
struct press_log {
    uint32_t next;
    int on;
};
static struct press_log press_log[8]; /* looper PRD 0014 M1 */
#endif

static const uint8_t scale_color[8][3] = {{255, 120, 0}, {0, 200, 40},  {0, 160, 160}, {0, 60, 255},
                                          {255, 60, 140}, {150, 0, 255}, {255, 0, 0},   {255, 200, 0}};
static const uint8_t inst_color[INSTRUMENTS][3] = {{255, 110, 0}, {0, 90, 255}, {140, 40, 255}, {120, 255, 40}};

static void show(int what, uint32_t now)
{
    ui.shown = what;
    ui.shown_ms = now;
}

static void settings_of(struct settings *s)
{
    *s = (struct settings){.version = SETTINGS_VERSION,
                           .inst = (uint8_t)menu.inst,
                           .scale = (uint8_t)menu.scale,
                           .volume = (uint8_t)ui.volume,
                           .root = (int8_t)ui.root,
                           .bpm10 = (uint16_t)(ui.bpm * 10.0f + 0.5f)};
    for (int i = 0; i < INSTRUMENTS; i++)
        s->sound[i] = menu.sound[i];
}

static int clamp(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

static void restore(const struct settings *s)
{
    if (s->version != SETTINGS_VERSION)
        return;
    menu.inst = clamp(s->inst, 0, INSTRUMENTS - 1);
    menu.scale = clamp(s->scale, 0, KEYS_SCALES - 1);
    for (int i = 1; i < INSTRUMENTS; i++)
        menu.sound[i] = (uint8_t)clamp(s->sound[i], 0, VOICES_SOUNDS - 1);
    ui.volume = clamp(s->volume, 0, VOLUME_START_MAX);
    ui.root = clamp(s->root, ROOT_LOW, ROOT_HIGH);
    ui.bpm = (float)clamp(s->bpm10, (int)(TEMPO_MIN * 10), (int)(TEMPO_MAX * 10)) / 10.0f;
    STATUS->debug[11] |= 1;
}

/* The patterns and the settings, only when they changed: a save stalls flash reads (about 160 ms for a full bank,
 * an erase 0.9 s). */
static void save(void)
{
    struct settings s;
    settings_of(&s);
    if (lp.changes == saved_changes && !memcmp(&s, &saved_settings, sizeof s))
        return;
    for (int i = 0; i < 16; i++)
        bank.user[i] = ((const uint8_t *)&s)[i];
    uint32_t size = looper_bank_size();
#ifdef DAILY
    watchdog_feed(); /* the erase takes 0.9 s of the watchdog's 1.4 s (M0) */
#endif
    uint32_t t0 = DWT_CYCCNT;
    int err = store_save(&bank, size);
    uint32_t us = (DWT_CYCCNT - t0) / CYCLES_PER_US;
    STATUS->debug[23] = us > STATUS->debug[23] ? us : STATUS->debug[23];
    STATUS->debug[9]++;
    STATUS->debug[10] += err != 0;
    if (!err) {
        saved_changes = lp.changes;
        saved_settings = s;
    }
}

static void settings_from(const uint8_t *user)
{
    struct settings s;
    for (int i = 0; i < 16; i++)
        ((uint8_t *)&s)[i] = user[i];
    restore(&s);
}

/* The scale and the root in use belong to the current pattern (its tempo is lp.bpm, set by looper_tempo). */
static void to_pattern(void)
{
    lp.scale = (uint8_t)menu.scale;
    lp.root = (int8_t)ui.root;
}

/* The current pattern's tempo, scale and root (an empty one has the ones in use). */
static void from_pattern(uint32_t now)
{
    float bpm = lp.bpm < TEMPO_MIN ? TEMPO_MIN : lp.bpm > TEMPO_MAX ? TEMPO_MAX : lp.bpm;
    if (bpm != lp.bpm)
        looper_tempo(bpm, now);
    ui.bpm = bpm;
    menu.scale = clamp(lp.scale, 0, KEYS_SCALES - 1);
    ui.root = clamp(lp.root, ROOT_LOW, ROOT_HIGH);
    to_pattern();
    voices_tempo(ui.bpm);
    voices_world(looper_lofi());
}

/* The bank of PRD 0003; or else the loop of PRD 0001 or 0002, as pattern 1. */
static void load(void)
{
    uint32_t size = store_load(&bank, sizeof bank);
    if (size >= offsetof(struct looper_bank, notes) && (bank.format == LOOPER_BANK || bank.format == LOOPER_BANK4)) {
        settings_from(bank.user);
        lp.bpm = ui.bpm;
        to_pattern();
        STATUS->debug[30] = 3;
        if (looper_bank_load(size))
            STATUS->debug[11] |= 2;
    } else {
        size = store_load_old(&lp.d, sizeof lp.d);
        if (size >= offsetof(struct looper_data, notes) &&
            (lp.d.format == LOOPER_FORMAT || lp.d.format == LOOPER_FORMAT_1)) {
            settings_from(lp.d.user);
            STATUS->debug[30] = 1;
        }
        lp.bpm = ui.bpm;
        to_pattern();
        if (looper_load(size))
            STATUS->debug[11] |= 2;
    }
    from_pattern(millis());
    saved_changes = lp.changes;
    settings_of(&saved_settings);
}

static void log_strike(int p, int inst, float strength, int pitch, uint32_t now)
{
    struct rec r = {now, 1, (uint8_t)p, (uint8_t)inst, (uint8_t)lp.state, (int16_t)(tilt.away * 1000.0f),
                    (int16_t)(tilt.right * 1000.0f), (uint8_t)tilt.dir, (uint8_t)(tilt.octave + 1),
                    (uint8_t)(strength * 127.0f), (uint8_t)pitch, 0, lp.d.length};
    log_add(&r);
}

static int octave_of(int inst)
{
    return inst == INST_BASS || inst == INST_LEAD || (inst == INST_KEYS && menu.scale == KEYS_CHROMATIC) ? tilt.octave
                                                                                                        : 0;
}

/* The MIDI note of the root of each instrument: bass D2, keys D3, lead D4 (root D). */
static int base_of(int inst)
{
    return (inst == INST_BASS ? 38 : inst == INST_KEYS ? 50 : 62) + ui.root;
}

/* A mono instrument: a new note ends the recorded length of the one before. */
static void end_mono(int inst, int except, uint32_t now)
{
    if (inst != INST_BASS && inst != INST_LEAD)
        return;
    for (int q = 0; q < 8; q++)
        if (q != except && playing[q].h.n && playing[q].inst == inst) {
            looper_off(playing[q].idx[0], now);
            playing[q].h.n = 0;
        }
}

static void notes_on(struct play *pl, int p, uint32_t now)
{
    int vel = 1 + (int)(126.0f * pl->strength);
    for (int i = 0; i < pl->h.n; i++) {
        voices_on(pl->inst, pl->sound, pl->h.pitch[i], pl->strength, 0);
        pl->idx[i] = looper_on(pl->inst, pl->sound, pl->h.pitch[i], vel, p, now);
        STATUS->debug[15] += pl->idx[i] < 0 && looper_recording();
    }
}

static void notes_off(const struct play *pl, uint32_t now)
{
    for (int i = 0; i < pl->h.n; i++) {
        voices_off(pl->inst, pl->h.pitch[i]);
        looper_off(pl->idx[i], now);
    }
}

static void play_pad(int p, float strength, uint32_t now)
{
    struct play *pl = &playing[p];
    int inst = menu.inst, d = keys_degree_of_pad[p];
    int inner = menu.scale == KEYS_CHROMATIC && chromatic_inner(&touch_pads[p]);
    end_mono(inst, p, now);
    pl->h = (struct held){.n = 1, .scale = menu.scale, .d = d, .dir = tilt.dir, .base = base_of(inst),
                          .lofi = looper_lofi()};
    if (inst == INST_DRUMS)
        pl->h.pitch[0] = d;
    else if (inst == INST_KEYS && menu.scale != KEYS_CHROMATIC) {
        pl->h.n = keys_chord(menu.scale, d, tilt.dir, pl->h.base, pl->h.lofi, pl->h.pitch);
    } else
        pl->h.pitch[0] = clamp(pl->h.base + 12 * octave_of(inst) + keys_step(menu.scale, d, inner), 24, 108);
    pl->inst = (uint8_t)inst;
    pl->sound = menu.sound[inst];
    pl->strength = strength;
    pl->press = (struct touch_press){0};
    notes_on(pl, p, now);
    if (inst == INST_DRUMS)
        pl->h.n = 0;
    glow[p] = 0.3f + 0.7f * strength;
    log_strike(p, inst, strength, pl->h.pitch[0], now);
#ifndef DAILY
    if (inst != INST_DRUMS)
        press_log[p] = (struct press_log){now + PRESS_LOG_MS, 1};
#endif
}

/* Looper PRD 0014 M1: the 3 sensors of each held note, for the press of aftertouch. */
static void log_press(const uint16_t s[8][3], uint16_t center, uint32_t now)
{
#ifndef DAILY
    for (int p = 0; p < 8; p++) {
        const struct touch_pad *t = &touch_pads[p];
        if (!press_log[p].on)
            continue;
        if (!t->on || now - t->t_on > PRESS_LOG_FOR_MS) {
            press_log[p].on = 0;
            continue;
        }
        if ((int32_t)(now - press_log[p].next) < 0)
            continue;
        struct rec r = {now, 9, (uint8_t)p, playing[p].inst, (uint8_t)lp.state, (int16_t)s[p][0], (int16_t)s[p][1],
                        (uint8_t)(center < 255 ? center : 255), (uint8_t)(int8_t)playing[p].press.step,
                        (uint8_t)(playing[p].strength * 127.0f),
                        (uint8_t)playing[p].h.pitch[0], (uint16_t)(now - t->t_on), s[p][2]};
        log_add(&r);
        press_log[p].next += PRESS_LOG_MS;
    }
#else
    (void)s, (void)center, (void)now;
#endif
}

static void lift_pad(int p, uint32_t now)
{
    notes_off(&playing[p], now);
    playing[p].h.n = 0;
}

/* Looper PRD 0014: a changed press step of a held lofi lead note, live and into the loop. */
static void presses(const uint16_t s[8][3], uint16_t center, uint32_t now)
{
    for (int p = 0; p < 8; p++) {
        struct play *pl = &playing[p];
        int was = pl->press.step;
        if (pl->inst != INST_LEAD || !pl->h.lofi || !pl->h.n || !touch_pads[p].on || setup_touch[p])
            continue;
        if (touch_press(&pl->press, s[p], center, now - touch_pads[p].t_on) != was) {
            voices_press(pl->h.pitch[0], pl->press.step, 0);
            looper_press(pl->idx[0], pl->press.step, now);
        }
    }
}

/* PRD 0005: a held keys chord takes a new tilt direction at once, all its notes struck again; the loop records the
 * change. */
static void follow(uint32_t now)
{
    for (int p = 0; p < 8; p++) {
        struct play *pl = &playing[p], old = *pl;
        if (pl->inst != INST_KEYS || !keys_follow(&pl->h, tilt.dir))
            continue;
        notes_off(&old, now);
        notes_on(pl, p, now);
        struct rec r = {now, 7, (uint8_t)p, INST_KEYS, (uint8_t)lp.state, (int16_t)(tilt.away * 1000.0f),
                        (int16_t)(tilt.right * 1000.0f), (uint8_t)tilt.dir, 0, (uint8_t)old.h.dir,
                        (uint8_t)pl->h.pitch[0], 0, lp.d.length};
        log_add(&r);
    }
}

static void preview_stop(void)
{
    for (int i = 0; i < preview_n; i++)
        voices_off(preview_inst, preview_pitch[i]);
    preview_n = 0;
    preview_off = 0;
}

/* A short note of the instrument on its root, in its sound (keys: the chord of the root). */
static void preview(int inst, float strength, uint32_t now)
{
    preview_stop();
    preview_inst = inst;
    preview_n = 1;
    preview_pitch[0] = base_of(inst);
    if (inst == INST_KEYS && menu.scale != KEYS_CHROMATIC && strength > 0.4f)
        preview_n = keys_chord(menu.scale, 0, TILT_FLAT, base_of(inst), looper_lofi(), preview_pitch);
    for (int i = 0; i < preview_n; i++)
        voices_on(inst, menu.sound[inst], preview_pitch[i], strength, 0);
    preview_off = now + PREVIEW_MS;
}

static void set_tempo(float bpm, uint32_t now)
{
    ui.bpm = bpm < TEMPO_MIN ? TEMPO_MIN : bpm > TEMPO_MAX ? TEMPO_MAX : bpm;
    looper_tempo(ui.bpm, now);
    voices_tempo(ui.bpm);
}

static void open_edit(int p, uint32_t now)
{
    menu.open = p;
    menu.touched = now;
    preview_beat = now;
}

static void tap_tempo(uint32_t t_on, uint32_t now)
{
    if (tap_count > 0 && t_on - taps[(tap_count - 1) % 3] > TAP_GAP_MS)
        tap_count = 0;
    taps[tap_count % 3] = t_on;
    tap_count++;
    if (tap_count >= 3)
        set_tempo(2 * 60000.0f / (float)(t_on - taps[(tap_count - 3) % 3]), now);
}

/* A tap on pad p with "A" held (or in a menu that picks). */
static void tap(int p, uint32_t t_on, uint32_t now)
{
    if (!menu_picks() && p == MENU_ROOT) {
        if (menu.open == MENU_ROOT)
            ui.root = ui.root + 12 <= ROOT_HIGH ? ui.root + 12 : ROOT_LOW + (ui.root - ROOT_LOW) % 12;
        open_edit(p, now);
        preview(INST_KEYS, 0.3f, now);
    } else if (!menu_picks() && p == MENU_TEMPO) {
        tap_tempo(t_on, now);
        if (menu.open != MENU_TEMPO)
            open_edit(p, now);
    } else if (menu_tap(p, now)) {
        preview(menu.open, 0.6f, now);
    }
}

static int a_ready(void)
{
    return ui.a_on && lp.a_held;
}

/* Looper PRD 0012: "A" acts once the gate lets it (looper_a_due). */
static void a_acts(uint32_t now)
{
    STATUS->debug[1]++;
    if (menu_a()) { /* this tap only closes the menu */
        ui.a_closer = 1;
        return;
    }
    struct rec r = {now, 2, CENTER, (uint8_t)menu.inst, (uint8_t)lp.state, 0, 0, 0, 0, 0, 0, 0, lp.d.length};
    log_add(&r);
    looper_a_down(lp.a_tap, now);
    ui.a_on = 1;
    ui.menu = ui.ready = 0;
}

/* A cancelled "A": pad is the pad struck after it, or CENTER for a pad struck before it; gap is gap + 1 in ms. */
static void a_cancelled(int pad, int gap, uint32_t now)
{
    if (!gap)
        return;
    struct rec r = {now, 6, (uint8_t)pad, (uint8_t)menu.inst, (uint8_t)lp.state, 0, 0, 0, 0, 0, 0,
                    (uint16_t)(gap - 1), lp.d.length};
    log_add(&r);
}

static void touches(const struct touch_event *ev, int n, uint32_t now)
{
    for (int i = 0; i < n; i++) {
        int p = ev[i].pad;
        if (p == CENTER) {
            if (ev[i].type == TOUCH_STRIKE) {
                a_cancelled(CENTER, looper_a_strike(now), now);
            } else if (ev[i].type == TOUCH_LIFT) {
                if (looper_a_due(now, 1))
                    a_acts(now);
                if (ui.a_on) {
                    uint32_t held = now - lp.a_ms;
                    looper_a_up(now, ui.menu, menu.inst);
                    STATUS->debug[held >= LOOPER_HOLD_MS ? 3 : 2]++;
                    struct rec r = {now, 3, CENTER, (uint8_t)menu.inst, (uint8_t)lp.state, 0, 0, 0, 0, 0, 0,
                                    (uint16_t)(held < 65535 ? held : 65535), lp.d.length};
                    log_add(&r);
                }
                ui.a_on = ui.a_closer = ui.ready = 0;
                menu.touched = now;
            }
            continue;
        }
        if (ev[i].type == TOUCH_STRIKE) {
            a_cancelled(p, looper_pad_strike(now), now);
            if (a_ready() || ui.dial_pad >= 0 || menu.open >= 0) {
                if (a_ready())
                    ui.menu = 1;
                if (ui.dial_pad < 0)
                    ui.dial_pad = p;
                setup_touch[p] = a_ready() ? 1 : 2;
            } else {
                play_pad(p, ev[i].strength, now);
            }
        } else if (ev[i].type == TOUCH_LIFT) {
            if (setup_touch[p]) {
                int with_a = setup_touch[p] == 1;
                setup_touch[p] = 0;
                if ((with_a || menu_picks()) && !ui.dialing)
                    tap(p, touch_pads[p].t_on, now);
            } else {
                lift_pad(p, now);
            }
        }
    }
}

/* The dial of firmware/handpan/controls.c: with "A" held, a turn that starts on pad 6 or 7 opens the root or the tempo; with
 * "A" released, a finger turned on the ring dials the open one. */
static void dial_tick(uint32_t now)
{
    int held = dial.on;
    for (int p = 0; p < 8; p++)
        held |= setup_touch[p];
    menu_tick(held || touch_pads[CENTER].on, now);
    if (!held) {
        ui.dial_pad = -1;
        ui.dialing = 0;
        tempo_count = 0;
        return;
    }
    if (!dial.moved || (!a_ready() && menu.open < 0))
        return;
    ui.dialing = 1;
    if (a_ready()) {
        if (ui.dial_pad != MENU_ROOT && ui.dial_pad != MENU_TEMPO)
            return;
        if (menu.open != ui.dial_pad)
            open_edit(ui.dial_pad, now);
    }
    int n;
    if (menu.open == MENU_ROOT && (n = dial_steps(45.0f)) != 0) {
        int root = clamp(ui.root + n, ROOT_LOW, ROOT_HIGH);
        if (root != ui.root) {
            ui.root = root;
            ui.step_ms = now;
            preview(INST_KEYS, 0.3f, now);
        }
    } else if (menu.open == MENU_TEMPO && (n = dial_steps(15.0f)) != 0) {
        int fast = tempo_count >= 3 && now - tempo_steps[tempo_count % 3] < FAST_MS;
        tempo_steps[tempo_count++ % 3] = now;
        set_tempo(ui.bpm + (float)(n * (fast ? 5 : 1)), now);
        ui.step_ms = now;
    }
}

static void read_pads(const struct cap_frame *f, uint32_t now)
{
    uint16_t s[8][3];
    struct touch_event ev[TOUCH_EVENTS];
    for (int i = 0; i < 24; i++)
        s[capsense_pad(i)][i % 3] = f->signal[i];
    int n = touch_frame(s, f->signal[24], now, ev);
    dial_frame(s);
    for (int p = 0; p < TOUCH_PADS; p++)
        if (touch_pads[p].on && touch_pads[p].frames == 1)
            last_touch = now;
    for (int i = 0; i < n; i++)
        STATUS->debug[0] += ev[i].type == TOUCH_STRIKE;
    touches(ev, n, now);
    presses(s, f->signal[24], now);
    log_press(s, f->signal[24], now);
    if (looper_a_due(now, 0))
        a_acts(now);
    dial_tick(now);
}

/* PRD 0004: the coin or the jump, live and, while the loop records, as a drum strike. */
static void knock(int below, float strength, uint32_t now)
{
    int drum = below ? DRUM_JUMP : DRUM_COIN, vel = 1 + (int)(126.0f * strength);
    voices_on(INST_DRUMS, 0, drum, (float)vel / 127.0f, 0); /* as the loop plays it back */
    STATUS->debug[15] += looper_on(INST_DRUMS, 0, drum, vel, 0, now) < 0 && looper_recording();
    STATUS->debug[below ? 32 : 31]++;
    STATUS->debug[below ? 36 : 35] += (uint32_t)looper_lofi();
}

struct shake {
    int on, flags, drum;
    uint32_t t, last;
    float peak, strength, d[3];
};
static struct shake shake;

static void knocks(const float g[3], uint32_t now)
{
    struct bump b;
    float r = bump_sample(g, now, last_touch, &b);
    if (b.change > SHAKE_G) {
        if (!shake.on)
            shake = (struct shake){.on = 1, .t = now};
        shake.last = now;
        if (b.change > shake.peak) {
            shake.peak = b.change;
            for (int i = 0; i < 3; i++)
                shake.d[i] = b.d[i];
        }
    }
    if (r > 0) {
        knock(b.below, r, now);
        shake.flags |= 1 | b.below << 2;
        shake.strength = r;
        shake.drum = b.below ? DRUM_JUMP : DRUM_COIN;
    } else if (r < 0) {
        shake.flags |= 2;
        STATUS->debug[33]++;
    }
    if (shake.on && now - shake.last > SHAKE_END_MS) {
        shake.on = 0;
        float z = shake.d[2] < 0 ? -shake.d[2] : shake.d[2];
        struct rec r = {shake.t, 6, (uint8_t)shake.flags, (uint8_t)menu.inst, (uint8_t)lp.state,
                        (int16_t)(shake.d[0] * 1000.0f), (int16_t)(shake.d[1] * 1000.0f),
                        (uint8_t)((shake.d[2] < 0) << 2), 0, (uint8_t)(shake.strength * 127.0f), (uint8_t)shake.drum,
                        (uint16_t)(shake.peak * 1000.0f), (uint16_t)(z * 1000.0f)};
        log_add(&r);
    }
}

static void read_imu(uint32_t now)
{
    int16_t raw[3];
    if (!imu_accel(raw))
        return;
    float g[3];
    for (int i = 0; i < 3; i++)
        g[i] = (float)raw[i] * (IMU_MG_PER_LSB / 1000.0f);
    knocks(g, now);
    keys_tilt(&tilt, g);
    follow(now);
    int shown = octave_of(menu.inst);
    if (shown != octave_shown) {
        octave_shown = shown;
        tilt_ms = now;
    }
    static uint32_t next_log;
    if (now >= next_log) {
        next_log = now + TILT_LOG_MS;
        struct rec r = {now, 4, 0, (uint8_t)menu.inst, (uint8_t)lp.state, (int16_t)(tilt.away * 1000.0f),
                        (int16_t)(tilt.right * 1000.0f), (uint8_t)tilt.dir, (uint8_t)(tilt.octave + 1), 0, 0, 0,
                        lp.d.length};
        log_add(&r);
    }
}

/* A finger still on a pad: its note is not in this pattern (any more), after a switch or a clear of an instrument. */
static void forget_held(void)
{
    for (int p = 0; p < 8; p++)
        for (int j = 0; j < playing[p].h.n; j++)
            playing[p].idx[j] = -1;
}

/* The events of the loop: its notes, the click, the sounds of a clear of an instrument and of the loop, the start
 * flash, a switch. */
static void loop_events(uint32_t now)
{
    struct lev ev[96];
    to_pattern();
    uint32_t t0 = DWT_CYCCNT;
    int n = looper_tick(now, ev, 96);
    uint32_t us = (DWT_CYCCNT - t0) / CYCLES_PER_US;
    for (int i = 0; i < n; i++) {
        switch (ev[i].type) {
        case LEV_UNDO:
            forget_held();
            voices_undo();
            STATUS->debug[4]++;
            break;
        case LEV_SWITCH: {
            forget_held();
            from_pattern(now);
            STATUS->debug[26] = us > STATUS->debug[26] ? us : STATUS->debug[26];
            STATUS->debug[29]++;
            struct rec r = {now, 5, (uint8_t)lp.pattern, (uint8_t)menu.inst, (uint8_t)lp.state, 0, 0, 0, 0, 0, 0, 0,
                            lp.d.length};
            log_add(&r);
            break;
        }
        case LEV_ON:
            voices_on(ev[i].inst, ev[i].sound, ev[i].pitch, (float)ev[i].vel / 127.0f, 1);
            break;
        case LEV_OFF:
            voices_off(ev[i].inst, ev[i].pitch);
            break;
        case LEV_PRESS:
            voices_press(ev[i].pitch, (int8_t)ev[i].vel, 1);
            break;
        case LEV_CLICK:
            voices_click();
            break;
        case LEV_START:
            start_ms = now;
            break;
        case LEV_CLEAR:
            voices_clear();
            STATUS->debug[5]++;
            break;
        default:
            voices_loop_off();
        }
    }
    if (preview_off && now >= preview_off)
        preview_stop();
    /* The tempo menu plays the click while the loop does not run. */
    if (menu.open == MENU_TEMPO && (lp.state == LOOP_EMPTY || lp.state == LOOP_STOP)) {
        uint32_t beat = (uint32_t)(60000.0f / ui.bpm);
        if (now - preview_beat >= beat) {
            preview_beat += beat;
            if (now - preview_beat >= beat)
                preview_beat = now;
            voices_click();
        }
    }
}

#ifndef DAILY
#define BENCH_BLOCKS 48
enum { BENCH_KNOCKS = 4, BENCH_NOTHING, BENCH_MIX };

/* Looper PRD 0007 M4: one case of the load test. Keys, bass and lead hold their notes; the drums and the knocks are
 * struck every 16 blocks (21 ms). */
static void bench_case(int world, int what, int sound)
{
    float buf[AUDIO_BLOCK];
    voices_init(AUDIO_RATE);
    voices_tempo(90.0f);
    voices_world(world);
    int n = 0, mix = what == BENCH_MIX;
    if (what == INST_KEYS || mix)
        for (int i = 0; i < (world ? VOICES_LOFI_KEYS : VOICES_KEYS); i++, n++)
            voices_on(INST_KEYS, sound, 50 + 2 * i, 0.8f, 0);
    if (what == INST_BASS || mix) {
        voices_on(INST_BASS, sound, 38, 0.8f, 0);
        n++;
    }
    if (what == INST_LEAD || mix) {
        voices_on(INST_LEAD, sound, 69, 0.8f, 0);
        n++;
    }
    int from = what == BENCH_KNOCKS ? DRUM_COIN : 0, to = what == INST_DRUMS ? 8 : DRUMS;
    if (what == INST_DRUMS || what == BENCH_KNOCKS || mix)
        n += to - from;
    uint32_t top = 0, sum = 0, first = 0;
    for (int b = 0; b <= BENCH_BLOCKS; b++) {
        if (b % 16 == 0 && (what == INST_DRUMS || what == BENCH_KNOCKS || mix))
            for (int d = from; d < to; d++)
                voices_on(INST_DRUMS, 0, d, 0.8f, 0);
        for (int i = 0; i < AUDIO_BLOCK; i++)
            buf[i] = 0;
        uint32_t t0 = DWT_CYCCNT;
        voices_render(buf, AUDIO_BLOCK);
        uint32_t dt = DWT_CYCCNT - t0;
        if (b > 0) {
            top = dt > top ? dt : top;
            sum += dt;
        } else {
            first = dt; /* block 0 starts the notes */
        }
    }
    struct rec r = {millis(), 8, (uint8_t)sound, (uint8_t)what, (uint8_t)world,
                    (int16_t)(first / 8 < 32767 ? first / 8 : 32767), 0, 0, 0, (uint8_t)n, 0,
                    (uint16_t)(top / 4), (uint16_t)(sum / BENCH_BLOCKS / 4)};
    log_add(&r);
}

static void bench(void)
{
    uint32_t t0 = millis();
    for (int world = 0; world < 2; world++) {
        bench_case(world, INST_DRUMS, 0);
        bench_case(world, BENCH_KNOCKS, 0);
        bench_case(world, BENCH_NOTHING, 0);
        for (int sound = 0; sound < VOICES_SOUNDS; sound++) {
            bench_case(world, INST_BASS, sound);
            bench_case(world, INST_KEYS, sound);
            bench_case(world, INST_LEAD, sound);
            bench_case(world, BENCH_MIX, sound);
        }
    }
    STATUS->debug[37] = millis() - t0;
}
#endif

static void buttons_tick(uint32_t down, uint32_t now)
{
    uint32_t pressed = down & ~buttons_down, before = buttons_down;
    buttons_down = down;
    if (down == 3u && pressed) { /* PRD 0004 F7: both show the charge level */
        if (before && now - first_ms < BOTH_MS)
            ui.volume = volume_before;
        show(SHOW_BATTERY, now);
        return;
    }
    if (pressed && !before) {
        first_ms = now;
        volume_before = ui.volume;
    }
    if (pressed) {
        repeat_at = now + REPEAT_MS;
    } else if ((down == 1u || down == 2u) && (int32_t)(now - repeat_at) >= 0) {
        pressed = down;
        repeat_at = now + REPEAT_EVERY_MS;
    }
    if (pressed & 1u)
        ui.volume = ui.volume < 95 ? ui.volume + 5 : 100;
    if (pressed & 2u)
        ui.volume = ui.volume > 5 ? ui.volume - 5 : 0;
    if (pressed & 3u)
        show(SHOW_VOLUME, now);
}

static uint8_t light(float v)
{
    return (uint8_t)(v > 255.0f ? 255.0f : v < 0 ? 0 : v);
}

static void fill(uint8_t r, uint8_t g, uint8_t b)
{
    for (int p = 0; p < 8; p++)
        led_rgb(p, r, g, b);
}

/* The root, as firmware/handpan/controls.c: one color an octave (blue from D2, orange from D3, magenta from D4), filling
 * clockwise from pad 1 at 1.5 semitones an LED; pad 1 white on each D. */
static void root_gauge(void)
{
    static const uint8_t color[3][3] = {{0, 80, 255}, {255, 100, 0}, {255, 0, 200}};
    int n = ui.root - ROOT_LOW, octave = n / 12, step = n % 12;
    for (int p = 0; p < 8; p++) {
        float v = (float)step / 1.5f - (float)p;
        v = v > 1 ? 1 : v < 0 ? 0 : v;
        uint8_t c[3];
        for (int k = 0; k < 3; k++) {
            float below = octave > 0 ? color[octave - 1][k] : 0;
            c[k] = (uint8_t)(below + ((float)color[octave < 3 ? octave : 2][k] - below) * v);
        }
        if (step == 0 && p == 0)
            c[0] = c[1] = c[2] = 160;
        led_rgb(p, c[0], c[1], c[2]);
    }
}

static float beat(uint32_t now)
{
    uint32_t len = (uint32_t)(60000.0f / ui.bpm), t = (now - preview_beat) % len;
    return t < 120 ? 1.0f - (float)t / 120.0f : 0;
}

/* The tempo, as firmware/handpan: 40 to 240 BPM clockwise from pad 1, 25 BPM an LED, blinking with the beat. */
static void tempo_gauge(uint32_t now)
{
    float lit = (ui.bpm - TEMPO_MIN) * 8.0f / (TEMPO_MAX - TEMPO_MIN), on = 0.35f + 0.65f * beat(now);
    int tip = lit >= 8.0f ? 7 : (int)lit;
    for (int p = 0; p < 8; p++) {
        float v = lit - (float)p;
        v = (v > 1 ? 1 : v < 0.15f ? (p == 0 ? 0.15f : 0) : v) * on;
        if (p == tip && now - ui.step_ms < 80)
            v = 1;
        led_rgb(p, light(220.0f * v), light(220.0f * v), light(220.0f * v));
    }
}

/* "A" held: the instruments (the picked one bright), the scale color, root and tempo white, a white blink at 400 ms;
 * PRD 0006: from 1.2 s on, without a menu pad and with a loop, all pads red: the release clears the picked instrument
 * (PRD 0008; or, after a double
 * tap, clears). */
static void setup_lights(uint32_t now)
{
    for (int p = 0; p < INSTRUMENTS; p++) {
        int div = p == menu.inst ? 1 : 6;
        led_rgb(p, (uint8_t)(inst_color[p][0] / div), (uint8_t)(inst_color[p][1] / div),
                (uint8_t)(inst_color[p][2] / div));
    }
    const uint8_t *c = scale_color[menu.scale];
    led_rgb(4, c[0] / 2, c[1] / 2, c[2] / 2);
    led_rgb(5, ui.root == 0 ? 60 : 160, ui.root == 0 ? 60 : 160, ui.root == 0 ? 60 : 160);
    led_rgb(6, 120, 120, 120);
    led_rgb(7, 120, 120, 120);
    if (!ui.menu && lp.state != LOOP_EMPTY && now - lp.a_ms >= LOOPER_UNDO_MS)
        fill(255, 0, 0);
    uint32_t t = now - ui.ready_ms;
    float w = t >= READY_MS ? 0 : t < 40 ? (float)t / 40.0f : (float)(READY_MS - t) / 210.0f;
    if (w > 0)
        for (int p = 0; p < 8; p++)
            led_rgb(p, light(READY_WHITE * w * 4), light(READY_WHITE * w * 4), light(READY_WHITE * w * 4));
}

/* The pattern menu: dark empty, dim used, bright the current one (also empty), the next one blinks; patterns 1-4
 * (8-bit) white, 5-8 (lofi, PRD 0007) amber, as a played pad. */
static void pattern_lights(uint32_t now)
{
    for (int p = 0; p < 8; p++) {
        int v = p == lp.pattern ? 200 : looper_pattern_used(p) ? 30 : 0;
        if (p == lp.next)
            v = now / 200 % 2 ? 200 : 0;
        int amber = p >= LOOPER_PATTERNS / 2;
        led_rgb(p, (uint8_t)v, (uint8_t)(amber ? v * 160 / 255 : v), (uint8_t)(amber ? 0 : v));
    }
}

/* An instrument's menu: the picked item bright in its color, the others dim (drums with no groove: all dim). */
static void item_lights(int inst, int picked)
{
    const uint8_t *c = inst_color[inst];
    for (int p = 0; p < 8; p++) {
        int div = p == picked ? 1 : 8;
        led_rgb(p, (uint8_t)(c[0] / div), (uint8_t)(c[1] / div), (uint8_t)(c[2] / div));
    }
}

/* The state of the loop, a played pad amber over it, the loop start a short flash, the click a pulse. */
static void play_lights(uint32_t now)
{
    float base[3];
    switch (lp.state) {
    case LOOP_EMPTY:
        base[0] = base[1] = base[2] = 14;
        break;
    case LOOP_FIRST:
    case LOOP_OVERDUB: {
        float pos = looper_pos(now) / 4.0f, f = pos - (float)(int)pos;
        float pulse = lp.state == LOOP_FIRST && pos >= 0 && f < 0.25f ? 1.0f - 4.0f * f : 0;
        base[0] = 110 + 120 * pulse;
        base[1] = base[2] = 0;
        break;
    }
    case LOOP_PLAY:
        base[0] = base[2] = 0;
        base[1] = 90;
        break;
    default:
        base[0] = base[2] = 0;
        base[1] = 18;
    }
    float s = start_ms && now - start_ms < START_MS ? 1.0f + 1.5f * (1.0f - (float)(now - start_ms) / START_MS) : 1;
    for (int p = 0; p < 8; p++) {
        float g = glow[p];
        led_rgb(p, light(base[0] * s * (1 - g) + 255 * g), light(base[1] * s * (1 - g) + 160 * g),
                light(base[2] * s * (1 - g)));
    }
    if (tilt_ms && now - tilt_ms < TILT_FLASH_MS) { /* the octave colors of the root gauge */
        static const uint8_t octave_color[3][3] = {{0, 80, 255}, {255, 100, 0}, {255, 0, 200}};
        const uint8_t *c = octave_color[octave_shown + 1];
        float f = 1.0f - (float)(now - tilt_ms) / (float)TILT_FLASH_MS;
        fill(light((float)c[0] * f), light((float)c[1] * f), light((float)c[2] * f));
    }
}

static void lights(uint32_t now)
{
    uint32_t t = now - ui.shown_ms;
    if (ui.shown == SHOW_BATTERY && t < BATTERY_SHOW_MS) {
        int n = daily_gauge(battery_v);
        struct rgb c = daily_gauge_color(n, day.low, power_usb() && (power_charging() || power_charger_on()), now);
        for (int p = 0; p < 8; p++)
            led_rgb(p, p < n ? c.r : 0, p < n ? c.g : 0, p < n ? c.b : 0);
        return;
    }
    if (ui.shown == SHOW_VOLUME && t < SHOW_MS) {
        float lit = (float)ui.volume * 8.0f / 100.0f;
        for (int p = 0; p < 8; p++) {
            float v = lit - (float)p;
            v = v > 1 ? 1 : v < 0 ? 0 : v;
            led_rgb(p, (uint8_t)(60.0f * v), (uint8_t)(140.0f * v), (uint8_t)(200.0f * v));
        }
        if (ui.volume == 0)
            led_rgb(0, 40, 0, 0);
    } else if (menu.open == MENU_DRUMS) {
        item_lights(INST_DRUMS, looper_groove_shown() - 1);
    } else if (menu.open >= MENU_BASS && menu.open <= MENU_LEAD) {
        item_lights(menu.open, menu.sound[menu.open]);
    } else if (menu.open == MENU_SCALE) {
        for (int p = 0; p < 8; p++) {
            int div = p == menu.scale ? 1 : 8;
            led_rgb(p, (uint8_t)(scale_color[p][0] / div), (uint8_t)(scale_color[p][1] / div),
                    (uint8_t)(scale_color[p][2] / div));
        }
    } else if (menu.open == MENU_PATTERN) {
        pattern_lights(now);
    } else if (menu.open == MENU_ROOT) {
        root_gauge();
    } else if (menu.open == MENU_TEMPO) {
        tempo_gauge(now);
    } else if (a_ready()) {
        if (!ui.ready) {
            ui.ready = 1;
            ui.ready_ms = now;
        }
        setup_lights(now);
    } else {
        play_lights(now);
    }
    for (int p = 0; p < 8; p++) /* about 60 ms after the lift, 600 ms while held */
        glow[p] *= touch_pads[p].on ? 0.993f : 0.7f;
    if (day.low && glow[7] < 0.1f) /* PRD 0004 F5: pad 8 dim red */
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

__attribute__((noreturn)) static void stay_off(void)
{
    for (;;) {
#ifdef DAILY
        watchdog_feed();
#endif
        power_off();
    }
}

/* PRD 0004 F3: the sound and the lights fade out (0.3 s), the loop and the settings are saved, then off. */
__attribute__((noreturn)) static void turn_off(void)
{
    for (int i = 9; i >= 0; i--) {
        float f = day.fade * (float)i / 10.0f;
        audio_volume((uint32_t)((float)ui.volume * f));
        leds_gain(f);
        leds_flush();
        delay_ms(30);
    }
    audio_mute(1);
    save();
    leds_shutdown();
    stay_off();
}

int main(void)
{
    board_init(IMAGE);
    leds_init();
    power_init();
#ifdef DAILY
    if (STATUS->restarts >= CRASH_LIMIT) { /* PRD 0004 F11: a firmware that crashes at once must not loop for ever */
        blink(5000, -1, 255, 0, 120);
        stay_off();
    }
#endif
    if (!power_usb() && power_battery() < BATTERY_OFF) { /* as stock: an empty battery blinks, then off */
        blink(3000, 7, 255, 0, 0);
        stay_off();
    }
    capsense_init();
    STATUS->debug[20] = (uint32_t)imu_init();
    voices_init(AUDIO_RATE);
    menu_init();
    looper_init(ui.bpm);
    load();
    voices_tempo(ui.bpm);
    daily_init(millis());
    log_init(sizeof(struct rec));
#ifndef DAILY
    bench();
    voices_init(AUDIO_RATE);
    voices_tempo(ui.bpm);
    voices_world(looper_lofi());
#endif
    audio_init();
    delay_ms(50);
    audio_volume((uint32_t)ui.volume);
    audio_mute(0);
#ifdef DAILY
    watchdog_start();
#endif

    struct cap_frame f;
    uint32_t start = millis(), next_vol = start, next_power = start, next_led = start, last_b = 0;
    uint32_t loop_t = DWT_CYCCNT;
    int intro = 0;
#ifndef DAILY
    uint32_t held = 0, end = END_TIMEOUT;
#endif
    for (;;) {
        uint32_t c = DWT_CYCCNT, us = (c - loop_t) / CYCLES_PER_US;
        loop_t = c;
        if (us > STATUS->debug[6] && millis() - start > 1000)
            STATUS->debug[6] = us;
        uint32_t now = millis();
#ifdef DAILY
        watchdog_feed();
        if (STATUS->restarts && now - start > CLEAN_RUN_MS)
            STATUS->restarts = 0;
#else
        if (now - start >= RUN_MS)
            break;
#endif
        if (intro < 8 && now - start >= (uint32_t)intro * INTRO_STEP_MS) { /* the zig-zag, lowest note first */
            static const uint8_t zigzag[8] = {3, 4, 2, 5, 1, 6, 0, 7};
            glow[zigzag[intro++]] = 1.0f;
        }
        if (capsense_read(&f))
            read_pads(&f, now);
        read_imu(now);
        loop_events(now);
        if (last_touch == now)
            daily_used(now);

        uint32_t all = buttons(), b = all & 3u, pressed = b & ~last_b;
        last_b = b;
        if (pressed)
            daily_used(now);
        buttons_tick(b, now);
#ifndef DAILY
        held = b == 3u ? (held ? held : now) : 0;
        if (held && now - held > HOLD_MS) {
            end = END_BUTTON;
            break;
        }
#endif
        if (daily_tick((int)(all >> 2 & 1u), power_usb(), now) != DAILY_RUN)
            turn_off();
        leds_gain(day.fade);
        if (now >= next_vol) {
            for (int p = 0; p < AUDIO_PARTS; p++) {
                STATUS->debug[16 + p] = audio_worst[p];
                STATUS->debug[18 + p] = audio_part_max[p];
            }
            audio_volume((uint32_t)((float)ui.volume * day.fade));
            STATUS->debug[8] = (uint32_t)ui.volume;
            STATUS->debug[12] = lp.d.count;
            STATUS->debug[13] = lp.d.layers;
            STATUS->debug[14] = lp.d.length;
            STATUS->debug[27] = (uint32_t)lp.pattern;
            STATUS->debug[34] = audio_lofi_max;
            STATUS->debug[28] = (uint32_t)(lp.d.count + lp.others);
            next_vol += 100;
        }
        if (now >= next_led) {
            lights(now);
            next_led += LED_MS;
        }
        leds_flush_max(2);
        if (now >= next_power) {
            next_power += 1000;
            float v = power_battery();
            battery_v = v;
            STATUS->debug[7] = (uint32_t)(v * 1000.0f);
            if (!STATUS->debug[25])
                STATUS->debug[25] = STATUS->debug[7];
            STATUS->debug[21] += (uint32_t)power_charger_on();
            STATUS->debug[22] += (uint32_t)power_usb();
            if (lp.state == LOOP_PLAY || lp.state == LOOP_OVERDUB) /* a playing loop counts as use (F2) */
                daily_used(now);
            int empty = power_task(v, 0);
            daily_battery(v, power_usb());
            if (empty)
                turn_off();
        }
    }
#ifndef DAILY
    STATUS->debug[24] = (uint32_t)lp.state;
    audio_mute(1);
    save();
    leds_shutdown();
    if (!power_usb())
        power_off();
    enter_dfu(end);
#endif
}
