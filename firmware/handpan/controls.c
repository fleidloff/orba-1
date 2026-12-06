#include "controls.h"

#include "ambience.h"
#include "dial.h"

#define CENTER 8
#define TAP_GAP_MS 2000u /* tap tempo: a longer gap starts a new count */
#define FAST_MS 80u      /* tempo dial: under 80 ms from pad to pad (45 degrees, 3 steps) is fast, 5 BPM a step */
#define EDIT_MS 4000u    /* an open setting closes after this time without a touch */
#define REPEAT_MS 400u   /* a held Vol+ or Vol- repeats after this time */
#define REPEAT_EVERY_MS 100u
#define BOTH_MS 300u     /* Vol+ and Vol- pressed within this time: the first press does not change the volume */
#define ROOM_STEP 4      /* the room mix: 4 % a dial step (15 degrees), 0..100 in about 1.5 turns */

struct controls ctl;

static int setup_touch[8];      /* no note: 1 = with "A" held, a tap on its lift; 2 = in an open setting, no tap */
static uint32_t taps[3];        /* tap tempo: the touch times of the last three taps on pad 7 */
static int tap_count;
static int a_closed; /* this touch on "A" closed an open setting: no Ding, no damp */
/* The times of the last three tempo steps. The angle runs unevenly inside a pad (the outer sensors are 15 and 30
 * degrees apart), so the speed is measured over one pad: 45 degrees, 3 steps. */
static uint32_t tempo_steps[3];
static int tempo_count;
static uint32_t buttons_down, repeat_at, first_ms;
static int volume_before;

void controls_init(uint32_t now)
{
    ctl = (struct controls){
        .dial_pad = -1, .edit = -1, .scale = 3 /* Kurd, PRD 0028 F14 */, .volume = 40, .bpm = 90.0f, .beat_ms = now, .room = 1, .room_mix = 36};
    a_closed = 0;
    for (int p = 0; p < 8; p++)
        setup_touch[p] = 0;
    tap_count = 0;
    buttons_down = 0;
}

