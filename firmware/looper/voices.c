#include "voices.h"

#include "chip.h"
#include "looper.h"
#include "modal.h"

#define QUEUE 64
#define RATTLE 6
#define GLIDE 0.006956f /* PRD 0016: a hard note starts 12 cents sharp */
#define GLIDE_MS 40.0f
#define STRUM_MS 20.0f
#define ECHO_LEVEL 0.55f
#define ECHO_QUEUE 8
#define HELD 8
#define BLOCK 64
#define TEX_MS 200.0f      /* looper PRD 0007: the texture fades in or out at a switch of world */
#define TONE_HZ 6000.0f    /* the low-pass of the mix */
#define WOBBLE_HZ 0.5f
#define WOBBLE 0.0035f     /* +-6 cents (looper PRD 0013, was 10) */
#define DIP_MS 400.0f
#define RING_OUT_MS 15.0f  /* looper PRD 0013: a 3 dB step of a struck lead note after the next one */
#define DIP_SEMITONES 1.0f /* a hard knock */
#define CLAP_MS 9.0f  /* looper PRD 0009: the 8-bit clap, 3 bursts */
#define THUD_MS 140.0f /* the full clear: two thuds */

enum { C_ON, C_OFF, C_LOOP_OFF, C_CLICK, C_UNDO, C_CLEAR, C_TEMPO, C_WORLD, C_PRESS };

struct cmd {
    uint8_t type, inst, sound, pitch, loop;
    float strength;
};

/* Proposals, set by ear in M2 (the levels by A-weighted rms in tools/render_looper.c). Fields: kind, top step, Hz
 * (noise: the clock), to Hz, glide ms, hold ms, duty, step ms down, gain, rise ms, hold step, release ms, vibrato,
 * vibrato after ms, pulse-width sweep, LFO Hz. The kick and the low tom are the 8-bit band's (PRD 0026). */
