/* Play mode and setup mode of PRD 0003, on the pads of PRD 0009: what a touch or a button does. A volume button
 * while "A" is held chokes the Ding and opens setup mode; so does a pad, once "A" is damped (held 400 ms) or its
 * touch closed a setting (PRD 0013); before that, the pad plays with the Ding as a chord. "A" damped with no pad and
 * no button held sets ctl.ready, the white flash of PRD 0017. A pad tap in setup mode
 * acts on its lift, unless the finger turned (the
 * dial, dial.c). "A" + tap on any pad 1..8 opens that setting until a tap on "A" or 4 s without a touch. The tap
 * that opens the drum, bass or ambience menu turns that sound off, or on with its last pattern (PRD 0006). In the
 * menus (pad 1 drums, 2 bass, 3 ambience: drones on pads 1-4, natural sounds on 5-8, PRD 0008; 4 sound, PRD 0007;
 * 5 scale): a tap on pad k picks pattern, ambience, sound or scale k; a tap on the lit drum or bass pattern or
 * ambience turns it off; a new sound strikes a soft Ding in it. The band plays while the drums or the bass are on;
 * the first to turn on starts it (beat 1), the second joins. Root (pad 6) and tempo (pad 7): more taps on the pad
 * with "A" held step it (root +1 octave, wrapping to the lowest octave of the note, PRD 0014; tap tempo); with "A" released, a finger turned anywhere on the ring dials it. Room (pad 8): the tap that opens it turns it on,
 * more taps with "A" held turn it off and on; the dial sets the mix (and turns it on).
 * Portable C: tools/test_controls.c checks it. */
#pragma once
#include <stdint.h>

#include "touch.h"

#define ROOT_LOW (-12) /* the root in semitones from D3: the Ding from D2 to D5 (PRD 0014) */
#define ROOT_HIGH 24
#define TEMPO_MIN 40.0f
#define TEMPO_MAX 240.0f

enum {
    SHOW_NONE, SHOW_DRUMS, SHOW_BASS, SHOW_SCALE, SHOW_ROOT, SHOW_TEMPO, SHOW_VIBRATION, SHOW_VOLUME, SHOW_AMBIENCE, SHOW_ROOM, SHOW_BATTERY,
    SHOW_SOUND
};

struct controls {
    int setup;                      /* "A" held and a second input came */
    int dialing;                    /* the finger of a setup touch turned: its pad is ctl.dial_pad */
    int dial_pad;                   /* the first pad of the touch gesture; -1 = no gesture */
    int edit;                       /* the open setting, its pad: 0 drums, 1 bass, 2 ambience, 3 sound, 4 scale,
                                     * 5 root, 6 tempo, 7 room */
    uint32_t edit_ms;               /* the last touch while a setting is open */
    uint32_t step_ms;               /* the last value change by the dial (the lights flash on it) */
    int scale, root;                /* 0..7; semitones from D3, -12..24: the Ding from D2 to D5 (PRD 0014) */
    int sound;                      /* 0..7: handpan, singing bowl, bell, kalimba, marimba, steel pan, santur,
                                     * acoustic guitar (PRD 0007) */
    int drums, bass;                /* on / off; the band plays the ones that are on, no band while both are off */
    int drum_pattern, bass_pattern; /* 0..7: pattern 1..8 */
    int ambience, ambience_pick;    /* on / off; 0..7: tanpura, shruti box, soft pad, overtone drone (the drones),
                                     * water drops, waterfall, fireside, night (PRD 0008) */
    int room, room_mix;             /* the room sound (M9): on / off; the mix 0..100 % in steps of 4 */
    int vibration;                  /* 0 off .. 3 high */
    int volume;                     /* 0..100 */
    float bpm;
    uint32_t beat_ms;               /* the clock: beat 1 of bar 1 */
    int ready;                      /* PRD 0017: "A" alone was damped, a pad tap opens setup; the lights flash */
    uint32_t ready_ms;
    int shown;                      /* the last setup change, for the lights */
    uint32_t shown_ms;
};

extern struct controls ctl;

/* What the sound must do. TUNE: the scale or the root changed. BAND: the tempo setting opened or closed (the click
 * preview), or the tempo was tapped (restart at beat 1). TEMPO: only the tempo changed, keep the band playing.
 * PATTERN: the drums or the bass changed (on, off, pattern): the band follows, and restarts at beat 1 when ctl.beat_ms
 * is now. AMBIENCE: the ambience changed (fade in, crossfade or fade out). ROOM: the room sound changed (on, off,
 * mix). SOUND: the sound changed. */
enum { DO_STRIKE = 1, DO_DAMP, DO_CHOKE, DO_TUNE, DO_BAND, DO_TEMPO, DO_PATTERN, DO_AMBIENCE, DO_ROOM, DO_SOUND };

struct action {
    uint8_t type, note; /* note 0 = the Ding, 1..8 = pads 1..8 */
    float strength, position;
};

#define CONTROL_ACTIONS (2 * TOUCH_EVENTS)

/* The settings kept over a power cycle (PRD 0003 F9, M10), 16 bytes. A new layout gets a new version, and
 * controls_restore keeps reading the old ones. Version 2 (PRD 0008): ambience_pick is the new pad; version 1 saved
 * the 8 old ambiences. PRD 0007 puts the sound into the spare byte of version 2: old saves have 0 there, the
 * handpan. */
#define CONTROLS_SAVED_VERSION 2
#define VOLUME_START_MAX 60 /* the saved volume comes back, but never louder (Frederik, M10) */

struct controls_saved {
    uint8_t version, scale, room, room_mix, vibration, drums, drum_pattern, bass;
    uint8_t bass_pattern, ambience, ambience_pick, volume;
    int8_t root;
    uint8_t sound;
    uint16_t bpm10; /* BPM x 10 */
};
_Static_assert(sizeof(struct controls_saved) == 16, "saved settings layout");

void controls_init(uint32_t now_ms);
int controls_touch(const struct touch_event *ev, int n, uint32_t now_ms, struct action *out);
/* The buttons held now (bit 0 Vol+, bit 1 Vol-), every loop pass: a press acts at once; Vol+ or Vol- alone, held
 * without "A", repeats after 400 ms every 100 ms. Both pressed without "A" show the charge level (SHOW_BATTERY,
 * PRD 0004 F7); when the second comes within 300 ms of the first, the volume stays as it was. */
int controls_buttons(uint32_t down, uint32_t now_ms, struct action *out);
int controls_dial(uint32_t now_ms, struct action *out); /* after dial_frame and controls_touch, each frame */
void controls_save(struct controls_saved *s);
/* 0 for a version it does not know (ctl stays as it is); values out of range are clamped. The drums, the bass and the
 * ambience come back off with their last picks (PRD 0009 F8): the Orba starts quiet. */
int controls_restore(const struct controls_saved *s, uint32_t now_ms);
/* The light of pad p in the drum, bass or ambience menu (what: SHOW_DRUMS, SHOW_BASS, SHOW_AMBIENCE): dim, the one
 * that plays bright; drums orange, bass blue; ambience: the drones violet, the natural sounds green (PRD 0008 F6). */
void controls_menu_light(int what, int p, uint8_t rgb[3]);
int controls_show_of(int pad); /* the SHOW_ of the setting on that pad */
/* The light of pad p in the root gauge (PRD 0014 F4): one color an octave, blue D2..C#3, orange D3..C#4, magenta
 * D4..C#5, filling clockwise from pad 1 at 1.5 semitones an LED over the full ring of the octave below; pad 1 white on
 * each D. */
void controls_root_light(int p, uint8_t rgb[3]);
