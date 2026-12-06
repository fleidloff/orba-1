/* Renders the band of PRD 0003 on the Mac (M7): the click, the 8 drum patterns, the 8 bass patterns and the two
 * together, 16 bars each, as WAVs in build/host/band/, plus checks of level, timing, block size, the bass rule and
 * the variations of PRD 0005, and the bass with a hand drum of PRD 0021 (low roots, high notes, the walk).
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -DBAND_TRACE=band_trace -Ifirmware/handpan -Ifirmware/shared tools/render_drums.c \
 *   firmware/handpan/drums.c firmware/handpan/bass.c firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_drums -lm */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "bass.h"
#include "drums.h"
#include "handpan.h"
#include "wav.h"

#define RATE 48000
#define BPM 90.0f /* BAR below must match */
#define BARS 16 /* two phrases of PRD 0005 */
#define BAR 128000 /* one bar of 4 beats at 90 BPM: 4 x 60 / 90 x 48000 */
#define MAX (BAR * BARS + RATE)

static float out[MAX], other[MAX];
static int fail;

static struct {
    int kind, who;
    uint32_t step;
    float nominal, vel;
    int delay, phrase;
} tr[4096];
static int ntr, phrase_now; /* the trace step wraps after each phrase of 128 sixteenths */

void band_trace(int kind, int who, uint32_t step, float nominal, float vel, int delay)
{
    if (ntr < (int)(sizeof tr / sizeof tr[0]))
        tr[ntr++] = (__typeof__(tr[0])){kind, who, step, nominal, vel, delay, phrase_now};
}

static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    fail |= !ok;
}

static float peak(const float *x, int n)
{
    float p = 0;
    for (int i = 0; i < n; i++)
        p = x[i] > p ? x[i] : -x[i] > p ? -x[i] : p;
    return p;
}

static float energy(const float *x, int from, int to)
{
    float e = 0;
    for (int i = from; i < to; i++)
        e += x[i] * x[i];
    return e;
}

/* The band for n samples in chunks of `chunk` (64 = an audio block of the Orba). Bass root D, scale Kurd. */
static void band(float *x, int n, int drums, int bass, int chunk)
{
    memset(x, 0, sizeof(float) * (unsigned)n);
    drums_init(RATE);
    bass_init(RATE);
    bass_key(50, 1 << 0 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 8 | 1 << 10);
    bass_pattern(bass);
    drums_play(drums, BPM);
    for (int i = 0; i < n; i += chunk) {
        int m = n - i < chunk ? n - i : chunk;
        drums_render(x + i, x + i, m);
    }
}

/* PRD 0021: the bass alone, step by step as the drum clock calls it, Ding D3; drum mode on or off. */
static void bass_run(int scale, int pattern, int drum, int phrases)
{
    ntr = 0;
    bass_init(RATE);
    bass_key(50, handpan_steps(scale));
    bass_drum_mode(1);
    bass_drum_mode(drum);
    bass_pattern(pattern);
    for (uint32_t s = 0; s < 128u * (unsigned)phrases; s++) {
        phrase_now = (int)(s / 128);
        bass_step(s % 128, 1.0f, s % 128 >= 124);
    }
}

static uint32_t trace_hash(void) /* FNV-1a over pitch, step, delay and level */
{
    uint32_t h = 2166136261u;
    for (int i = 0; i < ntr; i++) {
        uint32_t v[4] = {(uint32_t)tr[i].who, tr[i].step, (uint32_t)tr[i].delay, 0};
        memcpy(&v[3], &tr[i].vel, 4);
        for (int k = 0; k < 4; k++)
            h = (h ^ v[k]) * 16777619u;
    }
    return h;
}

static void save(const char *name, int n)
{
    char path[96];
    snprintf(path, sizeof path, "build/host/band/%s.wav", name);
    write_wav(path, out, n, RATE);
}