static const struct chip_note drum_defs[8] = {
    {CHIP_WAVE, 15, 160, 45, 25, 0, 0, 14, 0.30f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* kick */
    {CHIP_NOISE, 15, 12000, 0, 0, 0, 0, 9, 0.11f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* snare */
    {CHIP_NOISE, 15, 48000, 0, 0, 0, 0, 2, 0.07f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* closed hi-hat */
    {CHIP_NOISE, 15, 40000, 0, 0, 0, 0, 14, 0.05f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},  /* open hi-hat */
    {CHIP_WAVE, 15, 220, 130, 30, 0, 0, 12, 0.30f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},  /* low tom */
    {CHIP_WAVE, 15, 330, 200, 30, 0, 0, 10, 0.28f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},  /* high tom */
    {CHIP_NOISE, 15, 16000, 0, 0, 0, 0, 0.5f, 0.086f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, /* clap burst */
    {CHIP_NOISE, 15, 30000, 0, 0, 0, 0, 55, 0.045f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, /* crash */
};

/* Looper PRD 0002, Sounds: pad 1..8 of each menu. Sound 1 is the sound of PRD 0001. */
static const struct chip_note bass_defs[VOICES_SOUNDS] = {
    {.kind = CHIP_WAVE, .vol = 15, .step_ms = 60, .gain = 0.47f, .sus = 11, .rel_ms = 6, .tone = 500}, /* triangle */
    {.kind = CHIP_PULSE, .vol = 15, .duty = 0.25f, .step_ms = 60, .gain = 0.088f, .sus = 11, .rel_ms = 6}, /* 25 % */
    {.kind = CHIP_DUAL, .vol = 15, .duty = 0.25f, .step_ms = 18, .gain = 0.1073f, .sus = 5, .rel_ms = 6, .ratio = 2,
     .index = 0.3f},                                                                                  /* picked */
    {.kind = CHIP_PULSE, .vol = 15, .duty = 0.5f, .step_ms = 60, .gain = 0.0847f, .sus = 13, .rel_ms = 6}, /* clean */
    {.kind = CHIP_FM, .vol = 15, .step_ms = 22, .gain = 0.55f, .sus = 0, .rel_ms = 6, .ratio = 1, .index = 0.3f,
     .index_ms = 70},                                                                                 /* FM */
    {.kind = CHIP_PULSE, .vol = 15, .glide_ms = 12, .duty = 0.5f, .step_ms = 35, .gain = 0.10f, .sus = 9,
     .rel_ms = 6, .bend = 2.0f},                                                                      /* slap */
    {.kind = CHIP_PULSE, .vol = 15, .duty = 0.5f, .step_ms = 30, .gain = 0.099f, .sus = 10, .rel_ms = 6,
     .pwm = 0.38f, .lfo_hz = 1.2f},                                                                   /* acid */
    {.kind = CHIP_PULSE, .vol = 15, .duty = 0.5f, .step_ms = 25, .gain = 0.078f, .sus = 8, .rel_ms = 6}, /* octave */
};
static const struct chip_note keys_defs[VOICES_SOUNDS] = {
    {.kind = CHIP_PULSE, .vol = 15, .duty = 0.5f, .step_ms = 120, .gain = 0.035f, .rise_ms = 8, .sus = 10,
     .rel_ms = 30, .pwm = 0.15f, .lfo_hz = 0.7f},                                                     /* soft PWM */
    {.kind = CHIP_PULSE, .vol = 15, .duty = 0.25f, .step_ms = 8, .gain = 0.087f, .sus = 7, .rel_ms = 20}, /* arp */
    {.kind = CHIP_DUAL, .vol = 15, .duty = 0.5f, .step_ms = 120, .gain = 0.0236f, .rise_ms = 2, .sus = 15,
     .rel_ms = 8, .ratio = 2, .index = 0.5f},                                                         /* organ */
    {.kind = CHIP_PULSE, .vol = 15, .duty = 0.25f, .step_ms = 55, .gain = 0.046f, .sus = 0, .rel_ms = 30}, /* strum */
    {.kind = CHIP_PULSE, .vol = 15, .duty = 0.125f, .step_ms = 90, .gain = 0.0425f, .sus = 6, .rel_ms = 25,
     .pwm = 0.06f, .lfo_hz = 4.5f},                                                                   /* e-piano */
    {.kind = CHIP_DUAL, .vol = 15, .duty = 0.5f, .step_ms = 45, .gain = 0.0448f, .rel_ms = 25, .ratio = 2,
     .index = 0.35f},                                                                                 /* chip piano */
    {.kind = CHIP_FM, .vol = 15, .step_ms = 70, .gain = 0.066f, .sus = 0, .rel_ms = 40, .ratio = 4, .index = 0.12f,
     .index_ms = 150},                                                                                /* music box */
    {.kind = CHIP_DUAL, .vol = 15, .duty = 0.5f, .step_ms = 120, .gain = 0.023f, .rise_ms = 40, .sus = 13,
     .rel_ms = 60, .ratio = 1.008f, .index = 1},                                                      /* strings */
};
static const struct chip_note lead_defs[VOICES_SOUNDS] = {
    {.kind = CHIP_PULSE, .vol = 15, .glide_ms = GLIDE_MS, .duty = 0.5f, .step_ms = 70, .gain = 0.06f, .sus = 11,
     .rel_ms = 8, .vib = 0.006f, .vib_ms = 350, .lfo_hz = 5.5f},                                      /* 50 % */
    {.kind = CHIP_PULSE, .vol = 15, .glide_ms = GLIDE_MS, .duty = 0.25f, .step_ms = 70, .gain = 0.063f, .sus = 11,
     .rel_ms = 8, .vib = 0.006f, .vib_ms = 350, .lfo_hz = 5.5f},                                      /* 25 % */
    {.kind = CHIP_WAVE, .vol = 15, .step_ms = 60, .gain = 0.1075f, .rise_ms = 5, .sus = 12, .rel_ms = 12,
     .vib = 0.008f, .vib_ms = 200, .lfo_hz = 5},                                                      /* flute */
    {.kind = CHIP_PULSE, .vol = 15, .glide_ms = 27, .duty = 0.5f, .step_ms = 70, .gain = 0.06f, .sus = 11,
     .rel_ms = 8, .vib = 0.006f, .vib_ms = 350, .lfo_hz = 5.5f},                                      /* glide */
    {.kind = CHIP_PULSE, .vol = 15, .glide_ms = GLIDE_MS, .duty = 0.5f, .step_ms = 70, .gain = 0.053f, .sus = 11,
     .rel_ms = 8, .vib = 0.006f, .vib_ms = 350, .lfo_hz = 5.5f},                                      /* echo */
    {.kind = CHIP_PULSE, .vol = 15, .glide_ms = GLIDE_MS, .duty = 0.5f, .step_ms = 70, .gain = 0.06f, .sus = 11,
     .rel_ms = 8, .vib = 0.03f, .lfo_hz = 6},                                                         /* vibrato */
    {.kind = CHIP_FM, .vol = 15, .step_ms = 90, .gain = 0.063f, .sus = 0, .rel_ms = 30, .ratio = 3.5f,
     .index = 0.3f, .index_ms = 400},                                                                 /* FM bell */
    {.kind = CHIP_PULSE, .vol = 15, .glide_ms = GLIDE_MS, .duty = 0.125f, .step_ms = 70, .gain = 0.0755f, .sus = 11,
     .rel_ms = 8, .vib = 0.006f, .vib_ms = 350, .lfo_hz = 5.5f},                                      /* 12.5 % */
};
/* Looper PRD 0004: the coin and the jump of PRD 0026, as coin() and jump() in firmware/handpan/handpan.c. */
static const struct chip_note knock_defs[2] = {
    {.kind = CHIP_PULSE, .vol = 15, .hz = 987.77f, .to_hz = 1318.51f, .hold_ms = 60, .duty = 0.5f, .step_ms = 27,
     .gain = 0.055f},                                                                                 /* coin */
    {.kind = CHIP_PULSE, .vol = 15, .hz = 392.0f, .to_hz = 784.0f, .glide_ms = 40, .duty = 0.5f, .step_ms = 10,
     .gain = 0.1f},                                                                                   /* jump */
};
/* Looper PRD 0009: the looper's own sounds in wood, the same in both worlds: the click a wood block, the clear of an
 * instrument a soft thud, the full clear two thuds. The wood rattle of a lofi side knock uses the same wood. */
static const struct chip_modes wood_modes = {{1, 2.57f, 4.2f}, {30, 15, 8}, {1, 0.5f, 0.3f}, 0.3f};
static const struct chip_note click_def = {.kind = CHIP_MODAL, .vol = 15, .hz = 1200, .step_ms = 4, .gain = 0.4661f,
                                           .curve = 1, .modes = &wood_modes};
static const struct chip_note thud_def = {.kind = CHIP_MODAL, .vol = 15, .hz = 300, .step_ms = 10, .gain = 0.3322f,
                                          .curve = 1, .modes = &wood_modes};
static const struct chip_note clap_tail = {.kind = CHIP_NOISE, .vol = 15, .hz = 16000, .step_ms = 6, .gain = 0.086f};

/* Looper PRD 0007, lofi: warm and soft voices with 3 dB volume steps (curve), set by ear in M2 (the levels by
 * A-weighted rms in tools/render_looper.c). The resonators: ratios, decays (ms), levels, the mallet (ms). The conga
 * is the open tone of the conga of firmware/handpan/drums.c. */
static const struct chip_modes conga_modes = {{1, 1.59f, 2.14f}, {260, 150, 110}, {1, 0.55f, 0.4f}, 1.5f};
static const struct chip_modes rim_modes = {{1, 1.6f, 2.4f}, {14, 10, 8}, {0.6f, 0.8f, 0.6f}, 0.2f};
static const struct chip_modes felt_modes = {{1, 2, 3}, {1800, 900, 450}, {1, 0.35f, 0.12f}, 3.0f};
static const struct chip_modes vibes_modes = {{1, 3.93f, 9.0f}, {2400, 500, 150}, {1, 0.25f, 0.06f}, 1.5f};
static const struct chip_modes nylon_modes = {{1, 2, 3}, {1300, 700, 350}, {1, 0.5f, 0.3f}, 0.6f};
static const struct chip_modes celesta_modes = {{1, 2.76f, 5.4f}, {900, 250, 90}, {1, 0.35f, 0.15f}, 0.5f};
static const struct chip_modes handpan_modes = {{1, 2, 5.18f}, {2200, 1400, 600}, {1, 0.4f, 0.3f}, 1.5f};
static const struct chip_modes musicbox_modes = {{2, 10.8f, 0}, {800, 60, 0}, {1, 0.25f, 0}, 0.4f};

/* kick, snare, closed hi-hat, open hi-hat, low conga, rimshot, shaker, ride (looper PRD 0009: the open hi-hat in
 * place of the shaker, the shaker in place of the finger snap) */
static const struct chip_note lofi_drums[8] = {
    {.kind = CHIP_SINE, .vol = 15, .hz = 120, .to_hz = 48, .glide_ms = 35, .step_ms = 22, .gain = 0.3676f, .curve = 1},
    {.kind = CHIP_NOISE, .vol = 15, .hz = 6000, .step_ms = 8, .gain = 0.27f, .tone = 2000, .curve = 1},
    {.kind = CHIP_NOISE, .vol = 15, .hz = 48000, .step_ms = 3, .gain = 0.1069f, .tone = 8000, .curve = 1},
    {.kind = CHIP_NOISE, .vol = 15, .hz = 48000, .step_ms = 22, .gain = 0.07f, .tone = 7000, .curve = 1},
    {.kind = CHIP_MODAL, .vol = 15, .hz = 233, .step_ms = 40, .gain = 0.2005f, .curve = 1, .modes = &conga_modes},
    {.kind = CHIP_MODAL, .vol = 15, .hz = 720, .step_ms = 8, .gain = 0.2339f, .curve = 1, .modes = &rim_modes},
    {.kind = CHIP_NOISE, .vol = 15, .hz = 48000, .step_ms = 4, .gain = 0.0802f, .rise_ms = 2, .tone = 6000, .curve = 1},
    {.kind = CHIP_FM, .vol = 15, .hz = 2700, .step_ms = 40, .gain = 0.0401f, .ratio = 1.414f, .index = 0.35f,
     .index_ms = 200, .breath = 0.5f, .curve = 1},
};
/* picked electric, electric (fingered), plucky synth, 808 (an octave up), Rhodes bass, warm synth, fretless with
 * glide, tape (looper PRD 0009) */
static const struct chip_note lofi_bass[VOICES_SOUNDS] = {
    {.kind = CHIP_FM, .vol = 15, .step_ms = 70, .gain = 0.390f, .sus = 10, .rel_ms = 20, .ratio = 1, .index = 0.4f,
     .index_ms = 60, .tone = 1600, .curve = 1},
    {.kind = CHIP_FM, .vol = 15, .step_ms = 120, .gain = 0.3289f, .sus = 12, .rel_ms = 20, .ratio = 1, .index = 0.3f,
     .index_ms = 150, .tone = 1200, .curve = 1},
    {.kind = CHIP_PULSE, .vol = 15, .duty = 0.3f, .step_ms = 40, .gain = 0.2406f, .sus = 8, .rel_ms = 20, .tone = 450,
     .curve = 1},
    {.kind = CHIP_SINE, .vol = 15, .step_ms = 70, .gain = 0.2366f, .rel_ms = 30, .curve = 1},
    {.kind = CHIP_FM, .vol = 15, .step_ms = 90, .gain = 0.3567f, .sus = 9, .rel_ms = 25, .ratio = 1, .index = 0.25f,
     .index_ms = 300, .tone = 900, .curve = 1},
    {.kind = CHIP_PULSE, .vol = 15, .duty = 0.5f, .step_ms = 60, .gain = 0.2178f, .sus = 13, .rel_ms = 20,
     .tone = 380, .curve = 1},
    {.kind = CHIP_FM, .vol = 15, .glide_ms = 90, .step_ms = 80, .gain = 0.4437f, .sus = 13, .rel_ms = 20, .vib = 0.004f,
     .vib_ms = 250, .lfo_hz = 4.5f, .ratio = 1, .index = 0.12f, .tone = 900, .curve = 1},
    {.kind = CHIP_FM, .vol = 15, .step_ms = 80, .gain = 0.3444f, .sus = 13, .rel_ms = 20, .lfo_hz = 0.7f, .ratio = 1,
     .index = 0.2f, .tone = 800, .trem = 0.05f, .curve = 1},
};
/* Rhodes, Wurli, felt piano, celesta, vibraphone, soft organ, nylon strum, harmonium (looper PRD 0009) */
static const struct chip_note lofi_keys[VOICES_SOUNDS] = {
    {.kind = CHIP_FM, .vol = 15, .step_ms = 200, .gain = 0.0473f, .rel_ms = 30, .lfo_hz = 4, .ratio = 1,
     .index = 0.22f, .index_ms = 600, .trem = 0.3f, .curve = 1},
    {.kind = CHIP_FM, .vol = 15, .step_ms = 90, .gain = 0.0617f, .rel_ms = 20, .lfo_hz = 6.5f, .ratio = 1,
     .index = 0.5f, .index_ms = 70, .tone = 3500, .trem = 0.07f, .curve = 1},
    {.kind = CHIP_MODAL, .vol = 15, .step_ms = 60, .gain = 0.1883f, .sus = 15, .rel_ms = 60, .curve = 1,
     .modes = &felt_modes},
    {.kind = CHIP_MODAL, .vol = 15, .step_ms = 60, .gain = 0.0506f, .sus = 15, .rel_ms = 80, .curve = 1,
     .modes = &celesta_modes},
    {.kind = CHIP_MODAL, .vol = 15, .step_ms = 80, .gain = 0.0676f, .sus = 15, .rel_ms = 80, .lfo_hz = 5,
     .trem = 0.3f, .curve = 1, .modes = &vibes_modes},
    {.kind = CHIP_FM, .vol = 15, .step_ms = 60, .gain = 0.0330f, .rise_ms = 6, .sus = 15, .rel_ms = 15, .vib = 0.002f,
     .lfo_hz = 6, .ratio = 2, .index = 0.07f, .tone = 1800, .trem = 0.06f, .curve = 1},
    {.kind = CHIP_MODAL, .vol = 15, .step_ms = 60, .gain = 0.0446f, .sus = 15, .rel_ms = 60, .curve = 1,
     .modes = &nylon_modes},
    {.kind = CHIP_PULSE, .vol = 15, .duty = 0.12f, .step_ms = 60, .gain = 0.0420f, .rise_ms = 25, .sus = 15,
     .rel_ms = 30, .vib = 0.003f, .lfo_hz = 5, .tone = 1300, .curve = 1},
};
/* soft flute, open trumpet, whistle (an octave up), Rhodes lead (looper PRD 0009), handpan, nylon pluck, soft synth,
 * music box. Looper PRD 0013 (Frederik's picks of round 4): the held leads 1, 2, 3, 4, 7 are steady (no tape wobble)
 * with a small late vibrato or none; 1, 2, 3 start within 14 ms; 1 a little FM, 2 an open trumpet (a scoop up,
 * brighter when hard), 3 3 dB louder. */
static const struct chip_note lofi_lead[VOICES_SOUNDS] = {
    {.kind = CHIP_FM, .vol = 15, .step_ms = 60, .gain = 0.1049f, .rise_ms = 1, .sus = 14, .rel_ms = 15, .vib = 0.003f,
     .vib_ms = 450, .lfo_hz = 5, .ratio = 1, .index = 0.1f, .tone = 5000, .breath = 0.03f, .curve = 1, .steady = 1},
    {.kind = CHIP_FM, .vol = 15, .glide_ms = 20, .step_ms = 60, .gain = 0.0891f, .rise_ms = 1, .sus = 13, .rel_ms = 15,
     .vib = 0.0025f, .vib_ms = 400, .lfo_hz = 5.5f, .bend = 0.98f, .ratio = 1, .index = 0.5f, .tone = 4500,
     .breath = 0.01f, .curve = 1, .soft_index = 0.28f, .steady = 1},
    {.kind = CHIP_SINE, .vol = 15, .step_ms = 60, .gain = 0.1093f, .rise_ms = 1, .sus = 14, .rel_ms = 12, .vib = 0.003f,
     .vib_ms = 400, .lfo_hz = 5.5f, .tone = 4000, .breath = 0.02f, .curve = 1, .steady = 1},
    {.kind = CHIP_FM, .vol = 15, .step_ms = 200, .gain = 0.0908f, .rel_ms = 30, .lfo_hz = 4, .ratio = 1,
     .index = 0.22f, .index_ms = 600, .trem = 0.3f, .curve = 1, .steady = 1},
    {.kind = CHIP_MODAL, .vol = 15, .step_ms = 60, .gain = 0.1384f, .sus = 15, .rel_ms = 150, .curve = 1,
     .modes = &handpan_modes},
    {.kind = CHIP_MODAL, .vol = 15, .step_ms = 60, .gain = 0.0935f, .sus = 15, .rel_ms = 60, .curve = 1,
     .modes = &nylon_modes},
    {.kind = CHIP_PULSE, .vol = 15, .duty = 0.5f, .step_ms = 60, .gain = 0.1033f, .rise_ms = 3, .sus = 13,
     .rel_ms = 15, .vib = 0.002f, .vib_ms = 450, .lfo_hz = 5, .tone = 1100, .curve = 1, .steady = 1},
    {.kind = CHIP_MODAL, .vol = 15, .step_ms = 60, .gain = 0.0532f, .sus = 15, .rel_ms = 120, .curve = 1,
     .modes = &musicbox_modes},
};
/* Looper PRD 0009: a lofi side knock, a wood rattle: short wood clicks at uneven times, each a little quieter. */
static const struct chip_note rattle_def = {.kind = CHIP_MODAL, .vol = 15, .step_ms = 6, .gain = 0.62f, .curve = 1,
                                            .modes = &wood_modes};

#ifdef VOICES_AUDITION
/* Looper PRD 0009, host only: tools/render_looper.c tries candidates through these voices. */
static const struct chip_note *over[2][5][VOICES_SOUNDS];
static float wobble_depth = WOBBLE;

void voices_audition(int world, int inst, int sound, const struct chip_note *def)
{
    over[world & 1][inst % 5][sound & 7] = def;
}

void voices_audition_wobble(float depth)
{
    wobble_depth = depth;
}
#else
#define wobble_depth WOBBLE
#endif

/* inst 4: the looper's own sounds (0 the click, 1 the thud of a clear). */
static const struct chip_note *def_of(int world, int inst, int sound)
{
#ifdef VOICES_AUDITION
    if (over[world][inst][sound])
        return over[world][inst][sound];
#endif
    switch (inst) {
    case INST_DRUMS:
        return world ? &lofi_drums[sound] : &drum_defs[sound];
    case INST_BASS:
        return world ? &lofi_bass[sound] : &bass_defs[sound];
    case INST_KEYS:
        return world ? &lofi_keys[sound] : &keys_defs[sound];
    case INST_LEAD:
        return world ? &lofi_lead[sound] : &lead_defs[sound];
    default:
        return sound == 0 ? &click_def : &thud_def;
    }
}

#ifdef VOICES_AUDITION
const struct chip_note *voices_def(int world, int inst, int sound)
{
    return def_of(world & 1, inst % 5, sound & 7);
}
#endif

static struct cmd queue[QUEUE];
static volatile uint32_t head, tail;
static float rate, bpm = 90.0f;
static struct chip_voice drums[DRUMS], bass, lead, echo, arp, keys[VOICES_KEYS], fx[3], rattle[RATTLE];
static uint8_t bass_pitch, lead_pitch, echo_pitch, bass_loop, lead_loop, lead_sound, key_pitch[VOICES_KEYS],
    key_loop[VOICES_KEYS];
static uint32_t key_age[VOICES_KEYS], key_count, clock;
static float lead_hz, bass_hz, lead_full; /* lead_full: a full note's level over this one's (PRD 0014, lofi) */
/* Looper PRD 0007: the world of new notes, the texture (its level, the low-pass), the wobble, the dip. */
static int lofi;
static float tex, tone_c, tone_lp, wobble, dip_depth;
static int dip_left, dip_len;
struct echo_event {
    uint32_t at;
    uint8_t on, pitch;
    float strength;
};
static struct echo_event echoes[ECHO_QUEUE];
static int echo_n;
static struct {
    uint8_t pitch, loop;
} held[HELD]; /* the notes of the arpeggio, low to high */
static int held_n;

void voices_init(float sample_rate)
{
    rate = sample_rate;
    head = tail = 0;
    for (int i = 0; i < DRUMS; i++)
        drums[i] = (struct chip_voice){0};
    for (int i = 0; i < VOICES_KEYS; i++)
        keys[i] = (struct chip_voice){0};
    bass = lead = echo = arp = fx[0] = fx[1] = fx[2] = (struct chip_voice){0};
    for (int i = 0; i < RATTLE; i++)
        rattle[i] = (struct chip_voice){0};
    echo_n = held_n = 0;
    lead_hz = bass_hz = 0;
    lofi = dip_left = 0;
    tex = tone_lp = wobble = 0;
    tone_c = 1.0f - m_exp(-2 * PI * TONE_HZ / rate);
    chip_pitch = chip_dip = 1;
}

static void push(struct cmd c)
{
    uint32_t h = head;
    if (h - tail >= QUEUE)
        return;
    queue[h % QUEUE] = c;
    __asm volatile("" ::: "memory");
    head = h + 1;
}

void voices_tempo(float b)
{
    push((struct cmd){C_TEMPO, 0, 0, 0, 0, b});
}

void voices_on(int inst, int sound, int pitch, float strength, int loop)
{
    push((struct cmd){C_ON, (uint8_t)inst, (uint8_t)(sound & 7), (uint8_t)pitch, (uint8_t)loop, strength});
}

void voices_off(int inst, int pitch)
{
    push((struct cmd){C_OFF, (uint8_t)inst, 0, (uint8_t)pitch, 0, 0});
}

void voices_press(int pitch, int step, int loop)
{
    push((struct cmd){C_PRESS, INST_LEAD, 0, (uint8_t)pitch, (uint8_t)loop, (float)step});
}

/* Looper PRD 0014: the gain of a press step of a note whose held level is 1 / full of a full one: 3 steps up to
 * full, 3 steps down to -36 dB under full (0.01585), each a cube root of the way (Newton: 8 steps from 1 reach 1e-4
 * for 0.01 to 20). */
static float press_gain(float full, int step)
{
    float r = step > 0 ? full : 0.01585f * full, f = 1, g = 1;
    for (int i = 0; i < 8; i++)
        f = (2 * f + r / (f * f)) * (1.0f / 3.0f);
    for (int k = 0; k < (step > 0 ? step : -step) && k < 3; k++)
        g *= f;
    return g;
}

void voices_loop_off(void)
{
    push((struct cmd){C_LOOP_OFF, 0, 0, 0, 0, 0});
}

void voices_click(void)
{
    push((struct cmd){C_CLICK, 0, 0, 0, 0, 0});
}

void voices_undo(void)
{
    push((struct cmd){C_UNDO, 0, 0, 0, 0, 0});
}

void voices_clear(void)
{
    push((struct cmd){C_CLEAR, 0, 0, 0, 0, 0});
}

void voices_world(int on)
{
    push((struct cmd){C_WORLD, 0, 0, (uint8_t)(on != 0), 0, 0});
}

int voices_lofi(void)
{
    return lofi;
}

/* 15 volume steps over the handpan's level curve (PRD 0026). */
static uint8_t vol_of(float s)
{
    return (uint8_t)(1 + (int)(14.0f * (0.06f + 0.94f * s * s) + 0.5f));
}

/* from: the pitch to glide from (the glide lead), 0 = none. A lofi voice (curve) keeps its steps; the strength sets
 * its gain on the same curve. */
static void start(struct chip_voice *v, const struct chip_note *def, float hz, float s, float from)
{
    struct chip_note c = *def;
    c.vol = vol_of(s);
    c.sus = (uint8_t)((def->sus * c.vol + 7) / 15);
    if (def->sus && c.sus < 1)
        c.sus = 1;
    if (def->soft_index > 0)
        c.index = def->soft_index + (def->index - def->soft_index) * s;
    if (def->curve) {
        c.gain = def->gain * (float)c.vol * (1.0f / 15.0f);
        c.vol = def->vol;
        c.sus = def->sus;
    }
    if (hz > 0) {
        c.hz = hz;
        c.to_hz = def->glide_ms > 0 ? hz : 0;
        if (def->bend > 0)
            c.hz *= def->bend;
        else if (from > 0)
            c.hz = from;
        else if (def->glide_ms > 0)
            c.hz *= 1 + GLIDE * s * s;
    }
    chip_start(v, &c, rate);
}

static int samples_of(float steps)
{
    return (int)(rate * 15.0f / bpm * steps);
}

/* The voice of a new key note: its own if it still sounds, a free one, else the quietest (the oldest of those): its
 * ring stops at the new pitch (looper PRD 0013), so the least is cut. */
static int key_voice(int pitch)
{
    int free = -1, old = 0;
    for (int i = 0; i < (lofi ? VOICES_LOFI_KEYS : VOICES_KEYS); i++) {
        if (key_pitch[i] == pitch && chip_busy(&keys[i]))
            return i;
        if (!chip_busy(&keys[i]))
            free = i;
        if (keys[i].vol < keys[old].vol || (keys[i].vol == keys[old].vol && key_age[i] < key_age[old]))
            old = i;
    }
    return free >= 0 ? free : old;
}

/* The arpeggio: the held notes of the keys with sound 2, low to high, in 32nds. */
static void arp_set(void)
{
    float hz[CHIP_ARP];
    int n = held_n < CHIP_ARP ? held_n : CHIP_ARP;
    for (int i = 0; i < n; i++)
        hz[i] = m_midi_hz(held[i].pitch);
    if (n)
        chip_arp(&arp, hz, n, samples_of(0.5f), rate);
    else
        chip_release(&arp);
}

static void arp_on(int pitch, int loop, float s)
{
    int i = 0;
    while (i < held_n && held[i].pitch < pitch)
        i++;
    if (i < held_n && held[i].pitch == pitch) {
        held[i].loop = (uint8_t)loop;
        return;
    }
    if (held_n == HELD)
        return;
    for (int k = held_n++; k > i; k--)
        held[k] = held[k - 1];
    held[i].pitch = (uint8_t)pitch;
    held[i].loop = (uint8_t)loop;
    if (held_n == 1)
        start(&arp, def_of(0, INST_KEYS, KEYS_ARP), m_midi_hz(pitch), s, 0);
    arp_set();
}

/* pitch < 0: every note of the loop. */
static void arp_off(int pitch)
{
    int k = 0;
    for (int i = 0; i < held_n; i++)
        if (pitch >= 0 ? held[i].pitch != pitch : !held[i].loop)
            held[k++] = held[i];
    if (k != held_n) {
        held_n = k;
        arp_set();
    }
}

static void echo_later(int on, int pitch, float s)
{
    if (echo_n < ECHO_QUEUE)
        echoes[echo_n++] = (struct echo_event){clock + (uint32_t)samples_of(3), (uint8_t)on, (uint8_t)pitch, s};
}

static void echoes_due(void)
{
    int k = 0;
    for (int i = 0; i < echo_n; i++) {
        if ((int32_t)(echoes[i].at - clock) > 0) {
            echoes[k++] = echoes[i];
        } else if (echoes[i].on) {
            start(&echo, def_of(0, INST_LEAD, LEAD_ECHO), m_midi_hz(echoes[i].pitch), echoes[i].strength, 0);
            echo_pitch = echoes[i].pitch;
        } else if (echo_pitch == echoes[i].pitch) {
            chip_release(&echo);
        }
    }
    echo_n = k;
}

/* Looper PRD 0009: a side knock in lofi, the wood rattle: more and louder clicks on a harder knock. */
static void rattle_on(float s)
{
    static const float at[RATTLE] = {0, 37, 95, 160, 250, 380};
    int n = 3 + (int)(3.0f * s + 0.5f);
    for (int i = 0; i < n && i < RATTLE; i++) {
        start(&rattle[i], &rattle_def, 1200.0f + 150.0f * (float)(i % 3), (0.4f + 0.6f * s) * (1 - 0.1f * (float)i), 0);
        rattle[i].wait = (int)(at[i] * rate / 1000.0f);
    }
}

/* Looper PRD 0009: the 8-bit clap, 3 noise bursts on the rattle's voices (free in the 8-bit world), the last longer. */
static void clap_on(float s)
{
    for (int i = 0; i < 3; i++) {
        start(&rattle[i], i < 2 ? &drum_defs[6] : &clap_tail, 0, s, 0);
        rattle[i].wait = (int)((float)i * CLAP_MS * rate / 1000.0f);
    }
}

static void run(const struct cmd *c, int *strum)
{
    float hz = c->type == C_ON && c->inst != INST_DRUMS ? m_midi_hz(c->pitch) : 0;
    switch (c->type) {
    case C_ON:
        if (c->inst == INST_DRUMS && c->pitch >= DRUM_COIN && lofi) {
            if (c->pitch == DRUM_COIN) {
                rattle_on(c->strength);
            } else { /* the tape dip: deeper on a harder knock */
                dip_len = dip_left = (int)(DIP_MS * rate / 1000.0f);
                dip_depth = DIP_SEMITONES * (0.3f + 0.7f * c->strength);
            }
        } else if (c->inst == INST_DRUMS && c->pitch >= DRUM_COIN) { /* the knock's volume: 16 steps, as firmware/handpan */
            struct chip_note k = knock_defs[(c->pitch - DRUM_COIN) & 1];
            k.vol = (uint8_t)(1 + (int)(14.0f * c->strength + 0.5f));
            chip_start(&drums[DRUM_COIN + ((c->pitch - DRUM_COIN) & 1)], &k, rate);
        } else if (c->inst == INST_DRUMS && !lofi && (c->pitch & 7) == 6) {
            clap_on(c->strength);
        } else if (c->inst == INST_DRUMS) {
            start(&drums[c->pitch & 7], def_of(lofi, INST_DRUMS, c->pitch & 7), 0, c->strength, 0);
        } else if (c->inst == INST_BASS) {
            int glide = lofi && c->sound == LOFI_BASS_FRETLESS;
            if (lofi && c->sound == LOFI_BASS_808)
                hz *= 2;
            start(&bass, def_of(lofi, INST_BASS, c->sound), hz, c->strength, glide && chip_busy(&bass) ? bass_hz : 0);
            if (!lofi && c->sound == BASS_OCTAVE)
                chip_arp(&bass, (const float[2]){hz, 2 * hz}, 2, samples_of(2), rate);
            bass_pitch = c->pitch;
            bass_loop = c->loop;
            bass_hz = hz;
        } else if (c->inst == INST_LEAD) {
            int glide = !lofi && c->sound == LEAD_GLIDE;
            if (lofi && c->sound == LOFI_LEAD_WHISTLE)
                hz *= 2;
            float from = glide && chip_busy(&lead) ? lead_hz : 0;
            const struct chip_note *def = def_of(lofi, INST_LEAD, c->sound);
            if (lofi && def->kind == CHIP_MODAL && chip_busy(&lead)) {
                /* Looper PRD 0013: a struck lead note on the other voice (the echo is free in lofi); the one before
                 * rings out fast (-30 dB in 150 ms), so its ring is gone before the next note takes its voice. */
                struct chip_voice t = echo;
                echo = lead;
                lead = t;
                echo.rel = (int)(RING_OUT_MS * rate / 1000.0f);
                chip_release(&echo);
            }
            start(&lead, def, hz, c->strength, from);
            lead_pitch = c->pitch;
            lead_loop = c->loop;
            lead_full = 15.0f / (float)vol_of(c->strength); /* a lofi voice (curve): its gain follows the volume step */
            lead_sound = (uint8_t)(c->sound | lofi << 3); /* lofi sounds never echo */
            lead_hz = hz;
            if (!lofi && c->sound == LEAD_ECHO)
                echo_later(1, c->pitch, c->strength * ECHO_LEVEL);
        } else if (!lofi && c->sound == KEYS_ARP) {
            arp_on(c->pitch, c->loop, c->strength);
        } else {
            int k = key_voice(c->pitch);
            start(&keys[k], def_of(lofi, INST_KEYS, c->sound), hz, c->strength, 0);
            if (lofi ? c->sound == LOFI_KEYS_STRUM : c->sound == KEYS_STRUM)
                keys[k].wait = (int)((float)(*strum)++ * STRUM_MS * rate / 1000.0f);
            key_pitch[k] = c->pitch;
            key_loop[k] = c->loop;
            key_age[k] = ++key_count;
        }
        break;
    case C_OFF:
        if (c->inst == INST_BASS && bass_pitch == c->pitch)
            chip_release(&bass);
        if (c->inst == INST_LEAD && lead_pitch == c->pitch) {
            chip_release(&lead);
            if (lead_sound == LEAD_ECHO)
                echo_later(0, c->pitch, 0);
        }
        if (c->inst == INST_KEYS) {
            for (int i = 0; i < VOICES_KEYS; i++)
                if (key_pitch[i] == c->pitch)
                    chip_release(&keys[i]);
            arp_off(c->pitch);
        }
        break;
    case C_PRESS: /* looper PRD 0014: only the voice of that lead note, live or of the loop */
        if (lead_pitch == c->pitch && lead_loop == c->loop)
            chip_press(&lead, press_gain(lead_full, (int)c->strength));
        break;
    case C_LOOP_OFF:
        if (bass_loop)
            chip_release(&bass);
        if (lead_loop) {
            chip_release(&lead);
            chip_release(&echo);
            echo_n = 0;
        }
        for (int i = 0; i < VOICES_KEYS; i++)
            if (key_loop[i])
                chip_release(&keys[i]);
        arp_off(-1);
        break;
    case C_TEMPO:
        bpm = c->strength;
        break;
    case C_WORLD:
        lofi = c->pitch;
        break;
    case C_CLICK:
        start(&fx[0], def_of(0, 4, 0), 0, 1, 0);
        break;
    case C_UNDO:
        start(&fx[1], def_of(0, 4, 1), 0, 1, 0);
        break;
    default:
        start(&fx[1], def_of(0, 4, 1), 0, 1, 0);
        start(&fx[2], def_of(0, 4, 1), 0, 1, 0);
        fx[2].wait = (int)(THUD_MS * rate / 1000.0f);
    }
}

static float toward(float x, float aim, float step)
{
    return x < aim ? (x + step < aim ? x + step : aim) : (x - step > aim ? x - step : aim);
}

/* Looper PRD 0007, once a block: the texture's level and the pitch factor of all voices (the wobble of a tape, a dip
 * after a knock from below). */
static void texture_block(int n)
{
    tex = toward(tex, lofi ? 1.0f : 0.0f, (float)n / (TEX_MS * rate / 1000.0f));
    if (tex <= 0 && dip_left <= 0) {
        chip_pitch = chip_dip = 1;
        return;
    }
    wobble += WOBBLE_HZ * (float)n / rate;
    if (wobble >= 1)
        wobble -= 1;
    float w = wobble < 0.5f ? m_sin(2 * PI * wobble) : -m_sin(2 * PI * wobble - PI), dip = 0;
    if (dip_left > 0) {
        dip_left = dip_left > n ? dip_left - n : 0;
        dip = dip_depth * m_sin(PI * (1.0f - (float)dip_left / (float)dip_len));
    }
    chip_dip = m_exp(-0.05776f * dip); /* ln 2 / 12: a semitone */
    chip_pitch = (1 + tex * wobble_depth * w) * chip_dip;
}

void voices_render(float *out, int n)
{
    for (; n > BLOCK; n -= BLOCK, out += BLOCK)
        voices_render(out, BLOCK);
    int strum = 0;
    while (tail != head) {
        run(&queue[tail % QUEUE], &strum);
        __asm volatile("" ::: "memory");
        tail = tail + 1;
    }
    echoes_due();
    clock += (uint32_t)n;
    texture_block(n);
    float mix[BLOCK];
    for (int j = 0; j < n; j++)
        mix[j] = 0;
    for (int i = 0; i < DRUMS; i++)
        chip_render(&drums[i], mix, n);
    chip_render(&bass, mix, n);
    chip_render(&lead, mix, n);
    chip_render(&echo, mix, n);
    chip_render(&arp, mix, n);
    for (int i = 0; i < VOICES_KEYS; i++)
        chip_render(&keys[i], mix, n);
    for (int i = 0; i < RATTLE; i++)
        chip_render(&rattle[i], mix, n);
    for (int i = 0; i < 3; i++)
        chip_render(&fx[i], mix, n);
    if (tex <= 0) {
        tone_lp = 0;
        for (int j = 0; j < n; j++)
            out[j] += mix[j];
        return;
    }
    for (int j = 0; j < n; j++) {
        float x = mix[j];
        tone_lp += (x - tone_lp) * tone_c;
        out[j] += x + tex * (tone_lp - x);
    }
}