static int clamp(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

void controls_save(struct controls_saved *s)
{
    *s = (struct controls_saved){.version = CONTROLS_SAVED_VERSION,
                                 .scale = (uint8_t)ctl.scale,
                                 .room = (uint8_t)ctl.room,
                                 .room_mix = (uint8_t)ctl.room_mix,
                                 .vibration = (uint8_t)ctl.vibration,
                                 .drums = (uint8_t)ctl.drums,
                                 .drum_pattern = (uint8_t)ctl.drum_pattern,
                                 .bass = (uint8_t)ctl.bass,
                                 .bass_pattern = (uint8_t)ctl.bass_pattern,
                                 .ambience = (uint8_t)ctl.ambience,
                                 .ambience_pick = (uint8_t)ctl.ambience_pick,
                                 .volume = (uint8_t)ctl.volume,
                                 .root = (int8_t)ctl.root,
                                 .sound = (uint8_t)ctl.sound,
                                 .bpm10 = (uint16_t)(ctl.bpm * 10.0f + 0.5f)};
}

int controls_restore(const struct controls_saved *s, uint32_t now)
{
    /* PRD 0008 F7: the old ambiences on the new pads; rain, ocean, wind, forest to the nearest kept sound */
    static const uint8_t old_pick[8] = {4, 4, 5, 5, 7, 6, 7, 7};
    if (s->version != CONTROLS_SAVED_VERSION && s->version != 1)
        return 0;
    ctl.scale = clamp(s->scale, 0, 7);
    ctl.root = clamp(s->root, ROOT_LOW, ROOT_HIGH);
    ctl.bpm = (float)clamp(s->bpm10, (int)(TEMPO_MIN * 10), (int)(TEMPO_MAX * 10)) / 10.0f;
    ctl.beat_ms = now;
    ctl.room = s->room != 0;
    ctl.room_mix = clamp(s->room_mix, 0, 100);
    ctl.vibration = clamp(s->vibration, 0, 3);
    ctl.drum_pattern = clamp(s->drum_pattern, 0, 7);
    ctl.bass_pattern = clamp(s->bass_pattern, 0, 7);
    ctl.drums = ctl.bass = ctl.ambience = 0; /* PRD 0009 F8: the Orba starts quiet, the picks stay */
    ctl.ambience_pick = clamp(s->ambience_pick, 0, 7);
    if (s->version == 1)
        ctl.ambience_pick = old_pick[ctl.ambience_pick];
    ctl.volume = clamp(s->volume, 0, VOLUME_START_MAX);
    ctl.sound = s->sound < 8 ? s->sound : 0;
    return 1;
}

static int open_setup(struct action *out)
{
    if (ctl.setup)
        return 0;
    ctl.setup = 1;
    *out = (struct action){DO_CHOKE, 0, 0, 0};
    return 1;
}

static void show(int what, uint32_t now)
{
    ctl.shown = what;
    ctl.shown_ms = now;
}

/* A new tempo that keeps the beat phase, so the band and the lights do not jump. */
static void set_tempo(float bpm, uint32_t now)
{
    bpm = bpm < TEMPO_MIN ? TEMPO_MIN : bpm > TEMPO_MAX ? TEMPO_MAX : bpm;
    float old = 60000.0f / ctl.bpm, len = 60000.0f / bpm;
    float phase = (float)((now - ctl.beat_ms) % (uint32_t)old) / old;
    ctl.beat_ms = now - (uint32_t)(phase * len);
    ctl.bpm = bpm;
}

static int tap_tempo(uint32_t t_on, uint32_t now)
{
    if (tap_count > 0 && t_on - taps[(tap_count - 1) % 3] > TAP_GAP_MS)
        tap_count = 0;
    taps[tap_count % 3] = t_on;
    tap_count++;
    show(SHOW_TEMPO, now);
    if (tap_count < 3)
        return 0;
    float bpm = 2 * 60000.0f / (float)(t_on - taps[(tap_count - 3) % 3]);
    ctl.bpm = bpm < TEMPO_MIN ? TEMPO_MIN : bpm > TEMPO_MAX ? TEMPO_MAX : bpm;
    ctl.beat_ms = now;
    return 1;
}

static int is_menu(int p)
{
    return p >= 0 && p <= 4;
}

static int is_dial(int p)
{
    return p == 5 || p == 6 || p == 7;
}

int controls_show_of(int p)
{
    static const int shows[8] = {SHOW_DRUMS, SHOW_BASS, SHOW_AMBIENCE, SHOW_SOUND,
                                 SHOW_SCALE, SHOW_ROOT, SHOW_TEMPO,    SHOW_ROOM};
    return shows[p];
}

static int *pattern_of(int edit)
{
    return edit == 0 ? &ctl.drum_pattern : edit == 1 ? &ctl.bass_pattern : &ctl.ambience_pick;
}

void controls_menu_light(int what, int p, uint8_t rgb[3])
{
    static const uint8_t color[4][3] = {{255, 110, 0}, {0, 90, 255}, {40, 220, 60}, {140, 40, 255}};
    int m = what == SHOW_DRUMS ? 0 : what == SHOW_BASS ? 1 : p < AMBIENCE_DRONES ? 3 : 2;
    int on = m == 0 ? ctl.drums : m == 1 ? ctl.bass : ctl.ambience;
    int div = on && p == *pattern_of(m < 2 ? m : 2) ? 1 : 10;
    for (int c = 0; c < 3; c++)
        rgb[c] = (uint8_t)(color[m][c] / div);
}

void controls_root_light(int p, uint8_t rgb[3])
{
    static const uint8_t color[3][3] = {{0, 80, 255}, {255, 100, 0}, {255, 0, 200}};
    int n = ctl.root - ROOT_LOW, octave = n / 12, step = n % 12;
    float v = (float)step / 1.5f - (float)p;
    v = v > 1 ? 1 : v < 0 ? 0 : v;
    for (int c = 0; c < 3; c++) {
        float below = octave > 0 ? color[octave - 1][c] : 0;
        rgb[c] = (uint8_t)(below + ((float)color[octave < 3 ? octave : 2][c] - below) * v);
    }
    if (step == 0 && p == 0)
        rgb[0] = rgb[1] = rgb[2] = 160;
}

/* A tap on pad k in a menu: the drum or bass pattern or the ambience k (on; the lit one again: off), sound k (a soft
 * Ding in it, also on the lit one), or scale k.
 * The band is the drums and the bass that are on (PRD 0009): the first of them to turn on starts it, this lift is
 * beat 1; the second joins the running bar. */
static int pick(int k, uint32_t now, struct action *out)
{
    int *on = ctl.edit == 0 ? &ctl.drums : ctl.edit == 1 ? &ctl.bass : &ctl.ambience;
    int *pattern = pattern_of(ctl.edit), band = ctl.drums || ctl.bass;
    show(controls_show_of(ctl.edit), now);
    if (ctl.edit == 4) {
        ctl.scale = k;
        *out = (struct action){DO_TUNE, 0, 0, 0};
        return 1;
    }
    if (ctl.edit == 3) {
        ctl.sound = k;
        out[0] = (struct action){DO_SOUND, 0, 0, 0};
        out[1] = (struct action){DO_STRIKE, 0, 0.3f, 0}; /* as the root step */
        return 2;
    }
    *on = !(*on && *pattern == k);
    *pattern = k;
    if (!band && (ctl.drums || ctl.bass))
        ctl.beat_ms = now;
    *out = (struct action){ctl.edit == 2 ? DO_AMBIENCE : DO_PATTERN, 0, 0, 0};
    return 1;
}

/* Open or close a setting. The tempo setting plays the click as a preview, so the band must follow (DO_BAND). */
static int set_edit(int p, uint32_t now, struct action *out)
{
    int old = ctl.edit;
    ctl.edit = p;
    ctl.edit_ms = now;
    if (p >= 0)
        show(controls_show_of(p), now);
    if ((old == 6) == (p == 6))
        return 0;
    *out = (struct action){DO_BAND, 0, 0, 0};
    return 1;
}

static int tap(int p, uint32_t t_on, uint32_t now, struct action *out)
{
    if (is_menu(ctl.edit))
        return pick(p, now, out);
    switch (p) {
    case 0:
    case 1:
    case 2: { /* PRD 0006: the opening tap toggles the sound */
        int k = set_edit(p, now, out);
        return k + pick(*pattern_of(p), now, out + k);
    }
    case 3: /* PRD 0007: opening changes nothing, a sound is never off */
    case 4:
        return set_edit(p, now, out);
    case 5:
        if (ctl.edit != 5)
            return set_edit(5, now, out);
        ctl.root = ctl.root + 12 <= ROOT_HIGH ? ctl.root + 12 : ROOT_LOW + (ctl.root - ROOT_LOW) % 12;
        show(SHOW_ROOT, now);
        out[0] = (struct action){DO_TUNE, 0, 0, 0};
        out[1] = (struct action){DO_STRIKE, 0, 0.3f, 0}; /* a soft Ding lets you hear the new root */
        return 2;
    case 6: { /* every tap counts for tap tempo, also the one that opens the setting */
        int set = tap_tempo(t_on, now);
        if (ctl.edit != 6)
            return set_edit(6, now, out);
        if (!set)
            return 0;
        *out = (struct action){DO_BAND, 0, 0, 0};
        return 1;
    }
    default: { /* pad 8: the tap that opens the room turns it on, more taps turn it off and on */
        int k = 0;
        if (ctl.edit != 7) {
            k = set_edit(7, now, out);
            ctl.room = 1;
        } else {
            ctl.room = !ctl.room;
            show(SHOW_ROOM, now);
        }
        out[k] = (struct action){DO_ROOM, 0, 0, 0};
        return k + 1;
    }
    }
}

/* PRD 0013: before its damp, "A" is a note and a pad joins it as a chord. */
static int a_held(void)
{
    return touch_pads[CENTER].on && (touch_pads[CENTER].damped || a_closed || ctl.setup);
}

static int pads_on(void)
{
    for (int p = 0; p < 8; p++)
        if (touch_pads[p].on)
            return 1;
    return 0;
}

int controls_touch(const struct touch_event *ev, int n, uint32_t now, struct action *out)
{
    int k = 0;
    for (int i = 0; i < n; i++) {
        int p = ev[i].pad;
        if (ev[i].type == TOUCH_STRIKE) {
            if (p == CENTER) {
                if (ctl.edit >= 0 && !ctl.setup) {
                    a_closed = 1;
                    k += set_edit(-1, now, &out[k]);
                } else if (!ctl.setup) {
                    out[k++] = (struct action){DO_STRIKE, 0, ev[i].strength, 0};
                }
            } else if (a_held() || ctl.dial_pad >= 0 || ctl.edit >= 0) {
                if (a_held())
                    k += open_setup(&out[k]);
                if (ctl.dial_pad < 0)
                    ctl.dial_pad = p;
                setup_touch[p] = a_held() ? 1 : 2;
            } else {
                out[k++] = (struct action){DO_STRIKE, (uint8_t)(p + 1), ev[i].strength, ev[i].position};
            }
        } else if (ev[i].type == TOUCH_DAMP) {
            if (p == CENTER ? !ctl.setup && !a_closed : !setup_touch[p])
                out[k++] = (struct action){DO_DAMP, (uint8_t)(p == CENTER ? 0 : p + 1), 0, 0};
            if (p == CENTER && !ctl.setup && !a_closed && !buttons_down && !pads_on()) {
                ctl.ready = 1;
                ctl.ready_ms = now;
            }
        } else if (p == CENTER) {
            ctl.setup = 0;
            ctl.ready = 0;
            a_closed = 0;
            ctl.edit_ms = now;
        } else if (setup_touch[p]) {
            int with_a = setup_touch[p] == 1;
            setup_touch[p] = 0;
            if ((with_a || is_menu(ctl.edit)) && !ctl.dialing)
                k += tap(p, touch_pads[p].t_on, now, &out[k]);
        }
    }
    return k;
}

int controls_buttons(uint32_t down, uint32_t now, struct action *out)
{
    uint32_t pressed = down & ~buttons_down, before = buttons_down;
    buttons_down = down;
    if (!touch_pads[CENTER].on && down == 3u && pressed) { /* PRD 0004 F7: both show the charge level */
        if (before && now - first_ms < BOTH_MS)
            ctl.volume = volume_before;
        show(SHOW_BATTERY, now);
        return 0;
    }
    if (pressed && !before) {
        first_ms = now;
        volume_before = ctl.volume;
    }
    if (pressed) {
        repeat_at = now + REPEAT_MS;
    } else if ((down == 1u || down == 2u) && !touch_pads[CENTER].on && (int32_t)(now - repeat_at) >= 0) {
        pressed = down;
        repeat_at = now + REPEAT_EVERY_MS;
    }
    if (!touch_pads[CENTER].on) {
        if (pressed & 1u)
            ctl.volume = ctl.volume < 95 ? ctl.volume + 5 : 100;
        if (pressed & 2u)
            ctl.volume = ctl.volume > 5 ? ctl.volume - 5 : 0;
        if (pressed & 3u)
            show(SHOW_VOLUME, now);
        return 0;
    }
    if (!(pressed & 3u))
        return 0;
    int k = open_setup(out);
    if (pressed & 1u && ctl.vibration < 3)
        ctl.vibration++;
    if (pressed & 2u && ctl.vibration > 0)
        ctl.vibration--;
    show(SHOW_VIBRATION, now);
    return k;
}

int controls_dial(uint32_t now, struct action *out)
{
    int held = dial.on, k = 0;
    for (int p = 0; p < 8; p++)
        held |= setup_touch[p];
    if (held && ctl.edit >= 0)
        ctl.edit_ms = now;
    if (!held) { /* the gesture is over */
        ctl.dial_pad = -1;
        ctl.dialing = 0;
        tempo_count = 0;
        if (ctl.edit >= 0 && !touch_pads[CENTER].on && now - ctl.edit_ms > EDIT_MS)
            return set_edit(-1, now, out);
        return 0;
    }
    if (!dial.moved || (!ctl.setup && ctl.edit < 0)) /* two fingers of a chord also move the ring angle */
        return 0;
    ctl.dialing = 1;
    /* With "A" held the pad where the turn started decides (and opens its setting); without, the open setting. */
    if (ctl.setup) {
        if (ctl.dial_pad < 0 || !is_dial(ctl.dial_pad))
            return 0;
        if (ctl.edit != ctl.dial_pad)
            k = set_edit(ctl.dial_pad, now, out);
    }
    int p = ctl.edit, n;
    out += k;
    if (p == 5 && (n = dial_steps(45.0f)) != 0) {
        int root = clamp(ctl.root + n, ROOT_LOW, ROOT_HIGH);
        show(SHOW_ROOT, now);
        if (root == ctl.root)
            return k;
        ctl.root = root;
        ctl.step_ms = now;
        out[0] = (struct action){DO_TUNE, 0, 0, 0};
        out[1] = (struct action){DO_STRIKE, 0, 0.3f, 0}; /* a soft Ding lets you hear the new root */
        return k + 2;
    }
    if (p == 6 && (n = dial_steps(15.0f)) != 0) {
        int fast = tempo_count >= 3 && now - tempo_steps[tempo_count % 3] < FAST_MS;
        tempo_steps[tempo_count++ % 3] = now;
        set_tempo(ctl.bpm + (float)(n * (fast ? 5 : 1)), now);
        ctl.step_ms = now;
        show(SHOW_TEMPO, now);
        *out = (struct action){DO_TEMPO, 0, 0, 0};
        return k + 1;
    }
    if (p == 7 && (n = dial_steps(15.0f)) != 0) {
        int mix = ctl.room_mix + ROOM_STEP * n;
        ctl.room_mix = mix > 100 ? 100 : mix < 0 ? 0 : mix;
        ctl.room = 1;
        ctl.step_ms = now;
        show(SHOW_ROOM, now);
        *out = (struct action){DO_ROOM, 0, 0, 0};
        return k + 1;
    }
    if (is_dial(p)) /* keep the value on the LEDs while the finger is on the ring */
        show(controls_show_of(p), now);
    return k;
}