int main(void)
{
    mkdir("build/host/band", 0755);
    int n = BAR * BARS;
    char name[32];

    printf("drums (%d BPM, %d bars):\n", (int)BPM, BARS);
    for (int p = DRUMS_CLICK; p <= DRUMS_PATTERNS; p++) {
        band(out, n, p, -1, 64);
        float pk = peak(out, n);
        float before = energy(out, BAR - 480, BAR), after = energy(out, BAR, BAR + 480);
        printf("  pattern %d: peak %.3f, energy 10 ms before bar 2 %.4f, after %.4f\n", p, (double)pk,
               (double)before, (double)after);
        check(pk > 0.05f && pk < 0.99f, "level between 0.05 and 0.99");
        check(after > 3 * before, "a hit on beat 1 of bar 2");
        snprintf(name, sizeof name, p == 0 ? "click" : "drums_%d", p);
        save(name, n);
    }

    band(out, n, 8, 7, 64);
    band(other, n, 8, 7, 37);
    float diff = 0;
    for (int i = 0; i < n; i++) {
        float d = out[i] - other[i];
        diff = d > diff ? d : -d > diff ? -d : diff;
    }
    printf("  pattern 8 with the bass, chunks of 64 against 37 samples: largest difference %.2g\n", (double)diff);
    check(diff < 1e-5f, "the block size does not change the sound");

    printf("bass (root D2, Kurd):\n");
    for (int p = 0; p < BASS_PATTERNS; p++) {
        band(out, n, DRUMS_SILENT, p, 64);
        float pk = peak(out, n);
        printf("  pattern %d: peak %.3f\n", p + 1, (double)pk);
        check(pk > 0.05f && pk < 0.6f, "level between 0.05 and 0.6");
        if (p == 0) { /* one note on beat 1, the next in bar 2: a sixteenth is BAR / 16 samples */
            float start = peak(out, BAR / 16), later = peak(out + 10 * BAR / 16, BAR / 16);
            printf("  pattern 1: level at step 10 %.0f %% of the strike\n", (double)(100 * later / start));
            check(later > 0.1f * start, "a bass note rings out like a handpan note (damped, it would be near 0)");
        }
        snprintf(name, sizeof name, "bass_%d", p + 1);
        save(name, n);
        band(out, n, p + 1, p, 64);
        float both = peak(out, n);
        check(both < 0.99f, "drums and bass together do not clip");
        snprintf(name, sizeof name, "band_%d", p + 1);
        save(name, n);
    }
    band(out, n, DRUMS_SILENT, -1, 64);
    check(peak(out, n) == 0, "the bass off: silence");

    printf("bass rule:\n");
    bass_init(RATE);
    bass_key(50, 1 << 0 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 8 | 1 << 10);
    check(bass_root() == 38, "the root starts at the Ding, folded to D2");
    bass_follow(4.0f, 57);
    check(bass_root() == 38, "a note on beat 2 does not move the root");
    bass_follow(16.6f, 57);
    check(bass_root() == 45, "A3 on beat 1 of bar 2 (0.6 of a sixteenth late) moves the root to A2");
    bass_follow(23.2f, 53);
    check(bass_root() == 41, "F3 0.8 of a sixteenth before beat 3 moves the root to F2");
    bass_follow(10.5f, 60);
    check(bass_root() == 41, "a note 2.5 sixteenths after beat 3 does not");
    bass_follow(0.0f, 74);
    check(bass_root() == 38, "D5 on beat 1 folds down to D2");

    printf("band with a root change (pattern 4, bass 3, A on bar 2):\n");
    memset(out, 0, sizeof out);
    drums_init(RATE);
    bass_init(RATE);
    bass_key(50, 1 << 0 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 8 | 1 << 10);
    bass_pattern(2);
    drums_play(4, BPM);
    for (int i = 0; i < n; i += 64) {
        if (i >= BAR && i < BAR + 64)
            bass_follow(drums_position(), 57);
        if (i >= 2 * BAR && i < 2 * BAR + 64)
            bass_follow(drums_position(), 53);
        drums_render(out + i, out + i, 64);
    }
    check(bass_root() == 41, "the root followed: A2, then F2");
    save("band_follow", n);

    printf("band follows the playing (rolling average, to -8 dB):\n");
    drums_init(RATE);
    bass_init(RATE);
    bass_key(50, 1 << 0 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 8 | 1 << 10);
    drums_play(4, BPM);
    drums_render(out, out, BAR); /* one bar at full level */
    check(drums_level_db() > -0.01f, "the band starts at full level");
    drums_follow(0); /* one soft note */
    drums_render(out, out, BAR / 4);
    printf("  one soft note, one beat later: %.2f dB\n", (double)drums_level_db());
    check(drums_level_db() > -1.0f, "a single soft note moves the band by less than 1 dB");
    for (int i = 0; i < 20; i++) { /* soft playing: a note every eighth for 2.5 bars */
        drums_follow(0.05f);
        drums_render(out, out, BAR / 8);
    }
    float after_soft = drums_level_db();
    drums_render(out, out, 2 * BAR);
    printf("  soft playing: %.2f dB after 2.5 bars, %.2f dB 2 bars later\n", (double)after_soft,
           (double)drums_level_db());
    check(drums_level_db() < -7.5f && drums_level_db() > -8.01f, "steady soft playing brings the band to -8 dB");
    for (int i = 0; i < 20; i++) {
        drums_follow(0.9f);
        drums_render(out, out, BAR / 8);
    }
    drums_render(out, out, 2 * BAR);
    printf("  hard playing again: %.2f dB\n", (double)drums_level_db());
    check(drums_level_db() > -0.5f, "hard playing brings it back to full level");
    band(out, n, 4, 2, 64);
    float full = energy(out, 2 * BAR, n);
    memset(out, 0, sizeof out); /* from a clean start: a low bass note rings about 10 s and would carry over */
    drums_init(RATE);
    bass_init(RATE);
    bass_key(50, 1 << 0 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 8 | 1 << 10);
    for (int i = 0; i < 31; i++) /* soft playing before the band starts: the level glides down over the first beats */
        drums_follow(0);
    bass_pattern(2);
    drums_play(4, BPM);
    for (int i = 0; i < n; i += 64)
        drums_render(out + i, out + i, 64);
    float soft = energy(out, 2 * BAR, n), db = 10.0f * log10f(soft / full);
    printf("  drums and bass, energy of bars 3 and 4: %.1f dB after soft playing\n", (double)db);
    check(db < -7.0f && db > -8.5f, "drums and bass come down by 8 dB (the glide still runs in bar 3)");

    printf("variations (PRD 0005, one phrase of 8 bars each):\n");
    int late = (int)(4 * RATE / 1000);
    for (int p = DRUMS_CLICK; p <= DRUMS_PATTERNS; p++) {
        ntr = 0;
        band(out, 8 * BAR, p, p - 1, 64);
        int exact = 1, in_time = 1, anchor = 1, in_level = 1, ghost_bar = 1, fill_place = 1, bass_rest = 1;
        int ghosts = 0, fills = 0, max_delay = 0, changed = 0, octave = 1;
        int per_bar[8] = {0};
        uint16_t mask[3][8] = {{0}};
        float lo = 0, hi = 0;
        for (int i = 0; i < ntr; i++) {
            int bar = (int)(tr[i].step / 16 % 8), step = (int)(tr[i].step % 16);
            int d = tr[i].delay;
            if (tr[i].kind == BAND_BASS) {
                in_time &= d >= 0 && d < late;
                bass_rest &= tr[i].step < 124;
                if (tr[i].step >= 32 && tr[i].step < 64)
                    for (int j = 0; j < ntr; j++)
                        if (tr[j].kind == BAND_BASS && tr[j].step == tr[i].step - 32 && tr[j].who != tr[i].who) {
                            changed++;
                            octave &= tr[i].who == bass_root() + 12; /* a root or a fifth becomes the octave */
                        }
                continue;
            }
            float db = 20.0f * log10f(tr[i].vel / tr[i].nominal);
            lo = db < lo ? db : lo;
            hi = db > hi ? db : hi;
            exact &= d == 0 && tr[i].vel == tr[i].nominal;
            in_time &= d >= 0 && d < late;
            anchor &= tr[i].kind != BAND_ANCHOR || d < late / 2;
            in_level &= fabsf(db) <= 1.501f;
            max_delay = d > max_delay ? d : max_delay;
            int fill_beat = bar == 7 && step >= 12;
            fill_place &= (tr[i].kind == BAND_FILL) == fill_beat;
            fills += tr[i].kind == BAND_FILL;
            if (tr[i].kind == BAND_GHOST) {
                ghosts++;
                ghost_bar &= ++per_bar[bar] <= 2;
            } else if (bar < 3) {
                mask[bar][tr[i].who] |= (uint16_t)(1 << step);
            }
        }
        printf("  pattern %d: %d strikes, %d ghost notes, %d fill hits, delay up to %d samples, level %.2f to %.2f dB"
               "\n", p, ntr, ghosts, fills, max_delay, (double)lo, (double)hi);
        if (p == DRUMS_CLICK) {
            check(exact, "the click: no variation (F5)");
            continue;
        }
        check(in_time, "each drum hit and bass note 0 to 4 ms late (F1)");
        check(max_delay > late / 2, "the delays use the range");
        check(anchor, "the cajon bass on beat 1 0 to 2 ms late");
        check(in_level, "each drum hit within +-1.5 dB (F1)");
        check(p >= 4 ? ghosts > 0 : ghosts == 0,
              p >= 4 ? "ghost notes (F2)" : "no ghost notes in patterns 1 to 3 (F2)");
        check(ghost_bar, "at most 2 ghost notes in a bar");
        check(fills > 0 && fill_place, "the fill only on beat 4 of bar 8, in place of the hits there (F4)");
        check(memcmp(mask[0], mask[1], sizeof mask[0]) != 0, "bar B is not bar A (F3)");
        check(memcmp(mask[0], mask[2], sizeof mask[0]) == 0, "bar 3 is bar A again");
        check(bass_rest, "the bass rests under the fill (F4)");
        check(changed == 1 && octave, "the bass: bars 3-4 change one note to the octave (F3)");
    }
    ntr = 0;
    band(out, 8 * BAR, DRUMS_SILENT, 2, 64);
    int through = 0;
    for (int i = 0; i < ntr; i++)
        through |= tr[i].kind == BAND_BASS && tr[i].step >= 124;
    check(through, "no drums, no fill: the bass plays through beat 4 of bar 8");

    printf("bass with a hand drum (PRD 0021, Ding D3, each scale and pattern, 16 phrases):\n");
    uint32_t h = 2166136261u;
    for (int p = 0; p < BASS_PATTERNS; p++) {
        bass_run(3, p, 0, 2); /* Kurd */
        h = (h ^ trace_hash()) * 16777619u;
    }
    printf("  with a handpan sound, Kurd, patterns 1-8: trace hash %08x\n", h);
    check(h == 0x85c4bd1bu, "with a handpan sound the bass plays as on main (F1; hash of main, 2a291f3)");
    static const char *names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    for (int sc = 0; sc < HANDPAN_SCALES; sc++) {
        uint16_t mask = handpan_steps(sc);
        int in_scale = 1, in_range = 1, low_root = 1, home = 1, walk_ok = 1, differs = 1, highs = 1, n_walks = 0;
        int with_high = 1;
        int seen[12 * 12] = {0};
        for (int p = 0; p < BASS_PATTERNS; p++) {
            bass_run(sc, p, 1, 16);
            int root[16][4] = {{0}}, high = 0;
            for (int i = 0; i < ntr; i++) {
                int m = tr[i].who, ph = tr[i].phrase, pass = (int)(tr[i].step / 32 % 4);
                in_scale &= mask >> ((m - 50 + 120) % 12) & 1;
                in_range &= (m >= 38 && m <= 49) || (m >= 62 && m <= 73);
                if (tr[i].step % 32 == 0 && m <= 49)
                    root[ph][pass] = m;
                else if (m <= 49)
                    low_root &= m == root[ph][pass];
                high += m >= 62;
                if (m <= 49 && tr[i].step % 8 == 0) { /* the same root two octaves up, at the same step */
                    int found = 0;
                    for (int j = i - 1; j <= i + 1; j++)
                        found |= j >= 0 && j < ntr && j != i && tr[j].phrase == tr[i].phrase &&
                                 tr[j].step == tr[i].step && tr[j].who == m + 24;
                    with_high &= found;
                }
            }
            highs &= high > 0;
            for (int ph = 0; ph < 16; ph++) {
                home &= root[ph][0] == 38 && root[ph][3] == 38;
                for (int k = 1; k <= 2; k++) {
                    int s = (root[ph][k] - 50 + 120) % 12;
                    walk_ok &= root[ph][k] != 38 && (mask >> s & 1) && (mask >> (s + 7) % 12 & 1);
                }
                walk_ok &= root[ph][1] != root[ph][2];
                if (ph > 0)
                    differs &= root[ph][1] != root[ph - 1][1] || root[ph][2] != root[ph - 1][2];
                int key = (root[ph][1] - 38) * 12 + root[ph][2] - 38;
                n_walks += key >= 0 && key < 144 && !seen[key]++;
            }
            if (sc == 3 && p == 3) {
                printf("  Kurd, pattern 4, the first 6 phrases:");
                for (int ph = 0; ph < 6; ph++)
                    printf(" %s-%s-%s-%s", names[root[ph][0] % 12], names[root[ph][1] % 12], names[root[ph][2] % 12],
                           names[root[ph][3] % 12]);
                printf("\n");
            }
        }
        printf("  scale %d: %d different walks\n", sc + 1, n_walks);
        check(in_scale, "every bass note is in the scale");
        check(in_range, "the notes in D2..C#3 (low) or D4..C#5 (high) (F2)");
        check(low_root, "a low note is the root of its pass (F2)");
        check(highs, "every pattern plays high notes (F2, F3)");
        check(with_high, "a root on beat 1 or 3 also plays two octaves up (F2)");
        check(home, "bars 1-2 and 7-8 on the home root (F5)");
        check(walk_ok, "bars 3-4 and 5-6 on two usable roots, not home, not the same (F4, F5)");
        check(differs, "no two phrases in a row with the same walk (F6)");
    }

    printf(fail ? "FAIL\n" : "all checks passed\n");
    return fail;
}
