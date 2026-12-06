/* Renders the hand drums of PRD 0018 (M3; the djembe of experiment PRD 0010) on the Mac: per drum its strokes and a
 * groove with the band and its bass (PRD 0021) as WAVs in build/host/handdrum/, plus checks of level, silence after each stroke, expression,
 * variation, the choke and the muted strokes. Exit code 1 when a check fails.
 * cc -std=c11 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Ifirmware/handpan -Ifirmware/shared tools/render_handdrum.c \
 *   firmware/handpan/drums.c firmware/handpan/bass.c firmware/handpan/handpan.c firmware/shared/modal.c -o build/host/render_handdrum */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "bass.h"
#include "drums.h"
#include "handpan.h"
#include "wav.h"

#define RATE 48000
#define BLOCK 64
#define MAX (RATE * 40)

struct ev {
    float ms;
    int stroke, muted;
    float strength;
};

static float out[MAX];
static int fail;
static const char *names[HAND_STROKES] = {"bass", "tone", "slap"};
static const char *drums[HAND_DRUMS] = {"djembe", "conga", "cajon"};
static int drum;               /* the drum of the next render */
static int bass = -1, lead = 1; /* the band's bass pattern (-1 = none), in drum mode or as with a handpan sound */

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

/* The energy of the first difference over the energy of the signal: rises with the high partials. */
static float brightness(const float *x, int n)
{
    float d = 0, e = 0;
    for (int i = 1; i < n; i++) {
        d += (x[i] - x[i - 1]) * (x[i] - x[i - 1]);
        e += x[i] * x[i];
    }
    return e > 0 ? d / e : 0;
}

/* band: the drum pattern under the strokes, 0 = none. */
static int render(const struct ev *ev, int count, float seconds, int band, float bpm)
{
    int n = (int)(seconds * RATE), e = 0;
    memset(out, 0, sizeof out);
    drums_init(RATE);
    bass_init(RATE);
    drums_hand_drum(drum);
    bass_key(50, handpan_steps(3)); /* Kurd */
    bass_drum_mode(lead);
    bass_pattern(bass);
    if (band)
        drums_play(band, bpm);
    for (int t = 0; t < n; t += BLOCK) {
        for (; e < count && ev[e].ms * RATE / 1000 <= (float)t; e++)
            drums_hand(ev[e].stroke, ev[e].muted, ev[e].strength);
        drums_render(out + t, out + t, n - t < BLOCK ? n - t : BLOCK);
        drums_hand_render(out + t, n - t < BLOCK ? n - t : BLOCK);
    }
    return n;
}

static void save(const char *name, int n)
{
    char path[128];
    snprintf(path, sizeof path, "build/host/handdrum/%s_%s.wav", drums[drum], name);
    write_wav(path, out, n, RATE);
}

/* A djembe accompaniment in 4/4 at 100 BPM, 16ths: B = bass, T = tone, S = slap, lower case = soft, . = rest. */
static int groove(struct ev *ev, const char *bar, int bars, float bpm)
{
    int k = 0, len = (int)strlen(bar);
    float step = 60000.0f / bpm / 4.0f;
    for (int b = 0; b < bars; b++)
        for (int i = 0; i < len; i++) {
            char c = bar[i];
            if (c == '.')
                continue;
            int stroke = c == 'B' || c == 'b' ? HAND_BASS : c == 'T' || c == 't' ? HAND_TONE : HAND_SLAP;
            ev[k++] = (struct ev){(float)(b * len + i) * step, stroke, 0, c >= 'a' ? 0.4f : 0.85f};
        }
    return k;
}

