#include "handdrum.h"

#define CENTRE 8           /* "A" in the touch pads */
#define SLAP_RIM 0.90f     /* test 1c: the rim gave 0.95-0.97, the middle 0.57-0.75; 0.85 too far in (1g), 0.93 too far out (1h) */
#define SLAP_FINGERS 2     /* Frederik, test 1g */
#define SLAP_SOFT 60.0f    /* test 1h: at the rim a finger covers little, a slap read 118 (median), a tone 195 */
#define SLAP_HARD 300.0f   /* touch.c's 100..310 left a slap soft (1h: median 0.09); 200 always loud (1i: median 1.0) */

struct hd_pad hd_pads[TOUCH_PADS];

static struct {
    int open, strongest;
    uint32_t t0, pads, id, area, centre;
    float strength;
} g; /* the gesture being gathered */

static struct {
    uint32_t t, id, pads, area, centre;
    float strength;
    uint8_t stroke; /* +3 muted */
} landing; /* the last stroke, which takes in the late pads of its hand */

void handdrum_reset(void)
{
    g = (__typeof__(g)){0};
    landing = (__typeof__(landing)){0};
    for (int p = 0; p < TOUCH_PADS; p++)
        hd_pads[p] = (struct hd_pad){0, HD_NONE, 0, 0};
}

/* The inner sensor lies toward the centre, the two outer sensors at the rim: their share rises from the centre to
 * the rim (test 1c). */
static float rim(const struct touch_pad *t)
{
    float inner = (float)t->inner - (float)t->center; /* the inner sensor also sees "A" (touch.c, level_of) */
    float outer = (float)t->o_prev + (float)t->o_next;
    inner = inner > 0 ? inner : 0;
    return outer / (inner + outer + 1.0f);
}

/* A hand on a pad (not "A": it stays the menu gesture) outside the gesture. */
static int resting(uint32_t pads)
{
    for (int p = 0; p < 8; p++)
        if (touch_pads[p].on && touch_pads[p].damped && !(pads & 1u << p))
            return 1;
    return 0;
}

/* The hand is over the centre. Tests 1e and 1f counted pads and sides of the ring: not reliable (Frederik). */
static int is_bass(uint32_t pads, uint32_t centre)
{
    return pads & 1u << CENTRE || centre >= HD_CENTRE_BASS;
}

/* Test 1d: one finger on the rim among others must not slap; test 1g: at most SLAP_FINGERS. */
static int is_slap(uint32_t pads)
{
    if (__builtin_popcount(pads) > SLAP_FINGERS)
        return 0;
    for (int p = 0; p < 8; p++)
        if (pads & 1u << p && rim(&touch_pads[p]) < SLAP_RIM)
            return 0;
    return 1;
}

/* A pad of the same hand as the landing: "A" is in it, or the pad is next to one of its pads. */
static int same_hand(int p)
{
    if (p == CENTRE || landing.pads & 1u << CENTRE)
        return 1;
    uint32_t ring = landing.pads & 0xFFu, near = ring | (ring << 1 | ring >> 7) | (ring >> 1 | ring << 7);
    return (near >> p) & 1u;
}

static void mark(void)
{
    for (int p = 0; p < TOUCH_PADS; p++)
        if (landing.pads & 1u << p)
            hd_pads[p] = (struct hd_pad){(uint8_t)landing.id, landing.stroke, (uint16_t)landing.area,
                                         (uint16_t)landing.centre};
}

static int strike(struct hd_action *out, int stroke, int muted, int pad, float strength, uint32_t pads)
{
    *out = (struct hd_action){HD_STRIKE, (uint8_t)stroke, (uint8_t)muted, (uint8_t)pad, strength, pads};
    return 1;
}

static int choke(struct hd_action *out, uint8_t stroke)
{
    *out = (struct hd_action){HD_CHOKE, (uint8_t)(stroke % 3), (uint8_t)(stroke >= 3), 0, 0, 0};
    return 1;
}

/* A late pad of the last landing: it plays nothing, unless it makes the landing a bass. */
static int join(int p, float strength, uint32_t centre, struct hd_action *out)
{
    int n = 0;
    landing.pads |= 1u << p;
    landing.strength = strength > landing.strength ? strength : landing.strength;
    landing.centre = centre > landing.centre ? centre : landing.centre;
    if (landing.stroke % 3 != HAND_BASS && is_bass(landing.pads, landing.centre)) {
        int muted = landing.stroke >= 3;
        n += choke(out + n, landing.stroke);
        n += strike(out + n, HAND_BASS, muted, p, landing.strength, landing.pads);
        landing.stroke = (uint8_t)(HAND_BASS + 3 * muted);
    }
    mark();
    return n;
}

int handdrum_frame(const struct touch_event *ev, int count, uint32_t centre, uint32_t area, uint32_t now,
                   struct hd_action *out)
{
    int n = 0;
    for (int p = 0; p < TOUCH_PADS; p++)
        if (touch_pads[p].on && touch_pads[p].frames == 1)
            hd_pads[p] = (struct hd_pad){0, HD_NONE, 0, 0};
    for (int i = 0; i < count; i++) {
        if (ev[i].type != TOUCH_STRIKE)
            continue;
        int p = ev[i].pad;
        if (!g.open && landing.id && now - landing.t <= HD_LANDING_MS && same_hand(p)) {
            n += join(p, ev[i].strength, centre, out + n);
            continue;
        }
        if (!g.open)
            g = (__typeof__(g)){.open = 1, .strongest = p, .t0 = now, .id = (g.id + 1) & 0xFFu ? g.id + 1 : 1,
                                .strength = -1};
        g.pads |= 1u << p;
        if (ev[i].strength > g.strength) {
            g.strength = ev[i].strength;
            g.strongest = p;
        }
        hd_pads[p].gesture = (uint8_t)g.id;
    }
    if (g.open) { /* a palm can reach the centre a frame after the first strike */
        g.area = area > g.area ? area : g.area;
        g.centre = centre > g.centre ? centre : g.centre;
    }
    return n;
}

int handdrum_tick(uint32_t now, struct hd_action *out)
{
    if (!g.open || now - g.t0 < HD_GATHER_MS)
        return 0;
    int n = 0, stroke = is_bass(g.pads, g.centre) ? HAND_BASS : is_slap(g.pads) ? HAND_SLAP : HAND_TONE;
    int muted = resting(g.pads);
    float strength = g.strength;
    if (stroke == HAND_SLAP) {
        const struct touch_pad *t = &touch_pads[g.strongest];
        float s = ((float)(t->second > t->first ? t->second : t->first) - SLAP_SOFT) / (SLAP_HARD - SLAP_SOFT);
        strength = s > 1 ? 1 : s < 0 ? 0 : s;
    }
    /* A flat hand whose first fingers land apart: the tone or slap they started stops. */
    if (stroke == HAND_BASS && landing.id && landing.stroke % 3 != HAND_BASS && g.t0 - landing.t <= HD_LANDING_MS)
        n += choke(out + n, landing.stroke);
    n += strike(out + n, stroke, muted, g.strongest, strength, g.pads);
    g.open = 0;
    landing = (__typeof__(landing)){g.t0, g.id, g.pads, g.area, g.centre, strength, (uint8_t)(stroke + 3 * muted)};
    mark();
    return n;
}
