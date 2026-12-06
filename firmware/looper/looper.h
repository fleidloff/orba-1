/* Looper PRD 0001: the loop and the loop button "A", as a looper pedal (TC Electronic Ditto). The loop keeps notes
 * on 16ths (steps), not audio. A tap on "A" acts at its press (looper PRD 0012: 60 ms later, when no pad was struck
 * that close before or after it; a take closes by the time of the strike): empty -> the first take (the click starts), the first
 * take -> closed (it grows to whole bars, recording goes on to its end), play <-> overdub, stop -> play (at the
 * release: a stopped loop has no clock to keep). A press that turns into a hold (400 ms) takes its action back.
 * A second press within 400 ms of a tap's release stops; held and released after 1.2 s it clears the loop. A hold
 * released after 1.2 s without a menu pad clears the picked instrument from the pattern, in all its layers (looper
 * PRD 0008, in place of undo; 1.2 s since looper PRD 0006). Looper PRD 0002: a note keeps its sound; a groove
 * is the drum track of the loop (not a layer): on an empty loop it plays at once with no length, a free groove that
 * the next take gives its length (looper PRD 0008), on a playing
 * loop it starts on the next bar, in the first take it plays in place of the click; a fill on the last count.
 * Looper PRD 0003: 8 patterns (loops), each with its tempo, scale, root and groove. The current one is in lp.d; the
 * bank keeps all 8 packed, one after the other. A switch from a pattern that plays comes at its end (after a first
 * take: at the end of its first played pass), from a stopped or empty one at once. Looper PRD 0007: patterns 1-4
 * are 8-bit, 5-8 lofi; in a lofi pattern the grooves are the lofi ones, every second 16th of the loop plays late, and
 * an empty one reached from an 8-bit pattern starts at 80 BPM. Looper PRD 0014: the press of a held lead note
 * (aftertouch) is kept as press entries after the note, at most one a 16th; the playback sends them as LEV_PRESS.
 * Portable C: tools/test_looper.c checks it. */
#pragma once
#include <stdint.h>

#define LOOPER_NOTES 2000
#define LOOPER_LAYERS 64
#define LOOPER_MAX_BEATS 64 /* 16 bars of 4/4 */
#define LOOPER_HOLD_MS 400u
#define LOOPER_UNDO_MS 1200u /* looper PRD 0006: 0.4 s for a menu, then 0.8 s more (was 800) */
#define LOOPER_DOUBLE_MS 400u
#define LOOPER_ALONE_MS 60u /* looper PRD 0012: a pad struck closer to "A" than this cancels it */
#define LOOPER_FORMAT_1 0x4C4F4F50u /* "LOOP": version 1 of the saved block (PRD 0001) */
#define LOOPER_FORMAT 0x4C4F4F32u   /* "LOO2": version 2, a note's sound and the groove (PRD 0002) */
#define LOOPER_BANK 0x4C4F4F33u     /* "LOO3": version 3, the bank of 8 patterns (PRD 0003) */
#define LOOPER_BANK4 0x4C4F4F34u    /* "LOO4": version 4, press entries (looper PRD 0014); saved only with one in it */
#define LOOPER_PRESS 0x20           /* in inst: a press entry of a lead note, vel = its press step (int8_t) from its step on */
#define LOOPER_PATTERNS 8
#define LOOPER_BANK_NOTES 6000
#define LOOPER_SWING 2         /* looper PRD 0007: ticks of a 24th of a beat (a 16th is 6) */
#define LOOPER_LOFI_BPM 80.0f

enum { LOOP_EMPTY, LOOP_FIRST, LOOP_PLAY, LOOP_OVERDUB, LOOP_STOP };
enum { INST_DRUMS, INST_BASS, INST_KEYS, INST_LEAD, INSTRUMENTS };
/* The drums 0..7 are the pads'; looper PRD 0004: a knock on the side plays the coin, a knock from below the jump. */
enum { DRUM_COIN = 8, DRUM_JUMP, DRUMS };
/* What the sound and the lights must do: a note of the loop on or off, the click, the loop's start (a light flash),
 * the sounds of a clear of an instrument (LEV_UNDO) and of the loop, all held notes of the loop off; LEV_PRESS: the
 * press step ((int8_t)vel) of a held lead note of the loop (looper PRD 0014). */
enum { LEV_ON = 1, LEV_OFF, LEV_CLICK, LEV_START, LEV_UNDO, LEV_CLEAR, LEV_ALL_OFF, LEV_SWITCH, LEV_PRESS };

struct lnote {
    uint16_t step;   /* 16ths from the start of the loop */
    uint8_t len;     /* 16ths; 0 while the finger is still on the pad */
    uint8_t inst, pitch, vel, pad; /* inst: the instrument, its sound << 2; pitch: MIDI, or the drum 0..9; vel 1..127 */
    uint8_t skip;    /* recorded ahead of the play position in this pass: 1 skip its start, 2 then its end */
};

/* LEV_SWITCH: another pattern is current; its tempo, scale and root are in lp; a live note's index is stale. */
struct lev {
    uint8_t type, inst, pitch, vel, sound;
};

