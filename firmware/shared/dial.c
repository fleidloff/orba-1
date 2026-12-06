#include "dial.h"

#include "modal.h"

#define ON 75u  /* the touch hysteresis of touch.c */
#define OFF 66u
#define FLOOR 20.0f /* below this a sensor adds nothing: untouched sensors stay at 16 or below */

struct dial dial;

static int frames;
static float anchor;

static float angle_of(float y, float x) /* 0..360 */
{
    float r = m_atan2_deg(y, x);
    return r < 0 ? 360.0f + r : r;
}

void dial_frame(const uint16_t s[8][3])
{
    /* Outer sensors of pad p: toward the next pad at p * 45 + 15 degrees, toward the previous at p * 45 - 15. */
    static const float c15 = 0.9659258f, s15 = 0.2588190f, c45 = 0.7071068f;
    float x = 0, y = 0, cp = 1, sp = 0;
    uint32_t top = 0;
    for (int p = 0; p < 8; p++) {
        for (int k = 1; k <= 2; k++) {
            top = s[p][k] > top ? s[p][k] : top;
            float w = (float)s[p][k] - FLOOR, side = k == 1 ? s15 : -s15;
            if (w <= 0)
                continue;
            x += w * (cp * c15 - sp * side);
            y += w * (sp * c15 + cp * side);
        }
        float c = cp * c45 - sp * c45; /* rotate by 45 degrees to the next pad */
        sp = sp * c45 + cp * c45;
        cp = c;
    }
    if (dial.on ? top < OFF : top <= ON) {
        dial.on = dial.moved = 0; /* moved and turned belong to one touch */
        dial.turned = 0;
        frames = 0;
        return;
    }
    float a = angle_of(y, x);
    dial.on = 1;
    if (++frames <= 2) { /* the first frame lands the finger and can be far off (63 degrees on the PRD 0002 slide) */
        dial = (struct dial){1, 0, a, 0, 0};
        anchor = 0;
        return;
    }
    float d = a - dial.angle;
    d = d > 180 ? d - 360 : d < -180 ? d + 360 : d;
    float ad = d < 0 ? -d : d;
    dial.jump = ad > dial.jump ? ad : dial.jump;
    dial.angle = a;
    dial.turned += d;
    if (dial.turned >= DIAL_MOVED_DEG || dial.turned <= -DIAL_MOVED_DEG)
        dial.moved = 1;
}

int dial_steps(float step)
{
    int n = 0;
    while (dial.turned - anchor >= step) {
        anchor += step;
        n++;
    }
    while (dial.turned - anchor <= -step) {
        anchor -= step;
        n--;
    }
    return n;
}
