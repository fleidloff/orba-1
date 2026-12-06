/* Looper PRD 0001 M2: the looper's sounds on the Mac. WAVs in build/host/looper/: the 8 drums, a bass line, the
 * keys (the chords of D Ionian, then D major with each of the 8 tilts), a lead line, the click, undo and clear, and
 * a song of 4 layers recorded and played by the looper itself (looper.c drives voices.c as the firmware does).
 * Looper PRD 0002 M2: the 8 sounds of bass, keys and lead (bass_1..8, keys_1..8, lead_1..8: the same phrase in
 * each), the 8 grooves played by the looper for 8 bars with their fills (groove_1..8) and the busiest mix (busy).
 * Checks: every sound starts and ends, a held note holds and stops after its release, the keys rise, the 4
 * instruments about as loud by ear (A-weighted), the 8 sounds of an instrument within 2 dB of each other (the loudest
 * 400 ms, A-weighted), the grooves within 6 dB(A), the song stays under the limiter. Looper PRD 0004 M2: the coin
 * and the jump soft and hard (coin_jump.wav), their notes, and their level against the lead within 1 dB(A) of 8-bit
 * mode of firmware/handpan. Looper PRD 0005 M2: keys_sweep.wav, one held chord through the 8 tilt directions in each of the
 * 8 keys sounds. Looper PRD 0007 M2: the lofi world in build/host/looper/lofi/: the kit, the 24 sounds, the 8 grooves,
 * the open chords, the side knock and the dip, the texture and a song; checks as above, the lofi world within 2 dB(A) of
 * the 8-bit world, the dip's depth, the wobble (none in 8-bit). The load is measured on the
 * Orba (loop.c, the load test): the Mac does not predict it. Looper PRD 0009: the audition set of a round for the
 * listening page (argument: the round; none: no audition). Looper PRD 0015: lofi/keys_led.wav (I I' vi IV V I, then
 * I IV V vi IV I: each chord as it was before). Looper PRD 0013: with the
 * arguments N leads, round N holds only the lofi leads, today and the candidates, alone and over a lofi song. Looper
 * PRD 0014 M2: lofi/press.wav (aftertouch is lofi only), a held lead note pressed (+6 dB, eased off, lighter -6 dB, pressed
 * again, released), a keys chord (no press), and a pressed lead note recorded and played back by the looper; checks:
 * the levels, no jump, the release from the pressed level, the loop's swell as the live one. Exit code 1 when a check
 * fails.
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -DVOICES_AUDITION -Ifirmware/looper -Ifirmware/shared tools/render_looper.c firmware/looper/voices.c \
 *   firmware/looper/chip.c firmware/looper/looper.c firmware/looper/grooves.c firmware/looper/keys.c firmware/looper/chromatic.c \
 *   firmware/shared/modal.c -o build/host/render_looper -lm */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "chip.h"
#include "grooves.h"
#include "keys.h"
#include "looper.h"
#include "voices.h"
#include "wav.h"

#ifndef VOICES_AUDITION
#error "build with -DVOICES_AUDITION (the command in firmware/looper/CLAUDE.md)"
#endif

#define RATE 48000
#define MS (RATE / 1000)
#define MAX (60 * RATE)
#define BPM 100.0f

struct looper_bank bank;
static float out[MAX], w[MAX];
static int fail, world; /* looper PRD 0007: 1 renders the lofi world */
static const char *prefix = "";

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

static void render(int from_ms, int to_ms)
{
    for (int t = from_ms; t < to_ms; t++)
        voices_render(out + t * MS, MS);
}

static float peak(int from_ms, int to_ms)
{
    float p = 0;
    for (int i = from_ms * MS; i < to_ms * MS; i++)
        p = fabsf(out[i]) > p ? fabsf(out[i]) : p;
    return p;
}

static float rms(const float *x, int from, int to)
{
    double e = 0;
    for (int i = from; i < to; i++)
        e += (double)x[i] * (double)x[i];
    return (float)sqrt(e / (to - from));
}

/* The rms after the A-weighting of IEC 61672, as tools/render_ambience.c: 0 dB at 1 kHz. */
static double a_pass(const float *x, int from, int to)
{
    static const double hz[6] = {20.6, 20.6, 107.7, 737.9, 12194, 12194};
    double x1[6] = {0}, y1[6] = {0}, e = 0;
    for (int i = from; i < to; i++) {
        double v = (double)x[i];
        for (int s = 0; s < 6; s++) {
            double k = tan(M_PI * hz[s] / RATE), b = s < 4 ? 1 / (1 + k) : k / (1 + k), a = (k - 1) / (1 + k);
            double y = s < 4 ? b * (v - x1[s]) - a * y1[s] : b * (v + x1[s]) - a * y1[s];
            x1[s] = v;
            y1[s] = y;
            v = y;
        }
        e += v * v;
    }
    return sqrt(e / (to - from));
}

static float a_db(int from_ms, int to_ms);

/* The loudest 400 ms (A-weighted), in steps of 100 ms: about the loudness by ear of a short or a long sound. */
static float a_top_db(int from_ms, int to_ms)
{
    float top = -200;
    for (int t = from_ms; t + 400 <= to_ms; t += 100) {
        float db = a_db(t, t + 400);
        top = db > top ? db : top;
    }
    return top;
}

static float a_db(int from_ms, int to_ms)
{
    static double norm;
    if (norm == 0) {
        for (int i = 0; i < 2 * RATE; i++)
            w[i] = (float)sin(2 * M_PI * 1000 * i / RATE);
        norm = a_pass(w, 0, 2 * RATE) / (double)rms(w, 0, 2 * RATE);
    }
    return 20 * log10f((float)(a_pass(out, from_ms * MS, to_ms * MS) / norm));
}

/* The pitch from the rising zero crossings (linear between samples), as tools/render_chip.c. */
static float pitch_hz(int from_ms, int to_ms)
{
    double first = -1, last = 0;
    int count = 0;
    for (int i = from_ms * MS + 1; i < to_ms * MS; i++) {
        double p = (double)out[i - 1], q = (double)out[i];
        if (p < 0 && q >= 0) {
            double t = i - 1 + p / (p - q);
            if (first < 0)
                first = t;
            else
                count++;
            last = t;
        }
    }
    return count > 0 ? (float)(count * RATE / (last - first)) : 0;
}

static void save(const char *name, int ms)
{
    char path[128];
    snprintf(path, sizeof path, "build/host/looper/%s%s.wav", prefix, name);
    write_wav(path, out, ms * MS, RATE);
}

static void clear(void)
{
    memset(out, 0, sizeof out);
    voices_init(RATE);
    voices_tempo(BPM);
    voices_world(world);
}

/* Each drum, 600 ms apart, then a groove of 2 bars at 100 BPM (150 ms a 16th). */
static float drums(void)
{
    clear();
    int ok = 1;
    for (int d = 0; d < 8; d++) {
        voices_on(INST_DRUMS, 0, d, 0.8f, 0);
        render(d * 600, d * 600 + 600);
        ok &= peak(d * 600, d * 600 + 50) > 0.02f;
    }
    render(4800, 6000);
    check(ok, "each of the 8 drums sounds");
    check(peak(5900, 6000) < 0.002f, "the drums end");
    static const char *groove[2] = {"k.h.s.h.k.k.s.hok.h.s.h.k.hts.co", "k.h.s.h.k.k.s.hok.h.s.hlk.hts.cc"};
    int t = 6000;
    for (int bar = 0; bar < 4; bar++)
        for (int s = 0; s < 16; s++) {
            char c = groove[bar % 2][2 * s];
            int d = c == 'k' ? 0 : c == 's' ? 1 : c == 'h' ? 2 : c == 'o' ? 3 : c == 'l' ? 4 : c == 't' ? 5
                  : c == 'c' ? 6 : -1;
            if (d >= 0)
                voices_on(INST_DRUMS, 0, d, s % 4 == 0 ? 0.9f : 0.6f, 0);
            render(t, t + 150);
            t += 150;
        }
    render(t, t + 1000);
    save("drums", t + 1000);
    return a_db(6000, 6000 + 64 * 150);
}

/* Sound 1: a held note holds and stops after its release. */
static void bass_hold(void)
{
    clear();
    voices_on(INST_BASS, 0, 38, 0.8f, 0);
    render(0, 600);
    float held = peak(500, 600), first = peak(0, 100);
    voices_off(INST_BASS, 38);
    render(600, 1400);
    check(held > 0.5f * first, "a held bass note holds");
    check(peak(1300, 1400) < 0.002f, "and stops after its release");
}

