/* Renders the handpan voice of PRD 0003 on the Mac (M1): WAVs in build/host/handpan/, plus checks of the
 * scales, the levels, strength, position, damping, the choke, the bump, the tak (PRD 0010, M2) and the 8 sounds
 * (PRD 0007, M1), the top octave (PRD 0014), resonance, strike variation and glide (PRD 0016), the tick of hard
 * strikes (PRD 0020). Exit code 1 when a check fails.
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_handpan.c firmware/handpan/handpan.c \
 *   firmware/shared/modal.c -o build/host/render_handpan */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "handpan.h"
#include "wav.h"

#define RATE 48000
#define BLOCK 64
#define MAX_SECONDS 28

struct ev {
    float ms;
    char type; /* s strike, d damp, c choke, b bump, t tak, S sound (note = the sound), v bass (note = MIDI),
                * r root (note = semitones from D3) */
    int note;
    float strength, position;
};

static float buf[RATE * MAX_SECONDS], ref[RATE * MAX_SECONDS];
static int fail;
static uint32_t hash = 2166136261u; /* FNV-1a over the float bits of every render */
static int sound;                   /* the sound of the next render */
static struct handpan_voice bass;   /* as bass.c strikes it: position 0.2, gain 0.11 */

static int render(const struct ev *ev, int count, float seconds, int scale, const char *name)
{
    int n = (int)(seconds * RATE), e = 0;
    memset(buf, 0, sizeof buf);
    handpan_init(RATE);
    m_rng = 0x12345678u; /* the shells' noise (knock, tak, the tick of PRD 0020) the same in each render */
    handpan_tune(scale, 0);
    handpan_sound(sound);
    memset(&bass, 0, sizeof bass);
    for (int t = 0; t < n; t += BLOCK) {
        for (; e < count && ev[e].ms * RATE / 1000 <= (float)t; e++) {
            const struct ev *v = &ev[e];
            if (v->type == 's')
                handpan_strike(v->note, v->strength, v->position);
            else if (v->type == 'd')
                handpan_damp(v->note);
            else if (v->type == 'c')
                handpan_choke(v->note);
            else if (v->type == 'b')
                handpan_bump(v->strength, 1);
            else if (v->type == 'S')
                handpan_sound(v->note);
            else if (v->type == 'v')
                handpan_voice_strike(&bass, m_midi_hz(v->note), v->strength, 0.2f, RATE);
            else if (v->type == 'r')
                handpan_tune(scale, v->note);
            else
                handpan_tak(v->strength);
        }
        handpan_render(buf + t, n - t < BLOCK ? n - t : BLOCK);
        handpan_voice_render(&bass, buf + t, n - t < BLOCK ? n - t : BLOCK, 0.11f);
    }
    for (int i = 0; i < n; i++) {
        uint32_t b;
        memcpy(&b, &buf[i], 4);
        hash = (hash ^ b) * 16777619u;
    }
    if (name) {
        char path[96];
        snprintf(path, sizeof path, "build/host/handpan/%s.wav", name);
        write_wav(path, buf, n, RATE);
    }
    return n;
}

static float peak(int from, int to)
{
    float p = 0;
    for (int i = from; i < to; i++)
        p = buf[i] > p ? buf[i] : -buf[i] > p ? -buf[i] : p;
    return p;
}

static float energy(int from, int to)
{
    float e = 0;
    for (int i = from; i < to; i++)
        e += buf[i] * buf[i];
    return e;
}

static float brightness(int from, int to) /* energy of the slope over energy: higher partials raise it */
{
    float d = 0;
    for (int i = from + 1; i < to; i++)
        d += (buf[i] - buf[i - 1]) * (buf[i] - buf[i - 1]);
    return d / energy(from, to);
}

static int ms(float t)
{
    return (int)(t * RATE / 1000);
}

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

/* PRD 0003, Scales: the 8 tonefields in D, bright to dark (PRD 0028). */
static const char *const scale_names[HANDPAN_SCALES] = {"mixolydian", "dorian",  "celtic_minor", "kurd",
                                                        "equinox",    "akebono", "in",           "hijaz"};
#define KURD 3
#define AKEBONO 5
/* PRD 0003, Layout: scale note r (0 = lowest tonefield) sits on pad pad_of_note[r] (zig-zag, lowest on pad 4). */
static const int pad_of_note[8] = {4, 5, 3, 6, 2, 7, 1, 8};

static const int prd_scales[HANDPAN_SCALES][8] = {
    {57, 59, 60, 62, 64, 66, 67, 69}, {57, 59, 60, 62, 64, 65, 67, 69}, {57, 60, 62, 64, 65, 67, 69, 72},
    {57, 58, 60, 62, 64, 65, 67, 69}, {57, 58, 60, 62, 64, 65, 69, 70}, {57, 58, 62, 64, 65, 69, 70, 74},
    {57, 58, 62, 63, 67, 69, 70, 74}, {57, 58, 60, 62, 63, 66, 67, 69},
};

static const char *const sound_names[HANDPAN_SOUNDS] = {"handpan", "kalimba", "steel_pan", "santur", "guitar"};

static float ring_s(int from, int to) /* seconds from the peak to -60 dB, in 10 ms windows */
{
    float p = peak(from, to);
    int last = from;
    for (int i = from; i < to; i++)
        if (buf[i] > 0.001f * p || -buf[i] > 0.001f * p)
            last = i;
    return (float)(last - from) / RATE;
}

