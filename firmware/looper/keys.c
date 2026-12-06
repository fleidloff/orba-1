#include "keys.h"
#include "chromatic.h"
#include "modal.h"

#define SMOOTH 0.0238f   /* a time constant of 100 ms at 416 Hz, as the rain stick */
#define SIN_ON 0.4226f   /* sin 25 degrees: a direction starts past it */
#define SIN_OFF 0.3420f  /* sin 20 degrees: flat again below it */
#define COS_HOLD 0.3420f /* cos 70 degrees: on its side or upside down, the direction holds */
#define KEEP_DEG 30.0f   /* a direction holds within 30 degrees of its middle (sectors of 45) */
#define SPAN 17          /* the notes of a chord within base .. base + 17 */
#define JUMP_G 0.3f      /* from one sample to the next: a knock jumps 0.5 g or more, a tilt by hand 0.02 g */
#define QUIET 33         /* 80 ms at 416 Hz: the body shakes 38-52 ms after a knock (bump.c) */

const uint8_t keys_degree_of_pad[8] = {6, 4, 2, 0, 1, 3, 5, 7};

/* Lydian, Ionian, Mixolydian, Dorian, Aeolian, Phrygian, harmonic minor: bright to dark (Frederik's order). */
static const uint8_t steps[7][7] = {
    {0, 2, 4, 6, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 10}, {0, 2, 3, 5, 7, 9, 10},
    {0, 2, 3, 5, 7, 8, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 8, 11},
};

int keys_step(int scale, int d, int inner)
{
    int chromatic = scale == KEYS_CHROMATIC;
    return 12 * (d / 7) + steps[chromatic ? KEYS_IONIAN : scale][d % 7] - (chromatic && inner);
}

static int nearest(const int *a, int na, const int *b, int nb)
{
    int sum = 0;
    for (int i = 0; i < na; i++) {
        int m = 99;
        for (int j = 0; j < nb; j++) {
            int d = a[i] > b[j] ? a[i] - b[j] : b[j] - a[i];
            m = d < m ? d : m;
        }
        sum += m;
    }
    return sum;
}

/* Looper PRD 0015: the anchor is the I of the same tilt, its upper notes a close stack in the octave over base. At most 2
 * places for each of at most 3 upper notes: 8 voicings tried. */
static void lead(int scale, int dir, int base, int out[KEYS_MAX], int n)
{
    int a[KEYS_MAX], an = keys_chord(scale, 0, dir, base, 0, a) - 1;
    for (int i = 1; i <= an; i++)
        a[i] = base + 12 + (a[i] - base) % 12;
    int lo = out[0] + 1 > base + 7 ? out[0] + 1 : base + 7, hi = base + 24, m = n - 1;
    int place[KEYS_MAX - 1][2], best[KEYS_MAX - 1] = {0}, cost = 1 << 30;
    for (int i = 0; i < m; i++) {
        place[i][0] = lo + ((out[i + 1] - lo) % 12 + 12) % 12;
        place[i][1] = place[i][0] + 12 <= hi ? place[i][0] + 12 : place[i][0];
    }
    for (int k = 0; k < 1 << m; k++) {
        int up[KEYS_MAX - 1], sum = 0;
        for (int i = 0; i < m; i++)
            sum += up[i] = place[i][k >> i & 1];
        int c = (nearest(up, m, a + 1, an) + nearest(a + 1, an, up, m)) * 1024 + sum;
        if (c < cost) {
            cost = c;
            for (int i = 0; i < m; i++)
                best[i] = up[i];
        }
    }
    for (int i = 0; i < m; i++)
        out[i + 1] = best[i];
}

/* The HiChord default table: up flips the third, up-right dominant 7th, right the 7th of the chord, down-right the
 * 9th (without the fifth), down sus4, down-left the 6th (major) or sus2 (minor), left diminished (a diminished
 * chord: minor), up-left augmented. */