static int phrase_end, fails_start, fails_end;

/* Every sound starts within its first 600 ms and is silent 1.5 s after the phrase. */
static void ends(const char *name, int t)
{
    render(t, t + 1500);
    fails_start += peak(0, 600) < 0.01f;
    fails_end += peak(t + 1400, t + 1500) > 0.002f;
    if (peak(0, 600) < 0.01f || peak(t + 1400, t + 1500) > 0.002f)
        printf("    %s: start %.4f, end %.4f\n", name, (double)peak(0, 600), (double)peak(t + 1400, t + 1500));
    save(name, t + 1500);
    phrase_end = t;
}

/* A bass line of quarters held 3 16ths, over 4 bars at 100 BPM. Returns the level of the phrase (sound 1: by the
 * rms of PRD 0001); top: its loudest 400 ms. */
static int bass_phrase(int sound)
{
    clear();
    static const int line[8] = {38, 38, 45, 43, 36, 36, 43, 40};
    int t = 0;
    for (int k = 0; k < 16; k++, t += 600) {
        voices_on(INST_BASS, sound, line[k % 8], k % 4 == 0 ? 0.9f : 0.7f, 0);
        render(t, t + 450);
        voices_off(INST_BASS, line[k % 8]);
        render(t + 450, t + 600);
    }
    return t;
}

static float bass(int sound, float *top)
{
    int t = bass_phrase(sound);
    char name[16];
    snprintf(name, sizeof name, "bass_%d", sound + 1);
    ends(name, t);
    *top = a_top_db(0, t);
    return a_db(0, t);
}

static int sounding[KEYS_MAX], nsounding;

static void chord_at(int base, int d, int dir, float s, int sound)
{
    nsounding = keys_chord(KEYS_IONIAN, d, dir, base, world, sounding);
    for (int i = 0; i < nsounding; i++)
        voices_on(INST_KEYS, sound, sounding[i], s, 0);
}

static void chord_off(void)
{
    for (int i = 0; i < nsounding; i++)
        voices_off(INST_KEYS, sounding[i]);
    nsounding = 0;
}

static void chord(int d, int dir, float s, int sound)
{
    chord_at(50, d, dir, s, sound);
}


/* Sound 1: the 8 chords of D Ionian, then D major with each tilt (keys_tilts.wav). */
static void keys_tilts(void)
{
    clear();
    chord(0, 0, 0.8f, 0);
    render(0, 1000);
    if (!world) {
        check(peak(0, 20) < peak(200, 260), "the keys rise");
        check(peak(900, 1000) > 0.4f * peak(200, 260), "a held chord holds");
    }
    chord_off();
    render(1000, 2000);
    check(peak(1900, 2000) < 0.002f, "and fades after its release");
    int t = 2000;
    for (int d = 0; d < 8; d++, t += 800) {
        chord(d, 0, 0.7f, 0);
        render(t, t + 600);
        chord_off();
        render(t + 600, t + 800);
    }
    for (int dir = 0; dir <= TILT_AWAY_LEFT; dir++, t += 800) {
        chord(0, dir, 0.7f, 0);
        render(t, t + 600);
        chord_off();
        render(t + 600, t + 800);
    }
    render(t, t + 1000);
    save("keys_tilts", t + 1000);
}

/* Looper PRD 0015: I I' vi IV V I, then I IV V vi IV I of D Ionian, flat (keys_led.wav). */
static void keys_led(void)
{
    clear();
    static const int prog[2][6] = {{0, 7, 5, 3, 4, 0}, {0, 3, 4, 5, 3, 0}};
    int t = 0;
    for (int k = 0; k < 2; k++) {
        for (int i = 0; i < 6; i++, t += 2000) {
            chord(prog[k][i], 0, 0.7f, 0);
            render(t, t + 1800);
            chord_off();
            render(t + 1800, t + 2000);
        }
        render(t, t + 1000);
        t += 1000;
    }
    save("keys_led", t);
}

/* Looper PRD 0005: D held, then each tilt direction for 400 ms and flat again, as loop.c plays a held chord that
 * follows the tilt (all notes struck again), in each of the 8 sounds. */
static void keys_sweep(void)
{
    clear();
    static const int dirs[10] = {TILT_FLAT, TILT_AWAY, TILT_AWAY_RIGHT, TILT_RIGHT, TILT_TOWARD_RIGHT, TILT_TOWARD,
                                 TILT_TOWARD_LEFT, TILT_LEFT, TILT_AWAY_LEFT, TILT_FLAT};
    int t = 0, silent = 0;
    for (int sound = 0; sound < VOICES_SOUNDS; sound++) {
        struct held h = {.scale = KEYS_IONIAN, .d = 0, .dir = TILT_FLAT, .base = 50};
        h.n = keys_chord(KEYS_IONIAN, 0, TILT_FLAT, 50, 0, h.pitch);
        for (int i = 0; i < h.n; i++)
            voices_on(INST_KEYS, sound, h.pitch[i], 0.7f, 0);
        for (int k = 0; k < 10; k++, t += 400) {
            struct held old = h;
            if (keys_follow(&h, dirs[k])) {
                for (int i = 0; i < old.n; i++)
                    voices_off(INST_KEYS, old.pitch[i]);
                for (int i = 0; i < h.n; i++)
                    voices_on(INST_KEYS, sound, h.pitch[i], 0.7f, 0);
            }
            render(t, t + 400);
            silent += peak(t, t + 150) < 0.01f;
        }
        for (int i = 0; i < h.n; i++)
            voices_off(INST_KEYS, h.pitch[i]);
        render(t, t + 800);
        t += 800;
    }
    check(!silent, "a held chord through the 8 directions: each change sounds, in each of the 8 keys sounds");
    check(peak(t - 100, t) < 0.002f, "and it ends after the release");
    save("keys_sweep", t);
}

/* A progression of 4 chords, a bar each, held 2.2 s. */
static int keys_phrase(int sound)
{
    clear();
    static const int prog[4] = {0, 5, 3, 4};
    int t = 0;
    for (int i = 0; i < 4; i++, t += 2400) {
        chord(prog[i], i == 3 ? TILT_AWAY_RIGHT : 0, 0.7f, sound);
        render(t, t + 2200);
        chord_off();
        render(t + 2200, t + 2400);
    }
    return t;
}

static float keys(int sound, float *top)
{
    int t = keys_phrase(sound);
    char name[16];
    snprintf(name, sizeof name, "keys_%d", sound + 1);
    ends(name, t);
    *top = a_top_db(0, t);
    return a_db(0, t);
}

/* A lead line with a long note: the vibrato comes after 350 ms. */
static int lead_phrase(int sound)
{
    clear();
    static const int line[] = {62, 64, 66, 69, 71, 69, 66, 64, 62, 0, 74, 0};
    static const int len[] = {300, 300, 300, 600, 300, 300, 300, 300, 1500, 300, 1500, 600};
    int t = 0;
    for (unsigned i = 0; i < sizeof line / sizeof line[0]; i++) {
        if (line[i])
            voices_on(INST_LEAD, sound, line[i], 0.7f, 0);
        render(t, t + len[i] - 50);
        if (line[i])
            voices_off(INST_LEAD, line[i]);
        render(t + len[i] - 50, t + len[i]);
        t += len[i];
    }
    return t;
}

static float lead(int sound, float *top)
{
    int t = lead_phrase(sound);
    char name[16];
    snprintf(name, sizeof name, "lead_%d", sound + 1);
    ends(name, t);
    *top = a_top_db(0, t);
    return a_db(0, t);
}

static int within(const float *db, float range, const char *inst)
{
    float lo = db[0], hi = db[0];
    printf("    %s dB(A), loudest 400 ms:", inst);
    for (int i = 0; i < VOICES_SOUNDS; i++) {
        printf(" %.1f", (double)db[i]);
        lo = fminf(lo, db[i]);
        hi = fmaxf(hi, db[i]);
    }
    printf("\n");
    return hi - lo < range;
}

static void effects(void)
{
    clear();
    for (int i = 0; i < 4; i++) {
        voices_click();
        render(i * 500, i * 500 + 500);
    }
    voices_undo();
    render(2000, 3000);
    voices_clear();
    render(3000, 4500);
    check(peak(0, 50) > 0.05f && peak(2000, 2100) > 0.02f && peak(3000, 3100) > 0.02f, "click, undo and clear sound");
    save("click_undo_clear", 4500);
}