static void sounds(void)
{
    /* The phrase of each sound: the Ding and the 8 tonefields from low to high, a melody of soft and hard taps in
     * the middle and at the edge, a chord, two bass notes (as the band strikes them). */
    static const struct {
        float ms;
        int pad;
        float strength, position;
    } melody[] = {
        {4300, 4, 0.5f, 0.2f}, {4600, 3, 0.4f, 0.2f}, {4900, 6, 0.7f, 0.6f}, {5200, 3, 0.3f, 0.2f},
        {5500, 0, 0.8f, 0.1f}, {6100, 7, 0.6f, 0.8f}, {6250, 2, 0.4f, 0.8f}, {6400, 6, 0.5f, 0.8f},
        {6700, 4, 0.2f, 0.0f}, {7000, 5, 0.9f, 0.5f}, {7300, 3, 0.6f, 0.3f}, {7600, 8, 1.0f, 1.0f},
    };
    for (int s = 0; s < HANDPAN_SOUNDS; s++) {
        struct ev ev[48];
        int e = 0;
        for (int k = 0; k < HANDPAN_NOTES; k++)
            ev[e++] = (struct ev){450.0f * (float)k, 's', k == 0 ? 0 : pad_of_note[k - 1], 0.6f, 0.3f};
        for (int k = 0; k < (int)(sizeof melody / sizeof melody[0]); k++)
            ev[e++] = (struct ev){melody[k].ms, 's', melody[k].pad, melody[k].strength, melody[k].position};
        ev[e++] = (struct ev){8500, 's', 0, 0.8f, 0.3f};
        ev[e++] = (struct ev){8500, 's', 4, 0.8f, 0.3f};
        ev[e++] = (struct ev){8500, 's', 1, 0.8f, 0.3f};
        ev[e++] = (struct ev){12000, 'v', 38, 0.75f, 0};
        ev[e++] = (struct ev){13000, 'v', 45, 0.55f, 0};
        char name[48];
        snprintf(name, sizeof name, "sound_%d_%s", s + 1, sound_names[s]);
        sound = s;
        render(ev, e, 16, KURD, name);
    }

    /* All sounds one after the other: the same motif, 2 s each. */
    struct ev cmp[HANDPAN_SOUNDS * 5];
    int c = 0;
    for (int s = 0; s < HANDPAN_SOUNDS; s++) {
        float t = 2000.0f * (float)s;
        cmp[c++] = (struct ev){t, 'S', s, 0, 0};
        cmp[c++] = (struct ev){t, 's', 0, 0.6f, 0.2f};
        cmp[c++] = (struct ev){t + 400, 's', 4, 0.5f, 0.3f};
        cmp[c++] = (struct ev){t + 700, 's', 3, 0.5f, 0.3f};
        cmp[c++] = (struct ev){t + 1000, 's', 6, 0.7f, 0.6f};
    }
    sound = 0;
    render(cmp, c, 2.0f * HANDPAN_SOUNDS + 3, KURD, "sounds_compare");

    printf("  sound          pad4 soft  hard   Ding hard  A4 hard  chord   Ding ring  edge/mid  low/high\n");
    for (int s = 0; s < HANDPAN_SOUNDS; s++) {
        sound = s;
        struct ev one = {0, 's', 4, 0, 0};
        render(&one, 1, 1, KURD, NULL);
        float p_soft = peak(0, ms(1000));
        one.strength = 1;
        render(&one, 1, 1, KURD, NULL);
        float p_hard = peak(0, ms(1000));
        one = (struct ev){0, 's', 0, 1, 0};
        render(&one, 1, 18, KURD, NULL);
        float p_ding = peak(0, ms(1000)), ring = ring_s(0, ms(18000));
        one = (struct ev){0, 's', 8, 1, 0};
        render(&one, 1, 1, KURD, NULL);
        float p_a4 = peak(0, ms(1000));
        struct ev all[4];
        for (int k = 0; k < 4; k++)
            all[k] = (struct ev){0, 's', k, 1, 1};
        render(all, 4, 4, KURD, NULL);
        float p_chord = peak(0, ms(4000));
        one = (struct ev){0, 's', 4, 0.5f, 0};
        render(&one, 1, 1, KURD, NULL);
        float b_mid = brightness(0, ms(500));
        one.position = 1;
        render(&one, 1, 1, KURD, NULL);
        float b_edge = brightness(0, ms(500));
        float lo = 1, hi = 0; /* every note, medium in the middle: none falls into a gap of the mallet pulse */
        for (int k = 0; k < HANDPAN_NOTES; k++) {
            one = (struct ev){0, 's', k, 0.5f, 0};
            render(&one, 1, 0.3f, KURD, NULL);
            float p = peak(0, ms(300));
            lo = p < lo ? p : lo;
            hi = p > hi ? p : hi;
        }
        printf("  %-14s %.3f      %.3f  %.3f      %.3f    %.3f   %5.1f s    %5.1f     %4.1f dB\n", sound_names[s],
               (double)p_soft, (double)p_hard, (double)p_ding, (double)p_a4, (double)p_chord, (double)ring,
               (double)(b_edge / b_mid), 20 * __builtin_log10((double)(lo / hi)));
        char what[96];
        snprintf(what, sizeof what, "%s: soft audible, hard 0.1..0.5, 18 dB range, chord of 4 below 0.99",
                 sound_names[s]);
        check(p_soft > 0.004f && p_hard > 0.1f && p_hard < 0.5f && p_hard > 8 * p_soft && p_chord < 0.99f, what);
        snprintf(what, sizeof what, "%s: all 9 notes within 12 dB, the edge brighter", sound_names[s]);
        check(lo > 0.25f * hi && b_edge > b_mid, what);
    }
    sound = 0;
}