int keys_chord(int scale, int d, int dir, int base, int lofi, int out[KEYS_MAX])
{
    if (lofi && (dir == TILT_FLAT || dir == TILT_RIGHT))
        dir = dir == TILT_FLAT ? TILT_RIGHT : TILT_FLAT;
    int r = keys_step(scale, d, 0);
    int third = keys_step(scale, d + 2, 0) - r, fifth = keys_step(scale, d + 4, 0) - r, major = third == 4;
    int iv[KEYS_MAX] = {0, third, fifth, 0}, n = 3;
    switch (dir) {
    case TILT_AWAY:
        iv[1] = major ? 3 : 4;
        iv[2] = 7;
        break;
    case TILT_AWAY_RIGHT:
        iv[1] = 4;
        iv[2] = 7;
        iv[3] = 10;
        n = 4;
        break;
    case TILT_RIGHT:
        iv[3] = major ? 11 : 10;
        n = 4;
        break;
    case TILT_TOWARD_RIGHT:
        iv[2] = major ? 11 : 10;
        iv[3] = 14;
        n = 4;
        break;
    case TILT_TOWARD:
        iv[1] = 5;
        iv[2] = 7;
        break;
    case TILT_TOWARD_LEFT:
        if (major) {
            iv[2] = 7;
            iv[3] = 9;
            n = 4;
        } else {
            iv[1] = 2;
            iv[2] = 7;
        }
        break;
    case TILT_LEFT:
        if (third == 3 && fifth == 6) {
            iv[2] = 7;
        } else {
            iv[1] = 3;
            iv[2] = 6;
        }
        break;
    case TILT_AWAY_LEFT:
        iv[1] = 4;
        iv[2] = 8;
        break;
    default:
        break;
    }
    if (lofi) {
        for (int i = 0; i < n; i++)
            out[i] = base + r + iv[i];
        lead(scale, dir, base, out, n);
        return n;
    }
    for (int i = 0; i < n; i++) {
        int note = base + r + iv[i];
        while (note > base + SPAN)
            note -= 12;
        out[i] = note;
    }
    return n;
}

static float deg_diff(float a, float b)
{
    float x = a - b;
    while (x > 180)
        x -= 360;
    while (x < -180)
        x += 360;
    return x < 0 ? -x : x;
}

/* Body axes: toward the player is -X (PRD 0023, measured); right is -Y (first guess: right-handed axes with Z up,
 * test 1 checks it). */
void keys_tilt(struct tilt *t, const float g[3])
{
    for (int i = 0; i < 3; i++) {
        float d = g[i] - t->last[i];
        if (t->started && (d > JUMP_G || d < -JUMP_G))
            t->quiet = QUIET;
        t->last[i] = g[i];
    }
    if (t->quiet) {
        t->quiet--;
        return;
    }
    for (int i = 0; i < 3; i++)
        t->g[i] = t->started ? t->g[i] + (g[i] - t->g[i]) * SMOOTH : g[i];
    t->started = 1;
    t->octave = chromatic_tilt(t->octave, t->g);
    float n = m_sqrt(t->g[0] * t->g[0] + t->g[1] * t->g[1] + t->g[2] * t->g[2]);
    if (n <= 0)
        return;
    t->away = t->g[0] / n;
    t->right = -t->g[1] / n;
    if (t->g[2] < COS_HOLD * n)
        return;
    float m = m_sqrt(t->away * t->away + t->right * t->right);
    if (t->dir != TILT_FLAT && m < SIN_OFF) {
        t->dir = TILT_FLAT;
        return;
    }
    if (t->dir == TILT_FLAT && m <= SIN_ON)
        return;
    float a = m_atan2_deg(t->right, t->away); /* 0 away, 90 right */
    if (t->dir != TILT_FLAT && deg_diff(a, 45.0f * (float)(t->dir - 1)) <= KEEP_DEG)
        return;
    int k = (int)((a + 360.0f + 22.5f) / 45.0f) % 8;
    t->dir = TILT_AWAY + k;
}

int keys_follow(struct held *h, int dir)
{
    if (!h->n || h->scale == KEYS_CHROMATIC || dir == h->dir)
        return 0;
    h->dir = dir;
    h->n = keys_chord(h->scale, h->d, dir, h->base, h->lofi, h->pitch);
    return 1;
}