/* Looper PRD 0004: a knock, soft (0.3) and hard (1), the coin then the jump. F2: the level of each against the
 * lead of sound 1 (a strike held 300 ms) is within 1 dB(A) of the same in firmware/handpan (lead_strike, coin and jump in
 * firmware/handpan/handpan.c, rendered here with the same 8-bit voice): the first 250 ms. */
static void knocks(void)
{
    clear();
    for (int i = 0; i < 4; i++) {
        voices_on(INST_DRUMS, 0, i < 2 ? DRUM_COIN : DRUM_JUMP, i % 2 ? 1.0f : 0.3f, 0);
        render(i * 600, i * 600 + 600);
    }
    render(2400, 3000);
    save("coin_jump", 3000);
    float c1 = pitch_hz(600, 655), c2 = pitch_hz(670, 800), j1 = pitch_hz(1800, 1815), j2 = pitch_hz(1900, 1940);
    printf("    coin %.0f then %.0f Hz, jump %.0f rising to %.0f Hz\n", (double)c1, (double)c2, (double)j1, (double)j2);
    check(fabsf(c1 - 987.77f) < 3 && fabsf(c2 - 1318.51f) < 4, "the coin: B5, then E6 after 60 ms");
    check(j1 < 480 && j2 > 700, "the jump: from G4 up an octave");
    check(peak(0, 50) < peak(600, 650) && peak(1200, 1250) < peak(1800, 1850), "a soft knock is quieter");
    check(peak(2900, 3000) < 0.002f && peak(1100, 1200) < 0.002f, "both end");
    float coin = a_db(600, 850), jump = a_db(1800, 2050);

    clear();
    voices_on(INST_LEAD, 0, 69, 0.8f, 0);
    render(0, 300);
    voices_off(INST_LEAD, 69);
    render(300, 600);
    float lead = a_db(0, 250);

    float s = 0.8f;
    struct chip_note fw[3] = {
        {.kind = CHIP_PULSE, .vol = (uint8_t)(1 + (int)(14.0f * (0.06f + 0.94f * s * s) + 0.5f)),
         .hz = 440.0f * (1 + 0.006956f * s * s), .to_hz = 440.0f, .glide_ms = 40, .duty = 0.5f, .step_ms = 70,
         .gain = 0.06f},
        {.kind = CHIP_PULSE, .vol = 15, .hz = 987.77f, .to_hz = 1318.51f, .hold_ms = 60, .duty = 0.5f, .step_ms = 27,
         .gain = 0.055f},
        {.kind = CHIP_PULSE, .vol = 15, .hz = 392.0f, .to_hz = 784.0f, .glide_ms = 40, .duty = 0.5f, .step_ms = 10,
         .gain = 0.1f},
    };
    float fw_db[3];
    for (int k = 0; k < 3; k++) {
        struct chip_voice v = {0};
        memset(out, 0, 600 * MS * sizeof(float));
        chip_start(&v, &fw[k], RATE);
        for (int t = 0; t < 600; t++)
            chip_render(&v, out + t * MS, MS);
        fw_db[k] = a_db(0, 250);
    }
    float dc = (coin - lead) - (fw_db[1] - fw_db[0]), dj = (jump - lead) - (fw_db[2] - fw_db[0]);
    printf("    against the lead: coin %+.1f, jump %+.1f dB(A); firmware/handpan %+.1f, %+.1f\n", (double)(coin - lead),
           (double)(jump - lead), (double)(fw_db[1] - fw_db[0]), (double)(fw_db[2] - fw_db[0]));
    check(fabsf(dc) < 1 && fabsf(dj) < 1, "the coin and the jump within 1 dB(A) of firmware/handpan against the lead (F2)");
}

/* The looper records 4 layers at 100 BPM, as Frederik would play them, and plays them back. */
static uint32_t now;

static void tick_to(uint32_t t)
{
    for (; now < t; now++) {
        struct lev ev[64];
        int n = looper_tick(now, ev, 64);
        for (int i = 0; i < n; i++) {
            if (ev[i].type == LEV_ON)
                voices_on(ev[i].inst, ev[i].sound, ev[i].pitch, (float)ev[i].vel / 127.0f, 1);
            else if (ev[i].type == LEV_OFF)
                voices_off(ev[i].inst, ev[i].pitch);
            else if (ev[i].type == LEV_CLICK)
                voices_click();
            else if (ev[i].type == LEV_ALL_OFF)
                voices_loop_off();
            else if (ev[i].type == LEV_PRESS)
                voices_press(ev[i].pitch, (int8_t)ev[i].vel, 1);
        }
        voices_render(out + now * MS, MS);
    }
}

static void a_tap(uint32_t t)
{
    tick_to(t);
    looper_a_down(t, t);
    tick_to(t + 90);
    looper_a_up(t + 90, 0, INST_BASS);
}

/* A live note: it sounds and is recorded; off after ms. The timing is a little loose, as a hand plays. */
static void live(uint32_t t, int inst, int pitch, uint32_t ms)
{
    tick_to(t);
    voices_on(inst, 0, pitch, 0.75f, 0);
    int i = looper_on(inst, 0, pitch, 95, 0, t);
    if (inst == INST_DRUMS)
        return;
    tick_to(t + ms);
    voices_off(inst, pitch);
    looper_off(i, t + ms);
}

/* Groove g played by the looper for 8 bars in a loop of its length (its fills, the crash after each); a free groove
 * (looper PRD 0008) has no fill. */
/* A fresh looper in pattern 1 (8-bit) or 5 (lofi). */
static void looper_world(void)
{
    looper_init(BPM);
    now = 0;
    if (world) {
        looper_pattern(4, 0);
        looper_tempo(BPM, 0);
    }
}

static float db_of(int from_ms, int to_ms)
{
    return 20 * log10f(rms(out, from_ms * MS, to_ms * MS) + 1e-9f);
}

/* Looper PRD 0014: the press of a held lead note. Lead sound 1, struck at 0.6 (volume step 7 of 15, -6.6 dB): pressed
 * to full at 600 ms, eased off at 1200, made light (-36 dB under full) at 1800, full again at 2400, released at 2800;
 * a soft note (0.1) pressed to full against a hard one; a keys chord (no press); then a pressed lead note recorded
 * live in a first take of 1 bar from 7000 and played back by the looper in the next pass. */