/* PRD 0014: the top octave. F6: no partial at or above 20 kHz sounds, for every sound, scale and note at the root
 * D5; at 48 kHz it would fold back as a false tone. The ratio of each partial comes from a voice struck at 100 Hz. */
static void top_octave(void)
{
    printf("the top octave (PRD 0014, F6):\n");
    int ok = 1, cut = 0;
    for (int s = 0; s < HANDPAN_SOUNDS; s++) {
        struct handpan_voice v;
        memset(&v, 0, sizeof v);
        handpan_sound(s);
        handpan_voice_strike(&v, 100, 0, 0.3f, RATE); /* strength 0: no glide */
        float ratio[3];
        for (int k = 0; k < 3; k++)
            ratio[k] = __builtin_acosf(v.m[k].c) * RATE / (2 * 3.14159265f) / 100;
        for (int scale = 0; scale < HANDPAN_SCALES; scale++) {
            handpan_tune(scale, 24);
            for (int note = 0; note < HANDPAN_NOTES; note++) {
                float f = m_midi_hz(handpan_midi(note));
                handpan_voice_strike(&v, f, 1, 1, RATE);
                for (int k = 0; k < 3; k++)
                    if (f * ratio[k] >= 20000) {
                        cut++;
                        ok &= v.part[k] == 0;
                    } else {
                        ok &= v.part[k] > 0;
                    }
            }
        }
        handpan_tune(KURD, 0);
    }
    printf("  %d partials at or above 20 kHz at the root D5\n", cut);
    check(cut > 0 && ok, "F6: every partial at or above 20 kHz is silent, every other one sounds");

    /* M3: each sound, the Ding and the 8 tonefields at D4, then at D5 (Akebono, the highest scale). */
    for (int s = 0; s < HANDPAN_SOUNDS; s++) {
        struct ev ev[2 * (HANDPAN_NOTES + 1)];
        int e = 0;
        for (int r = 0; r < 2; r++) {
            float t = 5000.0f * (float)r;
            ev[e++] = (struct ev){t, 'r', 12 + 12 * r, 0, 0};
            for (int k = 0; k < HANDPAN_NOTES; k++)
                ev[e++] = (struct ev){t + 450.0f * (float)k, 's', k == 0 ? 0 : pad_of_note[k - 1], 0.6f, 0.3f};
        }
        char name[48];
        snprintf(name, sizeof name, "top_%d_%s", s + 1, sound_names[s]);
        sound = s;
        render(ev, e, 13, AKEBONO, name);
    }
    sound = 0;
}

static int ev_damp_all_but(struct ev *ev, int a, int b) /* a finger on every note but a and b: no resonance there */
{
    int e = 0;
    for (int k = 0; k < HANDPAN_NOTES; k++)
        if (k != a && k != b)
            ev[e++] = (struct ev){0, 'd', k, 0, 0};
    return e;
}

/* The resonance of the notes free besides the struck note s (-1: all), in ref: the render with them free minus the
 * render with a finger on them. The struck note renders the same in both (same random state). Returns the peak of
 * the struck note alone. */
static float resonance(int s, float strength, int free_note, float seconds)
{
    struct ev ev[HANDPAN_NOTES + 1];
    int e = free_note < 0 ? 0 : ev_damp_all_but(ev, s, free_note);
    ev[e++] = (struct ev){5, 's', s, strength, 0};
    int n = render(ev, e, seconds, KURD, NULL);
    memcpy(ref, buf, sizeof(float) * (size_t)n);
    e = ev_damp_all_but(ev, s, s);
    ev[e++] = (struct ev){5, 's', s, strength, 0};
    render(ev, e, seconds, KURD, NULL);
    float p = peak(0, n);
    for (int i = 0; i < n; i++)
        ref[i] -= buf[i];
    return p;
}

static float ref_peak(int from, int to)
{
    float p = 0;
    for (int i = from; i < to; i++)
        p = ref[i] > p ? ref[i] : -ref[i] > p ? -ref[i] : p;
    return p;
}