/* The current pattern, and the saved block of PRD 0001 and 0002 (version 1 and 2, loaded as pattern 1). */
struct looper_data {
    uint32_t format;
    uint8_t user[16];
    uint16_t length, layers, count, groove; /* length in steps, 0 = no loop; groove 1..8, 0 = none */
    uint16_t layer_start[LOOPER_LAYERS];
    struct lnote notes[LOOPER_NOTES];
};

/* A pattern in the bank. Its notes follow the notes of the patterns before it. */
struct pattern {
    uint16_t length, layers, count, groove, bpm10;
    uint8_t scale;
    int8_t root;
    uint16_t layer_start[LOOPER_LAYERS];
};

/* The saved block of PRD 0003: the image saves it in one piece (store.c) with its own settings in user. */
struct looper_bank {
    uint32_t format;
    uint8_t user[16];
    uint16_t current, spare;
    struct pattern p[LOOPER_PATTERNS];
    struct lnote notes[LOOPER_BANK_NOTES];
};

extern struct looper_bank bank; /* the image puts it in SRAM1 */

struct looper {
    int state;
    int confirmed;  /* the first take: its tap was released, the click sounds */
    int started;    /* the first take: the first note set the start of the loop */
    int extend;     /* the first take grew: recording goes on to the end of this pass */
    float bpm;
    uint32_t t0;    /* the clock: pos0 steps at t0 ms (from the start of the loop; before it, from the arm) */
    float pos0;
    int last;       /* the last step crossed by the playback, from the start of this pass */
    int gtick;      /* the last groove tick crossed, as last */
    int groove_next; /* 1..8: the groove that starts on the next bar */
    int pass;       /* passes since the loop started: a loop of 1 bar fills every 4th */
    int crash;      /* the pass before ended with a fill */
    uint32_t changes; /* counts every change of the loop: the image saves when it moved */
    int pattern, next; /* the current pattern; the one after it, -1 = none */
    int others;        /* the notes of the other patterns in the bank */
    uint8_t scale;     /* of the current pattern, set by the image; the switch brings them back */
    int8_t root;
    int a_down, a_held, a_second, a_menu, tentative, mark;
    uint32_t a_ms, a_up_ms;
    int a_wait;              /* looper PRD 0012: 1 "A" waits for LOOPER_ALONE_MS, 2 cancelled until its lift */
    uint32_t a_tap, pad_ms; /* the strike of "A" that waits; the last strike of a pad */
    struct looper_data d;
};

extern struct looper lp;

void looper_init(float bpm);
void looper_tempo(float bpm, uint32_t now_ms);
float looper_pos(uint32_t now_ms); /* steps since the start of the loop (the first take before its first note: since
                                    * the tap) */
/* "A": down when it acts (tap_ms: its strike), up at its lift. menu: a menu pad was tapped while it was held; inst:
 * the picked instrument, cleared by a long hold. */
void looper_a_down(uint32_t tap_ms, uint32_t now_ms);
void looper_a_up(uint32_t now_ms, int menu, int inst);
/* Looper PRD 0012, the gate before looper_a_down: the strike of "A" and of a pad 1-8 return the gap in ms + 1 when
 * they cancel "A", else 0. looper_a_due returns 1 once, when the waiting "A" acts: LOOPER_ALONE_MS after its strike,
 * or at its lift (lift = 1, which also ends a cancel). */
int looper_a_strike(uint32_t now_ms);
int looper_pad_strike(uint32_t now_ms);
int looper_a_due(uint32_t now_ms, int lift);
/* A note played live: recorded while the loop records. Returns its index for looper_off, or -1. */
int looper_on(int inst, int sound, int pitch, int vel, int pad, uint32_t now_ms);
void looper_off(int index, uint32_t now_ms);
/* Looper PRD 0014: the press step (-3..3) of a held lead note from now on, recorded at the 16th of now (one entry a
 * 16th). */
void looper_press(int index, int step, uint32_t now_ms);
int looper_recording(void);
/* Groove g (1..8) from the drum menu; the one that plays (or waits) again turns it off. */
void looper_groove(int g, uint32_t now_ms);
int looper_groove_shown(void); /* the groove that plays or waits, 0 = none */
/* Every main loop pass: the hold of "A", the auto close at 64 beats, the click, the playback. Returns events in out. */
int looper_tick(uint32_t now_ms, struct lev *out, int max);
/* Pattern k (0..7) from the pattern menu; the current one cancels a waiting switch. */
void looper_pattern(int k, uint32_t now_ms);
int looper_pattern_used(int k); /* it has a loop or a groove */
int looper_lofi(void);          /* the current pattern is lofi (5-8) */
/* The saved block of PRD 0001 or 0002 in lp.d: its size in bytes, and a check of a loaded one (0: bad, the loop
 * starts empty); it becomes pattern 1. */
uint32_t looper_size(void);
int looper_load(uint32_t size);
/* The bank: puts the current pattern in it and returns its size in bytes; a check of a loaded one. */
uint32_t looper_bank_size(void);
int looper_bank_load(uint32_t size);
/* The length rule of the first take (Frederik): beats counted -> beats of the loop. */
int looper_beats(int counted);