static void press(void)
{
    clear();
    voices_on(INST_LEAD, 0, 69, 0.6f, 0);
    static const int at[] = {600, 1200, 1800, 2400}, step[] = {3, 0, -3, 3};
    render(0, at[0]);
    for (int i = 0; i < 4; i++) {
        voices_press(69, step[i], 0);
        render(at[i], i < 3 ? at[i + 1] : 2800);
    }
    voices_off(INST_LEAD, 69);
    render(2800, 3600);
    float rest = db_of(400, 600), swell = db_of(900, 1200), back = db_of(1500, 1800), quiet = db_of(2100, 2400);
    float full = 20 * log10f(15.0f / 7.0f); /* +6.6 dB */
    printf("    lead (struck at step 7): pressed %+.1f, eased off %+.1f, light %+.1f dB; after 10 ms %+.1f, 100 ms %+.1f "
           "dB; released %+.1f dB\n",
           (double)(swell - rest), (double)(back - rest), (double)(quiet - rest), (double)(db_of(600, 610) - rest),
           (double)(db_of(680, 720) - rest), (double)(db_of(2800, 2803) - rest));
    check(fabsf(swell - rest - full) < 0.7f, "3 steps up: full volume (F3)");
    check(fabsf(back - rest) < 0.5f, "eased off: back to the strike's level (F3)");
    check(fabsf(quiet - rest - (full - 36)) < 1.0f, "3 steps down: -36 dB under full (F3)");
    check(db_of(600, 610) - rest < full / 2 && db_of(680, 720) - rest > full - 1, "the level glides, about 30 ms (F4)");
    check(db_of(2800, 2803) - rest > full - 1.5f, "the release starts from the pressed level (F4)");

    for (int k = 0; k < 2; k++) { /* soft and pressed to full, then hard */
        voices_on(INST_LEAD, 0, 69, k ? 1.0f : 0.1f, 0);
        if (!k) {
            render(3600, 4000);
            voices_press(69, 3, 0);
            render(4000, 4400);
        } else {
            render(4400, 4800);
            voices_press(69, 3, 0);
            render(4800, 5200);
        }
        voices_off(INST_LEAD, 69);
        render(k ? 5200 : 4400, k ? 5400 : 4400);
    }
    float soft_full = db_of(4200, 4400), hard = db_of(4700, 4800), hard_pressed = db_of(5000, 5100); /* held, decayed */
    printf("    soft note pressed %+.1f dB against a hard one; a hard one pressed %+.1f dB\n", (double)(soft_full - hard),
           (double)(hard_pressed - hard));
    check(fabsf(soft_full - hard) < 0.7f && fabsf(hard_pressed - hard) < 0.3f,
          "a soft note pressed reaches the level of a hard one; a hard one stays (F3)");

    int chord[3] = {50, 54, 57};
    for (int i = 0; i < 3; i++)
        voices_on(INST_KEYS, 0, chord[i], 0.6f, 0);
    render(5400, 6000);
    float k0 = db_of(5800, 6000);
    voices_press(chord[0], 3, 0);
    render(6000, 6400);
    float k1 = db_of(6000, 6200);
    for (int i = 0; i < 3; i++)
        voices_off(INST_KEYS, chord[i]);
    render(6400, 7000);
    check(k1 - k0 < 1, "a press does not change a keys note (lead only)");

    looper_world();
    now = 7000;
    looper_tempo(BPM, now);
    a_tap(7000);
    voices_on(INST_LEAD, 0, 69, 0.75f, 0);
    int n = looper_on(INST_LEAD, 0, 69, 95, 0, 7100);
    tick_to(7700);
    voices_press(69, 3, 0);
    looper_press(n, 3, 7700); /* struck at 95 / 127: volume step 9, full is +4.4 dB */
    tick_to(8600);
    voices_off(INST_LEAD, 69);
    looper_off(n, 8600);
    a_tap(9500); /* 1 bar from the note at 7100: the next pass at 9500 */
    tick_to(12000);
    render(12000, 12500);
    save("press", 12500);
    float live_swell = db_of(8000, 8500), loop_rest = db_of(9800, 10100), loop_swell = db_of(10400, 10900);
    printf("    loop: pressed %+.1f dB, against the live swell (with the click) %+.1f dB\n",
           (double)(loop_swell - loop_rest), (double)(loop_swell - live_swell));
    check(fabsf(loop_swell - loop_rest - 20 * log10f(15.0f / 9.0f)) < 0.7f && fabsf(loop_swell - live_swell) < 1.5f,
          "the loop plays the swell back where it was played (F6)");
}

static float groove(int g)
{
    clear();
    looper_world();
    looper_groove(g, 0);
    lp.d.length = grooves[g - 1 + (world ? GROOVES : 0)].steps;
    int end = 8 * 2400;
    tick_to((uint32_t)end);
    render(end, end + 1000);
    char name[16];
    snprintf(name, sizeof name, "groove_%d", g);
    save(name, end + 1000);
    check(lp.state == LOOP_PLAY && peak(0, 50) > 0.05f, name);
    return a_db(0, end);
}

/* F7 of PRD 0002, the mix: the breakbeat, a chord of the string pad (lofi: the harmonium), bass 4 and the FM bell
 * (lofi: the soft synth) at once. */
static void busy(void)
{
    clear();
    looper_world();
    looper_groove(5, 0);
    for (int bar = 0; bar < 4; bar++) {
        uint32_t t = (uint32_t)bar * 2400;
        tick_to(t);
        chord(bar % 4, 0, 0.9f, 7);
        voices_on(INST_BASS, 3, 38, 0.9f, 0);
        voices_on(INST_LEAD, 6, 74, 0.9f, 0);
        tick_to(t + 2000);
        chord_off();
        voices_off(INST_BASS, 38);
        voices_off(INST_LEAD, 74);
    }
    tick_to(4 * 2400 + 1000);
    float pk = peak(0, 4 * 2400);
    printf("    busy peak %.3f\n", (double)pk);
    check(pk < 0.95f, "the busiest mix stays under the limiter (0.95)");
    save("busy", 4 * 2400 + 1000);
}

static void song(void)
{
    clear();
    looper_world();
    const uint32_t s = 150, bar = 16 * s;
    a_tap(500);
    uint32_t t0 = 500 + 4 * 600; /* starts on the fifth click */
    for (int b = 0; b < 2; b++)
        for (int k = 0; k < 16; k++) {
            uint32_t t = t0 + b * bar + k * s + (uint32_t)((k * 7) % 5) * 4;
            if (k == 0 || k == 8 || k == 10)
                live(t, INST_DRUMS, 0, 0);
            if (k == 4 || k == 12)
                live(t, INST_DRUMS, 1, 0);
            if (k % 2 == 0)
                live(t + 2, INST_DRUMS, 2, 0);
        }
    a_tap(t0 + 2 * bar + 10); /* closes 2 bars */
    uint32_t p = t0 + 2 * bar; /* pass 2 */
    a_tap(p + 3); /* overdub the bass in pass 3 */
    p += 2 * bar;
    static const int bl[8] = {38, 38, 45, 43, 36, 36, 43, 40};
    for (int k = 0; k < 8; k++)
        live(p + k * 4 * s + 6, INST_BASS, bl[k], 2 * s);
    a_tap(p + 2 * bar - 30);
    p += 2 * bar;
    a_tap(p + 5); /* the keys in pass 5 */
    p += 2 * bar;
    static const int prog[4] = {0, 5, 3, 4};
    for (int k = 0; k < 4; k++) {
        int n[KEYS_MAX], c = keys_chord(KEYS_IONIAN, prog[k], k == 3 ? TILT_AWAY_RIGHT : 0, 50, world, n), idx[KEYS_MAX];
        uint32_t t = p + k * 8 * s + 8;
        tick_to(t);
        for (int i = 0; i < c; i++) {
            voices_on(INST_KEYS, 0, n[i], 0.7f, 0);
            idx[i] = looper_on(INST_KEYS, 0, n[i], 90, 0, t);
        }
        tick_to(t + 7 * s);
        for (int i = 0; i < c; i++) {
            voices_off(INST_KEYS, n[i]);
            looper_off(idx[i], t + 7 * s);
        }
    }
    a_tap(p + 2 * bar - 20);
    p += 2 * bar;
    a_tap(p + 4); /* the lead in pass 7 */
    p += 2 * bar;
    static const int ld[8] = {69, 71, 74, 76, 74, 71, 69, 66};
    for (int k = 0; k < 8; k++)
        live(p + k * 4 * s + 10, INST_LEAD, ld[k], (uint32_t)(k == 7 ? 6 : 3) * s);
    a_tap(p + 2 * bar - 10);
    p += 2 * bar;
    tick_to(p + 4 * bar); /* two passes of the whole song */
    int end = (int)(p + 4 * bar);
    check(lp.state == LOOP_PLAY && lp.d.layers == 4, "the song: 4 layers, playing");
    float pk = peak(0, end);
    printf("    song peak %.3f\n", (double)pk);
    check(pk < 0.95f, "the song stays under the limiter (0.95)");
    save("song", end);
}

/* Looper PRD 0009: the side knock (the wood rattle), soft and hard. Looper PRD 0007: the dip under a held sine (a
 * probe in place of bass 3); the wobble. */
static const struct chip_note probe = {.kind = CHIP_SINE, .vol = 15, .step_ms = 80, .gain = 0.4f, .sus = 15,
                                       .rel_ms = 15, .curve = 1};