static float ref_at(float hz, int n) /* Goertzel: the energy of ref at hz */
{
    float c = 2 * __builtin_cosf(2 * 3.14159265f * hz / RATE), s1 = 0, s2 = 0;
    for (int i = 0; i < n; i++) {
        float s0 = ref[i] + c * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    return s1 * s1 + s2 * s2 - c * s1 * s2;
}

static float db(float x)
{
    return 20 * __builtin_log10f(x);
}

static float cents_of(const struct handpan_voice *v, float hz)
{
    return 1200 * __builtin_log2f(__builtin_acosf(v->m[0].c) * RATE / (2 * 3.14159265f) / hz);
}

/* PRD 0016. Notes in D Kurd: 0 Ding D3, 4 A3, 3 C4, 6 D4, 8 A4. */
static void livelier(void)
{
    printf("resonance (PRD 0016, F1-F5, F8):\n");
    int n = ms(6000);
    float p = resonance(0, 1, 6, 6);
    float r_d4 = ref_peak(0, n), r_d4_start = ref_peak(0, ms(15));
    resonance(0, 1, 8, 6);
    float r_a4 = ref_peak(0, n);
    resonance(0, 1, 3, 6);
    float r_c4 = ref_peak(0, n);
    float p_a3 = resonance(4, 1, 8, 6), r_a3_a4 = ref_peak(0, n);
    float p_d4 = resonance(6, 1, 0, 6), r_ding = ref_peak(0, n), d3 = ref_at(146.83f, n), d4 = ref_at(293.66f, n);
    printf("  Ding hard: D4 %.1f dB, A4 %.1f dB, C4 %s; A3 hard: A4 %.1f dB; D4 hard: Ding %.1f dB (D3 %.1f dB "
           "under D4)\n",
           (double)db(r_d4 / p), (double)db(r_a4 / p), r_c4 > 0 ? "rings" : "silent", (double)db(r_a3_a4 / p_a3),
           (double)db(r_ding / p_d4), (double)(10 * __builtin_log10f(d4 / (d3 + 1e-30f))));
    check(db(r_d4 / p) > -31 && db(r_d4 / p) < -23, "F1, F2: the Ding makes D4 resonate, 23 to 31 dB under it");
    check(r_a4 > 0 && r_a3_a4 > 0 && r_ding > 0, "F1: the Ding makes A4 ring, A3 makes A4 ring, D4 makes the Ding ring");
    check(r_c4 == 0, "F1: C4 shares no partial with the Ding and stays silent");
    check(r_d4_start < 0.1f * r_d4, "F3: the resonance grows slowly, no attack (first 10 ms under -20 dB of its peak)");
    check(d3 < 0.001f * d4, "F5: D4 makes the Ding's octave ring, not its fundamental");

    /* F4: D4 struck, a finger on it at 450 ms, then the Ding at 600 ms; against C4 struck and damped the same way
     * (the same random draws), D4 damped from the start. From 700 ms both are the Ding alone. */
    struct ev ev[HANDPAN_NOTES + 3];
    int e = ev_damp_all_but(ev, 6, 6); /* the Ding too: D4 would make it resonate before its strike */
    ev[e++] = (struct ev){5, 's', 6, 0.7f, 0};
    ev[e++] = (struct ev){450, 'd', 6, 0, 0};
    ev[e++] = (struct ev){600, 's', 0, 1, 0};
    n = render(ev, e, 3, KURD, NULL);
    memcpy(ref, buf, sizeof(float) * (size_t)n);
    e = ev_damp_all_but(ev, 3, 3);
    ev[e++] = (struct ev){5, 's', 3, 0.7f, 0};
    ev[e++] = (struct ev){450, 'd', 3, 0, 0};
    ev[e++] = (struct ev){600, 's', 0, 1, 0};
    render(ev, e, 3, KURD, NULL);
    float diff = 0;
    for (int i = ms(700); i < n; i++)
        diff += (ref[i] - buf[i]) * (ref[i] - buf[i]);
    check(diff == 0, "F4: a note under a finger does not resonate");

    printf("  sound          Ding hard: all resonance\n");
    int quiet = 0;
    for (int s = 0; s < HANDPAN_SOUNDS; s++) {
        sound = s;
        float ps = resonance(0, 1, -1, 6), r = ref_peak(0, ms(6000));
        printf("  %-14s %s%.1f dB\n", sound_names[s], r > 0 ? "" : "silent ", r > 0 ? (double)db(r / ps) : 0.0);
        quiet += r == 0;
        if (s == 0 || s == 2 || s == 4) /* handpan, steel pan, guitar */
            check(r > 0 && r < 0.32f * ps, "F8: it resonates, at least 10 dB under the Ding");
    }
    /* PRD 0018: singing bowl, bell and marimba went; of the 5 sounds the kalimba does not resonate */
    check(quiet >= 1, "F8: in D Kurd at least 1 sound does not resonate on the Ding");
    sound = 0;

    /* F13: no loop. Two struck notes that share a frequency (the Ding's octave is D4) never drive each other, so the
     * Ding and D4 struck together render as the Ding alone plus D4 alone. D4 alone is struck after C4 (no shared
     * partial) to draw the same random numbers as in the pair; minus C4 alone. In test 1 a loop held the sound. */
    static float sum[RATE * 4];
    const int pair[4][2] = {{0, 6}, {0, -1}, {3, 6}, {3, -1}};
    n = ms(4000);
    for (int c = 0; c < 4; c++) {
        e = ev_damp_all_but(ev, pair[c][0], pair[c][1] < 0 ? pair[c][0] : pair[c][1]);
        ev[e++] = (struct ev){5, 's', pair[c][0], 1, 0.5f};
        if (pair[c][1] >= 0)
            ev[e++] = (struct ev){5, 's', pair[c][1], 1, 0.5f};
        render(ev, e, 4, KURD, NULL);
        for (int i = 0; i < n; i++)
            sum[i] = c == 0 ? buf[i] : c == 2 ? sum[i] - buf[i] : sum[i] - (c == 1 ? buf[i] : -buf[i]);
    }
    float rest = 0;
    for (int i = 0; i < n; i++)
        rest = sum[i] > rest ? sum[i] : -sum[i] > rest ? -sum[i] : rest;
    printf("  the Ding and D4 struck together, minus each alone: %.2g\n", (double)rest);
    check(rest < 1e-5f, "F13: two struck notes do not drive each other (no loop)");
    struct ev mel[200];
    uint32_t r = 1;
    e = 0;
    for (int t = 0; t < 80; t++) /* to listen: a busy melody with chords */
        if (m_noise_from(&r) > -0.2f) {
            int k = (int)((m_noise_from(&r) + 1) * 4.5f) % HANDPAN_NOTES;
            float st = 0.5f + 0.5f * m_noise_from(&r), po = 0.5f + 0.5f * m_noise_from(&r);
            mel[e++] = (struct ev){125.0f * (float)t, 's', k, st, po};
            if (m_noise_from(&r) > 0.6f)
                mel[e++] = (struct ev){125.0f * (float)t, 's', (k + 4) % HANDPAN_NOTES, 0.8f, 0.5f};
        }
    render(mel, e, 14, KURD, "resonance_melody");

    printf("strike variation (F6):\n");
    struct ev rep[HANDPAN_NOTES + 16];
    e = ev_damp_all_but(rep, 4, 4);
    for (int k = 0; k < 8; k++) {
        rep[e++] = (struct ev){5 + 1000.0f * (float)k, 's', 4, 0.6f, 0.3f};
        rep[e++] = (struct ev){900 + 1000.0f * (float)k, 'd', 4, 0, 0};
    }
    render(rep, e, 8, KURD, NULL);
    float pk[8], lo = 1, hi = 0;
    int same = 0;
    for (int k = 0; k < 8; k++) {
        pk[k] = peak(ms(1000.0f * (float)k), ms(1000.0f * (float)k + 900));
        lo = pk[k] < lo ? pk[k] : lo;
        hi = pk[k] > hi ? pk[k] : hi;
        for (int j = 0; j < k; j++)
            same += pk[j] == pk[k];
    }
    printf("  pad 4 at 0.6, 8 times: peaks %.4f to %.4f (%.1f dB)\n", (double)lo, (double)hi, (double)db(hi / lo));
    check(same == 0 && db(hi / lo) > 0.05f && db(hi / lo) < 1.5f, "F6: 8 strikes differ, peaks within 1.5 dB");
    struct ev demo[8];
    for (int k = 0; k < 8; k++)
        demo[k] = (struct ev){600.0f * (float)k, 's', 4, 0.6f, 0.3f};
    render(demo, 8, 7, KURD, "variation_pad4");

    printf("glide (F7):\n");
    struct handpan_voice v;
    float out[BLOCK], hz = 440;
    memset(&v, 0, sizeof v);
    handpan_sound(0);
    handpan_voice_strike(&v, hz, 1, 0, RATE);
    float at_strike = cents_of(&v, hz);
    handpan_voice_render(&v, out, BLOCK, 0.12f);
    handpan_voice_render(&v, out, BLOCK, 0.12f); /* the first step is at the start of the second block */
    float block1 = cents_of(&v, hz);
    for (int t = 0; t < ms(300); t += BLOCK)
        handpan_voice_render(&v, out, BLOCK, 0.12f);
    float later = cents_of(&v, hz);
    handpan_voice_strike(&v, hz, 0.3f, 0, RATE);
    float soft = cents_of(&v, hz);
    printf("  strength 1: %.2f cents at the strike, %.2f after 2 blocks, %.3f after 300 ms; strength 0.3: %.2f\n",
           (double)at_strike, (double)block1, (double)later, (double)soft);
    check(at_strike > 11.5f && at_strike < 12.5f && block1 < at_strike && block1 > 10.5f,
          "F7: a hard strike starts 12 cents sharp and glides down");
    check(later > -0.2f && later < 0.2f, "F7: after 300 ms it is on the tuned pitch");
    check(soft < 1.2f, "F7: a strike at 0.3 glides by about 1 cent or less");
    struct ev gl[8];
    for (int k = 0; k < 8; k++)
        gl[k] = (struct ev){700.0f * (float)k, 's', k % 2 ? 6 : 0, k < 4 ? 1.0f : 0.3f, 0};
    render(gl, 8, 7, KURD, "glide_hard_then_soft");

    struct ev on = {5, 's', 0, 1, 0};
    render(&on, 1, 7, KURD, "resonance_ding_on");
    e = ev_damp_all_but(ev, 0, 0);
    ev[e++] = on;
    render(ev, e, 7, KURD, "resonance_ding_off");
}

static float hp_peak(int from, int to) /* the peak above 2 kHz (2 Butterworth high-passes): the tick of PRD 0020 */
{
    float w = 2 * PI * 2000 / RATE, al = __builtin_sinf(w) / (2 * 0.7071f), c = __builtin_cosf(w), a0 = 1 + al;
    float b0 = (1 + c) / 2 / a0, b1 = -(1 + c) / a0, a1 = -2 * c / a0, a2 = (1 - al) / a0, p = 0;
    float x[2][2] = {{0}}, y[2][2] = {{0}};
    for (int i = from; i < to; i++) {
        float v = buf[i];
        for (int s = 0; s < 2; s++) {
            float o = b0 * v + b1 * x[s][0] + b0 * x[s][1] - a1 * y[s][0] - a2 * y[s][1];
            x[s][1] = x[s][0];
            x[s][0] = v;
            y[s][1] = y[s][0];
            y[s][0] = o;
            v = o;
        }
        p = v > p ? v : -v > p ? -v : p;
    }
    return p;
}

/* PRD 0020: metal on hard strikes, candidate A (a contact tick from strength 0.7 on). */
static void hard_edge(void)
{
    printf("metal on hard strikes (PRD 0020):\n");
    static const float steps[] = {1.0f, 0.9f, 0.8f, 0.7f, 0.5f, 0.3f};
    struct ev ev[48];
    int e = 0;
    for (int k = 0; k < 12; k++) /* the Ding, then D4 (pad 6) */
        ev[e++] = (struct ev){1200.0f * (float)k, 's', k < 6 ? 0 : 6, steps[k % 6], 0.3f};
    render(ev, e, 15, KURD, "hard_edge_ding_d4");

    /* 90 BPM in eighths: soft and medium notes, a hard accent on each beat 1, a hard chord with "A" at the end */
    static const struct {
        int pad;
        float strength;
    } line[] = {{0, 1.0f}, {4, 0.4f}, {6, 0.5f}, {3, 0.4f}, {8, 0.6f}, {6, 0.4f}, {2, 0.5f}, {3, 0.4f},
                {4, 1.0f}, {5, 0.4f}, {3, 0.5f}, {6, 0.4f}, {1, 0.9f}, {7, 0.5f}, {2, 0.4f}, {6, 0.5f},
                {0, 1.0f}, {6, 0.5f}, {8, 0.4f}, {1, 0.6f}, {7, 0.8f}, {2, 0.4f}, {3, 0.5f}, {4, 0.4f}};
    for (int s = 0; s < HANDPAN_SOUNDS; s++) {
        e = 0;
        for (int k = 0; k < (int)(sizeof line / sizeof line[0]); k++)
            ev[e++] = (struct ev){333.0f * (float)k, 's', line[k].pad, line[k].strength, 0.3f};
        for (int k = 0; k < 3; k++)
            ev[e++] = (struct ev){8400, 's', (int[]){0, 4, 6}[k], 1.0f, 0.3f};
        char name[48];
        snprintf(name, sizeof name, "hard_edge_melody_%s", sound_names[s]);
        sound = s;
        render(ev, e, 13, KURD, name);
    }
    sound = 0;

    /* F1: up to 0.7 the sound is as on main, bit for bit (the hash of main), and the tick never runs: it is the only
     * strike sound that takes the shared noise */
    uint32_t h = 2166136261u;
    e = 0;
    for (int k = 0; k < 16; k++)
        ev[e++] = (struct ev){250.0f * (float)k, 's', k % 9, 0.2f + 0.5f * (float)(k % 5) / 4, 0.25f * (float)(k % 5)};
    for (int k = 0; k < 3; k++)
        ev[e++] = (struct ev){4000, 's', k, 0.7f, 0.5f};
    int n = render(ev, e, 6, KURD, NULL);
    for (int i = 0; i < n; i++) {
        uint32_t b;
        memcpy(&b, &buf[i], 4);
        h = (h ^ b) * 16777619u;
    }
    printf("  up to 0.7: hash %08x\n", h);
    check(h == 0x76b1174cu && m_rng == 0x12345678u, "F1: up to strength 0.7 the sound is as on main, no tick");

    float hp[6], top = 0;
    printf("  the Ding: strength, peak, peak above 2 kHz\n");
    for (int k = 0; k < 6; k++) {
        struct ev one = {0, 's', 0, steps[k], 0.3f};
        render(&one, 1, 0.5f, KURD, NULL);
        hp[k] = hp_peak(0, ms(500));
        float p = peak(ms(30), ms(500)); /* the note after the tick */
        top = k == 0 ? p : top;
        printf("    %.1f  %.3f  %.4f (%.1f dB under the hard Ding)\n", (double)steps[k], (double)p, (double)hp[k],
               (double)-db(hp[k] / top));
    }
    check(db(hp[0] / top) > -20 && db(hp[0] / top) < -18,
          "F2: at strength 1 the tick peaks 18 to 20 dB under the Ding");
    check(hp[3] < 0.1f * hp[0], "F1: at 0.7 nothing above 2 kHz (20 dB under the tick at 1)");
    check(hp[0] > hp[1] && hp[1] > hp[2] && hp[2] > hp[3], "F2: the tick grows smoothly from 0.7 to 1");

    struct ev chord[3];
    for (int k = 0; k < 3; k++)
        chord[k] = (struct ev){0, 's', (int[]){0, 4, 5}[k], 0.7f, 0.3f};
    render(chord, 3, 0.5f, KURD, NULL);
    float floor = hp_peak(0, ms(500));
    for (int k = 0; k < 3; k++)
        chord[k].strength = 1;
    render(chord, 3, 0.5f, KURD, NULL);
    float hp_chord = hp_peak(0, ms(500));
    printf("  a chord of 3 hard notes above 2 kHz %.4f (without a tick %.4f), one note %.4f\n", (double)hp_chord,
           (double)floor, (double)hp[0]);
    check(hp_chord < 1.26f * hp[0] + floor, "F4: a hard chord gives one tick, not 3");

    int ticks = 0; /* F6: the hard Ding takes the shared noise only where the tick plays */
    for (int k = 0; k < HANDPAN_SOUNDS; k++) {
        sound = k;
        struct ev one = {0, 's', 0, 1, 0.3f};
        render(&one, 1, 0.2f, KURD, NULL);
        ticks |= (m_rng != 0x12345678u) << k;
    }
    sound = 0;
    check(ticks == (1 << 0 | 1 << 2), "F6: the tick plays for the handpan and the steel pan only");
}

int main(void)
{
    mkdir("build/host/handpan", 0755);

    printf("scales (root D, against the table in PRD 0003):\n");
    handpan_init(RATE);
    for (int s = 0; s < HANDPAN_SCALES; s++) {
        handpan_tune(s, 0);
        int ok = handpan_midi(0) == 50;
        for (int k = 0; k < 8; k++)
            ok &= handpan_midi(pad_of_note[k]) == prd_scales[s][k];
        check(ok, scale_names[s]);
    }
    handpan_tune(KURD, 5);
    check(handpan_midi(0) == 55 && handpan_midi(4) == 62, "root +5 moves all notes (G Kurd: Ding G3, pad 4 D4)");
    handpan_tune(KURD, 0);
    check(handpan_midi(4) == 57 && handpan_midi(5) == 58 && handpan_midi(3) == 60 && handpan_midi(1) == 67 &&
              handpan_midi(8) == 69,
          "zig-zag: D Kurd pad 4 A3, pad 5 Bb3, pad 3 C4 ... pad 1 G4, pad 8 A4");

    const char *strength_names[] = {"soft", "medium", "hard"}, *position_names[] = {"middle", "between", "edge"};
    for (int s = 0; s < 3; s++)
        for (int p = 0; p < 3; p++) {
            struct ev ev[HANDPAN_NOTES];
            for (int k = 0; k < HANDPAN_NOTES; k++)
                ev[k] = (struct ev){600.0f * (float)k, 's', k == 0 ? 0 : pad_of_note[k - 1], 0.5f * (float)s,
                                    0.5f * (float)p}; /* the Ding, then the tonefields from low to high */
            char name[32];
            snprintf(name, sizeof name, "kurd_%s_%s", strength_names[s], position_names[p]);
            render(ev, HANDPAN_NOTES, 8.4f, KURD, name);
        }
    for (int s = 0; s < HANDPAN_SCALES; s++) {
        struct ev ev[HANDPAN_NOTES];
        for (int k = 0; k < HANDPAN_NOTES; k++)
            ev[k] = (struct ev){450.0f * (float)k, 's', k == 0 ? 0 : pad_of_note[k - 1], 0.6f, 0.3f};
        char name[32];
        snprintf(name, sizeof name, "scale_%d_%s", s + 1, scale_names[s]);
        render(ev, HANDPAN_NOTES, 7.0f, s, name);
    }

    printf("levels and touch:\n");
    struct ev all[HANDPAN_NOTES];
    for (int k = 0; k < HANDPAN_NOTES; k++)
        all[k] = (struct ev){0, 's', k, 1, 1};
    render(all, 4, 4, KURD, "chord_4_hard");
    float p_chord = peak(0, ms(4000));
    render(all, HANDPAN_NOTES, 4, KURD, "all_9_hard");
    printf("  hard at the edge, in one audio block: 4 notes peak %.3f, all 9 peak %.3f (the mix limiter, F10)\n",
           (double)p_chord, (double)peak(0, ms(4000)));
    check(p_chord < 0.99f, "a chord of 4 hard notes does not clip");

    struct ev one = {0, 's', 4, 0, 0}; /* pad 4: the lowest tonefield (A3) */
    render(&one, 1, 1, KURD, NULL);
    float p_soft = peak(0, ms(1000));
    one.strength = 1;
    render(&one, 1, 1, KURD, NULL);
    float p_hard = peak(0, ms(1000));
    printf("  pad 4 soft peak %.3f, hard peak %.3f\n", (double)p_soft, (double)p_hard);
    check(p_soft > 0.004f, "the softest note is audible (above -48 dB)");
    check(p_hard > 0.1f && p_hard < 0.5f, "a hard note peaks between 0.1 and 0.5");
    check(p_hard > 8 * p_soft, "a hard note is at least 18 dB louder than the softest one");

    one = (struct ev){0, 's', 4, 0.5f, 0};
    render(&one, 1, 1, KURD, NULL);
    float b_mid = brightness(0, ms(500));
    one.position = 1;
    render(&one, 1, 1, KURD, NULL);
    float b_edge = brightness(0, ms(500));
    printf("  pad 4 brightness middle %.5f, edge %.5f\n", (double)b_mid, (double)b_edge);
    check(b_edge > 2.5f * b_mid, "the edge is clearly brighter than the middle (slope energy 2.5 times)");

    /* A finger on every other note: the Ding, E4 and A4 resonate with A3 (PRD 0016) and ring on after its damp. */
    struct ev damped[HANDPAN_NOTES + 1];
    int nd = ev_damp_all_but(damped, 4, 4);
    damped[nd++] = (struct ev){5, 's', 4, 0.5f, 0.3f};
    damped[nd++] = (struct ev){400, 'd', 4, 0, 0};
    render(damped, nd - 1, 1, KURD, NULL);
    float e_ring = energy(ms(700), ms(900));
    render(damped, nd, 1, KURD, NULL);
    float e_damp = energy(ms(700), ms(900));
    printf("  pad 4 energy 700-900 ms: ringing %.4f, damped at 400 ms %.8f\n", (double)e_ring, (double)e_damp);
    check(e_damp < 0.001f * e_ring, "a damp at 400 ms silences the note within 300 ms");

    struct ev ding[] = {{0, 's', 0, 0.7f, 0}, {300, 'c', 0, 0, 0}};
    render(ding, 2, 1, KURD, NULL);
    float step_before = 0, step_after = 0;
    for (int i = ms(290); i < ms(300); i++)
        step_before = buf[i] - buf[i - 1] > step_before ? buf[i] - buf[i - 1] : step_before;
    for (int i = ms(300); i < ms(310); i++)
        step_after = buf[i] - buf[i - 1] > step_after ? buf[i] - buf[i - 1] : step_after;
    float e_choke = energy(ms(400), ms(500));
    render(ding, 1, 1, KURD, NULL);
    float e_ding = energy(ms(400), ms(500));
    check(e_choke < 0.001f * e_ding, "the choke silences the Ding within 100 ms");
    check(step_after <= 1.05f * step_before, "the choke makes no click (no larger sample step than before)");

    struct ev knock[] = {{0, 'b', 0, 0.3f, 0}};
    render(knock, 1, 1.5f, KURD, NULL);
    float p_bump_soft = peak(0, ms(1500));
    knock[0].strength = 1;
    render(knock, 1, 1.5f, KURD, NULL);
    float p_bump_hard = peak(0, ms(1500));
    printf("  bump peak at 0.3: %.3f, at 1.0: %.3f\n", (double)p_bump_soft, (double)p_bump_hard);
    check(p_bump_hard < 0.99f && p_bump_soft > 0.02f, "the bump is audible and does not clip");
    check(p_bump_hard > 2 * p_bump_soft, "a harder knock is louder");

    printf("tak (PRD 0010, F4):\n");
    float b_bump = brightness(0, ms(100));
    struct ev tak[] = {{0, 't', 0, 0.3f, 0}};
    render(tak, 1, 1.5f, KURD, NULL);
    float p_tak_soft = peak(0, ms(1500));
    tak[0].strength = 1;
    render(tak, 1, 1.5f, KURD, NULL);
    float p_tak_hard = peak(0, ms(1500)), p_tak_tail = peak(ms(150), ms(1500)), b_tak = brightness(0, ms(100));
    printf("  tak peak at 0.3: %.3f, at 1.0: %.3f, after 150 ms %.5f; brightness tak %.4f, side shell %.4f\n",
           (double)p_tak_soft, (double)p_tak_hard, (double)p_tak_tail, (double)b_tak, (double)b_bump);
    check(p_tak_hard < 0.99f && p_tak_soft > 0.02f, "the tak is audible and does not clip");
    check(p_tak_hard > 2 * p_tak_soft, "a harder tak is louder");
    check(p_tak_tail < 0.01f * p_tak_hard, "the tak is below -40 dB within 150 ms");
    check(b_tak > 4 * b_bump, "the tak is brighter than the side shell");
    struct ev tak_bump[] = {{0, 'b', 0, 1, 0}, {50, 't', 0, 1, 0}};
    render(tak_bump, 2, 1.5f, KURD, NULL);
    check(peak(0, ms(1500)) < 0.99f, "a tak over a ringing side shell does not clip");

    struct ev demo_damped[] = {
        {0, 's', 4, 0.6f, 0.3f},    {3000, 's', 4, 0.6f, 0.3f}, {3400, 'd', 4, 0, 0},
        {4500, 's', 0, 0.6f, 0.0f}, {4800, 'c', 0, 0, 0},
    };
    render(demo_damped, 5, 6, KURD, "damped");
    struct ev demo_bump[] = {{0, 'b', 0, 0.3f, 0}, {2000, 'b', 0, 0.6f, 0}, {4000, 'b', 0, 1, 0}};
    render(demo_bump, 3, 7, KURD, "bump");
    struct ev demo_tak[] = {{0, 't', 0, 0.3f, 0}, {1000, 't', 0, 0.6f, 0}, {2000, 't', 0, 1, 0},
                            {3500, 'b', 0, 0.6f, 0}, {5000, 't', 0, 0.6f, 0}};
    render(demo_tak, 5, 6, KURD, "tak");
    /* user story 3: notes on the beats, a tak on the off-beats, a side knock on beat 1 (90 BPM) */
    struct ev groove[40];
    int g = 0;
    for (int bar = 0; bar < 3; bar++)
        for (int b = 0; b < 4; b++) {
            float t = 667.0f * (float)(4 * bar + b);
            if (b == 0)
                groove[g++] = (struct ev){t, 'b', 0, 0.7f, 0};
            else
                groove[g++] = (struct ev){t, 's', pad_of_note[(bar + b) % 8], 0.6f, 0.3f};
            groove[g++] = (struct ev){t + 333.0f, 't', 0, b % 2 ? 0.8f : 0.5f, 0};
        }
    render(groove, g, 9.5f, KURD, "tak_groove");

    /* The hash of the renders above since PRD 0028 (the scales bright to dark, Mixolydian; every other WAV the same
     * as be58e8c4 of PRD 0023), from Apple clang -O2 on arm64; another compiler may round differently: then compare
     * the WAVs of the main branch by ear and take its hash. */
    printf("sounds (PRD 0007, F4):\n  hash %08x\n", hash);
    check(hash == 0x30f605b0u, "sound 1 renders bit for bit as the handpan of PRD 0020 (scales of PRD 0028)");
    sounds();
    top_octave();
    livelier();
    hard_edge();

    printf(fail ? "FAIL\n" : "all checks passed\n");
    return fail;
}