static void checks(void)
{
    printf("each stroke alone: peak at strength 0.3 / 0.6 / 1.0, silent after 2.6 s (the longest: 6.9 x 350 ms)\n");
    for (int muted = 0; muted < 2; muted++)
        for (int s = 0; s < HAND_STROKES; s++) {
            float p[3];
            const float strength[3] = {0.3f, 0.6f, 1.0f};
            for (int i = 0; i < 3; i++) {
                struct ev ev = {0, s, muted, strength[i]};
                int n = render(&ev, 1, 3.0f, 0, 0), quiet = RATE * 26 / 10;
                p[i] = peak(out, n);
                check(peak(out + quiet, n - quiet) == 0, "silent after 2.6 s");
            }
            printf("  %s%s: %.3f %.3f %.3f\n", muted ? "muted " : "", names[s], (double)p[0], (double)p[1],
                   (double)p[2]);
            check(p[2] > (muted ? 0.12f : 0.15f) && p[2] < 0.4f,
                  "a hard stroke within 0.15..0.4, muted from 0.12 (a hard handpan note peaks near 0.2)");
            check(p[0] < p[1] && p[1] < p[2], "louder with strength");
        }

    printf("expression: a hard strike is brighter (the first difference against the signal, first 50 ms)\n");
    for (int s = 0; s < HAND_STROKES; s++) {
        float b[2];
        const float strength[2] = {0.3f, 1.0f};
        for (int i = 0; i < 2; i++) {
            struct ev ev = {0, s, 0, strength[i]};
            render(&ev, 1, 0.1f, 0, 0);
            b[i] = brightness(out, RATE / 20);
        }
        printf("  %s: soft %.5f, hard %.5f\n", names[s], (double)b[0], (double)b[1]);
        check(b[1] > 1.15f * b[0], "hard at least 15 % brighter than soft");
    }

    printf("variation: the same stroke twice at strength 0.6, peaks within 1 dB and not equal\n");
    for (int s = 0; s < HAND_STROKES; s++) {
        struct ev ev[2] = {{0, s, 0, 0.6f}, {3000, s, 0, 0.6f}};
        render(ev, 2, 6.0f, 0, 0);
        float a = peak(out, 3 * RATE), c = peak(out + 3 * RATE, 3 * RATE);
        printf("  %s: %.4f %.4f\n", names[s], (double)a, (double)c);
        check(a != c && a < 1.13f * c && c < 1.13f * a, "a little different, within 1 dB");
    }

    printf("muted strokes are shorter: energy after 100 ms against the open stroke\n");
    for (int s = 0; s < HAND_STROKES; s++) {
        float e[2];
        for (int muted = 0; muted < 2; muted++) {
            struct ev ev = {0, s, muted, 0.8f};
            render(&ev, 1, 0.5f, 0, 0);
            e[muted] = peak(out + RATE / 10, RATE / 10);
        }
        printf("  %s: open %.4f, muted %.4f\n", names[s], (double)e[0], (double)e[1]);
        check(e[1] <= 0.3f * e[0], "muted at least 10 dB down after 100 ms");
    }
}

static void choke(void)
{
    printf("choke: a tone choked 10 ms after its strike (it became a bass) is silent 35 ms after it\n");
    struct ev ev = {0, HAND_TONE, 0, 0.8f};
    int n = render(&ev, 1, 0.01f, 0, 0), m = RATE / 2;
    drums_hand_choke(HAND_TONE);
    for (int t = n; t < m; t += BLOCK) {
        drums_render(out + t, out + t, BLOCK);
        drums_hand_render(out + t, BLOCK);
    }
    check(peak(out + n + RATE * 25 / 1000, m - n - RATE * 25 / 1000) == 0, "silent 25 ms after the choke");
    render(&ev, 1, 0.5f, 0, 0);
    float open = peak(out + RATE / 10, RATE / 10);
    drums_hand_choke(HAND_TONE); /* on the silent voice: the next strike must ring as long as before */
    memset(out, 0, sizeof(float) * RATE);
    drums_hand(HAND_TONE, 0, 0.8f);
    for (int t = 0; t < RATE / 2; t += BLOCK) {
        drums_render(out + t, out + t, BLOCK);
        drums_hand_render(out + t, BLOCK);
    }
    float again = peak(out + RATE / 10, RATE / 10);
    printf("  tone 100-200 ms after the strike: fresh %.4f, after a choke %.4f\n", (double)open, (double)again);
    check(again > 0.9f * open && again < 1.1f * open, "a strike after a choke rings as long as before");
}

int main(void)
{
    mkdir("build", 0755);
    mkdir("build/host", 0755);
    mkdir("build/host/handdrum", 0755);
    choke();
    for (drum = 0; drum < HAND_DRUMS; drum++) {
        printf("== %s\n", drums[drum]);
        checks();
        /* WAVs for Frederik: the three strokes soft, medium, hard; then muted; then a groove with the band. */
        struct ev ev[256];
        int k = 0;
        for (int muted = 0; muted < 2; muted++)
            for (int s = 0; s < HAND_STROKES; s++)
                for (int i = 0; i < 3; i++)
                    ev[k] = (struct ev){(float)k * 600.0f, s, muted, 0.3f + 0.35f * (float)i}, k++;
        save("strokes", render(ev, k, (float)k * 0.6f + 1.0f, 0, 0));
        /* 2 phrases, so 2 walks of the bass (PRD 0021); Kurd on D3 */
        k = groove(ev, "B.ttS.ttB.ttS.TT", 16, 100.0f);
        bass = 3;
        int n = render(ev, k, 16 * 2.4f + 1.0f, 4, 100.0f);
        save("groove", n);
        printf("groove with band pattern 4 and bass pattern 4: peak %.3f\n", (double)peak(out, n));
        check(peak(out, n) < 0.95f, "groove with the band below the limiter (0.95)");
        if (drum == 0) {
            char name[32];
            for (bass = 0; bass < BASS_PATTERNS; bass++) {
                snprintf(name, sizeof name, "groove_bass_%d", bass + 1);
                save(name, render(ev, k, 16 * 2.4f + 1.0f, 4, 100.0f));
                check(peak(out, n) < 0.95f, "below the limiter");
            }
            bass = 3;
            lead = 0;
            save("groove_before", render(ev, k, 16 * 2.4f + 1.0f, 4, 100.0f));
            lead = 1;
        }
        bass = -1;
    }
    printf(fail ? "FAILED\n" : "all checks passed; WAVs in build/host/handdrum/\n");
    return fail;
}