static void lofi_effects(void)
{
    clear();
    voices_on(INST_DRUMS, 0, DRUM_COIN, 0.3f, 0);
    render(0, 2000);
    voices_on(INST_DRUMS, 0, DRUM_COIN, 1.0f, 0);
    render(2000, 4500);
    printf("    side knock: peaks soft %.3f, hard %.3f\n", (double)peak(0, 1000), (double)peak(2000, 3000));
    check(peak(0, 1000) > 0.01f && peak(0, 1000) < peak(2000, 3000), "the rattle: a soft knock is quieter");
    check(peak(4400, 4500) < 0.002f, "and it ends");
    save("rattle", 4500);

    voices_audition(1, INST_BASS, 2, &probe);
    clear();
    voices_on(INST_BASS, 2, 57, 0.8f, 0);
    render(0, 600);
    voices_on(INST_DRUMS, 0, DRUM_JUMP, 1.0f, 0);
    render(600, 1600);
    voices_off(INST_BASS, 57);
    render(1600, 2000);
    float before = pitch_hz(300, 590), mid = pitch_hz(770, 830), after = pitch_hz(1100, 1500);
    printf("    dip: %.1f Hz, %.1f in the middle, %.1f after\n", (double)before, (double)mid, (double)after);
    check(mid / before > 0.93f && mid / before < 0.955f && fabsf(after / before - 1) < 0.015f, /* the wobble: +-0.6 % */
          "the tape dip: about a semitone down and back, the tempo kept");
    save("dip", 2000);

    clear();
    voices_on(INST_BASS, 2, 57, 0.8f, 0);
    render(0, 2600);
    voices_audition(1, INST_BASS, 2, 0);
    float lo = 1e9f, hi = 0;
    for (int t = 300; t < 2500; t += 100) {
        float f = pitch_hz(t, t + 100);
        lo = fminf(lo, f);
        hi = fmaxf(hi, f);
    }
    printf("    wobble: %.2f to %.2f Hz\n", (double)lo, (double)hi);
    check(hi / lo > 1.005f && hi / lo < 1.009f, "the wobble: about +-6 cents (looper PRD 0013)");
}

/* Looper PRD 0013 F7: the lofi leads at the levels Frederik picked in round 4 (the loudest 400 ms of the phrase):
 * pads 1, 2, 4, 7 at the level of pad 1 before, pad 3 3 dB over it. Pads 5, 6, 8 kept their gains; since the fix of
 * open question 4 their phrase has the level of clean strikes (before: by chance). */
static void lofi_lead_levels(const float *db)
{
    static const float aim[VOICES_SOUNDS] = {-33.4f, -33.4f, -30.4f, -33.4f, -30.2f, -30.5f, -33.4f, -34.8f};
    int ok = 1;
    for (int i = 0; i < VOICES_SOUNDS; i++)
        ok &= fabsf(db[i] - aim[i]) < 1;
    check(ok, "the lofi leads within 1 dB(A) of the levels picked (F7)");
}

/* Looper PRD 0013: F4, a steady voice keeps its pitch under the wobble and still dips on a knock from below (a
 * steady sine in place of bass 3); the held lofi leads are steady (F4) with a small late vibrato (F5); pads 1, 2, 3
 * reach 90 % of their level within 20 ms (F1, F3; was 50-65). */
static const struct chip_note steady_probe = {.kind = CHIP_SINE, .vol = 15, .step_ms = 80, .gain = 0.4f, .sus = 15,
                                              .rel_ms = 15, .curve = 1, .steady = 1};

static void lofi_leads(void)
{
    voices_audition(1, INST_BASS, 2, &steady_probe);
    clear();
    voices_on(INST_BASS, 2, 57, 0.8f, 0);
    render(0, 2600);
    float lo = 1e9f, hi = 0;
    for (int t = 300; t < 2500; t += 100) {
        float f = pitch_hz(t, t + 100);
        lo = fminf(lo, f);
        hi = fmaxf(hi, f);
    }
    voices_on(INST_DRUMS, 0, DRUM_JUMP, 1.0f, 0);
    render(2600, 3600);
    float mid = pitch_hz(2770, 2830);
    voices_off(INST_BASS, 57);
    voices_audition(1, INST_BASS, 2, 0);
    printf("    steady: %.2f to %.2f Hz, %.1f in the dip\n", (double)lo, (double)hi, (double)mid);
    check(hi / lo < 1.002f, "a steady voice keeps its pitch under the wobble (F4)");
    check(mid / lo > 0.93f && mid / lo < 0.955f, "and still dips on a knock from below");

    static const int held[5] = {0, 1, 2, 3, 6};
    int ok = 1, fast = 1;
    for (int i = 0; i < 5; i++) {
        const struct chip_note *n = voices_def(1, INST_LEAD, held[i]);
        ok &= n->steady && n->vib <= 0.003f && (n->vib == 0 || n->vib_ms >= 400);
    }
    check(ok, "the held lofi leads are steady, vibrato at most 0.3 % (5 cents) after 400 ms or later (F4, F5)");
    for (int s = 0; s < 3; s++) {
        clear();
        voices_on(INST_LEAD, s, 62, 0.8f, 0);
        render(0, 200);
        float top = 0, r[200];
        for (int t = 0; t < 200; t++) {
            r[t] = rms(out, t * MS, (t + 1) * MS);
            top = fmaxf(top, r[t]);
        }
        int t90 = 0;
        while (r[t90] < 0.9f * top)
            t90++;
        printf("    lofi lead %d: 90 %% of its level after %d ms\n", s + 1, t90);
        fast &= t90 <= 20;
    }
    check(fast, "lofi leads 1, 2, 3 reach 90 % of their level within 20 ms (F1, F3; was 50-65)");

    /* Open question 4: a struck lead note over a ringing one has the level of a clean strike, at any timing. */
    for (int s = 4; s < 8; s += s == 5 ? 2 : 1) {
        float lo = 1e9f, hi = -1e9f;
        for (int gap = 150; gap <= 450; gap += 10) {
            clear();
            voices_on(INST_LEAD, s, 62, 0.8f, 0);
            render(0, gap);
            voices_off(INST_LEAD, 62);
            voices_on(INST_LEAD, s, 66, 0.8f, 0);
            render(gap, gap + 500);
            float db = a_db(gap + 100, gap + 500);
            lo = fminf(lo, db);
            hi = fmaxf(hi, db);
        }
        clear();
        voices_on(INST_LEAD, s, 66, 0.8f, 0);
        render(0, 500);
        float alone = a_db(100, 500);
        printf("    lofi lead %d: F#4 150-450 ms after D4 %.1f to %.1f dB(A), alone %.1f\n", s + 1, (double)lo,
               (double)hi, (double)alone);
        ok &= hi - lo < 1 && lo > alone - 0.5f && hi < alone + 1.5f;
    }
    check(ok, "a struck lofi lead over a ringing one: the level of a clean strike (open question 4; was -39 to -21 dB)");
}

/* The 8-bit world has none of the texture: a held note keeps its pitch. */
static void no_texture(void)
{
    clear();
    voices_on(INST_BASS, 0, 57, 0.8f, 0);
    render(0, 2600);
    float lo = 1e9f, hi = 0;
    for (int t = 300; t < 2500; t += 100) {
        float f = pitch_hz(t, t + 100);
        lo = fminf(lo, f);
        hi = fmaxf(hi, f);
    }
    check(hi / lo < 1.002f, "8-bit: no wobble");
}

/* Looper PRD 0009: round N of the audition set for the listening page (tools/audition.py) in
 * build/host/looper/audition/round-N/ with its manifest.json. Each sound, drum and looper sound, a row of the 8 of an
 * instrument. Keys, lead, bass: the phrase above, a soft and a hard strike on the root, the
 * lowest and the highest note the Orba plays (root and tilt). A sample the same as in an earlier round is left out,
 * so the page shows before and after only where a sound changed. A candidate goes into a slot with voices_audition
 * (git history of round 2 and 3: candidates matched by the loudest 400 ms of the phrase). */
static FILE *man;
static char adir[64], sec_head[512], sec_body[16384];
static int a_round, a_count, row_n;
static float row[8 * 3000 * MS];

static const char *const names[2][3][VOICES_SOUNDS] = {
    {{"triangle", "25 % pulse", "picked", "clean pulse", "FM", "slap", "acid", "octave"},
     {"soft PWM pad", "arpeggio", "organ", "strum", "e-piano", "chip piano", "music box", "string pad"},
     {"50 % pulse", "25 % pulse", "triangle flute", "glide", "echo", "strong vibrato", "FM bell", "12.5 % pulse"}},
    {{"picked electric", "electric, fingered", "plucky synth", "808", "Rhodes bass", "warm synth",
      "fretless with glide", "tape"},
     {"Rhodes", "Wurli", "felt piano", "celesta", "vibraphone", "soft organ", "nylon strum", "harmonium"},
     {"soft flute", "open trumpet", "whistle", "Rhodes lead", "handpan", "nylon pluck", "soft synth", "music box"}}};
static const char *const kit[2][8] = {
    {"kick", "snare", "closed hi-hat", "open hi-hat", "low tom", "high tom", "clap", "crash"},
    {"kick", "snare", "closed hi-hat", "open hi-hat", "low conga", "rimshot", "shaker", "ride"}};
static const char *const world_name[2] = {"8-bit", "lofi"};
static const char *const world_id[2] = {"8bit", "lofi"};

static int same_file(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    int same = fa && fb;
    while (same) {
        int x = fgetc(fa), y = fgetc(fb);
        same = x == y;
        if (x == EOF || y == EOF)
            break;
    }
    if (fa)
        fclose(fa);
    if (fb)
        fclose(fb);
    return same;
}

/* Writes id.wav; 0 (and no file) if the latest earlier round has the same file. */
static int a_save(const float *x, const char *id, int samples)
{
    char path[128], old[128];
    snprintf(path, sizeof path, "%s/%s.wav", adir, id);
    write_wav(path, x, samples, RATE);
    for (int r = a_round - 1; r >= 1; r--) {
        snprintf(old, sizeof old, "build/host/looper/audition/round-%d/%s.wav", r, id);
        FILE *f = fopen(old, "rb");
        if (!f)
            continue;
        fclose(f);
        if (!same_file(path, old))
            return 1;
        remove(path);
        return 0;
    }
    return 1;
}

static int a_open;

static void a_flush(void)
{
    if (a_count)
        fprintf(man, "%s\n    %s%s]}", a_open++ ? "," : "", sec_head, sec_body);
    a_count = 0;
    sec_body[0] = 0;
}

static void a_section(const char *id, const char *title, const char *about)
{
    a_flush();
    snprintf(sec_head, sizeof sec_head, "{\"id\": \"%s\", \"title\": \"%s\", \"about\": \"%s\", \"row\": null, \"samples\": [",
             id, title, about);
    row_n = 0;
}

static void a_sample(const char *id, const char *label, int ms)
{
    if (!a_save(out, id, ms * MS))
        return;
    size_t n = strlen(sec_body);
    snprintf(sec_body + n, sizeof sec_body - n, "%s\n      {\"id\": \"%s\", \"label\": \"%s\", \"file\": \"%s.wav\"}",
             a_count++ ? "," : "", id, label, id);
}

static void a_row_save(const char *sec)
{
    char id[40];
    snprintf(id, sizeof id, "%s_row", sec);
    if (!a_save(row, id, row_n))
        return;
    char *p = strstr(sec_head, "\"row\": null");
    if (p) {
        char tail[256];
        snprintf(tail, sizeof tail, "%s", p + strlen("\"row\": null"));
        snprintf(p, sizeof sec_head - (size_t)(p - sec_head), "\"row\": \"%s.wav\"%s", id, tail);
    }
}

/* The first ms of out to the row, with a 30 ms fade, then 300 ms of silence. */
static void a_row(int ms)
{
    int n = ms * MS, fade = 30 * MS;
    for (int i = 0; i < n; i++)
        row[row_n + i] = out[i] * (i < n - fade ? 1.0f : (float)(n - i) / (float)fade);
    row_n += n;
    memset(row + row_n, 0, 300 * MS * sizeof row[0]);
    row_n += 300 * MS;
}

static int strike(int inst, int sound, int pitch, float s, int t, int ms)
{
    if (inst == INST_KEYS)
        chord_at(pitch, 0, TILT_FLAT, s, sound);
    else
        voices_on(inst, sound, pitch, s, 0);
    render(t, t + ms);
    if (inst == INST_KEYS)
        chord_off();
    else
        voices_off(inst, pitch);
    render(t + ms, t + ms + 400);
    return t + ms + 400;
}

/* One sample of a sound: the phrase and the strikes (keys, lead, bass) or a drum soft and hard. Returns its ms. */
static int a_render(int inst, int sound)
{
    static const int lo[4] = {0, 14, 38, 38}, mid[4] = {0, 38, 50, 62}, hi[4] = {0, 86, 74, 108};
    if (inst == INST_DRUMS) {
        clear();
        voices_on(INST_DRUMS, 0, sound, 0.3f, 0);
        render(0, 700);
        voices_on(INST_DRUMS, 0, sound, 1.0f, 0);
        render(700, 2000);
        return 2000;
    }
    int ms = inst == INST_KEYS ? 1200 : 600;
    int t = inst == INST_BASS ? bass_phrase(sound) : inst == INST_KEYS ? keys_phrase(sound) : lead_phrase(sound);
    render(t, t + 600);
    t += 600;
    t = strike(inst, sound, mid[inst], 0.3f, t, ms);
    t = strike(inst, sound, mid[inst], 1.0f, t, ms);
    t = strike(inst, sound, lo[inst], 0.7f, t, ms);
    t = strike(inst, sound, hi[inst], 0.7f, t, ms);
    render(t, t + 1500);
    return t + 1500;
}

static void a_instrument(int inst, const char *iname, const char *about)
{
    char id[32], title[32], label[48];
    snprintf(id, sizeof id, "%s-%s", iname, world_id[world]);
    snprintf(title, sizeof title, "%s, %s", iname, world_name[world]);
    a_section(id, title, about);
    for (int sound = 0; sound < VOICES_SOUNDS; sound++) {
        int ms = a_render(inst, sound);
        a_row(2400);
        snprintf(id, sizeof id, "%s-%s-%d", iname, world_id[world], sound + 1);
        snprintf(label, sizeof label, "%d %s", sound + 1, names[world][inst - INST_BASS][sound]);
        a_sample(id, label, ms);
    }
    snprintf(id, sizeof id, "%s-%s", iname, world_id[world]);
    a_row_save(id);
}

/* A fresh looper with groove g of the world, the loop its length. */
static void a_groove(int g)
{
    clear();
    looper_world();
    looper_groove(g, 0);
    lp.d.length = grooves[g - 1 + (world ? GROOVES : 0)].steps;
}

static void a_drums(void)
{
    char id[40], title[32], label[48];
    snprintf(id, sizeof id, "drums-%s", world_id[world]);
    snprintf(title, sizeof title, "drums, %s", world_name[world]);
    a_section(id, title, "Each drum soft, then hard. Then grooves as context, 4 bars.");
    for (int d = 0; d < 8; d++) {
        a_render(INST_DRUMS, d);
        a_row(2000);
        snprintf(id, sizeof id, "drums-%s-%d", world_id[world], d + 1);
        snprintf(label, sizeof label, "%d %s", d + 1, kit[world][d]);
        a_sample(id, label, 2000);
    }
    snprintf(id, sizeof id, "drums-%s", world_id[world]);
    a_row_save(id);
    /* groove 1, and in lofi groove 4 (chillhop: the shaker on its new pad) */
    for (int g = 1; g <= (world ? 4 : 1); g += 3) {
        a_groove(g);
        tick_to(4 * 2400);
        render(4 * 2400, 5 * 2400);
        if (g == 1)
            snprintf(id, sizeof id, "drums-%s-groove", world_id[world]);
        else
            snprintf(id, sizeof id, "drums-%s-groove-%d", world_id[world], g);
        snprintf(label, sizeof label, "groove %d (context)", g);
        a_sample(id, label, 5 * 2400);
    }
}

/* The click: 4 beats. A clear (kind 1 of an instrument, 2 the full clear): over 8-bit groove 1 on bar 2 (a full
 * clear stops the loop), then alone. */
static int a_fx(int kind)
{
    world = 0;
    if (kind == 0) {
        clear();
        for (int i = 0; i < 4; i++) {
            voices_click();
            render(i * 600, i * 600 + 600);
        }
        return 2400;
    }
    a_groove(1);
    tick_to(2400);
    if (kind == 1) {
        voices_undo();
        tick_to(4800);
        voices_undo();
    } else {
        voices_clear();
        render(2400, 4800);
        voices_clear();
    }
    render(4800, 6500);
    return 6500;
}

static void a_looper(void)
{
    static const char *const ids[3] = {"looper-click", "looper-clear-instrument", "looper-clear-pattern"};
    static const char *const labels[3] = {"click of a first take", "clear of an instrument", "full clear of the pattern"};
    a_section("looper", "looper sounds",
              "One set for both worlds. The click of a first take: 4 beats. The clears: over 8-bit groove 1 on bar 2, then alone.");
    for (int k = 0; k < 3; k++)
        a_sample(ids[k], labels[k], a_fx(k));
}

/* A hard knock in lofi groove 1 on bar 2, then a soft and a hard knock alone. */
static int a_knock(void)
{
    world = 1;
    a_groove(1);
    tick_to(2400);
    voices_on(INST_DRUMS, 0, DRUM_COIN, 1.0f, 0);
    tick_to(4800);
    render(4800, 6000);
    voices_on(INST_DRUMS, 0, DRUM_COIN, 0.3f, 0);
    render(6000, 8000);
    voices_on(INST_DRUMS, 0, DRUM_COIN, 1.0f, 0);
    render(8000, 10500);
    return 10500;
}

static void a_side_knock(void)
{
    a_section("knock-lofi", "side knock, lofi", "A hard knock in lofi groove 1 on bar 2, then a soft and a hard knock alone.");
    a_sample("knock-lofi", "wood rattle", a_knock());
}

/* Looper PRD 0013: a lofi song under a lead: groove 1, the Rhodes chords I vi IV V (voice-led), the picked electric bass
 * on beats 1 and 3, and a lead line of 8ths, 16ths and long notes, 4 bars at 100 BPM, then 1.5 s. */
static int lead_song(int sound)
{
    static const int prog[4] = {0, 5, 3, 4}, root[4] = {38, 47, 43, 45};
    static const int lp_at[] = {0, 2, 4, 6, 8, 12, 16, 18, 20, 22, 32, 33, 34, 35, 36, 38, 40, 48, 50, 52, 54};
    static const int lp_len[] = {2, 2, 2, 2, 4, 4, 2, 2, 2, 10, 1, 1, 1, 1, 2, 2, 8, 2, 2, 2, 10};
    static const int lp_pitch[] = {69, 71, 74, 76, 74, 71, 69, 66, 64, 62, 74, 76, 74, 71, 69, 71, 74, 76, 74, 71, 69};
    const int s = 150, bar = 16 * s, end = 4 * bar;
    world = 1;
    a_groove(1);
    for (int ms = 0; ms < end; ms++) {
        if (ms % bar == 0)
            chord_at(50, prog[ms / bar], TILT_FLAT, 0.7f, 0);
        if (ms % bar == bar - 20)
            chord_off();
        if (ms % (8 * s) == 0)
            voices_on(INST_BASS, 0, root[ms / bar], 0.75f, 0);
        if (ms % (8 * s) == 6 * s)
            voices_off(INST_BASS, root[ms / bar]);
        for (unsigned i = 0; i < sizeof lp_at / sizeof lp_at[0]; i++) {
            if (ms == lp_at[i] * s)
                voices_on(INST_LEAD, sound, lp_pitch[i], 0.75f, 0);
            if (ms == (lp_at[i] + lp_len[i]) * s - 30)
                voices_off(INST_LEAD, lp_pitch[i]);
        }
        tick_to((uint32_t)ms + 1);
    }
    render(end, end + 1500);
    return end + 1500;
}

/* Looper PRD 0013, the candidates: today's sound with changes, level-matched to today's (the loudest 400 ms of the
 * phrase), then db more. */
struct cand {
    int pad;
    const char *id, *label;
    float db;
    struct chip_note n;
};
static struct cand cands[] = {
    {1, "a", "A: fast attack, a third of the breath, a small late vibrato", 0,
     {.kind = CHIP_SINE, .vol = 15, .step_ms = 60, .gain = 0.1026f, .rise_ms = 1, .sus = 14, .rel_ms = 15,
      .vib = 0.003f, .vib_ms = 450, .lfo_hz = 5, .tone = 5000, .breath = 0.03f, .curve = 1, .steady = 1}},
    {1, "b", "B: as A, fuller (a little FM: 2nd and 3rd harmonic)", 0,
     {.kind = CHIP_FM, .vol = 15, .step_ms = 60, .gain = 0.1026f, .rise_ms = 1, .sus = 14, .rel_ms = 15,
      .vib = 0.003f, .vib_ms = 450, .lfo_hz = 5, .ratio = 1, .index = 0.1f, .tone = 5000, .breath = 0.03f,
      .curve = 1, .steady = 1}},
    {1, "c", "C: as B, 3 dB louder", 3,
     {.kind = CHIP_FM, .vol = 15, .step_ms = 60, .gain = 0.1026f, .rise_ms = 1, .sus = 14, .rel_ms = 15,
      .vib = 0.003f, .vib_ms = 450, .lfo_hz = 5, .ratio = 1, .index = 0.1f, .tone = 5000, .breath = 0.03f,
      .curve = 1, .steady = 1}},
    {2, "a", "A: flugelhorn: round, a soft swell of 20 ms, a scoop from -30 cents, brighter when hard", 0,
     {.kind = CHIP_FM, .vol = 15, .glide_ms = 25, .step_ms = 60, .gain = 0.0968f, .rise_ms = 1.5f, .sus = 13,
      .rel_ms = 25, .vib = 0.002f, .vib_ms = 450, .lfo_hz = 5, .bend = 0.983f, .ratio = 1, .index = 0.32f,
      .tone = 1800, .breath = 0.015f, .curve = 1, .soft_index = 0.18f, .steady = 1}},
    {2, "b", "B: open trumpet: bright, fast, a scoop from -35 cents, much brighter when hard", 0,
     {.kind = CHIP_FM, .vol = 15, .glide_ms = 20, .step_ms = 60, .gain = 0.0968f, .rise_ms = 1, .sus = 13,
      .rel_ms = 15, .vib = 0.0025f, .vib_ms = 400, .lfo_hz = 5.5f, .bend = 0.98f, .ratio = 1, .index = 0.5f,
      .tone = 4500, .breath = 0.01f, .curve = 1, .soft_index = 0.28f, .steady = 1}},
    {3, "a", "A: fast attack, a small late vibrato", 0,
     {.kind = CHIP_SINE, .vol = 15, .step_ms = 60, .gain = 0.0787f, .rise_ms = 1, .sus = 14, .rel_ms = 12,
      .vib = 0.003f, .vib_ms = 400, .lfo_hz = 5.5f, .tone = 4000, .breath = 0.02f, .curve = 1, .steady = 1}},
    {3, "b", "B: as A, 3 dB louder", 3,
     {.kind = CHIP_SINE, .vol = 15, .step_ms = 60, .gain = 0.0787f, .rise_ms = 1, .sus = 14, .rel_ms = 12,
      .vib = 0.003f, .vib_ms = 400, .lfo_hz = 5.5f, .tone = 4000, .breath = 0.02f, .curve = 1, .steady = 1}},
    {4, "a", "A: steady (no tape wobble), else as today", 0,
     {.kind = CHIP_FM, .vol = 15, .step_ms = 200, .gain = 0.0908f, .rel_ms = 30, .lfo_hz = 4, .ratio = 1,
      .index = 0.22f, .index_ms = 600, .trem = 0.3f, .curve = 1, .steady = 1}},
    {7, "a", "A: steady (no tape wobble), a small late vibrato", 0,
     {.kind = CHIP_PULSE, .vol = 15, .duty = 0.5f, .step_ms = 60, .gain = 0.1033f, .rise_ms = 3, .sus = 13,
      .rel_ms = 15, .vib = 0.002f, .vib_ms = 450, .lfo_hz = 5, .tone = 1100, .curve = 1, .steady = 1}},
    {7, "b", "B: steady, no vibrato", 0,
     {.kind = CHIP_PULSE, .vol = 15, .duty = 0.5f, .step_ms = 60, .gain = 0.1033f, .rise_ms = 3, .sus = 13,
      .rel_ms = 15, .tone = 1100, .curve = 1, .steady = 1}},
};

static float phrase_top(int sound)
{
    world = 1;
    int t = lead_phrase(sound);
    return a_top_db(0, t);
}

/* One lead sound alone (the phrase and the strikes of a_render) and in the song. */
static void a_lead_pair(int sound, const char *id, const char *label)
{
    char sid[48], slabel[160];
    world = 1;
    snprintf(sid, sizeof sid, "%s-alone", id);
    snprintf(slabel, sizeof slabel, "%s, alone", label);
    a_sample(sid, slabel, a_render(INST_LEAD, sound));
    snprintf(sid, sizeof sid, "%s-song", id);
    snprintf(slabel, sizeof slabel, "%s, in the song", label);
    a_sample(sid, slabel, lead_song(sound));
}

static void a_leads(void)
{
    static const int pads[5] = {1, 2, 3, 4, 7};
    char id[32], title[64], label[160];
    for (int p = 0; p < 5; p++) {
        int sound = pads[p] - 1;
        snprintf(id, sizeof id, "lead13-%d", pads[p]);
        snprintf(title, sizeof title, "lead pad %d, lofi: %s", pads[p], names[1][2][sound]);
        a_section(id, title,
                  "Today, then the candidates. Each alone (a line, a soft and a hard D4, the lowest and the highest note), "
                  "then over a lofi song (groove 1, Rhodes chords, bass). Keep the one you want; write what is off.");
        snprintf(id, sizeof id, "lead13-%d-today", pads[p]);
        a_lead_pair(sound, id, "today");
        float target = phrase_top(sound);
        for (unsigned c = 0; c < sizeof cands / sizeof cands[0]; c++) {
            struct cand *k = &cands[c];
            if (k->pad != pads[p])
                continue;
            voices_audition(1, INST_LEAD, sound, &k->n);
            k->n.gain *= powf(10, (target - phrase_top(sound) + k->db) / 20);
            printf("    lead pad %d %s: gain %.4f\n", k->pad, k->id, (double)k->n.gain);
            snprintf(id, sizeof id, "lead13-%d-%s", pads[p], k->id);
            a_lead_pair(sound, id, k->label);
            voices_audition(1, INST_LEAD, sound, 0);
        }
        if (pads[p] == 4 || pads[p] == 7) {
            voices_audition_wobble(0.0029f);
            snprintf(id, sizeof id, "lead13-%d-wobble5", pads[p]);
            snprintf(label, sizeof label, "today, all voices wobble +-5 cents in place of +-10 (the other way of F4)");
            world = 1;
            a_sample(id, label, lead_song(sound));
            voices_audition_wobble(0.0035f); /* WOBBLE */
        }
    }
    a_section("lead13-ref", "lead pads 5, 6, 8, lofi: as today",
              "The reference: pad 5 fits the mix (Frederik). Pads 6 and 8 for comparison. Each in the song.");
    for (int sound = 4; sound < 8; sound++) {
        if (sound == 6)
            continue;
        snprintf(id, sizeof id, "lead13-%d-song", sound + 1);
        snprintf(label, sizeof label, "%d %s, in the song", sound + 1, names[1][2][sound]);
        world = 1;
        a_sample(id, label, lead_song(sound));
    }
}

static void audition(int round, int leads)
{
    char path[96];
    a_round = round;
    mkdir("build/host/looper/audition", 0755);
    snprintf(adir, sizeof adir, "build/host/looper/audition/round-%d", round);
    snprintf(path, sizeof path, "%s/manifest.json", adir);
    FILE *f = fopen(path, "r");
    if (f) {
        fclose(f);
        check(0, "audition: this round exists already (its WAVs are the \"before\" of later rounds)");
        return;
    }
    mkdir(adir, 0755);
    man = fopen(path, "w");
    if (!man) {
        check(0, "audition: manifest.json");
        return;
    }
    fprintf(man, "{\n  \"round\": %d,\n  \"sections\": [", round);
    static const char *const iname[4] = {"", "bass", "keys", "lead"};
    static const char *const about[4] = {
        "", "A bass line at root D, then a soft and a hard note on D2, then the lowest (D0) and the highest (D6) note the Orba plays.",
        "4 chords at root D, then a soft and a hard D chord, then the lowest (root D2) and the highest (root D5) chord the Orba plays.",
        "A lead line at root D, then a soft and a hard D4, then the lowest (D2) and the highest (C8) note the Orba plays."};
    static const int order[3] = {INST_KEYS, INST_LEAD, INST_BASS};
    a_open = 0;
    if (leads) {
        a_leads();
    } else {
        for (int i = 0; i < 3; i++)
            for (world = 0; world < 2; world++)
                a_instrument(order[i], iname[order[i]], about[order[i]]);
        for (world = 0; world < 2; world++)
            a_drums();
        a_looper();
        a_side_knock();
    }
    a_flush();
    fprintf(man, "\n  ]\n}\n");
    fclose(man);
    world = 0;
    printf("    audition round %d in %s\n", round, adir);
}

int main(int argc, char **argv)
{
    mkdir("build/host/looper", 0755);
    printf("the instruments\n");
    float top[3][VOICES_SOUNDS], lvl[3][VOICES_SOUNDS];
    bass_hold();
    keys_tilts();
    keys_sweep();
    for (int i = 0; i < VOICES_SOUNDS; i++) {
        lvl[0][i] = bass(i, &top[0][i]);
        lvl[1][i] = keys(i, &top[1][i]);
        lvl[2][i] = lead(i, &top[2][i]);
    }
    check(!fails_start && !fails_end, "each of the 24 sounds starts and ends");
    check(within(top[0], 2, "bass"), "the 8 bass sounds within 2 dB(A)");
    check(within(top[1], 2, "keys"), "the 8 keys sounds within 2 dB(A)");
    check(within(top[2], 2, "lead"), "the 8 lead sounds within 2 dB(A)");
    float d = drums(), b = lvl[0][0], k = lvl[1][0], l = lvl[2][0];
    effects();
    knocks();
    printf("    dB(A): drums %.1f, bass %.1f, keys %.1f, lead %.1f\n", (double)d, (double)b, (double)k, (double)l);
    float lo = fminf(fminf(d, b), fminf(k, l)), hi = fmaxf(fmaxf(d, b), fmaxf(k, l));
    check(hi - lo < 6.0f, "the 4 instruments within 6 dB(A) of each other");
    printf("the grooves\n");
    float gdb[GROOVES];
    for (int g = 0; g < GROOVES; g++)
        gdb[g] = groove(g + 1);
    check(within(gdb, 6, "grooves, 8 bars"), "the 8 grooves within 6 dB(A): a sparse groove is quieter");
    busy();
    printf("the song\n");
    song();

    printf("lofi (PRD 0007)\n");
    mkdir("build/host/looper/lofi", 0755);
    world = 1;
    prefix = "lofi/";
    float ltop[3][VOICES_SOUNDS], llvl[3][VOICES_SOUNDS];
    fails_start = fails_end = 0;
    keys_tilts();
    keys_led();
    for (int i = 0; i < VOICES_SOUNDS; i++) {
        llvl[0][i] = bass(i, &ltop[0][i]);
        llvl[1][i] = keys(i, &ltop[1][i]);
        llvl[2][i] = lead(i, &ltop[2][i]);
    }
    check(!fails_start && !fails_end, "each of the 24 lofi sounds starts and ends");
    check(within(ltop[0], 2, "lofi bass"), "the 8 lofi bass sounds within 2 dB(A)");
    check(within(ltop[1], 2, "lofi keys"), "the 8 lofi keys sounds within 2 dB(A)");
    within(ltop[2], 0, "lofi lead");
    lofi_lead_levels(ltop[2]);
    float ld = drums();
    printf("    dB(A), lofi against 8-bit: drums %.1f / %.1f; sound 1, loudest 400 ms: bass %.1f / %.1f, keys %.1f / "
           "%.1f, lead %.1f / %.1f\n",
           (double)ld, (double)d, (double)ltop[0][0], (double)top[0][0], (double)ltop[1][0], (double)top[1][0],
           (double)ltop[2][0], (double)top[2][0]);
    int near = fabsf(ld - d) < 2;
    for (int i = 0; i < 3; i++)
        near &= fabsf(ltop[i][0] - top[i][0]) < 2;
    check(near, "the lofi kit and sound 1 of each instrument within 2 dB(A) of the 8-bit ones");
    (void)llvl;
    float lg[GROOVES];
    for (int g = 0; g < GROOVES; g++)
        lg[g] = groove(g + 1);
    check(within(lg, 6, "lofi grooves, 8 bars"), "the 8 lofi grooves within 6 dB(A)");
    check(fabsf(lg[0] - gdb[0]) < 2, "lofi groove 1 within 2 dB(A) of 8-bit groove 1");
    lofi_effects();
    lofi_leads();
    busy();
    song();
    printf("the press (PRD 0014, lofi only)\n");
    press();
    world = 0;
    prefix = "";
    no_texture();
    printf("audition (looper PRD 0009)\n");
    int round = argc > 1 ? atoi(argv[1]) : 0;
    if (argc > 1 && (round < 1 || round > 99))
        check(0, "the round is 1..99");
    else if (round)
        audition(round, argc > 2 && !strcmp(argv[2], "leads"));
    printf(fail ? "FAILED\n" : "all passed\n");
    return fail;
}
